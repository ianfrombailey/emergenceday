// the solid geometry of a level as it is drawn: its bounds, the triangles of picked surfaces and the volumes of its shadows.
#include "UnAnim.h"
#include "UnMatrix.h"
#include "UnDecalRender.h"
#include "UnHitProxies.h"
#include "UnModel.h"
#include "UnParticle.h"
#include "UnParticleRender.h"
#include "UnShadowVolume.h"
#include "UnSkeletalMesh.h"
#include "UnTerrainRender.h"
#include "UnVertexFactory.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

const ULevelStreaming* GetStreamingLevel(const UObject* level); // 825a2100

namespace {
// indices that are filled while a frame is drawn, 0x30 bytes, vtable 82109438
class FModelDynamicIndexBuffer final : public FIndexBuffer {
public:
    explicit FModelDynamicIndexBuffer(DWORD totalIndices); // 825c5da0
    ~FModelDynamicIndexBuffer() override { ReleaseRHI(); }
    // zone -1 stands for all of them, 825c5e80
    void AddNode(const UModel* model, INT node, INT zone);
    // draws what was added since the last call, 825c5ff8
    void Draw(const UModelComponent* component, BYTE depthPriorityGroup, const FMaterialInstance* material,
              const FLightCacheInterface* lightCache, FPrimitiveDrawInterface* pdi, FPrimitiveSceneInfo* sceneInfo,
              const FLinearColor& levelColor, const FLinearColor& propertyColor);

private:
    void BeginBatch(); // 825c6148

    DWORD FirstIndex = 0;     // 0x18
    DWORD NextIndex = 0;      // 0x1c
    DWORD MinVertexIndex = 0; // 0x20
    DWORD MaxVertexIndex = 0; // 0x24
    DWORD TotalIndices;       // 0x28
    DWORD* Index = nullptr;   // 0x2c, the place of the next one
};

FModelDynamicIndexBuffer::FModelDynamicIndexBuffer(DWORD totalIndices) : TotalIndices(totalIndices)
{
    SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(DWORD), totalIndices * sizeof(DWORD)));
    BeginBatch();
}
void FModelDynamicIndexBuffer::BeginBatch()
{
    if (NextIndex >= TotalIndices)
        return;
    Index = static_cast<DWORD*>(RHILockIndexBuffer(static_cast<FRHIBuffer*>(IndexBufferRHI), FirstIndex * sizeof(DWORD),
                                                   (TotalIndices - FirstIndex) * sizeof(DWORD)));
    MinVertexIndex = 0x7fffffff;
    MaxVertexIndex = 0;
}
void FModelDynamicIndexBuffer::AddNode(const UModel* model, INT nodeIndex, INT zone)
{
    const FBspNode& node = model->Nodes(nodeIndex);
    const DWORD corners = node.NumVertices;
    // the vertices of the other side stand behind those of the first
    const DWORD sides = model->Surfs(node.iSurf).PolyFlags & PF_TwoSided ? 2 : 1;
    for (DWORD side = 0; side < sides; side++) {
        if (zone != -1 && node.iZone[1 - side] != zone)
            continue;
        const DWORD first = node.iVertexIndex + corners * side;
        for (DWORD corner = 2; corner < corners; corner++) {
            *Index++ = first;
            *Index++ = first + corner;
            *Index++ = first + corner - 1;
            NextIndex += 3;
        }
        MinVertexIndex = std::min(MinVertexIndex, first);
        MaxVertexIndex = std::max(MaxVertexIndex, first + corners - 1);
    }
}
void FModelDynamicIndexBuffer::Draw(const UModelComponent* component, BYTE depthPriorityGroup, const FMaterialInstance* material,
                                    const FLightCacheInterface* lightCache, FPrimitiveDrawInterface* pdi, FPrimitiveSceneInfo* sceneInfo,
                                    const FLinearColor& levelColor, const FLinearColor& propertyColor)
{
    if (NextIndex <= FirstIndex)
        return;
    RHIUnlockBuffer(static_cast<FRHIBuffer*>(IndexBufferRHI));
    FMeshElement mesh;
    mesh.IndexBuffer = this;
    mesh.VertexFactory = &static_cast<const UModel*>(component->Model)->VertexFactory;
    mesh.MaterialInstance = material;
    mesh.LightCacheInterface = lightCache;
    mesh.LocalToWorld = component->LocalToWorld;
    mesh.WorldToLocal = component->WorldToLocal;
    mesh.PreviousLocalToWorld = component->PreviousLocalToWorld;
    mesh.FirstIndex = FirstIndex;
    mesh.NumPrimitives = (NextIndex - FirstIndex) / 3;
    mesh.MinVertexIndex = MinVertexIndex;
    mesh.MaxVertexIndex = MaxVertexIndex;
    mesh.DepthPriorityGroup = depthPriorityGroup;
    DrawRichMesh(pdi, mesh, {1.f, 1.f, 1.f, 1.f}, levelColor, propertyColor, 0, sceneInfo, 0);
    FirstIndex = NextIndex;
    BeginBatch();
}

UBOOL IsUnlitTranslucent(const UMaterial* material)
{
    return material && material->LightingModel == MLM_Unlit && material->BlendMode != BLEND_Opaque && material->BlendMode != BLEND_Masked;
}
const UMaterial* ElementMaterial(const UModelComponent* component, INT index)
{
    UMaterialInstance* const material = static_cast<const FModelElement*>(component->Elements(index))->Material;
    return material ? material->GetMaterial() : nullptr;
}
}

// 825c55a0: the nodes that look away from the light, once where they are and once pushed away, and walls between the two along the
// edges where they end
void BuildShadowVolumeIndices(const UModelComponent* component, TArray<WORD>& indices, const FPlane& light)
{
    const UModel* const model = static_cast<const UModel*>(component->Model);
    const FMatrix& m = component->WorldToLocal;
    const auto toLocal = [&](FLOAT x, FLOAT y, FLOAT z, FLOAT w) { return y * light.Y + w * light.W + x * light.X + z * light.Z; };
    const FLOAT x = toLocal(m.XPlane.X, m.YPlane.X, m.ZPlane.X, m.WPlane.X), y = toLocal(m.XPlane.Y, m.YPlane.Y, m.ZPlane.Y, m.WPlane.Y),
                z = toLocal(m.XPlane.Z, m.YPlane.Z, m.ZPlane.Z, m.WPlane.Z), w = toLocal(m.XPlane.W, m.YPlane.W, m.ZPlane.W, m.WPlane.W);
    const auto nodeOf = [&](INT i) -> const FBspNode& { return model->Nodes(static_cast<WORD>(reinterpret_cast<const TArray<WORD>&>(component->Nodes)(i))); };
    const INT numNodes = component->Nodes.Num();
    const INT pushed = static_cast<WORD>(model->Points.Num());
    const auto add = [&](std::initializer_list<INT> list) {
        for (INT index : list)
            indices.AddItem(static_cast<WORD>(index));
    };

    indices.Empty();
    TArray<UBOOL> isBehind;
    isBehind.AddZeroed(numNodes);
    for (INT i = 0; i < numNodes; i++) {
        const FPlane& plane = nodeOf(i).Plane;
        isBehind(i) = std::signbit(plane.X * x + plane.Z * z + plane.Y * y - plane.W * w);
    }
    for (INT i = 0; i < numNodes; i++) {
        const FBspNode& node = nodeOf(i);
        if (!isBehind(i) || (model->Surfs(node.iSurf).PolyFlags & PF_TwoSided))
            continue;
        for (INT corner = 2; corner < node.NumVertices; corner++) {
            const INT v0 = model->Verts(node.iVertPool).pVertex, v1 = model->Verts(node.iVertPool + corner - 1).pVertex,
                      v2 = model->Verts(node.iVertPool + corner).pVertex;
            add({v0, v1, v2, v0 + pushed, v2 + pushed, v1 + pushed});
        }
    }
    for (INT i = 0; i < component->Edges.Num(); i++) {
        const FMeshEdge& edge = model->Edges(component->Edges(i));
        const auto sideOf = [&](INT face) -> const FBspNode* {
            const FBspNode* const node = edge.Faces[face] == -1 ? nullptr : &model->Nodes(edge.Faces[face]);
            return node && node->ComponentIndex == static_cast<WORD>(component->ComponentIndex) ? node : nullptr;
        };
        // a node of another component counts as one that looks at the light
        const FBspNode* const first = sideOf(0);
        const FBspNode* const second = sideOf(1);
        const UBOOL firstBehind = first && isBehind(first->ComponentNodeIndex), secondBehind = second && isBehind(second->ComponentNodeIndex);
        if (firstBehind == secondBehind)
            continue;
        const INT start = edge.Vertices[firstBehind ? 0 : 1], end = edge.Vertices[firstBehind ? 1 : 0];
        add({start, start + pushed, end + pushed, end + pushed, end, start});
    }
}

// 825c7800
UBOOL UModelComponent::HasUnlitDistortion() const
{
    for (INT i = 0; i < Elements.Num(); i++) {
        const UMaterial* const material = ElementMaterial(this, i);
        if (IsUnlitTranslucent(material) && material->bUsesDistortion)
            return 1;
    }
    return 0;
}
// 825c78a8
UBOOL UModelComponent::HasUnlitTranslucency() const
{
    for (INT i = 0; i < Elements.Num(); i++)
        if (IsUnlitTranslucent(ElementMaterial(this, i)))
            return 1;
    return 0;
}
// 825c7560
void UModelComponent::UpdateBounds()
{
    const UModel* const model = static_cast<const UModel*>(Model);
    if (!model) {
        Super::UpdateBounds();
        return;
    }
    FBox box{};
    const auto& nodes = reinterpret_cast<const TArray<WORD>&>(Nodes);
    for (INT i = 0; i < nodes.Num(); i++) {
        const FBspNode& node = model->Nodes(nodes(i));
        for (INT corner = 0; corner < node.NumVertices; corner++)
            AddPoint(box, model->Points(model->Verts(node.iVertPool + corner).pVertex));
    }
    Bounds = BoxBounds(TransformBox(box, LocalToWorld));
}

// 825c4c20: the device reads the vertices where they are
void FModelVertexBuffer::InitRHI()
{
    if (Vertices.Num())
        SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(Vertices.Num() * sizeof(FModelVertex), Vertices.GetData()));
}
// 825c4cd8
void FModelShadowVertexBuffer::InitRHI()
{
    const INT numPoints = Model->Points.Num();
    if (numPoints <= 0)
        return;
    NumVertices = numPoints * 2;
    VertexFactory.BaseExtrusion = 0.f;
    FSkinShadowVertexBuffer::InitRHI();
    Update(Model->Points.GetData(), numPoints, sizeof(FVector));
}

namespace {
constexpr QWORD SHOW_CollisionViews = QWORD(7) << 16; // the views that show only what blocks something
constexpr QWORD SHOW_SelectedSurfaces = QWORD(1) << 36, SHOW_BSPFlag = QWORD(1) << 40, SHOW_BSPTriangles = QWORD(1) << 45;
constexpr QWORD SHOW_LitModes = SHOW_Lit | SHOW_Lighting;
constexpr QWORD SHOW_SpecialModes = (QWORD(1) << 59) | (QWORD(1) << 47) | 0x84c80 | SHOW_CollisionViews;
constexpr DWORD PF_Selected = 0x02000000, PF_HiddenSurface = 0x04000000;
constexpr FLOAT HalfWorldMax = 524288.f;

// the level is drawn anew each frame when the view does not show its materials with light
UBOOL IsDynamicView(QWORD flags)
{
    return (flags & SHOW_SelectedSurfaces) || (flags & SHOW_LitModes) != SHOW_LitModes || (flags & SHOW_SpecialModes);
}

// 82132e28
class HModel final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HModel, HHitProxy)
    explicit HModel(UModel* model) : Model(model) {}
    void Serialize(FArchive& ar) override { SerializeObject(ar, Model); }

    UModel* Model; // 0x10
};

// vtable 82132e38
struct FModelSceneProxy final : FPrimitiveSceneProxy {
    explicit FModelSceneProxy(const UModelComponent* component); // 825c61b0, the destructor is 825c7460
    HHitProxy* CreateHitProxies(const UPrimitiveComponent* component, TArray<TRefCountPtr<HHitProxy>>& hitProxies) override; // 825c6418
    void DrawStaticElements(FStaticPrimitiveDrawInterface* pdi) override;                                                    // 825c6ca0
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override;         // 825c67d0
    void DrawDecalElements(FCommandContextRHI* context, FPrimitiveDrawInterface* opaquePDI, FPrimitiveDrawInterface* translucentPDI,
                           const FSceneView* view, BYTE depthPriorityGroup, UBOOL bTranslucentReceiverPass) override; // 825c64d0
    void DrawShadowVolumes(FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light,
                           BYTE depthPriorityGroup) override;                 // 825c6e90
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override; // 825c6fa8
#if defined(__vita__)
    UBOOL GetOccluder(const FMeshElement& mesh, FOccluderTriangles& triangles) const override
    {
        const TArray<FModelVertex>& vertices = GetModel()->VertexBuffer.Vertices;
        const auto& buffer = *static_cast<const FRawIndexBuffer32*>(mesh.IndexBuffer);
        const TArray<INT>& indices = buffer.Indices;
        const TArray<WORD>& narrow = buffer.NarrowIndices;
        if (vertices.Num() && narrow.Num()) {
            triangles = {reinterpret_cast<const BYTE*>(&vertices(0)), sizeof(FModelVertex), vertices.Num(), &narrow(0), narrow.Num(), 0,
                         buffer.GetBaseVertex(static_cast<INT>(mesh.FirstIndex))};
            return 1;
        }
        if (!vertices.Num() || !indices.Num())
            return 0;
        triangles = {reinterpret_cast<const BYTE*>(&vertices(0)), sizeof(FModelVertex), vertices.Num(), &indices(0), indices.Num(), 1};
        return 1;
    }
#endif
    void GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped) override; // 825c70e0
    void OnDetachLight(const FLightSceneInfo* light) override { ShadowVolumeCache.Remove(light); }                         // 825c71a8
    DWORD GetMemoryFootprint() const override // 825c71b0
    {
        return sizeof(*this) + Elements.ArrayMax * sizeof(FElementInfo) + Owners.ArrayMax * sizeof(const AActor*);
    }

private:
    // the material and the baked light of an element, vtable 82132e6c
    struct FElementInfo final : FLightCacheInterface {
        explicit FElementInfo(const FModelElement& element);                         // 825c71d0
        FLightInteraction GetInteraction(const FLightSceneInfo* light) const override; // 825c7380
        FLightMap* GetLightMap() const override { return LightMap; }

        UMaterialInstance* Material;                 // 0x04
        TMap<FGuid, FLightInteraction> Interactions; // 0x08
        FLightMap* LightMap;                         // 0x1c
        FBoxSphereBounds Bounds;                     // 0x20
    };

    const FModelElement& GetElement(INT index) const { return *static_cast<const FModelElement*>(Component->Elements(index)); }
    UModel* GetModel() const { return static_cast<UModel*>(Component->Model); }
    FMeshElement MakeElement(INT index, BYTE depthPriorityGroup) const;
    void DrawSurfaces(FPrimitiveDrawInterface* pdi, BYTE depthPriorityGroup, const FLinearColor& levelColor);

    FShadowVolumeCache ShadowVolumeCache;    // 0x28
    const UModelComponent* Component;        // 0x58
    TArray<FElementInfo> Elements;           // 0x5c
    FColor LevelColor{255, 255, 255, 255};    // 0x68
    FColor PropertyColor{255, 255, 255, 255}; // 0x6c
    // 0x70, in this order from the top bit
    BITFIELD bTranslucent : 1;
    BITFIELD bDistortion : 1;
    BITFIELD bUsesSceneColor : 1;
    BITFIELD bHasLightMap : 1;
};

FModelSceneProxy::FElementInfo::FElementInfo(const FModelElement& element)
    : Material(element.Material ? element.Material : GEngine->DefaultMaterial), LightMap(element.LightMap), Bounds(BoxBounds(element.BoundingBox))
{
    for (INT i = 0; i < element.IrrelevantLights.Num(); i++)
        Interactions.Set(element.IrrelevantLights(i), FLightInteraction{LIT_CachedIrrelevant});
    if (LightMap)
        for (INT i = 0; i < LightMap->LightGuids.Num(); i++)
            Interactions.Set(LightMap->LightGuids(i), FLightInteraction{LIT_CachedLightMap});
    for (INT i = 0; i < element.ShadowMaps.Num(); i++) {
        const auto* shadowMap = static_cast<const UShadowMap2D*>(element.ShadowMaps(i));
        if (shadowMap && shadowMap->Texture)
            Interactions.Set(shadowMap->LightGuid, FLightInteraction{LIT_CachedShadowMap2D, shadowMap->Texture, nullptr,
                                                                     shadowMap->CoordinateScale, shadowMap->CoordinateBias});
    }
}
FLightInteraction FModelSceneProxy::FElementInfo::GetInteraction(const FLightSceneInfo* light) const
{
    const FLightInteraction* interaction = Interactions.Find(light->LightmapGuid);
    if (!interaction)
        interaction = Interactions.Find(light->LightGuid);
    if (interaction)
        return *interaction;
    return FLightInteraction{light->AffectsBounds(Bounds) ? LIT_Uncached : LIT_CachedIrrelevant};
}

FModelSceneProxy::FModelSceneProxy(const UModelComponent* component)
    : FPrimitiveSceneProxy(component), Component(component), bTranslucent(component->HasUnlitTranslucency()),
      bDistortion(component->HasUnlitDistortion()), bUsesSceneColor(bTranslucent && component->UsesSceneColor()), bHasLightMap(0)
{
    Elements.Empty(component->Elements.Num());
    for (INT i = 0; i < component->Elements.Num(); i++) {
        const INT index = Elements.AddItem(FElementInfo(GetElement(i)));
        if (Elements(index).GetLightMap())
            bHasLightMap = 1;
    }
    if (const ULevel* level = Cast<ULevel>(component->Model->Outer))
        if (const ULevelStreaming* streaming = GetStreamingLevel(level))
            LevelColor = streaming->DrawColor;
    GEngine->GetPropertyColorationColor(const_cast<UModelComponent*>(component), PropertyColor);
}

HHitProxy* FModelSceneProxy::CreateHitProxies(const UPrimitiveComponent*, TArray<TRefCountPtr<HHitProxy>>& hitProxies)
{
    HHitProxy* const hitProxy = new HModel(GetModel());
    hitProxies.AddItem(hitProxy);
    return hitProxy;
}

FMeshElement FModelSceneProxy::MakeElement(INT index, BYTE depthPriorityGroup) const
{
    const FModelElement& element = GetElement(index);
    FMeshElement mesh;
    mesh.IndexBuffer = element.IndexBuffer;
    mesh.VertexFactory = &GetModel()->VertexFactory;
    mesh.MaterialInstance = Elements(index).Material->GetInstance(0);
    mesh.LightCacheInterface = &Elements(index);
    mesh.LocalToWorld = Component->LocalToWorld;
    mesh.WorldToLocal = Component->WorldToLocal;
    mesh.PreviousLocalToWorld = Component->PreviousLocalToWorld;
    mesh.FirstIndex = element.FirstIndex;
    mesh.NumPrimitives = element.NumTriangles;
    mesh.MinVertexIndex = element.MinVertexIndex;
    mesh.MaxVertexIndex = element.MaxVertexIndex;
    mesh.DepthPriorityGroup = depthPriorityGroup;
    return mesh;
}

void FModelSceneProxy::DrawStaticElements(FStaticPrimitiveDrawInterface* pdi)
{
    if (bUseViewOwnerDepthPriorityGroup)
        return;
    pdi->SetHitProxy(new HModel(GetModel()));
    for (INT i = 0; i < Elements.Num(); i++)
        if (GetElement(i).NumTriangles)
            pdi->DrawMesh(MakeElement(i, DepthPriorityGroup), 0.f, HalfWorldMax);
}

// each element once with the surfaces that are not selected and once with those that are
void FModelSceneProxy::DrawSurfaces(FPrimitiveDrawInterface* pdi, BYTE depthPriorityGroup, const FLinearColor& levelColor)
{
    DWORD numIndices = 0;
    for (INT i = 0; i < Elements.Num(); i++)
        numIndices += GetElement(i).NumTriangles * 3;
    if (!numIndices)
        return;
    const UModel* const model = GetModel();
    FModelDynamicIndexBuffer indices(numIndices);
    for (INT i = 0; i < Elements.Num(); i++) {
        const FModelElement& element = GetElement(i);
        if (!element.NumTriangles)
            continue;
        for (DWORD bSelected = 0; bSelected < 2; bSelected++) {
            for (INT k = 0; k < element.Nodes.Num(); k++) {
                const INT node = element.Nodes(k);
                const DWORD polyFlags = model->Surfs(model->Nodes(node).iSurf).PolyFlags;
                if (!(polyFlags & PF_HiddenSurface) && ((polyFlags & PF_Selected) != 0) == (bSelected != 0))
                    indices.AddNode(model, node, Component->ZoneIndex);
            }
            indices.Draw(Component, depthPriorityGroup, Elements(i).Material->GetInstance(bSelected), &Elements(i), pdi, PrimitiveSceneInfo,
                         levelColor, MakeLinearColor(PropertyColor));
        }
    }
}
void FModelSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup)
{
    const QWORD flags = view->Family->ShowFlags;
    if (!(flags & SHOW_BSPTriangles) || !(flags & SHOW_BSPFlag) || !IsDynamicView(flags) || GetDepthPriorityGroup(view) != depthPriorityGroup)
        return;
    const FLinearColor levelColor = MakeLinearColor(flags & SHOW_CollisionViews ? GEngine->C_BSPCollision : LevelColor);
    if (flags & SHOW_SelectedSurfaces) {
        DrawSurfaces(pdi, depthPriorityGroup, levelColor);
        return;
    }
    constexpr FLinearColor white{1.f, 1.f, 1.f, 1.f};
    for (INT i = 0; i < Elements.Num(); i++)
        if (GetElement(i).NumTriangles)
            DrawRichMesh(pdi, MakeElement(i, depthPriorityGroup), white, levelColor, white, 0, PrimitiveSceneInfo, 0);
}

void FModelSceneProxy::DrawDecalElements(FCommandContextRHI* context, FPrimitiveDrawInterface* opaquePDI, FPrimitiveDrawInterface* translucentPDI,
                                         const FSceneView* view, BYTE depthPriorityGroup, UBOOL bTranslucentReceiverPass)
{
    if ((bTranslucentReceiverPass != 0) != (bTranslucent != 0))
        return;
    const auto renderData = [](const FDecalInteraction* decal) { return static_cast<const FDecalRenderData*>(decal->RenderData); };
    TArray<const FDecalInteraction*> drawn;
    for (INT i = 0; i < Decals.Num(); i++)
        if (Decals(i)->DecalState.Modes[1] == depthPriorityGroup && renderData(Decals(i))->NumTriangles > 0)
            drawn.AddItem(Decals(i));
    std::sort(drawn.GetData(), drawn.GetData() + drawn.Num(),
              [](const FDecalInteraction* a, const FDecalInteraction* b) { return a->DecalState.SortOrder < b->DecalState.SortOrder; }); // 825c8d40

    for (INT i = 0; i < drawn.Num(); i++) {
        const FDecalState& state = drawn(i)->DecalState;
        const FDecalRenderData& data = *renderData(drawn(i));
        FMeshElement mesh;
        mesh.IndexBuffer = &data.IndexBuffer;
        mesh.VertexFactory = &data.VertexFactory;
        mesh.MaterialInstance = state.DecalMaterial->GetInstance(0);
        mesh.LightCacheInterface = data.LightCache;
        mesh.LocalToWorld = state.Matrices[1];
        mesh.WorldToLocal = state.Matrices[2];
        mesh.NumPrimitives = data.NumTriangles;
        mesh.MaxVertexIndex = data.Vertices.Num() - 1;
        mesh.DepthBias = state.DepthBias;
#if !defined(__vita__)
        // (the vita's slope offset speckles: RenderDecals pulls them instead)
        mesh.SlopeScaleDepthBias = state.SlopeScaleDepthBias;
#endif
        mesh.DepthPriorityGroup = GetDepthPriorityGroup(view);
        FPrimitiveDrawInterface* pdi = translucentPDI;
        if (!(state.Flags & 0x02)) {
            RHISetOpaqueBlendState(context);
            pdi = opaquePDI;
        }
        DrawRichMesh(pdi, mesh, {0.5f, 1.f, 0.5f, 1.f}, MakeLinearColor(LevelColor), MakeLinearColor(PropertyColor), 1, PrimitiveSceneInfo, 0);
    }
}

void FModelSceneProxy::DrawShadowVolumes(FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light,
                                         BYTE depthPriorityGroup)
{
    if (GetDepthPriorityGroup(view) != depthPriorityGroup)
        return;
    const FShadowVolumeCache::FVolume* volume = ShadowVolumeCache.Find(light);
    if (!volume) {
        TArray<WORD> indices;
        BuildShadowVolumeIndices(Component, indices, light->Position);
        volume = &ShadowVolumeCache.Add(light, indices);
    }
    if (volume->NumTriangles)
        FShadowVolumeCache::Draw(svdi, *volume, GetModel()->ShadowVertexBuffer.VertexFactory, Component->LocalToWorld);
}

FPrimitiveViewRelevance FModelSceneProxy::GetViewRelevance(const FSceneView* view)
{
    FPrimitiveViewRelevance relevance;
    if (!IsShown(view))
        return relevance;
    const QWORD flags = view->Family->ShowFlags;
    if ((flags & SHOW_BSPTriangles) && (flags & SHOW_BSPFlag)) {
        if (IsDynamicView(flags) || bUseViewOwnerDepthPriorityGroup)
            relevance.bDynamicRelevance = 1;
        else
            relevance.bStaticRelevance = 1;
        relevance.bTranslucentRelevance = bTranslucent;
        relevance.bDistortionRelevance = bDistortion;
        relevance.bUsesSceneColor = bUsesSceneColor;
        relevance.SetDPG(GetDepthPriorityGroup(view), 1);
    }
    relevance.bDecalRelevance = (flags & SHOW_Decals) && Decals.Num() > 0;
    return relevance;
}
void FModelSceneProxy::GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped)
{
    bDynamic = 1;
    bRelevant = Elements.Num() <= 0;
    bLightMapped = Elements.Num() > 0;
    for (INT i = 0; i < Elements.Num(); i++) {
        const INT type = Elements(i).GetInteraction(light).Type;
        if (type == LIT_CachedIrrelevant)
            continue;
        bRelevant = 1;
        if (type != LIT_CachedLightMap)
            bLightMapped = 0;
        if (type != LIT_Uncached)
            bDynamic = 0;
    }
}
}

// 825c7500
FPrimitiveSceneProxy* UModelComponent::CreateSceneProxy() { return new FModelSceneProxy(this); }

// 8252f798
void UModelComponent::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < Elements.Num(); i++) {
        FModelElement* const element = static_cast<FModelElement*>(Elements(i));
        AddReferencedObject(objects, element->Component);
        AddReferencedObject(objects, element->Material);
        for (INT k = 0; k < element->ShadowMaps.Num(); k++)
            AddReferencedObject(objects, element->ShadowMaps(k));
        if (element->LightMap)
            element->LightMap->AddReferencedObjects(objects);
    }
}
