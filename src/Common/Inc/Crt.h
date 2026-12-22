// c runtime functions the host has no 16 bit character version of.
#pragma once

#include <cstdarg>
#include <cstddef>

// 828d5b60: formats like the console's _vsnwprintf. %s takes 16 bit text and %S or %hs 8 bit text.
// returns the length, or -1 when it does not fit in count characters.
int CrtVsnwprintf(char16_t* buffer, size_t count, const char16_t* format, va_list args);
