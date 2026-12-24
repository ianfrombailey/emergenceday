// a skeleton written into the volumes of a continuous collision test.
#include "SkeletonVolume.h"
#include "ShapeSim.h"
#include "SimCCDSkeleton.h"

namespace
{
constexpr int NUMBERS_MEMORY = 0xf1;
constexpr NxReal OUTER_DISTANCE = 0.01f;

NxMat34 ToMatrix(const Pose& pose)
{
    NxMat34 matrix;
    matrix.M.FromQuat(pose.q);
    matrix.t = pose.p;
    return matrix;
}
}

// 829944a0
void SetPlane(SkeletonFace& face, const NxVec3& a, const NxVec3& b, const NxVec3& c)
{
    face.Normal = (b - a).Cross(c - a);
    const NxReal length = Length(face.Normal);
    if (length != 0.0f)
        face.Normal = face.Normal * (1.0f / length);
    face.D = -face.Normal.Dot(a);
}

// 82995590
void SimCCDSkeleton::AddTo(PlacedSkeletonVolume& volume, const NxMat34& pose) const
{
    const u32 firstEdge = volume.GetEdgeCount(), firstVertex = volume.GetVertexCount();
    for (const NxVec3* vertex = Vertices; vertex != VerticesEnd; ++vertex)
        *volume.VerticesEnd++ = {pose.Multiply(*vertex), 1};
    for (const SkeletonEdge* edge = Edges; edge != EdgesEnd; ++edge)
    {
        const u32 start = (edge->Vertices[0] & SkeletonEdge::VERTEX_MASK) + firstVertex;
        const u32 end = edge->Vertices[1] + firstVertex;
        *volume.EdgesEnd++ = {{start, end}, SkeletonLine::Between(volume.Vertices[start].Position, volume.Vertices[end].Position),
                              edge->Normal, 1};
    }
    for (const SkeletonFace* face = Faces; face != FacesEnd; ++face)
    {
        // the reversed bit survives the sum.
        SkeletonFace& own = *volume.FacesEnd++;
        for (int i = 0; i < 3; ++i)
            own.Edges[i] = face->Edges[i] + firstEdge;
        const auto getStart = [&](int i) -> const NxVec3& { return volume.Vertices[volume.GetStart(own.Edges[i])].Position; };
        SetPlane(own, getStart(0), getStart(1), getStart(2));
    }
}

// 82994e98
void SimCCDSkeleton::AddTo(MovingSkeletonVolume& volume, const NxMat34& pose, const NxVec3& localDirection, const NxVec3& direction)
{
    const u32 numbersSize = (GetVertexCount() + GetEdgeCount()) * sizeof(u32);
    if (VolumeNumbersSize < numbersSize)
    {
        if (VolumeNumbers)
            GNxAllocator->free(VolumeNumbers);
        VolumeNumbers = static_cast<u32*>(GNxAllocator->malloc(numbersSize, NUMBERS_MEMORY));
        VolumeNumbersSize = numbersSize;
    }
    u32* vertexNumbers = VolumeNumbers;
    u32* edgeNumbers = VolumeNumbers + GetVertexCount();
    if (numbersSize)
        memset(VolumeNumbers, 0, numbersSize);

    const auto addVertex = [&](const NxVec3& vertex) {
        const NxVec3 position = pose.Multiply(vertex);
        *volume.VerticesEnd++ = {SkeletonLine::Along(position, direction), position};
    };
    for (const SkeletonFace* face = Faces; face != FacesEnd; ++face)
    {
        if (!(face->Normal.Dot(localDirection) >= 0.0f))
            continue;
        SkeletonFace own;
        for (int i = 0; i < 3; ++i)
        {
            const u32 source = face->Edges[i] & ~SkeletonFace::REVERSED;
            u32& number = edgeNumbers[source];
            if (!number)
            {
                const SkeletonEdge& edge = Edges[source];
                MovingEdge& moving = *volume.EdgesEnd;
                for (int k = 0; k < 2; ++k)
                {
                    const u32 vertex = edge.Vertices[k] & SkeletonEdge::VERTEX_MASK;
                    if (!vertexNumbers[vertex])
                    {
                        addVertex(Vertices[vertex]);
                        vertexNumbers[vertex] = volume.GetVertexCount();
                    }
                    moving.Vertices[k] = vertexNumbers[vertex] - 1;
                }
                const NxVec3 out = pose.M.Multiply(edge.Normal * OUTER_DISTANCE);
                moving.Line = SkeletonLine::Between(volume.Vertices[moving.Vertices[0]].Position, volume.Vertices[moving.Vertices[1]].Position);
                moving.OuterMomentZ = moving.Line.DirectionY * out.x - moving.Line.DirectionX * out.y + moving.Line.MomentZ;
                moving.OuterMomentY = moving.Line.DirectionZ * out.x - moving.Line.DirectionX * out.z + moving.Line.MomentY;
                moving.OuterMomentX = moving.Line.DirectionZ * out.y - moving.Line.DirectionY * out.z + moving.Line.MomentX;
                ++volume.EdgesEnd;
                number = volume.GetEdgeCount();
            }
            own.Edges[i] = (face->Edges[i] & SkeletonFace::REVERSED) | (number - 1);
        }
        own.Normal = pose.M.Multiply(face->Normal);
        own.D = face->D - pose.t.Dot(own.Normal);
        *volume.FacesEnd++ = own;
    }
    for (u32 i = 0; i < GetVertexCount(); ++i)
        if (!vertexNumbers[i])
            addVertex(Vertices[i]);
}

// 829bdbe8
void ShapeSim::AddSkeletonTo(PlacedSkeletonVolume& volume, const Pose& pose) const
{
    if (Skeleton)
        static_cast<const SimCCDSkeleton*>(Skeleton)->AddTo(volume, ToMatrix(pose));
}

// 829bdd10
void ShapeSim::AddSkeletonTo(MovingSkeletonVolume& volume, const Pose& pose, const NxVec3& localDirection, const NxVec3& direction) const
{
    if (Skeleton)
        static_cast<SimCCDSkeleton*>(Skeleton)->AddTo(volume, ToMatrix(pose), localDirection, direction);
}

// 829bd1f8
void ShapeSim::GetSkeletonSize(u32& faceCount, u32& edgeCount, u32& vertexCount) const
{
    const auto* skeleton = static_cast<const SimCCDSkeleton*>(Skeleton);
    faceCount = skeleton ? skeleton->GetFaceCount() : 0;
    edgeCount = skeleton ? skeleton->GetEdgeCount() : 0;
    vertexCount = skeleton ? skeleton->GetVertexCount() : 0;
}
