#include <cstddef>
#include <cstring>

#include "BinkBundles.h"
#include "BinkDecode.h"
#include "BinkTables.h"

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

    // a block of 16 x 16 pixels
    void ReadScaledBlock(u8* dest, u32 pitch)
    {
        u8 pixels[64];
        switch (*SubTypes.Read++)
        {
        case BLOCK_RUN:
            ReadRunBlock(pixels);
            break;
        case BLOCK_INTRA:
        {
            s16 block[64];
            const u32 quantizer = ReadBlock(IntraDc, block);
            BinkIntraBlockScaled(dest, pitch, block, quantizer);
            return;
        }
        case BLOCK_FILL:
            std::memset(pixels, *Colors.Read++, sizeof(pixels));
            break;
        case BLOCK_PATTERN:
            ReadPatternBlock(pixels);
            break;
        case BLOCK_RAW:
            std::memcpy(pixels, Colors.Read, sizeof(pixels));
            Colors.Read += sizeof(pixels);
            break;
        default:
            return;
        }
        CopyBlockScaled(dest, pixels, pitch);
    }
};

// 82aee638: decodes one plane, counting the blocks it leaves alone; the result is the position behind its data
const u8* DecodePlane(u8* dest, const u8* previous, u32 width, u32 height, u32 pitch, const u8* data, u32 key, u8* maskPlane, u32 maskPitch, u32 maskScale,
                      void** bundles, u32 openFlags, u32* skippedBlocks)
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

        u32 maskX = 0;
        for (u32 x = 0; x < width; x += 8, maskX += maskScale)
        {
            u8* to = dest + x;
            const u8* from = previous + x;
            u8* mask = maskPlane + (maskX >> 1);
            const u8 type = *reader.Types.Read++;
            if (type == BLOCK_SKIP)
            {
                CopyBlock(to, from, pitch, pitch);
                if (*mask == 0)
                    ++skipped;
                continue;
            }
            *mask = 1;
            switch (type)
            {
            case BLOCK_SCALED:
                // the lower half was written with the upper one
                if ((y & 8) == 0)
                    reader.ReadScaledBlock(to, pitch);
                x += 8;
                maskX += maskScale;
                maskPlane[maskX >> 1] = 1;
                break;
            case BLOCK_MOTION:
                CopyBlock(to, from + reader.ReadMotion(pitch), pitch, pitch);
                break;
            case BLOCK_RUN:
            {
                u8 pixels[64];
                reader.ReadRunBlock(pixels);
                CopyBlock(to, pixels, pitch, 8);
                break;
            }
            case BLOCK_RESIDUE:
            {
                const s32 count = static_cast<s32>(bits->Read(7));
                BinkResidueBlock(to, pitch, bits, count, from + reader.ReadMotion(pitch), pitch);
                break;
            }
            case BLOCK_INTRA:
            {
                s16 block[64];
                const u32 quantizer = reader.ReadBlock(reader.IntraDc, block);
                BinkIntraBlock(to, pitch, block, quantizer);
                break;
            }
            case BLOCK_FILL:
            {
                const u8 color = *reader.Colors.Read++;
                for (int row = 0; row < 8; ++row)
                    std::memset(to + row * static_cast<size_t>(pitch), color, 8);
                break;
            }
            case BLOCK_INTER:
            {
                const u8* source = from + reader.ReadMotion(pitch);
                s16 block[64];
                const u32 quantizer = reader.ReadBlock(reader.InterDc, block);
                BinkInterBlock(to, pitch, block, quantizer, source, pitch);
                break;
            }
            case BLOCK_PATTERN:
            {
                u8 pixels[64];
                reader.ReadPatternBlock(pixels);
                CopyBlock(to, pixels, pitch, 8);
                break;
            }
            case BLOCK_RAW:
                CopyBlock(to, reader.Colors.Read, pitch, 8);
                reader.Colors.Read += 64;
                break;
            default:
                break;
            }
        }
        if (maskScale != 1 || (y & 8))
            maskPlane += maskPitch;
        dest += static_cast<size_t>(pitch) * 8;
        previous += static_cast<size_t>(pitch) * 8;
    }
    *skippedBlocks = skipped;
    return reinterpret_cast<const u8*>(bits->Next);
}
}  // namespace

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
    const auto decode = [&](const BINKPLANE& from, const BINKPLANE& to, u32 width, u32 height, const u8* source, u32 maskScale)
    { return DecodePlane(static_cast<u8*>(to.Buffer), static_cast<const u8*>(from.Buffer), width, height, from.BufferPitch, source, key, maskPlane, maskPitch, maskScale, bundles, openFlags, &skipped); };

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
    return skipped;
}
