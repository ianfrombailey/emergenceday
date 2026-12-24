// face animation of USkeletalMeshComponent: the script side of the FaceFX actor instance.
#include "Decomp.h"
#include "EngineNames.h"
#include "FxActorInstance.h"
#include "FxAnimPlayer.h"
#include "FxAnimSet.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnScript.h"

using namespace OC3Ent::Face;

struct FFaceFXRegister {
    FName Name;
    FxName FaceFXName;
};
static TArray<FFaceFXRegister> FaceFXRegisters; // 82c0d020
void ClearFaceFXRegisters() { FaceFXRegisters.Empty(); }

// the names of FaceFX are plain ansi
static FxName MakeFxName(const FString& text)
{
    TArray<char> ansi;
    for (const TCHAR* c = *text; *c; c++)
        ansi.AddItem(static_cast<char>(*c));
    ansi.AddItem(0);
    return FxName(&ansi(0));
}

// 824a29d0: only registers that script has declared are known
static FFaceFXRegister* FindFaceFXRegister(FName name)
{
    for (INT i = 0; i < FaceFXRegisters.Num(); i++)
        if (FaceFXRegisters(i).Name == name)
            return &FaceFXRegisters(i);
    return nullptr;
}

// 824a2a40
static void DeclareFaceFXRegister(FName name)
{
    if (!FindFaceFXRegister(name))
        FaceFXRegisters.AddItem(FFaceFXRegister{name, MakeFxName(name.ToString())});
}

static u32 FaceFXRegisterOperation(BYTE regOp)
{
    return regOp == FXRO_Multiply ? 1 : regOp == FXRO_Replace ? 2 : 0;
}

static FxActorInstance* FaceFXInstance(const USkeletalMeshComponent* component)
{
    return static_cast<FxActorInstance*>(component->FaceFXActorInstance);
}

// 823efe10
UBOOL USkeletalMeshComponent::PlayFaceFXAnim(UFaceFXAnimSet* animSet, const FString& animName, const FString& groupName)
{
    FxActorInstance* instance = FaceFXInstance(this);
    if (!instance)
        return 0;
    if (animSet && SkeletalMesh && SkeletalMesh->FaceFXAsset)
        SkeletalMesh->FaceFXAsset->MountFaceFXAnimSet(animSet);
    if (!instance->Player.Play(MakeFxName(animName), MakeFxName(groupName), false)) {
        StopFaceFXAnim();
        return 0;
    }
    if (const FxAnim* anim = instance->Player.Anim; anim && Owner) {
        struct { UAudioComponent* ReturnValue; } parms = {nullptr};
        Owner->ProcessEvent(Owner->FindFunctionChecked(ENGINE_GetFaceFXAudioComponent), &parms);
        CachedFaceFXAudioComp = parms.ReturnValue;
        if (CachedFaceFXAudioComp) {
            CachedFaceFXAudioComp->Stop();
            CachedFaceFXAudioComp->SoundCue = static_cast<USoundCue*>(anim->SoundCuePointer);
        }
    }
    return 1;
}

// 823effd0
void USkeletalMeshComponent::StopFaceFXAnim()
{
    if (!FaceFXActorInstance)
        return;
    if (CachedFaceFXAudioComp) {
        CachedFaceFXAudioComp->Stop();
        CachedFaceFXAudioComp->SoundCue = nullptr;
        CachedFaceFXAudioComp = nullptr;
    }
    FaceFXInstance(this)->Player.Stop();
}

// 823f0120
void USkeletalMeshComponent::SetFaceFXRegisterEx(const FString& regName, BYTE regOp, FLOAT firstValue, FLOAT firstInterpDuration, FLOAT nextValue,
                                                 FLOAT nextInterpDuration)
{
    if (!FaceFXActorInstance)
        return;
    if (const FFaceFXRegister* reg = FindFaceFXRegister(FName(*regName)))
        FaceFXInstance(this)->SetRegister(reg->FaceFXName, FaceFXRegisterOperation(regOp), firstValue, firstInterpDuration, nextValue, nextInterpDuration);
}

// 823f0030: without a second value
void USkeletalMeshComponent::SetFaceFXRegister(const FString& regName, FLOAT regVal, BYTE regOp, FLOAT interpDuration)
{
    SetFaceFXRegisterEx(regName, regOp, regVal, interpDuration, -2147483648.f, 0.f);
}

// 823f5c08
void USkeletalMeshComponent::execPlayFaceFXAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(UFaceFXAnimSet*, animSet, nullptr);
    P_GET_STR(animName);
    P_GET_STR(groupName);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = PlayFaceFXAnim(*animSet, animName, groupName);
}

// 823f5dc8
void USkeletalMeshComponent::execStopFaceFXAnim(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StopFaceFXAnim();
}

// 823f5e38
void USkeletalMeshComponent::execIsPlayingFaceFXAnim(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const FxActorInstance* instance = FaceFXInstance(this);
    *static_cast<UBOOL*>(Result) = instance && instance->Player.State != PS_Stopped;
}

// 823f5ee0
void USkeletalMeshComponent::execDeclareFaceFXRegister(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(regName);
    P_FINISH;
    DeclareFaceFXRegister(FName(*regName));
}

// 823f5fd8
void USkeletalMeshComponent::execGetFaceFXRegister(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(regName);
    P_FINISH;
    FLOAT value = 0.f;
    if (FaceFXActorInstance)
        if (const FFaceFXRegister* reg = FindFaceFXRegister(FName(*regName)))
            value = FaceFXInstance(this)->GetRegister(reg->FaceFXName);
    *static_cast<FLOAT*>(Result) = value;
}

// 823f6108
void USkeletalMeshComponent::execSetFaceFXRegister(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(regName);
    P_GET_FLOAT(regVal);
    P_GET_BYTE(regOp);
    P_GET_OPTX(FLOAT, interpDuration, 0.f);
    P_FINISH;
    SetFaceFXRegister(regName, regVal, regOp, interpDuration);
}

// 823f6298
void USkeletalMeshComponent::execSetFaceFXRegisterEx(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(regName);
    P_GET_BYTE(regOp);
    P_GET_FLOAT(firstValue);
    P_GET_FLOAT(firstInterpDuration);
    P_GET_FLOAT(nextValue);
    P_GET_FLOAT(nextInterpDuration);
    P_FINISH;
    SetFaceFXRegisterEx(regName, regOp, firstValue, firstInterpDuration, nextValue, nextInterpDuration);
}
