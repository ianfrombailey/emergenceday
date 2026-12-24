#include "HullTriangles.h"

#include "MeshBuilder2.h"

bool CleanMesh(std::vector<NxVec3>& vertices, std::vector<HullTriangle>& triangles, std::vector<u32>* remap)
{
    MeshBuilderCreate create;
    create.VertexCount = static_cast<u32>(vertices.size());
    create.Vertices = vertices.data();
    create.FaceCount = static_cast<u32>(triangles.size());
    MeshBuilder2 builder;
    if (vertices.empty() || !builder.Init(create))
        return false;
    for (u32 i = 0; i < create.FaceCount; ++i)
    {
        MeshBuilderFace face;
        face.Index = i;
        face.Vertices = triangles[i].V;
        builder.AddFace(face);
    }
    MeshBuilderResult result;
    if (!builder.Build(result))
        return false;

    vertices.clear();
    for (u32 ref : result.VertexRefs)
        vertices.push_back(result.Vertices[ref]);
    triangles.resize(result.Corners.size() / 3);
    for (size_t i = 0; i < result.Corners.size(); ++i)
        triangles[i / 3].V[i % 3] = result.Corners[i];
    if (remap)
    {
        *remap = std::move(result.FaceRemap);
        for (u32 i = 0; remap->size() < triangles.size(); ++i)
            remap->push_back(i);
    }
    return true;
}
