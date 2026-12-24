// finds the pairs of volumes whose bounds overlap: sorted end points on three axes.
#pragma once

#include "PxcArray.h"

class PxsAtom;
class PxsBroadPhaseContext;
class PxsContext;
class PxsVolume;

using PxdHandle = u32;

enum PxdVolumeType : s32
{
    PXD_VOLUME_BOX = 1,
    PXD_VOLUME_ATOM = 3,
};

struct PxsVolumeDesc
{
    s32 Type = PXD_VOLUME_BOX;  // 0
    u32 Group = 0;              // 4, volumes of one group make no pairs
    u32 UserData = 0;           // 8
    PxdHandle Atom = 0;         // c, one storage with the center on the console
    PxcVec3 Center = {};        // c
    PxcVec3 Extents = {};       // 18
};

// one side of a volume on one axis.
struct PxsEndPoint
{
    PxsEndPoint* Next = nullptr;     // 0
    PxsEndPoint* Prev = nullptr;     // 4
    float Value = -3.40282347e+38f;  // 8, the place in the list goes by this one
    float New = -3.40282347e+38f;    // c
    float Other = -3.40282347e+38f;  // 10, new value of the other side
    uintptr_t Volume = 0;            // 14, the low bit is set for the lower side

    bool IsMin() const { return Volume & 1; }
    PxsVolume& GetVolume() const { return *reinterpret_cast<PxsVolume*>(Volume & ~static_cast<uintptr_t>(1)); }
};

class PxsVolume
{
public:
    PxsVolume(PxsBroadPhaseContext* broadPhase, u32 index) : BroadPhase(broadPhase), Index(index) {}

    const PxcVec3& GetCenter() const { return Center; }    // 82a70b40
    void SetCenter(const PxcVec3& center);
    const PxcVec3& GetExtents() const { return Extents; }  // 82a70c40
    void SetExtents(const PxcVec3& extents);
    u32 GetGroup() const { return Group; }
    void SetGroup(u32 group);
    u32 GetUserData() const { return UserData; }
    void SetUserData(u32 data);
    PxsAtom* GetAtom() const { return Atom; }              // 82a70d70
    s32 GetType() const { return Atom ? PXD_VOLUME_ATOM : PXD_VOLUME_BOX; }  // 82a70d78
    PxdHandle GetHandle() const;
    void Release();
    u32 GetIndex() const { return Index; }

private:
    friend class PxsBroadPhaseContext;
    void MoveAway();

    PxsBroadPhaseContext* BroadPhase;  // 4
    u32 Index;                         // 8
    u32 Group = 0;                     // c
    u32 UserData = 0;                  // 10
    PxcVec3 Center = {-3.40282347e+38f, -3.40282347e+38f, -3.40282347e+38f};  // 14
    PxcVec3 Extents = {};              // 20
    PxsEndPoint* Min[3] = {};          // 2c
    PxsEndPoint* Max[3] = {};          // 38
    PxsAtom* Atom = nullptr;           // 44
};

// the pairs that overlap now. a key is the smaller index << 16 | the larger one.
class PxsPairMap
{
public:
    explicit PxsPairMap(u32 bucketCount);
    ~PxsPairMap() { PXC_FREE(Buckets); }
    PxsPairMap(const PxsPairMap&) = delete;
    PxsPairMap& operator=(const PxsPairMap&) = delete;

    void NextStamp() { ++Stamp; }
    // true when the pair is new. one that is known gets the current stamp.
    bool Insert(u32 key);
    bool Remove(u32 key);
    // removes every pair with one of these volumes. the indices go up.
    void RemoveVolumes(PxcArray<u32>& volumes);
    // moves the pairs without the current stamp to the list.
    void TakeStale(PxcArray<u32>& pairs);

private:
    struct Pair
    {
        u32 Key;     // 0
        u32 Stamp;   // 4
        Pair* Next;  // 8
    };
    // the link that leads to the first pair of the bucket with a key not below this one.
    Pair** Find(u32 key);
    void Unlink(Pair** link);

    u32 Stamp = 0;                   // 0
    u32 BucketCount;                 // 4
    Pair** Buckets;                  // 8
    u32 Count = 0;                   // c
    PxcFreePool<Pair, 0x400> Pairs;  // 10
};

struct PxsVolumePair
{
    PxdHandle VolumeA;  // 0
    PxdHandle VolumeB;  // 4
    u32 UserDataA;      // 8
    u32 UserDataB;      // c
};

class PxsBroadPhaseContext
{
public:
    explicit PxsBroadPhaseContext(PxsContext* context);

    PxsVolume* CreateVolume(const PxsVolumeDesc& desc);
    PxsVolume* FindVolume(PxdHandle handle);
    // the volume stays in the lists until the next update.
    void ReleaseVolume(PxsVolume* volume);
    void MarkMoved(const PxsVolume& volume);
    bool Update();

    u32 GetFoundCount() const { return ReportFound ? Found.GetSize() : 0; }  // 82a70f28
    u32 GetLostCount() const { return ReportLost ? Lost.GetSize() : 0; }     // 82a70f48
    bool GetFound(PxsVolumePair* pairs);
    bool GetLost(PxsVolumePair* pairs);
    void SetReportFound(u8 report) { ReportFound = report; }        // 82a70ae0
    void SetReportLost(u8 report) { ReportLost = report; }          // 82a70ae8
    void SetReportHandles(u8 report) { ReportHandles = report; }    // 82a70af0
    void SetReportUserData(u8 report) { ReportUserData = report; }  // 82a70af8
    u8 GetReportFound() const { return ReportFound; }               // 82a70b00
    u8 GetReportLost() const { return ReportLost; }                 // 82a70b08
    u8 GetReportHandles() const { return ReportHandles; }           // 82a70b10
    u8 GetReportUserData() const { return ReportUserData; }         // 82a70b18
    PxsContext* GetContext() const { return Context; }

private:
    // the bounds of a volume as places in the sorted lists.
    struct Box
    {
        u32 Index;                // 0
        u32 Group;                // 4
        u32 Count;                // 8, following boxes that begin before this one ends
        const PxsEndPoint* MinZ;  // c
        const PxsEndPoint* MaxZ;  // 10
        const PxsEndPoint* MinY;  // 14
        const PxsEndPoint* MaxY;  // 18
    };

    void FreeReleased(bool rebuild);
    void UpdateAtomBounds();
    void Rebuild();
    void BuildAxis(u32 axis);
    void BuildBoxes(u32 count);
    void CollideBoxes();
    void UpdateEndPoints();
    void MoveMin(PxsVolume& volume, u32 axis);
    void MoveMax(PxsVolume& volume, u32 axis);
    void BeginOverlap(const PxsVolume& a, const PxsVolume& b);
    void EndOverlap(const PxsVolume& a, const PxsVolume& b);
    static void Unlink(PxsEndPoint* point);
    void SortKeys(u32 count);
    void ReportPairs(const PxcArray<u32>& keys, PxsVolumePair* pairs);

    u8 ReportFound = 1;                                // 4
    u8 ReportLost = 1;                                 // 5
    u8 ReportHandles = 1;                              // 6
    u8 ReportUserData = 1;                             // 7
    PxsContext* Context;                               // 8
    PxcPool<PxsVolume, PxsBroadPhaseContext> Volumes;  // c
    PxcFreePool<PxsEndPoint, 0x20> EndPoints;          // 34
    PxcBitMap Moved;                                   // 4c
    PxcBitMap Released;                                // 54
    u32 MovedCount = 0;                                // 5c
    u32 CreatedCount = 0;                              // 60
    u32 ReleasedCount = 0;                             // 64
    PxcArray<u32> Found;                               // 68
    PxcArray<u32> Lost;                                // 74
    PxsEndPoint* Heads[3] = {};                        // 80
    PxcBitMap AtomVolumes;                             // 8c
    PxsPairMap Overlaps;                               // 94
    PxcArray<Box> Boxes;                               // bc
    PxcArray<u32> Indices;                             // c8, released volumes, or the keys and ranks of a rebuild
    PxcArray<float> Values;                            // d4
    u32* Ranks = nullptr;                              // the sorted order, in Indices behind the keys
};
