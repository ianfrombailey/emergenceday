// port (vita): index lists ordered for the vertex stage (see PortIndexOrder.h). the method is Tom Forsyth's linear speed
// ordering: every vertex has a score from its place in a small remembered set and from how few triangles still need it,
// and the triangle with the highest sum goes next.
#include "PortIndexOrder.h"

#include <cmath>
#include <vector>

namespace port {

namespace {

constexpr uint32_t Remembered = 32;
constexpr uint32_t MostValence = 32;
constexpr uint32_t BlockSize = 64;

struct Scores {
    float Place[Remembered];
    float Valence[MostValence];
    Scores()
    {
        // the three of the last triangle count the same, so that a strip is not followed into a corner
        for (uint32_t i = 0; i < Remembered; i++)
            Place[i] = i < 3 ? 0.75f : std::pow(1.f - float(i - 3) / float(Remembered - 3), 1.5f);
        Valence[0] = 0.f;
        for (uint32_t i = 1; i < MostValence; i++)
            Valence[i] = 2.f / std::sqrt(float(i));
    }
};

}

uint32_t VertexCacheMisses(const uint16_t* indices, uint32_t indexCount, uint32_t cache)
{
    // when each vertex was last brought in, counted in misses: one within the last `cache` misses is still remembered
    std::vector<uint32_t> at(0x10000, 0);
    uint32_t misses = 0;
    for (uint32_t i = 0; i < indexCount; i++) {
        uint32_t& last = at[indices[i]];
        if (!last || misses - last >= cache)
            last = ++misses;
    }
    return misses;
}

void OrderForVertexCache(uint16_t* indices, uint32_t indexCount, uint32_t firstVertex, uint32_t vertexCount)
{
    static const Scores scores;
    const uint32_t triangles = indexCount / 3;
    if (triangles < 2 || !vertexCount)
        return;
    for (uint32_t i = 0; i < triangles * 3; i++)
        if (uint32_t(indices[i]) - firstVertex >= vertexCount)
            return;

    // the triangles of each vertex, as ranges of one list
    std::vector<uint32_t> start(vertexCount + 1, 0), left(vertexCount, 0);
    for (uint32_t i = 0; i < triangles * 3; i++)
        start[indices[i] - firstVertex + 1]++;
    for (uint32_t v = 0; v < vertexCount; v++) {
        left[v] = start[v + 1];
        start[v + 1] += start[v];
    }
    std::vector<uint32_t> users(triangles * 3), filled(vertexCount, 0);
    for (uint32_t t = 0; t < triangles; t++)
        for (uint32_t c = 0; c < 3; c++) {
            const uint32_t v = indices[t * 3 + c] - firstVertex;
            users[start[v] + filled[v]++] = t;
        }

    std::vector<int8_t> place(vertexCount, -1);
    std::vector<float> vertexScore(vertexCount), triangleScore(triangles, 0.f);
    std::vector<uint8_t> done(triangles, 0);
    const auto scoreOf = [&](uint32_t v) {
        if (!left[v])
            return -1.f;
        const float fromPlace = place[v] < 0 ? 0.f : scores.Place[place[v]];
        return fromPlace + scores.Valence[left[v] < MostValence ? left[v] : MostValence - 1];
    };
    for (uint32_t v = 0; v < vertexCount; v++)
        vertexScore[v] = scoreOf(v);
    for (uint32_t t = 0; t < triangles; t++)
        for (uint32_t c = 0; c < 3; c++)
            triangleScore[t] += vertexScore[indices[t * 3 + c] - firstVertex];

    // the best triangle of each block of the list, looked for again only when a score in the block has changed
    const uint32_t blocks = (triangles + BlockSize - 1) / BlockSize;
    std::vector<uint32_t> blockBest(blocks, 0);
    std::vector<uint8_t> isStale(blocks, 1);

    std::vector<uint16_t> out;
    out.reserve(triangles * 3);
    uint32_t cache[Remembered + 3], cached = 0, scan = 0;
    int64_t best = -1;
    for (uint32_t emitted = 0; emitted < triangles; emitted++) {
        if (best < 0) {
            // nothing remembered leads on: the best of all that are left, the first of equals
            float bestScore = -1.f;
            for (uint32_t b = scan; b < blocks; b++) {
                if (isStale[b]) {
                    isStale[b] = 0;
                    blockBest[b] = triangles;
                    float blockScore = -1.f;
                    for (uint32_t t = b * BlockSize; t < triangles && t < (b + 1) * BlockSize; t++)
                        if (!done[t] && triangleScore[t] > blockScore) {
                            blockScore = triangleScore[t];
                            blockBest[b] = t;
                        }
                }
                if (blockBest[b] == triangles)
                    scan += b == scan;
                else if (triangleScore[blockBest[b]] > bestScore) {
                    bestScore = triangleScore[blockBest[b]];
                    best = blockBest[b];
                }
            }
        }
        const uint32_t t = uint32_t(best);
        done[t] = 1;
        isStale[t / BlockSize] = 1;
        uint32_t corners[3];
        for (uint32_t c = 0; c < 3; c++) {
            corners[c] = indices[t * 3 + c] - firstVertex;
            out.push_back(indices[t * 3 + c]);
        }
        // its vertices lose it and move to the front of the remembered ones
        uint32_t next[Remembered + 3], count = 0;
        for (uint32_t c = 0; c < 3; c++) {
            const uint32_t v = corners[c];
            for (uint32_t u = start[v]; u < start[v] + left[v]; u++)
                if (users[u] == t) {
                    users[u] = users[start[v] + left[v] - 1];
                    break;
                }
            left[v]--;
            bool twice = false;
            for (uint32_t k = 0; k < count; k++)
                twice = twice || next[k] == v;
            if (!twice)
                next[count++] = v;
        }
        for (uint32_t i = 0; i < cached; i++) {
            const uint32_t v = cache[i];
            if (v != corners[0] && v != corners[1] && v != corners[2])
                next[count++] = v;
        }
        // new scores for all of them, then the best triangle among theirs
        for (uint32_t i = 0; i < count; i++) {
            const uint32_t v = next[i];
            place[v] = i < Remembered ? int8_t(i) : int8_t(-1);
            const float now = scoreOf(v), change = now - vertexScore[v];
            vertexScore[v] = now;
            for (uint32_t u = start[v]; u < start[v] + left[v]; u++) {
                triangleScore[users[u]] += change;
                isStale[users[u] / BlockSize] = 1;
            }
        }
        best = -1;
        float bestScore = -1.f;
        for (uint32_t i = 0; i < count && i < Remembered; i++) {
            const uint32_t v = next[i];
            for (uint32_t u = start[v]; u < start[v] + left[v]; u++)
                if (const uint32_t user = users[u]; triangleScore[user] > bestScore) {
                    bestScore = triangleScore[user];
                    best = user;
                }
        }
        cached = count < Remembered ? count : Remembered;
        for (uint32_t i = 0; i < cached; i++)
            cache[i] = next[i];
    }
    for (uint32_t i = 0; i < triangles * 3; i++)
        indices[i] = out[i];
}

}
