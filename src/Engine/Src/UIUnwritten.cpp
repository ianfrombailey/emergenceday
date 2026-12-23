// functions the widgets call that are not written yet.
#include "UnUI.h"

void UUIComp_Event::InitializeEvents(UBOOL bIsGame) { NOT_DECOMPILED(0x822fac28); }
void UUIComp_Event::CleanupEventContainer() { NOT_DECOMPILED(0x822fbb90); }
UBOOL UUIState::ActivateState(UUIScreenObject* target, INT playerIndex) { NOT_DECOMPILED(0x822f72d0); }
UBOOL UUIState::DeactivateState(UUIScreenObject* target, INT playerIndex) { NOT_DECOMPILED(0x822f7470); }
UBOOL UUISceneClient::GetViewportOrigin(const UUIScene* scene, FVector2D& origin) { NOT_DECOMPILED(0x822f1cc8); }
UBOOL UUISceneClient::GetViewportSize(const UUIScene* scene, FVector2D& size) { NOT_DECOMPILED(0x822f2548); }
UBOOL UUIEvent::ConditionalActivateUIEvent(INT controllerIndex, UUIScreenObject* owner, UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices) { NOT_DECOMPILED(0x82339a40); }
void USequence::FindSeqObjectsByClass(UClass* c, TArray<USequenceObject*>& objects, UBOOL bRecurse) const { NOT_DECOMPILED(0x8234cee8); }
void AActor::PlaySound(USoundCue* cue, UBOOL bNotReplicated, UBOOL bNoRepToOwner, UBOOL bStopWhenOwnerDestroyed, const FVector* location) { NOT_DECOMPILED(0x8236ff40); }
void UUIObject::Initialize(UUIScene* scene, UUIObject* owner) { NOT_DECOMPILED(0x822d1868); }
void UUIObject::RebuildAutomaticNavigationLinks() { NOT_DECOMPILED(0x822d3458); }
UBOOL UUIObject::ContainsPoint(const FVector2D& point) { NOT_DECOMPILED(0x822d05c0); }
void UUIObject::ResolveStyles(UBOOL bClearExisting, UUIStyle* style) { NOT_DECOMPILED(0x822d23e0); }
void UUIObject::InitializeStyleSubscribers() { NOT_DECOMPILED(0x822d0518); }
void UUIScene::UpdateScene() { NOT_DECOMPILED(0x822cf2c8); }
void UUIScene::NotifyRemovedChild(UUIScreenObject* widgetOwner, UUIObject* oldChild) { NOT_DECOMPILED(0x822cf7c0); }
void UUIScene::Initialize(UUIScene* scene, UUIObject* owner) { NOT_DECOMPILED(0x822ce5f8); }
