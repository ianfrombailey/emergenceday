#include "UnNetwork.h"
#include "UnWorld.h"
#include "UnLinker.h"

IMPLEMENT_CLASS(ULevelBase)
IMPLEMENT_CLASS(ULevel)
IMPLEMENT_CLASS(UWorld)

// read from the config
static FString DefaultProtocol; // 82c0cab4
static FString DefaultHost;     // 82c0caf0
static FString DefaultMap;      // 82c0cacc
static FString DefaultPortal;   // 82c0cafc
static INT DefaultPort;         // 82bfa314

FURL DefaultURL(const TCHAR* filename)
{
    FURL url;
    url.Protocol = DefaultProtocol;
    url.Host = DefaultHost;
    url.Port = DefaultPort;
    url.Map = filename ? FString(filename) : DefaultMap;
    url.Portal = DefaultPortal;
    url.Valid = 1;
    return url;
}

static FArchive& operator<<(FArchive& ar, FURL& url) // 8242d608
{
    return ar << url.Protocol << url.Host << url.Map << url.Portal << url.Op << url.Port << url.Valid;
}
static FArchive& operator<<(FArchive& ar, FStreamableTextureInstance& i) { return ar << i.Center << i.Radius << i.TexelFactor; } // 82446550
static FArchive& operator<<(FArchive& ar, FCachedPhysSMData& d) { return ar << d.Scale3D << d.CachedDataIndex; }                 // in 824429c8
static FArchive& operator<<(FArchive& ar, FKCachedPerTriData& d) { return ar << d.CachedPerTriData; }
static FArchive& operator<<(FArchive& ar, FLevelViewportInfo& v) { return ar << v.CamPosition << v.CamRotation << v.CamOrthoZoom; } // 8237a3d8

void ULevelBase::StaticConstructor() { Class->EmitObjectArrayReference(OffsetIn(this, &Actors)); }

void ULevelBase::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer > 0x140)
        SerializeObject(ar, Actors.Owner);
    ar << Actors << URL;
}

void ULevel::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &Model));
    Class->EmitObjectReference(OffsetIn(this, &NavListStart));
    Class->EmitObjectReference(OffsetIn(this, &NavListEnd));
    Class->EmitObjectReference(OffsetIn(this, &CoverListStart));
    Class->EmitObjectReference(OffsetIn(this, &CoverListEnd));
    Class->EmitObjectArrayReference(OffsetIn(this, &CrossLevelActors));
    Class->EmitObjectArrayReference(OffsetIn(this, &ModelComponents));
    Class->EmitObjectArrayReference(OffsetIn(this, &GameSequences));
    Class->EmitObjectArrayReference(OffsetIn(this, &CrossLevelActors)); // twice in the original
}

// lists of older files, read and thrown away
template <class T>
struct TLegacyTextureList {
    UObject* Texture;
    TArray<T> Items;
};
template <class T>
static FArchive& operator<<(FArchive& ar, TLegacyTextureList<T>& list)
{
    ar << list.Texture;
    return ar << list.Items;
}

// tells the package that it has a map in it
static void MarkMapPackage(UObject* object, FArchive& ar)
{
    if (object->ObjectFlags & RF_ClassDefaultObject || !ar.ArIsPersistent)
        return;
    ar.Field38 = 1;
    static_cast<UPackage*>(object->GetOutermost())->PackageFlags |= 0x20000;
}

void ULevel::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeObject(ar, Model);
    ar << ModelComponents << GameSequences;
    if (ar.ArVer < 0x129) {
        TArray<TLegacyTextureList<FStreamableTextureInstance>> unusedInstances; // 82441c38
        ar << unusedInstances;
        if (ar.ArVer >= 0xea) {
            TArray<TLegacyTextureList<FPlane>> unusedSpheres; // 82441e28
            ar << unusedSpheres;
        }
    } else {
        ar << TextureToInstancesMap;
    }
    if (ar.ArVer > 0xeb)
        ar << CachedPhysBSPData;
    if (ar.ArVer > 0xed)
        ar << CachedPhysSMDataMap << CachedPhysSMDataStore;
    if (ar.ArVer > 0x11c)
        ar << CachedPhysPerTriSMDataMap << CachedPhysPerTriSMDataStore;
    if (ar.ArVer > 0xfc)
        ar << CachedPhysBSPDataVersion << CachedPhysSMDataVersion;
    if (ar.ArVer > 0x16c)
        ar << ForceStreamTextures;
    MarkMapPackage(this, ar);
    if (ar.ArVer > 0x117) {
        SerializeObject(ar, NavListStart);
        SerializeObject(ar, NavListEnd);
        SerializeObject(ar, CoverListStart);
        SerializeObject(ar, CoverListEnd);
        ar << CrossLevelActors;
    }
}

void UWorld::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &PersistentLevel));
    Class->EmitObjectReference(OffsetIn(this, &SaveGameSummary));
    Class->EmitObjectArrayReference(OffsetIn(this, &Levels));
    Class->EmitObjectReference(OffsetIn(this, &CurrentLevel));
    Class->EmitObjectReference(OffsetIn(this, &CurrentLevelPendingVisibility));
    Class->EmitObjectReference(OffsetIn(this, &NetDriver));
    Class->EmitObjectArrayReference(OffsetIn(this, &ExtraReferencedObjects));
    Class->EmitObjectReference(OffsetIn(this, &LineBatcher));
    Class->EmitObjectReference(OffsetIn(this, &PersistentLineBatcher));
    Class->EmitObjectReference(OffsetIn(this, &PersistentFaceFXAnimSet));
}

void UWorld::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeObject(ar, PersistentLevel);
    for (FLevelViewportInfo& view : EditorViews)
        ar << view;
    ar << SaveGameSummary;
    if (ar.ArVer >= 0xe8)
        ar << PersistentFaceFXAnimSet;
    if (!ar.ArIsLoading && !ar.ArIsSaving) {
        ar << Levels;
        SerializeObject(ar, CurrentLevel);
        ar << URL;
        SerializeObject(ar, NetDriver);
        SerializeObject(ar, LineBatcher);
        SerializeObject(ar, PersistentLineBatcher);
    }
    MarkMapPackage(this, ar);
}
