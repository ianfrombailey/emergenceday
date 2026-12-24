// the player's profile: chapters, map cycle and the counters of the achievements. most are bits or bytes inside of an int.
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include <algorithm>

// ids of the settings in the profile
enum {
    WPS_UnlockedChapters = 0x26,
    WPS_MapCycle = 200,             // four maps an int, index plus one each
    WPS_MapCycleEnd = 216,
    WPS_SingleMap = 0x133,          // -1 while the cycle is used
    WPS_Chapters = 0x152,           // one byte for each difficulty
    WPS_LastChapter = 0x172,
    WPS_FirstRankedStat = 0x17c,
    WPS_LastRankedStat = 0x187,
    WPS_MixItUp = 0x188,            // one byte for each game type
    WPS_CantTouchUs = 0x189,
    WPS_Seriously = 0x18a,
    WPS_AroundTheWorld = 0x18b,     // one bit for each map
    WPS_ActiveReloads = 0x18c,      // the count below, those in a row above
    WPS_CoopChapters = 0x18d,       // one bit for each chapter
    WPS_LastProgress = 0x18f        // only read
};

// shifts by 32 and more give zero on the console
static DWORD Bit(INT index) { return static_cast<DWORD>(1ull << (index & 0x3f)); }
static DWORD ByteMask(INT index) { return static_cast<DWORD>(0xffull << ((index * 8) & 0x38)); }

// sets bits of a setting. false when the profile does not have it, bits then keeps what it was.
static UBOOL AddBits(UWarProfileSettings* profile, INT id, DWORD add, INT& bits)
{
    if (profile->GetProfileSettingValueInt(id, bits) != 1)
        return 0;
    bits = static_cast<INT>(static_cast<DWORD>(bits) | add);
    profile->SetProfileSettingValueInt(id, bits);
    return 1;
}

// adds to a counter and gives its value
static INT AddCount(UWarProfileSettings* profile, INT id, INT amount)
{
    INT count = 0;
    if (profile->GetProfileSettingValueInt(id, count) == 1) {
        count += amount;
        profile->SetProfileSettingValueInt(id, count);
    }
    return count;
}

// 821849b8
UBOOL UWarProfileSettings::GetProfileSettingMappings(INT profileSettingId, TArray<FIdToStringMapping>& values)
{
    UBOOL found = 0;
    for (INT i = 0; i < ProfileMappings.ArrayNum; i++) {
        if (ProfileMappings(i).Id != profileSettingId)
            continue;
        for (INT j = 0; j < ProfileSettings.ArrayNum; j++) {
            if (ProfileSettings(j).ProfileSetting.PropertyId == profileSettingId && ProfileMappings(i).MappingType == VMT_IdMapped) {
                values = ProfileMappings(i).ValueMappings;
                found = 1;
            }
        }
    }
    return found;
}

// 82184a70
UBOOL UWarProfileSettings::GetProfileSettingValueMappingIndex(INT profileSettingId, INT& valueIndex)
{
    UBOOL found = 0;
    for (INT i = 0; i < ProfileMappings.ArrayNum; i++) {
        const FOnlineProfileSettingMetaData& mapping = ProfileMappings(i);
        if (mapping.Id != profileSettingId)
            continue;
        for (INT j = 0; j < ProfileSettings.ArrayNum; j++) {
            const FSettingsProperty& setting = ProfileSettings(j).ProfileSetting;
            if (setting.PropertyId != profileSettingId || mapping.MappingType != VMT_IdMapped)
                continue;
            for (INT k = 0; k < mapping.ValueMappings.ArrayNum; k++) {
                if (mapping.ValueMappings(k).Id == setting.Data.GetInt()) {
                    found = 1;
                    valueIndex = k;
                }
            }
        }
    }
    return found;
}

// 821f7bd0
UBOOL UWarProfileSettings::ReallyUnlockChapter(INT chapterNum)
{
    INT chapters = 1;
    if (!GetProfileSettingValueInt(WPS_UnlockedChapters, chapters))
        return 0;
    SetProfileSettingValueInt(WPS_UnlockedChapters, static_cast<INT>(static_cast<DWORD>(chapters) | Bit(chapterNum)));
    return 1;
}

// 821f7c50. the first chapter is open without a profile.
UBOOL UWarProfileSettings::IsChapterUnlocked(INT chapterNum)
{
    INT chapters = 1;
    GetProfileSettingValueInt(WPS_UnlockedChapters, chapters);
    return (Bit(chapterNum) & static_cast<DWORD>(chapters)) != 0;
}

// the map at a place of the cycle, or -1
static INT CycleEntry(UWarProfileSettings* profile, INT cycleIdx)
{
    INT maps = 0;
    profile->GetProfileSettingValueInt(cycleIdx / 4 + WPS_MapCycle, maps);
    const INT shift = ((cycleIdx - cycleIdx / 4 * 4) * 8) & 0x38;
    return static_cast<INT>((static_cast<QWORD>(static_cast<DWORD>(maps)) >> shift) & 0xff) - 1;
}

// 821f7cb8
UBOOL UWarProfileSettings::GetCycleMap(INT cycleIdx, FString& mapName)
{
    INT map = -1;
    GetProfileSettingValueInt(WPS_SingleMap, map);
    if (map == -1) {
        map = CycleEntry(this, cycleIdx);
        if (map == -1)
            return 0;
    }
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->UIController || !GEngine->GameViewport->UIController->DataStoreManager)
        return 0;
    auto* store = Cast<UUIDataStore_WarfareGameResource>(
        GEngine->GameViewport->UIController->DataStoreManager->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr));
    return store ? store->GetMapName(map, mapName) : 0;
}

// 821f7e58
INT UWarProfileSettings::GetCycleMapIndex(INT cycleIdx)
{
    INT map = -1;
    GetProfileSettingValueInt(WPS_SingleMap, map);
    return map == -1 ? CycleEntry(this, cycleIdx) : map;
}

// 821f7ef8
INT UWarProfileSettings::GetNumCycleMaps()
{
    INT map = -1;
    GetProfileSettingValueInt(WPS_SingleMap, map);
    if (map != -1)
        return 1;
    INT count = 0;
    for (INT id = WPS_MapCycle; id < WPS_MapCycleEnd; id++) {
        INT maps;
        if (!GetProfileSettingValueInt(id, maps))
            break;
        for (INT i = 0; i < 4; i++)
            if (static_cast<DWORD>(maps) & ByteMask(i))
                count++;
    }
    return count;
}

// 821f98b0
void UWarProfileSettings::UnlockChapterByDifficulty(INT chapterNum, INT difficulty)
{
    INT bits;
    AddBits(this, chapterNum + WPS_Chapters, ByteMask(difficulty), bits);
}

// 821f9920
UBOOL UWarProfileSettings::HasCompletedAct(INT actNum, INT difficulty)
{
    INT first = 1, last = 7;
    switch (actNum) {
    case 2: first = 8; last = 15; break;
    case 3: first = 16; last = 22; break;
    case 4: first = 23; last = 28; break;
    case 5: first = 29; last = 31; break;
    }
    const DWORD mask = ByteMask(difficulty);
    INT chapter;
    for (INT i = first; i <= last; i++)
        if (GetProfileSettingValueInt(i + WPS_Chapters, chapter) != 1 || !(static_cast<DWORD>(chapter) & mask))
            return 0;
    // the second act has one more chapter, behind all the others
    if (actNum == 2 && (GetProfileSettingValueInt(WPS_LastChapter, chapter) != 1 || !(static_cast<DWORD>(chapter) & mask)))
        return 0;
    return 1;
}

// 821f9a50
UBOOL UWarProfileSettings::HasCompletedGame()
{
    UBOOL completed = 1;
    for (INT act = 1; act < 6; act++)
        if (!HasCompletedAct(act, 0) && !HasCompletedAct(act, 1) && !HasCompletedAct(act, 2))
            completed = 0;
    return completed;
}

// 821f9af0
UBOOL UWarProfileSettings::UpdateRankedStat100(INT rankedStat, INT amount) { return AddCount(this, rankedStat, amount) > 99; }

// 821f9b70
UBOOL UWarProfileSettings::UpdateSeriously(INT amount) { return AddCount(this, WPS_Seriously, amount) > 9999; }

// 821f9c08
UBOOL UWarProfileSettings::IncrementCantTouchUs() { return AddCount(this, WPS_CantTouchUs, 1) > 9; }

// 821f9c90
void UWarProfileSettings::ResetCantTouchUs() { SetProfileSettingValueInt(WPS_CantTouchUs, 0); }

// 821f9ca8
UBOOL UWarProfileSettings::IncrementMixItUp(INT netGameType)
{
    INT types = 0;
    AddBits(this, WPS_MixItUp, ByteMask(netGameType), types);
    return (types & 0xff0000) && (types & 0xff00) && (types & 0xff);
}

// 821f9d68
UBOOL UWarProfileSettings::UpdateAroundTheWorld(INT mapContextId)
{
    INT maps = 0;
    AddBits(this, WPS_AroundTheWorld, Bit(mapContextId), maps);
    return (maps & 0x3ff) == 0x3ff;
}

// 821f9e08
void UWarProfileSettings::ResetActiveReloadInARowCount()
{
    INT counts = 0;
    if (GetProfileSettingValueInt(WPS_ActiveReloads, counts) == 1)
        SetProfileSettingValueInt(WPS_ActiveReloads, counts & 0xffff);
}

// 821f9e80
UBOOL UWarProfileSettings::IncrementActiveReloadInARowCount()
{
    INT counts = 0;
    DWORD inARow = 0;
    if (GetProfileSettingValueInt(WPS_ActiveReloads, counts) == 1) {
        inARow = std::min<DWORD>((static_cast<DWORD>(counts) >> 16) + 1, 0xffff);
        SetProfileSettingValueInt(WPS_ActiveReloads, static_cast<INT>(inARow << 16 | (counts & 0xffff)));
    }
    return inARow > 4;
}

// 821f9f30
UBOOL UWarProfileSettings::IncrementActiveReloadCount()
{
    INT counts = 0;
    DWORD count = 0;
    if (GetProfileSettingValueInt(WPS_ActiveReloads, counts) == 1) {
        count = std::min<DWORD>((counts & 0xffff) + 1, 0xffff);
        SetProfileSettingValueInt(WPS_ActiveReloads, static_cast<INT>((static_cast<DWORD>(counts) & 0xffff0000) | count));
    }
    return count > 24;
}

// 821f9fe0. gives the number of chapters that were played together.
INT UWarProfileSettings::UpdateCoopChapter(INT chapter)
{
    // the chapter behind all the others counts as the last one of the second act
    if (chapter == WPS_LastChapter - WPS_Chapters)
        chapter = 19;
    INT chapters = 0;
    AddBits(this, WPS_CoopChapters, Bit(chapter), chapters);
    INT count = 0;
    for (DWORD bits = static_cast<DWORD>(chapters); bits; bits &= bits - 1)
        count++;
    return count;
}

// 821fa0b0. the lines it wrote are not in the shipped game, it only reads.
void UWarProfileSettings::DumpAchievementProgress()
{
    static const INT ids[] = { WPS_ActiveReloads, WPS_CoopChapters, WPS_AroundTheWorld, WPS_MixItUp, WPS_CantTouchUs, WPS_Seriously,
                               0x17c, 0x17d, 0x17e, 0x17f, 0x180, 0x181, 0x183, 0x184, 0x185, 0x186, 0x187, 0x182, WPS_LastProgress };
    for (INT id : ids) {
        INT value = 0;
        GetProfileSettingValueInt(id, value);
    }
    for (INT id = WPS_Chapters; id <= WPS_LastChapter; id++) {
        INT value = 0;
        GetProfileSettingValueInt(id, value);
    }
}

DWORD XGetLanguage();
constexpr INT PSI_Subtitles = 0x1e;

// 821fa358: subtitles are on where the voices are not in the language of the console
void UWarProfileSettings::SetToDefaults()
{
    Super::SetToDefaults();
    for (INT i = 0; i < ProfileSettings.Num(); i++)
        if (ProfileSettings(i).ProfileSetting.PropertyId == PSI_Subtitles) {
            const DWORD language = XGetLanguage();
            ProfileSettings(i).ProfileSetting.Data.SetData(language == 8 || language == 7 || language == 1 ? 0 : 1);
            return;
        }
}

// 821f8010
void UWarLeaderboards_DataStore::InitializeDataStore()
{
    Super::InitializeDataStore();
    LeaderboardSettings = static_cast<USettings*>(StaticConstructObject(LeaderboardSettingsClass, GObjTransientPkg));
    if (!LeaderboardSettings)
        return;
    SettingsProvider = static_cast<UUIDataProvider_Settings*>(StaticConstructObject(UUIDataProvider_Settings::StaticClass(), GObjTransientPkg));
    SettingsProvider->BindSettings(LeaderboardSettings, 0);
}

// 821f80b0
void UWarLeaderboards_DataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    Super::GetSupportedDataFields(fields);
    fields.AddItem(FUIDataProviderField(FName(TEXT("Filters")), DATATYPE_Provider, SettingsProvider));
}

// 821d4f38: what is not the list of results is a filter
FScriptInterface UWarLeaderboards_DataStore::ResolveListElementProvider(const FString& fieldName)
{
    FString rest(fieldName);
    FString tag;
    if (!ParseNextDataTag(rest, tag))
        rest = tag;
    if (FName(*rest) == StatsReadName)
        return {this, static_cast<IUIListElementProvider*>(this)};
    return SettingsProvider->ResolveListElementProvider(rest);
}
