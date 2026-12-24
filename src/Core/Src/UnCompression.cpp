#include "UnCompression.h"

#include <cstring>

#include <zlib.h>

#include "LzoCompress.h"
#include "UnArchive.h"

// 8255d3d8: the lzo1x format. the original has a case for every length and does not check its bounds.
static UBOOL UncompressLZO(BYTE* data, INT size, const BYTE* packed, INT packedSize)
{
    const BYTE* in = packed;
    const BYTE* const inEnd = packed + packedSize;
    BYTE* out = data;
    BYTE* const outEnd = data + size;
    const auto literals = [&](size_t count) {
        if (count > static_cast<size_t>(inEnd - in) || count > static_cast<size_t>(outEnd - out))
            return false;
        memcpy(out, in, count);
        out += count;
        in += count;
        return true;
    };
    // a length that does not fit its bits goes on in the next bytes
    const auto longLength = [&](size_t base) {
        while (in < inEnd && !*in) {
            base += 255;
            in++;
        }
        return in < inEnd ? base + *in++ : ~size_t(0) >> 1;
    };

    // what came before: 0 to 3 literals after a match, or a run of literals
    constexpr INT AfterRun = 4;
    INT state = 0;
    if (in < inEnd && *in > 17) {
        const size_t count = *in++ - 17;
        if (!literals(count))
            return 0;
        state = count < 4 ? static_cast<INT>(count) : AfterRun;
    }
    while (in < inEnd) {
        const size_t code = *in++;
        if (code < 16 && !state) {
            if (!literals((code ? code : longLength(15)) + 3))
                return 0;
            state = AfterRun;
            continue;
        }
        if (inEnd - in < 1)
            return 0;
        size_t distance, length;
        INT after = code & 3;
        if (code >= 64) {
            distance = (code >> 2 & 7) + (*in++ << 3) + 1;
            length = (code >> 5) + 1;
        } else if (code < 16) {
            distance = (code >> 2) + (*in++ << 2) + (state == AfterRun ? 0x801 : 1);
            length = state == AfterRun ? 3 : 2;
        } else {
            const size_t mask = code >= 32 ? 31 : 7;
            length = (code & mask ? code & mask : longLength(mask)) + 2;
            if (inEnd - in < 2)
                return 0;
            const size_t bits = in[0] | in[1] << 8;
            in += 2;
            after = bits & 3;
            distance = bits >> 2;
            if (code >= 32) {
                distance++;
            } else {
                distance += (code & 8) << 11;
                if (!distance)
                    return out == outEnd; // the end
                distance += 0x4000;
            }
        }
        if (distance > static_cast<size_t>(out - data) || length > static_cast<size_t>(outEnd - out))
            return 0;
        // a match can reach into itself
        for (const BYTE* from = out - distance; length; length--)
            *out++ = *from++;
        if (!literals(after))
            return 0;
        state = after;
    }
    return 0;
}

UBOOL appUncompressMemory(DWORD flags, void* data, INT size, const void* packed, INT packedSize)
{
    if (flags & COMPRESS_ZLIB) {
        uLongf length = size; // 82557cf0
        return uncompress(static_cast<Bytef*>(data), &length, static_cast<const Bytef*>(packed), packedSize) == Z_OK
            && length == static_cast<uLongf>(size);
    }
    return UncompressLZO(static_cast<BYTE*>(data), size, static_cast<const BYTE*>(packed), packedSize);
}

static INT CompressLZOBest(BYTE* packed, const BYTE* data, INT size) { return LzoCompressBest(packed, data, size); }

static UBOOL CompressLZO(DWORD flags, void* packed, INT& packedSize, const void* data, INT size) // 823333c0
{
    TArray<BYTE> buffer;
    buffer.Add(LzoCompressBound(size), sizeof(BYTE), 8);
    const BYTE* const from = static_cast<const BYTE*>(data);
    INT used;
    if (flags & COMPRESS_BiasSpeed)
        used = LzoCompress(&buffer(0), from, size, LZO_SearchFast);
    else if (flags & COMPRESS_BiasMemory)
        used = CompressLZOBest(&buffer(0), from, size);
    else
        used = LzoCompress(&buffer(0), from, size, LZO_SearchDefault);
    const UBOOL fits = used <= packedSize;
    if (fits)
        memcpy(packed, &buffer(0), used);
    packedSize = used;
    return fits;
}

UBOOL appCompressMemory(DWORD flags, void* packed, INT& packedSize, const void* data, INT size)
{
    if (!(flags & COMPRESS_ZLIB))
        return CompressLZO(flags, packed, packedSize, data, size);
    uLongf length = packedSize; // 82333258
    const UBOOL ok = compress(static_cast<Bytef*>(packed), &length, static_cast<const Bytef*>(data), size) == Z_OK;
    packedSize = static_cast<INT>(length);
    return ok;
}

// ---- in an archive: a tag, the sizes of all, the sizes of each block, the blocks

constexpr DWORD CompressedTag = 0x9e2a83c1;

struct FBlockSizes {
    INT Packed;
    INT Size;
};
static FArchive& operator<<(FArchive& ar, FBlockSizes& sizes) { return ar << sizes.Packed << sizes.Size; } // 8242eca8

void FArchive::SerializeCompressed(void* data, INT length, DWORD flags)
{
    BYTE* at = static_cast<BYTE*>(data);
    if (ArIsLoading) {
        DWORD tag[2];
        *this << tag[0] << tag[1];
        // written by a machine of the other byte order
        const UBOOL wasSwapping = ArForceByteSwapping;
        if (tag[0] != CompressedTag)
            ArForceByteSwapping = !ArForceByteSwapping;
        FBlockSizes all;
        *this << all;
        const INT count = (all.Size + COMPRESS_BlockSize - 1) / COMPRESS_BlockSize;
        TArray<FBlockSizes> blocks;
        INT largest = 0;
        for (INT i = 0; i < count; i++) {
            FBlockSizes block;
            *this << block;
            blocks.AddItem(block);
            largest = block.Packed > largest ? block.Packed : largest;
        }
        ArForceByteSwapping = wasSwapping;
        void* packed = appMalloc(largest);
        for (INT i = 0; i < count; i++) {
            Serialize(packed, blocks(i).Packed);
            appUncompressMemory(flags, at, blocks(i).Size, packed, blocks(i).Packed);
            at += blocks(i).Size;
        }
        appFree(packed);
    } else if (ArIsSaving) {
        DWORD tag[2] = { CompressedTag, CompressedTag };
        *this << tag[0] << tag[1];
        const INT start = Tell();
        TArray<FBlockSizes> blocks;
        blocks.AddItem({ 0, length });
        for (INT done = 0; done < length; done += COMPRESS_BlockSize)
            blocks.AddItem({ 0, length - done < COMPRESS_BlockSize ? length - done : COMPRESS_BlockSize });
        // the sizes are written again when they are known
        for (INT i = 0; i < blocks.Num(); i++)
            *this << blocks(i);
        void* packed = appMalloc(2 * COMPRESS_BlockSize);
        for (INT i = 1; i < blocks.Num(); i++) {
            INT size = 2 * COMPRESS_BlockSize;
            appCompressMemory(flags, packed, size, at, blocks(i).Size);
            Serialize(packed, size);
            blocks(i).Packed = size;
            blocks(0).Packed += size;
            at += blocks(i).Size;
        }
        appFree(packed);
        const INT end = Tell();
        Seek(start);
        for (INT i = 0; i < blocks.Num(); i++)
            *this << blocks(i);
        Seek(end);
    }
}
