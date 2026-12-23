#pragma once
// the walk through the actors of the world that are not static
#include "UnNavigation.h"
#include "UnWorld.h"

// goes through the actors of all levels that can move or go away
class FDynamicActorIterator {
public:
    // 821c29c0
    FDynamicActorIterator()
        : ActorIndex(GWorld->Levels(0)->iFirstDynamicActor - 1)
    {
        ++*this;
    }

    explicit operator bool() const { return !bEnd; }
    AActor* operator*() const { return Actor; }
    AActor* operator->() const { return Actor; }

    // 821e7af0
    void operator++()
    {
        Actor = nullptr;
        while (!Actor && !bEnd) {
            const ULevel* level = GWorld->Levels(LevelIndex);
            if (!IsReady(level) || ++ActorIndex >= level->Actors.Num()) {
                if (++LevelIndex >= GWorld->Levels.Num()) {
                    bEnd = 1;
                    return;
                }
                level = GWorld->Levels(LevelIndex);
                if (!IsReady(level))
                    continue;
                ActorIndex = level->iFirstDynamicActor;
                if (ActorIndex >= level->Actors.Num())
                    continue;
            }
            Actor = level->Actors(ActorIndex);
            if (Actor && Actor->bStatic)
                Actor = nullptr;
        }
    }

private:
    static UBOOL IsReady(const ULevel* level) { return !level->Field164 || GIsAssociatingLevel; }

    INT ActorIndex;
    INT LevelIndex = 0;
    UBOOL bEnd = 0;
    AActor* Actor = nullptr;
};
