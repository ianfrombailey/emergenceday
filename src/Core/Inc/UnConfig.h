// the settings files.
#pragma once

#include "UnTemplate.h"

class FConfigCache {
public:
    virtual ~FConfigCache() = default;
    // false when the key is not there
    virtual UBOOL GetString(const TCHAR* section, const TCHAR* key, FString& value, const TCHAR* file) = 0; // 0x18
};
extern FConfigCache* GConfig; // 82bed1f0

extern TCHAR GEngineIni[1024]; // 82bf5270
extern TCHAR GEditorIni[1024]; // 82bf5a70
extern TCHAR GInputIni[1024];  // 82bf6a70
extern TCHAR GGameIni[1024];   // 82bf7270
