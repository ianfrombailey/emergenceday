// makes and deletes the contact pairs, generates their contacts and reports them. numbers are console offsets.
#pragma once

#include "IceCore.h"
#include "OpcodeCollider.h"
#include "ContactPair.h"
#include "PruningEngine.h"
#include "PortLock.h"
#include "PxcContactCache.h"
#include "TriggerPairs.h"

#include <algorithm>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace Opcode { class HybridRayCollider; }

// the vertices of a mesh that a contact function has seen.
class VisitedSet
{
public:
    // 829386e8
    void Begin(u32 count)
    {
        if (count > Stamps.size())
            Stamps.resize(count, Stamp);
        if (++Stamp == 0)
        {
            std::fill(Stamps.begin(), Stamps.end(), 0);
            Stamp = 1;
        }
    }
    void Reserve(u32 count) { Stamps.reserve(count); }
    bool Contains(u32 index) const { return Stamps[index] == Stamp; }
    // false when it was there already.
    bool Add(u32 index)
    {
        if (Stamps[index] == Stamp)
            return false;
        Stamps[index] = Stamp;
        return true;
    }

private:
    std::vector<u32> Stamps;                            // 20
    u32 Stamp = 0;                                      // 24
};

// what one thread needs while it makes contacts. the caches of the contact functions belong here too.
class ContactContext : public CoreObject
{
public:
    explicit ContactContext(Scene* scene);
    virtual ~ContactContext();
    void Reserve(u32 count);

    Scene* OwnerScene;                                  // 14
    int UseCount = 0;                                   // 18
    VisitedSet Visited;                                 // 1c
    IceContainer Touched;                               // 28: triangles of the last question about a height field
    Opcode::AABBTreeCollider Trees;                     // 214
    PxcContactCache Solids;                             // 704: edge directions of two solids
    CoreArray<TriggerPair> Triggers;                    // 40
    PrunedObjects Found;                                // 6e4: of the last overlap query
    PrunedObjects Culled;                               // 6f4
    PruningTemps Pruning;                               // 758
    std::unique_ptr<Opcode::HybridRayCollider> RayCollider;     // 644: inside the context on the console
    u32 Reserved = 0;                                   // 1c: the size of the buffers
    std::thread::id Thread;                             // the console has a thread local slot in the core, at 10
};

// one point of a contact, handed out in blocks.
struct ContactPointReport
{
    NpShape* Shapes[2];                                 // 00
    NxVec3 Point;                                       // 08
    NxVec3 Normal;                                      // 14
    NxReal Separation;                                  // 20: always negative
};

struct TriggerReport
{
    NpShape* Trigger;                                   // 00
    NpShape* Other;                                     // 04
    u32 Status;                                         // 08
};

class ContactPointCallback
{
public:
    virtual void OnContactPoints(const ContactPointReport* points, u32 count) = 0;      // 00
    virtual void OnTriggers(const TriggerReport* triggers, u32 count) = 0;              // 04

protected:
    ~ContactPointCallback() = default;
};

class ContactCore
{
public:
    explicit ContactCore(Scene* scene);
    ~ContactCore();

    ContactPair* CreatePair(ShapeSim* a, ShapeSim* b);
    void DeletePair(ContactPair* pair);
    // gives the pool a chance to sort its free places.
    void SortPool();
    void RemoveTriggerShape(const ShapeSim* shape) { Triggers.RemoveShape(shape); }     // 829b2770
    void RequestContacts() { ContactsRequested = true; }                                // 829b23e0
    void RequestContinuousPass() { ContinuousRequested = true; }                        // 829b23f0

    void GenerateContacts();
    void CollideContinuously();
    void UpdateTriggers(CoreArray<TriggerEvent>& events);
    void QueueTriggerReports(const CoreArray<TriggerEvent>& events);
    // the events go to the report at once, or to a buffer when there is none.
    void ReportContacts(NxUserContactReport* report, CoreArray<u32>& buffer);
    void ReportPoints(ContactPointCallback& callback);
    void Visualize(NxDebugRenderable& renderable);

    ContactContext* AcquireContext();
    void ReleaseContext(ContactContext* context);

    Scene* OwnerScene;                                  // 08
    u32 MaxPairs = 0;                                   // 0c: the size of the hash tables of a context
    TriggerPairs Triggers;                              // 14
    CoreArray<TriggerReport> TriggerReports;            // 44
    bool ContactsRequested = false;                     // 58
    bool ContinuousRequested = false;                   // 5c
    int PairCount = 0;                                  // 60
    ContactPairPool* Pool;                              // 64

private:
    void UpdateLowLevelContact(ContactPair& pair, ContactPart& part);
    void UpdateContacts(ContactPair& pair, ContactContext& context);

    CoreArray<ContactContext*> Contexts;                // 00: only the free ones
    port::Lock ContextLock;
};

// 829b2400: the events of a pair in this step, a NxContactPairFlag. hasStream is false for a pair that did not touch.
u32 GetContactEvents(const ContactPair& pair, bool& hasStream);
void ReportContact(NxUserContactReport* report, CoreArray<u32>& buffer, ContactPair& pair, u32 events, bool withStream);
// one queued event. returns the place of the next one.
const u32* ReadContactEvent(const u32* words, NxContactPair& pair, u32& events);

ContactPair* CreateContactPair(ContactPairPool& pool, ShapeSim* a, ShapeSim* b);        // 829c62b0
void DeleteContactPair(ContactPairPool& pool, ContactPair* pair);                       // 829bf2a8
void SortContactPairPool(ContactPairPool& pool);                                        // 829bf168
