// faces of widgets that are docked to the faces of other widgets.
#include "UnUI.h"
#include "UnMatrix.h"

#include <cmath>

// 822f5f68
UBOOL FUIDockingSet::SetDockTarget(BYTE sourceFace, UUIScreenObject* target, BYTE targetFace)
{
    if (!target) {
        TargetWidget[sourceFace] = nullptr;
        TargetFace[sourceFace] = UIFACE_MAX;
        return 1;
    }
    if (targetFace == UIFACE_MAX)
        return 0;
    // the scene is no widget, the owner stands for it
    UUIObject* const widget = Cast<UUIObject>(target);
    TargetWidget[sourceFace] = widget ? widget : OwnerWidget;
    TargetFace[sourceFace] = targetFace;
    return 1;
}

static FVector2D GetOrigin(UUIObject* widget)
{
    FVector2D origin;
    if (!widget->GetViewportOrigin(origin))
        origin.X = origin.Y = 0.f;
    return origin;
}

// 822f5990: puts the face where its target is and notes where it is on the screen
void FUIDockingSet::ResolveFacePosition(UUIObject* widget, BYTE face)
{
    FLOAT position = 0.f;
    UBOOL done = 0;
    if (UUIObject* const target = TargetWidget[face]) {
        const BYTE targetFace = TargetFace[face];
        position = target == OwnerWidget ? widget->OwnerScene->GetPosition(targetFace, EVALPOS_PixelViewport, 0) : target->GetPositionExtent(targetFace);
        if (face % 2 == targetFace % 2)
            position = DockPadding[face] + position;
        if (widget->Rotation.RotationAmount == 0.f) {
            const FVector2D origin = GetOrigin(widget);
            const FLOAT local = position - (face % 2 ? origin.Y : origin.X);
            const BYTE opposite = face < UIFACE_MAX ? (face + 2) % 4 : static_cast<BYTE>(UIFACE_MAX);
            if ((face == UIFACE_Right || face == UIFACE_Bottom) && !widget->DockTargets.TargetWidget[opposite] &&
                widget->Position.ScaleType[opposite] == EVALPOS_None) {
                // the size stays and the widget moves
                widget->Position.Value[opposite] = local - widget->GetPosition(face, EVALPOS_PixelOwner, 1);
            } else {
                widget->Position.Value[face] = local;
                widget->Position.ScaleType[face] = EVALPOS_PixelViewport;
            }
            done = 1;
        } else {
            ResolveRotatedFacePosition(position, widget, face);
        }
    }
    if (!done)
        position = widget->GetPosition(face, EVALPOS_PixelViewport, 0);
    widget->RenderBounds[face] = position;
    widget->DockTargets.bResolved[face] = 1;
}

static FLOAT GetAnchorPixels(UUIObject* widget, BYTE face)
{
    FLOAT base, scale;
    GetFaceBase(widget, face, widget->Rotation.Anchor.ScaleType[face], base, scale, 1);
    return widget->Rotation.Anchor.Value[face] * scale + base;
}

// 822f5b70: the face of the screen is another face, or two, of a widget that is turned
void FUIDockingSet::ResolveRotatedFacePosition(FLOAT position, UUIObject* widget, BYTE face)
{
    const FVector2D origin = GetOrigin(widget);
    const FLOAT delta = position - widget->GetPositionExtent(face);
    const FVector local = InverseTransformNormal(
        widget->GenerateTransformMatrix(), face % 2 ? MakeVector(0.f, delta, 0.f) : MakeVector(delta, 0.f, 0.f));
    const FLOAT anchorX = GetAnchorPixels(widget, 0);
    const FLOAT anchorY = GetAnchorPixels(widget, 1);

    const FLOAT faceAngle = static_cast<FLOAT>((UIFACE_MAX - face) % 4 * 90);
    FLOAT rest = widget->Rotation.RotationAmount - faceAngle;
    if (rest < 0.f)
        rest += 360.f;
    rest = faceAngle - rest;
    const FLOAT angle = rest <= 0.f ? faceAngle + rest + 360.f : faceAngle + rest;
    const FLOAT quarters = angle * 0.01111111f;
    const INT nearest = static_cast<INT>(std::floor(quarters + 0.5f)) % 4;
    const INT below = static_cast<INT>(std::floor(quarters)) % 4;
    const INT nextTo = (nearest + (below != nearest ? 3 : 1)) % 4;

    const UBOOL widthIsLarger = std::fabs(local.Y) <= std::fabs(local.X);
    FLOAT larger = widthIsLarger ? local.X : local.Y;
    FLOAT smaller = widthIsLarger ? local.Y : local.X;
    BYTE* const resolved = widget->DockTargets.bResolved;
    if (resolved[nextTo])
        larger = delta;
    else if (resolved[nearest])
        smaller = delta;

    const UBOOL nextToWasResolved = resolved[nextTo];
    if (!resolved[nearest]) {
        widget->Position.Value[nearest] = widget->GetPosition(static_cast<BYTE>(nearest), EVALPOS_PixelViewport, 0) + larger - origin.X;
        widget->Position.ScaleType[nearest] = EVALPOS_PixelViewport;
        resolved[nearest] = 1;
    }
    if (!nextToWasResolved) {
        widget->Position.Value[nextTo] = widget->GetPosition(static_cast<BYTE>(nextTo), EVALPOS_PixelViewport, 0) + smaller - origin.Y;
        widget->Position.ScaleType[nextTo] = EVALPOS_PixelViewport;
        resolved[nextTo] = 1;
    }
    widget->Rotation.Anchor.Value[0] = anchorX;
    widget->Rotation.Anchor.Value[1] = anchorY;
    widget->Rotation.Anchor.ScaleType[0] = EVALPOS_PixelViewport;
    widget->Rotation.Anchor.ScaleType[1] = EVALPOS_PixelViewport;
}
