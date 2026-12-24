// the shape types of the low level, for both halves of the library.
#pragma once

enum PxdShapeType : int
{
    PXD_SHAPE_SPHERE = 1,
    PXD_SHAPE_PLANE = 2,
    PXD_SHAPE_CAPSULE = 3,
    PXD_SHAPE_BOX = 5,
    PXD_SHAPE_CONVEX = 6,
    PXD_SHAPE_MESH = 7,
    PXD_SHAPE_HEIGHT_FIELD = 8,
    PXD_SHAPE_HEIGHTFIELD = PXD_SHAPE_HEIGHT_FIELD,
    PXD_SHAPE_INSTANCE = 10,
};
