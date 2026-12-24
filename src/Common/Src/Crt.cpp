// c runtime functions the host has no 16 bit character version of.
#include "Crt.h"

#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

int CrtVsnwprintf(char16_t* buffer, size_t count, const char16_t* format, va_list args)
{
    std::u16string out;
    const auto pad = [&](const std::u16string& text, int width, bool left) {
        const size_t fill = width > static_cast<int>(text.size()) ? width - text.size() : 0;
        if (!left)
            out.append(fill, u' ');
        out += text;
        if (left)
            out.append(fill, u' ');
    };
    for (const char16_t* p = format; *p; p++) {
        if (*p != '%') {
            out += *p;
            continue;
        }
        std::string spec = "%";
        bool left = false;
        for (p++; *p && *p < 128 && strchr("-+ #0", *p); p++) {
            spec += static_cast<char>(*p);
            left |= *p == '-';
        }
        int width = 0, precision = -1;
        if (*p == '*') {
            width = va_arg(args, int);
            p++;
            if (width < 0) {
                left = true;
                spec += '-';
                width = -width;
            }
        } else {
            for (; *p >= '0' && *p <= '9'; p++)
                width = width * 10 + *p - '0';
        }
        if (width)
            spec += std::to_string(width);
        if (*p == '.') {
            precision = 0;
            p++;
            if (*p == '*') {
                precision = va_arg(args, int);
                p++;
            } else {
                for (; *p >= '0' && *p <= '9'; p++)
                    precision = precision * 10 + *p - '0';
            }
            if (precision >= 0)
                spec += '.' + std::to_string(precision);
        }
        // long is 32 bits on the console
        bool wide = false, narrow = false;
        for (;; p++) {
            if (p[0] == 'I' && p[1] == '6' && p[2] == '4') {
                wide = true;
                p += 2;
            } else if (p[0] == 'l' && p[1] == 'l') {
                wide = true;
                p++;
            } else if (*p == 'h') {
                narrow = true;
            } else if (*p != 'l' && *p != 'w') {
                break;
            }
        }
        if (!*p)
            break;
        char text[512];
        std::u16string field;
        switch (*p) {
        case 'd':
        case 'i':
        case 'u':
        case 'x':
        case 'X':
        case 'o':
            spec += "ll";
            spec += static_cast<char>(*p);
            if (*p == 'd' || *p == 'i')
                snprintf(text, sizeof(text), spec.c_str(), wide ? va_arg(args, long long) : static_cast<long long>(va_arg(args, int)));
            else
                snprintf(text, sizeof(text), spec.c_str(), wide ? va_arg(args, unsigned long long) : static_cast<unsigned long long>(va_arg(args, unsigned)));
            out.append(text, text + strlen(text));
            break;
        case 'e':
        case 'E':
        case 'f':
        case 'g':
        case 'G':
            spec += static_cast<char>(*p);
            snprintf(text, sizeof(text), spec.c_str(), va_arg(args, double));
            out.append(text, text + strlen(text));
            break;
        case 'p':
            snprintf(text, sizeof(text), "%p", va_arg(args, void*));
            field.assign(text, text + strlen(text));
            pad(field, width, left);
            break;
        case 'c':
        case 'C':
            field = static_cast<char16_t>(va_arg(args, int));
            pad(field, width, left);
            break;
        case 's':
        case 'S':
            if (*p == 'S' || narrow) {
                const char* s = va_arg(args, const char*);
                for (s = s ? s : "(null)"; *s && (precision < 0 || static_cast<int>(field.size()) < precision); s++)
                    field += static_cast<unsigned char>(*s);
            } else {
                const char16_t* s = va_arg(args, const char16_t*);
                for (s = s ? s : u"(null)"; *s && (precision < 0 || static_cast<int>(field.size()) < precision); s++)
                    field += *s;
            }
            pad(field, width, left);
            break;
        default:
            out += *p;
        }
    }
    if (out.size() > count)
        return -1;
    memcpy(buffer, out.data(), out.size() * sizeof(char16_t));
    if (out.size() < count)
        buffer[out.size()] = 0;
    return static_cast<int>(out.size());
}

// the ascii start of a text, for the functions of the host
static std::string AsciiPrefix(const char16_t* text)
{
    std::string ascii;
    for (; *text && *text < 0x80; text++)
        ascii += static_cast<char>(*text);
    return ascii;
}

int CrtWcstoi(const char16_t* text, const char16_t** end, int base)
{
    const std::string ascii = AsciiPrefix(text);
    char* stop;
    const long long value = std::strtoll(ascii.c_str(), &stop, base);
    if (end)
        *end = text + (stop - ascii.c_str());
    if (value > 0xffffffffll)
        return -1;
    return value < INT32_MIN ? INT32_MIN : static_cast<int>(static_cast<unsigned>(value));
}

double CrtWtof(const char16_t* text) { return std::strtod(AsciiPrefix(text).c_str(), nullptr); }
