#include "UnSecureHash.h"

#include "SystemSettings.h"

#include <cstring>

FQueuedThreadPool* GThreadPool;
TMap<FString, const BYTE*> GFileSHAHashes;

// XamShowDirtyDiscErrorUI, and the end of the game. each platform has its own.
static void appShowDirtyDiscError() { NOT_PORTED(0x827a8870); }

static DWORD Rotate(DWORD value, INT bits) { return value << bits | value >> (32 - bits); }

void FSHA1::Transform(const BYTE block[64])
{
    DWORD w[80];
    for (INT i = 0; i < 16; i++)
        w[i] = static_cast<DWORD>(block[i * 4]) << 24 | block[i * 4 + 1] << 16 | block[i * 4 + 2] << 8 | block[i * 4 + 3];
    for (INT i = 16; i < 80; i++)
        w[i] = Rotate(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    DWORD a = State[0], b = State[1], c = State[2], d = State[3], e = State[4];
    for (INT i = 0; i < 80; i++) {
        const DWORD mix = i < 20 ? (d ^ (b & (c ^ d))) + 0x5a827999
            : i < 40             ? (b ^ c ^ d) + 0x6ed9eba1
            : i < 60             ? ((b & c) | (d & (b | c))) + 0x8f1bbcdc
                                 : (b ^ c ^ d) + 0xca62c1d6;
        const DWORD next = Rotate(a, 5) + mix + e + w[i];
        e = d;
        d = c;
        c = Rotate(b, 30);
        b = a;
        a = next;
    }
    State[0] += a;
    State[1] += b;
    State[2] += c;
    State[3] += d;
    State[4] += e;
}

void FSHA1::Update(const BYTE* data, DWORD length)
{
    DWORD used = Bits / 8 % 64;
    Bits += static_cast<QWORD>(length) * 8;
    while (length) {
        const DWORD part = length < 64 - used ? length : 64 - used;
        memcpy(Buffer + used, data, part);
        data += part;
        length -= part;
        used += part;
        if (used == 64) {
            Transform(Buffer);
            used = 0;
        }
    }
}

void FSHA1::Final(BYTE digest[DigestSize])
{
    BYTE count[8];
    for (INT i = 0; i < 8; i++)
        count[i] = static_cast<BYTE>(Bits >> (56 - i * 8));
    const BYTE end = 0x80, zero = 0;
    Update(&end, 1);
    while (Bits / 8 % 64 != 56)
        Update(&zero, 1);
    Update(count, sizeof(count));
    for (INT i = 0; i < DigestSize; i++)
        digest[i] = static_cast<BYTE>(State[i / 4] >> (24 - i % 4 * 8));
}

void appReadFileHashes()
{
    const BYTE* data;
    DWORD size;
    if (!SystemSettings::GetProgramSection("HashSec", data, size))
        return;
    // a missing name is the padding at the end
    for (DWORD at = 0; at < size && data[at]; at += FSHA1::DigestSize) {
        FString name;
        while (data[at])
            name.AppendChar(data[at++]);
        at++;
        GFileSHAHashes.Set(name, data + at);
    }
}

void FAsyncSHAVerify::DoWork()
{
    UBOOL failed = UnknownIsError;
    const BYTE* const* known = Name.Len() > 0 ? GFileSHAHashes.Find(Name) : nullptr;
    // without a name the hash given with the work counts, and nothing sets that one
    if (known || Name.Len() <= 0) {
        if (known)
            memcpy(Hash, *known, sizeof(Hash));
        FSHA1 sha;
        BYTE digest[FSHA1::DigestSize];
        sha.Update(static_cast<const BYTE*>(Data), Size);
        sha.Final(digest);
        failed = memcmp(digest, Hash, sizeof(Hash)) != 0;
    }
    if (FreeData)
        appFree(Data);
    if (failed)
        appShowDirtyDiscError();
}

UBOOL FBufferReaderWithSHA::CloseBuffer()
{
    if (Data) {
        GThreadPool->AddQueuedWork(new FAsyncSHAVerify(Data, TotalSize(), FreeData, *GetArchiveName().ToString(), UnknownIsError));
        Data = nullptr;
    }
    return !ArIsError;
}
