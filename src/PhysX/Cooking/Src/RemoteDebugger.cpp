#include "RemoteDebugger.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace
{
enum MessageKind : u8
{
    MESSAGE_FRAME_BREAK = 0,
    MESSAGE_CREATE_OBJECT = 1,
    MESSAGE_REMOVE_OBJECT = 2,
    MESSAGE_ADD_CHILD = 3,
    MESSAGE_REMOVE_CHILD = 4,
    MESSAGE_PARAMETER = 5,
};

enum CommandKind : u8
{
    COMMAND_FRAME_DONE = 0x2a,
    COMMAND_PICK_OBJECT = 0x2b,
    COMMAND_PICK_POINT = 0x2c,
};

enum ParameterType : u8
{
    PARAMETER_REAL = 1,
    PARAMETER_U32 = 2,
    PARAMETER_VEC3 = 3,
    PARAMETER_PLANE = 4,
    PARAMETER_MAT34 = 5,
    PARAMETER_MAT33 = 6,
    PARAMETER_BLOCK = 7,
    PARAMETER_STRING = 8,
    PARAMETER_BOOL = 9,
    PARAMETER_POINTER = 10,
};

constexpr u32 HANDSHAKE = 0x0fa1af31;
constexpr u32 PARAMETER_HEADER_SIZE = 13; // object, hash, type and the length of the name

u32 GetId(const void* object)
{
    return static_cast<u32>(reinterpret_cast<uintptr_t>(object));
}
}

// 82905bd0
void DebugString::Reserve(int length)
{
    if (length <= Capacity)
        return;
    const int capacity = length * 2;
    char* text = new char[capacity + 1];
    strcpy(text, GetText());
    delete[] Long;
    Long = text;
    Capacity = capacity;
}

// 82905c78
void DebugString::Assign(const char* text)
{
    if (!text)
        text = "";
    Length = static_cast<u32>(strlen(text));
    Reserve(static_cast<int>(Length));
    strcpy(Long ? Long : Short, text);
}

// 82905d18
DebugInputStream::~DebugInputStream()
{
    if (Buffer && !External)
        GNxAllocator->free(Buffer);
}

// 82905d98
void DebugInputStream::Reserve(int size)
{
    if (size < Capacity || External)
        return;
    Capacity = ((size >> 15) + 1) << 15;
    Buffer = static_cast<u8*>(Buffer ? GNxAllocator->realloc(Buffer, Capacity) : GNxAllocator->malloc(Capacity));
}

// 82905e48
bool DebugInputStream::Require(int size)
{
    if (size > Capacity - Position && !External)
    {
        if (Size != Position)
            memmove(Buffer, Buffer + Position, Size - Position);
        Size -= Position;
        Position = 0;
        if (size > Capacity)
            Reserve(size);
    }
    if (size > Capacity - Position)
        return false;

    if (Blocking)
    {
        while (Size < Position + size && HasMore())
            Size += Receive(Buffer + Size, Capacity - Size);
    }
    else
    {
        Size += Receive(Buffer + Size, Capacity - Size);
    }
    return Position + size <= Size;
}

bool DebugInputStream::Take(void* data, int size)
{
    if (!Require(size) || Size - Position < size || !Buffer)
        return false;
    memcpy(data, Buffer + Position, size);
    Position += size;
    return true;
}

// 829067b0
bool DebugInputStream::Read(u32& value)
{
    u8 bytes[4];
    if (!Take(bytes, sizeof(bytes)))
        return false;
    value = LoadBigU32(bytes);
    return true;
}

// 82906870
bool DebugInputStream::Read(f32& value)
{
    u32 bits;
    if (!Read(bits))
        return false;
    memcpy(&value, &bits, sizeof(value));
    return true;
}

// 82906938
bool DebugInputStream::Read(NxVec3& value)
{
    return Require(12) && Read(value.x) && Read(value.y) && Read(value.z);
}

// 82905fe8
bool DebugOutputStream::Flush()
{
    int sent = 0;
    while (sent < Used)
    {
        const int size = Send(Buffer + sent, Used - sent);
        if (size <= 0)
            break;
        sent += size;
    }
    const bool complete = sent == Used;
    Used = 0;
    return complete;
}

// 82906090
int DebugOutputStream::Write(const void* data, int size)
{
    if (!Buffered)
        return Send(data, size);

    const u8* bytes = static_cast<const u8*>(data);
    int written = 0;
    while (size > BUFFER_SIZE - Used)
    {
        const int part = BUFFER_SIZE - Used;
        memcpy(Buffer + Used, bytes + written, part);
        Used = BUFFER_SIZE;
        Flush();
        size -= part;
        written += part;
    }
    if (size)
    {
        memcpy(Buffer + Used, bytes + written, size);
        Used += size;
        written += size;
    }
    if (Used == BUFFER_SIZE)
        Flush();
    return written;
}

bool DebugOutputStream::Write(u32 value)
{
    const u8 bytes[4] = {static_cast<u8>(value >> 24), static_cast<u8>(value >> 16), static_cast<u8>(value >> 8), static_cast<u8>(value)};
    return Write(bytes, 4) == 4;
}

bool DebugOutputStream::Write(f32 value)
{
    u32 bits;
    memcpy(&bits, &value, sizeof(bits));
    return Write(bits);
}

// 829069d8
bool DebugOutputStream::Write(const NxVec3& value)
{
    return Write(value.x) && Write(value.y) && Write(value.z);
}

// 82906cc8
bool DebugOutputStream::Write(const NxPlane& value)
{
    return Write(value.normal) && Write(value.d);
}

// 82906a98
bool DebugOutputStream::Write(const NxMat33& value)
{
    for (const auto& row : value.m)
        for (NxReal element : row)
            if (!Write(element))
                return false;
    return true;
}

// 82906c60
bool DebugOutputStream::Write(const NxMat34& value)
{
    return Write(value.M) && Write(value.t);
}

// 82907720
bool DebugOutputStream::Write(const DebugString& value)
{
    const int length = static_cast<int>(value.GetLength());
    return Write(value.GetLength()) && Write(value.GetText(), length) == length;
}

// 82906dc0
DebugSocketStream::~DebugSocketStream()
{
    Flush();
    Close();
}

// 82906368: by name or by address
bool DebugSocketStream::Connect(const char* host, u32 port)
{
    Host.Assign(host);
    Port = port;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<u16>(port));
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    if (getaddrinfo(host, nullptr, &hints, &found) == 0 && found)
        address.sin_addr = reinterpret_cast<const sockaddr_in*>(found->ai_addr)->sin_addr;
    else
        address.sin_addr.s_addr = inet_addr(host);
    if (found)
        freeaddrinfo(found);

    Socket = socket(AF_INET, SOCK_STREAM, 0);
    if (Socket == -1)
        return false;
    if (connect(Socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == -1) {
        close(Socket);
        return false;
    }
    const int flags = fcntl(Socket, F_GETFL, 0);
    fcntl(Socket, F_SETFL, Blocking ? flags & ~O_NONBLOCK : flags | O_NONBLOCK);
    Connected = true;
    return true;
}

// 82906490
void DebugSocketStream::Close()
{
    if (Socket != -1) {
        close(Socket);
        Socket = -1;
    }
    Connected = false;
}

// 829064f0: a failed read counts as the end of the connection.
int DebugSocketStream::Receive(void* data, int size)
{
    const int received = static_cast<int>(recv(Socket, data, size, 0));
    if (received >= 0)
        return received;
    Connected = false;
    return 0;
}

// 82906548: retries while the socket is busy.
int DebugSocketStream::Send(const void* data, int size)
{
    int sent;
    do
        sent = static_cast<int>(send(Socket, data, size, 0));
    while (sent == -1 && errno == EWOULDBLOCK);
    if (sent != -1)
        return sent;
    Connected = false;
    return 0;
}

// 82907210
RemoteDebugger::~RemoteDebugger()
{
    if (Output)
        Output->Flush();
}

// 829066e8
u32 RemoteDebugger::HashName(const char* name)
{
    u32 hash = 0;
    for (u32 i = 0; name[i]; ++i)
        hash += static_cast<u32>(static_cast<s8>(name[i])) * (i + 1);
    return hash;
}

// 829072e0
void RemoteDebugger::connect(const char* host, unsigned int port, u32 eventMask)
{
    Socket.Connect(host, port);
    Output = &Socket;
    Input = &Socket;
    Mask = eventMask;
    Output->Write(HANDSHAKE);
}

// 829065f0
void RemoteDebugger::flush()
{
    if (Output)
        Output->Flush();
}

// 82906620
bool RemoteDebugger::isConnected()
{
    return (Output && Output->CanSend()) || (Input && Input->HasMore());
}

// 82907390: handles commands until the debugger asks for the next frame.
void RemoteDebugger::frameBreak()
{
    if (!isConnected() || !Input)
        return;
    u8 command = 0;
    while (Input->Read(command))
    {
        if (command == COMMAND_FRAME_DONE)
        {
            if (Output)
            {
                Output->Write(static_cast<u8>(MESSAGE_FRAME_BREAK));
                Output->Flush();
            }
            return;
        }
        if (command == COMMAND_PICK_OBJECT)
        {
            u32 object = 0;
            if (Input->Read(object))
            {
                Picked = object;
                if (object)
                    Input->Read(PickPoint);
            }
        }
        else if (command == COMMAND_PICK_POINT)
        {
            Input->Read(PickPoint);
        }
    }
}

// 829078b0
void RemoteDebugger::createObject(void* object, NxRemoteDebuggerObjectType type, const char* className, u32 mask)
{
    if (!Wants(mask) || !Output)
        return;
    const DebugString name(className);
    Output->Write(static_cast<u8>(MESSAGE_CREATE_OBJECT));
    Output->Write(static_cast<u32>(name.GetLength() + 9));
    Output->Write(static_cast<u8>(type));
    Output->Write(GetId(object));
    Output->Write(name);
}

// 82907500
void RemoteDebugger::removeObject(void* object, u32 mask)
{
    if (!Wants(mask))
        return;
    if (Output)
    {
        Output->Write(static_cast<u8>(MESSAGE_REMOVE_OBJECT));
        Output->Write(4u);
        Output->Write(GetId(object));
    }
    if (GetId(object) == Picked)
        Picked = 0;
}

// 82907048
void RemoteDebugger::WriteChildMessage(u8 kind, const void* object, const void* child, u32 mask)
{
    if (!Wants(mask) || !Output)
        return;
    Output->Write(kind);
    Output->Write(8u);
    Output->Write(GetId(object));
    Output->Write(GetId(child));
}

// 829075b0
void RemoteDebugger::addChild(void* object, void* child, u32 mask)
{
    WriteChildMessage(MESSAGE_ADD_CHILD, object, child, mask);
}

// 82907640
void RemoteDebugger::removeChild(void* object, void* child, u32 mask)
{
    WriteChildMessage(MESSAGE_REMOVE_CHILD, object, child, mask);
}

// 829070e0: the name goes out once, later messages only have its hash. true when value and name have to follow.
bool RemoteDebugger::BeginParameter(u8 type, u32 size, const void* object, bool create, const char* name, u32 mask)
{
    if (!Wants(mask) || !Output)
        return false;
    Output->Write(static_cast<u8>(MESSAGE_PARAMETER));
    Output->Write(static_cast<u32>(PARAMETER_HEADER_SIZE + size + (create ? strlen(name) : 0)));
    Output->Write(GetId(object));
    Output->Write(HashName(name));
    Output->Write(type);
    return true;
}

template<class T>
void RemoteDebugger::WriteValue(u8 type, u32 size, const T& value, const void* object, bool create, const char* name, u32 mask)
{
    if (!BeginParameter(type, size, object, create, name, mask))
        return;
    Output->Write(value);
    Output->Write(DebugString(create ? name : ""));
}

// 82908808
void RemoteDebugger::writeParameter(const void* parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_POINTER, 4, GetId(parameter), object, create, name, mask);
}

// 82908690
void RemoteDebugger::writeParameter(const bool& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_BOOL, 1, parameter, object, create, name, mask);
}

// 82908488
void RemoteDebugger::writeParameter(const char* parameter, void* object, bool create, const char* name, u32 mask)
{
    const DebugString text(parameter);
    WriteValue(PARAMETER_STRING, text.GetLength() + 4, text, object, create, name, mask);
}

// 82908278
void RemoteDebugger::writeParameterBlock(const void* block, void* object, bool create, const char* name, u32 mask)
{
    if (!Wants(mask) || !Output)
        return;
    u32 size;
    memcpy(&size, block, sizeof(size));
    if (!BeginParameter(PARAMETER_BLOCK, size, object, create, name, mask))
        return;
    Output->Write(block, static_cast<int>(size));
    Output->Write(DebugString(create ? name : ""));
}

// 82908100
void RemoteDebugger::writeParameter(const NxMat33& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_MAT33, 36, parameter, object, create, name, mask);
}

// 82907f88
void RemoteDebugger::writeParameter(const NxMat34& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_MAT34, 48, parameter, object, create, name, mask);
}

// 82907e10
void RemoteDebugger::writeParameter(const NxPlane& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_PLANE, 16, parameter, object, create, name, mask);
}

// 82907c98
void RemoteDebugger::writeParameter(const NxVec3& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_VEC3, 12, parameter, object, create, name, mask);
}

// 82907b10
void RemoteDebugger::writeParameter(const NxU32& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_U32, 4, parameter, object, create, name, mask);
}

// 82907980
void RemoteDebugger::writeParameter(const NxReal& parameter, void* object, bool create, const char* name, u32 mask)
{
    WriteValue(PARAMETER_REAL, 4, parameter, object, create, name, mask);
}
