// what the engine asks of the device beyond the functions of the renderer, and the movie decoder of the console.
#pragma once

#include "CoreClasses.h"
#include "UnRHI.h"

struct FCommandContextRHI;
struct FRHIBuffer;
struct FRHIShader;
struct FRHIPixelShader;

namespace Xdk {

FCommandContextRHI* CreateDevice(); // 8223a840
FRHITexture2D* CreatePicture(const void* file, DWORD size); // 827abee0, null when it is no picture
// a small shader made from its text, 82618278
void CompileShader(const char* source, const char* profile, TArray<BYTE>& code);
// port (vita): a pixel shader of the port's own, from cg text that stays; null where it cannot be had (PortGfx.h OwnPixelShader)
::FRHIPixelShader* GetOwnPixelShader(const char* cgText, DWORD constants, DWORD textures, DWORD interpolators);
// port (vita): why that text has no shader now, null when it has; and the draws with it the gpu left out so far (PortGfx.h OwnPixelShaderFault)
const char* GetOwnPixelShaderFault(const char* cgText, DWORD* leftOut);
// port (vita): a distortion pixel shader's form that reads the picture it bends from the sampler it names (PortGfx.h BentPixelShader)
::FRHIPixelShader* GetBentPixelShader(const ::FRHIPixelShader* original, DWORD pixelRegister, DWORD* sampler);
// port (vita): a translucent pixel shader's form that leaves the scene behind it to the blend (PortGfx.h SceneFreePixelShader)
::FRHIPixelShader* GetSceneFreePixelShader(const ::FRHIPixelShader* original, DWORD scene, DWORD depth);
// port: whether the shader's code reads the sampler (its parameters may name one that it does not)
bool ReadsTexture(const ::FRHIPixelShader* shader, DWORD sampler);

// the type is that of the console: 4 a list of triangles, 5 a fan, 6 a strip, 2 lines, 8 rectangles and 13 quads
void DrawVertices(FCommandContextRHI* context, DWORD type, INT firstVertex, INT count); // 8222da48
void DrawIndexedVertices(FCommandContextRHI* context, const FRHIBuffer* indices, DWORD type, INT firstIndex, INT count, INT baseVertex = 0); // 8222de50
// from memory that is only valid during the call, 8222cff8
void DrawImmediateVertices(FCommandContextRHI* context, DWORD type, INT count, const void* vertices, INT stride);
// the vertices begin at minVertex, 8222d4f8
void DrawImmediateIndexedVertices(FCommandContextRHI* context, DWORD type, INT minVertex, INT numVertices, INT count, const void* indices,
                                  INT indexStride, const void* vertices, INT vertexStride);

// the device's part of a resource that is gone
void ReleaseTexture(FRHITexture& texture);
// a device can keep textures in a layout of its own: the bytes one takes there, 0 when it stays as the console has it
DWORD GetDeviceTextureSize(const FRHITexture& texture, DWORD numFaces);
// a mip from the console's tiles into that layout, with all smaller ones when the tiles hold the whole tail
void WriteDeviceMip(FRHITexture& texture, DWORD mip, const BYTE* tiles, bool bWholeTail);
// the same mip, or the whole tail, read back from the device's layout into the console's tiles
void ReadDeviceMip(const FRHITexture& texture, DWORD mip, BYTE* tiles, bool bWholeTail);
// mips of the same size from one texture in that layout to another. false when they are not in it.
bool CopyDeviceMips(const FRHITexture& from, FRHITexture& to, DWORD fromMip, DWORD toMip, DWORD count);
// memory of the device for the pool of textures, and its size. null when it has none and the size asked for stays.
BYTE* GetTexturePool(INT& size);
// memory of the device behind the pool for the sounds that stay, null when it keeps none
BYTE* GetSoundMemory(INT& size);
// bytes of the pool's memory the device keeps for its render targets
INT GetTargetShare();
// how far the commands for the device go, and whether it is done with those before a place
QWORD GetDevicePlace();
bool IsDevicePast(QWORD place);
// the frame being drawn, and whether the device is done with one. unlike GetDevicePlace it does not end a pass that two threads record
DWORD GetDeviceFrame();
bool IsDeviceFrameDone(DWORD frame);
void FinishDevice();
// a plane of a movie, written each frame into the texture's memory. show gives the device what is there now, and the result
// names that use; its memory may change again once the wait for it is over.
QWORD ShowMoviePlane(FRHITexture& plane);
void WaitForMoviePlane(QWORD use);
void ReleaseSurface(FRHISurface& surface);
void ReleaseShader(FRHIShader& shader);
// the code of a shader that was just read from a package, a port can make it before the first draw needs it
void PrepareShader(const TArray<BYTE>& code, UBOOL isPixel);
void ReleaseBuffer(FRHIBuffer& buffer);
// the buffer goes, its memory when the device is past its draws; false when both can go now
bool FreeBufferLater(FRHIBuffer& buffer, void (*release)(void*));
// comes before the memory of a buffer is written
void PrepareBufferWrite(FRHIBuffer& buffer);
// around the load of a map, for what a port makes ready ahead
void BeginLevelLoad(const TCHAR* map);
void EndLevelLoad();
void BeginPackageLoad(const TCHAR* package);
// the picture that was resolved to a texture, into its memory
void ReadTexture(FRHITexture& texture);
// all of a depth surface from the depth in a texture with the offset added, and the stencil to 0
void WriteDepth(FRHISurface* surface, const FRHITexture* depth, FLOAT offset);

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
