// what objects do once they are read from a package.
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnLightMap.h"
#include "UnLinker.h"
#include "UnMath.h"
#include "UnMisc.h"
#include "UnModel.h"
#include "UnSkeletalMesh.h"
#include "UnStaticMesh.h"
#include "UnWorld.h"
#include <algorithm>
#include <cmath>

// 8231ff40
void AActor::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < Attached.Num(); i++)
        if (!Attached(i) || Attached(i)->Base != this || Attached(i)->bDeleteMe)
            Attached.Remove(i--);
    for (INT i = 0; i < Touching.Num(); i++)
        if (!Touching(i) || Touching(i)->bDeleteMe)
            Touching.Remove(i--);
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->Owner = this;

    if (GetLinkerVersion() < 0xf2)
        for (INT i = 0; i < Components.Num(); i++)
            if (UPrimitiveComponent* component = Cast<UPrimitiveComponent>(Components(i))) {
                const UBOOL dynamic = UseCharacterLights || !IsStatic();
                component->LightingChannels.bInitialized = 1;
                component->LightingChannels.Dynamic = dynamic;
                component->LightingChannels.Static = !dynamic;
            }
}

// 823a1ee0
void AWorldInfo::PostLoad()
{
    Super::PostLoad();
    bBlockActors = 1;
}

// 82539938
void USkyLightComponent::PostLoad()
{
    Super::PostLoad();
    CastShadows = 0;
}

// sequences: 8234aa20 is also the start of the other three
void USequenceObject::PostLoad()
{
    if (!ParentSequence)
        ParentSequence = Cast<USequence>(Outer);
    Super::PostLoad();
}

// 82353a98: the duration had another name once
void USeqAct_Delay::PostLoad()
{
    Super::PostLoad();
    const USeqAct_Delay* defaults = static_cast<const USeqAct_Delay*>(Class->GetDefaultObject());
    if (DefaultDuration != defaults->DefaultDuration && Duration == defaults->Duration)
        Duration = DefaultDuration;
}

// 82351670, one function for both
void USeqVar_External::PostLoad()
{
    Super::PostLoad();
    if (ExpectedType)
        ObjColor = static_cast<const USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjColor;
}
void USeqVar_Named::PostLoad()
{
    Super::PostLoad();
    if (ExpectedType)
        ObjColor = static_cast<const USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjColor;
}

// inputs of older files that have no volume are at full volume
static void AddInputVolumes(TArray<FLOAT>& volumes, INT children)
{
    for (INT i = volumes.Num() > 0 ? 0 : volumes.Num(); i < children; i++)
        volumes.InsertItem(1.f, i);
}
// 8246e8e8
void USoundNodeMixer::PostLoad()
{
    Super::PostLoad();
    if (Linker && Linker->ArVer < 0xfc) {
        AddInputVolumes(InputVolume, ChildNodes.Num());
        MarkPackageDirty();
    }
}
// 82471c68
void USoundNodeConcatenator::PostLoad()
{
    Super::PostLoad();
    if (Linker && Linker->ArVer < 0x11c) {
        AddInputVolumes(InputVolume, ChildNodes.Num());
        MarkPackageDirty();
    }
}

// 82407890: the sets of the tracks go to the group
void UInterpGroup::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < InterpTracks.Num(); i++)
        if (!InterpTracks(i))
            InterpTracks.Remove(i--);
    for (INT i = 0; i < InterpTracks.Num(); i++) {
        UInterpTrackAnimControl* track = Cast<UInterpTrackAnimControl>(InterpTracks(i));
        if (!track)
            continue;
        for (INT j = 0; j < track->AnimSets.Num(); j++)
            GroupAnimSets.AddUniqueItem(track->AnimSets(j));
        track->AnimSets.Empty();
    }
}

// 824d6398
void UParticleModuleRequired::PostLoad()
{
    Super::PostLoad();
    if (SubImages_Horizontal < 1)
        SubImages_Horizontal = 1;
    if (SubImages_Vertical < 1)
        SubImages_Vertical = 1;
}

// ---- user interface
static bool IsSet(const FGuid& guid) { return (guid.A | guid.B | guid.C | guid.D) != 0; }
void UUIList::PostLoad()
{
    Super::PostLoad();
    if (IsSet(SelectionOverlayStyle.AssignedStyleID))
        ItemOverlayStyle[2].AssignedStyleID = SelectionOverlayStyle.AssignedStyleID;
}
void UUIComp_ListPresenter::PostLoad()
{
    Super::PostLoad();
    if (!SelectionOverlay)
        return;
    ListItemOverlay[2] = SelectionOverlay;
    ListItemOverlayCoordinates[2] = SelectionOverlayCoordinates;
}

// 822f5078: false when the value does not fit into the range
static UBOOL SetCurrentValue(FUIRangeData& range, FLOAT value)
{
    if (range.MinValue < range.MaxValue)
        value = std::clamp(value, range.MinValue, range.MaxValue);
    if (range.bIntRange)
        value = std::floor(value + 0.5f);
    if (value < range.MinValue || value > range.MaxValue)
        return 0;
    range.CurrentValue = value;
    return 1;
}
void UUISlider::PostLoad()
{
    Super::PostLoad();
    if (MinValue == 0.f && NudgeValue == 0.f && MaxValue == 0.f && !bIntValuesOnly)
        return;
    SliderValue.MinValue = MinValue;
    SliderValue.MaxValue = MaxValue;
    SliderValue.NudgeValue = NudgeValue;
    SliderValue.bIntRange = bIntValuesOnly;
    SetCurrentValue(SliderValue, CurrentValue);
    MinValue = MaxValue = NudgeValue = CurrentValue = 0.f;
    bIntValuesOnly = 0;
}

void UUIStyle_Combo::PostLoad()
{
    Super::PostLoad();
    for (FStyleDataReference* style : { &TextStyle, &ImageStyle }) {
        if (style->SourceStyle && !IsSet(style->SourceStyleID))
            style->SourceStyleID = style->SourceStyle->StyleID;
        if (!style->OwnerStyle)
            style->OwnerStyle = Cast<UUIStyle>(Outer);
    }
}

// an input had one action before it had a list
void UUIState::PostLoad()
{
    Super::PostLoad();
    for (TArray<FInputKeyAction>* actions : { &StateInputActions, &DisabledInputActions })
        for (INT i = 0; i < actions->Num(); i++)
            if ((*actions)(i).ActionToExecute)
                (*actions)(i).ActionsToExecute.AddItem((*actions)(i).ActionToExecute);
}

// ---- components
void UPrimitiveComponent::PostLoad()
{
    Super::PostLoad();
    if (GIsGame && !IsTemplate(this, RF_ClassDefaultObject) && IsUnlit())
        bAcceptsLights = 0;
    if (!HasStaticShadowing()) {
        LightingChannels.BSP = 0;
        LightingChannels.Static = 0;
        LightingChannels.CompositeDynamic = 0;
    }
}

// ---- sounds
void USoundNodeDistanceCrossFade::PostLoad()
{
    Super::PostLoad();
    if (!Linker || GetLinkerVersion() >= 0x127)
        return;
    for (INT i = 0; i < ChildNodes.Num(); i++) {
        FDistanceDatum& input = CrossFadeInput(i);
        const auto make = [this] {
            return static_cast<UDistributionFloat*>(StaticConstructObject(UDistributionFloatUniform::StaticClass(), this));
        };
        input.FadeInDistance.Distribution = make();
        input.FadeOutDistance.Distribution = make();
        input.Volume = 1.f;
    }
    MarkPackageDirty();
}

// ---- matinee
void UInterpTrackAnimControl::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < AnimSeqs.Num(); i++)
        if (AnimSeqs(i).AnimPlayRate < 0.001f)
            AnimSeqs(i).AnimPlayRate = 1.f;
}

// 8240d278, with 8240f150
void UInterpTrackSound::SetTrackToSensibleDefault()
{
    VectorTrack.Points.Empty();
    FInterpCurvePointVector point{};
    point.OutVal = MakeVector(0.5f, 1.f, 1.f);
    VectorTrack.Points.AddItem(point);
}
void UInterpTrackSound::PostLoad()
{
    Super::PostLoad();
    if (GetLinkerVersion() < 0x11f)
        for (INT i = 0; i < Sounds.Num(); i++) {
            if (Sounds(i).Volume == 0.f)
                Sounds(i).Volume = 1.f;
            if (Sounds(i).Pitch == 0.f)
                Sounds(i).Pitch = 1.f;
        }
    if (VectorTrack.Points.Num() <= 0)
        SetTrackToSensibleDefault();
}

// the tabs keep only what still has a curve
void UInterpCurveEdSetup::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < Tabs.Num(); i++)
        for (INT j = Tabs(i).Curves.Num() - 1; j >= 0; j--) {
            const UObject* curve = Tabs(i).Curves(j).CurveObject;
            if (!curve || (!curve->IsA(UDistributionFloat::StaticClass()) && !curve->IsA(UDistributionVector::StaticClass())
                    && !curve->IsA(UInterpTrack::StaticClass())))
                Tabs(i).Curves.Remove(j);
        }
}

// older sequences find the links to the inside by their names
void USequence::PostLoad()
{
    Super::PostLoad();
    for (INT i = SequenceObjects.Num() - 1; i >= 0; i--)
        if (!SequenceObjects(i))
            SequenceObjects.Remove(i);
    if (GetLinkerVersion() >= 0x109)
        return;
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        if (USeqAct_FinishSequence* finish = Cast<USeqAct_FinishSequence>(SequenceObjects(i))) {
            for (INT j = 0; j < OutputLinks.Num(); j++)
                if (appStricmp(*OutputLinks(j).LinkDesc, *finish->OutputLabel) == 0 && OutputLinks(j).LinkedOp != finish) {
                    OutputLinks(j).LinkedOp = finish;
                    MarkPackageDirty();
                }
        } else if (USeqEvent_SequenceActivated* start = Cast<USeqEvent_SequenceActivated>(SequenceObjects(i))) {
            for (INT j = 0; j < InputLinks.Num(); j++)
                if (appStricmp(*InputLinks(j).LinkDesc, *start->InputLabel) == 0 && InputLinks(j).LinkedOp != start) {
                    InputLinks(j).LinkedOp = start;
                    MarkPackageDirty();
                }
        }
    }
}

// ---- the rest
// colors were from 0 to 256
void UParticleModuleUberRainDrops::PostLoad()
{
    Super::PostLoad();
    if (!Linker || GetLinkerVersion() >= 0xf6)
        return;
    constexpr FLOAT scale = 0.003907776f;
    ColorOverLife = ColorOverLife * scale;
    AlphaOverLife *= scale;
    MarkPackageDirty();
}

void UPrefab::PostLoad()
{
    Super::PostLoad();
    for (INT i = PrefabArchetypes.Num() - 1; i >= 0; i--)
        if (!PrefabArchetypes(i))
            PrefabArchetypes.Remove(i);
}

void UUberPostProcessEffect::PostLoad()
{
    Super::PostLoad();
    SceneDPG = 4;
}

void ULevelSummary::PostLoad()
{
    Super::PostLoad();
    const FString title = Localize(TEXT("LevelInfo_0"), TEXT("Title"), Outer ? *Outer->GetName() : TEXT("None"), nullptr, 1);
    if (title.Len())
        Title = title;
}

// the group had pointers before it had references with a guid
void ACoverGroup::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < CoverLinks.Num(); i++)
        if (CoverLinks(i))
            CoverLinkRefs.AddItem({ CoverLinks(i), CoverLinks(i)->NavGuid });
    CoverLinks.Empty();
}

void ASceneCaptureActor::PostLoad()
{
    Super::PostLoad();
    SyncComponents();
}
void ASceneCapture2DActor::SyncComponents()
{
    const USceneCapture2DComponent* capture = Cast<USceneCapture2DComponent>(SceneCapture);
    if (!DrawFrustum || !capture)
        return;
    DrawFrustum->Texture = capture->TextureTarget;
    DrawFrustum->FrustumAngle = capture->FieldOfView;
    DrawFrustum->FrustumStartDist = capture->NearPlane - 50.f < 0.f ? 50.f : capture->NearPlane;
    DrawFrustum->FrustumEndDist = capture->FarPlane - 200.f < 0.f ? 200.f : capture->FarPlane;
    if (capture->TextureTarget)
        DrawFrustum->FrustumAspectRatio = static_cast<FLOAT>(capture->TextureTarget->SizeX) / static_cast<FLOAT>(capture->TextureTarget->SizeY);
}

void UWorld::PostLoad()
{
    Super::PostLoad();
    CurrentLevel = PersistentLevel;
}

static UBOOL IsMaterialUnlit(UMaterialInstance* material)
{
    const UMaterial* base = material ? material->GetMaterial() : nullptr;
    return base && base->LightingModel == MLM_Unlit;
}
// a mesh that has only unlit materials takes no lights
void UStaticMeshComponent::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < LODData.Num(); i++)
        if (LODData(i).LightMap)
            LODData(i).LightMap->InitResources();
    if (!GIsGame || !StaticMesh || HasAnyFlags(RF_ClassDefaultObject))
        return;
    for (INT i = 0; i < StaticMesh->LODModels.Num(); i++) {
        const TArray<FStaticMeshElement>& elements = StaticMesh->LODModels(i).Elements;
        for (INT k = 0; k < elements.Num(); k++)
            if (!IsMaterialUnlit(elements(k).Material))
                return;
    }
    for (INT i = 0; i < Materials.Num(); i++)
        if (Materials(i) && Materials(i)->GetMaterial() && !IsMaterialUnlit(Materials(i)))
            return;
    bAcceptsLights = 0;
}
UBOOL UStaticMeshComponent::IsUnlit() const
{
    if (!StaticMesh)
        return 0;
    for (INT i = 0; i < StaticMesh->LODModels(0).Elements.Num(); i++)
        if (!IsMaterialUnlit(GetElementMaterial(i)))
            return 0;
    return 1;
}

void UModelComponent::PostLoad()
{
    Super::PostLoad();
    GenerateElements();
    TIndirectArray<FModelElement>& elements = ModelElements(this);
    for (INT i = 0; i < elements.Num(); i++)
        if (elements(i).LightMap)
            elements(i).LightMap->InitResources();
}

static void AddPoint(FBox& box, const FVector& point)
{
    if (!box.IsValid) {
        box.Min = box.Max = point;
        box.IsValid = 1;
        return;
    }
    const auto low = [](FLOAT a, FLOAT b) { return a < b ? a : b; };
    const auto high = [](FLOAT a, FLOAT b) { return a < b ? b : a; };
    box.Min = MakeVector(low(box.Min.X, point.X), low(box.Min.Y, point.Y), low(box.Min.Z, point.Z));
    box.Max = MakeVector(high(box.Max.X, point.X), high(box.Max.Y, point.Y), high(box.Max.Z, point.Z));
}
// the edges of the component's nodes, and the triangles of each element in the index buffer of its material
void UModelComponent::GenerateElements()
{
    UModel* const model = static_cast<UModel*>(Model);
    const WORD component = static_cast<WORD>(ComponentIndex);
    Edges.Empty();
    for (INT i = 0; i < model->Edges.Num(); i++) {
        const FMeshEdge& edge = model->Edges(i);
        if (model->Nodes(edge.Faces[0]).ComponentIndex == component
            || (edge.Faces[1] != -1 && model->Nodes(edge.Faces[1]).ComponentIndex == component))
            Edges.AddItem(i);
    }

    for (INT i = 0; i < Elements.Num(); i++) {
        FModelElement& element = ModelElements(this)(i);
        FRawIndexBuffer32* buffer = model->MaterialIndexBuffers.FindRef(element.Material);
        if (!buffer) {
            buffer = new FRawIndexBuffer32;
            model->MaterialIndexBuffers.Set(element.Material, buffer);
        }
        element.IndexBuffer = buffer;
        element.FirstIndex = buffer->Indices.Num();
        element.NumTriangles = 0;
        element.MinVertexIndex = 0xffffffff;
        element.MaxVertexIndex = 0;
        element.BoundingBox = {};
        for (INT n = 0; n < element.Nodes.Num(); n++) {
            const FBspNode& node = model->Nodes(element.Nodes(n));
            const FBspSurf& surf = model->Surfs(node.iSurf);
            if (surf.PolyFlags & 0x4000000)
                continue;
            const DWORD sides = surf.PolyFlags & PF_TwoSided ? 2 : 1;
            for (DWORD side = 0; side < sides; side++) {
                if (ZoneIndex != -1 && node.iZone[1 - side] != ZoneIndex)
                    continue;
                for (INT v = 0; v < node.NumVertices; v++)
                    AddPoint(element.BoundingBox, model->Points(model->Verts(node.iVertPool + v).pVertex));
                const DWORD first = node.iVertexIndex + side * node.NumVertices;
                for (INT v = 2; v < node.NumVertices; v++) {
                    buffer->Indices.AddItem(first);
                    buffer->Indices.AddItem(first + v);
                    buffer->Indices.AddItem(first + v - 1);
                    element.NumTriangles++;
                }
                element.MinVertexIndex = std::min(element.MinVertexIndex, first);
                element.MaxVertexIndex = std::max(element.MaxVertexIndex, first + node.NumVertices - 1);
            }
        }
        buffer->Indices.Shrink();
    }
}

void USoundNodeWave::PostLoad()
{
    Super::PostLoad();
    if (IsTemplate(this, RF_ClassDefaultObject) || !GEngine || !GEngine->Client)
        return;
    if (UAudioDevice* device = GEngine->Client->GetAudioDevice())
        device->Precache(this);
}

// older files used this action for ai too. it becomes the action made for that, which takes its links and its place.
void USeqAct_MoveToActor::PostLoad()
{
    if (!ParentSequence)
        ParentSequence = Cast<USequence>(Outer);
    Super::PostLoad();
    if (GetLinkerVersion() >= 0x109)
        return;

    auto* const action = static_cast<USeqAct_AIMoveToActor*>(
        StaticConstructObject(USeqAct_AIMoveToActor::StaticClass(), Outer, NAME_None, RF_Transactional));
    action->ObjPosX = ObjPosX;
    action->ObjPosY = ObjPosY;
    action->ObjComment = ObjComment;
    action->ObjInstanceVersion = ObjInstanceVersion;

    FSeqOpInputLink& input = action->InputLinks(0);
    input.bDisabled = InputLinks(0).bDisabled;
    input.bDisabledPIE = InputLinks(0).bDisabledPIE;
    input.bHasImpulse = InputLinks(0).bHasImpulse;
    input.LinkedOp = InputLinks(0).LinkedOp;
    FSeqOpOutputLink& output = action->OutputLinks(2);
    output.bDisabled = OutputLinks(0).bDisabled;
    output.bDisabledPIE = OutputLinks(0).bDisabledPIE;
    output.bHasImpulse = OutputLinks(0).bHasImpulse;
    output.LinkedOp = OutputLinks(0).LinkedOp;
    output.Links = OutputLinks(0).Links;
    for (INT i = 0; i < 2; i++) {
        FSeqVarLink& to = action->VariableLinks(i);
        const FSeqVarLink& from = VariableLinks(i);
        to.LinkedVariables = from.LinkedVariables;
        to.LinkVar = from.LinkVar;
        to.CachedProperty = from.CachedProperty;
    }

    for (FObjectIterator it(USequenceOp::StaticClass()); it; ++it) {
        auto* const op = static_cast<USequenceOp*>(*it);
        for (INT i = 0; i < op->OutputLinks.Num(); i++) {
            TArray<FSeqOpOutputInputLink>& links = op->OutputLinks(i).Links;
            for (INT k = 0; k < links.Num(); k++)
                if (links(k).LinkedOp == this) {
                    links(k).LinkedOp = action;
                    op->MarkPackageDirty();
                }
        }
    }
    action->ParentSequence = ParentSequence;
    action->MarkPackageDirty();
    const INT place = ParentSequence->SequenceObjects.FindItem(this);
    if (place != -1) {
        ParentSequence->SequenceObjects(place) = action;
        ParentSequence->MarkPackageDirty();
    }
}
