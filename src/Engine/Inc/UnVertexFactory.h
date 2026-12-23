// says where the parts of a vertex lie in the vertex buffers, for the shaders of one kind of mesh.
#pragma once

#include "UnClass.h"
#include "UnRenderResource.h"

extern UBOOL GAllowShadowVolumes; // 82bb90c4
inline UBOOL NeedsShadowVolumes() { return GAllowShadowVolumes && (GIsGame || GIsCooking); }

enum EVertexElementType { VET_None, VET_Float1, VET_Float2, VET_Float3, VET_Float4, VET_PackedNormal };

struct FVertexStreamComponent {
    const FVertexBuffer* VertexBuffer = nullptr; // 0x00
    BYTE Offset = 0;                             // 0x04
    BYTE Stride = 0;                             // 0x05
    BYTE Type = VET_None;                        // 0x06
};

// 8212f668
class FVertexFactory : public FRenderResource {
public:
    void InitRHI() override { NOT_DECOMPILED(0x82591328); }
    void ReleaseRHI() override { NOT_DECOMPILED(0x82591cd0); }
};

// a mesh without bones. the data is at 0xa4.
class FLocalVertexFactory : public FVertexFactory {
public:
    struct FDataType {
        FVertexStreamComponent Position;              // 0x00
        FVertexStreamComponent TangentBasis[3];       // 0x08
        INT NumTextureCoordinates = 0;                // 0x20
        FVertexStreamComponent TextureCoordinates[4]; // 0x24
        FVertexStreamComponent LightMapCoordinate;    // 0x44
    } Data;
};

// the same mesh for shadow volumes
class FLocalShadowVertexFactory : public FVertexFactory {
public:
    struct FDataType {
        FVertexStreamComponent Position;
        FVertexStreamComponent ShadowExtrusion; // 1 for vertices that are pushed away from the light
    } Data;
};

// the render thread takes the data over and makes the device's object again
void SetVertexFactoryData(FLocalVertexFactory* factory, const FLocalVertexFactory::FDataType& data);             // 82453f98, 82455848, 82456580
void SetVertexFactoryData(FLocalShadowVertexFactory* factory, const FLocalShadowVertexFactory::FDataType& data); // 824540a8, 825b0620
