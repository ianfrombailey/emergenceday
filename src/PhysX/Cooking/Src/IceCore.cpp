#include "IceCore.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace
{
// 8205626c: 828fc330 malloc, 828fbeb8 realloc, 828fbec8 free. mallocDebug returns 0.
class DefaultIceAllocator final : public IceAllocator
{
public:
    void* malloc(size_t size, u32) override { return ::malloc(size); }
    void* mallocDebug(size_t, const char*, u32, const char*, u32) override { return nullptr; }
    void* realloc(void* memory, size_t size) override { return ::realloc(memory, size); }
    void free(void* memory) override { ::free(memory); }
};

DefaultIceAllocator DefaultAllocator; // 82bb4d0c
IceAllocator* CurrentAllocator;       // 82bd26ec

template<class T>
void FreeMember(T*& member)
{
    if (member)
    {
        GetIceAllocator()->free(member);
        member = nullptr;
    }
}
}

// 828fc300
IceAllocator* GetIceAllocator()
{
    if (!CurrentAllocator)
        CurrentAllocator = &DefaultAllocator;
    return CurrentAllocator;
}

// 828fc320
bool SetIceAllocator(IceAllocator* allocator)
{
    CurrentAllocator = allocator;
    return true;
}

// 82920478
int IceRand()
{
    return rand() & 0x7fff;
}

// 829203c0
IceContainer::IceContainer(const IceContainer& other)
{
    if (SetSize(other.CurNbEntries))
        memcpy(Entries, other.Entries, MaxNbEntries * sizeof(u32));
    CurNbEntries = MaxNbEntries;
}

// 829201a0
bool IceContainer::Resize(u32 needed)
{
    if (!(GrowthFactor > 0.0f))
        return false;
    MaxNbEntries = MaxNbEntries ? static_cast<u32>(static_cast<f32>(MaxNbEntries) * GrowthFactor) : 2;
    if (MaxNbEntries < CurNbEntries + needed)
        MaxNbEntries = CurNbEntries + needed;
    u32* entries = static_cast<u32*>(GetIceAllocator()->malloc(MaxNbEntries * sizeof(u32), 0x40));
    if (!entries)
        return false;
    if (CurNbEntries)
        memcpy(entries, Entries, CurNbEntries * sizeof(u32));
    FreeMember(Entries);
    Entries = entries;
    return true;
}

// 829202b8
bool IceContainer::SetSize(u32 count)
{
    Empty();
    if (!count)
        return false;
    MaxNbEntries = count;
    Entries = static_cast<u32*>(GetIceAllocator()->malloc(MaxNbEntries * sizeof(u32), 0x40));
    return Entries != nullptr;
}

// 82920358
bool IceContainer::Delete(u32 entry)
{
    for (u32 i = 0; i < CurNbEntries; ++i)
    {
        if (Entries[i] == entry)
        {
            Entries[i] = Entries[--CurNbEntries];
            return true;
        }
    }
    return false;
}

// 82920440
void IceContainer::InitSharedBuffers(u32 count, u32* entries)
{
    Empty();
    MaxNbEntries = count;
    Entries = entries;
    GrowthFactor = -1.0f;
}

// 82920120
void IceContainer::Empty()
{
    if (GrowthFactor >= 0.0f)
        FreeMember(Entries);
    CurNbEntries = MaxNbEntries = 0;
}

// 82920880
RadixSort::~RadixSort()
{
    if (DeleteRanks)
    {
        FreeMember(Ranks2);
        FreeMember(Ranks);
    }
}

// 82920910
bool RadixSort::Resize(u32 count)
{
    if (!DeleteRanks)
        return true;
    FreeMember(Ranks2);
    FreeMember(Ranks);
    Ranks = static_cast<u32*>(GetIceAllocator()->malloc(count * sizeof(u32), 0x48));
    if (!Ranks)
        return false;
    Ranks2 = static_cast<u32*>(GetIceAllocator()->malloc(count * sizeof(u32), 0x49));
    return Ranks2 != nullptr;
}

// 829209f8
RadixSort& RadixSort::Sort(const u32* input, u32 count, RadixHint hint)
{
    if (!input || !count || count & 0x80000000)
        return *this;
    ++TotalCalls;
    const u32 size = CurrentSize & 0x7fffffff;
    if (count != size)
    {
        if (count > size)
            Resize(count);
        CurrentSize = count | 0x80000000;
    }

    // input that is still sorted in the order of the last ranks needs no pass.
    const bool isSigned = hint != RADIX_UNSIGNED;
    const auto less = [&](u32 a, u32 b) { return isSigned ? static_cast<s32>(a) < static_cast<s32>(b) : a < b; };
    bool sorted = true;
    for (u32 i = 1; i < count && sorted; ++i)
        sorted = RanksInvalid() ? !less(input[i], input[i - 1]) : !less(input[Ranks[i]], input[Ranks[i - 1]]);
    if (sorted)
    {
        ++NbHits;
        if (RanksInvalid())
        {
            // the top bit of the size stays set here, as on the console.
            for (u32 i = 0; i < count; ++i)
                Ranks[i] = i;
        }
        return *this;
    }

    u32 histogram[4][256] = {};
    for (u32 i = 0; i < count; ++i)
        for (u32 pass = 0; pass < 4; ++pass)
            ++histogram[pass][input[i] >> pass * 8 & 0xff];
    u32 nbNegative = 0;
    if (hint == RADIX_SIGNED)
        for (u32 i = 128; i < 256; ++i)
            nbNegative += histogram[3][i];

    for (u32 pass = 0; pass < 4; ++pass)
    {
        const u32* counts = histogram[pass];
        const u32 shift = pass * 8;
        if (counts[input[0] >> shift & 0xff] == count)
            continue;
        u32* link[256];
        if (pass == 3 && isSigned)
        {
            link[0] = Ranks2 + nbNegative;
            for (u32 i = 1; i < 128; ++i)
                link[i] = link[i - 1] + counts[i - 1];
            link[128] = Ranks2;
            for (u32 i = 129; i < 256; ++i)
                link[i] = link[i - 1] + counts[i - 1];
        }
        else
        {
            link[0] = Ranks2;
            for (u32 i = 1; i < 256; ++i)
                link[i] = link[i - 1] + counts[i - 1];
        }
        if (RanksInvalid())
        {
            for (u32 i = 0; i < count; ++i)
                *link[input[i] >> shift & 0xff]++ = i;
            CurrentSize &= 0x7fffffff;
        }
        else
        {
            for (u32 i = 0; i < count; ++i)
                *link[input[Ranks[i]] >> shift & 0xff]++ = Ranks[i];
        }
        u32* swap = Ranks;
        Ranks = Ranks2;
        Ranks2 = swap;
    }
    return *this;
}

// 829095b8
void CustomArray::Init(u32 startSize, const void* input, FILE* file, u32 usedSize)
{
    NewBlock(nullptr, startSize);
    First = Current;
    if (input)
    {
        memcpy(Current->Item, input, startSize);
        Current->Size = usedSize;
    }
    else if (file)
    {
        if (fread(Current->Item, startSize, 1, file) != 1)
            memset(Current->Item, 0, startSize);
        Current->Size = usedSize;
    }
    LastAddress = Current->Item;
}

// 82909828
CustomArray::CustomArray(u32 startSize, const void* input)
{
    Init(startSize, input, nullptr, 0);
}

// 82909880
CustomArray::CustomArray(const char* fileName)
{
    u32 size = 0;
    if (fileName)
    {
        if (FILE* file = fopen(fileName, "rb"))
        {
            fseek(file, 0, SEEK_END);
            size = static_cast<u32>(ftell(file));
            fclose(file);
        }
    }
    FILE* file = fileName ? fopen(fileName, "rb") : nullptr;
    if (!size)
        size = 0x1000;
    // the console leaves the array without a block when the file is missing, every later use would crash.
    Init(size, nullptr, file, 0);
    if (file)
        fclose(file);
}

// 829096a0
CustomArray::~CustomArray()
{
    FreeMember(Collapsed);
    FreeMember(Addresses);
    for (Block* block = First; block;)
    {
        Block* next = block->Next;
        FreeMember(block->Item);
        GetIceAllocator()->free(block);
        block = next;
    }
}

// 829092c8
bool CustomArray::NewBlock(Block* previous, u32 size)
{
    Block* block = static_cast<Block*>(GetIceAllocator()->malloc(sizeof(Block), 0x24));
    if (!block)
        return false;
    block->Next = nullptr;
    block->Max = previous ? previous->Max * 2 : size;
    block->Size = 0;
    block->Item = static_cast<u8*>(GetIceAllocator()->malloc(block->Max, 0x41));
    if (!block->Item)
    {
        GetIceAllocator()->free(block);
        return false;
    }
    Current = block;
    if (previous)
        previous->Next = block;
    return true;
}

// 82909388
bool CustomArray::SaveBlock(const Block* block, FILE* file)
{
    return !block->Size || fwrite(block->Item, 1, block->Size, file) == block->Size;
}

u8* CustomArray::Advance(u32 size)
{
    EndBits();
    if (Current->Size + size > Current->Max)
        NewBlock(Current, 0);
    LastAddress = Current->Item + Current->Size;
    Current->Size += size;
    return LastAddress;
}

u8* CustomArray::Take(u32 size)
{
    BitCount = 0;
    LastAddress = Current->Item + Current->Size;
    Current->Size += size;
    return LastAddress;
}

// 82909428
CustomArray& CustomArray::Store(u8 value)
{
    *Advance(1) = value;
    return *this;
}

// 82909b28
CustomArray& CustomArray::Store(u16 value)
{
    u8* bytes = Advance(2);
    bytes[0] = static_cast<u8>(value >> 8);
    bytes[1] = static_cast<u8>(value);
    return *this;
}

// 82909bb0
CustomArray& CustomArray::Store(u32 value)
{
    u8* bytes = Advance(4);
    for (int i = 0; i < 4; ++i)
        bytes[i] = static_cast<u8>(value >> (24 - i * 8));
    return *this;
}

// 82909c38
CustomArray& CustomArray::Store(f32 value)
{
    u32 bits;
    memcpy(&bits, &value, sizeof(bits));
    return Store(bits);
}

// 82909cc0
CustomArray& CustomArray::Store(const void* buffer, u32 size)
{
    if (buffer)
    {
        EndBits();
        for (const u8* bytes = static_cast<const u8*>(buffer); size; --size)
            Store(*bytes++);
    }
    return *this;
}

CustomArray& CustomArray::StoreBit(bool bit)
{
    BitMask = static_cast<u8>(BitMask << 1 | (bit ? 1 : 0));
    if (++BitCount == 8)
    {
        BitCount = 0;
        Store(BitMask);
    }
    return *this;
}

void CustomArray::StoreBits(u32 value, u32 count)
{
    while (count--)
        StoreBit(value >> count & 1);
}

// 82909770: fills the last byte with zero bits.
CustomArray& CustomArray::EndBits()
{
    while (BitCount)
        StoreBit(false);
    return *this;
}

// 829094b0
u8 CustomArray::GetByte()
{
    return *Take(1);
}

// 829094e8
u16 CustomArray::GetWord()
{
    const u8* bytes = Take(2);
    return static_cast<u16>(bytes[0] << 8 | bytes[1]);
}

// 82909520
u32 CustomArray::GetDword()
{
    return LoadBigU32(Take(4));
}

// 82909558
u8* CustomArray::GetBytes(u32 size)
{
    return Take(size);
}

bool CustomArray::GetBit()
{
    if (!BitCount)
    {
        BitMask = GetByte();
        BitCount = 0x80;
    }
    const bool bit = (BitMask & BitCount) != 0;
    BitCount >>= 1;
    return bit;
}

u32 CustomArray::GetBits(u32 count)
{
    u32 value = 0;
    while (count--)
        value = value << 1 | (GetBit() ? 1 : 0);
    return value;
}

// 82909588
void CustomArray::SetSize(u32 size)
{
    if (size >= Current->Max)
        return;
    Current->Size = size;
    LastAddress = Current->Item + size;
}

// 829093f0
u32 CustomArray::GetOffset() const
{
    u32 size = 0;
    for (const Block* block = First; block; block = block->Next)
        size += block->Size;
    return size;
}

// 82909a08
void* CustomArray::Collapse(void* destination)
{
    EndBits();
    if (!destination)
    {
        FreeMember(Collapsed);
        const u32 size = GetOffset();
        Collapsed = size ? GetIceAllocator()->malloc(size, 0x41) : nullptr;
        destination = Collapsed;
    }
    if (u8* out = static_cast<u8*>(destination))
    {
        for (const Block* block = First; block; block = block->Next)
        {
            memcpy(out, block->Item, block->Size);
            out += block->Size;
        }
    }
    return destination;
}

// 82909958
bool CustomArray::ExportToDisk(FILE* file)
{
    EndBits();
    for (const Block* block = First; block; block = block->Next)
        if (!SaveBlock(block, file))
            return false;
    return true;
}

// 82909d60
bool CustomArray::ExportToDisk(const char* fileName, const char* access)
{
    FILE* file = fopen(fileName, access ? access : "wb");
    if (!file)
        return false;
    const bool result = ExportToDisk(file);
    fclose(file);
    return result;
}

// 82920480: s and t are the weights of p1 and p2 at the closest point.
NxReal IcePointTriangleSqrDist(const NxVec3& point, const NxVec3& p0, const NxVec3& p1, const NxVec3& p2, NxReal* outS, NxReal* outT)
{
    const NxVec3 edge0 = p1 - p0;
    const NxVec3 edge1 = p2 - p0;
    const NxVec3 offset = p0 - point;
    const auto dot = [](const NxVec3& a, const NxVec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    const NxReal a00 = dot(edge0, edge0);
    const NxReal a01 = dot(edge1, edge0);
    const NxReal a11 = dot(edge1, edge1);
    const NxReal b0 = dot(offset, edge0);
    const NxReal b1 = dot(offset, edge1);
    const NxReal c = dot(offset, offset);
    const NxReal det = std::fabs(a11 * a00 - a01 * a01);
    NxReal s = b1 * a01 - b0 * a11;
    NxReal t = b0 * a01 - b1 * a00;
    NxReal distance;

    const auto onEdge0 = [&] {
        t = 0.0f;
        if (-b0 < a00)
        {
            s = -(b0 / a00);
            distance = s * b0 + c;
        }
        else
        {
            s = 1.0f;
            distance = b0 * 2.0f + c + a00;
        }
    };
    const auto onEdge1 = [&] {
        s = 0.0f;
        if (-b1 < a11)
        {
            t = -(b1 / a11);
            distance = t * b1 + c;
        }
        else
        {
            t = 1.0f;
            distance = b1 * 2.0f + c + a11;
        }
    };
    const auto atOrigin = [&] {
        s = 0.0f;
        t = 0.0f;
        distance = c;
    };
    const auto inside = [&] { distance = (t * a01 + s * a00 + b0 * 2.0f) * s + (b1 * 2.0f + (t * a11 + s * a01)) * t + c; };
    const auto atVertex1 = [&] {
        s = 1.0f;
        t = 0.0f;
        distance = b0 * 2.0f + c + a00;
    };
    const auto atVertex2 = [&] {
        s = 0.0f;
        t = 1.0f;
        distance = b1 * 2.0f + c + a11;
    };

    if (s + t > det)
    {
        if (s < 0.0f)
        {
            const NxReal tmp0 = b0 + a01;
            const NxReal tmp1 = b1 + a11;
            if (tmp1 > tmp0)
            {
                const NxReal numerator = tmp1 - tmp0;
                const NxReal denominator = a00 - a01 * 2.0f + a11;
                if (numerator < denominator)
                {
                    s = numerator / denominator;
                    t = 1.0f - s;
                    inside();
                }
                else
                    atVertex1();
            }
            else if (!(tmp1 > 0.0f))
                atVertex2();
            else if (!(b1 < 0.0f))
                atOrigin();
            else
            {
                s = 0.0f;
                t = -(b1 / a11);
                distance = t * b1 + c;
            }
        }
        else if (t < 0.0f)
        {
            const NxReal tmp0 = b1 + a01;
            const NxReal tmp1 = b0 + a00;
            if (tmp1 > tmp0)
            {
                const NxReal numerator = tmp1 - tmp0;
                const NxReal denominator = a00 - a01 * 2.0f + a11;
                if (numerator < denominator)
                {
                    t = numerator / denominator;
                    s = 1.0f - t;
                    inside();
                }
                else
                    atVertex2();
            }
            else if (!(tmp1 > 0.0f))
                atVertex1();
            else if (!(b0 < 0.0f))
                atOrigin();
            else
            {
                t = 0.0f;
                s = -(b0 / a00);
                distance = s * b0 + c;
            }
        }
        else
        {
            const NxReal numerator = b1 + a11 - a01 - b0;
            if (!(numerator > 0.0f))
                atVertex2();
            else
            {
                const NxReal denominator = a00 - a01 * 2.0f + a11;
                if (numerator < denominator)
                {
                    s = numerator / denominator;
                    t = 1.0f - s;
                    inside();
                }
                else
                    atVertex1();
            }
        }
    }
    else if (s < 0.0f)
    {
        if (t < 0.0f && b0 < 0.0f)
            onEdge0();
        else if (!(b1 < 0.0f))
            atOrigin();
        else
            onEdge1();
    }
    else if (t < 0.0f)
    {
        if (!(b0 < 0.0f))
            atOrigin();
        else
            onEdge0();
    }
    else if (det == 0.0f)
    {
        s = 0.0f;
        t = 0.0f;
        distance = 3.4028234663852886e+38f;
    }
    else
    {
        const NxReal inverse = 1.0f / det;
        s = inverse * s;
        t = inverse * t;
        inside();
    }
    if (outS)
        *outS = s;
    if (outT)
        *outT = t;
    return std::fabs(distance);
}
