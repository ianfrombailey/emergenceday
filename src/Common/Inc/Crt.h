// c runtime functions the host has no 16 bit character version of.
#pragma once

#include <cstdarg>
#include <cstddef>

// 828d5b60: formats like the console's _vsnwprintf. %s takes 16 bit text and %S or %hs 8 bit text.
// returns the length, or -1 when it does not fit in count characters.
int CrtVsnwprintf(char16_t* buffer, size_t count, const char16_t* format, va_list args);

// like wcstol and wcstoul in one: base 0 takes 0x and 0 prefixes. a value that does not fit stays at the limit.
int CrtWcstoi(const char16_t* text, const char16_t** end, int base);
double CrtWtof(const char16_t* text); // 828d05d8
