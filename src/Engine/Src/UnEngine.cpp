// the start of the engine: its classes and settings, and the objects the settings name.
#include <cstdlib>

#include "EngineClasses.h"
#include "UnClass.h"
#include "UnKeyNames.h"
#include "UnMemStack.h"
#include "UnMisc.h"
#include "UnStatChart.h"
#include "UnWorld.h"

extern UBOOL GIsBenchmarking;
extern FMemStack GEngineMem;

namespace {

constexpr INT EngineMemChunkSize = 0x10000;

// 82285b50: an object that is there already stays
template <class T>
void LoadEngineObject(T*& object, const FString& name)
{
    if (!object)
        object = static_cast<T*>(StaticLoadObject(T::StaticClass(), nullptr, *name));
}

template <class T>
void LoadNamedObject(T*& object, const FString& name)
{
    if (name.Len())
        LoadEngineObject(object, name);
}

template <class T>
void LoadEngineClass(UClass*& object, const FString& name)
{
    if (!object)
        object = StaticLoadClass(T::StaticClass(), nullptr, *name);
}

void LoadClassObject(UClass* c)
{
    StaticLoadObject(UClass::StaticClass(), c->Outer, *c->GetName());
}

} // namespace

// 82285c60: several of the materials all take the default material's name
void UEngine::InitializeObjectReferences()
{
    LoadEngineObject(DefaultMaterial, DefaultMaterialName);
    LoadEngineObject(WireframeMaterial, WireframeMaterialName);
    LoadEngineObject(LightingOnlyMaterial, LightingOnlyMaterialName);
    LoadEngineObject(SolidColorMaterial, SolidColorMaterialName);
    LoadEngineObject(ColoredNodeMaterial, ColoredNodeMaterialName);
    LoadEngineObject(EmissiveTexturedMaterial, EmissiveTexturedMaterialName);
    LoadEngineObject(MissingCollisionMaterial, MissingCollisionMaterialName);
    LoadEngineObject(PerformanceColorationMaterialBest, PerformanceColorationMaterialBestName);
    LoadEngineObject(PerformanceColorationMaterialMedium, PerformanceColorationMaterialMediumName);
    LoadEngineObject(PerformanceColorationMaterialWorst, PerformanceColorationMaterialWorstName);
    LoadEngineObject(LevelColorationLitMaterial, LevelColorationLitMaterialName);
    LoadEngineObject(LevelColorationUnlitMaterial, LevelColorationUnlitMaterialName);
    LoadEngineObject(PropertyColorationLitMaterial, PropertyColorationLitMaterialName);
    LoadEngineObject(PropertyColorationUnlitMaterial, PropertyColorationUnlitMaterialName);
    LoadEngineObject(SceneCaptureReflectActorMaterial, SceneCaptureReflectActorMaterialName);
    // the caret's material is only looked up, the pointer stays empty
    if (!DefaultUICaretMaterial)
        StaticLoadObject(UMaterial::StaticClass(), nullptr, *DefaultUICaretMaterialName);
    LoadEngineObject(RandomAngleTexture, RandomAngleTextureName);
    LoadEngineObject(GeomMaterial, DefaultMaterialName);
    LoadEngineObject(TickMaterial, DefaultMaterialName);
    LoadEngineObject(CrossMaterial, DefaultMaterialName);
    LoadEngineObject(EditorBrushMaterial, DefaultMaterialName);
    LoadEngineObject(DefaultPhysMaterial, DefaultPhysMaterialName);

    LoadEngineClass<UConsole>(ConsoleClass, ConsoleClassName);
    LoadEngineClass<UGameViewportClient>(GameViewportClientClass, GameViewportClientClassName);
    LoadEngineClass<ULocalPlayer>(LocalPlayerClass, LocalPlayerClassName);
    LoadEngineClass<UDataStoreClient>(DataStoreClientClass, DataStoreClientClassName);
    if (DefaultOnlineSubsystemName.Len())
        LoadEngineClass<UOnlineSubsystem>(OnlineSubsystemClass, DefaultOnlineSubsystemName);

    LoadNamedObject(DefaultPostProcess, DefaultPostProcessName);
    LoadNamedObject(ThumbnailSkeletalMeshPostProcess, DefaultPostProcessName);
    LoadNamedObject(ThumbnailParticleSystemPostProcess, DefaultPostProcessName);
    LoadNamedObject(ThumbnailMaterialPostProcess, DefaultPostProcessName);

    LoadNamedObject(TinyFont, TinyFontName);
    LoadNamedObject(SmallFont, SmallFontName);
    LoadNamedObject(MediumFont, MediumFontName);
    LoadNamedObject(LargeFont, LargeFontName);
    AdditionalFonts.Empty(AdditionalFontNames.Num());
    for (INT i = 0; i < AdditionalFontNames.Num(); i++) {
        UFont* font = nullptr;
        LoadNamedObject(font, AdditionalFontNames(i));
        AdditionalFonts.AddItem(font);
    }
}

// 82283c80
void UEngine::Init()
{
    RegisterKeyNames();
    InitURLDefaults();
    GEngineMem.Init(EngineMemChunkSize);
    std::srand(GIsBenchmarking ? 0 : static_cast<unsigned>(appCycles()));
    ObjectFlags |= RF_RootSet;

    LoadClassObject(UEngine::StaticClass());
    LoadConfig();
    InitializeObjectReferences();

    // the native classes that no package gave anything to yet, then their properties and settings
    if (++GObjBeginLoadCount == 1)
        FlushAsyncLoading();
    for (FObjectIterator it(UClass::StaticClass()); it; ++it) {
        UClass* const c = static_cast<UClass*>(*it);
        if (!c->Linker)
            LoadClassObject(c);
    }
    EndLoad();
    for (FObjectIterator it(UClass::StaticClass()); it; ++it)
        static_cast<UClass*>(*it)->PropagateDefaults();

    DebugManager = static_cast<UDebugManager*>(StaticConstructObject(UDebugManager::StaticClass(), GObjTransientPkg));
    GStatChart = new FStatChart;
}
