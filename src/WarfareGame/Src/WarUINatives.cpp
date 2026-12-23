// script natives: they read their parameters and call the method.
#include "UnUISubscriberNatives.h"
#include "WarfareGameClasses.h"
#include "UnClass.h"
#include "UnScript.h"
#include "UnWorld.h"

// 821d63d0
void UUIScene_Credits::execFinishScene(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    FinishScene();
}

// 822647d8
void UUIScene_Credits::execSetupScene(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetupScene();
}

// 821d4e00
void UUIDataStore_WarfareGameResource::execTriggerLoginChangedEvent(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    TriggerLoginChangedEvent();
}

// 821d4d40
void UUIDataStore_WarfareGameResource::execTriggerSearchCompleteEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bWasSuccessful);
    P_FINISH;
    TriggerSearchCompleteEvent(bWasSuccessful);
}

// 821d4c98
void UUIDataProvider_WarGameSaves::execGetCurrentDeviceID(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(inPlayerID);
    P_FINISH;
    *static_cast<INT*>(Result) = GetCurrentDeviceID(inPlayerID);
}

// 821d5d10
void UUIScene_AttractLauncher::execUpdateMovieStatus(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateMovieStatus();
}

// 821d63d0
void UUIScene_AttractLauncher::execStopMovie(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StopMovie();
}

// 822647d8
void UUIScene_AttractLauncher::execStartMovie(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StartMovie();
}

// 82176de0
void UWarUIInteraction::eventBlockUIInput(UBOOL bBlock) { ProcessEvent(FindFunctionChecked(FName(TEXT("BlockUIInput"))), &bBlock); }

// 8218c7d8: the ui takes no input while a game is joined
void BlockUIInput(UBOOL bBlock)
{
    if (GEngine && GEngine->GameViewport)
        if (UWarUIInteraction* const controller = Cast<UWarUIInteraction>(GEngine->GameViewport->UIController))
            controller->eventBlockUIInput(bBlock);
}

SUBSCRIBER_REFRESH(UUIFadeImage)

void UUIFadeImage::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(markupText);
    P_GET_INT_OPTX(bindingIndex, -1);
    P_FINISH;
    SetDataStoreBinding(markupText, bindingIndex);
}

SUBSCRIBER_REFRESH(UUIOptionButton)
SUBSCRIBER_BOUND(UUIOptionButton)
PUBLISHER_SAVE(UUIOptionButton)
SUBSCRIBER_REFRESH(UUITextSlider)
