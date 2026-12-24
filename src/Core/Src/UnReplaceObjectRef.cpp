#include "UnReplaceObjectRef.h"
#include "UnClass.h"

static UBOOL IsInside(const UObject* object, const UObject* outer)
{
    for (object = object->Outer; object; object = object->Outer)
        if (object == outer)
            return 1;
    return 0;
}

FArchiveReplaceObjectRef::FArchiveReplaceObjectRef(UObject* searchObject, const TMap<UObject*, UObject*>& replacementMap, UBOOL bNullPrivateRefs,
    UBOOL bIgnoreOuterRef, UBOOL bIgnoreArchetypeRef)
    : SearchObject(searchObject), ReplacementMap(replacementMap), bNullPrivateReferences(bNullPrivateRefs)
{
    ArIsObjectReferenceCollector = 1;
    ArIgnoreArchetypeRef = bIgnoreArchetypeRef;
    ArIgnoreOuterRef = bIgnoreOuterRef;
    if (SearchObject && ReplacementMap.Num() > 0) {
        SerializedObjects.AddItem(SearchObject);
        SerializeObject(SearchObject);
    }
}

void FArchiveReplaceObjectRef::SerializeObject(UObject* object)
{
    if (!object->HasAnyFlags(RF_ClassDefaultObject)) {
        object->Serialize(*this);
        return;
    }
    ArSerializingDefaults++;
    object->Class->SerializeDefaultObject(object, *this);
    ArSerializingDefaults--;
}

// 822e26b0
FArchive& FArchiveReplaceObjectRef::operator<<(UObject*& object)
{
    if (!object)
        return *this;
    if (UObject* const* replacement = ReplacementMap.Find(object)) {
        object = *replacement;
        Count++;
        return *this;
    }
    if (object != SearchObject && !IsInside(object, SearchObject)) {
        if (bNullPrivateReferences && !object->HasAnyFlags(RF_Public))
            object = nullptr;
        return *this;
    }
    if (SerializedObjects.FindItem(object) == -1) {
        SerializedObjects.AddItem(object);
        SerializeObject(object);
    }
    return *this;
}
