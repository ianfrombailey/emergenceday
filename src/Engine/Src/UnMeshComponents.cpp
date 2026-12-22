// the baked light and collision that mesh components keep in a package.
#include "EngineClasses.h"
#include "UnLightMap.h"
#include "UnLinker.h"

static FArchive& operator<<(FArchive& ar, FStaticMeshComponentLODInfo& lod) { return ar << lod.ShadowMaps << lod.ShadowVertexBuffers << lod.LightMap; }

// the shadows of older files, a visibility of each vertex for one light
struct FLegacyStaticShadow {
    FGuid LightGuid;
    FByteBulkData Data;
    INT Size;
};

// 824527a8
void UStaticMeshComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x129) {
        INT count = 0; // 82454218, read and thrown away
        ar << count;
        for (INT i = 0; ar.ArIsLoading && i < count; i++) {
            FLegacyStaticShadow shadow;
            ar << shadow.LightGuid;
            if (ar.ArVer < 0x10a)
                shadow.Data.SerializeLazyArray(ar, this);
            else
                shadow.Data.Serialize(ar, this);
            ar << shadow.Size;
        }
    } else if (ar.ArVer > 0x14b) {
        ar << LODData; // 824537a0
    }
}

// 824bfb98
void UTerrainComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer > 0xe4)
        ar << CollisionVertices << BoxCheckTree.Nodes << BoxCheckTree.Triangles;
    if (ar.ArVer > 0xea)
        ar << PatchBounds;
    if (ar.ArVer > 0xeb)
        ar << CachedPhysTerrainData;
    if (ar.ArVer > 0x14b)
        ar << LightMap;
    ar.CountBytes(PatchBatches.ArrayNum * sizeof(INT), PatchBatches.ArrayMax * sizeof(INT));
    ar.CountBytes(BatchMaterials.ArrayNum * sizeof(INT) * 3, BatchMaterials.ArrayMax * sizeof(INT) * 3);
    ar.CountBytes(Lights.ArrayNum * sizeof(INT) * 3, Lights.ArrayMax * sizeof(INT) * 3);
}
