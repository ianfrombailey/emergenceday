#include "EngineXdk.h"

#include "Decomp.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"

namespace Xdk {

FCommandContextRHI* CreateDevice() { NOT_PORTED(0x8223a840); }
FRHITexture2D* CreatePicture(const void*, DWORD) { NOT_PORTED(0x827abee0); }
void CompileShader(const char*, const char*, TArray<BYTE>&) { NOT_PORTED(0x82618278); }

void DrawVertices(FCommandContextRHI*, DWORD, INT, INT) { NOT_PORTED(0x8222da48); }
void DrawIndexedVertices(FCommandContextRHI*, const FRHIBuffer*, DWORD, INT, INT) { NOT_PORTED(0x8222de50); }
void DrawImmediateVertices(FCommandContextRHI*, DWORD, INT, const void*, INT) { NOT_PORTED(0x8222cff8); }
void DrawImmediateIndexedVertices(FCommandContextRHI*, DWORD, INT, INT, INT, const void*, INT, const void*, INT) { NOT_PORTED(0x8222d4f8); }

// nothing was made for them yet
void ReleaseTexture(FRHITexture&) {}
void ReleaseSurface(FRHISurface&) {}
void ReleaseShader(FRHIShader&) {}
void ReleaseBuffer(FRHIBuffer&) {}
void ReadTexture(FRHITexture&) { NOT_PORTED(0x82220028); }

void* CreateMovieFromFile(void*, DWORD, DWORD) { NOT_PORTED(0x827d9ef0); }
void* CreateMovieFromMemory(const void*, DWORD) { NOT_PORTED(0x827d9f58); }
void GetMovieInfo(void*, FMovieInfo&) { NOT_PORTED(0x827d91a8); }
void GetMovieStatus(void*, FMovieStatus&) { NOT_PORTED(0x827d92f0); }
void ReleaseMovie(void*) { NOT_PORTED(0x826ba750); }

}

void RHIClear(FCommandContextRHI*, DWORD, DWORD, FLOAT, const FLinearColor&) { NOT_PORTED(0x8222cc48); }
void DeviceResolve(DWORD, const FDeviceRect*, FRHITexture*, const FDeviceRect*, DWORD) { NOT_PORTED(0x82235528); }
void RHIPresent(UBOOL) { NOT_PORTED(0x824a5170); }

DWORD RHIGetOcclusionQueryResult(FRHIResource*) { NOT_PORTED(0x825a4300); }
FOcclusionQueryRHIRef RHICreateOcclusionQuery() { NOT_PORTED(0x822301f8); }
void RHIBeginOcclusionQuery(FCommandContextRHI*, FRHIResource*) { NOT_PORTED(0x822304a0); }
void RHIEndOcclusionQuery(FCommandContextRHI*, FRHIResource*) { NOT_PORTED(0x822304a0); }
