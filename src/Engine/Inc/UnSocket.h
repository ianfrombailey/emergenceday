// sockets of the network drivers and the look up of a host by its name on another thread.
#pragma once

#include "UnSecureHash.h"

#include <atomic>
#include <netinet/in.h>

// one socket. all of these are true when they worked. the offsets are those in the vtable (8211240c).
class FSocket {
public:
    explicit FSocket(INT handle) : Handle(handle) {}
    FSocket(const FSocket&) = delete;

    virtual UBOOL Close();                                                                     // 0x00
    virtual UBOOL Bind(const sockaddr_in& address);                                            // 0x04
    virtual UBOOL SendTo(const void* data, INT count, INT& bytesSent, const sockaddr_in& to);  // 0x08
    virtual UBOOL RecvFrom(void* data, INT size, INT& bytesRead, sockaddr_in& from);           // 0x0c
    virtual sockaddr_in GetAddress() const;                                                    // 0x10
    virtual UBOOL SetNonBlocking(UBOOL nonBlocking);                                           // 0x14
    virtual UBOOL SetBroadcast(UBOOL allow);                                                   // 0x18
    virtual UBOOL SetReuseAddr(UBOOL allow);                                                   // 0x1c
    virtual UBOOL SetLinger(UBOOL shouldLinger, INT timeout);                                  // 0x20
    virtual UBOOL SetRecvErr(UBOOL) { return 1; }                                              // 0x24, the console has no such option
    // newSize is what the system made of it
    virtual UBOOL SetSendBufferSize(INT size, INT& newSize);                                   // 0x28
    virtual UBOOL SetReceiveBufferSize(INT size, INT& newSize);                                // 0x2c
    virtual INT GetPortNo() const;                                                             // 0x30
    virtual ~FSocket();                                                                        // 0x38

private:
    INT Handle; // 0x04

    UBOOL SetOption(INT option, const void* value, INT size);
    UBOOL SetBufferSize(INT option, INT size, INT& newSize);
};

class FSocketSubsystem {
public:
    virtual ~FSocketSubsystem() = default;
    // starts the network once. error says why it did not work.
    virtual UBOOL Initialize(FString& error) = 0;                  // 0x00
    virtual void Shutdown() = 0;                                   // 0x04
    virtual FSocket* CreateDGramSocket(UBOOL isPlain = 0) = 0;     // 0x08
    virtual FSocket* CreateStreamSocket();                         // 0x0c
    virtual const TCHAR* GetSocketErrorString(INT code);           // 0x14
    virtual INT GetLastErrorCode() = 0;                            // 0x18, the numbers of the console, 10035 is would block
    virtual INT GetHostByName(const char* name, sockaddr_in& address) = 0; // 0x1c, 824a2f20
    virtual UBOOL RequiresChatDataBeSeparate() = 0;                // 0x20, voice may not be encrypted
    virtual UBOOL GetHostName(FString& name) = 0;                  // 0x28
    // true when the machine can take any of its addresses
    virtual UBOOL GetLocalHostAddr(FOutputDevice& ar, sockaddr_in& address) = 0; // 0x2c
};
extern FSocketSubsystem* GSocketSubsystem; // 82bfaaa4

// looks for a host in the thread pool. who asked polls IsComplete and deletes this.
class FResolveInfo final : public FQueuedWork {
public:
    static FResolveInfo* Start(const TCHAR* hostName); // 825a8790

    void DoWork() override;  // 825a8860
    void Abandon() override; // 825a89c0
    void Dispose() override; // 825a88f0

    UBOOL IsComplete() const { return bComplete; }
    const TCHAR* GetError() const { return Error; }
    in_addr GetResolvedAddress() const { return Address.sin_addr; }

private:
    sockaddr_in Address{};                    // 0x04
    char HostName[256];                       // 0x14
    std::atomic<const TCHAR*> Error{nullptr}; // 0x114, points to the text when it failed
    TCHAR ErrorText[256];                     // 0x118
    INT ErrorCode = 0;                        // 0x318
    std::atomic<INT> bComplete{0};            // 0x31c
    std::atomic<INT> bAbandon{0};             // 0x320

    explicit FResolveInfo(const TCHAR* hostName);
};
