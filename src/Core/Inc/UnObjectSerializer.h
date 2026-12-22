// lets the collector see references held by things that are not objects.
#pragma once

#include "UnClass.h"

class FSerializableObject {
public:
    virtual ~FSerializableObject() = default;
    virtual void Serialize(FArchive& ar) = 0; // 0x04
};

// one object that lists them. it passes everything it is asked to serialize on to them.
class UObjectSerializer : public UObject {
    DECLARE_CLASS(UObjectSerializer, UObject, UObject, 0x10000008, "Core", "Engine")

    TArray<FSerializableObject*> SerializableObjects; // 0x3c

    static UObjectSerializer* Instance; // 82bf7de0

    void Serialize(FArchive& ar) override;                          // 8232aac8
    void FinishDestroy() override;                                  // 8232ab30
    void AddReferencedObjects(TArray<UObject*>& objects) override;  // 82444358
};
