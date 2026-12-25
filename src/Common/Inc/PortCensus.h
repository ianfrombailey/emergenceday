// port, dev aid: the census. every use of the machine named at its place in the code: time, calls, bytes, live objects.
// off unless the tree is configured with EDAY_CENSUS, and then nothing is left of it.
#pragma once

#include <cstdint>

#ifdef EDAY_CENSUS

namespace port::census {

struct Node {
    const char *Area, *Name;
    Node* Next = nullptr;
    volatile uint32_t Calls = 0, Micros = 0, Most = 0;
    volatile int64_t Amount = 0;      // what Add was given since the last report
    volatile int64_t Live = 0, Peak = 0; // what Hold was given so far
    Node(const char* area, const char* name);
};

uint64_t Now();
void Time(Node& node, uint64_t micros);
void Add(Node& node, int64_t amount);
void Hold(Node& node, int64_t change);
void Frame(); // once a frame shown: reports every EDAY_CENSUS_EVERY seconds (10)

struct Scope {
    Node& To;
    uint64_t Start = Now();
    explicit Scope(Node& to) : To(to) {}
    ~Scope() { Time(To, Now() - Start); }
};

}

#define CENSUS_JOIN2(a, b) a##b
#define CENSUS_JOIN(a, b) CENSUS_JOIN2(a, b)
// the time from here to the end of the block, and one call
#define CENSUS_SCOPE(area, name) \
    static port::census::Node CENSUS_JOIN(censusNode, __LINE__)(area, name); \
    port::census::Scope CENSUS_JOIN(censusScope, __LINE__)(CENSUS_JOIN(censusNode, __LINE__))
// an amount used here (bytes read, voices mixed, nodes visited, draws)
#define CENSUS_ADD(area, name, amount) \
    do { \
        static port::census::Node censusNode(area, name); \
        port::census::Add(censusNode, static_cast<int64_t>(amount)); \
    } while (0)
// objects or bytes that live on: + when made, - when let go of. use the same name at both places
#define CENSUS_HOLD(area, name, change) \
    do { \
        static port::census::Node censusNode(area, name); \
        port::census::Hold(censusNode, static_cast<int64_t>(change)); \
    } while (0)
#define CENSUS_FRAME() port::census::Frame()
#ifdef __vita__
namespace host { extern thread_local const char* GMemoryTag; } // HostVita.h
namespace port::census {
struct Owner {
    const char* const Before = host::GMemoryTag;
    explicit Owner(const char* name) { host::GMemoryTag = name; }
    ~Owner() { host::GMemoryTag = Before; }
};
}
// who the memory taken from here to the end of the block is for. the name has to stay
#define CENSUS_OWNER(name) port::census::Owner CENSUS_JOIN(censusOwner, __LINE__)(name)
#else
#define CENSUS_OWNER(name) static_assert(true, "")
#endif

#else

#define CENSUS_SCOPE(area, name) static_assert(true, "")
#define CENSUS_ADD(area, name, amount) static_cast<void>(0)
#define CENSUS_HOLD(area, name, change) static_cast<void>(0)
#define CENSUS_FRAME() static_cast<void>(0)
#define CENSUS_OWNER(name) static_assert(true, "")

#endif
