// sockets of the network drivers and the look up of a host by its name on another thread.
#include "UnSocket.h"

#include "Crt.h"

#include <cstdarg>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>
#if !defined(__vita__)
#include <sys/ioctl.h>
#endif

FSocketSubsystem* GSocketSubsystem;

// 825a8320
UBOOL FSocket::Close() { return close(Handle) == 0; }
// 824a2b68
FSocket::~FSocket() { close(Handle); }
// 825a8350
UBOOL FSocket::Bind(const sockaddr_in& address) { return bind(Handle, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0; }
// 825a8380
UBOOL FSocket::SendTo(const void* data, INT count, INT& bytesSent, const sockaddr_in& to)
{
    bytesSent = static_cast<INT>(sendto(Handle, data, count, 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to)));
    return bytesSent >= 0;
}
// 825a83d0
UBOOL FSocket::RecvFrom(void* data, INT size, INT& bytesRead, sockaddr_in& from)
{
    socklen_t length = sizeof(from);
    bytesRead = static_cast<INT>(recvfrom(Handle, data, size, 0, reinterpret_cast<sockaddr*>(&from), &length));
    return bytesRead >= 0;
}
// 825a8428
sockaddr_in FSocket::GetAddress() const
{
    sockaddr_in address{};
    address.sin_family = AF_INET;
    socklen_t length = sizeof(address);
    getsockname(Handle, reinterpret_cast<sockaddr*>(&address), &length);
    return address;
}
// 825a8490
UBOOL FSocket::SetNonBlocking(UBOOL nonBlocking)
{
    INT value = nonBlocking != 0;
#if defined(__vita__)
    return setsockopt(Handle, SOL_SOCKET, SO_NONBLOCK, &value, sizeof(value)) == 0;
#else
    return ioctl(Handle, FIONBIO, &value) == 0;
#endif
}
UBOOL FSocket::SetOption(INT option, const void* value, INT size) { return setsockopt(Handle, SOL_SOCKET, option, value, size) == 0; }
// 825a84d8
UBOOL FSocket::SetBroadcast(UBOOL allow) { return SetOption(SO_BROADCAST, &allow, sizeof(allow)); }
// 825a8520
UBOOL FSocket::SetReuseAddr(UBOOL allow) { return SetOption(SO_REUSEADDR, &allow, sizeof(allow)); }
// 825a8568
UBOOL FSocket::SetLinger(UBOOL shouldLinger, INT timeout)
{
    linger value{};
    value.l_onoff = static_cast<WORD>(shouldLinger);
    value.l_linger = static_cast<WORD>(timeout);
    return SetOption(SO_LINGER, &value, sizeof(value));
}
UBOOL FSocket::SetBufferSize(INT option, INT size, INT& newSize)
{
    const UBOOL worked = SetOption(option, &size, sizeof(size));
    socklen_t length = sizeof(newSize);
    getsockopt(Handle, SOL_SOCKET, option, &newSize, &length);
    return worked;
}
// 825a85b8
UBOOL FSocket::SetSendBufferSize(INT size, INT& newSize) { return SetBufferSize(SO_SNDBUF, size, newSize); }
// 825a8640
UBOOL FSocket::SetReceiveBufferSize(INT size, INT& newSize) { return SetBufferSize(SO_RCVBUF, size, newSize); }
// 825a86c8
INT FSocket::GetPortNo() const { return ntohs(GetAddress().sin_port); }

// 825a8700
FSocket* FSocketSubsystem::CreateStreamSocket()
{
    const INT handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    return handle != -1 ? new FSocket(handle) : nullptr;
}
// 825a8780
const TCHAR* FSocketSubsystem::GetSocketErrorString(INT) { return TEXT(""); }

static void FormatText(TCHAR* text, size_t size, const TCHAR* format, ...)
{
    va_list args;
    va_start(args, format);
    CrtVsnwprintf(text, size, format, args);
    va_end(args);
}

FResolveInfo::FResolveInfo(const TCHAR* hostName)
{
    Address.sin_family = AF_INET;
    // the console copies names of any length
    size_t length = 0;
    for (; hostName[length] && length < sizeof(HostName) - 1; length++)
        HostName[length] = static_cast<char>(hostName[length]);
    HostName[length] = 0;
}
// 825a8790
FResolveInfo* FResolveInfo::Start(const TCHAR* hostName)
{
    auto* info = new FResolveInfo(hostName);
    if (GThreadPool)
        GThreadPool->AddQueuedWork(info);
    return info;
}
// 825a8860
void FResolveInfo::DoWork()
{
    // the console compares a negative result with the positive codes for an unknown host, so it always asks three times
    Address.sin_addr.s_addr = 0;
    for (INT i = 0; !bAbandon && i < 3; i++)
        ErrorCode = GSocketSubsystem->GetHostByName(HostName, Address);
}
// 825a89c0
void FResolveInfo::Abandon() { bAbandon = 1; }
// 825a88f0
void FResolveInfo::Dispose()
{
    if (ErrorCode < 0) {
        FormatText(ErrorText, 256, TEXT("Can't find host %S (%s)"), HostName, GSocketSubsystem->GetSocketErrorString(ErrorCode));
        Error = ErrorText;
    }
    bComplete = 1;
}
