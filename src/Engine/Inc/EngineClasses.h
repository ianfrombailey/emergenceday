// script structs and native classes of Engine. written by tools/gen_classes.py, do not edit.
#pragma once

#include "CoreClasses.h"
#include "EngineTypes.h"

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
class FMaterialResource;
class FTerrainMaterial;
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

    FTimerData() = default;
    FTimerData(ENoInit) : FuncName(NoInit) {}
};

struct FTraceHitInfo
{
    class UMaterial* Material;
    class UPhysicalMaterial* PhysMaterial;
    INT Item;
    FName BoneName;
    class UPrimitiveComponent* HitComponent;

    FTraceHitInfo() = default;
    FTraceHitInfo(ENoInit) : BoneName(NoInit) {}
};

struct FImpactInfo
{
    class AActor* HitActor;
    FVector HitLocation;
    FVector HitNormal;
    FVector RayDir;
    FTraceHitInfo HitInfo;

    FImpactInfo() = default;
    FImpactInfo(ENoInit) : HitInfo(NoInit) {}
};

struct FAnimSlotInfo
{
    FName SlotName;
    TArray<FLOAT> ChannelWeights;

    FAnimSlotInfo() = default;
    FAnimSlotInfo(ENoInit) : SlotName(NoInit), ChannelWeights(NoInit) {}
};

struct FAnimSlotDesc
{
    FName SlotName;
    INT NumChannels;

    FAnimSlotDesc() = default;
    FAnimSlotDesc(ENoInit) : SlotName(NoInit) {}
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
    BITFIELD : 0;
    BITFIELD bRadialImpulse : 1;

    FReplicatedHitImpulse() = default;
    FReplicatedHitImpulse(ENoInit) : BoneName(NoInit) {}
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
    FByteBulkData Data;
    INT SizeX;
    INT SizeY;

    FTexture2DMipMap() = default;
    FTexture2DMipMap(ENoInit) : Data(NoInit) {}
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

    FKeyValuePair() = default;
    FKeyValuePair(ENoInit) : Key(NoInit), Value(NoInit) {}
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

    FPlayerResponseLine() = default;
    FPlayerResponseLine(ENoInit) : PlayerName(NoInit), PlayerInfo(NoInit) {}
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

    FServerResponseLine() = default;
    FServerResponseLine(ENoInit) : IP(NoInit), ServerName(NoInit), MapName(NoInit), GameType(NoInit), ServerInfo(NoInit), PlayerInfo(NoInit) {}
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

    FClientAdjustment() = default;
    FClientAdjustment(ENoInit) : NewState(NoInit) {}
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

    FInputMatchRequest() = default;
    FInputMatchRequest(ENoInit) : Inputs(NoInit), MatchFuncName(NoInit), FailedFuncName(NoInit), RequestName(NoInit) {}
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

    FMusicTrackStruct() = default;
    FMusicTrackStruct(ENoInit) : TrackType(NoInit) {}
};

struct FAudioComponentParam
{
    FName ParamName;
    FLOAT FloatParam;
    class USoundNodeWave* WaveParam;

    FAudioComponentParam() = default;
    FAudioComponentParam(ENoInit) : ParamName(NoInit) {}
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

    FAnimNotifyEvent() = default;
    FAnimNotifyEvent(ENoInit) : Comment(NoInit) {}
};

struct FRawAnimSequenceTrack
{
    TArray<FVector> PosKeys;
    TArray<FQuat> RotKeys;
    TArray<FLOAT> KeyTimes;

    FRawAnimSequenceTrack() = default;
    FRawAnimSequenceTrack(ENoInit) : PosKeys(NoInit), RotKeys(NoInit), KeyTimes(NoInit) {}
};

struct FTranslationTrack
{
    TArray<FVector> PosKeys;
    TArray<FLOAT> Times;

    FTranslationTrack() = default;
    FTranslationTrack(ENoInit) : PosKeys(NoInit), Times(NoInit) {}
};

struct FRotationTrack
{
    TArray<FQuat> RotKeys;
    TArray<FLOAT> Times;

    FRotationTrack() = default;
    FRotationTrack(ENoInit) : RotKeys(NoInit), Times(NoInit) {}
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

    FAnimBlendChild() = default;
    FAnimBlendChild(ENoInit) : Name(NoInit) {}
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

    FAimComponent() = default;
    FAimComponent(ENoInit) : BoneName(NoInit) {}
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

    FAimOffsetProfile() = default;
    FAimOffsetProfile(ENoInit) : ProfileName(NoInit), AimComponents(NoInit), AnimName_LU(NoInit), AnimName_LC(NoInit), AnimName_LD(NoInit), AnimName_CU(NoInit), AnimName_CC(NoInit), AnimName_CD(NoInit), AnimName_RU(NoInit), AnimName_RC(NoInit), AnimName_RD(NoInit) {}
};

struct FChildBoneBlendInfo
{
    TArray<FLOAT> TargetPerBoneWeight;
    FName InitTargetStartBone;
    FLOAT InitPerBoneIncrease;
    FName OldStartBone;
    FLOAT OldBoneIncrease;
    TArray<BYTE> TargetRequiredBones;

    FChildBoneBlendInfo() = default;
    FChildBoneBlendInfo(ENoInit) : TargetPerBoneWeight(NoInit), InitTargetStartBone(NoInit), OldStartBone(NoInit), TargetRequiredBones(NoInit) {}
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

    FAnimInfo() = default;
    FAnimInfo(ENoInit) : AnimSeqName(NoInit) {}
};

struct FAnimBlendInfo
{
    FName AnimName;
    FAnimInfo AnimInfo;
    FLOAT Weight;

    FAnimBlendInfo() = default;
    FAnimBlendInfo(ENoInit) : AnimName(NoInit), AnimInfo(NoInit) {}
};

struct FSynchGroup
{
    TArray<class UAnimNodeSequence*> SeqNodes;
    class UAnimNodeSequence* MasterNode;
    FName GroupName;
    BITFIELD bFireSlaveNotifies : 1;
    FLOAT RateScale;

    FSynchGroup() = default;
    FSynchGroup(ENoInit) : SeqNodes(NoInit), GroupName(NoInit) {}
};

struct FCompressedTrack
{
    TArray<BYTE> ByteStream;
    TArray<FLOAT> Times;
    FLOAT Mins[3];
    FLOAT Ranges[3];

    FCompressedTrack() = default;
    FCompressedTrack(ENoInit) : ByteStream(NoInit), Times(NoInit) {}
};

struct FAnimSetMeshLinkup
{
    FString SkelMeshPathName;
    TArray<INT> BoneToTrackTable;
    TArray<BYTE> BoneUseAnimTranslation;

    FAnimSetMeshLinkup() = default;
    FAnimSetMeshLinkup(ENoInit) : SkelMeshPathName(NoInit), BoneToTrackTable(NoInit), BoneUseAnimTranslation(NoInit) {}
};

struct FSkelControlListHead
{
    FName BoneName;
    class USkelControlBase* ControlHead;
    INT DrawY;

    FSkelControlListHead() = default;
    FSkelControlListHead(ENoInit) : BoneName(NoInit) {}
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

    FSoundGroup() = default;
    FSoundGroup(ENoInit) : GroupName(NoInit), ChildGroupNames(NoInit) {}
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

    FKConvexElem() = default;
    FKConvexElem(ENoInit) : VertexData(NoInit), PermutedVertexData(NoInit), FaceTriData(NoInit), EdgeDirections(NoInit), FaceNormalDirections(NoInit), FacePlaneData(NoInit) {}
};

struct FKAggregateGeom
{
    TArray<FKSphereElem> SphereElems;
    TArray<FKBoxElem> BoxElems;
    TArray<FKSphylElem> SphylElems;
    TArray<FKConvexElem> ConvexElems;
    void* RenderInfo;

    FKAggregateGeom() = default;
    FKAggregateGeom(ENoInit) : SphereElems(NoInit), BoxElems(NoInit), SphylElems(NoInit), ConvexElems(NoInit) {}
};

struct FKCachedConvexData_Mirror
{
    TArray<INT> CachedConvexElements;

    FKCachedConvexData_Mirror() = default;
    FKCachedConvexData_Mirror(ENoInit) : CachedConvexElements(NoInit) {}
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
    TRefCountPtr<FLightMap> LightMap;

    FStaticMeshComponentLODInfo() = default;
    FStaticMeshComponentLODInfo(ENoInit) : ShadowMaps(NoInit), ShadowVertexBuffers(NoInit), LightMap(NoInit) {}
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

    FUIStyleReference() = default;
    FUIStyleReference(ENoInit) : DefaultStyleTag(NoInit) {}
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
    alignas(FUIScreenValue_Position) BYTE AfterSuper[0];
};

struct FAutoSizePadding : FUIScreenValue_Position
{
    alignas(FUIScreenValue_Position) BYTE AfterSuper[0];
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

    FInputEventSubscription() = default;
    FInputEventSubscription(ENoInit) : KeyName(NoInit), Subscribers(NoInit) {}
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

    FInputKeyAction() = default;
    FInputKeyAction(ENoInit) : InputKeyName(NoInit), ActionsToExecute(NoInit) {}
};

struct FStateInputKeyAction : FInputKeyAction
{
    alignas(FInputKeyAction) BYTE AfterSuper[0];
    class UClass* Scope;

    FStateInputKeyAction() = default;
    FStateInputKeyAction(ENoInit) : FInputKeyAction(NoInit) {}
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
    BITFIELD : 0;
    BYTE CaretType;
    FLOAT CaretWidth;
    FName CaretStyle;
    INT CaretPosition;
    class UMaterialInstance* CaretMaterial;

    FUIStringCaretParameters() = default;
    FUIStringCaretParameters(ENoInit) : CaretStyle(NoInit) {}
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

    FModifierData() = default;
    FModifierData(ENoInit) : InlineFontStack(NoInit) {}
};

struct FUIStringNodeModifier
{
    FUIStyleDataContainer CustomStyleData;
    TArray<FModifierData> ModifierStack;
    class UUIState* CurrentMenuState;

    FUIStringNodeModifier() = default;
    FUIStringNodeModifier(ENoInit) : ModifierStack(NoInit) {}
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

    FUIStringNode() = default;
    FUIStringNode(ENoInit) : SourceText(NoInit) {}
};

struct FUIStringNode_Text : FUIStringNode
{
    alignas(FUIStringNode) BYTE AfterSuper[0];
    FString RenderedText;
    FUIStyleDataContainer NodeStyleParameters;

    FUIStringNode_Text() = default;
    FUIStringNode_Text(ENoInit) : FUIStringNode(NoInit), RenderedText(NoInit) {}
};

struct FUIStringNode_Image : FUIStringNode
{
    alignas(FUIStringNode) BYTE AfterSuper[0];
    FVector2D ForcedExtent;
    class UUITexture* RenderedImage;

    FUIStringNode_Image() = default;
    FUIStringNode_Image(ENoInit) : FUIStringNode(NoInit) {}
};

struct FUIStringNode_NestedMarkupParent : FUIStringNode
{
    alignas(FUIStringNode) BYTE AfterSuper[0];

    FUIStringNode_NestedMarkupParent() = default;
    FUIStringNode_NestedMarkupParent(ENoInit) : FUIStringNode(NoInit) {}
};

struct FUIStringNode_FormattedNodeParent : FUIStringNode_Text
{
    alignas(FUIStringNode_Text) BYTE AfterSuper[0];

    FUIStringNode_FormattedNodeParent() = default;
    FUIStringNode_FormattedNodeParent(ENoInit) : FUIStringNode_Text(NoInit) {}
};

struct FWrappedStringElement
{
    FString Value;
    FVector2D LineExtent;

    FWrappedStringElement() = default;
    FWrappedStringElement(ENoInit) : Value(NoInit) {}
};

struct FUIMouseCursor
{
    FName CursorStyle;
    class UUITexture* Cursor;

    FUIMouseCursor() = default;
    FUIMouseCursor(ENoInit) : CursorStyle(NoInit) {}
};

struct FInputEventParameters
{
    INT PlayerIndex;
    INT ControllerId;
    FName InputKeyName;
    BYTE EventType;
    FLOAT InputDelta;
    FLOAT DeltaTime;

    FInputEventParameters() = default;
    FInputEventParameters(ENoInit) : InputKeyName(NoInit) {}
};

struct FUIAxisEmulationDefinition
{
    FName AxisInputKey;
    FName AdjacentAxisInputKey;
    BITFIELD bEmulateButtonPress : 1;
    FName InputKeyToEmulate[2];

    FUIAxisEmulationDefinition() = default;
    FUIAxisEmulationDefinition(ENoInit) : AxisInputKey(NoInit), AdjacentAxisInputKey(NoInit), InputKeyToEmulate{NoInit, NoInit} {}
};

struct FUIInputActionAlias
{
    FName InputAliasName;
    TArray<FName> InputKeyNames;

    FUIInputActionAlias() = default;
    FUIInputActionAlias(ENoInit) : InputAliasName(NoInit), InputKeyNames(NoInit) {}
};

struct FUIInputAliasStateMap
{
    class UClass* State;
    TArray<FUIInputActionAlias> StateInputAliases;

    FUIInputAliasStateMap() = default;
    FUIInputAliasStateMap(ENoInit) : StateInputAliases(NoInit) {}
};

struct FUIInputAliasMap
{
    FScriptMap InputAliasLookupTable;

    FUIInputAliasMap() = default;
    FUIInputAliasMap(ENoInit) : InputAliasLookupTable(NoInit) {}
};

struct FUIInputAliasClassMap
{
    class UClass* WidgetClass;
    TArray<FUIInputAliasStateMap> WidgetStates;
    FScriptMap StateLookupTable;
    FScriptMap StateStructLookupTable;

    FUIInputAliasClassMap() = default;
    FUIInputAliasClassMap(ENoInit) : WidgetStates(NoInit), StateLookupTable(NoInit), StateStructLookupTable(NoInit) {}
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

    FSeqOpInputLink() = default;
    FSeqOpInputLink(ENoInit) : LinkDesc(NoInit), LinkAction(NoInit) {}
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

    FSeqOpOutputLink() = default;
    FSeqOpOutputLink(ENoInit) : Links(NoInit), LinkDesc(NoInit), LinkAction(NoInit) {}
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

    FSeqVarLink() = default;
    FSeqVarLink(ENoInit) : LinkedVariables(NoInit), LinkDesc(NoInit), LinkVar(NoInit), PropertyName(NoInit) {}
};

struct FSeqEventLink
{
    class UClass* ExpectedType;
    TArray<class USequenceEvent*> LinkedEvents;
    FString LinkDesc;
    INT DrawX;
    BITFIELD bHidden : 1;

    FSeqEventLink() = default;
    FSeqEventLink(ENoInit) : LinkedEvents(NoInit), LinkDesc(NoInit) {}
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
    alignas(FNavReference) BYTE AfterSuper[0];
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

    FFireLink() = default;
    FFireLink(ENoInit) : CoverActions(NoInit) {}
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

    FCoverSlot() = default;
    FCoverSlot(ENoInit) : FireLinks(NoInit), ForcedFireLinks(NoInit), RejectedFireLinks(NoInit), ExposedFireLinks(NoInit), TurnTarget(NoInit), SlipTarget(NoInit), OverlapClaims(NoInit) {}
};

struct FUIDataProviderField
{
    FName FieldTag;
    BYTE FieldType;
    TArray<class UUIDataProvider*> FieldProviders;

    FUIDataProviderField() = default;
    FUIDataProviderField(ENoInit) : FieldTag(NoInit), FieldProviders(NoInit) {}
};

struct FUIProviderScriptFieldValue
{
    FName PropertyTag;
    BYTE PropertyType;
    FString StringValue;
    class USurface* ImageValue;
    TArray<INT> ArrayValue;
    FUIRangeData RangeValue;

    FUIProviderScriptFieldValue() = default;
    FUIProviderScriptFieldValue(ENoInit) : PropertyTag(NoInit), StringValue(NoInit), ArrayValue(NoInit) {}
};

struct FUIProviderFieldValue : FUIProviderScriptFieldValue
{
    alignas(FUIProviderScriptFieldValue) BYTE AfterSuper[0];
    void* CustomStringNode;

    FUIProviderFieldValue() = default;
    FUIProviderFieldValue(ENoInit) : FUIProviderScriptFieldValue(NoInit) {}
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

    FPlayerDataStoreGroup() = default;
    FPlayerDataStoreGroup(ENoInit) : DataStores(NoInit) {}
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
    alignas(FMaterialInput) BYTE AfterSuper[0];
    BITFIELD UseConstant : 1;
    FColor Constant;
};

struct FScalarMaterialInput : FMaterialInput
{
    alignas(FMaterialInput) BYTE AfterSuper[0];
    BITFIELD UseConstant : 1;
    FLOAT Constant;
};

struct FVectorMaterialInput : FMaterialInput
{
    alignas(FMaterialInput) BYTE AfterSuper[0];
    BITFIELD UseConstant : 1;
    FVector Constant;
};

struct FVector2MaterialInput : FMaterialInput
{
    alignas(FMaterialInput) BYTE AfterSuper[0];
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

    FParticleSysParam() = default;
    FParticleSysParam(ENoInit) : Name(NoInit) {}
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

    FURL() = default;
    FURL(ENoInit) : Protocol(NoInit), Host(NoInit), Map(NoInit), Op(NoInit), Portal(NoInit) {}
};

struct FLevelStreamingStatus
{
    FName PackageName;
    BITFIELD bShouldBeLoaded : 1;
    BITFIELD bShouldBeVisible : 1;

    FLevelStreamingStatus() = default;
    FLevelStreamingStatus(ENoInit) : PackageName(NoInit) {}
};

struct FPerMapPackagesInfo
{
    FName MapName;
    TArray<FName> PackagesToLoad;
    TArray<class UObject*> LoadedObjects;

    FPerMapPackagesInfo() = default;
    FPerMapPackagesInfo(ENoInit) : MapName(NoInit), PackagesToLoad(NoInit), LoadedObjects(NoInit) {}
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

    FSplitscreenData() = default;
    FSplitscreenData(ENoInit) : PlayerData(NoInit) {}
};

struct FConsoleMessage
{
    FString Text;
    FColor TextColor;
    FLOAT MessageLife;
    class APlayerReplicationInfo* PRI;

    FConsoleMessage() = default;
    FConsoleMessage(ENoInit) : Text(NoInit) {}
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

    FHudLocalizedMessage() = default;
    FHudLocalizedMessage(ENoInit) : StringMessage(NoInit) {}
};

struct FKeyBind
{
    FName Name;
    FString Command;
    BITFIELD Control : 1;
    BITFIELD Shift : 1;
    BITFIELD Alt : 1;

    FKeyBind() = default;
    FKeyBind(ENoInit) : Name(NoInit), Command(NoInit) {}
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

    FCurveEdEntry() = default;
    FCurveEdEntry(ENoInit) : CurveName(NoInit) {}
};

struct FCurveEdTab
{
    FString TabName;
    TArray<FCurveEdEntry> Curves;
    FLOAT ViewStartInput;
    FLOAT ViewEndInput;
    FLOAT ViewStartOutput;
    FLOAT ViewEndOutput;

    FCurveEdTab() = default;
    FCurveEdTab(ENoInit) : TabName(NoInit), Curves(NoInit) {}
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

    FAnimControlTrackKey() = default;
    FAnimControlTrackKey(ENoInit) : AnimSeqName(NoInit) {}
};

struct FDirectorTrackCut
{
    FLOAT Time;
    FLOAT TransitionTime;
    FName TargetCamGroup;

    FDirectorTrackCut() = default;
    FDirectorTrackCut(ENoInit) : TargetCamGroup(NoInit) {}
};

struct FEventTrackKey
{
    FLOAT Time;
    FName EventName;

    FEventTrackKey() = default;
    FEventTrackKey(ENoInit) : EventName(NoInit) {}
};

struct FFaceFXTrackKey
{
    FLOAT StartTime;
    FString FaceFXGroupName;
    FString FaceFXSeqName;

    FFaceFXTrackKey() = default;
    FFaceFXTrackKey(ENoInit) : FaceFXGroupName(NoInit), FaceFXSeqName(NoInit) {}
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

    FAttachment() = default;
    FAttachment(ENoInit) : BoneName(NoInit) {}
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

    FVectorParameterValue() = default;
    FVectorParameterValue(ENoInit) : ParameterName(NoInit) {}
};

struct FScalarParameterValue
{
    FName ParameterName;
    FLOAT ParameterValue;

    FScalarParameterValue() = default;
    FScalarParameterValue(ENoInit) : ParameterName(NoInit) {}
};

struct FTextureParameterValue
{
    FName ParameterName;
    class UTexture* ParameterValue;

    FTextureParameterValue() = default;
    FTextureParameterValue(ENoInit) : ParameterName(NoInit) {}
};

struct FMorphNodeConn
{
    TArray<class UMorphNodeBase*> ChildNodes;
    FName ConnName;
    INT DrawY;

    FMorphNodeConn() = default;
    FMorphNodeConn(ENoInit) : ChildNodes(NoInit), ConnName(NoInit) {}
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

    FOnlineFriend() = default;
    FOnlineFriend(ENoInit) : NickName(NoInit), PresenceInfo(NoInit) {}
};

struct FOnlineContent
{
    INT UserIndex;
    FString FriendlyName;
    FString ContentPath;
    TArray<FString> ContentPackages;
    TArray<FString> ContentFiles;

    FOnlineContent() = default;
    FOnlineContent(ENoInit) : FriendlyName(NoInit), ContentPath(NoInit), ContentPackages(NoInit), ContentFiles(NoInit) {}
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

    FStringIdToStringMapping() = default;
    FStringIdToStringMapping(ENoInit) : Name(NoInit) {}
};

struct FLocalizedStringSettingMetaData
{
    INT Id;
    FName Name;
    TArray<FStringIdToStringMapping> ValueMappings;

    FLocalizedStringSettingMetaData() = default;
    FLocalizedStringSettingMetaData(ENoInit) : Name(NoInit), ValueMappings(NoInit) {}
};

struct FSettingsPropertyPropertyMetaData
{
    INT Id;
    FName Name;
    FString MinVal;
    FString MaxVal;

    FSettingsPropertyPropertyMetaData() = default;
    FSettingsPropertyPropertyMetaData(ENoInit) : Name(NoInit), MinVal(NoInit), MaxVal(NoInit) {}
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

    FIdToStringMapping() = default;
    FIdToStringMapping(ENoInit) : Name(NoInit) {}
};

struct FOnlineProfileSettingMetaData
{
    INT Id;
    FName Name;
    BYTE MappingType;
    TArray<FIdToStringMapping> ValueMappings;

    FOnlineProfileSettingMetaData() = default;
    FOnlineProfileSettingMetaData(ENoInit) : Name(NoInit), ValueMappings(NoInit) {}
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

    FOnlineStatsRow() = default;
    FOnlineStatsRow(ENoInit) : NickName(NoInit), Columns(NoInit) {}
};

struct FColumnMetaData
{
    INT Id;
    FName Name;

    FColumnMetaData() = default;
    FColumnMetaData(ENoInit) : Name(NoInit) {}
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

    FBeamTargetData() = default;
    FBeamTargetData(ENoInit) : TargetName(NoInit) {}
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

    FKCachedConvexDataElement() = default;
    FKCachedConvexDataElement(ENoInit) : ConvexElementData(NoInit) {}
};

struct FKCachedConvexData
{
    TArray<FKCachedConvexDataElement> CachedConvexElements;

    FKCachedConvexData() = default;
    FKCachedConvexData(ENoInit) : CachedConvexElements(NoInit) {}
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

    FPathSizeInfo() = default;
    FPathSizeInfo(ENoInit) : Desc(NoInit) {}
};

struct FUIDataStoreBinding
{
    FScriptInterface Subscriber;
    BYTE RequiredFieldType;
    FString MarkupString;
    FName DataStoreName;
    FName DataStoreField;
    class UUIDataStore* ResolvedDataStore;

    FUIDataStoreBinding() = default;
    FUIDataStoreBinding(ENoInit) : MarkupString(NoInit), DataStoreName(NoInit), DataStoreField(NoInit) {}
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

    FLevelStreamingNameCombo() = default;
    FLevelStreamingNameCombo(ENoInit) : LevelName(NoInit) {}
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

    FSwitchClassInfo() = default;
    FSwitchClassInfo(ENoInit) : ClassName(NoInit) {}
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

    FSkeletalMeshLODInfo() = default;
    FSkeletalMeshLODInfo(ENoInit) : LODMaterialMap(NoInit) {}
};

struct FDistanceDatum
{
    FRawDistributionFloat FadeInDistance;
    FRawDistributionFloat FadeOutDistance;
    FLOAT Volume;

    FDistanceDatum() = default;
    FDistanceDatum(ENoInit) : FadeInDistance(NoInit), FadeOutDistance(NoInit) {}
};

struct FSubtitleCue
{
    FString Text;
    FLOAT Time;

    FSubtitleCue() = default;
    FSubtitleCue(ENoInit) : Text(NoInit) {}
};

struct FVehicleState
{
    FRigidBodyState RBState;
    BYTE ServerBrake;
    BYTE ServerGas;
    BYTE ServerGear;
    BYTE ServerSteering;
    BYTE ServerRise;
    BITFIELD : 0;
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

    FTerrainLayer() = default;
    FTerrainLayer(ENoInit) : Name(NoInit) {}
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

    FTerrainDecoration() = default;
    FTerrainDecoration(ENoInit) : Instances(NoInit) {}
};

struct FTerrainDecoLayer
{
    FString Name;
    TArray<FTerrainDecoration> Decorations;
    INT AlphaMapIndex;

    FTerrainDecoLayer() = default;
    FTerrainDecoLayer(ENoInit) : Name(NoInit), Decorations(NoInit) {}
};

struct FTerrainMaterialResource
{
};

struct FTerrainFoliageMeshResource
{
};

struct FTerrainkDOPTree
{
    TArray<FkDOPNode> Nodes;
    TArray<FkDOPCollisionTriangle> Triangles;

    FTerrainkDOPTree() = default;
    FTerrainkDOPTree(ENoInit) : Nodes(NoInit), Triangles(NoInit) {}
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

    FUIListElementCell() = default;
    FUIListElementCell(ENoInit) : CellStyle{NoInit, NoInit, NoInit} {}
};

struct FUIListElementCellTemplate : FUIListElementCell
{
    alignas(FUIListElementCell) BYTE AfterSuper[0];
    FName CellDataField;
    FUIScreenValue CellSize;

    FUIListElementCellTemplate() = default;
    FUIListElementCellTemplate(ENoInit) : FUIListElementCell(NoInit), CellDataField(NoInit) {}
};

struct FUIListItemDataBinding
{
    FScriptInterface DataSourceProvider;
    FName DataSourceTag;
    INT DataSourceIndex;

    FUIListItemDataBinding() = default;
    FUIListItemDataBinding(ENoInit) : DataSourceTag(NoInit) {}
};

struct FUIListItem
{
    FUIListItemDataBinding DataSource;
    TArray<FUIListElementCell> Cells;

    FUIListItem() = default;
    FUIListItem(ENoInit) : DataSource(NoInit), Cells(NoInit) {}
};

struct FUIElementCellSchema
{
    TArray<FUIListElementCellTemplate> Cells;

    FUIElementCellSchema() = default;
    FUIElementCellSchema(ENoInit) : Cells(NoInit) {}
};

struct FUISoundCue
{
    FName SoundName;
    class USoundCue* SoundToPlay;

    FUISoundCue() = default;
    FUISoundCue(ENoInit) : SoundName(NoInit) {}
};

struct FProfileSettingsArrayProvider
{
    INT ProfileSettingsId;
    FName ProfileSettingsName;
    class UUIDataProvider_OnlineProfileSettingsArray* Provider;

    FProfileSettingsArrayProvider() = default;
    FProfileSettingsArrayProvider(ENoInit) : ProfileSettingsName(NoInit) {}
};

struct FSettingsArrayProvider
{
    INT SettingsId;
    FName SettingsName;
    class UUIDataProvider_SettingsArray* Provider;

    FSettingsArrayProvider() = default;
    FSettingsArrayProvider(ENoInit) : SettingsName(NoInit) {}
};

struct FGameResourceDataProvider
{
    FName ProviderTag;
    FString ProviderClassName;
    class UClass* ProviderClass;

    FGameResourceDataProvider() = default;
    FGameResourceDataProvider(ENoInit) : ProviderTag(NoInit), ProviderClassName(NoInit) {}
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

    FUIAxisEmulationData() = default;
    FUIAxisEmulationData(ENoInit) : CurrentRepeatKey(NoInit) {}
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
    DECLARE_CLASS(AActor, UObject, UObject, 0x801, "Engine", "Engine")

    virtual FMatrix LocalToWorld() const; // 0x12c, 821911e0
    void DetachComponent(class UActorComponent* component); // 823725e0
    virtual APlayerController* GetAPlayerController() { return nullptr; } // 0x23c
    virtual AController* GetAController() { return nullptr; } // 0x240
    virtual APawn* GetAPawn() { return nullptr; } // 0x248
    UBOOL IsOverlapping(AActor* other, struct FCheckResult* hit = nullptr); // 823214f0
    UBOOL SuggestTossVelocity(FVector* tossVelocity, const FVector& destination, const FVector& start, FLOAT tossSpeed, FLOAT baseTossZ, FLOAT desiredZPct, const FVector& collisionSize, FLOAT terminalVelocity); // 82392878
    virtual void GetBoundingCylinder(FLOAT& collisionRadius, FLOAT& collisionHeight); // 0xd4
    virtual void PostBeginPlay(); // 0x17c, 823a1cc8
    virtual void SetPhysics(BYTE newPhysics, AActor* newFloor = nullptr, FVector newFloorNormal = FVector{0.f, 0.f, 1.f}); // 0x180, 823be648
    virtual FLOAT GetGravityZ(); // 0xdc, 823bded8
    // where a controller goes to reach this actor
    virtual FVector GetDestination(AController* c); // 0xd8, 82399a60
    virtual FVector GetCylinderExtent() const; // 0x134, 82320918
    virtual UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest); // 0x210, 82390900
    virtual UBOOL TouchReachSucceeded(APawn* p, const FVector& testPosition); // 0x214, 823909e0
    FBox GetComponentsBoundingBox(UBOOL bNonColliding = 0); // 82321240
    void eventTouch(AActor* Other, FVector HitLocation, FVector HitNormal); // 82324548
    APhysicsVolume* GetAPhysicsVolume(); // 823a24a8
    UBOOL IsOwnedBy(const AActor* other) const { for (const AActor* a = this; a; a = a->Owner) if (a == other) return 1; return 0; }
    virtual void SetBase(AActor* newBase, FVector newFloor = FVector{0.f, 0.f, 1.f}, UBOOL bNotifyActor = 1, USkeletalMeshComponent* skelComp = nullptr, FName boneName = FName()); // 0x14c, 82321c38
    virtual void PostScriptDestroyed() {} // 0x138
    virtual APlayerController* GetTopPlayerController() { return nullptr; } // 0xec, 82790788
    virtual UBOOL IsPlayerOwned() { return 0; } // 0xf0, 82790788
    virtual UBOOL IgnoreBlockingBy(const AActor* other) const; // 0xf4, 82322590
    virtual UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags); // 0x13c, 82322e88
    virtual UBOOL IgnoresPlayersOnly() { return 0; } // 0x15c, 82790788
    virtual UBOOL DelayScriptReplication(FLOAT lastFullUpdateTime) { return 0; } // 0x164, 82790788
    virtual AActor* AssociatedLevelGeometry(); // 0x208, 823a3ee0
    virtual UBOOL IsBrush() const { return 0; } // 0x234, 82790788
    UBOOL IsBlockedBy(const AActor* other, const UPrimitiveComponent* primitive) const; // 82322418
    UBOOL IsEncroacher() const;
    void SetCollisionSize(FLOAT radius, FLOAT height); // 82320f68
    UBOOL TestCanSeeMe(APlayerController* viewer); // 8238d2a8
    virtual AProjectile* GetAProjectile() { return nullptr; } // 0x250
    virtual void FindBase(); // 0xd0, 823be4a0
    virtual FLOAT GetTerminalVelocity(); // 0xcc, 823bde60
    virtual void performPhysics(FLOAT deltaSeconds); // 0x184, 823be8c8
    virtual void physicsRotation(FLOAT deltaTime); // 0x1a0, 823bf530
    virtual void physProjectile(FLOAT deltaTime, INT iterations); // 0x188, 823c72e0
    virtual void physFalling(FLOAT deltaTime, INT iterations); // 0x198, 823c4c88
    virtual void physWalking(FLOAT deltaTime, INT iterations); // 0x19c, 823c6df8
    virtual void physInterpolating(FLOAT deltaTime); // 0x1b8, 823c96c0
    virtual void physRigidBody(FLOAT deltaTime); // 0x1bc, 823ba838
    virtual void UpdateRelativeRotation(); // 82321008
    virtual void SetZone(UBOOL bTest, UBOOL bForceRefresh); // 0x16c, 823a1058
    virtual void SetVolumes(const TArray<AActor*>& volumes); // 0x170, 823a1520
    virtual UBOOL Tick(FLOAT deltaSeconds, INT tickType); // 0x10c, 823cb0f0
    virtual UBOOL InStasis(); // 0x110, 823cb090
    virtual void TickAuthoritative(FLOAT deltaSeconds); // 0x150, 823ca878
    virtual void TickSimulated(FLOAT deltaSeconds) { TickAuthoritative(deltaSeconds); } // 0x154, 823ca960
    void UpdateTimers(FLOAT deltaSeconds); // 823cbc68
    void UnTouchActors(); // 82320c08
    void FindTouchingActors(); // 82320c88
    UBOOL BeginTouch(AActor* other, const FVector& hitLocation, const FVector& hitNormal); // 823218a0
    void EndTouch(AActor* other, UBOOL bNoNotifySelf); // 823219c8
    void eventUnTouch(AActor* Other); // 823244d0
    void eventPhysicsVolumeChange(APhysicsVolume* NewVolume); // 823a2608
    void eventPostTouch(AActor* Other); // 823c9fd0
    void eventTick(FLOAT DeltaTime); // 823d04c0
    virtual void TickSpecial(FLOAT deltaSeconds) {} // 0x158
    virtual void ProcessState(FLOAT deltaSeconds); // 0xac, 82370288
    UBOOL MoveSmooth(FVector delta); // 823be078
    virtual void processHitWall(FVector hitNormal, AActor* hitActor); // 0x190, 823c2900
    virtual void SmoothHitWall(FVector hitNormal, AActor* hitActor); // 0x1a8, 823be3f0
    virtual void stepUp(const FVector& gravDir, const FVector& desiredDir, const FVector& delta, FCheckResult& hit); // 0x1ac, 823c22f8
    void TwoWallAdjust(const FVector& desiredDir, FVector& delta, const FVector& hitNormal, const FVector& oldHitNormal, FLOAT hitTime); // 823ca188
    virtual void processLanded(FVector hitNormal, AActor* hitActor, FLOAT remainingTime, INT iterations); // 0x194, 823c3618
    virtual FRotator FindSlopeRotation(FVector floorNormal, FRotator newRotation); // 0x1a4, 823bef78
    virtual class APortalTeleporter* GetAPortalTeleporter() { return nullptr; } // 0x258, 82790788
    void eventHitWall(FVector HitNormal, AActor* Wall); // 823ca0f0
    void eventLanded(FVector HitNormal, AActor* FloorActor); // 823c9d68
    void eventFalling(); // 823c9e78
    void GetNetBuoyancy(FLOAT& netBuoyancy, FLOAT& netFluidFriction); // 823c6588
    void CheckStillInWorld(); // 82321320
    virtual UBOOL ShrinkCollision(AActor* hitActor, const FVector& startLocation) { return 0; } // 0x1b0, 82790788
    virtual void GrowCollision() {} // 0x1b4, 82482408
    void PostLoad() override;
    UBOOL IsStatic() const { return bStatic || (bNoDelete && !bMovable); } // 82324840
    TArray<class UActorComponent*> Components{NoInit};
    TArray<class UActorComponent*> AllComponents{NoInit};
    BYTE Physics;
    BYTE RemoteRole;
    BYTE Role;
    BYTE TickGroup;
    class AActor* Owner;
    class AActor* Base;
    TArray<FTimerData> Timers{NoInit};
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
    FName Tag{NoInit};
    FName InitialState{NoInit};
    FName Group{NoInit};
    TArray<class AActor*> Touching{NoInit};
    FLOAT LatentFloat;
    class UAnimNodeSequence* LatentSeqNode;
    class APhysicsVolume* PhysicsVolume;
    FVector Location;
    FRotator Rotation;
    FVector Velocity;
    FVector Acceleration;
    class USkeletalMeshComponent* BaseSkelComponent;
    FName BaseBoneName{NoInit};
    TArray<class AActor*> Attached{NoInit};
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
    TArray<class UClass*> SupportedEvents{NoInit};
    TArray<class USequenceEvent*> GeneratedEvents{NoInit};
    TArray<class USeqAct_Latent*> LatentActions{NoInit};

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
    void execPollSleep(FFrame& Stack, RESULT_DECL);
    void execPollFinishAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNode : public UObject
{
    DECLARE_CLASS(UAnimNode, UObject, UObject, 0x1, "Engine", "Engine")

    virtual void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent); // 0xd0, 823d5f40
    // the anim sets of the component changed: looks the sequences up again
    virtual void AnimSetsUpdated(); // 0xd4, 823d5f90
    virtual void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) {} // 0xd8
    virtual UBOOL CanBlendTo() { return 1; } // 0xdc
    virtual UBOOL CanBlendOutFrom() { return 1; } // 0xe0
    virtual void BuildTickArray(TArray<UAnimNode*>& outTickArray) {} // 0xe4
    virtual void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion); // 0xe8, 823d6108
    virtual void OnBecomeRelevant(); // 0xec, 823d5ea0
    virtual void OnCeaseRelevant(); // 0xf0, 823d5ef0
    virtual void SetAnim(FName sequence) {} // 0xf4
    virtual void SetPosition(FLOAT newTime, UBOOL bFireNotifies) {} // 0xf8
    virtual FIntPoint GetConnectionLocation(INT connType, INT connIndex); // 0x100, 823d3580
    virtual INT GetNumSliders() const { return 0; } // 0x104
    virtual INT GetSliderType(INT sliderIndex) const { return 0; } // 0x108
    virtual FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) { return 0.f; } // 0x10c
    virtual void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) {} // 0x110
    virtual FString GetSliderDrawValue(INT sliderIndex) { return FString(); } // 0x114
    virtual void GetNodesInternal(TArray<UAnimNode*>& nodes); // 0x118, 823d62e0
    virtual void PlayAnim(UBOOL bLoop, FLOAT rate, FLOAT startTime) {} // 0xc8
    virtual void StopAnim() {} // 0xcc
    void GetNodes(TArray<UAnimNode*>& nodes);
    void GetNodesByClass(TArray<UAnimNode*>& nodes, UClass* baseClass);
    void GetAnimSeqNodes(TArray<UAnimNodeSequence*>& nodes, FName synchGroup = NAME_None);
    UAnimNode* FindAnimNode(FName nodeName);
    UBOOL IsChildOf(UAnimNode* node);
    UBOOL GetCachedResults(TArray<FBoneAtom>& outAtoms, FBoneAtom& outRootMotionDelta, INT& bOutHasRootMotion);
    void SaveCachedResults(const TArray<FBoneAtom>& newAtoms, const FBoneAtom& newRootMotionDelta, INT bNewHasRootMotion);
    static INT CurrentSearchTag; // 82bfa1bc
    static UBOOL bNodeSearching; // 82bfa1b8
    static constexpr INT ConnectorOffset = 10;
    class USkeletalMeshComponent* SkelComponent;
    TArray<class UAnimNodeBlendBase*> ParentNodes{NoInit};
    FName NodeName{NoInit};
    TArray<FBoneAtom> CachedBoneAtoms{NoInit};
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
    DECLARE_CLASS(UActorComponent, UComponent, UObject, 0x101, "Engine", "Engine")

    virtual void SetParentToWorld(const FMatrix& parentToWorld) {} // 0xcc
    virtual void UpdateTransform() {} // 0xd4
    // attaches to a scene, after a detach when it is in one
    void ConditionalAttach(void* scene, AActor* owner, const FMatrix& parentToWorld); // 823b6840
    void ConditionalDetach(); // 823b6960
    void DetachFromAny(); // 823b6bc8
    UBOOL DetachFromSkeletalMesh(class USkeletalMeshComponent* component); // 823b6b30
    void BeginDestroy() override;
    UBOOL NeedsLoadForClient() const override;
    UBOOL NeedsLoadForServer() const override;
    void PreEditChange(UProperty* property) override;
    void PostEditChange(UProperty* property) override;
    void ConditionalUpdateTransform(const FMatrix& parentToWorld); // 823b68d0
    virtual void BeginPlay() {} // 0xdc
    virtual void Tick(FLOAT deltaTime) {} // 0xe0
    virtual void Attach(); // 0xd0, 823b67f8
    virtual void Detach(); // 0xd8, 823b6da8
    virtual UBOOL IsValidComponent() const; // 0xe4, 823b67c0
    void* Scene;
    class AActor* Owner;
    BITFIELD bAttached : 1;
    BITFIELD bTickInEditor : 1;
    BITFIELD bDirty : 1;
    BITFIELD : 0;
    BYTE TickGroup;

    void execSetComponentRBFixed(FFrame& Stack, RESULT_DECL);
    void execSetTickGroup(FFrame& Stack, RESULT_DECL);
};

class UPrimitiveComponent : public UActorComponent
{
    DECLARE_CLASS(UPrimitiveComponent, UActorComponent, UObject, 0x101, "Engine", "Engine")

    void Attach() override; // 823fdd80
    void UpdateTransform() override; // 823fdee8
    void Detach() override; // 823fe020
    virtual void UpdateBounds(); // 0x118, 823fdb90
    virtual void SetBlockRigidBody(UBOOL bNewBlockRigidBody); // 0x154, 824144d0
    virtual void UpdateRBKinematicData(); // 0x160, 82415f80
    // sets LocalToWorld and what comes from it
    virtual void SetTransformedToWorld(); // 0x164, 823fef98
    UBOOL HasStaticShadowing() const; // 823fd920
    virtual UBOOL LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags); // 0x12c
    virtual void SetRBFixed(UBOOL bFixed); // 0xf4, 824161f8
    virtual void WakeRigidBody(FName boneName = FName()); // 0x150, 824143b0
    void Serialize(FArchive& ar) override;
    void* SceneInfo;
    INT DetachFence;
    FLOAT LocalToWorldDeterminant;
    FMatrix LocalToWorld;
    FMatrix PreviousLocalToWorld;
    FMatrix PendingPreviousLocalToWorld;
    FMatrix WorldToLocal;
    TArray<void*> DecalList{NoInit};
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
    TArray<INT> OctreeNodes{NoInit};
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
    DECLARE_CLASS(ULightComponent, UActorComponent, UObject, 0x101, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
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
    TArray<FName> OtherLevelsToAffect{NoInit};
    FLightingChannelContainer LightingChannels;
    BITFIELD bUseVolumes : 1;
    TArray<class ABrush*> InclusionVolumes{NoInit};
    TArray<class ABrush*> ExclusionVolumes{NoInit};
    TArray<FConvexVolume> InclusionConvexVolumes{NoInit};
    TArray<FConvexVolume> ExclusionConvexVolumes{NoInit};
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
    DECLARE_CLASS(UScene, UObject, UObject, 0x0, "Engine", "Engine")

};

class USurface : public UObject
{
    DECLARE_CLASS(USurface, UObject, UObject, 0x1, "Engine", "Engine")

    virtual FLOAT GetSurfaceWidth() const { return 0.f; } // 0xc8, 825147c0
    virtual FLOAT GetSurfaceHeight() const { return 0.f; } // 0xcc

    void execGetSurfaceHeight(FFrame& Stack, RESULT_DECL);
    void execGetSurfaceWidth(FFrame& Stack, RESULT_DECL);
};

class UTexture : public USurface
{
    DECLARE_CLASS(UTexture, USurface, UObject, 0x1, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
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
    FByteBulkData SourceArt{NoInit};
    BITFIELD bAsyncResourceReleaseHasBeenStarted : 1;
    BITFIELD : 0;
    BYTE CompressionSettings;
    BYTE Filter;
    BYTE LODGroup;
    INT LODBias;
    INT CachedCombinedLODBias;
    FString SourceFilePath{NoInit};
    FString SourceFileTimestamp{NoInit};
    void* Resource;
};

class UTexture2D : public UTexture
{
    DECLARE_CLASS(UTexture2D, UTexture, UObject, 0x0, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 824c8478
    void Serialize(FArchive& ar) override;
    void SerializeMips(FArchive& ar); // 8253f108
    FLOAT GetSurfaceWidth() const override;
    FLOAT GetSurfaceHeight() const override;
    TIndirectArray<FTexture2DMipMap> Mips{NoInit};
    INT SizeX;
    INT SizeY;
    BYTE Format;
    BYTE AddressX;
    BYTE AddressY;
    BITFIELD : 0;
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
    DECLARE_CLASS(USpriteComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    class UTexture2D* Sprite;
    BITFIELD bIsScreenSizeScaled : 1;
    FLOAT ScreenSize;
};

class AInfo : public AActor
{
    DECLARE_CLASS(AInfo, AActor, UObject, 0x1, "Engine", "Engine")

};

class UActorFactory : public UObject
{
    DECLARE_CLASS(UActorFactory, UObject, UObject, 0x5, "Engine", "Editor")

    FString MenuName{NoInit};
    INT MenuPriority;
    class UClass* NewActorClass;
    BITFIELD bPlaceable : 1;
    FString SpecificGameName{NoInit};
};

class UActorFactoryAI : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryAI, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class UClass* ControllerClass;
    class UClass* PawnClass;
    FString PawnName{NoInit};
    BITFIELD bGiveDefaultInventory : 1;
    TArray<class UClass*> InventoryList{NoInit};
    INT TeamIndex;
};

class UActorFactoryAmbientSound : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryAmbientSound, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class USoundCue* AmbientSoundCue;
};

class UActorFactoryAmbientSoundSimple : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryAmbientSoundSimple, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class USoundNodeWave* SoundNodeWave;
};

class UActorFactoryArchetype : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryArchetype, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class AActor* ArchetypeActor;
};

class UActorFactoryCoverLink : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryCoverLink, UActorFactory, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryDecal : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryDecal, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class UMaterialInstance* DecalMaterial;
};

class UActorFactoryDynamicSM : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryDynamicSM, UActorFactory, UObject, 0x5, "Engine", "Editor")

    class UStaticMesh* StaticMesh;
    FVector DrawScale3D;
    BITFIELD bBlockActors : 1;
    BITFIELD bNoEncroachCheck : 1;
    BITFIELD bNotifyRigidBodyCollision : 1;
    BITFIELD bUseHardwarePhysics : 1;
};

class UActorFactoryEmitter : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryEmitter, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class UParticleSystem* ParticleSystem;
    class UClass* GameplayActorClass;
};

class UActorFactoryLight : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryLight, UActorFactory, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryMover : public UActorFactoryDynamicSM
{
    DECLARE_CLASS(UActorFactoryMover, UActorFactoryDynamicSM, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryPathNode : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryPathNode, UActorFactory, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryPhysicsAsset : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryPhysicsAsset, UActorFactory, UObject, 0x4, "Engine", "Editor")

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
    DECLARE_CLASS(UActorFactoryPlayerStart, UActorFactory, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryRigidBody : public UActorFactoryDynamicSM
{
    DECLARE_CLASS(UActorFactoryRigidBody, UActorFactoryDynamicSM, UObject, 0x4, "Engine", "Editor")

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
    DECLARE_CLASS(UActorFactorySkeletalMesh, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class USkeletalMesh* SkeletalMesh;
    class UAnimSet* AnimSet;
    FName AnimSequenceName{NoInit};
    class UClass* GameplayActorClass;
};

class UActorFactoryStaticMesh : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryStaticMesh, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class UStaticMesh* StaticMesh;
    FVector DrawScale3D;
};

class UActorFactoryTrigger : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryTrigger, UActorFactory, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryVehicle : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryVehicle, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class UClass* VehicleClass;
};

class AController : public AActor
{
    DECLARE_CLASS(AController, AActor, UObject, 0x801, "Engine", "Engine")

    virtual UBOOL LocalPlayerController(); // 0x288, 82396238
    virtual void RouteCache_Empty(); // 0x28c, 8239b580
    virtual void RouteCache_AddItem(ANavigationPoint* nav); // 0x290, 8239b5b0
    virtual void RouteCache_RemoveItem(ANavigationPoint* nav); // 0x298, 8239b640
    virtual void EndClimbLadder(); // 0x2a0, 82398b90
    virtual UBOOL CanSee(APawn* other, UBOOL bMaySkipChecks = 0); // 0x2b4, 8239a150
    virtual UBOOL LineOfSightTo(AActor* other, INT useLOSFlag = 0, FVector* location = nullptr); // 0x2b8, 8239a958
    virtual UReachSpec* GetNextRoutePath(ANavigationPoint* navTarget); // 0x2c4, 823999d0
    virtual UBOOL IsLocalPlayerController() { return 0; } // 0x2d4
    virtual UBOOL WantsLedgeCheck(); // 0x2d8, 82396358
    virtual UBOOL StopAtLedge(); // 0x2dc, 82396548
    virtual void PostPollMove() {} // 0x2e0
    virtual AActor* GetViewTarget(); // 0x2e4, 8239a4a0
    virtual void NotifyJumpApex(); // 0x318, 8239bcb8
    // forgets the paths that lead through a level that goes away
    virtual void ClearCrossLevelPaths(ULevel* level); // 0x31c, 82396058
    UBOOL CanSeeByPoints(FVector viewLocation, FVector testLocation, FRotator viewRotation); // 82397178
    APawn* PickTarget(UClass* targetClass, FLOAT& bestAim, FLOAT& bestDist, FVector fireDir, FVector projStart, FLOAT maxRange); // 823973d0
    UBOOL ActorReachable(AActor* actor); // 823981e0
    AActor* FindPath(const FVector& point, AActor* goal, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial); // 823982e0
    AActor* FindPathToIntercept(APawn* target, AActor* routeGoal, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial); // 823983a8
    AActor* SetPath(UBOOL bInitialPath = 1); // 8239b328
    void SetPathLane(FLOAT pathOffset); // 82398c60
    void eventLongFall();
    AController* GetAController() override { return this; } // 82482408
    virtual UBOOL CanHear(const FVector& noiseLocation, FLOAT loudness, AActor* other, FName noiseType); // 0x2ac, 8239aee0
    virtual UBOOL ShouldCheckVisibilityOf(AController* other); // 0x2b0, 8239b220
    virtual void UpdateEnemyInfo(APawn* enemy) {} // 0x2e8
    virtual void AdjustFromWall(FVector hitNormal, AActor* hitActor) {} // 0x2c8
    void ShowSelf(); // 8239b0d8
    AActor* HandleSpecial(AActor* bestPath); // 8239b6a0
    virtual UReachSpec* PrepareForMove(ANavigationPoint* navTarget, UReachSpec* path); // 0x2c0, 82399988
    virtual FVector DesiredDirection(); // 0x2fc, 821a8978
    virtual void JumpOverWall(FVector wallNormal); // 0x2ec, 8239b8a8
    virtual void UpdatePawnRotation(); // 0x2f0, 8239bee8
    virtual FRotator SetRotationRate(FLOAT deltaTime); // 0x2f8, 8239c0b8
    virtual void rePollMoveToward(); // 0x320, 82399a80
    void PostBeginPlay() override; // 8239be20
    void eventNotifyMissedJump();
    void eventMoveUnreachable(FVector AttemptedDest, AActor* AttemptedTarget);
    virtual void SetAdjustLocation(FVector location) {} // 0x2d0, 82482408
    void eventHearNoise(FLOAT Loudness, AActor* NoiseMaker, FName NoiseType);
    virtual UBOOL OverrideReachTest(ANavigationPoint* nav, const FVector& testPosition) { return 0; } // 0x2f4, 82790788
    void PostScriptDestroyed() override; // 0x138, 8239be88
    virtual void PostPhysWalking(FLOAT deltaTime) {} // 0x30c, 82482408
    UBOOL eventNotifyHitWall(FVector HitNormal, AActor* Wall); // 823ca048
    void eventNotifyFallingHitWall(FVector HitNormal, AActor* HitActor); // 823c9e00
    UBOOL eventNotifyLanded(FVector HitNormal, AActor* FloorActor);
    void eventNotifyPostLanded();
    void eventMayFall(); // 823c9ee8
    virtual void PreAirSteering(FLOAT deltaTime) {} // 0x300, 82482408
    virtual void AirSteering(FLOAT deltaTime) {} // 0x304, 82482408
    virtual void PostAirSteering(FLOAT deltaTime) {} // 0x308, 82482408
    virtual void PostPhysSpider(FLOAT deltaTime) {} // 0x310, 82482408
    virtual UBOOL AirControlFromWall(FLOAT deltaTime, const FVector& realAcceleration) { return 0; } // 0x314, 82790788
    void Serialize(FArchive& ar) override;
    virtual UBOOL Tick(FLOAT deltaSeconds, INT tickType); // 0x10c, 823cb2d8
    virtual void RouteCache_InsertItem(ANavigationPoint* nav, INT idx); // 0x294
    virtual void RouteCache_RemoveIndex(INT idx, INT count); // 0x29c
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
    BITFIELD : 0;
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
    TArray<class ANavigationPoint*> RouteCache{NoInit};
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
    TArray<class APortalTeleporter*> VisiblePortals{NoInit};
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
    void execPollMoveTo(FFrame& Stack, RESULT_DECL);
    void execPollMoveToward(FFrame& Stack, RESULT_DECL);
    void execPollFinishRotation(FFrame& Stack, RESULT_DECL);
    void execPollWaitForLanding(FFrame& Stack, RESULT_DECL);
};

class UCylinderComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UCylinderComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    void SetSize(FLOAT newHeight, FLOAT newRadius); // 82400910
    FLOAT CollisionHeight;
    FLOAT CollisionRadius;

    void execSetSize(FFrame& Stack, RESULT_DECL);
};

class APlayerController : public AController
{
    DECLARE_CLASS(APlayerController, AController, UObject, 0x804, "Engine", "Game")

    APlayerController* GetAPlayerController() override { return this; } // 82482408
    UBOOL IsLocalPlayerController() override; // 823962d0
    UBOOL WantsLedgeCheck() override; // 82396510
    // tells the old and the new view target, and the client
    void ChangeViewTarget(AActor* newViewTarget); // 8239a4b8
    INT FindStairRotation(FLOAT deltaTime); // 823979a0
    void eventClientSetViewTarget(AActor* A, FLOAT TransitionTime); // 8239c7f0
    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 82322670
    void PostScriptDestroyed() override; // 0x138, 8239be10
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
    FClientAdjustment PendingAdjustment{NoInit};
    FString ProgressMessage[2]{NoInit, NoInit};
    FColor ProgressColor[2];
    FLOAT ProgressTimeOut;
    FString QuickSaveString{NoInit};
    FString NoPauseMessage{NoInit};
    FString ViewingFrom{NoInit};
    FString OwnCamera{NoInit};
    INT GroundPitch;
    FVector OldFloor;
    class UCheatManager* CheatManager;
    class UClass* CheatClass;
    class UPlayerInput* PlayerInput;
    class UClass* InputClass;
    FVector FailedPathStart;
    class UCylinderComponent* CylinderComponent;
    FString ForceFeedbackManagerClassName{NoInit};
    class UForceFeedbackManager* ForceFeedbackManager;
    TArray<class UInteraction*> Interactions{NoInit};
    TArray<FUniqueNetId> VoiceMuteList{NoInit};
    TArray<FUniqueNetId> GameplayVoiceMuteList{NoInit};
    TArray<FUniqueNetId> VoicePacketFilter{NoInit};
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface VoiceInterface;
    class UUIDataStore_OnlinePlayerData* OnlinePlayerData;
    FLOAT InteractDistance;
    TArray<FInputMatchRequest> InputRequests{NoInit};
    FLOAT LastBroadcastTime;
    FString LastBroadcastString[4]{NoInit, NoInit, NoInit, NoInit};
    TArray<FName> PendingMapChangeLevelNames{NoInit};
    class AReplicationInfo* MyCoverReplicator;
    FScriptDelegate __CanUnpause__Delegate{NoInit};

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
    void execConsoleCommand(FFrame& Stack, RESULT_DECL);
};

class UMusicTrackDataStructures : public UObject
{
    DECLARE_CLASS(UMusicTrackDataStructures, UObject, UObject, 0x0, "Engine", "Engine")

};

class UReachSpec : public UObject
{
    DECLARE_CLASS(UReachSpec, UObject, UObject, 0x0, "Engine", "Engine")

    virtual INT CostFor(APawn* p); // 0xc8, 823b3920
    virtual void PrepareForMove(AController* c); // 0xd0, 823b43d0
    UBOOL IsOnPath(const FVector& testLocation, FLOAT collisionRadius); // 823b5730
    // false when the box reaches into the cylinder of the path
    UBOOL NavigationOverlapCheck(const FBox& box); // 823b53f0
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
    BITFIELD : 0;
    BITFIELD bAddToNavigationOctree : 1;
    BITFIELD bCanCutCorners : 1;
    BITFIELD bSkipPrune : 1;
    FName ForcedPathSizeName{NoInit};
    class AActor* BlockedBy;

    void execAdjustedCostFor(FFrame& Stack, RESULT_DECL);
    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UAdvancedReachSpec : public UReachSpec
{
    DECLARE_CLASS(UAdvancedReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class AAIController : public AController
{
    DECLARE_CLASS(AAIController, AController, UObject, 0x0, "Engine", "Engine")

    void AdjustFromWall(FVector hitNormal, AActor* hitActor) override; // 8239bd08
    void SetAdjustLocation(FVector location) override; // 8239bdd8
    FVector DesiredDirection() override; // 0x2fc, 8239c328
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
    DECLARE_CLASS(AKeypoint, AActor, UObject, 0x1, "Engine", "Engine")

};

class UAudioComponent : public UActorComponent
{
    DECLARE_CLASS(UAudioComponent, UActorComponent, UObject, 0x100, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    class USoundCue* SoundCue;
    class USoundNode* CueFirstNode;
    TArray<FAudioComponentParam> InstanceParameters{NoInit};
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
    TArray<struct FWaveInstance*> WaveInstances{NoInit};
    TArray<BYTE> SoundNodeData{NoInit};
    TMap<class USoundNode*, DWORD> SoundNodeOffsetMap{NoInit};
    TMap<class USoundNode*, struct FWaveInstance*> SoundNodeWaveMap{NoInit};
    TMap<class USoundNode*, struct FWaveInstance*> SoundNodeResetWaveMap{NoInit};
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
    FScriptDelegate __OnAudioFinished__Delegate{NoInit};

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
    DECLARE_CLASS(AAmbientSound, AKeypoint, UObject, 0x0, "Engine", "Engine")

    BITFIELD bAutoPlay : 1;
    BITFIELD bIsPlaying : 1;
    class UAudioComponent* AudioComponent;
};

class UDrawSphereComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDrawSphereComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    FColor SphereColor;
    class UMaterial* SphereMaterial;
    FLOAT SphereRadius;
    INT SphereSides;
    BITFIELD bDrawWireSphere : 1;
    BITFIELD bDrawLitSphere : 1;
};

class UDrawSoundRadiusComponent : public UDrawSphereComponent
{
    DECLARE_CLASS(UDrawSoundRadiusComponent, UDrawSphereComponent, UObject, 0x100, "Engine", "Engine")

};

class USoundCue : public UObject
{
    DECLARE_CLASS(USoundCue, UObject, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    FName SoundGroup{NoInit};
    class USoundNode* FirstNode;
    TMap<class USoundNode*, FSoundNodeEditorData> EditorData{NoInit};
    FLOAT MaxAudibleDistance;
    FLOAT VolumeMultiplier;
    FLOAT PitchMultiplier;
    class UFaceFXAnimSet* FaceFXAnimSetRef;
    FString FaceFXGroupName{NoInit};
    FString FaceFXAnimName{NoInit};
    INT MaxConcurrentPlayCount;
    INT CurrentPlayCount;

    void execGetCueDuration(FFrame& Stack, RESULT_DECL);
};

class USoundNode : public UObject
{
    DECLARE_CLASS(USoundNode, UObject, UObject, 0x1, "Engine", "Engine")

    INT NodeUpdateHint;
    TArray<class USoundNode*> ChildNodes{NoInit};
};

class UDistributionFloatUniform : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatUniform, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FLOAT Min;
    FLOAT Max;
};

class USoundNodeAttenuation : public USoundNode
{
    DECLARE_CLASS(USoundNodeAttenuation, USoundNode, UObject, 0x0, "Engine", "Engine")

    BYTE DistanceModel;
    FRawDistributionFloat MinRadius{NoInit};
    FRawDistributionFloat MaxRadius{NoInit};
    BITFIELD bSpatialize : 1;
    BITFIELD bAttenuate : 1;
};

class USoundNodeAmbient : public USoundNode
{
    DECLARE_CLASS(USoundNodeAmbient, USoundNode, UObject, 0x0, "Engine", "Engine")

    BYTE DistanceModel;
    FRawDistributionFloat MinRadius{NoInit};
    FRawDistributionFloat MaxRadius{NoInit};
    BITFIELD bSpatialize : 1;
    BITFIELD bAttenuate : 1;
    class USoundNodeWave* Wave;
    FRawDistributionFloat VolumeModulation{NoInit};
    FRawDistributionFloat PitchModulation{NoInit};
};

class AAmbientSoundSimple : public AAmbientSound
{
    DECLARE_CLASS(AAmbientSoundSimple, AAmbientSound, UObject, 0x0, "Engine", "Engine")

    class USoundNodeAmbient* AmbientProperties;
    class USoundCue* SoundCueInstance;
    class USoundNodeAmbient* SoundNodeInstance;
};

class USoundNodeAmbientNonLoop : public USoundNodeAmbient
{
    DECLARE_CLASS(USoundNodeAmbientNonLoop, USoundNodeAmbient, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat DelayTime{NoInit};
    TArray<FAmbientSoundSlot> SoundSlots{NoInit};
};

class AAmbientSoundNonLoop : public AAmbientSoundSimple
{
    DECLARE_CLASS(AAmbientSoundNonLoop, AAmbientSoundSimple, UObject, 0x0, "Engine", "Engine")

};

class UAnimSequence : public UObject
{
    DECLARE_CLASS(UAnimSequence, UObject, UObject, 0x0, "Engine", "Engine")

    void GetBoneAtom(FBoneAtom& outAtom, INT trackIndex, UBOOL bLooping, UBOOL bUseRawData, FLOAT time) const;
    void Serialize(FArchive& ar) override;
    virtual void PreSave(); // 0x14, 823e4590
    void PostLoad() override;
    void PostEditChange(UProperty* property) override;
    virtual void StripData(); // 0x78, 823e4418
    virtual INT GetResourceSize(); // 0x90, 823e2390
    FName SequenceName{NoInit};
    TArray<FAnimNotifyEvent> Notifies{NoInit};
    FLOAT SequenceLength;
    INT NumFrames;
    FLOAT RateScale;
    TArray<FRawAnimSequenceTrack> RawAnimData{NoInit};
    TArray<FTranslationTrack> TranslationData{NoInit};
    TArray<FRotationTrack> RotationData{NoInit};
    class UAnimationCompressionAlgorithm* CompressionScheme;
    BYTE TranslationCompressionFormat;
    BYTE RotationCompressionFormat;
    TArray<BYTE> CompressedByteStream{NoInit};
    TArray<INT> CompressedTrackOffsets{NoInit};
};

class UAnimationCompressionAlgorithm : public UObject
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm, UObject, UObject, 0x1, "Engine", "Engine")

    FString Description{NoInit};
    BITFIELD bNeedsSkeleton : 1;
    BITFIELD : 0;
    BYTE TranslationCompressionFormat;
    BYTE RotationCompressionFormat;
};

class UAnimationCompressionAlgorithm_BitwiseCompressOnly : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_BitwiseCompressOnly, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

};

class UAnimationCompressionAlgorithm_RemoveEverySecondKey : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_RemoveEverySecondKey, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

    INT MinKeys;
    BITFIELD bStartAtSecondKey : 1;
};

class UAnimationCompressionAlgorithm_RemoveTrivialKeys : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_RemoveTrivialKeys, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxPosDiff;
    FLOAT MaxAngleDiff;
};

class UAnimationCompressionAlgorithm_RevertToRaw : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_RevertToRaw, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

};

class UAnimNodeBlendBase : public UAnimNode
{
    DECLARE_CLASS(UAnimNodeBlendBase, UAnimNode, UObject, 0x1, "Engine", "Engine")

    void PlayAnim(UBOOL bLoop, FLOAT rate, FLOAT startTime) override;
    void StopAnim() override;
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void AnimSetsUpdated() override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void BuildTickArray(TArray<UAnimNode*>& outTickArray) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    FIntPoint GetConnectionLocation(INT connType, INT connIndex) override;
    void GetNodesInternal(TArray<UAnimNode*>& nodes) override;
    virtual void SetChildTotalWeight(INT childIndex, FLOAT totalWeight); // 0x11c, 823d6a88
    virtual void OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime); // 0x120, 823d7d68
    virtual void OnAddChild(INT childIndex); // 0x124, 823d8020
    virtual void OnRemoveChild(INT childIndex); // 0x128, 823d8020
    virtual void RenameChildConnectors(); // 0x12c, 823d7ec0
    // the pose of a child with the left and right bones swapped
    void GetMirroredBoneAtoms(TArray<FBoneAtom>& atoms, INT childIndex, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion);
    TArray<FAnimBlendChild> Children{NoInit};
    BITFIELD bFixNumChildren : 1;

    void execStopAnim(FFrame& Stack, RESULT_DECL);
    void execPlayAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeAimOffset : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeAimOffset, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    void PostEditChange(UProperty* property) override;
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    INT GetNumSliders() const override { return 1; }
    INT GetSliderType(INT sliderIndex) const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    virtual void SetActiveProfileByName(FName profileName); // 0x130, 823df598
    virtual void SetActiveProfileByIndex(INT profileIndex); // 0x134, 823df620
    virtual FVector2D GetAim() { return Aim; } // 0x138, 823d55a0
    virtual void PostAimProcessing(FVector2D& aim) {} // 0x13c
    FAimOffsetProfile* GetCurrentProfile();
    FAimTransform* GetAimTransform(INT componentIndex, INT aimDir);
    FRotator* GetBoneAimRotation(INT componentIndex, INT aimDir);
    FQuat* GetBoneAimQuaternion(INT componentIndex, INT aimDir);
    FVector* GetBoneAimTranslation(INT componentIndex, INT aimDir);
    void ConvertAimRotation(INT componentIndex, INT aimDir);
    void UpdateListOfRequiredBones();
    void BakeOffsetsFromAnimations();
    void ExtractOffsets(const TArray<FBoneAtom>& refAtoms, const TArray<FBoneAtom>& atoms, INT aimDir);
    INT GetComponentIdxFromBoneIdx(INT boneIndex);
    UBOOL ExtractAnimationData(UAnimNodeSequence* sequence, TArray<FBoneAtom>& atoms);
    FVector2D Aim;
    FVector2D AngleOffset;
    BITFIELD bForceAimDir : 1;
    BITFIELD bBakeFromAnimations : 1;
    BITFIELD : 0;
    BYTE ForcedAimDir;
    TArray<BYTE> RequiredBones{NoInit};
    TArray<FMatrix> BoneTM{NoInit};
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    TArray<FAimComponent> AimComponents{NoInit};
    FName AnimName_LU{NoInit};
    FName AnimName_LC{NoInit};
    FName AnimName_LD{NoInit};
    FName AnimName_CU{NoInit};
    FName AnimName_CC{NoInit};
    FName AnimName_CD{NoInit};
    FName AnimName_RU{NoInit};
    FName AnimName_RC{NoInit};
    FName AnimName_RD{NoInit};
    TArray<FAimOffsetProfile> Profiles{NoInit};
    INT CurrentProfileIndex;

    void execSetActiveProfileByIndex(FFrame& Stack, RESULT_DECL);
    void execSetActiveProfileByName(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlend : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeBlend, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    void SetBlendTarget(FLOAT blendTarget, FLOAT blendTime);
    FLOAT Child2Weight;
    FLOAT Child2WeightTarget;
    FLOAT BlendTimeToGo;

    void execSetBlendTarget(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlendByAim : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeBlendByAim, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 1; }
    INT GetSliderType(INT sliderIndex) const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    virtual FVector2D GetAim() { return Aim; } // 0x130, 823d55a0
    void UpdateAim();
    FVector2D Aim;
    FVector2D HorizontalRange;
    FVector2D VerticalRange;
    FVector2D AngleOffset;
    FVector2D PreviousAim;
    BITFIELD bInitialized : 1;
    FName AnimName_LU{NoInit};
    FName AnimName_LC{NoInit};
    FName AnimName_LD{NoInit};
    FName AnimName_CU{NoInit};
    FName AnimName_CC{NoInit};
    FName AnimName_CD{NoInit};
    FName AnimName_RU{NoInit};
    FName AnimName_RC{NoInit};
    FName AnimName_RD{NoInit};
    class UAnimNodeSequence* SeqNode1;
    class UAnimNodeSequence* SeqNode2;
    class UAnimNodeSequence* SeqNode3;
    class UAnimNodeSequence* SeqNode4;
};

class UAnimNodeBlendList : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeBlendList, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnAddChild(INT childIndex) override;
    void OnRemoveChild(INT childIndex) override;
    virtual void SetActiveChild(INT childIndex, FLOAT blendTime); // 0x130, 823da3c8
    void InitTargetWeight();
    TArray<FLOAT> TargetWeight{NoInit};
    FLOAT BlendTimeToGo;
    INT ActiveChildIndex;
    BITFIELD bPlayActiveChild : 1;

    void execSetActiveChild(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlendByBase : public UAnimNodeBlendList
{
    DECLARE_CLASS(UAnimNodeBlendByBase, UAnimNodeBlendList, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    BYTE Type;
    FName ActorTag{NoInit};
    class UClass* ActorClass;
};

class UAnimNodeBlendByPhysics : public UAnimNodeBlendList
{
    DECLARE_CLASS(UAnimNodeBlendByPhysics, UAnimNodeBlendList, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
};

class UAnimNodeBlendByPosture : public UAnimNodeBlendList
{
    DECLARE_CLASS(UAnimNodeBlendByPosture, UAnimNodeBlendList, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
};

class UAnimNodeBlendBySpeed : public UAnimNodeBlendList
{
    DECLARE_CLASS(UAnimNodeBlendBySpeed, UAnimNodeBlendList, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void OnBecomeRelevant() override;
    virtual FLOAT CalcSpeed(); // 0x134, 823da880
    FLOAT Speed;
    INT LastChannel;
    FLOAT BlendUpTime;
    FLOAT BlendDownTime;
    FLOAT BlendDownPerc;
    TArray<FLOAT> Constraints{NoInit};
    BITFIELD bUseAcceleration : 1;
};

class UAnimNodeBlendDirectional : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeBlendDirectional, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    FLOAT DirDegreesPerSecond;
    FLOAT DirAngle;
};

class UAnimNodeBlendMultiBone : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeBlendMultiBone, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    void PostEditChange(UProperty* property) override;
    void SetChildTotalWeight(INT childIndex, FLOAT totalWeight) override;
    virtual void SetTargetStartBone(INT targetIndex, FName startBoneName, FLOAT perBoneIncrease = 1.f); // 0x130, 823dbe10
    TArray<FChildBoneBlendInfo> BlendTargetList{NoInit};
    TArray<BYTE> SourceRequiredBones{NoInit};

    void execSetTargetStartBone(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeBlendPerBone : public UAnimNodeBlend
{
    DECLARE_CLASS(UAnimNodeBlendPerBone, UAnimNodeBlend, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    void PostEditChange(UProperty* property) override;
    void SetChildTotalWeight(INT childIndex, FLOAT totalWeight) override;
    void BuildWeightList();
    BITFIELD bForceLocalSpaceBlend : 1;
    TArray<FName> BranchStartBoneName{NoInit};
    TArray<FLOAT> Child2PerBoneWeight{NoInit};
    TArray<BYTE> LocalToCompReqBones{NoInit};
    TArray<FMatrix> Child1CompSpace{NoInit};
    TArray<FMatrix> Child2CompSpace{NoInit};
    TArray<FMatrix> ResultCompSpace{NoInit};
};

class UAnimNodeCrossfader : public UAnimNodeBlend
{
    DECLARE_CLASS(UAnimNodeCrossfader, UAnimNodeBlend, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    // the child that is shown or blended to
    UAnimNodeSequence* GetActiveChild();
    FName DefaultAnimSeqName{NoInit};
    BITFIELD bDontBlendOutOneShot : 1;
    FLOAT PendingBlendOutTimeOneShot;

    void execGetActiveChild(FFrame& Stack, RESULT_DECL);
    void execGetAnimName(FFrame& Stack, RESULT_DECL);
    void execBlendToLoopingAnim(FFrame& Stack, RESULT_DECL);
    void execPlayOneShotAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeMirror : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeMirror, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    BITFIELD bEnableMirroring : 1;
};

class UAnimNodePlayCustomAnim : public UAnimNodeBlend
{
    DECLARE_CLASS(UAnimNodePlayCustomAnim, UAnimNodeBlend, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    INT GetNumSliders() const override { return 0; }
    FLOAT PlayCustomAnim(FName animName, FLOAT rate, FLOAT blendInTime, FLOAT blendOutTime, UBOOL bLoop, UBOOL bOverride);
    BITFIELD bIsPlayingCustomAnim : 1;
    FLOAT CustomPendingBlendOutTime;

    void execStopCustomAnim(FFrame& Stack, RESULT_DECL);
    void execPlayCustomAnimByDuration(FFrame& Stack, RESULT_DECL);
    void execPlayCustomAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeSequence : public UAnimNode
{
    DECLARE_CLASS(UAnimNodeSequence, UAnimNode, UObject, 0x0, "Engine", "Engine")

    void PlayAnim(UBOOL bLoop, FLOAT rate, FLOAT startTime) override;
    void StopAnim() override;
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void AnimSetsUpdated() override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    void SetAnim(FName sequence) override;
    void SetPosition(FLOAT newTime, UBOOL bFireNotifies) override;
    INT GetNumSliders() const override { return 1; }
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override;
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override;
    FString GetSliderDrawValue(INT sliderIndex) override;
    virtual FLOAT GetNormalizedPosition(); // 0x11c, 823d2160
    virtual FLOAT GetGlobalPlayRate(); // 0x120, 823d21a8
    virtual FLOAT GetAnimPlaybackLength(); // 0x124, 823d21c8
    virtual FLOAT GetTimeLeft(); // 0x128, 823d2238
    virtual void OnAnimEnd(FLOAT playedTime, FLOAT excessTime); // 0x12c, 823d0a18
    void AdvanceBy(FLOAT moveDelta, FLOAT deltaSeconds, UBOOL bFireNotifies);
    void IssueNotifies(FLOAT deltaTime);
    void GetAnimationPose(UAnimSequence* sequence, INT& linkupIndex, TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion);
    // takes the movement of the root out of its atom, as the options per axis say
    void ExtractRootMotion(UAnimSequence* sequence, const INT& trackIndex, FBoneAtom& rootAtom, FBoneAtom& rootMotionDelta, INT& bHasRootMotion);
    FName AnimSeqName{NoInit};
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
    FName SynchGroupName{NoInit};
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
    void execStopAnim(FFrame& Stack, RESULT_DECL);
    void execPlayAnim(FFrame& Stack, RESULT_DECL);
};

class UAnimNodeRandom : public UAnimNodeBlendList
{
    DECLARE_CLASS(UAnimNodeRandom, UAnimNodeBlendList, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime) override;
    virtual void PlayPendingAnimation(UAnimNodeSequence* finishedChild); // 0x134, 823e07b8
    TArray<FRandomAnimInfo> RandomInfo{NoInit};
};

class UAnimNodeScalePlayRate : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeScalePlayRate, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    virtual FLOAT GetScaleValue(); // 0x130, 823d4aa0
    FLOAT ScaleByValue;
};

class UAnimNodeScaleRateBySpeed : public UAnimNodeScalePlayRate
{
    DECLARE_CLASS(UAnimNodeScaleRateBySpeed, UAnimNodeScalePlayRate, UObject, 0x0, "Engine", "Engine")

    FLOAT GetScaleValue() override;
    FLOAT BaseSpeed;
};

class UAnimNodeSequenceBlendBase : public UAnimNodeSequence
{
    DECLARE_CLASS(UAnimNodeSequenceBlendBase, UAnimNodeSequence, UObject, 0x1, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void AnimSetsUpdated() override;
    void GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion) override;
    void CheckAnimsUpToDate();
    TArray<FAnimBlendInfo> Anims{NoInit};
};

class UAnimNodeSlot : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeSlot, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void RenameChildConnectors() override;
    virtual void MAT_SetAnimPosition(INT channelIndex, FName sequence, FLOAT position, UBOOL bFireNotifies); // 0x130, 823e11c8
    virtual void MAT_SetAnimWeights(const FAnimSlotInfo& slotInfo); // 0x134, 823e1278
};

class UAnimNodeSynch : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimNodeSynch, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void TickAnim(FLOAT deltaSeconds, FLOAT totalWeight) override;
    void AddNodeToGroup(UAnimNodeSequence* node, FName groupName);
    void RemoveNodeFromGroup(UAnimNodeSequence* node, FName groupName);
    void ForceRelativePosition(FName groupName, FLOAT relativePosition);
    FLOAT GetRelativePosition(FName groupName);
    UAnimNodeSequence* GetMasterNodeOfGroup(FName groupName);
    void RepopulateGroups();
    void UpdateMasterNodeForGroup(FSynchGroup& group);
    TArray<FSynchGroup> Groups{NoInit};

    void execSetGroupRateScale(FFrame& Stack, RESULT_DECL);
    void execGetRelativePosition(FFrame& Stack, RESULT_DECL);
    void execForceRelativePosition(FFrame& Stack, RESULT_DECL);
    void execGetMasterNodeOfGroup(FFrame& Stack, RESULT_DECL);
    void execRemoveNodeFromGroup(FFrame& Stack, RESULT_DECL);
    void execAddNodeToGroup(FFrame& Stack, RESULT_DECL);
};

class UAnimNotify : public UObject
{
    DECLARE_CLASS(UAnimNotify, UObject, UObject, 0x1, "Engine", "Engine")

    virtual void Notify(UAnimNodeSequence* nodeSequence) {} // 0xc8
};

class UAnimNotify_Footstep : public UAnimNotify
{
    DECLARE_CLASS(UAnimNotify_Footstep, UAnimNotify, UObject, 0x0, "Engine", "Engine")

    void Notify(UAnimNodeSequence* nodeSequence) override;
    INT FootDown;
};

class UAnimNotify_Scripted : public UAnimNotify
{
    DECLARE_CLASS(UAnimNotify_Scripted, UAnimNotify, UObject, 0x1, "Engine", "Engine")

    void Notify(UAnimNodeSequence* nodeSequence) override;
    void eventNotify(AActor* Owner, UAnimNodeSequence* AnimSeqInstigator);
};

class UAnimNotify_Script : public UAnimNotify
{
    DECLARE_CLASS(UAnimNotify_Script, UAnimNotify, UObject, 0x0, "Engine", "Engine")

    void Notify(UAnimNodeSequence* nodeSequence) override;
    FName NotifyName{NoInit};
};

class UAnimNotify_Sound : public UAnimNotify
{
    DECLARE_CLASS(UAnimNotify_Sound, UAnimNotify, UObject, 0x0, "Engine", "Engine")

    void Notify(UAnimNodeSequence* nodeSequence) override;
    class USoundCue* SoundCue;
    BITFIELD bFollowActor : 1;
    FName BoneName{NoInit};
};

class UAnimSet : public UObject
{
    DECLARE_CLASS(UAnimSet, UObject, UObject, 0x0, "Engine", "Engine")

    // the index of the bone to track table for the mesh. makes it when there is none.
    INT GetMeshLinkupIndex(USkeletalMesh* mesh);
    void PostLoad() override;
    virtual INT GetResourceSize(); // 0x90, 823e5ae0
    UAnimSequence* FindAnimSequence(FName sequenceName);
    BITFIELD bAnimRotationOnly : 1;
    TArray<FName> TrackBoneNames{NoInit};
    TArray<class UAnimSequence*> Sequences{NoInit};
    TArray<FAnimSetMeshLinkup> LinkupCache{NoInit};
    TArray<FName> UseTranslationBoneNames{NoInit};
    FName PreviewSkelMeshName{NoInit};
};

class UAnimTree : public UAnimNodeBlendBase
{
    DECLARE_CLASS(UAnimTree, UAnimNodeBlendBase, UObject, 0x0, "Engine", "Engine")

    void InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent) override;
    void PostEditChange(UProperty* property) override;
    void GetSkelControls(TArray<class USkelControlBase*>& controls);
    void GetMorphNodes(TArray<class UMorphNodeBase*>& nodes);
    void InitTreeMorphNodes(USkeletalMeshComponent* component);
    class USkelControlBase* FindSkelControl(FName controlName);
    class UMorphNodeBase* FindMorphNode(FName nodeName);
    // a new tree with copies of all nodes and controls
    UAnimTree* CopyAnimTree(UObject* outer);
    TArray<class UMorphNodeBase*> RootMorphNodes{NoInit};
    TArray<FSkelControlListHead> SkelControlLists{NoInit};
    INT MorphConnDrawY;
    BITFIELD bBeingEdited : 1;
    FLOAT PreviewPlayRate;
    class USkeletalMesh* PreviewSkelMesh;
    class USkeletalMesh* SocketSkelMesh;
    class UStaticMesh* SocketStaticMesh;
    FName SocketName{NoInit};
    TArray<FName> PrioritizedSkelBranches{NoInit};
    TArray<BYTE> PriorityList{NoInit};
    TArray<class UAnimSet*> PreviewAnimSets{NoInit};
    TArray<class UMorphTargetSet*> PreviewMorphSets{NoInit};
    FVector PreviewCamPos;
    FRotator PreviewCamRot;
    FVector PreviewFloorPos;
    INT PreviewFloorYaw;

    void execFindMorphNode(FFrame& Stack, RESULT_DECL);
    void execFindSkelControl(FFrame& Stack, RESULT_DECL);
};

class UArrowComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UArrowComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    FColor ArrowColor;
    FLOAT ArrowSize;
};

class UAudioDevice : public USubsystem
{
    DECLARE_CLASS(UAudioDevice, USubsystem, UObject, 0x10c, "Engine", "Engine")

    INT MaxChannels;
    TArray<class UAudioComponent*> AudioComponents{NoInit};
    TArray<void*> Sources{NoInit};
    TArray<void*> FreeSources{NoInit};
    FDynamicMap_Mirror WaveInstanceSourceMap{NoInit};
    INT bLastRealtime;
    INT bRestartFlushedSounds;
    TArray<FListenerStruct> Listeners{NoInit};
    QWORD CurrentTick;
    FMap_Mirror NameToSoundGroupMap;
    FMap_Mirror NameToPropagatedSoundGroupPropertiesMap;
    TArray<FSoundGroup> SoundGroups{NoInit};
    FReverbSettings CurrentReverbSettings;
    FReverbSettings PreviousReverbSettings;
};

class ABrush : public AActor
{
    DECLARE_CLASS(ABrush, AActor, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    BYTE CsgOper;
    FColor BrushColor;
    INT PolyFlags;
    BITFIELD bColored : 1;
    class UModel* Brush;
    class UBrushComponent* BrushComponent;
    TArray<FGeomSelection> SavedSelections{NoInit};
};

class AVolume : public ABrush
{
    DECLARE_CLASS(AVolume, ABrush, UObject, 0x800, "Engine", "Engine")

    UBOOL Encompasses(FVector point); // 823c6730
    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 82323068
    void SetVolumes(const TArray<AActor*>& volumes) override {} // 0x170, 82482408
    class AActor* AssociatedActor;
    INT LocationPriority;
    FString LocationName{NoInit};
    BITFIELD bForcePawnWalk : 1;
    BITFIELD bProcessAllActors : 1;

    void execEncompasses(FFrame& Stack, RESULT_DECL);
};

class AReverbVolume : public AVolume
{
    DECLARE_CLASS(AReverbVolume, AVolume, UObject, 0x0, "Engine", "Engine")

    FLOAT Priority;
    FReverbSettings Settings;
    class AReverbVolume* NextLowerPriorityVolume;
};

class UPathRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UPathRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

};

class ANavigationPoint : public AActor
{
    DECLARE_CLASS(ANavigationPoint, AActor, UObject, 0x0, "Engine", "Engine")

    UReachSpec* GetReachSpecTo(ANavigationPoint* nav); // 823a3e88
    UBOOL eventSuggestMovePreparation(APawn* Other); // 8239c858
    void GetBoundingCylinder(FLOAT& collisionRadius, FLOAT& collisionHeight) override; // 0xd4, 823a3658
    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823ada68
    FVector GetDestination(AController* c) override; // 0xd8, 823ad800
    void PostScriptDestroyed() override; // 0x138, 823a34f8
    void RemoveFromNavigationOctree(); // 823a3218
    void SetVolumes(const TArray<AActor*>& volumes) override; // 0x170, 823a3688
    void Serialize(FArchive& ar) override;
    virtual UBOOL IsUsableAnchorFor(APawn* pawn); // 0x2c0, 823adea8
    void ClearForPathFinding(); // 823a5570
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
    TArray<class UReachSpec*> PathList{NoInit};
    TArray<FNavReference> EditorProscribedPaths{NoInit};
    TArray<FNavReference> EditorForcedPaths{NoInit};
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
    DECLARE_CLASS(ALadder, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823ad790
    class ALadderVolume* MyLadder;
    class ALadder* LadderList;
};

class AAutoLadder : public ALadder
{
    DECLARE_CLASS(AAutoLadder, ALadder, UObject, 0x0, "Engine", "Engine")

};

class UKMeshProps : public UObject
{
    DECLARE_CLASS(UKMeshProps, UObject, UObject, 0x100, "Engine", "Engine")

    FVector COMNudge;
    FKAggregateGeom AggGeom{NoInit};
};

class UBrushComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UBrushComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    class UModel* Brush;
    FKAggregateGeom BrushAggGeom{NoInit};
    void* BrushPhysDesc;
    FKCachedConvexData_Mirror CachedPhysBrushData{NoInit};
    INT CachedPhysBrushDataVersion;
};

class ABlockingVolume : public AVolume
{
    DECLARE_CLASS(ABlockingVolume, AVolume, UObject, 0x0, "Engine", "Engine")

    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 823225d8
    BITFIELD bClampFluid : 1;
};

class UPostProcessEffect : public UObject
{
    DECLARE_CLASS(UPostProcessEffect, UObject, UObject, 0x0, "Engine", "Engine")

    BITFIELD bShowInEditor : 1;
    BITFIELD bShowInGame : 1;
    BITFIELD bUseWorldSettings : 1;
    FName EffectName{NoInit};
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
    DECLARE_CLASS(UBloomEffect, UPostProcessEffect, UObject, 0x0, "Engine", "Engine")

};

class UBookMark : public UObject
{
    DECLARE_CLASS(UBookMark, UObject, UObject, 0x0, "Engine", "Engine")

    FVector Location;
    FRotator Rotation;
};

class UDOFEffect : public UPostProcessEffect
{
    DECLARE_CLASS(UDOFEffect, UPostProcessEffect, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(APostProcessVolume, AVolume, UObject, 0x0, "Engine", "Engine")

    FLOAT Priority;
    FPostProcessSettings Settings;
    class APostProcessVolume* NextLowerPriorityVolume;
};

class ACamera : public AActor
{
    DECLARE_CLASS(ACamera, AActor, UObject, 0x0, "Engine", "Engine")

    UBOOL IgnoresPlayersOnly() override; // 0x15c, 82421a38
    class APlayerController* PCOwner;
    FName CameraStyle{NoInit};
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
    TArray<class AActor*> HiddenActors{NoInit};
    FTCameraCache CameraCache;
    FTViewTarget ViewTarget;
    FTViewTarget PendingViewTarget;
    FLOAT BlendTimeToGo;
    FLOAT BlendLength;
    TArray<class UCameraModifier*> ModifierList{NoInit};
    FLOAT FreeCamDistance;
    FVector FreeCamOffset;

    void execSetViewTarget(FFrame& Stack, RESULT_DECL);
    void execCheckViewTarget(FFrame& Stack, RESULT_DECL);
};

class UMeshComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UMeshComponent, UPrimitiveComponent, UObject, 0x101, "Engine", "Engine")

    virtual class UMaterialInstance* GetElementMaterial(INT index) const; // 0x1a4, 823ff9c0
    virtual INT GetNumElements() const { return 0; } // 0x1a8
    TArray<class UMaterialInstance*> Materials{NoInit};

    void execSetMaterial(FFrame& Stack, RESULT_DECL);
    void execGetMaterial(FFrame& Stack, RESULT_DECL);
};

class UStaticMeshComponent : public UMeshComponent
{
    DECLARE_CLASS(UStaticMeshComponent, UMeshComponent, UObject, 0x100, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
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
    TArray<FGuid> IrrelevantLights{NoInit};
    TArray<FStaticMeshComponentLODInfo> LODData{NoInit};

    void execSetStaticMesh(FFrame& Stack, RESULT_DECL);
};

class UDrawFrustumComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDrawFrustumComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    FColor FrustumColor;
    FLOAT FrustumAngle;
    FLOAT FrustumAspectRatio;
    FLOAT FrustumStartDist;
    FLOAT FrustumEndDist;
    class UTexture* Texture;
};

class ACameraActor : public AActor
{
    DECLARE_CLASS(ACameraActor, AActor, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(UCameraConeComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

};

class UCameraMode : public UObject
{
    DECLARE_CLASS(UCameraMode, UObject, UObject, 0x0, "Engine", "Engine")

};

class UCameraModifier : public UObject
{
    DECLARE_CLASS(UCameraModifier, UObject, UObject, 0x0, "Engine", "Engine")

    BITFIELD bDisabled : 1;
    BITFIELD bPendingDisable : 1;
    BITFIELD bDebug : 1;
    class ACamera* CameraOwner;
};

class UFont : public UObject
{
    DECLARE_CLASS(UFont, UObject, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<FFontCharacter> Characters{NoInit};
    TArray<class UTexture2D*> Textures{NoInit};
    TMap<WORD, WORD> CharRemap{NoInit};
    INT IsRemapped;
    INT Kerning;

    void execGetScalingFactor(FFrame& Stack, RESULT_DECL);
    void execGetResolutionPageIndex(FFrame& Stack, RESULT_DECL);
};

class UCanvas : public UObject
{
    DECLARE_CLASS(UCanvas, UObject, UObject, 0x108, "Engine", "Engine")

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
    DECLARE_CLASS(ACarriedObject, AActor, UObject, 0x1, "Engine", "Engine")

    class ANavigationPoint* LastAnchor;
    FLOAT LastValidAnchorTime;
};

class UCeilingReachSpec : public UReachSpec
{
    DECLARE_CLASS(UCeilingReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")


    void execAdjustedCostFor(FFrame& Stack, RESULT_DECL);
    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UCheatManager : public UObject
{
    DECLARE_CLASS(UCheatManager, UObject, APlayerController, 0x0, "Engine", "Engine")

};

class AClipMarker : public AKeypoint
{
    DECLARE_CLASS(AClipMarker, AKeypoint, UObject, 0x0, "Engine", "Engine")

};

class UCodecMovie : public UObject
{
    DECLARE_CLASS(UCodecMovie, UObject, UObject, 0x1, "Engine", "Engine")

    FLOAT PlaybackDuration;
};

class UCodecMovieFallback : public UCodecMovie
{
    DECLARE_CLASS(UCodecMovieFallback, UCodecMovie, UObject, 0x0, "Engine", "Engine")

    FLOAT CurrentTime;
};

class UUIRoot : public UObject
{
    DECLARE_CLASS(UUIRoot, UObject, UObject, 0x1, "Engine", "Engine")

};

class UInteraction : public UUIRoot
{
    DECLARE_CLASS(UInteraction, UUIRoot, UObject, 0x8, "Engine", "Engine")

    FScriptDelegate __OnInitialize__Delegate{NoInit};

    void execInputChar(FFrame& Stack, RESULT_DECL);
    void execInputAxis(FFrame& Stack, RESULT_DECL);
    void execInputKey(FFrame& Stack, RESULT_DECL);
    void execInit(FFrame& Stack, RESULT_DECL);
};

class UConsole : public UInteraction
{
    DECLARE_CLASS(UConsole, UInteraction, UGameViewportClient, 0xc, "Engine", "Input")

    class ULocalPlayer* ConsoleTargetPlayer;
    class UUIScene* LargeConsoleScene;
    class UUIScene* MiniConsoleScene;
    class UUILabel* ConsoleBufferText;
    class UConsoleEntry* MiniConsoleInput;
    class UConsoleEntry* LargeConsoleInput;
    class UTexture2D* DefaultTexture_Black;
    class UTexture2D* DefaultTexture_White;
    FName ConsoleKey{NoInit};
    FName TypeKey{NoInit};
    INT MaxScrollbackSize;
    TArray<FString> Scrollback{NoInit};
    INT SBHead;
    INT SBPos;
    INT HistoryTop;
    INT HistoryBot;
    INT HistoryCur;
    FString History[16]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
    FString TypedStr{NoInit};
    INT TypedStrPos;
    BITFIELD bIgnoreKeys : 1;
    BITFIELD bCtrl : 1;
    BITFIELD bEnableUI : 1;
};

class UUIScreenObject : public UUIRoot
{
    DECLARE_CLASS(UUIScreenObject, UUIRoot, UObject, 0x1, "Engine", "Engine")

    FUIScreenValue_Bounds Position;
    BITFIELD bHidden : 1;
    BITFIELD bInitialized : 1;
    TArray<class UUIObject*> Children{NoInit};
    TArray<class UClass*> DefaultStates{NoInit};
    class UClass* InitialState;
    TArray<class UUIState*> InactiveStates{NoInit};
    TArray<class UUIState*> StateStack{NoInit};
    TArray<FPlayerInteractionData> FocusControls{NoInit};
    TArray<FUIFocusPropagationData> FocusPropagation{NoInit};
    BYTE PlayerInputMask;
    class UUIComp_Event* EventProvider;
    FName FocusedCue{NoInit};
    FName MouseEnterCue{NoInit};
    FName NavigateUpCue{NoInit};
    FName NavigateDownCue{NoInit};
    FName NavigateLeftCue{NoInit};
    FName NavigateRightCue{NoInit};
    FLOAT Opacity;
    FScriptDelegate __NotifyActiveSkinChanged__Delegate{NoInit};
    FScriptDelegate __OnInputKey__Delegate{NoInit};
    FScriptDelegate __NotifyPositionChanged__Delegate{NoInit};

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
    void execCanAcceptFocus(FFrame& Stack, RESULT_DECL);
};

class UUIComponent : public UComponent
{
    DECLARE_CLASS(UUIComponent, UComponent, UObject, 0x1, "Engine", "Engine")

};

class UUIComp_Event : public UUIComponent
{
    DECLARE_CLASS(UUIComp_Event, UUIComponent, UUIScreenObject, 0x0, "Engine", "Engine")

    TArray<FDefaultEventSpecification> DefaultEvents{NoInit};
    class UUISequence* EventContainer;
    class UUIEvent_ProcessInput* InputProcessor;
    TArray<FName> DisabledEventAliases{NoInit};

    void execUnregisterInputEvents(FFrame& Stack, RESULT_DECL);
    void execRegisterInputEvents(FFrame& Stack, RESULT_DECL);
};

class UUIObject : public UUIScreenObject
{
    DECLARE_CLASS(UUIObject, UUIScreenObject, UObject, 0x1, "Engine", "Engine")

    FWIDGET_ID WidgetID;
    FName WidgetTag{NoInit};
    class UUIObject* Owner;
    class UUIScene* OwnerScene;
    FUIStyleReference PrimaryStyle{NoInit};
    FUINavigationData NavigationTargets;
    INT TabIndex;
    FUIDockingSet DockTargets;
    FLOAT RenderBounds[4];
    FUIRotation Rotation;
    BYTE PrivateFlags;
    class UUIObject* AnimationParent;
    TArray<FScriptInterface> StyleSubscribers{NoInit};
    FScriptDelegate __OnCreate__Delegate{NoInit};
    FScriptDelegate __OnValueChanged__Delegate{NoInit};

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
    DECLARE_CLASS(USequenceObject, UObject, UObject, 0x1, "Engine", "Engine")

    void PostLoad() override;
    INT ObjClassVersion;
    INT ObjInstanceVersion;
    class USequence* ParentSequence;
    INT ObjPosX;
    INT ObjPosY;
    FString ObjName{NoInit};
    FString ObjCategory{NoInit};
    FColor ObjColor;
    FString ObjComment{NoInit};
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
    DECLARE_CLASS(USequenceOp, USequenceObject, UObject, 0x1, "Engine", "Engine")

    BITFIELD bActive : 1;
    BITFIELD bLatentExecution : 1;
    BITFIELD bAutoActivateOutputLinks : 1;
    TArray<FSeqOpInputLink> InputLinks{NoInit};
    TArray<FSeqOpOutputLink> OutputLinks{NoInit};
    TArray<FSeqVarLink> VariableLinks{NoInit};
    TArray<FSeqEventLink> EventLinks{NoInit};
    INT ActivateCount;

    void execLinkedVariables(FFrame& Stack, RESULT_DECL);
    void execGetBoolVars(FFrame& Stack, RESULT_DECL);
    void execGetObjectVars(FFrame& Stack, RESULT_DECL);
    void execGetLinkedObjects(FFrame& Stack, RESULT_DECL);
    void execHasLinkedOps(FFrame& Stack, RESULT_DECL);
    void execPublishLinkedVariableValues(FFrame& Stack, RESULT_DECL);
    void execPopulateLinkedVariableValues(FFrame& Stack, RESULT_DECL);
};

class USequenceEvent : public USequenceOp
{
    DECLARE_CLASS(USequenceEvent, USequenceOp, UObject, 0x1, "Engine", "Engine")

    class AActor* Originator;
    class AActor* Instigator;
    FLOAT ActivationTime;
    INT TriggerCount;
    INT MaxTriggerCount;
    FLOAT ReTriggerDelay;
    BITFIELD bEnabled : 1;
    BITFIELD bPlayerOnly : 1;
    BITFIELD bClientSideOnly : 1;
    BITFIELD : 0;
    BYTE Priority;
    INT MaxWidth;
    BITFIELD bRegistered : 1;

    void execCheckActivate(FFrame& Stack, RESULT_DECL);
};

class UUIEvent : public USequenceEvent
{
    DECLARE_CLASS(UUIEvent, USequenceEvent, UObject, 0x1, "Engine", "Engine")

    INT PlayerIndex;
    class UUIScreenObject* EventOwner;
    class UObject* EventActivator;
    FString Description{NoInit};
    BITFIELD bShouldRegisterEvent : 1;

    void execActivateUIEvent(FFrame& Stack, RESULT_DECL);
    void execConditionalActivateUIEvent(FFrame& Stack, RESULT_DECL);
    void execCanBeActivated(FFrame& Stack, RESULT_DECL);
    void execGetOwnerScene(FFrame& Stack, RESULT_DECL);
    void execGetOwner(FFrame& Stack, RESULT_DECL);
};

class UUIEvent_State : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_State, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_OnEnterState : public UUIEvent_State
{
    DECLARE_CLASS(UUIEvent_OnEnterState, UUIEvent_State, UObject, 0x0, "Engine", "Engine")

};

class UUIEvent_OnLeaveState : public UUIEvent_State
{
    DECLARE_CLASS(UUIEvent_OnLeaveState, UUIEvent_State, UObject, 0x0, "Engine", "Engine")

};

class UConsoleEntry : public UUIObject
{
    DECLARE_CLASS(UConsoleEntry, UUIObject, UObject, 0x0, "Engine", "Engine")

    class UUILabel* InputText;
    class UUIEditBox* InputBox;
    INT CursorPosition;
    BITFIELD bRenderCursor : 1;
};

class UCoverGroupRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UCoverGroupRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

};

class ACoverGroup : public AInfo
{
    DECLARE_CLASS(ACoverGroup, AInfo, UObject, 0x0, "Engine", "Engine")

    TArray<class ACoverLink*> CoverLinks{NoInit};
    TArray<FNavReference> CoverLinkRefs{NoInit};
    FLOAT AutoSelectRadius;
    FLOAT AutoSelectHeight;

    void execToggleGroup(FFrame& Stack, RESULT_DECL);
    void execEnableGroup(FFrame& Stack, RESULT_DECL);
    void execDisableGroup(FFrame& Stack, RESULT_DECL);
};

class UCoverMeshComponent : public UStaticMeshComponent
{
    DECLARE_CLASS(UCoverMeshComponent, UStaticMeshComponent, UObject, 0x0, "Engine", "Engine")

    TArray<FCoverMeshes> Meshes{NoInit};
    FVector LocationOffset;
    class UStaticMesh* AutoAdjustOn;
    class UStaticMesh* AutoAdjustOff;
    class UStaticMesh* Disabled;
};

class ACoverLink : public ANavigationPoint
{
    DECLARE_CLASS(ACoverLink, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    FVector GetSlotLocation(INT slotIdx); // 823a7848
    FRotator GetSlotRotation(INT slotIdx); // 823a7968
    void GetSlotActions(INT slotIdx, TArray<BYTE>& actions); // 823ac3e0
    virtual UBOOL HasFireLinkTo(INT slotIdx, const FCoverInfo& chkCover); // 0x2cc, 823ac208
    UBOOL IsExposedTo(INT slotIdx, FCoverInfo chkSlot); // 823ac358
    UBOOL IsValidClaim(AController* chkClaim, INT slotIdx, UBOOL bSkipTeamCheck, UBOOL bSkipOverlapCheck); // 823ac4a8
    TArray<FCoverSlot> Slots{NoInit};
    TArray<class AController*> Claims{NoInit};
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
    DECLARE_CLASS(APathNode, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

};

class ACoverNode : public APathNode
{
    DECLARE_CLASS(ACoverNode, APathNode, UObject, 0x0, "Engine", "Engine")

};

class UCoverRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UCoverRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

};

class AReplicationInfo : public AInfo
{
    DECLARE_CLASS(AReplicationInfo, AInfo, UObject, 0x1, "Engine", "Engine")

};

class UForcedReachSpec : public UReachSpec
{
    DECLARE_CLASS(UForcedReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UCoverSlipReachSpec : public UForcedReachSpec
{
    DECLARE_CLASS(UCoverSlipReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class ACoverSlotMarker : public ANavigationPoint
{
    DECLARE_CLASS(ACoverSlotMarker, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    FCoverInfo OwningSlot;
};

class UUIDataProvider : public UUIRoot
{
    DECLARE_CLASS(UUIDataProvider, UUIRoot, UObject, 0x9, "Engine", "Engine")

    BYTE WriteAccessType;
    TArray<FScriptDelegate> ProviderChangedNotifies{NoInit};
    FScriptDelegate __OnDataProviderPropertyChange__Delegate{NoInit};
};

class UUIDataStore : public UUIDataProvider
{
    DECLARE_CLASS(UUIDataStore, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

    FName Tag{NoInit};
    TArray<FScriptDelegate> RefreshSubscriberNotifies{NoInit};
    FScriptDelegate __OnRefreshDataStore__Delegate{NoInit};

    void execOnCommit(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_GameState : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_GameState, UUIDataStore, UObject, 0x9, "Engine", "Engine")

    FScriptDelegate __OnRefreshDataFieldValue__Delegate{NoInit};
};

class UCurrentGameDataStore : public UUIDataStore_GameState
{
    DECLARE_CLASS(UCurrentGameDataStore, UUIDataStore_GameState, UObject, 0x8, "Engine", "Engine")

    FGameDataProviderTypes ProviderTypes;
    class UGameInfoDataProvider* GameData;
    TArray<class UPlayerDataProvider*> PlayerData{NoInit};
    TArray<class UTeamDataProvider*> TeamData{NoInit};
};

class UUIPropertyDataProvider : public UUIDataProvider
{
    DECLARE_CLASS(UUIPropertyDataProvider, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

    TArray<class UClass*> ComplexPropertyTypes{NoInit};
};

class UUIDynamicDataProvider : public UUIPropertyDataProvider
{
    DECLARE_CLASS(UUIDynamicDataProvider, UUIPropertyDataProvider, UObject, 0x9, "Engine", "Engine")

    class UClass* DataClass;
    class UObject* DataSource;

    void execUnbindProviderInstance(FFrame& Stack, RESULT_DECL);
    void execBindProviderInstance(FFrame& Stack, RESULT_DECL);
};

class UInventoryDataProvider : public UUIDynamicDataProvider
{
    DECLARE_CLASS(UInventoryDataProvider, UUIDynamicDataProvider, UObject, 0x9, "Engine", "Engine")

};

class UWeaponDataProvider : public UInventoryDataProvider
{
    DECLARE_CLASS(UWeaponDataProvider, UInventoryDataProvider, UObject, 0x8, "Engine", "Engine")

};

class UCurrentWeaponDataProvider : public UWeaponDataProvider
{
    DECLARE_CLASS(UCurrentWeaponDataProvider, UWeaponDataProvider, UObject, 0x8, "Engine", "Engine")

};

class UCurveEdPresetCurve : public UObject
{
    DECLARE_CLASS(UCurveEdPresetCurve, UObject, UObject, 0x0, "Engine", "Engine")

    FString CurveName{NoInit};
    TArray<FPresetGeneratedPoint> Points{NoInit};
};

class UDamageType : public UObject
{
    DECLARE_CLASS(UDamageType, UObject, UObject, 0x1, "Engine", "Engine")

    FString DeathString{NoInit};
    FString FemaleSuicide{NoInit};
    FString MaleSuicide{NoInit};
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
    DECLARE_CLASS(UDataStoreClient, UUIRoot, UObject, 0x4, "Engine", "Engine")

    TArray<FString> GlobalDataStoreClasses{NoInit};
    TArray<class UUIDataStore*> GlobalDataStores{NoInit};
    TArray<FString> PlayerDataStoreClassNames{NoInit};
    TArray<class UClass*> PlayerDataStoreClasses{NoInit};
    TArray<FPlayerDataStoreGroup> PlayerDataStores{NoInit};

    void execFindPlayerDataStoreIndex(FFrame& Stack, RESULT_DECL);
    void execGetAvailableDataStores(FFrame& Stack, RESULT_DECL);
    void execUnregisterDataStore(FFrame& Stack, RESULT_DECL);
    void execRegisterDataStore(FFrame& Stack, RESULT_DECL);
    void execCreateDataStore(FFrame& Stack, RESULT_DECL);
    void execFindDataStore(FFrame& Stack, RESULT_DECL);
};

class UDebugManager : public UObject
{
    DECLARE_CLASS(UDebugManager, UObject, UObject, 0x8, "Engine", "Engine")

    INT FirstColoredMip;
};

class UDecalComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDecalComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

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
    FName HitBone{NoInit};
    class UDecalLifetimeData* LifetimeData;
    TArray<FDecalReceiver> DecalReceivers{NoInit};
    TArray<void*> RenderData{NoInit};
    void* ReleaseResourcesFence;
    TArray<FPlane> Planes{NoInit};
    FLOAT DepthBias;
    FLOAT SlopeScaleDepthBias;
    INT SortOrder;
    BYTE FilterMode;
    TArray<class AActor*> Filter{NoInit};
    TArray<class UPrimitiveComponent*> ReceiverImages{NoInit};

    void execDisconnectFromManager(FFrame& Stack, RESULT_DECL);
    void execConnectToManager(FFrame& Stack, RESULT_DECL);
    void execGetManager(FFrame& Stack, RESULT_DECL);
};

class ADecalActor : public AActor
{
    DECLARE_CLASS(ADecalActor, AActor, UObject, 0x0, "Engine", "Engine")

    class UDecalComponent* Decal;
};

class UDecalLifetime : public UObject
{
    DECLARE_CLASS(UDecalLifetime, UObject, UObject, 0x1, "Engine", "Engine")

    FString PolicyName{NoInit};
    TArray<class UDecalComponent*> ManagedDecals{NoInit};
};

class UDecalLifetimeAge : public UDecalLifetime
{
    DECLARE_CLASS(UDecalLifetimeAge, UDecalLifetime, UObject, 0x0, "Engine", "Engine")

};

class UDecalLifetimeData : public UObject
{
    DECLARE_CLASS(UDecalLifetimeData, UObject, UObject, 0x0, "Engine", "Engine")

    FString LifetimePolicyName{NoInit};
};

class UDecalLifetimeDataAge : public UDecalLifetimeData
{
    DECLARE_CLASS(UDecalLifetimeDataAge, UDecalLifetimeData, UObject, 0x0, "Engine", "Engine")

    FLOAT Age;
    FLOAT LifeSpan;
};

class UDecalManager : public UObject
{
    DECLARE_CLASS(UDecalManager, UObject, UObject, 0x0, "Engine", "Engine")

    TArray<class UDecalLifetime*> LifetimePolicies{NoInit};

    void execDisconnect(FFrame& Stack, RESULT_DECL);
    void execConnect(FFrame& Stack, RESULT_DECL);
};

class UMaterialInstance : public USurface
{
    DECLARE_CLASS(UMaterialInstance, USurface, UObject, 0x1, "Engine", "Engine")


    void execGetTextureParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetScalarParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetVectorParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetPhysicalMaterial(FFrame& Stack, RESULT_DECL);
    void execGetMaterial(FFrame& Stack, RESULT_DECL);
};

class UMaterial : public UMaterialInstance
{
    DECLARE_CLASS(UMaterial, UMaterialInstance, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    virtual class FMaterialResource* AllocateResource(); // 0xec, 8252b360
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
    class FMaterialResource* MaterialResource;
    void* DefaultMaterialInstances[2];
    INT EditorX;
    INT EditorY;
    INT EditorPitch;
    INT EditorYaw;
    FString PreviewMesh{NoInit};
    TArray<class UMaterialExpression*> Expressions{NoInit};
    TArray<class UMaterialExpressionComment*> EditorComments{NoInit};
    TArray<class UMaterialExpressionCompound*> EditorCompounds{NoInit};
    TArray<class UTexture*> ReferencedTextures{NoInit};
};

class UDecalMaterial : public UMaterial
{
    DECLARE_CLASS(UDecalMaterial, UMaterial, UObject, 0x0, "Engine", "Engine")

};

class APhysicsVolume : public AVolume
{
    DECLARE_CLASS(APhysicsVolume, AVolume, UObject, 0x800, "Engine", "Engine")

    virtual UBOOL WillHurt(APawn* p); // 0x294, 8238f3e0
    FLOAT GetGravityZ() override; // 823bdeb0
    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823231e8
    void SetZone(UBOOL bTest, UBOOL bForceRefresh) override; // 0x16c, 823a11d0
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

    void execGetGravityZ(FFrame& Stack, RESULT_DECL);
};

class ADefaultPhysicsVolume : public APhysicsVolume
{
    DECLARE_CLASS(ADefaultPhysicsVolume, APhysicsVolume, UObject, 0x8, "Engine", "Engine")

};

class USequence : public USequenceOp
{
    DECLARE_CLASS(USequence, USequenceOp, UObject, 0x0, "Engine", "Engine")

    void* LogFile;
    TArray<class USequenceObject*> SequenceObjects{NoInit};
    TArray<class USequenceOp*> ActiveSequenceOps{NoInit};
    TArray<class USequence*> NestedSequences{NoInit};
    TArray<class USequenceEvent*> UnregisteredEvents{NoInit};
    TArray<FActivateOp> DelayedActivatedOps{NoInit};
    BITFIELD bEnabled : 1;
    INT DefaultViewX;
    INT DefaultViewY;
    FLOAT DefaultViewZoom;

    void execSetEnabled(FFrame& Stack, RESULT_DECL);
    void execFindSeqObjectsByClass(FFrame& Stack, RESULT_DECL);
};

class ALight : public AActor
{
    DECLARE_CLASS(ALight, AActor, UObject, 0x0, "Engine", "Engine")

    class ULightComponent* LightComponent;
    BITFIELD bEnabled : 1;
};

class UDirectionalLightComponent : public ULightComponent
{
    DECLARE_CLASS(UDirectionalLightComponent, ULightComponent, UObject, 0x0, "Engine", "Engine")

    FLOAT TraceDistance;
};

class ADirectionalLight : public ALight
{
    DECLARE_CLASS(ADirectionalLight, ALight, UObject, 0x0, "Engine", "Engine")

};

class ADirectionalLightToggleable : public ADirectionalLight
{
    DECLARE_CLASS(ADirectionalLightToggleable, ADirectionalLight, UObject, 0x0, "Engine", "Engine")

};

class UDistributionFloatConstant : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatConstant, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FLOAT Constant;
};

class UDistributionFloatConstantCurve : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatConstantCurve, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FInterpCurveFloat ConstantCurve{NoInit};
};

class UDistributionFloatParameterBase : public UDistributionFloatConstant
{
    DECLARE_CLASS(UDistributionFloatParameterBase, UDistributionFloatConstant, UObject, 0x1, "Engine", "Engine")

    FName ParameterName{NoInit};
    FLOAT MinInput;
    FLOAT MaxInput;
    FLOAT MinOutput;
    FLOAT MaxOutput;
    BYTE ParamMode;
};

class UDistributionFloatParticleParameter : public UDistributionFloatParameterBase
{
    DECLARE_CLASS(UDistributionFloatParticleParameter, UDistributionFloatParameterBase, UObject, 0x0, "Engine", "Engine")

};

class UDistributionFloatSoundParameter : public UDistributionFloatParameterBase
{
    DECLARE_CLASS(UDistributionFloatSoundParameter, UDistributionFloatParameterBase, UObject, 0x0, "Engine", "Engine")

};

class UDistributionFloatUniformCurve : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatUniformCurve, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FInterpCurveVector2D ConstantCurve{NoInit};
};

class UDistributionVectorConstant : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorConstant, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FVector Constant;
    BITFIELD bLockAxes : 1;
    BITFIELD : 0;
    BYTE LockedAxes;
};

class UDistributionVectorConstantCurve : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorConstantCurve, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FInterpCurveVector ConstantCurve{NoInit};
    BITFIELD bLockAxes : 1;
    BITFIELD : 0;
    BYTE LockedAxes;
};

class UDistributionVectorParameterBase : public UDistributionVectorConstant
{
    DECLARE_CLASS(UDistributionVectorParameterBase, UDistributionVectorConstant, UObject, 0x1, "Engine", "Engine")

    FName ParameterName{NoInit};
    FVector MinInput;
    FVector MaxInput;
    FVector MinOutput;
    FVector MaxOutput;
    BYTE ParamModes[3];
};

class UDistributionVectorParticleParameter : public UDistributionVectorParameterBase
{
    DECLARE_CLASS(UDistributionVectorParticleParameter, UDistributionVectorParameterBase, UObject, 0x0, "Engine", "Engine")

};

class UDistributionVectorUniform : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorUniform, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FVector Max;
    FVector Min;
    BITFIELD bLockAxes : 1;
    BITFIELD bUseExtremes : 1;
    BITFIELD : 0;
    BYTE LockedAxes;
    BYTE MirrorFlags[3];
};

class UDistributionVectorUniformCurve : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorUniformCurve, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FInterpCurveTwoVectors ConstantCurve{NoInit};
    BITFIELD bLockAxes1 : 1;
    BITFIELD bLockAxes2 : 1;
    BITFIELD bUseExtremes : 1;
    BITFIELD : 0;
    BYTE LockedAxes[2];
    BYTE MirrorFlags[3];
};

class UKillZDamageType : public UDamageType
{
    DECLARE_CLASS(UKillZDamageType, UDamageType, UObject, 0x1, "Engine", "Engine")

};

class UDOFAndBloomEffect : public UDOFEffect
{
    DECLARE_CLASS(UDOFAndBloomEffect, UDOFEffect, UObject, 0x0, "Engine", "Engine")

    FLOAT BloomScale;
};

class ADoorMarker : public ANavigationPoint
{
    DECLARE_CLASS(ADoorMarker, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    AActor* AssociatedLevelGeometry() override; // 0x208, 823af020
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
    DECLARE_CLASS(UDrawConeComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    FColor ConeColor;
    FLOAT ConeRadius;
    FLOAT ConeAngle;
    INT ConeSides;
};

class UDrawLightConeComponent : public UDrawConeComponent
{
    DECLARE_CLASS(UDrawLightConeComponent, UDrawConeComponent, UObject, 0x0, "Engine", "Engine")

};

class UDrawLightRadiusComponent : public UDrawSphereComponent
{
    DECLARE_CLASS(UDrawLightRadiusComponent, UDrawSphereComponent, UObject, 0x100, "Engine", "Engine")

};

class UDrawQuadComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDrawQuadComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    class UTexture* Texture;
    FLOAT Width;
    FLOAT Height;
};

class ADroppedPickup : public AActor
{
    DECLARE_CLASS(ADroppedPickup, AActor, UObject, 0x0, "Engine", "Engine")

    class AInventory* Inventory;
    class UClass* InventoryClass;
    class ANavigationPoint* PickupCache;

    void execRemoveFromNavigation(FFrame& Stack, RESULT_DECL);
    void execAddToNavigation(FFrame& Stack, RESULT_DECL);
};

class ADynamicAnchor : public ANavigationPoint
{
    DECLARE_CLASS(ADynamicAnchor, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    class AController* CurrentUser;
};

class ADynamicBlockingVolume : public ABlockingVolume
{
    DECLARE_CLASS(ADynamicBlockingVolume, ABlockingVolume, UObject, 0x0, "Engine", "Engine")

    FVector GetCylinderExtent() const override; // 0x134, 82324c08
};

class ULightEnvironmentComponent : public UActorComponent
{
    DECLARE_CLASS(ULightEnvironmentComponent, UActorComponent, UObject, 0x0, "Engine", "Engine")

    BITFIELD bEnabled : 1;
};

class UDynamicLightEnvironmentComponent : public ULightEnvironmentComponent
{
    DECLARE_CLASS(UDynamicLightEnvironmentComponent, ULightEnvironmentComponent, UObject, 0x0, "Engine", "Engine")

    void* State;
    TArray<class ULightComponent*> Lights{NoInit};
    FLOAT LightVisibilityRefreshTime;
    FLOAT InvisibleUpdateTime;
    FLOAT EnvironmentTransitionTime;
    FLinearColor AmbientShadowColor;
    FVector AmbientShadowSourceDirection;
};

class ADynamicSMActor : public AActor
{
    DECLARE_CLASS(ADynamicSMActor, AActor, UObject, 0x1, "Engine", "Engine")

    class UStaticMeshComponent* StaticMeshComponent;
    class ULightEnvironmentComponent* LightEnvironment;
    class UStaticMesh* ReplicatedMesh;
    class UMaterialInstance* ReplicatedMaterial;
    BITFIELD bPawnCanBaseOn : 1;
    BITFIELD bSafeBaseIfAsleep : 1;
};

class ATriggerVolume : public AVolume
{
    DECLARE_CLASS(ATriggerVolume, AVolume, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 82323228
};

class ADynamicTriggerVolume : public ATriggerVolume
{
    DECLARE_CLASS(ADynamicTriggerVolume, ATriggerVolume, UObject, 0x0, "Engine", "Engine")

    FVector GetCylinderExtent() const override; // 0x134, 82324c08
};

class UEdCoordSystem : public UObject
{
    DECLARE_CLASS(UEdCoordSystem, UObject, UObject, 0x0, "Engine", "Engine")

    FMatrix M;
    FString Desc{NoInit};
};

class UEdLayer : public UObject
{
    DECLARE_CLASS(UEdLayer, UObject, UObject, 0x0, "Engine", "Engine")

    FString Desc{NoInit};
    BITFIELD bVisible : 1;
    BITFIELD bLocked : 1;
    BITFIELD bUseColor : 1;
    FColor DrawColor;
    class UEdCoordSystem* CoordSystem;
};

class UParticleSystemComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UParticleSystemComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    class UParticleSystem* Template;
    TArray<void*> EmitterInstances{NoInit};
    TArray<class UStaticMeshComponent*> SMComponents{NoInit};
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
    TArray<FParticleSysParam> InstanceParameters{NoInit};
    FVector OldPosition;
    FVector PartSysVelocity;
    FLOAT WarmupTime;
    INT LODLevel;
    FLOAT SecondsBeforeInactive;
    INT EditorLODLevel;
    FLOAT AccumLODDistanceCheckTime;
    BYTE LODMethod;
    FScriptDelegate __OnSystemFinished__Delegate{NoInit};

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
    DECLARE_CLASS(UParticleSystem, UObject, UObject, 0x0, "Engine", "Engine")

    BYTE SystemUpdateMode;
    BYTE LODMethod;
    FLOAT UpdateTime_FPS;
    FLOAT UpdateTime_Delta;
    FLOAT WarmupTime;
    TArray<class UParticleEmitter*> Emitters{NoInit};
    class UParticleSystemComponent* PreviewComponent;
    FRotator ThumbnailAngle;
    FLOAT ThumbnailDistance;
    FLOAT ThumbnailWarmup;
    BITFIELD bLit : 1;
    BITFIELD bUseFixedRelativeBoundingBox : 1;
    BITFIELD bShouldResetPeakCounts : 1;
    class UInterpCurveEdSetup* CurveEdSetup;
    FLOAT LODDistanceCheckTime;
    TArray<FLOAT> LODDistances{NoInit};
    INT EditorLODSetting;
    INT LODCount;
    INT PreviewLODSetting;
    FBox FixedRelativeBoundingBox;
    FLOAT SecondsBeforeInactive;
    FString FloorMesh{NoInit};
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
    DECLARE_CLASS(AEmitter, AActor, UObject, 0x0, "Engine", "Engine")

    class UParticleSystemComponent* ParticleSystemComponent;
    BITFIELD bDestroyOnSystemFinish : 1;
    BITFIELD bCurrentlyActive : 1;

    void execSetTemplate(FFrame& Stack, RESULT_DECL);
};

class UEngine : public USubsystem
{
    DECLARE_CLASS(UEngine, USubsystem, UObject, 0xd, "Engine", "Engine")

    class UFont* TinyFont;
    FString TinyFontName{NoInit};
    class UFont* SmallFont;
    FString SmallFontName{NoInit};
    class UFont* MediumFont;
    FString MediumFontName{NoInit};
    class UFont* LargeFont;
    FString LargeFontName{NoInit};
    TArray<class UFont*> AdditionalFonts{NoInit};
    TArray<FString> AdditionalFontNames{NoInit};
    class UClass* ConsoleClass;
    FString ConsoleClassName{NoInit};
    class UClass* GameViewportClientClass;
    FString GameViewportClientClassName{NoInit};
    class UClass* DataStoreClientClass;
    FString DataStoreClientClassName{NoInit};
    class UClass* LocalPlayerClass;
    FString LocalPlayerClassName{NoInit};
    class UMaterial* DefaultMaterial;
    FString DefaultMaterialName{NoInit};
    class UMaterial* WireframeMaterial;
    FString WireframeMaterialName{NoInit};
    class UMaterial* LightingOnlyMaterial;
    FString LightingOnlyMaterialName{NoInit};
    class UMaterial* SolidColorMaterial;
    FString SolidColorMaterialName{NoInit};
    class UMaterial* EmissiveTexturedMaterial;
    FString EmissiveTexturedMaterialName{NoInit};
    class UMaterial* ColoredNodeMaterial;
    FString ColoredNodeMaterialName{NoInit};
    class UMaterial* GeomMaterial;
    FString GeomMaterialName{NoInit};
    class UMaterial* TickMaterial;
    FString TickMaterialName{NoInit};
    class UMaterial* CrossMaterial;
    FString CrossMaterialName{NoInit};
    class UMaterial* MissingCollisionMaterial;
    FString MissingCollisionMaterialName{NoInit};
    class UMaterial* PerformanceColorationMaterialBest;
    FString PerformanceColorationMaterialBestName{NoInit};
    class UMaterial* PerformanceColorationMaterialMedium;
    FString PerformanceColorationMaterialMediumName{NoInit};
    class UMaterial* PerformanceColorationMaterialWorst;
    FString PerformanceColorationMaterialWorstName{NoInit};
    class UMaterial* LevelColorationLitMaterial;
    FString LevelColorationLitMaterialName{NoInit};
    class UMaterial* LevelColorationUnlitMaterial;
    FString LevelColorationUnlitMaterialName{NoInit};
    class UMaterial* PropertyColorationLitMaterial;
    FString PropertyColorationLitMaterialName{NoInit};
    class UMaterial* PropertyColorationUnlitMaterial;
    FString PropertyColorationUnlitMaterialName{NoInit};
    TArray<FColor> LightComplexityColors{NoInit};
    class UMaterial* EditorBrushMaterial;
    FString EditorBrushMaterialName{NoInit};
    class UPhysicalMaterial* DefaultPhysMaterial;
    FString DefaultPhysMaterialName{NoInit};
    class UClass* OnlineSubsystemClass;
    FString DefaultOnlineSubsystemName{NoInit};
    class UPostProcessChain* DefaultPostProcess;
    FString DefaultPostProcessName{NoInit};
    class UPostProcessChain* ThumbnailSkeletalMeshPostProcess;
    FString ThumbnailSkeletalMeshPostProcessName{NoInit};
    class UPostProcessChain* ThumbnailParticleSystemPostProcess;
    FString ThumbnailParticleSystemPostProcessName{NoInit};
    class UPostProcessChain* ThumbnailMaterialPostProcess;
    FString ThumbnailMaterialPostProcessName{NoInit};
    class UMaterial* DefaultUICaretMaterial;
    FString DefaultUICaretMaterialName{NoInit};
    class UMaterial* SceneCaptureReflectActorMaterial;
    FString SceneCaptureReflectActorMaterialName{NoInit};
    class UTexture2D* RandomAngleTexture;
    FString RandomAngleTextureName{NoInit};
    FLOAT TimeBetweenPurgingPendingKillObjects;
    class UClient* Client;
    TArray<class ULocalPlayer*> GamePlayers{NoInit};
    class UGameViewportClient* GameViewport;
    TArray<FString> DeferredCommands{NoInit};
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
    FString ScoutClassName{NoInit};
    BYTE TransitionType;
    FString TransitionDescription{NoInit};
    FLOAT MeshLODRange;
    INT BranchingPCFQuality;
    FLOAT BranchingPCFRadius;
    FLOAT DepthBias;
    INT MinShadowResolution;
    INT MaxShadowResolution;

    void execGetAdditionalFont(FFrame& Stack, RESULT_DECL);
    void execGetLargeFont(FFrame& Stack, RESULT_DECL);
    void execGetMediumFont(FFrame& Stack, RESULT_DECL);
    void execGetSmallFont(FFrame& Stack, RESULT_DECL);
    void execGetTinyFont(FFrame& Stack, RESULT_DECL);
    void execGetCurrentWorldInfo(FFrame& Stack, RESULT_DECL);
};

class UFaceFXAnimSet : public UObject
{
    DECLARE_CLASS(UFaceFXAnimSet, UObject, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    class UFaceFXAsset* DefaultFaceFXAsset;
    void* InternalFaceFXAnimSet;
    TArray<BYTE> RawFaceFXAnimSetBytes{NoInit};
    TArray<BYTE> RawFaceFXMiniSessionBytes{NoInit};
    TArray<class USoundCue*> ReferencedSoundCues{NoInit};
    INT NumLoadErrors;
};

class UFaceFXAsset : public UObject
{
    DECLARE_CLASS(UFaceFXAsset, UObject, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    class USkeletalMesh* DefaultSkelMesh;
    void* FaceFXActor;
    TArray<BYTE> RawFaceFXActorBytes{NoInit};
    TArray<BYTE> RawFaceFXSessionBytes{NoInit};
    TArray<class UMorphTargetSet*> PreviewMorphSets{NoInit};
    TArray<class UFaceFXAnimSet*> MountedFaceFXAnimSets{NoInit};
    TArray<class USoundCue*> ReferencedSoundCues{NoInit};
    INT NumLoadErrors;

    void execUnmountFaceFXAnimSet(FFrame& Stack, RESULT_DECL);
    void execMountFaceFXAnimSet(FFrame& Stack, RESULT_DECL);
};

class AFileWriter : public AInfo
{
    DECLARE_CLASS(AFileWriter, AInfo, UObject, 0x0, "Engine", "Engine")

    void* ArchivePtr;
    FString Filename{NoInit};
    BYTE FileType;

    void execLogf(FFrame& Stack, RESULT_DECL);
    void execOpenFile(FFrame& Stack, RESULT_DECL);
    void execCloseFile(FFrame& Stack, RESULT_DECL);
};

class AFileLog : public AFileWriter
{
    DECLARE_CLASS(AFileLog, AFileWriter, UObject, 0x0, "Engine", "Engine")

};

class UFloorToCeilingReachSpec : public UForcedReachSpec
{
    DECLARE_CLASS(UFloorToCeilingReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")


    void execAdjustedCostFor(FFrame& Stack, RESULT_DECL);
    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UForceFeedbackManager : public UObject
{
    DECLARE_CLASS(UForceFeedbackManager, UObject, APlayerController, 0x9, "Engine", "Engine")

    BITFIELD bAllowsForceFeedback : 1;
    BITFIELD bIsPaused : 1;
    class UForceFeedbackWaveform* FFWaveform;
    INT CurrentSample;
    FLOAT ElapsedTime;
    FLOAT ScaleAllWaveformsBy;
};

class UForceFeedbackWaveform : public UObject
{
    DECLARE_CLASS(UForceFeedbackWaveform, UObject, UObject, 0x140, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    BITFIELD bIsLooping : 1;
    TArray<FWaveformSample> Samples{NoInit};
};

class UGameEngine : public UEngine
{
    DECLARE_CLASS(UGameEngine, UEngine, UObject, 0xc, "Engine", "Engine")

    class UPendingLevel* GPendingLevel;
    FURL LastURL{NoInit};
    TArray<FString> ServerActors{NoInit};
    FString TravelURL{NoInit};
    BYTE TravelType;
    class UOnlineSubsystem* OnlineSubsystem;
    TArray<FName> LevelsToLoadForPendingMapChange{NoInit};
    TArray<class ULevel*> LoadedLevelsForPendingMapChange{NoInit};
    FString PendingMapChangeFailureDescription{NoInit};
    BITFIELD bShouldCommitPendingMapChange : 1;
    BITFIELD bShouldSkipLevelStartupEventOnMapCommit : 1;
    BITFIELD bShouldSkipLevelBeginningEventOnMapCommit : 1;
    TArray<FLevelStreamingStatus> PendingLevelStreamingStatusUpdates{NoInit};
    TArray<class UObjectReferencer*> ObjectReferencers{NoInit};
    TArray<FPerMapPackagesInfo> PerMapPackagesToLoad{NoInit};

    void execGetOnlineSubsystem(FFrame& Stack, RESULT_DECL);
};

class AGameInfo : public AInfo
{
    DECLARE_CLASS(AGameInfo, AInfo, UObject, 0x4, "Engine", "Game")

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
    TArray<class APlayerController*> PendingArbitrationPCs{NoInit};
    TArray<class APlayerController*> ArbitrationPCs{NoInit};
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
    FString DefaultPlayerName{NoInit};
    FString GameName{NoInit};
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
    FString DialogueManagerClass{NoInit};
    class AActor* DialogueManager;
    class UClass* GameReplicationInfoClass;
    class AGameReplicationInfo* GameReplicationInfo;
    FLOAT MaxIdleTime;
    FLOAT MaxTimeMargin;
    FLOAT TimeMarginSlack;
    FLOAT MinTimeMargin;
    TArray<class APlayerReplicationInfo*> InactivePRIArray{NoInit};
    TArray<FScriptDelegate> Pausers{NoInit};
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface GameInterface;
    class UOnlineGameSettings* GameSettings;
    class UClass* OnlineStatsWriteClass;
    class AReplicationInfo* CoverReplicatorBase;
    FScriptDelegate __CanUnpause__Delegate{NoInit};

    void execParseKillMessage(FFrame& Stack, RESULT_DECL);
    void execGetNetworkNumber(FFrame& Stack, RESULT_DECL);
    void execDoNavFearCostFallOff(FFrame& Stack, RESULT_DECL);
};

class UGameInfoDataProvider : public UUIDynamicDataProvider
{
    DECLARE_CLASS(UGameInfoDataProvider, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

    class AGameReplicationInfo* GameDataSource;
};

class AGameReplicationInfo : public AReplicationInfo
{
    DECLARE_CLASS(AGameReplicationInfo, AReplicationInfo, UObject, 0x804, "Engine", "Game")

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
    FString ServerName{NoInit};
    FString ShortName{NoInit};
    FString AdminName{NoInit};
    FString AdminEmail{NoInit};
    INT ServerRegion;
    FString MessageOfTheDay{NoInit};
    class AActor* Winner;
    TArray<class APlayerReplicationInfo*> PRIArray{NoInit};
    TArray<class APlayerReplicationInfo*> InactivePRIArray{NoInit};
    BYTE CarriedObjectState[2];
    INT MatchID;
};

class UUISceneClient : public UUIRoot
{
    DECLARE_CLASS(UUISceneClient, UUIRoot, UObject, 0x9, "Engine", "Engine")

    void* VfTable_FExec;
    void* RenderViewport;
    class UUISkin* ActiveSkin;
    FIntPoint MousePosition;
    class UUIScreenObject* ActiveControl;
    class UDataStoreClient* DataStoreManager;
    class UMaterialInstanceConstant* OpacityParameter;
    FName OpacityParameterName{NoInit};

    void execChangeMouseCursor(FFrame& Stack, RESULT_DECL);
    void execSetMousePosition(FFrame& Stack, RESULT_DECL);
    void execCloseScene(FFrame& Stack, RESULT_DECL);
    void execOpenScene(FFrame& Stack, RESULT_DECL);
    void execInitializeScene(FFrame& Stack, RESULT_DECL);
};

class UGameUISceneClient : public UUISceneClient
{
    DECLARE_CLASS(UGameUISceneClient, UUISceneClient, UUIInteraction, 0xc, "Engine", "Game")

    TArray<class UUIScene*> ActiveScenes{NoInit};
    class UUITexture* CurrentMouseCursor;
    BITFIELD bRenderCursor : 1;
    BITFIELD bUpdateInputProcessingStatus : 1;
    FLOAT LatestDeltaTime;
    class UTexture* DefaultUITexture[3];
    BITFIELD bRenderDebugInfo : 1;
    FMap_Mirror InitialPressedKeys;

    void execCanUnpauseInternalUI(FFrame& Stack, RESULT_DECL);
    void execRequestInputProcessingUpdate(FFrame& Stack, RESULT_DECL);
    void execFindSceneByTag(FFrame& Stack, RESULT_DECL);
    void execCreateTransientWidget(FFrame& Stack, RESULT_DECL);
    void execCreateScene(FFrame& Stack, RESULT_DECL);
    void execGetTransientScene(FFrame& Stack, RESULT_DECL);
};

class UGameViewportClient : public UObject
{
    DECLARE_CLASS(UGameViewportClient, UObject, UEngine, 0x8, "Engine", "Engine")

    void* VfTable_FViewportClient;
    void* VfTable_FExec;
    void* Viewport;
    void* ViewportFrame;
    TArray<class UInteraction*> GlobalInteractions{NoInit};
    class UClass* UIControllerClass;
    class UUIInteraction* UIController;
    class UConsole* ViewportConsole;
    QWORD ShowFlags;
    FString LoadingMessage{NoInit};
    FString SavingMessage{NoInit};
    FString ConnectingMessage{NoInit};
    FString PausedMessage{NoInit};
    FString PrecachingMessage{NoInit};
    BITFIELD bShowTitleSafeZone : 1;
    FTitleSafeZoneArea TitleSafeZone;
    BITFIELD bDisplayingUIMouseCursor : 1;
    TArray<FSplitscreenData> SplitscreenInfo{NoInit};
    BYTE SplitscreenType;
    BYTE Default2PSplitType;
    BYTE Default3PSplitType;
    BITFIELD : 0;
    BITFIELD bDisableWorldRendering : 1;

    void execGetViewportSize(FFrame& Stack, RESULT_DECL);
    void execConsoleCommand(FFrame& Stack, RESULT_DECL);
};

class AGravityVolume : public APhysicsVolume
{
    DECLARE_CLASS(AGravityVolume, APhysicsVolume, UObject, 0x0, "Engine", "Engine")

    FLOAT GetGravityZ() override; // 0xdc, 82325880
    FLOAT GravityZ;
};

class UHeightFogComponent : public UActorComponent
{
    DECLARE_CLASS(UHeightFogComponent, UActorComponent, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(AHUD, AActor, UObject, 0xc, "Engine", "Game")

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
    TArray<FConsoleMessage> ConsoleMessages{NoInit};
    FColor ConsoleColor;
    INT ConsoleMessageCount;
    INT ConsoleFontSize;
    INT MessageFontOffset;
    FHudLocalizedMessage LocalMessages[8]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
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
    TArray<FName> DebugDisplay{NoInit};

    void execDraw2DLine(FFrame& Stack, RESULT_DECL);
    void execDraw3DLine(FFrame& Stack, RESULT_DECL);
};

class UInput : public UInteraction
{
    DECLARE_CLASS(UInput, UInteraction, UObject, 0xc, "Engine", "Input")

    TArray<FKeyBind> Bindings{NoInit};
    TArray<FName> PressedKeys{NoInit};
    BYTE CurrentEvent;
    FLOAT CurrentDelta;
    FLOAT CurrentDeltaTime;
    FScriptMap NameToPtr{NoInit};
    TArray<void*> AxisArray{NoInit};
};

class AInternetInfo : public AInfo
{
    DECLARE_CLASS(AInternetInfo, AInfo, UObject, 0x8, "Engine", "Engine")

};

class AInterpActor : public ADynamicSMActor
{
    DECLARE_CLASS(AInterpActor, ADynamicSMActor, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823bbda0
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
    DECLARE_CLASS(UInterpCurveEdSetup, UObject, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<FCurveEdTab> Tabs{NoInit};
    INT ActiveTab;
};

class USequenceVariable : public USequenceObject
{
    DECLARE_CLASS(USequenceVariable, USequenceObject, UObject, 0x1, "Engine", "Engine")

    FName VarName{NoInit};
};

class UInterpData : public USequenceVariable
{
    DECLARE_CLASS(UInterpData, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FLOAT InterpLength;
    FLOAT PathBuildTime;
    TArray<class UInterpGroup*> InterpGroups{NoInit};
    class UInterpCurveEdSetup* CurveEdSetup;
    FLOAT EdSectionStart;
    FLOAT EdSectionEnd;
};

class UInterpGroup : public UObject
{
    DECLARE_CLASS(UInterpGroup, UObject, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    TArray<class UInterpTrack*> InterpTracks{NoInit};
    FName GroupName{NoInit};
    FColor GroupColor;
    TArray<class UAnimSet*> GroupAnimSets{NoInit};
    BITFIELD bCollapsed : 1;
};

class UInterpGroupDirector : public UInterpGroup
{
    DECLARE_CLASS(UInterpGroupDirector, UInterpGroup, UObject, 0x0, "Engine", "Engine")

};

class UInterpGroupInst : public UObject
{
    DECLARE_CLASS(UInterpGroupInst, UObject, UObject, 0x0, "Engine", "Engine")

    class UInterpGroup* Group;
    class AActor* GroupActor;
    TArray<class UInterpTrackInst*> TrackInst{NoInit};
};

class UInterpGroupInstDirector : public UInterpGroupInst
{
    DECLARE_CLASS(UInterpGroupInstDirector, UInterpGroupInst, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrack : public UObject
{
    DECLARE_CLASS(UInterpTrack, UObject, UObject, 0x100, "Engine", "Engine")

    void* CurveEdVTable;
    class UClass* TrackInstClass;
    FString TrackTitle{NoInit};
    BITFIELD bOnePerGroup : 1;
    BITFIELD bDirGroupOnly : 1;
};

class UInterpTrackFloatBase : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackFloatBase, UInterpTrack, UObject, 0x1, "Engine", "Engine")

    FInterpCurveFloat FloatTrack{NoInit};
    FLOAT CurveTension;
};

class UInterpTrackAnimControl : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackAnimControl, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    TArray<class UAnimSet*> AnimSets{NoInit};
    FName SlotName{NoInit};
    TArray<FAnimControlTrackKey> AnimSeqs{NoInit};
};

class UInterpTrackBlurAlpha : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackBlurAlpha, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackVectorBase : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackVectorBase, UInterpTrack, UObject, 0x1, "Engine", "Engine")

    FInterpCurveVector VectorTrack{NoInit};
    FLOAT CurveTension;
};

class UInterpTrackColorScale : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackColorScale, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackDirector : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackDirector, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    TArray<FDirectorTrackCut> CutTrack{NoInit};
};

class UInterpTrackEvent : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackEvent, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    TArray<FEventTrackKey> EventTrack{NoInit};
    BITFIELD bFireEventsWhenForwards : 1;
    BITFIELD bFireEventsWhenBackwards : 1;
    BITFIELD bFireEventsWhenJumpingForwards : 1;
};

class UInterpTrackFaceFX : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackFaceFX, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    TArray<class UFaceFXAnimSet*> FaceFXAnimSets{NoInit};
    TArray<FFaceFXTrackKey> FaceFXSeqs{NoInit};
    class UFaceFXAsset* CachedActorFXAsset;
};

class UInterpTrackFade : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFade, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackFloatMaterialParam : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFloatMaterialParam, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    FName ParamName{NoInit};
};

class UInterpTrackFloatParticleParam : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFloatParticleParam, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    FName ParamName{NoInit};
};

class UInterpTrackFloatProp : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFloatProp, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    FName PropertyName{NoInit};
};

class UInterpTrackInst : public UObject
{
    DECLARE_CLASS(UInterpTrackInst, UObject, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackInstAnimControl : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstAnimControl, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FLOAT LastUpdatePosition;
};

class UInterpTrackInstColorScale : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstColorScale, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackInstDirector : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstDirector, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    class AActor* OldViewTarget;
};

class UInterpTrackInstEvent : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstEvent, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FLOAT LastUpdatePosition;
};

class UInterpTrackInstFaceFX : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFaceFX, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    BITFIELD bFirstUpdate : 1;
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstFade : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFade, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackInstFloatMaterialParam : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFloatMaterialParam, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FLOAT ResetFloat;
};

class UInterpTrackInstFloatParticleParam : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFloatParticleParam, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FLOAT ResetFloat;
};

class UInterpTrackInstFloatProp : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFloatProp, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void* FloatProp;
    FLOAT ResetFloat;
};

class UInterpTrackInstMove : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstMove, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FVector ResetLocation;
    FRotator ResetRotation;
    FMatrix InitialTM;
    FQuat InitialQuat;
};

class UInterpTrackInstSlomo : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstSlomo, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FLOAT OldTimeDilation;
};

class UInterpTrackInstSound : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstSound, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FLOAT LastUpdatePosition;
    class UAudioComponent* PlayAudioComp;
};

class UInterpTrackInstVectorMaterialParam : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstVectorMaterialParam, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    FVector ResetVector;
};

class UInterpTrackInstVectorProp : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstVectorProp, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void* VectorProp;
    FVector ResetVector;
};

class UInterpTrackMove : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackMove, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    FInterpCurveVector PosTrack{NoInit};
    FInterpCurveVector EulerTrack{NoInit};
    FName LookAtGroupName{NoInit};
    FLOAT LinCurveTension;
    FLOAT AngCurveTension;
    BITFIELD bUseQuatInterpolation : 1;
    BITFIELD bShowArrowAtKeys : 1;
    BITFIELD bDisableMovement : 1;
    BITFIELD bShowTranslationOnCurveEd : 1;
    BITFIELD bShowRotationOnCurveEd : 1;
    BITFIELD bHide3DTrack : 1;
    BITFIELD : 0;
    BYTE MoveFrame;
    BYTE RotMode;
};

class UInterpTrackSlomo : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackSlomo, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

};

class UInterpTrackSound : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackSound, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    TArray<FSoundTrackKey> Sounds{NoInit};
    BITFIELD bContinueSoundOnMatineeEnd : 1;
    BITFIELD bSuppressSubtitles : 1;
};

class UInterpTrackVectorMaterialParam : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackVectorMaterialParam, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    FName ParamName{NoInit};
};

class UInterpTrackVectorProp : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackVectorProp, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    FName PropertyName{NoInit};
};

class AInventory : public AActor
{
    DECLARE_CLASS(AInventory, AActor, UObject, 0x801, "Engine", "Engine")

    class AInventory* Inventory;
    class AInventoryManager* InvManager;
    FString ItemName{NoInit};
    BITFIELD bRenderOverlays : 1;
    BITFIELD bReceiveOwnerEvents : 1;
    BITFIELD bDropOnDeath : 1;
    BITFIELD bDelayedSpawn : 1;
    BITFIELD bPredictRespawns : 1;
    FLOAT RespawnTime;
    FLOAT MaxDesireability;
    FString PickupMessage{NoInit};
    class USoundCue* PickupSound;
    FString PickupForce{NoInit};
    class UClass* DroppedPickupClass;
    class UPrimitiveComponent* DroppedPickupMesh;
    class UPrimitiveComponent* PickupFactoryMesh;
};

class AInventoryManager : public AActor
{
    DECLARE_CLASS(AInventoryManager, AActor, UObject, 0x0, "Engine", "Engine")

    class AInventory* InventoryChain;
    class AWeapon* PendingWeapon;
    class AWeapon* LastAttemptedSwitchToWeapon;
    BITFIELD bMustHoldWeapon : 1;
    TArray<INT> PendingFire{NoInit};

    void execInventoryActors(FFrame& Stack, RESULT_DECL);
};

class AKActor : public ADynamicSMActor
{
    DECLARE_CLASS(AKActor, ADynamicSMActor, UObject, 0x800, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823bbda0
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
    DECLARE_CLASS(AKActorSpawnable, AKActor, UObject, 0x0, "Engine", "Engine")


    void execResetComponents(FFrame& Stack, RESULT_DECL);
};

class USkeletalMeshComponent : public UMeshComponent
{
    DECLARE_CLASS(USkeletalMeshComponent, UMeshComponent, UObject, 0x100, "Engine", "Engine")

    UAnimSequence* FindAnimSequence(FName sequence);
    // -1 when the mesh has no such bone
    INT MatchRefBone(FName boneName) const; // 823f18f0
    void BuildComposePriorityList(TArray<BYTE>& priorityList);
    void InitSkelControls();
    void InitAnimTree();
    class UMorphTarget* FindMorphTarget(FName morphName);
    FVector GetBoneLocation(FName boneName, INT space = 0); // 823f3eb0
    FQuat GetBoneQuaternion(FName boneName, INT space = 0); // 823f3ca8
    void AttachComponent(UActorComponent* component, FName boneName, FVector relativeLocation = FVector{}, FRotator relativeRotation = FRotator{}, FVector relativeScale = FVector{1.f, 1.f, 1.f}); // 823ecb10
    void DetachComponent(UActorComponent* component); // 823ece68
    void SetPhysicsAsset(class UPhysicsAsset* newPhysicsAsset); // 823f24c0
    void InitArticulated(UBOOL bFixed); // 0x1ac, 82416ed0
    void TermArticulated(void* scene); // 0x1b0, 82416fa0
    void InstanceAnimTree(class UAnimTree* animTree); // 823f27a0
    void UpdateParentBoneMap(); // 823f2808
    class USkelControlBase* FindSkelControl(FName controlName); // 823f2d00
    UBOOL GetSocketWorldLocationAndRotation(FName socketName, FVector& location, FRotator& rotation); // 823f2d58
    FName FindClosestBone(FVector testLocation, FVector* boneLocation = nullptr, FLOAT ignoreScale = -1.f); // 823f4928
    FMatrix CalcComponentToFrameMatrix(INT boneIndex, BYTE space, FName otherBoneName); // 823f5418
    class URB_BodyInstance* FindBodyInstanceNamed(FName boneName); // 823f5a20
    void UpdateSkelPose(FLOAT deltaTime, UBOOL bTickFaceFX); // 823f0520
    void InitClothSim(void* physScene); // 82417600
    void SetSkeletalMesh(class USkeletalMesh* newMesh, UBOOL bKeepSpaceBases = 0); // 823f1d40
    UBOOL PlayFaceFXAnim(class UFaceFXAnimSet* animSet, const FString& animName, const FString& groupName); // 823efe10
    void StopFaceFXAnim(); // 823effd0
    void SetFaceFXRegister(const FString& regName, FLOAT regVal, BYTE regOp, FLOAT interpDuration); // 823f0030
    void SetFaceFXRegisterEx(const FString& regName, BYTE regOp, FLOAT firstValue, FLOAT firstInterpDuration, FLOAT nextValue, FLOAT nextInterpDuration); // 823f0120
    void Attach() override; // 823ebcd8
    void Detach() override; // 823ec658
    void BeginPlay() override; // 823ebea0
    void Tick(FLOAT deltaTime) override; // 823ec880
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 823ecf10
    void SetTransformedToWorld() override; // 823ecf70
    void UpdateTransform() override; // 823ebf78
    void UpdateBounds() override; // 823f11b0
    UBOOL IsValidComponent() const override; // 823ed5f0
    class UMaterialInstance* GetElementMaterial(INT index) const override; // 823ecab0
    INT GetNumElements() const override; // 823eca90
    virtual UBOOL LegLineCheck(const FVector& start, const FVector& end, FVector& hitLocation, FVector& hitNormal); // 0x1b4, 823f10b0
    void TickAnimNodes(FLOAT deltaTime); // 823ec728
    void RecalcRequiredBones(INT lodIndex); // 823f02f8
    void ApplyRootMotion(FBoneAtom& motion, UBOOL bHasRootMotion, FLOAT deltaTime);
    void ComposeSkeleton(TArray<FBoneAtom>& atoms, const TArray<BYTE>& requiredBones); // 823ed7e0
    void UpdateFaceFX(TArray<FBoneAtom>& atoms, UBOOL bTickFaceFX); // 823ee668
    void BlendInPhysics(); // 82510458
    void UpdateRBBonesFromSpaceBases(UBOOL bMoveUnfixedBodies, UBOOL bTeleport); // 82510678
    void UpdateRBJointMotors(); // 825109f0
    void ApplySkelControl(class USkelControlBase* control, INT boneIndex, TArray<FBoneAtom>& atoms);
    FMatrix GetBoneMatrix(INT boneIndex) const; // 823f14c8
    FVector GetBoneAxis(FName boneName, BYTE axis); // 823f4068
    class USkeletalMesh* SkeletalMesh;
    class UAnimTree* AnimTreeTemplate;
    class UAnimNode* Animations;
    TArray<class UAnimNode*> AnimTickArray{NoInit};
    class UPhysicsAsset* PhysicsAsset;
    class UPhysicsAssetInstance* PhysicsAssetInstance;
    FLOAT PhysicsWeight;
    void* MeshObject;
    FColor WireframeColor;
    TArray<FMatrix> SpaceBases{NoInit};
    TArray<FBoneAtom> LocalAtoms{NoInit};
    TArray<BYTE> RequiredBones{NoInit};
    class USkeletalMeshComponent* ParentAnimComponent;
    TArray<INT> ParentBoneMap{NoInit};
    TArray<class UAnimSet*> AnimSets{NoInit};
    TArray<class UMorphTargetSet*> MorphSets{NoInit};
    TArray<FActiveMorph> ActiveMorphs{NoInit};
    TArray<FAttachment> Attachments{NoInit};
    TArray<BYTE> SkelControlIndex{NoInit};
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
    TArray<FVector> ClothMeshPosData{NoInit};
    TArray<FVector> ClothMeshNormalData{NoInit};
    TArray<INT> ClothMeshIndexData{NoInit};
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
    DECLARE_CLASS(AKAsset, AActor, UObject, 0x800, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 8245cbd8
    class USkeletalMeshComponent* SkeletalMeshComponent;
    BITFIELD bDamageAppliesImpulse : 1;
    BITFIELD bWakeOnLevelStart : 1;
    BITFIELD bBlockPawns : 1;
    BITFIELD bTempRep : 1;
    class USkeletalMesh* ReplicatedMesh;
    FReplicatedHitImpulse RepHitImpulse{NoInit};
    BYTE OldImpulseCount;
    FRigidBodyState RigidBodyStates[16];

    void execSetAssetPhysicsState(FFrame& Stack, RESULT_DECL);
    void execGetAssetPhysicsState(FFrame& Stack, RESULT_DECL);
};

class ULadderReachSpec : public UReachSpec
{
    DECLARE_CLASS(ULadderReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class ALadderVolume : public APhysicsVolume
{
    DECLARE_CLASS(ALadderVolume, APhysicsVolume, UObject, 0x0, "Engine", "Engine")

    FName ClimbingAnimation{NoInit};
    FName TopAnimation{NoInit};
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
    DECLARE_CLASS(AZoneInfo, AInfo, UObject, 0x0, "Engine", "Engine")

    FLOAT KillZ;
    FLOAT SoftKill;
    class UClass* KillZDamageType;
    BITFIELD bSoftKillZ : 1;
};

class ULevelStreaming : public UObject
{
    DECLARE_CLASS(ULevelStreaming, UObject, UObject, 0x1, "Engine", "Engine")

    FName PackageName{NoInit};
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
    TArray<class ALevelStreamingVolume*> EditorStreamingVolumes{NoInit};
    FLOAT MinTimeBetweenVolumeUnloadRequests;
    FLOAT LastVolumeUnloadRequestTime;
};

class ULevelStreamingDistance : public ULevelStreaming
{
    DECLARE_CLASS(ULevelStreamingDistance, ULevelStreaming, UObject, 0x0, "Engine", "Engine")

    FVector Origin;
    FLOAT MaxDistance;
};

class ULevelStreamingKismet : public ULevelStreaming
{
    DECLARE_CLASS(ULevelStreamingKismet, ULevelStreaming, UObject, 0x0, "Engine", "Engine")

    BITFIELD bShouldBeLoaded : 1;
    BITFIELD bShouldBeVisible : 1;
};

class ULevelStreamingPersistent : public ULevelStreaming
{
    DECLARE_CLASS(ULevelStreamingPersistent, ULevelStreaming, UObject, 0x8, "Engine", "Engine")

};

class ALevelStreamingVolume : public AVolume
{
    DECLARE_CLASS(ALevelStreamingVolume, AVolume, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<class ULevelStreaming*> StreamingLevels{NoInit};
    BITFIELD bEditorPreVisOnly : 1;
    BITFIELD bDisabled : 1;
    BITFIELD bMakeVisibleAfterLoad : 1;
    BITFIELD : 0;
    BYTE Usage;
};

class ULevelSummary : public UObject
{
    DECLARE_CLASS(ULevelSummary, UObject, UObject, 0x0, "Engine", "Engine")

    FString Title{NoInit};
    FString Author{NoInit};
    INT IdealPlayerCount;
};

class ALiftCenter : public ANavigationPoint
{
    DECLARE_CLASS(ALiftCenter, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    class AInterpActor* MyLift;
    FLOAT MaxDist2D;
    FVector LiftOffset;
    BITFIELD bJumpLift : 1;
    FLOAT CollisionHeight;
    class ATrigger* LiftTrigger;
};

class ALiftExit : public ANavigationPoint
{
    DECLARE_CLASS(ALiftExit, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    class ALiftCenter* MyLiftCenter;
    BITFIELD bExitOnly : 1;
};

class ULightFunction : public UObject
{
    DECLARE_CLASS(ULightFunction, UObject, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstance* SourceMaterial;
    FVector Scale;
};

class ALightVolume : public AVolume
{
    DECLARE_CLASS(ALightVolume, AVolume, UObject, 0x0, "Engine", "Engine")

};

class ULineBatchComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(ULineBatchComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    void* FPrimitiveDrawInterfaceVfTable;
    void* FPrimitiveDrawInterfaceView;
    TArray<void*> BatchedLines{NoInit};
    FLOAT DefaultLifeTime;
};

class UPlayer : public UObject
{
    DECLARE_CLASS(UPlayer, UObject, UObject, 0xc, "Engine", "Engine")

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
    DECLARE_CLASS(ULocalPlayer, UPlayer, UEngine, 0xc, "Engine", "Engine")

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

    void execGetActorVisibility(FFrame& Stack, RESULT_DECL);
    void execSendSplitJoin(FFrame& Stack, RESULT_DECL);
    void execSpawnPlayActor(FFrame& Stack, RESULT_DECL);
};

class UMantleReachSpec : public UForcedReachSpec
{
    DECLARE_CLASS(UMantleReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UMaterialEffect : public UPostProcessEffect
{
    DECLARE_CLASS(UMaterialEffect, UPostProcessEffect, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstance* Material;
};

class UMaterialExpression : public UObject
{
    DECLARE_CLASS(UMaterialExpression, UObject, UMaterial, 0x1, "Engine", "Engine")

    INT EditorX;
    INT EditorY;
    BITFIELD bRealtimePreview : 1;
    class UMaterialExpressionCompound* Compound;
    FString Desc{NoInit};
};

class UMaterialExpressionAbs : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionAbs, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
};

class UMaterialExpressionAdd : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionAdd, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionAppendVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionAppendVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionBumpOffset : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionBumpOffset, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Coordinate;
    FExpressionInput Height;
    FLOAT HeightRatio;
    FLOAT ReferencePlane;
};

class UMaterialExpressionCameraVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCameraVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionCeil : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCeil, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
};

class UMaterialExpressionClamp : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionClamp, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
    FExpressionInput Min;
    FExpressionInput Max;
};

class UMaterialExpressionComment : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionComment, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT PosX;
    INT PosY;
    INT SizeX;
    INT SizeY;
    FString Text{NoInit};
};

class UMaterialExpressionComponentMask : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionComponentMask, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
    BITFIELD R : 1;
    BITFIELD G : 1;
    BITFIELD B : 1;
    BITFIELD A : 1;
};

class UMaterialExpressionCompound : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCompound, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    TArray<class UMaterialExpression*> MaterialExpressions{NoInit};
    FString Caption{NoInit};
    BITFIELD bExpanded : 1;
};

class UMaterialExpressionConstant : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FLOAT R;
};

class UMaterialExpressionConstant2Vector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant2Vector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FLOAT R;
    FLOAT G;
};

class UMaterialExpressionConstant3Vector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant3Vector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FLOAT R;
    FLOAT G;
    FLOAT B;
};

class UMaterialExpressionConstant4Vector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant4Vector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FLOAT R;
    FLOAT G;
    FLOAT B;
    FLOAT A;
};

class UMaterialExpressionCosine : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCosine, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
    FLOAT Period;
};

class UMaterialExpressionCrossProduct : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCrossProduct, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionTextureSample : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTextureSample, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    class UTexture* Texture;
    FExpressionInput Coordinates;
};

class UMaterialExpressionDepthBiasBlend : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionDepthBiasBlend, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput Bias;
};

class UMaterialExpressionDepthBiasedAlpha : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDepthBiasedAlpha, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput Alpha;
    FExpressionInput Bias;
};

class UMaterialExpressionDepthBiasedBlend : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDepthBiasedBlend, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput RGB;
    FExpressionInput Alpha;
    FExpressionInput Bias;
};

class UMaterialExpressionDesaturation : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDesaturation, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
    FExpressionInput Percent;
    FLinearColor LuminanceFactors;
};

class UMaterialExpressionDestColor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDestColor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionDestDepth : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDestDepth, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD bNormalize : 1;
};

class UMaterialExpressionDivide : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDivide, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionDotProduct : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDotProduct, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionFlipBookSample : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionFlipBookSample, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionFloor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionFloor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
};

class UMaterialExpressionFrac : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionFrac, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
};

class UMaterialExpressionFresnel : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionFresnel, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FLOAT Exponent;
    FExpressionInput Normal;
};

class UMaterialExpressionIf : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionIf, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
    FExpressionInput AGreaterThanB;
    FExpressionInput AEqualsB;
    FExpressionInput ALessThanB;
};

class UMaterialExpressionLightVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionLightVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionLinearInterpolate : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionLinearInterpolate, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
    FExpressionInput Alpha;
};

class UMaterialExpressionMeshEmitterVertexColor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionMeshEmitterVertexColor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionMeshSubUV : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionMeshSubUV, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionMultiply : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionMultiply, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionNormalize : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionNormalize, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput VectorInput;
};

class UMaterialExpressionOneMinus : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionOneMinus, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
};

class UMaterialExpressionPanner : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionPanner, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Coordinate;
    FExpressionInput Time;
    FLOAT SpeedX;
    FLOAT SpeedY;
};

class UMaterialExpressionParticleSubUV : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionParticleSubUV, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionPixelDepth : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionPixelDepth, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD bNormalize : 1;
};

class UMaterialExpressionPower : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionPower, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Base;
    FExpressionInput Exponent;
};

class UMaterialExpressionReflectionVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionReflectionVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionRotator : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionRotator, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Coordinate;
    FExpressionInput Time;
    FLOAT CenterX;
    FLOAT CenterY;
    FLOAT Speed;
};

class UMaterialExpressionScalarParameter : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionScalarParameter, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FName ParameterName{NoInit};
    FLOAT DefaultValue;
};

class UMaterialExpressionSceneDepth : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSceneDepth, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Coordinates;
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionSceneTexture : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSceneTexture, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Coordinates;
    BYTE SceneTextureType;
};

class UMaterialExpressionScreenPosition : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionScreenPosition, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD ScreenAlign : 1;
};

class UMaterialExpressionSine : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSine, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
    FLOAT Period;
};

class UMaterialExpressionSquareRoot : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSquareRoot, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
};

class UMaterialExpressionSubtract : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSubtract, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionTextureCoordinate : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTextureCoordinate, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT CoordinateIndex;
    FLOAT Tiling;
};

class UMaterialExpressionTextureSampleParameter : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameter, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    FName ParameterName{NoInit};
};

class UMaterialExpressionTextureSampleParameter2D : public UMaterialExpressionTextureSampleParameter
{
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameter2D, UMaterialExpressionTextureSampleParameter, UMaterial, 0x0, "Engine", "Engine")

};

class UTextureCube : public UTexture
{
    DECLARE_CLASS(UTextureCube, UTexture, UObject, 0x0, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82542118
    void Serialize(FArchive& ar) override;
    FLOAT GetSurfaceWidth() const override;
    FLOAT GetSurfaceHeight() const override;
    class UTexture2D* GetFace(INT face) const;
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
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameterCube, UMaterialExpressionTextureSampleParameter, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionTextureSampleParameterMovie : public UMaterialExpressionTextureSampleParameter
{
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameterMovie, UMaterialExpressionTextureSampleParameter, UMaterial, 0x0, "Engine", "Engine")

};

class UMaterialExpressionTime : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTime, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    BITFIELD bIgnorePause : 1;
};

class UMaterialExpressionTransform : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTransform, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FExpressionInput Input;
    BYTE TransformType;
};

class UMaterialExpressionVectorParameter : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionVectorParameter, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FName ParameterName{NoInit};
    FLinearColor DefaultValue;
};

class UMaterialExpressionVertexColor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionVertexColor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

};

class AMaterialInstanceActor : public AActor
{
    DECLARE_CLASS(AMaterialInstanceActor, AActor, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstanceConstant* MatInst;
};

class UMaterialInstanceConstant : public UMaterialInstance
{
    DECLARE_CLASS(UMaterialInstanceConstant, UMaterialInstance, UObject, 0x0, "Engine", "Engine")

    class UPhysicalMaterial* PhysMaterial;
    class UMaterialInstance* Parent;
    TArray<FVectorParameterValue> VectorParameterValues{NoInit};
    TArray<FScalarParameterValue> ScalarParameterValues{NoInit};
    TArray<FTextureParameterValue> TextureParameterValues{NoInit};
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
    DECLARE_CLASS(AMatineeActor, AActor, UObject, 0x800, "Engine", "Engine")

    class USeqAct_Interp* InterpAction;
    BITFIELD bIsPlaying : 1;
    BITFIELD bReversePlayback : 1;
    BITFIELD bPaused : 1;
    FLOAT PlayRate;
    FLOAT Position;
};

class UPrimitiveComponentFactory : public UObject
{
    DECLARE_CLASS(UPrimitiveComponentFactory, UObject, UObject, 0x1, "Engine", "Engine")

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
    DECLARE_CLASS(UMeshComponentFactory, UPrimitiveComponentFactory, UObject, 0x1, "Engine", "Engine")

    TArray<class UMaterialInstance*> Materials{NoInit};
};

class UModelComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UModelComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    class UObject* Model;
    INT ZoneIndex;
    INT ComponentIndex;
    TArray<void*> Nodes{NoInit};
    TArray<void*> Edges{NoInit};
    TArray<void*> Elements{NoInit};
};

class UMorphNodeBase : public UObject
{
    DECLARE_CLASS(UMorphNodeBase, UObject, UObject, 0x1, "Engine", "Engine")

    virtual void GetActiveMorphs(TArray<FActiveMorph>& morphs) {} // 0xc8
    virtual void InitMorphNode(USkeletalMeshComponent* component); // 0xcc, 824ee2f0
    virtual void GetNodes(TArray<UMorphNodeBase*>& nodes); // 0xd0, 824ee2f8
    virtual FIntPoint GetConnectionLocation(INT connType, INT connIndex); // 0xd8, 824ee328
    virtual FLOAT GetSliderPosition() { return 0.f; } // 0xdc
    virtual void HandleSliderMove(FLOAT newValue) {} // 0xe0
    static constexpr INT ConnectorOffset = 10;
    FName NodeName{NoInit};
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
    DECLARE_CLASS(UMorphNodePose, UMorphNodeBase, UObject, 0x0, "Engine", "Engine")

    void GetActiveMorphs(TArray<FActiveMorph>& morphs) override;
    void InitMorphNode(USkeletalMeshComponent* component) override;
    void PostEditChange(UProperty* property) override;
    void SetMorphTarget(FName morphName);
    class UMorphTarget* Target;
    FName MorphName{NoInit};

    void execSetMorphTarget(FFrame& Stack, RESULT_DECL);
};

class UMorphNodeWeightBase : public UMorphNodeBase
{
    DECLARE_CLASS(UMorphNodeWeightBase, UMorphNodeBase, UObject, 0x1, "Engine", "Engine")

    void GetNodes(TArray<UMorphNodeBase*>& nodes) override;
    FIntPoint GetConnectionLocation(INT connType, INT connIndex) override;
    TArray<FMorphNodeConn> NodeConns{NoInit};
};

class UMorphNodeWeight : public UMorphNodeWeightBase
{
    DECLARE_CLASS(UMorphNodeWeight, UMorphNodeWeightBase, UObject, 0x0, "Engine", "Engine")

    void GetActiveMorphs(TArray<FActiveMorph>& morphs) override;
    FLOAT GetSliderPosition() override;
    void HandleSliderMove(FLOAT newValue) override;
    virtual void SetNodeWeight(FLOAT newWeight); // 0xe4, 824eee98
    FLOAT NodeWeight;

    void execSetNodeWeight(FFrame& Stack, RESULT_DECL);
};

class UMorphTarget : public UObject
{
    DECLARE_CLASS(UMorphTarget, UObject, UObject, 0x140, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<INT> MorphLODModels{NoInit};
};

class UMorphTargetSet : public UObject
{
    DECLARE_CLASS(UMorphTargetSet, UObject, UObject, 0x0, "Engine", "Engine")

    class UMorphTarget* FindMorphTarget(FName morphName);
    virtual FString GetDesc(); // 0x7c, 824ee1d8
    TArray<class UMorphTarget*> Targets{NoInit};
    class USkeletalMesh* BaseSkelMesh;

    void execFindMorphTarget(FFrame& Stack, RESULT_DECL);
};

class UMorphWeightSequence : public UObject
{
    DECLARE_CLASS(UMorphWeightSequence, UObject, UObject, 0x0, "Engine", "Engine")

};

class UMotionBlurEffect : public UPostProcessEffect
{
    DECLARE_CLASS(UMotionBlurEffect, UPostProcessEffect, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxVelocity;
    FLOAT MotionBlurAmount;
    FLOAT CameraRotationThreshold;
    FLOAT CameraTranslationThreshold;
};

class UMultiFont : public UFont
{
    DECLARE_CLASS(UMultiFont, UFont, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<FLOAT> ResolutionTestTable{NoInit};

    void execGetResolutionTestTableIndex(FFrame& Stack, RESULT_DECL);
};

class AMutator : public AInfo
{
    DECLARE_CLASS(AMutator, AInfo, UObject, 0x0, "Engine", "Engine")

    class AMutator* NextMutator;
    class UClass* DefaultWeapon;
    FString DefaultWeaponName{NoInit};
    FString GroupName{NoInit};
    FString FriendlyName{NoInit};
    FString Description{NoInit};
    BITFIELD bUserAdded : 1;
};

class ANote : public AActor
{
    DECLARE_CLASS(ANote, AActor, UObject, 0x0, "Engine", "Engine")

    FString Text{NoInit};
};

class AObjective : public ANavigationPoint
{
    DECLARE_CLASS(AObjective, ANavigationPoint, UObject, 0x1, "Engine", "Engine")

};

class UObjectReferencer : public UObject
{
    DECLARE_CLASS(UObjectReferencer, UObject, UObject, 0x0, "Engine", "Engine")

    TArray<class UObject*> ReferencedObjects{NoInit};
};

class UOnlineSubsystem : public UObject
{
    DECLARE_CLASS(UOnlineSubsystem, UObject, UObject, 0x1, "Engine", "Engine")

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
    DECLARE_CLASS(USettings, UObject, UObject, 0x1, "Engine", "Engine")

    TArray<FLocalizedStringSetting> LocalizedSettings{NoInit};
    TArray<FSettingsProperty> Properties{NoInit};
    TArray<FLocalizedStringSettingMetaData> LocalizedSettingsMappings{NoInit};
    TArray<FSettingsPropertyPropertyMetaData> PropertyMappings{NoInit};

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
    void execGetStringSettingValueByName(FFrame& Stack, RESULT_DECL);
};

class UOnlineGameSearch : public USettings
{
    DECLARE_CLASS(UOnlineGameSearch, USettings, UObject, 0x0, "Engine", "Engine")

    INT MaxSearchResults;
    FLocalizedStringSetting Query;
    BITFIELD bIsLanQuery : 1;
    BITFIELD bUsesArbitration : 1;
    BITFIELD bIsSearchInProgress : 1;
    class UClass* GameSettingsClass;
    TArray<FOnlineGameSearchResult> Results{NoInit};
};

class UOnlineGameSettings : public USettings
{
    DECLARE_CLASS(UOnlineGameSettings, USettings, UObject, 0x0, "Engine", "Engine")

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
    FString OwningPlayerName{NoInit};
    FUniqueNetId OwningPlayerId;
    INT PingInMs;
};

class UOnlineProfileSettings : public UObject
{
    DECLARE_CLASS(UOnlineProfileSettings, UObject, UObject, 0x0, "Engine", "Engine")

    INT VersionNumber;
    TArray<INT> ProfileSettingIds{NoInit};
    TArray<FOnlineProfileSetting> ProfileSettings{NoInit};
    TArray<FOnlineProfileSetting> DefaultSettings{NoInit};
    TArray<FIdToStringMapping> OwnerMappings{NoInit};
    TArray<FOnlineProfileSettingMetaData> ProfileMappings{NoInit};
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
    DECLARE_CLASS(UOnlineStats, UObject, UObject, 0x1, "Engine", "Engine")

    TArray<FStringIdToStringMapping> ViewIdMappings{NoInit};

    void execGetViewName(FFrame& Stack, RESULT_DECL);
    void execGetViewId(FFrame& Stack, RESULT_DECL);
};

class UOnlineStatsRead : public UOnlineStats
{
    DECLARE_CLASS(UOnlineStatsRead, UOnlineStats, UObject, 0x1, "Engine", "Engine")

    INT ViewId;
    TArray<INT> ColumnIds{NoInit};
    INT TotalRowsInView;
    TArray<FOnlineStatsRow> Rows{NoInit};
    TArray<FColumnMetaData> ColumnMappings{NoInit};
    FScriptDelegate __OnStatsReadComplete__Delegate{NoInit};
};

class UOnlineStatsWrite : public UOnlineStats
{
    DECLARE_CLASS(UOnlineStatsWrite, UOnlineStats, UObject, 0x1, "Engine", "Engine")

    TArray<FStringIdToStringMapping> StatMappings{NoInit};
    TArray<FSettingsProperty> Properties{NoInit};
    TArray<INT> ViewIds{NoInit};
    TArray<INT> ArbitratedViewIds{NoInit};
    INT RatingId;
    FScriptDelegate __OnStatsWriteComplete__Delegate{NoInit};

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
    DECLARE_CLASS(UParticleEmitterInstance, UObject, UObject, 0x1, "Engine", "Engine")

};

class UParticleBeam2EmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleBeam2EmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleBeamEmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleBeamEmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleDataManager : public UObject
{
    DECLARE_CLASS(UParticleDataManager, UObject, UObject, 0x0, "Engine", "Engine")

};

class UParticleEmitter : public UObject
{
    DECLARE_CLASS(UParticleEmitter, UObject, UObject, 0x1, "Engine", "Engine")

    FName EmitterName{NoInit};
    BITFIELD UseLocalSpace : 1;
    BITFIELD KillOnDeactivate : 1;
    BITFIELD bKillOnCompleted : 1;
    BITFIELD ScaleUV : 1;
    BITFIELD DirectUV : 1;
    BITFIELD bEnabled : 1;
    BITFIELD ConvertedModules : 1;
    FRawDistributionFloat SpawnRate{NoInit};
    FLOAT EmitterDuration;
    INT EmitterLoops;
    class UParticleModuleRequired* RequiredModule;
    BYTE ParticleBurstMethod;
    BYTE InterpolationMethod;
    BYTE EmitterRenderMode;
    TArray<FParticleBurst> BurstList{NoInit};
    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    FLOAT RandomImageTime;
    INT RandomImageChanges;
    INT SubUVDataOffset;
    FColor EmitterEditorColor;
    TArray<class UParticleLODLevel*> LODLevels{NoInit};
    TArray<class UParticleModule*> Modules{NoInit};
    class UParticleModule* TypeDataModule;
    TArray<class UParticleModule*> SpawnModules{NoInit};
    TArray<class UParticleModule*> UpdateModules{NoInit};
    INT PeakActiveParticles;
    TArray<FLOAT> LODSpawnRatios{NoInit};
    INT InitialAllocationCount;
};

class UParticleLODLevel : public UObject
{
    DECLARE_CLASS(UParticleLODLevel, UObject, UObject, 0x0, "Engine", "Engine")

    INT Level;
    INT LevelSetting;
    BITFIELD bEnabled : 1;
    BITFIELD ConvertedModules : 1;
    class UParticleModuleRequired* RequiredModule;
    TArray<class UParticleModule*> Modules{NoInit};
    class UParticleModule* TypeDataModule;
    TArray<class UParticleModule*> SpawnModules{NoInit};
    TArray<class UParticleModule*> UpdateModules{NoInit};
    INT PeakActiveParticles;
};

class UParticleMeshEmitter : public UParticleEmitter
{
    DECLARE_CLASS(UParticleMeshEmitter, UParticleEmitter, UObject, 0x0, "Engine", "Engine")

};

class UParticleMeshEmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleMeshEmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleModule : public UObject
{
    DECLARE_CLASS(UParticleModule, UObject, UObject, 0x1, "Engine", "Engine")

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
    DECLARE_CLASS(UParticleModuleAccelerationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleAcceleration : public UParticleModuleAccelerationBase
{
    DECLARE_CLASS(UParticleModuleAcceleration, UParticleModuleAccelerationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector Acceleration{NoInit};
};

class UParticleModuleAccelerationOverLifetime : public UParticleModuleAccelerationBase
{
    DECLARE_CLASS(UParticleModuleAccelerationOverLifetime, UParticleModuleAccelerationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector AccelOverLife{NoInit};
};

class UParticleModuleAttractorBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleAttractorBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleAttractorLine : public UParticleModuleAttractorBase
{
    DECLARE_CLASS(UParticleModuleAttractorLine, UParticleModuleAttractorBase, UObject, 0x0, "Engine", "Engine")

    FVector EndPoint0;
    FVector EndPoint1;
    FRawDistributionFloat Range{NoInit};
    FRawDistributionFloat Strength{NoInit};
};

class UParticleModuleAttractorParticle : public UParticleModuleAttractorBase
{
    DECLARE_CLASS(UParticleModuleAttractorParticle, UParticleModuleAttractorBase, UObject, 0x0, "Engine", "Engine")

    FName EmitterName{NoInit};
    FRawDistributionFloat Range{NoInit};
    BITFIELD bStrengthByDistance : 1;
    BITFIELD bAffectBaseVelocity : 1;
    BITFIELD bRenewSource : 1;
    BITFIELD bInheritSourceVel : 1;
    FRawDistributionFloat Strength{NoInit};
    BYTE SelectionMethod;
    INT LastSelIndex;
};

class UParticleModuleAttractorPoint : public UParticleModuleAttractorBase
{
    DECLARE_CLASS(UParticleModuleAttractorPoint, UParticleModuleAttractorBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector Position{NoInit};
    FRawDistributionFloat Range{NoInit};
    FRawDistributionFloat Strength{NoInit};
    BITFIELD StrengthByDistance : 1;
    BITFIELD bAffectBaseVelocity : 1;
    BITFIELD bOverrideVelocity : 1;
};

class UParticleModuleBeamBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleBeamBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleBeamNoise : public UParticleModuleBeamBase
{
    DECLARE_CLASS(UParticleModuleBeamNoise, UParticleModuleBeamBase, UObject, 0x0, "Engine", "Engine")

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
    FRawDistributionVector NoiseRange{NoInit};
    FRawDistributionFloat NoiseRangeScale{NoInit};
    FRawDistributionVector NoiseSpeed{NoInit};
    FLOAT NoiseLockRadius;
    FLOAT NoiseLockTime;
    FLOAT NoiseTension;
    FRawDistributionFloat NoiseTangentStrength{NoInit};
    INT NoiseTessellation;
};

class UParticleModuleBeamSource : public UParticleModuleBeamBase
{
    DECLARE_CLASS(UParticleModuleBeamSource, UParticleModuleBeamBase, UObject, 0x0, "Engine", "Engine")

    BYTE SourceMethod;
    BYTE SourceTangentMethod;
    FName SourceName{NoInit};
    BITFIELD bSourceAbsolute : 1;
    BITFIELD bLockSource : 1;
    BITFIELD bLockSourceTangent : 1;
    BITFIELD bLockSourceStength : 1;
    FRawDistributionVector Source{NoInit};
    FRawDistributionVector SourceTangent{NoInit};
    FRawDistributionFloat SourceStrength{NoInit};
};

class UParticleModuleBeamTarget : public UParticleModuleBeamBase
{
    DECLARE_CLASS(UParticleModuleBeamTarget, UParticleModuleBeamBase, UObject, 0x0, "Engine", "Engine")

    BYTE TargetMethod;
    BYTE TargetTangentMethod;
    FName TargetName{NoInit};
    FRawDistributionVector Target{NoInit};
    BITFIELD bTargetAbsolute : 1;
    BITFIELD bLockTarget : 1;
    BITFIELD bLockTargetTangent : 1;
    BITFIELD bLockTargetStength : 1;
    FRawDistributionVector TargetTangent{NoInit};
    FRawDistributionFloat TargetStrength{NoInit};
    FLOAT LockRadius;
};

class UParticleModuleCollisionBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleCollisionBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleCollision : public UParticleModuleCollisionBase
{
    DECLARE_CLASS(UParticleModuleCollision, UParticleModuleCollisionBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector DampingFactor{NoInit};
    FRawDistributionVector DampingFactorRotation{NoInit};
    FRawDistributionFloat MaxCollisions{NoInit};
    BYTE CollisionCompletionOption;
    BITFIELD : 0;
    BITFIELD bApplyPhysics : 1;
    BITFIELD bPawnsDoNotDecrementCount : 1;
    BITFIELD bOnlyVerticalNormalsDecrementCount : 1;
    FRawDistributionFloat ParticleMass{NoInit};
    FLOAT VerticalFudgeFactor;
};

class UParticleModuleColorBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleColorBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleColor : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColor, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector StartColor{NoInit};
    FRawDistributionFloat StartAlpha{NoInit};
    BITFIELD bClampAlpha : 1;
};

class UParticleModuleColorByParameter : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColorByParameter, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    FName ColorParam{NoInit};
    FColor DefaultColor;
};

class UParticleModuleColorOverLife : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColorOverLife, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
    BITFIELD bClampAlpha : 1;
};

class UParticleModuleColorScaleOverLife : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColorScaleOverLife, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector ColorScaleOverLife{NoInit};
    FRawDistributionFloat AlphaScaleOverLife{NoInit};
    BITFIELD bEmitterTime : 1;
};

class UParticleModuleLifetimeBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleLifetimeBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleLifetime : public UParticleModuleLifetimeBase
{
    DECLARE_CLASS(UParticleModuleLifetime, UParticleModuleLifetimeBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
};

class UParticleModuleLocationBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleLocationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleLocation : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocation, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector StartLocation{NoInit};
};

class UParticleModuleLocationDirect : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationDirect, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector Location{NoInit};
    FRawDistributionVector LocationOffset{NoInit};
    FRawDistributionVector ScaleFactor{NoInit};
    FRawDistributionVector Direction{NoInit};
};

class UParticleModuleLocationEmitter : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationEmitter, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    FName EmitterName{NoInit};
    BYTE SelectionMethod;
    BITFIELD : 0;
    BITFIELD InheritSourceVelocity : 1;
    BITFIELD bInheritSourceRotation : 1;
    FLOAT InheritSourceVelocityScale;
    FLOAT InheritSourceRotationScale;
};

class UParticleModuleLocationEmitterDirect : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationEmitterDirect, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    FName EmitterName{NoInit};
};

class UParticleModuleLocationPrimitiveBase : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationPrimitiveBase, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    BITFIELD Positive_X : 1;
    BITFIELD Positive_Y : 1;
    BITFIELD Positive_Z : 1;
    BITFIELD Negative_X : 1;
    BITFIELD Negative_Y : 1;
    BITFIELD Negative_Z : 1;
    BITFIELD SurfaceOnly : 1;
    BITFIELD Velocity : 1;
    FRawDistributionFloat VelocityScale{NoInit};
    FRawDistributionVector StartLocation{NoInit};
};

class UParticleModuleLocationPrimitiveCylinder : public UParticleModuleLocationPrimitiveBase
{
    DECLARE_CLASS(UParticleModuleLocationPrimitiveCylinder, UParticleModuleLocationPrimitiveBase, UObject, 0x0, "Engine", "Engine")

    BITFIELD RadialVelocity : 1;
    FRawDistributionFloat StartRadius{NoInit};
    FRawDistributionFloat StartHeight{NoInit};
    BYTE HeightAxis;
};

class UParticleModuleLocationPrimitiveSphere : public UParticleModuleLocationPrimitiveBase
{
    DECLARE_CLASS(UParticleModuleLocationPrimitiveSphere, UParticleModuleLocationPrimitiveBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat StartRadius{NoInit};
};

class UParticleModuleRotationBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleRotationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleMeshRotation : public UParticleModuleRotationBase
{
    DECLARE_CLASS(UParticleModuleMeshRotation, UParticleModuleRotationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector StartRotation{NoInit};
    BITFIELD bInheritParent : 1;
};

class UParticleModuleRotationRateBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleRotationRateBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleMeshRotationRate : public UParticleModuleRotationRateBase
{
    DECLARE_CLASS(UParticleModuleMeshRotationRate, UParticleModuleRotationRateBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector StartRotationRate{NoInit};
};

class UParticleModuleOrientationBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleOrientationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleOrientationAxisLock : public UParticleModuleOrientationBase
{
    DECLARE_CLASS(UParticleModuleOrientationAxisLock, UParticleModuleOrientationBase, UObject, 0x0, "Engine", "Engine")

    BYTE LockAxisFlags;
};

class UParticleModuleRequired : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleRequired, UParticleModule, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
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
    FRawDistributionFloat SpawnRate{NoInit};
    BYTE ParticleBurstMethod;
    BYTE InterpolationMethod;
    BYTE EmitterRenderMode;
    TArray<FParticleBurst> BurstList{NoInit};
    FLOAT EmitterDelay;
    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    FLOAT RandomImageTime;
    INT RandomImageChanges;
    FColor EmitterEditorColor;
};

class UParticleModuleRotation : public UParticleModuleRotationBase
{
    DECLARE_CLASS(UParticleModuleRotation, UParticleModuleRotationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat StartRotation{NoInit};
};

class UParticleModuleRotationOverLifetime : public UParticleModuleRotationBase
{
    DECLARE_CLASS(UParticleModuleRotationOverLifetime, UParticleModuleRotationBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat RotationOverLife{NoInit};
    BITFIELD Scale : 1;
};

class UParticleModuleRotationRate : public UParticleModuleRotationRateBase
{
    DECLARE_CLASS(UParticleModuleRotationRate, UParticleModuleRotationRateBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat StartRotationRate{NoInit};
};

class UParticleModuleRotationRateMultiplyLife : public UParticleModuleRotationRateBase
{
    DECLARE_CLASS(UParticleModuleRotationRateMultiplyLife, UParticleModuleRotationRateBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat LifeMultiplier{NoInit};
};

class UParticleModuleSizeBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleSizeBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleSize : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSize, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector StartSize{NoInit};
};

class UParticleModuleSizeMultiplyLife : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSizeMultiplyLife, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector LifeMultiplier{NoInit};
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
};

class UParticleModuleSizeMultiplyVelocity : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSizeMultiplyVelocity, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector VelocityMultiplier{NoInit};
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
};

class UParticleModuleSizeScale : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSizeScale, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector SizeScale{NoInit};
    BITFIELD EnableX : 1;
    BITFIELD EnableY : 1;
    BITFIELD EnableZ : 1;
};

class UParticleModuleSubUVBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleSubUVBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleSubUV : public UParticleModuleSubUVBase
{
    DECLARE_CLASS(UParticleModuleSubUV, UParticleModuleSubUVBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat SubImageIndex{NoInit};
};

class UParticleModuleSubUVDirect : public UParticleModuleSubUVBase
{
    DECLARE_CLASS(UParticleModuleSubUVDirect, UParticleModuleSubUVBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector SubUVPosition{NoInit};
    FRawDistributionVector SubUVSize{NoInit};
};

class UParticleModuleSubUVSelect : public UParticleModuleSubUVBase
{
    DECLARE_CLASS(UParticleModuleSubUVSelect, UParticleModuleSubUVBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector SubImageSelect{NoInit};
};

class UParticleModuleTrailBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleTrailBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleTrailSource : public UParticleModuleTrailBase
{
    DECLARE_CLASS(UParticleModuleTrailSource, UParticleModuleTrailBase, UObject, 0x0, "Engine", "Engine")

    BYTE SourceMethod;
    BYTE SelectionMethod;
    FName SourceName{NoInit};
    FRawDistributionFloat SourceStrength{NoInit};
    BITFIELD bLockSourceStength : 1;
    BITFIELD bInheritRotation : 1;
    INT SourceOffsetCount;
    TArray<FVector> SourceOffsetDefaults{NoInit};
};

class UParticleModuleTrailSpawn : public UParticleModuleTrailBase
{
    DECLARE_CLASS(UParticleModuleTrailSpawn, UParticleModuleTrailBase, UObject, 0x0, "Engine", "Engine")

    BYTE SpawnMethod;
    class UDistributionFloat* SpawnVelocity;
    FLOAT VelocityScale;
    class UDistributionVector* SpawnDistance;
    class UDistributionFloatParticleParameter* SpawnDistanceMap;
    FLOAT MinSpawnVelocity;
};

class UParticleModuleTrailTaper : public UParticleModuleTrailBase
{
    DECLARE_CLASS(UParticleModuleTrailTaper, UParticleModuleTrailBase, UObject, 0x0, "Engine", "Engine")

    BYTE TaperMethod;
    FRawDistributionFloat TaperFactor{NoInit};
};

class UParticleModuleTypeDataBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleTypeDataBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleTypeDataBeam : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataBeam, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    BYTE BeamMethod;
    BYTE EndPointMethod;
    FRawDistributionFloat Distance{NoInit};
    FRawDistributionVector EndPoint{NoInit};
    INT TessellationFactor;
    FRawDistributionFloat EmitterStrength{NoInit};
    FRawDistributionFloat TargetStrength{NoInit};
    FRawDistributionVector EndPointDirection{NoInit};
    INT TextureTile;
    BITFIELD RenderGeometry : 1;
    BITFIELD RenderDirectLine : 1;
    BITFIELD RenderLines : 1;
    BITFIELD RenderTessellation : 1;
};

class UParticleModuleTypeDataBeam2 : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataBeam2, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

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
    FName BranchParentName{NoInit};
    FRawDistributionVector Source{NoInit};
    FRawDistributionFloat SourceStrength{NoInit};
    FName SourceName{NoInit};
    FRawDistributionFloat Distance{NoInit};
    FRawDistributionVector Target{NoInit};
    FLOAT LockRadius;
    FRawDistributionFloat TargetStrength{NoInit};
    FName TargetName{NoInit};
    TArray<FBeamTargetData> MultipleTargets{NoInit};
    INT Frequency;
    FRawDistributionVector NoiseRange{NoInit};
    FRawDistributionVector NoiseSpeed{NoInit};
    FLOAT NoiseLockTime;
    FLOAT NoiseTension;
    FRawDistributionFloat TaperFactor{NoInit};
    FRawDistributionFloat TaperScale{NoInit};
};

class UParticleModuleTypeDataMesh : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataMesh, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    class UStaticMesh* Mesh;
    BITFIELD CastShadows : 1;
    BITFIELD DoCollisions : 1;
    BITFIELD : 0;
    BYTE MeshAlignment;
};

class UParticleModuleTypeDataNxFluid : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataNxFluid, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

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
    BITFIELD : 0;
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
    DECLARE_CLASS(UParticleModuleTypeDataSubUV, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    BYTE InterpolationMethod;
    BITFIELD : 0;
    BITFIELD DirectUV : 1;
};

class UParticleModuleTypeDataTrail : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataTrail, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    BITFIELD RenderGeometry : 1;
    BITFIELD RenderLines : 1;
    BITFIELD RenderTessellation : 1;
    BITFIELD Tapered : 1;
    BITFIELD SpawnByDistance : 1;
    INT TessellationFactor;
    FRawDistributionFloat Tension{NoInit};
    FVector SpawnDistance;
};

class UParticleModuleTypeDataTrail2 : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataTrail2, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(UParticleModuleUberBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

    TArray<FName> RequiredModules{NoInit};
};

class UParticleModuleUberLTISIVCL : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberLTISIVCL, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
    FRawDistributionVector StartSize{NoInit};
    FRawDistributionVector StartVelocity{NoInit};
    FRawDistributionFloat StartVelocityRadial{NoInit};
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
};

class UParticleModuleUberLTISIVCLIL : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberLTISIVCLIL, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
    FRawDistributionVector StartSize{NoInit};
    FRawDistributionVector StartVelocity{NoInit};
    FRawDistributionFloat StartVelocityRadial{NoInit};
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
    FRawDistributionVector StartLocation{NoInit};
};

class UParticleModuleUberLTISIVCLILIRSSBLIRR : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberLTISIVCLILIRSSBLIRR, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
    FRawDistributionVector StartSize{NoInit};
    FRawDistributionVector StartVelocity{NoInit};
    FRawDistributionFloat StartVelocityRadial{NoInit};
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
    FRawDistributionVector StartLocation{NoInit};
    FRawDistributionFloat StartRotation{NoInit};
    FRawDistributionVector SizeLifeMultiplier{NoInit};
    BITFIELD SizeMultiplyX : 1;
    BITFIELD SizeMultiplyY : 1;
    BITFIELD SizeMultiplyZ : 1;
    FRawDistributionFloat StartRotationRate{NoInit};
};

class UParticleModuleUberRainDrops : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberRainDrops, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(UParticleModuleUberRainImpacts, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
    FRawDistributionVector StartSize{NoInit};
    FRawDistributionVector StartRotation{NoInit};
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
    FRawDistributionVector LifeMultiplier{NoInit};
    FRawDistributionFloat PC_VelocityScale{NoInit};
    FRawDistributionVector PC_StartLocation{NoInit};
    FRawDistributionFloat PC_StartRadius{NoInit};
    FRawDistributionFloat PC_StartHeight{NoInit};
    BYTE PC_HeightAxis;
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
};

class UParticleModuleUberRainSplashA : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberRainSplashA, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
    FRawDistributionVector StartSize{NoInit};
    FRawDistributionVector StartRotation{NoInit};
    BITFIELD bInheritParent : 1;
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
    FRawDistributionVector LifeMultiplier{NoInit};
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
};

class UParticleModuleUberRainSplashB : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberRainSplashB, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Lifetime{NoInit};
    FRawDistributionVector StartSize{NoInit};
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
    FRawDistributionVector LifeMultiplier{NoInit};
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
    FRawDistributionFloat StartRotationRate{NoInit};
};

class UParticleModuleVelocityBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleVelocityBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleVelocity : public UParticleModuleVelocityBase
{
    DECLARE_CLASS(UParticleModuleVelocity, UParticleModuleVelocityBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector StartVelocity{NoInit};
    FRawDistributionFloat StartVelocityRadial{NoInit};
};

class UParticleModuleVelocityInheritParent : public UParticleModuleVelocityBase
{
    DECLARE_CLASS(UParticleModuleVelocityInheritParent, UParticleModuleVelocityBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector Scale{NoInit};
};

class UParticleModuleVelocityOverLifetime : public UParticleModuleVelocityBase
{
    DECLARE_CLASS(UParticleModuleVelocityOverLifetime, UParticleModuleVelocityBase, UObject, 0x0, "Engine", "Engine")

    FRawDistributionVector VelOverLife{NoInit};
    BITFIELD Absolute : 1;
};

class UParticleSpriteEmitter : public UParticleEmitter
{
    DECLARE_CLASS(UParticleSpriteEmitter, UParticleEmitter, UObject, 0x0, "Engine", "Engine")

    BYTE ScreenAlignment;
    class UMaterialInstance* Material;
};

class UParticleSpriteEmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleSpriteEmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleSpriteNxFluidEmitterInstance : public UParticleSpriteEmitterInstance
{
    DECLARE_CLASS(UParticleSpriteNxFluidEmitterInstance, UParticleSpriteEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleSpriteSubUVEmitter : public UParticleSpriteEmitter
{
    DECLARE_CLASS(UParticleSpriteSubUVEmitter, UParticleSpriteEmitter, UObject, 0x0, "Engine", "Engine")

};

class UParticleSpriteSubUVEmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleSpriteSubUVEmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleTrail2EmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleTrail2EmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class UParticleTrailEmitterInstance : public UParticleEmitterInstance
{
    DECLARE_CLASS(UParticleTrailEmitterInstance, UParticleEmitterInstance, UObject, 0x0, "Engine", "Engine")

};

class APawn : public AActor
{
    DECLARE_CLASS(APawn, AActor, UObject, 0x805, "Engine", "Game")

    void eventPlayFootStepSound(INT FootDown);
    APawn* GetAPawn() override { return this; } // 82482408
    virtual UBOOL SuggestJumpVelocity(FVector& jumpVelocity, FVector destination, FVector start); // 0x288, 82392e48
    virtual void SetAnchor(ANavigationPoint* newAnchor); // 0x294, 8238d1f0
    virtual AVehicle* GetVehicleBase(); // 0x2b8, 82397360
    virtual void setMoveTimer(FVector moveDir); // 0x2c4, 8238d7a0
    // one step of walking to dest, true when the pawn is there
    virtual UBOOL moveToward(const FVector& dest, AActor* goalActor); // 0x2c8, 8238dae8
    virtual UBOOL ReachedDesiredRotation(); // 0x2d4, 8238d138
    virtual UBOOL pointReachable(FVector point, UBOOL bKnowVisible = 0); // 0x2e0, 8238fce8
    virtual UBOOL actorReachable(AActor* other, UBOOL bKnowVisible = 0, UBOOL bNoAnchorCheck = 0); // 0x2e4, 8238f428
    UBOOL ValidAnchor(); // 8241d8c0
    UBOOL IsHumanControlled(); // 8238d030
    FLOAT findPathToward(AActor* goal, FVector goalLocation, FLOAT (*nodeEval)(ANavigationPoint*, APawn*, FLOAT), FLOAT bestWeight, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial); // 8241e678
    UBOOL PickWallAdjust(FVector wallHitNormal, AActor* hitActor); // 823943a0
    void eventSetWalking(UBOOL bNewIsWalking); // 8239c8b8
    UBOOL IsLocallyControlled(); // 8238d080
    virtual UBOOL IsInvisible() { return 0; } // 0x290, 82790788
    virtual UBOOL ReachedDestination(const FVector& testPosition, const FVector& dest, AActor* goalActor); // 0x29c, 82390bc0
    virtual UBOOL ReachedDestination(AActor* goal); // 0x2a0, 82390b40
    virtual UBOOL ReachedPoint(FVector point, AActor* newAnchor); // 0x2a4, 82390c30
    virtual UBOOL IsGlider(); // 0x2cc, 8238f0d8
    virtual void rotateToward(FVector focalPoint); // 0x2d0, 8238f110
    virtual void HandleSerpentineMovement(FVector& outDirection, FLOAT distance, const FVector& dest); // 0x2dc, 8238e860
    virtual UBOOL Reachable(FVector point, AActor* goalActor); // 0x2e8, 82390310
    virtual UBOOL PlayerJumpOutCheck(FVector acceleration, FVector dir, DWORD traceFlags, UBOOL bCheckHead); // 0x2ec, 823940d0
    virtual UBOOL ReachThresholdTest(const FVector& testPosition, const FVector& dest, AActor* goalActor, FLOAT upThreshold, FLOAT downThreshold, FLOAT radius); // 0x2f0, 82390cc8
    virtual INT calcMoveFlags(); // 0x308, 823b3700
    void InitSerpentine(); // 8238e670
    void StartNewSerpentine(const FVector& pathDir, const FVector& start); // 8238d8c8
    UBOOL IsPastSerpentineEdge(const FVector& dest);
    FVector GetDefaultCollisionSize(); // 82391f80
    UBOOL walkReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor); // 82392040
    UBOOL swimReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor); // 823914a8
    UBOOL flyReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor); // 823911e8
    UBOOL ladderReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor); // 823910f8
    UBOOL spiderReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor); // 82391928
    virtual UBOOL HasSpecialReach() { return 0; } // 0x2f4, 82790788
    virtual INT FindJumpUp(FVector direction, FVector& currentPosition); // 0x2f8, 823926c0
    virtual UBOOL HurtByVolume(AActor* volume) { return 0; } // 0x2fc
    virtual void SetMaxLandingVelocity(FLOAT newLandingVelocity) {} // 0x300, 82482408
    INT HitGoal(AActor* goalActor); // 82393740
    void TestMove(const FVector& delta, FVector& currentPosition, FCheckResult& hit, const FVector& collisionExtent); // 823937b8
    INT walkMove(FVector delta, FVector& currentPosition, const FVector& collisionExtent, FCheckResult& hit, AActor* goalActor, FLOAT threshold); // 823938a8
    INT flyMove(FVector delta, FVector& currentPosition, AActor* goalActor, FLOAT threshold); // 82393c10
    INT swimMove(FVector delta, FVector& currentPosition, AActor* goalActor, FLOAT threshold); // 82393e18
    INT FindBestJump(FVector dest, FVector& currentPosition); // 82393008
    FVector findWaterLine(FVector start, FVector end); // 823c6320
    INT GroundReachable(const FVector& dest, const FVector& start, AActor* goalActor, UBOOL bSpider);
    void PostBeginPlay() override; // 8238cf00
    void PostScriptDestroyed() override; // 8238cf50
    APlayerController* GetTopPlayerController() override { return Controller ? Controller->GetAPlayerController() : nullptr; } // 8238cfb0
    UBOOL IsPlayerOwned() override { return Controller && Controller->bIsPlayer; } // 8238d008
    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 8238d188
    UBOOL DelayScriptReplication(FLOAT lastFullUpdateTime) override; // 8238d1c0
    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 823906a8
    virtual void ForceCrouch(); // 0x2a8, 8238d438
    virtual void CheckNoiseHearing(AActor* noiseMaker, FLOAT loudness, FName noiseType); // 0x2bc, 8238d468
    virtual FLOAT DampenNoise(AActor* noiseMaker, FLOAT loudness, FName noiseType); // 0x2c0, 8238d440
    virtual UBOOL SharingVehicleWith(APawn* other) { return this == other; } // 0x330, 8238d298
    void Crouch(UBOOL bClientSimulation = 0); // 8238fed0
    void UnCrouch(UBOOL bClientSimulation = 0); // 823900b0
    UBOOL PickWallAdjust3D(FVector wallHitNormal, AActor* hitActor); // 82394b50
    UBOOL TryAdjustLocation(const FVector& position, const FVector& ahead, DWORD traceFlags);
    UBOOL IgnoresPlayersOnly() override; // 0x15c, 823cb028
    void SetBase(AActor* newBase, FVector newFloor = FVector{0.f, 0.f, 1.f}, UBOOL bNotifyActor = 1, USkeletalMeshComponent* skelComp = nullptr, FName boneName = FName()) override; // 0x14c, 82322828
    void SetZone(UBOOL bTest, UBOOL bForceRefresh) override; // 0x16c, 823a11e8
    void TickSimulated(FLOAT deltaSeconds) override; // 0x154, 823ca970
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 823caf40
    void SmoothHitWall(FVector hitNormal, AActor* hitActor) override; // 0x1a8, 823be420
    void processHitWall(FVector hitNormal, AActor* hitActor) override; // 0x190, 823c2a60
    void processLanded(FVector hitNormal, AActor* hitActor, FLOAT remainingTime, INT iterations) override; // 0x194, 823c3830
    void physFalling(FLOAT deltaTime, INT iterations) override; // 0x198, 823c3d48
    void physWalking(FLOAT deltaTime, INT iterations) override; // 0x19c, 823c0000
    void performPhysics(FLOAT deltaSeconds) override; // 0x184, 823beab0
    FRotator FindSlopeRotation(FVector floorNormal, FRotator newRotation) override; // 0x1a4, 823bf108
    void stepUp(const FVector& gravDir, const FVector& desiredDir, const FVector& delta, FCheckResult& hit) override; // 0x1ac, 823c1e50
    virtual void PostProcessPhysics(FLOAT deltaSeconds, const FVector& oldVelocity) {} // 0x318, 82482408
    virtual FVector CheckForLedges(FVector accelDir, FVector delta, FVector gravDir, INT& bCheckedFall, INT& bMustJump); // 0x31c, 823bf6d8
    virtual void startNewPhysics(FLOAT deltaTime, INT iterations); // 0x320, 823bed10
    virtual void physicsRotation(FLOAT deltaTime, FVector oldVelocity); // 0x324, 823bf220
    virtual FLOAT MaxSpeedModifier(); // 0x328, 823c1db0
    virtual FVector CalculateSlopeSlide(const FVector& adjusted, const FCheckResult& hit); // 0x32c, 823c5700
    virtual void CalcVelocity(FVector& accelDir, FLOAT deltaTime, FLOAT maxSpeed, FLOAT friction, INT bFluid, INT bBrake, INT bBuoyant); // 0x33c, 823c0f88
    void startSwimming(FVector oldLocation, FVector oldVelocity, FLOAT timeTick, FLOAT remainingTime, INT iterations); // 823c5798
    void physSwimming(FLOAT deltaTime, INT iterations); // 823c6890
    void physFlying(FLOAT deltaTime, INT iterations); // 823c5b88
    void physSpider(FLOAT deltaTime, INT iterations); // 823c8dd8
    void physLadder(FLOAT deltaTime, INT iterations); // 823c7840
    UBOOL CanCrouchWalk(const FVector& startLocation, const FVector& endLocation, AActor* hitActor); // 823c2710
    FLOAT Swim(FVector delta, FCheckResult& hit); // 823c6150
    UBOOL checkFloor(FVector dir, FCheckResult& hit); // 823c8410
    UBOOL findNewFloor(FVector oldLocation, FLOAT deltaTime, FLOAT remainingTime, INT iterations); // 823c8520
    void SpiderstepUp(const FVector& desiredDir, const FVector& delta, FCheckResult& hit); // 823c8808
    virtual UBOOL IsValidTargetFor(const AController* controller) const; // 0x28c
    virtual ANavigationPoint* GetBestAnchor(AActor* testActor, FVector testLocation, UBOOL bStartPoint, UBOOL bOnlyCheckVisible, FLOAT& distance); // 0x298, 8238d260
    FVector eventGetPawnViewLocation();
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
    FString MenuName{NoInit};
    class UClass* ControllerClass;
    class APlayerReplicationInfo* PlayerReplicationInfo;
    class ALadderVolume* OnLadder;
    FName LandMovementState{NoInit};
    FName WaterMovementState{NoInit};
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
    DECLARE_CLASS(UPhysicalMaterial, UObject, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(UPhysicalMaterialPropertyBase, UObject, UObject, 0x1, "Engine", "Engine")

};

class UPhysicsAsset : public UObject
{
    DECLARE_CLASS(UPhysicsAsset, UObject, UObject, 0x0, "Engine", "Engine")

    INT FindConstraintIndex(FName constraintName); // 82458eb0
    FBox CalcAABB(class USkeletalMeshComponent* component); // 82458c08
    class USkeletalMesh* DefaultSkelMesh;
    TArray<class URB_BodySetup*> BodySetup{NoInit};
    TArray<class URB_ConstraintSetup*> ConstraintSetup{NoInit};
    class UPhysicsAssetInstance* DefaultInstance;
};

class UPhysicsAssetInstance : public UObject
{
    DECLARE_CLASS(UPhysicsAssetInstance, UObject, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    class AActor* Owner;
    INT RootBodyIndex;
    TArray<class URB_BodyInstance*> Bodies{NoInit};
    TArray<class URB_ConstraintInstance*> Constraints{NoInit};
    TMap<FRigidBodyIndexPair, UBOOL> CollisionDisableTable{NoInit};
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
    DECLARE_CLASS(UPickupDataProvider, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

};

class APickupFactory : public ANavigationPoint
{
    DECLARE_CLASS(APickupFactory, ANavigationPoint, UObject, 0x801, "Engine", "Engine")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823ade38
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
    DECLARE_CLASS(UPlayerDataProvider, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

};

class UPlayerInput : public UInput
{
    DECLARE_CLASS(UPlayerInput, UInput, APlayerController, 0xc, "Engine", "Input")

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
    DECLARE_CLASS(UPlayerOwnerDataProvider, UPlayerDataProvider, UObject, 0x8, "Engine", "Engine")

    class UPlayerDataProvider* PlayerData;
};

class UPlayerOwnerDataStore : public UUIDataStore_GameState
{
    DECLARE_CLASS(UPlayerOwnerDataStore, UUIDataStore_GameState, UObject, 0x8, "Engine", "Engine")

    FPlayerDataProviderTypes ProviderTypes;
    class UPlayerOwnerDataProvider* PlayerData;
    class UCurrentWeaponDataProvider* CurrentWeapon;
    TArray<class UWeaponDataProvider*> WeaponList{NoInit};
    TArray<class UPowerupDataProvider*> PowerupList{NoInit};
};

class APlayerReplicationInfo : public AReplicationInfo
{
    DECLARE_CLASS(APlayerReplicationInfo, AReplicationInfo, UObject, 0x800, "Engine", "Engine")

    FLOAT Score;
    FLOAT Deaths;
    BYTE Ping;
    BYTE PacketLoss;
    class AActor* PlayerLocationHint;
    INT NumLives;
    FString PlayerName{NoInit};
    FString OldName{NoInit};
    FString PreviousName{NoInit};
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
    FString StringDead{NoInit};
    FString StringSpectating{NoInit};
    FString StringUnknown{NoInit};
    INT GoalsScored;
    INT Kills;
    class UClass* GameMessageClass;
    FLOAT ExactPing;
    FString SavedNetworkAddress{NoInit};
    FUniqueNetId UniqueId;

    void execUpdatePing(FFrame& Stack, RESULT_DECL);
    void execAreUniqueNetIdsEqual(FFrame& Stack, RESULT_DECL);
};

class UUISettingsProvider : public UUIPropertyDataProvider
{
    DECLARE_CLASS(UUISettingsProvider, UUIPropertyDataProvider, UObject, 0x9, "Engine", "Engine")

    FName ProviderTag{NoInit};
};

class UPlayerSettingsProvider : public UUISettingsProvider
{
    DECLARE_CLASS(UPlayerSettingsProvider, UUISettingsProvider, UUIDataStore_PlayerSettings, 0x9, "Engine", "Engine")

};

class APlayerStart : public ANavigationPoint
{
    DECLARE_CLASS(APlayerStart, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    BITFIELD bEnabled : 1;
    BITFIELD bPrimaryStart : 1;
};

class UPointLightComponent : public ULightComponent
{
    DECLARE_CLASS(UPointLightComponent, ULightComponent, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(APointLight, ALight, UObject, 0x0, "Engine", "Engine")

};

class APointLightMovable : public APointLight
{
    DECLARE_CLASS(APointLightMovable, APointLight, UObject, 0x0, "Engine", "Engine")

};

class APointLightToggleable : public APointLight
{
    DECLARE_CLASS(APointLightToggleable, APointLight, UObject, 0x0, "Engine", "Engine")

};

class APolyMarker : public AKeypoint
{
    DECLARE_CLASS(APolyMarker, AKeypoint, UObject, 0x0, "Engine", "Engine")

};

class APortalMarker : public ANavigationPoint
{
    DECLARE_CLASS(APortalMarker, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823af608
    class APortalTeleporter* MyPortal;

    void execCanTeleport(FFrame& Stack, RESULT_DECL);
};

class ASceneCaptureActor : public AActor
{
    DECLARE_CLASS(ASceneCaptureActor, AActor, UObject, 0x1, "Engine", "Engine")

    class USceneCaptureComponent* SceneCapture;
};

class USceneCaptureComponent : public UActorComponent
{
    DECLARE_CLASS(USceneCaptureComponent, UActorComponent, UObject, 0x1, "Engine", "Engine")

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
    DECLARE_CLASS(USceneCaptureReflectComponent, USceneCaptureComponent, UObject, 0x0, "Engine", "Engine")

    class UTextureRenderTarget2D* TextureTarget;
    FLOAT ScaleFOV;
};

class ASceneCaptureReflectActor : public ASceneCaptureActor
{
    DECLARE_CLASS(ASceneCaptureReflectActor, ASceneCaptureActor, UObject, 0x0, "Engine", "Engine")

    class UStaticMeshComponent* StaticMesh;
    class UMaterialInstanceConstant* ReflectMaterialInst;
};

class USceneCapturePortalComponent : public USceneCaptureComponent
{
    DECLARE_CLASS(USceneCapturePortalComponent, USceneCaptureComponent, UObject, 0x0, "Engine", "Engine")

    class UTextureRenderTarget2D* TextureTarget;
    FLOAT ScaleFOV;
    class AActor* ViewDestination;

    void execSetCaptureParameters(FFrame& Stack, RESULT_DECL);
};

class ASceneCapturePortalActor : public ASceneCaptureReflectActor
{
    DECLARE_CLASS(ASceneCapturePortalActor, ASceneCaptureReflectActor, UObject, 0x0, "Engine", "Engine")

};

class APortalTeleporter : public ASceneCapturePortalActor
{
    DECLARE_CLASS(APortalTeleporter, ASceneCapturePortalActor, UObject, 0x1, "Engine", "Engine")

    class APortalTeleporter* GetAPortalTeleporter() override { return this; } // 0x258, 82482408
    UBOOL TransformActor(AActor* actor); // 8250c6c0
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
    DECLARE_CLASS(UPostProcessChain, UObject, UObject, 0x0, "Engine", "Engine")

    TArray<class UPostProcessEffect*> Effects{NoInit};
};

class APotentialClimbWatcher : public AInfo
{
    DECLARE_CLASS(APotentialClimbWatcher, AInfo, UObject, 0x0, "Engine", "Engine")

};

class UPowerupDataProvider : public UInventoryDataProvider
{
    DECLARE_CLASS(UPowerupDataProvider, UInventoryDataProvider, UObject, 0x8, "Engine", "Engine")

};

class UPrefab : public UObject
{
    DECLARE_CLASS(UPrefab, UObject, UObject, 0x0, "Engine", "Engine")

    INT PrefabVersion;
    TArray<class UObject*> PrefabArchetypes{NoInit};
    TArray<class UObject*> RemovedArchetypes{NoInit};
    class USequence* PrefabSequence;
    class UTexture2D* PrefabPreview;
};

class APrefabInstance : public AActor
{
    DECLARE_CLASS(APrefabInstance, AActor, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    class UPrefab* TemplatePrefab;
    INT TemplateVersion;
    TMap<class UObject*, class UObject*> ArchetypeToInstanceMap{NoInit};
    class USequence* SequenceInstance;
    INT PI_PackageVersion;
    INT PI_LicenseePackageVersion;
    TArray<BYTE> PI_Bytes{NoInit};
    TArray<class UObject*> PI_CompleteObjects{NoInit};
    TArray<class UObject*> PI_ReferencedObjects{NoInit};
    TArray<FString> PI_SavedNames{NoInit};
    TMap<class UObject*, INT> PI_ObjectMap{NoInit};
};

class AProjectile : public AActor
{
    DECLARE_CLASS(AProjectile, AActor, UObject, 0x1, "Engine", "Engine")

    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 82322728
    AProjectile* GetAProjectile() override { return this; } // 0x250
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 823cafc8
    UBOOL ShrinkCollision(AActor* hitActor, const FVector& startLocation) override; // 0x1b0, 823c3260
    void GrowCollision() override; // 0x1b4, 823c34e0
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
    DECLARE_CLASS(UProscribedReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class URB_BodyInstance : public UObject
{
    DECLARE_CLASS(URB_BodyInstance, UObject, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(URB_BodySetup, UKMeshProps, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    FName BoneName{NoInit};
    BITFIELD bFixed : 1;
    BITFIELD bNoCollision : 1;
    BITFIELD bBlockZeroExtent : 1;
    BITFIELD bBlockNonZeroExtent : 1;
    BITFIELD bEnableContinuousCollisionDetection : 1;
    BITFIELD bAlwaysFullAnimWeight : 1;
    class UPhysicalMaterial* PhysMaterial;
    FLOAT MassScale;
    TArray<void*> CollisionGeom{NoInit};
    TArray<FVector> CollisionGeomScale3D{NoInit};
    TArray<FVector> PreCachedPhysScale{NoInit};
    TArray<FKCachedConvexData> PreCachedPhysData{NoInit};
    INT PreCachedPhysDataVersion;
};

class URB_ConstraintDrawComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(URB_ConstraintDrawComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstance* LimitMaterial;
};

class URB_ConstraintInstance : public UObject
{
    DECLARE_CLASS(URB_ConstraintInstance, UObject, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(ARB_ConstraintActor, AActor, UObject, 0x1, "Engine", "Engine")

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
    DECLARE_CLASS(URB_ConstraintSetup, UObject, UObject, 0x0, "Engine", "Engine")

    FName JointName{NoInit};
    FName ConstraintBone1{NoInit};
    FName ConstraintBone2{NoInit};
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
    DECLARE_CLASS(URB_BSJointSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class URB_DistanceJointSetup : public URB_ConstraintSetup
{
    DECLARE_CLASS(URB_DistanceJointSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class URB_Handle : public UActorComponent
{
    DECLARE_CLASS(URB_Handle, UActorComponent, UObject, 0x0, "Engine", "Engine")

    class UPrimitiveComponent* GrabbedComponent;
    FName GrabbedBoneName{NoInit};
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
    void execReleaseComponent(FFrame& Stack, RESULT_DECL);
};

class URB_HingeSetup : public URB_ConstraintSetup
{
    DECLARE_CLASS(URB_HingeSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class ARB_LineImpulseActor : public AActor
{
    DECLARE_CLASS(ARB_LineImpulseActor, AActor, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(URB_PrismaticSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class URB_PulleyJointSetup : public URB_ConstraintSetup
{
    DECLARE_CLASS(URB_PulleyJointSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class ARB_RadialForceActor : public AActor
{
    DECLARE_CLASS(ARB_RadialForceActor, AActor, UObject, 0x0, "Engine", "Engine")

    class UDrawSphereComponent* RenderComponent;
    FLOAT ForceStrength;
    FLOAT ForceRadius;
    BYTE ForceFalloff;
    BITFIELD : 0;
    BITFIELD bForceActive : 1;
};

class URB_RadialImpulseComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(URB_RadialImpulseComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    BYTE ImpulseFalloff;
    FLOAT ImpulseStrength;
    FLOAT ImpulseRadius;
    BITFIELD bVelChange : 1;
    class UDrawSphereComponent* PreviewSphere;

    void execFireImpulse(FFrame& Stack, RESULT_DECL);
};

class ARB_RadialImpulseActor : public AActor
{
    DECLARE_CLASS(ARB_RadialImpulseActor, AActor, UObject, 0x0, "Engine", "Engine")

    class UDrawSphereComponent* RenderComponent;
    class URB_RadialImpulseComponent* ImpulseComponent;
    BYTE ImpulseCount;
};

class URB_SkelJointSetup : public URB_ConstraintSetup
{
    DECLARE_CLASS(URB_SkelJointSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class URB_Spring : public UActorComponent
{
    DECLARE_CLASS(URB_Spring, UActorComponent, UObject, 0x0, "Engine", "Engine")

    class UPrimitiveComponent* Component1;
    FName BoneName1{NoInit};
    class UPrimitiveComponent* Component2;
    FName BoneName2{NoInit};
    INT SceneIndex;
    BITFIELD bInHardware : 1;
    BITFIELD bEnableForceMassRatio : 1;
    void* SpringData;
    FLOAT TimeSinceActivation;
    FLOAT MinBodyMass;
    FLOAT SpringSaturateDist;
    FLOAT SpringMaxForce;
    FLOAT MaxForceMassRatio;
    FInterpCurveFloat SpringMaxForceTimeScale{NoInit};
    FLOAT DampSaturateVel;
    FLOAT DampMaxForce;

    void execSetComponents(FFrame& Stack, RESULT_DECL);
    void execClear(FFrame& Stack, RESULT_DECL);
};

class URB_StayUprightSetup : public URB_ConstraintSetup
{
    DECLARE_CLASS(URB_StayUprightSetup, URB_ConstraintSetup, UObject, 0x0, "Engine", "Engine")

};

class ARB_Thruster : public AActor
{
    DECLARE_CLASS(ARB_Thruster, AActor, UObject, 0x0, "Engine", "Engine")

    BITFIELD bThrustEnabled : 1;
    FLOAT ThrustStrength;
};

class URouteRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(URouteRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

};

class ARoute : public AInfo
{
    DECLARE_CLASS(ARoute, AInfo, UObject, 0x0, "Engine", "Engine")

    BYTE RouteType;
    TArray<FNavReference> NavList{NoInit};
};

class ASavedMove : public AInfo
{
    DECLARE_CLASS(ASavedMove, AInfo, UObject, 0x0, "Engine", "Engine")

    class ASavedMove* NextMove;
    FLOAT TimeStamp;
    FLOAT Delta;
    BITFIELD bRun : 1;
    BITFIELD bDuck : 1;
    BITFIELD bPressedJump : 1;
    BITFIELD bDoubleJump : 1;
    BITFIELD bPreciseDestination : 1;
    BITFIELD bForceRMVelocity : 1;
    BITFIELD : 0;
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
    DECLARE_CLASS(USaveGameSummary, UObject, UObject, 0x0, "Engine", "Engine")

    FName BaseLevel{NoInit};
    FString Description{NoInit};
};

class USceneCapture2DComponent : public USceneCaptureComponent
{
    DECLARE_CLASS(USceneCapture2DComponent, USceneCaptureComponent, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(ASceneCapture2DActor, ASceneCaptureActor, UObject, 0x0, "Engine", "Engine")

    class UDrawFrustumComponent* DrawFrustum;
};

class USceneCaptureCubeMapComponent : public USceneCaptureComponent
{
    DECLARE_CLASS(USceneCaptureCubeMapComponent, USceneCaptureComponent, UObject, 0x0, "Engine", "Engine")

    class UTextureRenderTargetCube* TextureTarget;
    FLOAT NearPlane;
    FLOAT FarPlane;
    FVector WorldLocation;
};

class ASceneCaptureCubeMapActor : public ASceneCaptureActor
{
    DECLARE_CLASS(ASceneCaptureCubeMapActor, ASceneCaptureActor, UObject, 0x0, "Engine", "Engine")

};

class USceneCaptureParaboloidComponent : public USceneCaptureComponent
{
    DECLARE_CLASS(USceneCaptureParaboloidComponent, USceneCaptureComponent, UObject, 0x0, "Engine", "Engine")

    class UTextureRenderTarget* TextureTargets[2];
    FLOAT NearPlane;
    FLOAT FarPlane;
};

class USceneDataStore : public UUIDataStore
{
    DECLARE_CLASS(USceneDataStore, UUIDataStore, UObject, 0x0, "Engine", "Engine")

    class UUIScene* OwnerScene;
    class UUIDynamicFieldProvider* SceneDataProvider;
};

class AScout : public APawn
{
    DECLARE_CLASS(AScout, APawn, UObject, 0x4, "Engine", "Game")

    void SetMaxLandingVelocity(FLOAT velocity) override; // 0x300, 821c1948
    void PostBeginPlay() override; // 0x17c, 823b0e70
    TArray<FPathSizeInfo> PathSizes{NoInit};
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
    DECLARE_CLASS(UUIContainer, UUIObject, UObject, 0x0, "Engine", "Engine")

    class UUIComp_AutoAlignment* AutoAlignment;
};

class UUIPanel : public UUIContainer
{
    DECLARE_CLASS(UUIPanel, UUIContainer, UObject, 0x0, "Engine", "Engine")

    class UUITexture* PanelBackground;
    FTextureCoordinates Coordinates;

    void execSetBackgroundImage(FFrame& Stack, RESULT_DECL);
};

class UUIComp_DrawString : public UUIComponent
{
    DECLARE_CLASS(UUIComp_DrawString, UUIComponent, UUIObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(UUIComp_DrawStringEditbox, UUIComp_DrawString, UUIObject, 0x0, "Engine", "Engine")

    FString UserText{NoInit};
    FUIStringCaretParameters StringCaret{NoInit};
    void* CaretNode;
    INT FirstCharacterPosition;
    BITFIELD bRecalculateFirstCharacter : 1;
    FLOAT CaretOffset;
};

class UUIDataStoreSubscriber : public UInterface
{
    DECLARE_CLASS(UUIDataStoreSubscriber, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIEditBox : public UUIObject
{
    DECLARE_CLASS(UUIEditBox, UUIObject, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStorePublisher;
    class UUITexture* EditBoxBackground;
    FTextureCoordinates Coordinates;
    FUIDataStoreBinding DataSource{NoInit};
    class UUIComp_DrawStringEditbox* StringRenderComponent;
    FString InitialValue{NoInit};
    BITFIELD bReadOnly : 1;
    INT MaxCharacters;
    BYTE CharacterSet;
    FScriptDelegate __OnSubmitText__Delegate{NoInit};

    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execDeleteCharacter(FFrame& Stack, RESULT_DECL);
    void execGetValue(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
    void execSetBackgroundImage(FFrame& Stack, RESULT_DECL);
};

class UUIImage : public UUIObject
{
    DECLARE_CLASS(UUIImage, UUIObject, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStorePublisher;
    FUIDataStoreBinding ImageDataSource{NoInit};
    class UUITexture* Image;
    FTextureCoordinates Coordinates;

    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
};

class USequenceAction : public USequenceOp
{
    DECLARE_CLASS(USequenceAction, USequenceOp, UObject, 0x1, "Engine", "Engine")

    FName HandlerName{NoInit};
    BITFIELD bCallHandler : 1;
    TArray<class UObject*> Targets{NoInit};
};

class USeqAct_ActivateRemoteEvent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ActivateRemoteEvent, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class AActor* Instigator;
    FName EventName{NoInit};
};

class USeqAct_Latent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Latent, USequenceAction, UObject, 0x1, "Engine", "Engine")

    TArray<class AActor*> LatentActors{NoInit};
    BITFIELD bAborted : 1;

    void execAbortFor(FFrame& Stack, RESULT_DECL);
};

class USeqAct_ActorFactory : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_ActorFactory, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    BITFIELD bEnabled : 1;
    BITFIELD bIsSpawning : 1;
    BITFIELD bCheckSpawnCollision : 1;
    class UActorFactory* Factory;
    BYTE PointSelection;
    TArray<class AActor*> SpawnPoints{NoInit};
    INT SpawnCount;
    FLOAT SpawnDelay;
    INT LastSpawnIdx;
    INT SpawnedCount;
    FLOAT RemainingDelay;
};

class USeqAct_ActorFactoryEx : public USeqAct_ActorFactory
{
    DECLARE_CLASS(USeqAct_ActorFactoryEx, USeqAct_ActorFactory, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_AIMoveToActor : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_AIMoveToActor, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    BITFIELD bInterruptable : 1;
};

class USeqAct_ApplySoundNode : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ApplySoundNode, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class USoundCue* PlaySound;
    class USoundNode* ApplyNode;
};

class USeqAct_AttachToEvent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AttachToEvent, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_CameraLookAt : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CameraLookAt, USequenceAction, UObject, 0x0, "Engine", "Engine")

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
    FName FocusBoneName{NoInit};
    FString TextDisplay{NoInit};
    FLOAT TotalTime;
    FLOAT RemainingTime;
};

class USeqAct_CauseDamage : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CauseDamage, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class UClass* DamageType;
    FLOAT Momentum;
    FLOAT DamageAmount;
    class AActor* Instigator;
};

class USeqAct_CommitMapChange : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CommitMapChange, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_CrossFadeMusicTracks : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CrossFadeMusicTracks, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FName TrackBankName{NoInit};
    FName CurrTrackType{NoInit};
    class UAudioComponent* CurrPlayingTrack;
    FLOAT AdjustVolumeDuration;
    FLOAT AdjustVolumeLevel;

    void execStopAllMusicManagerSounds(FFrame& Stack, RESULT_DECL);
    void execCrossFadeTrack(FFrame& Stack, RESULT_DECL);
};

class USeqAct_Delay : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_Delay, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    BITFIELD bDelayActive : 1;
    FLOAT DefaultDuration;
    FLOAT Duration;
    FLOAT LastUpdateTime;
    FLOAT RemainingTime;
};

class USeqAct_DelaySwitch : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_DelaySwitch, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    INT LinkCount;
    INT CurrentIdx;
    FLOAT SwitchDelay;
    FLOAT NextLinkTime;
};

class USeqAct_FinishSequence : public USequenceAction
{
    DECLARE_CLASS(USeqAct_FinishSequence, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FString OutputLabel{NoInit};
};

class USeqAct_ForceGarbageCollection : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_ForceGarbageCollection, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    BITFIELD bWasGCTriggered : 1;
    INT FrameDelay;
    INT NumFramesToDelay;
};

class USeqAct_ForceMaterialMipsResident : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_ForceMaterialMipsResident, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    FLOAT ForceDuration;
    TArray<class UMaterialInstance*> ForceMaterials{NoInit};
    FLOAT RemainingTime;
    TArray<class UTexture2D*> ModifiedTextures{NoInit};
};

class USeqAct_Gate : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Gate, USequenceAction, UObject, 0x0, "Engine", "Engine")

    BITFIELD bOpen : 1;
};

class USeqAct_GetDistance : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetDistance, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FLOAT Distance;
};

class USeqAct_GetProperty : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetProperty, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FName PropertyName{NoInit};
};

class USeqAct_GetVelocity : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetVelocity, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FLOAT Velocity;
};

class USeqAct_Interp : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_Interp, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TMap<class AActor*, FSavedTransform> SavedActorTransforms{NoInit};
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
    TArray<class ACoverLink*> LinkedCover{NoInit};
    class UInterpData* InterpData;
    TArray<class UInterpGroupInst*> GroupInst{NoInit};
    class AMatineeActor* ReplicatedActor;

    void execAddPlayerToDirectorTracks(FFrame& Stack, RESULT_DECL);
    void execSetPosition(FFrame& Stack, RESULT_DECL);
};

class USeqAct_IsAffectedByLightingChannel : public USequenceAction
{
    DECLARE_CLASS(USeqAct_IsAffectedByLightingChannel, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FLightingChannelContainer LightingChannels;
    BITFIELD bAllChannelsMustMatch : 1;
    BITFIELD bAffectedByLight : 1;
};

class USeqAct_IsInObjectList : public USequenceAction
{
    DECLARE_CLASS(USeqAct_IsInObjectList, USequenceAction, UObject, 0x0, "Engine", "Engine")

    BITFIELD bCheckForAllObjects : 1;
    BITFIELD bObjectFound : 1;
};

class USeqAct_LevelStreamingBase : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_LevelStreamingBase, USeqAct_Latent, UObject, 0x1, "Engine", "Engine")

    BITFIELD bMakeVisibleAfterLoad : 1;
    BITFIELD bShouldBlockOnLoad : 1;
};

class USeqAct_LevelStreaming : public USeqAct_LevelStreamingBase
{
    DECLARE_CLASS(USeqAct_LevelStreaming, USeqAct_LevelStreamingBase, UObject, 0x0, "Engine", "Engine")

    class ULevelStreamingKismet* Level;
    FName LevelName{NoInit};
};

class USeqAct_LevelVisibility : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_LevelVisibility, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    class ULevelStreamingKismet* Level;
    FName LevelName{NoInit};
};

class USeqAct_Log : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Log, USequenceAction, UObject, 0x0, "Engine", "Engine")

    BITFIELD bOutputToScreen : 1;
    BITFIELD bIncludeObjComment : 1;
};

class USeqAct_SetSequenceVariable : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetSequenceVariable, USequenceAction, UObject, 0x1, "Engine", "Engine")

};

class USeqAct_ModifyObjectList : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_ModifyObjectList, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT ListEntriesCount;
};

class USeqAct_MoveToActor : public USequenceAction
{
    DECLARE_CLASS(USeqAct_MoveToActor, USequenceAction, UObject, 0x0, "Engine", "Engine")

    BITFIELD bInterruptable : 1;
};

class USeqAct_MultiLevelStreaming : public USeqAct_LevelStreamingBase
{
    DECLARE_CLASS(USeqAct_MultiLevelStreaming, USeqAct_LevelStreamingBase, UObject, 0x0, "Engine", "Engine")

    TArray<FLevelStreamingNameCombo> Levels{NoInit};
};

class USeqAct_Nuke : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Nuke, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_PlayFaceFXAnim : public USequenceAction
{
    DECLARE_CLASS(USeqAct_PlayFaceFXAnim, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class UFaceFXAnimSet* FaceFXAnimSetRef;
    FString FaceFXGroupName{NoInit};
    FString FaceFXAnimName{NoInit};
};

class USeqAct_PlaySound : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_PlaySound, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USeqAct_Possess, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class APawn* PawnToPossess;
    BITFIELD bKillOldPawn : 1;
    BITFIELD bTryToLeaveVehicle : 1;
};

class USeqAct_PrepareMapChange : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_PrepareMapChange, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    FName MainLevelName{NoInit};
    TArray<FName> InitiallyLoadedSecondaryLevelNames{NoInit};
    BITFIELD bIsHighPriority : 1;
};

class USeqAct_Switch : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Switch, USequenceAction, UObject, 0x0, "Engine", "Engine")

    INT LinkCount;
    INT IncrementAmount;
    BITFIELD bLooping : 1;
    BITFIELD bAutoDisableLinks : 1;
    TArray<INT> Indices{NoInit};
};

class USeqAct_RandomSwitch : public USeqAct_Switch
{
    DECLARE_CLASS(USeqAct_RandomSwitch, USeqAct_Switch, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_RangeSwitch : public USequenceAction
{
    DECLARE_CLASS(USeqAct_RangeSwitch, USequenceAction, UObject, 0x0, "Engine", "Engine")

    TArray<FSwitchRange> Ranges{NoInit};
};

class USeqAct_SetBlockRigidBody : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetBlockRigidBody, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_SetBool : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetBool, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    BITFIELD DefaultValue : 1;
};

class USeqAct_SetCameraTarget : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetCameraTarget, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class AActor* CameraTarget;
};

class USeqAct_SetDOFParams : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_SetDOFParams, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USeqAct_SetFloat, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    FLOAT Target;
    FLOAT Value;
};

class USeqAct_SetInt : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetInt, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT Target;
    INT Value;
};

class USeqAct_SetMaterial : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMaterial, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstance* NewMaterial;
    INT MaterialIndex;
};

class USeqAct_SetMatInstScalarParam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMatInstScalarParam, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstanceConstant* MatInst;
    FName ParamName{NoInit};
    FLOAT ScalarValue;
};

class USeqAct_SetMatInstTexParam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMatInstTexParam, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstanceConstant* MatInst;
    class UTexture* NewTexture;
    FName ParamName{NoInit};
};

class USeqAct_SetMatInstVectorParam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMatInstVectorParam, USequenceAction, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstanceConstant* MatInst;
    FName ParamName{NoInit};
    FLinearColor VectorValue;
};

class USeqAct_SetMotionBlurParams : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_SetMotionBlurParams, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    FLOAT MotionBlurAmount;
    FLOAT InterpolateSeconds;
    FLOAT InterpolateElapsed;
    FLOAT OldMotionBlurAmount;
};

class USeqAct_SetMusicTrack : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMusicTrack, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FName TrackBankName{NoInit};
};

class USeqAct_SetObject : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetObject, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    class UObject* DefaultValue;
    class UObject* Value;
};

class USeqAct_SetPhysics : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetPhysics, USequenceAction, UObject, 0x0, "Engine", "Engine")

    BYTE newPhysics;
};

class USeqAct_SetRigidBodyIgnoreVehicles : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetRigidBodyIgnoreVehicles, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_SetString : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetString, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    FString Target{NoInit};
    FString Value{NoInit};
};

class USeqAct_Timer : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Timer, USequenceAction, UObject, 0x0, "Engine", "Engine")

    FLOAT ActivationTime;
    FLOAT Time;
};

class USeqAct_Toggle : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Toggle, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_ToggleDynamicChannel : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ToggleDynamicChannel, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_Trace : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Trace, USequenceAction, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USeqAct_WaitForLevelsVisible, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    TArray<FName> LevelNames{NoInit};
    BITFIELD bShouldBlockOnLoad : 1;
};

class USequenceCondition : public USequenceOp
{
    DECLARE_CLASS(USequenceCondition, USequenceOp, UObject, 0x1, "Engine", "Engine")

};

class USeqCond_CompareBool : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareBool, USequenceCondition, UObject, 0x0, "Engine", "Engine")

};

class USeqCond_CompareFloat : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareFloat, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    FLOAT ValueA;
    FLOAT ValueB;
};

class USeqCond_CompareInt : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareInt, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    INT ValueA;
    INT ValueB;
};

class USeqCond_CompareObject : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareObject, USequenceCondition, UObject, 0x0, "Engine", "Engine")

};

class USeqCond_GetServerType : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_GetServerType, USequenceCondition, UObject, 0x0, "Engine", "Engine")

};

class USeqCond_Increment : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_Increment, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    INT IncrementAmount;
    INT ValueA;
    INT ValueB;
};

class USeqCond_IncrementFloat : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IncrementFloat, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    FLOAT IncrementAmount;
    FLOAT ValueA;
    FLOAT ValueB;
};

class USeqCond_IsInCombat : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsInCombat, USequenceCondition, UObject, 0x0, "Engine", "Engine")

};

class USeqCond_IsLoggedIn : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsLoggedIn, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    INT NumNeededLoggedIn;
};

class USeqCond_IsSameTeam : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsSameTeam, USequenceCondition, UObject, 0x0, "Engine", "Engine")

};

class USeqCond_SwitchClass : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_SwitchClass, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    TArray<FSwitchClassInfo> ClassArray{NoInit};
};

class USeqEvent_AISeeEnemy : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_AISeeEnemy, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxSightDistance;
};

class USeqEvent_ConstraintBroken : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_ConstraintBroken, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_Destroyed : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_Destroyed, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_GetInventory : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_GetInventory, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_LevelBeginning : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_LevelBeginning, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_LevelLoaded : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_LevelLoaded, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_LevelStartup : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_LevelStartup, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_Mover : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_Mover, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    FLOAT StayOpenTime;
};

class USeqEvent_ProjectileLanded : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_ProjectileLanded, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxDistance;
};

class USeqEvent_RemoteEvent : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_RemoteEvent, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    FName EventName{NoInit};
};

class USeqEvent_RigidBodyCollision : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_RigidBodyCollision, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    FLOAT MinCollisionVelocity;
};

class USeqEvent_SeeDeath : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_SeeDeath, USequenceEvent, UObject, 0x0, "Engine", "Engine")

};

class USeqEvent_SequenceActivated : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_SequenceActivated, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    FString InputLabel{NoInit};
};

class USeqEvent_Touch : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_Touch, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    virtual UBOOL CheckTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest); // 0x138
    virtual UBOOL CheckUnTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest); // 0x13c
    TArray<class UClass*> ClassProximityTypes{NoInit};
    BITFIELD bForceOverlapping : 1;
    BITFIELD bUseInstigator : 1;
    TArray<class AActor*> TouchedList{NoInit};

    void execCheckTouchActivate(FFrame& Stack, RESULT_DECL);
};

class USeqEvent_Used : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_Used, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    BITFIELD bAimToInteract : 1;
    FLOAT InteractDistance;
    FString InteractText{NoInit};
    class UTexture2D* InteractIcon;
};

class USequenceFrame : public USequenceObject
{
    DECLARE_CLASS(USequenceFrame, USequenceObject, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USeqVar_Bool, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT bValue;
};

class USeqVar_External : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_External, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    class UClass* ExpectedType;
    FString VariableLabel{NoInit};
};

class USeqVar_Float : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Float, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FLOAT FloatValue;
};

class USeqVar_Int : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Int, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT IntValue;
};

class USeqVar_Object : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Object, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    class UObject* ObjValue;
};

class USeqVar_MusicTrack : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_MusicTrack, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    FMusicTrackStruct MusicTrack{NoInit};
};

class USeqVar_MusicTrackBank : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_MusicTrackBank, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    TArray<FMusicTrackStruct> MusicTrackBank{NoInit};
};

class USeqVar_Named : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Named, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    class UClass* ExpectedType;
    FName FindVarName{NoInit};
    BITFIELD bStatusIsOk : 1;
};

class USeqVar_ObjectList : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_ObjectList, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    TArray<class UObject*> ObjList{NoInit};
};

class USeqVar_ObjectVolume : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_ObjectVolume, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    FLOAT LastUpdateTime;
    TArray<class UObject*> ContainedObjects{NoInit};
    TArray<class UClass*> ExcludeClassList{NoInit};
    BITFIELD bCollidingOnly : 1;
};

class USeqVar_Player : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_Player, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    TArray<class UObject*> Players{NoInit};
    BITFIELD bAllPlayers : 1;
    INT PlayerIdx;
};

class USeqVar_RandomFloat : public USeqVar_Float
{
    DECLARE_CLASS(USeqVar_RandomFloat, USeqVar_Float, UObject, 0x0, "Engine", "Engine")

    FLOAT Min;
    FLOAT Max;
};

class USeqVar_RandomInt : public USeqVar_Int
{
    DECLARE_CLASS(USeqVar_RandomInt, USeqVar_Int, UObject, 0x0, "Engine", "Engine")

    INT Min;
    INT Max;
};

class USeqVar_String : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_String, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FString StrValue{NoInit};
};

class USeqVar_UIRange : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_UIRange, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FUIRangeData RangeValue;
};

class USeqVar_Union : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Union, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    TArray<class UClass*> SupportedVariableClasses{NoInit};
    INT IntValue;
    INT BoolValue;
    FLOAT FloatValue;
    FString StringValue{NoInit};
    class UObject* ObjectValue;
};

class USeqVar_Vector : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Vector, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FVector VectValue;
};

class USessionSettingsProvider : public UUISettingsProvider
{
    DECLARE_CLASS(USessionSettingsProvider, UUISettingsProvider, UUIDataStore_SessionSettings, 0x9, "Engine", "Engine")

    class UClass* ProviderClientClass;
    class UClass* ProviderClientMetaClass;
    class UClass* ProviderClient;

    void execUnbindProviderClient(FFrame& Stack, RESULT_DECL);
    void execBindProviderClient(FFrame& Stack, RESULT_DECL);
};

class UShadowMap2D : public UObject
{
    DECLARE_CLASS(UShadowMap2D, UObject, UObject, 0x100, "Engine", "Engine")

    class UShadowMapTexture2D* Texture;
    FVector2D CoordinateScale;
    FVector2D CoordinateBias;
    FGuid LightGuid;
};

class UShadowMapTexture2D : public UTexture2D
{
    DECLARE_CLASS(UShadowMapTexture2D, UTexture2D, UObject, 0x100, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
};

class USkelControlBase : public UObject
{
    DECLARE_CLASS(USkelControlBase, UObject, UObject, 0x1, "Engine", "Engine")

    void SetSkelControlActive(UBOOL bActive);
    virtual void TickSkelControl(FLOAT deltaSeconds, class USkeletalMeshComponent* component); // 0xc8, 823f8238
    // the bones the controller moves, parents first
    virtual void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) {} // 0xcc
    virtual void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) {} // 0xd0
    virtual FLOAT GetBoneScale(INT boneIndex, class USkeletalMeshComponent* component); // 0xd4, 82196388
    virtual FLOAT GetControlAlpha(); // 0xec, 823f84e8
    FName ControlName{NoInit};
    FLOAT ControlStrength;
    FLOAT BlendInTime;
    FLOAT BlendOutTime;
    FLOAT StrengthTarget;
    FLOAT BlendTimeToGo;
    BITFIELD bSetStrengthFromAnimNode : 1;
    BITFIELD bPropagateSetActive : 1;
    BITFIELD ControlTickTag : 1;
    BITFIELD bIgnoreWhenNotRendered : 1;
    TArray<FName> StrengthAnimNodeNameList{NoInit};
    TArray<class UAnimNode*> CachedNodeList{NoInit};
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
    DECLARE_CLASS(USkelControlLimb, USkelControlBase, UObject, 0x0, "Engine", "Engine")

    FVector EffectorLocation;
    BYTE EffectorLocationSpace;
    BYTE JointTargetLocationSpace;
    BYTE BoneAxis;
    BYTE JointAxis;
    FName EffectorSpaceBoneName{NoInit};
    FVector JointTargetLocation;
    FName JointTargetSpaceBoneName{NoInit};
    BITFIELD bInvertBoneAxis : 1;
    BITFIELD bInvertJointAxis : 1;
    BITFIELD bMaintainEffectorRelRot : 1;
};

class USkelControlFootPlacement : public USkelControlLimb
{
    DECLARE_CLASS(USkelControlFootPlacement, USkelControlLimb, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USkelControlLookAt, USkelControlBase, UObject, 0x0, "Engine", "Engine")

    FVector TargetLocation;
    BYTE TargetLocationSpace;
    BYTE LookAtAxis;
    BYTE UpAxis;
    FName TargetSpaceBoneName{NoInit};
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
    DECLARE_CLASS(USkelControlSingleBone, USkelControlBase, UObject, 0x0, "Engine", "Engine")

    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override; // 823f84f0
    BITFIELD bApplyTranslation : 1;
    BITFIELD bAddTranslation : 1;
    BITFIELD bApplyRotation : 1;
    BITFIELD bAddRotation : 1;
    FVector BoneTranslation;
    BYTE BoneTranslationSpace;
    BYTE BoneRotationSpace;
    FName TranslationSpaceBoneName{NoInit};
    FRotator BoneRotation;
    FName RotationSpaceBoneName{NoInit};
};

class USkelControlSpline : public USkelControlBase
{
    DECLARE_CLASS(USkelControlSpline, USkelControlBase, UObject, 0x0, "Engine", "Engine")

    INT SplineLength;
    BYTE SplineBoneAxis;
    BYTE BoneRotMode;
    BITFIELD : 0;
    BITFIELD bInvertSplineBoneAxis : 1;
    FLOAT EndSplineTension;
    FLOAT StartSplineTension;
};

class USkelControlWheel : public USkelControlSingleBone
{
    DECLARE_CLASS(USkelControlWheel, USkelControlSingleBone, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USkeletalMesh, UObject, UObject, 0x140, "Engine", "Engine")

    // -1 when there is no such bone
    INT MatchRefBone(FName boneName) const; // 82473c70
    USkeletalMeshSocket* FindSocket(FName socketName); // 82473d18
    void Serialize(FArchive& ar) override;
    void BeginDestroy() override;
    UBOOL IsReadyForFinishDestroy() override { return ReleaseResourcesFence == 0; } // 824736b0
    void ReleaseResources(); // 82473540
    FBoxSphereBounds Bounds;
    TArray<class UMaterialInstance*> Materials{NoInit};
    FVector Origin;
    FRotator RotOrigin;
    TArray<INT> RefSkeleton{NoInit};
    INT SkeletalDepth;
    FScriptMap NameIndexMap{NoInit};
    FIndirectArray_Mirror LODModels;
    TArray<FMatrix> RefBasesInvMatrix{NoInit};
    TArray<FBoneMirrorInfo> SkelMirrorTable{NoInit};
    BYTE SkelMirrorAxis;
    BYTE SkelMirrorFlipAxis;
    TArray<class USkeletalMeshSocket*> Sockets{NoInit};
    TArray<FSkeletalMeshLODInfo> LODInfo{NoInit};
    BITFIELD bForceCPUSkinning : 1;
    class UFaceFXAsset* FaceFXAsset;
    class UPhysicsAsset* BoundsPreviewAsset;
    FName StartDisplayBoneName{NoInit};
    TArray<void*> ClothMesh{NoInit};
    TArray<FLOAT> ClothMeshScale{NoInit};
    TArray<INT> ClothToGraphicsVertMap{NoInit};
    INT NumFreeClothVerts;
    TArray<INT> ClothIndexBuffer{NoInit};
    TArray<FName> ClothBones{NoInit};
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
    DECLARE_CLASS(ASkeletalMeshActor, AActor, UObject, 0x0, "Engine", "Engine")

    class USkeletalMeshComponent* SkeletalMeshComponent;
    class ULightEnvironmentComponent* LightEnvironment;
    class UAudioComponent* FacialAudioComp;
    class USkeletalMesh* ReplicatedMesh;
};

class ASkeletalMeshActorMAT : public ASkeletalMeshActor
{
    DECLARE_CLASS(ASkeletalMeshActorMAT, ASkeletalMeshActor, UObject, 0x0, "Engine", "Engine")

    TArray<class UAnimNodeSlot*> SlotNodes{NoInit};

    void execMAT_FinishAnimControl(FFrame& Stack, RESULT_DECL);
    void execMAT_SetAnimWeights(FFrame& Stack, RESULT_DECL);
    void execMAT_SetAnimPosition(FFrame& Stack, RESULT_DECL);
    void execMAT_BeginAnimControl(FFrame& Stack, RESULT_DECL);
};

class USkeletalMeshSocket : public UObject
{
    DECLARE_CLASS(USkeletalMeshSocket, UObject, UObject, 0x0, "Engine", "Engine")

    FName SocketName{NoInit};
    FName BoneName{NoInit};
    FVector RelativeLocation;
    FRotator RelativeRotation;
    FVector RelativeScale;
    class USkeletalMesh* PreviewSkelMesh;
    class UStaticMesh* PreviewStaticMesh;
};

class USkyLightComponent : public ULightComponent
{
    DECLARE_CLASS(USkyLightComponent, ULightComponent, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    FLOAT LowerBrightness;
    FColor LowerColor;
};

class USoundNodeConcatenator : public USoundNode
{
    DECLARE_CLASS(USoundNodeConcatenator, USoundNode, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    TArray<FLOAT> InputVolume{NoInit};
};

class USoundNodeDelay : public USoundNode
{
    DECLARE_CLASS(USoundNodeDelay, USoundNode, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat DelayDuration{NoInit};
};

class USoundNodeDistanceCrossFade : public USoundNode
{
    DECLARE_CLASS(USoundNodeDistanceCrossFade, USoundNode, UObject, 0x0, "Engine", "Engine")

    TArray<FDistanceDatum> CrossFadeInput{NoInit};
};

class USoundNodeLooping : public USoundNode
{
    DECLARE_CLASS(USoundNodeLooping, USoundNode, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat LoopCount{NoInit};
};

class USoundNodeMature : public USoundNode
{
    DECLARE_CLASS(USoundNodeMature, USoundNode, UObject, 0x0, "Engine", "Engine")

    TArray<UBOOL> IsMature{NoInit};
};

class USoundNodeMixer : public USoundNode
{
    DECLARE_CLASS(USoundNodeMixer, USoundNode, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override;
    TArray<FLOAT> InputVolume{NoInit};
};

class USoundNodeModulator : public USoundNode
{
    DECLARE_CLASS(USoundNodeModulator, USoundNode, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat VolumeModulation{NoInit};
    FRawDistributionFloat PitchModulation{NoInit};
};

class USoundNodeModulatorContinuous : public USoundNode
{
    DECLARE_CLASS(USoundNodeModulatorContinuous, USoundNode, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat VolumeModulation{NoInit};
    FRawDistributionFloat PitchModulation{NoInit};
};

class USoundNodeOscillator : public USoundNode
{
    DECLARE_CLASS(USoundNodeOscillator, USoundNode, UObject, 0x0, "Engine", "Engine")

    FRawDistributionFloat Amplitude{NoInit};
    FRawDistributionFloat Frequency{NoInit};
    FRawDistributionFloat Offset{NoInit};
    FRawDistributionFloat Center{NoInit};
    BITFIELD bModulatePitch : 1;
    BITFIELD bModulateVolume : 1;
};

class USoundNodeRandom : public USoundNode
{
    DECLARE_CLASS(USoundNodeRandom, USoundNode, UObject, 0x0, "Engine", "Engine")

    TArray<FLOAT> Weights{NoInit};
    BITFIELD bRandomizeWithoutReplacement : 1;
    TArray<UBOOL> HasBeenUsed{NoInit};
    INT NumRandomUsed;
};

class USoundNodeWave : public USoundNode
{
    DECLARE_CLASS(USoundNodeWave, USoundNode, UObject, 0x100, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    FLOAT Volume;
    FLOAT Pitch;
    INT CompressionQualityXbox360;
    FLOAT Duration;
    FName FileType{NoInit};
    FByteBulkData RawData{NoInit};
    FByteBulkData CachedCookedXbox360Data{NoInit};
    INT ResourceID;
    FString SpokenText{NoInit};
    TArray<FSubtitleCue> Subtitles{NoInit};
    FString Comment{NoInit};
    BITFIELD bMature : 1;
    BITFIELD bManualWordWrap : 1;
};

class USoundNodeWaveParam : public USoundNode
{
    DECLARE_CLASS(USoundNodeWaveParam, USoundNode, UObject, 0x0, "Engine", "Engine")

    FName WaveParameterName{NoInit};
};

class USpotLightComponent : public UPointLightComponent
{
    DECLARE_CLASS(USpotLightComponent, UPointLightComponent, UObject, 0x0, "Engine", "Engine")

    FLOAT InnerConeAngle;
    FLOAT OuterConeAngle;
    class UDrawLightConeComponent* PreviewInnerCone;
    class UDrawLightConeComponent* PreviewOuterCone;
};

class ASpotLight : public ALight
{
    DECLARE_CLASS(ASpotLight, ALight, UObject, 0x0, "Engine", "Engine")

};

class ASpotLightMovable : public ASpotLight
{
    DECLARE_CLASS(ASpotLightMovable, ASpotLight, UObject, 0x0, "Engine", "Engine")

};

class ASpotLightToggleable : public ASpotLight
{
    DECLARE_CLASS(ASpotLightToggleable, ASpotLight, UObject, 0x0, "Engine", "Engine")

};

class AStaticMeshActor : public AActor
{
    DECLARE_CLASS(AStaticMeshActor, AActor, UObject, 0x0, "Engine", "Engine")

    void PostBeginPlay() override; // 0x17c, 823a1cb8
    class UStaticMeshComponent* StaticMeshComponent;
    BYTE LODType;
};

class UStaticMeshComponentFactory : public UMeshComponentFactory
{
    DECLARE_CLASS(UStaticMeshComponentFactory, UMeshComponentFactory, UObject, 0x0, "Engine", "Engine")

    class UStaticMesh* StaticMesh;
};

class AVehicle : public APawn
{
    DECLARE_CLASS(AVehicle, APawn, UObject, 0x805, "Engine", "Game")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 82390770
    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 82322618
    class APawn* Driver;
    BITFIELD bDriving : 1;
    BITFIELD bDriverIsVisible : 1;
    BITFIELD bAttachDriver : 1;
    BITFIELD bTurnInPlace : 1;
    BITFIELD bSeparateTurretFocus : 1;
    BITFIELD bFollowLookDir : 1;
    BITFIELD bHasHandbrake : 1;
    BITFIELD bScriptedRise : 1;
    TArray<FVector> ExitPositions{NoInit};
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

    void execGetTargetLocation(FFrame& Stack, RESULT_DECL);
};

class ASVehicle : public AVehicle
{
    DECLARE_CLASS(ASVehicle, AVehicle, UObject, 0x805, "Engine", "Game")

    class USVehicleSimBase* SimObj;
    TArray<class USVehicleWheel*> Wheels{NoInit};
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
    DECLARE_CLASS(USVehicleSimBase, UActorComponent, UObject, 0x0, "Engine", "Engine")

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
    DECLARE_CLASS(USVehicleSimCar, USVehicleSimBase, UObject, 0x0, "Engine", "Engine")

    FLOAT ChassisTorqueScale;
    FInterpCurveFloat MaxSteerAngleCurve{NoInit};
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
    DECLARE_CLASS(USVehicleSimCarTransmission, USVehicleSimCar, UObject, 0x0, "Engine", "Engine")

    FInterpCurveFloat TorqueCurve{NoInit};
    FInterpCurveFloat ShiftCurve{NoInit};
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
    DECLARE_CLASS(USVehicleSimTank, USVehicleSimCar, UObject, 0x0, "Engine", "Engine")

    FLOAT LeftTrackVel;
    FLOAT RightTrackVel;
    FLOAT LeftTrackTorque;
    FLOAT RightTrackTorque;
    FLOAT MaxEngineTorque;
    FLOAT EngineDamping;
    FInterpCurveFloat InsideTrackTorqueCurve{NoInit};
    FLOAT SteeringLatStiffnessFactor;
    FLOAT TurnInPlaceThrottle;
};

class USVehicleWheel : public UComponent
{
    DECLARE_CLASS(USVehicleWheel, UComponent, UObject, 0x0, "Engine", "Engine")

    FLOAT Steer;
    FLOAT MotorTorque;
    FLOAT BrakeTorque;
    FLOAT ChassisTorque;
    BITFIELD bPoweredWheel : 1;
    BITFIELD bHoverWheel : 1;
    BITFIELD bIsSquealing : 1;
    BITFIELD bWheelOnGround : 1;
    FLOAT SteerFactor;
    FName SkelControlName{NoInit};
    FName BoneName{NoInit};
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
    DECLARE_CLASS(USwatTurnReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UTeamDataProvider : public UUIDynamicDataProvider
{
    DECLARE_CLASS(UTeamDataProvider, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

};

class ATeamInfo : public AReplicationInfo
{
    DECLARE_CLASS(ATeamInfo, AReplicationInfo, UObject, 0x800, "Engine", "Engine")

    FString TeamName{NoInit};
    INT Size;
    FLOAT Score;
    INT TeamIndex;
    FColor TeamColor;
};

class ATeleporter : public ANavigationPoint
{
    DECLARE_CLASS(ATeleporter, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    FString URL{NoInit};
    FName ProductRequired{NoInit};
    BITFIELD bChangesVelocity : 1;
    BITFIELD bChangesYaw : 1;
    BITFIELD bReversesX : 1;
    BITFIELD bReversesY : 1;
    BITFIELD bReversesZ : 1;
    BITFIELD bEnabled : 1;
    BITFIELD bCanTeleportVehicles : 1;
    FVector TargetVelocity;
    FLOAT LastFired;

    void execCanTeleport(FFrame& Stack, RESULT_DECL);
};

class UTeleportReachSpec : public UReachSpec
{
    DECLARE_CLASS(UTeleportReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class ATerrain : public AInfo
{
    DECLARE_CLASS(ATerrain, AInfo, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 824bc108
    void Serialize(FArchive& ar) override;
    TArray<WORD> Heights{NoInit};
    TArray<BYTE> InfoData{NoInit};
    TArray<FTerrainLayer> Layers{NoInit};
    INT NormalMapLayer;
    TArray<FTerrainDecoLayer> DecoLayers{NoInit};
    TArray<TArray<BYTE>> AlphaMaps{NoInit};
    TArray<class UTerrainComponent*> TerrainComponents{NoInit};
    INT NumSectionsX;
    INT NumSectionsY;
    INT SectionSize;
    TArray<FTerrainTerrainWeightedMaterial> WeightedMaterials{NoInit};
    TArray<class UTerrainWeightMapTexture*> WeightedTextureMaps{NoInit};
    TArray<BYTE> CachedDisplacements{NoInit};
    FLOAT MaxCollisionDisplacement;
    INT MaxTesselationLevel;
    INT MinTessellationLevel;
    FLOAT TesselationDistanceScale;
    INT CollisionTesselationLevel;
    INT CachedMaterialCount;
    class FTerrainMaterial** CachedMaterials;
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
    DECLARE_CLASS(UTerrainComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<class UShadowMap2D*> ShadowMaps{NoInit};
    TArray<FGuid> IrrelevantLights{NoInit};
    void* TerrainObject;
    INT SectionBaseX;
    INT SectionBaseY;
    INT SectionSizeX;
    INT SectionSizeY;
    TRefCountPtr<FLightMap> LightMap{NoInit};
    TArray<FVector> PatchBounds{NoInit};
    TArray<INT> PatchBatches{NoInit};
    TArray<INT> BatchMaterials{NoInit};
    INT FullBatch;
    TArray<INT> Lights{NoInit};
    void* PatchBatchOffsets;
    void* WorkingOffsets;
    void* PatchBatchTriangles;
    void* PatchCachedTessellationValues;
    void* TesselationLevels;
    void* Batches;
    FTerrainkDOPTree BoxCheckTree{NoInit};
    TArray<FVector> CollisionVertices{NoInit};
    void* TerrainPhysMesh[2];
    TArray<BYTE> CachedPhysTerrainData{NoInit};
    INT CachedPhysTerrainDataVersion;
};

class UTerrainLayerSetup : public UObject
{
    DECLARE_CLASS(UTerrainLayerSetup, UObject, UObject, 0x0, "Engine", "Engine")

    TArray<FTerrainFilteredMaterial> Materials{NoInit};

    void execSetMaterials(FFrame& Stack, RESULT_DECL);
};

class UTerrainMaterial : public UObject
{
    DECLARE_CLASS(UTerrainMaterial, UObject, UObject, 0x0, "Engine", "Engine")

    FMatrix LocalToMapping;
    BYTE MappingType;
    FLOAT MappingScale;
    FLOAT MappingRotation;
    FLOAT MappingPanU;
    FLOAT MappingPanV;
    class UMaterialInstance* Material;
    class UTexture2D* DisplacementMap;
    FLOAT DisplacementScale;
    TArray<FTerrainFoliageMesh> FoliageMeshes{NoInit};
};

class UTerrainWeightMapTexture : public UTexture2D
{
    DECLARE_CLASS(UTerrainWeightMapTexture, UTexture2D, UObject, 0x0, "Engine", "Engine")

    class ATerrain* ParentTerrain;
    TArray<void*> WeightedMaterials{NoInit};
};

class UTextureFlipBook : public UTexture2D
{
    DECLARE_CLASS(UTextureFlipBook, UTexture2D, UObject, 0x0, "Engine", "Engine")

    virtual void Play(); // 0xe8
    virtual void Pause(); // 0xec
    virtual void Stop(); // 0xf0
    virtual void SetCurrentFrame(INT row, INT column); // 0xf4
    virtual void Tick(FLOAT deltaTime); // 0xf8
    virtual void GetTextureOffset(FLOAT* offset) const; // 0x104
    virtual void GetTextureScale(FLOAT* scale) const; // 0x108
    void SetStartFrame();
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
    DECLARE_CLASS(UTextureMovie, UTexture, UObject, 0x0, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82542118
    void Serialize(FArchive& ar) override;
    FLOAT GetSurfaceWidth() const override;
    FLOAT GetSurfaceHeight() const override;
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
    TArray<BYTE> CurrentFrame{NoInit};
    FByteBulkData Data{NoInit};
    BYTE MovieStreamSource;

    void execStop(FFrame& Stack, RESULT_DECL);
    void execPause(FFrame& Stack, RESULT_DECL);
    void execPlay(FFrame& Stack, RESULT_DECL);
};

class UTextureRenderTarget : public UTexture
{
    DECLARE_CLASS(UTextureRenderTarget, UTexture, UObject, 0x1, "Engine", "Engine")

};

class UTextureRenderTarget2D : public UTextureRenderTarget
{
    DECLARE_CLASS(UTextureRenderTarget2D, UTextureRenderTarget, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    INT SizeX;
    INT SizeY;
    BYTE Format;
    BYTE AddressX;
    BYTE AddressY;
};

class UTextureRenderTargetCube : public UTextureRenderTarget
{
    DECLARE_CLASS(UTextureRenderTargetCube, UTextureRenderTarget, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    INT SizeX;
    BYTE Format;
};

class ATrigger : public AActor
{
    DECLARE_CLASS(ATrigger, AActor, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823232c0
    class UCylinderComponent* CylinderComponent;
    BITFIELD bRecentlyTriggered : 1;
    FLOAT AITriggerDelay;
};

class UUberPostProcessEffect : public UDOFAndBloomEffect
{
    DECLARE_CLASS(UUberPostProcessEffect, UDOFAndBloomEffect, UObject, 0x0, "Engine", "Engine")

    FVector SceneShadows;
    FVector SceneHighLights;
    FVector SceneMidTones;
    FLOAT SceneDesaturation;
};

class UUIAction : public USequenceAction
{
    DECLARE_CLASS(UUIAction, USequenceAction, UObject, 0x1, "Engine", "Engine")

    INT PlayerIndex;
    INT GamepadID;
    BITFIELD bAutoTargetOwner : 1;

    void execGetOwnerScene(FFrame& Stack, RESULT_DECL);
    void execGetOwner(FFrame& Stack, RESULT_DECL);
};

class UUIAction_ChangeState : public UUIAction
{
    DECLARE_CLASS(UUIAction_ChangeState, UUIAction, UObject, 0x1, "Engine", "Engine")

    class UClass* StateType;
    class UUIState* TargetState;
    BITFIELD bStateChangeFailed : 1;
};

class UUIAction_ActivateState : public UUIAction_ChangeState
{
    DECLARE_CLASS(UUIAction_ActivateState, UUIAction_ChangeState, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_ActivateLevelEvent : public UUIAction
{
    DECLARE_CLASS(UUIAction_ActivateLevelEvent, UUIAction, UObject, 0x0, "Engine", "Engine")

    FName EventName{NoInit};
};

class UUIAction_DataStore : public UUIAction
{
    DECLARE_CLASS(UUIAction_DataStore, UUIAction, UObject, 0x1, "Engine", "Engine")

    INT BindingIndex;
};

class UUIAction_DataStoreField : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_DataStoreField, UUIAction_DataStore, UObject, 0x1, "Engine", "Engine")

    class UUIScene* TargetScene;
    FString DataFieldMarkupString{NoInit};
};

class UUIAction_AddDataField : public UUIAction_DataStoreField
{
    DECLARE_CLASS(UUIAction_AddDataField, UUIAction_DataStoreField, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_Scene : public UUIAction
{
    DECLARE_CLASS(UUIAction_Scene, UUIAction, UObject, 0x1, "Engine", "Engine")

    class UUIScene* Scene;
};

class UUIAction_CloseScene : public UUIAction_Scene
{
    DECLARE_CLASS(UUIAction_CloseScene, UUIAction_Scene, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_CreateOnlineGame : public UUIAction
{
    DECLARE_CLASS(UUIAction_CreateOnlineGame, UUIAction, UObject, 0x0, "Engine", "Engine")

    FName DataStoreName{NoInit};
    FString MapName{NoInit};
};

class UUIAction_DeactivateState : public UUIAction_ChangeState
{
    DECLARE_CLASS(UUIAction_DeactivateState, UUIAction_ChangeState, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_FindOnlineGames : public UUIAction
{
    DECLARE_CLASS(UUIAction_FindOnlineGames, UUIAction, UObject, 0x0, "Engine", "Engine")

    FName DataStoreName{NoInit};
};

class UUIAction_GetCellValue : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_GetCellValue, UUIAction_DataStore, UObject, 0x0, "Engine", "Engine")

    INT CollectionIndex;
    FName CellFieldName{NoInit};
    FString CellFieldMarkup{NoInit};
    FString CellFieldStringValue{NoInit};
    class USurface* CellFieldImageValue;
    FUIRangeData CellFieldRangeValue;
};

class UUIAction_GetDatafieldValue : public UUIAction_DataStoreField
{
    DECLARE_CLASS(UUIAction_GetDatafieldValue, UUIAction_DataStoreField, UObject, 0x0, "Engine", "Engine")

    FString DataFieldStringValue{NoInit};
    class USurface* DataFieldImageValue;
    TArray<INT> DataFieldArrayValue{NoInit};
    FUIRangeData DataFieldRangeValue;
};

class UUIAction_GetLastFocused : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetLastFocused, UUIAction, UObject, 0x0, "Engine", "Engine")

    class UUIScreenObject* Parent;
    class UUIScreenObject* LastFocused;
};

class UUIAction_GetValue : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetValue, UUIAction, UObject, 0x1, "Engine", "Engine")

};

class UUIAction_GetListIndex : public UUIAction_GetValue
{
    DECLARE_CLASS(UUIAction_GetListIndex, UUIAction_GetValue, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_GetListItemCount : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetListItemCount, UUIAction, UObject, 0x0, "Engine", "Engine")

    INT ItemCount;
};

class UUIAction_GetLoggedInPlayerCount : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetLoggedInPlayerCount, UUIAction, UObject, 0x0, "Engine", "Engine")

    INT TotalLoggedIn;
    INT NumOnlineEnabled;
    INT NumLocalOnly;
    INT MaxPlayers;
};

class UUIAction_GetNATType : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetNATType, UUIAction, UObject, 0x4, "Engine", "Engine")

    BITFIELD bAlwaysOpen : 1;
};

class UUIAction_GetPrivilegeLevel : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetPrivilegeLevel, UUIAction, UObject, 0x0, "Engine", "Engine")

    INT PlayerID;
    BYTE PrivMode;
};

class UUIAction_JoinOnlineGame : public UUIAction
{
    DECLARE_CLASS(UUIAction_JoinOnlineGame, UUIAction, UObject, 0x0, "Engine", "Engine")

    FOnlineGameSearchResult PendingGameJoin;
    class AWorldInfo* CachedWorldInfo;
    BITFIELD bIsDone : 1;
    BITFIELD bResult : 1;
};

class UUIAction_MoveListItem : public UUIAction
{
    DECLARE_CLASS(UUIAction_MoveListItem, UUIAction, UObject, 0x0, "Engine", "Engine")

    INT ElementIndex;
    INT MoveCount;
};

class UUIAction_OpenScene : public UUIAction_Scene
{
    DECLARE_CLASS(UUIAction_OpenScene, UUIAction_Scene, UObject, 0x0, "Engine", "Engine")

    class UUIScene* OpenedScene;
};

class UUIAction_PlayUISoundCue : public UUIAction
{
    DECLARE_CLASS(UUIAction_PlayUISoundCue, UUIAction, UObject, 0x0, "Engine", "Engine")

    FString SoundCueName{NoInit};
};

class UUIAction_PublishValue : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_PublishValue, UUIAction_DataStore, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_RefreshBindingValue : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_RefreshBindingValue, UUIAction_DataStore, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_RefreshStats : public UUIAction
{
    DECLARE_CLASS(UUIAction_RefreshStats, UUIAction, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_SaveProfileSettings : public UUIAction
{
    DECLARE_CLASS(UUIAction_SaveProfileSettings, UUIAction, UObject, 0x0, "Engine", "Engine")

    BITFIELD bIsDone : 1;
    BITFIELD bWroteProfile : 1;
};

class UUIAction_SetDatafieldValue : public UUIAction_DataStoreField
{
    DECLARE_CLASS(UUIAction_SetDatafieldValue, UUIAction_DataStoreField, UObject, 0x0, "Engine", "Engine")

    FString DataFieldStringValue{NoInit};
    class USurface* DataFieldImageValue;
    TArray<INT> DataFieldArrayValue{NoInit};
    FUIRangeData DataFieldRangeValue;
};

class UUIAction_SetFocus : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetFocus, UUIAction, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_ShowDeviceSelectionUI : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowDeviceSelectionUI, UUIAction, UObject, 0x0, "Engine", "Engine")

    INT SizeNeeded;
    BITFIELD bForceShowUI : 1;
    BITFIELD bIsDone : 1;
    BITFIELD bResult : 1;
    INT DeviceID;
    FString DeviceName{NoInit};

    void execWriteToVariables(FFrame& Stack, RESULT_DECL);
};

class UUIAction_ShowGamercardForServerHost : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowGamercardForServerHost, UUIAction, UObject, 0x0, "Engine", "Engine")

};

class UUIAction_ShowKeyboardUI : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowKeyboardUI, UUIAction, UObject, 0x0, "Engine", "Engine")

    FString TitleText{NoInit};
    FString DefaultText{NoInit};
    FString DescriptionText{NoInit};
    BITFIELD bShouldValidate : 1;
    BITFIELD bIsDone : 1;
    FString StringReturnValue{NoInit};
};

class UUIAction_ShowLoginUI : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowLoginUI, UUIAction, UObject, 0x0, "Engine", "Engine")

    BITFIELD bIsDone : 1;
    BITFIELD bShowOnlineOnly : 1;
};

class UUIArchetypeWrapper : public UUIObject
{
    DECLARE_CLASS(UUIArchetypeWrapper, UUIObject, UObject, 0x0, "Engine", "Engine")

};

class UUIButton : public UUIObject
{
    DECLARE_CLASS(UUIButton, UUIObject, UObject, 0x0, "Engine", "Engine")

    class UUITexture* ButtonBackground;
    FTextureCoordinates Coordinates;
    FName ClickedCue{NoInit};

    void execSetImage(FFrame& Stack, RESULT_DECL);
};

class UUIEvent_OnClick : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_OnClick, UUIEvent, UObject, 0x0, "Engine", "Engine")

};

class UUICheckbox : public UUIButton
{
    DECLARE_CLASS(UUICheckbox, UUIButton, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStorePublisher;
    FUIDataStoreBinding ValueDataSource{NoInit};
    class UUITexture* CheckedImage;
    FTextureCoordinates CheckCoordinates;
    FUIStyleReference CheckStyle{NoInit};
    BITFIELD bIsChecked : 1;

    void execSetValue(FFrame& Stack, RESULT_DECL);
    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetCheckImage(FFrame& Stack, RESULT_DECL);
};

class UUIComp_AutoAlignment : public UUIComponent
{
    DECLARE_CLASS(UUIComp_AutoAlignment, UUIComponent, UUIObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    BYTE Vertical;
    BYTE Horizontal;
    BYTE HorzAlignment;
    BYTE VertAlignment;
};

class UUIComp_DrawImage : public UUIComponent
{
    DECLARE_CLASS(UUIComp_DrawImage, UUIComponent, UUIObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIStyleResolver;
    class UUITexture* ImageRef;
    FTextureCoordinates ImageCoordinates;
    FUIStyleReference ImageStyle{NoInit};

    void execSetImage(FFrame& Stack, RESULT_DECL);
    void execNotifyResolveStyle(FFrame& Stack, RESULT_DECL);
};

class UUIComp_DrawStringSlider : public UUIComp_DrawString
{
    DECLARE_CLASS(UUIComp_DrawStringSlider, UUIComp_DrawString, UUIObject, 0x0, "Engine", "Engine")

};

class UUIComp_ListComponentBase : public UUIComponent
{
    DECLARE_CLASS(UUIComp_ListComponentBase, UUIComponent, UObject, 0x1, "Engine", "Engine")

};

class UUIComp_ListElementSorter : public UUIComp_ListComponentBase
{
    DECLARE_CLASS(UUIComp_ListElementSorter, UUIComp_ListComponentBase, UObject, 0x0, "Engine", "Engine")

};

class UUIComp_ListPresenter : public UUIComp_ListComponentBase
{
    DECLARE_CLASS(UUIComp_ListPresenter, UUIComp_ListComponentBase, UUIList, 0x0, "Engine", "Engine")

    FUIElementCellSchema ElementSchema{NoInit};
    TArray<FUIListItem> ListItems{NoInit};
    class UUITexture* SelectionOverlay;
    FTextureCoordinates SelectionOverlayCoordinates;
    class UUITexture* ListItemOverlay[3];
    FTextureCoordinates ListItemOverlayCoordinates[3];
    BITFIELD bReapplyFormatting : 1;

    void execOnProcessInputEvent(FFrame& Stack, RESULT_DECL);
};

class UUITexture : public UUIRoot
{
    DECLARE_CLASS(UUITexture, UUIRoot, UObject, 0x0, "Engine", "Engine")

    FUIStyleDataContainer ImageStyleData;
    class USurface* ImageTexture;

    void execHasValidStyleData(FFrame& Stack, RESULT_DECL);
    void execSetImageStyle(FFrame& Stack, RESULT_DECL);
};

class UUIComp_ListPresenterCascade : public UUIComp_ListPresenter
{
    DECLARE_CLASS(UUIComp_ListPresenterCascade, UUIComp_ListPresenter, UUIList, 0x0, "Engine", "Engine")

};

class UUIComp_ListPresenterTree : public UUIComp_ListPresenter
{
    DECLARE_CLASS(UUIComp_ListPresenterTree, UUIComp_ListPresenter, UUIList, 0x0, "Engine", "Engine")

};

class UUIConfigProvider : public UUIDataProvider
{
    DECLARE_CLASS(UUIConfigProvider, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

};

class UUIConfigFileProvider : public UUIConfigProvider
{
    DECLARE_CLASS(UUIConfigFileProvider, UUIConfigProvider, UObject, 0x8, "Engine", "Engine")

    TArray<class UUIConfigSectionProvider*> Sections{NoInit};
    FString ConfigFileName{NoInit};
};

class UUIConfigSectionProvider : public UUIConfigProvider
{
    DECLARE_CLASS(UUIConfigSectionProvider, UUIConfigProvider, UUIConfigFileProvider, 0x8, "Engine", "Engine")

    FString SectionName{NoInit};
};

class UUISkin : public UUIDataStore
{
    DECLARE_CLASS(UUISkin, UUIDataStore, UObject, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TArray<class UUIStyle*> Styles{NoInit};
    TArray<FUISoundCue> SoundCues{NoInit};
    FScriptMap StyleLookupTable{NoInit};
    FScriptMap StyleNameMap{NoInit};
    TMap<FName, FUIMouseCursor> CursorMap{NoInit};
    FScriptMap SoundCueMap{NoInit};

    void execGetSkinSoundCues(FFrame& Stack, RESULT_DECL);
    void execGetUISoundCue(FFrame& Stack, RESULT_DECL);
    void execRemoveUISoundCue(FFrame& Stack, RESULT_DECL);
    void execAddUISoundCue(FFrame& Stack, RESULT_DECL);
    void execGetCursorResource(FFrame& Stack, RESULT_DECL);
    void execGetAvailableStyles(FFrame& Stack, RESULT_DECL);
};

class UUICustomSkin : public UUISkin
{
    DECLARE_CLASS(UUICustomSkin, UUISkin, UObject, 0x0, "Engine", "Engine")

    FScriptMap WidgetStyleMap{NoInit};
};

class UUIDataProvider_OnlinePlayerDataBase : public UUIDataProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlinePlayerDataBase, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

    class ULocalPlayer* Player;
};

class UUIDataProvider_OnlineClanMates : public UUIDataProvider_OnlinePlayerDataBase
{
    DECLARE_CLASS(UUIDataProvider_OnlineClanMates, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    void* VfTable_IUIListElementCellProvider;
};

class UUIDataProvider_OnlineFriends : public UUIDataProvider_OnlinePlayerDataBase
{
    DECLARE_CLASS(UUIDataProvider_OnlineFriends, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    void* VfTable_IUIListElementCellProvider;
    TArray<FOnlineFriend> FriendsList{NoInit};
};

class UUIDataProvider_OnlinePlayers : public UUIDataProvider_OnlinePlayerDataBase
{
    DECLARE_CLASS(UUIDataProvider_OnlinePlayers, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    void* VfTable_IUIListElementCellProvider;
};

class UUIDataProvider_OnlineProfileSettings : public UUIDataProvider_OnlinePlayerDataBase
{
    DECLARE_CLASS(UUIDataProvider_OnlineProfileSettings, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    class UOnlineProfileSettings* Profile;
    FName ProviderName{NoInit};
    BITFIELD bWasErrorLastRead : 1;
    TArray<FProfileSettingsArrayProvider> ProfileSettingsArrayProviders{NoInit};
};

class UUIDataProvider_OnlineProfileSettingsArray : public UUIDataProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlineProfileSettingsArray, UUIDataProvider, UObject, 0x8, "Engine", "Engine")

    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    class UOnlineProfileSettings* ProfileSettings;
    INT ProfileSettingId;
    FName ProfileSettingsName{NoInit};
    TArray<FName> Values{NoInit};
};

class UUIDataProvider_Settings : public UUIDynamicDataProvider
{
    DECLARE_CLASS(UUIDataProvider_Settings, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

    class USettings* Settings;
    TArray<FSettingsArrayProvider> SettingsArrayProviders{NoInit};
    BITFIELD bIsAListRow : 1;
};

class UUIDataProvider_SettingsArray : public UUIDataProvider
{
    DECLARE_CLASS(UUIDataProvider_SettingsArray, UUIDataProvider, UObject, 0x8, "Engine", "Engine")

    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    class USettings* Settings;
    INT SettingsId;
    FName SettingsName{NoInit};
    TArray<FName> Values{NoInit};
};

class UUIDataStore_Fonts : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Fonts, UUIDataStore, UObject, 0x8, "Engine", "Engine")

};

class UUIDataStore_GameResource : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_GameResource, UUIDataStore, UObject, 0xc, "Engine", "Game")

    void Serialize(FArchive& ar) override;
    void* VfTable_IUIListElementProvider;
    TArray<FGameResourceDataProvider> ElementProviderTypes{NoInit};
    TMap<FName, class UUIResourceDataProvider*> ListElementProviders{NoInit};
};

class UUIDataStore_Gamma : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Gamma, UUIDataStore, UObject, 0x8, "Engine", "Engine")

};

class UUIDataStore_Images : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Images, UUIDataStore, UObject, 0x8, "Engine", "Engine")

};

class UUIDataStore_Settings : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Settings, UUIDataStore, UObject, 0x9, "Engine", "Game")

};

class UUIDataStore_OnlineGameSearch : public UUIDataStore_Settings
{
    DECLARE_CLASS(UUIDataStore_OnlineGameSearch, UUIDataStore_Settings, UObject, 0x9, "Engine", "Game")

    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    class UClass* GameSearchClass;
    class UClass* DefaultGameSettingsClass;
    class UClass* SearchResultsProviderClass;
    class UUIDataProvider_Settings* DesiredSettingsProvider;
    TArray<class UUIDataProvider_Settings*> SearchResults{NoInit};
    class UOnlineGameSearch* Search;
    FName SearchResultsName{NoInit};
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface GameInterface;

    void execBuildSearchResults(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_OnlineGameSettings : public UUIDataStore_Settings
{
    DECLARE_CLASS(UUIDataStore_OnlineGameSettings, UUIDataStore_Settings, UObject, 0x9, "Engine", "Game")

    class UClass* GameSettingsClass;
    class UUIDataProvider_Settings* Provider;
    class UOnlineGameSettings* GameSettings;
};

class UUIDataStore_OnlinePlayerData : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_OnlinePlayerData, UUIDataStore, UObject, 0xc, "Engine", "Engine")

    void* VfTable_IUIListElementProvider;
    class UUIDataProvider_OnlineFriends* FriendsProvider;
    class UUIDataProvider_OnlinePlayers* PlayersProvider;
    class UUIDataProvider_OnlineClanMates* ClanMatesProvider;
    class ULocalPlayer* Player;
    FString PlayerNick{NoInit};
    INT NumNewDownloads;
    INT NumTotalDownloads;
    FString ProfileSettingsClassName{NoInit};
    class UClass* ProfileSettingsClass;
    class UUIDataProvider_OnlineProfileSettings* ProfileProvider;
};

class UUIDataStore_OnlineStats : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_OnlineStats, UUIDataStore, UObject, 0x9, "Engine", "Engine")

    void* VfTable_IUIListElementProvider;
    void* VfTable_IUIListElementCellProvider;
    TArray<class UClass*> StatsReadClasses{NoInit};
    FName StatsReadName{NoInit};
    FName PlayerNickName{NoInit};
    FName RankName{NoInit};
    FName TotalRowsName{NoInit};
    TArray<class UOnlineStatsRead*> StatsReadObjects{NoInit};
    class UOnlineStatsRead* StatsRead;
    BYTE CurrentReadType;
    FScriptInterface StatsInterface;
    FScriptInterface PlayerInterface;

    void execSortResultsByRank(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_PlayerSettings : public UUIDataStore_Settings
{
    DECLARE_CLASS(UUIDataStore_PlayerSettings, UUIDataStore_Settings, UObject, 0xc, "Engine", "Game")

    TArray<FString> PlayerSettingsProviderClassNames{NoInit};
    TArray<class UClass*> PlayerSettingsProviderClasses{NoInit};
    TArray<class UPlayerSettingsProvider*> PlayerSettings{NoInit};
    INT PlayerIndex;

    void execGetPlayerOwner(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_Remote : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Remote, UUIDataStore, UObject, 0x9, "Engine", "Engine")

};

class UUIDataStore_SessionSettings : public UUIDataStore_Settings
{
    DECLARE_CLASS(UUIDataStore_SessionSettings, UUIDataStore_Settings, UObject, 0xc, "Engine", "Game")

    TArray<FString> SessionSettingsProviderClassNames{NoInit};
    TArray<class UClass*> SessionSettingsProviderClasses{NoInit};
    TArray<class USessionSettingsProvider*> SessionSettings{NoInit};
};

class UUIDataStore_Strings : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Strings, UUIDataStore, UObject, 0x8, "Engine", "Engine")

    TArray<class UUIConfigFileProvider*> LocFileProviders{NoInit};
};

class UUIDataStorePublisher : public UUIDataStoreSubscriber
{
    DECLARE_CLASS(UUIDataStorePublisher, UUIDataStoreSubscriber, UObject, 0x4001, "Engine", "Engine")

};

class UUIDynamicFieldProvider : public UUIDataProvider
{
    DECLARE_CLASS(UUIDynamicFieldProvider, UUIDataProvider, UObject, 0x0, "Engine", "Engine")

    TArray<FUIProviderScriptFieldValue> PersistentDataFields{NoInit};
    TArray<FUIProviderScriptFieldValue> RuntimeDataFields{NoInit};

    void execSetField(FFrame& Stack, RESULT_DECL);
    void execGetField(FFrame& Stack, RESULT_DECL);
    void execClearFields(FFrame& Stack, RESULT_DECL);
    void execFindFieldIndex(FFrame& Stack, RESULT_DECL);
    void execRemoveField(FFrame& Stack, RESULT_DECL);
    void execAddField(FFrame& Stack, RESULT_DECL);
};

class UUIStyle_Data : public UUIRoot
{
    DECLARE_CLASS(UUIStyle_Data, UUIRoot, UObject, 0x1, "Engine", "Engine")

    FString UIEditorControlClass{NoInit};
    FLinearColor StyleColor;
    BITFIELD bEnabled : 1;
    BITFIELD bDirty : 1;
};

class UUIStyle_Combo : public UUIStyle_Data
{
    DECLARE_CLASS(UUIStyle_Combo, UUIStyle_Data, UObject, 0x0, "Engine", "Engine")

    FStyleDataReference ImageStyle;
    FStyleDataReference TextStyle;
};

class UUIString : public UUIRoot
{
    DECLARE_CLASS(UUIString, UUIRoot, UUIScreenObject, 0x8, "Engine", "Engine")

    TArray<void*> Nodes{NoInit};
    class UUIStyle_Combo* DefaultStringStyle;
    BYTE StringClipMode;
    BYTE StringClipAlignment;
    FVector2D StringExtent;

    void execGetValue(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
};

class UUIEditboxString : public UUIString
{
    DECLARE_CLASS(UUIEditboxString, UUIString, UUIEditBox, 0x8, "Engine", "Engine")

};

class UUIEvent_ValueChanged : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_ValueChanged, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_CheckValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_CheckValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

};

class UUIEvent_ListIndexChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_ListIndexChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

    INT PreviousIndex;
    INT CurrentIndex;
};

class UUIEvent_MetaObject : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_MetaObject, UUIEvent, UObject, 0x8, "Engine", "Engine")

    void* VfTable_FCallbackEventDevice;
};

class UUIEvent_ProcessInput : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_ProcessInput, UUIEvent, UObject, 0x8, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    TMap<FName, FInputKeyAction> ActionMap{NoInit};
};

class UUIEvent_ProgressBarValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_ProgressBarValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

};

class UUIEvent_Scene : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_Scene, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_SliderValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_SliderValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

};

class UUIEvent_SubmitData : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_SubmitData, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_SubmitListData : public UUIEvent_SubmitData
{
    DECLARE_CLASS(UUIEvent_SubmitListData, UUIEvent_SubmitData, UObject, 0x0, "Engine", "Engine")

    INT SelectedItem;
};

class UUIEvent_SubmitTextData : public UUIEvent_SubmitData
{
    DECLARE_CLASS(UUIEvent_SubmitTextData, UUIEvent_SubmitData, UObject, 0x0, "Engine", "Engine")

    FString Value{NoInit};
    BITFIELD bClearValue : 1;
};

class UUIEvent_TextValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_TextValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

};

class UUIEventContainer : public UInterface
{
    DECLARE_CLASS(UUIEventContainer, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIResourceDataProvider : public UUIPropertyDataProvider
{
    DECLARE_CLASS(UUIResourceDataProvider, UUIPropertyDataProvider, UObject, 0x9, "Engine", "Engine")

    void* VfTable_IUIListElementCellProvider;
};

class UUIInputConfiguration : public UUIRoot
{
    DECLARE_CLASS(UUIInputConfiguration, UUIRoot, UObject, 0x4, "Engine", "Input")

    TArray<FUIInputAliasClassMap> WidgetInputAliases{NoInit};
    TArray<FUIAxisEmulationDefinition> AxisEmulationDefinitions{NoInit};
};

class UUIInteraction : public UInteraction
{
    DECLARE_CLASS(UUIInteraction, UInteraction, UGameViewportClient, 0xc, "Engine", "Engine")

    void* VfTable_FExec;
    void* VfTable_FGlobalDataStoreClientManager;
    class UClass* SceneClientClass;
    class UGameUISceneClient* SceneClient;
    FString UISkinName{NoInit};
    TArray<FName> UISoundCueNames{NoInit};
    class UDataStoreClient* DataStoreManager;
    FScriptMap WidgetInputAliasLookupTable{NoInit};
    BITFIELD bProcessInput : 1;
    BITFIELD bCaptureUnprocessedInput : 1;
    FLOAT UIJoystickDeadZone;
    FLOAT UIAxisMultiplier;
    FLOAT AxisRepeatDelay;
    FScriptMap AxisEmulationDefinitions{NoInit};
    FUIAxisEmulationData AxisInputEmulation[4]{NoInit, NoInit, NoInit, NoInit};

    void execCreateScene(FFrame& Stack, RESULT_DECL);
    void execCreateTransientWidget(FFrame& Stack, RESULT_DECL);
    void execPlayUISound(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreClient(FFrame& Stack, RESULT_DECL);
    void execGetPlayerControllerId(FFrame& Stack, RESULT_DECL);
    void execGetPlayerIndex(FFrame& Stack, RESULT_DECL);
    void execGetPlayerCount(FFrame& Stack, RESULT_DECL);
};

class UUILabel : public UUIObject
{
    DECLARE_CLASS(UUILabel, UUIObject, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStoreSubscriber;
    void* VfTable_IUIStringRenderer;
    FUIDataStoreBinding DataSource{NoInit};
    class UUIComp_DrawString* StringRenderComponent;
    class UUIComp_DrawImage* LabelBackground;

    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetTextAlignment(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
};

class UUILabelButton : public UUIButton
{
    DECLARE_CLASS(UUILabelButton, UUIButton, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStorePublisher;
    FUIDataStoreBinding CaptionDataSource{NoInit};
    class UUIComp_DrawString* StringRenderComponent;

    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetTextAlignment(FFrame& Stack, RESULT_DECL);
    void execSetCaption(FFrame& Stack, RESULT_DECL);
};

class UUILayerBase : public UUIRoot
{
    DECLARE_CLASS(UUILayerBase, UUIRoot, UObject, 0x1, "Engine", "Engine")

};

class UUIList : public UUIObject
{
    DECLARE_CLASS(UUIList, UUIObject, UObject, 0x0, "Engine", "Engine")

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
    BITFIELD : 0;
    BITFIELD bEnableMultiSelect : 1;
    BITFIELD bEnableVerticalScrollbar : 1;
    BITFIELD bInitializeScrollbars : 1;
    BITFIELD bAllowDisabledItemSelection : 1;
    class UUIScrollbar* VerticalScrollbar;
    FUIStyleReference GlobalCellStyle[3]{NoInit, NoInit, NoInit};
    FUIStyleReference SelectionOverlayStyle{NoInit};
    FUIStyleReference ItemOverlayStyle[3]{NoInit, NoInit, NoInit};
    BITFIELD bDisplayDataBindings : 1;
    FUIDataStoreBinding DataSource{NoInit};
    FScriptInterface DataProvider;
    TArray<INT> Items{NoInit};
    TArray<INT> SelectedIndices{NoInit};
    class UUIComp_ListElementSorter* SortComponent;
    class UUIComp_ListPresenter* CellDataComponent;
    FName SubmitDataSuccessCue{NoInit};
    FName SubmitDataFailedCue{NoInit};
    FName DecrementIndexCue{NoInit};
    FName IncrementIndexCue{NoInit};
    FScriptDelegate __OnSubmitSelection__Delegate{NoInit};

    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execCanSelectElement(FFrame& Stack, RESULT_DECL);
    void execIsElementEnabled(FFrame& Stack, RESULT_DECL);
    void execSetTopIndex(FFrame& Stack, RESULT_DECL);
    void execSetIndex(FFrame& Stack, RESULT_DECL);
    void execGetCurrentItem(FFrame& Stack, RESULT_DECL);
    void execGetSelectedItems(FFrame& Stack, RESULT_DECL);
    void execGetRowHeight(FFrame& Stack, RESULT_DECL);
    void execGetColumnWidth(FFrame& Stack, RESULT_DECL);
    void execGetColumnCount(FFrame& Stack, RESULT_DECL);
    void execGetRowCount(FFrame& Stack, RESULT_DECL);
    void execGetItemCount(FFrame& Stack, RESULT_DECL);
    void execScrollVertical(FFrame& Stack, RESULT_DECL);
};

class UUIListElementCellProvider : public UInterface
{
    DECLARE_CLASS(UUIListElementCellProvider, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIListElementProvider : public UInterface
{
    DECLARE_CLASS(UUIListElementProvider, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIListString : public UUIString
{
    DECLARE_CLASS(UUIListString, UUIString, UUIList, 0x8, "Engine", "Engine")

};

class UUINumericEditBox : public UUIEditBox
{
    DECLARE_CLASS(UUINumericEditBox, UUIEditBox, UObject, 0x0, "Engine", "Engine")

    FUIStyleReference IncrementStyle{NoInit};
    FUIStyleReference DecrementStyle{NoInit};
    class UUINumericEditBoxButton* IncrementButton;
    class UUINumericEditBoxButton* DecrementButton;
    FUIRangeData NumericValue;
    INT DecimalPlaces;
    FUIScreenValue_Bounds IncButton_Position;
    FUIScreenValue_Bounds DecButton_Position;

    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetNumericValue(FFrame& Stack, RESULT_DECL);
    void execSetNumericValue(FFrame& Stack, RESULT_DECL);
    void execDecrementValue(FFrame& Stack, RESULT_DECL);
    void execIncrementValue(FFrame& Stack, RESULT_DECL);
};

class UUINumericEditBoxButton : public UUIButton
{
    DECLARE_CLASS(UUINumericEditBoxButton, UUIButton, UObject, 0x0, "Engine", "Engine")

    FScriptDelegate __OnButtonClicked__Delegate{NoInit};
    FScriptDelegate __OnButtonReleased__Delegate{NoInit};
    FScriptDelegate __OnButtonDragged__Delegate{NoInit};
};

class UUIProgressBar : public UUIObject
{
    DECLARE_CLASS(UUIProgressBar, UUIObject, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStorePublisher;
    class UUITexture* Background;
    class UUITexture* BarFill;
    class UUITexture* Overlay;
    FTextureCoordinates BackgroundCoordinates;
    FTextureCoordinates BarFillCoordinates;
    FTextureCoordinates OverlayCoordinates;
    BITFIELD bDrawOverlay : 1;
    FUIDataStoreBinding DataSource{NoInit};
    FUIRangeData ProgressBarValue;
    BYTE ProgressBarOrientation;
    FUIStyleReference FillStyle{NoInit};
    FUIStyleReference OverlayStyle{NoInit};

    void execGetValue(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetOverlayImage(FFrame& Stack, RESULT_DECL);
    void execSetFillImage(FFrame& Stack, RESULT_DECL);
    void execSetBackgroundImage(FFrame& Stack, RESULT_DECL);
};

class UUISafeRegionPanel : public UUIContainer
{
    DECLARE_CLASS(UUISafeRegionPanel, UUIContainer, UObject, 0x0, "Engine", "Engine")

    BYTE RegionType;
    TArray<FLOAT> RegionPercentages{NoInit};
};

class UUIScene : public UUIScreenObject
{
    DECLARE_CLASS(UUIScene, UUIScreenObject, UObject, 0x0, "Engine", "Engine")

    void* VfTable_FCallbackEventDevice;
    FName SceneTag{NoInit};
    class UUISceneClient* SceneClient;
    class USceneDataStore* SceneData;
    class ULocalPlayer* PlayerOwner;
    TArray<FUIDockingNode> DockingStack{NoInit};
    TArray<class UUIObject*> RenderStack{NoInit};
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
    FName SceneOpenedCue{NoInit};
    FName SceneClosedCue{NoInit};
    class UUILayerBase* SceneLayerRoot;
    FScriptDelegate __GetSceneInputMode__Delegate{NoInit};
    FScriptDelegate __OnSceneActivated__Delegate{NoInit};
    FScriptDelegate __OnSceneDeactivated__Delegate{NoInit};

    void execIsSceneActive(FFrame& Stack, RESULT_DECL);
    void execGetWorldInfo(FFrame& Stack, RESULT_DECL);
    void execSetSceneInputMode(FFrame& Stack, RESULT_DECL);
    void execGetPreviousScene(FFrame& Stack, RESULT_DECL);
    void execUnbindSubscribers(FFrame& Stack, RESULT_DECL);
    void execSaveSceneDataValues(FFrame& Stack, RESULT_DECL);
    void execLoadSceneDataValues(FFrame& Stack, RESULT_DECL);
    void execGetSceneDataStore(FFrame& Stack, RESULT_DECL);
    void execResolveScenePositions(FFrame& Stack, RESULT_DECL);
    void execRebuildDockingStack(FFrame& Stack, RESULT_DECL);
};

class UUIScrollbar : public UUIObject
{
    DECLARE_CLASS(UUIScrollbar, UUIObject, UObject, 0x0, "Engine", "Engine")

    class UUITexture* Background;
    FTextureCoordinates BackgroundCoordinates;
    class UUINumericEditBoxButton* IncrementButton;
    class UUINumericEditBoxButton* DecrementButton;
    class UUINumericEditBoxButton* MarkerButton;
    FUIStyleReference IncrementStyle{NoInit};
    FUIStyleReference DecrementStyle{NoInit};
    FUIStyleReference MarkerStyle{NoInit};
    INT NudgeValue;
    FLOAT NudgeMultiplier;
    FLOAT NudgePercent;
    FLOAT MarkerPosPercent;
    FLOAT MarkerSizePercent;
    FUIScreenValue BarWidth;
    FUIScreenValue ButtonsExtent;
    BYTE ScrollbarOrientation;
    BITFIELD : 0;
    BITFIELD bAddCornerPadding : 1;
    FUIScreenValue_Position MousePosition;
    INT MousePositionDelta;
    BITFIELD bInitializeMarker : 1;
    FScriptDelegate __OnScrollActivity__Delegate{NoInit};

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
    DECLARE_CLASS(UUIScrollFrame, UUIContainer, UObject, 0x0, "Engine", "Engine")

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
    void execInsertChild(FFrame& Stack, RESULT_DECL);
};

class UUISequence : public USequence
{
    DECLARE_CLASS(UUISequence, USequence, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIEventContainer;
    TArray<class UUIEvent*> UIEvents{NoInit};

    void execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL);
    void execRemoveSequenceObject(FFrame& Stack, RESULT_DECL);
    void execAddSequenceObject(FFrame& Stack, RESULT_DECL);
    void execGetUIEvents(FFrame& Stack, RESULT_DECL);
    void execGetOwner(FFrame& Stack, RESULT_DECL);
};

class UUISlider : public UUIObject
{
    DECLARE_CLASS(UUISlider, UUIObject, UObject, 0x0, "Engine", "Engine")

    void* VfTable_IUIDataStorePublisher;
    class UUITexture* Background;
    class UUITexture* SliderBar;
    class UUITexture* Marker;
    FTextureCoordinates BackgroundCoordinates;
    FTextureCoordinates BarCoordinates;
    FTextureCoordinates MarkerCoordinates;
    FUIDataStoreBinding DataSource{NoInit};
    class UUIComp_DrawStringSlider* CaptionRenderComponent;
    FUIRangeData SliderValue;
    FLOAT MinValue;
    FLOAT MaxValue;
    FLOAT CurrentValue;
    FLOAT NudgeValue;
    BITFIELD bIntValuesOnly : 1;
    BITFIELD bRenderCaption : 1;
    BITFIELD : 0;
    BYTE SliderOrientation;
    FUIScreenValue BarSize;
    FUIScreenValue MarkerHeight;
    FUIScreenValue MarkerWidth;
    FUIStyleReference BarStyle{NoInit};
    FUIStyleReference MarkerStyle{NoInit};
    FUIStyleReference CaptionStyle{NoInit};
    FName IncrementCue{NoInit};
    FName DecrementCue{NoInit};

    void execGetValue(FFrame& Stack, RESULT_DECL);
    void execSetValue(FFrame& Stack, RESULT_DECL);
    void execSaveSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execClearBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execGetBoundDataStores(FFrame& Stack, RESULT_DECL);
    void execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetDataStoreBinding(FFrame& Stack, RESULT_DECL);
    void execSetMarkerImage(FFrame& Stack, RESULT_DECL);
    void execSetBarImage(FFrame& Stack, RESULT_DECL);
    void execSetBackgroundImage(FFrame& Stack, RESULT_DECL);
};

class UUIState : public UUIRoot
{
    DECLARE_CLASS(UUIState, UUIRoot, UObject, 0x1, "Engine", "Engine")

    void* VfTable_IUIEventContainer;
    class UUIStateSequence* StateSequence;
    TArray<FInputKeyAction> StateInputActions{NoInit};
    TArray<FInputKeyAction> DisabledInputActions{NoInit};
    FName MouseCursorName{NoInit};
    BYTE PlayerIndexMask;

    void execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL);
    void execRemoveSequenceObject(FFrame& Stack, RESULT_DECL);
    void execAddSequenceObject(FFrame& Stack, RESULT_DECL);
    void execGetUIEvents(FFrame& Stack, RESULT_DECL);
    void execIsActiveForPlayer(FFrame& Stack, RESULT_DECL);
};

class UUIState_Active : public UUIState
{
    DECLARE_CLASS(UUIState_Active, UUIState, UObject, 0x0, "Engine", "Engine")

};

class UUIState_Disabled : public UUIState
{
    DECLARE_CLASS(UUIState_Disabled, UUIState, UObject, 0x0, "Engine", "Engine")

};

class UUIState_Enabled : public UUIState
{
    DECLARE_CLASS(UUIState_Enabled, UUIState, UObject, 0x0, "Engine", "Engine")

};

class UUIState_Focused : public UUIState
{
    DECLARE_CLASS(UUIState_Focused, UUIState, UObject, 0x0, "Engine", "Engine")

};

class UUIState_Pressed : public UUIState
{
    DECLARE_CLASS(UUIState_Pressed, UUIState, UObject, 0x0, "Engine", "Engine")

};

class UUIStateSequence : public UUISequence
{
    DECLARE_CLASS(UUIStateSequence, UUISequence, UObject, 0x0, "Engine", "Engine")


    void execGetOwnerState(FFrame& Stack, RESULT_DECL);
};

class UUIStringRenderer : public UInterface
{
    DECLARE_CLASS(UUIStringRenderer, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIStyle : public UUIRoot
{
    DECLARE_CLASS(UUIStyle, UUIRoot, UUISkin, 0x0, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    FSTYLE_ID StyleID;
    FName StyleTag{NoInit};
    FString StyleName{NoInit};
    class UClass* StyleDataClass;
    TMap<class UUIState*, class UUIStyle_Data*> StateDataMap{NoInit};

    void execGetStyleForStateByClass(FFrame& Stack, RESULT_DECL);
    void execGetStyleForState(FFrame& Stack, RESULT_DECL);
};

class UUIStyle_Image : public UUIStyle_Data
{
    DECLARE_CLASS(UUIStyle_Image, UUIStyle_Data, UObject, 0x0, "Engine", "Engine")

    class USurface* DefaultImage;
    FTextureCoordinates Coordinates;
    FUIImageAdjustmentData AdjustmentType[2];
};

class UUIStyle_Text : public UUIStyle_Data
{
    DECLARE_CLASS(UUIStyle_Text, UUIStyle_Data, UObject, 0x0, "Engine", "Engine")

    class UFont* StyleFont;
    FUITextAttributes Attributes;
    BYTE Alignment[2];
};

class UUIStyleResolver : public UInterface
{
    DECLARE_CLASS(UUIStyleResolver, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIToggleButton : public UUIButton
{
    DECLARE_CLASS(UUIToggleButton, UUIButton, UObject, 0x0, "Engine", "Engine")

};

class AVolumePathNode : public APathNode
{
    DECLARE_CLASS(AVolumePathNode, APathNode, UObject, 0x0, "Engine", "Engine")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823aef18
};

class UWallTransReachSpec : public UForcedReachSpec
{
    DECLARE_CLASS(UWallTransReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")


    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class AWeapon : public AInventory
{
    DECLARE_CLASS(AWeapon, AInventory, UObject, 0x5, "Engine", "Game")

    BYTE CurrentFireMode;
    TArray<BYTE> ShouldFireOnRelease{NoInit};
    TArray<BYTE> WeaponFireTypes{NoInit};
    TArray<FName> FiringStatesArray{NoInit};
    TArray<class UClass*> WeaponProjectiles{NoInit};
    TArray<FLOAT> FireInterval{NoInit};
    TArray<FLOAT> Spread{NoInit};
    TArray<FLOAT> InstantHitDamage{NoInit};
    TArray<FLOAT> InstantHitMomentum{NoInit};
    TArray<class UClass*> InstantHitDamageTypes{NoInit};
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
    DECLARE_CLASS(UWindDirectionalSourceComponent, UActorComponent, UObject, 0x0, "Engine", "Engine")

    void SetParentToWorld(const FMatrix& parentToWorld) override;
    FVector Direction;
    FLOAT Strength;
    FLOAT Phase;
    FLOAT Frequency;
};

class UWindPointSourceComponent : public UActorComponent
{
    DECLARE_CLASS(UWindPointSourceComponent, UActorComponent, UObject, 0x0, "Engine", "Engine")

    void SetParentToWorld(const FMatrix& parentToWorld) override;
    FVector Position;
    FLOAT Strength;
    FLOAT Phase;
    FLOAT Frequency;
    FLOAT Radius;
    FLOAT Duration;
};

class AWorldInfo : public AZoneInfo
{
    DECLARE_CLASS(AWorldInfo, AZoneInfo, UObject, 0x804, "Engine", "Game")

    FLOAT GetGravityZ() override; // 823bde30
    // the volume with the highest priority at location, or the one that is everywhere
    APhysicsVolume* GetPhysicsVolume(const FVector& location, AActor* actor, UBOOL bUseTouch); // 823a2030
    APhysicsVolume* GetDefaultPhysicsVolume(); // 823a1f70
    void SetZone(UBOOL bTest, UBOOL bForceRefresh) override {} // 0x16c, 82482408
    void SetVolumes(const TArray<AActor*>& volumes) override {} // 0x170, 82482408
    void PostLoad() override;
    FPostProcessSettings DefaultPostProcessSettings;
    class APostProcessVolume* HighestPriorityPostProcessVolume;
    FReverbSettings DefaultReverbSettings;
    class AReverbVolume* HighestPriorityReverbVolume;
    TArray<class ULevelStreaming*> StreamingLevels{NoInit};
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
    TArray<class UEdLayer*> Layers{NoInit};
    class UBookMark* BookMarks[10];
    FLOAT TimeDilation;
    FLOAT TimeSeconds;
    FLOAT RealTimeSeconds;
    FLOAT DeltaSeconds;
    FLOAT PauseDelay;
    FLOAT RealTimeToUnPause;
    class APlayerReplicationInfo* Pauser;
    class ULevelSummary* Summary;
    FString VisibleGroups{NoInit};
    FString SelectedGroups{NoInit};
    class UTexture2D* DefaultTexture;
    class UTexture2D* WireframeTexture;
    class UTexture2D* WhiteSquareTexture;
    class UTexture2D* LargeVertex;
    class UTexture2D* BSPVertex;
    TArray<FString> DeferredExecs{NoInit};
    class AGameReplicationInfo* GRI;
    BYTE NetMode;
    FString ComputerName{NoInit};
    FString EngineVersion{NoInit};
    FString MinNetVersion{NoInit};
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
    FString NextURL{NoInit};
    FLOAT NextSwitchCountdown;
    INT PackedLightAndShadowMapTextureSize;
    FVector DefaultColorScale;
    TArray<class UClass*> GameTypesSupportedOnThisMap{NoInit};
    TArray<FName> PreparingLevelNames{NoInit};
    TArray<FName> CommittedLevelNames{NoInit};
    class USeqAct_CrossFadeMusicTracks* LastMusicAction;
    FMusicTrackStruct LastMusicTrack{NoInit};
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
    void execVerifyNavList(FFrame& Stack, RESULT_DECL);
    void execIsDemoBuild(FFrame& Stack, RESULT_DECL);
    void execGetLocalURL(FFrame& Stack, RESULT_DECL);
    void execGetGravityZ(FFrame& Stack, RESULT_DECL);
};
