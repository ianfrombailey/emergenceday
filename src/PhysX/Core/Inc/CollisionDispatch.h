// 82bd2df8: finds the function for two shape types.
#pragma once

#include "ContactPair.h"
#include "TriggerPairs.h"

constexpr int SHAPE_TYPE_COUNT = 10;

using ContactFunction = void (*)(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context);
using OverlapFunction = bool (*)(ShapeSim& a, ShapeSim& b, OverlapCache& cache, ContactContext& context);

class CollisionDispatch
{
public:
    CollisionDispatch();

    // makes a part for each pair of single shapes. without a contact function the low level makes the contacts.
    void AddParts(ShapeSim* a, ShapeSim* b, ContactPair& pair) const;
    void AddTriggerParts(ShapeSim* a, ShapeSim* b, ContactPair& pair) const;
    void GenerateContacts(ShapeSim* a, ShapeSim* b, ContactPair& pair, ContactContext& context) const;

    // the smaller type comes first.
    ContactFunction Contacts[SHAPE_TYPE_COUNT][SHAPE_TYPE_COUNT] = {};      // 04
    OverlapFunction Overlaps[SHAPE_TYPE_COUNT][SHAPE_TYPE_COUNT] = {};      // 194
    // for a mesh that is no height field, the other table has the height fields.
    ContactFunction MeshContacts[SHAPE_TYPE_COUNT] = {};                    // 324
};

extern CollisionDispatch GCollisionDispatch;
// two fast bodies for the continuous collision, by the skeletons of their shapes.
void CollideContinuously(ShapeSim* a, ShapeSim* b, Scene& scene);           // 82996650
