// textures.
#include "EngineClasses.h"

// 82542118
static void InitializeTextureValues(UTexture* texture)
{
    texture->SRGB = 1;
    for (FLOAT& value : texture->UnpackMin)
        value = 0.f;
    for (FLOAT& value : texture->UnpackMax)
        value = 1.f;
}

void UTextureMovie::InitializeIntrinsicPropertyValues() { InitializeTextureValues(this); }
void UTextureCube::InitializeIntrinsicPropertyValues() { InitializeTextureValues(this); }
// 824c8478: goes through slot 0xe4 of the vtable, which is not read yet
void UTexture2D::InitializeIntrinsicPropertyValues() { NOT_DECOMPILED(0x824c8478); }
