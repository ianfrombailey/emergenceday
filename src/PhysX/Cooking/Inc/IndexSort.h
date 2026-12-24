// the quicksort of the cooking library.
#pragma once

#include "NxMath.h"

#include <utility>
#include <vector>

// 82900a80, 82900c50, 8291ca10: the file depends on where this sort leaves equal elements, std::sort would not do.
template <class T>
void SortRange(std::vector<T>& items, s32 first, s32 last)
{
    while (true)
    {
        const T pivot = items[(first + last) / 2];
        s32 low = first, high = last;
        while (low <= high)
        {
            while (items[low] < pivot)
                ++low;
            while (pivot < items[high])
                --high;
            if (low > high)
                break;
            std::swap(items[low++], items[high--]);
        }
        if (first < high)
            SortRange(items, first, high);
        if (low >= last)
            return;
        first = low;
    }
}

template <class T>
void Sort(std::vector<T>& items)
{
    if (!items.empty())
        SortRange(items, 0, static_cast<s32>(items.size()) - 1);
}
