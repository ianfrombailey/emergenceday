// the framework under the simulation: actors, the interactions between them and the islands they form.
#pragma once

#include "CoreArray.h"

class Interaction;
class InteractionScene;

enum PxActorType
{
    PX_ACTOR_BODY = 0,
    PX_ACTOR_SHAPE = 1,
    PX_ACTOR_VOLUME = 2,
    PX_ACTOR_MESH_PAGE = 3,
};

enum InteractionType
{
    INTERACTION_CONTACT = 0,
    INTERACTION_TRIGGER = 1,
    INTERACTION_JOINT = 2,
    INTERACTION_VOLUME = 3,
    INTERACTION_MESH_PAGE = 4,
    INTERACTION_TYPE_COUNT = 5,
};

class PxActor : public CoreObject
{
public:
    PxActor(InteractionScene* scene, bool active, int type);

    // hands the actor to the scene, which deletes it later.
    virtual void Destroy();                                     // 00
    virtual bool CanBeActive() { return false; }                // 04
    virtual bool IsReadyForSleeping() = 0;                      // 08
    virtual bool Unknown0C() { return false; }                  // 0c
    virtual ~PxActor() = default;                               // 10
    virtual void OnActivate() {}                                // 14
    virtual void OnDeactivate() {}                              // 18
    // called when the first interaction gets active and when the last one stops.
    virtual void OnInteractionsChanged(bool noneActive) {}      // 1c

    void SetActive(bool active);
    void RegisterInteraction(Interaction* interaction);
    void UnregisterInteraction(Interaction* interaction);
    void OnInteractionActivityChanged(Interaction* interaction);

    int SceneIndex = -1;                                        // 04
    int Type;                                                   // 08
    InteractionScene* OwnerScene;                               // 0c
    // interactions between two bodies come first, the islands follow them.
    CoreArray<Interaction*> Interactions;                         // 10
    int InteractionCounts[INTERACTION_TYPE_COUNT] = {};         // 24
    int BodyInteractionCount = 0;                               // 38
    int ActiveInteractionCount = 0;                             // 3c
    u32 BroadPhaseEntity = 0;                                   // 40: low level handle
    u32 IslandStamp = 0;                                        // 44
    int StaticTouchCount = 0;                                   // 48: pairs that touch something without a body
    int IslandIndex = -1;                                       // 4c: the constructor leaves it unset on the console
    bool Active;                                                // 50
};

class Interaction : public CoreObject
{
public:
    Interaction(PxActor* actor0, PxActor* actor1, int type);
    virtual ~Interaction() = default;                           // 00
    virtual bool IsActive() const = 0;                          // 04
    // true when the interaction joins its actors to one island.
    virtual bool ConnectsIslands() const { return true; }       // 08
    virtual void OnActorActivityChanged(PxActor* actor) {}      // 0c
    virtual void OnActivate() {}                                // 10
    virtual void OnDeactivate() {}                              // 14

    // the constructor and the destructor of the final class call these.
    void Register();
    void Unregister();

    int& ActorIndex(const PxActor* actor) { return Actors[0] == actor ? ActorIndices[0] : ActorIndices[1]; }

    int Type;                                                   // 04
    PxActor* Actors[2];                                         // 08
    int SceneIndex = -1;                                        // 10
    int ActorIndices[2] = {-1, -1};                             // 14
};

class InteractionScene
{
public:
    void AddActor(PxActor* actor);
    void RemoveActor(PxActor* actor);
    void AddInteraction(Interaction* interaction);
    void RemoveInteraction(Interaction* interaction);
    void OnActorActivityChanged(PxActor* actor);
    void DeleteReleasedActors();
    // groups the active actors into islands. an island whose actors are all ready goes to sleep, unless that is forbidden.
    void BuildIslands(bool keepAwake);
    // makes the island of an actor that is not in one yet.
    void BuildIsland(PxActor* actor);
    bool IsInIsland(const PxActor* actor) const { return actor->IslandStamp == IslandStamp && actor->IslandIndex != -1; }
    int GetIslandSize(u32 island) const;

    CoreArray<PxActor*> Actors;                                   // 00: the active ones first
    u32 ActiveActorCount = 0;                                   // 14
    u32 MaxActiveActors = 0xffffffff;                           // 18
    CoreArray<Interaction*> Interactions[INTERACTION_TYPE_COUNT]; // 1c: the active ones first
    int ActiveInteractionCounts[INTERACTION_TYPE_COUNT] = {};   // 80
    CoreArray<PxActor*> IslandActors;                             // 94
    CoreArray<u32> IslandStarts;                                  // a8
    u32 IslandCount = 0;                                        // bc
    CoreArray<u8> IslandHasCounter;                               // c0
    CoreArray<PxActor*> ReleasedActors;                           // d4
    u32 IslandStamp = 0;                                        // f0

private:
    void UpdateInteractionActivity(Interaction* interaction);
    void SwapActors(u32 a, u32 b);
    void SwapInteractions(int type, int a, int b);
};
