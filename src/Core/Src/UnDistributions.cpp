#include "CoreClasses.h"
#include "UnArchive.h"

// 8251d298, one function for both. older files have to be baked again.
void UDistributionFloat::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x134)
        bIsDirty = 1;
}

void UDistributionVector::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x134)
        bIsDirty = 1;
}
