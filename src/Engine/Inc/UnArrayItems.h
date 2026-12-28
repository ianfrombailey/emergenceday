// searching and inserting in arrays, copies of the array templates that take the array itself
#pragma once

#include "UnTemplate.h"

// 821946a0
template <class T>
void InsertItem(TArray<T>& array, INT index, const T& item)
{
    const T copy(item);
    array.AddItem(copy);
    for (INT i = array.Num() - 1; i > index; i--)
        array(i) = array(i - 1);
    array(index) = copy;
}

template <class T>
INT FindItem(const TArray<T>& array, const T& item)
{
    for (INT i = 0; i < array.Num(); i++)
        if (array(i) == item)
            return i;
    return -1;
}

// 822e1db8. 822c7780 is the add that does not search, TArray::AddItem
template <class T>
INT AddUniqueItem(TArray<T>& array, const T& item)
{
    const INT index = FindItem(array, item);
    return index == -1 ? array.AddItem(item) : index;
}
