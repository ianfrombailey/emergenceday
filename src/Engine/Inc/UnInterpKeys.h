// what the tracks of a matinee do with an array of keys that is sorted by time.
#pragma once

#include "EngineClasses.h"
#include <cmath>

inline FLOAT& KeyTime(FEventTrackKey& key) { return key.Time; }
inline FLOAT& KeyTime(FDirectorTrackCut& key) { return key.Time; }
inline FLOAT& KeyTime(FSoundTrackKey& key) { return key.Time; }
inline FLOAT& KeyTime(FFaceFXTrackKey& key) { return key.StartTime; }
inline FLOAT& KeyTime(FAnimControlTrackKey& key) { return key.StartTime; }

template<class Key>
FLOAT GetTrackKeyTime(TArray<Key>& keys, INT index) { return index >= 0 && index < keys.Num() ? KeyTime(keys(index)) : 0.f; }

// before the first key that is not earlier
template<class Key>
INT InsertTrackKey(TArray<Key>& keys, Key key, FLOAT time)
{
    INT i = 0;
    while (i < keys.Num() && !(time <= KeyTime(keys(i))))
        i++;
    KeyTime(key) = time;
    keys.InsertItem(key, i);
    return i;
}
template<class Key>
INT SetTrackKeyTime(TArray<Key>& keys, INT index, FLOAT time, UBOOL bUpdateOrder)
{
    if (index < 0 || index >= keys.Num())
        return index;
    if (!bUpdateOrder) {
        KeyTime(keys(index)) = time;
        return index;
    }
    const Key key = keys(index);
    keys.Remove(index);
    return InsertTrackKey(keys, key, time);
}
template<class Key>
void RemoveTrackKey(TArray<Key>& keys, INT index)
{
    if (index >= 0 && index < keys.Num())
        keys.Remove(index);
}
template<class Key>
INT DuplicateTrackKey(TArray<Key>& keys, INT index, FLOAT time)
{
    return index >= 0 && index < keys.Num() ? InsertTrackKey(keys, Key(keys(index)), time) : -1;
}
template<class Key>
UBOOL GetClosestTrackKey(TArray<Key>& keys, FLOAT position, const TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    if (keys.Num() == 0)
        return 0;
    UBOOL found = 0;
    FLOAT closest = 0.f;
    FLOAT smallest = 3.4e38f;
    for (INT i = 0; i < keys.Num(); i++) {
        if (ignoreKeys.FindItem(i) != -1)
            continue;
        const FLOAT distance = std::fabs(KeyTime(keys(i)) - position);
        if (distance < smallest) {
            smallest = distance;
            closest = KeyTime(keys(i));
            found = 1;
        }
    }
    snapPosition = closest;
    return found;
}

// the actor or component that holds the property a path names, and the offset of the property in it
BYTE* FindPropertyContainer(INT& offset, AActor* actor, FName path); // 82347350

inline AActor* GetTrackActor(const UInterpTrackInst* trackInst)
{
    AActor* const actor = static_cast<UInterpGroupInst*>(trackInst->Outer)->GroupActor;
    return actor && !actor->bDeleteMe ? actor : nullptr;
}
inline USeqAct_Interp* GetTrackAction(const UInterpTrackInst* trackInst)
{
    return static_cast<USeqAct_Interp*>(trackInst->Outer->Outer);
}
