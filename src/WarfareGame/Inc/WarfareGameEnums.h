// script enums of WarfareGame's native classes. written by tools/gen_enums.py, do not edit.
#pragma once

// GUDData
enum GUDActionID
{
    GUDAction_None = 0,
    GUDAction_EnteredCombat_I = 1,
    GUDAction_LostTarget_I = 2,
    GUDAction_FoundTarget_I = 3,
    GUDAction_FoundTarget_R = 4,
    GUDAction_KilledEnemyGeneric_I = 5,
    GUDAction_KilledEnemyGeneric_R = 6,
    GUDAction_KilledEnemyGeneric_EW = 7,
    GUDAction_KilledEnemyGeneric_TW = 8,
    GUDAction_KilledEnemyChainsaw_I = 9,
    GUDAction_KilledEnemyChainsaw_R = 10,
    GUDAction_KilledEnemyChainsaw_EW = 11,
    GUDAction_KilledEnemyChainsaw_TW = 12,
    GUDAction_KilledEnemyHeadShot_I = 13,
    GUDAction_KilledEnemyHeadShot_R = 14,
    GUDAction_KilledEnemyHeadShot_EW = 15,
    GUDAction_KilledEnemyHeadShot_TW = 16,
    GUDAction_KilledEnemyMelee_I = 17,
    GUDAction_KilledEnemyMelee_R = 18,
    GUDAction_KilledEnemyMelee_EW = 19,
    GUDAction_KilledEnemyMelee_TW = 20,
    GUDAction_KilledEnemyCurbstomp_I = 21,
    GUDAction_KilledEnemy_OWNED_I = 22,
    GUDAction_KilledEnemy_OWNED_TW = 23,
    GUDAction_KilledTeammate_I = 24,
    GUDAction_KilledTeammate_TW = 25,
    GUDAction_EndCombatHighHealth_I = 26,
    GUDAction_EndCombatHighHealth_TW = 27,
    GUDAction_EndCombatLowHealth_I = 28,
    GUDAction_EndCombatLowHealth_TW = 29,
    GUDAction_KillingSpree_I = 30,
    GUDAction_KillingSpree_TW = 31,
    GUDAction_DamagedEnemy_I = 32,
    GUDAction_DamagedEnemy_R = 33,
    GUDAction_DamagedEnemyHeavy_I = 34,
    GUDAction_DamagedEnemyHeavy_R = 35,
    GUDAction_DamagedEnemyHOD_I = 36,
    GUDAction_DamagedEnemyHOD_R = 37,
    GUDAction_DamageTeammate_I = 38,
    GUDAction_DamageTeammate_R = 39,
    GUDAction_CauseEnemyStumble_I = 40,
    GUDAction_CauseEnemyStumble_R = 41,
    GUDAction_MoveToAffirmative_I = 42,
    GUDAction_RegroupAffirmative_I = 43,
    GUDAction_AttackAffirmative_I = 44,
    GUDAction_CeaseFireAffirmative_I = 45,
    GUDAction_MoveToNegative_I = 46,
    GUDAction_RegroupNegative_I = 47,
    GUDAction_AttackNegative_I = 48,
    GUDAction_CeaseFireNegative_I = 49,
    GUDAction_IssuedMoveToOrder_I = 50,
    GUDAction_IssuedRegroupOrder_I = 51,
    GUDAction_IssuedAttackOrder_I = 52,
    GUDAction_IssuedCeaseFireOrder_I = 53,
    GUDAction_TransToFleeAI_I = 54,
    GUDAction_TransToFleeAI_EW = 55,
    GUDAction_TransToRetreatAI_I = 56,
    GUDAction_TransToRetreatAI_EW = 57,
    GUDAction_TransToHoldAI_I = 58,
    GUDAction_TransToHoldAI_EW = 59,
    GUDAction_TransToAdvanceAI_I = 60,
    GUDAction_TransToAdvanceAI_EW = 61,
    GUDAction_TransToKamikazeAI_I = 62,
    GUDAction_TransToKamikazeAI_EW = 63,
    GUDAction_TransToMeleeAI_I = 64,
    GUDAction_TransToMeleeAI_EW = 65,
    GUDAction_TransToFlankAI_I = 66,
    GUDAction_TransToFlankAI_EW = 67,
    GUDAction_TransToFleeHODAI_I = 68,
    GUDAction_TransToFleeHODAI_EW = 69,
    GUDAction_ThrowingSmokeGrenade_I = 70,
    GUDAction_ThrowingSmokeGrenade_EW = 71,
    GUDAction_ThrowingFragGrenade_I = 72,
    GUDAction_ThrowingFragGrenade_EW = 73,
    GUDAction_BlockingMovement_I = 74,
    GUDAction_BlockingMovement_R = 75,
    GUDAction_BlockingMovement_TW = 76,
    GUDAction_NoRecentDamage_I = 77,
    GUDAction_FailedActiveReload_I = 78,
    GUDAction_SucceededActiveReload_I = 79,
    GUDAction_Reloaded_I = 80,
    GUDAction_PickedUpAmmo_I = 81,
    GUDAction_PickedUpNewWeapon_I = 82,
    GUDAction_PickedUpCOGTag_I = 83,
    GUDAction_PickedUpCOGTag_TW = 84,
    GUDAction_PickedUpGrenades_I = 85,
    GUDAction_PlayerHasntMoved_I = 86,
    GUDAction_PlayerHasntMoved_TW = 87,
    GUDAction_MysteriousEvent_TW = 88,
    GUDAction_SurprisingEvent_TW = 89,
    GUDAction_DangerousEvent_TW = 90,
    GUDAction_NeedAmmo_I = 91,
    GUDAction_NeedAmmoGrenade_I = 92,
    GUDAction_GenericWentDown_I = 93,
    GUDAction_GenericWentDown_TW = 94,
    GUDAction_MarcusWentDown_I = 95,
    GUDAction_MarcusWentDown_TW = 96,
    GUDAction_DomWentDown_I = 97,
    GUDAction_DomWentDown_TW = 98,
    GUDAction_BairdWentDown_I = 99,
    GUDAction_BairdWentDown_TW = 100,
    GUDAction_MinhWentDown_I = 101,
    GUDAction_MinhWentDown_TW = 102,
    GUDAction_GusWentDown_I = 103,
    GUDAction_GusWentDown_TW = 104,
    GUDAction_HoffmanWentDown_I = 105,
    GUDAction_HoffmanWentDown_TW = 106,
    GUDAction_CarmineWentDown_I = 107,
    GUDAction_CarmineWentDown_TW = 108,
    GUDAction_GenericNeedsRevived_I = 109,
    GUDAction_GenericNeedsRevived_TW = 110,
    GUDAction_MarcusNeedsRevived_I = 111,
    GUDAction_MarcusNeedsRevived_TW = 112,
    GUDAction_DomNeedsRevived_I = 113,
    GUDAction_DomNeedsRevived_TW = 114,
    GUDAction_BairdNeedsRevived_I = 115,
    GUDAction_BairdNeedsRevived_TW = 116,
    GUDAction_MinhNeedsRevived_I = 117,
    GUDAction_MinhNeedsRevived_TW = 118,
    GUDAction_GusNeedsRevived_I = 119,
    GUDAction_GusNeedsRevived_TW = 120,
    GUDAction_HoffmanNeedsRevived_I = 121,
    GUDAction_HoffmanNeedsRevived_TW = 122,
    GUDAction_CarmineNeedsRevived_I = 123,
    GUDAction_CarmineNeedsRevived_TW = 124,
    GUDAction_Revived_I = 125,
    GUDAction_Revived_R = 126,
    GUDAction_Attack_I = 127,
    GUDAction_NoticedTwoEnemies_TW = 128,
    GUDAction_NoticedThreeEnemies_TW = 129,
    GUDAction_NoticedFourEnemies_TW = 130,
    GUDAction_NoticedManyEnemies_TW = 131,
    GUDAction_NoticedDrone_TW = 132,
    GUDAction_NoticedBoomer_TW = 133,
    GUDAction_NoticedBrumak_TW = 134,
    GUDAction_NoticedBerserker_TW = 135,
    GUDAction_NoticedCorpser_TW = 136,
    GUDAction_NoticedReaver_TW = 137,
    GUDAction_NoticedSeeder_TW = 138,
    GUDAction_NoticedKryll_TW = 139,
    GUDAction_NoticedTheron_TW = 140,
    GUDAction_NoticedWretch_TW = 141,
    GUDAction_NoticedNemacyst_TW = 142,
    GUDAction_NoticedHunter_TW = 143,
    GUDAction_NoticedEnemyGeneric_TW = 144,
    GUDAction_NoticedReinforcements_TW = 145,
    GUDAction_EnemiesReducedToZero_TW = 146,
    GUDAction_EnemiesReducedToOne_TW = 147,
    GUDAction_EnemiesReducedToTwo_TW = 148,
    GUDAction_EnemiesReducedToThree_TW = 149,
    GUDAction_EnemiesReducedToFour_TW = 150,
    GUDAction_HODEnabled_TW = 151,
    GUDAction_HODDisabled_TW = 152,
    GUDAction_CombatLull_TW = 153,
    GUDAction_CombatLull_EW = 154,
    GUDAction_EHoleOpened_TW = 155,
    GUDAction_EHoleOpenReminder_TW = 156,
    GUDAction_EHoleClosedWithGrenade_I = 157,
    GUDAction_EHoleClosedWithGrenade_TW = 158,
    GUDAction_EHoleGrenadeMissed_I = 159,
    GUDAction_EHoleGrenadeMissed_TW = 160,
    GUDAction_TorquebowCharging_I = 161,
    GUDAction_BoomshotFire_I = 162,
    GUDAction_VersusRoundBegunCOG_TW = 163,
    GUDAction_VersusRoundBegunLocust_EW = 164,
    GUDAction_MAX = 165,
};

// GUDData
enum GUDRole
{
    GUDRole_None = 0,
    GUDRole_Instigator = 1,
    GUDRole_Recipient = 2,
    GUDRole_EnemyWitness = 3,
    GUDRole_TeammateWitness = 4,
    GUDRole_MAX = 5,
};

// GUDManager
enum GUDEventID
{
    GUDEvent_None = 0,
    GUDEvent_EnteredCombat = 1,
    GUDEvent_LostTarget = 2,
    GUDEvent_FoundTarget = 3,
    GUDEvent_KilledEnemyGeneric = 4,
    GUDEvent_KilledEnemyChainsaw = 5,
    GUDEvent_KilledEnemyHeadShot = 6,
    GUDEvent_KilledEnemyMelee = 7,
    GUDEvent_KilledEnemyCurbstomp = 8,
    GUDEvent_KilledEnemy_OWNED = 9,
    GUDEvent_KilledTeammate = 10,
    GUDEvent_DamagedEnemy = 11,
    GUDEvent_DamagedEnemyHeavy = 12,
    GUDEvent_DamagedEnemyHOD = 13,
    GUDEvent_DamageTeammate = 14,
    GUDEvent_CauseEnemyStumble = 15,
    GUDEvent_MoveToAffirmative = 16,
    GUDEvent_RegroupAffirmative = 17,
    GUDEvent_AttackAffirmative = 18,
    GUDEvent_CeaseFireAffirmative = 19,
    GUDEvent_MoveToNegative = 20,
    GUDEvent_RegroupNegative = 21,
    GUDEvent_AttackNegative = 22,
    GUDEvent_CeaseFireNegative = 23,
    GUDEvent_IssuedMoveToOrder = 24,
    GUDEvent_IssuedRegroupOrder = 25,
    GUDEvent_IssuedAttackOrder = 26,
    GUDEvent_IssuedCeaseFireOrder = 27,
    GUDEvent_TransToRetreatAI = 28,
    GUDEvent_TransToHoldAI = 29,
    GUDEvent_TransToAdvanceAI = 30,
    GUDEvent_TransToKamikazeAI = 31,
    GUDEvent_TransToMeleeAI = 32,
    GUDEvent_TransToMeleeAIOffscreen = 33,
    GUDEvent_TransToFlankAI = 34,
    GUDEvent_TransToFleeHODAI = 35,
    GUDEvent_ThrowingSmokeGrenade = 36,
    GUDEvent_ThrowingFragGrenade = 37,
    GUDEvent_FailedActiveReload = 38,
    GUDEvent_SucceededActiveReload = 39,
    GUDEvent_Reloaded = 40,
    GUDEvent_PickedUpAmmo = 41,
    GUDEvent_PickedUpNewWeapon = 42,
    GUDEvent_PickedUpCOGTag = 43,
    GUDEvent_PickedUpGrenades = 44,
    GUDEvent_PlayerHasntMoved = 45,
    GUDEvent_NeedAmmo = 46,
    GUDEvent_NeedAmmoGrenade = 47,
    GUDEvent_GenericWentDown = 48,
    GUDEvent_MarcusWentDown = 49,
    GUDEvent_DomWentDown = 50,
    GUDEvent_BairdWentDown = 51,
    GUDEvent_MinhWentDown = 52,
    GUDEvent_GusWentDown = 53,
    GUDEvent_HoffmanWentDown = 54,
    GUDEvent_CarmineWentDown = 55,
    GUDEvent_GenericNeedsRevived = 56,
    GUDEvent_MarcusNeedsRevived = 57,
    GUDEvent_DomNeedsRevived = 58,
    GUDEvent_BairdNeedsRevived = 59,
    GUDEvent_MinhNeedsRevived = 60,
    GUDEvent_GusNeedsRevived = 61,
    GUDEvent_HoffmanNeedsRevived = 62,
    GUDEvent_CarmineNeedsRevived = 63,
    GUDEvent_Revived = 64,
    GUDEvent_Attack = 65,
    GUDEvent_NoticedTwoEnemies = 66,
    GUDEvent_NoticedThreeEnemies = 67,
    GUDEvent_NoticedFourEnemies = 68,
    GUDEvent_NoticedManyEnemies = 69,
    GUDEvent_NoticedDrone = 70,
    GUDEvent_NoticedBoomer = 71,
    GUDEvent_NoticedBrumak = 72,
    GUDEvent_NoticedBerserker = 73,
    GUDEvent_NoticedCorpser = 74,
    GUDEvent_NoticedReaver = 75,
    GUDEvent_NoticedSeeder = 76,
    GUDEvent_NoticedKryll = 77,
    GUDEvent_NoticedTheron = 78,
    GUDEvent_NoticedWretch = 79,
    GUDEvent_NoticedNemacyst = 80,
    GUDEvent_NoticedHunter = 81,
    GUDEvent_NoticedEnemyGeneric = 82,
    GUDEvent_NoticedReinforcements = 83,
    GUDEvent_EnemiesReducedToZero = 84,
    GUDEvent_EnemiesReducedToOne = 85,
    GUDEvent_EnemiesReducedToTwo = 86,
    GUDEvent_EnemiesReducedToThree = 87,
    GUDEvent_EnemiesReducedToFour = 88,
    GUDEvent_HODEnabled = 89,
    GUDEvent_HODDisabled = 90,
    GUDEvent_CombatLull = 91,
    GUDEvent_EHoleOpened = 92,
    GUDEvent_EHoleOpenReminder = 93,
    GUDEvent_EHoleClosedWithGrenade = 94,
    GUDEvent_EHoleGrenadeMissed = 95,
    GUDEvent_TorquebowCharging = 96,
    GUDEvent_BoomshotFire = 97,
    GUDEvent_VersusRoundBegunCOG = 98,
    GUDEvent_VersusRoundBegunLocust = 99,
    GUDEvent_MAX = 100,
};

// HeadTrackTarget
enum EHeadTrackPawnFilter
{
    HT_PlayersOnly = 0,
    HT_PlayerTeamOnly = 1,
    HT_AllPawns = 2,
    HT_MAX = 3,
};

// SeqAct_AIFactory
enum EAIAssignment
{
    EA_UniquePerSpawn = 0,
    EA_Shared = 1,
    EA_MAX = 2,
};

// SeqAct_AIFactory
enum EAITypes
{
    AIType_Drone = 0,
    AIType_Wretch = 1,
    AIType_Boomer = 2,
    AIType_Berserker = 3,
    AIType_Nemacyst = 4,
    AIType_DarkWretch = 5,
    AIType_Theron = 6,
    AIType_Dom = 7,
    AIType_Baird = 8,
    AIType_Gus = 9,
    AIType_Minh = 10,
    AIType_Redshirt = 11,
    AIType_DarkWretchSuicider = 12,
    AIType_DONOTUSEA = 13,
    AIType_DONOTUSEB = 14,
    AIType_DONOTUSEC = 15,
    AIType_GeneralRaam = 16,
    AIType_DroneGrenadier = 17,
    AIType_DroneSniper = 18,
    AIType_DONOTUSED = 19,
    AIType_DONOTUSEF = 20,
    AIType_HunterArmorNoGrenades = 21,
    AIType_DONOTUSEG = 22,
    AIType_HunterNoArmorNoGrenades = 23,
    AIType_Hoffman = 24,
    AIType_TroikaGunner = 25,
    AIType_TroikaSpotter = 26,
    AIType_Carmine = 27,
    AIType_NPCFranklin = 28,
    AIType_NPCMaleWithHatAndBag = 29,
    AIType_NPCMaleOld = 30,
    AIType_NPCGirl = 31,
    AIType_NPCMaleWithDoorag = 32,
    AIType_NPCBoy = 33,
    AIType_NPCWomanWithBun = 34,
    AIType_NPCFemaleWithBackpackOfCans = 35,
    AIType_NPCMaleWithHeadband = 36,
    AIType_ReaverWithDrone = 37,
    AIType_ReaverWithTheron = 38,
    AIType_NPCCOGMaleWithHatAndBag = 39,
    AIType_Corpser = 40,
    AIType_NPCCOGFranklinWithNoDreads = 41,
    AIType_NPCCOGDrunkMan = 42,
    AIType_NPCCOGManWithBandana = 43,
    AIType_NPCCOGOldMan = 44,
    AIType_Gus_Resonator = 45,
    AIType_MAX = 46,
};

// SeqAct_AIFactory
enum EInventoryTypes
{
    WEAP_Lancer = 0,
    WEAP_Gnasher = 1,
    WEAP_Longshot = 2,
    WEAP_Hammerburst = 3,
    WEAP_Boltock = 4,
    WEAP_Boomshot = 5,
    WEAP_Snub = 6,
    WEAP_TorqueBow = 7,
    WEAP_HammerOfDawn = 8,
    WEAP_MAX = 9,
};

// SeqAct_AIFactory
enum ESpawnPointSelectionMethod
{
    SPSM_Shuffle = 0,
    SPSM_Linear = 1,
    SPSM_MAX = 2,
};

// SeqAct_Tutorial
enum ETutorialType
{
    ETT_Move = 0,
    ETT_Aim = 1,
    ETT_Fire = 2,
    ETT_Target = 3,
    ETT_Use = 4,
    ETT_ChangeWeapon = 5,
    ETT_Reload = 6,
    ETT_ActiveReload1 = 7,
    ETT_ActiveReload2 = 8,
    ETT_Melee = 9,
    ETT_EnterCover = 10,
    ETT_ExitCover = 11,
    ETT_Evade = 12,
    ETT_EvadeFromCover = 13,
    ETT_SwatTurn = 14,
    ETT_RoadieRun = 15,
    ETT_Mantle = 16,
    ETT_CoverSlip = 17,
    ETT_SayingInCover = 18,
    ETT_MonkeySwing = 19,
    ETT_ObjectiveList = 20,
    ETT_Grenades = 21,
    ETT_PointOfInterest = 22,
    ETT_LookUp = 23,
    ETT_LookDown = 24,
    ETT_LookInvert = 25,
    ETT_Revive = 26,
    ETT_SlowWalk = 27,
    ETT_Drive = 28,
    ETT_UVTurret = 29,
    ETT_TorqueBow = 30,
    ETT_HammerOfDawn = 31,
    ETT_EHole = 32,
    ETT_MAX = 33,
};

// SeqAct_VinceTag
enum EVinceTagType
{
    VT_BOSS = 0,
    VT_ENCOUNTER = 1,
    VT_PUZZLE = 2,
    VT_TRAVEL = 3,
    VT_MAX = 4,
};

// SeqEvt_Input
enum EInputAction
{
    IA_Press = 0,
    IA_Release = 1,
    IA_Both = 2,
    IA_MAX = 3,
};

// UIAction_CheckPermission
enum ECheckPermissionErrorCode
{
    CPEC_Success = 0,
    CPEC_NoProfile = 1,
    CPEC_NotGoldProfile = 2,
    CPEC_UnableToPlayOnline = 3,
    CPEC_NotEnoughPlayers = 4,
    CPEC_TooManyPlayers = 5,
    CPEC_NoLinkConnection = 6,
    CPEC_MAX = 7,
};

// UIAction_CheckStorageDevice
enum EDeviceValidErrorCode
{
    DVEC_Valid = 0,
    DVEC_NoneSelected = 1,
    DVEC_Invalid = 2,
    DVEC_MAX = 3,
};

// UIAction_CycleLeaderboardType
enum ELeaderboardFilterType
{
    LFT_GameType = 0,
    LFT_Players = 1,
    LFT_Timeframe = 2,
    LFT_MAX = 3,
};

// UIAction_ResetToDefault
enum EDefaultOptionGroup
{
    DOG_AudioVideo = 0,
    DOG_Controller = 1,
    DOG_ControllerSticksAndTriggersOnly = 2,
    DOG_Game = 3,
    DOG_Versus = 4,
    DOG_Filter = 5,
    DOG_WeaponReplacement = 6,
    DOG_MAX = 7,
};

// UIOptionButton
enum EButtonArrow
{
    ARROW_Left = 0,
    ARROW_Right = 1,
    ARROW_MAX = 2,
};

// UITextSlider
enum ESliderButtonArrow
{
    SLIDERARROW_Left = 0,
    SLIDERARROW_Right = 1,
    SLIDERARROW_MAX = 2,
};

// WarAI_Drone
enum ECombatMood
{
    CM_Normal = 0,
    CM_Passive = 1,
    CM_Aggressive = 2,
    CM_MAX = 3,
};

// WarAI_Drone
enum ECoverSearchType
{
    SearchType_Towards = 0,
    SearchType_Away = 1,
    SearchType_Near = 2,
    SearchType_vsBerzerker = 3,
    SearchType_MAX = 4,
};

// WarAI_Drone
enum ELocationType
{
    LT_Known = 0,
    LT_Interp = 1,
    LT_Exact = 2,
    LT_MAX = 3,
};

// WarAI_Drone
enum EPerceptionMood
{
    PM_Normal = 0,
    PM_Alert = 1,
    PM_Unaware = 2,
    PM_MAX = 3,
};

// WarAI_Drone
enum EPerceptionType
{
    PT_Sight = 0,
    PT_Heard = 1,
    PT_HurtBy = 2,
    PT_NotifySight = 3,
    PT_Force = 4,
    PT_MAX = 5,
};

// WarAnim_BlendPerBone
enum EBlendType
{
    EBT_ParentBoneSpace = 0,
    EBT_MeshSpace = 1,
    EBT_MAX = 2,
};

// WarAnim_BlendPerBone
enum EWeightCheck
{
    EWC_ChildIndexFullWeight = 0,
    EWC_ChildIndexNotFullWeight = 1,
    EWC_ChildIndexRelevant = 2,
    EWC_ChildIndexNotRelevant = 3,
    EWC_MAX = 4,
};

// WarAnim_MovementNode
enum EMoveTransChannel
{
    EMTC_Idle = 0,
    EMTC_Transition = 1,
    EMTC_Walk = 2,
    EMTC_Run = 3,
    EMTC_RoadieRun = 4,
    EMTC_MAX = 5,
};

// WarAnim_MovementNode
enum ESpeedType
{
    EST_Velocity = 0,
    EST_AccelAndMaxSpeed = 1,
    EST_MAX = 2,
};

// WarAnim_Wretch_JumpAttack
enum EWretchAttackState
{
    WAS_Init = 0,
    WAS_AirLoop = 1,
    WAS_Attached = 2,
    WAS_KnockOff = 3,
    WAS_MAX = 4,
};

// WarCamMod_CameraBone
enum ECameraAnimOption
{
    CAO_None = 0,
    CAO_TranslateDelta = 1,
    CAO_TranslateRotateDelta = 2,
    CAO_Absolute = 3,
    CAO_MAX = 4,
};

// WarCamMod_ScreenShake
enum EShakeParam
{
    ESP_OffsetRandom = 0,
    ESP_OffsetZero = 1,
    ESP_MAX = 2,
};

// WarCameraMode
enum EWarCam_ViewportTypes
{
    CVT_16to9_Full = 0,
    CVT_16to9_VertSplit = 1,
    CVT_16to9_HorizSplit = 2,
    CVT_4to3_Full = 3,
    CVT_4to3_HorizSplit = 4,
    CVT_4to3_VertSplit = 5,
    CVT_MAX = 6,
};

// WarCheckpoint
enum ELevelLoadOverride
{
    LLO_NoChange = 0,
    LLO_ForceLoaded = 1,
    LLO_ForceUnloaded = 2,
    LLO_MAX = 3,
};

// WarCheckpoint
enum ELevelVisibilityOverride
{
    LVO_NoChange = 0,
    LVO_ForceVisible = 1,
    LVO_ForceNonVisible = 2,
    LVO_MAX = 3,
};

// WarCheckpoint
enum EStreamingVolumeOverride
{
    SVO_NoChange = 0,
    SVO_ForceEnabled = 1,
    SVO_ForceDisabled = 2,
    SVO_MAX = 3,
};

// WarGRI
enum EGameStatus
{
    GS_None = 0,
    GS_WaitingForHost = 1,
    GS_PreMatch = 2,
    GS_RoundInProgress = 3,
    GS_RoundOver = 4,
    GS_EndMatch = 5,
    GS_Loading = 6,
    GS_MAX = 7,
};

// WarGRI
enum ETimerNotification
{
    TN_60Secs = 0,
    TN_45Secs = 1,
    TN_30Secs = 2,
    TN_Count = 3,
    TN_MAX = 4,
};

// WarGRI
enum ETimerNotificationState
{
    TNS_NotStarted = 0,
    TNS_IsActive = 1,
    TNS_IsDone = 2,
    TNS_MAX = 3,
};

// WarGame
enum EEncouragementType
{
    ET_WonMatch = 0,
    ET_LostMatch = 1,
    ET_WonMatchByShutout = 2,
    ET_LostMatchByShutout = 3,
    ET_MatchOrRoundDraw = 4,
    ET_WonRound = 5,
    ET_LostRound = 6,
    ET_MAX = 7,
};

// WarHUD
enum AssessButtonPlacement
{
    ABP_Top = 0,
    ABP_Bottom = 1,
    ABP_Right = 2,
    ABP_MAX = 3,
};

// WarHUD
enum AssessOrders
{
    AORDER_ATTACK = 0,
    AORDER_CEASEFIRE = 1,
    AORDER_REGROUP = 2,
    AORDER_MAX = 3,
};

// WarHUD
enum EActiveReloadResultType
{
    eARResult_None = 0,
    eARResult_Success = 1,
    eARResult_SuperSuccess = 2,
    eARResult_Failed = 3,
    eARResult_MAX = 4,
};

// WarHUD
enum EAssessSquadBackgroundType
{
    EASBT_Normal = 0,
    EASBT_Dead = 1,
    EASBT_MAX = 2,
};

// WarHUD
enum EAssessSquadStatus
{
    EASS_None = 0,
    EASS_Normal = 1,
    EASS_Attack = 2,
    EASS_Down = 3,
    EASS_Dead = 4,
    EASS_Defensive = 5,
    EASS_MAX = 6,
};

// WarHUD
enum EDisplayableSquadStatus
{
    eSO_DEFENSIVE = 0,
    eSO_ATTACK = 1,
    eSO_DOWN = 2,
    eSO_REVIVE = 3,
    eSO_DEAD = 4,
    eSO_NORMAL = 5,
    eSO_MAX = 6,
};

// WarHUD
enum EWarHUDColor
{
    eWARHUDCOLOR_WHITE = 0,
    eWARHUDCOLOR_RED = 1,
    eWARHUDCOLOR_BLACK = 2,
    eWARHUDCOLOR_WHITE_DK = 3,
    eWARHUDCOLOR_TEAMRED = 4,
    eWARHUDCOLOR_TEAMBLUE = 5,
    eWARHUDCOLOR_CHATICONRED = 6,
    eWARHUDCOLOR_CHATICONBLUE = 7,
    eWARHUDCOLOR_MAX = 8,
};

// WarLeaderboard_Settings
enum ELeaderboardFilters
{
    LF_GameMode = 0,
    LF_TimePeriod = 1,
    LS_MatchType = 2,
    LS_PlayerFilterType = 3,
    ELeaderboardFilters_MAX = 4,
};

// WarLeaderboard_Settings
enum EMatchTypeSettings
{
    MTS_Ranked = 0,
    MTS_Player = 1,
    MTS_MAX = 2,
};

// WarLeaderboard_Settings
enum EPlayerFilterSettings
{
    PFS_Player = 0,
    PFS_CenteredOnPlayer = 1,
    PFS_Friends = 2,
    PFS_TopRankings = 3,
    PFS_MAX = 4,
};

// WarLeaderboard_Settings
enum ETimeFilterSettings
{
    TFS_Weekly = 0,
    TFS_Monthly = 1,
    TFS_AllTime = 2,
    TFS_MAX = 3,
};

// WarPC
enum EScriptSpawnedTutorialTypes
{
    ESSTT_EnterCover = 0,
    ESSTT_ExitCover = 1,
    ESSTT_SwatTurn = 2,
    ESSTT_Mantle = 3,
    ESSTT_CoverSlip = 4,
    ESSTT_Grenades = 5,
    ESSTT_Reload = 6,
    ESSTT_ActiveReload = 7,
    ESSTT_Melee = 8,
    ESSTT_Revive = 9,
    ESSTT_MAX = 10,
};

// WarPC
enum EWarRichPresenceStrings
{
    WRPS_Menus = 0,
    WRPS_Coop = 1,
    WRPS_Tdm = 2,
    WRPS_SinglePlayer = 3,
    WRPS_MAX = 4,
};

// WarPC
enum WarPostProcessFXType
{
    eWPP_None = 0,
    eWPP_Pause = 1,
    eWPP_BleedOut = 2,
    eWPP_Gameover = 3,
    eWPP_Taccom = 4,
    eWPP_MAX = 5,
};

// WarPRI
enum EWarPlayerStatus
{
    WPS_Spectating = 0,
    WPS_Alive = 1,
    WPS_Down = 2,
    WPS_Dead = 3,
    WPS_MAX = 4,
};

// WarPawn
enum EAttachSlot
{
    EASlot_Holster = 0,
    EASlot_Belt = 1,
    EASlot_LeftShoulder = 2,
    EASlot_RightShoulder = 3,
    EASlot_None = 4,
    EASlot_MAX = 5,
};

// WarPawn
enum EBodyStance
{
    BS_FullBody = 0,
    BS_Head = 1,
    BS_Std_Up = 2,
    BS_Std_Upper_Harsh = 3,
    BS_Std_Upper_NoAim = 4,
    BS_Std_Idle_Lower = 5,
    BS_Std_Idle_Upper = 6,
    BS_Std_Trans_Upper = 7,
    BS_Std_Walk_Upper = 8,
    BS_Std_Run_Upper = 9,
    BS_CovStdIdle_Up = 10,
    BS_CovStdBlind_Up = 11,
    BS_CovStdLean_Up = 12,
    BS_CovStd_360_Upper = 13,
    BS_CovMidIdle_Up = 14,
    BS_CovMidBlindSd_Up = 15,
    BS_CovMidBlindUp_Up = 16,
    BS_CovMidLean_Up = 17,
    BS_CovMid_360_Upper = 18,
    BS_MAX = 19,
};

// WarPawn
enum ESituationMood
{
    SITMOOD_Default = 0,
    SITMOOD_Tense = 1,
    SITMOOD_MAX = 2,
};

// WarPawn
enum ESpeakLineBroadcastFilter
{
    SLBFilter_None = 0,
    SLBFilter_SpeakerOnly = 1,
    SLBFilter_SpeakerTeamOnly = 2,
    SLBFilter_MAX = 3,
};

// WarPawn
enum ESpecialMove
{
    SM_None = 0,
    SM_MidLvlJumpOver = 1,
    SM_StdLvlSwatTurn = 2,
    SM_CoverRun = 3,
    SM_RoadieRun = 4,
    SM_CoverSlip = 5,
    SM_MantleUp = 6,
    SM_MantleDown = 7,
    SM_EvadeFwd = 8,
    SM_EvadeBwd = 9,
    SM_EvadeLt = 10,
    SM_EvadeRt = 11,
    SM_Run2MidCov = 12,
    SM_Run2StdCov = 13,
    SM_Run2Idle = 14,
    SM_Walk2Idle = 15,
    SM_PushOutOfCover = 16,
    SM_FlankedReaction_Left = 17,
    SM_FlankedReaction_Right = 18,
    SM_FlankedReaction_Back = 19,
    SM_StumbleFromMelee = 20,
    SM_StumbleFromMelee2 = 21,
    SM_StumbleGoDown = 22,
    SM_StumbleGoDownFromExplosion = 23,
    SM_StumbleGoDownFromCloseRangeShot = 24,
    SM_StumbleGetUp = 25,
    SM_CoverHead = 26,
    SM_PushedByCorpserScream = 27,
    SM_StumbleBackOutOfCover = 28,
    SM_Emerge_Type1 = 29,
    SM_Emerge_Type2 = 30,
    SM_ReviveTeammate = 31,
    SM_DeathAnim = 32,
    SM_ChainSawHold = 33,
    SM_ChainSawAttack = 34,
    SM_ChainSawVictim = 35,
    SM_HammerburstMeleeHold = 36,
    SM_HammerburstMeleeAttack = 37,
    SM_HammerburstMeleeVictim = 38,
    SM_EvadeFromCoverCrouching = 39,
    SM_EvadeFromCoverStanding = 40,
    SM_Execution_CurbStomp = 41,
    SM_WeaponPickup = 42,
    SM_DoorPush = 43,
    SM_DoorKick = 44,
    SM_PushButton = 45,
    SM_Valve_Turn = 46,
    SM_Valve_Grab = 47,
    SM_Valve_Release = 48,
    SM_Valve_Idle = 49,
    SM_LadderClimbUp = 50,
    SM_LadderClimbDown = 51,
    SM_PushObject = 52,
    SM_WeaponKickup = 53,
    SM_UsingCommLink = 54,
    WSM_PounceAttack = 55,
    WSM_SwipeAttack = 56,
    WSM_Scream = 57,
    WSM_LeapToCeiling = 58,
    WSM_DropFromCeiling = 59,
    WSM_Cart_ClimbUp = 60,
    WSM_Cart_SwipeAttack = 61,
    WSM_Elevator_Climb = 62,
    SM_Corpser_Attack_Stomp = 63,
    SM_Corpser_Attack_Scream = 64,
    SM_Corpser_BellyHitReaction = 65,
    SM_Berzerker_Smash = 66,
    SM_Berzerker_Charge = 67,
    SM_Berzerker_Collide = 68,
    SM_Berzerker_Stunned = 69,
    SM_Berzerker_Slide = 70,
    SM_Berzerker_HODHitReaction = 71,
    SM_Berzerker_Alert = 72,
    SM_RAAM_GroundPound = 73,
    ESpecialMove_MAX = 74,
};

// WarPawn
enum ESpeechPriority
{
    Speech_None = 0,
    Speech_Effort = 1,
    Speech_GUDS = 2,
    Speech_Scripted = 3,
    Speech_MAX = 4,
};

// WarPawn
enum EWarDeathType
{
    WDM_UNKNOWN = 0,
    WDM_BLED_TO_DEATH = 1,
    WDM_EXECUTION = 2,
    WDM_EXECUTION_CURBSTOMP = 3,
    WDM_GIB = 4,
    WDM_HEADSHOT = 5,
    WDM_NORMAL = 6,
    WDM_MELEE = 7,
    WDM_CHAINSAW = 8,
    WDM_MAX = 9,
};

// WarPawn
enum SpeechInterruptCondition
{
    SIC_IfHigher = 0,
    SIC_Never = 1,
    SIC_IfSameOrHigher = 2,
    SIC_Always = 3,
    SIC_MAX = 4,
};

// WarPlayerCamera
enum EAltDefaultCameraModes
{
    DefaultCam_Normal = 0,
    DefaultCam_CorpserEncounter = 1,
    DefaultCam_MAX = 2,
};

// WarProfileSettings
enum EAutoLaunchDedidcatedServer
{
    ALDS_No = 0,
    ALDS_Yes = 1,
    ALDS_MAX = 2,
};

// WarProfileSettings
enum ECogMPCharacter
{
    CMPC_Marcus = 0,
    CMPC_Minh = 1,
    CMPC_Cole = 2,
    CMPC_Baird = 3,
    CMPC_Dom = 4,
    CMPC_Carmine = 5,
    CMPC_Hoffman = 6,
    CMPC_MAX = 7,
};

// WarProfileSettings
enum ECogTag
{
    COGTAG_PrisonCogTag1 = 0,
    COGTAG_PrisonCogTag2 = 1,
    COGTAG_PrisonCogTag3 = 2,
    COGTAG_EmbryCogTag1 = 3,
    COGTAG_EmbryCogTag2 = 4,
    COGTAG_EmbryCogTag3 = 5,
    COGTAG_HouseCogTag1 = 6,
    COGTAG_HouseCogTag2 = 7,
    COGTAG_HouseCogTag3 = 8,
    COGTAG_TombCogTag1 = 9,
    COGTAG_TombCogTag2 = 10,
    COGTAG_TombCogTag3 = 11,
    COGTAG_EphyraCogTag1 = 12,
    COGTAG_EphyraCogTag2 = 13,
    COGTAG_EphyraCogTag3 = 14,
    COGTAG_KryllCogTag1 = 15,
    COGTAG_KryllCogTag2 = 16,
    COGTAG_KryllCogTag3 = 17,
    COGTAG_OBSOLETE_DoNotUse01 = 18,
    COGTAG_OBSOLETE_DoNotUse02 = 19,
    COGTAG_OBSOLETE_DoNotUse03 = 20,
    COGTAG_FactoryCogTag1 = 21,
    COGTAG_FactoryCogTag2 = 22,
    COGTAG_FactoryCogTag3 = 23,
    COGTAG_CavesCogTag1 = 24,
    COGTAG_CavesCogTag2 = 25,
    COGTAG_CavesCogTag3 = 26,
    COGTAG_EBACogTag1 = 27,
    COGTAG_EBACogTag2 = 28,
    COGTAG_EBACogTag3 = 29,
    COGTAG_OBSOLETE_DoNotUse04 = 30,
    COGTAG_OBSOLETE_DoNotUse05 = 31,
    COGTAG_OBSOLETE_DoNotUse06 = 32,
    COGTAG_TyroCogTag1 = 33,
    COGTAG_TyroCogTag2 = 34,
    COGTAG_TyroCogTag3 = 35,
    COGTAG_None = 36,
    COGTAG_MAX = 37,
};

// WarProfileSettings
enum ELocustMPCharacter
{
    LMPC_Drone1 = 0,
    LMPC_Drone2 = 1,
    LMPC_Hunter1 = 2,
    LMPC_Hunter2 = 3,
    LMPC_Thron1 = 4,
    LMPC_Thron2 = 5,
    LMPC_GeneralRaam = 6,
    LMPC_MAX = 7,
};

// WarProfileSettings
enum ETVType
{
    TVT_Default = 0,
    TVT_Soft = 1,
    TVT_Lucent = 2,
    TVT_Vibrant = 3,
    TVT_MAX = 4,
};

// WarProfileSettings
enum EWarGameIntensity
{
    WGI_Normal = 0,
    WGI_Hard = 1,
    WGI_Insane = 2,
    WGI_MAX = 3,
};

// WarProfileSettings
enum EWarOptsOnOff
{
    WOOO_On = 0,
    WOOO_Off = 1,
    WOOO_MAX = 2,
};

// WarProfileSettings
enum EWarOptsYesNo
{
    WOYN_Yes = 0,
    WOYN_No = 1,
    WOYN_MAX = 2,
};

// WarProfileSettings
enum EWarStickConfigOpts
{
    WSCO_Default = 0,
    WSCO_Legacy = 1,
    WSCO_SouthPaw = 2,
    WSCO_LegacySouthpaw = 3,
    WSCO_MAX = 4,
};

// WarProfileSettings
enum EWarTriggerConfigOpts
{
    WTCO_Default = 0,
    WTCO_SouthPaw = 1,
    WTCO_MAX = 2,
};

// WarProfileSettings
enum EWeaponReplaceTypes
{
    WEAPRT_Default = 0,
    WEAPRT_Remove = 1,
    WEAPRT_Boomshot = 2,
    WEAPRT_Bow = 3,
    WEAPRT_Sniper = 4,
    WEAPRT_Frags = 5,
    WEAPRT_Burst = 6,
    WEAPRT_HOD = 7,
    WEAPRT_PISTOL = 8,
    WEAPRT_MAX = 9,
};

// WarSkelCtrl_Recoil
enum ERecoilStart
{
    ERS_Zero = 0,
    ERS_Random = 1,
    ERS_MAX = 2,
};

// WarSoundGroup
enum WarSoundID
{
    WS_None = 0,
    WS_EvadeImpactFX = 1,
    WS_BodyMovement_RunningFX = 2,
    WS_BodyMovement_RoadieRunFX = 3,
    WS_Turn180FX = 4,
    WS_BodyTurnFX = 5,
    WS_EnterCoverLowFX = 6,
    WS_ExitCoverLowFX = 7,
    WS_EnterCoverHighFX = 8,
    WS_ExitCoverHighFX = 9,
    WS_ToCrouchFX = 10,
    WS_FromCrouchFX = 11,
    WS_BodyWallImpactFX = 12,
    WS_MeleeAttackHitFleshFX = 13,
    WS_MeleeAttackHitArmorFX = 14,
    WS_MeleeAttackFX = 15,
    WS_ActiveReloadFailFX = 16,
    WS_ActiveReloadSuccessFX = 17,
    WS_ActiveReloadSuperSuccessFX = 18,
    WS_PainSmall = 19,
    WS_PainMedium = 20,
    WS_PainLarge = 21,
    WS_PainHuge = 22,
    WS_BoloSwingEffort = 23,
    WS_BoloReleaseEffort = 24,
    WS_BowPullEffort = 25,
    WS_BowReleaseEffort = 26,
    WS_BowTiredEffort = 27,
    WS_DeathBreathe = 28,
    WS_NearDeathBreathe = 29,
    WS_RoadieRunBreathe = 30,
    WS_RoadieTired = 31,
    WS_ChainSawAttackEffort = 32,
    WS_RunToCoverEffort = 33,
    WS_CoverSlamEffort = 34,
    WS_CrouchEffort = 35,
    WS_DeathScream = 36,
    WS_SuddenDeathScream = 37,
    WS_DoorPullEffort = 38,
    WS_ShortFallEffort = 39,
    WS_FastHeartbeat = 40,
    WS_SlowHeartbeat = 41,
    WS_KickEffort = 42,
    WS_LandLightEffort = 43,
    WS_MantleEffort = 44,
    WS_MeleeAttackLargeEffort = 45,
    WS_MeleeAttackMediumEffort = 46,
    WS_MeleeAttackSmallEffort = 47,
    WS_EvadeEffort = 48,
    WS_EvadeImpactEffort = 49,
    WS_RevivingFlatliningSound = 50,
    WS_MAX = 51,
};

// WarSpawner_EmergenceHole
enum EHoleStatus
{
    HS_ReadyToOpen = 0,
    HS_Opening = 1,
    HS_Open = 2,
    HS_Closing = 3,
    HS_Closed = 4,
    HS_MAX = 5,
};

// WarSpecialMove_BaseVariableFall
enum eMoveType
{
    EMT_Jump = 0,
    EMT_Fall = 1,
    EMT_Land = 2,
    EMT_MAX = 3,
};

// WarTypes
enum EActionType
{
    AT_None = 0,
    AT_StayingAlive = 1,
    AT_KnockedDown = 2,
    AT_DownedTeammate = 3,
    AT_Spectating = 4,
    AT_ForceLook = 5,
    AT_Scripted = 6,
    AT_Player = 7,
    AT_StateAction = 8,
    AT_Vehicle = 9,
    AT_SpecialMove = 10,
    AT_Trigger = 11,
    AT_Pickup = 12,
    AT_MovableObject = 13,
    AT_MAX = 14,
};

// WarTypes
enum EDifficultyLevel
{
    DL_Normal = 0,
    DL_Hard = 1,
    DL_Insane = 2,
    DL_MAX = 3,
};

// WarTypes
enum EFactionType
{
    FT_COG = 0,
    FT_HORDE = 1,
    FT_MAX = 2,
};

// WarTypes
enum EFontType
{
    FONT_Chrom20 = 0,
    FONT_Chrom24 = 1,
    FONT_Euro20 = 2,
    FONT_Euro24 = 3,
    FONT_GameOver2 = 4,
    FONT_HUD_Euro36 = 5,
    FONT_HUD_WarfareHUD_font = 6,
    FONT_Xbox360_18pt = 7,
    FONT_MAX = 8,
};

// WarTypes
enum EWarChapterType
{
    eCHAPTER_Prison_Salvation = 0,
    eCHAPTER_Embry_TrialByFire = 1,
    eCHAPTER_Embry_DucksInABarrel = 2,
    eCHAPTER_Embry_ForkInTheRoad = 3,
    eCHAPTER_HOS_KnockKnock = 4,
    eCHAPTER_HOS_Hammer = 5,
    eCHAPTER_HOS_Wrath = 6,
    eCHAPTER_Tomb_ChinaShop = 7,
    eCHAPTER_Ephyra_NotAWhimper = 8,
    eCHAPTER_Ephyra_Grist = 9,
    eCHAPTER_Ephyra_Aftershock = 10,
    eCHAPTER_Kryll_Outpost = 11,
    eCHAPTER_Kryll_LethalDusk = 12,
    eCHAPTER_Kryll_EndOfTheTunnel = 13,
    eCHAPTER_Kryll_Powderkeg = 14,
    eCHAPTER_Viaducts_BurntRubber = 15,
    eCHAPTER_Factory_Downpour = 16,
    eCHAPTER_Factory_Evolution = 17,
    eCHAPTER_Factory_ETicketRide = 18,
    eCHAPTER_Factory_Descent = 19,
    eCHAPTER_Caves_Maw = 20,
    eCHAPTER_Caves_AngryTitan = 21,
    eCHAPTER_Caves_Iceberg = 22,
    eCHAPTER_EBA_CampusGrinder = 23,
    eCHAPTER_EBA_BadToWorse = 24,
    eCHAPTER_EBA_StudentHousing = 25,
    eCHAPTER_EBA_CloseToHome = 26,
    eCHAPTER_EBA_ImaginaryPlace = 27,
    eCHAPTER_EBA_Entrenched = 28,
    eCHAPTER_Drive_SpecialDelivery = 29,
    eCHAPTER_Tyro_Trainwreck = 30,
    eCHAPTER_Tyro_PaleHorse = 31,
    eCHAPTER_Alamo_LastStand = 32,
    eCHAPTER_No_ChapterStartPoint = 33,
    eCHAPTER_MAX = 34,
};

// WarTypes
enum EWargameAchievements
{
    WA_InvalidAchievement = 0,
    WA_PRISON_BREAKOUT = 1,
    WA_ACT1NORMAL = 2,
    WA_ACT2NORMAL = 3,
    WA_ACT3NORMAL = 4,
    WA_ACT4NORMAL = 5,
    WA_ACT5NORMAL = 6,
    WA_MERCENARY = 7,
    WA_ACT1HARD = 8,
    WA_ACT2HARD = 9,
    WA_ACT3HARD = 10,
    WA_ACT4HARD = 11,
    WA_ACT5HARD = 12,
    WA_SOLDIER = 13,
    WA_ACT1INSANE = 14,
    WA_ACT2INSANE = 15,
    WA_ACT3INSANE = 16,
    WA_ACT4INSANE = 17,
    WA_ACT5INSANE = 18,
    WA_COMMANDO = 19,
    WA_TIMETOREMEMBER = 20,
    WA_HONORBOUND = 21,
    WA_FOR_THE_FALLEN = 22,
    WA_MY_LOVE_FOR_YOU_IS_LIKE_A_TRUCK = 23,
    WA_BROKEN_FINGERS = 24,
    WA_A_DISH_BEST_SERVED_COLD = 25,
    WA_ZEN_AND_THE_ART_OF_RELOADING = 26,
    WA_ZEN_AND_THE_ART_PART_2 = 27,
    WA_CLUSTERLUCK = 28,
    WA_A_SERIES_OF_TUBES = 29,
    WA_DOMCURIOUS = 30,
    WA_DOMINATION = 31,
    WA_I_CANT_QUIT_YOU_DOM = 32,
    WA_DONT_YOU_DIE_ON_ME = 33,
    WA_FALL_DOWN_GO_BOOM = 34,
    WA_PISTOLERO = 35,
    WA_THE_NUGE = 36,
    WA_I_SPY_WITH_MY_LITTLE_EYE = 37,
    WA_DONT_HURT_EM = 38,
    WA_ITS_A_MASSACRE = 39,
    WA_CURB_APPEAL = 40,
    WA_CAPITAL_PUNISHMENT = 41,
    WA_CRACKDOWN = 42,
    WA_IS_IT_A_SPIDER = 43,
    WA_THE_MONEY_SHOT = 44,
    WA_ALWAYS_REMEMBER_YOUR_FIRST = 45,
    WA_DONT_HATE_THE_PLAYER = 46,
    WA_MIX_IT_UP = 47,
    WA_AROUND_THE_WORLD = 48,
    WA_CANT_TOUCH_US = 49,
    WA_SERIOUSLY = 50,
    WA_MAX = 51,
};

// WarWeapon
enum EWeaponAnimType
{
    EWAT_AssaultRifle = 0,
    EWAT_Shotgun = 1,
    EWAT_SniperRifle = 2,
    EWAT_Pistol = 3,
    EWAT_MAX = 4,
};

// WarWeapon
enum EWeaponType
{
    WT_Normal = 0,
    WT_Holster = 1,
    WT_Item = 2,
    WT_MAX = 3,
};
