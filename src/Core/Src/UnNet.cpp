// names objects for the other end of a connection.
#include "UnNet.h"

IMPLEMENT_CLASS(UPackageMap)

// only the reference is in the archive, this is for the collector
static FArchive& operator<<(FArchive& ar, FPackageInfo& info) { return ar << info.Parent; } // in 825686e0

void UPackageMap::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << List;
}
