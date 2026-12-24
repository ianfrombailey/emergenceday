// the shader compiler is shut on the console: it crashes there (hardware tests 9 and 10), and every shader is made beforehand and shipped.
// the emulator's setup opens it (EDAY_COMPILE in dev.txt) to make what the package ships.
#include <vitashark.h>

#include <psp2/io/stat.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace port::vita {
void Log(const char* format, ...);
}

extern "C" {

SceGxmProgram* __real_shark_compile_shader_extended(const char* src, uint32_t* size, shark_type type, shark_opt opt, int32_t fastmath, int32_t fastprecision, int32_t fastint);
SceGxmProgram* __wrap_shark_compile_shader_extended(const char* src, uint32_t* size, shark_type type, shark_opt opt, int32_t fastmath, int32_t fastprecision, int32_t fastint)
{
    static const bool open = std::getenv("EDAY_COMPILE") != nullptr;
    if (open)
        return __real_shark_compile_shader_extended(src, size, type, opt, fastmath, fastprecision, fastint);
    // the text is kept, so that the shader can be shipped
    static unsigned missing;
    const unsigned number = missing++;
    port::vita::Log("shader %u is not in the package: what it draws is left out (%u bytes of text)", number, unsigned(std::strlen(src)));
    if (number < 200) {
        sceIoMkdir("ux0:data/emergenceday/missing", 0777);
        char path[64];
        std::snprintf(path, sizeof(path), "ux0:data/emergenceday/missing/%c%03u.cg", type == SHARK_VERTEX_SHADER ? 'v' : 'f', number);
        if (FILE* file = std::fopen(path, "wb")) {
            std::fwrite(src, 1, std::strlen(src), file);
            std::fclose(file);
        }
    }
    *size = 0;
    return nullptr;
}

}
