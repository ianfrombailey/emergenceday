// the credits, the launcher of the attract movie, and what the game's resource store tells the open scenes.
#include <cmath>
#include "Crt.h"
#include "UnFullScreenMovie.h"
#include "UnMisc.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "WarUIScene.h"

namespace {

constexpr INT NumFaceLabels = 3; // quotes on one side of the picture
constexpr INT NumTextLabels = 3;
constexpr FLOAT FadePart = 0.1f; // how much of a turn a picture takes to appear

DOUBLE GCreditsStart;        // 82bd3340
UBOOL GCreditsNeedPicture;   // 82c0e8bc

FLOAT GetCreditsTime() { return static_cast<FLOAT>(static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle - GCreditsStart); }

FLOAT EaseInOut(FLOAT x) { return 3.f * x * x - 2.f * x * x * x; }

void SetOpacity(UUIScreenObject* widget, FLOAT opacity)
{
    if (widget)
        widget->Opacity = opacity;
}

void ShowButtonBar(UBOOL bShow)
{
    if (UGameUISceneClient* const scenes = GetSceneClient())
        if (UUIScene* const bar = scenes->FindSceneByTag(FName(TEXT("ButtonBar")), nullptr))
            bar->bHidden = !bShow;
}

template <class T>
T* FindWidget(UUIScene* scene, const TCHAR* name)
{
    return Cast<T>(scene->FindChild(FName(name), 1));
}

} // namespace

// 821811a0: puts the next picture and its quotes on the side that cannot be seen
void UUIScene_Credits::LoadNextImageSet(UBOOL bFront)
{
    if (CurrentImageSet < 0 || CurrentImageSet >= ImageSets.Num())
        return;
    const FCreditsImageSet& set = ImageSets(CurrentImageSet);
    if (UUIImage* const image = PhotoImage[bFront ? 0 : 1]) {
        image->Coordinates = set.TexCoords;
        image->SetImage(set.TexImage);
        if (CurrentImageSet == ImageSets.Num() - 1)
            image->SetPosition(image->GetPosition(UIFACE_Top, EVALPOS_PixelViewport, 0) + set.TexCoords.VL, UIFACE_Bottom, EVALPOS_PixelViewport, 0);
    }
    for (INT i = 0; i < NumFaceLabels; i++) {
        UUILabel* const label = QuoteLabels[(bFront ? 0 : NumFaceLabels) + i];
        if (!label)
            continue;
        if (i < set.LabelMarkup.Num()) {
            label->SetDataStoreBinding(set.LabelMarkup(i), -1);
            label->bHidden = 0;
        } else {
            label->bHidden = 1;
        }
    }
    CurrentImageSet++;
}

// 82180b60: three labels scroll up, one under the other. the one that has left the screen gets the next text and goes below the last.
void UUIScene_Credits::ScrollText()
{
    const FLOAT scroll = GetCreditsTime() / SceneTimeInSec * ScrollAmount;
    if (!CurrentTextSet) {
        for (INT i = 0; i < NumTextLabels; i++) {
            TextLabels[i]->SetDataStoreBinding(TextSets(i), -1);
            TextLabels[i]->RefreshPosition();
        }
        for (INT i = 0; i < NumTextLabels; i++) {
            UUIScreenObject* const above = i ? static_cast<UUIScreenObject*>(TextLabels[i - 1]) : this;
            StartOffset[i] = above->GetPosition(UIFACE_Bottom, EVALPOS_PixelViewport, 0);
            TextLabels[i]->SetPosition(StartOffset[i] + scroll, UIFACE_Top, EVALPOS_PixelViewport, 0);
        }
        CurrentTextSet = NumTextLabels;
    } else {
        for (INT i = 0; i < NumTextLabels; i++) {
            UUILabel* const label = TextLabels[i];
            if (!(label->RenderBounds[UIFACE_Bottom] < 0.f))
                continue;
            if (CurrentTextSet < TextSets.Num()) {
                const INT last = (i + NumTextLabels - 1) % NumTextLabels;
                label->SetDataStoreBinding(TextSets(CurrentTextSet), -1);
                label->RefreshPosition();
                StartOffset[i] = StartOffset[last] + TextLabels[last]->RenderBounds[UIFACE_Bottom] - TextLabels[last]->RenderBounds[UIFACE_Top];
                CurrentTextSet++;
            } else {
                label->bHidden = 1;
            }
        }
    }
    for (INT i = 0; i < NumTextLabels; i++)
        TextLabels[i]->SetPosition(StartOffset[i] + scroll, UIFACE_Top, EVALPOS_PixelViewport, 0);
}

// 82181388: two pictures take turns, one fades in while the other fades out
void UUIScene_Credits::Tick(FLOAT deltaTime)
{
    UpdateScene();
    if (!GIsGame)
        return;
    const FLOAT elapsed = GetCreditsTime();
    if (!(elapsed < SceneTimeInSec)) {
        if (UGameUISceneClient* const scenes = GetSceneClient())
            scenes->CloseScene(this);
        return;
    }

    // a turn is the time of the front picture and the one on the back
    const FLOAT turn = (SceneTimeInSec - (DelayBeforePictures + DelayAfterPictures)) / static_cast<FLOAT>(ImageSets.Num()) * 2.f;
    const FLOAT fade = turn * FadePart;
    if (elapsed <= DelayBeforePictures || elapsed >= SceneTimeInSec - DelayAfterPictures + fade) {
        for (UUIImage* const image : PhotoImage)
            SetOpacity(image, 0.f);
        for (UUILabel* const label : QuoteLabels)
            SetOpacity(label, 0.f);
        ScrollText();
        return;
    }

    const FLOAT hold = turn * 0.5f - fade;
    const FLOAT time = std::fmod(elapsed - DelayBeforePictures, turn);
    const UBOOL hasMore = CurrentImageSet < ImageSets.Num();
    FLOAT front;
    UBOOL frontStays = 0;
    UBOOL backStays = 0;
    if (time <= fade) {
        front = EaseInOut(time / fade);
        backStays = 1;
        if (hasMore)
            frontStays = GCreditsNeedPicture = 1;
    } else if (time <= hold + fade) {
        front = 1.f;
        frontStays = 1;
        if (GCreditsNeedPicture) {
            LoadNextImageSet(0);
            GCreditsNeedPicture = 0;
        }
    } else if (time <= fade * 2.f + hold) {
        front = 1.f - EaseInOut((time - (hold + fade)) / fade);
        frontStays = 1;
        if (hasMore)
            backStays = GCreditsNeedPicture = 1;
    } else {
        front = 0.f;
        backStays = 1;
        if (GCreditsNeedPicture) {
            LoadNextImageSet(1);
            GCreditsNeedPicture = 0;
        }
    }

    UBOOL hasAllWidgets = PhotoImage[0] && PhotoImage[1];
    for (const UUILabel* const label : QuoteLabels)
        hasAllWidgets = hasAllWidgets && label;
    if (hasAllWidgets) {
        FLOAT back = 1.f - front;
        const UBOOL isLast = CurrentImageSet == ImageSets.Num();
        if (isLast && CurrentImageSet % 2 == 0 && !frontStays)
            front = 0.f;
        if (CurrentImageSet == 1 || (isLast && CurrentImageSet % 2 == 1 && !backStays))
            back = 0.f;
        PhotoImage[0]->Opacity = front;
        PhotoImage[1]->Opacity = back;
        for (INT i = 0; i < NumFaceLabels; i++) {
            QuoteLabels[i]->Opacity = front;
            QuoteLabels[NumFaceLabels + i]->Opacity = back;
        }
    }
    ScrollText();
}

// 821806b8
void UUIScene_Credits::SetupScene()
{
    static constexpr const TCHAR* QuoteNames[] = {TEXT("lblQuote_Front_1"), TEXT("lblQuote_Front_2"), TEXT("lblQuote_Front_3"),
        TEXT("lblQuote_Back_1"), TEXT("lblQuote_Back_2"), TEXT("lblQuote_Back_3")};
    static constexpr const TCHAR* TextNames[] = {TEXT("credits_01"), TEXT("credits_02"), TEXT("credits_03")};
    PhotoImage[0] = FindWidget<UUIImage>(this, TEXT("imgPhoto_Front"));
    PhotoImage[1] = FindWidget<UUIImage>(this, TEXT("imgPhoto_Back"));
    for (INT i = 0; i < NumFaceLabels * 2; i++)
        QuoteLabels[i] = FindWidget<UUILabel>(this, QuoteNames[i]);
    for (INT i = 0; i < NumTextLabels; i++)
        TextLabels[i] = FindWidget<UUILabel>(this, TextNames[i]);
    for (UUIImage* const image : PhotoImage)
        SetOpacity(image, 0.f);
    for (UUILabel* const label : QuoteLabels)
        SetOpacity(label, 0.f);

    GCreditsStart = static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle;
    if (GIsGame) {
        LoadNextImageSet(1);
        ScrollText();
        ShowButtonBar(0);
    }
}

// 82180ac0
void UUIScene_Credits::FinishScene() { ShowButtonBar(1); }

// 8218a850
void UUIScene_AttractLauncher::Tick(FLOAT deltaTime)
{
    struct {
        FLOAT DeltaTime;
        AWorldInfo* WorldInfo;
    } parms = {deltaTime, static_cast<AWorldInfo*>(GWorld->CurrentLevel->Actors(0))};
    CallEvent(this, TEXT("UpdateScene"), parms);
    UpdateScene();
}

// 8218a8d0: a local player plays the movie, without one the scene does it
void UUIScene_AttractLauncher::StartMovie()
{
    UBOOL hasLocalPlayer = 0;
    for (AController* c = GetWorldInfo()->ControllerList; c; c = c->NextController) {
        AWarPC* const player = Cast<AWarPC>(c);
        if (!player)
            continue;
        hasLocalPlayer = hasLocalPlayer || player->IsLocalPlayerController();
        SceneInputMode = INPUTMODE_Free;
        FString movie = AttractMovieName;
        CallEvent(player, TEXT("ClientPlayMovie"), movie);
    }
    if (!hasLocalPlayer) {
        SceneInputMode = INPUTMODE_Free;
        GFullScreenMovie->GameThreadPlayMovie(0, *AttractMovieName, 0);
    }
    bMoviePlaying = 1;
}

// 8218a9b8
void UUIScene_AttractLauncher::StopMovie()
{
    UBOOL hasLocalPlayer = 0;
    for (AController* c = GetWorldInfo()->ControllerList; c; c = c->NextController) {
        AWarPC* const player = Cast<AWarPC>(c);
        if (!player)
            continue;
        hasLocalPlayer = hasLocalPlayer || player->IsLocalPlayerController();
        SceneInputMode = INPUTMODE_None;
        struct {
            FString MovieName;
            INT InRound;
        } parms = {AttractMovieName, 0};
        CallEvent(player, TEXT("ClientStopMovie"), parms);
    }
    if (!hasLocalPlayer) {
        SceneInputMode = INPUTMODE_None;
        GFullScreenMovie->GameThreadStopMovie(0.f);
    }
    bMoviePlaying = 0;
}

// 8218aa88
void UUIScene_AttractLauncher::UpdateMovieStatus()
{
    if (bMoviePlaying && GFullScreenMovie->GameThreadIsMovieFinished(*AttractMovieName)) {
        SceneInputMode = INPUTMODE_None;
        bMoviePlaying = 0;
    }
}

// 82180188
UBOOL UUIDataStore_WarfareGameResource::GetMapName(INT index, FString& name)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(FName(TEXT("WarfareVersusMaps")), providers);
    const auto* const map = index >= 0 && index < providers.Num() ? Cast<UUIDataProvider_WarfareVersusMaps>(providers(index)) : nullptr;
    if (!map)
        return 0;
    name = map->MapName;
    return 1;
}

// 82180360
void UUIDataStore_WarfareGameResource::TriggerLoginChangedEvent()
{
    if (!GetSceneClient()->ActiveScenes.Num() || !GEngine || !GEngine->GamePlayers.Num() || !IsMap(TEXT("warstart")))
        return;
    if (AWarPC* const player = Cast<AWarPC>(GEngine->GamePlayers(0)->Actor))
        player->bLoginChanged = 1;
}

// 82180450
void UUIDataStore_WarfareGameResource::TriggerSearchCompleteEvent(UBOOL bWasSuccessful)
{
    const UGameUISceneClient* const scenes = GetSceneClient();
    for (INT i = 0; i < scenes->ActiveScenes.Num(); i++) {
        TArray<UUIEvent*> events;
        scenes->ActiveScenes(i)->ActivateEventByClass(-1, UUIEvent_MatchSearchComplete::StaticClass(), nullptr, 0, TArray<INT>(), &events);
        for (INT j = 0; j < events.Num(); j++) {
            UUIEvent_MatchSearchComplete* const event = Cast<UUIEvent_MatchSearchComplete>(events(j));
            if (!event)
                continue;
            event->bHasMatches = bWasSuccessful;
            TArray<INT*> variables;
            event->GetBoolVars(variables, TEXT("Has Matches"));
            for (INT k = 0; k < variables.Num(); k++)
                *variables(k) = bWasSuccessful;
        }
    }
}
