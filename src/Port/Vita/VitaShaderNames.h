// port: what each register and sampler of a disc shader stands for, by the constant table the shader carries.
#pragma once

#include <cstdint>

namespace shaderjoin {

struct Names {
    // the same number in two shaders of one material and mesh: the same parameter. 0: in no table
    uint32_t Registers[256];
    uint32_t Samplers[16];
    // a parameter of the light itself, which a second light has its own of
    bool LightsRegister[256];
    bool LightsSampler[16];
};
void ReadNames(const void* container, Names* out);

}
