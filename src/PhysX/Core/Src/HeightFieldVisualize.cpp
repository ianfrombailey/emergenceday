// the debug lines of a height field.
#include "HeightFieldShapeSim.h"
#include "MeshRay.h"
#include "NxDebugRenderable.h"
#include "PxdConstraint.h"

namespace
{
constexpr u32 SHAPE_COLOR = 0xffff0000, FACE_NORMAL_COLOR = 0xff0000ff;
}

// 829d0e90
void HeightFieldShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (!(Flags & NX_SF_VISUALIZATION))
        return;
    VisualizeSkeleton(renderable);
    const NxMat34& pose = GetWorldPose();
    const u32 vertexCount = Field->Rows * Field->Columns;
    const auto isSolid = [&](u32 triangle) { return Field->IsCell(triangle >> 1) && Field->GetTriangleMaterial(triangle) != HoleMaterial; };
    const auto place = [&](u32 triangle, NxVec3 (&corners)[3]) {
        u32 vertices[3];
        Field->GetTriangleVertices(triangle, vertices);
        for (int i = 0; i < 3; ++i)
            corners[i] = pose.Multiply(GetShapeVertex(vertices[i]));
    };
    const auto addNormal = [&](const NxVec3& start, const NxVec3& shapeNormal, NxReal length, u32 color) {
        NxVec3 normal = pose.M.Multiply(shapeNormal);
        NormalizeUnlessZero(normal);
        renderable.AddLine(start, start + normal * length, color);
    };

    if (GNxSdkParameters[NX_VISUALIZE_COLLISION_SHAPES] != 0.0f)
    {
        for (u32 i = 0; i < vertexCount * 2; ++i)
        {
            if (!isSolid(i))
                continue;
            NxVec3 p[3];
            place(i, p);
            renderable.AddLine(p[0], p[1], SHAPE_COLOR);
            renderable.AddLine(p[0], p[2], SHAPE_COLOR);
            renderable.AddLine(p[1], p[2], SHAPE_COLOR);
        }
    }
    if (GNxSdkParameters[NX_VISUALIZE_COLLISION_EDGES] != 0.0f)
    {
        for (u32 edge = 0; edge < vertexCount * 3; ++edge)
        {
            // the last row has no edge along the row, the last column none along the column.
            const bool lastRow = edge / 3 / Field->Columns >= Field->Rows - 1, lastColumn = edge / 3 % Field->Columns >= Field->Columns - 1;
            if ((lastRow && edge % 3 != 0) || (lastColumn && edge % 3 != 2) || !IsCollisionEdge(edge))
                continue;
            u32 start, end;
            Field->GetEdgeVertices(edge, start, end);
            renderable.AddLine(pose.Multiply(GetShapeVertex(start)), pose.Multiply(GetShapeVertex(end)), SHAPE_COLOR);
        }
    }

    const NxReal scale = GNxSdkParameters[NX_VISUALIZATION_SCALE];
    const NxReal vertexNormals = GNxSdkParameters[NX_VISUALIZE_COLLISION_VERTEX_NORMALS] * scale;
    const NxReal faceNormals = GNxSdkParameters[NX_VISUALIZE_COLLISION_FACE_NORMALS] * scale;
    if (faceNormals != 0.0f)
    {
        for (u32 i = 0; i < vertexCount * 2; ++i)
        {
            if (!isSolid(i))
                continue;
            NxVec3 p[3];
            place(i, p);
            addNormal((p[0] + p[1] + p[2]) * (1.0f / 3.0f), GetShapeNormal(i), faceNormals, FACE_NORMAL_COLOR);
        }
    }
    if (vertexNormals != 0.0f)
    {
        for (u32 i = 0; i < vertexCount; ++i)
            if (IsCollisionVertex(i))
                addNormal(pose.Multiply(GetShapeVertex(i)), GetVertexNormal(i), vertexNormals, SHAPE_COLOR);
    }
}
