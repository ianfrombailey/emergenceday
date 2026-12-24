#include "ContactCore.h"
#include "OpcodeRay.h"

#include "Body.h"
#include "CollisionDispatch.h"
#include "PxdContact.h"
#include "Scene.h"

#include <cstring>

namespace
{
constexpr NxReal TOUCH_WAKE_COUNTER = 20.0f * 0.02f;
constexpr int VISUALIZATION_SCALE = 9;
constexpr u32 POINTS_PER_BLOCK = 0x400;
constexpr u32 CONTACT_PAIR_WORDS = sizeof(NxContactPair) / sizeof(u32);

bool Overlap(const NxBounds3& a, const NxBounds3& b)
{
    return !(b.min.x > a.max.x || a.min.x > b.max.x || b.min.y > a.max.y || a.min.y > b.max.y || b.min.z > a.max.z) &&
           a.min.z <= b.max.z;
}

bool HasContinuousShapes(const ShapeSim& shape) { return !shape.OwnerBody || (shape.OwnerBody->State & BODY_HAS_CCD_SHAPES); }

bool WasPutToSleep(const Body& body)
{
    const Scene& scene = *body.OwnerSimulation;
    return body.SleepStamp != -1 && scene.StepCount >= ((scene.StepStamp - body.SleepStamp - 1) & 0x7fffffff);
}

// the console asks the api shape for its shared part.
NpShape* FindNpShape(const ContactPair& pair, const NxShape* api)
{
    for (const ShapeSim* shape : pair.Shapes)
    {
        if (shape->ApiShape == api)
            return shape->ApiBase;
        for (u32 i = 0; i < shape->GetChildCount(); ++i)
            if (shape->GetChild(i)->ApiShape == api)
                return shape->GetChild(i)->ApiBase;
    }
    return nullptr;
}

template<class T>
T Read(const u32*& words)
{
    T value;
    memcpy(&value, words, sizeof(T));
    words += sizeof(T) / sizeof(u32);
    return value;
}
}

// 829b3968
ContactCore::ContactCore(Scene* scene) : OwnerScene(scene), Pool(CreateContactPairPool()) {}

// 829b2c00
ContactCore::~ContactCore()
{
    for (ContactContext* context : Contexts)
        delete context;
    if (Pool)
        DestroyContactPairPool(Pool);
}

ContactContext::ContactContext(Scene* scene) : OwnerScene(scene), RayCollider(std::make_unique<Opcode::HybridRayCollider>()) {}
ContactContext::~ContactContext() = default;

// 82a2e100: the console's buffers never grow during a query, here a query makes them larger itself.
void ContactContext::Reserve(u32 count)
{
    if (Reserved >= count)
        return;
    Reserved = (count + 0x100) & ~0xffu;
    Visited.Reserve(Reserved);
    Touched.SetSize(Reserved);
    Found.Reserve(Reserved);
    Culled.Reserve(Reserved);
    Pruning.Touched.SetSize(Reserved);
}

// 829b22a0
ContactContext* ContactCore::AcquireContext()
{
    const std::lock_guard<std::mutex> lock(ContextLock);
    const std::thread::id thread = std::this_thread::get_id();
    ContactContext* found = nullptr;
    for (ContactContext* context : Contexts)
    {
        if (context->UseCount && context->Thread == thread)
        {
            ++context->UseCount;
            return context;
        }
        if (!context->UseCount)
            found = context;
    }
    if (!found)
    {
        found = new ContactContext(OwnerScene);
        Contexts.PushBack(found);
    }
    found->Reserve(MaxPairs);
    found->Thread = thread;
    found->UseCount = 1;
    return found;
}

// 829b2380
void ContactCore::ReleaseContext(ContactContext* context)
{
    const std::lock_guard<std::mutex> lock(ContextLock);
    --context->UseCount;
}

// 829b2780
ContactPair* ContactCore::CreatePair(ShapeSim* a, ShapeSim* b)
{
    if (a->BroadPhaseGroup > b->BroadPhaseGroup)
        std::swap(a, b);
    ContactPair* pair = CreateContactPair(*Pool, a, b);
    ++PairCount;
    Scene& scene = *a->OwnerScene;
    // the console counts with atomic operations.
    ++scene.PairCount;
    if (scene.MaxPairCount < scene.PairCount)
        scene.MaxPairCount = scene.PairCount;
    GCollisionDispatch.AddParts(a, b, *pair);
    pair->Refilter();
    return pair;
}

// 829b3a90
void ContactCore::DeletePair(ContactPair* pair)
{
    if (pair->Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH))
    {
        Body* body0 = pair->Shapes[0]->OwnerBody;
        Body* body1 = pair->Shapes[1]->OwnerBody;
        if (body0 && body1)
        {
            OwnerScene->SeparatedBodies.PushBack(body0);
            OwnerScene->SeparatedBodies.PushBack(body1);
        }
        else
            for (Body* body : {body0, body1})
                if (body && !WasPutToSleep(*body))
                    body->KeepAwake(TOUCH_WAKE_COUNTER);
    }
    --pair->Shapes[0]->OwnerScene->PairCount;
    DeleteContactPair(*Pool, pair);
    --PairCount;
}

// 829b2778
void ContactCore::SortPool() { SortContactPairPool(*Pool); }

void ContactCore::UpdateLowLevelContact(ContactPair& pair, ContactPart& part)
{
    ShapeSim* a = part.Shapes[0];
    ShapeSim* b = part.Shapes[1];
    const NxBounds3& boundsB = b->GetBounds();
    const bool overlap = Overlap(a->GetBounds(), boundsB);
    if (part.Contact)
    {
        if (!overlap || !pair.OwnerScene->PassesFilter(*a, *b))
        {
            PxdContactRelease(part.Contact);
            part.Contact = 0;
        }
        else if (pair.IsAwake())
        {
            PxdContactWakeUp(part.Contact);
            part.Flags &= ~PART_ASLEEP;
        }
        return;
    }
    if (!overlap || !pair.OwnerScene->PassesFilter(*a, *b))
        return;
    pair.CreateLowLevelContact(part);
}

// 829b2d50
void ContactCore::UpdateContacts(ContactPair& pair, ContactContext& context)
{
    if (pair.Flags & PAIR_HAS_LOW_LEVEL_CONTACTS)
        for (u32 i = 0; i < pair.PartCount; ++i)
        {
            ContactPart& part = pair.Parts[i];
            UpdateLowLevelContact(pair, part);
            if (part.Contact || !(part.Flags & PART_TOUCHES))
                continue;
            part.Flags &= ~PART_TOUCHES;
            if (--pair.TouchingParts == 0)
                pair.OnTouchLost();
        }

    if (pair.Flags & PAIR_TOUCHES)
        pair.Flags |= PAIR_TOUCHED_BEFORE;
    else
        pair.Flags &= ~PAIR_TOUCHED_BEFORE;
    pair.Flags &= ~(PAIR_TOUCHES | PAIR_STREAM_DONE);
    pair.Stream.Reset();
    if (!pair.PendingParts)
        return;
    pair.Found.Truncate(0);
    pair.BeginContacts();
    if (pair.PendingParts && OwnerScene->CanCollide(*pair.Shapes[0], *pair.Shapes[1]))
        GCollisionDispatch.GenerateContacts(pair.Shapes[0], pair.Shapes[1], pair, context);
}

// 829b3cf8
void ContactCore::GenerateContacts()
{
    ContactContext* context = AcquireContext();
    InteractionScene& framework = OwnerScene->Framework;
    // the count is read once, contacts can wake other pairs.
    const int count = framework.ActiveInteractionCounts[INTERACTION_CONTACT];
    for (int i = 0; i < count; ++i)
        UpdateContacts(*static_cast<ContactPair*>(framework.Interactions[INTERACTION_CONTACT][i]), *context);
    Triggers.Add(context->Triggers.begin(), context->Triggers.Size());
    context->Triggers.Truncate(0);
    ContactsRequested = false;
    ReleaseContext(context);
}

// 829b2888
void ContactCore::CollideContinuously()
{
    InteractionScene& framework = OwnerScene->Framework;
    for (int type : {INTERACTION_CONTACT, INTERACTION_TRIGGER})
    {
        const int count = framework.ActiveInteractionCounts[type];
        for (int i = 0; i < count; ++i)
        {
            const auto& pair = *static_cast<ShapePair*>(framework.Interactions[type][i]);
            ShapeSim* a = pair.Shapes[0];
            ShapeSim* b = pair.Shapes[1];
            if (HasContinuousShapes(*a) && HasContinuousShapes(*b) && OwnerScene->CanCollide(*a, *b))
                ::CollideContinuously(a, b, *OwnerScene);
        }
    }
    ContinuousRequested = false;
}

// 829b29f0
void ContactCore::Visualize(NxDebugRenderable& renderable)
{
    if (GNxSdkParameters[VISUALIZATION_SCALE] == 0.0f)
        return;
    for (Interaction* pair : OwnerScene->Framework.Interactions[INTERACTION_CONTACT])
        static_cast<ContactPair*>(pair)->Visualize(renderable);
}

// 829b2b50
void ContactCore::UpdateTriggers(CoreArray<TriggerEvent>& events)
{
    ContactContext* context = AcquireContext();
    Triggers.Update(events);
    ReleaseContext(context);
}

// 829b3dd8
void ContactCore::QueueTriggerReports(const CoreArray<TriggerEvent>& events)
{
    for (u32 i = 0; i < events.Size(); ++i)
        if (events[i].Status != NX_TRIGGER_ON_STAY)
            TriggerReports.PushBack({events[i].Trigger->ApiBase, events[i].Other->ApiBase, events[i].Status});
}

// 829b2400
u32 GetContactEvents(const ContactPair& pair, bool& hasStream)
{
    hasStream = true;
    const Body* body0 = pair.Shapes[0]->OwnerBody;
    const Body* body1 = pair.Shapes[1]->OwnerBody;
    if (!(body0 && body0->Active) && !(body1 && body1->Active))
        return 0;
    const u32 stamp = pair.OwnerScene->StepStamp;
    const bool touchesNow = (pair.Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH)) != 0;
    bool touchedBefore = (pair.Flags & PAIR_TOUCHED_BEFORE) != 0;
    if (pair.Flags & PAIR_PARTS_TOUCH)
        touchedBefore |= pair.TouchStamp != stamp || pair.SeparationStamp == stamp;
    else
        touchedBefore |= pair.SeparationStamp == stamp;
    if (touchedBefore)
        return touchesNow ? NX_NOTIFY_ON_TOUCH : NX_NOTIFY_ON_END_TOUCH;
    if (touchesNow)
        return NX_NOTIFY_ON_START_TOUCH;
    hasStream = false;
    return 0;
}

// 829b24f0: the event, the pair and the size of its stream in bytes with the stream behind it.
void ReportContact(NxUserContactReport* report, CoreArray<u32>& buffer, ContactPair& pair, u32 events, bool withStream)
{
    NxContactPair apiPair{{pair.Shapes[0]->ApiActor, pair.Shapes[1]->ApiActor}, nullptr, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    if (withStream)
    {
        if (pair.NeedsStream())
            pair.FinishStream();
        apiPair.sumNormalForce = pair.SumNormalForce;
        apiPair.sumFrictionForce = pair.SumFrictionForce;
        apiPair.stream = pair.Stream.Words.begin();
    }
    if (report)
    {
        report->onContactNotify(apiPair, events);
        return;
    }
    u32 words[CONTACT_PAIR_WORDS];
    memcpy(words, &apiPair, sizeof(apiPair));
    buffer.PushBack(events);
    buffer.Append(words, CONTACT_PAIR_WORDS);
    const u32 streamWords = apiPair.stream ? pair.Stream.Words.Size() : 0;
    buffer.PushBack(streamWords * sizeof(u32));
    buffer.Append(apiPair.stream, streamWords);
}

const u32* ReadContactEvent(const u32* words, NxContactPair& pair, u32& events)
{
    events = Read<u32>(words);
    pair = Read<NxContactPair>(words);
    const u32 streamWords = Read<u32>(words) / sizeof(u32);
    pair.stream = streamWords ? words : nullptr;
    return words + streamWords;
}

// 829b2a50
void ContactCore::ReportContacts(NxUserContactReport* report, CoreArray<u32>& buffer)
{
    InteractionScene& framework = OwnerScene->Framework;
    const int count = framework.ActiveInteractionCounts[INTERACTION_CONTACT];
    for (int i = 0; i < count; ++i)
    {
        auto& pair = *static_cast<ContactPair*>(framework.Interactions[INTERACTION_CONTACT][i]);
        const ShapeSim& a = *pair.Shapes[0];
        const ShapeSim& b = *pair.Shapes[1];
        u32 wanted = OwnerScene->GetActorGroupPairFlags(a.ActorGroup, b.ActorGroup);
        if (const PairFlagsEntry* entry = OwnerScene->ShapePairFlags.Find(u16(a.BroadPhaseGroup), u16(b.BroadPhaseGroup)))
            wanted |= entry->Flags;
        if (!(wanted & NX_NOTIFY_ALL))
            continue;
        bool hasStream;
        const u32 events = GetContactEvents(pair, hasStream) & wanted;
        if (events)
            ReportContact(report, buffer, pair, events, hasStream);
    }
}

// 829b34e0
void ContactCore::ReportPoints(ContactPointCallback& callback)
{
    InteractionScene& framework = OwnerScene->Framework;
    const int count = framework.ActiveInteractionCounts[INTERACTION_CONTACT];
    CoreArray<ContactPointReport> points;
    points.Reserve(POINTS_PER_BLOCK);
    for (int i = 0; i < count; ++i)
    {
        auto& pair = *static_cast<ContactPair*>(framework.Interactions[INTERACTION_CONTACT][i]);
        if (pair.NeedsStream())
            pair.FinishStream();
        const u32* words = pair.Stream.Words.begin();
        for (u32 shapes = words ? Read<u32>(words) : 0; shapes; --shapes)
        {
            NpShape* a = FindNpShape(pair, Read<NxShape*>(words));
            NpShape* b = FindNpShape(pair, Read<NxShape*>(words));
            const u32 header = Read<u32>(words);
            const u32 format = header >> 16;
            for (u32 patches = header & 0xffff; patches; --patches)
            {
                const NxVec3 normal = Read<NxVec3>(words);
                for (u32 left = Read<u32>(words); left; --left)
                {
                    const NxVec3 point = Read<NxVec3>(words);
                    // the sign tells whether the features of the point take two words.
                    const u32 separation = Read<u32>(words);
                    if (format & STREAM_HAS_FORCES)
                        ++words;
                    if (format & STREAM_HAS_FEATURES)
                        words += separation & 0x80000000 ? 2 : 1;
                    NxReal negative;
                    const u32 bits = separation | 0x80000000;
                    memcpy(&negative, &bits, sizeof(negative));
                    points.PushBack({{a, b}, point, normal, negative});
                    if (points.Size() == POINTS_PER_BLOCK)
                    {
                        callback.OnContactPoints(points.begin(), POINTS_PER_BLOCK);
                        points.Truncate(0);
                    }
                }
            }
        }
    }
    if (points.Size())
        callback.OnContactPoints(points.begin(), points.Size());
    if (TriggerReports.Size())
    {
        callback.OnTriggers(TriggerReports.begin(), TriggerReports.Size());
        TriggerReports.Truncate(0);
    }
}
