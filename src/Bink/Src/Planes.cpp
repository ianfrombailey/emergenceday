#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "BinkBundles.h"
#include "BinkDecode.h"
#include "BinkTables.h"
#include "PortThread.h"
#include "RadMemory.h"
#include "PortStages.h"
#include "BinkXdk.h"

namespace
{
u32 ReadWord(const u8* data)
{
    u32 word;
    std::memcpy(&word, data, sizeof(word));
    return word;
}

void CopyBlock(u8* dest, const u8* source, size_t destPitch, size_t sourcePitch)
{
    for (int y = 0; y < 8; ++y)
        std::memcpy(dest + y * destPitch, source + y * sourcePitch, 8);
}

// every pixel four times
void CopyBlockScaled(u8* dest, const u8* pixels, size_t pitch)
{
    for (int y = 0; y < 8; ++y)
    {
        u8* row = dest + 2 * y * pitch;
        for (int x = 0; x < 8; ++x)
            row[2 * x] = row[2 * x + 1] = pixels[y * 8 + x];
        std::memcpy(row + pitch, row, 16);
    }
}

enum BLOCKTYPE : u8
{
    BLOCK_SKIP = 0,
    BLOCK_SCALED = 1,
    BLOCK_MOTION = 2,
    BLOCK_RUN = 3,
    BLOCK_RESIDUE = 4,
    BLOCK_INTRA = 5,
    BLOCK_FILL = 6,
    BLOCK_INTER = 7,
    BLOCK_PATTERN = 8,
    BLOCK_RAW = 9,
};

enum COMMAND : u8
{
    COMMAND_COPY,           // the previous frame's block at the offset
    COMMAND_PIXELS,         // 64 pixels
    COMMAND_FILL,           // one color (Pixels[0])
    COMMAND_INTRA,          // the coefficients' transform
    COMMAND_INTER,          // the transform added to the previous frame's block at the offset
    COMMAND_RESIDUE,        // the residue added to the previous frame's block at the offset
    COMMAND_SCALED_PIXELS,  // 64 pixels, each four times
    COMMAND_SCALED_INTRA,   // the coefficients' transform, twice the size
};

struct BLOCKCOMMAND
{
    u8 Command;
    u8 Quantizer;
    u16 X;
    s32 Offset;
    union
    {
        s16 Coefficients[64];
        u8 Pixels[64];
        s8 Residue[64];
    };
};

// the nine streams of a plane and the bits they come from
struct PLANEREADER
{
    BINKBITS Bits;
    BINKBUNDLE Types;
    BINKBUNDLE SubTypes;
    BINKBUNDLE Colors;
    BINKBUNDLE Patterns;
    BINKBUNDLE MotionX;
    BINKBUNDLE MotionY;
    BINKBUNDLE IntraDc;
    BINKBUNDLE InterDc;
    BINKBUNDLE Runs;
    BINKCOLORTREES ColorTrees;

    void ReadRunBlock(u8* pixels)
    {
        const u8* order = kPatterns[Bits.Read(4)];
        int i = 0;
        do
        {
            const bool repeat = Bits.Bit();
            const int count = *Runs.Read++ + 1;
            if (repeat)
            {
                const u8 color = *Colors.Read++;
                for (int n = 0; n < count; ++n)
                    pixels[order[i++ & 63]] = color;
            }
            else
            {
                for (int n = 0; n < count; ++n)
                    pixels[order[i++ & 63]] = *Colors.Read++;
            }
        } while (i < 63);
        if (i == 63)
            pixels[order[63]] = *Colors.Read++;
    }

    // two colors, a set bit stands for the second one
    void ReadPatternBlock(u8* pixels)
    {
        const u8 colors[2] = {Colors.Read[0], Colors.Read[1]};
        Colors.Read += 2;
        for (int y = 0; y < 8; ++y)
        {
            const u32 row = *Patterns.Read++;
            for (int x = 0; x < 8; ++x)
                *pixels++ = colors[row >> x & 1];
        }
    }

    s16 ReadDc(BINKBUNDLE& bundle)
    {
        s16 value;
        std::memcpy(&value, bundle.Read, sizeof(value));
        bundle.Read += sizeof(value);
        return value;
    }

    u32 ReadBlock(BINKBUNDLE& dc, s16* block)
    {
        block[0] = ReadDc(dc);
        BinkReadCoefficients(block, &Bits);
        return Bits.Read(4);
    }

    ptrdiff_t ReadMotion(u32 pitch)
    {
        const s32 x = static_cast<s8>(*MotionX.Read++);
        const s32 y = static_cast<s8>(*MotionY.Read++);
        return static_cast<ptrdiff_t>(y) * static_cast<ptrdiff_t>(pitch) + x;
    }

    // a block of 16 x 16 pixels, as a command; false for a subtype that draws nothing
    bool ReadScaledCommand(BLOCKCOMMAND& c)
    {
        switch (*SubTypes.Read++)
        {
        case BLOCK_RUN:
            ReadRunBlock(c.Pixels);
            break;
        case BLOCK_INTRA:
            c.Command = COMMAND_SCALED_INTRA;
            c.Quantizer = static_cast<u8>(ReadBlock(IntraDc, c.Coefficients));
            return true;
        case BLOCK_FILL:
            std::memset(c.Pixels, *Colors.Read++, sizeof(c.Pixels));
            break;
        case BLOCK_PATTERN:
            ReadPatternBlock(c.Pixels);
            break;
        case BLOCK_RAW:
            std::memcpy(c.Pixels, Colors.Read, sizeof(c.Pixels));
            Colors.Read += sizeof(c.Pixels);
            break;
        default:
            return false;
        }
        c.Command = COMMAND_SCALED_PIXELS;
        return true;
    }
};

// a plane's blocks are read into commands, and a second
// core builds the pixels from them a row behind. a block's pixels come from its command and the previous frame only, so
// the rows are built in their order on the other core while the next ones are read. dev aid: EDAY_BINK_ONE_THREAD=1
// builds each row on the reading core
// a row of 8 lines and its commands
struct ROWHEADER
{
    u8* Dest;
    const u8* Previous;
    u32 Pitch;
    u32 Count;
};

constexpr u32 kRingRows = 24;

struct BUILDER
{
    void* RowReady = nullptr;  // auto reset: a row was read
    void* RowBuilt = nullptr;  // auto reset: a row was built
    u8* Ring = nullptr;
    u32 RowBytes = 0;          // a header and the most commands a row has
    u32 MostBlocks = 0;
    std::atomic<u32> Read{0}, Built{0};
    // set by a side before it sleeps: the other one wakes it only then (a wake a row cost the vita more than the rows)
    std::atomic<bool> BuilderSleeps{false}, ReaderSleeps{false};
    bool Started = false;
};
BUILDER gBuilder;

void BuildRow(const ROWHEADER& row, const BLOCKCOMMAND* commands)
{
    const size_t pitch = row.Pitch;
    for (u32 i = 0; i < row.Count; ++i)
    {
        const BLOCKCOMMAND& c = commands[i];
        u8* to = row.Dest + c.X;
        const u8* from = row.Previous + c.X;
        switch (c.Command)
        {
        case COMMAND_COPY:
            CopyBlock(to, from + c.Offset, pitch, pitch);
            break;
        case COMMAND_PIXELS:
            CopyBlock(to, c.Pixels, pitch, 8);
            break;
        case COMMAND_FILL:
            for (int y = 0; y < 8; ++y)
                std::memset(to + y * pitch, c.Pixels[0], 8);
            break;
        case COMMAND_INTRA:
            BinkIntraBlock(to, static_cast<u32>(pitch), c.Coefficients, c.Quantizer);
            break;
        case COMMAND_INTER:
            BinkInterBlock(to, static_cast<u32>(pitch), c.Coefficients, c.Quantizer, from + c.Offset, static_cast<u32>(pitch));
            break;
        case COMMAND_RESIDUE:
            BinkAddResidue(to, static_cast<u32>(pitch), c.Residue, from + c.Offset, static_cast<u32>(pitch));
            break;
        case COMMAND_SCALED_PIXELS:
            CopyBlockScaled(to, c.Pixels, pitch);
            break;
        case COMMAND_SCALED_INTRA:
            BinkIntraBlockScaled(to, static_cast<u32>(pitch), c.Coefficients, c.Quantizer);
            break;
        }
    }
}

u8* RowSlot(u32 row)
{
    return gBuilder.Ring + size_t(row % kRingRows) * gBuilder.RowBytes;
}

u32 BuilderThread(void*)
{
#if defined(__vita__)
    port::SetThread("movie builder", port::MoviePriority);
#endif
    BUILDER& b = gBuilder;
    for (;;)
    {
        const u32 next = b.Built.load(std::memory_order_relaxed);
        if (next == b.Read.load(std::memory_order_acquire))
        {
            b.BuilderSleeps.store(true, std::memory_order_seq_cst);
            if (next == b.Read.load(std::memory_order_seq_cst))
                Xdk::WaitForSingleObject(b.RowReady, 0xffffffff);
            continue;
        }
        const u8* slot = RowSlot(next);
        BuildRow(*reinterpret_cast<const ROWHEADER*>(slot), reinterpret_cast<const BLOCKCOMMAND*>(slot + sizeof(ROWHEADER)));
        b.Built.store(next + 1, std::memory_order_seq_cst);
        if (b.ReaderSleeps.exchange(false, std::memory_order_seq_cst))
            Xdk::SetEvent(b.RowBuilt);
    }
    return 0;
}

// the builder thread and a ring for rows of up to blocks commands; false: no thread or memory (rows are built here)
bool StartBuilder(u32 blocks)
{
    BUILDER& b = gBuilder;
    if (std::getenv("EDAY_BINK_ONE_THREAD"))
        return false;
    if (b.MostBlocks < blocks)
    {
        RadFree(b.Ring);
        b.RowBytes = static_cast<u32>(sizeof(ROWHEADER) + size_t(blocks) * sizeof(BLOCKCOMMAND));
        b.Ring = static_cast<u8*>(RadMalloc(b.RowBytes * kRingRows));
        b.MostBlocks = b.Ring ? blocks : 0;
        if (!b.Ring)
            return false;
    }
    if (!b.Started)
    {
        b.RowReady = Xdk::CreateEventA(nullptr, 0, 0, nullptr);
        b.RowBuilt = Xdk::CreateEventA(nullptr, 0, 0, nullptr);
        u32 id;
        if (!b.RowReady || !b.RowBuilt || !Xdk::CreateThread(nullptr, 0x10000, BuilderThread, nullptr, 0, &id))
            return false;
        b.Started = true;
    }
    return true;
}

// the builder woken if it sleeps and has rows (every: all of them, else six or more)
void WakeBuilder(bool every)
{
    BUILDER& b = gBuilder;
    const u32 waiting = b.Read.load(std::memory_order_seq_cst) - b.Built.load(std::memory_order_seq_cst);
    if (waiting && (every || waiting >= 6) && b.BuilderSleeps.exchange(false, std::memory_order_seq_cst))
        Xdk::SetEvent(b.RowReady);
}

// the reader sleeps until the builder is at most behind rows
void WaitForBuilder(u32 behind)
{
    BUILDER& b = gBuilder;
    for (;;)
    {
        const u32 read = b.Read.load(std::memory_order_relaxed);
        if (read - b.Built.load(std::memory_order_seq_cst) <= behind)
            return;
        b.ReaderSleeps.store(true, std::memory_order_seq_cst);
        WakeBuilder(true);
        if (read - b.Built.load(std::memory_order_seq_cst) > behind)
            Xdk::WaitForSingleObject(b.RowBuilt, 0xffffffff);
    }
}

// dev aid: EDAY_BINK_HASH=n logs a hash of the first n decoded frames' planes, in decode order (the pipeline and the
// one-call decode must give the same)
void HashFrame(const BINKFRAMEPLANESET& set, u32 width, u32 height, u32 chromaWidth, u32 chromaHeight)
{
    static const u32 wanted = std::getenv("EDAY_BINK_HASH") ? static_cast<u32>(std::atoi(std::getenv("EDAY_BINK_HASH"))) : 0;
    static u64 hash = 1469598103934665603ull;
    static u32 frames;
    if (!wanted || frames >= wanted)
        return;
    const auto plane = [&](const BINKPLANE& p, u32 w, u32 h)
    {
        for (u32 y = 0; y < h; ++y)
        {
            const u8* row = static_cast<const u8*>(p.Buffer) + size_t(y) * p.BufferPitch;
            for (u32 x = 0; x < w; ++x)
                hash = (hash ^ row[x]) * 1099511628211ull;
        }
    };
    plane(set.YPlane, width, height);
    plane(set.cRPlane, chromaWidth, chromaHeight);
    plane(set.cBPlane, chromaWidth, chromaHeight);
    if (++frames == wanted)
        std::fprintf(stderr, "bink hash: %u frames %016llx\n", frames, static_cast<unsigned long long>(hash));
}

// a whole frame's rows written one after the other (the frame pipeline below): where the next row goes and the count of
// those finished
struct FRAMEOUT
{
    u8* Write;
    std::atomic<u32>* Rows;
    u32 SinceWake;
};
size_t RowBytes(u32 count)
{
    const size_t bytes = sizeof(ROWHEADER) + size_t(count) * sizeof(BLOCKCOMMAND);
    return (bytes + alignof(ROWHEADER) - 1) & ~(alignof(ROWHEADER) - 1);
}
// the pipeline's builder and its helper (the odd rows of each frame on a thread of their own), woken if they sleep
std::atomic<bool> gPipeBuilderSleeps{false}, gPipeHelperSleeps{false};
void* gPipeBuilderWake = nullptr;
void* gPipeHelperWake = nullptr;
void WakePipeBuilder()
{
    if (gPipeBuilderSleeps.exchange(false, std::memory_order_seq_cst))
        Xdk::SetEvent(gPipeBuilderWake);
    if (gPipeHelperSleeps.exchange(false, std::memory_order_seq_cst))
        Xdk::SetEvent(gPipeHelperWake);
}

// 82aee638: decodes one plane, counting the blocks it leaves alone; the result is the position behind its data
const u8* DecodePlane(u8* dest, const u8* previous, u32 width, u32 height, u32 pitch, const u8* data, u32 key, u8* maskPlane, u32 maskPitch, u32 maskScale,
                      void** bundles, u32 openFlags, u32* skippedBlocks, bool builder, FRAMEOUT* frame = nullptr)
{
    PLANEREADER reader = {};
    reader.Bits.Next = reinterpret_cast<const u32*>(data);
    BINKBITS* bits = &reader.Bits;
    const auto readColors = (openFlags & BINKOLDFRAMEFORMAT) ? BinkReadSignedColors : BinkReadColors;

    const u32 blocks = width >> 3;
    reader.Types.Open(bundles[0], blocks);
    reader.SubTypes.Open(bundles[1], width >> 4);
    reader.Colors.Open(bundles[2], blocks * 64);
    reader.Patterns.Open(bundles[3], blocks * 8);
    reader.MotionX.Open(bundles[4], blocks);
    reader.MotionY.Open(bundles[5], blocks);
    reader.IntraDc.Open(bundles[6], blocks);
    reader.InterDc.Open(bundles[7], blocks);
    reader.Runs.Open(bundles[8], blocks * 48);
    reader.IntraDc.StartBits = 11;
    reader.InterDc.StartBits = 11;
    reader.InterDc.Signed = 1;

    BinkReadTree(bits, &reader.Types.Tree);
    BinkReadTree(bits, &reader.SubTypes.Tree);
    for (BINKTREE& tree : reader.ColorTrees.Trees)
        BinkReadTree(bits, &tree);
    BinkReadTree(bits, &reader.Colors.Tree);
    BinkReadTree(bits, &reader.Patterns.Tree);
    BinkReadTree(bits, &reader.MotionX.Tree);
    BinkReadTree(bits, &reader.MotionY.Tree);
    BinkReadTree(bits, &reader.Runs.Tree);

    BUILDER& b = gBuilder;
    // (a row built here: its own slot, not the ring's)
    static u8* own = nullptr;
    static u32 ownBlocks = 0;
    if (!builder && !frame && ownBlocks < blocks)
    {
        RadFree(own);
        own = static_cast<u8*>(RadMalloc(static_cast<u32>(sizeof(ROWHEADER) + size_t(blocks) * sizeof(BLOCKCOMMAND))));
        ownBlocks = own ? blocks : 0;
    }

    u32 skipped = 0;
    for (u32 y = 0; y < height; y += 8)
    {
        BinkReadBlockTypes(&reader.Types, bits);
        BinkReadBlockTypes(&reader.SubTypes, bits);
        readColors(&reader.Colors, bits, &reader.ColorTrees);
        BinkReadPatterns(&reader.Patterns, bits);
        BinkReadMotion(&reader.MotionX, bits);
        BinkReadMotion(&reader.MotionY, bits);
        BinkReadDcs(&reader.IntraDc, bits);
        BinkReadDcs(&reader.InterDc, bits);
        BinkReadRuns(&reader.Runs, bits);

        // a free slot: the builder is at most the ring behind
        u8* slot;
        if (frame)
        {
            slot = frame->Write;
        }
        else if (builder)
        {
            WaitForBuilder(kRingRows - 1);
            slot = RowSlot(b.Read.load(std::memory_order_relaxed));
        }
        else
        {
            slot = own;
        }
        ROWHEADER& header = *reinterpret_cast<ROWHEADER*>(slot);
        BLOCKCOMMAND* const commands = reinterpret_cast<BLOCKCOMMAND*>(slot + sizeof(ROWHEADER));
        header.Dest = dest;
        header.Previous = previous;
        header.Pitch = pitch;
        u32 count = 0;

        u32 maskX = 0;
        for (u32 x = 0; x < width; x += 8, maskX += maskScale)
        {
            u8* mask = maskPlane + (maskX >> 1);
            const u8 type = *reader.Types.Read++;
            BLOCKCOMMAND& c = commands[count];
            c.X = static_cast<u16>(x);
            if (type == BLOCK_SKIP)
            {
                c.Command = COMMAND_COPY;
                c.Offset = 0;
                ++count;
                if (*mask == 0)
                    ++skipped;
                continue;
            }
            *mask = 1;
            switch (type)
            {
            case BLOCK_SCALED:
                // the lower half was written with the upper one
                if ((y & 8) == 0 && reader.ReadScaledCommand(c))
                    ++count;
                x += 8;
                maskX += maskScale;
                maskPlane[maskX >> 1] = 1;
                break;
            case BLOCK_MOTION:
                c.Command = COMMAND_COPY;
                c.Offset = static_cast<s32>(reader.ReadMotion(pitch));
                ++count;
                break;
            case BLOCK_RUN:
                c.Command = COMMAND_PIXELS;
                reader.ReadRunBlock(c.Pixels);
                ++count;
                break;
            case BLOCK_RESIDUE:
            {
                const s32 residues = static_cast<s32>(bits->Read(7));
                c.Command = COMMAND_RESIDUE;
                c.Offset = static_cast<s32>(reader.ReadMotion(pitch));
                BinkReadResidue(c.Residue, bits, residues);
                ++count;
                break;
            }
            case BLOCK_INTRA:
                c.Command = COMMAND_INTRA;
                c.Quantizer = static_cast<u8>(reader.ReadBlock(reader.IntraDc, c.Coefficients));
                ++count;
                break;
            case BLOCK_FILL:
                c.Command = COMMAND_FILL;
                c.Pixels[0] = *reader.Colors.Read++;
                ++count;
                break;
            case BLOCK_INTER:
                c.Command = COMMAND_INTER;
                c.Offset = static_cast<s32>(reader.ReadMotion(pitch));
                c.Quantizer = static_cast<u8>(reader.ReadBlock(reader.InterDc, c.Coefficients));
                ++count;
                break;
            case BLOCK_PATTERN:
                c.Command = COMMAND_PIXELS;
                reader.ReadPatternBlock(c.Pixels);
                ++count;
                break;
            case BLOCK_RAW:
                c.Command = COMMAND_PIXELS;
                std::memcpy(c.Pixels, reader.Colors.Read, 64);
                reader.Colors.Read += 64;
                ++count;
                break;
            default:
                break;
            }
        }
        header.Count = count;
        if (frame)
        {
            frame->Write += RowBytes(count);
            frame->Rows->fetch_add(1, std::memory_order_seq_cst);
            if (++frame->SinceWake >= 8)
            {
                frame->SinceWake = 0;
                WakePipeBuilder();
            }
        }
        else if (builder)
        {
            b.Read.store(b.Read.load(std::memory_order_relaxed) + 1, std::memory_order_seq_cst);
            WakeBuilder(y + 8 >= height);
        }
        else
        {
            BuildRow(header, commands);
        }
        if (maskScale != 1 || (y & 8))
            maskPlane += maskPitch;
        dest += static_cast<size_t>(pitch) * 8;
        previous += static_cast<size_t>(pitch) * 8;
    }
    *skippedBlocks = skipped;
    return reinterpret_cast<const u8*>(bits->Next);
}

// reading a frame's bits is most of the decode and cannot be split within a frame, but a frame's bits do not depend on the
// frame before it, only its pixels do. so two reader threads read alternate frames into whole-frame command buffers at once,
// and a builder thread builds the frames in order. BinkDoFrame hands back the frame before the one it started (the first
// after a start or a jump shows its frame at once, the second shows that one again, the movie's last waits for itself).
// BinkStartFrame tells the caller which frame buffer the new frame goes into: the caller waits until its textures are not
// drawn with, and BinkDoFrame then lets the builder write it. dev aid: EDAY_BINK_NO_PIPE=1 decodes in BinkDoFrame
struct FRAMEJOB
{
    void* Go = nullptr;
    // the frame: its video bits (a copy), its planes and how to read them
    u8* Copy = nullptr;
    u32 CopyCapacity = 0;
    u32 Key = 0, OpenFlags = 0, BinkType = 0, MaskPitch = 0;
    BINKFRAMEPLANESET Previous = {}, Dest = {};
    u32 DestIndex = 0;
    u32 YWidth = 0, YHeight = 0, CWidth = 0, CHeight = 0;
    // the reader's own bundles and mask (the mask is read by nobody) and the frame's commands
    void* Bundles[9] = {};
    u8* Mask = nullptr;
    u32 MaskBytes = 0;
    u8* Commands = nullptr;
    size_t CommandBytes = 0;
    std::atomic<u32> Rows{0};
    std::atomic<bool> Finished{false};
    // set by BinkDoFrame: the builder may write the frame's buffer
    std::atomic<bool> Allowed{false};
};
// a frame's rows read only the frame before (another buffer) and write their own eight lines, so the builder takes the
// even rows and a helper thread the odd ones (one builder takes 33 ms of a 1280x720 frame, all a movie of 30 a second has). dev aid: EDAY_BINK_ONE_BUILDER=1 builds every row on the builder
bool gPipeHelper = false;
struct PIPE
{
    FRAMEJOB Jobs[2];
    void* MainWake = nullptr;
    std::atomic<bool> MainSleeps{false};
    // frames are numbered from 1 in the order they were started: started, built and handed back
    std::atomic<u32> Submitted{0}, Completed{0}, Helped{0};
    u32 Returned = 0;
    bool Threads = false;
    const void* Owner = nullptr; // the movie using it
    u32 LastFrame = 0;           // its frame number started last
    u32 Cur = 0;                 // the frame buffer of the frame started last
    bool Fresh = true;           // nothing started since a start or a jump
    size_t Bytes = 0;            // what the jobs' memory was made for (commands)
};
PIPE gPipe;

u32 ReaderThread(void* argument)
{
#if defined(__vita__)
    port::SetThread("movie reader", port::MoviePriority);
#endif
    FRAMEJOB& job = *static_cast<FRAMEJOB*>(argument);
    for (;;)
    {
        Xdk::WaitForSingleObject(job.Go, 0xffffffff);
        STAGE_SCOPE("movie frame bits read (two reader threads)");
        std::memset(job.Mask, 0, job.MaskBytes);
        FRAMEOUT out = {job.Commands, &job.Rows, 0};
        u32 skipped = 0;
        const auto decode = [&](const BINKPLANE& from, const BINKPLANE& to, u32 width, u32 height, const u8* source, u32 maskScale)
        { return DecodePlane(static_cast<u8*>(to.Buffer), static_cast<const u8*>(from.Buffer), width, height, from.BufferPitch, source, job.Key, job.Mask, job.MaskPitch, maskScale, job.Bundles, job.OpenFlags, &skipped, false, &out); };
        const u8* data = job.Copy;
        if (job.BinkType & BINKALPHA)
        {
            if (job.OpenFlags & BINKALPHA)
                decode(job.Previous.APlane, job.Dest.APlane, job.YWidth, job.YHeight, data + 4, 1);
            data += ReadWord(data);
        }
        const bool sized = (job.OpenFlags & BINKOLDFRAMEFORMAT) == 0;
        const u8* next = decode(job.Previous.YPlane, job.Dest.YPlane, job.YWidth, job.YHeight, sized ? data + 4 : data, 1);
        if (sized)
            next = data + ReadWord(data);
        if (!(job.OpenFlags & BINKGRAYSCALE))
        {
            next = decode(job.Previous.cRPlane, job.Dest.cRPlane, job.CWidth, job.CHeight, next, 2);
            decode(job.Previous.cBPlane, job.Dest.cBPlane, job.CWidth, job.CHeight, next, 2);
        }
        job.Finished.store(true, std::memory_order_seq_cst);
        WakePipeBuilder();
    }
    return 0;
}

// the builder sleeps once nothing is left for it
void PipeBuilderSleep()
{
    gPipeBuilderSleeps.store(true, std::memory_order_seq_cst);
}

// the rows of a frame as the readers give them: every one (step 1), or every second from first
void BuildRows(FRAMEJOB& job, u32 first, u32 step, std::atomic<bool>& sleeps, void* wake)
{
    const u8* at = job.Commands;
    u32 seen = 0;
    for (;;)
    {
        const bool finished = job.Finished.load(std::memory_order_seq_cst);
        const u32 rows = job.Rows.load(std::memory_order_seq_cst);
        for (; seen < rows; ++seen)
        {
            const ROWHEADER& header = *reinterpret_cast<const ROWHEADER*>(at);
            if (seen % step == first)
                BuildRow(header, reinterpret_cast<const BLOCKCOMMAND*>(at + sizeof(ROWHEADER)));
            at += RowBytes(header.Count);
        }
        if (finished)
            break;
        sleeps.store(true, std::memory_order_seq_cst);
        if (!job.Finished.load(std::memory_order_seq_cst) && job.Rows.load(std::memory_order_seq_cst) == seen)
            Xdk::WaitForSingleObject(wake, 0xffffffff);
    }
}

u32 PipeHelperThread(void*)
{
#if defined(__vita__)
    port::SetThread("movie helper", port::MoviePriority);
#endif
    PIPE& p = gPipe;
    for (;;)
    {
        const u32 next = p.Helped.load(std::memory_order_seq_cst) + 1;
        FRAMEJOB& job = p.Jobs[next & 1];
        if (p.Submitted.load(std::memory_order_seq_cst) < next || !job.Allowed.load(std::memory_order_seq_cst))
        {
            gPipeHelperSleeps.store(true, std::memory_order_seq_cst);
            if (p.Submitted.load(std::memory_order_seq_cst) < next || !job.Allowed.load(std::memory_order_seq_cst))
                Xdk::WaitForSingleObject(gPipeHelperWake, 0xffffffff);
            continue;
        }
        {
            STAGE_SCOPE("movie frame built (helper thread, odd rows)");
            BuildRows(job, 1, 2, gPipeHelperSleeps, gPipeHelperWake);
        }
        p.Helped.store(next, std::memory_order_seq_cst);
        WakePipeBuilder();
    }
    return 0;
}

u32 PipeBuilderThread(void*)
{
#if defined(__vita__)
    port::SetThread("movie builder", port::MoviePriority);
#endif
    PIPE& p = gPipe;
    for (;;)
    {
        const u32 next = p.Completed.load(std::memory_order_seq_cst) + 1;
        FRAMEJOB& job = p.Jobs[next & 1];
        if (p.Submitted.load(std::memory_order_seq_cst) < next || !job.Allowed.load(std::memory_order_seq_cst))
        {
            PipeBuilderSleep();
            if (p.Submitted.load(std::memory_order_seq_cst) < next || !job.Allowed.load(std::memory_order_seq_cst))
                Xdk::WaitForSingleObject(gPipeBuilderWake, 0xffffffff);
            continue;
        }
        {
            STAGE_SCOPE("movie frame built (builder thread)");
            BuildRows(job, 0, gPipeHelper ? 2 : 1, gPipeBuilderSleeps, gPipeBuilderWake);
        }
        // (the helper's odd rows)
        while (gPipeHelper && p.Helped.load(std::memory_order_seq_cst) < next)
        {
            PipeBuilderSleep();
            if (p.Helped.load(std::memory_order_seq_cst) < next)
                Xdk::WaitForSingleObject(gPipeBuilderWake, 0xffffffff);
        }
        HashFrame(job.Dest, job.YWidth, job.YHeight, job.CWidth, job.CHeight);
        p.Completed.store(next, std::memory_order_seq_cst);
        if (p.MainSleeps.exchange(false, std::memory_order_seq_cst))
            Xdk::SetEvent(p.MainWake);
    }
    return 0;
}

void WaitCompleted(u32 frame)
{
    PIPE& p = gPipe;
    while (p.Completed.load(std::memory_order_seq_cst) < frame)
    {
        p.MainSleeps.store(true, std::memory_order_seq_cst);
        if (p.Completed.load(std::memory_order_seq_cst) < frame)
            Xdk::WaitForSingleObject(p.MainWake, 0xffffffff);
    }
}

// every started frame built (those not let through yet are let through)
void DrainPipe()
{
    PIPE& p = gPipe;
    const u32 submitted = p.Submitted.load(std::memory_order_seq_cst);
    for (FRAMEJOB& job : p.Jobs)
        job.Allowed.store(true, std::memory_order_seq_cst);
    WakePipeBuilder();
    WaitCompleted(submitted);
    p.Returned = submitted;
    p.Fresh = true;
}

void FreeJobs()
{
    for (FRAMEJOB& job : gPipe.Jobs)
    {
        RadFree(job.Copy);
        RadFree(job.Mask);
        RadFree(job.Commands);
        for (void*& bundle : job.Bundles)
        {
            RadFree(bundle);
            bundle = nullptr;
        }
        job.Copy = job.Mask = job.Commands = nullptr;
        job.CopyCapacity = job.MaskBytes = 0;
        job.CommandBytes = 0;
    }
    gPipe.Bytes = 0;
}

// the most bytes a plane's rows of commands take
size_t PlaneCommandBytes(u32 width, u32 height)
{
    return size_t((height + 7) >> 3) * RowBytes(width >> 3);
}
}  // namespace

s32 BinkPipeStart(const void* owner, BINKFRAMEBUFFERS* buffers, u32 frame, u32 lastFrame, const u8* video, u32 bytes, u32 key, u32 openFlags, u32 binkType, u32 maskPitch, u32 maskLength,
                  u32 largestFrame)
{
    PIPE& p = gPipe;
    static const bool off = std::getenv("EDAY_BINK_NO_PIPE") != nullptr || std::getenv("EDAY_BINK_ONE_THREAD") != nullptr;
    if (off || !buffers || !buffers->Frames[0].YPlane.Buffer || !buffers->Frames[1].YPlane.Buffer || (p.Owner && p.Owner != owner))
        return -1;
    // (threads that were refused once are not asked for again at each frame)
    static bool refused;
    // (nor is memory: a movie whose frame jobs found none is decoded the old way to its end)
    static const void* poorOwner;
    static u32 poorFrame;
    if (refused || (owner == poorOwner && frame > poorFrame))
        return -1;
    poorOwner = nullptr;
    if (!p.Threads)
    {
        refused = true;
        gPipeBuilderWake = Xdk::CreateEventA(nullptr, 0, 0, nullptr);
        p.MainWake = Xdk::CreateEventA(nullptr, 0, 0, nullptr);
        u32 id;
        bool good = gPipeBuilderWake && p.MainWake && Xdk::CreateThread(nullptr, 0x10000, PipeBuilderThread, nullptr, 0, &id);
        if (good && std::getenv("EDAY_BINK_ONE_BUILDER") == nullptr)
        {
            gPipeHelperWake = Xdk::CreateEventA(nullptr, 0, 0, nullptr);
            gPipeHelper = gPipeHelperWake && Xdk::CreateThread(nullptr, 0x10000, PipeHelperThread, nullptr, 0, &id);
        }
        for (FRAMEJOB& job : p.Jobs)
        {
            job.Go = good ? Xdk::CreateEventA(nullptr, 0, 0, nullptr) : nullptr;
            good = good && job.Go && Xdk::CreateThread(nullptr, 0x10000, ReaderThread, &job, 0, &id);
        }
        if (!good)
            return -1;
        refused = false;
        p.Threads = true;
    }
    // the memory for this movie's frames
    const size_t commands = PlaneCommandBytes(buffers->YABufferWidth, buffers->YABufferHeight) * ((binkType & BINKALPHA) ? 2 : 1) +
                            2 * PlaneCommandBytes(buffers->cRcBBufferWidth, buffers->cRcBBufferHeight) + 64;
    if (p.Owner != owner || p.Bytes < commands || p.Jobs[0].CopyCapacity < bytes || p.Jobs[0].MaskBytes < maskLength + 16)
    {
        if (p.Owner)
            DrainPipe();
        FreeJobs();
        u32 sizes[9];
        BinkBundleSizes(sizes, buffers->YABufferWidth);
        bool good = true;
        for (FRAMEJOB& job : p.Jobs)
        {
            job.CopyCapacity = std::max(largestFrame, bytes) + 64;
            job.Copy = static_cast<u8*>(RadMalloc(job.CopyCapacity));
            job.MaskBytes = maskLength + 16;
            job.Mask = static_cast<u8*>(RadMalloc(job.MaskBytes));
            job.CommandBytes = commands;
            job.Commands = static_cast<u8*>(RadMalloc(static_cast<u32>(commands)));
            good = good && job.Copy && job.Mask && job.Commands;
            for (u32 i = 0; i < 9; ++i)
                good = good && (job.Bundles[i] = RadMalloc(sizes[i])) != nullptr;
        }
        u32 bundleBytes = 0;
        for (u32 i = 0; i < 9; ++i)
            bundleBytes += sizes[i];
        std::fprintf(stderr, "movie pipeline: %s two frame jobs of %u KB each (copy %u, mask %u, commands %u, bundles %u KB)\n",
                     good ? "made" : "NO MEMORY for, decoding the old way:",
                     unsigned((p.Jobs[0].CopyCapacity + p.Jobs[0].MaskBytes + commands + bundleBytes) / 1024), unsigned(p.Jobs[0].CopyCapacity / 1024),
                     unsigned(p.Jobs[0].MaskBytes / 1024), unsigned(commands / 1024), unsigned(bundleBytes / 1024));
        if (!good)
        {
            FreeJobs();
            p.Owner = nullptr;
            poorOwner = owner;
            poorFrame = frame;
            return -1;
        }
        p.Bytes = commands;
        p.Owner = owner;
        p.Fresh = true;
        p.LastFrame = 0;
    }
    // a jump (or the first frame): what is under way finishes first, and the next frame reads the buffer shown last
    if (p.Fresh || frame != p.LastFrame + 1)
    {
        DrainPipe();
        p.Cur = buffers->FrameNum;
    }
    const u32 seq = p.Submitted.load(std::memory_order_seq_cst) + 1;
    if (seq > 2)
        WaitCompleted(seq - 2);
    FRAMEJOB& job = p.Jobs[seq & 1];
    std::memcpy(job.Copy, video, bytes);
    job.Key = key;
    job.OpenFlags = openFlags;
    job.BinkType = binkType;
    job.MaskPitch = maskPitch;
    job.Previous = buffers->Frames[p.Cur];
    job.DestIndex = p.Cur ^ 1;
    job.Dest = buffers->Frames[job.DestIndex];
    job.YWidth = buffers->YABufferWidth;
    job.YHeight = buffers->YABufferHeight;
    job.CWidth = buffers->cRcBBufferWidth;
    job.CHeight = buffers->cRcBBufferHeight;
    job.Rows.store(0, std::memory_order_seq_cst);
    job.Finished.store(false, std::memory_order_seq_cst);
    job.Allowed.store(false, std::memory_order_seq_cst);
    p.Submitted.store(seq, std::memory_order_seq_cst);
    Xdk::SetEvent(job.Go);
    p.Cur = job.DestIndex;
    p.LastFrame = frame;
    (void)lastFrame;
    return static_cast<s32>(job.DestIndex);
}

bool BinkPipeFinish(const void* owner, BINKFRAMEBUFFERS* buffers, u32 frame, u32 lastFrame)
{
    PIPE& p = gPipe;
    if (p.Owner != owner || p.LastFrame != frame || p.Submitted.load(std::memory_order_seq_cst) <= p.Returned)
        return false;
    STAGE_SCOPE("movie frame waited for");
    const u32 seq = p.Submitted.load(std::memory_order_seq_cst);
    // (a frame before whose BinkDoFrame left early is let through too)
    for (FRAMEJOB& job : p.Jobs)
        job.Allowed.store(true, std::memory_order_seq_cst);
    WakePipeBuilder();
    // the frame before this one, unless there is none to show (a start or a jump) or this is the movie's last
    const u32 shown = p.Fresh || frame >= lastFrame ? seq : std::max(p.Returned, seq - 1);
    p.Fresh = false;
    WaitCompleted(shown);
    buffers->FrameNum = p.Jobs[shown & 1].DestIndex;
    p.Returned = shown;
    return true;
}

void BinkPipeDrain(const void* owner)
{
    if (gPipe.Owner == owner)
        DrainPipe();
}

void BinkPipeClose(const void* owner)
{
    PIPE& p = gPipe;
    if (p.Owner != owner)
        return;
    DrainPipe();
    FreeJobs();
    p.Owner = nullptr;
}

void BinkBundleSizes(u32* sizes, u32 width)
{
    const u32 blocks = width >> 3;
    sizes[0] = (blocks + 0x203) & ~3u;
    sizes[1] = ((width >> 4) + 0x203) & ~3u;
    sizes[2] = blocks * 64 + 0x200;
    sizes[3] = blocks * 8 + 0x200;
    sizes[4] = sizes[0];
    sizes[5] = sizes[0];
    sizes[6] = (blocks * 2 + 0x403) & ~3u;
    sizes[7] = sizes[6];
    sizes[8] = blocks * 48 + 0x200;
}

u32 BinkDecompressPlanes(BINKFRAMEBUFFERS* buffers, u8* maskPlane, u32 maskPitch, const void* compressed, u32 key, void** bundles, u32 openFlags, u32 binkType)
{
    const u8* data = static_cast<const u8*>(compressed);
    const BINKFRAMEPLANESET& previous = buffers->Frames[buffers->FrameNum];
    const u32 other = buffers->FrameNum ^ 1;
    if (buffers->Frames[other].YPlane.Buffer)
        buffers->FrameNum = other;
    const BINKFRAMEPLANESET& dest = buffers->Frames[buffers->FrameNum];

    u32 skipped = 0;
    // (one decode at a time has the builder; another one builds its own rows)
    static std::atomic<bool> busy{false};
    const bool builder = !busy.exchange(true, std::memory_order_acquire) && StartBuilder(buffers->YABufferWidth >> 3);
    if (!builder)
        busy.store(false, std::memory_order_release);
    const auto decode = [&](const BINKPLANE& from, const BINKPLANE& to, u32 width, u32 height, const u8* source, u32 maskScale)
    { return DecodePlane(static_cast<u8*>(to.Buffer), static_cast<const u8*>(from.Buffer), width, height, from.BufferPitch, source, key, maskPlane, maskPitch, maskScale, bundles, openFlags, &skipped, builder); };
    // every row built before the frame is handed on
    struct Finish
    {
        bool Builder;
        ~Finish()
        {
            if (!Builder)
                return;
            WaitForBuilder(0);
            busy.store(false, std::memory_order_release);
        }
    } finish{builder};

    if (binkType & BINKALPHA)
    {
        if (openFlags & BINKALPHA)
            decode(previous.APlane, dest.APlane, buffers->YABufferWidth, buffers->YABufferHeight, data + 4, 1);
        data += ReadWord(data);
    }
    // newer files store the size of the luma plane in front of it
    const bool sized = (openFlags & BINKOLDFRAMEFORMAT) == 0;
    skipped = 0;
    const u8* next = decode(previous.YPlane, dest.YPlane, buffers->YABufferWidth, buffers->YABufferHeight, sized ? data + 4 : data, 1);
    if (sized)
        next = data + ReadWord(data);
    if (openFlags & BINKGRAYSCALE)
        return skipped >> 2;
    next = decode(previous.cRPlane, dest.cRPlane, buffers->cRcBBufferWidth, buffers->cRcBBufferHeight, next, 2);
    skipped = 0;
    decode(previous.cBPlane, dest.cBPlane, buffers->cRcBBufferWidth, buffers->cRcBBufferHeight, next, 2);
    if (builder)
        WaitForBuilder(0);
    HashFrame(dest, buffers->YABufferWidth, buffers->YABufferHeight, buffers->cRcBBufferWidth, buffers->cRcBBufferHeight);
    return skipped;
}
