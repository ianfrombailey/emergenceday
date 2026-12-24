#include "SystemSettings.h"

#include <cstdlib>

namespace SystemSettings {
void (*ReadDeviceSettings)();
void Init()
{
    std::srand(0);
    if (ReadDeviceSettings)
        ReadDeviceSettings();
}
}
