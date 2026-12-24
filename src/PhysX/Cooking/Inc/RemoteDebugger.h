// sends the scene to the visual remote debugger over a socket and reads its commands.
#pragma once

#include "NxFoundation.h"

// text with 15 characters of storage of its own.
class DebugString
{
public:
    DebugString() = default;
    explicit DebugString(const char* text) { Assign(text); }
    DebugString(const DebugString&) = delete;
    DebugString& operator=(const DebugString&) = delete;
    ~DebugString() { delete[] Long; } // 82905bb8

    void Assign(const char* text);
    const char* GetText() const { return Long ? Long : Short; }
    u32 GetLength() const { return Length; }

private:
    void Reserve(int length);

    char Short[16] = {};
    char* Long = nullptr;
    int Capacity = 15;
    u32 Length = 0;
};

// words and floats travel in the console's big endian order.
class DebugInputStream
{
public:
    DebugInputStream() = default;
    DebugInputStream(const DebugInputStream&) = delete;
    DebugInputStream& operator=(const DebugInputStream&) = delete;
    virtual ~DebugInputStream();
    virtual bool HasMore() { return Position < Size; } // 829065c8
    virtual int Receive(void* data, int size) { return 0; }

    // makes size bytes available, false when they did not arrive.
    bool Require(int size);
    bool Read(u8& value) { return Take(&value, 1); }
    bool Read(u32& value);
    bool Read(f32& value);
    bool Read(NxVec3& value);

protected:
    void Reserve(int size);
    bool Take(void* data, int size);

    bool External = false; // the buffer is the caller's
    int Capacity = 0;
    int Position = 0;
    u8* Buffer = nullptr;
    int Size = 0;
    bool Blocking = true;
};

class DebugOutputStream
{
public:
    static constexpr int BUFFER_SIZE = 0x8000;

    virtual ~DebugOutputStream() = default;
    virtual bool CanSend() = 0;
    virtual bool Flush();
    virtual int Send(const void* data, int size) = 0;

    int Write(const void* data, int size);
    bool Write(u8 value) { return Write(&value, 1) == 1; }
    bool Write(bool value) { return Write(static_cast<u8>(value)); } // 829076d0
    bool Write(u32 value);
    bool Write(f32 value);
    bool Write(const NxVec3& value);
    bool Write(const NxPlane& value);
    bool Write(const NxMat33& value);
    bool Write(const NxMat34& value);
    bool Write(const DebugString& value);

protected:
    bool Buffered = true;
    int Used = 0;
    u8 Buffer[BUFFER_SIZE];
};

class DebugSocketStream final : public DebugInputStream, public DebugOutputStream
{
public:
    ~DebugSocketStream() override;

    bool HasMore() override { return Connected; } // 82906330
    bool CanSend() override { return Connected; } // 82906340
    int Receive(void* data, int size) override;
    int Send(const void* data, int size) override;
    bool Connect(const char* host, u32 port);
    void Close();

private:
    DebugString Host;
    u32 Port = 0;
    int Socket = -1;
    bool Connected = false;
};

class RemoteDebugger final : public NxRemoteDebugger
{
public:
    ~RemoteDebugger() override;
    void connect(const char* host, unsigned int port, u32 eventMask) override;
    void flush() override;
    bool isConnected() override;
    void frameBreak() override;
    void createObject(void* object, NxRemoteDebuggerObjectType type, const char* className, u32 mask) override;
    void removeObject(void* object, u32 mask) override;
    void addChild(void* object, void* child, u32 mask) override;
    void removeChild(void* object, void* child, u32 mask) override;
    void writeParameter(const void* parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const bool& parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const char* parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameterBlock(const void* block, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const NxMat33& parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const NxMat34& parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const NxPlane& parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const NxVec3& parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const NxU32& parameter, void* object, bool create, const char* name, u32 mask) override;
    void writeParameter(const NxReal& parameter, void* object, bool create, const char* name, u32 mask) override;
    u32 getMask() override { return Mask; } // 829066c0
    void* getPickedObject() override { return reinterpret_cast<void*>(static_cast<uintptr_t>(Picked)); } // 82906770
    NxVec3 getPickPoint() override { return PickPoint; } // 82906780

    // the sum of the characters, each times its place from 1.
    static u32 HashName(const char* name);

private:
    bool Wants(u32 mask) { return isConnected() && (Mask & mask); }
    bool BeginParameter(u8 type, u32 size, const void* object, bool create, const char* name, u32 mask);
    template<class T>
    void WriteValue(u8 type, u32 size, const T& value, const void* object, bool create, const char* name, u32 mask);
    void WriteChildMessage(u8 kind, const void* object, const void* child, u32 mask);

    DebugSocketStream Socket;
    DebugOutputStream* Output = nullptr;
    DebugInputStream* Input = nullptr;
    u32 Mask = 0xffffffff;
    u32 Picked = 0; // object ids are the low 32 bits of the address
    NxVec3 PickPoint;
};
