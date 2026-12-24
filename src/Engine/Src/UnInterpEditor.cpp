// how a matinee is shown in the editor: the icon of a track, its keys along the time, the path of a movement in the world, and the
// keys as the curve editor sees them.
#include "EngineNames.h"
#include "FxActor.h"
#include "UnAnim.h"
#include "UnCanvas.h"
#include "UnInterpCurve.h"
#include "UnInterpKeys.h"
#include "UnMatrix.h"
#include "UnParticle.h"
#include "UnWorld.h"
#include <cmath>

UObject* StaticLoadObject(UClass* c, UObject* outer, const TCHAR* path);

// 8212fd20, a key of a track
class HInterpTrackKeypointProxy final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HInterpTrackKeypointProxy, HHitProxy) // 82580de0
    HInterpTrackKeypointProxy(UInterpGroup* group, INT trackIndex, INT keyIndex) : HHitProxy(2), Group(group), TrackIndex(trackIndex), KeyIndex(keyIndex) {}

    UInterpGroup* Group; // 0x10
    INT TrackIndex;      // 0x14
    INT KeyIndex;        // 0x18
};
// 8212fd30, the end of a tangent of a key
class HInterpTrackKeyHandleProxy final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HInterpTrackKeyHandleProxy, HHitProxy) // 82580e50
    HInterpTrackKeyHandleProxy(UInterpGroup* group, INT trackIndex, INT keyIndex, UBOOL arriving)
        : HHitProxy(2), Group(group), TrackIndex(trackIndex), KeyIndex(keyIndex), bArriving(arriving) {}

    UInterpGroup* Group; // 0x10
    INT TrackIndex;      // 0x14
    INT KeyIndex;        // 0x18
    UBOOL bArriving;     // 0x1c
};

static FColor Opaque(BYTE r, BYTE g, BYTE b)
{
    FColor color;
    color.R = r;
    color.G = g;
    color.B = b;
    color.A = 255;
    return color;
}
static const FColor KeySelectedColor = Opaque(255, 128, 0); // 82bc16a8
static const FColor KeyLabelColor = Opaque(225, 225, 225);  // 82bc16ac
static const FColor BlackColor = Opaque(0, 0, 0);
static const FColor WhiteColor = Opaque(255, 255, 255);

static UBOOL IsKeySelected(const TArray<FInterpEdSelKey>& selectedKeys, const UInterpGroup* group, INT trackIndex, INT keyIndex)
{
    for (INT i = 0; i < selectedKeys.Num(); i++) {
        const FInterpEdSelKey& key = selectedKeys(i);
        if (key.Group == group && key.TrackIndex == trackIndex && key.KeyIndex == keyIndex)
            return 1;
    }
    return 0;
}

static UMaterial* LoadTrackIcon(const TCHAR* path) { return static_cast<UMaterial*>(StaticLoadObject(UMaterial::StaticClass(), nullptr, path)); }
// 82581ff8
UMaterial* UInterpTrackFloatBase::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Float_Mat")); }
// 82582180
UMaterial* UInterpTrackVectorBase::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Vector_Mat")); }
// 82581e68
UMaterial* UInterpTrackMove::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Move_Mat")); }
// 825824b8
UMaterial* UInterpTrackEvent::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Event_Mat")); }
// 825829b8
UMaterial* UInterpTrackDirector::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Director_Mat")); }
// 82584170
UMaterial* UInterpTrackAnimControl::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Anim_Mat")); }
UMaterial* UInterpTrackFaceFX::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Anim_Mat")); }
// 82584c80
UMaterial* UInterpTrackSound::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Sound_Mat")); }
// 82584e80
UMaterial* UInterpTrackFade::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Fade_Mat")); }
// 82584d80
UMaterial* UInterpTrackSlomo::GetTrackIcon() { return LoadTrackIcon(TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Slomo_Mat")); }

// what is drawn in this scope belongs to one key, when somebody asks for hit proxies at all
namespace {
struct FKeyProxyScope {
    FKeyProxyScope(FCanvas* canvas, UInterpGroup* group, INT trackIndex, INT keyIndex) : Canvas(canvas)
    {
        if (Canvas->HitProxyConsumer)
            Canvas->SetHitProxy(new HInterpTrackKeypointProxy(group, trackIndex, keyIndex));
    }
    ~FKeyProxyScope()
    {
        if (Canvas->HitProxyConsumer)
            Canvas->SetHitProxy(nullptr);
    }
    FCanvas* Canvas;
};
} // namespace

static void FillRect(FCanvas* canvas, INT x, FLOAT y, INT sizeX, FLOAT sizeY, const FColor& color)
{
    DrawTile(canvas, static_cast<FLOAT>(x), y, static_cast<FLOAT>(sizeX), sizeY, 0.f, 0.f, 1.f, 1.f, MakeLinearColor(color), nullptr, 1);
}
// a key that lasts for a time
static void DrawKeyBar(FCanvas* canvas, INT startPixel, INT endPixel, INT trackHeight, const FColor& border, const FColor& fill)
{
    FillRect(canvas, startPixel, 5.f, endPixel - startPixel + 1, static_cast<FLOAT>(trackHeight) - 10.f, border);
    FillRect(canvas, startPixel + 1, 6.f, endPixel - startPixel - 1, static_cast<FLOAT>(trackHeight) - 10.f - 2.f, fill);
}
// the name of a key stands on its lower edge, with a shadow
static void DrawKeyLabel(FCanvas* canvas, INT keyPixel, INT trackHeight, const FString& label)
{
    INT width, height;
    StringSize(GEngine->SmallFont, width, height, TEXT("%s"), *label);
    const FLOAT x = static_cast<FLOAT>(keyPixel + 2), y = static_cast<FLOAT>(trackHeight - height - 5);
    DrawString(canvas, x + 1.f, y + 1.f, *label, GEngine->SmallFont, MakeLinearColor(BlackColor));
    DrawString(canvas, x, y, *label, GEngine->SmallFont, MakeLinearColor(KeyLabelColor));
}

// 82580ec0
void UInterpTrack::DrawTrack(FCanvas* canvas, INT trackIndex, INT, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<FInterpEdSelKey>& selectedKeys)
{
    auto* const group = static_cast<UInterpGroup*>(Outer);
    const FVector2D zero{};
    const auto triangle = [&](INT x, INT bottom, INT halfWidth, INT top, const FColor& color) {
        const auto point = [](INT px, INT py) { return FVector2D{static_cast<FLOAT>(px), static_cast<FLOAT>(py)}; };
        DrawTriangle2D(canvas, point(x - halfWidth, bottom), zero, point(x + halfWidth, bottom), zero, point(x, top), zero, MakeLinearColor(color), 0);
    };
    const INT count = GetNumKeyframes();
    for (INT i = 0; i < count; i++) {
        const INT keyPixel = static_cast<INT>((GetKeyframeTime(i) - startTime) * pixelsPerSec);
        const UBOOL selected = IsKeySelected(selectedKeys, group, trackIndex, i);
        const FColor keyColor = GetKeyframeColor(i);
        FKeyProxyScope proxy(canvas, group, trackIndex, i);
        if (selected)
            triangle(keyPixel, trackHeight - 4, 8, trackHeight - 13, KeySelectedColor);
        triangle(keyPixel, trackHeight - 5, 6, trackHeight - 11, keyColor);
    }
}

// 82582280
void UInterpTrackEvent::DrawTrack(FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec,
                                  TArray<FInterpEdSelKey>& selectedKeys)
{
    Super::DrawTrack(canvas, trackIndex, trackWidth, trackHeight, startTime, pixelsPerSec, selectedKeys);
    for (INT i = 0; i < EventTrack.Num(); i++)
        DrawKeyLabel(canvas, static_cast<INT>((EventTrack(i).Time - startTime) * pixelsPerSec), trackHeight, EventTrack(i).EventName.ToString());
}

// 825825b8: every cut to an other group as a bar in the colour of that group
void UInterpTrackDirector::DrawTrack(FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec,
                                     TArray<FInterpEdSelKey>& selectedKeys)
{
    auto* const group = static_cast<UInterpGroup*>(Outer);
    auto* const data = static_cast<UInterpData*>(group->Outer);
    for (INT i = 0; i < CutTrack.Num(); i++) {
        const FDirectorTrackCut& cut = CutTrack(i);
        const FLOAT endTime = i < CutTrack.Num() - 1 ? SelectMin(data->InterpLength, CutTrack(i + 1).Time) : data->InterpLength;
        const INT groupIndex = data->FindGroupByName(cut.TargetCamGroup);
        if (groupIndex == -1 || cut.TargetCamGroup == group->GroupName)
            continue;
        const INT startPixel = static_cast<INT>((cut.Time - startTime) * pixelsPerSec);
        const INT endPixel = static_cast<INT>((endTime - startTime) * pixelsPerSec);
        FillRect(canvas, startPixel, 5.f, endPixel - startPixel, static_cast<FLOAT>(trackHeight) - 10.f, data->InterpGroups(groupIndex)->GroupColor);
    }
    Super::DrawTrack(canvas, trackIndex, trackWidth, trackHeight, startTime, pixelsPerSec, selectedKeys);
    for (INT i = 0; i < CutTrack.Num(); i++)
        DrawKeyLabel(canvas, static_cast<INT>((CutTrack(i).Time - startTime) * pixelsPerSec), trackHeight, CutTrack(i).TargetCamGroup.ToString());
}

// 82582ab8
void UInterpTrackAnimControl::DrawTrack(FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec,
                                        TArray<FInterpEdSelKey>& selectedKeys)
{
    auto* const group = static_cast<UInterpGroup*>(Outer);
    auto* const data = static_cast<UInterpData*>(group->Outer);
    for (INT i = 0; i < AnimSeqs.Num(); i++) {
        const FAnimControlTrackKey& key = AnimSeqs(i);
        const FLOAT keyTime = key.StartTime;
        FLOAT length = 0.f, endTime = keyTime;
        const UAnimSequence* const sequence = FindAnimSequenceFromName(key.AnimSeqName);
        if (sequence) {
            length = (sequence->SequenceLength - (key.AnimEndOffset + key.AnimStartOffset)) / key.AnimPlayRate;
            if (length - 0.01f < 0.f)
                length = 0.01f;
            endTime = length + keyTime;
        }
        // a loop goes on up to the next key
        FLOAT loopEndTime = data->InterpLength;
        if (i < AnimSeqs.Num() - 1) {
            loopEndTime = AnimSeqs(i + 1).StartTime;
            endTime = SelectMin(endTime, loopEndTime);
        }
        const INT startPixel = static_cast<INT>((keyTime - startTime) * pixelsPerSec);
        const INT endPixel = static_cast<INT>((endTime - startTime) * pixelsPerSec);
        const FColor border = IsKeySelected(selectedKeys, group, trackIndex, i) ? KeySelectedColor : BlackColor;
        if (sequence && key.bLooping) {
            const INT loopEndPixel = static_cast<INT>(std::ceil((loopEndTime - startTime) * pixelsPerSec));
            FillRect(canvas, startPixel, 5.f, loopEndPixel - startPixel, static_cast<FLOAT>(trackHeight) - 10.f, BlackColor);
            FillRect(canvas, startPixel + 1, 6.f, loopEndPixel - startPixel - 1, static_cast<FLOAT>(trackHeight) - 10.f - 2.f, Opaque(0, 75, 150));
            for (FLOAT time = length + endTime; time < loopEndTime; time += length) {
                const FLOAT x = static_cast<FLOAT>(static_cast<INT>((time - startTime) * pixelsPerSec));
                DrawLine2D(canvas, FVector2D{x, 7.f}, FVector2D{x, static_cast<FLOAT>(trackHeight - 7)}, MakeLinearColor(BlackColor));
            }
        }
        FKeyProxyScope proxy(canvas, group, trackIndex, i);
        DrawKeyBar(canvas, startPixel, endPixel, trackHeight, border, Opaque(0, 100, 200));
    }
    UInterpTrack::DrawTrack(canvas, trackIndex, trackWidth, trackHeight, startTime, pixelsPerSec, selectedKeys);
    for (INT i = 0; i < AnimSeqs.Num(); i++) {
        const FAnimControlTrackKey& key = AnimSeqs(i);
        FString label = key.AnimSeqName.ToString();
        const UAnimSequence* const sequence = FindAnimSequenceFromName(key.AnimSeqName);
        if (sequence && IsKeySelected(selectedKeys, group, trackIndex, i)) {
            if (key.AnimStartOffset > 0.f || key.AnimEndOffset > 0.f)
                label += *Printf(TEXT(" (%2.2f->%2.2f)"), key.AnimStartOffset, sequence->SequenceLength - key.AnimEndOffset);
            if (key.AnimPlayRate != 1.f)
                label += *Printf(TEXT(" x%2.2f"), key.AnimPlayRate);
        }
        FKeyProxyScope proxy(canvas, group, trackIndex, i);
        DrawKeyLabel(canvas, static_cast<INT>((key.StartTime - startTime) * pixelsPerSec), trackHeight, label);
    }
}

// the length of an animation of a face, 0 when the actor does not have it
static FLOAT GetFaceAnimLength(const UFaceFXAsset* asset, const FFaceFXTrackKey& key)
{
    using namespace OC3Ent::Face;
    const auto name = [](const FString& text) {
        TArray<char> ansi;
        for (const TCHAR* c = *text; *c; c++)
            ansi.AddItem(static_cast<char>(*c));
        ansi.AddItem(0);
        return FxName(&ansi(0));
    };
    auto* const actor = static_cast<FxActor*>(asset->FaceFXActor);
    const u32 groupIndex = actor->FindAnimGroup(name(key.FaceFXGroupName));
    if (groupIndex == 0xffffffff)
        return 0.f;
    const FxAnimGroup& group = actor->GetAnimGroup(groupIndex);
    const FxName animName = name(key.FaceFXSeqName);
    for (u32 i = 0; i < group.Anims.Length(); i++)
        if (group.Anims[i].GetName() == animName)
            return group.Anims[i].EndTime - group.Anims[i].StartTime;
    return 0.f;
}

// 82583700
void UInterpTrackFaceFX::DrawTrack(FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec,
                                   TArray<FInterpEdSelKey>& selectedKeys)
{
    auto* const group = static_cast<UInterpGroup*>(Outer);
    for (INT i = 0; i < FaceFXSeqs.Num(); i++) {
        const FFaceFXTrackKey& key = FaceFXSeqs(i);
        FLOAT endTime = key.StartTime;
        if (CachedActorFXAsset)
            endTime += GetFaceAnimLength(CachedActorFXAsset, key);
        if (i < FaceFXSeqs.Num() - 1)
            endTime = SelectMin(endTime, FaceFXSeqs(i + 1).StartTime);
        const INT startPixel = static_cast<INT>((key.StartTime - startTime) * pixelsPerSec);
        const INT endPixel = static_cast<INT>((endTime - startTime) * pixelsPerSec);
        DrawKeyBar(canvas, startPixel, endPixel, trackHeight, IsKeySelected(selectedKeys, group, trackIndex, i) ? KeySelectedColor : BlackColor, Opaque(0, 150, 220));
    }
    Super::DrawTrack(canvas, trackIndex, trackWidth, trackHeight, startTime, pixelsPerSec, selectedKeys);
    for (INT i = 0; i < FaceFXSeqs.Num(); i++) {
        const FFaceFXTrackKey& key = FaceFXSeqs(i);
        FKeyProxyScope proxy(canvas, group, trackIndex, i);
        DrawKeyLabel(canvas, static_cast<INT>((key.StartTime - startTime) * pixelsPerSec), trackHeight, Printf(TEXT("%s.%s"), *key.FaceFXGroupName, *key.FaceFXSeqName));
    }
}

// 82584270
void UInterpTrackSound::DrawTrack(FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec,
                                  TArray<FInterpEdSelKey>& selectedKeys)
{
    auto* const group = static_cast<UInterpGroup*>(Outer);
    for (INT i = 0; i < Sounds.Num(); i++) {
        const FSoundTrackKey& key = Sounds(i);
        FLOAT endTime = key.Time;
        if (key.Sound)
            endTime += key.Sound->GetCueDuration();
        if (i < Sounds.Num() - 1)
            endTime = SelectMin(endTime, Sounds(i + 1).Time);
        const INT startPixel = static_cast<INT>((key.Time - startTime) * pixelsPerSec);
        const INT endPixel = static_cast<INT>((endTime - startTime) * pixelsPerSec);
        DrawKeyBar(canvas, startPixel, endPixel, trackHeight, IsKeySelected(selectedKeys, group, trackIndex, i) ? KeySelectedColor : BlackColor, Opaque(0, 200, 100));
    }
    UInterpTrack::DrawTrack(canvas, trackIndex, trackWidth, trackHeight, startTime, pixelsPerSec, selectedKeys);
    for (INT i = 0; i < Sounds.Num(); i++) {
        const FSoundTrackKey& key = Sounds(i);
        FString label(TEXT("None"));
        if (key.Sound) {
            label = key.Sound->GetName();
            if (key.Volume != 1.f)
                label += *Printf(TEXT(" v%2.2f"), key.Volume);
            if (key.Pitch != 1.f)
                label += *Printf(TEXT(" p%2.2f"), key.Pitch);
        }
        FKeyProxyScope proxy(canvas, group, trackIndex, i);
        DrawKeyLabel(canvas, static_cast<INT>((key.Time - startTime) * pixelsPerSec), trackHeight, label);
    }
}

// 82581350: the path, a point for every key, and the tangents of the selected keys
void UInterpTrackMove::Render3DTrack(UInterpTrackInst* trackInst, const FSceneView*, FPrimitiveDrawInterface* pdi, INT trackIndex, const FColor& trackColor,
                                     TArray<FInterpEdSelKey>& selectedKeys)
{
    if (PosTrack.Points.Num() == 0 || bHide3DTrack)
        return;
    const UBOOL hitTesting = pdi->IsHitTesting();
    auto* const group = static_cast<UInterpGroup*>(Outer);
    const auto locationAt = [&](FLOAT time) {
        FVector position{};
        FRotator rotation{};
        GetLocationAtTime(trackInst, time, position, rotation);
        return position;
    };

    FLOAT oldTime = 0.f;
    for (INT i = 0; i < PosTrack.Points.Num(); i++) {
        const FLOAT newTime = PosTrack.Points(i).InVal;
        const FVector keyPosition = locationAt(newTime);
        if (i > 0) {
            const INT steps = static_cast<INT>(std::ceil((newTime - oldTime) * 10.f));
            const FLOAT stepTime = (newTime - oldTime) / static_cast<FLOAT>(steps);
            FVector oldPosition = locationAt(oldTime);
            if (PosTrack.Points(i - 1).InterpMode == CIM_Constant) {
                DrawDashedLine(pdi, oldPosition, keyPosition, trackColor, 20.f, SDPG_Foreground);
            } else {
                for (INT step = 1; step < steps + 1; step++) {
                    const FVector position = locationAt(static_cast<FLOAT>(step) * stepTime + oldTime);
                    pdi->DrawLine(oldPosition, position, MakeLinearColor(trackColor), SDPG_Foreground);
                    if (step != steps)
                        pdi->DrawPoint(position, MakeLinearColor(trackColor), 3.f, SDPG_Foreground);
                    oldPosition = position;
                }
            }
        }
        oldTime = newTime;
    }

    for (INT i = 0; i < PosTrack.Points.Num(); i++) {
        const UBOOL selected = IsKeySelected(selectedKeys, group, trackIndex, i);
        FVector position{};
        FRotator rotation{};
        GetLocationAtTime(trackInst, PosTrack.Points(i).InVal, position, rotation);
        const FMatrix reference = GetMoveRefFrame(static_cast<UInterpTrackInstMove*>(trackInst));
        const FColor keyColor = selected ? KeySelectedColor : trackColor;

        if (hitTesting)
            pdi->SetHitProxy(new HInterpTrackKeypointProxy(group, trackIndex, i));
        pdi->DrawPoint(position, MakeLinearColor(keyColor), 6.f, SDPG_Foreground);
        if (bShowArrowAtKeys) {
            FMatrix scale{};
            scale.XPlane.X = scale.YPlane.Y = scale.ZPlane.Z = 16.f;
            scale.WPlane.W = 1.f;
            DrawDirectionalArrow(pdi, scale * MakeRotationTranslationMatrix(rotation, position), keyColor, 3.f, 1.f, SDPG_Foreground);
        }
        if (hitTesting)
            pdi->SetHitProxy(nullptr);

        // only the first of several actors of a group shows the tangents
        auto* const groupInst = static_cast<UInterpGroupInst*>(trackInst->Outer);
        auto* const action = static_cast<USeqAct_Interp*>(groupInst->Outer);
        UInterpGroupInst* firstInst = nullptr;
        for (INT j = 0; group && !firstInst && j < action->GroupInst.Num(); j++)
            if (action->GroupInst(j)->Group == group)
                firstInst = action->GroupInst(j);
        if (!selected || groupInst != firstInst)
            continue;
        const FVector arrive = PosTrack.Points(i).ArriveTangent, leave = PosTrack.Points(i).LeaveTangent;
        const auto drawHandle = [&](const FVector& handle, UBOOL arriving) {
            pdi->DrawLine(position, handle, MakeLinearColor(WhiteColor), SDPG_Foreground);
            if (hitTesting)
                pdi->SetHitProxy(new HInterpTrackKeyHandleProxy(group, trackIndex, i, arriving));
            pdi->DrawPoint(handle, MakeLinearColor(WhiteColor), 5.f, SDPG_Foreground);
            if (hitTesting)
                pdi->SetHitProxy(nullptr);
        };
        if (i > 0 && IsCurveMode(GetKeyInterpMode(i - 1)))
            drawHandle(position - TransformNormal(reference, arrive * 0.5f), 1);
        if (i < PosTrack.Points.Num() - 1 && IsCurveMode(GetKeyInterpMode(i)))
            drawHandle(position + TransformNormal(reference, leave * 0.5f), 0);
    }
}

// ---- the curve editor
static FLOAT& Component(FVector& v, INT sub) { return sub == 0 ? v.X : sub == 1 ? v.Y : v.Z; }
static FLOAT LowestOf(const FVector& v) { return SelectMin(SelectMin(v.X, v.Y), v.Z); }
static FLOAT HighestOf(const FVector& v) { return SelectMax(SelectMax(v.X, v.Y), v.Z); }

// 82586138
INT UInterpTrackFloatBase::GetNumKeys() { return FloatTrack.Points.Num(); }
INT UInterpTrackFloatBase::GetNumSubCurves() { return 1; }
// 82585e98
FLOAT UInterpTrackFloatBase::GetKeyIn(INT key) { return FloatTrack.Points(key).InVal; }
// 82585eb0
FLOAT UInterpTrackFloatBase::GetKeyOut(INT, INT key) { return FloatTrack.Points(key).OutVal; }
// 82585f90
FLOAT UInterpTrackFloatBase::EvalSub(INT, FLOAT time) { return EvalCurve(FloatTrack, time); }
// 82585f48
BYTE UInterpTrackFloatBase::GetKeyInterpMode(INT key) { return FloatTrack.Points(key).InterpMode; }
// 82585f68
void UInterpTrackFloatBase::GetTangents(INT, INT key, FLOAT& arrive, FLOAT& leave)
{
    arrive = FloatTrack.Points(key).ArriveTangent;
    leave = FloatTrack.Points(key).LeaveTangent;
}
// 82585ed0
void UInterpTrackFloatBase::GetInRange(FLOAT& minIn, FLOAT& maxIn) { GetCurveTimeRange(FloatTrack, minIn, maxIn); }
// 82585f20
void UInterpTrackFloatBase::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    minOut = maxOut = 0.f;
    if (FloatTrack.Points.Num())
        CalcCurveBounds(FloatTrack, minOut, maxOut);
}
// 82585fc8
INT UInterpTrackFloatBase::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(FloatTrack, time, EvalCurve(FloatTrack, time));
    AutoSetTangents(FloatTrack, CurveTension);
    return key;
}
// 82586030
void UInterpTrackFloatBase::DeleteKey(INT key)
{
    FloatTrack.Points.Remove(key);
    AutoSetTangents(FloatTrack, CurveTension);
}
// 82586088
INT UInterpTrackFloatBase::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(FloatTrack, key, time);
    AutoSetTangents(FloatTrack, CurveTension);
    return moved;
}
// 825860c0
void UInterpTrackFloatBase::SetKeyOut(INT, INT key, FLOAT value)
{
    FloatTrack.Points(key).OutVal = value;
    AutoSetTangents(FloatTrack, CurveTension);
}
// 825860e8
void UInterpTrackFloatBase::SetKeyInterpMode(INT key, BYTE mode)
{
    FloatTrack.Points(key).InterpMode = mode;
    AutoSetTangents(FloatTrack, CurveTension);
}
// 82586110
void UInterpTrackFloatBase::SetTangents(INT, INT key, FLOAT arrive, FLOAT leave)
{
    FloatTrack.Points(key).ArriveTangent = arrive;
    FloatTrack.Points(key).LeaveTangent = leave;
}

INT UInterpTrackVectorBase::GetNumKeys() { return VectorTrack.Points.Num(); }
INT UInterpTrackVectorBase::GetNumSubCurves() { return 3; }
// 82584fb8
FLOAT UInterpTrackVectorBase::GetKeyIn(INT key) { return VectorTrack.Points(key).InVal; }
// 82586140
FLOAT UInterpTrackVectorBase::GetKeyOut(INT sub, INT key) { return Component(VectorTrack.Points(key).OutVal, sub); }
FColor UInterpTrackVectorBase::GetKeyColor(INT sub, INT, FColor) { return Opaque(sub == 0 ? 255 : 0, sub == 1 ? 255 : 0, sub == 0 || sub == 1 ? 0 : 255); }
// 825862d8
FLOAT UInterpTrackVectorBase::EvalSub(INT sub, FLOAT time)
{
    FVector value = EvalCurve(VectorTrack, time);
    return Component(value, sub);
}
// 82586248
BYTE UInterpTrackVectorBase::GetKeyInterpMode(INT key) { return VectorTrack.Points(key).InterpMode; }
// 82586260
void UInterpTrackVectorBase::GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave)
{
    if (sub < 0 || sub > 2)
        return;
    arrive = Component(VectorTrack.Points(key).ArriveTangent, sub);
    leave = Component(VectorTrack.Points(key).LeaveTangent, sub);
}
// 82585158
void UInterpTrackVectorBase::GetInRange(FLOAT& minIn, FLOAT& maxIn) { GetCurveTimeRange(VectorTrack, minIn, maxIn); }
// 82586178
void UInterpTrackVectorBase::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    FVector low{}, high{};
    if (VectorTrack.Points.Num())
        CalcCurveBounds(VectorTrack, low, high);
    minOut = LowestOf(low);
    maxOut = HighestOf(high);
}
// 82586370
INT UInterpTrackVectorBase::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(VectorTrack, time, EvalCurve(VectorTrack, time));
    AutoSetTangents(VectorTrack, CurveTension);
    return key;
}
// 825863f0
void UInterpTrackVectorBase::DeleteKey(INT key)
{
    VectorTrack.Points.Remove(key);
    AutoSetTangents(VectorTrack, CurveTension);
}
// 82586448
INT UInterpTrackVectorBase::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(VectorTrack, key, time);
    AutoSetTangents(VectorTrack, CurveTension);
    return moved;
}
// 82586480: without the tension of the track, as on the console
void UInterpTrackVectorBase::SetKeyOut(INT sub, INT key, FLOAT value)
{
    Component(VectorTrack.Points(key).OutVal, sub) = value;
    AutoSetTangents(VectorTrack, 0.f);
}
// 825864c0
void UInterpTrackVectorBase::SetKeyInterpMode(INT key, BYTE mode)
{
    VectorTrack.Points(key).InterpMode = mode;
    AutoSetTangents(VectorTrack, CurveTension);
}
// 825864e0
void UInterpTrackVectorBase::SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave)
{
    if (sub < 0 || sub > 2)
        return;
    Component(VectorTrack.Points(key).ArriveTangent, sub) = arrive;
    Component(VectorTrack.Points(key).LeaveTangent, sub) = leave;
}

// the curve a sub curve of a movement belongs to: the places first, then the angles, as far as they are shown. angles that are
// interpolated as quaternions have no curve. sub becomes the component.
static FInterpCurveVector* FindMoveCurve(UInterpTrackMove* track, INT& sub)
{
    if (track->bShowTranslationOnCurveEd) {
        if (sub >= 0 && sub < 3)
            return &track->PosTrack;
        sub -= 3;
    }
    if (track->bShowRotationOnCurveEd && !track->bUseQuatInterpolation && sub >= 0 && sub < 3)
        return &track->EulerTrack;
    return nullptr;
}
INT UInterpTrackMove::GetNumKeys() { return PosTrack.Points.Num(); }
// 82584f80
INT UInterpTrackMove::GetNumSubCurves() { return (bShowTranslationOnCurveEd ? 3 : 0) + (bShowRotationOnCurveEd && !bUseQuatInterpolation ? 3 : 0); }
FLOAT UInterpTrackMove::GetKeyIn(INT key) { return PosTrack.Points(key).InVal; }
// 82584fc8
FLOAT UInterpTrackMove::GetKeyOut(INT sub, INT key)
{
    FInterpCurveVector* const curve = FindMoveCurve(this, sub);
    return curve ? Component(curve->Points(key).OutVal, sub) : 0.f;
}
// 825853e0
FColor UInterpTrackMove::GetKeyColor(INT sub, INT, FColor)
{
    const FInterpCurveVector* const curve = FindMoveCurve(this, sub);
    if (!curve)
        return BlackColor;
    const BYTE rest = curve == &PosTrack ? 0 : 128;
    return Opaque(sub == 0 ? 255 : rest, sub == 1 ? 255 : rest, sub == 2 ? 255 : rest);
}
// 82585760
FLOAT UInterpTrackMove::EvalSub(INT sub, FLOAT time)
{
    const FInterpCurveVector* const curve = FindMoveCurve(this, sub);
    if (!curve)
        return 0.f;
    FVector value = EvalCurve(*curve, time);
    return Component(value, sub);
}
BYTE UInterpTrackMove::GetKeyInterpMode(INT key) { return PosTrack.Points(key).InterpMode; }
// 825855b0
void UInterpTrackMove::GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave)
{
    if (FInterpCurveVector* const curve = FindMoveCurve(this, sub)) {
        arrive = Component(curve->Points(key).ArriveTangent, sub);
        leave = Component(curve->Points(key).LeaveTangent, sub);
    }
}
void UInterpTrackMove::GetInRange(FLOAT& minIn, FLOAT& maxIn) { GetCurveTimeRange(PosTrack, minIn, maxIn); }
// 825851a0
void UInterpTrackMove::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    FVector lowPos{}, highPos{}, lowEuler{}, highEuler{};
    if (PosTrack.Points.Num())
        CalcCurveBounds(PosTrack, lowPos, highPos);
    if (EulerTrack.Points.Num())
        CalcCurveBounds(EulerTrack, lowEuler, highEuler);
    const bool showEuler = bShowRotationOnCurveEd && !bUseQuatInterpolation;
    if (bShowTranslationOnCurveEd && showEuler) {
        minOut = SelectMin(LowestOf(lowPos), LowestOf(lowEuler));
        maxOut = SelectMax(HighestOf(highPos), HighestOf(highEuler));
    } else if (bShowTranslationOnCurveEd || showEuler) {
        minOut = LowestOf(showEuler ? lowEuler : lowPos);
        maxOut = HighestOf(showEuler ? highEuler : highPos);
    } else {
        minOut = maxOut = 0.f;
    }
}
static void SetMoveTangents(UInterpTrackMove* track)
{
    AutoSetTangents(track->PosTrack, track->LinCurveTension);
    AutoSetTangents(track->EulerTrack, track->AngCurveTension);
}
// 82585930: the key of the places counts
INT UInterpTrackMove::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(PosTrack, time, EvalCurve(PosTrack, time));
    AddCurvePoint(EulerTrack, time, EvalCurve(EulerTrack, time));
    SetMoveTangents(this);
    return key;
}
// 82585a00
void UInterpTrackMove::DeleteKey(INT key)
{
    PosTrack.Points.Remove(key);
    EulerTrack.Points.Remove(key);
    SetMoveTangents(this);
}
// 82585a68
INT UInterpTrackMove::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(PosTrack, key, time);
    MoveCurvePoint(EulerTrack, key, time);
    SetMoveTangents(this);
    return moved;
}
// 82585ad0
void UInterpTrackMove::SetKeyOut(INT sub, INT key, FLOAT value)
{
    if (FInterpCurveVector* const curve = FindMoveCurve(this, sub))
        Component(curve->Points(key).OutVal, sub) = value;
    SetMoveTangents(this);
}
// 82585c80
void UInterpTrackMove::SetKeyInterpMode(INT key, BYTE mode)
{
    PosTrack.Points(key).InterpMode = mode;
    EulerTrack.Points(key).InterpMode = mode;
    SetMoveTangents(this);
}
// 82585cd0
void UInterpTrackMove::SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave)
{
    if (FInterpCurveVector* const curve = FindMoveCurve(this, sub)) {
        Component(curve->Points(key).ArriveTangent, sub) = arrive;
        Component(curve->Points(key).LeaveTangent, sub) = leave;
    }
}
