#include "UnModel.h"
#include "UnLinker.h"
#include "UnStaticMeshRender.h"

#include <cstring>

IMPLEMENT_CLASS(UPolys)
IMPLEMENT_CLASS(UModel)

static FArchive& operator<<(FArchive& ar, FMeshEdge& e) { return ar << e.Vertices[0] << e.Vertices[1] << e.Faces[0] << e.Faces[1]; }

static FArchive& operator<<(FArchive& ar, FPoly& p) // 8252c528
{
    INT numVertices = p.Vertices.Num();
    if (ar.ArVer < 0xe3)
        ar << numVertices;
    ar << p.Base << p.Normal << p.TextureU << p.TextureV;
    if (ar.ArVer < 0xe3) {
        if (ar.ArIsLoading) {
            p.Vertices.Empty(numVertices);
            p.Vertices.AddZeroed(numVertices);
        }
        for (INT i = 0; i < numVertices; i++)
            ar << p.Vertices(i);
    } else {
        ar << p.Vertices;
    }
    ar << p.PolyFlags;
    if (ar.ArVer < 0xfa)
        p.PolyFlags |= 0xe00;
    SerializeObject(ar, p.Actor) << p.ItemName;
    SerializeObject(ar, p.Material);
    return ar << p.iLink << p.iBrushPoly << p.ShadowMapScale;
}

static FArchive& operator<<(FArchive& ar, FBspNode& n) // 8252c710
{
    ar << n.Plane << n.ZoneMask << n.iVertPool << n.iSurf << n.iVertexIndex << n.ComponentIndex << n.ComponentNodeIndex
       << n.iBack << n.iFront << n.iPlane << n.iCollisionBound << n.iZone[0] << n.iZone[1] << n.NumVertices << n.NodeFlags
       << n.iLeaf[0] << n.iLeaf[1];
    if (ar.ArIsLoading)
        n.NodeFlags &= 0x1f; // the rest belongs to the editor
    return ar;
}

static FArchive& operator<<(FArchive& ar, FBspSurf& s) // 8252c3d8
{
    SerializeObject(ar, s.Material) << s.PolyFlags;
    if (ar.ArVer < 0xfa)
        s.PolyFlags |= 0xe00;
    ar << s.pBase << s.vNormal << s.vTextureU << s.vTextureV << s.iBrushPoly;
    return SerializeObject(ar, s.Actor) << s.Plane << s.ShadowMapScale;
}

static FArchive& operator<<(FArchive& ar, FVert& v) // 8252e940
{
    ar << v.pVertex << v.iSide << v.ShadowTexCoord;
    if (ar.ArVer > 0xe0)
        ar << v.BackfaceShadowTexCoord;
    return ar;
}

static FArchive& operator<<(FArchive& ar, FModelVertex& v) // 825c8fb0
{
    return ar << v.Position << v.Tangents[0] << v.Tangents[1] << v.Tangents[2] << v.TexCoord << v.ShadowTexCoord;
}

void UPolys::StaticConstructor()
{
    const INT element = Class->EmitStructArrayBegin(OffsetIn(this, &Element), sizeof(FPoly));
    Class->EmitObjectReference(offsetof(FPoly, Actor));
    Class->EmitObjectReference(offsetof(FPoly, Material));
    Class->EmitStructArrayEnd(element);
}

// the count is in the file twice
void UPolys::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar.CountBytes(Element.ArrayNum * sizeof(FPoly), Element.ArrayMax * sizeof(FPoly));
    INT count = Element.Num();
    INT max = count;
    ar << count << max;
    if (ar.ArVer > 0x140)
        SerializeObject(ar, Element.Owner);
    if (ar.ArIsLoading) {
        Element.Empty(count);
        Element.AddZeroed(count);
    }
    for (INT i = 0; i < Element.Num(); i++)
        ar << Element(i);
}

UModel::UModel() : Nodes(this), Verts(this), Vectors(this), Points(this), Surfs(this)
{
    if (!(ObjectFlags & RF_ClassDefaultObject))
        EmptyModel(1, 0);
}

void UModel::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &Polys));
    const INT surfs = Class->EmitStructArrayBegin(OffsetIn(this, &Surfs), sizeof(FBspSurf));
    Class->EmitObjectReference(offsetof(FBspSurf, Material));
    Class->EmitObjectReference(offsetof(FBspSurf, Actor));
    Class->EmitStructArrayEnd(surfs);
}

// the calls that tell the editor's undo are left out
void UModel::EmptyModel(INT emptySurfInfo, INT emptyPolys)
{
    Nodes.Empty();
    LeafHulls.Empty();
    Leaves.Empty();
    Verts.Empty();
    PortalNodes.Empty();
    if (emptySurfInfo) {
        Vectors.Empty();
        Points.Empty();
        Surfs.Empty();
    }
    if (emptyPolys)
        Polys = static_cast<UPolys*>(StaticConstructObject(UPolys::StaticClass(), Outer, NAME_None, RF_Transactional));
    NumSharedSides = 4;
    NumZones = 0;
    for (INT i = 0; i < MaxZones; i++) {
        Zones[i].ZoneActor = nullptr;
        Zones[i].LastRenderTime = 0.f;
        Zones[i].Connectivity = 1ull << i;
        Zones[i].Visibility = ~0ull;
    }
}

// 8252d6c0: every node gets its own vertices, those of a surface with two sides a second time the other way around
void UModel::UpdateVertices()
{
    constexpr FLOAT TexelScale = 1.f / 128.f;
    NumVertices = 0;
    for (INT i = 0; i < Nodes.Num(); i++) {
        FBspNode& node = Nodes(i);
        node.iVertexIndex = NumVertices;
        NumVertices += (Surfs(node.iSurf).PolyFlags & PF_TwoSided) ? node.NumVertices * 2 : node.NumVertices;
    }
    // the console expects the room to be there
    VertexBuffer.Vertices.Empty(NumVertices);
    VertexBuffer.Vertices.AddZeroed(NumVertices);

    const auto pack = [](DWORD& tangent, const FVector& v) {
        const FPackedNormal packed(v);
        std::memcpy(&tangent, &packed, sizeof(tangent));
    };
    INT index = 0;
    for (INT i = 0; i < Nodes.Num(); i++) {
        const FBspNode& node = Nodes(i);
        const FBspSurf& surf = Surfs(node.iSurf);
        const FVector& base = Points(surf.pBase);
        const FVector& textureU = Vectors(surf.vTextureU);
        const FVector& textureV = Vectors(surf.vTextureV);
        const FVector normal = SafeNormal(Vectors(surf.vNormal));
        const auto addVertex = [&](const FVert& vert, const FVector2D& shadowTexCoord, const FVector& tangentX, const FVector& tangentY,
                                   const FVector& tangentZ) {
            FModelVertex& vertex = VertexBuffer.Vertices(index++);
            vertex.Position = Points(vert.pVertex);
            const FVector offset = vertex.Position - base;
            vertex.TexCoord.X = Dot(offset, textureU) * TexelScale;
            vertex.TexCoord.Y = Dot(offset, textureV) * TexelScale;
            vertex.ShadowTexCoord = shadowTexCoord;
            pack(vertex.Tangents[0], tangentX);
            pack(vertex.Tangents[1], tangentY);
            pack(vertex.Tangents[2], tangentZ);
        };
        for (INT j = 0; j < node.NumVertices; j++) {
            const FVert& vert = Verts(node.iVertPool + j);
            addVertex(vert, vert.ShadowTexCoord, SafeNormal(textureU), SafeNormal(textureV), normal);
        }
        // the texture directions of the other side are not made one long
        if (surf.PolyFlags & PF_TwoSided)
            for (INT j = node.NumVertices - 1; j >= 0; j--) {
                const FVert& vert = Verts(node.iVertPool + j);
                addVertex(vert, vert.BackfaceShadowTexCoord, textureU, textureV, MakeVector(-normal.X, -normal.Y, -normal.Z));
            }
    }
}

void UModel::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Bounds << Vectors << Points << Nodes;
    if (ar.ArVer > 0x140)
        SerializeObject(ar, Surfs.Owner);
    ar << Surfs << Verts << NumSharedSides << NumZones;
    for (INT i = 0; i < NumZones; i++)
        SerializeObject(ar, Zones[i].ZoneActor) << Zones[i].Connectivity << Zones[i].Visibility << Zones[i].LastRenderTime;
    SerializeObject(ar, Polys);
    ar << LeafHulls << Leaves << RootOutside << Linked << PortalNodes << Edges;
    if (ar.ArVer < 0x14d && ar.ArIsLoading)
        UpdateVertices();
    else
        ar << NumVertices << VertexBuffer.Vertices;
}
