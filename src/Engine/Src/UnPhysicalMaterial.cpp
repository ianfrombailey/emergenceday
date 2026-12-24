// what a surface is made of for the physics, for sounds and for effects.
#include "Decomp.h"
#include "EngineClasses.h"
#include "UnClass.h"

// 8245c800: the properties of the game go with the material, and what they refer to goes with them
UBOOL UPhysicalMaterial::Rename(const TCHAR* newName, UObject* newOuter, DWORD flags)
{
    UObject* const properties = PhysicalMaterialProperty;
    if (properties && properties->Outer == Outer) {
        for (TFieldIterator<UObjectProperty, 0> property(properties->Class); property; ++property) {
            UObject* const object = *reinterpret_cast<UObject**>(reinterpret_cast<BYTE*>(properties) + property->Offset);
            if (object && object->Outer == Outer)
                object->Rename(nullptr, properties, 0);
        }
        if (!properties->Rename(*MakeUniqueObjectName(this, properties->Class).ToString(), this, 0))
            return 0;
    }
    return UObject::Rename(newName, newOuter, flags);
}
