// what a piece of terrain keeps on the device, and the batches of patches that share materials.
#include "UnTerrainRender.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include <algorithm>
#include <cstring>

template <class Factory>
static void ConnectStreams(Factory* factory, const FVertexBuffer* buffer)
{
    FTerrainVertexFactory::FDataType data;
    constexpr BYTE stride = sizeof(FTerrainVertex);
    data.Position = {buffer, 0, stride, VET_UByte4};
    data.Displacement = {buffer, 4, stride, VET_Float1};
    data.Gradient = {buffer, 8, stride, VET_Short2};
    SetVertexFactoryData(factory, data);
}

// 825aa1d0
FTerrainObject::FTerrainObject(UTerrainComponent* component, INT maxTessellation) : Component(component)
{
    InitTessellationLevels();
    MaxTessellation = maxTessellation;
}
// 825ad8c8, 825aa320
FTerrainObject::~FTerrainObject()
{
    appFree(TessellationLevels);
    const auto destroy = [](auto*& buffer, void*& memory) {
        if (buffer)
            SetBufferRHI(memory, nullptr);
        delete buffer;
        buffer = nullptr;
    };
    if (FullVertexBuffer)
        destroy(FullVertexBuffer, FullVertexBuffer->VertexBufferRHI);
    if (FullIndexBuffer)
        destroy(FullIndexBuffer, FullIndexBuffer->IndexBufferRHI);
    for (INT i = 0; i < IndexBuffers.Num(); i++)
        delete IndexBuffers(i);
    IndexBuffers.Empty();
    if (VertexBuffer)
        destroy(VertexBuffer, VertexBuffer->VertexBufferRHI);
    delete VertexFactory;
    delete DecalVertexFactory;
}
// 825adcc8
void FTerrainObject::InitTessellationLevels()
{
    const ATerrain* terrain = GetTerrain(Component);
    SectionSizeX = Component->SectionSizeX;
    SectionSizeY = Component->SectionSizeY;
    SectionBaseX = Component->SectionBaseX;
    SectionBaseY = Component->SectionBaseY;
    NumVerticesX = terrain->NumVerticesX;
    NumVerticesY = terrain->NumVerticesY;
    MaxTessellation = terrain->MaxTesselationLevel;
    TerrainZScale = 1.f / 128.f;
    TessellationDistanceScale = terrain->TesselationDistanceScale;
    StaticLightingResolution = terrain->StaticLightingResolution;

    const INT count = (SectionSizeX + 2) * (SectionSizeY + 2);
    TessellationLevels = static_cast<BYTE*>(appRealloc(TessellationLevels, count));
    for (INT i = 0; i < count; i++)
        TessellationLevels[i] = static_cast<BYTE>(MaxTessellation);

    FullVertexFactory.TerrainObject = this;
    FullVertexFactory.TessellationLevel = 1;
    FullDecalVertexFactory.TerrainObject = this;
    FullDecalVertexFactory.TessellationLevel = 1;
}
// 825addf8
void FTerrainObject::InitResources()
{
    FullVertexBuffer = new FTerrainFullVertexBuffer(Component);
    BeginInitResource(FullVertexBuffer);
    ConnectStreams(&FullVertexFactory, FullVertexBuffer);
    BeginInitResource(&FullVertexFactory);
    ConnectStreams(&FullDecalVertexFactory, FullVertexBuffer);
    BeginInitResource(&FullDecalVertexFactory);
    FullIndexBuffer = new FTerrainFullIndexBuffer(this);
    BeginInitResource(FullIndexBuffer);

    // the vertices of a game never change when all patches always have the same tessellation
    const ATerrain* terrain = GetTerrain(Component);
    const INT level = terrain->MaxTesselationLevel;
    VertexBuffer = new FTerrainVertexBuffer(Component, level, !(GIsGame == 1 && terrain->MinTessellationLevel == level));
    BeginInitResource(VertexBuffer);
    VertexFactory = new FTerrainVertexFactory;
    VertexFactory->TerrainObject = this;
    VertexFactory->TessellationLevel = level;
    ConnectStreams(VertexFactory, VertexBuffer);
    BeginInitResource(VertexFactory);
    DecalVertexFactory = new FTerrainDecalVertexFactory;
    DecalVertexFactory->TerrainObject = this;
    DecalVertexFactory->TessellationLevel = level;
    ConnectStreams(DecalVertexFactory, VertexBuffer);
    BeginInitResource(DecalVertexFactory);

    const INT batches = GetBatchMaterials(Component).Num();
    IndexBuffers.Empty(batches);
    for (INT i = 0; i < batches; i++) {
        IndexBuffers.AddItem(new FTerrainTessellationIndexBuffer(this, level, i, 0));
        BeginInitResource(IndexBuffers(i));
    }
}
// 825ae4a8
void FTerrainObject::ReleaseResources()
{
    if (FullIndexBuffer)
        BeginReleaseResource(FullIndexBuffer);
    BeginReleaseResource(&FullVertexFactory);
    BeginReleaseResource(&FullDecalVertexFactory);
    if (FullVertexBuffer)
        BeginReleaseResource(FullVertexBuffer);
    for (INT i = 0; i < IndexBuffers.Num(); i++)
        if (IndexBuffers(i))
            BeginReleaseResource(IndexBuffers(i));
    if (VertexFactory)
        BeginReleaseResource(VertexFactory);
    if (DecalVertexFactory)
        BeginReleaseResource(DecalVertexFactory);
    if (VertexBuffer)
        BeginReleaseResource(VertexBuffer);
}
// 825ae568
UBOOL FTerrainObject::UpdateTessellation(INT tessellation, UBOOL bForce)
{
    const UBOOL bVertices = VertexBuffer->CurrentTessellation != tessellation || VertexBuffer->bRepackRequired == 1;
    if (bVertices) {
        VertexBuffer->FillData(tessellation);
        VertexFactory->TessellationLevel = tessellation;
        DecalVertexFactory->TessellationLevel = tessellation;
        VertexBuffer->bRepackRequired = 0;
    }
    if (bVertices || bForce == 1) {
        const INT maxLevel = GetTerrain(Component)->MaxTesselationLevel;
        const INT batches = GetBatchMaterials(Component).Num();
        if (IndexBuffers.Num() < batches)
            IndexBuffers.AddZeroed(batches - IndexBuffers.Num());
        for (INT i = 0; i < IndexBuffers.Num(); i++) {
            FTerrainTessellationIndexBuffer*& buffer = IndexBuffers(i);
            if (!buffer)
                continue;
            if (buffer->MaxTessellation != maxLevel) {
                buffer->Release();
                delete buffer;
                buffer = nullptr;
                auto* replacement = new FTerrainTessellationIndexBuffer(this, maxLevel, i, 1);
                replacement->Init();
                buffer = replacement;
            }
            buffer->SetCurrentTessellation(tessellation);
            buffer->NumTriangles = buffer->DetermineTriangleCount(buffer->BatchIndex);
            if (buffer->NumTriangles > 0)
                buffer->FillData();
        }
    }
    return VertexBuffer && VertexFactory && DecalVertexFactory;
}

// 825ad358
static INT AddUniqueMask(TArray<FTerrainMaterialMask>& masks, const FTerrainMaterialMask& mask)
{
    for (INT i = 0; i < masks.Num(); i++)
        if (masks(i).NumBits == mask.NumBits && masks(i).BitMask == mask.BitMask)
            return i;
    return masks.AddItem(mask);
}
// 825ad420: a layer belongs to a patch when one of its corners has some of it
void UTerrainComponent::UpdatePatchBatches()
{
    const auto& layers = reinterpret_cast<const TArray<FTerrainWeightedMaterial>&>(GetTerrain(this)->WeightedMaterials);
    TArray<FTerrainMaterialMask>& masks = GetBatchMaterials(this);
    FTerrainMaterialMask full;
    full.NumBits = layers.Num();
    PatchBatches.Empty(SectionSizeX * SectionSizeY);
    masks.Empty();

    for (INT y = SectionBaseY; y < SectionBaseY + SectionSizeY; y++) {
        for (INT x = SectionBaseX; x < SectionBaseX + SectionSizeX; x++) {
            FTerrainMaterialMask mask;
            mask.NumBits = layers.Num();
            for (INT i = 0; i < layers.Num(); i++) {
                const FTerrainWeightedMaterial& layer = layers(i);
                const BYTE* const row = &layer.Data(layer.Field10 * y + x);
                const BYTE* const next = row + layer.Field10;
                if (row[0] + row[1] + next[0] + next[1])
                    mask.BitMask |= QWORD(1) << i;
            }
            full.BitMask |= mask.BitMask;
            PatchBatches.AddItem(AddUniqueMask(masks, mask));
        }
    }
    FullBatch = AddUniqueMask(masks, full);
}
// 825ad698
void UTerrainComponent::Attach()
{
    ATerrain* terrain = GetTerrain(this);
    if (DetachFence) {
        INT fence = 0;
        BeginFence(fence);
        WaitForFence(fence);
    }
    UpdatePatchBatches();

    const INT batches = GetBatchMaterials(this).Num();
    PatchCachedTessellationValues = appMalloc(SectionSizeX * SectionSizeY * sizeof(INT));
    PatchBatchOffsets = appMalloc(batches * sizeof(INT));
    WorkingOffsets = appMalloc(batches * sizeof(INT));
    PatchBatchTriangles = appMalloc(batches * sizeof(INT));
    memset(PatchBatchTriangles, 0, batches * sizeof(INT));
    TesselationLevels = appMalloc((SectionSizeX + 2) * (SectionSizeY + 2));
    TerrainObject = new FTerrainObject(this, terrain->MaxTesselationLevel);

    Super::Attach();
    RemoveItem(terrain->AllComponents, static_cast<UActorComponent*>(this));
    auto* object = static_cast<FTerrainObject*>(TerrainObject);
    object->InitResources();
    object->bReleased = 0;
}
// 825ad810
void UTerrainComponent::UpdateTransform() { Super::UpdateTransform(); }
// 825ad818
void UTerrainComponent::Detach()
{
    for (void** memory : {&PatchBatchOffsets, &WorkingOffsets, &PatchCachedTessellationValues, &PatchBatchTriangles, &TesselationLevels}) {
        appFree(*memory);
        *memory = nullptr;
    }
    if (auto* object = static_cast<FTerrainObject*>(TerrainObject)) {
        object->ReleaseResources();
        object->bReleased = 1;
        BeginCleanup(object);
        TerrainObject = nullptr;
    }
    Super::Detach();
}
