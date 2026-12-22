#include "NxDebugRenderable.h"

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
