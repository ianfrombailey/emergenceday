// decides which mips of the textures are in memory.
#include "UnContentStreaming.h"

#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <cmath>

#if defined(__vita__)
#include "UnBakeTour.h"
#endif
#include "UnClass.h"
#include "UnConfig.h"
#include "UnLightMap.h"
#include "UnMisc.h"
#include "UnModelCheck.h"
#include "UnNavigation.h"
#include "UnRenderResource.h"
#include "UnSceneRenderTargets.h"
#include "UnTextureMemory.h"
#include "UnTextureResource.h"
#include "UnWorld.h"

#if defined(__vita__)
namespace host {
size_t FreeGameMemory(); // HostVita.h
size_t LargestFreeGamePiece();
extern void (*GMakeRoom)(size_t bytes);
extern void (*GReleaseVideo)();
}
#endif
#if defined(__vita__)
// UnLevelBake.cpp
UBOOL IsUnseenByBakedNodes(const FVector& center, FLOAT radius, const FVector& viewOrigin);
void TakeUnseenCounts(DWORD& asked, DWORD& passed);
#else
// only the vita has a baked visibility
static UBOOL IsUnseenByBakedNodes(const FVector&, FLOAT, const FVector&) { return 0; }
static void TakeUnseenCounts(DWORD& asked, DWORD& passed) { asked = passed = 0; }
#endif

FStreamingManagerCollection* GStreamingManager;

// UnTextureMemory.cpp
INT GetTextureMemoryRoom();
extern INT GTextureBytesBesidePool;
extern std::atomic<DWORD> GTextureDetailRefusedMs; // UnTextureResource.cpp
extern std::atomic<INT> GTextureDetailRefusals;
static unsigned LargestPieceKB()
{
#if defined(__vita__)
    return static_cast<unsigned>(host::LargestFreeGamePiece() / 1024);
#else
    return 0;
#endif
}

namespace {

constexpr INT MinResidentMips = 7;
constexpr INT MaxResidentMips = 13;
constexpr INT MaxRequestedBytesPerTick = 3 * 1024 * 1024;
constexpr FLOAT MaxFudgeFactor = 10.f; // 82bb8440

// 0 for 1 and less
INT CeilLogTwo(DWORD value)
{
    return value > 1 ? 32 - __builtin_clz(value - 1) : 0;
}
void WaitForRenderThread()
{
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}

#if defined(__vita__)
thread_local bool GIsStreamingThread; // the game's

// the textures that lie in the game's memory give up detail until a piece of that size is free, the largest first. (those in the
// pool have none of it: they lost their detail for nothing.) a smaller texture is made before the larger one goes, so they go a few
// at a time and what they held leaves the memory before the next few are made
void GiveTextureRoom(size_t bytes)
{
    if (!GIsStreamingThread || !GStreamingManager)
        return;
    GStreamingManager->BlockTillAllRequestsFinished();
    if (host::GReleaseVideo)
        host::GReleaseVideo();
    constexpr INT AtATime = 24;
    INT count = 0, given = 0, waiting = 0;
    const auto settle = [&waiting] {
        GStreamingManager->BlockTillAllRequestsFinished();
        if (host::GReleaseVideo)
            host::GReleaseVideo();
        waiting = 0;
    };
    // (the render thread is done with all it was given, so where the textures lie stands still)
    WaitForRenderThread();
    std::vector<UTexture2D*> beside;
    for (auto* link = GStreamableTextures; link; link = static_cast<FTextureLinkedListMirror*>(link->Next)) {
        UTexture2D* const texture = static_cast<UTexture2D*>(link->Element);
        if (texture->bIsStreamable && !texture->NeverStream && texture->Resource && static_cast<FTexture2DResource*>(texture->Resource)->IsBesidePool())
            beside.push_back(texture);
    }
    std::sort(beside.begin(), beside.end(), [](UTexture2D* a, UTexture2D* b) { return a->GetSize(a->ResidentMips) > b->GetSize(b->ResidentMips); });
    constexpr INT Rounds = 3;
    for (size_t i = 0; i < beside.size() * Rounds && host::LargestFreeGamePiece() < bytes + 64 * 1024; i++) {
        UTexture2D* const texture = beside[i % beside.size()];
        const INT least = std::max(MinResidentMips, texture->Mips.Num() - texture->MipTailBaseIdx);
        if (texture->PendingMipChangeRequestStatus.Value != 0 || texture->ResidentMips <= least)
            continue;
        texture->RequestedMips = texture->ResidentMips - 1;
        given += texture->GetSize(texture->ResidentMips) - texture->GetSize(texture->RequestedMips);
        static_cast<FTexture2DResource*>(texture->Resource)->BeginUpdateMipCount();
        count++;
        if (++waiting == AtATime)
            settle();
    }
    if (waiting)
        settle();
    std::fprintf(stderr, "texture streaming: %d textures of %u in the game's memory gave up a level of detail (%d KB) for a request of %u KB, largest free piece now %u KB\n", count,
                 static_cast<unsigned>(beside.size()), given / 1024,
                 static_cast<unsigned>(bytes / 1024), LargestPieceKB());
}
#endif

} // namespace

// 82445670
void FStreamingManagerCollection::Tick(FLOAT deltaTime)
{
    for (INT i = 0; i < NumIterations; i++) {
        // the render thread has to be done with the round before
        if (i > 0)
            WaitForRenderThread();
        for (INT j = 0; j < StreamingManagers.Num(); j++)
            StreamingManagers(j)->Tick(deltaTime);
    }
    NumIterations = 1;
    GStreamingViewInfos.Empty();
}
// 82445790
void FStreamingManagerCollection::BlockTillAllRequestsFinished()
{
    for (INT i = 0; i < StreamingManagers.Num(); i++)
        StreamingManagers(i)->BlockTillAllRequestsFinished();
}
// 824457e8
void FStreamingManagerCollection::NotifyLevelChange()
{
    for (INT i = 0; i < StreamingManagers.Num(); i++)
        StreamingManagers(i)->NotifyLevelChange();
}

void NotifyStreamingOfLevelChange() { GStreamingManager->NotifyLevelChange(); }
void TickTextureStreaming(FLOAT deltaTime) { GStreamingManager->Tick(deltaTime); }

FStreamingManagerTexture::FStreamingManagerTexture()
{
    const TCHAR* const section = TEXT("TextureStreaming");
    GConfig->GetInt(section, TEXT("HysteresisLimit"), HysteresisLimit, GEngineIni);
    GConfig->GetInt(section, TEXT("DropMipLevelsLimit"), DropMipLevelsLimit, GEngineIni);
    GConfig->GetInt(section, TEXT("StopIncreasingLimit"), StopIncreasingLimit, GEngineIni);
    GConfig->GetInt(section, TEXT("StopStreamingLimit"), StopStreamingLimit, GEngineIni);
    GConfig->GetInt(section, TEXT("MinRequestedMipsToConsider"), MinRequestedMipsToConsider, GEngineIni);
    GConfig->GetFloat(section, TEXT("MinTimeToGuaranteeMinMipCount"), MinTimeToGuaranteeMinMipCount, GEngineIni);
    GConfig->GetFloat(section, TEXT("MaxTimeToGuaranteeMinMipCount"), MaxTimeToGuaranteeMinMipCount, GEngineIni);
    GConfig->GetFloat(section, TEXT("FudgeFactorIncreaseRateOfChange"), FudgeFactorIncreaseRateOfChange, GEngineIni);
    GConfig->GetFloat(section, TEXT("FudgeFactorDecreaseRateOfChange"), FudgeFactorDecreaseRateOfChange, GEngineIni);
    // the file has them in megabytes
    HysteresisLimit <<= 20;
    DropMipLevelsLimit <<= 20;
    StopIncreasingLimit <<= 20;
    StopStreamingLimit <<= 20;
}

// 82445b40
void FStreamingManagerTexture::NotifyLevelChange()
{
    RemainingTicksToDisregardWorldTextures = 10;
    LastLevelChangeTime = appSeconds();
    bUseMinRequestedLimit = 1;
}

// port: light and shadow maps are atlases of small pieces. a level of detail less than the view asks for mixes neighbours into
// thin pieces and shows as blocks of light on walls, so the memory rule's distance factor passes them by.
// EDAY_LIGHTMAP_FACTOR=1: they follow it as every other texture does
static UBOOL IsBakedLight(const UTexture2D* texture)
{
    static const bool follows = std::getenv("EDAY_LIGHTMAP_FACTOR") != nullptr;
    return !follows && (texture->IsA(ULightMapTexture2D::StaticClass()) || texture->IsA(UShadowMapTexture2D::StaticClass()));
}
// what the baked light holds now, for the memory rule's line
static void CountBakedLight(INT& count, INT& residentKB, INT& wholeKB, INT& short1, INT& short2)
{
    count = residentKB = wholeKB = short1 = short2 = 0;
    for (auto* link = GStreamableTextures; link; link = static_cast<FTextureLinkedListMirror*>(link->Next)) {
        UTexture2D* const texture = static_cast<UTexture2D*>(link->Element);
        if (!texture->IsA(ULightMapTexture2D::StaticClass()) && !texture->IsA(UShadowMapTexture2D::StaticClass()))
            continue;
        // (whole is what the texture group lets it have)
        const INT most = std::max(1, texture->Mips.Num() - texture->CachedCombinedLODBias);
        count++;
        residentKB += texture->GetSize(texture->ResidentMips) / 1024;
        wholeKB += texture->GetSize(most) / 1024;
        short1 += most - texture->ResidentMips == 1;
        short2 += most - texture->ResidentMips >= 2;
    }
}

// the most that a handler asks for
INT FStreamingManagerTexture::GetWantedMips(UTexture2D* texture) const
{
    const INT maxMips = std::max(1, texture->Mips.Num() - texture->CachedCombinedLODBias);
    INT wanted = maxMips;
    if (!texture->bGlobalForceMipLevelsToBeResident && !texture->bForceMiplevelsToBeResident && GEngine->bUseTextureStreaming) {
        wanted = INDEX_NONE;
        const FLOAT factor = IsBakedLight(texture) ? 1.f : FudgeFactor;
        for (INT i = 0; i < TextureStreamingHandlers.Num(); i++)
            wanted = std::max(wanted, TextureStreamingHandlers(i)->GetWantedMips(texture, GStreamingViewInfos, factor, maxMips));
        if (wanted == INDEX_NONE) {
            FStreamingHandlerTextureLastRender lastRender;
            wanted = lastRender.GetWantedMips(texture, GStreamingViewInfos, factor, maxMips);
        }
    }
#if defined(__vita__)
    // (the bake tour shows no textures: their memory goes to the levels)
    if (BakeTourOn())
        wanted = INDEX_NONE;
#endif
    const INT least = std::min(maxMips, MinResidentMips);
    wanted = wanted < least ? least : std::min(wanted, std::min(maxMips, MaxResidentMips));
    // the mips of the tail are one block
    return std::max(wanted, std::max(0, texture->Mips.Num() - texture->MipTailBaseIdx));
}

// 82445bb8
void FStreamingManagerTexture::Tick(FLOAT deltaTime)
{
    if (!GNextStreamableTexture)
        GNextStreamableTexture = GStreamableTextures;
    if (GNextStreamableTexture == GStreamableTextures) {
        NumStreamingTextures = 0;
        NumRequestsInCancelationPhase = 0;
        NumRequestsInUpdatePhase = 0;
        NumRequestsInFinalizePhase = 0;
        TotalIntermediateTexturesSize = 0;
        NumIntermediateTextures = 0;
        TotalStreamingTexturesSize = 0;
        TotalStreamingTexturesMaxSize = 0;
        NumTexturesIncreasing = 0;
    }

    INT updating = 0, finalizing = 0, canceling = 0, intermediateSize = 0, intermediateCount = 0, increasing = 0;
    INT requestedBytes = 0;
    // the file's limits are megabytes left free of the console's 140: of a smaller room they keep the same share free, else
    // more than half of it is never used and every texture sits levels below what it could be. EDAY_STREAM_LIMITS_AS_DISC=1: as read
    static bool scaled = std::getenv("EDAY_STREAM_LIMITS_AS_DISC") != nullptr;
    if (!scaled)
        if (const INT room = GetTextureMemoryRoom(); room > 0) {
            scaled = true;
            INT filePool = 0;
            GConfig->GetInt(TEXT("TextureStreaming"), TEXT("PoolSize"), filePool, GEngineIni);
            if (const DOUBLE share = filePool > 0 ? static_cast<DOUBLE>(room) / (static_cast<DOUBLE>(filePool) * 1048576.) : 1.; share < 1.)
                for (INT* const limit : {&HysteresisLimit, &DropMipLevelsLimit, &StopIncreasingLimit, &StopStreamingLimit})
                    *limit = static_cast<INT>(*limit * share);
            std::fprintf(stderr, "texture streaming: room %d KB of the file's %d MB: detail drops below %d KB free and comes back above %d\n", room / 1024, filePool,
                         DropMipLevelsLimit / 1024, HysteresisLimit / 1024);
        }
    INT available = GetAvailableTextureMemory();
#if defined(__vita__)
    // the room is a fixed share of the memory. while the game's memory has far more free than a level's arrival takes, detail may
    // have some of that too: the textures lay levels below what they could be with 50 MB unused. it goes back as the free memory
    // falls. EDAY_STREAM_EXTRA_MB (24; 0: the room alone), EDAY_STREAM_LEAVE_MB (48)
    {
        static const size_t most = static_cast<size_t>(std::getenv("EDAY_STREAM_EXTRA_MB") ? std::atoi(std::getenv("EDAY_STREAM_EXTRA_MB")) : 24) << 20;
        static const size_t leave = static_cast<size_t>(std::getenv("EDAY_STREAM_LEAVE_MB") ? std::atoi(std::getenv("EDAY_STREAM_LEAVE_MB")) : 48) << 20;
        const size_t unused = host::FreeGameMemory();
        const INT extra = static_cast<INT>(unused > leave ? std::min(unused - leave, most) : 0);
        available += extra;
        static INT ticks, low = 0x7fffffff, high;
        low = std::min(low, extra);
        high = std::max(high, extra);
        if (++ticks >= 600) {
            if (most)
                std::fprintf(stderr, "texture streaming: %d to %d KB more than the room from the game's unused memory in 600 ticks (%u KB unused now, %d KB of textures lie there)\n",
                             low / 1024, high / 1024, static_cast<unsigned>(unused / 1024), GTextureBytesBesidePool / 1024);
            ticks = 0;
            low = 0x7fffffff;
            high = 0;
        }
    }
#endif
    // port: every level that is read from the disc lies in the game's own memory until the texture has it (170 KB for one of
    // 512), and a level that loads needs that memory at the same time: 12 MB of them once took the last of it. detail only
    // comes while this much is left (EDAY_STREAM_KEEP_MB, 24; 0 as the disc has it)
    static const INT keep = (std::getenv("EDAY_STREAM_KEEP_MB") ? std::atoi(std::getenv("EDAY_STREAM_KEEP_MB")) : 24) * 1024 * 1024;
    INT spare = 0x7fffffff;
#if defined(__vita__)
    if (keep)
        spare = static_cast<INT>(std::min<size_t>(host::FreeGameMemory(), 0x7fffffff)) - keep;
#endif
#if defined(__vita__)
    GIsStreamingThread = true;
    host::GMakeRoom = GiveTextureRoom;
    // the textures that lie in the game's memory give up detail before the last of it is gone (a level that comes in while the
    // old one is still there takes it)
    constexpr size_t low = 18 * 1024 * 1024;
    static INT lowTicks;
    if (keep && GTextureBytesBesidePool > 0 && host::FreeGameMemory() < low) {
        available = std::min(available, DropMipLevelsLimit);
        if (lowTicks++ % 300 == 0)
            std::fprintf(stderr, "texture streaming: %u KB free in the game's memory, detail drops (%d KB of textures lie there)\n",
                         static_cast<unsigned>(host::FreeGameMemory() / 1024), GTextureBytesBesidePool / 1024);
    }
#endif
    static INT held;
    // (through 64 bits: the clock's milliseconds do not fit 32, and a straight cast stays at the top value)
    const DWORD refusedMs = GTextureDetailRefusedMs.load();
    const bool refusedLately = refusedMs && static_cast<DWORD>(static_cast<QWORD>(appSeconds() * 1000.)) - refusedMs < 2000;
    if (RemainingTicksToDisregardWorldTextures > 0)
        RemainingTicksToDisregardWorldTextures--;
    if (RemainingTicksToSuspendActivity > 0)
        RemainingTicksToSuspendActivity--;
    FudgeFactor = std::clamp(FudgeFactorRateOfChange * std::min(deltaTime, 0.1f) + FudgeFactor, 1.f, MaxFudgeFactor);

    // the console looks at a tenth of its textures in each of 30 frames a second. at a lower frame rate as many are looked at in
    // the same time: else the memory rule below answers a second late and swings, and textures are seen losing their detail and
    // getting it back. EDAY_STREAM_BY_FRAME=1: a tenth a frame
    static const bool byFrame = std::getenv("EDAY_STREAM_BY_FRAME") != nullptr;
    const INT tenth = std::max(1, GNumStreamableTextures / 10);
    const INT share = byFrame ? tenth : std::clamp(static_cast<INT>(static_cast<FLOAT>(tenth) * deltaTime * 30.f + 0.5f), tenth, std::max(tenth, GNumStreamableTextures));
    {
        // what the rule did, every 20 s: a factor that moves between its ends is the swing
        static FLOAT lowFudge = 1.e9f, highFudge;
        static INT lowAvailable = 0x7fffffff, highAvailable, ticks;
        static DOUBLE nextAt;
        lowFudge = std::min(lowFudge, FudgeFactor);
        highFudge = std::max(highFudge, FudgeFactor);
        lowAvailable = std::min(lowAvailable, available);
        highAvailable = std::max(highAvailable, available);
        ticks++;
        if (appSeconds() >= nextAt) {
            DWORD asked = 0, passed = 0;
            TakeUnseenCounts(asked, passed);
            if (nextAt != 0.)
                std::fprintf(stderr, "texture streaming in %d ticks: distance factor %.2f to %.2f, memory free for it %d to %d KB (drops below %d, gives back above %d), %d textures, %d looked at a tick; %u of %u far instances passed over as hidden by the baked visibility; %d held back for want of memory, %d refused by the render thread so far; largest free piece of the game's memory %u KB\n",
                             ticks, lowFudge, highFudge, lowAvailable / 1024, highAvailable / 1024, DropMipLevelsLimit / 1024, HysteresisLimit / 1024, GNumStreamableTextures, share,
                             static_cast<unsigned>(passed), static_cast<unsigned>(asked), held, GTextureDetailRefusals.load(), LargestPieceKB());
            if (nextAt != 0.) {
                INT count, residentKB, wholeKB, short1, short2;
                CountBakedLight(count, residentKB, wholeKB, short1, short2);
                std::fprintf(stderr, "texture streaming: %d light and shadow maps hold %d KB of %d KB whole; %d are one level short of whole, %d two or more (%s)\n", count,
                             residentKB, wholeKB, short1, short2, std::getenv("EDAY_LIGHTMAP_FACTOR") ? "they follow the distance factor" : "the distance factor passes them by");
            }
            held = 0;
            nextAt = appSeconds() + 20.;
            lowFudge = 1.e9f;
            highFudge = 0.f;
            lowAvailable = 0x7fffffff;
            highAvailable = ticks = 0;
        }
    }
    for (INT remaining = share; GNextStreamableTexture && remaining != 0;) {
        remaining--;
        UTexture2D* const texture = static_cast<UTexture2D*>(GNextStreamableTexture->Element);
        GNextStreamableTexture = static_cast<FTextureLinkedListMirror*>(GNextStreamableTexture->Next);

        if (RemainingTicksToDisregardWorldTextures && (texture->LODGroup == TEXTUREGROUP_World || texture->LODGroup == TEXTUREGROUP_WorldNormalMap))
            continue;
        if (!texture->bIsStreamable || texture->NeverStream || texture->Mips.Num() <= MinResidentMips ||
            texture->PendingMipChangeRequestStatus.Value == INDEX_NONE)
            continue;

        const INT wantedMips = GetWantedMips(texture);
        if (available < StopStreamingLimit)
            RemainingTicksToSuspendActivity = 3;
        const UBOOL bIsActive = RemainingTicksToSuspendActivity == 0;
        const UBOOL bIsReady = !texture->UpdateStreamingStatus();
        const INT status = texture->PendingMipChangeRequestStatus.Value;

        // a change that is no longer wanted is taken back
        UBOOL bIsCanceling = texture->bHasCancelationPending;
        const INT requested = texture->RequestedMips, resident = texture->ResidentMips;
        if (!bIsReady && requested != wantedMips && !bIsCanceling &&
            ((wantedMips < requested && wantedMips >= resident) || (wantedMips > requested && wantedMips <= resident)))
            bIsCanceling = texture->CancelPendingMipChangeRequest();
        if (bIsCanceling)
            canceling++;
        else if (status > 1)
            updating++;
        else if (status == 1)
            finalizing++;
        if (status > 0) {
            intermediateSize += texture->GetSize(texture->RequestedMips);
            intermediateCount++;
            if (texture->RequestedMips > texture->ResidentMips)
                increasing++;
        }

        if (!bIsReady || !bIsActive || wantedMips == texture->ResidentMips)
            continue;
        const UBOOL bMayIncrease = available > StopIncreasingLimit && !(bUseMinRequestedLimit && wantedMips < MinRequestedMipsToConsider);
        if (wantedMips >= texture->ResidentMips && !bMayIncrease)
            continue;
        const INT size = texture->GetSize(wantedMips);
        if (wantedMips > texture->ResidentMips) {
            // (after a refusal the others wait two seconds: each asks the render thread for memory that is not there)
            if (size > spare || refusedLately) {
                held++;
                continue;
            }
            spare -= size;
        }
        requestedBytes += size;
        available -= size;
        if (requestedBytes > MaxRequestedBytesPerTick)
            remaining = 0;
        texture->RequestedMips = wantedMips;
        static_cast<FTexture2DResource*>(texture->Resource)->BeginUpdateMipCount();
    }

    if (available <= DropMipLevelsLimit)
        FudgeFactorRateOfChange = FudgeFactorIncreaseRateOfChange;
    else if (available > HysteresisLimit)
        FudgeFactorRateOfChange = FudgeFactorDecreaseRateOfChange;
    else
        FudgeFactorRateOfChange = 0.f;

    NumRequestsInUpdatePhase += updating;
    NumRequestsInFinalizePhase += finalizing;
    NumRequestsInCancelationPhase += canceling;
    NumIntermediateTextures += intermediateCount;
    TotalIntermediateTexturesSize += intermediateSize;
    NumTexturesIncreasing += increasing;
    if (!GNextStreamableTexture && bUseMinRequestedLimit) {
        const FLOAT sinceLevelChange = static_cast<FLOAT>(appSeconds() - LastLevelChangeTime);
        if ((sinceLevelChange > MinTimeToGuaranteeMinMipCount && increasing == 0) || sinceLevelChange > MaxTimeToGuaranteeMinMipCount)
            bUseMinRequestedLimit = 0;
    }
}

// 82446150
void FStreamingManagerTexture::BlockTillAllRequestsFinished()
{
    WaitForRenderThread();
    for (FObjectIterator it(UTexture2D::StaticClass()); it; ++it)
        while (static_cast<UTexture2D*>(*it)->UpdateStreamingStatus())
            appSleep(0);
}

// 82446218: as many mips as the texels of the instance have pixels on the screen
INT FStreamingHandlerTextureStatic::GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>& views, FLOAT fudgeFactor, INT maxMips)
{
    INT wanted = INDEX_NONE;
    if (!views.Num())
        return wanted;
    for (INT i = 0; i < GWorld->Levels.Num(); i++) {
        const TArray<FStreamableTextureInstance>* const instances = GWorld->Levels(i)->TextureToInstancesMap.Find(texture);
        if (!instances)
            continue;
        for (INT j = 0; j < views.Num(); j++) {
            const FStreamingViewInfo& view = views(j);
            for (INT k = 0; k < instances->Num(); k++) {
                const FStreamableTextureInstance& instance = (*instances)(k);
                const FLOAT distanceSquared =
                    SizeSquared(instance.Center - view.ViewOrigin) * (fudgeFactor * fudgeFactor) - instance.Radius * instance.Radius;
                INT own = texture->Mips.Num();
                if (distanceSquared > 1.f) {
                    const FLOAT screenSize = instance.Radius / std::sqrt(distanceSquared) * view.ScreenSize * 2.f;
                    const INT pixels = static_cast<INT>(screenSize / (instance.Radius * 2.f) * instance.TexelFactor);
                    own = CeilLogTwo(static_cast<DWORD>(pixels)) + 1;
                }
                // port: a thing the baked visibility hides from here is not drawn, its textures' detail is not wanted. (only one that
                // would want more than those before it is looked up)
                if (own <= wanted || IsUnseenByBakedNodes(instance.Center, instance.Radius, view.ViewOrigin))
                    continue;
                wanted = own;
                if (wanted >= maxMips)
                    return wanted;
            }
        }
    }
    return wanted;
}
// 824464d8
INT FStreamingHandlerTextureLevelForced::GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>&, FLOAT, INT maxMips)
{
    for (INT i = 0; i < GWorld->Levels.Num(); i++)
        if (GWorld->Levels(i)->ForceStreamTextures.Find(texture))
            return maxMips;
    return INDEX_NONE;
}
#if defined(__vita__)
DOUBLE GetTextureAgeClock(); // UnGameViewportDraw.cpp
#else
static DOUBLE GetTextureAgeClock() { return GCurrentTime; }
#endif
// 82446478
INT FStreamingHandlerTextureLastRender::GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>&, FLOAT, INT maxMips)
{
    const FLOAT sinceRender = static_cast<FLOAT>(GetTextureAgeClock() - texture->Resource->LastRenderTime);
    if (sinceRender < 45.f)
        return maxMips;
    return sinceRender < 90.f ? maxMips - 1 : 0;
}
