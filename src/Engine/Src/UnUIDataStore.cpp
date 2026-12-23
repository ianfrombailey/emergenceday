// where widgets get their values: the data stores of the game, its players and its scenes.
#include "EngineClasses.h"
#include "UnClass.h"

// 82172bd8
FName UUIDataStore::GetDataStoreID() const { return Tag; }

// 822bd1f0: outside of the game there is one group for all
INT UDataStoreClient::FindPlayerDataStoreIndex(ULocalPlayer* playerOwner)
{
    if (!GIsGame)
        return PlayerDataStores.Num() > 0 ? 0 : -1;
    for (INT i = 0; i < PlayerDataStores.Num(); i++)
        if (PlayerDataStores(i).PlayerOwner == playerOwner)
            return i;
    return -1;
}

static UUIDataStore* FindByTag(const TArray<UUIDataStore*>& stores, FName tag)
{
    for (INT i = 0; i < stores.Num(); i++)
        if (stores(i)->GetDataStoreID() == tag)
            return stores(i);
    return nullptr;
}

// 822bcd70: the player's own stores come first
UUIDataStore* UDataStoreClient::FindDataStore(FName dataStoreTag, ULocalPlayer* playerOwner)
{
    if (dataStoreTag == NAME_None)
        return nullptr;
    const INT player = playerOwner ? FindPlayerDataStoreIndex(playerOwner) : -1;
    if (player != -1)
        if (UUIDataStore* const store = FindByTag(PlayerDataStores(player).DataStores, dataStoreTag))
            return store;
    return FindByTag(GlobalDataStores, dataStoreTag);
}

// 822bf5e0
void USceneDataStore::InitializeDataStore()
{
    if (!SceneDataProvider)
        SceneDataProvider = static_cast<UUIDynamicFieldProvider*>(StaticConstructObject(UUIDynamicFieldProvider::StaticClass(), this));
    SceneDataProvider->InitializeRuntimeFields();
}

// 822c28c8
void UUIDynamicFieldProvider::InitializeRuntimeFields()
{
    if (!GIsGame || RuntimeDataFields.Num())
        return;
    for (INT i = 0; i < PersistentDataFields.Num(); i++)
        RuntimeDataFields.AddItem(PersistentDataFields(i));
}

// 822bceb8
UBOOL UDataStoreClient::RegisterDataStore(UUIDataStore* dataStore, ULocalPlayer* playerOwner)
{
    if (!dataStore)
        return 0;
    const FName tag = dataStore->GetDataStoreID();
    INT player = -1;
    if (playerOwner) {
        player = FindPlayerDataStoreIndex(playerOwner);
        if (player == -1)
            player = PlayerDataStores.AddZeroed();
        FPlayerDataStoreGroup& group = PlayerDataStores(player);
        group.PlayerOwner = playerOwner;
        if (group.DataStores.FindItem(dataStore) != -1)
            return 1;
    }
    if (GlobalDataStores.FindItem(dataStore) != -1)
        return 1;
    if (tag == NAME_None || FindDataStore(tag, playerOwner))
        return 0;
    dataStore->OnRegister(playerOwner);
    if (playerOwner && player != -1)
        PlayerDataStores(player).DataStores.AddItem(dataStore);
    else
        GlobalDataStores.AddItem(dataStore);
    return 1;
}

// 822bd088
UBOOL UDataStoreClient::UnregisterDataStore(UUIDataStore* dataStore)
{
    if (!dataStore)
        return 0;
    const INT global = GlobalDataStores.FindItem(dataStore);
    if (global != -1) {
        GlobalDataStores.Remove(global);
        dataStore->OnUnregister(nullptr);
        return 1;
    }
    for (INT i = 0; i < PlayerDataStores.Num(); i++) {
        FPlayerDataStoreGroup& group = PlayerDataStores(i);
        const INT index = group.DataStores.FindItem(dataStore);
        if (index == -1)
            continue;
        group.DataStores.Remove(index);
        dataStore->OnUnregister(group.PlayerOwner);
        if (!group.DataStores.Num())
            PlayerDataStores.Remove(i);
        return 1;
    }
    return 1;
}
