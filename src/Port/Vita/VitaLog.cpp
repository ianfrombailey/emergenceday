// the vita's log file, ux0:data/emergenceday/log.txt. the previous boot's is kept as log_prev.txt. everything the game
// prints goes there.
#include "PortApp.h"
#include "HostVita.h"
#include "PortCensus.h"
#include "PortLock.h"
#include "VitaPort.h"

#include <malloc.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>

#include <cxxabi.h>
#include <pthread.h>

#include <reent.h>


namespace {

const char* const LogPath = "ux0:data/emergenceday/log.txt";
const char* const PreviousPath = "ux0:data/emergenceday/log_prev.txt";
constexpr size_t MostPending = 1024 * 1024;
// the card is written once every few seconds (each write holds it for some 180 ms), sooner when much waits
constexpr auto WriteEvery = std::chrono::seconds(3);
constexpr size_t WriteAtBytes = 256 * 1024;

struct LogState {
    std::mutex Lock;
    std::atomic<uintptr_t> Holder{0}; // the thread register of the one that has the lock
    std::condition_variable Changed;
    std::string Partial; // text written without its newline yet
    std::string Pending; // whole lines for the writer
    std::string Last;    // the last line, to fold repeats
    unsigned Repeats = 0;
    bool Writing = false;
    bool Started = false;
    bool Flush = false; // FlushLog: write what there is now
};

// made on first use: static constructors print
LogState& State()
{
    static LogState& state = *new LogState;
    return state;
}

// the card is slow, so a thread writes
void WriterThread()
{
    LogState& state = State();
    // (nobody waits for it)
    sceKernelChangeThreadPriority(sceKernelGetThreadId(), 188);
    sceIoMkdir("ux0:data/emergenceday", 0777);
    sceIoRemove(PreviousPath);
    sceIoRename(LogPath, PreviousPath);
    SceUID file = sceIoOpen(LogPath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    std::string lines;
    auto wrote = std::chrono::steady_clock::now();
    for (;;) {
        {
            std::unique_lock<std::mutex> lock(state.Lock);
            state.Writing = false;
            state.Changed.notify_all();
            // (the time out: a condition variable here can lose a wake up)
            while (state.Pending.empty() ||
                   (!state.Flush && state.Pending.size() < WriteAtBytes && std::chrono::steady_clock::now() - wrote < WriteEvery))
                state.Changed.wait_for(lock, std::chrono::milliseconds(500));
            // (freed by swap under the lock: the memory layer's own lines come back in through Nested)
            state.Holder = port::ThreadRegister();
            lines.swap(state.Pending);
            state.Holder = 0;
            state.Flush = false;
            state.Writing = true;
        }
        wrote = std::chrono::steady_clock::now();
        CENSUS_SCOPE("gpu/log", "the log's thread writes to the card");
        if (file < 0 || sceIoWrite(file, lines.data(), lines.size()) < 0) {
            // an open file does not outlive the vita's sleep
            if (file >= 0)
                sceIoClose(file);
            file = sceIoOpen(LogPath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
            if (file >= 0)
                sceIoWrite(file, lines.data(), lines.size());
        }
        lines.clear();
    }
}

// the functions below run under the lock

void Queue(LogState& state, const std::string& text)
{
    CENSUS_SCOPE("gpu/log", "log lines (the census's own too)");
    CENSUS_ADD("gpu/log", "bytes of them", text.size());
    if (!state.Started) {
        state.Started = true;
        std::thread(WriterThread).detach();
    }
    const unsigned long long micro = sceKernelGetProcessTimeWide();
    char stamp[32];
    std::snprintf(stamp, sizeof(stamp), "[%5llu.%03llu] ", micro / 1000000, micro / 1000 % 1000);
    const std::string line = stamp + text + '\n';
    // the console too, at once: a crash loses what the writer has not taken
    sceClibPrintf("%s", line.c_str());
    if (state.Pending.size() > MostPending)
        return;
    state.Pending += line;
    state.Changed.notify_all();
}

void Line(LogState& state, const std::string& text)
{
    if (text == state.Last) {
        state.Repeats++;
        return;
    }
    if (state.Repeats != 0)
        Queue(state, "(the last line " + std::to_string(state.Repeats) + " more times)");
    state.Repeats = 0;
    state.Last = text;
    Queue(state, text);
}

// what the thread that has the log's lock logs itself: a string of the log that grows can find the heap full, and the
// allocator then tells so. kept here and written with the next line
char GNested[2048];
size_t GNestedSize;

void Text(const char* text, size_t length)
{
    LogState& state = State();
    const uintptr_t me = port::ThreadRegister();
    if (state.Holder.load(std::memory_order_relaxed) == me) {
        sceClibPrintf("%.*s", static_cast<int>(length), text);
        const size_t fits = std::min(length, sizeof(GNested) - GNestedSize);
        std::memcpy(GNested + GNestedSize, text, fits);
        GNestedSize += fits;
        return;
    }
    std::lock_guard<std::mutex> guard(state.Lock);
    struct Hold {
        LogState& State;
        Hold(LogState& state, uintptr_t me) : State(state) { State.Holder = me; }
        ~Hold() { State.Holder = 0; }
    } const hold(state, me);
    state.Partial.append(text, length);
    if (GNestedSize) {
        // (taken out first: this append may add to it again)
        char nested[sizeof(GNested)];
        const size_t size = GNestedSize;
        std::memcpy(nested, GNested, size);
        GNestedSize = 0;
        if (state.Partial.empty() || state.Partial.back() == '\n')
            state.Partial.append(nested, size);
        else
            state.Partial.insert(0, nested, size);
    }
    size_t end;
    while ((end = state.Partial.find('\n')) != std::string::npos) {
        const std::string line = state.Partial.substr(0, end);
        state.Partial.erase(0, end + 1);
        Line(state, line);
    }
}

}

// newlib's write, for every thread's stdout and stderr
extern "C" _ssize_t __real__write_r(struct _reent* reent, int fd, const void* data, size_t size);
extern "C" _ssize_t __wrap__write_r(struct _reent* reent, int fd, const void* data, size_t size)
{
    if (fd != 1 && fd != 2)
        return __real__write_r(reent, fd, data, size);
    Text(static_cast<const char*>(data), size);
    return static_cast<_ssize_t>(size);
}

// an abort (NOT_PORTED, NOT_DECOMPILED) leaves its message on the card first
extern "C" [[noreturn]] void __wrap_abort()
{
    static std::atomic<uintptr_t> aborting{0};
    uintptr_t nobody = 0;
    if (!aborting.compare_exchange_strong(nobody, port::ThreadRegister())) {
        // (the first one ends the game, once its lines are on the card. an abort inside its own report ends at once)
        if (nobody != port::ThreadRegister())
            sceKernelDelayThread(5 * 1000 * 1000);
    } else {
        port::vita::Log("abort from %p", __builtin_return_address(0));
        host::LogOwnCalls("abort");
        host::ReportMemory("abort");
        port::vita::FlushLog();
    }
    // the c library's abort closes the game without a trace. an undefined instruction leaves the console's crash dump
    __builtin_trap();
}

// a c++ exception is a fault in this game (its code throws none). the library's mutexes, threads and condition variables
// throw through this, called straight from the inlined code that failed: its caller goes to the log
extern "C" [[noreturn]] void __real__ZSt20__throw_system_errori(int error);
extern "C" [[noreturn]] void __wrap__ZSt20__throw_system_errori(int error)
{
    port::vita::Log("system error %d thrown from %p", error, __builtin_return_address(0));
    port::vita::FlushLog();
    __real__ZSt20__throw_system_errori(error);
}

// dev aid: every pthread logged with its creation number, start routine, creator and (once running) thread id, so a
// host sampler's unnamed "pthread" threads can be matched by creation order (straight to the console: the log
// makes its own thread)
namespace {
struct ThreadStart {
    void* (*Start)(void*);
    void* Arg;
    unsigned Number;
};
pthread_key_t GEndKey;
void EndLogged(void* number)
{
    sceClibPrintf("pthread %u ends\n", static_cast<unsigned>(reinterpret_cast<uintptr_t>(number) - 1));
}
void* StartLogged(void* context)
{
    ThreadStart start = *static_cast<ThreadStart*>(context);
    delete static_cast<ThreadStart*>(context);
    pthread_setspecific(GEndKey, reinterpret_cast<void*>(uintptr_t(start.Number) + 1));
    // (none is given means the first core alone)
    sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_ALL);
    SceKernelThreadInfo info;
    std::memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    sceKernelGetThreadInfo(sceKernelGetThreadId(), &info);
    const unsigned stack = static_cast<unsigned>(reinterpret_cast<uintptr_t>(info.stack));
    sceClibPrintf("pthread %u runs as thread 0x%08x, stack 0x%08x to 0x%08x\n", start.Number, static_cast<unsigned>(sceKernelGetThreadId()), stack,
                  stack + static_cast<unsigned>(info.stackSize));
    host::NoteThread(nullptr);
    return start.Start(start.Arg);
}
}
extern "C" int __real_pthread_create(pthread_t* thread, const pthread_attr_t* attributes, void* (*start)(void*), void* arg);
extern "C" int __wrap_pthread_create(pthread_t* thread, const pthread_attr_t* attributes, void* (*start)(void*), void* arg)
{
    static std::atomic<unsigned> count;
    static const bool keyed = pthread_key_create(&GEndKey, EndLogged) == 0;
    (void)keyed;
    const unsigned number = count++;
    sceClibPrintf("pthread %u made: start %p, arg %p, from %p\n", number, reinterpret_cast<void*>(start), arg, __builtin_return_address(0));
    return __real_pthread_create(thread, attributes, StartLogged, new ThreadStart{start, arg, number});
}

// pthread-embedded's waits that thread cancellation can end (every condition variable wait, sem_wait) poll a cancel flag
// with a 500 us timeout: each waiting thread woke 2000 times a second (~130 ms of cpu a second each in vita3k). nothing
// here cancels threads, so they block like the plain wait (same timeout, in ms)
extern "C" int pte_osSemaphorePend(SceUID semaphore, unsigned int* timeoutMs);
extern "C" int __wrap_pte_osSemaphoreCancellablePend(SceUID semaphore, unsigned int* timeoutMs)
{
    host::NoteWait();
    return pte_osSemaphorePend(semaphore, timeoutMs);
}

// pthread-embedded posts a mutex's semaphore without checking it; on the vita its tokens can pile up past what any waiter
// takes until the post overflows (SEMA_OVF, the MH3 port's hang after minutes). no mutex or condition variable here has 64
// real waiters, so a post past that count is left out.
extern "C" int __real_pte_osSemaphorePost(SceUID semaphore, int count);
extern "C" int __wrap_pte_osSemaphorePost(SceUID semaphore, int count)
{
    // (the question is a system call: one post in 16 asks, and a token too many only wakes a waiter that looks again)
    static std::atomic<unsigned> posts{0};
    if (posts.fetch_add(1, std::memory_order_relaxed) & 15)
        return __real_pte_osSemaphorePost(semaphore, count);
    SceKernelSemaInfo info;
    std::memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if (sceKernelGetSemaInfo(semaphore, &info) >= 0 && info.currentCount >= 64)
        return 0;
    return __real_pte_osSemaphorePost(semaphore, count);
}

// every pthread mutex, condition variable and semaphore is kernel semaphores underneath, made here: counted for the memory
// line (alive ones that only ever grow are objects ending without their destroy call)
std::atomic<unsigned> GPthreadMade{0}, GPthreadGone{0}, GPthreadRefused{0};
extern "C" int __real_pte_osSemaphoreCreate(int initial, SceUID* handle);
extern "C" int __wrap_pte_osSemaphoreCreate(int initial, SceUID* handle)
{
    GPthreadMade.fetch_add(1, std::memory_order_relaxed);
    const int result = __real_pte_osSemaphoreCreate(initial, handle);
    if (result) {
        // (a mutex or condition made without one fails at its first wait. straight to the console: the log has a mutex too)
        GPthreadMade.fetch_sub(1, std::memory_order_relaxed);
        GPthreadRefused.fetch_add(1, std::memory_order_relaxed);
        sceClibPrintf("pthread semaphore refused (%d)\n", result);
    }
    return result;
}
extern "C" int __real_pte_osSemaphoreDelete(SceUID handle);
extern "C" int __wrap_pte_osSemaphoreDelete(SceUID handle)
{
    GPthreadGone.fetch_add(1, std::memory_order_relaxed);
    return __real_pte_osSemaphoreDelete(handle);
}

// newlib takes a free FILE (__sfp) without a lock: two threads opening files at once (the game's saves and vitaGL's shader
// cache) could get the same one
extern "C" FILE* __real___sfp(struct _reent* reent);
extern "C" FILE* __wrap___sfp(struct _reent* reent)
{
    static std::mutex lock;
    std::lock_guard<std::mutex> guard(lock);
    return __real___sfp(reent);
}

// a thread that ends leaves its newlib reent, and the reent's reuse closes its standard streams: fds 0 to 2. a file opened
// after could then get fd 1 or 2, whose writes __wrap__write_r sends to the log. the standard fds stay open.
extern "C" int __real__close_r(struct _reent* reent, int fd);
extern "C" int __wrap__close_r(struct _reent* reent, int fd)
{
    if (fd >= 0 && fd <= 2)
        return 0;
    return __real__close_r(reent, fd);
}

// every thread_local of the program goes through this function (the toolchain has no real ones). libgcc's own asks pthread for the
// thread's table, which asks the kernel for the thread and then walks a list of keys. here the table's address is a word of the
// thread's own memory, read with the thread register; the rest is as in libgcc (blocks made on first use, freed at the thread's end)
namespace {
struct TlsObject {
    uintptr_t Size, Align;
    std::atomic<uintptr_t> Index; // from 1, given at the first use by any thread
    const void* First;
};
struct TlsTable {
    uintptr_t Count;
    void* Blocks[1];
};
// the word before newlib's own (0x89, its reent); nothing in the toolchain's libraries uses it
constexpr int TlsWord = 0x88;

inline uintptr_t ThreadBase()
{
    uintptr_t value;
    asm("mrc p15, 0, %0, c13, c0, 3" : "=r"(value));
    return value;
}

TlsTable** TlsSlot()
{
    // the word lies at the same distance from the register's value in every thread
    static std::atomic<intptr_t> distance{0};
    intptr_t at = distance.load(std::memory_order_relaxed);
    if (!at) {
        at = static_cast<intptr_t>(reinterpret_cast<uintptr_t>(sceKernelGetTLSAddr(TlsWord)) - ThreadBase());
        distance.store(at, std::memory_order_relaxed);
    }
    return reinterpret_cast<TlsTable**>(ThreadBase() + at);
}

void FreeTlsTable(void* memory)
{
    TlsTable* table = static_cast<TlsTable*>(memory);
    if (*TlsSlot() == table)
        *TlsSlot() = nullptr;
    for (uintptr_t i = 0; i < table->Count; i++)
        if (table->Blocks[i])
            std::free(static_cast<void**>(table->Blocks[i])[-1]);
    std::free(table);
}

__attribute__((noinline)) void* MakeTls(TlsObject* object)
{
    static pthread_key_t key;
    static const bool keyed = pthread_key_create(&key, FreeTlsTable) == 0;
    static std::atomic<uintptr_t> given{0};
    uintptr_t index = object->Index.load(std::memory_order_acquire);
    if (!index) {
        const uintptr_t next = given.fetch_add(1) + 1;
        if (object->Index.compare_exchange_strong(index, next))
            index = next;
    }
    TlsTable** const slot = TlsSlot();
    TlsTable* table = *slot;
    if (!table || table->Count < index) {
        const uintptr_t had = table ? table->Count : 0, count = index + 32;
        table = static_cast<TlsTable*>(std::realloc(table, sizeof(uintptr_t) + count * sizeof(void*)));
        if (!table)
            std::abort();
        std::memset(table->Blocks + had, 0, (count - had) * sizeof(void*));
        table->Count = count;
        *slot = table;
        if (keyed)
            pthread_setspecific(key, table);
    }
    // the block's own start is kept in the word before the object
    const uintptr_t align = std::max<uintptr_t>(object->Align, sizeof(void*));
    void* const block = std::malloc(object->Size + sizeof(void*) + align - 1);
    if (!block)
        std::abort();
    void* const value = reinterpret_cast<void*>((reinterpret_cast<uintptr_t>(block) + sizeof(void*) + align - 1) & ~(align - 1));
    static_cast<void**>(value)[-1] = block;
    if (object->First)
        std::memcpy(value, object->First, object->Size);
    else
        std::memset(value, 0, object->Size);
    table->Blocks[index - 1] = value;
    return value;
}
}

extern "C" __attribute__((used)) void* __emutls_get_address(void* control)
{
    TlsObject* object = static_cast<TlsObject*>(control);
    const uintptr_t index = object->Index.load(std::memory_order_acquire);
    const TlsTable* table = *TlsSlot();
    if (__builtin_expect(index && table && index <= table->Count, 1))
        if (void* value = table->Blocks[index - 1])
            return value;
    return MakeTls(object);
}

// the first use of a function's static object. the library's own waits for a thread that makes it with the c library's condition
// variable, which can lose the wake: the second thread then sleeps for good. the guard's first byte says made (the compiler reads
// it), the second is ours: somebody makes it now
extern "C" __attribute__((used)) int __cxa_guard_acquire(__cxxabiv1::__guard* guard)
{
    auto* const bytes = reinterpret_cast<std::atomic<uint8_t>*>(guard);
    for (;;) {
        if (bytes[0].load(std::memory_order_acquire))
            return 0;
        if (!bytes[1].exchange(1, std::memory_order_acquire)) {
            if (!bytes[0].load(std::memory_order_acquire))
                return 1;
            bytes[1].store(0, std::memory_order_release);
            return 0;
        }
        sceKernelDelayThread(200);
    }
}
extern "C" __attribute__((used)) void __cxa_guard_release(__cxxabiv1::__guard* guard)
{
    auto* const bytes = reinterpret_cast<std::atomic<uint8_t>*>(guard);
    bytes[0].store(1, std::memory_order_release);
    bytes[1].store(0, std::memory_order_release);
}
extern "C" __attribute__((used)) void __cxa_guard_abort(__cxxabiv1::__guard* guard)
{
    reinterpret_cast<std::atomic<uint8_t>*>(guard)[1].store(0, std::memory_order_release);
}

#ifdef EDAY_TLS_COUNT
// dev aid: the emulated thread_local lookups, counted without a lock (an estimate) and taken by the present line
extern "C" void* __real___emutls_get_address(void* object);
extern "C" {
unsigned GTlsLookups;
}
struct TlsHot {
    void* Object;
    unsigned Count;
};
TlsHot GTlsHot[32];
extern "C" void* __wrap___emutls_get_address(void* object)
{
    GTlsLookups++;
    // which variables (racy, an estimate): a slot by the object's address
    TlsHot& hot = GTlsHot[(reinterpret_cast<uintptr_t>(object) >> 4) % 32];
    if (hot.Object == object)
        hot.Count++;
    else if (!hot.Object)
        hot.Object = object;
    return __real___emutls_get_address(object);
}
extern "C" void LogTlsHot()
{
    for (TlsHot& hot : GTlsHot)
        if (hot.Object && hot.Count > 1000)
            port::vita::Log("thread_local %p: %u", hot.Object, hot.Count);
    for (TlsHot& hot : GTlsHot)
        hot.Count = 0;
}
#endif

// vitaGL's own error lines
extern "C" void vgl_port_log(const char* format, ...)
{
    char text[1024];
    va_list args;
    va_start(args, format);
    const int length = std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (std::strstr(text, "fatal internal error"))
        port::vita::GCompilerBroken = true;
    // a patch the patcher refused or a full table comes at every draw: the first few and then each doubling
    if (std::strstr(text, "shader patching failed") || std::strstr(text, ": Out of ")) {
        static std::atomic<unsigned> failed;
        const unsigned times = ++failed;
        if (times > 8 && (times & (times - 1)) != 0)
            return;
        port::vita::Log("vitaGL: (time %u) %s", times, text);
        return;
    }
    // the shader compiler's warnings are noise
    if (length > 0 && !std::strstr(text, "W] "))
        port::vita::Log("vitaGL: %s", text);
}

namespace port::vita {

const char* const Root = "ux0:data/emergenceday";

void Log(const char* format, ...)
{
    char text[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::string line = text;
    if (line.empty() || line.back() != '\n')
        line += '\n';
    Text(line.data(), line.size());
}

bool HoldsLog() { return State().Holder.load(std::memory_order_relaxed) == port::ThreadRegister(); }

void FlushLog()
{
    LogState& state = State();
    // (an abort out of a line's own string: this thread has the lock, and waiting for it would hide the crash)
    if (state.Holder.load(std::memory_order_relaxed) == port::ThreadRegister())
        return;
    std::unique_lock<std::mutex> lock(state.Lock);
    state.Flush = true;
    state.Changed.notify_all();
    state.Changed.wait_for(lock, std::chrono::seconds(2), [&state] { return state.Pending.empty() && !state.Writing; });
}

void LogMemory(const char* when)
{
    SceKernelFreeMemorySizeInfo info = {};
    info.size = sizeof(info);
    sceKernelGetFreeMemorySize(&info);
    const struct mallinfo heap = mallinfo();
    Log("memory (%s): newlib heap %u KB used of %u KB taken; system free: main %d KB, cdram %d KB, phycont %d KB", when,
        static_cast<unsigned>(heap.uordblks) / 1024, static_cast<unsigned>(heap.arena) / 1024, info.size_user / 1024,
        info.size_cdram / 1024, info.size_phycont / 1024);
    host::ReportMemory(when);
    ReportPatcher(when);
    ReportHeapSamples(std::strcmp(when, "running") != 0);
    Log("memory (%s): lock sleepers: %u semaphores made, %u refused, %u sleeps; pthread semaphores alive: %u, refused: %u", when, park::GMade.load(), park::GRefused.load(),
        park::GSleeps.load(), GPthreadMade.load() - GPthreadGone.load(), GPthreadRefused.load());
}

}

void port::FlushLogNow() { port::vita::FlushLog(); }
