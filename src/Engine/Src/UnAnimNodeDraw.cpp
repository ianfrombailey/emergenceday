// how the animation tree editor draws the nodes, the skeletal controls and the lines between them.
#include <cstdlib>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnLinkedObjDrawUtils.h"
#include "UnParticle.h"
#include "UnWorld.h"

using namespace LinkedObjDrawUtils;

namespace {

const FColor SkelControlColor = {50, 100, 50, 255}; // 82bbe1e8
const FColor FullWeightColor = {30, 130, 255, 255}; // 82bbe1ec
const FColor ZeroWeightColor = {0, 0, 0, 255};      // 82bbe1f0
const FColor MorphColor = {100, 50, 50, 255};         // 82bbefa0
const FColor MorphNodeColor = {90, 60, 60, 255};      // 82bbefa4
const FColor SelectedColor = {0, 255, 255, 255};
const FColor NodeColor = {112, 112, 112, 255};
const FColor SequenceColor = {50, 50, 100, 255};

// 823d2bb8
FColor GetWeightColor(FLOAT weight)
{
    const auto blend = [weight](BYTE zero, BYTE full) -> BYTE { return static_cast<BYTE>(static_cast<INT>(static_cast<FLOAT>(full - zero) * weight) + zero); };
    return {blend(ZeroWeightColor.B, FullWeightColor.B), blend(ZeroWeightColor.G, FullWeightColor.G), blend(ZeroWeightColor.R, FullWeightColor.R), 255};
}

// a line that leaves and arrives level, bent the more the further its ends are apart
void DrawConnection(FCanvas* canvas, const FIntPoint& start, const FIntPoint& end, UBOOL bTowardsLeft, const FColor& color)
{
    const FLOAT distance = static_cast<FLOAT>(std::abs(start.X - end.X));
    const FVector2D tangent = {bTowardsLeft ? -distance : distance, 0.f};
    DrawSpline(canvas, start, tangent, end, tangent, color);
}

void DrawStraightConnection(FCanvas* canvas, const FIntPoint& start, const FIntPoint& end, const FColor& color)
{
    const FVector2D from = {static_cast<FLOAT>(start.X), static_cast<FLOAT>(start.Y)};
    const FVector2D to = {static_cast<FLOAT>(end.X), static_cast<FLOAT>(end.Y)};
    DrawLine2D(canvas, from, to, MakeLinearColor(color));
    DrawArrowhead(canvas, end, SafeNormal2D({from.X - to.X, from.Y - to.Y}), color);
}

// the sliders stand below the box of a node
void DrawNodeSliders(UAnimNode* node, FCanvas* canvas, const FColor& borderColor)
{
    INT y = node->NodePosY + node->DrawHeight;
    for (INT i = 0; i < node->GetNumSliders(); i++) {
        const FIntPoint pos = {node->NodePosX, y};
        const INT type = node->GetSliderType(i);
        if (type == 0)
            y += DrawSlider(canvas, pos, node->DrawWidth, borderColor, node->GetSliderPosition(i, 0), node->GetSliderDrawValue(i), node, i);
        else if (type == 1)
            y += Draw2DSlider(canvas, pos, node->DrawWidth, borderColor, node->GetSliderPosition(i, 0), node->GetSliderPosition(i, 1),
                node->GetSliderDrawValue(i), node, i);
    }
}

// where the weight of a node is written: above its box, at the right
FVector2D GetWeightTextPos(const UAnimNode* node, const FString& text)
{
    INT width = 0;
    INT height = 0;
    StringSize(GEngine->SmallFont, width, height, TEXT("%s"), *text);
    return {static_cast<FLOAT>(node->DrawWidth - width + node->NodePosX), static_cast<FLOAT>(node->NodePosY - height)};
}

} // namespace

// 823d35b0
void UAnimNodeBlendBase::DrawAnimNode(FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight)
{
    FLinkedObjDrawInfo info;
    info.Inputs.AddItem({FString(TEXT("Out")), GetWeightColor(NodeTotalWeight)});
    for (INT i = 0; i < Children.Num(); i++) {
        const FAnimBlendChild& child = Children(i);
        info.Outputs.AddItem({child.Name.ToString(), child.Anim ? GetWeightColor(child.TotalWeight) : ZeroWeightColor});
    }
    info.ObjObject = this;

    const FColor borderColor = bSelected ? SelectedColor : GetWeightColor(NodeTotalWeight);
    const FString title = NodeName == NAME_None ? Class->GetName() : NodeName.ToString();
    DrawLinkedObj(canvas, info, *title, nullptr, borderColor, NodeColor, {NodePosX, NodePosY});

    OutDrawY = info.InputY(0);
    for (INT i = 0; i < Children.Num(); i++)
        Children(i).DrawY = info.OutputY(i);
    DrawWidth = info.DrawWidth;
    DrawHeight = info.DrawHeight;

    if (bShowWeight) {
        const FString text = Printf(TEXT("%d - %2.1f%%"), ParentNodes.Num(), static_cast<DOUBLE>(NodeTotalWeight * 100.f));
        const FVector2D pos = GetWeightTextPos(this, text);
        const FLinearColor black = {0.f, 0.f, 0.f, 1.f};
        ::DrawString(canvas, pos.X + 1.f, pos.Y + 1.f, *text, GEngine->SmallFont, black);
        ::DrawString(canvas, pos.X, pos.Y, *text, GEngine->SmallFont, MakeLinearColor(GetWeightColor(NodeTotalWeight)));
    }

    DrawNodeSliders(this, canvas, borderColor);

    for (INT i = 0; i < Children.Num(); i++) {
        if (UAnimNode* const child = Children(i).Anim)
            DrawConnection(canvas, child->GetConnectionLocation(0, 0), GetConnectionLocation(1, i), 1, GetWeightColor(Children(i).TotalWeight));
    }
}

// 823d4450
void UAnimNodeSequence::DrawAnimNode(FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight)
{
    FLinkedObjDrawInfo info;
    info.Inputs.AddItem({FString(TEXT("Out")), GetWeightColor(NodeTotalWeight)});
    info.ObjObject = this;

    const FColor borderColor = bSelected ? SelectedColor : GetWeightColor(NodeTotalWeight);
    const FString title = NodeName == NAME_None ? AnimSeqName.ToString() : NodeName.ToString();
    DrawLinkedObj(canvas, info, *title, nullptr, borderColor, SequenceColor, {NodePosX, NodePosY});

    DrawWidth = info.DrawWidth;
    DrawHeight = info.DrawHeight;
    OutDrawY = info.InputY(0);

    if (bShowWeight) {
        const FString text = Printf(TEXT("%2.1f%%"), static_cast<DOUBLE>(NodeTotalWeight * 100.f));
        const FVector2D pos = GetWeightTextPos(this, text);
        ::DrawShadowedString(canvas, pos.X, pos.Y, *text, GEngine->SmallFont, MakeLinearColor(GetWeightColor(NodeTotalWeight)));
    }

    DrawNodeSliders(this, canvas, borderColor);
}

// 823d2d48: the tree has no connector of its own, but one for the animation, one for the morphs and one for each list of controls
void UAnimTree::DrawAnimNode(FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight)
{
    FLinkedObjDrawInfo info;
    const FColor fullColor = GetWeightColor(1.f);
    info.Outputs.AddItem({FString(TEXT("Animation")), fullColor});
    info.Outputs.AddItem({FString(TEXT("Morph")), MorphColor});
    for (INT i = 0; i < SkelControlLists.Num(); i++)
        info.Outputs.AddItem({SkelControlLists(i).BoneName.ToString(), SkelControlColor});
    info.ObjObject = this;

    DrawLinkedObj(canvas, info, *Class->GetName(), nullptr, fullColor, NodeColor, {NodePosX, NodePosY});

    Children(0).DrawY = info.OutputY(0);
    MorphConnDrawY = info.OutputY(1);
    for (INT i = 0; i < SkelControlLists.Num(); i++)
        SkelControlLists(i).DrawY = info.OutputY(i + 2);
    DrawWidth = info.DrawWidth;

    if (UAnimNode* const child = Children(0).Anim)
        DrawConnection(canvas, child->GetConnectionLocation(0, 0), GetConnectionLocation(1, 0), 1, fullColor);
    for (INT i = 0; i < RootMorphNodes.Num(); i++) {
        if (UMorphNodeBase* const node = RootMorphNodes(i))
            DrawConnection(canvas, node->GetConnectionLocation(0, 0), GetConnectionLocation(1, 1), 1, MorphColor);
    }
    for (INT i = 0; i < SkelControlLists.Num(); i++) {
        if (const USkelControlBase* const control = SkelControlLists(i).ControlHead)
            DrawConnection(canvas, GetConnectionLocation(1, i + 2), {control->ControlPosX - 10, control->ControlPosY + 35}, 0, SkelControlColor);
    }
}

// 823d4bf8
void USkelControlBase::DrawSkelControl(FCanvas* canvas, UBOOL bSelected, UBOOL bCurves)
{
    constexpr INT SliderHeight = 19;
    constexpr INT ButtonWidth = 14;
    constexpr INT ConnectorY = 35;

    FLinkedObjDrawInfo info;
    info.Inputs.AddItem({FString(TEXT("In")), SkelControlColor});
    info.Outputs.AddItem({FString(TEXT("Out")), SkelControlColor});
    info.ObjObject = this;
    const FColor borderColor = bSelected ? SelectedColor : ZeroWeightColor;
    const FString title = Printf(TEXT("%s : %s"), *Class->GetName(), *ControlName.ToString());

    const UBOOL bHitTesting = canvas->HitProxyConsumer != nullptr;
    if (bHitTesting)
        canvas->SetHitProxy(new HObject(this));
    DrawLinkedObj(canvas, info, *title, nullptr, borderColor, SkelControlColor, {ControlPosX, ControlPosY});
    if (bHitTesting)
        canvas->SetHitProxy(nullptr);
    DrawWidth = info.DrawWidth;

    // the strength as a slider, and beside it the button that turns the control on and off
    const INT sliderY = ControlPosY + info.DrawHeight;
    DrawSlider(canvas, {ControlPosX, sliderY}, DrawWidth - 15, borderColor, ControlStrength, Printf(TEXT("%3.2f"), static_cast<DOUBLE>(ControlStrength)), this,
        0);
    const INT buttonX = ControlPosX + DrawWidth - ButtonWidth;
    if (AABBLiesWithinViewport(canvas, static_cast<FLOAT>(buttonX), static_cast<FLOAT>(sliderY - 1), ButtonWidth, SliderHeight)) {
        if (bHitTesting)
            canvas->SetHitProxy(new HLinkedObjProxySpecial(this, 1));
        ::DrawTile(canvas, static_cast<FLOAT>(buttonX), static_cast<FLOAT>(sliderY - 1), ButtonWidth, SliderHeight, 0.f, 0.f, 1.f, 1.f,
            MakeLinearColor(borderColor), nullptr, 1);
        ::DrawTile(canvas, static_cast<FLOAT>(buttonX + 1), static_cast<FLOAT>(sliderY), ButtonWidth - 2, SliderHeight - 2, 0.f, 0.f, 1.f, 1.f,
            MakeLinearColor({0, 128, 255, 255}), nullptr, 1);
        if (bHitTesting)
            canvas->SetHitProxy(nullptr);
    }

    if (!NextControl)
        return;
    const FIntPoint start = {ControlPosX + DrawWidth + 10, ControlPosY + ConnectorY};
    const FIntPoint end = {NextControl->ControlPosX - 10, NextControl->ControlPosY + ConnectorY};
    if (bCurves) {
        DrawConnection(canvas, start, end, 0, SkelControlColor);
        return;
    }
    // the console takes the direction from the end to the start, the arrow points backwards
    DrawStraightConnection(canvas, start, end, SkelControlColor);
}

// 824ee408
void UMorphNodeWeightBase::DrawMorphNode(FCanvas* canvas, UBOOL bSelected, UBOOL bCurves)
{
    FLinkedObjDrawInfo info;
    info.Inputs.AddItem({FString(TEXT("Out")), MorphColor});
    for (INT i = 0; i < NodeConns.Num(); i++)
        info.Outputs.AddItem({NodeConns(i).ConnName.ToString(), MorphColor});
    info.ObjObject = this;

    const FColor borderColor = bSelected ? SelectedColor : ZeroWeightColor;
    const FString title = NodeName == NAME_None ? Class->GetName() : NodeName.ToString();
    DrawLinkedObj(canvas, info, *title, nullptr, borderColor, MorphNodeColor, {NodePosX, NodePosY});

    OutDrawY = info.InputY(0);
    for (INT i = 0; i < NodeConns.Num(); i++)
        NodeConns(i).DrawY = info.OutputY(i);
    DrawWidth = info.DrawWidth;
    DrawHeight = info.DrawHeight;

    if (bDrawSlider)
        DrawSlider(canvas, {NodePosX, NodePosY + DrawHeight}, DrawWidth, borderColor, GetSliderPosition(), FString(TEXT("")), this, 0);

    for (INT i = 0; i < NodeConns.Num(); i++) {
        const TArray<UMorphNodeBase*>& children = NodeConns(i).ChildNodes;
        for (INT j = 0; j < children.Num(); j++) {
            if (!children(j))
                continue;
            const FIntPoint here = GetConnectionLocation(1, i);
            const FIntPoint there = children(j)->GetConnectionLocation(0, 0);
            if (bCurves)
                DrawConnection(canvas, there, here, 1, MorphColor);
            else
                DrawStraightConnection(canvas, here, there, MorphColor);
        }
    }
}

// 824ef180
void UMorphNodePose::DrawMorphNode(FCanvas* canvas, UBOOL bSelected, UBOOL bCurves)
{
    FLinkedObjDrawInfo info;
    info.Inputs.AddItem({FString(TEXT("Out")), MorphColor});
    info.ObjObject = this;
    DrawLinkedObj(canvas, info, *MorphName.ToString(), nullptr, bSelected ? SelectedColor : ZeroWeightColor, MorphColor, {NodePosX, NodePosY});
    DrawWidth = info.DrawWidth;
    OutDrawY = info.InputY(0);
}
