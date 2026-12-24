// a list that can be walked both ways.
#pragma once

#include "UnTemplate.h"

template <class T>
class TDoubleLinkedList {
public:
    struct TNode {
        T Value;
        TNode* NextNode = nullptr; // 0x0c for a string
        TNode* PrevNode = nullptr;
        explicit TNode(const T& value) : Value(value) {}
    };

    TDoubleLinkedList() = default;
    TDoubleLinkedList(const TDoubleLinkedList&) = delete;
    TDoubleLinkedList& operator=(const TDoubleLinkedList&) = delete;
    virtual ~TDoubleLinkedList() { Empty(); }

    TNode* GetHead() const { return HeadNode; }
    TNode* GetTail() const { return TailNode; }
    INT Num() const { return ListSize; }

    void AddHead(const T& value)
    {
        TNode* const node = new TNode(value);
        if (HeadNode) {
            node->NextNode = HeadNode;
            HeadNode->PrevNode = node;
        } else {
            TailNode = node;
        }
        HeadNode = node;
        SetListSize(ListSize + 1);
    }
    void AddTail(const T& value)
    {
        TNode* const node = new TNode(value);
        if (TailNode) {
            TailNode->NextNode = node;
            node->PrevNode = TailNode;
        } else {
            HeadNode = node;
        }
        TailNode = node;
        SetListSize(ListSize + 1);
    }
    // in front of a node, or first when there is none
    void InsertNode(const T& value, TNode* before)
    {
        if (!before || before == HeadNode) {
            AddHead(value);
            return;
        }
        TNode* const node = new TNode(value);
        node->NextNode = before;
        node->PrevNode = before->PrevNode;
        before->PrevNode->NextNode = node;
        before->PrevNode = node;
        SetListSize(ListSize + 1);
    }
    TNode* FindNode(const T& value) const
    {
        TNode* node = HeadNode;
        while (node && !(node->Value == value))
            node = node->NextNode;
        return node;
    }
    void RemoveNode(TNode* node)
    {
        if (!node)
            return;
        if (Num() == 1) {
            Empty();
            return;
        }
        if (node == HeadNode) {
            HeadNode = HeadNode->NextNode;
            HeadNode->PrevNode = nullptr;
        } else if (node == TailNode) {
            TailNode = TailNode->PrevNode;
            TailNode->NextNode = nullptr;
        } else {
            node->NextNode->PrevNode = node->PrevNode;
            node->PrevNode->NextNode = node->NextNode;
        }
        delete node;
        SetListSize(ListSize - 1);
    }
    void Empty()
    {
        while (TNode* const node = HeadNode) {
            HeadNode = node->NextNode;
            delete node;
        }
        TailNode = nullptr;
        SetListSize(0);
    }

protected:
    virtual void SetListSize(INT size) { ListSize = size; }

private:
    TNode* HeadNode = nullptr; // 0x04
    TNode* TailNode = nullptr; // 0x08
    INT ListSize = 0;          // 0x0c
};
