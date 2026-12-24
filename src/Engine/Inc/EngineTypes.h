// hand-written types the Engine classes use in their methods
#pragma once

#include "CoreClasses.h"
#include "EngineEnums.h"
#include "UnBulkData.h"
#include "UnCallbackDevice.h"
#include "UnMap.h"
#include "UnTickable.h"
#include "UnUIInterfaces.h"
#include "UnViewportClient.h"

inline FArchive& operator<<(FArchive& ar, FVector& v) { return ar << v.X << v.Y << v.Z; }                  // 824b91c8
inline FArchive& operator<<(FArchive& ar, FRotator& r) { return ar << r.Pitch << r.Yaw << r.Roll; }        // 8237a660

inline FArchive& operator<<(FArchive& ar, FPlane& p) { return ar << p.X << p.Y << p.Z << p.W; }

// the space inside of some planes
struct FConvexVolume {
    TArray<FPlane> Planes;
    TArray<FPlane> PermutedPlanes; // four planes at a time as rows of x, y, z and w

    void Init(); // 825a5020
    // 0 when the whole box is outside of one plane
    UBOOL IntersectBox(const FVector& origin, const FVector& extent) const; // 825a5768
};
FArchive& operator<<(FArchive& ar, FConvexVolume& volume); // 825a5e38

// one wave of a playing sound
struct FWaveInstance {
    class USoundNodeWave* WaveData;           // 0x00
    class USoundNode* NotifyBufferFinishedHook; // 0x04
    class UAudioComponent* AudioComponent;    // 0x08
    FLOAT Volume;                             // 0x0c
    FLOAT PlayPriority;                       // 0x10, the highest ones get a voice
    FLOAT VoiceCenterChannelVolume;           // 0x14
    FLOAT VoiceRadioVolume;                   // 0x18
    INT SoundModeVoice;                       // 0x1c
    UBOOL bIsMusic;                           // 0x20
    UBOOL bNoReverb;                          // 0x24
    FLOAT Pitch;                              // 0x28
    FVector Velocity;                         // 0x2c
    FVector Location;                         // 0x38
    UBOOL bIsFinished;                        // 0x44
    UBOOL bAlreadyNotifiedHook;               // 0x48
    UBOOL bUseSpatialization;                 // 0x4c
    UBOOL bIsRequestingRestart;               // 0x50
    UBOOL bLoopingSound;                      // 0x54
    UBOOL bUseSeamlessLooping;                // 0x58
    DWORD TypeHash;                           // 0x5c
    QWORD ParentGuid;                         // 0x60, the node above the wave and the number of the input
};

inline FArchive& operator<<(FArchive& ar, FVector2D& v) { return ar << v.X << v.Y; }                       // 8242eca8
inline FArchive& operator<<(FArchive& ar, FColor& c) { return ar << c.R << c.G << c.B << c.A; }             // 82457ea8
inline FArchive& operator<<(FArchive& ar, FBoxSphereBounds& b) { return ar << b.Origin << b.BoxExtent << b.SphereRadius; } // 824576b0

// two bodies of a physics asset that do not collide with each other
struct FRigidBodyIndexPair {
    INT Indices[2];

    bool operator==(const FRigidBodyIndexPair& other) const { return Indices[0] == other.Indices[0] && Indices[1] == other.Indices[1]; }
};
inline DWORD GetTypeHash(const FRigidBodyIndexPair& pair) { return pair.Indices[0] + static_cast<DWORD>(pair.Indices[1]) * 23; }
inline FArchive& operator<<(FArchive& ar, FRigidBodyIndexPair& pair) { return ar << pair.Indices[0] << pair.Indices[1]; }

// the baked light of a mesh, in the colors of its vertices or in textures
class FLightMap {
public:
    TArray<FGuid> LightGuids; // 0x04, the lights that are in it
    INT NumRefs = 0;          // 0x10

    virtual ~FLightMap() {}                                                            // 0x00, 825299d0
    virtual void AddReferencedObjects(TArray<UObject*>& objects) {}                    // 0x04
    virtual void Serialize(FArchive& ar);                                              // 0x08, 82528c40
    virtual void InitResources() {}                                                    // 0x0c
    virtual void Cleanup() { delete this; }                                            // 0x10, 825e92b8
    virtual UBOOL IsReady() const { return 1; }                                        // 0x14
    virtual class FLightMap1D* GetLightMap1D() { return nullptr; }                     // 0x18
    virtual class FLightMap2D* GetLightMap2D() { return nullptr; }                     // 0x1c

    void AddRef() { NumRefs++; }
    void Release()
    {
        if (--NumRefs == 0)
            Cleanup();
    }
};
FArchive& operator<<(FArchive& ar, TRefCountPtr<FLightMap>& lightMap); // 82456e20

// a box around some triangles and the two boxes or the triangles in it
struct FkDOPNode {
    FLOAT Min[3];
    FLOAT Max[3];
    INT Data[3];
};
struct FkDOPCollisionTriangle {
    INT V1, V2, V3;
    INT MaterialIndex;
};
inline FArchive& operator<<(FArchive& ar, FkDOPNode& node) // 824c80e0
{
    for (FLOAT& f : node.Min)
        ar << f;
    for (FLOAT& f : node.Max)
        ar << f;
    return ar << node.Data[0] << node.Data[1] << node.Data[2];
}
inline FArchive& operator<<(FArchive& ar, FkDOPCollisionTriangle& t) { return ar << t.V1 << t.V2 << t.V3 << t.MaterialIndex; }

DWORD GetTypeHash(const FGuid& guid); // 82363218
bool operator==(const FGuid& a, const FGuid& b);
