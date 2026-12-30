// port: what the rendering thread draws at this moment, by name, for the log line of a draw that was lost (VitaLeftOut.cpp)
#include "UnScenePrivate.h"

#if defined(__vita__)
#include <algorithm>
#include <cstdio>

extern const char* (*GDescribeDrawn)(); // GfxDraw.cpp

namespace {

const FStaticMesh* DrawnMesh;
const FPrimitiveSceneInfo* DrawnPrimitive;

int Put(char* to, int size, const FString& text)
{
    int at = 0;
    for (const TCHAR* from = *text; *from && at < size - 1; from++)
        to[at++] = static_cast<char>(*from);
    to[at] = 0;
    return at;
}
const char* Describe()
{
    static char line[300];
    const FPrimitiveSceneInfo* const primitive = DrawnMesh ? DrawnMesh->PrimitiveSceneInfo : DrawnPrimitive;
    if (!primitive)
        return "nothing of the scene (post process, interface, shadow or movie)";
    int at = 0;
    if (primitive->Component) {
        at += Put(line + at, 100, primitive->Component->Class->GetName());
        line[at++] = ' ';
        at += Put(line + at, 80, primitive->Component->GetName());
    }
    const FVector &origin = primitive->Bounds.Origin, &extent = primitive->Bounds.BoxExtent;
    at += std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), " at %.0f %.0f %.0f, half %.0f %.0f %.0f, ", static_cast<double>(origin.X), static_cast<double>(origin.Y),
                        static_cast<double>(origin.Z), static_cast<double>(extent.X), static_cast<double>(extent.Y), static_cast<double>(extent.Z));
    // the length that was wanted can be longer than the line
    at = std::min(at, static_cast<int>(sizeof(line)) - 1);
    if (DrawnMesh)
        std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), "placed mesh, indices from %u, %u triangles, baked list %s", static_cast<unsigned>(DrawnMesh->FirstIndex),
                      static_cast<unsigned>(DrawnMesh->NumPrimitives), DrawnMesh->SeenCopy >= 0 ? "known" : "none");
    else
        std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), "a moving thing");
    return line;
}

}

void NoteDrawnMesh(const FStaticMesh* mesh)
{
    DrawnMesh = mesh;
    GDescribeDrawn = Describe;
}
void NoteDrawnPrimitive(const FPrimitiveSceneInfo* primitive)
{
    DrawnPrimitive = primitive;
    DrawnMesh = nullptr;
    GDescribeDrawn = Describe;
}
void ForgetDrawnPrimitive(const FPrimitiveSceneInfo* primitive)
{
    if (DrawnMesh && DrawnMesh->PrimitiveSceneInfo == primitive)
        DrawnMesh = nullptr;
    if (DrawnPrimitive == primitive)
        DrawnPrimitive = nullptr;
}
#endif
