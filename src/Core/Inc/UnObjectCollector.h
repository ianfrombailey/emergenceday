// lists the objects that something refers to.
#pragma once

#include "UnArchive.h"
#include "UnTemplate.h"

// 820d36a0, 82430470: lists the objects it is given, each once
class FArchiveObjectReferenceCollector : public FArchive {
public:
    explicit FArchiveObjectReferenceCollector(TArray<UObject*>& objects) : Objects(objects) { ArIsObjectReferenceCollector = 1; }
    FArchive& operator<<(UObject*& object) override
    {
        if (!object)
            return *this;
        for (INT i = 0; i < Objects.Num(); i++)
            if (Objects(i) == object)
                return *this;
        Objects.AddItem(object);
        return *this;
    }

private:
    TArray<UObject*>& Objects; // 0x6c
};
