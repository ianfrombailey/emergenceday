// makes a triangle mesh from the user's triangles and writes it in the format the sdk loads.
#pragma once

#include "TriangleMesh.h"

bool IsValid(const NxTriangleMeshDesc& desc);

class TriangleMeshBuilder final : public TriangleMesh
{
public:
    bool LoadFromDesc(const NxTriangleMeshDesc& desc);                  // 828ffed8
    bool Save(NxStream& stream);                                        // 82900518

private:
    bool LoadTriangles(const NxTriangleMeshDesc& desc);                 // 828ffaf8
    void ComputeBounds();                                               // 828ffd68
    bool CleanTriangles();                                              // 829169f8
    void SplitSharedEdges();
    bool ComputeParts();                                                // 82917248
    bool BuildModel();                                                  // 829165b8
    void SortTriangles(const u32* order);                               // 82916148
    void ComputeEdgeFlags();                                            // 82917798
};
