// the drawable parts of a level: its solid geometry cut into components, and the components of its actors.
#include <algorithm>
#include <cmath>
#include "UnMap.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnSkeletalMesh.h"
#include "UnWorld.h"

namespace {

constexpr DWORD PF_ForceLightMap = 0x200;
constexpr DWORD PF_AcceptsLights = 0x400;
constexpr DWORD PF_AcceptsDynamicLights = 0x800;
constexpr DWORD PF_ComponentFlags = PF_ForceLightMap | PF_AcceptsLights | PF_AcceptsDynamicLights;
constexpr FLOAT CellSizeXY = 2048.f;
constexpr FLOAT CellSizeZ = 4096.f;

// polygons with the same key come into one component
struct FModelComponentKey {
    INT ZoneIndex;
    INT X, Y, Z;
    DWORD PolyFlags;

    bool operator==(const FModelComponentKey& other) const
    {
        return ZoneIndex == other.ZoneIndex && X == other.X && Y == other.Y && Z == other.Z && PolyFlags == other.PolyFlags;
    }
};
// in place of the checksum of the key's bytes, only the buckets depend on it
DWORD GetTypeHash(const FModelComponentKey& key)
{
    return key.ZoneIndex + key.X * 31u + key.Y * 961u + key.Z * 29791u + key.PolyFlags;
}

INT CellOf(FLOAT low, FLOAT high, FLOAT size) { return static_cast<INT>(std::floor((high + low) * 0.5f * (1.f / size))); }

TArray<WORD>& NodesOf(UModelComponent* component) { return reinterpret_cast<TArray<WORD>&>(component->Nodes); }

void CollectModelNodes(const UModel* model, TMap<FModelComponentKey, TArray<WORD>>& groups)
{
    for (INT n = 0; n < model->Nodes.Num(); n++) {
        const FBspNode& node = model->Nodes(n);
        if (!node.NumVertices)
            continue;
        const FBspSurf& surf = model->Surfs(node.iSurf);
        FVector low = {}, high = {};
        for (INT v = 0; v < node.NumVertices; v++) {
            const FVector& point = model->Points(model->Verts(node.iVertPool + v).pVertex);
            if (!v) {
                low = high = point;
                continue;
            }
            low = MakeVector(std::min(low.X, point.X), std::min(low.Y, point.Y), std::min(low.Z, point.Z));
            high = MakeVector(std::max(high.X, point.X), std::max(high.Y, point.Y), std::max(high.Z, point.Z));
        }
        const INT sides = surf.PolyFlags & PF_TwoSided ? 2 : 1;
        for (INT side = 0; side < sides; side++) {
            FModelComponentKey key;
            key.ZoneIndex = model->NumZones ? node.iZone[1 - side] : -1;
            key.X = CellOf(low.X, high.X, CellSizeXY);
            key.Y = CellOf(low.Y, high.Y, CellSizeXY);
            key.Z = CellOf(low.Z, high.Z, CellSizeZ);
            key.PolyFlags = surf.PolyFlags & PF_ComponentFlags;
            TArray<WORD>* nodes = groups.Find(key);
            if (!nodes)
                nodes = &groups.Set(key, TArray<WORD>());
            nodes->AddUniqueItem(static_cast<WORD>(n));
        }
    }
}

} // namespace

// 8252f410
void UModelComponent::InitFromModel(UModel* model, INT zoneIndex, INT componentIndex, DWORD polyFlags, const TArray<WORD>& nodes)
{
    Model = model;
    ZoneIndex = zoneIndex;
    ComponentIndex = static_cast<WORD>(componentIndex);
    NodesOf(this) = nodes;
    bForceDirectLightMap = (polyFlags & PF_ForceLightMap) != 0;
    bAcceptsLights = (polyFlags & PF_AcceptsLights) != 0;
    bAcceptsDynamicLights = (polyFlags & PF_AcceptsDynamicLights) != 0;

    TMap<UMaterialInstance*, FModelElement*> elements;
    for (INT i = 0; i < nodes.Num(); i++) {
        UMaterialInstance* const material = model->Surfs(model->Nodes(nodes(i)).iSurf).Material;
        FModelElement* element = elements.FindRef(material);
        if (!element) {
            element = new FModelElement;
            element->Component = this;
            element->Material = material;
            Elements.AddItem(element);
            elements.Set(material, element);
        }
        element->Nodes.AddItem(nodes(i));
    }
    GenerateElements();
}

// 8243ffd8: the geometry comes whole with the first step, then the components of count actors. 0 is for all of them
void ULevel::IncrementalUpdateComponents(INT count)
{
    if (!count)
        count = Actors.Num();
    if (!NumActorsUpdated) {
        if (!ModelComponents.Num()) {
            Model->InitResources();
            Model->BuildShadowData();
            Model->InvalidSurfaces = 0;
            for (INT i = 0; i < Model->MaterialIndexBuffers.Pairs.Num(); i++)
                delete Model->MaterialIndexBuffers.Pairs(i).Value;
            Model->MaterialIndexBuffers.Empty();

            TMap<FModelComponentKey, TArray<WORD>> groups;
            CollectModelNodes(Model, groups);
            for (INT g = 0; g < groups.Num(); g++) {
                const FModelComponentKey& key = groups.Pairs(g).Key;
                const TArray<WORD>& nodes = groups.Pairs(g).Value;
                for (INT i = 0; i < nodes.Num(); i++) {
                    FBspNode& node = Model->Nodes(nodes(i));
                    node.ComponentIndex = static_cast<WORD>(ModelComponents.Num());
                    node.ComponentNodeIndex = static_cast<WORD>(i);
                }
                UModelComponent* const component = static_cast<UModelComponent*>(StaticConstructObject(UModelComponent::StaticClass(), this));
                component->InitFromModel(Model, key.ZoneIndex, ModelComponents.Num(), key.PolyFlags, nodes);
                ModelComponents.AddItem(component);
            }
        } else {
            for (INT i = 0; i < ModelComponents.Num(); i++)
                if (ModelComponents(i))
                    ModelComponents(i)->ConditionalDetach();
        }
        for (INT i = 0; i < ModelComponents.Num(); i++)
            if (ModelComponents(i))
                ModelComponents(i)->ConditionalAttach(GWorld->Scene, nullptr, MatrixIdentity);
        for (INT i = 0; i < Model->MaterialIndexBuffers.Pairs.Num(); i++)
            BeginInitResource(Model->MaterialIndexBuffers.Pairs(i).Value);
    }

    count = std::min(count, Actors.Num() - NumActorsUpdated);
    for (; count > 0; count--) {
        AActor* const actor = Actors(NumActorsUpdated++);
        if (!actor)
            continue;
        actor->ClearComponents();
        if (!actor->bDeleteMe && !actor->IsPendingKill() && !actor->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
            actor->UpdateComponents(0);
    }
    if (NumActorsUpdated == Actors.Num()) {
        NumActorsUpdated = 0;
        bAreComponentsUpdated = 1;
    }
}
