// lines that follow values over the last frames, drawn over the game.
#pragma once

#include "UnMap.h"

class FCanvas;
class FOutputDevice;

class FStatChart {
public:
    static constexpr INT NumPoints = 256;

    struct FLine {
        UBOOL bHide;          // 0x00
        TArray<FLOAT> Points; // 0x04, a ring
        INT Next;             // 0x10
        FColor Color;         // 0x14
        FString Name;         // 0x18
        FLOAT Min;            // 0x24
        FLOAT Max;            // 0x28
        FLOAT Field2c;
        UBOOL bAutoScale;     // 0x30
    };

    void AddPoint(FLOAT value, const FString& name);     // 82548bb8
    void AddLine(const FString& name, FColor color);     // 82548a00
    void Reset();                                        // 82548b18
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar);     // 82548d20
    void Render(FCanvas* canvas) const;                  // 82548fe0

private:
    UBOOL IsShown(const FLine& line) const;

    UBOOL bVisible = 1;            // 0x00
    UBOOL bLockScale = 0;          // 0x04, all lines share one scale
    TMap<FString, INT> LineByName; // 0x08
    TArray<FLine> Lines;           // 0x1c
    FLOAT XSize = 250.f, YSize = 150.f; // 0x28
    FLOAT XPos = 100.f, YPos = 200.f; // 0x30, the lower left corner
    INT XRange = 100;              // 0x38, how many points fit on it
    UBOOL bHideKey = 0;            // 0x3c
    FLOAT ZeroHeight = 0.33f;      // 0x40, where zero is, as a share of the height
    BYTE BackgroundAlpha = 100;    // 0x44
    FString Filter;                // 0x48
};
extern FStatChart* GStatChart; // 82becbc0
