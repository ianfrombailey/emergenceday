// what the collision tree of a static mesh is built from and the checks against single triangles.
#pragma once

#include "UnParticle.h"
#include "UnStaticMesh.h"
#include "UnVertexFactory.h"

// a triangle on its way into the tree
struct FkDOPBuildCollisionTriangle : FkDOPCollisionTriangle {
    FVector Centroid; // 0x10
    FVector Corners[3]; // 0x1c
};
static_assert(sizeof(FkDOPBuildCollisionTriangle) == 0x40);

// all triangles of a level of detail, 825922a8
void GetCollisionTriangles(const FStaticMeshRenderData& mesh, TArray<FkDOPBuildCollisionTriangle>& triangles);

// moves a box with these axes from start to end. time and normal are set when it runs into the triangle, 825b0ee0.
UBOOL SweepBoxTriangle(const FVector& v0, const FVector& v1, const FVector& v2, const FVector& start, const FVector& end, const FVector& extent,
                       const FVector (&axes)[3], FLOAT& time, FVector& normal);
// how far and along which normal a box must move to leave the triangle, 0 when they do not touch, 824c84d0
UBOOL PushBoxOutOfTriangle(FLOAT bestDistance, const FVector& v0, const FVector& v1, const FVector& v2, const FVector& center,
                           const FVector& extent, const FVector (&axes)[3], FVector& normal, FLOAT& distance);
// the shortest way out of the range first to last along an axis, if it beats the best distance. 0 when position is outside.
// both sides are compared with the distance from before this axis.
UBOOL PushAlongAxis(const FVector& axis, FLOAT position, FLOAT first, FLOAT last, FLOAT& bestDistance, FVector& normal);

// the simple shapes of a body, 0 for a hit: 82571340, 82572288
UBOOL AggregateLineCheck(const FKAggregateGeom& shapes, FCheckResult& result, const FMatrix& toWorld, const FVector& scale, const FVector& end,
                         const FVector& start, const FVector& extent, UBOOL stopAtAnyHit);
UBOOL AggregatePointCheck(const FKAggregateGeom& shapes, FCheckResult& result, const FMatrix& toWorld, const FVector& scale,
                          const FVector& location, const FVector& extent);
// the matrix of a component without its scale, and the scale, 823fda30
void GetTransformAndScale(const UPrimitiveComponent* component, FMatrix& transform, FVector& scale);

// a unit vector in bytes, x is the lowest byte of the word
struct FPackedNormal {
    BYTE X = 0, Y = 0, Z = 0, W = 0;

    FPackedNormal() = default;
    FPackedNormal(const FVector& v); // 823e7aa8
    FVector Unpack() const;
};
struct FDynamicMeshVertex {
    FVector Position{};           // 0x00
    FLOAT U = 0.f, V = 0.f;       // 0x0c
    FPackedNormal TangentX;       // 0x14
    FPackedNormal TangentY;       // 0x18
    FPackedNormal TangentZ;       // 0x1c
};
static_assert(sizeof(FDynamicMeshVertex) == 0x20);

class FDynamicMeshVertexBuffer final : public FVertexBuffer {
public:
    TArray<FDynamicMeshVertex> Vertices; // 0x18

    void InitRHI() override; // 8257c660
};
class FDynamicMeshIndexBuffer final : public FIndexBuffer {
public:
    TArray<INT> Indices; // 0x18

    void InitRHI() override; // 8257c448
};
class FDynamicMeshVertexFactory final : public FLocalVertexFactory {
public:
    explicit FDynamicMeshVertexFactory(const FDynamicMeshVertexBuffer* vertices); // 825143b0
};
template <class Resource>
struct TDynamicPrimitiveResource final : FDynamicPrimitiveResource {
    Resource Buffer; // 0x04

    template <class... A> explicit TDynamicPrimitiveResource(A... arguments) : Buffer(arguments...) {}
    ~TDynamicPrimitiveResource() override { Buffer.Release(); } // 8257c3a0, 8257c5b8, 8257c900
    void InitPrimitiveResource() override { Buffer.Init(); }    // 8257c550
};

// collects the triangles of a mesh that is drawn once
class FDynamicMeshBuilder {
public:
    FDynamicMeshBuilder(); // 8257c9b8
    ~FDynamicMeshBuilder();
    FDynamicMeshBuilder(const FDynamicMeshBuilder&) = delete;

    INT AddVertex(const FDynamicMeshVertex& vertex) { return Vertices->Buffer.Vertices.AddItem(vertex); }
    void AddTriangle(INT a, INT b, INT c);
    // hands the buffers to the draw interface, 8257cad8
    void Draw(FPrimitiveDrawInterface* pdi, const FMatrix& localToWorld, const FMaterialInstance* material, BYTE depthPriority);

private:
    TDynamicPrimitiveResource<FDynamicMeshIndexBuffer>* Indices;   // 0x00
    TDynamicPrimitiveResource<FDynamicMeshVertexBuffer>* Vertices; // 0x04
};

// filled shapes
void DrawBox(FPrimitiveDrawInterface* pdi, const FMatrix& boxToWorld, const FVector& radii, const FMaterialInstance* material,
             BYTE depthPriority); // 823e7fa0
void DrawSphere(FPrimitiveDrawInterface* pdi, const FVector& center, const FVector& radii, const FMaterialInstance* material,
                BYTE depthPriority); // 823e89b8
// the angles are the full openings of the cone along y and z of its space
void DrawCone(FPrimitiveDrawInterface* pdi, const FMatrix& coneToWorld, FLOAT angle1, FLOAT angle2, const FColor& sideLineColor,
              const FMaterialInstance* material, BYTE depthPriority); // 823e9570
void DrawSphyl(const FKSphylElem& shape, FPrimitiveDrawInterface* pdi, const FMatrix& toWorld, FLOAT scale, const FMaterialInstance* material); // 8259d640

// the device's copy of the hulls of a body
struct FKConvexGeomRenderInfo {
    FDynamicMeshVertexBuffer* Vertices;       // 0x00
    FDynamicMeshIndexBuffer* Indices;         // 0x04
    FDynamicMeshVertexFactory* VertexFactory; // 0x08
};
// the triangles of a hull, each with its own vertices, 8259e6e0
void AddSolidConvex(const FKConvexElem& hull, TArray<FDynamicMeshVertex>& vertices, TArray<INT>& indices);
// draws the shapes of a body as lines or filled. each hull has its own colour if colorHulls is set. 8259ecd0
void DrawAggregateGeom(FKAggregateGeom& shapes, FPrimitiveDrawInterface* pdi, const FMatrix& parentToWorld, const FVector& scale,
                       const FColor& color, const FMaterialInstance* material, UBOOL colorHulls, UBOOL solid);
