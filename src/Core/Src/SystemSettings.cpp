#include "SystemSettings.h"

#include "UnMath.h"

namespace SystemSettings {
void (*ReadDeviceSettings)();
void Init()
{
    appSRand(0);
    if (ReadDeviceSettings)
        ReadDeviceSettings();
}
}
