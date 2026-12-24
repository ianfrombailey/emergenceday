// a box and a convex shape as the same kind of solid, for the contact tests between them and against meshes.
#pragma once

#include "PxcContact.h"
#include "PxcMath.h"

#include <vector>

struct PxcPolygon
{
    u16 VertexCount = 0;           // 0
    const u8* Vertices = nullptr;  // 4
    const u16* Edges = nullptr;    // 8
    PxcVec3 Normal;                // c
    float Distance = 0.0f;         // 18
    float Min = 0.0f;              // 1c, the solid along the normal
    float Max = 0.0f;              // 20
};

class PxcPolyhedron
{
public:
    virtual ~PxcPolyhedron() = default;

    // directions are in the space of the solid, or in the one toWorld leads to.
    virtual u32 SelectPolygon(const PxcVec3& direction, const PxcMat34* toWorld) const = 0;
    // looks at the edges too. one that fits better gives the better one of its two faces.
    virtual u32 SelectPolygonOrEdge(const PxcVec3& direction, const PxcMat34* toWorld, u32* isEdge) const = 0;
    virtual void Project(const PxcVec3& direction, const PxcMat34& toWorld, const PxcContactParams& params, float& min, float& max) const = 0;
    virtual void GetBounds(PxcVec3& min, PxcVec3& max) const = 0;
    virtual const PxcVec3& GetCenter() const = 0;
    virtual u32 GetPolygonCount() const = 0;
    virtual const PxcPolygon& GetPolygon(u32 index) const = 0;
    virtual const PxcPolygon* GetPolygons() const = 0;
    virtual u32 GetEdgeCount() const = 0;
    virtual u32 GetVertexCount() const = 0;
    virtual const PxcVec3* GetVertices() const = 0;
};

class PxcBoxPolyhedron final : public PxcPolyhedron
{
public:
    explicit PxcBoxPolyhedron(const PxcVec3& extents);  // 82a9f988

    u32 SelectPolygon(const PxcVec3& direction, const PxcMat34* toWorld) const override;
    u32 SelectPolygonOrEdge(const PxcVec3& direction, const PxcMat34* toWorld, u32* isEdge) const override;
    void Project(const PxcVec3& direction, const PxcMat34& toWorld, const PxcContactParams& params, float& min, float& max) const override;
    void GetBounds(PxcVec3& min, PxcVec3& max) const override;
    const PxcVec3& GetCenter() const override;
    u32 GetPolygonCount() const override { return 6; }                                    // 82aa0168
    const PxcPolygon& GetPolygon(u32 index) const override { return Polygons[index]; }    // 82aa0170
    const PxcPolygon* GetPolygons() const override { return Polygons; }                   // 82aa0188
    u32 GetEdgeCount() const override { return 12; }                                      // 82aa0190
    u32 GetVertexCount() const override { return 8; }
    const PxcVec3* GetVertices() const override { return Vertices; }                      // 82aa0198

private:
    const PxcVec3& Extents;   // 4
    PxcVec3 Vertices[8];      // 8
    PxcPolygon Polygons[6];   // 68
};

class PxcConvexPolyhedron final : public PxcPolyhedron
{
public:
    explicit PxcConvexPolyhedron(const PxcConvexMesh& mesh) : Mesh(mesh) {}               // 82aa01a0

    u32 SelectPolygon(const PxcVec3& direction, const PxcMat34* toWorld) const override;
    u32 SelectPolygonOrEdge(const PxcVec3& direction, const PxcMat34* toWorld, u32* isEdge) const override;
    void Project(const PxcVec3& direction, const PxcMat34& toWorld, const PxcContactParams& params, float& min, float& max) const override;
    void GetBounds(PxcVec3& min, PxcVec3& max) const override;
    const PxcVec3& GetCenter() const override { return Mesh.Center; }                     // 82a9f8d0
    u32 GetPolygonCount() const override { return Mesh.PolygonCount; }                    // 82a9f8e8
    const PxcPolygon& GetPolygon(u32 index) const override { return Mesh.Polygons[index]; }  // 82a9f900
    const PxcPolygon* GetPolygons() const override { return Mesh.Polygons; }              // 82a9f928
    u32 GetEdgeCount() const override { return Mesh.EdgeCount; }                          // 82a9f940
    u32 GetVertexCount() const override { return Mesh.VertexCount; }                      // 82a9f958
    const PxcVec3* GetVertices() const override;                                          // 82a9f970

private:
    const PxcConvexMesh& Mesh;  // 4
};

struct PxcOverlapAxis
{
    enum Source : u32
    {
        PolygonOfA,
        PolygonOfB,
        Edges,
    };

    PxcVec3 Axis = {};      // in the world, may point either way. the separating one when there is no overlap.
    float Depth = 0.0f;
    u32 From = PolygonOfA;
    s32 PolygonA = -1;      // the best face of each side
    s32 PolygonB = -1;
};

// adds a direction unless a nearly parallel one is there.
void AddDirection(std::vector<PxcVec3>& directions, PxcVec3 direction);

struct PxcSolidBounds
{
    PxcVec3 Min;
    PxcVec3 Max;
};

// looks for the axis with the smallest overlap. false when an axis separates the two.
// an edge counts when it touches the bounds of the other solid. worldBounds has those of both in the world, else each solid gives its own.
bool PxcFindOverlapAxis(const PxcPolyhedron& a, const PxcPolyhedron& b, const PxcMat34& worldA, const PxcMat34& worldB, const PxcMat34& aToB, const PxcMat34& bToA,
                        const PxcVec3& centerDelta, const PxcContactParams& params, PxcOverlapAxis& result,
                        const PxcSolidBounds* worldBounds = nullptr);
// whether two solids touch, without the contacts.
bool PxcSolidsTouch(const PxcPolyhedron& a, const PxcPolyhedron& b, const PxcMat34& worldA, const PxcMat34& worldB, const PxcSolidBounds (&worldBounds)[2],
                    const PxcContactParams& params);

// the entry of a direction in a cube map with size * size entries a side. a convex shape with many vertices keeps such a map.
u32 PxcCubeMapIndex(u32 size, const PxcVec3& direction);
