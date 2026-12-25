// the devices that log lines and errors end up in.
#pragma once

#include "PortLock.h"
#include <mutex>
#include <thread>

#include "UnArchive.h"
#include "UnOutputDevice.h"

// "..\WarGame\Logs\"
FString appGameLogDir(); // 82331ad8
// the date and the time as text
const TCHAR* appTimestamp(); // 823e1a10

// passes lines on to other devices. lines from other threads wait until the main one logs or flushes. (8210e544)
class FOutputDeviceRedirector : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD event) override;
    void Flush() override;
    void TearDown() override;
    void AddOutputDevice(FOutputDevice* device);
    void RemoveOutputDevice(FOutputDevice* device);
    UBOOL IsRedirectingTo(const FOutputDevice* device);
    void FlushThreadedLogs();
    void SetCurrentThreadAsMasterThread();

private:
    struct FBufferedLine {
        FString Text;
        DWORD Event;
    };
    void PassOnBufferedLines();

    TArray<FBufferedLine> BufferedLines;                      // 0x04
    TArray<FOutputDevice*> OutputDevices;                     // 0x10
    std::thread::id MasterThread = std::this_thread::get_id(); // 0x1c
    port::RecursiveLock Mutex;                               // 0x20
};

extern FOutputDeviceRedirector* GLog; // 82bb81b4

// a log file (0x810 bytes, 8210e568). it opens with the first line.
class FOutputDeviceFile : public FOutputDevice {
public:
    explicit FOutputDeviceFile(const TCHAR* name = nullptr);
    void Serialize(const TCHAR* text, DWORD event) override;
    void Flush() override;
    void TearDown() override;

private:
    void Open();
    FArchive* CreateWriter() const;

    FArchive* LogAr;      // 0x004
    TCHAR Filename[1024]; // 0x008
    UBOOL Opened;         // 0x808, once before: go on at the end
    UBOOL Dead;           // 0x80c, could not be opened
};

// the output window of a debugger
class FOutputDeviceDebug : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD event) override; // 82486d90
};

// gives a warning the place it is about
class FContextSupplier {
public:
    virtual FString GetContext() = 0;
};

// the warnings of the console (0x34 bytes, 820bc378)
class FFeedbackContextConsole : public FFeedbackContext {
public:
    void Serialize(const TCHAR* text, DWORD event) override; // 82215e08
    UBOOL YesNo(const TCHAR* question) override;             // 822160a0
    void BeginSlowTask(const TCHAR* task, UBOOL showProgress) override; // 82216198
    void EndSlowTask() override;                             // 822161c0

    INT SlowTaskCount = 0;               // 0x28
    FContextSupplier* Context = nullptr; // 0x2c
    FOutputDevice* AuxOut = nullptr;     // 0x30
};
extern UBOOL GIsSlowTask; // 82bf5258

// stops the game with a message (8210e578)
class FOutputDeviceError : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD event) override;
    virtual void HandleError(); // 0x10

private:
    INT ErrorPos = 0;    // 0x04
    DWORD ErrorType = 0; // 0x08
};

// takes lines and forgets them (820d3680)
class FOutputDeviceNull : public FOutputDevice {
public:
    void Serialize(const TCHAR*, DWORD) override {}
};
extern FOutputDevice* const GNull; // 82bbde00

extern UBOOL GIsGuarded;           // 82bf523c
extern UBOOL GIsRunning;           // 82bf5240
extern TCHAR GErrorHist[16384];    // 82bed220
