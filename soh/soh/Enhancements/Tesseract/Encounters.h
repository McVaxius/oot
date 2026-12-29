#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TESS_CREATURE_ORDINARY = 0,
    TESS_CREATURE_FLEET = 1,
    TESS_CREATURE_BOUNDING = 2,
    TESS_CREATURE_SKITTERING = 3,
    TESS_CREATURE_CHARGING = 4,
    TESS_CREATURE_CIRCLING = 5,
    TESS_CREATURE_RETREATING = 6,
    TESS_CREATURE_CORNERING = 7,
    TESS_CREATURE_RELENTLESS = 8,
    TESS_CREATURE_CREEPING = 9,
    TESS_CREATURE_WAYWARD = 10,
    TESS_CREATURE_TOWERING = 11,
    TESS_CREATURE_DIMINUTIVE = 12,
    TESS_CREATURE_HULKING = 13,
    TESS_CREATURE_ANCHORFOOT = 14,
    TESS_CREATURE_LIGHTFOOT = 15,
    TESS_CREATURE_LONGARMED = 16,
    TESS_CREATURE_LOWGUARD = 17,
    TESS_CREATURE_HIGHGUARD = 18,
    TESS_CREATURE_BROADSIDE = 19,
    TESS_CREATURE_NEEDLEPOINT = 20,
    TESS_CREATURE_IRONHIDE = 21,
    TESS_CREATURE_GLASSBACK = 22,
    TESS_CREATURE_PLATED = 23,
    TESS_CREATURE_HIDEBOUND = 24,
    TESS_CREATURE_BRISTLING = 25,
    TESS_CREATURE_PRISMATIC = 26,
    TESS_CREATURE_GROUNDED = 27,
    TESS_CREATURE_WARDED = 28,
    TESS_CREATURE_STEADFAST = 29,
    TESS_CREATURE_EXPOSED = 30,
    TESS_CREATURE_CINDERING = 31,
    TESS_CREATURE_FROSTBITTEN = 32,
    TESS_CREATURE_DRENCHED = 33,
    TESS_CREATURE_LUMINOUS = 34,
    TESS_CREATURE_PENUMBRA = 35,
    TESS_CREATURE_VENOMOUS = 36,
    TESS_CREATURE_STEAMING = 37,
    TESS_CREATURE_EMBERCLAD = 38,
    TESS_CREATURE_RIMECLAD = 39,
    TESS_CREATURE_SALTBOUND = 40,
    TESS_CREATURE_DOMINANT = 41,
    TESS_CREATURE_MINDER = 42,
    TESS_CREATURE_VANGUARD = 43,
    TESS_CREATURE_SCAVENGING = 44,
    TESS_CREATURE_WATCHFUL = 45,
    TESS_CREATURE_FLOCKING = 46,
    TESS_CREATURE_COMPETITIVE = 47,
    TESS_CREATURE_SENTINEL = 48,
    TESS_CREATURE_SIGNALBRIGHT = 49,
    TESS_CREATURE_TRUCEBOUND = 50,
    TESS_CREATURE_FEIGNING = 51,
    TESS_CREATURE_RIPHUNTER = 52,
    TESS_CREATURE_GRUDGING = 53,
    TESS_CREATURE_DUELIST = 54,
    TESS_CREATURE_POUCHSNIFF = 55,
    TESS_CREATURE_WARDSEEKER = 56,
    TESS_CREATURE_STRAGGLEHOUND = 57,
    TESS_CREATURE_FRONTBREAKER = 58,
    TESS_CREATURE_CHASER = 59,
    TESS_CREATURE_BACKBITER = 60,
    TESS_CREATURE_SECOND_BELL = 101,
    TESS_CREATURE_BROKEN_TEETH = 102,
    TESS_CREATURE_FALLING_LEAF = 103,
    TESS_CREATURE_LONG_SHADOW = 104,
    TESS_CREATURE_SPLINTERS = 105,
    TESS_CREATURE_BRIAR_PATCH = 106,
    TESS_CREATURE_OPEN_GRATE = 107,
    TESS_CREATURE_STONE_RAIN = 108,
    TESS_CREATURE_RETURNING_SPARKS = 109,
    TESS_CREATURE_CRACKED_FLOOR = 110,
    TESS_CREATURE_LAST_CINDER = 111,
    TESS_CREATURE_COLD_WAKE = 112,
    TESS_CREATURE_FLOOD_MARK = 113,
    TESS_CREATURE_DRY_WELLSPRING = 114,
    TESS_CREATURE_STOLEN_LIGHT = 115,
    TESS_CREATURE_TEMPERED_ASH = 116,
    TESS_CREATURE_BITTER_WIND = 117,
    TESS_CREATURE_SOOT_RING = 118,
    TESS_CREATURE_ICE_LENS = 119,
    TESS_CREATURE_SECOND_VENOM = 120,
    TESS_CREATURE_EMPTY_BANNER = 122,
    TESS_CREATURE_RALLYING_CRY = 123,
    TESS_CREATURE_SPLIT_PACK = 124,
    TESS_CREATURE_ASHEN_WITNESSES = 125,
    TESS_CREATURE_SHARED_FOOTING = 126,
    TESS_CREATURE_SHIELD_LINE = 127,
    TESS_CREATURE_BORROWED_BLADE = 128,
    TESS_CREATURE_REAR_GUARD = 129,
    TESS_CREATURE_FALSE_RETREAT = 130,
    TESS_CREATURE_BELLHEADED = 131,
    TESS_CREATURE_GRAVELSPITTING = 132,
    TESS_CREATURE_SHARDCAST = 133,
    TESS_CREATURE_RICOCHETING = 134,
    TESS_CREATURE_THREADCASTING = 135,
    TESS_CREATURE_SIPHONING = 136,
    TESS_CREATURE_ROOTCALLING = 137,
    TESS_CREATURE_MASKWEAVING = 138,
    TESS_CREATURE_SPARKTHROWING = 139,
    TESS_CREATURE_WRATHFUL = 140,
    TESS_CREATURE_PANICKED = 141,
    TESS_CREATURE_PATIENT_STINGER = 142,
    TESS_CREATURE_OVERREACH = 143,
    TESS_CREATURE_WOUNDTIGHT = 144,
    TESS_CREATURE_BLOODIED = 145,
    TESS_CREATURE_WAITING_BLADE = 146,
    TESS_CREATURE_SPLIT_TELL = 147,
    TESS_CREATURE_THIRD_BEAT = 148,
    TESS_CREATURE_HARDENED = 149,
    TESS_CREATURE_UNRAVELING = 150,
    TESS_CREATURE_SUNDERING = 151,
    TESS_CREATURE_BREATHLESS = 152,
    TESS_CREATURE_REARING = 153,
    TESS_CREATURE_MARKED_PREY = 154,
    TESS_CREATURE_POTION_WATCH = 155,
    TESS_CREATURE_LEDGEWISE = 156,
    TESS_CREATURE_WALLGUARD = 157,
    TESS_CREATURE_DIMMING_WARDS = 158,
    TESS_CREATURE_GATEWATCHING = 159,
    TESS_CREATURE_CROWDSHY = 160,
    TESS_CREATURE_HAUNTBOUND = 161,
    TESS_CREATURE_POWER_DRAIN = 162,
    TESS_CREATURE_SOUNDING = 163,
    TESS_CREATURE_STAGGER_DEBT = 164,
    TESS_CREATURE_TWIN_LANES = 165,
    TESS_CREATURE_UNSPENT_WRATH = 166,
    TESS_CREATURE_BROKEN_PATTERN = 167,
    TESS_CREATURE_SPENT_SHELL = 168,
    TESS_CREATURE_TIMEWORN = 169,
    TESS_CREATURE_LAST_STEP = 170,
    TESS_CREATURE_HARVEST_MOON = 171,
    TESS_CREATURE_FADING_CREST = 172,
    TESS_CREATURE_MOONSTRUCK = 173,
    TESS_CREATURE_COLD_SHOULDER = 174,
    TESS_CREATURE_DRUM_NEEDLE = 175,
    TESS_CREATURE_SUDDEN_SILENCE = 176,
    TESS_CREATURE_THREE_SHELLS = 177,
    TESS_CREATURE_ECHO_CHAMBER = 178,
    TESS_CREATURE_MARKED = 179,
    TESS_CREATURE_CROSSED_WARD = 180,
    TESS_CREATURE_OPENFIELD = 181,
    TESS_CREATURE_BEACON = 182,
    TESS_CREATURE_DEEP_BREATH = 183,
    TESS_CREATURE_HOLLOW_CALL = 184,
    TESS_CREATURE_AFTERIMAGE = 185,
    TESS_CREATURE_UNSTEADY_CROWN = 186,
    TESS_CREATURE_ECHOING = 187,
    TESS_CREATURE_OPEN_SEAM = 188,
    TESS_CREATURE_VEILED = 189,
    TESS_CREATURE_HOLLOW_STEP = 190,
    TESS_CREATURE_GLASS_HALL = 191,
    TESS_CREATURE_HOARDED_SPARK = 192,
    TESS_CREATURE_FADING_FOOTPRINTS = 193,
    TESS_CREATURE_LANTERN_FLARE = 194,
    TESS_CREATURE_FOGCALLER = 195,
    TESS_CREATURE_RUNECLAD = 196,
    TESS_CREATURE_FAIR_FIGHT = 197,
    TESS_CREATURE_REVIVERS_BANE = 198,
    TESS_CREATURE_REFORMING = 199,
    TESS_CREATURE_BELL_TOLL = 200,
    TESS_CREATURE_MOTESPUN = 201,
    TESS_CREATURE_SNARELINE = 202,
    TESS_CREATURE_WOUND_COLLECTOR = 203,
    TESS_CREATURE_BORROWED_MOMENT = 204,
    TESS_CREATURE_RIVEN_TETHER = 205,
    TESS_CREATURE_SHORT_FUSE = 206,
    TESS_CREATURE_VANISHING_RING = 207,
    TESS_CREATURE_RUNNING_TRACK = 208,
    TESS_CREATURE_PATHCUTTING = 209,
    TESS_CREATURE_WALL_BOUNCE = 210,
    TESS_CREATURE_CROSSFIRE = 211,
    TESS_CREATURE_SHADOW_TWIN = 212,
    TESS_CREATURE_BURIED_HOOK = 213,
    TESS_CREATURE_LINKED_GUARD = 214,
    TESS_CREATURE_IRON_RING = 215,
    TESS_CREATURE_SHELTERING = 216,
    TESS_CREATURE_LOST_TRAIL = 217,
    TESS_CREATURE_RESTLESS = 218,
    TESS_CREATURE_QUICK_RESET = 219,
    TESS_CREATURE_BURNING_OATH = 220,
    TESS_CREATURE_SPLIT_SHIELD = 221,
    TESS_CREATURE_WINDING_THREAD = 222,
    TESS_CREATURE_STOLEN_BREATH = 223,
    TESS_CREATURE_WARDED_FEET = 224,
    TESS_CREATURE_HEAVY_MASK = 225,
    TESS_CREATURE_LOW_ARCH = 226,
    TESS_CREATURE_SILENT_HUNT = 227,
    TESS_CREATURE_FALLEN_CROWN = 228,
    TESS_CREATURE_SECOND_THRUST = 229,
    TESS_CREATURE_OFFBEAT = 230,
    TESS_CREATURE_WOVEN_CAGE = 231,
    TESS_CREATURE_BROKEN_MIRROR = 232,
    TESS_CREATURE_LAST_LANTERN = 233,
    TESS_CREATURE_GRIP = 234,
    TESS_CREATURE_RETURNING_TIDES = 235,
    TESS_CREATURE_SHALLOWSKIPPING = 236,
    TESS_CREATURE_SAFE_SHORE = 237,
    TESS_CREATURE_LAST_WATCH = 238,
    TESS_CREATURE_RAISED_HEEL = 239,
    TESS_CREATURE_HIGH_PERCH = 240,
    TESS_CREATURE_ROCK_GARDEN = 241,
} TesseractCreatureAffix;

typedef enum {
    TESS_PACK_NO_ORDER,
    TESS_PACK_ADVANCE,
    TESS_PACK_COVER,
    TESS_PACK_RETREAT,
    TESS_PACK_HOLD,
    TESS_PACK_INTERCEPT,
    TESS_PACK_BLOCK,
    TESS_PACK_PRESS,
    TESS_PACK_HURRIED_RETREAT,
    TESS_PACK_SHIELD_LINE,
    TESS_PACK_WALLGUARD,
    TESS_PACK_TRACK,
    TESS_PACK_CROSSFIRE,
    TESS_PACK_LOOK,
} TesseractPackOrder;

#define TESS_CREATURE_DIMINUTIVE_SCALE 0.80f
#define TESS_CREATURE_LIGHT_PROJECTILE (DMG_ARROW_NORMAL | DMG_SLINGSHOT | DMG_BOOMERANG)

void Tesseract_MarkNativeDarkLink(const PlayState* play, const Actor* illusionRoom, const Actor* darkLink);
f32 Tesseract_ScaleEncounterDamage(PlayState* play, const Collider* attack, const Actor* defender, f32 damage,
                                   f32* steadyDamage);
s32 Tesseract_ScaleDirectEnemyDamage(const PlayState* play, const Actor* actor, s32 damage, bool bounced);
u8 Tesseract_BossSwordDamage(PlayState* play, const Actor* boss, u8 damage);
u8 Tesseract_KingDodongoBreathDamage(PlayState* play, const Actor* fire, u8 damage);
bool Tesseract_IsEncounterMember(const Actor* actor);
f32 Tesseract_EncounterTravelSpeed(const Actor* actor);
bool Tesseract_IsBossBody(PlayState* play, const Actor* actor);
TesseractCreatureAffix Tesseract_CreatureAffix(const Actor* actor);
f32 Tesseract_CreaturePoseScale(const Actor* actor);
void Tesseract_DrawNamedCreatureGlow(PlayState* play, const Actor* actor, u8 visibility);
bool Tesseract_CreatureLegacy(const Actor* actor);
void Tesseract_CreatureTell(PlayState* play, Actor* actor);
bool Tesseract_MarkedAttacksFast(PlayState* play, const Actor* actor);
void Tesseract_ObserveMarkedWeakness(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
void Tesseract_MarkedWeaknessLanded(PlayState* play, Actor* actor);
u8 Tesseract_FarLanternTicks(PlayState* play, Actor* actor);
void Tesseract_ObserveVeilsunderHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
bool Tesseract_VeilsunderReady(PlayState* play, const Actor* actor, u32 copy);
void Tesseract_LanternWatchReveal(PlayState* play, Actor* actor);
void Tesseract_ObserveLanternDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated);
void Tesseract_ObserveCrossedWardDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
void Tesseract_CrossedWardStagger(PlayState* play, Actor* actor);
void Tesseract_CrossedWardStun(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
void Tesseract_CrossedWardCompanionStagger(PlayState* play, Actor* actor, u16 previousFreeze);
void Tesseract_CrossedWardGauntletStagger(PlayState* play, Actor* actor, const Collider* attack,
                                         const ColliderInfo* element, u16 previousFreeze);
bool Tesseract_OverwatcherAlly(PlayState* play, const ColliderInfo* hit);
const Actor* Tesseract_PartyHitOwner(PlayState* play, const ColliderInfo* hit);
void Tesseract_FairFightLeadSpell(const Actor* spell);
void Tesseract_ObserveFairFightDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated);
void Tesseract_FairFightDamageLanded(PlayState* play, Actor* actor);
void Tesseract_ObserveLinkedGuard(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated);
void Tesseract_RedirectLinkedGuard(PlayState* play, Actor* lead);
void Tesseract_CreatureLowHealthHit(PlayState* play, Actor* actor, u8 previousHealth);
bool Tesseract_RockGardenLive(PlayState* play, s8 room);
void Tesseract_ApplyCreaturePressureArmor(PlayState* play, Actor* actor);
void Tesseract_RecordCreatureArmorStagger(PlayState* play, Actor* actor, u8 previousHealth, bool singleHit);
void Tesseract_CreatureElementTell(PlayState* play, Actor* actor);
void Tesseract_ObserveWaitingBlade(PlayState* play, Actor* actor, bool registered);
f32 Tesseract_WaitingBladeGuardScale(PlayState* play, const Collider* attack, const ColliderInfo* info);
bool Tesseract_CreatureFlank(const Actor* attacker, const Actor* target);
bool Tesseract_SplitTellSideHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
bool Tesseract_HauntboundLane(PlayState* play, const Actor* actor, s16 yaw, f32 distance);
bool Tesseract_LowArchLane(PlayState* play, Actor* actor, f32 speed, s16* yaw);
bool Tesseract_IsSunderingDive(PlayState* play, const Collider* attack, const ColliderInfo* element);
u8 Tesseract_ThirdBeatStagger(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
bool Tesseract_GroundedShockHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
bool Tesseract_PlayerDodging(const Player* player);
bool Tesseract_TimewornDiveReady(PlayState* play, const Actor* actor);
void Tesseract_StartStingerDive(PlayState* play, const Actor* actor);
void Tesseract_CancelStingerDive(const Actor* actor);
s16 Tesseract_ObserveStingerDive(PlayState* play, const Actor* actor, u8 attackFlags, bool landing);
void Tesseract_CreatureMarkDodgeRewardSlash(PlayState* play, Actor* actor);
void Tesseract_ClearMoonlitSlow(PlayState* play, const Actor* source);
bool Tesseract_RecruitSlow(PlayState* play, u8 fighter, bool clear);
bool Tesseract_RecruitPoison(PlayState* play, u8 fighter, bool clear);
void Tesseract_TetherSalveCommitted(PlayState* play, u8 provider, u8 recipient);
void Tesseract_ClearTetherSalveFighter(u8 fighter);
bool Tesseract_ObserveChaserDodge(PlayState* play, Actor* wolf, bool started, f32 slashFrame);
void Tesseract_CreatureDashStarted(Actor* actor);
bool Tesseract_CreatureDodgeAttackReaches(PlayState* play, const Collider* attack);
bool Tesseract_CreatureHazardReaches(const Collider* attack, const Collider* receiver);
bool Tesseract_ReflectBrokenMirror(PlayState* play, Collider* receiver, ColliderInfo* hit);
bool Tesseract_CreatureLightRing(const Collider* attack);
bool Tesseract_CreatureShadowSpot(const Collider* attack);
bool Tesseract_CreatureIceBolt(const Collider* attack);
bool Tesseract_CreatureHoardedFire(const Collider* attack);
bool Tesseract_CreatureMixedSlash(PlayState* play, const Collider* attack, const Actor* target);
f32 Tesseract_CreatureAttackDamage(PlayState* play, const Collider* attack, Actor* target, f32 damage,
                                    f32* steadyDamage);
void Tesseract_CreatureReceiveHit(PlayState* play, const Collider* attack, Actor* target);
void Tesseract_DimmingWardStrike(PlayState* play, const Collider* attack, const Actor* target,
                               const ColliderInfo* element);
bool Tesseract_CreatureGripWeakensFooting(PlayState* play);
s16 Tesseract_CreatureSpellSurcharge(PlayState* play);
void Tesseract_CreatureSpellSurchargePaid(PlayState* play);
bool Tesseract_OffbeatOwnerActive(PlayState* play, const Actor* actor);
bool Tesseract_SaltboundGuardBreak(PlayState* play, Actor* actor);
f32 Tesseract_TwinNeedlePoison(PlayState* play, Actor* target, f32 potency);
void Tesseract_ObserveWolfosMeleeGuard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                                   const Collider* receiver, const ColliderInfo* receiverInfo);
void Tesseract_CreatureCastAcceptedHit(PlayState* play, const Collider* receiver,
                                       const ColliderInfo* info, bool leadWasGuarding);
void Tesseract_CreatureKnockbackHit(PlayState* play, const Collider* attack, Actor* target, bool wasGuarding);
bool Tesseract_GrantRescueLineGrip(PlayState* play, u8 fighter, const Actor* target);
void Tesseract_ClearRescueLineGrip(u8 fighter);
void Tesseract_CreatureBurstCommitted(PlayState* play, u8 fighter);
void Tesseract_SetFallenCrownSweep(PlayState* play, Player* player, bool active);
void Tesseract_ObserveFallenCrownDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                      u8 accumulated);
void Tesseract_FallenCrownDamageLanded(PlayState* play, Actor* actor, u8 healthBefore);
Actor* Tesseract_RiphunterTarget(PlayState* play, const Actor* hunter, u32* burstFrame);
void Tesseract_GrudgingStagger(PlayState* play, Actor* wolf, const ColliderInfo* hit,
                             const ColliderInfo* other);
Actor* Tesseract_GrudgingTarget(PlayState* play, const Actor* hunter, u32* staggerFrame);
void Tesseract_CreatureSupplyCommitted(PlayState* play, u8 fighter, bool potion);
void Tesseract_CreatureAllyRevived(PlayState* play, u8 fighter);
void Tesseract_EmergencyPotionCommitted(PlayState* play, u8 recipient);
s32 Tesseract_HearthGiftPoisonResistance(PlayState* play, u8 fighter, const Actor* recipient);
Actor* Tesseract_KeeseMarkedTarget(PlayState* play, const Actor* keese);
void Tesseract_KeeseEndMarkedApproach(const Actor* keese);
bool Tesseract_KeeseTurnToRemedy(PlayState* play, Actor* keese);
typedef enum {
    TESS_KEESE_PERCH_LEAVE,
    TESS_KEESE_PERCH_FLY,
    TESS_KEESE_PERCH_HOLD,
} TesseractKeesePerchMotion;
bool Tesseract_StartKeeseHighPerch(PlayState* play, Actor* keese);
TesseractKeesePerchMotion Tesseract_KeeseHighPerchStep(PlayState* play, Actor* keese, Vec3f* goal, f32* speed);
void Tesseract_InterruptKeeseHighPerch(PlayState* play, Actor* keese, bool stunned);
bool Tesseract_KeeseHighPerchDrop(PlayState* play, Actor* keese, s16* yaw, f32* speed);
Actor* Tesseract_PouchsniffTarget(PlayState* play, const Actor* hunter, u32* useFrame);
void Tesseract_CreatureCastCommitted(PlayState* play, u8 fighter);
void Tesseract_CreatureLeadCastEnded(PlayState* play, bool recovered);
void Tesseract_CreatureLightAttack(PlayState* play, u8 fighter, const Actor* attack);
void Tesseract_CreatureWaterHit(PlayState* play, Actor* target);
void Tesseract_ReturningTidesGuard(PlayState* play, Player* player);
bool Tesseract_ReturningTidesPull(PlayState* play, Player* player);
void Tesseract_ObserveWolfosWaterHit(PlayState* play, Actor* target);
void Tesseract_ConfirmWolfosWaterHit(PlayState* play, Actor* target, u8 previousHealth);
bool Tesseract_BeginShallowHop(PlayState* play, Actor* actor, s16* yaw);
f32 Tesseract_ShallowHopSpeed(PlayState* play, Actor* actor);
bool Tesseract_ShallowHopContinue(PlayState* play, Actor* actor);
bool Tesseract_BeginSafeShore(PlayState* play, Actor* actor, s16* yaw);
f32 Tesseract_RivenTetherBonus(PlayState* play, const Collider* attack, const Collider* receiver);
void Tesseract_CreatureInterrupted(PlayState* play, Actor* actor);
void Tesseract_AshenPackmateDefeated(PlayState* play, Actor* keese, const ColliderInfo* hit);
void Tesseract_CreaturePackmateParried(PlayState* play, const Collider* attack, const ColliderInfo* element);
void Tesseract_SuddenSilenceGuard(PlayState* play, const Collider* attack, const ColliderInfo* element);
void Tesseract_ObserveSuddenSilenceDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit);
bool Tesseract_WolfosInterruptibleCast(const Actor* actor);
void Tesseract_ObserveWolfosStingturn(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated);
s16 Tesseract_ConfirmWolfosStingturn(PlayState* play, Actor* actor);
void Tesseract_SuddenSilenceCounter(PlayState* play, Actor* actor);
void Tesseract_ObserveWolfosHeavyGuard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                                     const Collider* receiver, const ColliderInfo* receiverInfo);
bool Tesseract_ThreeShellsGuardBreak(PlayState* play, Actor* actor);
bool Tesseract_ShortFuseGuardBreak(PlayState* play, Actor* actor);
bool Tesseract_SpendShortFuse(const Actor* actor);
bool Tesseract_VanishingRingGuardBreak(PlayState* play, Actor* actor);
bool Tesseract_HeavyMaskGuardBreak(PlayState* play, Actor* actor);
f32 Tesseract_CreatureSuffixDamage(PlayState* play, const Collider* attack, const Collider* target,
                                   const ColliderInfo* hit, f32 damage, f32* steadyDamage);
void Tesseract_ModifyCreatureDamage(PlayState* play, Actor* actor, const ColliderInfo* hit, bool tailOnly);
bool Tesseract_NockBracePassesArrow(PlayState* play, const ColliderQuad* attack, const ColliderJntSph* guard,
                                     const ColliderJntSphElement* part);
bool Tesseract_IronRingLightHit(const Collider* attack, const ColliderInfo* element);
void Tesseract_TurnSplitShield(PlayState* play, Actor* actor);
bool Tesseract_CreatureDefenseContact(PlayState* play, Collider* attack, ColliderInfo* attackInfo,
                                     Collider* receiver, ColliderInfo* receiverInfo);
void Tesseract_CreatureWardUpdate(PlayState* play, Actor* actor);
void Tesseract_CreatureArmorOnContact(PlayState* play, Actor* actor, const Collider* attack);
bool Tesseract_CreaturePackNearby(PlayState* play, Actor* actor);
bool Tesseract_CreatureDominant(PlayState* play, Actor* actor);
bool Tesseract_CreaturePackCharge(PlayState* play, Actor* actor, s16 yaw);
bool Tesseract_CreaturePackChargeUsed(PlayState* play, Actor* actor);
bool Tesseract_CreatureQuickSlash(Actor* actor);
void Tesseract_RecordFootingBrace(PlayState* play, Actor* actor);
bool Tesseract_HasSharedFooting(PlayState* play, Actor* actor);
void Tesseract_SignalShieldLine(PlayState* play, Actor* actor);
TesseractPackOrder Tesseract_CreaturePackOrder(PlayState* play, Actor* actor, bool ready, bool recovering,
                                             Vec3f* destination);
bool Tesseract_CreatureLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance);
bool Tesseract_OpenfieldChargeReady(PlayState* play, const Actor* wolf, s16 yaw);
bool Tesseract_OpenfieldStepClear(PlayState* play, const Actor* wolf, s16 yaw, f32 distance);
bool Tesseract_PathcuttingStep(PlayState* play, Actor* wolf, s16 yaw, bool starting, bool cutting);
bool Tesseract_PathcuttingTurn(PlayState* play, Actor* wolf, s16* yaw);
bool Tesseract_StartWallBounce(PlayState* play, Actor* wolf, s16* yaw);
bool Tesseract_WallBounceStep(PlayState* play, Actor* wolf);
bool Tesseract_AdvanceWallBounce(PlayState* play, Actor* wolf);
bool Tesseract_CreatureFlightLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance);
bool Tesseract_CreatureSwingClear(PlayState* play, const Actor* actor, const Sphere16* sphere);
void Tesseract_HollowStepProjectile(PlayState* play, const ColliderQuad* quad);
void Tesseract_HollowStepHookWall(PlayState* play, const Vec3f* start, const Vec3f* end, const Vec3f* hit);
void Tesseract_CreatureProjectileImpact(PlayState* play, const Vec3f* impact, const Actor* target);
bool Tesseract_CreatureSkitter(PlayState* play, const Actor* actor, s16* yaw);
void Tesseract_BrokenPatternSlash(PlayState* play, Actor* actor, const Actor* target);
bool Tesseract_SpentShellOpening(PlayState* play, const Actor* actor);
void Tesseract_SpentShellReceiverRegistered(PlayState* play, const Actor* actor);
bool Tesseract_CreatureCastReady(PlayState* play, Actor* actor, s16 yaw);
bool Tesseract_BeginHoardedSpark(PlayState* play, Actor* actor, s16* yaw);
void Tesseract_WindingThreadBegin(PlayState* play, const Actor* actor);
bool Tesseract_ShadowTwinVisible(PlayState* play, Actor* wolf, const Vec3f* feet);
void Tesseract_BorrowedMomentShot(PlayState* play, const Actor* shot);
bool Tesseract_SpendBorrowedMoment(const Actor* actor);
bool Tesseract_AdvanceWolfosChannel(PlayState* play, Actor* actor);
bool Tesseract_MotespunStep(PlayState* play, Actor* actor);
bool Tesseract_AdvanceMotespun(PlayState* play, Actor* actor);
bool Tesseract_MotespunMarker(PlayState* play, Actor* actor, Vec3f* position, bool* armed);
s16 Tesseract_BeginSnareline(PlayState* play, Actor* actor, s16 yaw);
bool Tesseract_AdvanceSnareline(PlayState* play, Actor* actor);
bool Tesseract_SnarelineMarker(PlayState* play, Actor* actor, Vec3f* center, f32* span, f32* knot);
bool Tesseract_BeginDrumNeedle(PlayState* play, Actor* actor, s16* yaw);
bool Tesseract_CreatureCastWindingUp(const Actor* actor);
s16 Tesseract_BeginCreatureFieldCast(PlayState* play, Actor* actor, s16 yaw);
bool Tesseract_CreatureGroundRooted(PlayState* play, const Actor* actor);
void Tesseract_BuriedHookFlinch(PlayState* play, Player* player, bool hammerWindup);
bool Tesseract_BuriedHookPull(PlayState* play, Player* player);
void Tesseract_CreatureHazard(PlayState* play, Actor* actor, s16 yaw);
void Tesseract_FadingCrestPause(PlayState* play, const Actor* actor);
void Tesseract_UpdateCreatureHazards(PlayState* play, Actor* actor);
f32 Tesseract_CreatureTerrainSpeed(PlayState* play, const Actor* fighter);
f32 Tesseract_CreatureElementSpeed(PlayState* play, const Actor* fighter);

#ifdef __cplusplus
}

void Tesseract_CreatureFairySavedHit(PlayState* play, const Collider* receiver, const ColliderInfo* info);
#endif
