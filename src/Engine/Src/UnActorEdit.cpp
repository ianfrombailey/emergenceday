// what the editor does with actors: scaling them with the mouse, and the properties that follow a change.
#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnNavigation.h"

constexpr FLOAT DragScale = 500.f;
constexpr INT CALLBACK_UpdateUI = 0x19;

static FLOAT NotNegative(FLOAT value) { return value <= 0.f ? 0.f : value; }

static UBOOL IsUniform(const FVector& v)
{
    return std::fabs(v.X - v.Y) < 0.0001f && std::fabs(v.X - v.Z) < 0.0001f && std::fabs(v.Y - v.Z) < 0.0001f;
}

// a drag changes the radius, with ctrl the height, and one that is not uniform changes both
static void ScaleCylinder(FLOAT& radius, FLOAT& height, const FVector& drag, UBOOL bCtrlDown)
{
    if (bCtrlDown) {
        height = NotNegative(height + drag.X);
        return;
    }
    radius = NotNegative(radius + drag.X);
    if (IsUniform(drag))
        return;
    height = NotNegative(height - drag.Z);
    radius = NotNegative(radius + drag.Y);
}

// the length of the drag on top of the value, it shrinks when no side of the drag is positive
static FLOAT ScaleLength(FLOAT value, const FVector& drag)
{
    const FLOAT sign = (drag.X <= 0.f && drag.Y <= 0.f && drag.Z <= 0.f) ? -1.f : 1.f;
    return NotNegative(std::fma(sqrtf(SizeSquared(drag)), sign, value));
}

// 82320550
void AActor::EditorApplyTranslation(const FVector& deltaTranslation, UBOOL, UBOOL, UBOOL)
{
    Location = Location + deltaTranslation;
}

// 82320740
void AActor::EditorApplyScale(const FVector&, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL, UBOOL, UBOOL)
{
    DrawScale3D = DrawScale3D + TransformPoint(scaleMatrix, DrawScale3D);
    if (pivotLocation) {
        Location = Location - *pivotLocation;
        Location = Location + TransformPoint(scaleMatrix, Location);
        Location = Location + *pivotLocation;
    }
    GCallbackEvent->Send(CALLBACK_UpdateUI);
}

// 82323358
void ATrigger::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL bCtrlDown)
{
    ScaleCylinder(CylinderComponent->CollisionRadius, CylinderComponent->CollisionHeight, deltaScale * DragScale, bCtrlDown);
}

// 823afb88
void ACoverGroup::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL bCtrlDown)
{
    ScaleCylinder(AutoSelectRadius, AutoSelectHeight, deltaScale * DragScale, bCtrlDown);
}

// 823bd160
void ARB_LineImpulseActor::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL)
{
    ImpulseRange = ScaleLength(ImpulseRange, deltaScale * 50.f);
    PostEditChange(nullptr);
}

// 823bd140
void ARB_LineImpulseActor::PostEditChange(UProperty* property)
{
    constexpr FLOAT ArrowLength = 48.f;
    Arrow->ArrowSize = ImpulseRange * (1.f / ArrowLength);
    Super::PostEditChange(property);
}

// 823bd5e0
void ARB_RadialForceActor::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL)
{
    ForceRadius = ScaleLength(ForceRadius, deltaScale * DragScale);
    PostEditChange(nullptr);
}

// 823bd678
void ARB_RadialForceActor::PostEditChange(UProperty*)
{
    if (!RenderComponent)
        return;
    FComponentReattachContext reattach(RenderComponent);
    RenderComponent->SphereRadius = ForceRadius;
}

// 823bd538
void ARB_RadialImpulseActor::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL)
{
    ImpulseComponent->ImpulseRadius = ScaleLength(ImpulseComponent->ImpulseRadius, deltaScale * DragScale);
    PostEditChange(nullptr);
}

// 823a9da8
void ACoverLink::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    const FString name = property ? property->GetName() : FString(TEXT("None"));
    if (appStricmp(*name, TEXT("ForceCoverType")) == 0)
        for (INT i = 0; i < Slots.Num(); i++)
            AutoAdjustSlot(i, 1);
}

// 823a1f18: a power of two that the texture code can handle
void AWorldInfo::PostEditChange(UProperty* property)
{
    constexpr INT MinSize = 512, MaxSize = 4096;
    INT size = MinSize;
    while (size < PackedLightAndShadowMapTextureSize && size < MaxSize)
        size *= 2;
    PackedLightAndShadowMapTextureSize = size;
    Super::PostEditChange(property);
}

// 823b1e78
void AActor::CheckForDeprecated()
{
    if (Class->ClassFlags & CLASS_Deprecated)
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(TEXT("%s is obsolete and must be removed!!!"), *GetName()), MCACTION_DELETE, TEXT("ActorIsObselete"));
}

// 823acc18
void ALiftExit::ReviewPath(APawn*)
{
    if (!MyLiftCenter)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("No LiftCenter associated with this LiftExit"), MCACTION_NONE, TEXT("NoLiftCenter"));
}

// 823ad2a0
void ALiftCenter::ReviewPath(APawn*)
{
    if (!MyLift || MyLift != Base)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("LiftCenter not based on an InterpActor"), MCACTION_NONE, TEXT("NeedInterpActorBase"));
    if (PathList.Num() == 0)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("No LiftExits associated with this LiftCenter"), MCACTION_NONE, TEXT("NoLiftExit"));
}

// detaches a component that belongs to the actor and forgets it
template <class T> static void DropComponent(TArray<UActorComponent*>& components, T*& component)
{
    if (component) {
        const INT oldNum = components.Num();
        for (INT i = 0; i < components.Num(); i++)
            if (components(i) == component)
                components.Remove(i--);
        if (components.Num() < oldNum)
            component->ConditionalDetach();
    }
    component = nullptr;
}

// 823bc5b8
void AKActorSpawnable::ResetComponents()
{
    DropComponent(Components, LightEnvironment);
    ReplicatedMesh = nullptr;
    ReplicatedMaterial = nullptr;
    DropComponent(Components, ImpactEffectComponent);
    DropComponent(Components, ImpactSoundComponent);
    DropComponent(Components, ImpactSoundComponent2);
    DropComponent(Components, SlideEffectComponent);
    DropComponent(Components, SlideSoundComponent);
}

static INT ShortestTurn(INT turn)
{
    turn &= 0xffff;
    return turn > 0x8000 ? turn - 0xffff : turn;
}

// the turn without the full turns in it, from -0x8000 to 0x8000
static INT WithoutWinding(INT turn)
{
    turn &= 0xffff;
    return turn > 0x8000 ? turn - 0x10000 : turn;
}

// 82320588: turns around the axes of the world and keeps the full turns the rotation already has
void AActor::EditorApplyRotation(const FRotator& deltaRotation, UBOOL, UBOOL, UBOOL)
{
    const FRotator old = MakeRotator(WithoutWinding(Rotation.Pitch), WithoutWinding(Rotation.Yaw), WithoutWinding(Rotation.Roll));
    const FQuat turned = MatrixQuat(MakeRotationMatrix(deltaRotation)) * MatrixQuat(MakeRotationMatrix(old));
    const FRotator delta = MatrixRotator(MakeQuatMatrix(turned, MakeVector(0.f, 0.f, 0.f))) - old;
    Rotation = Rotation + MakeRotator(ShortestTurn(delta.Pitch), ShortestTurn(delta.Yaw), ShortestTurn(delta.Roll));
}

// 823227d0
void APawn::EditorApplyRotation(const FRotator& deltaRotation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown)
{
    Super::EditorApplyRotation(deltaRotation, bAltDown, bShiftDown, bCtrlDown);
    if (Controller)
        Controller->Rotation = Rotation;
}

// 822e6ab0: the outer radius, with ctrl the inner one
void AAmbientSoundSimple::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL bCtrlDown)
{
    if (!AmbientProperties)
        return;
    const FVector drag = deltaScale * DragScale;
    UObject* const distribution = bCtrlDown ? AmbientProperties->MinRadius.Distribution : AmbientProperties->MaxRadius.Distribution;
    if (UDistributionFloatUniform* const uniform = Cast<UDistributionFloatUniform>(distribution)) {
        uniform->Max = ScaleLength(uniform->Max, drag);
        uniform->Min = ScaleLength(uniform->Min, drag);
        uniform->Min = uniform->Min >= uniform->Max ? uniform->Max : uniform->Min;
    } else if (UDistributionFloatConstant* const constant = Cast<UDistributionFloatConstant>(distribution)) {
        constant->Constant = ScaleLength(constant->Constant, drag);
    } else {
        return;
    }
    PostEditChange(nullptr);
}

// 824ef730: x moves the planes. y and z change the tiles with ctrl, the offset with alt and else the size
void ADecalActor::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL bAltDown, UBOOL, UBOOL bCtrlDown)
{
    const FVector drag = deltaScale * DragScale;
    if (bCtrlDown || bAltDown) {
        if (!bCtrlDown)
            Decal->FarPlane += drag.X;
        Decal->NearPlane += drag.X;
        Decal->NearPlane = NotNegative(Decal->NearPlane >= Decal->FarPlane ? Decal->FarPlane : Decal->NearPlane);
        if (bCtrlDown) {
            Decal->TileX += drag.Y * 0.001f;
            Decal->TileY += drag.Z * 0.001f;
        } else {
            Decal->FarPlane = NotNegative(Decal->FarPlane);
            Decal->OffsetX -= drag.Y * 0.0005f;
            Decal->OffsetY -= drag.Z * 0.0005f;
        }
        return;
    }
    Decal->FarPlane += drag.X;
    Decal->FarPlane = Decal->NearPlane >= Decal->FarPlane ? Decal->NearPlane : Decal->FarPlane;
    Decal->Width = NotNegative(Decal->Width + drag.Y);
    Decal->Height = NotNegative(Decal->Height - drag.Z);
}
