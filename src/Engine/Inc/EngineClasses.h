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
class FCanvas;
class FConfigFile;
class FMaterialCompiler;
class FMaterialInstance;
class FMaterialInstanceConstant;
class FMaterialResource;
class FRBPhysScene;
class FSceneCaptureProbe;
class FTerrainMaterial;
class FTextureResource;
class FViewport;
class IUIEventContainer;
class NxActor;
class NxJoint;
class NxSpringAndDamperEffector;
class UActorChannel;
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
class UFunction;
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
class UPackageMap;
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
class USelection;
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
    class ANavigationPoint* Nav{};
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
    void* OctreeNode{};
    class UObject* Owner{};
    BYTE OwnerType{};

    ~FNavigationOctreeObject();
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
    ~FKCachedConvexData_Mirror();
};

// fields whose types only the engine's own code knows. they own what they hold, it goes with the object
struct FStaticLODModels : FIndirectArray_Mirror
{
    ~FStaticLODModels();
};
struct FModelElements : TArray<void*>
{
    ~FModelElements();
};
struct FMorphLODModels : TArray<INT>
{
    ~FMorphLODModels();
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

    UBOOL HasValue() const; // 822f4fa0
    FLOAT GetCurrentValue() const; // 822f4ff8
    UBOOL SetCurrentValue(FLOAT value); // 822f5078
};

struct FUIStyleReference
{
    FName DefaultStyleTag;
    class UClass* RequiredStyleClass;
    FSTYLE_ID AssignedStyleID;
    class UUIStyle* ResolvedStyle;

    FUIStyleReference() = default;
    FUIStyleReference(ENoInit) : DefaultStyleTag(NoInit) {}
    class UUIStyle* GetResolvedStyle(class UUISkin* skin, UBOOL* bChanged = nullptr); // 823618b8
    UBOOL ResolveStyle(class UUISkin* skin); // 82361920
    class UUIStyle* FindStyle(class UUISkin* skin) const; // 82361b20
    FName GetStyleTag(class UUISkin* skin, UBOOL* bFound = nullptr) const; // 82361cb0
    UBOOL IsDefaultStyle(class UUIStyle* style) const; // 82361820
    UBOOL SetStyle(class UUIStyle* style); // 82361e18
    UBOOL IsAllowed(const class UUIStyle* style) const; // whether the style holds the kind of data that is needed
};

struct FUIScreenValue
{
    FLOAT Value;
    BYTE ScaleType;
    BYTE Orientation;

    FLOAT GetValue(class UUIScreenObject* owner, BYTE outputType) const; // 822f55a0
    void SetValue(class UUIScreenObject* owner, FLOAT newValue, BYTE inputType); // 822f5610
};

struct FUIScreenValue_Position
{
    FLOAT Value[2];
    BYTE ScaleType[2]{3, 3};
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

    UBOOL SetDockTarget(BYTE sourceFace, class UUIScreenObject* target, BYTE targetFace); // 822f5f68
    class UUIObject* GetDockTarget(BYTE face) const { return TargetWidget[face] != OwnerWidget ? TargetWidget[face] : nullptr; } // null for a face docked to the scene
    BYTE GetDockTargetFace(BYTE face) const { return TargetWidget[face] ? TargetFace[face] : 4; }
    void ResolveFacePosition(class UUIObject* widget, BYTE face); // 822f5990
    void ResolveRotatedFacePosition(FLOAT position, class UUIObject* widget, BYTE face); // 822f5b70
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

    UBOOL Matches(const FUIImageAdjustmentData& other) const; // 822f6c40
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
    FLOAT DrawX{};
    FLOAT DrawY{};
    FLOAT DrawXL{};
    FLOAT DrawYL{};
    FVector2D Scaling{1.f, 1.f};
    class UFont* DrawFont{};
    BYTE TextAlignment[2]{3, 3};
    FVector2D ImageExtent{};
    FTextureCoordinates DrawCoords{};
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

    void InitializeStyle(class UUIStyle_Data* styleData); // 82361f70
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

    UBOOL AddStyle(class UUIStyle_Data* style); // 82389c18
    UBOOL RemoveStyle(class UUIStyle_Data* style = nullptr); // 82389cd0
    UBOOL RemoveFont(class UFont* font = nullptr); // 82389ad8
    FUIStringNodeModifier(class UUIStyle_Data* style, class UUIState* menuState); // 82389a70

    FUIStringNodeModifier() = default;
    FUIStringNodeModifier(ENoInit) : ModifierStack(NoInit) {}
};

struct FUIStringNode
{
    class UUIDataStore* NodeDataStore;
    struct FUIStringNode* ParentNode;
    FString SourceText;
    FVector2D Extent;
    FVector2D Scaling;
    BITFIELD bForceWrap : 1;

    explicit FUIStringNode(const TCHAR* sourceText); // 822ba218
    virtual ~FUIStringNode() = default; // 0x00, 823850d8
    virtual void InitializeStyle(const FUIStyleDataContainer& style) = 0; // 0x04
    virtual void InitializeStyle(class UUIStyle_Data* style) = 0; // 0x08
    virtual void CalculateExtent(FLOAT defaultLineHeight) = 0; // 0x0c
    virtual const TCHAR* GetValue(UBOOL bProcessed) const; // 0x10, 82388d48
    virtual void Render_Node(class FCanvas* canvas, const FRenderParameters& parameters) {} // 0x14, 82482408
    virtual void AddReferencedObjects(UObject* owner, TArray<UObject*>& objects) {} // 0x18, 82482408
    virtual void Serialize(FArchive& ar) {} // 0x1c, 82482408
    virtual UBOOL IsTextNode() const = 0; // 0x20
    virtual UBOOL IsImageNode() const = 0; // 0x24
    virtual UBOOL IsNestedMarkupParent() const { return 0; } // 0x28, 82790788
    virtual UBOOL IsFormattedParent() const { return 0; } // 0x2c, 82790788

    FUIStringNode() = default;
    FUIStringNode(ENoInit) : SourceText(NoInit) {}
};

struct FUIStringNode_Text : FUIStringNode
{
    alignas(FUIStringNode) BYTE AfterSuper[0];
    FString RenderedText;
    FUIStyleDataContainer NodeStyleParameters;

    explicit FUIStringNode_Text(const TCHAR* sourceText); // 822ba2f8
    explicit FUIStringNode_Text(const struct FUIStringNode_FormattedNodeParent& parent); // 82388e60
    void SetRenderedText(const TCHAR* text); // 823891f8
    UBOOL IsModifierNode() const; // 823893f0
    void InitializeStyle(const FUIStyleDataContainer& style) override; // 0x04, 82389080
    void InitializeStyle(class UUIStyle_Data* style) override; // 0x08, 82389008
    void CalculateExtent(FLOAT defaultLineHeight) override; // 0x0c, 82389098
    const TCHAR* GetValue(UBOOL bProcessed) const override; // 0x10, 823892c8
    void Render_Node(class FCanvas* canvas, const FRenderParameters& parameters) override; // 0x14, 82389340
    void AddReferencedObjects(UObject* owner, TArray<UObject*>& objects) override; // 0x18, 82388ff8
    void Serialize(FArchive& ar) override; // 0x1c, 822ba368
    UBOOL IsTextNode() const override { return 1; } // 0x20, 823e2388
    UBOOL IsImageNode() const override { return 0; } // 0x24, 82790788
    virtual FUIStyleDataContainer* GetNodeStyleData() { return &NodeStyleParameters; } // 0x30, 82389090

    FUIStringNode_Text() = default;
    FUIStringNode_Text(ENoInit) : FUIStringNode(NoInit), RenderedText(NoInit) {}
};

struct FUIStringNode_Image : FUIStringNode
{
    alignas(FUIStringNode) BYTE AfterSuper[0];
    FVector2D ForcedExtent;
    class UUITexture* RenderedImage;

    explicit FUIStringNode_Image(const TCHAR* sourceText);
    void InitializeStyle(const FUIStyleDataContainer& style) override; // 0x04, 82389568
    void InitializeStyle(class UUIStyle_Data* style) override; // 0x08, 823894e0
    void CalculateExtent(FLOAT defaultLineHeight) override; // 0x0c, 82389588
    void Render_Node(class FCanvas* canvas, const FRenderParameters& parameters) override; // 0x14, 82389638
    void AddReferencedObjects(UObject* owner, TArray<UObject*>& objects) override; // 0x18, 823894d0
    void Serialize(FArchive& ar) override; // 0x1c, 822ba488
    UBOOL IsTextNode() const override { return 0; } // 0x20, 82790788
    UBOOL IsImageNode() const override { return 1; } // 0x24, 823e2388

    FUIStringNode_Image() = default;
    FUIStringNode_Image(ENoInit) : FUIStringNode(NoInit) {}
};

struct FUIStringNode_NestedMarkupParent : FUIStringNode
{
    alignas(FUIStringNode) BYTE AfterSuper[0];

    explicit FUIStringNode_NestedMarkupParent(const TCHAR* sourceText) : FUIStringNode(sourceText) {}
    void InitializeStyle(const FUIStyleDataContainer& style) override {} // 0x04, 82482408
    void InitializeStyle(class UUIStyle_Data* style) override {} // 0x08, 82482408
    void CalculateExtent(FLOAT defaultLineHeight) override; // 0x0c, 82385128
    UBOOL IsTextNode() const override { return 0; } // 0x20, 82790788
    UBOOL IsImageNode() const override { return 0; } // 0x24, 82790788
    UBOOL IsNestedMarkupParent() const override { return 1; } // 0x28, 823e2388

    FUIStringNode_NestedMarkupParent() = default;
    FUIStringNode_NestedMarkupParent(ENoInit) : FUIStringNode(NoInit) {}
};

struct FUIStringNode_FormattedNodeParent : FUIStringNode_Text
{
    alignas(FUIStringNode_Text) BYTE AfterSuper[0];

    explicit FUIStringNode_FormattedNodeParent(FUIStringNode_Text& node); // 82388d90
    void CalculateExtent(FLOAT defaultLineHeight) override; // 0x0c, 82385128
    void Render_Node(class FCanvas* canvas, const FRenderParameters& parameters) override {} // 0x14, 82482408
    UBOOL IsFormattedParent() const override { return 1; } // 0x2c, 823e2388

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
    TMap<FName, FName> InputAliasLookupTable;

    FUIInputAliasMap() = default;
    FUIInputAliasMap(ENoInit) : InputAliasLookupTable(NoInit) {}
};

struct FUIInputAliasClassMap
{
    class UClass* WidgetClass;
    TArray<FUIInputAliasStateMap> WidgetStates;
    TMap<class UClass*, FUIInputAliasMap> StateLookupTable;
    TMap<class UClass*, struct FUIInputAliasStateMap*> StateStructLookupTable;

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

    UBOOL GetProviders(TArray<class UUIDataProvider*>& providers) const; // 822bd2b8
    FUIDataProviderField(FName tag, BYTE type, class UUIDataProvider* provider); // 822bd258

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

    UBOOL HasValue() const; // 822bd380

    FUIProviderScriptFieldValue() = default;
    FUIProviderScriptFieldValue(ENoInit) : PropertyTag(NoInit), StringValue(NoInit), ArrayValue(NoInit) {}
};

struct FUIProviderFieldValue : FUIProviderScriptFieldValue
{
    alignas(FUIProviderScriptFieldValue) BYTE AfterSuper[0];
    struct FUIStringNode* CustomStringNode;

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

    FSettingsData() : Type(SDT_Empty), Value1(0), Value2(nullptr) {}
    FSettingsData(ENoInit) {}
    FSettingsData(const FSettingsData& other); // 822f8910
    FSettingsData& operator=(const FSettingsData& other); // 822f8978
    ~FSettingsData() { Empty(); }
    void Empty(); // 822f8cc8
    void SetData(INT value); // 822f8ab8
    void SetData(QWORD value); // 822f8c60
    void SetData(const TCHAR* value); // 822f8a00
    void SetData(DOUBLE value); // 822f8b20
    void SetData(FLOAT value); // 822f8b80
    void SetData(DWORD size, const BYTE* data); // 822f8be0
    // each gives zero when the type is another one
    INT GetInt() const { return Type == SDT_Int32 ? Value1 : 0; }
    // where a value of 64 bits lies: over both values as on the console, or in the pointer's place where that is large enough
    void* Get64Bits() { return reinterpret_cast<BYTE*>(this) + (sizeof(void*) == sizeof(QWORD) ? offsetof(FSettingsData, Value2) : offsetof(FSettingsData, Value1)); }
    const void* Get64Bits() const { return const_cast<FSettingsData*>(this)->Get64Bits(); }
    FLOAT GetFloat() const;
    DOUBLE GetDouble() const;
    const TCHAR* GetString() const { return Type == SDT_String && Value2 ? static_cast<const TCHAR*>(Value2) : TEXT(""); }
    FString ToString() const; // 822f8d20
    UBOOL FromString(const FString& text); // 822f8e88
};

struct FSettingsProperty
{
    INT PropertyId;
    FSettingsData Data;

    FSettingsProperty() = default;
    FSettingsProperty(ENoInit) : Data(NoInit) {}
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

    FOnlineProfileSetting() = default;
    FOnlineProfileSetting(ENoInit) : ProfileSetting(NoInit) {}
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

    FOnlineStatsColumn() = default;
    FOnlineStatsColumn(ENoInit) : StatValue(NoInit) {}
};

struct FOnlineStatsRow
{
    FUniqueNetId PlayerID;
    FSettingsData Rank;
    FString NickName;
    TArray<FOnlineStatsColumn> Columns;

    FOnlineStatsRow() = default;
    FOnlineStatsRow(ENoInit) : Rank(NoInit), NickName(NoInit), Columns(NoInit) {}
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
    FScriptInterface Subscriber{};
    BYTE RequiredFieldType;
    FString MarkupString;
    FName DataStoreName;
    FName DataStoreField;
    class UUIDataStore* ResolvedDataStore;

    UBOOL ResolveMarkup(FScriptInterface subscriber); // 82389660
    UBOOL GetBindingValue(FUIProviderFieldValue& value) const; // 82389940
    UBOOL SetBindingValue(const FUIProviderScriptFieldValue& value); // 823899d8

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

    void CreateValueString();
    void BindTo(void* container, class UUIList* list);
    void ResolveStyle(INT state); // 823418c8
    void ApplyStyle(); // 823419a8
    void SetValue(const struct FUIListItemDataBinding& source, FName field); // 82341770

    FUIListElementCell() = default;
    FUIListElementCell(ENoInit) : CellStyle{NoInit, NoInit, NoInit} {}
};

struct FUIListElementCellTemplate : FUIListElementCell
{
    alignas(FUIListElementCell) BYTE AfterSuper[0];
    FName CellDataField;
    FUIScreenValue CellSize;

    void CopyTo(const struct FUIListItemDataBinding& source, FUIListElementCell& cell) const; // 82341a38
    void SetField(const FScriptInterface& schemaProvider, FName field); // 82341b70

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
    class UUIStyle* OwnerStyle{};
    FSTYLE_ID SourceStyleID;
    class UUIStyle* SourceStyle;
    class UUIState* SourceState;
    class UUIStyle_Data* CustomStyleData{};

    class UUIStyle_Data* GetStyleData() const; // 823615d0
    UBOOL IsCustomStyle() const; // 82361560
    UBOOL IsDirty() const; // 82361688
    UBOOL Matches(const FStyleDataReference& other) const; // 82361728
};

struct FUIAxisEmulationData
{
    FName CurrentRepeatKey;
    FLOAT NextRepeatTime;
    BITFIELD bEnabled : 1;

    FUIAxisEmulationData() : NextRepeatTime(0.f), bEnabled(1) {}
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
    virtual void BoundProjectileVelocity(); // 0x18c, 823c75c8
    void SetCollision(UBOOL bNewCollideActors, UBOOL bNewBlockActors, UBOOL bNewIgnoreEncroachers); // 82320a08
    virtual void ClearComponents(); // 0x264, 823b5cb0
    virtual void UpdateComponents(UBOOL bCollisionUpdate = 0); // 0x268, 823b5f18
    virtual void ForceUpdateComponents(UBOOL bCollisionUpdate = 0); // 0x26c, 823b60a8
    void eventFellOutOfWorld(UClass* dmgType);
    void eventOutsideWorldBounds();
    void eventCollisionChanged();
    void eventRecoverFromBadStateCode();
    UBOOL FindInterpMoveTrack(UInterpTrackMove*& track, UInterpTrackInst*& trackInst, USeqAct_Interp*& seq); // 82404c98
    virtual FMatrix WorldToLocal() const; // 0x130, 821913d0
    UBOOL eventEncroachingOn(AActor* Other); // 823a27c0
    void eventRanInto(AActor* Other);
    virtual void NotifyBump(AActor* other, const FVector& hitNormal); // 0x144, 8239f420
    virtual void NotifyBumpLevel(const FVector& hitLocation, const FVector& hitNormal) {} // 0x148, 82482408
    virtual UBOOL ActorLineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags); // 0x280, 823b6230
    void eventBump(AActor* Other, FVector HitNormal); // 823a2728
    virtual void Spawned() {} // 0x118, 82482408
    virtual void PreBeginPlay(); // 0x178, 823a1dd0
    virtual void InitRBPhys(); // 0x1c0, 823ba128
    virtual void TermRBPhys(class FRBPhysScene* scene); // 0x1c4, 823ba1d8
    virtual void ConditionalUpdateComponents(UBOOL bCollisionUpdate = 0); // 0x270, 823b6110
    virtual void MarkComponentsAsPendingKill(); // 0x274, 823b5d30
    virtual void SetVolumes(); // 0x174, 823a1680
    virtual class AVolume* GetAVolume() { return nullptr; } // 0x24c, 82790788
    void SetOwner(AActor* newOwner); // 82321b90
    void eventLostChild(AActor* Other); // 82324458
    UBOOL IsControlledByPlayer(); // 82322958, this or its topmost owner
    virtual void InvalidateLightingCache(); // 0x27c, 823b61c8
    void EditorUpdateBase(); // 823a1800
    void EditorUpdateAttachedActors(const TArray<AActor*>& ignoreActors); // 823a19b0
    virtual UBOOL AddMyMarker(AActor* scout) { return 0; } // 0x200, 82790788
    virtual void PrePath() {} // 0x224, 82482408
    virtual void PostPath() {} // 0x228, 82482408
    virtual UBOOL IsVolumeBrush() const { return 0; } // 0x238, 82790788
    virtual void PostEditMove(UBOOL bFinished); // 0x114, 82320480
    void PreEditChange(UProperty* property) override; // 0x3c, 823201a0
    void PostEditChange(UProperty* property) override; // 0x44, 82320268
    void eventBecomeViewTarget(APlayerController* PC);
    void eventEndViewTarget(APlayerController* PC);
    UBOOL eventOverRotated(FRotator& out_Desired, FRotator& out_Actual); // 82372d58
    virtual UBOOL IsABuilderBrush() const { return 0; } // 0x22c, 82790788
    virtual APlayerController* GetOwningPlayerController(); // 0x25c, 821917f0
    virtual UBOOL HasAssociatedLevelGeometry(AActor* other); // 0x20c, 823a3ef8
    virtual void GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel) {} // 0x284, 82482408
    virtual void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown); // 0x104, 82320740
    virtual UBOOL BlockedByVehicle(); // 0x218, 823b94e8
    virtual void CheckForDeprecated(); // 0x220, 823b1e78
    virtual UBOOL IsRelevancyOwnerFor(AActor* replicatedActor, AActor* actorOwner) { return actorOwner == this; } // 0x168, 82323978
    virtual void EditorApplyTranslation(const FVector& deltaTranslation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown); // 0xfc, 82320550
    void eventRigidBodyCollision(class UPrimitiveComponent* HitComponent, class UPrimitiveComponent* OtherComponent, const TArray<FRigidBodyContactInfo>& RigidCollisionData, INT ContactIndex); // 823bd788
    virtual void OnRigidBodyCollision(const struct FRigidBodyCollisionInfo& info0, const struct FRigidBodyCollisionInfo& info1, const TArray<FRigidBodyContactInfo>& contacts); // 0x1c8, 823bcb20
    virtual UBOOL IsReachableWithComponents(); // 0x260, 823b5e18
    virtual void CacheLighting(const struct FLightingCacheOptions& options); // 0x278, 823b6158
    virtual void EditorApplyRotation(const FRotator& deltaRotation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown); // 0x100, 82320588
    virtual UBOOL IsNetRelevantFor(class APlayerController* realViewer, AActor* viewer, const FVector& srcLocation); // 0x160, 823cbfa0
    virtual FLOAT GetNetPriority(const FVector& viewPos, const FVector& viewDir, class APlayerController* viewer, class UActorChannel* channel, FLOAT time, UBOOL bLowBandwidth); // 0x108, 8231e250
    virtual INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel); // 0xe4, 823190d8
    virtual void PreNetReceive(); // 0x11c, 8231e3f0
    virtual void PostNetReceive(); // 0x120, 8231e4f0
    virtual void PostNetReceiveLocation(); // 0x124, 8231eec8
    virtual void PostNetReceiveBase(AActor* newBase); // 0x128, 8231e828
    virtual void GetPredictedVelocity(FVector& velocity) { velocity = Velocity; } // 0xe8, 8231a2f0
    void eventInterpolationStarted(class USeqAct_Interp* InterpAction);
    void eventInterpolationFinished(class USeqAct_Interp* InterpAction);
    void eventInterpolationChanged(class USeqAct_Interp* InterpAction);
    void MarkComponentsAsDirty(); // 823b5dc8
    void eventBeginAnimControl(const TArray<class UAnimSet*>& animSets);
    void eventSetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos);
    void eventFinishAnimControl();
    virtual void PreviewSetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos) {} // 0x1e4, 82482408
    virtual void PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition) {} // 0x1e0
    virtual void PreviewUpdateFaceFX(UBOOL bForceAnim, const FString& groupName, const FString& seqName, FLOAT inPosition) {} // 0x1ec
    virtual void PreviewActorStopFaceFX() {} // 0x1f4
    virtual class UFaceFXAsset* PreviewGetActorFXAsset() { return nullptr; } // 0x1fc
    void eventSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies); // 8240fe40
    class UFaceFXAsset* eventGetActorFaceFXAsset();
    void eventStopActorFaceFXAnim();
    UBOOL eventPlayActorFaceFXAnim(class UFaceFXAnimSet* animSet, const FString& groupName, const FString& seqName); // 8240fd50
    virtual void GetAnimControlSlotDesc(TArray<FAnimSlotDesc>& slotDescs) {} // 0x1d8, 82482408
    virtual void PreviewBeginAnimControl(const TArray<class UAnimSet*>& animSets) {} // 0x1dc, 82482408
    virtual void PreviewFinishAnimControl() {} // 0x1e8, 82482408
    virtual void PreviewActorPlayFaceFX(const FString& groupName, const FString& seqName) {} // 0x1f0, 82482408
    virtual class UAudioComponent* PreviewGetFaceFXAudioComponent() { return nullptr; } // 0x1f8, 82790788
    void SetTimer(FLOAT rate, UBOOL bLoop, FName funcName, class UObject* object); // 8236ce40
    virtual void SetHardAttach(UBOOL bNewHardAttach); // 0x140, 82323760
    void DrawDebugLine(FVector lineStart, FVector lineEnd, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines); // 82371048
    void DrawDebugBox(FVector center, FVector extent, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines); // 823710e0
    void DrawDebugSphere(FVector center, FLOAT radius, INT segments, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines); // 82371810
    void DrawDebugCylinder(FVector start, FVector end, FLOAT radius, INT segments, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines); // 82371aa0
    void DrawDebugCone(FVector origin, FVector direction, FLOAT length, FLOAT angleWidth, FLOAT angleHeight, INT numSides, FColor color, UBOOL bPersistentLines); // 82371e90
    void SyncActorToRBPhysics(); // 823ba240
    virtual FVector GetTargetLocation(class AActor* requestedBy) { return Location; } // 0xe0, 82399a60
    UBOOL ContainsPoint(FVector spot); // 8236fc08
    void AttachComponent(class UActorComponent* newComponent); // 82372538
    void SetForcedInitialReplicatedProperty(class UProperty* propToReplicate, UBOOL bAdd); // 82323988
    void AutonomousPhysics(FLOAT deltaSeconds); // 823bdd48
    UBOOL SetRelativeLocation(FVector newLocation); // 8236b838
    UBOOL ClampRotation(FRotator& out_Rot, FRotator rBase, FRotator rUpperLimits, FRotator rLowerLimits); // 82372630
    void ChartData(const FString& dataName, FLOAT dataValue); // 82322878
    void DrawDebugCoordinateSystem(FVector axisLoc, FRotator axisRot, FLOAT scale, UBOOL bPersistentLines); // 82371628
    UBOOL SetRelativeRotation(FRotator newRotation); // 8236bb78
    UBOOL SetRotation(FRotator newRotation); // 8236bac8
    virtual FString ConsoleCommand(const FString& command, UBOOL bWriteToLog); // 0xc8, 8236a020
    virtual UBOOL IsCurrentBuilderBrush() const { return 0; } // 0x230, 82790788
    UBOOL IsStaticBrush() const; // 823242d8
    void PostRename() override; // 0x48, 82347b00
    void PostLoad() override;
    UBOOL IsStatic() const { return bStatic || (bNoDelete && !bMovable); } // 82324840
    virtual void CheckForErrors(); // 0x21c, 823b1f60
    void PlaySound(class USoundCue* cue, UBOOL bNotReplicated, UBOOL bNoRepToOwner, UBOOL bStopWhenOwnerDestroyed, const FVector* location); // 8236ff40
    virtual void ModifyNxActorDesc(struct NxActorDesc& desc, class UPrimitiveComponent* component) {} // 0x1cc, 82482408
    virtual void PostInitRigidBody(class NxActor* actor, struct NxActorDesc& desc, class UPrimitiveComponent* component) {} // 0x1d0, 82482408
    virtual void PreTermRigidBody(class NxActor* actor) {} // 0x1d4, 82482408
    virtual class APlayerController* GetAPlayerController() { return nullptr; } // 0x23c, 82790788
    UBOOL GetCurrentRBState(struct FRigidBodyState& state); // 823bb368
    void ApplyNewRBState(const struct FRigidBodyState& state); // 823badf8
    UBOOL ProcessRemoteFunction(class UFunction* function, void* parms, struct FFrame* stack) override; // 0xb0, 82370a98
    void FinishDestroy() override; // 8231fef0
    void NetDirty(UProperty* property) override; // 823190b0
    void ProcessEvent(UFunction* function, void* parms, void* result = nullptr) override; // 82320148
    void ProcessUndefinedNative(FFrame& Stack, void* result) override; // 823701f8
    void PreSave() override { EditorUpdateBase(); } // 823a1cb0
    virtual UBOOL IsShown(const struct FSceneView* view) const; // 0xf8, 82323698
    UBOOL IsPendingKill() const override { return bDeleteMe || UObject::IsPendingKill(); } // 0x30, 821917b8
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
    virtual UBOOL CanBlendOutFrom() { return 1; } // 0xdc
    virtual UBOOL CanBlendTo() { return 1; } // 0xe0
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
    virtual void DrawAnimNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight) {} // 0xfc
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
    virtual void InvalidateLightingCache() {} // 0xec, 82482408
    virtual void CacheLighting(const struct FLightingCacheOptions& options) {} // 0xe8, 82482408
    UBOOL IsPendingKill() const override; // 0x30, 824114a0
    void ConditionalUpdateTransform(); // 823b6938
    virtual void SetComponentRBFixed(UBOOL bFixed) {} // 0xf4, 82482408
    virtual void CheckForErrors(); // 0xfc, 823b62d8
    void MarkLightingRequiringRebuild(); // 823b69b8
    virtual void InitComponentRBPhys(UBOOL bFixed) {} // 0xf0, 82482408
    virtual void TermComponentRBPhys(class FRBPhysScene* scene) {} // 0xf8, 82482408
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
    void SetComponentRBFixed(UBOOL bFixed) override; // 0xf4, 824161f8
    virtual void WakeRigidBody(FName boneName = FName()); // 0x150, 824143b0
    virtual UBOOL PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags = 0); // 0x128, 823e2388
    void InitComponentRBPhys(UBOOL bFixed) override; // 0xf0, 82416138
    void TermComponentRBPhys(class FRBPhysScene* scene) override; // 0xf8, 824186b8
    virtual class NxActor* GetNxActor(FName boneName = FName()); // 0x168, 82415ec0
    virtual void SetViewOwnerDepthPriorityGroup(UBOOL bNewUseViewOwnerDepthPriorityGroup, BYTE newViewOwnerDepthPriorityGroup); // 0x1a0, 823fef78
    virtual void SetDepthPriorityGroup(BYTE newDepthPriorityGroup); // 0x19c, 823fee70
    virtual void SetLightingChannels(FLightingChannelContainer newLightingChannels); // 0x198, 823fed78
    virtual void SetLightEnvironment(class ULightEnvironmentComponent* newLightEnvironment); // 0x194, 823fec88
    virtual void SetShadowParent(class UPrimitiveComponent* newShadowParent); // 0x190, 823feb90
    virtual void SetOnlyOwnerSee(UBOOL bNewOnlyOwnerSee); // 0x184, 823fe930
    virtual void SetOwnerNoSee(UBOOL bNewOwnerNoSee); // 0x180, 823fe848
    virtual void SetHidden(UBOOL newHidden); // 0x188, 823fea18
    virtual class URB_BodyInstance* GetRootBodyInstance(); // 0x15c, 82414b28
    virtual void SetNotifyRigidBodyCollision(UBOOL bNewNotifyRigidBodyCollision); // 0x158, 824149f0
    void SetRigidBodyIgnorePawns(UBOOL bNewRigidBodyIgnorePawns); // 82414770
    virtual void SetRBPosition(const FVector& newPos, FName boneName); // 0x148, 82414fc8
    virtual void SetRBAngularVelocity(const FVector& newAngVel, UBOOL bAddToCurrent); // 0x144, 82414df8
    virtual void SetRBLinearVelocity(const FVector& newVel, UBOOL bAddToCurrent); // 0x140, 82414c18
    virtual void AddRadialForce(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff); // 0x13c, 824159d0
    virtual void AddRadialImpulse(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange); // 0x138, 82415758
    virtual void SetRBRotation(const FRotator& newRot, FName boneName); // 0x14c, 82415078
    void PostEditChange(UProperty* property) override; // 823fe148
    virtual UBOOL IsShown(const struct FSceneView* view) const { return 1; } // 0x110
    virtual UBOOL HasUnlitDistortion() const { return 0; } // 0x11c
    virtual UBOOL HasUnlitTranslucency() const { return 0; } // 0x120
    virtual UBOOL UsesSceneColor() const { return 0; } // 0x124
    virtual struct FPrimitiveSceneProxy* CreateSceneProxy() { return nullptr; } // 0x17c
    virtual struct FDecalRenderData* GenerateDecalRenderData(struct FDecalState* decal) const { return nullptr; } // 0x100, 82790788
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 823fe3f8
    virtual UBOOL IsUnlit() const { return 0; } // 0x104
    UBOOL IsReadyForFinishDestroy() override; // 0x24, 823fe4a8
    UBOOL NeedsLoadForClient() const override; // 823fe4b8
    UBOOL NeedsLoadForServer() const override; // 823fe510
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 823fdc08
    void CheckForErrors() override; // 823fe240
    virtual void GetLightMapResolution(INT& width, INT& height) const; // 0x108, 823fd910
    virtual void GetLightAndShadowMapMemoryUsage(INT& lightMapMemory, INT& shadowMapMemory) const { lightMapMemory = shadowMapMemory = 0; } // 0x10c, 823fd910
    virtual UBOOL IsShownInRange(const struct FSceneView* view) const; // 0x114, 823fd978
    virtual void SetHiddenEditor(UBOOL newHidden); // 0x18c, 823fea80
    virtual class URB_BodySetup* GetRBBodySetup() const { return nullptr; } // 0x130, 82790788
    virtual const FKCachedConvexData* GetCachedPhysData(const FVector& scale3D) const { return nullptr; } // 0x134, 82790788
    virtual void Render(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi) {} // 0x170, 82482408
    void DetachDecal(class UDecalComponent* decal); // 823fdc50
    virtual void SetRBCollisionGroup(WORD group); // 0x16c, 82415ed8
    UPrimitiveComponent(); // 823ff918
    void* SceneInfo;
    INT DetachFence{};
    FLOAT LocalToWorldDeterminant;
    FMatrix LocalToWorld;
    FMatrix PreviousLocalToWorld;
    FMatrix PendingPreviousLocalToWorld;
    FMatrix WorldToLocal;
    TArray<void*> DecalList{};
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
    QWORD ZoneMask{};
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

    virtual struct FLightSceneInfo* CreateSceneInfo() const { return nullptr; } // 0x100, 82790788
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 8250e380
    virtual void SetLightAffectsClassification(); // 0x120, 8250eb00
    virtual UBOOL AffectsDynamicOnly() const; // 0x124, 8250e160
    virtual UBOOL AffectsStaticOnly() const; // 0x128, 8250e1e0
    virtual UBOOL AffectsDynamicAndStatic() const; // 0x12c, 8250e2f0
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 8250df88
    UBOOL HasStaticShadowing() const; // 8250ded8
    UBOOL AffectsPrimitive(const UPrimitiveComponent* primitive) const; // 0x104, 8250dbd0
    virtual UBOOL AffectsBounds(const FBoxSphereBounds& bounds) const { return 1; } // 0x108, 823e2388
    virtual FBox GetBoundingBox() const; // 0x10c, 8250fac0
    virtual FPlane GetPosition() const; // 0x110, 8250fb28
    virtual INT GetLightType() const { return 4; } // 0x114, 824d3a10, the number of kinds
    virtual FLinearColor GetDirectIntensity(const FVector& point) const; // 0x118, 8250f398
    void PostEditChange(UProperty* property) override; // 8250e518
    void PostDuplicate() override; // 8250eab8
    void Attach() override; // 8250ebd8
    void UpdateTransform() override; // 8250ec90
    void Detach() override; // 8250f170
    void InvalidateLightingCache() override; // 8250f270
    virtual void UpdateLightGUIDs(); // 0x11c, 8250da80
    virtual void InvalidateLightmapData(); // 0x130, 8250f2d0
    void ValidateLightGUIDs(); // 8250db10
    UBOOL HasProjectedShadowing(const UPrimitiveComponent* primitive) const; // 8250de70
    UBOOL UsesDirectLightMap(UBOOL bForceDirectLightMap) const; // 8250df30
    void UpdateVolumes(); // 8250e910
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
    void PreSave() override; // 8249e418
    void PostLoad() override; // 8249e1c0
    void BeginDestroy() override; // 8249e298
    UBOOL IsReadyForFinishDestroy() override; // 8249e308
    void FinishDestroy() override; // 8249e3b0
    void PreEditChange(UProperty* property) override; // 8249de68
    void PostEditChange(UProperty* property) override; // 8249dea8
    void StripData() override { SourceArt.RemoveBulkData(); } // 8249e478
    virtual void UpdateResource(); // 0xd0, 8249ddf8
    virtual class FTextureResource* CreateResource() { return nullptr; } // 0xd4
    virtual void Compress() { RGBE = CompressionSettings == 5; } // 0xd8, 825a8300
    virtual DWORD GetMaterialType() { return 0x30; } // 0xdc, 825428d0
    virtual UBOOL UpdateStreamingStatus() { return 0; } // 0xe0, true while other mips are on their way
    void ReleaseResource(); // 8249dda0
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
    FByteBulkData SourceArt{};
    BITFIELD bAsyncResourceReleaseHasBeenStarted : 1;
    BITFIELD : 0;
    BYTE CompressionSettings;
    BYTE Filter;
    BYTE LODGroup;
    INT LODBias;
    INT CachedCombinedLODBias;
    FString SourceFilePath{NoInit};
    FString SourceFileTimestamp{NoInit};
    class FTextureResource* Resource;
};

class UTexture2D : public UTexture
{
    DECLARE_CLASS(UTexture2D, UTexture, UObject, 0x0, "Engine", "Engine")

    void Compress() override {} // 0xd8, 82482408
    void InitializeIntrinsicPropertyValues(); // 824c8478
    void Serialize(FArchive& ar) override;
    void SerializeMips(FArchive& ar); // 8253f108
    FLOAT GetSurfaceWidth() const override;
    FLOAT GetSurfaceHeight() const override;
    void BeginDestroy() override; // 8253f318
    FString GetDesc() override; // 8253f4c0
    INT GetResourceSize() override; // 8253fa58
    void UpdateResource() override; // 8253f2a8
    class FTextureResource* CreateResource() override; // 8253f760
    DWORD GetMaterialType() override { return 0x10; } // 824c8488
    UBOOL UpdateStreamingStatus() override; // 8253f548
    void LinkStreaming();
    void UnlinkStreaming(); // 8253f230
    UBOOL CancelPendingMipChangeRequest(); // 8253f5f0
    INT GetSize(INT mipCount) const; // 8253f6e0
    void Init(INT sizeX, INT sizeY); // 8253f358
    TIndirectArray<FTexture2DMipMap> Mips{};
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
    FThreadSafeCounter PendingMipChangeRequestStatus{};
    FTextureLinkedListMirror StreamableTexturesLink{};
    INT MipTailBaseIdx;
};

class USpriteComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(USpriteComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 8253ee88
    void UpdateBounds() override; // 8253eee8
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

    virtual UBOOL CanCreateActor(FString& error) { return 1; } // 0xcc, 823e2388
    virtual class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData); // 0xc8, 824466e0
    virtual void AutoFillFields(class USelection* selection) {} // 0xd0, 82482408
    virtual FString GetMenuName() { return MenuName; } // 0xd4, 821c1e40
    FString MenuName{NoInit};
    INT MenuPriority;
    class UClass* NewActorClass;
    BITFIELD bPlaceable : 1;
    FString SpecificGameName{NoInit};
};

class UActorFactoryAI : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryAI, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82447958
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

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82447f38
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82447ff8
    FString GetMenuName() override; // 0xd4, 824475c0
    void AutoFillFields(class USelection* selection) override; // 0xd0, 82448050
    class USoundCue* AmbientSoundCue;
};

class UActorFactoryAmbientSoundSimple : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryAmbientSoundSimple, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82448098
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82448158
    FString GetMenuName() override; // 0xd4, 824475c0
    void AutoFillFields(class USelection* selection) override; // 0xd0, 824481b0
    class USoundNodeWave* SoundNodeWave;
};

class UActorFactoryArchetype : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryArchetype, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82448590
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82448678
    FString GetMenuName() override; // 0xd4, 82446e38
    void AutoFillFields(class USelection* selection) override; // 0xd0, 824486e0
    class AActor* ArchetypeActor;
};

class UActorFactoryCoverLink : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryCoverLink, UActorFactory, UObject, 0x4, "Engine", "Editor")

};

class UActorFactoryDecal : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryDecal, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82448278
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82448430
    FString GetMenuName() override; // 0xd4, 824484e0
    void AutoFillFields(class USelection* selection) override; // 0xd0, 82448498
    class UMaterialInstance* DecalMaterial;
};

class UActorFactoryDynamicSM : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryDynamicSM, UActorFactory, UObject, 0x5, "Engine", "Editor")

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82446b58
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82446b00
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

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82447318
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82447520
    FString GetMenuName() override; // 0xd4, 824475c0
    void AutoFillFields(class USelection* selection) override; // 0xd0, 82447578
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

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82447680
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 824478b8
    FString GetMenuName() override; // 0xd4, 824475c0
    void AutoFillFields(class USelection* selection) override; // 0xd0, 82447910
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

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82446ee0
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82447298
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

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82447c40
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82447e98
    FString GetMenuName() override; // 0xd4, 82446e38
    void AutoFillFields(class USelection* selection) override; // 0xd0, 82447ef0
    class USkeletalMesh* SkeletalMesh;
    class UAnimSet* AnimSet;
    FName AnimSequenceName{NoInit};
    class UClass* GameplayActorClass;
};

class UActorFactoryStaticMesh : public UActorFactory
{
    DECLARE_CLASS(UActorFactoryStaticMesh, UActorFactory, UObject, 0x4, "Engine", "Editor")

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82446948
    UBOOL CanCreateActor(FString& error) override; // 0xcc, 82446b00
    FString GetMenuName() override; // 0xd4, 82446e38
    void AutoFillFields(class USelection* selection) override; // 0xd0, 82446df0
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

    class AActor* CreateActor(const FVector* location, const FRotator* rotation, const class USeqAct_ActorFactory* factoryData) override; // 0xc8, 82447bd0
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
    virtual UBOOL IsPlayerController() { return bIsPlayer; } // 0x2a8, 821a78c8
    void Spawned() override; // 0x118, 82396210
    UBOOL eventHandlePathObstruction(AActor* BlockedBy); // 823b5ac8
    virtual UBOOL AcceptNearbyPath(AActor* goal) { return 0; } // 0x2bc, 82790788
    void SetRouteCache(ANavigationPoint* endPath, FLOAT startDist, FLOAT endDist); // 82420638
    virtual void MarkEndPoints(ANavigationPoint* endAnchor, AActor* goal, const FVector& goalLocation); // 0x2cc, 8241f1c8
    UBOOL eventAllowDetourTo(class ANavigationPoint* N);
    void eventSetupSpecialPathAbilities();
    void eventSetTeam(INT inTeamIdx);
    void eventPossess(class APawn* inPawn, UBOOL bVehicleTransition);
    void eventEnemyNotVisible();
    void eventGetPlayerViewPoint(FVector& out_Location, FRotator& out_Rotation); // 8218fdc0
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231b568
    UBOOL eventMoverFinished();
    void Serialize(FArchive& ar) override;
    virtual UBOOL Tick(FLOAT deltaSeconds, INT tickType); // 0x10c, 823cb2d8
    virtual void RouteCache_InsertItem(ANavigationPoint* nav, INT idx); // 0x294
    virtual void RouteCache_RemoveIndex(INT idx, INT count); // 0x29c
    virtual UBOOL Slot2A4() { return IsPlayerController(); } // 0x2a4, 821a78b8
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
    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 823ffd30
    void UpdateBounds() override; // 82400070
    UBOOL PointCheck(struct FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags = 0) override; // 82400118
    UBOOL LineCheck(struct FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) override; // 82400370
    FLOAT CollisionHeight;
    FLOAT CollisionRadius;

    void execSetSize(FFrame& Stack, RESULT_DECL);
};

class APlayerController : public AController
{
    DECLARE_CLASS(APlayerController, AController, UObject, 0x804, "Engine", "Game")

    UBOOL IsLocalPlayerController() override; // 823962d0
    UBOOL WantsLedgeCheck() override; // 82396510
    // tells the old and the new view target, and the client
    void ChangeViewTarget(AActor* newViewTarget); // 8239a4b8
    INT FindStairRotation(FLOAT deltaTime); // 823979a0
    void eventClientSetViewTarget(AActor* A, FLOAT TransitionTime); // 8239c7f0
    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 82322670
    void PostScriptDestroyed() override; // 0x138, 8239be10
    void SetPlayer(UPlayer* player); // 8231fd58
    void eventClientMessage(const FString& S, FName Type = FName(), FLOAT MsgLifeTime = 0.f); // 8233e088
    virtual void SmoothTargetViewRotation(APawn* targetPawn, FLOAT deltaSeconds); // 0x34c, 8239c660
    virtual void SetShowSubtitles(UBOOL bValue); // 0x344, 8239c6d8
    virtual UBOOL IsShowingSubtitles(); // 0x348, 8239c748
    void eventPreClientTravel();
    virtual void HearSound(class USoundCue* cue, AActor* soundPlayer, const FVector& soundLocation, UBOOL bStopWhenOwnerDestroyed); // 0x350, 82370108
    UBOOL Tick(FLOAT deltaSeconds, INT tickType) override; // 0x10c, 823cb580
    void eventInitInputSystem();
    void eventPlayerTick(FLOAT DeltaTime);
    void eventKickWarning();
    void eventSendClientAdjustment();
    UBOOL IsNetRelevantFor(APlayerController* realViewer, AActor* viewer, const FVector& srcLocation) override; // 0x160, 823cc130
    AActor* GetViewTarget() override; // 0x2e4, 8239a5c0
    FLOAT GetNetPriority(const FVector& viewPos, const FVector& viewDir, class APlayerController* viewer, class UActorChannel* channel, FLOAT time, UBOOL bLowBandwidth) override; // 0x108, 82395d80
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231b720
    UBOOL eventNotifyConnectionLost(); // 82379f80
    void eventClientTravel(const FString& URL, BYTE TravelType, UBOOL bSeamless);
    void eventNotifyDirectorControl(UBOOL bNowControlling);
    FString ConsoleCommand(const FString& command, UBOOL bWriteToLog) override; // 0xc8, 82396fe8
    UBOOL ShouldCheckVisibilityOf(AController* other) override { return 0; } // 0x2b0, 82790788
    UBOOL StopAtLedge() override { return 0; } // 0x2dc, 82790788
    void ServerUpdateLevelVisibility(FName packageName, UBOOL bIsVisible); // 82396770
    void ClientUpdateLevelStreamingStatus(FName packageName, UBOOL bNewShouldBeLoaded, UBOOL bNewShouldBeVisible, UBOOL bNewShouldBlockOnLoad); // 82396620
    UBOOL HasClientLoadedCurrentWorld(); // 8239c4a8
    void ServerNotifyLoadedWorld(FName worldPackageName); // 8239c360
    UBOOL CheckSpeedHack(FLOAT deltaTime); // 82395db0
    virtual void SetViewTarget(class AActor* newViewTarget, FLOAT transitionTime); // 0x340, 8239a800
    virtual void ServerValidationResponse(const FString& response); // 0x33c, 823724f0
    virtual void ClientValidate(const FString& c) {} // 0x338, 82482408
    virtual void SetAudioGroupVolume(FName groupName, FLOAT volume); // 0x334, 823967f0
    virtual void SetAllowMatureLanguage(UBOOL bAllowMatureLanguge); // 0x330, 823967d8
    virtual FString PasteFromClipboard() { return {}; } // 0x32c, 8236a258
    virtual void CopyToClipboard(const FString& text) {} // 0x328, 82482408
    FString GetDefaultURL(const FString& option); // 82396980
    void UpdateURL(const FString& newOption, const FString& newValue, UBOOL bSave1Default); // 823968a0
    virtual void ClientTravel(const FString& URL, BYTE travelType, UBOOL bSeamless); // 0x324, 8236a1a0
    void eventLevelStreamingStatusChanged(class ULevelStreaming* level, UBOOL bShouldBeLoaded, UBOOL bShouldBeVisible, UBOOL bShouldBlockOnLoad); // 821bc208
    void eventClientPrepareMapChange(FName levelName, UBOOL bFirst, UBOOL bLast); // 821b5d48
    class APlayerController* GetAPlayerController() override { return this; } // 82482408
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
    FScriptInterface VoiceInterface{};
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
    virtual UBOOL PrepareForMove(AController* c); // 0xd0, 823b43d0
    UBOOL IsOnPath(const FVector& testLocation, FLOAT collisionRadius); // 823b5730
    // false when the box reaches into the cylinder of the path
    UBOOL NavigationOverlapCheck(const FBox& box); // 823b53f0
    UBOOL IsBlockedFor(APawn* p); // 823b3730
    virtual FVector GetForcedPathSize(ANavigationPoint* nav, AScout* scout); // 0xe4, 823b4d20
    UBOOL DefineFor(ANavigationPoint* begin, ANavigationPoint* dest, APawn* scoutPawn); // 823b4920
    UBOOL FindBestReachable(AScout* scout); // 823b49f0
    void AddToNavigationOctree(); // 823b4ee8
    virtual UBOOL IsProscribed() { return 0; } // 0xd8, 82790788
    void FinishDestroy() override; // 0x28, 823b5a30
    virtual FPlane PathColor(); // 0xdc, 823b47d8
    virtual UBOOL IsForced() { return 0; } // 0xd4, 82790788
    virtual INT AdjustedCostFor(class APawn* p, class ANavigationPoint* anchor, class ANavigationPoint* goal, INT cost); // 0xcc, 823b3ad0
    virtual void AddToDebugRenderProxy(struct FDebugRenderSceneProxy* proxy); // 0xe0, 823b0f30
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

    INT CostFor(APawn* p) override; // 0xc8, 823b3d90
    FPlane PathColor() override; // 82326be0

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class AAIController : public AController
{
    DECLARE_CLASS(AAIController, AController, UObject, 0x0, "Engine", "Engine")

    void AdjustFromWall(FVector hitNormal, AActor* hitActor) override; // 8239bd08
    void SetAdjustLocation(FVector location) override; // 8239bdd8
    FVector DesiredDirection() override; // 0x2fc, 8239c328
    UBOOL AcceptNearbyPath(AActor* goal) override; // 0x2bc, 8239b820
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

    void SetWaveParameter(FName inName, class USoundNodeWave* inWave); // 822e5cb8
    void SetFloatParameter(FName inName, FLOAT inFloat); // 822e5bc0
    void Stop(); // 822e5258
    void Play(); // 822e5148
    void Serialize(FArchive& ar) override;
    void Attach() override; // 822e4d30
    void Detach() override; // 822e4de0
    void FinishDestroy() override; // 822e4d98
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 822e5110
    void PostEditChange(UProperty* property) override; // 822e5370
    void Cleanup(); // 822e4e58
    void UpdateWaveInstances(FLOAT deltaTime, class UAudioDevice* device, TArray<struct FWaveInstance*>& waves, const TArray<FListenerStruct>& listeners); // 822e54f8
    UBOOL GetWaveParameter(FName inName, class USoundNodeWave*& outWave) const; // 822e5da8
    class USoundCue* SoundCue;
    class USoundNode* CueFirstNode;
    TArray<FAudioComponentParam> InstanceParameters{};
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
    TArray<struct FWaveInstance*> WaveInstances{};
    TArray<BYTE> SoundNodeData{};
    TMap<class USoundNode*, DWORD> SoundNodeOffsetMap{};
    TMap<class USoundNode*, struct FWaveInstance*> SoundNodeWaveMap{};
    TMap<class USoundNode*, struct FWaveInstance*> SoundNodeResetWaveMap{};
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

    void CheckForErrors() override; // 0x21c, 822e63e0
    void UpdateComponents(UBOOL bCollisionUpdate = 0) override; // 0x268, 822e6508
    BITFIELD bAutoPlay : 1;
    BITFIELD bIsPlaying : 1;
    class UAudioComponent* AudioComponent;
};

class UDrawSphereComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDrawSphereComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 82400e48
    void UpdateBounds() override; // 82401108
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

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 822e7018
    void UpdateBounds() override; // 822e7450
};

class USoundCue : public UObject
{
    DECLARE_CLASS(USoundCue, UObject, UObject, 0x0, "Engine", "Engine")

    UBOOL IsAudible(const FVector& sourceLocation, const FVector& listenerLocation, AActor* sourceActor, UBOOL& bIsOccluded, UBOOL bCheckOcclusion); // 82471d10
    virtual FLOAT GetCueDuration(); // 0xc8, 82471ef8
    void Serialize(FArchive& ar) override;
    INT GetResourceSize() override; // 8246e330
    FName SoundGroup{NoInit};
    class USoundNode* FirstNode;
    TMap<class USoundNode*, FSoundNodeEditorData> EditorData{};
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

    virtual FLOAT MaxAudibleDistance(FLOAT currentMaxDistance) { return currentMaxDistance; } // 0xd0, 82482408
    virtual void GetAllNodes(TArray<USoundNode*>& nodes); // 0xe0, 8246e640
    virtual INT GetMaxChildNodes() { return 1; } // 0xe4, 823e2388, -1 when there is no limit
    virtual void NotifyWaveInstanceFinished(struct FWaveInstance* wave) {} // 0xc8
    virtual UBOOL IsFinished(class UAudioComponent* component) { return 1; } // 0xcc
    virtual FLOAT GetDuration(); // 0xd4, 8246e780
    virtual void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves); // 0xd8, 8246e4f8
    virtual void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes); // 0xdc, 8246e590
    virtual void CreateStartingConnectors(); // 0xf4, 8246e6e8
    virtual void InsertChildNode(INT index); // 0xf8, 8246e700
    virtual void RemoveChildNode(INT index); // 0xfc, 8246e768
    virtual FString GetEdHelperClassName() const { return TEXT("UnrealEd.SoundNodeHelper"); } // 0xf0, 82472998
    virtual void DrawSoundNode(class FCanvas* canvas, const struct FSoundNodeEditorData& data, UBOOL bSelected); // 0xe8, 825a17f0
    virtual struct FIntPoint GetConnectionLocation(class FCanvas* canvas, INT connType, INT connIndex, const struct FSoundNodeEditorData& data); // 0xec, 825a1f20
    INT NodeUpdateHint;
    TArray<class USoundNode*> ChildNodes{NoInit};
};

class UDistributionFloatUniform : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatUniform, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FLOAT GetValue(FLOAT time = 0.f, UObject* data = nullptr) override;
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    FLOAT Min;
    FLOAT Max;
};

class USoundNodeAttenuation : public USoundNode
{
    DECLARE_CLASS(USoundNodeAttenuation, USoundNode, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxAudibleDistance(FLOAT currentMaxDistance) override; // 8246d830
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    BYTE DistanceModel;
    FRawDistributionFloat MinRadius{NoInit};
    FRawDistributionFloat MaxRadius{NoInit};
    BITFIELD bSpatialize : 1;
    BITFIELD bAttenuate : 1;
};

class USoundNodeAmbient : public USoundNode
{
    DECLARE_CLASS(USoundNodeAmbient, USoundNode, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxAudibleDistance(FLOAT currentMaxDistance) override; // 8246d830
    void GetAllNodes(TArray<USoundNode*>& nodes) override; // 82470648
    INT GetMaxChildNodes() override { return 0; } // 82790788
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes) override;
    void NotifyWaveInstanceFinished(struct FWaveInstance* wave) override;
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

    void CheckForErrors() override; // 0x21c, 822e6c48
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 822e6ab0
    void PreEditChange(UProperty* property) override; // 0x3c, 822e6988
    void PostEditChange(UProperty* property) override; // 0x44, 822e69d0
    void PostEditImport() override { ConnectSoundObjects(); } // 0x64, 822e6980
    void Spawned() override { ConnectSoundObjects(); } // 0x118, 822e6980
    void ConnectSoundObjects(); // 822e6920
    class USoundNodeAmbient* AmbientProperties;
    class USoundCue* SoundCueInstance;
    class USoundNodeAmbient* SoundNodeInstance;
};

class USoundNodeAmbientNonLoop : public USoundNodeAmbient
{
    DECLARE_CLASS(USoundNodeAmbientNonLoop, USoundNodeAmbient, UObject, 0x0, "Engine", "Engine")

    void GetAllNodes(TArray<USoundNode*>& nodes) override; // 82470a50
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes) override;
    void NotifyWaveInstanceFinished(struct FWaveInstance* wave) override;
    INT PickNextSlot() const; // 82470c18
    FRawDistributionFloat DelayTime{NoInit};
    TArray<FAmbientSoundSlot> SoundSlots{NoInit};
};

class AAmbientSoundNonLoop : public AAmbientSoundSimple
{
    DECLARE_CLASS(AAmbientSoundNonLoop, AAmbientSoundSimple, UObject, 0x0, "Engine", "Engine")

    void CheckForErrors() override; // 0x21c, 822e6570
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

    virtual void DoReduction(class UAnimSequence* sequence) {} // 0xc8
    FString Description{NoInit};
    BITFIELD bNeedsSkeleton : 1;
    BITFIELD : 0;
    BYTE TranslationCompressionFormat;
    BYTE RotationCompressionFormat;
};

class UAnimationCompressionAlgorithm_BitwiseCompressOnly : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_BitwiseCompressOnly, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

    void DoReduction(class UAnimSequence* sequence) override; // 824ed108
};

class UAnimationCompressionAlgorithm_RemoveEverySecondKey : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_RemoveEverySecondKey, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

    void DoReduction(class UAnimSequence* sequence) override; // 824ed1a0
    INT MinKeys;
    BITFIELD bStartAtSecondKey : 1;
};

class UAnimationCompressionAlgorithm_RemoveTrivialKeys : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_RemoveTrivialKeys, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

    void DoReduction(class UAnimSequence* sequence) override; // 824eda68
    FLOAT MaxPosDiff;
    FLOAT MaxAngleDiff;
};

class UAnimationCompressionAlgorithm_RevertToRaw : public UAnimationCompressionAlgorithm
{
    DECLARE_CLASS(UAnimationCompressionAlgorithm_RevertToRaw, UAnimationCompressionAlgorithm, UObject, 0x0, "Engine", "Engine")

    void DoReduction(class UAnimSequence* sequence) override; // 824edde0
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
    void DrawAnimNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight) override; // 0xfc, 823d35b0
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
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override; // 0x10c, 823d4b00
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override; // 0x110, 823d4b30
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
    FLOAT GetSliderPosition(INT sliderIndex, INT valueIndex) override; // 0x10c, 823d4b60
    void HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) override; // 0x110, 823d4b80
    FString GetSliderDrawValue(INT sliderIndex) override; // 0x114, 823d4ba0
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
    INT GetNumSliders() const override { return bShowTimeLineSlider; } // 821957e0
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
    void PostEditChange(UProperty* property) override; // 0x44, 823d06f8
    void DrawAnimNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight) override; // 0xfc, 823d4450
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
    void PostEditChange(UProperty* property) override; // 0x44, 823d24a0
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
    FIntPoint GetConnectionLocation(INT connType, INT connIndex) override; // 0x100, 823d2c88
    void DrawAnimNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bShowWeight) override; // 0xfc, 823d2d48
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

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 82400d08
    void UpdateBounds() override; // 82400d68
    FColor ArrowColor;
    FLOAT ArrowSize;
};

class UAudioDevice : public USubsystem
{
    DECLARE_CLASS(UAudioDevice, USubsystem, UObject, 0x10c, "Engine", "Engine")

    void InitSoundGroups(); // 822e3ac0
    void PropagateSoundGroup(const FSoundGroup* group, const FSoundGroupProperties* parent); // 822e39f0
    virtual void Precache(class USoundNodeWave* wave) {} // 0xe0, 82482408
    virtual void StopAllSounds(UBOOL bStopUISounds); // 0xd8, 822e4538
    virtual void Update(UBOOL bRealtime); // 0xd4, 822e3e00
    void SetListener(INT viewIndex, const FVector& location, const FVector& up, const FVector& right, const FVector& front); // 822e3d18
    virtual void SetReverb(const FReverbSettings& previous) {} // 0xe8
    void PostEditChange(UProperty* property) override; // 822e38d8
    void Serialize(FArchive& ar) override; // 822e3bf0
    virtual UBOOL Init(); // 0xcc, 822e3920
    virtual void Flush(); // 0xd0, 822e48f8
    virtual void FreeResource(class USoundNodeWave* wave) {} // 0xdc
    void RemoveComponent(class UAudioComponent* component); // 822e45d8
    virtual void SetSoundMode(INT mode) {} // 0xe4
    INT MaxChannels;
    TArray<class UAudioComponent*> AudioComponents{};
    TArray<void*> Sources{};
    TArray<void*> FreeSources{};
    FDynamicMap_Mirror WaveInstanceSourceMap{NoInit};
    INT bLastRealtime;
    INT bRestartFlushedSounds;
    TArray<FListenerStruct> Listeners{};
    QWORD CurrentTick;
    FMap_Mirror NameToSoundGroupMap{};
    FMap_Mirror NameToPropagatedSoundGroupPropertiesMap{};
    TArray<FSoundGroup> SoundGroups{NoInit};
    FReverbSettings CurrentReverbSettings;
    FReverbSettings PreviousReverbSettings;
};

class ABrush : public AActor
{
    DECLARE_CLASS(ABrush, AActor, UObject, 0x0, "Engine", "Engine")

    UBOOL IsBrush() const override { return 1; } // 0x234, 823e2388
    void CheckForErrors() override; // 0x21c, 823b26f0
    UBOOL IsABuilderBrush() const override; // 0x22c, 82322b60
    UBOOL IsCurrentBuilderBrush() const override; // 0x230, 82322bd0
    virtual FColor GetWireColor() const; // 0x290, 82322d00
    void Serialize(FArchive& ar) override;
    void PostEditChange(UProperty* property) override; // 0x44, 82322a20
    virtual void CopyPosRotScaleFrom(ABrush* other); // 0x288, 82322a70
    virtual void InitPosRotScale(); // 0x28c, 82322c48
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
    void SetVolumes() override {} // 0x174, 82482408
    class AVolume* GetAVolume() override { return this; } // 82482408
    UBOOL IsVolumeBrush() const override { return 1; } // 0x238, 823e2388
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231e180
    void PostEditImport() override; // 0x64, 82323140
    void EditorApplyRotation(const FRotator& deltaRotation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x100, 82323138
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

    void ClearComponents() override; // 0x264, 82535808
    void UpdateComponents(UBOOL bCollisionUpdate = 0) override; // 0x268, 825358a0
    FLOAT Priority;
    FReverbSettings Settings;
    class AReverbVolume* NextLowerPriorityVolume;
};

class UPathRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UPathRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 824cc1c0
    void UpdateBounds() override; // 0x118, 824cc220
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
    void SetVolumes() override; // 0x174, 823a36e8
    void Spawned() override; // 0x118, 823a4018
    UBOOL AddMyMarker(AActor* scout) override { return 1; } // 0x200, 823e2388
    virtual UBOOL CanTeleport(AActor* actor) { return 0; } // 0x288, 82790788
    virtual void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0); // 0x28c, 823a4430
    virtual UBOOL ShouldBeBased(); // 0x29c, 823a41e0
    virtual void ForcePathTo(ANavigationPoint* nav, AScout* scout = nullptr, UClass* specClass = nullptr); // 0x2ac, 823a4220
    virtual UBOOL ProscribePathTo(ANavigationPoint* nav, AScout* scout = nullptr); // 0x2b4, 823a4360
    virtual UBOOL CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance); // 0x2b8, 823a4068
    virtual UBOOL GetUpDir(FVector& up) { return 0; } // 0x2bc, 82790788
    virtual UBOOL PlaceScout(AScout* scout); // 0x2c4, 823af6d0
    void PostEditMove(UBOOL bFinished) override; // 0x114, 823a3f20
    void Validate(); // 823a2a40
    void FindBase() override; // 0xd0, 823a5700
    INT eventSpecialCost(APawn* Other, UReachSpec* Path); // 823b5b88
    virtual void AddForcedSpecs(AScout* scout) {} // 0x2b0, 82482408
    void AddToNavigationOctree(); // 823a30f8
    void CheckForErrors() override; // 0x21c, 823b2f00
    void GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel) override; // 0x284, 823a32a8
    void UpdateComponents(UBOOL bCollisionUpdate = 0) override; // 0x268, 823a3538
    virtual void InitForPathFinding() {} // 0x290, 82482408
    virtual void ClearPaths(); // 0x294, 823a5640
    virtual void ReviewPath(APawn* scout); // 0x2a0, 823a3900
    virtual UBOOL IsConnectedTo(ANavigationPoint* dest); // 0x2a4, 823a3d90
    UBOOL CanReach(ANavigationPoint* dest, FLOAT dist, UBOOL bUseFlag, UBOOL bAllowFlying); // 823a3748
    // the points in the sphere, nearest first, minSize: the paths of each point let a cylinder of this size through
    UBOOL GetAllNavInRadius(AActor* chkActor, FVector chkPoint, FLOAT radius, TArray<ANavigationPoint*>& navList, UBOOL bSkipBlocked = 0, INT networkID = -1, FCylinder minSize = {}); // 823a4958
    virtual UBOOL CanPrunePath(INT index) { return 1; } // 0x298, 823e2388
    FLOAT eventDetourWeight(APawn* Other, FLOAT PathWeight);
    void Slot8C() override { ClearPaths(); } // 0x8c, 823a3648
    void Serialize(FArchive& ar) override;
    virtual UBOOL IsUsableAnchorFor(APawn* pawn); // 0x2c0, 823adea8
    void ClearForPathFinding(); // 823a5570
    UBOOL IsShown(const struct FSceneView* view) const override; // 82323720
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
    UBOOL CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance) override; // 0x2b8, 823a4180
    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823a4bd8
    void InitForPathFinding() override; // 0x290, 823a5408
    void ClearPaths() override; // 0x294, 823a5680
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

    void PreSave() override; // 0x14, 82513738
    UBOOL IsValidComponent() const override; // 0xe4, 825137e8
    void UpdateBounds() override; // 0x118, 82513b18
    UBOOL PointCheck(struct FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags = 0) override; // 0x128, 82513ab0
    UBOOL LineCheck(struct FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) override; // 0x12c, 82513830
    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 82513630
    void BuildSimpleBrushCollision(); // 824188d8
    void BuildPhysBrushData(); // 82418970
    void Serialize(FArchive& ar) override; // 825136e8
    void PostLoad() override; // 82513990
    INT GetConvexVolumes(TArray<FConvexVolume>& volumes) const; // 82513cb8
    void InitComponentRBPhys(UBOOL bFixed) override; // 0xf0, 82418a70
    void FinishDestroy() override; // 0x28, 82419048
    class UModel* Brush;
    FKAggregateGeom BrushAggGeom{NoInit};
    void* BrushPhysDesc;
    FKCachedConvexData_Mirror CachedPhysBrushData{};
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

    virtual struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) { return nullptr; } // 0xc8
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

    struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) override; // 0xc8, 825120a8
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

    struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) override; // 0xc8, 825226c8
    void PostEditChange(UProperty* property) override; // 0x44, 82522668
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

    void ClearComponents() override; // 0x264, 82535550
    void UpdateComponents(UBOOL bCollisionUpdate = 0) override; // 0x268, 825355e8
    FLOAT Priority;
    FPostProcessSettings Settings;
    class APostProcessVolume* NextLowerPriorityVolume;
};

class ACamera : public AActor
{
    DECLARE_CLASS(ACamera, AActor, UObject, 0x0, "Engine", "Engine")

    UBOOL IgnoresPlayersOnly() override; // 0x15c, 82421a38
    void AssignViewTarget(AActor* newTarget, FTViewTarget& VT); // 824216c0
    void eventUpdateCamera(FLOAT deltaTime);
    void SetViewTarget(class AActor* newViewTarget, FLOAT transitionTime); // 824215c8
    virtual void CheckViewTarget(FTViewTarget& VT); // 0x288, 824217e8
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
    void SetMaterial(INT skinIndex, class UMaterialInstance* material); // 823ffca8
    UBOOL HasUnlitDistortion() const override; // 823ff9f0
    UBOOL HasUnlitTranslucency() const override; // 823ffaa8
    UBOOL UsesSceneColor() const override; // 823ffb58
    TArray<class UMaterialInstance*> Materials{NoInit};

    void execSetMaterial(FFrame& Stack, RESULT_DECL);
    void execGetMaterial(FFrame& Stack, RESULT_DECL);
};

class UStaticMeshComponent : public UMeshComponent
{
    DECLARE_CLASS(UStaticMeshComponent, UMeshComponent, UObject, 0x100, "Engine", "Engine")

    void SetStaticMesh(class UStaticMesh* newMesh); // 82452270
    virtual UMaterialInstance* GetMaterial(INT index, INT level) const; // 0x1ac, 824526c8
    UBOOL LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) override; // 0x12c, 82592390
    UBOOL PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags = 0) override; // 0x128, 82593148
    virtual UBOOL LineCheckLevel(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags, INT level); // 0x1b0, 82592a80
    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 82598278
    FDecalRenderData* GenerateDecalRenderData(FDecalState* decal) const override; // 0x100, 82595268
    void CacheLighting(const struct FLightingCacheOptions& options) override; // 0xe8, 82599650
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 824520a0
    UBOOL IsUnlit() const override; // 824523d0
    class UMaterialInstance* GetElementMaterial(INT index) const override; // 82452658
    INT GetNumElements() const override; // 82452630
    void PostEditChange(UProperty* property) override; // 82452870
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 82452738
    UBOOL AreNativePropertiesIdenticalTo(const UComponent* other) const override; // 82452848
    void Attach() override; // 82453050
    UBOOL IsValidComponent() const override; // 82452fe8
    void UpdateBounds() override; // 82452e60
    void InvalidateLightingCache() override; // 8259bc18
    void CheckForErrors() override; // 824529c8
    void GetLightMapResolution(INT& width, INT& height) const override; // 82452490
    void GetLightAndShadowMapMemoryUsage(INT& lightMapMemory, INT& shadowMapMemory) const override; // 824524f0
    class URB_BodySetup* GetRBBodySetup() const override; // 82417de0
    const FKCachedConvexData* GetCachedPhysData(const FVector& scale3D) const override; // 82417e00
    void InitComponentRBPhys(UBOOL bFixed) override; // 0xf0, 82417ee8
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
    TArray<FGuid> IrrelevantLights{};
    TArray<FStaticMeshComponentLODInfo> LODData{};

    void execSetStaticMesh(FFrame& Stack, RESULT_DECL);
};

class UDrawFrustumComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDrawFrustumComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 82523080
    void UpdateBounds() override; // 82523158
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

    void PostEditChange(UProperty* property) override; // 0x44, 82421c30
    void Spawned() override; // 0x118, 82421a50
    void UpdateComponents(UBOOL bCollisionUpdate = 0) override; // 0x268, 82421bc0
    void UpdateDrawFrustum();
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

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 824017e0
    void UpdateBounds() override; // 824020d0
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

    virtual FLOAT GetScalingFactor(FLOAT heightTest); // 0xcc, 82527448
    virtual INT GetResolutionPageIndex(FLOAT heightTest) { return {}; } // 0xc8, 82790788
    void Serialize(FArchive& ar) override;
    TCHAR RemapChar(TCHAR character) const;
    void GetCharSize(TCHAR character, FLOAT& width, FLOAT& height) const;
    INT GetResourceSize() override; // 0x90, 82527458
    TArray<FFontCharacter> Characters{NoInit};
    TArray<class UTexture2D*> Textures{NoInit};
    TMap<WORD, WORD> CharRemap{};
    INT IsRemapped;
    INT Kerning;

    void execGetScalingFactor(FFrame& Stack, RESULT_DECL);
    void execGetResolutionPageIndex(FFrame& Stack, RESULT_DECL);
};

class UCanvas : public UObject
{
    DECLARE_CLASS(UCanvas, UObject, UObject, 0x108, "Engine", "Engine")

    void Init(); // 823290d0
    void DrawTile(class UTexture2D* texture, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, const FLinearColor& color); // 82329178
    void DrawMaterialTile(class UMaterialInstance* material, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV); // 82329320
    void WrappedStrLenf(class UFont* font, FLOAT scaleX, FLOAT scaleY, INT& width, INT& height, const TCHAR* format, ...); // 82329458
    void WrappedPrint(UBOOL bDraw, INT& width, INT& height, class UFont* font, FLOAT scaleX, FLOAT scaleY, UBOOL bCenterText, const TCHAR* text); // 823294f0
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

    void eventNotReachableBy(APawn* P);
    class ANavigationPoint* LastAnchor;
    FLOAT LastValidAnchorTime;
};

class UCeilingReachSpec : public UReachSpec
{
    DECLARE_CLASS(UCeilingReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")

    INT CostFor(APawn* p) override; // 0xc8, 823b4110
    INT AdjustedCostFor(class APawn* p, class ANavigationPoint* anchor, class ANavigationPoint* goal, INT cost) override; // 0xcc, 823b4188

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

    virtual DWORD GetSizeX() { return 0; } // 0xc8
    virtual DWORD GetSizeY() { return 0; } // 0xcc
    virtual BYTE GetFormat() { return 0; } // 0xd0
    virtual FLOAT GetFrameRate() { return 0.f; } // 0xd4
    virtual UBOOL Open(void* source, DWORD size) { return 0; } // 0xd8, the movie in memory
    virtual UBOOL Open(const FString& file, DWORD offset, DWORD size) { return 0; } // 0xdc, a part of a file
    virtual void Close() {} // 0xe0
    virtual void ResetStream() {} // 0xe4
    virtual FLOAT GetMovieTime() { return 0.f; } // 0xe8, how far it is, in seconds
    virtual UBOOL GetFrameData(void* dest, DWORD size) { return 0; } // 0xec
    virtual FLOAT GetDuration() { return PlaybackDuration; } // 0xf0, 824ffcf0
    FLOAT PlaybackDuration;
};

class UCodecMovieFallback : public UCodecMovie
{
    DECLARE_CLASS(UCodecMovieFallback, UCodecMovie, UObject, 0x0, "Engine", "Engine")

    FLOAT GetMovieTime() override { return CurrentTime; } // 0xe8, 824ffbf8
    DWORD GetSizeX() override { return 1; } // 823e2388
    DWORD GetSizeY() override { return 1; } // 823e2388
    BYTE GetFormat() override { return 2; } // 823820e8
    FLOAT GetFrameRate() override { return 10.f; } // 824ffc00
    UBOOL Open(void* source, DWORD size) override; // 824ffbc0
    UBOOL Open(const FString& file, DWORD offset, DWORD size) override; // 824ffbc0
    void ResetStream() override { CurrentTime = 0.f; } // 824ffbe8
    UBOOL GetFrameData(void* dest, DWORD size) override; // 824ffc10
    FLOAT CurrentTime;
};

class UUIRoot : public UObject
{
    DECLARE_CLASS(UUIRoot, UObject, UObject, 0x1, "Engine", "Engine")

};

class UInteraction : public UUIRoot
{
    DECLARE_CLASS(UInteraction, UUIRoot, UObject, 0x8, "Engine", "Engine")

    virtual void Tick(FLOAT deltaTime); // 0xd0, 823d04c0
    virtual void Init(); // 0xcc, 822efd90
    virtual UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) { return {}; } // 0xd8, 82790788
    virtual UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed) { return {}; } // 0xd4, 82790788
    virtual UBOOL InputChar(INT controllerId, TCHAR character) { return 0; } // 0xdc, 82790788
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

    INT GetBestPlayerIndex(); // 822cd4c8
    INT GetSupportedPlayerCount(); // 822c9bf0
    class UUIObject* GetLastFocusedControl(UBOOL bRecurse, INT playerIndex); // 822cd910
    virtual UBOOL KillFocus(class UUIScreenObject* sender, INT playerIndex); // 0x100, 822cde60
    virtual UBOOL SetFocusToChild(class UUIObject* childToFocus, INT playerIndex); // 0xfc, 822cdce0
    virtual UBOOL SetFocus(class UUIScreenObject* sender, INT playerIndex); // 0xf8, 822cdba8
    virtual UBOOL CanAcceptFocus(INT playerIndex); // 0xf4, 822ce4c8
    virtual UBOOL NavigateFocus(class UUIScreenObject* sender, BYTE direction, INT playerIndex); // 0xf0, 822ce2a8
    virtual UBOOL PrevControl(class UUIScreenObject* sender, INT playerIndex); // 0xec, 822ce118
    virtual UBOOL NextControl(class UUIScreenObject* sender, INT playerIndex); // 0xe8, 822cdf98
    virtual UBOOL DeactivateState(class UUIState* stateToRemove, INT playerIndex); // 0xe4, 822cc238
    virtual UBOOL ActivateState(class UUIState* stateToActivate, INT playerIndex); // 0xe0, 822cbf10
    class UUIState* GetCurrentState(INT playerIndex); // 822cbca0
    void FindEventsOfClass(class UClass* eventClassToFind, TArray<class UUIEvent*>& out_EventInstances, class UUIState* limitScope, UBOOL bExactClass); // 822cc928
    UBOOL GetViewportSize(FVector2D& out_ViewportSize); // 822cac30
    UBOOL GetViewportOrigin(FVector2D& out_ViewportOrigin); // 822cabb0
    virtual void RebuildNavigationLinks(); // 0xdc, 822cd590
    virtual void RequestFormattingUpdate() {} // 0x124, 82482408
    INT GetObjectCount(); // 822cb610
    UBOOL ContainsChild(class UUIObject* child, UBOOL bRecurse); // 822cb418
    INT FindChildIndex(FName widgetName); // 822cb3b8
    class UUIObject* FindChildUsingID(FWIDGET_ID widgetID, UBOOL bRecurse); // 822cb2b8
    class UUIObject* FindChild(FName widgetName, UBOOL bRecurse); // 822cb1e8
    UBOOL ReplaceChild(class UUIObject* existingChild, class UUIObject* newChild); // 822cb0b0
    UBOOL RemoveChild(class UUIObject* existingChild); // 822cafc8
    virtual INT InsertChild(class UUIObject* newChild, INT insertIndex, UBOOL bRenameExisting); // 0xd8, 822cacb0
    class ULocalPlayer* GetPlayerOwner(INT playerIndex); // 822ca5e8
    virtual void InitializePlayerTracking(); // 0xd4, 822ca318
    virtual void RemovePlayerData(INT playerIndex, class ULocalPlayer* removedPlayer); // 0xd0, 822ca500
    virtual void CreatePlayerData(INT playerIndex, class ULocalPlayer* addedPlayer); // 0xcc, 822ca420
    virtual FString GetWidgetPathName() { return {}; } // 0x118, 8236a258
    virtual void SetPosition(FLOAT left, FLOAT top, FLOAT right, FLOAT bottom, BYTE inputType, UBOOL bZeroOrigin, UBOOL bClampValues); // 0x104, 822cbab8
    virtual class UUIScreenObject* GetParent() const { return nullptr; } // 0x108, 82790788
    virtual class UUIObject* GetOwner() const { return nullptr; } // 0x10c, 82790788
    virtual class UUIScene* GetScene() { return nullptr; } // 0x110, 82790788
    virtual FName GetTag() const { return NAME_None; } // 0x114, 82172bc8
    virtual UBOOL RequiresParentAsOuter() const { return 1; } // 0x11c, 823e2388
    virtual void RequestSceneUpdate(UBOOL bDockingStackChanged, UBOOL bPositionsChanged, UBOOL bNavLinksOutdated, UBOOL bWidgetStylesChanged) {} // 0x120, 82482408
    virtual class UUIScreenObject* CreateWidget(class UUIScreenObject* owner, class UClass* widgetClass, class UObject* archetype); // 0x12c, 822cab20
    virtual void Created(class UUIScreenObject* creator); // 0x130, 822c9ca8
    virtual void NotifyAddedChild(class UUIScreenObject* widgetOwner, class UUIObject* newChild); // 0x134, 822c9f00
    virtual void NotifyRemovedChild(class UUIScreenObject* widgetOwner, class UUIObject* oldChild); // 0x138, 822c9f60
    virtual void NotifyRemovedFromParent(class UUIScreenObject* widgetOwner); // 0x13c, 822c9fc0
    virtual void NotifyActiveSkinChanged(); // 0x140, 822c9e40
    virtual void Initialize(class UUIScene* scene, class UUIObject* owner); // 0x144, 822ca028
    virtual void GetSupportedUIActionKeyNames(TArray<FName>& keyNames); // 0x148, 822ca698
    virtual void CreateDefaultStates(); // 0x14c, 822ca730, one state of each default class
    virtual void AddRequiredDefaultStates(); // 0x150, 822ca7d0
    virtual void GetInstancedStates(TMap<class UClass*, class UUIState*>& states); // 0x154, 822ca9b0
    virtual void AddSupportedState(class UUIState* stateTemplate); // 0x158, 822caa70
    virtual UBOOL ReplaceActiveState(class UUIState* state); // 0x15c, 822cc048
    virtual INT NumResolvedFaces() { return 0; } // 0x164, 82790788
    virtual UBOOL IsFaceResolved(BYTE face) { return 0; } // 0x168, 82790788
    virtual void RebuildAutomaticNavigationLinks() {} // 0x16c, 82482408
    virtual void ResetNavigationLinks() {} // 0x170, 82482408
    virtual void RebuildKeyboardNavigationLinks(); // 0x174, 822cd620
    virtual void RefreshPosition(); // 0x178, 822cb7b8
    virtual UBOOL ContainsPoint(const FVector2D& point); // 0x180, 822cbb88
    virtual void PreRenderCallback(); // 0x184, 822cb668
    virtual UBOOL ProcessActions(const FInputEventParameters& event); // 0x188, 822ccc30
    virtual UBOOL ProcessInputKey(const FInputEventParameters& event); // 0x18c, 822ccd60
    virtual UBOOL ProcessInputAxis(const FInputEventParameters& event); // 0x190, 822cd048
    virtual UBOOL ProcessInputChar(INT playerIndex, TCHAR character); // 0x194, 822cd170
    virtual UBOOL GainFocus(class UUIObject* focusedChild, INT playerIndex); // 0x198, 822cd970
    virtual UBOOL LoseFocus(class UUIObject* focusedChild, INT playerIndex); // 0x19c, 822cdda0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 0x40, 822cb6c0
    TArray<class UUIObject*> GetChildren(UBOOL bRecurse); // 822cb4f0
    FLOAT GetPosition(BYTE face, BYTE outputType, UBOOL bZeroOrigin); // 822cb848
    void SetPosition(FLOAT value, BYTE face, BYTE inputType, UBOOL bZeroOrigin); // 822cb950
    UBOOL HasActiveStateOfClass(class UClass* stateClass, INT playerIndex, INT* stateIndex = nullptr); // 822cbd20
    UBOOL ActivateStateByClass(class UClass* stateClass, INT playerIndex, class UUIState** added = nullptr); // 822cbf78
    UBOOL DeactivateStateByClass(class UClass* stateClass, INT playerIndex, class UUIState** removed = nullptr); // 822cc2a0
    void ActivateEventByClass(INT controllerIndex, class UClass* eventClass, class UObject* activator, UBOOL bActivateImmediately, const TArray<INT>& indices, TArray<class UUIEvent*>* activated); // 822cc788
    UBOOL ProcessInputEvent(const FInputEventParameters& event); // 822ccb78
    void GetInputMaskPlayers(TArray<INT>& players); // 822cd280
    UBOOL TranslateKey(const FInputEventParameters& event, FName& action); // 822cd360, the action the active states have for the key
    class UUIObject* GetFocusedControl(UBOOL bRecurse, INT playerIndex); // 822cd8b8
    UBOOL CallOnInputKey(INT playerIndex, FName key, BYTE eventType, FLOAT amount); // 822c8918
    virtual void UpdateScene() {} // 0x128, 82482408, does the updates the scene was asked for
    virtual UBOOL IsDockable() { return 1; } // 0x160, 823e2388
    virtual void RefreshFormatting() {} // 0x17c, 82482408, builds the text of the widget again
    virtual UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) { return 0; } // 0xc8, 82790788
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

    void UnregisterInputEvents(class UUIState* inputEventOwner, INT playerIndex); // 822fbe10
    void RegisterInputEvents(class UUIState* inputEventOwner, INT playerIndex); // 822fbc08
    void CreateEventContainer(); // 822fa978
    void InitializeEvents(UBOOL bIsGame); // 822fac28
    void CleanupEventContainer(); // 822fbb90
    virtual UBOOL PushSequence(class UUISequence* sequence); // 0xcc, 822fbff8
    virtual UBOOL PopSequence(class UUISequence* sequence); // 0xd0, 822fc020
    UBOOL GetNeededDefaultEvents(TArray<INT>& indices); // 822faa38
    void UpdateContainerParent(); // 822faf50
    void InstanceEvents(const TMap<class UClass*, class UUIState*>& states, const TArray<INT>& indices); // 822fb050
    class UUIEvent* CreateDefaultEvent(class IUIEventContainer* container, INT index); // 822fb460
    void AddEvent(class IUIEventContainer* container, class USequenceOp* op); // 822fb558
    void GetInstancedEvents(TMap<class UClass*, class UUIState*>& states, TArray<struct FContainerEvent>& events); // 822fb908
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

    FLOAT GetPositionExtent(BYTE face); // 822d42a0
    void GetPositionExtents(FLOAT& minX, FLOAT& maxX, FLOAT& minY, FLOAT& maxY, UBOOL rotated); // 822d3db0
    UBOOL CanAcceptFocus(INT playerIndex) override; // 0xf4, 822d3d90
    void SetWidgetRotation(); // 822d1380
    void UpdateWidgetRotation(); // 822d0f38
    void SetDataStoreMarkup(const FString& newMarkup); // 822d1fd0
    class UUIScreenObject* GetParent() const override; // 0x108, 821723c8
    class UUIObject* GetOwner() const override; // 0x10c, 821723e0
    class UUIScene* GetScene() override; // 0x110, 827e42d8
    FName GetTag() const override; // 0x114, 821723e8
    void RequestSceneUpdate(UBOOL bDockingStackChanged, UBOOL bPositionsChanged, UBOOL bNavLinksOutdated, UBOOL bWidgetStylesChanged) override; // 0x120, 822d1a18
    void RequestFormattingUpdate() override; // 0x124, 822d1a78
    void UpdateScene() override; // 0x128, 822d1ac0
    void Created(class UUIScreenObject* creator) override; // 0x130, 822d1618
    void NotifyAddedChild(class UUIScreenObject* widgetOwner, class UUIObject* newChild) override; // 0x134, 822d16f0
    void NotifyRemovedChild(class UUIScreenObject* widgetOwner, class UUIObject* oldChild) override; // 0x138, 822d1748
    void NotifyActiveSkinChanged() override; // 0x140, 822d17a0
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 0x144, 822d1868
    UBOOL ReplaceActiveState(class UUIState* state) override; // 0x15c, 822d32f8
    INT NumResolvedFaces() override; // 0x164, 822d1f80
    UBOOL IsFaceResolved(BYTE face) override; // 0x168, 82172400
    void RebuildAutomaticNavigationLinks() override; // 0x16c, 822d3458
    UBOOL ContainsPoint(const FVector2D& point) override; // 0x180, 822d05c0
    UBOOL ResolveStyles(UBOOL bClearExisting, FName styleProperty = NAME_None); // 822d23e0
    void CreateWidgetID(); // 822d0518
    FString GetWidgetPathName() override; // 0x118, 822d0428
    UBOOL ActivateState(class UUIState* stateToActivate, INT playerIndex) override; // 0xe0, 822d3290
    UBOOL DeactivateState(class UUIState* stateToRemove, INT playerIndex) override; // 0xe4, 822d3358
    void PostEditChange(UProperty* property) override; // 0x44, 822d30a0
    void PostRename() override; // 0x48, 822d31a8
    virtual UBOOL SetDockTarget(BYTE sourceFace, class UUIScreenObject* target, BYTE targetFace, FLOAT padding = 0.f); // 0x1a0, 822d1b08
    virtual void Render_Widget(class FCanvas* canvas) {} // 0x1a4, 82482408
    virtual void PostRender_Widget(class FCanvas* canvas) {} // 0x1a8, 82482408
    virtual void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) {} // 0x1ac, 82482408
    virtual void ToggleStyleDirtiness(UBOOL bDirty, class UUIState* state = nullptr); // 0x1b0, 822d2770
    virtual UBOOL UsesStyle(class UUIStyle* style); // 0x1b4, 822d2928
    virtual void NotifyValueChanged(INT playerIndex = -1); // 0x1bc, 822d17f0
    virtual UBOOL SetNavigationTargets(class UUIObject* left, class UUIObject* top, class UUIObject* right, class UUIObject* bottom); // 0x1c0, 822d3a00
    virtual UBOOL SetNavigationTarget(BYTE face, class UUIObject* target); // 0x1c4, 822d3948
    virtual UBOOL SetForcedNavigationTargets(class UUIObject* left, class UUIObject* top, class UUIObject* right, class UUIObject* bottom); // 0x1c8, 822d3c18
    virtual UBOOL SetForcedNavigationTarget(BYTE face, class UUIObject* target, UBOOL bIsNullOverride); // 0x1cc, 822d3b30
    virtual UBOOL IsValidNavigationTarget(BYTE face, class UUIObject* target) const; // 0x1d0, 822d3d70
    virtual UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face); // 0x1d4, 822d1d00
    virtual void ResolveFacePosition(BYTE face); // 0x1d8, 822d1f70
    UBOOL AddDockingNodes(TArray<FUIDockingNode>& dockingStack); // 822d1c50
    FMatrix GenerateTransformMatrix() const; // 822d0688, only the rotation of this widget
    FMatrix GetTransformMatrix() const; // 822d08f8, with the rotations of the owners
    FVector GetAnchorPosition(); // 822d0d70
    UBOOL SetWidgetStyle(class UUIStyle* style, FName styleProperty = NAME_None); // 822d2038
    void GetStyleReferences(TMap<FName, FUIStyleReference*>& references, FName styleProperty, class UObject* resolver); // 822d2a90
    void GetStyleReferenceProperties(TArray<class UProperty*>& properties, class UObject* resolver); // 822d2e20
    void GetCorners(FVector2D (&corners)[4]); // the corners on the screen after the rotation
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
    TArray<FScriptInterface> StyleSubscribers{};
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

    virtual void UpdateObject() { ObjInstanceVersion = ObjClassVersion; } // 0xec, 82171948
    UBOOL IsPendingKill() const override; // 0x30, 82347de0
    void PostEditChange(UProperty* property) override; // 0x44, 8234aa68
    virtual void CheckForErrors() {} // 0xc8, 82482408
    virtual void OnExport() {} // 0xcc, 82482408
    virtual void OnConnect(USequenceObject* object, INT linkIndex) {} // 0xd0, 82482408
    virtual void CleanUp() {} // 0xfc, 82482408
    void PostLoad() override;
    virtual UBOOL IsStandalone() const { return 0; } // 0xf8, 82790788
    virtual void OnCreated(); // 0xe0, 82171948
    virtual void DrawSeqObj(class FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime) {} // 0xd4, 82482408
    virtual void DrawLogicLinks(class FCanvas* canvas, UBOOL bCurves, const TArray<USequenceObject*>& selectedObjects) {} // 0xd8, 82482408
    virtual void DrawVariableLinks(class FCanvas* canvas, UBOOL bCurves, const TArray<USequenceObject*>& selectedObjects) {} // 0xdc, 82482408
    virtual struct FIntRect GetSeqObjBoundingBox(); // 0xe8
    FColor GetBorderColor(UBOOL bSelected, UBOOL bMouseOver) const; // 82359988
    FString GetTitle() const;
    virtual FString GetEdHelperClassName() const { return TEXT("UnrealEd.SequenceObjectHelper"); } // 0xf4, 82171958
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

    virtual void Activated() {} // 0x10c, 82482408
    virtual void InitializeLinkedVariableValues() {} // 0x118, 82482408
    void GetObjectVars(TArray<UObject**>& objects, const TCHAR* description); // 823491c8
    virtual void PopulateLinkedVariableValues(); // 0x100, 8234a658
    void GetVectorVars(TArray<FVector*>& values, const TCHAR* description = nullptr); // 82349058
    void UpdateObject() override; // 0xec, 82347e58
    virtual void PublishLinkedVariableValues(); // 0x104, 8234a560
    void GetLinkedObjects(TArray<class USequenceObject*>& out_Objects, class UClass* objectType, UBOOL bRecurse); // 8234a2b8
    UBOOL HasLinkedOps(UBOOL bConsiderInputLinks); // 8234a110
    void PostEditChange(UProperty* property) override; // 0x44, 8235bd08
    void CheckForErrors() override; // 0xc8, 823489d0
    virtual void DeActivated(); // 0x110, 8234a500
    virtual void OnReceivedImpulse(USequenceOp* activator) {} // 0x114, 82482408
    virtual void UpdateDynamicLinks() {} // 0x11c, 82482408
    virtual FIntPoint GetConnectionLocation(INT type, INT index); // 0x120, 8235bbd0
    void GetBoolVars(TArray<INT*>& values, const TCHAR* description = nullptr); // 82348c08
    void GetIntVars(TArray<INT*>& values, const TCHAR* description = nullptr); // 82348d78
    void GetFloatVars(TArray<FLOAT*>& values, const TCHAR* description = nullptr); // 82348ee8
    void GetStringVars(TArray<FString*>& values, const TCHAR* description = nullptr); // 823494e8
    virtual UBOOL UpdateOp(FLOAT deltaTime) { return 1; } // 0x108, 823e2388
    void DrawSeqObj(class FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime) override; // 0xd4, 8235bd68
    void DrawLogicLinks(class FCanvas* canvas, UBOOL bCurves, const TArray<USequenceObject*>& selectedObjects) override; // 0xd8, 8235af10
    void DrawVariableLinks(class FCanvas* canvas, UBOOL bCurves, const TArray<USequenceObject*>& selectedObjects) override; // 0xdc, 8235b488
    struct FIntRect GetSeqObjBoundingBox() override; // 0xe8, 82359db0
    virtual FColor GetConnectionColor(INT type, INT index, INT mouseOverConnType, INT mouseOverConnIndex); // 0x124, 82359de0
    FIntPoint GetTitleBarSize(class FCanvas* canvas) const; // 82359a40
    void DrawTitleBar(class FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, const FIntPoint& pos, const FIntPoint& size) const; // 82359b70
    void MakeLinkedObjDrawInfo(struct FLinkedObjDrawInfo& info, INT mouseOverConnType = -1, INT mouseOverConnIndex = -1); // 8235a068
    FIntPoint GetLogicConnectorsSize(class FCanvas* canvas); // 8235a9a0
    FIntPoint GetVariableConnectorsSize(class FCanvas* canvas); // 8235ab70
    void DrawLogicConnectors(class FCanvas* canvas, const FIntPoint& pos, const FIntPoint& size, INT mouseOverConnType, INT mouseOverConnIndex); // 8235ac40
    void DrawVariableConnectors(class FCanvas* canvas, const FIntPoint& pos, const FIntPoint& size, INT mouseOverConnType, INT mouseOverConnIndex); // 8235ada0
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

    void DeActivated() override {} // 0x110, 82482408
    void InitializeLinkedVariableValues() override; // 0x118, 8234e310
    virtual UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr); // 0x128, 8234e160
    virtual void ActivateEvent(AActor* originator, AActor* instigator, const TArray<INT>* outputs = nullptr, UBOOL bPushTop = 0); // 0x134, 8234df08
    virtual void DebugActivateEvent(AActor* originator, AActor* instigator, const TArray<INT>* outputs = nullptr); // 0x12c, 8234def0
    virtual UBOOL RegisterEvent(); // 0x130, 8234aaa0
    UBOOL IsStandalone() const override { return 1; } // 0xf8, 823e2388
    void DrawSeqObj(class FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime) override; // 0xd4, 8235c0d0
    struct FIntRect GetSeqObjBoundingBox() override; // 0xe8, 8235c0a0
    void OnExport() override { Originator = Instigator = nullptr; } // 0xcc, 82171b70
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

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override { return 0; } // 0x128, 82790788
    virtual UBOOL ConditionalActivateUIEvent(INT controllerIndex, class UUIScreenObject* owner, class UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices); // 0x13c, 82339a40
    void OnReceivedImpulse(USequenceOp* activator) override; // 0x114, 823391c8
    UBOOL RegisterEvent() override; // 0x130, 82339908
    virtual UBOOL CanBeActivated(INT controllerIndex, class UUIScreenObject* owner, class UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices); // 0x138, 82339918
    virtual UBOOL ActivateUIEvent(INT controllerIndex, class UUIScreenObject* owner, class UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices); // 0x140, 82339ab0
    void InitializeLinkedVariableValues() override; // 0x118, 82339f28
    FString GetEdHelperClassName() const override { return TEXT("UnrealEd.UISequenceObjectHelper"); } // 821757a8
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

    void InitializeLinkedVariableValues() override; // 0x118, 8233aa40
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

    void Render_Widget(class FCanvas* canvas) override; // 0x1a4, 822d9218
    class UUILabel* InputText;
    class UUIEditBox* InputBox;
    INT CursorPosition;
    BITFIELD bRenderCursor : 1;
};

class UCoverGroupRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UCoverGroupRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 824c9d00
    void UpdateBounds() override; // 0x118, 824c9a08
};

class ACoverGroup : public AInfo
{
    DECLARE_CLASS(ACoverGroup, AInfo, UObject, 0x0, "Engine", "Engine")

    void CheckForErrors() override; // 0x21c, 823ac6e0
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 823afb88
    void GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel) override; // 0x284, 823acb70
    virtual void ToggleGroup(); // 0x290, 823ac9f0
    virtual void DisableGroup(); // 0x28c, 823ac968
    virtual void EnableGroup(); // 0x288, 823ac8e0
    void PostLoad() override; // 823aca80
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

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 824cb958
    void UpdateBounds() override; // 824cb638
    TArray<FCoverMeshes> Meshes{NoInit};
    FVector LocationOffset;
    class UStaticMesh* AutoAdjustOn;
    class UStaticMesh* AutoAdjustOff;
    class UStaticMesh* Disabled;
};

class ACoverLink : public ANavigationPoint
{
    DECLARE_CLASS(ACoverLink, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    void PreBeginPlay() override; // 0x178, 823a6728
    UBOOL AddMyMarker(AActor* scout) override; // 0x200, 823a65f8
    virtual UBOOL IsFireLinkValid(const FVector& lastLinkLocation) { return 1; } // 0x2d0, 823e2388
    void BuildSlotInfo(INT slotIdx); // 823a98e8
    void BuildFireLinks(AScout* scout); // 823ab140
    void CheckForErrors() override; // 0x21c, 823a6e30
    void GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel) override; // 0x284, 823a6858
    FVector GetDestination(AController* c) override; // 0xd8, 823a7798
    void PostEditChange(UProperty* property) override; // 0x44, 823a9da8
    UBOOL IsEnabled(); // 823ab000
    UBOOL AutoAdjustSlot(INT slotIdx, UBOOL bOnlyCheckLeans); // 823a9ea8
    virtual UBOOL GetFireLinkTo(INT slotIdx, const FCoverInfo& chkCover, BYTE type, TArray<BYTE>& actions); // 0x2c8, 823abcd0
    UBOOL IsRightEdgeSlot(INT slotIdx, UBOOL bIgnoreLeans); // 823ab0c8
    UBOOL IsLeftEdgeSlot(INT slotIdx, UBOOL bIgnoreLeans); // 823ab058
    UBOOL FindSlots(FVector checkLocation, FLOAT maxDistance, INT& leftSlotIdx, INT& rightSlotIdx); // 823a71f0
    FVector GetSlotViewPoint(INT slotIdx, BYTE type, BYTE action); // 823a79e8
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

    UBOOL AddMyMarker(AActor* scout) override; // 0x200, 823b0398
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

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231be48
};

class UForcedReachSpec : public UReachSpec
{
    DECLARE_CLASS(UForcedReachSpec, UReachSpec, UObject, 0x0, "Engine", "Engine")

    INT CostFor(APawn* p) override; // 0xc8, 823b3e00
    UBOOL PrepareForMove(AController* c) override; // 0xd0, 823b4760
    UBOOL IsForced() override { return 1; } // 0xd4, 823e2388
    FPlane PathColor() override; // 82326580

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UCoverSlipReachSpec : public UForcedReachSpec
{
    DECLARE_CLASS(UCoverSlipReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")

    INT CostFor(APawn* p) override; // 0xc8, 823b3fb0

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class ACoverSlotMarker : public ANavigationPoint
{
    DECLARE_CLASS(ACoverSlotMarker, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    UBOOL CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance) override; // 0x2b8, 823a6528
    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823a6178
    FVector FindPlaceBehindSlot(AScout* scout); // 823a5ec8
    void AddForcedSpecs(AScout* scout) override; // 0x2b0, 823a6278
    UBOOL PlaceScout(AScout* scout) override; // 0x2c4, 823a5c40
    UBOOL ShouldBeBased() override { return 0; } // 0x29c, 82790788
    FCoverInfo OwningSlot;
};

class UUIDataProvider : public UUIRoot
{
    DECLARE_CLASS(UUIDataProvider, UUIRoot, UObject, 0x9, "Engine", "Engine")

    virtual UBOOL ParseStringModifier(const FString& modifier, FUIStringNodeModifier& node) { return 0; } // 0xe4, 82790788
    virtual UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) { return 0; } // 0xd0, 82790788
    virtual UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) { return 0; } // 0xd4, 82790788
    virtual UUIDataProvider* GetDefaultDataProvider() { return this; } // 0xe8, 82482408
    virtual void GetSupportedDataFields(TArray<FUIDataProviderField>& fields); // 0xd8, 822bd410
    FString eventGenerateFillerData(const FString& dataTag); // 822ba770
    FString eventGenerateScriptMarkupString(FName dataTag); // 822ba858
    virtual FString GenerateFillerData(const FString& dataTag); // 0xec, 822bd490
    virtual UBOOL GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value); // 0xdc, 822bd4c0
    virtual UBOOL SetDataStoreValue(const FString& markup, const FUIProviderScriptFieldValue& value); // 0xe0, 822bd568
    UBOOL IsDataTagSupported(FName dataTag); // 822bd618
    UBOOL ContainsProvider(class UUIDataProvider* provider, class UUIDataProvider*& owner); // 822bd888
    FString BuildMarkup(class UUIDataStore* store, const FName& dataTag); // 822bda10
    void BuildPathToProvider(class UUIDataStore* store, class UUIDataProvider* provider, FString& path); // 822bdb40
    virtual FName GetProviderDataTag(class UUIDataProvider* provider); // 0xcc, 822bdc78
    static UBOOL ParseNextDataTag(FString& markup, FString& tag); // 822bde90
    static INT ParseArrayDelimiter(FString& dataTag); // 822be010
    UBOOL ParseDataStoreReference(const FString& markup, class UUIDataProvider*& owner, FString& field, INT& arrayIndex); // 822be100
    BYTE WriteAccessType;
    TArray<FScriptDelegate> ProviderChangedNotifies{NoInit};
    FScriptDelegate __OnDataProviderPropertyChange__Delegate{NoInit};
};

class UUIDataStore : public UUIDataProvider
{
    DECLARE_CLASS(UUIDataStore, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

    virtual void OnCommit() {} // 0xf0, 82482408
    virtual void InitializeDataStore() {} // 0xf8, 82482408
    virtual FName GetDataStoreID() const; // 0x108, 82172bd8
    virtual void OnRegister(class ULocalPlayer* playerOwner); // 0xfc, 822be788
    virtual void OnUnregister(class ULocalPlayer* playerOwner); // 0x100, 822be7e0
    virtual void LoadDependentClasses() {} // 0xf4, 82482408
    virtual FScriptInterface ResolveListElementProvider(const FString& fieldName) { return {nullptr, nullptr}; } // 0x104, 82172bc8
    void eventSubscriberAttached(FScriptInterface subscriber);
    void eventSubscriberDetached(FScriptInterface subscriber); // 822c8b00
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

    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c0ee8
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822c0f58
    class UUIDataProvider* GetDefaultDataProvider() override; // 0xe8, 822c0f88
    FGameDataProviderTypes ProviderTypes;
    class UGameInfoDataProvider* GameData;
    TArray<class UPlayerDataProvider*> PlayerData{NoInit};
    TArray<class UTeamDataProvider*> TeamData{NoInit};
};

class UUIPropertyDataProvider : public UUIDataProvider
{
    DECLARE_CLASS(UUIPropertyDataProvider, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

    virtual UBOOL CanReadProperty(class UProperty* property); // 0xf0, 822c1560
    UBOOL eventGetCustomPropertyValue(FUIProviderScriptFieldValue& value, INT arrayIndex); // 822bc0f0
    TArray<class UClass*> ComplexPropertyTypes{NoInit};
};

class UUIDynamicDataProvider : public UUIPropertyDataProvider
{
    DECLARE_CLASS(UUIDynamicDataProvider, UUIPropertyDataProvider, UObject, 0x9, "Engine", "Engine")

    UBOOL BindProviderInstance(class UObject* dataSourceInstance); // 822c1de0
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822c1fd0
    FString GenerateFillerData(const FString& dataTag) override; // 0xec, 822c2380
    static void GetBindableProperties(class UClass* c, TArray<class UProperty*>& properties); // 822c15b8
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c24f8
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 0xd4, 822c26c8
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

    INT FindPlayerDataStoreIndex(class ULocalPlayer* playerOwner); // 822bd1f0
    void GetAvailableDataStores(class UUIScene* currentScene, TArray<class UUIDataStore*>& out_DataStores); // 822bcc08
    UBOOL UnregisterDataStore(class UUIDataStore* dataStore); // 822bd088
    UBOOL RegisterDataStore(class UUIDataStore* dataStore, class ULocalPlayer* playerOwner); // 822bceb8
    class UUIDataStore* CreateDataStore(class UClass* dataStoreClass); // 822bcb60
    class UUIDataStore* FindDataStore(FName dataStoreTag, class ULocalPlayer* playerOwner); // 822bcd70
    virtual void InitializeDataStores(); // 0xcc, 822bc9f8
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

    virtual void DisconnectFromManager(); // 0x1ac, 824f1b98
    virtual void ConnectToManager(); // 0x1a8, 824f1b40
    virtual class UDecalManager* GetManager(); // 0x1a4, 824f1b10
    void PreSave() override; // 0x14, 824f1020
    void BeginDestroy() override; // 0x20, 824f0eb0
    UBOOL IsReadyForFinishDestroy() override; // 0x24, 824f0ee8
    void FinishDestroy() override; // 0x28, 824f0f10
    void Serialize(FArchive& ar) override; // 0x2c, 824f1bf0
    void Attach() override; // 0xd0, 824f0318
    void UpdateTransform() override; // 0xd4, 824f0380
    void Detach() override; // 0xd8, 824f0c28
    void BeginPlay() override { AttachToReceivers(); } // 0xdc, 824f0ea8
    UBOOL IsValidComponent() const override; // 0xe4, 824f0028
    void CheckForErrors() override; // 0xfc, 824f00a0
    void UpdateBounds() override; // 0x118, 824f10d8
    UBOOL IsEnabled() const;
    void UpdateHitFrame(); // 824efb80
    void GetFrustumVerts(FVector* verts) const; // 824f11f0
    void CaptureState(struct FDecalState& state) const; // 824f1728
    void AttachToReceivers(); // 824f04d8
    void AttachReceiver(UPrimitiveComponent* receiver); // 824f0908
    void AttachLevel(const class ULevel* level);
    void DetachFromReceivers(); // 824f0b88
    void ReleaseReceivers(); // 824f0d80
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

    void CheckForErrors() override; // 0x21c, 824ef8d8
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 824ef730
    void PostEditChange(UProperty* property) override; // 0x44, 824ef658
    void PostEditMove(UBOOL bFinished) override; // 0x114, 824ef6a8
    class UDecalComponent* Decal;
};

class UDecalLifetime : public UObject
{
    DECLARE_CLASS(UDecalLifetime, UObject, UObject, 0x1, "Engine", "Engine")

    virtual void Tick(FLOAT deltaTime) {} // 0xc8, 82482408
    FString PolicyName{NoInit};
    TArray<class UDecalComponent*> ManagedDecals{NoInit};
};

class UDecalLifetimeAge : public UDecalLifetime
{
    DECLARE_CLASS(UDecalLifetimeAge, UDecalLifetime, UObject, 0x0, "Engine", "Engine")

    void Tick(FLOAT deltaTime) override; // 0xc8, 824f2600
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

    virtual void Disconnect(class UDecalComponent* inDecalComponent); // 0xcc, 824f2570
    virtual void Connect(class UDecalComponent* inDecalComponent); // 0xc8, 824f2518
    void Init(); // 824f2358
    class UDecalLifetime* FindPolicy(const FString& policyName) const; // 824f2478
    TArray<class UDecalLifetime*> LifetimePolicies{NoInit};

    void execDisconnect(FFrame& Stack, RESULT_DECL);
    void execConnect(FFrame& Stack, RESULT_DECL);
};

class UMaterialInstance : public USurface
{
    DECLARE_CLASS(UMaterialInstance, USurface, UObject, 0x1, "Engine", "Engine")

    virtual class UMaterial* GetMaterial() { return nullptr; } // 0xdc, 82790788
    virtual class UPhysicalMaterial* GetPhysicalMaterial() { return nullptr; } // 0xe8, 82790788
    virtual UBOOL GetVectorParameterValue(FName parameterName, FLinearColor& value) { return 0; } // 0xd0, 82790788
    virtual UBOOL GetScalarParameterValue(FName parameterName, FLOAT& value) { return 0; } // 0xd4, 82790788
    virtual UBOOL GetTextureParameterValue(FName parameterName, class UTexture*& value) { return 0; } // 0xd8, 82790788
    virtual UBOOL IsDependent(UMaterialInstance* testDependency) { return 0; } // 0xe0
    virtual class FMaterialInstance* GetInstance(UBOOL bSelected) const { return nullptr; } // 0xe4
    FLOAT GetSurfaceWidth() const override { return 272.f; } // 8241ce98
    FLOAT GetSurfaceHeight() const override { return 290.f; } // 8241ce88
    void GetTextures(TArray<class UTexture*>& textures); // 82501b58

    void execGetTextureParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetScalarParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetVectorParameterValue(FFrame& Stack, RESULT_DECL);
    void execGetPhysicalMaterial(FFrame& Stack, RESULT_DECL);
    void execGetMaterial(FFrame& Stack, RESULT_DECL);
};

class UMaterial : public UMaterialInstance
{
    DECLARE_CLASS(UMaterial, UMaterialInstance, UObject, 0x0, "Engine", "Engine")

    class UMaterial* GetMaterial() override; // 8252b3d0
    class UPhysicalMaterial* GetPhysicalMaterial() override { return PhysMaterial; } // 8252b550
    void Serialize(FArchive& ar) override;
    virtual class FMaterialResource* AllocateResource(); // 0xec, 8252b360
    UMaterial(); // 8252b2d8
    void PreSave() override; // 8252b558
    void PostLoad() override; // 8252b878
    void PreEditChange(UProperty* property) override; // 8252b990
    void PostEditChange(UProperty* property) override; // 8252b9d0
    void BeginDestroy() override; // 8252bb60
    UBOOL IsReadyForFinishDestroy() override; // 8252bba0
    void FinishDestroy() override; // 8252bbc8
    INT GetResourceSize() override; // 8252bc38
    UBOOL GetVectorParameterValue(FName parameterName, FLinearColor& value) override; // 8252b408
    UBOOL GetScalarParameterValue(FName parameterName, FLOAT& value) override; // 8252b440
    UBOOL GetTextureParameterValue(FName parameterName, class UTexture*& value) override; // 8252b478
    class FMaterialInstance* GetInstance(UBOOL bSelected) const override { return DefaultMaterialInstances[bSelected]; } // 8252b540
    UBOOL HasDistortionInput() const;
    UBOOL HasMaskInput() const;
    UBOOL HasSceneColorExpression() const;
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
    class FMaterialInstance* DefaultMaterialInstances[2]{};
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

    class FMaterialResource* AllocateResource() override; // 824f2cc0
};

class APhysicsVolume : public AVolume
{
    DECLARE_CLASS(APhysicsVolume, AVolume, UObject, 0x800, "Engine", "Engine")

    virtual UBOOL WillHurt(APawn* p); // 0x294, 8238f3e0
    FLOAT GetGravityZ() override; // 823bdeb0
    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823231e8
    void SetZone(UBOOL bTest, UBOOL bForceRefresh) override; // 0x16c, 823a11d0
    void SetVolumes() override {} // 0x174, 82482408
    void CheckForErrors() override; // 0x21c, 823b24e8
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231b8b0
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

    UBOOL IsEnabled() const; // 8234bea0, this and the sequences around it
    virtual UBOOL QueueSequenceOp(USequenceOp* op, UBOOL bPushTop); // 0x130, 8234d588
    virtual void NotifyMatchStarted(UBOOL bShouldActivateLevelStartupEvents, UBOOL bShouldActivateLevelBeginningEvents, UBOOL bShouldActivateLevelLoadedEvents); // 0x144, 8234b2a0
    void UpdateObject() override {} // 0xec, 82482408
    UBOOL IsStandalone() const override { return 1; } // 0xf8, 823e2388
    void FinishDestroy() override; // 0x28, 8234b448
    void CheckForErrors() override; // 0xc8, 8234b4c8
    void OnExport() override; // 0xcc, 82335028
    void OnCreated() override; // 0xe0, 82335010
    void Activated() override; // 0x10c, 8234ccc0
    virtual void UpdateConnectors(); // 0x134, 8234c048
    virtual void CreateLogFile() {} // 0x13c, 82482408
    virtual void BeginPlay(); // 0x140, 8234b140
    UBOOL ExecuteActiveOps(FLOAT deltaTime); // 8234b640
    void FindNamedVariables(FName name, UBOOL bFindUses, TArray<class USequenceVariable*>& variables, UBOOL bRecurse) const; // 8234d088
    void FindLinksToSeqOp(USequenceOp* op, TArray<FSeqOpOutputLink*>& links); // 8234d490
    void CleanUp() override; // 0xfc, 82358320
    void PostLoad() override; // 8234ab38
    void FindSeqObjectsByClass(class UClass* c, TArray<class USequenceObject*>& objects, UBOOL bRecurse) const; // 8234cee8
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 8234bf00
    virtual UBOOL AddSequenceObject(class USequenceObject* object, UBOOL bRecurse = 0); // 0x128, 8234d640
    virtual void RemoveSequenceObject(class USequenceObject* object); // 0x12c, 8234d7a0
    virtual void InitializeSequence(); // 0x138, 8234ad40
    virtual UBOOL ReferencesSequenceObject(class USequenceObject* object, TArray<class USequenceObject*>* referencers = nullptr); // 0x148, 8234d198
    void RemoveSequenceObjects(const TArray<class USequenceObject*>& objects); // 8234dc48
    virtual void DrawSequence(class FCanvas* canvas, const TArray<USequenceObject*>& selectedObjects, USequenceObject* mouseOverObject, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime, UBOOL bCurves); // 0x14c, 82359638
    void UpdateInterpActionConnectors(); // 8234dca8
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

    void CheckForErrors() override; // 0x21c, 823b3398
    virtual void UpdateIcon() {} // 0x288
    virtual void SetDefaultLighting(); // 0x28c, 82529e38
    void SetIcon(const TCHAR* lightKind); // 82529c40, 82529ce0
    void PostEditMove(UBOOL bFinished) override; // 82529de8
    virtual void SetStaticLighting(); // 0x290, 82529ef8
    virtual void SetDynamicAndStaticLighting(); // 0x294, 82529fc8
    class ULightComponent* LightComponent;
    BITFIELD bEnabled : 1;
};

class UDirectionalLightComponent : public ULightComponent
{
    DECLARE_CLASS(UDirectionalLightComponent, ULightComponent, UObject, 0x0, "Engine", "Engine")

    struct FLightSceneInfo* CreateSceneInfo() const override; // 0x100, 825153a8
    INT GetLightType() const override { return 1; } // 0x114
    FPlane GetPosition() const override; // 82515498
    FLOAT TraceDistance;
};

class ADirectionalLight : public ALight
{
    DECLARE_CLASS(ADirectionalLight, ALight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a0a8
};

class ADirectionalLightToggleable : public ADirectionalLight
{
    DECLARE_CLASS(ADirectionalLightToggleable, ADirectionalLight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a1c8
    void SetStaticLighting() override; // 8252a9a8
};

class UDistributionFloatConstant : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatConstant, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FLOAT GetValue(FLOAT time = 0.f, UObject* data = nullptr) override;
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    FLOAT Constant;
};

class UDistributionFloatConstantCurve : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatConstantCurve, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FLOAT GetValue(FLOAT time = 0.f, UObject* data = nullptr) override;
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyIn(INT key) override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    BYTE GetKeyInterpMode(INT key) override;
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override;
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    INT CreateNewKey(FLOAT time) override;
    void DeleteKey(INT key) override;
    INT SetKeyIn(INT key, FLOAT time) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    void SetKeyInterpMode(INT key, BYTE mode) override;
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override;
    FInterpCurveFloat ConstantCurve{NoInit};
};

class UDistributionFloatParameterBase : public UDistributionFloatConstant
{
    DECLARE_CLASS(UDistributionFloatParameterBase, UDistributionFloatConstant, UObject, 0x1, "Engine", "Engine")

    FLOAT GetValue(FLOAT time = 0.f, UObject* data = nullptr) override;
    // the value of the parameter from the object that uses the distribution, false when it has none of that name
    virtual UBOOL GetParamValue(UObject* data, FName name, FLOAT& value) { return 0; } // 0xd4
    UBOOL CanBeBaked() const override { return 0; } // 0xd0, 82790788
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

    UBOOL GetParamValue(UObject* data, FName name, FLOAT& value) override;
};

class UDistributionFloatSoundParameter : public UDistributionFloatParameterBase
{
    DECLARE_CLASS(UDistributionFloatSoundParameter, UDistributionFloatParameterBase, UObject, 0x0, "Engine", "Engine")

    UBOOL GetParamValue(UObject* data, FName name, FLOAT& value) override;
};

class UDistributionFloatUniformCurve : public UDistributionFloat
{
    DECLARE_CLASS(UDistributionFloatUniformCurve, UDistributionFloat, UObject, 0x0, "Engine", "Engine")

    FLOAT GetValue(FLOAT time = 0.f, UObject* data = nullptr) override;
    virtual FVector2D GetMinMaxValue(FLOAT time = 0.f, UObject* data = nullptr); // 0xd4, 8251b820
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyIn(INT key) override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FColor GetKeyColor(INT sub, INT key, FColor color) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    BYTE GetKeyInterpMode(INT key) override;
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override;
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    INT CreateNewKey(FLOAT time) override;
    void DeleteKey(INT key) override;
    INT SetKeyIn(INT key, FLOAT time) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    void SetKeyInterpMode(INT key, BYTE mode) override;
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override;
    FInterpCurveVector2D ConstantCurve{NoInit};
};

class UDistributionVectorConstant : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorConstant, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FVector GetValue(FLOAT time = 0.f, UObject* data = nullptr, INT lastExtreme = 0) override;
    void GetRange(FVector& minOut, FVector& maxOut) override;
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    FColor GetKeyColor(INT sub, INT key, FColor color) override;
    FVector Constant;
    BITFIELD bLockAxes : 1;
    BITFIELD : 0;
    BYTE LockedAxes;
};

class UDistributionVectorConstantCurve : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorConstantCurve, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FVector GetValue(FLOAT time = 0.f, UObject* data = nullptr, INT lastExtreme = 0) override;
    void GetRange(FVector& minOut, FVector& maxOut) override;
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyIn(INT key) override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FColor GetKeyColor(INT sub, INT key, FColor color) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    BYTE GetKeyInterpMode(INT key) override;
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override;
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    INT CreateNewKey(FLOAT time) override;
    void DeleteKey(INT key) override;
    INT SetKeyIn(INT key, FLOAT time) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    void SetKeyInterpMode(INT key, BYTE mode) override;
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override;
    FInterpCurveVector ConstantCurve{NoInit};
    BITFIELD bLockAxes : 1;
    BITFIELD : 0;
    BYTE LockedAxes;
};

class UDistributionVectorParameterBase : public UDistributionVectorConstant
{
    DECLARE_CLASS(UDistributionVectorParameterBase, UDistributionVectorConstant, UObject, 0x1, "Engine", "Engine")

    FVector GetValue(FLOAT time = 0.f, UObject* data = nullptr, INT lastExtreme = 0) override;
    virtual UBOOL GetParamValue(UObject* data, FName name, FVector& value) { return 0; } // 0xd8
    UBOOL CanBeBaked() const override { return 0; } // 0xd4, 82790788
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

    UBOOL GetParamValue(UObject* data, FName name, FVector& value) override;
};

class UDistributionVectorUniform : public UDistributionVector
{
    DECLARE_CLASS(UDistributionVectorUniform, UDistributionVector, UObject, 0x0, "Engine", "Engine")

    FVector GetValue(FLOAT time = 0.f, UObject* data = nullptr, INT lastExtreme = 0) override;
    void GetRange(FVector& minOut, FVector& maxOut) override;
    virtual FVector GetMinValue(); // 0xd8, 8251d030
    virtual FVector GetMaxValue(); // 0xdc, 8251d1c8
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    FColor GetKeyColor(INT sub, INT key, FColor color) override;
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

    FVector GetValue(FLOAT time = 0.f, UObject* data = nullptr, INT lastExtreme = 0) override;
    void GetRange(FVector& minOut, FVector& maxOut) override;
    virtual FTwoVectors GetMinMaxValue(FLOAT time = 0.f, UObject* data = nullptr); // 0xd8, 8251db90
    // makes the mirrored and the locked components of a pair of values
    virtual void LockAndMirror(FTwoVectors& value); // 0xe4, 8251e648
    INT GetNumKeys() override;
    INT GetNumSubCurves() override;
    FLOAT GetKeyIn(INT key) override;
    FLOAT GetKeyOut(INT sub, INT key) override;
    FColor GetKeyColor(INT sub, INT key, FColor color) override;
    FLOAT EvalSub(INT sub, FLOAT time) override;
    BYTE GetKeyInterpMode(INT key) override;
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override;
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override;
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override;
    INT CreateNewKey(FLOAT time) override;
    void DeleteKey(INT key) override;
    INT SetKeyIn(INT key, FLOAT time) override;
    void SetKeyOut(INT sub, INT key, FLOAT value) override;
    void SetKeyInterpMode(INT key, BYTE mode) override;
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override;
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

    struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) override; // 0xc8, 82521040
    FLOAT BloomScale;
};

class ADoorMarker : public ANavigationPoint
{
    DECLARE_CLASS(ADoorMarker, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    AActor* AssociatedLevelGeometry() override; // 0x208, 823af020
    void CheckForErrors() override; // 0x21c, 823af188
    UBOOL HasAssociatedLevelGeometry(AActor* other) override; // 0x20c, 823af028
    void PrePath() override; // 0x224, 823af048
    void PostPath() override; // 0x228, 823af0c0
    void FindBase() override; // 0xd0, 823af100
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

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 82401618
    void UpdateBounds() override; // 82401678
    FColor ConeColor;
    FLOAT ConeRadius;
    FLOAT ConeAngle;
    INT ConeSides;
};

class UDrawLightConeComponent : public UDrawConeComponent
{
    DECLARE_CLASS(UDrawLightConeComponent, UDrawConeComponent, UObject, 0x0, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 82401730
};

class UDrawLightRadiusComponent : public UDrawSphereComponent
{
    DECLARE_CLASS(UDrawLightRadiusComponent, UDrawSphereComponent, UObject, 0x100, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 825232d8
};

class UDrawQuadComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(UDrawQuadComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    void UpdateBounds() override; // 0x118, 823b6c80
    void Render(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi) override; // 824021b0
    class UTexture* Texture;
    FLOAT Width;
    FLOAT Height;
};

class ADroppedPickup : public AActor
{
    DECLARE_CLASS(ADroppedPickup, AActor, UObject, 0x0, "Engine", "Engine")

    void AddToNavigation(); // 82396ae0
    class AInventory* Inventory;
    class UClass* InventoryClass;
    class ANavigationPoint* PickupCache;

    void execRemoveFromNavigation(FFrame& Stack, RESULT_DECL);
    void execAddToNavigation(FFrame& Stack, RESULT_DECL);
};

class ADynamicAnchor : public ANavigationPoint
{
    DECLARE_CLASS(ADynamicAnchor, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    void InitDynamicAnchor(AController* user, ANavigationPoint* start, ANavigationPoint* end, UReachSpec* path); // 82420a18
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 82420d40
    class AController* CurrentUser;
};

class ADynamicBlockingVolume : public ABlockingVolume
{
    DECLARE_CLASS(ADynamicBlockingVolume, ABlockingVolume, UObject, 0x0, "Engine", "Engine")

    FVector GetCylinderExtent() const override; // 0x134, 82324c08
    void CheckForErrors() override; // 0x21c, 823b35b0
};

class ULightEnvironmentComponent : public UActorComponent
{
    DECLARE_CLASS(ULightEnvironmentComponent, UActorComponent, UObject, 0x0, "Engine", "Engine")

    BITFIELD bEnabled : 1;
};

class UDynamicLightEnvironmentComponent : public ULightEnvironmentComponent
{
    DECLARE_CLASS(UDynamicLightEnvironmentComponent, ULightEnvironmentComponent, UObject, 0x0, "Engine", "Engine")

    void FinishDestroy() override; // 82525ae0
    void Tick(FLOAT deltaTime) override; // 82525b60
    void Attach() override; // 82525bf8
    void UpdateTransform() override; // 82525cb8
    void Detach() override; // 82525d18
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

    void CheckForErrors() override; // 0x21c, 823b2d60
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

    void PostEditChange(UProperty* property) override; // 8254bdf0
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

    UBOOL GetFloatParameter(FName name, FLOAT& value); // 8244f1f8
    UBOOL GetVectorParameter(FName name, FVector& value); // inlined
    virtual void SetActorParameter(FName parameterName, class AActor* param); // 0x1f8, 8244f0e8
    virtual void SetColorParameter(FName parameterName, FColor param); // 0x1f4, 8244efd8
    virtual void SetVectorParameter(FName parameterName, FVector param); // 0x1f0, 8244ee88
    virtual void SetFloatParameter(FName parameterName, FLOAT param); // 0x1ec, 8244ed70
    virtual INT GetEditorLODLevel(); // 0x1e8, 8244ed68
    virtual INT GetLODLevel(); // 0x1e4, 8244ed60
    virtual void SetEditorLODLevel(INT inLODLevel); // 0x1e0, 8244ed38
    virtual void SetLODLevel(INT inLODLevel); // 0x1dc, 8244ec48
    virtual void SetBeamTargetStrength(INT emitterIndex, FLOAT newTargetStrength, INT targetIndex); // 0x1d8, 8244ebc0
    virtual void SetBeamTargetTangent(INT emitterIndex, FVector newTangentPoint, INT targetIndex); // 0x1d4, 8244eb28
    virtual void SetBeamTargetPoint(INT emitterIndex, FVector newTargetPoint, INT targetIndex); // 0x1d0, 8244ea90
    virtual void SetBeamSourceStrength(INT emitterIndex, FLOAT newSourceStrength, INT sourceIndex); // 0x1cc, 8244ea08
    virtual void SetBeamSourceTangent(INT emitterIndex, FVector newTangentPoint, INT sourceIndex); // 0x1c8, 8244e970
    virtual void SetBeamSourcePoint(INT emitterIndex, FVector newSourcePoint, INT sourceIndex); // 0x1c4, 8244e8d8
    virtual void SetBeamDistance(INT emitterIndex, FLOAT distance); // 0x1c0, 8244e860
    virtual void SetBeamEndPoint(INT emitterIndex, FVector newEndPoint); // 0x1bc, 8244e7d8
    virtual void SetBeamTessellationFactor(INT emitterIndex, FLOAT newFactor); // 0x1b8, 8244e760
    virtual void SetBeamType(INT emitterIndex, INT newMethod); // 0x1b4, 8244e6e8
    virtual void RewindEmitterInstances(); // 0x1b0, 8244e688
    virtual void RewindEmitterInstance(INT emitterIndex); // 0x1ac, 8244e640
    virtual void SetKillOnCompleted(INT emitterIndex, UBOOL bKill); // 0x1a8, 8244e5f0
    virtual void SetKillOnDeactivate(INT emitterIndex, UBOOL bKill); // 0x1a4, 8244e5a0
    void KillParticlesForced(); // 8244f278
    void DeactivateSystem(); // 8244e200
    void ActivateSystem(); // 8244e098
    void SetTemplate(class UParticleSystem* newTemplate); // 8244df38
    virtual UBOOL SingleLineCheck(struct FCheckResult& hit, AActor* source, const FVector& end, const FVector& start, DWORD traceFlags, const FVector& extent); // 0x1fc, 8244c7e8
    void InitParticles(); // 8244da28
    void ResetParticles(UBOOL bEmptyInstances = 0); // 8244dd98
    void DeleteInstances();
    void InitializeSystem(); // 8244e458
    void UpdatePlace();
    void UpdateInstances(); // 8244e2c0
    UBOOL HasCompleted(); // 8244e350
    void FinishTick(FLOAT deltaTime, UBOOL bDetachPooled);
    void PostLoad() override; // 8244c660
    void BeginDestroy() override; // 8244c728
    void FinishDestroy() override; // 8244c760
    void Serialize(FArchive& ar) override; // 8244c698
    void PreEditChange(UProperty* property) override; // 8244cd18
    void PostEditChange(UProperty* property) override; // 8244cd60
    void Attach() override; // 8244c7f8
    void UpdateTransform() override; // 8244c9c8
    void Detach() override; // 8244ca18
    void Tick(FLOAT deltaTime) override; // 8244d070
    void UpdateBounds() override; // 8244cde8
    virtual void UpdateDynamicData(); // 0x200, 8244cb50
    virtual void UpdateDynamicData(struct FParticleSystemSceneProxy* proxy); // 0x204, 8244cb78
    virtual void UpdateLODTick(FLOAT deltaTime); // 0x208, 8244d4c8
    UBOOL IsShown(const FSceneView* view) const override; // 0x110, 8244cdc0
    UBOOL HasUnlitDistortion() const override; // 0x11c, 82590890
    UBOOL HasUnlitTranslucency() const override; // 0x120, 82590768
    UBOOL UsesSceneColor() const override; // 0x124, 825909c8
    FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 82590ae0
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

    virtual UBOOL SetLODDistance(INT LODLevelIndex, FLOAT inDistance); // 0xd8, 8244bf18
    virtual void SetCurrentLODMethod(BYTE inMethod); // 0xd4, 8244bf10
    virtual FLOAT GetLODDistance(INT LODLevelIndex); // 0xd0, 8244bee8
    virtual INT GetLODLevelCount(); // 0xcc, 8244bee0
    virtual BYTE GetCurrentLODMethod(); // 0xc8, 8244bed8
    void UpdateColorModuleClampAlpha(class UParticleModule* module); // 8244c588
    virtual UBOOL CalculateMaxActiveParticleCounts(); // 0xdc, 8244c5e8
    void PostLoad() override; // 8244c260
    void PostEditChange(UProperty* property) override; // 8244bf40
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

    void eventSetTemplate(class UParticleSystem* NewTemplate, UBOOL bDestroyOnFinish);
    void CheckForErrors() override; // 8244a390
    class UParticleSystemComponent* ParticleSystemComponent;
    BITFIELD bDestroyOnSystemFinish : 1;
    BITFIELD bCurrentlyActive : 1;

    void execSetTemplate(FFrame& Stack, RESULT_DECL);
};

class UEngine : public USubsystem
{
    DECLARE_CLASS(UEngine, USubsystem, UObject, 0xd, "Engine", "Engine")

    virtual void SetClientTravel(const TCHAR* nextURL, BYTE travelType) {} // 0xd4, 82482408
    virtual INT ChallengeResponse(INT challenge) { return 0; } // 0xd8
    virtual UBOOL GetPropertyColorationColor(UObject* object, FColor& color) { return 0; } // 0xfc, 82790788
    virtual UBOOL ShouldDrawBrushWireframe(class AActor* actor) { return 1; } // 0xe8, 823e2388
    virtual void SetProgress(const TCHAR* title, const TCHAR* message, FLOAT seconds) {} // 0xe0, 82482408
    virtual void SpawnServerActors() {} // 0xe4, 82482408
    virtual void Init(); // 0xcc, 82283c80
    void InitializeObjectReferences(); // 82285c60
    virtual void Tick(FLOAT deltaTime) {} // 0xc8, 82482408
    UBOOL Exec(const TCHAR* cmd, class FOutputDevice& ar) override; // 82287040
    void CleanupGameViewport(); // 82286f00
    virtual void PreExit() {} // 0xd0, 82482408
    void FinishDestroy() override; // 0x28, 82286d90
    virtual void OnVolumeImported(class AVolume* volume) {} // 0xf0, 82482408
    virtual UBOOL GetMapBuildCancelled() const { return 0; } // 0xf4, 82790788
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
    TArray<class ULocalPlayer*> GamePlayers{};
    class UGameViewportClient* GameViewport;
    TArray<FString> DeferredCommands{};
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
    void PostLoad() override; // 82526df0
    void FixupReferencedSoundCues(); // 82526ac0
    void FinishDestroy() override; // 82526e28
    void StripData() override { RawFaceFXMiniSessionBytes.Empty(); } // 82500f48
    FString GetDesc() override; // 82526d00
    INT GetResourceSize() override; // 82527120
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

    void UnmountFaceFXAnimSet(class UFaceFXAnimSet* animSet); // 824fff50
    void MountFaceFXAnimSet(class UFaceFXAnimSet* animSet); // 824ffe08
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 82500b78
    void FixupReferencedSoundCues(); // 82500040
    void FinishDestroy() override; // 82500bb0
    void StripData() override { RawFaceFXSessionBytes.Empty(); } // 82500f48
    FString GetDesc() override; // 825007e0
    INT GetResourceSize() override; // 82500f78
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

    INT CostFor(APawn* p) override; // 0xc8, 823b4080
    INT AdjustedCostFor(class APawn* p, class ANavigationPoint* anchor, class ANavigationPoint* goal, INT cost) override; // 0xcc, 823b4108

    void execAdjustedCostFor(FFrame& Stack, RESULT_DECL);
    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UForceFeedbackManager : public UObject
{
    DECLARE_CLASS(UForceFeedbackManager, UObject, APlayerController, 0x9, "Engine", "Engine")

    virtual void Tick(FLOAT deltaTime); // 0xc8, 82527cb8
    virtual void ApplyForceFeedback(INT controllerId, FLOAT deltaTime) {} // 0xcc
    virtual void ClearForceFeedback(INT controllerId) {} // 0xd0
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
    TArray<FWaveformSample> Samples{};
};

class UGameEngine : public UEngine
{
    DECLARE_CLASS(UGameEngine, UEngine, UObject, 0xc, "Engine", "Engine")

    void SetClientTravel(const TCHAR* nextURL, BYTE travelType) override; // 0xd4, 82426c38
    UBOOL PrepareMapChange(const TArray<FName>& levelNames); // 82426d98
    UBOOL CommitMapChange(UBOOL bShouldSkipLevelStartupEvent, UBOOL bShouldSkipLevelBeginningEvent); // 824272c0
    void CancelPendingMapChange(); // 82428010
    void ConditionalCommitMapChange(); // 82427248
    void Init() override; // 82422048
    void PreExit() override; // 82423618
    void Tick(FLOAT deltaTime) override; // 82428238
    INT ChallengeResponse(INT challenge) override; // 82421ec0
    void SetProgress(const TCHAR* title, const TCHAR* message, FLOAT seconds) override; // 82423700
    void SpawnServerActors() override; // 82429168
    UBOOL Exec(const TCHAR* cmd, class FOutputDevice& ar) override; // 82423820
    virtual UBOOL Browse(FURL url, FString& error); // 0x100, 82424c50
    virtual UBOOL LoadMap(const FURL& url, class UPendingLevel* pending, FString& error); // 0x104, 82425780
    virtual void CancelPending(); // 0x108, 82424bb8
    virtual void UpdateConnectingMessage(); // 0x10c, 82421ee0
    virtual void InitOnlineSubsystem(); // 0x110, 824290b8
    void RedrawForTransition(); // 82421e50
    void CleanupPackagesOfMap(FName mapName); // 82429990
    void LoadPackagesOfMap(FName mapName); // 824295c0
    void LoadMultiplayerSounds(); // 824254e0
    void ReserveSoundReferencers(); // 82425318
    void AddPackagesOfMap(FName mapName, const TArray<FName>& packages); // 824294c8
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

    APlayerController* eventLogin(const FString& Portal, const FString& Options, FString& ErrorMessage); // 823a2840
    void eventAddDefaultInventory(class APawn* P);
    void eventKickIdler(class APlayerController* PC);
    void eventPreLogin(const FString& Options, const FString& Address, FString& ErrorMessage, FString& FailCode); // 82379dc8
    FString ParseKillMessage(const FString& killerName, const FString& victimName, const FString& deathMessage); // 82370d48
    virtual FString GetNetworkNumber(); // 0x288, 82370c88
    class UClass* CallSetGameType(const FString& mapName, const FString& options); // 8237a0c0
    void CallInitGame(const FString& options, FString& error); // 82379fd8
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
    FScriptInterface GameInterface{};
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

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231c910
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

template <> inline constexpr size_t SuperAlignment<UUIRoot, UUISceneClient> = alignof(void*);
class UUISceneClient : public UUIRoot, public FExec
{
    DECLARE_CLASS(UUISceneClient, UUIRoot, UObject, 0x9, "Engine", "Engine")

    virtual UBOOL ChangeMouseCursor(FName cursorName) { return {}; } // 0xd4, 82790788
    virtual void SetMousePosition(INT newMouseX, INT newMouseY) {} // 0xd0, 82482408
    virtual UBOOL GetViewportOrigin(const class UUIScene* scene, FVector2D& origin); // 0xe4, 822f1cc8
    virtual UBOOL GetViewportSize(const class UUIScene* scene, FVector2D& size); // 0xe8, 822f2548
    virtual UBOOL CloseScene(class UUIScene* scene) { return 0; } // 0xcc, 82790788
    virtual void Initialize(class UUISkin* initialSkin); // 0xd8, 822f2428
    virtual void SetRenderViewport(class FViewport* viewport); // 0xdc, 822f2540
    virtual void NotifyActiveSkinChanged() {} // 0xe0, 82482408
    virtual UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed = 1.f) { return 0; } // 0xec, 82790788
    virtual UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) { return 0; } // 0xf0, 82790788
    virtual UBOOL InputChar(INT controllerId, TCHAR character) { return 0; } // 0xf4, 82790788
    virtual UBOOL InitializeScene(class UUIScene* scene, class ULocalPlayer* sceneOwner, class UUIScene** initializedScene = nullptr); // 0xf8, 822f25f0
    virtual UBOOL OpenScene(class UUIScene* scene, class ULocalPlayer* sceneOwner, class UUIScene** openedScene = nullptr) { return 0; } // 0xfc, 82790788
    virtual UBOOL IsUIActive(DWORD flags) { return 0; } // 0x110, 82790788
    virtual void RenderScenes(class FCanvas* canvas) {} // 0x100, 82482408
    virtual void RenderScene(class FCanvas* canvas, class UUIScene* scene) {} // 0x104, 82482408
    virtual void RenderWidget(class FCanvas* canvas, class UUIObject* widget) {} // 0x108, 82482408
    virtual void RenderChildren(class FCanvas* canvas, class UUIScreenObject* widget) {} // 0x10c, 82482408
    class FViewport* RenderViewport;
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

    class UUIScene* FindSceneByTag(FName sceneTag, class ULocalPlayer* sceneOwner); // 822f40a0
    class UUIObject* CreateTransientWidget(class UClass* widgetClass, FName widgetTag, class UUIObject* owner); // 822f3fd0
    UBOOL CloseScene(class UUIScene* scene) override; // 0xcc, 822f3478
    void SetMousePosition(INT newMouseX, INT newMouseY) override; // 0xd0, 822f32b8
    UBOOL ChangeMouseCursor(FName cursorName) override; // 0xd4, 822f3348
    void Initialize(class UUISkin* initialSkin) override; // 0xd8, 822f2a10
    void SetRenderViewport(class FViewport* viewport) override; // 0xdc, 822f2b20
    void NotifyActiveSkinChanged() override; // 0xe0, 822f2a48
    UBOOL GetViewportOrigin(const class UUIScene* scene, FVector2D& origin) override; // 0xe4, 822f2ba8
    UBOOL GetViewportSize(const class UUIScene* scene, FVector2D& size) override; // 0xe8, 822f2c70
    UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed = 1.f) override; // 0xec, 822f4d90
    UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) override; // 0xf0, 822f4e88
    UBOOL InputChar(INT controllerId, TCHAR character) override; // 0xf4, 822f4f28
    UBOOL OpenScene(class UUIScene* scene, class ULocalPlayer* sceneOwner, class UUIScene** openedScene = nullptr) override; // 0xfc, 822f33c8
    UBOOL IsUIActive(DWORD flags) override; // 0x110, 822f4c90
    virtual void UpdateMousePosition(); // 0x114, 822f3318
    virtual void SceneStackModified(); // 0x118, 822f3788
    virtual void Tick(FLOAT deltaTime); // 0x11c, 822f4128
    virtual void ActivateScene(class UUIScene* scene); // 0x120, 822f34f0
    virtual UBOOL DeactivateScene(class UUIScene* scene); // 0x124, 822f3638
    virtual void UpdateCursorRenderStatus(); // 0x128, 822f39c8
    virtual void UpdatePausedState(); // 0x12c, 822f3ab0
    void UpdateActiveControl(); // 822f2cf0
    void UpdateInputProcessingStatus(); // 822f37e0
    void SaveInitialPressedKeys(); // 822f3b30
    class UUIScene* CreateScene(class UUIScene* archetype, UObject* outer, FName sceneTag); // 822f3d78
    void CreateTransientScene(); // 822f3e38
    void RenderScenes(class FCanvas* canvas) override; // 0x100, 822f4258
    void RenderScene(class FCanvas* canvas, class UUIScene* scene) override; // 0x104, 822f4a78
    void RenderWidget(class FCanvas* canvas, class UUIObject* widget) override; // 0x108, 822f4b40
    void RenderChildren(class FCanvas* canvas, class UUIScreenObject* widget) override; // 0x10c, 822f4c18
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override { return ScriptConsoleExec(cmd, ar, this) != 0; } // 0x00 of FExec, 822f29d0
    TArray<class UUIScene*> ActiveScenes{NoInit};
    class UUITexture* CurrentMouseCursor;
    BITFIELD bRenderCursor : 1;
    BITFIELD bUpdateInputProcessingStatus : 1;
    FLOAT LatestDeltaTime;
    class UTexture* DefaultUITexture[3];
    BITFIELD bRenderDebugInfo : 1;
    TMap<INT, TArray<FName>> InitialPressedKeys{};

    void execCanUnpauseInternalUI(FFrame& Stack, RESULT_DECL);
    void execRequestInputProcessingUpdate(FFrame& Stack, RESULT_DECL);
    void execFindSceneByTag(FFrame& Stack, RESULT_DECL);
    void execCreateTransientWidget(FFrame& Stack, RESULT_DECL);
    void execCreateScene(FFrame& Stack, RESULT_DECL);
    void execGetTransientScene(FFrame& Stack, RESULT_DECL);
};

template <> inline constexpr size_t SuperAlignment<UObject, UGameViewportClient> = alignof(void*);
class UGameViewportClient : public UObject, public FViewportClient, public FExec
{
    DECLARE_CLASS(UGameViewportClient, UObject, UEngine, 0x8, "Engine", "Engine")

    void GetViewportSize(FVector2D& out_ViewportSize); // 8237ac50
    virtual FString ConsoleCommand(const FString& command); // 0xc8, 8237a748
    void SetViewportFrame(void* frame); // 0xcc, 8237abd0
    void Precache() override; // 0xd0, 8237d118
    UBOOL InputKey(FViewport* viewport, INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed) override; // 0xe0, 8237a850
    UBOOL InputAxis(FViewport* viewport, INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) override; // 0xe8, 8237a8d0
    UBOOL InputChar(FViewport* viewport, INT controllerId, TCHAR character) override; // 0xf0, 8237a950
    UForceFeedbackManager* GetForceFeedbackManager(INT controllerId) override; // 0xf4, 8237aa48
    INT GetCursor(FViewport* viewport, INT x, INT y) override; // 0xfc, 8237ab58
    void LostFocus(FViewport* viewport) override; // 0x100, 8237d1e0
    void ReceivedFocus(FViewport* viewport) override; // 0x104, 8237d1f8
    void CloseRequested(FViewport* viewport) override; // 0x108, 8237d200
    UBOOL HasSoftwareCursor() override; // 0x114, 8237aab0
    void UpdateMouseCapture(); // 8237aae0
    void Draw(FViewport* viewport, FCanvas* canvas) override; // 0xd8, 8237ace8
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override; // 0x118, 8237d260
    void* Viewport;
    void* ViewportFrame;
    TArray<class UInteraction*> GlobalInteractions{};
    class UClass* UIControllerClass;
    class UUIInteraction* UIController;
    class UConsole* ViewportConsole;
    QWORD ShowFlags{0x04023bc200003362};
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

    void SetParentToWorld(const FMatrix& parentToWorld) override; // 82501930
    void Attach() override; // 82501940
    void UpdateTransform() override; // 825019b8
    void Detach() override; // 82501a20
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

    virtual void ResetInput(); // 0xe8, 82383a10
    void Tick(FLOAT deltaTime) override; // 0xd0, 82384b88
    UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed) override; // 0xd4, 82384a08
    UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) override; // 0xd8, 82384ae8
    virtual UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar); // 0xe0, 823842c8
    virtual void FlushInput(); // 0xe4, 82384dd8
    BYTE* FindButtonName(const TCHAR* name); // 82383c18
    FLOAT* FindAxisName(const TCHAR* name); // 82383e08
    FString GetBind(FName key) const; // 82383ff8
    void ExecInputCommands(const TCHAR* cmd, FOutputDevice& ar); // 82384198
    TArray<FKeyBind> Bindings{NoInit};
    TArray<FName> PressedKeys{NoInit};
    BYTE CurrentEvent;
    FLOAT CurrentDelta;
    FLOAT CurrentDeltaTime;
    TMap<FName, void*> NameToPtr{};
    TArray<void*> AxisArray{};
};

class AInternetInfo : public AInfo
{
    DECLARE_CLASS(AInternetInfo, AInfo, UObject, 0x8, "Engine", "Engine")

};

class AInterpActor : public ADynamicSMActor
{
    DECLARE_CLASS(AInterpActor, ADynamicSMActor, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823bbda0
    void CheckForErrors() override; // 0x21c, 82322f58
    void TickSpecial(FLOAT deltaTime) override; // 0x158, 82404e30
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

    void AddCurveToCurrentTab(UObject* curve, const FString& name, const FColor& color, UBOOL colorCurve, UBOOL floatColor, UBOOL clamp, FLOAT low, FLOAT high); // 825282d0
    void RemoveCurve(UObject* curve); // 825283e8
    void ResetTabs(); // 82528480
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 825280f8
    TArray<FCurveEdTab> Tabs{NoInit};
    INT ActiveTab;
};

class USequenceVariable : public USequenceObject
{
    DECLARE_CLASS(USequenceVariable, USequenceObject, UObject, 0x1, "Engine", "Engine")

    virtual UObject** GetObjectRef(INT index) { return nullptr; } // 0x118, 82790788
    virtual void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) {} // 0x128, 82482408
    virtual void PostPopulateValue(USequenceOp* op, FSeqVarLink& link) {} // 0x12c, 82482408
    virtual INT* GetIntRef() { return nullptr; } // 0x100, 82790788
    virtual INT* GetBoolRef() { return nullptr; } // 0x104, 82790788
    virtual FLOAT* GetFloatRef() { return nullptr; } // 0x108, 82790788
    virtual FString* GetStringRef() { return nullptr; } // 0x114, 82790788
    virtual FString GetValueStr() { return TEXT("Undefined"); } // 0x11c, 821b5860
    virtual UBOOL SupportsProperty(UProperty* property) { return 0; } // 0x120, 82790788
    virtual void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) {} // 0x124, 82482408
    virtual FVector* GetVectorRef() { return nullptr; } // 0x10c, 82790788
    void DrawSeqObj(class FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime) override; // 0xd4, 8235caf8
    struct FIntRect GetSeqObjBoundingBox() override; // 0xe8, 8235d108
    virtual void DrawExtraInfo(class FCanvas* canvas, const FVector& center) {} // 0x130, 82482408
    virtual FUIRangeData* GetRangeRef() { return nullptr; } // 0x110, 82790788
    void PostEditChange(UProperty* property) override; // 0x44, 8234f1f8
    FName VarName{NoInit};
};

class UInterpData : public USequenceVariable
{
    DECLARE_CLASS(UInterpData, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT FindGroupByName(FName groupName) const; // 82405138
    void GetAllEventNames(TArray<FName>& eventNames) const; // 824051a8
    FString GetValueStr() override; // 0x11c, 824050f0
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

    virtual void UpdateGroup(FLOAT newPosition, class UInterpGroupInst* groupInst, UBOOL bPreview, UBOOL bJump); // 0xc8, 82407aa8
    UBOOL HasAnimControlTrack() const; // 82407cd8
    void UpdateAnimWeights(FLOAT newPosition, UInterpGroupInst* groupInst, UBOOL bPreview); // 82407d60
    void FindTracksByClass(UClass* trackClass, TArray<class UInterpTrack*>& tracks) const; // 82407ea8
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

    virtual void SaveGroupActorState(); // 0xc8, 82407f88
    virtual void RestoreGroupActorState(); // 0xcc, 82407ff0
    virtual void InitGroupInst(UInterpGroup* group, AActor* actor); // 0xd0, 82408058
    virtual void TermGroupInst(UBOOL bDeleteTrackInst); // 0xd4, 824081f0
    void UpdateAttachedActors(); // 82408328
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

    virtual void PreviewUpdateTrack(FLOAT newPosition, class UInterpTrackInst* trackInst) {} // 0xec, 82482408
    virtual void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) {} // 0xf0, 82482408
    virtual INT GetNumKeyframes() { return 0; } // 0xc8
    virtual void GetTimeRange(FLOAT& startTime, FLOAT& endTime) { startTime = endTime = 0.f; } // 0xcc
    virtual FLOAT GetKeyframeTime(INT keyIndex) { return 0.f; } // 0xd0
    virtual INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) { return -1; } // 0xd4
    virtual void UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst) {} // 0xd8
    virtual INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder = 1) { return -1; } // 0xdc
    virtual void RemoveKeyframe(INT keyIndex) {} // 0xe0
    virtual INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) { return -1; } // 0xe4
    virtual UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) { return 0; } // 0xe8
    virtual void PreviewStopPlayback(UInterpTrackInst* trackInst) {} // 0xf4
    virtual void SetTrackToSensibleDefault() {} // 0x10c
    virtual FString GetEdHelperClassName() const; // 0xf8, 82408398
    virtual FColor GetKeyframeColor(INT keyIndex); // 0x104, 82581340
    virtual class UMaterial* GetTrackIcon() { return nullptr; } // 0xfc, 822ba090
    virtual void DrawTrack(class FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<struct FInterpEdSelKey>& selectedKeys); // 0x100, 82580ec0
    virtual void Render3DTrack(UInterpTrackInst* trackInst, const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi, INT trackIndex, const FColor& trackColor, TArray<struct FInterpEdSelKey>& selectedKeys) {} // 0x108, 82482408
    // ---- the curve editor's view of the keys, one sub curve for each component
    virtual INT GetNumKeys() { return 0; } // 0x0 of the curve interface
    virtual INT GetNumSubCurves() { return 0; } // 0x4
    virtual FLOAT GetKeyIn(INT key) { return 0.f; } // 0x8
    virtual FLOAT GetKeyOut(INT sub, INT key) { return 0.f; } // 0xc
    virtual FColor GetKeyColor(INT sub, INT key, FColor color) { return color; } // 0x10, 8240fd40
    virtual FLOAT EvalSub(INT sub, FLOAT time) { return 0.f; } // 0x14
    virtual BYTE GetKeyInterpMode(INT key) { return 0; } // 0x18
    virtual void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) { arrive = leave = 0.f; } // 0x1c
    virtual void GetInRange(FLOAT& minIn, FLOAT& maxIn) { minIn = maxIn = 0.f; } // 0x20
    virtual void GetOutRange(FLOAT& minOut, FLOAT& maxOut) { minOut = maxOut = 0.f; } // 0x24
    virtual INT CreateNewKey(FLOAT time) { return -1; } // 0x28
    virtual void DeleteKey(INT key) {} // 0x2c
    virtual INT SetKeyIn(INT key, FLOAT time) { return key; } // 0x30, the key's new index
    virtual void SetKeyOut(INT sub, INT key, FLOAT value) {} // 0x34
    virtual void SetKeyInterpMode(INT key, BYTE mode) {} // 0x38
    virtual void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) {} // 0x3c
    void* CurveEdVTable;
    class UClass* TrackInstClass;
    FString TrackTitle{NoInit};
    BITFIELD bOnePerGroup : 1;
    BITFIELD bDirGroupOnly : 1;
};

class UInterpTrackFloatBase : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackFloatBase, UInterpTrack, UObject, 0x1, "Engine", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 8240a558
    INT GetNumKeyframes() override; // 0xc8, 824083e0
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 8240a238
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240a288
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240a2c0
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240a350
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240a3b8
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240a4a0
    FColor GetKeyframeColor(INT keyIndex) override; // 0x104, 82581f68
    INT GetNumKeys() override; // 82586138
    INT GetNumSubCurves() override; // 823e2388
    FLOAT GetKeyIn(INT key) override; // 82585e98
    FLOAT GetKeyOut(INT sub, INT key) override; // 82585eb0
    FLOAT EvalSub(INT sub, FLOAT time) override; // 82585f90
    BYTE GetKeyInterpMode(INT key) override; // 82585f48
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override; // 82585f68
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override; // 82585ed0
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override; // 82585f20
    INT CreateNewKey(FLOAT time) override; // 82585fc8
    void DeleteKey(INT key) override; // 82586030
    INT SetKeyIn(INT key, FLOAT time) override; // 82586088
    void SetKeyOut(INT sub, INT key, FLOAT value) override; // 825860c0
    void SetKeyInterpMode(INT key, BYTE mode) override; // 825860e8
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override; // 82586110
    class UMaterial* GetTrackIcon() override; // 0xfc, 82581ff8
    FInterpCurveFloat FloatTrack{NoInit};
    FLOAT CurveTension;
};

class UInterpTrackAnimControl : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackAnimControl, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    INT GetNumKeyframes() override; // 0xc8, 8240c0e8
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 8240c0f0
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240c138
    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240c3f0
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240c168
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240c2a8
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240c2d8
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240c4b0
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240c8c0
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240c960
    class UAnimSequence* FindAnimSequenceFromName(FName name); // 8240c678
    INT CalcChannelIndex(); // 8240cec8
    void GetAnimForTime(FLOAT time, FName& sequenceName, FLOAT& position); // 8240c700
    FString GetEdHelperClassName() const override; // 0xf8, 8240cf60
    FColor GetKeyframeColor(INT keyIndex) override; // 0x104, 8240c658
    class UMaterial* GetTrackIcon() override; // 0xfc, 82584170
    void DrawTrack(class FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<struct FInterpEdSelKey>& selectedKeys) override; // 0x100, 82582ab8
    void PostLoad() override; // 8240c068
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

    void PostEditChange(UProperty* property) override; // 0x44, 8240a848
    INT GetNumKeyframes() override; // 0xc8, 824083e0
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 824083e8
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240a5a8
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240a5d8
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240a660
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240a6c8
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240a790
    FColor GetKeyframeColor(INT keyIndex) override; // 0x104, 825820f8
    INT GetNumKeys() override; // 82586138
    INT GetNumSubCurves() override; // 824ebe10
    FLOAT GetKeyIn(INT key) override; // 82584fb8
    FLOAT GetKeyOut(INT sub, INT key) override; // 82586140
    FColor GetKeyColor(INT sub, INT key, FColor color) override; // 8251c258
    FLOAT EvalSub(INT sub, FLOAT time) override; // 825862d8
    BYTE GetKeyInterpMode(INT key) override; // 82586248
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override; // 82586260
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override; // 82585158
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override; // 82586178
    INT CreateNewKey(FLOAT time) override; // 82586370
    void DeleteKey(INT key) override; // 825863f0
    INT SetKeyIn(INT key, FLOAT time) override; // 82586448
    void SetKeyOut(INT sub, INT key, FLOAT value) override; // 82586480
    void SetKeyInterpMode(INT key, BYTE mode) override; // 825864c0
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override; // 825864e0
    class UMaterial* GetTrackIcon() override; // 0xfc, 82582180
    FInterpCurveVector VectorTrack{NoInit};
    FLOAT CurveTension;
};

class UInterpTrackColorScale : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackColorScale, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240e0c0
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240e130
    void SetTrackToSensibleDefault() override; // 0x10c, 8240e220
};

class UInterpTrackDirector : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackDirector, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    INT GetNumKeyframes() override; // 0xc8, 824083e0
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 8240b540
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240b588
    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240b8c0
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240b5b8
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240b6e0
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240b710
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240b808
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240b958
    FName GetViewedGroupName(FLOAT time, FLOAT& cutTime, FLOAT& transitionTime); // 8240bb50
    FString GetEdHelperClassName() const override; // 0xf8, 8240bc08
    class UMaterial* GetTrackIcon() override; // 0xfc, 825829b8
    void DrawTrack(class FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<struct FInterpEdSelKey>& selectedKeys) override; // 0x100, 825825b8
    TArray<FDirectorTrackCut> CutTrack{NoInit};
};

class UInterpTrackEvent : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackEvent, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    INT GetNumKeyframes() override; // 0xc8, 824083e0
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 8240aed0
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240af20
    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240b220
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240af58
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240b050
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240b080
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240b168
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240b2b8
    FString GetEdHelperClassName() const override; // 0xf8, 8240b508
    class UMaterial* GetTrackIcon() override; // 0xfc, 825824b8
    void DrawTrack(class FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<struct FInterpEdSelKey>& selectedKeys) override; // 0x100, 82582280
    TArray<FEventTrackKey> EventTrack{NoInit};
    BITFIELD bFireEventsWhenForwards : 1;
    BITFIELD bFireEventsWhenBackwards : 1;
    BITFIELD bFireEventsWhenJumpingForwards : 1;
};

class UInterpTrackFaceFX : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackFaceFX, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 8240eb78
    INT GetNumKeyframes() override; // 0xc8, 8240e338
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 8240e340
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240e388
    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240e610
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240e3b8
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240e4d8
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240e500
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240e888
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240e9a8
    void PreviewStopPlayback(UInterpTrackInst* trackInst) override; // 0xf4, 8240eb08
    void GetSeqInfoForTime(FLOAT time, FString& groupName, FString& seqName, FLOAT& position); // 8240e770
    FString GetEdHelperClassName() const override; // 0xf8, 8240eb40
    class UMaterial* GetTrackIcon() override; // 0xfc, 82584170
    void DrawTrack(class FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<struct FInterpEdSelKey>& selectedKeys) override; // 0x100, 82583700
    TArray<class UFaceFXAnimSet*> FaceFXAnimSets{NoInit};
    TArray<FFaceFXTrackKey> FaceFXSeqs{NoInit};
    class UFaceFXAsset* CachedActorFXAsset;
};

class UInterpTrackFade : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFade, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240db90
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240bd38
    class UMaterial* GetTrackIcon() override; // 0xfc, 82584e80
};

class UInterpTrackFloatMaterialParam : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFloatMaterialParam, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240db90
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240de38
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240dbf0
    FName ParamName{NoInit};
};

class UInterpTrackFloatParticleParam : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFloatParticleParam, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240db90
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240de38
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240d9c8
    FName ParamName{NoInit};
};

class UInterpTrackFloatProp : public UInterpTrackFloatBase
{
    DECLARE_CLASS(UInterpTrackFloatProp, UInterpTrackFloatBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240a898
    void UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst) override; // 0xd8, 8240a930
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240de38
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240a980
    FString GetEdHelperClassName() const override; // 0xf8, 8240aa08
    FName PropertyName{NoInit};
};

class UInterpTrackInst : public UObject
{
    DECLARE_CLASS(UInterpTrackInst, UObject, UObject, 0x0, "Engine", "Engine")

    virtual void SaveActorState(UInterpTrack* track) {} // 0xc8, 82482408
    virtual void RestoreActorState(UInterpTrack* track) {} // 0xcc, 82482408
    virtual void InitTrackInst(UInterpTrack* track) {} // 0xd0, 82482408
    virtual void TermTrackInst(UInterpTrack* track) {} // 0xd4, 82482408
};

class UInterpTrackInstAnimControl : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstAnimControl, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240d910
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstColorScale : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstColorScale, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void TermTrackInst(UInterpTrack* track) override; // 0xd4, 8240e2a8
};

class UInterpTrackInstDirector : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstDirector, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void TermTrackInst(UInterpTrack* track) override; // 0xd4, 8240bc40
    class AActor* OldViewTarget;
};

class UInterpTrackInstEvent : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstEvent, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240d910
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstFaceFX : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFaceFX, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240ed30
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240ed90
    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240ebe0
    void TermTrackInst(UInterpTrack* track) override; // 0xd4, 8240ecc0
    BITFIELD bFirstUpdate : 1;
    FLOAT LastUpdatePosition;
};

class UInterpTrackInstFade : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFade, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void TermTrackInst(UInterpTrack* track) override; // 0xd4, 8240be30
};

class UInterpTrackInstFloatMaterialParam : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFloatMaterialParam, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240dca0
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240dd48
    FLOAT ResetFloat;
};

class UInterpTrackInstFloatParticleParam : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFloatParticleParam, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240da78
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240db08
    FLOAT ResetFloat;
};

class UInterpTrackInstFloatProp : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstFloatProp, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240aa40
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240aa78
    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240aac8
    void* FloatProp;
    FLOAT ResetFloat;
};

class UInterpTrackInstMove : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstMove, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void CalcInitialTransform(class UInterpTrackMove* track, UBOOL bAtStart); // 82409eb8
    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240a230
    FVector ResetLocation;
    FRotator ResetRotation;
    FMatrix InitialTM;
    FQuat InitialQuat;
};

class UInterpTrackInstSlomo : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstSlomo, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240bfa8
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240bfc8
    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240bfe8
    void TermTrackInst(UInterpTrack* track) override; // 0xd4, 8240c018
    FLOAT OldTimeDilation;
};

class UInterpTrackInstSound : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstSound, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240d910
    void TermTrackInst(UInterpTrack* track) override; // 0xd4, 8240d928
    FLOAT LastUpdatePosition;
    class UAudioComponent* PlayAudioComp;
};

class UInterpTrackInstVectorMaterialParam : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstVectorMaterialParam, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240df38
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240e018
    FVector ResetVector;
};

class UInterpTrackInstVectorProp : public UInterpTrackInst
{
    DECLARE_CLASS(UInterpTrackInstVectorProp, UInterpTrackInst, UObject, 0x0, "Engine", "Engine")

    void SaveActorState(UInterpTrack* track) override; // 0xc8, 8240ad60
    void RestoreActorState(UInterpTrack* track) override; // 0xcc, 8240adb0
    void InitTrackInst(UInterpTrack* track) override; // 0xd0, 8240ae18
    void* VectorProp;
    FVector ResetVector;
};

class UInterpTrackMove : public UInterpTrack
{
    DECLARE_CLASS(UInterpTrackMove, UInterpTrack, UObject, 0x0, "Engine", "Engine")

    virtual void GetLocationAtTime(UInterpTrackInst* trackInst, FLOAT time, FVector& pos, FRotator& rot); // 0x114, 824097d0
    virtual void GetKeyTransformAtTime(FLOAT time, FVector& pos, FRotator& rot); // 0x110, 82409508
    void PostEditChange(UProperty* property) override; // 0x44, 824094b0
    INT GetNumKeyframes() override; // 0xc8, 824083e0
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 824083e8
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240a5a8
    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 82408430
    void UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst) override; // 0xd8, 824087d0
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 824090a0
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 82409158
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 82409258
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240a790
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 82409398
    void SetTrackToSensibleDefault() override; // 0x10c, 824083d0
    FMatrix GetMoveRefFrame(class UInterpTrackInstMove* trackInst); // 0x118, 82409c58
    INT GetNumKeys() override; // 82586138
    INT GetNumSubCurves() override; // 82584f80
    FLOAT GetKeyIn(INT key) override; // 82584fb8
    FLOAT GetKeyOut(INT sub, INT key) override; // 82584fc8
    FColor GetKeyColor(INT sub, INT key, FColor color) override; // 825853e0
    FLOAT EvalSub(INT sub, FLOAT time) override; // 82585760
    BYTE GetKeyInterpMode(INT key) override; // 82586248
    void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) override; // 825855b0
    void GetInRange(FLOAT& minIn, FLOAT& maxIn) override; // 82585158
    void GetOutRange(FLOAT& minOut, FLOAT& maxOut) override; // 825851a0
    INT CreateNewKey(FLOAT time) override; // 82585930
    void DeleteKey(INT key) override; // 82585a00
    INT SetKeyIn(INT key, FLOAT time) override; // 82585a68
    void SetKeyOut(INT sub, INT key, FLOAT value) override; // 82585ad0
    void SetKeyInterpMode(INT key, BYTE mode) override; // 82585c80
    void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) override; // 82585cd0
    class UMaterial* GetTrackIcon() override; // 0xfc, 82581e68
    void Render3DTrack(UInterpTrackInst* trackInst, const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi, INT trackIndex, const FColor& trackColor, TArray<struct FInterpEdSelKey>& selectedKeys) override; // 0x108, 82581350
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

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240db90
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240bea0
    void SetTrackToSensibleDefault() override; // 0x10c, 8240bf40
    class UMaterial* GetTrackIcon() override; // 0xfc, 82584d80
};

class UInterpTrackSound : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackSound, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    INT GetNumKeyframes() override; // 0xc8, 8240cf98
    void GetTimeRange(FLOAT& startTime, FLOAT& endTime) override; // 0xcc, 8240cfa0
    FLOAT GetKeyframeTime(INT keyIndex) override; // 0xd0, 8240cfe8
    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240d308
    INT SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder) override; // 0xdc, 8240d018
    void RemoveKeyframe(INT keyIndex) override; // 0xe0, 8240d150
    INT DuplicateKeyframe(INT keyIndex, FLOAT newTime) override; // 0xe4, 8240d180
    UBOOL GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition) override; // 0xe8, 8240d3d0
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240d898
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240d608
    void PreviewStopPlayback(UInterpTrackInst* trackInst) override; // 0xf4, 8240d8f8
    FString GetEdHelperClassName() const override; // 0xf8, 8240d8c0
    class UMaterial* GetTrackIcon() override; // 0xfc, 82584c80
    void DrawTrack(class FCanvas* canvas, INT trackIndex, INT trackWidth, INT trackHeight, FLOAT startTime, FLOAT pixelsPerSec, TArray<struct FInterpEdSelKey>& selectedKeys) override; // 0x100, 82584270
    void PostLoad() override; // 8240d548
    void SetTrackToSensibleDefault(); // 0x10c, 8240d278
    TArray<FSoundTrackKey> Sounds{NoInit};
    BITFIELD bContinueSoundOnMatineeEnd : 1;
    BITFIELD bSuppressSubtitles : 1;
};

class UInterpTrackVectorMaterialParam : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackVectorMaterialParam, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240ddc8
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240de38
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240de50
    FName ParamName{NoInit};
};

class UInterpTrackVectorProp : public UInterpTrackVectorBase
{
    DECLARE_CLASS(UInterpTrackVectorProp, UInterpTrackVectorBase, UObject, 0x0, "Engine", "Engine")

    INT AddKeyframe(FLOAT time, class UInterpTrackInst* trackInst) override; // 0xd4, 8240ab80
    void UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst) override; // 0xd8, 8240ac28
    void PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) override; // 0xec, 8240de38
    void UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump) override; // 0xf0, 8240ac88
    FString GetEdHelperClassName() const override; // 0xf8, 8240ad28
    FName PropertyName{NoInit};
};

class AInventory : public AActor
{
    DECLARE_CLASS(AInventory, AActor, UObject, 0x801, "Engine", "Engine")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231d810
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
    void CheckForErrors() override; // 0x21c, 823bbbb0
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231dd20
    void physRigidBody(FLOAT deltaTime) override; // 0x1bc, 823bba68
    void OnRigidBodyCollision(const struct FRigidBodyCollisionInfo& info0, const struct FRigidBodyCollisionInfo& info1, const TArray<FRigidBodyContactInfo>& contacts) override; // 0x1c8, 823bbdf8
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

    virtual void ResetComponents(); // 0x288, 823bc5b8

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
    virtual void InitArticulated(UBOOL bFixed); // 0x1ac, 82416ed0
    virtual void TermArticulated(class FRBPhysScene* scene); // 0x1b0, 82416fa0
    void InstanceAnimTree(class UAnimTree* animTree); // 823f27a0
    void UpdateParentBoneMap(); // 823f2808
    class USkelControlBase* FindSkelControl(FName controlName); // 823f2d00
    UBOOL GetSocketWorldLocationAndRotation(FName socketName, FVector& location, FRotator& rotation); // 823f2d58
    FName FindClosestBone(FVector testLocation, FVector* boneLocation = nullptr, FLOAT ignoreScale = -1.f); // 823f4928
    FMatrix CalcComponentToFrameMatrix(INT boneIndex, BYTE space, FName otherBoneName); // 823f5418
    class URB_BodyInstance* FindBodyInstanceNamed(FName boneName); // 823f5a20
    void UpdateSkelPose(FLOAT deltaTime, UBOOL bTickFaceFX); // 823f0520
    void InitClothSim(class FRBPhysScene* scene); // 82417600
    void SetSkeletalMesh(class USkeletalMesh* newMesh, UBOOL bKeepSpaceBases = 0); // 823f1d40
    UBOOL PlayFaceFXAnim(class UFaceFXAnimSet* animSet, const FString& animName, const FString& groupName); // 823efe10
    void StopFaceFXAnim(); // 823effd0
    void SetFaceFXRegister(const FString& regName, FLOAT regVal, BYTE regOp, FLOAT interpDuration); // 823f0030
    void SetFaceFXRegisterEx(const FString& regName, BYTE regOp, FLOAT firstValue, FLOAT firstInterpDuration, FLOAT nextValue, FLOAT nextInterpDuration); // 823f0120
    void Attach() override; // 823ebcd8
    void Detach() override; // 823ec658
    void FinishDestroy() override; // port: UnSkeletalPhysics.cpp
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
    void ComposeSkeleton(TArray<FBoneAtom>& atoms, const TArray<BYTE>& requiredBones, INT firstBone = 0); // 823ed7e0
    void UpdateFaceFX(TArray<FBoneAtom>& atoms, UBOOL bTickFaceFX); // 823ee668
    void BlendInPhysics(); // 82510458
    void UpdateRBBonesFromSpaceBases(UBOOL bMoveUnfixedBodies, UBOOL bTeleport); // 82510678
    void UpdateRBJointMotors(); // 825109f0
    void ApplySkelControl(class USkelControlBase* control, INT boneIndex, TArray<FBoneAtom>& atoms);
    FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 82476478
    FMatrix GetBoneMatrix(INT boneIndex) const; // 823f14c8
    void SetHasPhysicsAssetInstance(UBOOL bHasInstance); // 824174b0
    void SetClothExternalForce(const FVector& inForce); // 82417ca8
    void UpdateClothParams(); // 82417a88
    FVector GetBoneAxis(FName boneName, BYTE axis); // 823f4068
    class NxActor* GetNxActor(FName boneName = FName()) override; // 0x168, 82416210
    void SetRBCollisionGroup(WORD group) override; // 0x16c, 824162d8
    virtual FVector GetRBPointVelocity(FVector point); // 0x1b8, 824163c0
    void WakeRigidBody(FName boneName = FName()) override; // 0x150, 824164a0
    void SetBlockRigidBody(UBOOL bNewBlockRigidBody) override; // 0x154, 82416588
    void SetNotifyRigidBodyCollision(UBOOL bNewNotifyRigidBodyCollision) override; // 0x158, 82416648
    class URB_BodyInstance* GetRootBodyInstance() override; // 0x15c, 824166e0
    void SetRBLinearVelocity(const FVector& newVel, UBOOL bAddToCurrent) override; // 0x140, 824167a0
    void SetRBAngularVelocity(const FVector& newAngVel, UBOOL bAddToCurrent) override; // 0x144, 824168a8
    void SetRBPosition(const FVector& newPos, FName boneName) override; // 0x148, 82416aa0
    void SetRBRotation(const FRotator& newRot, FName boneName) override; // 0x14c, 82416cb0
    void UpdateRBKinematicData() override; // 0x160, 82416fe8
    void AddRadialImpulse(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange) override; // 0x138, 82417000
    void AddRadialForce(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff) override; // 0x13c, 824170f8
    class URB_BodySetup* GetRBBodySetup() const override; // 0x130, 824171e8
    void InitComponentRBPhys(UBOOL bFixed) override; // 0xf0, 82417260
    void SetComponentRBFixed(UBOOL bFixed) override; // 0xf4, 82417348
    void TermComponentRBPhys(class FRBPhysScene* scene) override; // 0xf8, 82417408
    UBOOL IsShown(const struct FSceneView* view) const override; // 823ed5c8
    UBOOL PointCheck(struct FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags = 0) override; // 8257d658
    UBOOL LineCheck(struct FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) override; // 8257d4d0
    void BlendPhysicsBones(const TArray<BYTE>& requiredBones, FLOAT weight); // 8250fe30
    class USkeletalMesh* SkeletalMesh;
    class UAnimTree* AnimTreeTemplate;
    class UAnimNode* Animations;
    TArray<class UAnimNode*> AnimTickArray{};
    class UPhysicsAsset* PhysicsAsset;
    class UPhysicsAssetInstance* PhysicsAssetInstance;
    FLOAT PhysicsWeight;
    void* MeshObject;
    FColor WireframeColor;
    TArray<FMatrix> SpaceBases{};
    TArray<FBoneAtom> LocalAtoms{};
    TArray<BYTE> RequiredBones{};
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
    TArray<FVector> ClothMeshPosData{};
    TArray<FVector> ClothMeshNormalData{};
    TArray<INT> ClothMeshIndexData{};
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
    void CheckForErrors() override; // 0x21c, 8245c9a8
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231df88
    virtual void SetAssetPhysicsState(UBOOL bWakeBodies); // 0x28c, 823bc938
    virtual void GetAssetPhysicsState(); // 0x288, 823bc700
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

    INT CostFor(APawn* p) override; // 0xc8, 823b3dc0
    FPlane PathColor() override; // 0xdc, 82326b18

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class ALadderVolume : public APhysicsVolume
{
    DECLARE_CLASS(ALadderVolume, APhysicsVolume, UObject, 0x0, "Engine", "Engine")

    UBOOL AddMyMarker(AActor* scout) override; // 0x200, 823b04d8
    FVector FindCenter(); // 823b03c0
    FVector FindTop(FVector v); // 823b0888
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

    virtual UBOOL ShouldBeLoaded(const FVector& viewLocation) { return 1; } // 0xc8, 823e2388
    virtual UBOOL ShouldBeVisible(const FVector& viewLocation); // 0xcc, 82379498
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 0x40, 823794c8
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

    UBOOL ShouldBeLoaded(const FVector& viewLocation) override; // 0xc8, 82379610
    FVector Origin;
    FLOAT MaxDistance;
};

class ULevelStreamingKismet : public ULevelStreaming
{
    DECLARE_CLASS(ULevelStreamingKismet, ULevelStreaming, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldBeLoaded(const FVector& viewLocation) override; // 0xc8, 82379600
    UBOOL ShouldBeVisible(const FVector& viewLocation) override; // 0xcc, 823795c0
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

    void CheckForErrors() override; // 0x21c, 823b3538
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

    void PostLoad() override; // 82325d28
    FString Title{NoInit};
    FString Author{NoInit};
    INT IdealPlayerCount;
};

class ALiftCenter : public ANavigationPoint
{
    DECLARE_CLASS(ALiftCenter, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldBeBased() override { return 1; } // 0x29c, 823e2388
    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823ad358
    void ReviewPath(APawn* scout) override; // 0x2a0, 823ad2a0
    void FindBase() override; // 0xd0, 823acc60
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

    void ReviewPath(APawn* scout) override; // 0x2a0, 823acc18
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

    void PostEditChange(UProperty* property) override; // 0x44, 8252a9e8
};

class ULineBatchComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(ULineBatchComponent, UPrimitiveComponent, UObject, 0x100, "Engine", "Engine")

    void Tick(FLOAT deltaTime) override; // 0xe0, 82441410
    FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 824414e8
    virtual void DrawLine(const FVector& start, const FVector& end, FColor color, FLOAT lifeTime, BYTE depthPriority); // 0x1a4, 82441240
    virtual void DrawLines(const TArray<struct FBatchedLine>& lines); // 0x1a8, 82441340
    void* FPrimitiveDrawInterfaceVfTable;
    void* FPrimitiveDrawInterfaceView{};
    TArray<void*> BatchedLines{};
    FLOAT DefaultLifeTime{};
};

template <> inline constexpr size_t SuperAlignment<UObject, UPlayer> = alignof(void*);
class UPlayer : public UObject, public FExec
{
    DECLARE_CLASS(UPlayer, UObject, UObject, 0xc, "Engine", "Engine")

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

    void SendSplitJoin(); // 8237e658
    UBOOL SpawnPlayActor(const FString& URL, FString& outError); // 8237e538
    ULocalPlayer(); // 8237e450
    void FinishDestroy() override; // 0x28, 8237e730
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override; // 0xc8, 8237f838
    void ExecMacro(const TCHAR* filename, FOutputDevice& ar); // 82380ad8
    void UpdatePostProcessSettings(const FVector& viewLocation); // 8237e7c0
    struct FSceneView* CalcSceneView(struct FSceneViewFamily* family, FVector& viewLocation, FRotator& viewRotation, FViewport* viewport); // 8237edf8
    INT ControllerId;
    class UGameViewportClient* ViewportClient;
    FVector2D Origin;
    FVector2D Size;
    class UPostProcessChain* PlayerPostProcess;
    void* ViewState{};
    FSynchronizedActorVisibilityHistory ActorVisibilityHistory{};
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

    INT CostFor(APawn* p) override; // 0xc8, 823b3e88

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UMaterialEffect : public UPostProcessEffect
{
    DECLARE_CLASS(UMaterialEffect, UPostProcessEffect, UObject, 0x0, "Engine", "Engine")

    struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) override; // 0xc8, 8252c2c8
    class UMaterialInstance* Material;
};

class UMaterialExpression : public UObject
{
    DECLARE_CLASS(UMaterialExpression, UObject, UMaterial, 0x1, "Engine", "Engine")

    // an expression that this one reads goes away
    virtual void RemoveReference(UMaterialExpression* expression) {} // 0xc8, 82482408
    virtual INT Compile(class FMaterialCompiler* compiler) { return -1; } // 0xcc, 822ba090
    virtual void GetOutputs(TArray<struct FExpressionOutput>& outputs) const; // 0xd0, 824b4c20
    virtual INT GetWidth() const { return 112; } // 0xd4, 824b82c8
    virtual INT GetHeight() const; // 0xd8, 824b4c98
    virtual UBOOL UsesLeftGutter() const { return 0; } // 0xdc, 82790788
    virtual UBOOL UsesRightGutter() const { return 0; } // 0xe0, 82790788
    virtual FString GetCaption() const { return TEXT("Expression"); } // 0xe4, 824b4d20
    virtual INT GetLabelPadding() const { return 0; } // 0xe8, 82790788
    virtual INT CompilerError(class FMaterialCompiler* compiler, const TCHAR* message); // 0xec, 824b4d58
    void PostEditChange(UProperty* property) override; // 824b4bc0
    INT EditorX;
    INT EditorY;
    BITFIELD bRealtimePreview : 1;
    class UMaterialExpressionCompound* Compound;
    FString Desc{NoInit};
};

class UMaterialExpressionAbs : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionAbs, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b88b8
    FString GetCaption() const override { return TEXT("Abs"); } // 824b8938
    FExpressionInput Input;
};

class UMaterialExpressionAdd : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionAdd, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b5800
    FString GetCaption() const override { return TEXT("Add"); } // 824b58a0
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionAppendVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionAppendVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b6f18
    FString GetCaption() const override { return TEXT("AppendVector"); } // 824b6fb8
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionBumpOffset : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionBumpOffset, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6ef0
    INT Compile(FMaterialCompiler* compiler) override; // 824b6d20
    FString GetCaption() const override { return TEXT("BumpOffset"); } // 824b6eb8
    FExpressionInput Coordinate;
    FExpressionInput Height;
    FLOAT HeightRatio;
    FLOAT ReferencePlane;
};

class UMaterialExpressionCameraVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCameraVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b6480
    FString GetCaption() const override { return TEXT("Camera Vector"); } // 824b6498
};

class UMaterialExpressionCeil : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCeil, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b70a8
    FString GetCaption() const override { return TEXT("Ceil"); } // 824b7128
    FExpressionInput Input;
};

class UMaterialExpressionClamp : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionClamp, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5dc0
    INT Compile(FMaterialCompiler* compiler) override; // 824b5f60
    FString GetCaption() const override { return TEXT("Clamp"); } // 824b60a8
    FExpressionInput Input;
    FExpressionInput Min;
    FExpressionInput Max;
};

class UMaterialExpressionComment : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionComment, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    FString GetCaption() const override { return TEXT("Comment"); } // 824b8d78
    INT PosX;
    INT PosY;
    INT SizeX;
    INT SizeY;
    FString Text{NoInit};
};

class UMaterialExpressionComponentMask : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionComponentMask, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b6338
    FString GetCaption() const override { return TEXT("Component Mask"); } // 824b63c8
    FExpressionInput Input;
    BITFIELD R : 1;
    BITFIELD G : 1;
    BITFIELD B : 1;
    BITFIELD A : 1;
};

class UMaterialExpressionCompound : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCompound, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b8e28
    FString GetCaption() const override; // 824b8db0
    TArray<class UMaterialExpression*> MaterialExpressions{NoInit};
    FString Caption{NoInit};
    BITFIELD bExpanded : 1;
};

class UMaterialExpressionConstant : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b5df8
    FString GetCaption() const override { return TEXT("Constant"); } // 824b5e10
    FLOAT R;
};

class UMaterialExpressionConstant2Vector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant2Vector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b5e48
    FString GetCaption() const override { return TEXT("Constant 2 Vector"); } // 824b5e68
    FLOAT R;
    FLOAT G;
};

class UMaterialExpressionConstant3Vector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant3Vector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b5ea0
    FString GetCaption() const override { return TEXT("Constant 3 Vector"); } // 824b5ec8
    FLOAT R;
    FLOAT G;
    FLOAT B;
};

class UMaterialExpressionConstant4Vector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionConstant4Vector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b5f00
    FString GetCaption() const override { return TEXT("Constant 4 Vector"); } // 824b5f28
    FLOAT R;
    FLOAT G;
    FLOAT B;
    FLOAT A;
};

class UMaterialExpressionCosine : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCosine, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b6c28
    FString GetCaption() const override { return TEXT("Cosine"); } // 824b6ce8
    FExpressionInput Input;
    FLOAT Period;
};

class UMaterialExpressionCrossProduct : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionCrossProduct, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b6260
    FString GetCaption() const override { return TEXT("Cross Product"); } // 824b6300
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionTextureSample : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTextureSample, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b4ff8
    INT Compile(FMaterialCompiler* compiler) override; // 824b4e10
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("Texture Sample"); } // 824b5010
    INT GetLabelPadding() const override { return 8; } // 827deed8
    class UTexture* Texture;
    FExpressionInput Coordinates;
};

class UMaterialExpressionDepthBiasBlend : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionDepthBiasBlend, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b7778
    INT Compile(FMaterialCompiler* compiler) override; // 824b7218
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b7600
    FString GetCaption() const override { return TEXT("DepthBiasBlend"); } // 824b7740
    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput Bias;
};

class UMaterialExpressionDepthBiasedAlpha : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDepthBiasedAlpha, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b7908
    INT Compile(FMaterialCompiler* compiler) override; // 824b77b0
    FString GetCaption() const override { return TEXT("DepthBiasedAlpha"); } // 824b78d0
    INT GetLabelPadding() const override { return 8; } // 827deed8
    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput Alpha;
    FExpressionInput Bias;
};

class UMaterialExpressionDepthBiasedBlend : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDepthBiasedBlend, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b7af0
    INT Compile(FMaterialCompiler* compiler) override; // 824b7930
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("DepthBiasedBlend"); } // 824b7ab8
    INT GetLabelPadding() const override { return 8; } // 827deed8
    BITFIELD bNormalize : 1;
    FLOAT BiasScale;
    FExpressionInput RGB;
    FExpressionInput Alpha;
    FExpressionInput Bias;
};

class UMaterialExpressionDesaturation : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDesaturation, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b7b28
    FString GetCaption() const override { return TEXT("Desaturation"); } // 824b3440
    FExpressionInput Input;
    FExpressionInput Percent;
    FLinearColor LuminanceFactors;
};

class UMaterialExpressionDestColor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDestColor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b5a50
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("DestColor"); } // 824b5a68
};

class UMaterialExpressionDestDepth : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDestDepth, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b5aa0
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b8c10
    FString GetCaption() const override { return TEXT("DestDepth"); } // 824b5ac0
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionDivide : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDivide, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b5af8
    FString GetCaption() const override { return TEXT("Divide"); } // 824b5b98
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionDotProduct : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionDotProduct, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b6188
    FString GetCaption() const override { return TEXT("Dot Product"); } // 824b6228
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionFlipBookSample : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionFlipBookSample, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b56d0
    FString GetCaption() const override { return TEXT("FlipBook Sample"); } // 824b57c8
};

class UMaterialExpressionFloor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionFloor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b6ff0
    FString GetCaption() const override { return TEXT("Floor"); } // 824b7070
    FExpressionInput Input;
};

class UMaterialExpressionFrac : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionFrac, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b7160
    FString GetCaption() const override { return TEXT("Frac"); } // 824b71e0
    FExpressionInput Input;
};

class UMaterialExpressionFresnel : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionFresnel, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b4ff8
    INT Compile(FMaterialCompiler* compiler) override; // 824b8ea0
    FString GetCaption() const override { return TEXT("Fresnel"); } // 824b37f8
    FLOAT Exponent;
    FExpressionInput Normal;
};

class UMaterialExpressionIf : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionIf, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b8790
    INT Compile(FMaterialCompiler* compiler) override; // 824b8598
    FString GetCaption() const override { return TEXT("If"); } // 824b8758
    FExpressionInput A;
    FExpressionInput B;
    FExpressionInput AGreaterThanB;
    FExpressionInput AEqualsB;
    FExpressionInput ALessThanB;
};

class UMaterialExpressionLightVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionLightVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b8308
    FString GetCaption() const override { return TEXT("Light Vector"); } // 824b8320
};

class UMaterialExpressionLinearInterpolate : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionLinearInterpolate, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5dc0
    INT Compile(FMaterialCompiler* compiler) override; // 824b5ca8
    FString GetCaption() const override { return TEXT("Linear Interpolat"); } // 824b5d88
    FExpressionInput A;
    FExpressionInput B;
    FExpressionInput Alpha;
};

class UMaterialExpressionMeshEmitterVertexColor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionMeshEmitterVertexColor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b58d8
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("MeshEmit VertColor"); } // 824b5940
};

class UMaterialExpressionMeshSubUV : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionMeshSubUV, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b8018
    FString GetCaption() const override { return TEXT("Mesh SubUV"); } // 824b82d0
};

class UMaterialExpressionMultiply : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionMultiply, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b5978
    FString GetCaption() const override { return TEXT("Multiply"); } // 824b5a18
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionNormalize : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionNormalize, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b7c40
    FString GetCaption() const override { return TEXT("Normalize"); } // 824b3b30
    FExpressionInput VectorInput;
};

class UMaterialExpressionOneMinus : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionOneMinus, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b87e8
    FString GetCaption() const override { return TEXT("1-x"); } // 824b8880
    FExpressionInput Input;
};

class UMaterialExpressionPanner : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionPanner, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b6520
    FString GetCaption() const override { return TEXT("Panner"); } // 824b66c0
    FExpressionInput Coordinate;
    FExpressionInput Time;
    FLOAT SpeedX;
    FLOAT SpeedY;
};

class UMaterialExpressionParticleSubUV : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionParticleSubUV, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b7d40
    FString GetCaption() const override { return TEXT("Particle SubUV"); } // 824b7fe0
};

class UMaterialExpressionPixelDepth : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionPixelDepth, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b8468
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b8c10
    FString GetCaption() const override { return TEXT("PixelDepth"); } // 824b8488
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionPower : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionPower, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b84c0
    FString GetCaption() const override { return TEXT("Power"); } // 824b8560
    FExpressionInput Base;
    FExpressionInput Exponent;
};

class UMaterialExpressionReflectionVector : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionReflectionVector, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b64d0
    FString GetCaption() const override { return TEXT("Reflection Vector"); } // 824b64e8
};

class UMaterialExpressionRotator : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionRotator, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b66f8
    FString GetCaption() const override { return TEXT("Rotator"); } // 824b6af0
    FExpressionInput Coordinate;
    FExpressionInput Time;
    FLOAT CenterX;
    FLOAT CenterY;
    FLOAT Speed;
};

class UMaterialExpressionScalarParameter : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionScalarParameter, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b7c20
    FString GetCaption() const override { return TEXT("Scalar parameter"); } // 824b3ee8
    FName ParameterName{NoInit};
    FLOAT DefaultValue;
};

class UMaterialExpressionSceneDepth : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSceneDepth, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b8ba0
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b8c10
    FString GetCaption() const override { return TEXT("Scene Depth"); } // 824b8c88
    FExpressionInput Coordinates;
    BITFIELD bNormalize : 1;
};

class UMaterialExpressionSceneTexture : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSceneTexture, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b8970
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("Scene Texture Sample"); } // 824b8b68
    FExpressionInput Coordinates;
    BYTE SceneTextureType;
};

class UMaterialExpressionScreenPosition : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionScreenPosition, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b8358
    FString GetCaption() const override { return TEXT("Screen Position"); } // 824b8378
    BITFIELD ScreenAlign : 1;
};

class UMaterialExpressionSine : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSine, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b6b28
    FString GetCaption() const override { return TEXT("Sine"); } // 824b6bf0
    FExpressionInput Input;
    FLOAT Period;
};

class UMaterialExpressionSquareRoot : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSquareRoot, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b83b0
    FString GetCaption() const override { return TEXT("Square root"); } // 824b8430
    FExpressionInput Input;
};

class UMaterialExpressionSubtract : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionSubtract, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b5048
    INT Compile(FMaterialCompiler* compiler) override; // 824b5bd0
    FString GetCaption() const override { return TEXT("Subtract"); } // 824b5c70
    FExpressionInput A;
    FExpressionInput B;
};

class UMaterialExpressionTextureCoordinate : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTextureCoordinate, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b60e0
    FString GetCaption() const override { return TEXT("Texture Coordinate"); } // 824b6150
    INT CoordinateIndex;
    FLOAT Tiling;
};

class UMaterialExpressionTextureSampleParameter : public UMaterialExpressionTextureSample
{
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameter, UMaterialExpressionTextureSample, UMaterial, 0x0, "Engine", "Engine")

    virtual UBOOL TextureIsValid(UTexture* texture) const { return 0; } // 0xf0, 82790788
    virtual const TCHAR* GetRequirements() const { return TEXT("Invalid texture type"); } // 0xf4, 824b52a0
    INT Compile(FMaterialCompiler* compiler) override; // 824b5070
    FString GetCaption() const override { return TEXT("Parameter TextureSample"); } // 824b5268
    virtual void SetDefaultTexture() {} // 0xf8, 82482408
    FName ParameterName{NoInit};
};

class UMaterialExpressionTextureSampleParameter2D : public UMaterialExpressionTextureSampleParameter
{
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameter2D, UMaterialExpressionTextureSampleParameter, UMaterial, 0x0, "Engine", "Engine")

    UBOOL TextureIsValid(UTexture* texture) const override; // 824b52e8
    const TCHAR* GetRequirements() const override { return TEXT("Requires Texture2D"); } // 824b5368
    FString GetCaption() const override { return TEXT("2D Sample"); } // 824b52b0
    void SetDefaultTexture() override; // 824b5378
};

class UTextureCube : public UTexture
{
    DECLARE_CLASS(UTextureCube, UTexture, UObject, 0x0, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82542118
    void Serialize(FArchive& ar) override;
    FLOAT GetSurfaceWidth() const override;
    FLOAT GetSurfaceHeight() const override;
    class UTexture2D* GetFace(INT face) const;
    void PostLoad() override; // 82540ea0
    void PostEditChange(UProperty* property) override; // 82540e58
    FString GetDesc() override; // 82541150
    class FTextureResource* CreateResource() override; // 825416a0
    DWORD GetMaterialType() override { return 0x20; } // 82541800
    void Validate(); // 82540ed8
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

    UBOOL TextureIsValid(UTexture* texture) const override; // 824b54b0
    const TCHAR* GetRequirements() const override { return TEXT("Requires TextureCube"); } // 824b5530
    FString GetCaption() const override { return TEXT("Cube Sample"); } // 824b5478
    void SetDefaultTexture() override; // 824b5540
};

class UMaterialExpressionTextureSampleParameterMovie : public UMaterialExpressionTextureSampleParameter
{
    DECLARE_CLASS(UMaterialExpressionTextureSampleParameterMovie, UMaterialExpressionTextureSampleParameter, UMaterial, 0x0, "Engine", "Engine")

    UBOOL TextureIsValid(UTexture* texture) const override; // 824b5678
    const TCHAR* GetRequirements() const override { return TEXT("Requires TextureMovie"); } // 824b56c0
    FString GetCaption() const override { return TEXT("Movie Sample"); } // 824b5640
};

class UMaterialExpressionTime : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTime, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b6418
    FString GetCaption() const override { return TEXT("Time"); } // 824b6448
    BITFIELD bIgnorePause : 1;
};

class UMaterialExpressionTransform : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionTransform, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    void RemoveReference(UMaterialExpression* expression) override; // 824b6400
    INT Compile(FMaterialCompiler* compiler) override; // 824b8cc0
    FString GetCaption() const override { return TEXT("Coordinate Transform"); } // 824b8d40
    FExpressionInput Input;
    BYTE TransformType;
};

class UMaterialExpressionVectorParameter : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionVectorParameter, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b7c00
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("Vector parameter"); } // 824b49e0
    FName ParameterName{NoInit};
    FLinearColor DefaultValue;
};

class UMaterialExpressionVertexColor : public UMaterialExpression
{
    DECLARE_CLASS(UMaterialExpressionVertexColor, UMaterialExpression, UMaterial, 0x0, "Engine", "Engine")

    INT Compile(FMaterialCompiler* compiler) override; // 824b7cf0
    void GetOutputs(TArray<FExpressionOutput>& outputs) const override; // 824b89e0
    FString GetCaption() const override { return TEXT("Vertex Color"); } // 824b7d08
};

class AMaterialInstanceActor : public AActor
{
    DECLARE_CLASS(AMaterialInstanceActor, AActor, UObject, 0x0, "Engine", "Engine")

    class UMaterialInstanceConstant* MatInst;
};

class UMaterialInstanceConstant : public UMaterialInstance
{
    DECLARE_CLASS(UMaterialInstanceConstant, UMaterialInstance, UObject, 0x0, "Engine", "Engine")

    class UMaterial* GetMaterial() override; // 0xdc, 8241b928
    class UPhysicalMaterial* GetPhysicalMaterial() override; // 0xe8, 8241ba80
    UMaterialInstanceConstant(); // 8241b838
    void PostLoad() override; // 8241c1d0
    void PostEditChange(UProperty* property) override; // 8241c248
    void FinishDestroy() override; // 8241c280
    void InitResources(); // 8241b5b0
    void SetVectorParameterValue(FName parameterName, FLinearColor value); // 8241bb38
    void SetScalarParameterValue(FName parameterName, FLOAT value); // 8241bc88
    void SetTextureParameterValue(FName parameterName, class UTexture* value); // 8241bd80
    UBOOL GetVectorParameterValue(FName parameterName, FLinearColor& value) override; // 8241be80
    UBOOL GetScalarParameterValue(FName parameterName, FLOAT& value) override; // 8241bfa8
    UBOOL GetTextureParameterValue(FName parameterName, class UTexture*& value) override; // 8241c0b8
    UBOOL IsDependent(UMaterialInstance* testDependency) override; // 8241b9c8
    class FMaterialInstance* GetInstance(UBOOL bSelected) const override; // 8241ba70
    class UPhysicalMaterial* PhysMaterial;
    class UMaterialInstance* Parent;
    TArray<FVectorParameterValue> VectorParameterValues{NoInit};
    TArray<FScalarParameterValue> ScalarParameterValues{NoInit};
    TArray<FTextureParameterValue> TextureParameterValues{NoInit};
    class FMaterialInstanceConstant* Resources[2]{};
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

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231d9d8
    void PreNetReceive() override; // 0x11c, 8231f890
    void PostNetReceive() override; // 0x120, 8231f8d8
    void eventUpdate();
    void TickSpecial(FLOAT deltaTime) override; // 0x158, 82404de8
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

    virtual UBOOL FactoryIsValid() { return 1; } // 0xc8, 823e2388
    virtual class UPrimitiveComponent* CreatePrimitiveComponent(UObject* inOuter) { return nullptr; } // 0xcc, 82790788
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

    FDecalRenderData* GenerateDecalRenderData(FDecalState* decal) const override; // 0x100, 825c7948
    UBOOL HasUnlitDistortion() const override; // 0x11c, 825c7800
    UBOOL HasUnlitTranslucency() const override; // 0x120, 825c78a8
    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 825c7500
    void UpdateBounds() override; // 0x118, 825c7560
    void CacheLighting(const struct FLightingCacheOptions& options) override; // 0xe8, 825c9a48
    void InvalidateLightingCache() override; // 0xec, 825cc3b8
    void GetLightMapResolution(INT& width, INT& height) const override; // 0x108, 825cc500
    void GetLightAndShadowMapMemoryUsage(INT& lightMapMemory, INT& shadowMapMemory) const override; // 0x10c, 825cc880
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 8252f8f8
    void GenerateElements(); // 825c4d48
    void InitFromModel(class UModel* model, INT zoneIndex, INT componentIndex, DWORD polyFlags, const TArray<WORD>& nodes); // 8252f410
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 8252f798
    class UObject* Model;
    INT ZoneIndex;
    INT ComponentIndex;
    TArray<void*> Nodes{};
    TArray<INT> Edges{};
    FModelElements Elements{};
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
    virtual void DrawMorphNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bCurves) {} // 0xd4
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
    void DrawMorphNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bCurves) override; // 0xd4, 824ef180
    class UMorphTarget* Target;
    FName MorphName{NoInit};

    void execSetMorphTarget(FFrame& Stack, RESULT_DECL);
};

class UMorphNodeWeightBase : public UMorphNodeBase
{
    DECLARE_CLASS(UMorphNodeWeightBase, UMorphNodeBase, UObject, 0x1, "Engine", "Engine")

    void GetNodes(TArray<UMorphNodeBase*>& nodes) override;
    FIntPoint GetConnectionLocation(INT connType, INT connIndex) override;
    void DrawMorphNode(class FCanvas* canvas, UBOOL bSelected, UBOOL bCurves) override; // 0xd4, 824ee408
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
    FMorphLODModels MorphLODModels{};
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

    struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) override; // 0xc8, 82530e88
    FLOAT MaxVelocity;
    FLOAT MotionBlurAmount;
    FLOAT CameraRotationThreshold;
    FLOAT CameraTranslationThreshold;
};

class UMultiFont : public UFont
{
    DECLARE_CLASS(UMultiFont, UFont, UObject, 0x0, "Engine", "Engine")

    virtual INT GetResolutionTestTableIndex(FLOAT heightTest); // 0xd0, 82527520
    void Serialize(FArchive& ar) override;
    INT GetResolutionPageIndex(FLOAT heightTest) override; // 0xc8, 82527580
    FLOAT GetScalingFactor(FLOAT heightTest) override; // 0xcc, 82527600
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

    void CheckForErrors() override; // 0x21c, 823b2680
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

template <> inline constexpr size_t SuperAlignment<UObject, UOnlineSubsystem> = alignof(void*);
class UOnlineSubsystem : public UObject, public FTickableObject
{
    DECLARE_CLASS(UOnlineSubsystem, UObject, UObject, 0x1, "Engine", "Engine")

    void Tick(FLOAT deltaTime) override {} // 82482408
    UBOOL IsTickable() override { return !(ObjectFlags & (RF_Unreachable | RF_AsyncLoading)); } // 8221db88
    UBOOL IsTickableWhenPaused() override { return 1; } // 823e2388
    virtual void InstallContent(const FOnlineContent& content); // 0xc8, 82382390
    virtual void RemoveContent(INT numUsers); // 0xcc, 82383720
    FScriptInterface PlayerInterface{};
    FScriptInterface PlayerInterfaceEx{};
    FScriptInterface SystemInterface{};
    FScriptInterface GameInterface{};
    FScriptInterface ContentInterface{};
    FScriptInterface VoiceInterface{};
    FScriptInterface StatsInterface{};
};

class USettings : public UObject
{
    DECLARE_CLASS(USettings, UObject, UObject, 0x1, "Engine", "Engine")

    virtual void UpdateProperties(TArray<FSettingsProperty>& props, UBOOL bShouldAddIfMissing); // 0x128, 822f9e90
    virtual void UpdateStringSettings(TArray<FLocalizedStringSetting>& settings, UBOOL bShouldAddIfMissing); // 0x124, 822f9da0
    virtual BYTE GetPropertyType(INT propertyId); // 0x120, 822f9d58
    virtual UBOOL GetIntProperty(INT propertyId, INT& value); // 0x114, 822f9bc8
    virtual void SetIntProperty(INT propertyId, INT value); // 0x110, 822f9b70
    virtual UBOOL GetFloatProperty(INT propertyId, FLOAT& value); // 0x10c, 822f9af0
    virtual void SetFloatProperty(INT propertyId, FLOAT value); // 0x108, 822f9aa0
    virtual FName GetPropertyName(INT propertyId); // 0xf8, 822f9840
    virtual UBOOL GetPropertyId(FName propertyName, INT& propertyId); // 0xf4, 822f97d0
    virtual FName GetStringSettingValueNameByName(FName stringSettingName); // 0xec, 822f95b8
    virtual FName GetStringSettingValueName(INT stringSettingId, INT valueIndex); // 0xe8, 822f9428
    virtual UBOOL IsWildcardStringSetting(INT stringSettingId); // 0xe4, 822f94d8
    virtual FName GetStringSettingName(INT stringSettingId); // 0xe0, 822f93b8
    virtual UBOOL GetStringSettingId(FName stringSettingName, INT& stringSettingId); // 0xdc, 822f9348
    virtual UBOOL GetStringSettingValueByName(FName stringSettingName, INT& valueIndex); // 0xd8, 822f92d0
    virtual void SetStringSettingValueByName(FName stringSettingName, INT valueIndex, UBOOL bShouldAutoAdd); // 0xd4, 822f9270
    virtual UBOOL GetStringSettingValueNames(INT stringSettingId, TArray<FName>& values); // 0xd0, 822f9118
    virtual UBOOL GetStringSettingValue(INT stringSettingId, INT& valueIndex); // 0xcc, 822f90c0
    virtual void SetStringSettingValue(INT stringSettingId, INT valueIndex, UBOOL bShouldAutoAdd); // 0xc8, 822f9018
    virtual UBOOL GetStringProperty(INT propertyId, FString& value); // 0x11c, 822f9cb0
    virtual void SetStringProperty(INT propertyId, const FString& value); // 0x118, 822f9c40
    virtual UBOOL SetPropertyFromStringByName(FName propertyName, FString& newValue); // 0x104, 822f99f8
    virtual FString GetPropertyAsStringByName(FName propertyName); // 0x100, 822f9938
    virtual FString GetPropertyAsString(INT propertyId); // 0xfc, 822f98b0
    virtual UBOOL SetStringSettingValueFromStringByName(FName stringSettingName, FString& newValue); // 0xf0, 822f9680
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

    virtual void SetDefaultVersionNumber(); // 0x110, 82364448
    virtual INT GetVersionNumber(); // 0x10c, 823643f0
    virtual void AppendVersionToSettings(); // 0x108, 823642b8
    virtual void AppendVersionToReadIds(); // 0x104, 823641f8
    virtual void SetToDefaults(); // 0x100, 823640e8
    virtual UBOOL SetProfileSettingValueInt(INT profileSettingId, INT value); // 0xfc, 82363ff0
    virtual UBOOL SetProfileSettingValueId(INT profileSettingId, INT value); // 0xf8, 82363ef8
    virtual UBOOL GetProfileSettingValueFloat(INT profileSettingId, FLOAT& value); // 0xf4, 82363e40
    virtual UBOOL GetProfileSettingValueInt(INT profileSettingId, INT& value); // 0xf0, 82363d90
    virtual UBOOL GetProfileSettingValueId(INT profileSettingId, INT& valueId); // 0xec, 82363ce0
    virtual UBOOL GetProfileSettingValues(INT profileSettingId, TArray<FName>& values); // 0xdc, 82363920
    virtual FName GetProfileSettingValueName(INT profileSettingId); // 0xd8, 82363838
    virtual UBOOL IsProfileSettingIdMapped(INT profileSettingId); // 0xd0, 82363578
    virtual FName GetProfileSettingName(INT profileSettingId); // 0xcc, 82363520
    virtual UBOOL GetProfileSettingId(FName profileSettingName, INT& profileSettingId); // 0xc8, 823634c0
    virtual UBOOL SetProfileSettingValue(INT profileSettingId, FString& newValue); // 0xe8, 82363b50
    virtual UBOOL SetProfileSettingValueByName(FName profileSettingName, FString& newValue); // 0xe4, 82363ad8
    virtual UBOOL GetProfileSettingValueByName(FName profileSettingName, FString& value); // 0xe0, 82363a60
    virtual UBOOL GetProfileSettingValue(INT profileSettingId, FString& value); // 0xd4, 823635c0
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

    virtual FName GetViewName(INT viewId); // 0xcc, 82448ea8
    virtual UBOOL GetViewId(FName viewName, INT& viewId); // 0xc8, 82448e48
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

    virtual void DecrementIntStat(INT statId, INT decBy); // 0xec, 82449170
    virtual void DecrementFloatStat(INT statId, FLOAT decBy); // 0xe8, 82449110
    virtual void IncrementIntStat(INT statId, INT incBy); // 0xe4, 824490b0
    virtual void IncrementFloatStat(INT statId, FLOAT incBy); // 0xe0, 82449050
    virtual void SetIntStat(INT statId, INT value); // 0xdc, 82449000
    virtual void SetFloatStat(INT statId, FLOAT value); // 0xd8, 82448fb8
    virtual FName GetStatName(INT statId); // 0xd4, 82448f60
    virtual UBOOL GetStatId(FName statName, INT& statId); // 0xd0, 82448f00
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

    class UParticleLODLevel* GetCurrentLODLevel(struct FEmitterInstance* instance); // 824497d8
    virtual struct FEmitterInstance* CreateInstance(class UParticleSystemComponent* component) { return nullptr; } // 0xc8, 82790788
    virtual void SetToSensibleDefaults() {} // 0xcc, 82482408
    virtual void UpdateModuleLists(); // 0xd0, 8244ae58
    virtual UBOOL AutogenerateLowestLODLevel(UBOOL bDuplicateHighest); // 0xd8, 8244b760
    virtual UBOOL CalculateMaxActiveParticleCount(); // 0xdc, 8244b990
    void GetLODLevels(INT setting, class UParticleLODLevel*& level, class UParticleLODLevel*& lower) const; // 8244b6c0
    void PostLoad() override; // 8244aeb8
    void PreEditChange(UProperty* property) override; // 8244b588
    void PostEditChange(UProperty* property) override; // 8244b590
    virtual void SetLODCount(INT count) {} // 0xd4, 82482408
    void ConvertOldModules(); // 8244a088
    void ConvertToLODLevels();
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

    virtual void UpdateModuleLists(); // 0xc8, 8244a5a8
    virtual UBOOL GenerateFromLODLevel(class UParticleLODLevel* source, FLOAT percentage, UBOOL bGenerateModuleData = 1); // 0xcc, 8244a778
    virtual INT CalculateMaxActiveParticleCount(); // 0xd4, 8244a990
    virtual UBOOL GenerateFromBoundingLODLevels(class UParticleLODLevel* high, class UParticleLODLevel* low); // 0xd0, 8244aca0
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

    virtual void Spawn(struct FEmitterInstance* owner, INT offset, FLOAT spawnTime) {} // 0xc8
    virtual void Update(struct FEmitterInstance* owner, INT offset, FLOAT deltaTime) {} // 0xcc
    // the bytes of the module's payload in every particle, and in the instance
    virtual DWORD RequiredBytes(struct FEmitterInstance* owner = nullptr) { return 0; } // 0xd0
    virtual DWORD RequiredBytesPerInstance(struct FEmitterInstance* owner = nullptr) { return 0; } // 0xd4
    virtual void SpawnLOD(struct FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) {} // 0xd8
    virtual void UpdateLOD(struct FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) {} // 0xdc
    virtual void AutoPopulateInstanceProperties(UParticleSystemComponent* component); // 0xec, 824d1468
    virtual UBOOL ScaleColorDistribution(UDistributionFloat* distribution); // 0xfc, 824d1c98
    virtual UBOOL ScaleColorDistribution(UDistributionVector* distribution); // 0x100, 824d2088
    virtual void AddModuleCurvesToEditor(class UInterpCurveEdSetup* setup); // 0xe0, 824d1208
    void RemoveModuleCurvesFromEditor(class UInterpCurveEdSetup* setup); // 824d13c0
    virtual void Render3DPreview(struct FEmitterInstance* owner, struct FPrimitiveDrawInterface* pdi) {} // 0xe4
    virtual UBOOL ConvertFloatDistribution(UDistributionFloat* distribution, UDistributionFloat* source, FLOAT percentage); // 0xf4, 824d16a0
    virtual UBOOL ConvertVectorDistribution(UDistributionVector* distribution, UDistributionVector* source, FLOAT percentage); // 0xf8, 824d1980
    virtual UBOOL GenerateLODModuleValues(UParticleModule* source, FLOAT percentage) { return 1; } // 0xf0, 823e2388
    virtual BYTE GetModuleType() const { return EPMT_General; } // 0xe8, 82790788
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector Acceleration{NoInit};
};

class UParticleModuleAccelerationOverLifetime : public UParticleModuleAccelerationBase
{
    DECLARE_CLASS(UParticleModuleAccelerationOverLifetime, UParticleModuleAccelerationBase, UObject, 0x0, "Engine", "Engine")

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector AccelOverLife{NoInit};
};

class UParticleModuleAttractorBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleAttractorBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleAttractorLine : public UParticleModuleAttractorBase
{
    DECLARE_CLASS(UParticleModuleAttractorLine, UParticleModuleAttractorBase, UObject, 0x0, "Engine", "Engine")

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    void Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi) override; // 824e4bd0
    FVector EndPoint0;
    FVector EndPoint1;
    FRawDistributionFloat Range{NoInit};
    FRawDistributionFloat Strength{NoInit};
};

class UParticleModuleAttractorParticle : public UParticleModuleAttractorBase
{
    DECLARE_CLASS(UParticleModuleAttractorParticle, UParticleModuleAttractorBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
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

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    void Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi) override; // 824e5e60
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

    BYTE GetModuleType() const override { return EPMT_Beam; } // 823820e8
};

class UParticleModuleBeamNoise : public UParticleModuleBeamBase
{
    DECLARE_CLASS(UParticleModuleBeamNoise, UParticleModuleBeamBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    virtual void UpdateNoiseLock(); // 0x104, 824eabe8
    void PostEditChange(UProperty* property) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void AutoPopulateInstanceProperties(UParticleSystemComponent* component) override;
    UBOOL ResolveSourceData(struct FParticleBeam2EmitterInstance* beam, struct FBeam2TypeDataPayload* data, const struct FBaseParticle& particle, INT index, UBOOL bSpawning); // 824eaf70
    void PostEditChange(UProperty* property) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void AutoPopulateInstanceProperties(UParticleSystemComponent* component) override;
    UBOOL ResolveTargetData(struct FParticleBeam2EmitterInstance* beam, struct FBeam2TypeDataPayload* data, const struct FBaseParticle& particle, INT index, UBOOL bSpawning); // 824eb838
    void PostEditChange(UProperty* property) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void PostLoad() override;
    void PostEditChange(UProperty* property) override;
    void AddModuleCurvesToEditor(UInterpCurveEdSetup* setup) override;
    FRawDistributionVector StartColor{NoInit};
    FRawDistributionFloat StartAlpha{NoInit};
    BITFIELD bClampAlpha : 1;
};

class UParticleModuleColorByParameter : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColorByParameter, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void AutoPopulateInstanceProperties(UParticleSystemComponent* component) override;
    FName ColorParam{NoInit};
    FColor DefaultColor;
};

class UParticleModuleColorOverLife : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColorOverLife, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    void PostLoad() override; // 0x1c, 824e2cc0
    FRawDistributionVector ColorOverLife{NoInit};
    FRawDistributionFloat AlphaOverLife{NoInit};
    BITFIELD bClampAlpha : 1;
};

class UParticleModuleColorScaleOverLife : public UParticleModuleColorBase
{
    DECLARE_CLASS(UParticleModuleColorScaleOverLife, UParticleModuleColorBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector ColorScaleOverLife{NoInit};
    FRawDistributionFloat AlphaScaleOverLife{NoInit};
    BITFIELD bEmitterTime : 1;
};

class UParticleModuleLifetimeBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleLifetimeBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

    virtual FLOAT GetMaxLifetime() { return 0.f; } // 0x104
};

class UParticleModuleLifetime : public UParticleModuleLifetimeBase
{
    DECLARE_CLASS(UParticleModuleLifetime, UParticleModuleLifetimeBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FLOAT GetMaxLifetime() override;
    FRawDistributionFloat Lifetime{NoInit};
};

class UParticleModuleLocationBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleLocationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleLocation : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocation, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi) override; // 824d28c0
    FRawDistributionVector StartLocation{NoInit};
};

class UParticleModuleLocationDirect : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationDirect, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector Location{NoInit};
    FRawDistributionVector LocationOffset{NoInit};
    FRawDistributionVector ScaleFactor{NoInit};
    FRawDistributionVector Direction{NoInit};
};

class UParticleModuleLocationEmitter : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationEmitter, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    DWORD RequiredBytesPerInstance(FEmitterInstance* owner = nullptr) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
    FName EmitterName{NoInit};
};

class UParticleModuleLocationPrimitiveBase : public UParticleModuleLocationBase
{
    DECLARE_CLASS(UParticleModuleLocationPrimitiveBase, UParticleModuleLocationBase, UObject, 0x0, "Engine", "Engine")

    // a random direction inside of the allowed sides, not of unit length
    virtual void DetermineUnitDirection(FEmitterInstance* owner, FVector& direction); // 0x104, 824d3ce0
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi) override; // 824d5350
    BITFIELD RadialVelocity : 1;
    FRawDistributionFloat StartRadius{NoInit};
    FRawDistributionFloat StartHeight{NoInit};
    BYTE HeightAxis;
};

class UParticleModuleLocationPrimitiveSphere : public UParticleModuleLocationPrimitiveBase
{
    DECLARE_CLASS(UParticleModuleLocationPrimitiveSphere, UParticleModuleLocationPrimitiveBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi) override; // 824d5f10
    FRawDistributionFloat StartRadius{NoInit};
};

class UParticleModuleRotationBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleRotationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleMeshRotation : public UParticleModuleRotationBase
{
    DECLARE_CLASS(UParticleModuleMeshRotation, UParticleModuleRotationBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector StartRotationRate{NoInit};
};

class UParticleModuleOrientationBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleOrientationBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleOrientationAxisLock : public UParticleModuleOrientationBase
{
    DECLARE_CLASS(UParticleModuleOrientationAxisLock, UParticleModuleOrientationBase, UObject, 0x0, "Engine", "Engine")

    virtual void SetLockAxis(BYTE lockFlags); // 0x104, 824d6368
    void PostEditChange(UProperty* property) override;
    BYTE LockAxisFlags;
};

class UParticleModuleRequired : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleRequired, UParticleModule, UObject, 0x0, "Engine", "Engine")

    void PostEditChange(UProperty* property) override;
    UBOOL GenerateLODModuleValues(UParticleModule* source, FLOAT percentage) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionFloat StartRotation{NoInit};
};

class UParticleModuleRotationOverLifetime : public UParticleModuleRotationBase
{
    DECLARE_CLASS(UParticleModuleRotationOverLifetime, UParticleModuleRotationBase, UObject, 0x0, "Engine", "Engine")

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionFloat RotationOverLife{NoInit};
    BITFIELD Scale : 1;
};

class UParticleModuleRotationRate : public UParticleModuleRotationRateBase
{
    DECLARE_CLASS(UParticleModuleRotationRate, UParticleModuleRotationRateBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionFloat StartRotationRate{NoInit};
};

class UParticleModuleRotationRateMultiplyLife : public UParticleModuleRotationRateBase
{
    DECLARE_CLASS(UParticleModuleRotationRateMultiplyLife, UParticleModuleRotationRateBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionFloat LifeMultiplier{NoInit};
};

class UParticleModuleSizeBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleSizeBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

};

class UParticleModuleSize : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSize, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector StartSize{NoInit};
};

class UParticleModuleSizeMultiplyLife : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSizeMultiplyLife, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector LifeMultiplier{NoInit};
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
};

class UParticleModuleSizeMultiplyVelocity : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSizeMultiplyVelocity, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector VelocityMultiplier{NoInit};
    BITFIELD MultiplyX : 1;
    BITFIELD MultiplyY : 1;
    BITFIELD MultiplyZ : 1;
};

class UParticleModuleSizeScale : public UParticleModuleSizeBase
{
    DECLARE_CLASS(UParticleModuleSizeScale, UParticleModuleSizeBase, UObject, 0x0, "Engine", "Engine")

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    virtual void SpawnSprite(FEmitterInstance* owner, INT offset, FLOAT spawnTime); // 0x104, 824d7e78
    virtual void SpawnMesh(FEmitterInstance* owner, INT offset, FLOAT spawnTime) {} // 0x108
    virtual void UpdateSprite(FEmitterInstance* owner, INT offset, FLOAT deltaTime); // 0x10c, 824d8100
    virtual void UpdateMesh(FEmitterInstance* owner, INT offset, FLOAT deltaTime); // 0x110, 824d8300
    UBOOL DetermineImageIndex(FEmitterInstance* owner, struct FBaseParticle& particle, BYTE method, INT& image, FLOAT& interp); // 824d8570
    FRawDistributionFloat SubImageIndex{NoInit};
};

class UParticleModuleSubUVDirect : public UParticleModuleSubUVBase
{
    DECLARE_CLASS(UParticleModuleSubUVDirect, UParticleModuleSubUVBase, UObject, 0x0, "Engine", "Engine")

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    virtual void UpdateSprite(FEmitterInstance* owner, INT offset, FLOAT deltaTime); // 0x104, 824d8d40
    virtual void UpdateMesh(FEmitterInstance* owner, INT offset, FLOAT deltaTime); // 0x108, 824d8e58
    virtual void UpdateSpriteLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier); // 0x10c
    virtual void UpdateMeshLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier); // 0x110
    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override { Update(owner, offset, spawnTime); } // 0xc8, 824d7dc0
    FRawDistributionVector SubUVPosition{NoInit};
    FRawDistributionVector SubUVSize{NoInit};
};

class UParticleModuleSubUVSelect : public UParticleModuleSubUVBase
{
    DECLARE_CLASS(UParticleModuleSubUVSelect, UParticleModuleSubUVBase, UObject, 0x0, "Engine", "Engine")

    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    virtual void UpdateSprite(FEmitterInstance* owner, INT offset, FLOAT deltaTime); // 0x104, 824d87c8
    virtual void UpdateMesh(FEmitterInstance* owner, INT offset, FLOAT deltaTime); // 0x108, 824d8a90
    virtual void UpdateSpriteLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier); // 0x10c
    virtual void UpdateMeshLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier); // 0x110
    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override { Update(owner, offset, spawnTime); } // 0xc8, 824d7dc0
    FRawDistributionVector SubImageSelect{NoInit};
};

class UParticleModuleTrailBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleTrailBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

    BYTE GetModuleType() const override { return EPMT_Trail; } // 824ebe10
};

class UParticleModuleTrailSource : public UParticleModuleTrailBase
{
    DECLARE_CLASS(UParticleModuleTrailSource, UParticleModuleTrailBase, UObject, 0x0, "Engine", "Engine")

    void AutoPopulateInstanceProperties(UParticleSystemComponent* component) override; // 824ec4f8
    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void PostEditChange(UProperty* property) override;
    // where the trail starts and its direction there, also noted in the instance. particle is that of the trail.
    UBOOL ResolveSourcePoint(struct FParticleTrail2EmitterInstance* trail, struct FBaseParticle& particle, struct FTrail2TypeDataPayload& data, FVector& position, FVector& tangent); // 824ec5d0
    FVector ResolveSourceOffset(const struct FParticleTrail2EmitterInstance* trail, const struct FTrail2TypeDataPayload& data) const; // 824ecbe0
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    // how many particles the way of the source is good for, what is left of it stays in the instance
    INT GetSpawnCount(struct FParticleTrail2EmitterInstance* trail); // 824ecc78
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
    BYTE TaperMethod;
    FRawDistributionFloat TaperFactor{NoInit};
};

class UParticleModuleTypeDataBase : public UParticleModule
{
    DECLARE_CLASS(UParticleModuleTypeDataBase, UParticleModule, UObject, 0x1, "Engine", "Engine")

    virtual struct FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) { return nullptr; } // 0x104
    virtual void SetToSensibleDefaults() {} // 0x108
    virtual UBOOL IsAMeshEmitter() const { return 0; } // 0x118
    // around the modules that update the particles of an instance
    virtual void PreUpdate(struct FEmitterInstance* owner, INT offset, FLOAT deltaTime) {} // 0x110
    virtual void PostUpdate(struct FEmitterInstance* owner, INT offset, FLOAT deltaTime) {} // 0x114
    BYTE GetModuleType() const override { return EPMT_TypeData; } // 823e2388
    virtual void PreSpawn(struct FEmitterInstance* owner, struct FBaseParticle* particle) {} // 0x10c
};

class UParticleModuleTypeDataBeam : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataBeam, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override; // 824da178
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    void PreSpawn(FEmitterInstance* owner, FBaseParticle* particle) override;
    void AddModuleCurvesToEditor(UInterpCurveEdSetup* setup) override;
    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override;
    // where the parts of the payload are. offset is that of the type data and is moved behind them.
    virtual struct FBeam2DataPointers GetDataPointers(FEmitterInstance* owner, struct FBaseParticle& particle, INT& offset); // 0x11c, 824ea310
    virtual struct FBeam2DataOffsets GetDataPointerOffsets(FEmitterInstance* owner, INT offset); // 0x120, 824ea4c0
    void PostEditChange(UProperty* property) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override; // 0x104, 824d9dc0
    void SetToSensibleDefaults() override; // 0x108, 824d9e58
    UBOOL IsAMeshEmitter() const override { return 1; } // 0x118
    void PostEditChange(UProperty* property) override;
    class UStaticMesh* Mesh;
    BITFIELD CastShadows : 1;
    BITFIELD DoCollisions : 1;
    BITFIELD : 0;
    BYTE MeshAlignment;
};

class UParticleModuleTypeDataNxFluid : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataNxFluid, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override; // 0x104, 824e7300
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

    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override; // 0x104, 824d9ce8
    void PostEditChange(UProperty* property) override;
    INT SubImages_Horizontal;
    INT SubImages_Vertical;
    BYTE InterpolationMethod;
    BITFIELD : 0;
    BITFIELD DirectUV : 1;
};

class UParticleModuleTypeDataTrail : public UParticleModuleTypeDataBase
{
    DECLARE_CLASS(UParticleModuleTypeDataTrail, UParticleModuleTypeDataBase, UObject, 0x0, "Engine", "Engine")

    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override; // 824da178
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

    DWORD RequiredBytes(FEmitterInstance* owner = nullptr) override;
    FEmitterInstance* CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component) override;
    // where the payload is. offset is that of the type data and is moved behind it.
    virtual struct FTrail2TypeDataPayload* GetDataPointers(FEmitterInstance* owner, struct FBaseParticle& particle, INT& offset); // 0x11c, 824ece68
    virtual struct FTrail2DataOffsets GetDataPointerOffsets(FEmitterInstance* owner, INT offset); // 0x120, 824ecea8
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT) override { Update(owner, offset, deltaTime); } // 0xdc, 824d3cd0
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

    // if the modules of the emitter are those that this one stands for, in the same order
    virtual UBOOL IsCompatible(UParticleEmitter* emitter) { return 0; } // 0x104
    virtual UBOOL ConvertToUberModule(UParticleEmitter* emitter) { return 0; } // 0x108
    TArray<FName> RequiredModules{NoInit};
};

class UParticleModuleUberLTISIVCL : public UParticleModuleUberBase
{
    DECLARE_CLASS(UParticleModuleUberLTISIVCL, UParticleModuleUberBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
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

    UBOOL IsCompatible(UParticleEmitter* emitter) override;
    UBOOL ConvertToUberModule(UParticleEmitter* emitter) override;
    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void DetermineUnitDirection(FEmitterInstance* owner, FVector& direction); // 824dc830
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT) override { Spawn(owner, offset, spawnTime); } // 0xd8, 824d3a18
    void PostLoad() override; // 824db5f8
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    void DetermineUnitDirection(FEmitterInstance* owner, FVector& direction); // 824df228
    UBOOL IsCompatible(UParticleEmitter* emitter) override;
    UBOOL ConvertToUberModule(UParticleEmitter* emitter) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    UBOOL IsCompatible(UParticleEmitter* emitter) override;
    UBOOL ConvertToUberModule(UParticleEmitter* emitter) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    UBOOL IsCompatible(UParticleEmitter* emitter) override;
    UBOOL ConvertToUberModule(UParticleEmitter* emitter) override;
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

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector StartVelocity{NoInit};
    FRawDistributionFloat StartVelocityRadial{NoInit};
};

class UParticleModuleVelocityInheritParent : public UParticleModuleVelocityBase
{
    DECLARE_CLASS(UParticleModuleVelocityInheritParent, UParticleModuleVelocityBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector Scale{NoInit};
};

class UParticleModuleVelocityOverLifetime : public UParticleModuleVelocityBase
{
    DECLARE_CLASS(UParticleModuleVelocityOverLifetime, UParticleModuleVelocityBase, UObject, 0x0, "Engine", "Engine")

    void Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime) override;
    void Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime) override;
    void SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier) override;
    void UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier) override;
    FRawDistributionVector VelOverLife{NoInit};
    BITFIELD Absolute : 1;
};

class UParticleSpriteEmitter : public UParticleEmitter
{
    DECLARE_CLASS(UParticleSpriteEmitter, UParticleEmitter, UObject, 0x0, "Engine", "Engine")

    struct FEmitterInstance* CreateInstance(class UParticleSystemComponent* component) override; // 8244baf0
    void SetToSensibleDefaults() override; // 8244bc40
    void PostLoad() override; // 8244ba08
    void PostEditChange(UProperty* property) override; // 8244ba60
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
    virtual UBOOL HurtByVolume(AActor* volume) { return 1; } // 0x2fc, 823e2388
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
    void NotifyBump(AActor* other, const FVector& hitNormal) override; // 8239f430
    void InitRBPhys() override; // 0x1c0, 823bb6a0
    void TermRBPhys(class FRBPhysScene* scene) override; // 0x1c4, 823bb6e8
    virtual void SetPushesRigidBodies(UBOOL bNewPush); // 0x2ac
    ANavigationPoint* FindBestAnchor(AActor* testActor, const FVector& testLocation, UBOOL bStartPoint, UBOOL bOnlyCheckVisible, FLOAT& outDist); // 8241da20
    virtual void MarkEndPoints(ANavigationPoint* endAnchor, AActor* goal, const FVector& goalLocation); // 0x30c, 8241f1f0
    void CheckForErrors() override; // 0x21c, 823b2ef8
    virtual FVector GetCoverDestinationOffset(ACoverLink* link) { return {0.f, 0.f, 0.f}; } // 0x314, 8254a730
    class ANavigationPoint* breadthPathTo(FLOAT (*nodeEval)(ANavigationPoint*, APawn*, FLOAT), ANavigationPoint* start, FLOAT& bestWeight, UBOOL bWeightDetours); // 8241f360
    virtual class ANavigationPoint* CheckDetour(ANavigationPoint* bestDest, ANavigationPoint* start, UBOOL bWeightDetours); // 0x304, 8241f6c0
    virtual FLOAT SecondRouteAttempt(ANavigationPoint* anchor, ANavigationPoint* endAnchor, FLOAT (*nodeEval)(ANavigationPoint*, APawn*, FLOAT), FLOAT bestWeight, AActor* goal, const FVector& goalLocation, FLOAT startDist, FLOAT endDist) { return 0.f; } // 0x310
    void EditorApplyRotation(const FRotator& deltaRotation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x100, 823227d0
    INT NewBestPathTo(ANavigationPoint* start, ANavigationPoint* end); // 8241cf88
    class AInventory* eventCreateInventory(class UClass* NewInvClass, UBOOL bNoActivate); // 821fc2c8
    UBOOL IsNetRelevantFor(class APlayerController* realViewer, AActor* viewer, const FVector& srcLocation) override; // 0x160, 823cc138
    virtual UBOOL CheckRelevanceFrom(const FVector& srcLocation) { return 0; } // 0x334, 82790788
    FLOAT GetNetPriority(const FVector& viewPos, const FVector& viewDir, class APlayerController* viewer, class UActorChannel* channel, FLOAT time, UBOOL bLowBandwidth) override; // 0x108, 823957b0
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231a588
    void GetPredictedVelocity(FVector& velocity) override; // 0xe8, 8231a310
    void PreNetReceive() override; // 0x11c, 8231e4d0
    void PostNetReceiveLocation() override; // 0x124, 8231f1b0
    void eventStartDriving(class AVehicle* V);
    void eventStopDriving(class AVehicle* V);
    void SetHardAttach(UBOOL bNewHardAttach) override; // 0x140, 82323878
    virtual UBOOL TermRagdoll(); // 0x2b4, 823bb918
    virtual UBOOL InitRagdoll(); // 0x2b0, 823bb730
    virtual UBOOL IsValidTargetFor(const AController* controller) const; // 0x28c
    virtual ANavigationPoint* GetBestAnchor(AActor* testActor, FVector testLocation, UBOOL bStartPoint, UBOOL bOnlyCheckVisible, FLOAT& distance); // 0x298, 8238d260
    FVector eventGetPawnViewLocation();
    virtual UBOOL IsBasedWith(const AActor* other) const { return other && (Base == other || other->Base == this); } // 0x2d8, 82395c10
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

    void FinishDestroy() override; // port: UnPhysicsScene.cpp
    void PostEditChange(UProperty* property) override; // 8245c6a8
    UBOOL Rename(const TCHAR* newName = nullptr, UObject* newOuter = nullptr, DWORD flags = 0) override; // 0x68, 8245c800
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
    INT FindBodyIndex(FName boneName) const; // 82458e50
    void GetBodyIndicesBelow(TArray<INT>& indices, FName boneName, class USkeletalMesh* mesh) const; // 82458f10
    UBOOL LineCheck(struct FCheckResult& result, class USkeletalMeshComponent* component, const FVector& end, const FVector& start, const FVector& extent); // 82458728
    FString GetDesc() override; // 825a17a8
    UBOOL PointCheck(struct FCheckResult& result, class USkeletalMeshComponent* component, const FVector& location, const FVector& extent); // 82458a00
    class USkeletalMesh* DefaultSkelMesh;
    TArray<class URB_BodySetup*> BodySetup{NoInit};
    TArray<class URB_ConstraintSetup*> ConstraintSetup{NoInit};
    class UPhysicsAssetInstance* DefaultInstance;
};

class UPhysicsAssetInstance : public UObject
{
    DECLARE_CLASS(UPhysicsAssetInstance, UObject, UObject, 0x0, "Engine", "Engine")

    FLOAT GetTotalMassBelowBone(FName inBoneName, class UPhysicsAsset* inAsset, class USkeletalMesh* inSkelMesh); // 8245c4e8
    void Serialize(FArchive& ar) override;
    void InitInstance(class USkeletalMeshComponent* component, class UPhysicsAsset* asset, UBOOL bFixed, class FRBPhysScene* scene); // 8245bf28
    UBOOL TermInstance(class FRBPhysScene* scene); // 8245c3d8
    void SetNamedRBBoneSprings(UBOOL bEnable, const TArray<FName>& boneNames, FLOAT inBoneLinearSpring, FLOAT inBoneAngularSpring, class USkeletalMeshComponent* component); // 8245c5c0
    class AActor* Owner;
    INT RootBodyIndex;
    TArray<class URB_BodyInstance*> Bodies{NoInit};
    TArray<class URB_ConstraintInstance*> Constraints{NoInit};
    TMap<FRigidBodyIndexPair, UBOOL> CollisionDisableTable{};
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
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231d620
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

    void eventPlayerInput(FLOAT deltaTime);
    void ResetInput() override; // 0xe8, 82384e78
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

    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c3628
    class UPlayerDataProvider* PlayerData;
};

class UPlayerOwnerDataStore : public UUIDataStore_GameState
{
    DECLARE_CLASS(UPlayerOwnerDataStore, UUIDataStore_GameState, UObject, 0x8, "Engine", "Engine")

    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c0f90
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822c1040
    FPlayerDataProviderTypes ProviderTypes;
    class UPlayerOwnerDataProvider* PlayerData;
    class UCurrentWeaponDataProvider* CurrentWeapon;
    TArray<class UWeaponDataProvider*> WeaponList{NoInit};
    TArray<class UPowerupDataProvider*> PowerupList{NoInit};
};

class APlayerReplicationInfo : public AReplicationInfo
{
    DECLARE_CLASS(APlayerReplicationInfo, AReplicationInfo, UObject, 0x800, "Engine", "Engine")

    void UpdatePing(FLOAT timeStamp); // 8239c220
    void eventSetPlayerName(const FString& S);
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231be68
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

    virtual void OnRegister(class ULocalPlayer* playerOwner); // 0xf4, 821b7f48
    virtual void OnUnregister(); // 0xf8, 822bc600
};

class APlayerStart : public ANavigationPoint
{
    DECLARE_CLASS(APlayerStart, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823a52a8
    BITFIELD bEnabled : 1;
    BITFIELD bPrimaryStart : 1;
};

class UPointLightComponent : public ULightComponent
{
    DECLARE_CLASS(UPointLightComponent, ULightComponent, UObject, 0x0, "Engine", "Engine")

    struct FLightSceneInfo* CreateSceneInfo() const override; // 0x100, 825312e8
    INT GetLightType() const override { return 2; } // 0x114
    void PostEditChange(UProperty* property) override; // 82531990
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 82531670
    void Attach() override; // 825316b8
    void UpdateTransform() override; // 82531730
    UBOOL AffectsBounds(const FBoxSphereBounds& bounds) const override; // 82531348
    FBox GetBoundingBox() const override; // 825317d0
    FPlane GetPosition() const override; // 825317a8
    FLinearColor GetDirectIntensity(const FVector& point) const override; // 82531860
    virtual void SetTranslation(FVector newTranslation); // 0x134, 82531930
    virtual void SetTransformedToWorld(); // 0x138, 825313a0
    void UpdatePreviewLightRadius();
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

    void UpdateIcon() override; // 8252a2e8
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 823234e0
};

class APointLightMovable : public APointLight
{
    DECLARE_CLASS(APointLightMovable, APointLight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a408
};

class APointLightToggleable : public APointLight
{
    DECLARE_CLASS(APointLightToggleable, APointLight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a528
    void SetStaticLighting() override; // 8252a9a8, one function for the three
};

class APolyMarker : public AKeypoint
{
    DECLARE_CLASS(APolyMarker, AKeypoint, UObject, 0x0, "Engine", "Engine")

};

class APortalMarker : public ANavigationPoint
{
    DECLARE_CLASS(APortalMarker, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823af608
    UBOOL CanTeleport(AActor* actor) override; // 0x288, 823af690
    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823af4c8
    class APortalTeleporter* MyPortal;

    void execCanTeleport(FFrame& Stack, RESULT_DECL);
};

class ASceneCaptureActor : public AActor
{
    DECLARE_CLASS(ASceneCaptureActor, AActor, UObject, 0x1, "Engine", "Engine")

    void PostLoad() override; // 8250bcc8
    virtual void SyncComponents() {} // 0x288
    void PostEditChange(UProperty* property) override; // 8250bc78
    void CheckForErrors() override; // 8250bd08
    class USceneCaptureComponent* SceneCapture;
};

class USceneCaptureComponent : public UActorComponent
{
    DECLARE_CLASS(USceneCaptureComponent, UActorComponent, UObject, 0x1, "Engine", "Engine")

    void Attach() override; // 8250a960
    void Detach() override; // 8250a9c0
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 8250aae0
    void Tick(FLOAT deltaTime) override; // 8250aa30
    virtual class FSceneCaptureProbe* CreateSceneCaptureProbe() { return nullptr; } // 0x100, 82790788
    virtual QWORD GetSceneShowFlags() const; // 0x104, 8250ab48
    void UpdateSceneCapture(); // takes the capture out of the scene and puts it back
    USceneCaptureComponent() { bEnablePostProcess = 1; } // 8250da40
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

    void PostLoad() override; // 8250c070
    void Spawned() override; // 8250c0d8
    void FinishDestroy() override; // 8250c128
    void SyncComponents() override {} // 8250c1d8, only looks at the class of its component
    virtual void Init(); // 0x28c, 8250bf88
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

    void SyncComponents() override {} // 8250c230, only looks at the class of its component
};

class APortalTeleporter : public ASceneCapturePortalActor
{
    DECLARE_CLASS(APortalTeleporter, ASceneCapturePortalActor, UObject, 0x1, "Engine", "Engine")

    class APortalTeleporter* GetAPortalTeleporter() override { return this; } // 0x258, 82482408
    UBOOL TransformActor(AActor* actor); // 8250c6c0
    UBOOL AddMyMarker(AActor* scout) override; // 0x200, 823af1f8
    void PostLoad() override; // 8250c2b0
    void Spawned() override; // 8250c238
    void PostEditChange(UProperty* property) override; // 8250c310
    void CheckForErrors() override; // 823b3480
    void TickSpecial(FLOAT deltaSeconds) override; // 8250ce80
    class UTextureRenderTarget2D* CreatePortalTexture(); // 8250c598
    UBOOL CanTeleport(AActor* actor); // 8250d0b0
    FVector TransformVectorDir(FVector v); // 8250cbc0
    FVector TransformHitLocation(FVector hitLocation); // 8250cd00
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

    void PostLoad() override; // 824f43f8
    FString GetDesc() override; // 0x7c, 824f42d8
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
    void PreSave() override; // 0x14, 824f3990
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 0xa0, 824f3c90
    void SavePrefabDifferences(); // 824f3e28
    class UPrefab* TemplatePrefab;
    INT TemplateVersion;
    TMap<class UObject*, class UObject*> ArchetypeToInstanceMap{};
    class USequence* SequenceInstance;
    INT PI_PackageVersion;
    INT PI_LicenseePackageVersion;
    TArray<BYTE> PI_Bytes{NoInit};
    TArray<class UObject*> PI_CompleteObjects{NoInit};
    TArray<class UObject*> PI_ReferencedObjects{NoInit};
    TArray<FString> PI_SavedNames{NoInit};
    TMap<class UObject*, INT> PI_ObjectMap{};
};

class AProjectile : public AActor
{
    DECLARE_CLASS(AProjectile, AActor, UObject, 0x1, "Engine", "Engine")

    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 82322728
    AProjectile* GetAProjectile() override { return this; } // 0x250
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 823cafc8
    UBOOL ShrinkCollision(AActor* hitActor, const FVector& startLocation) override; // 0x1b0, 823c3260
    void GrowCollision() override; // 0x1b4, 823c34e0
    void processHitWall(FVector hitNormal, AActor* hitActor) override; // 0x190, 823c29c0
    void BoundProjectileVelocity() override; // 0x18c, 823c7728
    UBOOL IsNetRelevantFor(class APlayerController* realViewer, AActor* viewer, const FVector& srcLocation) override; // 0x160, 823cc0e0
    FLOAT GetNetPriority(const FVector& viewPos, const FVector& viewDir, class APlayerController* viewer, class UActorChannel* channel, FLOAT time, UBOOL bLowBandwidth) override; // 0x108, 823959f0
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

    INT CostFor(APawn* p) override; // 0xc8, 823b3df0
    UBOOL IsProscribed() override { return 1; } // 0xd8, 823e2388
    FPlane PathColor() override; // 0xdc, 82326a58

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class URB_BodyInstance : public UObject
{
    DECLARE_CLASS(URB_BodyInstance, UObject, UObject, 0x0, "Engine", "Engine")

    void SetFixed(UBOOL bNewFixed); // 8245ab88
    void SetBlockRigidBody(UBOOL bNewBlockRigidBody); // 8245ad78
    void SetBoneSpringTarget(FMatrix& inBoneTarget); // 8245b988
    void SetBoneSpringParams(FLOAT inLinearSpring, FLOAT inLinearDamping, FLOAT inAngularSpring, FLOAT inAngularDamping); // 8245b6b0
    void EnableBoneSpring(UBOOL bInEnableLinear, UBOOL bInEnableAngular, FMatrix& inBoneTarget); // 8245b128
    void SetOnlyCollideWithPawns(UBOOL bNewOnlyPawns); // 8245aca8
    class NxActor* GetNxActor() const; // 8245b068, the one of the software scene when there are two
    FVector GetUnrealWorldVelocity(); // 8245aee0
    FMatrix GetUnrealWorldTM(); // 8245add8
    FVector GetUnrealWorldAngularVelocity(); // 8245afb0
    void InitBody(class URB_BodySetup* setup, const FMatrix& transform, const FVector& scale3D, UBOOL bInFixed, class UPrimitiveComponent* component, class FRBPhysScene* scene); // 82459860
    UBOOL TermBody(class FRBPhysScene* scene); // 8245a988
    void FinishDestroy() override; // 8245ab40
    class UPrimitiveComponent* OwnerComponent;
    INT BodyIndex;
    FVector Velocity;
    FVector PreviousVelocity;
    INT SceneIndex;
    class NxActor* BodyData[2];
    class NxJoint* BoneSpring;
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
    void PostLoad() override; // 82459648
    void ClearShapeCache(); // 82459018
    void PreCachePhysicsData(); // 82459340
    void BeginDestroy() override; // 82459548
    void FinishDestroy() override; // 82459580
    void PreSave() override; // 824595c8
    void PostEditChange(UProperty* property) override; // 82459768
    FName BoneName{NoInit};
    BITFIELD bFixed : 1;
    BITFIELD bNoCollision : 1;
    BITFIELD bBlockZeroExtent : 1;
    BITFIELD bBlockNonZeroExtent : 1;
    BITFIELD bEnableContinuousCollisionDetection : 1;
    BITFIELD bAlwaysFullAnimWeight : 1;
    class UPhysicalMaterial* PhysMaterial;
    FLOAT MassScale;
    TArray<struct NxActorDesc*> CollisionGeom{NoInit};
    TArray<FVector> CollisionGeomScale3D{NoInit};
    TArray<FVector> PreCachedPhysScale{NoInit};
    TArray<FKCachedConvexData> PreCachedPhysData{NoInit};
    INT PreCachedPhysDataVersion;
};

class URB_ConstraintDrawComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(URB_ConstraintDrawComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    void Render(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi) override; // 0x170, 825a11f0
    class UMaterialInstance* LimitMaterial;
};

class URB_ConstraintInstance : public UObject
{
    DECLARE_CLASS(URB_ConstraintInstance, UObject, UObject, 0x0, "Engine", "Engine")

    void SetAngularDOFLimitScale(FLOAT inSwing1LimitScale, FLOAT inSwing2LimitScale, FLOAT inTwistLimitScale, class USkeletalMeshComponent* skelMeshComp); // 824618c8
    void SetAngularDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit); // 824615a8
    void SetAngularVelocityTarget(FVector inVelTarget); // 82461498
    void SetAngularPositionTarget(FQuat inPosTarget); // 824613d8
    void SetLinearDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit); // 824610b8
    void SetLinearVelocityTarget(FVector inVelTarget); // 82460ff8
    void SetLinearPositionTarget(FVector inPosTarget); // 82460f38
    void SetAngularVelocityDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive); // 82460c38
    void SetAngularPositionDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive); // 82460938
    void SetLinearVelocityDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive); // 82460620
    void SetLinearPositionDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive); // 82460308
    FVector GetConstraintLocation(); // 82460278
    void InitConstraint(class UPrimitiveComponent* component1, class UPrimitiveComponent* component2, class URB_ConstraintSetup* setup, FLOAT scale, class AActor* inOwner, class UPrimitiveComponent* inComponent); // 8245f3a0
    UBOOL TermConstraint(class FRBPhysScene* scene, UBOOL bFireBrokenEvent); // 82460010
    void FinishDestroy() override; // 82460170
    void FireBrokenEvent(); // the end of 82480708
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
    class NxJoint* ConstraintData;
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

    void physRigidBody(FLOAT deltaTime) override {} // 0x1bc, 82482408
    void CheckForErrors() override; // 0x21c, 8245e840
    void SetDisableCollision(UBOOL newDisableCollision); // 8245ece8
    void InitRBPhys() override; // 0x1c0, 8245ec00
    void TermRBPhys(class FRBPhysScene* scene) override; // 0x1c4, 8245ecd8
    void PostEditMove(UBOOL bFinished) override; // 8245e7f0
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

    void PostEditChange(UProperty* property) override; // 8245ee08
    FMatrix GetRefFrameMatrix(INT bodyIndex) const; // 8245eeb8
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

    virtual FQuat GetOrientation(); // 0x114, 8241a600
    virtual void SetOrientation(FQuat newOrientation); // 0x110, 8241a508
    virtual void SetSmoothLocation(FVector newLocation, FLOAT moveTime); // 0x10c, 8241a378
    virtual void SetLocation(FVector newLocation); // 0x108, 8241a2e8
    virtual void ReleaseComponent(); // 0x104, 8241a240
    virtual void GrabComponent(class UPrimitiveComponent* component, FName inBoneName, FVector grabLocation, UBOOL bConstrainRotation); // 0x100, 82419b18
    void Attach() override; // 0xd0, 824199b0
    void Detach() override; // 0xd8, 82419a08
    void TermComponentRBPhys(class FRBPhysScene* scene) override; // 0xf8, 82419ae0
    void Tick(FLOAT deltaTime) override; // 0xe0, 8241a410
    class UPrimitiveComponent* GrabbedComponent;
    FName GrabbedBoneName{NoInit};
    INT SceneIndex;
    BITFIELD bInHardware : 1;
    BITFIELD bRotationConstrained : 1;
    class NxJoint* HandleData;
    class NxActor* KinActorData;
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

    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 823bd160
    void PostEditChange(UProperty* property) override; // 0x44, 823bd140
    void FireLineImpulse(); // 823bd1f8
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

    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 823bd5e0
    void PostEditChange(UProperty* property) override; // 0x44, 823bd678
    void TickSpecial(FLOAT deltaSeconds) override; // 0x158, 823bd6c8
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

    virtual void FireImpulse(FVector origin); // 0x1a4, 824198b8
    void Attach() override; // 0xd0, 82419878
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

    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 823bd538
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

    virtual void Clear(); // 0x104, 8241aa88
    virtual void SetComponents(class UPrimitiveComponent* inComponent1, FName inBoneName1, FVector position1, class UPrimitiveComponent* inComponent2, FName inBoneName2, FVector position2); // 0x100, 8241a6b0
    void Tick(FLOAT deltaTime) override; // 0xe0, 8241ab60
    void TermComponentRBPhys(class FRBPhysScene* scene) override; // 0xf8, 8241ac88
    class UPrimitiveComponent* Component1;
    FName BoneName1{NoInit};
    class UPrimitiveComponent* Component2;
    FName BoneName2{NoInit};
    INT SceneIndex;
    BITFIELD bInHardware : 1;
    BITFIELD bEnableForceMassRatio : 1;
    class NxSpringAndDamperEffector* SpringData;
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

    UBOOL Tick(FLOAT deltaSeconds, INT tickType) override; // 0x10c, 823bcf50
    BITFIELD bThrustEnabled : 1;
    FLOAT ThrustStrength;
};

class URouteRenderingComponent : public UPrimitiveComponent
{
    DECLARE_CLASS(URouteRenderingComponent, UPrimitiveComponent, UObject, 0x0, "Engine", "Engine")

    struct FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 824ccc60
    void UpdateBounds() override; // 0x118, 824cca70
};

class ARoute : public AInfo
{
    DECLARE_CLASS(ARoute, AInfo, UObject, 0x0, "Engine", "Engine")

    void CheckForErrors() override; // 0x21c, 823afa00
    void GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel) override; // 0x284, 823af958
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

    void Attach() override; // 8250abb8
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 8250ac30
    void UpdateProjMatrix(); // 8250adf8
    class FSceneCaptureProbe* CreateSceneCaptureProbe() override; // 8250aee8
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

    void SyncComponents() override; // 8250bdf0
    class UDrawFrustumComponent* DrawFrustum;
};

class USceneCaptureCubeMapComponent : public USceneCaptureComponent
{
    DECLARE_CLASS(USceneCaptureCubeMapComponent, USceneCaptureComponent, UObject, 0x0, "Engine", "Engine")

    void Attach() override; // 8250b2b0
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 8250b2f8
    class FSceneCaptureProbe* CreateSceneCaptureProbe() override; // 8250b350
    class UTextureRenderTargetCube* TextureTarget;
    FLOAT NearPlane;
    FLOAT FarPlane;
    FVector WorldLocation;
};

class ASceneCaptureCubeMapActor : public ASceneCaptureActor
{
    DECLARE_CLASS(ASceneCaptureCubeMapActor, ASceneCaptureActor, UObject, 0x0, "Engine", "Engine")

    void SyncComponents() override {} // 8250bf30, only looks at the class of its component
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

    void InitializeDataStore() override; // 0xf8, 822bf5e0
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822bf670
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 0xd4, 822bf6a0
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bf6d0
    class UUIDataProvider* GetDefaultDataProvider() override; // 0xe8, 822bf790
    class UUIScene* OwnerScene;
    class UUIDynamicFieldProvider* SceneDataProvider;
};

class AScout : public APawn
{
    DECLARE_CLASS(AScout, APawn, UObject, 0x4, "Engine", "Game")

    void SetMaxLandingVelocity(FLOAT velocity) override; // 0x300, 821c1948
    void PostBeginPlay() override; // 0x17c, 823b0e70
    virtual void InitForPathing(ANavigationPoint* start, ANavigationPoint* end); // 0x340, 821c1668
    virtual FVector GetSize(FName desc); // 0x344, 821c16a0
    virtual void SetPathColor(UReachSpec* spec); // 0x348, 821c1730
    virtual void SetPrototype() {} // 0x350, 82482408
    virtual UClass* GetDefaultReachSpecClass() { return DefaultReachSpecClass; } // 0x354, 821c1960
    FVector GetMaxSize(); // 823b0ed0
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

    void ResolveFacePosition(BYTE face) override; // 822d9500
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822d9cf8
    class UUIComp_AutoAlignment* AutoAlignment;
};

class UUIPanel : public UUIContainer
{
    DECLARE_CLASS(UUIPanel, UUIContainer, UObject, 0x0, "Engine", "Engine")

    virtual void SetBackgroundImage(class USurface* newImage); // 0x1dc
    virtual class UUIStyle_Image* GetBackgroundStyle(); // 0x1e0
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822d9590
    void Render_Widget(FCanvas* canvas) override; // 822d9670
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d9748
    class UUITexture* PanelBackground;
    FTextureCoordinates Coordinates;

    void execSetBackgroundImage(FFrame& Stack, RESULT_DECL);
};

class UUIComp_DrawString : public UUIComponent
{
    DECLARE_CLASS(UUIComp_DrawString, UUIComponent, UUIObject, 0x0, "Engine", "Engine")

    void RefreshValue(); // 822fe8f8
    virtual FString GetValue(UBOOL bReturnProcessedText); // 0xd0, 822fe760
    virtual void SetValue(const FString& newText); // 0xcc, 822fe808
    virtual void SetSubscriberOwner(const FScriptInterface& newOwner); // 0xd4
    virtual UBOOL GetFormattingParameters(BYTE face, FRenderParameters& parameters); // 0xd8
    virtual void ReapplyFormatting(); // 0xdc
    virtual void GetResolvedDataStores(TArray<class UUIDataStore*>& dataStores); // 0xe0
    virtual void ApplyFormatting(FRenderParameters& parameters, UBOOL ignoreMarkup); // 0xe4
    virtual void InternalRender_String(FCanvas* canvas, FRenderParameters& parameters); // 0xe8
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face); // 822fc668
    void ResolveFacePosition(BYTE face); // 822fc9e0
    void SetStringStyle(class UUIStyle_Combo* style); // 822fdfa0
    void Render_String(FCanvas* canvas); // 822fe018
    void NotifyDataStoresChanged(TArray<class UUIDataStore*> detached, TArray<class UUIDataStore*> attached); // 822fe4d8
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822fe9e8
    void PostEditChange(class UProperty* property) override; // 822feb08
    FScriptInterface SubscriberOwner{};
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

    INT SetCaretPosition(INT position); // 822fef58
    void ResolveCaretStyle(class UUIState* state); // 822ff518
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 0xa0, 822fecb0
    void Serialize(FArchive& ar) override; // 822fecd0
    void FinishDestroy() override; // 822fed28
    void SetSubscriberOwner(const FScriptInterface& newOwner) override; // 0xd4, 822fed90
    void ReapplyFormatting() override; // 0xdc, 822fedc8
    void ApplyFormatting(FRenderParameters& parameters, UBOOL ignoreMarkup) override; // 0xe4, 822fee08
    void InternalRender_String(class FCanvas* canvas, FRenderParameters& parameters) override; // 0xe8, 822fee70
    FString GetValue(UBOOL bReturnProcessedText) override; // 0xd0, 822fef10
    void SetValue(const FString& newText) override; // 0xcc, 822fefe0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822ff790
    void CalculateFirstVisibleCharacter(); // 822ff050
    FLOAT GetHiddenTextWidth(FRenderParameters parameters) const; // 822ff1c8
    FLOAT GetTextWidthBeforeCaret(FRenderParameters parameters) const; // 822ff2a8
    void CreateCaretNode(); // 822ff3c0
    UBOOL GetCaretMarkup(FString& markup); // 822ff620
    FString UserText{NoInit};
    FUIStringCaretParameters StringCaret{NoInit};
    struct FUIStringNode* CaretNode;
    INT FirstCharacterPosition;
    BITFIELD bRecalculateFirstCharacter : 1;
    FLOAT CaretOffset;
};

class UUIDataStoreSubscriber : public UInterface
{
    DECLARE_CLASS(UUIDataStoreSubscriber, UInterface, UObject, 0x4001, "Engine", "Engine")

};

template <> inline constexpr size_t SuperAlignment<UUIObject, UUIEditBox> = alignof(void*);
class UUIEditBox : public UUIObject, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUIEditBox, UUIObject, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    UBOOL DeleteCharacter(INT playerIndex); // 822d7c50
    void SetValue(const FString& newText, INT playerIndex); // 822d8dc8
    virtual void NotifySubmitText(INT playerIndex); // 0x1e0, 822d8770
    virtual void SetBackgroundImage(class USurface* newImage); // 0x1e4, 822d8d08
    virtual class UUIStyle_Combo* GetTextStyle(); // 0x1e8, 822d8a50
    virtual class UUIStyle_Image* GetBackgroundStyle(); // 0x1ec, 822d8ad8
    virtual UBOOL ProcessControlKey(const FInputEventParameters& event); // 0x1f4, 822d7dd0
    virtual UBOOL IsValidCharacter(TCHAR character) const; // 0x1f8, 822d83b8
    virtual INT FindPreviousWord(INT position); // 0x1fc, 822d84b0
    virtual INT FindNextWord(INT position); // 0x200, 822d8570
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822d7498
    void PostEditChange(class UProperty* property) override; // 822d7770
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822d78a8
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 822d7988
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 822d79e8
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) override; // 822d7a98
    void ResolveFacePosition(BYTE face) override; // 822d7ab0
    void Render_Widget(FCanvas* canvas) override; // 822e0ed0
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d7b08
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822d7d58
    UBOOL ProcessInputChar(INT playerIndex, TCHAR character) override; // 822d80d8
    void RefreshFormatting() override; // 822d8688
    void RefreshPosition() override;
    void NotifyValueChanged(INT playerIndex) override; // 822d86b0
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 822d8e80
    FString GetDataStoreBinding(INT bindingIndex) const override; // 822d8ef0
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822d8f28
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822d8f70
    void ClearBoundDataStores() override; // 822d8fe0
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822d9130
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

template <> inline constexpr size_t SuperAlignment<UUIObject, UUIImage> = alignof(void*);
class UUIImage : public UUIObject, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUIImage, UUIObject, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    virtual void SetImage(class USurface* newImage); // 0x1e0, 822d54b8
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822d5070
    void Render_Widget(FCanvas* canvas) override; // 822d5150
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d5228
    void RefreshPosition() override; // 822d5340
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 822d55b0
    FString GetDataStoreBinding(INT bindingIndex) const override; // 822d6f90
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822d5620
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822d7178
    void ClearBoundDataStores() override; // 822d56d8
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822d5828
    void PostEditChange(class UProperty* property) override; // 822d58b0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822d59d0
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

    void Activated() override; // 0x10c, 8234ea30
    virtual void PreActorHandle(class AActor* actor) {} // 0x128, 82482408
    void CallHandlers();
    FName HandlerName{NoInit};
    BITFIELD bCallHandler : 1;
    TArray<class UObject*> Targets{NoInit};
};

class USeqAct_ActivateRemoteEvent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ActivateRemoteEvent, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82357d78
    class AActor* Instigator;
    FName EventName{NoInit};
};

class USeqAct_Latent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Latent, USequenceAction, UObject, 0x1, "Engine", "Engine")

    virtual void AbortFor(class AActor* latentActor); // 0x12c, 8234ecf0
    void PreActorHandle(class AActor* actor) override; // 0x128, 8234ec90
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 8234ed60
    void DeActivated() override; // 0x110, 8234ee88
    void Activated() override; // 0x10c, 82351d30
    TArray<class AActor*> LatentActors{NoInit};
    BITFIELD bAborted : 1;

    void execAbortFor(FFrame& Stack, RESULT_DECL);
};

class USeqAct_ActorFactory : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_ActorFactory, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82351e08
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82351e50
    void DeActivated() override; // 0x110, 823521c0
    virtual void OnSpawned(class AActor* actor); // 0x130, 823520e0
    void CheckToggle(); // 82342888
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

    void UpdateDynamicLinks() override; // 0x11c, 823521d0
    void OnSpawned(class AActor* actor) override; // 0x130, 82352748
};

class USeqAct_AIMoveToActor : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_AIMoveToActor, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Activated() override {} // 0x10c, 82482408
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82354e10
    BITFIELD bInterruptable : 1;
};

class USeqAct_ApplySoundNode : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ApplySoundNode, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823547c8
    class USoundCue* PlaySound;
    class USoundNode* ApplyNode;
};

class USeqAct_AttachToEvent : public USequenceAction
{
    DECLARE_CLASS(USeqAct_AttachToEvent, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82354a80
};

class USeqAct_CameraLookAt : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CameraLookAt, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82357ff0
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82358018
    void DeActivated() override; // 0x110, 82358058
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

    void Activated() override; // 0x10c, 82356c20
};

class USeqAct_CrossFadeMusicTracks : public USequenceAction
{
    DECLARE_CLASS(USeqAct_CrossFadeMusicTracks, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void StopAllMusicManagerSounds(); // 824ce010
    void UpdateObject() override; // 0xec, 824cd800
    void Activated() override; // 0x10c, 824cd8b8
    void CrossFadeTrack(const FMusicTrackStruct& trackToPlay); // 824cd4c0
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

    void DeActivated() override {} // 0x110, 82482408
    void Activated() override; // 0x10c, 82353b10
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82353b38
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

    void DeActivated() override {} // 0x110, 82482408
    void PostEditChange(UProperty* property) override; // 0x44, 82342ac0
    void Activated() override; // 0x10c, 82342ca8
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82342d98
    INT LinkCount;
    INT CurrentIdx;
    FLOAT SwitchDelay;
    FLOAT NextLinkTime;
};

class USeqAct_FinishSequence : public USequenceAction
{
    DECLARE_CLASS(USeqAct_FinishSequence, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82352980
    void PostEditChange(UProperty* property) override; // 0x44, 82352a80
    void OnCreated() override; // 0xe0, 82352ae0
    FString OutputLabel{NoInit};
};

class USeqAct_ForceGarbageCollection : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_ForceGarbageCollection, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 823581d0
    BITFIELD bWasGCTriggered : 1;
    INT FrameDelay;
    INT NumFramesToDelay;
};

class USeqAct_ForceMaterialMipsResident : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_ForceMaterialMipsResident, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82358380
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82358500
    FLOAT ForceDuration;
    TArray<class UMaterialInstance*> ForceMaterials{NoInit};
    FLOAT RemainingTime;
    TArray<class UTexture2D*> ModifiedTextures{NoInit};
};

class USeqAct_Gate : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Gate, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82342378
    BITFIELD bOpen : 1;
};

class USeqAct_GetDistance : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetDistance, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823552b8
    FLOAT Distance;
};

class USeqAct_GetProperty : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetProperty, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82355860
    FName PropertyName{NoInit};
};

class USeqAct_GetVelocity : public USequenceAction
{
    DECLARE_CLASS(USeqAct_GetVelocity, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823555a8
    FLOAT Velocity;
};

class USeqAct_Interp : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_Interp, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    UInterpGroupInst* FindGroupInst(AActor* actor); // 82407440
    void InitInterp(); // 82406bb8
    void Play(); // 82406878
    void UpdateInterp(FLOAT newPosition, UBOOL bPreview, UBOOL bJump); // 824071f8
    void TermInterp(); // 82406ff0
    class UInterpData* FindInterpDataFromVariable(); // 824054c0
    void NotifyLatentActors(); // 82406448
    void ResetMovementInitialTransforms(); // 82407368
    UInterpGroupInst* FindFirstGroupInstByName(FName groupName); // 824074c0
    void FindMovedActors(TArray<AActor*>& actors); // 82407538
    virtual void StepInterp(FLOAT deltaTime, UBOOL bPreview); // 0x130, 82406928
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82406538
    void DeActivated() override; // 0x110, 824066a0
    void CleanUp() override; // 0xfc, 82405068
    void OnCreated() override; // 0xe0, 824053d8
    void UpdateObject() override; // 0xec, 824052d0
    void Activated() override; // 0x10c, 82406148
    void UpdateConnectorsFromData(); // 82405720
    void AddPlayerToDirectorTracks(class APlayerController* PC); // 824070b0
    void SetPosition(FLOAT newPosition, UBOOL bJump); // 82407610
    void Serialize(FArchive& ar) override;
    TMap<class AActor*, FSavedTransform> SavedActorTransforms{};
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

    void Activated() override {}   // 0x10c, 82482408, the console fires no output
    void DeActivated() override {} // 0x110, 82482408
    FLightingChannelContainer LightingChannels;
    BITFIELD bAllChannelsMustMatch : 1;
    BITFIELD bAffectedByLight : 1;
};

class USeqAct_IsInObjectList : public USequenceAction
{
    DECLARE_CLASS(USeqAct_IsInObjectList, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823512d8
    void DeActivated() override; // 0x110, 82351638
    UBOOL TestForAllObjects(); // 82351338
    UBOOL TestForAnyObject(); // 823514b8
    BITFIELD bCheckForAllObjects : 1;
    BITFIELD bObjectFound : 1;
};

class USeqAct_LevelStreamingBase : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_LevelStreamingBase, USeqAct_Latent, UObject, 0x1, "Engine", "Engine")

    void ActivateLevel(class ULevelStreamingKismet* level); // 823561b0
    UBOOL UpdateLevel(class ULevelStreamingKismet* level); // 823562a8
    BITFIELD bMakeVisibleAfterLoad : 1;
    BITFIELD bShouldBlockOnLoad : 1;
};

class USeqAct_LevelStreaming : public USeqAct_LevelStreamingBase
{
    DECLARE_CLASS(USeqAct_LevelStreaming, USeqAct_LevelStreamingBase, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82356328
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82356368
    class ULevelStreamingKismet* Level;
    FName LevelName{NoInit};
};

class USeqAct_LevelVisibility : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_LevelVisibility, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82356448
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82356528
    class ULevelStreamingKismet* Level;
    FName LevelName{NoInit};
};

class USeqAct_Log : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Log, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82352c48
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

    void Activated() override; // 0x10c, 82350fd8
    void DeActivated() override; // 0x110, 82351288
    void ModifyList(INT operation); // 82351088
    INT ListEntriesCount;
};

class USeqAct_MoveToActor : public USequenceAction
{
    DECLARE_CLASS(USeqAct_MoveToActor, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override; // 82354ed0
    BITFIELD bInterruptable : 1;
};

class USeqAct_MultiLevelStreaming : public USeqAct_LevelStreamingBase
{
    DECLARE_CLASS(USeqAct_MultiLevelStreaming, USeqAct_LevelStreamingBase, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82356370
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 823563d0
    TArray<FLevelStreamingNameCombo> Levels{NoInit};
};

class USeqAct_Nuke : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Nuke, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82357730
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

    void Activated() override; // 0x10c, 82354178
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82354588
    void DeActivated() override; // 0x110, 82354778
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

    void Activated() override; // 0x10c, 82351d88
    class APawn* PawnToPossess;
    BITFIELD bKillOldPawn : 1;
    BITFIELD bTryToLeaveVehicle : 1;
};

class USeqAct_PrepareMapChange : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_PrepareMapChange, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82356938
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82356b18
    void DeActivated() override; // 0x110, 82356ba0
    FName MainLevelName{NoInit};
    TArray<FName> InitiallyLoadedSecondaryLevelNames{NoInit};
    BITFIELD bIsHighPriority : 1;
};

class USeqAct_Switch : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Switch, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void DeActivated() override {} // 0x110, 82482408
    void PostEditChange(UProperty* property) override; // 0x44, 82345610
    void Activated() override; // 0x10c, 823457f8
    void UpdateObject() override; // 0xec, 823458e8
    INT LinkCount;
    INT IncrementAmount;
    BITFIELD bLooping : 1;
    BITFIELD bAutoDisableLinks : 1;
    TArray<INT> Indices{NoInit};
};

class USeqAct_RandomSwitch : public USeqAct_Switch
{
    DECLARE_CLASS(USeqAct_RandomSwitch, USeqAct_Switch, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82345a40
};

class USeqAct_RangeSwitch : public USequenceAction
{
    DECLARE_CLASS(USeqAct_RangeSwitch, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void DeActivated() override {} // 0x110, 82482408
    void PostEditChange(UProperty* property) override; // 0x44, 82343950
    void Activated() override; // 0x10c, 82343b98
    TArray<FSwitchRange> Ranges{NoInit};
};

class USeqAct_SetBlockRigidBody : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetBlockRigidBody, USequenceAction, UObject, 0x0, "Engine", "Engine")

};

class USeqAct_SetBool : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetBool, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823548c8
    BITFIELD DefaultValue : 1;
};

class USeqAct_SetCameraTarget : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetCameraTarget, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82351c60
    class AActor* CameraTarget;
};

class USeqAct_SetDOFParams : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_SetDOFParams, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    UBOOL UpdateOp(FLOAT deltaTime) override { return 0; } // 0x108, 82790788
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

    void Activated() override { Target = Value; } // 0x10c, 823452f8
    FLOAT Target;
    FLOAT Value;
};

class USeqAct_SetInt : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetInt, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    void Activated() override { Target = Value; } // 0x10c, 82345388
    INT Target;
    INT Value;
};

class USeqAct_SetMaterial : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMaterial, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void PostEditChange(UProperty* property) override; // 0x44, 82357ee8
    class UMaterialInstance* NewMaterial;
    INT MaterialIndex;
};

class USeqAct_SetMatInstScalarParam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMatInstScalarParam, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82357f80
    class UMaterialInstanceConstant* MatInst;
    FName ParamName{NoInit};
    FLOAT ScalarValue;
};

class USeqAct_SetMatInstTexParam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMatInstTexParam, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82357fa0
    class UMaterialInstanceConstant* MatInst;
    class UTexture* NewTexture;
    FName ParamName{NoInit};
};

class USeqAct_SetMatInstVectorParam : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMatInstVectorParam, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82357fc8
    class UMaterialInstanceConstant* MatInst;
    FName ParamName{NoInit};
    FLinearColor VectorValue;
};

class USeqAct_SetMotionBlurParams : public USeqAct_Latent
{
    DECLARE_CLASS(USeqAct_SetMotionBlurParams, USeqAct_Latent, UObject, 0x0, "Engine", "Engine")

    void Activated() override {} // 0x10c, 82482408
    UBOOL UpdateOp(FLOAT deltaTime) override { return 0; } // 0x108, 82790788
    FLOAT MotionBlurAmount;
    FLOAT InterpolateSeconds;
    FLOAT InterpolateElapsed;
    FLOAT OldMotionBlurAmount;
};

class USeqAct_SetMusicTrack : public USequenceAction
{
    DECLARE_CLASS(USeqAct_SetMusicTrack, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 824cdde0
    FName TrackBankName{NoInit};
};

class USeqAct_SetObject : public USeqAct_SetSequenceVariable
{
    DECLARE_CLASS(USeqAct_SetObject, USeqAct_SetSequenceVariable, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82354a30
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

    void Activated() override { Target = Value; } // 0x10c, 82345530
    FString Target{NoInit};
    FString Value{NoInit};
};

class USeqAct_Timer : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Timer, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82345c98
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82345cd0
    FLOAT ActivationTime;
    FLOAT Time;
};

class USeqAct_Toggle : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Toggle, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8234eee0
};

class USeqAct_ToggleDynamicChannel : public USequenceAction
{
    DECLARE_CLASS(USeqAct_ToggleDynamicChannel, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8234f0d0
};

class USeqAct_Trace : public USequenceAction
{
    DECLARE_CLASS(USeqAct_Trace, USequenceAction, UObject, 0x0, "Engine", "Engine")

    void DeActivated() override {} // 0x110, 82482408
    void Activated() override; // 0x10c, 82357890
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

    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82356560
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

    void Activated() override; // 0x10c, 82353c18
};

class USeqCond_CompareFloat : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareFloat, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823460f0
    FLOAT ValueA;
    FLOAT ValueB;
};

class USeqCond_CompareInt : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareInt, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82346228
    INT ValueA;
    INT ValueB;
};

class USeqCond_CompareObject : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_CompareObject, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82353188
};

class USeqCond_GetServerType : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_GetServerType, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82353d10
};

class USeqCond_Increment : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_Increment, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82346480
    INT IncrementAmount;
    INT ValueA;
    INT ValueB;
};

class USeqCond_IncrementFloat : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IncrementFloat, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 823465c0
    FLOAT IncrementAmount;
    FLOAT ValueA;
    FLOAT ValueB;
};

class USeqCond_IsInCombat : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsInCombat, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82353ee0
};

class USeqCond_IsLoggedIn : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsLoggedIn, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82346790
    INT NumNeededLoggedIn;
};

class USeqCond_IsSameTeam : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_IsSameTeam, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82353d78
};

class USeqCond_SwitchClass : public USequenceCondition
{
    DECLARE_CLASS(USeqCond_SwitchClass, USequenceCondition, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82353368
    void UpdateDynamicLinks() override; // 0x11c, 82353580
    FColor GetConnectionColor(INT type, INT index, INT mouseOverConnType, INT mouseOverConnIndex) override; // 0x124, 8235e558
    TArray<FSwitchClassInfo> ClassArray{NoInit};
};

class USeqEvent_AISeeEnemy : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_AISeeEnemy, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 82346a18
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

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 82357258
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

    void OnCreated() override; // 0xe0, 82357340
    FLOAT StayOpenTime;
};

class USeqEvent_ProjectileLanded : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_ProjectileLanded, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 82356fc0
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

    void CheckRBCollisionActivate(const struct FRigidBodyCollisionInfo& originator, const struct FRigidBodyCollisionInfo& instigator, const TArray<FRigidBodyContactInfo>& contacts, FLOAT impactVelocity); // 823bcdc8
    FLOAT MinCollisionVelocity;
};

class USeqEvent_SeeDeath : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_SeeDeath, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 82356d70
};

class USeqEvent_SequenceActivated : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_SequenceActivated, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    UBOOL CheckActivateSimple(); // 823551e8
    void PostEditChange(UProperty* property) override; // 0x44, 82352a80
    void OnCreated() override; // 0xe0, 82352ae0
    FString InputLabel{NoInit};
};

class USeqEvent_Touch : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_Touch, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    virtual UBOOL CheckTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest); // 0x138
    virtual UBOOL CheckUnTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest); // 0x13c
    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 8234e5b8
    TArray<class UClass*> ClassProximityTypes{NoInit};
    BITFIELD bForceOverlapping : 1;
    BITFIELD bUseInstigator : 1;
    TArray<class AActor*> TouchedList{NoInit};

    void execCheckTouchActivate(FFrame& Stack, RESULT_DECL);
};

class USeqEvent_Used : public USequenceEvent
{
    DECLARE_CLASS(USeqEvent_Used, USequenceEvent, UObject, 0x0, "Engine", "Engine")

    UBOOL CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest = 0, const TArray<INT>* outputs = nullptr) override; // 0x128, 82352b28
    BITFIELD bAimToInteract : 1;
    FLOAT InteractDistance;
    FString InteractText{NoInit};
    class UTexture2D* InteractIcon;
};

class USequenceFrame : public USequenceObject
{
    DECLARE_CLASS(USequenceFrame, USequenceObject, UObject, 0x0, "Engine", "Engine")

    void DrawSeqObj(class FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime) override; // 0xd4, 8235d9d8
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

    INT* GetBoolRef() override { return &bValue; } // 0x104, 82345110
    FString GetValueStr() override; // 0x11c, 823441f0
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 82344248
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 8234fa48
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 8234fb70
    INT bValue;
};

class USeqVar_External : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_External, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    void OnConnect(USequenceObject* object, INT linkIndex) override; // 0xd0, 823516d8
    void PostLoad() override;
    FString GetValueStr() override; // 0x11c, 82351788
    UBOOL IsStandalone() const override { return 1; } // 0xf8, 823e2388
    class UClass* ExpectedType;
    FString VariableLabel{NoInit};
};

class USeqVar_Float : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Float, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FLOAT* GetFloatRef() override { return &FloatValue; } // 0x108, 82345110
    FString GetValueStr() override; // 0x11c, 82344440
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 82344488
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 8234fc40
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 8234fe48
    FLOAT FloatValue;
};

class USeqVar_Int : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Int, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT* GetIntRef() override { return &IntValue; } // 0x100, 82345110
    FString GetValueStr() override; // 0x11c, 82344798
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 823447d8
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 8234ffe8
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 823501d8
    INT IntValue;
};

class USeqVar_Object : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Object, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    UObject** GetObjectRef(INT index) override { return index ? nullptr : &ObjValue; } // 0x118, 821fcc28
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 823505e8
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 82350378
    void DrawExtraInfo(class FCanvas* canvas, const FVector& center) override; // 0x130, 8235d130
    void OnExport() override { ObjValue = nullptr; } // 0xcc, 821fcd00
    FString GetValueStr() override; // 0x11c, 821fcc40
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 821fcd10
    class UObject* ObjValue;
};

class USeqVar_MusicTrack : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_MusicTrack, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override {} // 0x124, 82482408
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override {} // 0x128, 82482408
    void DrawExtraInfo(class FCanvas* canvas, const FVector& center) override; // 0x130, 8235d6c0
    FMusicTrackStruct MusicTrack{NoInit};
};

class USeqVar_MusicTrackBank : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_MusicTrackBank, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override {} // 0x124, 82482408
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override {} // 0x128, 82482408
    void DrawExtraInfo(class FCanvas* canvas, const FVector& center) override; // 0x130, 8235d7c0
    TArray<FMusicTrackStruct> MusicTrackBank{NoInit};
};

class USeqVar_Named : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Named, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    void OnConnect(USequenceObject* object, INT linkIndex) override; // 0xd0, 82351838
    FString GetValueStr() override; // 0x11c, 823518d8
    UBOOL IsStandalone() const override { return 1; } // 0xf8, 823e2388
    void PostLoad() override;
    void DrawExtraInfo(class FCanvas* canvas, const FVector& center) override; // 0x130, 8235d8c0
    void PostEditChange(UProperty* property) override; // 0x44, 82351970
    void UpdateStatus(); // 82351a88
    class UClass* ExpectedType;
    FName FindVarName{NoInit};
    BITFIELD bStatusIsOk : 1;
};

class USeqVar_ObjectList : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_ObjectList, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    void OnExport() override {} // 0xcc, 82482408
    UObject** GetObjectRef(INT index) override; // 0x118, 82350d80
    void OnCreated() override; // 0xe0, 82350d48
    FString GetValueStr() override; // 0x11c, 82350db8
    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    void DrawExtraInfo(class FCanvas* canvas, const FVector& center) override; // 0x130, 8235d510
    TArray<class UObject*> ObjList{NoInit};
};

class USeqVar_ObjectVolume : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_ObjectVolume, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    UObject** GetObjectRef(INT index) override; // 0x118, 82350ac8
    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    void DrawExtraInfo(class FCanvas* canvas, const FVector& center) override; // 0x130, 8235d388
    FLOAT LastUpdateTime;
    TArray<class UObject*> ContainedObjects{NoInit};
    TArray<class UClass*> ExcludeClassList{NoInit};
    BITFIELD bCollidingOnly : 1;
};

class USeqVar_Player : public USeqVar_Object
{
    DECLARE_CLASS(USeqVar_Player, USeqVar_Object, UObject, 0x0, "Engine", "Engine")

    UObject** GetObjectRef(INT index) override; // 0x118, 823509b8
    FString GetValueStr() override; // 0x11c, 82344da8
    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    TArray<class UObject*> Players{NoInit};
    BITFIELD bAllPlayers : 1;
    INT PlayerIdx;
};

class USeqVar_RandomFloat : public USeqVar_Float
{
    DECLARE_CLASS(USeqVar_RandomFloat, USeqVar_Float, UObject, 0x0, "Engine", "Engine")

    FLOAT* GetFloatRef() override; // 0x108, 82344668
    FString GetValueStr() override; // 0x11c, 823446d0
    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    FLOAT Min;
    FLOAT Max;
};

class USeqVar_RandomInt : public USeqVar_Int
{
    DECLARE_CLASS(USeqVar_RandomInt, USeqVar_Int, UObject, 0x0, "Engine", "Engine")

    INT* GetIntRef() override; // 0x100, 823449b8
    FString GetValueStr() override; // 0x11c, 82344a28
    UBOOL SupportsProperty(UProperty* property) override { return 0; } // 0x120, 82790788
    INT Min;
    INT Max;
};

class USeqVar_String : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_String, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FString* GetStringRef() override { return &StrValue; } // 0x114, 82345110
    FString GetValueStr() override { return StrValue; } // 0x11c, 82344f00
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 82344f38
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 82350788
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 823508b8
    FString StrValue{NoInit};
};

class USeqVar_UIRange : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_UIRange, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    FUIRangeData* GetRangeRef() override { return &RangeValue; } // 0x110
    FString GetValueStr() override; // 0x11c, 82338c58
    UBOOL SupportsProperty(UProperty* property) override; // 0x120, 82338cd8
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 82338dd0
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 82338fd8
    FUIRangeData RangeValue;
};

class USeqVar_Union : public USequenceVariable
{
    DECLARE_CLASS(USeqVar_Union, USequenceVariable, UObject, 0x0, "Engine", "Engine")

    INT* GetIntRef() override { return &IntValue; } // 0x100, 8234f318
    INT* GetBoolRef() override { return &BoolValue; } // 0x104, 8234f320
    FLOAT* GetFloatRef() override { return &FloatValue; } // 0x108, 8234f328
    FString* GetStringRef() override { return &StringValue; } // 0x114, 8234f330
    UObject** GetObjectRef(INT index) override { return &ObjectValue; } // 0x118, 8234f338
    FString GetValueStr() override; // 0x11c, 8234f340
    void PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x124, 8234f420
    void PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link) override; // 0x128, 8234f4d0
    void PostPopulateValue(USequenceOp* op, FSeqVarLink& link) override; // 0x12c, 8234f580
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

    FVector* GetVectorRef() override { return &VectValue; } // 0x10c, 82345110
    FString GetValueStr() override; // 0x11c, 82345118
    FVector VectValue;
};

class USessionSettingsProvider : public UUISettingsProvider
{
    DECLARE_CLASS(USessionSettingsProvider, UUISettingsProvider, UUIDataStore_SessionSettings, 0x9, "Engine", "Engine")

    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c3450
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
    FString GetDesc() override; // 0x7c, 82538918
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
    virtual INT GetWidgetCount() { return 0; } // 0xdc
    virtual FMatrix GetWidgetTM(INT widgetIndex, class USkeletalMeshComponent* component, INT boneIndex); // 0xe0, 82196390
    virtual void HandleWidgetDrag(INT widgetIndex, const FVector& drag) {} // 0xe4
    virtual void DrawSkelControl3D(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi, class USkeletalMeshComponent* component, INT boneIndex) {} // 0xe8
    virtual FLOAT GetControlAlpha(); // 0xec, 823f84e8
    virtual void DrawSkelControl(class FCanvas* canvas, UBOOL bSelected, UBOOL bCurves); // 0xd8, 823d4bf8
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

    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override;
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
    INT GetWidgetCount() override { return 2; }
    FMatrix GetWidgetTM(INT widgetIndex, class USkeletalMeshComponent* component, INT boneIndex) override;
    void HandleWidgetDrag(INT widgetIndex, const FVector& drag) override;
    void DrawSkelControl3D(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi, class USkeletalMeshComponent* component, INT boneIndex) override;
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

    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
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

    FLOAT GetControlAlpha() override;
    void TickSkelControl(FLOAT deltaSeconds, class USkeletalMeshComponent* component) override;
    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override;
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
    INT GetWidgetCount() override { return 1; }
    FMatrix GetWidgetTM(INT widgetIndex, class USkeletalMeshComponent* component, INT boneIndex) override;
    void HandleWidgetDrag(INT widgetIndex, const FVector& drag) override;
    void DrawSkelControl3D(const struct FSceneView* view, struct FPrimitiveDrawInterface* pdi, class USkeletalMeshComponent* component, INT boneIndex) override;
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
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
    INT GetWidgetCount() override { return bApplyTranslation; }
    FMatrix GetWidgetTM(INT widgetIndex, class USkeletalMeshComponent* component, INT boneIndex) override;
    void HandleWidgetDrag(INT widgetIndex, const FVector& drag) override;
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

    void GetAffectedBones(INT boneIndex, class USkeletalMeshComponent* component, TArray<INT>& bones) override;
    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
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

    void CalculateNewBoneTransforms(INT boneIndex, class USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices) override;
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
    void PostLoad() override; // 824737d8
    void InitResources(); // 824734d8
    void CalculateInvRefMatrices(); // 823f6e48
    UBOOL IsCPUSkinned() const; // 82473bf0
    INT GetResourceSize() override; // 824735a0
    void PreEditChange(UProperty* property) override; // 824735d0
    void PostEditChange(UProperty* property) override; // 82473610
    void FinishDestroy() override; // 82473a78
    void StripData() override; // 82473ac0
    FString GetDesc() override; // 823f7990
    void ClearClothMeshCache(); // 823f7820
    FBoxSphereBounds Bounds;
    TArray<class UMaterialInstance*> Materials{};
    FVector Origin;
    FRotator RotOrigin;
    TArray<INT> RefSkeleton{};
    INT SkeletalDepth;
    FScriptMap NameIndexMap{};
    FStaticLODModels LODModels{};
    TArray<FMatrix> RefBasesInvMatrix{};
    TArray<FBoneMirrorInfo> SkelMirrorTable{};
    BYTE SkelMirrorAxis;
    BYTE SkelMirrorFlipAxis;
    TArray<class USkeletalMeshSocket*> Sockets{};
    TArray<FSkeletalMeshLODInfo> LODInfo{};
    BITFIELD bForceCPUSkinning : 1;
    class UFaceFXAsset* FaceFXAsset;
    class UPhysicsAsset* BoundsPreviewAsset;
    FName StartDisplayBoneName{NoInit};
    TArray<void*> ClothMesh{};
    TArray<FLOAT> ClothMeshScale{};
    TArray<INT> ClothToGraphicsVertMap{};
    INT NumFreeClothVerts;
    TArray<INT> ClothIndexBuffer{};
    TArray<FName> ClothBones{};
    BITFIELD bEnableClothBendConstraints : 1;
    BITFIELD bEnableClothDamping : 1;
    FLOAT ClothStretchStiffness;
    FLOAT ClothBendStiffness;
    FLOAT ClothDensity;
    FLOAT ClothThickness;
    FLOAT ClothDamping;
    INT ClothIterations;
    FLOAT ClothFriction;
    INT ReleaseResourcesFence{};
};

class ASkeletalMeshActor : public AActor
{
    DECLARE_CLASS(ASkeletalMeshActor, AActor, UObject, 0x0, "Engine", "Engine")

    void PreviewBeginAnimControl(const TArray<class UAnimSet*>& animSets) override; // 0x1dc, 82473d88
    void PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition) override; // 0x1e0, 82473e30
    void PreviewFinishAnimControl() override; // 0x1e8, 82473f08
    void PreviewUpdateFaceFX(UBOOL bForceAnim, const FString& groupName, const FString& seqName, FLOAT inPosition) override; // 0x1ec, 82473fc8
    void PreviewActorPlayFaceFX(const FString& groupName, const FString& seqName) override; // 0x1f0, 82474458
    void PreviewActorStopFaceFX() override; // 0x1f4, 82474468
    class UAudioComponent* PreviewGetFaceFXAudioComponent() override; // 0x1f8, 82474470
    class UFaceFXAsset* PreviewGetActorFXAsset() override; // 0x1fc, 82474478
    class USkeletalMeshComponent* SkeletalMeshComponent;
    class ULightEnvironmentComponent* LightEnvironment;
    class UAudioComponent* FacialAudioComp;
    class USkeletalMesh* ReplicatedMesh;
};

class ASkeletalMeshActorMAT : public ASkeletalMeshActor
{
    DECLARE_CLASS(ASkeletalMeshActorMAT, ASkeletalMeshActor, UObject, 0x0, "Engine", "Engine")

    void GetAnimControlSlotDesc(TArray<FAnimSlotDesc>& slotDescs) override; // 0x1d8, 824747f0
    void PreviewBeginAnimControl(const TArray<class UAnimSet*>& animSets) override; // 0x1dc, 824748d8
    void PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition) override; // 0x1e0, 82474960
    void PreviewSetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos) override; // 0x1e4, 824749d8
    void PreviewFinishAnimControl() override; // 0x1e8, 824749e8
    virtual void MAT_FinishAnimControl(); // 0x294, 82474770
    virtual void MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos); // 0x290, 824746b8
    virtual void MAT_SetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies); // 0x28c, 82474608
    virtual void MAT_BeginAnimControl(const TArray<class UAnimSet*>& inAnimSets); // 0x288, 82474498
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

    struct FLightSceneInfo* CreateSceneInfo() const override; // 0x100, 82539818
    INT GetLightType() const override { return 0; } // 0x114
    void PostLoad() override;
    void PostEditChange(UProperty* property) override; // 82539900
    FPlane GetPosition() const override; // 825398d8
    FLOAT LowerBrightness;
    FColor LowerColor;
};

class USoundNodeConcatenator : public USoundNode
{
    DECLARE_CLASS(USoundNodeConcatenator, USoundNode, UObject, 0x0, "Engine", "Engine")

    INT GetMaxChildNodes() override { return -1; } // 822ba090
    void PostLoad() override;
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes) override;
    UBOOL IsFinished(class UAudioComponent* component) override;
    void NotifyWaveInstanceFinished(struct FWaveInstance* wave) override;
    FLOAT GetDuration() override;
    void CreateStartingConnectors() override;
    void InsertChildNode(INT index) override;
    void RemoveChildNode(INT index) override;
    TArray<FLOAT> InputVolume{NoInit};
};

class USoundNodeDelay : public USoundNode
{
    DECLARE_CLASS(USoundNodeDelay, USoundNode, UObject, 0x0, "Engine", "Engine")

    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    FLOAT GetDuration() override;
    FRawDistributionFloat DelayDuration{NoInit};
};

class USoundNodeDistanceCrossFade : public USoundNode
{
    DECLARE_CLASS(USoundNodeDistanceCrossFade, USoundNode, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxAudibleDistance(FLOAT currentMaxDistance) override; // 8246eab0
    INT GetMaxChildNodes() override { return -1; } // 822ba090
    void PostLoad() override; // 8246e990
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void CreateStartingConnectors() override;
    void InsertChildNode(INT index) override;
    void RemoveChildNode(INT index) override;
    TArray<FDistanceDatum> CrossFadeInput{NoInit};
};

class USoundNodeLooping : public USoundNode
{
    DECLARE_CLASS(USoundNodeLooping, USoundNode, UObject, 0x0, "Engine", "Engine")

    FLOAT MaxAudibleDistance(FLOAT currentMaxDistance) override; // 8246dc78
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    UBOOL IsFinished(class UAudioComponent* component) override;
    void NotifyWaveInstanceFinished(struct FWaveInstance* wave) override;
    FLOAT GetDuration() override;
    FRawDistributionFloat LoopCount{NoInit};
};

class USoundNodeMature : public USoundNode
{
    DECLARE_CLASS(USoundNodeMature, USoundNode, UObject, 0x0, "Engine", "Engine")

    INT GetMaxChildNodes() override { return -1; } // 822ba090
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes) override;
    TArray<UBOOL> IsMature{NoInit};
};

class USoundNodeMixer : public USoundNode
{
    DECLARE_CLASS(USoundNodeMixer, USoundNode, UObject, 0x0, "Engine", "Engine")

    INT GetMaxChildNodes() override { return -1; } // 822ba090
    void PostLoad() override;
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void CreateStartingConnectors() override;
    void InsertChildNode(INT index) override;
    void RemoveChildNode(INT index) override;
    TArray<FLOAT> InputVolume{NoInit};
};

class USoundNodeModulator : public USoundNode
{
    DECLARE_CLASS(USoundNodeModulator, USoundNode, UObject, 0x0, "Engine", "Engine")

    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    FRawDistributionFloat VolumeModulation{NoInit};
    FRawDistributionFloat PitchModulation{NoInit};
};

class USoundNodeModulatorContinuous : public USoundNode
{
    DECLARE_CLASS(USoundNodeModulatorContinuous, USoundNode, UObject, 0x0, "Engine", "Engine")

    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    FRawDistributionFloat VolumeModulation{NoInit};
    FRawDistributionFloat PitchModulation{NoInit};
};

class USoundNodeOscillator : public USoundNode
{
    DECLARE_CLASS(USoundNodeOscillator, USoundNode, UObject, 0x0, "Engine", "Engine")

    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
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

    INT GetMaxChildNodes() override { return -1; } // 822ba090
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes) override;
    void CreateStartingConnectors() override;
    void InsertChildNode(INT index) override;
    void RemoveChildNode(INT index) override;
    TArray<FLOAT> Weights{NoInit};
    BITFIELD bRandomizeWithoutReplacement : 1;
    TArray<UBOOL> HasBeenUsed{NoInit};
    INT NumRandomUsed;
};

class USoundNodeWave : public USoundNode
{
    DECLARE_CLASS(USoundNodeWave, USoundNode, UObject, 0x100, "Engine", "Engine")

    INT GetMaxChildNodes() override { return 0; } // 82790788
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 8246f0f0
    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    FLOAT GetDuration() override;
    INT GetResourceSize() override; // 8246efc8
    void StripData() override; // 8246f0e8
    void FinishDestroy() override; // 8246f370
    UBOOL IsLocalizedResource() override; // 8246f190
    FString GetEdHelperClassName() const override { return TEXT("UnrealEd.SoundNodeWaveHelper"); } // 82472df0
    FLOAT Volume;
    FLOAT Pitch;
    INT CompressionQualityXbox360;
    FLOAT Duration;
    FName FileType{NoInit};
    FByteBulkData RawData{};
    FByteBulkData CachedCookedXbox360Data{};
    INT ResourceID;
    FString SpokenText{};
    TArray<FSubtitleCue> Subtitles{};
    FString Comment{};
    BITFIELD bMature : 1;
    BITFIELD bManualWordWrap : 1;
};

class USoundNodeWaveParam : public USoundNode
{
    DECLARE_CLASS(USoundNodeWaveParam, USoundNode, UObject, 0x0, "Engine", "Engine")

    void ParseNodes(USoundNode* parent, INT childIndex, class UAudioComponent* component, TArray<struct FWaveInstance*>& waves) override;
    void GetNodes(class UAudioComponent* component, TArray<USoundNode*>& nodes) override;
    FName WaveParameterName{NoInit};
};

class USpotLightComponent : public UPointLightComponent
{
    DECLARE_CLASS(USpotLightComponent, UPointLightComponent, UObject, 0x0, "Engine", "Engine")

    struct FLightSceneInfo* CreateSceneInfo() const override; // 0x100, 8253a540
    INT GetLightType() const override { return 3; } // 0x114
    void Attach() override; // 8253a7b0
    UBOOL AffectsBounds(const FBoxSphereBounds& bounds) const override; // 8253a5a0
    FLinearColor GetDirectIntensity(const FVector& point) const override; // 8253a870
    FLOAT InnerConeAngle;
    FLOAT OuterConeAngle;
    class UDrawLightConeComponent* PreviewInnerCone;
    class UDrawLightConeComponent* PreviewOuterCone;
};

class ASpotLight : public ALight
{
    DECLARE_CLASS(ASpotLight, ALight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a648
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 82323578
};

class ASpotLightMovable : public ASpotLight
{
    DECLARE_CLASS(ASpotLightMovable, ASpotLight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a768
};

class ASpotLightToggleable : public ASpotLight
{
    DECLARE_CLASS(ASpotLightToggleable, ASpotLight, UObject, 0x0, "Engine", "Engine")

    void UpdateIcon() override; // 8252a888
    void SetStaticLighting() override; // 8252a9a8
};

class AStaticMeshActor : public AActor
{
    DECLARE_CLASS(AStaticMeshActor, AActor, UObject, 0x0, "Engine", "Engine")

    void PostBeginPlay() override; // 0x17c, 823a1cb8
    void CheckForErrors() override; // 0x21c, 823b2bc8
    class UStaticMeshComponent* StaticMeshComponent;
    BYTE LODType;
};

class UStaticMeshComponentFactory : public UMeshComponentFactory
{
    DECLARE_CLASS(UStaticMeshComponentFactory, UMeshComponentFactory, UObject, 0x0, "Engine", "Engine")

    UBOOL FactoryIsValid() override; // 0xc8, 823b7568
    class UPrimitiveComponent* CreatePrimitiveComponent(UObject* inOuter) override; // 0xcc, 823b6f28
    class UStaticMesh* StaticMesh;
};

class AVehicle : public APawn
{
    DECLARE_CLASS(AVehicle, APawn, UObject, 0x805, "Engine", "Game")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 82390770
    UBOOL IgnoreBlockingBy(const AActor* other) const override; // 0xf4, 82322618
    UBOOL moveToward(const FVector& dest, AActor* goalActor) override; // 0x2c8, 823b7b00
    void rotateToward(FVector focalPoint) override; // 0x2d0, 823b91e8
    void setMoveTimer(FVector moveDir) override; // 0x2c4, 823b79b8
    void performPhysics(FLOAT deltaSeconds) override; // 0x184, 823b9490
    FVector GetTargetLocation(class AActor* requestedBy) override; // 0xe0, 823b9af0
    void MarkEndPoints(ANavigationPoint* endAnchor, AActor* goal, const FVector& goalLocation) override; // 0x30c, 823b95b8
    virtual UBOOL HasDriver(); // 0x340, 823b9ad8
    virtual UBOOL IsStuck(); // 0x344, 823b7a70
    virtual UBOOL AdjustRise(FLOAT zDiff, UBOOL bLand, FLOAT distance, AActor* goalActor); // 0x348, 823b87f0
    virtual void SteerTo(FVector direction); // 0x34c, 823b89f0
    virtual UBOOL JumpOutCheck(AActor* goalActor, FLOAT distance, FLOAT zDiff) { return 0; } // 0x350, 82790788
    virtual FLOAT GetMaxRiseSpeed() { return 100.f; } // 0x354, 82211e68
    UBOOL IsRelevancyOwnerFor(AActor* replicatedActor, AActor* actorOwner) override; // 0x168, 823b9b40
    FLOAT SecondRouteAttempt(ANavigationPoint* anchor, ANavigationPoint* endAnchor, FLOAT (*nodeEval)(ANavigationPoint*, APawn*, FLOAT), FLOAT bestWeight, AActor* goal, const FVector& goalLocation, FLOAT startDist, FLOAT endDist) override; // 0x310, 823b97d0
    UBOOL eventContinueOnFoot();
    UBOOL IsNetRelevantFor(class APlayerController* realViewer, AActor* viewer, const FVector& srcLocation) override; // 0x160, 823cc3d8
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231b2e8
    class ANavigationPoint* CheckDetour(ANavigationPoint* bestDest, ANavigationPoint* start, UBOOL bWeightDetours) override { return bestDest; } // 0x304, 8247ef50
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

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231b490
    void PostNetReceiveLocation() override { AActor::PostNetReceiveLocation(); } // 0x124, 8247a138
    void TickSimulated(FLOAT deltaSeconds) override { AActor::TickSimulated(deltaSeconds); } // 0x154, 823ca960
    virtual UBOOL HasWheelsOnGround(); // 0x35c, 8247b338
    virtual void InitVehicleRagdoll(class USkeletalMesh* ragdollMesh, class UPhysicsAsset* ragdollPhysAsset, FVector actorMove); // 0x358, 8247b380
    void physRigidBody(FLOAT deltaTime) override; // 0x1bc, 8247a2d0
    void TermRBPhys(class FRBPhysScene* scene) override; // 0x1c4, 8247a0c8
    void OnRigidBodyCollision(const struct FRigidBodyCollisionInfo& info0, const struct FRigidBodyCollisionInfo& info1, const TArray<FRigidBodyContactInfo>& contacts) override; // 0x1c8, 82479c80
    void ModifyNxActorDesc(struct NxActorDesc& desc, class UPrimitiveComponent* component) override; // 0x1cc, 82479360
    void PostInitRigidBody(class NxActor* actor, struct NxActorDesc& desc, class UPrimitiveComponent* component) override; // 0x1d0, 82479cb8
    void PreTermRigidBody(class NxActor* actor) override; // 0x1d4, 8247a038
    void SetPhysics(BYTE newPhysics, AActor* newFloor = nullptr, FVector newFloorNormal = FVector{0.f, 0.f, 1.f}) override; // 0x180, 8247a140
    void TickAuthoritative(FLOAT deltaSeconds) override; // 0x150, 8247a180
    void PostEditChange(UProperty* property) override; // 0x44, 8247b068
    virtual void VehiclePackRBState(); // 0x360, 8247afd8
    virtual void VehicleUnpackRBState(); // 0x364, 8247b018
    virtual void AddForce(FVector force); // 0x368, 8247b1b0
    virtual void AddTorque(FVector torque); // 0x36c, 8247b238
    virtual UBOOL IsSleeping(); // 0x370, 8247b2c0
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

    virtual void UpdateVehicle(class ASVehicle* vehicle, FLOAT deltaTime) {} // 0x104, 82482408
    virtual void ProcessWheel(void* shape, class USVehicleWheel* wheel); // 0x108, 82478fc0
    virtual void ProcessCarInput(class ASVehicle* vehicle) {} // 0x100, 82482408
    virtual FLOAT GetEngineOutput(class ASVehicle* vehicle) { return 0.f; } // 0x10c, 825147c0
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

    void ProcessCarInput(class ASVehicle* vehicle) override; // 0x100, 8247bc78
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

    void ProcessCarInput(class ASVehicle* vehicle) override; // 0x100, 8247be78
    void UpdateVehicle(class ASVehicle* vehicle, FLOAT deltaTime) override; // 0x104, 8247b860
    FLOAT GetEngineOutput(class ASVehicle* vehicle) override; // 0x10c, 8247c0b0
    void ChangeGear(class ASVehicle* vehicle, UBOOL bReverse); // 8247bbd0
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

    void ProcessCarInput(class ASVehicle* vehicle) override; // 0x100, 824cd018
    void UpdateVehicle(class ASVehicle* vehicle, FLOAT deltaTime) override; // 0x104, 824cce10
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

    INT CostFor(APawn* p) override; // 0xc8, 823b3f38

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class UTeamDataProvider : public UUIDynamicDataProvider
{
    DECLARE_CLASS(UTeamDataProvider, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

};

class ATeamInfo : public AReplicationInfo
{
    DECLARE_CLASS(ATeamInfo, AReplicationInfo, UObject, 0x800, "Engine", "Engine")

    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231d468
    FString TeamName{NoInit};
    INT Size;
    FLOAT Score;
    INT TeamIndex;
    FColor TeamColor;
};

class ATeleporter : public ANavigationPoint
{
    DECLARE_CLASS(ATeleporter, ANavigationPoint, UObject, 0x0, "Engine", "Engine")

    UBOOL CanTeleport(AActor* actor) override; // 0x288, 823a5238
    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823a4f50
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

    INT CostFor(APawn* p) override; // 0xc8, 823b4358

    void execCostFor(FFrame& Stack, RESULT_DECL);
};

class ATerrain : public AInfo
{
    DECLARE_CLASS(ATerrain, AInfo, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 824bc108
    void CheckForErrors() override; // 0x21c, 824bc110
    void CalcLayerBounds(); // 824bdb18
    void Serialize(FArchive& ar) override;
    void PreSave() override; // 824bb1c0
    void PostLoad() override; // 824bad58
    void BeginDestroy() override; // 824bb218
    UBOOL IsReadyForFinishDestroy() override; // 824bb310
    void FinishDestroy() override; // 824bb340
    void PreEditChange(UProperty* property) override; // 824ba7a8
    void PostEditChange(UProperty* property) override; // 824ba808
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 824bb8f0
    void Spawned() override; // 824bc0c0
    void ClearComponents() override; // 824bc320
    void UpdateComponents(UBOOL bCollisionUpdate = 0) override; // 824bcda8
    void CacheLighting(const struct FLightingCacheOptions& options) override; // 824bcef0
    void InvalidateLightingCache() override; // 824bd478
    UBOOL ActorLineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) override; // 824c2410
    virtual void ClearWeightMaps(); // 0x288, 824bb4f0
    virtual void UpdateWeightMapTextures(); // 0x28c, 824bb598
    virtual void UpdatePatchBounds(INT minX, INT minY, INT maxX, INT maxY); // 0x290, 824bce50
    void Allocate(); // 824b9c00
    void CompactAlphaMaps(); // 824bd5c0
    BYTE& Alpha(INT& alphaMapIndex, INT x, INT y); // 824bf6f0
    void CacheWeightMaps(INT minX, INT minY, INT maxX, INT maxY); // 824be510
    void CacheDisplacements(INT maxX, INT maxY); // 824bea40
    void CacheDecorations(INT minX, INT minY, INT maxX, INT maxY); // 824beb18
    void UpdateDecorationComponents(); // 824bc488
    void RecacheMaterials(); // 824bf870
    void RecompileMaterial(class UMaterial* material); // 824bfa10
    void InitRBPhys() override; // 0x1c0, 823bb590
    void TermRBPhys(class FRBPhysScene* scene) override; // 0x1c4, 823bb628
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

    void Attach() override; // 0xd0, 825ad698
    void UpdateTransform() override; // 0xd4, 825ad810
    void Detach() override; // 0xd8, 825ad818
    FPrimitiveSceneProxy* CreateSceneProxy() override; // 0x17c, 825ae7b8
    void UpdatePatchBatches(); // 825ad420
    FDecalRenderData* GenerateDecalRenderData(FDecalState* decal) const override; // 0x100, 824c2c48
    void CacheLighting(const struct FLightingCacheOptions& options) override; // 0xe8, 824c2cc8
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 824c06f0
    void BuildPatchBounds(); // 824c27c8
    void PreSave() override; // 824c0658
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 824bfb78
    void UpdateBounds() override; // 824c2520
    UBOOL PointCheck(struct FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags = 0) override; // 824c0760
    UBOOL LineCheck(struct FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) override; // 824c1200
    void SetParentToWorld(const FMatrix& parentToWorld) override; // 824c2a68
    void InvalidateLightingCache() override; // 824c4620
    void BuildCollisionTree(); // 824c0400
    void GetCollisionData(TArray<FVector>& vertices, TArray<INT>& indices, const FVector& scale) const; // 824bfcc8
    void InitComponentRBPhys(UBOOL bFixed) override; // 0xf0, 82419328
    void FinishDestroy() override; // 0x28, 824197f8
    void BuildPhysTerrainData(); // 82419188
    TArray<class UShadowMap2D*> ShadowMaps{};
    TArray<FGuid> IrrelevantLights{};
    void* TerrainObject;
    INT SectionBaseX;
    INT SectionBaseY;
    INT SectionSizeX;
    INT SectionSizeY;
    TRefCountPtr<FLightMap> LightMap{};
    TArray<FVector> PatchBounds{};
    TArray<INT> PatchBatches{};
    TArray<INT> BatchMaterials{};
    INT FullBatch;
    TArray<INT> Lights{};
    void* PatchBatchOffsets;
    void* WorkingOffsets;
    void* PatchBatchTriangles;
    void* PatchCachedTessellationValues;
    void* TesselationLevels;
    void* Batches;
    FTerrainkDOPTree BoxCheckTree{NoInit};
    TArray<FVector> CollisionVertices{};
    void* TerrainPhysMesh[2];
    TArray<BYTE> CachedPhysTerrainData{};
    INT CachedPhysTerrainDataVersion;
};

class UTerrainLayerSetup : public UObject
{
    DECLARE_CLASS(UTerrainLayerSetup, UObject, UObject, 0x0, "Engine", "Engine")

    void PostEditChange(UProperty* property) override; // 824c5290
    void PostLoad() override; // 824c5758
    virtual FLOAT GetMaterialAlpha(const FTerrainFilteredMaterial& material, const FVector& point) { return material.Alpha; } // 0xc8, 824b9758
    TArray<FTerrainFilteredMaterial> Materials{NoInit};

    void execSetMaterials(FFrame& Stack, RESULT_DECL);
};

class UTerrainMaterial : public UObject
{
    DECLARE_CLASS(UTerrainMaterial, UObject, UObject, 0x0, "Engine", "Engine")

    void PostEditChange(UProperty* property) override; // 824c5198
    void UpdateMappingProjection(); // 824c46e8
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

    FString GetDesc() override; // 824c4c40
    void Init(class ATerrain* terrain); // 824c4ca0
    void UpdateData(); // 824c4d50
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
    void PostLoad() override; // 82541bc0
    void PostEditChange(UProperty* property) override; // 82541c70
    FString GetDesc() override; // 82541d98
    void UpdateScales();
    virtual UBOOL IsTickable() const { return !(ObjectFlags & (RF_Unreachable | RF_AsyncLoading)); } // 0xfc, 82541f08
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

template <> inline constexpr size_t SuperAlignment<UTexture, UTextureMovie> = alignof(void*);
class UTextureMovie : public UTexture, public FTickableObject
{
    DECLARE_CLASS(UTextureMovie, UTexture, UObject, 0x0, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82542118
    void Serialize(FArchive& ar) override;
    FLOAT GetSurfaceWidth() const override;
    FLOAT GetSurfaceHeight() const override;
    void PostLoad() override; // 825421b8
    void FinishDestroy() override; // 82542578
    void PostEditChange(UProperty* property) override; // 825424c0
    FString GetDesc() override; // 825425d0
    DWORD GetMaterialType() override { return 0x40; } // 82542838
    virtual void Play(); // 0xe4, 82542520
    virtual void Pause(); // 0xe8, 82542530
    virtual void Stop(); // 0xec, 82542540
    virtual BYTE GetAddressX() { return AddressX; } // 0xf0, 82542840
    virtual BYTE GetAddressY() { return AddressY; } // 0xf4, 82542848
    virtual BYTE GetFilter() { return Filter; } // 0xf8, 82542850
    virtual void GetFrame(void* dest, INT unused, DWORD stride); // 0x100, 825423e0
    void InitDecoder(); // 82542020
    void ClampAddress();
    void Tick(FLOAT deltaTime) override; // 82541fa0
    UBOOL IsTickable() override { return !(ObjectFlags & (RF_Unreachable | RF_AsyncLoading)); } // 82542860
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

    void Compress() override {} // 0xd8, 82482408
};

class UTextureRenderTarget2D : public UTextureRenderTarget
{
    DECLARE_CLASS(UTextureRenderTarget2D, UTextureRenderTarget, UObject, 0x0, "Engine", "Engine")

    FLOAT GetSurfaceWidth() const override { return static_cast<FLOAT>(SizeX); } // 0xc8, 825417c0
    FLOAT GetSurfaceHeight() const override { return static_cast<FLOAT>(SizeY); } // 0xcc, 825417e0
    void Serialize(FArchive& ar) override;
    void PostEditChange(UProperty* property) override; // 82542ad0
    FString GetDesc() override; // 82542b90
    class FTextureResource* CreateResource() override; // 82542998
    DWORD GetMaterialType() override { return 0x10; } // 824c8488
    INT SizeX;
    INT SizeY;
    BYTE Format;
    BYTE AddressX;
    BYTE AddressY;
};

class UTextureRenderTargetCube : public UTextureRenderTarget
{
    DECLARE_CLASS(UTextureRenderTargetCube, UTextureRenderTarget, UObject, 0x0, "Engine", "Engine")

    FLOAT GetSurfaceWidth() const override { return static_cast<FLOAT>(SizeX); } // 0xc8, 825417c0
    FLOAT GetSurfaceHeight() const override { return static_cast<FLOAT>(SizeX); } // 0xcc, 825417c0
    void Serialize(FArchive& ar) override;
    void PostEditChange(UProperty* property) override; // 825433a8
    FString GetDesc() override; // 82543418
    class FTextureResource* CreateResource() override; // 825432f0
    DWORD GetMaterialType() override { return 0x20; } // 82541800
    INT SizeX;
    BYTE Format;
};

class ATrigger : public AActor
{
    DECLARE_CLASS(ATrigger, AActor, UObject, 0x0, "Engine", "Engine")

    UBOOL ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) override; // 0x13c, 823232c0
    void EditorApplyScale(const FVector& deltaScale, const FMatrix& scaleMatrix, const FVector* pivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override; // 0x104, 82323358
    class UCylinderComponent* CylinderComponent;
    BITFIELD bRecentlyTriggered : 1;
    FLOAT AITriggerDelay;
};

class UUberPostProcessEffect : public UDOFAndBloomEffect
{
    DECLARE_CLASS(UUberPostProcessEffect, UDOFAndBloomEffect, UObject, 0x0, "Engine", "Engine")

    struct FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* settings) override; // 0xc8, 82544e78
    void PostEditChange(UProperty* property) override; // 0x44, 82543980
    void PostLoad() override; // 82543948
    FVector SceneShadows;
    FVector SceneHighLights;
    FVector SceneMidTones;
    FLOAT SceneDesaturation;
};

class UUIAction : public USequenceAction
{
    DECLARE_CLASS(UUIAction, USequenceAction, UObject, 0x1, "Engine", "Engine")

    class UUIScreenObject* GetOwner() const; // 8233b158
    void InitializeLinkedVariableValues() override; // 0x118, 8233b1b0
    void Activated() override; // 0x10c, 8233b2f8
    void DeActivated() override; // 0x110, 8233b368
    void OnReceivedImpulse(USequenceOp* activator) override; // 0x114, 8233b400
    FString GetEdHelperClassName() const override { return TEXT("UnrealEd.UISequenceObjectHelper"); } // 821757a8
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

    void Activated() override; // 0x10c, 8233b4b8
};

class UUIAction_ActivateLevelEvent : public UUIAction
{
    DECLARE_CLASS(UUIAction_ActivateLevelEvent, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d758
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

    UBOOL ResolveDataStoreMarkup(class UUIDataProvider*& owner, FString& field, INT& arrayIndex); // 8233be28
    class UUIScene* TargetScene;
    FString DataFieldMarkupString{NoInit};
};

class UUIAction_AddDataField : public UUIAction_DataStoreField
{
    DECLARE_CLASS(UUIAction_AddDataField, UUIAction_DataStoreField, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233c388
};

class UUIAction_Scene : public UUIAction
{
    DECLARE_CLASS(UUIAction_Scene, UUIAction, UObject, 0x1, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233b788
    class UUIScene* Scene;
};

class UUIAction_CloseScene : public UUIAction_Scene
{
    DECLARE_CLASS(UUIAction_CloseScene, UUIAction_Scene, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233b930
};

class UUIAction_CreateOnlineGame : public UUIAction
{
    DECLARE_CLASS(UUIAction_CreateOnlineGame, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233cf68
    FName DataStoreName{NoInit};
    FString MapName{NoInit};
};

class UUIAction_DeactivateState : public UUIAction_ChangeState
{
    DECLARE_CLASS(UUIAction_DeactivateState, UUIAction_ChangeState, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233b620
};

class UUIAction_FindOnlineGames : public UUIAction
{
    DECLARE_CLASS(UUIAction_FindOnlineGames, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d070
    FName DataStoreName{NoInit};
};

class UUIAction_GetCellValue : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_GetCellValue, UUIAction_DataStore, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233c4c0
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

    void Activated() override; // 0x10c, 8233c190
    FString DataFieldStringValue{NoInit};
    class USurface* DataFieldImageValue;
    TArray<INT> DataFieldArrayValue{NoInit};
    FUIRangeData DataFieldRangeValue;
};

class UUIAction_GetLastFocused : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetLastFocused, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233cbb8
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

    void Activated() override; // 0x10c, 8233bbf8
};

class UUIAction_GetListItemCount : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetListItemCount, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d190
    INT ItemCount;
};

class UUIAction_GetLoggedInPlayerCount : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetLoggedInPlayerCount, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d700
    INT TotalLoggedIn;
    INT NumOnlineEnabled;
    INT NumLocalOnly;
    INT MaxPlayers;
};

class UUIAction_GetNATType : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetNATType, UUIAction, UObject, 0x4, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d610
    BITFIELD bAlwaysOpen : 1;
};

class UUIAction_GetPrivilegeLevel : public UUIAction
{
    DECLARE_CLASS(UUIAction_GetPrivilegeLevel, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233c980
    INT PlayerID;
    BYTE PrivMode;
};

class UUIAction_JoinOnlineGame : public UUIAction
{
    DECLARE_CLASS(UUIAction_JoinOnlineGame, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233cd20
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 8233cef0
    FOnlineGameSearchResult PendingGameJoin;
    class AWorldInfo* CachedWorldInfo;
    BITFIELD bIsDone : 1;
    BITFIELD bResult : 1;
};

class UUIAction_MoveListItem : public UUIAction
{
    DECLARE_CLASS(UUIAction_MoveListItem, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233cc70
    INT ElementIndex;
    INT MoveCount;
};

class UUIAction_OpenScene : public UUIAction_Scene
{
    DECLARE_CLASS(UUIAction_OpenScene, UUIAction_Scene, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233b838
    class UUIScene* OpenedScene;
};

class UUIAction_PlayUISoundCue : public UUIAction
{
    DECLARE_CLASS(UUIAction_PlayUISoundCue, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233ca60
    FString SoundCueName{NoInit};
};

class UUIAction_PublishValue : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_PublishValue, UUIAction_DataStore, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233baa8
};

class UUIAction_RefreshBindingValue : public UUIAction_DataStore
{
    DECLARE_CLASS(UUIAction_RefreshBindingValue, UUIAction_DataStore, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233ba20
};

class UUIAction_RefreshStats : public UUIAction
{
    DECLARE_CLASS(UUIAction_RefreshStats, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d358
};

class UUIAction_SaveProfileSettings : public UUIAction
{
    DECLARE_CLASS(UUIAction_SaveProfileSettings, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233d498
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82336258
    BITFIELD bIsDone : 1;
    BITFIELD bWroteProfile : 1;
};

class UUIAction_SetDatafieldValue : public UUIAction_DataStoreField
{
    DECLARE_CLASS(UUIAction_SetDatafieldValue, UUIAction_DataStoreField, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233bfe8
    FString DataFieldStringValue{NoInit};
    class USurface* DataFieldImageValue;
    TArray<INT> DataFieldArrayValue{NoInit};
    FUIRangeData DataFieldRangeValue;
};

class UUIAction_SetFocus : public UUIAction
{
    DECLARE_CLASS(UUIAction_SetFocus, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 8233cb48
};

class UUIAction_ShowDeviceSelectionUI : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowDeviceSelectionUI, UUIAction, UObject, 0x0, "Engine", "Engine")

    virtual void WriteToVariables(); // 0x12c, 8233c828
    void Activated() override; // 0x10c, 823365b8
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82336610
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

    void Activated() override; // 0x10c, 8233d208
};

class UUIAction_ShowKeyboardUI : public UUIAction
{
    DECLARE_CLASS(UUIAction_ShowKeyboardUI, UUIAction, UObject, 0x0, "Engine", "Engine")

    void Activated() override; // 0x10c, 82336838
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82336888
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

    void Activated() override; // 0x10c, 82336900
    UBOOL UpdateOp(FLOAT deltaTime) override; // 0x108, 82336958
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

    virtual void SetImage(class USurface* newImage); // 0x1dc
    virtual class UUIStyle_Image* GetBackgroundStyle(); // 0x1e0
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822d5ac0
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 822db570
    void Render_Widget(FCanvas* canvas) override; // 822d5ba0
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d5c78
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822d5d40
    class UUITexture* ButtonBackground;
    FTextureCoordinates Coordinates;
    FName ClickedCue{NoInit};

    void execSetImage(FFrame& Stack, RESULT_DECL);
};

class UUIEvent_OnClick : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_OnClick, UUIEvent, UObject, 0x0, "Engine", "Engine")

};

template <> inline constexpr size_t SuperAlignment<UUIButton, UUICheckbox> = alignof(void*);
class UUICheckbox : public UUIButton, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUICheckbox, UUIButton, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void SetValue(UBOOL bShouldBeChecked, INT playerIndex); // 822d6ed8
    virtual void SetCheckImage(class USurface* newImage); // 0x1e8, 822d6ca8
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822d6888
    void Render_Widget(FCanvas* canvas) override; // 822d6970
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d6a78
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822d6b88
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override;
    FString GetDataStoreBinding(INT bindingIndex) const override;
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822d6fc8
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override;
    void ClearBoundDataStores() override; // 822d7198
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822d72e8
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822d73a0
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
    void AlignHorizontally(class UUIObject* container, BYTE alignment); // 82301510
    void AlignVertically(class UUIObject* container, BYTE alignment); // 82301970
    void PostEditChange(class UProperty* property) override; // 82301dd0
    BYTE Vertical;
    BYTE Horizontal;
    BYTE HorzAlignment;
    BYTE VertAlignment;
};

template <> inline constexpr size_t SuperAlignment<UUIComponent, UUIComp_DrawImage> = alignof(void*);
class UUIComp_DrawImage : public UUIComponent, public IUIStyleResolver
{
    DECLARE_CLASS(UUIComp_DrawImage, UUIComponent, UUIObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    virtual void SetImage(class USurface* newImage); // 0xcc, 822fc1b8
    virtual void RenderComponent(FCanvas* canvas, FRenderParameters parameters); // 0xd0, 822fc448
    virtual UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource); // 0xd4, 822fc4d0
    UBOOL NotifyResolveStyle(class UUISkin* activeSkin, UBOOL bClearExisting, class UUIState* state, FName styleProperty) override; // 822fc248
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

    virtual UBOOL OnProcessInputEvent(FInputEventParameters& eventParms) { return {}; } // 0xcc, 82790788
    void PostLoad() override; // 82301420
    virtual INT InsertElement(INT index, INT element); // 0xd0, 822ffe90
    virtual INT RemoveElement(INT index); // 0xd4, 823000f0
    virtual UBOOL SwapElements(INT indexA, INT indexB); // 0xd8, 82300160
    virtual UBOOL GetElementState(INT index, class UClass*& stateClass); // 0xdc, 823001d0
    virtual void RefreshSchema(); // 0xe0, 822ffb78
    virtual UBOOL SetCellStyle(class UUIStyle* style, INT state, INT column); // 0xe4, 82300278
    virtual void ResolveCellStyles(INT state); // 0xe8, 82300460
    virtual void ApplyCellStyles(INT state); // 0xec, 82300540
    virtual void RenderItems(class FCanvas* canvas); // 0xf0, 82300a78
    virtual void ReapplyFormatting(); // 0xf4, 82300630
    virtual UBOOL GetRenderRegion(FRenderParameters& parameters); // 0xf8, 82300668
    virtual void UpdateMaxVisibleItems(const FRenderParameters& parameters); // 0xfc, 823006d0
    virtual void FormatItems(FRenderParameters& parameters); // 0x100, 823007b8
    virtual void FormatItem(INT index, FRenderParameters& parameters); // 0x104, 82300868
    virtual void RenderItem(class FCanvas* canvas, INT index, FRenderParameters& parameters); // 0x108, 82300be8
    virtual UBOOL SetCellField(FName field, INT column); // 0x10c, 822ff8e8
    virtual UBOOL InsertCellField(INT column, FName field); // 0x110, 822ff9d0
    virtual UBOOL RemoveCell(INT column); // 0x114, 822ffb28
    virtual UBOOL RemoveCellField(FName field); // 0x118, 822ffa90
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face); // 82300f70
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 823011c0
    void PostEditChange(class UProperty* property) override; // 823012c0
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

    virtual void CalculateExtent(FLOAT& width, FLOAT& height) const; // 0xcc, 822f6b80
    virtual void Render_Texture(class FCanvas* canvas, const FRenderParameters& parameters); // 0xd4, 822f69b8
    virtual void CalculateExtent(FVector2D& extent) const; // 0xd0, 822f6b68
    FUIStyleDataContainer ImageStyleData{};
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

    void InitializeProvider(class FConfigFile* file); // 822bf7a8
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bf900
    TArray<class UUIConfigSectionProvider*> Sections{NoInit};
    FString ConfigFileName{};
};

class UUIConfigSectionProvider : public UUIConfigProvider
{
    DECLARE_CLASS(UUIConfigSectionProvider, UUIConfigProvider, UUIConfigFileProvider, 0x8, "Engine", "Engine")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822bfa30
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bfb68
    FString SectionName{NoInit};
};

class UUISkin : public UUIDataStore
{
    DECLARE_CLASS(UUISkin, UUIDataStore, UObject, 0x0, "Engine", "Engine")

    FString GenerateFillerData(const FString& dataTag) override { return FString(); } // 0xec, 8236a258
    UBOOL GetUISoundCue(FName soundCueName, class USoundCue*& out_UISoundCue); // 8235f688
    UBOOL AddUISoundCue(FName soundCueName, class USoundCue* soundToPlay); // 8235f530
    class UUITexture* GetCursorResource(FName cursorName); // 8235f420
    void Serialize(FArchive& ar) override;
    FSTYLE_ID FindStyleID(FName styleTag) const; // 8235f388
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 0xa0, 8235fdb8
    void Initialize(); // 8235f068
    UBOOL ParseStringModifier(const FString& modifier, FUIStringNodeModifier& node) override; // 0xe4, 8235fc38
    FName GetDataStoreID() const override; // 0x108, 8235eb68
    virtual void GetLookupTables(TMap<FGuid, class UUIStyle*>& stylesById, TMap<FName, class UUIStyle*>& stylesByTag, TMap<FName, class USoundCue*>& sounds); // 0x10c, 8235f290
    virtual class UUIStyle* CreateStyle(class UClass* styleClass, FName styleTag, class UUIStyle* archetype = nullptr, UBOOL bAddToSkin = 1); // 0x110, 8235f738
    virtual class UUIStyle* ReplaceStyle(class UUIStyle* style); // 0x114, 8235f8b8
    virtual UBOOL DeleteStyle(class UUIStyle* style); // 0x118, 8235fa58
    virtual UBOOL AddStyle(class UUIStyle* style); // 0x11c, 8235fb60
    UBOOL GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) override { return 0; } // 0xdc, 82790788
    TArray<class UUIStyle*> Styles{NoInit};
    TArray<FUISoundCue> SoundCues{NoInit};
    TMap<FGuid, class UUIStyle*> StyleLookupTable{};
    TMap<FName, class UUIStyle*> StyleNameMap{};
    TMap<FName, FUIMouseCursor> CursorMap{};
    TMap<FName, class USoundCue*> SoundCueMap{};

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

    UBOOL DeleteStyle(class UUIStyle* style) override; // 0x118, 8235ff90
    TMap<FGuid, FGuid> WidgetStyleMap{};
};

class UUIDataProvider_OnlinePlayerDataBase : public UUIDataProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlinePlayerDataBase, UUIDataProvider, UObject, 0x9, "Engine", "Engine")

    virtual void OnRegister(class ULocalPlayer* playerOwner); // 0xf0, 821b7f48
    virtual void OnUnregister(); // 0xf4, 822bc600
    class ULocalPlayer* Player;
};

template <> inline constexpr size_t SuperAlignment<UUIDataProvider_OnlinePlayerDataBase, UUIDataProvider_OnlineClanMates> = alignof(void*);
class UUIDataProvider_OnlineClanMates : public UUIDataProvider_OnlinePlayerDataBase, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlineClanMates, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bac58
    // these lists have no cells
    void GetElementCellTags(TArray<FName>&) override {} // 82482408
    UBOOL GetCellFieldType(FName, BYTE&) override { return 0; } // 82790788
    UBOOL GetCellFieldValue(FName, INT, FUIProviderFieldValue&, INT) override { return 0; } // 82790788
};

template <> inline constexpr size_t SuperAlignment<UUIDataProvider_OnlinePlayerDataBase, UUIDataProvider_OnlineFriends> = alignof(void*);
class UUIDataProvider_OnlineFriends : public UUIDataProvider_OnlinePlayerDataBase, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlineFriends, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bafd0
    void GetElementCellTags(TArray<FName>& cellTags) override; // 822badd8
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 822bafc0
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c45e8
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c49c8
    TArray<FOnlineFriend> FriendsList{NoInit};
};

template <> inline constexpr size_t SuperAlignment<UUIDataProvider_OnlinePlayerDataBase, UUIDataProvider_OnlinePlayers> = alignof(void*);
class UUIDataProvider_OnlinePlayers : public UUIDataProvider_OnlinePlayerDataBase, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlinePlayers, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bb148
    // these lists have no cells
    void GetElementCellTags(TArray<FName>&) override {} // 82482408
    UBOOL GetCellFieldType(FName, BYTE&) override { return 0; } // 82790788
    UBOOL GetCellFieldValue(FName, INT, FUIProviderFieldValue&, INT) override { return 0; } // 82790788
};

class UUIDataProvider_OnlineProfileSettings : public UUIDataProvider_OnlinePlayerDataBase
{
    DECLARE_CLASS(UUIDataProvider_OnlineProfileSettings, UUIDataProvider_OnlinePlayerDataBase, UObject, 0x8, "Engine", "Engine")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c5570
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c5620
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 822c56a0
    FScriptInterface ResolveListElementProvider(const FString& fieldName); // 822c58b0
    void BindProfileSettings(class UOnlineProfileSettings* settings); // 822c5998
    class UOnlineProfileSettings* Profile;
    FName ProviderName{NoInit};
    BITFIELD bWasErrorLastRead : 1;
    TArray<FProfileSettingsArrayProvider> ProfileSettingsArrayProviders{NoInit};
};

template <> inline constexpr size_t SuperAlignment<UUIDataProvider, UUIDataProvider_OnlineProfileSettingsArray> = alignof(void*);
class UUIDataProvider_OnlineProfileSettingsArray : public UUIDataProvider, public IUIListElementProvider, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataProvider_OnlineProfileSettingsArray, UUIDataProvider, UObject, 0x8, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    UBOOL IsMatch(const TCHAR* fieldName);
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c5c48
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c5d10
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c4478
    FScriptInterface ResolveListElementProvider(const FString& fieldName); // 0xf0, 822c5d88
    TArray<FName> GetElementProviderTags() override; // 822c5fa0
    INT GetElementCount(FName fieldName) override; // 822c5fe8
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 822c6098
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 822c4518
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override; // 822c4518
    void GetElementCellTags(TArray<FName>& cellTags) override; // 822c4508
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 822c5e20
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c5eb8
    class UOnlineProfileSettings* ProfileSettings;
    INT ProfileSettingId;
    FName ProfileSettingsName{NoInit};
    TArray<FName> Values{NoInit};
};

class UUIDataProvider_Settings : public UUIDynamicDataProvider
{
    DECLARE_CLASS(UUIDataProvider_Settings, UUIDynamicDataProvider, UObject, 0x8, "Engine", "Engine")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c3818
    FString GenerateFillerData(const FString& dataTag) override; // 822c39d0
    FScriptInterface ResolveListElementProvider(const FString& fieldName); // 822c3b18
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 822c3d90
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c4038
    UBOOL BindSettings(class USettings* settings, UBOOL bIsInList); // 822c4110
    class USettings* Settings;
    TArray<FSettingsArrayProvider> SettingsArrayProviders{NoInit};
    BITFIELD bIsAListRow : 1;
};

template <> inline constexpr size_t SuperAlignment<UUIDataProvider, UUIDataProvider_SettingsArray> = alignof(void*);
class UUIDataProvider_SettingsArray : public UUIDataProvider, public IUIListElementProvider, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataProvider_SettingsArray, UUIDataProvider, UObject, 0x8, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    UBOOL IsMatch(const TCHAR* fieldName); // 822c5b28
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c4310
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c4400
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c4478
    FScriptInterface ResolveListElementProvider(const FString& fieldName); // 0xf0, 822c5d88
    TArray<FName> GetElementProviderTags() override; // 822c5fa0
    INT GetElementCount(FName fieldName) override; // 822c5fe8
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 822c6098
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 822c4518
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override; // 822c4518
    void GetElementCellTags(TArray<FName>& cellTags) override; // 822c4508
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 822c5e20
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c5eb8
    class USettings* Settings;
    INT SettingsId;
    FName SettingsName{NoInit};
    TArray<FName> Values{NoInit};
};

class UUIDataStore_Fonts : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Fonts, UUIDataStore, UObject, 0x8, "Engine", "Engine")

    UBOOL GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) override { return 0; } // 0xdc, 82790788
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822bf210
    UBOOL ParseStringModifier(const FString& modifier, FUIStringNodeModifier& node) override; // 0xe4, 822bf430
};

template <> inline constexpr size_t SuperAlignment<UUIDataStore, UUIDataStore_GameResource> = alignof(void*);
class UUIDataStore_GameResource : public UUIDataStore, public IUIListElementProvider
{
    DECLARE_CLASS(UUIDataStore_GameResource, UUIDataStore, UObject, 0xc, "Engine", "Game")

    UObject* GetUObjectInterface() override { return this; }
    void Serialize(FArchive& ar) override;
    virtual void InitializeListElementProviders(); // 0x10c, 822bfd80
    INT FindProviderTypeIndex(FName providerTag) const; // 822c0590
    TArray<FName> GetElementProviderTags() override; // 822c05f0
    INT GetElementCount(FName fieldName) override; // 822c06b8
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 822c0710
    UBOOL IsElementEnabled(FName fieldName, INT collectionIndex) override; // 822c0848
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 822c08f8
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override; // 822c0990
    void LoadDependentClasses() override; // 0xf4, 822c0a28
    void InitializeDataStore() override; // 0xf8, 822c0ae8
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 0x104, 822c0af8
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c0b98
    void AddReferencedObjects(TArray<class UObject*>& objects) override; // 0xa0, 822c0d00
    void PostReloadConfig(class UProperty* property) override; // 0x70, 822c0dd8
    TArray<FGameResourceDataProvider> ElementProviderTypes{NoInit};
    TMap<FName, class UUIResourceDataProvider*> ListElementProviders{};
};

class UUIDataStore_Gamma : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Gamma, UUIDataStore, UObject, 0x8, "Engine", "Engine")

    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 822c6e70
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c6f10
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c7008
    void OnCommit() override; // 822c70d8
};

class UUIDataStore_Images : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Images, UUIDataStore, UObject, 0x8, "Engine", "Engine")

    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822beee0
    UBOOL GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) override; // 0xdc, 822bbf88
    FName GetDataStoreID() const override; // 0x108, 822bb950
};

class UUIDataStore_Settings : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Settings, UUIDataStore, UObject, 0x9, "Engine", "Game")

};

template <> inline constexpr size_t SuperAlignment<UUIDataStore_Settings, UUIDataStore_OnlineGameSearch> = alignof(void*);
class UUIDataStore_OnlineGameSearch : public UUIDataStore_Settings, public IUIListElementProvider, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataStore_OnlineGameSearch, UUIDataStore_Settings, UObject, 0x9, "Engine", "Game")

    UObject* GetUObjectInterface() override { return this; }
    virtual void BuildSearchResults(); // 0x10c, 822c67e0
    void InitializeDataStore() override; // 822c61f0
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 822c62e0
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c63c8
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c63f0
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 822c6418
    void GetElementCellTags(TArray<FName>& cellTags) override; // 822c64e8
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 822bafc0
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c6578
    TArray<FName> GetElementProviderTags() override; // 822c6628
    INT GetElementCount(FName fieldName) override; // 822c6670
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 822c66a8
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 822c6778
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override;
    class UClass* GameSearchClass;
    class UClass* DefaultGameSettingsClass;
    class UClass* SearchResultsProviderClass;
    class UUIDataProvider_Settings* DesiredSettingsProvider;
    TArray<class UUIDataProvider_Settings*> SearchResults{NoInit};
    class UOnlineGameSearch* Search;
    FName SearchResultsName{NoInit};
    class UOnlineSubsystem* OnlineSub;
    FScriptInterface GameInterface{};

    void execBuildSearchResults(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_OnlineGameSettings : public UUIDataStore_Settings
{
    DECLARE_CLASS(UUIDataStore_OnlineGameSettings, UUIDataStore_Settings, UObject, 0x9, "Engine", "Game")

    void InitializeDataStore() override; // 822c3650
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 822c36f0
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c3758
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 822c3780
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 822c37a8
    class UClass* GameSettingsClass;
    class UUIDataProvider_Settings* Provider;
    class UOnlineGameSettings* GameSettings;
};

template <> inline constexpr size_t SuperAlignment<UUIDataStore, UUIDataStore_OnlinePlayerData> = alignof(void*);
class UUIDataStore_OnlinePlayerData : public UUIDataStore, public IUIListElementProvider
{
    DECLARE_CLASS(UUIDataStore_OnlinePlayerData, UUIDataStore, UObject, 0xc, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void LoadDependentClasses() override; // 822c4a40
    void InitializeDataStore() override; // 822c4ac8
    void OnRegister(class ULocalPlayer* playerOwner) override; // 822c4c10
    void OnUnregister(class ULocalPlayer* playerOwner) override; // 822c4d18
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 822c4da8
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c4f78
    TArray<FName> GetElementProviderTags() override; // 822c5108
    INT GetElementCount(FName fieldName) override; // 823e2388
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 822c5170
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 822c5310
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override; // 822c5438
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 822c5478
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

template <> inline constexpr size_t SuperAlignment<UUIDataStore, UUIDataStore_OnlineStats> = alignof(void*);
class UUIDataStore_OnlineStats : public UUIDataStore, public IUIListElementProvider, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIDataStore_OnlineStats, UUIDataStore, UObject, 0x9, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    virtual void SortResultsByRank(); // 0x10c, 822c6e00
    void InitializeDataStore() override; // 822c6910
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 821c3178
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 821c3250
    FScriptInterface ResolveListElementProvider(const FString& fieldName) override; // 821c3320
    void GetElementCellTags(TArray<FName>& cellTags) override; // 822c6a38
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 822bafc0
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex) override; // 822c6b38
    TArray<FName> GetElementProviderTags() override; // 822c6db8
    INT GetElementCount(FName fieldName) override; // 821c33d8
    UBOOL GetListElements(FName fieldName, TArray<INT>& elements) override; // 822c6ce0
    FScriptInterface GetElementCellSchemaProvider(FName fieldName) override; // 821c33e8
    FScriptInterface GetElementCellValueProvider(FName fieldName, INT listIndex) override;
    TArray<class UClass*> StatsReadClasses{NoInit};
    FName StatsReadName{NoInit};
    FName PlayerNickName{NoInit};
    FName RankName{NoInit};
    FName TotalRowsName{NoInit};
    TArray<class UOnlineStatsRead*> StatsReadObjects{NoInit};
    class UOnlineStatsRead* StatsRead;
    BYTE CurrentReadType;
    FScriptInterface StatsInterface{};
    FScriptInterface PlayerInterface{};

    void execSortResultsByRank(FFrame& Stack, RESULT_DECL);
};

class UUIDataStore_PlayerSettings : public UUIDataStore_Settings
{
    DECLARE_CLASS(UUIDataStore_PlayerSettings, UUIDataStore_Settings, UObject, 0xc, "Engine", "Game")

    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c1240
    void InitializeDataStore() override; // 0xf8, 822c1340
    void OnRegister(class ULocalPlayer* playerOwner) override; // 0xfc, 822c13e0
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

    void InitializeDataStore() override; // 0xf8, 822c1070
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c1240
    TArray<FString> SessionSettingsProviderClassNames{NoInit};
    TArray<class UClass*> SessionSettingsProviderClasses{NoInit};
    TArray<class USessionSettingsProvider*> SessionSettings{NoInit};
};

class UUIDataStore_Strings : public UUIDataStore
{
    DECLARE_CLASS(UUIDataStore_Strings, UUIDataStore, UObject, 0x8, "Engine", "Engine")

    class UUIConfigFileProvider* CreateLocProvider(const FString& fileName); // 822be838
    void InitializeDataStore() override; // 0xf8, 822be938
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822beb70
    UBOOL GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) override; // 0xdc, 822bbf88
    FString GenerateFillerData(const FString& dataTag) override; // 0xec, 822becc0
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822becf8
    TArray<class UUIConfigFileProvider*> LocFileProviders{NoInit};
};

class UUIDataStorePublisher : public UUIDataStoreSubscriber
{
    DECLARE_CLASS(UUIDataStorePublisher, UUIDataStoreSubscriber, UObject, 0x4001, "Engine", "Engine")

};

class UUIDynamicFieldProvider : public UUIDataProvider
{
    DECLARE_CLASS(UUIDynamicFieldProvider, UUIDataProvider, UObject, 0x0, "Engine", "Engine")

    virtual UBOOL ClearFields(UBOOL bReinitializeRuntimeFields); // 0xf8, 822c2c98
    virtual INT FindFieldIndex(FName fieldName); // 0xf4, 822c2c20
    virtual UBOOL RemoveField(FName fieldName); // 0xf0, 822c2b80
    virtual void InitializeRuntimeFields(); // 0xfc, 822c28c8
    virtual UBOOL AddField(FName fieldName, INT* insertPosition); // 0x100, 822c2960
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822c3160
    UBOOL SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex) override; // 0xd4, 822c3230
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c32f8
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

    virtual void Created(class UUIState* addedToState) {} // 0xcc, 82482408
    virtual void ResolveExternalReferences(class UUISkin* activeSkin) {} // 0xd0, 82482408
    virtual void ValidateStyleData() {} // 0xd4, 82482408
    virtual UBOOL IsDirty() const; // 0xd8, 82360e30
    virtual void SetDirtiness(UBOOL bIsDirty); // 0xdc, 82360e40
    virtual UBOOL MatchesStyleData(class UUIStyle_Data* other) const; // 0xe0, 82360e50
    virtual UBOOL IsReferencingStyle(const class UUIStyle* style) const { return 0; } // 0xe4, 82790788
    FString UIEditorControlClass{NoInit};
    FLinearColor StyleColor;
    BITFIELD bEnabled : 1;
    BITFIELD bDirty : 1;
};

class UUIStyle_Combo : public UUIStyle_Data
{
    DECLARE_CLASS(UUIStyle_Combo, UUIStyle_Data, UObject, 0x0, "Engine", "Engine")

    void PostLoad() override; // 82361458
    void Created(class UUIState* addedToState) override; // 0xcc, 82361078
    void ResolveExternalReferences(class UUISkin* activeSkin) override; // 0xd0, 823611b0
    void ValidateStyleData() override; // 0xd4, 823611f8
    UBOOL IsDirty() const override; // 0xd8, 823612e0
    void SetDirtiness(UBOOL bIsDirty) override; // 0xdc, 82361340
    UBOOL MatchesStyleData(class UUIStyle_Data* other) const override; // 0xe0, 82361258
    UBOOL IsReferencingStyle(const class UUIStyle* style) const override; // 0xe4, 823613b8
    FStyleDataReference ImageStyle;
    FStyleDataReference TextStyle;
};

class UUIString : public UUIRoot
{
    DECLARE_CLASS(UUIString, UUIRoot, UUIScreenObject, 0x8, "Engine", "Engine")

    FString GetValue(UBOOL bReturnProcessedText); // 82388088
    UBOOL SetValue(const FString& inputString, UBOOL bIgnoreMarkup); // 82388028
    UBOOL SetStringStyle(class UUIStyle_Combo* style); // 82386ac0
    void FormatString(FRenderParameters& parameters, UBOOL bIgnoreMarkup); // 82386f90
    void Render_String(class FCanvas* canvas, FRenderParameters& parameters); // 82387a38
    virtual class UUIState* GetStringState(); // 0xcc, 82386b98
    virtual void AdjustNodes(struct FStringFormatState& state) {} // 0xd0, 82482408
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 0xa0, 823853d0
    void Serialize(FArchive& ar) override; // 82385438
    void FinishDestroy() override; // 823854a0
    void SetValue(struct FUIStringNode* node); // 82388c60
    void ClearNodes(); // 82388210
    class UUIDataStore* ResolveDataStore(FName tag); // 823854e8
    UBOOL ParseString(const FString& text, UBOOL bIgnoreMarkup, TArray<struct FUIStringNode*>& nodes, FUIStringNodeModifier* modifier = nullptr); // 823882d8
    void RefreshNodeStyles(); // 82386be8
    FLOAT GetDefaultLineHeight(); // 823867f8
    void UnwrapNodes(); // 82386e28
    TArray<struct FUIStringNode*> Nodes{NoInit};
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

    void AdjustNodes(struct FStringFormatState& state) override; // 0xd0, 823889a0
};

class UUIEvent_ValueChanged : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_ValueChanged, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_CheckValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_CheckValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233aae8
};

class UUIEvent_ListIndexChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_ListIndexChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233ae58
    INT PreviousIndex;
    INT CurrentIndex;
};

template <> inline constexpr size_t SuperAlignment<UUIEvent, UUIEvent_MetaObject> = alignof(void*);
class UUIEvent_MetaObject : public UUIEvent, public FCallbackEventDevice
{
    DECLARE_CLASS(UUIEvent_MetaObject, UUIEvent, UObject, 0x8, "Engine", "Engine")

    void FinishDestroy() override; // 0x28, 8233a150
    void SaveInputActions(); // 8233a1b8
    void RebuildOutputLinks(); // 8233a2d8
    void GetInputActionText(const FInputKeyAction& action, FString& text); // 8233a418
    void Send(DWORD type) override; // 8233a718
    FString GetEdHelperClassName() const override { return TEXT("UnrealEd.UIEvent_MetaObjectHelper"); } // 82336a70
};

class UUIEvent_ProcessInput : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_ProcessInput, UUIEvent, UObject, 0x8, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    void AddReferencedObjects(TArray<class UObject*>& objects) override; // 0xa0, 8233a730
    TMap<FName, FInputKeyAction> ActionMap{};
};

class UUIEvent_ProgressBarValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_ProgressBarValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233ac90
};

class UUIEvent_Scene : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_Scene, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_SliderValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_SliderValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233abc8
};

class UUIEvent_SubmitData : public UUIEvent
{
    DECLARE_CLASS(UUIEvent_SubmitData, UUIEvent, UObject, 0x1, "Engine", "Engine")

};

class UUIEvent_SubmitListData : public UUIEvent_SubmitData
{
    DECLARE_CLASS(UUIEvent_SubmitListData, UUIEvent_SubmitData, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233b078
    INT SelectedItem;
};

class UUIEvent_SubmitTextData : public UUIEvent_SubmitData
{
    DECLARE_CLASS(UUIEvent_SubmitTextData, UUIEvent_SubmitData, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233afb0
    FString Value{NoInit};
    BITFIELD bClearValue : 1;
};

class UUIEvent_TextValueChanged : public UUIEvent_ValueChanged
{
    DECLARE_CLASS(UUIEvent_TextValueChanged, UUIEvent_ValueChanged, UObject, 0x0, "Engine", "Engine")

    void InitializeLinkedVariableValues() override; // 0x118, 8233ad90
};

class UUIEventContainer : public UInterface
{
    DECLARE_CLASS(UUIEventContainer, UInterface, UObject, 0x4001, "Engine", "Engine")

};

template <> inline constexpr size_t SuperAlignment<UUIPropertyDataProvider, UUIResourceDataProvider> = alignof(void*);
class UUIResourceDataProvider : public UUIPropertyDataProvider, public IUIListElementCellProvider
{
    DECLARE_CLASS(UUIResourceDataProvider, UUIPropertyDataProvider, UObject, 0x9, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void GetElementCellTags(TArray<FName>& cellTags) override; // 822c1628
    UBOOL GetCellFieldType(FName cellTag, BYTE& cellFieldType) override; // 822c1718
    UBOOL GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex = -1) override; // 822c1818
    void GetSupportedDataFields(TArray<FUIDataProviderField>& fields) override; // 0xd8, 822c1ba0
    UBOOL GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex) override; // 0xd0, 822c1cc0
    UBOOL GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) override; // 0xdc, 822bbf88
};

class UUIInputConfiguration : public UUIRoot
{
    DECLARE_CLASS(UUIInputConfiguration, UUIRoot, UObject, 0x4, "Engine", "Input")

    TArray<FUIInputAliasClassMap> WidgetInputAliases{NoInit};
    TArray<FUIAxisEmulationDefinition> AxisEmulationDefinitions{NoInit};
};

template <> inline constexpr size_t SuperAlignment<UInteraction, UUIInteraction> = alignof(void*);
class UUIInteraction : public UInteraction, public FExec
{
    DECLARE_CLASS(UUIInteraction, UInteraction, UGameViewportClient, 0xc, "Engine", "Engine")

    UBOOL PlayUISound(FName soundCueName, INT playerIndex); // 822f0740
    static INT GetPlayerIndex(INT controllerId); // 822f0450
    static INT GetPlayerIndex(const class ULocalPlayer* player); // 822f0548
    UBOOL InputChar(INT controllerId, TCHAR character) override; // 0xdc, 822f0b60
    void Tick(FLOAT deltaTime) override; // 0xd0, 822f1418
    UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed) override; // 0xd4, 822f0810
    UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) override; // 0xd8, 822f0850
    void Init() override; // 0xcc, 822f0260
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override; // 0x00 of FExec, 822f1468
    void InitializeGlobalDataStore(); // 822f01a0
    class UUISkin* LoadInitialSkin() const; // 822f1240
    void* VfTable_FGlobalDataStoreClientManager;
    class UClass* SceneClientClass;
    class UGameUISceneClient* SceneClient;
    FString UISkinName{NoInit};
    TArray<FName> UISoundCueNames{NoInit};
    class UDataStoreClient* DataStoreManager;
    TMap<class UClass*, struct FUIInputAliasClassMap*> WidgetInputAliasLookupTable{};
    BITFIELD bProcessInput : 1;
    BITFIELD bCaptureUnprocessedInput : 1;
    FLOAT UIJoystickDeadZone;
    FLOAT UIAxisMultiplier;
    FLOAT AxisRepeatDelay;
    TMap<FName, FUIAxisEmulationDefinition> AxisEmulationDefinitions{};
    FUIAxisEmulationData AxisInputEmulation[4]{};

    void execCreateScene(FFrame& Stack, RESULT_DECL);
    void execCreateTransientWidget(FFrame& Stack, RESULT_DECL);
    void execPlayUISound(FFrame& Stack, RESULT_DECL);
    void execGetDataStoreClient(FFrame& Stack, RESULT_DECL);
    void execGetPlayerControllerId(FFrame& Stack, RESULT_DECL);
    void execGetPlayerIndex(FFrame& Stack, RESULT_DECL);
    void execGetPlayerCount(FFrame& Stack, RESULT_DECL);
};

template <> inline constexpr size_t SuperAlignment<UUIObject, UUILabel> = alignof(void*);
class UUILabel : public UUIObject, public IUIDataStoreSubscriber, public IUIStringRenderer
{
    DECLARE_CLASS(UUILabel, UUIObject, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void SetValue(const FString& newText); // 822d4860
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) override; // 822d4858
    void ResolveFacePosition(BYTE face) override; // 822d48f8
    void Render_Widget(FCanvas* canvas) override; // 822d4948
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d4a38
    void RefreshFormatting() override; // 822d4b28
    void RefreshPosition() override; // 822d8648
    void SetTextAlignment(BYTE horizontal, BYTE vertical) override; // 822d4b50
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 822d4b80
    FString GetDataStoreBinding(INT bindingIndex) const override; // 822d4bf8
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822d4c30
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822d4c98
    void ClearBoundDataStores() override; // 822d4cc0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822d4dd8
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 0x144, 822d47b8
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

template <> inline constexpr size_t SuperAlignment<UUIButton, UUILabelButton> = alignof(void*);
class UUILabelButton : public UUIButton, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUILabelButton, UUIButton, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    virtual void SetTextAlignment(BYTE horizontal, BYTE vertical); // 0x1e4, 822d6858
    virtual class UUIStyle_Text* GetCaptionStyle(); // 0x1ec, 822d64a0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822d6138
    void PostEditChange(class UProperty* property) override; // 822ded08
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 822d6270
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) override; // 822d62d0
    void ResolveFacePosition(BYTE face) override; // 822d62e8
    void Render_Widget(FCanvas* canvas) override; // 822d6340
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822d6390
    void RefreshFormatting() override; // 822d6478
    void RefreshPosition() override;
    class UUIStyle_Image* GetBackgroundStyle() override; // 822d8ad8
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 822d6560
    FString GetDataStoreBinding(INT bindingIndex) const override;
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822d65d0
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822d6638
    void ClearBoundDataStores() override; // 822d6660
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822d6778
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

template <> inline constexpr size_t SuperAlignment<UUIObject, UUIList> = alignof(void*);
class UUIList : public UUIObject, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUIList, UUIObject, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    UBOOL CanSelectElement(INT elementIndex); // 8233f648
    UBOOL IsElementEnabled(INT elementIndex); // 8233f5d0
    virtual UBOOL SetTopIndex(INT newTopIndex, UBOOL bClampValue); // 0x1e4, 8233ecd0
    virtual UBOOL SetIndex(INT newIndex, UBOOL bClampValue, UBOOL bSkipNotification); // 0x1e0, 8233eb20
    virtual INT GetItemCount(); // 0x1dc, 8233e288
    UBOOL ScrollVertical(FLOAT positionChange, UBOOL bPositionMaxed); // 82340558
    void PostLoad() override; // 82341670
    virtual UBOOL MoveElement(INT elementIndex, INT moveCount); // 0x214, 8233e8b8
    INT GetTotalColumnCount() const;
    INT GetTotalRowCount() const;
    virtual FScriptInterface ResolveDataProvider(); // 0x1ec, 8233f6c0
    virtual UBOOL RefreshDataProvider(UBOOL bForce); // 0x1f0, 8233f770
    virtual UBOOL PopulateList(); // 0x1f4, 8233f868
    virtual INT AddElement(INT element, INT insertIndex = -1); // 0x1f8, 8233e350
    virtual INT RemoveElement(INT element); // 0x1fc, 8233e5a0
    virtual INT RemoveElementAtIndex(INT elementIndex); // 0x200, 8233e5f0
    virtual INT AddElements(const TArray<INT>& elements, INT insertIndex = -1); // 0x204, 8233e450
    virtual INT RemoveElements(const TArray<INT>& elements); // 0x208, 8233e6d8
    virtual void RemoveAllElements(); // 0x20c, 8233e800
    virtual UBOOL MoveElementByValue(INT element, INT moveCount); // 0x210, 8233e858
    virtual UBOOL SwapElementsByValue(INT elementA, INT elementB); // 0x218, 8233e9a8
    virtual UBOOL SwapElementsByIndex(INT indexA, INT indexB); // 0x21c, 8233ea10
    virtual INT FindItemIndex(INT element); // 0x220, 8233eae0
    virtual UBOOL CalculateHitCell(const FVector2D& point, FCellHitDetectionInfo& hit); // 0x224, 82340f28
    virtual UBOOL NavigateIndex(UBOOL bIncrement, UBOOL bFullPage, UBOOL bHorizontal); // 0x228, 8233ede8
    virtual void NotifySubmitSelection(INT playerIndex); // 0x22c, 8233f370
    void SetElementSelected(INT elementIndex, UBOOL bSelected); // 8233f0b8
    void NotifyIndexChanged(INT previousIndex, INT playerIndex); // 8233f1f0
    class UUIState* GetElementState(INT elementIndex); // 8233f4c0, the state the widget has for the element, or its own
    UBOOL ShouldDisplayDataBindings() const; // 82340208
    void SetupScrollbar(); // 82340310
    TArray<INT> GetSelectedItems() const; // 8233e290
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) override; // 8233fd50
    void ResolveFacePosition(BYTE face) override; // 8233fd68
    void Render_Widget(FCanvas* canvas) override; // 8233fe88
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 8233feb0
    void ToggleStyleDirtiness(UBOOL bDirty, class UUIState* state) override; // 82340040
    UBOOL UsesStyle(class UUIStyle* style) override; // 82340148
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 82340270
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 82340690
    void RefreshFormatting() override; // 82340770
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 823407c0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 82341238
    void PostEditChange(class UProperty* property) override; // 82341428
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 8233f960
    FString GetDataStoreBinding(INT bindingIndex) const override; // 8233f9d0
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 8233fa08
    void GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) override; // 8233fb30
    void ClearBoundDataStores() override; // 8233fb50
    UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 8233fca0
    void RefreshPosition() override { UUIScreenObject::RefreshPosition(); RefreshFormatting(); } // 0x178, 822d8648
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
    FScriptInterface DataProvider{};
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

    UBOOL SetNumericValue(FLOAT newValue); // 822e1988
    void DecrementValue(class UUINumericEditBoxButton* sender, INT playerIndex); // 822e18e0
    void IncrementValue(class UUINumericEditBoxButton* sender, INT playerIndex); // 822e1838
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 822e0c68
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 822e0fd0
    void ResolveFacePosition(BYTE face) override; // 822e1020
    UBOOL IsValidCharacter(TCHAR character) const override; // 822e10d8
    void PostEditChange(class UProperty* property) override; // 822e10e0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822e10e8
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822e11f0
    void NotifySubmitText(INT playerIndex) override; // 822e1468
    UBOOL ApplyTypedValue(); // 822e17a0
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822e1a88
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822e1ba8
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822e1bc8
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

    UBOOL ProcessInputAxis(const FInputEventParameters& event) override; // 822e1400
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822e1cb8
    void Render_Widget(FCanvas* canvas) override; // 822e1db0
    FScriptDelegate __OnButtonClicked__Delegate{NoInit};
    FScriptDelegate __OnButtonReleased__Delegate{NoInit};
    FScriptDelegate __OnButtonDragged__Delegate{NoInit};
};

template <> inline constexpr size_t SuperAlignment<UUIObject, UUIProgressBar> = alignof(void*);
class UUIProgressBar : public UUIObject, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUIProgressBar, UUIObject, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    FLOAT GetValue(UBOOL bPercentageValue); // 822de5d0
    UBOOL SetValue(FLOAT newValue, UBOOL bPercentageValue); // 822de4f0
    void SetBackgroundImage(class USurface* newImage); // 822df1c8
    void SetFillImage(class USurface* newImage); // 822de040
    void SetOverlayImage(class USurface* newImage); // 822de298
    void Render_Widget(FCanvas* canvas) override; // 822de630
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822de860
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822deab0
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822dec18
    void NotifyValueChanged(INT playerIndex) override; // 822ded10
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 822dedd0
    FString GetDataStoreBinding(INT bindingIndex) const override; // 822dee48
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822dee80
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822def80
    void ClearBoundDataStores() override; // 822defa0
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822df0f0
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

    UBOOL IsDockable() override { return 0; } // 0x160, 82790788
    virtual void AlignPanel(); // 0x1dc, 822d9aa0
    void ResolveFacePosition(BYTE face) override; // 822d9a30
    void PostEditChange(class UProperty* property) override; // 822d9af0
    BYTE RegionType;
    TArray<FLOAT> RegionPercentages{NoInit};
};

template <> inline constexpr size_t SuperAlignment<UUIScreenObject, UUIScene> = alignof(void*);
class UUIScene : public UUIScreenObject, public FCallbackEventDevice
{
    DECLARE_CLASS(UUIScene, UUIScreenObject, UObject, 0x0, "Engine", "Engine")

    UBOOL IsControlDown() const; // 822cd438
    class UUIScene* GetScene() override; // 0x110, 82482408
    FName GetTag() const override; // 0x114, 821726c0
    void RequestSceneUpdate(UBOOL bDockingStackChanged, UBOOL bPositionsChanged, UBOOL bNavLinksOutdated, UBOOL bWidgetStylesChanged) override; // 0x120, 82172738
    void RequestFormattingUpdate() override; // 0x124, 821727d0
    void UpdateScene() override; // 0x128, 822cf2c8
    void NotifyRemovedChild(class UUIScreenObject* widgetOwner, class UUIObject* oldChild) override; // 0x138, 822cf7c0
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 0x144, 822ce5f8
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 0x148, 822ce8b8
    INT NumResolvedFaces() override; // 0x164, 82172710
    UBOOL IsFaceResolved(BYTE face) override; // 0x168, 82172728
    void PreSave() override; // 0x14, 822d0400
    void PostRename() override; // 0x48, 822d02f0
    void PostDuplicate() override; // 0x4c, 822d0218
    void InitializePlayerTracking() override; // 0xd4, 822ce738
    void CreatePlayerData(INT playerIndex, class ULocalPlayer* addedPlayer) override; // 0xcc, 822ce790
    void RemovePlayerData(INT playerIndex, class ULocalPlayer* removedPlayer) override; // 0xd0, 822ce808
    void RefreshFormatting() override; // 0x17c, 822cf3d0
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 0x18c, 822d0068
    virtual class AWorldInfo* GetWorldInfo(); // 0x1a0, 822ce5e0
    virtual void NotifySceneActivated(UBOOL bInitialActivation); // 0x1a4, 822cf248
    virtual void Tick(FLOAT deltaTime); // 0x1a8, 822cf4a0
    void Send(DWORD type, class FViewport* viewport, DWORD message) override; // 822d0198, from FCallbackEventDevice
    using FCallbackEventDevice::Send;
    class USceneDataStore* GetSceneDataStore(); // 822ce8f8
    void LoadSceneDataValues(); // 822ce978
    void SaveSceneDataValues(UBOOL bUnbindSubscribers = 0); // 822cea48
    void UnbindSubscribers(); // 822ced08
    class UUIScene* GetPreviousScene(UBOOL bRequireMatchingPlayerOwner = 0); // 822ceed0
    void Activate(); // 822cefc0
    void Deactivate(); // 822cf0f0
    void RebuildDockingStack(); // 822cf4b0
    void ResolveScenePositions(); // 822cf600
    void RefreshWidgetStyles(); // 822cf6d8
    void SceneActivated(UBOOL bInitialActivation); // 822c89b0
    UBOOL SubscribeInputEvent(FName key, class UUIScreenObject* subscriber, INT playerIndex); // 822cf888
    UBOOL UnsubscribeInputEvent(FName key, class UUIScreenObject* subscriber, INT playerIndex); // 822cfaa0
    UBOOL GetInputEventSubscribers(FName key, INT playerIndex, FInputEventSubscription** subscription); // 822cfb90
    UBOOL PreprocessInput(INT controllerId, DWORD& inputMode, INT& playerIndex); // 822cfc00
    UBOOL InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed); // 822cfce8
    UBOOL InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime); // 822cfe48
    UBOOL InputChar(INT controllerId, TCHAR character); // 822cff70
    class UUIDataStore* ResolveDataStore(FName dataStoreTag, class ULocalPlayer* playerOwner = nullptr); // 822d0110
    FString GetWidgetPathName() override { return SceneTag.ToString(); } // 0x118, 821726d8
    FName SceneTag{NoInit};
    class UUISceneClient* SceneClient;
    class USceneDataStore* SceneData;
    class ULocalPlayer* PlayerOwner;
    TArray<FUIDockingNode> DockingStack{NoInit};
    TArray<class UUIObject*> RenderStack{NoInit};
    TMap<FName, TArray<FInputEventSubscription>> InputSubscriptions{};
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

    void SetNudgeSizePixels(INT nudgePixels); // 822dc9f0
    void SetMarkerPosition(FLOAT positionPercentage); // 822dc968
    FLOAT GetScrollZoneExtent(); // 822db000
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 822db350
    void SetBackgroundImage(class USurface* newImage); // 822dd450
    void Render_Widget(FCanvas* canvas) override; // 822db498
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 822db570
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822db5b0
    void RefreshFormatting() override; // 822db640
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822db650
    INT LimitMarkerMovement(INT pixels); // 822db850
    void ScrollMarker(INT pixels); // 822dbf88
    void SetMarkerSize(FLOAT sizePercentage); // 822dc910
    void UpdateMarkerPosition(); // 822dca78
    void UpdateMarkerSize(); // 822dcf10
    void DragMarker(); // 822dd030
    void SetMousePosition(const FIntPoint& position);
    void ScrollPage(); // 822dd340
    void ResolveFacePosition(BYTE face) override; // 822dd548
    void SetupDocking(UBOOL bAlways); // 822dd608
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822ddbb8
    void PostEditChangeChain(FEditPropertyChain& chain) override; // 822ddc78
    void PostEditChange(class UProperty* property) override; // 822dddc8
    void EnableCornerPadding(UBOOL bEnable);
    void RefreshPosition() override { UUIScreenObject::RefreshPosition(); RefreshFormatting(); } // 0x178, 822d8648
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

    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override {} // 0x148, 82482408
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 822d9b40
    void ResolveFacePosition(BYTE face) override; // 822d9cb0
    void Render_Widget(FCanvas* canvas) override; // 822d9d00
    void PostRender_Widget(FCanvas* canvas) override; // 822d9e30
    INT InsertChild(class UUIObject* newChild, INT insertIndex, UBOOL bRenameExisting) override; // 822d9f38
    void NotifyAddedChild(class UUIScreenObject* widgetOwner, class UUIObject* newChild) override; // 822d9f80
    void NotifyRemovedChild(class UUIScreenObject* widgetOwner, class UUIObject* oldChild) override; // 822da000
    void RefreshFormatting() override; // 822da068
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822da078
    void SetBackgroundImage(class USurface* newImage); // 822da080
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822da190
    void ResolveRegion(); // 822da290
    void UpdateScrollbars(); // 822da7e0
    void ScrollRegion(FLOAT positionChange, BYTE orientation, UBOOL bPositionMaxed); // 822daca8
    FLOAT GetScrollDistance(BYTE orientation, FLOAT positionChange, UBOOL bPositionMaxed); // 822dae28
    void RefreshPosition() override { UUIScreenObject::RefreshPosition(); RefreshFormatting(); } // 0x178, 822d8648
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

template <> inline constexpr size_t SuperAlignment<USequence, UUISequence> = alignof(void*);
class UUISequence : public USequence, public IUIEventContainer
{
    DECLARE_CLASS(UUISequence, USequence, UObject, 0x0, "Engine", "Engine")

    void Activated() override {} // 0x10c, 82482408
    UObject* GetUObjectInterface() override { return this; }
    class UUIScreenObject* GetOwner(); // 82337fe0
    void CreateLogFile() override; // 0x13c, 82337d48
    void GetUIEvents(TArray<class UUIEvent*>& events, class UClass* limitClass = nullptr) override; // 82338030
    UBOOL CalculateSequenceLoadFlags(); // 823383b0
    UBOOL AddSequenceObject(class USequenceObject* object, UBOOL bRecurse = 0) override; // 0x128, 82338170
    void RemoveSequenceObject(class USequenceObject* object) override; // 0x12c, 823382b8
    void RemoveSequenceObjects(const TArray<class USequenceObject*>& objects) override; // 82338360
    void InitializeSequence() override; // 0x138, 82337cd0
    virtual UBOOL AddNestedUISequence(class UUISequence* sequence); // 0x150, 82337e68
    virtual UBOOL RemoveNestedUISequence(class UUISequence* sequence); // 0x154, 82337f30
    virtual UBOOL IsStandaloneSequenceOp(class USequenceObject* object); // 0x158, 82338368
    UBOOL IsUsedByStandaloneOp(class USequenceObject* object); // 823386d8
    void PostEditImport() override { ParentSequence = nullptr; } // 0x64, 82337cc0
    FString GetEdHelperClassName() const override { return TEXT("UnrealEd.UISequenceHelper"); } // 823352b8
    TArray<class UUIEvent*> UIEvents{};

    void execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL);
    void execRemoveSequenceObject(FFrame& Stack, RESULT_DECL);
    void execAddSequenceObject(FFrame& Stack, RESULT_DECL);
    void execGetUIEvents(FFrame& Stack, RESULT_DECL);
    void execGetOwner(FFrame& Stack, RESULT_DECL);
};

template <> inline constexpr size_t SuperAlignment<UUIObject, UUISlider> = alignof(void*);
class UUISlider : public UUIObject, public IUIDataStorePublisher
{
    DECLARE_CLASS(UUISlider, UUIObject, UObject, 0x0, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    FLOAT GetValue(UBOOL bPercentageValue); // 822de5d0
    UBOOL SetValue(FLOAT newValue, UBOOL bPercentageValue); // 822df770
    void PostLoad() override; // 822e0ba0
    void SetBackgroundImage(class USurface* newImage);
    void SetBarImage(class USurface* newImage); // 822df2c0
    void SetMarkerImage(class USurface* newImage); // 822df518
    FLOAT GetMarkerPosition(); // 822df828
    UBOOL GetCursorPosition(FLOAT& part); // 822df968
    void NotifyValueChanged(INT playerIndex) override; // 822dfa88
    UBOOL AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) override; // 822deaa8
    void SetDataStoreBinding(const FString& markupText, INT bindingIndex) override; // 822dfb48
    FString GetDataStoreBinding(INT bindingIndex) const override; // 822dfbc0
    UBOOL RefreshSubscriberValue(INT bindingIndex) override; // 822dfbf8
    void GetBoundDataStores(TArray<class UUIDataStore*>& boundDataStores) override; // 822dfd18
    void ClearBoundDataStores() override; // 822dfd38
    UBOOL SaveSubscriberValue(TArray<class UUIDataStore*>& boundDataStores, INT bindingIndex) override; // 822dfe88
    void OnStyleResolved(class UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged) override; // 822dff60
    UBOOL SetResourceProperty(class UProperty* property, class UObject*& resource) override; // 822e0280
    void PostEditChangeChain(FEditPropertyChain& chain) override;
    void Initialize(class UUIScene* scene, class UUIObject* owner) override; // 822e03e8
    void ResolveFacePosition(BYTE face) override; // 822e0448
    void Render_Widget(FCanvas* canvas) override; // 822e04a0
    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822e0768
    UBOOL ProcessInputAxis(const FInputEventParameters& event) override; // 822e0a88
    void GetSupportedUIActionKeyNames(TArray<FName>& keyNames) override; // 822e0b30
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

template <> inline constexpr size_t SuperAlignment<UUIRoot, UUIState> = alignof(void*);
class UUIState : public UUIRoot, public IUIEventContainer
{
    DECLARE_CLASS(UUIState, UUIRoot, UObject, 0x1, "Engine", "Engine")

    UObject* GetUObjectInterface() override { return this; }
    void PostLoad() override; // 822f7118
    virtual UBOOL ActivateState(class UUIScreenObject* target, INT playerIndex); // 0xd4, 822f72d0
    virtual UBOOL DeactivateState(class UUIScreenObject* target, INT playerIndex); // 0xd8, 822f7470
    virtual void Created(); // 0xcc, 822f6f88
    virtual void CreateStateSequence(FName sequenceName = NAME_None); // 0xd0, 822f6fd0
    virtual void OnActivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPushed); // 0xdc, 822f75c8
    virtual void OnDeactivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPopped); // 0xe0, 822f7680
    virtual void AddInputAction(const FInputKeyAction& action); // 0xe4, 822f7788
    virtual void RemoveInputAction(const FInputKeyAction& action); // 0xe8, 822f7828
    void GetUIEvents(TArray<class UUIEvent*>& events, class UClass* limitClass = nullptr) override; // 822f7880
    UBOOL AddSequenceObject(class USequenceObject* object, UBOOL bRecurse = 0) override; // 822f78a8
    void RemoveSequenceObject(class USequenceObject* object) override; // 822f78e0
    void RemoveSequenceObjects(const TArray<class USequenceObject*>& objects) override; // 822f7908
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

    void OnActivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPushed) override; // 0xdc, 822f7920
    void OnDeactivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPopped) override; // 0xe0, 822f7978
};

class UUIState_Disabled : public UUIState
{
    DECLARE_CLASS(UUIState_Disabled, UUIState, UObject, 0x0, "Engine", "Engine")

    void OnActivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPushed) override; // 0xdc, 822f7b30
};

class UUIState_Enabled : public UUIState
{
    DECLARE_CLASS(UUIState_Enabled, UUIState, UObject, 0x0, "Engine", "Engine")

    void OnActivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPushed) override; // 0xdc, 822f7bc0
};

class UUIState_Focused : public UUIState
{
    DECLARE_CLASS(UUIState_Focused, UUIState, UObject, 0x0, "Engine", "Engine")

    void OnActivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPushed) override; // 0xdc, 822f79e8
    void OnDeactivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPopped) override; // 0xe0, 822f7a90
};

class UUIState_Pressed : public UUIState
{
    DECLARE_CLASS(UUIState_Pressed, UUIState, UObject, 0x0, "Engine", "Engine")

    void OnActivate(class UUIScreenObject* target, INT playerIndex, UBOOL bPushed) override; // 0xdc, 822f7ae0
};

class UUIStateSequence : public UUISequence
{
    DECLARE_CLASS(UUIStateSequence, UUISequence, UObject, 0x0, "Engine", "Engine")

    class UUIState* GetOwnerState(); // 82338820
    UBOOL QueueSequenceOp(class USequenceOp* op, UBOOL bPushTop) override; // 0x130, 82338968
    UBOOL ReferencesSequenceObject(class USequenceObject* object, TArray<class USequenceObject*>* referencers = nullptr) override; // 0x148, 82338a08
    UBOOL IsStandaloneSequenceOp(class USequenceObject* object) override; // 0x158, 82338990
    UBOOL IsStateInputAction(class UUIAction* action); // 823388b0
    void PreSave() override; // 0x14, 82338a90

    void execGetOwnerState(FFrame& Stack, RESULT_DECL);
};

class UUIStringRenderer : public UInterface
{
    DECLARE_CLASS(UUIStringRenderer, UInterface, UObject, 0x4001, "Engine", "Engine")

};

class UUIStyle : public UUIRoot
{
    DECLARE_CLASS(UUIStyle, UUIRoot, UUISkin, 0x0, "Engine", "Engine")

    class UUIStyle_Data* GetStyleForStateByClass(class UClass* stateClass); // 823608c0
    void Serialize(FArchive& ar) override;
    void PostLoad() override; // 82360410
    class UUIStyle_Data* GetStyleForState(class UUIState* state) const; // 82360768
    void ReloadStyle(UObject* style, UObject* archetype); // 823606d0
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 0xa0, 823601c0
    class UUIStyle_Data* AddNewState(class UUIState* state); // 82360978
    UBOOL IsDirty(class UUIState* state = nullptr) const; // 82360b80
    UBOOL IsReferencingStyle(const UUIStyle* style) const; // 82360c98
    UBOOL IsDefaultStyle() const; // 82360d38
    FSTYLE_ID StyleID;
    FName StyleTag{NoInit};
    FString StyleName{NoInit};
    class UClass* StyleDataClass;
    TMap<class UUIState*, class UUIStyle_Data*> StateDataMap{};

    void execGetStyleForStateByClass(FFrame& Stack, RESULT_DECL);
    void execGetStyleForState(FFrame& Stack, RESULT_DECL);
};

class UUIStyle_Image : public UUIStyle_Data
{
    DECLARE_CLASS(UUIStyle_Image, UUIStyle_Data, UObject, 0x0, "Engine", "Engine")

    UBOOL MatchesStyleData(class UUIStyle_Data* other) const override; // 0xe0, 82360fd0
    class USurface* DefaultImage;
    FTextureCoordinates Coordinates;
    FUIImageAdjustmentData AdjustmentType[2];
};

class UUIStyle_Text : public UUIStyle_Data
{
    DECLARE_CLASS(UUIStyle_Text, UUIStyle_Data, UObject, 0x0, "Engine", "Engine")

    void ValidateStyleData() override; // 0xd4, 82360f80
    UBOOL MatchesStyleData(class UUIStyle_Data* other) const override; // 0xe0, 82360eb0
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

    UBOOL ProcessInputKey(const FInputEventParameters& event) override; // 822d7490
};

class AVolumePathNode : public APathNode
{
    DECLARE_CLASS(AVolumePathNode, APathNode, UObject, 0x0, "Engine", "Engine")

    UBOOL ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest) override; // 0x210, 823aef18
    UBOOL CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance) override; // 0x2b8, 823aef10
    void AddReachSpecs(AScout* scout, UBOOL bOnlyChanged = 0) override; // 0x28c, 823ae638
    UBOOL CanPrunePath(INT index) override; // 0x298, 823aefa0
    void ReviewPath(APawn* scout) override {} // 0x2a0, 82482408
    void InitForPathFinding() override; // 0x290, 823adf78
    UBOOL ShouldBeBased() override { return 0; } // 0x29c, 82790788
};

class UWallTransReachSpec : public UForcedReachSpec
{
    DECLARE_CLASS(UWallTransReachSpec, UForcedReachSpec, UObject, 0x0, "Engine", "Engine")

    INT CostFor(APawn* p) override; // 0xc8, 823b4018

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
    void SetVolumes() override {} // 0x174, 82482408
    void NotifyMatchStarted(UBOOL bShouldActivateLevelStartupEvents, UBOOL bShouldActivateLevelBeginningEvents, UBOOL bShouldActivateLevelLoadedEvents); // 823a2208
    class APostProcessVolume* GetPostProcessSettings(const FVector& viewLocation, FPostProcessSettings& settings); // 823a22b8
    class AReverbVolume* GetReverbSettings(const FVector& viewLocation, FReverbSettings& settings); // 823a23a8
    void CheckForErrors() override; // 0x21c, 823b1dd0
    void PostEditChange(UProperty* property) override; // 0x44, 823a1f18
    INT* GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, class UPackageMap* map, class UActorChannel* channel) override; // 0xe4, 8231bc10
    virtual void SetStandbyCheatDetection(UBOOL bShouldEnable, FLOAT standbyTimeout); // 0x290, 82379428
    void CommitMapChange(UBOOL bShouldSkipLevelStartupEvent, UBOOL bShouldSkipLevelBeginningEvent); // 823783f8
    void SeamlessTravel(const FString& URL); // 823793a8
    virtual FString GetAddressURL(); // 0x28c, 8236a2d0
    virtual FString GetLocalURL(); // 0x288, 8236a290
    void PostLoad() override;
    void SetMapNeedsLightingFullyRebuilt();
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
