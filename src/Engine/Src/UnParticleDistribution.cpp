// raw distributions: values baked into a table of evenly spaced times.
#include "UnParticle.h"
#include <cstring>

// 82bf7a78
static DWORD GDistributionSeed = 0;

FLOAT DistributionRand()
{
    GDistributionSeed = GDistributionSeed * 196314165u + 907633515u;
    const DWORD bits = (GDistributionSeed & 0x7fffff) | 0x3f800000;
    FLOAT f;
    std::memcpy(&f, &bits, sizeof f);
    return f - static_cast<FLOAT>(static_cast<INT>(f));
}

// how the entries of a table make the value
enum ERawDistributionOperation { RDO_Uninitialized, RDO_None, RDO_Random, RDO_Extreme };

// 82549e78: the entry at the time and, when the time lies between two, the next one. the first two numbers of the table are the range.
static void GetEntry(const FRawDistribution& raw, FLOAT time, const FLOAT*& entry1, const FLOAT*& entry2, FLOAT& alpha)
{
    entry2 = nullptr;
    const FLOAT* const table = raw.LookupTable.GetData();
    if (time > raw.LookupTableStartTime && raw.LookupTableTimeScale != 0.f) {
        const INT stride = raw.LookupTableElementSize * raw.LookupTableNumElements;
        const INT last = (raw.LookupTable.Num() - 2) / stride - 1;
        time -= raw.LookupTableStartTime;
        INT index = appTrunc(time / raw.LookupTableTimeScale);
        if (index < last) {
            entry2 = table + (index + 1) * stride + 2;
            alpha = (time - index * raw.LookupTableTimeScale) / raw.LookupTableTimeScale;
        } else
            index = last;
        entry1 = table + index * stride + 2;
        return;
    }
    entry1 = table + 2;
}

// 82549f68
static void GetValue(const FRawDistribution& raw, FLOAT time, FLOAT* values, INT count)
{
    const FLOAT* entry1;
    const FLOAT* entry2;
    FLOAT alpha = 0.f;
    GetEntry(raw, time, entry1, entry2, alpha);
    auto read = [&](INT i) { return entry2 ? (entry2[i] - entry1[i]) * alpha + entry1[i] : entry1[i]; };

    const INT element = raw.Op == RDO_Extreme && DistributionRand() > 0.5f ? raw.LookupTableElementSize : 0;
    for (INT i = 0; i < count; i++) {
        values[i] = read(element + i);
        if (raw.Op == RDO_Random) {
            const FLOAT high = read(raw.LookupTableElementSize + i);
            values[i] += (high - values[i]) * DistributionRand();
        }
    }
}

// 8254a530
FLOAT GetValue(const FRawDistributionFloat& raw, FLOAT time, UObject* data)
{
    if (raw.Distribution)
        return raw.Distribution->GetValue(time, data);
    FLOAT value;
    GetValue(raw, time, &value, 1);
    return value;
}

// 8254a610
FVector GetValue(const FRawDistributionVector& raw, FLOAT time, UObject* data, INT lastExtreme)
{
    if (raw.Distribution)
        return raw.Distribution->GetValue(time, data, lastExtreme);
    FLOAT value[3];
    GetValue(raw, time, value, 3);
    return MakeVector(value[0], value[1], value[2]);
}
