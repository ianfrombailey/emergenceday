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
class UUIDataProvider_Settings;
class UUIDataProvider_VersusCharacters;
class UUIDataProvider_WarCoopSearchResult;
class UUIDataProvider_WarGameSaves;
class UUIDataProvider_WarTDMSearchResult;
class UUIDataProvider_WarfareMaps;
class UUIDataProvider_WarfareResource;
class UUIDataProvider_WarfareSearchResult;
class UUIDataProvider_WarfareVersusMaps;
class UUIDataStore_Warfare;
class UUIDataStore_WarfareGameResource;
class UUIEvent_LoginChanged;
class UUIEvent_MatchSearchComplete;
class UUIEvent_OptionChanged;
class UUIFadeImage;
class UUIHackyAutosizeContainer;
class UUIImage;
class UUILabel;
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
};

struct FBattleStatusStruct
{
    TArray<class AWarPawn*> KnownEnemies;
    FVector ToEnemyCentroid;
    BITFIELD bSpawnerIsActive : 1;
    TArray<class USeqAct_AIFactory*> AIFactories;
};

struct FRecentEnemyNotice
{
    class AWarPawn* Enemy;
    TArray<class AWarPawn*> WhoNoticed;
};

struct FGUDLine
{
    FString Text;
    class USoundCue* Audio;
    BYTE Addressee;
};

struct FGUDAction
{
    TArray<INT> CombatLineIndices;
    TArray<INT> LineIndices;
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
};

struct FPhysicsImpactRBRemap
{
    FName RB_FromName;
    FName RB_ToName;
};

struct FDeadRagdollLimitScale
{
    FName RB_ConstraintName;
    FLOAT Swing1Scale;
    FLOAT Swing2Scale;
    FLOAT TwistScale;
};

struct FSAttachSlot
{
    FName SocketName;
    class UClass* WeaponClass;
    class UStaticMeshComponent* StaticMesh;
    class USkeletalMeshComponent* SkeletalMesh;
};

struct FCustomCameraAnimPropertiesStruct
{
    BITFIELD bSingleRayPenetrationOnly : 1;
    BITFIELD bApplyFullMotion : 1;
};

struct FBodyStance
{
    TArray<FName> AnimName;
};

struct FAimAttractor
{
    FLOAT OuterRadius;
    FLOAT InnerRadius;
    FName BoneName;
};

struct FDelayedSpeakLineParamStruct
{
    class AActor* Addressee;
    class USoundCue* Audio;
    FString DebugText;
    BITFIELD bNoHeadTrack : 1;
    BYTE BroadcastFilter;
    BITFIELD bSuppressSubtitle : 1;
    BYTE Priority;
    FLOAT DelayTime;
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
};

struct FMeleeVictimInfo
{
    class AWarPawn* Victim;
    FName VictimBone;
};

struct FRemoteSpeakerDelayedLine
{
    class AActor* Addressee;
    class USoundCue* Audio;
    BITFIELD bSuppressSubtitle : 1;
    FLOAT DelayTime;
    FString DebugText;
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
};

struct FAITypeInfo
{
    FName ControllerClassName;
    FName PawnClassName;
    INT TeamIdx;
    BITFIELD bUnique : 1;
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
};

struct FAttributeRatingStruct
{
    TArray<FLOAT> Values;
};

struct FDelayUpdateInfo
{
    BYTE Type;
    class APawn* Pawn;
    FLOAT UpdateTime;
    FName EventName;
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
};

struct FSceneButtons
{
    FName SceneTag;
    TArray<FString> Button;
    TArray<FString> LastButtons;
    INT EnabledButton;
    FString Title;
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
};

struct FVinceMPPlayerInfo
{
    INT round_id;
    FString match_id;
    FString gamertag;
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
};

struct FWeightRule
{
    FWeightNodeRule FirstNode;
    FWeightNodeRule SecondNode;
};

struct FBranchInfo
{
    FName BoneName;
    FLOAT PerBoneWeightIncrease;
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
};

struct FDTransInfo
{
    FName TransitionName;
    FName AnimName_Fd;
    FName AnimName_Bd;
    FName AnimName_Lt;
    FName AnimName_Rt;
};

struct FTransInfo
{
    FName TransName;
    FVector2D Range;
    FLOAT BlendTime;
    BITFIELD bAdjustAnimPos : 1;
    BITFIELD bNoTransitionAnim : 1;
    BITFIELD bForcePlayerToAim : 1;
};

struct FMovementDef
{
    FLOAT BaseSpeed;
    TArray<FTransInfo> Move2IdleTransitions;
    TArray<class UAnimNodeSequence*> SeqNodes;
};

struct FRotTransitionInfo
{
    FLOAT RotationOffset;
    FName TransName;
};

struct FTIP_Transition
{
    FName TransName;
    FName AnimName;
};

struct FBoneCopyInfo
{
    FName SrcBoneName;
    FName DstBoneName;
    INT SrcBoneIndex;
    INT DstBoneIndex;
};

struct FCtrlInfo
{
    FName ControlName;
    FName SeqNodeName;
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
};

struct FMaterialTexParamMod
{
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    class UTexture* NewTexture;
};

struct FMaterialVectorParamMod
{
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    FLinearColor VectorVal;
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
};

struct FCoverModParams
{
    INT AttachedCoverIndex;
    BITFIELD bDisableCoverLink : 1;
    INT SlotIndex;
    BITFIELD bDisableSlot : 1;
    BYTE NewCoverType;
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
};

struct FDestructibleSubobject
{
    FName SubObjName;
    class UStaticMeshComponent* Mesh;
    TArray<FObjectDamageModifier> DamageMods;
    FLOAT DefaultHealth;
    FObjectDamageModifier UndoMod;
};

struct FReplicatedDamageModInfo
{
    BYTE objIdx;
    BYTE ModIdx;
    BITFIELD bPartial : 1;
};

struct FTeamEncouragementData
{
    TArray<class USoundCue*> COGSounds;
    TArray<class USoundCue*> LocustSounds;
};

struct FSettingInfo
{
    FName WidgetName;
    FString Desc;
};

struct FSettingInfo_Bool : FSettingInfo
{
    FString ValuesDesc[2];
    BITFIELD bValue : 1;
};

struct FSettingInfo_Float : FSettingInfo
{
    FLOAT MinValue;
    FLOAT MaxValue;
    FLOAT Value;
};

struct FSettingInfo_Int : FSettingInfo
{
    TArray<INT> PotentialValues;
    TArray<FString> ValuesDesc;
    INT Value;
};

struct FOrderDisplayInfo
{
    FString OrderLabel;
    FString ButtonText;
    FLOAT ButtonDistanceFromCenter;
    FLOAT TextOffsetFromButton;
    BYTE Placement;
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
};

struct FTutorialDataConsts
{
    BYTE TutorialType;
    class UUIScene* Scene;
    FName ObjectiveName;
    FString ObjectiveDesc;
    FLOAT DialogDuration;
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
};

struct FVehicleEffect
{
    FName EffectStartTag;
    FName EffectEndTag;
    class UParticleSystem* EffectTemplate;
    FName EffectSocket;
    class UParticleSystemComponent* EffectRef;
};

struct FVehicleAnim
{
    FName AnimTag;
    TArray<FName> AnimSeqs;
    FLOAT AnimRate;
    BITFIELD bAnimLoopLastSeq : 1;
    FName AnimPlayerName;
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
};

struct FTimePosition
{
    FVector Position;
    FLOAT Time;
};

class UActorFactoryPushable : public UActorFactoryMover
{
public:
};

class UWarCameraModifier : public UCameraModifier
{
public:
    BYTE Priority;
    BITFIELD bExclusive : 1;
    FLOAT AlphaInTime;
    FLOAT AlphaOutTime;
    FLOAT Alpha;
    FLOAT TargetAlpha;
};

class UWarCamMod_ScreenShake : public UWarCameraModifier
{
public:
    TArray<FScreenShakeStruct> Shakes;
    FScreenShakeStruct TestShake;
    FLOAT TargetingAlpha;

    void execUpdateScreenShake(FFrame& Stack, RESULT_DECL);
};

class ABattleStatusMonitor : public AActor
{
public:
    FBattleStatusStruct COGBattleStatus;
    FLOAT CombatLullNotifyTime;
    FLOAT LastCombalLullEvent;
    TArray<FRecentEnemyNotice> RecentNoticeQueue;
    FLOAT LastZeroKnownEnemiesTime;
    BITFIELD bNoGUDSNextUpdate : 1;
};

class AGUDManager : public AActor
{
public:
    FGUDEventProperties EventProperties[100];
    TArray<FGUDEvent> QueuedEvents;
    BITFIELD bDebugGUDEvents : 1;
    BITFIELD bRollDiceRightAway : 1;
    BITFIELD bShowGUDDebugText : 1;
    FLOAT MaxWitnessDistSq;
    FLOAT GlobalChanceToPlayMultiplier;
    BITFIELD bDisabled : 1;
    BYTE TeamChannel[3];

    void execChooseLineToPlay(FFrame& Stack, RESULT_DECL);
};

class ACoverLink_Dynamic : public ACoverLink
{
public:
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
public:
};

class ACoverSlotMarker_Dynamic : public ACoverSlotMarker
{
public:
};

class UWarDamageType : public UDamageType
{
public:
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
public:
    class USeqAct_DummyWeaponFire* FireAction;
    class AActor* OriginActor;
    class AActor* TargetActor;
    INT ShotCount;
};

class UEmergenceHoleRenderingComponent : public UPrimitiveComponent
{
public:
};

class AWarEmitter : public AEmitter
{
public:
    class USoundCue* Sound;
    class UParticleSystem* ParticleSystem;
};

class ASpawnedWarEmitter : public AWarEmitter
{
public:
};

class AEmit_CameraBlood : public ASpawnedWarEmitter
{
public:
    FLOAT DistFromCamera;
    class AWarPlayerCamera* Cam;

    void execUpdateLocation(FFrame& Stack, RESULT_DECL);
};

class UGUDData : public UObject
{
public:
    TArray<FGUDLine> GUDLines;
    FGUDAction GUDActions[165];
};

class AHammerOfDawnBeamManagerBase : public AActor
{
public:
    BITFIELD bEnabled : 1;
    FVector DirectionToDeathRayOriginNorm;
    BITFIELD bPlayerNotifiedOfDisabledStatus : 1;

    void execIsAValidHODTarget(FFrame& Stack, RESULT_DECL);
};

class AHeadTrackTarget : public AActor
{
public:
    FLOAT Radius;
    BITFIELD bEnabled : 1;
    class AActor* AlternateLookatActor;
    FName AlternateLookAtActorBoneName;
    BITFIELD bRegistered : 1;
    BYTE PawnFilter;
    class UDrawSphereComponent* SphereRenderComponent;
};

class AInterpActor_Pushable : public AInterpActor
{
public:
    FLOAT PushForce;
    FVector PushDirection;
    class USoundCue* PushSound;
    FLOAT MaxSpeed;
};

class AJumpPoint : public APathNode
{
public:
};

class AKryllFlockBase : public AInterpActor
{
public:
};

class AKryllRepulsor : public AActor
{
public:
    FLOAT Radius;
    BITFIELD bEnabled : 1;
    class UDrawSphereComponent* SphereRenderComponent;

    void execEncompasses(FFrame& Stack, RESULT_DECL);
};

class AKryllRepulsorCone : public AKryllRepulsor
{
public:
    FLOAT Angle;
    class UDrawConeComponent* ConeRenderComponent;
};

class AWarPawn : public AGamePawn
{
public:
    class UParticleSystem* GoreImpactParticle;
    FName FullBodyNodeName;
    class UWarAnim_Slot* FullBodyNode;
    FName HeadSlotName;
    FString DisplayName;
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
    FString CharacterName;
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
    TArray<BYTE> ActionSpecialMoves;
    TArray<BYTE> CoverActionSpecialMoves;
    class AActor* HeadLookAtActor;
    FName HeadLookAtBoneName;
    class AHeadTrackTarget* CurrentHeadTrackTargetActor;
    INT EffectCount;
    FVector SpecialMoveLocation;
    TArray<class UClass*> SpecialMoveClasses;
    TArray<class UWarSpecialMove*> SpecialMoves;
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
    TArray<FLOAT> CoverMovementPct;
    TArray<class UClass*> DefaultInventory;
    INT DefaultHealth;
    FLOAT DefaultGroundSpeed;
    class USoundCue* HealthRechargeStartSound;
    class USoundCue* DeadBodyImpactSound;
    FLOAT DeadBodyImpactThreshold;
    FName TorsoBoneName;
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
    TArray<FLocDmgStruct> LocDmgArray;
    class UStaticMeshComponent* HeadShotNeckGoreAttachment;
    TArray<class UStaticMesh*> HeadChunks;
    TArray<FName> ForwardDeathAnimationList;
    TArray<FName> BackwardDeathAnimationList;
    TArray<FName> DangleBones;
    TArray<FName> PhysicsBodyImpactBoneList;
    FLOAT PhysicsImpactBlendTimeToGo;
    FLOAT PhysicsHitReactionImpulseScale;
    FLOAT PhysicsImpactBlendOutTime;
    FLOAT PhysicsImpactMassEffectScale;
    FVector2D PhysHRMotorStrength;
    FVector2D PhysHRSpringStrength;
    TArray<FPhysicsImpactRBRemap> PhysicsImpactRBRemapTable;
    TArray<FName> PhysicsImpactSpringList;
    TArray<FName> GoreBreakableJoints;
    TArray<FDeadRagdollLimitScale> RagdollLimitScaleTable;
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
    FName NeckBoneName;
    FName PelvisBoneName;
    FName MeleeDamageBoneName;
    FName LeftFootBoneName;
    FName RightFootBoneName;
    FName RightHandSocketName;
    FName LeftHandSocketName;
    FName HeadSocketName;
    class UClass* AttachClass_RightHand;
    class UClass* AttachSlotClass_Holster;
    class UClass* AttachSlotClass_Belt;
    class UClass* AttachSlotClass_LeftShoulder;
    class UClass* AttachSlotClass_RightShoulder;
    TArray<FSAttachSlot> AttachSlots;
    FLOAT BlindFirePct;
    INT NumFireTickets;
    TArray<class AController*> FireTickets;
    FName SightBoneName;
    TArray<class UAnimNodeAimOffset*> AimOffsetNodes;
    TArray<class UWarAnim_Slot*> BodyStanceNodes;
    class UWarAnim_Slot* CustomCameraAnimNode;
    FCustomCameraAnimPropertiesStruct CustomCameraAnimProperties;
    FLOAT CameraBoneMotionScale;
    FBodyStance KismetBodyStance;
    FBodyStance BS_StartValveTurnMove;
    FBodyStance BS_StopValveTurnMove;
    FBodyStance BS_LoopValveTurnMove;
    FBodyStance BS_IdleLoopValveTurnMove;
    FBodyStance BS_Junker_Driving_Idle;
    FBodyStance BS_Junker_Passenger_A_Idle;
    FBodyStance BS_Junker_Passenger_B_Idle;
    TArray<class UAnimSet*> MATAnimSets;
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
    TArray<class USequenceEvent*> DialogueEvents;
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
    TArray<class UWarSkelCtrl_Recoil*> RecoilNodes;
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
    TArray<FAimAttractor> AimAttractors;
    FScreenShakeStruct Run2CoverCameraShake;
    FLOAT Run2CoverMinCameraShakeDistSqThreshold;
    FLOAT Run2CoverMaxCameraShakeDistSqThreshold;
    class UClass* GUDDataClass;
    FDelayedSpeakLineParamStruct DelayedSpeakLineParams;
    class UAudioComponent* CurrentlySpeakingLine;
    class UAudioComponent* FacialAudioComp;
    FLOAT PawnRotationInterpolationTime;
    FLOAT PawnRotationBlendTimeToGo;
    FTakeHitInfo LastTakeHitInfo;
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
    FName PickupFocusBoneName;
    FName PickupFocusBoneNameKickup;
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
    FBodyStance BS_HeadCoverLoop;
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
    FName DeathCamLookatBoneName;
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
public:
    BYTE RemoveHelmet;
    BYTE RemoveHelmet2;
    class UStaticMeshComponent* HeadSlotStaticMesh2;
    BITFIELD bHasHelmetOn : 1;
};

class APawn_COGGear : public APawn_Infantry
{
public:
};

class APawn_COGDom : public APawn_COGGear
{
public:
    FLOAT DomAIHitPoints;
    FLOAT RatioOfDefaultToSimulatedHP;
};

class APawn_COGMarcus : public APawn_COGGear
{
public:
};

class APawn_GeistCorpser : public AWarPawn
{
public:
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
    TArray<FLegIKInfo> LegsIKInfo;
    FName AnimStabIntro_Start;
    FName AnimStabIntro_Loop;
    FName AnimStabIntro_End;
    FName AnimStab_Loop;
    FName AnimStabOutro_Start;
    FName AnimStabOutro_Loop;
    FName AnimStabOutro_End;
    FName AnimStabBody_Intro;
    FName AnimStabBody_Hold;
    FName AnimStabBody_Outro;
    TArray<class AWarAI_Corpser_Encroacher*> Encroachers;
    INT MouthDamageThreshold;
    INT MouthDamageTaken;
    INT BellyDamageThreshold;
    INT BellyDamageTaken;
    FVector2D BellyResetTime;
    FBodyStance BS_MouthOpen;
    class AWarPointOfInterest* MouthPOI;
    class AWarPointOfInterest* BellyPOI;
    FLOAT TimeUntilPOIHelpStarts;
    FScreenShakeStruct ScreamCamShake;
    FScreenShakeStruct StabCamShake;
    FScreenShakeStruct StompCamShake;
    TArray<FLegAttackPattern> Patterns;
    INT PatternIdx;
    INT PatternLegIdx;
    TArray<FCorpserStageInfo> Stages;
    BYTE CurrentStageIndex;
    TArray<FAttackZoneInfo> AttackZones;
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
public:
    class AWarPawn* Driver;
    class UClass* DriverClass;
    FName DriverSocket;
    class UClass* GunnerClass;
    class AWarPawn* Gunner;
    FName GunnerSocket;
};

class APawn_GeistWretch : public AWarPawn
{
public:
    BITFIELD bWaitForKnockOff : 1;
    BITFIELD bSuicidal : 1;
    BITFIELD bFleshTimer : 1;
    class AWarPawn* Victim;
    FLOAT LeapSpeed;
    FVector ReplicatedFloor;
};

class AWarProjectile : public AProjectile
{
public:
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
public:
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
    FScreenShakeStruct ExploShake;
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
    FMeleeVictimInfo MeleeVictim;

    void execRunPhysicsSimulationTilEnd(FFrame& Stack, RESULT_DECL);
};

class AWarRemoteSpeaker : public AReplicationInfo
{
public:
    class UClass* GUDDataClass;
    BITFIELD bSpeaking : 1;
    FRemoteSpeakerDelayedLine DelayedLineParams;
    class UAudioComponent* CurrentlySpeakingLine;
    INT TeamIndex;
    BITFIELD bEnabled : 1;
};

class ARemoteSpeaker_COGAnya : public AWarRemoteSpeaker
{
public:
};

class ARemoteSpeaker_Generic : public AWarRemoteSpeaker
{
public:
};

class USeqAct_AddObjective : public USequenceAction
{
public:
    FName ObjectiveName;
    FString ObjectiveDesc;
    BITFIELD bNotifyPlayer : 1;
};

class USeqAct_AIAssignRoute : public USeqAct_Latent
{
public:
    BITFIELD bMoveImmediately : 1;
    BITFIELD bForceClearTether : 1;
    BYTE RouteDirection;
};

class USeqAct_AIFactory : public USequenceAction
{
public:
    TArray<FName> InventoryTypeNames;
    TArray<FAISpawnInfo> SpawnSets;
    TArray<FAITypeInfo> SpawnInfo;
    TArray<FAISpawnInfo> PresetSpawnSets;
    TArray<class AActor*> SpawnPoints;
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
    TArray<class AActor*> MoveTargets;
    INT MoveTargetIdx;
    TArray<class ACoverGroup*> CoverGroups;
    INT CoverGroupIdx;
    FLOAT TeleportDistance;
    FLOAT TeleportZDistance;

    void execCanSpawnAtLocation(FFrame& Stack, RESULT_DECL);
};

class USeqAct_AIMove : public USequenceAction
{
public:
    FLOAT TetherDistance;
    BYTE RouteDirection;
    TArray<class AActor*> MoveTargets;
    TArray<class AActor*> FocusTarget;
    BITFIELD bInterruptable : 1;
    BITFIELD bClearTetherOnArrival : 1;
    TArray<class AWarAI_Drone*> AITargets;

    void execReachedGoal(FFrame& Stack, RESULT_DECL);
};

class USeqAct_AISetTetherDist : public USequenceAction
{
public:
    FLOAT TetherDistance;
    class AActor* TetherActor;
};

class USeqAct_AIShootAtTarget : public USequenceAction
{
public:
};

class AWarPlayerCamera : public ACamera
{
public:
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
    FCamFocusPoint FocusPoint;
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
    TArray<FPenetrationAvoidanceFeeler> PenetrationAvoidanceFeelers;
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
public:
    BYTE ChapterCompleted;
};

class UWarTypes : public UObject
{
public:
};

class USeqAct_ClearObjectives : public USequenceAction
{
public:
};

class USeqAct_CompleteObjective : public USequenceAction
{
public:
    FName ObjectiveName;
    BITFIELD bAborted : 1;
    BITFIELD bNotifyPlayer : 1;
};

class USeqAct_CompleteWave : public USequenceAction
{
public:
    FName WaveName;
    BITFIELD bAborted : 1;
};

class USeqAct_ControlBackupLoadingMovie : public USequenceAction
{
public:
    BITFIELD bPauseAfterDisable : 1;
};

class USeqAct_ControlGearsMovie : public USequenceAction
{
public:
    FString MovieName;
};

class UUIScene_BaseHudScene : public UUIScene
{
public:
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
public:
    FScriptDelegate __OnResults__Delegate;
    FScriptDelegate __OnSceneClose__Delegate;
    FScriptDelegate __OnFadeOutCompleted__Delegate;
};

class USeqAct_DisplayPathChoice : public USequenceAction
{
public:
    FString TitleMarkup;
    FString LeftDescMarkup;
    FString RightDescMarkup;
    BITFIELD bIsDone : 1;
    BITFIELD bIsLeftChoiceResult : 1;
    class UUIScene* PathChoiceScene;
};

class USeqAct_DummyWeaponFire : public USeqAct_Latent
{
public:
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
public:
    FName ObjectiveName;
    BITFIELD bAborted : 1;
    BITFIELD bNotifyPlayer : 1;
};

class USeqAct_GetPlayerTeam : public USequenceAction
{
public:
};

class USeqAct_GetTeammate : public USequenceAction
{
public:
    TArray<class UClass*> RequiredInventory;
};

class USeqAct_KillPlayers : public USequenceAction
{
public:
    BITFIELD bShouldGib : 1;
    BITFIELD bKillPlayers : 1;
    BITFIELD bKillEnemies : 1;
    BITFIELD bKillFriends : 1;
};

class USeqAct_ModifyDifficulty : public USequenceAction
{
public:
    FAttributeRatingStruct AcurracyMultiplierValues;
    FAttributeRatingStruct HealthMultiplierValues;
    FAttributeRatingStruct AcquisitionTimeMultiplierValues;
    INT HealthRating;
    INT AccuracyRating;
    INT AcquisitionTimeRating;
};

class USeqAct_NotifyCoopSplit : public USequenceAction
{
public:
};

class USeqAct_PlayCinematic : public USequenceAction
{
public:
};

class USeqAct_PrecacheResources : public USequenceAction
{
public:
};

class USeqAct_RainCloudTurnOnOff : public USequenceAction
{
public:
};

class USeqAct_RainDropsGroundTurnOnOff : public USequenceAction
{
public:
};

class USeqAct_RainDropsSelfTurnOnOff : public USequenceAction
{
public:
};

class USeqAct_SetGUDSFrequency : public USequenceAction
{
public:
    FLOAT GlobalFrequencyMultiplier;
};

class AWarAI_Drone : public AAIController
{
public:
    FLOAT AdjustToSlotTime;
    BYTE PerceptionMood;
    BYTE CombatMood;
    BYTE PendingCoverAction;
    BYTE OldCoverType;
    BYTE RouteDirection;
    BYTE EmergeSpecialMove;
    BYTE QueuedSpecialmove;
    TArray<FPlayerInfo> EnemyList;
    TArray<FDelayUpdateInfo> DelayUpdateList;
    TArray<class AActor*> TargetList;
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
    TArray<FName> WaitEvents;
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
    TArray<class ACoverGroup*> CoverGroupList;
    FLOAT MaxCoverSearchDist;
    class AActor* FearActor;
    FVector FearLocation;
    class AActor* FireTarget;
    TArray<FCommandInfo> ActiveSquadAction;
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
    TArray<class UClass*> CombatSpectrum;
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
    TArray<FName> AILogFilter;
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
};

class USeqAct_Speak : public USeqAct_PlaySound
{
public:
    BITFIELD bTurnHeadTowardsAddressee : 1;
};

class USeqAct_StreamByURL : public USeqAct_Latent
{
public:
    INT Stage;
};

class USeqAct_ToggleCountdown : public USequenceAction
{
public:
    FLOAT TotalCountdownInSeconds;
    BITFIELD bKillPlayersAtExpiration : 1;
    class AWarCountdownObj* CountdownObj;
};

class USeqAct_ToggleHammerOfDawn : public USequenceAction
{
public:
    BITFIELD bSuppressAlert : 1;
};

class USeqAct_TravelMap : public USequenceAction
{
public:
    FString MapName;
    FString Parameters;
};

class USeqAct_TriggerGUDSEvent : public USequenceAction
{
public:
    BYTE EventID;
    FLOAT DelaySeconds;
};

class USeqAct_Tutorial : public USequenceAction
{
public:
    BITFIELD bIsCompleted : 1;
    BYTE TutorialType;
    class UUIScene* Scene;
    FName ObjectiveName;
    FString ObjectiveDesc;
    FLOAT DialogDuration;
};

class USeqAct_TutorialManual : public USeqAct_Tutorial
{
public:
};

class USeqAct_VinceTag : public USequenceAction
{
public:
    FString VinceTagID;
    FString VinceTagSummary;
    BYTE VinceTagType;
};

class USeqAct_WaitForGearsMovieComplete : public USeqAct_Latent
{
public:
    FString MovieName;
};

class UUIScene_CheckDevice : public UUIScene
{
public:
    FScriptDelegate __OnSceneClose__Delegate;
};

class USeqAct_WarCheckPoint : public USequenceAction
{
public:
    class UUIScene* CheckDeviceScene;
    BITFIELD bDisplayCheckpointingText : 1;
    BITFIELD bFireCheckPointActivedEvent : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bShouldSave : 1;
};

class USeqAct_WarChoosePath : public USequenceAction
{
public:
    class UUIScene* ChoosePathUIScene;
    BITFIELD bChooseLeftPath : 1;
    BITFIELD bChooseRightPath : 1;
};

class USeqAct_WarUseCommLink : public USeqAct_Latent
{
public:
    BITFIELD bStopped : 1;
    BITFIELD bStarted : 1;
    BITFIELD bFinished : 1;
    BITFIELD bUseCommLink : 1;
    class USoundCue* SingleLineSound;
    FLOAT SoundDuration;
};

class USeqCond_GetDifficulty : public USequenceCondition
{
public:
};

class USeqCond_HasCOGTag : public USequenceCondition
{
public:
};

class USeqCond_HasInventory : public USequenceCondition
{
public:
    TArray<class UObject*> Players;
    TArray<class UClass*> InventoryTypes;
};

class USeqCond_IsCoop : public USequenceCondition
{
public:
};

class USeqCond_IsInKryllFlock : public USequenceCondition
{
public:
    class UObject* Flock;
    class UObject* TestObj;
};

class USeqCond_IsStunned : public USequenceCondition
{
public:
};

class USeqCond_PawnType : public USequenceCondition
{
public:
    class UObject* CheckPawn;
    TArray<FArrayHack> PawnTypes;
};

class USeqEvent_ReaverGunnerDied : public USequenceEvent
{
public:
};

class USeqEvt_Interaction : public USequenceEvent
{
public:
    BITFIELD bCheckInteractDistance : 1;
    BITFIELD bCheckInteractFOV : 1;
    FLOAT InteractDistance;
    FLOAT InteractFOV;
    FActionInfo InteractAction;
};

class USeqEvt_CheckpointActivated : public USequenceEvent
{
public:
};

class USeqEvt_CoopTouch : public USeqEvent_Touch
{
public:
};

class USeqEvt_EnteredRevivalState : public USequenceEvent
{
public:
};

class USeqEvt_Input : public USequenceEvent
{
public:
    BYTE ButtonAction;
    TArray<FString> ButtonNames;
    FName ButtonName;
    BITFIELD bTrapInput : 1;

    void execCheckInputActivate(FFrame& Stack, RESULT_DECL);
};

class USeqEvt_WDODamageModApplied : public USequenceEvent
{
public:
    FName SubObjectName;
    FName DamageModName;
};

class USeqVar_Anya : public USeqVar_Object
{
public:
};

class USeqVar_Dom : public USeqVar_Object
{
public:
};

class USeqVar_GenericRemoteSpeaker : public USeqVar_Object
{
public:
};

class USeqVar_Marcus : public USeqVar_Object
{
public:
};

class USeqVar_WarCheckpoint : public USequenceVariable
{
public:
    class AWarCheckpoint* Checkpoint;
    BITFIELD bToggleSequence : 1;
};

class UWarSoundGroup : public UObject
{
public:
    FWarSoundGroupEntry Sounds[51];
};

class ATrigger_LadderInteraction : public ATrigger
{
public:
    BITFIELD bIsTopOfLadder : 1;
    class AStaticMeshActor* LadderSMActor;
    FVector BottomLocOffset;
    FRotator BottomRotOffset;
    FVector TopLocOffset;
    FRotator TopRotOffset;
};

class ATrigger_WheelInteraction : public ATrigger
{
public:
    class AActor* WheelActor;
    INT TurnsToComplete;
    INT OriginalTurnsToComplete;
    FLOAT TurnDelay;
    FLOAT LastTurnTime;
};

class ATurret : public AVehicle
{
public:
    class AController* Claim;
    TArray<class UClass*> DefaultInventory;
    FRotator AimDir;
    FRotator DesiredAimDir;
    FVector2D YawLimit;
    FLOAT TurretTurnRateScale;
    FVector CannonFireOffset;
    FName PitchBone;
    FName BaseBone;
    FVector EntryPosition;
    BITFIELD bRelativeExitPos : 1;
    BITFIELD bSpottedSomething : 1;
    BITFIELD bDebugTurret : 1;
    FsPointOfView POV;
    FActionInfo InteractAction;
    class AWeapon* MyWeapon;
    FName LeftHandBoneHandleName;
    FName RightHandBoneHandleName;

    void execUpdateDriver(FFrame& Stack, RESULT_DECL);
};

class UUIAction_ActEnabled : public UUIAction
{
public:
    INT ActNum;
};

class UUIAction_AddMapToCycle : public UUIAction
{
public:
};

class UUIAction_AllowedToCheckpoint : public UUIAction
{
public:
};

class UUIAction_AreWeaponsSwapped : public UUIAction
{
public:
};

class UUIAction_CheckDeviceSpace : public UUIAction
{
public:
    INT RequiredSpace;
};

class UUIAction_CheckPermission : public UUIAction
{
public:
    INT NumPlayersRequired;
    INT MaxPlayersPossible;
    BYTE RequiredLoginStatus;
    BITFIELD bRequireOnlinePriviledge : 1;
    BITFIELD bRequireLinkConnection : 1;
};

class UUIAction_CheckStorageDevice : public UUIAction
{
public:
};

class UUIAction_CycleLeaderboardType : public UUIAction
{
public:
    BYTE FilterType;
    BITFIELD bCycleBackward : 1;
};

class UUIScene_Confirmation : public UUIScene_BaseHudScene
{
public:
    BITFIELD bSimpleMode : 1;
    FScriptDelegate __OnResults__Delegate;
    FScriptDelegate __OnSceneClose__Delegate;
    FScriptDelegate __OnFadeOutCompleted__Delegate;
};

class UUIAction_DisplayMessageBox : public UUIAction
{
public:
    FString TitleMarkup;
    FString MessageMarkup;
    FString ButtonMarkup;
    BITFIELD bSimpleDialog : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bMessageResult : 1;
    class UUIScene* OpenedScene;
    class UUIScene* MessageBoxScene;
    FLOAT MinOpacity;
};

class UUIAction_EnableOnFocus : public UUIAction
{
public:
};

class UUIAction_FilterPlayerIndex : public UUIAction
{
public:
    INT PlayerIndexToMatch;
};

class UUIAction_FlashButton : public UUIAction
{
public:
    FLOAT WaitTime;
    FLOAT FlashTime;
};

class UUIAction_GetCharacterImage : public UUIAction
{
public:
    INT CharacterIndex;
    BITFIELD bCogCharacter : 1;
    FString ImageMarkup;
    FString DescriptionMarkup;
};

class UUIAction_GetFirstMap : public UUIAction
{
public:
    FString MapName;
};

class UUIAction_GetLoginStatus : public UUIAction
{
public:
    INT PlayerID;
};

class UUIAction_GetNextValue : public UUIAction
{
public:
    FString NextValue;
};

class UUIAction_GetOptionIndex : public UUIAction_GetValue
{
public:
    INT CurrentIndex;
};

class UUIAction_GoToHostMenu : public UUIAction
{
public:
    class UUIScene* HostScene;
};

class UUIAction_IsActuallyCoop : public UUIAction
{
public:
};

class UUIAction_IsInsaneUnlocked : public UUIAction
{
public:
};

class UUIAction_LoadSaveGame : public UUIAction
{
public:
    FString Filename;
};

class UUIAction_LoadSettings : public UUIAction
{
public:
};

class UUIAction_MoveCycleMap : public UUIAction
{
public:
    INT MoveAmount;
};

class UUIAction_PlayTestSound : public UUIAction
{
public:
    class USoundCue* PlaySound;
    BITFIELD bCreateComponent : 1;
};

class UUIAction_RefreshSaveGames : public UUIAction
{
public:
    INT DeviceID;
};

class UUIAction_RemoveMapFromCycle : public UUIAction
{
public:
    BITFIELD bRemoveAll : 1;
};

class UUIAction_ResetToDefault : public UUIAction
{
public:
    BYTE OptionGroup;
};

class UUIAction_SaveCheckpoint : public UUIAction
{
public:
    FString Parameters;
};

class UUIAction_SaveGameExists : public UUIAction
{
public:
    FString Filename;
    INT bIsDone;
    INT bExists;
};

class UUIAction_SaveSettings : public UUIAction
{
public:
};

class UUIAction_SelectLeaderboardItem : public UUIAction
{
public:
};

class UUIAction_SelectNextMatchResult : public UUIAction
{
public:
    INT MaxResults;
};

class UUIAction_ServerTravel : public UUIAction
{
public:
    FString MapName;
};

class UUIAction_SetAct : public UUIAction
{
public:
    INT Act;
};

class UUIAction_SetButtonBar : public UUIAction
{
public:
    BITFIELD bSetDirectly : 1;
    FString Title;
    FString ButtonString[4];
};

class UUIAction_SetConnectionTypes : public UUIAction
{
public:
    INT NumPrivateConnections;
};

class UUIAction_SetCustomized : public UUIAction
{
public:
    BITFIELD bCustomized : 1;
};

class UUIAction_SetDescription : public UUIAction
{
public:
    FString DescriptionLocation;
};

class UUIAction_SetDifficultyProperty : public UUIAction
{
public:
    INT DifficultyLevel;
};

class UUIAction_SetFriendlyFire : public UUIAction
{
public:
    BITFIELD bFriendlyFire : 1;
};

class UUIAction_SetPauseTitles : public UUIAction
{
public:
    class UUILabel* ActLabel;
    class UUILabel* ChapterLabel;
};

class UUIAction_SetQuickmatchLabels : public UUIAction
{
public:
};

class UUIAction_SetStatDetailLabels : public UUIAction
{
public:
};

class UUIAction_SetWarPCControllerId : public UUIAction
{
public:
};

class UUIAction_ShowCoopGamerCard : public UUIAction
{
public:
};

class UUIAction_ShowLeaderboardGamerCard : public UUIAction
{
public:
};

class UUIAction_StreamMap : public USeqAct_TravelMap
{
public:
};

class UUIAction_ToggleAutoDedicated : public UUIAction
{
public:
    BITFIELD bClearAuto : 1;
};

class UUIAction_ToggleVersusMapEnable : public UUIAction
{
public:
};

class UUIAction_TransferMapCycle : public UUIAction
{
public:
    BITFIELD bTransferToProfile : 1;
};

class UUIAction_TransferVersusMap : public UUIAction
{
public:
    BITFIELD bTransferToProfile : 1;
};

class UUIAction_UpdateContentButton : public UUIAction
{
public:
};

class UUIAction_UpdatePlayers : public UUIAction
{
public:
    BITFIELD bResetControllerId : 1;
    BITFIELD bCreateSecondPC : 1;
    BITFIELD bRemovePrimaryPC : 1;
    BITFIELD bForceOnePC : 1;
};

class UUIAction_UpdateUnlockedChapters : public UUIAction
{
public:
    class USurface* CompletedImages[3];
};

class UUIAction_VersusSettingsTransfer : public UUIAction
{
public:
    BITFIELD bTransferToProfile : 1;
    BITFIELD bAutostartDedicated : 1;
};

class UUIAction_WarfareCreateOnlineGame : public UUIAction
{
public:
    FName DataStoreName;
    FString MapName;
    FString Parameters;
    BITFIELD bCoopGame : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bSuccess : 1;
    TArray<FString> WeaponAliases;
    FString ExecCmd;
};

class UUIAction_WarJoinOnlineGame : public UUIAction_JoinOnlineGame
{
public:
};

class UUICond_CompareInt : public UUIAction
{
public:
    INT ValueA;
    INT ValueB;
};

class UUIDataProvider_WarfareResource : public UUIResourceDataProvider
{
public:
    INT Filter;
};

class UUIDataProvider_VersusCharacters : public UUIDataProvider_WarfareResource
{
public:
    INT CharacterIndex;
    BITFIELD bCogCharacter : 1;
    FString ImageMarkup;
    FString DescriptionMarkup;
};

class UUIDataProvider_WarfareSearchResult : public UUIDataProvider_Settings
{
public:
    class USurface* LatencyImages[3];
    INT LatencyThresholds[2];
};

class UUIDataProvider_WarCoopSearchResult : public UUIDataProvider_WarfareSearchResult
{
public:
};

class UUIDataProvider_WarfareMaps : public UUIDataProvider_WarfareResource
{
public:
    FString MapName;
    FString FriendlyName;
    FString Description;
    FString LevelPreviewImageMarkup;
    BITFIELD bUnlocked : 1;
    FString ChapterPointID;
    class USurface* CompleteImage;
};

class UUIDataProvider_WarfareVersusMaps : public UUIDataProvider_WarfareResource
{
public:
    FString MapName;
    FString FriendlyName;
    FString Description;
    FString LevelPreviewImageMarkup;
    BITFIELD bIncludedInMapCycle : 1;
};

class UUIDataProvider_WarGameSaves : public UUIDataProvider_OnlinePlayerDataBase
{
public:
    void* VfTable_IUIListElementCellProvider;
    TArray<FWarGameSave> SaveGameList;
    INT DeviceID;
};

class UUIDataProvider_WarTDMSearchResult : public UUIDataProvider_WarfareSearchResult
{
public:
};

class UUIDataStore_Warfare : public UUIDataStore
{
public:
    void* VfTable_IUIListElementProvider;
    class UUIDataProvider_WarGameSaves* SaveGamesProvider;
    class ULocalPlayer* Player;
};

class UUIDataStore_WarfareGameResource : public UUIDataStore_GameResource
{
public:
    void* VfTable_IUIListElementCellProvider;
    TArray<FSceneButtons> ButtonsArray;
    FScriptMap ButtonsMap;
    INT CurrentFilter;
    FString HostingGame;
    FString LoadGame;
    FString ConnectionType;
    FString CurrentMap;
    FString CurrentChapterPoint;
    FString Splitscreen;
    FString GameSettingsDatastore;
    INT EnabledButton;
    TArray<INT> MapCycle;
    FString GlobalMessage_TitleMarkup;
    FString GlobalMessage_MessageMarkup;
    BITFIELD DisplayGlobalMessage : 1;
    FString RefreshMessage;
    FString SearchingMessage;
    FString NoMatchesFoundMessage;
    INT AllowPublicSlots;
    INT CurrentVersusMap;
    INT DisplayedStorageDeviceError;
    INT SkipTitleScreen;
    INT ShouldSave;
    INT ShouldShowCreditsScreen;
};

class UUIEvent_LoginChanged : public UUIEvent
{
public:
};

class UUIEvent_MatchSearchComplete : public UUIEvent
{
public:
    BITFIELD bHasMatches : 1;
};

class UUIEvent_OptionChanged : public UUIEvent_ValueChanged
{
public:
    INT CurrentIndex;
    INT PreviousIndex;
};

class UUIFadeImage : public UUIImage
{
public:
    class UUITexture* OldImage;
    FLOAT FadeTime;
    FLOAT StartFadeTime;
    BITFIELD bDataStoreSet : 1;
};

class UUIHackyAutosizeContainer : public UUIContainer
{
public:
    BYTE Justification;
    FLOAT MinimumWidth;
};

class UUIOptionButton : public UUILabelButton
{
public:
    FUIDataStoreBinding OptionDataSource;
    FScriptInterface DataProvider;
    FName FieldName;
    INT CurrentIndex;
    FUIStyleReference LeftArrowStyle;
    FUIStyleReference RightArrowStyle;
    class UClass* LeftArrowState;
    class UClass* RightArrowState;
    class UUITexture* LeftArrowTexture;
    class UUITexture* RightArrowTexture;
    FName IncrementCue;
    FName DecrementCue;
    BITFIELD bWrapOptions : 1;
};

class UUIPlayerObjectives : public UUIObject
{
public:
};

class UUIPulseLabel : public UUILabel
{
public:
    BITFIELD bPulse : 1;
    FLOAT PulseBase;
    FLOAT PulseScale;
    FLOAT PulsePeriod;
    FLOAT PulseOrigin[2];
};

class UUIScene_AttractLauncher : public UUIScene
{
public:
    BITFIELD bMoviePlaying : 1;
    BITFIELD bPaused : 1;
    FLOAT LastInput;
    class AWorldInfo* WorldInfoCache;
    FString AttractMovieName;
};

class UUIScene_CoopLobby : public UUIScene_BaseHudScene
{
public:
    class UUILabel* wMapName;
    class APlayerReplicationInfo* CoopPRI[2];
    FCoopPlayerWidgets PlayerWidgets[2];
};

class UUIScene_Credits : public UUIScene
{
public:
    FLOAT SceneTimeInSec;
    FLOAT ScrollAmount;
    FLOAT DelayBeforePictures;
    FLOAT DelayAfterPictures;
    FLOAT StartTime;
    TArray<FCreditsImageSet> ImageSets;
    INT CurrentObjectOffset;
    INT CurrentImageSet;
    class UUILabel* QuoteLabels[6];
    class UUIImage* PhotoImage[2];
    class UUILabel* TextLabels[3];
    INT CurrentTextSet;
    FLOAT StartOffset[3];
    TArray<FString> TextSets;
};

class UUIScene_MPRoot : public UUIScene_BaseHudScene
{
public:
    FString GoalScoreStr;
    FString RoundClockStr;
    FString MatchStatusStr;
    FString MatchClockStr;
    FString RoundCountStr;
    FString NextRoundInStr;
    FString NextMatchInStr;
    FString MatchBeginsInStr;
    BITFIELD bTrackingChat : 1;
};

class UUITextSlider : public UUISlider
{
public:
    FUIStyleReference LeftArrowStyle;
    FUIStyleReference RightArrowStyle;
    class UClass* LeftArrowState;
    class UClass* RightArrowState;
    class UUITexture* LeftArrowTexture;
    class UUITexture* RightArrowTexture;
};

class UUIWarfareBorder : public UUIObject
{
public:
    class UUITexture* CornerImage;
    FTextureCoordinates CornerCoords[4];
    class UUITexture* TileImages[4];
    FTextureCoordinates TileCoords[4];
    FRenderParameters RenderParamCache[8];
};

class UUIWarLabelButton : public UUILabelButton
{
public:
    FString DescriptionLocation;
};

class UUIWarSafeRegionPanel : public UUISafeRegionPanel
{
public:
    BITFIELD bForce4x3AspectRatio : 1;
    BITFIELD bUseFullRegionIn4x3 : 1;
    BITFIELD bShowBounds : 1;
};

class UVince : public UObject
{
public:
    BITFIELD bVinceEvents : 1;
};

class UVinceEvents : public UObject
{
public:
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
};

class AWalkVolume : public APhysicsVolume
{
public:
    BITFIELD bActive : 1;
};

class AWarAI_Berzerker : public AWarAI_Drone
{
public:
    BITFIELD bPreparingCharge : 1;
    BITFIELD bDirectCharge : 1;
    BITFIELD bChargeAgain : 1;
    class AActor* ChargeActor;
    FVector ChargeLocation;
    FVector ChargePivot;
    FLOAT ChargeUpdateTime;
    BYTE ChargeBreakCount;
    TArray<class AActor*> ChargeHitList;
    FLOAT MaxSearchTime;
    FLOAT ChargeAdjustFOV;
    FLOAT ChargeAdjustDist;
    FLOAT NextHearTime;
    FVector2D SniffTime;
    INT NumFootSteps;
};

class AWarAI_Corpser : public AWarAI_Drone
{
public:
    class AActor* StabVictim;
    FLOAT WretchTurtleTime;
    FLOAT InitialAttackDelay;
    BITFIELD bJustRetreated : 1;
    BITFIELD bDebugAttacking : 1;
    class APawn_GeistCorpser* Corpser;
};

class AWarAI_Corpser_Encroacher : public AActor
{
public:
    INT LegIdx;
};

class AWarAI_Wretch : public AWarAI_Drone
{
public:
    FVector2D CircleDistance;
    FVector CirclePoint;
    FLOAT LastScreamTime;
};

class AWarAirPathNode : public APathNode
{
public:
};

class AWarPickupFactory : public APickupFactory
{
public:
    FActionInfo PickupAction;
    FCanvasIcon NoSymbolIcon;
    BITFIELD bDrawNoSymbolIfNeeded : 1;
};

class UWarAnim_AimOffset : public UAnimNodeAimOffset
{
public:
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
public:
    FLOAT SliderPosition;
    TArray<FLOAT> ChildBlendInTime;
};

class UWarAnim_BaseBlendNode : public UWarAnim_BlendList
{
public:
    BITFIELD bInitialized : 1;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendAnimsByAim : public UAnimNodeSequenceBlendBase
{
public:
    FVector2D Aim;
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    FVector2D AngleOffset;
    FName AnimName_LU;
    FName AnimName_LC;
    FName AnimName_LD;
    FName AnimName_CU;
    FName AnimName_CC;
    FName AnimName_CD;
    FName AnimName_RU;
    FName AnimName_RC;
    FName AnimName_RD;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendAnimsByDirection : public UAnimNodeSequenceBlendBase
{
public:
    FLOAT BlendSpeed;
    FLOAT DirAngle;
    FLOAT LastRelevantTime;
    BITFIELD bInterpolateWeights : 1;
};

class UWarAnim_BlendByBlindUpStance : public UWarAnim_BlendList
{
public:
    class AWarPawn* WarPawnOwner;
    class AWarWeapon* Weapon;
};

class UWarAnim_BlendByCoverDirection : public UWarAnim_BlendList
{
public:
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendByCoverType : public UWarAnim_BlendList
{
public:
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendBySpeed : public UAnimNodeBlendList
{
public:
    FLOAT Speed;
    INT LastChannel;
    FLOAT BlendUpTime;
    FLOAT BlendDownTime;
    FLOAT BlendDownPerc;
    TArray<FLOAT> Constraints;
};

class UWarAnim_BlendBySpeedDirection : public UWarAnim_BlendList
{
public:
    class AWarPawn* WarPawnOwner;
    INT LastChildIndex;
};

class UWarAnim_BlendByTargetingMode : public UWarAnim_BlendList
{
public:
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
public:
    class AWarPawn* WarPawnOwner;
    BITFIELD bPlayingIntro : 1;
    BITFIELD bPlayingOutro : 1;
    BITFIELD bPlayedOutro : 1;
};

class UWarAnim_BlendByWeaponFire : public UAnimNodeBlend
{
public:
    class AWarPawn* WarPawnOwner;
    FLOAT MaxFireBlendWeight;
    FLOAT BlendInTime;
    FLOAT BlendOutTime;
};

class UWarAnim_BlendByWeaponType : public UWarAnim_BlendList
{
public:
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_BlendPerBone : public UAnimNodeBlendBase
{
public:
    class AWarPawn* WarPawnOwner;
    TArray<FPerBoneMaskInfo> MaskList;
    BYTE RotationBlendType;
    TArray<FBoneAtom> SourceAtoms;
    TArray<FMatrix> SourceMeshSpaceTM;
    TArray<FMatrix> ResultMeshSpaceTM;

    void execSetMaskWeight(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_Corpser_BlendClaw : public UAnimNodeBlendMultiBone
{
public:
    TArray<FLOAT> TargetWeight;
    TArray<FLOAT> BlendTimeToGo;
    TArray<FLOAT> ChildBlendInTime;
    TArray<FLOAT> ChildBlendOutTime;

    void execPlayAttackAnim(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_CoverBlend : public UWarAnim_BlendList
{
public:
    class AWarPawn* WarPawnOwner;
    BITFIELD bUpdatePawnActionFiringFlag : 1;
    BYTE AnimCoverAction;
};

class UWarAnim_DirectionalMove2Idle : public UWarAnim_BlendAnimsByDirection
{
public:
    TArray<FDTransInfo> DTransList;
};

class UWarAnim_Mirror_Master : public UAnimNodeBlendBase
{
public:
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
    TArray<class UWarAnim_Mirror_TransitionBlend*> TransitionNodes;
    class UAnimNodeSynch* SynchNode;
    FName GroupName;
    TArray<class UWarAnim_Slot*> BodyStanceNodes;
    TArray<FName> Drive_SkelControlNames;
    TArray<class USkelControlBase*> Drive_SkelControls;

    void execMirrorBodyStanceNode(FFrame& Stack, RESULT_DECL);
};

class UWarAnim_Mirror_TransitionBlend : public UAnimNodeBlend
{
public:
    TArray<class UAnimNodeSequence*> SeqNodes;
};

class UWarAnim_MovementNode : public UAnimNodeBlendList
{
public:
    BYTE SpeedType;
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
    FName Name_SynchNode;
    FName Name_SynchGroupName;
    FLOAT TransitionBlendOutTime;
    TArray<class UWarAnim_DirectionalMove2Idle*> TransitionNodes;
    FLOAT PrevGroupRelPos;
    FLOAT GroupRelPos;
    TArray<FMovementDef> Movements;
    void* LastTransInfo;
    FLOAT TransWeightResumeTheshold;
};

class UWarAnim_ReverseByDirection : public UAnimNodeSequence
{
public:
    BITFIELD bInvertDirection : 1;
    BITFIELD bReversed : 1;
    FLOAT SliderPosition;
    class AWarPawn* WarPawnOwner;
};

class UWarAnim_Slot : public UAnimNodeSlot
{
public:
    BITFIELD bIsPlayingCustomAnim : 1;
    FLOAT PendingBlendOutTime;
    INT CustomChildIndex;
    INT TargetChildIndex;
    TArray<FLOAT> TargetWeight;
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
public:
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
    TArray<class UWarAnim_AimOffset*> OffsetNodes;
    TArray<FRotTransitionInfo> RotTransitions;
    FLOAT TransitionBlendTime;
    INT CurrentTransitionIndex;
    FLOAT TransitionThresholdAngle;
    TArray<class UWarAnim_TurnInPlace_Player*> PlayerNodes;
};

class UWarAnim_TurnInPlace_Player : public UAnimNodeSequence
{
public:
    TArray<FTIP_Transition> TIP_Transitions;
};

class UWarAnim_TurnInPlace_Rotator : public UAnimNodeBlendBase
{
public:
    class UWarAnim_TurnInPlace* TurnInPlaceNode;
};

class UWarAnim_UpperBodyIKHack : public UAnimNodeBlendBase
{
public:
    class UWarAnim_Mirror_Master* MirrorNode;
    TArray<FBoneCopyInfo> BoneCopyArray;
    TArray<FBoneCopyInfo> BoneCopyArrayMirrored;
    TArray<BYTE> RequiredBones;
    TArray<BYTE> RequiredBonesMirrored;
    TArray<FMatrix> BoneTM;
};

class UWarAnim_Wretch_BaseBlendNode : public UWarAnim_BaseBlendNode
{
public:
};

class UWarAnim_Wretch_JumpAttack : public UWarAnim_BlendList
{
public:
    BYTE AttackState;
};

class UWarAnimNotify_ToggleSkelControl : public UAnimNotify
{
public:
    BITFIELD bTurnOn : 1;
    FLOAT BlendTime;
    TArray<FCtrlInfo> Controls;
};

class UWarCameraMode : public UCameraMode
{
public:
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
};

class UWarCam_Cover : public UWarCameraMode
{
public:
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
public:
    FVector LeanOriginOffset;
    FVector LeanOriginOffsetLow;
};

class UWarCam_Turret : public UWarCameraMode
{
public:

    void execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL);
};

class UWarCam_TurretTargeting : public UWarCam_Turret
{
public:
};

class UWarCam_Vehicle : public UWarCameraMode
{
public:

    void execShouldFollowTarget(FFrame& Stack, RESULT_DECL);
    void execUseDirectLookMode(FFrame& Stack, RESULT_DECL);
};

class UWarCam_VehicleTurret : public UWarCameraMode
{
public:
};

class UWarCam_VehicleTurretTargeting : public UWarCam_VehicleTurret
{
public:
};

class UWarCamMod_CameraBone : public UWarCameraModifier
{
public:
    FName CameraBoneName;
    FName CameraBoneRootName;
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
public:
    class UOnlineProfileSettings* ReadSettingsRequest;
    class UOnlineProfileSettings* WriteSettingsRequest;
    FScriptDelegate __OnReadProfileSettingsComplete__Delegate;
};

class AWarCheckpoint : public APathNode
{
public:
    FString MapName;
    FString CheckpointName;
    BITFIELD bIsLevelBeginning : 1;
    FLOAT TeleportDistance;
    FLOAT TeleportZDistance;
    TArray<FCheckpointOverride> Overrides;
    TArray<class ANavigationPoint*> MarcusTeleportSpots;
    TArray<class ANavigationPoint*> DomTeleportSpots;
    FLOAT ChapterLoadTextureWarmupPause;
    FLOAT CheckpointLoadTextureWarmupPause;
};

class AWarCheckpointManager : public AActor
{
public:
    class AWarCheckpoint* CurrCheckpoint;
    TArray<BYTE> CheckpointData;
    INT CheckpointVersion;
    FString SaveGameFriendlyName;

    void execMEMDEBUG_StreamNextChapter(FFrame& Stack, RESULT_DECL);
    void execGetChapterNumberFromLinearOrder(FFrame& Stack, RESULT_DECL);
    void execGetLinearOrderFromChapterNumber(FFrame& Stack, RESULT_DECL);
    void execIsCheckpointInCurrentPMap(FFrame& Stack, RESULT_DECL);
    void execToggleCheckpointMethod(FFrame& Stack, RESULT_DECL);
    void execHasCheckpoint(FFrame& Stack, RESULT_DECL);
    void execLoadCheckpointData(FFrame& Stack, RESULT_DECL);
    void execSaveCheckpointData(FFrame& Stack, RESULT_DECL);
};

class UWarCoopGameSearch_DataStore : public UUIDataStore_OnlineGameSearch
{
public:
};

class UWarCoopGameSettings : public UOnlineGameSettings
{
public:
};

class AWarCountdownObj : public AActor
{
public:
};

class UWarProfileSettings : public UOnlineProfileSettings
{
public:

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
};

class AWarCrimsonOmenPickupFactory : public AWarPickupFactory
{
public:
    class USoundCue* TagPickupSound;
    BYTE TagID;
    BITFIELD bInitialTagStateSet : 1;
    BITFIELD bVisible : 1;
    BITFIELD bDidInitialReplication : 1;
};

class AWarDestructibleObject : public AActor
{
public:
    class USoundCue* AmbientSoundCue;
    class UAudioComponent* AmbientSoundComponent;
    BITFIELD bComponentsSetUp : 1;
    BITFIELD bLimitDamageTypes : 1;
    TArray<class UClass*> VulnerableToDamageType;
    class ULightEnvironmentComponent* LightEnvironment;
    TArray<FDestructibleSubobject> SubObjects;
    TArray<FLOAT> SubObjectHealths;
    TArray<FLOAT> TempDamageCache;
    TArray<class ACoverLink*> AttachedCover;
    INT ResetCount;
    FReplicatedDamageModInfo ReplicatedDamageMods[32];
    BYTE ProcessedMods[32];

    void execDamageSubObject(FFrame& Stack, RESULT_DECL);
    void execOneTimeInit(FFrame& Stack, RESULT_DECL);
    void execApplyDamageMod(FFrame& Stack, RESULT_DECL);
    void execSetSubObjectStaticMesh(FFrame& Stack, RESULT_DECL);
};

class AWarDroppedPickup : public ADroppedPickup
{
public:
    FActionInfo PickupAction;
    class UMaterialInstanceConstant* MIC_WeaponSkin;
    FCanvasIcon NoSymbolIcon;
    FRigidBodyState RBState;
    FLOAT AngErrorAccumulator;
};

class AWarGame : public AGameInfo
{
public:
    INT MinPlayers;
    INT MinRankedPlayers;
    BYTE NumTeams;
    TArray<class AWarTeamInfo*> Teams;
    class AGUDManager* UnscriptedDialogueManager;
    BITFIELD bAllowFriendlyFire : 1;
    BITFIELD bForceHeadShot : 1;
    BITFIELD bInCoopSplit : 1;
    BITFIELD bIsDedicatedListenServer : 1;
    BITFIELD bHostTamperedWithMatch : 1;
    class UUIScene* LobbyScene;
    TArray<class AKryllRepulsor*> KryllRepulsorCache;
    class ARemoteSpeaker_Generic* GenericRemoteSpeaker;
    class ABattleStatusMonitor* BattleMonitor;
    FTeamEncouragementData EncouragementData[7];
    class USoundCue* MarcusIsDownCue;
    class USoundCue* DomIsDownCue;

    void execProtectedByRepulsor(FFrame& Stack, RESULT_DECL);
    void execLoadMultiPlayerSettings(FFrame& Stack, RESULT_DECL);
};

class UWarGameSettings : public UObject
{
public:
    FSettingInfo_Int Gore;
    FSettingInfo_Bool LanguageFilter;
    FSettingInfo_Int DisplayDevice;
    FSettingInfo_Bool ClosedCaptioning;
    FSettingInfo_Float Brightness;
    FSettingInfo_Int Splitscreen;
    FSettingInfo_Float MusicVolume;
    FSettingInfo_Float EffectsVolume;
    FSettingInfo_Bool InvertLook;

    void execSaveInvertLook(FFrame& Stack, RESULT_DECL);
};

class AWarGameSP : public AWarGame
{
public:
    class ARemoteSpeaker_COGAnya* Anya;
    BITFIELD bHasHostAcceptedAnInvite : 1;
    class ACoverLink_Stationary* CartCover;
    class AWarPC* CartPC;

    void execResetActorChannel(FFrame& Stack, RESULT_DECL);
};

class AWarGRI : public AGameReplicationInfo
{
public:
    BYTE GameStatus;
    TArray<BYTE> MPTimerNotifcationFlags;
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
    TArray<FString> GameStatusText;
    class AActor* WOP;
    class AHammerOfDawnBeamManagerBase* HODBeamManager;
    INT InitialRevivalTime;
    class APlayerReplicationInfo* FinalKiller;
    FLOAT EndTimeForDeathCountdown;
    class AWarCountdownObj* CountdownObj;
    TArray<class AHeadTrackTarget*> HeadTrackTargetCache;
    INT NextHeadTrackTargetToUpdate;
    FString LastCOGStandingOnTeam;
    FString LastLocustStandingOnTeam;
    INT TheChapterPointToStartAt;
};

class AWarHUD : public AHUD
{
public:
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
    TArray<FScriptDelegate> DebugDrawList;
    FColor FadeColor;
    FLOAT PreviousFadeAlpha;
    FLOAT DesiredFadeAlpha;
    FLOAT FadeAlpha;
    FLOAT FadeAlphaTime;
    FLOAT FadeAlphaDelay;
    FLOAT DesiredFadeAlphaTime;
    FLOAT MaxRednessOfDeathScreen;
    FLOAT LastWeaponInfoTime;
    FString AOrderAttack;
    FString AOrderCeaseFire;
    FString AOrderRegroup;
    TArray<FOrderDisplayInfo> DisplayOrders;
    FAssessSquadData SquadDisplayData;
    TArray<FAllAssessSquadCoord> AssessSquadCoords;
    TArray<FCanvasIcon> SquadBackgrounds;
    FCanvasIcon SquadBackgroundNamePlate;
    TArray<FCanvasIcon> SquadStatusIcons;
    FString ObjectivesCompleteText;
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
    FHitLocatorDatum HitLocatorList[3];
    FActionInfo ActiveAction;
    FActionInfo PreviousAction;
    FLOAT ActionFadeTime;
    FCanvasIcon WeaponInfoFrame;
    TArray<FCanvasIcon> HealthIcons;
    TArray<FLOAT> HealthIconsXOffset;
    class UMaterialInstanceConstant* AssessModeMatInst;
    FLinearColor AssessModeFadeColor;
    FLOAT AssessModeFadeTime;
    class UAudioComponent* TacComLoop;
    FLOAT DeathDataTime;
    FLOAT DeathDataFadeTime;
    TArray<FDeathData> DeathInfo;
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
    TArray<class UUIScene*> HudScenes;
    class UUIScene* OpenedPauseScene;
    class UUIScene* ActiveHudScene;
    class UUIScene* PauseSceneHost;
    class UUIScene* PauseSceneClient;
    class UUIScene* PauseSceneNonHostSplit;
    FActionReloadBarData ARBarData;
    class AWarPC* MacAddressAdmin;
    FString BuildNumber;
    INT MGS_WaterMark_ReferenceID;
    FActionIconAnimData ActionIconAnimInfo;
    class UMaterial* DeadTaccomSplatMaterial;
    class UMaterialInstanceConstant* DeadTaccomSplatMaterialConstant;
    FCanvasIcon ReviveTaccomIcon;
    FCanvasIcon VoiceTaccomIcon;
    FLOAT VoiceTaccomIconPos[2];
    FString CheckpointReachedString;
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
    FString ChapterTitleString;
    FString ActTitleString;
    FString WeaponTakenString;
    FString ServerMessageString;
    FString ServerPauseString;
    class APlayerReplicationInfo* ServerPausedByPRI;
    FString LoadingString;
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
    FScriptDelegate __DebugDraw__Delegate;

    void execRetrieveObjectiveString(FFrame& Stack, RESULT_DECL);
};

class AWarTeamInfo : public ATeamInfo
{
public:
    TArray<class AController*> TeamMembers;
    TArray<FTeamInfoRequest> Requests;
    TArray<class AWarSquadFormation*> Formations;
    FLOAT LastWretchScreamTime;
};

class AWarWeapon : public AWeapon
{
public:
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
    FName WeaponFireAnim;
    FName WeaponReloadAnim;
    FName WeaponReloadAnimFail;
    FName WeaponReloadAnimSuccess;
    FScreenShakeStruct FireCameraShake;
    class UForceFeedbackWaveform* WeaponFireWaveForm;
    FName FireCameraAnimName;
    class UParticleSystem* PS_DefaultImpactEffect;
    class UParticleSystem* PS_NonGoreHitImpactEffect;
    FLOAT ImpactRelevanceDistance;
    INT NumImpactsInFlightAtOnce;
    INT CurrImpactsInFlight;
    class UParticleSystemComponent* PSC_ShellEject;
    class UParticleSystemComponent* PSC_ReloadBarrelSmoke;
    class UCylinderComponent* DebugFireOffset;
    FTWeaponParam PRM_Damage;
    FTWeaponParam PRM_DamageAI;
    FLOAT MagSize;
    FLOAT MaxSpareAmmo;
    FTWeaponParam PRM_Recoil;
    FTWeaponParam PRM_MinAimError;
    FTWeaponParam PRM_MaxAimError;
    FTWeaponParam PRM_Range;
    FTWeaponParam PRM_RateOfFire;
    FAmmoDrawData HUDDrawData;
    FAmmoDrawData HUDDrawDataSuper;
    FVector2D AmmoFromDrop;
    INT AmmoUsedCount;
    INT CriticalAmmoCount;
    INT SpareAmmoCount;
    INT InitialMagazines;
    FLOAT ReloadDuration;
    FLOAT ReloadStartTime;
    FName MuzzleSocketName;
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
    TArray<class UAnimSet*> CustomAnimSets;
    TArray<FName> AimOffsetProfileNames;
    FBodyStance HolsterShoulderLeft;
    FBodyStance HolsterShoulderRight;
    FBodyStance EquipShoulderLeft;
    FBodyStance EquipShoulderRight;
    FBodyStance BS_PawnWeaponReload;
    FBodyStance BS_PawnWeaponReloadSuccess;
    FBodyStance BS_PawnWeaponReloadFail;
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
    FTWeaponParam ActiveReload_SuperSweetSpotDurations;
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
    TArray<FBodyStance> BS_MeleeAttack;
    TArray<FCameraAnimation> MeleeAttackCameraAnims;
    FLOAT MeleeAttackRange;
    FVector MeleeTraceExtent;
    FLOAT MeleeAttackDamageMin;
    FLOAT MeleeAttackDamageMax;
    FScreenShakeStruct MeleeImpactCamShake;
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
};

class AWarPC : public AGamePlayerController
{
public:
    TArray<FPostProcessInfo> PostProcessPresets;
    TArray<FObjectiveInfo> Objectives;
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
    TArray<UBOOL> TutorialsToTrigger;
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
    TArray<class USeqEvt_Input*> InputEvents;
    class AWarPawn* LastFrictionTarget;
    FLOAT LastFrictionTargetTime;
    FLOAT VehicleGasPressedAmount;
    FLOAT VehicleReversePressedAmount;
    class UClass* DefaultPawnClass;
    FLOAT RoadieRunTimer;
    FScreenShakeStruct ShakeTakeDamage;
    FLOAT ShakeTakeDamageScale;
    TArray<FScaleDamageInfo> ScaleDamageList;
    FLOAT MinMeleeAdhesionDotValue;
    class AWarPawn* ForcedAdhesionTarget;
    class AWarCheckpointManager* WCM;
    FCheckpointLoadout CKP_Loadout;
    FCheckpointLoadout DomTempLoadout;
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
    TArray<FTutorialDataConsts> SpawnableTutorialDatas;
    TArray<FTutorialData> TutorialDatas;
    FTutorialData ActiveSceneTutorialData;
    class UUIScene* OpenedUISceneTutorial;
    TArray<class AWarPointOfInterest*> EnabledPointsOfInterest;
    class AWarPointOfInterest* CurrLookedAtPOI;
    FVector2D PointOfInterestLookatInterpSpeedRange;
    class AWarSpectatorPoint* CurrSpectatorPoint;
    FScreenShakeStruct ARSuperSuccessScreenShake;
    FDoorTriggerData DoorTriggerDatum;
    class AActor* ServerViewTarget;
    TArray<FLocalEnemy> LocalEnemies;
    INT NextLocalEnemyToCheckLOS;
    FLOAT DeathCameraEnemyMaxDistance;
    class AWarPawn* BiggestThreatWP;
    FActionInfo ActionLookAt;
    FActionInfo ActionValveTurn;
    class APlayerReplicationInfo* WhoKilledMe;
    FActionInfo ActionLookAtDownedTeammate;
    FActionInfo ActionStandUpFromBeingKnockedDown;
    FActionInfo ActionStayingAlive;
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
    FString MacAddress;
    FString MaskedMacAddress;
    class AWarPawn* LastUnFriendly;
    class AWarHUD* MyWarHud;
    class USeqEvt_Interaction* InteractEvent;
    TArray<class AWarPawn*> DBNOTeammates;
    class UUIScene* CurrFadeInScene;
    FLOAT SceneStartFadeInTime;
    class UUIScene* CurrFadeOutScene;
    FLOAT SceneStartFadeOutTime;
    class UUIScene_Confirmation* ConfirmationScene;
    INT NumExplosiveKills;
    FLOAT ExplosiveKillTimeStamp;
    FRotator ExtraRot;
    class AActor* SearchGoalActor;
    TArray<FMapNameToContextMapping> MapNamesToContextValues;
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
};

class UWarSkelCtrl_Recoil : public USkelControlBase
{
public:
    class AWarPawn* WarPawnOwner;
    FRecoilDef Recoil;
    FVector2D Aim;
    BITFIELD bPlayRecoil : 1;
    BITFIELD bOldPlayRecoil : 1;
    BITFIELD bApplyControl : 1;
};

class UWarLeaderboard_Settings : public USettings
{
public:
};

class UWarLeaderboardWriteBase : public UOnlineStatsWrite
{
public:

    void execUpdateFromPRI(FFrame& Stack, RESULT_DECL);
};

class UWarLeaderboards_DataStore : public UUIDataStore_OnlineStats
{
public:
    class UClass* LeaderboardSettingsClass;
    class USettings* LeaderboardSettings;
    class UUIDataProvider_Settings* SettingsProvider;
};

class AWarPointOfInterest : public AKeypoint
{
public:
    BITFIELD bEnabled : 1;
    BITFIELD bForceLook : 1;
    BITFIELD bForceLookCheckLineOfSight : 1;
    BITFIELD bIsInitialized : 1;
    BITFIELD bDoTraceForFOV : 1;
    BITFIELD bDisableOtherPOIs : 1;
    FString DisplayName;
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
};

class AWarPRI : public APlayerReplicationInfo
{
public:
    BYTE PlayerStatus;
    BYTE EndOfRoundPlayerStatus;
    BYTE TrigConfig;
    BYTE StickConfig;
    BYTE ControllerSensitivityConfig;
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
    FName SquadName;
    class UClass* PawnClass;
    FLOAT ChatFadeValue;
    FLOAT ChatFadeTime;
    FLOAT TaccomChatFadeStart;
    INT PreferredCOGIndex;
    INT PreferredLocustIndex;
};

class AWarScout : public AScout
{
public:
};

class UWarSkelCtrl_CorpserIK : public USkelControlLimb
{
public:
    FLOAT ShoulderLengthStretchAllowance;
    FVector2D InterpDistRange;
};

class UWarSkelCtrl_Trail : public USkelControlBase
{
public:
    INT ChainLength;
    BYTE ChainBoneAxis;
    BITFIELD bInvertChainBoneAxis : 1;
    BITFIELD bLimitStretch : 1;
    BITFIELD bHadValidStrength : 1;
    FLOAT TrailRelaxation;
    FLOAT StretchLimit;
    FLOAT ThisTimstep;
    TArray<FVector> TrailBoneLocations;
};

class UWarSkelCtrl_TurretConstrained : public USkelControlSingleBone
{
public:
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
public:
    BITFIELD bActive : 1;
    BITFIELD bAutoDeActivate : 1;
    TArray<class USeqAct_AIFactory*> Factories;
    TArray<FSpawnerSlot> SpawnSlots;
    class AActor* Killer;
};

class AWarSpawner_EmergenceHole : public AWarSpawner
{
public:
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
    TArray<class UStaticMeshComponent*> RubbleMeshes;
    FName OpenAnimationName;
    FScreenShakeStruct FirstShake;
    FScreenShakeStruct SecondShake;
    TArray<FSoundTrackKey> OpenSounds;
    class UMaterialInstanceConstant* MatInst;
    FInterpCurveFloat RampInterpCurve;
    FLOAT RampStartTime;
    FLOAT RampEndTime;
    class UTexture2D* SourceTexture;
    class UMaterial* SourceMaterial;
    TArray<FTimedParticleStruct> OpenParticles;
    TArray<FTimedParticleStruct> CloseParticles;
    FLOAT CurrentFXTime;
    class UPointLightComponent* ExplosionLight;
    class UPointLightComponent* ImulsionLight;
    BYTE HoleStatus;
    BYTE LastHoleStatus;
    TArray<FTimedDelegate> OpenDelegates;
    TArray<class AWarPawn*> Spawns;
    FLOAT LastReminderTime;
    FScriptDelegate __TemplateDelegate__Delegate;

    void execApplySourceMaterial(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove : public UObject
{
public:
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
    FActionInfo Action;
    FLOAT LastCanDoSpecialMoveTime;
    TArray<FCameraAnimation> SpecialMoveCameraAnims;
    FVector PreciseDestination;
    FLOAT PreciseRotationInterpolationTime;
    FRotator PreciseRotation;
    BYTE ServerChainedMove;

    void execSetFacePreciseRotation(FFrame& Stack, RESULT_DECL);
    void execSetReachPreciseDestination(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove_BaseVariableFall : public UWarSpecialMove
{
public:
    FBodyStance BS_Jump;
    FBodyStance BS_Fall;
    FBodyStance BS_Land;
    BYTE JumpingPhysics;
    BYTE FallingPhysics;
    BYTE MoveType;
    FLOAT PreImpactTime;
};

class UWarSpecialMove_Berzerker_Charge : public UWarSpecialMove
{
public:
    FRotator DesiredChargeRot;
    BITFIELD bInterpolateRotation : 1;
    FLOAT RotationInterpolationTime;
    FBodyStance BS_PlayedStance;
    FBodyStance BS_Idle2ChargeFd;
    FBodyStance BS_Idle2ChargeBd;
    FBodyStance BS_Idle2ChargeLt;
    FBodyStance BS_Idle2ChargeRt;
};

class UWarSpecialMove_Berzerker_Smash : public UWarSpecialMove
{
public:
    FBodyStance BS_Animation;
    FVector RHand_OldLocation;
    FVector LHand_OldLocation;
    BITFIELD bDamageActive : 1;
    BITFIELD bDebugLines : 1;
};

class UWarSpecialMove_SpecialMeleeAttack_Victim : public UWarSpecialMove
{
public:
    FBodyStance BS_HitAnimation;
    FLOAT InBetweenDistance;
    FLOAT TurnTowardSpeed;
    INT LastHealth;
    BITFIELD bPlayedHitAnimation : 1;
};

class UWarSpecialMove_ChainsawVictim : public UWarSpecialMove_SpecialMeleeAttack_Victim
{
public:
};

class UWarSpecialMove_DeathAnim : public UWarSpecialMove
{
public:
};

class UWarSpecialMove_MidLvlJumpOver : public UWarSpecialMove_BaseVariableFall
{
public:
    TArray<FBodyStance> BSList_Jump;
    TArray<FBodyStance> BSList_Fall;
    TArray<FBodyStance> BSList_Land;
    TArray<FBodyStance> BSList_MirroredJump;
    TArray<FBodyStance> BSList_MirroredFall;
    TArray<FBodyStance> BSList_MirroredLand;
    FBodyStance BS_PlayedStance;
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
    FCoverSlot CurrentSlot;
    FCoverSlot RightSlot;
    FCoverSlot LeftSlot;
    INT CurrentSlotIdx;
    INT RightSlotIdx;
    INT LeftSlotIdx;
    FLOAT CurrentSlotPct;
};

class UWarSpecialMove_MantleOverGears : public UWarSpecialMove_MidLvlJumpOver
{
public:
    FLOAT LastRollTime;
    FLOAT SecondsBetweenRolls;
    FLOAT RollChance;
    BITFIELD bForceMantleVariation : 1;
    FLOAT RollCameraOriginZOffset;

    void execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL);
};

class UWarSpecialMove_MantleOverLocust : public UWarSpecialMove_MidLvlJumpOver
{
public:
    BITFIELD bForceMantleVariation : 1;
};

class UWarSpecialMove_PushButton : public UWarSpecialMove
{
public:
    FBodyStance BS_ButtonPush;
    FLOAT ReachTime;
    FLOAT ReachPullBack;
    FLOAT StandPullBack;
};

class UWarSpecialMove_PushObject : public UWarSpecialMove
{
public:
    FBodyStance BS_PushObject;
    FLOAT ContinuePercent;
    BITFIELD bCanCheckForContinueMove : 1;
    BITFIELD bContinueMove : 1;
    FLOAT PushAnimLength;
};

class UWarSpecialMove_RoadieRun : public UWarSpecialMove
{
public:
    FLOAT RunAbortTimer;
    TArray<class UAudioComponent*> LoopingSounds;
};

class UWarSpecialMove_Run2Cover : public UWarSpecialMove
{
public:
    FBodyStance BS_TravelAnimation;
    FBodyStance BS_TravelAnimationMirrored;
    FBodyStance BS_ImpactAnimation;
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
public:
    FBodyStance BS_Std_Start;
    FBodyStance BS_Std_End;
    FBodyStance BS_Mid_Start;
    FBodyStance BS_Mid_End;
    FBodyStance BS_PlayedStance;
    FLOAT EndTurnAnimDist;
    BITFIELD bPlayedEndAnim : 1;
    FCovPosInfo SWATTurnTargetCovInfo;
    FLOAT AnimRateScale;
};

class UWarSpecialMove_Valve : public UWarSpecialMove
{
public:
    FVector OffsetFromWheel;
    FLOAT TurnTowardSpeed;
};

class UWarSpecialMove_ValveGrab : public UWarSpecialMove_Valve
{
public:
    BITFIELD bHasReachedDestination : 1;
};

class AWarSpectatorPoint : public ACameraActor
{
public:
    FString DisplayText;
    INT OrderIndex;
};

class AWarSquadFormation : public AInfo
{
public:
    class AController* Leader;
    FName SquadName;
    TArray<FFormationPosition> Positions;
    TArray<class AWarAI_Drone*> MovingAIList;
    TArray<class AWarAI_Drone*> PendingMovingAIList;

    void execGetSquadLeaderPosition(FFrame& Stack, RESULT_DECL);
};

class UWarTDMGameSearch : public UOnlineGameSearch
{
public:
};

class UWarTDMSearch_DataStore : public UUIDataStore_OnlineGameSearch
{
public:
};

class UWarTDMSettings : public UOnlineGameSettings
{
public:
};

class AWarTurret : public ATurret
{
public:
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
    FName WorstCamLocSocketName;
    FVector ViewRotVel;
    FLOAT ViewRotInterpSpeed;
};

class UWarUIInteraction : public UUIInteraction
{
public:
    INT BlockUIInputSemaphore;
    INT bAlreadyAcceptedInput[4];
};

class AWarVehicleBase : public ASVehicle
{
public:
};

class AWarVehicle : public AWarVehicleBase
{
public:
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
    TArray<class USoundCue*> HornSounds;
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
    FString VehiclePositionString;
    FString VehicleNameString;
    FLOAT TeamBeaconMaxDist;
    FLOAT TeamBeaconPlayerInfoMaxDist;
    FLOAT WaterDamage;
    FLOAT AccumulatedWaterDamage;
    class UClass* VehicleDrowningDamType;
    FRotator WeaponRotation;
    TArray<FVehicleSeat> Seats;
    TArray<FVehicleEffect> VehicleEffects;
    TArray<FVehicleAnim> VehicleAnims;
    TArray<FFDamageMorphTargets> DamageMorphTargets;
    INT OldVehicleHealth;
    class UMaterialInstanceConstant* DamageMaterialInstance;
    FLOAT UpsideDownDamage;
    class UClass* ExplosionDamageType;
    FScreenShakeStruct ProximityShake;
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
    TArray<class UMaterialInstanceConstant*> BurnOutMaterialInstances;
    FLOAT BurnOutTime;
    FLOAT RagdollLifespan;
    FLOAT ExplosionDamage;
    FLOAT ExplosionRadius;
    FLOAT ExplosionMomentum;
    FLOAT RemainingBurn;
    FName BurnTimeParameterName;
    FName BurnValueParameterName;
    class UAudioComponent* ScrapeSound;
    FVector TeamBeaconOffset;
    FLOAT SpawnRadius;
    FName DrivingAnim;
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
    TArray<FTimePosition> OldPositions;
    FLOAT CameraLag;
    FVector CameraOffset;
    FActionInfo InteractAction;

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
public:
    FInterpCurveFloat TorqueVSpeedCurve;
    FInterpCurveFloat EngineRPMCurve;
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
public:
    INT SeatIndex;
    class AWarVehicle* MyVehicle;
    TArray<FName> FireTriggerTags;
    TArray<FName> AltFireTriggerTags;
    class USoundCue* BulletWhip;
    FColor GoodAimColor;
    FColor BadAimColor;
    FLOAT AimTraceRange;
};

class AWarWallPathNode : public APathNode
{
public:
    FLOAT MaxJumpDist;
};

class AWarWeaponPawn : public AWarVehicleBase
{
public:
    class AWarVehicleWeapon* MyVehicleWeapon;
    class AWarVehicle* MyVehicle;
    INT MySeatIndex;
};

class AWarWeaponPickupFactory : public AWarPickupFactory
{
public:
    class UMaterialInstanceConstant* MIC_WeaponSkin;
    class UClass* WeaponPickupClass;
    BITFIELD bWeaponStay : 1;
    FActionInfo CantPickupAction;
};
