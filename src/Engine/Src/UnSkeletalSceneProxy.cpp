// draws the sections of a skeletal mesh, its shadow volumes and the helpers of the editor.
#include <cstdlib>
#include "UnSkeletalRender.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "UnAnim.h"
#include "UnMatrix.h"
#include "UnShadowVolume.h"
#include "UnWorld.h"

constexpr QWORD SHOW_AnyCollisionOnly = QWORD(7) << 16; // the views that show only what blocks something
constexpr QWORD SHOW_CollisionFlag = QWORD(1) << 34, SHOW_SkeletalMeshesFlag = QWORD(1) << 41, SHOW_ConstraintsFlag = QWORD(1) << 42;

const ULevelStreaming* GetStreamingLevel(const UObject* level); // 825a2100

FSkeletalMeshSceneProxy::FSkeletalMeshSceneProxy(const USkeletalMeshComponent* component)
    : FPrimitiveSceneProxy(component), Owner(component->Owner), SkeletalMesh(component->SkeletalMesh),
      MeshObject(static_cast<FSkeletalMeshObjectBase*>(GetMeshObject(component))), PhysicsAsset(component->PhysicsAsset),
      LocalToWorld(component->LocalToWorld), LocalToWorldDeterminant(component->LocalToWorldDeterminant), WorldToLocal(component->WorldToLocal),
      PreviousLocalToWorld(component->PreviousLocalToWorld), Bounds(component->Bounds), bCastShadow(component->CastShadow),
      bSelected(Owner && IsSelectedActor(Owner)), bCollides(component->CollideActors && (!Owner || Owner->bCollideActors)),
      bDisplayBones(component->bDisplayBones), bTranslucent(component->HasUnlitTranslucency()), bDistortion(component->HasUnlitDistortion()),
      bUsesSceneColor(bTranslucent && component->UsesSceneColor()), bForceWireframe(component->bForceWireframe)
{
    // the cpu skins every vertex of a character now, and a 5 inch screen does not show the top level of one that is not the
    // player's own squad: pawns that are not of the squad, and what they carry, are drawn a level lower than their size asks
    // for. EDAY_ENEMY_LOD=n levels (1), 0 for none
    static const INT enemyLevels = std::getenv("EDAY_ENEMY_LOD") ? std::atoi(std::getenv("EDAY_ENEMY_LOD")) : 1;
    if (MeshObject && enemyLevels > 0 && Owner) {
        AActor* const owner = const_cast<AActor*>(static_cast<const AActor*>(Owner));
        AActor* const bearer = owner->GetAPawn() ? owner : owner->Instigator;
        if (bearer && bearer->GetAPawn()) {
            const FString name = bearer->Class->GetName();
            const TCHAR* const text = *name;
            const bool isPawn = text[0] == 'P' && text[1] == 'a' && text[2] == 'w' && text[3] == 'n' && text[4] == '_';
            const bool isSquad = isPawn && text[5] == 'C' && text[6] == 'O' && text[7] == 'G';
            if (isPawn && !isSquad)
                MeshObject->ExtraLODLevels = enemyLevels;
        }
    }
    const TIndirectArray<FStaticLODModel>& models = LODModels(SkeletalMesh);
    LODSections.AddZeroed(models.Num());
    for (INT lod = 0; lod < models.Num(); lod++) {
        const TArray<FSkelMeshSection>& sections = models(lod).Sections;
        LODSections(lod).Empty(sections.Num());
        for (INT i = 0; i < sections.Num(); i++) {
            INT materialIndex = sections(i).MaterialIndex;
            // the lower levels of detail can use other materials
            if (lod > 0 && materialIndex < SkeletalMesh->LODInfo(lod).LODMaterialMap.Num())
                materialIndex = std::clamp(SkeletalMesh->LODInfo(lod).LODMaterialMap(materialIndex), 0, SkeletalMesh->Materials.Num());

            UMaterialInstance* instance = component->GetElementMaterial(materialIndex);
            UMaterial* material = instance ? instance->GetMaterial() : nullptr;
            if (!material || !(material->bUsedWithSkeletalMesh || material->bUsedAsSpecialEngineMaterial)) {
                instance = GEngine->DefaultMaterial;
                material = instance->GetMaterial();
            }
            const UBOOL bLit = !component->bForceDirectLightMap && material->LightingModel != MLM_Unlit;
            LODSections(lod).AddItem({instance, bLit || component->bCastDynamicShadow ? (component->bCastDynamicShadow ? 2u : 1u) : 0u});
        }
    }
    if (Owner)
        if (const ULevelStreaming* level = GetStreamingLevel(Owner->Outer))
            LevelColor = level->DrawColor;
    GEngine->GetPropertyColorationColor(const_cast<USkeletalMeshComponent*>(component), PropertyColor);
}

void FSkeletalMeshSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup)
{
    if (!MeshObject)
        return;
    const QWORD flags = view->Family->ShowFlags;
    const INT lodIndex = MeshObject->GetLOD();
    const FStaticLODModel& model = LODModels(SkeletalMesh)(lodIndex);
    if (GetDepthPriorityGroup(view) == depthPriorityGroup && !(flags & SHOW_AnyCollisionOnly)) {
        for (INT i = 0; i < model.Sections.Num(); i++) {
            const FSkelMeshSection& section = model.Sections(i);
            const FSection& drawn = LODSections(lodIndex)(i);
            FMeshElement mesh;
            mesh.IndexBuffer = &model.IndexBuffer;
            mesh.VertexFactory = MeshObject->GetVertexFactory(lodIndex, section.ChunkIndex);
            mesh.MaterialInstance = drawn.Material->GetInstance(bSelected);
            mesh.LocalToWorld = LocalToWorld;
            mesh.WorldToLocal = WorldToLocal;
            mesh.PreviousLocalToWorld = PreviousLocalToWorld;
            mesh.FirstIndex = section.BaseIndex;
            mesh.NumPrimitives = section.NumTriangles;
            mesh.MinVertexIndex = model.Chunks(section.ChunkIndex).BaseVertexIndex;
            mesh.MaxVertexIndex = model.NumVertices - 1;
            mesh.bWireframe = bForceWireframe;
            mesh.ReverseCulling = LocalToWorldDeterminant < 0.f;
            mesh.CastShadow = bCastShadow;
            mesh.DepthPriorityGroup = depthPriorityGroup;
            DrawRichMesh(pdi, mesh, {1.f, 1.f, 1.f, 1.f}, MakeLinearColor(LevelColor), MakeLinearColor(PropertyColor), drawn.LightingType,
                         PrimitiveSceneInfo, bSelected);
        }
    }

    if (bDisplayBones)
        if (const TArray<FMatrix>* bases = MeshObject->GetSpaceBases())
            DrawBones(pdi, *bases, model, FColor{255, 230, 230, 255});
    if (PhysicsAsset)
        DrawPhysicsAsset(pdi, view);
    if ((flags & SHOW_Bounds) && (GIsGame || !Owner || IsSelectedActor(Owner)))
        DrawBounds(pdi);
}

// a line from every bone to the one above it, with its axes
void FSkeletalMeshSceneProxy::DrawBones(FPrimitiveDrawInterface* pdi, const TArray<FMatrix>& spaceBases, const FStaticLODModel& model,
                                        const FColor& color) const
{
    constexpr FLOAT axisLength = 3.75f;
    const FColor axisColors[] = {{80, 80, 255, 255}, {80, 255, 80, 255}, {255, 80, 80, 255}};
    TArray<FMatrix> bones;
    bones.AddZeroed(spaceBases.Num());
    for (INT i = 0; i < model.RequiredBones.Num(); i++) {
        const INT bone = model.RequiredBones(i);
        FMatrix& toWorld = bones(bone);
        toWorld = spaceBases(bone) * LocalToWorld;
        const FVector origin = MatrixRow(toWorld, 3);
        if (bone == 0)
            pdi->DrawLine(origin, MatrixRow(LocalToWorld, 3), MakeLinearColor(FColor{255, 0, 255, 255}), SDPG_Foreground);
        else
            pdi->DrawLine(origin, MatrixRow(bones(RefSkeleton(SkeletalMesh)(bone).ParentIndex), 3), MakeLinearColor(color), SDPG_Foreground);
        for (INT axis = 0; axis < 3; axis++) {
            FVector direction = MatrixRow(toWorld, axis);
            if (Dot(direction, direction) > 1e-8f)
                direction = SafeNormal(direction);
            pdi->DrawLine(origin, origin + direction * axisLength, MakeLinearColor(axisColors[axis]), SDPG_Foreground);
        }
    }
}

// 8259f9b8
static FMatrix GetBoneToWorld(INT boneIndex, const TArray<FMatrix>& bases, const FMatrix& localToWorld)
{
    return boneIndex != -1 && boneIndex < bases.Num() ? bases(boneIndex) * localToWorld : MatrixIdentity;
}

// the bodies only where the scale is the same along all axes. the joints of the asset are not drawn, the console has no code for that.
void FSkeletalMeshSceneProxy::DrawPhysicsAsset(FPrimitiveDrawInterface* pdi, const FSceneView* view) const
{
    FVector scale{1.f, 1.f, 1.f};
    if (Owner)
        scale = Owner->DrawScale3D * Owner->DrawScale;
    if (std::fabs(scale.X - scale.Y) >= 1e-4f || std::fabs(scale.Y - scale.Z) >= 1e-4f)
        return;
    const TArray<FMatrix>* bases = MeshObject->GetSpaceBases();
    if (!bases || !(view->Family->ShowFlags & SHOW_CollisionFlag) || !bCollides)
        return;
    for (INT i = 0; i < PhysicsAsset->BodySetup.Num(); i++) {
        URB_BodySetup* body = PhysicsAsset->BodySetup(i);
        FMatrix toWorld = GetBoneToWorld(SkeletalMesh->MatchRefBone(body->BoneName), *bases, LocalToWorld);
        RemoveScaling(toWorld);
        // any colour will do as long as a body keeps it
        const DWORD bits = static_cast<DWORD>(reinterpret_cast<size_t>(body));
        FColor color;
        static_assert(sizeof(color) == sizeof(bits));
        std::memcpy(static_cast<void*>(&color), &bits, sizeof(color));
        DrawAggregateGeom(body->AggGeom, pdi, toWorld, {scale.X, scale.X, scale.X}, color, nullptr, 0, 0);
    }
}

void FSkeletalMeshSceneProxy::DrawBounds(FPrimitiveDrawInterface* pdi) const
{
    const FColor boxColor{255, 72, 72, 255}, sphereColor{0, 255, 255, 255};
    FBox box{};
    box.Min = Bounds.Origin - Bounds.BoxExtent;
    box.Max = Bounds.Origin + Bounds.BoxExtent;
    box.IsValid = 1;
    DrawWireBox(pdi, box, boxColor, SDPG_Foreground);
    const FVector x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
    DrawWireCircle(pdi, Bounds.Origin, x, y, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
    DrawWireCircle(pdi, Bounds.Origin, x, z, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
    DrawWireCircle(pdi, Bounds.Origin, y, z, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
}

FPrimitiveViewRelevance FSkeletalMeshSceneProxy::GetViewRelevance(const FSceneView* view)
{
    FPrimitiveViewRelevance relevance;
    const QWORD flags = view->Family->ShowFlags;
    if (!IsShown(view) || !(flags & SHOW_SkeletalMeshesFlag))
        return relevance;
    relevance.bDynamicRelevance = 1;
    relevance.bTranslucentRelevance = bTranslucent;
    relevance.bDistortionRelevance = bDistortion;
    relevance.bUsesSceneColor = bUsesSceneColor;
    relevance.SetDPG(GetDepthPriorityGroup(view), 1);
    // the helpers lie over the world
    if (bDisplayBones || (flags & (SHOW_CollisionFlag | SHOW_Bounds)))
        relevance.SetDPG(SDPG_Foreground, 1);
    return relevance;
}

// the triangles that the light does not reach close the volume, once in place and once pushed away. the edges between the two kinds make
// its sides.
void FSkeletalMeshSceneProxy::DrawShadowVolumes(FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light,
                                                BYTE depthPriorityGroup)
{
    if (!MeshObject || GetDepthPriorityGroup(view) != depthPriorityGroup)
        return;
    const INT lodIndex = MeshObject->GetLOD();
    MeshObject->CacheVertices(lodIndex, 1, 1);
    const FStaticLODModel& model = LODModels(SkeletalMesh)(lodIndex);
    if (!model.ShadowIndices.Num())
        return;

    FPlane localLight;
    const FPlane& position = light->Position;
    static_cast<FVector&>(localLight) = TransformNormal(WorldToLocal, position) + MatrixRow(WorldToLocal, 3) * position.W;
    localLight.W = WorldToLocal.XPlane.W * position.X + WorldToLocal.YPlane.W * position.Y + WorldToLocal.ZPlane.W * position.Z
        + WorldToLocal.WPlane.W * position.W;
    const INT numTriangles = model.ShadowIndices.Num() / 3;
    TArray<FLOAT> distances;
    distances.AddZeroed(numTriangles);
    MeshObject->GetTriangleDistances(distances.GetData(), localLight, lodIndex);
    const auto isBehind = [&](INT triangle) { return std::signbit(distances(triangle)); };

    const WORD offset = static_cast<WORD>(model.NumVertices);
    FRawIndexBuffer indices;
    const auto add = [&](std::initializer_list<INT> list) {
        for (INT index : list)
            indices.Indices.AddItem(static_cast<WORD>(index));
    };
    for (INT i = 0; i < numTriangles; i++) {
        if (!isBehind(i))
            continue;
        const INT v0 = model.ShadowIndices(i * 3), v1 = model.ShadowIndices(i * 3 + 1), v2 = model.ShadowIndices(i * 3 + 2);
        add({v0 + offset, v1 + offset, v2 + offset, v2, v1, v0});
    }
    for (INT i = 0; i < model.Edges.Num(); i++) {
        const FMeshEdge& edge = model.Edges(i);
        const bool bBehind = isBehind(edge.Faces[0]);
        // an open edge has a side only when its triangle is behind the light
        if (edge.Faces[1] == -1 ? !bBehind : bBehind == isBehind(edge.Faces[1]))
            continue;
        const INT start = edge.Vertices[bBehind ? 1 : 0], end = edge.Vertices[bBehind ? 0 : 1];
        add({start, start + offset, end + offset, end + offset, end, start});
    }
    if (!indices.Indices.Num())
        return;
    indices.Init();
    svdi->DrawShadowVolume(&indices, MeshObject->GetShadowVertexFactory(lodIndex), LocalToWorld, 0, indices.Indices.Num() / 3);
    indices.Release();
}

// 82476478
FPrimitiveSceneProxy* USkeletalMeshComponent::CreateSceneProxy()
{
    if (!SkeletalMesh || PredictedLODLevel < 0 || PredictedLODLevel >= LODModels(SkeletalMesh).Num() || bHideSkin || !MeshObject)
        return nullptr;
    return new FSkeletalMeshSceneProxy(this);
}
