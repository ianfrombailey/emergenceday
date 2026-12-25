// the shader compiler is shut on the console: it crashes there, and every shader is made beforehand and shipped.
// the emulator's setup opens it (EDAY_COMPILE in dev.txt) to make what the package ships.
#include <vitashark.h>

#include <psp2/io/stat.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "VitaPort.h"

namespace port::vita {

bool IsCompilerOpen()
{
    static const bool open = std::getenv("EDAY_COMPILE") != nullptr;
    return open;
}

void KeepMissingShader(const char* text, size_t size, bool isVertex)
{
    static unsigned missing;
    const unsigned number = missing++;
    if (number >= 200)
        return;
    Log("shader %u is not in the package: what it draws is left out (%u bytes of text)", number, unsigned(size));
    sceIoMkdir("ux0:data/emergenceday/missing", 0777);
    char path[64];
    std::snprintf(path, sizeof(path), "ux0:data/emergenceday/missing/%c%03u.cg", isVertex ? 'v' : 'f', number);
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
