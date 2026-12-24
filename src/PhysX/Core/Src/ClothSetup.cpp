// how a cloth is made from its descriptor and its cooked mesh.
#include "Cloth.h"
#include "SdkParameters.h"

#include <cmath>

static NxVec3 Cross(const NxVec3& a, const NxVec3& b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// 82a3e5f0
bool Cloth::LoadFromDesc(const NxClothDesc& desc)
{
    Pose = desc.globalPose;
    Radius = desc.thickness * 0.5f;
    Density = desc.density;
    Damping = desc.dampingCoefficient;
    BendingStiffness = desc.bendingStiffness;
    StretchingStiffness = desc.stretchingStiffness;
    Friction = desc.friction;
    Pressure = desc.pressure;
    TearFactor = desc.tearFactor;
    AttachmentTearFactor = desc.attachmentTearFactor;
    SolverIterations = desc.solverIterations;
    AttachmentResponse = desc.attachmentResponseCoefficient;
    CollisionResponse = desc.collisionResponseCoefficient;
    ExternalAcceleration = desc.externalAcceleration;
    WakeUpCounter = desc.wakeUpCounter;
    WakeCounter = desc.wakeUpCounter;
    SleepVelocity = desc.sleepLinearVelocity >= 0.0f ? desc.sleepLinearVelocity
                                                     : std::sqrt(NxGetSdkParameter(NX_DEFAULT_SLEEP_LIN_VEL_SQUARED));
    MeshData = desc.meshData;
    Group = desc.collisionGroup;
    GroupsMask = desc.groupsMask;
    Flags = desc.flags;
    Mesh = desc.clothMesh->GetCore();

    Particles.resize(Mesh->GetPoints().size());
    TriangleCount = static_cast<u32>(Mesh->GetTriangles().size() / 3);
    Triangles = Mesh->GetTriangles();
    Edges = Mesh->GetEdges();
    // the map is only kept when a triangle is there twice.
    TriangleMap.clear();
    const std::vector<u32>& map = Mesh->GetTriangleMap();
    for (u32 i = 0; i < TriangleCount; ++i)
        if (map[i] != i)
        {
            TriangleMap.assign(map.begin(), map.begin() + TriangleCount);
            break;
        }
    PlaceParticles();
    return true;
}

// 82a3c7c0
void Cloth::PlaceParticles()
{
    for (u32 i = 0; i < Particles.size(); ++i)
    {
        ClothParticle& particle = Particles[i];
        particle.Position = Pose.Multiply(Mesh->GetPoints()[i]);
        particle.Start = particle.Position;
        particle.Vertex = i;
        particle.Normal = {};
        particle.ContactNormal = {};
    }
    Measure(StartArea, StartVolume);
    ResetParticles();
}

// 82a39a68
void Cloth::Measure(NxReal& area, NxReal& volume) const
{
    area = 0.0f;
    volume = 0.0f;
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        const NxVec3& a = Particles[Triangles[i * 3]].Position;
        const NxVec3 n = Cross(Particles[Triangles[i * 3 + 1]].Position - a, Particles[Triangles[i * 3 + 2]].Position - a);
        area += std::sqrt(Dot(n, n));
        volume += Dot(a, n);
    }
    area *= 0.5f;
    volume *= 1.0f / 6.0f;
}

// 82a3ac10. the masses come from the areas and the density, or from the mesh.
void Cloth::ResetParticles()
{
    for (ClothParticle& particle : Particles)
    {
        particle.InverseMass = 0.0f;
        particle.Velocity = {};
        particle.Predicted = particle.Position;
        particle.Shape = nullptr;
        particle.Flags = Flags & NX_CLF_TEARABLE ? CLOTH_TEAR : 0;
        particle.Anchor = {};
        particle.PlaneDistance = 0.0f;
        particle.Force = {};
    }
    // the inverse masses hold the masses until the end.
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        ClothParticle& a = Particles[Triangles[i * 3]];
        ClothParticle& b = Particles[Triangles[i * 3 + 1]];
        ClothParticle& c = Particles[Triangles[i * 3 + 2]];
        const NxVec3 n = Cross(b.Position - a.Position, c.Position - a.Position);
        const NxReal mass = std::sqrt(Dot(n, n)) * Density * (1.0f / 6.0f);
        a.InverseMass += mass;
        b.InverseMass += mass;
        c.InverseMass += mass;
    }
    const std::vector<NxReal>& masses = Mesh->GetMasses();
    const std::vector<u32>& flags = Mesh->GetVertexFlags();
    for (u32 i = 0; i < Particles.size(); ++i)
    {
        ClothParticle& particle = Particles[i];
        if (!masses.empty())
            particle.InverseMass = masses[i];
        if (!flags.empty())
            particle.Flags = (flags[i] & ~CLOTH_TEAR) | (particle.Flags & CLOTH_TEAR);
        if (particle.InverseMass != 0.0f)
            particle.InverseMass = 1.0f / particle.InverseMass;
    }
    UpdateBounds(0.0f);
}
