// the face of a skeletal mesh in each frame: what the FaceFX graph gives goes to the bones, morph targets and materials.
#include <cfloat>
#include <cmath>

#include "EngineClasses.h"
#include "FxActorInstance.h"
#include "FxUnrealNodes.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnMisc.h"

using namespace OC3Ent::Face;

extern UBOOL GIsBenchmarking;

namespace {

constexpr u32 NoClientBone = 0x7fffffff;

FString MakeString(const char* text)
{
    FString result;
    for (const char* c = text; *c; c++)
        result.AppendChar(static_cast<TCHAR>(static_cast<BYTE>(*c)));
    return result;
}

} // namespace

// a morph target of the mesh, 0x14 bytes on the console. 8212f6dc
class FFaceFXMorphTargetProxy : public FxGenericTargetProxy {
    // 8257d220, 8257d260, 8257d318
    FX_DECLARE_CLASS(FFaceFXMorphTargetProxy)
public:
    // 8257d400
    void Copy(FxGenericTargetProxy* other) override
    {
        if (const FFaceFXMorphTargetProxy* const proxy = FxCast<FFaceFXMorphTargetProxy>(other)) {
            Component = nullptr;
            MorphName = proxy->MorphName;
        }
    }
    // 8257d450
    void Update(float value) override
    {
        if (!Component)
            return;
        UMorphTarget* const target = Component->FindMorphTarget(MorphName);
        if (target && (0.f < value || value < 0.f))
            Component->ActiveMorphs.AddItem(FActiveMorph{target, value});
    }
    // 8257d100
    void Destroy() override { this->~FFaceFXMorphTargetProxy(); }

    USkeletalMeshComponent* Component = nullptr; // 0x08
    FName MorphName;                             // 0x0c
};
FX_IMPLEMENT_CLASS(FFaceFXMorphTargetProxy, 0, FxGenericTargetProxy)

// a number of a material of the mesh, 0x1c bytes on the console. 8212f6a8
class FFaceFXMaterialParameterProxy : public FxGenericTargetProxy {
    // 8257ccf8, 8257cd38, 8257cdf8, 8257cd78
    FX_DECLARE_CLASS(FFaceFXMaterialParameterProxy)
public:
    // 8257cee0
    void Copy(FxGenericTargetProxy* other) override
    {
        if (const FFaceFXMaterialParameterProxy* const proxy = FxCast<FFaceFXMaterialParameterProxy>(other)) {
            Component = nullptr;
            Material = nullptr;
            Slot = proxy->Slot;
            ParameterName = proxy->ParameterName;
        }
    }
    // 8257cf40
    void Update(float value) override
    {
        if (Material)
            Material->SetScalarParameterValue(ParameterName, value);
    }
    void Destroy() override { this->~FFaceFXMaterialParameterProxy(); }

    void SetComponent(USkeletalMeshComponent* component);

    USkeletalMeshComponent* Component = nullptr;     // 0x08
    UMaterialInstanceConstant* Material = nullptr;   // 0x0c
    INT Slot = 0;                                    // 0x10
    FName ParameterName;                             // 0x14
};
FX_IMPLEMENT_CLASS(FFaceFXMaterialParameterProxy, 0, FxGenericTargetProxy)

// 8257cf60: a component that uses the material of the mesh gets an instance of its own
void FFaceFXMaterialParameterProxy::SetComponent(USkeletalMeshComponent* component)
{
    Component = component;
    Material = nullptr;
    if (!component)
        return;
    Material = Cast<UMaterialInstanceConstant>(component->GetElementMaterial(Slot));
    const USkeletalMesh* const mesh = component->SkeletalMesh;
    if (Material || !mesh || Slot >= mesh->Materials.Num() || !mesh->Materials(Slot) || component->bDisableFaceFXMaterialInstanceCreation)
        return;
    UMaterialInstanceConstant* const instance = static_cast<UMaterialInstanceConstant*>(
        UObject::StaticConstructObject(UMaterialInstanceConstant::StaticClass(), component));
    instance->Parent = mesh->Materials(Slot);
    instance->InitResources();
    if (component->Materials.Num() <= Slot)
        component->Materials.AddZeroed(Slot - component->Materials.Num() + 1);
    component->Materials(Slot) = instance;
    Material = instance;
}

namespace {

// a proxy of the right kind, made when the node has none
template <class T> T* GetOrMakeProxy(FxGenericTargetNode* node)
{
    if (T* const proxy = FxCast<T>(node->GetProxy()))
        return proxy;
    T* const proxy = FxNew<T>();
    node->SetProxy(proxy);
    node->SetShouldRelink(true);
    return proxy;
}

template <class T, class Function> void ForEachNode(const FxFaceGraph& graph, Function function)
{
    FxFaceGraphNode* const* const end = graph.End(T::StaticClass());
    for (FxFaceGraphNode* const* node = graph.Begin(T::StaticClass()); node != end; ++node)
        if (*node && (*node)->GetClassDesc() && (*node)->GetClassDesc()->IsKindOf(T::StaticClass()))
            function(static_cast<T*>(*node));
}

// the bones of the actor are found in the mesh by name
void LinkBones(FxActor& actor, USkeletalMesh* mesh)
{
    const TArray<FMeshBone>& bones = RefSkeleton(mesh);
    for (u32 i = 0; i < actor.MasterBoneList.Entries.Size; i++) {
        const FName name(*MakeString(actor.MasterBoneList.Entries[i].RefBone.GetName().GetAsCstr()), FNAME_Find);
        actor.MasterBoneList.SetClientIndex(i, NoClientBone);
        for (INT bone = 0; bone < bones.Num(); bone++)
            if (bones(bone).Name == name)
                actor.MasterBoneList.SetClientIndex(i, static_cast<u32>(bone));
    }
    actor.SetNeedsClientLink(false);
}

bool IsNearlyNothing(float value) { return -FLT_EPSILON < value && value < FLT_EPSILON; }

FxQuat Multiply(const FxQuat& a, const FxQuat& b)
{
    return {a.W * b.W - a.X * b.X - a.Y * b.Y - a.Z * b.Z, a.W * b.X + a.X * b.W + a.Y * b.Z - a.Z * b.Y,
            a.W * b.Y - a.X * b.Z + a.Y * b.W + a.Z * b.X, a.W * b.Z + a.X * b.Y - a.Y * b.X + a.Z * b.W};
}

// between two rotations along the shorter way. from is turned around when that is the longer one
FxQuat Interpolate(FxQuat& from, const FxQuat& to, float alpha)
{
    const auto square = [](float value) { return value * value; };
    if (square(from.W + to.W) + square(from.X + to.X) + square(from.Y + to.Y) + square(from.Z + to.Z)
        < square(from.W - to.W) + square(from.X - to.X) + square(from.Y - to.Y) + square(from.Z - to.Z))
        from = {-from.W, -from.X, -from.Y, -from.Z};
    const float cosine = from.W * to.W + from.X * to.X + from.Y * to.Y + from.Z * to.Z;
    float a = 1.f - alpha;
    float b = alpha;
    if (!(0.55f < cosine)) {
        const float angle = std::acos(cosine);
        const float inverseSine = 1.f / std::sin(angle);
        a = std::sin((1.f - alpha) * angle) * inverseSine;
        b = std::sin(alpha * angle) * inverseSine;
    }
    return {from.W * a + to.W * b, from.X * a + to.X * b, from.Y * a + to.Y * b, from.Z * a + to.Z * b};
}

// in FaceFX the y axis points the other way
FBoneAtom MakeAtom(const FxVec3& position, const FxQuat& rotation)
{
    return {MakeQuat(rotation.X, -rotation.Y, rotation.Z, rotation.W), MakeVector(position.X, -position.Y, position.Z), 1.f};
}

// the reference bone moved by every pose that is on
FBoneAtom GetBoneAtom(const FxMasterBoneList& list, const FxMasterBoneListEntry& entry)
{
    FxVec3 position = entry.RefBone.Pos;
    FxQuat total = entry.RefBone.Rot;
    FxQuat reference = entry.RefBone.Rot;
    for (u32 i = 0; i < entry.Links.Size; i++) {
        const FxBoneLink& link = entry.Links[i];
        const float value = list.NodeValues[link.NodeIndex];
        if (IsNearlyNothing(value))
            continue;
        position = {position.X + link.Offset.Pos.X * value, position.Y + link.Offset.Pos.Y * value, position.Z + link.Offset.Pos.Z * value};
        total = Multiply(total, Multiply(entry.InvRefBoneRot, Interpolate(reference, link.Offset.Rot, value)));
    }
    const float squareSum = total.W * total.W + total.X * total.X + total.Y * total.Y + total.Z * total.Z;
    if (!IsNearlyNothing(squareSum - 1.f)) {
        const float length = std::sqrt(squareSum);
        if (length < FLT_EPSILON) {
            total = {1.f, 0.f, 0.f, 0.f};
        } else {
            const float scale = 1.f / length;
            total = {total.W * scale, total.X * scale, total.Y * scale, total.Z * scale};
        }
    }
    return MakeAtom(position, total);
}

} // namespace

// 823ee668
void USkeletalMeshComponent::UpdateFaceFX(TArray<FBoneAtom>& atoms, UBOOL bTickFaceFX)
{
    FxActorInstance* const instance = static_cast<FxActorInstance*>(FaceFXActorInstance);
    if (!instance || !instance->Actor)
        return;
    FxActor& actor = *instance->Actor;
    if (bTickFaceFX) {
        // a face at rest stays as it is
        if (instance->Player.State == PS_Stopped && !instance->TickWhenStopped && !actor.Unknown09)
            return;
        // the sound leads when there is one
        FLOAT audioTime = -1.f;
        UAudioComponent* const audio = CachedFaceFXAudioComp;
        if (audio && audio->SoundCue && audio->PlaybackTime != 0.f && !audio->bFinished && !GIsBenchmarking)
            audioTime = audio->PlaybackTime;
        const DOUBLE time = Owner && Owner->WorldInfo ? static_cast<DOUBLE>(Owner->WorldInfo->TimeSeconds) : appSeconds();
        const u32 state = instance->Tick(time, audioTime);
        if (state == PS_StartAudio) {
            if (CachedFaceFXAudioComp && CachedFaceFXAudioComp->SoundCue) {
                CachedFaceFXAudioComp->SubtitlePriority = 10000.f;
                CachedFaceFXAudioComp->Play();
            }
        } else if (state == PS_Stopped) {
            StopFaceFXAnim();
        }
    }
    const bool relink = actor.NeedsClientLink;
    if (relink)
        LinkBones(actor, SkeletalMesh);
    instance->BeginFrame();

    ForEachNode<FUnrealFaceFXMorphNode>(actor.FaceGraph, [&](FUnrealFaceFXMorphNode* node) {
        FFaceFXMorphTargetProxy* const proxy = GetOrMakeProxy<FFaceFXMorphTargetProxy>(node);
        if (!proxy)
            return;
        if (node->ShouldRelink() || relink) {
            proxy->MorphName = FName(*MakeString(node->GetUserProperty(0).GetStringProperty().GetData()));
            node->SetShouldRelink(false);
        }
        proxy->Component = this;
        node->UpdateTarget();
    });
    ForEachNode<FUnrealFaceFXMaterialParameterNode>(actor.FaceGraph, [&](FUnrealFaceFXMaterialParameterNode* node) {
        FFaceFXMaterialParameterProxy* const proxy = GetOrMakeProxy<FFaceFXMaterialParameterProxy>(node);
        if (!proxy)
            return;
        if (node->ShouldRelink() || relink) {
            proxy->Slot = static_cast<INT>(node->GetUserProperty(0).IntegerProperty);
            proxy->ParameterName = FName(*MakeString(node->GetUserProperty(1).GetStringProperty().GetData()));
            node->SetShouldRelink(false);
        }
        proxy->SetComponent(this);
        node->UpdateTarget();
    });

    FxMasterBoneList& list = actor.MasterBoneList;
    u32 index = 0;
    FxFaceGraphNode* const* const end = actor.FaceGraph.End(FxBonePoseNode::StaticClass());
    for (FxFaceGraphNode* const* node = actor.FaceGraph.Begin(FxBonePoseNode::StaticClass()); node != end; ++node)
        list.NodeValues[index++] = (*node)->GetValue();

    for (u32 i = 0; i < list.Entries.Size; i++) {
        const FxMasterBoneListEntry& entry = list.Entries[i];
        if (entry.ClientIndex == NoClientBone)
            continue;
        FBoneAtom& atom = atoms(static_cast<INT>(entry.ClientIndex));
        FBoneAtom pose = GetBoneAtom(list, entry);
        if (FaceFXBlendMode != FXBM_Additive) {
            atom = pose;
            continue;
        }
        // only what the face adds to its reference pose
        NormalizeQuat(pose.Rotation);
        FBoneAtom reference = MakeAtom(entry.RefBone.Pos, entry.RefBone.Rot);
        NormalizeQuat(reference.Rotation);
        atom.Rotation = pose.Rotation * Inverse(reference.Rotation) * atom.Rotation;
        atom.Translation = atom.Translation + (pose.Translation - reference.Translation);
        atom.Scale += pose.Scale - reference.Scale;
        NormalizeQuat(atom.Rotation);
    }
    instance->EndFrame();
}

void ClearFaceFXRegisters();

// part of FEngineLoop::PreInit: FaceFX takes its memory from the engine's heap, and learns of the two classes above
void InitFaceFX()
{
    constexpr s32 givenFunctions = 2;
    const auto allocate = [](size_t size) { return appMalloc(static_cast<DWORD>(size)); };
    const auto release = [](void* memory, size_t) { appFree(memory); };
    const FxMemoryAllocationPolicy policy(givenFunctions, 0, allocate, allocate, release);
    FxSDKStartup(&policy);
    FFaceFXMaterialParameterProxy::StaticClass();
    FFaceFXMorphTargetProxy::StaticClass();
}

// part of FEngineLoop::Exit. the names of the registers go first, they use FaceFX's memory
void ShutDownFaceFX()
{
    ClearFaceFXRegisters();
    FxSDKShutdown();
}
