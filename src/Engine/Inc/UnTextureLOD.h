// how many mips the textures of a group may have.
#pragma once

#include "EngineClasses.h"

constexpr INT NumTextureGroups = 13;

struct FTextureLODSettings {
    struct FGroup {
        INT MinLODMipCount;
        INT MaxLODMipCount;
        INT LODBias;
    } Groups[NumTextureGroups];

    void Initialize(const TCHAR* file, const TCHAR* section);                             // 8249e480
    void ReadEntry(INT group, const TCHAR* name, const TCHAR* file, const TCHAR* section); // 8249e628
    INT CalculateLODBias(const UTexture* texture) const;                                   // 8249ea10
};
extern FTextureLODSettings GTextureLODSettings; // 82becaf8
