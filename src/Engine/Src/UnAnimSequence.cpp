// animations and their sets: raw and compressed tracks, the pose at a time, and which track moves which bone of a mesh.
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "Decomp.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnCountMem.h"
#include "UnFile.h"
#include "UnLazyArray.h"
#include "UnMisc.h"

constexpr DWORD PKG_ContainsMap = 0x20000;

// true for templates and default objects, and for what is inside of them
static UBOOL IsInTemplate(const UObject* object)
{
    for (; object; object = object->Outer)
        if (object->ObjectFlags & (RF_ArchetypeObject | RF_ClassDefaultObject))
            return 1;
    return 0;
}

template <class T>
static void Shrink(TArray<T>& array)
{
    if (array.ArrayMax != array.ArrayNum) {
        array.ArrayMax = array.ArrayNum;
        array.Realloc(sizeof(T), DEFAULT_ALIGNMENT);
    }
}

// parts and size of a part of a packed rotation, by AnimationCompressionFormat
static const INT CompressedRotationNum[] = {4, 3, 3, 1, 1, 1};     // 82083f48
static const INT CompressedRotationStrides[] = {4, 4, 2, 4, 4, 4}; // 82083f60
// the least and the range of the parts, in front of the rotations of a track that has more than one
constexpr INT RotationBoundsSize = 6 * sizeof(FLOAT);

// packed rotations have no w. it is never negative.
static FQuat MakeQuatNoW(FLOAT x, FLOAT y, FLOAT z)
{
    const FLOAT wSquared = 1.f - x * x - y * y - z * z;
    return {x, y, z, wSquared > 0.f ? std::sqrt(wSquared) : 0.f};
}

// 823e2150
static FQuat DecompressFloat96NoW(const FLOAT* v) { return MakeQuatNoW(v[0], v[1], v[2]); }

// 823e1fe8
static FQuat DecompressFixed48NoW(const WORD* v)
{
    constexpr FLOAT scale = 1.f / 32767.f;
    return MakeQuatNoW((v[0] - 32767) * scale, (v[1] - 32767) * scale, (v[2] - 32767) * scale);
}

struct FPacked111110 {
    INT X, Y, Z;
    explicit FPacked111110(DWORD packed) : X(packed >> 21), Y(packed >> 10 & 0x7ff), Z(packed & 0x3ff) {}
};

// 823e2098
static FQuat DecompressFixed32NoW(DWORD packed)
{
    const FPacked111110 v(packed);
    return MakeQuatNoW((v.X - 1023) * (1.f / 1023.f), (v.Y - 1023) * (1.f / 1023.f), (v.Z - 511) * (1.f / 511.f));
}

// 823e21a8
static FQuat DecompressIntervalFixed32NoW(DWORD packed, const FLOAT* mins, const FLOAT* ranges)
{
    const FPacked111110 v(packed);
    return MakeQuatNoW((v.X - 1023) * (1.f / 1023.f) * ranges[0] + mins[0], (v.Y - 1023) * (1.f / 1023.f) * ranges[1] + mins[1],
                       (v.Z - 511) * (1.f / 511.f) * ranges[2] + mins[2]);
}

// a sign, three bits of exponent and the rest mantissa
static FLOAT UnpackSmallFloat(DWORD packed, INT mantissaBits)
{
    if (!packed)
        return 0.f;
    const DWORD bits = (packed >> (mantissaBits + 3)) << 31 | ((packed >> mantissaBits & 7) + 123) << 23
        | (packed & ((1u << mantissaBits) - 1)) << (23 - mantissaBits);
    FLOAT f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

// 823e2288
static FQuat DecompressFloat32NoW(DWORD packed)
{
    const FPacked111110 v(packed);
    return MakeQuatNoW(UnpackSmallFloat(v.X, 7), UnpackSmallFloat(v.Y, 7), UnpackSmallFloat(v.Z, 6));
}

// 823e4ca0
static FQuat GetCompressedRotation(const BYTE* stream, INT key, UBOOL bHasBounds, INT format)
{
    const FLOAT* bounds = reinterpret_cast<const FLOAT*>(stream);
    if (!bHasBounds)
        return DecompressFloat96NoW(bounds);
    const BYTE* data = stream + RotationBoundsSize + CompressedRotationStrides[format] * CompressedRotationNum[format] * key;
    switch (format) {
    case ACF_Float96NoW: return DecompressFloat96NoW(reinterpret_cast<const FLOAT*>(data));
    case ACF_Fixed48NoW: return DecompressFixed48NoW(reinterpret_cast<const WORD*>(data));
    case ACF_IntervalFixed32NoW: return DecompressIntervalFixed32NoW(*reinterpret_cast<const DWORD*>(data), bounds, bounds + 3);
    case ACF_Fixed32NoW: return DecompressFixed32NoW(*reinterpret_cast<const DWORD*>(data));
    case ACF_Float32NoW: return DecompressFloat32NoW(*reinterpret_cast<const DWORD*>(data));
    default: return *reinterpret_cast<const FQuat*>(data);
    }
}

// the keys around a time and the way between them. a loop ends with the first key again.
struct FKeyPair {
    INT First, Second;
    FLOAT Alpha;

    FKeyPair(INT numKeys, FLOAT time, FLOAT length, UBOOL bLooping)
    {
        const INT numIntervals = bLooping ? numKeys : numKeys - 1;
        const FLOAT position = time / (length / static_cast<FLOAT>(numIntervals));
        const INT floor = static_cast<INT>(std::floor(position)), last = numKeys - 1;
        First = floor < 0 ? 0 : floor < last ? floor : last;
        Alpha = position - static_cast<FLOAT>(First);
        Second = First + 1;
        if (Second == numKeys)
            Second = bLooping ? 0 : First;
    }
};

static FVector Lerp(const FVector& a, const FVector& b, FLOAT alpha) { return a + (b - a) * alpha; }

static FQuat LerpRotation(const FQuat& a, const FQuat& b, FLOAT alpha)
{
    FQuat q = SlerpQuat(a, b, alpha);
    NormalizeQuat(q);
    return q;
}

// 823e4d68
static void GetCompressedBoneAtom(FBoneAtom& outAtom, const BYTE* translationStream, INT numTranslations, const BYTE* rotationStream,
                                  INT numRotations, INT rotationFormat, FLOAT length, FLOAT time, UBOOL bLooping)
{
    outAtom.Scale = 1.f;
    if (numTranslations == 0 || numRotations == 0) {
        outAtom.Rotation = QuatIdentity;
        outAtom.Translation = MakeVector(0.f, 0.f, 0.f);
        return;
    }
    const FVector* translations = reinterpret_cast<const FVector*>(translationStream);
    const UBOOL bHasBounds = numRotations > 1;
    if (!(time > 0.f)) {
        outAtom.Translation = translations[0];
        outAtom.Rotation = GetCompressedRotation(rotationStream, 0, bHasBounds, rotationFormat);
        return;
    }
    if (!(time < length)) {
        outAtom.Translation = translations[numTranslations - 1];
        outAtom.Rotation = GetCompressedRotation(rotationStream, numRotations - 1, bHasBounds, rotationFormat);
        return;
    }
    if (numTranslations == 1) {
        outAtom.Translation = translations[0];
    } else {
        const FKeyPair keys(numTranslations, time, length, bLooping);
        outAtom.Translation = Lerp(translations[keys.First], translations[keys.Second], keys.Alpha);
    }
    if (numRotations == 1) {
        outAtom.Rotation = DecompressFloat96NoW(reinterpret_cast<const FLOAT*>(rotationStream));
    } else {
        const FKeyPair keys(numRotations, time, length, bLooping);
        outAtom.Rotation = LerpRotation(GetCompressedRotation(rotationStream, keys.First, 1, rotationFormat),
                                        GetCompressedRotation(rotationStream, keys.Second, 1, rotationFormat), keys.Alpha);
    }
}

// 823e51c0
void UAnimSequence::GetBoneAtom(FBoneAtom& outAtom, INT trackIndex, UBOOL bLooping, UBOOL bUseRawData, FLOAT time) const
{
    if (!bUseRawData && CompressedTrackOffsets.Num() > 0) {
        const INT* offsets = &CompressedTrackOffsets(trackIndex * 4);
        const BYTE* stream = CompressedByteStream.GetData();
        GetCompressedBoneAtom(outAtom, stream + offsets[0], offsets[1], stream + offsets[2], offsets[3], RotationCompressionFormat,
                              SequenceLength, time, bLooping);
        return;
    }

    outAtom.Scale = 1.f;
    if (trackIndex >= RawAnimData.Num()) {
        outAtom.Rotation = QuatIdentity;
        outAtom.Translation = MakeVector(0.f, 0.f, 0.f);
        return;
    }
    const FRawAnimSequenceTrack& track = RawAnimData(trackIndex);
    const TArray<FVector>& positions = track.PosKeys;
    const TArray<FQuat>& rotations = track.RotKeys;
    const INT numKeys = track.KeyTimes.Num();
    if (numKeys == 0 || positions.Num() == 0 || rotations.Num() == 0) {
        // the original goes on and reads the first keys of an empty track
        outAtom.Rotation = QuatIdentity;
        outAtom.Translation = MakeVector(0.f, 0.f, 0.f);
        if (positions.Num() == 0 || rotations.Num() == 0)
            return;
    }
    if (!(time > 0.f) || numKeys == 1) {
        outAtom.Translation = positions(0);
        outAtom.Rotation = rotations(0);
        return;
    }
    const auto positionAt = [&](INT key) -> const FVector& { return positions(key > positions.Num() - 1 ? positions.Num() - 1 : key); };
    const auto rotationAt = [&](INT key) -> const FQuat& { return rotations(key > rotations.Num() - 1 ? rotations.Num() - 1 : key); };
    if (!(time < SequenceLength)) {
        outAtom.Translation = positionAt(numKeys - 1);
        outAtom.Rotation = rotationAt(numKeys - 1);
        return;
    }
    const FKeyPair keys(numKeys, time, SequenceLength, bLooping);
    outAtom.Translation = Lerp(positionAt(keys.First), positionAt(keys.Second), keys.Alpha);
    outAtom.Rotation = LerpRotation(rotationAt(keys.First), rotationAt(keys.Second), keys.Alpha);
}

static FArchive& operator<<(FArchive& ar, FRawAnimSequenceTrack& track) { return ar << track.PosKeys << track.RotKeys << track.KeyTimes; }

// 823e23a8: a track of the first packed format. its bytes are thrown away.
static FArchive& operator<<(FArchive& ar, FCompressedTrack& track)
{
    INT numBytes = 0;
    ar << numBytes;
    TArray<BYTE> bytes;
    bytes.AddZeroed(numBytes);
    ar.Serialize(bytes.GetData(), numBytes);
    ar << track.Times;
    for (FLOAT& f : track.Mins)
        ar << f;
    for (FLOAT& f : track.Ranges)
        ar << f;
    return ar;
}

static void SerializeFloats(FArchive& ar, BYTE*& data, INT count)
{
    for (INT i = 0; i < count; i++, data += sizeof(FLOAT))
        SerializeNumber(ar, *reinterpret_cast<FLOAT*>(data));
}

// a packed rotation is made of numbers of two or four bytes
static void SerializeRotationPart(FArchive& ar, BYTE* data, INT stride)
{
    if (stride == sizeof(WORD))
        SerializeNumber(ar, *reinterpret_cast<WORD*>(data));
    else
        SerializeNumber(ar, *reinterpret_cast<DWORD*>(data));
}

// the keys of all tracks part by part, in the order of the offsets. the archive is on the packed bytes.
static void SerializeTracks(UAnimSequence* sequence, FArchive& ar, UBOOL bPadded)
{
    const INT stride = CompressedRotationStrides[sequence->RotationCompressionFormat];
    const INT numParts = CompressedRotationNum[sequence->RotationCompressionFormat];
    BYTE* stream = sequence->CompressedByteStream.GetData();
    for (INT i = 0; i < sequence->CompressedTrackOffsets.Num() / 4; i++) {
        const INT* offsets = &sequence->CompressedTrackOffsets(i * 4);
        BYTE* data = stream + offsets[0];
        SerializeFloats(ar, data, offsets[1] * 3);
        data = stream + offsets[2];
        if (offsets[3] > 1) {
            SerializeFloats(ar, data, 6);
            for (INT part = 0; part < offsets[3] * numParts; part++, data += stride)
                SerializeRotationPart(ar, data, stride);
        } else if (offsets[3] == 1) {
            SerializeFloats(ar, data, 3);
        }
        if (!bPadded)
            continue;
        if (ar.ArIsSaving) {
            for (INT pad = Align(ar.Tell(), 4) - ar.Tell(); pad > 0; pad--) {
                BYTE filler = 0x55;
                ar << filler;
            }
        } else if (const INT pad = static_cast<INT>(Align(data - stream, 4) - (data - stream))) {
            ar.Serialize(data, pad);
        }
    }
}

// port: the packed bytes of an animation read a piece at a time. a cutscene's has over 3 MB, a whole copy beside it finds no room late in a session
class FPackedTracksReader final : public FArchive {
public:
    FPackedTracksReader(FArchive& from, INT size) : From(from), Left(size)
    {
        ArIsLoading = 1;
        ArIsPersistent = 1;
        ArForceByteSwapping = from.ArForceByteSwapping;
        Buffer.Empty(std::min(size, PieceBytes));
        Buffer.AddZeroed(std::min(size, PieceBytes));
    }
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override
    {
        BYTE* to = static_cast<BYTE*>(data);
        while (length > 0) {
            if (At == Held && !ReadPiece()) {
                std::memset(to, 0, length);
                return;
            }
            const INT count = std::min(length, Held - At);
            std::memcpy(to, &Buffer(At), count);
            At += count;
            to += count;
            length -= count;
        }
    }
    // the archive below has to stand behind all of it
    void SkipRest()
    {
        while (ReadPiece()) {
        }
    }

private:
    static constexpr INT PieceBytes = 0x10000;
    UBOOL ReadPiece()
    {
        At = 0;
        Held = std::min(Left, PieceBytes);
        if (Held <= 0)
            return Held = 0;
        From.Serialize(Buffer.GetData(), Held);
        Left -= Held;
        return 1;
    }

    FArchive& From;
    TArray<BYTE> Buffer;
    INT Left;
    INT At = 0;
    INT Held = 0;
};

static void LoadTracks(UAnimSequence* sequence, FArchive& ar, UBOOL bPadded)
{
    INT numBytes = 0;
    ar << numBytes;
    FPackedTracksReader reader(ar, numBytes);
#if defined(__vita__)
    // the bake tour poses nobody, and with the animations of all its levels it runs out of memory
    static const bool bTour = std::getenv("EDAY_TOUR") != nullptr;
    if (bTour) {
        reader.SkipRest();
        sequence->CompressedTrackOffsets.Empty();
        sequence->CompressedByteStream.Empty();
        return;
    }
#endif
    // these packages were written with an other packing
    if (ar.ArVer == 0x123 && sequence->RotationCompressionFormat == ACF_Fixed48NoW) {
        reader.SkipRest();
        sequence->CompressedTrackOffsets.Empty();
        sequence->CompressedByteStream.Empty();
        return;
    }
    sequence->CompressedByteStream.Empty(numBytes);
    sequence->CompressedByteStream.AddZeroed(numBytes);
    SerializeTracks(sequence, reader, bPadded);
    reader.SkipRest();
}

// 823e2518
void UAnimSequence::Serialize(FArchive& ar)
{
    UObject::Serialize(ar);
    if (ar.ArVer < 0x10a) {
        TLazyArray<FRawAnimSequenceTrack> oldTracks;
        ar << oldTracks;
        RawAnimData = oldTracks.Array;
    }
    if (ar.ArVer >= 0x174) {
        if (ar.ArIsLoading) {
            LoadTracks(this, ar, 1);
        } else if (ar.ArIsSaving || ar.ArIsCountingMemory) {
            TArray<BYTE> bytes;
            FMemoryWriter writer(bytes);
            writer.ArForceByteSwapping = ar.ArForceByteSwapping;
            SerializeTracks(this, writer, 1);
            INT numBytes = bytes.Num();
            ar << numBytes;
            ar.Serialize(bytes.GetData(), bytes.Num());
            ar.CountBytes(bytes.Num(), bytes.Num());
        }
    } else if (ar.ArVer >= 0x123) {
        if (ar.ArIsLoading)
            LoadTracks(this, ar, 0);
    } else if (ar.ArVer >= 0x121 && ar.ArIsLoading) {
        // translations, then rotations. the sequence is compressed again from the raw data.
        for (INT list = 0; list < 2; list++) {
            FCompressedTrack track;
            INT numTracks = 0;
            ar << numTracks;
            for (INT i = 0; i < numTracks; i++)
                ar << track;
        }
    }
}

// 823e2390
INT UAnimSequence::GetResourceSize() { return CompressedByteStream.Num() + CompressedTrackOffsets.Num() * static_cast<INT>(sizeof(INT)); }

// 823e4418: only the packed tracks stay
void UAnimSequence::StripData()
{
    for (INT i = 0; i < RawAnimData.Num(); i++) {
        RawAnimData(i).PosKeys.Empty();
        RawAnimData(i).RotKeys.Empty();
        RawAnimData(i).KeyTimes.Empty();
    }
    RawAnimData.Empty();
    TranslationData.Empty();
    RotationData.Empty();
}

// 823e4590
void UAnimSequence::PreSave()
{
    if (GIsCooking)
        CompressionScheme = nullptr;
}

// 823e45b0
void UAnimSequence::PostLoad()
{
    UObject::PostLoad();
    // 823e7370
    Sort(Notifies.GetData(), Notifies.Num(), [](const FAnimNotifyEvent& a, const FAnimNotifyEvent& b) { return a.Time > b.Time ? 1 : a.Time < b.Time ? -1 : 0; });
}

// 823e45e8
void UAnimSequence::PostEditChange(UProperty* property)
{
    UObject::PostEditChange(property);
    // a template or a default object does not make its package dirty
    if (!IsInTemplate(this))
        MarkPackageDirty();
}

template <class T>
static void AddKeyTimes(TArray<FLOAT>& times, const TArray<T>& keys, FLOAT length)
{
    if (keys.Num() > 1) {
        const FLOAT interval = length / static_cast<FLOAT>(keys.Num() - 1);
        for (INT i = 0; i < keys.Num(); i++)
            times.AddItem(static_cast<FLOAT>(i) * interval);
    } else {
        times.AddItem(0.f);
    }
}

// 823e4648: a compressor works on translations and rotations by themselves
void SeparateRawDataIntoTracks(const TArray<FRawAnimSequenceTrack>& rawAnimData, FLOAT length, TArray<FTranslationTrack>& translationData,
                               TArray<FRotationTrack>& rotationData)
{
    const INT numTracks = rawAnimData.Num();
    translationData.Empty(numTracks);
    rotationData.Empty(numTracks);
    translationData.AddZeroed(numTracks);
    rotationData.AddZeroed(numTracks);
    for (INT i = 0; i < numTracks; i++) {
        const FRawAnimSequenceTrack& raw = rawAnimData(i);
        if (raw.PosKeys.Num() == 0 || raw.RotKeys.Num() == 0)
            continue;
        FTranslationTrack& translation = translationData(i);
        FRotationTrack& rotation = rotationData(i);
        for (INT j = 0; j < raw.PosKeys.Num(); j++)
            translation.PosKeys.AddItem(raw.PosKeys(j));
        for (INT j = 0; j < raw.RotKeys.Num(); j++)
            rotation.RotKeys.AddItem(raw.RotKeys(j));
        AddKeyTimes(translation.Times, translation.PosKeys, length);
        AddKeyTimes(rotation.Times, rotation.RotKeys, length);
        Shrink(translation.PosKeys);
        Shrink(translation.Times);
        Shrink(rotation.RotKeys);
        Shrink(rotation.Times);
    }
}

// 824ed108
void UAnimationCompressionAlgorithm_BitwiseCompressOnly::DoReduction(UAnimSequence* sequence)
{
    SeparateRawDataIntoTracks(sequence->RawAnimData, sequence->SequenceLength, sequence->TranslationData, sequence->RotationData);
}

// 824ed1a0: short tracks keep all their keys
template <class T> static void CopyEverySecondKey(TArray<T>& to, const TArray<T>& from, INT minKeys, INT firstKey)
{
    if (from.Num() < minKeys)
        for (INT i = 0; i < from.Num(); i++)
            to.AddItem(from(i));
    else
        for (INT i = firstKey; i < from.Num(); i += 2)
            to.AddItem(from(i));
}
void UAnimationCompressionAlgorithm_RemoveEverySecondKey::DoReduction(UAnimSequence* sequence)
{
    const INT numTracks = sequence->RawAnimData.Num();
    sequence->TranslationData.Empty(numTracks);
    sequence->RotationData.Empty(numTracks);
    sequence->TranslationData.AddZeroed(numTracks);
    sequence->RotationData.AddZeroed(numTracks);
    const INT firstKey = bStartAtSecondKey ? 1 : 0;
    for (INT i = 0; i < numTracks; i++) {
        const FRawAnimSequenceTrack& raw = sequence->RawAnimData(i);
        FTranslationTrack& translation = sequence->TranslationData(i);
        FRotationTrack& rotation = sequence->RotationData(i);
        CopyEverySecondKey(translation.PosKeys, raw.PosKeys, MinKeys, firstKey);
        CopyEverySecondKey(rotation.RotKeys, raw.RotKeys, MinKeys, firstKey);
        AddKeyTimes(translation.Times, translation.PosKeys, sequence->SequenceLength);
        AddKeyTimes(rotation.Times, rotation.RotKeys, sequence->SequenceLength);
        Shrink(translation.PosKeys);
        Shrink(translation.Times);
        Shrink(rotation.RotKeys);
        Shrink(rotation.Times);
    }
}

// 824eda68: a track that never moves away from its first key keeps only that one
static UBOOL StaysNearFirstKey(const TArray<FVector>& keys, FLOAT maxDistance)
{
    for (INT i = 1; i < keys.Num(); i++) {
        const FVector offset = keys(0) - keys(i);
        if (std::sqrt(offset.X * offset.X + (offset.Y * offset.Y + offset.Z * offset.Z)) > maxDistance)
            return 0;
    }
    return 1;
}
static UBOOL StaysNearFirstKey(const TArray<FQuat>& keys, FLOAT maxAngle)
{
    const FQuat& a = keys(0);
    for (INT i = 1; i < keys.Num(); i++) {
        const FQuat& b = keys(i);
        const FLOAT cosine = a.X * b.X + (b.W * a.W + (b.Z * a.Z + b.Y * a.Y));
        const FLOAT angle =
            std::fabs(cosine) < 0.9999999f ? static_cast<FLOAT>(static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(cosine))) * 0.3183098861837907) : 0.f;
        if (angle > maxAngle)
            return 0;
    }
    return 1;
}
template <class T> static void KeepFirst(TArray<T>& keys)
{
    keys.Remove(1, keys.Num() - 1);
    Shrink(keys);
}
void UAnimationCompressionAlgorithm_RemoveTrivialKeys::DoReduction(UAnimSequence* sequence)
{
    for (INT i = 0; i < sequence->RawAnimData.Num(); i++) {
        FRawAnimSequenceTrack& raw = sequence->RawAnimData(i);
        if (raw.KeyTimes.Num() <= 0)
            continue;
        if (raw.PosKeys.Num() > 1 && StaysNearFirstKey(raw.PosKeys, MaxPosDiff))
            KeepFirst(raw.PosKeys);
        if (raw.RotKeys.Num() > 1 && StaysNearFirstKey(raw.RotKeys, MaxAngleDiff))
            KeepFirst(raw.RotKeys);
        if (raw.PosKeys.Num() == 1 && raw.RotKeys.Num() == 1)
            KeepFirst(raw.KeyTimes);
    }
    SeparateRawDataIntoTracks(sequence->RawAnimData, sequence->SequenceLength, sequence->TranslationData, sequence->RotationData);
}

// 824edde0
void UAnimationCompressionAlgorithm_RevertToRaw::DoReduction(UAnimSequence* sequence)
{
    sequence->TranslationData.Empty();
    sequence->RotationData.Empty();
    sequence->CompressedTrackOffsets.Empty();
    sequence->CompressedByteStream.Empty();
}

// 823e55b8
static void BuildLinkup(FAnimSetMeshLinkup& linkup, USkeletalMesh* mesh, UAnimSet* set)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh);
    linkup.BoneToTrackTable.Empty();
    linkup.BoneToTrackTable.AddZeroed(skeleton.Num());
    linkup.BoneUseAnimTranslation.Empty();
    linkup.BoneUseAnimTranslation.AddZeroed(skeleton.Num());
    for (INT i = 0; i < skeleton.Num(); i++) {
        linkup.BoneToTrackTable(i) = set->TrackBoneNames.FindItem(skeleton(i).Name);
        linkup.BoneUseAnimTranslation(i) = set->UseTranslationBoneNames.FindItem(skeleton(i).Name) != -1;
    }
    linkup.SkelMeshPathName = mesh->GetPathName();
}

// 823e58f0
INT UAnimSet::GetMeshLinkupIndex(USkeletalMesh* mesh)
{
    const FString path = mesh->GetPathName();
    for (INT i = 0; i < LinkupCache.Num(); i++)
        if (path == LinkupCache(i).SkelMeshPathName)
            return i;
    const INT index = LinkupCache.AddZeroed();
    BuildLinkup(LinkupCache(index), mesh, this);
    return index;
}

// 823e57a0
void UAnimSet::PostLoad()
{
    UObject::PostLoad();
    // sets in a map do not outlive it
    if ((static_cast<UPackage*>(GetOutermost())->PackageFlags & PKG_ContainsMap) && (ObjectFlags & RF_Standalone)) {
        ObjectFlags &= ~RF_Standalone;
        for (INT i = 0; i < Sequences.Num(); i++)
            if (Sequences(i))
                Sequences(i)->ObjectFlags &= ~RF_Standalone;
    }
}

// 823e5878
UAnimSequence* UAnimSet::FindAnimSequence(FName sequenceName)
{
    if (sequenceName != NAME_None)
        for (INT i = 0; i < Sequences.Num(); i++)
            if (Sequences(i)->SequenceName == sequenceName)
                return Sequences(i);
    return nullptr;
}

// 823e5ae0
INT UAnimSet::GetResourceSize()
{
    FArchiveCountMem count(this);
    INT size = static_cast<INT>(count.GetNum());
    for (INT i = 0; i < Sequences.Num(); i++)
        size += Sequences(i)->GetResourceSize();
    return size;
}

// 823e5f70: a list of all animations with the number of their keys, for the console
void ListAnimSequences(FOutputDevice& ar)
{
    INT numTranslationFormat[6] = {}, numRotationFormat[6] = {};
    ar.Logf(TEXT(" %60s %s %s"), TEXT("Sequence Name"), TEXT("NTT/NRT NT1/NR1"), TEXT("TotTrnKys TotRotKys"));
    INT numTranslationTracks = 0, numRotationTracks = 0, numSingleTranslations = 0, numSingleRotations = 0;
    for (FObjectIterator it(UAnimSequence::StaticClass()); it; ++it) {
        const UAnimSequence* sequence = static_cast<UAnimSequence*>(*it);
        const INT numTracks = sequence->CompressedTrackOffsets.Num() / 4;
        numTranslationFormat[sequence->TranslationCompressionFormat]++;
        numRotationFormat[sequence->RotationCompressionFormat]++;
        numTranslationTracks += numTracks;
        numRotationTracks += numTracks;
        INT translationKeys = 0, rotationKeys = 0, singleTranslations = 0, singleRotations = 0;
        for (INT i = 0; i < numTracks; i++) {
            const INT* offsets = &sequence->CompressedTrackOffsets(i * 4);
            translationKeys += offsets[1];
            singleTranslations += offsets[1] == 1;
            rotationKeys += offsets[3];
            singleRotations += offsets[3] == 1;
        }
        numSingleTranslations += singleTranslations;
        numSingleRotations += singleRotations;
        ar.Logf(TEXT(" %60s % 3i/%3i %3i/%3i % 10i %10i"), *sequence->SequenceName.ToString(), numTracks, numTracks, singleTranslations,
                singleRotations, translationKeys, rotationKeys);
    }
    ar.Logf(TEXT("======================================================================"));
    ar.Logf(TEXT("Total Num Tracks: %i trans, %i rot, %i trans1, %i rot1"), numTranslationTracks, numRotationTracks, numSingleTranslations,
            numSingleRotations);
}
