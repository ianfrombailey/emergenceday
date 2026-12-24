#include "ClothHash.h"

// 82a40170
ClothHash::ClothHash() = default;

// 82a40150
void ClothHash::Reset()
{
    ++Stamp;
    Entries.Truncate(0);
}

s32 ClothHash::ToCell(NxReal value) const
{
    const f64 scaled = static_cast<f64>(value * InverseCellSize);
    // the console conversion stops at the ends of the range, not a number gives the lowest.
    s32 cell;
    if (!(scaled > -2147483648.0))
        cell = INT32_MIN;
    else if (scaled >= 2147483647.0)
        cell = INT32_MAX;
    else
        cell = static_cast<s32>(scaled);
    if (!(value >= 0.0f))
        cell = static_cast<s32>(static_cast<u32>(cell) - 1);
    return cell;
}

u32 ClothHash::GetBucket(s32 x, s32 y, s32 z)
{
    return ((static_cast<u32>(x) * 92837111u) ^ (static_cast<u32>(y) * 689287499u) ^ (static_cast<u32>(z) * 283923481u)) % BUCKET_COUNT;
}

s32 ClothHash::GetFirst(s32 x, s32 y, s32 z) const
{
    const Bucket& bucket = Buckets[GetBucket(x, y, z)];
    return bucket.Stamp == Stamp && bucket.First >= 0 ? bucket.First : -1;
}

// 82a401d0
void ClothHash::Add(const NxBounds3& bounds, const ClothHashItem& item)
{
    const s32 x0 = ToCell(bounds.min.x), y0 = ToCell(bounds.min.y), z0 = ToCell(bounds.min.z);
    const s32 x1 = ToCell(bounds.max.x), y1 = ToCell(bounds.max.y), z1 = ToCell(bounds.max.z);
    for (s64 x = x0; x <= x1; ++x)
        for (s64 y = y0; y <= y1; ++y)
            for (s64 z = z0; z <= z1; ++z)
            {
                Bucket& bucket = Buckets[GetBucket(static_cast<s32>(x), static_cast<s32>(y), static_cast<s32>(z))];
                const s32 next = bucket.Stamp == Stamp && bucket.First >= 0 ? bucket.First : -1;
                bucket.First = static_cast<s32>(Entries.Size());
                bucket.Stamp = Stamp;
                Entries.PushBack({item, next});
            }
}

// 82a40570
void ClothHash::Find(const NxBounds3& bounds, std::vector<ClothHashItem>& items, s32 limit) const
{
    const s32 x0 = ToCell(bounds.min.x), y0 = ToCell(bounds.min.y), z0 = ToCell(bounds.min.z);
    const s32 x1 = ToCell(bounds.max.x), y1 = ToCell(bounds.max.y), z1 = ToCell(bounds.max.z);
    items.clear();
    for (s64 x = x0; x <= x1; ++x)
        for (s64 y = y0; y <= y1; ++y)
            for (s64 z = z0; z <= z1; ++z)
                for (s32 i = GetFirst(static_cast<s32>(x), static_cast<s32>(y), static_cast<s32>(z)); i >= 0; i = Entries[i].Next)
                {
                    items.push_back(Entries[i].Item);
                    if (limit >= 0 && static_cast<s32>(items.size()) >= limit)
                        return;
                }
}
