// what the engine asks of the classes of the game.
#include "WarfareGameClasses.h"

void AllowCloseNotify(APlayerController* player)
{
    if (AWarPC* const warPlayer = Cast<AWarPC>(player))
        warPlayer->bIgnoreCloseNotify = 0;
}
