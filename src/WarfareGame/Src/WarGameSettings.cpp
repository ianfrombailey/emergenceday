// the settings screens: values of the ini file in widgets, and the bar that explains the buttons.
#include "EngineNames.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnPaths.h"
#include "UnScript.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "UnWorld.h"
#include "WarUIScene.h"
#include "WarfareGameClasses.h"

namespace {

constexpr INT ButtonCount = 4;
constexpr const TCHAR* ButtonWidgets[ButtonCount] = {TEXT("lblButton1"), TEXT("lblButton2"), TEXT("lblButton3"), TEXT("lblButton4")};

UWarGameSettings* GetSettings() { return static_cast<UWarGameSettings*>(UWarGameSettings::StaticClass()->GetDefaultObject()); }

FString ButtonMarkup(const FString& name) { return Printf(TEXT("<Strings:WarfareGame.XboxButtonLabels.%s>"), *name); }
FString TextMarkup(const FString& name) { return Printf(TEXT("<Strings:WarfareGame.%s>"), *name); }

UUIScene* FindButtonBar()
{
    UGameUISceneClient* const scenes = GetSceneClient();
    return scenes ? scenes->FindSceneByTag(FName(TEXT("ButtonBar")), nullptr) : nullptr;
}

void SetBinding(UUIObject* widget, const FString& markup)
{
    if (widget)
        if (IUIDataStoreSubscriber* const subscriber = static_cast<IUIDataStoreSubscriber*>(widget->GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass())))
            subscriber->SetDataStoreBinding(markup, -1);
}

void SetButtons(UUIScene* bar, const FString (&markups)[ButtonCount])
{
    UUIObject* widgets[ButtonCount];
    for (INT i = 0; i < ButtonCount; i++)
        widgets[i] = bar->FindChild(FName(ButtonWidgets[i]), 1);
    for (INT i = 0; i < ButtonCount; i++)
        SetBinding(widgets[i], markups[i]);
}

void SetVisibility(UUIObject* widget, UBOOL visible)
{
    struct {
        BITFIELD bVisible : 1;
    } parms = {};
    parms.bVisible = visible != 0;
    widget->ProcessEvent(widget->FindFunctionChecked(FName(TEXT("SetVisibility"))), &parms);
}

FString GetText(const UUILabelButton* button) { return button->StringRenderComponent->GetValue(1); }

INT FindText(const TArray<FString>& texts, const FString& text)
{
    for (INT i = 0; i < texts.Num(); i++)
        if (texts(i) == text)
            return i;
    return -1;
}

template <class T, size_t N>
UBOOL FindByWidget(T* const (&settings)[N], const UUIObject* widget, T*& result)
{
    for (T* const setting : settings)
        if (widget->WidgetTag == setting->WidgetName) {
            result = setting;
            return 1;
        }
    return 0;
}

// 8217c160: a value outside of the list shows the first text
void ShowValue(const FSettingInfo_Int& setting, UUILabelButton* button)
{
    FString text;
    if (setting.Value >= 0 && setting.Value < setting.ValuesDesc.Num())
        text = setting.ValuesDesc(setting.Value);
    else if (setting.ValuesDesc.Num() > 0)
        text = setting.ValuesDesc(0);
    if (!text.Len())
        text = TEXT("INVALID");
    button->SetDataStoreBinding(text, -1);
}

} // namespace

// 8217bb88
UBOOL UWarGameSettings::FindSetting(const UUIObject* widget, FSettingInfo_Int*& setting)
{
    return FindByWidget({&Gore, &DisplayDevice, &Splitscreen}, widget, setting);
}
// 8217bc08
UBOOL UWarGameSettings::FindSetting(const UUIObject* widget, FSettingInfo_Bool*& setting)
{
    return FindByWidget({&LanguageFilter, &ClosedCaptioning, &InvertLook}, widget, setting);
}
// 8217bc88
UBOOL UWarGameSettings::FindSetting(const UUIObject* widget, FSettingInfo_Float*& setting)
{
    return FindByWidget({&Brightness, &MusicVolume, &EffectsVolume}, widget, setting);
}

// 8217bd08
void UWarGameSettings::ShowSetting(UUIObject* widget)
{
    FSettingInfo_Int* number;
    FSettingInfo_Bool* choice;
    FSettingInfo_Float* scale;
    if (FindSetting(widget, number)) {
        if (UUILabelButton* const button = Cast<UUILabelButton>(widget))
            ShowValue(*number, button);
    } else if (FindSetting(widget, choice)) {
        if (UUILabelButton* const button = Cast<UUILabelButton>(widget))
            button->SetDataStoreBinding(choice->ValuesDesc[choice->bValue ? 1 : 0], -1);
    } else if (FindSetting(widget, scale)) {
        if (UUISlider* const slider = Cast<UUISlider>(widget)) {
            slider->SliderValue.MinValue = scale->MinValue;
            slider->SliderValue.MaxValue = scale->MaxValue;
            slider->SliderValue.SetCurrentValue(scale->Value);
        }
    }
}
// 8217be50: true when the widget has a setting and a value that fits
UBOOL UWarGameSettings::TakeSetting(UUIObject* widget)
{
    FSettingInfo_Int* number;
    FSettingInfo_Bool* choice;
    FSettingInfo_Float* scale;
    if (FindSetting(widget, number))
        if (const UUILabelButton* const button = Cast<UUILabelButton>(widget)) {
            const INT index = FindText(number->ValuesDesc, GetText(button));
            if (index >= 0) {
                number->Value = index;
                return 1;
            }
        }
    if (FindSetting(widget, choice))
        if (const UUILabelButton* const button = Cast<UUILabelButton>(widget)) {
            choice->bValue = !(GetText(button) == choice->ValuesDesc[0]);
            return 1;
        }
    if (FindSetting(widget, scale))
        if (const UUISlider* const slider = Cast<UUISlider>(widget)) {
            scale->Value = slider->SliderValue.GetCurrentValue();
            return 1;
        }
    return 0;
}
// 8217bab0
void UWarGameSettings::SaveSettings(UUIScene* scene)
{
    UBOOL changed = 0;
    const TArray<UUIObject*> widgets = scene->GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++)
        if (TakeSetting(widgets(i)))
            changed = 1;
    if (changed)
        SaveConfig();
}
// 8217c010: one step on in the texts of a setting, up to the last one
void UWarGameSettings::ShowNextValue(UUIObject* widget)
{
    FSettingInfo_Int* number;
    FSettingInfo_Bool* choice;
    if (FindSetting(widget, number)) {
        if (UUILabelButton* const button = Cast<UUILabelButton>(widget)) {
            const INT index = FindText(number->ValuesDesc, GetText(button));
            if (index != -1 && index < number->ValuesDesc.Num() - 1)
                button->SetDataStoreBinding(number->ValuesDesc(index + 1), -1);
        }
    } else if (FindSetting(widget, choice)) {
        UUILabelButton* const button = Cast<UUILabelButton>(widget);
        if (button && GetText(button) == choice->ValuesDesc[0])
            button->SetDataStoreBinding(choice->ValuesDesc[1], -1);
    }
}

// 8217c260
void UUIAction_LoadSettings::Activated()
{
    Super::Activated();
    UWarGameSettings* const settings = GetSettings();
    const TArray<UUIObject*> widgets = GetOwner()->GetScene()->GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++)
        settings->ShowSetting(widgets(i));
}
// 8217c358
void UUIAction_SaveSettings::Activated()
{
    Super::Activated();
    GetSettings()->SaveSettings(GetOwner()->GetScene());
}
// 8217c3d8
void UUIAction_GetNextValue::Activated()
{
    Super::Activated();
    GetSettings()->ShowNextValue(Cast<UUIObject>(GetOwner()));
}

// 8217f5f0: the texts that the ini file has for a scene, else accept and back
void UUIDataStore_WarfareGameResource::SetButtonBar(UUIScene* scene)
{
    UUIScene* const bar = FindButtonBar();
    if (!scene || !bar)
        return;
    FString buttons[ButtonCount];
    FString title;
    UBOOL bHasTitle = 0;
    UBOOL bHasButtons = 0;
    for (INT i = 0; i < ButtonsArray.Num(); i++) {
        const FSceneButtons& texts = ButtonsArray(i);
        if (texts.SceneTag != scene->GetTag())
            continue;
        bHasButtons = texts.Button.Num() != 0;
        for (INT b = 0; b < texts.Button.Num() && b < ButtonCount; b++)
            buttons[b] = ButtonMarkup(texts.Button(b));
        if (texts.Title.Len()) {
            title = TextMarkup(texts.Title);
            bHasTitle = 1;
        }
        break;
    }
    if (!bHasButtons) {
        buttons[0] = ButtonMarkup(TEXT("Accept"));
        buttons[1] = ButtonMarkup(TEXT("Back"));
    }
    SetVisibility(bar->FindChild(FName(TEXT("imgSmallLogo")), 1), bHasTitle);
    SetButtons(bar, buttons);
    SetBinding(bar->FindChild(FName(TEXT("lblTitle")), 1), title);
    if (UUIPulseLabel* const news = Cast<UUIPulseLabel>(bar->FindChild(FName(TEXT("lblNewContent")), 1)))
        SetVisibility(news, 0);
    Cast<UUILabel>(bar->FindChild(FName(TEXT("lblDescription")), 1))->SetValue(FString());

    // the control with the focus gets it once more, now that the bar is complete
    UUIObject* control = scene->FocusControls(0).FocusedControl;
    if (control)
        if (UUIObject* const inner = control->GetFocusedControl(1, 0))
            control = inner;
    if (control) {
        control->KillFocus(nullptr, 0);
        control->SetFocus(nullptr, 0);
    }
}
// 82184210
void UUIAction_SetButtonBar::Activated()
{
    if (!bSetDirectly) {
        const UUIInteraction* const controller = GetUIController();
        UUIDataStore_WarfareGameResource* const store = controller && controller->DataStoreManager
            ? Cast<UUIDataStore_WarfareGameResource>(controller->DataStoreManager->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr))
            : nullptr;
        if (store && GetOwner())
            store->SetButtonBar(GetOwner()->GetScene());
        return;
    }
    FString buttons[ButtonCount];
    for (INT i = 0; i < ButtonCount; i++)
        if (ButtonString[i].Len())
            buttons[i] = ButtonMarkup(ButtonString[i]);
    UUIScene* const bar = FindButtonBar();
    if (!bar)
        return;
    SetButtons(bar, buttons);
    if (Title.Len())
        if (UUIObject* const label = bar->FindChild(FName(TEXT("lblTitle")), 1))
            label->SetDataStoreMarkup(TextMarkup(Title));
}

// 82184868
void UUIAction_SetPauseTitles::Activated()
{
    // the chapters start at this value of the checkpoint names
    constexpr INT FirstChapterPoint = 37;
    if (PlayerIndex >= GEngine->GamePlayers.Num())
        return;
    AWarPC* const player = Cast<AWarPC>(GEngine->GamePlayers(PlayerIndex)->Actor);
    if (!player || !GWorld)
        return;
    FString chapter, act;
    if (const AWarGRI* const gri = Cast<AWarGRI>(GWorld->GetWorldInfo()->GRI))
        player->GetChapterStrings(static_cast<BYTE>(gri->TheChapterPointToStartAt - FirstChapterPoint), chapter, act);
    ActLabel->SetValue(act);
    ChapterLabel->SetValue(chapter);
}
// 82184d70: the first list of the targets chooses the map
void UUIAction_ToggleVersusMapEnable::Activated()
{
    Super::Activated();
    for (INT i = 0; i < Targets.Num(); i++) {
        const UUIList* const list = Cast<UUIList>(Targets(i));
        if (!list)
            continue;
        UUIDataStore_WarfareGameResource* const store = Cast<UUIDataStore_WarfareGameResource>(list->DataProvider.Object);
        if (store)
            if (auto* const map = Cast<UUIDataProvider_WarfareVersusMaps>(
                    store->GetElementCellValueProvider(FName(TEXT("WarfareVersusMaps")), list->Index).Object))
                map->bIncludedInMapCycle = !map->bIncludedInMapCycle;
        return;
    }
}
// 82184ec8: the map of the profile, or the first one of its cycle
void UUIAction_GetFirstMap::Activated()
{
    constexpr INT PROFILE_SelectedVersusMap = 307;
    constexpr INT MAP_Cycle = -1;
    Super::Activated();
    const UGameUISceneClient* const scenes = GetSceneClient();
    if (!scenes)
        return;
    UDataStoreClient* const stores = scenes->DataStoreManager;
    const auto* const playerStore =
        Cast<UUIDataStore_OnlinePlayerData>(stores->FindDataStore(FName(TEXT("OnlinePlayerData")), GEngine->GamePlayers(0)));
    auto* const store = Cast<UUIDataStore_WarfareGameResource>(stores->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr));
    UWarProfileSettings* const profile = playerStore && store ? Cast<UWarProfileSettings>(playerStore->ProfileProvider->Profile) : nullptr;
    if (!profile)
        return;
    INT map = 0;
    profile->GetProfileSettingValueInt(PROFILE_SelectedVersusMap, map);
    if (map == MAP_Cycle)
        profile->GetCycleMap(0, MapName);
    else if (!store->GetMapName(map, MapName))
        store->GetMapName(0, MapName);
}

// 821ee140: a host of a system link or online game tells the service about it
void AWarGame::RegisterGameWithLive()
{
    constexpr INT CONNECTION_SystemLink = 1, CONNECTION_Live = 2;
    const UGameUISceneClient* const scenes = GetSceneClient();
    if (!scenes)
        return;
    UDataStoreClient* const stores = scenes->DataStoreManager;
    const auto* const resources = Cast<UUIDataStore_WarfareGameResource>(stores->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr));
    if (!resources)
        return;
    const INT connection = appAtoi(*resources->ConnectionType);
    if (connection != CONNECTION_SystemLink && connection != CONNECTION_Live)
        return;
    auto* const store = Cast<UUIDataStore_OnlineGameSettings>(stores->FindDataStore(FName(*resources->GameSettingsDatastore), nullptr));
    if (!store)
        return;
    struct {
        AWorldInfo* WorldInfo;
        BYTE ControllerIndex;
        UBOOL ReturnValue; // (a bit field would share the byte's word, the script writes it at 8)
    } parms = {GWorld->GetWorldInfo(), 0, 0};
    store->ProcessEvent(store->FindFunctionChecked(FName(TEXT("CreateGame"))), &parms);
}
