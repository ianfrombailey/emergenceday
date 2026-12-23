// lines, points and triangles that are collected and drawn together.
#pragma once

#include "EngineClasses.h"
#include "UnMatrix.h"
#include "UnMath.h"

struct FCommandContextRHI;
class FTexture;

struct FBatchedVertex {
    FLOAT Position[4]; // 0x00
    FVector2D TextureCoordinate; // 0x10
    FLinearColor Color;          // 0x18
    FColor HitProxyColor;        // 0x28, the number of what was hit
};

struct FRHIVertexDeclaration* GetSimpleElementVertexDeclaration(); // of FBatchedVertex

class FBatchedElements {
public:
    void AddLine(const FVector& start, const FVector& end, const FLinearColor& color, INT hitProxyId); // 8254c4e8
    void AddPoint(const FVector& position, FLOAT size, const FLinearColor& color, INT hitProxyId); // 8254c6e0
    void AddSprite(const FVector& position, FLOAT sizeX, FLOAT sizeY, FTexture* texture, const FLinearColor& color, INT hitProxyId); // 8254cb88
    // gives the index of the vertex
    INT AddVertex(const FLOAT (&position)[4], const FVector2D& textureCoordinate, const FLinearColor& color, INT hitProxyId); // 8254c7b8
    void AddTriangle(INT a, INT b, INT c, FTexture* texture, EBlendMode blendMode); // 8254c890
    // 0 when there is nothing. hit testing writes the number of what is drawn in place of its colour
    UBOOL Draw(FCommandContextRHI* context, const FMatrix& transform, DWORD viewSizeX, DWORD viewSizeY, UBOOL hitTesting, FLOAT gamma) const; // 8254cfa0

    // a square of this many pixels
    struct FPoint {
        FVector Position; // 0x00
        FLOAT Size;       // 0x0c
        FColor Color;     // 0x10
        INT HitProxyId;   // 0x14
    };
    // a picture that faces the view, its size is in units of the world
    struct FSprite {
        FVector Position; // 0x00
        FLOAT SizeX;      // 0x0c
        FLOAT SizeY;      // 0x10
        FTexture* Texture; // 0x14
        FColor Color;     // 0x18
        INT HitProxyId;   // 0x1c
    };
    // triangles with the same texture and blend mode, the indices count from MinVertex
    struct FMeshElement {
        INT MinVertex;        // 0x00
        INT MaxVertex;        // 0x04
        TArray<INT> Indices;  // 0x08
        FTexture* Texture;    // 0x14
        EBlendMode BlendMode; // 0x18
    };
    struct FQuadElement {
        TArray<FBatchedVertex> Vertices; // 0x00
        FTexture* Texture;               // 0x0c
        EBlendMode BlendMode;            // 0x10
    };
    TArray<FBatchedVertex> LineVertices; // 0x00
    TArray<FPoint> Points;               // 0x0c
    TArray<FSprite> Sprites;             // 0x18
    TArray<FMeshElement> MeshElements;   // 0x24
    TArray<FBatchedVertex> MeshVertices; // 0x30
    TArray<FQuadElement> QuadElements;   // 0x3c
};
