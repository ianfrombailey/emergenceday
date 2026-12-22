// FaceFX's named objects, and the word some of them keep for the game.
#pragma once

#include "FxArchive.h"

namespace OC3Ent {
namespace Face {

// an object with a name (0x08 bytes)
class FxNamedObject : public FxObject {
    // 828f3070, 828f30b0, 828f2fa0 (version 0 under FxObject, size 8), 828f2f68. 82bd2660
    FX_DECLARE_CLASS(FxNamedObject)
public:
    // 828f2e40
    FxNamedObject() : Name(FxName::NullName) {}
    // 828f2e90
    FxNamedObject(const FxNamedObject& other) : FxObject(other) { Name = other.Name; }
    // 828f2ed8 (deleting 828f3020)
    ~FxNamedObject() override {}
    // 828f2f20
    FxNamedObject& operator=(const FxNamedObject& other)
    {
        if (this != &other)
            Name = other.Name;
        return *this;
    }
    // 0x0c 828f30f0: the class version, then the name
    void Serialize(FxArchive& archive) override;

    // 828f2f60
    void SetName(const FxName& name) { Name = name; }
    const FxName& GetName() const { return Name; }

protected:
    FxName Name; // 0x04
};

// a second base with a word the game may use (0x04 bytes; 828f9348 clears it, 828f9358 copies it)
struct FxDataContainer {
    void* UserData = nullptr;
};

// reads or writes a class's version word, given its current version
u16 FxSerializeVersion(FxArchive& archive, const FxClass* desc);

// objects written in place, in arrays
template <class T>
FxArchive& FxSerializeObject(FxArchive& archive, T& object)
{
    object.Serialize(archive);
    return archive;
}

} // namespace Face
} // namespace OC3Ent
