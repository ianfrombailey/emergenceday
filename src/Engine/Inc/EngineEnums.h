// script enums of Engine's native classes. written by tools/gen_enums.py, do not edit.
#pragma once

// Actor
enum EDoubleClickDir
{
    DCLICK_None = 0,
    DCLICK_Left = 1,
    DCLICK_Right = 2,
    DCLICK_Forward = 3,
    DCLICK_Back = 4,
    DCLICK_Active = 5,
    DCLICK_Done = 6,
    DCLICK_MAX = 7,
};

// Actor
enum ENetRole
{
    ROLE_None = 0,
    ROLE_SimulatedProxy = 1,
    ROLE_AutonomousProxy = 2,
    ROLE_Authority = 3,
    ROLE_MAX = 4,
};

// Actor
enum EPhysics
{
    PHYS_None = 0,
    PHYS_Walking = 1,
    PHYS_Falling = 2,
    PHYS_Swimming = 3,
    PHYS_Flying = 4,
    PHYS_Rotating = 5,
    PHYS_Projectile = 6,
    PHYS_Interpolating = 7,
    PHYS_Spider = 8,
    PHYS_Ladder = 9,
    PHYS_RigidBody = 10,
    PHYS_Unused = 11,
    PHYS_MAX = 12,
};

// Actor
enum ETravelType
{
    TRAVEL_Absolute = 0,
    TRAVEL_Partial = 1,
    TRAVEL_Relative = 2,
    TRAVEL_MAX = 3,
};

// AnimNode
enum ESliderType
{
    ST_1D = 0,
    ST_2D = 1,
    ST_MAX = 2,
};

// AnimNodeAimOffset
enum EAnimAimDir
{
    ANIMAIM_LEFTUP = 0,
    ANIMAIM_CENTERUP = 1,
    ANIMAIM_RIGHTUP = 2,
    ANIMAIM_LEFTCENTER = 3,
    ANIMAIM_CENTERCENTER = 4,
    ANIMAIM_RIGHTCENTER = 5,
    ANIMAIM_LEFTDOWN = 6,
    ANIMAIM_CENTERDOWN = 7,
    ANIMAIM_RIGHTDOWN = 8,
    ANIMAIM_MAX = 9,
};

// AnimNodeBlendByBase
enum EBaseBlendType
{
    BBT_ByActorTag = 0,
    BBT_ByActorClass = 1,
    BBT_MAX = 2,
};

// AnimNodeSequence
enum ERootBoneAxis
{
    RBA_Default = 0,
    RBA_Discard = 1,
    RBA_Translate = 2,
    RBA_MAX = 3,
};

// AnimNodeSequence
enum ERootRotationOption
{
    RRO_Default = 0,
    RRO_Discard = 1,
    RRO_Extract = 2,
    RRO_MAX = 3,
};

// AnimSequence
enum AnimationCompressionFormat
{
    ACF_None = 0,
    ACF_Float96NoW = 1,
    ACF_Fixed48NoW = 2,
    ACF_IntervalFixed32NoW = 3,
    ACF_Fixed32NoW = 4,
    ACF_Float32NoW = 5,
    ACF_MAX = 6,
};

// AudioDevice
enum ESoundMode
{
    SOUNDMODE_NORMAL = 0,
    SOUNDMODE_DYING = 1,
    SOUNDMODE_DEATH = 2,
    SOUNDMODE_GRENADE = 3,
    SOUNDMODE_COVER = 4,
    SOUNDMODE_ROADIE_RUN = 5,
    SOUNDMODE_TACCOM = 6,
    SOUNDMODE_MAX = 7,
};

// Brush
enum ECsgOper
{
    CSG_Active = 0,
    CSG_Add = 1,
    CSG_Subtract = 2,
    CSG_Intersect = 3,
    CSG_Deintersect = 4,
    CSG_MAX = 5,
};

// CoverGroup
enum ECoverGroupFillAction
{
    CGFA_Overwrite = 0,
    CGFA_Add = 1,
    CGFA_Remove = 2,
    CGFA_Clear = 3,
    CGFA_Cylinder = 4,
    CGFA_MAX = 5,
};

// CoverLink
enum ECoverAction
{
    CA_Default = 0,
    CA_BlindLeft = 1,
    CA_BlindRight = 2,
    CA_LeanLeft = 3,
    CA_LeanRight = 4,
    CA_StepLeft = 5,
    CA_StepRight = 6,
    CA_PopUp = 7,
    CA_BlindUp = 8,
    CA_PeekLeft = 9,
    CA_PeekRight = 10,
    CA_PeekUp = 11,
    CA_MAX = 12,
};

// CoverLink
enum ECoverDirection
{
    CD_Default = 0,
    CD_Left = 1,
    CD_Right = 2,
    CD_Up = 3,
    CD_MAX = 4,
};

// CoverLink
enum ECoverType
{
    CT_None = 0,
    CT_Standing = 1,
    CT_MidLevel = 2,
    CT_MAX = 3,
};

// DOFEffect
enum EFocusType
{
    FOCUS_Distance = 0,
    FOCUS_Position = 1,
    FOCUS_MAX = 2,
};

// DecalComponent
enum EFilterMode
{
    FM_None = 0,
    FM_Ignore = 1,
    FM_Affect = 2,
    FM_MAX = 3,
};

// DistributionFloatParameterBase
enum DistributionParamMode
{
    DPM_Normal = 0,
    DPM_Abs = 1,
    DPM_Direct = 2,
    DPM_MAX = 3,
};

// DoorMarker
enum EDoorType
{
    DOOR_Shoot = 0,
    DOOR_Touch = 1,
    DOOR_MAX = 2,
};

// Engine
enum ETransitionType
{
    TT_None = 0,
    TT_Paused = 1,
    TT_Loading = 2,
    TT_Saving = 3,
    TT_Connecting = 4,
    TT_Precaching = 5,
    TT_MAX = 6,
};

// FileWriter
enum FWFileType
{
    FWFT_Log = 0,
    FWFT_Stats = 1,
    FWFT_HTML = 2,
    FWFT_User = 3,
    FWFT_Debug = 4,
    FWFT_MAX = 5,
};

// ForceFeedbackWaveform
enum EWaveformFunction
{
    WF_Constant = 0,
    WF_LinearIncreasing = 1,
    WF_LinearDecreasing = 2,
    WF_Sin0to90 = 3,
    WF_Sin90to180 = 4,
    WF_Sin0to180 = 5,
    WF_Noise = 6,
    WF_MAX = 7,
};

// GameReplicationInfo
enum ECarriedObjectState
{
    COS_Home = 0,
    COS_HeldFriendly = 1,
    COS_HeldEnemy = 2,
    COS_Down = 3,
    COS_MAX = 4,
};

// GameViewportClient
enum ESafeZoneType
{
    eSZ_TOP = 0,
    eSZ_BOTTOM = 1,
    eSZ_LEFT = 2,
    eSZ_RIGHT = 3,
    eSZ_MAX = 4,
};

// GameViewportClient
enum ESplitScreenType
{
    eSST_NONE = 0,
    eSST_2P_HORIZONTAL = 1,
    eSST_2P_VERTICAL = 2,
    eSST_3P_FAVOR_TOP = 3,
    eSST_3P_FAVOR_BOTTOM = 4,
    eSST_4P = 5,
    eSST_COUNT = 6,
    eSST_NOVALUE = 7,
    eSST_MAX = 8,
};

// InterpTrackMove
enum EInterpTrackMoveFrame
{
    IMF_World = 0,
    IMF_RelativeToInitial = 1,
    IMF_MAX = 2,
};

// InterpTrackMove
enum EInterpTrackMoveRotMode
{
    IMR_Keyframed = 0,
    IMR_LookAtGroup = 1,
    IMR_MAX = 2,
};

// LevelStreamingVolume
enum EStreamingVolumeUsage
{
    SVB_Loading = 0,
    SVB_LoadingAndVisibility = 1,
    SVB_VisibilityBlockingOnLoad = 2,
    SVB_BlockingOnLoad = 3,
    SVB_LoadingNotVisible = 4,
    SVB_MAX = 5,
};

// LightComponent
enum ELightAffectsClassification
{
    LAC_USER_SELECTED = 0,
    LAC_DYNAMIC_AFFECTING = 1,
    LAC_STATIC_AFFECTING = 2,
    LAC_DYNAMIC_AND_STATIC_AFFECTING = 3,
    LAC_MAX = 4,
};

// LightComponent
enum ELightShadowMode
{
    LightShadow_Normal = 0,
    LightShadow_Modulate = 1,
    LightShadow_MAX = 2,
};

// LightComponent
enum EShadowProjectionTechnique
{
    ShadowProjTech_Default = 0,
    ShadowProjTech_PCF = 1,
    ShadowProjTech_VSM = 2,
    ShadowProjTech_BPCF_Low = 3,
    ShadowProjTech_BPCF_Medium = 4,
    ShadowProjTech_BPCF_High = 5,
    ShadowProjTech_MAX = 6,
};

// Material
enum EBlendMode
{
    BLEND_Opaque = 0,
    BLEND_Masked = 1,
    BLEND_Translucent = 2,
    BLEND_Additive = 3,
    BLEND_Modulate = 4,
    BLEND_MAX = 5,
};

// Material
enum EMaterialLightingModel
{
    MLM_Phong = 0,
    MLM_NonDirectional = 1,
    MLM_Unlit = 2,
    MLM_SHPRT = 3,
    MLM_Custom = 4,
    MLM_MAX = 5,
};

// MaterialExpressionSceneTexture
enum ESceneTextureType
{
    SceneTex_Lighting = 0,
    SceneTex_MAX = 1,
};

// MaterialExpressionTransform
enum EMaterialVectorCoordTransform
{
    TRANSFORM_World = 0,
    TRANSFORM_View = 1,
    TRANSFORM_Local = 2,
    TRANSFORM_MAX = 3,
};

// OnlineProfileSettings
enum EOnlineProfileAsyncState
{
    OPAS_None = 0,
    OPAS_Read = 1,
    OPAS_Write = 2,
    OPAS_MAX = 3,
};

// OnlineProfileSettings
enum EOnlineProfilePropertyOwner
{
    OPPO_None = 0,
    OPPO_OnlineService = 1,
    OPPO_Game = 2,
    OPPO_MAX = 3,
};

// OnlineProfileSettings
enum EProfileAutoAimOptions
{
    PAAO_Off = 0,
    PAAO_On = 1,
    PAAO_MAX = 2,
};

// OnlineProfileSettings
enum EProfileAutoCenterOptions
{
    PACO_Off = 0,
    PACO_On = 1,
    PACO_MAX = 2,
};

// OnlineProfileSettings
enum EProfileControllerSensitivityOptions
{
    PCSO_Medium = 0,
    PCSO_Low = 1,
    PCSO_High = 2,
    PCSO_MAX = 3,
};

// OnlineProfileSettings
enum EProfileControllerVibrationToggleOptions
{
    PCVTO_Off = 0,
    PCVTO_IgnoreThis = 1,
    PCVTO_IgnoreThis2 = 2,
    PCVTO_On = 3,
    PCVTO_MAX = 4,
};

// OnlineProfileSettings
enum EProfileDifficultyOptions
{
    PDO_Normal = 0,
    PDO_Easy = 1,
    PDO_Hard = 2,
    PDO_MAX = 3,
};

// OnlineProfileSettings
enum EProfileMovementControlOptions
{
    PMCO_L_Thumbstick = 0,
    PMCO_R_Thumbstick = 1,
    PMCO_MAX = 2,
};

// OnlineProfileSettings
enum EProfilePreferredColorOptions
{
    PPCO_None = 0,
    PPCO_Black = 1,
    PPCO_White = 2,
    PPCO_Yellow = 3,
    PPCO_Orange = 4,
    PPCO_Pink = 5,
    PPCO_Red = 6,
    PPCO_Purple = 7,
    PPCO_Blue = 8,
    PPCO_Green = 9,
    PPCO_Brown = 10,
    PPCO_Silver = 11,
    PPCO_MAX = 12,
};

// OnlineProfileSettings
enum EProfileRaceAcceleratorControlOptions
{
    PRACO_Trigger = 0,
    PRACO_Button = 1,
    PRACO_MAX = 2,
};

// OnlineProfileSettings
enum EProfileRaceBrakeControlOptions
{
    PRBCO_Trigger = 0,
    PRBCO_Button = 1,
    PRBCO_MAX = 2,
};

// OnlineProfileSettings
enum EProfileRaceCameraLocationOptions
{
    PRCLO_Behind = 0,
    PRCLO_Front = 1,
    PRCLO_Inside = 2,
    PRCLO_MAX = 3,
};

// OnlineProfileSettings
enum EProfileRaceTransmissionOptions
{
    PRTO_Auto = 0,
    PRTO_Manual = 1,
    PRTO_MAX = 2,
};

// OnlineProfileSettings
enum EProfileSettingID
{
    PSI_Unknown = 0,
    PSI_ControllerVibration = 1,
    PSI_YInversion = 2,
    PSI_GamerCred = 3,
    PSI_GamerRep = 4,
    PSI_VoiceMuted = 5,
    PSI_VoiceThruSpeakers = 6,
    PSI_VoiceVolume = 7,
    PSI_GamerPictureKey = 8,
    PSI_GamerMotto = 9,
    PSI_GamerTitlesPlayed = 10,
    PSI_GamerAchievementsEarned = 11,
    PSI_GameDifficulty = 12,
    PSI_ControllerSensitivity = 13,
    PSI_PreferredColor1 = 14,
    PSI_PreferredColor2 = 15,
    PSI_AutoAim = 16,
    PSI_AutoCenter = 17,
    PSI_MovementControl = 18,
    PSI_RaceTransmission = 19,
    PSI_RaceCameraLocation = 20,
    PSI_RaceBrakeControl = 21,
    PSI_RaceAcceleratorControl = 22,
    PSI_GameCredEarned = 23,
    PSI_GameAchievementsEarned = 24,
    PSI_ProfileVersionNum = 25,
    PSI_MAX = 26,
};

// OnlineProfileSettings
enum EProfileVoiceThruSpeakersOptions
{
    PVTSO_Off = 0,
    PVTSO_On = 1,
    PVTSO_Both = 2,
    PVTSO_MAX = 3,
};

// OnlineProfileSettings
enum EProfileYInversionOptions
{
    PYIO_Off = 0,
    PYIO_On = 1,
    PYIO_MAX = 2,
};

// OnlineProfileSettings
enum EValueMappingType
{
    VMT_IdMapped = 0,
    VMT_StringValue = 1,
    VMT_MAX = 2,
};

// OnlineSubsystem
enum EFeaturePrivilegeLevel
{
    FPL_Disabled = 0,
    FPL_EnabledFriendsOnly = 1,
    FPL_Enabled = 2,
    FPL_MAX = 3,
};

// OnlineSubsystem
enum ELoginStatus
{
    LS_NotLoggedIn = 0,
    LS_UsingLocalProfile = 1,
    LS_LoggedIn = 2,
    LS_MAX = 3,
};

// OnlineSubsystem
enum ENATType
{
    NAT_Unknown = 0,
    NAT_Open = 1,
    NAT_Moderate = 2,
    NAT_Strict = 3,
    NAT_MAX = 4,
};

// OnlineSubsystem
enum ENetworkNotificationPosition
{
    NNP_TopLeft = 0,
    NNP_TopCenter = 1,
    NNP_TopRight = 2,
    NNP_CenterLeft = 3,
    NNP_Center = 4,
    NNP_CenterRight = 5,
    NNP_BottomLeft = 6,
    NNP_BottomCenter = 7,
    NNP_BottomRight = 8,
    NNP_MAX = 9,
};

// OnlineSubsystem
enum EOnlineEnumerationReadState
{
    OERS_NotStarted = 0,
    OERS_InProgress = 1,
    OERS_Done = 2,
    OERS_Failed = 3,
    OERS_MAX = 4,
};

// OnlineSubsystem
enum EOnlineGameState
{
    OGS_NoSession = 0,
    OGS_Pending = 1,
    OGS_InProgress = 2,
    OGS_Ending = 3,
    OGS_Ended = 4,
    OGS_MAX = 5,
};

// OnlineSubsystem
enum EOnlineServerConnectionStatus
{
    OSCS_NotConnected = 0,
    OSCS_Connected = 1,
    OSCS_ConnectionDropped = 2,
    OSCS_NoNetworkConnection = 3,
    OSCS_ServiceUnavailable = 4,
    OSCS_UpdateRequired = 5,
    OSCS_ServersTooBusy = 6,
    OSCS_DuplicateLoginDetected = 7,
    OSCS_InvalidUser = 8,
    OSCS_MAX = 9,
};

// ParticleEmitter
enum EEmitterRenderMode
{
    ERM_Normal = 0,
    ERM_Point = 1,
    ERM_Cross = 2,
    ERM_None = 3,
    ERM_MAX = 4,
};

// ParticleEmitter
enum EParticleBurstMethod
{
    EPBM_Instant = 0,
    EPBM_Interpolated = 1,
    EPBM_MAX = 2,
};

// ParticleEmitter
enum EParticleSubUVInterpMethod
{
    PSUVIM_None = 0,
    PSUVIM_Linear = 1,
    PSUVIM_Linear_Blend = 2,
    PSUVIM_Random = 3,
    PSUVIM_Random_Blend = 4,
    PSUVIM_MAX = 5,
};

// ParticleModule
enum EModuleType
{
    EPMT_General = 0,
    EPMT_TypeData = 1,
    EPMT_Beam = 2,
    EPMT_Trail = 3,
    EPMT_MAX = 4,
};

// ParticleModule
enum EParticleSourceSelectionMethod
{
    EPSSM_Random = 0,
    EPSSM_Sequential = 1,
    EPSSM_MAX = 2,
};

// ParticleModuleAttractorParticle
enum EAttractorParticleSelectionMethod
{
    EAPSM_Random = 0,
    EAPSM_Sequential = 1,
    EAPSM_MAX = 2,
};

// ParticleModuleBeamBase
enum Beam2SourceTargetMethod
{
    PEB2STM_Default = 0,
    PEB2STM_UserSet = 1,
    PEB2STM_Emitter = 2,
    PEB2STM_Particle = 3,
    PEB2STM_Actor = 4,
    PEB2STM_MAX = 5,
};

// ParticleModuleBeamBase
enum Beam2SourceTargetTangentMethod
{
    PEB2STTM_Direct = 0,
    PEB2STTM_UserSet = 1,
    PEB2STTM_Distribution = 2,
    PEB2STTM_Emitter = 3,
    PEB2STTM_MAX = 4,
};

// ParticleModuleCollision
enum EParticleCollisionComplete
{
    EPCC_Kill = 0,
    EPCC_Freeze = 1,
    EPCC_HaltCollisions = 2,
    EPCC_FreezeTranslation = 3,
    EPCC_FreezeRotation = 4,
    EPCC_FreezeMovement = 5,
    EPCC_MAX = 6,
};

// ParticleModuleLocationEmitter
enum ELocationEmitterSelectionMethod
{
    ELESM_Random = 0,
    ELESM_Sequential = 1,
    ELESM_MAX = 2,
};

// ParticleModuleLocationPrimitiveCylinder
enum CylinderHeightAxis
{
    PMLPC_HEIGHTAXIS_X = 0,
    PMLPC_HEIGHTAXIS_Y = 1,
    PMLPC_HEIGHTAXIS_Z = 2,
    PMLPC_HEIGHTAXIS_MAX = 3,
};

// ParticleModuleOrientationAxisLock
enum EParticleAxisLock
{
    EPAL_NONE = 0,
    EPAL_X = 1,
    EPAL_Y = 2,
    EPAL_Z = 3,
    EPAL_NEGATIVE_X = 4,
    EPAL_NEGATIVE_Y = 5,
    EPAL_NEGATIVE_Z = 6,
    EPAL_MAX = 7,
};

// ParticleModuleTrailSource
enum ETrail2SourceMethod
{
    PET2SRCM_Default = 0,
    PET2SRCM_Particle = 1,
    PET2SRCM_Actor = 2,
    PET2SRCM_MAX = 3,
};

// ParticleModuleTrailSpawn
enum ETrail2SpawnMethod
{
    PET2SM_Emitter = 0,
    PET2SM_Velocity = 1,
    PET2SM_Distance = 2,
    PET2SM_MAX = 3,
};

// ParticleModuleTrailTaper
enum ETrailTaperMethod
{
    PETTM_None = 0,
    PETTM_Full = 1,
    PETTM_Partial = 2,
    PETTM_MAX = 3,
};

// ParticleModuleTypeDataBeam
enum EBeamEndPointMethod
{
    PEBEPM_Calculated = 0,
    PEBEPM_Distribution = 1,
    PEBEPM_Distribution_Constant = 2,
    PEBEPM_MAX = 3,
};

// ParticleModuleTypeDataBeam
enum EBeamMethod
{
    PEBM_Distance = 0,
    PEBM_EndPoints = 1,
    PEBM_EndPoints_Interpolated = 2,
    PEBM_UserSet_EndPoints = 3,
    PEBM_UserSet_EndPoints_Interpolated = 4,
    PEBM_MAX = 5,
};

// ParticleModuleTypeDataBeam2
enum EBeam2Method
{
    PEB2M_Distance = 0,
    PEB2M_Target = 1,
    PEB2M_Branch = 2,
    PEB2M_MAX = 3,
};

// ParticleModuleTypeDataBeam2
enum EBeamTaperMethod
{
    PEBTM_None = 0,
    PEBTM_Full = 1,
    PEBTM_Partial = 2,
    PEBTM_MAX = 3,
};

// ParticleModuleTypeDataMesh
enum EMeshScreenAlignment
{
    PSMA_MeshFaceCameraWithRoll = 0,
    PSMA_MeshFaceCameraWithSpin = 1,
    PSMA_MeshFaceCameraWithLockedAxis = 2,
    PSMA_MAX = 3,
};

// ParticleModuleTypeDataNxFluid
enum FluidParticleEmitterShape
{
    FES_RECTANGLE = 0,
    FES_ELLIPSE = 1,
    FES_MAX = 2,
};

// ParticleModuleTypeDataNxFluid
enum FluidParticleEmitterType
{
    FET_CONSTANT_FLOW = 0,
    FET_CONSTANT_PRESSURE = 1,
    FET_CONSTANT_MAX = 2,
};

// ParticleModuleTypeDataNxFluid
enum FluidSimulationMethod
{
    FSM_SELF_INTERACTION = 0,
    FSM_NO_SELF_INTERACTION = 1,
    FSM_MIXED_MODE = 2,
    FSM_MAX = 3,
};

// ParticleModuleTypeDataSubUV
enum ESubUVInterpMethod
{
    PSSUVIM_Linear = 0,
    PSSUVIM_Linear_Blend = 1,
    PSSUVIM_Random = 2,
    PSSUVIM_Random_Blend = 3,
    PSSUVIM_MAX = 4,
};

// ParticleSpriteEmitter
enum EParticleScreenAlignment
{
    PSA_Square = 0,
    PSA_Rectangle = 1,
    PSA_Velocity = 2,
    PSA_TypeSpecific = 3,
    PSA_MAX = 4,
};

// ParticleSystem
enum EParticleSystemUpdateMode
{
    EPSUM_RealTime = 0,
    EPSUM_FixedTime = 1,
    EPSUM_MAX = 2,
};

// ParticleSystem
enum ParticleSystemLODMethod
{
    PARTICLESYSTEMLODMETHOD_Automatic = 0,
    PARTICLESYSTEMLODMETHOD_DirectSet = 1,
    PARTICLESYSTEMLODMETHOD_MAX = 2,
};

// ParticleSystemComponent
enum EParticleSysParamType
{
    PSPT_None = 0,
    PSPT_Scalar = 1,
    PSPT_Vector = 2,
    PSPT_Color = 3,
    PSPT_Actor = 4,
    PSPT_MAX = 5,
};

// Pawn
enum EPathSearchType
{
    PST_Default = 0,
    PST_Breadth = 1,
    PST_AStar = 2,
    PST_NewBestPathTo = 3,
    PST_MAX = 4,
};

// PlayerController
enum EInputMatchAction
{
    IMA_GreaterThan = 0,
    IMA_LessThan = 1,
    IMA_MAX = 2,
};

// PlayerController
enum EInputTypes
{
    IT_XAxis = 0,
    IT_YAxis = 1,
    IT_MAX = 2,
};

// PrimitiveComponent
enum ERadialImpulseFalloff
{
    RIF_Constant = 0,
    RIF_Linear = 1,
    RIF_MAX = 2,
};

// ReverbVolume
enum ReverbPreset
{
    REVERB_Default = 0,
    REVERB_Bathroom = 1,
    REVERB_StoneRoom = 2,
    REVERB_Auditorium = 3,
    REVERB_ConcertHall = 4,
    REVERB_Cave = 5,
    REVERB_Hallway = 6,
    REVERB_StoneCorridor = 7,
    REVERB_Alley = 8,
    REVERB_Forest = 9,
    REVERB_City = 10,
    REVERB_Mountains = 11,
    REVERB_Quarry = 12,
    REVERB_Plain = 13,
    REVERB_ParkingLot = 14,
    REVERB_SewerPipe = 15,
    REVERB_Underwater = 16,
    REVERB_SmallRoom = 17,
    REVERB_MediumRoom = 18,
    REVERB_LargeRoom = 19,
    REVERB_MediumHall = 20,
    REVERB_LargeHall = 21,
    REVERB_Plate = 22,
    REVERB_MAX = 23,
};

// Route
enum ERouteDirection
{
    ERD_Forward = 0,
    ERD_Reverse = 1,
    ERD_MAX = 2,
};

// Route
enum ERouteFillAction
{
    RFA_Overwrite = 0,
    RFA_Add = 1,
    RFA_Remove = 2,
    RFA_Clear = 3,
    RFA_MAX = 4,
};

// Route
enum ERouteType
{
    ERT_Linear = 0,
    ERT_Loop = 1,
    ERT_Circle = 2,
    ERT_MAX = 3,
};

// SVehicleWheel
enum EWheelSide
{
    SIDE_None = 0,
    SIDE_Left = 1,
    SIDE_Right = 2,
    SIDE_MAX = 3,
};

// Scene
enum ESceneDepthPriorityGroup
{
    SDPG_UnrealEdBackground = 0,
    SDPG_World = 1,
    SDPG_Foreground = 2,
    SDPG_UnrealEdForeground = 3,
    SDPG_PostProcess = 4,
    SDPG_MAX = 5,
};

// SceneCaptureComponent
enum ESceneCaptureViewMode
{
    SceneCapView_Lit = 0,
    SceneCapView_Unlit = 1,
    SceneCapView_Wire = 2,
    SceneCapView_MAX = 3,
};

// SeqAct_ActorFactory
enum EPointSelection
{
    PS_Normal = 0,
    PS_Random = 1,
    PS_Reverse = 2,
    PS_MAX = 3,
};

// Settings
enum ESettingsDataType
{
    SDT_Empty = 0,
    SDT_Int32 = 1,
    SDT_Int64 = 2,
    SDT_String = 3,
    SDT_Double = 4,
    SDT_Float = 5,
    SDT_Blob = 6,
    SDT_DateTime = 7,
    SDT_MAX = 8,
};

// SkelControlBase
enum EBoneControlSpace
{
    BCS_WorldSpace = 0,
    BCS_ActorSpace = 1,
    BCS_ComponentSpace = 2,
    BCS_ParentBoneSpace = 3,
    BCS_BoneSpace = 4,
    BCS_OtherBoneSpace = 5,
    BCS_MAX = 6,
};

// SkelControlSpline
enum ESplineControlRotMode
{
    SCR_NoChange = 0,
    SCR_AlongSpline = 1,
    SCR_Interpolate = 2,
    SCR_MAX = 3,
};

// SkeletalMeshComponent
enum EFaceFXBlendMode
{
    FXBM_Overwrite = 0,
    FXBM_Additive = 1,
    FXBM_MAX = 2,
};

// SkeletalMeshComponent
enum EFaceFXRegOp
{
    FXRO_Add = 0,
    FXRO_Multiply = 1,
    FXRO_Replace = 2,
    FXRO_MAX = 3,
};

// SkeletalMeshComponent
enum ERootMotionMode
{
    RMM_Translate = 0,
    RMM_Velocity = 1,
    RMM_Ignore = 2,
    RMM_Accel = 3,
    RMM_MAX = 4,
};

// SkeletalMeshComponent
enum ERootMotionRotationMode
{
    RMRM_Ignore = 0,
    RMRM_RotateActor = 1,
    RMRM_MAX = 2,
};

// SoundNodeAttenuation
enum SoundDistanceModel
{
    ATTENUATION_Linear = 0,
    ATTENUATION_MAX = 1,
};

// StaticMeshActor
enum ELODType
{
    LOD_Default = 0,
    LOD_HighDetail = 1,
    LOD_MAX = 2,
};

// TerrainMaterial
enum ETerrainMappingType
{
    TMT_Auto = 0,
    TMT_XY = 1,
    TMT_XZ = 2,
    TMT_YZ = 3,
    TMT_MAX = 4,
};

// Texture
enum EPixelFormat
{
    PF_Unknown = 0,
    PF_A32B32G32R32F = 1,
    PF_A8R8G8B8 = 2,
    PF_G8 = 3,
    PF_G16 = 4,
    PF_DXT1 = 5,
    PF_DXT3 = 6,
    PF_DXT5 = 7,
    PF_UYVY = 8,
    PF_FloatRGB = 9,
    PF_FloatRGBA = 10,
    PF_DepthStencil = 11,
    PF_ShadowDepth = 12,
    PF_R32F = 13,
    PF_FloatRGBA_Full = 14,
    PF_G16R16 = 15,
    PF_G16R16F = 16,
    PF_G32R32F = 17,
    PF_A2B10G10R10 = 18,
    PF_MAX = 19,
};

// Texture
enum TextureAddress
{
    TA_Wrap = 0,
    TA_Clamp = 1,
    TA_Mirror = 2,
    TA_MAX = 3,
};

// Texture
enum TextureCompressionSettings
{
    TC_Default = 0,
    TC_Normalmap = 1,
    TC_Displacementmap = 2,
    TC_NormalmapAlpha = 3,
    TC_Grayscale = 4,
    TC_HighDynamicRange = 5,
    TC_MAX = 6,
};

// Texture
enum TextureFilter
{
    TF_Nearest = 0,
    TF_Linear = 1,
    TF_MAX = 2,
};

// Texture
enum TextureGroup
{
    TEXTUREGROUP_World = 0,
    TEXTUREGROUP_WorldNormalMap = 1,
    TEXTUREGROUP_Character = 2,
    TEXTUREGROUP_CharacterNormalMap = 3,
    TEXTUREGROUP_Weapon = 4,
    TEXTUREGROUP_WeaponNormalMap = 5,
    TEXTUREGROUP_Vehicle = 6,
    TEXTUREGROUP_VehicleNormalMap = 7,
    TEXTUREGROUP_Effects = 8,
    TEXTUREGROUP_Skybox = 9,
    TEXTUREGROUP_UI = 10,
    TEXTUREGROUP_LightAndShadowMap = 11,
    TEXTUREGROUP_RenderTarget = 12,
    TEXTUREGROUP_MAX = 13,
};

// TextureFlipBook
enum TextureFlipBookMethod
{
    TFBM_UL_ROW = 0,
    TFBM_UL_COL = 1,
    TFBM_UR_ROW = 2,
    TFBM_UR_COL = 3,
    TFBM_LL_ROW = 4,
    TFBM_LL_COL = 5,
    TFBM_LR_ROW = 6,
    TFBM_LR_COL = 7,
    TFBM_RANDOM = 8,
    TFBM_MAX = 9,
};

// TextureMovie
enum EMovieStreamSource
{
    MovieStream_File = 0,
    MovieStream_Memory = 1,
    MovieStream_MAX = 2,
};

// UIAction_GetPrivilegeLevel
enum EFeaturePrivilegeMode
{
    FPM_Online = 0,
    FPM_Chat = 1,
    FPM_DownloadUserContent = 2,
    FPM_PurchaseContent = 3,
    FPM_MAX = 4,
};

// UIDataProvider
enum EProviderAccessType
{
    ACCESS_ReadOnly = 0,
    ACCESS_WriteAll = 1,
    ACCESS_MAX = 2,
};

// UIDataStore_OnlineStats
enum EStatsFetchType
{
    SFT_Player = 0,
    SFT_CenteredOnPlayer = 1,
    SFT_Friends = 2,
    SFT_TopRankings = 3,
    SFT_MAX = 4,
};

// UIEditBox
enum EEditBoxCharacterSet
{
    CHARSET_All = 0,
    CHARSET_NoSpecial = 1,
    CHARSET_AlphaOnly = 2,
    CHARSET_NumericOnly = 3,
    CHARSET_MAX = 4,
};

// UIList
enum ECellLinkType
{
    LINKED_None = 0,
    LINKED_Rows = 1,
    LINKED_Columns = 2,
    LINKED_MAX = 3,
};

// UIList
enum EListWrapBehavior
{
    LISTWRAP_None = 0,
    LISTWRAP_Smooth = 1,
    LISTWRAP_Jump = 2,
    LISTWRAP_MAX = 3,
};

// UIRoot
enum EMaterialAdjustmentType
{
    ADJUST_None = 0,
    ADJUST_Normal = 1,
    ADJUST_Bound = 2,
    ADJUST_Stretch = 3,
    ADJUST_MAX = 4,
};

// UIRoot
enum ENavigationLinkType
{
    NAVLINK_Automatic = 0,
    NAVLINK_Manual = 1,
    NAVLINK_MAX = 2,
};

// UIRoot
enum EPositionEvalType
{
    EVALPOS_None = 0,
    EVALPOS_PixelViewport = 1,
    EVALPOS_PixelScene = 2,
    EVALPOS_PixelOwner = 3,
    EVALPOS_PercentageViewport = 4,
    EVALPOS_PercentageOwner = 5,
    EVALPOS_PercentageScene = 6,
    EVALPOS_MAX = 7,
};

// UIRoot
enum ERotationAnchor
{
    RA_Absolute = 0,
    RA_UpperLeft = 1,
    RA_UpperRight = 2,
    RA_LowerLeft = 3,
    RA_LowerRight = 4,
    RA_Center = 5,
    RA_MAX = 6,
};

// UIRoot
enum EScreenInputMode
{
    INPUTMODE_None = 0,
    INPUTMODE_Locked = 1,
    INPUTMODE_MatchingOnly = 2,
    INPUTMODE_ActiveOnly = 3,
    INPUTMODE_Free = 4,
    INPUTMODE_Simultaneous = 5,
    INPUTMODE_MAX = 6,
};

// UIRoot
enum ESplitscreenRenderMode
{
    SPLITRENDER_Fullscreen = 0,
    SPLITRENDER_PlayerOwner = 1,
    SPLITRENDER_MAX = 2,
};

// UIRoot
enum ETextClipMode
{
    CLIP_None = 0,
    CLIP_Normal = 1,
    CLIP_Ellipsis = 2,
    CLIP_Wrap = 3,
    CLIP_MAX = 4,
};

// UIRoot
enum EUIAlignment
{
    UIALIGN_Left = 0,
    UIALIGN_Center = 1,
    UIALIGN_Right = 2,
    UIALIGN_Default = 3,
    UIALIGN_MAX = 4,
};

// UIRoot
enum EUIDataProviderFieldType
{
    DATATYPE_Property = 0,
    DATATYPE_Provider = 1,
    DATATYPE_RangeProperty = 2,
    DATATYPE_Collection = 3,
    DATATYPE_ProviderCollection = 4,
    DATATYPE_MAX = 5,
};

// UIRoot
enum EUIDefaultPenColor
{
    UIPEN_White = 0,
    UIPEN_Black = 1,
    UIPEN_Grey = 2,
    UIPEN_MAX = 3,
};

// UIRoot
enum EUIListElementState
{
    ELEMENT_Normal = 0,
    ELEMENT_Active = 1,
    ELEMENT_Selected = 2,
    ELEMENT_MAX = 3,
};

// UIRoot
enum EUIOrientation
{
    UIORIENT_Horizontal = 0,
    UIORIENT_Vertical = 1,
    UIORIENT_MAX = 2,
};

// UIRoot
enum EUIWidgetFace
{
    UIFACE_Left = 0,
    UIFACE_Top = 1,
    UIFACE_Right = 2,
    UIFACE_Bottom = 3,
    UIFACE_MAX = 4,
};

// UISafeRegionPanel
enum ESafeRegionType
{
    ESRT_FullRegion = 0,
    ESRT_TextSafeRegion = 1,
    ESRT_MAX = 2,
};

// Weapon
enum EWeaponFireType
{
    EWFT_InstantHit = 0,
    EWFT_Projectile = 1,
    EWFT_Custom = 2,
    EWFT_None = 3,
    EWFT_MAX = 4,
};

// WorldInfo
enum ENetMode
{
    NM_Standalone = 0,
    NM_DedicatedServer = 1,
    NM_ListenServer = 2,
    NM_Client = 3,
    NM_MAX = 4,
};
