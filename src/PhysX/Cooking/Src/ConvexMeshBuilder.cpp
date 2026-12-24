#include "ConvexMeshBuilder.h"

#include "BoundingSphere.h"
#include "NxCooking.h"
#include "NxFoundation.h"
#include "VolumeIntegrals.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

namespace
{
constexpr u32 MESH_VERSION = 2;
constexpr u32 MAX_PARTS = 255;
constexpr u32 SUPPORT_MAP_MIN_VERTICES = 32;
constexpr u32 SUPPORT_MAP_SIZE = 16;
constexpr u32 MODEL_RULES = 0x22;
constexpr NxReal EPSILON_SCALE = 1.0f / (1 << 22);
const char* const SOURCE_FILE = NX_SOURCE_FILE("SDKs\\Cooking\\Src\\ConvexMeshBuilder.cpp");

template <class T>
std::vector<T> CopyItems(const void* data, u32 count, u32 stride)
{
    std::vector<T> items(count);
    for (u32 i = 0; i < count; ++i)
        std::memcpy(static_cast<void*>(&items[i]), static_cast<const u8*>(data) + size_t(i) * stride, sizeof(T));
    return items;
}
}

bool ConvexMeshBuilder::LoadFromDesc(const NxConvexMeshDesc& desc)
{
    if (!IsValid(desc))
    {
        NxReportError(NXE_INVALID_PARAMETER, SOURCE_FILE, 0x54, nullptr, "ConvexMesh::loadFromDesc: desc.isValid() failed!");
        return false;
    }
    const bool compute = !desc.triangles || (desc.flags & NX_CF_COMPUTE_CONVEX);
    if (!(compute ? ComputeHull(desc) : LoadHull(desc)))
        return false;
    BuildModel();
    ComputeBounds();
    return CheckLimits();
}

// with 828fd5b0
bool ConvexMeshBuilder::ComputeHull(const NxConvexMeshDesc& desc)
{
    const std::vector<NxVec3> points = CopyItems<NxVec3>(desc.points, desc.numVertices, desc.pointStrideBytes);
    Hull = std::make_unique<CookedHull>();
    if (Hull->FromPoints(points.data(), desc.numVertices))
        return true;
    Hull.reset();
    NxReportError(NXE_INTERNAL_ERROR, SOURCE_FILE, 0x39, nullptr, "createHull: convex hull computation failed!");
    // only the way with triangles in the description says it a second time.
    if (desc.triangles)
        NxReportError(NXE_INTERNAL_ERROR, SOURCE_FILE, 0x1e6, nullptr, "ConvexMesh::computeConvexHull: convex hull creation failed!");
    return false;
}

bool ConvexMeshBuilder::LoadHull(const NxConvexMeshDesc& desc)
{
    const std::vector<NxVec3> points = CopyItems<NxVec3>(desc.points, desc.numVertices, desc.pointStrideBytes);
    const std::vector<HullTriangle> triangles = CopyItems<HullTriangle>(desc.triangles, desc.numTriangles, desc.triangleStrideBytes);
    Hull = std::make_unique<CookedHull>();
    if (Hull->FromTriangles({desc.numVertices, points.data(), desc.numTriangles, triangles.data()}))
        return true;
    Hull.reset();
    NxReportError(NXE_INTERNAL_ERROR, SOURCE_FILE, 0x20a, nullptr, "ConvexMesh::loadConvexHull: convex hull init failed!");
    return false;
}

void ConvexMeshBuilder::BuildModel()
{
    Mesh.NbTriangles = static_cast<u32>(Hull->Triangles.size());
    Mesh.NbVertices = static_cast<u32>(Hull->Vertices.size());
    Mesh.SetPointers(reinterpret_cast<const Opcode::IndexedTriangle*>(Hull->Triangles.data()), Hull->Vertices.data());
    Opcode::CreateSettings create;
    create.Mesh = &Mesh;
    create.Settings.Limit = 1;
    create.Settings.Rules = MODEL_RULES;
    create.NoLeaf = true;
    create.Quantized = !NxGetCookingParams().hintCollisionSpeed;
    Model = std::make_unique<Opcode::HybridModel>();
    if (!Model->Build(create))
        NxReportError(NXE_INTERNAL_ERROR, SOURCE_FILE, 0x18d, nullptr, "Opcode is not OK.");
}

// with 829123b8
void ConvexMeshBuilder::ComputeBounds()
{
    NxVec3 low(FLT_MAX, FLT_MAX, FLT_MAX), high(-FLT_MAX, -FLT_MAX, -FLT_MAX);
    for (const NxVec3& v : Hull->Vertices)
    {
        low = {std::min(low.x, v.x), std::min(low.y, v.y), std::min(low.z, v.z)};
        high = {std::max(high.x, v.x), std::max(high.y, v.y), std::max(high.z, v.z)};
    }
    GeomEpsilon = std::max(std::max(high.x, high.y), high.z) * EPSILON_SCALE;
    Bounds.min = low;
    Bounds.max = high;
    ComputeBoundingSphere(Hull->Vertices.data(), static_cast<u32>(Hull->Vertices.size()), Sphere);
}

bool ConvexMeshBuilder::CheckLimits()
{
    if (!Hull)
        return false;
    if (Hull->Polygons.size() > MAX_PARTS)
    {
        NxReportError(NXE_INTERNAL_ERROR, SOURCE_FILE, 0x242, nullptr, "The hull has more than 255 polygons. This is invalid.");
        return false;
    }
    if (Hull->Vertices.size() > MAX_PARTS)
    {
        NxReportError(NXE_INTERNAL_ERROR, SOURCE_FILE, 0x248, nullptr, "The hull has more than 255 vertices. This is invalid.");
        return false;
    }
    SupportMap.reset();
    if (Hull->Vertices.size() > SUPPORT_MAP_MIN_VERTICES)
        SupportMap = std::make_unique<CookedHull::SupportMap>(Hull->MakeSupportMap(SUPPORT_MAP_SIZE));
    return true;
}

const NxInertiaTensor* ConvexMeshBuilder::ComputeMass()
{
    if (Mass.Mass >= 0.0f)
        return &Mass;
    NxSimpleTriangleMesh mesh;
    mesh.numVertices = static_cast<u32>(Hull->Vertices.size());
    mesh.numTriangles = static_cast<u32>(Hull->Triangles.size());
    mesh.pointStrideBytes = sizeof(NxVec3);
    mesh.triangleStrideBytes = sizeof(HullTriangle);
    mesh.points = Hull->Vertices.data();
    mesh.triangles = Hull->Triangles.data();
    NxIntegrals integrals;
    if (!NxComputeVolumeIntegrals(mesh, 1.0f, integrals))
        return nullptr;

    bool finite = std::isfinite(integrals.COM.x) && std::isfinite(integrals.COM.y) && std::isfinite(integrals.COM.z) && std::isfinite(NxReal(integrals.mass));
    for (u32 row = 0; row < 3; ++row)
        for (u32 column = 0; column < 3; ++column)
        {
            Mass.Tensor.m[row][column] = static_cast<NxReal>(integrals.inertiaTensor[row][column]);
            finite &= std::isfinite(Mass.Tensor.m[row][column]);
        }
    Mass.CenterOfMass = integrals.COM;
    if (!finite)
        return nullptr;
    if (integrals.mass < 0.0)
    {
        NxReportError(NXE_DB_WARNING, SOURCE_FILE, 0x1ca, nullptr,
                      "ConvexMesh: Mesh has a negative volume! Is it open or do (some) faces have reversed winding? (Taking absolute value.)");
        Mass.Tensor = Mass.Tensor * -1.0f;
        integrals.mass = -integrals.mass;
    }
    Mass.Mass = static_cast<NxReal>(integrals.mass);
    return &Mass;
}

bool ConvexMeshBuilder::Save(NxStream& stream, bool uncompressedNormals)
{
    const bool mismatch = NxPlatformMismatch();
    if (!WriteHeader('C', 'V', 'X', 'M', MESH_VERSION, mismatch, stream))
        return false;
    WriteDword(Hull ? 4 : 0, mismatch, stream);
    if (!Hull || !Hull->Save(stream, uncompressedNormals))
        return false;

    // 82916930
    CustomArray model;
    Model->Save(mismatch == NxHostIsBigEndian, model);
    const u32 modelSize = model.GetOffset();
    WriteDword(modelSize, mismatch, stream);
    stream.storeBuffer(model.Collapse(), modelSize);

    WriteFloat(GeomEpsilon, mismatch, stream);
    WriteFloatBuffer(&Sphere.center.x, 3, mismatch, stream);
    WriteFloat(Sphere.radius, mismatch, stream);
    WriteFloatBuffer(&Bounds.min.x, 3, mismatch, stream);
    WriteFloatBuffer(&Bounds.max.x, 3, mismatch, stream);
    if (const NxInertiaTensor* mass = ComputeMass())
    {
        WriteFloat(mass->Mass, mismatch, stream);
        WriteFloatBuffer(&mass->Tensor.m[0][0], 9, mismatch, stream);
        WriteFloatBuffer(&mass->CenterOfMass.x, 3, mismatch, stream);
    }
    else
        WriteFloat(-1.0f, mismatch, stream);
    if (SupportMap)
        CookedHull::SaveSupportMap(*SupportMap, stream);
    return true;
}
