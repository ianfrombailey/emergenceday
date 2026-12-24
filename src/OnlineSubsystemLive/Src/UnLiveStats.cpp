// statistics and rankings of the players.
#include "UnLiveTasks.h"

static void FillSpec(FLiveStatsSpec& spec, const UOnlineStatsRead* read)
{
    spec.ViewId = read->ViewId;
    spec.NumColumns = read->ColumnIds.Num();
    for (INT i = 0; i < read->ColumnIds.Num(); i++)
        spec.ColumnIds[i] = static_cast<WORD>(read->ColumnIds(i));
}

static void SendStatsFailure(UOnlineSubsystemLive* live) { SendResult(live, live->__OnReadOnlineStatsComplete__Delegate, 0); }

// 824afdb8: kept from the console: a read that could not start stays the current one
UBOOL UOnlineSubsystemLive::ReadOnlineStats(TArray<FUniqueNetId>& players, UOnlineStatsRead* statsRead)
{
    if (CurrentStatsRead)
        return 0;
    CurrentStatsRead = statsRead;
    const INT count = players.Num();
    if (count < 1 || count > FLiveReadStatsTask::MAX_PLAYERS) {
        SendStatsFailure(this);
        return 0;
    }
    auto* const task = new FLiveReadStatsTask(&__OnReadOnlineStatsComplete__Delegate);
    FillSpec(task->Specs[0], statsRead);
    for (INT i = 0; i < count; i++)
        task->Players[i] = players(i);
    DWORD size = 0;
    DWORD error = XUserReadStats(0, count, task->Players, 1, task->Specs, &size, nullptr, nullptr);
    if (error == LIVE_InsufficientBuffer && size) {
        task->Results = new BYTE[size];
        error = XUserReadStats(0, count, task->Players, 1, task->Specs, &size, reinterpret_cast<FLiveStatsResults*>(task->Results), &task->Overlapped);
        return AddOrFail(this, task, error);
    }
    SendResult(this, __OnReadOnlineStatsComplete__Delegate, error == LIVE_Ok);
    delete task;
    return error == LIVE_Ok;
}

// 824b0080
UBOOL UOnlineSubsystemLive::ReadOnlineStatsForFriends(BYTE localUserNum, UOnlineStatsRead* statsRead)
{
    if (CurrentStatsRead || localUserNum >= MAX_LocalUsers)
        return 0;
    const TArray<FOnlineFriend>& friends = FriendsCache[localUserNum].Friends;
    TArray<FUniqueNetId> players;
    players.AddZeroed(friends.Num() + 1);
    XUserGetXUID(localUserNum, players(0));
    for (INT i = 0; i < friends.Num(); i++)
        players(i + 1) = friends(i).UniqueId;
    return ReadOnlineStats(players, statsRead);
}

static UBOOL StartRanking(UOnlineSubsystemLive* live, FLiveRankingTask* task, DWORD error, DWORD size)
{
    if (error == LIVE_Ok) {
        task->Results = new BYTE[size];
        error = XEnumerate(task->Enumerator, task->Results, size, nullptr, &task->Overlapped);
    }
    return AddOrFail(live, task, error);
}

// 824b01b0
UBOOL UOnlineSubsystemLive::ReadOnlineStatsByRank(UOnlineStatsRead* statsRead, INT startIndex, INT numToRead)
{
    if (CurrentStatsRead)
        return 0;
    CurrentStatsRead = statsRead;
    auto* const task = new FLiveRankingTask(&__OnReadOnlineStatsComplete__Delegate);
    FillSpec(task->Specs[0], statsRead);
    DWORD size = 0;
    const DWORD error = XUserCreateStatsEnumeratorByRank(0, startIndex, numToRead, 1, task->Specs, &size, &task->Enumerator);
    return StartRanking(this, task, error, size);
}

// 824b03e0
UBOOL UOnlineSubsystemLive::ReadOnlineStatsByRankAroundPlayer(BYTE localUserNum, UOnlineStatsRead* statsRead, INT numRows)
{
    if (CurrentStatsRead)
        return 0;
    CurrentStatsRead = statsRead;
    if (localUserNum >= MAX_LocalUsers) {
        SendStatsFailure(this);
        return 0;
    }
    FUniqueNetId player = {};
    XUserGetXUID(localUserNum, player);
    auto* const task = new FLiveRankingTask(&__OnReadOnlineStatsComplete__Delegate);
    FillSpec(task->Specs[0], statsRead);
    DWORD size = 0;
    const DWORD error = XUserCreateStatsEnumeratorByPlayer(0, player, numRows, 1, task->Specs, &size, &task->Enumerator);
    return StartRanking(this, task, error, size);
}

static const TCHAR* const NO_VALUE = TEXT("--"); // 82112854

// 824afad0
void UOnlineSubsystemLive::ParseStatsResults(const FLiveStatsResults* results)
{
    const FLiveStatsView& view = results->Views[0];
    CurrentStatsRead->TotalRowsInView = view.TotalRows;
    CurrentStatsRead->ViewId = view.ViewId;
    TArray<FOnlineStatsRow>& rows = CurrentStatsRead->Rows;
    rows.Empty();
    rows.AddZeroed(view.NumRows);
    for (DWORD i = 0; i < view.NumRows; i++) {
        const FLiveStatsRow& from = view.Rows[i];
        FOnlineStatsRow& to = rows(i);
        to.NickName = FromAnsi(from.Name);
        to.PlayerID = from.PlayerId;
        if (from.Rank)
            to.Rank.SetData(static_cast<INT>(from.Rank));
        else
            to.Rank.SetData(NO_VALUE);
        to.Columns.AddZeroed(from.NumColumns);
        for (DWORD j = 0; j < from.NumColumns; j++) {
            to.Columns(j).ColumnNo = from.Columns[j].Id;
            CopyFromLive(to.Columns(j).StatValue, from.Columns[j].Value);
            if (to.Columns(j).StatValue.Type == SDT_Empty)
                to.Columns(j).StatValue.SetData(NO_VALUE);
        }
    }
}

// 824b0768
void UOnlineSubsystemLive::FreeStats(UOnlineStatsRead* statsRead) { statsRead->Rows.Empty(); }

// 824b0660: a rating is always written as a long number
static void CopyStats(TArray<FLiveProperty>& to, const TArray<FSettingsProperty>& from, INT ratingId)
{
    to.AddZeroed(from.Num());
    for (INT i = 0; i < from.Num(); i++) {
        const FSettingsData& value = from(i).Data;
        to(i).Id = from(i).PropertyId;
        to(i).Value.Type = value.Type;
        switch (value.Type) {
        case SDT_Int32:
            if (from(i).PropertyId == ratingId) {
                to(i).Value.Type = SDT_Int64;
                to(i).Value.Int64 = static_cast<QWORD>(static_cast<s64>(value.GetInt()));
            } else {
                to(i).Value.Int = value.GetInt();
            }
            break;
        case SDT_Int64: memcpy(&to(i).Value.Int64, value.Get64Bits(), sizeof(QWORD)); break;
        case SDT_Double: to(i).Value.Double = value.GetDouble(); break;
        default: to(i).Value.Type = SDT_Empty; break;
        }
    }
}

// 824b0778
UBOOL UOnlineSubsystemLive::WriteOnlineStats(FUniqueNetId player, UOnlineStatsWrite* statsWrite)
{
    if (!GameSettings || !SessionInfo || !GetSession(this)->Handle || !statsWrite)
        return 0;
    auto* const task = new FLiveWriteStatsTask();
    CopyStats(task->Properties, statsWrite->Properties, statsWrite->RatingId);
    const TArray<INT>& views = GameSettings->bUsesArbitration ? statsWrite->ArbitratedViewIds : statsWrite->ViewIds;
    for (INT i = 0; i < views.Num(); i++)
        task->Views[i] = { static_cast<DWORD>(views(i)), static_cast<DWORD>(task->Properties.Num()), task->Properties.GetData() };
    const DWORD error = XSessionWriteStats(GetSession(this)->Handle, player, views.Num(), task->Views, &task->Overlapped);
    AddOrFail(this, task, error);
    return error == LIVE_Ok;
}

// 824b0940
UBOOL UOnlineSubsystemLive::FlushOnlineStats()
{
    if (!GameSettings || !SessionInfo || !GetSession(this)->Handle)
        return 0;
    auto* const task = new FLiveTask(&__OnFlushOnlineStatsComplete__Delegate, TEXT("XSessionFlushStats()"));
    return AddOrFail(this, task, XSessionFlushStats(GetSession(this)->Handle, &task->Overlapped));
}
