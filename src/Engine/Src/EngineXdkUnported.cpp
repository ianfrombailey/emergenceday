#include "EngineXdk.h"

#include "Decomp.h"

namespace Xdk {

FCommandContextRHI* CreateDevice(const FPresentParameters&) { NOT_PORTED(0x8223a840); }
void SetRingBufferParameters(DWORD, DWORD, DWORD) { NOT_PORTED(0x82221ec0); }
FRHITexture2D* CreatePicture(const void*, DWORD) { NOT_PORTED(0x827abee0); }
void CompileShader(const char*, const char*, TArray<BYTE>&) { NOT_PORTED(0x82618278); }

void BeginTiling(DWORD, INT, const FTileRect*, const FLinearColor*, FLOAT, DWORD) { NOT_PORTED(0x822364f8); }
void BeginTilingDepthPass() { NOT_PORTED(0x82221980); }
void SetPredication(DWORD) { NOT_PORTED(0x82236370); }
void EndTiling() { NOT_PORTED(0x822369f0); }

void* CreateMovieFromFile(void*, DWORD, DWORD) { NOT_PORTED(0x827d9ef0); }
void* CreateMovieFromMemory(const void*, DWORD) { NOT_PORTED(0x827d9f58); }
void GetMovieInfo(void*, FMovieInfo&) { NOT_PORTED(0x827d91a8); }
void GetMovieStatus(void*, FMovieStatus&) { NOT_PORTED(0x827d92f0); }
void ReleaseMovie(void*) { NOT_PORTED(0x826ba750); }

}
