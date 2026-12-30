// see UnTickTimes.h
#include "UnTickTimes.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <unordered_map>
#include <vector>
#include "UnMisc.h"

bool GTimesTicks;

struct FTimeOf {
    QWORD Own = 0, Most = 0;
    DWORD Calls = 0;
};
static std::unordered_map<const UObject*, FTimeOf> GTimeOf;
static FTickTime* GOpenTime;
static std::thread::id GTickThread;

void FTickTime::Begin()
{
    // (the game thread's alone)
    if (GTickThread != std::this_thread::get_id()) {
        What = nullptr;
        return;
    }
    Outer = GOpenTime;
    GOpenTime = this;
    Start = appCycles();
}

void FTickTime::End()
{
    const QWORD took = appCycles() - Start;
    GOpenTime = Outer;
    if (Outer)
        Outer->Inner += took;
    FTimeOf& time = GTimeOf[What];
    time.Own += took - Inner;
    time.Most = std::max(time.Most, took);
    time.Calls++;
}

void ReportTickTimes()
{
    constexpr DWORD Every = 300;
    static DWORD ticks;
    // (asked at the first tick: a file's values are made before dev.txt is read)
    static const bool asked = GTimesTicks = std::getenv("EDAY_TICK_TIMES") != nullptr;
    if (!asked)
        return;
    GTickThread = std::this_thread::get_id();
    if (++ticks % Every)
        return;
    std::vector<std::pair<const UObject*, FTimeOf>> all(GTimeOf.begin(), GTimeOf.end());
    std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.second.Own > b.second.Own; });
    QWORD sum = 0;
    for (const auto& one : all)
        sum += one.second.Own;
    const double toMs = GSecondsPerCycle * 1000.0;
    std::fprintf(stderr, "tick times: %.2f ms a tick in %u kinds\n", static_cast<double>(sum) * toMs / Every, static_cast<unsigned>(all.size()));
    for (size_t i = 0; i < std::min<size_t>(all.size(), 45); i++) {
        char name[96];
        size_t length = 0;
        const FString path = all[i].first->GetPathName();
        for (const TCHAR* c = *path; *c && length < sizeof(name) - 1; c++)
            name[length++] = static_cast<char>(*c);
        name[length] = 0;
        const FTimeOf& time = all[i].second;
        std::fprintf(stderr, "tick time: %6.3f ms a tick, %6.1f calls, longest %7.2f ms: %s\n", static_cast<double>(time.Own) * toMs / Every,
                     static_cast<double>(time.Calls) / Every, static_cast<double>(time.Most) * toMs, name);
    }
    GTimeOf.clear();
}

void ForgetTickTimes() { GTimeOf.clear(); }
