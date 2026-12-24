// the packages that are loaded before the game starts.
#pragma once

#include "UnTemplate.h"

void LoadPackages(const TArray<FString>& names); // 82216a38
void LoadStartupPackages();                      // 82216ab0
// also starts to read those that are loaded once the engine exists, and gives their names back
void PreloadAndLoadStartupPackages(TArray<FString>& forced); // 82216c38
