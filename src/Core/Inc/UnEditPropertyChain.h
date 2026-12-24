// the way to a property that is changed in the editor.
#pragma once

#include "UnClass.h"

// what a change of a property in the editor went through, from the object down to the property
struct FEditPropertyChain {
    struct FNode {
        UProperty* Property;
        FNode* Next;
        FNode* Prev;
    };

    virtual ~FEditPropertyChain() = default;
    virtual void SetListSize(INT size) { Size = size; }

    FNode* Head = nullptr;               // 0x04
    FNode* Tail = nullptr;               // 0x08
    INT Size = 0;                        // 0x0c
    FNode* ActivePropertyNode = nullptr; // 0x10
};
