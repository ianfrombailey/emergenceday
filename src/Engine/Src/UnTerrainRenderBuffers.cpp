// the vertices and triangles of a piece of terrain.
#include "UnTerrainRender.h"
#include <cstring>
#include <algorithm>

static INT Clamped(INT value, INT maximum) { return value < 0 ? 0 : value < maximum ? value : maximum; }

UBOOL IsTerrainPatchVisible(const UTerrainComponent* component, INT patchX, INT patchY)
{
    const ATerrain* terrain = GetTerrain(component);
    const INT x = Clamped(component->SectionBaseX + patchX, terrain->NumVerticesX - 1);
    const INT y = Clamped(component->SectionBaseY + patchY, terrain->NumVerticesY - 1);
    return !(terrain->InfoData(y * terrain->NumVerticesX + x) & 1);
}
INT GetTerrainPatchBatch(const UTerrainComponent* component, INT patchX, INT patchY)
{
    return component->PatchBatches(patchY * component->SectionSizeX + patchX);
}

INT FTerrainVertexBuffer::CountVertices(INT tessellation) const
{
    return (Component->SectionSizeX * tessellation + 1) * (Component->SectionSizeY * tessellation + 1);
}
// 825abde8, 825aa188
void FTerrainVertexBuffer::InitRHI()
{
    if (bDynamic == 1)
        return;
    MaxVertexCount = CountVertices(MaxTessellation);
    const FBufferRHIRef buffer = RHICreateVertexBuffer(MaxVertexCount * sizeof(FTerrainVertex));
    SetBufferRHI(VertexBufferRHI, buffer);
    FillData(MaxTessellation);
}
// 825abec8
void FTerrainVertexBuffer::InitDynamicRHI()
{
    if (!bDynamic)
        return;
    MaxVertexCount = CountVertices(MaxTessellation);
    const FBufferRHIRef buffer = RHICreateVertexBuffer(MaxVertexCount * sizeof(FTerrainVertex));
    SetBufferRHI(VertexBufferRHI, buffer);
    bRepackRequired = 1;
}
// 825abf98
void FTerrainVertexBuffer::ReleaseDynamicRHI()
{
    if (!bDynamic || !VertexBufferRHI)
        return;
    SetBufferRHI(VertexBufferRHI, nullptr);
    bRepackRequired = 1;
}
// 825aa160
void FTerrainVertexBuffer::SetCurrentTessellation(INT tessellation) { CurrentTessellation = Clamped(tessellation, MaxTessellation); }

// the four points around a place between two others share in its height
static void GetPatchWeights(FLOAT t, FLOAT (&weights)[4])
{
    const FLOAT t2 = t * t, t3 = t2 * t;
    const FLOAT leave = t3 - t2 * 2.f + t, arrive = t3 - t2;
    weights[0] = leave * -0.5f;
    weights[1] = t3 * 2.f - t2 * 3.f + 1.f - arrive * 0.5f;
    weights[2] = (3.f - t * 2.f) * t * t + leave * 0.5f;
    weights[3] = arrive * 0.5f;
}
// 825ac028, 825aa1c8
void FTerrainVertexBuffer::FillData(INT tessellation)
{
    constexpr INT mostTessellation = 16;
    const ATerrain* terrain = GetTerrain(Component);
    FLOAT weights[mostTessellation + 1][4];
    for (INT i = 0; i <= tessellation; i++)
        GetPatchWeights(static_cast<FLOAT>(i) / tessellation, weights[i]);

    VertexCount = CountVertices(tessellation);
    auto* vertex = static_cast<FTerrainVertex*>(
        RHILockVertexBuffer(static_cast<FRHIBuffer*>(VertexBufferRHI), 0, VertexCount * sizeof(FTerrainVertex)));
    const INT maxLevel = terrain->MaxTesselationLevel;

    for (INT y = 0; y <= Component->SectionSizeY; y++) {
        // the last row and column have only their first vertex
        const INT rows = y < Component->SectionSizeY ? tessellation : 1;
        for (INT x = 0; x <= Component->SectionSizeX; x++) {
            const INT columns = x < Component->SectionSizeX ? tessellation : 1;
            const INT patchX = Component->SectionBaseX + x, patchY = Component->SectionBaseY + y;
            FLOAT h[4][4]; // first by x
            for (INT i = 0; i < 4; i++)
                for (INT k = 0; k < 4; k++)
                    h[i][k] = terrain->Heights(Clamped(patchY - 1 + k, terrain->NumVerticesY - 1) * terrain->NumVerticesX
                                               + Clamped(patchX - 1 + i, terrain->NumVerticesX - 1));

            for (INT subY = 0; subY < rows; subY++) {
                for (INT subX = 0; subX < columns; subX++, vertex++) {
                    vertex->X = static_cast<BYTE>(x * tessellation + subX);
                    vertex->Y = static_cast<BYTE>(y * tessellation + subY);
                    const FLOAT(&wx)[4] = weights[subX];
                    const FLOAT(&wy)[4] = weights[subY];
                    const auto row = [&](INT k) { return wx[0] * h[0][k] + wx[3] * h[3][k] + wx[1] * h[1][k] + wx[2] * h[2][k]; };
                    const INT height = static_cast<INT>(row(0) * wy[0] + row(1) * wy[1] + row(3) * wy[3] + row(2) * wy[2]);
                    vertex->ZLow = static_cast<BYTE>(height);
                    vertex->ZHigh = static_cast<BYTE>(height >> 8);

                    const INT cached = (patchY * maxLevel + subY * maxLevel / tessellation) * (terrain->NumPatchesX * maxLevel + 1)
                                     + patchX * maxLevel + subX * maxLevel / tessellation;
                    vertex->Displacement = 0.f;
                    if (cached < terrain->CachedDisplacements.Num())
                        vertex->Displacement = (terrain->CachedDisplacements(cached) - 127) * terrain->MaxCollisionDisplacement * 0.007874016f;

                    const FLOAT fx = static_cast<FLOAT>(subX) / tessellation, fy = static_cast<FLOAT>(subY) / tessellation;
                    const auto blend = [&](FLOAT a, FLOAT b, FLOAT c, FLOAT d) {
                        const FLOAT low = (b - a) * fx + a;
                        return (((d - c) * fx + c) - low) * fy + low;
                    };
                    vertex->GradientX = static_cast<short>(static_cast<INT>(
                        blend(h[2][1] - h[0][1], h[3][1] - h[1][1], h[2][2] - h[0][2], h[3][2] - h[1][2])));
                    vertex->GradientY = static_cast<short>(static_cast<INT>(
                        blend(h[1][2] - h[1][0], h[2][2] - h[2][0], h[1][3] - h[1][1], h[2][3] - h[2][1])));
                }
            }
        }
    }
    RHIUnlockBuffer(static_cast<FRHIBuffer*>(VertexBufferRHI));
    CurrentTessellation = tessellation;
    bRepackRequired = 0;
}

FTerrainTessellationIndexBuffer::FTerrainTessellationIndexBuffer(FTerrainObject* object, INT maxTessellation, INT batchIndex,
                                                                 UBOOL deferredFill)
    : TerrainObject(object), MaxTessellation(maxTessellation), BatchIndex(batchIndex), bDeferredFill(deferredFill)
{
    SetCurrentTessellation(maxTessellation);
}
void FTerrainTessellationIndexBuffer::SetCurrentTessellation(INT tessellation)
{
    CurrentTessellation = tessellation;
    PatchStride = tessellation * tessellation;
    RowStride = TerrainObject->Component->SectionSizeX * tessellation * tessellation + tessellation;
}
void FTerrainTessellationIndexBuffer::CreateAndFill()
{
    const FBufferRHIRef buffer = RHICreateIndexBuffer(sizeof(WORD), MaxSize);
    SetBufferRHI(IndexBufferRHI, buffer);
    if (!bDeferredFill) {
        NumTriangles = DetermineTriangleCount(BatchIndex);
        FillData();
    }
}
// 825ac410
void FTerrainTessellationIndexBuffer::InitRHI()
{
    if (bDynamic == 1)
        return;
    DetermineMaxSize();
    if (MaxSize < 1)
        NumTriangles = 0;
    else
        CreateAndFill();
}
// 825ac508
void FTerrainTessellationIndexBuffer::InitDynamicRHI()
{
    if (!bDynamic)
        return;
    DetermineMaxSize();
    if (MaxSize > 0)
        CreateAndFill();
}
// 825ac5e8
void FTerrainTessellationIndexBuffer::ReleaseDynamicRHI()
{
    if (!bDynamic || !IndexBufferRHI)
        return;
    SetBufferRHI(IndexBufferRHI, nullptr);
    bRepackRequired = 1;
}
// 825ac678
DWORD FTerrainTessellationIndexBuffer::GetVertexIndex(INT patchX, INT patchY, INT x, INT y) const
{
    for (; x >= CurrentTessellation; x -= CurrentTessellation)
        patchX++;
    for (; y >= CurrentTessellation; y -= CurrentTessellation)
        patchY++;
    const UTerrainComponent* component = TerrainObject->Component;
    const INT patchStride = patchY < component->SectionSizeY ? PatchStride : CurrentTessellation;
    const INT lineStride = patchX < component->SectionSizeX ? CurrentTessellation : 1;
    return (RowStride * patchY + lineStride * y + patchStride * patchX + x) & 0xffff;
}
// 825ac6f8: room for the largest tessellation. the editor counts holes too, they can be filled there.
void FTerrainTessellationIndexBuffer::DetermineMaxSize()
{
    const UTerrainComponent* component = TerrainObject->Component;
    INT triangles = 0;
    for (INT y = 0; y < component->SectionSizeY; y++) {
        for (INT x = 0; x < component->SectionSizeX; x++) {
            if (GIsGame == 1 && !IsTerrainPatchVisible(component, x, y))
                continue;
            if (GetTerrainPatchBatch(component, x, y) != BatchIndex)
                continue;
            const INT inner = MaxTessellation - 2;
            triangles += 2 * inner * inner + 8 * MaxTessellation - 8;
        }
    }
    MaxSize = triangles * 3 * static_cast<INT>(sizeof(WORD));
}
// 825ac840
INT FTerrainTessellationIndexBuffer::DetermineTriangleCount(INT batchIndex)
{
    static constexpr INT edges[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    NumTriangles = 0;
    if (!TerrainObject)
        return 0;
    const UTerrainComponent* component = TerrainObject->Component;
    for (INT y = 0; y < component->SectionSizeY; y++) {
        for (INT x = 0; x < component->SectionSizeX; x++) {
            if (!IsTerrainPatchVisible(component, x, y) || GetTerrainPatchBatch(component, x, y) != batchIndex)
                continue;
            const INT level = TerrainObject->GetTessellationLevel(x, y);
            NumTriangles += 2 * (level - 2) * (level - 2);
            for (const auto& edge : edges)
                NumTriangles += level + std::min<INT>(level, TerrainObject->GetTessellationLevel(x + edge[0], y + edge[1])) - 2;
        }
    }
    return NumTriangles;
}
// 825aca88: a strip between the edge of the patch and the first line inside it, which may have more points
void FTerrainTessellationIndexBuffer::StitchEdge(WORD*& destination, DWORD edgeTessellation, DWORD tessellation, INT patchX, INT patchY,
                                                 INT neighborX, INT neighborY, DWORD innerX, DWORD innerY, DWORD deltaX, DWORD deltaY,
                                                 DWORD order) const
{
    WORD edge[17], inner[17];
    for (DWORD i = 0; i <= edgeTessellation; i++)
        edge[i] = static_cast<WORD>(GetVertexIndex(neighborX, neighborY, i * CurrentTessellation * deltaX / edgeTessellation,
                                                   i * CurrentTessellation * deltaY / edgeTessellation));
    for (DWORD i = 0; i < tessellation - 1; i++)
        inner[i] = static_cast<WORD>(GetVertexIndex(patchX, patchY, i * CurrentTessellation * deltaX / tessellation + innerX,
                                                    i * CurrentTessellation * deltaY / tessellation + innerY));

    DWORD edgeAt = 0, innerAt = 0, edgeWeight = 0, innerWeight = edgeTessellation;
    while (edgeAt < edgeTessellation || innerAt < tessellation - 2) {
        if (edgeWeight < innerWeight) {
            *destination++ = edge[edgeAt + order];
            *destination++ = edge[edgeAt + 1 - order];
            *destination++ = inner[innerAt];
            edgeAt++;
            edgeWeight += tessellation - 1;
        } else {
            *destination++ = inner[innerAt + 1 - order];
            *destination++ = inner[innerAt + order];
            *destination++ = edge[edgeAt];
            innerAt++;
            innerWeight += edgeTessellation;
        }
    }
}
// 825acca8
void FTerrainTessellationIndexBuffer::FillData()
{
    if (NumTriangles <= 0)
        return;
    auto* index = static_cast<WORD*>(RHILockIndexBuffer(static_cast<FRHIBuffer*>(IndexBufferRHI), 0, NumTriangles * 3 * sizeof(WORD)));
    const UTerrainComponent* component = TerrainObject->Component;
    const ATerrain* terrain = GetTerrain(component);
    const INT least = terrain->MinTessellationLevel;

    for (INT y = 0; y < component->SectionSizeY; y++) {
        for (INT x = 0; x < component->SectionSizeX; x++) {
            if (!IsTerrainPatchVisible(component, x, y) || GetTerrainPatchBatch(component, x, y) != BatchIndex)
                continue;

            INT level = terrain->MaxTesselationLevel;
            if (least != level) {
                level = std::max<INT>(TerrainObject->GetTessellationLevel(x, y), least);
                const auto edgeLevel = [&](INT otherX, INT otherY) {
                    return std::max<INT>(std::min<INT>(TerrainObject->GetTessellationLevel(otherX, otherY), level), least);
                };
                const INT left = edgeLevel(x - 1, y), right = edgeLevel(x + 1, y), top = edgeLevel(x, y - 1), bottom = edgeLevel(x, y + 1);
                if (level != left || level != right || level != top || level != bottom) {
                    const INT step = CurrentTessellation / level;
                    for (INT subY = 1; subY < level - 1; subY++) {
                        for (INT subX = 1; subX < level - 1; subX++) {
                            const DWORD i00 = GetVertexIndex(x, y, subX * step, subY * step);
                            const DWORD i10 = GetVertexIndex(x, y, (subX + 1) * step, subY * step);
                            const DWORD i01 = GetVertexIndex(x, y, subX * step, (subY + 1) * step);
                            const DWORD i11 = GetVertexIndex(x, y, (subX + 1) * step, (subY + 1) * step);
                            for (const DWORD i : {i00, i01, i11, i00, i11, i10})
                                *index++ = static_cast<WORD>(i);
                        }
                    }
                    const INT last = CurrentTessellation - step;
                    StitchEdge(index, left, level, x, y, x, y, step, step, 0, 1, 0);
                    StitchEdge(index, right, level, x, y, x + 1, y, last, step, 0, 1, 1);
                    StitchEdge(index, top, level, x, y, x, y, step, step, 1, 0, 1);
                    StitchEdge(index, bottom, level, x, y, x, y + 1, step, last, 1, 0, 0);
                    continue;
                }
            }

            const INT step = CurrentTessellation / level;
            for (INT subY = 0; subY < level; subY++) {
                for (INT subX = 0; subX < level; subX++) {
                    const DWORD i00 = GetVertexIndex(x, y, subX * step, subY * step);
                    const DWORD i10 = GetVertexIndex(x, y, (subX + 1) * step, subY * step);
                    const DWORD i01 = GetVertexIndex(x, y, subX * step, (subY + 1) * step);
                    const DWORD i11 = GetVertexIndex(x, y, (subX + 1) * step, (subY + 1) * step);
                    for (const DWORD i : {i00, i01, i11, i00, i11, i10})
                        *index++ = static_cast<WORD>(i);
                }
            }
        }
    }
    RHIUnlockBuffer(static_cast<FRHIBuffer*>(IndexBufferRHI));
    bRepackRequired = 0;
}

FTerrainFullIndexBuffer::FTerrainFullIndexBuffer(FTerrainObject* object)
    : TerrainObject(object), SectionSizeX(object->SectionSizeX), SectionSizeY(object->SectionSizeY)
{
}
// 825ae830
void FTerrainFullIndexBuffer::InitRHI()
{
    const INT sizeX = TerrainObject->SectionSizeX, sizeY = TerrainObject->SectionSizeY;
    const INT size = sizeX * sizeY * 6 * static_cast<INT>(sizeof(WORD));
    const FBufferRHIRef buffer = RHICreateIndexBuffer(sizeof(WORD), size);
    SetBufferRHI(IndexBufferRHI, buffer);
    auto* index = static_cast<WORD*>(RHILockIndexBuffer(buffer, 0, size));
    if (NumTriangles == -1)
        memset(index, 0, size);

    NumTriangles = 0;
    for (INT y = 0; y < sizeY; y++) {
        for (INT x = 0; x < sizeX; x++) {
            if (!IsTerrainPatchVisible(TerrainObject->Component, x, y))
                continue;
            const INT first = y * (sizeX + 1) + x, below = first + sizeX + 1;
            for (const INT i : {first, below, below + 1, below + 1, first + 1, first})
                *index++ = static_cast<WORD>(i);
            NumTriangles += 2;
        }
    }
    RHIUnlockBuffer(buffer);
}
