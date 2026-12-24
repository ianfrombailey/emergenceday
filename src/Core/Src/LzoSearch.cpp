// the slow search: prices every match and follows the cheapest way through each block
#include "LzoCompress.h"
#include "LzoFinder.h"
#include "LzoWriter.h"

#include <algorithm>
#include <vector>

namespace {

using namespace LzoFormat;

constexpr DWORD NoLimit = ~0u;
constexpr DWORD NoWay = ~0u;

enum EParse {
    Parse_Greedy,  // takes the longest match
    Parse_Lazy,    // unless the next one is longer
    Parse_Longest, // the cheaper of the longest match and a literal
    Parse_Best,    // the cheapest of all lengths
};

struct FParse {
    EParse Kind;
    DWORD TryBelow; // tries all lengths below this one
    DWORD TryLast;  // and this many below the longest
};

struct FLevel {
    DWORD Window;
    DWORD GoodLength;
    DWORD WholeLength;
    DWORD LazyLength;
    DWORD Chain; // of finders without a tree
    DWORD Parse;
};

// 82558bb8
const FLevel* GetLevel(DWORD level)
{
    static constexpr FLevel levels[] = {
        {0xffff, 8, 1, 1, 4, 0},
        {0xffff, 16, 1, 1, 8, 1},
        {0xffff, 32, 3, 1, 16, 2},
        {0x1ffff, 16, 4, 4, 16, 3},
        {0x1ffff, 32, 16, 8, 32, 3},
        {0x1ffff, 128, 16, 8, 128, 4},
        {0, 128, 32, 8, 256, 4},
        {0, 256, 128, 32, 2048, 4},
        {0, 1024, 1024, 32, 4096, 4},
        {0, 1024, 1024, 128, 8192, 7},
    };
    return level - 1 < 10 ? &levels[level - 1] : nullptr;
}

FParse GetParse(DWORD parse, DWORD minLength)
{
    switch (parse) {
    case 0: return {Parse_Greedy, minLength, 0};
    case 1: return {Parse_Lazy, minLength, 0};
    case 2: return {Parse_Longest, minLength, 0};
    case 3: return {Parse_Best, minLength + 1, 1};
    case 4: return {Parse_Best, minLength + 6, 4};
    case 5: return {Parse_Best, minLength + 32, 16};
    case 6: return {Parse_Best, minLength + 32, 32};
    default: return {Parse_Best, 0, 0};
    }
}

// a table a format can bring along to price its codes. the formats here have none.
struct LzoPriceTable {
    std::vector<BYTE> Prices;             // 0x00
    DWORD Size = 0;                       // 0x04
    BYTE (*PriceOf)(DWORD code) = nullptr; // 0x08
    bool bWanted = false;                 // 0x0c

    // 8255c678
    void Allocate()
    {
        if (bWanted && Size)
            Prices.resize(Size);
    }
    // 8255c700
    void Fill()
    {
        if (!PriceOf || Prices.empty()) {
            Size = 0;
            return;
        }
        for (DWORD code = 0; code < Size; code++)
            Prices[code] = PriceOf(code);
    }
};

// the extremes of the matches that were written
struct LzoMatchRange {
    // 825582e8
    void Add(DWORD distance, DWORD length)
    {
        if (!FirstDistance) {
            FirstDistance = Nearest = Farthest = distance;
            Shortest = Longest = length;
            return;
        }
        Longest = std::max(Longest, length);
        Shortest = std::min(Shortest, length);
        Farthest = std::max(Farthest, distance);
        Nearest = std::min(Nearest, distance);
    }

    DWORD Nearest = 0;       // 0x20
    DWORD Farthest = 0;      // 0x24
    DWORD Shortest = 0;      // 0x28
    DWORD Longest = 0;       // 0x2c
    DWORD FirstDistance = 0; // 0x38
};

class LzoSearch {
public:
    virtual ~LzoSearch() = default;

    INT Run(const BYTE* data, DWORD size, const LzoProgress* progress); // 825589b8

protected:
    static constexpr DWORD BlockSize = 10000;
    static constexpr DWORD ShortestData = 4;
    static constexpr DWORD Limited = 17;

    LzoSearch(BYTE* packed, DWORD window, DWORD states) : Writer(packed), Window(window), States(states) {}

    virtual void WriteStart() {}
    virtual void WriteLiterals(const BYTE* data, DWORD count) = 0;
    virtual void WriteMatch(DWORD distance, DWORD length) = 0;
    virtual void DropMatches(DWORD begin, DWORD end); // 82559fe8
    // in bits, with all that follows. length 0 is a literal, state is how many literals wait.
    virtual DWORD Price(DWORD at, DWORD length, DWORD state) const = 0;
    virtual DWORD LiteralPrice() const { return 9; } // 8255c8f8

    DWORD PriceFrom(DWORD at, DWORD state) const { return Ways[(at - Begin) * States + state].Price; }
    static DWORD RestBytes(DWORD rest) { return rest < 0x100 ? 0 : (rest - 1) / 255; }

    LzoWriter Writer;
    LzoFinder* Finder = nullptr;
    const BYTE* Data = nullptr;
    DWORD Begin = 0;
    const DWORD Window;
    const DWORD States;
    const DWORD MinLength = 2;
    DWORD Farthest[Limited] = {}; // the farthest distance that pays for each short length, 0: no limit
    bool RepeatsDistance = false; // the format has a short code for the distance of the match before
    DWORD LastDistance = NoLimit;
    DWORD Waiting = 0;            // literals that are not written
    LzoMatchRange Written;
    LzoPriceTable LiteralPrices, MatchPrices;

private:
    struct FWay {
        DWORD Price;
        DWORD Length; // of the match to take here, 0 for a literal
    };

    void Search(const FLevel& level, DWORD size);
    void SetLimits();
    bool TooFar(DWORD length, DWORD distance) const { return length <= LastLimited && distance >= FirstTooFar[length]; }
    DWORD Cut(DWORD end) const;
    void PriceAll(DWORD end);
    void PriceLongest(DWORD end);
    void WriteBest(DWORD end);
    void WriteLongest(DWORD end, bool lazy);
    void WritePiece(DWORD at, DWORD distance, DWORD length);
    DWORD PickDistance(DWORD at, DWORD length) const;

    DWORD LastLimited = 0;
    DWORD FirstTooFar[Limited] = {};
    DWORD WholeLength = 0;
    FParse Parse = {};
    std::vector<FWay> Ways; // for each place and state
};

// 82558bf0
void LzoSearch::SetLimits()
{
    LastLimited = MinLength;
    for (DWORD i = 0; i < Limited; i++) {
        FirstTooFar[i] = i < MinLength ? 0 : Farthest[i] ? Farthest[i] + 1 : NoLimit;
        if (i >= MinLength && Farthest[i])
            LastLimited = i;
    }
}

// 82559f70 is the end of it
INT LzoSearch::Run(const BYTE* data, DWORD size, const LzoProgress* progress)
{
    Data = data;
    for (LzoPriceTable* table : {&LiteralPrices, &MatchPrices}) {
        table->Allocate();
        table->Fill();
    }
    WriteStart();
    if (size < ShortestData)
        Waiting = size;
    else
        Search(*GetLevel(10), size);
    if (Waiting)
        WriteLiterals(data + size - Waiting, Waiting);
    Writer.End();
    if (progress && progress->Report)
        progress->Report(*progress, size, Writer.Size(), LzoProgress::Done);
    return Writer.Size();
}

// 82558c90, its first part is the constructor of LzoFinder and the middle is LzoFinder::Fill
void LzoSearch::Search(const FLevel& level, DWORD size)
{
    SetLimits();
    Parse = GetParse(level.Parse, MinLength);
    EParse kind = Parse.Kind;
    if (States > 1 || (kind == Parse_Longest && !LiteralPrice()))
        kind = Parse_Best; // the others know only one state

    LzoFinderSetup setup;
    setup.BlockSize = BlockSize;
    setup.Window = level.Window ? std::min(level.Window, Window) : Window;
    setup.MinLength = MinLength;
    setup.GoodLength = level.GoodLength;
    setup.WholeLength = level.WholeLength;
    WholeLength = level.WholeLength;
    LzoFinder finder(Data, size, setup);
    Finder = &finder;
    Ways.resize((std::min(BlockSize, size) + 1) * States);

    for (Begin = 0; Begin < size;) {
        finder.Fill(Begin);
        DWORD end = finder.End();
        if (kind > Parse_Lazy) {
            DropMatches(Begin, end);
            if (end != size)
                end = Cut(end);
            std::fill_n(Ways.begin() + (end - Begin) * States, States, FWay{0, 0});
            if (kind == Parse_Longest)
                PriceLongest(end);
            else
                PriceAll(end);
            WriteBest(end);
        } else
            WriteLongest(end, kind == Parse_Lazy);
        Begin = end;
    }
}

void LzoSearch::DropMatches(DWORD begin, DWORD end)
{
    for (DWORD at = begin; at < end; at++) {
        LzoMatches& found = Finder->At(at);
        if (found.Length && TooFar(found.Length, found.Distance[0]))
            found.Length = 0;
    }
}

// 8255aac0, 8255c900, 8255b9c8: the last literal that no match runs over, or else the last match of 2 bytes
DWORD LzoSearch::Cut(DWORD end) const
{
    DWORD literal = Begin, pair = Begin, reach = Begin;
    for (DWORD at = Begin; at < end; at++) {
        const DWORD length = Finder->At(at).Length;
        if (at == reach) {
            if (!length)
                literal = at;
            else if (length < 3)
                pair = at;
        }
        reach = std::max(reach, at + std::max(length, 1u));
    }
    return literal != Begin ? literal : pair != Begin ? pair : end;
}

// 8255a048, 8255a290: from the end of the block back to its begin
void LzoSearch::PriceAll(DWORD end)
{
    for (DWORD at = end; at-- > Begin;) {
        const DWORD longest = Finder->At(at).Length;
        // a very long match is only tried beside the shortest one
        const bool whole = longest >= WholeLength;
        const DWORD below = whole ? MinLength + 1 : Parse.TryBelow;
        const DWORD last = whole ? Parse.TryLast != 0 : Parse.TryLast;
        const DWORD jump = longest <= below + last ? below : longest - last;
        for (DWORD state = States; state-- > 0;) {
            FWay best = {States > 1 ? Price(at, 0, state) : PriceFrom(at + 1, 0) + LiteralPrice(), 0};
            for (DWORD length = MinLength; length <= longest; length++) {
                if (length == below)
                    length = jump;
                const DWORD price = Price(at, length, state);
                if (price <= best.Price)
                    best = {price, length};
            }
            Ways[(at - Begin) * States + state] = best;
        }
    }
}

// 8255a4a0
void LzoSearch::PriceLongest(DWORD end)
{
    for (DWORD at = end; at-- > Begin;) {
        const DWORD longest = Finder->At(at).Length;
        const FWay match = {Price(at, longest, 0), longest};
        const FWay literal = {PriceFrom(at + 1, 0) + LiteralPrice(), 0};
        Ways[at - Begin] = match.Price < literal.Price ? match : literal;
    }
}

// 8255a608
void LzoSearch::WriteBest(DWORD end)
{
    for (DWORD at = Begin; at < end;) {
        const DWORD length = Ways[(at - Begin) * States + std::min(Waiting, States - 1)].Length;
        if (length) {
            WritePiece(at, PickDistance(at, length), length);
            at += length;
        } else {
            Waiting++;
            at++;
        }
    }
}

// 8255a950
void LzoSearch::WriteLongest(DWORD end, bool lazy)
{
    for (DWORD at = Begin; at < end;) {
        const LzoMatches& found = Finder->At(at);
        const bool wait = lazy && found.Length < Finder->At(at + 1).Length;
        if (found.Length >= MinLength && !TooFar(found.Length, found.Distance[0]) && !wait) {
            WritePiece(at, found.Distance[0], found.Length);
            at += found.Length;
        } else {
            Waiting++;
            at++;
        }
    }
}

void LzoSearch::WritePiece(DWORD at, DWORD distance, DWORD length)
{
    if (Waiting)
        WriteLiterals(Data + at - Waiting, Waiting);
    Written.Add(distance, length);
    WriteMatch(distance, length);
    Waiting = 0;
    LastDistance = distance;
}

// the distance of the match before, when that has a short code and fits here too
DWORD LzoSearch::PickDistance(DWORD at, DWORD length) const
{
    const LzoMatches& found = Finder->At(at);
    const DWORD nearest = found.DistanceOf(length);
    if (!RepeatsDistance || (length <= LastLimited && FirstTooFar[length] <= LastDistance) || LastDistance == NoLimit)
        return nearest;
    if (nearest < LastDistance)
        for (DWORD i = 0; i < found.Index(length); i++)
            if (found.Distance[i] == LastDistance)
                return LastDistance;
    const BYTE* const here = Data + at;
    return length > 1 && std::equal(here, here + length, here - LastDistance) ? LastDistance : nearest;
}

// where the codes of a format end
struct FCodeLimits {
    DWORD Window;
    DWORD PairDistance;     // of a match of 2 bytes after 1 to 3 literals
    DWORD NearDistance;     // up to 8 bytes in 2
    DWORD MiddleDistance;
    DWORD FarDistance;
    DWORD LongRunDistance;  // of a match of 3 bytes in 2, after more than 3 literals
    DWORD VeryFarMinLength; // past FarDistance
    DWORD MiddleLength;     // the longest without more length bytes
    DWORD FarLength;
    DWORD VeryFarLength;    // 0: the format has no such code
};

// formats of whole bytes. the price of a literal depends on how many are before it.
class LzoByteSearch : public LzoSearch {
protected:
    static constexpr DWORD NearLength = 8;
    static constexpr DWORD LongRun = 4;

    LzoByteSearch(BYTE* packed, const FCodeLimits& limits) : LzoSearch(packed, limits.Window, LongRun + 1), Limits(limits) {}

    DWORD Price(DWORD at, DWORD length, DWORD state) const override;
    DWORD LiteralPrice() const override { return 0; }

    const FCodeLimits& Limits;
};

// 8255b758
DWORD LzoByteSearch::Price(DWORD at, DWORD length, DWORD state) const
{
    if (!length) // the fourth literal needs a byte for the count
        return PriceFrom(at + 1, std::min(state + 1, LongRun)) + (state == LongRun - 1 ? 16 : 8);
    const DWORD distance = Finder->At(at).DistanceOf(length);
    const DWORD rest = PriceFrom(at + length, 0);
    const auto bytes = [rest](DWORD count) { return rest + count * 8; };
    const auto withLength = [&](DWORD count, DWORD longest) {
        return bytes(length <= longest ? count : count + 1 + RestBytes(length - longest));
    };
    if (length < 2)
        return NoWay;
    if (length == 2)
        return state && state < LongRun && distance <= Limits.PairDistance ? bytes(2) : NoWay;
    if (length < Limits.VeryFarMinLength && distance > Limits.FarDistance)
        return NoWay;
    if ((length <= NearLength && distance <= Limits.NearDistance)
        || (length == 3 && state == LongRun && distance <= Limits.LongRunDistance))
        return bytes(2);
    if (distance <= Limits.MiddleDistance)
        return withLength(3, Limits.MiddleLength);
    if (Limits.VeryFarLength && (length > Limits.FarLength || distance > Limits.FarDistance))
        return withLength(4, Limits.VeryFarLength);
    return withLength(3, Limits.FarLength);
}

// 8255b2d0: the format that appUncompressMemory reads
class Lzo1xSearch : public LzoByteSearch {
public:
    explicit Lzo1xSearch(BYTE* packed) : LzoByteSearch(packed, Codes) {}

private:
    static constexpr FCodeLimits Codes = {FarDistance, 0x400, NearDistance, MiddleDistance, FarDistance, 0xc00, 0, 33, 9, 0};

    // 8255b0a8
    void WriteLiterals(const BYTE* data, DWORD count) override
    {
        AfterLongRun = count >= LongRun;
        if (!Writer.Size() && count < 0xef)
            Writer.FirstLiterals(data, count);
        else
            Writer.Literals(data, count);
    }

    // 8255adf0
    void WriteMatch(DWORD distance, DWORD length) override
    {
        if (length == 2)
            Writer.ShortMatch(distance);
        else if (length == 3 && AfterLongRun && Waiting && distance > NearDistance && distance <= Codes.LongRunDistance)
            Writer.ShortMatch(distance - NearDistance);
        else
            Writer.Match(distance, length);
    }

    // 8255b248: the first bytes have no literals before them that a pair could follow
    void DropMatches(DWORD begin, DWORD end) override
    {
        LzoSearch::DropMatches(begin, end);
        if (begin == 0)
            for (DWORD at = 0; at < std::min(end, 4u); at++)
                if (Finder->At(at).Length == 2)
                    Finder->At(at).Length = 0;
    }

    bool AfterLongRun = false;
};

// 8255b478: distances up to 0x104000, with their high bits first. the game does not use it.
class LzoWideSearch : public LzoByteSearch {
public:
    explicit LzoWideSearch(BYTE* packed) : LzoByteSearch(packed, Codes) {}

private:
    static constexpr FCodeLimits Codes = {0x104000, 0x400, NearDistance, MiddleDistance, FarDistance, 0xc00, 4, 29, 10, 18};

    // 8255bdf8: a short count of the first literals goes in here
    void WriteStart() override { Writer.Byte(0); }

    // 8255bc98
    void WriteLiterals(const BYTE* data, DWORD count) override
    {
        AfterLongRun = count >= LongRun;
        if (count < LongRun)
            Writer.AddTo(1, count);
        else
            Writer.LongLiterals(count);
        Writer.Copy(data, count);
    }

    // 8255b9e0
    void WriteMatch(DWORD distance, DWORD length) override
    {
        const auto end = [this](DWORD bits) {
            Writer.Byte(bits >> 6);
            Writer.Byte(bits << 2);
        };
        const auto inTwo = [this](DWORD code, DWORD bits) {
            Writer.Byte(code | bits >> 6);
            Writer.Byte(bits << 2);
        };
        if (length == 2)
            inTwo(0, distance - 1);
        else if (length <= NearLength && distance <= NearDistance)
            inTwo((length - 1) << 5, distance - 1);
        else if (length == 3 && AfterLongRun && Waiting && distance <= Codes.LongRunDistance)
            inTwo(0, distance - NearDistance - 1);
        else if (distance <= MiddleDistance) {
            if (length > Codes.MiddleLength)
                Writer.Long(0x24, length - Codes.MiddleLength);
            else
                Writer.Byte(0x24 + length - 2);
            end(distance - 1);
        } else if (length <= Codes.FarLength && distance <= FarDistance) {
            const DWORD bits = distance - MiddleDistance;
            Writer.Byte(0x10 + ((bits >> 11 & 8) | (length - 3)));
            end(bits);
        } else {
            const DWORD bits = distance - MiddleDistance - 1;
            const DWORD code = length > Codes.VeryFarLength ? 0 : length - 3;
            Writer.Byte(0x20 | (code & 3));
            Writer.Byte(bits >> 14 | (code << 4 & 0xc0));
            if (length > Codes.VeryFarLength)
                Writer.Rest(length - Codes.VeryFarLength);
            end(bits);
        }
    }

    bool AfterLongRun = false;
};

// 8255cd60: the start and the end are not told
void ReportToUser(const LzoProgress& progress, DWORD bytesRead, DWORD bytesWritten, INT state)
{
    if (progress.UserReport && state != LzoProgress::Start && state != LzoProgress::End)
        progress.UserReport(bytesRead, bytesWritten);
}

} // namespace

INT LzoCompressBest(BYTE* packed, const BYTE* data, INT size, void (*report)(DWORD bytesRead, DWORD bytesWritten))
{
    if (size >= 0x3fffffff)
        return 0;
    LzoProgress progress;
    progress.Report = ReportToUser;
    progress.UserReport = report;
    return Lzo1xSearch(packed).Run(data, size, &progress);
}
