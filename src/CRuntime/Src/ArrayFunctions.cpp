#include "ExceptionFrame.h"

namespace crt {

// 8294fb00: from the last one back. 8294fb64: an exception from a destructor ends the program
static void DestructBackwards(char* end, std::size_t size, s32 count, void (*destructor)(void*)) noexcept
{
    while (--count >= 0) {
        end -= size;
        destructor(end);
    }
}

// 8294fa68, 8294fa98: when a constructor throws, those that are done are destructed
void ConstructArray(void* array, std::size_t size, s32 count, void (*constructor)(void*), void (*destructor)(void*))
{
    char* element = static_cast<char*>(array);
    s32 i = 0;
    try {
        for (; i < count; i++) {
            constructor(element);
            element += size;
        }
    } catch (...) {
        DestructBackwards(element, size, i, destructor);
        throw;
    }
}
// 8294fc58, 8294fc90: when a destructor throws, the others still run
void DestructArray(void* array, std::size_t size, s32 count, void (*destructor)(void*))
{
    char* element = static_cast<char*>(array) + size * count;
    try {
        while (--count >= 0) {
            element -= size;
            destructor(element);
        }
    } catch (...) {
        DestructBackwards(element, size, count, destructor);
        throw;
    }
}

}
