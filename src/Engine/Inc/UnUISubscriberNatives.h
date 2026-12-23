// script natives of the data store interfaces, the same for every widget that has them
#pragma once

#include "UnScript.h"
#include "UnUIInterfaces.h"

#define SUBSCRIBER_REFRESH(cls)                                                                                        \
    void cls::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)                                                   \
    {                                                                                                                  \
        P_GET_INT_OPTX(bindingIndex, -1);                                                                              \
        P_FINISH;                                                                                                      \
        *static_cast<UBOOL*>(Result) = RefreshSubscriberValue(bindingIndex);                                           \
    }
#define SUBSCRIBER_BOUND(cls)                                                                                          \
    void cls::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)                                                       \
    {                                                                                                                  \
        P_GET_REF(TArray<UUIDataStore*>, boundDataStores, TArray<UUIDataStore*>());                                    \
        P_FINISH;                                                                                                      \
        GetBoundDataStores(*boundDataStores);                                                                          \
    }
#define SUBSCRIBER_BINDING(cls)                                                                                        \
    void cls::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)                                                      \
    {                                                                                                                  \
        P_GET_STR(markupText);                                                                                         \
        P_GET_INT_OPTX(bindingIndex, -1);                                                                              \
        P_FINISH;                                                                                                      \
        SetDataStoreBinding(markupText, bindingIndex);                                                                 \
    }                                                                                                                  \
    void cls::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)                                                      \
    {                                                                                                                  \
        P_GET_INT_OPTX(bindingIndex, -1);                                                                              \
        P_FINISH;                                                                                                      \
        *static_cast<FString*>(Result) = GetDataStoreBinding(bindingIndex);                                            \
    }                                                                                                                  \
    void cls::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)                                                     \
    {                                                                                                                  \
        P_FINISH;                                                                                                      \
        ClearBoundDataStores();                                                                                        \
    }
#define PUBLISHER_SAVE(cls)                                                                                            \
    void cls::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)                                                      \
    {                                                                                                                  \
        P_GET_REF(TArray<UUIDataStore*>, boundDataStores, TArray<UUIDataStore*>());                                    \
        P_GET_INT_OPTX(bindingIndex, -1);                                                                              \
        P_FINISH;                                                                                                      \
        *static_cast<UBOOL*>(Result) = SaveSubscriberValue(*boundDataStores, bindingIndex);                            \
    }
#define SUBSCRIBER_NATIVES(cls) SUBSCRIBER_BINDING(cls) SUBSCRIBER_REFRESH(cls) SUBSCRIBER_BOUND(cls)
#define PUBLISHER_NATIVES(cls) SUBSCRIBER_NATIVES(cls) PUBLISHER_SAVE(cls)
