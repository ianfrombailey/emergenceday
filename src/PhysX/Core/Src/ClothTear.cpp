// a torn cloth gets more vertices: each group of triangles that still hangs together at a vertex has its own copy.
#include "Cloth.h"

#include <algorithm>

static NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + (a.z * b.z + a.y * b.y); }

// at least two of the three are the other corners of the triangle.
static bool HasTwoOf(const ClothFan& fan, u32 a, u32 b, u32 c)
{
    const auto has = [&](u32 vertex) { return static_cast<int>(vertex == fan.Next || vertex == fan.Last); };
    return has(a) + has(b) + has(c) >= 2;
}

// triangles on the same side that share an edge go together.
void Cloth::GroupFans()
{
    s32 group = -1;
    for (ClothFan& first : Fans)
    {
        if (first.Group >= 0)
            continue;
        first.Group = ++group;
        for (u32 end : {first.Next, first.Last})
        {
            const auto findNext = [&]() -> ClothFan* {
                for (ClothFan& fan : Fans)
                    if (fan.Group < 0 && (fan.Next == end || fan.Last == end) && fan.Side == first.Side)
                        return &fan;
                return nullptr;
            };
            while (ClothFan* fan = findNext())
            {
                fan->Group = group;
                end = end == fan->Next ? fan->Last : fan->Next;
            }
        }
    }
}

// the copies start at firstNew + 1. ends gets the other end of an edge that comes apart.
void Cloth::SplitEdge(ClothEdge& edge, u32 vertex, u32 firstNew, std::vector<u32>& ends)
{
    u32* const slots[6] = {&edge.V0, &edge.V1, &edge.Opposite0, &edge.Opposite1, &edge.Twin0, &edge.Twin1};
    u32 at = 0;
    while (at < 6 && *slots[at] != vertex)
        ++at;
    if (at == 6)
        return;
    const u32 v0 = edge.V0, v1 = edge.V1, opposite0 = edge.Opposite0, opposite1 = edge.Opposite1;
    const auto findGroup = [&](u32 opposite) {
        s32 group = -1;
        for (const ClothFan& fan : Fans)
            if (HasTwoOf(fan, v0, v1, opposite))
                group = fan.Group;
        return group;
    };
    const auto move = [&](u32 slot, s32 group) {
        if (group > 0)
            *slots[slot] = firstNew + static_cast<u32>(group);
    };

    if (static_cast<s32>(edge.Twin0) >= 0)
    {
        // already in two parts, the vertex can be in both.
        if (at < 3)
        {
            for (const ClothFan& fan : Fans)
                if (HasTwoOf(fan, v0, v1, opposite0))
                    move(at, fan.Group);
            if (vertex == edge.Twin0)
                at = 4;
            else if (vertex == edge.Twin1)
                at = 5;
            else
                return;
        }
        const u32 twin0 = edge.Twin0, twin1 = edge.Twin1;
        for (const ClothFan& fan : Fans)
            if (HasTwoOf(fan, twin0, twin1, opposite1))
                move(at, fan.Group);
        return;
    }
    if (at > 1)
    {
        for (const ClothFan& fan : Fans)
            if (HasTwoOf(fan, v0, v1, *slots[at]))
                move(at, fan.Group);
        return;
    }
    const s32 group0 = findGroup(opposite0);
    if (static_cast<s32>(opposite1) < 0)
    {
        move(at, group0);
        return;
    }
    const s32 group1 = findGroup(opposite1);
    if (group0 == group1)
    {
        move(at, group0);
        return;
    }
    edge.Twin0 = v0;
    edge.Twin1 = v1;
    move(at, group0);
    move(at + 4, group1);
    ends.push_back(*slots[1 - at]);
}

// 82a3ef68. with a normal the plane through the vertex cuts, without one only what has come apart is split.
void Cloth::TearAt(u32 vertex, const NxVec3* normal)
{
    if (Particles[vertex].Flags & (CLOTH_ATTACHED | CLOTH_FOLLOWS))
        return;
    const u32 oldCount = static_cast<u32>(Particles.size());
    const NxReal plane = normal ? Dot(Particles[vertex].Position, *normal) : 0.0f;

    Fans.clear();
    for (u32 i = 0; i < Triangles.size() / 3; ++i)
    {
        if (!TriangleMap.empty() && TriangleMap[i] != i)
            continue;
        const u32* triangle = &Triangles[i * 3];
        u32 corner = 0;
        while (corner < 3 && triangle[corner] != vertex)
            ++corner;
        if (corner == 3)
            continue;
        ClothFan fan{i * 3 + corner, triangle[(corner + 1) % 3], triangle[(corner + 2) % 3], -1, 1};
        if (normal)
        {
            const NxVec3 center = (Particles[triangle[0]].Position + Particles[triangle[1]].Position + Particles[triangle[2]].Position) * (1.0f / 3.0f);
            if (Dot(center, *normal) <= plane)
                fan.Side = -1;
        }
        Fans.push_back(fan);
    }
    GroupFans();
    s32 lastGroup = 0;
    for (const ClothFan& fan : Fans)
        lastGroup = std::max(lastGroup, fan.Group);
    if (lastGroup <= 0 || oldCount + static_cast<u32>(lastGroup) > MeshData.maxVertices)
        return;

    Particles[vertex].Flags &= ~CLOTH_SPLIT;
    const ClothParticle copy = Particles[vertex];
    Particles.insert(Particles.end(), static_cast<size_t>(lastGroup), copy);
    const u32 firstNew = oldCount - 1;
    for (const ClothFan& fan : Fans)
        if (fan.Group > 0)
            Triangles[fan.Slot] = firstNew + static_cast<u32>(fan.Group);
    std::vector<u32> ends;
    for (ClothEdge& edge : Edges)
        SplitEdge(edge, vertex, firstNew, ends);

    // the second one of two equal triangles follows the first.
    for (u32 i = 0; i < TriangleMap.size(); ++i)
    {
        if (TriangleMap[i] == i)
            continue;
        u32* triangle = &Triangles[i * 3];
        const u32* first = &Triangles[TriangleMap[i] * 3];
        for (u32 corner = 0; corner < 3; ++corner)
            if (triangle[corner] == vertex)
            {
                for (u32 j = 0; j < 3; ++j)
                    if (first[j] >= oldCount)
                    {
                        triangle[corner] = first[j];
                        break;
                    }
                break;
            }
    }
    for (u32 end : ends)
    {
        Particles[end].Flags |= CLOTH_SPLIT;
        if (normal)
            TearAt(end, nullptr);
    }
}

// 82a3ff60. the console leaves its result to chance.
bool Cloth::TearVertex(u32 vertex, const NxVec3& normal)
{
    const size_t count = Particles.size();
    TearAt(vertex, &normal);
    return Particles.size() != count;
}

// 82a3fde8. an edge tears at the end that is already split, else at both ends in turn.
bool Cloth::Tear()
{
    bool any = false;
    for (u32 i = 0; i < Edges.size(); ++i)
    {
        const ClothEdge& edge = Edges[i];
        const ClothParticle& a = Particles[edge.V0];
        const ClothParticle& b = Particles[edge.V1];
        const bool canTearA = a.Flags & CLOTH_TEAR, canTearB = b.Flags & CLOTH_TEAR;
        if (!canTearA && !canTearB)
            continue;
        const NxReal limit = edge.Length * TearFactor;
        const NxVec3 delta = a.Position - b.Position;
        if (Dot(delta, delta) < limit * limit)
            continue;
        u32 vertex = edge.V1;
        if (canTearA && (!canTearB || (a.Flags & CLOTH_SPLIT)))
            vertex = edge.V0;
        else if (canTearA && !(b.Flags & CLOTH_SPLIT))
            vertex = i & 1 ? edge.V1 : edge.V0;
        TearAt(vertex, &delta);
        any = true;
    }
    if (any)
        WakeUp(WakeUpCounter);
    return any;
}
