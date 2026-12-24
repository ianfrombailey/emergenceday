// who says something about an event of the fight, and which line.
#include "UnClass.h"
#include "UnMath.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"

namespace {

enum { ADDRESSEE_Instigator = 1, ADDRESSEE_Recipient = 2 };

template <class T>
T Ask(UObject* object, const TCHAR* name)
{
    T result{};
    object->ProcessEvent(object->FindFunctionChecked(FName(name)), &result);
    return result;
}

BYTE GetTeam(AActor* actor) { return actor ? Ask<BYTE>(actor, TEXT("GetTeamNum")) : 0; }

INT PickIndex(INT count) { return appRand() % count; }

// the lines of a speaker. combat asks for those of a fight, where there are some.
const UGUDData* GetLines(const AGUDManager* manager, AActor* actor, UBOOL& bCombat)
{
    bCombat = 0;
    UClass* lines = nullptr;
    AWarPawn* const pawn = Cast<AWarPawn>(actor);
    if (pawn && pawn->GUDDataClass) {
        lines = pawn->GUDDataClass;
        bCombat = (manager->WorldInfo->GRI && manager->WorldInfo->GRI->GameClass != AWarGameSP::StaticClass())
            || (pawn->Controller && Ask<UBOOL>(pawn->Controller, TEXT("IsInCombat")));
    } else if (const AWarRemoteSpeaker* const speaker = Cast<AWarRemoteSpeaker>(actor)) {
        lines = speaker->GUDDataClass;
    }
    return lines ? static_cast<const UGUDData*>(lines->GetDefaultObject()) : nullptr;
}

} // namespace

// 8220f4e0
UBOOL AGUDManager::HasLinesFor(AActor* speaker, INT action)
{
    UBOOL bCombat;
    const UGUDData* const data = GetLines(this, speaker, bCombat);
    if (!data)
        return 0;
    const FGUDAction& lines = data->GUDActions[action];
    return lines.LineIndices.Num() > 0 || (bCombat && lines.CombatLineIndices.Num() != 0);
}

// 8220f608: tries the roles of the event in a random order. the action of the first one with lines is the result.
INT AGUDManager::PickSpeaker(const FGUDEvent& event, AActor*& speaker)
{
    const FGUDEventProperties& properties = EventProperties[event.Id];
    TArray<INT> actions;
    for (const BYTE action : {properties.InstigatorActionID, properties.RecipientActionID, properties.TeammateWitnessActionID,
             properties.EnemyWitnessActionID})
        if (action)
            actions.AddItem(action);
    speaker = nullptr;
    TArray<AActor*> witnesses;
    while (actions.Num() > 0) {
        const INT chosen = PickIndex(actions.Num());
        const INT action = actions(chosen);
        const APlayerController* const player = GEngine->GamePlayers.Num() > 0 && GEngine->GamePlayers(0) ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (action == properties.InstigatorActionID) {
            if (event.Instigator && HasLinesFor(event.Instigator, action)) {
                speaker = event.Instigator;
                return action;
            }
        } else if (action == properties.RecipientActionID) {
            if (event.Recipient && HasLinesFor(event.Recipient, action)) {
                speaker = event.Recipient;
                return action;
            }
        } else if (player && player->Pawn) {
            const AWorldInfo* const info = GWorld->GetWorldInfo();
            const UBOOL bCampaign = Cast<AWarGameSP>(info->Game) != nullptr;
            for (APawn* p = info->PawnList; p; p = p->NextPawn) {
                const FVector way = player->Pawn->Location - p->Location;
                if (bCampaign && !(Dot(way, way) < MaxWitnessDistSq))
                    continue;
                if (p == event.Instigator || p == event.Recipient || p->bDeleteMe || p->Health <= 0 || p->bHidden)
                    continue;
                AWarPawn* const pawn = Cast<AWarPawn>(p);
                if (!pawn || pawn->bInStateReviving)
                    continue;
                const BYTE role = GetTeam(pawn) == GetTeam(event.Instigator) ? properties.TeammateWitnessActionID : properties.EnemyWitnessActionID;
                if (action == role)
                    witnesses.AddItem(pawn);
            }
            const AWarGameSP* const campaign = Cast<AWarGameSP>(WorldInfo->Game);
            if (campaign && campaign->Anya && campaign->Anya->bEnabled) {
                const BYTE role = campaign->Anya->TeamIndex == GetTeam(event.Instigator) ? properties.TeammateWitnessActionID
                                                                                         : properties.EnemyWitnessActionID;
                if (action == role)
                    witnesses.AddItem(campaign->Anya);
            }
            while (witnesses.Num() > 0) {
                const INT index = PickIndex(witnesses.Num());
                if (HasLinesFor(witnesses(index), action)) {
                    speaker = witnesses(index);
                    return action;
                }
                witnesses.Remove(index, 1);
            }
        }
        actions.Remove(chosen, 1);
    }
    return 0;
}

// 8220fb08
void AGUDManager::ChooseLineToPlay(FGUDEvent event, FGUDLine& line, AActor*& speaker, AWarPawn*& addressee, BYTE& action)
{
    AActor* chosen;
    const INT chosenAction = PickSpeaker(event, chosen);
    speaker = nullptr;
    if (!chosenAction || !chosen)
        return;
    UBOOL bCombat;
    const UGUDData* const data = GetLines(this, chosen, bCombat);
    if (!data)
        return;
    const FGUDAction& lines = data->GUDActions[chosenAction];
    const TArray<INT>& indices = bCombat && lines.CombatLineIndices.Num() ? lines.CombatLineIndices : lines.LineIndices;
    if (indices.Num() <= 0)
        return;
    line = data->GUDLines(indices(PickIndex(indices.Num())));
    speaker = chosen;
    action = static_cast<BYTE>(chosenAction);
    addressee = line.Addressee == ADDRESSEE_Instigator ? event.Instigator : line.Addressee == ADDRESSEE_Recipient ? event.Recipient : nullptr;
}
