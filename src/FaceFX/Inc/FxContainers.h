// FaceFX's containers: the growing array and the circular list with a sentinel.
#pragma once

#include <new>

#include "FxString.h"

namespace OC3Ent {
namespace Face {

// an array that doubles as it grows (0x0c bytes). the addresses are in the claims file by element type.
template <class T>
class FxArray {
public:
    FxArray() : Data(nullptr), Allocated(0), Size(0) {}
    // room for count elements, none used
    explicit FxArray(u32 count)
        : Data(count ? static_cast<T*>(FxAlloc(count * sizeof(T))) : nullptr), Allocated(count), Size(0)
    {
    }
    ~FxArray()
    {
        for (u32 i = 0; i < Size; i++)
            Data[i].~T();
        FxFree(Data, Allocated * sizeof(T));
        Data = nullptr;
        Size = 0;
        Allocated = 0;
    }
    FxArray(const FxArray& other) : FxArray(other.Size)
    {
        for (; Size < other.Size; Size++)
            new (&Data[Size]) T(other.Data[Size]);
    }
    // a copy swapped in
    FxArray& operator=(const FxArray& other)
    {
        FxArray copy(other);
        SwapIn(copy);
        return *this;
    }
    // moved to a block of count when it holds less
    void Reserve(u32 count)
    {
        if (Allocated >= count)
            return;
        FxArray grown(count);
        CopyTo(grown);
        SwapIn(grown);
    }
    // added at the end, the block doubled (to 1 from none) when full
    void PushBack(const T& element)
    {
        if (Size < Allocated) {
            new (&Data[Size]) T(element);
            Size++;
            return;
        }
        FxArray grown(Allocated ? Allocated * 2 : 1);
        CopyTo(grown);
        new (&grown.Data[grown.Size]) T(element);
        grown.Size++;
        SwapIn(grown);
    }
    // emptied, the block freed
    void Clear()
    {
        FxArray empty;
        SwapIn(empty);
    }
    // an element taken out, the ones after it moved down
    void RemoveAt(u32 index)
    {
        for (; index + 1 < Size; index++)
            Data[index] = Data[index + 1];
        Size--;
        Data[Size].~T();
    }
    // the index of the first element equal to a value, -1 for none
    template <class U>
    u32 Find(const U& value) const
    {
        for (u32 i = 0; i < Size; i++) {
            if (Data[i] == value)
                return i;
        }
        return 0xffffffff;
    }
    u32 Length() const { return Size; }
    T& operator[](u32 index) { return Data[index]; }
    const T& operator[](u32 index) const { return Data[index]; }

    // the old block goes to other (and is freed with it)
    void SwapIn(FxArray& other)
    {
        T* data = Data;
        u32 allocated = Allocated;
        u32 size = Size;
        Data = other.Data;
        Allocated = other.Allocated;
        Size = other.Size;
        other.Data = data;
        other.Allocated = allocated;
        other.Size = size;
    }

    T* Data;        // 0x00
    u32 Allocated;  // 0x04
    u32 Size;       // 0x08

private:
    void CopyTo(FxArray& other)
    {
        for (; other.Size < Size; other.Size++)
            new (&other.Data[other.Size]) T(Data[other.Size]);
    }
};

// a circular list through a sentinel made on first use (0x08 bytes)
template <class T>
class FxList {
public:
    struct Node {
        T Value;     // 0x00
        Node* Next;
        Node* Prev;
    };

    FxList() : Head(nullptr), Size(0) {}
    FxList(const FxList& other) : Head(nullptr), Size(0) { Append(other); }
    ~FxList()
    {
        Clear();
        if (Head) {
            FxFree(Head, sizeof(Node));
            Head = nullptr;
        }
    }
    FxList& operator=(const FxList& other)
    {
        if (this != &other) {
            Clear();
            Append(other);
        }
        return *this;
    }
    // the sentinel
    Node* End() const
    {
        if (!Head) {
            void* memory = FxAlloc(sizeof(Node));
            Head = memory ? new (memory) Node() : nullptr;
            Head->Next = Head;
            Head->Prev = Head;
        }
        return Head;
    }
    Node* Begin() const { return End()->Next; }
    // a node put before another
    Node* Insert(const T& value, Node* before)
    {
        Node* prev = before->Prev;
        void* memory = FxAlloc(sizeof(Node));
        Node* node = memory ? new (memory) Node{value, before, prev} : nullptr;
        node->Prev->Next = node;
        node->Next->Prev = node;
        Size++;
        return node;
    }
    Node* PushBack(const T& value) { return Insert(value, End()); }
    // a node taken out (never the sentinel); the one after it
    Node* Erase(Node* node)
    {
        Node* next = node->Next;
        if (node == Head)
            return next;
        node->Prev->Next = next;
        next->Prev = node->Prev;
        node->~Node();
        FxFree(node, sizeof(Node));
        Size--;
        return next;
    }
    // every node freed, the sentinel too
    void Clear()
    {
        if (!Head)
            return;
        for (Node* node = Head->Next; node != Head;) {
            Node* next = node->Next;
            node->~Node();
            FxFree(node, sizeof(Node));
            node = next;
        }
        Head->~Node();
        FxFree(Head, sizeof(Node));
        Head = nullptr;
        Size = 0;
    }
    // the first node holding a value, the sentinel for none
    Node* Find(const T& value) const
    {
        Node* node = Begin();
        while (node != End() && !(node->Value == value))
            node = node->Next;
        return node;
    }
    // every node holding a value taken out
    void Remove(const T& value)
    {
        if (!Head)
            return;
        for (Node* node = Head->Next; node != Head;)
            node = node->Value == value ? Erase(node) : node->Next;
    }
    u32 Length() const { return Size; }

    mutable Node* Head;  // 0x00
    u32 Size;            // 0x04

private:
    void Append(const FxList& other)
    {
        for (Node* node = other.Begin(); node != other.End(); node = node->Next)
            PushBack(node->Value);
    }
};

// a container destroyed and freed, the pointer cleared (828ece18 for lists, 828f7868 for arrays)
template <class T>
void FxDeleteContainer(T*& container)
{
    if (container)
        container->~T();
    FxFree(container, sizeof(T));
    container = nullptr;
}

} // namespace Face
} // namespace OC3Ent
