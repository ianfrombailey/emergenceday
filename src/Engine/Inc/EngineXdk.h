// what the engine asks of the device beyond the functions of the renderer, and the movie decoder of the console.
#pragma once

#include "CoreClasses.h"
#include "UnRHI.h"

struct FCommandContextRHI;
struct FRHIBuffer;
struct FRHIShader;

namespace Xdk {

FCommandContextRHI* CreateDevice(); // 8223a840
FRHITexture2D* CreatePicture(const void* file, DWORD size); // 827abee0, null when it is no picture
// a small shader made from its text, 82618278
void CompileShader(const char* source, const char* profile, TArray<BYTE>& code);

// the type is that of the console: 4 a list of triangles, 5 a fan, 6 a strip, 2 lines, 8 rectangles and 13 quads
void DrawVertices(FCommandContextRHI* context, DWORD type, INT firstVertex, INT count); // 8222da48
void DrawIndexedVertices(FCommandContextRHI* context, const FRHIBuffer* indices, DWORD type, INT firstIndex, INT count); // 8222de50
// from memory that is only valid during the call, 8222cff8
void DrawImmediateVertices(FCommandContextRHI* context, DWORD type, INT count, const void* vertices, INT stride);
// the vertices begin at minVertex, 8222d4f8
void DrawImmediateIndexedVertices(FCommandContextRHI* context, DWORD type, INT minVertex, INT numVertices, INT count, const void* indices,
                                  INT indexStride, const void* vertices, INT vertexStride);

// the device's part of a resource that is gone
void ReleaseTexture(FRHITexture& texture);
void ReleaseSurface(FRHISurface& surface);
void ReleaseShader(FRHIShader& shader);
// the code of a shader that was just read from a package, a port can make it before the first draw needs it
void PrepareShader(const TArray<BYTE>& code, UBOOL isPixel);
void ReleaseBuffer(FRHIBuffer& buffer);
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
