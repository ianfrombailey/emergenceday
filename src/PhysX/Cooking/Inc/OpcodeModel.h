// opcode: collision models of a mesh and the distance query.
#pragma once

#include "NxFoundation.h"
#include "OpcodeTree.h"

#include <cstdint>

namespace Opcode
{
// row vectors: the translation is the last row.
struct Matrix4x4
{
    NxReal m[4][4];
};

// reorders the triangles of the user along with ours, false when it can not.
using RemapCallback = bool (*)(u32 triangleCount, const u32* order, void* userData);

// both arrays are packed: 12 bytes a triangle, 12 bytes a vertex.
class MeshInterface : public NxAllocated
{
public:
    bool SetPointers(const IndexedTriangle* triangles, const NxVec3* vertices);
    bool IsValid() const { return NbTriangles && NbVertices && Triangles && Vertices; } // 82910fd0
    // triangles with two equal vertex numbers.
    u32 CheckTopology() const;
    // sorts the triangles into the given order.
    bool RemapTriangles(u32 count, const u32* order) const;
    void AddToBounds(NxBounds3& bounds, u32 triangle) const;

    RemapCallback Remap = nullptr;
    void* RemapUser = nullptr;
    u32 NbTriangles = 0;
    u32 NbVertices = 0;
    const IndexedTriangle* Triangles = nullptr;
    const NxVec3* Vertices = nullptr;
};

// a link is a node pointer, or a triangle number * 2 + 1.
struct NoLeafLink
{
    uintptr_t Data;

    bool IsLeaf() const { return Data & 1; }
    u32 Triangle() const { return static_cast<u32>(Data >> 1); }
    template<class Node>
    const Node* Child() const { return reinterpret_cast<const Node*>(Data); }
};

struct AABBNoLeafNode
{
    NxVec3 Center;
    NxVec3 Extents;
    NoLeafLink Positive;
    NoLeafLink Negative;
};

struct AABBQuantizedNoLeafNode
{
    s16 Center[3];
    u16 Extents[3];
    NoLeafLink Positive;
    NoLeafLink Negative;
};

// the trees made for queries. the cooked form has 32 bit links, as on the console.
class OptimizedTree
{
public:
    using WalkCallback = bool (*)(const void* node, void* userData);

    virtual ~OptimizedTree() = default; // 8292c738
    virtual bool Build(const AABBTree& tree) = 0;
    virtual bool Refit(const MeshInterface& mesh) = 0;
    virtual bool Walk(WalkCallback callback, void* userData) const = 0;
    virtual u32 GetSaveSize() const = 0;
    virtual bool Save(bool littleEndian, CustomArray& out) const = 0;
    virtual bool Load(bool littleEndian, CustomArray& in) = 0;
    virtual u32 GetUsedBytes() const = 0;

    u32 NbNodes = 0;
};

class AABBNoLeafTree final : public OptimizedTree
{
public:
    static constexpr u32 NODE_SIZE = 0x20;

    ~AABBNoLeafTree() override;
    bool Build(const AABBTree& tree) override;
    bool Refit(const MeshInterface& mesh) override;
    bool Walk(WalkCallback callback, void* userData) const override;
    u32 GetSaveSize() const override { return NbNodes * NODE_SIZE + 8; } // 8292cfd8
    bool Save(bool littleEndian, CustomArray& out) const override;
    bool Load(bool littleEndian, CustomArray& in) override;
    u32 GetUsedBytes() const override { return NbNodes * NODE_SIZE; } // 8292c948

    AABBNoLeafNode* Nodes = nullptr;
};

class AABBQuantizedNoLeafTree final : public OptimizedTree
{
public:
    static constexpr u32 NODE_SIZE = 0x14;

    ~AABBQuantizedNoLeafTree() override;
    bool Build(const AABBTree& tree) override;
    bool Refit(const MeshInterface&) override { return false; }
    bool Walk(WalkCallback callback, void* userData) const override;
    u32 GetSaveSize() const override { return NbNodes * NODE_SIZE + 0x20; } // 8292db38
    bool Save(bool littleEndian, CustomArray& out) const override;
    bool Load(bool littleEndian, CustomArray& in) override;
    u32 GetUsedBytes() const override { return NbNodes * NODE_SIZE; } // 8292d368

    AABBQuantizedNoLeafNode* Nodes = nullptr;
    NxVec3 CenterCoefficient;
    NxVec3 ExtentsCoefficient;
};

enum ModelFlag
{
    OPC_QUANTIZED = 1,
    OPC_NO_LEAF = 2,
    OPC_SINGLE_NODE = 4,
};

// 82910ae0
struct CreateSettings
{
    MeshInterface* Mesh = nullptr;
    BuildSettings Settings;
    bool NoLeaf = true;
    bool Quantized = true;
    bool KeepOriginal = false;
    bool RemapMesh = false; // lets a hybrid model sort the triangles of the mesh
};

class BaseModel
{
public:
    BaseModel() = default;
    BaseModel(const BaseModel&) = delete;
    BaseModel& operator=(const BaseModel&) = delete;
    virtual ~BaseModel();

    virtual bool Load(const MeshInterface& mesh, CustomArray& in) = 0;
    virtual bool Build(const CreateSettings& create) = 0;
    virtual u32 GetUsedBytes() const = 0;
    virtual bool Refit();
    virtual u32 GetSaveSize() const;
    virtual bool Save(bool littleEndian, CustomArray& out) const;

    bool HasSingleNode() const { return Flags & OPC_SINGLE_NODE; }

    const MeshInterface* Mesh = nullptr;
    u32 Flags = 0;
    AABBTree* Source = nullptr;
    OptimizedTree* Tree = nullptr;

protected:
    virtual bool LoadTree(CustomArray& in);
    bool CreateTree(bool noLeaf, bool quantized);
    void ReleaseBase();
    void ReleaseSource();
};

// one triangle in each leaf.
class Model final : public BaseModel
{
public:
    bool Load(const MeshInterface& mesh, CustomArray& in) override;
    bool Build(const CreateSettings& create) override;
    u32 GetUsedBytes() const override { return Tree ? Tree->GetUsedBytes() : 0; } // 829250b8
};

// a leaf is a run of up to 16 triangles, or of numbers in Indices.
struct LeafTriangles
{
    u32 Data;

    u32 GetNbTriangles() const { return (Data & 15) + 1; }
    u32 GetFirst() const { return Data >> 4; }
};

class HybridModel final : public BaseModel, public NxAllocated
{
public:
    ~HybridModel() override;
    bool Load(const MeshInterface& mesh, CustomArray& in) override;
    bool Build(const CreateSettings& create) override;
    u32 GetUsedBytes() const override;
    bool Refit() override;
    bool Save(bool littleEndian, CustomArray& out) const override;

    u32 NbLeaves = 0;
    LeafTriangles* Leaves = nullptr;
    u32 NbPrimitives = 0;
    u32* Indices = nullptr;

private:
    bool LoadTree(CustomArray& in) override;
    void Release();
    void GetLeafBounds(NxBounds3& bounds, u32 leaf) const;
};

struct DistanceCache
{
    u32 Triangle = 0xffffffff;
};

// finds the triangle nearest to a point.
class DistanceQuery
{
public:
    bool Query(const NxVec3& point, const Model* model, const Matrix4x4* toModel = nullptr, const DistanceCache* cache = nullptr);

    NxReal Distance = 0.0f;
    NxReal U = 0.0f;
    NxReal V = 0.0f;
    u32 Triangle = 0xffffffff;

private:
    void Init(const NxVec3& point, const Matrix4x4* toModel, const DistanceCache* cache);
    void TestTriangle(u32 triangle);
    void Visit(const AABBNoLeafNode* node);
    void Visit(const AABBQuantizedNoLeafNode* node);
    bool Collide(const AABBNoLeafTree& tree, const NxVec3& point, const Matrix4x4* toModel, const DistanceCache* cache);
    bool Collide(const AABBQuantizedNoLeafTree& tree, const NxVec3& point, const Matrix4x4* toModel, const DistanceCache* cache);

    const MeshInterface* Mesh = nullptr;
    NxVec3 CenterCoefficient;
    NxVec3 ExtentsCoefficient;
    NxVec3 Point;
};

// closest receives the point clamped to the box, relative to its center.
NxReal PointBoxSqrDist(const NxVec3& point, const NxVec3& center, const NxVec3& extents, NxVec3* closest);
}
