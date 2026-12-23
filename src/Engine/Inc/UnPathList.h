#pragma once

#include "UnNavigation.h"

// the nearest navigation points, sorted by distance
struct FSortedPathList {
    enum { MaxEntries = 32 };
    ANavigationPoint* Path[MaxEntries];
    INT Dist[MaxEntries];
    INT NumPoints = 0;

    // 8241f208: the farthest one drops out of a full list
    void AddPath(ANavigationPoint* nav, INT dist)
    {
        INT place = 0;
        while (place < NumPoints && Dist[place] < dist)
            place++;
        if (place >= MaxEntries)
            return;
        if (NumPoints < MaxEntries)
            NumPoints++;
        for (INT i = NumPoints - 1; i > place; i--) {
            Path[i] = Path[i - 1];
            Dist[i] = Dist[i - 1];
        }
        Path[place] = nav;
        Dist[place] = dist;
    }

    ANavigationPoint* FindStartAnchor(APawn* pawn) const; // 8241d390
    // the first one the pawn can reach the goal from. with bAnyVisible the nearest one that sees it will do
    ANavigationPoint* FindEndAnchor(APawn* pawn, AActor* goal, const FVector& endLocation, UBOOL bAnyVisible, UBOOL bOnlyCheckVisible) const; // 8241d548
};
