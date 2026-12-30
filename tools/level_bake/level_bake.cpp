// level_bake <out folder> <geo-*.bin>...: a level's baked file from what its tour wrote (UnBakeTour.h). from eye points around
// every path node the static world of that moment is drawn as id pictures (PortIdPictures.h); a triangle that is on no picture
// is never seen by a player, and neither is a thing whose box is behind them from all of a node's eye points. nodes close to
// each other make a cell, and what is seen of a mesh is kept for each cell: from the whole level nearly all of it is.
// all files of one map are taken together, a bake-<map>.bin each.
// build: clang++ -O3 -std=c++20 -ffp-contract=off level_bake.cpp PortIdPictures.cpp -o level_bake
// settings: THREADS (8), SIZE of a picture's side (256), LEAST percent of a copy's triangles to leave out (20), CHECKS random
// camera places a node (2), CLOSE how near a node every triangle stays (700, 0 off), MOST nodes to do (all, for a trial), EYES a folder with a <map>.txt of places the camera really was at on
// hardware ("x y z" a line, hwseen.py makes them from logs), VERBOSE, HOLES percent of the nodes that may lack the world around
// them before a level is refused (5), CHECK_ONLY: that check and no bake
#include "PortIdPictures.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

constexpr float RangeMargin = 400.f; // added to a mesh's range for the eye points that count for it
constexpr float WallGap = 25.f;      // an eye point beside a node stays this far before a wall, as the camera does
constexpr float LeastOut = 50.f;     // and is left out when the wall is nearer than this

int Setting(const char* name, int fallback) { return std::getenv(name) ? std::atoi(std::getenv(name)) : fallback; }

struct Vec {
    float X, Y, Z;
};
// (as NodeKey in UnBakeTour.h)
uint64_t NodeKey(const Vec& p)
{
    const auto part = [](float v) { return uint64_t(int32_t(std::floor(v / 16.f)) & 0x1fffff); };
    return part(p.X) | part(p.Y) << 21 | part(p.Z) << 42;
}

constexpr uint32_t BoxRun = 32;
struct Mesh {
    uint64_t Key;
    uint32_t Triangles, Points, IndexSum, Hides, Place = 0;
    int32_t Drops;
    Vec Origin, Extent;
    float Radius, From, To;
    std::vector<float> Places;
    std::vector<uint32_t> Corners;
    std::vector<uint32_t> Edges; // three a triangle, one number for an edge that triangles share
    uint32_t EdgeCount = 0;
    std::vector<float> Boxes; // six a run of BoxRun triangles: its low and its high corner
    std::vector<uint8_t> Nodes; // a bit a finished node: it was done with this mesh in the world
};
// (as PlaceOf and IsSamePlace in UnBakeTour.h, the points stand in the world already)
uint32_t PlaceOf(const Mesh& mesh)
{
    const float *const a = &mesh.Places[size_t(mesh.Corners[0]) * 3], *const b = &mesh.Places[size_t(mesh.Corners[1]) * 3], *const c = &mesh.Places[size_t(mesh.Corners[2]) * 3];
    const auto part = [&](size_t axis) { return uint32_t(int32_t(std::floor((a[axis] + b[axis] + c[axis]) / 3.f + 0.5f))) & 1023u; };
    return part(0) | part(1) << 10 | part(2) << 20;
}
bool IsSamePlace(uint32_t a, uint32_t b)
{
    const auto near = [&](uint32_t shift) { return (((a >> shift) - (b >> shift) + 2u) & 1023u) <= 4u; };
    return near(0) && near(10) && near(20);
}
struct Thing {
    uint32_t Key;
    Vec Origin, Extent;
    float Radius;
    std::vector<uint8_t> Nodes;
};
struct Batch {
    std::vector<uint32_t> Meshes, Things;
};
struct Unit {
    uint32_t Batch, Done;
    Vec Place;
};

struct Cell {
    std::vector<Vec> Core;                   // the nodes that lie in it
    std::vector<uint8_t> Members;            // a bit a finished node: those and the ones around them
    std::vector<std::vector<uint8_t>> Seen;  // by mesh: a bit a triangle, written by all threads
    std::vector<std::vector<uint8_t>> Kept;  // the same with the neighbours of those seen
    std::vector<uint32_t> KeptCount;
    std::vector<std::vector<uint8_t>> Close; // the triangles kept because they are close to one of Core, seen or not
};

struct Level {
    std::vector<Vec> Places;                      // by finished node
    std::unordered_map<uint32_t, std::vector<Vec>> Cameras; // by finished node, for one that is no path node: the cutscene cameras there
    std::vector<Cell> Cells;
    std::vector<uint32_t> CellOf;                 // by finished node
    std::vector<std::vector<uint32_t>> CellsWith; // by finished node: the cells it is a member of
    std::unordered_set<uint64_t> States;
    std::vector<std::unique_ptr<Mesh>> Meshes;
    std::unordered_map<uint64_t, std::vector<uint32_t>> MeshesAt; // by key, which parts of the level's surfaces can share
    std::vector<Thing> Things;
    std::unordered_map<uint32_t, uint32_t> ThingAt;
    std::vector<Batch> Batches;
    std::vector<Unit> Units;
    std::unordered_map<uint64_t, uint32_t> Done;  // a node with pictures of its own, and its number
    std::map<uint64_t, uint64_t> Nodes;           // a node and the one that stands for it
    std::vector<std::vector<uint8_t>> Sees;       // by finished node: a byte a thing
    std::map<std::string, uint32_t> Pieces;       // the streamed levels the tour named, and the things each had in the scene
};

void SetBit(std::vector<uint8_t>& bits, uint32_t n)
{
    if (bits.size() <= n / 8)
        bits.resize(n / 8 + 1, 0);
    bits[n / 8] |= uint8_t(1u << (n % 8));
}

bool Read(Level& level, const std::vector<uint8_t>& data, const std::string& name)
{
    size_t at = 16;
    std::vector<uint32_t> meshes, things; // the file's numbers
    while (at + 8 <= data.size()) {
        uint32_t head[2];
        std::memcpy(head, data.data() + at, 8);
        at += 8;
        if (at + head[1] > data.size()) {
            std::printf("  %s ends in the middle of a record: the rest is left out\n", name.c_str());
            break;
        }
        const uint8_t* from = data.data() + at;
        const auto get = [&from](auto& to) {
            std::memcpy(&to, from, sizeof(to));
            from += sizeof(to);
        };
        if (head[0] == 1) {
            auto mesh = std::make_unique<Mesh>();
            get(mesh->Key);
            get(mesh->Triangles);
            get(mesh->Points);
            get(mesh->IndexSum);
            get(mesh->Hides);
            get(mesh->Drops);
            get(mesh->Origin);
            get(mesh->Extent);
            get(mesh->Radius);
            get(mesh->From);
            get(mesh->To);
            mesh->Places.resize(size_t(mesh->Points) * 3);
            std::memcpy(mesh->Places.data(), from, mesh->Places.size() * 4);
            from += mesh->Places.size() * 4;
            if (mesh->Points) {
                mesh->Corners.resize(size_t(mesh->Triangles) * 3);
                for (uint32_t& corner : mesh->Corners) {
                    uint16_t value;
                    get(value);
                    corner = value;
                }
                mesh->Place = PlaceOf(*mesh);
            }
            // (parts of the level's surfaces can share a key: their indices and their places tell them apart)
            std::vector<uint32_t>& same = level.MeshesAt[mesh->Key];
            const auto there = std::find_if(same.begin(), same.end(), [&](uint32_t n) {
                const Mesh& other = *level.Meshes[n];
                return !other.Points || !mesh->Points || (other.IndexSum == mesh->IndexSum && IsSamePlace(other.Place, mesh->Place));
            });
            if (there != same.end()) {
                meshes.push_back(*there);
            } else {
                meshes.push_back(uint32_t(level.Meshes.size()));
                same.push_back(meshes.back());
                level.Meshes.push_back(std::move(mesh));
            }
        } else if (head[0] == 2) {
            Thing thing;
            get(thing.Key);
            get(thing.Origin);
            get(thing.Extent);
            get(thing.Radius);
            const auto made = level.ThingAt.try_emplace(thing.Key, uint32_t(level.Things.size()));
            things.push_back(made.first->second);
            if (made.second)
                level.Things.push_back(std::move(thing));
        } else if (head[0] == 3) {
            uint32_t counts[3];
            get(counts);
            const uint32_t number = uint32_t(level.Batches.size());
            Batch& batch = level.Batches.emplace_back();
            std::vector<uint32_t> done;
            const size_t firstUnit = level.Units.size();
            for (uint32_t i = 0; i < counts[0]; i++) {
                Vec place, by;
                get(place);
                get(by);
                const uint64_t key = NodeKey(place), other = NodeKey(by);
                level.Nodes[key] = other;
                if (key != other)
                    continue;
                const uint32_t mine = level.Done.try_emplace(key, uint32_t(level.Done.size())).first->second;
                if (mine == level.Places.size())
                    level.Places.push_back(place);
                level.Units.push_back({number, mine, place});
                done.push_back(mine);
            }
            for (uint32_t i = 0; i < counts[1]; i++) {
                uint32_t n;
                get(n);
                batch.Meshes.push_back(meshes.at(n));
            }
            for (uint32_t i = 0; i < counts[2]; i++) {
                uint32_t n;
                get(n);
                batch.Things.push_back(things.at(n));
            }
            for (std::vector<uint32_t>* const list : {&batch.Meshes, &batch.Things}) {
                std::sort(list->begin(), list->end());
                list->erase(std::unique(list->begin(), list->end()), list->end());
            }
            // (a tour that was begun again wrote some states twice)
            uint64_t sum = 0xcbf29ce484222325ull;
            for (const uint32_t m : batch.Meshes)
                sum = (sum ^ m) * 0x100000001b3ull;
            size_t to = firstUnit;
            for (size_t i = firstUnit; i < level.Units.size(); i++)
                if (level.States.insert((sum ^ level.Units[i].Done) * 0x9e3779b97f4a7c15ull).second)
                    level.Units[to++] = level.Units[i];
            level.Units.resize(to);
            for (const uint32_t n : done) {
                for (const uint32_t m : batch.Meshes)
                    SetBit(level.Meshes[m]->Nodes, n);
                for (const uint32_t t : batch.Things)
                    SetBit(level.Things[t].Nodes, n);
            }
        } else if (head[0] == 4) {
            uint32_t length, count;
            get(length);
            const std::string piece(reinterpret_cast<const char*>(from), length);
            from += length;
            get(count);
            uint32_t& most = level.Pieces[piece];
            most = std::max(most, count);
        } else {
            std::printf("  %s: a record of kind %u, stopped there\n", name.c_str(), head[0]);
            return false;
        }
        at += head[1];
    }
    return true;
}

bool HasBit(const std::vector<uint8_t>& bits, uint32_t n) { return n / 8 < bits.size() && (bits[n / 8] >> (n % 8) & 1); }

// whether the tour wrote its nodes from a whole world. a node with pictures has meshes around it, and they were in the scene
// when it was done: one with next to nothing around it, or with less than half of what the export knows there, was written
// while its levels were not in the scene, and every mesh would be drawn whole from it.
// HOLES=<percent>: how many such nodes a level may have, 5 unless given
bool IsWhole(const Level& level, uint32_t map)
{
    constexpr float Around = 1000.f, Huge = 20000.f;
    constexpr uint32_t Few = 10;
    std::vector<uint32_t> bare, part;
    for (uint32_t n = 0; n < level.Places.size(); n++) {
        const Vec& at = level.Places[n];
        uint32_t near = 0, have = 0;
        for (const auto& mesh : level.Meshes) {
            if (std::max(mesh->Extent.X, std::max(mesh->Extent.Y, mesh->Extent.Z)) > Huge)
                continue;
            const float x = std::max(std::fabs(mesh->Origin.X - at.X) - mesh->Extent.X, 0.f), y = std::max(std::fabs(mesh->Origin.Y - at.Y) - mesh->Extent.Y, 0.f),
                        z = std::max(std::fabs(mesh->Origin.Z - at.Z) - mesh->Extent.Z, 0.f);
            if (x * x + y * y + z * z > Around * Around)
                continue;
            near++;
            have += HasBit(mesh->Nodes, n);
        }
        if (near < Few)
            bare.push_back(n);
        else if (have * 2 < near)
            part.push_back(n);
    }
    const size_t bad = bare.size() + part.size(), allowed = level.Places.size() * size_t(Setting("HOLES", 5)) / 100;
    std::printf("  the tour's world: %zu of %zu nodes with pictures have under %u exported meshes within %.0f units, %zu more were done with under half of theirs in the scene\n",
                bare.size(), level.Places.size(), Few, Around, part.size());
    for (const std::vector<uint32_t>* const list : {&bare, &part})
        for (size_t i = 0; i < list->size() && i < 4; i++)
            std::printf("    %s at %.0f %.0f %.0f\n", list == &bare ? "nothing around the node" : "half the world missing", level.Places[(*list)[i]].X, level.Places[(*list)[i]].Y,
                        level.Places[(*list)[i]].Z);
    if (level.Pieces.empty()) {
        std::printf("  the export names no levels: it is from a tour that did not hold its batches against the scene\n");
    } else {
        std::printf("  %zu levels named by the tour:", level.Pieces.size());
        for (const auto& piece : level.Pieces)
            std::printf(" %s (%u)", piece.first.c_str(), piece.second);
        std::printf("\n");
    }
    if (bad <= allowed)
        return true;
    std::printf("%08x: THE TOUR'S WORLD WAS NOT WHOLE at %zu of %zu nodes (%zu allowed): not baked. the level must be toured again; HOLES=100 bakes it all the same\n", map, bad,
                level.Places.size(), allowed);
    return false;
}

// one thread's pictures from an eye point
struct Work {
    struct Item {
        Mesh* Of;
        uint32_t Number, First;
        float Near;
        bool Hides;
        float Low[3], High[3];
    };
    port::IdPictures Pictures;
    std::vector<Item> Items;
    std::vector<uint8_t> Seen;

    explicit Work(uint32_t side) : Pictures(side) {}

    // the runs of a mesh's triangles that something of can show
    template <class F>
    void EachOpenRun(const Item& item, F&& each) const
    {
        const Mesh& mesh = *item.Of;
        for (uint32_t first = 0; first < mesh.Triangles; first += BoxRun) {
            const float* const box = &mesh.Boxes[size_t(first / BoxRun) * 6];
            if (mesh.Triangles <= BoxRun || !Pictures.Hidden(box, box + 3, 2.f))
                each(&mesh.Corners[size_t(first) * 3], std::min(BoxRun, mesh.Triangles - first) * 3, item.First + first);
        }
    }

    void Draw(const Level& level, const Batch& batch, const Vec& eye)
    {
        Items.clear();
        for (const uint32_t number : batch.Meshes) {
            Mesh& mesh = *level.Meshes[number];
            if (!mesh.Points)
                continue;
            const float x = mesh.Origin.X - eye.X, y = mesh.Origin.Y - eye.Y, z = mesh.Origin.Z - eye.Z;
            const float distance = std::sqrt(x * x + y * y + z * z);
            // (drawn between two distances of its middle. within the margin of them it is looked at; it hides other things only
            // where this eye point itself would draw it: a copy's near and thinned triangles lie on each other)
            if (distance > mesh.To + RangeMargin || distance < mesh.From - RangeMargin)
                continue;
            const bool exact = distance >= mesh.From && distance < mesh.To;
            const Vec &o = mesh.Origin, &e = mesh.Extent;
            Items.push_back({&mesh, number, 0, distance - mesh.Radius, exact && mesh.Hides, {o.X - e.X, o.Y - e.Y, o.Z - e.Z}, {o.X + e.X, o.Y + e.Y, o.Z + e.Z}});
        }
        std::sort(Items.begin(), Items.end(), [](const Item& a, const Item& b) { return a.Hides != b.Hides ? a.Hides : a.Near < b.Near; });
        uint32_t ids = 0;
        for (Item& item : Items) {
            item.First = ids;
            ids += item.Of->Triangles;
        }
        Seen.assign(ids, 0);
        const float place[3] = {eye.X, eye.Y, eye.Z};
        Pictures.Begin(place, 8.f);
        size_t i = 0;
        for (; i < Items.size() && Items[i].Hides; i++) {
            const Item& item = Items[i];
            if (i % 24 == 23)
                Pictures.Coarsen();
            if (!Pictures.Hidden(item.Low, item.High))
                EachOpenRun(item, [&](const uint32_t* corners, uint32_t count, uint32_t first) {
                    Pictures.Draw(item.Of->Places.data(), 12, item.Of->Points, corners, count, item.Of->Drops, first, Seen.data(), ids);
                });
        }
        Pictures.Coarsen();
        for (; i < Items.size(); i++) {
            const Item& item = Items[i];
            if (!Pictures.Hidden(item.Low, item.High))
                EachOpenRun(item, [&](const uint32_t* corners, uint32_t count, uint32_t first) {
                    Pictures.Test(item.Of->Places.data(), 12, item.Of->Points, corners, count, item.Of->Drops, first, Seen.data(), ids);
                });
        }
        // (a triangle under two texels can lie between the texels' middles, and the screen is finer than the pictures)
        for (const Item& item : Items)
            if (!Pictures.Hidden(item.Low, item.High))
                EachOpenRun(item, [&](const uint32_t* corners, uint32_t count, uint32_t first) {
                    Pictures.TestSmall(item.Of->Places.data(), corners, count, item.Of->Drops, first, Seen.data(), ids);
                });
        Pictures.Mark(Seen.data(), ids);
    }
    void Keep(Level& level, uint32_t done)
    {
        for (const Item& item : Items)
            for (uint32_t t = 0; t < item.Of->Triangles; t += 8) {
                uint8_t bits = 0;
                for (uint32_t k = 0; k < 8 && t + k < item.Of->Triangles; k++)
                    bits |= uint8_t(Seen[item.First + t + k] ? 1u << k : 0u);
                if (bits)
                    for (const uint32_t cell : level.CellsWith[done])
                        __atomic_fetch_or(&level.Cells[cell].Seen[item.Number][t / 8], bits, __ATOMIC_RELAXED);
            }
    }
    void SeeThings(const Level& level, const Batch& batch, std::vector<uint8_t>& sees)
    {
        for (const uint32_t number : batch.Things) {
            if (__atomic_load_n(&sees[number], __ATOMIC_RELAXED))
                continue;
            const Thing& thing = level.Things[number];
            // (a bit larger, so that a flat box is not lost in its own surface)
            const float ex = (thing.Extent.X + 1.f) * 1.1f, ey = (thing.Extent.Y + 1.f) * 1.1f, ez = (thing.Extent.Z + 1.f) * 1.1f;
            const float low[3] = {thing.Origin.X - ex, thing.Origin.Y - ey, thing.Origin.Z - ez}, high[3] = {thing.Origin.X + ex, thing.Origin.Y + ey, thing.Origin.Z + ez};
            if (thing.Radius >= 262144.f || !Pictures.Hidden(low, high))
                __atomic_store_n(&sees[number], uint8_t(1), __ATOMIC_RELAXED);
        }
    }
};

template <class F>
void OnThreads(size_t count, int threads, F&& each)
{
    std::atomic<size_t> next{0};
    std::vector<std::thread> made;
    for (int t = 0; t < threads; t++)
        made.emplace_back([&, t] {
            for (size_t i; (i = next.fetch_add(1)) < count;)
                each(i, t);
        });
    for (std::thread& thread : made)
        thread.join();
}

void FindBoxes(Mesh& mesh)
{
    // (some are known by name only)
    if (!mesh.Points || mesh.Corners.size() < size_t(mesh.Triangles) * 3)
        return;
    for (uint32_t first = 0; first < mesh.Triangles; first += BoxRun) {
        float low[3] = {3.0e38f, 3.0e38f, 3.0e38f}, high[3] = {-3.0e38f, -3.0e38f, -3.0e38f};
        for (uint32_t i = first * 3; i < std::min(first + BoxRun, mesh.Triangles) * 3; i++)
            if (mesh.Corners[i] < mesh.Points)
                for (uint32_t a = 0; a < 3; a++) {
                    const float value = mesh.Places[size_t(mesh.Corners[i]) * 3 + a];
                    low[a] = std::min(low[a], value);
                    high[a] = std::max(high[a], value);
                }
        mesh.Boxes.insert(mesh.Boxes.end(), low, low + 3);
        mesh.Boxes.insert(mesh.Boxes.end(), high, high + 3);
    }
}

// a number for each edge. corners at one place are one corner: at a seam and a hard edge each side has vertices of its own, and
// there the next side of a thing comes into view first
void FindEdges(Mesh& mesh)
{
    std::unordered_map<uint64_t, uint32_t> places, edges;
    std::vector<uint32_t> corners(mesh.Points);
    for (uint32_t v = 0; v < mesh.Points; v++) {
        uint32_t bits[3];
        std::memcpy(bits, &mesh.Places[size_t(v) * 3], 12);
        uint64_t hash = 0xcbf29ce484222325ull;
        for (const uint32_t part : bits)
            hash = (hash ^ (part == 0x80000000u ? 0u : part)) * 0x100000001b3ull;
        corners[v] = places.try_emplace(hash, v).first->second;
    }
    mesh.Edges.resize(mesh.Corners.size());
    for (uint32_t i = 0; i < mesh.Corners.size(); i++) {
        const uint64_t a = corners[mesh.Corners[i]], b = corners[mesh.Corners[i / 3 * 3 + (i + 1) % 3]];
        mesh.Edges[i] = edges.try_emplace(a < b ? a << 32 | b : b << 32 | a, uint32_t(edges.size())).first->second;
    }
    mesh.EdgeCount = uint32_t(edges.size());
}
// the seen triangles, those that share an edge with one, and theirs again (RINGS): a guard against slivers, cracks and eyes
// between the eye points
void Spread(const Mesh& mesh, uint32_t number, Cell& cell)
{
    static const int rings = Setting("RINGS", 2);
    const std::vector<uint8_t>& seen = cell.Seen[number];
    std::vector<uint8_t>& kept = cell.Kept[number];
    kept = seen;
    std::vector<uint8_t> met(mesh.EdgeCount, 0);
    uint32_t count = 0;
    for (int ring = 0; ring < rings; ring++) {
        for (uint32_t t = 0; t < mesh.Triangles; t++)
            if (kept[t / 8] >> (t % 8) & 1)
                for (uint32_t k = 0; k < 3; k++)
                    met[mesh.Edges[size_t(t) * 3 + k]] = 1;
        for (uint32_t t = 0; t < mesh.Triangles; t++) {
            const uint32_t* const e = &mesh.Edges[size_t(t) * 3];
            if (met[e[0]] || met[e[1]] || met[e[2]])
                kept[t / 8] |= uint8_t(1u << (t % 8));
        }
    }
    for (size_t i = 0; i < cell.Close[number].size(); i++)
        kept[i] |= cell.Close[number][i];
    for (uint32_t t = 0; t < mesh.Triangles; t++)
        count += kept[t / 8] >> (t % 8) & 1;
    // (a copy that is never seen keeps one triangle: a list is never empty)
    if (!count && mesh.Triangles) {
        kept[0] |= 1;
        count = 1;
    }
    cell.KeptCount[number] = count;
}
void SpreadAll(Level& level, int threads)
{
    OnThreads(level.Cells.size() * level.Meshes.size(), threads, [&](size_t i, int) {
        const size_t mesh = i % level.Meshes.size();
        if (level.Meshes[mesh]->Points)
            Spread(*level.Meshes[mesh], uint32_t(mesh), level.Cells[i / level.Meshes.size()]);
    });
}
// a hole of many texels is one close to the eye, and the eye points can miss what lies there: a triangle within CLOSE of a cell's
// nodes stays when any place round the node looks at its front
void FindClose(Level& level, int threads)
{
    const float reach = float(Setting("CLOSE", 700));
    if (reach <= 0.f)
        return;
    std::atomic<uint64_t> found{0};
    OnThreads(level.Cells.size(), threads, [&](size_t c, int) {
        Cell& cell = level.Cells[c];
        uint64_t mine = 0;
        for (size_t m = 0; m < level.Meshes.size(); m++) {
            const Mesh& mesh = *level.Meshes[m];
            if (!mesh.Points)
                continue;
            for (const Vec& core : cell.Core) {
                const float node[3] = {core.X, core.Y, core.Z + 100.f}, origin[3] = {mesh.Origin.X, mesh.Origin.Y, mesh.Origin.Z}, extent[3] = {mesh.Extent.X, mesh.Extent.Y, mesh.Extent.Z};
                // (the camera's places round a node: as far as its boom, from the knees to well over the head)
                constexpr float round[3] = {200.f, 200.f, 80.f};
                float away = 0.f, middle = 0.f;
                for (int k = 0; k < 3; k++) {
                    const float gap = std::max(std::fabs(origin[k] - node[k]) - extent[k], 0.f), to = origin[k] - node[k];
                    away += gap * gap;
                    middle += to * to;
                }
                middle = std::sqrt(middle);
                if (away > reach * reach || middle > mesh.To + RangeMargin || middle < mesh.From - RangeMargin)
                    continue;
                for (uint32_t t = 0; t < mesh.Triangles; t++) {
                    std::vector<uint8_t>& close = cell.Close[m];
                    if (!close.empty() && close[t / 8] >> (t % 8) & 1)
                        continue;
                    const float* p[3];
                    for (uint32_t k = 0; k < 3; k++)
                        p[k] = &mesh.Places[size_t(mesh.Corners[size_t(t) * 3 + k]) * 3];
                    float distance = 0.f, a[3], b[3];
                    for (int k = 0; k < 3; k++) {
                        const float low = std::min({p[0][k], p[1][k], p[2][k]}), high = std::max({p[0][k], p[1][k], p[2][k]});
                        const float gap = std::max({low - node[k], node[k] - high, 0.f});
                        distance += gap * gap;
                        a[k] = p[1][k] - p[0][k];
                        b[k] = p[2][k] - p[0][k];
                    }
                    if (distance > reach * reach)
                        continue;
                    if (mesh.Drops) {
                        const float normal[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
                        float turned = 0.f, most = 0.f;
                        for (int k = 0; k < 3; k++) {
                            turned += normal[k] * (p[0][k] - node[k]);
                            most += std::fabs(normal[k]) * round[k];
                        }
                        if (turned * float(mesh.Drops) + most <= 0.f)
                            continue;
                    }
                    close.resize((mesh.Triangles + 7) / 8, 0);
                    close[t / 8] |= uint8_t(1u << (t % 8));
                    mine++;
                }
            }
        }
        found += mine;
    });
    std::printf("  close to the nodes: %.0f triangles a cell stay, seen or not\n", double(found.load()) / double(std::max<size_t>(level.Cells.size(), 1)));
}
bool HasList(const Mesh& mesh, uint32_t kept, uint32_t least)
{
    return mesh.Points && mesh.Triangles && uint64_t(mesh.Triangles - kept) * 100 >= uint64_t(mesh.Triangles) * least;
}

// a node lies in the cell of the nearest leader, and nodes far from every leader lead cells of their own. the nodes within a
// margin of a cell's are its members: the game asks all nodes within 400 of the camera, and its nearest one is up to 300 off
void MakeCells(Level& level)
{
    const float reach = float(Setting("CELL", 700)), margin = float(Setting("MARGIN", 700));
    const auto squared = [](const Vec& a, const Vec& b) { return (a.X - b.X) * (a.X - b.X) + (a.Y - b.Y) * (a.Y - b.Y) + (a.Z - b.Z) * (a.Z - b.Z); };
    std::vector<Vec> leaders;
    for (const Vec& place : level.Places)
        if (std::none_of(leaders.begin(), leaders.end(), [&](const Vec& leader) { return squared(leader, place) < reach * reach; }))
            leaders.push_back(place);
    level.Cells.resize(leaders.size());
    for (const Vec& place : level.Places) {
        size_t best = 0;
        for (size_t i = 1; i < leaders.size(); i++)
            if (squared(leaders[i], place) < squared(leaders[best], place))
                best = i;
        level.CellOf.push_back(uint32_t(best));
        level.Cells[best].Core.push_back(place);
    }
    level.CellsWith.resize(level.Places.size());
    for (size_t c = 0; c < level.Cells.size(); c++) {
        Cell& cell = level.Cells[c];
        cell.Members.assign((level.Places.size() + 7) / 8, 0);
        for (uint32_t n = 0; n < level.Places.size(); n++)
            if (std::any_of(cell.Core.begin(), cell.Core.end(), [&](const Vec& core) { return squared(core, level.Places[n]) <= margin * margin; })) {
                SetBit(cell.Members, n);
                level.CellsWith[n].push_back(uint32_t(c));
            }
        for (const auto& mesh : level.Meshes)
            cell.Seen.emplace_back((mesh->Triangles + 7) / 8, 0);
        cell.Kept.resize(level.Meshes.size());
        cell.KeptCount.assign(level.Meshes.size(), 0);
        cell.Close.resize(level.Meshes.size());
    }
}

// a cutscene's camera flies where no path node is: its places far from every node get nodes of their own, one for all within
// CameraReach, with the pictures of every state the nearest path node was drawn in
constexpr float CameraReach = 130.f;
void AddCameraNodes(Level& level, const std::vector<Vec>& cameras)
{
    const auto squared = [](const Vec& a, const Vec& b) { return (a.X - b.X) * (a.X - b.X) + (a.Y - b.Y) * (a.Y - b.Y) + (a.Z - b.Z) * (a.Z - b.Z); };
    const size_t paths = level.Places.size(), units = level.Units.size();
    for (const Vec& eye : cameras) {
        uint32_t best = 0;
        for (uint32_t n = 1; n < paths; n++)
            if (squared(level.Places[n], eye) < squared(level.Places[best], eye))
                best = n;
        if (!paths || squared(level.Places[best], eye) <= 900.f * 900.f)
            continue;
        size_t own = paths;
        while (own < level.Places.size() && squared(level.Places[own], eye) > CameraReach * CameraReach)
            own++;
        if (own < level.Places.size()) {
            level.Cameras[uint32_t(own)].push_back(eye);
            continue;
        }
        const uint32_t number = uint32_t(level.Done.size());
        if (!level.Done.try_emplace(NodeKey(eye), number).second)
            continue;
        level.Nodes[NodeKey(eye)] = NodeKey(eye);
        level.Places.push_back(eye);
        level.Cameras[number].push_back(eye);
        for (size_t u = 0; u < units; u++)
            if (level.Units[u].Done == best) {
                const uint32_t batch = level.Units[u].Batch;
                level.Units.push_back({batch, number, eye});
                for (const uint32_t m : level.Batches[batch].Meshes)
                    SetBit(level.Meshes[m]->Nodes, number);
                for (const uint32_t t : level.Batches[batch].Things)
                    SetBit(level.Things[t].Nodes, number);
            }
    }
}

float Random(uint32_t& state)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return float(state >> 8) / 16777216.f;
}

bool Bake(uint32_t map, const std::vector<std::string>& files, const std::string& folder)
{
    Level level;
    for (const std::string& name : files) {
        std::FILE* const file = std::fopen(name.c_str(), "rb");
        if (!file)
            return false;
        std::vector<uint8_t> data;
        std::fseek(file, 0, SEEK_END);
        data.resize(size_t(std::ftell(file)));
        std::rewind(file);
        const bool whole = std::fread(data.data(), 1, data.size(), file) == data.size();
        std::fclose(file);
        if (!whole || !Read(level, data, name))
            return false;
    }
    const int threads = Setting("THREADS", 8), checks = Setting("CHECKS", 2);
    const uint32_t least = uint32_t(Setting("LEAST", 20)), side = uint32_t(Setting("SIZE", 256));
    if (const size_t most = size_t(Setting("MOST", 0)); most && level.Units.size() > most)
        level.Units.resize(most);
    uint64_t triangles = 0;
    for (const auto& mesh : level.Meshes)
        triangles += mesh->Triangles;
    std::printf("%08x: %zu nodes, %zu with pictures, in %zu states over %zu batches; %zu meshes with %llu triangles, %zu things\n", map, level.Nodes.size(), level.Done.size(),
                level.Units.size(), level.Batches.size(), level.Meshes.size(), static_cast<unsigned long long>(triangles), level.Things.size());
    const bool worldWhole = IsWhole(level, map);
    std::fflush(stdout);
    if (!worldWhole || std::getenv("CHECK_ONLY"))
        return worldWhole;
    std::vector<Vec> cameras;
    if (const char* const folderOfEyes = std::getenv("EYES")) {
        char path[1024];
        std::snprintf(path, sizeof(path), "%s/%08x.txt", folderOfEyes, map);
        if (std::FILE* const file = std::fopen(path, "r")) {
            Vec eye;
            while (std::fscanf(file, "%f %f %f", &eye.X, &eye.Y, &eye.Z) == 3)
                cameras.push_back(eye);
            std::fclose(file);
        }
    }
    AddCameraNodes(level, cameras);
    MakeCells(level);
    std::printf("  %zu cells, %zu nodes for cutscene cameras\n", level.Cells.size(), level.Cameras.size());
    OnThreads(level.Meshes.size(), Setting("THREADS", 8), [&](size_t i, int) {
        FindEdges(*level.Meshes[i]);
        FindBoxes(*level.Meshes[i]);
    });
    FindClose(level, threads);
    level.Sees.assign(level.Done.size(), std::vector<uint8_t>(level.Things.size(), 0));
    std::vector<std::unique_ptr<Work>> works;
    for (int t = 0; t < threads; t++)
        works.push_back(std::make_unique<Work>(side));
    const auto start = std::chrono::steady_clock::now();
    const auto seconds = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
    std::atomic<uint64_t> eyes{0};
    std::vector<std::array<float, 8>> free(level.Units.size());

    // the eye points of a node: the camera's pivot, lower behind cover and higher, and eight ways out as far as the camera's
    // boom reaches and on to where the next node takes over, each up to a wall
    OnThreads(level.Units.size(), threads, [&](size_t i, int t) {
        Work& w = *works[size_t(t)];
        const Unit& unit = level.Units[i];
        const Batch& batch = level.Batches[unit.Batch];
        std::vector<uint8_t>& sees = level.Sees[unit.Done];
        const auto look = [&](const Vec& eye) {
            w.Draw(level, batch, eye);
            w.Keep(level, unit.Done);
            w.SeeThings(level, batch, sees);
            eyes++;
        };
        const Vec& p = unit.Place;
        if (const auto own = level.Cameras.find(unit.Done); own != level.Cameras.end()) {
            for (const Vec& c : own->second)
                for (const Vec& off : {Vec{0.f, 0.f, 0.f}, Vec{48.f, 0.f, 0.f}, Vec{-48.f, 0.f, 0.f}, Vec{0.f, 48.f, 0.f}, Vec{0.f, -48.f, 0.f}, Vec{0.f, 0.f, 48.f}, Vec{0.f, 0.f, -48.f}})
                    look({c.X + off.X, c.Y + off.Y, c.Z + off.Z});
            free[i].fill(0.f);
            return;
        }
        look({p.X, p.Y, p.Z + 40.f});
        // (up to a ceiling: above it the whole level would be in sight)
        const float up[3] = {1.f, 1.f, 400.f};
        const float head = std::min(w.Pictures.Distance(up) - WallGap, 120.f);
        if (head >= 90.f)
            look({p.X, p.Y, p.Z + 40.f + head});
        const float pivot = std::clamp(head, 0.f, 60.f);
        look({p.X, p.Y, p.Z + 40.f + pivot});
        for (uint32_t way = 0; way < 8; way++) {
            const float angle = float(way) * 0.78539816f;
            const float direction[3] = {std::cos(angle) * 400.f, std::sin(angle) * 400.f, 1.f};
            free[i][way] = std::min(w.Pictures.Distance(direction) - WallGap, 400.f);
        }
        for (uint32_t way = 0; way < 8; way++) {
            const float angle = float(way) * 0.78539816f, open = free[i][way];
            const auto out = [&](float far) { look({p.X + std::cos(angle) * far, p.Y + std::sin(angle) * far, p.Z + 40.f + pivot}); };
            if (open >= LeastOut)
                out(std::min(open, 170.f));
            if (open >= 270.f && way % 2 == 0)
                out(std::min(open, 330.f));
        }
        if (i % 200 == 199) {
            std::printf("  %zu of %zu, %.0f s\n", i + 1, level.Units.size(), seconds());
            std::fflush(stdout);
        }
    });
    std::printf("  %llu eye points in %.0f s\n", static_cast<unsigned long long>(eyes.load()), seconds());

    // the places where the camera was in a player's hands: what they see and the eye points did not is counted, then put in
    if (!cameras.empty()) {
        // (seen from the nearest node, in every state of the world that node was drawn in)
        std::vector<std::pair<uint32_t, uint32_t>> jobs;
        uint32_t far = 0;
        for (uint32_t c = 0; c < cameras.size(); c++) {
            uint32_t best = 0;
            float nearest = 1.e30f;
            for (uint32_t n = 0; n < level.Places.size(); n++) {
                const float dx = level.Places[n].X - cameras[c].X, dy = level.Places[n].Y - cameras[c].Y, dz = level.Places[n].Z - cameras[c].Z;
                if (const float distance = dx * dx + dy * dy + dz * dz; distance < nearest) {
                    nearest = distance;
                    best = n;
                }
            }
            if (nearest > 900.f * 900.f) {
                far++;
                continue;
            }
            for (uint32_t u = 0; u < level.Units.size(); u++)
                if (level.Units[u].Done == best)
                    jobs.push_back({c, u});
        }
        SpreadAll(level, threads);
        std::atomic<uint64_t> met{0}, leftOut{0}, holes{0}, large{0}, thingsLeft{0};
        OnThreads(jobs.size(), threads, [&](size_t i, int t) {
            Work& w = *works[size_t(t)];
            const Unit& unit = level.Units[jobs[i].second];
            const Batch& batch = level.Batches[unit.Batch];
            const Cell& cell = level.Cells[level.CellOf[unit.Done]];
            const Vec& eye = cameras[jobs[i].first];
            w.Draw(level, batch, eye);
            uint64_t mine = 0, missing = 0, shown = 0;
            std::vector<uint8_t> gone;
            for (const Work::Item& item : w.Items) {
                if (!HasList(*item.Of, cell.KeptCount[item.Number], least))
                    continue;
                for (uint32_t k = 0; k < item.Of->Triangles; k++) {
                    if (!w.Seen[item.First + k])
                        continue;
                    mine++;
                    if (cell.Kept[item.Number][k / 8] >> (k % 8) & 1)
                        continue;
                    missing++;
                    gone.resize(w.Seen.size(), 0);
                    gone[item.First + k] = 1;
                }
            }
            if (missing)
                for (const uint32_t id : w.Pictures.Ids())
                    shown += id && gone[id - 1];
            met += mine;
            leftOut += missing;
            holes += missing != 0;
            large += shown >= 8;
            w.Keep(level, unit.Done);
            std::vector<uint8_t>& sees = level.Sees[unit.Done];
            for (const uint32_t number : batch.Things) {
                const Thing& thing = level.Things[number];
                const float low[3] = {thing.Origin.X - thing.Extent.X, thing.Origin.Y - thing.Extent.Y, thing.Origin.Z - thing.Extent.Z};
                const float high[3] = {thing.Origin.X + thing.Extent.X, thing.Origin.Y + thing.Extent.Y, thing.Origin.Z + thing.Extent.Z};
                thingsLeft += !sees[number] && !w.Pictures.Hidden(low, high);
            }
            w.SeeThings(level, batch, sees);
        });
        std::printf("  hardware: %zu camera places (%u far from every node), %zu pictures: %llu triangles of listed copies met, %llu left out (in %llu pictures, 8 texels or more in %llu), %llu things not known; "
                    "put in, %.0f s\n",
                    cameras.size(), far, jobs.size(), static_cast<unsigned long long>(met.load()), static_cast<unsigned long long>(leftOut.load()), static_cast<unsigned long long>(holes.load()),
                    static_cast<unsigned long long>(large.load()), static_cast<unsigned long long>(thingsLeft.load()), seconds());
        std::fflush(stdout);
    }

    // the proof: pictures from places between the eye points, where a camera may be as well. what they show and a list leaves
    // out would be a hole on the screen. it is counted and put in, the next two rounds look closer round the nodes that had
    // one, and the ones after look all over, until one meets no large hole (ROUNDS at the most)
    std::vector<size_t> every(level.Units.size()), looked;
    for (size_t i = 0; i < every.size(); i++)
        every[i] = i;
    looked = every;
    const int rounds = checks ? std::max(Setting("ROUNDS", 4), 4) : 0;
    for (int round = 0; round < rounds && !looked.empty(); round++) {
        SpreadAll(level, threads);
        const size_t places = looked.size() * (round == 0 ? size_t(checks) : round < 3 ? 8 : rounds > 4 ? 4 : 1);
        std::vector<uint8_t> hadHole(level.Units.size(), 0);
        std::atomic<uint64_t> met{0}, leftOut{0}, holes{0}, thingsMet{0}, thingsLeft{0}, texels{0}, large{0};
        std::mutex worstLock;
        std::string worst;
        uint64_t worstShown = 0;
        OnThreads(places, threads, [&](size_t i, int t) {
            Work& w = *works[size_t(t)];
            const size_t at = looked[i % looked.size()];
            const Unit& unit = level.Units[at];
            uint32_t state = uint32_t(i * 2654435761u + 77u + uint32_t(round) * 40503u) | 1;
            for (int skip = 0; skip < 4; skip++)
                Random(state);
            const uint32_t way = uint32_t(Random(state) * 8.f) & 7;
            const float angle = (float(way) + Random(state) * 0.4f - 0.2f) * 0.78539816f, far = std::max(free[at][way], 0.f) * Random(state);
            const Vec from = {unit.Place.X, unit.Place.Y, unit.Place.Z + 40.f};
            Vec eye = {from.X + std::cos(angle) * far, from.Y + std::sin(angle) * far, from.Z + Random(state) * 60.f};
            const auto own = level.Cameras.find(unit.Done);
            if (own != level.Cameras.end()) {
                const Vec& c = own->second[size_t(Random(state) * float(own->second.size())) % own->second.size()];
                eye = {c.X + Random(state) * 128.f - 64.f, c.Y + Random(state) * 128.f - 64.f, c.Z + Random(state) * 128.f - 64.f};
            }
            const Cell& cell = level.Cells[level.CellOf[unit.Done]];
            const Batch& batch = level.Batches[unit.Batch];
            // (never through a wall or a ceiling: up to what the node itself sees that way)
            const float to[3] = {eye.X - from.X, eye.Y - from.Y, eye.Z - from.Z};
            const float length = std::sqrt(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
            if (length > 1.f && own == level.Cameras.end()) {
                w.Draw(level, batch, from);
                const float part = std::clamp((w.Pictures.Distance(to) - WallGap) / length, 0.f, 1.f);
                eye = {from.X + to[0] * part, from.Y + to[1] * part, from.Z + to[2] * part};
            }
            w.Draw(level, batch, eye);
            uint64_t mine = 0, missing = 0;
            std::vector<uint8_t> gone;
            for (const Work::Item& item : w.Items) {
                if (!HasList(*item.Of, cell.KeptCount[item.Number], least))
                    continue;
                for (uint32_t k = 0; k < item.Of->Triangles; k++)
                    if (w.Seen[item.First + k]) {
                        mine++;
                        if (cell.Kept[item.Number][k / 8] >> (k % 8) & 1)
                            continue;
                        missing++;
                        gone.resize(w.Seen.size(), 0);
                        gone[item.First + k] = 1;
                    }
            }
            met += mine;
            leftOut += missing;
            holes += missing != 0;
            if (missing) {
                hadHole[at] = 1;
                uint64_t shown = 0;
                for (const uint32_t id : w.Pictures.Ids())
                    shown += id && gone[id - 1];
                texels += shown;
                large += shown >= 8;
                const std::lock_guard<std::mutex> guard(worstLock);
                if (shown > worstShown) {
                    worstShown = shown;
                    std::unordered_map<const Mesh*, uint32_t> parts;
                    for (const uint32_t id : w.Pictures.Ids())
                        if (id && gone[id - 1])
                            for (const Work::Item& item : w.Items)
                                if (id - 1 >= item.First && id - 1 < item.First + item.Of->Triangles) {
                                    parts[item.Of]++;
                                    break;
                                }
                    const auto most = std::max_element(parts.begin(), parts.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
                    const Mesh& of = *most->first;
                    char text[400];
                    std::snprintf(text, sizeof(text),
                                  "    largest: %llu texels at %.0f %.0f %.0f, node at %.0f %.0f %.0f; %u of them by a copy with %u triangles at %.0f %.0f %.0f, extent %.0f %.0f %.0f, "
                                  "drawn from %.0f to %.0f",
                                  static_cast<unsigned long long>(shown), eye.X, eye.Y, eye.Z, unit.Place.X, unit.Place.Y, unit.Place.Z, most->second, of.Triangles, of.Origin.X,
                                  of.Origin.Y, of.Origin.Z, of.Extent.X, of.Extent.Y, of.Extent.Z, double(of.From), double(of.To));
                    worst = text;
                }
            }
            w.Keep(level, unit.Done);
            // (things: far ones only, as the game hides them)
            for (const uint32_t number : batch.Things) {
                const Thing& thing = level.Things[number];
                const float dx = thing.Origin.X - eye.X, dy = thing.Origin.Y - eye.Y, dz = thing.Origin.Z - eye.Z, reach = thing.Radius + 600.f;
                if (dx * dx + dy * dy + dz * dz < reach * reach || thing.Extent.Z * 6.f < std::max(thing.Extent.X, thing.Extent.Y))
                    continue;
                const float low[3] = {thing.Origin.X - thing.Extent.X, thing.Origin.Y - thing.Extent.Y, thing.Origin.Z - thing.Extent.Z};
                const float high[3] = {thing.Origin.X + thing.Extent.X, thing.Origin.Y + thing.Extent.Y, thing.Origin.Z + thing.Extent.Z};
                if (w.Pictures.Hidden(low, high))
                    continue;
                thingsMet++;
                thingsLeft += !level.Sees[unit.Done][number];
            }
            w.SeeThings(level, batch, level.Sees[unit.Done]);
        });
        std::printf("  check %d, %zu places: %llu triangles of listed copies met, %llu LEFT OUT (in %llu places, %llu texels in all, 8 or more in %llu places); %llu far things in sight, %llu not known to the node; %.0f s\n",
                    round + 1, places, static_cast<unsigned long long>(met.load()), static_cast<unsigned long long>(leftOut.load()), static_cast<unsigned long long>(holes.load()),
                    static_cast<unsigned long long>(texels.load()), static_cast<unsigned long long>(large.load()), static_cast<unsigned long long>(thingsMet.load()),
                    static_cast<unsigned long long>(thingsLeft.load()), seconds());
        if (!worst.empty())
            std::printf("%s\n", worst.c_str());
        std::fflush(stdout);
        if (round >= 3 && !large)
            break;
        if (round >= 2) {
            // (all over once more, and sixteen times as close where there was a hole)
            looked = every;
            for (size_t u = 0; u < hadHole.size(); u++)
                if (hadHole[u])
                    looked.insert(looked.end(), 16, u);
            continue;
        }
        looked.clear();
        for (size_t u = 0; u < hadHole.size(); u++)
            if (hadHole[u])
                looked.push_back(u);
        if (looked.empty() && round < 2) {
            looked = every;
            round = 2;
        }
    }
    SpreadAll(level, threads);

    // ---- the file (FLevelBakeHead in UnBakeTour.h)
    const uint32_t setBytes = uint32_t(level.Done.size() + 7) / 8;
    std::map<std::vector<uint8_t>, uint32_t> sets;
    std::vector<uint8_t> setBits;
    const auto setOf = [&](std::vector<uint8_t> bits) {
        bits.resize(setBytes, 0);
        const auto made = sets.try_emplace(bits, uint32_t(sets.size()));
        if (made.second)
            setBits.insert(setBits.end(), bits.begin(), bits.end());
        return made.first->second;
    };
    struct FileNode {
        uint64_t Key;
        uint32_t Done, Camera;
    };
    struct FileDone {
        uint32_t At, Bytes, Cell, Unused;
    };
    struct FileThing {
        uint32_t Key, Set;
    };
    struct FileCopy {
        uint64_t Key;
        uint32_t Triangles, Set, IndexSum, Place;
    };
    struct FileCell {
        uint32_t Page, Bytes, Parts, Set;
    };
    struct FilePart {
        uint32_t Copy, Kept, At, Same;
    };
    std::vector<FileNode> nodes;
    for (const auto& node : level.Nodes)
        if (const auto done = level.Done.find(node.second); done != level.Done.end())
            nodes.push_back({node.first, done->second, level.Cameras.count(done->second) ? 1u : 0u});
    std::vector<uint32_t> order(level.Things.size()), number(level.Things.size());
    for (uint32_t i = 0; i < order.size(); i++)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return level.Things[a].Key < level.Things[b].Key; });
    std::vector<FileThing> things;
    for (uint32_t i = 0; i < order.size(); i++) {
        number[order[i]] = i;
        things.push_back({level.Things[order[i]].Key, setOf(level.Things[order[i]].Nodes)});
    }
    std::vector<FileDone> done;
    std::vector<uint8_t> seen;
    uint64_t seenThings = 0;
    for (const std::vector<uint8_t>& sees : level.Sees) {
        const uint32_t at = uint32_t(seen.size());
        uint32_t last = 0;
        for (uint32_t i = 0; i < order.size(); i++) {
            if (!sees[order[i]])
                continue;
            seenThings++;
            uint32_t step = i - last;
            last = i;
            for (; step >= 0x80; step >>= 7)
                seen.push_back(uint8_t(step | 0x80));
            seen.push_back(uint8_t(step));
        }
        done.push_back({at, uint32_t(seen.size()) - at, level.CellOf[done.size()], 0});
    }
    // (a copy is in the file when some cell leaves enough of it out)
    std::vector<uint32_t> listed;
    for (uint32_t m = 0; m < level.Meshes.size(); m++)
        if (std::any_of(level.Cells.begin(), level.Cells.end(), [&](const Cell& cell) { return HasList(*level.Meshes[m], cell.KeptCount[m], least); }))
            listed.push_back(m);
    std::sort(listed.begin(), listed.end(), [&](uint32_t a, uint32_t b) { return level.Meshes[a]->Key < level.Meshes[b]->Key; });
    std::vector<FileCopy> copies;
    for (const uint32_t m : listed)
        copies.push_back({level.Meshes[m]->Key, level.Meshes[m]->Triangles, setOf(level.Meshes[m]->Nodes), level.Meshes[m]->IndexSum, level.Meshes[m]->Place});
    std::vector<FileCell> cells;
    std::vector<uint8_t> pages; // the cells' one after the other, their places counted from the end of what stays in memory
    size_t numParts = 0;
    std::map<std::vector<uint8_t>, uint32_t> same;
    // (what a cell's own nodes have in the world, and what stays of it)
    double shares = 0.;
    for (const Cell& cell : level.Cells) {
        std::vector<FilePart> parts;
        std::vector<uint8_t> unseen((listed.size() + 7) / 8, 0), bits;
        std::map<uint32_t, uint32_t> here; // bits already in this page
        uint64_t there = 0, stay = 0;
        for (uint32_t m = 0; m < level.Meshes.size(); m++) {
            bool known = false;
            for (size_t b = 0; b < level.Meshes[m]->Nodes.size() && !known; b++)
                known = level.Meshes[m]->Nodes[b] & cell.Members[b];
            if (!known)
                continue;
            there += level.Meshes[m]->Triangles;
            stay += HasList(*level.Meshes[m], cell.KeptCount[m], least) ? cell.KeptCount[m] : level.Meshes[m]->Triangles;
        }
        shares += double(stay) / double(std::max<uint64_t>(there, 1));
        for (uint32_t i = 0; i < listed.size(); i++) {
            const uint32_t m = listed[i];
            if (!HasList(*level.Meshes[m], cell.KeptCount[m], least))
                continue;
            if (std::none_of(cell.Seen[m].begin(), cell.Seen[m].end(), [](uint8_t b) { return b != 0; })) {
                unseen[i / 8] |= uint8_t(1u << (i % 8));
                continue;
            }
            const uint32_t which = same.try_emplace(cell.Kept[m], uint32_t(same.size())).first->second;
            const auto made = here.try_emplace(which, uint32_t(bits.size()));
            if (made.second)
                bits.insert(bits.end(), cell.Kept[m].begin(), cell.Kept[m].end());
            parts.push_back({i, cell.KeptCount[m], made.first->second, which});
        }
        unseen.resize((unseen.size() + 7) & ~size_t(7), 0);
        const uint32_t before = uint32_t(unseen.size() + parts.size() * sizeof(FilePart)), page = uint32_t(pages.size());
        for (FilePart& part : parts)
            part.At += before;
        pages.insert(pages.end(), unseen.begin(), unseen.end());
        pages.insert(pages.end(), reinterpret_cast<const uint8_t*>(parts.data()), reinterpret_cast<const uint8_t*>(parts.data() + parts.size()));
        pages.insert(pages.end(), bits.begin(), bits.end());
        cells.push_back({page, uint32_t(pages.size()) - page, uint32_t(parts.size()), setOf(cell.Members)});
        pages.resize((pages.size() + 7) & ~size_t(7), 0);
        numParts += parts.size();
    }
    const auto whole = [](size_t bytes) { return uint32_t((bytes + 7) & ~size_t(7)); };
    uint32_t largest = 0;
    const uint32_t resident = whole(48) + whole(nodes.size() * sizeof(FileNode)) + whole(done.size() * sizeof(FileDone)) + whole(setBits.size()) + whole(things.size() * sizeof(FileThing))
        + whole(copies.size() * sizeof(FileCopy)) + whole(cells.size() * sizeof(FileCell)) + whole(seen.size());
    for (FileCell& cell : cells) {
        cell.Page += resident;
        largest = std::max(largest, cell.Bytes);
    }
    const uint32_t head[12] = {0x3142564c, 4, uint32_t(nodes.size()), uint32_t(done.size()), uint32_t(sets.size()), setBytes, uint32_t(things.size()), uint32_t(copies.size()),
                               uint32_t(cells.size()), uint32_t(seen.size()), resident, largest};
    std::vector<uint8_t> out;
    const auto put = [&](const void* data, size_t size) {
        out.insert(out.end(), static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + size);
        out.resize((out.size() + 7) & ~size_t(7), 0);
    };
    put(head, sizeof(head));
    put(nodes.data(), nodes.size() * sizeof(FileNode));
    put(done.data(), done.size() * sizeof(FileDone));
    put(setBits.data(), setBits.size());
    put(things.data(), things.size() * sizeof(FileThing));
    put(copies.data(), copies.size() * sizeof(FileCopy));
    put(cells.data(), cells.size() * sizeof(FileCell));
    put(seen.data(), seen.size());
    put(pages.data(), pages.size());
    char name[64];
    std::snprintf(name, sizeof(name), "/bake-%08x.bin", map);
    std::FILE* const file = std::fopen((folder + name).c_str(), "wb");
    if (!file || std::fwrite(out.data(), 1, out.size(), file) != out.size())
        return false;
    std::fclose(file);
    std::printf("  %zu of %zu copies have lists, %zu parts in %zu cells; from a cell %.0f%% of the triangles in the world stay; a node sees %.0f of %zu things; %zu sets of nodes; %zu KB, %.0f s\n",
                copies.size(), level.Meshes.size(), numParts, cells.size(), 100. * shares / double(std::max<size_t>(level.Cells.size(), 1)),
                double(seenThings) / double(std::max<size_t>(level.Sees.size(), 1)), things.size(), sets.size(), out.size() / 1024, seconds());
    std::fflush(stdout);
    return true;
}

}

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::puts("level_bake <out folder> <geo-*.bin>...");
        return 1;
    }
    std::map<uint32_t, std::vector<std::string>> maps;
    for (int i = 2; i < argc; i++) {
        uint32_t head[4] = {};
        if (std::FILE* const file = std::fopen(argv[i], "rb")) {
            if (std::fread(head, sizeof(head), 1, file) != 1)
                head[0] = 0;
            std::fclose(file);
        }
        if (head[0] != 0x314f4547 || head[1] != 1) {
            std::printf("%s is not a tour's file\n", argv[i]);
            return 1;
        }
        maps[head[2]].push_back(argv[i]);
    }
    for (const auto& map : maps)
        if (!Bake(map.first, map.second, argv[1])) {
            std::printf("%08x FAILED\n", map.first);
            return 1;
        }
    return 0;
}
