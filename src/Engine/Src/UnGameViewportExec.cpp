// the console commands of the viewport, and what of its keys and pixels is asked for.
#include <algorithm>
#include <cstring>

#include "Crt.h"
#include "EngineNames.h"
#include "UnCanvas.h"
#include "UnClass.h"
#include "UnInit.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevices.h"
#include "UnRenderingThread.h"
#include "UnSceneRenderTargets.h"
#include "UnViewport.h"
#include "UnWorld.h"

void StringSize(FRenderParameters& parameters, const TCHAR* text); // 82385590

extern UBOOL GIsTiledScreenshot;              // 82bfa0b8
extern INT GScreenshotResolutionMultiplier;   // 82bb7be8
extern INT GScreenshotMargin;                 // 82bb7bec
extern UBOOL GShowFrameTime;                  // 82bfa0cc
extern UBOOL GShowLevelStatus;                // 82bfa0d0
extern UBOOL GIsScreenshotRequested;          // 82bfa0c0
extern UBOOL GIsAllowingParticles;            // 82bb7190

namespace {

constexpr QWORD Bit(INT number) { return QWORD(1) << number; }

constexpr QWORD SHOW_ViewMode = Bit(45) | 0xf800;
constexpr QWORD SHOW_Collision = Bit(34), SHOW_CollisionZeroExtent = 0x20000, SHOW_CollisionNonZeroExtent = 0x10000, SHOW_CollisionRigidBody = 0x40000;
constexpr QWORD SHOW_AnyCollision = SHOW_Collision | SHOW_CollisionZeroExtent | SHOW_CollisionNonZeroExtent | SHOW_CollisionRigidBody;
constexpr QWORD SHOW_Paths = Bit(46);

struct FShowFlag {
    const TCHAR* Name;
    QWORD Flag;
};
const FShowFlag ShowFlagNames[] = {
    {TEXT("BOUNDS"), Bit(37)},
    {TEXT("BSP"), Bit(40)},
    {TEXT("COLLISION"), SHOW_Collision},
    {TEXT("CONSTRAINTS"), Bit(42)},
    {TEXT("COVER"), Bit(62)},
    {TEXT("DECALINFO"), 0x4},
    {TEXT("DECALS"), 0x2},
    {TEXT("DYNAMICSHADOWS"), 0x20},
    {TEXT("FOG"), Bit(43)},
    {TEXT("FOLIAGE"), Bit(44)},
    {TEXT("HITPROXIES"), Bit(51)},
    {TEXT("LEVELCOLORATION"), 0x400},
    {TEXT("MESHEDGES"), Bit(47)},
    {TEXT("MISSINGCOLLISION"), 0x1},
    {TEXT("NAVNODES"), Bit(57)},
    {TEXT("PARTICLES"), Bit(58)},
    {TEXT("PATHS"), SHOW_Paths},
    {TEXT("PERFORMANCECOLORATION"), 0x80},
    {TEXT("PORTALS"), Bit(50)},
    {TEXT("POSTPROCESS"), 0x40},
    {TEXT("SHADOWFRUSTUMS"), Bit(52)},
    {TEXT("SKELMESHES"), Bit(41)},
    {TEXT("SPRITES"), 0x200},
    {TEXT("STATICMESHES"), Bit(38)},
    {TEXT("TERRAIN"), Bit(39)},
    {TEXT("TERRAINPATCHES"), Bit(61)},
    {TEXT("UNLITTRANSLUCENCY"), Bit(49)},
    {TEXT("ZEROEXTENT"), SHOW_CollisionZeroExtent},
    {TEXT("NONZEROEXTENT"), SHOW_CollisionNonZeroExtent},
    {TEXT("RIGIDBODY"), SHOW_CollisionRigidBody},
};

// in the order that NEXTVIEWMODE goes through
enum EViewMode { VIEW_Wireframe, VIEW_BrushWireframe, VIEW_Unlit, VIEW_Lit, VIEW_LightingOnly, VIEW_LightComplexity, VIEW_Max };
constexpr QWORD ViewModeFlags[VIEW_Max] = {
    Bit(45) | 0x800, 0x8800, Bit(45) | 0x2000, Bit(45) | 0x3000, Bit(45) | 0x1000, Bit(45) | 0x4000,
};

// a player that may cheat may look at the world in other ways
UBOOL HasPlayerWithCheats(const UEngine* engine)
{
    for (INT i = 0; i < engine->GamePlayers.Num(); i++)
        if (engine->GamePlayers(i) && engine->GamePlayers(i)->Actor && engine->GamePlayers(i)->Actor->CheatManager)
            return 1;
    return 0;
}

void SetViewMode(QWORD& showFlags, EViewMode mode) { showFlags = (showFlags & ~SHOW_ViewMode) | ViewModeFlags[mode]; }

void StepViewMode(QWORD& showFlags, INT step)
{
    INT mode = VIEW_Lit;
    for (INT i = 0; i < VIEW_Max; i++)
        if ((showFlags & SHOW_ViewMode) == ViewModeFlags[i])
            mode = (i + step + VIEW_Max) % VIEW_Max;
    SetViewMode(showFlags, static_cast<EViewMode>(mode));
}

// the component that draws the paths of a node is made when it is first needed
template <class T> void ShowPathComponent(ANavigationPoint* node, UBOOL bHidden)
{
    for (INT i = 0; i < node->Components.Num(); i++)
        if (T* const component = Cast<T>(node->Components(i))) {
            component->SetHidden(bHidden);
            return;
        }
    T* const component = static_cast<T*>(UObject::StaticConstructObject(T::StaticClass(), node));
    component->SetHidden(bHidden);
    node->AttachComponent(component);
}

const TCHAR* FindEither(const TCHAR* text, TCHAR a, TCHAR b)
{
    for (const TCHAR wanted : {a, b})
        for (const TCHAR* c = text; *c; c++)
            if (*c == wanted)
                return c;
    return nullptr;
}

// 824a3610, the part on the render thread
struct FReadSurfaceCommand : FRenderCommand {
    FReadSurfaceCommand(FViewport* viewport, TArray<BYTE>* data) : Viewport(viewport), Data(data) {}
    DWORD Execute() override
    {
        RHIReadSurfaceData(Viewport->RenderTargetSurfaceRHI, 0, 0, Viewport->GetSizeX() - 1, Viewport->GetSizeY() - 1, *Data);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("ReadSurfaceCommand"); }

    FViewport* Viewport;
    TArray<BYTE>* Data;
};

} // namespace

// 824a3610
UBOOL ReadPixels(FViewport* viewport, TArray<FColor>& pixels)
{
    TArray<BYTE> data;
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FReadSurfaceCommand>(viewport, &data);
    else
        FReadSurfaceCommand(viewport, &data).Execute();
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    const INT count = static_cast<INT>(viewport->GetSizeX() * viewport->GetSizeY());
    pixels.Empty(count);
    for (INT i = 0; i < count; i++) {
        FColor color;
        memcpy(&color, &data(i * static_cast<INT>(sizeof(FColor))), sizeof(FColor));
        pixels.AddItem(color);
    }
    return 1;
}

// 8237d260
UBOOL UGameViewportClient::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    UEngine* const engine = static_cast<UEngine*>(Outer);
    FViewport* const viewport = static_cast<FViewport*>(Viewport);
    if (ParseCommand(&cmd, TEXT("SHOW"))) {
        for (const FShowFlag& entry : ShowFlagNames) {
            if (!ParseCommand(&cmd, entry.Name))
                continue;
            ShowFlags ^= entry.Flag;
            if (entry.Flag & SHOW_AnyCollision) {
                // only one kind of collision at a time
                ShowFlags &= ~(entry.Flag ^ SHOW_AnyCollision);
                for (FObjectIterator it(UPrimitiveComponent::StaticClass()); it; ++it) {
                    UPrimitiveComponent* const component = static_cast<UPrimitiveComponent*>(*it);
                    if (component->HiddenGame && component->CollideActors && (!component->Owner || component->Owner->bCollideActors))
                        component->SetHidden(0);
                }
            } else if (entry.Flag == SHOW_Paths) {
                const UBOOL bHidden = !(ShowFlags & SHOW_Paths);
                for (FActorIterator it; it; ++it) {
                    if (ACoverLink* const link = Cast<ACoverLink>(*it))
                        ShowPathComponent<UCoverMeshComponent>(link, bHidden);
                    else if (ANavigationPoint* const node = Cast<ANavigationPoint>(*it))
                        ShowPathComponent<UPathRenderingComponent>(node, bHidden);
                }
            }
            return 1;
        }
        for (const FShowFlag& entry : ShowFlagNames)
            ar.Logf(TEXT("%s : %s"), entry.Name, ShowFlags & entry.Flag ? TEXT("TRUE") : TEXT("FALSE"));
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("VIEWMODE"))) {
        if (!HasPlayerWithCheats(engine))
            return 1;
        if (ParseCommand(&cmd, TEXT("WIREFRAME")))
            SetViewMode(ShowFlags, VIEW_Wireframe);
        else if (ParseCommand(&cmd, TEXT("BRUSHWIREFRAME")))
            SetViewMode(ShowFlags, VIEW_BrushWireframe);
        else if (ParseCommand(&cmd, TEXT("UNLIT")))
            SetViewMode(ShowFlags, VIEW_Unlit);
        else if (ParseCommand(&cmd, TEXT("LIGHTINGONLY")))
            SetViewMode(ShowFlags, VIEW_LightingOnly);
        else if (ParseCommand(&cmd, TEXT("LIGHTCOMPLEXITY")))
            SetViewMode(ShowFlags, VIEW_LightComplexity);
        else
            SetViewMode(ShowFlags, VIEW_Lit);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("NEXTVIEWMODE"))) {
        if (HasPlayerWithCheats(engine))
            StepViewMode(ShowFlags, 1);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("PREVVIEWMODE"))) {
        if (HasPlayerWithCheats(engine))
            StepViewMode(ShowFlags, -1);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("STAT"))) {
        if (ParseCommand(&cmd, TEXT("FPS")))
            GShowFrameTime ^= 1;
        else if (ParseCommand(&cmd, TEXT("LEVELS")))
            GShowLevelStatus ^= 1;
        else
            return 0;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("DUMPDYNAMICSHADOWSTATS"))) {
        GWorld->bGatherDynamicShadowStatsSnapshot = 1;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("PRECACHE"))) {
        Precache();
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SETRES"))) {
        if (viewport) {
            // the size, then w for a window or f for the whole screen
            const INT width = appAtoi(cmd);
            const TCHAR* const x = FindEither(cmd, 'x', 'X');
            const TCHAR* const rest = x ? x + 1 : TEXT("");
            const INT height = appAtoi(rest);
            UBOOL bFullscreen = viewport->IsFullscreen();
            if (FindEither(rest, 'w', 'W'))
                bFullscreen = 0;
            else if (FindEither(rest, 'f', 'F'))
                bFullscreen = 1;
            if (width && height)
                static_cast<FViewportFrame*>(ViewportFrame)->Resize(width, height, bFullscreen);
        }
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("TILEDSHOT"))) {
        GIsTiledScreenshot = 1;
        GScreenshotResolutionMultiplier = std::clamp(appAtoi(cmd), 2, 128);
        const TCHAR* const margin = FindEither(cmd, ' ', ' ');
        GScreenshotMargin = margin ? std::clamp(appAtoi(margin), 0, 320) : 64;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SHOT")) || ParseCommand(&cmd, TEXT("SCREENSHOT"))) {
        if (viewport)
            GIsScreenshotRequested = 1;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("KILLPARTICLES"))) {
        for (FObjectIterator it(UParticleSystemComponent::StaticClass()); it; ++it) {
            UParticleSystemComponent* const component = static_cast<UParticleSystemComponent*>(*it);
            component->DeactivateSystem();
            component->KillParticlesForced();
        }
        GIsAllowingParticles = 0;
        return 1;
    }
    return UIController->Exec(cmd, ar) || ScriptConsoleExec(cmd, ar, nullptr) || engine->Exec(cmd, ar);
}

// 82384e78: whoever listens hears that all keys are up
void UPlayerInput::ResetInput()
{
    if (const ULocalPlayer* const player = Cast<ULocalPlayer>(static_cast<const APlayerController*>(Outer)->Player)) {
        // script may change the list
        const TArray<FName> keys = PressedKeys;
        for (INT i = 0; i < keys.Num(); i++) {
            struct {
                INT ControllerId;
                FName Key;
                BYTE Event;
                FLOAT AmountDepressed;
                BITFIELD bGamepad : 1;
                BITFIELD : 0;
                BITFIELD ReturnValue : 1;
            } parms{player->ControllerId, keys(i), 1 /* IE_Released */, 0.f, 0, 0};
            ProcessEvent(FindFunctionChecked(ENGINE_InputKey), &parms);
        }
    }
    PressedKeys.Empty();
}

// 822d9218: a line under the character that is typed next
void UConsoleEntry::Render_Widget(FCanvas* canvas)
{
    const UUIObject* owner;
    const UUIComp_DrawString* renderer;
    if (InputText) {
        owner = InputText;
        renderer = InputText->StringRenderComponent;
    } else if (InputBox) {
        owner = InputBox;
        renderer = InputBox->StringRenderComponent;
    } else {
        return;
    }
    if (!bRenderCursor)
        return;
    static const INT promptLength = FString(TEXT("(> ")).Len(); // 82bb81b0
    const UUIString* const string = renderer->ValueString;
    INT position = CursorPosition + promptLength, node = 0;
    FLOAT y = 0.f;
    for (; node < string->Nodes.Num() - 1; node++) {
        const INT length = static_cast<INT>(appStrlen(string->Nodes(node)->GetValue(1)));
        if (position < length)
            break;
        position -= length;
        y += string->Nodes(node)->Extent.Y;
    }
    FString line;
    if (string->Nodes.Num() > 0)
        line = string->Nodes(node)->GetValue(1);
    FRenderParameters parameters{};
    parameters.Scaling = {1.f, 1.f};
    parameters.TextAlignment[0] = parameters.TextAlignment[1] = 3;
    parameters.DrawFont = Cast<UUIStyle_Text>(string->DefaultStringStyle->TextStyle.GetStyleData())->StyleFont;
    StringSize(parameters, *line.Left(position));
    DrawString(canvas, owner->RenderBounds[0] + parameters.DrawXL, owner->RenderBounds[1] + owner->DockTargets.DockPadding[3] + y, TEXT("_"), parameters.DrawFont, {1.f, 1.f, 1.f, 1.f});
}
