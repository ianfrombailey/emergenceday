// the shader compiler is shut on the console: it crashes there, and every shader is made beforehand and shipped.
// the emulator's setup opens it (EDAY_COMPILE in dev.txt) to make what the package ships.
#include <vitashark.h>

#include <psp2/io/stat.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_set>

#include "VitaPort.h"

namespace port::vita {

bool IsCompilerOpen()
{
    static const bool open = std::getenv("EDAY_COMPILE") != nullptr;
    return open;
}

void KeepMissingShader(const char* text, size_t size, bool isVertex, bool joined)
{
    // (the same text is asked for again and again: it counts once)
    static std::mutex lock;
    static std::unordered_set<unsigned long long> seen;
    unsigned long long hash = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < size; i++)
        hash = (hash ^ static_cast<unsigned char>(text[i])) * 0x100000001b3ull;
    const std::lock_guard<std::mutex> guard(lock);
    if (!seen.insert(hash).second)
        return;
    static unsigned missing;
    const unsigned number = missing++;
    // (few on a console's memory card. EDAY_MISSING_MOST=n: more, to gather all that a new way of drawing asks for)
    static const unsigned most = std::getenv("EDAY_MISSING_MOST") ? unsigned(std::atoi(std::getenv("EDAY_MISSING_MOST"))) : 200;
    if (number >= most) {
        if ((number - most) % 100 == 0)
            Log("shaders not in the package: %u so far, only the first %u were kept", number + 1, most);
        return;
    }
    Log("%s shader %u is not in the package: %s (%u bytes of text)", isVertex ? "vertex" : "pixel", number,
        joined ? "a joined pair, drawn as two" : "a plain one stands in, or its draws are left out", unsigned(size));
    sceIoMkdir("ux0:data/emergenceday/missing", 0777);
    char path[64];
    std::snprintf(path, sizeof(path), "ux0:data/emergenceday/missing/%c%04u.cg", isVertex ? 'v' : 'f', number);
    if (FILE* file = std::fopen(path, "wb")) {
        std::fwrite(text, 1, size, file);
        std::fclose(file);
    }
}

}

extern "C" {

SceGxmProgram* __real_shark_compile_shader_extended(const char* src, uint32_t* size, shark_type type, shark_opt opt, int32_t fastmath, int32_t fastprecision, int32_t fastint);
SceGxmProgram* __wrap_shark_compile_shader_extended(const char* src, uint32_t* size, shark_type type, shark_opt opt, int32_t fastmath, int32_t fastprecision, int32_t fastint)
{
    if (port::vita::IsCompilerOpen())
        return __real_shark_compile_shader_extended(src, size, type, opt, fastmath, fastprecision, fastint);
    port::vita::KeepMissingShader(src, std::strlen(src), type == SHARK_VERTEX_SHADER);
    *size = 0;
    return nullptr;
}

}
