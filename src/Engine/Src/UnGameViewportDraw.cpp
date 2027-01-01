// one frame of the game: the view of each player, their huds, the menus and the lists for developers.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>

#include "UnContentStreaming.h"
#include "UnAudio.h"
#include "EngineNames.h"
#include "UnCanvas.h"
#include "UnClient.h"
#include "UnFile.h"
#if defined(__vita__)
#include "UnFullScreenMovie.h"
#endif
#include "UnMap.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnParticleRender.h"
#include "UnPaths.h"
#include "UnStatChart.h"
#include "UnSystem.h"
#include "UnViewport.h"
#include "UnWorld.h"
#include "PortStages.h"

#if defined(__vita__)
namespace port::gfx {
void ViewScaleSize(int32_t width, int32_t height, int32_t* drawnWidth, int32_t* drawnHeight); // PortGfx.h
}
#endif

void BeginRenderingViewFamily(FCanvas* canvas, FSceneViewFamily* family); // 82554f90
UBOOL ReadPixels(FViewport* viewport, TArray<FColor>& pixels);            // 824a3610

extern UBOOL GViewportNeedsRedraw; // 82bfa0d4

// a screenshot larger than the screen is drawn in tiles that overlap by a margin
UBOOL GIsTiledScreenshot;                // 82bfa0b8
INT GScreenshotTile;                     // 82bfa0bc
INT GScreenshotResolutionMultiplier = 2; // 82bb7be8
INT GScreenshotMargin = 64;              // 82bb7bec
INT GScreenshotRect[4];                  // 82c0c948, left, top, right and bottom
UBOOL GShowFrameTime;                    // 82bfa0cc
UBOOL GShowLevelStatus;                  // 82bfa0d0
UBOOL GIsScreenshotRequested;            // 82bfa0c0
UBOOL GIsDumpingMovie;                   // 82bf526c

TArray<FStreamingViewInfo> GStreamingViewInfos;

static constexpr FLinearColor Black{0.f, 0.f, 0.f, 1.f}, White{1.f, 1.f, 1.f, 1.f}; // 82bbe160, 82bbe150

// 824455d0
// port: where the first view of the last frame looked from, for what is done less often far away (the list below is emptied
// after each tick)
FVector GPortViewOrigin;
UBOOL GPortHasView;
struct FPortTurns {
    DWORD Asked, Later;
};
FPortTurns GPortTurns[2];

void AddStreamingView(const FVector& origin, FLOAT screenSize, FLOAT fovScreenSize)
{
    GPortViewOrigin = origin;
    GPortHasView = 1;
    // what the rules for things done less often did, every 1,800 views
    static DWORD views;
    if (++views % 1800 == 0) {
        std::fprintf(stderr, "done less often in 1800 views: skeletal meshes on a turn in %u of %u ticks, particle systems in %u of %u\n",
                     static_cast<unsigned>(GPortTurns[0].Later), static_cast<unsigned>(GPortTurns[0].Asked), static_cast<unsigned>(GPortTurns[1].Later),
                     static_cast<unsigned>(GPortTurns[1].Asked));
        GPortTurns[0] = GPortTurns[1] = {};
    }
#if defined(__vita__)
    // the detail textures are asked for with goes by the pixels the view is drawn with: at half size a finer level is never read. the
    // largest size of the last ten seconds or so counts, or textures would come and go with the load. EDAY_TEXTURES_FOR_WHOLE_VIEW=1: 960x544
    static const UBOOL bWhole = std::getenv("EDAY_TEXTURES_FOR_WHOLE_VIEW") != nullptr;
    if (!bWhole) {
        static FLOAT most[4] = {1.f, 1.f, 1.f, 1.f};
        static DOUBLE turnAt;
        static INT now;
        int32_t drawnX = 960, drawnY = 544;
        port::gfx::ViewScaleSize(960, 544, &drawnX, &drawnY);
        const DOUBLE time = appSeconds();
        if (time >= turnAt) {
            turnAt = time + 3.0;
            now = (now + 1) & 3;
            most[now] = 0.f;
        }
        most[now] = std::max(most[now], static_cast<FLOAT>(drawnX) / 960.f);
        const FLOAT share = std::max(std::max(most[0], most[1]), std::max(most[2], most[3]));
        screenSize *= share;
        fovScreenSize *= share;
    }
#endif
    GStreamingViewInfos.AddItem({origin, screenSize, fovScreenSize});
}

// 822e3d18
void UAudioDevice::SetListener(INT viewIndex, const FVector& location, const FVector& up, const FVector& right, const FVector& front)
{
    while (Listeners.Num() <= viewIndex)
        Listeners.AddItem(FListenerStruct{});
    Listeners(viewIndex) = {location, up, right, front};
}

// 8232f5b0: writes a picture with 24 bits per pixel under the next free number
void SaveBitmap(const TCHAR* name, INT width, INT height, const FColor* pixels)
{
    static INT nextNumber = -1; // 82bb7bf4
    constexpr INT MaxNumber = 65536, HeaderSize = 54, InfoSize = 40;
    const auto filename = [&](INT number) { return Printf(TEXT("%s%05i.bmp"), name, number); };
    if (nextNumber == -1)
        for (nextNumber = 0; nextNumber < MaxNumber && GFileManager->FileSize(*filename(nextNumber)) >= 0;)
            nextNumber++;
    const FString path = filename(nextNumber++);
    if (GFileManager->FileSize(*path) >= 0)
        return;
    FArchive* const file = GFileManager->CreateFileWriter(*path);
    if (!file)
        return;

    std::vector<BYTE> bytes;
    const auto put = [&](DWORD value, INT count) {
        for (INT i = 0; i < count; i++)
            bytes.push_back(static_cast<BYTE>(value >> (8 * i)));
    };
    const INT rowSize = (width * 3 + 3) & ~3, imageSize = rowSize * height;
    put('B' | 'M' << 8, 2);
    put(imageSize + HeaderSize, 4);
    put(0, 4);
    put(HeaderSize, 4);
    put(InfoSize, 4);
    put(width, 4);
    put(height, 4);
    put(1, 2);  // planes
    put(24, 2); // bits
    put(0, 4);  // no compression
    put(imageSize, 4);
    put(0, 16);
    // the last row comes first
    for (INT y = height - 1; y >= 0; y--) {
        for (INT x = 0; x < width; x++) {
            const FColor& color = pixels[y * width + x];
            put(color.B, 1);
            put(color.G, 1);
            put(color.R, 1);
        }
        put(0, rowSize - width * 3);
    }
    file->Serialize(bytes.data(), static_cast<INT>(bytes.size()));
    delete file;
}

// moves and scales what a view shows so that one tile of the large picture fills it
static void ApplyScreenshotTile(FSceneView& view, const FViewport& viewport)
{
    const INT scale = GScreenshotResolutionMultiplier, margin = GScreenshotMargin;
    const auto tilesAlong = [&](INT size) { return static_cast<INT>(std::ceil(static_cast<FLOAT>(scale * size) / static_cast<FLOAT>(size - margin * 2))); };
    const INT columns = tilesAlong(viewport.GetSizeX());
    const INT sizeX = static_cast<INT>(view.SizeX), sizeY = static_cast<INT>(view.SizeY);
    GScreenshotRect[0] = static_cast<INT>(view.X);
    GScreenshotRect[1] = static_cast<INT>(view.Y);
    GScreenshotRect[2] = static_cast<INT>(view.X + view.SizeX);
    GScreenshotRect[3] = static_cast<INT>(view.Y + view.SizeY);

    const INT column = GScreenshotTile % columns, row = GScreenshotTile / columns;
    const auto offsetOf = [&](INT size, INT index) { return (scale * size - size) / 2 - (index * size - (index * 2 + 1) * margin); };
    FMatrix translation = MatrixIdentity, scaling = MatrixIdentity;
    translation.WPlane.X = static_cast<FLOAT>(offsetOf(sizeX, column)) * 2.f / static_cast<FLOAT>(scale * sizeX);
    translation.WPlane.Y = static_cast<FLOAT>(offsetOf(sizeY, row)) * -2.f / static_cast<FLOAT>(scale * sizeY);
    scaling.XPlane.X = scaling.YPlane.Y = static_cast<FLOAT>(scale);
    view.ViewProjectionMatrix = view.ViewMatrix * view.ProjectionMatrix * translation * scaling;
    view.InvViewProjectionMatrix = MatrixInverse(view.ViewProjectionMatrix);
}

static void MoveListener(UAudioDevice& audio, INT viewIndex, const FVector& location, const FMatrix& view)
{
    const FMatrix toWorld = MatrixInverse(view);
    const FVector right = MatrixRow(toWorld, 0), up = MatrixRow(toWorld, 1);
    audio.SetListener(viewIndex, location, SafeNormal(up), SafeNormal(right), SafeNormal(Cross(right, up)));
}

static void ChangeReverb(UAudioDevice& audio, const FVector& location)
{
    FReverbSettings wanted;
    GWorld->GetWorldInfo()->GetReverbSettings(location, wanted);
    if (wanted.ReverbType == audio.CurrentReverbSettings.ReverbType)
        return;
    const FReverbSettings before = audio.PreviousReverbSettings;
    audio.PreviousReverbSettings = audio.CurrentReverbSettings;
    audio.CurrentReverbSettings = wanted;
    audio.SetReverb(before);
}

// script draws in pixels from the corner of the view of its player
static void PushViewOrigin(FCanvas* canvas, UCanvas* canvasObject, FSceneView* view)
{
    const FRenderTarget& target = *canvas->RenderTarget;
    const FVector2D layout = GetLayoutSize(target);
    const FLOAT scaleX = layout.X / static_cast<FLOAT>(target.GetSizeX()), scaleY = layout.Y / static_cast<FLOAT>(target.GetSizeY());
    canvasObject->SizeX = static_cast<INT>(view->SizeX * scaleX + 0.5f);
    canvasObject->SizeY = static_cast<INT>(view->SizeY * scaleY + 0.5f);
    canvasObject->SceneView = view;
    canvasObject->Init();
    FMatrix origin = MatrixIdentity;
    origin.WPlane.X = view->X * scaleX;
    origin.WPlane.Y = view->Y * scaleY;
    canvas->PushAbsoluteTransform(origin);
}

static FString OutermostName(const UObject* object)
{
    if (!object)
        return TEXT("None");
    while (object->Outer)
        object = object->Outer;
    return object->GetName();
}

// the level under the feet of a player. the last player who stands on something counts.
static const UObject* FindPlayerLevel()
{
    constexpr FLOAT Depth = 256.f;
    constexpr DWORD GroundFlags = 0x6086;
    const UObject* found = nullptr;
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController) {
        const APlayerController* const player = Cast<APlayerController>(controller);
        if (!player || !player->Pawn)
            continue;
        const FVector start = player->Pawn->Location;
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, player->Pawn, MakeVector(start.X, start.Y, start.Z - Depth), start, GroundFlags);
        if (hit.Level)
            found = hit.Level;
        else if (hit.Actor)
            found = hit.Actor->Outer;
        else if (hit.Component)
            found = hit.Component->Owner->Outer;
    }
    return found;
}

enum ELevelStatus { LEVEL_Unloaded, LEVEL_InMemory, LEVEL_Hidden, LEVEL_BecomingVisible, LEVEL_Visible, LEVEL_Preloading };

static ELevelStatus StatusOf(const ULevelStreaming* streaming)
{
    ULevel* const level = streaming->LoadedLevel;
    if (level && !streaming->bHasUnloadRequestPending) {
        for (INT i = 0; i < GWorld->Levels.Num(); i++)
            if (GWorld->Levels(i) == level)
                return level->Field164 ? LEVEL_BecomingVisible : LEVEL_Visible;
        return LEVEL_Hidden;
    }
    UObject* const package = UObject::StaticFindObjectFast(UPackage::StaticClass(), nullptr, streaming->PackageName);
    const UObject* const world = package ? UObject::StaticFindObjectFast(UWorld::StaticClass(), package, NAME_TheWorld) : nullptr;
    return world ? LEVEL_InMemory : LEVEL_Unloaded;
}

static void DrawLevelStatus(FCanvas* canvas)
{
    TMap<FName, INT> levels;
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
        const ULevelStreaming* const streaming = info->StreamingLevels(i);
        if (streaming && streaming->PackageName != NAME_None && streaming->PackageName != GWorld->GetOutermost()->Name)
            levels.Set(streaming->PackageName, StatusOf(streaming));
    }
    if (const UGameEngine* const engine = Cast<UGameEngine>(GEngine))
        for (INT i = 0; i < engine->LevelsToLoadForPendingMapChange.Num(); i++)
            levels.Set(engine->LevelsToLoadForPendingMapChange(i), LEVEL_Preloading);

    constexpr FLOAT Left = 100.f, LineHeight = 12.f;
    UFont* const font = GEngine->SmallFont;
    const auto drawWithShadow = [&](FLOAT y, const TCHAR* text, const FLinearColor& color) {
        DrawString(canvas, Left + 1.f, y + 1.f, text, font, Black);
        DrawString(canvas, Left, y, text, font, color);
    };
    drawWithShadow(20.f, TEXT("Level streaming"), White);

    const FString playerLevel = OutermostName(FindPlayerLevel());
    const FString persistent = OutermostName(GWorld->PersistentLevel);
    drawWithShadow(32.f, *Printf(playerLevel == persistent ? TEXT("-> %s") : TEXT("   %s"), *persistent), {127 / 255.f, 127 / 255.f, 127 / 255.f, 1.f});

    static constexpr FLinearColor StatusColors[] = {
        {0.f, 1.f, 0.f, 1.f}, {0.f, 0.f, 1.f, 1.f}, {1.f, 1.f, 0.f, 1.f}, {1.f, 128 / 255.f, 0.f, 1.f}, {1.f, 0.f, 0.f, 1.f}, {1.f, 0.f, 1.f, 1.f}};
    FLOAT y = 44.f;
    for (INT i = 0; i < levels.Pairs.Num(); i++, y += LineHeight) {
        FString text = levels.Pairs(i).Key.ToString();
        const INT status = levels.Pairs(i).Value;
        const UPackage* const package = static_cast<UPackage*>(UObject::StaticFindObject(UPackage::StaticClass(), nullptr, *text, 0));
        if (package && package->LoadTime > 0.f && status != LEVEL_Unloaded) {
            text += *Printf(TEXT(" - %4.1f sec"), static_cast<DOUBLE>(package->LoadTime));
        } else {
            const FLOAT percentage = UObject::GetAsyncLoadPercentage(text);
            if (percentage >= 0.f)
                text += *Printf(TEXT(" - %3i %%"), static_cast<INT>(percentage));
        }
        text = Printf(playerLevel == text ? TEXT("->  %s") : TEXT("    %s"), *text);
        DrawShadowedString(canvas, Left + 4.f, y, *text, font, StatusColors[status]);
    }
}

static void DrawFrameTime(FCanvas* canvas, const FViewport* viewport)
{
    static DOUBLE last; // 82c0e918
    const DOUBLE now = appSeconds();
    const FString text = Printf(TEXT("%4.1f ms"), (now - last) * 1000.0);
    last = now;
    const FLOAT x = GetLayoutSize(*viewport).X - 220.f;
    DrawString(canvas, x + 1.f, 121.f, *text, GEngine->MediumFont, Black);
    DrawString(canvas, x, 120.f, *text, GEngine->MediumFont, White);
}

static void SaveScreenshot(FViewport* viewport)
{
    TArray<FColor> pixels;
    if (ReadPixels(viewport, pixels)) {
        GFileManager->MakeDirectory(*GSys->ScreenShotPath, 1);
        const FString name = JoinPath(GSys->ScreenShotPath, GIsDumpingMovie ? TEXT("MovieFrame") : TEXT("ScreenShot"));
        SaveBitmap(*name, viewport->GetSizeX(), viewport->GetSizeY(), &pixels(0));
    }
    GIsScreenshotRequested = 0;
}

#if defined(__vita__)
void KeepPausePicture(const FRenderTarget* target);                    // UnSceneRendering.cpp
void DrawPausePicture(FCanvas* canvas, const FRenderTarget* target);   // UnSceneRendering.cpp
void FreePausePicture();                                               // UnSceneRendering.cpp
DWORD FinalPassOwedCount();                                            // UnSceneUberPostProcess.cpp

extern DOUBLE GCurrentTime; // LaunchEngineLoop.cpp

// port: a paused world stands still, so its last finished picture is kept and drawn under the huds and menus in place of a
// frame of the world. EDAY_PAUSE_PICTURE=0: the world is drawn in every frame
namespace {

// all that a paused world's picture is made from: while two frames have the same, they have the same picture
struct FPauseLook {
    static constexpr INT MaxViews = 4;
    const UWorld* World;
    const void* Scene;
    QWORD ShowFlags;
    FLOAT Time, Gamma;
    INT NumViews;
    struct FView {
        FMatrix View, Projection;
        const void* Chain;
        FLOAT Numbers[52];
    } Views[MaxViews];
};

void FillPauseLook(FPauseLook& look, const FSceneViewFamily& family)
{
    std::memset(&look, 0, sizeof(look));
    look.World = GWorld;
    look.Scene = family.Scene;
    look.ShowFlags = family.ShowFlags;
    look.Time = family.CurrentTime;
    look.Gamma = GEngine->Client->DisplayGamma;
    look.NumViews = family.Views.Num();
    for (INT i = 0; i < family.Views.Num() && i < FPauseLook::MaxViews; i++) {
        const FSceneView& view = *family.Views(i);
        FPauseLook::FView& to = look.Views[i];
        to.View = view.ViewMatrix;
        to.Projection = view.ProjectionMatrix;
        to.Chain = view.PostProcessChain;
        INT count = 0;
        const auto put = [&](FLOAT number) { to.Numbers[count++] = number; };
        const auto putVector = [&](const FVector& vector) {
            put(vector.X);
            put(vector.Y);
            put(vector.Z);
        };
        for (const FLOAT number : {view.X, view.Y, view.SizeX, view.SizeY, view.OverlayColor.R, view.OverlayColor.G, view.OverlayColor.B, view.OverlayColor.A,
                                   view.ColorScale.R, view.ColorScale.G, view.ColorScale.B, view.ColorScale.A})
            put(number);
        if (const FPostProcessSettings* const settings = view.PostProcessSettings) {
            put(1.f);
            for (const FLOAT number : {static_cast<FLOAT>(settings->bEnableBloom), static_cast<FLOAT>(settings->bEnableDOF), static_cast<FLOAT>(settings->bEnableMotionBlur),
                                       static_cast<FLOAT>(settings->bEnableSceneEffect), settings->Bloom_Scale, settings->DOF_FalloffExponent, settings->DOF_BlurKernelSize,
                                       settings->DOF_MaxNearBlurAmount, settings->DOF_MaxFarBlurAmount, static_cast<FLOAT>(settings->DOF_ModulateBlurColor.R),
                                       static_cast<FLOAT>(settings->DOF_ModulateBlurColor.G), static_cast<FLOAT>(settings->DOF_ModulateBlurColor.B),
                                       static_cast<FLOAT>(settings->DOF_ModulateBlurColor.A), static_cast<FLOAT>(settings->DOF_FocusType), settings->DOF_FocusInnerRadius,
                                       settings->DOF_FocusDistance, settings->MotionBlur_MaxVelocity, settings->MotionBlur_Amount, settings->Scene_Desaturation})
                put(number);
            putVector(settings->DOF_FocusPosition);
            putVector(settings->Scene_HighLights);
            putVector(settings->Scene_MidTones);
            putVector(settings->Scene_Shadows);
        }
    }
}

// a pause by a player or a paused menu. a load that blocks, a map change that waits and a movie over the screen are none
UBOOL IsPauseForPicture()
{
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    if (!info->Pauser || info->PauseDelay > info->TimeSeconds || info->bRequestedBlockOnAsyncLoading)
        return 0;
    if (const UGameEngine* const engine = Cast<UGameEngine>(GEngine); engine && engine->bShouldCommitPendingMapChange)
        return 0;
    return !(GFullScreenMovie && GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("")));
}

struct FPausePicture {
    FPauseLook Last;         // the look of the frame before
    UBOOL bHasLast = 0;
    UBOOL bKept = 0;         // frames are drawn over a kept picture
    UBOOL bHasTexture = 0;   // the rendering thread holds a picture
    UBOOL bTold = 0;         // this pause has its first log line
    DWORD Frames = 0;        // of this pause so far
    DWORD Same = 0;          // frames in a row with the look of the one before and nothing owed by the final pass
    DWORD Owed = 0;
    DWORD Over = 0, World = 0, Keeps = 0; // frames drawn over a picture, frames that drew the world, pictures kept
};
FPausePicture GPausePicture;
// when the world was last drawn. after a time without it (a kept picture, a movie, a load) the one before still counts until GAgesUntil
DOUBLE GWorldDrawnAt, GAgesFrom, GAgesUntil;
void NoteWorldDrawn()
{
    if (GWorldDrawnAt != 0. && GCurrentTime - GWorldDrawnAt > 1.) {
        GAgesFrom = GWorldDrawnAt;
        GAgesUntil = GCurrentTime + 2.;
    }
    GWorldDrawnAt = GCurrentTime;
}

// the pause is over, or the world's picture is not wanted: the picture goes, and the pause's second log line is written
void EndPausePicture(const char* why)
{
    FPausePicture& pause = GPausePicture;
    if (pause.bHasTexture)
        FreePausePicture();
    if (pause.bTold)
        std::fprintf(stderr, "pause picture: let go (%s): %u frames drawn over it, %u frames of the pause drew the world, kept %u times\n", why,
                     static_cast<unsigned>(pause.Over), static_cast<unsigned>(pause.World), static_cast<unsigned>(pause.Keeps));
    pause = FPausePicture();
}

enum EPausePicture { PAUSE_World, PAUSE_WorldKept, PAUSE_Picture };

// what this frame draws under the huds: the world, the world with its picture kept after it, or the kept picture
EPausePicture NextPausePicture(const FSceneViewFamily& family, UBOOL bWorldHidden)
{
    static const UBOOL bOn = [] {
        const char* const text = std::getenv("EDAY_PAUSE_PICTURE");
        return !text || text[0] != '0';
    }();
    FPausePicture& pause = GPausePicture;
    const char* why = nullptr;
    if (!bOn)
        return PAUSE_World;
    if (!IsPauseForPicture())
        why = "the pause ended";
    else if (bWorldHidden)
        why = "the world is not shown";
    else if (family.Views.Num() < 1 || family.Views.Num() > FPauseLook::MaxViews)
        why = "no view, or too many";
    else if (GIsTiledScreenshot || GIsScreenshotRequested || GIsDumpingMovie || family.DynamicShadowStats)
        why = "a screenshot or a table is made";
    if (why) {
        if (pause.Frames)
            EndPausePicture(why);
        return PAUSE_World;
    }

    FPauseLook look;
    FillPauseLook(look, family);
    const UBOOL bSame = pause.bHasLast && std::memcmp(&look, &pause.Last, sizeof(look)) == 0;
    std::memcpy(&pause.Last, &look, sizeof(look));
    pause.bHasLast = 1;
    pause.Frames++;
    if (pause.bKept && bSame) {
        pause.Over++;
        return PAUSE_Picture;
    }
    // (the look moved under a kept picture: the world is drawn again until it stands still once more)
    pause.bKept = 0;
    pause.World++;
    // the final pass still owes the picture something that is on its way: waited for, though not for longer than MostWaited frames
    constexpr DWORD StillFrames = 5, MostWaited = 120;
    const DWORD owed = FinalPassOwedCount();
    const UBOOL bSettled = owed == pause.Owed || pause.Frames >= MostWaited;
    pause.Owed = owed;
    pause.Same = bSame && bSettled ? pause.Same + 1 : 0;
    if (pause.Same < StillFrames)
        return PAUSE_World;
    pause.bKept = pause.bHasTexture = 1;
    pause.Keeps++;
    pause.Same = 0;
    if (!pause.bTold) {
        pause.bTold = 1;
        std::fprintf(stderr, "pause picture: kept after %u frames of the pause: the world is not drawn under the menus until its look changes or the pause ends\n",
                     static_cast<unsigned>(pause.Frames));
    }
    return PAUSE_WorldKept;
}

}

// the clock the textures' ages are taken by. it stands still while the world is not drawn (under a menu, in a movie or a load) and for
// two seconds after: else every texture loses its detail in a minute and a half of that, and the game goes on blurred
DOUBLE GetTextureAgeClock()
{
    if (GCurrentTime < GAgesUntil)
        return GAgesFrom;
    return GWorldDrawnAt != 0. && GCurrentTime - GWorldDrawnAt > 1. ? GWorldDrawnAt : GCurrentTime;
}

// the screen is not drawn for a while (a load, a movie): no picture is held through it
void LetGoPausePicture(const char* why)
{
    if (GPausePicture.Frames)
        EndPausePicture(why);
}
#endif

// 8237ace8
void UGameViewportClient::Draw(FViewport* viewport, FCanvas* canvas)
{
    GViewportNeedsRedraw = 0;
    UCanvas* canvasObject = static_cast<UCanvas*>(UObject::StaticFindObject(UCanvas::StaticClass(), GObjTransientPkg, TEXT("CanvasObject"), 0));
    if (!canvasObject) {
        canvasObject = static_cast<UCanvas*>(StaticConstructObject(UCanvas::StaticClass(), GObjTransientPkg, FName(TEXT("CanvasObject"))));
        canvasObject->ObjectFlags |= RF_RootSet;
    }
    canvasObject->Canvas = canvas;

    const UBOOL isGathering = GWorld->bGatherDynamicShadowStatsSnapshot;
    if (isGathering)
        GWorld->DynamicShadowStats.Empty();
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    FSceneViewFamilyContext family;
    family.RenderTarget = viewport;
    family.Scene = static_cast<FSceneInterface*>(GWorld->Scene);
    family.ShowFlags = ShowFlags;
    family.CurrentTime = info->TimeSeconds;
    family.CurrentRealTime = info->RealTimeSeconds;
    family.DynamicShadowStats = isGathering ? &GWorld->DynamicShadowStats : nullptr;

    UAudioDevice* const audio = GEngine->Client->GetAudioDevice();
    std::vector<FSceneView*> playerViews(GEngine->GamePlayers.Num());
    UBOOL isReverbSet = 0;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        ULocalPlayer* const player = GEngine->GamePlayers(i);
        FVector location;
        FRotator rotation{0, 0, 0};
        FSceneView* const view = player->Actor ? player->CalcSceneView(&family, location, rotation, viewport) : nullptr;
        if (!view)
            continue;
        if (GIsTiledScreenshot)
            ApplyScreenshotTile(*view, *viewport);
        playerViews[i] = view;
        if (audio) {
            MoveListener(*audio, i, location, view->ViewMatrix);
            // there is one room for all players, that of the first
            if (!isReverbSet)
                ChangeReverb(*audio, location);
            isReverbSet = 1;
        }
        if (!bDisableWorldRendering) {
            PushViewOrigin(canvas, canvasObject, view);
            player->Actor->ProcessEvent(player->Actor->FindFunctionChecked(ENGINE_PreRender), &canvasObject);
            canvas->PopTransform();
        }
        AddStreamingView(view->ViewOrigin, view->SizeX, view->SizeX * view->ProjectionMatrix.XPlane.X);
    }

    GWorld->UpdateLevelStreaming(&family.Views);
#if defined(__vita__)
    const EPausePicture pausePicture = NextPausePicture(family, bDisableWorldRendering);
    if (pausePicture == PAUSE_Picture) {
        DrawPausePicture(canvas, viewport);
    } else if (!bDisableWorldRendering) {
        NoteWorldDrawn();
        STAGE_SCOPE("game: the view handed to the renderer");
        BeginRenderingViewFamily(canvas, &family);
        if (pausePicture == PAUSE_WorldKept)
            KeepPausePicture(viewport);
    }
#else
    if (!bDisableWorldRendering)
        BeginRenderingViewFamily(canvas, &family);
#endif
    if (GWorld->bGatherDynamicShadowStatsSnapshot) {
        // the editor's window shows the table, a log of it is not in this build
        constexpr DWORD CALLBACK_DynamicShadowStats = 0x13;
        GWorld->bGatherDynamicShadowStatsSnapshot = 0;
        if (GCallbackEvent)
            GCallbackEvent->Send(CALLBACK_DynamicShadowStats);
    }

    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        const APlayerController* const controller = GEngine->GamePlayers(i)->Actor;
        if (!controller || !playerViews[i])
            continue;
        if (GWorld->LineBatcher)
            GWorld->LineBatcher->BatchedLines.Empty();
        PushViewOrigin(canvas, canvasObject, playerViews[i]);
        if (AHUD* const hud = controller->myHUD) {
            STAGE_SCOPE("game: hud drawn by its scripts");
            hud->Canvas = canvasObject;
            hud->ProcessEvent(hud->FindFunctionChecked(ENGINE_PostRender), nullptr);
            hud->Canvas = nullptr;
        }
        canvas->PopTransform();
        if (i == 0) {
            struct {
                FVector2D Min{0.f, 0.f}, Max{1.f, 1.f};
            } parms;
            ProcessEvent(FindFunctionChecked(ENGINE_GetSubtitleRegion), &parms);
            const FVector2D size = GetLayoutSize(*canvas->RenderTarget);
            FSubtitleRegion region{static_cast<INT>(parms.Min.X * size.X), static_cast<INT>(parms.Min.Y * size.Y), static_cast<INT>(parms.Max.X * size.X),
                static_cast<INT>(parms.Max.Y * size.Y)};
            FSubtitleManager::Get().DisplaySubtitles(canvas, region);
        }
    }

    // what follows covers the whole screen
    const FVector2D layout = GetLayoutSize(*viewport);
    canvasObject->SizeX = static_cast<INT>(layout.X);
    canvasObject->SizeY = static_cast<INT>(layout.Y);
    canvasObject->SceneView = nullptr;
    canvasObject->Init();
    STAGE_SCOPE("game: menus drawn");
    UIController->SceneClient->RenderScenes(canvas);
    ProcessEvent(FindFunctionChecked(ENGINE_PostRender), &canvasObject);
    if (GShowFrameTime)
        DrawFrameTime(canvas, viewport);
    if (GShowLevelStatus)
        DrawLevelStatus(canvas);
    if (GStatChart)
        GStatChart->Render(canvas);
    if (GIsDumpingMovie || GIsScreenshotRequested)
        SaveScreenshot(viewport);
}
