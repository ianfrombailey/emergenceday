// what the widgets have in common: their images, their styles and their data store bindings.
#pragma once

#include "EngineNames.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"

// the data the style has for the state the widget is in
template <class T>
T* GetWidgetStyleData(UUIObject* widget, const UUIStyle* style)
{
    UUIState* const state = widget->GetCurrentState(-1);
    return state && style ? Cast<T>(style->GetStyleForState(state)) : nullptr;
}

inline UUITexture* CreateWidgetImage(UObject* owner)
{
    return static_cast<UUITexture*>(UObject::StaticConstructObject(UUITexture::StaticClass(), owner));
}

// makes the image when the widget has none, then shows the surface in it
inline void SetWidgetImage(UUIObject* widget, UUITexture*& image, USurface* surface, const FUIStyleReference& style)
{
    if (!image) {
        image = CreateWidgetImage(widget);
        if (UUIStyle_Image* data = GetWidgetStyleData<UUIStyle_Image>(widget, style.ResolvedStyle))
            image->ImageStyleData.InitializeStyle(data);
    }
    image->ImageTexture = surface;
}

// an image over the whole widget
inline FRenderParameters GetImageParameters(const UUIObject* widget, const FTextureCoordinates& coordinates)
{
    FRenderParameters parameters = {};
    parameters.DrawX = widget->RenderBounds[UIFACE_Left];
    parameters.DrawY = widget->RenderBounds[UIFACE_Top];
    parameters.DrawXL = widget->RenderBounds[UIFACE_Right] - widget->RenderBounds[UIFACE_Left];
    parameters.DrawYL = widget->RenderBounds[UIFACE_Bottom] - widget->RenderBounds[UIFACE_Top];
    parameters.Scaling.X = parameters.Scaling.Y = 1.f;
    parameters.TextAlignment[UIORIENT_Horizontal] = parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
    parameters.DrawCoords = coordinates;
    return parameters;
}

// the property a change in the editor started at, and the one that changed
UBOOL IsMemberChange(const FEditPropertyChain& chain, const TCHAR* member);
UBOOL IsPropertyNamed(const UProperty* property, const TCHAR* name);

template <class T>
FScriptInterface GetSubscriber(T* widget)
{
    return {widget, static_cast<IUIDataStoreSubscriber*>(widget)};
}

template <class T>
void SetBindingMarkup(T* widget, FUIDataStoreBinding& binding, const FString& markupText, INT bindingIndex)
{
    if (binding.MarkupString != markupText) {
        widget->Modify(0);
        binding.MarkupString = markupText;
    }
    widget->RefreshSubscriberValue(bindingIndex);
}

template <class T>
void DetachFromBoundDataStores(T* widget)
{
    TArray<UUIDataStore*> dataStores;
    widget->GetBoundDataStores(dataStores);
    for (INT i = 0; i < dataStores.Num(); i++)
        dataStores(i)->eventSubscriberDetached(GetSubscriber(widget));
}

template <class T>
void ClearBinding(T* widget, FUIDataStoreBinding& binding)
{
    if (binding.ResolvedDataStore) {
        binding.ResolvedDataStore->eventSubscriberDetached(GetSubscriber(widget));
        binding.ResolvedDataStore = nullptr;
    }
    DetachFromBoundDataStores(widget);
}

inline void AddBoundDataStore(const FUIDataStoreBinding& binding, TArray<UUIDataStore*>& boundDataStores)
{
    if (binding.ResolvedDataStore)
        boundDataStores.AddUniqueItem(binding.ResolvedDataStore);
}

UBOOL HasAutoSizing(const UUIComp_DrawString* text);
void PlayWidgetSound(FName soundCueName, INT playerIndex);
void ActivateWidgetEvent(UUIScreenObject* widget, UClass* eventClass, INT playerIndex, UObject* activator);
void CallValueChanged(UUIObject* widget, INT playerIndex, UClass* eventClass);
