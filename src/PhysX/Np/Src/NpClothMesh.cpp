#include "NpClothMesh.h"

#include "NpAllScenes.h"

#define CLOTH_MESH_FILE NX_SOURCE_FILE("Physics\\src\\cloth\\NpClothMesh.cpp")

// 82955bf0
NpClothMesh::~NpClothMesh() { NpSetObjectName(this, nullptr); }

// 82955cf0
bool NpClothMesh::saveToDesc(NxClothMeshDesc& desc) const
{
    return NpWithAllScenes(CLOTH_MESH_FILE, 0x1d, "NpClothMesh::saveToDesc", false, [&] { return Core->SaveToDesc(desc); });
}

// 82955e70
bool NpClothMesh::load(NxStream& stream)
{
    return NpWithAllScenes(CLOTH_MESH_FILE, 0x25, "NpClothMesh::load", false, [&] { return Core->Load(stream); });
}
