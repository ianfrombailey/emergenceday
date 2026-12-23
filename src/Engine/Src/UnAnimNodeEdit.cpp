// how the editor changes animation nodes: their properties and the sliders of the preview.
#include "UnAnim.h"

constexpr FLOAT SpeedSliderRange = 1.1f; // 82bc64b0, the slider goes a bit past the highest speed

// 823d06f8: the preview shows the new animation at once
void UAnimNodeSequence::PostEditChange(UProperty* property)
{
    SetAnim(AnimSeqName);
    if (SkelComponent && SkelComponent->bAttached) {
        SkelComponent->UpdateSkelPose(0.f, 1);
        if (SkelComponent->bAttached)
            SkelComponent->UpdateTransform();
    }
    Super::PostEditChange(property);
}

// 823d24a0
void UAnimNodeSequenceBlendBase::PostEditChange(UProperty* property)
{
    CheckAnimsUpToDate();
    Super::PostEditChange(property);
}

// 823d4b00
FLOAT UAnimNodeBlendBySpeed::GetSliderPosition(INT, INT) { return Speed / (Constraints(Constraints.Num() - 1) * SpeedSliderRange); }

// 823d4b30
void UAnimNodeBlendBySpeed::HandleSliderMove(INT, INT, FLOAT newValue)
{
    Speed = Constraints(Constraints.Num() - 1) * newValue * SpeedSliderRange;
}

// 823d4b60
FLOAT UAnimNodeBlendDirectional::GetSliderPosition(INT, INT) { return DirAngle * 0.318309873f * 0.5f + 0.5f; }

// 823d4b80
void UAnimNodeBlendDirectional::HandleSliderMove(INT, INT, FLOAT newValue) { DirAngle = (newValue - 0.5f) * 6.28318548f; }

// 823d4ba0: the angle in degrees
FString UAnimNodeBlendDirectional::GetSliderDrawValue(INT) { return Printf(TEXT("%3.2f%c"), DirAngle * 57.2957802f, 0xb0); }

// 823d2c88: where the lines of the tree's box start: the animation, the morphs and the lists of bone controls
FIntPoint UAnimTree::GetConnectionLocation(INT connType, INT connIndex)
{
    if (connType == 0)
        return {NodePosX - 10, OutDrawY};
    if (connType != 1)
        return {0, 0};
    const INT x = NodePosX + DrawWidth + 10;
    if (connIndex == 0)
        return {x, Children(0).DrawY};
    if (connIndex == 1)
        return {x, MorphConnDrawY};
    return {x, SkelControlLists(connIndex - 2).DrawY};
}
