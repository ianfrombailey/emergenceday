// the start of the object system.
#include "UnClass.h"
#include "UnConfig.h"
#include "PortCensus.h"

void AutoInitializeRegistrantsCore(INT& lookup); // 82410238

// 822ae648
void UObject::StaticInit()
{
    INT firstGCIndex = 0;
    INT poolSize = 0;
    GConfig->GetInt(TEXT("Core.System"), TEXT("MaxObjectsNotConsideredByGC"), firstGCIndex, GEngineIni);
    GConfig->GetInt(TEXT("Core.System"), TEXT("SizeOfPermanentObjectPool"), poolSize, GEngineIni);
    GObjFirstGCIndex = firstGCIndex;
    PermanentObjectPoolSize = poolSize;
    CENSUS_OWNER("pool of the objects that stay");
    PermanentObjectPool = static_cast<BYTE*>(appMalloc(poolSize));
    PermanentObjectPoolTail = PermanentObjectPool;
    if (GObjFirstGCIndex)
        GObjObjects.AddZeroed(GObjFirstGCIndex);
    memset(GObjHash, 0, sizeof(GObjHash));
    memset(GObjHashOuter, 0, sizeof(GObjHashOuter));

    INT lookup = 0;
    AutoInitializeRegistrantsCore(lookup);
    GObjInitialized = 1;
    ProcessRegistrants();

    void* memory = StaticAllocateObject(UPackage::StaticClass(), nullptr, FName(TEXT("Transient")), 0, nullptr, GError, nullptr, nullptr, nullptr);
    GObjTransientPkg = new (memory) UPackage;
    GObjTransientPkg->ObjectFlags |= RF_RootSet;
}

// 822ae808
void UObject::ProcessRegistrants()
{
    GObjRegisterCount++;
    TArray<UClass*> waiting;
    const auto collect = [&] {
        for (; GObjAutoRegister; GObjAutoRegister = GObjAutoRegister->NextAutoRegister)
            waiting.AddItem(GObjAutoRegister);
    };
    collect();
    for (INT i = 0; i < waiting.Num(); i++) {
        // a class may have come in as the super of an other one
        if (waiting(i)->Index == -1)
            waiting(i)->Register();
        collect();
    }
    GObjRegisterCount--;
}

// 822ae3b0
void UObject::GlobalSetProperty(const TCHAR* value, UClass* c, UProperty* property, INT offset, UBOOL notify)
{
    for (FObjectIterator it; it; ++it) {
        if (!it->IsA(c) || it->IsPendingKill())
            continue;
        const UBOOL tell = notify && !it->HasAnyFlags(RF_ClassDefaultObject);
        if (tell)
            it->PreEditChange(property);
        property->ImportText(value, reinterpret_cast<BYTE*>(*it) + offset, 1, *it, nullptr);
        if (tell)
            it->PostEditChange(property);
    }
    c->GetDefaultObject()->SaveConfig();
}

void UObject::StaticShutdownAfterError()
{
    static UBOOL done; // 82c0e8cc
    if (!GObjInitialized || done)
        return;
    done = 1;
    for (INT i = 0; i < GObjObjects.Num(); i++) {
        UObject* object = GObjObjects(i);
        if (object && !(object->ObjectFlags & RF_ErrorShutdown)) {
            object->ObjectFlags |= RF_ErrorShutdown;
            object->ShutdownAfterError();
        }
    }
}
