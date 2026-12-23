// widgets, search results and the input of the game's ui.
#include <cmath>
#include "Crt.h"
#include "UnCanvas.h"
#include "UnFullScreenMovie.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "WarUIScene.h"

namespace {

constexpr INT NumChapters = 33;
constexpr INT CONTEXT_Act = 4;
constexpr INT CONTEXT_GameMode = 0x800b;
constexpr INT PROPERTY_Chapter = 0x10000003;
constexpr INT MaxCoopPlayers = 2;

FMatrix Translation(FLOAT x, FLOAT y)
{
    FMatrix m = MatrixIdentity;
    m.WPlane.X = x;
    m.WPlane.Y = y;
    return m;
}

void AddField(TArray<FUIDataProviderField>& fields, const TCHAR* name) { fields.AddItem(FUIDataProviderField(FName(name), DATATYPE_Property, nullptr)); }

// 8218c268: a game of the campaign with room for one more
UBOOL IsOpenCoopGame(const UUIDataProvider_Settings* result)
{
    UWarCoopGameSettings* const settings = Cast<UWarCoopGameSettings>(result->Settings);
    INT mode, chapter;
    if (!settings || !settings->GetStringSettingValue(CONTEXT_GameMode, mode) || !settings->GetIntProperty(PROPERTY_Chapter, chapter))
        return 0;
    return mode == 0 && settings->NumOpenPrivateConnections + settings->NumOpenPublicConnections < MaxCoopPlayers
        && static_cast<DWORD>(chapter) < static_cast<DWORD>(NumChapters);
}

UBOOL IsVersusGame(const UUIDataProvider_Settings* result)
{
    INT mode;
    return result->Settings->GetStringSettingValue(CONTEXT_GameMode, mode) && mode;
}

template <class F>
INT CountResults(const UUIDataStore_OnlineGameSearch* store, FName fieldName, F&& isShown)
{
    if (fieldName != store->SearchResultsName)
        return 0;
    INT count = 0;
    for (INT i = 0; i < store->SearchResults.Num(); i++)
        count += isShown(store->SearchResults(i)) ? 1 : 0;
    return count;
}

template <class F>
UBOOL ListResults(const UUIDataStore_OnlineGameSearch* store, FName fieldName, TArray<INT>& elements, F&& isShown)
{
    if (fieldName != store->SearchResultsName)
        return 0;
    for (INT i = 0; i < store->SearchResults.Num(); i++)
        if (isShown(store->SearchResults(i)))
            elements.AddItem(i);
    return 1;
}

// one canvas for all widgets that a script draws, kept for good
UCanvas* GetCanvasObject()
{
    UCanvas* canvas = static_cast<UCanvas*>(UObject::StaticFindObject(UCanvas::StaticClass(), UObject::GObjTransientPkg, TEXT("CanvasObject")));
    if (!canvas)
        canvas = static_cast<UCanvas*>(
            UObject::StaticConstructObject(UCanvas::StaticClass(), UObject::GObjTransientPkg, FName(TEXT("CanvasObject")), RF_RootSet));
    return canvas;
}

// 8218c4f8
UBOOL IsStartupMoviePlaying()
{
    return GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("")) && appStricmp(*GFullScreenMovie->GameThreadGetLastMovieName(), TEXT("Startup")) == 0;
}

} // namespace

// 8218a008: the text swells and shrinks around a point of the label
void UUIPulseLabel::Render_Widget(FCanvas* canvas)
{
    if (!bPulse) {
        Super::Render_Widget(canvas);
        return;
    }
    const FLOAT phase = static_cast<FLOAT>(static_cast<DOUBLE>(appCycles()) / PulsePeriod * GSecondsPerCycle);
    const FLOAT scale = (static_cast<FLOAT>(std::sin(phase)) + 1.f) * PulseScale + PulseBase;
    FMatrix scaling = MatrixIdentity;
    scaling.XPlane.X = scaling.YPlane.Y = scaling.ZPlane.Z = scale;
    const FLOAT left = RenderBounds[UIFACE_Left];
    const FLOAT top = RenderBounds[UIFACE_Top];
    canvas->PushRelativeTransform(Translation(-left, -top) * Rotation.TransformMatrix * Translation(-PulseOrigin[0], -PulseOrigin[1]) * scaling
        * Translation(PulseOrigin[0], PulseOrigin[1]) * Translation(left, top));
    StringRenderComponent->Render_String(canvas);
    canvas->PopTransform();
}

// 8218a630: the script draws the objectives on a canvas object that covers the widget
void UUIPlayerObjectives::Render_Widget(FCanvas* canvas)
{
    if (GEngine->GamePlayers.Num() <= 0 || !GEngine->GamePlayers(0)->Actor)
        return;
    UCanvas* object = GetCanvasObject();
    object->Canvas = canvas;
    object->OrgX = RenderBounds[UIFACE_Left];
    object->OrgY = RenderBounds[UIFACE_Top];
    object->SizeX = static_cast<INT>(RenderBounds[UIFACE_Right] - RenderBounds[UIFACE_Left]);
    object->SizeY = static_cast<INT>(RenderBounds[UIFACE_Bottom] - RenderBounds[UIFACE_Top]);
    object->SceneView = nullptr;
    object->ClipX = static_cast<FLOAT>(object->SizeX);
    object->ClipY = static_cast<FLOAT>(object->SizeY);
    canvas->PushRelativeTransform(GenerateTransformMatrix());
    CallEvent(this, TEXT("RenderObjectives"), object);
    canvas->PopTransform();
}

// 8218ab50: the quality of the connection is shown as a picture
UBOOL UUIDataProvider_WarfareSearchResult::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (appStricmp(*fieldName, TEXT("QoSImage")) == 0) {
        FUIProviderFieldValue ping = {};
        if (UUIDataProvider_Settings::GetFieldValue(TEXT("PingInMs"), ping, arrayIndex)) {
            const INT milliseconds = appAtoi(*ping.StringValue);
            value.ImageValue = LatencyImages[milliseconds <= LatencyThresholds[0] ? 0 : milliseconds <= LatencyThresholds[1] ? 1 : 2];
            value.PropertyTag = FName(*fieldName);
            return 1;
        }
    }
    return Super::GetFieldValue(fieldName, value, arrayIndex);
}

// 8218acb8
void UUIDataProvider_WarfareSearchResult::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    Super::GetSupportedDataFields(fields);
    AddField(fields, TEXT("QoSImage"));
}

// 8218ad30: players in the game and places it has
UBOOL UUIDataProvider_WarTDMSearchResult::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (appStricmp(*fieldName, TEXT("PlayerRatio")) == 0) {
        FUIProviderFieldValue places = {};
        FUIProviderFieldValue open = {};
        if (Super::GetFieldValue(TEXT("NumPublicConnections"), places, arrayIndex)
            && Super::GetFieldValue(TEXT("NumOpenPublicConnections"), open, arrayIndex)) {
            const INT numOpen = appAtoi(*open.StringValue);
            const INT numPlaces = appAtoi(*places.StringValue);
            value.PropertyTag = FName(*fieldName);
            value.StringValue = Printf(TEXT("%i/%i"), numPlaces - numOpen, numPlaces);
            return 1;
        }
    }
    return Super::GetFieldValue(fieldName, value, arrayIndex);
}

// 8218af48
void UUIDataProvider_WarTDMSearchResult::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    Super::GetSupportedDataFields(fields);
    AddField(fields, TEXT("PlayerRatio"));
}

// 8218b000
UBOOL UUIDataProvider_WarCoopSearchResult::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    // the number of each chapter in its act, from 8208a4a0 and 8208a528. the first chapter to be played comes last.
    static constexpr BYTE NumberInAct[NumChapters] = {1, 2, 3, 4, 5, 6, 7, 8, 1, 2, 0, 3, 4, 5, 6, 7, 1, 2, 3, 0, 4, 5, 6, 1, 2, 3, 4, 5, 6, 1, 2, 3, 8};
    if (appStricmp(*fieldName, TEXT("ChapterString")) == 0) {
        INT chapter = -1;
        FUIProviderFieldValue act = {};
        if (Super::GetFieldValue(TEXT("Act"), act, arrayIndex) && Settings->GetIntProperty(PROPERTY_Chapter, chapter) && chapter < NumChapters) {
            value.PropertyTag = FName(*fieldName);
            value.StringValue = Printf(TEXT("%s-%i"), *act.StringValue, chapter >= 0 ? NumberInAct[chapter] : 0);
            return 1;
        }
    } else if (appStricmp(*fieldName, TEXT("ActFullName")) == 0) {
        static constexpr const TCHAR* Keys[] = {
            TEXT("Act1_GameName"), TEXT("Act2_GameName"), TEXT("Act3_GameName"), TEXT("Act4_GameName"), TEXT("Act5_GameName")};
        INT act = 0;
        if (Settings->GetStringSettingValue(CONTEXT_Act, act) && act >= 1 && act <= 5) {
            value.PropertyTag = FName(*fieldName);
            value.StringValue = Localize(TEXT("ContinueCampaignMenu"), Keys[act - 1], TEXT("WarfareGame"));
            return 1;
        }
    } else if (appStricmp(*fieldName, TEXT("ChapterFullName")) == 0) {
        INT chapter = 0;
        if (Settings->GetIntProperty(PROPERTY_Chapter, chapter) && GEngine && GEngine->GamePlayers.Num()) {
            if (AWarPC* const player = Cast<AWarPC>(GEngine->GamePlayers(0)->Actor)) {
                FString chapterName, actName;
                player->GetChapterStrings(static_cast<BYTE>(chapter), chapterName, actName);
                value.PropertyTag = FName(*fieldName);
                value.StringValue = chapterName;
                return 1;
            }
        }
    }
    return Super::GetFieldValue(fieldName, value, arrayIndex);
}

// 8218b468
void UUIDataProvider_WarCoopSearchResult::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    Super::GetSupportedDataFields(fields);
    AddField(fields, TEXT("ChapterString"));
    AddField(fields, TEXT("ChapterFullName"));
    AddField(fields, TEXT("ActFullName"));
}

// 8218c0f0
INT UWarTDMSearch_DataStore::GetElementCount(FName fieldName) { return CountResults(this, fieldName, IsVersusGame); }

// 8218c1a0
UBOOL UWarTDMSearch_DataStore::GetListElements(FName fieldName, TArray<INT>& elements) { return ListResults(this, fieldName, elements, IsVersusGame); }

// 8218c350
INT UWarCoopGameSearch_DataStore::GetElementCount(FName fieldName) { return CountResults(this, fieldName, IsOpenCoopGame); }

// 8218c3d8
UBOOL UWarCoopGameSearch_DataStore::GetListElements(FName fieldName, TArray<INT>& elements)
{
    return ListResults(this, fieldName, elements, IsOpenCoopGame);
}

// 82176d88
UBOOL UWarUIInteraction::eventShouldProcessUIInput()
{
    UBOOL result = 0;
    CallEvent(this, TEXT("ShouldProcessUIInput"), result);
    return result;
}

// 8218c5a0
void UWarUIInteraction::Tick(FLOAT deltaTime)
{
    for (INT& accepted : bAlreadyAcceptedInput)
        accepted = 0;
    Super::Tick(deltaTime);
}

// 8218c608: each gamepad gets one key through to the ui in a frame
UBOOL UWarUIInteraction::InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed)
{
    if (static_cast<DWORD>(controllerId) >= 4)
        return 0;
    if (!eventShouldProcessUIInput() || IsStartupMoviePlaying() || bAlreadyAcceptedInput[controllerId])
        return 1;
    const UBOOL isUsed = Super::InputKey(controllerId, key, eventType, amountDepressed);
    if (isUsed == 1)
        bAlreadyAcceptedInput[controllerId] = 1;
    return isUsed;
}

// 8218c6d8
UBOOL UWarUIInteraction::InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime)
{
    if (!eventShouldProcessUIInput() || IsStartupMoviePlaying())
        return 1;
    return Super::InputAxis(controllerId, key, delta, deltaTime);
}

// 8218c758
UBOOL UWarUIInteraction::InputChar(INT controllerId, TCHAR character)
{
    if (!eventShouldProcessUIInput() || IsStartupMoviePlaying())
        return 1;
    return Super::InputChar(controllerId, character);
}
