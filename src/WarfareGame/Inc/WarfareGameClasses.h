// script structs and native classes of WarfareGame. written by tools/gen_classes.py, do not edit.
#pragma once

#include "OnlineSubsystemLiveClasses.h"

class AActor;
class ABattleStatusMonitor;
class AController;
class ACoverGroup;
class ACoverLink;
class ACoverLink_Dynamic;
class ACoverLink_Stationary;
class ACoverSlotMarker;
class ACoverSlotMarker_Dynamic;
class ADummyWeaponFireActor;
class AEmit_CameraBlood;
class AEmitter;
class AFileLog;
class AGUDManager;
class AHammerOfDawnBeamManagerBase;
class AHeadTrackTarget;
class AInterpActor;
class AInterpActor_Pushable;
class AJumpPoint;
class AKryllFlockBase;
class AKryllRepulsor;
class AKryllRepulsorCone;
class ANavigationPoint;
class APawn;
class APawn_COGDom;
class APawn_COGGear;
class APawn_COGMarcus;
class APawn_GeistCorpser;
class APawn_GeistReaver;
class APawn_GeistWretch;
class APawn_Infantry;
class APlayerReplicationInfo;
class AProj_Grenade;
class ARemoteSpeaker_COGAnya;
class ARemoteSpeaker_Generic;
class ARoute;
class ASVehicle;
class ASpawnedWarEmitter;
class AStaticMeshActor;
class ATrigger;
class ATrigger_LadderInteraction;
class ATrigger_WheelInteraction;
class ATurret;
class AVehicle;
class AWalkVolume;
class AWarAI_Berzerker;
class AWarAI_Corpser;
class AWarAI_Corpser_Encroacher;
class AWarAI_Drone;
class AWarAI_Wretch;
class AWarAirPathNode;
class AWarCheckpoint;
class AWarCheckpointManager;
class AWarCountdownObj;
class AWarCrimsonOmenPickupFactory;
class AWarDestructibleObject;
class AWarDroppedPickup;
class AWarEmitter;
class AWarGRI;
class AWarGame;
class AWarGameSP;
class AWarHUD;
class AWarPC;
class AWarPRI;
class AWarPawn;
class AWarPickupFactory;
class AWarPlayerCamera;
class AWarPointOfInterest;
class AWarProjectile;
class AWarRemoteSpeaker;
class AWarScout;
class AWarSpawner;
class AWarSpawner_EmergenceHole;
class AWarSpectatorPoint;
class AWarSquadFormation;
class AWarTeamInfo;
class AWarTurret;
class AWarVehicle;
class AWarVehicleBase;
class AWarVehicleWeapon;
class AWarWallPathNode;
class AWarWeapon;
class AWarWeaponPawn;
class AWarWeaponPickupFactory;
class AWeapon;
class AWorldInfo;
class UActorChannel;
class UActorFactory;
class UActorFactoryPushable;
class UAnimNodeAimOffset;
class UAnimNodeBlendBase;
class UAnimNodeSequence;
class UAnimNodeSynch;
class UAnimSet;
class UAudioComponent;
class UClass;
class UCylinderComponent;
class UDecalComponent;
class UDecalMaterial;
class UDrawConeComponent;
class UDrawSphereComponent;
class UEmergenceHoleRenderingComponent;
class UFaceFXAnimSet;
class UFont;
class UForceFeedbackWaveform;
class UGUDData;
class ULightEnvironmentComponent;
class ULocalPlayer;
class UMaterial;
class UMaterialInstance;
class UMaterialInstanceConstant;
class UMeshComponent;
class UMorphNodeWeight;
class UObject;
class UOnlineProfileSettings;
class UPackageMap;
class UParticleSystem;
class UParticleSystemComponent;
class UPhysicalMaterial;
class UPhysicsAsset;
class UPointLightComponent;
class UPrimitiveComponent;
class USeqAct_AIAssignRoute;
class USeqAct_AIFactory;
class USeqAct_AIMove;
class USeqAct_AISetTetherDist;
class USeqAct_AIShootAtTarget;
class USeqAct_AddObjective;
class USeqAct_ChapterComplete;
class USeqAct_ClearObjectives;
class USeqAct_CompleteObjective;
class USeqAct_CompleteWave;
class USeqAct_ControlBackupLoadingMovie;
class USeqAct_ControlGearsMovie;
class USeqAct_DisplayPathChoice;
class USeqAct_DummyWeaponFire;
class USeqAct_FailObjective;
class USeqAct_GetPlayerTeam;
class USeqAct_GetTeammate;
class USeqAct_KillPlayers;
class USeqAct_ModifyDifficulty;
class USeqAct_NotifyCoopSplit;
class USeqAct_PlayCinematic;
class USeqAct_PrecacheResources;
class USeqAct_RainCloudTurnOnOff;
class USeqAct_RainDropsGroundTurnOnOff;
class USeqAct_RainDropsSelfTurnOnOff;
class USeqAct_SetGUDSFrequency;
class USeqAct_Speak;
class USeqAct_StreamByURL;
class USeqAct_ToggleCountdown;
class USeqAct_ToggleHammerOfDawn;
class USeqAct_TravelMap;
class USeqAct_TriggerGUDSEvent;
class USeqAct_Tutorial;
class USeqAct_TutorialManual;
class USeqAct_VinceTag;
class USeqAct_WaitForGearsMovieComplete;
class USeqAct_WarCheckPoint;
class USeqAct_WarChoosePath;
class USeqAct_WarUseCommLink;
class USeqCond_GetDifficulty;
class USeqCond_HasCOGTag;
class USeqCond_HasInventory;
class USeqCond_IsCoop;
class USeqCond_IsInKryllFlock;
class USeqCond_IsStunned;
class USeqCond_PawnType;
class USeqEvent_ReaverGunnerDied;
class USeqEvt_CheckpointActivated;
class USeqEvt_CoopTouch;
class USeqEvt_EnteredRevivalState;
class USeqEvt_Input;
class USeqEvt_Interaction;
class USeqEvt_WDODamageModApplied;
class USeqVar_Anya;
class USeqVar_Dom;
class USeqVar_GenericRemoteSpeaker;
class USeqVar_Marcus;
class USeqVar_WarCheckpoint;
class USequenceEvent;
class USettings;
class USkelControlBase;
class USkelControlLimb;
class USkelControlLookAt;
class USkelControlSingleBone;
class USkeletalMesh;
class USkeletalMeshComponent;
class USoundCue;
class UStaticMesh;
class UStaticMeshComponent;
class USurface;
class UTexture;
class UTexture2D;
class UUIAction_ActEnabled;
class UUIAction_AddMapToCycle;
class UUIAction_AllowedToCheckpoint;
class UUIAction_AreWeaponsSwapped;
class UUIAction_CheckDeviceSpace;
class UUIAction_CheckPermission;
class UUIAction_CheckStorageDevice;
class UUIAction_CycleLeaderboardType;
class UUIAction_DisplayMessageBox;
class UUIAction_EnableOnFocus;
class UUIAction_FilterPlayerIndex;
class UUIAction_FlashButton;
class UUIAction_GetCharacterImage;
class UUIAction_GetFirstMap;
class UUIAction_GetLoginStatus;
class UUIAction_GetNextValue;
class UUIAction_GetOptionIndex;
class UUIAction_GoToHostMenu;
class UUIAction_IsActuallyCoop;
class UUIAction_IsInsaneUnlocked;
class UUIAction_LoadSaveGame;
class UUIAction_LoadSettings;
class UUIAction_MoveCycleMap;
class UUIAction_PlayTestSound;
class UUIAction_RefreshSaveGames;
class UUIAction_RemoveMapFromCycle;
class UUIAction_ResetToDefault;
class UUIAction_SaveCheckpoint;
class UUIAction_SaveGameExists;
class UUIAction_SaveSettings;
class UUIAction_SelectLeaderboardItem;
class UUIAction_SelectNextMatchResult;
class UUIAction_ServerTravel;
class UUIAction_SetAct;
class UUIAction_SetButtonBar;
class UUIAction_SetConnectionTypes;
class UUIAction_SetCustomized;
class UUIAction_SetDescription;
class UUIAction_SetDifficultyProperty;
class UUIAction_SetFriendlyFire;
class UUIAction_SetPauseTitles;
class UUIAction_SetQuickmatchLabels;
class UUIAction_SetStatDetailLabels;
class UUIAction_SetWarPCControllerId;
class UUIAction_ShowCoopGamerCard;
class UUIAction_ShowLeaderboardGamerCard;
class UUIAction_StreamMap;
class UUIAction_ToggleAutoDedicated;
class UUIAction_ToggleVersusMapEnable;
class UUIAction_TransferMapCycle;
class UUIAction_TransferVersusMap;
class UUIAction_UpdateContentButton;
class UUIAction_UpdatePlayers;
class UUIAction_UpdateUnlockedChapters;
class UUIAction_VersusSettingsTransfer;
class UUIAction_WarJoinOnlineGame;
class UUIAction_WarfareCreateOnlineGame;
class UUICond_CompareInt;
class UUIDataProvider;
class UUIDataProvider_Settings;
class UUIDataProvider_VersusCharacters;
class UUIDataProvider_WarCoopSearchResult;
class UUIDataProvider_WarGameSaves;
class UUIDataProvider_WarTDMSearchResult;
class UUIDataProvider_WarfareMaps;
class UUIDataProvider_WarfareResource;
class UUIDataProvider_WarfareSearchResult;
class UUIDataProvider_WarfareVersusMaps;
class UUIDataStore;
class UUIDataStore_Warfare;
class UUIDataStore_WarfareGameResource;
class UUIEvent_LoginChanged;
class UUIEvent_MatchSearchComplete;
class UUIEvent_OptionChanged;
class UUIFadeImage;
class UUIHackyAutosizeContainer;
class UUIImage;
class UUILabel;
class UUIObject;
class UUIOptionButton;
class UUIPlayerObjectives;
class UUIPulseLabel;
class UUIScene;
class UUIScene_AttractLauncher;
class UUIScene_BaseHudScene;
class UUIScene_CheckDevice;
class UUIScene_Confirmation;
class UUIScene_CoopLobby;
class UUIScene_Credits;
class UUIScene_MPRoot;
class UUIScene_PathChoice;
class UUIStyle;
class UUITextSlider;
class UUITexture;
class UUIWarLabelButton;
class UUIWarSafeRegionPanel;
class UUIWarfareBorder;
class UVince;
class UVinceEvents;
class UWarAnimNotify_ToggleSkelControl;
class UWarAnim_AimOffset;
class UWarAnim_BaseBlendNode;
class UWarAnim_BlendAnimsByAim;
class UWarAnim_BlendAnimsByDirection;
class UWarAnim_BlendByBlindUpStance;
class UWarAnim_BlendByCoverDirection;
class UWarAnim_BlendByCoverType;
class UWarAnim_BlendBySpeed;
class UWarAnim_BlendBySpeedDirection;
class UWarAnim_BlendByTargetingMode;
class UWarAnim_BlendByTransition;
class UWarAnim_BlendByWeaponFire;
class UWarAnim_BlendByWeaponType;
class UWarAnim_BlendList;
class UWarAnim_BlendPerBone;
class UWarAnim_Corpser_BlendClaw;
class UWarAnim_CoverBlend;
class UWarAnim_DirectionalMove2Idle;
class UWarAnim_Mirror_Master;
class UWarAnim_Mirror_TransitionBlend;
class UWarAnim_MovementNode;
class UWarAnim_ReverseByDirection;
class UWarAnim_Slot;
class UWarAnim_TurnInPlace;
class UWarAnim_TurnInPlace_Player;
class UWarAnim_TurnInPlace_Rotator;
class UWarAnim_UpperBodyIKHack;
class UWarAnim_Wretch_BaseBlendNode;
class UWarAnim_Wretch_JumpAttack;
class UWarCamMod_CameraBone;
class UWarCamMod_ScreenShake;
class UWarCam_Cover;
class UWarCam_CoverTargeting;
class UWarCam_Turret;
class UWarCam_TurretTargeting;
class UWarCam_Vehicle;
class UWarCam_VehicleTurret;
class UWarCam_VehicleTurretTargeting;
class UWarCameraMode;
class UWarCameraModifier;
class UWarCheatManager;
class UWarCoopGameSearch_DataStore;
class UWarCoopGameSettings;
class UWarDamageType;
class UWarGameSettings;
class UWarLeaderboardWriteBase;
class UWarLeaderboard_Settings;
class UWarLeaderboards_DataStore;
class UWarProfileSettings;
class UWarSkelCtrl_CorpserIK;
class UWarSkelCtrl_Recoil;
class UWarSkelCtrl_Trail;
class UWarSkelCtrl_TurretConstrained;
class UWarSoundGroup;
class UWarSpecialMove;
class UWarSpecialMove_BaseVariableFall;
class UWarSpecialMove_Berzerker_Charge;
class UWarSpecialMove_Berzerker_Smash;
class UWarSpecialMove_ChainsawVictim;
class UWarSpecialMove_DeathAnim;
class UWarSpecialMove_MantleOverGears;
class UWarSpecialMove_MantleOverLocust;
class UWarSpecialMove_MidLvlJumpOver;
class UWarSpecialMove_PushButton;
class UWarSpecialMove_PushObject;
class UWarSpecialMove_RoadieRun;
class UWarSpecialMove_Run2Cover;
class UWarSpecialMove_SpecialMeleeAttack_Victim;
class UWarSpecialMove_StdLvlSwatTurn;
class UWarSpecialMove_Valve;
class UWarSpecialMove_ValveGrab;
class UWarTDMGameSearch;
class UWarTDMSearch_DataStore;
class UWarTDMSettings;
class UWarTypes;
class UWarUIInteraction;
class UWarVehicleSimCar;

struct FShakeParams
{
    BYTE X;
    BYTE Y;
    BYTE Z;
    BYTE Padding;
};

struct FScreenShakeStruct
{
    FLOAT TimeToGo;
    FLOAT TimeDuration;
    FVector RotAmplitude;
    FVector RotFrequency;
    FVector RotSinOffset;
    FShakeParams RotParam;
    FVector LocAmplitude;
    FVector LocFrequency;
    FVector LocSinOffset;
    FShakeParams LocParam;
    FLOAT FOVAmplitude;
    FLOAT FOVFrequency;
    FLOAT FOVSinOffset;
    BYTE FOVParam;
    FName ShakeName;
    BITFIELD bOverrideTargetingDampening : 1;
    FLOAT TargetingDampening;

    FScreenShakeStruct() = default;
    FScreenShakeStruct(ENoInit) : ShakeName(NoInit) {}
};

struct FBattleStatusStruct
{
    TArray<class AWarPawn*> KnownEnemies;
    FVector ToEnemyCentroid;
    BITFIELD bSpawnerIsActive : 1;
    TArray<class USeqAct_AIFactory*> AIFactories;

    FBattleStatusStruct() = default;
    FBattleStatusStruct(ENoInit) : KnownEnemies(NoInit), AIFactories(NoInit) {}
};

struct FRecentEnemyNotice
{
    class AWarPawn* Enemy;
    TArray<class AWarPawn*> WhoNoticed;

    FRecentEnemyNotice() = default;
    FRecentEnemyNotice(ENoInit) : WhoNoticed(NoInit) {}
};

struct FGUDLine
{
    FString Text;
    class USoundCue* Audio;
    BYTE Addressee;

    FGUDLine() = default;
    FGUDLine(ENoInit) : Text(NoInit) {}
};

struct FGUDAction
{
    TArray<INT> CombatLineIndices;
    TArray<INT> LineIndices;

    FGUDAction() = default;
    FGUDAction(ENoInit) : CombatLineIndices(NoInit), LineIndices(NoInit) {}
};

struct FGUDEventProperties
{
    FLOAT ChanceToPlay;
    FLOAT ChanceToPlayMP;
    FLOAT MinTimeBetweenSec;
    FLOAT TimeLastPlayed;
    BYTE InstigatorActionID;
    BYTE RecipientActionID;
    BYTE TeammateWitnessActionID;
    BYTE EnemyWitnessActionID;
    BYTE InstigatorResponseEvent;
    BYTE RecipientResponseEvent;
    BYTE TeammateWitnessResponseEvent;
    BYTE EnemyWitnessResponseEvent;
    FLOAT ObserverDelay;
    TArray<BYTE> LinkedEvents;
    INT MPBroadcastFilter;

    FGUDEventProperties() = default;
    FGUDEventProperties(ENoInit) : LinkedEvents(NoInit) {}
};

struct FGUDEvent
{
    class AWarPawn* Instigator;
    class AWarPawn* Recipient;
    BYTE Id;
    FLOAT DelayTimeRemainingSec;
};

struct FLocDmgStruct
{
    TArray<FName> BoneNameArray;
    FName BodyPartName;
    FLOAT fDamageMultiplier;

    FLocDmgStruct() = default;
    FLocDmgStruct(ENoInit) : BoneNameArray(NoInit), BodyPartName(NoInit) {}
};

struct FPhysicsImpactRBRemap
{
    FName RB_FromName;
    FName RB_ToName;

    FPhysicsImpactRBRemap() = default;
    FPhysicsImpactRBRemap(ENoInit) : RB_FromName(NoInit), RB_ToName(NoInit) {}
};

struct FDeadRagdollLimitScale
{
    FName RB_ConstraintName;
    FLOAT Swing1Scale;
    FLOAT Swing2Scale;
    FLOAT TwistScale;

    FDeadRagdollLimitScale() = default;
    FDeadRagdollLimitScale(ENoInit) : RB_ConstraintName(NoInit) {}
};

struct FSAttachSlot
{
    FName SocketName;
    class UClass* WeaponClass;
    class UStaticMeshComponent* StaticMesh;
    class USkeletalMeshComponent* SkeletalMesh;

    FSAttachSlot() = default;
    FSAttachSlot(ENoInit) : SocketName(NoInit) {}
};

struct FCustomCameraAnimPropertiesStruct
{
    BITFIELD bSingleRayPenetrationOnly : 1;
    BITFIELD bApplyFullMotion : 1;
};

struct FBodyStance
{
    TArray<FName> AnimName;

    FBodyStance() = default;
    FBodyStance(ENoInit) : AnimName(NoInit) {}
};

struct FAimAttractor
{
    FLOAT OuterRadius;
    FLOAT InnerRadius;
    FName BoneName;

    FAimAttractor() = default;
    FAimAttractor(ENoInit) : BoneName(NoInit) {}
};

struct FDelayedSpeakLineParamStruct
{
    class AActor* Addressee;
    class USoundCue* Audio;
    FString DebugText;
    BITFIELD bNoHeadTrack : 1;
    BITFIELD : 0;
    BYTE BroadcastFilter;
    BITFIELD : 0;
    BITFIELD bSuppressSubtitle : 1;
    BITFIELD : 0;
    BYTE Priority;
    FLOAT DelayTime;

    FDelayedSpeakLineParamStruct() = default;
    FDelayedSpeakLineParamStruct(ENoInit) : DebugText(NoInit) {}
};

struct FTakeHitInfo
{
    FVector HitLocation;
    FVector Momentum;
    class UClass* DamageType;
    class APawn* InstigatedBy;
    FName HitBone;
    class UPhysicalMaterial* PhysicalMaterial;
    FLOAT HitTime;

    FTakeHitInfo() = default;
    FTakeHitInfo(ENoInit) : HitBone(NoInit) {}
};

struct FLegAttack
{
    BYTE AttackCount;
    FVector IKLocation;
    FVector Direction;
    class AActor* TargetActor;
};

struct FLegIKInfo
{
    BITFIELD bIsAttacking : 1;
    FName WorldIKName;
    class USkelControlLimb* WorldIKCtrl;
    FName BoneIKName;
    class USkelControlLimb* BoneIKCtrl;
    FName SlotName;
    class UWarAnim_Slot* SlotNode;

    FLegIKInfo() = default;
    FLegIKInfo(ENoInit) : WorldIKName(NoInit), BoneIKName(NoInit), SlotName(NoInit) {}
};

struct FLegAttackDelay
{
    INT LegIdx;
    FLOAT delay;
    FVector Offset;
    FLOAT TelegraphTime;
    FLOAT StayInGroundTime;
    FLOAT RetractHoldTime;
    FLOAT AttackTime;
    FVector StabLocation;
    class AActor* StabActor;
};

struct FLegAttackPattern
{
    TArray<FLegAttackDelay> Legs;

    FLegAttackPattern() = default;
    FLegAttackPattern(ENoInit) : Legs(NoInit) {}
};

struct FCorpserStageInfo
{
    FVector2D TimeBetweenAttacks;
    FIntPoint NumStompRocks;
    FLOAT TelegraphScale;
    FLOAT StuckScale;
    FLOAT RetractScale;
    FLOAT BodyHitReactionHoldTime;
};

struct FAttackZoneInfo
{
    FVector Min;
    FVector Max;
    TArray<INT> PatternList;

    FAttackZoneInfo() = default;
    FAttackZoneInfo(ENoInit) : PatternList(NoInit) {}
};

struct FMeleeVictimInfo
{
    class AWarPawn* Victim;
    FName VictimBone;

    FMeleeVictimInfo() = default;
    FMeleeVictimInfo(ENoInit) : VictimBone(NoInit) {}
};

struct FRemoteSpeakerDelayedLine
{
    class AActor* Addressee;
    class USoundCue* Audio;
    BITFIELD bSuppressSubtitle : 1;
    FLOAT DelayTime;
    FString DebugText;

    FRemoteSpeakerDelayedLine() = default;
    FRemoteSpeakerDelayedLine(ENoInit) : DebugText(NoInit) {}
};

struct FAISpawnInfo
{
    BYTE AIType;
    INT SpawnTotal;
    INT MaxAlive;
    INT SpawnedCount;
    TArray<class AWarPawn*> WatchList;
    FLOAT MaxSpawnDelay;
    FLOAT MinSpawnDelay;
    FLOAT CurrentDelay;
    TArray<BYTE> WeaponLoadOut;
    BITFIELD bClearDefaultWeapons : 1;
    BITFIELD : 0;
    BYTE PreviousAIType;
    TArray<FString> VarLinkDescs;
    TArray<FString> OutLinkDescs;
    TArray<class AWarPawn*> CurrentSpawns;
    BITFIELD bAssignMoveTarget : 1;
    BITFIELD bAssignCoverGroups : 1;
    class UClass* WarPawnClass;
    class UClass* ControllerClass;
    TArray<class UClass*> LoadoutClasses;
    BITFIELD bAllowInventoryDrops : 1;
    FName SquadName;
    BITFIELD bSquadLeader : 1;
    BITFIELD bAutoAcquireEnemy : 1;
    BITFIELD bAutoNotifyEnemy : 1;
    BITFIELD bSpawnOnlyIfCoop : 1;

    FAISpawnInfo() = default;
    FAISpawnInfo(ENoInit) : WatchList(NoInit), WeaponLoadOut(NoInit), VarLinkDescs(NoInit), OutLinkDescs(NoInit), CurrentSpawns(NoInit), LoadoutClasses(NoInit), SquadName(NoInit) {}
};

struct FAITypeInfo
{
    FName ControllerClassName;
    FName PawnClassName;
    INT TeamIdx;
    BITFIELD bUnique : 1;

    FAITypeInfo() = default;
    FAITypeInfo(ENoInit) : ControllerClassName(NoInit), PawnClassName(NoInit) {}
};

struct FCamFocusPoint
{
    FVector FocusLoc;
    FVector2D InterpSpeedRange;
    FVector2D InFocusFOV;
    BITFIELD bAlwaysFocus : 1;
    BITFIELD bAdjustCamera : 1;
    BITFIELD bIgnoreTrace : 1;
    FName FocusBoneName;

    FCamFocusPoint() = default;
    FCamFocusPoint(ENoInit) : FocusBoneName(NoInit) {}
};

struct FPenetrationAvoidanceFeeler
{
    FRotator AdjustmentRot;
    FLOAT WorldWeight;
    FLOAT PawnWeight;
    FVector Extent;
};

struct FActionIconData
{
    TArray<FCanvasIcon> ActionIcons;

    FActionIconData() = default;
    FActionIconData(ENoInit) : ActionIcons(NoInit) {}
};

struct FActionInfo
{
    BYTE ActionType;
    FName ActionName;
    TArray<FActionIconData> ActionIconDatas;
    FLOAT IconSpacing;
    BITFIELD bActive : 1;
    FLOAT BlendPct;
    BITFIELD bCached : 1;
    FLOAT SizeX;
    FLOAT SizeY;
    FString TooltipText;
    class UFont* TooltipFont;
    INT FontIndex;
    FLOAT AutoDeActivateTimer;
    FLOAT ActivateTime;
    BITFIELD bMirror : 1;
    FLOAT IconAnimationSpeed;

    FActionInfo() = default;
    FActionInfo(ENoInit) : ActionName(NoInit), ActionIconDatas(NoInit), TooltipText(NoInit) {}
};

struct FAttributeRatingStruct
{
    TArray<FLOAT> Values;

    FAttributeRatingStruct() = default;
    FAttributeRatingStruct(ENoInit) : Values(NoInit) {}
};

struct FDelayUpdateInfo
{
    BYTE Type;
    class APawn* Pawn;
    FLOAT UpdateTime;
    FName EventName;

    FDelayUpdateInfo() = default;
    FDelayUpdateInfo(ENoInit) : EventName(NoInit) {}
};

struct FPlayerInfo
{
    class APawn* Pawn;
    FVector KnownLocation;
    FVector InterpLocation;
    FLOAT InterpTime;
    FCoverInfo Cover;
    class AActor* Base;
    FLOAT InitialSeenTime;
    FLOAT LastSeenTime;
    FLOAT LastNotifyTime;
    FLOAT LastFailedPathTime;
    BITFIELD bVisible : 1;
    BITFIELD : 0;
    BYTE FootStepCount;
    FLOAT LastFootStepTime;
};

struct FCommandInfo
{
    class UClass* Command;
    class AActor* RelActor;
    FLOAT RelValue;
};

struct FArrayHack
{
    TArray<FName> PawnTypes;

    FArrayHack() = default;
    FArrayHack(ENoInit) : PawnTypes(NoInit) {}
};

struct FWarSoundGroupEntry
{
    class USoundCue* Sound;
    BITFIELD bSpoken : 1;
};

struct FsPointOfView
{
    FVector DirOffset;
    FLOAT Distance;
    FLOAT fZAdjust;
};

struct FWarGameSave
{
    FString SaveFileName;
    FString FriendlyName;

    FWarGameSave() = default;
    FWarGameSave(ENoInit) : SaveFileName(NoInit), FriendlyName(NoInit) {}
};

struct FSceneButtons
{
    FName SceneTag;
    TArray<FString> Button;
    TArray<FString> LastButtons;
    INT EnabledButton;
    FString Title;

    FSceneButtons() = default;
    FSceneButtons(ENoInit) : SceneTag(NoInit), Button(NoInit), LastButtons(NoInit), Title(NoInit) {}
};

struct FCoopPlayerWidgets
{
    class UUILabel* wPlayerName;
    class UUIImage* wPlayerStatusIcon;
    class UUIImage* wPlayerSymbolStatusIcon;
    class UUIImage* wPlayerChatIcon;
};

struct FCreditsImageSet
{
    class USurface* TexImage;
    FTextureCoordinates TexCoords;
    TArray<FString> LabelMarkup;

    FCreditsImageSet() = default;
    FCreditsImageSet(ENoInit) : LabelMarkup(NoInit) {}
};

struct FVincePlayerInfo
{
    FLOAT game_time;
    FString map_name;
    FLOAT mission_time;
    FString encounter_name;
    INT ChapterPointID;
    FLOAT sp_marcus_x;
    FLOAT sp_marcus_y;
    FLOAT sp_marcus_z;
    FLOAT sp_dom_x;
    FLOAT sp_dom_y;
    FLOAT sp_dom_z;
    FLOAT player_x;
    FLOAT player_y;
    FLOAT player_z;
    FString Weapon;
    FLOAT Health;
    FLOAT shield_amount;
    BITFIELD in_cover : 1;
    INT ammoCount[4];
    FString gunName[4];
    BITFIELD bIsAiming : 1;

    FVincePlayerInfo() = default;
    FVincePlayerInfo(ENoInit) : map_name(NoInit), encounter_name(NoInit), Weapon(NoInit), gunName{NoInit, NoInit, NoInit, NoInit} {}
};

struct FVinceMPPlayerInfo
{
    INT round_id;
    FString match_id;
    FString gamertag;

    FVinceMPPlayerInfo() = default;
    FVinceMPPlayerInfo(ENoInit) : match_id(NoInit), gamertag(NoInit) {}
};

struct FVinceMPDetails
{
    FString host_gamertag;
    FString friends_in_game;
    INT reputation;
    INT mp_skin;
    FString map_id;
    INT mp_mode;
    INT mp_match_duration;
    INT mp_bleed_duration;
    INT round_duration;
    BITFIELD mp_friendly_fire : 1;
    INT private_slots;
    INT mp_players_at_start;
    INT mp_players_max;
    BITFIELD mp_ranked : 1;

    FVinceMPDetails() = default;
    FVinceMPDetails(ENoInit) : host_gamertag(NoInit), friends_in_game(NoInit), map_id(NoInit) {}
};

struct FVinceMPEndDetails
{
    BITFIELD round_complete : 1;
    INT Deaths;
    INT Kills;
    INT executions;
    INT team1_id;
    INT team1_score;
    INT team2_id;
    INT team2_score;
};

struct FWeightNodeRule
{
    FName NodeName;
    class UAnimNodeBlendBase* CachedNode;
    BYTE WeightCheck;
    INT ChildIndex;

    FWeightNodeRule() = default;
    FWeightNodeRule(ENoInit) : NodeName(NoInit) {}
};

struct FWeightRule
{
    FWeightNodeRule FirstNode;
    FWeightNodeRule SecondNode;

    FWeightRule() = default;
    FWeightRule(ENoInit) : FirstNode(NoInit), SecondNode(NoInit) {}
};

struct FBranchInfo
{
    FName BoneName;
    FLOAT PerBoneWeightIncrease;

    FBranchInfo() = default;
    FBranchInfo(ENoInit) : BoneName(NoInit) {}
};

struct FPerBoneMaskInfo
{
    TArray<FBranchInfo> BranchList;
    FLOAT DesiredWeight;
    FLOAT BlendTimeToGo;
    TArray<FWeightRule> WeightRuleList;
    BITFIELD bWeightBasedOnNodeRules : 1;
    BITFIELD bDisableForNonLocalHumanPlayers : 1;
    BITFIELD bDisableIfCameraBoneMotionScaleIsZero : 1;
    BITFIELD bPendingBlend : 1;
    TArray<FLOAT> PerBoneWeights;
    TArray<FBoneAtom> MaskAtoms;
    TArray<FMatrix> MeshSpaceTM;
    TArray<BYTE> TransformReqBone;
    INT TransformReqBoneIndex;

    FPerBoneMaskInfo() = default;
    FPerBoneMaskInfo(ENoInit) : BranchList(NoInit), WeightRuleList(NoInit), PerBoneWeights(NoInit), MaskAtoms(NoInit), MeshSpaceTM(NoInit), TransformReqBone(NoInit) {}
};

struct FDTransInfo
{
    FName TransitionName;
    FName AnimName_Fd;
    FName AnimName_Bd;
    FName AnimName_Lt;
    FName AnimName_Rt;

    FDTransInfo() = default;
    FDTransInfo(ENoInit) : TransitionName(NoInit), AnimName_Fd(NoInit), AnimName_Bd(NoInit), AnimName_Lt(NoInit), AnimName_Rt(NoInit) {}
};

struct FTransInfo
{
    FName TransName;
    FVector2D Range;
    FLOAT BlendTime;
    BITFIELD bAdjustAnimPos : 1;
    BITFIELD bNoTransitionAnim : 1;
    BITFIELD bForcePlayerToAim : 1;

    FTransInfo() = default;
    FTransInfo(ENoInit) : TransName(NoInit) {}
};

struct FMovementDef
{
    FLOAT BaseSpeed;
    TArray<FTransInfo> Move2IdleTransitions;
    TArray<class UAnimNodeSequence*> SeqNodes;

    FMovementDef() = default;
    FMovementDef(ENoInit) : Move2IdleTransitions(NoInit), SeqNodes(NoInit) {}
};

struct FRotTransitionInfo
{
    FLOAT RotationOffset;
    FName TransName;

    FRotTransitionInfo() = default;
    FRotTransitionInfo(ENoInit) : TransName(NoInit) {}
};

struct FTIP_Transition
{
    FName TransName;
    FName AnimName;

    FTIP_Transition() = default;
    FTIP_Transition(ENoInit) : TransName(NoInit), AnimName(NoInit) {}
};

struct FBoneCopyInfo
{
    FName SrcBoneName;
    FName DstBoneName;
    INT SrcBoneIndex;
    INT DstBoneIndex;

    FBoneCopyInfo() = default;
    FBoneCopyInfo(ENoInit) : SrcBoneName(NoInit), DstBoneName(NoInit) {}
};

struct FCtrlInfo
{
    FName ControlName;
    FName SeqNodeName;

    FCtrlInfo() = default;
    FCtrlInfo(ENoInit) : ControlName(NoInit), SeqNodeName(NoInit) {}
};

struct FViewOffsetData
{
    FVector OffsetHigh;
    FVector OffsetMid;
    FVector OffsetLow;
};

struct FCheckpointOverride
{
    FName LevelName;
    BYTE LevelLoadOverride;
    BYTE LevelVisibilityOverride;
    BYTE StreamingVolumeOverride;

    FCheckpointOverride() = default;
    FCheckpointOverride(ENoInit) : LevelName(NoInit) {}
};

struct FMaterialReplaceMod
{
    class UMaterialInstance* NewMaterial;
    INT MaterialIndex;
};

struct FMaterialScalarParamMod
{
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    FLOAT ScalarVal;

    FMaterialScalarParamMod() = default;
    FMaterialScalarParamMod(ENoInit) : ParamName(NoInit) {}
};

struct FMaterialTexParamMod
{
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    class UTexture* NewTexture;

    FMaterialTexParamMod() = default;
    FMaterialTexParamMod(ENoInit) : ParamName(NoInit) {}
};

struct FMaterialVectorParamMod
{
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    FLinearColor VectorVal;

    FMaterialVectorParamMod() = default;
    FMaterialVectorParamMod(ENoInit) : ParamName(NoInit) {}
};

struct FActorSpawnParams
{
    class UActorFactory* Factory;
    FVector RelativeOffset;
    FRotator RelativeRotation;
    FLOAT LifeTimeSeconds;
};

struct FSplashDamageParams
{
    FLOAT BaseDamage;
    FLOAT DamageRadius;
    class UClass* DamageType;
    FLOAT Momentum;
};

struct FDestroyedEffectParams
{
    class UParticleSystem* ParticleEffect;
    FVector RelativeOffset;
    FRotator RelativeRotation;
};

struct FObjDamageModifierDependency
{
    FName DependentSubObjName;
    FLOAT MaxHealthToAllow;
    INT DependentSubObjIdx;

    FObjDamageModifierDependency() = default;
    FObjDamageModifierDependency(ENoInit) : DependentSubObjName(NoInit) {}
};

struct FCoverModParams
{
    INT AttachedCoverIndex;
    BITFIELD bDisableCoverLink : 1;
    INT SlotIndex;
    BITFIELD bDisableSlot : 1;
    BITFIELD : 0;
    BYTE NewCoverType;
    BITFIELD : 0;
    BITFIELD bUpdateCanMantle : 1;
    BITFIELD bUpdateCanCoverSlip_Left : 1;
    BITFIELD bUpdateCanCoverSlip_Right : 1;
    BITFIELD bUpdateCanSwatTurn_Left : 1;
    BITFIELD bUpdateCanSwatTurn_Right : 1;
    BITFIELD bUpdateAllowPopup : 1;
    BITFIELD bUpdateLeanLeft : 1;
    BITFIELD bUpdateLeanRight : 1;
    BITFIELD bNewCanMantle : 1;
    BITFIELD bNewCanCoverSlip_Left : 1;
    BITFIELD bNewCanCoverSlip_Right : 1;
    BITFIELD bNewCanSwatTurn_Left : 1;
    BITFIELD bNewCanSwatTurn_Right : 1;
    BITFIELD bNewAllowPopup : 1;
    BITFIELD bNewLeanLeft : 1;
    BITFIELD bNewLeanRight : 1;
};

struct FObjectDamageModifier
{
    FName DamageModName;
    FLOAT HealthThreshold;
    class UStaticMesh* NewMesh;
    TArray<FMaterialReplaceMod> MaterialReplacements;
    TArray<FMaterialScalarParamMod> MaterialScalarParams;
    TArray<FMaterialTexParamMod> MaterialTexParams;
    TArray<FMaterialVectorParamMod> MaterialVectorParams;
    TArray<class USoundCue*> Sounds;
    BITFIELD bSelfDestruct : 1;
    BITFIELD bStopAmbientSound : 1;
    TArray<FDestroyedEffectParams> DestroyedEffects;
    BITFIELD bForceDisableAttachedCover : 1;
    TArray<FActorSpawnParams> ActorsToSpawn;
    FSplashDamageParams SplashDamage;
    TArray<FObjDamageModifierDependency> DependentSubObjs;
    TArray<FCoverModParams> CoverMods;
    BITFIELD bApplied : 1;

    FObjectDamageModifier() = default;
    FObjectDamageModifier(ENoInit) : DamageModName(NoInit), MaterialReplacements(NoInit), MaterialScalarParams(NoInit), MaterialTexParams(NoInit), MaterialVectorParams(NoInit), Sounds(NoInit), DestroyedEffects(NoInit), ActorsToSpawn(NoInit), DependentSubObjs(NoInit), CoverMods(NoInit) {}
};

struct FDestructibleSubobject
{
    FName SubObjName;
    class UStaticMeshComponent* Mesh;
    TArray<FObjectDamageModifier> DamageMods;
    FLOAT DefaultHealth;
    FObjectDamageModifier UndoMod;

    FDestructibleSubobject() = default;
    FDestructibleSubobject(ENoInit) : SubObjName(NoInit), DamageMods(NoInit), UndoMod(NoInit) {}
};

struct FReplicatedDamageModInfo
{
    BYTE objIdx;
    BYTE ModIdx;
    BITFIELD : 0;
    BITFIELD bPartial : 1;
};

struct FTeamEncouragementData
{
    TArray<class USoundCue*> COGSounds;
    TArray<class USoundCue*> LocustSounds;

    FTeamEncouragementData() = default;
    FTeamEncouragementData(ENoInit) : COGSounds(NoInit), LocustSounds(NoInit) {}
};

struct FSettingInfo
{
    FName WidgetName;
    FString Desc;

    FSettingInfo() = default;
    FSettingInfo(ENoInit) : WidgetName(NoInit), Desc(NoInit) {}
};

struct FSettingInfo_Bool : FSettingInfo
{
    alignas(FSettingInfo) BYTE AfterSuper[0];
    FString ValuesDesc[2];
    BITFIELD bValue : 1;

    FSettingInfo_Bool() = default;
    FSettingInfo_Bool(ENoInit) : FSettingInfo(NoInit), ValuesDesc{NoInit, NoInit} {}
};

struct FSettingInfo_Float : FSettingInfo
{
    alignas(FSettingInfo) BYTE AfterSuper[0];
    FLOAT MinValue;
    FLOAT MaxValue;
    FLOAT Value;

    FSettingInfo_Float() = default;
    FSettingInfo_Float(ENoInit) : FSettingInfo(NoInit) {}
};

struct FSettingInfo_Int : FSettingInfo
{
    alignas(FSettingInfo) BYTE AfterSuper[0];
    TArray<INT> PotentialValues;
    TArray<FString> ValuesDesc;
    INT Value;

    FSettingInfo_Int() = default;
    FSettingInfo_Int(ENoInit) : FSettingInfo(NoInit), PotentialValues(NoInit), ValuesDesc(NoInit) {}
};

struct FOrderDisplayInfo
{
    FString OrderLabel;
    FString ButtonText;
    FLOAT ButtonDistanceFromCenter;
    FLOAT TextOffsetFromButton;
    BYTE Placement;

    FOrderDisplayInfo() = default;
    FOrderDisplayInfo(ENoInit) : OrderLabel(NoInit), ButtonText(NoInit) {}
};

struct FAssessSquadData
{
    FLOAT NameYFromCenter;
    FLOAT OrderYFromCenter;
    FLOAT HeadYFromTopOfBackground;
};

struct FAssessSquadCoord
{
    FLOAT XFromTopRight;
    FLOAT YFromTopRight;
};

struct FAllAssessSquadCoord
{
    TArray<FAssessSquadCoord> Coords;

    FAllAssessSquadCoord() = default;
    FAllAssessSquadCoord(ENoInit) : Coords(NoInit) {}
};

struct FSquadLocatorDatum
{
    FLOAT DirOfHit;
    class UMaterialInstanceConstant* MILocation;
};

struct FHitLocatorDatum
{
    FLOAT DirOfHit;
    BITFIELD bFadeHitLocator : 1;
    FLOAT HitLocationFadePercent;
    class UMaterialInstanceConstant* MILocation;
    class APawn* ActorWhoShotMe;
    FImpactInfo Impactzor;

    FHitLocatorDatum() = default;
    FHitLocatorDatum(ENoInit) : Impactzor(NoInit) {}
};

struct FDeathData
{
    class APlayerReplicationInfo* Killer;
    class APlayerReplicationInfo* Victim;
    class UClass* Damage;
    FLOAT TimeRemaining;
    INT BloodIconIndex;
    BITFIELD bShowBlood : 1;
    BITFIELD bUseMessageText : 1;
    FString MessageText;
    BITFIELD bUseTeamColors : 1;
    BITFIELD bAlwaysShow : 1;

    FDeathData() = default;
    FDeathData(ENoInit) : MessageText(NoInit) {}
};

struct FWeaponSelectData
{
    INT TotalNumBlinks;
    FLOAT TotalBlinkTime;
    FLOAT StartBlinkTime;
};

struct FActionReloadBarData
{
    FCanvasIcon Background;
    FCanvasIcon Flash;
    FCanvasIcon TickMark;
    FCanvasIcon SuccessRegion;
    FCanvasIcon PerfectGrade;
    FCanvasIcon GoodGrade;
    FLOAT FlashDuration;
    FLOAT FadeDuration;
    FLOAT TickMarkTime;
    BYTE ARResult;
};

struct FActionIconAnimData
{
    FLOAT LastActionAnimationSwitch;
    INT CurrentIconIndex;
};

struct FTeamInfoRequest
{
    class AActor* Target;
    TArray<class AWarAI_Drone*> Askers;
    class UClass* TypeClass;
    FLOAT MinAnswerTime;
    FLOAT ExpirationTime;

    FTeamInfoRequest() = default;
    FTeamInfoRequest(ENoInit) : Askers(NoInit) {}
};

struct FBurstDamageModConfig
{
    FLOAT HealthPercentForLifeSave;
    FLOAT HealthPercentWipedPerSecond;
    FLOAT InvincibilityLengthInSecs;
    FLOAT InvincibilityRangeInUnits;
};

struct FBurstDamageModState
{
    BITFIELD bUseBurstDamageMod : 1;
    FLOAT CurrentBurstDamageTaken;
    BITFIELD bPlayerIsBDMInvincible : 1;
};

struct FMapNameToContextMapping
{
    FName MapName;
    INT ContextValue;

    FMapNameToContextMapping() = default;
    FMapNameToContextMapping(ENoInit) : MapName(NoInit) {}
};

struct FPostProcessInfo
{
    BYTE Preset;
    FLOAT Shadows;
    FLOAT MidTones;
    FLOAT HighLights;
    FLOAT Desaturation;
};

struct FObjectiveInfo
{
    FName ObjectiveName;
    FString ObjectiveDesc;
    BITFIELD bUpdated : 1;
    BITFIELD bCompleted : 1;
    BITFIELD bFailed : 1;
    FLOAT UpdatedTime;
    BITFIELD bIsTutorial : 1;
    BITFIELD bNotifyPlayer : 1;

    FObjectiveInfo() = default;
    FObjectiveInfo(ENoInit) : ObjectiveName(NoInit), ObjectiveDesc(NoInit) {}
};

struct FScaleDamageInfo
{
    FLOAT HealthLimitPct;
    FLOAT Scale;
};

struct FCheckpointLoadout
{
    FString WeaponName[4];
    INT WeaponAmmoSpare[4];
    INT WeaponAmmoUsed[4];
    BITFIELD bIsValid : 1;

    FCheckpointLoadout() = default;
    FCheckpointLoadout(ENoInit) : WeaponName{NoInit, NoInit, NoInit, NoInit} {}
};

struct FTutorialData
{
    BYTE TutorialType;
    class UUIScene* Scene;
    FName ObjectiveName;
    FString ObjectiveDesc;
    class USeqAct_Tutorial* TutorialAction;
    FLOAT DialogDuration;
    FLOAT DialogDurationLeft;

    FTutorialData() = default;
    FTutorialData(ENoInit) : ObjectiveName(NoInit), ObjectiveDesc(NoInit) {}
};

struct FTutorialDataConsts
{
    BYTE TutorialType;
    class UUIScene* Scene;
    FName ObjectiveName;
    FString ObjectiveDesc;
    FLOAT DialogDuration;

    FTutorialDataConsts() = default;
    FTutorialDataConsts(ENoInit) : ObjectiveName(NoInit), ObjectiveDesc(NoInit) {}
};

struct FDoorTriggerData
{
    BITFIELD bInsideDoorTrigger : 1;
    class ATrigger* DoorTrigger;
    BYTE eSpecialMoveType;
};

struct FLocalEnemy
{
    class AWarPawn* Enemy;
    BITFIELD bVisible : 1;
    BITFIELD bSeen : 1;
    BITFIELD bHasLOS : 1;
};

struct FCameraAnimation
{
    FName AnimName;
    FVector CollisionTestVector;

    FCameraAnimation() = default;
    FCameraAnimation(ENoInit) : AnimName(NoInit) {}
};

struct FRecoilParams
{
    BYTE X;
    BYTE Y;
    BYTE Z;
    BYTE Padding;
};

struct FRecoilDef
{
    FLOAT TimeToGo;
    FLOAT TimeDuration;
    FVector RotAmplitude;
    FVector RotFrequency;
    FVector RotSinOffset;
    FRecoilParams RotParams;
    FRotator RotOffset;
    FVector LocAmplitude;
    FVector LocFrequency;
    FVector LocSinOffset;
    FRecoilParams LocParams;
    FVector LocOffset;
};

struct FTWeaponParam
{
    TArray<FLOAT> Value;
    FName Name;

    FTWeaponParam() = default;
    FTWeaponParam(ENoInit) : Value(NoInit), Name(NoInit) {}
};

struct FAmmoDrawData
{
    INT DisplayCount;
    FCanvasIcon AmmoIcon;
    FLOAT ULPerAmmo;
};

struct FTurretConstraintData
{
    INT PitchConstraint;
    INT YawConstraint;
    INT RollConstraint;
};

struct FSpawnerSlot
{
    BITFIELD bEnabled : 1;
    class AWarPawn* SpawningPawn;
    FVector LocationOffset;
    FRotator RotationOffset;
};

struct FTimedParticleStruct
{
    FLOAT Time;
    class UParticleSystemComponent* ParticleSystem;
};

struct FTimedDelegate
{
    FScriptDelegate Delegate;
    FLOAT Time;

    FTimedDelegate() = default;
    FTimedDelegate(ENoInit) : Delegate(NoInit) {}
};

struct FFormationPosition
{
    FName PosName;
    INT RelIdx;
    INT YawOffset;
    FLOAT Distance;
    FLOAT LastUpdateTime;
    FVector LastUpdatePosition;
    FVector IdealPosition;
    FLOAT BestWeight;
    class ANavigationPoint* Nav;
    class AWarAI_Drone* AI;
    FColor DebugColor;

    FFormationPosition() = default;
    FFormationPosition(ENoInit) : PosName(NoInit) {}
};

struct FVehicleSeat
{
    class APawn* StoragePawn;
    class AVehicle* SeatPawn;
    class UClass* GunClass;
    class AWarVehicleWeapon* Gun;
    TArray<FName> GunSocket;
    TArray<FName> GunPivotPoints;
    INT BarrelIndex;
    FString TurretVarPrefix;
    FName WeaponRotationName;
    FName FlashLocationName;
    FName FlashCountName;
    FName FiringModeName;
    TArray<FName> TurretControls;
    TArray<class UWarSkelCtrl_TurretConstrained*> TurretControllers;
    TArray<FRotator> TurretInitialRot;
    FName CameraTag;
    FVector CameraViewOffsetHigh;
    FVector CameraViewOffsetMid;
    FVector CameraViewOffsetLow;
    FVector WorstCameraLocOffset;
    FLOAT CameraEyeHeight;
    FLOAT ViewPitchMin;
    FLOAT ViewPitchMax;
    BITFIELD bSeatVisible : 1;
    FName SeatBone;
    FVector SeatOffset;
    FRotator SeatRotation;
    FName SeatSocket;
    FLOAT DriverDamageMult;

    FVehicleSeat() = default;
    FVehicleSeat(ENoInit) : GunSocket(NoInit), GunPivotPoints(NoInit), TurretVarPrefix(NoInit), WeaponRotationName(NoInit), FlashLocationName(NoInit), FlashCountName(NoInit), FiringModeName(NoInit), TurretControls(NoInit), TurretControllers(NoInit), TurretInitialRot(NoInit), CameraTag(NoInit), SeatBone(NoInit), SeatSocket(NoInit) {}
};

struct FVehicleEffect
{
    FName EffectStartTag;
    FName EffectEndTag;
    class UParticleSystem* EffectTemplate;
    FName EffectSocket;
    class UParticleSystemComponent* EffectRef;

    FVehicleEffect() = default;
    FVehicleEffect(ENoInit) : EffectStartTag(NoInit), EffectEndTag(NoInit), EffectSocket(NoInit) {}
};

struct FVehicleAnim
{
    FName AnimTag;
    TArray<FName> AnimSeqs;
    FLOAT AnimRate;
    BITFIELD bAnimLoopLastSeq : 1;
    FName AnimPlayerName;

    FVehicleAnim() = default;
    FVehicleAnim(ENoInit) : AnimTag(NoInit), AnimSeqs(NoInit), AnimPlayerName(NoInit) {}
};

struct FFDamageMorphTargets
{
    FName MorphNodeName;
    class UMorphNodeWeight* MorphNode;
    FName LinkedMorphNodeName;
    INT LinkedMorphNodeIndex;
    FName AssociatedSkelControl;
    FName InfluenceBone;
    INT Health;
    TArray<FName> DamagePropNames;

    FFDamageMorphTargets() = default;
    FFDamageMorphTargets(ENoInit) : MorphNodeName(NoInit), LinkedMorphNodeName(NoInit), AssociatedSkelControl(NoInit), InfluenceBone(NoInit), DamagePropNames(NoInit) {}
};

struct FTimePosition
{
    FVector Position;
    FLOAT Time;
};

class UActorFactoryPushable : public UActorFactoryMover
{
    DECLARE_CLASS(UActorFactoryPushable, UActorFactoryMover, UObject, 0x4, "WarfareGame", "Editor")

};

class UWarCameraModifier : public UCameraModifier
{
    DECLARE_CLASS(UWarCameraModifier, UCameraModifier, UObject, 0x0, "WarfareGame", "Camera")

    BYTE Priority;
    BITFIELD : 0;
    BITFIELD bExclusive : 1;
    FLOAT AlphaInTime;
    FLOAT AlphaOutTime;
    FLOAT Alpha;
    FLOAT TargetAlpha;
};

class UWarCamMod_ScreenShake : public UWarCameraModifier
{
    DECLARE_CLASS(UWarCamMod_ScreenShake, UWarCameraModifier, UObject, 0x0, "WarfareGame", "Camera")

    virtual void UpdateScreenShake(FLOAT deltaTime, FScreenShakeStruct& shake, FTPOV& outPOV); // 0xc8, 821af000
    TArray<FScreenShakeStruct> Shakes{NoInit};
    FScreenShakeStruct TestShake{NoInit};
    FLOAT TargetingAlpha;

    void execUpdateScreenShake(FFrame& Stack, RESULT_DECL);
};

class ABattleStatusMonitor : public AActor
{
    DECLARE_CLASS(ABattleStatusMonitor, AActor, UObject, 0x0, "WarfareGame", "Engine")

    FBattleStatusStruct COGBattleStatus{NoInit};
    FLOAT CombatLullNotifyTime;
    FLOAT LastCombalLullEvent;
    TArray<FRecentEnemyNotice> RecentNoticeQueue{NoInit};
    FLOAT LastZeroKnownEnemiesTime;
    BITFIELD bNoGUDSNextUpdate : 1;
};

class AGUDManager : public AActor
{
    DECLARE_CLASS(AGUDManager, AActor, UObject, 0x4, "WarfareGame", "Game")

    virtual void ChooseLineToPlay(FGUDEvent event, FGUDLine& line, class AActor*& speaker, class AWarPawn*& addressee, BYTE& action); // 0x288, 8220fb08
    INT PickSpeaker(const FGUDEvent& event, AActor*& speaker); // 8220f608
    UBOOL HasLinesFor(AActor* speaker, INT action); // 8220f4e0
    FGUDEventProperties EventProperties[100]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
    TArray<FGUDEvent> QueuedEvents{NoInit};
    BITFIELD bDebugGUDEvents : 1;
    BITFIELD bRollDiceRightAway : 1;
    BITFIELD bShowGUDDebugText : 1;
    FLOAT MaxWitnessDistSq;
    FLOAT GlobalChanceToPlayMultiplier;
    BITFIELD bDisabled : 1;
    BITFIELD : 0;
    BYTE TeamChannel[3];

    void execChooseLineToPlay(FFrame& Stack, RESULT_DECL);
};

class ACoverLink_Dynamic : public ACoverLink
{
    DECLARE_CLASS(ACoverLink_Dynamic, ACoverLink, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL GetFireLinkTo(INT slotIdx, const FCoverInfo& chkCover, BYTE type, TArray<BYTE>& actions) override; // 0x2c8, 821937f8
    UBOOL IsFireLinkValid(const FVector& lastLinkLocation) override; // 0x2d0, 82193968
    virtual void UpdateCoverLink(); // 0x2d4, 82192f98
    void FindBase() override; // 821923c0
    UBOOL AddMyMarker(AActor* scout) override; // 0x200, 82192e68
    UBOOL HasFireLinkTo(INT slotIdx, const FCoverInfo& chkCover) override; // 0x2cc, 82193918
    BITFIELD bSkipPathUpdate : 1;
    BITFIELD bAddToPathNetwork : 1;
    BITFIELD bClearPaths : 1;
    FVector LastStableLocation;
    FVector LastFireLinkLocation;
    FLOAT InvalidateDistance;

    void execUpdateCoverLink(FFrame& Stack, RESULT_DECL);
};

class ACoverLink_Stationary : public ACoverLink
{
    DECLARE_CLASS(ACoverLink_Stationary, ACoverLink, UObject, 0x0, "WarfareGame", "Engine")

};

class ACoverSlotMarker_Dynamic : public ACoverSlotMarker
{
    DECLARE_CLASS(ACoverSlotMarker_Dynamic, ACoverSlotMarker, UObject, 0x0, "WarfareGame", "Engine")

};

class UWarDamageType : public UDamageType
{
    DECLARE_CLASS(UWarDamageType, UDamageType, UObject, 0x1, "WarfareGame", "Engine")

    BITFIELD bShouldCauseStumbles : 1;
    BITFIELD bIgnoreCover : 1;
    BITFIELD bNoDeathAnimation : 1;
    BITFIELD bForceRagDollDeath : 1;
    BITFIELD bCanHeadShot : 1;
    BITFIELD bCanGibInCOOPGame : 1;
    BITFIELD bCanGibDBNOPlayerInExecutionGameType : 1;
    BITFIELD bGibAI : 1;
    FLOAT StumblePercent;
    FLOAT HitReactionTimeScale;
    FCanvasIcon KilledByIcon;
    FLOAT DistFromHitLocToGib;
    BYTE KillGUDEvent;
    BYTE DamageGUDEvent;
};

class ADummyWeaponFireActor : public AActor
{
    DECLARE_CLASS(ADummyWeaponFireActor, AActor, UObject, 0x0, "WarfareGame", "Engine")

    class USeqAct_DummyWeaponFire* FireAction;
    class AActor* OriginActor;
    class AActor* TargetActor;
    INT ShotCount;
};

class UEmergenceHoleRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UEmergenceHoleRenderingComponent, UPrimitiveComponent, UObject, 0x0, "WarfareGame", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 821adc80
};

class AWarEmitter : public AEmitter
{
    DECLARE_CLASS(AWarEmitter, AEmitter, UObject, 0x0, "WarfareGame", "Engine")

    class USoundCue* Sound;
    class UParticleSystem* ParticleSystem;
};

class ASpawnedWarEmitter : public AWarEmitter
{
    DECLARE_CLASS(ASpawnedWarEmitter, AWarEmitter, UObject, 0x0, "WarfareGame", "Engine")

};

class AEmit_CameraBlood : public ASpawnedWarEmitter
{
    DECLARE_CLASS(AEmit_CameraBlood, ASpawnedWarEmitter, UObject, 0x0, "WarfareGame", "Weapon")

    virtual void UpdateLocation(FVector& camLoc, FRotator& camRot, FLOAT camFOVDeg); // 0x288, 821fb518
    FLOAT DistFromCamera;
    class AWarPlayerCamera* Cam;

    void execUpdateLocation(FFrame& Stack, RESULT_DECL);
};

class UGUDData : public UObject
{
    DECLARE_CLASS(UGUDData, UObject, UObject, 0x1, "WarfareGame", "Engine")

    TArray<FGUDLine> GUDLines{NoInit};
    FGUDAction GUDActions[165]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
};

class AHammerOfDawnBeamManagerBase : public AActor
{
    DECLARE_CLASS(AHammerOfDawnBeamManagerBase, AActor, UObject, 0x1, "WarfareGame", "Engine")

    virtual UBOOL IsAValidHODTarget(FVector& loc); // 0x288, 821fa400
    BITFIELD bEnabled : 1;
    FVector DirectionToDeathRayOriginNorm;
    BITFIELD bPlayerNotifiedOfDisabledStatus : 1;

    void execIsAValidHODTarget(FFrame& Stack, RESULT_DECL);
};

class AHeadTrackTarget : public AActor
{
    DECLARE_CLASS(AHeadTrackTarget, AActor, UObject, 0x0, "WarfareGame", "Engine")

    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 821f8fa8
    void PostEditChange(UProperty* property) override; // 0x44, 821f94d0
    FLOAT Radius;
    BITFIELD bEnabled : 1;
    class AActor* AlternateLookatActor;
    FName AlternateLookAtActorBoneName{NoInit};
    BITFIELD bRegistered : 1;
    BITFIELD : 0;
    BYTE PawnFilter;
    class UDrawSphereComponent* SphereRenderComponent;
};

class AInterpActor_Pushable : public AInterpActor
{
    DECLARE_CLASS(AInterpActor_Pushable, AInterpActor, UObject, 0x0, "WarfareGame", "Engine")

    void physRigidBody(FLOAT deltaTime) override; // 0x1bc, 821fb8e0
    FLOAT PushForce;
    FVector PushDirection;
    class USoundCue* PushSound;
    FLOAT MaxSpeed;
};

class AJumpPoint : public APathNode
{
    DECLARE_CLASS(AJumpPoint, APathNode, UObject, 0x0, "WarfareGame", "Engine")

};

class AKryllFlockBase : public AInterpActor
{
    DECLARE_CLASS(AKryllFlockBase, AInterpActor, UObject, 0x0, "WarfareGame", "Engine")

};

class AKryllRepulsor : public AActor
{
    DECLARE_CLASS(AKryllRepulsor, AActor, UObject, 0x0, "WarfareGame", "Engine")

    virtual void UpdateFearCost(); // 0x28c, 821f90e8
    virtual UBOOL Encompasses(FVector testLoc); // 0x288, 821f9090
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 821f8fa8
    void PostEditChange(UProperty* property) override; // 0x44, 821f9040
    FLOAT Radius;
    BITFIELD bEnabled : 1;
    class UDrawSphereComponent* SphereRenderComponent;

    void execEncompasses(FFrame& Stack, RESULT_DECL);
    void execUpdateFearCost(FFrame& Stack, RESULT_DECL);
};

class AKryllRepulsorCone : public AKryllRepulsor
{
    DECLARE_CLASS(AKryllRepulsorCone, AKryllRepulsor, UObject, 0x0, "WarfareGame", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 821f92c0
    UBOOL Encompasses(FVector testLoc) override; // 0x288, 821f9348
    FLOAT Angle;
    class UDrawConeComponent* ConeRenderComponent;

    void execEncompasses(FFrame& Stack, RESULT_DECL);
};

class AWarPawn : public AGamePawn
{
    DECLARE_CLASS(AWarPawn, AGamePawn, UObject, 0x805, "WarfareGame", "Pawn")

    void HandleSerpentineMovement(FVector& outDirection, FLOAT distance, const FVector& dest) override {} // 0x2dc, 82482408
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220be18
    UBOOL PlayerJumpOutCheck(FVector acceleration, FVector dir, DWORD traceFlags, UBOOL bCheckHead) override { return 0; } // 0x2ec, 82790788
    UBOOL GuessAtCover(FCoverInfo& outCover); // 821f4548
    FLOAT GetCurrentSlotPct(ACoverLink* link, INT leftSlotIdx = -1, INT rightSlotIdx = -1); // 821f4808
    void FillCoverPosInfo(ACoverLink* link, INT slotIdx, FVector fromLoc, FVector direction, FLOAT maxDistance, FCovPosInfo& out); // 821f37c8
    UBOOL ValidatePotentialCover(FVector fromLoc, FVector direction, FLOAT& outMinDotFov, FLOAT& outMaxDistanceSquared, FCovPosInfo& out); // 821f4018
    UBOOL FindCoverFromLocAndDir(FVector fromLoc, FVector direction, FLOAT fov, FLOAT maxDistance, FCovPosInfo& outCovPosInfo); // 821f2f58
    UBOOL CanPerformMantleDown(FLOAT minMantleHeight, FLOAT maxMantleHeight, FRotator testRotation); // 821f1338
    UBOOL FitCollision(); // 821f15f0
    void UpdateAimOffset(FVector2D newAimOffsetPct, FLOAT deltaTime); // 821eeba8
    UBOOL Simulate360Aiming(UBOOL bCurrentlyDoing360Aiming, FVector2D testAimOffsetPct, BYTE testCoverType, BYTE& outCoverDirection); // 821eed30
    void GetCameraNoRenderCylinder(FLOAT& radius, FLOAT& height, UBOOL bViewTarget, UBOOL bHiddenLocally); // 821fad70
    virtual void GetCoverInfo(); // 0x340, 821bdf48
    virtual void GetStreamingInfo(const FString& levelStatus); // 0x344, 821be5b0
    virtual void ReduceConstraintLimits(); // 0x348, 821f1d48
    virtual UBOOL SetCoverInfoFromSlotInfo(FCovPosInfo& out, FCoverInfo slotInfo); // 0x34c, 821f29c0
    virtual void MAT_BeginAnimControl(const TArray<UAnimSet*>& inAnimSets); // 0x350, 821f18c8
    virtual void MAT_SetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies); // 0x354, 821f19f0
    virtual void MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos); // 0x358, 821f1aa0
    virtual void MAT_FinishAnimControl(); // 0x35c, 821f1b58
    FVector eventGetPhysicalFireStartLoc(const FVector& FireOffset);
    void eventOn360AimingChangeNotify();
    void eventSetMirroredSide(UBOOL bDesiredMirrored);
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 821ee520
    void performPhysics(FLOAT deltaSeconds) override; // 0x184, 821f01c0
    void PostProcessPhysics(FLOAT deltaSeconds, const FVector& oldVelocity) override; // 0x318, 821f0458
    FVector CheckForLedges(FVector accelDir, FVector delta, FVector gravDir, INT& bCheckedFall, INT& bMustJump) override; // 0x31c, 821f0f30
    FLOAT MaxSpeedModifier() override; // 0x328, 821f0c98
    void CalcVelocity(FVector& accelDir, FLOAT deltaTime, FLOAT maxSpeed, FLOAT friction, INT bFluid, INT bBrake, INT bBuoyant) override; // 0x33c, 821eeeb0
    UBOOL IsValidTargetFor(const AController* controller) const override; // 0x28c, 821c5c20
    FLOAT GetGravityZ() override; // 0xdc, 821ee408
    void NotifyBumpLevel(const FVector& hitLocation, const FVector& hitNormal) override; // 0x148, 821ee480
    void TickSimulated(FLOAT deltaSeconds) override; // 0x154, 821f0128
    void physicsRotation(FLOAT deltaTime, FVector oldVelocity) override; // 0x324, 821f0c38
    void GetAnimControlSlotDesc(TArray<FAnimSlotDesc>& slotDescs) override; // 0x1d8, 821f1c58
    void PreviewBeginAnimControl(const TArray<class UAnimSet*>& animSets) override; // 0x1dc, 821f1d58
    void PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition) override; // 0x1e0, 821f1de8
    void PreviewSetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos) override { MAT_SetAnimWeights(slotInfos); } // 0x1e4, 821f1e68
    void PreviewFinishAnimControl() override; // 0x1e8, 821f1e78
    class UParticleSystem* GoreImpactParticle;
    FName FullBodyNodeName{NoInit};
    class UWarAnim_Slot* FullBodyNode;
    FName HeadSlotName{NoInit};
    FString DisplayName{NoInit};
    BITFIELD bUseIniCharacterName : 1;
    BITFIELD bDoingMirrorTransition : 1;
    BITFIELD bDoing360Aiming : 1;
    BITFIELD bPendingFire : 1;
    BITFIELD bDoingCoverActionAnimTransition : 1;
    BITFIELD bPlayingTransitionAnimations : 1;
    BITFIELD bSpeaking : 1;
    BITFIELD bCoveringHead : 1;
    BITFIELD bCannotRoadieRun : 1;
    BITFIELD bOverrideDeathCamLookat : 1;
    FString CharacterName{NoInit};
    BYTE SitMood;
    BYTE SpecialMove;
    BYTE ReplicatedSpecialMove;
    BYTE CoverType;
    BYTE CoverAction;
    BYTE CurrentSlotDirection;
    BYTE HelmetType;
    BYTE TriggerMeleeInterrupt;
    BYTE bSpawnABloodPool;
    BYTE ActiveReload_CurrTier;
    BYTE NeedsRevivedGUDSEvent;
    BYTE WentDownGUDSEvent;
    BYTE LastTeamNum;
    TArray<BYTE> ActionSpecialMoves{NoInit};
    TArray<BYTE> CoverActionSpecialMoves{NoInit};
    class AActor* HeadLookAtActor;
    FName HeadLookAtBoneName{NoInit};
    class AHeadTrackTarget* CurrentHeadTrackTargetActor;
    INT EffectCount;
    FVector SpecialMoveLocation;
    TArray<class UClass*> SpecialMoveClasses{NoInit};
    TArray<class UWarSpecialMove*> SpecialMoves{NoInit};
    INT SpecialMoveStatus;
    FLOAT LastBumpTime;
    FCovPosInfo AcquiredCoverInfo;
    BITFIELD bCanDoRun2Cover : 1;
    BITFIELD bCoverDebug_PlayerFOV : 1;
    BITFIELD bCoverDebug_CoverFOV : 1;
    BITFIELD bCoverDebug_CoverVolume : 1;
    BITFIELD bCoverDebug_ConsideredLinks : 1;
    BITFIELD bCoverDebug_FoundCover : 1;
    BITFIELD bCoverDebug_ValidatedCover : 1;
    BITFIELD bWeaponDebug_Accuracy : 1;
    BITFIELD bWeaponDebug_DamageRadius : 1;
    BITFIELD bQuietWeaponEquipping : 1;
    BITFIELD bIsMirrored : 1;
    BITFIELD bWantsToBeMirrored : 1;
    BITFIELD bDoWalk2IdleTransitions : 1;
    BITFIELD bCanDo360AimingInCover : 1;
    BITFIELD bIsCrawling : 1;
    BITFIELD bEnableEncroachCheckOnRagdoll : 1;
    BITFIELD bDontModifyDamage : 1;
    BITFIELD bCanDoStepsSmoothing : 1;
    BITFIELD bHealthIsRecharging : 1;
    BITFIELD bChainsawing : 1;
    BITFIELD bChargingBow : 1;
    BITFIELD bIsGore : 1;
    BITFIELD bDoingSpecialAttackMove : 1;
    BITFIELD bPlayDeathAnimations : 1;
    BITFIELD bCanPlayHeadShotDeath : 1;
    BITFIELD bHasPlayedHeadShotDeath : 1;
    BITFIELD bEnableHitReactionBoneSprings : 1;
    BITFIELD bIsTargeting : 1;
    BITFIELD bCanRoadieRun : 1;
    BITFIELD bCanCoverSlip : 1;
    BITFIELD bCanBlindFire : 1;
    BITFIELD bUsesBodyStances : 1;
    BITFIELD bSwitchingWeapons : 1;
    BITFIELD bWasInCover : 1;
    BITFIELD bIsInStationaryCover : 1;
    BITFIELD bInLitArea : 1;
    BITFIELD bKyrllEnabled : 1;
    BITFIELD bDoingMeleeAttack : 1;
    BITFIELD bWantsToMelee : 1;
    BITFIELD bRainDropsActive : 1;
    BITFIELD bShouldPlayWetFootSteps : 1;
    BITFIELD bRainCloudActive : 1;
    BITFIELD bCanDoTurnInPlaceAnim : 1;
    BITFIELD bDebugAimAttractors : 1;
    BITFIELD bSpawning : 1;
    BITFIELD bInStateReviving : 1;
    BITFIELD bKnockedDownFromExplosion : 1;
    BITFIELD bKnockedDownFromCloseRangeShot : 1;
    BITFIELD bCringeFromExplosion : 1;
    BITFIELD bAllowInventoryDrops : 1;
    BITFIELD bUsingCommLink : 1;
    BITFIELD bWantToUseCommLink : 1;
    BITFIELD bInCommLinkStance : 1;
    BITFIELD bIsConversing : 1;
    BITFIELD bWantToConverse : 1;
    BITFIELD bEnemyTargetNotify : 1;
    BITFIELD bTookFatalDamageInHead : 1;
    BITFIELD bShowFatalDeathBlood : 1;
    BITFIELD bBledOut : 1;
    BITFIELD bActiveReloadBonusActive : 1;
    BITFIELD bSavedFlash : 1;
    BITFIELD bCanPickupFactoryWeapons : 1;
    BITFIELD bBlockCamera : 1;
    BITFIELD bNotAValidFrictionTarget : 1;
    FLOAT Run2CoverMaxDist;
    FLOAT Run2CoverPerpendicularMaxDist;
    FLOAT EndEvadeRun2CoverMaxDist;
    FLOAT RoadieRun2CoverSlideDist;
    FLOAT LastCoverTime;
    FLOAT LastCoverAcquireDistanceSq;
    FLOAT LastCoverActionTime;
    FLOAT NextCoverActionTime;
    FLOAT LastHODDamageTime;
    FLOAT MovementPct;
    TArray<FLOAT> CoverMovementPct{NoInit};
    TArray<class UClass*> DefaultInventory{NoInit};
    INT DefaultHealth;
    FLOAT DefaultGroundSpeed;
    class USoundCue* HealthRechargeStartSound;
    class USoundCue* DeadBodyImpactSound;
    FLOAT DeadBodyImpactThreshold;
    FName TorsoBoneName{NoInit};
    FLOAT RechargingHealthAmount;
    FLOAT HealthRechargeDelay;
    FLOAT HealthRechargePercentPerSecond;
    class AWarPawn* KilledByPawn;
    FRotator PCRotationWhenKilled;
    FVector LocationWhenKilled;
    INT MaxAllowedDeadRagDollPawns;
    FLOAT InterruptMeleeDamageThreshold;
    FLOAT CurrentInterruptMeleeDamage;
    FLOAT AI_MeleeDamageScale;
    TArray<FLocDmgStruct> LocDmgArray{NoInit};
    class UStaticMeshComponent* HeadShotNeckGoreAttachment;
    TArray<class UStaticMesh*> HeadChunks{NoInit};
    TArray<FName> ForwardDeathAnimationList{NoInit};
    TArray<FName> BackwardDeathAnimationList{NoInit};
    TArray<FName> DangleBones{NoInit};
    TArray<FName> PhysicsBodyImpactBoneList{NoInit};
    FLOAT PhysicsImpactBlendTimeToGo;
    FLOAT PhysicsHitReactionImpulseScale;
    FLOAT PhysicsImpactBlendOutTime;
    FLOAT PhysicsImpactMassEffectScale;
    FVector2D PhysHRMotorStrength;
    FVector2D PhysHRSpringStrength;
    TArray<FPhysicsImpactRBRemap> PhysicsImpactRBRemapTable{NoInit};
    TArray<FName> PhysicsImpactSpringList{NoInit};
    TArray<FName> GoreBreakableJoints{NoInit};
    TArray<FDeadRagdollLimitScale> RagdollLimitScaleTable{NoInit};
    FLOAT TimeToScaleLimits;
    FLOAT ScaleLimitTimeToGo;
    class USkeletalMesh* GoreSkeletalMesh;
    class UPhysicsAsset* GorePhysicsAsset;
    FLOAT TimeOfDeath;
    FLOAT GibEffectsSpeedThreshold;
    FLOAT TimeBetweenGibEffects;
    class UClass* SoundGroupClass;
    FVector2D CoverProtectionFOV;
    FLOAT AimTimeAfterFiring;
    FLOAT ForcedAimTime;
    BYTE ReplicatedForcedAimTime;
    BYTE LastCoverActionAnim;
    BYTE CoverDirection;
    BYTE ReplicatedCoverDirection;
    BYTE CurrentSpeechPriority;
    FName NeckBoneName{NoInit};
    FName PelvisBoneName{NoInit};
    FName MeleeDamageBoneName{NoInit};
    FName LeftFootBoneName{NoInit};
    FName RightFootBoneName{NoInit};
    FName RightHandSocketName{NoInit};
    FName LeftHandSocketName{NoInit};
    FName HeadSocketName{NoInit};
    class UClass* AttachClass_RightHand;
    class UClass* AttachSlotClass_Holster;
    class UClass* AttachSlotClass_Belt;
    class UClass* AttachSlotClass_LeftShoulder;
    class UClass* AttachSlotClass_RightShoulder;
    TArray<FSAttachSlot> AttachSlots{NoInit};
    FLOAT BlindFirePct;
    INT NumFireTickets;
    TArray<class AController*> FireTickets{NoInit};
    FName SightBoneName{NoInit};
    TArray<class UAnimNodeAimOffset*> AimOffsetNodes{NoInit};
    TArray<class UWarAnim_Slot*> BodyStanceNodes{NoInit};
    class UWarAnim_Slot* CustomCameraAnimNode;
    FCustomCameraAnimPropertiesStruct CustomCameraAnimProperties;
    FLOAT CameraBoneMotionScale;
    FBodyStance KismetBodyStance{NoInit};
    FBodyStance BS_StartValveTurnMove{NoInit};
    FBodyStance BS_StopValveTurnMove{NoInit};
    FBodyStance BS_LoopValveTurnMove{NoInit};
    FBodyStance BS_IdleLoopValveTurnMove{NoInit};
    FBodyStance BS_Junker_Driving_Idle{NoInit};
    FBodyStance BS_Junker_Passenger_A_Idle{NoInit};
    FBodyStance BS_Junker_Passenger_B_Idle{NoInit};
    TArray<class UAnimSet*> MATAnimSets{NoInit};
    FLOAT LastCoverActionAnimUpdateTime;
    FLOAT PlayingTransitionAnimationsUpdateTime;
    FVector2D AimOffsetPct;
    INT ReplicatedAimOffsetPct;
    class AWarWeapon* SwitchOldWeapon;
    FLOAT PawnAcquireCoverFOV;
    FLOAT PawnAcquireCoverFOVRoadieRun;
    FLOAT CoverAcquireFOV;
    FLOAT RoadieRunCoverAcquireFOV;
    FLOAT CoverSnapScale;
    class ACoverLink* CurrentLink;
    FCoverInfo CachedCoverGuess;
    FLOAT LastCoverGuessTime;
    FRotator OldPawnRotation;
    INT CurrentSlotIdx;
    INT TargetSlotIdx;
    INT PreviousSlotIdx;
    INT LeftSlotIdx;
    INT RightSlotIdx;
    FLOAT CurrentSlotPct;
    FLOAT FreshCoverDirectionTime;
    TArray<class USequenceEvent*> DialogueEvents{NoInit};
    class UStaticMeshComponent* HeadSlotStaticMesh;
    FLOAT UnarmedMeleeRange;
    INT NumRainDropsToFireAtOnceSelf;
    FLOAT RainDropsIntervalSelf;
    INT NumRainDropsToFireAtOnceGround;
    FLOAT RainDropsIntervalGround;
    class AEmitter* EM_RainCloud;
    FLOAT LastShotAtTime;
    FLOAT LastTookDamageTime;
    FLOAT LastPlayedDamageSound;
    FLOAT LastWeaponStartFireTime;
    FLOAT LastWeaponEndFireTime;
    FLOAT LastWeaponBlindFireTime;
    FLOAT LastEvadeTime;
    FLOAT LastEvadeIntoWallTime;
    FLOAT MinTimeBetweenEvades;
    FVector LastInterpVectorRelativeLocation;
    class AInterpActor* LastInterpActorBase;
    FLOAT BackwardMovementSpeedPercentage;
    FLOAT LastMeleeAttackTime;
    FLOAT LastMeleeInterruptTime;
    TArray<class UWarSkelCtrl_Recoil*> RecoilNodes{NoInit};
    class USkelControlLookAt* HeadControl;
    class UWarAnim_BlendList* TroikaBlendNode;
    class UWarAnim_Mirror_Master* MirrorNode;
    class UAnimNodeSynch* SynchNode;
    class USkelControlLimb* IKCtrl_RightHand;
    class USkelControlLimb* IKCtrl_LeftHand;
    class USkelControlLimb* IKBoneCtrl_RightHand;
    class USkelControlLimb* IKBoneCtrl_LeftHand;
    class USkelControlSingleBone* IKRotCtrl_RightHand;
    class USkelControlSingleBone* IKRotCtrl_LeftHand;
    class USkelControlSingleBone* IKBoneRotCtrl_RightHand;
    class USkelControlSingleBone* IKBoneRotCtrl_LeftHand;
    TArray<FAimAttractor> AimAttractors{NoInit};
    FScreenShakeStruct Run2CoverCameraShake{NoInit};
    FLOAT Run2CoverMinCameraShakeDistSqThreshold;
    FLOAT Run2CoverMaxCameraShakeDistSqThreshold;
    class UClass* GUDDataClass;
    FDelayedSpeakLineParamStruct DelayedSpeakLineParams{NoInit};
    class UAudioComponent* CurrentlySpeakingLine;
    class UAudioComponent* FacialAudioComp;
    FLOAT PawnRotationInterpolationTime;
    FLOAT PawnRotationBlendTimeToGo;
    FTakeHitInfo LastTakeHitInfo{NoInit};
    FCanvasIcon HeadIcon;
    class UAudioComponent* ReviveBreathSound;
    class UAudioComponent* FlatLiningSound;
    class UAudioComponent* ReviveHeartbeatSound;
    class UAudioComponent* NearDeathBreathSound;
    class USoundCue* AmmoPickupSound;
    class AActor* ABloodPool;
    FLOAT TimeTilDeath;
    class AController* ControllerWhoPutMeIntoRevivingOrKilledMe;
    FLOAT TimeStampEnteredRevivingState;
    class AController* Fatal_KilledBy;
    class UClass* Fatal_DamageType;
    FVector Fatal_Momentumm;
    FVector Fatal_HitLocation;
    FName PickupFocusBoneName{NoInit};
    FName PickupFocusBoneNameKickup{NoInit};
    class AWarPointOfInterest* POI;
    class ATrigger_WheelInteraction* WheelTrigger;
    class ATrigger_LadderInteraction* LadderTrigger;
    class UParticleSystemComponent* PSC_RoadieRun;
    class UParticleSystem* PS_RoadieRun;
    class AWarPRI* WhoKilledMe;
    INT DownCount;
    INT MaxDownCount;
    FLOAT SuperDamageMultiplier;
    FLOAT TimeOfRevival;
    class ULightEnvironmentComponent* LightEnvironment;
    FBodyStance BS_HeadCoverLoop{NoInit};
    class USoundCue* LastGUDLinePlayed;
    FLOAT LastGUDLinePlayedTime;
    FLOAT GUDLineRepeatMin;
    class UMaterialInstanceConstant* MPRimShader;
    INT OwnerNoSeeCount;
    FCylinder CameraNoRenderCylinder_High;
    FCylinder CameraNoRenderCylinder_Low;
    FCylinder CameraNoRenderCylinder_High_ViewTarget;
    FCylinder CameraNoRenderCylinder_Low_ViewTarget;
    FCylinder CameraNoRenderCylinder_FlickerBuffer;
    class UParticleSystem* PS_BurnEffect;
    class UParticleSystemComponent* BurnEffectPSC;
    FLOAT MPHeadRadius;
    FVector MPHeadOffset;
    INT NumMaterialsOnGoreToSetResident;
    class UFaceFXAnimSet* FAS_Efforts;
    INT NeedsRevivedReminderCount;
    FLOAT DurationBeforeDestroyingDueToNotBeingSeen;
    FCylinder CrouchedFrictionCylinder;
    FLOAT ShootingThroughWallTraceDistance;
    class AWarPawn* DeathCamLookatPawn;
    FName DeathCamLookatBoneName{NoInit};
    FVector LocationOfEholeEmergedFrom;
    FLOAT SafeDistanceFromEholeToSpawnBloodPool;

    void execGetCameraNoRenderCylinder(FFrame& Stack, RESULT_DECL);
    void execMAT_FinishAnimControl(FFrame& Stack, RESULT_DECL);
    void execMAT_SetAnimWeights(FFrame& Stack, RESULT_DECL);
    void execMAT_SetAnimPosition(FFrame& Stack, RESULT_DECL);
    void execMAT_BeginAnimControl(FFrame& Stack, RESULT_DECL);
    void execIsReloadingWeapon(FFrame& Stack, RESULT_DECL);
    void execSetCoverInfoFromSlotInfo(FFrame& Stack, RESULT_DECL);
    void execIsDoingMove2IdleTransition(FFrame& Stack, RESULT_DECL);
    void execIsEvading(FFrame& Stack, RESULT_DECL);
    void execCanPerformMantleDown(FFrame& Stack, RESULT_DECL);
    void execFitCollision(FFrame& Stack, RESULT_DECL);
    void execIsPoppingUp(FFrame& Stack, RESULT_DECL);
    void execIsLeaning(FFrame& Stack, RESULT_DECL);
    void execReduceConstraintLimits(FFrame& Stack, RESULT_DECL);
    void execSimulate360Aiming(FFrame& Stack, RESULT_DECL);
    void execUpdateAimOffset(FFrame& Stack, RESULT_DECL);
    void execGetStreamingInfo(FFrame& Stack, RESULT_DECL);
    void execGetCoverInfo(FFrame& Stack, RESULT_DECL);
    void execFillCoverPosInfo(FFrame& Stack, RESULT_DECL);
    void execValidatePotentialCover(FFrame& Stack, RESULT_DECL);
    void execFindCoverFromLocAndDir(FFrame& Stack, RESULT_DECL);
    void execGuessAtCover(FFrame& Stack, RESULT_DECL);
    void execIsInCover(FFrame& Stack, RESULT_DECL);
    void execGetCurrentSlotPct(FFrame& Stack, RESULT_DECL);
};

class APawn_Infantry : public AWarPawn
{
    DECLARE_CLASS(APawn_Infantry, AWarPawn, UObject, 0x805, "WarfareGame", "Pawn")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220d3b0
    BYTE RemoveHelmet;
    BYTE RemoveHelmet2;
    class UStaticMeshComponent* HeadSlotStaticMesh2;
    BITFIELD bHasHelmetOn : 1;
};

class APawn_COGGear : public APawn_Infantry
{
    DECLARE_CLASS(APawn_COGGear, APawn_Infantry, UObject, 0x4, "WarfareGame", "Pawn")

};

class APawn_COGDom : public APawn_COGGear
{
    DECLARE_CLASS(APawn_COGDom, APawn_COGGear, UObject, 0x4, "WarfareGame", "Pawn")

    FLOAT DomAIHitPoints;
    FLOAT RatioOfDefaultToSimulatedHP;
};

class APawn_COGMarcus : public APawn_COGGear
{
    DECLARE_CLASS(APawn_COGMarcus, APawn_COGGear, UObject, 0x4, "WarfareGame", "Pawn")

};

class APawn_GeistCorpser : public AWarPawn
{
    DECLARE_CLASS(APawn_GeistCorpser, AWarPawn, UObject, 0x4, "WarfareGame", "Pawn")

    INT StompAttackDamage;
    FLOAT StompAttackRadius;
    INT StabAttackDamage;
    FLOAT StabAttackRadius;
    INT ScreamAttackDamage;
    BITFIELD bBellyIsHurtable : 1;
    BITFIELD bMouthIsHurtable : 1;
    BITFIELD bMouthPOIHasEnabled : 1;
    BITFIELD bBellyPOIHasEnabled : 1;
    BITFIELD bDoPOIHelp : 1;
    BITFIELD bIsInCombat : 1;
    BITFIELD bTookDamage : 1;
    BITFIELD bInitialized : 1;
    class UStaticMeshComponent* ObstructionComponent;
    FLegAttack AttackingLegs[6];
    FLegAttack LastAttackingLegs[6];
    BYTE StopStabAttackCount;
    TArray<FLegIKInfo> LegsIKInfo{NoInit};
    FName AnimStabIntro_Start{NoInit};
    FName AnimStabIntro_Loop{NoInit};
    FName AnimStabIntro_End{NoInit};
    FName AnimStab_Loop{NoInit};
    FName AnimStabOutro_Start{NoInit};
    FName AnimStabOutro_Loop{NoInit};
    FName AnimStabOutro_End{NoInit};
    FName AnimStabBody_Intro{NoInit};
    FName AnimStabBody_Hold{NoInit};
    FName AnimStabBody_Outro{NoInit};
    TArray<class AWarAI_Corpser_Encroacher*> Encroachers{NoInit};
    INT MouthDamageThreshold;
    INT MouthDamageTaken;
    INT BellyDamageThreshold;
    INT BellyDamageTaken;
    FVector2D BellyResetTime;
    FBodyStance BS_MouthOpen{NoInit};
    class AWarPointOfInterest* MouthPOI;
    class AWarPointOfInterest* BellyPOI;
    FLOAT TimeUntilPOIHelpStarts;
    FScreenShakeStruct ScreamCamShake{NoInit};
    FScreenShakeStruct StabCamShake{NoInit};
    FScreenShakeStruct StompCamShake{NoInit};
    TArray<FLegAttackPattern> Patterns{NoInit};
    INT PatternIdx;
    INT PatternLegIdx;
    TArray<FCorpserStageInfo> Stages{NoInit};
    BYTE CurrentStageIndex;
    TArray<FAttackZoneInfo> AttackZones{NoInit};
    FVector TrailStart;
    FVector TrailEnd;
    FVector TrailSegment;
    class AActor* TrailWall;
    INT NumSegments;
    FLOAT CorpserPath_Width;
    FLOAT CorpserPath_Length;
    FLOAT CorpserPath_Offset;
    FVector CorpserPath_Dir;
};

class APawn_GeistReaver : public AWarPawn
{
    DECLARE_CLASS(APawn_GeistReaver, AWarPawn, UObject, 0x5, "WarfareGame", "Pawn")

    class AWarPawn* Driver;
    class UClass* DriverClass;
    FName DriverSocket{NoInit};
    class UClass* GunnerClass;
    class AWarPawn* Gunner;
    FName GunnerSocket{NoInit};
};

class APawn_GeistWretch : public AWarPawn
{
    DECLARE_CLASS(APawn_GeistWretch, AWarPawn, UObject, 0x5, "WarfareGame", "Pawn")

    void MarkEndPoints(class ANavigationPoint* endAnchor, class AActor* goal, const FVector& goalLocation) override; // 0x30c, 821f7ba8
    BITFIELD bWaitForKnockOff : 1;
    BITFIELD bSuicidal : 1;
    BITFIELD bFleshTimer : 1;
    class AWarPawn* Victim;
    FLOAT LeapSpeed;
    FVector ReplicatedFloor;
};

class AWarProjectile : public AProjectile
{
    DECLARE_CLASS(AWarProjectile, AProjectile, UObject, 0x4, "WarfareGame", "Weapon")

    INT InnerCoreDamage;
    INT InnerCoreDamageAI;
    INT InnerCoreDamageRadius;
    FLOAT OuterCoreDamage;
    FLOAT OuterCoreDamageAI;
    INT OuterCoreDamageRadius;
    FLOAT KnockDownRadius;
    BITFIELD bSuppressAudio : 1;
};

class AProj_Grenade : public AWarProjectile
{
    DECLARE_CLASS(AProj_Grenade, AWarProjectile, UObject, 0x5, "WarfareGame", "Weapon")

    virtual void RunPhysicsSimulationTilEnd(FLOAT grenadeLifeSpan); // 0x288, 821f1f88
    void physProjectile(FLOAT deltaTime, INT iterations) override; // 0x188, 821f1f00
    BITFIELD bPerformGravity : 1;
    BITFIELD bIsSimulating : 1;
    BITFIELD bHitPhysicsVolume : 1;
    BITFIELD bDoExploCameraShake : 1;
    BITFIELD bHasExploded : 1;
    BITFIELD bFreeze : 1;
    FLOAT GravityScale;
    INT MaxBounceCount;
    class UPrimitiveComponent* Mesh;
    class UParticleSystemComponent* PSC_SmokeTrail;
    FScreenShakeStruct ExploShake{NoInit};
    FLOAT ExploShakeInnerRadius;
    FLOAT ExploShakeOuterRadius;
    INT BounceCount;
    FLOAT VelocityDampingFactor;
    FLOAT Bounciness;
    FLOAT StopSimulatingVelocityThreshhold;
    class UAudioComponent* InFlightSound;
    class USoundCue* InFlightSoundTemplate;
    class USoundCue* GrenadeAttachingToFoeSound;
    class USoundCue* BeepBeepAboutToExplodeSound;
    FLOAT TimeBeforeBeep;
    FLOAT TimeAfterBeep;
    FMeleeVictimInfo MeleeVictim{NoInit};

    void execRunPhysicsSimulationTilEnd(FFrame& Stack, RESULT_DECL);
};

class AWarRemoteSpeaker : public AReplicationInfo
{
    DECLARE_CLASS(AWarRemoteSpeaker, AReplicationInfo, UObject, 0x1, "WarfareGame", "Engine")

    class UClass* GUDDataClass;
    BITFIELD bSpeaking : 1;
    FRemoteSpeakerDelayedLine DelayedLineParams{NoInit};
    class UAudioComponent* CurrentlySpeakingLine;
    INT TeamIndex;
    BITFIELD bEnabled : 1;
};

class ARemoteSpeaker_COGAnya : public AWarRemoteSpeaker
{
    DECLARE_CLASS(ARemoteSpeaker_COGAnya, AWarRemoteSpeaker, UObject, 0x0, "WarfareGame", "Engine")

};

class ARemoteSpeaker_Generic : public AWarRemoteSpeaker
{
    DECLARE_CLASS(ARemoteSpeaker_Generic, AWarRemoteSpeaker, UObject, 0x0, "WarfareGame", "Engine")

};

class USeqAct_AddObjective : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AddObjective, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205178
    FName ObjectiveName{NoInit};
    FString ObjectiveDesc{NoInit};
    BITFIELD bNotifyPlayer : 1;
};

class USeqAct_AIAssignRoute : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_AIAssignRoute, USeqAct_Latent, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override {} // 0x10c, 82482408
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82354e10
    BITFIELD bMoveImmediately : 1;
    BITFIELD bForceClearTether : 1;
    BITFIELD : 0;
    BYTE RouteDirection;
};

class USeqAct_AIFactory : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AIFactory, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL CanSpawnAtLocation(FVector& chkLocation, FVector chkExtent, class AActor* spawnPointActor); // 82203188
    virtual void NotifySpawnerDisabled(class AWarSpawner* spawner); // 0x12c, 82205088
    void Activated() override; // 0x10c, 822045b8
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 822046f0
    void DeActivated() override; // 0x110, 82204f80
    void PostEditChange(UProperty* property) override; // 0x44, 82201ec0
    void PostLoad() override; // 0x1c, 82201d98
    void UpdateDynamicLinks() override; // 0x11c, 82202390
    TArray<FName> InventoryTypeNames{NoInit};
    TArray<FAISpawnInfo> SpawnSets{NoInit};
    TArray<FAITypeInfo> SpawnInfo{NoInit};
    TArray<FAISpawnInfo> PresetSpawnSets{NoInit};
    TArray<class AActor*> SpawnPoints{NoInit};
    BITFIELD bAllSpawned : 1;
    BITFIELD bAllDead : 1;
    BITFIELD bAbortSpawns : 1;
    BITFIELD bSuppressAllDead : 1;
    BITFIELD bActivatedDeadLink : 1;
    BITFIELD bMoveInterruptable : 1;
    BITFIELD bForceMoveToSpawnLocation : 1;
    BITFIELD bEnableEncroachCheckOnRagdoll : 1;
    BITFIELD bUseDamageForKillAll : 1;
    INT DeadCount;
    INT ActivateDeadLinkCount;
    BYTE MoveAssignment;
    BYTE CoverAssignment;
    BYTE SpawnPointSelectionMethod;
    TArray<class AActor*> MoveTargets{NoInit};
    INT MoveTargetIdx;
    TArray<class ACoverGroup*> CoverGroups{NoInit};
    INT CoverGroupIdx;
    FLOAT TeleportDistance;
    FLOAT TeleportZDistance;

    void execCanSpawnAtLocation(FFrame& Stack, RESULT_DECL);
    void execNotifySpawnerDisabled(FFrame& Stack, RESULT_DECL);
};

class USeqAct_AIMove : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AIMove, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82207508
    void DeActivated() override; // 0x110, 821fd818
    void PreActorHandle(class AActor* actor) override; // 0x128, 82207428
    FLOAT TetherDistance;
    BYTE RouteDirection;
    TArray<class AActor*> MoveTargets{NoInit};
    TArray<class AActor*> FocusTarget{NoInit};
    BITFIELD bInterruptable : 1;
    BITFIELD bClearTetherOnArrival : 1;
    TArray<class AWarAI_Drone*> AITargets{NoInit};

    void execReachedGoal(FFrame& Stack, RESULT_DECL);
};

class USeqAct_AISetTetherDist : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AISetTetherDist, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void DeActivated() override; // 0x110, 821fd900
    FLOAT TetherDistance;
    class AActor* TetherActor;
};

class USeqAct_AIShootAtTarget : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AIShootAtTarget, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

};

class AWarPlayerCamera : public ACamera
{
    DECLARE_CLASS(AWarPlayerCamera, ACamera, UObject, 0x0, "WarfareGame", "Camera")

    void PreventCameraPenetration(class APawn* p, FVector& worstLocation, FVector& desiredLocation, FLOAT deltaTime, FLOAT& distBlockedPct, FLOAT cameraExtentScale, UBOOL bSingleRayOnly); // 821ae828
    FLOAT AdjustFOVForViewport(FLOAT inHorizFOV, class APawn* cameraTargetPawn); // 821af3a8
    FLOAT GetWarCamFOV(class APawn* cameraTargetPawn); // 821b1568
    FVector GetEffectiveFocusLoc(FVector& camLoc, FVector& focusLoc, FVector& viewOffset); // 821aecc0
    void EndTurn(); // 821b14f8
    void AdjustToFocusPoint(class APawn* p, FLOAT deltaTime, FVector& camLoc, FRotator& camRot); // 821b07d8
    void AdjustToFocusPointKeepingTargetInView(class APawn* p, FLOAT deltaTime, FVector& camLoc, FRotator& camRot, FVector& viewOffset); // 821b0ee8
    void PlayerUpdateCameraNative(class APawn* p, FLOAT deltaTime, FTViewTarget& outVT); // 821af800
    BITFIELD bResetCameraInterpolation : 1;
    BITFIELD bUseForcedCamFOV : 1;
    BITFIELD bFocusPointSet : 1;
    BITFIELD bDoingACameraTurn : 1;
    BITFIELD bTurnAlignTargetWhenFinished : 1;
    BITFIELD bCamDebug : 1;
    FVector LastActualCameraOrigin;
    FLOAT WorstLocBlockedPct;
    FLOAT WorstLocPenetrationExtentScale;
    FLOAT PenetrationBlendOutTime;
    FLOAT PenetrationBlendInTime;
    FLOAT PenetrationBlockedPct;
    FLOAT PenetrationExtentScale;
    FVector LastActualOriginOffset;
    FRotator LastActualCameraOriginRot;
    FLOAT OriginOffsetInterpSpeed;
    FVector LastViewOffset;
    FLOAT LastCamFOV;
    FLOAT ForcedCamFOV;
    class UWarCameraMode* WarCamDefault;
    class UWarCameraMode* WarCamCover;
    class UWarCameraMode* WarCamCoverTargeting;
    class UWarCameraMode* WarCamCoverTargetingGrenade;
    class UWarCameraMode* WarCamCrouch;
    class UWarCameraMode* WarCamRoadie;
    class UWarCameraMode* WarCamTargeting;
    class UWarCameraMode* WarCamTargetingGrenade;
    class UWarCameraMode* WarCamDeath;
    class UWarCameraMode* WarCamVehicle;
    class UWarCameraMode* WarCamVehicleTurret;
    class UWarCameraMode* WarCamVehicleTurretTargeting;
    class UWarCameraMode* WarCamTurret;
    class UWarCameraMode* WarCamTurretTargeting;
    class UWarCameraMode* WarCamCorpserEncounter;
    class UWarCameraMode* CustomDefaultCamMode;
    class UWarCameraModifier* WarCamMod_CameraBone;
    class UWarCamMod_ScreenShake* WarCamMod_ScreenShake;
    class UWarCameraMode* CurrentCamMode;
    FLOAT LastHeightAdjustment;
    FLOAT LastPitchAdjustment;
    FLOAT LastYawAdjustment;
    FLOAT LeftoverPitchAdjustment;
    FLOAT Focus_BackOffStrength;
    FLOAT Focus_StepHeightAdjustment;
    INT Focus_MaxTries;
    FLOAT Focus_FastAdjustKickInTime;
    FLOAT LastFocusChangeTime;
    FVector LastFocusPointLoc;
    FCamFocusPoint FocusPoint{NoInit};
    FLOAT TurnCurTime;
    INT TurnStartAngle;
    INT TurnEndAngle;
    FLOAT TurnTotalTime;
    FLOAT TurnDelay;
    INT LastPostCamTurnYaw;
    INT DirectLookYaw;
    BITFIELD bDoingDirectLook : 1;
    FLOAT DirectLookInterpSpeed;
    FLOAT WorstLocInterpSpeed;
    FVector LastWorstLocationLocal;
    FRotator LastPreModifierCameraRot;
    FLOAT SpectatorCameraRotInterpSpeed;
    TArray<FPenetrationAvoidanceFeeler> PenetrationAvoidanceFeelers{NoInit};
    class AEmit_CameraBlood* CameraBloodEmitter;

    void execPreventCameraPenetration(FFrame& Stack, RESULT_DECL);
    void execAdjustFOVForViewport(FFrame& Stack, RESULT_DECL);
    void execGetWarCamFOV(FFrame& Stack, RESULT_DECL);
    void execAdjustToFocusPoint(FFrame& Stack, RESULT_DECL);
    void execAdjustToFocusPointKeepingTargetInView(FFrame& Stack, RESULT_DECL);
    void execGetEffectiveFocusLoc(FFrame& Stack, RESULT_DECL);
    void execEndTurn(FFrame& Stack, RESULT_DECL);
    void execPlayerUpdateCameraNative(FFrame& Stack, RESULT_DECL);
};

class USeqAct_ChapterComplete : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ChapterComplete, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    virtual UBOOL CanFire(); // 0x12c, 82208270
    BYTE ChapterCompleted;

    void execCanFire(FFrame& Stack, RESULT_DECL);
};

class UWarTypes : public UObject
{
    DECLARE_CLASS(UWarTypes, UObject, UObject, 0x0, "WarfareGame", "Engine")

};

class USeqAct_ClearObjectives : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ClearObjectives, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205178
};

class USeqAct_CompleteObjective : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CompleteObjective, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205178
    FName ObjectiveName{NoInit};
    BITFIELD bAborted : 1;
    BITFIELD bNotifyPlayer : 1;
};

class USeqAct_CompleteWave : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CompleteWave, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205178
    FName WaveName{NoInit};
    BITFIELD bAborted : 1;
};

class USeqAct_ControlBackupLoadingMovie : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ControlBackupLoadingMovie, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82206a38
    BITFIELD bPauseAfterDisable : 1;
};

class USeqAct_ControlGearsMovie : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ControlGearsMovie, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82206588
    FString MovieName{NoInit};
};

class UUIScene_BaseHudScene : public UUIScene
{
    DECLARE_CLASS(UUIScene_BaseHudScene, UUIScene, UObject, 0x0, "WarfareGame", "Engine")

    void Tick(FLOAT deltaTime) override; // 0x1a8, 8218e8d8
    FLOAT PriorityLevel;
    FLOAT FadeInTime;
    FLOAT FadeOutTime;
    FLOAT InactiveFadeValue;
    BITFIELD bTickWhenHidden : 1;
    FLOAT FadeDestination;
    FLOAT FadeTime;
    class UUIScene* AdminMenuScene;
    class UUIScene* ConfirmationScene;
    class UUIScene* StatsScene;
    BITFIELD bSceneReady : 1;
    class UUIScene* OpenedStatScene;
    class UUIScene* OpenedHostOptionsScene;
};

class UUIScene_PathChoice : public UUIScene_BaseHudScene
{
    DECLARE_CLASS(UUIScene_PathChoice, UUIScene_BaseHudScene, UObject, 0x0, "WarfareGame", "Engine")

    FScriptDelegate __OnResults__Delegate{NoInit};
    FScriptDelegate __OnSceneClose__Delegate{NoInit};
    FScriptDelegate __OnFadeOutCompleted__Delegate{NoInit};
};

class USeqAct_DisplayPathChoice : public USequenceAction
{
    DECLARE_CLASS(USeqAct_DisplayPathChoice, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82208128
    FString TitleMarkup{NoInit};
    FString LeftDescMarkup{NoInit};
    FString RightDescMarkup{NoInit};
    BITFIELD bIsDone : 1;
    BITFIELD bIsLeftChoiceResult : 1;
    class UUIScene* PathChoiceScene;
};

class USeqAct_DummyWeaponFire : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_DummyWeaponFire, USeqAct_Latent, UObject, 0x0, "WarfareGame", "Engine")

    void AlignWeaponMuzzleToActor(class AActor* alignTo, class AActor* aimAt); // 82205b80
    void SpawnDummyWeapon(class AActor* originActor, class AActor* targetActor); // 82205df0
    void Activated() override; // 0x10c, 82205f88
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82206198
    void DeActivated() override; // 0x110, 82206460
    void CleanUp() override; // 0xfc, 82206518
    INT ShotsToFire;
    BITFIELD bShootUntilStopped : 1;
    BITFIELD bStopped : 1;
    BITFIELD bFinished : 1;
    BITFIELD bSuppressMuzzleFlash : 1;
    BITFIELD bSuppressTracers : 1;
    BITFIELD bSuppressImpactFX : 1;
    BITFIELD bSuppressAudio : 1;
    FLOAT InaccuracyDegrees;
    class UClass* WeaponClass;
    BYTE FiringMode;
    class AWarWeapon* SpawnedWeapon;
    FLOAT RemainingFireTime;
    INT ShotsFired;
    class ADummyWeaponFireActor* ReplicatedActor;

    void execAlignWeaponMuzzleToActor(FFrame& Stack, RESULT_DECL);
    void execSpawnDummyWeapon(FFrame& Stack, RESULT_DECL);
};

class USeqAct_FailObjective : public USequenceAction
{
    DECLARE_CLASS(USeqAct_FailObjective, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205178
    FName ObjectiveName{NoInit};
    BITFIELD bAborted : 1;
    BITFIELD bNotifyPlayer : 1;
};

class USeqAct_GetPlayerTeam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetPlayerTeam, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82200060
};

class USeqAct_GetTeammate : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetTeammate, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override {}   // 0x10c, 82482408, the console fires no output
    void DeActivated() override {} // 0x110, 82482408
    TArray<class UClass*> RequiredInventory{NoInit};
};

class USeqAct_KillPlayers : public USequenceAction
{
    DECLARE_CLASS(USeqAct_KillPlayers, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82207158
    BITFIELD bShouldGib : 1;
    BITFIELD bKillPlayers : 1;
    BITFIELD bKillEnemies : 1;
    BITFIELD bKillFriends : 1;
};

class USeqAct_ModifyDifficulty : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ModifyDifficulty, USequenceAction, UObject, 0x4, "WarfareGame", "Game")

    void PostEditChange(UProperty* property) override; // 0x44, 821bce90
    FAttributeRatingStruct AcurracyMultiplierValues{NoInit};
    FAttributeRatingStruct HealthMultiplierValues{NoInit};
    FAttributeRatingStruct AcquisitionTimeMultiplierValues{NoInit};
    INT HealthRating;
    INT AccuracyRating;
    INT AcquisitionTimeRating;
};

class USeqAct_NotifyCoopSplit : public USequenceAction
{
    DECLARE_CLASS(USeqAct_NotifyCoopSplit, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82207708
};

class USeqAct_PlayCinematic : public USequenceAction
{
    DECLARE_CLASS(USeqAct_PlayCinematic, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82200af0
};

class USeqAct_PrecacheResources : public USequenceAction
{
    DECLARE_CLASS(USeqAct_PrecacheResources, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82200a70
};

class USeqAct_RainCloudTurnOnOff : public USequenceAction
{
    DECLARE_CLASS(USeqAct_RainCloudTurnOnOff, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

};

class USeqAct_RainDropsGroundTurnOnOff : public USequenceAction
{
    DECLARE_CLASS(USeqAct_RainDropsGroundTurnOnOff, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

};

class USeqAct_RainDropsSelfTurnOnOff : public USequenceAction
{
    DECLARE_CLASS(USeqAct_RainDropsSelfTurnOnOff, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

};

class USeqAct_SetGUDSFrequency : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetGUDSFrequency, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82206d58
    FLOAT GlobalFrequencyMultiplier;
};

class AWarAI_Drone : public AAIController
{
    DECLARE_CLASS(AWarAI_Drone, AAIController, UObject, 0x4, "WarfareGame", "AI")

    UBOOL IsPlayerController() override { return 0; } // 0x2a8, 82790788
    FVector DesiredDirection() override { return AController::DesiredDirection(); } // 0x2fc, 821a8978
    UBOOL Tick(FLOAT deltaSeconds, INT tickType) override; // 0x10c, 821aa970
    void RouteCache_Empty() override; // 0x28c, 821abeb0
    void RouteCache_AddItem(ANavigationPoint* nav) override; // 0x290, 821abb40
    void RouteCache_InsertItem(ANavigationPoint* nav, INT idx) override; // 0x294, 821abba8
    void RouteCache_RemoveIndex(INT idx, INT count) override; // 0x29c, 821abc98
    UBOOL CanSee(APawn* other, UBOOL bMaySkipChecks) override; // 821acb50
    UBOOL WantsLedgeCheck() override; // 0x2d8, 821a8968
    void UpdatePawnRotation() override; // 0x2f0, 821ac040
    void ClearCrossLevelPaths(ULevel* level) override; // 0x31c, 821ab7c0
    virtual void AddNoiseError(FVector& location); // 0x324, 821a9e90
    void rePollMoveToward() override; // 0x320, 821abf88
    void InterpEnemyLocation(INT idx); // 821aaa18
    void SetKnownEnemyInfo(INT enemyIdx, AWarPawn* enemy, FVector enemyLocation); // 821aa740
    FVector GetEnemyLocationByIndex(INT idx, BYTE locationType); // 821aaec8
    FVector GetFireTargetLocation(BYTE locationType); // 821aad08
    FVector GetEnemyLocation(APawn* testPawn, BYTE locationType); // 821aae08
    UBOOL HasEnemyWithinDistance(FLOAT distance, INT& outIdx, UBOOL exact); // 821aba20
    UBOOL IsEnemyVisibleByIndex(INT idx); // 821aa908
    UBOOL UpdateEnemyInfo(INT idx, BYTE type, FName eventName); // 821aa150
    UBOOL CheckToSeeEnemy(AWarPawn* enemy); // 821accf8
    void RouteCache_RemoveItem(ANavigationPoint* nav) override; // 0x298, 821abc30
    // whether the slot is there, enabled and usable for the ai
    static UBOOL IsValidCover(const FCoverInfo& testCover); // 821ac2b0
    UBOOL HasValidCover(); // 821ac240
    UBOOL IsWithinCoverGroup(FCoverInfo testCover); // 821a98e0
    UBOOL GetNavigationPointsNear(FVector chkLocation, FLOAT chkDistance, TArray<ANavigationPoint*>& nodes); // 821ac4a8
    UBOOL GetPlayerCover(AWarPawn* chkPlayer, FCoverInfo& outCover, UBOOL bCanGuess); // 821ab8b0
    UBOOL IsCoverExposedToAnEnemy(FCoverInfo testCover, APawn* testEnemy, UBOOL bActualLocation); // 821ad360
    void AdjustMarkerRating(ACoverSlotMarker* marker, FLOAT bestRating, FLOAT& rating); // 821a9968
    FLOAT ReduceCoverRating(FLOAT rating, FCoverInfo testCover, ACoverGroup* group); // 821ad6a0
    UBOOL FindCover(BYTE type, AActor* goalActor, FCoverInfo& outCover); // 821ab058
    void FindSquadPosition(AController* leader, INT posIdx); // 821ab438
    UBOOL eventAddEnemy(class APawn* NewEnemy, FName BroadcastSquad, UBOOL bForceNotice, UBOOL bSkipBroadcast);
    UBOOL eventCanRun2Cover();
    UBOOL eventGetCoverAction(const FCoverInfo& ChkCover, class AActor* ChkTarget, BYTE Type, UBOOL bAnyAction, UBOOL bTest, FName DebugTag);
    FLOAT eventGetDistanceFromSquadLeader(const FVector& TestLocation);
    void eventNotifyEnemyBecameVisible(INT EnemyIdx, FLOAT TimeSinceSeen);
    void eventNotifyEnemyHeard(INT EnemyIdx, FName NoiseType);
    void eventNotifyEnemySeen(INT EnemyIdx);
    void eventNotifyLostEnemyVisibility(INT EnemyIdx);
    FLOAT AdjustToSlotTime;
    BYTE PerceptionMood;
    BYTE CombatMood;
    BYTE PendingCoverAction;
    BYTE OldCoverType;
    BYTE RouteDirection;
    BYTE EmergeSpecialMove;
    BYTE QueuedSpecialmove;
    TArray<FPlayerInfo> EnemyList{NoInit};
    TArray<FDelayUpdateInfo> DelayUpdateList{NoInit};
    TArray<class AActor*> TargetList{NoInit};
    class ATurret* CurrentTurret;
    BITFIELD bIgnoreFlank : 1;
    BITFIELD bWantsLedgeCheck : 1;
    BITFIELD bAlwaysHear : 1;
    BITFIELD bAcquireNewCover : 1;
    BITFIELD bCoverSucks : 1;
    BITFIELD bIgnoreFireLinks : 1;
    BITFIELD bTurtle : 1;
    BITFIELD bShouldRoadieRun : 1;
    BITFIELD bReevaluatePath : 1;
    BITFIELD bReachedMoveGoal : 1;
    BITFIELD bMoveGoalInterruptable : 1;
    BITFIELD bSkipPathFind : 1;
    BITFIELD bMovingToGoal : 1;
    BITFIELD bReachedCover : 1;
    BITFIELD bMovingToCover : 1;
    BITFIELD bReachedTurret : 1;
    BITFIELD bMovingToTether : 1;
    BITFIELD bReachedTether : 1;
    BITFIELD bShouldRun2Cover : 1;
    BITFIELD bWeaponIsFiring : 1;
    BITFIELD bDynamicTether : 1;
    BITFIELD bMovingToSquadLeader : 1;
    BITFIELD bKeepTether : 1;
    BITFIELD bTetherIsCoverGoal : 1;
    BITFIELD bTeleportOnTetherFailure : 1;
    BITFIELD bSpawnerTetherInterruptable : 1;
    BITFIELD bFailedToFireFromCover : 1;
    BITFIELD bFailedToFireFromOpen : 1;
    BITFIELD bFailedToMoveToEnemy : 1;
    BITFIELD bUseFireTickets : 1;
    BITFIELD bAILogging : 1;
    BITFIELD bDrawAIDebug : 1;
    BITFIELD bDrawAIDebug_Range : 1;
    BITFIELD bDrawAIDebug_Enemy : 1;
    BITFIELD bDrawAIDebug_CoverGroups : 1;
    BITFIELD bAILogToWindow : 1;
    BITFIELD bAllowCombatTransitions : 1;
    FLOAT TimeLastHadContactWithEnemy;
    FLOAT LastFireTime;
    FLOAT LastGrenadeTime;
    FLOAT GrenadeChanceScale;
    FLOAT WeaponAimDelay;
    TArray<FName> WaitEvents{NoInit};
    FLOAT EnemyDistance_Short;
    FLOAT EnemyDistance_Medium;
    FLOAT EnemyDistance_Long;
    FLOAT EnemyDistance_Melee;
    FLOAT GrenAwarnessDistance;
    FLOAT GrenAwarnessDelay;
    FLOAT FriendlyDistance_Medium;
    FLOAT Response_MinEnemySeenTime;
    FLOAT Response_MinEnemyHearTime;
    FLOAT Response_MinEnemyHurtTime;
    FLOAT Response_EnemyTooLongNoSeeTime;
    FCoverInfo Cover;
    FCoverInfo CoverGoal;
    FCoverInfo LastCover;
    TArray<class ACoverGroup*> CoverGroupList{NoInit};
    FLOAT MaxCoverSearchDist;
    class AActor* FearActor;
    FVector FearLocation;
    class AActor* FireTarget;
    TArray<FCommandInfo> ActiveSquadAction{NoInit};
    class AWarSquadFormation* SquadFormation;
    class AActor* CommandActor;
    FLOAT ActiveReloadAttemptPct;
    FLOAT ActiveReloadSweetPct;
    FLOAT ActiveReloadJamPct;
    class AActor* MoveGoal;
    FVector MovePoint;
    class AActor* MoveFocus;
    FLOAT MoveOffset;
    class APawn* StepAsideGoal;
    FVector PreStepAsideLocation;
    FLOAT MaxStepAsideDist;
    FLOAT LastObstructionTime;
    FLOAT ExtraPathCost;
    class AFileLog* AILogFile;
    class UClass* CombatAction;
    TArray<class UClass*> CombatSpectrum{NoInit};
    class UClass* DefaultAction;
    FLOAT LastActionTransitionTime;
    FLOAT NextFlankAllowedTime;
    FLOAT LastShotAtTime;
    FLOAT LastChangeSlotTime;
    FLOAT LastRun2CoverTime;
    FLOAT LastSecondaryActionTime;
    class AActor* SearchTarget;
    FVector SearchPoint;
    FLOAT SearchStartTime;
    FLOAT LastPeekTime;
    FLOAT LastFireFromCoverTime;
    FLOAT LastAnimTransitionTime;
    FLOAT DamageReceivedInAction;
    FLOAT LastDamageReceivedTime;
    FLOAT MinDamageReceivedTime;
    FLOAT ChanceToCoverUnderFire;
    FLOAT ChanceToEvadeGrenade;
    FLOAT ChanceToBeSuprisedByFlank;
    FLOAT InterpEnemyLocSpeed;
    INT BurstFireCount;
    FLOAT BurstFireDelay;
    INT RemainingBurstFireCount;
    FLOAT TargetAquisitionTime;
    FLOAT AI_Base_Acc_Standing;
    FLOAT AI_Base_Acc_BlindFire;
    FLOAT AI_Base_Acc_Target;
    FLOAT AI_mod_Acc_Move;
    FLOAT AI_mod_Acc_TargMove;
    FLOAT AI_mod_Acc_Evade;
    FLOAT AI_mod_Acc_BriefVisibility;
    FLOAT AI_mod_Acc_BriefAcquire;
    FLOAT AI_modrng_Short;
    FLOAT AI_modrng_Medium;
    FLOAT AI_modrng_Long;
    class AActor* TetherActor;
    FLOAT DesiredTetherDistance;
    FLOAT TetherDistance;
    class AActor* TetherFocus;
    FLOAT TetherPersistDuration;
    FLOAT TetherAcquireTime;
    class ARoute* RouteMoveGoal;
    INT RouteIndex;
    class USeqAct_AIMove* MoveAction;
    FVector Debug_ViewLoc;
    FVector Debug_EnemyViewLoc;
    FRotator Debug_ViewRot;
    FRotator Debug_StepRot;
    FVector Debug_StepLoc;
    FLOAT DebugSearchRadius;
    FVector DebugSearchLocation;
    TArray<FName> AILogFilter{NoInit};
    class APawn* TargetedEnemy;
    FLOAT StumbleDownFromCloseRangeShotDistance;
    class AActor* SearchGoalActor;
    INT SearchIndex;
    BITFIELD bSkipMinMoveDistCheck : 1;
    class ACoverSlotMarker* Run2CoverMarker;
    class AActor* SpecialMoveAlignActor;
    class AWarPawn* MyWP;

    void execIsWithinTether(FFrame& Stack, RESULT_DECL);
    void execAdjustToSlot(FFrame& Stack, RESULT_DECL);
    void execGetPlayerCover(FFrame& Stack, RESULT_DECL);
    void execReduceCoverRating(FFrame& Stack, RESULT_DECL);
    void execIsCoverExposedToAnEnemy(FFrame& Stack, RESULT_DECL);
    void execAdjustMarkerRating(FFrame& Stack, RESULT_DECL);
    void execFindSquadPosition(FFrame& Stack, RESULT_DECL);
    void execFindCover(FFrame& Stack, RESULT_DECL);
    void execIsWithinCoverGroup(FFrame& Stack, RESULT_DECL);
    void execHasValidCover(FFrame& Stack, RESULT_DECL);
    void execIsValidCover(FFrame& Stack, RESULT_DECL);
    void execIsMeleeRange(FFrame& Stack, RESULT_DECL);
    void execGetEnemyLocationByIndex(FFrame& Stack, RESULT_DECL);
    void execGetEnemyLocation(FFrame& Stack, RESULT_DECL);
    void execGetFireTargetLocation(FFrame& Stack, RESULT_DECL);
    void execSetKnownEnemyInfo(FFrame& Stack, RESULT_DECL);
    void execUpdateEnemyInfo(FFrame& Stack, RESULT_DECL);
    void execInterpEnemyLocation(FFrame& Stack, RESULT_DECL);
    void execCheckToSeeEnemy(FFrame& Stack, RESULT_DECL);
    void execHasEnemyWithinDistance(FFrame& Stack, RESULT_DECL);
    void execIsEnemyVisibleByIndex(FFrame& Stack, RESULT_DECL);
    void execGetNavigationPointsNear(FFrame& Stack, RESULT_DECL);
    void execPollAdjustToSlot(FFrame& Stack, RESULT_DECL);
};

class USeqAct_Speak : public USeqAct_PlaySound
{
    DECLARE_CLASS(USeqAct_Speak, USeqAct_PlaySound, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82200d60
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82201168
    BITFIELD bTurnHeadTowardsAddressee : 1;
};

class USeqAct_StreamByURL : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_StreamByURL, USeqAct_Latent, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82207cc8
    INT Stage;
};

class USeqAct_ToggleCountdown : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ToggleCountdown, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82207060
    FLOAT TotalCountdownInSeconds;
    BITFIELD bKillPlayersAtExpiration : 1;
    class AWarCountdownObj* CountdownObj;
};

class USeqAct_ToggleHammerOfDawn : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ToggleHammerOfDawn, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 822075b0
    BITFIELD bSuppressAlert : 1;
};

class USeqAct_TravelMap : public USequenceAction
{
    DECLARE_CLASS(USeqAct_TravelMap, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82200218
    FString MapName{NoInit};
    FString Parameters{NoInit};
};

class USeqAct_TriggerGUDSEvent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_TriggerGUDSEvent, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82206bc8
    BYTE EventID;
    FLOAT DelaySeconds;
};

class USeqAct_Tutorial : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Tutorial, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82205238
    BITFIELD bIsCompleted : 1;
    BITFIELD : 0;
    BYTE TutorialType;
    class UUIScene* Scene;
    FName ObjectiveName{NoInit};
    FString ObjectiveDesc{NoInit};
    FLOAT DialogDuration;
};

class USeqAct_TutorialManual : public USeqAct_Tutorial
{
    DECLARE_CLASS(USeqAct_TutorialManual, USeqAct_Tutorial, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override { return 1; } // 0x108, 823e2388
    void Activated() override; // 0x10c, 82205278
};

class USeqAct_VinceTag : public USequenceAction
{
    DECLARE_CLASS(USeqAct_VinceTag, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205178
    FString VinceTagID{NoInit};
    FString VinceTagSummary{NoInit};
    BYTE VinceTagType;
};

class USeqAct_WaitForGearsMovieComplete : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_WaitForGearsMovieComplete, USeqAct_Latent, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82206728
    FString MovieName{NoInit};
};

class UUIScene_CheckDevice : public UUIScene
{
    DECLARE_CLASS(UUIScene_CheckDevice, UUIScene, UObject, 0x0, "WarfareGame", "Engine")

    FScriptDelegate __OnSceneClose__Delegate{NoInit};
};

class USeqAct_WarCheckPoint : public USequenceAction
{
    DECLARE_CLASS(USeqAct_WarCheckPoint, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821fa520
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 821fa850
    class UUIScene* CheckDeviceScene;
    BITFIELD bDisplayCheckpointingText : 1;
    BITFIELD bFireCheckPointActivedEvent : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bShouldSave : 1;
};

class USeqAct_WarChoosePath : public USequenceAction
{
    DECLARE_CLASS(USeqAct_WarChoosePath, USequenceAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82206dd0
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82206f38
    void DeActivated() override; // 0x110, 822072d0
    class UUIScene* ChoosePathUIScene;
    BITFIELD bChooseLeftPath : 1;
    BITFIELD bChooseRightPath : 1;
};

class USeqAct_WarUseCommLink : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_WarUseCommLink, USeqAct_Latent, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 822015c8
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82201790
    void DeActivated() override; // 0x110, 82201a90
    BITFIELD bStopped : 1;
    BITFIELD bStarted : 1;
    BITFIELD bFinished : 1;
    BITFIELD bUseCommLink : 1;
    class USoundCue* SingleLineSound;
    FLOAT SoundDuration;
};

class USeqCond_GetDifficulty : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_GetDifficulty, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821ffe30
};

class USeqCond_HasCOGTag : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_HasCOGTag, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82205730
};

class USeqCond_HasInventory : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_HasInventory, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 822055e8
    TArray<class UObject*> Players{NoInit};
    TArray<class UClass*> InventoryTypes{NoInit};
};

class USeqCond_IsCoop : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsCoop, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 822053b8
};

class USeqCond_IsInKryllFlock : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsInKryllFlock, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82208170
    class UObject* Flock;
    class UObject* TestObj;
};

class USeqCond_IsStunned : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsStunned, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 822054d0
};

class USeqCond_PawnType : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_PawnType, USequenceCondition, UObject, 0x0, "WarfareGame", "Engine")

    void DeActivated() override; // 0x110, 82205958
    class UObject* CheckPawn;
    TArray<FArrayHack> PawnTypes{NoInit};
};

class USeqEvent_ReaverGunnerDied : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_ReaverGunnerDied, USequenceEvent, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 821ff288
};

class USeqEvt_Interaction : public USequenceEvent
{
    DECLARE_CLASS(USeqEvt_Interaction, USequenceEvent, UObject, 0x1, "WarfareGame", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 82200568
    BITFIELD bCheckInteractDistance : 1;
    BITFIELD bCheckInteractFOV : 1;
    FLOAT InteractDistance;
    FLOAT InteractFOV;
    FActionInfo InteractAction{NoInit};
};

class USeqEvt_CheckpointActivated : public USequenceEvent
{
    DECLARE_CLASS(USeqEvt_CheckpointActivated, USequenceEvent, UObject, 0x0, "WarfareGame", "Engine")

};

class USeqEvt_CoopTouch : public USeqEvent_Touch
{
    DECLARE_CLASS(USeqEvt_CoopTouch, USeqEvent_Touch, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 822003d0
    UBOOL CheckUnTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest) override; // 0x13c, 82200318
};

class USeqEvt_EnteredRevivalState : public USequenceEvent
{
    DECLARE_CLASS(USeqEvt_EnteredRevivalState, USequenceEvent, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 822009b0
};

class USeqEvt_Input : public USequenceEvent
{
    DECLARE_CLASS(USeqEvt_Input, USequenceEvent, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL CheckInputActivate(FName checkButtonName, BYTE checkButtonAction); // 82200888
    UBOOL RegisterEvent() override; // 0x130, 822006b8
    BYTE ButtonAction;
    TArray<FString> ButtonNames{NoInit};
    FName ButtonName{NoInit};
    BITFIELD bTrapInput : 1;

    void execCheckInputActivate(FFrame& Stack, RESULT_DECL);
};

class USeqEvt_WDODamageModApplied : public USequenceEvent
{
    DECLARE_CLASS(USeqEvt_WDODamageModApplied, USequenceEvent, UObject, 0x0, "WarfareGame", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 82207778
    FName SubObjectName{NoInit};
    FName DamageModName{NoInit};
};

class USeqVar_Anya : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_Anya, USeqVar_Object, UObject, 0x0, "WarfareGame", "Engine")

    UObject** GetObjectRef(INT index) override; // 0x118, 82201438
    FString GetValueStr() override { return TEXT("Anya (Remote)"); } // 0x11c, 821ff788
};

class USeqVar_Dom : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_Dom, USeqVar_Object, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    UObject** GetObjectRef(INT index) override; // 0x118, 821fffe8
    FString GetValueStr() override { return TEXT("Dom"); } // 0x11c, 821ff890
};

class USeqVar_GenericRemoteSpeaker : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_GenericRemoteSpeaker, USeqVar_Object, UObject, 0x0, "WarfareGame", "Engine")

    UObject** GetObjectRef(INT index) override; // 0x118, 82201500
    FString GetValueStr() override { return TEXT("Generic Speaker (Remote)"); } // 0x11c, 821ff998
};

class USeqVar_Marcus : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_Marcus, USeqVar_Object, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    UObject** GetObjectRef(INT index) override; // 0x118, 821fff70
    FString GetValueStr() override { return TEXT("Marcus"); } // 0x11c, 821ffaa0
};

class USeqVar_WarCheckpoint : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_WarCheckpoint, USequenceVariable, UObject, 0x0, "WarfareGame", "Engine")

    FString GetValueStr() override; // 0x11c, 821b52d0
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 821b53a8
    class AWarCheckpoint* Checkpoint;
    BITFIELD bToggleSequence : 1;
};

class UWarSoundGroup : public UObject
{
    DECLARE_CLASS(UWarSoundGroup, UObject, UObject, 0x1, "WarfareGame", "Engine")

    FWarSoundGroupEntry Sounds[51];
};

class ATrigger_LadderInteraction : public ATrigger
{
    DECLARE_CLASS(ATrigger_LadderInteraction, ATrigger, UObject, 0x0, "WarfareGame", "Engine")

    BITFIELD bIsTopOfLadder : 1;
    class AStaticMeshActor* LadderSMActor;
    FVector BottomLocOffset;
    FRotator BottomRotOffset;
    FVector TopLocOffset;
    FRotator TopRotOffset;
};

class ATrigger_WheelInteraction : public ATrigger
{
    DECLARE_CLASS(ATrigger_WheelInteraction, ATrigger, UObject, 0x0, "WarfareGame", "Engine")

    class AActor* WheelActor;
    INT TurnsToComplete;
    INT OriginalTurnsToComplete;
    FLOAT TurnDelay;
    FLOAT LastTurnTime;
};

class ATurret : public AVehicle
{
    DECLARE_CLASS(ATurret, AVehicle, UObject, 0x5, "WarfareGame", "Game")

    virtual void UpdateDriver(FLOAT deltaTime); // 0x358, 821fae18
    class AController* Claim;
    TArray<class UClass*> DefaultInventory{NoInit};
    FRotator AimDir;
    FRotator DesiredAimDir;
    FVector2D YawLimit;
    FLOAT TurretTurnRateScale;
    FVector CannonFireOffset;
    FName PitchBone{NoInit};
    FName BaseBone{NoInit};
    FVector EntryPosition;
    BITFIELD bRelativeExitPos : 1;
    BITFIELD bSpottedSomething : 1;
    BITFIELD bDebugTurret : 1;
    FsPointOfView POV;
    FActionInfo InteractAction{NoInit};
    class AWeapon* MyWeapon;
    FName LeftHandBoneHandleName{NoInit};
    FName RightHandBoneHandleName{NoInit};

    void execUpdateDriver(FFrame& Stack, RESULT_DECL);
};

class UUIAction_ActEnabled : public UUIAction
{
    DECLARE_CLASS(UUIAction_ActEnabled, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82189b60
    INT ActNum;
};

class UUIAction_AddMapToCycle : public UUIAction
{
    DECLARE_CLASS(UUIAction_AddMapToCycle, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821883b0
};

class UUIAction_AllowedToCheckpoint : public UUIAction
{
    DECLARE_CLASS(UUIAction_AllowedToCheckpoint, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82186f48
};

class UUIAction_AreWeaponsSwapped : public UUIAction
{
    DECLARE_CLASS(UUIAction_AreWeaponsSwapped, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82187888
};

class UUIAction_CheckDeviceSpace : public UUIAction
{
    DECLARE_CLASS(UUIAction_CheckDeviceSpace, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821855c0
    INT RequiredSpace;
};

class UUIAction_CheckPermission : public UUIAction
{
    DECLARE_CLASS(UUIAction_CheckPermission, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82185180
    INT NumPlayersRequired;
    INT MaxPlayersPossible;
    BYTE RequiredLoginStatus;
    BITFIELD : 0;
    BITFIELD bRequireOnlinePriviledge : 1;
    BITFIELD bRequireLinkConnection : 1;
};

class UUIAction_CheckStorageDevice : public UUIAction
{
    DECLARE_CLASS(UUIAction_CheckStorageDevice, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82185468
};

class UUIAction_CycleLeaderboardType : public UUIAction
{
    DECLARE_CLASS(UUIAction_CycleLeaderboardType, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82187998
    BYTE FilterType;
    BITFIELD : 0;
    BITFIELD bCycleBackward : 1;
};

class UUIScene_Confirmation : public UUIScene_BaseHudScene
{
    DECLARE_CLASS(UUIScene_Confirmation, UUIScene_BaseHudScene, UObject, 0x0, "WarfareGame", "Engine")

    BITFIELD bSimpleMode : 1;
    FScriptDelegate __OnResults__Delegate{NoInit};
    FScriptDelegate __OnSceneClose__Delegate{NoInit};
    FScriptDelegate __OnFadeOutCompleted__Delegate{NoInit};
};

class UUIAction_DisplayMessageBox : public UUIAction
{
    DECLARE_CLASS(UUIAction_DisplayMessageBox, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188f48
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82189088
    FString TitleMarkup{NoInit};
    FString MessageMarkup{NoInit};
    FString ButtonMarkup{NoInit};
    BITFIELD bSimpleDialog : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bMessageResult : 1;
    class UUIScene* OpenedScene;
    class UUIScene* MessageBoxScene;
    FLOAT MinOpacity;
};

class UUIAction_EnableOnFocus : public UUIAction
{
    DECLARE_CLASS(UUIAction_EnableOnFocus, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821898f0
};

class UUIAction_FilterPlayerIndex : public UUIAction
{
    DECLARE_CLASS(UUIAction_FilterPlayerIndex, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82189f68
    INT PlayerIndexToMatch;
};

class UUIAction_FlashButton : public UUIAction
{
    DECLARE_CLASS(UUIAction_FlashButton, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82189740
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82189810
    FLOAT WaitTime;
    FLOAT FlashTime;
};

class UUIAction_GetCharacterImage : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetCharacterImage, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821895a8
    INT CharacterIndex;
    BITFIELD bCogCharacter : 1;
    FString ImageMarkup{NoInit};
    FString DescriptionMarkup{NoInit};
};

class UUIAction_GetFirstMap : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetFirstMap, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 82184ec8
    FString MapName{NoInit};
};

class UUIAction_GetLoginStatus : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetLoginStatus, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188e50
    INT PlayerID;
};

class UUIAction_GetNextValue : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetNextValue, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 8217c3d8
    FString NextValue{NoInit};
};

class UUIAction_GetOptionIndex : public UUIAction_GetValue
{
    DECLARE_CLASS(UUIAction_GetOptionIndex, UUIAction_GetValue, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82185d98
    INT CurrentIndex;
};

class UUIAction_GoToHostMenu : public UUIAction
{
    DECLARE_CLASS(UUIAction_GoToHostMenu, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82189da8
    class UUIScene* HostScene;
};

class UUIAction_IsActuallyCoop : public UUIAction
{
    DECLARE_CLASS(UUIAction_IsActuallyCoop, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821872a8
};

class UUIAction_IsInsaneUnlocked : public UUIAction
{
    DECLARE_CLASS(UUIAction_IsInsaneUnlocked, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82186ff8
};

class UUIAction_LoadSaveGame : public UUIAction
{
    DECLARE_CLASS(UUIAction_LoadSaveGame, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821b7300
    FString Filename{NoInit};
};

class UUIAction_LoadSettings : public UUIAction
{
    DECLARE_CLASS(UUIAction_LoadSettings, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 8217c260
};

class UUIAction_MoveCycleMap : public UUIAction
{
    DECLARE_CLASS(UUIAction_MoveCycleMap, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821887a0
    INT MoveAmount;
};

class UUIAction_PlayTestSound : public UUIAction
{
    DECLARE_CLASS(UUIAction_PlayTestSound, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82187f98
    class USoundCue* PlaySound;
    BITFIELD bCreateComponent : 1;
};

class UUIAction_RefreshSaveGames : public UUIAction
{
    DECLARE_CLASS(UUIAction_RefreshSaveGames, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821b7028
    INT DeviceID;
};

class UUIAction_RemoveMapFromCycle : public UUIAction
{
    DECLARE_CLASS(UUIAction_RemoveMapFromCycle, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188570
    BITFIELD bRemoveAll : 1;
};

class UUIAction_ResetToDefault : public UUIAction
{
    DECLARE_CLASS(UUIAction_ResetToDefault, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82187af8
    BYTE OptionGroup;
};

class UUIAction_SaveCheckpoint : public UUIAction
{
    DECLARE_CLASS(UUIAction_SaveCheckpoint, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82207e98
    FString Parameters{NoInit};
};

class UUIAction_SaveGameExists : public UUIAction
{
    DECLARE_CLASS(UUIAction_SaveGameExists, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821b7158
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 821b7238
    FString Filename{NoInit};
    INT bIsDone;
    INT bExists;
};

class UUIAction_SaveSettings : public UUIAction
{
    DECLARE_CLASS(UUIAction_SaveSettings, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 8217c358
};

class UUIAction_SelectLeaderboardItem : public UUIAction
{
    DECLARE_CLASS(UUIAction_SelectLeaderboardItem, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 8218bca0
};

class UUIAction_SelectNextMatchResult : public UUIAction
{
    DECLARE_CLASS(UUIAction_SelectNextMatchResult, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82187120
    INT MaxResults;
};

class UUIAction_ServerTravel : public UUIAction
{
    DECLARE_CLASS(UUIAction_ServerTravel, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82185418
    FString MapName{NoInit};
};

class UUIAction_SetAct : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetAct, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188030
    INT Act;
};

class UUIAction_SetButtonBar : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetButtonBar, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 82184210
    BITFIELD bSetDirectly : 1;
    FString Title{NoInit};
    FString ButtonString[4]{NoInit, NoInit, NoInit, NoInit};
};

class UUIAction_SetConnectionTypes : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetConnectionTypes, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82186808
    INT NumPrivateConnections;
};

class UUIAction_SetCustomized : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetCustomized, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82187578
    BITFIELD bCustomized : 1;
};

class UUIAction_SetDescription : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetDescription, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82184860
    FString DescriptionLocation{NoInit};
};

class UUIAction_SetDifficultyProperty : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetDifficultyProperty, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 8218be90
    INT DifficultyLevel;
};

class UUIAction_SetFriendlyFire : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetFriendlyFire, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821876e8
    BITFIELD bFriendlyFire : 1;
};

class UUIAction_SetPauseTitles : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetPauseTitles, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 82184868
    class UUILabel* ActLabel;
    class UUILabel* ChapterLabel;
};

class UUIAction_SetQuickmatchLabels : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetQuickmatchLabels, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 8218b9b8
};

class UUIAction_SetStatDetailLabels : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetStatDetailLabels, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 8218b578
};

class UUIAction_SetWarPCControllerId : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetWarPCControllerId, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821763b8
};

class UUIAction_ShowCoopGamerCard : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowCoopGamerCard, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821873c0
};

class UUIAction_ShowLeaderboardGamerCard : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowLeaderboardGamerCard, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82189a28
};

class UUIAction_StreamMap : public USeqAct_TravelMap
{
    DECLARE_CLASS(UUIAction_StreamMap, USeqAct_TravelMap, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 8218bfc0
};

class UUIAction_ToggleAutoDedicated : public UUIAction
{
    DECLARE_CLASS(UUIAction_ToggleAutoDedicated, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82186df8
    BITFIELD bClearAuto : 1;
};

class UUIAction_ToggleVersusMapEnable : public UUIAction
{
    DECLARE_CLASS(UUIAction_ToggleVersusMapEnable, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 82184d70
};

class UUIAction_TransferMapCycle : public UUIAction
{
    DECLARE_CLASS(UUIAction_TransferMapCycle, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188b80
    BITFIELD bTransferToProfile : 1;
};

class UUIAction_TransferVersusMap : public UUIAction
{
    DECLARE_CLASS(UUIAction_TransferVersusMap, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188988
    BITFIELD bTransferToProfile : 1;
};

class UUIAction_UpdateContentButton : public UUIAction
{
    DECLARE_CLASS(UUIAction_UpdateContentButton, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821893b8
};

class UUIAction_UpdatePlayers : public UUIAction
{
    DECLARE_CLASS(UUIAction_UpdatePlayers, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821856f8
    BITFIELD bResetControllerId : 1;
    BITFIELD bCreateSecondPC : 1;
    BITFIELD bRemovePrimaryPC : 1;
    BITFIELD bForceOnePC : 1;
};

class UUIAction_UpdateUnlockedChapters : public UUIAction
{
    DECLARE_CLASS(UUIAction_UpdateUnlockedChapters, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82188100
    class USurface* CompletedImages[3];
};

class UUIAction_VersusSettingsTransfer : public UUIAction
{
    DECLARE_CLASS(UUIAction_VersusSettingsTransfer, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 821868e8
    BITFIELD bTransferToProfile : 1;
    BITFIELD bAutostartDedicated : 1;
};

class UUIAction_WarfareCreateOnlineGame : public UUIAction
{
    DECLARE_CLASS(UUIAction_WarfareCreateOnlineGame, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void Activated() override; // 0x10c, 82185e30
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82186690
    FName DataStoreName{NoInit};
    FString MapName{NoInit};
    FString Parameters{NoInit};
    BITFIELD bCoopGame : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bSuccess : 1;
    TArray<FString> WeaponAliases{NoInit};
    FString ExecCmd{NoInit};
};

class UUIAction_WarJoinOnlineGame : public UUIAction_JoinOnlineGame
{
    DECLARE_CLASS(UUIAction_WarJoinOnlineGame, UUIAction_JoinOnlineGame, UObject, 0x0, "WarfareGame", "Engine")

};

class UUICond_CompareInt : public UUIAction
{
    DECLARE_CLASS(UUICond_CompareInt, UUIAction, UObject, 0x0, "WarfareGame", "Engine")

    void DeActivated() override {} // 0x110, 82482408
    void Activated() override; // 0x10c, 8217b838
    INT ValueA;
    INT ValueB;
};

class UUIDataProvider_WarfareResource : public UUIResourceDataProvider
{
    DECLARE_CLASS(UUIDataProvider_WarfareResource, UUIResourceDataProvider, UObject, 0xc, "WarfareGame", "Game")

    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex = -1) override; // 82184ba0
    INT Filter;
};

class UUIDataProvider_VersusCharacters : public UUIDataProvider_WarfareResource
{
    DECLARE_CLASS(UUIDataProvider_VersusCharacters, UUIDataProvider_WarfareResource, UObject, 0xc, "WarfareGame", "Game")

    INT CharacterIndex;
    BITFIELD bCogCharacter : 1;
    FString ImageMarkup{NoInit};
    FString DescriptionMarkup{NoInit};
};

class UUIDataProvider_WarfareSearchResult : public UUIDataProvider_Settings
{
    DECLARE_CLASS(UUIDataProvider_WarfareSearchResult, UUIDataProvider_Settings, UObject, 0xc, "WarfareGame", "Game")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 8218ab50
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 8218acb8
    class USurface* LatencyImages[3];
    INT LatencyThresholds[2];
};

class UUIDataProvider_WarCoopSearchResult : public UUIDataProvider_WarfareSearchResult
{
    DECLARE_CLASS(UUIDataProvider_WarCoopSearchResult, UUIDataProvider_WarfareSearchResult, UObject, 0xc, "WarfareGame", "Game")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 8218b000
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 8218b468
};

class UUIDataProvider_WarfareMaps : public UUIDataProvider_WarfareResource
{
    DECLARE_CLASS(UUIDataProvider_WarfareMaps, UUIDataProvider_WarfareResource, UObject, 0xc, "WarfareGame", "Game")

    FString MapName{NoInit};
    FString FriendlyName{NoInit};
    FString Description{NoInit};
    FString LevelPreviewImageMarkup{NoInit};
    BITFIELD bUnlocked : 1;
    FString ChapterPointID{NoInit};
    class USurface* CompleteImage;
};

class UUIDataProvider_WarfareVersusMaps : public UUIDataProvider_WarfareResource
{
    DECLARE_CLASS(UUIDataProvider_WarfareVersusMaps, UUIDataProvider_WarfareResource, UObject, 0xc, "WarfareGame", "Game")

    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex = -1) override; // 82184c90
    FString MapName{NoInit};
    FString FriendlyName{NoInit};
    FString Description{NoInit};
    FString LevelPreviewImageMarkup{NoInit};
    BITFIELD bIncludedInMapCycle : 1;
};

template <> inline constexpr size_t SuperAlignment<UUIDataProvider_OnlinePlayerDataBase, UUIDataProvider_WarGameSaves> = alignof(void*);
class UUIDataProvider_WarGameSaves : public UUIDataProvider_OnlinePlayerDataBase, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataProvider_WarGameSaves, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "WarfareGame", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    INT GetCurrentDeviceID(INT inPlayerID); // 821b6b88
    UBOOL GetSaveGames(INT inDeviceID, INT inPlayerID); // 821b6508
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 821b8058
    void GetElementCellTags(TArray<FName>& cellTags) override; // 821b80f0
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 821b6ad8
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex) override; // 821b6978
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822c49c8
    TArray<FWarGameSave> SaveGameList{NoInit};
    INT DeviceID;

    void execGetCurrentDeviceID(FFrame& Stack, RESULT_DECL);
    void execGetSaveGames(FFrame& Stack, RESULT_DECL);
};

class UUIDataProvider_WarTDMSearchResult : public UUIDataProvider_WarfareSearchResult
{
    DECLARE_CLASS(UUIDataProvider_WarTDMSearchResult, UUIDataProvider_WarfareSearchResult, UObject, 0xc, "WarfareGame", "Game")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 8218ad30
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 8218af48
};

template <> inline constexpr size_t SuperAlignment<UUIDataStore, UUIDataStore_Warfare> = alignof(void*);
class UUIDataStore_Warfare : public UUIDataStore, public IUIListElementProvider
{
    DECLARE_CLASS(UUIDataStore_Warfare, UUIDataStore, UObject, 0x8, "WarfareGame", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void InitializeDataStore() override; // 0xf8, 821b6c70
    void OnRegister(class ULocalPlayer* playerOwner) override; // 0xfc, 821b6d08
    void OnUnregister(class ULocalPlayer* playerOwner) override; // 0x100, 821b6d78
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 821b6dd8
    TArray<FName> GetElementProviderTags() override; // 821b6e30
    INT GetElementCount(FName fieldName) override { return 1; } // 823e2388
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 821b6e98
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 821b6f78
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override; // 822c5438
    class UUIDataProvider* GetDefaultDataProvider() override; // 0xe8, 8240c0e8
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 0x104, 821b7d40
    class UUIDataProvider_WarGameSaves* SaveGamesProvider;
    class ULocalPlayer* Player;
};

template <> inline constexpr size_t SuperAlignment<UUIDataStore_GameResource, UUIDataStore_WarfareGameResource> = alignof(void*);
class UUIDataStore_WarfareGameResource : public UUIDataStore_GameResource, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataStore_WarfareGameResource, UUIDataStore_GameResource, UObject, 0xc, "WarfareGame", "Game")

    UObject* GetUObjectInterface() override { return this; }
    virtual void TriggerLoginChangedEvent(); // 0x114, 82180360
    virtual void TriggerSearchCompleteEvent(UBOOL bWasSuccessful); // 0x110, 82180450
    UBOOL GetMapName(INT index, FString& name); // 82180188
    INT FindMapIndex(const FString& name); // 82180060
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 8217cb50
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 0xd4, 8217e9f8
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 8217db08
    TArray<FName> GetElementProviderTags() override; // 8217c490
    INT GetElementCount(FName fieldName) override; // 8217c4e8
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 8217c6f0
    UBOOL IsElementEnabled(FName fieldName, INT collectionIndex) override; // 8217f438
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 8217e718
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override; // 8217e7d0
    void GetElementCellTags(TArray<FName>& cellTags) override; // 8217c948
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 8217c998
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex = -1) override; // 8217ca08
    void SetButtonBar(class UUIScene* scene); // 8217f5f0
    INT FindMapIndexByTitle(const FString& title); // 82180230
    TArray<FSceneButtons> ButtonsArray{NoInit};
    FScriptMap ButtonsMap{};
    INT CurrentFilter;
    FString HostingGame{NoInit};
    FString LoadGame{NoInit};
    FString ConnectionType{NoInit};
    FString CurrentMap{NoInit};
    FString CurrentChapterPoint{NoInit};
    FString Splitscreen{NoInit};
    FString GameSettingsDatastore{NoInit};
    INT EnabledButton;
    TArray<INT> MapCycle{NoInit};
    FString GlobalMessage_TitleMarkup{NoInit};
    FString GlobalMessage_MessageMarkup{NoInit};
    BITFIELD DisplayGlobalMessage : 1;
    FString RefreshMessage{NoInit};
    FString SearchingMessage{NoInit};
    FString NoMatchesFoundMessage{NoInit};
    INT AllowPublicSlots;
    INT CurrentVersusMap;
    INT DisplayedStorageDeviceError;
    INT SkipTitleScreen;
    INT ShouldSave;
    INT ShouldShowCreditsScreen;

    void execTriggerLoginChangedEvent(FFrame& Stack, RESULT_DECL);
    void execTriggerSearchCompleteEvent(FFrame& Stack, RESULT_DECL);
};

class UUIEvent_LoginChanged : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_LoginChanged, UUIEvent, UObject, 0x0, "WarfareGame", "Engine")

};

class UUIEvent_MatchSearchComplete : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_MatchSearchComplete, UUIEvent, UObject, 0x0, "WarfareGame", "Engine")

    BITFIELD bHasMatches : 1;
};

class UUIEvent_OptionChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_OptionChanged, UUIEvent_ValueChanged, UObject, 0x0, "WarfareGame", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 82185c40
    INT CurrentIndex;
    INT PreviousIndex;
};

class UUIFadeImage : public UUIImage
{
    DECLARE_CLASS(UUIFadeImage, UUIImage, UObject, 0x0, "WarfareGame", "Engine")

    void Render_Widget(FCanvas* canvas) override; // 0x1a4
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 0x1e8, 82183118
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 0x1f0
    class UUITexture* OldImage;
    FLOAT FadeTime;
    FLOAT StartFadeTime;
    BITFIELD bDataStoreSet : 1;

    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
};

class UUIHackyAutosizeContainer : public UUIContainer
{
    DECLARE_CLASS(UUIHackyAutosizeContainer, UUIContainer, UObject, 0x0, "WarfareGame", "Engine")

    void Render_Widget(FCanvas* canvas) override; // 0x1a4
    BYTE Justification;
    FLOAT MinimumWidth;
};

class UUIOptionButton : public UUILabelButton
{
    DECLARE_CLASS(UUIOptionButton, UUILabelButton, UObject, 0x0, "WarfareGame", "Engine")

    INT GetOptionCount() const; // 82181910
    UBOOL GetOptionText(INT index, FString& text) const; // 82181968
    UBOOL HasPreviousOption() const;
    UBOOL HasNextOption() const; // 82182b10
    void UpdateLeftArrow();
    void UpdateRightArrow();
    void ResolveOptions(); // 82181a70
    void NotifyOptionChanged(INT previousIndex, INT playerIndex); // 82182c98
    void SetCurrentIndex(INT index); // 82182e18
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 0x144, 821817f8
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 0x148
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 0x18c
    UBOOL GainFocus(class UUIObject* focusedChild, INT playerIndex) override; // 0x198, 821828e0
    UBOOL LoseFocus(class UUIObject* focusedChild, INT playerIndex) override; // 0x19c, 821829f8
    void Render_Widget(FCanvas* canvas) override; // 0x1a4
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 0x1ac, 821826e0
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 0x1f4, 82181c68
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 0x1fc
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 0x200
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 0x208, 82182b78
    FUIDataStoreBinding OptionDataSource{NoInit};
    FScriptInterface DataProvider{};
    FName FieldName{NoInit};
    INT CurrentIndex;
    FUIStyleReference LeftArrowStyle{NoInit};
    FUIStyleReference RightArrowStyle{NoInit};
    class UClass* LeftArrowState;
    class UClass* RightArrowState;
    class UUITexture* LeftArrowTexture;
    class UUITexture* RightArrowTexture;
    FName IncrementCue{NoInit};
    FName DecrementCue{NoInit};
    BITFIELD bWrapOptions : 1;

    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
};

class UUIPlayerObjectives : public UUIObject
{
    DECLARE_CLASS(UUIPlayerObjectives, UUIObject, UObject, 0x0, "WarfareGame", "Engine")

    void Render_Widget(FCanvas* canvas) override; // 0x1a4, 8218a630
};

class UUIPulseLabel : public UUILabel
{
    DECLARE_CLASS(UUIPulseLabel, UUILabel, UObject, 0x0, "WarfareGame", "Engine")

    void Render_Widget(FCanvas* canvas) override; // 0x1a4, 8218a008
    BITFIELD bPulse : 1;
    FLOAT PulseBase;
    FLOAT PulseScale;
    FLOAT PulsePeriod;
    FLOAT PulseOrigin[2];
};

class UUIScene_AttractLauncher : public UUIScene
{
    DECLARE_CLASS(UUIScene_AttractLauncher, UUIScene, UObject, 0x0, "WarfareGame", "Engine")

    virtual void UpdateMovieStatus(); // 0x1b4, 8218aa88
    virtual void StopMovie(); // 0x1b0, 8218a9b8
    virtual void StartMovie(); // 0x1ac, 8218a8d0
    void Tick(FLOAT deltaTime) override; // 0x1a8, 8218a850
    BITFIELD bMoviePlaying : 1;
    BITFIELD bPaused : 1;
    FLOAT LastInput;
    class AWorldInfo* WorldInfoCache;
    FString AttractMovieName{NoInit};

    void execUpdateMovieStatus(FFrame& Stack, RESULT_DECL);
    void execStopMovie(FFrame& Stack, RESULT_DECL);
    void execStartMovie(FFrame& Stack, RESULT_DECL);
};

class UUIScene_CoopLobby : public UUIScene_BaseHudScene
{
    DECLARE_CLASS(UUIScene_CoopLobby, UUIScene_BaseHudScene, UObject, 0x0, "WarfareGame", "Engine")

    void Tick(FLOAT deltaTime) override; // 0x1a8, 821850a8
    class UUILabel* wMapName;
    class APlayerReplicationInfo* CoopPRI[2];
    FCoopPlayerWidgets PlayerWidgets[2];
};

class UUIScene_Credits : public UUIScene
{
    DECLARE_CLASS(UUIScene_Credits, UUIScene, UObject, 0x0, "WarfareGame", "Engine")

    virtual void FinishScene(); // 0x1b0, 82180ac0
    virtual void SetupScene(); // 0x1ac, 821806b8
    void LoadNextImageSet(UBOOL bFront); // 821811a0
    void ScrollText(); // 82180b60
    void Tick(FLOAT deltaTime) override; // 0x1a8, 82181388
    FLOAT SceneTimeInSec;
    FLOAT ScrollAmount;
    FLOAT DelayBeforePictures;
    FLOAT DelayAfterPictures;
    FLOAT StartTime;
    TArray<FCreditsImageSet> ImageSets{NoInit};
    INT CurrentObjectOffset;
    INT CurrentImageSet;
    class UUILabel* QuoteLabels[6];
    class UUIImage* PhotoImage[2];
    class UUILabel* TextLabels[3];
    INT CurrentTextSet;
    FLOAT StartOffset[3];
    TArray<FString> TextSets{NoInit};

    void execFinishScene(FFrame& Stack, RESULT_DECL);
    void execSetupScene(FFrame& Stack, RESULT_DECL);
};

class UUIScene_MPRoot : public UUIScene_BaseHudScene
{
    DECLARE_CLASS(UUIScene_MPRoot, UUIScene_BaseHudScene, UObject, 0x0, "WarfareGame", "Engine")

    FString GoalScoreStr{NoInit};
    FString RoundClockStr{NoInit};
    FString MatchStatusStr{NoInit};
    FString MatchClockStr{NoInit};
    FString RoundCountStr{NoInit};
    FString NextRoundInStr{NoInit};
    FString NextMatchInStr{NoInit};
    FString MatchBeginsInStr{NoInit};
    BITFIELD bTrackingChat : 1;
};

class UUITextSlider : public UUISlider
{
    DECLARE_CLASS(UUITextSlider, UUISlider, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 0x18c
    void Render_Widget(FCanvas* canvas) override; // 0x1a4
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 0x1ac, 82183ba0
    void NotifyValueChanged(INT playerIndex) override; // 0x1bc
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 0x1ec
    FUIStyleReference LeftArrowStyle{NoInit};
    FUIStyleReference RightArrowStyle{NoInit};
    class UClass* LeftArrowState;
    class UClass* RightArrowState;
    class UUITexture* LeftArrowTexture;
    class UUITexture* RightArrowTexture;

    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
};

class UUIWarfareBorder : public UUIObject
{
    DECLARE_CLASS(UUIWarfareBorder, UUIObject, UObject, 0x0, "WarfareGame", "Engine")

    void Render_Widget(FCanvas* canvas) override; // 0x1a4
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 0x1ac, 8218eed0
    void ResolveFacePosition(BYTE face) override; // 0x1d8
    class UUITexture* CornerImage;
    FTextureCoordinates CornerCoords[4];
    class UUITexture* TileImages[4];
    FTextureCoordinates TileCoords[4];
    FRenderParameters RenderParamCache[8]{};
};

class UUIWarLabelButton : public UUILabelButton
{
    DECLARE_CLASS(UUIWarLabelButton, UUILabelButton, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL GainFocus(class UUIObject* focusedChild, INT playerIndex) override; // 0x198, 82183f50
    FString DescriptionLocation{NoInit};
};

class UUIWarSafeRegionPanel : public UUISafeRegionPanel
{
    DECLARE_CLASS(UUIWarSafeRegionPanel, UUISafeRegionPanel, UObject, 0x0, "WarfareGame", "Engine")

    void Render_Widget(FCanvas* canvas) override; // 0x1a4
    void AlignPanel() override; // 0x1dc
    BITFIELD bForce4x3AspectRatio : 1;
    BITFIELD bUseFullRegionIn4x3 : 1;
    BITFIELD bShowBounds : 1;
};

class UVince : public UObject
{
    DECLARE_CLASS(UVince, UObject, UObject, 0x4, "WarfareGame", "Game")

    BITFIELD bVinceEvents : 1;

    void execTerminate(FFrame& Stack, RESULT_DECL);
    void execCycleLog(FFrame& Stack, RESULT_DECL);
    void execCloseLog(FFrame& Stack, RESULT_DECL);
    void execOpenLog(FFrame& Stack, RESULT_DECL);
};

class UVinceEvents : public UObject
{
    DECLARE_CLASS(UVinceEvents, UObject, UObject, 0x0, "WarfareGame", "Engine")

    class UObject* mission_info;

    void execPlayersScore(FFrame& Stack, RESULT_DECL);
    void execTargetInRange(FFrame& Stack, RESULT_DECL);
    void execWeaponAmmoLevel(FFrame& Stack, RESULT_DECL);
    void execInALoadedLevel(FFrame& Stack, RESULT_DECL);
    void execRoundEnd(FFrame& Stack, RESULT_DECL);
    void execRoundStart(FFrame& Stack, RESULT_DECL);
    void execVinceTagEvent(FFrame& Stack, RESULT_DECL);
    void execObjectUseEvent(FFrame& Stack, RESULT_DECL);
    void execCOGPickupEvent(FFrame& Stack, RESULT_DECL);
    void execYLookAtEndEvent(FFrame& Stack, RESULT_DECL);
    void execIssueSquadCommandEvent(FFrame& Stack, RESULT_DECL);
    void execAchievementGained(FFrame& Stack, RESULT_DECL);
    void execExecutionEvent(FFrame& Stack, RESULT_DECL);
    void execAttackEvent(FFrame& Stack, RESULT_DECL);
    void execWeaponChangeEvent(FFrame& Stack, RESULT_DECL);
    void execPlayerExitedRevivingStateEvent(FFrame& Stack, RESULT_DECL);
    void execPlayerEnteredRevivingStateEvent(FFrame& Stack, RESULT_DECL);
    void execCutSceneInterruptEvent(FFrame& Stack, RESULT_DECL);
    void execCheckpointEvent(FFrame& Stack, RESULT_DECL);
    void execSpeechPlayed(FFrame& Stack, RESULT_DECL);
    void execSetVinceOn(FFrame& Stack, RESULT_DECL);
    void execIsVinceOn(FFrame& Stack, RESULT_DECL);
    void execItemPickupEvent(FFrame& Stack, RESULT_DECL);
    void execYLookAtStartEvent(FFrame& Stack, RESULT_DECL);
    void execMGSDebugMsg(FFrame& Stack, RESULT_DECL);
    void execEvadeFromCoverEvent(FFrame& Stack, RESULT_DECL);
    void execSwatTurnEvent(FFrame& Stack, RESULT_DECL);
    void execCoverSlipEvent(FFrame& Stack, RESULT_DECL);
    void execMantleEvent(FFrame& Stack, RESULT_DECL);
    void execRoadieRunEndEvent(FFrame& Stack, RESULT_DECL);
    void execRoadieRunStartEvent(FFrame& Stack, RESULT_DECL);
    void execExitVehicleEvent(FFrame& Stack, RESULT_DECL);
    void execEnterVehicleEvent(FFrame& Stack, RESULT_DECL);
    void execExitAimModeEvent(FFrame& Stack, RESULT_DECL);
    void execEnterAimModeEvent(FFrame& Stack, RESULT_DECL);
    void execReloadFailureEvent(FFrame& Stack, RESULT_DECL);
    void execReloadSuperSweetSpotSuccessEvent(FFrame& Stack, RESULT_DECL);
    void execReloadSweetSpotSuccessEvent(FFrame& Stack, RESULT_DECL);
    void execReloadNormalSuccessEvent(FFrame& Stack, RESULT_DECL);
    void execReloadAttemptEvent(FFrame& Stack, RESULT_DECL);
    void execThrowGrenadeEvent(FFrame& Stack, RESULT_DECL);
    void execCreateCoverEvent(FFrame& Stack, RESULT_DECL);
    void execExitCoverEvent(FFrame& Stack, RESULT_DECL);
    void execEnterCoverEvent(FFrame& Stack, RESULT_DECL);
    void execStartCoop(FFrame& Stack, RESULT_DECL);
    void execCameraInversionSet(FFrame& Stack, RESULT_DECL);
    void execDifficultySettingSet(FFrame& Stack, RESULT_DECL);
    void execChoosePathEvent(FFrame& Stack, RESULT_DECL);
};

class AWalkVolume : public APhysicsVolume
{
    DECLARE_CLASS(AWalkVolume, APhysicsVolume, UObject, 0x0, "WarfareGame", "Engine")

    BITFIELD bActive : 1;
};

class AWarAI_Berzerker : public AWarAI_Drone
{
    DECLARE_CLASS(AWarAI_Berzerker, AWarAI_Drone, UObject, 0x4, "WarfareGame", "AI")

    void AddNoiseError(FVector& location) override; // 0x324, 821a9f28
    BITFIELD bPreparingCharge : 1;
    BITFIELD bDirectCharge : 1;
    BITFIELD bChargeAgain : 1;
    class AActor* ChargeActor;
    FVector ChargeLocation;
    FVector ChargePivot;
    FLOAT ChargeUpdateTime;
    BYTE ChargeBreakCount;
    TArray<class AActor*> ChargeHitList{NoInit};
    FLOAT MaxSearchTime;
    FLOAT ChargeAdjustFOV;
    FLOAT ChargeAdjustDist;
    FLOAT NextHearTime;
    FVector2D SniffTime;
    INT NumFootSteps;
};

class AWarAI_Corpser : public AWarAI_Drone
{
    DECLARE_CLASS(AWarAI_Corpser, AWarAI_Drone, UObject, 0x4, "WarfareGame", "AI")

    class AActor* StabVictim;
    FLOAT WretchTurtleTime;
    FLOAT InitialAttackDelay;
    BITFIELD bJustRetreated : 1;
    BITFIELD bDebugAttacking : 1;
    class APawn_GeistCorpser* Corpser;
};

class AWarAI_Corpser_Encroacher : public AActor
{
    DECLARE_CLASS(AWarAI_Corpser_Encroacher, AActor, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL ShouldTrace(class UPrimitiveComponent* primitive, class AActor* source, DWORD traceFlags) override; // 0x13c, 821a8188
    INT LegIdx;
};

class AWarAI_Wretch : public AWarAI_Drone
{
    DECLARE_CLASS(AWarAI_Wretch, AWarAI_Drone, UObject, 0x4, "WarfareGame", "AI")

    void UpdatePawnRotation() override; // 0x2f0, 821ac310
    FVector2D CircleDistance;
    FVector CirclePoint;
    FLOAT LastScreamTime;
};

class AWarAirPathNode : public APathNode
{
    DECLARE_CLASS(AWarAirPathNode, APathNode, UObject, 0x0, "WarfareGame", "Engine")

    void FindBase() override {} // 0xd0, 82482408
    UBOOL CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance) override; // 0x2b8, 82194208
};

class AWarPickupFactory : public APickupFactory
{
    DECLARE_CLASS(AWarPickupFactory, APickupFactory, UObject, 0x1, "WarfareGame", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 821ee268
    FActionInfo PickupAction{NoInit};
    FCanvasIcon NoSymbolIcon;
    BITFIELD bDrawNoSymbolIfNeeded : 1;
};

class UWarAnim_AimOffset : public UAnimNodeAimOffset
{
    DECLARE_CLASS(UWarAnim_AimOffset, UAnimNodeAimOffset, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    UBOOL CanBlendOutFrom() override;
    UBOOL CanBlendTo() override;
    FVector2D GetAim() override;
    void PostAimProcessing(FVector2D& aim) override;
    class AWarPawn* WarPawnOwner;
    class UWarAnim_Mirror_Master* MirrorNode;
    FLOAT TurnInPlaceOffset;
    BITFIELD bIsMirrorTransition : 1;
    BITFIELD bOnlyUpdateIn360Aiming : 1;
    FLOAT LastAimX;
    BITFIELD bInterpolating : 1;
    FLOAT InterpSpeed;
};

class UWarAnim_BlendList : public UAnimNodeBlendList
{
    DECLARE_CLASS(UWarAnim_BlendList, UAnimNodeBlendList, UObject, 0x0, "WarfareGame", "Engine")

    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    FLOAT SliderPosition;
    TArray<FLOAT> ChildBlendInTime{NoInit};
};

class UWarAnim_BaseBlendNode : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BaseBlendNode, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnBecomeRelevant() override;
    BITFIELD bInitialized : 1;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendAnimsByAim : public UAnimNodeSequenceBlendBase
{
    DECLARE_CLASS(UWarAnim_BlendAnimsByAim, UAnimNodeSequenceBlendBase, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 1; }
    INT GetSliderType(INT sliderIndex) const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    virtual FVector2D GetAim(); // 0x130, 8219dba0
    FVector2D Aim;
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    FVector2D AngleOffset;
    FName AnimName_LU{NoInit};
    FName AnimName_LC{NoInit};
    FName AnimName_LD{NoInit};
    FName AnimName_CU{NoInit};
    FName AnimName_CC{NoInit};
    FName AnimName_CD{NoInit};
    FName AnimName_RU{NoInit};
    FName AnimName_RC{NoInit};
    FName AnimName_RD{NoInit};
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendAnimsByDirection : public UAnimNodeSequenceBlendBase
{
    DECLARE_CLASS(UWarAnim_BlendAnimsByDirection, UAnimNodeSequenceBlendBase, UObject, 0x0, "WarfareGame", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnBecomeRelevant() override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    FLOAT BlendSpeed;
    FLOAT DirAngle;
    FLOAT LastRelevantTime;
    BITFIELD bInterpolateWeights : 1;
};

class UWarAnim_BlendByBlindUpStance : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendByBlindUpStance, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    class AWarPawn* WarPawnOwner;
    class AWarWeapon* Weapon;
};

class UWarAnim_BlendByCoverDirection : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendByCoverDirection, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendByCoverType : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendByCoverType, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnBecomeRelevant() override;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendBySpeed : public UAnimNodeBlendList
{
    DECLARE_CLASS(UWarAnim_BlendBySpeed, UAnimNodeBlendList, UObject, 0x0, "WarfareGame", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    virtual FLOAT CalcSpeed(); // 0x134, 8219bec0
    void OnBecomeRelevant() override; // 0xec, 823da678
    FLOAT Speed;
    INT LastChannel;
    FLOAT BlendUpTime;
    FLOAT BlendDownTime;
    FLOAT BlendDownPerc;
    TArray<FLOAT> Constraints{NoInit};
};

class UWarAnim_BlendBySpeedDirection : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendBySpeedDirection, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnBecomeRelevant() override;
    class AWarPawn* WarPawnOwner;
    INT LastChildIndex;
};

class UWarAnim_BlendByTargetingMode : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendByTargetingMode, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    class AWarPawn* WarPawnOwner;
    class AWarWeapon* Weapon;
    BITFIELD bMergeAimFiringIntoIdle : 1;
    BITFIELD bMergeAimIdleIntoIdleReady : 1;
    BITFIELD bMergeDownSightsIntoAim : 1;
    BITFIELD bMergeDownSightsFireIntoIdle : 1;
    FLOAT Aim2IdleBlendOutTime;
};

class UWarAnim_BlendByTransition : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendByTransition, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnBecomeRelevant() override;
    void OnCeaseRelevant() override;
    UBOOL CanBlendOutFrom() override;
    UBOOL CanBlendTo() override;
    void OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime) override;
    UBOOL StartIntro();  // 8219acd0
    UBOOL StartOutro();  // 8219ae50
    void StopChild(INT childIndex); // 8219af78 and 8219b028
    UBOOL IsSequenceOf(INT childIndex, const UAnimNodeSequence* sequence); // 8219b0d8 and 8219b1a8
    class AWarPawn* WarPawnOwner;
    BITFIELD bPlayingIntro : 1;
    BITFIELD bPlayingOutro : 1;
    BITFIELD bPlayedOutro : 1;
};

class UWarAnim_BlendByWeaponFire : public UAnimNodeBlend
{
    DECLARE_CLASS(UWarAnim_BlendByWeaponFire, UAnimNodeBlend, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    class AWarPawn* WarPawnOwner;
    FLOAT MaxFireBlendWeight;
    FLOAT BlendInTime;
    FLOAT BlendOutTime;
};

class UWarAnim_BlendByWeaponType : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_BlendByWeaponType, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendPerBone : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UWarAnim_BlendPerBone, UAnimNodeBlendBase, UObject, 0x0, "WarfareGame", "Engine")

    void SetMaskWeight(INT maskIndex, FLOAT desiredWeight, FLOAT blendTime); // 821a3ae8
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void PostEditChange(UProperty* property) override;
    UBOOL CanBlendOutFrom() override;
    UBOOL CanBlendTo() override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    void SetChildTotalWeight(INT childIndex, FLOAT totalWeight) override;
    void OnAddChild(INT childIndex) override;
    void OnRemoveChild(INT childIndex) override;
    void RenameChildConnectors() override;
    virtual void BuildMaskWeights(INT maskIndex); // 0x130, 821a34f8
    virtual void CacheWeightRuleNodes(); // 0x134, 821a2d48
    class AWarPawn* WarPawnOwner;
    TArray<FPerBoneMaskInfo> MaskList{NoInit};
    BYTE RotationBlendType;
    TArray<FBoneAtom> SourceAtoms{NoInit};
    TArray<FMatrix> SourceMeshSpaceTM{NoInit};
    TArray<FMatrix> ResultMeshSpaceTM{NoInit};

    void execSetMaskWeight(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_Corpser_BlendClaw : public UAnimNodeBlendMultiBone
{
    DECLARE_CLASS(UWarAnim_Corpser_BlendClaw, UAnimNodeBlendMultiBone, UObject, 0x0, "WarfareGame", "Engine")

    virtual class UAnimNodeSequence* PlayAttackAnim(INT legIdx, FLOAT inTargetWeight, FName animSeqName); // 0x134, 8219b6f8
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    TArray<FLOAT> TargetWeight{NoInit};
    TArray<FLOAT> BlendTimeToGo{NoInit};
    TArray<FLOAT> ChildBlendInTime{NoInit};
    TArray<FLOAT> ChildBlendOutTime{NoInit};

    void execPlayAttackAnim(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_CoverBlend : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_CoverBlend, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    class AWarPawn* WarPawnOwner;
    BITFIELD bUpdatePawnActionFiringFlag : 1;
    BITFIELD : 0;
    BYTE AnimCoverAction;
};

class UWarAnim_DirectionalMove2Idle : public UWarAnim_BlendAnimsByDirection
{
    DECLARE_CLASS(UWarAnim_DirectionalMove2Idle, UWarAnim_BlendAnimsByDirection, UObject, 0x0, "WarfareGame", "Engine")

    void PlayTransition(FName transitionName, FLOAT startTime); // 8219d5b8
    TArray<FDTransInfo> DTransList{NoInit};
};

class UWarAnim_Mirror_Master : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UWarAnim_Mirror_Master, UAnimNodeBlendBase, UObject, 0x0, "WarfareGame", "Engine")

    void MirrorBodyStanceNode(class UWarAnim_Slot* slotNode, UBOOL bBeginTransition, UBOOL bMirrorAnimation); // 8219a4f8
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    // the transition node that counts most, the one named for the cover first
    UWarAnim_Mirror_TransitionBlend* GetTransitionNode(); // 82199a60
    void BlendDriveControlsOut(); // 8219a308
    void BlendTransitionOut(FLOAT blendTime); // 8219a3b0
    FLOAT BlendInTime;
    FLOAT BlendOutTime;
    FLOAT BlendOutTimeToGo;
    BITFIELD bForceMirrorTransitionAnimInCover : 1;
    BITFIELD bLockBlendOut : 1;
    class AWarPawn* WarPawnOwner;
    BITFIELD bPlayingTransition : 1;
    BITFIELD bDelayUntilMasterRelevant : 1;
    BITFIELD bBlendingOut : 1;
    BITFIELD bEditorMirrored : 1;
    BITFIELD bEditorInCover : 1;
    BITFIELD bPendingIsMirrored : 1;
    BITFIELD bIsMirrored : 1;
    BITFIELD bToggledMirrorStatus : 1;
    TArray<class UWarAnim_Mirror_TransitionBlend*> TransitionNodes{NoInit};
    class UAnimNodeSynch* SynchNode;
    FName GroupName{NoInit};
    TArray<class UWarAnim_Slot*> BodyStanceNodes{NoInit};
    TArray<FName> Drive_SkelControlNames{NoInit};
    TArray<class USkelControlBase*> Drive_SkelControls{NoInit};

    void execMirrorBodyStanceNode(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_Mirror_TransitionBlend : public UAnimNodeBlend
{
    DECLARE_CLASS(UWarAnim_Mirror_TransitionBlend, UAnimNodeBlend, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    TArray<class UAnimNodeSequence*> SeqNodes{NoInit};
};

class UWarAnim_MovementNode : public UAnimNodeBlendList
{
    DECLARE_CLASS(UWarAnim_MovementNode, UAnimNodeBlendList, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    void CacheNodes(); // 8219c430
    FTransInfo* FindTransition(TArray<FTransInfo>& transitions); // 8219c6e0
    void PlayTransition(FTransInfo* info); // 8219c898
    void KeepTransition(const FTransInfo* info); // 8219ca30
    UBOOL IsTransitionEnding(FLOAT timeLeft); // 8219cb00
    void StopTransition(UBOOL bKeepMoving); // 8219cb70
    FLOAT CalcSpeed(); // 8219cca8
    BYTE SpeedType;
    BITFIELD : 0;
    BITFIELD bScaleAnimationsPlayRateBySpeed : 1;
    BITFIELD bScaleConstraintsByBaseSpeed : 1;
    BITFIELD bShouldHandleTransitions : 1;
    BITFIELD bPlayingTransitionToIdle : 1;
    class AWarPawn* WarPawnOwner;
    FLOAT Speed;
    FLOAT IdleBlendOutTime;
    FLOAT BlendUpTime;
    FLOAT BlendDownTime;
    FLOAT BlendDownPerc;
    FLOAT MoveCycleFirstStepStartPosition;
    class UAnimNodeSynch* SynchNode;
    FName Name_SynchNode{NoInit};
    FName Name_SynchGroupName{NoInit};
    FLOAT TransitionBlendOutTime;
    TArray<class UWarAnim_DirectionalMove2Idle*> TransitionNodes{NoInit};
    FLOAT PrevGroupRelPos;
    FLOAT GroupRelPos;
    TArray<FMovementDef> Movements{NoInit};
    void* LastTransInfo;
    FLOAT TransWeightResumeTheshold;
};

class UWarAnim_ReverseByDirection : public UAnimNodeSequence
{
    DECLARE_CLASS(UWarAnim_ReverseByDirection, UAnimNodeSequence, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    BITFIELD bInvertDirection : 1;
    BITFIELD bReversed : 1;
    FLOAT SliderPosition;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_Slot : public UAnimNodeSlot
{
    DECLARE_CLASS(UWarAnim_Slot, UAnimNodeSlot, UObject, 0x0, "WarfareGame", "Engine")

    void AddToSynchGroup(FName groupName); // 821a26e0
    void SetActorAnimEndNotification(UBOOL bNewStatus); // 821a2650
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnAddChild(INT childIndex) override;
    void OnRemoveChild(INT childIndex) override;
    FLOAT PlayCustomAnim(FName animName, FLOAT rate, FLOAT blendInTime, FLOAT blendOutTime, UBOOL bLooping, UBOOL bOverride); // 821a2420
    void SetActiveChild(INT childIndex, FLOAT blendTime); // 821a2b18
    BITFIELD bIsPlayingCustomAnim : 1;
    FLOAT PendingBlendOutTime;
    INT CustomChildIndex;
    INT TargetChildIndex;
    TArray<FLOAT> TargetWeight{NoInit};
    FLOAT BlendTimeToGo;
    class UAnimNodeSynch* SynchNode;

    void execAddToSynchGroup(FFrame& Stack, RESULT_DECL);
    void execSetRootBoneAxisOption(FFrame& Stack, RESULT_DECL);
    void execGetCustomAnimNodeSeq(FFrame& Stack, RESULT_DECL);
    void execSetActorAnimEndNotification(FFrame& Stack, RESULT_DECL);
    void execSetCustomAnim(FFrame& Stack, RESULT_DECL);
    void execStopCustomAnim(FFrame& Stack, RESULT_DECL);
    void execGetPlayedAnimation(FFrame& Stack, RESULT_DECL);
    void execPlayCustomAnimByDuration(FFrame& Stack, RESULT_DECL);
    void execPlayCustomAnim(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_TurnInPlace : public UAnimNodeBlend
{
    DECLARE_CLASS(UWarAnim_TurnInPlace, UAnimNodeBlend, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    UBOOL CanBlendOutFrom() override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    BITFIELD bInitialized : 1;
    BITFIELD bRootRotInitialized : 1;
    INT LastPawnYaw;
    FLOAT PawnRotationRate;
    INT LastRootBoneYaw;
    INT YawOffset;
    BITFIELD bDelayBlendOutToPlayAnim : 1;
    BITFIELD bPlayingTurnTransition : 1;
    FLOAT RelativeOffset;
    class AWarPawn* WarPawnOwner;
    TArray<class UWarAnim_AimOffset*> OffsetNodes{NoInit};
    TArray<FRotTransitionInfo> RotTransitions{NoInit};
    FLOAT TransitionBlendTime;
    INT CurrentTransitionIndex;
    FLOAT TransitionThresholdAngle;
    TArray<class UWarAnim_TurnInPlace_Player*> PlayerNodes{NoInit};
};

class UWarAnim_TurnInPlace_Player : public UAnimNodeSequence
{
    DECLARE_CLASS(UWarAnim_TurnInPlace_Player, UAnimNodeSequence, UObject, 0x0, "WarfareGame", "Engine")

    void PlayTransition(FName transitionName); // 821a06f8
    TArray<FTIP_Transition> TIP_Transitions{NoInit};
};

class UWarAnim_TurnInPlace_Rotator : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UWarAnim_TurnInPlace_Rotator, UAnimNodeBlendBase, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    class UWarAnim_TurnInPlace* TurnInPlaceNode;
};

class UWarAnim_UpperBodyIKHack : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UWarAnim_UpperBodyIKHack, UAnimNodeBlendBase, UObject, 0x0, "WarfareGame", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void PostEditChange(UProperty* property) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    void UpdateListOfRequiredBones(); // 821a0900
    class UWarAnim_Mirror_Master* MirrorNode;
    TArray<FBoneCopyInfo> BoneCopyArray{NoInit};
    TArray<FBoneCopyInfo> BoneCopyArrayMirrored{NoInit};
    TArray<BYTE> RequiredBones{NoInit};
    TArray<BYTE> RequiredBonesMirrored{NoInit};
    TArray<FMatrix> BoneTM{NoInit};
};

class UWarAnim_Wretch_BaseBlendNode : public UWarAnim_BaseBlendNode
{
    DECLARE_CLASS(UWarAnim_Wretch_BaseBlendNode, UWarAnim_BaseBlendNode, UObject, 0x0, "WarfareGame", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
};

class UWarAnim_Wretch_JumpAttack : public UWarAnim_BlendList
{
    DECLARE_CLASS(UWarAnim_Wretch_JumpAttack, UWarAnim_BlendList, UObject, 0x0, "WarfareGame", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime) override;
    BYTE AttackState;
};

class UWarAnimNotify_ToggleSkelControl : public UAnimNotify
{
    DECLARE_CLASS(UWarAnimNotify_ToggleSkelControl, UAnimNotify, UObject, 0x0, "WarfareGame", "Engine")

    void Notify(UAnimNodeSequence* nodeSequence) override;
    BITFIELD bTurnOn : 1;
    FLOAT BlendTime;
    TArray<FCtrlInfo> Controls{NoInit};
};

class UWarCameraMode : public UCameraMode
{
    DECLARE_CLASS(UWarCameraMode, UCameraMode, UObject, 0x4, "WarfareGame", "Camera")

    virtual FVector GetCameraOriginOffset(class APawn* targetPawn) { return {}; } // 0xd8, 8254a730
    virtual UBOOL ShouldFollowTarget(class APawn* cameraTarget, FLOAT& pitchInterpSpeed, FLOAT& yawInterpSpeed, FLOAT& rollInterpSpeed); // 0xd4, 821b1708
    virtual UBOOL LockedToViewTarget(class APawn* cameraTarget); // 0xd0, 821b1608
    virtual UBOOL UseDirectLookMode(class APawn* cameraTarget); // 0xcc, 821b1688
    virtual void GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High); // 0xc8, 821b17c0
    FVector GetViewOffset(class APawn* viewedPawn, FLOAT deltaTime, FRotator& viewRotation); // 821ae3f8
    FVector PawnRelativeOffset;
    FLOAT FOVAngle;
    FLOAT BlendTime;
    BITFIELD bLockedToViewTarget : 1;
    BITFIELD bDirectLook : 1;
    BITFIELD bFollowTarget : 1;
    BITFIELD bCanHijackCamera : 1;
    BITFIELD bDoPredictiveAvoidance : 1;
    BITFIELD bValidateWorstLoc : 1;
    FLOAT FollowingInterpSpeed_Pitch;
    FLOAT FollowingInterpSpeed_Yaw;
    FLOAT FollowingInterpSpeed_Roll;
    FLOAT FollowingCameraVelThreshold;
    FLOAT LazyCamSpeed;
    FVector StrafeLeftAdjustment;
    FVector StrafeRightAdjustment;
    FLOAT StrafeOffsetScalingThreshold;
    FLOAT StrafeOffsetInterpSpeedIn;
    FLOAT StrafeOffsetInterpSpeedOut;
    FVector LastStrafeOffset;
    FVector RunFwdAdjustment;
    FVector RunBackAdjustment;
    FLOAT RunOffsetScalingThreshold;
    FLOAT RunOffsetInterpSpeedIn;
    FLOAT RunOffsetInterpSpeedOut;
    FVector LastRunOffset;
    FVector WorstLocOffset;
    FViewOffsetData ViewOffset;
    FViewOffsetData ViewOffset_ViewportAdjustments[6];

    void execGetViewOffset(FFrame& Stack, RESULT_DECL);
    void execGetCameraOriginOffset(FFrame& Stack, RESULT_DECL);
    void execShouldFollowTarget(FFrame& Stack, RESULT_DECL);
    void execLockedToViewTarget(FFrame& Stack, RESULT_DECL);
    void execUseDirectLookMode(FFrame& Stack, RESULT_DECL);
    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCam_Cover : public UWarCameraMode
{
    DECLARE_CLASS(UWarCam_Cover, UWarCameraMode, UObject, 0x4, "WarfareGame", "Camera")

    FVector PawnRel_Posture_Standing;
    FVector PawnRel_Posture_MidLevel;
    FVector PawnRel_Mod_MidLvlBlindUp;
    FVector PawnRel_Mod_PopUp;
    FVector PawnRel_Mod_360Aim_PopUp;
    FVector PawnRel_Mod_Lean_Standing;
    FVector PawnRel_Mod_Lean_MidLevel;
    FVector PawnRel_Mod_Lean_360Aim_Standing;
    FVector PawnRel_Mod_Lean_360Aim_MidLevel;
    FVector PawnRel_Mod_CoverEdge;
    FRotator ViewMaxLimit;
    FRotator ViewMaxLimit_Lean;
    FRotator ViewMaxLimit_Circular;
    FRotator ViewMinLimit;
    FRotator ViewMinLimit_Lean;
    FRotator ViewMinLimit_Circular;
    INT LastCoverYaw;
    FVector WorstLocOffsetLow;
    FLOAT CoverAngLimit;
    FLOAT MaxYawAdjRate;
};

class UWarCam_CoverTargeting : public UWarCam_Cover
{
    DECLARE_CLASS(UWarCam_CoverTargeting, UWarCam_Cover, UObject, 0x4, "WarfareGame", "Camera")

    FVector GetCameraOriginOffset(class APawn* targetPawn) override; // 0xd8, 821b2058
    FVector LeanOriginOffset;
    FVector LeanOriginOffsetLow;

    void execGetCameraOriginOffset(FFrame& Stack, RESULT_DECL);
};

class UWarCam_Turret : public UWarCameraMode
{
    DECLARE_CLASS(UWarCam_Turret, UWarCameraMode, UObject, 0x4, "WarfareGame", "Camera")

    void GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) override; // 0xc8, 821b1cc0

    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCam_TurretTargeting : public UWarCam_Turret
{
    DECLARE_CLASS(UWarCam_TurretTargeting, UWarCam_Turret, UObject, 0x4, "WarfareGame", "Camera")

    void GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) override; // 0xc8, 821b1e40

    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCam_Vehicle : public UWarCameraMode
{
    DECLARE_CLASS(UWarCam_Vehicle, UWarCameraMode, UObject, 0x4, "WarfareGame", "Camera")

    UBOOL ShouldFollowTarget(class APawn* cameraTarget, FLOAT& pitchInterpSpeed, FLOAT& yawInterpSpeed, FLOAT& rollInterpSpeed) override; // 0xd4, 821b1728
    UBOOL LockedToViewTarget(class APawn* cameraTarget) override; // 0xd0, 821b1618
    UBOOL UseDirectLookMode(class APawn* cameraTarget) override; // 0xcc, 821b1698
    void GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) override; // 0xc8, 821b1d58

    void execShouldFollowTarget(FFrame& Stack, RESULT_DECL);
    void execUseDirectLookMode(FFrame& Stack, RESULT_DECL);
    void execLockedToViewTarget(FFrame& Stack, RESULT_DECL);
    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCam_VehicleTurret : public UWarCameraMode
{
    DECLARE_CLASS(UWarCam_VehicleTurret, UWarCameraMode, UObject, 0x4, "WarfareGame", "Camera")

    void GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) override; // 0xc8, 821b1f08

    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCam_VehicleTurretTargeting : public UWarCam_VehicleTurret
{
    DECLARE_CLASS(UWarCam_VehicleTurretTargeting, UWarCam_VehicleTurret, UObject, 0x4, "WarfareGame", "Camera")

    void GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) override; // 0xc8, 821b2000

    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCamMod_CameraBone : public UWarCameraModifier
{
    DECLARE_CLASS(UWarCamMod_CameraBone, UWarCameraModifier, UObject, 0x4, "WarfareGame", "Camera")

    FRotator CalcDeltaRot(FRotator cameraRootRot, FRotator cameraBoneRot, FRotator pawnRot); // 821ae708
    FName CameraBoneName{NoInit};
    FName CameraBoneRootName{NoInit};
    class AWarPawn* Pawn;
    BITFIELD bInitialized : 1;
    BITFIELD bDisableAmbientCameraMotion : 1;
    BITFIELD bOXMShakyCamDampening : 1;
    class USkeletalMeshComponent* Mesh;
    FLOAT InCombatAlphaBonus;
    FLOAT AlphaWhenIdle;
    FVector MaxTranslation;
    FLOAT AlphaInterpSpeed;
    BYTE CameraAnimOption;
    FLOAT OXMShakyCamDampeningFactor;
    FLOAT RoadieRunShakyCamDampeningFactor;

    void execCalcDeltaRot(FFrame& Stack, RESULT_DECL);
};

class UWarCheatManager : public UCheatManager
{
    DECLARE_CLASS(UWarCheatManager, UCheatManager, AWarPC, 0x0, "WarfareGame", "Engine")

    class UOnlineProfileSettings* ReadSettingsRequest;
    class UOnlineProfileSettings* WriteSettingsRequest;
    FScriptDelegate __OnReadProfileSettingsComplete__Delegate{NoInit};
};

class AWarCheckpoint : public APathNode
{
    DECLARE_CLASS(AWarCheckpoint, APathNode, UObject, 0x0, "WarfareGame", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 821b50b8
    FString MapName{NoInit};
    FString CheckpointName{NoInit};
    BITFIELD bIsLevelBeginning : 1;
    FLOAT TeleportDistance;
    FLOAT TeleportZDistance;
    TArray<FCheckpointOverride> Overrides{NoInit};
    TArray<class ANavigationPoint*> MarcusTeleportSpots{NoInit};
    TArray<class ANavigationPoint*> DomTeleportSpots{NoInit};
    FLOAT ChapterLoadTextureWarmupPause;
    FLOAT CheckpointLoadTextureWarmupPause;
};

class AWarCheckpointManager : public AActor
{
    DECLARE_CLASS(AWarCheckpointManager, AActor, UObject, 0x0, "WarfareGame", "Engine")

    virtual UBOOL MEMDEBUG_StreamNextChapter(); // 0x2a4, 821bab98
    virtual UBOOL IsCheckpointInCurrentPMap(); // 0x2a0, 821ba838
    virtual void ToggleCheckpointMethod() {} // 0x29c, 82482408
    virtual UBOOL HasCheckpoint() { return 1; } // 0x298, 823e2388
    virtual void DelayedLoadCheckpoint(class AWarPC* caller); // 0x294, 821b95b0
    virtual UBOOL GenerateCheckpointData(); // 0x288, 821b8a18
    virtual UBOOL SaveCheckpointData(const FString& overrideFilename); // 0x28c, 821b8998
    virtual UBOOL LoadCheckpointData(const FString& overrideFilename); // 0x290, 821b94d8
    class AWarCheckpoint* CurrCheckpoint;
    TArray<BYTE> CheckpointData{NoInit};
    INT CheckpointVersion;
    FString SaveGameFriendlyName{NoInit};

    void execMEMDEBUG_StreamNextChapter(FFrame& Stack, RESULT_DECL);
    void execGetChapterNumberFromLinearOrder(FFrame& Stack, RESULT_DECL);
    void execGetLinearOrderFromChapterNumber(FFrame& Stack, RESULT_DECL);
    void execIsCheckpointInCurrentPMap(FFrame& Stack, RESULT_DECL);
    void execToggleCheckpointMethod(FFrame& Stack, RESULT_DECL);
    void execHasCheckpoint(FFrame& Stack, RESULT_DECL);
    void execLoadCheckpointData(FFrame& Stack, RESULT_DECL);
    void execSaveCheckpointData(FFrame& Stack, RESULT_DECL);
    void execDelayedLoadCheckpoint(FFrame& Stack, RESULT_DECL);
    void execGenerateCheckpointData(FFrame& Stack, RESULT_DECL);
};

class UWarCoopGameSearch_DataStore : public UUIDataStore_OnlineGameSearch
{
    DECLARE_CLASS(UWarCoopGameSearch_DataStore, UUIDataStore_OnlineGameSearch, UObject, 0x8, "WarfareGame", "Game")

    INT GetElementCount(FName fieldName) override; // 8218c350
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 8218c3d8
};

class UWarCoopGameSettings : public UOnlineGameSettings
{
    DECLARE_CLASS(UWarCoopGameSettings, UOnlineGameSettings, UObject, 0x0, "WarfareGame", "Engine")

};

class AWarCountdownObj : public AActor
{
    DECLARE_CLASS(AWarCountdownObj, AActor, UObject, 0x0, "WarfareGame", "Engine")

};

class UWarProfileSettings : public UOnlineProfileSettings
{
    DECLARE_CLASS(UWarProfileSettings, UOnlineProfileSettings, UObject, 0x0, "WarfareGame", "Engine")

    virtual void DumpAchievementProgress(); // 0x164, 821fa0b0
    virtual INT UpdateCoopChapter(INT chapter); // 0x160, 821f9fe0
    virtual void ResetActiveReloadInARowCount(); // 0x15c, 821f9e08
    virtual UBOOL IncrementActiveReloadInARowCount(); // 0x158, 821f9e80
    virtual UBOOL IncrementActiveReloadCount(); // 0x154, 821f9f30
    virtual UBOOL UpdateAroundTheWorld(INT mapContextId); // 0x150, 821f9d68
    virtual UBOOL IncrementMixItUp(INT netGameType); // 0x14c, 821f9ca8
    virtual void ResetCantTouchUs(); // 0x148, 821f9c90
    virtual UBOOL IncrementCantTouchUs(); // 0x144, 821f9c08
    virtual UBOOL UpdateSeriously(INT amount); // 0x140, 821f9b70
    virtual UBOOL UpdateRankedStat100(INT rankedStat, INT amount); // 0x13c, 821f9af0
    virtual UBOOL HasCompletedGame(); // 0x138, 821f9a50
    virtual UBOOL HasCompletedAct(INT actNum, INT difficulty); // 0x134, 821f9920
    virtual void UnlockChapterByDifficulty(INT chapterNum, INT difficulty); // 0x130, 821f98b0
    virtual INT GetNumCycleMaps(); // 0x12c, 821f7ef8
    virtual INT GetCycleMapIndex(INT cycleIdx); // 0x128, 821f7e58
    virtual UBOOL IsChapterUnlocked(INT chapterNum); // 0x120, 821f7c50
    virtual UBOOL ReallyUnlockChapter(INT chapterNum); // 0x11c, 821f7bd0
    virtual UBOOL GetProfileSettingValueMappingIndex(INT profileSettingId, INT& valueIndex); // 0x118, 82184a70
    virtual UBOOL GetProfileSettingMappings(INT profileSettingId, TArray<FIdToStringMapping>& values); // 0x114, 821849b8
    virtual UBOOL GetCycleMap(INT cycleIdx, FString& mapName); // 0x124, 821f7cb8
    void SetToDefaults() override; // 0x100, 821fa358

    void execDumpAchievementProgress(FFrame& Stack, RESULT_DECL);
    void execUpdateCoopChapter(FFrame& Stack, RESULT_DECL);
    void execResetActiveReloadInARowCount(FFrame& Stack, RESULT_DECL);
    void execIncrementActiveReloadInARowCount(FFrame& Stack, RESULT_DECL);
    void execIncrementActiveReloadCount(FFrame& Stack, RESULT_DECL);
    void execUpdateAroundTheWorld(FFrame& Stack, RESULT_DECL);
    void execIncrementMixItUp(FFrame& Stack, RESULT_DECL);
    void execResetCantTouchUs(FFrame& Stack, RESULT_DECL);
    void execIncrementCantTouchUs(FFrame& Stack, RESULT_DECL);
    void execUpdateSeriously(FFrame& Stack, RESULT_DECL);
    void execUpdateRankedStat100(FFrame& Stack, RESULT_DECL);
    void execHasCompletedGame(FFrame& Stack, RESULT_DECL);
    void execHasCompletedAct(FFrame& Stack, RESULT_DECL);
    void execUnlockChapterByDifficulty(FFrame& Stack, RESULT_DECL);
    void execGetNumCycleMaps(FFrame& Stack, RESULT_DECL);
    void execGetCycleMapIndex(FFrame& Stack, RESULT_DECL);
    void execGetCycleMap(FFrame& Stack, RESULT_DECL);
    void execGetNumCogTagsCollected(FFrame& Stack, RESULT_DECL);
    void execGiveCogTag(FFrame& Stack, RESULT_DECL);
    void execHasAllCogTagsInGroup(FFrame& Stack, RESULT_DECL);
    void execHasCogTag(FFrame& Stack, RESULT_DECL);
    void execIsChapterUnlocked(FFrame& Stack, RESULT_DECL);
    void execReallyUnlockChapter(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValueMappingIndex(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingMappings(FFrame& Stack, RESULT_DECL);
    void execSetToDefaults(FFrame& Stack, RESULT_DECL);
};

class AWarCrimsonOmenPickupFactory : public AWarPickupFactory
{
    DECLARE_CLASS(AWarCrimsonOmenPickupFactory, AWarPickupFactory, UObject, 0x0, "WarfareGame", "Engine")

    class USoundCue* TagPickupSound;
    BYTE TagID;
    BITFIELD : 0;
    BITFIELD bInitialTagStateSet : 1;
    BITFIELD bVisible : 1;
    BITFIELD bDidInitialReplication : 1;
};

class AWarDestructibleObject : public AActor
{
    DECLARE_CLASS(AWarDestructibleObject, AActor, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL ShouldTrace(class UPrimitiveComponent* primitive, class AActor* source, DWORD traceFlags) override; // 0x13c, 823bbda0
    virtual void DamageSubObject(INT objIdx, INT damage, class AController* eventInstigator, class UClass* damType); // 0x29c, 821f7960
    virtual void OneTimeInit(); // 0x298, 821f54a0
    virtual void ApplyDamageMod(INT objIdx, INT modIdx, UBOOL bPartial, class AController* damageInstigator); // 0x294, 821f78a8
    virtual void SetSubObjectStaticMesh(FDestructibleSubobject& subObj, class UStaticMesh* SM); // 0x290, 821f5640
    virtual void SetupComponents(); // 0x28c, 821f5350
    virtual void UnDestroy(); // 0x288, 821f5f30
    void PostEditChange(UProperty* property) override; // 0x44, 821f55e8
    void ResetHealths(); // 821f53c8
    class USoundCue* AmbientSoundCue;
    class UAudioComponent* AmbientSoundComponent;
    BITFIELD bComponentsSetUp : 1;
    BITFIELD bLimitDamageTypes : 1;
    TArray<class UClass*> VulnerableToDamageType{NoInit};
    class ULightEnvironmentComponent* LightEnvironment;
    TArray<FDestructibleSubobject> SubObjects{NoInit};
    TArray<FLOAT> SubObjectHealths{NoInit};
    TArray<FLOAT> TempDamageCache{NoInit};
    TArray<class ACoverLink*> AttachedCover{NoInit};
    INT ResetCount;
    FReplicatedDamageModInfo ReplicatedDamageMods[32];
    BYTE ProcessedMods[32];

    void execDamageSubObject(FFrame& Stack, RESULT_DECL);
    void execOneTimeInit(FFrame& Stack, RESULT_DECL);
    void execApplyDamageMod(FFrame& Stack, RESULT_DECL);
    void execSetSubObjectStaticMesh(FFrame& Stack, RESULT_DECL);
    void execSetupComponents(FFrame& Stack, RESULT_DECL);
    void execUnDestroy(FFrame& Stack, RESULT_DECL);
};

class AWarDroppedPickup : public ADroppedPickup
{
    DECLARE_CLASS(AWarDroppedPickup, ADroppedPickup, UObject, 0x800, "WarfareGame", "Engine")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220f330
    void physRigidBody(FLOAT deltaTime) override; // 0x1bc, 821fbb10
    FActionInfo PickupAction{NoInit};
    class UMaterialInstanceConstant* MIC_WeaponSkin;
    FCanvasIcon NoSymbolIcon;
    FRigidBodyState RBState;
    FLOAT AngErrorAccumulator;
};

class AWarGame : public AGameInfo
{
    DECLARE_CLASS(AWarGame, AGameInfo, UObject, 0x5, "WarfareGame", "Game")

    virtual UBOOL ProtectedByRepulsor(FVector testLocation); // 0x294, 821ee0b0
    virtual void RegisterGameWithLive(); // 0x28c, 821ee140
    virtual void LoadMultiPlayerSettings(const FString& gameTypeExtension); // 0x290, 821bd778
    INT MinPlayers;
    INT MinRankedPlayers;
    BYTE NumTeams;
    TArray<class AWarTeamInfo*> Teams{NoInit};
    class AGUDManager* UnscriptedDialogueManager;
    BITFIELD bAllowFriendlyFire : 1;
    BITFIELD bForceHeadShot : 1;
    BITFIELD bInCoopSplit : 1;
    BITFIELD bIsDedicatedListenServer : 1;
    BITFIELD bHostTamperedWithMatch : 1;
    class UUIScene* LobbyScene;
    TArray<class AKryllRepulsor*> KryllRepulsorCache{NoInit};
    class ARemoteSpeaker_Generic* GenericRemoteSpeaker;
    class ABattleStatusMonitor* BattleMonitor;
    FTeamEncouragementData EncouragementData[7]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
    class USoundCue* MarcusIsDownCue;
    class USoundCue* DomIsDownCue;

    void execProtectedByRepulsor(FFrame& Stack, RESULT_DECL);
    void execLoadMultiPlayerSettings(FFrame& Stack, RESULT_DECL);
    void execRegisterGameWithLive(FFrame& Stack, RESULT_DECL);
};

class UWarGameSettings : public UObject
{
    DECLARE_CLASS(UWarGameSettings, UObject, UObject, 0x4, "WarfareGame", "Game")

    UBOOL FindSetting(const class UUIObject* widget, FSettingInfo_Int*& setting); // 8217bb88
    UBOOL FindSetting(const class UUIObject* widget, FSettingInfo_Bool*& setting); // 8217bc08
    UBOOL FindSetting(const class UUIObject* widget, FSettingInfo_Float*& setting); // 8217bc88
    void ShowSetting(class UUIObject* widget); // 8217bd08
    UBOOL TakeSetting(class UUIObject* widget); // 8217be50
    void SaveSettings(class UUIScene* scene); // 8217bab0
    void ShowNextValue(class UUIObject* widget); // 8217c010
    FSettingInfo_Int Gore{NoInit};
    FSettingInfo_Bool LanguageFilter{NoInit};
    FSettingInfo_Int DisplayDevice{NoInit};
    FSettingInfo_Bool ClosedCaptioning{NoInit};
    FSettingInfo_Float Brightness{NoInit};
    FSettingInfo_Int Splitscreen{NoInit};
    FSettingInfo_Float MusicVolume{NoInit};
    FSettingInfo_Float EffectsVolume{NoInit};
    FSettingInfo_Bool InvertLook{NoInit};

    void execSaveInvertLook(FFrame& Stack, RESULT_DECL);
};

class AWarGameSP : public AWarGame
{
    DECLARE_CLASS(AWarGameSP, AWarGame, UObject, 0x4, "WarfareGame", "Game")

    class ARemoteSpeaker_COGAnya* Anya;
    BITFIELD bHasHostAcceptedAnInvite : 1;
    class ACoverLink_Stationary* CartCover;
    class AWarPC* CartPC;

    void execResetActorChannel(FFrame& Stack, RESULT_DECL);
};

class AWarGRI : public AGameReplicationInfo
{
    DECLARE_CLASS(AWarGRI, AGameReplicationInfo, UObject, 0x804, "WarfareGame", "Game")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220e498
    BYTE GameStatus;
    TArray<BYTE> MPTimerNotifcationFlags{NoInit};
    INT AutoStartDelay;
    INT HostStartDelay;
    INT EndOfRoundDelay;
    INT EndOfGameDelay;
    INT RoundTime;
    INT RoundCount;
    INT RoundDuration;
    BITFIELD bHasEnoughPlayers : 1;
    BITFIELD bIsCoop : 1;
    BITFIELD bIsDedicatedListenServer : 1;
    BITFIELD bKillPlayersAtExpiration : 1;
    BITFIELD bFinalFriendlyKill : 1;
    BITFIELD bAllowFriendlyFire : 1;
    TArray<FString> GameStatusText{NoInit};
    class AActor* WOP;
    class AHammerOfDawnBeamManagerBase* HODBeamManager;
    INT InitialRevivalTime;
    class APlayerReplicationInfo* FinalKiller;
    FLOAT EndTimeForDeathCountdown;
    class AWarCountdownObj* CountdownObj;
    TArray<class AHeadTrackTarget*> HeadTrackTargetCache{NoInit};
    INT NextHeadTrackTargetToUpdate;
    FString LastCOGStandingOnTeam{NoInit};
    FString LastLocustStandingOnTeam{NoInit};
    INT TheChapterPointToStartAt;
};

class AWarHUD : public AHUD
{
    DECLARE_CLASS(AWarHUD, AHUD, UObject, 0xc, "WarfareGame", "Game")

    virtual FString RetrieveObjectiveString(const FString& tagName); // 0x288, 821f95c8
    void ProcessEvent(UFunction* function, void* parms, void* result = nullptr) override;
    BITFIELD bMinimalHUD : 1;
    BITFIELD bTaccomNoOrders : 1;
    BITFIELD bInMultiplayerMode : 1;
    BITFIELD bMBDisabled : 1;
    BITFIELD bUnfriendlySpotted : 1;
    BITFIELD bDrawSniperZoom : 1;
    BITFIELD bPlayCinematic : 1;
    BITFIELD bRestrictScoreboard : 1;
    BITFIELD bHideHUDForUIScene : 1;
    BITFIELD bIsFadingCrosshairIn : 1;
    BITFIELD bTrackingChat : 1;
    BITFIELD bIsFadingTaccomIn : 1;
    BITFIELD bIsFadingCoopPauseIn : 1;
    BITFIELD bDrawWeaponIndicator : 1;
    BITFIELD bIsFadingWeaponIn : 1;
    BITFIELD bCoopClientWasPaused : 1;
    TArray<FScriptDelegate> DebugDrawList{NoInit};
    FColor FadeColor;
    FLOAT PreviousFadeAlpha;
    FLOAT DesiredFadeAlpha;
    FLOAT FadeAlpha;
    FLOAT FadeAlphaTime;
    FLOAT FadeAlphaDelay;
    FLOAT DesiredFadeAlphaTime;
    FLOAT MaxRednessOfDeathScreen;
    FLOAT LastWeaponInfoTime;
    FString AOrderAttack{NoInit};
    FString AOrderCeaseFire{NoInit};
    FString AOrderRegroup{NoInit};
    TArray<FOrderDisplayInfo> DisplayOrders{NoInit};
    FAssessSquadData SquadDisplayData;
    TArray<FAllAssessSquadCoord> AssessSquadCoords{NoInit};
    TArray<FCanvasIcon> SquadBackgrounds{NoInit};
    FCanvasIcon SquadBackgroundNamePlate;
    TArray<FCanvasIcon> SquadStatusIcons{NoInit};
    FString ObjectivesCompleteText{NoInit};
    FSquadLocatorDatum SquadLocator;
    class UMaterial* SquadLocatorMaterial;
    class UMaterialInstanceConstant* ActiveReloadPulseMaterialConstant;
    class UMaterialInstanceConstant* SuperSweetPulseMaterialConstant;
    class UMaterial* ActiveReloadPulseMaterial;
    class UMaterial* SuperSweetReloadPulseMaterial;
    class UMaterialInstanceConstant* SniperOverlayMaterialConstant;
    class UMaterial* SniperOverlayMaterial;
    class UMaterial* HitLocatorMaterial;
    INT CurrHitLocatorDataIndex;
    FHitLocatorDatum HitLocatorList[3]{};
    FActionInfo ActiveAction{NoInit};
    FActionInfo PreviousAction{NoInit};
    FLOAT ActionFadeTime;
    FCanvasIcon WeaponInfoFrame;
    TArray<FCanvasIcon> HealthIcons{NoInit};
    TArray<FLOAT> HealthIconsXOffset{NoInit};
    class UMaterialInstanceConstant* AssessModeMatInst;
    FLinearColor AssessModeFadeColor;
    FLOAT AssessModeFadeTime;
    class UAudioComponent* TacComLoop;
    FLOAT DeathDataTime;
    FLOAT DeathDataFadeTime;
    TArray<FDeathData> DeathInfo{NoInit};
    FLOAT AmmoDataTime;
    FLOAT AmmoDataFadeTime;
    FLOAT CinematicTextDisplayStartTime;
    FCanvasIcon BloodIcons[4];
    INT CurrBloodIndex;
    FLOAT SafeZoneLeft;
    FLOAT SafeZoneRight;
    FLOAT SafeZoneTop;
    FLOAT SafeZoneBottom;
    FLOAT SafeZoneFriendlyCenterX;
    FLOAT SafeZoneFriendlyCenterY;
    FLOAT WeaponInfoScale;
    BYTE CurrSplitscreenType;
    FLOAT DeathInfoScreenPercent;
    FPostProcessSettings BleedOutPPSettings;
    FPostProcessSettings TaccomPPSettings;
    FWeaponSelectData WeaponSelect;
    TArray<class UUIScene*> HudScenes{NoInit};
    class UUIScene* OpenedPauseScene;
    class UUIScene* ActiveHudScene;
    class UUIScene* PauseSceneHost;
    class UUIScene* PauseSceneClient;
    class UUIScene* PauseSceneNonHostSplit;
    FActionReloadBarData ARBarData;
    class AWarPC* MacAddressAdmin;
    FString BuildNumber{NoInit};
    INT MGS_WaterMark_ReferenceID;
    FActionIconAnimData ActionIconAnimInfo;
    class UMaterial* DeadTaccomSplatMaterial;
    class UMaterialInstanceConstant* DeadTaccomSplatMaterialConstant;
    FCanvasIcon ReviveTaccomIcon;
    FCanvasIcon VoiceTaccomIcon;
    FLOAT VoiceTaccomIconPos[2];
    FString CheckpointReachedString{NoInit};
    FLOAT StartCheckpointStringTime;
    FLOAT TotalCheckpointDrawTime;
    FLOAT CrosshairFadeStartTime;
    FLOAT CrosshairFadeOpacity;
    FLOAT TotalCrosshairFadeTime;
    FLOAT TaccomFadeStartTime;
    FLOAT TaccomFadeOpacity;
    FLOAT TotalTaccomFadeTime;
    FLOAT CoopPauseFadeStartTime;
    FLOAT CoopPauseFadeOpacity;
    FLOAT TotalCoopPauseFadeTime;
    FLOAT WeaponFadeStartTime;
    FLOAT WeaponFadeOpacity;
    FLOAT TotalWeaponFadeTime;
    FLOAT TotalTitleDrawTime;
    FLOAT TotalTitleFadeTime;
    FLOAT TitleDrawStartTime;
    FString ChapterTitleString{NoInit};
    FString ActTitleString{NoInit};
    FString WeaponTakenString{NoInit};
    FString ServerMessageString{NoInit};
    FString ServerPauseString{NoInit};
    class APlayerReplicationInfo* ServerPausedByPRI;
    FString LoadingString{NoInit};
    FCanvasIcon VehicleHealthBarBG;
    FCanvasIcon VehicleHealthBar;
    FCanvasIcon VehicleHealthBarEnd;
    FLOAT DBNOFullOpacityDistance;
    FLOAT DBNOMaxFadeOpacityDistance;
    FLOAT DBNOMaxFadeOpacity;
    class UUIScene* SpectatingScene;
    FCanvasIcon CountdownBgdIcon;
    FLOAT CountdownEndTime;
    FLOAT CountdownStartTime;
    FLOAT CountdownStopTime;
    FLOAT CountdownTotalFadeInTime;
    FLOAT CountdownTotalFadeOutTime;
    FLOAT CountdownTimeToDraw;
    FScriptDelegate __DebugDraw__Delegate{NoInit};

    void execRetrieveObjectiveString(FFrame& Stack, RESULT_DECL);
};

class AWarTeamInfo : public ATeamInfo
{
    DECLARE_CLASS(AWarTeamInfo, ATeamInfo, UObject, 0x0, "WarfareGame", "Engine")

    TArray<class AController*> TeamMembers{NoInit};
    TArray<FTeamInfoRequest> Requests{NoInit};
    TArray<class AWarSquadFormation*> Formations{NoInit};
    FLOAT LastWretchScreamTime;
};

class AWarWeapon : public AWeapon
{
    DECLARE_CLASS(AWarWeapon, AWeapon, UObject, 0x805, "WarfareGame", "Weapon")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220dfe0
    virtual void GetActiveReloadValues(FLOAT& activeReloadStartTime, FLOAT& preReactionWindowDuration, FLOAT& superSweetSpotDuration, FLOAT& sweetSpotDuration); // 0x28c, 821f49c0
    virtual void DetermineActiveReloadSuccessOrFailure(); // 0x288, 821f4a88
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 821fba20
    FLOAT Range_Melee;
    FLOAT Range_Short;
    FLOAT Range_Medium;
    FLOAT Range_Long;
    FVector2D MeleeAcquireDotFOV;
    FLOAT DamageMod_MeleeRange;
    FLOAT DamageMod_ShortRange;
    FLOAT DamageMod_MediumRange;
    FLOAT DamageMod_LongRange;
    FLOAT Base_AccScale_BlindFire;
    FVector2D AI_AccCone_Min;
    FVector2D AI_AccCone_Max;
    FLOAT AI_RateOfFire_Scale;
    FVector2D AI_BurstFireCount;
    FVector2D AI_BurstFireDelay;
    FVector2D AI_AimDelay;
    BYTE WeaponAnimType;
    BYTE PreviousFiringMode;
    BYTE WeaponType;
    BYTE CharacterSlot;
    BYTE TracerType;
    BITFIELD : 0;
    BITFIELD bInfiniteSpareAmmo : 1;
    BITFIELD bSlaveWeapon : 1;
    BITFIELD bBlindFirable : 1;
    BITFIELD bPlayDefaultBlindFireStance : 1;
    BITFIELD bHasAimingStance : 1;
    BITFIELD bNoAnimDelayFiring : 1;
    BITFIELD bDisableLeftHandIK : 1;
    BITFIELD bPlayFireCameraShake : 1;
    BITFIELD bPlayFireCameraAnim : 1;
    BITFIELD bFireCameraAnimLooping : 1;
    BITFIELD bSuperSteadyCamWhileTargeting : 1;
    BITFIELD bIsAutomatic : 1;
    BITFIELD bWeaponCanBeReloaded : 1;
    BITFIELD bLoopMuzzleFlashLight : 1;
    BITFIELD bActiveReloadAttempted : 1;
    BITFIELD bActiveReloadTracerVisualEffectsActive : 1;
    BITFIELD bFrictionEnabled : 1;
    BITFIELD bAdhesionEnabled : 1;
    BITFIELD bUseMeleeHitTimer : 1;
    BITFIELD bMeleeImpactNotifySemaphore : 1;
    BITFIELD bDoMeleeAdhesion : 1;
    BITFIELD bDoMeleeDamageShakes : 1;
    BITFIELD bIsSuppressive : 1;
    BITFIELD bDebuggingShots : 1;
    BITFIELD bCanSelectWithoutAmmo : 1;
    BITFIELD bSwappable : 1;
    BITFIELD bDynamicMuzzleFlashes : 1;
    BITFIELD bUseTargetingCamera : 1;
    BITFIELD bHancyImpactDirTest : 1;
    BITFIELD bHancyImpactDirTestShowCoord : 1;
    BITFIELD bSuperDamage : 1;
    BITFIELD bSuppressMuzzleFlash : 1;
    BITFIELD bSuppressTracers : 1;
    BITFIELD bSuppressImpactFX : 1;
    BITFIELD bSuppressAudio : 1;
    BITFIELD bDummyFireWeapon : 1;
    BITFIELD bUsePreModCameraRotForAiming : 1;
    FLOAT TargetingFOV;
    FLOAT AimingFOVAdjustment;
    class UWarAnim_Slot* CustomAnimNode;
    FName WeaponFireAnim{NoInit};
    FName WeaponReloadAnim{NoInit};
    FName WeaponReloadAnimFail{NoInit};
    FName WeaponReloadAnimSuccess{NoInit};
    FScreenShakeStruct FireCameraShake{NoInit};
    class UForceFeedbackWaveform* WeaponFireWaveForm;
    FName FireCameraAnimName{NoInit};
    class UParticleSystem* PS_DefaultImpactEffect;
    class UParticleSystem* PS_NonGoreHitImpactEffect;
    FLOAT ImpactRelevanceDistance;
    INT NumImpactsInFlightAtOnce;
    INT CurrImpactsInFlight;
    class UParticleSystemComponent* PSC_ShellEject;
    class UParticleSystemComponent* PSC_ReloadBarrelSmoke;
    class UCylinderComponent* DebugFireOffset;
    FTWeaponParam PRM_Damage{NoInit};
    FTWeaponParam PRM_DamageAI{NoInit};
    FLOAT MagSize;
    FLOAT MaxSpareAmmo;
    FTWeaponParam PRM_Recoil{NoInit};
    FTWeaponParam PRM_MinAimError{NoInit};
    FTWeaponParam PRM_MaxAimError{NoInit};
    FTWeaponParam PRM_Range{NoInit};
    FTWeaponParam PRM_RateOfFire{NoInit};
    FAmmoDrawData HUDDrawData;
    FAmmoDrawData HUDDrawDataSuper;
    FVector2D AmmoFromDrop;
    INT AmmoUsedCount;
    INT CriticalAmmoCount;
    INT SpareAmmoCount;
    INT InitialMagazines;
    FLOAT ReloadDuration;
    FLOAT ReloadStartTime;
    FName MuzzleSocketName{NoInit};
    class UMeshComponent* MuzzleFlashMesh;
    class UPointLightComponent* MuzzleFlashLight;
    FLOAT MuzzleLightDuration;
    FLOAT MuzzleLightPulseFreq;
    FLOAT MuzzleLightPulseExp;
    FLOAT MuzzleLightPulseTime;
    FVector MuzzleLightOffsetFromCannon;
    class UParticleSystemComponent* MuzFlashEmitter;
    FLOAT TimeToHideMuzzleFlashPS;
    class UParticleSystem* MuzFlashParticleSystem;
    class UParticleSystem* MuzFlashParticleSystemActiveReload;
    TArray<class UAnimSet*> CustomAnimSets{NoInit};
    TArray<FName> AimOffsetProfileNames{NoInit};
    FBodyStance HolsterShoulderLeft{NoInit};
    FBodyStance HolsterShoulderRight{NoInit};
    FBodyStance EquipShoulderLeft{NoInit};
    FBodyStance EquipShoulderRight{NoInit};
    FBodyStance BS_PawnWeaponReload{NoInit};
    FBodyStance BS_PawnWeaponReloadSuccess{NoInit};
    FBodyStance BS_PawnWeaponReloadFail{NoInit};
    class USoundCue* FireSound;
    class USoundCue* MeleeImpactSound;
    class USoundCue* FireNoAmmoSound;
    class USoundCue* WeaponWhipSound;
    class USoundCue* WeaponReloadSound;
    class USoundCue* WeaponDeEquipSound;
    class USoundCue* WeaponEquipSound;
    class USoundCue* WeaponDropSound;
    FLOAT CrosshairExpandStrength;
    class UClass* AmmoTypeClass;
    FLOAT AR_TimeReloadButtonWasPressed;
    FLOAT AR_MagicBulletsTimeoutDuration;
    FLOAT AR_PreReactionWindowDuration;
    FLOAT AR_PossibleSuccessStartPoint;
    FLOAT AR_SuperSweetSpotDuration;
    FLOAT AR_SweetSpotDuration;
    FVector2D ActiveReload_DamageMultiplier;
    FVector2D ActiveReload_ExploRadiusMultiplier;
    INT ActiveReload_NumBonusShots;
    INT ActiveReload_NumShotsTaken;
    FTWeaponParam ActiveReload_SuperSweetSpotDurations{NoInit};
    class UClass* ActiveReloadDamageType;
    FLOAT LastBulletStrongerPercent;
    class UDecalComponent* DefaultDecalProperties;
    class UDecalMaterial* DefaultDecalMaterial;
    class UDecalComponent* DefaultDecalPropertiesAR;
    class UDecalMaterial* DefaultDecalMaterialAR;
    FLOAT MaxFrictionDistance;
    FLOAT PeakFrictionDistance;
    FLOAT MinFrictionDistance;
    FVector2D FrictionMultiplierRange;
    FLOAT PeakFrictionRadiusScale;
    FLOAT PeakFrictionHeightScale;
    FVector FrictionTargetOffset;
    FLOAT MaxAdhesionTime;
    FLOAT MaxAdhesionDistance;
    FLOAT MaxAdhesionAimDistY;
    FLOAT MaxAdhesionAimDistZ;
    FVector2D AdhesionScaleRange;
    FLOAT MinAdhesionScaleAmount;
    FLOAT MinAdhesionTargetVelocity;
    FLOAT MinAdhesionPlayerVelocity;
    FLOAT MeleeAttackCoolDownInSeconds;
    FLOAT MeleeAttackInterruptedRetryDelay;
    TArray<FBodyStance> BS_MeleeAttack{NoInit};
    TArray<FCameraAnimation> MeleeAttackCameraAnims{NoInit};
    FLOAT MeleeAttackRange;
    FVector MeleeTraceExtent;
    FLOAT MeleeAttackDamageMin;
    FLOAT MeleeAttackDamageMax;
    FScreenShakeStruct MeleeImpactCamShake{NoInit};
    BITFIELD bHitWallThisAttack : 1;
    BITFIELD bTemporaryHolster : 1;
    INT NumMeleeAttackAttempts;
    FLOAT TimeStartedSpecialMeleeAttack;
    FCanvasIcon WeaponIcon;
    INT IconXOffset;
    INT IconYOffset;
    class UTexture2D* CrosshairIcon;
    class UTexture2D* CrosshairIconSecondary;
    FVector DebugShotStartLoc;
    FRotator DebugShotAimRot;
    FLOAT AimAssistScale;
    FLOAT AimAssistScaleWhileTargeting;
    FLOAT ShowTracerDistance;
    FLOAT ShowTracerScaled2Distance;
    FVector TracerScale;
    FLOAT ForceAutoFireDuration;
    FRecoilDef Recoil_Hand;
    FRecoilDef Recoil_Spine;
    class USoundCue* NeedReloadNotifySound;
    INT NeedReloadNotifyThreshold;
    class UStaticMeshComponent* MagazineMesh;
    class AActor* DummyFireParent;
    class UMaterialInstanceConstant* MIC_WeaponSkin;
    FLinearColor LC_EmisDefaultCOG;
    FLinearColor LC_EmisDefaultLocust;
    FLOAT WeaponDropAngularVelocity;

    void execGetActiveReloadValues(FFrame& Stack, RESULT_DECL);
    void execDetermineActiveReloadSuccessOrFailure(FFrame& Stack, RESULT_DECL);
};

class AWarPC : public AGamePlayerController
{
    DECLARE_CLASS(AWarPC, AGamePlayerController, UObject, 0x804, "WarfareGame", "Pawn")

    UBOOL WantsLedgeCheck() override { return 1; } // 0x2d8, 823e2388
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220d538
    void ShowLoadingMovie(UBOOL bShowMovie, UBOOL bPauseAfterHide, FLOAT pauseDuration); // 821fb228
    class AWarPawn* GetFrictionTarget(FLOAT maxDistance); // 821f5028
    void MaintainEnemyList(); // 821f4cd8
    void InitializeSplitscreen(); // 821f23b0
    virtual void SetShowCreditsOnWarstartOpen(); // 0x3b8, 821fbbc0
    void ClientProcessCheckpointLevels(const FString& checkpointPackageName, const FString& persistentLevelName, const FString& checkpointPathname); // 821fb3f8
    virtual void GetChapterStrings(BYTE eChapter, FString& chapterName, FString& actName); // 0x3b4, 821f26f0
    virtual void ConeHurt(class AWarPawn* targetPawn, FVector camLoc, FVector hitNormal, FLOAT aimError); // 0x3b0, 821f9520
    virtual INT ChooseCameraAnim(TArray<FCameraAnimation>& anims); // 0x3ac, 821fb6b0
    virtual void OnMenuLinkStatusChanged(UBOOL bHasLinkConnection); // 0x3a8, 821f8b78
    virtual void OnMenuConnectionStatusChanged(BYTE connectionStatus); // 0x3a4, 821f8930
    virtual void OnLoginChanged(BYTE newStatus); // 0x3a0, 821f82b8
    virtual INT GetUIPlayerIndex(); // 0x39c, 821f5240
    virtual void SetPostProcessValues(BYTE preset); // 0x398, 821f52b0
    virtual void SetGamma(FLOAT gammaValue); // 0x394, 821f5298
    virtual void Shot_360(); // 0x390, 821f2218
    virtual void SetDifficultyLevelInsane_Worker(); // 0x38c, 821bd6a8
    virtual void SetDifficultyLevelHardcore_Worker(); // 0x388, 821bd640
    virtual void SetDifficultyLevelCasual_Worker(); // 0x384, 821bd5d8
    virtual void TestIniReload(); // 0x380, 821bd710
    virtual FString GetMaskedMacAddress(); // 0x37c, 821bdda0
    virtual void InitWaterMark(); // 0x370, 821bdb60
    virtual void GetFPS(const FString& pingpong); // 0x36c, 821bde48
    virtual void GetPlayerLoc(); // 0x368, 821bddd8
    virtual void AutomatedTesting_TouchActor(const FString& actorName, const FString& mapName); // 0x364, 821be158
    virtual void DumpChapterpoint(); // 0x360, 821f9698
    virtual void CleanupBeforeCheckpointOrTransitionNative(); // 0x35c, 821f8e88
    virtual FString GetCurrMapName(); // 0x358, 821f8dd8
    virtual void ZoomToMap(const FString& mapName); // 0x354, 821f8da0
    class AActor* PickBestTargetByDot(FVector2D& outTargetDotDist, FLOAT& outBestDist, const FVector2D& FOVLimits, const FRotator& orientation, const FVector& origin, FLOAT maxRange); // 82190248
    virtual void GetByteMacAddress(BYTE* address); // 0x374, 821bdc00
    virtual FString MakeMaskedMacAddress(const BYTE* address); // 0x378, 821bdce8
    UBOOL Tick(FLOAT deltaSeconds, INT tickType) override; // 0x10c, 821f24c8
    AActor* GetViewTarget() override; // 0x2e4, 821f2168
    void HearSound(class USoundCue* cue, AActor* soundPlayer, const FVector& soundLocation, UBOOL bStopWhenOwnerDestroyed) override; // 0x350, 821f24a8
    TArray<FPostProcessInfo> PostProcessPresets{NoInit};
    TArray<FObjectiveInfo> Objectives{NoInit};
    class AActor* CameraLookAtFocusActor;
    BITFIELD bCameraLookAtIsFromKismet : 1;
    BITFIELD bShowFeedbackFXInGodMode : 1;
    BITFIELD bDebugAI : 1;
    BITFIELD bInvisible : 1;
    BITFIELD bShowDebugMP : 1;
    BITFIELD bShowSpecialMoveTips : 1;
    BITFIELD bPressingTargetingKey : 1;
    BITFIELD bIsTargeting : 1;
    BITFIELD bPressingDpadLeft : 1;
    BITFIELD bPressingDpadRight : 1;
    BITFIELD bPressingDpadUp : 1;
    BITFIELD bPressingDpadDown : 1;
    BITFIELD bForceNoFreeCam : 1;
    BITFIELD bRun2CoverAnyDirection : 1;
    BITFIELD bDebugCover : 1;
    BITFIELD bAssessMode : 1;
    BITFIELD bHoldingButton_A : 1;
    BITFIELD bHoldingButton_B : 1;
    BITFIELD bHoldingButton_X : 1;
    BITFIELD bHoldingButton_Y : 1;
    BITFIELD bHoldingButton_R1 : 1;
    BITFIELD bHoldingButton_R2 : 1;
    BITFIELD bRawHoldingButton_L2 : 1;
    BITFIELD bRawHoldingButton_R2 : 1;
    BITFIELD bRawHoldingButton_B : 1;
    BITFIELD bHoldingAFromRoadieRun : 1;
    BITFIELD bLoginChanged : 1;
    BITFIELD bShouldCheckPointTeleport : 1;
    BITFIELD bCameraGodMode : 1;
    BITFIELD bLookingAtPointOfInterest : 1;
    BITFIELD bBDMInAction : 1;
    BITFIELD CachedbIsInCombat : 1;
    BITFIELD bTutorialMode : 1;
    BITFIELD bTutorialModeKilled : 1;
    BITFIELD bTutorialCheckForInversion : 1;
    BITFIELD bSuccessfullyTookCover : 1;
    BITFIELD bSuccessfullyExitedCover : 1;
    BITFIELD bCinemaDisableInputButtons : 1;
    BITFIELD bServerMoveCoverActive : 1;
    BITFIELD bReplicatedRoadieRun : 1;
    BITFIELD bChoosingAPath : 1;
    BITFIELD bChooseLeftPath : 1;
    BITFIELD bChooseRightPath : 1;
    BITFIELD bDedicatedServerSpectator : 1;
    BITFIELD bProfileSettingsCachedFromXboxLive : 1;
    BITFIELD bRequestClientVerifyState : 1;
    BITFIELD bRequestServerVerifyState : 1;
    BITFIELD PlayBDWarningSoundSemaphore : 1;
    BITFIELD bCheckVehicles : 1;
    BITFIELD bInMatinee : 1;
    BITFIELD bIgnoreCloseNotify : 1;
    BITFIELD bWasKicked : 1;
    BITFIELD bForceObjectiveFailure : 1;
    BITFIELD bHasReportedStats : 1;
    BITFIELD bWasFromMenu : 1;
    BITFIELD bIsPrivateSlot : 1;
    BITFIELD bHasLostContactWithServer : 1;
    TArray<UBOOL> TutorialsToTrigger{NoInit};
    FLOAT DeadZoneThreshold;
    FLOAT LastForceViewTargetTime;
    FLOAT CoverEnterHoldTime;
    FLOAT MinCoverBreakThreshold;
    FLOAT MaxCoverBreakThreshold;
    BITFIELD bBreakFromCover : 1;
    BITFIELD bPreferLeanOverPopup : 1;
    BITFIELD bHasInitedCogTags : 1;
    BITFIELD bIsWarmupPaused : 1;
    BITFIELD bIsSpectating : 1;
    FLOAT RemappedJoyRight;
    FLOAT RemappedJoyUp;
    FRotator ControlsRemapRotation;
    FLOAT CannotEvadeIntoCoverDelay;
    FLOAT EvadeRetriggerDelay;
    FLOAT CoverTransitionTime;
    FLOAT CoverTransitionCountHold;
    FLOAT CoverTransitionCountDown;
    TArray<class USeqEvt_Input*> InputEvents{NoInit};
    class AWarPawn* LastFrictionTarget;
    FLOAT LastFrictionTargetTime;
    FLOAT VehicleGasPressedAmount;
    FLOAT VehicleReversePressedAmount;
    class UClass* DefaultPawnClass;
    FLOAT RoadieRunTimer;
    FScreenShakeStruct ShakeTakeDamage{NoInit};
    FLOAT ShakeTakeDamageScale;
    TArray<FScaleDamageInfo> ScaleDamageList{NoInit};
    FLOAT MinMeleeAdhesionDotValue;
    class AWarPawn* ForcedAdhesionTarget;
    class AWarCheckpointManager* WCM;
    FCheckpointLoadout CKP_Loadout{NoInit};
    FCheckpointLoadout DomTempLoadout{NoInit};
    BYTE RefusedOrderCount;
    BYTE CurrentSoundMode;
    BYTE ByteMacAddress[6];
    class USoundCue* PointOfInterestAdded;
    FLOAT LastPoITime;
    FLOAT PoIRepeatTime;
    class USoundCue* BDMWarningSound;
    FLOAT TimeBeforeAButtonPressLeavesCover;
    FLOAT TimeStartedPushingForwardForAutoMantleUp;
    FLOAT TimeToWaitBeforeAutoMantlingUp;
    FLOAT TimeStartedPushingForwardForAutoMantleOver;
    FLOAT TimeToWaitBeforeAutoMantlingOver;
    class AWarPawn* CurrentTooltipTargetWarPawn;
    INT InputIsDisabledCount;
    FLOAT LastCheckIsInCombatTime;
    TArray<FTutorialDataConsts> SpawnableTutorialDatas{NoInit};
    TArray<FTutorialData> TutorialDatas{NoInit};
    FTutorialData ActiveSceneTutorialData{NoInit};
    class UUIScene* OpenedUISceneTutorial;
    TArray<class AWarPointOfInterest*> EnabledPointsOfInterest{NoInit};
    class AWarPointOfInterest* CurrLookedAtPOI;
    FVector2D PointOfInterestLookatInterpSpeedRange;
    class AWarSpectatorPoint* CurrSpectatorPoint;
    FScreenShakeStruct ARSuperSuccessScreenShake{NoInit};
    FDoorTriggerData DoorTriggerDatum;
    class AActor* ServerViewTarget;
    TArray<FLocalEnemy> LocalEnemies{NoInit};
    INT NextLocalEnemyToCheckLOS;
    FLOAT DeathCameraEnemyMaxDistance;
    class AWarPawn* BiggestThreatWP;
    FActionInfo ActionLookAt{NoInit};
    FActionInfo ActionValveTurn{NoInit};
    class APlayerReplicationInfo* WhoKilledMe;
    FActionInfo ActionLookAtDownedTeammate{NoInit};
    FActionInfo ActionStandUpFromBeingKnockedDown{NoInit};
    FActionInfo ActionStayingAlive{NoInit};
    INT RevivalState_NumButtonAPressed;
    INT PreviousButtonsPressedMilestone;
    INT TotalAddedSecondsToRevival;
    INT KnockedDownState_NumButtonAPressed;
    class UWarProfileSettings* ProfileSettings;
    INT KnockedDownState_NumButtonPressesNeededToStandUp;
    class APawn* LastPawn;
    FLOAT SceneYOffsetForSplitscreen;
    class UUIScene* OpenedUISceneChoosePath;
    FLOAT GameoverTimerDelay;
    class UUIScene* GameoverScene;
    class UUIScene* CoopClientGameoverScene;
    class UUIScene* OpenedUISceneGameover;
    class UUIScene_BaseHudScene* AdminMenuScene;
    class UUIScene* CoopSpectateScene;
    class UUIScene* OpenedUISceneCoopSpectate;
    FPostProcessSettings GameoverPPSettings;
    FPostProcessSettings PausePPSettings;
    INT MapListIndex;
    FBurstDamageModConfig BurstDamageModConfigData;
    FLOAT PercentageofLifeLeftToTriggerBeep;
    FBurstDamageModState BDMState;
    FString MacAddress{NoInit};
    FString MaskedMacAddress{NoInit};
    class AWarPawn* LastUnFriendly;
    class AWarHUD* MyWarHud;
    class USeqEvt_Interaction* InteractEvent;
    TArray<class AWarPawn*> DBNOTeammates{NoInit};
    class UUIScene* CurrFadeInScene;
    FLOAT SceneStartFadeInTime;
    class UUIScene* CurrFadeOutScene;
    FLOAT SceneStartFadeOutTime;
    class UUIScene_Confirmation* ConfirmationScene;
    INT NumExplosiveKills;
    FLOAT ExplosiveKillTimeStamp;
    FRotator ExtraRot;
    class AActor* SearchGoalActor;
    TArray<FMapNameToContextMapping> MapNamesToContextValues{NoInit};
    FLOAT RotationSensitivityLow;
    FLOAT RotationSensitivityMedium;
    FLOAT RotationSensitivityHigh;
    FLOAT TargettingRotationSensitivityLow;
    FLOAT TargettingRotationSensitivityMedium;
    FLOAT TargettingRotationSensitivityHigh;
    INT VoiceChannel;
    class UAudioComponent* GameoverLoop;
    class USoundCue* OpenGameoverCue;
    class USoundCue* LoadCheckpointCue;
    FUniqueNetId HostId;
    class UUIScene* StandbyScene;

    void execSetShowCreditsOnWarstartOpen(FFrame& Stack, RESULT_DECL);
    void execClientProcessCheckpointLevels(FFrame& Stack, RESULT_DECL);
    void execShowLoadingMovie(FFrame& Stack, RESULT_DECL);
    void execGetChapterStrings(FFrame& Stack, RESULT_DECL);
    void execConeHurt(FFrame& Stack, RESULT_DECL);
    void execChooseCameraAnim(FFrame& Stack, RESULT_DECL);
    void execOnMenuLinkStatusChanged(FFrame& Stack, RESULT_DECL);
    void execOnMenuConnectionStatusChanged(FFrame& Stack, RESULT_DECL);
    void execOnLoginChanged(FFrame& Stack, RESULT_DECL);
    void execGetUIPlayerIndex(FFrame& Stack, RESULT_DECL);
    void execSetPostProcessValues(FFrame& Stack, RESULT_DECL);
    void execSetGamma(FFrame& Stack, RESULT_DECL);
    void execGetCurrentMovie(FFrame& Stack, RESULT_DECL);
    void execClientStopMovie(FFrame& Stack, RESULT_DECL);
    void execClientPlayMovie(FFrame& Stack, RESULT_DECL);
    void execShot_360(FFrame& Stack, RESULT_DECL);
    void execSetDifficultyLevelInsane_Worker(FFrame& Stack, RESULT_DECL);
    void execSetDifficultyLevelHardcore_Worker(FFrame& Stack, RESULT_DECL);
    void execSetDifficultyLevelCasual_Worker(FFrame& Stack, RESULT_DECL);
    void execTestIniReload(FFrame& Stack, RESULT_DECL);
    void execGetMaskedMacAddress(FFrame& Stack, RESULT_DECL);
    void execMaskMacAddress(FFrame& Stack, RESULT_DECL);
    void execGetMacAddress(FFrame& Stack, RESULT_DECL);
    void execInitWaterMark(FFrame& Stack, RESULT_DECL);
    void execGetFPS(FFrame& Stack, RESULT_DECL);
    void execGetPlayerLoc(FFrame& Stack, RESULT_DECL);
    void execAutomatedTesting_TouchActor(FFrame& Stack, RESULT_DECL);
    void execDumpChapterpoint(FFrame& Stack, RESULT_DECL);
    void execGetCurrMapName(FFrame& Stack, RESULT_DECL);
    void execZoomToMap(FFrame& Stack, RESULT_DECL);
    void execGetFrictionTarget(FFrame& Stack, RESULT_DECL);
    void execMaintainEnemyList(FFrame& Stack, RESULT_DECL);
    void execPickBestTargetByDot(FFrame& Stack, RESULT_DECL);
    void execInitializeSplitscreen(FFrame& Stack, RESULT_DECL);
    void execCleanupBeforeCheckpointOrTransitionNative(FFrame& Stack, RESULT_DECL);
    void execPreCacheAnimations(FFrame& Stack, RESULT_DECL);
};

class UWarSkelCtrl_Recoil : public USkelControlBase
{
    DECLARE_CLASS(UWarSkelCtrl_Recoil, USkelControlBase, UObject, 0x0, "WarfareGame", "Engine")

    void TickSkelControl(FLOAT deltaSeconds, class USkeletalMeshComponent* component) override;
    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override;
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
    virtual FVector2D GetAim(); // 0xf0, 8219e5b8
    class AWarPawn* WarPawnOwner;
    FRecoilDef Recoil;
    FVector2D Aim;
    BITFIELD bPlayRecoil : 1;
    BITFIELD bOldPlayRecoil : 1;
    BITFIELD bApplyControl : 1;
};

class UWarLeaderboard_Settings : public USettings
{
    DECLARE_CLASS(UWarLeaderboard_Settings, USettings, UObject, 0x0, "WarfareGame", "Engine")

};

class UWarLeaderboardWriteBase : public UOnlineStatsWrite
{
    DECLARE_CLASS(UWarLeaderboardWriteBase, UOnlineStatsWrite, UObject, 0x0, "WarfareGame", "Engine")

    virtual void UpdateFromPRI(class AWarPRI* PRI); // 0xf0, 821fab98

    void execUpdateFromPRI(FFrame& Stack, RESULT_DECL);
};

class UWarLeaderboards_DataStore : public UUIDataStore_OnlineStats
{
    DECLARE_CLASS(UWarLeaderboards_DataStore, UUIDataStore_OnlineStats, UObject, 0x8, "WarfareGame", "Engine")

    void InitializeDataStore() override; // 0xf8, 821f8010
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 821f80b0
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 0x104, 821d4f38
    class UClass* LeaderboardSettingsClass;
    class USettings* LeaderboardSettings;
    class UUIDataProvider_Settings* SettingsProvider;
};

class AWarPointOfInterest : public AKeypoint
{
    DECLARE_CLASS(AWarPointOfInterest, AKeypoint, UObject, 0x800, "WarfareGame", "Engine")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220ecc0
    virtual FString RetrievePOIString(const FString& tagName); // 0x288, 821f9560
    BITFIELD bEnabled : 1;
    BITFIELD bForceLook : 1;
    BITFIELD bForceLookCheckLineOfSight : 1;
    BITFIELD bIsInitialized : 1;
    BITFIELD bDoTraceForFOV : 1;
    BITFIELD bDisableOtherPOIs : 1;
    FString DisplayName{NoInit};
    FLOAT IconDuration;
    FLOAT ForceLookDuration;
    INT LookAtPriority;
    FLOAT RealIconDuration;
    class AActor* AttachedToActor;
    INT POIPriority_ScriptedEvent;
    INT POIPriority_RevivableComrade;
    INT POIPriority_MoveOrder;
    INT POIPriority_TargetOrder;
    INT POIPriority_ComradeHuman;
    INT POIPriority_Comrade;
    INT POIPriority_Pickup;
    FLOAT DesiredFOV;
    INT FOVCount;
    class AWarPawn* PlacerWarPawn;
    class AWarPawn* TargetWarPawn;

    void execRetrievePOIString(FFrame& Stack, RESULT_DECL);
};

class AWarPRI : public APlayerReplicationInfo
{
    DECLARE_CLASS(AWarPRI, APlayerReplicationInfo, UObject, 0x804, "WarfareGame", "Pawn")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8220d760
    BYTE PlayerStatus;
    BYTE EndOfRoundPlayerStatus;
    BYTE TrigConfig;
    BYTE StickConfig;
    BYTE ControllerSensitivityConfig;
    BITFIELD : 0;
    BITFIELD bIsDead : 1;
    BITFIELD bIsLeader : 1;
    BITFIELD bSquadLeader : 1;
    BITFIELD bHostIsReady : 1;
    BITFIELD bShowGore : 1;
    BITFIELD bShowHUD : 1;
    BITFIELD bAlwaysDrawWeaponIndicatorInHUD : 1;
    BITFIELD bShowPictograms : 1;
    INT Stats_TakeDowns;
    INT Stats_Kills;
    INT Stats_Chainsaws;
    INT Stats_HeadShots;
    INT Stats_CurbStomps;
    INT Stats_Executions;
    INT Stats_Suicides;
    INT Stats_Revives;
    INT Stats_Bleedouts;
    INT Stats_Hits;
    INT Stats_ActiveReloads;
    INT Stats_Melee;
    INT Stats_GrenadeTags;
    INT Stats_BoomshotKills;
    INT Stats_PistolKills;
    INT Stats_TorquebowKills;
    INT Stats_SniperKills;
    INT Stats_HammerKills;
    INT NumberOfCOGTagsCollected;
    FLOAT PointsFor_TakeDowns;
    FLOAT PointsFor_Executions;
    FLOAT PointsFor_Revives;
    FLOAT PointsFor_CurbStomps;
    FLOAT PointsFor_DamagePct;
    FName SquadName{NoInit};
    class UClass* PawnClass;
    FLOAT ChatFadeValue;
    FLOAT ChatFadeTime;
    FLOAT TaccomChatFadeStart;
    INT PreferredCOGIndex;
    INT PreferredLocustIndex;
};

class AWarScout : public AScout
{
    DECLARE_CLASS(AWarScout, AScout, UObject, 0x4, "WarfareGame", "Game")

    void InitForPathing(ANavigationPoint* start, ANavigationPoint* end) override; // 0x340, 821c8ba8
    FVector GetSize(FName desc) override; // 0x344, 821c8cd8
    void SetPathColor(UReachSpec* spec) override; // 0x348, 821c8db8
    UClass* GetDefaultReachSpecClass() override; // 0x354, 821c8cc0
};

class UWarSkelCtrl_CorpserIK : public USkelControlLimb
{
    DECLARE_CLASS(UWarSkelCtrl_CorpserIK, USkelControlLimb, UObject, 0x0, "WarfareGame", "Engine")

    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override;
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
    void DrawSkelControl3D(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi, class USkeletalMeshComponent* component, INT boneIndex) override;
    FLOAT ShoulderLengthStretchAllowance;
    FVector2D InterpDistRange;
};

class UWarSkelCtrl_Trail : public USkelControlBase
{
    DECLARE_CLASS(UWarSkelCtrl_Trail, USkelControlBase, UObject, 0x0, "WarfareGame", "Engine")

    void TickSkelControl(FLOAT deltaSeconds, class USkeletalMeshComponent* component) override;
    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override;
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
    INT ChainLength;
    BYTE ChainBoneAxis;
    BITFIELD : 0;
    BITFIELD bInvertChainBoneAxis : 1;
    BITFIELD bLimitStretch : 1;
    BITFIELD bHadValidStrength : 1;
    FLOAT TrailRelaxation;
    FLOAT StretchLimit;
    FLOAT ThisTimstep;
    TArray<FVector> TrailBoneLocations{NoInit};
};

class UWarSkelCtrl_TurretConstrained : public USkelControlSingleBone
{
    DECLARE_CLASS(UWarSkelCtrl_TurretConstrained, USkelControlSingleBone, UObject, 0x0, "WarfareGame", "Engine")

    void TickSkelControl(FLOAT deltaSeconds, class USkeletalMeshComponent* component) override;
    BITFIELD bConstrainPitch : 1;
    BITFIELD bConstrainYaw : 1;
    BITFIELD bConstrainRoll : 1;
    BITFIELD bInvertPitch : 1;
    BITFIELD bInvertYaw : 1;
    BITFIELD bInvertRoll : 1;
    BITFIELD bResetWhenUnattended : 1;
    FTurretConstraintData MaxAngle;
    FTurretConstraintData MinAngle;
    FLOAT LagDegreesPerSecond;
    FRotator DesiredBoneRotation;
    BITFIELD bConstrainedPitch : 1;
    BITFIELD bConstrainedYaw : 1;
    BITFIELD bConstrainedRoll : 1;
    INT AssociatedSeatIndex;
};

class AWarSpawner : public AActor
{
    DECLARE_CLASS(AWarSpawner, AActor, UObject, 0x0, "WarfareGame", "Engine")

    BITFIELD bActive : 1;
    BITFIELD bAutoDeActivate : 1;
    TArray<class USeqAct_AIFactory*> Factories{NoInit};
    TArray<FSpawnerSlot> SpawnSlots{NoInit};
    class AActor* Killer;
};

class AWarSpawner_EmergenceHole : public AWarSpawner
{
    DECLARE_CLASS(AWarSpawner_EmergenceHole, AWarSpawner, UObject, 0x0, "WarfareGame", "Engine")

    void ApplySourceMaterial(); // 821addf8
    void PostLoad() override; // 821adce0
    void PostEditChange(UProperty* property) override; // 821add18
    BITFIELD bForceDirectLightMap : 1;
    BITFIELD bOverrideLightMapResolution : 1;
    BITFIELD bFastOpen : 1;
    BITFIELD bStartOpen : 1;
    BITFIELD bIgnoreDamage : 1;
    BITFIELD bDisableImulsionLight : 1;
    BITFIELD bDoReminders : 1;
    FLightingChannelContainer LightingChannels;
    INT OverriddenLightMapResolution;
    class UStaticMeshComponent* StaticMesh;
    class UStaticMeshComponent* FogMesh;
    class UCylinderComponent* CorkCylinder;
    class USkeletalMeshComponent* Mesh;
    FVector MeshTranslationAmount;
    FLOAT MeshTranslationStartTime;
    FLOAT MeshTranslationEndTime;
    class UStaticMeshComponent* BrokenMesh;
    class UStaticMeshComponent* CoverMesh;
    class UStaticMeshComponent* BaseMesh;
    TArray<class UStaticMeshComponent*> RubbleMeshes{NoInit};
    FName OpenAnimationName{NoInit};
    FScreenShakeStruct FirstShake{NoInit};
    FScreenShakeStruct SecondShake{NoInit};
    TArray<FSoundTrackKey> OpenSounds{NoInit};
    class UMaterialInstanceConstant* MatInst;
    FInterpCurveFloat RampInterpCurve{NoInit};
    FLOAT RampStartTime;
    FLOAT RampEndTime;
    class UTexture2D* SourceTexture;
    class UMaterial* SourceMaterial;
    TArray<FTimedParticleStruct> OpenParticles{NoInit};
    TArray<FTimedParticleStruct> CloseParticles{NoInit};
    FLOAT CurrentFXTime;
    class UPointLightComponent* ExplosionLight;
    class UPointLightComponent* ImulsionLight;
    BYTE HoleStatus;
    BYTE LastHoleStatus;
    TArray<FTimedDelegate> OpenDelegates{NoInit};
    TArray<class AWarPawn*> Spawns{NoInit};
    FLOAT LastReminderTime;
    FScriptDelegate __TemplateDelegate__Delegate{NoInit};

    void execApplySourceMaterial(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove : public UObject
{
    DECLARE_CLASS(UWarSpecialMove, UObject, UObject, 0x5, "WarfareGame", "Pawn")

    virtual void PrePerformPhysics(FLOAT deltaTime); // 0xc8, 82209028
    virtual void TickSpecialMove(FLOAT deltaTime) {} // 0xcc, 82482408
    class AWarPawn* PawnOwner;
    FLOAT SpeedModifier;
    BITFIELD bCanFireWeapon : 1;
    BITFIELD bShouldAbortWeaponReload : 1;
    BITFIELD bLockPawnRotation : 1;
    BITFIELD bBreakFromCover : 1;
    BITFIELD bDisableMovement : 1;
    BITFIELD bDisableLook : 1;
    BITFIELD bDisableCollision : 1;
    BITFIELD bDisablePhysics : 1;
    BITFIELD bDisableLeftHandIK : 1;
    BITFIELD bCameraFocusOnPawn : 1;
    BITFIELD bDisableAI : 1;
    BITFIELD bLastCanDoSpecialMove : 1;
    BITFIELD bIgnoreInputForSpecialMove : 1;
    BITFIELD bReachPreciseDestination : 1;
    BITFIELD bReachedPreciseDestination : 1;
    BITFIELD bReachPreciseRotation : 1;
    BITFIELD bReachedPreciseRotation : 1;
    BITFIELD bForcePrecisePosition : 1;
    FLOAT MotionBlurAmount;
    FActionInfo Action{NoInit};
    FLOAT LastCanDoSpecialMoveTime;
    TArray<FCameraAnimation> SpecialMoveCameraAnims{NoInit};
    FVector PreciseDestination;
    FLOAT PreciseRotationInterpolationTime;
    FRotator PreciseRotation;
    BYTE ServerChainedMove;

    void execSetFacePreciseRotation(FFrame& Stack, RESULT_DECL);
    void execSetReachPreciseDestination(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove_BaseVariableFall : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_BaseVariableFall, UWarSpecialMove, UObject, 0x5, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 822095b0
    void SendLanded(FLOAT distance); // 8220ac00
    FBodyStance BS_Jump{NoInit};
    FBodyStance BS_Fall{NoInit};
    FBodyStance BS_Land{NoInit};
    BYTE JumpingPhysics;
    BYTE FallingPhysics;
    BYTE MoveType;
    FLOAT PreImpactTime;
};

class UWarSpecialMove_Berzerker_Charge : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_Berzerker_Charge, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 8220a920
    FRotator DesiredChargeRot;
    BITFIELD bInterpolateRotation : 1;
    FLOAT RotationInterpolationTime;
    FBodyStance BS_PlayedStance{NoInit};
    FBodyStance BS_Idle2ChargeFd{NoInit};
    FBodyStance BS_Idle2ChargeBd{NoInit};
    FBodyStance BS_Idle2ChargeLt{NoInit};
    FBodyStance BS_Idle2ChargeRt{NoInit};
};

class UWarSpecialMove_Berzerker_Smash : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_Berzerker_Smash, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 8220a5c8
    FBodyStance BS_Animation{NoInit};
    FVector RHand_OldLocation;
    FVector LHand_OldLocation;
    BITFIELD bDamageActive : 1;
    BITFIELD bDebugLines : 1;
};

class UWarSpecialMove_SpecialMeleeAttack_Victim : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_SpecialMeleeAttack_Victim, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 82209a58
    FBodyStance BS_HitAnimation{NoInit};
    FLOAT InBetweenDistance;
    FLOAT TurnTowardSpeed;
    INT LastHealth;
    BITFIELD bPlayedHitAnimation : 1;
};

class UWarSpecialMove_ChainsawVictim : public UWarSpecialMove_SpecialMeleeAttack_Victim
{
    DECLARE_CLASS(UWarSpecialMove_ChainsawVictim, UWarSpecialMove_SpecialMeleeAttack_Victim, UObject, 0x4, "WarfareGame", "Pawn")

};

class UWarSpecialMove_DeathAnim : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_DeathAnim, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

};

class UWarSpecialMove_MidLvlJumpOver : public UWarSpecialMove_BaseVariableFall
{
    DECLARE_CLASS(UWarSpecialMove_MidLvlJumpOver, UWarSpecialMove_BaseVariableFall, UObject, 0x4, "WarfareGame", "Pawn")

    virtual FVector GetIdealCameraOrigin(); // 0xd0, 82208f10
    TArray<FBodyStance> BSList_Jump{NoInit};
    TArray<FBodyStance> BSList_Fall{NoInit};
    TArray<FBodyStance> BSList_Land{NoInit};
    TArray<FBodyStance> BSList_MirroredJump{NoInit};
    TArray<FBodyStance> BSList_MirroredFall{NoInit};
    TArray<FBodyStance> BSList_MirroredLand{NoInit};
    FBodyStance BS_PlayedStance{NoInit};
    INT VariationIndex;
    BITFIELD bCheckForMirrorTransition : 1;
    BITFIELD bUsingMirroredVersion : 1;
    BITFIELD bIsOnASlot : 1;
    FLOAT CheckForAutoMantleOverFOV;
    FLOAT DefaultMantleDistance;
    FLOAT RootMotionScaleFactor;
    FLOAT JumpToFallTransitionTime;
    FLOAT FallForwardVelocity;
    FVector MantleDir;
    class ACoverLink* CurrentLink;
    class ACoverLink* DestLink;
    class ACoverLink* RightLink;
    class ACoverLink* LeftLink;
    FCoverSlot CurrentSlot{NoInit};
    FCoverSlot RightSlot{NoInit};
    FCoverSlot LeftSlot{NoInit};
    INT CurrentSlotIdx;
    INT RightSlotIdx;
    INT LeftSlotIdx;
    FLOAT CurrentSlotPct;

    void execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove_MantleOverGears : public UWarSpecialMove_MidLvlJumpOver
{
    DECLARE_CLASS(UWarSpecialMove_MantleOverGears, UWarSpecialMove_MidLvlJumpOver, UObject, 0x4, "WarfareGame", "Pawn")

    FVector GetIdealCameraOrigin() override; // 0xd0, 82208f50
    FLOAT LastRollTime;
    FLOAT SecondsBetweenRolls;
    FLOAT RollChance;
    BITFIELD bForceMantleVariation : 1;
    FLOAT RollCameraOriginZOffset;

    void execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove_MantleOverLocust : public UWarSpecialMove_MidLvlJumpOver
{
    DECLARE_CLASS(UWarSpecialMove_MantleOverLocust, UWarSpecialMove_MidLvlJumpOver, UObject, 0x4, "WarfareGame", "Pawn")

    FVector GetIdealCameraOrigin() override; // 0xd0, 82208fb8
    BITFIELD bForceMantleVariation : 1;

    void execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove_PushButton : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_PushButton, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 82209ec0
    FBodyStance BS_ButtonPush{NoInit};
    FLOAT ReachTime;
    FLOAT ReachPullBack;
    FLOAT StandPullBack;
};

class UWarSpecialMove_PushObject : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_PushObject, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    FBodyStance BS_PushObject{NoInit};
    FLOAT ContinuePercent;
    BITFIELD bCanCheckForContinueMove : 1;
    BITFIELD bContinueMove : 1;
    FLOAT PushAnimLength;
};

class UWarSpecialMove_RoadieRun : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_RoadieRun, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 82209970
    FLOAT RunAbortTimer;
    TArray<class UAudioComponent*> LoopingSounds{NoInit};
};

class UWarSpecialMove_Run2Cover : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_Run2Cover, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 82209fc0
    FBodyStance BS_TravelAnimation{NoInit};
    FBodyStance BS_TravelAnimationMirrored{NoInit};
    FBodyStance BS_ImpactAnimation{NoInit};
    FLOAT MinTravelAnimDuration;
    BITFIELD bEnableJoystickMonitoring : 1;
    FLOAT HoldingRight;
    FLOAT HoldingLeft;
    FLOAT MinHoldTimeToSwitchMirroring;
    class AWarPC* PCOwner;
    FLOAT AISpeedModifier;
    FLOAT ImpactAnimSpeedModifier;
};

class UWarSpecialMove_StdLvlSwatTurn : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_StdLvlSwatTurn, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 822098d0
    FBodyStance BS_Std_Start{NoInit};
    FBodyStance BS_Std_End{NoInit};
    FBodyStance BS_Mid_Start{NoInit};
    FBodyStance BS_Mid_End{NoInit};
    FBodyStance BS_PlayedStance{NoInit};
    FLOAT EndTurnAnimDist;
    BITFIELD bPlayedEndAnim : 1;
    FCovPosInfo SWATTurnTargetCovInfo;
    FLOAT AnimRateScale;
};

class UWarSpecialMove_Valve : public UWarSpecialMove
{
    DECLARE_CLASS(UWarSpecialMove_Valve, UWarSpecialMove, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 8220a160
    FVector OffsetFromWheel;
    FLOAT TurnTowardSpeed;
};

class UWarSpecialMove_ValveGrab : public UWarSpecialMove_Valve
{
    DECLARE_CLASS(UWarSpecialMove_ValveGrab, UWarSpecialMove_Valve, UObject, 0x4, "WarfareGame", "Pawn")

    void TickSpecialMove(FLOAT deltaTime) override; // 0xcc, 8220a4c0
    BITFIELD bHasReachedDestination : 1;
};

class AWarSpectatorPoint : public ACameraActor
{
    DECLARE_CLASS(AWarSpectatorPoint, ACameraActor, UObject, 0x0, "WarfareGame", "Engine")

    virtual FString RetrieveDisplayString(const FString& tagName); // 0x288, 821f9630
    FString DisplayText{NoInit};
    INT OrderIndex;

    void execRetrieveDisplayString(FFrame& Stack, RESULT_DECL);
};

class AWarSquadFormation : public AInfo
{
    DECLARE_CLASS(AWarSquadFormation, AInfo, UObject, 0x0, "WarfareGame", "Engine")

    AActor* GetSquadLeaderPosition(); // 821ab688
    class AController* Leader;
    FName SquadName{NoInit};
    TArray<FFormationPosition> Positions{NoInit};
    TArray<class AWarAI_Drone*> MovingAIList{NoInit};
    TArray<class AWarAI_Drone*> PendingMovingAIList{NoInit};

    void execGetSquadLeaderPosition(FFrame& Stack, RESULT_DECL);
};

class UWarTDMGameSearch : public UOnlineGameSearch
{
    DECLARE_CLASS(UWarTDMGameSearch, UOnlineGameSearch, UObject, 0x0, "WarfareGame", "Engine")

};

class UWarTDMSearch_DataStore : public UUIDataStore_OnlineGameSearch
{
    DECLARE_CLASS(UWarTDMSearch_DataStore, UUIDataStore_OnlineGameSearch, UObject, 0x8, "WarfareGame", "Game")

    INT GetElementCount(FName fieldName) override; // 8218c0f0
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 8218c1a0
};

class UWarTDMSettings : public UOnlineGameSettings
{
    DECLARE_CLASS(UWarTDMSettings, UOnlineGameSettings, UObject, 0x0, "WarfareGame", "Engine")

};

class AWarTurret : public ATurret
{
    DECLARE_CLASS(AWarTurret, ATurret, UObject, 0x5, "WarfareGame", "Pawn")

    FVector CameraViewOffsetHigh;
    FVector CameraViewOffsetMid;
    FVector CameraViewOffsetLow;
    BITFIELD bAllowTargetingCamera : 1;
    BITFIELD bRotationalMomentum : 1;
    FVector CameraTargetingViewOffsetHigh;
    FVector CameraTargetingViewOffsetMid;
    FVector CameraTargetingViewOffsetLow;
    FLOAT CameraFOV;
    FLOAT CameraTargetingFOV;
    FName WorstCamLocSocketName{NoInit};
    FVector ViewRotVel;
    FLOAT ViewRotInterpSpeed;
};

class UWarUIInteraction : public UUIInteraction
{
    DECLARE_CLASS(UWarUIInteraction, UUIInteraction, UGameViewportClient, 0xc, "WarfareGame", "Engine")

    void eventBlockUIInput(UBOOL bBlock); // 82176de0
    UBOOL eventShouldProcessUIInput(); // 82176d88
    void Tick(FLOAT deltaTime) override; // 0xd0, 8218c5a0
    UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed) override; // 0xd4, 8218c608
    UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) override; // 0xd8, 8218c6d8
    UBOOL InputChar(INT controllerId, TCHAR character) override; // 0xdc, 8218c758
    INT BlockUIInputSemaphore;
    INT bAlreadyAcceptedInput[4];
};

class AWarVehicleBase : public ASVehicle
{
    DECLARE_CLASS(AWarVehicleBase, ASVehicle, UObject, 0x5, "WarfareGame", "Game")

};

class AWarVehicle : public AWarVehicleBase
{
    DECLARE_CLASS(AWarVehicle, AWarVehicleBase, UObject, 0x805, "WarfareGame", "Game")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 82212298
    virtual void ApplyMorphDamage(FVector hitLocation, INT damage); // 0x398, 82210a18
    virtual void UpdateDamageMaterial(); // 0x394, 82210d18
    virtual INT GetBarrelIndex(INT seatIndex); // 0x390, 82211920
    virtual FVector GetSeatPivotPoint(INT seatIndex); // 0x38c, 82211870
    virtual void ForceWeaponRotation(INT seatIndex, FRotator newRotation); // 0x388, 82211978
    virtual INT SeatFiringMode(INT seatIndex, INT newFireMode, UBOOL bReadValue); // 0x384, 82210950
    virtual INT SeatFlashCount(INT seatIndex, INT newCount, UBOOL bReadValue); // 0x380, 82210888
    virtual FVector SeatFlashLocation(INT seatIndex, FVector newLoc, UBOOL bReadValue); // 0x37c, 822107b8
    virtual FRotator SeatWeaponRotation(INT seatIndex, FRotator newRot, UBOOL bReadValue); // 0x378, 822106e8
    virtual void ApplyWeaponRotation(INT seatIndex, FRotator newRotation); // 0x39c, 82211720
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 822111a8
    void PostEditChange(UProperty* property) override; // 0x44, 822105f8
    FLOAT GetGravityZ() override { return AActor::GetGravityZ() * 2.f; } // 0xdc, 821ee450
    void SteerTo(FVector direction) override; // 0x34c, 822119b8
    UBOOL JumpOutCheck(AActor* goalActor, FLOAT distance, FLOAT zDiff) override; // 0x350, 82211d68
    void physRigidBody(FLOAT deltaTime) override; // 0x1bc, 82212610
    BITFIELD bDriverHoldsFlag : 1;
    BITFIELD bCanCarryFlag : 1;
    BITFIELD bTeamLocked : 1;
    BITFIELD bEnteringUnlocks : 1;
    BITFIELD bKeyVehicle : 1;
    BITFIELD bDefensive : 1;
    BITFIELD bEjectPassengersWhenFlipped : 1;
    BITFIELD bMustBeUpright : 1;
    BITFIELD bNeverReset : 1;
    BITFIELD bEjectKilledBodies : 1;
    BITFIELD bLightArmor : 1;
    BITFIELD bShouldLeaveForCombat : 1;
    BITFIELD bDrawHealthOnHUD : 1;
    BITFIELD bDriverCastsShadow : 1;
    BITFIELD bHomingTarget : 1;
    BITFIELD bInitialDamageReplicated : 1;
    BITFIELD bDeadVehicle : 1;
    BITFIELD bIsBurning : 1;
    BITFIELD bIsScraping : 1;
    BITFIELD bPlayingSpawnEffect : 1;
    BITFIELD bReducedFallingCollisionDamage : 1;
    BITFIELD bUnlimitedCameraDistance : 1;
    BITFIELD bRotateCameraUnderVehicle : 1;
    BITFIELD bNoZSmoothing : 1;
    BITFIELD bNoFollowJumpZ : 1;
    BITFIELD bFixedCamZ : 1;
    BITFIELD bShowDamageDebug : 1;
    FLOAT LastCheckUpsideDownTime;
    FLOAT FlippedCount;
    BYTE Team;
    BYTE VehicleDamagePct;
    BYTE LastBarrelIndex;
    FLOAT VehicleLostTime;
    FLOAT TeamUseTime;
    FLOAT PlayerStartTime;
    FLOAT RespawnTime;
    FLOAT InitialSpawnDelay;
    FLOAT LinkHealMult;
    FLOAT MaxDesireability;
    FLOAT ObjectiveGetOutDist;
    TArray<class USoundCue*> HornSounds{NoInit};
    FLOAT LastHornTime;
    class USoundCue* LockedOnSound;
    class UClass* RanOverDamageType;
    FLOAT MinRunOverSpeed;
    class USoundCue* RanOverSound;
    INT StolenAnnouncementIndex;
    class USoundCue* StolenSound;
    FLOAT LastRunOverWarningTime;
    FLOAT MinRunOverWarningAim;
    FLOAT ResetTime;
    FString VehiclePositionString{NoInit};
    FString VehicleNameString{NoInit};
    FLOAT TeamBeaconMaxDist;
    FLOAT TeamBeaconPlayerInfoMaxDist;
    FLOAT WaterDamage;
    FLOAT AccumulatedWaterDamage;
    class UClass* VehicleDrowningDamType;
    FRotator WeaponRotation;
    TArray<FVehicleSeat> Seats{NoInit};
    TArray<FVehicleEffect> VehicleEffects{NoInit};
    TArray<FVehicleAnim> VehicleAnims{NoInit};
    TArray<FFDamageMorphTargets> DamageMorphTargets{NoInit};
    INT OldVehicleHealth;
    class UMaterialInstanceConstant* DamageMaterialInstance;
    FLOAT UpsideDownDamage;
    class UClass* ExplosionDamageType;
    FScreenShakeStruct ProximityShake{NoInit};
    FLOAT ProximityShakeRadius;
    FLOAT DamageSmokeThreshhold;
    FLOAT DamageFireThreshhold;
    FLOAT MaxImpactEffectDistance;
    FLOAT MaxFireEffectDistance;
    class USkeletalMesh* RagdollMesh;
    class UPhysicsAsset* RagdollAsset;
    FLOAT RagdollZOffset;
    FLOAT LastJumpOutCheck;
    class UParticleSystem* ExplosionTemplate;
    class UParticleSystem* BigExplosionTemplate;
    TArray<class UMaterialInstanceConstant*> BurnOutMaterialInstances{NoInit};
    FLOAT BurnOutTime;
    FLOAT RagdollLifespan;
    FLOAT ExplosionDamage;
    FLOAT ExplosionRadius;
    FLOAT ExplosionMomentum;
    FLOAT RemainingBurn;
    FName BurnTimeParameterName{NoInit};
    FName BurnValueParameterName{NoInit};
    class UAudioComponent* ScrapeSound;
    FVector TeamBeaconOffset;
    FLOAT SpawnRadius;
    FName DrivingAnim{NoInit};
    class UTexture2D* LockedTexture;
    class UMaterialInstanceConstant* HUDMaterialInstance;
    FVector HUDLocation;
    FLOAT MapSize;
    FLOAT IconXStart;
    FLOAT IconYStart;
    FLOAT IconXWidth;
    FLOAT IconYWidth;
    FLOAT MaxFinalAimAdjustment;
    class UParticleSystem* SpawnInTemplates[2];
    FLOAT SpawnInTime;
    class AWarEmitter* SpawnEffect;
    FLOAT CollisionDamageMult;
    FLOAT LastCollisionDamageTime;
    FLOAT SeatCameraScale;
    FLOAT CameraScaleMin;
    FLOAT CameraScaleMax;
    FLOAT OldCamPosZ;
    FLOAT CameraSmoothingFactor;
    FLOAT DefaultFOV;
    TArray<FTimePosition> OldPositions{NoInit};
    FLOAT CameraLag;
    FVector CameraOffset;
    FActionInfo InteractAction{NoInit};

    void execApplyMorphDamage(FFrame& Stack, RESULT_DECL);
    void execUpdateDamageMaterial(FFrame& Stack, RESULT_DECL);
    void execGetBarrelIndex(FFrame& Stack, RESULT_DECL);
    void execGetSeatPivotPoint(FFrame& Stack, RESULT_DECL);
    void execForceWeaponRotation(FFrame& Stack, RESULT_DECL);
    void execSeatFiringMode(FFrame& Stack, RESULT_DECL);
    void execSeatFlashCount(FFrame& Stack, RESULT_DECL);
    void execSeatFlashLocation(FFrame& Stack, RESULT_DECL);
    void execSeatWeaponRotation(FFrame& Stack, RESULT_DECL);
};

class UWarVehicleSimCar : public USVehicleSimCar
{
    DECLARE_CLASS(UWarVehicleSimCar, USVehicleSimCar, UObject, 0x0, "WarfareGame", "Engine")

    void UpdateVehicle(class ASVehicle* vehicle, FLOAT deltaTime) override; // 0x104, 822119d8
    FLOAT GetEngineOutput(class ASVehicle* vehicle) override { return vehicle->ForwardVel; } // 0x10c, 822119b0
    FInterpCurveFloat TorqueVSpeedCurve{NoInit};
    FInterpCurveFloat EngineRPMCurve{NoInit};
    FLOAT LSDFactor;
    FLOAT ThrottleSpeed;
    BITFIELD bForceStop : 1;
    FLOAT MinRPM;
    FLOAT MaxRPM;
    FLOAT ActualThrottle;
    FLOAT TotalTorque;
};

class AWarVehicleWeapon : public AWarWeapon
{
    DECLARE_CLASS(AWarVehicleWeapon, AWarWeapon, UObject, 0x805, "WarfareGame", "Weapon")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 82211f00
    INT SeatIndex;
    class AWarVehicle* MyVehicle;
    TArray<FName> FireTriggerTags{NoInit};
    TArray<FName> AltFireTriggerTags{NoInit};
    class USoundCue* BulletWhip;
    FColor GoodAimColor;
    FColor BadAimColor;
    FLOAT AimTraceRange;
};

class AWarWallPathNode : public APathNode
{
    DECLARE_CLASS(AWarWallPathNode, APathNode, UObject, 0x0, "WarfareGame", "Engine")

    UBOOL GetUpDir(FVector& up) override; // 0x29c, 82192c10
    void FindBase() override; // 82193c18
    UBOOL CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance) override; // 0x2b8, 821941b8
    void AddForcedSpecs(AScout* scout) override; // 0x2b0, 821939b8
    UBOOL IsUsableAnchorFor(APawn* pawn) override; // 0x2c0, 82194178
    FLOAT MaxJumpDist;
};

class AWarWeaponPawn : public AWarVehicleBase
{
    DECLARE_CLASS(AWarWeaponPawn, AWarVehicleBase, UObject, 0x804, "WarfareGame", "Game")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 82212068
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 82211e80
    AVehicle* GetVehicleBase() override; // 0x2b8, 82211e78
    UBOOL SharingVehicleWith(APawn* other) override { return other == this || other == Base; } // 0x330, 82212278
    class AWarVehicleWeapon* MyVehicleWeapon;
    class AWarVehicle* MyVehicle;
    INT MySeatIndex;
};

class AWarWeaponPickupFactory : public AWarPickupFactory
{
    DECLARE_CLASS(AWarWeaponPickupFactory, AWarPickupFactory, UObject, 0x0, "WarfareGame", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 821c8878
    class UMaterialInstanceConstant* MIC_WeaponSkin;
    class UClass* WeaponPickupClass;
    BITFIELD bWeaponStay : 1;
    FActionInfo CantPickupAction{NoInit};
};
