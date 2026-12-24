#pragma once
#include "UnArchive.h"
#include "UnMap.h"

// replaces references in an object and everything inside of it (0x88 bytes, 820d81c0)
class FArchiveReplaceObjectRef : public FArchive {
public:
    // 822e25b0: does its work right away
    FArchiveReplaceObjectRef(UObject* searchObject, const TMap<UObject*, UObject*>& replacementMap, UBOOL bNullPrivateRefs, UBOOL bIgnoreOuterRef,
        UBOOL bIgnoreArchetypeRef);
    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override; // 822e26b0

    INT GetCount() const { return Count; }

private:
    void SerializeObject(UObject* object);

    UObject* SearchObject;                          // 0x6c
    const TMap<UObject*, UObject*>& ReplacementMap; // 0x70
    INT Count = 0;                                  // 0x74
    TArray<UObject*> SerializedObjects;             // 0x78
    UBOOL bNullPrivateReferences;                   // 0x84, private objects of others are cleared
};
