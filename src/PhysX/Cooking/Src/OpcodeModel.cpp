#include "OpcodeModel.h"
#include "NxStream.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <new>

namespace Opcode
{
namespace
{
constexpr char MODEL_FILE[] = "\\Projects\\EpicPhysX\\Epic\\2.5.1_57844\\novodex\\SDKs\\Opcode\\src\\OPC_Model.cpp";
constexpr char MESH_FILE[] = "\\Projects\\EpicPhysX\\Epic\\2.5.1_57844\\novodex\\SDKs\\Opcode\\src\\OPC_MeshInterface.cpp";

const NxBounds3 EMPTY_BOUNDS = {{FLT_MAX, FLT_MAX, FLT_MAX}, {-FLT_MAX, -FLT_MAX, -FLT_MAX}};
constexpr u8 FixQuantized = 1; // 82bb51b8: grows quantized boxes until they hold the real ones

template<class T>
void DeleteIce(T*& object)
{
    if (!object)
        return;
    T* const old = object;
    object = nullptr;
    old->~T();
    GetIceAllocator()->free(old);
}

template<class T>
T* NewIce(u32 type)
{
    void* const memory = GetIceAllocator()->malloc(sizeof(T), type);
    return memory ? new (memory) T : nullptr;
}

// the words of a CustomArray are big endian on every host, so only little endian data is swapped.
// 8292a220
u16 LoadWord(bool littleEndian, CustomArray& in)
{
    const u16 value = in.GetWord();
    return littleEndian ? __builtin_bswap16(value) : value;
}

// 8292a2d8
u32 LoadDword(bool littleEndian, CustomArray& in)
{
    const u32 value = in.GetDword();
    return littleEndian ? __builtin_bswap32(value) : value;
}

// 8292a3b0
f32 LoadFloat(bool littleEndian, CustomArray& in)
{
    const u32 bits = LoadDword(littleEndian, in);
    f32 value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

// 8292a488
void SaveWord(u16 value, bool littleEndian, CustomArray& out) { out.Store(littleEndian ? __builtin_bswap16(value) : value); }

// 8292a528
void SaveDword(u32 value, bool littleEndian, CustomArray& out)
{
    out.Store(static_cast<u32>(littleEndian ? __builtin_bswap32(value) : value));
}

// 8292a5e8
void SaveFloat(f32 value, bool littleEndian, CustomArray& out)
{
    u32 bits;
    std::memcpy(&bits, &value, sizeof(bits));
    SaveDword(bits, littleEndian, out);
}

// 8292a0d8
void SaveChunk(char a, char b, char c, bool littleEndian, CustomArray& out)
{
    out.Store(static_cast<u8>(a)).Store(static_cast<u8>(b)).Store(static_cast<u8>(c)).Store(static_cast<u8>(littleEndian));
}

// 8292a120
bool LoadChunk(char a, char b, char c, bool& littleEndian, CustomArray& in)
{
    const u8 x = in.GetByte();
    const u8 y = in.GetByte();
    const u8 z = in.GetByte();
    littleEndian = in.GetByte() != 0;
    return x == static_cast<u8>(a) && y == static_cast<u8>(b) && z == static_cast<u8>(c);
}

// 8292abc0. the numbers take 1, 2 or 4 bytes, as the largest one needs.
void SaveIndices(u32 maxIndex, u32 count, const u32* indices, CustomArray& out, bool littleEndian)
{
    for (u32 i = 0; i < count; ++i)
    {
        if (maxIndex <= 0xff)
            out.Store(static_cast<u8>(indices[i]));
        else if (maxIndex <= 0xffff)
            SaveWord(static_cast<u16>(indices[i]), littleEndian, out);
        else
            SaveDword(indices[i], littleEndian, out);
    }
}

// 8292acd8
void LoadIndices(u32 maxIndex, u32 count, u32* indices, CustomArray& in, bool littleEndian)
{
    for (u32 i = 0; i < count; ++i)
    {
        if (maxIndex <= 0xff)
            indices[i] = in.GetByte();
        else if (maxIndex <= 0xffff)
            indices[i] = LoadWord(littleEndian, in);
        else
            indices[i] = LoadDword(littleEndian, in);
    }
}

void SetBox(AABBNoLeafNode& node, const NxBounds3& box)
{
    node.Center = GetBoundsCenter(box);
    node.Extents = GetBoundsExtents(box);
}

// refits from the last node to the first: children always come later in the array.
template<class LeafBounds>
void RefitNodes(AABBNoLeafNode* nodes, u32 count, const LeafBounds& leafBounds)
{
    const auto getBox = [&](const NoLeafLink& link) {
        NxBounds3 box = EMPTY_BOUNDS;
        if (link.IsLeaf())
            leafBounds(box, link.Triangle());
        else
        {
            const AABBNoLeafNode* child = link.Child<AABBNoLeafNode>();
            box = {child->Center - child->Extents, child->Center + child->Extents};
        }
        return box;
    };
    while (count--)
    {
        NxBounds3 box = getBox(nodes[count].Positive);
        AddBounds(box, getBox(nodes[count].Negative));
        SetBox(nodes[count], box);
    }
}

// 8292c7a8
void BuildNoLeaf(AABBNoLeafNode* nodes, u32 id, u32& next, const AABBTreeNode& source)
{
    AABBNoLeafNode& node = nodes[id];
    SetBox(node, source.Bounds);
    const auto link = [&](const AABBTreeNode& child) -> NoLeafLink {
        if (child.IsLeaf())
            return {static_cast<uintptr_t>(child.Primitives[0]) * 2 + 1};
        const u32 childId = next++;
        BuildNoLeaf(nodes, childId, next, child);
        return {reinterpret_cast<uintptr_t>(nodes + childId)};
    };
    node.Positive = link(source.GetPositive());
    node.Negative = link(source.GetNegative());
}

// 8292cf60, 8292dac0
template<class Node>
void WalkNodes(const Node* node, OptimizedTree::WalkCallback callback, void* userData)
{
    while (node && callback(node, userData))
    {
        if (!node->Positive.IsLeaf())
            WalkNodes(node->Positive.template Child<Node>(), callback, userData);
        if (node->Negative.IsLeaf())
            return;
        node = node->Negative.template Child<Node>();
    }
}

bool IsComplete(const AABBTree& tree) { return tree.GetNbNodes() == tree.NbPrimitives * 2 - 1; }

struct LeafData
{
    u32 NbLeaves;
    LeafTriangles* Leaves;
    NxBounds3* Boxes;
    const u32* Base;
};

// 8290f5c8
bool CountLeaf(const AABBTreeNode& node, u32, void* userData)
{
    if (node.IsLeaf())
        ++*static_cast<u32*>(userData);
    return true;
}

// 8290f5f8
bool SetLeafData(const AABBTreeNode& node, u32, void* userData)
{
    if (!node.IsLeaf())
        return true;
    LeafData& data = *static_cast<LeafData*>(userData);
    data.Boxes[data.NbLeaves] = node.Bounds;
    const u32 first = static_cast<u32>(node.Primitives - data.Base);
    data.Leaves[data.NbLeaves].Data = ((node.NbPrimitives - 1) & 15) | first << 4;
    ++data.NbLeaves;
    return true;
}
}

// 829110a0
bool MeshInterface::SetPointers(const IndexedTriangle* triangles, const NxVec3* vertices)
{
    if (!triangles || !vertices)
        return IceError("MeshInterface::SetPointers: pointer is null", MESH_FILE, 0xe7);
    Triangles = triangles;
    Vertices = vertices;
    return true;
}

// 82911010
u32 MeshInterface::CheckTopology() const
{
    u32 degenerate = 0;
    for (u32 i = 0; i < NbTriangles; ++i)
    {
        const u32* v = Triangles[i].Vertex;
        if (v[0] == v[1] || v[1] == v[2] || v[2] == v[0])
            ++degenerate;
    }
    return degenerate;
}

// 829110e8
bool MeshInterface::RemapTriangles(u32 count, const u32* order) const
{
    if (!count || !order || count != NbTriangles)
        return false;
    // false from the callback says that it has sorted the triangles itself.
    if (Remap && !Remap(count, order, RemapUser))
        return true;
    IndexedTriangle* old = IceNewArray<IndexedTriangle>(count, 1);
    if (!old)
        return false;
    std::copy_n(Triangles, count, old);
    // the interface only promises to read them, but this is the cooked copy.
    IndexedTriangle* triangles = const_cast<IndexedTriangle*>(Triangles);
    for (u32 i = 0; i < count; ++i)
        triangles[i] = old[order[i]];
    IceDeleteArray(old);
    return true;
}

void MeshInterface::AddToBounds(NxBounds3& bounds, u32 triangle) const
{
    for (const u32 index : Triangles[triangle].Vertex)
        AddBounds(bounds, {Vertices[index], Vertices[index]});
}

// 8292e060
AABBNoLeafTree::~AABBNoLeafTree() { IceDeleteArray(Nodes); }

// 8292c960
bool AABBNoLeafTree::Build(const AABBTree& tree)
{
    if (!IsComplete(tree))
        return false;
    if (NbNodes != tree.NbPrimitives - 1)
    {
        NbNodes = tree.NbPrimitives - 1;
        IceDeleteArray(Nodes);
        Nodes = IceNewArray<AABBNoLeafNode>(NbNodes, 0x1f);
        if (!Nodes)
            return false;
    }
    u32 next = 1;
    BuildNoLeaf(Nodes, 0, next, tree);
    return true;
}

// 8292cae8
bool AABBNoLeafTree::Refit(const MeshInterface& mesh)
{
    RefitNodes(Nodes, NbNodes, [&mesh](NxBounds3& box, u32 triangle) { mesh.AddToBounds(box, triangle); });
    return true;
}

// 8292e108
bool AABBNoLeafTree::Walk(WalkCallback callback, void* userData) const
{
    if (!callback)
        return false;
    WalkNodes(Nodes, callback, userData);
    return true;
}

// 8292e2a8. the console writes its node pointers and their base address. we write offsets and the base 0.
bool AABBNoLeafTree::Save(bool littleEndian, CustomArray& out) const
{
    SaveDword(NbNodes, littleEndian, out);
    SaveDword(0, littleEndian, out);
    const auto saveLink = [&](const NoLeafLink& link) {
        SaveDword(link.IsLeaf() ? static_cast<u32>(link.Data)
                                : static_cast<u32>(link.Child<AABBNoLeafNode>() - Nodes) * NODE_SIZE,
                  littleEndian, out);
    };
    for (u32 i = 0; i < NbNodes; ++i)
    {
        const AABBNoLeafNode& node = Nodes[i];
        for (const NxVec3* v : {&node.Center, &node.Extents})
        {
            SaveFloat(v->x, littleEndian, out);
            SaveFloat(v->y, littleEndian, out);
            SaveFloat(v->z, littleEndian, out);
        }
        saveLink(node.Positive);
        saveLink(node.Negative);
    }
    return true;
}

// 8292cff0
bool AABBNoLeafTree::Load(bool littleEndian, CustomArray& in)
{
    NbNodes = LoadDword(littleEndian, in);
    IceDeleteArray(Nodes);
    Nodes = IceNewArray<AABBNoLeafNode>(NbNodes, 0x1f);
    if (!Nodes)
        return false;
    const u32 base = LoadDword(littleEndian, in);
    const auto loadLink = [&]() -> NoLeafLink {
        const u32 link = LoadDword(littleEndian, in);
        return {link & 1 ? link : reinterpret_cast<uintptr_t>(Nodes + (link - base) / NODE_SIZE)};
    };
    for (u32 i = 0; i < NbNodes; ++i)
    {
        AABBNoLeafNode& node = Nodes[i];
        for (NxVec3* v : {&node.Center, &node.Extents})
        {
            v->x = LoadFloat(littleEndian, in);
            v->y = LoadFloat(littleEndian, in);
            v->z = LoadFloat(littleEndian, in);
        }
        node.Positive = loadLink();
        node.Negative = loadLink();
    }
    return true;
}

// 8292e158
AABBQuantizedNoLeafTree::~AABBQuantizedNoLeafTree() { IceDeleteArray(Nodes); }

// 8292d388
bool AABBQuantizedNoLeafTree::Build(const AABBTree& tree)
{
    if (!IsComplete(tree))
        return false;
    NbNodes = tree.NbPrimitives - 1;
    IceDeleteArray(Nodes);
    AABBNoLeafNode* nodes = IceNewArray<AABBNoLeafNode>(NbNodes, 0x1f);
    if (!nodes)
        return false;
    u32 next = 1;
    BuildNoLeaf(nodes, 0, next, tree);
    Nodes = IceNewArray<AABBQuantizedNoLeafNode>(NbNodes, 0x26);
    if (!Nodes)
    {
        IceDeleteArray(nodes);
        return false;
    }

    NxReal centerMax[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    NxReal extentsMax[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    for (u32 i = 0; i < NbNodes; ++i)
    {
        for (u32 axis = 0; axis < 3; ++axis)
        {
            centerMax[axis] = std::max(centerMax[axis], std::fabs((&nodes[i].Center.x)[axis]));
            extentsMax[axis] = std::max(extentsMax[axis], std::fabs((&nodes[i].Extents.x)[axis]));
        }
    }
    const NxReal extentsRange = static_cast<NxReal>((1u << (FixQuantized ? 15 : 16)) - 1);
    NxReal centerScale[3], extentsScale[3];
    NxReal* const centerCoefficient = &CenterCoefficient.x;
    NxReal* const extentsCoefficient = &ExtentsCoefficient.x;
    for (u32 axis = 0; axis < 3; ++axis)
    {
        centerScale[axis] = centerMax[axis] != 0.0f ? 32767.0f / centerMax[axis] : 0.0f;
        extentsScale[axis] = extentsMax[axis] != 0.0f ? extentsRange / extentsMax[axis] : 0.0f;
        centerCoefficient[axis] = centerScale[axis] != 0.0f ? 1.0f / centerScale[axis] : 0.0f;
        extentsCoefficient[axis] = extentsScale[axis] != 0.0f ? 1.0f / extentsScale[axis] : 0.0f;
    }

    const auto link = [&](const NoLeafLink& old) -> NoLeafLink {
        if (old.IsLeaf())
            return old;
        return {reinterpret_cast<uintptr_t>(Nodes + (old.Child<AABBNoLeafNode>() - nodes))};
    };
    for (u32 i = 0; i < NbNodes; ++i)
    {
        AABBQuantizedNoLeafNode& node = Nodes[i];
        const NxReal* center = &nodes[i].Center.x;
        const NxReal* extents = &nodes[i].Extents.x;
        for (u32 axis = 0; axis < 3; ++axis)
        {
            node.Center[axis] = static_cast<s16>(static_cast<s32>(center[axis] * centerScale[axis]));
            node.Extents[axis] = static_cast<u16>(static_cast<s64>(extents[axis] * extentsScale[axis]));
        }
        for (u32 axis = 0; FixQuantized && axis < 3; ++axis)
        {
            const NxReal max = center[axis] + extents[axis];
            const NxReal min = center[axis] - extents[axis];
            const NxReal quantized = static_cast<NxReal>(node.Center[axis]) * centerCoefficient[axis];
            bool grow = true;
            while (grow)
            {
                const NxReal reach = static_cast<NxReal>(node.Extents[axis]) * extentsCoefficient[axis];
                if (reach + quantized < max || quantized - reach > min)
                    ++node.Extents[axis];
                else
                    grow = false;
                // a flat box that fits with 0 also gets the full range, as on the console.
                if (node.Extents[axis] == 0)
                {
                    node.Extents[axis] = 0xffff;
                    grow = false;
                }
            }
        }
        node.Positive = link(nodes[i].Positive);
        node.Negative = link(nodes[i].Negative);
    }
    IceDeleteArray(nodes);
    return true;
}

// 8292e200
bool AABBQuantizedNoLeafTree::Walk(WalkCallback callback, void* userData) const
{
    if (!callback)
        return false;
    WalkNodes(Nodes, callback, userData);
    return true;
}

// 8292db50. links are saved as 20 * the number of the node.
bool AABBQuantizedNoLeafTree::Save(bool littleEndian, CustomArray& out) const
{
    SaveDword(NbNodes, littleEndian, out);
    const auto saveLink = [&](const NoLeafLink& link) {
        SaveDword(link.IsLeaf() ? static_cast<u32>(link.Data)
                                : static_cast<u32>(link.Child<AABBQuantizedNoLeafNode>() - Nodes) * NODE_SIZE,
                  littleEndian, out);
    };
    for (u32 i = 0; i < NbNodes; ++i)
    {
        const AABBQuantizedNoLeafNode& node = Nodes[i];
        for (const s16 value : node.Center)
            SaveWord(static_cast<u16>(value), littleEndian, out);
        for (const u16 value : node.Extents)
            SaveWord(value, littleEndian, out);
        saveLink(node.Positive);
        saveLink(node.Negative);
    }
    for (const NxVec3* v : {&CenterCoefficient, &ExtentsCoefficient})
    {
        SaveFloat(v->x, littleEndian, out);
        SaveFloat(v->y, littleEndian, out);
        SaveFloat(v->z, littleEndian, out);
    }
    return true;
}

// 8292dd18
bool AABBQuantizedNoLeafTree::Load(bool littleEndian, CustomArray& in)
{
    NbNodes = LoadDword(littleEndian, in);
    IceDeleteArray(Nodes);
    Nodes = IceNewArray<AABBQuantizedNoLeafNode>(NbNodes, 0x26);
    if (!Nodes)
        return false;
    const auto loadLink = [&]() -> NoLeafLink {
        const u32 link = LoadDword(littleEndian, in);
        return {link & 1 ? link : reinterpret_cast<uintptr_t>(Nodes + link / NODE_SIZE)};
    };
    for (u32 i = 0; i < NbNodes; ++i)
    {
        AABBQuantizedNoLeafNode& node = Nodes[i];
        for (s16& value : node.Center)
            value = static_cast<s16>(LoadWord(littleEndian, in));
        for (u16& value : node.Extents)
            value = LoadWord(littleEndian, in);
        node.Positive = loadLink();
        node.Negative = loadLink();
    }
    for (NxVec3* v : {&CenterCoefficient, &ExtentsCoefficient})
    {
        v->x = LoadFloat(littleEndian, in);
        v->y = LoadFloat(littleEndian, in);
        v->z = LoadFloat(littleEndian, in);
    }
    return true;
}

// 82910f30
BaseModel::~BaseModel() { ReleaseBase(); }

// 82910dd8
void BaseModel::ReleaseBase()
{
    ReleaseSource();
    DeleteIce(Tree);
}

void BaseModel::ReleaseSource() { DeleteIce(Source); }

// 82910b68
bool BaseModel::CreateTree(bool noLeaf, bool quantized)
{
    DeleteIce(Tree);
    Flags = noLeaf ? Flags | OPC_NO_LEAF : Flags & ~OPC_NO_LEAF;
    Flags = quantized ? Flags | OPC_QUANTIZED : Flags & ~OPC_QUANTIZED;
    // this version has no trees with leaf nodes.
    if (!noLeaf)
        return false;
    if (quantized)
        Tree = NewIce<AABBQuantizedNoLeafTree>(0x1b);
    else
        Tree = NewIce<AABBNoLeafTree>(0x19);
    return Tree != nullptr;
}

// 82910cf0
bool BaseModel::Refit() { return Tree->Refit(*Mesh); }

// 82910d10
u32 BaseModel::GetSaveSize() const { return Tree ? Tree->GetSaveSize() : 0; }

// 82910d38
bool BaseModel::Save(bool littleEndian, CustomArray& out) const
{
    SaveChunk('O', 'P', 'C', littleEndian, out);
    SaveDword(0, littleEndian, out); // version
    SaveDword(Flags, littleEndian, out);
    if (Tree)
        return Tree->Save(littleEndian, out);
    return HasSingleNode();
}

// 82910e48
bool BaseModel::LoadTree(CustomArray& in)
{
    ReleaseBase();
    bool littleEndian;
    if (!LoadChunk('O', 'P', 'C', littleEndian, in))
        return false;
    LoadDword(littleEndian, in); // version
    Flags = LoadDword(littleEndian, in);
    if (HasSingleNode())
        return true;
    if (!CreateTree(Flags & OPC_NO_LEAF, Flags & OPC_QUANTIZED))
        return false;
    return Tree->Load(littleEndian, in);
}

// 82925050
bool Model::Load(const MeshInterface& mesh, CustomArray& in)
{
    if (!mesh.IsValid())
        return false;
    ReleaseBase();
    Mesh = &mesh;
    return LoadTree(in);
}

// 82925168
bool Model::Build(const CreateSettings& create)
{
    if (!create.Mesh || !create.Mesh->IsValid())
        return false;
    if (create.Settings.Limit != 1)
        return IceError("OPCODE WARNING: supports complete trees only! Use mLimit = 1.\n", MODEL_FILE, 0x92);
    create.Mesh->CheckTopology();
    ReleaseBase();
    Mesh = create.Mesh;
    if (Mesh->NbTriangles == 1)
    {
        Flags |= OPC_SINGLE_NODE;
        return true;
    }
    Source = NewIce<AABBTree>(0x18);
    if (!Source)
        return false;
    AABBTreeOfTrianglesBuilder builder;
    builder.Mesh = Mesh;
    builder.Settings = create.Settings;
    builder.NbPrimitives = Mesh->NbTriangles;
    if (!Source->Build(builder) || !CreateTree(create.NoLeaf, create.Quantized) || !Tree->Build(*Source))
        return false;
    if (!create.KeepOriginal)
        ReleaseSource();
    return true;
}

// 82910a08
HybridModel::~HybridModel() { Release(); }

// 82910368
void HybridModel::Release()
{
    ReleaseBase();
    IceDeleteArray(Indices);
    IceDeleteArray(Leaves);
    NbLeaves = 0;
    NbPrimitives = 0;
}

// 82910998
bool HybridModel::Load(const MeshInterface& mesh, CustomArray& in)
{
    if (!mesh.IsValid())
        return false;
    Release();
    Mesh = &mesh;
    return LoadTree(in);
}

// 82910400. the first tree finds the leaves, the second one is a complete tree over the boxes of the leaves.
bool HybridModel::Build(const CreateSettings& create)
{
    constexpr u32 LEAF_LIMIT = 8;
    if (!create.Mesh || !create.Mesh->IsValid())
        return false;
    create.Mesh->CheckTopology();
    Release();
    Mesh = create.Mesh;
    Source = NewIce<AABBTree>(0x18);
    if (!Source)
        return false;

    const auto build = [&] {
        AABBTreeOfTrianglesBuilder builder;
        builder.Mesh = Mesh;
        builder.Settings = create.Settings;
        builder.Settings.Limit = LEAF_LIMIT;
        builder.NbPrimitives = Mesh->NbTriangles;
        if (!Source->Build(builder))
            return false;
        Source->Walk(CountLeaf, &NbLeaves);
        if (NbLeaves == 1)
        {
            Flags |= OPC_SINGLE_NODE;
            return true;
        }

        LeafData data = {};
        data.Boxes = IceNewArray<NxBounds3>(NbLeaves, 1);
        Leaves = IceNewArray<LeafTriangles>(NbLeaves, 0x27);
        AABBTree* leafTree = nullptr;
        bool result = false;
        if (data.Boxes && Leaves)
        {
            data.Leaves = Leaves;
            data.Base = Source->GetIndices();
            Source->Walk(SetLeafData, &data);
            // a sorted mesh needs no list of numbers.
            if (!create.RemapMesh || !Mesh->RemapTriangles(Source->NbPrimitives, Source->GetIndices()))
            {
                NbPrimitives = Source->NbPrimitives;
                Indices = IceNewArray<u32>(NbPrimitives, 0x3e);
                std::copy_n(Source->GetIndices(), NbPrimitives, Indices);
            }
            leafTree = NewIce<AABBTree>(0x18);
        }
        if (leafTree)
        {
            AABBTreeOfAABBsBuilder leafBuilder;
            leafBuilder.Settings = create.Settings;
            leafBuilder.Settings.Limit = 1;
            leafBuilder.NbPrimitives = data.NbLeaves;
            leafBuilder.Boxes = data.Boxes;
            result = leafTree->Build(leafBuilder) && CreateTree(create.NoLeaf, create.Quantized) && Tree->Build(*leafTree);
            DeleteIce(leafTree);
        }
        IceDeleteArray(data.Boxes);
        return result;
    };
    const bool result = build();
    if (!create.KeepOriginal)
        ReleaseSource();
    return result;
}

// 8290fa10
u32 HybridModel::GetUsedBytes() const
{
    u32 size = Tree ? Tree->GetUsedBytes() : 0;
    if (Indices)
        size += NbPrimitives * sizeof(u32);
    if (Leaves)
        size += NbLeaves * sizeof(u32);
    return size;
}

void HybridModel::GetLeafBounds(NxBounds3& bounds, u32 leaf) const
{
    const LeafTriangles data = Leaves[leaf];
    for (u32 i = 0; i < data.GetNbTriangles(); ++i)
        Mesh->AddToBounds(bounds, Indices ? Indices[data.GetFirst() + i] : data.GetFirst() + i);
}

// 8290fa90
bool HybridModel::Refit()
{
    if (!Mesh || !Tree || (Flags & OPC_QUANTIZED) || !(Flags & OPC_NO_LEAF))
        return false;
    RefitNodes(static_cast<AABBNoLeafTree*>(Tree)->Nodes, Tree->NbNodes,
               [this](NxBounds3& box, u32 leaf) { GetLeafBounds(box, leaf); });
    return true;
}

// 8290f698
bool HybridModel::Save(bool littleEndian, CustomArray& out) const
{
    if (!BaseModel::Save(littleEndian, out))
        return false;
    SaveChunk('H', 'B', 'M', littleEndian, out);
    SaveDword(0, littleEndian, out); // version
    const auto saveArray = [&](const u32* values, u32 count) {
        const u32 maxIndex = ComputeMaxIndex(values, count);
        SaveDword(maxIndex, littleEndian, out);
        SaveIndices(maxIndex, count, values, out, littleEndian);
    };
    SaveDword(NbLeaves, littleEndian, out);
    if (NbLeaves > 1)
        saveArray(&Leaves->Data, NbLeaves);
    SaveDword(NbPrimitives, littleEndian, out);
    if (NbPrimitives)
        saveArray(Indices, NbPrimitives);
    return true;
}

// 8290f7b0
bool HybridModel::LoadTree(CustomArray& in)
{
    if (!BaseModel::LoadTree(in))
        return false;
    IceDeleteArray(Indices);
    IceDeleteArray(Leaves);
    NbLeaves = 0;
    NbPrimitives = 0;
    bool littleEndian;
    if (!LoadChunk('H', 'B', 'M', littleEndian, in))
        return false;
    LoadDword(littleEndian, in); // version
    NbLeaves = LoadDword(littleEndian, in);
    if (NbLeaves > 1)
    {
        Leaves = IceNewArray<LeafTriangles>(NbLeaves, 0x27);
        if (!Leaves)
            return false;
        const u32 maxIndex = LoadDword(littleEndian, in);
        LoadIndices(maxIndex, NbLeaves, &Leaves->Data, in, littleEndian);
    }
    NbPrimitives = LoadDword(littleEndian, in);
    if (NbPrimitives)
    {
        Indices = IceNewArray<u32>(NbPrimitives, 0x3e);
        if (!Indices)
            return false;
        const u32 maxIndex = LoadDword(littleEndian, in);
        LoadIndices(maxIndex, NbPrimitives, Indices, in, littleEndian);
    }
    return true;
}
}
