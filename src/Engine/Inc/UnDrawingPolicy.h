// how a mesh is drawn in a pass: its vertices, its material and the shaders for both. meshes that never change are kept in lists by policy.
#pragma once

#include "PortCensus.h"

#include <algorithm>
#include <memory>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "UnBitArray.h"
#include "UnLightMap.h"
#include "UnShaderMesh.h"
#include "UnShaderShadow.h"

struct FStaticMesh;

// the place of a mesh in a draw list
class FDrawListElementLink {
public:
    INT NumRefs = 0; // 0x04

    virtual ~FDrawListElementLink() = default; // 82502dd8
    virtual void Remove() = 0;                 // 0x04

    void AddRef() { NumRefs++; }
    void Release()
    {
        if (--NumRefs == 0)
            delete this;
    }
};

// a mesh that stays in the scene as it is
struct FStaticMesh : FMeshElement {
    FLOAT MinDrawDistanceSquared;                              // 0x100
    FLOAT MaxDrawDistanceSquared;                              // 0x104
    const FPrimitiveSceneInfo* PrimitiveSceneInfo;             // 0x108
    INT HitProxyId;                                            // 0x10c
    INT Id;                                                    // 0x110, in the scene
    TArray<TRefCountPtr<FDrawListElementLink>> DrawListLinks; // 0x114
#if defined(__vita__)
    INT SeenCopy = -1; // its place among the meshes with a baked triangle list (UnLevelBake.cpp)
#endif

    FStaticMesh(const FMeshElement& mesh, FLOAT minDrawDistance, FLOAT maxDrawDistance, const FPrimitiveSceneInfo* primitive, INT hitProxyId);
    ~FStaticMesh(); // 825c3dc0
    FStaticMesh(const FStaticMesh&) = delete;
    FStaticMesh& operator=(const FStaticMesh&) = delete;

    void LinkDrawList(FDrawListElementLink* link);   // 825c3c58
    void UnlinkDrawList(FDrawListElementLink* link); // 825c3d10
};

const FMaterialInstance* GetDefaultMaterialInstance(); // in UnDrawingPolicyDepth.cpp

// what the passes have in common
struct FMeshDrawingPolicy {
    const FVertexFactory* VertexFactory;       // 0x00
    const FMaterialInstance* MaterialInstance; // 0x04
    UBOOL bIsTwoSided;                         // 0x08, the top bit

    FMeshDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance); // 825c3e90
    void SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const; // 825c3ef8
    void DrawMesh(FCommandContextRHI* context, const FMeshElement& mesh) const; // 825c3f88

protected:
    // the shaders of the material for the vertices, by type
    const FShaderMap& GetShaders() const;
    // 825d1988: a stride of a dynamic mesh takes the place of the one of the first stream
    FBoundShaderStateRHIRef CreateState(FShader* vertexShader, FShader* pixelShader, DWORD dynamicStride) const;
    // 82519290: the matrices of the mesh and what the material needs for them
    void SetMeshShaders(FCommandContextRHI* context, FMeshVertexShader* vertexShader, FMeshPixelShader* pixelShader, const FMeshElement& mesh, UBOOL bBackFace) const;
};
// the stride of vertices that are copied for the call
inline DWORD GetDynamicStride(const FMeshElement& mesh) { return mesh.UseDynamicData && mesh.DynamicVertexData ? mesh.DynamicVertexStride : 0; }

// 82514730
inline DWORD GetPolicyHash(const FMeshDrawingPolicy& policy) { return static_cast<DWORD>(reinterpret_cast<size_t>(policy.VertexFactory) >> 4); }

template <class T>
INT CompareAddresses(const T* a, const T* b) { return std::less<const T*>()(a, b) ? -1 : std::less<const T*>()(b, a) ? 1 : 0; }

#if defined(__vita__)
// the registers a placed mesh sets for its draw, kept from the first one: later draws write them from one piece of memory, where
// they were worked out from the mesh, its light map and the shaders' parameters. a mesh that moves gets a new element.
// EDAY_MESH_REGISTERS_NEW=1: worked out for every draw
struct FKeptMeshRegisters {
    FKeptMeshRegisters() = default;
    FKeptMeshRegisters(FKeptMeshRegisters&& other) noexcept { *this = std::move(other); }
    FKeptMeshRegisters& operator=(FKeptMeshRegisters&& other) noexcept
    {
        std::swap(Registers, other.Registers);
        std::swap(NumVertex, other.NumVertex);
        std::swap(NumPixel, other.NumPixel);
        std::swap(Sky, other.Sky);
        return *this;
    }
    ~FKeptMeshRegisters();
    bool IsFor(const FPrimitiveSceneInfo* primitive) const;
    void Set(FCommandContextRHI* context) const;
    // a context with nothing in it to be set up as for the draw, null when none are to be kept. each recorder has its own
    FCommandContextRHI* Begin(INT recorder);
    void End(const FPrimitiveSceneInfo* primitive, INT recorder);

private:
    struct FRegister {
        FLOAT Value[4];
        INT Place;
    };
    FRegister* Registers = nullptr;
    WORD NumVertex = 0, NumPixel = 0;
    FLOAT Sky[8] = {};
};
template <class Policy, class = void>
struct KeepsMeshRegisters : std::false_type {};
template <class Policy>
struct KeepsMeshRegisters<Policy, std::enable_if_t<Policy::bKeepsMeshRegisters>> : std::true_type {};
#endif

// what all policies are sorted by first
template <class Policy>
INT ComparePolicies(const Policy& a, const Policy& b)
{
    if (const INT order = CompareAddresses(a.VertexShader, b.VertexShader))
        return order;
    if (const INT order = CompareAddresses(a.PixelShader, b.PixelShader))
        return order;
    if (const INT order = CompareAddresses(a.VertexFactory, b.VertexFactory))
        return order;
    return CompareAddresses(a.MaterialInstance, b.MaterialInstance);
}
template <class Policy>
bool IsSamePolicy(const Policy& a, const Policy& b)
{
    return a.VertexFactory == b.VertexFactory && a.MaterialInstance == b.MaterialInstance && a.VertexShader == b.VertexShader && a.PixelShader == b.PixelShader;
}
// for the policies that keep nothing for a mesh
struct FNoElementData {};

template <class LightPolicy, class ShadowPolicy>
struct TMeshLightingDrawingPolicy : FMeshDrawingPolicy {
    using FVertexShaderType = TLightVertexShader<LightPolicy, ShadowPolicy>;
    using FPixelShaderType = TLightPixelShader<LightPolicy, ShadowPolicy>;
    // what differs between the meshes: where they are in the shadow texture
    struct ElementDataType {
        FVector2D ShadowCoordinateScale; // 0x00
        FVector2D ShadowCoordinateBias;  // 0x08
    };

    FVertexShaderType* VertexShader;    // 0x0c
    FPixelShaderType* PixelShader;      // 0x10
    const FLightSceneInfo* Light;       // 0x14
    const void* Shadow = nullptr;       // 0x18, the UTexture2D or the FVertexBuffer with the baked shadow

    TMeshLightingDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance, const FLightSceneInfo* light, const FLightInteraction& interaction);
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const;
    void SetMeshRenderState(FCommandContextRHI* context, const FSceneView& view, const FPrimitiveSceneInfo* primitive, const FMeshElement& mesh, UBOOL bBackFace, const ElementDataType& elementData) const;
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const;

    bool operator==(const TMeshLightingDrawingPolicy& other) const
    {
        return VertexFactory == other.VertexFactory && MaterialInstance == other.MaterialInstance && VertexShader == other.VertexShader &&
               PixelShader == other.PixelShader && Light == other.Light && Shadow == other.Shadow;
    }
    // the order of drawing, below zero when the first is drawn first
    static INT Compare(const TMeshLightingDrawingPolicy& a, const TMeshLightingDrawingPolicy& b);
};

// meshes with the same policy follow each other, the shaders and textures are set once for them
template <class Policy>
class TStaticMeshDrawList {
public:
    using ElementDataType = typename Policy::ElementDataType;

    void AddMesh(FStaticMesh* mesh, const ElementDataType& elementData, const Policy& policy);
    // the map has a bit for each mesh of the scene. returns 1 when something was drawn.
    UBOOL DrawVisible(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap) const
    {
        return DrawPolicies(context, view, visibilityMap, 0, OrderedPolicies.Num());
    }
    // the same for the policies from first to before end, in the order of drawing
    UBOOL DrawPolicies(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap, INT first, INT end) const;
    INT NumPolicies() const { return OrderedPolicies.Num(); }
#if defined(__vita__)
    // how many meshes a policy drew the last time
    INT NumLastDrawn(INT policy) const { return OrderedPolicies(policy)->LastDrawn; }
#endif
    // every mesh whose range of distances has the view in it
    void DrawAll(FCommandContextRHI* context, const FSceneView& view) const;
    INT NumMeshes() const
    {
        INT count = 0;
        for (INT i = 0; i < OrderedPolicies.Num(); i++)
            count += OrderedPolicies(i)->Elements.Num() - OrderedPolicies(i)->FreeElements.Num();
        return count;
    }

private:
    struct FElement {
        INT MeshId = -1;                         // 0x00
        FStaticMesh* Mesh = nullptr;             // 0x04
        TRefCountPtr<FDrawListElementLink> Link; // 0x08
        ElementDataType ElementData{};           // 0x0c

        // the list can go before the meshes, with its light
        ~FElement()
        {
            if (Mesh)
                Mesh->UnlinkDrawList(Link);
        }
    };
    struct FPolicyLink {
#if defined(__vita__)
        mutable std::vector<FKeptMeshRegisters> Kept; // two for each of Elements, front and back
        mutable INT LastDrawn = 0;
        void ForgetKept(INT index)
        {
            for (size_t at = static_cast<size_t>(index) * 2; at < Kept.size() && at < static_cast<size_t>(index) * 2 + 2; at++)
                Kept[at] = FKeptMeshRegisters();
        }
#endif
        TStaticMeshDrawList* List;                // 0x00
        Policy DrawingPolicy;                     // 0x04
        TArray<FElement> Elements;                // 0x20
        TArray<INT> FreeElements;                 // 0x2c
        FBitArray UsedElements;                   // 0x38
        FBoundShaderStateRHIRef BoundShaderState; // 0x44
        TArray<INT> MeshIds;                      // of Elements, -1 for a free one: what is gone through to find the visible ones

        FPolicyLink(TStaticMeshDrawList* list, const Policy& policy) : List(list), DrawingPolicy(policy), BoundShaderState(policy.CreateBoundShaderState(0)) {}
    };
    class FElementLink final : public FDrawListElementLink {
    public:
        FElementLink(FPolicyLink* policyLink, INT index) : PolicyLink(policyLink), ElementIndex(index) {}
        void Remove() override;

    private:
        FPolicyLink* PolicyLink; // 0x08
        INT ElementIndex;        // 0x0c
    };
    struct FHash {
        size_t operator()(const Policy& policy) const { return GetPolicyHash(policy); }
    };

    TArray<FPolicyLink*> OrderedPolicies;                                        // 0x00
    std::unordered_map<Policy, std::unique_ptr<FPolicyLink>, FHash> PolicyLinks; // 0x0c
};

template <class Policy>
void TStaticMeshDrawList<Policy>::AddMesh(FStaticMesh* mesh, const ElementDataType& elementData, const Policy& policy)
{
    std::unique_ptr<FPolicyLink>& entry = PolicyLinks[policy];
    if (!entry) {
        entry = std::make_unique<FPolicyLink>(this, policy);
        // the search leaves the last entry out, a new one can come in front of it out of order
        INT index = 0, min = 0, max = OrderedPolicies.Num() - 1;
        while (min < max) {
            const INT middle = (min + max) / 2;
            const INT order = Policy::Compare(OrderedPolicies(middle)->DrawingPolicy, policy);
            if (order == 0) {
                index = middle;
                break;
            }
            if (order < 0)
                min = middle + 1;
            else
                max = middle;
            index = min;
        }
        OrderedPolicies.InsertItem(entry.get(), index);
    }
    FPolicyLink* link = entry.get();
    INT index;
    if (link->FreeElements.Num()) {
        index = link->FreeElements(link->FreeElements.Num() - 1);
        link->FreeElements.Remove(link->FreeElements.Num() - 1);
        link->UsedElements.Set(index);
        link->MeshIds(index) = mesh->Id;
    } else {
        index = link->Elements.AddItem(FElement());
        link->MeshIds.AddItem(mesh->Id);
        link->UsedElements.AddSetBit();
    }
#if defined(__vita__)
    link->ForgetKept(index);
#endif
    FElement& element = link->Elements(index);
    element.MeshId = mesh->Id;
    element.Mesh = mesh;
    element.Link = new FElementLink(link, index);
    element.ElementData = elementData;
    mesh->LinkDrawList(element.Link);
}

template <class Policy>
void TStaticMeshDrawList<Policy>::FElementLink::Remove()
{
    // the element holds the last reference to this
    const TRefCountPtr<FDrawListElementLink> keep(this);
    FPolicyLink* link = PolicyLink;
    FElement& element = link->Elements(ElementIndex);
    element.Mesh->UnlinkDrawList(this);
    element.Mesh = nullptr;
    element = FElement();
#if defined(__vita__)
    link->ForgetKept(ElementIndex);
#endif
    link->MeshIds(ElementIndex) = -1;
    link->UsedElements.Clear(ElementIndex);
    link->FreeElements.AddItem(ElementIndex);
    if (link->Elements.Num() == link->FreeElements.Num()) {
        TStaticMeshDrawList* list = link->List;
        for (INT i = 0; i < list->OrderedPolicies.Num(); i++)
            if (list->OrderedPolicies(i) == link)
                list->OrderedPolicies.Remove(i--);
        list->PolicyLinks.erase(list->PolicyLinks.find(link->DrawingPolicy));
    }
}

// UnSceneRenderTargets.h
namespace LightInFirstDraw {
void SetElement(const FCommandContextRHI* context, const void* element);
}
#if defined(__vita__)
namespace TwoRecorders {
UBOOL IsGivenBack(const FCommandContextRHI* context);
UBOOL GiveBackUnready(const FCommandContextRHI* context, const FShader* vertexShader, const FShader* pixelShader);
}
#endif
#if defined(__vita__)
// whose draws follow, for the log line of a lost draw (UnSceneDrawnName.cpp)
void NoteDrawnMesh(const FStaticMesh* mesh);
void NoteDrawnPrimitive(const FPrimitiveSceneInfo* primitive);
void ForgetDrawnPrimitive(const FPrimitiveSceneInfo* primitive); // it is about to be freed
// what the draw of a mesh reads of it, and then of its primitive and its index buffer
inline void PrefetchMesh(const FStaticMesh* mesh)
{
    const char* const at = reinterpret_cast<const char*>(mesh);
    for (const INT line : {0x00, 0x20, 0x40, 0x60, 0x80, 0xe0, 0x100})
        __builtin_prefetch(at + line);
}
inline void PrefetchMeshParts(const FStaticMesh& mesh)
{
    if (mesh.PrimitiveSceneInfo) {
        __builtin_prefetch(&mesh.PrimitiveSceneInfo->UpperSkyColor);
        __builtin_prefetch(&mesh.PrimitiveSceneInfo->LowerSkyColor.A);
    }
    __builtin_prefetch(mesh.IndexBuffer);
}
#endif
template <class Policy>
UBOOL TStaticMeshDrawList<Policy>::DrawPolicies(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap, INT first, INT end) const
{
    UBOOL drawn = 0;
    for (INT i = first; i < end; i++) {
        const FPolicyLink& link = *OrderedPolicies(i);
        const Policy& policy = link.DrawingPolicy;
        UBOOL shared = 0;
        CENSUS_ADD("render/lists", "policies gone through", 1);
        CENSUS_ADD("render/lists", "elements visited", link.Elements.Num());
        // (the id of a free element is -1)
        const FElement* const elements = link.Elements.GetData();
        const INT* const ids = link.MeshIds.GetData();
#if defined(__vita__)
        // the next visible one's mesh is fetched while this one is drawn, and what it points to while the one before is: a draw reads
        // some fifteen cache lines that no draw before it had
        const auto nextVisible = [&](INT j, INT num) {
            for (j++; j < num && (ids[j] < 0 || !visibilityMap.IsSet(ids[j]));)
                j++;
            return j;
        };
        const INT count = link.Elements.Num();
        INT near = nextVisible(-1, count), far = near < count ? nextVisible(near, count) : count;
        if (near < count)
            PrefetchMesh(elements[near].Mesh);
        INT numDrawn = 0;
#endif
        for (INT j = 0, num = link.Elements.Num(); j < num; j++) {
            if (ids[j] < 0 || !visibilityMap.IsSet(ids[j]))
                continue;
            const FElement& element = elements[j];
#if defined(__vita__)
            near = far;
            if (near < count) {
                PrefetchMeshParts(*elements[near].Mesh);
                far = nextVisible(near, count);
                if (far < count)
                    PrefetchMesh(elements[far].Mesh);
            }
#endif
            if (!shared) {
#if defined(__vita__)
                if (context->Recorder && TwoRecorders::GiveBackUnready(context, policy.VertexShader, policy.PixelShader))
                    return drawn;
#endif
                policy.DrawShared(context, view, link.BoundShaderState);
                shared = 1;
                CENSUS_ADD("render/lists", "policies that drew (their shared state set)", 1);
            }
            LightInFirstDraw::SetElement(context, element.Mesh);
#if defined(__vita__)
            numDrawn++;
            if (context->Recorder != 1)
                NoteDrawnMesh(element.Mesh);
#endif
            for (INT backFace = 0; backFace < (policy.bIsTwoSided ? 2 : 1); backFace++) {
#if defined(__vita__)
                if constexpr (KeepsMeshRegisters<Policy>::value) {
                    if (link.Kept.size() < static_cast<size_t>(num) * 2)
                        link.Kept.resize(static_cast<size_t>(num) * 2);
                    FKeptMeshRegisters& kept = link.Kept[static_cast<size_t>(j) * 2 + static_cast<size_t>(backFace)];
                    if (kept.IsFor(element.Mesh->PrimitiveSceneInfo)) {
                        policy.SetMeshStreams(context, element.ElementData);
                        kept.Set(context);
                        policy.FMeshDrawingPolicy::SetMeshRenderState(context, *element.Mesh, backFace);
                    } else {
                        policy.SetMeshRenderState(context, view, element.Mesh->PrimitiveSceneInfo, *element.Mesh, backFace, element.ElementData);
                        if (FCommandContextRHI* const blank = kept.Begin(context->Recorder)) {
                            policy.SetMeshRenderState(blank, view, element.Mesh->PrimitiveSceneInfo, *element.Mesh, backFace, element.ElementData);
                            kept.End(element.Mesh->PrimitiveSceneInfo, context->Recorder);
                        }
                    }
                } else
#endif
                    policy.SetMeshRenderState(context, view, element.Mesh->PrimitiveSceneInfo, *element.Mesh, backFace, element.ElementData);
                policy.DrawMesh(context, *element.Mesh);
            }
            drawn = 1;
            CENSUS_ADD("render/lists", "elements drawn", 1);
#if defined(__vita__)
            if (context->Recorder && TwoRecorders::IsGivenBack(context))
                return drawn;
#endif
        }
#if defined(__vita__)
        link.LastDrawn = numDrawn;
#endif
    }
#if defined(__vita__)
    if (context->Recorder != 1)
        NoteDrawnMesh(nullptr);
#endif
    return drawn;
}

inline FLOAT DistanceSquared(const FVector& a, const FVector& b)
{
    const FLOAT x = a.X - b.X, y = a.Y - b.Y, z = a.Z - b.Z;
    return x * x + y * y + z * z;
}
template <class Policy>
void TStaticMeshDrawList<Policy>::DrawAll(FCommandContextRHI* context, const FSceneView& view) const
{
    for (INT i = 0; i < OrderedPolicies.Num(); i++) {
        const FPolicyLink& link = *OrderedPolicies(i);
        const Policy& policy = link.DrawingPolicy;
        UBOOL shared = 0;
        for (FSetBitIterator it(link.UsedElements); it; ++it) {
            const FElement& element = link.Elements(*it);
            const FLOAT distanceSquared = view.ViewOriginW > 0.f ? DistanceSquared(element.Mesh->PrimitiveSceneInfo->Bounds.Origin, view.ViewOrigin) : 0.f;
            if (!(element.Mesh->MinDrawDistanceSquared <= distanceSquared && distanceSquared < element.Mesh->MaxDrawDistanceSquared))
                continue;
            if (!shared) {
                policy.DrawShared(context, view, link.BoundShaderState);
                shared = 1;
            }
            for (INT backFace = 0; backFace < (policy.bIsTwoSided ? 2 : 1); backFace++) {
                policy.SetMeshRenderState(context, view, element.Mesh->PrimitiveSceneInfo, *element.Mesh, backFace, element.ElementData);
                policy.DrawMesh(context, *element.Mesh);
            }
        }
    }
}

// the meshes that a light reaches in one depth group
struct FLightSceneDPGInfoInterface {
    virtual ~FLightSceneDPGInfoInterface() = default;
    virtual UBOOL DrawStaticMeshes(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap) const = 0;
    virtual INT AttachStaticMesh(const FLightSceneInfo* light, FStaticMesh* mesh) = 0; // gives the ELightInteractionType
    virtual UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh, UBOOL bBackFace,
                                  UBOOL bPreFog, const FPrimitiveSceneInfo* primitive) const = 0;
};
template <class LightPolicy>
struct TLightSceneDPGInfo final : FLightSceneDPGInfoInterface {
    UBOOL DrawStaticMeshes(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap) const override;
    INT AttachStaticMesh(const FLightSceneInfo* light, FStaticMesh* mesh) override;
    UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh, UBOOL bBackFace,
                          UBOOL bPreFog, const FPrimitiveSceneInfo* primitive) const override;

private:
    template <class ShadowPolicy> using TPolicy = TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>;
    TStaticMeshDrawList<TPolicy<FNoStaticShadowingPolicy>> NoStaticShadowingDrawList;     // 0x04
    TStaticMeshDrawList<TPolicy<FShadowTexturePolicy>> ShadowTextureDrawList;             // 0x20
    TStaticMeshDrawList<TPolicy<FShadowVertexBufferPolicy>> ShadowVertexBufferDrawList;   // 0x3c
};

// a mesh in the picture of the depth that a light sees
struct FShadowDepthDrawingPolicy : FMeshDrawingPolicy {
    using ElementDataType = FNoElementData;
    FShadowDepthVertexShader* VertexShader; // 0x0c
    FShadowDepthPixelShader* PixelShader;   // 0x10
    const FProjectedShadowInfo* Shadow;     // 0x14

    FShadowDepthDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance, const FProjectedShadowInfo* shadow); // 825bafe8
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const;                       // 825bb0a0
    void SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const { SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace); } // 825bb110
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const { return CreateState(VertexShader, PixelShader, dynamicStride); } // 825d4dd0
    void SetMeshRenderState(FCommandContextRHI* context, const FSceneView&, const FPrimitiveSceneInfo*, const FMeshElement& mesh, UBOOL bBackFace, const FNoElementData&) const { SetMeshRenderState(context, mesh, bBackFace); }

    bool operator==(const FShadowDepthDrawingPolicy& other) const { return IsSamePolicy(*this, other); }
    static INT Compare(const FShadowDepthDrawingPolicy& a, const FShadowDepthDrawingPolicy& b) { return ComparePolicies(a, b); }
};
// in the colour that tells the editor what was clicked
struct FHitProxyDrawingPolicy : FMeshDrawingPolicy {
    FHitProxyVertexShader* VertexShader; // 0x0c
    FHitProxyPixelShader* PixelShader;   // 0x10

    FHitProxyDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance);                 // 825ce0e8
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const; // 825ce198
    void SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace, INT hitProxyId) const;
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const { return CreateState(VertexShader, PixelShader, dynamicStride); } // 825d4dd0
};
// only the depth, before the colours
struct FDepthDrawingPolicy : FMeshDrawingPolicy {
    using ElementDataType = FNoElementData;
    FDepthOnlyVertexShader* VertexShader; // 0x0c
    FDepthOnlyPixelShader* PixelShader;   // 0x10

    FDepthDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance);                    // 825ce550
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const; // 825ce600
    void SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const { SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace); } // 825bb110
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const; // 825ce738
    void SetMeshRenderState(FCommandContextRHI* context, const FSceneView&, const FPrimitiveSceneInfo*, const FMeshElement& mesh, UBOOL bBackFace, const FNoElementData&) const { SetMeshRenderState(context, mesh, bBackFace); }

    bool operator==(const FDepthDrawingPolicy& other) const { return IsSamePolicy(*this, other); }
    static INT Compare(const FDepthDrawingPolicy& a, const FDepthDrawingPolicy& b) { return ComparePolicies(a, b); }
};
// how far a mesh moves on the screen, for motion blur
struct FVelocityDrawingPolicy : FMeshDrawingPolicy {
    using ElementDataType = FNoElementData;
    FVelocityVertexShader* VertexShader; // 0x0c, null when the material has none
    FVelocityPixelShader* PixelShader;   // 0x10

    FVelocityDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance);                 // 825cf7a8
    UBOOL IsSupported() const { return VertexShader && PixelShader && VertexShader->PreviousLocalToWorld.IsBound(); }
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const; // 825cf8d0
    void SetMeshRenderState(FCommandContextRHI* context, const FSceneView& view, const FPrimitiveSceneInfo* primitive, const FMeshElement& mesh, UBOOL bBackFace) const; // 825cf968
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const { return CreateState(VertexShader, PixelShader, dynamicStride); } // 825d4dd0
    void SetMeshRenderState(FCommandContextRHI* context, const FSceneView& view, const FPrimitiveSceneInfo* primitive, const FMeshElement& mesh, UBOOL bBackFace, const FNoElementData&) const { SetMeshRenderState(context, view, primitive, mesh, bBackFace); }

    bool operator==(const FVelocityDrawingPolicy& other) const { return IsSamePolicy(*this, other); }
    static INT Compare(const FVelocityDrawingPolicy& a, const FVelocityDrawingPolicy& b) { return ComparePolicies(a, b); }
};

// the first color of a solid mesh: emissive, sky and what is baked
template <class LightMapPolicy>
struct TEmissiveDrawingPolicy : FMeshDrawingPolicy {
    // the light map of the mesh, only the one of the kind of the policy is read
    struct ElementDataType {
        const FLightMap1D* VertexLightMap = nullptr;
        const FLightMap2D* TextureLightMap = nullptr;
    };
    TEmissiveVertexShader<LightMapPolicy>* VertexShader; // 0x0c
    TEmissivePixelShader<LightMapPolicy>* PixelShader;   // 0x10
    const ULightMapTexture2D* Textures[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS] = {}; // 0x14, only with a light map texture

    // port (vita): what a placed mesh sets depends on the mesh and its sky alone
    static constexpr bool bKeepsMeshRegisters = true;
    void SetMeshStreams(FCommandContextRHI* context, const ElementDataType& elementData) const;

    TEmissiveDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance, const ElementDataType& elementData);
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const;
    void SetMeshRenderState(FCommandContextRHI* context, const FSceneView& view, const FPrimitiveSceneInfo* primitive, const FMeshElement& mesh, UBOOL bBackFace, const ElementDataType& elementData) const;
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const;

    bool operator==(const TEmissiveDrawingPolicy& other) const { return IsSamePolicy(*this, other) && std::equal(Textures, std::end(Textures), other.Textures); }
    static INT Compare(const TEmissiveDrawingPolicy& a, const TEmissiveDrawingPolicy& b);
};

// over what is there already, with the fog in the vertices
template <class BlendPolicy>
struct TTranslucencyDrawingPolicy : FMeshDrawingPolicy {
    TTranslucencyVertexShader<BlendPolicy>* VertexShader; // 0x0c
    TTranslucencyPixelShader<BlendPolicy>* PixelShader;   // 0x10

    TTranslucencyDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance);
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const; // 825d4a58, 825d4b30, 825d4c80
    void SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const { SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace); } // 825d4ea8
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const { return CreateState(VertexShader, PixelShader, dynamicStride); } // 825d4dd0
};

// how far a mesh moves the picture behind it
struct FDistortionDrawingPolicy : FMeshDrawingPolicy {
    TDistortionMeshVertexShader<FDistortMeshAccumulatePolicy>* VertexShader; // 0x0c
    TDistortionMeshPixelShader<FDistortMeshAccumulatePolicy>* PixelShader;   // 0x10

    FDistortionDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance);              // 825d8358
    void DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const; // 825d8408
    void SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const { SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace); } // 825d4ea8
    FBoundShaderStateRHIRef CreateBoundShaderState(DWORD dynamicStride) const { return CreateState(VertexShader, PixelShader, dynamicStride); } // 825d4dd0
};

// one mesh that is made for the frame. they return 1 when they drew it.
UBOOL DrawDynamicShadowDepth(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo* shadow, const FMeshElement& mesh, UBOOL bBackFace); // 825bb1a0
UBOOL DrawDynamicHitProxy(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, INT hitProxyId); // 825ce2a0
UBOOL DrawDynamicDepth(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace); // 825ce858
UBOOL DrawDynamicEmissive(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, const FPrimitiveSceneInfo* primitive); // 825d1268
// decals can be drawn before the fog, all others wait for it
UBOOL DrawDynamicTranslucent(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog); // 825d3f70
// back faces are left out
UBOOL DrawDynamicDistortion(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace); // 825d8160
UBOOL DrawDynamicVelocity(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, const FPrimitiveSceneInfo* primitive); // 825cfb70
