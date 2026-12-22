// script structs and native classes of Engine. written by tools/gen_classes.py, do not edit.
#pragma once

#include "CoreClasses.h"

class AAIController;
class AActor;
class AAmbientSound;
class AAmbientSoundNonLoop;
class AAmbientSoundSimple;
class AAutoLadder;
class ABlockingVolume;
class ABrush;
class ACamera;
class ACameraActor;
class ACarriedObject;
class AClipMarker;
class AController;
class ACoverGroup;
class ACoverLink;
class ACoverNode;
class ACoverSlotMarker;
class ADecalActor;
class ADefaultPhysicsVolume;
class ADirectionalLight;
class ADirectionalLightToggleable;
class ADoorMarker;
class ADroppedPickup;
class ADynamicAnchor;
class ADynamicBlockingVolume;
class ADynamicSMActor;
class ADynamicTriggerVolume;
class AEmitter;
class AFileLog;
class AFileWriter;
class AGameInfo;
class AGameReplicationInfo;
class AGravityVolume;
class AHUD;
class AInfo;
class AInternetInfo;
class AInterpActor;
class AInventory;
class AInventoryManager;
class AKActor;
class AKActorSpawnable;
class AKAsset;
class AKeypoint;
class ALadder;
class ALadderVolume;
class ALevelStreamingVolume;
class ALiftCenter;
class ALiftExit;
class ALight;
class ALightVolume;
class AMaterialInstanceActor;
class AMatineeActor;
class AMutator;
class ANavigationPoint;
class ANote;
class AObjective;
class APathNode;
class APawn;
class APhysicsVolume;
class APickupFactory;
class APlayerController;
class APlayerReplicationInfo;
class APlayerStart;
class APointLight;
class APointLightMovable;
class APointLightToggleable;
class APolyMarker;
class APortalMarker;
class APortalTeleporter;
class APostProcessVolume;
class APotentialClimbWatcher;
class APrefabInstance;
class AProjectile;
class ARB_ConstraintActor;
class ARB_LineImpulseActor;
class ARB_RadialForceActor;
class ARB_RadialImpulseActor;
class ARB_Thruster;
class AReplicationInfo;
class AReverbVolume;
class ARoute;
class ASVehicle;
class ASavedMove;
class ASceneCapture2DActor;
class ASceneCaptureActor;
class ASceneCaptureCubeMapActor;
class ASceneCapturePortalActor;
class ASceneCaptureReflectActor;
class AScout;
class ASkeletalMeshActor;
class ASkeletalMeshActorMAT;
class ASpotLight;
class ASpotLightMovable;
class ASpotLightToggleable;
class AStaticMeshActor;
class ATeamInfo;
class ATeleporter;
class ATerrain;
class ATrigger;
class ATriggerVolume;
class AVehicle;
class AVolume;
class AVolumePathNode;
class AWeapon;
class AWorldInfo;
class AZoneInfo;
class UActorComponent;
class UActorFactory;
class UActorFactoryAI;
class UActorFactoryAmbientSound;
class UActorFactoryAmbientSoundSimple;
class UActorFactoryArchetype;
class UActorFactoryCoverLink;
class UActorFactoryDecal;
class UActorFactoryDynamicSM;
class UActorFactoryEmitter;
class UActorFactoryLight;
class UActorFactoryMover;
class UActorFactoryPathNode;
class UActorFactoryPhysicsAsset;
class UActorFactoryPlayerStart;
class UActorFactoryRigidBody;
class UActorFactorySkeletalMesh;
class UActorFactoryStaticMesh;
class UActorFactoryTrigger;
class UActorFactoryVehicle;
class UAdvancedReachSpec;
class UAnimNode;
class UAnimNodeAimOffset;
class UAnimNodeBlend;
class UAnimNodeBlendBase;
class UAnimNodeBlendByAim;
class UAnimNodeBlendByBase;
class UAnimNodeBlendByPhysics;
class UAnimNodeBlendByPosture;
class UAnimNodeBlendBySpeed;
class UAnimNodeBlendDirectional;
class UAnimNodeBlendList;
class UAnimNodeBlendMultiBone;
class UAnimNodeBlendPerBone;
class UAnimNodeCrossfader;
class UAnimNodeMirror;
class UAnimNodePlayCustomAnim;
class UAnimNodeRandom;
class UAnimNodeScalePlayRate;
class UAnimNodeScaleRateBySpeed;
class UAnimNodeSequence;
class UAnimNodeSequenceBlendBase;
class UAnimNodeSlot;
class UAnimNodeSynch;
class UAnimNotify;
class UAnimNotify_Footstep;
class UAnimNotify_Script;
class UAnimNotify_Scripted;
class UAnimNotify_Sound;
class UAnimSequence;
class UAnimSet;
class UAnimTree;
class UAnimationCompressionAlgorithm;
class UAnimationCompressionAlgorithm_BitwiseCompressOnly;
class UAnimationCompressionAlgorithm_RemoveEverySecondKey;
class UAnimationCompressionAlgorithm_RemoveTrivialKeys;
class UAnimationCompressionAlgorithm_RevertToRaw;
class UArrowComponent;
class UAudioComponent;
class UAudioDevice;
class UBloomEffect;
class UBookMark;
class UBrushComponent;
class UCameraConeComponent;
class UCameraMode;
class UCameraModifier;
class UCanvas;
class UCeilingReachSpec;
class UCheatManager;
class UClass;
class UClient;
class UCodecMovie;
class UCodecMovieFallback;
class UConsole;
class UConsoleEntry;
class UCoverGroupRenderingComponent;
class UCoverMeshComponent;
class UCoverRenderingComponent;
class UCoverSlipReachSpec;
class UCurrentGameDataStore;
class UCurrentWeaponDataProvider;
class UCurveEdPresetCurve;
class UCylinderComponent;
class UDOFAndBloomEffect;
class UDOFEffect;
class UDamageType;
class UDataStoreClient;
class UDebugManager;
class UDecalComponent;
class UDecalLifetime;
class UDecalLifetimeAge;
class UDecalLifetimeData;
class UDecalLifetimeDataAge;
class UDecalManager;
class UDecalMaterial;
class UDirectionalLightComponent;
class UDistributionFloat;
class UDistributionFloatConstant;
class UDistributionFloatConstantCurve;
class UDistributionFloatParameterBase;
class UDistributionFloatParticleParameter;
class UDistributionFloatSoundParameter;
class UDistributionFloatUniform;
class UDistributionFloatUniformCurve;
class UDistributionVector;
class UDistributionVectorConstant;
class UDistributionVectorConstantCurve;
class UDistributionVectorParameterBase;
class UDistributionVectorParticleParameter;
class UDistributionVectorUniform;
class UDistributionVectorUniformCurve;
class UDrawConeComponent;
class UDrawFrustumComponent;
class UDrawLightConeComponent;
class UDrawLightRadiusComponent;
class UDrawQuadComponent;
class UDrawSoundRadiusComponent;
class UDrawSphereComponent;
class UDynamicLightEnvironmentComponent;
class UEdCoordSystem;
class UEdLayer;
class UEngine;
class UFaceFXAnimSet;
class UFaceFXAsset;
class UFloorToCeilingReachSpec;
class UFont;
class UForceFeedbackManager;
class UForceFeedbackWaveform;
class UForcedReachSpec;
class UGameEngine;
class UGameInfoDataProvider;
class UGameUISceneClient;
class UGameViewportClient;
class UHeightFogComponent;
class UInput;
class UInteraction;
class UInterpCurveEdSetup;
class UInterpData;
class UInterpGroup;
class UInterpGroupDirector;
class UInterpGroupInst;
class UInterpGroupInstDirector;
class UInterpTrack;
class UInterpTrackAnimControl;
class UInterpTrackBlurAlpha;
class UInterpTrackColorScale;
class UInterpTrackDirector;
class UInterpTrackEvent;
class UInterpTrackFaceFX;
class UInterpTrackFade;
class UInterpTrackFloatBase;
class UInterpTrackFloatMaterialParam;
class UInterpTrackFloatParticleParam;
class UInterpTrackFloatProp;
class UInterpTrackInst;
class UInterpTrackInstAnimControl;
class UInterpTrackInstColorScale;
class UInterpTrackInstDirector;
class UInterpTrackInstEvent;
class UInterpTrackInstFaceFX;
class UInterpTrackInstFade;
class UInterpTrackInstFloatMaterialParam;
class UInterpTrackInstFloatParticleParam;
class UInterpTrackInstFloatProp;
class UInterpTrackInstMove;
class UInterpTrackInstSlomo;
class UInterpTrackInstSound;
class UInterpTrackInstVectorMaterialParam;
class UInterpTrackInstVectorProp;
class UInterpTrackMove;
class UInterpTrackSlomo;
class UInterpTrackSound;
class UInterpTrackVectorBase;
class UInterpTrackVectorMaterialParam;
class UInterpTrackVectorProp;
class UInventoryDataProvider;
class UKMeshProps;
class UKillZDamageType;
class ULadderReachSpec;
class ULevel;
class ULevelStreaming;
class ULevelStreamingDistance;
class ULevelStreamingKismet;
class ULevelStreamingPersistent;
class ULevelSummary;
class ULightComponent;
class ULightEnvironmentComponent;
class ULightFunction;
class ULineBatchComponent;
class ULocalPlayer;
class UMantleReachSpec;
class UMaterial;
class UMaterialEffect;
class UMaterialExpression;
class UMaterialExpressionAbs;
class UMaterialExpressionAdd;
class UMaterialExpressionAppendVector;
class UMaterialExpressionBumpOffset;
class UMaterialExpressionCameraVector;
class UMaterialExpressionCeil;
class UMaterialExpressionClamp;
class UMaterialExpressionComment;
class UMaterialExpressionComponentMask;
class UMaterialExpressionCompound;
class UMaterialExpressionConstant;
class UMaterialExpressionConstant2Vector;
class UMaterialExpressionConstant3Vector;
class UMaterialExpressionConstant4Vector;
class UMaterialExpressionCosine;
class UMaterialExpressionCrossProduct;
class UMaterialExpressionDepthBiasBlend;
class UMaterialExpressionDepthBiasedAlpha;
class UMaterialExpressionDepthBiasedBlend;
class UMaterialExpressionDesaturation;
class UMaterialExpressionDestColor;
class UMaterialExpressionDestDepth;
class UMaterialExpressionDivide;
class UMaterialExpressionDotProduct;
class UMaterialExpressionFlipBookSample;
class UMaterialExpressionFloor;
class UMaterialExpressionFrac;
class UMaterialExpressionFresnel;
class UMaterialExpressionIf;
class UMaterialExpressionLightVector;
class UMaterialExpressionLinearInterpolate;
class UMaterialExpressionMeshEmitterVertexColor;
class UMaterialExpressionMeshSubUV;
class UMaterialExpressionMultiply;
class UMaterialExpressionNormalize;
class UMaterialExpressionOneMinus;
class UMaterialExpressionPanner;
class UMaterialExpressionParticleSubUV;
class UMaterialExpressionPixelDepth;
class UMaterialExpressionPower;
class UMaterialExpressionReflectionVector;
class UMaterialExpressionRotator;
class UMaterialExpressionScalarParameter;
class UMaterialExpressionSceneDepth;
class UMaterialExpressionSceneTexture;
class UMaterialExpressionScreenPosition;
class UMaterialExpressionSine;
class UMaterialExpressionSquareRoot;
class UMaterialExpressionSubtract;
class UMaterialExpressionTextureCoordinate;
class UMaterialExpressionTextureSample;
class UMaterialExpressionTextureSampleParameter;
class UMaterialExpressionTextureSampleParameter2D;
class UMaterialExpressionTextureSampleParameterCube;
class UMaterialExpressionTextureSampleParameterMovie;
class UMaterialExpressionTime;
class UMaterialExpressionTransform;
class UMaterialExpressionVectorParameter;
class UMaterialExpressionVertexColor;
class UMaterialInstance;
class UMaterialInstanceConstant;
class UMeshComponent;
class UMeshComponentFactory;
class UModel;
class UModelComponent;
class UMorphNodeBase;
class UMorphNodePose;
class UMorphNodeWeight;
class UMorphNodeWeightBase;
class UMorphTarget;
class UMorphTargetSet;
class UMorphWeightSequence;
class UMotionBlurEffect;
class UMultiFont;
class UMusicTrackDataStructures;
class UObject;
class UObjectReferencer;
class UOnlineGameSearch;
class UOnlineGameSettings;
class UOnlineProfileSettings;
class UOnlineStats;
class UOnlineStatsRead;
class UOnlineStatsWrite;
class UOnlineSubsystem;
class UParticleBeam2EmitterInstance;
class UParticleBeamEmitterInstance;
class UParticleDataManager;
class UParticleEmitter;
class UParticleEmitterInstance;
class UParticleLODLevel;
class UParticleMeshEmitter;
class UParticleMeshEmitterInstance;
class UParticleModule;
class UParticleModuleAcceleration;
class UParticleModuleAccelerationBase;
class UParticleModuleAccelerationOverLifetime;
class UParticleModuleAttractorBase;
class UParticleModuleAttractorLine;
class UParticleModuleAttractorParticle;
class UParticleModuleAttractorPoint;
class UParticleModuleBeamBase;
class UParticleModuleBeamNoise;
class UParticleModuleBeamSource;
class UParticleModuleBeamTarget;
class UParticleModuleCollision;
class UParticleModuleCollisionBase;
class UParticleModuleColor;
class UParticleModuleColorBase;
class UParticleModuleColorByParameter;
class UParticleModuleColorOverLife;
class UParticleModuleColorScaleOverLife;
class UParticleModuleLifetime;
class UParticleModuleLifetimeBase;
class UParticleModuleLocation;
class UParticleModuleLocationBase;
class UParticleModuleLocationDirect;
class UParticleModuleLocationEmitter;
class UParticleModuleLocationEmitterDirect;
class UParticleModuleLocationPrimitiveBase;
class UParticleModuleLocationPrimitiveCylinder;
class UParticleModuleLocationPrimitiveSphere;
class UParticleModuleMeshRotation;
class UParticleModuleMeshRotationRate;
class UParticleModuleOrientationAxisLock;
class UParticleModuleOrientationBase;
class UParticleModuleRequired;
class UParticleModuleRotation;
class UParticleModuleRotationBase;
class UParticleModuleRotationOverLifetime;
class UParticleModuleRotationRate;
class UParticleModuleRotationRateBase;
class UParticleModuleRotationRateMultiplyLife;
class UParticleModuleSize;
class UParticleModuleSizeBase;
class UParticleModuleSizeMultiplyLife;
class UParticleModuleSizeMultiplyVelocity;
class UParticleModuleSizeScale;
class UParticleModuleSubUV;
class UParticleModuleSubUVBase;
class UParticleModuleSubUVDirect;
class UParticleModuleSubUVSelect;
class UParticleModuleTrailBase;
class UParticleModuleTrailSource;
class UParticleModuleTrailSpawn;
class UParticleModuleTrailTaper;
class UParticleModuleTypeDataBase;
class UParticleModuleTypeDataBeam;
class UParticleModuleTypeDataBeam2;
class UParticleModuleTypeDataMesh;
class UParticleModuleTypeDataNxFluid;
class UParticleModuleTypeDataSubUV;
class UParticleModuleTypeDataTrail;
class UParticleModuleTypeDataTrail2;
class UParticleModuleUberBase;
class UParticleModuleUberLTISIVCL;
class UParticleModuleUberLTISIVCLIL;
class UParticleModuleUberLTISIVCLILIRSSBLIRR;
class UParticleModuleUberRainDrops;
class UParticleModuleUberRainImpacts;
class UParticleModuleUberRainSplashA;
class UParticleModuleUberRainSplashB;
class UParticleModuleVelocity;
class UParticleModuleVelocityBase;
class UParticleModuleVelocityInheritParent;
class UParticleModuleVelocityOverLifetime;
class UParticleSpriteEmitter;
class UParticleSpriteEmitterInstance;
class UParticleSpriteNxFluidEmitterInstance;
class UParticleSpriteSubUVEmitter;
class UParticleSpriteSubUVEmitterInstance;
class UParticleSystem;
class UParticleSystemComponent;
class UParticleTrail2EmitterInstance;
class UParticleTrailEmitterInstance;
class UPathRenderingComponent;
class UPendingLevel;
class UPhysicalMaterial;
class UPhysicalMaterialPropertyBase;
class UPhysicsAsset;
class UPhysicsAssetInstance;
class UPickupDataProvider;
class UPlayer;
class UPlayerDataProvider;
class UPlayerInput;
class UPlayerOwnerDataProvider;
class UPlayerOwnerDataStore;
class UPlayerSettingsProvider;
class UPointLightComponent;
class UPostProcessChain;
class UPostProcessEffect;
class UPowerupDataProvider;
class UPrefab;
class UPrimitiveComponent;
class UPrimitiveComponentFactory;
class UProperty;
class UProscribedReachSpec;
class URB_BSJointSetup;
class URB_BodyInstance;
class URB_BodySetup;
class URB_ConstraintDrawComponent;
class URB_ConstraintInstance;
class URB_ConstraintSetup;
class URB_DistanceJointSetup;
class URB_Handle;
class URB_HingeSetup;
class URB_PrismaticSetup;
class URB_PulleyJointSetup;
class URB_RadialImpulseComponent;
class URB_SkelJointSetup;
class URB_Spring;
class URB_StayUprightSetup;
class UReachSpec;
class URouteRenderingComponent;
class USVehicleSimBase;
class USVehicleSimCar;
class USVehicleSimCarTransmission;
class USVehicleSimTank;
class USVehicleWheel;
class USaveGameSummary;
class UScene;
class USceneCapture2DComponent;
class USceneCaptureComponent;
class USceneCaptureCubeMapComponent;
class USceneCaptureParaboloidComponent;
class USceneCapturePortalComponent;
class USceneCaptureReflectComponent;
class USceneDataStore;
class USeqAct_AIMoveToActor;
class USeqAct_ActivateRemoteEvent;
class USeqAct_ActorFactory;
class USeqAct_ActorFactoryEx;
class USeqAct_ApplySoundNode;
class USeqAct_AttachToEvent;
class USeqAct_CameraLookAt;
class USeqAct_CauseDamage;
class USeqAct_CommitMapChange;
class USeqAct_CrossFadeMusicTracks;
class USeqAct_Delay;
class USeqAct_DelaySwitch;
class USeqAct_FinishSequence;
class USeqAct_ForceGarbageCollection;
class USeqAct_ForceMaterialMipsResident;
class USeqAct_Gate;
class USeqAct_GetDistance;
class USeqAct_GetProperty;
class USeqAct_GetVelocity;
class USeqAct_Interp;
class USeqAct_IsAffectedByLightingChannel;
class USeqAct_IsInObjectList;
class USeqAct_Latent;
class USeqAct_LevelStreaming;
class USeqAct_LevelStreamingBase;
class USeqAct_LevelVisibility;
class USeqAct_Log;
class USeqAct_ModifyObjectList;
class USeqAct_MoveToActor;
class USeqAct_MultiLevelStreaming;
class USeqAct_Nuke;
class USeqAct_PlayFaceFXAnim;
class USeqAct_PlaySound;
class USeqAct_Possess;
class USeqAct_PrepareMapChange;
class USeqAct_RandomSwitch;
class USeqAct_RangeSwitch;
class USeqAct_SetBlockRigidBody;
class USeqAct_SetBool;
class USeqAct_SetCameraTarget;
class USeqAct_SetDOFParams;
class USeqAct_SetFloat;
class USeqAct_SetInt;
class USeqAct_SetMatInstScalarParam;
class USeqAct_SetMatInstTexParam;
class USeqAct_SetMatInstVectorParam;
class USeqAct_SetMaterial;
class USeqAct_SetMotionBlurParams;
class USeqAct_SetMusicTrack;
class USeqAct_SetObject;
class USeqAct_SetPhysics;
class USeqAct_SetRigidBodyIgnoreVehicles;
class USeqAct_SetSequenceVariable;
class USeqAct_SetString;
class USeqAct_Switch;
class USeqAct_Timer;
class USeqAct_Toggle;
class USeqAct_ToggleDynamicChannel;
class USeqAct_Trace;
class USeqAct_WaitForLevelsVisible;
class USeqCond_CompareBool;
class USeqCond_CompareFloat;
class USeqCond_CompareInt;
class USeqCond_CompareObject;
class USeqCond_GetServerType;
class USeqCond_Increment;
class USeqCond_IncrementFloat;
class USeqCond_IsInCombat;
class USeqCond_IsLoggedIn;
class USeqCond_IsSameTeam;
class USeqCond_SwitchClass;
class USeqEvent_AISeeEnemy;
class USeqEvent_ConstraintBroken;
class USeqEvent_Destroyed;
class USeqEvent_GetInventory;
class USeqEvent_LevelBeginning;
class USeqEvent_LevelLoaded;
class USeqEvent_LevelStartup;
class USeqEvent_Mover;
class USeqEvent_ProjectileLanded;
class USeqEvent_RemoteEvent;
class USeqEvent_RigidBodyCollision;
class USeqEvent_SeeDeath;
class USeqEvent_SequenceActivated;
class USeqEvent_Touch;
class USeqEvent_Used;
class USeqVar_Bool;
class USeqVar_External;
class USeqVar_Float;
class USeqVar_Int;
class USeqVar_MusicTrack;
class USeqVar_MusicTrackBank;
class USeqVar_Named;
class USeqVar_Object;
class USeqVar_ObjectList;
class USeqVar_ObjectVolume;
class USeqVar_Player;
class USeqVar_RandomFloat;
class USeqVar_RandomInt;
class USeqVar_String;
class USeqVar_UIRange;
class USeqVar_Union;
class USeqVar_Vector;
class USequence;
class USequenceAction;
class USequenceCondition;
class USequenceEvent;
class USequenceFrame;
class USequenceObject;
class USequenceOp;
class USequenceVariable;
class USessionSettingsProvider;
class USettings;
class UShadowMap2D;
class UShadowMapTexture2D;
class USkelControlBase;
class USkelControlFootPlacement;
class USkelControlLimb;
class USkelControlLookAt;
class USkelControlSingleBone;
class USkelControlSpline;
class USkelControlWheel;
class USkeletalMesh;
class USkeletalMeshComponent;
class USkeletalMeshSocket;
class USkyLightComponent;
class USoundCue;
class USoundNode;
class USoundNodeAmbient;
class USoundNodeAmbientNonLoop;
class USoundNodeAttenuation;
class USoundNodeConcatenator;
class USoundNodeDelay;
class USoundNodeDistanceCrossFade;
class USoundNodeLooping;
class USoundNodeMature;
class USoundNodeMixer;
class USoundNodeModulator;
class USoundNodeModulatorContinuous;
class USoundNodeOscillator;
class USoundNodeRandom;
class USoundNodeWave;
class USoundNodeWaveParam;
class USpotLightComponent;
class USpriteComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UStaticMeshComponentFactory;
class USurface;
class USwatTurnReachSpec;
class UTeamDataProvider;
class UTeleportReachSpec;
class UTerrainComponent;
class UTerrainLayerSetup;
class UTerrainMaterial;
class UTerrainWeightMapTexture;
class UTexture;
class UTexture2D;
class UTextureCube;
class UTextureFlipBook;
class UTextureMovie;
class UTextureRenderTarget;
class UTextureRenderTarget2D;
class UTextureRenderTargetCube;
class UUIAction;
class UUIAction_ActivateLevelEvent;
class UUIAction_ActivateState;
class UUIAction_AddDataField;
class UUIAction_ChangeState;
class UUIAction_CloseScene;
class UUIAction_CreateOnlineGame;
class UUIAction_DataStore;
class UUIAction_DataStoreField;
class UUIAction_DeactivateState;
class UUIAction_FindOnlineGames;
class UUIAction_GetCellValue;
class UUIAction_GetDatafieldValue;
class UUIAction_GetLastFocused;
class UUIAction_GetListIndex;
class UUIAction_GetListItemCount;
class UUIAction_GetLoggedInPlayerCount;
class UUIAction_GetNATType;
class UUIAction_GetPrivilegeLevel;
class UUIAction_GetValue;
class UUIAction_JoinOnlineGame;
class UUIAction_MoveListItem;
class UUIAction_OpenScene;
class UUIAction_PlayUISoundCue;
class UUIAction_PublishValue;
class UUIAction_RefreshBindingValue;
class UUIAction_RefreshStats;
class UUIAction_SaveProfileSettings;
class UUIAction_Scene;
class UUIAction_SetDatafieldValue;
class UUIAction_SetFocus;
class UUIAction_ShowDeviceSelectionUI;
class UUIAction_ShowGamercardForServerHost;
class UUIAction_ShowKeyboardUI;
class UUIAction_ShowLoginUI;
class UUIArchetypeWrapper;
class UUIButton;
class UUICheckbox;
class UUIComp_AutoAlignment;
class UUIComp_DrawImage;
class UUIComp_DrawString;
class UUIComp_DrawStringEditbox;
class UUIComp_DrawStringSlider;
class UUIComp_Event;
class UUIComp_ListComponentBase;
class UUIComp_ListElementSorter;
class UUIComp_ListPresenter;
class UUIComp_ListPresenterCascade;
class UUIComp_ListPresenterTree;
class UUIComponent;
class UUIConfigFileProvider;
class UUIConfigProvider;
class UUIConfigSectionProvider;
class UUIContainer;
class UUICustomSkin;
class UUIDataProvider;
class UUIDataProvider_OnlineClanMates;
class UUIDataProvider_OnlineFriends;
class UUIDataProvider_OnlinePlayerDataBase;
class UUIDataProvider_OnlinePlayers;
class UUIDataProvider_OnlineProfileSettings;
class UUIDataProvider_OnlineProfileSettingsArray;
class UUIDataProvider_Settings;
class UUIDataProvider_SettingsArray;
class UUIDataStore;
class UUIDataStorePublisher;
class UUIDataStoreSubscriber;
class UUIDataStore_Fonts;
class UUIDataStore_GameResource;
class UUIDataStore_GameState;
class UUIDataStore_Gamma;
class UUIDataStore_Images;
class UUIDataStore_OnlineGameSearch;
class UUIDataStore_OnlineGameSettings;
class UUIDataStore_OnlinePlayerData;
class UUIDataStore_OnlineStats;
class UUIDataStore_PlayerSettings;
class UUIDataStore_Remote;
class UUIDataStore_SessionSettings;
class UUIDataStore_Settings;
class UUIDataStore_Strings;
class UUIDynamicDataProvider;
class UUIDynamicFieldProvider;
class UUIEditBox;
class UUIEditboxString;
class UUIEvent;
class UUIEventContainer;
class UUIEvent_CheckValueChanged;
class UUIEvent_ListIndexChanged;
class UUIEvent_MetaObject;
class UUIEvent_OnClick;
class UUIEvent_OnEnterState;
class UUIEvent_OnLeaveState;
class UUIEvent_ProcessInput;
class UUIEvent_ProgressBarValueChanged;
class UUIEvent_Scene;
class UUIEvent_SliderValueChanged;
class UUIEvent_State;
class UUIEvent_SubmitData;
class UUIEvent_SubmitListData;
class UUIEvent_SubmitTextData;
class UUIEvent_TextValueChanged;
class UUIEvent_ValueChanged;
class UUIImage;
class UUIInputConfiguration;
class UUIInteraction;
class UUILabel;
class UUILabelButton;
class UUILayerBase;
class UUIList;
class UUIListElementCellProvider;
class UUIListElementProvider;
class UUIListString;
class UUINumericEditBox;
class UUINumericEditBoxButton;
class UUIObject;
class UUIPanel;
class UUIProgressBar;
class UUIPropertyDataProvider;
class UUIResourceDataProvider;
class UUIRoot;
class UUISafeRegionPanel;
class UUIScene;
class UUISceneClient;
class UUIScreenObject;
class UUIScrollFrame;
class UUIScrollbar;
class UUISequence;
class UUISettingsProvider;
class UUISkin;
class UUISlider;
class UUIState;
class UUIStateSequence;
class UUIState_Active;
class UUIState_Disabled;
class UUIState_Enabled;
class UUIState_Focused;
class UUIState_Pressed;
class UUIString;
class UUIStringRenderer;
class UUIStyle;
class UUIStyleResolver;
class UUIStyle_Combo;
class UUIStyle_Data;
class UUIStyle_Image;
class UUIStyle_Text;
class UUITexture;
class UUIToggleButton;
class UUberPostProcessEffect;
class UWallTransReachSpec;
class UWeaponDataProvider;
class UWindDirectionalSourceComponent;
class UWindPointSourceComponent;

struct FTimerData
{
    BITFIELD bLoop : 1;
    FName FuncName;
    FLOAT Rate;
    FLOAT Count;
    class UObject* TimerObj;
};

struct FTraceHitInfo
{
    class UMaterial* Material;
    class UPhysicalMaterial* PhysMaterial;
    INT Item;
    FName BoneName;
    class UPrimitiveComponent* HitComponent;
};

struct FImpactInfo
{
    class AActor* HitActor;
    FVector HitLocation;
    FVector HitNormal;
    FVector RayDir;
    FTraceHitInfo HitInfo;
};

struct FAnimSlotInfo
{
    FName SlotName;
    TArray<FLOAT> ChannelWeights;
};

struct FAnimSlotDesc
{
    FName SlotName;
    INT NumChannels;
};

struct FRigidBodyState
{
    FVector Position;
    FQuat Quaternion;
    FVector LinVel;
    FVector AngVel;
    INT bNewData;
};

struct FRigidBodyContactInfo
{
    FVector ContactPosition;
    FVector ContactNormal;
    FVector ContactVelocity[2];
    class UPhysicalMaterial* PhysMaterial[2];
};

struct FReplicatedHitImpulse
{
    FVector AppliedImpulse;
    FVector HitLocation;
    FName BoneName;
    BYTE ImpulseCount;
    BITFIELD bRadialImpulse : 1;
};

struct FNavReference
{
    class ANavigationPoint* Nav;
    FGuid Guid;
};

struct FBoneAtom
{
    FQuat Rotation;
    FVector Translation;
    FLOAT Scale;
};

struct FLightingChannelContainer
{
    BITFIELD bInitialized : 1;
    BITFIELD BSP : 1;
    BITFIELD Static : 1;
    BITFIELD Dynamic : 1;
    BITFIELD CompositeDynamic : 1;
    BITFIELD Skybox : 1;
    BITFIELD Unnamed_1 : 1;
    BITFIELD Unnamed_2 : 1;
    BITFIELD Unnamed_3 : 1;
    BITFIELD Unnamed_4 : 1;
    BITFIELD Unnamed_5 : 1;
    BITFIELD Unnamed_6 : 1;
    BITFIELD Cinematic_1 : 1;
    BITFIELD Cinematic_2 : 1;
    BITFIELD Cinematic_3 : 1;
    BITFIELD Cinematic_4 : 1;
    BITFIELD Cinematic_5 : 1;
    BITFIELD Cinematic_6 : 1;
    BITFIELD Gameplay_1 : 1;
    BITFIELD Gameplay_2 : 1;
    BITFIELD Gameplay_3 : 1;
    BITFIELD Gameplay_4 : 1;
};

struct FTexture2DMipMap
{
    FUntypedBulkData_Mirror Data;
    INT SizeX;
    INT SizeY;
};

struct FTextureLinkedListMirror
{
    void* Element;
    void* Next;
    void* PrevLink;
};

struct FKeyValuePair
{
    FString Key;
    FString Value;
};

struct FPlayerResponseLine
{
    INT PlayerNum;
    INT PlayerID;
    FString PlayerName;
    INT Ping;
    INT Score;
    INT StatsID;
    TArray<FKeyValuePair> PlayerInfo;
};

struct FServerResponseLine
{
    INT ServerID;
    FString IP;
    INT Port;
    INT QueryPort;
    FString ServerName;
    FString MapName;
    FString GameType;
    INT CurrentPlayers;
    INT MaxPlayers;
    INT Ping;
    TArray<FKeyValuePair> ServerInfo;
    TArray<FPlayerResponseLine> PlayerInfo;
};

struct FClientAdjustment
{
    FLOAT TimeStamp;
    FName NewState;
    BYTE newPhysics;
    FVector NewLoc;
    FVector NewVel;
    class AActor* NewBase;
    FVector NewFloor;
    BYTE bAckGoodMove;
};

struct FUniqueNetId
{
    BYTE Uid[8];
};

struct FInputEntry
{
    BYTE Type;
    FLOAT Value;
    FLOAT TimeDelta;
    BYTE Action;
};

struct FInputMatchRequest
{
    TArray<FInputEntry> Inputs;
    class AActor* MatchActor;
    FName MatchFuncName;
    FName FailedFuncName;
    FName RequestName;
    INT MatchIdx;
    FLOAT LastMatchTime;
};

struct FMusicTrackParamStruct
{
    FLOAT FadeInTime;
    FLOAT FadeInVolumeLevel;
    FLOAT DelayBetweenOldAndNewTrack;
    FLOAT FadeOutTime;
    FLOAT FadeOutVolumeLevel;
};

struct FMusicTrackStruct
{
    FMusicTrackParamStruct Params;
    FName TrackType;
    class USoundCue* TheSoundCue;
};

struct FAudioComponentParam
{
    FName ParamName;
    FLOAT FloatParam;
    class USoundNodeWave* WaveParam;
};

struct FSoundNodeEditorData
{
    INT NodePosX;
    INT NodePosY;
};

struct FAmbientSoundSlot
{
    class USoundNodeWave* Wave;
    FLOAT PitchScale;
    FLOAT VolumeScale;
    FLOAT Weight;
};

struct FAnimNotifyEvent
{
    FLOAT Time;
    class UAnimNotify* Notify;
    FName Comment;
};

struct FRawAnimSequenceTrack
{
    TArray<FVector> PosKeys;
    TArray<FQuat> RotKeys;
    TArray<FLOAT> KeyTimes;
};

struct FTranslationTrack
{
    TArray<FVector> PosKeys;
    TArray<FLOAT> Times;
};

struct FRotationTrack
{
    TArray<FQuat> RotKeys;
    TArray<FLOAT> Times;
};

struct FAnimBlendChild
{
    FName Name;
    class UAnimNode* Anim;
    FLOAT Weight;
    FLOAT TotalWeight;
    INT bRelevant;
    INT bHasRootMotion;
    FBoneAtom RootMotion;
    BITFIELD bMirrorSkeleton : 1;
    INT DrawY;
};

struct FAimTransform
{
    FRotator Rotation;
    FQuat Quaternion;
    FVector Translation;
};

struct FAimComponent
{
    FName BoneName;
    INT BoneIndex;
    FAimTransform LU;
    FAimTransform LC;
    FAimTransform LD;
    FAimTransform CU;
    FAimTransform CC;
    FAimTransform CD;
    FAimTransform RU;
    FAimTransform RC;
    FAimTransform RD;
};

struct FAimOffsetProfile
{
    FName ProfileName;
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    TArray<FAimComponent> AimComponents;
    FName AnimName_LU;
    FName AnimName_LC;
    FName AnimName_LD;
    FName AnimName_CU;
    FName AnimName_CC;
    FName AnimName_CD;
    FName AnimName_RU;
    FName AnimName_RC;
    FName AnimName_RD;
};

struct FChildBoneBlendInfo
{
    TArray<FLOAT> TargetPerBoneWeight;
    FName InitTargetStartBone;
    FLOAT InitPerBoneIncrease;
    FName OldStartBone;
    FLOAT OldBoneIncrease;
    TArray<BYTE> TargetRequiredBones;
};

struct FRandomAnimInfo
{
    FLOAT Chance;
    BYTE LoopCountMin;
    BYTE LoopCountMax;
    FLOAT BlendInTime;
    BYTE LoopCount;
};

struct FAnimInfo
{
    FName AnimSeqName;
    class UAnimSequence* AnimSeq;
    INT AnimLinkupIndex;
};

struct FAnimBlendInfo
{
    FName AnimName;
    FAnimInfo AnimInfo;
    FLOAT Weight;
};

struct FSynchGroup
{
    TArray<class UAnimNodeSequence*> SeqNodes;
    class UAnimNodeSequence* MasterNode;
    FName GroupName;
    BITFIELD bFireSlaveNotifies : 1;
    FLOAT RateScale;
};

struct FCompressedTrack
{
    TArray<BYTE> ByteStream;
    TArray<FLOAT> Times;
    FLOAT Mins[3];
    FLOAT Ranges[3];
};

struct FAnimSetMeshLinkup
{
    FString SkelMeshPathName;
    TArray<INT> BoneToTrackTable;
    TArray<BYTE> BoneUseAnimTranslation;
};

struct FSkelControlListHead
{
    FName BoneName;
    class USkelControlBase* ControlHead;
    INT DrawY;
};

struct FReverbSettings
{
    BYTE ReverbType;
    FLOAT Volume;
    FLOAT FadeTime;
};

struct FListenerStruct
{
    FVector Location;
    FVector Up;
    FVector Right;
    FVector Front;
};

struct FSoundGroupProperties
{
    FLOAT Volume;
    FLOAT Priority;
    FLOAT VoiceCenterChannelVolume;
    FLOAT VoiceRadioVolume;
    INT SoundModeVoice;
    BITFIELD bIsMusic : 1;
    BITFIELD bNoReverb : 1;
};

struct FSoundGroup
{
    FSoundGroupProperties Properties;
    FName GroupName;
    TArray<FName> ChildGroupNames;
};

struct FNavigationOctreeObject
{
    FBox BoundingBox;
    FVector BoxCenter;
    void* OctreeNode;
    class UObject* Owner;
    BYTE OwnerType;
};

struct FKSphereElem
{
    FMatrix TM;
    FLOAT Radius;
};

struct FKBoxElem
{
    FMatrix TM;
    FLOAT X;
    FLOAT Y;
    FLOAT Z;
};

struct FKSphylElem
{
    FMatrix TM;
    FLOAT Radius;
    FLOAT Length;
};

struct FKConvexElem
{
    TArray<FVector> VertexData;
    TArray<FPlane> PermutedVertexData;
    TArray<INT> FaceTriData;
    TArray<FVector> EdgeDirections;
    TArray<FVector> FaceNormalDirections;
    TArray<FPlane> FacePlaneData;
    FBox ElemBox;
};

struct FKAggregateGeom
{
    TArray<FKSphereElem> SphereElems;
    TArray<FKBoxElem> BoxElems;
    TArray<FKSphylElem> SphylElems;
    TArray<FKConvexElem> ConvexElems;
    void* RenderInfo;
};

struct FKCachedConvexData_Mirror
{
    TArray<INT> CachedConvexElements;
};

struct FGeomSelection
{
    INT Type;
    INT Index;
    INT SelectionIndex;
    FLOAT SelStrength;
};

struct FPostProcessSettings
{
    BITFIELD bEnableBloom : 1;
    BITFIELD bEnableDOF : 1;
    BITFIELD bEnableMotionBlur : 1;
    BITFIELD bEnableSceneEffect : 1;
    FLOAT Bloom_Scale;
    FLOAT Bloom_InterpolationDuration;
    FLOAT DOF_FalloffExponent;
    FLOAT DOF_BlurKernelSize;
    FLOAT DOF_MaxNearBlurAmount;
    FLOAT DOF_MaxFarBlurAmount;
    FColor DOF_ModulateBlurColor;
    BYTE DOF_FocusType;
    FLOAT DOF_FocusInnerRadius;
    FLOAT DOF_FocusDistance;
    FVector DOF_FocusPosition;
    FLOAT DOF_InterpolationDuration;
    FLOAT MotionBlur_MaxVelocity;
    FLOAT MotionBlur_Amount;
    FLOAT MotionBlur_CameraRotationThreshold;
    FLOAT MotionBlur_CameraTranslationThreshold;
    FLOAT MotionBlur_InterpolationDuration;
    FLOAT Scene_Desaturation;
    FVector Scene_HighLights;
    FVector Scene_MidTones;
    FVector Scene_Shadows;
    FLOAT Scene_InterpolationDuration;
};

struct FTCameraCache
{
    FLOAT TimeStamp;
    FTPOV POV;
};

struct FTViewTarget
{
    class AActor* Target;
    class AController* Controller;
    FTPOV POV;
    FLOAT AspectRatio;
    class APlayerReplicationInfo* PRI;
};

struct FStaticMeshComponentLODInfo
{
    TArray<class UShadowMap2D*> ShadowMaps;
    TArray<class UObject*> ShadowVertexBuffers;
    void* LightMap;
};

struct FFontCharacter
{
    INT StartU;
    INT StartV;
    INT USize;
    INT VSize;
    BYTE TextureIndex;
};

struct FCanvasIcon
{
    class UTexture2D* Texture;
    FLOAT U;
    FLOAT V;
    FLOAT UL;
    FLOAT VL;
};

struct FWIDGET_ID : FGuid
{
};

struct FSTYLE_ID : FGuid
{
};

struct FUIRangeData
{
    FLOAT CurrentValue;
    FLOAT MinValue;
    FLOAT MaxValue;
    FLOAT NudgeValue;
    BITFIELD bIntRange : 1;
};

struct FUIStyleReference
{
    FName DefaultStyleTag;
    class UClass* RequiredStyleClass;
    FSTYLE_ID AssignedStyleID;
    class UUIStyle* ResolvedStyle;
};

struct FUIScreenValue
{
    FLOAT Value;
    BYTE ScaleType;
    BYTE Orientation;
};

struct FUIScreenValue_Position
{
    FLOAT Value[2];
    BYTE ScaleType[2];
};

struct FUIScreenValue_Bounds
{
    FLOAT Value[4];
    BYTE ScaleType[4];
};

struct FUIRotation
{
    FRotator Rotation;
    FMatrix TransformMatrix;
    FLOAT RotationAmount;
    FUIScreenValue_Position Anchor;
    BYTE AnchorType;
};

struct FScreenPositionRange : FUIScreenValue_Position
{
};

struct FAutoSizePadding : FUIScreenValue_Position
{
};

struct FAutoSizeData
{
    FScreenPositionRange Extent;
    FAutoSizePadding Padding;
    BITFIELD bAutoSizeEnabled : 1;
};

struct FUITextAttributes
{
    BITFIELD Bold : 1;
    BITFIELD Italic : 1;
    BITFIELD Underline : 1;
    BITFIELD Shadow : 1;
    BITFIELD Strikethrough : 1;
};

struct FInputEventSubscription
{
    FName KeyName;
    TArray<class UUIScreenObject*> Subscribers;
};

struct FDefaultEventSpecification
{
    class UUIEvent* EventTemplate;
    class UClass* EventState;
};

struct FInputKeyAction
{
    FName InputKeyName;
    BYTE InputKeyState;
    class UUIAction* ActionToExecute;
    TArray<class UUIAction*> ActionsToExecute;
};

struct FStateInputKeyAction : FInputKeyAction
{
    class UClass* Scope;
};

struct FPlayerInteractionData
{
    class UUIObject* FocusedControl;
    class UUIObject* LastFocusedControl;
};

struct FUIFocusPropagationData
{
    class UUIObject* FirstFocusTarget;
    class UUIObject* LastFocusTarget;
    class UUIObject* NextFocusTarget;
    class UUIObject* PrevFocusTarget;
    BITFIELD bPendingReceiveFocus : 1;
};

struct FUINavigationData
{
    class UUIObject* NavigationTarget[4];
    class UUIObject* ForcedNavigationTarget[4];
    BYTE bNullOverride[4];
};

struct FUIDockingSet
{
    class UUIObject* OwnerWidget;
    class UUIObject* TargetWidget[4];
    FLOAT DockPadding[4];
    BYTE TargetFace[4];
    BYTE bResolved[4];
    BYTE bLinking[4];
};

struct FUIDockingNode
{
    class UUIObject* Widget;
    BYTE Face;
};

struct FUIImageAdjustmentData
{
    FScreenPositionRange ProtectedRegion;
    BYTE AdjustmentType;
    BYTE Alignment;
};

struct FTextureCoordinates
{
    FLOAT U;
    FLOAT V;
    FLOAT UL;
    FLOAT VL;
};

struct FUIStringCaretParameters
{
    BITFIELD bDisplayCaret : 1;
    BYTE CaretType;
    FLOAT CaretWidth;
    FName CaretStyle;
    INT CaretPosition;
    class UMaterialInstance* CaretMaterial;
};

struct FRenderParameters
{
    FLOAT DrawX;
    FLOAT DrawY;
    FLOAT DrawXL;
    FLOAT DrawYL;
    FVector2D Scaling;
    class UFont* DrawFont;
    BYTE TextAlignment[2];
    FVector2D ImageExtent;
    FTextureCoordinates DrawCoords;
};

struct FUIStyleDataContainer
{
    FLinearColor DrawColor;
    class UFont* DrawFont;
    class USurface* FallbackImage;
    FTextureCoordinates AtlasCoords;
    FUITextAttributes TextAttributes;
    BYTE TextAlignment[2];
    FUIImageAdjustmentData AdjustmentType[2];
    BITFIELD bInitialized : 1;
};

struct FModifierData
{
    class UUIStyle_Data* Style;
    TArray<class UFont*> InlineFontStack;
};

struct FUIStringNodeModifier
{
    FUIStyleDataContainer CustomStyleData;
    TArray<FModifierData> ModifierStack;
    class UUIState* CurrentMenuState;
};

struct FUIStringNode
{
    void* VfTable;
    class UUIDataStore* NodeDataStore;
    void* ParentNode;
    FString SourceText;
    FVector2D Extent;
    FVector2D Scaling;
    BITFIELD bForceWrap : 1;
};

struct FUIStringNode_Text : FUIStringNode
{
    FString RenderedText;
    FUIStyleDataContainer NodeStyleParameters;
};

struct FUIStringNode_Image : FUIStringNode
{
    FVector2D ForcedExtent;
    class UUITexture* RenderedImage;
};

struct FUIStringNode_NestedMarkupParent : FUIStringNode
{
};

struct FUIStringNode_FormattedNodeParent : FUIStringNode_Text
{
};

struct FWrappedStringElement
{
    FString Value;
    FVector2D LineExtent;
};

struct FUIMouseCursor
{
    FName CursorStyle;
    class UUITexture* Cursor;
};

struct FInputEventParameters
{
    INT PlayerIndex;
    INT ControllerId;
    FName InputKeyName;
    BYTE EventType;
    FLOAT InputDelta;
    FLOAT DeltaTime;
};

struct FUIAxisEmulationDefinition
{
    FName AxisInputKey;
    FName AdjacentAxisInputKey;
    BITFIELD bEmulateButtonPress : 1;
    FName InputKeyToEmulate[2];
};

struct FUIInputActionAlias
{
    FName InputAliasName;
    TArray<FName> InputKeyNames;
};

struct FUIInputAliasStateMap
{
    class UClass* State;
    TArray<FUIInputActionAlias> StateInputAliases;
};

struct FUIInputAliasMap
{
    FScriptMap InputAliasLookupTable;
};

struct FUIInputAliasClassMap
{
    class UClass* WidgetClass;
    TArray<FUIInputAliasStateMap> WidgetStates;
    FScriptMap StateLookupTable;
    FScriptMap StateStructLookupTable;
};

struct FSeqOpInputLink
{
    FString LinkDesc;
    BITFIELD bHasImpulse : 1;
    BITFIELD bDisabled : 1;
    BITFIELD bDisabledPIE : 1;
    FName LinkAction;
    class USequenceOp* LinkedOp;
    INT DrawY;
    BITFIELD bHidden : 1;
};

struct FSeqOpOutputInputLink
{
    class USequenceOp* LinkedOp;
    INT InputLinkIdx;
};

struct FSeqOpOutputLink
{
    TArray<FSeqOpOutputInputLink> Links;
    FString LinkDesc;
    BITFIELD bHasImpulse : 1;
    BITFIELD bDisabled : 1;
    BITFIELD bDisabledPIE : 1;
    FName LinkAction;
    class USequenceOp* LinkedOp;
    FLOAT ActivateDelay;
    INT DrawY;
    BITFIELD bHidden : 1;
};

struct FSeqVarLink
{
    class UClass* ExpectedType;
    TArray<class USequenceVariable*> LinkedVariables;
    FString LinkDesc;
    FName LinkVar;
    FName PropertyName;
    BITFIELD bWriteable : 1;
    BITFIELD bHidden : 1;
    INT MinVars;
    INT MaxVars;
    INT DrawX;
    class UProperty* CachedProperty;
};

struct FSeqEventLink
{
    class UClass* ExpectedType;
    TArray<class USequenceEvent*> LinkedEvents;
    FString LinkDesc;
    INT DrawX;
    BITFIELD bHidden : 1;
};

struct FCoverMeshes
{
    class UStaticMesh* Base;
    class UStaticMesh* LeanLeft;
    class UStaticMesh* LeanRight;
    class UStaticMesh* Climb;
    class UStaticMesh* Mantle;
    class UStaticMesh* SlipLeft;
    class UStaticMesh* SlipRight;
    class UStaticMesh* SwatLeft;
    class UStaticMesh* SwatRight;
    class UStaticMesh* PopUp;
};

struct FCoverReference : FNavReference
{
    INT SlotIdx;
    INT Direction;
};

struct FCoverInfo
{
    class ACoverLink* Link;
    INT SlotIdx;
};

struct FTargetInfo
{
    class AActor* Target;
    INT SlotIdx;
    INT Direction;
};

struct FCovPosInfo
{
    class ACoverLink* Link;
    INT LtSlotIdx;
    INT RtSlotIdx;
    FLOAT LtToRtPct;
    FVector Location;
    FVector Normal;
    FVector Tangent;
};

struct FFireLink
{
    TArray<BYTE> CoverActions;
    BYTE CoverType;
    FNavReference TargetLink;
    INT TargetSlotIdx;
    FVector LastLinkLocation;
    BITFIELD bFallbackLink : 1;
};

struct FCoverSlot
{
    class AController* SlotOwner;
    BYTE ForceCoverType;
    BYTE CoverType;
    FVector LocationOffset;
    FRotator RotationOffset;
    TArray<FFireLink> FireLinks;
    TArray<FFireLink> ForcedFireLinks;
    TArray<FCoverInfo> RejectedFireLinks;
    TArray<FCoverReference> ExposedFireLinks;
    FCoverReference MantleTarget;
    TArray<FCoverReference> TurnTarget;
    TArray<FCoverReference> SlipTarget;
    TArray<FCoverReference> OverlapClaims;
    BITFIELD bLeanLeft : 1;
    BITFIELD bLeanRight : 1;
    BITFIELD bCanPopUp : 1;
    BITFIELD bCanMantle : 1;
    BITFIELD bCanCoverSlip_Left : 1;
    BITFIELD bCanCoverSlip_Right : 1;
    BITFIELD bCanSwatTurn_Left : 1;
    BITFIELD bCanSwatTurn_Right : 1;
    BITFIELD bEnabled : 1;
    BITFIELD bAllowPopup : 1;
    BITFIELD bAllowMantle : 1;
    BITFIELD bAllowCoverSlip : 1;
    BITFIELD bAllowClimbUp : 1;
    BITFIELD bAllowSwatTurn : 1;
    BITFIELD bSelected : 1;
    FLOAT LeanTraceDist;
    class ACoverSlotMarker* SlotMarker;
};

struct FUIDataProviderField
{
    FName FieldTag;
    BYTE FieldType;
    TArray<class UUIDataProvider*> FieldProviders;
};

struct FUIProviderScriptFieldValue
{
    FName PropertyTag;
    BYTE PropertyType;
    FString StringValue;
    class USurface* ImageValue;
    TArray<INT> ArrayValue;
    FUIRangeData RangeValue;
};

struct FUIProviderFieldValue : FUIProviderScriptFieldValue
{
    void* CustomStringNode;
};

struct FGameDataProviderTypes
{
    class UClass* GameDataProviderClass;
    class UClass* PlayerDataProviderClass;
    class UClass* TeamDataProviderClass;
};

struct FPresetGeneratedPoint
{
    FLOAT KeyIn;
    FLOAT KeyOut;
    BITFIELD TangentsValid : 1;
    FLOAT TangentIn;
    FLOAT TangentOut;
    BYTE IntepMode;
};

struct FPlayerDataStoreGroup
{
    class ULocalPlayer* PlayerOwner;
    TArray<class UUIDataStore*> DataStores;
};

struct FDecalReceiver
{
    class UPrimitiveComponent* Component;
    BITFIELD bIsTerrain : 1;
    void* RenderData;
};

struct FMaterialInput
{
    class UMaterialExpression* Expression;
    INT Mask;
    INT MaskR;
    INT MaskG;
    INT MaskB;
    INT MaskA;
    INT GCC64_Padding;
};

struct FColorMaterialInput : FMaterialInput
{
    BITFIELD UseConstant : 1;
    FColor Constant;
};

struct FScalarMaterialInput : FMaterialInput
{
    BITFIELD UseConstant : 1;
    FLOAT Constant;
};

struct FVectorMaterialInput : FMaterialInput
{
    BITFIELD UseConstant : 1;
    FVector Constant;
};

struct FVector2MaterialInput : FMaterialInput
{
    BITFIELD UseConstant : 1;
    FLOAT ConstantX;
    FLOAT ConstantY;
};

struct FActivateOp
{
    class USequenceOp* ActivatorOp;
    class USequenceOp* Op;
    INT InputIdx;
    FLOAT RemainingDelay;
};

struct FParticleEmitterInstance
{
};

struct FParticleSysParam
{
    FName Name;
    BYTE ParamType;
    FLOAT Scalar;
    FVector Vector;
    FColor Color;
    class AActor* Actor;
};

struct FWaveformSample
{
    BYTE LeftAmplitude;
    BYTE RightAmplitude;
    BYTE LeftFunction;
    BYTE RightFunction;
    FLOAT Duration;
};

struct FURL
{
    FString Protocol;
    FString Host;
    INT Port;
    FString Map;
    TArray<FString> Op;
    FString Portal;
    INT Valid;
};

struct FLevelStreamingStatus
{
    FName PackageName;
    BITFIELD bShouldBeLoaded : 1;
    BITFIELD bShouldBeVisible : 1;
};

struct FPerMapPackagesInfo
{
    FName MapName;
    TArray<FName> PackagesToLoad;
    TArray<class UObject*> LoadedObjects;
};

struct FTitleSafeZoneArea
{
    FLOAT MaxPercentX;
    FLOAT MaxPercentY;
    FLOAT RecommendedPercentX;
    FLOAT RecommendedPercentY;
};

struct FPerPlayerSplitscreenData
{
    FLOAT SizeX;
    FLOAT SizeY;
    FLOAT OriginX;
    FLOAT OriginY;
};

struct FSplitscreenData
{
    TArray<FPerPlayerSplitscreenData> PlayerData;
};

struct FConsoleMessage
{
    FString Text;
    FColor TextColor;
    FLOAT MessageLife;
    class APlayerReplicationInfo* PRI;
};

struct FHudLocalizedMessage
{
    class UClass* Message;
    FString StringMessage;
    INT Switch;
    FLOAT EndOfLife;
    FLOAT Lifetime;
    FLOAT PosY;
    FColor DrawColor;
    INT FontSize;
    class UFont* StringFont;
    FLOAT DX;
    FLOAT DY;
    BITFIELD Drawn : 1;
};

struct FKeyBind
{
    FName Name;
    FString Command;
    BITFIELD Control : 1;
    BITFIELD Shift : 1;
    BITFIELD Alt : 1;
};

struct FCurveEdEntry
{
    class UObject* CurveObject;
    FColor CurveColor;
    FString CurveName;
    INT bHideCurve;
    INT bColorCurve;
    INT bFloatingPointColorCurve;
    INT bClamp;
    FLOAT ClampLow;
    FLOAT ClampHigh;
};

struct FCurveEdTab
{
    FString TabName;
    TArray<FCurveEdEntry> Curves;
    FLOAT ViewStartInput;
    FLOAT ViewEndInput;
    FLOAT ViewStartOutput;
    FLOAT ViewEndOutput;
};

struct FInterpEdSelKey
{
    class UInterpGroup* Group;
    INT TrackIndex;
    INT KeyIndex;
    FLOAT UnsnappedPosition;
};

struct FAnimControlTrackKey
{
    FLOAT StartTime;
    FName AnimSeqName;
    FLOAT AnimStartOffset;
    FLOAT AnimEndOffset;
    FLOAT AnimPlayRate;
    BITFIELD bLooping : 1;
};

struct FDirectorTrackCut
{
    FLOAT Time;
    FLOAT TransitionTime;
    FName TargetCamGroup;
};

struct FEventTrackKey
{
    FLOAT Time;
    FName EventName;
};

struct FFaceFXTrackKey
{
    FLOAT StartTime;
    FString FaceFXGroupName;
    FString FaceFXSeqName;
};

struct FSoundTrackKey
{
    FLOAT Time;
    FLOAT Volume;
    FLOAT Pitch;
    class USoundCue* Sound;
};

struct FActiveMorph
{
    class UMorphTarget* Target;
    FLOAT Weight;
};

struct FAttachment
{
    class UActorComponent* Component;
    FName BoneName;
    FVector RelativeLocation;
    FRotator RelativeRotation;
    FVector RelativeScale;
};

struct FSynchronizedActorVisibilityHistory
{
    void* State;
    void* CriticalSection;
};

struct FCurrentPostProcessVolumeInfo
{
    FPostProcessSettings LastSettings;
    class APostProcessVolume* LastVolumeUsed;
    FLOAT BlendStartTime;
    FLOAT LastBlendTime;
};

struct FExpressionInput
{
    class UMaterialExpression* Expression;
    INT Mask;
    INT MaskR;
    INT MaskG;
    INT MaskB;
    INT MaskA;
    INT GCC64_Padding;
};

struct FVectorParameterValue
{
    FName ParameterName;
    FLinearColor ParameterValue;
};

struct FScalarParameterValue
{
    FName ParameterName;
    FLOAT ParameterValue;
};

struct FTextureParameterValue
{
    FName ParameterName;
    class UTexture* ParameterValue;
};

struct FMorphNodeConn
{
    TArray<class UMorphNodeBase*> ChildNodes;
    FName ConnName;
    INT DrawY;
};

struct FOnlineFriend
{
    FUniqueNetId UniqueId;
    FString NickName;
    FString PresenceInfo;
    BITFIELD bIsOnline : 1;
    BITFIELD bIsPlaying : 1;
    BITFIELD bIsPlayingThisGame : 1;
    BITFIELD bIsJoinable : 1;
    BITFIELD bHasVoiceSupport : 1;
};

struct FOnlineContent
{
    INT UserIndex;
    FString FriendlyName;
    FString ContentPath;
    TArray<FString> ContentPackages;
    TArray<FString> ContentFiles;
};

struct FFriendsQuery
{
    FUniqueNetId UniqueId;
    BITFIELD bIsFriend : 1;
};

struct FLocalizedStringSetting
{
    INT Id;
    INT ValueIndex;
};

struct FOnlineGameSearchResult
{
    class UOnlineGameSettings* GameSettings;
    void* PlatformData;
};

struct FOnlineArbitrationRegistrant
{
    QWORD MachineId;
    FUniqueNetId PlayerID;
    INT Trustworthiness;
};

struct FSettingsData
{
    BYTE Type;
    INT Value1;
    void* Value2;
};

struct FSettingsProperty
{
    INT PropertyId;
    FSettingsData Data;
};

struct FStringIdToStringMapping
{
    INT Id;
    FName Name;
    BITFIELD bIsWildcard : 1;
};

struct FLocalizedStringSettingMetaData
{
    INT Id;
    FName Name;
    TArray<FStringIdToStringMapping> ValueMappings;
};

struct FSettingsPropertyPropertyMetaData
{
    INT Id;
    FName Name;
    FString MinVal;
    FString MaxVal;
};

struct FOnlineProfileSetting
{
    BYTE Owner;
    FSettingsProperty ProfileSetting;
};

struct FIdToStringMapping
{
    INT Id;
    FName Name;
};

struct FOnlineProfileSettingMetaData
{
    INT Id;
    FName Name;
    BYTE MappingType;
    TArray<FIdToStringMapping> ValueMappings;
};

struct FOnlineStatsColumn
{
    INT ColumnNo;
    FSettingsData StatValue;
};

struct FOnlineStatsRow
{
    FUniqueNetId PlayerID;
    FSettingsData Rank;
    FString NickName;
    TArray<FOnlineStatsColumn> Columns;
};

struct FColumnMetaData
{
    INT Id;
    FName Name;
};

struct FParticleBurst
{
    INT Count;
    FLOAT Time;
};

struct FBeamTargetData
{
    FName TargetName;
    FLOAT TargetPercentage;
};

struct FPlayerDataProviderTypes
{
    class UClass* PlayerOwnerDataProviderClass;
    class UClass* CurrentWeaponDataProviderClass;
    class UClass* WeaponDataProviderClass;
    class UClass* PowerupDataProviderClass;
};

struct FKCachedConvexDataElement
{
    TArray<BYTE> ConvexElementData;
};

struct FKCachedConvexData
{
    TArray<FKCachedConvexDataElement> CachedConvexElements;
};

struct FLinearDOFSetup
{
    BYTE bLimited;
    FLOAT LimitSize;
};

struct FPathSizeInfo
{
    FName Desc;
    FLOAT Radius;
    FLOAT Height;
    FLOAT CrouchHeight;
};

struct FUIDataStoreBinding
{
    FScriptInterface Subscriber;
    BYTE RequiredFieldType;
    FString MarkupString;
    FName DataStoreName;
    FName DataStoreField;
    class UUIDataStore* ResolvedDataStore;
};

struct FSavedTransform
{
    FVector Location;
    FRotator Rotation;
};

struct FLevelStreamingNameCombo
{
    class ULevelStreamingKismet* Level;
    FName LevelName;
};

struct FSwitchRange
{
    INT Min;
    INT Max;
};

struct FSwitchClassInfo
{
    FName ClassName;
    BYTE bFallThru;
};

struct FBoneMirrorInfo
{
    INT SourceIndex;
    BYTE BoneFlipAxis;
};

struct FSkeletalMeshLODInfo
{
    FLOAT DisplayFactor;
    FLOAT LODHysteresis;
    TArray<INT> LODMaterialMap;
};

struct FDistanceDatum
{
    FRawDistributionFloat FadeInDistance;
    FRawDistributionFloat FadeOutDistance;
    FLOAT Volume;
};

struct FSubtitleCue
{
    FString Text;
    FLOAT Time;
};

struct FVehicleState
{
    FRigidBodyState RBState;
    BYTE ServerBrake;
    BYTE ServerGas;
    BYTE ServerGear;
    BYTE ServerSteering;
    BYTE ServerRise;
    BITFIELD bServerHandbrake : 1;
    INT ServerViewPitch;
    INT ServerViewYaw;
};

struct FTerrainHeight
{
};

struct FTerrainInfoData
{
};

struct FTerrainTerrainWeightedMaterial
{
};

struct FTerrainWeightMapTextureTerrainWeightedMaterial
{
};

struct FTerrainLayer
{
    FString Name;
    class UTerrainLayerSetup* Setup;
    INT AlphaMapIndex;
    BITFIELD Highlighted : 1;
    BITFIELD WireframeHighlighted : 1;
    BITFIELD Hidden : 1;
    FColor HighlightColor;
    FColor WireframeColor;
    INT MinX;
    INT MinY;
    INT MaxX;
    INT MaxY;
};

struct FAlphaMap
{
};

struct FTerrainDecorationInstance
{
    class UPrimitiveComponent* Component;
    FLOAT X;
    FLOAT Y;
    FLOAT Scale;
    INT Yaw;
};

struct FTerrainDecoration
{
    class UPrimitiveComponentFactory* Factory;
    FLOAT MinScale;
    FLOAT MaxScale;
    FLOAT Density;
    FLOAT SlopeRotationBlend;
    INT RandSeed;
    TArray<FTerrainDecorationInstance> Instances;
};

struct FTerrainDecoLayer
{
    FString Name;
    TArray<FTerrainDecoration> Decorations;
    INT AlphaMapIndex;
};

struct FTerrainMaterialResource
{
};

struct FTerrainFoliageMeshResource
{
};

struct FTerrainkDOPTree
{
    TArray<INT> Nodes;
    TArray<INT> Triangles;
};

struct FFilterLimit
{
    BITFIELD Enabled : 1;
    FLOAT Base;
    FLOAT NoiseScale;
    FLOAT NoiseAmount;
};

struct FTerrainFilteredMaterial
{
    BITFIELD UseNoise : 1;
    FLOAT NoiseScale;
    FLOAT NoisePercent;
    FFilterLimit MinHeight;
    FFilterLimit MaxHeight;
    FFilterLimit MinSlope;
    FFilterLimit MaxSlope;
    FLOAT Alpha;
    class UTerrainMaterial* Material;
};

struct FTerrainFoliageMesh
{
    class UStaticMesh* StaticMesh;
    class UMaterialInstance* Material;
    INT Density;
    FLOAT MaxDrawRadius;
    FLOAT MinTransitionRadius;
    FLOAT MinScale;
    FLOAT MaxScale;
    INT Seed;
    FLOAT SwayScale;
    BITFIELD StaticLighting : 1;
};

struct FUIListElementCell
{
    void* ContainerElement;
    class UUIList* OwnerList;
    class UUIListString* ValueString;
    FLOAT Padding[4];
    FLOAT Scaling[2];
    BYTE CellState;
    FUIStyleReference CellStyle[3];
};

struct FUIListElementCellTemplate : FUIListElementCell
{
    FName CellDataField;
    FUIScreenValue CellSize;
};

struct FUIListItemDataBinding
{
    FScriptInterface DataSourceProvider;
    FName DataSourceTag;
    INT DataSourceIndex;
};

struct FUIListItem
{
    FUIListItemDataBinding DataSource;
    TArray<FUIListElementCell> Cells;
};

struct FUIElementCellSchema
{
    TArray<FUIListElementCellTemplate> Cells;
};

struct FUISoundCue
{
    FName SoundName;
    class USoundCue* SoundToPlay;
};

struct FProfileSettingsArrayProvider
{
    INT ProfileSettingsId;
    FName ProfileSettingsName;
    class UUIDataProvider_OnlineProfileSettingsArray* Provider;
};

struct FSettingsArrayProvider
{
    INT SettingsId;
    FName SettingsName;
    class UUIDataProvider_SettingsArray* Provider;
};

struct FGameResourceDataProvider
{
    FName ProviderTag;
    FString ProviderClassName;
    class UClass* ProviderClass;
};

struct FStyleDataReference
{
    class UUIStyle* OwnerStyle;
    FSTYLE_ID SourceStyleID;
    class UUIStyle* SourceStyle;
    class UUIState* SourceState;
    class UUIStyle_Data* CustomStyleData;
};

struct FUIAxisEmulationData
{
    FName CurrentRepeatKey;
    FLOAT NextRepeatTime;
    BITFIELD bEnabled : 1;
};

struct FCellHitDetectionInfo
{
    INT HitColumn;
    INT HitRow;
    INT ResizeColumn;
    INT ResizeRow;
};

struct FRimShaderDatum
{
    FLinearColor RimColor;
    FLOAT RimDistance;
    FLOAT EdgeWidth;
};

struct FRimShaderClassesDatum
{
    FRimShaderDatum COG_Baird;
    FRimShaderDatum COG_Carmine;
    FRimShaderDatum COG_Dom;
    FRimShaderDatum COG_Gus;
    FRimShaderDatum COG_Hoffman;
    FRimShaderDatum COG_Marcus;
    FRimShaderDatum COG_Minh;
};

struct FRimShaderClassesDatumTwo
{
    FRimShaderDatum Locust_Boomer;
    FRimShaderDatum Locust_Grunt;
    FRimShaderDatum Locust_HunterNoArmor;
    FRimShaderDatum Locust_HunterWithArmor;
    FRimShaderDatum Locust_Raam;
    FRimShaderDatum Locust_Raam_Black;
    FRimShaderDatum Locust_Theron;
    FRimShaderDatum Locust_Wretch;
};

struct FWeaponsDatum
{
    FLinearColor AssaultRifle;
    FLinearColor Boltok;
    FLinearColor Boomshot;
    FLinearColor COGPistol;
    FLinearColor GrenadeFrag;
    FLinearColor GrenadeSmoke;
    FLinearColor HammerOfDawn;
    FLinearColor Hammerburst;
    FLinearColor HammerburstVent;
    FLinearColor MiniGun;
    FLinearColor ShotGun;
    FLinearColor SniperRifle;
    FLinearColor TorqueBow;
};

struct FWeaponsDatumLocust
{
    FLinearColor AssaultRifle;
    FLinearColor Boltok;
    FLinearColor Boomshot;
    FLinearColor COGPistol;
    FLinearColor GrenadeFrag;
    FLinearColor GrenadeSmoke;
    FLinearColor HammerOfDawn;
    FLinearColor Hammerburst;
    FLinearColor HammerburstVent;
    FLinearColor MiniGun;
    FLinearColor ShotGun;
    FLinearColor SniperRifle;
    FLinearColor TorqueBow;
};

class AActor : public UObject
{
public:
    TArray<class UActorComponent*> Components;
    TArray<class UActorComponent*> AllComponents;
    BYTE Physics;
    BYTE RemoteRole;
    BYTE Role;
    BYTE TickGroup;
    class AActor* Owner;
    class AActor* Base;
    TArray<FTimerData> Timers;
    BITFIELD bStatic : 1;
    BITFIELD bHidden : 1;
    BITFIELD bNoDelete : 1;
    BITFIELD bDeleteMe : 1;
    BITFIELD bOnlyOwnerSee : 1;
    BITFIELD bStasis : 1;
    BITFIELD bWorldGeometry : 1;
    BITFIELD bIgnoreVehicles : 1;
    BITFIELD bOrientOnSlope : 1;
    BITFIELD bIgnoreEncroachers : 1;
    BITFIELD bRouteBeginPlayEvenIfStatic : 1;
    BITFIELD bIsMoving : 1;
    BITFIELD bAlwaysEncroachCheck : 1;
    BITFIELD bNetTemporary : 1;
    BITFIELD bOnlyRelevantToOwner : 1;
    BITFIELD bAlwaysRelevant : 1;
    BITFIELD bReplicateInstigator : 1;
    BITFIELD bReplicateMovement : 1;
    BITFIELD bSkipActorPropertyReplication : 1;
    BITFIELD bUpdateSimulatedPosition : 1;
    BITFIELD bTearOff : 1;
    BITFIELD bOnlyDirtyReplication : 1;
    BITFIELD bNetInitialRotation : 1;
    BITFIELD bReplicatePredictedVelocity : 1;
    BITFIELD bReplicateRigidBodyLocation : 1;
    BITFIELD bBadStateCode : 1;
    BITFIELD bKillDuringLevelTransition : 1;
    BITFIELD bExchangedRoles : 1;
    BITFIELD bConsiderAllStaticMeshComponentsForStreaming : 1;
    BITFIELD bUpdatedOnEvenClients : 1;
    BITFIELD bUpdatedOnOddClients : 1;
    BITFIELD bDebug : 1;
    BITFIELD bHardAttach : 1;
    BITFIELD bIgnoreBaseRotation : 1;
    BITFIELD UseCharacterLights : 1;
    BITFIELD bHurtEntry : 1;
    BITFIELD bGameRelevant : 1;
    BITFIELD bMovable : 1;
    BITFIELD bDestroyInPainVolume : 1;
    BITFIELD bCanBeDamaged : 1;
    BITFIELD bShouldBaseAtStartup : 1;
    BITFIELD bPendingDelete : 1;
    BITFIELD bCanTeleport : 1;
    BITFIELD bAlwaysTick : 1;
    BITFIELD bBlocksNavigation : 1;
    BITFIELD bCollideWhenPlacing : 1;
    BITFIELD bCollideActors : 1;
    BITFIELD bCollideWorld : 1;
    BITFIELD bCollideComplex : 1;
    BITFIELD bBlockActors : 1;
    BITFIELD bProjTarget : 1;
    BITFIELD bBlocksTeleport : 1;
    BITFIELD bNoEncroachCheck : 1;
    BITFIELD bAlwaysNotifyOnEncroach : 1;
    BITFIELD bBounce : 1;
    BITFIELD bJustTeleported : 1;
    BITFIELD bNetInitial : 1;
    BITFIELD bNetOwner : 1;
    BITFIELD bHiddenEd : 1;
    BITFIELD bHiddenEdGroup : 1;
    BITFIELD bEdShouldSnap : 1;
    BITFIELD bPathColliding : 1;
    BITFIELD bScriptInitialized : 1;
    BITFIELD bLockLocation : 1;
    BITFIELD bTicked : 1;
    BITFIELD bNetDirty : 1;
    BITFIELD bTempEditor : 1;
    BITFIELD bPathTemp : 1;
    INT NetTag;
    FLOAT NetUpdateTime;
    FLOAT NetUpdateFrequency;
    FLOAT NetPriority;
    class APawn* Instigator;
    class AWorldInfo* WorldInfo;
    FLOAT LifeSpan;
    FLOAT CreationTime;
    FLOAT LastRenderTime;
    FName Tag;
    FName InitialState;
    FName Group;
    TArray<class AActor*> Touching;
    FLOAT LatentFloat;
    class UAnimNodeSequence* LatentSeqNode;
    class APhysicsVolume* PhysicsVolume;
    FVector Location;
    FRotator Rotation;
    FVector Velocity;
    FVector Acceleration;
    class USkeletalMeshComponent* BaseSkelComponent;
    FName BaseBoneName;
    TArray<class AActor*> Attached;
    FVector RelativeLocation;
    FRotator RelativeRotation;
    FLOAT DrawScale;
    FVector DrawScale3D;
    FVector PrePivot;
    class UPrimitiveComponent* CollisionComponent;
    INT OverlapTag;
    FLOAT Mass;
    FLOAT Buoyancy;
    FRotator RotationRate;
    FRotator DesiredRotation;
    class AActor* PendingTouch;
    class UEdLayer* Layer;
    class UClass* MessageClass;
    TArray<class UClass*> SupportedEvents;
    TArray<class USequenceEvent*> GeneratedEvents;
    TArray<class USeqAct_Latent*> LatentActions;

    void execGetTargetLocation(FFrame& Stack, RESULT_DECL);
    void execIsPlayerOwned(FFrame& Stack, RESULT_DECL);
    void execGetGravityZ(FFrame& Stack, RESULT_DECL);
    void execLocalPlayerControllers(FFrame& Stack, RESULT_DECL);
    void execAllOwnedComponents(FFrame& Stack, RESULT_DECL);
    void execComponentList(FFrame& Stack, RESULT_DECL);
    void execOverlappingActors(FFrame& Stack, RESULT_DECL);
    void execCollidingActors(FFrame& Stack, RESULT_DECL);
    void execVisibleCollidingActors(FFrame& Stack, RESULT_DECL);
    void execVisibleActors(FFrame& Stack, RESULT_DECL);
    void execTraceActors(FFrame& Stack, RESULT_DECL);
    void execTouchingActors(FFrame& Stack, RESULT_DECL);
    void execBasedActors(FFrame& Stack, RESULT_DECL);
    void execChildActors(FFrame& Stack, RESULT_DECL);
    void execDynamicActors(FFrame& Stack, RESULT_DECL);
    void execAllActors(FFrame& Stack, RESULT_DECL);
    void execGetURLMap(FFrame& Stack, RESULT_DECL);
    void execGetDestination(FFrame& Stack, RESULT_DECL);
    void execSuggestTossVelocity(FFrame& Stack, RESULT_DECL);
    void execPlayerCanSeeMe(FFrame& Stack, RESULT_DECL);
    void execMakeNoise(FFrame& Stack, RESULT_DECL);
    void execPlaySound(FFrame& Stack, RESULT_DECL);
    void execCreateAudioComponent(FFrame& Stack, RESULT_DECL);
    void execGetTimerRate(FFrame& Stack, RESULT_DECL);
    void execGetTimerCount(FFrame& Stack, RESULT_DECL);
    void execIsTimerActive(FFrame& Stack, RESULT_DECL);
    void execClearTimer(FFrame& Stack, RESULT_DECL);
    void execSetTimer(FFrame& Stack, RESULT_DECL);
    void execDestroy(FFrame& Stack, RESULT_DECL);
    void execSpawn(FFrame& Stack, RESULT_DECL);
    void execGetBoundingCylinder(FFrame& Stack, RESULT_DECL);
    void execGetComponentsBoundingBox(FFrame& Stack, RESULT_DECL);
    void execTouchingActor(FFrame& Stack, RESULT_DECL);
    void execContainsPoint(FFrame& Stack, RESULT_DECL);
    void execFastTrace(FFrame& Stack, RESULT_DECL);
    void execTraceComponent(FFrame& Stack, RESULT_DECL);
    void execTrace(FFrame& Stack, RESULT_DECL);
    void execClampRotation(FFrame& Stack, RESULT_DECL);
    void execSetTickGroup(FFrame& Stack, RESULT_DECL);
    void execDetachComponent(FFrame& Stack, RESULT_DECL);
    void execAttachComponent(FFrame& Stack, RESULT_DECL);
    void execUnClock(FFrame& Stack, RESULT_DECL);
    void execClock(FFrame& Stack, RESULT_DECL);
    void execSetPhysics(FFrame& Stack, RESULT_DECL);
    void execSetHidden(FFrame& Stack, RESULT_DECL);
    void execChartData(FFrame& Stack, RESULT_DECL);
    void execDrawDebugCone(FFrame& Stack, RESULT_DECL);
    void execDrawDebugCylinder(FFrame& Stack, RESULT_DECL);
    void execDrawDebugSphere(FFrame& Stack, RESULT_DECL);
    void execDrawDebugCoordinateSystem(FFrame& Stack, RESULT_DECL);
    void execDrawDebugBox(FFrame& Stack, RESULT_DECL);
    void execDrawDebugLine(FFrame& Stack, RESULT_DECL);
    void execFlushPersistentDebugLines(FFrame& Stack, RESULT_DECL);
    void execSetForcedInitialReplicatedProperty(FFrame& Stack, RESULT_DECL);
    void execIsOwnedBy(FFrame& Stack, RESULT_DECL);
    void execIsBasedOn(FFrame& Stack, RESULT_DECL);
    void execFindBase(FFrame& Stack, RESULT_DECL);
    void execSetOwner(FFrame& Stack, RESULT_DECL);
    void execSetBase(FFrame& Stack, RESULT_DECL);
    void execGetTerminalVelocity(FFrame& Stack, RESULT_DECL);
    void execAutonomousPhysics(FFrame& Stack, RESULT_DECL);
    void execMoveSmooth(FFrame& Stack, RESULT_DECL);
    void execSetHardAttach(FFrame& Stack, RESULT_DECL);
    void execSetRelativeLocation(FFrame& Stack, RESULT_DECL);
    void execSetRelativeRotation(FFrame& Stack, RESULT_DECL);
    void execSetRotation(FFrame& Stack, RESULT_DECL);
    void execSetLocation(FFrame& Stack, RESULT_DECL);
    void execMove(FFrame& Stack, RESULT_DECL);
    void execSetDrawScale3D(FFrame& Stack, RESULT_DECL);
    void execSetDrawScale(FFrame& Stack, RESULT_DECL);
    void execSetCollisionSize(FFrame& Stack, RESULT_DECL);
    void execSetCollision(FFrame& Stack, RESULT_DECL);
    void execFinishAnim(FFrame& Stack, RESULT_DECL);
    void execSleep(FFrame& Stack, RESULT_DECL);
    void execConsoleCommand(FFrame& Stack, RESULT_DECL);
};

class UAnimNode : public UObject
{
public:
    class USkeletalMeshComponent* SkelComponent;
    TArray<class UAnimNodeBlendBase*> ParentNodes;
    FName NodeName;
    TArray<FBoneAtom> CachedBoneAtoms;
    FBoneAtom CachedRootMotionDelta;
    INT bCachedHasRootMotion;
    BITFIELD bRelevant : 1;
    BITFIELD bJustBecameRelevant : 1;
    BITFIELD bSkipTickWhenZeroWeight : 1;
    INT NodeTickTag;
    INT NodeCachedAtomsTag;
    FLOAT NodeTotalWeight;
    FLOAT TotalWeightAccumulator;
    INT DrawWidth;
    INT DrawHeight;
    INT NodePosX;
    INT NodePosY;
    INT OutDrawY;
    INT InstanceVersionNumber;
    INT SearchTag;

    void execStopAnim(FFrame& Stack, RESULT_DECL);
    void execPlayAnim(FFrame& Stack, RESULT_DECL);
    void execFindAnimNode(FFrame& Stack, RESULT_DECL);
};

class UActorComponent : public UComponent
{
public:
    void* Scene;
    class AActor* Owner;
    BITFIELD bAttached : 1;
    BITFIELD bTickInEditor : 1;
    BITFIELD bDirty : 1;
    BYTE TickGroup;

    void execSetComponentRBFixed(FFrame& Stack, RESULT_DECL);
    void execSetTickGroup(FFrame& Stack, RESULT_DECL);
};

class UPrimitiveComponent : public UActorComponent
{
public:
    void* SceneInfo;
    INT DetachFence;
    FLOAT LocalToWorldDeterminant;
    FMatrix LocalToWorld;
    FMatrix PreviousLocalToWorld;
    FMatrix PendingPreviousLocalToWorld;
    FMatrix WorldToLocal;
    TArray<void*> DecalList;
    INT Tag;
    class UPrimitiveComponent* ShadowParent;
    FBoxSphereBounds Bounds;
    class ULightEnvironmentComponent* LightEnvironment;
    FLOAT CullDistance;
    BYTE DepthPriorityGroup;
    BYTE ViewOwnerDepthPriorityGroup;
    FLOAT MotionBlurScale;
    BITFIELD bUseViewOwnerDepthPriorityGroup : 1;
    BITFIELD HiddenGame : 1;
    BITFIELD HiddenEditor : 1;
    BITFIELD bOwnerNoSee : 1;
    BITFIELD bOnlyOwnerSee : 1;
    BITFIELD bUseAsOccluder : 1;
    BITFIELD bAllowApproximateOcclusion : 1;
    BITFIELD bForceMipStreaming : 1;
    BITFIELD bAcceptsDecals : 1;
    BITFIELD bAcceptsDecalsDuringGameplay : 1;
    BITFIELD bRemoveParentScaling : 1;
    BITFIELD bIsRefreshingDecals : 1;
    BITFIELD CastShadow : 1;
    BITFIELD bForceDirectLightMap : 1;
    BITFIELD bCastDynamicShadow : 1;
    BITFIELD bAcceptsLights : 1;
    BITFIELD bAcceptsDynamicLights : 1;
    FLightingChannelContainer LightingChannels;
    BITFIELD bUsePrecomputedShadows : 1;
    BITFIELD CollideActors : 1;
    BITFIELD BlockActors : 1;
    BITFIELD BlockZeroExtent : 1;
    BITFIELD BlockNonZeroExtent : 1;
    BITFIELD BlockRigidBody : 1;
    BITFIELD RigidBodyIgnoreVehicles : 1;
    BITFIELD RigidBodyIgnorePawns : 1;
    BITFIELD bConsiderPawnForRBCollision : 1;
    BITFIELD bNotifyRigidBodyCollision : 1;
    BITFIELD bFluidDrain : 1;
    BITFIELD bIgnoreRadialImpulse : 1;
    BITFIELD bIgnoreRadialForce : 1;
    BITFIELD bUseHardwareScene : 1;
    BITFIELD AlwaysLoadOnClient : 1;
    BITFIELD AlwaysLoadOnServer : 1;
    BITFIELD bIgnoreHiddenActorsMembership : 1;
    BITFIELD bWasSNFiltered : 1;
    TArray<INT> OctreeNodes;
    QWORD ZoneMask;
    class UPhysicalMaterial* PhysMaterialOverride;
    class URB_BodyInstance* BodyInstance;
    FMatrix CachedParentToWorld;
    FVector Translation;
    FRotator Rotation;
    FLOAT Scale;
    FVector Scale3D;
    BITFIELD AbsoluteTranslation : 1;
    BITFIELD AbsoluteRotation : 1;
    BITFIELD AbsoluteScale : 1;
    FLOAT LastSubmitTime;
    FLOAT LastRenderTime;
    FLOAT ScriptRigidBodyCollisionThreshold;

    void execSetAbsolute(FFrame& Stack, RESULT_DECL);
    void execSetScale3D(FFrame& Stack, RESULT_DECL);
    void execSetScale(FFrame& Stack, RESULT_DECL);
    void execSetRotation(FFrame& Stack, RESULT_DECL);
    void execSetTranslation(FFrame& Stack, RESULT_DECL);
    void execSetActorCollision(FFrame& Stack, RESULT_DECL);
    void execSetTraceBlocking(FFrame& Stack, RESULT_DECL);
    void execSetViewOwnerDepthPriorityGroup(FFrame& Stack, RESULT_DECL);
    void execSetDepthPriorityGroup(FFrame& Stack, RESULT_DECL);
    void execSetLightingChannels(FFrame& Stack, RESULT_DECL);
    void execSetLightEnvironment(FFrame& Stack, RESULT_DECL);
    void execSetShadowParent(FFrame& Stack, RESULT_DECL);
    void execSetOnlyOwnerSee(FFrame& Stack, RESULT_DECL);
    void execSetOwnerNoSee(FFrame& Stack, RESULT_DECL);
    void execSetHidden(FFrame& Stack, RESULT_DECL);
    void execGetRootBodyInstance(FFrame& Stack, RESULT_DECL);
    void execSetNotifyRigidBodyCollision(FFrame& Stack, RESULT_DECL);
    void execSetConsiderPawnForRBCollision(FFrame& Stack, RESULT_DECL);
    void execSetRigidBodyIgnorePawns(FFrame& Stack, RESULT_DECL);
    void execSetRigidBodyIgnoreVehicles(FFrame& Stack, RESULT_DECL);
    void execSetBlockRigidBody(FFrame& Stack, RESULT_DECL);
    void execRigidBodyIsAwake(FFrame& Stack, RESULT_DECL);
    void execWakeRigidBody(FFrame& Stack, RESULT_DECL);
    void execSetRBRotation(FFrame& Stack, RESULT_DECL);
    void execSetRBPosition(FFrame& Stack, RESULT_DECL);
    void execSetRBAngularVelocity(FFrame& Stack, RESULT_DECL);
    void execSetRBLinearVelocity(FFrame& Stack, RESULT_DECL);
    void execAddRadialForce(FFrame& Stack, RESULT_DECL);
    void execAddForce(FFrame& Stack, RESULT_DECL);
    void execAddRadialImpulse(FFrame& Stack, RESULT_DECL);
    void execAddImpulse(FFrame& Stack, RESULT_DECL);
};

class ULightComponent : public UActorComponent
{
public:
    void* SceneInfo;
    FMatrix WorldToLight;
    FMatrix LightToWorld;
    FGuid LightGuid;
    FGuid LightmapGuid;
    FLOAT Brightness;
    FColor LightColor;
    class ULightFunction* Function;
    BITFIELD bEnabled : 1;
    BITFIELD AffectCharacters : 1;
    BITFIELD AffectScene : 1;
    BITFIELD CastShadows : 1;
    BITFIELD CastStaticShadows : 1;
    BITFIELD CastDynamicShadows : 1;
    BITFIELD bCastCompositeShadow : 1;
    BITFIELD RequireDynamicShadows : 1;
    BITFIELD bForceDynamicLight : 1;
    BITFIELD UseDirectLightMap : 1;
    BITFIELD bHasLightEverBeenBuiltIntoLightMap : 1;
    BITFIELD bOnlyAffectSameAndSpecifiedLevels : 1;
    TArray<FName> OtherLevelsToAffect;
    FLightingChannelContainer LightingChannels;
    BITFIELD bUseVolumes : 1;
    TArray<class ABrush*> InclusionVolumes;
    TArray<class ABrush*> ExclusionVolumes;
    TArray<void*> InclusionConvexVolumes;
    TArray<void*> ExclusionConvexVolumes;
    BYTE LightAffectsClassification;
    BYTE LightShadowMode;
    FLinearColor ModShadowColor;
    class ULightEnvironmentComponent* LightEnvironment;
    BYTE ShadowProjectionTechnique;
    INT MinShadowResolution;
    INT MaxShadowResolution;

    void execGetDirection(FFrame& Stack, RESULT_DECL);
    void execGetOrigin(FFrame& Stack, RESULT_DECL);
    void execSetLightProperties(FFrame& Stack, RESULT_DECL);
    void execSetEnabled(FFrame& Stack, RESULT_DECL);
};

class UScene : public UObject
{
public:
};

class USurface : public UObject
{
public:
};

class UTexture : public USurface
{
public:
    BITFIELD SRGB : 1;
    BITFIELD RGBE : 1;
    BITFIELD CompressionNoAlpha : 1;
    BITFIELD CompressionNone : 1;
    BITFIELD CompressionNoMipmaps : 1;
    BITFIELD CompressionFullDynamicRange : 1;
    BITFIELD DeferCompression : 1;
    BITFIELD NeverStream : 1;
    FLOAT UnpackMin[4];
    FLOAT UnpackMax[4];
    FUntypedBulkData_Mirror SourceArt;
    BITFIELD bAsyncResourceReleaseHasBeenStarted : 1;
    BYTE CompressionSettings;
    BYTE Filter;
    BYTE LODGroup;
    INT LODBias;
    INT CachedCombinedLODBias;
    FString SourceFilePath;
    FString SourceFileTimestamp;
    void* Resource;
};

class UTexture2D : public UTexture
{
public:
    FIndirectArray_Mirror Mips;
    INT SizeX;
    INT SizeY;
    BYTE Format;
    BYTE AddressX;
    BYTE AddressY;
    BITFIELD bIsStreamable : 1;
    BITFIELD bHasCancelationPending : 1;
    BITFIELD bHasBeenLoadedFromPersistentArchive : 1;
    BITFIELD bForceMiplevelsToBeResident : 1;
    BITFIELD bGlobalForceMipLevelsToBeResident : 1;
    INT RequestedMips;
    INT ResidentMips;
    FThreadSafeCounter PendingMipChangeRequestStatus;
    FTextureLinkedListMirror StreamableTexturesLink;
    INT MipTailBaseIdx;
};

class USpriteComponent : public UPrimitiveComponent
{
public:
    class UTexture2D* Sprite;
    BITFIELD bIsScreenSizeScaled : 1;
    FLOAT ScreenSize;
};

class AInfo : public AActor
{
public:
};

class UActorFactory : public UObject
{
public:
    FString MenuName;
    INT MenuPriority;
    class UClass* NewActorClass;
    BITFIELD bPlaceable : 1;
    FString SpecificGameName;
};

class UActorFactoryAI : public UActorFactory
{
public:
    class UClass* ControllerClass;
    class UClass* PawnClass;
    FString PawnName;
    BITFIELD bGiveDefaultInventory : 1;
    TArray<class UClass*> InventoryList;
    INT TeamIndex;
};

class UActorFactoryAmbientSound : public UActorFactory
{
public:
    class USoundCue* AmbientSoundCue;
};

class UActorFactoryAmbientSoundSimple : public UActorFactory
{
public:
    class USoundNodeWave* SoundNodeWave;
};

class UActorFactoryArchetype : public UActorFactory
{
public:
    class AActor* ArchetypeActor;
};

class UActorFactoryCoverLink : public UActorFactory
{
public:
};

class UActorFactoryDecal : public UActorFactory
{
public:
    class UMaterialInstance* DecalMaterial;
};

class UActorFactoryDynamicSM : public UActorFactory
{
public:
    class UStaticMesh* StaticMesh;
    FVector DrawScale3D;
    BITFIELD bBlockActors : 1;
    BITFIELD bNoEncroachCheck : 1;
    BITFIELD bNotifyRigidBodyCollision : 1;
    BITFIELD bUseHardwarePhysics : 1;
};

class UActorFactoryEmitter : public UActorFactory
{
public:
    class UParticleSystem* ParticleSystem;
    class UClass* GameplayActorClass;
};

class UActorFactoryLight : public UActorFactory
{
public:
};

class UActorFactoryMover : public UActorFactoryDynamicSM
{
public:
};

class UActorFactoryPathNode : public UActorFactory
{
public:
};

class UActorFactoryPhysicsAsset : public UActorFactory
{
public:
    class UPhysicsAsset* PhysicsAsset;
    class USkeletalMesh* SkeletalMesh;
    BITFIELD bStartAwake : 1;
    BITFIELD bDamageAppliesImpulse : 1;
    BITFIELD bNotifyRigidBodyCollision : 1;
    BITFIELD bUseHardwarePhysics : 1;
    FVector InitialVelocity;
    FVector DrawScale3D;
    class UClass* GameplayActorClass;
};

class UActorFactoryPlayerStart : public UActorFactory
{
public:
};

class UActorFactoryRigidBody : public UActorFactoryDynamicSM
{
public:
    BITFIELD bStartAwake : 1;
    BITFIELD bDamageAppliesImpulse : 1;
    BITFIELD bLocalSpaceInitialVelocity : 1;
    BITFIELD bCollideActors : 1;
    BITFIELD bRigidBodyIgnorePawns : 1;
    FVector InitialVelocity;
    class UDistributionVector* AdditionalVelocity;
    class UDistributionVector* InitialAngularVelocity;
    class UClass* GameplayActorClass;
};

class UActorFactorySkeletalMesh : public UActorFactory
{
public:
    class USkeletalMesh* SkeletalMesh;
    class UAnimSet* AnimSet;
    FName AnimSequenceName;
    class UClass* GameplayActorClass;
};

class UActorFactoryStaticMesh : public UActorFactory
{
public:
    class UStaticMesh* StaticMesh;
    FVector DrawScale3D;
};

class UActorFactoryTrigger : public UActorFactory
{
public:
};

class UActorFactoryVehicle : public UActorFactory
{
public:
    class UClass* VehicleClass;
};

class AController : public AActor
{
public:
    class APawn* Pawn;
    class APlayerReplicationInfo* PlayerReplicationInfo;
    INT PlayerNum;
    class AController* NextController;
    BITFIELD bIsPlayer : 1;
    BITFIELD bGodMode : 1;
    BITFIELD bSoaking : 1;
    BITFIELD bSlowerZAcquire : 1;
    BITFIELD bForceStrafe : 1;
    BITFIELD bNotifyPostLanded : 1;
    BITFIELD bNotifyApex : 1;
    BITFIELD bAdvancedTactics : 1;
    BITFIELD bCanDoSpecial : 1;
    BITFIELD bAdjusting : 1;
    BITFIELD bPreparingMove : 1;
    BITFIELD bLOSflag : 1;
    BITFIELD bUsePlayerHearing : 1;
    BITFIELD bNotifyFallingHitWall : 1;
    BITFIELD bForceDesiredRotation : 1;
    BITFIELD bPreciseDestination : 1;
    BITFIELD bSeeFriendly : 1;
    BITFIELD bUsingPathLanes : 1;
    BYTE bFire;
    FLOAT MinHitWall;
    FLOAT MoveTimer;
    class AActor* MoveTarget;
    FVector Destination;
    FVector FocalPoint;
    class AActor* Focus;
    class AActor* GoalList[4];
    FVector AdjustLoc;
    class ANavigationPoint* StartSpot;
    TArray<class ANavigationPoint*> RouteCache;
    class UReachSpec* CurrentPath;
    class UReachSpec* NextRoutePath;
    FVector CurrentPathDir;
    class AActor* RouteGoal;
    FLOAT RouteDist;
    FLOAT LastRouteFind;
    class AInterpActor* PendingMover;
    FLOAT GroundPitchTime;
    FVector ViewX;
    FVector ViewY;
    FVector ViewZ;
    class APawn* ShotTarget;
    class AActor* LastFailedReach;
    FLOAT FailedReachTime;
    FVector FailedReachLocation;
    FLOAT SightCounter;
    FLOAT RespawnPredictionTime;
    class APawn* Enemy;
    class AActor* Target;
    TArray<class APortalTeleporter*> VisiblePortals;
    FLOAT LaneOffset;

    void execStopLatentExecution(FFrame& Stack, RESULT_DECL);
    void execInLatentExecution(FFrame& Stack, RESULT_DECL);
    void execEndClimbLadder(FFrame& Stack, RESULT_DECL);
    void execWaitForLanding(FFrame& Stack, RESULT_DECL);
    void execPickWallAdjust(FFrame& Stack, RESULT_DECL);
    void execActorReachable(FFrame& Stack, RESULT_DECL);
    void execPointReachable(FFrame& Stack, RESULT_DECL);
    void execFindPathToIntercept(FFrame& Stack, RESULT_DECL);
    void execFindRandomDest(FFrame& Stack, RESULT_DECL);
    void execFindPathTowardNearest(FFrame& Stack, RESULT_DECL);
    void execFindPathToward(FFrame& Stack, RESULT_DECL);
    void execFindPathTo(FFrame& Stack, RESULT_DECL);
    void execFinishRotation(FFrame& Stack, RESULT_DECL);
    void execMoveToward(FFrame& Stack, RESULT_DECL);
    void execMoveTo(FFrame& Stack, RESULT_DECL);
    void execPickTarget(FFrame& Stack, RESULT_DECL);
    void execCanSeeByPoints(FFrame& Stack, RESULT_DECL);
    void execCanSee(FFrame& Stack, RESULT_DECL);
    void execLineOfSightTo(FFrame& Stack, RESULT_DECL);
    void execBeyondFogDistance(FFrame& Stack, RESULT_DECL);
    void execRouteCache_RemoveIndex(FFrame& Stack, RESULT_DECL);
    void execRouteCache_RemoveItem(FFrame& Stack, RESULT_DECL);
    void execRouteCache_InsertItem(FFrame& Stack, RESULT_DECL);
    void execRouteCache_AddItem(FFrame& Stack, RESULT_DECL);
    void execRouteCache_Empty(FFrame& Stack, RESULT_DECL);
    void execIsLocalPlayerController(FFrame& Stack, RESULT_DECL);
};

class UCylinderComponent : public UPrimitiveComponent
{
public:
    FLOAT CollisionHeight;
    FLOAT CollisionRadius;

    void execSetSize(FFrame& Stack, RESULT_DECL);
};

class APlayerController : public AController
{
public:
    class UPlayer* Player;
    class ACamera* PlayerCamera;
    class UClass* CameraClass;
    class UClass* PlayerOwnerDataStoreClass;
    class UPlayerOwnerDataStore* CurrentPlayerData;
    class UUIDataStore_PlayerSettings* CurrentPlayerSettings;
    BITFIELD bFrozen : 1;
    BITFIELD bPressedJump : 1;
    BITFIELD bDoubleJump : 1;
    BITFIELD bUpdatePosition : 1;
    BITFIELD bUpdating : 1;
    BITFIELD bNeverSwitchOnPickup : 1;
    BITFIELD bCheatFlying : 1;
    BITFIELD bCameraPositionLocked : 1;
    BITFIELD bShortConnectTimeOut : 1;
    BITFIELD bPendingDestroy : 1;
    BITFIELD bWasSpeedHack : 1;
    BITFIELD bWasSaturated : 1;
    BITFIELD bDynamicNetSpeed : 1;
    BITFIELD bAimingHelp : 1;
    BITFIELD bCinematicMode : 1;
    BITFIELD bCinemaDisableInputMove : 1;
    BITFIELD bCinemaDisableInputLook : 1;
    BITFIELD bReplicateAllPawns : 1;
    BITFIELD bIsUsingStreamingVolumes : 1;
    BITFIELD bIsExternalUIOpen : 1;
    BITFIELD bIsControllerConnected : 1;
    BITFIELD bCheckSoundOcclusion : 1;
    FLOAT MaxResponseTime;
    FLOAT WaitDelay;
    class APawn* AcknowledgedPawn;
    BYTE DoubleClickDir;
    BYTE bIgnoreMoveInput;
    BYTE bIgnoreLookInput;
    BYTE bRun;
    BYTE bDuck;
    class AActor* ViewTarget;
    class APlayerReplicationInfo* RealViewTarget;
    FLOAT FOVAngle;
    FLOAT DesiredFOV;
    FLOAT DefaultFOV;
    FLOAT LODDistanceFactor;
    FRotator TargetViewRotation;
    FLOAT TargetEyeHeight;
    FRotator BlendedTargetViewRotation;
    class AHUD* myHUD;
    class UClass* SavedMoveClass;
    class ASavedMove* SavedMoves;
    class ASavedMove* FreeMoves;
    class ASavedMove* PendingMove;
    FVector LastAckedAccel;
    FLOAT CurrentTimeStamp;
    FLOAT LastUpdateTime;
    FLOAT ServerTimeStamp;
    FLOAT TimeMargin;
    FLOAT ClientUpdateTime;
    FLOAT MaxTimeMargin;
    FLOAT LastActiveTime;
    INT ClientCap;
    FLOAT DynamicPingThreshold;
    FLOAT LastPingUpdate;
    FLOAT OldPing;
    FLOAT LastSpeedHackLog;
    FClientAdjustment PendingAdjustment;
    FString ProgressMessage[2];
    FColor ProgressColor[2];
    FLOAT ProgressTimeOut;
    FString QuickSaveString;
    FString NoPauseMessage;
    FString ViewingFrom;
    FString OwnCamera;
    INT GroundPitch;
    FVector OldFloor;
    class UCheatManager* CheatManager;
    class UClass* CheatClass;
    class UPlayerInput* PlayerInput;
    class UClass* InputClass;
    FVector FailedPathStart;
    class UCylinderComponent* CylinderComponent;
    FString ForceFeedbackManagerClassName;
    class UForceFeedbackManager* ForceFeedbackManager;
    TArray<class UInteraction*> Interactions;
    TArray<FUniqueNetId> VoiceMuteList;
    TArray<FUniqueNetId> GameplayVoiceMuteList;
    TArray<FUniqueNetId> VoicePacketFilter;
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface VoiceInterface;
    class UUIDataStore_OnlinePlayerData* OnlinePlayerData;
    FLOAT InteractDistance;
    TArray<FInputMatchRequest> InputRequests;
    FLOAT LastBroadcastTime;
    FString LastBroadcastString[4];
    TArray<FName> PendingMapChangeLevelNames;
    class AReplicationInfo* MyCoverReplicator;
    FScriptDelegate __CanUnpause__Delegate;

    void execIsShowingSubtitles(FFrame& Stack, RESULT_DECL);
    void execSetShowSubtitles(FFrame& Stack, RESULT_DECL);
    void execGetPlayerControllerFromNetId(FFrame& Stack, RESULT_DECL);
    void execIsPlayerMuted(FFrame& Stack, RESULT_DECL);
    void execClientFlushLevelStreaming(FFrame& Stack, RESULT_DECL);
    void execServerUpdateLevelVisibility(FFrame& Stack, RESULT_DECL);
    void execClientUpdateLevelStreamingStatus(FFrame& Stack, RESULT_DECL);
    void execGetViewTarget(FFrame& Stack, RESULT_DECL);
    void execSetViewTarget(FFrame& Stack, RESULT_DECL);
    void execHasClientLoadedCurrentWorld(FFrame& Stack, RESULT_DECL);
    void execServerNotifyLoadedWorld(FFrame& Stack, RESULT_DECL);
    void execFindStairRotation(FFrame& Stack, RESULT_DECL);
    void execCheckSpeedHack(FFrame& Stack, RESULT_DECL);
    void execServerValidationResponse(FFrame& Stack, RESULT_DECL);
    void execClientValidate(FFrame& Stack, RESULT_DECL);
    void execSetAudioGroupVolume(FFrame& Stack, RESULT_DECL);
    void execSetAllowMatureLanguage(FFrame& Stack, RESULT_DECL);
    void execPasteFromClipboard(FFrame& Stack, RESULT_DECL);
    void execCopyToClipboard(FFrame& Stack, RESULT_DECL);
    void execGetDefaultURL(FFrame& Stack, RESULT_DECL);
    void execUpdateURL(FFrame& Stack, RESULT_DECL);
    void execClientTravel(FFrame& Stack, RESULT_DECL);
    void execGetServerNetworkAddress(FFrame& Stack, RESULT_DECL);
    void execGetPlayerNetworkAddress(FFrame& Stack, RESULT_DECL);
    void execSetNetSpeed(FFrame& Stack, RESULT_DECL);
};

class UMusicTrackDataStructures : public UObject
{
public:
};

class UReachSpec : public UObject
{
public:
    void* NavOctreeObject;
    INT Distance;
    class ANavigationPoint* Start;
    FNavReference End;
    INT CollisionRadius;
    INT CollisionHeight;
    INT reachFlags;
    INT MaxLandingVelocity;
    BYTE bPruned;
    BYTE PathColorIndex;
    BITFIELD bAddToNavigationOctree : 1;
    BITFIELD bCanCutCorners : 1;
    BITFIELD bSkipPrune : 1;
    FName ForcedPathSizeName;
    class AActor* BlockedBy;
};

class UAdvancedReachSpec : public UReachSpec
{
public:

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class AAIController : public AController
{
public:
    BITFIELD bHunting : 1;
    BITFIELD bAdjustFromWalls : 1;
    BITFIELD bReverseScriptedRoute : 1;
    FLOAT Skill;
    class AActor* ScriptedMoveTarget;
    class ARoute* ScriptedRoute;
    INT ScriptedRouteIndex;
    class AActor* ScriptedFocus;
};

class AKeypoint : public AActor
{
public:
};

class UAudioComponent : public UActorComponent
{
public:
    class USoundCue* SoundCue;
    class USoundNode* CueFirstNode;
    TArray<FAudioComponentParam> InstanceParameters;
    BITFIELD bUseOwnerLocation : 1;
    BITFIELD bAutoPlay : 1;
    BITFIELD bAutoDestroy : 1;
    BITFIELD bStopWhenOwnerDestroyed : 1;
    BITFIELD bFinished : 1;
    BITFIELD bNonRealtime : 1;
    BITFIELD bWasPlaying : 1;
    BITFIELD bAllowSpatialization : 1;
    BITFIELD bWasFlushed : 1;
    BITFIELD bShouldRemainActiveIfDropped : 1;
    BITFIELD bCurrentIsMusic : 1;
    BITFIELD bCurrentNoReverb : 1;
    TArray<void*> WaveInstances;
    TArray<BYTE> SoundNodeData;
    FScriptMap SoundNodeOffsetMap;
    FMultiMap_Mirror SoundNodeWaveMap;
    FMultiMap_Mirror SoundNodeResetWaveMap;
    void* Listener;
    FLOAT PlaybackTime;
    FVector Location;
    FVector ComponentLocation;
    FLOAT SubtitlePriority;
    BITFIELD bSuppressSubtitles : 1;
    FLOAT FadeInStartTime;
    FLOAT FadeInStopTime;
    FLOAT FadeInTargetVolume;
    FLOAT FadeOutStartTime;
    FLOAT FadeOutStopTime;
    FLOAT FadeOutTargetVolume;
    FLOAT AdjustVolumeStartTime;
    FLOAT AdjustVolumeStopTime;
    FLOAT AdjustVolumeTargetVolume;
    FLOAT CurrAdjustVolumeTargetVolume;
    class USoundNode* CurrentNotifyBufferFinishedHook;
    FVector CurrentLocation;
    FLOAT CurrentVolume;
    FLOAT CurrentPitch;
    INT CurrentUseSpatialization;
    INT CurrentUseSeamlessLooping;
    FLOAT CurrentVolumeMultiplier;
    FLOAT CurrentPriorityMultiplier;
    FLOAT CurrentPitchMultiplier;
    FLOAT CurrentVoiceCenterChannelVolume;
    FLOAT CurrentVoiceRadioVolume;
    INT CurrentSoundModeVoice;
    FLOAT VolumeMultiplier;
    FLOAT PitchMultiplier;
    FLOAT PriorityMultiplier;
    class UDrawSoundRadiusComponent* PreviewSoundRadius;
    FScriptDelegate __OnAudioFinished__Delegate;

    void execSetWaveParameter(FFrame& Stack, RESULT_DECL);
    void execSetFloatParameter(FFrame& Stack, RESULT_DECL);
    void execAdjustVolume(FFrame& Stack, RESULT_DECL);
    void execFadeOut(FFrame& Stack, RESULT_DECL);
    void execFadeIn(FFrame& Stack, RESULT_DECL);
    void execStop(FFrame& Stack, RESULT_DECL);
    void execPlay(FFrame& Stack, RESULT_DECL);
};

class AAmbientSound : public AKeypoint
{
public:
    BITFIELD bAutoPlay : 1;
    BITFIELD bIsPlaying : 1;
    class UAudioComponent* AudioComponent;
};

class UDrawSphereComponent : public UPrimitiveComponent
{
public:
    FColor SphereColor;
    class UMaterial* SphereMaterial;
    FLOAT SphereRadius;
    INT SphereSides;
    BITFIELD bDrawWireSphere : 1;
    BITFIELD bDrawLitSphere : 1;
};

class UDrawSoundRadiusComponent : public UDrawSphereComponent
{
public:
};

class USoundCue : public UObject
{
public:
    FName SoundGroup;
    class USoundNode* FirstNode;
    FScriptMap EditorData;
    FLOAT MaxAudibleDistance;
    FLOAT VolumeMultiplier;
    FLOAT PitchMultiplier;
    class UFaceFXAnimSet* FaceFXAnimSetRef;
    FString FaceFXGroupName;
    FString FaceFXAnimName;
    INT MaxConcurrentPlayCount;
    INT CurrentPlayCount;

    void execGetCueDuration(FFrame& Stack, RESULT_DECL);
};

class USoundNode : public UObject
{
public:
    INT NodeUpdateHint;
    TArray<class USoundNode*> ChildNodes;
};

class UDistributionFloatUniform : public UDistributionFloat
{
public:
    FLOAT Min;
    FLOAT Max;
};

class USoundNodeAttenuation : public USoundNode
{
public:
    BYTE DistanceModel;
    FRawDistributionFloat MinRadius;
    FRawDistributionFloat MaxRadius;
    BITFIELD bSpatialize : 1;
    BITFIELD bAttenuate : 1;
};

class USoundNodeAmbient : public USoundNode
{
public:
    BYTE DistanceModel;
    FRawDistributionFloat MinRadius;
    FRawDistributionFloat MaxRadius;
    BITFIELD bSpatialize : 1;
    BITFIELD bAttenuate : 1;
    class USoundNodeWave* Wave;
    FRawDistributionFloat VolumeModulation;
    FRawDistributionFloat PitchModulation;
};

class AAmbientSoundSimple : public AAmbientSound
{
public:
    class USoundNodeAmbient* AmbientProperties;
    class USoundCue* SoundCueInstance;
    class USoundNodeAmbient* SoundNodeInstance;
};

class USoundNodeAmbientNonLoop : public USoundNodeAmbient
{
public:
    FRawDistributionFloat DelayTime;
    TArray<FAmbientSoundSlot> SoundSlots;
};

class AAmbientSoundNonLoop : public AAmbientSoundSimple
{
public:
};

class UAnimSequence : public UObject
{
public:
    FName SequenceName;
    TArray<FAnimNotifyEvent> Notifies;
    FLOAT SequenceLength;
    INT NumFrames;
    FLOAT RateScale;
    TArray<FRawAnimSequenceTrack> RawAnimData;
    TArray<FTranslationTrack> TranslationData;
    TArray<FRotationTrack> RotationData;
    class UAnimationCompressionAlgorithm* CompressionScheme;
    BYTE TranslationCompressionFormat;
    BYTE RotationCompressionFormat;
    TArray<BYTE> CompressedByteStream;
    TArray<INT> CompressedTrackOffsets;
};

class UAnimationCompressionAlgorithm : public UObject
{
public:
    FString Description;
    BITFIELD bNeedsSkeleton : 1;
    BYTE TranslationCompressionFormat;
    BYTE RotationCompressionFormat;
};

class UAnimationCompressionAlgorithm_BitwiseCompressOnly : public UAnimationCompressionAlgorithm
{
public:
};

class UAnimationCompressionAlgorithm_RemoveEverySecondKey : public UAnimationCompressionAlgorithm
{
public:
    INT MinKeys;
    BITFIELD bStartAtSecondKey : 1;
};

class UAnimationCompressionAlgorithm_RemoveTrivialKeys : public UAnimationCompressionAlgorithm
{
public:
    FLOAT MaxPosDiff;
    FLOAT MaxAngleDiff;
};

class UAnimationCompressionAlgorithm_RevertToRaw : public UAnimationCompressionAlgorithm
{
public:
};

class UAnimNodeBlendBase : public UAnimNode
{
public:
    TArray<FAnimBlendChild> Children;
    BITFIELD bFixNumChildren : 1;
};

class UAnimNodeAimOffset : public UAnimNodeBlendBase
{
public:
    FVector2D Aim;
    FVector2D AngleOffset;
    BITFIELD bForceAimDir : 1;
    BITFIELD bBakeFromAnimations : 1;
    BYTE ForcedAimDir;
    TArray<BYTE> RequiredBones;
    TArray<FMatrix> BoneTM;
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    TArray<FAimComponent> AimComponents;
    FName AnimName_LU;
    FName AnimName_LC;
    FName AnimName_LD;
    FName AnimName_CU;
    FName AnimName_CC;
    FName AnimName_CD;
    FName AnimName_RU;
    FName AnimName_RC;
    FName AnimName_RD;
    TArray<FAimOffsetProfile> Profiles;
    INT CurrentProfileIndex;

    void execSetActiveProfileByIndex(FFrame& Stack, RESULT_DECL);
    void execSetActiveProfileByName(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlend : public UAnimNodeBlendBase
{
public:
    FLOAT Child2Weight;
    FLOAT Child2WeightTarget;
    FLOAT BlendTimeToGo;

    void execSetBlendTarget(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlendByAim : public UAnimNodeBlendBase
{
public:
    FVector2D Aim;
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    FVector2D AngleOffset;
    FVector2D PreviousAim;
    BITFIELD bInitialized : 1;
    FName AnimName_LU;
    FName AnimName_LC;
    FName AnimName_LD;
    FName AnimName_CU;
    FName AnimName_CC;
    FName AnimName_CD;
    FName AnimName_RU;
    FName AnimName_RC;
    FName AnimName_RD;
    class UAnimNodeSequence* SeqNode1;
    class UAnimNodeSequence* SeqNode2;
    class UAnimNodeSequence* SeqNode3;
    class UAnimNodeSequence* SeqNode4;
};

class UAnimNodeBlendList : public UAnimNodeBlendBase
{
public:
    TArray<FLOAT> TargetWeight;
    FLOAT BlendTimeToGo;
    INT ActiveChildIndex;
    BITFIELD bPlayActiveChild : 1;

    void execSetActiveChild(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlendByBase : public UAnimNodeBlendList
{
public:
    BYTE Type;
    FName ActorTag;
    class UClass* ActorClass;
};

class UAnimNodeBlendByPhysics : public UAnimNodeBlendList
{
public:
};

class UAnimNodeBlendByPosture : public UAnimNodeBlendList
{
public:
};

class UAnimNodeBlendBySpeed : public UAnimNodeBlendList
{
public:
    FLOAT Speed;
    INT LastChannel;
    FLOAT BlendUpTime;
    FLOAT BlendDownTime;
    FLOAT BlendDownPerc;
    TArray<FLOAT> Constraints;
    BITFIELD bUseAcceleration : 1;
};

class UAnimNodeBlendDirectional : public UAnimNodeBlendBase
{
public:
    FLOAT DirDegreesPerSecond;
    FLOAT DirAngle;
};

class UAnimNodeBlendMultiBone : public UAnimNodeBlendBase
{
public:
    TArray<FChildBoneBlendInfo> BlendTargetList;
    TArray<BYTE> SourceRequiredBones;

    void execSetTargetStartBone(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlendPerBone : public UAnimNodeBlend
{
public:
    BITFIELD bForceLocalSpaceBlend : 1;
    TArray<FName> BranchStartBoneName;
    TArray<FLOAT> Child2PerBoneWeight;
    TArray<BYTE> LocalToCompReqBones;
    TArray<FMatrix> Child1CompSpace;
    TArray<FMatrix> Child2CompSpace;
    TArray<FMatrix> ResultCompSpace;
};

class UAnimNodeCrossfader : public UAnimNodeBlend
{
public:
    FName DefaultAnimSeqName;
    BITFIELD bDontBlendOutOneShot : 1;
    FLOAT PendingBlendOutTimeOneShot;

    void execGetActiveChild(FFrame& Stack, RESULT_DECL);
    void execGetAnimName(FFrame& Stack, RESULT_DECL);
    void execBlendToLoopingAnim(FFrame& Stack, RESULT_DECL);
    void execPlayOneShotAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeMirror : public UAnimNodeBlendBase
{
public:
    BITFIELD bEnableMirroring : 1;
};

class UAnimNodePlayCustomAnim : public UAnimNodeBlend
{
public:
    BITFIELD bIsPlayingCustomAnim : 1;
    FLOAT CustomPendingBlendOutTime;

    void execStopCustomAnim(FFrame& Stack, RESULT_DECL);
    void execPlayCustomAnimByDuration(FFrame& Stack, RESULT_DECL);
    void execPlayCustomAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeSequence : public UAnimNode
{
public:
    FName AnimSeqName;
    FLOAT Rate;
    BITFIELD bPlaying : 1;
    BITFIELD bLooping : 1;
    BITFIELD bNoNotifies : 1;
    BITFIELD bCauseActorAnimEnd : 1;
    BITFIELD bCauseActorAnimPlay : 1;
    BITFIELD bZeroRootRotation : 1;
    BITFIELD bIsIssuingNotifies : 1;
    BITFIELD bForceAlwaysSlave : 1;
    BITFIELD bShowTimeLineSlider : 1;
    FLOAT CurrentTime;
    FLOAT NotifyWeightThreshold;
    class UAnimSequence* AnimSeq;
    INT AnimLinkupIndex;
    FName SynchGroupName;
    FLOAT SynchPosOffset;
    class UTexture2D* DebugTrack;
    class UTexture2D* DebugCarat;
    BYTE RootBoneOption[3];
    BYTE RootRotationOption[3];
    FLOAT PreviousTime;

    void execGetTimeLeft(FFrame& Stack, RESULT_DECL);
    void execGetAnimPlaybackLength(FFrame& Stack, RESULT_DECL);
    void execGetGlobalPlayRate(FFrame& Stack, RESULT_DECL);
    void execGetNormalizedPosition(FFrame& Stack, RESULT_DECL);
    void execSetPosition(FFrame& Stack, RESULT_DECL);
    void execSetAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeRandom : public UAnimNodeBlendList
{
public:
    TArray<FRandomAnimInfo> RandomInfo;
};

class UAnimNodeScalePlayRate : public UAnimNodeBlendBase
{
public:
    FLOAT ScaleByValue;
};

class UAnimNodeScaleRateBySpeed : public UAnimNodeScalePlayRate
{
public:
    FLOAT BaseSpeed;
};

class UAnimNodeSequenceBlendBase : public UAnimNodeSequence
{
public:
    TArray<FAnimBlendInfo> Anims;
};

class UAnimNodeSlot : public UAnimNodeBlendBase
{
public:
};

class UAnimNodeSynch : public UAnimNodeBlendBase
{
public:
    TArray<FSynchGroup> Groups;

    void execSetGroupRateScale(FFrame& Stack, RESULT_DECL);
    void execGetRelativePosition(FFrame& Stack, RESULT_DECL);
    void execForceRelativePosition(FFrame& Stack, RESULT_DECL);
    void execGetMasterNodeOfGroup(FFrame& Stack, RESULT_DECL);
    void execRemoveNodeFromGroup(FFrame& Stack, RESULT_DECL);
    void execAddNodeToGroup(FFrame& Stack, RESULT_DECL);
};

class UAnimNotify : public UObject
{
public:
};

class UAnimNotify_Footstep : public UAnimNotify
{
public:
    INT FootDown;
};

class UAnimNotify_Scripted : public UAnimNotify
{
public:
};

class UAnimNotify_Script : public UAnimNotify
{
public:
    FName NotifyName;
};

class UAnimNotify_Sound : public UAnimNotify
{
public:
    class USoundCue* SoundCue;
    BITFIELD bFollowActor : 1;
    FName BoneName;
};

class UAnimSet : public UObject
{
public:
    BITFIELD bAnimRotationOnly : 1;
    TArray<FName> TrackBoneNames;
    TArray<class UAnimSequence*> Sequences;
    TArray<FAnimSetMeshLinkup> LinkupCache;
    TArray<FName> UseTranslationBoneNames;
    FName PreviewSkelMeshName;
};

class UAnimTree : public UAnimNodeBlendBase
{
public:
    TArray<class UMorphNodeBase*> RootMorphNodes;
    TArray<FSkelControlListHead> SkelControlLists;
    INT MorphConnDrawY;
    BITFIELD bBeingEdited : 1;
    FLOAT PreviewPlayRate;
    class USkeletalMesh* PreviewSkelMesh;
    class USkeletalMesh* SocketSkelMesh;
    class UStaticMesh* SocketStaticMesh;
    FName SocketName;
    TArray<FName> PrioritizedSkelBranches;
    TArray<BYTE> PriorityList;
    TArray<class UAnimSet*> PreviewAnimSets;
    TArray<class UMorphTargetSet*> PreviewMorphSets;
    FVector PreviewCamPos;
    FRotator PreviewCamRot;
    FVector PreviewFloorPos;
    INT PreviewFloorYaw;

    void execFindMorphNode(FFrame& Stack, RESULT_DECL);
    void execFindSkelControl(FFrame& Stack, RESULT_DECL);
};

class UArrowComponent : public UPrimitiveComponent
{
public:
    FColor ArrowColor;
    FLOAT ArrowSize;
};

class UAudioDevice : public USubsystem
{
public:
    INT MaxChannels;
    TArray<class UAudioComponent*> AudioComponents;
    TArray<void*> Sources;
    TArray<void*> FreeSources;
    FDynamicMap_Mirror WaveInstanceSourceMap;
    INT bLastRealtime;
    INT bRestartFlushedSounds;
    TArray<FListenerStruct> Listeners;
    QWORD CurrentTick;
    FMap_Mirror NameToSoundGroupMap;
    FMap_Mirror NameToPropagatedSoundGroupPropertiesMap;
    TArray<FSoundGroup> SoundGroups;
    FReverbSettings CurrentReverbSettings;
    FReverbSettings PreviousReverbSettings;
};

class ABrush : public AActor
{
public:
    BYTE CsgOper;
    FColor BrushColor;
    INT PolyFlags;
    BITFIELD bColored : 1;
    class UModel* Brush;
    class UBrushComponent* BrushComponent;
    TArray<FGeomSelection> SavedSelections;
};

class AVolume : public ABrush
{
public:
    class AActor* AssociatedActor;
    INT LocationPriority;
    FString LocationName;
    BITFIELD bForcePawnWalk : 1;
    BITFIELD bProcessAllActors : 1;

    void execEncompasses(FFrame& Stack, RESULT_DECL);
};

class AReverbVolume : public AVolume
{
public:
    FLOAT Priority;
    FReverbSettings Settings;
    class AReverbVolume* NextLowerPriorityVolume;
};

class UPathRenderingComponent : public UPrimitiveComponent
{
public:
};

class ANavigationPoint : public AActor
{
public:
    BITFIELD bEndPoint : 1;
    BITFIELD bTransientEndPoint : 1;
    BITFIELD bHideEditorPaths : 1;
    BITFIELD bCanReach : 1;
    BITFIELD bAlreadyVisited : 1;
    FNavigationOctreeObject NavOctreeObject;
    BITFIELD bBlocked : 1;
    BITFIELD bPropagatesSound : 1;
    BITFIELD bOneWayPath : 1;
    BITFIELD bNeverUseStrafing : 1;
    BITFIELD bAlwaysUseStrafing : 1;
    BITFIELD bForceNoStrafing : 1;
    BITFIELD bAutoBuilt : 1;
    BITFIELD bSpecialMove : 1;
    BITFIELD bNoAutoConnect : 1;
    BITFIELD bNotBased : 1;
    BITFIELD bPathsChanged : 1;
    BITFIELD bDestinationOnly : 1;
    BITFIELD bSourceOnly : 1;
    BITFIELD bSpecialForced : 1;
    BITFIELD bMustBeReachable : 1;
    BITFIELD bBlockable : 1;
    BITFIELD bFlyingPreferred : 1;
    BITFIELD bMayCausePain : 1;
    BITFIELD bVehicleDestination : 1;
    BITFIELD bMakeSourceOnly : 1;
    BITFIELD bMergeable : 1;
    BITFIELD bMustTouchToReach : 1;
    BITFIELD bBuildLongPaths : 1;
    BITFIELD bBlockedForVehicles : 1;
    BITFIELD bHasCrossLevelPaths : 1;
    TArray<class UReachSpec*> PathList;
    TArray<FNavReference> EditorProscribedPaths;
    TArray<FNavReference> EditorForcedPaths;
    INT visitedWeight;
    INT bestPathWeight;
    class ANavigationPoint* nextNavigationPoint;
    class ANavigationPoint* nextOrdered;
    class ANavigationPoint* prevOrdered;
    class ANavigationPoint* previousPath;
    INT Cost;
    INT ExtraCost;
    INT TransientCost;
    INT FearCost;
    INT PathCost;
    class ADroppedPickup* InventoryCache;
    FLOAT InventoryDist;
    FLOAT LastDetourWeight;
    class UCylinderComponent* CylinderComponent;
    class AObjective* NearestObjective;
    FLOAT ObjectiveDistance;
    FCylinder MaxPathSize;
    FCylinder NavOctreeSize;
    FGuid NavGuid;
    class USpriteComponent* GoodSprite;
    class USpriteComponent* BadSprite;
    INT NetworkID;
    class APawn* AnchoredPawn;
    FLOAT LastAnchoredPawnTime;

    void execGetAllNavInRadius(FFrame& Stack, RESULT_DECL);
    void execCanTeleport(FFrame& Stack, RESULT_DECL);
    void execGetReachSpecTo(FFrame& Stack, RESULT_DECL);
};

class ALadder : public ANavigationPoint
{
public:
    class ALadderVolume* MyLadder;
    class ALadder* LadderList;
};

class AAutoLadder : public ALadder
{
public:
};

class UKMeshProps : public UObject
{
public:
    FVector COMNudge;
    FKAggregateGeom AggGeom;
};

class UBrushComponent : public UPrimitiveComponent
{
public:
    class UModel* Brush;
    FKAggregateGeom BrushAggGeom;
    void* BrushPhysDesc;
    FKCachedConvexData_Mirror CachedPhysBrushData;
    INT CachedPhysBrushDataVersion;
};

class ABlockingVolume : public AVolume
{
public:
    BITFIELD bClampFluid : 1;
};

class UPostProcessEffect : public UObject
{
public:
    BITFIELD bShowInEditor : 1;
    BITFIELD bShowInGame : 1;
    BITFIELD bUseWorldSettings : 1;
    FName EffectName;
    INT NodePosY;
    INT NodePosX;
    INT DrawWidth;
    INT DrawHeight;
    INT OutDrawY;
    INT InDrawY;
    BYTE SceneDPG;
};

class UBloomEffect : public UPostProcessEffect
{
public:
};

class UBookMark : public UObject
{
public:
    FVector Location;
    FRotator Rotation;
};

class UDOFEffect : public UPostProcessEffect
{
public:
    FLOAT FalloffExponent;
    FLOAT BlurKernelSize;
    FLOAT MaxNearBlurAmount;
    FLOAT MaxFarBlurAmount;
    FColor ModulateBlurColor;
    BYTE FocusType;
    FLOAT FocusInnerRadius;
    FLOAT FocusDistance;
    FVector FocusPosition;
};

class APostProcessVolume : public AVolume
{
public:
    FLOAT Priority;
    FPostProcessSettings Settings;
    class APostProcessVolume* NextLowerPriorityVolume;
};

class ACamera : public AActor
{
public:
    class APlayerController* PCOwner;
    FName CameraStyle;
    FLOAT DefaultFOV;
    BITFIELD bLockedFOV : 1;
    BITFIELD bConstrainAspectRatio : 1;
    BITFIELD bEnableFading : 1;
    BITFIELD bCamOverridePostProcess : 1;
    BITFIELD bEnableColorScaling : 1;
    BITFIELD bEnableColorScaleInterp : 1;
    FLOAT LockedFOV;
    FLOAT ConstrainedAspectRatio;
    FLOAT DefaultAspectRatio;
    FColor FadeColor;
    FLOAT FadeAmount;
    FPostProcessSettings CamPostProcessSettings;
    FVector ColorScale;
    FVector DesiredColorScale;
    FVector OriginalColorScale;
    FLOAT ColorScaleInterpDuration;
    FLOAT ColorScaleInterpStartTime;
    TArray<class AActor*> HiddenActors;
    FTCameraCache CameraCache;
    FTViewTarget ViewTarget;
    FTViewTarget PendingViewTarget;
    FLOAT BlendTimeToGo;
    FLOAT BlendLength;
    TArray<class UCameraModifier*> ModifierList;
    FLOAT FreeCamDistance;
    FVector FreeCamOffset;

    void execSetViewTarget(FFrame& Stack, RESULT_DECL);
    void execCheckViewTarget(FFrame& Stack, RESULT_DECL);
};

class UMeshComponent : public UPrimitiveComponent
{
public:
    TArray<class UMaterialInstance*> Materials;

    void execSetMaterial(FFrame& Stack, RESULT_DECL);
    void execGetMaterial(FFrame& Stack, RESULT_DECL);
};

class UStaticMeshComponent : public UMeshComponent
{
public:
    INT ForcedLodModel;
    INT PreviousLODLevel;
    class UStaticMesh* StaticMesh;
    FColor WireframeColor;
    BITFIELD bIsOwnerAStaticMeshActor : 1;
    BITFIELD bIgnoreInstanceForTextureStreaming : 1;
    BITFIELD bOverrideLightMapResolution : 1;
    INT OverriddenLightMapResolution;
    INT SubDivisionStepSize;
    INT MinSubDivisions;
    INT MaxSubDivisions;
    BITFIELD bUseSubDivisions : 1;
    TArray<FGuid> IrrelevantLights;
    TArray<FStaticMeshComponentLODInfo> LODData;

    void execSetStaticMesh(FFrame& Stack, RESULT_DECL);
};

class UDrawFrustumComponent : public UPrimitiveComponent
{
public:
    FColor FrustumColor;
    FLOAT FrustumAngle;
    FLOAT FrustumAspectRatio;
    FLOAT FrustumStartDist;
    FLOAT FrustumEndDist;
    class UTexture* Texture;
};

class ACameraActor : public AActor
{
public:
    BITFIELD bConstrainAspectRatio : 1;
    BITFIELD bCamOverridePostProcess : 1;
    FLOAT AspectRatio;
    FLOAT FOVAngle;
    FPostProcessSettings CamOverridePostProcess;
    class UDrawFrustumComponent* DrawFrustum;
    class UStaticMeshComponent* MeshComp;
};

class UCameraConeComponent : public UPrimitiveComponent
{
public:
};

class UCameraMode : public UObject
{
public:
};

class UCameraModifier : public UObject
{
public:
    BITFIELD bDisabled : 1;
    BITFIELD bPendingDisable : 1;
    BITFIELD bDebug : 1;
    class ACamera* CameraOwner;
};

class UFont : public UObject
{
public:
    TArray<FFontCharacter> Characters;
    TArray<class UTexture2D*> Textures;
    FScriptMap CharRemap;
    INT IsRemapped;
    INT Kerning;

    void execGetScalingFactor(FFrame& Stack, RESULT_DECL);
    void execGetResolutionPageIndex(FFrame& Stack, RESULT_DECL);
};

class UCanvas : public UObject
{
public:
    class UFont* Font;
    FLOAT SpaceX;
    FLOAT SpaceY;
    FLOAT OrgX;
    FLOAT OrgY;
    FLOAT ClipX;
    FLOAT ClipY;
    FLOAT CurX;
    FLOAT CurY;
    FLOAT CurYL;
    FColor DrawColor;
    BITFIELD bCenter : 1;
    BITFIELD bNoSmooth : 1;
    INT SizeX;
    INT SizeY;
    void* Canvas;
    void* SceneView;
    FPlane ColorModulate;
    class UTexture2D* DefaultTexture;

    void execProject(FFrame& Stack, RESULT_DECL);
    void execDrawTextClipped(FFrame& Stack, RESULT_DECL);
    void execDrawText(FFrame& Stack, RESULT_DECL);
    void execTextSize(FFrame& Stack, RESULT_DECL);
    void execStrLen(FFrame& Stack, RESULT_DECL);
    void execDrawMaterialTile(FFrame& Stack, RESULT_DECL);
    void execDrawTile(FFrame& Stack, RESULT_DECL);
};

class ACarriedObject : public AActor
{
public:
    class ANavigationPoint* LastAnchor;
    FLOAT LastValidAnchorTime;
};

class UCeilingReachSpec : public UReachSpec
{
public:

    void execAdjustedCostFor(FFrame& Stack, RESULT_DECL);
};

class UCheatManager : public UObject
{
public:
};

class AClipMarker : public AKeypoint
{
public:
};

class UCodecMovie : public UObject
{
public:
    FLOAT PlaybackDuration;
};

class UCodecMovieFallback : public UCodecMovie
{
public:
    FLOAT CurrentTime;
};

class UUIRoot : public UObject
{
public:
};

class UInteraction : public UUIRoot
{
public:
    FScriptDelegate __OnInitialize__Delegate;

    void execInputChar(FFrame& Stack, RESULT_DECL);
    void execInputAxis(FFrame& Stack, RESULT_DECL);
    void execInputKey(FFrame& Stack, RESULT_DECL);
};

class UConsole : public UInteraction
{
public:
    class ULocalPlayer* ConsoleTargetPlayer;
    class UUIScene* LargeConsoleScene;
    class UUIScene* MiniConsoleScene;
    class UUILabel* ConsoleBufferText;
    class UConsoleEntry* MiniConsoleInput;
    class UConsoleEntry* LargeConsoleInput;
    class UTexture2D* DefaultTexture_Black;
    class UTexture2D* DefaultTexture_White;
    FName ConsoleKey;
    FName TypeKey;
    INT MaxScrollbackSize;
    TArray<FString> Scrollback;
    INT SBHead;
    INT SBPos;
    INT HistoryTop;
    INT HistoryBot;
    INT HistoryCur;
    FString History[16];
    FString TypedStr;
    INT TypedStrPos;
    BITFIELD bIgnoreKeys : 1;
    BITFIELD bCtrl : 1;
    BITFIELD bEnableUI : 1;
};

class UUIScreenObject : public UUIRoot
{
public:
    FUIScreenValue_Bounds Position;
    BITFIELD bHidden : 1;
    BITFIELD bInitialized : 1;
    TArray<class UUIObject*> Children;
    TArray<class UClass*> DefaultStates;
    class UClass* InitialState;
    TArray<class UUIState*> InactiveStates;
    TArray<class UUIState*> StateStack;
    TArray<FPlayerInteractionData> FocusControls;
    TArray<FUIFocusPropagationData> FocusPropagation;
    BYTE PlayerInputMask;
    class UUIComp_Event* EventProvider;
    FName FocusedCue;
    FName MouseEnterCue;
    FName NavigateUpCue;
    FName NavigateDownCue;
    FName NavigateLeftCue;
    FName NavigateRightCue;
    FLOAT Opacity;
    FScriptDelegate __NotifyActiveSkinChanged__Delegate;
    FScriptDelegate __OnInputKey__Delegate;
    FScriptDelegate __NotifyPositionChanged__Delegate;

    void execGetWidgetPathName(FFrame& Stack, RESULT_DECL);
    void execSetPosition(FFrame& Stack, RESULT_DECL);
    void execGetBestPlayerIndex(FFrame& Stack, RESULT_DECL);
    void execGetSupportedPlayerCount(FFrame& Stack, RESULT_DECL);
    void execGetActivePlayerCount(FFrame& Stack, RESULT_DECL);
    void execAcceptsPlayerInput(FFrame& Stack, RESULT_DECL);
    void execGetLastFocusedControl(FFrame& Stack, RESULT_DECL);
    void execGetFocusedControl(FFrame& Stack, RESULT_DECL);
    void execKillFocus(FFrame& Stack, RESULT_DECL);
    void execSetFocusToChild(FFrame& Stack, RESULT_DECL);
    void execSetFocus(FFrame& Stack, RESULT_DECL);
    void execNavigateFocus(FFrame& Stack, RESULT_DECL);
    void execPrevControl(FFrame& Stack, RESULT_DECL);
    void execNextControl(FFrame& Stack, RESULT_DECL);
    void execDeactivateStateByClass(FFrame& Stack, RESULT_DECL);
    void execDeactivateState(FFrame& Stack, RESULT_DECL);
    void execActivateStateByClass(FFrame& Stack, RESULT_DECL);
    void execActivateState(FFrame& Stack, RESULT_DECL);
    void execHasActiveStateOfClass(FFrame& Stack, RESULT_DECL);
    void execGetCurrentState(FFrame& Stack, RESULT_DECL);
    void execFindEventsOfClass(FFrame& Stack, RESULT_DECL);
    void execActivateEventByClass(FFrame& Stack, RESULT_DECL);
    void execGetViewportSize(FFrame& Stack, RESULT_DECL);
    void execGetViewportOrigin(FFrame& Stack, RESULT_DECL);
    void execRebuildNavigationLinks(FFrame& Stack, RESULT_DECL);
    void execRequestFormattingUpdate(FFrame& Stack, RESULT_DECL);
    void execRequestSceneUpdate(FFrame& Stack, RESULT_DECL);
    void execGetObjectCount(FFrame& Stack, RESULT_DECL);
    void execGetChildren(FFrame& Stack, RESULT_DECL);
    void execContainsChild(FFrame& Stack, RESULT_DECL);
    void execFindChildIndex(FFrame& Stack, RESULT_DECL);
    void execFindChildUsingID(FFrame& Stack, RESULT_DECL);
    void execFindChild(FFrame& Stack, RESULT_DECL);
    void execReplaceChild(FFrame& Stack, RESULT_DECL);
    void execRemoveChild(FFrame& Stack, RESULT_DECL);
    void execInsertChild(FFrame& Stack, RESULT_DECL);
    void execPlayUISound(FFrame& Stack, RESULT_DECL);
    void execGetPlayerOwner(FFrame& Stack, RESULT_DECL);
    void execInitializePlayerTracking(FFrame& Stack, RESULT_DECL);
    void execRemovePlayerData(FFrame& Stack, RESULT_DECL);
    void execCreatePlayerData(FFrame& Stack, RESULT_DECL);
    void execIsInitialized(FFrame& Stack, RESULT_DECL);
};

class UUIComponent : public UComponent
{
public:
};

class UUIComp_Event : public UUIComponent
{
public:
    TArray<FDefaultEventSpecification> DefaultEvents;
    class UUISequence* EventContainer;
    class UUIEvent_ProcessInput* InputProcessor;
    TArray<FName> DisabledEventAliases;

    void execUnregisterInputEvents(FFrame& Stack, RESULT_DECL);
    void execRegisterInputEvents(FFrame& Stack, RESULT_DECL);
};

class UUIObject : public UUIScreenObject
{
public:
    FWIDGET_ID WidgetID;
    FName WidgetTag;
    class UUIObject* Owner;
    class UUIScene* OwnerScene;
    FUIStyleReference PrimaryStyle;
    FUINavigationData NavigationTargets;
    INT TabIndex;
    FUIDockingSet DockTargets;
    FLOAT RenderBounds[4];
    FUIRotation Rotation;
    BYTE PrivateFlags;
    class UUIObject* AnimationParent;
    TArray<FScriptInterface> StyleSubscribers;
    FScriptDelegate __OnCreate__Delegate;
    FScriptDelegate __OnValueChanged__Delegate;

    void execSetDataStoreMarkup(FFrame& Stack, RESULT_DECL);
    void execGetPositionExtent(FFrame& Stack, RESULT_DECL);
    void execGetPositionExtents(FFrame& Stack, RESULT_DECL);
    void execSetPrivateBehavior(FFrame& Stack, RESULT_DECL);
    void execIsPrivateBehaviorSet(FFrame& Stack, RESULT_DECL);
    void execCanAcceptFocus(FFrame& Stack, RESULT_DECL);
    void execSetDockTarget(FFrame& Stack, RESULT_DECL);
    void execIsContainedBy(FFrame& Stack, RESULT_DECL);
    void execSetWidgetRotation(FFrame& Stack, RESULT_DECL);
    void execUpdateWidgetRotation(FFrame& Stack, RESULT_DECL);
};

class USequenceObject : public UObject
{
public:
    INT ObjClassVersion;
    INT ObjInstanceVersion;
    class USequence* ParentSequence;
    INT ObjPosX;
    INT ObjPosY;
    FString ObjName;
    FString ObjCategory;
    FColor ObjColor;
    FString ObjComment;
    BITFIELD bDeletable : 1;
    BITFIELD bDrawFirst : 1;
    BITFIELD bDrawLast : 1;
    BITFIELD bOutputObjCommentToScreen : 1;
    INT DrawWidth;
    INT DrawHeight;

    void execGetWorldInfo(FFrame& Stack, RESULT_DECL);
    void execScriptLog(FFrame& Stack, RESULT_DECL);
};

class USequenceOp : public USequenceObject
{
public:
    BITFIELD bActive : 1;
    BITFIELD bLatentExecution : 1;
    BITFIELD bAutoActivateOutputLinks : 1;
    TArray<FSeqOpInputLink> InputLinks;
    TArray<FSeqOpOutputLink> OutputLinks;
    TArray<FSeqVarLink> VariableLinks;
    TArray<FSeqEventLink> EventLinks;
    INT ActivateCount;

    void execLinkedVariables(FFrame& Stack, RESULT_DECL);
    void execGetBoolVars(FFrame& Stack, RESULT_DECL);
    void execGetObjectVars(FFrame& Stack, RESULT_DECL);
    void execGetLinkedObjects(FFrame& Stack, RESULT_DECL);
    void execHasLinkedOps(FFrame& Stack, RESULT_DECL);
};

class USequenceEvent : public USequenceOp
{
public:
    class AActor* Originator;
    class AActor* Instigator;
    FLOAT ActivationTime;
    INT TriggerCount;
    INT MaxTriggerCount;
    FLOAT ReTriggerDelay;
    BITFIELD bEnabled : 1;
    BITFIELD bPlayerOnly : 1;
    BITFIELD bClientSideOnly : 1;
    BYTE Priority;
    INT MaxWidth;
    BITFIELD bRegistered : 1;

    void execCheckActivate(FFrame& Stack, RESULT_DECL);
};

class UUIEvent : public USequenceEvent
{
public:
    INT PlayerIndex;
    class UUIScreenObject* EventOwner;
    class UObject* EventActivator;
    FString Description;
    BITFIELD bShouldRegisterEvent : 1;

    void execActivateUIEvent(FFrame& Stack, RESULT_DECL);
    void execConditionalActivateUIEvent(FFrame& Stack, RESULT_DECL);
    void execCanBeActivated(FFrame& Stack, RESULT_DECL);
};

class UUIEvent_State : public UUIEvent
{
public:
};

class UUIEvent_OnEnterState : public UUIEvent_State
{
public:
};

class UUIEvent_OnLeaveState : public UUIEvent_State
{
public:
};

class UConsoleEntry : public UUIObject
{
public:
    class UUILabel* InputText;
    class UUIEditBox* InputBox;
    INT CursorPosition;
    BITFIELD bRenderCursor : 1;
};

class UCoverGroupRenderingComponent : public UPrimitiveComponent
{
public:
};

class ACoverGroup : public AInfo
{
public:
    TArray<class ACoverLink*> CoverLinks;
    TArray<FNavReference> CoverLinkRefs;
    FLOAT AutoSelectRadius;
    FLOAT AutoSelectHeight;

    void execToggleGroup(FFrame& Stack, RESULT_DECL);
    void execEnableGroup(FFrame& Stack, RESULT_DECL);
};

class UCoverMeshComponent : public UStaticMeshComponent
{
public:
    TArray<FCoverMeshes> Meshes;
    FVector LocationOffset;
    class UStaticMesh* AutoAdjustOn;
    class UStaticMesh* AutoAdjustOff;
    class UStaticMesh* Disabled;
};

class ACoverLink : public ANavigationPoint
{
public:
    TArray<FCoverSlot> Slots;
    TArray<class AController*> Claims;
    BITFIELD bDisabled : 1;
    BITFIELD bClaimAllSlots : 1;
    BITFIELD bAutoSort : 1;
    BITFIELD bAutoAdjust : 1;
    BITFIELD bCircular : 1;
    BITFIELD bLooped : 1;
    BITFIELD bPlayerOnly : 1;
    BITFIELD bDynamicCover : 1;
    FLOAT MaxFireLinkDist;
    FVector CircularOrigin;
    FLOAT CircularRadius;
    FLOAT AlignDist;
    FLOAT StandHeight;
    FLOAT MidHeight;
    FVector StandingLeanOffset;
    FVector CrouchLeanOffset;
    FVector PopupOffset;
    FLOAT SlipDist;
    FLOAT TurnDist;
    class ACoverLink* NextCoverLink;
    FLOAT AdhesionScale;

    void execIsEnabled(FFrame& Stack, RESULT_DECL);
    void execAutoAdjustSlot(FFrame& Stack, RESULT_DECL);
    void execGetSlotActions(FFrame& Stack, RESULT_DECL);
    void execHasFireLinkTo(FFrame& Stack, RESULT_DECL);
    void execGetFireLinkTo(FFrame& Stack, RESULT_DECL);
    void execIsRightEdgeSlot(FFrame& Stack, RESULT_DECL);
    void execIsLeftEdgeSlot(FFrame& Stack, RESULT_DECL);
    void execIsEdgeSlot(FFrame& Stack, RESULT_DECL);
    void execFindSlots(FFrame& Stack, RESULT_DECL);
    void execIsValidClaim(FFrame& Stack, RESULT_DECL);
    void execIsExposedTo(FFrame& Stack, RESULT_DECL);
    void execGetSlotViewPoint(FFrame& Stack, RESULT_DECL);
    void execGetSlotRotation(FFrame& Stack, RESULT_DECL);
    void execGetSlotLocation(FFrame& Stack, RESULT_DECL);
};

class APathNode : public ANavigationPoint
{
public:
};

class ACoverNode : public APathNode
{
public:
};

class UCoverRenderingComponent : public UPrimitiveComponent
{
public:
};

class AReplicationInfo : public AInfo
{
public:
};

class UForcedReachSpec : public UReachSpec
{
public:
};

class UCoverSlipReachSpec : public UForcedReachSpec
{
public:
};

class ACoverSlotMarker : public ANavigationPoint
{
public:
    FCoverInfo OwningSlot;
};

class UUIDataProvider : public UUIRoot
{
public:
    BYTE WriteAccessType;
    TArray<FScriptDelegate> ProviderChangedNotifies;
    FScriptDelegate __OnDataProviderPropertyChange__Delegate;
};

class UUIDataStore : public UUIDataProvider
{
public:
    FName Tag;
    TArray<FScriptDelegate> RefreshSubscriberNotifies;
    FScriptDelegate __OnRefreshDataStore__Delegate;
};

class UUIDataStore_GameState : public UUIDataStore
{
public:
    FScriptDelegate __OnRefreshDataFieldValue__Delegate;
};

class UCurrentGameDataStore : public UUIDataStore_GameState
{
public:
    FGameDataProviderTypes ProviderTypes;
    class UGameInfoDataProvider* GameData;
    TArray<class UPlayerDataProvider*> PlayerData;
    TArray<class UTeamDataProvider*> TeamData;
};

class UUIPropertyDataProvider : public UUIDataProvider
{
public:
    TArray<class UClass*> ComplexPropertyTypes;
};

class UUIDynamicDataProvider : public UUIPropertyDataProvider
{
public:
    class UClass* DataClass;
    class UObject* DataSource;

    void execUnbindProviderInstance(FFrame& Stack, RESULT_DECL);
    void execBindProviderInstance(FFrame& Stack, RESULT_DECL);
};

class UInventoryDataProvider : public UUIDynamicDataProvider
{
public:
};

class UWeaponDataProvider : public UInventoryDataProvider
{
public:
};

class UCurrentWeaponDataProvider : public UWeaponDataProvider
{
public:
};

class UCurveEdPresetCurve : public UObject
{
public:
    FString CurveName;
    TArray<FPresetGeneratedPoint> Points;
};

class UDamageType : public UObject
{
public:
    FString DeathString;
    FString FemaleSuicide;
    FString MaleSuicide;
    BITFIELD bArmorStops : 1;
    BITFIELD bAlwaysGibs : 1;
    BITFIELD bNeverGibs : 1;
    BITFIELD bLocationalHit : 1;
    BITFIELD bSkeletize : 1;
    BITFIELD bCausesBlood : 1;
    BITFIELD bKUseOwnDeathVel : 1;
    BITFIELD bCausedByWorld : 1;
    BITFIELD bExtraMomentumZ : 1;
    BITFIELD bKRadialImpulse : 1;
    BITFIELD bRadialDamageVelChange : 1;
    FLOAT GibModifier;
    FLOAT KDamageImpulse;
    FLOAT KDeathVel;
    FLOAT KDeathUpKick;
    FLOAT KImpulseRadius;
    FLOAT RadialDamageImpulse;
    FLOAT VehicleDamageScaling;
    FLOAT VehicleMomentumScaling;
    class UForceFeedbackWaveform* DamagedFFWaveform;
    class UForceFeedbackWaveform* KilledFFWaveform;
};

class UDataStoreClient : public UUIRoot
{
public:
    TArray<FString> GlobalDataStoreClasses;
    TArray<class UUIDataStore*> GlobalDataStores;
    TArray<FString> PlayerDataStoreClassNames;
    TArray<class UClass*> PlayerDataStoreClasses;
    TArray<FPlayerDataStoreGroup> PlayerDataStores;

    void execFindPlayerDataStoreIndex(FFrame& Stack, RESULT_DECL);
    void execGetAvailableDataStores(FFrame& Stack, RESULT_DECL);
    void execUnregisterDataStore(FFrame& Stack, RESULT_DECL);
    void execRegisterDataStore(FFrame& Stack, RESULT_DECL);
    void execCreateDataStore(FFrame& Stack, RESULT_DECL);
    void execFindDataStore(FFrame& Stack, RESULT_DECL);
};

class UDebugManager : public UObject
{
public:
    INT FirstColoredMip;
};

class UDecalComponent : public UPrimitiveComponent
{
public:
    class UMaterialInstance* DecalMaterial;
    FLOAT Width;
    FLOAT Height;
    FLOAT TileX;
    FLOAT TileY;
    FLOAT OffsetX;
    FLOAT OffsetY;
    FLOAT DecalRotation;
    FLOAT Thickness;
    FLOAT FieldOfView;
    FLOAT NearPlane;
    FLOAT FarPlane;
    FVector Location;
    FRotator Orientation;
    FVector HitLocation;
    FVector HitNormal;
    FVector HitTangent;
    FVector HitBinormal;
    BITFIELD bNoClip : 1;
    BITFIELD bStaticDecal : 1;
    BITFIELD bProjectOnBackfaces : 1;
    BITFIELD bProjectOnHidden : 1;
    BITFIELD bProjectOnBSP : 1;
    BITFIELD bProjectOnStaticMeshes : 1;
    BITFIELD bProjectOnSkeletalMeshes : 1;
    BITFIELD bProjectOnTerrain : 1;
    class UPrimitiveComponent* HitComponent;
    FName HitBone;
    class UDecalLifetimeData* LifetimeData;
    TArray<FDecalReceiver> DecalReceivers;
    TArray<void*> RenderData;
    void* ReleaseResourcesFence;
    TArray<FPlane> Planes;
    FLOAT DepthBias;
    FLOAT SlopeScaleDepthBias;
    INT SortOrder;
    BYTE FilterMode;
    TArray<class AActor*> Filter;
    TArray<class UPrimitiveComponent*> ReceiverImages;

    void execDisconnectFromManager(FFrame& Stack, RESULT_DECL);
    void execConnectToManager(FFrame& Stack, RESULT_DECL);
    void execGetManager(FFrame& Stack, RESULT_DECL);
};

class ADecalActor : public AActor
{
public:
    class UDecalComponent* Decal;
};

class UDecalLifetime : public UObject
{
public:
    FString PolicyName;
    TArray<class UDecalComponent*> ManagedDecals;
};

class UDecalLifetimeAge : public UDecalLifetime
{
public:
};

class UDecalLifetimeData : public UObject
{
public:
    FString LifetimePolicyName;
};

class UDecalLifetimeDataAge : public UDecalLifetimeData
{
public:
    FLOAT Age;
    FLOAT LifeSpan;
};

class UDecalManager : public UObject
{
public:
    TArray<class UDecalLifetime*> LifetimePolicies;

    void execDisconnect(FFrame& Stack, RESULT_DECL);
    void execConnect(FFrame& Stack, RESULT_DECL);
};

class UMaterialInstance : public USurface
{
public:

    void execGetTextureParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetScalarParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetVectorParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetPhysicalMaterial(FFrame& Stack, RESULT_DECL);
    void execGetMaterial(FFrame& Stack, RESULT_DECL);
};

class UMaterial : public UMaterialInstance
{
public:
    class UPhysicalMaterial* PhysMaterial;
    class UClass* PhysicalMaterial;
    FColorMaterialInput DiffuseColor;
    FColorMaterialInput SpecularColor;
    FScalarMaterialInput SpecularPower;
    FVectorMaterialInput Normal;
    FColorMaterialInput EmissiveColor;
    FScalarMaterialInput Opacity;
    FScalarMaterialInput OpacityMask;
    FLOAT OpacityMaskClipValue;
    FVector2MaterialInput Distortion;
    BYTE BlendMode;
    BYTE LightingModel;
    FColorMaterialInput CustomLighting;
    FScalarMaterialInput TwoSidedLightingMask;
    FColorMaterialInput TwoSidedLightingColor;
    BITFIELD TwoSided : 1;
    BITFIELD bUsedAsLightFunction : 1;
    BITFIELD bUsedAsSpecialEngineMaterial : 1;
    BITFIELD bUsedWithSkeletalMesh : 1;
    BITFIELD bUsedWithParticleSystem : 1;
    BITFIELD Wireframe : 1;
    BITFIELD Unlit : 1;
    BITFIELD NonDirectionalLighting : 1;
    BITFIELD bUsesDistortion : 1;
    BITFIELD bUsesSceneColor : 1;
    BITFIELD bIsMasked : 1;
    FGuid PersistentIds[2];
    void* MaterialResource;
    void* DefaultMaterialInstances[2];
    INT EditorX;
    INT EditorY;
    INT EditorPitch;
    INT EditorYaw;
    FString PreviewMesh;
    TArray<class UMaterialExpression*> Expressions;
    TArray<class UMaterialExpressionComment*> EditorComments;
    TArray<class UMaterialExpressionCompound*> EditorCompounds;
    TArray<class UTexture*> ReferencedTextures;
};

class UDecalMaterial : public UMaterial
{
public:
};

class APhysicsVolume : public AVolume
{
public:
    FVector ZoneVelocity;
    FLOAT GroundFriction;
    FLOAT TerminalVelocity;
    FLOAT DamagePerSec;
    class UClass* DamageType;
    INT Priority;
    FLOAT FluidFriction;
    BITFIELD bPainCausing : 1;
    BITFIELD BACKUP_bPainCausing : 1;
    BITFIELD bDestructive : 1;
    BITFIELD bNoInventory : 1;
    BITFIELD bMoveProjectiles : 1;
    BITFIELD bBounceVelocity : 1;
    BITFIELD bNeutralZone : 1;
    BITFIELD bPhysicsOnContact : 1;
    BITFIELD bWaterVolume : 1;
    FLOAT RigidBodyDamping;
    FLOAT MaxDampingForce;
    class AInfo* PainTimer;
    class APhysicsVolume* NextPhysicsVolume;
};

class ADefaultPhysicsVolume : public APhysicsVolume
{
public:
};

class USequence : public USequenceOp
{
public:
    void* LogFile;
    TArray<class USequenceObject*> SequenceObjects;
    TArray<class USequenceOp*> ActiveSequenceOps;
    TArray<class USequence*> NestedSequences;
    TArray<class USequenceEvent*> UnregisteredEvents;
    TArray<FActivateOp> DelayedActivatedOps;
    BITFIELD bEnabled : 1;
    INT DefaultViewX;
    INT DefaultViewY;
    FLOAT DefaultViewZoom;

    void execSetEnabled(FFrame& Stack, RESULT_DECL);
    void execFindSeqObjectsByClass(FFrame& Stack, RESULT_DECL);
};

class ALight : public AActor
{
public:
    class ULightComponent* LightComponent;
    BITFIELD bEnabled : 1;
};

class UDirectionalLightComponent : public ULightComponent
{
public:
    FLOAT TraceDistance;
};

class ADirectionalLight : public ALight
{
public:
};

class ADirectionalLightToggleable : public ADirectionalLight
{
public:
};

class UDistributionFloatConstant : public UDistributionFloat
{
public:
    FLOAT Constant;
};

class UDistributionFloatConstantCurve : public UDistributionFloat
{
public:
    FInterpCurveFloat ConstantCurve;
};

class UDistributionFloatParameterBase : public UDistributionFloatConstant
{
public:
    FName ParameterName;
    FLOAT MinInput;
    FLOAT MaxInput;
    FLOAT MinOutput;
    FLOAT MaxOutput;
    BYTE ParamMode;
};

class UDistributionFloatParticleParameter : public UDistributionFloatParameterBase
{
public:
};

class UDistributionFloatSoundParameter : public UDistributionFloatParameterBase
{
public:
};

class UDistributionFloatUniformCurve : public UDistributionFloat
{
public:
    FInterpCurveVector2D ConstantCurve;
};

class UDistributionVectorConstant : public UDistributionVector
{
public:
    FVector Constant;
    BITFIELD bLockAxes : 1;
    BYTE LockedAxes;
};

class UDistributionVectorConstantCurve : public UDistributionVector
{
public:
    FInterpCurveVector ConstantCurve;
    BITFIELD bLockAxes : 1;
    BYTE LockedAxes;
};

class UDistributionVectorParameterBase : public UDistributionVectorConstant
{
public:
    FName ParameterName;
    FVector MinInput;
    FVector MaxInput;
    FVector MinOutput;
    FVector MaxOutput;
    BYTE ParamModes[3];
};

class UDistributionVectorParticleParameter : public UDistributionVectorParameterBase
{
public:
};

class UDistributionVectorUniform : public UDistributionVector
{
public:
    FVector Max;
    FVector Min;
    BITFIELD bLockAxes : 1;
    BITFIELD bUseExtremes : 1;
    BYTE LockedAxes;
    BYTE MirrorFlags[3];
};

class UDistributionVectorUniformCurve : public UDistributionVector
{
public:
    FInterpCurveTwoVectors ConstantCurve;
    BITFIELD bLockAxes1 : 1;
    BITFIELD bLockAxes2 : 1;
    BITFIELD bUseExtremes : 1;
    BYTE LockedAxes[2];
    BYTE MirrorFlags[3];
};

class UKillZDamageType : public UDamageType
{
public:
};

class UDOFAndBloomEffect : public UDOFEffect
{
public:
    FLOAT BloomScale;
};

class ADoorMarker : public ANavigationPoint
{
public:
    class AInterpActor* MyDoor;
    BYTE DoorType;
    class AActor* DoorTrigger;
    BITFIELD bWaitUntilCompletelyOpened : 1;
    BITFIELD bInitiallyClosed : 1;
    BITFIELD bBlockedWhenClosed : 1;
    BITFIELD bDoorOpen : 1;
    BITFIELD bTempDisabledCollision : 1;
};

class UDrawConeComponent : public UPrimitiveComponent
{
public:
    FColor ConeColor;
    FLOAT ConeRadius;
    FLOAT ConeAngle;
    INT ConeSides;
};

class UDrawLightConeComponent : public UDrawConeComponent
{
public:
};

class UDrawLightRadiusComponent : public UDrawSphereComponent
{
public:
};

class UDrawQuadComponent : public UPrimitiveComponent
{
public:
    class UTexture* Texture;
    FLOAT Width;
    FLOAT Height;
};

class ADroppedPickup : public AActor
{
public:
    class AInventory* Inventory;
    class UClass* InventoryClass;
    class ANavigationPoint* PickupCache;

    void execRemoveFromNavigation(FFrame& Stack, RESULT_DECL);
    void execAddToNavigation(FFrame& Stack, RESULT_DECL);
};

class ADynamicAnchor : public ANavigationPoint
{
public:
    class AController* CurrentUser;
};

class ADynamicBlockingVolume : public ABlockingVolume
{
public:
};

class ULightEnvironmentComponent : public UActorComponent
{
public:
    BITFIELD bEnabled : 1;
};

class UDynamicLightEnvironmentComponent : public ULightEnvironmentComponent
{
public:
    void* State;
    TArray<class ULightComponent*> Lights;
    FLOAT LightVisibilityRefreshTime;
    FLOAT InvisibleUpdateTime;
    FLOAT EnvironmentTransitionTime;
    FLinearColor AmbientShadowColor;
    FVector AmbientShadowSourceDirection;
};

class ADynamicSMActor : public AActor
{
public:
    class UStaticMeshComponent* StaticMeshComponent;
    class ULightEnvironmentComponent* LightEnvironment;
    class UStaticMesh* ReplicatedMesh;
    class UMaterialInstance* ReplicatedMaterial;
    BITFIELD bPawnCanBaseOn : 1;
    BITFIELD bSafeBaseIfAsleep : 1;
};

class ATriggerVolume : public AVolume
{
public:
};

class ADynamicTriggerVolume : public ATriggerVolume
{
public:
};

class UEdCoordSystem : public UObject
{
public:
    FMatrix M;
    FString Desc;
};

class UEdLayer : public UObject
{
public:
    FString Desc;
    BITFIELD bVisible : 1;
    BITFIELD bLocked : 1;
    BITFIELD bUseColor : 1;
    FColor DrawColor;
    class UEdCoordSystem* CoordSystem;
};

class UParticleSystemComponent : public UPrimitiveComponent
{
public:
    class UParticleSystem* Template;
    TArray<void*> EmitterInstances;
    TArray<class UStaticMeshComponent*> SMComponents;
    BITFIELD bAutoActivate : 1;
    BITFIELD bWasCompleted : 1;
    BITFIELD bSuppressSpawning : 1;
    BITFIELD bWasDeactivated : 1;
    BITFIELD bResetOnDetach : 1;
    BITFIELD bUpdateOnDedicatedServer : 1;
    BITFIELD bJustAttached : 1;
    BITFIELD bIsActive : 1;
    BITFIELD bWarmingUp : 1;
    BITFIELD bIsCachedInPool : 1;
    BITFIELD bOverrideLODMethod : 1;
    BITFIELD bSkipUpdateDynamicDataDuringTick : 1;
    TArray<FParticleSysParam> InstanceParameters;
    FVector OldPosition;
    FVector PartSysVelocity;
    FLOAT WarmupTime;
    INT LODLevel;
    FLOAT SecondsBeforeInactive;
    INT EditorLODLevel;
    FLOAT AccumLODDistanceCheckTime;
    BYTE LODMethod;
    FScriptDelegate __OnSystemFinished__Delegate;

    void execSetActorParameter(FFrame& Stack, RESULT_DECL);
    void execSetColorParameter(FFrame& Stack, RESULT_DECL);
    void execSetVectorParameter(FFrame& Stack, RESULT_DECL);
    void execSetFloatParameter(FFrame& Stack, RESULT_DECL);
    void execGetEditorLODLevel(FFrame& Stack, RESULT_DECL);
    void execGetLODLevel(FFrame& Stack, RESULT_DECL);
    void execSetEditorLODLevel(FFrame& Stack, RESULT_DECL);
    void execSetLODLevel(FFrame& Stack, RESULT_DECL);
    void execSetBeamTargetStrength(FFrame& Stack, RESULT_DECL);
    void execSetBeamTargetTangent(FFrame& Stack, RESULT_DECL);
    void execSetBeamTargetPoint(FFrame& Stack, RESULT_DECL);
    void execSetBeamSourceStrength(FFrame& Stack, RESULT_DECL);
    void execSetBeamSourceTangent(FFrame& Stack, RESULT_DECL);
    void execSetBeamSourcePoint(FFrame& Stack, RESULT_DECL);
    void execSetBeamDistance(FFrame& Stack, RESULT_DECL);
    void execSetBeamEndPoint(FFrame& Stack, RESULT_DECL);
    void execSetBeamTessellationFactor(FFrame& Stack, RESULT_DECL);
    void execSetBeamType(FFrame& Stack, RESULT_DECL);
    void execRewindEmitterInstances(FFrame& Stack, RESULT_DECL);
    void execRewindEmitterInstance(FFrame& Stack, RESULT_DECL);
    void execSetKillOnCompleted(FFrame& Stack, RESULT_DECL);
    void execSetKillOnDeactivate(FFrame& Stack, RESULT_DECL);
    void execGetSkipUpdateDynamicDataDuringTick(FFrame& Stack, RESULT_DECL);
    void execSetSkipUpdateDynamicDataDuringTick(FFrame& Stack, RESULT_DECL);
    void execKillParticlesForced(FFrame& Stack, RESULT_DECL);
    void execDeactivateSystem(FFrame& Stack, RESULT_DECL);
    void execActivateSystem(FFrame& Stack, RESULT_DECL);
    void execSetTemplate(FFrame& Stack, RESULT_DECL);
};

class UParticleSystem : public UObject
{
public:
    BYTE SystemUpdateMode;
    BYTE LODMethod;
    FLOAT UpdateTime_FPS;
    FLOAT UpdateTime_Delta;
    FLOAT WarmupTime;
    TArray<class UParticleEmitter*> Emitters;
    class UParticleSystemComponent* PreviewComponent;
    FRotator ThumbnailAngle;
    FLOAT ThumbnailDistance;
    FLOAT ThumbnailWarmup;
    BITFIELD bLit : 1;
    BITFIELD bUseFixedRelativeBoundingBox : 1;
    BITFIELD bShouldResetPeakCounts : 1;
    class UInterpCurveEdSetup* CurveEdSetup;
    FLOAT LODDistanceCheckTime;
    TArray<FLOAT> LODDistances;
    INT EditorLODSetting;
    INT LODCount;
    INT PreviewLODSetting;
    FBox FixedRelativeBoundingBox;
    FLOAT SecondsBeforeInactive;
    FString FloorMesh;
    FVector FloorPosition;
    FRotator FloorRotation;
    FLOAT FloorScale;
    FVector FloorScale3D;

    void execSetLODDistance(FFrame& Stack, RESULT_DECL);
    void execSetCurrentLODMethod(FFrame& Stack, RESULT_DECL);
    void execGetLODDistance(FFrame& Stack, RESULT_DECL);
    void execGetLODLevelCount(FFrame& Stack, RESULT_DECL);
    void execGetCurrentLODMethod(FFrame& Stack, RESULT_DECL);
};

class AEmitter : public AActor
{
public:
    class UParticleSystemComponent* ParticleSystemComponent;
    BITFIELD bDestroyOnSystemFinish : 1;
    BITFIELD bCurrentlyActive : 1;

    void execSetTemplate(FFrame& Stack, RESULT_DECL);
};

class UEngine : public USubsystem
{
public:
    class UFont* TinyFont;
    FString TinyFontName;
    class UFont* SmallFont;
    FString SmallFontName;
    class UFont* MediumFont;
    FString MediumFontName;
    class UFont* LargeFont;
    FString LargeFontName;
    TArray<class UFont*> AdditionalFonts;
    TArray<FString> AdditionalFontNames;
    class UClass* ConsoleClass;
    FString ConsoleClassName;
    class UClass* GameViewportClientClass;
    FString GameViewportClientClassName;
    class UClass* DataStoreClientClass;
    FString DataStoreClientClassName;
    class UClass* LocalPlayerClass;
    FString LocalPlayerClassName;
    class UMaterial* DefaultMaterial;
    FString DefaultMaterialName;
    class UMaterial* WireframeMaterial;
    FString WireframeMaterialName;
    class UMaterial* LightingOnlyMaterial;
    FString LightingOnlyMaterialName;
    class UMaterial* SolidColorMaterial;
    FString SolidColorMaterialName;
    class UMaterial* EmissiveTexturedMaterial;
    FString EmissiveTexturedMaterialName;
    class UMaterial* ColoredNodeMaterial;
    FString ColoredNodeMaterialName;
    class UMaterial* GeomMaterial;
    FString GeomMaterialName;
    class UMaterial* TickMaterial;
    FString TickMaterialName;
    class UMaterial* CrossMaterial;
    FString CrossMaterialName;
    class UMaterial* MissingCollisionMaterial;
    FString MissingCollisionMaterialName;
    class UMaterial* PerformanceColorationMaterialBest;
    FString PerformanceColorationMaterialBestName;
    class UMaterial* PerformanceColorationMaterialMedium;
    FString PerformanceColorationMaterialMediumName;
    class UMaterial* PerformanceColorationMaterialWorst;
    FString PerformanceColorationMaterialWorstName;
    class UMaterial* LevelColorationLitMaterial;
    FString LevelColorationLitMaterialName;
    class UMaterial* LevelColorationUnlitMaterial;
    FString LevelColorationUnlitMaterialName;
    class UMaterial* PropertyColorationLitMaterial;
    FString PropertyColorationLitMaterialName;
    class UMaterial* PropertyColorationUnlitMaterial;
    FString PropertyColorationUnlitMaterialName;
    TArray<FColor> LightComplexityColors;
    class UMaterial* EditorBrushMaterial;
    FString EditorBrushMaterialName;
    class UPhysicalMaterial* DefaultPhysMaterial;
    FString DefaultPhysMaterialName;
    class UClass* OnlineSubsystemClass;
    FString DefaultOnlineSubsystemName;
    class UPostProcessChain* DefaultPostProcess;
    FString DefaultPostProcessName;
    class UPostProcessChain* ThumbnailSkeletalMeshPostProcess;
    FString ThumbnailSkeletalMeshPostProcessName;
    class UPostProcessChain* ThumbnailParticleSystemPostProcess;
    FString ThumbnailParticleSystemPostProcessName;
    class UPostProcessChain* ThumbnailMaterialPostProcess;
    FString ThumbnailMaterialPostProcessName;
    class UMaterial* DefaultUICaretMaterial;
    FString DefaultUICaretMaterialName;
    class UMaterial* SceneCaptureReflectActorMaterial;
    FString SceneCaptureReflectActorMaterialName;
    class UTexture2D* RandomAngleTexture;
    FString RandomAngleTextureName;
    FLOAT TimeBetweenPurgingPendingKillObjects;
    class UClient* Client;
    TArray<class ULocalPlayer*> GamePlayers;
    class UGameViewportClient* GameViewport;
    TArray<FString> DeferredCommands;
    INT TickCycles;
    INT GameCycles;
    INT ClientCycles;
    BITFIELD bUseSound : 1;
    BITFIELD bUseTextureStreaming : 1;
    BITFIELD bSubtitlesEnabled : 1;
    BITFIELD bSubtitlesForcedOff : 1;
    BITFIELD bStaticDecalsEnabled : 1;
    BITFIELD bDynamicDecalsEnabled : 1;
    BITFIELD bForceStaticTerrain : 1;
    BITFIELD bForceCPUSkinning : 1;
    BITFIELD bUsePostProcessEffects : 1;
    BITFIELD bOnScreenKismetWarnings : 1;
    BITFIELD bAllowMatureLanguage : 1;
    BITFIELD bEnableVSMShadows : 1;
    BITFIELD bEnableBranchingPCFShadows : 1;
    class UDebugManager* DebugManager;
    void* RemoteControlExec;
    FColor C_WorldBox;
    FColor C_BrushWire;
    FColor C_AddWire;
    FColor C_SubtractWire;
    FColor C_SemiSolidWire;
    FColor C_NonSolidWire;
    FColor C_WireBackground;
    FColor C_ScaleBoxHi;
    FColor C_VolumeCollision;
    FColor C_BSPCollision;
    FColor C_OrthoBackground;
    FColor C_Volume;
    FLOAT StreamingDistanceFactor;
    FString ScoutClassName;
    BYTE TransitionType;
    FString TransitionDescription;
    FLOAT MeshLODRange;
    INT BranchingPCFQuality;
    FLOAT BranchingPCFRadius;
    FLOAT DepthBias;
    INT MinShadowResolution;
    INT MaxShadowResolution;
};

class UFaceFXAnimSet : public UObject
{
public:
    class UFaceFXAsset* DefaultFaceFXAsset;
    void* InternalFaceFXAnimSet;
    TArray<BYTE> RawFaceFXAnimSetBytes;
    TArray<BYTE> RawFaceFXMiniSessionBytes;
    TArray<class USoundCue*> ReferencedSoundCues;
    INT NumLoadErrors;
};

class UFaceFXAsset : public UObject
{
public:
    class USkeletalMesh* DefaultSkelMesh;
    void* FaceFXActor;
    TArray<BYTE> RawFaceFXActorBytes;
    TArray<BYTE> RawFaceFXSessionBytes;
    TArray<class UMorphTargetSet*> PreviewMorphSets;
    TArray<class UFaceFXAnimSet*> MountedFaceFXAnimSets;
    TArray<class USoundCue*> ReferencedSoundCues;
    INT NumLoadErrors;

    void execUnmountFaceFXAnimSet(FFrame& Stack, RESULT_DECL);
    void execMountFaceFXAnimSet(FFrame& Stack, RESULT_DECL);
};

class AFileWriter : public AInfo
{
public:
    void* ArchivePtr;
    FString Filename;
    BYTE FileType;

    void execLogf(FFrame& Stack, RESULT_DECL);
    void execOpenFile(FFrame& Stack, RESULT_DECL);
};

class AFileLog : public AFileWriter
{
public:
};

class UFloorToCeilingReachSpec : public UForcedReachSpec
{
public:
};

class UForceFeedbackManager : public UObject
{
public:
    BITFIELD bAllowsForceFeedback : 1;
    BITFIELD bIsPaused : 1;
    class UForceFeedbackWaveform* FFWaveform;
    INT CurrentSample;
    FLOAT ElapsedTime;
    FLOAT ScaleAllWaveformsBy;
};

class UForceFeedbackWaveform : public UObject
{
public:
    BITFIELD bIsLooping : 1;
    TArray<FWaveformSample> Samples;
};

class UGameEngine : public UEngine
{
public:
    class UPendingLevel* GPendingLevel;
    FURL LastURL;
    TArray<FString> ServerActors;
    FString TravelURL;
    BYTE TravelType;
    class UOnlineSubsystem* OnlineSubsystem;
    TArray<FName> LevelsToLoadForPendingMapChange;
    TArray<class ULevel*> LoadedLevelsForPendingMapChange;
    FString PendingMapChangeFailureDescription;
    BITFIELD bShouldCommitPendingMapChange : 1;
    BITFIELD bShouldSkipLevelStartupEventOnMapCommit : 1;
    BITFIELD bShouldSkipLevelBeginningEventOnMapCommit : 1;
    TArray<FLevelStreamingStatus> PendingLevelStreamingStatusUpdates;
    TArray<class UObjectReferencer*> ObjectReferencers;
    TArray<FPerMapPackagesInfo> PerMapPackagesToLoad;
};

class AGameInfo : public AInfo
{
public:
    BITFIELD bRestartLevel : 1;
    BITFIELD bPauseable : 1;
    BITFIELD bTeamGame : 1;
    BITFIELD bGameEnded : 1;
    BITFIELD bOverTime : 1;
    BITFIELD bDelayedStart : 1;
    BITFIELD bWaitingToStartMatch : 1;
    BITFIELD bChangeLevels : 1;
    BITFIELD bAlreadyChanged : 1;
    BITFIELD bLoggingGame : 1;
    BITFIELD bAdminCanPause : 1;
    BITFIELD bGameRestarted : 1;
    BITFIELD bAllowVehicles : 1;
    BITFIELD bLevelChange : 1;
    BITFIELD bKickLiveIdlers : 1;
    BITFIELD bUsingArbitration : 1;
    BITFIELD bHasArbitratedHandshakeBegun : 1;
    BITFIELD bNeedsEndGameHandshake : 1;
    BITFIELD bIsEndGameHandshakeComplete : 1;
    BITFIELD bHasEndGameHandshakeBegun : 1;
    BITFIELD bDoFearCostFallOff : 1;
    BITFIELD bUseSeamlessTravel : 1;
    BITFIELD bHasNetworkError : 1;
    TArray<class APlayerController*> PendingArbitrationPCs;
    TArray<class APlayerController*> ArbitrationPCs;
    FLOAT ArbitrationHandshakeTimeout;
    FLOAT GameDifficulty;
    INT GoreLevel;
    FLOAT GameSpeed;
    class UClass* DefaultPawnClass;
    class UClass* ScoreBoardType;
    class UClass* HUDType;
    INT MaxSpectators;
    INT MaxSpectatorsAllowed;
    INT NumSpectators;
    INT MaxPlayers;
    INT MaxPlayersAllowed;
    INT NumPlayers;
    INT NumBots;
    INT CurrentID;
    FString DefaultPlayerName;
    FString GameName;
    FLOAT FearCostFallOff;
    INT GoalScore;
    INT MaxLives;
    INT TimeLimit;
    class UClass* DeathMessageClass;
    class UClass* GameMessageClass;
    class AMutator* BaseMutator;
    class UClass* AccessControlClass;
    class AInfo* AccessControl;
    class AInfo* GameRulesModifiers;
    class UClass* BroadcastHandlerClass;
    class AInfo* BroadcastHandler;
    class UClass* PlayerControllerClass;
    class UClass* PlayerReplicationInfoClass;
    FString DialogueManagerClass;
    class AActor* DialogueManager;
    class UClass* GameReplicationInfoClass;
    class AGameReplicationInfo* GameReplicationInfo;
    FLOAT MaxIdleTime;
    FLOAT MaxTimeMargin;
    FLOAT TimeMarginSlack;
    FLOAT MinTimeMargin;
    TArray<class APlayerReplicationInfo*> InactivePRIArray;
    TArray<FScriptDelegate> Pausers;
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface GameInterface;
    class UOnlineGameSettings* GameSettings;
    class UClass* OnlineStatsWriteClass;
    class AReplicationInfo* CoverReplicatorBase;
    FScriptDelegate __CanUnpause__Delegate;

    void execParseKillMessage(FFrame& Stack, RESULT_DECL);
    void execGetNetworkNumber(FFrame& Stack, RESULT_DECL);
    void execDoNavFearCostFallOff(FFrame& Stack, RESULT_DECL);
};

class UGameInfoDataProvider : public UUIDynamicDataProvider
{
public:
    class AGameReplicationInfo* GameDataSource;
};

class AGameReplicationInfo : public AReplicationInfo
{
public:
    class UClass* GameClass;
    class UCurrentGameDataStore* CurrentGameData;
    BITFIELD bStopCountDown : 1;
    BITFIELD bMatchHasBegun : 1;
    BITFIELD bMatchIsOver : 1;
    BITFIELD bNeedsOnlineCleanup : 1;
    BITFIELD bIsArbitrated : 1;
    BITFIELD bTrackStats : 1;
    INT RemainingTime;
    INT ElapsedTime;
    INT RemainingMinute;
    FLOAT SecondCount;
    INT GoalScore;
    INT TimeLimit;
    INT MaxLives;
    class ATeamInfo* Teams[2];
    FString ServerName;
    FString ShortName;
    FString AdminName;
    FString AdminEmail;
    INT ServerRegion;
    FString MessageOfTheDay;
    class AActor* Winner;
    TArray<class APlayerReplicationInfo*> PRIArray;
    TArray<class APlayerReplicationInfo*> InactivePRIArray;
    BYTE CarriedObjectState[2];
    INT MatchID;
};

class UUISceneClient : public UUIRoot
{
public:
    void* VfTable_FExec;
    void* RenderViewport;
    class UUISkin* ActiveSkin;
    FIntPoint MousePosition;
    class UUIScreenObject* ActiveControl;
    class UDataStoreClient* DataStoreManager;
    class UMaterialInstanceConstant* OpacityParameter;
    FName OpacityParameterName;
};

class UGameUISceneClient : public UUISceneClient
{
public:
    TArray<class UUIScene*> ActiveScenes;
    class UUITexture* CurrentMouseCursor;
    BITFIELD bRenderCursor : 1;
    BITFIELD bUpdateInputProcessingStatus : 1;
    FLOAT LatestDeltaTime;
    class UTexture* DefaultUITexture[3];
    BITFIELD bRenderDebugInfo : 1;
    FMap_Mirror InitialPressedKeys;
};

class UGameViewportClient : public UObject
{
public:
    void* VfTable_FViewportClient;
    void* VfTable_FExec;
    void* Viewport;
    void* ViewportFrame;
    TArray<class UInteraction*> GlobalInteractions;
    class UClass* UIControllerClass;
    class UUIInteraction* UIController;
    class UConsole* ViewportConsole;
    QWORD ShowFlags;
    FString LoadingMessage;
    FString SavingMessage;
    FString ConnectingMessage;
    FString PausedMessage;
    FString PrecachingMessage;
    BITFIELD bShowTitleSafeZone : 1;
    FTitleSafeZoneArea TitleSafeZone;
    BITFIELD bDisplayingUIMouseCursor : 1;
    TArray<FSplitscreenData> SplitscreenInfo;
    BYTE SplitscreenType;
    BYTE Default2PSplitType;
    BYTE Default3PSplitType;
    BITFIELD bDisableWorldRendering : 1;
};

class AGravityVolume : public APhysicsVolume
{
public:
    FLOAT GravityZ;
};

class UHeightFogComponent : public UActorComponent
{
public:
    BITFIELD bEnabled : 1;
    FLOAT Height;
    FLOAT Density;
    FLOAT LightBrightness;
    FColor LightColor;
    FLOAT ExtinctionDistance;
    FLOAT StartDistance;

    void execSetEnabled(FFrame& Stack, RESULT_DECL);
};

class AHUD : public AActor
{
public:
    FColor WhiteColor;
    FColor GreenColor;
    FColor RedColor;
    class APlayerController* PlayerOwner;
    class AHUD* HudOwner;
    class APlayerReplicationInfo* ViewedInfo;
    FLOAT ProgressFadeTime;
    FColor MOTDColor;
    class AHUD* ScoreBoard;
    BITFIELD bShowHUD : 1;
    BITFIELD bShowScores : 1;
    BITFIELD bShowDebugInfo : 1;
    BITFIELD bShowBadConnectionAlert : 1;
    BITFIELD bMessageBeep : 1;
    FLOAT HudCanvasScale;
    TArray<FConsoleMessage> ConsoleMessages;
    FColor ConsoleColor;
    INT ConsoleMessageCount;
    INT ConsoleFontSize;
    INT MessageFontOffset;
    FHudLocalizedMessage LocalMessages[8];
    FLOAT ConsoleMessagePosX;
    FLOAT ConsoleMessagePosY;
    class UCanvas* Canvas;
    FLOAT LastHUDRenderTime;
    FLOAT RenderDelta;
    FLOAT SizeX;
    FLOAT SizeY;
    FLOAT CenterX;
    FLOAT CenterY;
    FLOAT RatioX;
    FLOAT RatioY;
    TArray<FName> DebugDisplay;

    void execDraw2DLine(FFrame& Stack, RESULT_DECL);
    void execDraw3DLine(FFrame& Stack, RESULT_DECL);
};

class UInput : public UInteraction
{
public:
    TArray<FKeyBind> Bindings;
    TArray<FName> PressedKeys;
    BYTE CurrentEvent;
    FLOAT CurrentDelta;
    FLOAT CurrentDeltaTime;
    FScriptMap NameToPtr;
    TArray<void*> AxisArray;
};

class AInternetInfo : public AInfo
{
public:
};

class AInterpActor : public ADynamicSMActor
{
public:
    class ANavigationPoint* MyMarker;
    BITFIELD bMonitorMover : 1;
    BITFIELD bMonitorZVelocity : 1;
    BITFIELD bStopOnEncroach : 1;
    FLOAT MaxZVelocity;
    FLOAT StayOpenTime;
    class USoundCue* OpenSound;
    class USoundCue* CloseSound;
};

class UInterpCurveEdSetup : public UObject
{
public:
    TArray<FCurveEdTab> Tabs;
    INT ActiveTab;
};

class USequenceVariable : public USequenceObject
{
public:
    FName VarName;
};

class UInterpData : public USequenceVariable
{
public:
    FLOAT InterpLength;
    FLOAT PathBuildTime;
    TArray<class UInterpGroup*> InterpGroups;
    class UInterpCurveEdSetup* CurveEdSetup;
    FLOAT EdSectionStart;
    FLOAT EdSectionEnd;
};

class UInterpGroup : public UObject
{
public:
    TArray<class UInterpTrack*> InterpTracks;
    FName GroupName;
    FColor GroupColor;
    TArray<class UAnimSet*> GroupAnimSets;
    BITFIELD bCollapsed : 1;
};

class UInterpGroupDirector : public UInterpGroup
{
public:
};

class UInterpGroupInst : public UObject
{
public:
    class UInterpGroup* Group;
    class AActor* GroupActor;
    TArray<class UInterpTrackInst*> TrackInst;
};

class UInterpGroupInstDirector : public UInterpGroupInst
{
public:
};

class UInterpTrack : public UObject
{
public:
    void* CurveEdVTable;
    class UClass* TrackInstClass;
    FString TrackTitle;
    BITFIELD bOnePerGroup : 1;
    BITFIELD bDirGroupOnly : 1;
};

class UInterpTrackFloatBase : public UInterpTrack
{
public:
    FInterpCurveFloat FloatTrack;
    FLOAT CurveTension;
};

class UInterpTrackAnimControl : public UInterpTrackFloatBase
{
public:
    TArray<class UAnimSet*> AnimSets;
    FName SlotName;
    TArray<FAnimControlTrackKey> AnimSeqs;
};

class UInterpTrackBlurAlpha : public UInterpTrackFloatBase
{
public:
};

class UInterpTrackVectorBase : public UInterpTrack
{
public:
    FInterpCurveVector VectorTrack;
    FLOAT CurveTension;
};

class UInterpTrackColorScale : public UInterpTrackVectorBase
{
public:
};

class UInterpTrackDirector : public UInterpTrack
{
public:
    TArray<FDirectorTrackCut> CutTrack;
};

class UInterpTrackEvent : public UInterpTrack
{
public:
    TArray<FEventTrackKey> EventTrack;
    BITFIELD bFireEventsWhenForwards : 1;
    BITFIELD bFireEventsWhenBackwards : 1;
    BITFIELD bFireEventsWhenJumpingForwards : 1;
};

class UInterpTrackFaceFX : public UInterpTrack
{
public:
    TArray<class UFaceFXAnimSet*> FaceFXAnimSets;
    TArray<FFaceFXTrackKey> FaceFXSeqs;
    class UFaceFXAsset* CachedActorFXAsset;
};

class UInterpTrackFade : public UInterpTrackFloatBase
{
public:
};

class UInterpTrackFloatMaterialParam : public UInterpTrackFloatBase
{
public:
    FName ParamName;
};

class UInterpTrackFloatParticleParam : public UInterpTrackFloatBase
{
public:
    FName ParamName;
};

class UInterpTrackFloatProp : public UInterpTrackFloatBase
{
public:
    FName PropertyName;
};

class UInterpTrackInst : public UObject
{
public:
};

class UInterpTrackInstAnimControl : public UInterpTrackInst
{
public:
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstColorScale : public UInterpTrackInst
{
public:
};

class UInterpTrackInstDirector : public UInterpTrackInst
{
public:
    class AActor* OldViewTarget;
};

class UInterpTrackInstEvent : public UInterpTrackInst
{
public:
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstFaceFX : public UInterpTrackInst
{
public:
    BITFIELD bFirstUpdate : 1;
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstFade : public UInterpTrackInst
{
public:
};

class UInterpTrackInstFloatMaterialParam : public UInterpTrackInst
{
public:
    FLOAT ResetFloat;
};

class UInterpTrackInstFloatParticleParam : public UInterpTrackInst
{
public:
    FLOAT ResetFloat;
};

class UInterpTrackInstFloatProp : public UInterpTrackInst
{
public:
    void* FloatProp;
    FLOAT ResetFloat;
};

class UInterpTrackInstMove : public UInterpTrackInst
{
public:
    FVector ResetLocation;
    FRotator ResetRotation;
    FMatrix InitialTM;
    FQuat InitialQuat;
};

class UInterpTrackInstSlomo : public UInterpTrackInst
{
public:
    FLOAT OldTimeDilation;
};

class UInterpTrackInstSound : public UInterpTrackInst
{
public:
    FLOAT LastUpdatePosition;
    class UAudioComponent* PlayAudioComp;
};

class UInterpTrackInstVectorMaterialParam : public UInterpTrackInst
{
public:
    FVector ResetVector;
};

class UInterpTrackInstVectorProp : public UInterpTrackInst
{
public:
    void* VectorProp;
    FVector ResetVector;
};

class UInterpTrackMove : public UInterpTrack
{
public:
    FInterpCurveVector PosTrack;
    FInterpCurveVector EulerTrack;
    FName LookAtGroupName;
    FLOAT LinCurveTension;
    FLOAT AngCurveTension;
    BITFIELD bUseQuatInterpolation : 1;
    BITFIELD bShowArrowAtKeys : 1;
    BITFIELD bDisableMovement : 1;
    BITFIELD bShowTranslationOnCurveEd : 1;
    BITFIELD bShowRotationOnCurveEd : 1;
    BITFIELD bHide3DTrack : 1;
    BYTE MoveFrame;
    BYTE RotMode;
};

class UInterpTrackSlomo : public UInterpTrackFloatBase
{
public:
};

class UInterpTrackSound : public UInterpTrackVectorBase
{
public:
    TArray<FSoundTrackKey> Sounds;
    BITFIELD bContinueSoundOnMatineeEnd : 1;
    BITFIELD bSuppressSubtitles : 1;
};

class UInterpTrackVectorMaterialParam : public UInterpTrackVectorBase
{
public:
    FName ParamName;
};

class UInterpTrackVectorProp : public UInterpTrackVectorBase
{
public:
    FName PropertyName;
};

class AInventory : public AActor
{
public:
    class AInventory* Inventory;
    class AInventoryManager* InvManager;
    FString ItemName;
    BITFIELD bRenderOverlays : 1;
    BITFIELD bReceiveOwnerEvents : 1;
    BITFIELD bDropOnDeath : 1;
    BITFIELD bDelayedSpawn : 1;
    BITFIELD bPredictRespawns : 1;
    FLOAT RespawnTime;
    FLOAT MaxDesireability;
    FString PickupMessage;
    class USoundCue* PickupSound;
    FString PickupForce;
    class UClass* DroppedPickupClass;
    class UPrimitiveComponent* DroppedPickupMesh;
    class UPrimitiveComponent* PickupFactoryMesh;
};

class AInventoryManager : public AActor
{
public:
    class AInventory* InventoryChain;
    class AWeapon* PendingWeapon;
    class AWeapon* LastAttemptedSwitchToWeapon;
    BITFIELD bMustHoldWeapon : 1;
    TArray<INT> PendingFire;

    void execInventoryActors(FFrame& Stack, RESULT_DECL);
};

class AKActor : public ADynamicSMActor
{
public:
    BITFIELD bDamageAppliesImpulse : 1;
    BITFIELD bWakeOnLevelStart : 1;
    BITFIELD bCurrentSlide : 1;
    BITFIELD bSlideActive : 1;
    class UParticleSystemComponent* ImpactEffectComponent;
    class UAudioComponent* ImpactSoundComponent;
    class UAudioComponent* ImpactSoundComponent2;
    FLOAT LastImpactTime;
    class UParticleSystemComponent* SlideEffectComponent;
    class UAudioComponent* SlideSoundComponent;
    FLOAT LastSlideTime;
    FRigidBodyState RBState;
    FLOAT AngErrorAccumulator;
    FLOAT DrawScaleX;
    FLOAT DrawScaleY;
    FLOAT DrawScaleZ;

    void execGetKActorPhysMaterial(FFrame& Stack, RESULT_DECL);
};

class AKActorSpawnable : public AKActor
{
public:
};

class USkeletalMeshComponent : public UMeshComponent
{
public:
    class USkeletalMesh* SkeletalMesh;
    class UAnimTree* AnimTreeTemplate;
    class UAnimNode* Animations;
    TArray<class UAnimNode*> AnimTickArray;
    class UPhysicsAsset* PhysicsAsset;
    class UPhysicsAssetInstance* PhysicsAssetInstance;
    FLOAT PhysicsWeight;
    void* MeshObject;
    FColor WireframeColor;
    TArray<FMatrix> SpaceBases;
    TArray<FBoneAtom> LocalAtoms;
    TArray<BYTE> RequiredBones;
    class USkeletalMeshComponent* ParentAnimComponent;
    TArray<INT> ParentBoneMap;
    TArray<class UAnimSet*> AnimSets;
    TArray<class UMorphTargetSet*> MorphSets;
    TArray<FActiveMorph> ActiveMorphs;
    TArray<FAttachment> Attachments;
    TArray<BYTE> SkelControlIndex;
    INT ForcedLodModel;
    INT PredictedLODLevel;
    INT OldPredictedLODLevel;
    FLOAT MaxDistanceFactor;
    INT bForceWireframe;
    INT bForceRefpose;
    INT bDisplayBones;
    INT bHideSkin;
    INT bForceRawOffset;
    INT bIgnoreControllers;
    INT bTransformFromAnimParent;
    INT TickTag;
    INT CachedAtomsTag;
    INT bUseSingleBodyPhysics;
    INT bRequiredBonesUpToDate;
    FLOAT MinDistFactorForKinematicUpdate;
    BITFIELD bUpdateSkelWhenNotRendered : 1;
    BITFIELD bIgnoreControllersWhenNotRendered : 1;
    BITFIELD bNotUpdatingKinematicDueToDistance : 1;
    BITFIELD bForceDiscardRootMotion : 1;
    BITFIELD bRootMotionModeChangeNotify : 1;
    BITFIELD bRootMotionExtractedNotify : 1;
    BITFIELD bDisableFaceFXMaterialInstanceCreation : 1;
    BITFIELD bHasPhysicsAssetInstance : 1;
    BITFIELD bUpdateKinematicBonesFromAnimation : 1;
    BITFIELD bUpdateJointsFromAnimation : 1;
    BITFIELD bSkelCompFixed : 1;
    BITFIELD bHasHadPhysicsBlendedIn : 1;
    BITFIELD bEnableFullAnimWeightBodies : 1;
    BITFIELD bPerBoneVolumeEffects : 1;
    BITFIELD bSyncActorLocationToRootRigidBody : 1;
    BITFIELD bUseRawData : 1;
    BITFIELD bDisableWarningWhenAnimNotFound : 1;
    BITFIELD bEnableClothSimulation : 1;
    FVector ClothExternalForce;
    void* ClothSim;
    INT SceneIndex;
    TArray<FVector> ClothMeshPosData;
    TArray<FVector> ClothMeshNormalData;
    TArray<INT> ClothMeshIndexData;
    INT NumClothMeshVerts;
    INT NumClothMeshIndices;
    class UMaterial* LimitMaterial;
    FBoneAtom RootMotionDelta;
    FVector RootMotionVelocity;
    FVector RootBoneTranslation;
    FVector RootMotionAccelScale;
    BYTE RootMotionMode;
    BYTE PreviousRMM;
    BYTE PendingRMM;
    BYTE OldPendingRMM;
    INT bRMMOneFrameDelay;
    BYTE RootMotionRotationMode;
    BYTE FaceFXBlendMode;
    void* FaceFXActorInstance;
    class UAudioComponent* CachedFaceFXAudioComp;

    void execSetFaceFXRegisterEx(FFrame& Stack, RESULT_DECL);
    void execSetFaceFXRegister(FFrame& Stack, RESULT_DECL);
    void execGetFaceFXRegister(FFrame& Stack, RESULT_DECL);
    void execDeclareFaceFXRegister(FFrame& Stack, RESULT_DECL);
    void execIsPlayingFaceFXAnim(FFrame& Stack, RESULT_DECL);
    void execStopFaceFXAnim(FFrame& Stack, RESULT_DECL);
    void execPlayFaceFXAnim(FFrame& Stack, RESULT_DECL);
    void execUpdateAnimations(FFrame& Stack, RESULT_DECL);
    void execForceSkelUpdate(FFrame& Stack, RESULT_DECL);
    void execUpdateRBBonesFromSpaceBases(FFrame& Stack, RESULT_DECL);
    void execSetHasPhysicsAssetInstance(FFrame& Stack, RESULT_DECL);
    void execFindBodyInstanceNamed(FFrame& Stack, RESULT_DECL);
    void execFindConstraintBoneName(FFrame& Stack, RESULT_DECL);
    void execFindConstraintIndex(FFrame& Stack, RESULT_DECL);
    void execInitSkelControls(FFrame& Stack, RESULT_DECL);
    void execUpdateParentBoneMap(FFrame& Stack, RESULT_DECL);
    void execSetParentAnimComponent(FFrame& Stack, RESULT_DECL);
    void execSetAnimTreeTemplate(FFrame& Stack, RESULT_DECL);
    void execFindClosestBone(FFrame& Stack, RESULT_DECL);
    void execTransformFromBoneSpace(FFrame& Stack, RESULT_DECL);
    void execTransformToBoneSpace(FFrame& Stack, RESULT_DECL);
    void execGetBoneAxis(FFrame& Stack, RESULT_DECL);
    void execGetBoneNames(FFrame& Stack, RESULT_DECL);
    void execGetParentBone(FFrame& Stack, RESULT_DECL);
    void execGetBoneMatrix(FFrame& Stack, RESULT_DECL);
    void execMatchRefBone(FFrame& Stack, RESULT_DECL);
    void execGetBoneLocation(FFrame& Stack, RESULT_DECL);
    void execGetBoneQuaternion(FFrame& Stack, RESULT_DECL);
    void execFindMorphNode(FFrame& Stack, RESULT_DECL);
    void execFindSkelControl(FFrame& Stack, RESULT_DECL);
    void execAllAnimNodes(FFrame& Stack, RESULT_DECL);
    void execFindAnimNode(FFrame& Stack, RESULT_DECL);
    void execFindMorphTarget(FFrame& Stack, RESULT_DECL);
    void execFindAnimSequence(FFrame& Stack, RESULT_DECL);
    void execSetClothExternalForce(FFrame& Stack, RESULT_DECL);
    void execUpdateClothParams(FFrame& Stack, RESULT_DECL);
    void execSetEnableClothSimulation(FFrame& Stack, RESULT_DECL);
    void execSetPhysicsAsset(FFrame& Stack, RESULT_DECL);
    void execSetSkeletalMesh(FFrame& Stack, RESULT_DECL);
    void execIsComponentAttached(FFrame& Stack, RESULT_DECL);
    void execFindComponentAttachedToBone(FFrame& Stack, RESULT_DECL);
    void execGetSocketByName(FFrame& Stack, RESULT_DECL);
    void execGetSocketWorldLocationAndRotation(FFrame& Stack, RESULT_DECL);
    void execAttachComponentToSocket(FFrame& Stack, RESULT_DECL);
    void execDetachComponent(FFrame& Stack, RESULT_DECL);
    void execAttachComponent(FFrame& Stack, RESULT_DECL);
};

class AKAsset : public AActor
{
public:
    class USkeletalMeshComponent* SkeletalMeshComponent;
    BITFIELD bDamageAppliesImpulse : 1;
    BITFIELD bWakeOnLevelStart : 1;
    BITFIELD bBlockPawns : 1;
    BITFIELD bTempRep : 1;
    class USkeletalMesh* ReplicatedMesh;
    FReplicatedHitImpulse RepHitImpulse;
    BYTE OldImpulseCount;
    FRigidBodyState RigidBodyStates[16];

    void execSetAssetPhysicsState(FFrame& Stack, RESULT_DECL);
};

class ULadderReachSpec : public UReachSpec
{
public:
};

class ALadderVolume : public APhysicsVolume
{
public:
    FName ClimbingAnimation;
    FName TopAnimation;
    FRotator WallDir;
    FVector LookDir;
    FVector ClimbDir;
    class ALadder* LadderList;
    BITFIELD bNoPhysicalLadder : 1;
    BITFIELD bAutoPath : 1;
    BITFIELD bAllowLadderStrafing : 1;
    class APawn* PendingClimber;
};

class AZoneInfo : public AInfo
{
public:
    FLOAT KillZ;
    FLOAT SoftKill;
    class UClass* KillZDamageType;
    BITFIELD bSoftKillZ : 1;
};

class ULevelStreaming : public UObject
{
public:
    FName PackageName;
    class ULevel* LoadedLevel;
    FVector Offset;
    FVector OldOffset;
    BITFIELD bIsVisible : 1;
    BITFIELD bHasLoadRequestPending : 1;
    BITFIELD bHasUnloadRequestPending : 1;
    BITFIELD bShouldBlockOnLoad : 1;
    BITFIELD bIsRequestingUnloadAndRemoval : 1;
    BITFIELD bShouldBeVisibleInEditor : 1;
    BITFIELD bBoundingBoxVisible : 1;
    BITFIELD bLocked : 1;
    BITFIELD bIsFullyStatic : 1;
    FColor DrawColor;
    TArray<class ALevelStreamingVolume*> EditorStreamingVolumes;
    FLOAT MinTimeBetweenVolumeUnloadRequests;
    FLOAT LastVolumeUnloadRequestTime;
};

class ULevelStreamingDistance : public ULevelStreaming
{
public:
    FVector Origin;
    FLOAT MaxDistance;
};

class ULevelStreamingKismet : public ULevelStreaming
{
public:
    BITFIELD bShouldBeLoaded : 1;
    BITFIELD bShouldBeVisible : 1;
};

class ULevelStreamingPersistent : public ULevelStreaming
{
public:
};

class ALevelStreamingVolume : public AVolume
{
public:
    TArray<class ULevelStreaming*> StreamingLevels;
    BITFIELD bEditorPreVisOnly : 1;
    BITFIELD bDisabled : 1;
    BITFIELD bMakeVisibleAfterLoad : 1;
    BYTE Usage;
};

class ULevelSummary : public UObject
{
public:
    FString Title;
    FString Author;
    INT IdealPlayerCount;
};

class ALiftCenter : public ANavigationPoint
{
public:
    class AInterpActor* MyLift;
    FLOAT MaxDist2D;
    FVector LiftOffset;
    BITFIELD bJumpLift : 1;
    FLOAT CollisionHeight;
    class ATrigger* LiftTrigger;
};

class ALiftExit : public ANavigationPoint
{
public:
    class ALiftCenter* MyLiftCenter;
    BITFIELD bExitOnly : 1;
};

class ULightFunction : public UObject
{
public:
    class UMaterialInstance* SourceMaterial;
    FVector Scale;
};

class ALightVolume : public AVolume
{
public:
};

class ULineBatchComponent : public UPrimitiveComponent
{
public:
    void* FPrimitiveDrawInterfaceVfTable;
    void* FPrimitiveDrawInterfaceView;
    TArray<void*> BatchedLines;
    FLOAT DefaultLifeTime;
};

class UPlayer : public UObject
{
public:
    void* VfTable_FExec;
    class APlayerController* Actor;
    INT CurrentNetSpeed;
    INT ConfiguredInternetSpeed;
    INT ConfiguredLanSpeed;
    FLOAT PP_DesaturationMultiplier;
    FLOAT PP_HighlightsMultiplier;
    FLOAT PP_MidTonesMultiplier;
    FLOAT PP_ShadowsMultiplier;
};

class ULocalPlayer : public UPlayer
{
public:
    INT ControllerId;
    class UGameViewportClient* ViewportClient;
    FVector2D Origin;
    FVector2D Size;
    class UPostProcessChain* PlayerPostProcess;
    void* ViewState;
    FSynchronizedActorVisibilityHistory ActorVisibilityHistory;
    FCurrentPostProcessVolumeInfo CurrentPPInfo;
    BITFIELD bOverridePostProcessSettings : 1;
    FPostProcessSettings PostProcessSettingsOverride;
    FLOAT PPSettingsOverrideStartBlend;
    BITFIELD bSentSplitJoin : 1;
};

class UMantleReachSpec : public UForcedReachSpec
{
public:
};

class UMaterialEffect : public UPostProcessEffect
{
public:
    class UMaterialInstance* Material;
};

class UMaterialExpression : public UObject
{
public:
    INT EditorX;
    INT EditorY;
    BITFIELD bRealtimePreview : 1;
    class UMaterialExpressionCompound* Compound;
    FString Desc;
};

class UMaterialExpressionAbs : public UMaterialExpression
{
public:
    FExpressionInput Input;
};

class UMaterialExpressionAdd : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionAppendVector : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionBumpOffset : public UMaterialExpression
{
public:
    FExpressionInput Coordinate;
    FExpressionInput Height;
    FLOAT HeightRatio;
    FLOAT ReferencePlane;
};

class UMaterialExpressionCameraVector : public UMaterialExpression
{
public:
};

class UMaterialExpressionCeil : public UMaterialExpression
{
public:
    FExpressionInput Input;
};

class UMaterialExpressionClamp : public UMaterialExpression
{
public:
    FExpressionInput Input;
    FExpressionInput Min;
    FExpressionInput Max;
};

class UMaterialExpressionComment : public UMaterialExpression
{
public:
    INT PosX;
    INT PosY;
    INT SizeX;
    INT SizeY;
    FString Text;
};

class UMaterialExpressionComponentMask : public UMaterialExpression
{
public:
    FExpressionInput Input;
    BITFIELD R : 1;
    BITFIELD G : 1;
    BITFIELD B : 1;
    BITFIELD A : 1;
};

class UMaterialExpressionCompound : public UMaterialExpression
{
public:
    TArray<class UMaterialExpression*> MaterialExpressions;
    FString Caption;
    BITFIELD bExpanded : 1;
};

class UMaterialExpressionConstant : public UMaterialExpression
{
public:
    FLOAT R;
};

class UMaterialExpressionConstant2Vector : public UMaterialExpression
{
public:
    FLOAT R;
    FLOAT G;
};

class UMaterialExpressionConstant3Vector : public UMaterialExpression
{
public:
    FLOAT R;
    FLOAT G;
    FLOAT B;
};

class UMaterialExpressionConstant4Vector : public UMaterialExpression
{
public:
    FLOAT R;
    FLOAT G;
    FLOAT B;
    FLOAT A;
};

class UMaterialExpressionCosine : public UMaterialExpression
{
public:
    FExpressionInput Input;
    FLOAT Period;
};

class UMaterialExpressionCrossProduct : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionTextureSample : public UMaterialExpression
{
public:
    class UTexture* Texture;
    FExpressionInput Coordinates;
};

class UMaterialExpressionDepthBiasBlend : public UMaterialExpressionTextureSample
{
public:
    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput Bias;
};

class UMaterialExpressionDepthBiasedAlpha : public UMaterialExpression
{
public:
    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput Alpha;
    FExpressionInput Bias;
};

class UMaterialExpressionDepthBiasedBlend : public UMaterialExpression
{
public:
    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput RGB;
    FExpressionInput Alpha;
    FExpressionInput Bias;
};

class UMaterialExpressionDesaturation : public UMaterialExpression
{
public:
    FExpressionInput Input;
    FExpressionInput Percent;
    FLinearColor LuminanceFactors;
};

class UMaterialExpressionDestColor : public UMaterialExpression
{
public:
};

class UMaterialExpressionDestDepth : public UMaterialExpression
{
public:
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionDivide : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionDotProduct : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionFlipBookSample : public UMaterialExpressionTextureSample
{
public:
};

class UMaterialExpressionFloor : public UMaterialExpression
{
public:
    FExpressionInput Input;
};

class UMaterialExpressionFrac : public UMaterialExpression
{
public:
    FExpressionInput Input;
};

class UMaterialExpressionFresnel : public UMaterialExpression
{
public:
    FLOAT Exponent;
    FExpressionInput Normal;
};

class UMaterialExpressionIf : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
    FExpressionInput AGreaterThanB;
    FExpressionInput AEqualsB;
    FExpressionInput ALessThanB;
};

class UMaterialExpressionLightVector : public UMaterialExpression
{
public:
};

class UMaterialExpressionLinearInterpolate : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
    FExpressionInput Alpha;
};

class UMaterialExpressionMeshEmitterVertexColor : public UMaterialExpression
{
public:
};

class UMaterialExpressionMeshSubUV : public UMaterialExpressionTextureSample
{
public:
};

class UMaterialExpressionMultiply : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionNormalize : public UMaterialExpression
{
public:
    FExpressionInput VectorInput;
};

class UMaterialExpressionOneMinus : public UMaterialExpression
{
public:
    FExpressionInput Input;
};

class UMaterialExpressionPanner : public UMaterialExpression
{
public:
    FExpressionInput Coordinate;
    FExpressionInput Time;
    FLOAT SpeedX;
    FLOAT SpeedY;
};

class UMaterialExpressionParticleSubUV : public UMaterialExpressionTextureSample
{
public:
};

class UMaterialExpressionPixelDepth : public UMaterialExpression
{
public:
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionPower : public UMaterialExpression
{
public:
    FExpressionInput Base;
    FExpressionInput Exponent;
};

class UMaterialExpressionReflectionVector : public UMaterialExpression
{
public:
};

class UMaterialExpressionRotator : public UMaterialExpression
{
public:
    FExpressionInput Coordinate;
    FExpressionInput Time;
    FLOAT CenterX;
    FLOAT CenterY;
    FLOAT Speed;
};

class UMaterialExpressionScalarParameter : public UMaterialExpression
{
public:
    FName ParameterName;
    FLOAT DefaultValue;
};

class UMaterialExpressionSceneDepth : public UMaterialExpression
{
public:
    FExpressionInput Coordinates;
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionSceneTexture : public UMaterialExpression
{
public:
    FExpressionInput Coordinates;
    BYTE SceneTextureType;
};

class UMaterialExpressionScreenPosition : public UMaterialExpression
{
public:
    BITFIELD ScreenAlign : 1;
};

class UMaterialExpressionSine : public UMaterialExpression
{
public:
    FExpressionInput Input;
    FLOAT Period;
};

class UMaterialExpressionSquareRoot : public UMaterialExpression
{
public:
    FExpressionInput Input;
};

class UMaterialExpressionSubtract : public UMaterialExpression
{
public:
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionTextureCoordinate : public UMaterialExpression
{
public:
    INT CoordinateIndex;
    FLOAT Tiling;
};

class UMaterialExpressionTextureSampleParameter : public UMaterialExpressionTextureSample
{
public:
    FName ParameterName;
};

class UMaterialExpressionTextureSampleParameter2D : public UMaterialExpressionTextureSampleParameter
{
public:
};

class UTextureCube : public UTexture
{
public:
    INT SizeX;
    INT SizeY;
    BYTE Format;
    INT NumMips;
    BITFIELD bIsCubemapValid : 1;
    class UTexture2D* FacePosX;
    class UTexture2D* FaceNegX;
    class UTexture2D* FacePosY;
    class UTexture2D* FaceNegY;
    class UTexture2D* FacePosZ;
    class UTexture2D* FaceNegZ;
};

class UMaterialExpressionTextureSampleParameterCube : public UMaterialExpressionTextureSampleParameter
{
public:
};

class UMaterialExpressionTextureSampleParameterMovie : public UMaterialExpressionTextureSampleParameter
{
public:
};

class UMaterialExpressionTime : public UMaterialExpression
{
public:
    BITFIELD bIgnorePause : 1;
};

class UMaterialExpressionTransform : public UMaterialExpression
{
public:
    FExpressionInput Input;
    BYTE TransformType;
};

class UMaterialExpressionVectorParameter : public UMaterialExpression
{
public:
    FName ParameterName;
    FLinearColor DefaultValue;
};

class UMaterialExpressionVertexColor : public UMaterialExpression
{
public:
};

class AMaterialInstanceActor : public AActor
{
public:
    class UMaterialInstanceConstant* MatInst;
};

class UMaterialInstanceConstant : public UMaterialInstance
{
public:
    class UPhysicalMaterial* PhysMaterial;
    class UMaterialInstance* Parent;
    TArray<FVectorParameterValue> VectorParameterValues;
    TArray<FScalarParameterValue> ScalarParameterValues;
    TArray<FTextureParameterValue> TextureParameterValues;
    void* Resources[2];
    BITFIELD ReentrantFlag : 1;

    void execClearParameterValues(FFrame& Stack, RESULT_DECL);
    void execSetTextureParameterValue(FFrame& Stack, RESULT_DECL);
    void execSetScalarParameterValue(FFrame& Stack, RESULT_DECL);
    void execSetVectorParameterValue(FFrame& Stack, RESULT_DECL);
    void execSetParent(FFrame& Stack, RESULT_DECL);
};

class AMatineeActor : public AActor
{
public:
    class USeqAct_Interp* InterpAction;
    BITFIELD bIsPlaying : 1;
    BITFIELD bReversePlayback : 1;
    BITFIELD bPaused : 1;
    FLOAT PlayRate;
    FLOAT Position;
};

class UPrimitiveComponentFactory : public UObject
{
public:
    BITFIELD CollideActors : 1;
    BITFIELD BlockActors : 1;
    BITFIELD BlockZeroExtent : 1;
    BITFIELD BlockNonZeroExtent : 1;
    BITFIELD BlockRigidBody : 1;
    BITFIELD HiddenGame : 1;
    BITFIELD HiddenEditor : 1;
    BITFIELD CastShadow : 1;
};

class UMeshComponentFactory : public UPrimitiveComponentFactory
{
public:
    TArray<class UMaterialInstance*> Materials;
};

class UModelComponent : public UPrimitiveComponent
{
public:
    class UObject* Model;
    INT ZoneIndex;
    INT ComponentIndex;
    TArray<void*> Nodes;
    TArray<void*> Edges;
    TArray<void*> Elements;
};

class UMorphNodeBase : public UObject
{
public:
    FName NodeName;
    BITFIELD bDrawSlider : 1;
    class USkeletalMeshComponent* SkelComponent;
    INT NodePosX;
    INT NodePosY;
    INT DrawWidth;
    INT DrawHeight;
    INT OutDrawY;
};

class UMorphNodePose : public UMorphNodeBase
{
public:
    class UMorphTarget* Target;
    FName MorphName;

    void execSetMorphTarget(FFrame& Stack, RESULT_DECL);
};

class UMorphNodeWeightBase : public UMorphNodeBase
{
public:
    TArray<FMorphNodeConn> NodeConns;
};

class UMorphNodeWeight : public UMorphNodeWeightBase
{
public:
    FLOAT NodeWeight;

    void execSetNodeWeight(FFrame& Stack, RESULT_DECL);
};

class UMorphTarget : public UObject
{
public:
    TArray<INT> MorphLODModels;
};

class UMorphTargetSet : public UObject
{
public:
    TArray<class UMorphTarget*> Targets;
    class USkeletalMesh* BaseSkelMesh;

    void execFindMorphTarget(FFrame& Stack, RESULT_DECL);
};

class UMorphWeightSequence : public UObject
{
public:
};

class UMotionBlurEffect : public UPostProcessEffect
{
public:
    FLOAT MaxVelocity;
    FLOAT MotionBlurAmount;
    FLOAT CameraRotationThreshold;
    FLOAT CameraTranslationThreshold;
};

class UMultiFont : public UFont
{
public:
    TArray<FLOAT> ResolutionTestTable;

    void execGetResolutionTestTableIndex(FFrame& Stack, RESULT_DECL);
};

class AMutator : public AInfo
{
public:
    class AMutator* NextMutator;
    class UClass* DefaultWeapon;
    FString DefaultWeaponName;
    FString GroupName;
    FString FriendlyName;
    FString Description;
    BITFIELD bUserAdded : 1;
};

class ANote : public AActor
{
public:
    FString Text;
};

class AObjective : public ANavigationPoint
{
public:
};

class UObjectReferencer : public UObject
{
public:
    TArray<class UObject*> ReferencedObjects;
};

class UOnlineSubsystem : public UObject
{
public:
    void* VfTable_FTickableObject;
    FScriptInterface PlayerInterface;
    FScriptInterface PlayerInterfaceEx;
    FScriptInterface SystemInterface;
    FScriptInterface GameInterface;
    FScriptInterface ContentInterface;
    FScriptInterface VoiceInterface;
    FScriptInterface StatsInterface;
};

class USettings : public UObject
{
public:
    TArray<FLocalizedStringSetting> LocalizedSettings;
    TArray<FSettingsProperty> Properties;
    TArray<FLocalizedStringSettingMetaData> LocalizedSettingsMappings;
    TArray<FSettingsPropertyPropertyMetaData> PropertyMappings;

    void execUpdateProperties(FFrame& Stack, RESULT_DECL);
    void execUpdateStringSettings(FFrame& Stack, RESULT_DECL);
    void execGetPropertyType(FFrame& Stack, RESULT_DECL);
    void execGetStringProperty(FFrame& Stack, RESULT_DECL);
    void execSetStringProperty(FFrame& Stack, RESULT_DECL);
    void execGetIntProperty(FFrame& Stack, RESULT_DECL);
    void execSetIntProperty(FFrame& Stack, RESULT_DECL);
    void execGetFloatProperty(FFrame& Stack, RESULT_DECL);
    void execSetFloatProperty(FFrame& Stack, RESULT_DECL);
    void execSetPropertyFromStringByName(FFrame& Stack, RESULT_DECL);
    void execGetPropertyAsStringByName(FFrame& Stack, RESULT_DECL);
    void execGetPropertyAsString(FFrame& Stack, RESULT_DECL);
    void execGetPropertyName(FFrame& Stack, RESULT_DECL);
    void execGetPropertyId(FFrame& Stack, RESULT_DECL);
    void execSetStringSettingValueFromStringByName(FFrame& Stack, RESULT_DECL);
    void execGetStringSettingValueNameByName(FFrame& Stack, RESULT_DECL);
    void execGetStringSettingValueName(FFrame& Stack, RESULT_DECL);
    void execIsWildcardStringSetting(FFrame& Stack, RESULT_DECL);
    void execGetStringSettingName(FFrame& Stack, RESULT_DECL);
    void execGetStringSettingId(FFrame& Stack, RESULT_DECL);
    void execSetStringSettingValueByName(FFrame& Stack, RESULT_DECL);
    void execGetStringSettingValueNames(FFrame& Stack, RESULT_DECL);
    void execGetStringSettingValue(FFrame& Stack, RESULT_DECL);
    void execSetStringSettingValue(FFrame& Stack, RESULT_DECL);
    void execGetSettingsDataDateTime(FFrame& Stack, RESULT_DECL);
    void execGetSettingsDataBlob(FFrame& Stack, RESULT_DECL);
    void execGetSettingsDataInt(FFrame& Stack, RESULT_DECL);
    void execGetSettingsDataFloat(FFrame& Stack, RESULT_DECL);
    void execGetSettingsDataString(FFrame& Stack, RESULT_DECL);
    void execEmptySettingsData(FFrame& Stack, RESULT_DECL);
    void execSetSettingsData(FFrame& Stack, RESULT_DECL);
    void execSetSettingsDataBlob(FFrame& Stack, RESULT_DECL);
    void execSetSettingsDataDateTime(FFrame& Stack, RESULT_DECL);
    void execSetSettingsDataInt(FFrame& Stack, RESULT_DECL);
    void execSetSettingsDataFloat(FFrame& Stack, RESULT_DECL);
    void execSetSettingsDataString(FFrame& Stack, RESULT_DECL);
};

class UOnlineGameSearch : public USettings
{
public:
    INT MaxSearchResults;
    FLocalizedStringSetting Query;
    BITFIELD bIsLanQuery : 1;
    BITFIELD bUsesArbitration : 1;
    BITFIELD bIsSearchInProgress : 1;
    class UClass* GameSettingsClass;
    TArray<FOnlineGameSearchResult> Results;
};

class UOnlineGameSettings : public USettings
{
public:
    INT NumPublicConnections;
    INT NumPrivateConnections;
    INT NumOpenPublicConnections;
    INT NumOpenPrivateConnections;
    BYTE ServerNonce[8];
    INT MaxSearchResults;
    BITFIELD bShouldAdvertise : 1;
    BITFIELD bIsLanMatch : 1;
    BITFIELD bUsesStats : 1;
    BITFIELD bAllowJoinInProgress : 1;
    BITFIELD bAllowInvites : 1;
    BITFIELD bUsesPresence : 1;
    BITFIELD bAllowJoinViaPresence : 1;
    BITFIELD bUsesArbitration : 1;
    BITFIELD bWasFromInvite : 1;
    FString OwningPlayerName;
    FUniqueNetId OwningPlayerId;
    INT PingInMs;
};

class UOnlineProfileSettings : public UObject
{
public:
    INT VersionNumber;
    TArray<INT> ProfileSettingIds;
    TArray<FOnlineProfileSetting> ProfileSettings;
    TArray<FOnlineProfileSetting> DefaultSettings;
    TArray<FIdToStringMapping> OwnerMappings;
    TArray<FOnlineProfileSettingMetaData> ProfileMappings;
    BYTE AsyncState;

    void execSetDefaultVersionNumber(FFrame& Stack, RESULT_DECL);
    void execGetVersionNumber(FFrame& Stack, RESULT_DECL);
    void execAppendVersionToSettings(FFrame& Stack, RESULT_DECL);
    void execAppendVersionToReadIds(FFrame& Stack, RESULT_DECL);
    void execSetToDefaults(FFrame& Stack, RESULT_DECL);
    void execSetProfileSettingValueInt(FFrame& Stack, RESULT_DECL);
    void execSetProfileSettingValueId(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValueFloat(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValueInt(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValueId(FFrame& Stack, RESULT_DECL);
    void execSetProfileSettingValue(FFrame& Stack, RESULT_DECL);
    void execSetProfileSettingValueByName(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValueByName(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValues(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValueName(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingValue(FFrame& Stack, RESULT_DECL);
    void execIsProfileSettingIdMapped(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingName(FFrame& Stack, RESULT_DECL);
    void execGetProfileSettingId(FFrame& Stack, RESULT_DECL);
};

class UOnlineStats : public UObject
{
public:
    TArray<FStringIdToStringMapping> ViewIdMappings;
};

class UOnlineStatsRead : public UOnlineStats
{
public:
    INT ViewId;
    TArray<INT> ColumnIds;
    INT TotalRowsInView;
    TArray<FOnlineStatsRow> Rows;
    TArray<FColumnMetaData> ColumnMappings;
    FScriptDelegate __OnStatsReadComplete__Delegate;
};

class UOnlineStatsWrite : public UOnlineStats
{
public:
    TArray<FStringIdToStringMapping> StatMappings;
    TArray<FSettingsProperty> Properties;
    TArray<INT> ViewIds;
    TArray<INT> ArbitratedViewIds;
    INT RatingId;
    FScriptDelegate __OnStatsWriteComplete__Delegate;

    void execDecrementIntStat(FFrame& Stack, RESULT_DECL);
    void execDecrementFloatStat(FFrame& Stack, RESULT_DECL);
    void execIncrementIntStat(FFrame& Stack, RESULT_DECL);
    void execIncrementFloatStat(FFrame& Stack, RESULT_DECL);
    void execSetIntStat(FFrame& Stack, RESULT_DECL);
    void execSetFloatStat(FFrame& Stack, RESULT_DECL);
    void execGetStatName(FFrame& Stack, RESULT_DECL);
    void execGetStatId(FFrame& Stack, RESULT_DECL);
};

class UParticleEmitterInstance : public UObject
{
public:
};

class UParticleBeam2EmitterInstance : public UParticleEmitterInstance
{
public:
};

class UParticleBeamEmitterInstance : public UParticleEmitterInstance
{
public:
};

class UParticleDataManager : public UObject
{
public:
};

class UParticleEmitter : public UObject
{
public:
    FName EmitterName;
    BITFIELD UseLocalSpace : 1;
    BITFIELD KillOnDeactivate : 1;
    BITFIELD bKillOnCompleted : 1;
    BITFIELD ScaleUV : 1;
    BITFIELD DirectUV : 1;
    BITFIELD bEnabled : 1;
    BITFIELD ConvertedModules : 1;
    FRawDistributionFloat SpawnRate;
    FLOAT EmitterDuration;
    INT EmitterLoops;
    class UParticleModuleRequired* RequiredModule;
    BYTE ParticleBurstMethod;
    BYTE InterpolationMethod;
    BYTE EmitterRenderMode;
    TArray<FParticleBurst> BurstList;
    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    FLOAT RandomImageTime;
    INT RandomImageChanges;
    INT SubUVDataOffset;
    FColor EmitterEditorColor;
    TArray<class UParticleLODLevel*> LODLevels;
    TArray<class UParticleModule*> Modules;
    class UParticleModule* TypeDataModule;
    TArray<class UParticleModule*> SpawnModules;
    TArray<class UParticleModule*> UpdateModules;
    INT PeakActiveParticles;
    TArray<FLOAT> LODSpawnRatios;
    INT InitialAllocationCount;
};

class UParticleLODLevel : public UObject
{
public:
    INT Level;
    INT LevelSetting;
    BITFIELD bEnabled : 1;
    BITFIELD ConvertedModules : 1;
    class UParticleModuleRequired* RequiredModule;
    TArray<class UParticleModule*> Modules;
    class UParticleModule* TypeDataModule;
    TArray<class UParticleModule*> SpawnModules;
    TArray<class UParticleModule*> UpdateModules;
    INT PeakActiveParticles;
};

class UParticleMeshEmitter : public UParticleEmitter
{
public:
};

class UParticleMeshEmitterInstance : public UParticleEmitterInstance
{
public:
};

class UParticleModule : public UObject
{
public:
    BITFIELD bSpawnModule : 1;
    BITFIELD bUpdateModule : 1;
    BITFIELD bCurvesAsColor : 1;
    BITFIELD b3DDrawMode : 1;
    BITFIELD bSupported3DDrawMode : 1;
    BITFIELD bEnabled : 1;
    BITFIELD bEditable : 1;
    FColor ModuleEditorColor;
};

class UParticleModuleAccelerationBase : public UParticleModule
{
public:
};

class UParticleModuleAcceleration : public UParticleModuleAccelerationBase
{
public:
    FRawDistributionVector Acceleration;
};

class UParticleModuleAccelerationOverLifetime : public UParticleModuleAccelerationBase
{
public:
    FRawDistributionVector AccelOverLife;
};

class UParticleModuleAttractorBase : public UParticleModule
{
public:
};

class UParticleModuleAttractorLine : public UParticleModuleAttractorBase
{
public:
    FVector EndPoint0;
    FVector EndPoint1;
    FRawDistributionFloat Range;
    FRawDistributionFloat Strength;
};

class UParticleModuleAttractorParticle : public UParticleModuleAttractorBase
{
public:
    FName EmitterName;
    FRawDistributionFloat Range;
    BITFIELD bStrengthByDistance : 1;
    BITFIELD bAffectBaseVelocity : 1;
    BITFIELD bRenewSource : 1;
    BITFIELD bInheritSourceVel : 1;
    FRawDistributionFloat Strength;
    BYTE SelectionMethod;
    INT LastSelIndex;
};

class UParticleModuleAttractorPoint : public UParticleModuleAttractorBase
{
public:
    FRawDistributionVector Position;
    FRawDistributionFloat Range;
    FRawDistributionFloat Strength;
    BITFIELD StrengthByDistance : 1;
    BITFIELD bAffectBaseVelocity : 1;
    BITFIELD bOverrideVelocity : 1;
};

class UParticleModuleBeamBase : public UParticleModule
{
public:
};

class UParticleModuleBeamNoise : public UParticleModuleBeamBase
{
public:
    BITFIELD bNoise : 1;
    BITFIELD bLowFreq_Enabled : 1;
    BITFIELD bNRScaleEmitterTime : 1;
    BITFIELD bMoving : 1;
    BITFIELD bSmooth : 1;
    BITFIELD bNoiseLock : 1;
    BITFIELD bOscillate : 1;
    BITFIELD bUseNoiseTangents : 1;
    BITFIELD bTargetNoise : 1;
    INT Frequency;
    FRawDistributionVector NoiseRange;
    FRawDistributionFloat NoiseRangeScale;
    FRawDistributionVector NoiseSpeed;
    FLOAT NoiseLockRadius;
    FLOAT NoiseLockTime;
    FLOAT NoiseTension;
    FRawDistributionFloat NoiseTangentStrength;
    INT NoiseTessellation;
};

class UParticleModuleBeamSource : public UParticleModuleBeamBase
{
public:
    BYTE SourceMethod;
    BYTE SourceTangentMethod;
    FName SourceName;
    BITFIELD bSourceAbsolute : 1;
    BITFIELD bLockSource : 1;
    BITFIELD bLockSourceTangent : 1;
    BITFIELD bLockSourceStength : 1;
    FRawDistributionVector Source;
    FRawDistributionVector SourceTangent;
    FRawDistributionFloat SourceStrength;
};

class UParticleModuleBeamTarget : public UParticleModuleBeamBase
{
public:
    BYTE TargetMethod;
    BYTE TargetTangentMethod;
    FName TargetName;
    FRawDistributionVector Target;
    BITFIELD bTargetAbsolute : 1;
    BITFIELD bLockTarget : 1;
    BITFIELD bLockTargetTangent : 1;
    BITFIELD bLockTargetStength : 1;
    FRawDistributionVector TargetTangent;
    FRawDistributionFloat TargetStrength;
    FLOAT LockRadius;
};

class UParticleModuleCollisionBase : public UParticleModule
{
public:
};

class UParticleModuleCollision : public UParticleModuleCollisionBase
{
public:
    FRawDistributionVector DampingFactor;
    FRawDistributionVector DampingFactorRotation;
    FRawDistributionFloat MaxCollisions;
    BYTE CollisionCompletionOption;
    BITFIELD bApplyPhysics : 1;
    BITFIELD bPawnsDoNotDecrementCount : 1;
    BITFIELD bOnlyVerticalNormalsDecrementCount : 1;
    FRawDistributionFloat ParticleMass;
    FLOAT VerticalFudgeFactor;
};

class UParticleModuleColorBase : public UParticleModule
{
public:
};

class UParticleModuleColor : public UParticleModuleColorBase
{
public:
    FRawDistributionVector StartColor;
    FRawDistributionFloat StartAlpha;
    BITFIELD bClampAlpha : 1;
};

class UParticleModuleColorByParameter : public UParticleModuleColorBase
{
public:
    FName ColorParam;
    FColor DefaultColor;
};

class UParticleModuleColorOverLife : public UParticleModuleColorBase
{
public:
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
    BITFIELD bClampAlpha : 1;
};

class UParticleModuleColorScaleOverLife : public UParticleModuleColorBase
{
public:
    FRawDistributionVector ColorScaleOverLife;
    FRawDistributionFloat AlphaScaleOverLife;
    BITFIELD bEmitterTime : 1;
};

class UParticleModuleLifetimeBase : public UParticleModule
{
public:
};

class UParticleModuleLifetime : public UParticleModuleLifetimeBase
{
public:
    FRawDistributionFloat Lifetime;
};

class UParticleModuleLocationBase : public UParticleModule
{
public:
};

class UParticleModuleLocation : public UParticleModuleLocationBase
{
public:
    FRawDistributionVector StartLocation;
};

class UParticleModuleLocationDirect : public UParticleModuleLocationBase
{
public:
    FRawDistributionVector Location;
    FRawDistributionVector LocationOffset;
    FRawDistributionVector ScaleFactor;
    FRawDistributionVector Direction;
};

class UParticleModuleLocationEmitter : public UParticleModuleLocationBase
{
public:
    FName EmitterName;
    BYTE SelectionMethod;
    BITFIELD InheritSourceVelocity : 1;
    BITFIELD bInheritSourceRotation : 1;
    FLOAT InheritSourceVelocityScale;
    FLOAT InheritSourceRotationScale;
};

class UParticleModuleLocationEmitterDirect : public UParticleModuleLocationBase
{
public:
    FName EmitterName;
};

class UParticleModuleLocationPrimitiveBase : public UParticleModuleLocationBase
{
public:
    BITFIELD Positive_X : 1;
    BITFIELD Positive_Y : 1;
    BITFIELD Positive_Z : 1;
    BITFIELD Negative_X : 1;
    BITFIELD Negative_Y : 1;
    BITFIELD Negative_Z : 1;
    BITFIELD SurfaceOnly : 1;
    BITFIELD Velocity : 1;
    FRawDistributionFloat VelocityScale;
    FRawDistributionVector StartLocation;
};

class UParticleModuleLocationPrimitiveCylinder : public UParticleModuleLocationPrimitiveBase
{
public:
    BITFIELD RadialVelocity : 1;
    FRawDistributionFloat StartRadius;
    FRawDistributionFloat StartHeight;
    BYTE HeightAxis;
};

class UParticleModuleLocationPrimitiveSphere : public UParticleModuleLocationPrimitiveBase
{
public:
    FRawDistributionFloat StartRadius;
};

class UParticleModuleRotationBase : public UParticleModule
{
public:
};

class UParticleModuleMeshRotation : public UParticleModuleRotationBase
{
public:
    FRawDistributionVector StartRotation;
    BITFIELD bInheritParent : 1;
};

class UParticleModuleRotationRateBase : public UParticleModule
{
public:
};

class UParticleModuleMeshRotationRate : public UParticleModuleRotationRateBase
{
public:
    FRawDistributionVector StartRotationRate;
};

class UParticleModuleOrientationBase : public UParticleModule
{
public:
};

class UParticleModuleOrientationAxisLock : public UParticleModuleOrientationBase
{
public:
    BYTE LockAxisFlags;
};

class UParticleModuleRequired : public UParticleModule
{
public:
    BITFIELD bUseLocalSpace : 1;
    BITFIELD bKillOnDeactivate : 1;
    BITFIELD bKillOnCompleted : 1;
    BITFIELD bEmitterDurationUseRange : 1;
    BITFIELD bDurationRecalcEachLoop : 1;
    BITFIELD bUseMaxDrawCount : 1;
    BITFIELD bDelayFirstLoopOnly : 1;
    BITFIELD bScaleUV : 1;
    BITFIELD bDirectUV : 1;
    FLOAT EmitterDuration;
    FLOAT EmitterDurationLow;
    INT EmitterLoops;
    INT MaxDrawCount;
    FRawDistributionFloat SpawnRate;
    BYTE ParticleBurstMethod;
    BYTE InterpolationMethod;
    BYTE EmitterRenderMode;
    TArray<FParticleBurst> BurstList;
    FLOAT EmitterDelay;
    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    FLOAT RandomImageTime;
    INT RandomImageChanges;
    FColor EmitterEditorColor;
};

class UParticleModuleRotation : public UParticleModuleRotationBase
{
public:
    FRawDistributionFloat StartRotation;
};

class UParticleModuleRotationOverLifetime : public UParticleModuleRotationBase
{
public:
    FRawDistributionFloat RotationOverLife;
    BITFIELD Scale : 1;
};

class UParticleModuleRotationRate : public UParticleModuleRotationRateBase
{
public:
    FRawDistributionFloat StartRotationRate;
};

class UParticleModuleRotationRateMultiplyLife : public UParticleModuleRotationRateBase
{
public:
    FRawDistributionFloat LifeMultiplier;
};

class UParticleModuleSizeBase : public UParticleModule
{
public:
};

class UParticleModuleSize : public UParticleModuleSizeBase
{
public:
    FRawDistributionVector StartSize;
};

class UParticleModuleSizeMultiplyLife : public UParticleModuleSizeBase
{
public:
    FRawDistributionVector LifeMultiplier;
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
};

class UParticleModuleSizeMultiplyVelocity : public UParticleModuleSizeBase
{
public:
    FRawDistributionVector VelocityMultiplier;
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
};

class UParticleModuleSizeScale : public UParticleModuleSizeBase
{
public:
    FRawDistributionVector SizeScale;
    BITFIELD EnableX : 1;
    BITFIELD EnableY : 1;
    BITFIELD EnableZ : 1;
};

class UParticleModuleSubUVBase : public UParticleModule
{
public:
};

class UParticleModuleSubUV : public UParticleModuleSubUVBase
{
public:
    FRawDistributionFloat SubImageIndex;
};

class UParticleModuleSubUVDirect : public UParticleModuleSubUVBase
{
public:
    FRawDistributionVector SubUVPosition;
    FRawDistributionVector SubUVSize;
};

class UParticleModuleSubUVSelect : public UParticleModuleSubUVBase
{
public:
    FRawDistributionVector SubImageSelect;
};

class UParticleModuleTrailBase : public UParticleModule
{
public:
};

class UParticleModuleTrailSource : public UParticleModuleTrailBase
{
public:
    BYTE SourceMethod;
    BYTE SelectionMethod;
    FName SourceName;
    FRawDistributionFloat SourceStrength;
    BITFIELD bLockSourceStength : 1;
    BITFIELD bInheritRotation : 1;
    INT SourceOffsetCount;
    TArray<FVector> SourceOffsetDefaults;
};

class UParticleModuleTrailSpawn : public UParticleModuleTrailBase
{
public:
    BYTE SpawnMethod;
    class UDistributionFloat* SpawnVelocity;
    FLOAT VelocityScale;
    class UDistributionVector* SpawnDistance;
    class UDistributionFloatParticleParameter* SpawnDistanceMap;
    FLOAT MinSpawnVelocity;
};

class UParticleModuleTrailTaper : public UParticleModuleTrailBase
{
public:
    BYTE TaperMethod;
    FRawDistributionFloat TaperFactor;
};

class UParticleModuleTypeDataBase : public UParticleModule
{
public:
};

class UParticleModuleTypeDataBeam : public UParticleModuleTypeDataBase
{
public:
    BYTE BeamMethod;
    BYTE EndPointMethod;
    FRawDistributionFloat Distance;
    FRawDistributionVector EndPoint;
    INT TessellationFactor;
    FRawDistributionFloat EmitterStrength;
    FRawDistributionFloat TargetStrength;
    FRawDistributionVector EndPointDirection;
    INT TextureTile;
    BITFIELD RenderGeometry : 1;
    BITFIELD RenderDirectLine : 1;
    BITFIELD RenderLines : 1;
    BITFIELD RenderTessellation : 1;
};

class UParticleModuleTypeDataBeam2 : public UParticleModuleTypeDataBase
{
public:
    BYTE BeamMethod;
    BYTE TaperMethod;
    INT TessellationFactor;
    INT TextureTile;
    FLOAT TextureTileDistance;
    INT Sheets;
    INT MaxBeamCount;
    FLOAT Speed;
    INT InterpolationPoints;
    BITFIELD bAlwaysOn : 1;
    BITFIELD bSourceDirect : 1;
    BITFIELD bTargetDirect : 1;
    BITFIELD bNoise : 1;
    BITFIELD bMoving : 1;
    BITFIELD bSmooth : 1;
    BITFIELD bNoiseLock : 1;
    BITFIELD RenderGeometry : 1;
    BITFIELD RenderDirectLine : 1;
    BITFIELD RenderLines : 1;
    BITFIELD RenderTessellation : 1;
    FName BranchParentName;
    FRawDistributionVector Source;
    FRawDistributionFloat SourceStrength;
    FName SourceName;
    FRawDistributionFloat Distance;
    FRawDistributionVector Target;
    FLOAT LockRadius;
    FRawDistributionFloat TargetStrength;
    FName TargetName;
    TArray<FBeamTargetData> MultipleTargets;
    INT Frequency;
    FRawDistributionVector NoiseRange;
    FRawDistributionVector NoiseSpeed;
    FLOAT NoiseLockTime;
    FLOAT NoiseTension;
    FRawDistributionFloat TaperFactor;
    FRawDistributionFloat TaperScale;
};

class UParticleModuleTypeDataMesh : public UParticleModuleTypeDataBase
{
public:
    class UStaticMesh* Mesh;
    BITFIELD CastShadows : 1;
    BITFIELD DoCollisions : 1;
    BYTE MeshAlignment;
};

class UParticleModuleTypeDataNxFluid : public UParticleModuleTypeDataBase
{
public:
    INT MaxParticles;
    FLOAT RestParticlesPerMeter;
    FLOAT RestDensity;
    FLOAT KernelRadiusMultiplier;
    FLOAT MotionLimitMultiplier;
    INT PacketSizeMultiplier;
    FLOAT Stiffness;
    FLOAT Viscosity;
    FLOAT Damping;
    FLOAT StaticCollisionRestitution;
    FLOAT StaticCollisionAdhesion;
    FLOAT DynamicCollisionRestitution;
    FLOAT DynamicCollisionAdhesion;
    BYTE SimulationMethod;
    BYTE EmitterType;
    BYTE EmitterShape;
    BITFIELD bCollisionMethodStatic : 1;
    BITFIELD bCollisionMethodDynamic : 1;
    BITFIELD bDensityAffectsDrawScale : 1;
    FLOAT DensityDrawScale;
    INT EmitterMaxParticles;
    FLOAT EmitterDimX;
    FLOAT EmitterDimY;
    FVector EmitterRandomPos;
    FLOAT EmitterRandomAngle;
    FLOAT EmitterFluidVelocityMagnitude;
    FLOAT EmitterRate;
    FLOAT EmitterParticleLifetime;
};

class UParticleModuleTypeDataSubUV : public UParticleModuleTypeDataBase
{
public:
    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    BYTE InterpolationMethod;
    BITFIELD DirectUV : 1;
};

class UParticleModuleTypeDataTrail : public UParticleModuleTypeDataBase
{
public:
    BITFIELD RenderGeometry : 1;
    BITFIELD RenderLines : 1;
    BITFIELD RenderTessellation : 1;
    BITFIELD Tapered : 1;
    BITFIELD SpawnByDistance : 1;
    INT TessellationFactor;
    FRawDistributionFloat Tension;
    FVector SpawnDistance;
};

class UParticleModuleTypeDataTrail2 : public UParticleModuleTypeDataBase
{
public:
    INT TessellationFactor;
    FLOAT TessellationFactorDistance;
    FLOAT TessellationStrength;
    INT TextureTile;
    INT Sheets;
    INT MaxTrailCount;
    INT MaxParticleInTrailCount;
    BITFIELD RenderGeometry : 1;
    BITFIELD RenderDirectLine : 1;
    BITFIELD RenderLines : 1;
    BITFIELD RenderTessellation : 1;
};

class UParticleModuleUberBase : public UParticleModule
{
public:
    TArray<FName> RequiredModules;
};

class UParticleModuleUberLTISIVCL : public UParticleModuleUberBase
{
public:
    FRawDistributionFloat Lifetime;
    FRawDistributionVector StartSize;
    FRawDistributionVector StartVelocity;
    FRawDistributionFloat StartVelocityRadial;
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
};

class UParticleModuleUberLTISIVCLIL : public UParticleModuleUberBase
{
public:
    FRawDistributionFloat Lifetime;
    FRawDistributionVector StartSize;
    FRawDistributionVector StartVelocity;
    FRawDistributionFloat StartVelocityRadial;
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
    FRawDistributionVector StartLocation;
};

class UParticleModuleUberLTISIVCLILIRSSBLIRR : public UParticleModuleUberBase
{
public:
    FRawDistributionFloat Lifetime;
    FRawDistributionVector StartSize;
    FRawDistributionVector StartVelocity;
    FRawDistributionFloat StartVelocityRadial;
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
    FRawDistributionVector StartLocation;
    FRawDistributionFloat StartRotation;
    FRawDistributionVector SizeLifeMultiplier;
    BITFIELD SizeMultiplyX : 1;
    BITFIELD SizeMultiplyY : 1;
    BITFIELD SizeMultiplyZ : 1;
    FRawDistributionFloat StartRotationRate;
};

class UParticleModuleUberRainDrops : public UParticleModuleUberBase
{
public:
    FLOAT LifetimeMin;
    FLOAT LifetimeMax;
    FVector StartSizeMin;
    FVector StartSizeMax;
    FVector StartVelocityMin;
    FVector StartVelocityMax;
    FLOAT StartVelocityRadialMin;
    FLOAT StartVelocityRadialMax;
    FVector ColorOverLife;
    FLOAT AlphaOverLife;
    BITFIELD bIsUsingCylinder : 1;
    BITFIELD bPositive_X : 1;
    BITFIELD bPositive_Y : 1;
    BITFIELD bPositive_Z : 1;
    BITFIELD bNegative_X : 1;
    BITFIELD bNegative_Y : 1;
    BITFIELD bNegative_Z : 1;
    BITFIELD bSurfaceOnly : 1;
    BITFIELD bVelocity : 1;
    BITFIELD bRadialVelocity : 1;
    FLOAT PC_VelocityScale;
    FVector PC_StartLocation;
    FLOAT PC_StartRadius;
    FLOAT PC_StartHeight;
    BYTE PC_HeightAxis;
    FVector StartLocationMin;
    FVector StartLocationMax;
};

class UParticleModuleUberRainImpacts : public UParticleModuleUberBase
{
public:
    FRawDistributionFloat Lifetime;
    FRawDistributionVector StartSize;
    FRawDistributionVector StartRotation;
    BITFIELD bInheritParent : 1;
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
    BITFIELD bIsUsingCylinder : 1;
    BITFIELD bPositive_X : 1;
    BITFIELD bPositive_Y : 1;
    BITFIELD bPositive_Z : 1;
    BITFIELD bNegative_X : 1;
    BITFIELD bNegative_Y : 1;
    BITFIELD bNegative_Z : 1;
    BITFIELD bSurfaceOnly : 1;
    BITFIELD bVelocity : 1;
    BITFIELD bRadialVelocity : 1;
    FRawDistributionVector LifeMultiplier;
    FRawDistributionFloat PC_VelocityScale;
    FRawDistributionVector PC_StartLocation;
    FRawDistributionFloat PC_StartRadius;
    FRawDistributionFloat PC_StartHeight;
    BYTE PC_HeightAxis;
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
};

class UParticleModuleUberRainSplashA : public UParticleModuleUberBase
{
public:
    FRawDistributionFloat Lifetime;
    FRawDistributionVector StartSize;
    FRawDistributionVector StartRotation;
    BITFIELD bInheritParent : 1;
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
    FRawDistributionVector LifeMultiplier;
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
};

class UParticleModuleUberRainSplashB : public UParticleModuleUberBase
{
public:
    FRawDistributionFloat Lifetime;
    FRawDistributionVector StartSize;
    FRawDistributionVector ColorOverLife;
    FRawDistributionFloat AlphaOverLife;
    FRawDistributionVector LifeMultiplier;
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
    FRawDistributionFloat StartRotationRate;
};

class UParticleModuleVelocityBase : public UParticleModule
{
public:
};

class UParticleModuleVelocity : public UParticleModuleVelocityBase
{
public:
    FRawDistributionVector StartVelocity;
    FRawDistributionFloat StartVelocityRadial;
};

class UParticleModuleVelocityInheritParent : public UParticleModuleVelocityBase
{
public:
    FRawDistributionVector Scale;
};

class UParticleModuleVelocityOverLifetime : public UParticleModuleVelocityBase
{
public:
    FRawDistributionVector VelOverLife;
    BITFIELD Absolute : 1;
};

class UParticleSpriteEmitter : public UParticleEmitter
{
public:
    BYTE ScreenAlignment;
    class UMaterialInstance* Material;
};

class UParticleSpriteEmitterInstance : public UParticleEmitterInstance
{
public:
};

class UParticleSpriteNxFluidEmitterInstance : public UParticleSpriteEmitterInstance
{
public:
};

class UParticleSpriteSubUVEmitter : public UParticleSpriteEmitter
{
public:
};

class UParticleSpriteSubUVEmitterInstance : public UParticleEmitterInstance
{
public:
};

class UParticleTrail2EmitterInstance : public UParticleEmitterInstance
{
public:
};

class UParticleTrailEmitterInstance : public UParticleEmitterInstance
{
public:
};

class APawn : public AActor
{
public:
    FLOAT MaxStepHeight;
    FLOAT MaxJumpHeight;
    FLOAT WalkableFloorZ;
    class AController* Controller;
    class APawn* NextPawn;
    FLOAT NetRelevancyTime;
    class APlayerController* LastRealViewer;
    class AActor* LastViewer;
    BITFIELD bUpAndOut : 1;
    BITFIELD bIsWalking : 1;
    BITFIELD bWantsToCrouch : 1;
    BITFIELD bIsCrouched : 1;
    BITFIELD bTryToUncrouch : 1;
    BITFIELD bCanCrouch : 1;
    BITFIELD bCrawler : 1;
    BITFIELD bReducedSpeed : 1;
    BITFIELD bJumpCapable : 1;
    BITFIELD bCanJump : 1;
    BITFIELD bCanWalk : 1;
    BITFIELD bCanSwim : 1;
    BITFIELD bCanFly : 1;
    BITFIELD bCanClimbLadders : 1;
    BITFIELD bCanStrafe : 1;
    BITFIELD bAvoidLedges : 1;
    BITFIELD bStopAtLedges : 1;
    BITFIELD bCountJumps : 1;
    BITFIELD bSimulateGravity : 1;
    BITFIELD bIgnoreForces : 1;
    BITFIELD bCanWalkOffLedges : 1;
    BITFIELD bCanBeBaseForPawns : 1;
    BITFIELD bClientCollision : 1;
    BITFIELD bSimGravityDisabled : 1;
    BITFIELD bDirectHitWall : 1;
    BITFIELD bPushesRigidBodies : 1;
    BITFIELD bForceFloorCheck : 1;
    BITFIELD bForceKeepAnchor : 1;
    BITFIELD bCanMantle : 1;
    BITFIELD bCanClimbCeilings : 1;
    BITFIELD bCanSwatTurn : 1;
    BITFIELD bIsFemale : 1;
    BITFIELD bCanPickupInventory : 1;
    BITFIELD bAmbientCreature : 1;
    BITFIELD bLOSHearing : 1;
    BITFIELD bMuffledHearing : 1;
    BITFIELD bAroundCornerHearing : 1;
    BITFIELD bDontPossess : 1;
    BITFIELD bAutoFire : 1;
    BITFIELD bRollToDesired : 1;
    BITFIELD bStationary : 1;
    BITFIELD bCachedRelevant : 1;
    BITFIELD bSpecialHUD : 1;
    BITFIELD bNoWeaponFiring : 1;
    BITFIELD bCanUse : 1;
    BITFIELD bRunPhysicsWithNoController : 1;
    BITFIELD bForceMaxAccel : 1;
    BITFIELD bForceRMVelocity : 1;
    BITFIELD bForceRegularVelocity : 1;
    BITFIELD bPlayedDeath : 1;
    FLOAT UncrouchTime;
    FLOAT CrouchHeight;
    FLOAT CrouchRadius;
    INT FullHeight;
    BYTE PathSearchType;
    BYTE Visibility;
    BYTE RemoteViewPitch;
    BYTE FlashCount;
    BYTE FiringMode;
    FLOAT DesiredSpeed;
    FLOAT MaxDesiredSpeed;
    FLOAT HearingThreshold;
    FLOAT Alertness;
    FLOAT SightRadius;
    FLOAT PeripheralVision;
    FLOAT AvgPhysicsTime;
    FLOAT MeleeRange;
    class ANavigationPoint* Anchor;
    class ANavigationPoint* LastAnchor;
    FLOAT FindAnchorFailedTime;
    FLOAT LastValidAnchorTime;
    FLOAT DestinationOffset;
    FLOAT NextPathRadius;
    FVector SerpentineDir;
    FLOAT SerpentineDist;
    FLOAT SerpentineTime;
    FLOAT SpawnTime;
    INT MaxPitchLimit;
    FLOAT GroundSpeed;
    FLOAT WaterSpeed;
    FLOAT AirSpeed;
    FLOAT LadderSpeed;
    FLOAT AccelRate;
    FLOAT JumpZ;
    FLOAT OutofWaterZ;
    FLOAT MaxOutOfWaterStepHeight;
    FLOAT AirControl;
    FLOAT WalkingPct;
    FLOAT CrouchedPct;
    FLOAT MaxFallSpeed;
    FLOAT AIMaxFallSpeedFactor;
    FLOAT BaseEyeHeight;
    FLOAT EyeHeight;
    FVector Floor;
    FLOAT SplashTime;
    FLOAT OldZ;
    class APhysicsVolume* HeadVolume;
    INT Health;
    FLOAT BreathTime;
    FLOAT UnderWaterTime;
    FLOAT LastPainTime;
    FVector RMVelocity;
    FVector noise1spot;
    FLOAT noise1time;
    class APawn* noise1other;
    FLOAT noise1loudness;
    FVector noise2spot;
    FLOAT noise2time;
    class APawn* noise2other;
    FLOAT noise2loudness;
    FLOAT SoundDampening;
    FLOAT DamageScaling;
    FString MenuName;
    class UClass* ControllerClass;
    class APlayerReplicationInfo* PlayerReplicationInfo;
    class ALadderVolume* OnLadder;
    FName LandMovementState;
    FName WaterMovementState;
    class APlayerStart* LastStartSpot;
    FLOAT LastStartTime;
    FVector TakeHitLocation;
    class UClass* HitDamageType;
    FVector TearOffMomentum;
    class USkeletalMeshComponent* Mesh;
    class UCylinderComponent* CylinderComponent;
    FLOAT RBPushRadius;
    FLOAT RBPushStrength;
    class AVehicle* DrivenVehicle;
    FLOAT AlwaysRelevantDistanceSquared;
    FLOAT VehicleCheckRadius;
    class AController* LastHitBy;
    FLOAT ViewPitchMin;
    FLOAT ViewPitchMax;
    INT AllowedYawError;
    class UClass* InventoryManagerClass;
    class AInventoryManager* InvManager;
    class AWeapon* Weapon;
    FVector FlashLocation;
    INT ShotCount;
    class UPrimitiveComponent* PreRagdollCollisionComponent;

    void execGetVehicleBase(FFrame& Stack, RESULT_DECL);
    void execIsPlayerPawn(FFrame& Stack, RESULT_DECL);
    void execIsLocallyControlled(FFrame& Stack, RESULT_DECL);
    void execIsHumanControlled(FFrame& Stack, RESULT_DECL);
    void execTermRagdoll(FFrame& Stack, RESULT_DECL);
    void execInitRagdoll(FFrame& Stack, RESULT_DECL);
    void execSetPushesRigidBodies(FFrame& Stack, RESULT_DECL);
    void execForceCrouch(FFrame& Stack, RESULT_DECL);
    void execReachedPoint(FFrame& Stack, RESULT_DECL);
    void execReachedDestination(FFrame& Stack, RESULT_DECL);
    void execGetBestAnchor(FFrame& Stack, RESULT_DECL);
    void execSetAnchor(FFrame& Stack, RESULT_DECL);
    void execSetRemoteViewPitch(FFrame& Stack, RESULT_DECL);
    void execIsInvisible(FFrame& Stack, RESULT_DECL);
    void execIsValidTargetFor(FFrame& Stack, RESULT_DECL);
    void execSuggestJumpVelocity(FFrame& Stack, RESULT_DECL);
    void execValidAnchor(FFrame& Stack, RESULT_DECL);
};

class UPhysicalMaterial : public UObject
{
public:
    INT MaterialIndex;
    FLOAT Friction;
    FLOAT Restitution;
    FLOAT Density;
    FLOAT AngularDamping;
    FLOAT LinearDamping;
    FLOAT MagneticResponse;
    FLOAT WindResponse;
    FLOAT ImpactThreshold;
    FLOAT ImpactReFireDelay;
    class UParticleSystem* ImpactEffect;
    class USoundCue* ImpactSound;
    FLOAT SlideThreshold;
    FLOAT SlideReFireDelay;
    class UParticleSystem* SlideEffect;
    class USoundCue* SlideSound;
    class UPhysicalMaterial* Parent;
    class UPhysicalMaterialPropertyBase* PhysicalMaterialProperty;
};

class UPhysicalMaterialPropertyBase : public UObject
{
public:
};

class UPhysicsAsset : public UObject
{
public:
    class USkeletalMesh* DefaultSkelMesh;
    TArray<class URB_BodySetup*> BodySetup;
    TArray<class URB_ConstraintSetup*> ConstraintSetup;
    class UPhysicsAssetInstance* DefaultInstance;
};

class UPhysicsAssetInstance : public UObject
{
public:
    class AActor* Owner;
    INT RootBodyIndex;
    TArray<class URB_BodyInstance*> Bodies;
    TArray<class URB_ConstraintInstance*> Constraints;
    FMap_Mirror CollisionDisableTable;
    FLOAT LinearSpringScale;
    FLOAT LinearDampingScale;
    FLOAT LinearForceLimitScale;
    FLOAT AngularSpringScale;
    FLOAT AngularDampingScale;
    FLOAT AngularForceLimitScale;

    void execSetNamedBodiesBlockRigidBody(FFrame& Stack, RESULT_DECL);
    void execSetNamedRBBoneSprings(FFrame& Stack, RESULT_DECL);
    void execSetAllMotorsAngularDriveParams(FFrame& Stack, RESULT_DECL);
    void execSetNamedMotorsAngularPositionDrive(FFrame& Stack, RESULT_DECL);
    void execSetAllMotorsAngularPositionDrive(FFrame& Stack, RESULT_DECL);
    void execSetNamedBodiesOnlyCollideWithPawns(FFrame& Stack, RESULT_DECL);
    void execSetAllBodiesOnlyCollideWithPawns(FFrame& Stack, RESULT_DECL);
    void execSetNamedBodiesFixed(FFrame& Stack, RESULT_DECL);
    void execSetAllBodiesFixed(FFrame& Stack, RESULT_DECL);
    void execGetTotalMassBelowBone(FFrame& Stack, RESULT_DECL);
    void execSetAllMotorsAngularDriveStrength(FFrame& Stack, RESULT_DECL);
    void execSetAngularDriveScale(FFrame& Stack, RESULT_DECL);
    void execSetLinearDriveScale(FFrame& Stack, RESULT_DECL);
};

class UPickupDataProvider : public UUIDynamicDataProvider
{
public:
};

class APickupFactory : public ANavigationPoint
{
public:
    BITFIELD bOnlyReplicateHidden : 1;
    BITFIELD bPickupHidden : 1;
    BITFIELD bPredictRespawns : 1;
    BITFIELD bIsSuperItem : 1;
    class UClass* InventoryType;
    FLOAT RespawnEffectTime;
    FLOAT MaxDesireability;
    class UPrimitiveComponent* PickupMesh;
};

class UPlayerDataProvider : public UUIDynamicDataProvider
{
public:
};

class UPlayerInput : public UInput
{
public:
    BITFIELD bInvertMouse : 1;
    BITFIELD bWasForward : 1;
    BITFIELD bWasBack : 1;
    BITFIELD bWasLeft : 1;
    BITFIELD bWasRight : 1;
    BITFIELD bEdgeForward : 1;
    BITFIELD bEdgeBack : 1;
    BITFIELD bEdgeLeft : 1;
    BITFIELD bEdgeRight : 1;
    BITFIELD bEnableMouseSmoothing : 1;
    FLOAT DoubleClickTimer;
    FLOAT DoubleClickTime;
    FLOAT MouseSensitivity;
    FLOAT aBaseX;
    FLOAT aBaseY;
    FLOAT aBaseZ;
    FLOAT aMouseX;
    FLOAT aMouseY;
    FLOAT aForward;
    FLOAT aTurn;
    FLOAT aStrafe;
    FLOAT aUp;
    FLOAT aLookUp;
    FLOAT RawJoyUp;
    FLOAT RawJoyRight;
    FLOAT RawJoyLookRight;
    FLOAT RawJoyLookUp;
    FLOAT MoveForwardSpeed;
    FLOAT MoveStrafeSpeed;
    FLOAT LookRightScale;
    FLOAT LookUpScale;
    BYTE bStrafe;
    BYTE bXAxis;
    BYTE bYAxis;
    FLOAT ZeroTime[2];
    FLOAT SmoothedMouse[2];
    INT MouseSamples;
    FLOAT MouseSamplingTotal;
};

class UPlayerOwnerDataProvider : public UPlayerDataProvider
{
public:
    class UPlayerDataProvider* PlayerData;
};

class UPlayerOwnerDataStore : public UUIDataStore_GameState
{
public:
    FPlayerDataProviderTypes ProviderTypes;
    class UPlayerOwnerDataProvider* PlayerData;
    class UCurrentWeaponDataProvider* CurrentWeapon;
    TArray<class UWeaponDataProvider*> WeaponList;
    TArray<class UPowerupDataProvider*> PowerupList;
};

class APlayerReplicationInfo : public AReplicationInfo
{
public:
    FLOAT Score;
    FLOAT Deaths;
    BYTE Ping;
    BYTE PacketLoss;
    class AActor* PlayerLocationHint;
    INT NumLives;
    FString PlayerName;
    FString OldName;
    FString PreviousName;
    INT PlayerID;
    class ATeamInfo* Team;
    INT TeamID;
    BITFIELD bAdmin : 1;
    BITFIELD bIsFemale : 1;
    BITFIELD bIsSpectator : 1;
    BITFIELD bOnlySpectator : 1;
    BITFIELD bWaitingPlayer : 1;
    BITFIELD bReadyToPlay : 1;
    BITFIELD bOutOfLives : 1;
    BITFIELD bBot : 1;
    BITFIELD bHasFlag : 1;
    BITFIELD bHasBeenWelcomed : 1;
    BITFIELD bIsInactive : 1;
    BITFIELD bControllerVibrationAllowed : 1;
    INT StartTime;
    FString StringDead;
    FString StringSpectating;
    FString StringUnknown;
    INT GoalsScored;
    INT Kills;
    class UClass* GameMessageClass;
    FLOAT ExactPing;
    FString SavedNetworkAddress;
    FUniqueNetId UniqueId;

    void execUpdatePing(FFrame& Stack, RESULT_DECL);
    void execAreUniqueNetIdsEqual(FFrame& Stack, RESULT_DECL);
};

class UUISettingsProvider : public UUIPropertyDataProvider
{
public:
    FName ProviderTag;
};

class UPlayerSettingsProvider : public UUISettingsProvider
{
public:
};

class APlayerStart : public ANavigationPoint
{
public:
    BITFIELD bEnabled : 1;
    BITFIELD bPrimaryStart : 1;
};

class UPointLightComponent : public ULightComponent
{
public:
    FLOAT Radius;
    FLOAT FalloffExponent;
    FLOAT ShadowFalloffExponent;
    FMatrix CachedParentToWorld;
    FVector Translation;
    class UDrawLightRadiusComponent* PreviewLightRadius;

    void execSetTranslation(FFrame& Stack, RESULT_DECL);
};

class APointLight : public ALight
{
public:
};

class APointLightMovable : public APointLight
{
public:
};

class APointLightToggleable : public APointLight
{
public:
};

class APolyMarker : public AKeypoint
{
public:
};

class APortalMarker : public ANavigationPoint
{
public:
    class APortalTeleporter* MyPortal;
};

class ASceneCaptureActor : public AActor
{
public:
    class USceneCaptureComponent* SceneCapture;
};

class USceneCaptureComponent : public UActorComponent
{
public:
    BITFIELD bEnablePostProcess : 1;
    BITFIELD bEnableFog : 1;
    FColor ClearColor;
    BYTE ViewMode;
    INT SceneLOD;
    FLOAT FrameRate;
    void* CaptureInfo;
    BITFIELD bNeedsSceneUpdate : 1;
};

class USceneCaptureReflectComponent : public USceneCaptureComponent
{
public:
    class UTextureRenderTarget2D* TextureTarget;
    FLOAT ScaleFOV;
};

class ASceneCaptureReflectActor : public ASceneCaptureActor
{
public:
    class UStaticMeshComponent* StaticMesh;
    class UMaterialInstanceConstant* ReflectMaterialInst;
};

class USceneCapturePortalComponent : public USceneCaptureComponent
{
public:
    class UTextureRenderTarget2D* TextureTarget;
    FLOAT ScaleFOV;
    class AActor* ViewDestination;

    void execSetCaptureParameters(FFrame& Stack, RESULT_DECL);
};

class ASceneCapturePortalActor : public ASceneCaptureReflectActor
{
public:
};

class APortalTeleporter : public ASceneCapturePortalActor
{
public:
    class APortalTeleporter* SisterPortal;
    INT TextureResolutionX;
    INT TextureResolutionY;
    class APortalMarker* MyMarker;
    BITFIELD bMovablePortal : 1;
    BITFIELD bAlwaysTeleportNonPawns : 1;
    BITFIELD bCanTeleportVehicles : 1;

    void execCreatePortalTexture(FFrame& Stack, RESULT_DECL);
    void execTransformHitLocation(FFrame& Stack, RESULT_DECL);
    void execTransformVector(FFrame& Stack, RESULT_DECL);
    void execTransformActor(FFrame& Stack, RESULT_DECL);
};

class UPostProcessChain : public UObject
{
public:
    TArray<class UPostProcessEffect*> Effects;
};

class APotentialClimbWatcher : public AInfo
{
public:
};

class UPowerupDataProvider : public UInventoryDataProvider
{
public:
};

class UPrefab : public UObject
{
public:
    INT PrefabVersion;
    TArray<class UObject*> PrefabArchetypes;
    TArray<class UObject*> RemovedArchetypes;
    class USequence* PrefabSequence;
    class UTexture2D* PrefabPreview;
};

class APrefabInstance : public AActor
{
public:
    class UPrefab* TemplatePrefab;
    INT TemplateVersion;
    FScriptMap ArchetypeToInstanceMap;
    class USequence* SequenceInstance;
    INT PI_PackageVersion;
    INT PI_LicenseePackageVersion;
    TArray<BYTE> PI_Bytes;
    TArray<class UObject*> PI_CompleteObjects;
    TArray<class UObject*> PI_ReferencedObjects;
    TArray<FString> PI_SavedNames;
    FScriptMap PI_ObjectMap;
};

class AProjectile : public AActor
{
public:
    FLOAT Speed;
    FLOAT MaxSpeed;
    BITFIELD bSwitchToZeroCollision : 1;
    BITFIELD bBlockedByInstigator : 1;
    BITFIELD bBegunPlay : 1;
    BITFIELD bRotationFollowsVelocity : 1;
    class AActor* ZeroCollider;
    FLOAT Damage;
    FLOAT DamageRadius;
    FLOAT MomentumTransfer;
    class UClass* MyDamageType;
    class USoundCue* SpawnSound;
    class USoundCue* ImpactSound;
    class AController* InstigatorController;
    class AActor* ImpactedActor;
    FLOAT NetCullDistanceSquared;
    class UCylinderComponent* CylinderComponent;
};

class UProscribedReachSpec : public UReachSpec
{
public:
};

class URB_BodyInstance : public UObject
{
public:
    class UPrimitiveComponent* OwnerComponent;
    INT BodyIndex;
    FVector Velocity;
    FVector PreviousVelocity;
    INT SceneIndex;
    void* BodyData[2];
    void* BoneSpring;
    BITFIELD bEnableBoneSpringLinear : 1;
    BITFIELD bEnableBoneSpringAngular : 1;
    BITFIELD bDisableOnOverextension : 1;
    BITFIELD bTeleportOnOverextension : 1;
    BITFIELD bOnlyCollideWithPawns : 1;
    FLOAT BoneLinearSpring;
    FLOAT BoneLinearDamping;
    FLOAT BoneAngularSpring;
    FLOAT BoneAngularDamping;
    FLOAT OverextensionThreshold;
    FLOAT CustomGravityFactor;
    FLOAT LastEffectPlayedTime;

    void execSetBlockRigidBody(FFrame& Stack, RESULT_DECL);
    void execSetBoneSpringTarget(FFrame& Stack, RESULT_DECL);
    void execSetBoneSpringParams(FFrame& Stack, RESULT_DECL);
    void execEnableBoneSpring(FFrame& Stack, RESULT_DECL);
    void execSetOnlyCollideWithPawns(FFrame& Stack, RESULT_DECL);
    void execSetFixed(FFrame& Stack, RESULT_DECL);
};

class URB_BodySetup : public UKMeshProps
{
public:
    FName BoneName;
    BITFIELD bFixed : 1;
    BITFIELD bNoCollision : 1;
    BITFIELD bBlockZeroExtent : 1;
    BITFIELD bBlockNonZeroExtent : 1;
    BITFIELD bEnableContinuousCollisionDetection : 1;
    BITFIELD bAlwaysFullAnimWeight : 1;
    class UPhysicalMaterial* PhysMaterial;
    FLOAT MassScale;
    TArray<void*> CollisionGeom;
    TArray<FVector> CollisionGeomScale3D;
    TArray<FVector> PreCachedPhysScale;
    TArray<FKCachedConvexData> PreCachedPhysData;
    INT PreCachedPhysDataVersion;
};

class URB_ConstraintDrawComponent : public UPrimitiveComponent
{
public:
    class UMaterialInstance* LimitMaterial;
};

class URB_ConstraintInstance : public UObject
{
public:
    class AActor* Owner;
    class UPrimitiveComponent* OwnerComponent;
    INT ConstraintIndex;
    INT SceneIndex;
    BITFIELD bInHardware : 1;
    BITFIELD bLinearXPositionDrive : 1;
    BITFIELD bLinearXVelocityDrive : 1;
    BITFIELD bLinearYPositionDrive : 1;
    BITFIELD bLinearYVelocityDrive : 1;
    BITFIELD bLinearZPositionDrive : 1;
    BITFIELD bLinearZVelocityDrive : 1;
    BITFIELD bSwingPositionDrive : 1;
    BITFIELD bSwingVelocityDrive : 1;
    BITFIELD bTwistPositionDrive : 1;
    BITFIELD bTwistVelocityDrive : 1;
    BITFIELD bAngularSlerpDrive : 1;
    BITFIELD bTerminated : 1;
    void* ConstraintData;
    FVector LinearPositionTarget;
    FVector LinearVelocityTarget;
    FLOAT LinearDriveSpring;
    FLOAT LinearDriveDamping;
    FLOAT LinearDriveForceLimit;
    FQuat AngularPositionTarget;
    FVector AngularVelocityTarget;
    FLOAT AngularDriveSpring;
    FLOAT AngularDriveDamping;
    FLOAT AngularDriveForceLimit;

    void execSetAngularDOFLimitScale(FFrame& Stack, RESULT_DECL);
    void execSetAngularDriveParams(FFrame& Stack, RESULT_DECL);
    void execSetAngularVelocityTarget(FFrame& Stack, RESULT_DECL);
    void execSetAngularPositionTarget(FFrame& Stack, RESULT_DECL);
    void execSetLinearDriveParams(FFrame& Stack, RESULT_DECL);
    void execSetLinearVelocityTarget(FFrame& Stack, RESULT_DECL);
    void execSetLinearPositionTarget(FFrame& Stack, RESULT_DECL);
    void execSetAngularVelocityDrive(FFrame& Stack, RESULT_DECL);
    void execSetAngularPositionDrive(FFrame& Stack, RESULT_DECL);
    void execSetLinearVelocityDrive(FFrame& Stack, RESULT_DECL);
    void execSetLinearPositionDrive(FFrame& Stack, RESULT_DECL);
    void execGetConstraintLocation(FFrame& Stack, RESULT_DECL);
    void execTermConstraint(FFrame& Stack, RESULT_DECL);
};

class ARB_ConstraintActor : public AActor
{
public:
    class AActor* ConstraintActor1;
    class AActor* ConstraintActor2;
    class URB_ConstraintSetup* ConstraintSetup;
    class URB_ConstraintInstance* ConstraintInstance;
    BITFIELD bDisableCollision : 1;
    BITFIELD bUpdateActor1RefFrame : 1;
    BITFIELD bUpdateActor2RefFrame : 1;
    class AActor* PulleyPivotActor1;
    class AActor* PulleyPivotActor2;

    void execInitConstraint(FFrame& Stack, RESULT_DECL);
    void execSetDisableCollision(FFrame& Stack, RESULT_DECL);
};

class URB_ConstraintSetup : public UObject
{
public:
    FName JointName;
    FName ConstraintBone1;
    FName ConstraintBone2;
    FVector Pos1;
    FVector PriAxis1;
    FVector SecAxis1;
    FVector Pos2;
    FVector PriAxis2;
    FVector SecAxis2;
    FVector PulleyPivot1;
    FVector PulleyPivot2;
    FLinearDOFSetup LinearXSetup;
    FLinearDOFSetup LinearYSetup;
    FLinearDOFSetup LinearZSetup;
    BITFIELD bLinearLimitSoft : 1;
    BITFIELD bLinearBreakable : 1;
    BITFIELD bSwingLimited : 1;
    BITFIELD bTwistLimited : 1;
    BITFIELD bSwingLimitSoft : 1;
    BITFIELD bTwistLimitSoft : 1;
    BITFIELD bAngularBreakable : 1;
    BITFIELD bIsPulley : 1;
    BITFIELD bMaintainMinDistance : 1;
    FLOAT LinearLimitStiffness;
    FLOAT LinearLimitDamping;
    FLOAT LinearBreakThreshold;
    FLOAT Swing1LimitAngle;
    FLOAT Swing2LimitAngle;
    FLOAT TwistLimitAngle;
    FLOAT SwingLimitStiffness;
    FLOAT SwingLimitDamping;
    FLOAT TwistLimitStiffness;
    FLOAT TwistLimitDamping;
    FLOAT AngularBreakThreshold;
    FLOAT PulleyRatio;
};

class URB_BSJointSetup : public URB_ConstraintSetup
{
public:
};

class URB_DistanceJointSetup : public URB_ConstraintSetup
{
public:
};

class URB_Handle : public UActorComponent
{
public:
    class UPrimitiveComponent* GrabbedComponent;
    FName GrabbedBoneName;
    INT SceneIndex;
    BITFIELD bInHardware : 1;
    BITFIELD bRotationConstrained : 1;
    void* HandleData;
    void* KinActorData;
    FLOAT LinearDamping;
    FLOAT LinearStiffness;
    FLOAT AngularDamping;
    FLOAT AngularStiffness;
    FVector Destination;
    FVector StepSize;
    FVector Location;
    BITFIELD bInterpolating : 1;

    void execGetOrientation(FFrame& Stack, RESULT_DECL);
    void execSetOrientation(FFrame& Stack, RESULT_DECL);
    void execSetSmoothLocation(FFrame& Stack, RESULT_DECL);
    void execSetLocation(FFrame& Stack, RESULT_DECL);
    void execGrabComponent(FFrame& Stack, RESULT_DECL);
};

class URB_HingeSetup : public URB_ConstraintSetup
{
public:
};

class ARB_LineImpulseActor : public AActor
{
public:
    FLOAT ImpulseStrength;
    FLOAT ImpulseRange;
    BITFIELD bVelChange : 1;
    BITFIELD bStopAtFirstHit : 1;
    class UArrowComponent* Arrow;
    BYTE ImpulseCount;

    void execFireLineImpulse(FFrame& Stack, RESULT_DECL);
};

class URB_PrismaticSetup : public URB_ConstraintSetup
{
public:
};

class URB_PulleyJointSetup : public URB_ConstraintSetup
{
public:
};

class ARB_RadialForceActor : public AActor
{
public:
    class UDrawSphereComponent* RenderComponent;
    FLOAT ForceStrength;
    FLOAT ForceRadius;
    BYTE ForceFalloff;
    BITFIELD bForceActive : 1;
};

class URB_RadialImpulseComponent : public UPrimitiveComponent
{
public:
    BYTE ImpulseFalloff;
    FLOAT ImpulseStrength;
    FLOAT ImpulseRadius;
    BITFIELD bVelChange : 1;
    class UDrawSphereComponent* PreviewSphere;

    void execFireImpulse(FFrame& Stack, RESULT_DECL);
};

class ARB_RadialImpulseActor : public AActor
{
public:
    class UDrawSphereComponent* RenderComponent;
    class URB_RadialImpulseComponent* ImpulseComponent;
    BYTE ImpulseCount;
};

class URB_SkelJointSetup : public URB_ConstraintSetup
{
public:
};

class URB_Spring : public UActorComponent
{
public:
    class UPrimitiveComponent* Component1;
    FName BoneName1;
    class UPrimitiveComponent* Component2;
    FName BoneName2;
    INT SceneIndex;
    BITFIELD bInHardware : 1;
    BITFIELD bEnableForceMassRatio : 1;
    void* SpringData;
    FLOAT TimeSinceActivation;
    FLOAT MinBodyMass;
    FLOAT SpringSaturateDist;
    FLOAT SpringMaxForce;
    FLOAT MaxForceMassRatio;
    FInterpCurveFloat SpringMaxForceTimeScale;
    FLOAT DampSaturateVel;
    FLOAT DampMaxForce;

    void execSetComponents(FFrame& Stack, RESULT_DECL);
};

class URB_StayUprightSetup : public URB_ConstraintSetup
{
public:
};

class ARB_Thruster : public AActor
{
public:
    BITFIELD bThrustEnabled : 1;
    FLOAT ThrustStrength;
};

class URouteRenderingComponent : public UPrimitiveComponent
{
public:
};

class ARoute : public AInfo
{
public:
    BYTE RouteType;
    TArray<FNavReference> NavList;
};

class ASavedMove : public AInfo
{
public:
    class ASavedMove* NextMove;
    FLOAT TimeStamp;
    FLOAT Delta;
    BITFIELD bRun : 1;
    BITFIELD bDuck : 1;
    BITFIELD bPressedJump : 1;
    BITFIELD bDoubleJump : 1;
    BITFIELD bPreciseDestination : 1;
    BITFIELD bForceRMVelocity : 1;
    BYTE DoubleClickMove;
    BYTE SavedPhysics;
    FVector StartLocation;
    FVector StartRelativeLocation;
    FVector StartVelocity;
    FVector StartFloor;
    FVector SavedLocation;
    FVector SavedVelocity;
    FVector SavedRelativeLocation;
    FVector RMVelocity;
    class AActor* StartBase;
    class AActor* EndBase;
    FLOAT AccelDotThreshold;
};

class USaveGameSummary : public UObject
{
public:
    FName BaseLevel;
    FString Description;
};

class USceneCapture2DComponent : public USceneCaptureComponent
{
public:
    class UTextureRenderTarget2D* TextureTarget;
    FLOAT FieldOfView;
    FLOAT NearPlane;
    FLOAT FarPlane;
    BITFIELD bUpdateMatrices : 1;
    FMatrix ViewMatrix;
    FMatrix ProjMatrix;
};

class ASceneCapture2DActor : public ASceneCaptureActor
{
public:
    class UDrawFrustumComponent* DrawFrustum;
};

class USceneCaptureCubeMapComponent : public USceneCaptureComponent
{
public:
    class UTextureRenderTargetCube* TextureTarget;
    FLOAT NearPlane;
    FLOAT FarPlane;
    FVector WorldLocation;
};

class ASceneCaptureCubeMapActor : public ASceneCaptureActor
{
public:
};

class USceneCaptureParaboloidComponent : public USceneCaptureComponent
{
public:
    class UTextureRenderTarget* TextureTargets[2];
    FLOAT NearPlane;
    FLOAT FarPlane;
};

class USceneDataStore : public UUIDataStore
{
public:
    class UUIScene* OwnerScene;
    class UUIDynamicFieldProvider* SceneDataProvider;
};

class AScout : public APawn
{
public:
    TArray<FPathSizeInfo> PathSizes;
    FLOAT TestJumpZ;
    FLOAT TestGroundSpeed;
    FLOAT TestMaxFallSpeed;
    FLOAT TestFallSpeed;
    FLOAT MaxLandingVelocity;
    INT MinNumPlayerStarts;
    class UClass* DefaultReachSpecClass;
};

class UUIContainer : public UUIObject
{
public:
    class UUIComp_AutoAlignment* AutoAlignment;
};

class UUIPanel : public UUIContainer
{
public:
    class UUITexture* PanelBackground;
    FTextureCoordinates Coordinates;

    void execSetBackgroundImage(FFrame& Stack, RESULT_DECL);
};

class UUIComp_DrawString : public UUIComponent
{
public:
    FScriptInterface SubscriberOwner;
    class UUIString* ValueString;
    class UClass* StringClass;
    BYTE WrapMode;
    BYTE ClipAlignment;
    BYTE TextAlignmentHorizontal;
    BYTE TextAlignmentVertical;
    FAutoSizeData AutoSizeParameters[2];
    BITFIELD bReapplyFormatting : 1;
    BITFIELD bRefreshString : 1;
    BITFIELD bIgnoreMarkup : 1;

    void execRefreshValue(FFrame& Stack, RESULT_DECL);
    void execGetValue(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
};

class UUIComp_DrawStringEditbox : public UUIComp_DrawString
{
public:
    FString UserText;
    FUIStringCaretParameters StringCaret;
    void* CaretNode;
    INT FirstCharacterPosition;
    BITFIELD bRecalculateFirstCharacter : 1;
    FLOAT CaretOffset;
};

class UUIDataStoreSubscriber : public UInterface
{
public:
};

class UUIEditBox : public UUIObject
{
public:
    void* VfTable_IUIDataStorePublisher;
    class UUITexture* EditBoxBackground;
    FTextureCoordinates Coordinates;
    FUIDataStoreBinding DataSource;
    class UUIComp_DrawStringEditbox* StringRenderComponent;
    FString InitialValue;
    BITFIELD bReadOnly : 1;
    INT MaxCharacters;
    BYTE CharacterSet;
    FScriptDelegate __OnSubmitText__Delegate;
};

class UUIImage : public UUIObject
{
public:
    void* VfTable_IUIDataStorePublisher;
    FUIDataStoreBinding ImageDataSource;
    class UUITexture* Image;
    FTextureCoordinates Coordinates;
};

class USequenceAction : public USequenceOp
{
public:
    FName HandlerName;
    BITFIELD bCallHandler : 1;
    TArray<class UObject*> Targets;
};

class USeqAct_ActivateRemoteEvent : public USequenceAction
{
public:
    class AActor* Instigator;
    FName EventName;
};

class USeqAct_Latent : public USequenceAction
{
public:
    TArray<class AActor*> LatentActors;
    BITFIELD bAborted : 1;

    void execAbortFor(FFrame& Stack, RESULT_DECL);
};

class USeqAct_ActorFactory : public USeqAct_Latent
{
public:
    BITFIELD bEnabled : 1;
    BITFIELD bIsSpawning : 1;
    BITFIELD bCheckSpawnCollision : 1;
    class UActorFactory* Factory;
    BYTE PointSelection;
    TArray<class AActor*> SpawnPoints;
    INT SpawnCount;
    FLOAT SpawnDelay;
    INT LastSpawnIdx;
    INT SpawnedCount;
    FLOAT RemainingDelay;
};

class USeqAct_ActorFactoryEx : public USeqAct_ActorFactory
{
public:
};

class USeqAct_AIMoveToActor : public USeqAct_Latent
{
public:
    BITFIELD bInterruptable : 1;
};

class USeqAct_ApplySoundNode : public USequenceAction
{
public:
    class USoundCue* PlaySound;
    class USoundNode* ApplyNode;
};

class USeqAct_AttachToEvent : public USequenceAction
{
public:
};

class USeqAct_CameraLookAt : public USequenceAction
{
public:
    BITFIELD bAffectCamera : 1;
    BITFIELD bAlwaysFocus : 1;
    BITFIELD bAdjustCamera : 1;
    BITFIELD bIgnoreTrace : 1;
    BITFIELD bAffectHead : 1;
    BITFIELD bToggleGodMode : 1;
    BITFIELD bLeaveCameraRotation : 1;
    BITFIELD bDisableInput : 1;
    BITFIELD bUsedTimer : 1;
    BITFIELD bCheckLineOfSight : 1;
    FVector2D InterpSpeedRange;
    FVector2D InFocusFOV;
    FName FocusBoneName;
    FString TextDisplay;
    FLOAT TotalTime;
    FLOAT RemainingTime;
};

class USeqAct_CauseDamage : public USequenceAction
{
public:
    class UClass* DamageType;
    FLOAT Momentum;
    FLOAT DamageAmount;
    class AActor* Instigator;
};

class USeqAct_CommitMapChange : public USequenceAction
{
public:
};

class USeqAct_CrossFadeMusicTracks : public USequenceAction
{
public:
    FName TrackBankName;
    FName CurrTrackType;
    class UAudioComponent* CurrPlayingTrack;
    FLOAT AdjustVolumeDuration;
    FLOAT AdjustVolumeLevel;

    void execStopAllMusicManagerSounds(FFrame& Stack, RESULT_DECL);
    void execCrossFadeTrack(FFrame& Stack, RESULT_DECL);
};

class USeqAct_Delay : public USeqAct_Latent
{
public:
    BITFIELD bDelayActive : 1;
    FLOAT DefaultDuration;
    FLOAT Duration;
    FLOAT LastUpdateTime;
    FLOAT RemainingTime;
};

class USeqAct_DelaySwitch : public USeqAct_Latent
{
public:
    INT LinkCount;
    INT CurrentIdx;
    FLOAT SwitchDelay;
    FLOAT NextLinkTime;
};

class USeqAct_FinishSequence : public USequenceAction
{
public:
    FString OutputLabel;
};

class USeqAct_ForceGarbageCollection : public USeqAct_Latent
{
public:
    BITFIELD bWasGCTriggered : 1;
    INT FrameDelay;
    INT NumFramesToDelay;
};

class USeqAct_ForceMaterialMipsResident : public USeqAct_Latent
{
public:
    FLOAT ForceDuration;
    TArray<class UMaterialInstance*> ForceMaterials;
    FLOAT RemainingTime;
    TArray<class UTexture2D*> ModifiedTextures;
};

class USeqAct_Gate : public USequenceAction
{
public:
    BITFIELD bOpen : 1;
};

class USeqAct_GetDistance : public USequenceAction
{
public:
    FLOAT Distance;
};

class USeqAct_GetProperty : public USequenceAction
{
public:
    FName PropertyName;
};

class USeqAct_GetVelocity : public USequenceAction
{
public:
    FLOAT Velocity;
};

class USeqAct_Interp : public USeqAct_Latent
{
public:
    FScriptMap SavedActorTransforms;
    FLOAT PlayRate;
    FLOAT Position;
    FLOAT ForceStartPosition;
    BITFIELD bIsPlaying : 1;
    BITFIELD bPaused : 1;
    BITFIELD bIsBeingEdited : 1;
    BITFIELD bLooping : 1;
    BITFIELD bRewindOnPlay : 1;
    BITFIELD bNoResetOnRewind : 1;
    BITFIELD bRewindIfAlreadyPlaying : 1;
    BITFIELD bReversePlayback : 1;
    BITFIELD bInterpForPathBuilding : 1;
    BITFIELD bForceStartPos : 1;
    BITFIELD bClientSideOnly : 1;
    BITFIELD bIsSkippable : 1;
    TArray<class ACoverLink*> LinkedCover;
    class UInterpData* InterpData;
    TArray<class UInterpGroupInst*> GroupInst;
    class AMatineeActor* ReplicatedActor;

    void execAddPlayerToDirectorTracks(FFrame& Stack, RESULT_DECL);
    void execSetPosition(FFrame& Stack, RESULT_DECL);
};

class USeqAct_IsAffectedByLightingChannel : public USequenceAction
{
public:
    FLightingChannelContainer LightingChannels;
    BITFIELD bAllChannelsMustMatch : 1;
    BITFIELD bAffectedByLight : 1;
};

class USeqAct_IsInObjectList : public USequenceAction
{
public:
    BITFIELD bCheckForAllObjects : 1;
    BITFIELD bObjectFound : 1;
};

class USeqAct_LevelStreamingBase : public USeqAct_Latent
{
public:
    BITFIELD bMakeVisibleAfterLoad : 1;
    BITFIELD bShouldBlockOnLoad : 1;
};

class USeqAct_LevelStreaming : public USeqAct_LevelStreamingBase
{
public:
    class ULevelStreamingKismet* Level;
    FName LevelName;
};

class USeqAct_LevelVisibility : public USeqAct_Latent
{
public:
    class ULevelStreamingKismet* Level;
    FName LevelName;
};

class USeqAct_Log : public USequenceAction
{
public:
    BITFIELD bOutputToScreen : 1;
    BITFIELD bIncludeObjComment : 1;
};

class USeqAct_SetSequenceVariable : public USequenceAction
{
public:
};

class USeqAct_ModifyObjectList : public USeqAct_SetSequenceVariable
{
public:
    INT ListEntriesCount;
};

class USeqAct_MoveToActor : public USequenceAction
{
public:
    BITFIELD bInterruptable : 1;
};

class USeqAct_MultiLevelStreaming : public USeqAct_LevelStreamingBase
{
public:
    TArray<FLevelStreamingNameCombo> Levels;
};

class USeqAct_Nuke : public USequenceAction
{
public:
};

class USeqAct_PlayFaceFXAnim : public USequenceAction
{
public:
    class UFaceFXAnimSet* FaceFXAnimSetRef;
    FString FaceFXGroupName;
    FString FaceFXAnimName;
};

class USeqAct_PlaySound : public USeqAct_Latent
{
public:
    class USoundCue* PlaySound;
    FLOAT ExtraDelay;
    FLOAT SoundDuration;
    FLOAT FadeInTime;
    FLOAT FadeOutTime;
    FLOAT VolumeMultiplier;
    FLOAT PitchMultiplier;
    BITFIELD bSuppressSubtitles : 1;
    BITFIELD bStopped : 1;
};

class USeqAct_Possess : public USequenceAction
{
public:
    class APawn* PawnToPossess;
    BITFIELD bKillOldPawn : 1;
    BITFIELD bTryToLeaveVehicle : 1;
};

class USeqAct_PrepareMapChange : public USeqAct_Latent
{
public:
    FName MainLevelName;
    TArray<FName> InitiallyLoadedSecondaryLevelNames;
    BITFIELD bIsHighPriority : 1;
};

class USeqAct_Switch : public USequenceAction
{
public:
    INT LinkCount;
    INT IncrementAmount;
    BITFIELD bLooping : 1;
    BITFIELD bAutoDisableLinks : 1;
    TArray<INT> Indices;
};

class USeqAct_RandomSwitch : public USeqAct_Switch
{
public:
};

class USeqAct_RangeSwitch : public USequenceAction
{
public:
    TArray<FSwitchRange> Ranges;
};

class USeqAct_SetBlockRigidBody : public USequenceAction
{
public:
};

class USeqAct_SetBool : public USeqAct_SetSequenceVariable
{
public:
    BITFIELD DefaultValue : 1;
};

class USeqAct_SetCameraTarget : public USequenceAction
{
public:
    class AActor* CameraTarget;
};

class USeqAct_SetDOFParams : public USeqAct_Latent
{
public:
    FLOAT FalloffExponent;
    FLOAT BlurKernelSize;
    FLOAT MaxNearBlurAmount;
    FLOAT MaxFarBlurAmount;
    FColor ModulateBlurColor;
    FLOAT FocusInnerRadius;
    FLOAT FocusDistance;
    FVector FocusPosition;
    FLOAT InterpolateSeconds;
    FLOAT InterpolateElapsed;
    FLOAT OldFalloffExponent;
    FLOAT OldBlurKernelSize;
    FLOAT OldMaxNearBlurAmount;
    FLOAT OldMaxFarBlurAmount;
    FColor OldModulateBlurColor;
    FLOAT OldFocusInnerRadius;
    FLOAT OldFocusDistance;
    FVector OldFocusPosition;
};

class USeqAct_SetFloat : public USeqAct_SetSequenceVariable
{
public:
    FLOAT Target;
    FLOAT Value;
};

class USeqAct_SetInt : public USeqAct_SetSequenceVariable
{
public:
    INT Target;
    INT Value;
};

class USeqAct_SetMaterial : public USequenceAction
{
public:
    class UMaterialInstance* NewMaterial;
    INT MaterialIndex;
};

class USeqAct_SetMatInstScalarParam : public USequenceAction
{
public:
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    FLOAT ScalarValue;
};

class USeqAct_SetMatInstTexParam : public USequenceAction
{
public:
    class UMaterialInstanceConstant* MatInst;
    class UTexture* NewTexture;
    FName ParamName;
};

class USeqAct_SetMatInstVectorParam : public USequenceAction
{
public:
    class UMaterialInstanceConstant* MatInst;
    FName ParamName;
    FLinearColor VectorValue;
};

class USeqAct_SetMotionBlurParams : public USeqAct_Latent
{
public:
    FLOAT MotionBlurAmount;
    FLOAT InterpolateSeconds;
    FLOAT InterpolateElapsed;
    FLOAT OldMotionBlurAmount;
};

class USeqAct_SetMusicTrack : public USequenceAction
{
public:
    FName TrackBankName;
};

class USeqAct_SetObject : public USeqAct_SetSequenceVariable
{
public:
    class UObject* DefaultValue;
    class UObject* Value;
};

class USeqAct_SetPhysics : public USequenceAction
{
public:
    BYTE newPhysics;
};

class USeqAct_SetRigidBodyIgnoreVehicles : public USequenceAction
{
public:
};

class USeqAct_SetString : public USeqAct_SetSequenceVariable
{
public:
    FString Target;
    FString Value;
};

class USeqAct_Timer : public USequenceAction
{
public:
    FLOAT ActivationTime;
    FLOAT Time;
};

class USeqAct_Toggle : public USequenceAction
{
public:
};

class USeqAct_ToggleDynamicChannel : public USequenceAction
{
public:
};

class USeqAct_Trace : public USequenceAction
{
public:
    BITFIELD bTraceActors : 1;
    BITFIELD bTraceWorld : 1;
    FVector TraceExtent;
    FVector StartOffset;
    FVector EndOffset;
    class UObject* HitObject;
    FLOAT Distance;
};

class USeqAct_WaitForLevelsVisible : public USeqAct_Latent
{
public:
    TArray<FName> LevelNames;
    BITFIELD bShouldBlockOnLoad : 1;
};

class USequenceCondition : public USequenceOp
{
public:
};

class USeqCond_CompareBool : public USequenceCondition
{
public:
};

class USeqCond_CompareFloat : public USequenceCondition
{
public:
    FLOAT ValueA;
    FLOAT ValueB;
};

class USeqCond_CompareInt : public USequenceCondition
{
public:
    INT ValueA;
    INT ValueB;
};

class USeqCond_CompareObject : public USequenceCondition
{
public:
};

class USeqCond_GetServerType : public USequenceCondition
{
public:
};

class USeqCond_Increment : public USequenceCondition
{
public:
    INT IncrementAmount;
    INT ValueA;
    INT ValueB;
};

class USeqCond_IncrementFloat : public USequenceCondition
{
public:
    FLOAT IncrementAmount;
    FLOAT ValueA;
    FLOAT ValueB;
};

class USeqCond_IsInCombat : public USequenceCondition
{
public:
};

class USeqCond_IsLoggedIn : public USequenceCondition
{
public:
    INT NumNeededLoggedIn;
};

class USeqCond_IsSameTeam : public USequenceCondition
{
public:
};

class USeqCond_SwitchClass : public USequenceCondition
{
public:
    TArray<FSwitchClassInfo> ClassArray;
};

class USeqEvent_AISeeEnemy : public USequenceEvent
{
public:
    FLOAT MaxSightDistance;
};

class USeqEvent_ConstraintBroken : public USequenceEvent
{
public:
};

class USeqEvent_Destroyed : public USequenceEvent
{
public:
};

class USeqEvent_GetInventory : public USequenceEvent
{
public:
};

class USeqEvent_LevelBeginning : public USequenceEvent
{
public:
};

class USeqEvent_LevelLoaded : public USequenceEvent
{
public:
};

class USeqEvent_LevelStartup : public USequenceEvent
{
public:
};

class USeqEvent_Mover : public USequenceEvent
{
public:
    FLOAT StayOpenTime;
};

class USeqEvent_ProjectileLanded : public USequenceEvent
{
public:
    FLOAT MaxDistance;
};

class USeqEvent_RemoteEvent : public USequenceEvent
{
public:
    FName EventName;
};

class USeqEvent_RigidBodyCollision : public USequenceEvent
{
public:
    FLOAT MinCollisionVelocity;
};

class USeqEvent_SeeDeath : public USequenceEvent
{
public:
};

class USeqEvent_SequenceActivated : public USequenceEvent
{
public:
    FString InputLabel;
};

class USeqEvent_Touch : public USequenceEvent
{
public:
    TArray<class UClass*> ClassProximityTypes;
    BITFIELD bForceOverlapping : 1;
    BITFIELD bUseInstigator : 1;
    TArray<class AActor*> TouchedList;

    void execCheckTouchActivate(FFrame& Stack, RESULT_DECL);
};

class USeqEvent_Used : public USequenceEvent
{
public:
    BITFIELD bAimToInteract : 1;
    FLOAT InteractDistance;
    FString InteractText;
    class UTexture2D* InteractIcon;
};

class USequenceFrame : public USequenceObject
{
public:
    INT SizeX;
    INT SizeY;
    INT BorderWidth;
    BITFIELD bDrawBox : 1;
    BITFIELD bFilled : 1;
    BITFIELD bTileFill : 1;
    FColor BorderColor;
    FColor FillColor;
    class UTexture2D* FillTexture;
    class UMaterial* FillMaterial;
};

class USeqVar_Bool : public USequenceVariable
{
public:
    INT bValue;
};

class USeqVar_External : public USequenceVariable
{
public:
    class UClass* ExpectedType;
    FString VariableLabel;
};

class USeqVar_Float : public USequenceVariable
{
public:
    FLOAT FloatValue;
};

class USeqVar_Int : public USequenceVariable
{
public:
    INT IntValue;
};

class USeqVar_Object : public USequenceVariable
{
public:
    class UObject* ObjValue;
};

class USeqVar_MusicTrack : public USeqVar_Object
{
public:
    FMusicTrackStruct MusicTrack;
};

class USeqVar_MusicTrackBank : public USeqVar_Object
{
public:
    TArray<FMusicTrackStruct> MusicTrackBank;
};

class USeqVar_Named : public USequenceVariable
{
public:
    class UClass* ExpectedType;
    FName FindVarName;
    BITFIELD bStatusIsOk : 1;
};

class USeqVar_ObjectList : public USeqVar_Object
{
public:
    TArray<class UObject*> ObjList;
};

class USeqVar_ObjectVolume : public USeqVar_Object
{
public:
    FLOAT LastUpdateTime;
    TArray<class UObject*> ContainedObjects;
    TArray<class UClass*> ExcludeClassList;
    BITFIELD bCollidingOnly : 1;
};

class USeqVar_Player : public USeqVar_Object
{
public:
    TArray<class UObject*> Players;
    BITFIELD bAllPlayers : 1;
    INT PlayerIdx;
};

class USeqVar_RandomFloat : public USeqVar_Float
{
public:
    FLOAT Min;
    FLOAT Max;
};

class USeqVar_RandomInt : public USeqVar_Int
{
public:
    INT Min;
    INT Max;
};

class USeqVar_String : public USequenceVariable
{
public:
    FString StrValue;
};

class USeqVar_UIRange : public USequenceVariable
{
public:
    FUIRangeData RangeValue;
};

class USeqVar_Union : public USequenceVariable
{
public:
    TArray<class UClass*> SupportedVariableClasses;
    INT IntValue;
    INT BoolValue;
    FLOAT FloatValue;
    FString StringValue;
    class UObject* ObjectValue;
};

class USeqVar_Vector : public USequenceVariable
{
public:
    FVector VectValue;
};

class USessionSettingsProvider : public UUISettingsProvider
{
public:
    class UClass* ProviderClientClass;
    class UClass* ProviderClientMetaClass;
    class UClass* ProviderClient;

    void execUnbindProviderClient(FFrame& Stack, RESULT_DECL);
    void execBindProviderClient(FFrame& Stack, RESULT_DECL);
};

class UShadowMap2D : public UObject
{
public:
    class UShadowMapTexture2D* Texture;
    FVector2D CoordinateScale;
    FVector2D CoordinateBias;
    FGuid LightGuid;
};

class UShadowMapTexture2D : public UTexture2D
{
public:
};

class USkelControlBase : public UObject
{
public:
    FName ControlName;
    FLOAT ControlStrength;
    FLOAT BlendInTime;
    FLOAT BlendOutTime;
    FLOAT StrengthTarget;
    FLOAT BlendTimeToGo;
    BITFIELD bSetStrengthFromAnimNode : 1;
    BITFIELD bPropagateSetActive : 1;
    BITFIELD ControlTickTag : 1;
    BITFIELD bIgnoreWhenNotRendered : 1;
    TArray<FName> StrengthAnimNodeNameList;
    TArray<class UAnimNode*> CachedNodeList;
    BITFIELD bInitializedCachedNodeList : 1;
    FLOAT BoneScale;
    class USkelControlBase* NextControl;
    INT ControlPosX;
    INT ControlPosY;
    INT DrawWidth;

    void execSetSkelControlStrength(FFrame& Stack, RESULT_DECL);
    void execSetSkelControlActive(FFrame& Stack, RESULT_DECL);
};

class USkelControlLimb : public USkelControlBase
{
public:
    FVector EffectorLocation;
    BYTE EffectorLocationSpace;
    BYTE JointTargetLocationSpace;
    BYTE BoneAxis;
    BYTE JointAxis;
    FName EffectorSpaceBoneName;
    FVector JointTargetLocation;
    FName JointTargetSpaceBoneName;
    BITFIELD bInvertBoneAxis : 1;
    BITFIELD bInvertJointAxis : 1;
    BITFIELD bMaintainEffectorRelRot : 1;
};

class USkelControlFootPlacement : public USkelControlLimb
{
public:
    FLOAT FootOffset;
    BYTE FootUpAxis;
    FRotator FootRotOffset;
    BITFIELD bInvertFootUpAxis : 1;
    BITFIELD bOrientFootToGround : 1;
    BITFIELD bOnlyEnableForUpAdjustment : 1;
    FLOAT MaxUpAdjustment;
    FLOAT MaxDownAdjustment;
    FLOAT MaxFootOrientAdjust;
};

class USkelControlLookAt : public USkelControlBase
{
public:
    FVector TargetLocation;
    BYTE TargetLocationSpace;
    BYTE LookAtAxis;
    BYTE UpAxis;
    FName TargetSpaceBoneName;
    BITFIELD bInvertLookAtAxis : 1;
    BITFIELD bDefineUpAxis : 1;
    BITFIELD bInvertUpAxis : 1;
    BITFIELD bEnableLimit : 1;
    BITFIELD bLimitBasedOnRefPose : 1;
    BITFIELD bDisableBeyondLimit : 1;
    BITFIELD bShowLimit : 1;
    FLOAT TargetLocationInterpSpeed;
    FVector DesiredTargetLocation;
    FVector LimitLookDir;
    FLOAT MaxAngle;
    FLOAT DeadZoneAngle;
    FLOAT LookAtAlpha;
    FLOAT LookAtAlphaTarget;
    FLOAT LookAtAlphaBlendTimeToGo;
};

class USkelControlSingleBone : public USkelControlBase
{
public:
    BITFIELD bApplyTranslation : 1;
    BITFIELD bAddTranslation : 1;
    BITFIELD bApplyRotation : 1;
    BITFIELD bAddRotation : 1;
    FVector BoneTranslation;
    BYTE BoneTranslationSpace;
    BYTE BoneRotationSpace;
    FName TranslationSpaceBoneName;
    FRotator BoneRotation;
    FName RotationSpaceBoneName;
};

class USkelControlSpline : public USkelControlBase
{
public:
    INT SplineLength;
    BYTE SplineBoneAxis;
    BYTE BoneRotMode;
    BITFIELD bInvertSplineBoneAxis : 1;
    FLOAT EndSplineTension;
    FLOAT StartSplineTension;
};

class USkelControlWheel : public USkelControlSingleBone
{
public:
    FLOAT WheelDisplacement;
    FLOAT WheelMaxRenderDisplacement;
    FLOAT WheelRoll;
    BYTE WheelRollAxis;
    BYTE WheelSteeringAxis;
    FLOAT WheelSteering;
    BITFIELD bInvertWheelRoll : 1;
    BITFIELD bInvertWheelSteering : 1;
};

class USkeletalMesh : public UObject
{
public:
    FBoxSphereBounds Bounds;
    TArray<class UMaterialInstance*> Materials;
    FVector Origin;
    FRotator RotOrigin;
    TArray<INT> RefSkeleton;
    INT SkeletalDepth;
    FScriptMap NameIndexMap;
    FIndirectArray_Mirror LODModels;
    TArray<FMatrix> RefBasesInvMatrix;
    TArray<FBoneMirrorInfo> SkelMirrorTable;
    BYTE SkelMirrorAxis;
    BYTE SkelMirrorFlipAxis;
    TArray<class USkeletalMeshSocket*> Sockets;
    TArray<FSkeletalMeshLODInfo> LODInfo;
    BITFIELD bForceCPUSkinning : 1;
    class UFaceFXAsset* FaceFXAsset;
    class UPhysicsAsset* BoundsPreviewAsset;
    FName StartDisplayBoneName;
    TArray<void*> ClothMesh;
    TArray<FLOAT> ClothMeshScale;
    TArray<INT> ClothToGraphicsVertMap;
    INT NumFreeClothVerts;
    TArray<INT> ClothIndexBuffer;
    TArray<FName> ClothBones;
    BITFIELD bEnableClothBendConstraints : 1;
    BITFIELD bEnableClothDamping : 1;
    FLOAT ClothStretchStiffness;
    FLOAT ClothBendStiffness;
    FLOAT ClothDensity;
    FLOAT ClothThickness;
    FLOAT ClothDamping;
    INT ClothIterations;
    FLOAT ClothFriction;
    INT ReleaseResourcesFence;
};

class ASkeletalMeshActor : public AActor
{
public:
    class USkeletalMeshComponent* SkeletalMeshComponent;
    class ULightEnvironmentComponent* LightEnvironment;
    class UAudioComponent* FacialAudioComp;
    class USkeletalMesh* ReplicatedMesh;
};

class ASkeletalMeshActorMAT : public ASkeletalMeshActor
{
public:
    TArray<class UAnimNodeSlot*> SlotNodes;

    void execMAT_FinishAnimControl(FFrame& Stack, RESULT_DECL);
    void execMAT_SetAnimWeights(FFrame& Stack, RESULT_DECL);
    void execMAT_SetAnimPosition(FFrame& Stack, RESULT_DECL);
    void execMAT_BeginAnimControl(FFrame& Stack, RESULT_DECL);
};

class USkeletalMeshSocket : public UObject
{
public:
    FName SocketName;
    FName BoneName;
    FVector RelativeLocation;
    FRotator RelativeRotation;
    FVector RelativeScale;
    class USkeletalMesh* PreviewSkelMesh;
    class UStaticMesh* PreviewStaticMesh;
};

class USkyLightComponent : public ULightComponent
{
public:
    FLOAT LowerBrightness;
    FColor LowerColor;
};

class USoundNodeConcatenator : public USoundNode
{
public:
    TArray<FLOAT> InputVolume;
};

class USoundNodeDelay : public USoundNode
{
public:
    FRawDistributionFloat DelayDuration;
};

class USoundNodeDistanceCrossFade : public USoundNode
{
public:
    TArray<FDistanceDatum> CrossFadeInput;
};

class USoundNodeLooping : public USoundNode
{
public:
    FRawDistributionFloat LoopCount;
};

class USoundNodeMature : public USoundNode
{
public:
    TArray<UBOOL> IsMature;
};

class USoundNodeMixer : public USoundNode
{
public:
    TArray<FLOAT> InputVolume;
};

class USoundNodeModulator : public USoundNode
{
public:
    FRawDistributionFloat VolumeModulation;
    FRawDistributionFloat PitchModulation;
};

class USoundNodeModulatorContinuous : public USoundNode
{
public:
    FRawDistributionFloat VolumeModulation;
    FRawDistributionFloat PitchModulation;
};

class USoundNodeOscillator : public USoundNode
{
public:
    FRawDistributionFloat Amplitude;
    FRawDistributionFloat Frequency;
    FRawDistributionFloat Offset;
    FRawDistributionFloat Center;
    BITFIELD bModulatePitch : 1;
    BITFIELD bModulateVolume : 1;
};

class USoundNodeRandom : public USoundNode
{
public:
    TArray<FLOAT> Weights;
    BITFIELD bRandomizeWithoutReplacement : 1;
    TArray<UBOOL> HasBeenUsed;
    INT NumRandomUsed;
};

class USoundNodeWave : public USoundNode
{
public:
    FLOAT Volume;
    FLOAT Pitch;
    INT CompressionQualityXbox360;
    FLOAT Duration;
    FName FileType;
    FUntypedBulkData_Mirror RawData;
    FUntypedBulkData_Mirror CachedCookedXbox360Data;
    INT ResourceID;
    FString SpokenText;
    TArray<FSubtitleCue> Subtitles;
    FString Comment;
    BITFIELD bMature : 1;
    BITFIELD bManualWordWrap : 1;
};

class USoundNodeWaveParam : public USoundNode
{
public:
    FName WaveParameterName;
};

class USpotLightComponent : public UPointLightComponent
{
public:
    FLOAT InnerConeAngle;
    FLOAT OuterConeAngle;
    class UDrawLightConeComponent* PreviewInnerCone;
    class UDrawLightConeComponent* PreviewOuterCone;
};

class ASpotLight : public ALight
{
public:
};

class ASpotLightMovable : public ASpotLight
{
public:
};

class ASpotLightToggleable : public ASpotLight
{
public:
};

class AStaticMeshActor : public AActor
{
public:
    class UStaticMeshComponent* StaticMeshComponent;
    BYTE LODType;
};

class UStaticMeshComponentFactory : public UMeshComponentFactory
{
public:
    class UStaticMesh* StaticMesh;
};

class AVehicle : public APawn
{
public:
    class APawn* Driver;
    BITFIELD bDriving : 1;
    BITFIELD bDriverIsVisible : 1;
    BITFIELD bAttachDriver : 1;
    BITFIELD bTurnInPlace : 1;
    BITFIELD bSeparateTurretFocus : 1;
    BITFIELD bFollowLookDir : 1;
    BITFIELD bHasHandbrake : 1;
    BITFIELD bScriptedRise : 1;
    TArray<FVector> ExitPositions;
    FLOAT ExitRadius;
    FVector ExitOffset;
    FLOAT Steering;
    FLOAT Throttle;
    FLOAT Rise;
    FVector TargetLocationAdjustment;
    FLOAT DriverDamageMult;
    FLOAT MomentumMult;
    class UClass* CrushedDamageType;
    FLOAT MinCrushSpeed;
    BYTE StuckCount;
    FLOAT ThrottleTime;
    FLOAT StuckTime;
    FLOAT OldThrottle;
    FLOAT AIMoveCheckTime;
    FLOAT VehicleMovingTime;
    FLOAT TurnTime;
};

class ASVehicle : public AVehicle
{
public:
    class USVehicleSimBase* SimObj;
    TArray<class USVehicleWheel*> Wheels;
    FVector COMOffset;
    FVector InertiaTensorMultiplier;
    BITFIELD bStayUpright : 1;
    BITFIELD bUseSuspensionAxis : 1;
    BITFIELD bVehicleOnGround : 1;
    BITFIELD bVehicleOnWater : 1;
    BITFIELD bIsInverted : 1;
    BITFIELD bChassisTouchingGround : 1;
    BITFIELD bWasChassisTouchingGroundLastTick : 1;
    BITFIELD bCanFlip : 1;
    BITFIELD bFlipRight : 1;
    BITFIELD bIsUprighting : 1;
    BITFIELD bOutputHandbrake : 1;
    BITFIELD bHoldingDownHandbrake : 1;
    FLOAT StayUprightRollResistAngle;
    FLOAT StayUprightPitchResistAngle;
    FLOAT StayUprightStiffness;
    FLOAT StayUprightDamping;
    class URB_StayUprightSetup* StayUprightConstraintSetup;
    class URB_ConstraintInstance* StayUprightConstraintInstance;
    FLOAT MaxSpeed;
    FLOAT MaxAngularVelocity;
    FLOAT UprightLiftStrength;
    FLOAT UprightTorqueStrength;
    FLOAT UprightTime;
    FLOAT UprightStartTime;
    class UAudioComponent* EngineSound;
    class UAudioComponent* SquealSound;
    class UAudioComponent* CollideSound;
    class UAudioComponent* EnterVehicleSound;
    class UAudioComponent* ExitVehicleSound;
    FLOAT CollisionIntervalSecs;
    FLOAT SquealThreshold;
    FLOAT EngineStartOffsetSecs;
    FLOAT EngineStopOffsetSecs;
    FLOAT LastCollisionSoundTime;
    FLOAT OutputBrake;
    FLOAT OutputGas;
    INT OutputGear;
    FLOAT OutputSteering;
    FLOAT OutputRise;
    FLOAT ForwardVel;
    INT NumPoweredWheels;
    FVector BaseOffset;
    FLOAT CamDist;
    INT DriverViewPitch;
    INT DriverViewYaw;
    FVehicleState VState;
    FLOAT AngErrorAccumulator;

    void execHasWheelsOnGround(FFrame& Stack, RESULT_DECL);
    void execInitVehicleRagdoll(FFrame& Stack, RESULT_DECL);
    void execSetWheelCollision(FFrame& Stack, RESULT_DECL);
};

class USVehicleSimBase : public UActorComponent
{
public:
    FLOAT WheelSuspensionStiffness;
    FLOAT WheelSuspensionDamping;
    FLOAT WheelSuspensionBias;
    FLOAT WheelLongExtremumSlip;
    FLOAT WheelLongExtremumValue;
    FLOAT WheelLongAsymptoteSlip;
    FLOAT WheelLongAsymptoteValue;
    FLOAT WheelLatExtremumSlip;
    FLOAT WheelLatExtremumValue;
    FLOAT WheelLatAsymptoteSlip;
    FLOAT WheelLatAsymptoteValue;
    FLOAT WheelInertia;
    BITFIELD bWheelSpeedOverride : 1;
};

class USVehicleSimCar : public USVehicleSimBase
{
public:
    FLOAT ChassisTorqueScale;
    FInterpCurveFloat MaxSteerAngleCurve;
    FLOAT SteerSpeed;
    FLOAT ReverseThrottle;
    FLOAT EngineBrakeFactor;
    FLOAT MaxBrakeTorque;
    FLOAT StopThreshold;
    FLOAT SlopeLimitFactor;
    BITFIELD bIsDriving : 1;
    FLOAT ActualSteering;
    FLOAT TimeSinceThrottle;
};

class USVehicleSimCarTransmission : public USVehicleSimCar
{
public:
    FInterpCurveFloat TorqueCurve;
    FInterpCurveFloat ShiftCurve;
    FLOAT RedlineRPM;
    FLOAT GearRatios[5];
    FLOAT TransRatio;
    FLOAT LSDFactor;
    FLOAT IdleRPM;
    FLOAT TotalSpinVel;
    FLOAT EngineRPM;
};

class USVehicleSimTank : public USVehicleSimCar
{
public:
    FLOAT LeftTrackVel;
    FLOAT RightTrackVel;
    FLOAT LeftTrackTorque;
    FLOAT RightTrackTorque;
    FLOAT MaxEngineTorque;
    FLOAT EngineDamping;
    FInterpCurveFloat InsideTrackTorqueCurve;
    FLOAT SteeringLatStiffnessFactor;
    FLOAT TurnInPlaceThrottle;
};

class USVehicleWheel : public UComponent
{
public:
    FLOAT Steer;
    FLOAT MotorTorque;
    FLOAT BrakeTorque;
    FLOAT ChassisTorque;
    BITFIELD bPoweredWheel : 1;
    BITFIELD bHoverWheel : 1;
    BITFIELD bIsSquealing : 1;
    BITFIELD bWheelOnGround : 1;
    FLOAT SteerFactor;
    FName SkelControlName;
    FName BoneName;
    FVector BoneOffset;
    FLOAT WheelRadius;
    FLOAT SuspensionTravel;
    FLOAT SuspensionSpeed;
    class UParticleSystem* WheelParticleSystem;
    BYTE Side;
    FLOAT LongSlipFactor;
    FLOAT LatSlipFactor;
    FLOAT HandbrakeLongSlipFactor;
    FLOAT HandbrakeLatSlipFactor;
    FVector WheelPosition;
    FLOAT SpinVel;
    FLOAT LongSlipRatio;
    FLOAT LatSlipAngle;
    FVector ContactNormal;
    FVector LongDirection;
    FVector LatDirection;
    FLOAT ContactForce;
    FLOAT LongImpulse;
    FLOAT LatImpulse;
    FLOAT DesiredSuspensionPosition;
    FLOAT SuspensionPosition;
    FLOAT CurrentRotation;
    void* WheelShape;
    INT WheelMaterialIndex;
    class UClass* WheelPSCClass;
    class UParticleSystemComponent* WheelParticleComp;
};

class USwatTurnReachSpec : public UForcedReachSpec
{
public:
};

class UTeamDataProvider : public UUIDynamicDataProvider
{
public:
};

class ATeamInfo : public AReplicationInfo
{
public:
    FString TeamName;
    INT Size;
    FLOAT Score;
    INT TeamIndex;
    FColor TeamColor;
};

class ATeleporter : public ANavigationPoint
{
public:
    FString URL;
    FName ProductRequired;
    BITFIELD bChangesVelocity : 1;
    BITFIELD bChangesYaw : 1;
    BITFIELD bReversesX : 1;
    BITFIELD bReversesY : 1;
    BITFIELD bReversesZ : 1;
    BITFIELD bEnabled : 1;
    BITFIELD bCanTeleportVehicles : 1;
    FVector TargetVelocity;
    FLOAT LastFired;
};

class UTeleportReachSpec : public UReachSpec
{
public:
};

class ATerrain : public AInfo
{
public:
    TArray<FTerrainHeight> Heights;
    TArray<FTerrainInfoData> InfoData;
    TArray<FTerrainLayer> Layers;
    INT NormalMapLayer;
    TArray<FTerrainDecoLayer> DecoLayers;
    TArray<FAlphaMap> AlphaMaps;
    TArray<class UTerrainComponent*> TerrainComponents;
    INT NumSectionsX;
    INT NumSectionsY;
    INT SectionSize;
    TArray<FTerrainTerrainWeightedMaterial> WeightedMaterials;
    TArray<class UTerrainWeightMapTexture*> WeightedTextureMaps;
    TArray<BYTE> CachedDisplacements;
    FLOAT MaxCollisionDisplacement;
    INT MaxTesselationLevel;
    INT MinTessellationLevel;
    FLOAT TesselationDistanceScale;
    INT CollisionTesselationLevel;
    INT CachedMaterialCount;
    void* CachedMaterials;
    INT NumVerticesX;
    INT NumVerticesY;
    INT NumPatchesX;
    INT NumPatchesY;
    INT MaxComponentSize;
    INT StaticLightingResolution;
    BITFIELD bIsOverridingLightResolution : 1;
    BITFIELD bCastShadow : 1;
    BITFIELD bForceDirectLightMap : 1;
    BITFIELD bCastDynamicShadow : 1;
    BITFIELD bBlockRigidBody : 1;
    BITFIELD bAcceptsDynamicLights : 1;
    BITFIELD bLocked : 1;
    FLightingChannelContainer LightingChannels;
    void* ReleaseResourcesFence;

    void execCalcLayerBounds(FFrame& Stack, RESULT_DECL);
};

class UTerrainComponent : public UPrimitiveComponent
{
public:
    TArray<class UShadowMap2D*> ShadowMaps;
    TArray<FGuid> IrrelevantLights;
    void* TerrainObject;
    INT SectionBaseX;
    INT SectionBaseY;
    INT SectionSizeX;
    INT SectionSizeY;
    void* LightMap;
    TArray<INT> PatchBounds;
    TArray<INT> PatchBatches;
    TArray<INT> BatchMaterials;
    INT FullBatch;
    TArray<INT> Lights;
    void* PatchBatchOffsets;
    void* WorkingOffsets;
    void* PatchBatchTriangles;
    void* PatchCachedTessellationValues;
    void* TesselationLevels;
    void* Batches;
    FTerrainkDOPTree BoxCheckTree;
    TArray<INT> CollisionVertices;
    void* TerrainPhysMesh[2];
    TArray<BYTE> CachedPhysTerrainData;
    INT CachedPhysTerrainDataVersion;
};

class UTerrainLayerSetup : public UObject
{
public:
    TArray<FTerrainFilteredMaterial> Materials;

    void execSetMaterials(FFrame& Stack, RESULT_DECL);
};

class UTerrainMaterial : public UObject
{
public:
    FMatrix LocalToMapping;
    BYTE MappingType;
    FLOAT MappingScale;
    FLOAT MappingRotation;
    FLOAT MappingPanU;
    FLOAT MappingPanV;
    class UMaterialInstance* Material;
    class UTexture2D* DisplacementMap;
    FLOAT DisplacementScale;
    TArray<FTerrainFoliageMesh> FoliageMeshes;
};

class UTerrainWeightMapTexture : public UTexture2D
{
public:
    class ATerrain* ParentTerrain;
    TArray<void*> WeightedMaterials;
};

class UTextureFlipBook : public UTexture2D
{
public:
    FLOAT TimeIntoMovie;
    FLOAT TimeSinceLastFrame;
    FLOAT HorizontalScale;
    FLOAT VerticalScale;
    BITFIELD bPaused : 1;
    BITFIELD bStopped : 1;
    BITFIELD bLooping : 1;
    BITFIELD bAutoPlay : 1;
    INT HorizontalImages;
    INT VerticalImages;
    BYTE FBMethod;
    FLOAT FrameRate;
    FLOAT FrameTime;
    INT CurrentRow;
    INT CurrentColumn;

    void execSetCurrentFrame(FFrame& Stack, RESULT_DECL);
    void execStop(FFrame& Stack, RESULT_DECL);
    void execPause(FFrame& Stack, RESULT_DECL);
    void execPlay(FFrame& Stack, RESULT_DECL);
};

class UTextureMovie : public UTexture
{
public:
    void* VfTable_FTickableObject;
    INT SizeX;
    INT SizeY;
    BYTE Format;
    BYTE AddressX;
    BYTE AddressY;
    class UClass* DecoderClass;
    class UCodecMovie* Decoder;
    FLOAT TimeIntoMovie;
    FLOAT TimeSinceLastFrame;
    BITFIELD Paused : 1;
    BITFIELD Stopped : 1;
    BITFIELD Looping : 1;
    BITFIELD AutoPlay : 1;
    TArray<BYTE> CurrentFrame;
    FUntypedBulkData_Mirror Data;
    BYTE MovieStreamSource;
};

class UTextureRenderTarget : public UTexture
{
public:
};

class UTextureRenderTarget2D : public UTextureRenderTarget
{
public:
    INT SizeX;
    INT SizeY;
    BYTE Format;
    BYTE AddressX;
    BYTE AddressY;
};

class UTextureRenderTargetCube : public UTextureRenderTarget
{
public:
    INT SizeX;
    BYTE Format;
};

class ATrigger : public AActor
{
public:
    class UCylinderComponent* CylinderComponent;
    BITFIELD bRecentlyTriggered : 1;
    FLOAT AITriggerDelay;
};

class UUberPostProcessEffect : public UDOFAndBloomEffect
{
public:
    FVector SceneShadows;
    FVector SceneHighLights;
    FVector SceneMidTones;
    FLOAT SceneDesaturation;
};

class UUIAction : public USequenceAction
{
public:
    INT PlayerIndex;
    INT GamepadID;
    BITFIELD bAutoTargetOwner : 1;

    void execGetOwnerScene(FFrame& Stack, RESULT_DECL);
    void execGetOwner(FFrame& Stack, RESULT_DECL);
};

class UUIAction_ChangeState : public UUIAction
{
public:
    class UClass* StateType;
    class UUIState* TargetState;
    BITFIELD bStateChangeFailed : 1;
};

class UUIAction_ActivateState : public UUIAction_ChangeState
{
public:
};

class UUIAction_ActivateLevelEvent : public UUIAction
{
public:
    FName EventName;
};

class UUIAction_DataStore : public UUIAction
{
public:
    INT BindingIndex;
};

class UUIAction_DataStoreField : public UUIAction_DataStore
{
public:
    class UUIScene* TargetScene;
    FString DataFieldMarkupString;
};

class UUIAction_AddDataField : public UUIAction_DataStoreField
{
public:
};

class UUIAction_Scene : public UUIAction
{
public:
    class UUIScene* Scene;
};

class UUIAction_CloseScene : public UUIAction_Scene
{
public:
};

class UUIAction_CreateOnlineGame : public UUIAction
{
public:
    FName DataStoreName;
    FString MapName;
};

class UUIAction_DeactivateState : public UUIAction_ChangeState
{
public:
};

class UUIAction_FindOnlineGames : public UUIAction
{
public:
    FName DataStoreName;
};

class UUIAction_GetCellValue : public UUIAction_DataStore
{
public:
    INT CollectionIndex;
    FName CellFieldName;
    FString CellFieldMarkup;
    FString CellFieldStringValue;
    class USurface* CellFieldImageValue;
    FUIRangeData CellFieldRangeValue;
};

class UUIAction_GetDatafieldValue : public UUIAction_DataStoreField
{
public:
    FString DataFieldStringValue;
    class USurface* DataFieldImageValue;
    TArray<INT> DataFieldArrayValue;
    FUIRangeData DataFieldRangeValue;
};

class UUIAction_GetLastFocused : public UUIAction
{
public:
    class UUIScreenObject* Parent;
    class UUIScreenObject* LastFocused;
};

class UUIAction_GetValue : public UUIAction
{
public:
};

class UUIAction_GetListIndex : public UUIAction_GetValue
{
public:
};

class UUIAction_GetListItemCount : public UUIAction
{
public:
    INT ItemCount;
};

class UUIAction_GetLoggedInPlayerCount : public UUIAction
{
public:
    INT TotalLoggedIn;
    INT NumOnlineEnabled;
    INT NumLocalOnly;
    INT MaxPlayers;
};

class UUIAction_GetNATType : public UUIAction
{
public:
    BITFIELD bAlwaysOpen : 1;
};

class UUIAction_GetPrivilegeLevel : public UUIAction
{
public:
    INT PlayerID;
    BYTE PrivMode;
};

class UUIAction_JoinOnlineGame : public UUIAction
{
public:
    FOnlineGameSearchResult PendingGameJoin;
    class AWorldInfo* CachedWorldInfo;
    BITFIELD bIsDone : 1;
    BITFIELD bResult : 1;
};

class UUIAction_MoveListItem : public UUIAction
{
public:
    INT ElementIndex;
    INT MoveCount;
};

class UUIAction_OpenScene : public UUIAction_Scene
{
public:
    class UUIScene* OpenedScene;
};

class UUIAction_PlayUISoundCue : public UUIAction
{
public:
    FString SoundCueName;
};

class UUIAction_PublishValue : public UUIAction_DataStore
{
public:
};

class UUIAction_RefreshBindingValue : public UUIAction_DataStore
{
public:
};

class UUIAction_RefreshStats : public UUIAction
{
public:
};

class UUIAction_SaveProfileSettings : public UUIAction
{
public:
    BITFIELD bIsDone : 1;
    BITFIELD bWroteProfile : 1;
};

class UUIAction_SetDatafieldValue : public UUIAction_DataStoreField
{
public:
    FString DataFieldStringValue;
    class USurface* DataFieldImageValue;
    TArray<INT> DataFieldArrayValue;
    FUIRangeData DataFieldRangeValue;
};

class UUIAction_SetFocus : public UUIAction
{
public:
};

class UUIAction_ShowDeviceSelectionUI : public UUIAction
{
public:
    INT SizeNeeded;
    BITFIELD bForceShowUI : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bResult : 1;
    INT DeviceID;
    FString DeviceName;

    void execWriteToVariables(FFrame& Stack, RESULT_DECL);
};

class UUIAction_ShowGamercardForServerHost : public UUIAction
{
public:
};

class UUIAction_ShowKeyboardUI : public UUIAction
{
public:
    FString TitleText;
    FString DefaultText;
    FString DescriptionText;
    BITFIELD bShouldValidate : 1;
    BITFIELD bIsDone : 1;
    FString StringReturnValue;
};

class UUIAction_ShowLoginUI : public UUIAction
{
public:
    BITFIELD bIsDone : 1;
    BITFIELD bShowOnlineOnly : 1;
};

class UUIArchetypeWrapper : public UUIObject
{
public:
};

class UUIButton : public UUIObject
{
public:
    class UUITexture* ButtonBackground;
    FTextureCoordinates Coordinates;
    FName ClickedCue;

    void execSetImage(FFrame& Stack, RESULT_DECL);
};

class UUIEvent_OnClick : public UUIEvent
{
public:
};

class UUICheckbox : public UUIButton
{
public:
    void* VfTable_IUIDataStorePublisher;
    FUIDataStoreBinding ValueDataSource;
    class UUITexture* CheckedImage;
    FTextureCoordinates CheckCoordinates;
    FUIStyleReference CheckStyle;
    BITFIELD bIsChecked : 1;
};

class UUIComp_AutoAlignment : public UUIComponent
{
public:
    BYTE Vertical;
    BYTE Horizontal;
    BYTE HorzAlignment;
    BYTE VertAlignment;
};

class UUIComp_DrawImage : public UUIComponent
{
public:
    void* VfTable_IUIStyleResolver;
    class UUITexture* ImageRef;
    FTextureCoordinates ImageCoordinates;
    FUIStyleReference ImageStyle;
};

class UUIComp_DrawStringSlider : public UUIComp_DrawString
{
public:
};

class UUIComp_ListComponentBase : public UUIComponent
{
public:
};

class UUIComp_ListElementSorter : public UUIComp_ListComponentBase
{
public:
};

class UUIComp_ListPresenter : public UUIComp_ListComponentBase
{
public:
    FUIElementCellSchema ElementSchema;
    TArray<FUIListItem> ListItems;
    class UUITexture* SelectionOverlay;
    FTextureCoordinates SelectionOverlayCoordinates;
    class UUITexture* ListItemOverlay[3];
    FTextureCoordinates ListItemOverlayCoordinates[3];
    BITFIELD bReapplyFormatting : 1;

    void execOnProcessInputEvent(FFrame& Stack, RESULT_DECL);
};

class UUITexture : public UUIRoot
{
public:
    FUIStyleDataContainer ImageStyleData;
    class USurface* ImageTexture;

    void execHasValidStyleData(FFrame& Stack, RESULT_DECL);
    void execSetImageStyle(FFrame& Stack, RESULT_DECL);
};

class UUIComp_ListPresenterCascade : public UUIComp_ListPresenter
{
public:
};

class UUIComp_ListPresenterTree : public UUIComp_ListPresenter
{
public:
};

class UUIConfigProvider : public UUIDataProvider
{
public:
};

class UUIConfigFileProvider : public UUIConfigProvider
{
public:
    TArray<class UUIConfigSectionProvider*> Sections;
    FString ConfigFileName;
};

class UUIConfigSectionProvider : public UUIConfigProvider
{
public:
    FString SectionName;
};

class UUISkin : public UUIDataStore
{
public:
    TArray<class UUIStyle*> Styles;
    TArray<FUISoundCue> SoundCues;
    FScriptMap StyleLookupTable;
    FScriptMap StyleNameMap;
    FScriptMap CursorMap;
    FScriptMap SoundCueMap;

    void execGetSkinSoundCues(FFrame& Stack, RESULT_DECL);
    void execGetUISoundCue(FFrame& Stack, RESULT_DECL);
    void execRemoveUISoundCue(FFrame& Stack, RESULT_DECL);
    void execAddUISoundCue(FFrame& Stack, RESULT_DECL);
    void execGetCursorResource(FFrame& Stack, RESULT_DECL);
    void execGetAvailableStyles(FFrame& Stack, RESULT_DECL);
};

class UUICustomSkin : public UUISkin
{
public:
    FScriptMap WidgetStyleMap;
};

class UUIDataProvider_OnlinePlayerDataBase : public UUIDataProvider
{
public:
    class ULocalPlayer* Player;
};

class UUIDataProvider_OnlineClanMates : public UUIDataProvider_OnlinePlayerDataBase
{
public:
    void* VfTable_IUIListElementCellProvider;
};

class UUIDataProvider_OnlineFriends : public UUIDataProvider_OnlinePlayerDataBase
{
public:
    void* VfTable_IUIListElementCellProvider;
    TArray<FOnlineFriend> FriendsList;
};

class UUIDataProvider_OnlinePlayers : public UUIDataProvider_OnlinePlayerDataBase
{
public:
    void* VfTable_IUIListElementCellProvider;
};

class UUIDataProvider_OnlineProfileSettings : public UUIDataProvider_OnlinePlayerDataBase
{
public:
    class UOnlineProfileSettings* Profile;
    FName ProviderName;
    BITFIELD bWasErrorLastRead : 1;
    TArray<FProfileSettingsArrayProvider> ProfileSettingsArrayProviders;
};

class UUIDataProvider_OnlineProfileSettingsArray : public UUIDataProvider
{
public:
    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    class UOnlineProfileSettings* ProfileSettings;
    INT ProfileSettingId;
    FName ProfileSettingsName;
    TArray<FName> Values;
};

class UUIDataProvider_Settings : public UUIDynamicDataProvider
{
public:
    class USettings* Settings;
    TArray<FSettingsArrayProvider> SettingsArrayProviders;
    BITFIELD bIsAListRow : 1;
};

class UUIDataProvider_SettingsArray : public UUIDataProvider
{
public:
    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    class USettings* Settings;
    INT SettingsId;
    FName SettingsName;
    TArray<FName> Values;
};

class UUIDataStore_Fonts : public UUIDataStore
{
public:
};

class UUIDataStore_GameResource : public UUIDataStore
{
public:
    void* VfTable_IUIListElementProvider;
    TArray<FGameResourceDataProvider> ElementProviderTypes;
    FMultiMap_Mirror ListElementProviders;
};

class UUIDataStore_Gamma : public UUIDataStore
{
public:
};

class UUIDataStore_Images : public UUIDataStore
{
public:
};

class UUIDataStore_Settings : public UUIDataStore
{
public:
};

class UUIDataStore_OnlineGameSearch : public UUIDataStore_Settings
{
public:
    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    class UClass* GameSearchClass;
    class UClass* DefaultGameSettingsClass;
    class UClass* SearchResultsProviderClass;
    class UUIDataProvider_Settings* DesiredSettingsProvider;
    TArray<class UUIDataProvider_Settings*> SearchResults;
    class UOnlineGameSearch* Search;
    FName SearchResultsName;
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface GameInterface;
};

class UUIDataStore_OnlineGameSettings : public UUIDataStore_Settings
{
public:
    class UClass* GameSettingsClass;
    class UUIDataProvider_Settings* Provider;
    class UOnlineGameSettings* GameSettings;
};

class UUIDataStore_OnlinePlayerData : public UUIDataStore
{
public:
    void* VfTable_IUIListElementProvider;
    class UUIDataProvider_OnlineFriends* FriendsProvider;
    class UUIDataProvider_OnlinePlayers* PlayersProvider;
    class UUIDataProvider_OnlineClanMates* ClanMatesProvider;
    class ULocalPlayer* Player;
    FString PlayerNick;
    INT NumNewDownloads;
    INT NumTotalDownloads;
    FString ProfileSettingsClassName;
    class UClass* ProfileSettingsClass;
    class UUIDataProvider_OnlineProfileSettings* ProfileProvider;
};

class UUIDataStore_OnlineStats : public UUIDataStore
{
public:
    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    TArray<class UClass*> StatsReadClasses;
    FName StatsReadName;
    FName PlayerNickName;
    FName RankName;
    FName TotalRowsName;
    TArray<class UOnlineStatsRead*> StatsReadObjects;
    class UOnlineStatsRead* StatsRead;
    BYTE CurrentReadType;
    FScriptInterface StatsInterface;
    FScriptInterface PlayerInterface;
};

class UUIDataStore_PlayerSettings : public UUIDataStore_Settings
{
public:
    TArray<FString> PlayerSettingsProviderClassNames;
    TArray<class UClass*> PlayerSettingsProviderClasses;
    TArray<class UPlayerSettingsProvider*> PlayerSettings;
    INT PlayerIndex;

    void execGetPlayerOwner(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_Remote : public UUIDataStore
{
public:
};

class UUIDataStore_SessionSettings : public UUIDataStore_Settings
{
public:
    TArray<FString> SessionSettingsProviderClassNames;
    TArray<class UClass*> SessionSettingsProviderClasses;
    TArray<class USessionSettingsProvider*> SessionSettings;
};

class UUIDataStore_Strings : public UUIDataStore
{
public:
    TArray<class UUIConfigFileProvider*> LocFileProviders;
};

class UUIDataStorePublisher : public UUIDataStoreSubscriber
{
public:
};

class UUIDynamicFieldProvider : public UUIDataProvider
{
public:
    TArray<FUIProviderScriptFieldValue> PersistentDataFields;
    TArray<FUIProviderScriptFieldValue> RuntimeDataFields;

    void execSetField(FFrame& Stack, RESULT_DECL);
    void execGetField(FFrame& Stack, RESULT_DECL);
    void execClearFields(FFrame& Stack, RESULT_DECL);
    void execFindFieldIndex(FFrame& Stack, RESULT_DECL);
    void execRemoveField(FFrame& Stack, RESULT_DECL);
    void execAddField(FFrame& Stack, RESULT_DECL);
};

class UUIStyle_Data : public UUIRoot
{
public:
    FString UIEditorControlClass;
    FLinearColor StyleColor;
    BITFIELD bEnabled : 1;
    BITFIELD bDirty : 1;
};

class UUIStyle_Combo : public UUIStyle_Data
{
public:
    FStyleDataReference ImageStyle;
    FStyleDataReference TextStyle;
};

class UUIString : public UUIRoot
{
public:
    TArray<void*> Nodes;
    class UUIStyle_Combo* DefaultStringStyle;
    BYTE StringClipMode;
    BYTE StringClipAlignment;
    FVector2D StringExtent;

    void execGetValue(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
};

class UUIEditboxString : public UUIString
{
public:
};

class UUIEvent_ValueChanged : public UUIEvent
{
public:
};

class UUIEvent_CheckValueChanged : public UUIEvent_ValueChanged
{
public:
};

class UUIEvent_ListIndexChanged : public UUIEvent_ValueChanged
{
public:
    INT PreviousIndex;
    INT CurrentIndex;
};

class UUIEvent_MetaObject : public UUIEvent
{
public:
    void* VfTable_FCallbackEventDevice;
};

class UUIEvent_ProcessInput : public UUIEvent
{
public:
    FMultiMap_Mirror ActionMap;
};

class UUIEvent_ProgressBarValueChanged : public UUIEvent_ValueChanged
{
public:
};

class UUIEvent_Scene : public UUIEvent
{
public:
};

class UUIEvent_SliderValueChanged : public UUIEvent_ValueChanged
{
public:
};

class UUIEvent_SubmitData : public UUIEvent
{
public:
};

class UUIEvent_SubmitListData : public UUIEvent_SubmitData
{
public:
    INT SelectedItem;
};

class UUIEvent_SubmitTextData : public UUIEvent_SubmitData
{
public:
    FString Value;
    BITFIELD bClearValue : 1;
};

class UUIEvent_TextValueChanged : public UUIEvent_ValueChanged
{
public:
};

class UUIEventContainer : public UInterface
{
public:
};

class UUIResourceDataProvider : public UUIPropertyDataProvider
{
public:
    void* VfTable_IUIListElementCellProvider;
};

class UUIInputConfiguration : public UUIRoot
{
public:
    TArray<FUIInputAliasClassMap> WidgetInputAliases;
    TArray<FUIAxisEmulationDefinition> AxisEmulationDefinitions;
};

class UUIInteraction : public UInteraction
{
public:
    void* VfTable_FExec;
    void* VfTable_FGlobalDataStoreClientManager;
    class UClass* SceneClientClass;
    class UGameUISceneClient* SceneClient;
    FString UISkinName;
    TArray<FName> UISoundCueNames;
    class UDataStoreClient* DataStoreManager;
    FScriptMap WidgetInputAliasLookupTable;
    BITFIELD bProcessInput : 1;
    BITFIELD bCaptureUnprocessedInput : 1;
    FLOAT UIJoystickDeadZone;
    FLOAT UIAxisMultiplier;
    FLOAT AxisRepeatDelay;
    FScriptMap AxisEmulationDefinitions;
    FUIAxisEmulationData AxisInputEmulation[4];
};

class UUILabel : public UUIObject
{
public:
    void* VfTable_IUIDataStoreSubscriber;
    void* VfTable_IUIStringRenderer;
    FUIDataStoreBinding DataSource;
    class UUIComp_DrawString* StringRenderComponent;
    class UUIComp_DrawImage* LabelBackground;
};

class UUILabelButton : public UUIButton
{
public:
    void* VfTable_IUIDataStorePublisher;
    FUIDataStoreBinding CaptionDataSource;
    class UUIComp_DrawString* StringRenderComponent;
};

class UUILayerBase : public UUIRoot
{
public:
};

class UUIList : public UUIObject
{
public:
    void* VfTable_IUIDataStorePublisher;
    FUIScreenValue RowHeight;
    FUIScreenValue ColumnWidth;
    FUIScreenValue CellSpacing;
    FUIScreenValue CellPadding;
    INT Index;
    INT TopIndex;
    INT MaxVisibleItems;
    INT ColumnCount;
    INT RowCount;
    BYTE CellLinkType;
    BYTE WrapType;
    BITFIELD bEnableMultiSelect : 1;
    BITFIELD bEnableVerticalScrollbar : 1;
    BITFIELD bInitializeScrollbars : 1;
    BITFIELD bAllowDisabledItemSelection : 1;
    class UUIScrollbar* VerticalScrollbar;
    FUIStyleReference GlobalCellStyle[3];
    FUIStyleReference SelectionOverlayStyle;
    FUIStyleReference ItemOverlayStyle[3];
    BITFIELD bDisplayDataBindings : 1;
    FUIDataStoreBinding DataSource;
    FScriptInterface DataProvider;
    TArray<INT> Items;
    TArray<INT> SelectedIndices;
    class UUIComp_ListElementSorter* SortComponent;
    class UUIComp_ListPresenter* CellDataComponent;
    FName SubmitDataSuccessCue;
    FName SubmitDataFailedCue;
    FName DecrementIndexCue;
    FName IncrementIndexCue;
    FScriptDelegate __OnSubmitSelection__Delegate;
};

class UUIListElementCellProvider : public UInterface
{
public:
};

class UUIListElementProvider : public UInterface
{
public:
};

class UUIListString : public UUIString
{
public:
};

class UUINumericEditBox : public UUIEditBox
{
public:
    FUIStyleReference IncrementStyle;
    FUIStyleReference DecrementStyle;
    class UUINumericEditBoxButton* IncrementButton;
    class UUINumericEditBoxButton* DecrementButton;
    FUIRangeData NumericValue;
    INT DecimalPlaces;
    FUIScreenValue_Bounds IncButton_Position;
    FUIScreenValue_Bounds DecButton_Position;
};

class UUINumericEditBoxButton : public UUIButton
{
public:
    FScriptDelegate __OnButtonClicked__Delegate;
    FScriptDelegate __OnButtonReleased__Delegate;
    FScriptDelegate __OnButtonDragged__Delegate;
};

class UUIProgressBar : public UUIObject
{
public:
    void* VfTable_IUIDataStorePublisher;
    class UUITexture* Background;
    class UUITexture* BarFill;
    class UUITexture* Overlay;
    FTextureCoordinates BackgroundCoordinates;
    FTextureCoordinates BarFillCoordinates;
    FTextureCoordinates OverlayCoordinates;
    BITFIELD bDrawOverlay : 1;
    FUIDataStoreBinding DataSource;
    FUIRangeData ProgressBarValue;
    BYTE ProgressBarOrientation;
    FUIStyleReference FillStyle;
    FUIStyleReference OverlayStyle;
};

class UUISafeRegionPanel : public UUIContainer
{
public:
    BYTE RegionType;
    TArray<FLOAT> RegionPercentages;
};

class UUIScene : public UUIScreenObject
{
public:
    void* VfTable_FCallbackEventDevice;
    FName SceneTag;
    class UUISceneClient* SceneClient;
    class USceneDataStore* SceneData;
    class ULocalPlayer* PlayerOwner;
    TArray<FUIDockingNode> DockingStack;
    TArray<class UUIObject*> RenderStack;
    FMap_Mirror InputSubscriptions;
    INT LastPlayerIndex;
    BITFIELD bUpdateDockingStack : 1;
    BITFIELD bUpdateScenePositions : 1;
    BITFIELD bUpdateNavigationLinks : 1;
    BITFIELD bRefreshWidgetStyles : 1;
    BITFIELD bRefreshStringFormatting : 1;
    BITFIELD bIssuedPreRenderCallback : 1;
    BITFIELD bDisplayCursor : 1;
    BITFIELD bRenderParentScenes : 1;
    BITFIELD bAlwaysRenderScene : 1;
    BITFIELD bPauseGameWhileActive : 1;
    BITFIELD bCloseOnLevelChange : 1;
    BITFIELD bSaveSceneValuesOnClose : 1;
    class UTexture2D* ScenePreview;
    BYTE SceneInputMode;
    BYTE SceneRenderMode;
    FName SceneOpenedCue;
    FName SceneClosedCue;
    class UUILayerBase* SceneLayerRoot;
    FScriptDelegate __GetSceneInputMode__Delegate;
    FScriptDelegate __OnSceneActivated__Delegate;
    FScriptDelegate __OnSceneDeactivated__Delegate;
};

class UUIScrollbar : public UUIObject
{
public:
    class UUITexture* Background;
    FTextureCoordinates BackgroundCoordinates;
    class UUINumericEditBoxButton* IncrementButton;
    class UUINumericEditBoxButton* DecrementButton;
    class UUINumericEditBoxButton* MarkerButton;
    FUIStyleReference IncrementStyle;
    FUIStyleReference DecrementStyle;
    FUIStyleReference MarkerStyle;
    INT NudgeValue;
    FLOAT NudgeMultiplier;
    FLOAT NudgePercent;
    FLOAT MarkerPosPercent;
    FLOAT MarkerSizePercent;
    FUIScreenValue BarWidth;
    FUIScreenValue ButtonsExtent;
    BYTE ScrollbarOrientation;
    BITFIELD bAddCornerPadding : 1;
    FUIScreenValue_Position MousePosition;
    INT MousePositionDelta;
    BITFIELD bInitializeMarker : 1;
    FScriptDelegate __OnScrollActivity__Delegate;

    void execDragScroll(FFrame& Stack, RESULT_DECL);
    void execDragScrollEnd(FFrame& Stack, RESULT_DECL);
    void execDragScrollBegin(FFrame& Stack, RESULT_DECL);
    void execScrollDecrement(FFrame& Stack, RESULT_DECL);
    void execScrollIncrement(FFrame& Stack, RESULT_DECL);
    void execEnableCornerPadding(FFrame& Stack, RESULT_DECL);
    void execSetNudgeSizePixels(FFrame& Stack, RESULT_DECL);
    void execSetNudgeSizePercent(FFrame& Stack, RESULT_DECL);
    void execSetMarkerPosition(FFrame& Stack, RESULT_DECL);
    void execSetMarkerSize(FFrame& Stack, RESULT_DECL);
    void execGetScrollZoneWidth(FFrame& Stack, RESULT_DECL);
    void execGetScrollZoneExtent(FFrame& Stack, RESULT_DECL);
};

class UUIScrollFrame : public UUIContainer
{
public:
    class UUITexture* Background;
    FTextureCoordinates BackgroundCoordinates;
    BITFIELD bDisplayBackground : 1;
    BITFIELD bResolveRegion : 1;
    class UUIScrollbar* ScrollbarHorizontal;
    class UUIScrollbar* ScrollbarVertical;
    FUIScreenValue_Bounds RegionExtent;

    void execScrollVertical(FFrame& Stack, RESULT_DECL);
    void execScrollHorizontal(FFrame& Stack, RESULT_DECL);
    void execOnChildRepositioned(FFrame& Stack, RESULT_DECL);
};

class UUISequence : public USequence
{
public:
    void* VfTable_IUIEventContainer;
    TArray<class UUIEvent*> UIEvents;
};

class UUISlider : public UUIObject
{
public:
    void* VfTable_IUIDataStorePublisher;
    class UUITexture* Background;
    class UUITexture* SliderBar;
    class UUITexture* Marker;
    FTextureCoordinates BackgroundCoordinates;
    FTextureCoordinates BarCoordinates;
    FTextureCoordinates MarkerCoordinates;
    FUIDataStoreBinding DataSource;
    class UUIComp_DrawStringSlider* CaptionRenderComponent;
    FUIRangeData SliderValue;
    FLOAT MinValue;
    FLOAT MaxValue;
    FLOAT CurrentValue;
    FLOAT NudgeValue;
    BITFIELD bIntValuesOnly : 1;
    BITFIELD bRenderCaption : 1;
    BYTE SliderOrientation;
    FUIScreenValue BarSize;
    FUIScreenValue MarkerHeight;
    FUIScreenValue MarkerWidth;
    FUIStyleReference BarStyle;
    FUIStyleReference MarkerStyle;
    FUIStyleReference CaptionStyle;
    FName IncrementCue;
    FName DecrementCue;
};

class UUIState : public UUIRoot
{
public:
    void* VfTable_IUIEventContainer;
    class UUIStateSequence* StateSequence;
    TArray<FInputKeyAction> StateInputActions;
    TArray<FInputKeyAction> DisabledInputActions;
    FName MouseCursorName;
    BYTE PlayerIndexMask;
};

class UUIState_Active : public UUIState
{
public:
};

class UUIState_Disabled : public UUIState
{
public:
};

class UUIState_Enabled : public UUIState
{
public:
};

class UUIState_Focused : public UUIState
{
public:
};

class UUIState_Pressed : public UUIState
{
public:
};

class UUIStateSequence : public UUISequence
{
public:
};

class UUIStringRenderer : public UInterface
{
public:
};

class UUIStyle : public UUIRoot
{
public:
    FSTYLE_ID StyleID;
    FName StyleTag;
    FString StyleName;
    class UClass* StyleDataClass;
    FScriptMap StateDataMap;

    void execGetStyleForStateByClass(FFrame& Stack, RESULT_DECL);
    void execGetStyleForState(FFrame& Stack, RESULT_DECL);
};

class UUIStyle_Image : public UUIStyle_Data
{
public:
    class USurface* DefaultImage;
    FTextureCoordinates Coordinates;
    FUIImageAdjustmentData AdjustmentType[2];
};

class UUIStyle_Text : public UUIStyle_Data
{
public:
    class UFont* StyleFont;
    FUITextAttributes Attributes;
    BYTE Alignment[2];
};

class UUIStyleResolver : public UInterface
{
public:
};

class UUIToggleButton : public UUIButton
{
public:
};

class AVolumePathNode : public APathNode
{
public:
};

class UWallTransReachSpec : public UForcedReachSpec
{
public:
};

class AWeapon : public AInventory
{
public:
    BYTE CurrentFireMode;
    TArray<BYTE> ShouldFireOnRelease;
    TArray<BYTE> WeaponFireTypes;
    TArray<FName> FiringStatesArray;
    TArray<class UClass*> WeaponProjectiles;
    TArray<FLOAT> FireInterval;
    TArray<FLOAT> Spread;
    TArray<FLOAT> InstantHitDamage;
    TArray<FLOAT> InstantHitMomentum;
    TArray<class UClass*> InstantHitDamageTypes;
    FLOAT EquipTime;
    FLOAT PutDownTime;
    FVector FireOffset;
    BITFIELD bWeaponPutDown : 1;
    BITFIELD bCanThrow : 1;
    BITFIELD bInstantHit : 1;
    BITFIELD bMeleeWeapon : 1;
    FLOAT WeaponRange;
    class UMeshComponent* Mesh;
    FLOAT Priority;
    FLOAT BotRefireRate;
    FLOAT AIRating;
};

class UWindDirectionalSourceComponent : public UActorComponent
{
public:
    FVector Direction;
    FLOAT Strength;
    FLOAT Phase;
    FLOAT Frequency;
};

class UWindPointSourceComponent : public UActorComponent
{
public:
    FVector Position;
    FLOAT Strength;
    FLOAT Phase;
    FLOAT Frequency;
    FLOAT Radius;
    FLOAT Duration;
};

class AWorldInfo : public AZoneInfo
{
public:
    FPostProcessSettings DefaultPostProcessSettings;
    class APostProcessVolume* HighestPriorityPostProcessVolume;
    FReverbSettings DefaultReverbSettings;
    class AReverbVolume* HighestPriorityReverbVolume;
    TArray<class ULevelStreaming*> StreamingLevels;
    BITFIELD bMapNeedsLightingFullyRebuilt : 1;
    BITFIELD bRequestedBlockOnAsyncLoading : 1;
    BITFIELD bBegunPlay : 1;
    BITFIELD bPlayersOnly : 1;
    BITFIELD bDropDetail : 1;
    BITFIELD bAggressiveLOD : 1;
    BITFIELD bStartup : 1;
    BITFIELD bPathsRebuilt : 1;
    BITFIELD bHasPathNodes : 1;
    BITFIELD bNoDefaultInventoryForPlayer : 1;
    BITFIELD bNoPathWarnings : 1;
    BITFIELD bHighPriorityLoading : 1;
    BITFIELD bHalfClientUpdateRate : 1;
    TArray<class UEdLayer*> Layers;
    class UBookMark* BookMarks[10];
    FLOAT TimeDilation;
    FLOAT TimeSeconds;
    FLOAT RealTimeSeconds;
    FLOAT DeltaSeconds;
    FLOAT PauseDelay;
    FLOAT RealTimeToUnPause;
    class APlayerReplicationInfo* Pauser;
    class ULevelSummary* Summary;
    FString VisibleGroups;
    FString SelectedGroups;
    class UTexture2D* DefaultTexture;
    class UTexture2D* WireframeTexture;
    class UTexture2D* WhiteSquareTexture;
    class UTexture2D* LargeVertex;
    class UTexture2D* BSPVertex;
    TArray<FString> DeferredExecs;
    class AGameReplicationInfo* GRI;
    BYTE NetMode;
    FString ComputerName;
    FString EngineVersion;
    FString MinNetVersion;
    class AGameInfo* Game;
    FLOAT StallZ;
    FLOAT WorldGravityZ;
    FLOAT DefaultGravityZ;
    FLOAT GlobalGravityZ;
    FLOAT RBPhysicsGravityScaling;
    class ANavigationPoint* NavigationPointList;
    class AController* ControllerList;
    class APawn* PawnList;
    class ACoverLink* CoverList;
    FLOAT MoveRepSize;
    FString NextURL;
    FLOAT NextSwitchCountdown;
    INT PackedLightAndShadowMapTextureSize;
    FVector DefaultColorScale;
    TArray<class UClass*> GameTypesSupportedOnThisMap;
    TArray<FName> PreparingLevelNames;
    TArray<FName> CommittedLevelNames;
    class USeqAct_CrossFadeMusicTracks* LastMusicAction;
    FMusicTrackStruct LastMusicTrack;
    FRimShaderClassesDatum Gears_CharactersCOG;
    FRimShaderClassesDatumTwo Gears_CharactersLocust;
    FWeaponsDatum Gears_COGWeapons;
    FWeaponsDatumLocust Gears_LocustWeapons;

    void execSetStandbyCheatDetection(FFrame& Stack, RESULT_DECL);
    void execIsInSeamlessTravel(FFrame& Stack, RESULT_DECL);
    void execSeamlessTravel(FFrame& Stack, RESULT_DECL);
    void execCommitMapChange(FFrame& Stack, RESULT_DECL);
    void execIsMapChangeReady(FFrame& Stack, RESULT_DECL);
    void execIsPreparingMapChange(FFrame& Stack, RESULT_DECL);
    void execPrepareMapChange(FFrame& Stack, RESULT_DECL);
    void execNotifyMatchStarted(FFrame& Stack, RESULT_DECL);
    void execAllPawns(FFrame& Stack, RESULT_DECL);
    void execAllControllers(FFrame& Stack, RESULT_DECL);
    void execNavigationPointCheck(FFrame& Stack, RESULT_DECL);
    void execRadiusNavigationPoints(FFrame& Stack, RESULT_DECL);
    void execAllNavigationPoints(FFrame& Stack, RESULT_DECL);
    void execGetAddressURL(FFrame& Stack, RESULT_DECL);
    void execForceGarbageCollection(FFrame& Stack, RESULT_DECL);
    void execIsConsoleBuild(FFrame& Stack, RESULT_DECL);
    void execSetLevelRBGravity(FFrame& Stack, RESULT_DECL);
    void execGetGameSequence(FFrame& Stack, RESULT_DECL);
};
