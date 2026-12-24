// a decal: the frame it is projected in, what it lands on, and what it leaves there for the render thread.
#include <cmath>
#include <cstring>
#include "EngineEnums.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnDecalRender.h"
#include "UnMatrix.h"
#include "UnMemStack.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevice.h"
#include "UnRenderingThread.h"
#include "UnWorld.h"

constexpr FLOAT DegreesToRadians = static_cast<FLOAT>(3.14159265358979323846 / 180.0);
constexpr INT VER_DecalRenderDataArray = 0xef;
constexpr INT VER_DecalIndexBuffer = 0x129;
constexpr INT VER_NoDecalRenderData = 0x138;

static INT GLastDecalSortOrder; // 82bc64ac

// 824efac0
FDecalRenderData::~FDecalRenderData()
{
    VertexBuffer.Release();
    IndexBuffer.Release();
    VertexFactory.Release();
}

static FVertexStreamComponent DecalStream(const FDecalVertexBuffer& buffer, BYTE offset, BYTE type)
{
    FVertexStreamComponent stream;
    stream.VertexBuffer = &buffer;
    stream.Offset = offset;
    stream.Stride = sizeof(FDecalVertex);
    stream.Type = type;
    return stream;
}

// 824f29b0
void FDecalRenderData::InitResources()
{
    BeginInitResource(&VertexBuffer);
    BeginUpdateResource(&VertexBuffer);
    BeginInitResource(&IndexBuffer);

    FLocalVertexFactory::FDataType data;
    data.Position = DecalStream(VertexBuffer, 0x00, VET_Float3);
    for (INT i = 0; i < 3; i++) {
        data.TangentBasis[i] = DecalStream(VertexBuffer, static_cast<BYTE>(0x0c + i * 4), VET_PackedNormal);
        data.TextureCoordinates[i] = DecalStream(VertexBuffer, static_cast<BYTE>(0x18 + i * 8), VET_Float2);
    }
    data.NumTextureCoordinates = 3;
    data.LightMapCoordinate = DecalStream(VertexBuffer, 0x18, VET_Float2);
    SetVertexFactoryData(&VertexFactory, data);
    BeginInitResource(&VertexFactory);
}

static FArchive& operator<<(FArchive& ar, FPackedNormal& normal)
{
    DWORD packed = 0;
    std::memcpy(&packed, &normal, sizeof(packed));
    ar << packed;
    std::memcpy(&normal, &packed, sizeof(packed));
    return ar;
}

// 824f28f8
static FArchive& operator<<(FArchive& ar, FDecalVertex& vertex)
{
    ar << vertex.Position << vertex.TangentX << vertex.TangentY << vertex.TangentZ;
    return ar << vertex.UV << vertex.NormalTransform[0] << vertex.NormalTransform[1];
}

// 824f2b98
static FArchive& operator<<(FArchive& ar, FDecalRenderData& data)
{
    ar << data.Vertices << data.OldIndices; // 824f31b8, 824f3448
    if (ar.ArVer < VER_DecalIndexBuffer) {
        INT unused = 0;
        ar << unused;
    } else {
        ar << data.IndexBuffer.Indices << data.NumTriangles;
    }
    if (ar.ArVer == VER_DecalRenderDataArray) {
        UObject* unused = nullptr;
        ar << unused;
    }
    return ar;
}

// 824f0d28, 824f0d70
class FDeleteDecalRenderDataCommand final : public FRenderCommand {
public:
    explicit FDeleteDecalRenderDataCommand(FDecalRenderData* data) : Data(data) {}
    DWORD Execute() override
    {
        delete Data;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("DeleteDecalRenderDataCommand"); }

private:
    FDecalRenderData* Data;
};

// 824f0c60: the render thread may still draw with it
static void DeleteDecalRenderData(FDecalRenderData* data)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FDeleteDecalRenderDataCommand>(data);
    else
        delete data;
}

static void AddDecal(FPrimitiveSceneProxy* proxy, const FDecalInteraction& interaction)
{
    proxy->Decals.AddItem(new FDecalInteraction(interaction));
}

// 823fd600
static void RemoveDecal(FPrimitiveSceneProxy* proxy, const UDecalComponent* decal)
{
    for (INT i = 0; i < proxy->Decals.Num(); i++)
        if (proxy->Decals(i)->Decal == decal) {
            FDecalInteraction* const interaction = proxy->Decals(i);
            proxy->Decals.Remove(i, 1);
            delete interaction;
            return;
        }
}

// 823fd520
class FAddDecalCommand final : public FRenderCommand {
public:
    FAddDecalCommand(FPrimitiveSceneProxy* proxy, const FDecalInteraction* interaction) : Proxy(proxy), Interaction(*interaction) {}
    DWORD Execute() override
    {
        AddDecal(Proxy, Interaction);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("AddDecalInteractionCommand"); }

private:
    FPrimitiveSceneProxy* Proxy;
    FDecalInteraction Interaction;
};

class FRemoveDecalCommand final : public FRenderCommand {
public:
    FRemoveDecalCommand(FPrimitiveSceneProxy* proxy, const UDecalComponent* decal) : Proxy(proxy), Decal(decal) {}
    DWORD Execute() override
    {
        RemoveDecal(Proxy, Decal);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("RemoveDecalInteractionCommand"); }

private:
    FPrimitiveSceneProxy* Proxy;
    const UDecalComponent* Decal;
};

static FPrimitiveSceneProxy* GetProxy(const UPrimitiveComponent* component)
{
    return component->SceneInfo ? static_cast<const FPrimitiveSceneInfo*>(component->SceneInfo)->Proxy : nullptr;
}

// 823fdc50
void UPrimitiveComponent::DetachDecal(UDecalComponent* decal)
{
    for (INT i = 0; i < DecalList.Num(); i++) {
        FDecalInteraction* const interaction = static_cast<FDecalInteraction*>(DecalList(i));
        if (interaction && interaction->Decal == decal) {
            delete interaction;
            DecalList.Remove(i, 1);
            break;
        }
    }
    FPrimitiveSceneProxy* const proxy = GetProxy(this);
    if (!proxy)
        return;
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FRemoveDecalCommand>(proxy, decal);
    else
        RemoveDecal(proxy, decal);
}

UBOOL UDecalComponent::IsEnabled() const
{
    return !GEngine || (bStaticDecal ? GEngine->bStaticDecalsEnabled : GEngine->bDynamicDecalsEnabled);
}

// 824f0028
UBOOL UDecalComponent::IsValidComponent() const { return IsEnabled() && !IsPendingKill(); }

// 824efb80: the decal looks along its x axis, the other two turn with DecalRotation. the planes look outwards
void UDecalComponent::UpdateHitFrame()
{
    const FMatrix axes = MakeRotationMatrix(Orientation);
    const FLOAT angle = DecalRotation * DegreesToRadians;
    const FLOAT cosine = std::cos(angle), sine = std::sin(angle);
    const FVector normal = axes.XPlane * -1.f;
    const FVector tangent = (axes.YPlane * cosine + axes.ZPlane * sine) * -1.f;
    const FVector binormal = axes.ZPlane * cosine - axes.YPlane * sine;

    const FLOAT alongTangent = Dot(Location, tangent);
    const FLOAT alongBinormal = Dot(Location, binormal);
    const FLOAT alongNormal = Dot(Location, normal);
    const auto plane = [](const FVector& n, FLOAT w) { return FPlane{n.X, n.Y, n.Z, w}; };
    Planes.Empty(6);
    Planes.AddItem(plane(tangent * -1.f, Width * 0.5f - alongTangent));
    Planes.AddItem(plane(tangent, Width * 0.5f + alongTangent));
    Planes.AddItem(plane(binormal * -1.f, Height * 0.5f - alongBinormal));
    Planes.AddItem(plane(binormal, Height * 0.5f + alongBinormal));
    Planes.AddItem(plane(normal, alongNormal - NearPlane));
    Planes.AddItem(plane(normal * -1.f, FarPlane - alongNormal));

    HitLocation = Location;
    HitNormal = normal;
    HitTangent = tangent;
    HitBinormal = binormal;
}

// 824f11f0: the four corners at the near plane, then those at the far plane
void UDecalComponent::GetFrustumVerts(FVector* verts) const
{
    const FVector side = HitTangent * (Width * 0.5f), up = HitBinormal * (Height * 0.5f);
    for (INT i = 0; i < 2; i++) {
        const FVector middle = Location - HitNormal * (i ? FarPlane : NearPlane);
        verts[i * 4 + 0] = middle + up + side;
        verts[i * 4 + 1] = middle + up - side;
        verts[i * 4 + 2] = middle - up - side;
        verts[i * 4 + 3] = middle - up + side;
    }
}

// 824f10d8
void UDecalComponent::UpdateBounds()
{
    FVector verts[8];
    GetFrustumVerts(verts);
    FBox box = {verts[0], verts[0], 1};
    for (const FVector& v : verts) {
        box.Min = MakeVector(std::min(box.Min.X, v.X), std::min(box.Min.Y, v.Y), std::min(box.Min.Z, v.Z));
        box.Max = MakeVector(std::max(box.Max.X, v.X), std::max(box.Max.Y, v.Y), std::max(box.Max.Z, v.Z));
    }
    Bounds = BoxBounds(box);
}

// 824f1728
void UDecalComponent::CaptureState(FDecalState& state) const
{
    state.DecalComponent = this;
    state.DecalMaterial = DecalMaterial ? DecalMaterial : GEngine->DefaultMaterial;
    const FMatrix axes = MakeRotationMatrix(Orientation);
    state.OrientationVector = axes.XPlane;
    state.HitLocation = HitLocation;
    state.HitNormal = HitNormal;
    state.HitTangent = HitTangent;
    state.HitBinormal = HitBinormal;
    state.Offset = FVector2D{OffsetX, OffsetY};
    state.Extent[0] = Thickness;
    state.Extent[1] = Width;
    state.Extent[2] = Height;
    state.DepthBias = DepthBias;
    state.SlopeScaleDepthBias = SlopeScaleDepthBias;
    state.SortOrder = SortOrder;
    state.Planes = Planes;

    const FLOAT u = TileX / Width, v = TileY / Height;
    const FVector &t = HitTangent, &b = HitBinormal, &n = HitNormal;
    state.Matrices[0] = FMatrix{{t.X * u, b.X * v, n.X, 0.f}, {t.Y * u, b.Y * v, n.Y, 0.f}, {t.Z * u, b.Z * v, n.Z, 0.f}, {0.f, 0.f, 0.f, 1.f}};
    state.Matrices[1] = FMatrix{{-n.X, -n.Y, -n.Z, 0.f}, {t.X, t.Y, t.Z, 0.f}, {b.X, b.Y, b.Z, 0.f}, {HitLocation.X, HitLocation.Y, HitLocation.Z, 1.f}};
    state.Matrices[2] = MatrixInverse(state.Matrices[1]);

    state.HitBone = HitBone;
    state.Filter = Filter;
    state.Modes[0] = FilterMode;
    state.Modes[1] = DepthPriorityGroup;

    BYTE flags = 0;
    const UMaterial* const material = const_cast<UMaterialInstance*>(state.DecalMaterial)->GetMaterial();
    if (material && material->LightingModel == 2 && material->BlendMode != BLEND_Opaque && material->BlendMode != BLEND_Masked)
        flags |= DECAL_Translucent | (material->bUsesDistortion ? DECAL_Distorts : 0);
    flags |= bNoClip ? DECAL_NoClip : 0;
    flags |= bProjectOnBackfaces ? DECAL_ProjectOnBackfaces : 0;
    flags |= bProjectOnBSP ? DECAL_ProjectOnBSP : 0;
    flags |= bProjectOnStaticMeshes ? DECAL_ProjectOnStaticMeshes : 0;
    flags |= bProjectOnSkeletalMeshes ? DECAL_ProjectOnSkeletalMeshes : 0;
    flags |= bProjectOnTerrain ? DECAL_ProjectOnTerrain : 0;
    state.Flags = flags;
}

// 824f0908
void UDecalComponent::AttachReceiver(UPrimitiveComponent* receiver)
{
    if (!receiver->bAcceptsDecals || (!receiver->bAcceptsDecalsDuringGameplay && HasBegunPlay()))
        return;
    AActor* const receiverOwner = receiver->Owner;
    if (((receiverOwner && receiverOwner->bHidden) || receiver->HiddenGame) && !bProjectOnHidden)
        return;
    const UBOOL bInFilter = receiverOwner && Filter.FindItem(receiverOwner) != -1;
    if ((FilterMode == FM_Affect && !bInFilter) || (FilterMode == FM_Ignore && bInFilter))
        return;

    FDecalState state;
    CaptureState(state);
    FDecalRenderData* const data = receiver->GenerateDecalRenderData(&state);
    if (!data)
        return;
    data->InitResources();
    receiver->bIsRefreshingDecals = 1;
    FDecalInteraction* const interaction = new FDecalInteraction;
    interaction->Decal = this;
    interaction->RenderData = data;
    CaptureState(interaction->DecalState);
    receiver->DecalList.AddItem(interaction);
    // 823fd3e0
    if (FPrimitiveSceneProxy* const proxy = GetProxy(receiver)) {
        if (GIsThreadedRendering)
            EnqueueRenderCommand<FAddDecalCommand>(proxy, static_cast<const FDecalInteraction*>(interaction));
        else
            AddDecal(proxy, *interaction);
    }
    receiver->bIsRefreshingDecals = 0;

    FDecalReceiver entry = {};
    entry.Component = receiver;
    entry.RenderData = data;
    DecalReceivers.AddItem(entry);
}

// the parts of the level's own geometry
void UDecalComponent::AttachLevel(const ULevel* level)
{
    for (INT i = 0; i < level->ModelComponents.Num(); i++) {
        UModelComponent* const model = level->ModelComponents(i);
        if (model && model->bAttached && model->Scene == Scene)
            AttachReceiver(model);
    }
}

// 824f04d8, 824f03b8: on the component that was hit, on what the level's designer saved, or on all that the bounds touch
void UDecalComponent::AttachToReceivers()
{
    if (!IsEnabled())
        return;
    UpdateHitFrame();
    if (!DecalMaterial)
        return;
    if (!bStaticDecal)
        SortOrder = ++GLastDecalSortOrder;
    const auto attach = [this](UPrimitiveComponent* component) {
        if (component && component->bAttached && component->Scene == Scene)
            AttachReceiver(component);
    };

    if (HitComponent) {
        attach(HitComponent);
    } else if (GIsGame && !bStaticDecal) {
        UpdateBounds();
        if (bProjectOnBSP) {
            FCheckResult hit;
            if (!GWorld->LevelPointCheck(hit, nullptr, Bounds.Origin, Bounds.BoxExtent))
                for (const FCheckResult* h = &hit; h; h = h->Next)
                    if (h->Level)
                        AttachLevel(h->Level);
        }
    } else if (ReceiverImages.Num() > 0) {
        for (INT i = 0; i < ReceiverImages.Num(); i++)
            attach(ReceiverImages(i));
    } else {
        // a static decal stays in its own level
        const UObject* const level = bStaticDecal && Owner ? Owner->Outer : nullptr;
        UpdateBounds();
        FMemMark mark(GMem);
        FCheckResult levelHit;
        const UBOOL bHitLevel = bProjectOnBSP && !GWorld->LevelPointCheck(levelHit, nullptr, Bounds.Origin, Bounds.BoxExtent);
        FCheckResult* hits = nullptr;
        if (bProjectOnStaticMeshes || bProjectOnSkeletalMeshes || bProjectOnTerrain)
            hits = GWorld->Hash->ActorOverlapCheck(GMem, nullptr, Bounds.Origin, Bounds.SphereRadius);
        for (const FCheckResult* h = hits; h; h = h->Next)
            if (h->Component && (!level || !h->Component->Owner || h->Component->Owner->Outer == level))
                attach(h->Component);
        for (const FCheckResult* h = bHitLevel ? &levelHit : nullptr; h; h = h->Next)
            if (h->Level && (!level || h->Level == level))
                AttachLevel(h->Level);
        mark.Pop();
    }
    ConnectToManager();
}

// 824f0d80
void UDecalComponent::ReleaseReceivers()
{
    for (INT i = 0; i < DecalReceivers.Num(); i++)
        if (DecalReceivers(i).RenderData)
            DeleteDecalRenderData(static_cast<FDecalRenderData*>(DecalReceivers(i).RenderData));
    DecalReceivers.Empty();
    if (!ReleaseResourcesFence)
        ReleaseResourcesFence = new INT(0);
    BeginFence(*static_cast<INT*>(ReleaseResourcesFence));
}

// 824f0b88
void UDecalComponent::DetachFromReceivers()
{
    DisconnectFromManager();
    for (INT i = 0; i < DecalReceivers.Num(); i++)
        if (UPrimitiveComponent*& receiver = DecalReceivers(i).Component) {
            receiver->bIsRefreshingDecals = 1;
            receiver->DetachDecal(this);
            receiver->bIsRefreshingDecals = 0;
            receiver = nullptr;
        }
    ReleaseReceivers();
}

// 824f0318: in the game a static decal waits for BeginPlay
void UDecalComponent::Attach()
{
    if (bStaticDecal && GIsGame) {
        UpdateHitFrame();
    } else {
        DetachFromReceivers();
        AttachToReceivers();
    }
    Super::Attach();
}

// 824f0380
void UDecalComponent::UpdateTransform()
{
    UpdateHitFrame();
    Super::UpdateTransform();
}

// 824f0c28
void UDecalComponent::Detach()
{
    DetachFromReceivers();
    Super::Detach();
}

// 824f1020: a static decal remembers what it is on
void UDecalComponent::PreSave()
{
    if (!bStaticDecal)
        return;
    ReceiverImages.Empty();
    for (INT i = 0; i < DecalReceivers.Num(); i++)
        if (DecalReceivers(i).Component)
            ReceiverImages.AddUniqueItem(DecalReceivers(i).Component);
}

// 824f0eb0
void UDecalComponent::BeginDestroy()
{
    Super::BeginDestroy();
    ReleaseReceivers();
}

// 824f0ee8
UBOOL UDecalComponent::IsReadyForFinishDestroy()
{
    return (!ReleaseResourcesFence || *static_cast<const INT*>(ReleaseResourcesFence) == 0) && DetachFence == 0;
}

// 824f0f10
void UDecalComponent::FinishDestroy()
{
    for (INT i = 0; i < DecalReceivers.Num(); i++)
        delete static_cast<FDecalRenderData*>(DecalReceivers(i).RenderData);
    DecalReceivers.Empty();
    delete static_cast<INT*>(ReleaseResourcesFence);
    ReleaseResourcesFence = nullptr;
    Super::FinishDestroy();
}

// 824f1bf0: old packages have the triangles, they are made again when the decal attaches
void UDecalComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer >= VER_NoDecalRenderData || ar.ArVer < VER_DecalRenderDataArray || !ar.ArIsLoading)
        return;
    INT count = 0;
    ar << count;
    for (INT i = 0; i < count; i++) {
        FDecalRenderData unused;
        ar << unused;
    }
}

// 824f00a0
void UDecalComponent::CheckForErrors()
{
    Super::CheckForErrors();
    const FString ownerName = Owner ? Owner->GetName() : FString(TEXT("None"));
    if (!DecalMaterial)
        GWarn->MapCheck_Add(MCTYPE_WARNING, Owner, *Printf(TEXT("%s::%s : Decal's material is NULL"), *GetName(), *ownerName), MCACTION_NONE,
            TEXT("DecalMaterialNull"));
    else if (const UMaterial* const material = DecalMaterial->GetMaterial(); material && !material->IsA(UDecalMaterial::StaticClass()))
        GWarn->MapCheck_Add(MCTYPE_WARNING, Owner, *Printf(TEXT("%s::%s : Decal's material is not a DecalMaterial"), *GetName(), *ownerName),
            MCACTION_NONE, TEXT("DecalMaterialIsAMaterial"));
}
