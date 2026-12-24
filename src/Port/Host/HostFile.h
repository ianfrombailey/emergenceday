// where the console's files are on the host.
#pragma once

#include <string>

#include "UnTypes.h"

namespace host {

std::string Narrow(const TCHAR* text);
// "D:" is the disc, any other drive a folder where the game's own files go. what the game wrote covers the disc's file.
std::string PathToRead(const std::string& path);
std::string PathToWrite(const std::string& path); // makes the folders
// a drive that stands for a folder, or for nothing again when that is empty
void MountDrive(const std::string& name, const std::string& folder);

}
