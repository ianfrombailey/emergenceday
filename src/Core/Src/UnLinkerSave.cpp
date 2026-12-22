// writes packages. the console game never makes one.
#include "UnLinker.h"

IMPLEMENT_CLASS(ULinkerSave)

void ULinkerSave::BeginDestroy()
{
    delete Saver;
    Saver = nullptr;
    Super::BeginDestroy();
}

FArchive& ULinkerSave::operator<<(UObject*& object)
{
    INT index = object ? ObjectIndices(object->Index) : 0;
    return static_cast<FArchive&>(*this) << index;
}

FArchive& ULinkerSave::operator<<(FName& name)
{
    INT index = NameIndices(name.Index);
    INT number = name.Number;
    return static_cast<FArchive&>(*this) << index << number;
}
