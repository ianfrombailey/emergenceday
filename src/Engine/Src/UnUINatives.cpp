// script natives: they read their parameters and call the method.
#include "EngineClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 8226a5c0
void UUIComp_Event::execUnregisterInputEvents(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIState, inputEventOwner);
    P_GET_INT(playerIndex);
    P_FINISH;
    UnregisterInputEvents(inputEventOwner, playerIndex);
}

// 8226a4f0
void UUIComp_Event::execRegisterInputEvents(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIState, inputEventOwner);
    P_GET_INT(playerIndex);
    P_FINISH;
    RegisterInputEvents(inputEventOwner, playerIndex);
}

// 82268ed0
void UUIObject::execGetPositionExtent(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(face);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetPositionExtent(face);
}

// 82268c30
void UUIObject::execGetPositionExtents(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(minX);
    P_GET_FLOAT_REF(maxX);
    P_GET_FLOAT_REF(minY);
    P_GET_FLOAT_REF(maxY);
    P_GET_UBOOL_OPTX(rotated, 1);
    P_FINISH;
    GetPositionExtents(*minX, *maxX, *minY, *maxY, rotated);
}

// 82267e30
void UUIObject::execCanAcceptFocus(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanAcceptFocus(playerIndex);
}

// 822687d8
void UUIObject::execSetWidgetRotation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetWidgetRotation();
}

// 82268768
void UUIObject::execUpdateWidgetRotation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateWidgetRotation();
}

// 82268570
void UUIScreenObject::execGetBestPlayerIndex(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetBestPlayerIndex();
}

// 822684f0
void UUIScreenObject::execGetSupportedPlayerCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetSupportedPlayerCount();
}

// 82268318
void UUIScreenObject::execGetLastFocusedControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<class UUIObject**>(Result) = GetLastFocusedControl(bRecurse, playerIndex);
}

// 822680e8
void UUIScreenObject::execKillFocus(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScreenObject, sender);
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = KillFocus(sender, playerIndex);
}

// 82267fe8
void UUIScreenObject::execSetFocusToChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(class UUIObject*, childToFocus, {});
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetFocusToChild(childToFocus, playerIndex);
}

// 82267ef0
void UUIScreenObject::execSetFocus(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScreenObject, sender);
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetFocus(sender, playerIndex);
}

// 82267e30
void UUIScreenObject::execCanAcceptFocus(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanAcceptFocus(playerIndex);
}

// 82267d08
void UUIScreenObject::execNavigateFocus(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScreenObject, sender);
    P_GET_BYTE(direction);
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = NavigateFocus(sender, direction, playerIndex);
}

// 82267c10
void UUIScreenObject::execPrevControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScreenObject, sender);
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = PrevControl(sender, playerIndex);
}

// 82267b18
void UUIScreenObject::execNextControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScreenObject, sender);
    P_GET_OPTX(INT, playerIndex, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = NextControl(sender, playerIndex);
}

// 82267a30
void UUIScreenObject::execDeactivateState(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIState, stateToRemove);
    P_GET_INT(playerIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = DeactivateState(stateToRemove, playerIndex);
}

// 82267948
void UUIScreenObject::execActivateState(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIState, stateToActivate);
    P_GET_INT(playerIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ActivateState(stateToActivate, playerIndex);
}

// 82267890
void UUIScreenObject::execGetCurrentState(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(INT, playerIndex, -1);
    P_FINISH;
    *static_cast<class UUIState**>(Result) = GetCurrentState(playerIndex);
}

// 822676d0
void UUIScreenObject::execFindEventsOfClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, eventClassToFind);
    P_GET_REF(TArray<class UUIEvent*>, out_EventInstances, {});
    P_GET_OPTX(class UUIState*, limitScope, {});
    P_GET_UBOOL_OPTX(bExactClass, 0);
    P_FINISH;
    FindEventsOfClass(eventClassToFind, *out_EventInstances, limitScope, bExactClass);
}

// 822675e8
void UUIScreenObject::execGetViewportSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector2D, out_ViewportSize, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetViewportSize(*out_ViewportSize);
}

// 82267500
void UUIScreenObject::execGetViewportOrigin(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector2D, out_ViewportOrigin, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetViewportOrigin(*out_ViewportOrigin);
}

// 82267480
void UUIScreenObject::execRebuildNavigationLinks(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    RebuildNavigationLinks();
}

// 822c9a30
void UUIScreenObject::execRequestFormattingUpdate(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    RequestFormattingUpdate();
}

// 82267400
void UUIScreenObject::execGetObjectCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetObjectCount();
}

// 82267220
void UUIScreenObject::execContainsChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIObject, child);
    P_GET_UBOOL_OPTX(bRecurse, 1);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ContainsChild(child, bRecurse);
}

// 82267178
void UUIScreenObject::execFindChildIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(widgetName);
    P_FINISH;
    *static_cast<INT*>(Result) = FindChildIndex(widgetName);
}

// 82267078
void UUIScreenObject::execFindChildUsingID(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FWIDGET_ID, widgetID);
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_FINISH;
    *static_cast<class UUIObject**>(Result) = FindChildUsingID(widgetID, bRecurse);
}

// 82266f78
void UUIScreenObject::execFindChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(widgetName);
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_FINISH;
    *static_cast<class UUIObject**>(Result) = FindChild(widgetName, bRecurse);
}

// 82266ea0
void UUIScreenObject::execReplaceChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIObject, existingChild);
    P_GET_OBJECT(UUIObject, newChild);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReplaceChild(existingChild, newChild);
}

// 82266df8
void UUIScreenObject::execRemoveChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIObject, existingChild);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RemoveChild(existingChild);
}

// 82266ca8
void UUIScreenObject::execInsertChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIObject, newChild);
    P_GET_OPTX(INT, insertIndex, -1);
    P_GET_UBOOL_OPTX(bRenameExisting, 1);
    P_FINISH;
    *static_cast<INT*>(Result) = InsertChild(newChild, insertIndex, bRenameExisting);
}

// 82266bf0
void UUIScreenObject::execGetPlayerOwner(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(INT, playerIndex, -1);
    P_FINISH;
    *static_cast<class ULocalPlayer**>(Result) = GetPlayerOwner(playerIndex);
}

// 82266b70
void UUIScreenObject::execInitializePlayerTracking(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    InitializePlayerTracking();
}

// 822667b8
void UUIScreenObject::execRemovePlayerData(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(playerIndex);
    P_GET_OBJECT(ULocalPlayer, removedPlayer);
    P_FINISH;
    RemovePlayerData(playerIndex, removedPlayer);
}

// 82266a90
void UUIScreenObject::execCreatePlayerData(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(playerIndex);
    P_GET_OBJECT(ULocalPlayer, addedPlayer);
    P_FINISH;
    CreatePlayerData(playerIndex, addedPlayer);
}

// 8226a1c8
void UUIStyle::execGetStyleForStateByClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, stateClass);
    P_FINISH;
    *static_cast<class UUIStyle_Data**>(Result) = GetStyleForStateByClass(stateClass);
}

// 8226a120
void UUIStyle::execGetStyleForState(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIState, stateObject);
    P_FINISH;
    *static_cast<class UUIStyle_Data**>(Result) = GetStyleForState(stateObject);
}

// 8226b540
void UUIComp_DrawString::execRefreshValue(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    RefreshValue();
}

// 8226bbf0
void UUIComp_ListPresenter::execOnProcessInputEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FInputEventParameters, eventParms, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = OnProcessInputEvent(*eventParms);
}

// 822999a0
void UUIDataStore::execOnCommit(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    OnCommit();
}

// 8226eb68
void UUIDynamicDataProvider::execBindProviderInstance(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UObject, dataSourceInstance);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = BindProviderInstance(dataSourceInstance);
}

// 8226e810
void UUIDynamicFieldProvider::execClearFields(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bReinitializeRuntimeFields, 1);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ClearFields(bReinitializeRuntimeFields);
}

// 8226e758
void UUIDynamicFieldProvider::execFindFieldIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(fieldName);
    P_FINISH;
    *static_cast<INT*>(Result) = FindFieldIndex(fieldName);
}

// 8226e6a0
void UUIDynamicFieldProvider::execRemoveField(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(fieldName);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RemoveField(fieldName);
}

// 82273460
void UUIScrollbar::execSetNudgeSizePixels(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(nudgePixels);
    P_FINISH;
    SetNudgeSizePixels(nudgePixels);
}

// 822732c8
void UUIScrollbar::execSetMarkerPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(positionPercentage);
    P_FINISH;
    SetMarkerPosition(positionPercentage);
}

// 822730c8
void UUIScrollbar::execGetScrollZoneExtent(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetScrollZoneExtent();
}

// 8226e210
void UUISkin::execGetUISoundCue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(soundCueName);
    P_GET_REF(class USoundCue*, out_UISoundCue, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetUISoundCue(soundCueName, *out_UISoundCue);
}

// 8226dfe8
void UUISkin::execAddUISoundCue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(soundCueName);
    P_GET_OBJECT(USoundCue, soundToPlay);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AddUISoundCue(soundCueName, soundToPlay);
}

// 8226df40
void UUISkin::execGetCursorResource(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(cursorName);
    P_FINISH;
    *static_cast<class UUITexture**>(Result) = GetCursorResource(cursorName);
}

// 82276f10
void UUIAction_ShowDeviceSelectionUI::execWriteToVariables(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    WriteToVariables();
}

// 82268f78
void UUIObject::execSetDataStoreMarkup(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(newMarkup);
    P_FINISH;
    SetDataStoreMarkup(newMarkup);
}

// 822c9ab0
void UUIScreenObject::execGetWidgetPathName(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = GetWidgetPathName();
}

// 82269ed8
void UUIString::execGetValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bReturnProcessedText, 1);
    P_FINISH;
    *static_cast<FString*>(Result) = GetValue(bReturnProcessedText);
}

// 82269db8
void UUIString::execSetValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(inputString);
    P_GET_UBOOL(bIgnoreMarkup);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetValue(inputString, bIgnoreMarkup);
}

// 8226b430
void UUIComp_DrawString::execGetValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bReturnProcessedText, 1);
    P_FINISH;
    *static_cast<FString*>(Result) = GetValue(bReturnProcessedText);
}

// 8226b350
void UUIComp_DrawString::execSetValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(newText);
    P_FINISH;
    SetValue(newText);
}

// 82266ca8
void UUIScrollFrame::execInsertChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIObject, newChild);
    P_GET_OPTX(INT, insertIndex, -1);
    P_GET_UBOOL_OPTX(bRenameExisting, 1);
    P_FINISH;
    *static_cast<INT*>(Result) = InsertChild(newChild, insertIndex, bRenameExisting);
}
