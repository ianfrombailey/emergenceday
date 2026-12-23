// saved games and downloads on the storage devices of the console.
#pragma once

#include "CoreTypes.h"

constexpr DWORD MaxDeviceName = 27;

struct FContentDeviceData {
    DWORD DeviceId;            // 0x00
    DWORD DeviceType;          // 0x04
    QWORD DeviceBytes;         // 0x08
    QWORD DeviceFreeBytes;     // 0x10
    TCHAR Name[MaxDeviceName]; // 0x18
};

DWORD XContentGetDeviceData(DWORD deviceId, FContentDeviceData& data);    // 82611878
QWORD XContentCalculateSize(QWORD contentSize, DWORD numberOfDirectories); // 82611880

constexpr DWORD CONTENTTYPE_SavedGame = 1;
constexpr DWORD CONTENT_CreateNew = 0x11;    // each without moving the profile to this console
constexpr DWORD CONTENT_OpenExisting = 0x13;
constexpr const char* DefaultCheckpointFile = "default_checkpoint.sav";

// a package on a device (0x134 bytes)
struct FContentData {
    DWORD DeviceId;         // 0x000
    DWORD ContentType;      // 0x004
    TCHAR DisplayName[128]; // 0x008
    char FileName[42];      // 0x108
};
static_assert(sizeof(FContentData) == 0x134);

// the system calls give an error code, 0 when they worked. an open package is a drive with the name of its root.
DWORD XContentCreate(DWORD user, const char* root, const FContentData& data, DWORD flags); // 82611900
DWORD XContentClose(const char* root);                                                     // 82611858
DWORD XContentDelete(DWORD user, const FContentData& data);                                // 82611850
DWORD XContentGetCreator(DWORD user, const FContentData& data, UBOOL& isCreator);          // 82611860
DWORD XContentCreateEnumerator(DWORD user, DWORD device, DWORD type, DWORD flags, DWORD count, DWORD& bufferSize, void*& handle); // 82611868
DWORD XContentEnumerate(void* handle, void* buffer, DWORD bufferSize, DWORD& count);       // 826120b0
DWORD XUserGetName(DWORD user, char* name, DWORD size);                                    // 82611bd8

// files inside an open package
UBOOL ContentFileExists(const char* path);
DWORD ReadContentFile(const char* path, void*& data, DWORD& size); // the data is allocated with appMalloc
void WriteContentFile(const char* path, const void* data, DWORD size);

// saved games. the ones that touch the device run on another thread.
class UUIDataProvider_WarGameSaves* FindSaveGames(INT controllerId);                        // 821b60b8
const char* GetSaveGamePath(DWORD user);                                                    // 821b5dd8
void CheckSaveGame(DWORD user, const char* fileName, INT* isDone, INT* exists);             // 821b6300
UBOOL WriteSaveGame(DWORD device, DWORD user, const char* fileName, const TCHAR* friendlyName, INT size, const void* data); // 821b63e8
DWORD LoadSaveGame(const FContentData& content, DWORD user, void*& data, DWORD& size);      // 821b6800

// the address of this console in the network
struct FTitleNetAddress {
    DWORD Local;       // 0x00
    DWORD Online;      // 0x04
    WORD OnlinePort;   // 0x08
    BYTE Ethernet[6];  // 0x0a
    BYTE Security[20]; // 0x10
};
static_assert(sizeof(FTitleNetAddress) == 0x24);
DWORD XNetGetTitleXnAddr(FTitleNetAddress& address); // 826ba108
