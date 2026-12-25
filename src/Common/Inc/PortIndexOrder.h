// port (vita): triangle lists put in an order that names the same vertices again soon, so the gpu's vertex stage meets each
// vertex fewer times. the triangles stay the same, only their order in the list changes.
#pragma once

#include <cstdint>

namespace port {

// the triangles of a 16 bit list in a new order, in place. indices are counted from firstVertex and lie below
// firstVertex + vertexCount
void OrderForVertexCache(uint16_t* indices, uint32_t indexCount, uint32_t firstVertex, uint32_t vertexCount);
// vertices the list brings in anew when the last `cache` different ones are remembered, first in first out
uint32_t VertexCacheMisses(const uint16_t* indices, uint32_t indexCount, uint32_t cache = 16);

}
