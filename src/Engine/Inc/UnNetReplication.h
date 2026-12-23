// helpers for the lists of native properties that changed since the other end got them.
#pragma once
#include <cstring>
#include <type_traits>

#include "UnNetwork.h"

struct FRigidBodyState;

namespace NetReplication {

UProperty* FindReplicatedProperty(UClass* c, const TCHAR* name);

// compares the bits, so that -0 counts as a change and a broken float is not sent for ever
template <class T>
bool Differs(const T& current, const T& sent)
{
    static_assert(std::is_trivially_copyable_v<T>);
    return memcmp(&current, &sent, sizeof(T)) != 0;
}
inline bool Differs(const FString& current, const FString& sent) { return current != sent; }

// an object the other end cannot know yet counts as sent when nothing was sent before, and the actor stays dirty
template <class T>
bool ObjectDiffers(const T* current, const T* sent, UPackageMap* map, UActorChannel* channel)
{
    if (map->CanSerializeObject(const_cast<T*>(current)))
        return current != sent;
    channel->bActorMustStayDirty = 1;
    return sent != nullptr;
}

UBOOL StateDiffers(const FRigidBodyState& current, const FRigidBodyState& sent); // 82318b70

}

// for the bodies of GetOptimizedRepList: old is what was sent, list the place for the next index
#define REP_ADD_ELEMENT(member, element)                                                                               \
    do {                                                                                                               \
        static const UProperty* const property = NetReplication::FindReplicatedProperty(StaticClass(), TEXT(#member)); \
        *list++ = property->RepIndex + (element);                                                                      \
    } while (0)
#define REP_ADD(member) REP_ADD_ELEMENT(member, 0)
#define REP(member)                                                                                                    \
    do {                                                                                                               \
        if (NetReplication::Differs(member, old->member))                                                              \
            REP_ADD(member);                                                                                           \
    } while (0)
#define REP_FLAG(member)                                                                                               \
    do {                                                                                                               \
        if (member != old->member)                                                                                     \
            REP_ADD(member);                                                                                           \
    } while (0)
#define REP_OBJECT(member)                                                                                             \
    do {                                                                                                               \
        if (NetReplication::ObjectDiffers(member, old->member, map, channel))                                          \
            REP_ADD(member);                                                                                           \
    } while (0)
