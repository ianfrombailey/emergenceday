// moves the children of a widget so that they stand at one side or in the middle of it
#include "UnUIWidgets.h"

static FLOAT GetFacePosition(UUIScreenObject* widget, DWORD face) { return GetFaceValue(widget->Position, widget, face, EVALPOS_PixelViewport); }

static void AlignChildren(UUIObject* container, BYTE alignment, DWORD nearFace)
{
    const DWORD farFace = nearFace + 2;
    const FLOAT start = GetFacePosition(container, nearFace), end = GetFacePosition(container, farFace);
    if (!(start < end))
        return;
    const TArray<UUIObject*> children = container->Children;
    for (INT i = 0; i < children.Num(); i++) {
        UUIObject* const child = children(i);
        child->Modify();
        for (const DWORD face : { nearFace, farFace }) {
            if (child->DockTargets.TargetWidget[face]) {
                child->DockTargets.TargetWidget[face] = nullptr;
                child->DockTargets.TargetFace[face] = UIFACE_MAX;
            }
        }
        FLOAT childStart = GetFacePosition(child, nearFace), childEnd = GetFacePosition(child, farFace);
        if (!(childStart < childEnd))
            continue;
        const FLOAT size = childEnd - childStart;
        if (alignment == UIALIGN_Left) {
            childStart = start;
            childEnd = start + size;
        } else if (alignment == UIALIGN_Center) {
            const FLOAT middle = (end - start) * 0.5f + start;
            childStart = middle - size * 0.5f;
            childEnd = size * 0.5f + middle;
        } else if (alignment == UIALIGN_Right) {
            childStart = end - size;
            childEnd = end;
        }
        child->SetPosition(childStart, nearFace, EVALPOS_PixelViewport, 1);
        child->SetPosition(childEnd, farFace, EVALPOS_PixelViewport, 1);
    }
}

// 82301510
void UUIComp_AutoAlignment::AlignHorizontally(UUIObject* container, BYTE alignment) { AlignChildren(container, alignment, UIFACE_Left); }

// 82301970
void UUIComp_AutoAlignment::AlignVertically(UUIObject* container, BYTE alignment) { AlignChildren(container, alignment, UIFACE_Top); }

// 82301dd0
void UUIComp_AutoAlignment::PostEditChange(UProperty* property)
{
    if (IsPropertyNamed(property, TEXT("VertAlignment")) || IsPropertyNamed(property, TEXT("HorzAlignment")))
        static_cast<UUIObject*>(Outer)->RequestSceneUpdate(1, 1, 0, 0);
    Super::PostEditChange(property);
}
