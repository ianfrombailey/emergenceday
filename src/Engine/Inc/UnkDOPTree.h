// triangles that lines and boxes are tested against, in a tree of bounding boxes. static meshes and terrain have one.
#pragma once

#include "UnStaticMeshRender.h"
#include "UnWorld.h"

// where the triangles of a tree come from
struct FkDOPSource {
    const TArray<FkDOPNode>& Nodes;
    const TArray<FkDOPCollisionTriangle>& Triangles;
    const FVector* Vertices;
    INT VertexStride; // bytes
    FMatrix LocalToWorld, WorldToLocal;
    FLOAT Determinant;                         // of LocalToWorld
    const UStaticMeshComponent* Mesh = nullptr; // terrain has no materials here

    const FVector& Vertex(INT index) const
    {
        return *reinterpret_cast<const FVector*>(reinterpret_cast<const BYTE*>(Vertices) + index * VertexStride);
    }
    UMaterialInstance* GetMaterial(const FkDOPCollisionTriangle& triangle) const
    {
        return Mesh ? Mesh->GetElementMaterial(triangle.MaterialIndex) : nullptr;
    }
};

// both set the time and the normal and give 1 for a hit. the triangles must not be empty.
UBOOL LineCheckTree(const FkDOPSource& source, FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent,
                    DWORD traceFlags);
UBOOL PointCheckTree(const FkDOPSource& source, FCheckResult& result, const FVector& location, const FVector& extent);
void PullBack(FCheckResult& result, const FVector& start, const FVector& end);
// changes the order of the triangles
void BuildkDOPTree(TArray<FkDOPBuildCollisionTriangle>& triangles, TArray<FkDOPNode>& nodes, TArray<FkDOPCollisionTriangle>& sorted); // 824c5a00
