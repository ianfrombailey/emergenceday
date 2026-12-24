// debug lines of a cloth.
#include "Cloth.h"
#include "ClothManager.h"
#include "NxParameters.h"
#include "ShapeSim.h"

extern NxReal GNxSdkParameters[];

namespace
{
enum
{
    VISUALIZE_CLOTH_COLLISIONS = 61,
    VISUALIZE_CLOTH_SELFCOLLISIONS = 62,
    VISUALIZE_CLOTH_WORKPACKETS = 63,
    VISUALIZE_CLOTH_SLEEP = 64,
};

constexpr u32 RED = 0xff0000, YELLOW = 0xffff00, CYAN = 0x00ffff, WHITE = 0xffffff;
}

// an attached vertex in contact has a line to its anchor, the others an arrow along the normal.
void Cloth::VisualizeContacts(NxDebugRenderable& renderable, NxReal scale) const
{
    for (const ClothParticle& particle : Particles)
    {
        if (particle.Flags & CLOTH_MARKED)
            renderable.AddPoint(particle.Position, YELLOW);
        if (!(particle.Flags & CLOTH_IN_CONTACT))
            continue;
        if (particle.Flags & CLOTH_ATTACHED)
        {
            const NxVec3 anchor = particle.Shape ? particle.Shape->GetWorldPose().Multiply(particle.Anchor) : particle.Anchor;
            renderable.AddLine(particle.Predicted, anchor, RED);
            renderable.AddPoint(anchor, RED);
            continue;
        }
        // green began close to the shape, blue hit it on the way.
        const auto toByte = [](NxReal value) { return static_cast<u32>(static_cast<s32>(value * 255.0f)); };
        const u32 color = (((toByte(particle.Anchor.x) << 8) + toByte(particle.Anchor.y)) << 8) + toByte(particle.Anchor.z);
        renderable.AddArrow(particle.Predicted, particle.ContactNormal, 0.25f, scale, color);
    }
}

// the vertex as a small box, the triangle and its normal to the side of the vertex.
void Cloth::VisualizeTouches(NxDebugRenderable& renderable) const
{
    const NxVec3 extra(0.01f, 0.01f, 0.01f);
    for (const ClothTouch& touch : Touches)
    {
        const NxVec3 vertex = Manager->GetPredicted(touch.Cloth, touch.Vertex);
        renderable.AddBounds({vertex - extra, vertex + extra}, YELLOW, false);
        const NxVec3& a = Particles[touch.Corners[0]].Predicted;
        const NxVec3& b = Particles[touch.Corners[1]].Predicted;
        const NxVec3& c = Particles[touch.Corners[2]].Predicted;
        renderable.AddLine(a, b, CYAN);
        renderable.AddLine(b, c, CYAN);
        renderable.AddLine(c, a, CYAN);
        const NxVec3 center = (b + a + c) * 0.3333f;
        NxVec3 normal = (b - a).Cross(c - a);
        const NxReal size = std::sqrt(normal.x * normal.x + (normal.z * normal.z + normal.y * normal.y));
        if (size != 0.0f)
            normal = normal * (1.0f / size);
        renderable.AddLine(center, center + normal * (touch.Side * 0.1f), CYAN);
    }
}

// the constraints of the hardware patches next to the cloth, a color for each of the first groups.
void Cloth::VisualizePatches(NxDebugRenderable& renderable) const
{
    const NxVec3 offset(20.0f, 0.0f, 0.0f);
    const std::vector<NxVec3>& points = Mesh->GetPoints();
    const std::vector<u32>& groups = Mesh->GetGroupStarts();
    for (u32 i = 0; i < Mesh->GetPatches().size(); ++i)
    {
        u32 group = 0;
        while (group + 1 < groups.size() && i >= groups[group + 1])
            ++group;
        const u32 color = group <= 2 ? 0xffu << (group * 8) : WHITE;
        for (const ClothPatchConstraint& constraint : Mesh->GetPatches()[i]->Constraints)
            renderable.AddLine(points[constraint.Words[0]] + offset, points[constraint.Words[1]] + offset, color);
    }
}

// 82a3a340
void Cloth::Visualize(NxDebugRenderable& renderable)
{
    if (!(Flags & NX_CLF_VISUALIZATION))
        return;
    if (GNxSdkParameters[VISUALIZE_CLOTH_COLLISIONS] > 0.0f)
        VisualizeContacts(renderable, GNxSdkParameters[VISUALIZE_CLOTH_COLLISIONS] * GNxSdkParameters[NX_VISUALIZATION_SCALE]);
    if (GNxSdkParameters[VISUALIZE_CLOTH_SELFCOLLISIONS] > 0.0f)
        VisualizeTouches(renderable);
    if (GNxSdkParameters[VISUALIZE_CLOTH_WORKPACKETS] > 0.0f)
        VisualizePatches(renderable);
    if (GNxSdkParameters[VISUALIZE_CLOTH_SLEEP] > 0.0f)
    {
        const NxReal awake = WakeUpCounter > 0.0f ? WakeCounter / WakeUpCounter : 1.0f;
        renderable.AddBounds(Bounds, static_cast<u32>(static_cast<s32>(awake * 255.0f)) * 0x10101u, false);
    }
    renderable.Append({Debug.Points.Size(), Debug.Lines.Size(), Debug.Triangles.Size(), Debug.Points.begin(), Debug.Lines.begin(), Debug.Triangles.begin()});
    Debug.Clear();
}
