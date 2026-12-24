// opcode: what the colliders have in common, and the settings of the one for two trees.
#pragma once

#include "IceCore.h"
#include "NxMath.h"

namespace Opcode
{
class BaseModel;
class MeshInterface;

// 82935838
class Collider
{
public:
    enum Flag : u32
    {
        FIRST_CONTACT = 1,
        TEMPORAL_COHERENCE = 2,
        CONTACT = 4,
        TEMPORAL_CONTACT = 8,
        NO_PRIMITIVE_TESTS = 0x10,
    };

    Collider(const Collider&) = delete;
    Collider& operator=(const Collider&) = delete;
    virtual ~Collider() = default; // 82935858, 82935868
    // null, or what is wrong with the settings.
    virtual const char* ValidateSettings() const { return nullptr; }

    bool HasContact() const { return Flags & CONTACT; }

protected:
    Collider() = default;
    // 82921b20, 82a420f8: the result of the last query goes away.
    void ResetContact() { Flags &= ~u32(CONTACT | TEMPORAL_CONTACT); }
    bool ContactFound() const { return (Flags & (FIRST_CONTACT | CONTACT)) == (FIRST_CONTACT | CONTACT); }

    u32 Flags = 0;                              // 04
    const BaseModel* CurrentModel = nullptr;    // 08
    const MeshInterface* Mesh = nullptr;        // 0c
};

// the pairs of triangles of two trees. the console makes one for each contact context and never starts a query with it, so only the
// settings are here.
class AABBTreeCollider final : public Collider
{
public:
    AABBTreeCollider() = default;               // 82a635a8
    ~AABBTreeCollider() override = default;     // 82a636a0, 82a63790
    const char* ValidateSettings() const override;  // 82a63760

    void SetFlags(u32 flags) { Flags = flags; }
    const IceContainer& GetPairs() const { return Pairs; }

    bool FullBoxBoxTest = true;                 // 110
    bool FullPrimitiveBoxTest = true;           // 111

private:
    IceContainer Pairs;                         // 10
};
}
