// the start of the menus: the keys of each kind of widget, the data stores, the client that keeps the scenes and its skin.
#include "EngineNames.h"
#include "UnClass.h"
#include "UnMap.h"
#include "UnMisc.h"
#include "UnUI.h"
#include "UnWorld.h"

// 822f6db0: which name each key has in each state of the widget
static void BuildStateTables(FUIInputAliasClassMap& widget)
{
    widget.StateLookupTable.Empty();
    widget.StateStructLookupTable.Empty();
    for (INT i = 0; i < widget.WidgetStates.Num(); i++) {
        FUIInputAliasStateMap& state = widget.WidgetStates(i);
        FUIInputAliasMap keys;
        for (INT j = 0; j < state.StateInputAliases.Num(); j++) {
            const FUIInputActionAlias& alias = state.StateInputAliases(j);
            for (INT k = 0; k < alias.InputKeyNames.Num(); k++)
                keys.InputAliasLookupTable.Set(alias.InputKeyNames(k), alias.InputAliasName);
        }
        widget.StateLookupTable.Set(state.State, keys);
        widget.StateStructLookupTable.Set(state.State, &state);
    }
}

static UUISkin* FindSkin(const TCHAR* path)
{
    UObject* package = nullptr;
    FString name(path);
    UObject::ResolveName(package, name, 1, 1);
    if (!package)
        return nullptr;
    return static_cast<UUISkin*>(UObject::StaticFindObjectFast(UUISkin::StaticClass(), package, FName(*name), 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading));
}

// 822f1240: the one of the settings, else the default one
UUISkin* UUIInteraction::LoadInitialSkin() const
{
    if (UISkinName.Len() > 0)
        if (UUISkin* const skin = FindSkin(*UISkinName))
            return skin;
    return FindSkin(TEXT("DefaultUISkin.DefaultSkin"));
}

// 822f01a0
void UUIInteraction::InitializeGlobalDataStore()
{
    if (DataStoreManager)
        return;
    if (GEngine->DataStoreClientClass) {
        DataStoreManager = static_cast<UDataStoreClient*>(StaticConstructObject(GEngine->DataStoreClientClass, this, NAME_None, RF_Transient));
        if (DataStoreManager) {
            DataStoreManager->ObjectFlags |= RF_RootSet;
            DataStoreManager->InitializeDataStores();
        }
    }
}

// 822f0260
void UUIInteraction::Init()
{
    Super::Init();

    UUIInputConfiguration* const configuration = static_cast<UUIInputConfiguration*>(UUIInputConfiguration::StaticClass()->GetDefaultObject());
    WidgetInputAliasLookupTable.Empty();
    for (INT i = 0; i < configuration->WidgetInputAliases.Num(); i++) {
        FUIInputAliasClassMap& widget = configuration->WidgetInputAliases(i);
        BuildStateTables(widget);
        WidgetInputAliasLookupTable.Set(widget.WidgetClass, &widget);
    }
    AxisEmulationDefinitions.Empty();
    for (INT i = 0; i < configuration->AxisEmulationDefinitions.Num(); i++) {
        const FUIAxisEmulationDefinition& definition = configuration->AxisEmulationDefinitions(i);
        AxisEmulationDefinitions.Set(definition.AxisInputKey, definition);
    }

    InitializeGlobalDataStore();
    SceneClient = static_cast<UGameUISceneClient*>(StaticConstructObject(SceneClientClass, this, NAME_None, RF_Transient));
    SceneClient->DataStoreManager = DataStoreManager;
    SceneClient->Initialize(LoadInitialSkin());
}

// 822f1468
UBOOL UUIInteraction::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    return ScriptConsoleExec(cmd, ar, nullptr) || SceneClient->Exec(cmd, ar);
}
