// the settings, the state and the user buffers of a cloth.
#include "Cloth.h"
#include "ClothManager.h"
#include "NxFoundation.h"
#include "NxStream.h"
#include "Scene.h"
#include "SdkParameters.h"

#include <cmath>
#include <cstring>

static constexpr const char* CLOTH_FILE = "\\SDKs\\Core\\Common\\src\\cloth\\Cloth.cpp";
// a particle in a saved state, 32 words with the size of the console.
static constexpr u32 STATE_WORDS = 32;

// 82a3cdc0
Cloth::Cloth(ClothManager* manager, u32 handle) : Handle(handle), Manager(manager) {}

// 82a3bdf0
Cloth::~Cloth() = default;

// 82a36860
Scene* Cloth::GetScene() const
{
    return Manager->OwnerScene;
}

// 82a36578
bool Cloth::SaveToDesc(NxClothDesc& desc) const
{
    desc.globalPose = Pose;
    desc.thickness = Radius * 2.0f;
    desc.density = Density;
    desc.dampingCoefficient = Damping;
    desc.bendingStiffness = BendingStiffness;
    desc.stretchingStiffness = StretchingStiffness;
    desc.friction = Friction;
    desc.pressure = Pressure;
    desc.tearFactor = TearFactor;
    desc.attachmentTearFactor = AttachmentTearFactor;
    desc.solverIterations = SolverIterations;
    desc.attachmentResponseCoefficient = AttachmentResponse;
    desc.collisionResponseCoefficient = CollisionResponse;
    desc.externalAcceleration = ExternalAcceleration;
    desc.wakeUpCounter = WakeUpCounter;
    desc.sleepLinearVelocity = SleepVelocity;
    desc.meshData = MeshData;
    desc.collisionGroup = Group;
    desc.groupsMask = GroupsMask;
    desc.flags = Flags;
    desc.clothMesh = GetClothMesh();
    return true;
}

// the buffers of positions, indices and parents have to come with their sizes. a stride may only be missing without its buffer.
static bool IsUsable(const NxMeshData& data)
{
    const bool vertices = data.verticesPosBegin || data.verticesNormalBegin;
    if (vertices != (data.numVerticesPtr != nullptr))
        return false;
    if ((data.indicesBegin != nullptr) != (data.numIndicesPtr != nullptr))
        return false;
    if ((data.parentIndicesBegin != nullptr) != (data.numParentIndicesPtr != nullptr))
        return false;
    if (data.verticesPosBegin && !data.verticesPosByteStride)
        return false;
    if (data.verticesNormalBegin && !data.verticesNormalByteStride)
        return false;
    if (data.indicesBegin && !data.indicesByteStride)
        return false;
    return !data.parentIndicesBegin || data.parentIndicesByteStride;
}

// 82a36710. the data is taken over even when it is refused with a message.
void Cloth::SetMeshData(const NxMeshData& data)
{
    if (!IsUsable(data))
        NxReportError(NXE_INVALID_PARAMETER, CLOTH_FILE, 0xca, nullptr, "Supplied NxMeshData is not valid. setMeshData has no effect.");
    MeshData = data;
}

// 82a368a8
void Cloth::WakeUp(NxReal wakeCounter)
{
    WakeUpCounter = wakeCounter;
    WakeCounter = wakeCounter;
}

// 82a37d30
void Cloth::PutToSleep()
{
    WakeCounter = 0.0f;
    for (ClothParticle& particle : Particles)
        particle.Velocity = {};
}

// 82a39a18
void Cloth::Push(u32 vertex, const NxVec3& predicted)
{
    Particles[vertex].Predicted = predicted;
    WakeUp(WakeUpCounter);
}

template<class Member>
static void ReadVectors(std::vector<ClothParticle>& particles, Member member, const void* buffer, u32 stride)
{
    if (stride <= 3)
        return;
    auto* source = static_cast<const u8*>(buffer);
    for (ClothParticle& particle : particles)
    {
        std::memcpy(&(particle.*member), source, sizeof(NxVec3));
        source += stride;
    }
}

template<class Member>
static void WriteVectors(const std::vector<ClothParticle>& particles, Member member, void* buffer, u32 stride)
{
    if (stride <= 3)
        return;
    auto* target = static_cast<u8*>(buffer);
    for (const ClothParticle& particle : particles)
    {
        std::memcpy(target, &(particle.*member), sizeof(NxVec3));
        target += stride;
    }
}

// 82a379c8
void Cloth::SetPositions(const void* buffer, u32 stride) { ReadVectors(Particles, &ClothParticle::Position, buffer, stride); }
// 82a37a38
void Cloth::GetPositions(void* buffer, u32 stride) const { WriteVectors(Particles, &ClothParticle::Position, buffer, stride); }
// 82a37aa8
void Cloth::SetVelocities(const void* buffer, u32 stride) { ReadVectors(Particles, &ClothParticle::Velocity, buffer, stride); }
// 82a37b20
void Cloth::GetVelocities(void* buffer, u32 stride) const { WriteVectors(Particles, &ClothParticle::Velocity, buffer, stride); }

// 82a37bb0
u32 Cloth::GetStateSize() const
{
    return static_cast<u32>(Particles.size()) * STATE_WORDS * sizeof(u32) + 24;
}

// all words of a particle in the order of the console, the shape is left out.
template<class Particle, class Function>
static void ForEachStateWord(Particle& particle, Function function)
{
    const auto vector = [&](auto& v) { function(&v.x); function(&v.y); function(&v.z); };
    vector(particle.Position);
    function(&particle.InverseMass);
    vector(particle.Predicted);
    function(&particle.Unused0);
    vector(particle.Velocity);
    function(&particle.PlaneDistance);
    vector(particle.Anchor);
    function(&particle.Flags);
    vector(particle.ContactNormal);
    function(&particle.Vertex);
    vector(particle.Force);
    function(nullptr);
    vector(particle.Normal);
    function(&particle.Unused1);
    vector(particle.Start);
    function(&particle.Unused2);
}

struct WordReader
{
    const u32* Words;
    bool Swap;

    void operator()(std::nullptr_t) { ++Words; }
    template<class T> void operator()(T* value)
    {
        const u32 word = Swap ? __builtin_bswap32(*Words) : *Words;
        ++Words;
        std::memcpy(value, &word, sizeof(word));
    }
};

struct WordWriter
{
    u32* Words;

    void operator()(std::nullptr_t) { *Words++ = 0; }
    template<class T> void operator()(const T* value) { std::memcpy(Words++, value, sizeof(u32)); }
};

// 82a37bd0. the console makes this copy too but then writes the particles themselves, with pointers that mean nothing later.
void Cloth::SaveState(NxStream& stream) const
{
    if (Particles.empty() || !WriteHeader('C', 'L', 'T', 'S', 0, false, stream))
        return;
    std::vector<u32> words(Particles.size() * STATE_WORDS);
    WordWriter writer{words.data()};
    for (ClothParticle particle : Particles)
    {
        // the attachment to a shape cannot be saved, it becomes a contact.
        if (particle.Shape)
            particle.Flags ^= CLOTH_ATTACHED | CLOTH_IN_CONTACT;
        ForEachStateWord(static_cast<const ClothParticle&>(particle), writer);
    }
    stream.storeBuffer(words.data(), static_cast<u32>(words.size() * sizeof(u32)));
}

// 82a3af70
void Cloth::LoadState(NxStream& stream)
{
    u32 version = 0;
    bool mismatch = false;
    if (Particles.empty() || !ReadHeader('C', 'L', 'T', 'S', version, mismatch, stream))
        return;
    std::vector<u32> words(Particles.size() * STATE_WORDS);
    stream.readBuffer(words.data(), static_cast<u32>(words.size() * sizeof(u32)));
    WordReader reader{words.data(), mismatch};
    for (ClothParticle& particle : Particles)
    {
        particle.Shape = nullptr;
        ForEachStateWord(particle, reader);
    }
    UpdateBounds(0.0f);
}

static void WriteIndex(u8* target, u32 index, bool words)
{
    if (words)
    {
        const u16 word = static_cast<u16>(index);
        std::memcpy(target, &word, sizeof(word));
    }
    else
        std::memcpy(target, &index, sizeof(index));
}

// 82a36ee8
void Cloth::WriteMeshData()
{
    if (!MeshDataOutdated)
        return;
    const bool words = MeshData.flags & 1;
    const u32 particleCount = static_cast<u32>(Particles.size());
    if (auto* target = static_cast<u8*>(MeshData.indicesBegin))
    {
        const u32 count = std::min(TriangleCount * 3, MeshData.maxIndices);
        for (u32 i = 0; i < count; ++i, target += MeshData.indicesByteStride)
            WriteIndex(target, Triangles[i], words);
        *MeshData.numIndicesPtr = count;
    }
    if (auto* target = static_cast<u8*>(MeshData.verticesPosBegin))
    {
        const u32 count = std::min(particleCount, MeshData.maxVertices);
        for (u32 i = 0; i < count; ++i, target += MeshData.verticesPosByteStride)
            std::memcpy(target, &Particles[i].Position, sizeof(NxVec3));
        *MeshData.numVerticesPtr = count;
    }
    if (auto* target = static_cast<u8*>(MeshData.verticesNormalBegin))
    {
        const u32 count = std::min(particleCount, MeshData.maxVertices);
        for (u32 i = 0; i < count; ++i, target += MeshData.verticesNormalByteStride)
            std::memcpy(target, &Particles[i].Normal, sizeof(NxVec3));
        *MeshData.numVerticesPtr = count;
    }
    if (auto* target = static_cast<u8*>(MeshData.parentIndicesBegin))
    {
        const u32 count = std::min(particleCount, MeshData.maxParentIndices);
        for (u32 i = 0; i < count; ++i, target += MeshData.parentIndicesByteStride)
            WriteIndex(target, Particles[i].Vertex, words);
        *MeshData.numParentIndicesPtr = count;
    }
    MeshDataOutdated = false;
}

// 82a37298
void Cloth::AddForceAtVertex(const NxVec3& force, u32 vertex, NxForceMode mode)
{
    if (vertex >= Particles.size())
        return;
    ClothParticle& particle = Particles[vertex];
    const NxReal timeStep = GetScene()->TimeStep;
    switch (static_cast<u32>(mode))
    {
    case NX_FORCE:
        particle.Velocity = particle.Velocity + force * particle.InverseMass * timeStep;
        break;
    case NX_IMPULSE:
        particle.Velocity = particle.Velocity + force * particle.InverseMass;
        break;
    case NX_VELOCITY_CHANGE:
        particle.Velocity = particle.Velocity + force;
        break;
    case NX_ACCELERATION:
        particle.Velocity = particle.Velocity + force * timeStep;
        break;
    default:
        break;
    }
    WakeUp(WakeUpCounter);
}
