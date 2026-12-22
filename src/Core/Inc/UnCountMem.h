// adds up the memory of the arrays of an object.
#pragma once

#include "UnObjBase.h"

// 8248f3e8, 8248f408. making one counts the object, 822b9300
class FArchiveCountMem : public FArchive {
public:
    explicit FArchiveCountMem(UObject* object)
    {
        ArIsCountingMemory = 1;
        object->Serialize(*this);
    }
    using FArchive::operator<<;
    void CountBytes(DWORD num, DWORD max) override
    {
        Num += num;
        Max += max;
    }
    DWORD GetNum() const { return Num; }
    DWORD GetMax() const { return Max; }

private:
    DWORD Num = 0; // 0x6c
    DWORD Max = 0; // 0x70
};
