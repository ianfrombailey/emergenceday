// the triangles a decal takes from the thing it is on.
#pragma once

#include "UnMatrix.h"
#include "UnParticleRender.h"
#include "UnStaticMeshRender.h"
#include "UnVertexFactory.h"

#include <cmath>

// FDecalState::Flags
constexpr BYTE DECAL_NoClip = 0x80;
constexpr BYTE DECAL_ProjectOnBackfaces = 0x40;
constexpr BYTE DECAL_ProjectOnBSP = 0x20;
constexpr BYTE DECAL_ProjectOnStaticMeshes = 0x10;
constexpr BYTE DECAL_ProjectOnTerrain = 0x04;

struct FDecalVertex {
    FVector Position;            // 0x00
    FPackedNormal TangentX;      // 0x0c
    FPackedNormal TangentY;      // 0x10
    FPackedNormal TangentZ;      // 0x14
    FVector2D UV;                // 0x18
    FVector2D NormalTransform[2]; // 0x20, from the tangents of the surface to those of the decal
};
static_assert(sizeof(FDecalVertex) == 0x30);

struct FDecalRenderData;

class FDecalVertexBuffer final : public FVertexBuffer {
public:
    explicit FDecalVertexBuffer(const FDecalRenderData* owner) : Owner(owner) {}
    void InitRHI() override; // 824c82d0

private:
    const FDecalRenderData* Owner; // 0x18
};

struct FDecalRenderData {
    TArray<FDecalVertex> Vertices;       // 0x000
    FDecalVertexBuffer VertexBuffer{ this }; // 0x00c
    FLocalVertexFactory VertexFactory;   // 0x028
    FRawStaticIndexBuffer IndexBuffer;   // 0x128
    INT NumTriangles = 0;                // 0x14c
    INT Unknown150 = 0;                  // 0x150, set to zero when it is made
};

// a triangle that the planes of a decal cut down
struct FDecalPoly {
    enum ESide { SP_Coplanar, SP_Front, SP_Back, SP_Split };

    FVector Normal = {};       // 0x00
    TArray<FVector> Vertices;  // 0x0c
    TArray<INT> Indices;       // 0x18, the vertex of the mesh that gives the tangents

    void Reset();                                                                // 82594e08
    UBOOL CalcNormal();                                                          // 82594e88, true for a triangle without an area
    ESide SplitWithPlane(const FPlane& plane, FDecalPoly* front, FDecalPoly* back) const; // 824f2d30
    INT Clip(const FVector& normal, const FVector& base);                        // 82595058
    UBOOL ClipAgainstPlanes(const TArray<FPlane>& planes);                       // 82594f78, false when nothing is left
    UBOOL TouchesPlanes(const TArray<FPlane>& planes) const;                     // 825951c0
    // false when the decal misses. a decal that is not cut keeps the triangles it touches whole.
    UBOOL Cut(const FDecalState& decal, const TArray<FPlane>& planes)
    {
        return ((decal.Flags & DECAL_NoClip) && TouchesPlanes(planes)) || ClipAgainstPlanes(planes);
    }
};

inline UBOOL FacesDecal(const FDecalState& decal, FLOAT facing)
{
    return facing > 0.001f || ((decal.Flags & DECAL_ProjectOnBackfaces) && std::fabs(facing) > 0.001f);
}

// where a point of the world is on the decal
inline FVector2D DecalUV(const FDecalState& decal, const FVector& point)
{
    const FVector p = TransformPoint(decal.Matrices[0], point - decal.HitLocation);
    return FVector2D{ decal.Offset.X - p.X + 0.5f, decal.Offset.Y - p.Y + 0.5f };
}

// a decal in the space of a component
struct FDecalLocalSpace {
    FDecalLocalSpace(const FDecalState& decal, const FMatrix& worldToLocal); // 82594900

    const FDecalState& Decal;  // 0x00
    TArray<FPlane> Planes;     // 0x08
    FVector LookVector;        // 0x20
    FVector HitLocation;       // 0x2c
    FVector HitTangent;        // 0x38
    FVector HitBinormal;       // 0x44
};
