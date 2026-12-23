// decals on the bsp of a level and on terrain.
#include "UnDecalRender.h"
#include "UnModel.h"
#include "UnSkeletalMesh.h"

namespace {

constexpr DWORD PF_Invisible = 0x1;
constexpr DWORD PF_NoDecals = 0x4000000;

} // namespace

// 825c7948
FDecalRenderData* UModelComponent::GenerateDecalRenderData(FDecalState* decal) const
{
    if (!(decal->Flags & DECAL_ProjectOnBSP))
        return nullptr;
    const FDecalLocalSpace local(*decal, WorldToLocal);
    const UModel& model = *static_cast<const UModel*>(Model);
    FDecalRenderData* data = nullptr;
    FDecalPoly poly;
    const TIndirectArray<FModelElement>& elements = ModelElements(const_cast<UModelComponent*>(this));
    for (INT e = 0; e < elements.Num(); e++) {
        const TArray<WORD>& nodes = elements(e).Nodes;
        for (INT n = 0; n < nodes.Num(); n++) {
            const FBspNode& node = model.Nodes(nodes(n));
            const FBspSurf& surf = model.Surfs(node.iSurf);
            if ((surf.PolyFlags & (PF_NoDecals | PF_Invisible)) || !FacesDecal(*decal, -Dot(node.Plane, local.LookVector)))
                continue;
            poly.Reset();
            for (INT i = 0; i < node.NumVertices; i++) {
                poly.Vertices.AddItem(model.Points(model.Verts(node.iVertPool + i).pVertex));
                poly.Indices.AddItem(node.iVertPool + i);
            }
            if (!poly.Cut(*decal, local.Planes))
                continue;

            if (!data)
                data = new FDecalRenderData;
            const FPackedNormal tangentX(SafeNormal(model.Vectors(surf.vTextureU)));
            const FPackedNormal tangentY(SafeNormal(model.Vectors(surf.vTextureV)));
            const FPackedNormal tangentZ(node.Plane);
            const INT first = data->Vertices.Num();
            for (INT i = 0; i < poly.Vertices.Num(); i++) {
                const FVector world = TransformPoint(LocalToWorld, poly.Vertices(i));
                FDecalVertex vertex;
                vertex.Position = TransformPoint(decal->Matrices[2], world);
                vertex.TangentX = tangentX;
                vertex.TangentY = tangentY;
                vertex.TangentZ = tangentZ;
                vertex.UV = DecalUV(*decal, world);
                vertex.NormalTransform[0] = FVector2D{ 1.f, 0.f };
                vertex.NormalTransform[1] = FVector2D{ 0.f, 1.f };
                data->Vertices.AddItem(vertex);
            }
            // a node has the other winding than a triangle of a mesh
            for (INT i = 2; i < poly.Vertices.Num(); i++) {
                data->IndexBuffer.Indices.AddItem(WORD(first));
                data->IndexBuffer.Indices.AddItem(WORD(first + i));
                data->IndexBuffer.Indices.AddItem(WORD(first + i - 1));
            }
        }
    }
    if (data)
        data->NumTriangles = data->IndexBuffer.Indices.Num() / 3;
    return data;
}

// 824c2c48: terrain makes its triangles when it draws, the data only says that the decal is on it
FDecalRenderData* UTerrainComponent::GenerateDecalRenderData(FDecalState* decal) const
{
    return decal->Flags & DECAL_ProjectOnTerrain ? new FDecalRenderData : nullptr;
}
