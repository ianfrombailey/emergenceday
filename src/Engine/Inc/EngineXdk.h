// what the engine asks of the device beyond the functions of the renderer, and the movie decoder of the console.
#pragma once

#include "CoreClasses.h"
#include "UnRHI.h"

struct FCommandContextRHI;

namespace Xdk {

struct FPresentParameters {
    DWORD BackBufferWidth;
    DWORD BackBufferHeight;
    DWORD BackBufferCount;
    UBOOL EnableAutoDepthStencil;
    // the buffer of the commands for the graphics chip
    DWORD RingBufferPrimarySize;
    DWORD RingBufferSecondarySize;
    DWORD RingBufferSegmentCount;
};
FCommandContextRHI* CreateDevice(const FPresentParameters& parameters); // 8223a840, null when it did not work
void SetRingBufferParameters(DWORD primarySize, DWORD secondarySize, DWORD segmentCount); // 82221ec0
FRHITexture2D* CreatePicture(const void* file, DWORD size);             // 827abee0, null when it is no picture
// a small shader made from its text, 82618278
void CompileShader(const char* source, const char* profile, TArray<BYTE>& code);

struct FTileRect {
    INT X1, Y1, X2, Y2;
};
constexpr DWORD TilingOnePassDepth = 2; // the first pass finds the depth of all tiles
void BeginTiling(DWORD flags, INT count, const FTileRect* rects, const FLinearColor* clearColor, FLOAT clearZ, DWORD clearStencil); // 822364f8
void BeginTilingDepthPass();         // sets the mark that the first of the two passes runs
void SetPredication(DWORD tileMask); // 82236370, 0 for all tiles
void EndTiling();                    // 822369f0, draws what was recorded once for each tile

// decodes a movie in the format of windows media, 827d9ef0
struct FMovieInfo {
    DWORD SizeX;           // 0x00
    DWORD SizeY;           // 0x04
    FLOAT FramesPerSecond; // 0x08
    DWORD Milliseconds;    // 0x0c
};
struct FMovieStatus {
    enum : DWORD { Busy = 2 };
    DWORD State;
    INT Milliseconds;
};
void* CreateMovieFromFile(void* file, DWORD offset, DWORD size); // 827d9ef0, null when it is no movie
void* CreateMovieFromMemory(const void* data, DWORD size);       // 827d9f58
void GetMovieInfo(void* movie, FMovieInfo& info);                // 827d91a8
void GetMovieStatus(void* movie, FMovieStatus& status);          // 827d92f0
void ReleaseMovie(void* movie);                                  // 826ba750

}
