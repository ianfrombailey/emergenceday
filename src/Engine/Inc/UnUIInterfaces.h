// the interfaces of the widgets and the data stores. a class that has one of them has it as a second base.
#pragma once

#include "CoreClasses.h"
#include "UnMap.h"

struct FUIListElementCellTemplate;
struct FUIProviderFieldValue;
struct FUIProviderScriptFieldValue;
class USequenceObject;
class UUIDataStore;
class UUIEvent;
class UUISkin;
class UUIState;

class IUIInterface {
public:
    // the object the interface belongs to
    virtual UObject* GetUObjectInterface() { NOT_DECOMPILED(0x828d0790); } // 0x00
};

// shows values of data stores
class IUIDataStoreSubscriber : public IUIInterface {
public:
    virtual void SetDataStoreBinding(const FString& markupText, INT bindingIndex = -1) { NOT_DECOMPILED(0x828d0790); } // 0x04
    virtual FString GetDataStoreBinding(INT bindingIndex = -1) const { NOT_DECOMPILED(0x828d0790); }                   // 0x08
    virtual UBOOL RefreshSubscriberValue(INT bindingIndex = -1) { NOT_DECOMPILED(0x828d0790); }                        // 0x0c
    virtual void GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { NOT_DECOMPILED(0x828d0790); }            // 0x10
    virtual void ClearBoundDataStores() { NOT_DECOMPILED(0x828d0790); }                                                // 0x14
};

// writes values back to data stores
class IUIDataStorePublisher : public IUIDataStoreSubscriber {
public:
    virtual UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex = -1) { NOT_DECOMPILED(0x828d0790); } // 0x18
};

// has the values of one element of a list
class IUIListElementCellProvider : public IUIInterface {
public:
    virtual void GetElementCellTags(TArray<FName>& cellTags) { NOT_DECOMPILED(0x828d0790); } // 0x04
    virtual UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) { NOT_DECOMPILED(0x828d0790); }                          // 0x08
    virtual UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex = -1) { NOT_DECOMPILED(0x828d0790); } // 0x0c
};

// has the elements of lists
class IUIListElementProvider : public IUIInterface {
public:
    virtual TArray<FName> GetElementProviderTags() { NOT_DECOMPILED(0x828d0790); }                                               // 0x04
    virtual INT GetElementCount(FName fieldName) { NOT_DECOMPILED(0x828d0790); }                                                 // 0x08
    virtual UBOOL GetListElements(FName fieldName, TArray<INT>& elements) { NOT_DECOMPILED(0x828d0790); }                        // 0x0c
    virtual UBOOL IsElementEnabled(FName fieldName, INT collectionIndex) { return 1; }                                           // 0x10, 823e2388
    virtual FScriptInterface GetElementCellSchemaProvider(FName fieldName) { NOT_DECOMPILED(0x828d0790); }            // 0x14
    virtual FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) { NOT_DECOMPILED(0x828d0790); } // 0x18
};

// holds the events of a widget or a state
class IUIEventContainer : public IUIInterface {
public:
    virtual void GetUIEvents(TArray<UUIEvent*>& events, UClass* limitClass = nullptr) { NOT_DECOMPILED(0x828d0790); } // 0x04
    virtual UBOOL AddSequenceObject(USequenceObject* object, UBOOL bRecurse = 0) { NOT_DECOMPILED(0x828d0790); }     // 0x08
    virtual void RemoveSequenceObject(USequenceObject* object) { NOT_DECOMPILED(0x828d0790); }                       // 0x0c
    virtual void RemoveSequenceObjects(const TArray<USequenceObject*>& objects) { NOT_DECOMPILED(0x828d0790); }      // 0x10
};

// draws with a style of its own
class IUIStyleResolver : public IUIInterface {
public:
    virtual UBOOL NotifyResolveStyle(UUISkin* activeSkin, UBOOL bClearExisting, UUIState* state = nullptr, FName styleProperty = NAME_None) { NOT_DECOMPILED(0x828d0790); } // 0x04
};

// draws text
class IUIStringRenderer : public IUIInterface {
public:
    virtual void SetTextAlignment(BYTE horizontal, BYTE vertical) { NOT_DECOMPILED(0x828d0790); } // 0x04
};
