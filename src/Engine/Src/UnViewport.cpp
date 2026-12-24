// a frame of the window: from taking the screen to showing it, and the pictures larger than the screen.
#include "UnViewport.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

#include "Decomp.h"
#include "UnCanvas.h"
#include "UnFile.h"
#include "UnInit.h"
#include "UnParticleRender.h"
#include "UnPaths.h"
#include "UnRenderingThread.h"
#include "UnSceneRenderTargets.h"
#include "UnSystem.h"
#include "UnTextureResource.h"
#include "UnVertexFactory.h"
#include "UnViewportClient.h"
#include "UnWorld.h"

UBOOL IsInRenderingThread();                                                              // 82445210
void ReleasePendingResources();                                                           // 825888d0
void AddStreamingView(const FVector& origin, FLOAT screenSize, FLOAT fovScreenSize);      // 824455d0
UBOOL ReadPixels(FViewport* viewport, TArray<FColor>& pixels);                            // 824a3610
extern UBOOL GIsTiledScreenshot;           // 82bfa0b8
extern INT GScreenshotTile;                // 82bfa0bc
extern INT GScreenshotResolutionMultiplier; // 82bb7be8
extern INT GScreenshotMargin;              // 82bb7bec
extern INT GScreenshotRect[4];             // 82c0c948

UBOOL GAreScreenUpdatesEnabled = 1;                  // 82bb700c
static INT GNumberOfNextTiledScreenshot = -1;        // 82bb7010
static FRHIViewport* GDrawingViewport;               // 82bfa514
static TArray<FRHIViewport*> GViewports;             // 82c0cc50

// 824a5170: copies the back buffer to the front and shows it. a frame of a cinematic waits longer for the screen.
void RHIPresent(UBOOL bLockToVsync) { NOT_PORTED(0x824a5170); }

// 824873d8, 824876d0: the targets that wait for their update get it first
static void RHIBeginDrawingViewport(FRHIViewport* viewport)
{
    GDrawingViewport = viewport;
    FTextureRenderTargetResource::UpdateWaiting();
    for (auto& sampler : GDirect3DDevice->Samplers)
        sampler.Texture = nullptr;
    FSurfaceRHIRef backBuffer;
    backBuffer.Surface = GBackBufferSurface;
    RHISetRenderTargets(GDirect3DDevice, backBuffer, FSurfaceRHIRef());
}

// 82487510
static void RHIEndDrawingViewport(UBOOL bPresent, UBOOL bLockToVsync)
{
    GDrawingViewport = nullptr;
    RHISetRenderTarget(GBackBufferSurface);
    RHISetDepthStencil(nullptr);
    for (auto& sampler : GDirect3DDevice->Samplers)
        sampler.Texture = nullptr;
    GDirect3DDevice->VertexShader = nullptr;
    constexpr INT numStreams = 16;
    for (INT stream = 0; stream < numStreams; stream++)
        RHISetStreamSource(GDirect3DDevice, stream, nullptr, 0);
    GDirect3DDevice->PixelShader = nullptr;
    ReleasePendingResources();
    if (bPresent)
        RHIPresent(bLockToVsync);
}

// 824872e0: the window is not used, the console has one screen
FRHIViewport::FRHIViewport(DWORD sizeX, DWORD sizeY, UBOOL bIsFullscreen) : SizeX(sizeX), SizeY(sizeY), bIsFullscreen(bIsFullscreen)
{
    GViewports.AddItem(this);
}
// 82487220
FRHIViewport::~FRHIViewport()
{
    if (const INT index = GViewports.FindItem(this); index != -1)
        GViewports.Remove(index);
}

// 824a34e8
FViewport::FViewport(FViewportClient* client) : ViewportClient(client), bRequiresHitProxyStorage(client->RequiresHitProxyStorage()) {}

// 824a42e8
void FViewport::UpdateViewportRHI(UBOOL bDestroyed, DWORD newSizeX, DWORD newSizeY, UBOOL bNewIsFullscreen)
{
    // nothing may still use the old screen
    GFlushStreaming();
    FlushRenderingCommands();
    SizeX = newSizeX;
    SizeY = newSizeY;
    bIsFullscreen = bNewIsFullscreen;
    if (bInitialized)
        Release();
    if (bDestroyed) {
        ViewportRHI = nullptr;
    } else {
        if (!ViewportRHI) {
            ViewportRHI = new FRHIViewport(SizeX, SizeY, bIsFullscreen);
        } else {
            ViewportRHI->SizeX = SizeX;
            ViewportRHI->SizeY = SizeY;
            ViewportRHI->bIsFullscreen = bIsFullscreen;
        }
        Init();
    }
    constexpr DWORD CALLBACK_ViewportResized = 0x29;
    GCallbackEvent->Send(CALLBACK_ViewportResized, this, 0);
}

// 824a4680
void FViewport::InitRHI()
{
    RenderTargetSurfaceRHI = FSurfaceRHIRef();
    RenderTargetSurfaceRHI.Surface = GBackBufferSurface;
    if (bRequiresHitProxyStorage) {
        HitProxyMap.SizeX = SizeX;
        HitProxyMap.SizeY = SizeY;
        constexpr DWORD surfaceFlags = 3;
        HitProxyMap.RenderTargetSurfaceRHI = RHICreateTargetableSurface(SizeX, SizeY, PF_A8R8G8B8, FTexture2DRHIRef(), surfaceFlags, TEXT("HitProxyColor"));
    }
}

// 824a4728
void FViewport::ReleaseRHI()
{
    HitProxyMap.RenderTargetSurfaceRHI = FSurfaceRHIRef();
    RenderTargetSurfaceRHI = FSurfaceRHIRef();
}

namespace {

class FBeginDrawingCommand final : public FRenderCommand {
public:
    explicit FBeginDrawingCommand(FViewport* viewport) : Viewport(viewport) {}
    // 824a4230
    DWORD Execute() override
    {
        RHIBeginDrawingViewport(Viewport->ViewportRHI);
        Viewport->RenderTargetSurfaceRHI = FSurfaceRHIRef();
        Viewport->RenderTargetSurfaceRHI.Surface = GBackBufferSurface;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("BeginDrawingCommand"); } // 824a4290

private:
    FViewport* Viewport;
};

class FEndDrawingCommand final : public FRenderCommand {
public:
    explicit FEndDrawingCommand(UBOOL bLockToVsync) : bLockToVsync(bLockToVsync) {}
    // 824a42a0, 824a3e18 for the tiles
    DWORD Execute() override
    {
        RHIEndDrawingViewport(1, bLockToVsync);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("EndDrawingCommand"); } // 824a42d8

private:
    UBOOL bLockToVsync;
};

class FReadSurfaceCommand final : public FRenderCommand {
public:
    FReadSurfaceCommand(FViewport* viewport, DWORD maxX, DWORD maxY, TArray<BYTE>* data) : Viewport(viewport), MaxX(maxX), MaxY(maxY), Data(data) {}
    // 824a38a8
    DWORD Execute() override
    {
        RHIReadSurfaceData(Viewport->RenderTargetSurfaceRHI, 0, 0, MaxX, MaxY, *Data);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("ReadSurfaceCommand"); } // 824a38f0

private:
    FViewport* Viewport;
    DWORD MaxX, MaxY;
    TArray<BYTE>* Data;
};

template <class T, class... A>
void RunRenderCommand(A... arguments)
{
    if (!IsInRenderingThread() && GIsThreadedRendering)
        EnqueueRenderCommand<T>(arguments...);
    else
        T(arguments...).Execute();
}

// a picture that is written in pieces
class FTiledBitmap {
public:
    // 824a30b0
    UBOOL Create(const TCHAR* name, INT width, INT height)
    {
        constexpr INT maxNumber = 65536;
        const auto filename = [&](INT number) { return Printf(TEXT("%s%05i.bmp"), name, number); };
        INT& number = GNumberOfNextTiledScreenshot;
        if (number == -1)
            for (number = 0; number < maxNumber && GFileManager->FileSize(*filename(number)) >= 0;)
                number++;
        const FString path = filename(number++);
        if (GFileManager->FileSize(*path) >= 0)
            return 0;
        File.reset(GFileManager->CreateFileWriter(*path));
        if (!File)
            return 0;
        Width = width;
        Height = height;
        RowSize = ((width + 1) * 3) & ~3;

        constexpr DWORD headerSize = 54, infoSize = 40;
        const DWORD imageSize = RowSize * height;
        Put('B' | 'M' << 8, 2);
        Put(imageSize + headerSize, 4);
        Put(0, 4);
        Put(headerSize, 4);
        Put(infoSize, 4);
        Put(width, 4);
        Put(height, 4);
        Put(1, 2);  // planes
        Put(24, 2); // bits
        Put(0, 4);  // no compression
        Put(imageSize, 4);
        Put(0, 4);
        Put(0, 4);
        Put(0, 4);
        Put(0, 4);
        PixelsStart = File->Tell();
        return 1;
    }

    // 824a3328: the last row comes first in the file. rect is the part of the pixels that is used, x and y its place in the picture.
    void Write(const TArray<FColor>& pixels, INT sizeX, INT x, INT y, const INT (&rect)[4])
    {
        const INT rows = std::min(rect[3] - rect[1], Height - y);
        INT columns = rect[2] - rect[0], padding = 0;
        if (columns >= Width - x) {
            columns = Width - x;
            padding = RowSize - Width * 3;
        }
        for (INT row = 0; row < rows; row++) {
            File->Seek(PixelsStart + (Height - rows - y + row) * RowSize + x * 3);
            for (INT column = 0; column < columns; column++) {
                const FColor& color = pixels((rect[1] + rows - 1 - row) * sizeX + rect[0] + column);
                Put(color.B, 1);
                Put(color.G, 1);
                Put(color.R, 1);
            }
            Put(0, padding);
        }
    }

private:
    void Put(DWORD value, INT count)
    {
        BYTE bytes[4];
        for (INT i = 0; i < count; i++)
            bytes[i] = static_cast<BYTE>(value >> (8 * i));
        if (count)
            File->Serialize(bytes, count);
    }

    std::unique_ptr<FArchive> File; // 0x00
    INT Width = 0, Height = 0;      // 0x04
    INT RowSize = 0;                // 0x0c
    INT PixelsStart = 0;            // 0x10
};

} // namespace

// 824a3900
static void DrawTiledScreenshot(FViewport* viewport)
{
    const INT sizeX = viewport->GetSizeX(), sizeY = viewport->GetSizeY(), scale = GScreenshotResolutionMultiplier;
    const auto tilesAlong = [&](INT size) { return static_cast<INT>(std::ceil(static_cast<FLOAT>(scale * size) / static_cast<FLOAT>(size - GScreenshotMargin * 2))); };
    const INT columns = tilesAlong(sizeX), numTiles = tilesAlong(sizeY) * columns;
    GFileManager->MakeDirectory(*GSys->ScreenShotPath, 1);
    const FString name = Printf(TEXT("%s\\Highres_Screenshot_"), *GSys->ScreenShotPath);

    FTiledBitmap bitmap;
    UBOOL bRead = 1;
    for (GScreenshotTile = 0; bRead && GScreenshotTile < numTiles; GScreenshotTile++) {
        RunRenderCommand<FBeginDrawingCommand>(viewport);
        FCanvas canvas(viewport);
        viewport->ViewportClient->Draw(viewport, &canvas);
        canvas.Flush();
        TArray<FColor> pixels;
        bRead = ReadPixels(viewport, pixels);
        RunRenderCommand<FEndDrawingCommand>(0);
        if (!bRead)
            continue;

        INT(&rect)[4] = GScreenshotRect;
        const INT fullX = rect[2] - rect[0], fullY = rect[3] - rect[1];
        rect[0] += GScreenshotMargin;
        rect[1] += GScreenshotMargin;
        rect[2] -= GScreenshotMargin;
        rect[3] -= GScreenshotMargin;
        if (GScreenshotTile == 0 && !bitmap.Create(*name, scale * fullX, scale * fullY))
            break;
        bitmap.Write(pixels, sizeX, (rect[2] - rect[0]) * (GScreenshotTile % columns), (rect[3] - rect[1]) * (GScreenshotTile / columns), rect);
    }
    GIsTiledScreenshot = 0;
}

// the game goes on while nothing is drawn: levels and textures still follow the players
static void UpdateStreamingWithoutDrawing(FViewport* viewport)
{
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    FSceneViewFamilyContext family;
    family.RenderTarget = viewport;
    family.Scene = static_cast<FSceneInterface*>(GWorld->Scene);
    family.ShowFlags = 0x4023bc200003362; // what the game shows at its start
    family.CurrentTime = info->TimeSeconds;
    family.CurrentRealTime = info->RealTimeSeconds;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        ULocalPlayer* const player = GEngine->GamePlayers(i);
        if (!player->Actor)
            continue;
        FVector location;
        FRotator rotation{0, 0, 0};
        if (const FSceneView* const view = player->CalcSceneView(&family, location, rotation, viewport))
            AddStreamingView(view->ViewOrigin, view->SizeX, view->SizeX * view->ProjectionMatrix.XPlane.X);
    }
    GWorld->UpdateLevelStreaming(&family.Views);
}

// 824a3ef0
void FViewport::Draw()
{
    if (GIsGame && !GAreScreenUpdatesEnabled) {
        UpdateStreamingWithoutDrawing(this);
        return;
    }
    if (GIsTiledScreenshot && ViewportRHI)
        DrawTiledScreenshot(this);
    if (!ViewportRHI)
        return;
    const APlayerController* const player = GEngine->GamePlayers.Num() && GEngine->GamePlayers(0) ? GEngine->GamePlayers(0)->Actor : nullptr;
    RunRenderCommand<FBeginDrawingCommand>(this);
    FCanvas canvas(this);
    ViewportClient->Draw(this, &canvas);
    canvas.Flush();
    RunRenderCommand<FEndDrawingCommand>(player && player->bCinematicMode);
}
