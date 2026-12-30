// the occluders' depth picture and the test against it. every rounding errs towards showing.
#include "PortOcclusion.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <arm_neon.h>

#include "PortStages.h"
#include "PortCensus.h"
#include "PortNeon.h"
#if defined(__vita__)
#include <psp2/kernel/threadmgr.h>

#include "PortThread.h"
#endif

namespace port::occlusion {
namespace {

constexpr int Width = 256, Height = 128, Tile = 8, Rows = Height / Tile, Columns = Width / Tile;
constexpr int Bands = 4, BandRows = Height / Bands; // two threads share the picture by bands
constexpr uint32_t MostOccluders = 256, MostVertices = 24 * 1024, MostTriangles = 16 * 1024;

struct Point {
    float X, Y, Z;  // pixels, and the depth of the device
    uint32_t Front; // all bits when it is beyond the near plane
};
struct Kept {
    Occluder From;
    float Rows[4][4]; // from the mesh to the device, a row for each of x, y, z and w
    uint32_t FirstPoint;
    uint32_t FirstSeen, Seen; // its triangles that may reach a pixel
};
// a triangle by its corners among the mesh's points, and what it is drawn in
struct SeenTriangle {
    uint16_t Corners[3];
    uint8_t Bands; // a bit for each
    bool Cut;      // by the near plane
};

alignas(16) float GDepth[Height][Width]; // the nearest at each pixel
float GTiles[Rows][Columns];             // the farthest in each tile
float GView[4][4];
Kept GKept[MostOccluders];
uint32_t GCount, GPoints, GTriangles;
alignas(16) Point GPlaces[MostVertices];
SeenTriangle GSeen[MostTriangles];

float32x4_t Reciprocal(float32x4_t w)
{
    float32x4_t over = vrecpeq_f32(w);
    over = vmulq_f32(over, vrecpsq_f32(w, over));
    return vmulq_f32(over, vrecpsq_f32(w, over));
}
bool AnyOf(uint32x4_t mask)
{
    return vget_lane_u64(vreinterpret_u64_u32(vorr_u32(vget_low_u32(mask), vget_high_u32(mask))), 0) != 0;
}
float Least(float32x4_t v)
{
    const float32x2_t half = vpmin_f32(vget_low_f32(v), vget_high_f32(v));
    return vget_lane_f32(vpmin_f32(half, half), 0);
}
float Most(float32x4_t v)
{
    const float32x2_t half = vpmax_f32(vget_low_f32(v), vget_high_f32(v));
    return vget_lane_f32(vpmax_f32(half, half), 0);
}

void DrawTriangle(const float (&x)[3], const float (&y)[3], const float (&z)[3], int drops, int from, int end)
{
    const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    if (area == 0.f || (drops > 0 && area > 0.f) || (drops < 0 && area < 0.f))
        return;
    const float lowX = std::min(std::min(x[0], x[1]), x[2]), highX = std::max(std::max(x[0], x[1]), x[2]);
    const float lowY = std::min(std::min(y[0], y[1]), y[2]), highY = std::max(std::max(y[0], y[1]), y[2]);
    if (!(highX > 0.f && highY > from && lowX < Width && lowY < end))
        return;
    // the pixels whose centres are in its box, and only this band's rows
    int left = int(std::max(lowX, 0.f) + 0.5f), top = int(std::max(lowY, float(from)) + 0.5f);
    left -= left > 0 && left - 0.5f >= lowX;
    top -= top > from && top - 0.5f >= lowY;
    const int right = int(std::min(highX, float(Width)) + 0.5f) - 1, bottom = int(std::min(highY, float(end)) + 0.5f) - 1;
    if (left > right || top > bottom)
        return;
    const float over = 1.f / area;
    const float acrossZ = ((z[1] - z[0]) * (y[2] - y[0]) - (z[2] - z[0]) * (y[1] - y[0])) * over;
    const float downZ = ((z[2] - z[0]) * (x[1] - x[0]) - (z[1] - z[0]) * (x[2] - x[0])) * over;
    // the farthest it gets in a pixel, and never beyond its farthest corner
    const float back = (std::fabs(acrossZ) + std::fabs(downZ)) * 0.5f, farthest = std::max(std::max(z[0], z[1]), z[2]);
    // each edge's crossing of a row as a line in the row's centre
    float cross[3][2], flat[3][2];
    int kind[3];
    for (int i = 0; i < 3; i++) {
        const int j = i == 2 ? 0 : i + 1;
        const float slope = (y[i] - y[j]) * over;
        const float a1 = (x[j] - x[i]) * over, a0 = (x[i] * (y[j] - y[i]) - (x[j] - x[i]) * y[i]) * over;
        kind[i] = slope > 0.f ? 1 : slope < 0.f ? 2 : 0;
        if (kind[i]) {
            cross[i][0] = -a1 / slope;
            cross[i][1] = -a0 / slope - 0.5f;
        }
        flat[i][0] = a1;
        flat[i][1] = a0;
    }
    const float32x4_t steps = {0.f, 1.f, 2.f, 3.f}, stride = vdupq_n_f32(acrossZ * 4.f), limit = vdupq_n_f32(farthest);
    for (int row = top; row <= bottom; row++) {
        const float py = row + 0.5f;
        // where the row is inside all three edges. first and last are whole and not below 0, so a cast rounds down
        int first = left, last = right;
        for (int i = 0; i < 3 && first <= last; i++) {
            const float at = kind[i] ? cross[i][0] * py + cross[i][1] : 0.f;
            if (kind[i] == 1) {
                if (at > float(last)) {
                    last = -1;
                } else if (at > float(first)) {
                    first = int(at);
                    first += float(first) < at;
                }
            } else if (kind[i] == 2) {
                if (at < float(first))
                    last = -1;
                else if (at < float(last))
                    last = int(at);
            } else if (flat[i][0] * py + flat[i][1] < 0.f) {
                last = -1;
            }
        }
        if (first > last)
            continue;
        float* const kept = GDepth[row];
        const float start = z[0] + acrossZ * (0.5f - x[0]) + downZ * (py - y[0]) + back;
        int column = first;
        float32x4_t value = vaddq_f32(vdupq_n_f32(start + acrossZ * column), vmulq_n_f32(steps, acrossZ));
        for (; column + 3 <= last; column += 4) {
            vst1q_f32(kept + column, vminq_f32(vld1q_f32(kept + column), vminq_f32(value, limit)));
            value = vaddq_f32(value, stride);
        }
        for (; column <= last; column++)
            kept[column] = std::min(kept[column], std::min(start + acrossZ * column, farthest));
    }
}

const float* PlaceOf(const Occluder& from, uint32_t vertex) { return reinterpret_cast<const float*>(from.Vertices + size_t(vertex) * from.Stride); }

// a triangle the near plane cuts: what is left of it beyond the plane
void DrawCut(const Kept& kept, const uint32_t (&corners)[3], int from, int end)
{
    float in[3][4], out[4][4];
    for (int i = 0; i < 3; i++) {
        const float* const p = PlaceOf(kept.From, corners[i]);
        for (int r = 0; r < 4; r++)
            in[i][r] = kept.Rows[r][0] * p[0] + kept.Rows[r][1] * p[1] + kept.Rows[r][2] * p[2] + kept.Rows[r][3];
    }
    int count = 0;
    for (int i = 0; i < 3; i++) {
        const float* const a = in[i];
        const float* const b = in[(i + 1) % 3];
        if (a[2] >= 0.f)
            std::memcpy(out[count++], a, sizeof(out[0]));
        if ((a[2] >= 0.f) != (b[2] >= 0.f)) {
            const float t = a[2] / (a[2] - b[2]);
            for (int r = 0; r < 4; r++)
                out[count][r] = a[r] + (b[r] - a[r]) * t;
            out[count++][2] = 0.f;
        }
    }
    float x[4], y[4], z[4];
    for (int i = 0; i < count; i++) {
        if (!(out[i][3] >= 1e-3f))
            return;
        const float over = 1.f / out[i][3];
        x[i] = (out[i][0] * over * 0.5f + 0.5f) * Width;
        y[i] = (0.5f - out[i][1] * over * 0.5f) * Height;
        z[i] = out[i][2] * over;
    }
    for (int i = 2; i < count; i++)
        DrawTriangle({x[0], x[i - 1], x[i]}, {y[0], y[i - 1], y[i]}, {z[0], z[i - 1], z[i]}, kept.From.Drops, from, end);
}

// the pixels from first to last whose centres lie from low to high, perhaps one more at the end. false when there are none
bool CentresIn(float low, float high, int size, int* first, int* last)
{
    if (!(high > 0.f && low < float(size)))
        return false;
    // (both above -2, so a cast rounds down)
    const float from = std::max(low, 0.f) - 0.5f, to = std::min(high, float(size)) - 0.5f;
    *first = int(from + 2.f) - 2;
    *first += float(*first) < from;
    *last = std::min(int(to + 2.f) - 2, size - 1);
    return *first <= *last;
}

// a mesh's triangles without those that no pixel shows: turned away, beside the picture or between the pixels
template <class Index>
void FindSeen(Kept& kept)
{
    const Index* at = static_cast<const Index*>(kept.From.Indices);
    const uint32_t less = kept.From.Base - kept.From.First, count = kept.From.Last - kept.From.First + 1; // (wraps)
    const Point* const points = &GPlaces[kept.FirstPoint];
    const int drops = kept.From.Drops;
    SeenTriangle* to = &GSeen[kept.FirstSeen];
    for (uint32_t i = 0; i < kept.From.Triangles; i++, at += 3) {
        const uint32_t k[3] = {uint32_t(at[0]) + less, uint32_t(at[1]) + less, uint32_t(at[2]) + less};
        if (k[0] >= count || k[1] >= count || k[2] >= count)
            continue;
        const Point &a = points[k[0]], &b = points[k[1]], &c = points[k[2]];
        uint32_t bands = (1u << Bands) - 1;
        const bool whole = a.Front & b.Front & c.Front;
        if (whole) {
            const float area = (b.X - a.X) * (c.Y - a.Y) - (c.X - a.X) * (b.Y - a.Y);
            if (area == 0.f || (drops > 0 && area > 0.f) || (drops < 0 && area < 0.f))
                continue;
            int left, right, top, bottom;
            if (!CentresIn(std::min(std::min(a.Y, b.Y), c.Y), std::max(std::max(a.Y, b.Y), c.Y), Height, &top, &bottom) ||
                !CentresIn(std::min(std::min(a.X, b.X), c.X), std::max(std::max(a.X, b.X), c.X), Width, &left, &right))
                continue;
            bands = (2u << bottom / BandRows) - (1u << top / BandRows);
        } else if (!(a.Front | b.Front | c.Front)) {
            continue;
        }
        *to++ = {{uint16_t(k[0]), uint16_t(k[1]), uint16_t(k[2])}, uint8_t(bands), !whole};
    }
    kept.Seen = uint32_t(to - &GSeen[kept.FirstSeen]);
}

void DrawKept(const Kept& kept, uint32_t band, int from, int end)
{
    const Point* const points = &GPlaces[kept.FirstPoint];
    const uint32_t first = kept.From.First;
    for (const SeenTriangle *t = &GSeen[kept.FirstSeen], *const last = t + kept.Seen; t != last; t++) {
        if (!(t->Bands >> band & 1))
            continue;
        const Point &a = points[t->Corners[0]], &b = points[t->Corners[1]], &c = points[t->Corners[2]];
        if (t->Cut)
            DrawCut(kept, {t->Corners[0] + first, t->Corners[1] + first, t->Corners[2] + first}, from, end);
        else
            DrawTriangle({a.X, b.X, c.X}, {a.Y, b.Y, c.Y}, {a.Z, b.Z, c.Z}, kept.From.Drops, from, end);
    }
}

// four points on the picture, one in each lane. nothing leaves the vector unit, which the vita's cpu would wait for
void PlaceFour(const Kept& kept, const float* const (&p)[4], Point* to)
{
    const auto four = [&p](int k) {
        float32x4_t v = vld1q_dup_f32(p[0] + k);
        v = vld1q_lane_f32(p[1] + k, v, 1);
        v = vld1q_lane_f32(p[2] + k, v, 2);
        return vld1q_lane_f32(p[3] + k, v, 3);
    };
    const float32x4_t x = four(0), y = four(1), z = four(2);
    float32x4_t clip[4];
    for (int r = 0; r < 4; r++)
        clip[r] = vmlaq_n_f32(vmlaq_n_f32(vmlaq_n_f32(vdupq_n_f32(kept.Rows[r][3]), x, kept.Rows[r][0]), y, kept.Rows[r][1]), z, kept.Rows[r][2]);
    const float32x4_t over = Reciprocal(clip[3]);
    float32x4x4_t out;
    // to pixels, still times w, then divided
    out.val[0] = vmlaq_f32(vdupq_n_f32(0.5f * Width), vmulq_n_f32(clip[0], 0.5f * Width), over);
    out.val[1] = vmlaq_f32(vdupq_n_f32(0.5f * Height), vmulq_n_f32(clip[1], -0.5f * Height), over);
    out.val[2] = vmlaq_f32(vdupq_n_f32(0.f), clip[2], over);
    out.val[3] = vreinterpretq_f32_u32(vandq_u32(AtLeast(clip[2], vdupq_n_f32(0.f)), AtLeast(clip[3], vdupq_n_f32(1e-3f))));
    vst4q_f32(&to->X, out);
}

// a mesh's points on the picture and its triangles there
void PlacePiece(uint32_t piece)
{
    Kept& kept = GKept[piece];
    const Occluder& from = kept.From;
    Point* to = &GPlaces[kept.FirstPoint];
    const uint32_t count = from.Last - from.First + 1;
    const uint8_t* at = from.Vertices + size_t(from.First) * from.Stride;
    uint32_t i = 0;
    for (; i + 4 <= count; i += 4, at += size_t(from.Stride) * 4, to += 4) {
        __builtin_prefetch(at + size_t(from.Stride) * 8);
        PlaceFour(kept, {reinterpret_cast<const float*>(at), reinterpret_cast<const float*>(at + from.Stride), reinterpret_cast<const float*>(at + from.Stride * 2),
                         reinterpret_cast<const float*>(at + from.Stride * 3)}, to);
    }
    if (i < count) {
        // the last ones, with the last of them in the lanes left over
        const float* rest[4];
        for (uint32_t k = 0; k < 4; k++)
            rest[k] = PlaceOf(from, from.First + std::min(i + k, count - 1));
        alignas(16) Point last[4];
        PlaceFour(kept, rest, last);
        std::memcpy(to, last, (count - i) * sizeof(Point));
    }
    if (from.Wide)
        FindSeen<uint32_t>(kept);
    else
        FindSeen<uint16_t>(kept);
}

void DrawBand(uint32_t band)
{
    const int from = int(band) * BandRows, end = from + BandRows;
    std::fill(&GDepth[from][0], &GDepth[from][0] + Width * BandRows, 1.f);
    for (uint32_t i = 0; i < GCount; i++)
        DrawKept(GKept[i], band, from, end);
    for (int row = from / Tile; row < end / Tile; row++)
        for (int column = 0; column < Columns; column++) {
            float32x4_t far = vdupq_n_f32(0.f);
            for (int y = 0; y < Tile; y++) {
                const float* const line = &GDepth[row * Tile + y][column * Tile];
                far = vmaxq_f32(far, vmaxq_f32(vld1q_f32(line), vld1q_f32(line + 4)));
            }
            GTiles[row][column] = Most(far);
        }
}

// work shared with helper threads, a piece at a time: whoever is free takes the next. when the others get no core the calling
// thread does them all, and only a piece another is in the middle of is waited for. EDAY_OCCLUSION_HELPERS=n (2)
constexpr int MostHelpers = 3;
struct {
    void (*Work)(uint32_t piece) = nullptr;
    uint32_t Count = 0;
    std::atomic<uint32_t> Next{0};
    std::atomic<bool> Open{false};
    std::atomic<uint32_t> Inside[MostHelpers]{}; // 1 while a helper looks or works, 2 when the calling thread waits for it to leave
#if defined(__vita__)
    SceUID Wake = -1, Left[MostHelpers];
#endif
} GShare;

void TakePieces()
{
    for (;;) {
        const uint32_t piece = GShare.Next.fetch_add(1);
        if (piece >= GShare.Count)
            break;
        GShare.Work(piece);
    }
}

#if defined(__vita__)
int HelperThread(SceSize, void* argument)
{
    const int own = *static_cast<const int*>(argument);
    port::SetThread("occlusion", RenderPriority + 1);
    for (;;) {
        // (a wait the kernel refuses is a look every half millisecond)
        if (sceKernelWaitSema(GShare.Wake, 1, nullptr) < 0)
            sceKernelDelayThread(500);
        GShare.Inside[own] = 1;
        if (GShare.Open)
            TakePieces();
        if (GShare.Inside[own].exchange(0) == 2)
            sceKernelSignalSema(GShare.Left[own], 1);
    }
    return 0;
}
int Helpers()
{
    static int helpers = -1;
    if (helpers < 0) {
        helpers = 0;
        const int wanted = std::getenv("EDAY_OCCLUSION_HELPERS") ? std::clamp(std::atoi(std::getenv("EDAY_OCCLUSION_HELPERS")), 0, MostHelpers) : 2;
        GShare.Wake = sceKernelCreateSema("occlusion", 0, 0, MostHelpers, nullptr);
        for (int i = 0; i < wanted && GShare.Wake >= 0; i++) {
            GShare.Left[i] = sceKernelCreateSema("occlusion left", 0, 0, 1, nullptr);
            const SceUID thread = GShare.Left[i] >= 0 ? sceKernelCreateThread("occlusion", HelperThread, RenderPriority + 1, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr) : -1;
            if (thread < 0 || sceKernelStartThread(thread, sizeof(i), &i) < 0)
                break;
            helpers++;
        }
    }
    return helpers;
}
#endif

void Share(void (*work)(uint32_t piece), uint32_t count, bool both)
{
    GShare.Work = work;
    GShare.Count = count;
    GShare.Next = 0;
#if defined(__vita__)
    if (const int helpers = both ? Helpers() : 0) {
        GShare.Open = true;
        // (a wake no helper came for yet is still there: only as many as there are helpers can be)
        for (int i = 0; i < helpers; i++)
            sceKernelSignalSema(GShare.Wake, 1);
        TakePieces();
        GShare.Open = false;
        for (int i = 0; i < helpers; i++) {
            uint32_t inside = 1;
            // (it clears its mark, then wakes: a wait the kernel refuses looks at the mark)
            if (GShare.Inside[i].compare_exchange_strong(inside, 2) && sceKernelWaitSema(GShare.Left[i], 1, nullptr) < 0)
                while (GShare.Inside[i] == 2)
                    sceKernelDelayThread(100);
        }
        return;
    }
#endif
    TakePieces();
}

}

bool On()
{
    static const bool on = !std::getenv("EDAY_NO_CPU_OCCLUSION");
    return on;
}

void Begin(const float* viewProjection)
{
    std::memcpy(GView, viewProjection, sizeof(GView));
    GCount = GPoints = GTriangles = 0;
}

bool Add(const Occluder& occluder)
{
    const uint32_t points = occluder.Last - occluder.First + 1;
    if (occluder.Last < occluder.First || GCount >= MostOccluders || points > MostVertices - GPoints || occluder.Triangles > MostTriangles - GTriangles)
        return false;
    Kept& kept = GKept[GCount++];
    kept.From = occluder;
    kept.FirstPoint = GPoints;
    GPoints += points;
    kept.FirstSeen = GTriangles;
    kept.Seen = 0;
    GTriangles += occluder.Triangles;
    for (int r = 0; r < 4; r++)
        for (int k = 0; k < 4; k++) {
            const float* const row = occluder.World + k * 4;
            kept.Rows[r][k] = row[0] * GView[0][r] + row[1] * GView[1][r] + row[2] * GView[2][r] + row[3] * GView[3][r];
        }
    return true;
}

bool Make()
{
    CENSUS_SCOPE("render/occlusion", "occluders drawn on the cpu");
    if (!GCount)
        return false;
    CENSUS_ADD("render/occlusion", "occluders", GCount);
    CENSUS_ADD("render/occlusion", "occluders' vertices", GPoints);
    STAGE_SCOPE("render: occluders placed and drawn");
    Share(PlacePiece, GCount, GPoints > 1000);
    Share(DrawBand, Bands, true);
    return true;
}

bool Hidden(const float (&points)[8][3])
{
    float32x4_t lowX = vdupq_n_f32(1e30f), lowY = lowX, nearest = lowX, highX = vdupq_n_f32(-1e30f), highY = highX;
    for (int half = 0; half < 8; half += 4) {
        const float32x4_t x = {points[half][0], points[half + 1][0], points[half + 2][0], points[half + 3][0]};
        const float32x4_t y = {points[half][1], points[half + 1][1], points[half + 2][1], points[half + 3][1]};
        const float32x4_t z = {points[half][2], points[half + 1][2], points[half + 2][2], points[half + 3][2]};
        float32x4_t clip[4];
        for (int k = 0; k < 4; k++)
            clip[k] = vmlaq_n_f32(vmlaq_n_f32(vmlaq_n_f32(vdupq_n_f32(GView[3][k]), x, GView[0][k]), y, GView[1][k]), z, GView[2][k]);
        // one that reaches the near plane is always shown
        if (AnyOf(vmvnq_u32(vandq_u32(Above(clip[3], vdupq_n_f32(1e-3f)), AtLeast(clip[2], vdupq_n_f32(0.f))))))
            return false;
        const float32x4_t over = Reciprocal(clip[3]);
        const float32x4_t px = vmulq_f32(clip[0], over), py = vmulq_f32(clip[1], over);
        lowX = vminq_f32(lowX, px);
        highX = vmaxq_f32(highX, px);
        lowY = vminq_f32(lowY, py);
        highY = vmaxq_f32(highY, py);
        nearest = vminq_f32(nearest, vmulq_f32(clip[2], over));
    }
    // a little nearer than it is, for the last digits
    const float near = Least(nearest) * (1.f - 4e-6f);
    // a pixel more on each side
    const auto pixel = [](float at, int size) { return int(std::floor((std::clamp(at, -1.f, 1.f) * 0.5f + 0.5f) * size)); };
    const int left = std::max(0, pixel(Least(lowX), Width) - 1), right = std::min(Width - 1, pixel(Most(highX), Width) + 1);
    const int top = std::max(0, pixel(-Most(highY), Height) - 1), bottom = std::min(Height - 1, pixel(-Least(lowY), Height) + 1);
    for (int row = top / Tile; row <= bottom / Tile; row++)
        for (int column = left / Tile; column <= right / Tile; column++) {
            if (GTiles[row][column] < near)
                continue;
            const int endX = std::min(right, column * Tile + Tile - 1), endY = std::min(bottom, row * Tile + Tile - 1);
            for (int y = std::max(top, row * Tile); y <= endY; y++)
                for (int x = std::max(left, column * Tile); x <= endX; x++)
                    if (GDepth[y][x] >= near)
                        return false;
        }
    return true;
}

}
