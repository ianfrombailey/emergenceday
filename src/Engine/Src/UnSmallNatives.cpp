// short methods behind script natives: fonts, statistics, addresses of a game and kill messages.
#include "EngineNames.h"
#include "UnClass.h"
#include "UnNetwork.h"
#include "UnWorld.h"

// 82527448
FLOAT UFont::GetScalingFactor(FLOAT heightTest) { return 1.f; }
// 82527520: the resolution that comes closest
INT UMultiFont::GetResolutionTestTableIndex(FLOAT heightTest)
{
    INT best = 0;
    for (INT i = 1; i < ResolutionTestTable.Num(); i++)
        if (std::fabs(ResolutionTestTable(i) - heightTest) < std::fabs(ResolutionTestTable(best) - heightTest))
            best = i;
    return best;
}

// 82448e48
UBOOL UOnlineStats::GetViewId(FName viewName, INT& viewId)
{
    for (INT i = 0; i < ViewIdMappings.Num(); i++)
        if (ViewIdMappings(i).Name == viewName) {
            viewId = ViewIdMappings(i).Id;
            return 1;
        }
    return 0;
}
// 82448ea8
FName UOnlineStats::GetViewName(INT viewId)
{
    for (INT i = 0; i < ViewIdMappings.Num(); i++)
        if (ViewIdMappings(i).Id == viewId)
            return ViewIdMappings(i).Name;
    return FName();
}

// 822efd90
void UInteraction::Init() { ProcessDelegate(ENGINE_OnInitialize, &__OnInitialize__Delegate, nullptr); }

// 82379428
void AWorldInfo::SetStandbyCheatDetection(UBOOL bShouldEnable, FLOAT standbyTimeout)
{
    if (UNetDriver* const driver = GWorld->NetDriver) {
        driver->bIsStandbyCheckingEnabled = bShouldEnable;
        driver->JoinInProgressStandbyWaitTime = standbyTimeout;
    }
}
// 823793a8
void AWorldInfo::SeamlessTravel(const FString& URL)
{
    if (const UGameEngine* const engine = Cast<UGameEngine>(GEngine))
        StartSeamlessTravel(ParseURL(&engine->LastURL, *URL, TRAVEL_Relative));
}
// 8236a290
FString AWorldInfo::GetLocalURL() { return URLToString(GWorld->URL); }
// 8236a2d0
FString AWorldInfo::GetAddressURL() { return Printf(TEXT("%s:%i"), *GWorld->URL.Host, GWorld->URL.Port); }

// 82370c88
FString AGameInfo::GetNetworkNumber() { return GWorld->NetDriver ? GWorld->NetDriver->LowLevelGetNetworkNumber() : FString(TEXT("")); }
// 82370d48: puts the names in the place of %k and %o. a message without both gives an empty text.
FString AGameInfo::ParseKillMessage(const FString& killerName, const FString& victimName, const FString& deathMessage)
{
    FString message = deathMessage;
    FString result;
    const auto replace = [&](const TCHAR* mark, const FString& name) {
        const INT at = message.InStr(mark);
        if (at == -1)
            return;
        constexpr INT MarkLength = 2;
        result = message.Left(at) + name + message.Right(message.Len() - at - MarkLength);
        message = result;
    };
    replace(TEXT("%k"), killerName);
    replace(TEXT("%o"), victimName);
    return result;
}
