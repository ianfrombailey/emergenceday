// how packages are packed for a download: five steps, each one makes the text easier for the next.
#include "UnBits.h"
#include "UnFile.h"
#include "UnTemplate.h"
#include <algorithm>
#include <utility>

static BYTE ReadByte(FArchive& in)
{
    BYTE b = 0;
    in.Serialize(&b, 1);
    return b;
}
static void WriteByte(FArchive& out, BYTE b) { out.Serialize(&b, 1); }

class FCodec {
public:
    virtual UBOOL Encode(FArchive& in, FArchive& out) = 0; // 0x0
    virtual UBOOL Decode(FArchive& in, FArchive& out) = 0; // 0x4
    virtual ~FCodec() = default;                           // 0x8, 824f72d0
};

// sorts the text by what follows each byte, so that equal bytes come together (Burrows and Wheeler)
class FCodecBWT : public FCodec {
public:
    UBOOL Encode(FArchive& in, FArchive& out) override;
    UBOOL Decode(FArchive& in, FArchive& out) override;

private:
    static constexpr INT MAX_BUFFER_SIZE = 0x40000;
    static constexpr INT END_OF_TEXT = 256;
};

// counts runs of equal bytes
class FCodecRLE : public FCodec {
public:
    UBOOL Encode(FArchive& in, FArchive& out) override;
    UBOOL Decode(FArchive& in, FArchive& out) override;

private:
    static constexpr BYTE RLE_LEAD = 5; // this many are written out before a count follows
    static void EmitRun(FArchive& out, BYTE value, BYTE count);
};

// writes how long ago a byte came, so that recent ones are small numbers
class FCodecMTF : public FCodec {
public:
    UBOOL Encode(FArchive& in, FArchive& out) override;
    UBOOL Decode(FArchive& in, FArchive& out) override;
};

// gives frequent bytes fewer bits
class FCodecHuffman : public FCodec {
public:
    UBOOL Encode(FArchive& in, FArchive& out) override;
    UBOOL Decode(FArchive& in, FArchive& out) override;

private:
    struct FNode {
        INT Ch;                // 0x00, -1 for a node with children
        INT Count = 0;         // 0x04
        TArray<FNode*> Child;  // 0x08
        TArray<BYTE> Bits;     // 0x14, one entry for each bit

        explicit FNode(INT ch) : Ch(ch) {}
        ~FNode();
        void PrependBit(BYTE bit);
        void WriteTable(FBitWriter& writer);
        void ReadTable(FBitReader& reader);
    };
};

// steps one after the other, each works on what the last one left
class FCodecFull : public FCodec {
public:
    ~FCodecFull() override;
    UBOOL Encode(FArchive& in, FArchive& out) override;
    UBOOL Decode(FArchive& in, FArchive& out) override;
    void AddCodec(FCodec* codec);

private:
    void Code(FArchive& in, FArchive& out, INT step, INT first, UBOOL (FCodec::*function)(FArchive&, FArchive&));

    TArray<FCodec*> Codecs; // 0x4
};

// 824f7398
UBOOL FCodecBWT::Encode(FArchive& in, FArchive& out)
{
    TArray<BYTE> buffer;
    TArray<INT> positions;
    buffer.AddZeroed(MAX_BUFFER_SIZE);
    positions.AddZeroed(MAX_BUFFER_SIZE + 1);
    while (!in.AtEnd()) {
        INT length = std::min(in.TotalSize() - in.Tell(), MAX_BUFFER_SIZE);
        in.Serialize(buffer.GetData(), length);
        for (INT i = 0; i <= length; i++)
            positions(i) = i;
        // 824f7318: a text that is the start of the other one comes by its place
        std::sort(positions.GetData(), positions.GetData() + length + 1, [&](INT a, INT b) {
            for (INT i = 0; i < length - std::max(a, b); i++)
                if (buffer(a + i) != buffer(b + i))
                    return buffer(a + i) < buffer(b + i);
            return a < b;
        });
        INT first = 0;
        INT last = 0;
        for (INT i = 0; i <= length; i++) {
            if (positions(i) == 1)
                first = i;
            else if (positions(i) == 0)
                last = i;
        }
        out.Serialize(&length, sizeof(length));
        out.Serialize(&first, sizeof(first));
        out.Serialize(&last, sizeof(last));
        for (INT i = 0; i <= length; i++)
            out.Serialize(&buffer(positions(i) ? positions(i) - 1 : 0), 1);
    }
    return 0;
}

// 824f7698
UBOOL FCodecBWT::Decode(FArchive& in, FArchive& out)
{
    TArray<BYTE> buffer;
    TArray<INT> next;
    buffer.AddZeroed(MAX_BUFFER_SIZE + 1);
    next.AddZeroed(MAX_BUFFER_SIZE + 1);
    while (!in.AtEnd()) {
        INT length = 0;
        INT first = 0;
        INT last = 0;
        in.Serialize(&length, sizeof(length));
        in.Serialize(&first, sizeof(first));
        in.Serialize(&last, sizeof(last));
        length++;
        in.Serialize(buffer.GetData(), length);

        const auto symbol = [&](INT i) { return i == last ? END_OF_TEXT : INT(buffer(i)); };
        INT place[END_OF_TEXT + 1] = {};
        for (INT i = 0; i < length; i++)
            place[symbol(i)]++;
        INT total = 0;
        for (INT& entry : place) {
            const INT count = entry;
            entry = total;
            total += count;
        }
        for (INT i = 0; i < length; i++)
            next(place[symbol(i)]++) = i;
        for (INT i = 0, at = first; i < length - 1; i++, at = next(at))
            out.Serialize(&buffer(at), 1);
    }
    return 1;
}

// 824f7990
void FCodecRLE::EmitRun(FArchive& out, BYTE value, BYTE count)
{
    for (INT i = std::min(count, RLE_LEAD); i > 0; i--)
        WriteByte(out, value);
    if (count >= RLE_LEAD)
        WriteByte(out, count);
}

// 824f7a38
UBOOL FCodecRLE::Encode(FArchive& in, FArchive& out)
{
    BYTE value = 0;
    BYTE count = 0;
    while (!in.AtEnd()) {
        const BYTE b = ReadByte(in);
        if (b != value || count == 255) {
            EmitRun(out, value, count);
            value = b;
            count = 0;
        }
        count++;
    }
    EmitRun(out, value, count);
    return 0;
}

// 824f7b10
UBOOL FCodecRLE::Decode(FArchive& in, FArchive& out)
{
    INT count = 0;
    BYTE value = 0;
    while (!in.AtEnd()) {
        const BYTE b = ReadByte(in);
        WriteByte(out, b);
        if (b != value) {
            value = b;
            count = 1;
        } else if (++count == RLE_LEAD) {
            for (BYTE left = ReadByte(in); left > RLE_LEAD; left--)
                WriteByte(out, b);
            count = 0;
        }
    }
    return 1;
}

// 824f8920
UBOOL FCodecMTF::Encode(FArchive& in, FArchive& out)
{
    BYTE list[256];
    for (INT i = 0; i < 256; i++)
        list[i] = BYTE(i);
    while (!in.AtEnd()) {
        const BYTE b = ReadByte(in);
        INT i = 0;
        while (i < 256 && list[i] != b)
            i++;
        WriteByte(out, BYTE(i));
        for (; i > 0; i--)
            list[i] = list[i - 1];
        list[0] = b;
    }
    return 0;
}

// 824f8a60
UBOOL FCodecMTF::Decode(FArchive& in, FArchive& out)
{
    BYTE list[256];
    for (INT i = 0; i < 256; i++)
        list[i] = BYTE(i);
    while (!in.AtEnd()) {
        INT i = ReadByte(in);
        const BYTE b = list[i];
        WriteByte(out, b);
        for (; i > 0; i--)
            list[i] = list[i - 1];
        list[0] = b;
    }
    return 1;
}

// 824f7c40
FCodecHuffman::FNode::~FNode()
{
    for (INT i = 0; i < Child.Num(); i++)
        delete Child(i);
}

// 824f7d60
void FCodecHuffman::FNode::PrependBit(BYTE bit)
{
    Bits.InsertItem(bit, 0);
    for (INT i = 0; i < Child.Num(); i++)
        Child(i)->PrependBit(bit);
}

// 824f7dd8
void FCodecHuffman::FNode::WriteTable(FBitWriter& writer)
{
    writer.WriteBit(Child.Num() != 0);
    if (!Child.Num())
        WriteByte(writer, BYTE(Ch));
    for (INT i = 0; i < Child.Num(); i++)
        Child(i)->WriteTable(writer);
}

// 824f7e78
void FCodecHuffman::FNode::ReadTable(FBitReader& reader)
{
    if (!reader.ReadBit()) {
        Ch = ReadByte(reader);
        return;
    }
    Child.AddZeroed(2);
    for (INT i = 0; i < Child.Num(); i++) {
        Child(i) = new FNode(-1);
        Child(i)->ReadTable(reader);
    }
}

// 824f7fb0
UBOOL FCodecHuffman::Encode(FArchive& in, FArchive& out)
{
    const INT start = in.Tell();
    TArray<FNode*> nodes;
    for (INT i = 0; i < 256; i++)
        nodes.AddItem(new FNode(i));
    const TArray<FNode*> leaves = nodes;
    INT total = 0;
    while (!in.AtEnd()) {
        leaves(ReadByte(in))->Count++;
        total++;
    }
    in.Seek(start);
    out.Serialize(&total, sizeof(total));

    const auto pop = [&nodes] {
        FNode* const node = nodes(nodes.Num() - 1);
        nodes.Remove(nodes.Num() - 1);
        return node;
    };
    // the list was never sorted, only unused bytes at its end go away
    while (nodes.Num() > 1 && !nodes(nodes.Num() - 1)->Count)
        delete pop();
    INT bitCount = nodes.Num() * 9;
    while (nodes.Num() > 1) {
        FNode* const parent = new FNode(-1);
        for (INT i = 0; i < 2; i++) {
            FNode* const child = pop();
            parent->Child.AddItem(child);
            child->PrependBit(BYTE(i));
            parent->Count += child->Count;
        }
        INT place = 0;
        while (place < nodes.Num() && nodes(place)->Count >= parent->Count)
            place++;
        nodes.InsertItem(parent, place);
        bitCount++;
    }
    FNode* const root = pop();

    while (!in.AtEnd())
        bitCount += leaves(ReadByte(in))->Bits.Num();
    in.Seek(start);
    FBitWriter writer(bitCount);
    root->WriteTable(writer);
    while (!in.AtEnd()) {
        const FNode* const leaf = leaves(ReadByte(in));
        for (INT i = 0; i < leaf->Bits.Num(); i++)
            writer.WriteBit(leaf->Bits(i));
    }
    out.Serialize(writer.GetData(), writer.GetNumBytes());
    delete root;
    return 0;
}

// 824f8770
UBOOL FCodecHuffman::Decode(FArchive& in, FArchive& out)
{
    INT total = 0;
    in.Serialize(&total, sizeof(total));
    TArray<BYTE> data;
    data.AddZeroed(in.TotalSize() - in.Tell());
    in.Serialize(data.GetData(), data.Num());
    FBitReader reader(data.GetData(), data.Num() * 8);
    FNode root(-1);
    root.ReadTable(reader);
    for (; total > 0; total--) {
        const FNode* node = &root;
        while (node->Ch == -1)
            node = node->Child(reader.ReadBit());
        WriteByte(out, BYTE(node->Ch));
    }
    return 1;
}

// 824f8b68
void FCodecFull::Code(FArchive& in, FArchive& out, INT step, INT first, UBOOL (FCodec::*function)(FArchive&, FArchive&))
{
    TArray<BYTE> inData;
    TArray<BYTE> outData;
    for (INT i = 0; i < Codecs.Num(); i++) {
        FMemoryReader reader(inData.GetData(), inData.Num());
        FMemoryWriter writer(outData);
        const UBOOL bLast = i >= Codecs.Num() - 1;
        (Codecs(first + i * step)->*function)(i ? static_cast<FArchive&>(reader) : in, bLast ? out : static_cast<FArchive&>(writer));
        if (!bLast) {
            std::swap(inData, outData);
            outData.Empty();
        }
    }
}

// 824f8e60
UBOOL FCodecFull::Encode(FArchive& in, FArchive& out)
{
    Code(in, out, 1, 0, &FCodec::Encode);
    return 0;
}

// 824f8e98
UBOOL FCodecFull::Decode(FArchive& in, FArchive& out)
{
    Code(in, out, -1, Codecs.Num() - 1, &FCodec::Decode);
    return 1;
}

// 824f8ed0
void FCodecFull::AddCodec(FCodec* codec) { Codecs.AddItem(codec); }

// 824f8f30
FCodecFull::~FCodecFull()
{
    for (INT i = 0; i < Codecs.Num(); i++)
        delete Codecs(i);
}

void DecompressPackageFile(FArchive& in, FArchive& out)
{
    FCodecFull codec;
    codec.AddCodec(new FCodecRLE);
    codec.AddCodec(new FCodecBWT);
    codec.AddCodec(new FCodecMTF);
    codec.AddCodec(new FCodecRLE);
    codec.AddCodec(new FCodecHuffman);
    codec.Decode(in, out);
}
