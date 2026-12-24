// two shapes whose boxes overlap, with the contacts of their parts. numbers are console offsets.
#pragma once

#include "Materials.h"
#include "NxShapes.h"
#include "ShapeSim.h"

class ContactContext;
class ContactPair;
class NxDebugRenderable;
class NxUserContactModify;

enum ContactPairFlag : u32
{
    PAIR_TOUCHED_BEFORE = 0x1,
    PAIR_TOUCHES = 0x2,
    PAIR_PARTS_TOUCH = 0x4,
    PAIR_ADJUSTS_POINTS = 0x8,          // materials of triangles, special friction or the game change the points
    PAIR_SUMS_FORCES = 0x10,
    PAIR_NEEDS_STREAM = 0x20,
    PAIR_POINT_FORCES = 0x40,
    PAIR_NOTIFY_MASK = 0x70,
    PAIR_NO_RESPONSE = 0x80,
    PAIR_STREAM_DONE = 0x100,
    PAIR_MODIFIED_BY_GAME = 0x200,
    PAIR_CONTACT_FLAGS = 0x2f8,         // the low level contacts are made again when one of these changes
    PAIR_CHANGED = 0x400,
    PAIR_HAS_LOW_LEVEL_CONTACTS = 0x800,
    PAIR_IDLE = 0x1000,                 // a trigger, or filtered out
    PAIR_HAD_CONTACTS = 0x2000,
    PAIR_FIRST_IS_KINEMATIC = 0x4000,
    PAIR_SECOND_IS_KINEMATIC = 0x8000,
};

enum ContactPartFlag : u32
{
    PART_FIRST_HAS_MATERIALS = 0x1,     // each triangle of the shape can have its own material
    PART_SECOND_HAS_MATERIALS = 0x2,
    PART_ANISOTROPIC = 0x4,
    PART_NO_FRICTION = 0x8,
    PART_NO_STRONG_FRICTION = 0x10,
    PART_NO_RESPONSE = 0x20,
    PART_TOUCHES = 0x40,
    PART_FILTERED = 0x80,
    PART_WAITS_FOR_PAGE = 0x100,
    PART_ASLEEP = 0x200,
};

// what the overlap tests of a trigger remember, over the last five words of the part on the console.
struct OverlapCache
{
    u32 Data[4] = {};
    u32 State = 0;
};

// one shape against one shape. a compound has several of them in a pair.
struct ContactPart
{
    ContactPair* Pair;                                  // 00
    ShapeSim* Shapes[2];                                // 04
    NxReal StaticFriction;                              // 0c
    NxReal DynamicFriction;                             // 10
    NxReal Restitution;                                 // 14
    PxdHandle Contact;                                  // 18
    u32 Flags;                                          // 1c
    OverlapCache Overlap;
};

// the words of the contact stream that the game reads.
struct ContactStream
{
    void Reset();
    void AddPoint(ShapeSim* a, ShapeSim* b, const NxVec3& normal, const NxVec3& point, NxReal separation, NxReal force, u32 feature0, u32 feature1);

    u32 PointCount = 0;                                 // 00
    u32 CountIndex = 0;                                 // 04: word that counts the shape pairs
    u32 PatchCountIndex = 0;                            // 08: of the last shape pair, with its format
    u32 PointCountIndex = 0;                            // 0c: of the last patch
    ShapeSim* LastShapes[2] = {};                       // 10
    u32 LastNormal[3] = {};                             // 18: the bits, all set at the start of a shape pair
    u32 Format = 0;                                     // 24
    CoreArray<u32> Words;                               // 28
};

constexpr u32 STREAM_HAS_FEATURES = 0x4;
constexpr u32 STREAM_HAS_FORCES = 0x80;

// a contact as the software functions find it.
struct FoundContact
{
    ShapeSim* Shapes[2];                                // 00
    NxVec3 Point;                                       // 08
    NxVec3 Normal;                                      // 14: from the second shape to the first
    NxReal Separation;                                  // 20
    u32 Features[2];                                    // 24
    u16 Materials[2];                                   // 2c
};

// a contact that stays over the steps, with its point in the low level.
struct ContactPoint
{
    ShapeSim* Shapes[2];                                // 00
    NxVec3 Position;                                    // 08
    NxVec3 LocalPositions[2];                           // 14, 20: in the frames of the bodies
    NxVec3 LocalNormals[2];                             // 2c, 38
    NxVec3 Error;                                       // 44: the separation of the skins, then the slip since the contact was made
    NxQuat Orientation;                                 // 50: x is along the normal
    CombinedFriction Friction;                          // 60: only the four frictions
    NxReal Restitution;                                 // 70
    u32 Features[2];                                    // 74
    PxdHandle Point;                                    // 7c
    bool Used;                                          // 80
    bool Anisotropic;                                   // 81
    bool NoStrongFriction;                              // 82
};

// what the api tells the game about a pair.
struct NxContactPair
{
    NxActor* actors[2];                                 // 00
    const u32* stream;                                  // 08
    NxVec3 sumNormalForce;                              // 0c
    NxVec3 sumFrictionForce;                            // 18
};

// 829bfef0: what the game can change on a contact point.
struct NxContactCallbackData
{
    NxReal minImpulse;                                  // 00
    NxReal maxImpulse;                                  // 04
    NxVec3 error;                                       // 08
    NxVec3 target;                                      // 14
    NxVec3 localpos0;                                   // 20
    NxVec3 localpos1;                                   // 2c
    NxQuat localorientation0;                           // 38
    NxQuat localorientation1;                           // 48
    NxReal staticFriction0;                             // 58
    NxReal staticFriction1;                             // 5c
    NxReal dynamicFriction0;                            // 60
    NxReal dynamicFriction1;                            // 64
    NxReal restitution;                                 // 68
};

enum NxContactConstraintChange : u32
{
    NX_CCC_NONE = 0,
    NX_CCC_MINIMPULSE = 0x1,
    NX_CCC_MAXIMPULSE = 0x2,
    NX_CCC_ERROR = 0x4,
    NX_CCC_TARGET = 0x8,
    NX_CCC_LOCALPOSITION0 = 0x10,
    NX_CCC_LOCALPOSITION1 = 0x20,
    NX_CCC_LOCALORIENTATION0 = 0x40,
    NX_CCC_LOCALORIENTATION1 = 0x80,
    NX_CCC_STATICFRICTION0 = 0x100,
    NX_CCC_STATICFRICTION1 = 0x200,
    NX_CCC_DYNAMICFRICTION0 = 0x400,
    NX_CCC_DYNAMICFRICTION1 = 0x800,
    NX_CCC_RESTITUTION = 0x1000,
};

class NxUserContactModify
{
public:
    // false drops the contact.
    virtual bool onContactConstraint(u32& changeFlags, const NxShape* shape0, const NxShape* shape1, u32 featureIndex0, u32 featureIndex1,
                                     NxContactCallbackData& data) = 0;                  // 00

protected:
    ~NxUserContactModify() = default;
};

struct ContactPairBlock;

class ContactPair final : public ShapePair
{
public:
    ContactPair(ShapeSim* a, ShapeSim* b, ContactPairBlock* block);
    ~ContactPair() override;

    bool IsActive() const override;                     // 829bf058
    // a kinematic body only connects while it is awake itself.
    bool ConnectsIslands() const override;              // 829bf088
    void OnActorActivityChanged(PxActor* actor) override;   // 829c3430

    // filters the pair and brings the materials of the parts up to date.
    void Refilter();
    // false when a sleeping side keeps the low level contacts asleep.
    bool IsAwake() const;
    void CreateLowLevelContact(ContactPart& part);
    // a contact of the low level begins or ends. the end tells when the whole pair lets go and the scene has to know.
    void BeginPartTouch(ContactPart& part);
    bool EndPartTouch(ContactPart& part);
    // the last part that touched does not any more.
    void OnTouchLost();
    // the contacts of these shapes go without the low level while a page they touch is not mapped.
    void SetWaitingForPages(const ShapeSim* shape, bool waits);
    bool IsWaitingForPages(const ShapeSim* shape) const;   // 829bfa78

    // the contact functions report here.
    void AddContact(ShapeSim* a, ShapeSim* b, const NxVec3& point, const NxVec3& normal, u16 material0, u16 material1, NxReal separation,
                    u32 feature0, u32 feature1);
    // 829c57e8: for shapes that have no triangles.
    void AddContact(ShapeSim* a, ShapeSim* b, const NxVec3& point, const NxVec3& normal, u16 material0, u16 material1, NxReal separation)
    {
        AddContact(a, b, point, normal, material0, material1, separation, u32(-1), u32(-1));
    }
    // the points that the last step did not use are released.
    void BeginContacts();
    // the contacts found in this step go on with the points of the last one, or all points are made again.
    void MatchPoints();
    void UpdatePoints();
    // the points of the low level contacts get the friction of their materials and the changes of the game.
    void AdjustLowLevelPoints();

    // the last block of the contact stream, with the forces of the solver.
    void FinishStream();
    void Visualize(NxDebugRenderable& renderable);

    // the contact stream has to be read and is not finished yet.
    bool NeedsStream() const { return (Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH)) && !(Flags & PAIR_STREAM_DONE) && (Flags & PAIR_NOTIFY_MASK); }

    ContactPairBlock* Block;                            // 1c
    Scene* OwnerScene;                                  // 2c
    CoreArray<ContactPoint> Points;                     // 30
    CoreArray<FoundContact> Found;                      // 44
    ContactPart* Parts = nullptr;                       // 58: the trigger parts are at the end
    u32 PartCount = 0;                                  // 5c
    u32 TriggerPartCount = 0;                           // 60
    u32 PartCapacity = 1;                               // 64
    NxVec3 SumNormalForce;                              // 68
    NxVec3 SumFrictionForce;                            // 74
    ContactStream Stream;                               // 80
    int PendingParts = 0;                               // b8: parts that the software makes contacts for
    int TouchingParts = 0;                              // bc
    u32 TouchStamp = 0;                                 // c0
    u32 SeparationStamp = 0;                            // c4
    OverlapCache Overlap;                               // c8

private:
    void ReleaseLowLevelContact(ContactPart& part);
    void UpdatePairFlags();
    void UpdateParts();
    void RemakePoints();
    void ReleasePoints();
    void RealignPoint(PxdHandle point, const ShapeSim* const shapes[2], const NxMaterial* const materials[2]);
    void AdjustTriangleMaterials(const ContactPart& part, const PxdHandle* points, u32 count);
};

// 829bfef0: shows a point of the low level to the game and takes over what it changed.
void ModifyContactPoint(PxdHandle point, NxUserContactModify& callback, const NxShape* shape0, const NxShape* shape1);

// 829c44e0: pairs, parts and streams come out of pools.
class ContactPairPool;
ContactPairPool* CreateContactPairPool();
void DestroyContactPairPool(ContactPairPool* pool);     // 829c4658
