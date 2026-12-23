// how far a sound cue is heard, and the volumes of the sound groups.
#include "UnClient.h"
#include "UnMap.h"
#include "UnMath.h"
#include "UnNavigation.h"
#include "UnParticle.h"

namespace {

constexpr FLOAT UnlimitedDistance = 524288.f;

// the highest value of a distribution, a baked table starts with the lowest and the highest one
FLOAT GetMaxValue(const FRawDistributionFloat& raw)
{
    if (raw.LookupTable.Num())
        return raw.LookupTable(1);
    FLOAT low = 0.f, high = 0.f;
    raw.Distribution->GetOutRange(low, high);
    return high;
}

typedef TMap<FName, FSoundGroup*> FSoundGroupMap;
typedef TMap<FName, FSoundGroupProperties> FSoundPropertiesMap;

FSoundGroupMap& GroupMap(UAudioDevice* device) { return reinterpret_cast<FSoundGroupMap&>(device->NameToSoundGroupMap); }
FSoundPropertiesMap& PropagatedMap(UAudioDevice* device)
{
    return reinterpret_cast<FSoundPropertiesMap&>(device->NameToPropagatedSoundGroupPropertiesMap);
}

} // namespace

// 8246e640: this node and every one below it
void USoundNode::GetAllNodes(TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    const INT maxChildren = GetMaxChildNodes();
    for (INT i = 0; i < ChildNodes.Num() && (i < maxChildren || maxChildren == -1); i++)
        if (ChildNodes(i))
            ChildNodes(i)->GetAllNodes(nodes);
}

// 82470648
void USoundNodeAmbient::GetAllNodes(TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    if (Wave)
        Wave->GetAllNodes(nodes);
}

// 82470a50
void USoundNodeAmbientNonLoop::GetAllNodes(TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    for (INT i = 0; i < SoundSlots.Num(); i++)
        if (SoundSlots(i).Wave)
            SoundSlots(i).Wave->GetAllNodes(nodes);
}

// 8246d830
FLOAT USoundNodeAttenuation::MaxAudibleDistance(FLOAT currentMaxDistance) { return Larger(currentMaxDistance, GetValue(MaxRadius, 0.9f)); }

// 8246d830, the linker merged the two
FLOAT USoundNodeAmbient::MaxAudibleDistance(FLOAT currentMaxDistance) { return Larger(currentMaxDistance, GetValue(MaxRadius, 0.9f)); }

// 8246eab0: the distance so far does not count
FLOAT USoundNodeDistanceCrossFade::MaxAudibleDistance(FLOAT)
{
    FLOAT distance = 0.f;
    for (INT i = 0; i < CrossFadeInput.Num(); i++) {
        const FLOAT fadeIn = GetMaxValue(CrossFadeInput(i).FadeInDistance);
        const FLOAT fadeOut = GetMaxValue(CrossFadeInput(i).FadeOutDistance);
        if (fadeIn > distance)
            distance = fadeIn;
        if (fadeOut > distance)
            distance = fadeOut;
    }
    return distance;
}

// 8246dc78
FLOAT USoundNodeLooping::MaxAudibleDistance(FLOAT) { return UnlimitedDistance; }

// 82471d10: the distance is worked out once and kept. a cue that is behind something the first time reaches half as far from then on
UBOOL USoundCue::IsAudible(const FVector& sourceLocation, const FVector& listenerLocation, AActor* sourceActor, UBOOL& bIsOccluded, UBOOL bCheckOcclusion)
{
    if (MaxAudibleDistance == 0.f && FirstNode) {
        TArray<USoundNode*> nodes;
        FirstNode->GetAllNodes(nodes);
        for (INT i = 0; i < nodes.Num(); i++)
            MaxAudibleDistance = nodes(i)->MaxAudibleDistance(MaxAudibleDistance);
        if (MaxAudibleDistance == 0.f) {
            MaxAudibleDistance = UnlimitedDistance;
        } else if (bCheckOcclusion) {
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, sourceActor, listenerLocation, sourceLocation, TRACE_StaticSight);
            if (hit.Time < 1.f) {
                bIsOccluded = 1;
                MaxAudibleDistance *= 0.5f;
            }
        }
    }
    return Square(MaxAudibleDistance) >= SizeSquared(listenerLocation - sourceLocation);
}

// 82370108
void APlayerController::HearSound(USoundCue* cue, AActor* soundPlayer, const FVector& soundLocation, UBOOL bStopWhenOwnerDestroyed)
{
    UBOOL bIsOccluded = 0;
    if (soundPlayer != this) {
        const AActor* const listener = ViewTarget ? ViewTarget : this;
        if (!cue->IsAudible(soundLocation, listener->Location, soundPlayer, bIsOccluded, bCheckSoundOcclusion))
            return;
    }
    struct {
        USoundCue* Cue;
        AActor* SourceActor;
        FVector SourceLocation;
        BITFIELD bStopWhenOwnerDestroyed : 1;
        BITFIELD : 0;
        BITFIELD bIsOccluded : 1;
    } parms = {cue, soundPlayer, soundLocation, bStopWhenOwnerDestroyed != 0, bIsOccluded != 0};
    ProcessEvent(FindFunctionChecked(ENGINE_ClientHearSound), &parms);
}

// 822e39f0: the groups below a group are scaled with its volumes
void UAudioDevice::PropagateSoundGroup(const FSoundGroup* group, const FSoundGroupProperties* parent)
{
    for (INT i = 0; i < group->ChildGroupNames.Num(); i++) {
        const FName name = group->ChildGroupNames(i);
        const FSoundGroup* const child = GroupMap(this).FindRef(name);
        FSoundGroupProperties* const properties = PropagatedMap(this).Find(name);
        if (!child || !properties)
            continue;
        properties->Volume *= parent->Volume;
        properties->Priority *= parent->Priority;
        properties->bIsMusic |= parent->bIsMusic;
        PropagateSoundGroup(child, properties);
    }
}

// 822e3ac0
void UAudioDevice::InitSoundGroups()
{
    GroupMap(this).Empty();
    PropagatedMap(this).Empty();
    for (INT i = 0; i < SoundGroups.Num(); i++) {
        FSoundGroup& group = SoundGroups(i);
        GroupMap(this).Set(group.GroupName, &group);
        PropagatedMap(this).Set(group.GroupName, group.Properties);
    }
    const FName master(TEXT("Master"));
    if (const FSoundGroup* const group = GroupMap(this).FindRef(master))
        PropagateSoundGroup(group, PropagatedMap(this).Find(master));
}

// 823967f0
void APlayerController::SetAudioGroupVolume(FName groupName, FLOAT volume)
{
    UAudioDevice* const device = GEngine->Client ? GEngine->Client->GetAudioDevice() : nullptr;
    if (!device)
        return;
    if (FSoundGroup* const group = GroupMap(device).FindRef(groupName)) {
        group->Properties.Volume = volume;
        device->InitSoundGroups();
    }
}
