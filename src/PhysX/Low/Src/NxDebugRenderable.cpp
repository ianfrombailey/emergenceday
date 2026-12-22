#include "NxDebugRenderable.h"

#include "NxBoxUtil.h"

// 82914aa0
void NxNormalToTangents(const NxVec3& normal, NxVec3& tangent1, NxVec3& tangent2)
{
    if (std::fabs(normal.z) > 0.70710678118654757)
    {
        const NxReal a = normal.y * normal.y + normal.z * normal.z;
        const NxReal k = 1.0f / std::sqrt(a);
        tangent1 = NxVec3(0.0f, -normal.z * k, normal.y * k);
        tangent2 = NxVec3(a * k, -normal.x * tangent1.z, normal.x * tangent1.y);
    }
    else
    {
        const NxReal a = normal.x * normal.x + normal.y * normal.y;
        const NxReal k = 1.0f / std::sqrt(a);
        tangent1 = NxVec3(-normal.y * k, normal.x * k, 0.0f);
        tangent2 = NxVec3(-normal.z * tangent1.y, normal.z * tangent1.x, a * k);
    }
    tangent1.Normalize();
    tangent2.Normalize();
}

// 82973c60
void NxDebugRenderable::AddLine(const NxVec3& p0, const NxVec3& p1, NxU32 color)
{
    Lines.PushBack({p0, p1, color});
}

// 82974280: a line with four short strokes at its end.
void NxDebugRenderable::AddArrow(const NxVec3& position, const NxVec3& direction, NxReal length, NxReal scale, NxU32 color)
{
    const NxReal size = length * scale;
    if (!(length > 0.0f) || !(scale > 0.0f))
        return;

    const NxVec3 tip = position + direction * size;
    AddLine(position, tip, color);

    NxVec3 tangent1;
    NxVec3 tangent2;
    NxNormalToTangents(direction, tangent1, tangent2);
    const NxReal headSize = size * 0.15f;
    const NxVec3 base = tip - direction * headSize;
    tangent1 *= headSize;
    tangent2 *= headSize;
    AddLine(tip, base + tangent1, color);
    AddLine(tip, base - tangent1, color);
    AddLine(tip, base + tangent2, color);
    AddLine(tip, base - tangent2, color);
}

// 82974538
void NxDebugRenderable::AddCircle(u32 segments, const NxMat34& frame, NxU32 color, NxReal radius, bool half)
{
    const NxReal step = 6.2831855f / static_cast<NxReal>(segments);
    const u32 count = half ? segments / 2 : segments;
    const auto pointAt = [&](u32 index) {
        const NxReal angle = static_cast<NxReal>(index) * step;
        return frame.Multiply({std::sin(angle) * radius, std::cos(angle) * radius, 0.0f});
    };
    for (u32 i = 0; i < count; ++i)
        AddLine(pointAt(i), pointAt(i + 1 == segments ? 0 : i + 1), color);
}

// 82974438
void NxDebugRenderable::AddBasis(const NxVec3& position, const NxMat33& rotation, const NxVec3& lengths, NxReal scale,
                                 const NxU32* colors)
{
    const NxReal length[3] = {lengths.x, lengths.y, lengths.z};
    for (int axis = 0; axis < 3; ++axis)
        AddArrow(position, rotation.GetColumn(axis), length[axis], scale, colors ? colors[axis] : 0);
}

// 82973e20
void NxDebugRenderable::AddTriangle(const NxVec3& p0, const NxVec3& p1, const NxVec3& p2, NxU32 color)
{
    Triangles.PushBack({p0, p1, p2, color});
}

// 82974018
void NxDebugRenderable::AddBox(const NxBox& box, NxU32 color, bool axes)
{
    NxVec3 points[8];
    NxComputeBoxPoints(box, points);
    const NxU32* edges = NxGetBoxEdges();
    for (int i = 0; i < 12; ++i)
        AddLine(points[edges[i * 2]], points[edges[i * 2 + 1]], color);
    if (!axes)
        return;
    AddLine(box.center, box.center + box.rot.GetColumn(0), 0xff0000);
    AddLine(box.center, box.center + box.rot.GetColumn(1), 0x00ff00);
    AddLine(box.center, box.center + box.rot.GetColumn(2), 0x0000ff);
}

// 82974190
void NxDebugRenderable::AddBounds(const NxBounds3& bounds, NxU32 color, bool axes)
{
    AddBox({(bounds.min + bounds.max) * 0.5f, (bounds.max - bounds.min) * 0.5f, NxMat33()}, color, axes);
}

// 82974748
void NxDebugRenderable::Append(const NxDebugRenderableData& data)
{
    Points.Append(data.points, data.pointCount);
    Lines.Append(data.lines, data.lineCount);
    Triangles.Append(data.triangles, data.triangleCount);
}
