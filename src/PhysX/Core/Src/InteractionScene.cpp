#include "InteractionScene.h"

#include <utility>

namespace
{
constexpr const char* PxActorFile = NX_SOURCE_FILE("Framework\\src\\PxActor.cpp");
constexpr const char* TooManyBodies =
    "Body::setActive: Limit of %d active bodies reached! Body activation is denied.";
}

// 829bb118 and the other list edits swap two entries and correct their indices.
void InteractionScene::SwapActors(u32 a, u32 b)
{
    std::swap(Actors[a], Actors[b]);
    Actors[a]->SceneIndex = static_cast<int>(a);
    Actors[b]->SceneIndex = static_cast<int>(b);
}

void InteractionScene::SwapInteractions(int type, int a, int b)
{
    CoreArray<Interaction*>& list = Interactions[type];
    std::swap(list[a], list[b]);
    list[a]->SceneIndex = a;
    list[b]->SceneIndex = b;
}

// 829bb8c0
void InteractionScene::AddActor(PxActor* actor)
{
    actor->SceneIndex = static_cast<int>(Actors.Size());
    Actors.PushBack(actor);
    if (actor->Active)
    {
        if (static_cast<u32>(actor->SceneIndex) > ActiveActorCount)
            SwapActors(actor->SceneIndex, ActiveActorCount);
        ++ActiveActorCount;
    }
    actor->IslandStamp = IslandStamp;
}

// 829bb118
void InteractionScene::RemoveActor(PxActor* actor)
{
    const u32 index = actor->SceneIndex;
    Actors.ReplaceWithLast(index);
    actor->SceneIndex = -1;
    if (index < Actors.Size())
        Actors[index]->SceneIndex = static_cast<int>(index);
    if (index >= ActiveActorCount)
        return;
    --ActiveActorCount;
    if (ActiveActorCount < Actors.Size())
        SwapActors(index, ActiveActorCount);
}

// 829bba50
void InteractionScene::AddInteraction(Interaction* interaction)
{
    const int type = interaction->Type;
    CoreArray<Interaction*>& list = Interactions[type];
    interaction->SceneIndex = static_cast<int>(list.Size());
    list.PushBack(interaction);
    if (interaction->IsActive())
    {
        if (interaction->SceneIndex > ActiveInteractionCounts[type])
            SwapInteractions(type, interaction->SceneIndex, ActiveInteractionCounts[type]);
        ++ActiveInteractionCounts[type];
    }
    interaction->Actors[0]->IslandStamp = IslandStamp;
    interaction->Actors[1]->IslandStamp = IslandStamp;
}

// 829bb1d0
void InteractionScene::RemoveInteraction(Interaction* interaction)
{
    const int type = interaction->Type;
    const int index = interaction->SceneIndex;
    CoreArray<Interaction*>& list = Interactions[type];
    list.ReplaceWithLast(index);
    interaction->SceneIndex = -1;
    if (index < static_cast<int>(list.Size()))
        list[index]->SceneIndex = index;
    if (index >= ActiveInteractionCounts[type])
        return;
    const int last = --ActiveInteractionCounts[type];
    if (last < static_cast<int>(list.Size()))
        SwapInteractions(type, index, last);
}

// 829bae98
void InteractionScene::UpdateInteractionActivity(Interaction* interaction)
{
    const int type = interaction->Type;
    int& activeCount = ActiveInteractionCounts[type];
    if (interaction->SceneIndex >= activeCount && interaction->IsActive())
    {
        if (activeCount < static_cast<int>(Interactions[type].Size()))
            SwapInteractions(type, interaction->SceneIndex, activeCount);
        ++activeCount;
        interaction->OnActivate();
    }
    else if (interaction->SceneIndex < activeCount && !interaction->IsActive())
    {
        if (activeCount > 1)
            SwapInteractions(type, interaction->SceneIndex, activeCount - 1);
        --activeCount;
        interaction->OnDeactivate();
    }
    else
    {
        return;
    }
    interaction->Actors[0]->OnInteractionActivityChanged(interaction);
    interaction->Actors[1]->OnInteractionActivityChanged(interaction);
}

// 829bb2b0
void InteractionScene::OnActorActivityChanged(PxActor* actor)
{
    const u32 index = actor->SceneIndex;
    if (index >= ActiveActorCount)
    {
        if (!actor->Active)
            return;
        if (ActiveActorCount < Actors.Size())
            SwapActors(index, ActiveActorCount);
        ++ActiveActorCount;
        for (u32 i = 0; i < actor->Interactions.Size(); ++i)
        {
            Interaction* interaction = actor->Interactions[i];
            const int count0 = interaction->Actors[0]->ActiveInteractionCount;
            const int count1 = interaction->Actors[1]->ActiveInteractionCount;
            UpdateInteractionActivity(interaction);
            if (interaction->Actors[0]->ActiveInteractionCount != 0 && count0 == 0)
                interaction->Actors[0]->OnInteractionsChanged(false);
            if (actor->Interactions[i]->Actors[1]->ActiveInteractionCount != 0 && count1 == 0)
                actor->Interactions[i]->Actors[1]->OnInteractionsChanged(false);
            actor->Interactions[i]->OnActorActivityChanged(actor);
        }
        return;
    }
    if (actor->Active)
        return;
    if (ActiveActorCount > 1)
        SwapActors(index, ActiveActorCount - 1);
    --ActiveActorCount;
    for (u32 i = 0; i < actor->Interactions.Size(); ++i)
    {
        Interaction* interaction = actor->Interactions[i];
        const int count0 = interaction->Actors[0]->ActiveInteractionCount;
        const int count1 = interaction->Actors[1]->ActiveInteractionCount;
        UpdateInteractionActivity(interaction);
        actor->Interactions[i]->OnActorActivityChanged(actor);
        if (actor->Interactions[i]->Actors[0]->ActiveInteractionCount == 0 && count0 != 0)
            actor->Interactions[i]->Actors[0]->OnInteractionsChanged(true);
        if (actor->Interactions[i]->Actors[1]->ActiveInteractionCount == 0 && count1 != 0)
            actor->Interactions[i]->Actors[1]->OnInteractionsChanged(true);
    }
}

// 829bb078
void InteractionScene::DeleteReleasedActors()
{
    for (u32 i = 0; i < ReleasedActors.Size(); ++i)
    {
        delete ReleasedActors[i];
        ReleasedActors[i] = nullptr;
    }
    ReleasedActors.Truncate(0);
}

// 829bbc18
void InteractionScene::BuildIslands(bool keepAwake)
{
    ++IslandStamp;
    IslandActors.Truncate(0);
    IslandStarts.Truncate(0);
    IslandHasCounter.Truncate(0);
    IslandCount = 0;
    if (ActiveActorCount == 0)
        return;

    // the active list changes while islands wake up or go to sleep. the console copies it to the stack.
    const u32 activeCount = ActiveActorCount;
    CoreArray<PxActor*> active;
    active.Reserve(activeCount);
    for (u32 i = 0; i < activeCount; ++i)
        active.PushBack(Actors[i]);

    CoreArray<PxActor*> stack;
    for (u32 i = 0; i < activeCount; ++i)
    {
        PxActor* seed = active[i];
        if (seed->IslandStamp == IslandStamp)
            continue;
        seed->IslandStamp = IslandStamp;
        bool readyForSleeping = !keepAwake;
        bool hasCounter = false;
        stack.PushBack(seed);
        IslandStarts.PushBack(IslandActors.Size());
        while (stack.Size() != 0)
        {
            PxActor* actor = stack.PopBack();
            if (actor->Active)
            {
                IslandActors.PushBack(actor);
                actor->IslandIndex = static_cast<int>(IslandStarts.Size()) - 1;
            }
            if (readyForSleeping && !actor->IsReadyForSleeping())
                readyForSleeping = false;
            if (actor->CounterForIslands > 0)
                hasCounter = true;
            for (int j = 0; j < actor->BodyInteractionCount; ++j)
            {
                Interaction* interaction = actor->Interactions[j];
                if (!interaction->ConnectsIslands())
                    continue;
                PxActor* other = interaction->Actors[0] == actor ? interaction->Actors[1] : interaction->Actors[0];
                if (other->IslandStamp == IslandStamp)
                    continue;
                stack.PushBack(other);
                other->SetActive(true);
                other->IslandStamp = IslandStamp;
            }
        }
        if (readyForSleeping)
        {
            const u32 start = IslandStarts[IslandStarts.Size() - 1];
            for (u32 j = start; j < IslandActors.Size(); ++j)
            {
                IslandActors[j]->SetActive(false);
                IslandActors[j]->IslandIndex = -1;
            }
            IslandActors.Truncate(start);
            IslandStarts.PopBack();
        }
        else
        {
            IslandHasCounter.PushBack(hasCounter);
        }
    }
    IslandCount = IslandStarts.Size();
}

// 829bc3b8
void InteractionScene::BuildIsland(PxActor* actor)
{
    if (actor->OwnerScene->IsInIsland(actor))
        return;
    actor->IslandStamp = IslandStamp;
    CoreArray<PxActor*> stack;
    stack.PushBack(actor);
    IslandStarts.PushBack(IslandActors.Size());
    while (stack.Size() != 0)
    {
        PxActor* current = stack.PopBack();
        IslandActors.PushBack(current);
        current->IslandIndex = static_cast<int>(IslandStarts.Size()) - 1;
        for (int i = 0; i < current->BodyInteractionCount; ++i)
        {
            Interaction* interaction = current->Interactions[i];
            if (!interaction->ConnectsIslands())
                continue;
            PxActor* other = interaction->Actors[0] == current ? interaction->Actors[1] : interaction->Actors[0];
            if (other->OwnerScene->IsInIsland(other))
                continue;
            stack.PushBack(other);
            other->IslandStamp = IslandStamp;
        }
    }
}

// 829bb018
int InteractionScene::GetIslandSize(u32 island) const
{
    if (island == IslandStarts.Size() - 1)
        return static_cast<int>(IslandActors.Size() - IslandStarts[island]);
    return static_cast<int>(IslandStarts[island + 1] - IslandStarts[island]);
}

// 82a31340
PxActor::PxActor(InteractionScene* scene, bool active, int type) : Type(type), OwnerScene(scene), Active(active)
{
    if (active && scene->ActiveActorCount >= scene->MaxActiveActors)
    {
        Active = false;
        NxReportError(NXE_INVALID_OPERATION, PxActorFile, 0xd, 0, TooManyBodies, scene->MaxActiveActors);
    }
    scene->AddActor(this);
    Interactions.Reserve(4);
}

// 82a31570
void PxActor::Destroy()
{
    OwnerScene->RemoveActor(this);
    OwnerScene->ReleasedActors.PushBack(this);
    Interactions.Truncate(0);
    BroadPhaseEntity = 0;
    BodyInteractionCount = 0;
    CounterForIslands = 0;
}

// 82a30b78
void PxActor::SetActive(bool active)
{
    if (Active == active)
        return;
    if (!active)
    {
        Active = false;
        OwnerScene->OnActorActivityChanged(this);
        OnDeactivate();
        return;
    }
    if (OwnerScene->ActiveActorCount >= OwnerScene->MaxActiveActors)
    {
        NxReportError(NXE_INVALID_OPERATION, PxActorFile, 0x2d, 0, TooManyBodies, OwnerScene->MaxActiveActors);
        return;
    }
    if (!CanBeActive())
        return;
    Active = true;
    OnActivate();
    OwnerScene->OnActorActivityChanged(this);
}

// 82a30c60
void PxActor::OnInteractionActivityChanged(Interaction* interaction)
{
    ActiveInteractionCount += interaction->IsActive() ? 1 : -1;
}

// 82a30d28
void PxActor::RegisterInteraction(Interaction* interaction)
{
    const bool bodies = interaction->Actors[0]->Type == PX_ACTOR_BODY && interaction->Actors[1]->Type == PX_ACTOR_BODY;
    if (bodies && static_cast<int>(Interactions.Size()) != BodyInteractionCount)
    {
        Interaction* moved = Interactions[BodyInteractionCount];
        Interactions.PushBack(moved);
        moved->ActorIndex(this) = static_cast<int>(Interactions.Size()) - 1;
        Interactions[BodyInteractionCount] = interaction;
        interaction->ActorIndex(this) = BodyInteractionCount;
    }
    else
    {
        Interactions.PushBack(interaction);
        interaction->ActorIndex(this) = static_cast<int>(Interactions.Size()) - 1;
    }
    if (bodies)
        ++BodyInteractionCount;
    if (interaction->IsActive() && ++ActiveInteractionCount == 1)
        OnInteractionsChanged(false);
    ++InteractionCounts[interaction->Type];
}

// 82a31190
void PxActor::UnregisterInteraction(Interaction* interaction)
{
    int index = interaction->ActorIndex(this);
    if (index < BodyInteractionCount)
    {
        --BodyInteractionCount;
        Interactions[index] = Interactions[BodyInteractionCount];
        Interactions[index]->ActorIndex(this) = index;
        index = BodyInteractionCount;
    }
    Interactions.ReplaceWithLast(index);
    if (index < static_cast<int>(Interactions.Size()))
        Interactions[index]->ActorIndex(this) = index;
    if (interaction->IsActive() && --ActiveInteractionCount == 0)
        OnInteractionsChanged(true);
    --InteractionCounts[interaction->Type];
}

// 82a408c8
Interaction::Interaction(PxActor* actor0, PxActor* actor1, int type) : Type(type), Actors{actor0, actor1} {}

// 82a40908
void Interaction::Register()
{
    Actors[0]->OwnerScene->AddInteraction(this);
    Actors[0]->RegisterInteraction(this);
    Actors[1]->RegisterInteraction(this);
}

// 82a40958
void Interaction::Unregister()
{
    Actors[0]->UnregisterInteraction(this);
    Actors[1]->UnregisterInteraction(this);
    Actors[0]->OwnerScene->RemoveInteraction(this);
    OnDeactivate();
}
