// the tabs of the curve editor and the curves that are shown in them.
#include "EngineClasses.h"

// 82528480
void UInterpCurveEdSetup::ResetTabs()
{
    Tabs.Empty();
    FCurveEdTab tab;
    tab.TabName = TEXT("Default");
    tab.ViewStartInput = 0.f;
    tab.ViewEndInput = 1.f;
    tab.ViewStartOutput = -1.f;
    tab.ViewEndOutput = 1.f;
    Tabs.AddItem(tab);
}
// 825282d0: a curve is in a tab only once
void UInterpCurveEdSetup::AddCurveToCurrentTab(UObject* curve, const FString& name, const FColor& color, UBOOL bColorCurve, UBOOL bFloatingPointColor,
                                               UBOOL bClamp, FLOAT clampLow, FLOAT clampHigh)
{
    TArray<FCurveEdEntry>& curves = Tabs(ActiveTab).Curves;
    for (INT i = 0; i < curves.Num(); i++)
        if (curves(i).CurveObject == curve)
            return;
    FCurveEdEntry entry{};
    entry.CurveObject = curve;
    entry.CurveName = name;
    entry.CurveColor = color;
    entry.bColorCurve = bColorCurve;
    entry.bFloatingPointColorCurve = bFloatingPointColor;
    entry.bClamp = bClamp;
    entry.ClampLow = clampLow;
    entry.ClampHigh = clampHigh;
    curves.AddItem(entry);
}
// 825283e8
void UInterpCurveEdSetup::RemoveCurve(UObject* curve)
{
    for (INT t = 0; t < Tabs.Num(); t++) {
        TArray<FCurveEdEntry>& curves = Tabs(t).Curves;
        for (INT i = curves.Num() - 1; i >= 0; i--)
            if (curves(i).CurveObject == curve)
                curves.Remove(i);
    }
}
