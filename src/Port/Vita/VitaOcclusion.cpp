// the occluders' depth picture and the test against it. every rounding errs towards showing.
#include "PortOcclusion.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <arm_neon.h>

#include "PortCensus.h"
#if defined(__vita__)
#include <psp2/kernel/threadmgr.h>

#include "PortThread.h"
#endif

namespace port::occlusion {
namespace {

constexpr int Width = 256, Height = 128, Tile = 8, Rows = Height / Tile, Columns = Width / Tile;
constexpr int Bands = 4, BandRows = Height / Bands; // two threads share the picture by bands
constexpr uint32_t MostOccluders = 256, MostVertices = 24 * 1024;

struct Point {
    float X, Y, Z;  // pixels, and the depth of the device
    uint32_t Front; // all bits when it is beyond the near plane
};
struct Kept {
    Occluder From;
    float Rows[4][4]; // from the mesh to the device, a row for each of x, y, z and w
    uint32_t FirstPoint;
    float Top, Bottom; // of its points beyond the near plane
    bool Crosses;      // the near plane cuts it
};

alignas(16) float GDepth[Height][Width]; // the nearest at each pixel
float GTiles[Rows][Columns];             // the farthest in each tile
float GView[4][4];
Kept GKept[MostOccluders];
uint32_t GCount, GPoints;
alignas(16) Point GPlaces[MostVertices];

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

template <class Index>
void DrawKept(const Kept& kept, int from, int end)
{
    const Index* at = static_cast<const Index*>(kept.From.Indices);
    const uint32_t first = kept.From.First, count = kept.From.Last - first + 1;
    const Point* const points = &GPlaces[kept.FirstPoint];
    for (uint32_t i = 0; i < kept.From.Triangles; i++, at += 3) {
        const uint32_t k[3] = {uint32_t(at[0]) - first, uint32_t(at[1]) - first, uint32_t(at[2]) - first};
        if (k[0] >= count || k[1] >= count || k[2] >= count)
            continue;
        const Point &a = points[k[0]], &b = points[k[1]], &c = points[k[2]];
        if (a.Front & b.Front & c.Front)
            DrawTriangle({a.X, b.X, c.X}, {a.Y, b.Y, c.Y}, {a.Z, b.Z, c.Z}, kept.From.Drops, from, end);
        else if (a.Front | b.Front | c.Front)
            DrawCut(kept, {k[0] + first, k[1] + first, k[2] + first}, from, end);
    }
}

// a mesh's points on the picture
void PlacePiece(uint32_t piece)
{
    Kept& kept = GKept[piece];
    const Occluder& from = kept.From;
    Point* to = &GPlaces[kept.FirstPoint];
    float32x4_t columns[4]; // of the matrix, so that a point is three multiplies
    for (int k = 0; k < 4; k++) {
        const float column[4] = {kept.Rows[0][k], kept.Rows[1][k], kept.Rows[2][k], kept.Rows[3][k]};
        columns[k] = vld1q_f32(column);
    }
    // to pixels, still times w
    const float32x4_t scale = {0.5f * Width, -0.5f * Height, 1.f, 0.f}, middle = {0.5f * Width, 0.5f * Height, 0.f, 0.f};
    float top = 1e30f, bottom = -1e30f;
    uint32_t all = ~0u;
    for (uint32_t i = from.First; i <= from.Last; i++, to++) {
        const float* const p = PlaceOf(from, i);
        const float32x4_t clip = vmlaq_n_f32(vmlaq_n_f32(vmlaq_n_f32(columns[3], columns[0], p[0]), columns[1], p[1]), columns[2], p[2]);
        const float w = vgetq_lane_f32(clip, 3);
        const uint32_t front = vgetq_lane_f32(clip, 2) >= 0.f && w >= 1e-3f ? ~0u : 0u;
        const float32x4_t place = vmlaq_f32(middle, vmulq_f32(clip, scale), Reciprocal(vdupq_n_f32(w)));
        vst1q_f32(&to->X, place);
        to->Front = front;
        all &= front;
        if (front) {
            top = std::min(top, to->Y);
            bottom = std::max(bottom, to->Y);
        }
    }
    kept.Crosses = !all;
    kept.Top = top;
    kept.Bottom = bottom;
}

void DrawBand(uint32_t band)
{
    const int from = int(band) * BandRows, end = from + BandRows;
    std::fill(&GDepth[from][0], &GDepth[from][0] + Width * BandRows, 1.f);
    for (uint32_t i = 0; i < GCount; i++) {
        const Kept& kept = GKept[i];
        if (!kept.Crosses && !(kept.Bottom > from && kept.Top < end))
            continue;
        if (kept.From.Wide)
            DrawKept<uint32_t>(kept, from, end);
        else
            DrawKept<uint16_t>(kept, from, end);
    }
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

// work shared with a second thread, a piece at a time: whoever is free takes the next. when the other gets no core the calling
// thread does them all, and only a piece the other is in the middle of is waited for.
struct {
    void (*Work)(uint32_t piece) = nullptr;
    uint32_t Count = 0;
    std::atomic<uint32_t> Next{0};
    std::atomic<bool> Open{false};
    std::atomic<uint32_t> Inside{0}; // 1 while the second thread looks or works, 2 when the first waits for it to leave
#if defined(__vita__)
    SceUID Wake = -1, Left = -1;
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
int HelperThread(SceSize, void*)
{
    port::SetThread("occlusion", RenderPriority + 1);
    for (;;) {
        sceKernelWaitSema(GShare.Wake, 1, nullptr);
        GShare.Inside = 1;
        if (GShare.Open)
            TakePieces();
        if (GShare.Inside.exchange(0) == 2)
            sceKernelSignalSema(GShare.Left, 1);
    }
    return 0;
}
bool HasHelper()
{
    static int state = -1;
    if (state < 0) {
        state = 0;
        GShare.Wake = sceKernelCreateSema("occlusion", 0, 0, 1, nullptr);
        GShare.Left = sceKernelCreateSema("occlusion left", 0, 0, 1, nullptr);
        const SceUID thread = GShare.Wake >= 0 && GShare.Left >= 0
                                  ? sceKernelCreateThread("occlusion", HelperThread, RenderPriority + 1, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr)
                                  : -1;
        if (thread >= 0 && sceKernelStartThread(thread, 0, nullptr) >= 0)
            state = 1;
    }
    return state > 0;
}
#endif

void Share(void (*work)(uint32_t piece), uint32_t count, bool both)
{
    GShare.Work = work;
    GShare.Count = count;
    GShare.Next = 0;
#if defined(__vita__)
    if (both && HasHelper()) {
        GShare.Open = true;
        sceKernelSignalSema(GShare.Wake, 1);
        TakePieces();
        GShare.Open = false;
        uint32_t inside = 1;
        if (GShare.Inside.compare_exchange_strong(inside, 2))
            sceKernelWaitSema(GShare.Left, 1, nullptr);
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
    GCount = GPoints = 0;
}

bool Add(const Occluder& occluder)
{
    const uint32_t points = occluder.Last - occluder.First + 1;
    if (occluder.Last < occluder.First || GCount >= MostOccluders || points > MostVertices - GPoints)
        return false;
    Kept& kept = GKept[GCount++];
    kept.From = occluder;
    kept.FirstPoint = GPoints;
    GPoints += points;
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
        if (AnyOf(vmvnq_u32(vandq_u32(vcgtq_f32(clip[3], vdupq_n_f32(1e-3f)), vcgeq_f32(clip[2], vdupq_n_f32(0.f))))))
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
