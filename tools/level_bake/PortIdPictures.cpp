// port (vita): id pictures on the cpu (PortIdPictures.h)
#include "PortIdPictures.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace port {

namespace {

// a face's axes: along it, to its right and up, as an axis number and a sign each
struct Face {
    uint8_t Axis[3];
    float Sign[3];
};
constexpr Face Faces[6] = {
    {{0, 1, 2}, {1.f, 1.f, 1.f}},  {{0, 1, 2}, {-1.f, -1.f, 1.f}}, {{1, 0, 2}, {1.f, -1.f, 1.f}},
    {{1, 0, 2}, {-1.f, 1.f, 1.f}}, {{2, 0, 1}, {1.f, 1.f, 1.f}},   {{2, 0, 1}, {-1.f, 1.f, -1.f}},
};
// two depths count as one surface within this share of the depth
constexpr float Tie = 1.f / 4096.f;

// above 0 when a triangle's corners (from the eye point) wind so that the side the game draws by default looks at the eye
float Turned(const float (&from)[3][3])
{
    const float ux = from[1][0] - from[0][0], uy = from[1][1] - from[0][1], uz = from[1][2] - from[0][2];
    const float wx = from[2][0] - from[0][0], wy = from[2][1] - from[0][1], wz = from[2][2] - from[0][2];
    return (uy * wz - uz * wy) * from[0][0] + (uz * wx - ux * wz) * from[0][1] + (ux * wy - uy * wx) * from[0][2];
}

}

// (a side is a whole number of blocks)
IdPictures::IdPictures(uint32_t size) : Side((size + 7) & ~7u), Id(size_t(Side) * Side * 6), Depth(size_t(Side) * Side * 6), Far(size_t(Side / 8) * (Side / 8) * 6, 0.f), Written(size_t(Side / 8) * (Side / 8) * 6, 0) {}

void IdPictures::Begin(const float eye[3], float near)
{
    std::memcpy(Eye, eye, sizeof(Eye));
    Near = near;
    std::fill(Id.begin(), Id.end(), 0u);
    std::fill(Depth.begin(), Depth.end(), 0.f);
    std::fill(Far.begin(), Far.end(), 0.f);
    std::fill(Written.begin(), Written.end(), uint8_t(0));
}

// a texel got a nearer depth: after some of them its block's farthest depth is worked out again
void IdPictures::Wrote(uint32_t face, uint32_t x, uint32_t y)
{
    const uint32_t blocks = Side / 8;
    const size_t block = size_t(face) * blocks * blocks + size_t(y / 8) * blocks + x / 8;
    if (++Written[block] < 24)
        return;
    Written[block] = 0;
    const float* const depths = Depth.data() + size_t(face) * Side * Side + size_t(y & ~7u) * Side + (x & ~7u);
    float least = depths[0];
    for (uint32_t r = 0; r < 8 && least > 0.f; r++)
        for (uint32_t c = 0; c < 8; c++)
            least = std::min(least, depths[size_t(r) * Side + c]);
    Far[block] = least;
}

bool IdPictures::Draw(const float* positions, uint32_t stride, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, int drops, uint32_t firstId, uint8_t* seen, uint32_t count)
{
    bool any = false;
    const auto at = [positions, stride](uint32_t vertex) { return reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(positions) + size_t(vertex) * stride); };
    for (uint32_t i = 0; i + 2 < indexCount; i += 3) {
        if (indices[i] >= vertexCount || indices[i + 1] >= vertexCount || indices[i + 2] >= vertexCount)
            continue;
        float from[3][3];
        for (uint32_t k = 0; k < 3; k++) {
            const float* const p = at(indices[i + k]);
            for (uint32_t a = 0; a < 3; a++)
                from[k][a] = p[a] - Eye[a];
        }
        if (drops && Turned(from) * float(drops) <= 0.f)
            continue;
        Worked.Triangles++;
        for (uint32_t face = 0; face < 6; face++) {
            const Face& f = Faces[face];
            // along, right and up of each corner; outside the face's pyramid on one side with all three: not on it
            float corners[3][3];
            uint32_t behind = 0, left = 0, right = 0, under = 0, over = 0;
            for (uint32_t k = 0; k < 3; k++) {
                const float w = from[k][f.Axis[0]] * f.Sign[0], x = from[k][f.Axis[1]] * f.Sign[1], y = from[k][f.Axis[2]] * f.Sign[2];
                corners[k][0] = x;
                corners[k][1] = y;
                corners[k][2] = w;
                behind += w < Near;
                left += x < -w;
                right += x > w;
                under += y < -w;
                over += y > w;
            }
            if (behind == 3 || left == 3 || right == 3 || under == 3 || over == 3)
                continue;
            if (Triangle(face, corners, firstId + i / 3 + 1) && firstId + i / 3 < count) {
                seen[firstId + i / 3] = 1;
                any = true;
            }
        }
    }
    return any;
}

// the texels of a row whose centres can lie in the triangle: where the row's line crosses its edges. false when it
// crosses none (a triangle far wider than the face has a box of the whole face and covers little of it)
static bool RowSpan(const float (*s)[3], float py, int32_t x0, int32_t x1, int32_t* from, int32_t* to)
{
    float low = 3.0e38f, high = -3.0e38f;
    for (uint32_t k = 0; k < 3; k++) {
        const float* const a = s[k];
        const float* const b = s[(k + 1) % 3];
        if ((a[1] > py) == (b[1] > py))
            continue;
        const float x = a[0] + (py - a[1]) * (b[0] - a[0]) / (b[1] - a[1]);
        low = std::min(low, x);
        high = std::max(high, x);
    }
    if (low > high)
        return false;
    // (a texel to each side: the edges' own test decides)
    low = std::max(low - 1.5f, float(x0));
    high = std::min(high + 0.5f, float(x1));
    if (low > high)
        return false;
    *from = int32_t(low);
    *to = int32_t(high);
    return true;
}

// a triangle on a face (right, up and along of each corner) cut to the face's pyramid and the near distance, as
// texel places and depths: up to eight corners. a triangle that crosses the near distance beside the eye would
// else span the whole face and far beyond
static uint32_t ClipToFace(const float (*corners)[3], float near, float side, float (*screen)[3])
{
    float now[8][3], next[8][3];
    uint32_t count = 3;
    std::memcpy(now, corners, sizeof(float) * 9);
    for (uint32_t plane = 0; plane < 5 && count >= 3; plane++) {
        const auto inside = [plane, near](const float* p) {
            switch (plane) {
            case 0: return p[2] - near;
            case 1: return p[0] + p[2];
            case 2: return p[2] - p[0];
            case 3: return p[1] + p[2];
            default: return p[2] - p[1];
            }
        };
        uint32_t made = 0;
        for (uint32_t k = 0; k < count; k++) {
            const float* const a = now[k];
            const float* const b = now[(k + 1) % count];
            const float da = inside(a), db = inside(b);
            if (da >= 0.f)
                std::memcpy(next[made++], a, sizeof(next[0]));
            if ((da >= 0.f) != (db >= 0.f)) {
                const float t = da / (da - db);
                for (uint32_t i = 0; i < 3; i++)
                    next[made][i] = a[i] + (b[i] - a[i]) * t;
                made++;
            }
        }
        count = made;
        std::memcpy(now, next, sizeof(now));
    }
    if (count < 3)
        return 0;
    const float half = side * 0.5f;
    for (uint32_t k = 0; k < count; k++) {
        const float inverse = 1.f / std::max(now[k][2], near);
        screen[k][0] = (now[k][0] * inverse + 1.f) * half;
        screen[k][1] = (now[k][1] * inverse + 1.f) * half;
        screen[k][2] = inverse;
    }
    return count;
}

bool IdPictures::Triangle(uint32_t face, const float (*corners)[3], uint32_t id)
{
    float screen[8][3];
    const uint32_t count = ClipToFace(corners, Near, float(Side), screen);
    bool taken = false;
    for (uint32_t k = 1; k + 1 < count; k++) {
        const float piece[3][3] = {{screen[0][0], screen[0][1], screen[0][2]}, {screen[k][0], screen[k][1], screen[k][2]}, {screen[k + 1][0], screen[k + 1][1], screen[k + 1][2]}};
        taken |= Fill(face, piece, id);
    }
    return taken;
}

// returns whether the triangle is to be taken as seen without a texel of its own
bool IdPictures::Fill(uint32_t face, const float (*s)[3], uint32_t id)
{
    bool taken = false;
    const float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
    const float side = float(Side);
    const float lowX = std::max(std::min(std::min(s[0][0], s[1][0]), s[2][0]), 0.f), highX = std::min(std::max(std::max(s[0][0], s[1][0]), s[2][0]), side);
    const float lowY = std::max(std::min(std::min(s[0][1], s[1][1]), s[2][1]), 0.f), highY = std::min(std::max(std::max(s[0][1], s[1][1]), s[2][1]), side);
    if (lowX > highX || lowY > highY)
        return false;
    uint32_t* const ids = Id.data() + size_t(face) * Side * Side;
    float* const depths = Depth.data() + size_t(face) * Side * Side;
    // the texels whose centre lies in the box
    const int32_t x0 = int32_t(std::ceil(lowX - 0.5f)), x1 = int32_t(std::floor(highX - 0.5f));
    const int32_t y0 = int32_t(std::ceil(lowY - 0.5f)), y1 = int32_t(std::floor(highY - 0.5f));
    bool covered = false;
    if (area != 0.f && x0 <= x1 && y0 <= y1) {
        // behind what every block of its box holds already: nothing of it can show (a mesh the eye stands in or by
        // covers the faces thousands of times over)
        {
            const float nearest = std::max(std::max(s[0][2], s[1][2]), s[2][2]);
            const uint32_t blocks = Side / 8;
            const float* const far = Far.data() + size_t(face) * blocks * blocks;
            bool open = false;
            for (uint32_t by = uint32_t(y0) / 8; by <= uint32_t(y1) / 8 && !open; by++)
                for (uint32_t bx = uint32_t(x0) / 8; bx <= uint32_t(x1) / 8; bx++)
                    if (nearest >= far[size_t(by) * blocks + bx] * (1.f - Tie)) {
                        open = true;
                        break;
                    }
            if (!open) {
                Worked.Behind++;
                return false;
            }
        }
        Worked.Pieces++;
        const float inverseArea = 1.f / area;
        for (int32_t y = y0; y <= y1; y++) {
            const float py = float(y) + 0.5f;
            int32_t from, to;
            if (!RowSpan(s, py, x0, x1, &from, &to))
                continue;
            Worked.Rows++;
            Worked.Texels += uint64_t(to - from + 1);
            for (int32_t x = from; x <= to; x++) {
                const float px = float(x) + 0.5f;
                // the three shares of the point (both windings are filled: a wall seen from its back hides too)
                const float e0 = ((s[1][0] - px) * (s[2][1] - py) - (s[2][0] - px) * (s[1][1] - py)) * inverseArea;
                const float e1 = ((s[2][0] - px) * (s[0][1] - py) - (s[0][0] - px) * (s[2][1] - py)) * inverseArea;
                const float e2 = 1.f - e0 - e1;
                if (e0 < 0.f || e1 < 0.f || e2 < 0.f)
                    continue;
                covered = true;
                const float depth = e0 * s[0][2] + e1 * s[1][2] + e2 * s[2][2];
                const size_t texel = size_t(y) * Side + size_t(x);
                const float there = depths[texel];
                if (depth > there * (1.f + Tie)) {
                    depths[texel] = depth;
                    ids[texel] = id;
                    Wrote(face, uint32_t(x), uint32_t(y));
                } else if (depth >= there * (1.f - Tie)) {
                    // (the same surface twice: both count as seen)
                    if (ids[texel] != id)
                        taken = true;
                    if (depth > there)
                        depths[texel] = depth;
                }
            }
        }
    }
    if (!covered) {
        // no texel's centre is in it: judged at the end against what its middle's texel shows
        const float mx = (s[0][0] + s[1][0] + s[2][0]) * (1.f / 3.f), my = (s[0][1] + s[1][1] + s[2][1]) * (1.f / 3.f);
        if (mx < 0.f || my < 0.f || mx >= side || my >= side)
            return false;
        const float nearest = std::max(std::max(s[0][2], s[1][2]), s[2][2]);
        taken = nearest >= depths[size_t(my) * Side + size_t(mx)] * (1.f - Tie);
    }
    return taken;
}

uint32_t IdPictures::Mark(uint8_t* seen, uint32_t count) const
{
    uint32_t drawn = 0;
    for (const uint32_t id : Id)
        if (id) {
            drawn++;
            if (id - 1 < count)
                seen[id - 1] = 1;
        }
    return drawn;
}

bool IdPictures::ShownPiece(uint32_t face, const float (*s)[3]) const
{
    const float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
    const float side = float(Side);
    const float lowX = std::max(std::min(std::min(s[0][0], s[1][0]), s[2][0]), 0.f), highX = std::min(std::max(std::max(s[0][0], s[1][0]), s[2][0]), side);
    const float lowY = std::max(std::min(std::min(s[0][1], s[1][1]), s[2][1]), 0.f), highY = std::min(std::max(std::max(s[0][1], s[1][1]), s[2][1]), side);
    if (lowX > highX || lowY > highY)
        return false;
    const float* const depths = Depth.data() + size_t(face) * Side * Side;
    const int32_t x0 = int32_t(std::ceil(lowX - 0.5f)), x1 = int32_t(std::floor(highX - 0.5f));
    const int32_t y0 = int32_t(std::ceil(lowY - 0.5f)), y1 = int32_t(std::floor(highY - 0.5f));
    bool covered = false;
    if (area != 0.f && x0 <= x1 && y0 <= y1) {
        const float inverseArea = 1.f / area;
        for (int32_t y = y0; y <= y1; y++) {
            const float py = float(y) + 0.5f;
            int32_t from, to;
            if (!RowSpan(s, py, x0, x1, &from, &to))
                continue;
            for (int32_t x = from; x <= to; x++) {
                const float px = float(x) + 0.5f;
                const float e0 = ((s[1][0] - px) * (s[2][1] - py) - (s[2][0] - px) * (s[1][1] - py)) * inverseArea;
                const float e1 = ((s[2][0] - px) * (s[0][1] - py) - (s[0][0] - px) * (s[2][1] - py)) * inverseArea;
                const float e2 = 1.f - e0 - e1;
                if (e0 < 0.f || e1 < 0.f || e2 < 0.f)
                    continue;
                covered = true;
                if (e0 * s[0][2] + e1 * s[1][2] + e2 * s[2][2] >= depths[size_t(y) * Side + size_t(x)] * (1.f - Tie))
                    return true;
            }
        }
    }
    if (covered)
        return false;
    const float mx = (s[0][0] + s[1][0] + s[2][0]) * (1.f / 3.f), my = (s[0][1] + s[1][1] + s[2][1]) * (1.f / 3.f);
    if (mx < 0.f || my < 0.f || mx >= side || my >= side)
        return false;
    return std::max(std::max(s[0][2], s[1][2]), s[2][2]) >= depths[size_t(my) * Side + size_t(mx)] * (1.f - Tie);
}

bool IdPictures::Shown(uint32_t face, const float (*corners)[3]) const
{
    float screen[8][3];
    const uint32_t count = ClipToFace(corners, Near, float(Side), screen);
    for (uint32_t k = 1; k + 1 < count; k++) {
        const float piece[3][3] = {{screen[0][0], screen[0][1], screen[0][2]}, {screen[k][0], screen[k][1], screen[k][2]}, {screen[k + 1][0], screen[k + 1][1], screen[k + 1][2]}};
        if (ShownPiece(face, piece))
            return true;
    }
    return false;
}

bool IdPictures::Test(const float* positions, uint32_t stride, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, int drops, uint32_t firstId, uint8_t* seen, uint32_t count) const
{
    bool any = false;
    const auto at = [positions, stride](uint32_t vertex) { return reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(positions) + size_t(vertex) * stride); };
    for (uint32_t i = 0; i + 2 < indexCount; i += 3) {
        const uint32_t id = firstId + i / 3;
        if (id >= count || (seen[id] && any))
            continue;
        if (indices[i] >= vertexCount || indices[i + 1] >= vertexCount || indices[i + 2] >= vertexCount)
            continue;
        float from[3][3];
        for (uint32_t k = 0; k < 3; k++) {
            const float* const p = at(indices[i + k]);
            for (uint32_t a = 0; a < 3; a++)
                from[k][a] = p[a] - Eye[a];
        }
        if (drops && Turned(from) * float(drops) <= 0.f)
            continue;
        bool shown = false;
        for (uint32_t face = 0; face < 6 && !shown; face++) {
            const Face& f = Faces[face];
            float corners[3][3];
            uint32_t behind = 0, left = 0, right = 0, under = 0, over = 0;
            for (uint32_t k = 0; k < 3; k++) {
                const float w = from[k][f.Axis[0]] * f.Sign[0], x = from[k][f.Axis[1]] * f.Sign[1], y = from[k][f.Axis[2]] * f.Sign[2];
                corners[k][0] = x;
                corners[k][1] = y;
                corners[k][2] = w;
                behind += w < Near;
                left += x < -w;
                right += x > w;
                under += y < -w;
                over += y > w;
            }
            if (behind == 3 || left == 3 || right == 3 || under == 3 || over == 3)
                continue;
            shown = Shown(face, corners);
        }
        if (shown) {
            seen[id] = 1;
            any = true;
        }
    }
    return any;
}

// whether a point (from the eye) lies before the farthest thing on the texel it falls on and the eight around it
bool IdPictures::ShownAround(const float from[3]) const
{
    uint32_t axis = 0;
    for (uint32_t a = 1; a < 3; a++)
        if (std::fabs(from[a]) > std::fabs(from[axis]))
            axis = a;
    const uint32_t face = axis * 2 + (from[axis] < 0.f);
    const Face& f = Faces[face];
    const float w = from[axis] * f.Sign[0];
    if (w < Near)
        return false;
    const float inverse = 1.f / w, half = float(Side) * 0.5f;
    const int32_t last = int32_t(Side) - 1;
    const int32_t x = std::clamp(int32_t((from[f.Axis[1]] * f.Sign[1] * inverse + 1.f) * half), 0, last);
    const int32_t y = std::clamp(int32_t((from[f.Axis[2]] * f.Sign[2] * inverse + 1.f) * half), 0, last);
    const float* const depths = Depth.data() + size_t(face) * Side * Side;
    float farthest = 3.0e38f;
    for (int32_t r = std::max(y - 1, 0); r <= std::min(y + 1, last); r++)
        for (int32_t c = std::max(x - 1, 0); c <= std::min(x + 1, last); c++)
            farthest = std::min(farthest, depths[size_t(r) * Side + size_t(c)]);
    return inverse >= farthest * (1.f - Tie);
}

uint32_t IdPictures::TestSmall(const float* positions, const uint32_t* indices, uint32_t indexCount, int drops, uint32_t firstId, uint8_t* seen, uint32_t count) const
{
    const float texel = 1.5707964f / float(Side), least = 4.f * texel * texel;
    uint32_t set = 0;
    for (uint32_t i = 0; i + 2 < indexCount; i += 3) {
        const uint32_t id = firstId + i / 3;
        if (id >= count || seen[id])
            continue;
        float from[3][3];
        for (uint32_t k = 0; k < 3; k++)
            for (uint32_t a = 0; a < 3; a++)
                from[k][a] = positions[size_t(indices[i + k]) * 3 + a] - Eye[a];
        float longest = 0.f;
        uint32_t edge = 0;
        for (uint32_t k = 0; k < 3; k++) {
            const float *const a = from[k], *const b = from[(k + 1) % 3];
            const float length = (b[0] - a[0]) * (b[0] - a[0]) + (b[1] - a[1]) * (b[1] - a[1]) + (b[2] - a[2]) * (b[2] - a[2]);
            if (length > longest) {
                longest = length;
                edge = k;
            }
        }
        const float far = from[0][0] * from[0][0] + from[0][1] * from[0][1] + from[0][2] * from[0][2], turned = Turned(from);
        // (a sliver, or one seen nearly from its edge, is long and still under a texel across: its height as the eye sees it)
        const bool sliver = turned * turned < texel * texel * far * far * longest;
        if (longest >= least * far && !sliver)
            continue;
        // turned away by more than a step to the side can turn it back (another eye point sees it then)
        if (drops && turned * float(drops) < 0.f) {
            const float ux = from[1][0] - from[0][0], uy = from[1][1] - from[0][1], uz = from[1][2] - from[0][2];
            const float wx = from[2][0] - from[0][0], wy = from[2][1] - from[0][1], wz = from[2][2] - from[0][2];
            const float nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx;
            if (turned * turned > 0.05f * 0.05f * far * (nx * nx + ny * ny + nz * nz))
                continue;
        }
        const float middle[3] = {(from[0][0] + from[1][0] + from[2][0]) * (1.f / 3.f), (from[0][1] + from[1][1] + from[2][1]) * (1.f / 3.f),
                                 (from[0][2] + from[1][2] + from[2][2]) * (1.f / 3.f)};
        bool shown = ShownAround(middle) || ShownAround(from[0]) || ShownAround(from[1]) || ShownAround(from[2]);
        // (a long one is looked at all along)
        const uint32_t steps = uint32_t(std::min(std::sqrt(longest / std::max(far, 1.f)) / texel, 24.f));
        const float *const a = from[edge], *const b = from[(edge + 1) % 3];
        for (uint32_t s = 1; s < steps && !shown; s++) {
            const float t = float(s) / float(steps);
            const float point[3] = {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
            shown = ShownAround(point);
        }
        if (shown) {
            seen[id] = 1;
            set++;
        }
    }
    return set;
}

float IdPictures::Distance(const float direction[3]) const
{
    uint32_t axis = 0;
    for (uint32_t a = 1; a < 3; a++)
        if (std::fabs(direction[a]) > std::fabs(direction[axis]))
            axis = a;
    const uint32_t face = axis * 2 + (direction[axis] < 0.f);
    const Face& f = Faces[face];
    const float w = direction[axis] * f.Sign[0], half = float(Side) * 0.5f;
    if (w <= 0.f)
        return 1.0e30f;
    const uint32_t x = std::min(uint32_t(std::max((direction[f.Axis[1]] * f.Sign[1] / w + 1.f) * half, 0.f)), Side - 1);
    const uint32_t y = std::min(uint32_t(std::max((direction[f.Axis[2]] * f.Sign[2] / w + 1.f) * half, 0.f)), Side - 1);
    const float inverse = Depth[size_t(face) * Side * Side + size_t(y) * Side + x];
    if (inverse <= 0.f)
        return 1.0e30f;
    return std::sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]) / (w * inverse);
}

void IdPictures::Coarsen()
{
    const uint32_t blocks = Side / 8;
    for (uint32_t face = 0; face < 6; face++) {
        const float* const depths = Depth.data() + size_t(face) * Side * Side;
        float* const far = Far.data() + size_t(face) * blocks * blocks;
        for (uint32_t by = 0; by < blocks; by++)
            for (uint32_t bx = 0; bx < blocks; bx++) {
                // (nothing written since its farthest depth was worked out)
                uint8_t& written = Written[size_t(face) * blocks * blocks + size_t(by) * blocks + bx];
                if (!written)
                    continue;
                written = 0;
                float least = depths[size_t(by) * 8 * Side + size_t(bx) * 8];
                for (uint32_t y = 0; y < 8 && least > 0.f; y++) {
                    const float* const row = depths + (size_t(by) * 8 + y) * Side + size_t(bx) * 8;
                    for (uint32_t x = 0; x < 8; x++)
                        least = std::min(least, row[x]);
                }
                far[size_t(by) * blocks + bx] = least;
            }
    }
}

bool IdPictures::Hidden(const float low[3], const float high[3], float around) const
{
    if (Eye[0] >= low[0] && Eye[0] <= high[0] && Eye[1] >= low[1] && Eye[1] <= high[1] && Eye[2] >= low[2] && Eye[2] <= high[2])
        return false;
    const uint32_t blocks = Side / 8;
    const float half = float(Side) * 0.5f, side = float(Side);
    for (uint32_t face = 0; face < 6; face++) {
        const Face& f = Faces[face];
        uint32_t ahead = 0, left = 0, right = 0, under = 0, over = 0;
        float lowX = side, highX = 0.f, lowY = side, highY = 0.f, nearest = 0.f;
        for (uint32_t c = 0; c < 8; c++) {
            const float from[3] = {((c & 1) ? high[0] : low[0]) - Eye[0], ((c & 2) ? high[1] : low[1]) - Eye[1], ((c & 4) ? high[2] : low[2]) - Eye[2]};
            const float w = from[f.Axis[0]] * f.Sign[0], x = from[f.Axis[1]] * f.Sign[1], y = from[f.Axis[2]] * f.Sign[2];
            left += x < -w;
            right += x > w;
            under += y < -w;
            over += y > w;
            if (w < Near)
                continue;
            ahead++;
            const float inverse = 1.f / w;
            const float sx = (x * inverse + 1.f) * half, sy = (y * inverse + 1.f) * half;
            lowX = std::min(lowX, sx);
            highX = std::max(highX, sx);
            lowY = std::min(lowY, sy);
            highY = std::max(highY, sy);
            nearest = std::max(nearest, inverse);
        }
        // wholly behind the face, or wholly outside one side of its pyramid: not on it
        if (!ahead || left == 8 || right == 8 || under == 8 || over == 8)
            continue;
        // a corner behind the near distance while another is ahead: the box may cover anything of the face
        if (ahead != 8)
            return false;
        lowX = std::max(lowX - around, 0.f);
        lowY = std::max(lowY - around, 0.f);
        highX = std::min(highX + around, side);
        highY = std::min(highY + around, side);
        if (lowX > highX || lowY > highY)
            continue;
        const uint32_t x0 = std::min(uint32_t(lowX) / 8, blocks - 1), x1 = std::min(uint32_t(highX) / 8, blocks - 1);
        const uint32_t y0 = std::min(uint32_t(lowY) / 8, blocks - 1), y1 = std::min(uint32_t(highY) / 8, blocks - 1);
        const float* const far = Far.data() + size_t(face) * blocks * blocks;
        for (uint32_t y = y0; y <= y1; y++)
            for (uint32_t x = x0; x <= x1; x++)
                if (nearest >= far[size_t(y) * blocks + x] * (1.f - Tie))
                    return false;
    }
    return true;
}

}
