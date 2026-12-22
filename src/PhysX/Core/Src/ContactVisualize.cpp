#include "ContactPair.h"

#include "NxDebugRenderable.h"
#include "PxdConstraint.h"

#include <cmath>
#include <cstring>

namespace
{
constexpr int VISUALIZATION_SCALE = 9;
constexpr int VISUALIZE_CONTACT_POINT = 33;
constexpr int VISUALIZE_CONTACT_NORMAL = 34;
constexpr int VISUALIZE_CONTACT_ERROR = 35;
constexpr int VISUALIZE_CONTACT_FORCE = 36;
constexpr NxU32 COLOR_NORMAL = 0xff;
constexpr NxU32 COLOR_ERROR = 0xffff00;
constexpr NxU32 COLOR_FORCE = 0xff0000;
constexpr u32 SHAPE_WORDS = 2 * sizeof(NxShape*) / sizeof(u32);

NxVec3 ReadVec3(const u32* words)
{
    NxVec3 value;
    memcpy(&value, words, sizeof(value));
    return value;
}

NxReal ReadFloat(u32 word)
{
    NxReal value;
    memcpy(&value, &word, sizeof(value));
    return value;
}
}

// 829bfad8: a cross at each point of the stream, and a line for its force, normal or depth.
void ContactPair::Visualize(NxDebugRenderable& renderable)
{
    const NxReal* parameters = GNxSdkParameters;
    const NxReal cross = parameters[VISUALIZE_CONTACT_POINT] * parameters[VISUALIZATION_SCALE] * 0.1f;
    const u32* words = Stream.Words.begin();
    for (u32 shapes = words ? *words++ : 0; shapes; --shapes)
    {
        words += SHAPE_WORDS;
        const u32 header = *words++;
        for (u32 patches = header & 0xffff; patches; --patches)
        {
            const NxVec3 normal = ReadVec3(words);
            words += 3;
            for (u32 left = *words++; left; --left)
            {
                const NxVec3 point = ReadVec3(words);
                const u32 separation = words[3];
                words += 4;
                // the line is drawn after the force was skipped, its length comes from the separation alone.
                if (header >> 16 & STREAM_HAS_FORCES)
                    ++words;
                if (header >> 16 & STREAM_HAS_FEATURES)
                    words += separation & 0x80000000 ? 2 : 1;

                const NxReal scale = parameters[VISUALIZATION_SCALE];
                NxReal length = 0.0f;
                NxU32 color = COLOR_NORMAL;
                if (parameters[VISUALIZE_CONTACT_FORCE] != 0.0f)
                {
                    length = parameters[VISUALIZE_CONTACT_FORCE] * scale;
                    color = COLOR_FORCE;
                }
                else if (parameters[VISUALIZE_CONTACT_NORMAL] != 0.0f)
                    length = parameters[VISUALIZE_CONTACT_NORMAL] * scale;
                else if (parameters[VISUALIZE_CONTACT_ERROR] != 0.0f)
                {
                    length = std::fabs(ReadFloat(separation | 0x80000000) * parameters[VISUALIZE_CONTACT_ERROR] * scale);
                    color = COLOR_ERROR;
                }
                if (length != 0.0f)
                    renderable.AddLine(point, point + normal * length, color);
                if (parameters[VISUALIZE_CONTACT_POINT] == 0.0f)
                    continue;
                for (const NxVec3& axis : {NxVec3{cross, 0.0f, 0.0f}, NxVec3{0.0f, cross, 0.0f}, NxVec3{0.0f, 0.0f, cross}})
                    renderable.AddLine(point - axis, point + axis, COLOR_NORMAL);
            }
        }
    }
}
