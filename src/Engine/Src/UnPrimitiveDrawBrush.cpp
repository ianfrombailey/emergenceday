// brushes: their bounds, the shapes they collide with, and the proxy that draws their edges or their convex parts.
#include "UnAnim.h"
#include "UnClass.h"
#include "UnConvexHull.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnParticleRender.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>

FLinearColor MakeLinearColor(const FColor& color);             // 8238a2c0
const ULevelStreaming* GetStreamingLevel(const UObject* level); // 825a2100

namespace {
constexpr QWORD SHOW_LevelColoration = QWORD(1) << 10;
constexpr QWORD SHOW_LitModes = (QWORD(3) << 12) | (QWORD(1) << 45);
constexpr QWORD SHOW_Brushes = QWORD(1) << 15;
constexpr QWORD SHOW_CollisionNonZeroExtent = QWORD(1) << 16;
constexpr QWORD SHOW_CollisionZeroExtent = QWORD(1) << 17;
constexpr QWORD SHOW_CollisionRigidBody = QWORD(1) << 18;
constexpr QWORD SHOW_CollisionAny = SHOW_CollisionNonZeroExtent | SHOW_CollisionZeroExtent | SHOW_CollisionRigidBody;
constexpr QWORD SHOW_PropertyColoration = QWORD(1) << 19;
constexpr QWORD SHOW_Game = QWORD(1) << 33;
constexpr QWORD SHOW_CollisionShapes = QWORD(1) << 34;
constexpr QWORD SHOW_Selection = QWORD(1) << 36;
constexpr QWORD SHOW_BSP = QWORD(1) << 40;
constexpr QWORD SHOW_Volumes = QWORD(1) << 55;

constexpr DWORD PKG_Cooked = 0x8;
constexpr DWORD PF_NotSolid = 0x8, PF_Semisolid = 0x20, PF_Portal = 0x4000000;

struct FModelWireVertex {
    FVector Position;       // 0x00
    FPackedNormal TangentX; // 0x0c
    FPackedNormal TangentY; // 0x10
    FPackedNormal TangentZ; // 0x14
};
static_assert(sizeof(FModelWireVertex) == 0x18);

// every polygon has as many edges as corners
DWORD CountCorners(const UPolys* polys)
{
    DWORD count = 0;
    for (INT i = 0; i < polys->Element.Num(); i++)
        count += polys->Element(i).Vertices.Num();
    return count;
}

// the corners of all polygons, vtable 821271d8
class FModelWireVertexBuffer final : public FVertexBuffer {
public:
    explicit FModelWireVertexBuffer(const UModel* model) : Model(model), NumVertices(CountCorners(model->Polys)) {}
    void InitRHI() override; // 82512590

    const UModel* Model; // 0x18
    DWORD NumVertices;   // 0x1c
};
// two indices for each edge, vtable 821271f4
class FModelWireIndexBuffer final : public FIndexBuffer {
public:
    explicit FModelWireIndexBuffer(const UModel* model) : Model(model), NumEdges(CountCorners(model->Polys)) {}
    void InitRHI() override; // 82512740

    const UModel* Model; // 0x18
    DWORD NumEdges;      // 0x1c
};

// vtable 82127210
struct FBrushSceneProxy final : FPrimitiveSceneProxy {
    FBrushSceneProxy(const UBrushComponent* component, ABrush* owner); // 825128b8
    ~FBrushSceneProxy() override;                                      // 82512d88, 82513570
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override; // 82512ee0
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override;                                        // 82513360
    UBOOL CreateRenderThreadResources() override;                                                                     // 825134a0
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.ArrayMax * sizeof(const AActor*); }     // 82513560

    FLocalVertexFactory VertexFactory;             // 0x028
    FModelWireIndexBuffer WireIndexBuffer;         // 0x118
    FModelWireVertexBuffer WireVertexBuffer;       // 0x138
    FDynamicMeshVertexBuffer ConvexVertexBuffer;   // 0x158
    FDynamicMeshIndexBuffer ConvexIndexBuffer;     // 0x17c
    FDynamicMeshVertexFactory ConvexVertexFactory; // 0x1a0
    FMatrix LocalToWorld;                          // 0x290
    FMatrix WorldToLocal;                          // 0x2d0
    BYTE BrushDepthPriorityGroup = SDPG_World;     // 0x310
    // 0x314, in this order from the top bit
    BITFIELD bStaticBrush : 1;
    BITFIELD bVolume : 1;
    BITFIELD bBuilder : 1;
    BITFIELD bCurrentBuilder : 1;
    BITFIELD bSelected : 1;
    BITFIELD bCollideActors : 1;
    BITFIELD bBlockZeroExtent : 1;
    BITFIELD bBlockNonZeroExtent : 1;
    BITFIELD bBlockRigidBody : 1;
    FColor WireColor;                         // 0x318
    FColor LevelColor{255, 255, 255, 255};    // 0x31c
    FColor PropertyColor{255, 255, 255, 255}; // 0x320

private:
    UBOOL IsShownAsCollision(QWORD showFlags) const;
    void DrawConvexParts(FPrimitiveDrawInterface* pdi, QWORD showFlags) const;
    void DrawEdges(FPrimitiveDrawInterface* pdi, QWORD showFlags) const;
};

// 82512590
void FModelWireVertexBuffer::InitRHI()
{
    if (!NumVertices)
        return;
    const DWORD size = NumVertices * sizeof(FModelWireVertex);
    const FBufferRHIRef buffer = RHICreateVertexBuffer(size);
    SetBufferRHI(VertexBufferRHI, buffer.Reference);
    auto* vertex = static_cast<FModelWireVertex*>(RHILockVertexBuffer(buffer.Reference, 0, size));
    const FPackedNormal x(MakeVector(1.f, 0.f, 0.f)), y(MakeVector(0.f, 1.f, 0.f)), z(MakeVector(0.f, 0.f, 1.f));
    const TArray<FPoly>& polys = Model->Polys->Element;
    for (INT i = 0; i < polys.Num(); i++)
        for (INT corner = 0; corner < polys(i).Vertices.Num(); corner++)
            *vertex++ = {polys(i).Vertices(corner), x, y, z};
    RHIUnlockBuffer(buffer.Reference);
}
// 82512740
void FModelWireIndexBuffer::InitRHI()
{
    if (!NumEdges)
        return;
    const DWORD size = NumEdges * 2 * sizeof(WORD);
    const FBufferRHIRef buffer = RHICreateIndexBuffer(sizeof(WORD), size);
    SetBufferRHI(IndexBufferRHI, buffer.Reference);
    auto* index = static_cast<WORD*>(RHILockIndexBuffer(buffer.Reference, 0, size));
    const TArray<FPoly>& polys = Model->Polys->Element;
    WORD first = 0;
    for (INT i = 0; i < polys.Num(); i++) {
        const INT corners = polys(i).Vertices.Num();
        for (INT corner = 0; corner < corners; corner++) {
            *index++ = static_cast<WORD>(first + corner);
            *index++ = static_cast<WORD>(first + (corner + 1) % corners);
        }
        first = static_cast<WORD>(first + corners);
    }
    RHIUnlockBuffer(buffer.Reference);
}

// 825128b8
FBrushSceneProxy::FBrushSceneProxy(const UBrushComponent* component, ABrush* owner)
    : FPrimitiveSceneProxy(component), WireIndexBuffer(component->Brush), WireVertexBuffer(component->Brush),
      ConvexVertexFactory(&ConvexVertexBuffer), LocalToWorld(component->LocalToWorld), WorldToLocal(component->WorldToLocal), bStaticBrush(0),
      bVolume(0), bBuilder(0), bCurrentBuilder(0), bSelected(0), bCollideActors(component->CollideActors),
      bBlockZeroExtent(component->BlockZeroExtent), bBlockNonZeroExtent(component->BlockNonZeroExtent),
      bBlockRigidBody(component->BlockRigidBody), WireColor(GEngine->C_BrushWire)
{
    if (owner) {
        if (!GEngine->ShouldDrawBrushWireframe(owner))
            return;
        bSelected = IsSelectedActor(owner);
        bStaticBrush = owner->IsStaticBrush();
        bVolume = owner->IsVolumeBrush();
        bBuilder = owner->IsABuilderBrush();
        bCurrentBuilder = owner->IsCurrentBuilderBrush();
        WireColor = owner->GetWireColor();
        // the builder brush belongs to no level
        if (bCurrentBuilder)
            LevelColor = WireColor;
        else if (const ULevelStreaming* level = GetStreamingLevel(owner->Outer))
            LevelColor = level->DrawColor;
    }
    GEngine->GetPropertyColorationColor(const_cast<UBrushComponent*>(component), PropertyColor);

    const TArray<FKConvexElem>& hulls = component->BrushAggGeom.ConvexElems;
    for (INT i = 0; i < hulls.Num(); i++)
        AddSolidConvex(hulls(i), ConvexVertexBuffer.Vertices, ConvexIndexBuffer.Indices);

    BrushDepthPriorityGroup = bBuilder || bSelected ? static_cast<BYTE>(SDPG_Foreground) : static_cast<BYTE>(component->DepthPriorityGroup);

    constexpr BYTE stride = sizeof(FModelWireVertex);
    FLocalVertexFactory::FDataType data;
    data.Position = {&WireVertexBuffer, 0x00, stride, VET_Float3};
    for (BYTE i = 0; i < 3; i++)
        data.TangentBasis[i] = {&WireVertexBuffer, static_cast<BYTE>(0x0c + i * sizeof(FPackedNormal)), stride, VET_PackedNormal};
    SetVertexFactoryData(&VertexFactory, data);
}
// 82512d88
FBrushSceneProxy::~FBrushSceneProxy()
{
    VertexFactory.Release();
    WireIndexBuffer.Release();
    WireVertexBuffer.Release();
    ConvexVertexBuffer.Release();
    ConvexIndexBuffer.Release();
    ConvexVertexFactory.Release();
}
// 825134a0
UBOOL FBrushSceneProxy::CreateRenderThreadResources()
{
    VertexFactory.Init();
    WireIndexBuffer.Init();
    WireVertexBuffer.Init();
    if (ConvexVertexBuffer.Vertices.Num() > 0 && ConvexIndexBuffer.Indices.Num() > 0) {
        ConvexVertexBuffer.Init();
        ConvexIndexBuffer.Init();
        ConvexVertexFactory.Init();
    }
    return 1;
}
// 82513360
FPrimitiveViewRelevance FBrushSceneProxy::GetViewRelevance(const FSceneView* view)
{
    const QWORD flags = view->Family->ShowFlags;
    FPrimitiveViewRelevance relevance;
    // the collision views show volumes even where they are hidden
    if (bVolume && (flags & SHOW_CollisionAny) && (flags & (SHOW_Game | SHOW_Volumes))) {
        relevance.bDynamicRelevance = 1;
        relevance.bWorldDPG = 1;
        relevance.bForceDirectionalLight = 1;
        return relevance;
    }
    if (IsShown(view)) {
        const UBOOL bBrushView = (flags & SHOW_BSP) && (flags & SHOW_Brushes);
        const UBOOL bCollisionView = (flags & SHOW_CollisionShapes) && bCollideActors;
        relevance.bDynamicRelevance = bVolume || bBrushView || bCollisionView;
    }
    relevance.SetDPG(BrushDepthPriorityGroup, 1);
    return relevance;
}

UBOOL FBrushSceneProxy::IsShownAsCollision(QWORD showFlags) const
{
    return ((showFlags & SHOW_CollisionNonZeroExtent) && bBlockNonZeroExtent && bCollideActors) ||
           ((showFlags & SHOW_CollisionZeroExtent) && bBlockZeroExtent && bCollideActors) ||
           ((showFlags & SHOW_CollisionRigidBody) && bBlockRigidBody);
}
void FBrushSceneProxy::DrawConvexParts(FPrimitiveDrawInterface* pdi, QWORD showFlags) const
{
    const INT vertices = ConvexVertexBuffer.Vertices.Num(), indices = ConvexIndexBuffer.Indices.Num();
    if (vertices <= 0 || indices <= 0)
        return;
    const UMaterial* material = showFlags & SHOW_LitModes ? GEngine->LevelColorationLitMaterial : GEngine->LevelColorationUnlitMaterial;
    const FColoredMaterialInstance colored(material->GetInstance(bSelected), MakeLinearColor(GEngine->C_VolumeCollision));
    FMeshElement mesh;
    mesh.IndexBuffer = &ConvexIndexBuffer;
    mesh.VertexFactory = &ConvexVertexFactory;
    mesh.MaterialInstance = &colored;
    mesh.LocalToWorld = LocalToWorld;
    mesh.WorldToLocal = MatrixInverse(LocalToWorld);
    mesh.PreviousLocalToWorld = LocalToWorld;
    mesh.NumPrimitives = indices / 3;
    mesh.MaxVertexIndex = vertices - 1;
    mesh.ReverseCulling = MatrixDeterminant(LocalToWorld) < 0.f;
    mesh.DepthPriorityGroup = SDPG_World;
    pdi->DrawMesh(mesh);
}
void FBrushSceneProxy::DrawEdges(FPrimitiveDrawInterface* pdi, QWORD showFlags) const
{
    if (!WireIndexBuffer.NumEdges || !WireVertexBuffer.NumVertices)
        return;
    const FColor& color = showFlags & SHOW_PropertyColoration ? PropertyColor : showFlags & SHOW_LevelColoration ? LevelColor : WireColor;
    const FColoredMaterialInstance colored(GEngine->SolidColorMaterial->GetInstance(0),
                                           GetSelectionColor(MakeLinearColor(color), (showFlags & SHOW_Selection) && bSelected));
    FMeshElement mesh;
    mesh.IndexBuffer = &WireIndexBuffer;
    mesh.VertexFactory = &VertexFactory;
    mesh.MaterialInstance = &colored;
    mesh.LocalToWorld = LocalToWorld;
    mesh.WorldToLocal = WorldToLocal;
    mesh.PreviousLocalToWorld = LocalToWorld;
    mesh.NumPrimitives = WireIndexBuffer.NumEdges;
    mesh.MaxVertexIndex = WireVertexBuffer.NumVertices - 1;
    mesh.CastShadow = 0;
    mesh.Type = PT_LineList;
    mesh.DepthPriorityGroup = BrushDepthPriorityGroup;
    pdi->DrawMesh(mesh);
}
// 82512ee0
void FBrushSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE)
{
    const QWORD flags = view->Family->ShowFlags;
    if (!(flags & SHOW_CollisionAny))
        DrawEdges(pdi, flags);
    else if (IsShownAsCollision(flags))
        DrawConvexParts(pdi, flags);
}

// 825141b8: the radius reaches to the corner that is farthest from the middle of the box
FBoxSphereBounds PointBounds(const TArray<FVector>& points)
{
    FVector low = MakeVector(0.f, 0.f, 0.f), high = low;
    for (INT i = 0; i < points.Num(); i++) {
        const FVector& p = points(i);
        low = i ? MakeVector(std::min(low.X, p.X), std::min(low.Y, p.Y), std::min(low.Z, p.Z)) : p;
        high = i ? MakeVector(std::max(high.X, p.X), std::max(high.Y, p.Y), std::max(high.Z, p.Z)) : p;
    }
    FBoxSphereBounds bounds;
    bounds.BoxExtent = (high - low) * 0.5f;
    bounds.Origin = low + bounds.BoxExtent;
    bounds.SphereRadius = 0.f;
    for (INT i = 0; i < points.Num(); i++) {
        const FVector away = points(i) - bounds.Origin;
        bounds.SphereRadius = std::max(bounds.SphereRadius, std::sqrt(Dot(away, away)));
    }
    return bounds;
}
}

// 82513630
FPrimitiveSceneProxy* UBrushComponent::CreateSceneProxy()
{
    ABrush* const owner = Cast<ABrush>(Owner);
    if (owner && !GEngine->ShouldDrawBrushWireframe(owner))
        return nullptr;
    return new FBrushSceneProxy(this, owner);
}
// 82513738: the console has the shapes of a volume in the cooked package
void UBrushComponent::PreSave()
{
    Super::PreSave();
    if (IsTemplate(this, RF_ArchetypeObject | RF_ClassDefaultObject) || !Owner || !Owner->IsVolumeBrush())
        return;
    if (static_cast<const UPackage*>(GetOutermost())->PackageFlags & PKG_Cooked)
        return;
    BuildSimpleBrushCollision();
    BuildPhysBrushData();
}
// 825137e8
UBOOL UBrushComponent::IsValidComponent() const { return Brush && Super::IsValidComponent(); }
// 82513b18
void UBrushComponent::UpdateBounds()
{
    if (!Brush || !Brush->Polys || !Brush->Polys->Element.Num()) {
        Super::UpdateBounds();
        return;
    }
    TArray<FVector> points;
    const TArray<FPoly>& polys = Brush->Polys->Element;
    for (INT i = 0; i < polys.Num(); i++)
        for (INT corner = 0; corner < polys(i).Vertices.Num(); corner++)
            AddVertexIfNotPresent(points, polys(i).Vertices(corner));
    Bounds = TransformBounds(PointBounds(points), LocalToWorld);
}
// 82513830: 0 for a hit. it is taken back like that of a static mesh, but by one unit at most.
UBOOL UBrushComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    FMatrix transform;
    FVector scale;
    GetTransformAndScale(this, transform, scale);
    if (AggregateLineCheck(BrushAggGeom, result, transform, scale, end, start, extent, traceFlags & TRACE_SingleResult))
        return 1;
    const FVector way = end - start;
    const FLOAT oneOverLength = 1.f / std::sqrt(Dot(way, way)), least = oneOverLength * 0.1f;
    const FLOAT back = least > 0.1f ? least : oneOverLength > 0.1f ? 0.1f : oneOverLength;
    const FLOAT time = result.Time - back;
    result.Time = time < 0.f ? 0.f : time < 1.f ? time : 1.f;
    result.Location = start + way * result.Time;
    result.Component = this;
    result.Actor = Owner;
    result.PhysMaterial = PhysMaterialOverride;
    return 0;
}
// 82513ab0
UBOOL UBrushComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD)
{
    FMatrix transform;
    FVector scale;
    GetTransformAndScale(this, transform, scale);
    if (AggregatePointCheck(BrushAggGeom, result, transform, scale, location, extent))
        return 1;
    result.Component = this;
    result.Actor = Owner;
    result.PhysMaterial = PhysMaterialOverride;
    return 0;
}

// 823242d8: a brush that is part of the level's geometry
UBOOL AActor::IsStaticBrush() const { return IsBrush() && bStatic && !IsVolumeBrush(); }
// 82322bd0
UBOOL ABrush::IsCurrentBuilderBrush() const { return !GIsGame && Cast<ABrush>(GWorld->PersistentLevel->Actors(1)) == this; }
// 82322d00
FColor ABrush::GetWireColor() const
{
    if (IsStaticBrush()) {
        if (bColored)
            return BrushColor;
        if (CsgOper == CSG_Subtract)
            return GEngine->C_SubtractWire;
        if (CsgOper != CSG_Add)
            return GEngine->C_BrushWire;
        if (PolyFlags & PF_Portal)
            return GEngine->C_SemiSolidWire;
        if (PolyFlags & PF_NotSolid)
            return GEngine->C_NonSolidWire;
        if (PolyFlags & PF_Semisolid)
            return GEngine->C_ScaleBoxHi;
        return GEngine->C_AddWire;
    }
    if (IsVolumeBrush())
        return bColored ? BrushColor : GEngine->C_Volume;
    return GEngine->C_BrushWire;
}

// 8252d370: around the corners of all polygons
void BuildModelBound(UModel* model)
{
    if (!model->Polys || !model->Polys->Element.Num())
        return;
    TArray<FVector> points;
    for (INT i = 0; i < model->Polys->Element.Num(); i++) {
        const auto& vertices = model->Polys->Element(i).Vertices;
        for (INT j = 0; j < vertices.Num(); j++)
            AddVertexIfNotPresent(points, vertices(j));
    }
    model->Bounds = PointBounds(points);
}
