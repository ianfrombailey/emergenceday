// the census's counters and report (PortCensus.h). lines: census|area|name|calls a frame|ms a frame|longest ms|amount a frame|live|peak
#include "PortCensus.h"

#ifdef EDAY_CENSUS

#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace port::vita {
void Log(const char* format, ...);
}

namespace port::census {

static std::atomic<Node*> GFirst{nullptr};

Node::Node(const char* area, const char* name) : Area(area), Name(name)
{
    Next = GFirst.load();
    while (!GFirst.compare_exchange_weak(Next, this)) {
    }
}

uint64_t Now() { return sceKernelGetProcessTimeWide(); }

void Time(Node& node, uint64_t micros)
{
    __atomic_add_fetch(&node.Calls, 1u, __ATOMIC_RELAXED);
    __atomic_add_fetch(&node.Micros, static_cast<uint32_t>(micros), __ATOMIC_RELAXED);
    if (micros > node.Most)
        node.Most = static_cast<uint32_t>(micros);
}

void Add(Node& node, int64_t amount)
{
    __atomic_add_fetch(&node.Calls, 1u, __ATOMIC_RELAXED);
    __atomic_add_fetch(&node.Amount, amount, __ATOMIC_RELAXED);
}

void Hold(Node& node, int64_t change)
{
    __atomic_add_fetch(&node.Calls, 1u, __ATOMIC_RELAXED);
    __atomic_add_fetch(&node.Live, change, __ATOMIC_RELAXED);
}

void Frame()
{
    static uint64_t last = Now();
    static uint32_t frames;
    static const uint64_t every = (std::getenv("EDAY_CENSUS_EVERY") ? std::atoi(std::getenv("EDAY_CENSUS_EVERY")) : 10) * 1000000ull;
    frames++;
    const uint64_t now = Now();
    if (now - last < every)
        return;
    struct Sum {
        uint32_t Calls = 0, Micros = 0, Most = 0;
        int64_t Amount = 0, Live = 0;
    };
    // (places of one name are one line)
    static std::map<std::pair<std::string, std::string>, int64_t> peaks;
    std::map<std::pair<std::string, std::string>, Sum> sums;
    const Node* before = nullptr; // the counter whose link led to this one
    for (Node* node = GFirst.load(); node; before = node, node = node->Next) {
        if (!node->Area || !node->Name) {
            // something wrote over the counter or over the link to it: the memory around tells what
            vita::Log("census: a counter without a name at %p, reached from %p (%s, %s)", static_cast<void*>(node), static_cast<const void*>(before),
                      before && before->Area ? before->Area : "-", before && before->Name ? before->Name : "-");
            const uint32_t* const words = reinterpret_cast<const uint32_t*>(node);
            for (int i = 0; i < int(sizeof(Node) / 4); i += 4)
                vita::Log("census: its words from %d: %08x %08x %08x %08x", i, unsigned(words[i]), unsigned(words[i + 1]), unsigned(words[i + 2]), unsigned(words[i + 3]));
            continue;
        }
        Sum& sum = sums[{node->Area, node->Name}];
        sum.Calls += __atomic_exchange_n(&node->Calls, 0u, __ATOMIC_RELAXED);
        sum.Micros += __atomic_exchange_n(&node->Micros, 0u, __ATOMIC_RELAXED);
        sum.Most = std::max<uint32_t>(sum.Most, uint32_t(node->Most));
        node->Most = 0;
        sum.Amount += __atomic_exchange_n(&node->Amount, int64_t(0), __ATOMIC_RELAXED);
        sum.Live += __atomic_load_n(&node->Live, __ATOMIC_RELAXED);
    }
    vita::Log("census: %u frames in %u ms", unsigned(frames), unsigned((now - last) / 1000));
    for (const auto& item : sums) {
        const Sum& s = item.second;
        int64_t& peak = peaks[item.first];
        peak = std::max(peak, s.Live);
        if (!s.Calls && !s.Live)
            continue;
        vita::Log("census|%s|%s|%.2f|%.3f|%.2f|%.1f|%lld|%lld", item.first.first.c_str(), item.first.second.c_str(), double(s.Calls) / frames,
                  s.Micros / 1000.0 / frames, s.Most / 1000.0, double(s.Amount) / frames, static_cast<long long>(s.Live), static_cast<long long>(peak));
    }
    frames = 0;
    last = Now();
}

}

#endif
