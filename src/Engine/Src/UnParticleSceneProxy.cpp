// draws the emitters of a particle component on the rendering thread.
#include "UnMaterial.h"
#include "UnParticleRender.h"
#include "UnWorld.h"
#include "UnScenePrivate.h"
#include <algorithm>
#include <cmath>

// the resources of the copied data belong to the rendering thread as well
template<class T>
static void DestroyVertexFactory(T*& factory)
{
    if (factory) {
        factory->Release();
        delete factory;
        factory = nullptr;
    }
}
// 8246d578, 8246d528. two more buffers are freed in the original, nothing fills them
FDynamicSpriteEmitterData::~FDynamicSpriteEmitterData() { DestroyVertexFactory(VertexFactory); }
// 8246d390, 8246d340
FDynamicSubUVEmitterData::~FDynamicSubUVEmitterData() { DestroyVertexFactory(VertexFactory); }
// 8246d1b0, 8246d160
FDynamicBeam2EmitterData::~FDynamicBeam2EmitterData()
{
    appFree(VertexData);
    appFree(IndexData);
    DestroyVertexFactory(VertexFactory);
}
// 8246d080, 8246d030
FDynamicTrail2EmitterData::~FDynamicTrail2EmitterData()
{
    appFree(VertexData);
    appFree(IndexData);
    DestroyVertexFactory(VertexFactory);
}

// the edge of the world, for components that are never too far away
constexpr FLOAT WORLD_MAX = 524288.f;

// 82589d90
FParticleSystemSceneProxy::FParticleSystemSceneProxy(const UParticleSystemComponent* component)
    : FPrimitiveSceneProxy(component), Owner(component->Owner), bSelected(Owner && IsSelectedActor(Owner)),
      LocalToWorld(component->LocalToWorld), LocalToWorldDeterminant(component->LocalToWorldDeterminant),
      WorldToLocal(component->WorldToLocal), PreviousLocalToWorld(component->PreviousLocalToWorld),
      CullDistance(component->CullDistance > 0.f ? component->CullDistance : WORLD_MAX), Bounds(component->Bounds),
      bCastShadow(component->CastShadow), bHasTranslucency(component->HasUnlitTranslucency()),
      bHasDistortion(component->HasUnlitDistortion()), bUsesSceneColor(bHasTranslucency && component->UsesSceneColor()),
      LODMethod(component->LODMethod)
{
    const FMaterialInstance* wireframe = GEngine->WireframeMaterial->GetInstance(0);
    SelectedWireframeMaterial = new FColoredMaterialInstance(wireframe, GetSelectionColor({1.f, 0.f, 0.f, 1.f}, 1));
    DeselectedWireframeMaterial = new FColoredMaterialInstance(wireframe, GetSelectionColor({1.f, 0.f, 0.f, 1.f}, 0));
}
// 8258a088, 8258a038
FParticleSystemSceneProxy::~FParticleSystemSceneProxy()
{
    delete DynamicData;
    delete SelectedWireframeMaterial;
    delete DeselectedWireframeMaterial;
}

// 8258a820
void FParticleSystemSceneProxy::SetDynamicData(FParticleDynamicData* data)
{
    ReleaseRenderThreadResources();
    if (DynamicData != data)
        delete DynamicData;
    DynamicData = data;
    CreateRenderThreadResources();
}

template<class T, class FactoryType>
static void CreateVertexFactory(FactoryType*& factory)
{
    if (!factory) {
        factory = new T;
        factory->Init();
    }
}
// 8258a418
UBOOL FParticleSystemSceneProxy::CreateRenderThreadResources()
{
    if (!DynamicData)
        return 0;
    for (INT i = 0; i < DynamicData->Emitters.Num(); i++)
        if (FDynamicEmitterDataBase* data = DynamicData->Emitters(i))
            switch (data->Type) {
            case DET_Sprite: CreateVertexFactory<FParticleVertexFactory>(static_cast<FDynamicSpriteEmitterData*>(data)->VertexFactory); break;
            case DET_SubUV: CreateVertexFactory<FParticleSubUVVertexFactory>(static_cast<FDynamicSubUVEmitterData*>(data)->VertexFactory); break;
            case DET_Beam2: CreateVertexFactory<FParticleBeamTrailVertexFactory>(static_cast<FDynamicBeam2EmitterData*>(data)->VertexFactory); break;
            case DET_Trail2: CreateVertexFactory<FParticleBeamTrailVertexFactory>(static_cast<FDynamicTrail2EmitterData*>(data)->VertexFactory); break;
            default: break;
            }
    return 1;
}
static FVertexFactory* GetVertexFactory(const FDynamicEmitterDataBase* data)
{
    switch (data->Type) {
    case DET_Sprite: return static_cast<const FDynamicSpriteEmitterData*>(data)->VertexFactory;
    case DET_SubUV: return static_cast<const FDynamicSubUVEmitterData*>(data)->VertexFactory;
    case DET_Beam2: return static_cast<const FDynamicBeam2EmitterData*>(data)->VertexFactory;
    case DET_Trail2: return static_cast<const FDynamicTrail2EmitterData*>(data)->VertexFactory;
    default: return nullptr;
    }
}
// 8258a658
UBOOL FParticleSystemSceneProxy::ReleaseRenderThreadResources()
{
    if (!DynamicData)
        return 0;
    for (INT i = 0; i < DynamicData->Emitters.Num(); i++)
        if (const FDynamicEmitterDataBase* data = DynamicData->Emitters(i))
            if (FVertexFactory* factory = GetVertexFactory(data))
                factory->Release();
    return 1;
}
// 82590e08: with data of the last frame the owners are not counted, nothing sets that data though
DWORD FParticleSystemSceneProxy::GetMemoryFootprint() const
{
    if (LastDynamicData)
        return sizeof(*this) + sizeof(*LastDynamicData) + LastDynamicData->Emitters.ArrayMax * sizeof(FDynamicEmitterDataBase*);
    return sizeof(*this) + Owners.ArrayMax * sizeof(const AActor*);
}

// 82590e40
FPrimitiveViewRelevance FParticleSystemSceneProxy::GetViewRelevance(const FSceneView* view)
{
    FPrimitiveViewRelevance relevance;
    const QWORD flags = view->Family->ShowFlags;
    if (IsShown(view) && (flags & SHOW_Particles)) {
        relevance.bDynamicRelevance = 1;
        relevance.SetDPG(GetDepthPriorityGroup(view), 1);
        if (!(flags & SHOW_Wireframe) && (flags & SHOW_Lighting)) {
            relevance.bTranslucentRelevance = bHasTranslucency;
            relevance.bDistortionRelevance = bHasDistortion;
            relevance.bUsesSceneColor = bUsesSceneColor;
        }
        if (flags & SHOW_Bounds)
            relevance.bForegroundDPG = 1;
    }
    return relevance;
}

static FLOAT GetDistance(const FPlane& a, const FVector& b)
{
    const FLOAT x = a.X - b.X, y = a.Y - b.Y, z = a.Z - b.Z;
    return std::sqrt(x * x + z * z + y * y);
}
// 8258a0f0
void FParticleSystemSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg)
{
    if (!(view->Family->ShowFlags & SHOW_Particles))
        return;
    if (dpg == GetDepthPriorityGroup(view)) {
        if (DynamicData)
            for (INT i = 0; i < DynamicData->Emitters.Num(); i++)
                if (auto* data = static_cast<FDynamicSpriteEmitterDataBase*>(DynamicData->Emitters(i))) {
                    data->SceneProxy = this;
                    switch (data->Type) {
                    case DET_Sprite: RenderSprite(static_cast<FDynamicSpriteEmitterData*>(data), pdi, view, dpg); break;
                    case DET_SubUV: RenderSubUV(static_cast<FDynamicSubUVEmitterData*>(data), pdi, view, dpg); break;
                    case DET_Mesh: RenderMesh(static_cast<FDynamicMeshEmitterData*>(data), pdi, view, dpg); break;
                    case DET_Beam2: RenderBeam(static_cast<FDynamicBeam2EmitterData*>(data), pdi, view, dpg); break;
                    case DET_Trail2: RenderTrail(static_cast<FDynamicTrail2EmitterData*>(data), pdi, view, dpg); break;
                    }
                }
        if (LODMethod == PARTICLESYSTEMLODMETHOD_Automatic)
            PendingLODDistance = GetDistance(LocalToWorld.WPlane, view->ViewOrigin);
    }
    if (dpg == SDPG_Foreground && (view->Family->ShowFlags & SHOW_Bounds) && (GIsGame || !Owner || IsSelectedActor(Owner))) {
        const FVector x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
        const FColor boxColor{255, 72, 72, 255}, sphereColor{0, 255, 255, 255};
        DrawWireBox(pdi, FBox{Bounds.Origin - Bounds.BoxExtent, Bounds.Origin + Bounds.BoxExtent, 1}, boxColor, SDPG_Foreground);
        DrawWireCircle(pdi, Bounds.Origin, x, y, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
        DrawWireCircle(pdi, Bounds.Origin, x, z, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
        DrawWireCircle(pdi, Bounds.Origin, y, z, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
    }
}

// 825904f8
void FParticleSystemSceneProxy::GetAxisLockVectors(const FDynamicSpriteEmitterDataBase& data, FVector& up, FVector& right) const
{
    const FMatrix& m = data.bUseLocalSpace ? LocalToWorld : MatrixIdentity;
    const FVector x{m.XPlane.X, m.XPlane.Y, m.XPlane.Z}, y{m.YPlane.X, m.YPlane.Y, m.YPlane.Z}, z{m.ZPlane.X, m.ZPlane.Y, m.ZPlane.Z};
    switch (data.LockAxisFlag) {
    case EPAL_X: up = z; right = y; break;
    case EPAL_Y: up = z; right = -x; break;
    case EPAL_Z: up = x; right = -y; break;
    case EPAL_NEGATIVE_X: up = z; right = -y; break;
    case EPAL_NEGATIVE_Y: up = z; right = x; break;
    case EPAL_NEGATIVE_Z: up = x; right = y; break;
    default: break;
    }
}
void FParticleSystemSceneProxy::SetupVertexFactory(FParticleVertexFactory& factory, const FDynamicSpriteEmitterDataBase& data) const
{
    factory.ScreenAlignment = data.ScreenAlignment;
    factory.bLockAxis = data.bLockAxis;
    if (data.bLockAxis)
        GetAxisLockVectors(data, factory.LockUp, factory.LockRight);
}
// what the calls of all emitters have in common
void FParticleSystemSceneProxy::SetupElement(FMeshElement& element, const FDynamicSpriteEmitterDataBase& data, BYTE dpg) const
{
    element.UseDynamicData = 1;
    element.MaterialInstance = data.Material;
    element.LocalToWorld = data.bUseLocalSpace ? LocalToWorld : MatrixIdentity;
    element.WorldToLocal = data.bUseLocalSpace ? WorldToLocal : MatrixIdentity;
    element.PreviousLocalToWorld = data.bUseLocalSpace ? PreviousLocalToWorld : MatrixIdentity;
    element.ReverseCulling = LocalToWorldDeterminant < 0.f;
    element.CastShadow = bCastShadow;
    element.DepthPriorityGroup = dpg;
}
static void DrawParticleElement(FPrimitiveDrawInterface* pdi, const FMeshElement& element, FParticleSystemSceneProxy& proxy)
{
    DrawRichMesh(pdi, element, {1.f, 0.f, 0.f, 1.f}, {1.f, 1.f, 0.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, 2, proxy.PrimitiveSceneInfo,
                 proxy.bSelected);
}

// only what is unlit and shows the scene behind it needs an order
static UBOOL NeedsSorting(const FMaterialInstance* instance)
{
    const FMaterial* material = instance->GetMaterial();
    return material && material->GetLightingModel() == MLM_Unlit &&
           (material->GetBlendMode() == BLEND_Translucent || material->IsDistorted());
}
// the farthest first. particles in local space are not turned into the world for this, as in the original
static void SortParticles(const FDynamicSpriteEmitterDataBase& data, const FSceneView* view, TArray<FParticleOrder>& order)
{
    const FMatrix& m = view->ViewProjectionMatrix;
    order.Empty(data.ActiveParticles);
    for (INT i = 0; i < data.ActiveParticles; i++) {
        const auto& particle = *reinterpret_cast<const FBaseParticle*>(data.ParticleData + data.ParticleIndices[i] * data.ParticleStride);
        const FVector& p = particle.Location;
        order.AddItem({i, m.XPlane.Z * p.X + m.ZPlane.Z * p.Z + m.YPlane.Z * p.Y + m.WPlane.Z});
    }
    // 82590c00
    if (order.Num())
        Sort(&order(0), order.Num(), [](const FParticleOrder& a, const FParticleOrder& b) { return a.Z < b.Z ? 1 : -1; });
}
#if defined(__vita__)
// the part of the screen each sprite covers, summed
static FLOAT GetCoverage(const FDynamicSpriteEmitterDataBase& data, const FMatrix& localToWorld, const FSceneView& view)
{
    const FMatrix& m = view.ViewProjectionMatrix;
    const FLOAT scaleX = std::sqrt(m.XPlane.X * m.XPlane.X + m.YPlane.X * m.YPlane.X + m.ZPlane.X * m.ZPlane.X);
    const FLOAT scaleY = std::sqrt(m.XPlane.Y * m.XPlane.Y + m.YPlane.Y * m.YPlane.Y + m.ZPlane.Y * m.ZPlane.Y);
    FLOAT screens = 0.f;
    for (INT i = 0; i < data.ActiveParticles; i++) {
        const auto& particle = *reinterpret_cast<const FBaseParticle*>(data.ParticleData + data.ParticleIndices[i] * data.ParticleStride);
        const FVector p = data.bUseLocalSpace ? TransformPoint(localToWorld, particle.Location) : particle.Location;
        const FLOAT w = p.X * m.XPlane.W + p.Y * m.YPlane.W + p.Z * m.ZPlane.W + m.WPlane.W;
        if (w < 1.f)
            continue;
        const FLOAT x = (p.X * m.XPlane.X + p.Y * m.YPlane.X + p.Z * m.ZPlane.X + m.WPlane.X) / w;
        const FLOAT y = (p.X * m.XPlane.Y + p.Y * m.YPlane.Y + p.Z * m.ZPlane.Y + m.WPlane.Y) / w;
        const FLOAT sizeX = std::fabs(particle.Size.X * data.Scale.X), sizeY = data.ScreenAlignment == PSA_Square ? sizeX : std::fabs(particle.Size.Y * data.Scale.Y);
        const FLOAT halfX = sizeX * 0.5f * scaleX / w, halfY = sizeY * 0.5f * scaleY / w;
        const FLOAT width = std::min(x + halfX, 1.f) - std::max(x - halfX, -1.f), height = std::min(y + halfY, 1.f) - std::max(y - halfY, -1.f);
        if (width > 0.f && height > 0.f)
            screens += width * height * 0.25f;
    }
    return screens;
}
#endif
template<class T, class VertexType>
void FParticleSystemSceneProxy::RenderQuads(T& data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg, BYTE particleType)
{
    SetupVertexFactory(*data.VertexFactory, data);
    const UBOOL sorted = NeedsSorting(data.Material);
    if (sorted)
        SortParticles(data, view, data.ParticleOrder);
    FMeshElement element;
    SetupElement(element, data, dpg);
    element.VertexFactory = data.VertexFactory;
    element.DynamicVertexData = &data;
    element.DynamicVertexStride = sizeof(VertexType);
    element.DynamicIndexData = sorted ? &data.ParticleOrder : nullptr;
    element.ParticleType = particleType;
    element.NumPrimitives = data.ActiveParticles;
    element.MaxVertexIndex = data.VertexCount - 1;
#if defined(__vita__)
    if (const FMaterial* const material = data.Material ? data.Material->GetMaterial() : nullptr;
        material && material->GetLightingModel() == MLM_Unlit && (material->GetBlendMode() == BLEND_Translucent || material->GetBlendMode() == BLEND_Additive))
        NoteSpriteCoverage(PrimitiveSceneInfo, GetCoverage(data, LocalToWorld, *view));
#endif
    DrawParticleElement(pdi, element, *this);
}
// 8258a8c0
void FParticleSystemSceneProxy::RenderSprite(FDynamicSpriteEmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg)
{
    RenderQuads<FDynamicSpriteEmitterData, FParticleSpriteVertex>(*data, pdi, view, dpg, PARTICLE_Sprite);
}
// 8258ac70
void FParticleSystemSceneProxy::RenderSubUV(FDynamicSubUVEmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg)
{
    RenderQuads<FDynamicSubUVEmitterData, FParticleSpriteSubUVVertex>(*data, pdi, view, dpg, PARTICLE_SubUV);
}

// writes the indices of strips one after the other
template<class IndexType>
struct TStripWriter {
    IndexType* Out;
    INT Vertex = 0;
    void Add(INT count)
    {
        for (INT i = 0; i < count; i++)
            *Out++ = static_cast<IndexType>(Vertex++);
    }
    // four triangles without an area lead from the last vertex to the next strip
    void Join()
    {
        *Out++ = static_cast<IndexType>(Vertex - 1);
        *Out++ = static_cast<IndexType>(Vertex);
        *Out++ = static_cast<IndexType>(Vertex);
        *Out++ = static_cast<IndexType>(Vertex + 1);
        Vertex += 2;
    }
};
template<class IndexType>
static INT FillBeamStrips(const FDynamicBeam2EmitterData& data, INT sheets)
{
    INT triangles = 0;
    TStripWriter<IndexType> writer{static_cast<IndexType*>(data.IndexData)};
    for (INT beam = 0; beam < data.ActiveParticles; beam++) {
        const BYTE* particle = data.ParticleData + data.ParticleStride * beam;
        const INT count = reinterpret_cast<const FBeam2TypeDataPayload*>(particle + data.Offsets.Beam)->TriangleCount;
        if (!count)
            continue;
        if (beam == 0)
            writer.Add(2);
        for (INT sheet = 0; sheet < sheets; sheet++) {
            if (sheet) {
                writer.Join();
                triangles += 4;
            }
            writer.Add(count);
            triangles += count;
        }
        if (beam + 1 < data.ActiveParticles) {
            writer.Join();
            triangles += 4;
        }
    }
    return triangles;
}
// 8258c538: returns the number of triangles
INT FParticleSystemSceneProxy::FillBeamIndices(FDynamicBeam2EmitterData& data)
{
    const INT sheets = data.Sheets ? data.Sheets : 1;
    if (!data.IndexData) {
        data.IndexCount = 0;
        const INT beams = data.TrianglesPerSheet.Num();
        for (INT i = 0; i < beams; i++) {
            if (data.IndexCount == 0)
                data.IndexCount = 2;
            data.IndexCount += data.TrianglesPerSheet(i) * sheets + sheets * 4;
            if (i + 1 >= beams)
                data.IndexCount -= 4;
        }
        data.IndexData = appMalloc(data.IndexCount * data.IndexStride);
    }
    return data.IndexStride == sizeof(WORD) ? FillBeamStrips<WORD>(data, sheets) : FillBeamStrips<DWORD>(data, sheets);
}
// 8258bf28
void FParticleSystemSceneProxy::RenderBeam(FDynamicBeam2EmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg)
{
    SetupVertexFactory(*data->VertexFactory, *data);
    if (!data->VertexData)
        data->VertexData = static_cast<FParticleSpriteVertex*>(appMalloc(data->VertexCount * sizeof(FParticleSpriteVertex)));
    INT triangles = FillBeamIndices(*data);
    if (data->bSmoothNoise_Enabled || data->bLowFreqNoise_Enabled || data->bHighFreqNoise_Enabled)
        FillNoiseBeamVertices(*data, view);
    else
        FillBeamVertices(*data, view);
    if (triangles <= 0)
        return;
    if (triangles % 2)
        triangles--;
    FMeshElement element;
    SetupElement(element, *data, dpg);
    element.VertexFactory = data->VertexFactory;
    element.DynamicVertexData = data->VertexData;
    element.DynamicVertexStride = sizeof(FParticleSpriteVertex);
    element.DynamicIndexData = data->IndexData;
    element.DynamicIndexStride = data->IndexStride;
    element.Type = PT_TriangleStrip;
    element.NumPrimitives = triangles;
    element.MaxVertexIndex = data->VertexCount - 1;
    DrawParticleElement(pdi, element, *this);
}

// 8258ef58: returns the number of triangles or lines
INT FParticleSystemSceneProxy::FillTrailIndices(FDynamicTrail2EmitterData& data, const FSceneView* view)
{
    const UBOOL wireframe = IsWireframe(view);
    const auto getPayload = [&data](INT i) {
        const BYTE* particle = data.ParticleData + data.ParticleIndices[i] * data.ParticleStride;
        return reinterpret_cast<const FTrail2TypeDataPayload*>(particle + data.Offsets.Trail);
    };
    if (!data.IndexData) {
        if (wireframe) {
            data.IndexCount = 0;
            for (INT i = 0; i < data.ActiveParticles; i++) {
                const FTrail2TypeDataPayload* payload = getPayload(i);
                if (payload->GetPlace() == TRAIL_Start && payload->TriangleCount > 0)
                    data.IndexCount += payload->TriangleCount * 4 + 2;
            }
        }
        data.IndexData = appMalloc(data.IndexCount * data.IndexStride);
    }
    INT count = 0;
    TStripWriter<WORD> writer{static_cast<WORD*>(data.IndexData)};
    for (INT i = 0; i < data.ActiveParticles; i++) {
        const FTrail2TypeDataPayload* payload = getPayload(i);
        if (payload->GetPlace() != TRAIL_Start || payload->TriangleCount == 0)
            continue;
        const INT triangles = payload->TriangleCount;
        if (triangles > 0 && wireframe) {
            // each trail counts from vertex 0 here, as in the original: with more than one only the first is right
            writer.Vertex = 0;
            const auto line = [&writer](INT a, INT b) {
                *writer.Out++ = static_cast<WORD>(a);
                *writer.Out++ = static_cast<WORD>(b);
            };
            line(0, 1);
            for (INT quad = 0; quad < triangles / 2; quad++) {
                const INT v = writer.Vertex;
                line(v, v + 2);
                line(v + 1, v + 2);
                line(v + 1, v + 3);
                line(v + 2, v + 3);
                writer.Vertex = v + 2;
            }
            count += triangles * 2 + 1;
        } else if (triangles > 0) {
            writer.Add(2 + triangles);
            count += triangles;
        }
        // the start of the next trail writes its two vertices again, so they are skipped twice, as in the original
        if (i + 1 < data.TrailCount) {
            writer.Join();
            count += 4;
        }
    }
    return count;
}
// 8258c250
void FParticleSystemSceneProxy::RenderTrail(FDynamicTrail2EmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg)
{
    if (data->VertexCount <= 0 || data->ActiveParticles <= 0 || data->IndexCount < 3)
        return;
    SetupVertexFactory(*data->VertexFactory, *data);
    if (!data->VertexData)
        data->VertexData = static_cast<FParticleSpriteVertex*>(appMalloc(data->VertexCount * sizeof(FParticleSpriteVertex)));
    const INT count = FillTrailIndices(*data, view);
    FillTrailVertices(*data, view);
    FMeshElement element;
    SetupElement(element, *data, dpg);
    element.VertexFactory = data->VertexFactory;
    element.DynamicVertexData = data->VertexData;
    element.DynamicVertexStride = sizeof(FParticleSpriteVertex);
    element.DynamicIndexData = data->IndexData;
    element.DynamicIndexStride = data->IndexStride;
    element.NumPrimitives = count;
    element.MaxVertexIndex = data->VertexCount - 1;
    if (IsWireframe(view)) {
        element.MaterialInstance = DeselectedWireframeMaterial;
        element.Type = PT_LineList;
    } else
        element.Type = PT_TriangleStrip;
    pdi->DrawMesh(element);
}
