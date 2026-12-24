#include "PxsBroadPhase.h"
#include "PxcMath.h"
#include "PxsContext.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

static u32 PairKey(u32 a, u32 b)
{
    return a > b ? b << 16 | a : a << 16 | b;
}

static float Axis(const PxcVec3& v, u32 axis)
{
    return axis == 0 ? v.x : axis == 1 ? v.y : v.z;
}

static bool IsFinite(const PxcVec3& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// 82a70b48
void PxsVolume::SetCenter(const PxcVec3& center)
{
    Center = center;
    BroadPhase->MarkMoved(*this);
    if (!IsFinite(Center))
        MoveAway();
}

// 82a70c48
void PxsVolume::SetExtents(const PxcVec3& extents)
{
    Extents = extents;
    BroadPhase->MarkMoved(*this);
    if (!IsFinite(Extents))
        MoveAway();
}

void PxsVolume::MoveAway()
{
    Center = {FLT_MAX, FLT_MAX, FLT_MAX};
    Extents = {};
}

// 82a70d40
void PxsVolume::SetGroup(u32)
{
    PxcErrorHook(4, "Unimplemented Function: %s\n", "PxsVolume::setGroupV", nullptr);
}

// 82a70d58
void PxsVolume::SetUserData(u32 data)
{
    UserData = data;
    BroadPhase->MarkMoved(*this);
}

// 82a70b20
PxdHandle PxsVolume::GetHandle() const
{
    return PxdMakeHandle(BroadPhase->GetContext()->GetIndex(), PXD_HANDLE_VOLUME, Index);
}

// 82a71570
void PxsVolume::Release()
{
    BroadPhase->ReleaseVolume(this);
}

// 82a72410
PxsPairMap::PxsPairMap(u32 bucketCount) : BucketCount(bucketCount), Buckets(static_cast<Pair**>(PXC_ALLOC(bucketCount * sizeof(Pair*))))
{
    std::fill_n(Buckets, BucketCount, nullptr);
}

PxsPairMap::Pair** PxsPairMap::Find(u32 key)
{
    Pair** link = &Buckets[((key & 0xffff) + (key >> 16)) & (BucketCount - 1)];
    while (*link && (*link)->Key < key)
        link = &(*link)->Next;
    return link;
}

void PxsPairMap::Unlink(Pair** link)
{
    Pair* pair = *link;
    *link = pair->Next;
    Pairs.Destroy(pair);
    --Count;
}

// 82a724c8
bool PxsPairMap::Insert(u32 key)
{
    Pair** link = Find(key);
    if (*link && (*link)->Key == key)
    {
        (*link)->Stamp = Stamp;
        return false;
    }
    *link = Pairs.Construct(Pair{key, Stamp, *link});
    ++Count;
    return true;
}

// 82a71b78
bool PxsPairMap::Remove(u32 key)
{
    Pair** link = Find(key);
    if (!*link || (*link)->Key != key)
        return false;
    Unlink(link);
    return true;
}

// 82a71ca0
void PxsPairMap::RemoveVolumes(PxcArray<u32>& volumes)
{
    if (!Count || !volumes.GetSize())
        return;
    const u32* begin = volumes.Begin();
    const u32* end = begin + volumes.GetSize();
    for (u32 i = 0; i < BucketCount; ++i)
    {
        for (Pair** link = &Buckets[i]; *link;)
        {
            const u32 key = (*link)->Key;
            if (std::binary_search(begin, end, key >> 16) || std::binary_search(begin, end, key & 0xffff))
                Unlink(link);
            else
                link = &(*link)->Next;
        }
    }
}

// 82a71e60
void PxsPairMap::TakeStale(PxcArray<u32>& pairs)
{
    if (!Count)
        return;
    for (u32 i = 0; i < BucketCount; ++i)
    {
        for (Pair** link = &Buckets[i]; *link;)
        {
            if ((*link)->Stamp == Stamp)
            {
                link = &(*link)->Next;
                continue;
            }
            pairs.PushBack((*link)->Key);
            Unlink(link);
        }
    }
}

// 82a72680
PxsBroadPhaseContext::PxsBroadPhaseContext(PxsContext* context) : Context(context), Volumes(this, 0x80, 0x200), Overlaps(0x800)
{
    Found.Reserve(0x40);
    Lost.Reserve(0x40);
    Boxes.Reserve(0x40);
    Indices.Reserve(0x40);
    Values.Reserve(0x40);
}

// 82a70a68
void PxsBroadPhaseContext::MarkMoved(const PxsVolume& volume)
{
    if (!Moved.Test(volume.Index))
        ++MovedCount;
    Moved.Set(volume.Index);
}

// 82a72970
PxsVolume* PxsBroadPhaseContext::CreateVolume(const PxsVolumeDesc& desc)
{
    PxsVolume* volume = Volumes.Get();
    if (!volume)
        return nullptr;
    if (desc.Type == PXD_VOLUME_BOX)
    {
        volume->Center = desc.Center;
        volume->Extents = desc.Extents;
        volume->Atom = nullptr;
    }
    else if (desc.Type == PXD_VOLUME_ATOM)
    {
        volume->Atom = Context->FindAtom(desc.Atom);
        AtomVolumes.Set(volume->Index);
        // the next update takes the bounds from the atom.
        Context->MarkShapeChanged(*volume->Atom->GetShape());
    }
    else
    {
        PxcErrorHook(4, "Unimplemented Function: %s: %s\n", "PxsBroadPhaseContext::createVolume", "Unimplemented volume type");
    }
    volume->UserData = desc.UserData;
    volume->Group = desc.Group;
    for (u32 axis = 0; axis < 3; ++axis)
    {
        PxsEndPoint* min = EndPoints.Construct();
        PxsEndPoint* max = EndPoints.Construct();
        max->Volume = reinterpret_cast<uintptr_t>(volume);
        min->Volume = max->Volume | 1;
        min->Next = max;
        max->Prev = min;
        max->Next = Heads[axis];
        if (max->Next)
            max->Next->Prev = max;
        Heads[axis] = min;
        volume->Min[axis] = min;
        volume->Max[axis] = max;
    }
    MarkMoved(*volume);
    ++CreatedCount;
    return volume;
}

// 82a71498
PxsVolume* PxsBroadPhaseContext::FindVolume(PxdHandle handle)
{
    if ((handle & 0x3f00000) != static_cast<u32>(PXD_HANDLE_VOLUME) << 20)
        return nullptr;
    return Volumes.Find(handle & 0xfffff);
}

// 82a712b8
void PxsBroadPhaseContext::ReleaseVolume(PxsVolume* volume)
{
    const u32 index = volume->Index;
    if (!Volumes.Find(index))
    {
        PxcErrorHook(3, "Internal error: %s: \n", "Volume not found", nullptr);
        return;
    }
    if (Moved.Test(index))
    {
        Moved.Reset(index);
        --MovedCount;
    }
    if (!Released.Test(index))
    {
        Released.Set(index);
        ++ReleasedCount;
    }
    AtomVolumes.Extend(index);
    AtomVolumes.Reset(index);
}

void PxsBroadPhaseContext::ReportPairs(const PxcArray<u32>& keys, PxsVolumePair* pairs)
{
    for (u32 i = 0; i < keys.GetSize(); ++i)
    {
        const PxsVolume& a = Volumes.At(keys[i] >> 16);
        const PxsVolume& b = Volumes.At(keys[i] & 0xffff);
        if (ReportHandles)
        {
            pairs[i].VolumeA = a.GetHandle();
            pairs[i].VolumeB = b.GetHandle();
        }
        if (ReportUserData)
        {
            pairs[i].UserDataA = a.GetUserData();
            pairs[i].UserDataB = b.GetUserData();
        }
    }
}

// 82a70f68
bool PxsBroadPhaseContext::GetFound(PxsVolumePair* pairs)
{
    if (!ReportFound)
        return false;
    ReportPairs(Found, pairs);
    return true;
}

// 82a71110
bool PxsBroadPhaseContext::GetLost(PxsVolumePair* pairs)
{
    if (!ReportLost)
        return false;
    ReportPairs(Lost, pairs);
    return true;
}

void PxsBroadPhaseContext::Unlink(PxsEndPoint* point)
{
    if (point->Next)
        point->Next->Prev = point->Prev;
    if (point->Prev)
        point->Prev->Next = point->Next;
}

void PxsBroadPhaseContext::BeginOverlap(const PxsVolume& a, const PxsVolume& b)
{
    if (a.Index == b.Index || a.Group == b.Group)
        return;
    for (u32 axis = 0; axis < 3; ++axis)
    {
        if (b.Max[axis]->New < a.Min[axis]->New || b.Min[axis]->New > a.Max[axis]->New)
            return;
    }
    const u32 key = PairKey(a.Index, b.Index);
    if (Overlaps.Insert(key))
        Found.PushBack(key);
}

void PxsBroadPhaseContext::EndOverlap(const PxsVolume& a, const PxsVolume& b)
{
    if (a.Index == b.Index || a.Group == b.Group)
        return;
    const u32 key = PairKey(a.Index, b.Index);
    if (Overlaps.Remove(key))
        Lost.PushBack(key);
}

// 82a72bf0
void PxsBroadPhaseContext::MoveMax(PxsVolume& volume, u32 axis)
{
    PxsEndPoint* max = volume.Max[axis];
    PxsEndPoint* place = max;
    const float value = max->New;
    if (value == max->Value)
        return;
    if (value > max->Value)
    {
        const float min = volume.Min[axis]->New;
        max->Value = value;
        for (PxsEndPoint* point = max->Next; point && !(point->Value > value); point = point->Next)
        {
            place = point;
            if (point->IsMin() && !(min > point->Other))
                BeginOverlap(volume, point->GetVolume());
        }
        if (place == max)
            return;
        Unlink(max);
        max->Next = place->Next;
        if (max->Next)
            max->Next->Prev = max;
        place->Next = max;
        max->Prev = place;
        return;
    }
    max->Value = value;
    for (PxsEndPoint* point = max->Prev; point && value < point->Value; point = point->Prev)
    {
        place = point;
        if (point->IsMin() && value < point->New)
            EndOverlap(volume, point->GetVolume());
    }
    if (place == max)
        return;
    Unlink(max);
    max->Prev = place->Prev;
    place->Prev = max;
    max->Next = place;
    if (max->Prev)
        max->Prev->Next = max;
}

// 82a73000
void PxsBroadPhaseContext::MoveMin(PxsVolume& volume, u32 axis)
{
    PxsEndPoint* min = volume.Min[axis];
    PxsEndPoint* place = min;
    const float value = min->New;
    if (value > min->Value)
    {
        // the side that makes the volume larger moves first.
        MoveMax(volume, axis);
        min->Value = value;
        for (PxsEndPoint* point = min->Next; point && point->Value < value; point = point->Next)
        {
            place = point;
            if (Heads[axis] == min && point->IsMin())
                Heads[axis] = point;
            if (!point->IsMin() && point->New < value)
                EndOverlap(volume, point->GetVolume());
        }
        if (place == min)
            return;
        Unlink(min);
        min->Next = place->Next;
        if (min->Next)
            min->Next->Prev = min;
        place->Next = min;
        min->Prev = place;
        return;
    }
    if (value < min->Value)
    {
        const float max = volume.Max[axis]->New;
        min->Value = value;
        for (PxsEndPoint* point = min->Prev; point && !(value > point->Value); point = point->Prev)
        {
            place = point;
            if (!point->IsMin() && !(point->Other > max))
                BeginOverlap(volume, point->GetVolume());
        }
        if (Heads[axis] == place)
            Heads[axis] = min;
        if (place != min)
        {
            Unlink(min);
            min->Prev = place->Prev;
            place->Prev = min;
            min->Next = place;
            if (min->Prev)
                min->Prev->Next = min;
        }
    }
    MoveMax(volume, axis);
}

void PxsBroadPhaseContext::FreeReleased(bool rebuild)
{
    Indices.Clear();
    PxcBitMap::Iterator released(Released);
    for (s32 index; (index = released.Next()) != -1;)
    {
        PxsVolume& volume = Volumes.At(static_cast<u32>(index));
        for (u32 axis = 0; axis < 3; ++axis)
        {
            for (PxsEndPoint* point : {volume.Min[axis], volume.Max[axis]})
            {
                if (Heads[axis] == point)
                    Heads[axis] = point->Next;
                Unlink(point);
            }
            EndPoints.Destroy(volume.Min[axis]);
            EndPoints.Destroy(volume.Max[axis]);
        }
        if (!rebuild)
            Indices.PushBack(volume.Index);
        Volumes.Put(&volume);
    }
    // a rebuild finds these pairs by their old stamp.
    if (!rebuild)
        Overlaps.RemoveVolumes(Indices);
}

void PxsBroadPhaseContext::UpdateAtomBounds()
{
    PxcBitMap::Iterator volumes(AtomVolumes);
    for (s32 index; (index = volumes.Next()) != -1;)
    {
        PxsVolume& volume = Volumes.At(static_cast<u32>(index));
        const PxsAtom& atom = *volume.Atom;
        const bool moved = atom.GetBody() && Context->GetDynamicsStamp() == atom.GetBody()->GetMovedStamp();
        if (moved || Context->GetChangedAtoms().Test(atom.GetIndex()) || Context->GetChangedShapes().Test(atom.GetShape()->GetIndex()))
        {
            atom.ComputeBounds(volume.Center, volume.Extents);
            MarkMoved(volume);
        }
    }
    Context->ClearChanged();
}

// the order of the radix sort at 829211c8: it starts from the last ranks and turns equal negative values around.
void PxsBroadPhaseContext::SortKeys(u32 count)
{
    bool sorted = true;
    for (u32 i = 1; i < count && sorted; ++i)
        sorted = !(Values[Ranks[i]] < Values[Ranks[i - 1]]);
    if (sorted)
        return;
    const auto bits = [&](u32 rank) {
        u32 word;
        std::memcpy(&word, &Values[rank], sizeof(word));
        return word;
    };
    u32* end = Ranks + count;
    std::stable_sort(Ranks, end, [&](u32 a, u32 b) { return bits(a) < bits(b); });
    u32* negative = std::find_if(Ranks, end, [&](u32 rank) { return (bits(rank) & 0x80000000) != 0; });
    std::reverse(negative, end);
    std::rotate(Ranks, negative, end);
}

void PxsBroadPhaseContext::BuildAxis(u32 axis)
{
    u32* keys = Indices.Begin();
    u32 count = 0;
    PxcBitMap::Iterator used(Volumes.GetUsed());
    for (s32 index; (index = used.Next()) != -1; count += 2)
    {
        const PxsVolume& volume = Volumes.At(static_cast<u32>(index));
        keys[count] = static_cast<u32>(index) << 1;
        keys[count + 1] = keys[count] | 1;
        Values[count] = Axis(volume.Center, axis) - Axis(volume.Extents, axis);
        Values[count + 1] = Axis(volume.Extents, axis) + Axis(volume.Center, axis);
    }
    // the first axis has no earlier order to start from.
    if (axis == 2)
    {
        for (u32 i = 0; i < count; ++i)
            Ranks[i] = i;
    }
    SortKeys(count);
    PxsEndPoint first;
    PxsEndPoint* last = &first;
    for (u32 i = 0; i < count; ++i)
    {
        PxsEndPoint* point = EndPoints.Construct();
        point->Prev = last;
        last->Next = point;
        last = point;
        const u32 key = keys[Ranks[i]];
        PxsVolume& volume = Volumes.At(key >> 1);
        const float min = Axis(volume.Center, axis) - Axis(volume.Extents, axis);
        const float max = Axis(volume.Extents, axis) + Axis(volume.Center, axis);
        const bool isMin = !(key & 1);
        point->Volume = reinterpret_cast<uintptr_t>(&volume) | static_cast<uintptr_t>(isMin);
        point->Value = isMin ? min : max;
        point->New = point->Value;
        point->Other = isMin ? max : min;
        (isMin ? volume.Min : volume.Max)[axis] = point;
    }
    Heads[axis] = first.Next;
    if (Heads[axis])
        Heads[axis]->Prev = nullptr;
    if (axis == 0)
        BuildBoxes(count);
}

// the points of an axis lie in memory in their order, so their addresses stand for their places.
void PxsBroadPhaseContext::BuildBoxes(u32 count)
{
    const u32* keys = Indices.Begin();
    Boxes.Clear();
    for (u32 i = 0; i < count; ++i)
    {
        const u32 key = keys[Ranks[i]];
        if (key & 1)
            continue;
        const PxsVolume& volume = Volumes.At(key >> 1);
        Box box = {key >> 1, volume.Group, 0, volume.Min[2], volume.Max[2], volume.Min[1], volume.Max[1]};
        if (volume.Min[0] < volume.Max[0])
        {
            for (u32 next = i + 1; keys[Ranks[next]] != (key | 1); ++next)
                box.Count += !(keys[Ranks[next]] & 1);
        }
        Boxes.PushBack(box);
    }
}

void PxsBroadPhaseContext::CollideBoxes()
{
    for (u32 i = 0; i < Boxes.GetSize(); ++i)
    {
        const Box& a = Boxes[i];
        for (u32 j = i + 1; j <= i + a.Count; ++j)
        {
            const Box& b = Boxes[j];
            if (a.Group == b.Group || b.MaxZ < a.MinZ || b.MinZ > a.MaxZ || b.MaxY < a.MinY || b.MinY > a.MaxY)
                continue;
            const u32 key = PairKey(a.Index, b.Index);
            if (Overlaps.Insert(key))
                Found.PushBack(key);
        }
    }
}

void PxsBroadPhaseContext::Rebuild()
{
    EndPoints.Reset();
    const u32 count = (Volumes.GetUsed().FindLast() + 1) * 2;
    Indices.Resize(count * 3);
    Values.Resize(count);
    Boxes.Resize(count);
    Ranks = Indices.Begin() + count;
    for (u32 axis = 3; axis-- != 0;)
        BuildAxis(axis);
    CollideBoxes();
    Overlaps.TakeStale(Lost);
    for (u32 i = 0; i < Lost.GetSize();)
    {
        if (Released.Test(Lost[i] >> 16) || Released.Test(Lost[i] & 0xffff))
            Lost.RemoveSwap(i);
        else
            ++i;
    }
}

void PxsBroadPhaseContext::UpdateEndPoints()
{
    PxcBitMap::Iterator moved(Moved);
    for (s32 index; (index = moved.Next()) != -1;)
    {
        PxsVolume& volume = Volumes.At(static_cast<u32>(index));
        for (u32 axis = 0; axis < 3; ++axis)
        {
            const float min = Axis(volume.Center, axis) - Axis(volume.Extents, axis);
            const float max = Axis(volume.Extents, axis) + Axis(volume.Center, axis);
            volume.Min[axis]->New = volume.Max[axis]->Other = min;
            volume.Max[axis]->New = volume.Min[axis]->Other = max;
        }
    }
    for (u32 axis = 0; axis < 3; ++axis)
    {
        PxcBitMap::Iterator volumes(Moved);
        for (s32 index; (index = volumes.Next()) != -1;)
            MoveMin(Volumes.At(static_cast<u32>(index)), axis);
    }
}

// 82a73450
bool PxsBroadPhaseContext::Update()
{
    const bool rebuild = CreatedCount + ReleasedCount > 10;
    Found.Clear();
    Lost.Clear();
    Overlaps.NextStamp();
    FreeReleased(rebuild);
    UpdateAtomBounds();
    if (rebuild)
        Rebuild();
    else
        UpdateEndPoints();
    Released.Clear();
    Moved.Clear();
    MovedCount = 0;
    ReleasedCount = 0;
    CreatedCount = 0;
    return true;
}
