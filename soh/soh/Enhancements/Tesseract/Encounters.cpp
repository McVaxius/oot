#include "Encounters.h"
#include "Campaign.h"
#include "Companions.h"
#include "Darunia.h"
#include "Gear.hpp"
#include "HeroCombat.h"
#include "Progression.h"
#include "Saria.h"
#include "Story.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ObjectExtension/ActorListIndex.h"
#include "soh/ObjectExtension/ActorMaximumHealth.h"
#include "soh/ObjectExtension/ObjectExtension.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include "soh/frame_interpolation.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <initializer_list>
#include <random>
#include <string>
#include <string_view>

extern "C" {
#include "global.h"
#include "overlays/actors/ovl_Arms_Hook/z_arms_hook.h"
#include "overlays/actors/ovl_Boss_Dodongo/z_boss_dodongo.h"
#include "overlays/actors/ovl_Boss_Goma/z_boss_goma.h"
#include "overlays/actors/ovl_Boss_Sst/z_boss_sst.h"
#include "overlays/actors/ovl_En_Anubice_Fire/z_en_anubice_fire.h"
#include "overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "overlays/actors/ovl_En_Bili/z_en_bili.h"
#include "overlays/actors/ovl_En_Bom/z_en_bom.h"
#include "overlays/actors/ovl_En_Boom/z_en_boom.h"
#include "overlays/actors/ovl_En_Dekubaba/z_en_dekubaba.h"
#include "overlays/actors/ovl_En_Dodongo/z_en_dodongo.h"
#include "overlays/actors/ovl_En_M_Fire1/z_en_m_fire1.h"
#include "overlays/actors/ovl_En_M_Thunder/z_en_m_thunder.h"
#include "overlays/actors/ovl_Magic_Fire/z_magic_fire.h"
#include "overlays/actors/ovl_En_Eiyer/z_en_eiyer.h"
#include "overlays/actors/ovl_En_Firefly/z_en_firefly.h"
#include "overlays/actors/ovl_En_Ishi/z_en_ishi.h"
#include "overlays/actors/ovl_En_Test/z_en_test.h"
#include "overlays/actors/ovl_En_Tite/z_en_tite.h"
#include "overlays/actors/ovl_En_Wf/z_en_wf.h"
#include "overlays/actors/ovl_En_Zf/z_en_zf.h"
#include "overlays/effects/ovl_Effect_Ss_KiraKira/z_eff_ss_kirakira.h"
s32 BgCheck_SphVsFirstWall(CollisionContext* colCtx, Vec3f* center, f32 radius);
void EnEiyer_DiveAttack(EnEiyer* thisx, PlayState* play);
void EnFirefly_DiveAttack(EnFirefly* thisx, PlayState* play);
extern PlayState* gPlayState;
float OTRGetAspectRatio(void);
}

static void DrawShallows(PlayState* play);

namespace {
constexpr u8 NativePackSize = 2;
constexpr u8 MaxNativePackSize = 4;
static_assert(TESS_RECRUIT_COUNT <= 64);
constexpr f32 NamedLeadGrowth = 1.15f;
constexpr f32 ToweringLeadScale = 1.25f;
constexpr u16 CreatureDefenseRules = 4;
constexpr u16 CreatureElementRules = 5;
constexpr u16 CreaturePackRules = 6;
constexpr u16 VenomousRules = 8;
constexpr u16 CreatureElementSuffixRules = 9;
constexpr u16 CreatureSeedRules = 10;
constexpr u16 CreatureFeigningRules = 14;
constexpr u16 CreatureRiphunterRules = 16;
constexpr u16 CreaturePackSuffixRules = 17;
constexpr u16 CreatureRallySplitRules = 19;
constexpr u16 CreatureDuelRules = 22;
constexpr u16 CreatureFocusRules = 25;
constexpr u16 CreatureSupplyRules = 28;
constexpr u16 CreatureDodgeFlankRules = 31;
constexpr u16 CreatureWitnessRules = 35;
constexpr u16 CreatureFormationRules = 37;
constexpr u16 CreatureCastRules = 39;
constexpr u16 CreatureFollowupCastRules = 42;
constexpr u16 CreatureFieldCastRules = 45;
constexpr u16 CreatureLowHealthRules = 47;
constexpr u16 CreatureStingerRules = 48;
constexpr u16 CreaturePowerDrainRules = 66;
constexpr u16 CreatureOpeningPressureRules = 50;
constexpr u16 CreatureSplitTellRules = 53;
constexpr u16 CreatureWaitingBladeRules = 52;
constexpr u8 WaitingBladeMaximumTicks = 60;
constexpr u16 CreaturePressureArmorRules = 55;
constexpr u16 CreatureSunderingRules = 57;
constexpr u16 CreatureRearingRules = 58;
constexpr u16 CreatureKeeseReactionRules = 60;
constexpr u16 CreatureTerrainTacticsRules = 62;
constexpr u16 CreatureDimmingWardsRules = 63;
constexpr u16 CreaturePositioningRules = 65;
constexpr u16 CreatureHauntboundRules = 66;
constexpr u16 CreatureLaneCastRules = 69;
constexpr u16 CreatureLateDiveRules = 72;
constexpr u16 CreatureWolfosReactionRules = 67;
constexpr u16 CreaturePatternShellRules = 71;
constexpr u16 CreatureHarvestMoonRules = 75;
constexpr u16 CreatureFadingCrestRules = 75;
constexpr u16 CreatureMoonstruckRules = 76;
constexpr u16 CreatureColdShoulderRules = 76;
constexpr u16 CreatureDrumNeedleRules = 77;
constexpr u16 CreatureSuddenSilenceRules = 77;
constexpr u16 CreatureThreeShellsRules = 79;
constexpr u16 CreatureEchoChamberRules = 79;
constexpr u16 CreatureMarkedRules = 80;
constexpr u16 CreatureCrossedWardRules = 80;
constexpr u16 CreatureOpenfieldRules = 82;
constexpr u16 CreatureBeaconRules = 82;
constexpr u16 CreatureDeepBreathRules = 84;
constexpr u16 CreatureHollowCallRules = 84;
constexpr u16 CreatureAfterimageRules = 85;
constexpr u16 CreatureUnsteadyCrownRules = 85;
constexpr u16 CreatureEchoingRules = 87;
constexpr u16 CreatureOpenSeamRules = 87;
constexpr u16 CreatureVeiledRules = 89;
constexpr u16 CreatureHollowStepRules = 89;
constexpr u16 CreatureGlassHallRules = 91;
constexpr u16 CreatureHoardedSparkRules = 91;
constexpr u16 CreatureLastLanternRules = 172;
constexpr s16 LastLanternWarning = 16;
constexpr u16 CreatureConcealmentRules = 93;
constexpr u16 CreatureFogcallerRules = 95;
constexpr u16 CreatureRunecladRules = 95;
constexpr u16 CreatureFairFightRules = 97;
constexpr u32 FairFightDuration = 180;
constexpr u32 FairFightPairWindow = 100;
constexpr Color_RGBA8 FairFightColor{ 255, 122, 38, 255 };
constexpr u16 CreatureReviversBaneRules = 97;
constexpr u32 ReviversBaneFrames = 40;
constexpr u16 CreatureChannelRules = 99;
constexpr u16 CreatureMotespunRules = 101;
constexpr u8 MotespunWarningTicks = 8;
constexpr u16 CreatureSnarelineRules = 101;
constexpr u16 CreatureWoundCollectorRules = 103;
constexpr u16 CreatureBorrowedMomentRules = 104;
constexpr u16 CreatureRivenTetherRules = 106;
constexpr u16 CreatureShortFuseRules = 138;
constexpr u16 CreatureVanishingRingRules = 138;
constexpr u16 CreatureRunningTrackRules = 112;
constexpr u16 CreaturePathcuttingRules = 112;
constexpr u16 CreatureWallBounceRules = 114;
constexpr u16 CreatureCrossfireRules = 114;
constexpr u16 CreatureShadowTwinRules = 116;
constexpr u16 CreatureBuriedHookRules = 117;
constexpr u16 CreatureGuardRules = 119;
constexpr u16 CreatureSplitShieldRules = 144;
constexpr u16 CreatureSightRules = 121;
constexpr u16 CreatureRockGardenRules = 189;
constexpr u16 CreatureReturningTidesRules = 176;
constexpr u16 CreatureBrokenMirrorRules = 170;
constexpr u16 CreatureWovenCageRules = 165;
constexpr u16 CreatureShallowskippingRules = 179;
constexpr u16 CreatureSafeShoreRules = 180;
constexpr u16 CreatureFallenCrownRules = 160;
constexpr u16 CreatureSecondThrustRules = 162;
constexpr u16 CreatureOffbeatRules = 164;
constexpr u16 CreatureRaisedHeelRules = 187;
constexpr u16 CreatureLastWatchRules = 184;
constexpr u16 CreatureSaltboundRules = 183;
constexpr u32 SaltboundWetTicks = 120;
constexpr u16 CreatureGripRules = 174;
constexpr u16 CreatureHighPerchRules = 188;
constexpr u32 GripTicks = 90;
constexpr Color_RGBA8 GripColor{ 239, 156, 86, 255 };
constexpr s16 FallenCrownTelegraphTicks = 4;
constexpr u16 CreatureSilentHuntRules = 156;
constexpr u16 CreatureShelteringRules = 138;
constexpr u16 CreatureRestlessRules = 127;
constexpr u16 CreatureQuickResetRules = 138;
constexpr u16 CreatureStolenBreathRules = 146;
constexpr u32 StolenBreathTicks = 180;
constexpr s16 StolenBreathMagic = 4;
constexpr Color_RGBA8 StolenBreathColor{ 176, 151, 237, 255 };
constexpr u16 CreatureBurningOathRules = 142;
constexpr u16 CreatureWindingThreadRules = 145;
constexpr u16 CreatureWardedFeetRules = 150;
constexpr u16 CreatureHeavyMaskRules = 151;
constexpr u16 CreatureLowArchRules = 154;
constexpr u16 EncounterDamageRules = 190;
constexpr f32 HeavyMaskLowHeight = 30.0f;
constexpr u32 BellTollFrames = 60;
constexpr Color_RGBA8 BellTollColor{ 255, 183, 44, 255 };
constexpr Color_RGBA8 ReformingColor{ 192, 132, 255, 255 };
constexpr f32 BrokenPatternStep = 36.0f;
constexpr u32 BrokenPatternMoveTicks = 12;
constexpr u32 SpentShellOpeningTicks = 56;
constexpr u32 OpenSeamTicks = 56;
constexpr Color_RGBA8 SpentShellColor{ 240, 214, 165, 255 };
constexpr u32 PotionWatchWindow = 90;
constexpr u8 PotionWatchTurnTicks = 14;
constexpr f32 PotionWatchRange = 150.0f;
constexpr f32 PotionWatchHeight = 90.0f;
constexpr Color_RGBA8 MarkedPreyColor{ 255, 109, 119, 255 };
constexpr Color_RGBA8 PotionWatchColor{ 255, 184, 93, 255 };
constexpr u8 HardenedArmorThreshold = 4;
constexpr u8 HardenedArmorStrength = 2;
constexpr u32 HardenedArmorTicks = 120;
constexpr u8 UnravelingArmorLayers = 2;
constexpr u32 LowHealthWindow = 100;
constexpr f32 PanickedRetreatDistance = 48.0f;
constexpr Color_RGBA8 WrathfulTell{ 250, 99, 78, 255 };
constexpr Color_RGBA8 PanickedTell{ 236, 200, 115, 255 };
constexpr s16 RootcallMarkTicks = 32;
constexpr u8 RootcallDwellTicks = 15;
constexpr u32 RootcallRootTicks = 18;
constexpr f32 TimewornDiveRange = 168.0f;
constexpr s16 TimewornMissRecovery = 20;
constexpr f32 LastStepCloseRange = 96.0f;
constexpr Color_RGBA8 LastStepColor{ 113, 225, 164, 255 };
constexpr f32 RootcallRadius = 32.0f;
constexpr s16 MaskWardTicks = 42;
constexpr s16 WovenCageTicks = 48;
constexpr u32 WovenCageWarningTicks = 9;
constexpr int WovenCageGapHalfWidth = 0x2000;
constexpr f32 WovenCageRadius = 48.0f;
constexpr Color_RGBA8 RootcallColor{ 162, 226, 110, 255 };
constexpr Color_RGBA8 MaskWardColor{ 156, 191, 255, 255 };
constexpr f32 CreatureStoneGravity = 0.34f;
constexpr f32 GravelSpeed = 6.5f;
constexpr f32 ShardSpeed = 9.0f;
constexpr f32 LaneCastRange = 144.0f;
constexpr s16 LaneCastFlightTicks = 16;
constexpr s16 DrumPulseRadius = 58;
constexpr s16 NeedleFlightTicks = 14;
constexpr s16 NeedleRadius = 8;
constexpr s16 NeedleHalfHeight = 8;
constexpr f32 NeedleSpeed = 12.0f;
constexpr Color_RGBA8 DrumPulseColor{ 255, 190, 81, 255 };
constexpr Color_RGBA8 NeedleDartColor{ 119, 222, 255, 255 };
constexpr s16 TwinLaneOffset = 0x0900;
constexpr u32 UnspentWrathTicks = 150;
constexpr u8 UnspentWrathCap = 2;
constexpr Color_RGBA8 UnspentWrathColor{ 255, 92, 73, 255 };
constexpr Color_RGBA8 HoardedSparkColor{ 255, 108, 34, 255 };
constexpr Color_RGBA8 WatchtowerColor{ 144, 231, 255, 255 };
constexpr f32 RicochetSpeed = 7.5f;
constexpr f32 ThreadSpeed = 8.0f;
constexpr f32 ThreadRange = 92.0f;
constexpr f32 WindingThreadRange = 124.0f;
constexpr s16 ThreadFlightTicks = 12;
constexpr s16 WindingThreadFlightTicks = 16;
constexpr f32 SiphonSpeed = 10.0f;
constexpr f32 SparkSpeed = 17.0f;
constexpr f32 SharedFootingRange = 64.0f;
constexpr f32 ShieldLineRange = 95.0f;
constexpr u32 ShieldLineTicks = 24;
constexpr u32 AshenWitnessTicks = 90;
constexpr u32 BorrowedBladeTicks = 72;
constexpr u16 CreatureRetreatRules = 32;
constexpr u32 ChaserRepeatWindow = 220;
constexpr u32 ChaserPursuitWindow = 100;
constexpr u32 PouchsniffWindow = 160;
constexpr u32 GrudgingWindow = 128;
constexpr u32 RiphunterWindow = 48;
constexpr u8 PoisonTickInterval = 20;
constexpr u8 PoisonDuration = 3 * PoisonTickInterval;
constexpr u8 MildPoisonTickInterval = 60;
constexpr u8 MildPoisonDuration = 4 * MildPoisonTickInterval;
constexpr Color_RGBA8 PowerDrainColor{ 255, 196, 71, 255 };
constexpr Color_RGBA8 PoisonColor{ 130, 255, 80, 255 };
constexpr Color_RGBA8 StrongPoisonColor{ 210, 129, 255, 255 };
enum CreatureRoom : u8 { Forest = 1, Fire = 2, Jabu = 4 };

struct PackRoom {
    s16 scene;
    s8 room;
    s16 species;
    s16 params;
    s8 originals[MaxNativePackSize]; // Source room actor-list indices, in lead order.
    Vec3f additions[2 * MaxNativePackSize]; // The first nativeCount positions are used before recruitment.
    u8 region;
    const char* name;
    u8 creatureRoom;
    u8 namedReward;
    s8 adultOriginals[MaxNativePackSize] = { -1, -1, -1, -1 };
    u8 nativeCount = NativePackSize;
};

const PackRoom Rooms[] = {
    { SCENE_FOREST_TEMPLE, 0, ACTOR_EN_WF, static_cast<s16>(0xFF00), { 0, 1 },
      { { -23, 309, 361 }, { 249, 309, 407 }, { -35, 309, 510 }, { 267, 309, 496 } }, TESS_GEAR_FOREST,
      "Bramble", Forest, 0 },
    { SCENE_FIRE_TEMPLE, 0, ACTOR_EN_FIREFLY, 0, { 0, 4 },
      { { -105, 360, 12 }, { 105, 373, 12 }, { -78, 344, -84 }, { 78, 354, -84 } },
      TESS_GEAR_FIRE, "Cinderwing", Fire, 1 },
    // Lower Trail bend and slope. Leave the other red Tektites in their authored positions.
    { SCENE_DEATH_MOUNTAIN_TRAIL, 0, ACTOR_EN_TITE, TEKTITE_RED, { 9, 11 },
      { { -2050, 264, 1840 }, { -2040, 322, 1370 }, { -1930, 262, 2000 }, { -1890, 332, 1290 } },
      TESS_GEAR_REGION_COUNT, nullptr, 0, TESS_GEAR_NAMED_ROOMS, { 7, 6 } },
    // The Boomerang room's Stingers share a flat floor beyond the shutter.
    { SCENE_JABU_JABU, 9, ACTOR_EN_EIYER, 0xA, { 0, 1, 2, 3 },
      { { 1462, -340, -4790 }, { 1670, -340, -4790 }, { 1462, -340, -4590 }, { 1670, -340, -4590 },
        { 1490, -340, -4730 }, { 1630, -340, -4730 }, { 1490, -340, -4640 }, { 1630, -340, -4640 } },
      TESS_GEAR_WATER, "Stinger", Jabu, 2, { -1, -1, -1, -1 }, MaxNativePackSize },
};

struct CreatureAffix {
    TesseractCreatureAffix id;
    u8 rooms;
    const char* name;
    const char* effect;
    const char* warning;
};

constexpr CreatureAffix Affixes[] = {
    { TESS_CREATURE_FLEET, Forest | Fire, "Fleet", "Super Speed during pursuit", "It picks up speed after the tell!" },
    { TESS_CREATURE_BOUNDING, Forest, "Bounding", "Leaps across a gap", "It's about to leap!" },
    { TESS_CREATURE_SKITTERING, Forest, "Skittering", "Sidesteps nearby projectile impacts", "It moves when a shot lands nearby!" },
    { TESS_CREATURE_CHARGING, Forest, "Charging", "Plants its feet, then charges", "Clear its charge lane!" },
    { TESS_CREATURE_CIRCLING, Forest, "Circling", "Flanks a raised shield", "It's circling your guard!" },
    { TESS_CREATURE_RETREATING, Forest, "Retreating", "Backs away after a block", "It backs off when you block!" },
    { TESS_CREATURE_CORNERING, Forest, "Cornering", "Approaches from the open side", "It's cutting off the open floor!" },
    { TESS_CREATURE_RELENTLESS, Forest, "Relentless", "Quickly recovers from a stopped dash", "It's already coming back!" },
    { TESS_CREATURE_CREEPING, Forest, "Creeping", "Creeps forward in a long feint", "Wait for the real swing!" },
    { TESS_CREATURE_WAYWARD, Forest, "Wayward", "Changes lanes before swinging", "Watch the change of direction!" },
    { TESS_CREATURE_TOWERING, Forest | Fire, "Towering", "Extra Large with longer reach", "Watch its reach!" },
    { TESS_CREATURE_DIMINUTIVE, Forest | Fire, "Diminutive", "Smaller body and hitboxes", "Aim at its smaller body!" },
    { TESS_CREATURE_HULKING, Forest, "Hulking", "Slow windup with a staggering blow", "Get clear before the heavy slash!" },
    { TESS_CREATURE_ANCHORFOOT, Forest, "Anchorfoot", "Resists being pushed while grounded", "It braces on the ground!" },
    { TESS_CREATURE_LIGHTFOOT, Forest, "Lightfoot", "Recovers quickly after a leap", "Be ready as it lands!" },
    { TESS_CREATURE_LONGARMED, Forest, "Longarmed", "Reaches farther during its swing", "Give its claws more room!" },
    { TESS_CREATURE_LOWGUARD, Forest, "Lowguard", "Ducks high projectiles", "Aim low when it crouches!" },
    { TESS_CREATURE_LOW_ARCH, Forest, "of the Low Arch",
      "Crawls toward a visible foe under high projectiles", "Aim low while it crawls!" },
    { TESS_CREATURE_HIGHGUARD, Forest, "Highguard", "Raises a guard against overhead swings", "Strike around its raised guard!" },
    { TESS_CREATURE_BROADSIDE, Forest, "Broadside", "Sweeps a wider arc more slowly", "Back away from the wide sweep!" },
    { TESS_CREATURE_NEEDLEPOINT, Forest, "Needlepoint", "Thrusts farther in a narrow lane", "Step to the side of its thrust!" },
    { TESS_CREATURE_SECOND_BELL, Forest, "of the Second Bell", "A blocked pulse rings again", "A block can trigger another pulse!" },
    { TESS_CREATURE_BROKEN_TEETH, Forest, "of Broken Teeth", "Spits fragments at low health", "Watch for the scatter!" },
    { TESS_CREATURE_FALLING_LEAF, Fire, "of the Falling Leaf", "Drifts sideways late in its dive", "The dive is veering sideways!" },
    { TESS_CREATURE_HIGH_PERCH, Fire, "of the High Perch",
      "Fires from a supported ledge and falls to the stairs after a stagger",
      "Block the shot or knock it down from the ledge!" },
    { TESS_CREATURE_LONG_SHADOW, Forest, "of the Long Shadow", "A shadow lane slows movement", "Stay clear of the shadow lane!" },
    { TESS_CREATURE_SPLINTERS, Forest, "of Splinters", "A shield impact leaves splinters", "Move away from the shield impact!" },
    { TESS_CREATURE_BRIAR_PATCH, Forest, "of the Briar Patch", "Leaves briars when it backs out", "Watch the ground where it withdrew!" },
    { TESS_CREATURE_OPEN_GRATE, Forest, "of the Open Grate", "Its charge ends in an upward gust", "Stand clear when the charge ends!" },
    { TESS_CREATURE_STONE_RAIN, Forest, "of Stone Rain", "A stagger marks falling stones", "Look out for those marked spots!" },
    { TESS_CREATURE_RETURNING_SPARKS, Forest, "of Returning Sparks", "A missed spark returns once", "The spark can come back!" },
    { TESS_CREATURE_CRACKED_FLOOR, Forest, "of the Cracked Floor", "A missed heavy slash causes a tremor", "Move clear of the missed swing!" },
    { TESS_CREATURE_IRONHIDE, Forest, "Ironhide", "Resists basic hits until an impact breaks its guard", "A hammer or blast can break its armor!" },
    { TESS_CREATURE_GLASSBACK, Forest, "Glassback", "Resists front hits and takes extra damage from behind", "Try striking from behind!" },
    { TESS_CREATURE_PLATED, Forest, "Plated", "Deflects one light shot each time it raises its guard", "The raised plates turn aside the first light shot!" },
    { TESS_CREATURE_HIDEBOUND, Forest, "Hidebound", "Resists slashes and takes normal impact damage", "Try a blunt weapon instead!" },
    { TESS_CREATURE_BRISTLING, Forest, "Bristling", "Counters nearby contact after bracing", "Step back when it braces!" },
    { TESS_CREATURE_PRISMATIC, Forest, "Prismatic", "Resists the last element until staggered", "Change elements or stagger it!" },
    { TESS_CREATURE_GROUNDED, Forest, "Grounded", "Cuts off airborne knock-up and staggers longer", "A stun holds it for longer!" },
    { TESS_CREATURE_WARDED, Forest | Fire, "Warded", "A renewing ward absorbs one spell or elemental arrow", "Watch for its ward to fade!" },
    { TESS_CREATURE_STEADFAST, Forest, "Steadfast", "Recovers from stagger faster near its pack", "Split it from the pack first!" },
    { TESS_CREATURE_EXPOSED, Forest, "Exposed", "Starts vulnerable and gains armor when its first attack lands", "Strike early and block its claws!" },
    { TESS_CREATURE_CINDERING, Forest, "Cindering", "Committed claw hits add Fire damage", "The burning claws are about to swing!" },
    { TESS_CREATURE_FROSTBITTEN, Fire, "Frostbitten", "Its marked dive briefly Slows on a hit", "Block or dodge its cold dive!" },
    { TESS_CREATURE_DRENCHED, Forest, "Drenched", "Resists Fire and takes extra Ice damage", "Try Ice instead of Fire!" },
    { TESS_CREATURE_LUMINOUS, Forest, "Luminous", "A heavy guard break releases a light ring", "Step back after breaking its guard!" },
    { TESS_CREATURE_PENUMBRA, Forest, "Penumbra", "A marked flank slash adds Shadow damage", "Turn to face its shadowed flank!" },
    { TESS_CREATURE_VENOMOUS, Jabu, "Venomous", "Its marked sting inflicts brief Poison", "Block or dodge its green sting!" },
    { TESS_CREATURE_STEAMING, Forest, "Steaming", "Leaves a slowing vapor trail after its dash", "Keep out of the vapor behind its dash!" },
    { TESS_CREATURE_EMBERCLAD, Forest, "Emberclad", "Heavy impacts break its armor and leave fire", "Break its armor with impact and clear the flames!" },
    { TESS_CREATURE_RIMECLAD, Forest, "Rimeclad", "Leaves slowing frost where it lands", "Give its landing spot room!" },
    { TESS_CREATURE_DOMINANT, Forest | Fire, "Dominant", "Nearby packmates recover from stagger faster while it stands", "Separate it from the others before stunning them!" },
    { TESS_CREATURE_MINDER, Forest, "Minder", "Moves to cover a wounded packmate during its own recovery", "It covers wounded packmates as it recovers!" },
    { TESS_CREATURE_VANGUARD, Forest, "Vanguard", "Nearby packmates follow behind its first charge", "Clear the lane when the pack follows!" },
    { TESS_CREATURE_SCAVENGING, Forest, "Scavenging", "Heals a little when a nearby packmate falls", "It recovers health when allies fall close by!" },
    { TESS_CREATURE_WATCHFUL, Forest, "Watchful", "Warns packmates of an incoming arrow or seed", "Watch for the pack to guard when you fire!" },
    { TESS_CREATURE_FLOCKING, Forest, "Flocking", "Moves back toward its pack when the player isolates it", "Keep it separated from its pack!" },
    { TESS_CREATURE_COMPETITIVE, Forest, "Competitive", "Quickens its next attack if a packmate struck first", "The pack's first hit can quicken its next slash!" },
    { TESS_CREATURE_SENTINEL, Forest, "Sentinel", "Holds position and intercepts approaches to the back line", "It guards the wolves behind it!" },
    { TESS_CREATURE_SIGNALBRIGHT, Forest, "Signalbright", "Calls visibly, then marks its target for packmates", "Watch for the call and get away from the pack!" },
    { TESS_CREATURE_TRUCEBOUND, Forest, "Trucebound", "Briefly backs out of range when its last packmate falls", "It gives ground when its last packmate falls!" },
    { TESS_CREATURE_LAST_CINDER, Forest, "of the Last Cinder", "Leaves a marked fire patch on defeat", "Give its last flames room!" },
    { TESS_CREATURE_COLD_WAKE, Forest, "of the Cold Wake", "Leaves a field that weakens Fire hits on defeat", "Use Fire outside its cold wake!" },
    { TESS_CREATURE_FLOOD_MARK, Forest, "of the Flood Mark", "The first Water hit can push the nearby lead back", "Step back before hitting it with Water!" },
    { TESS_CREATURE_ROCK_GARDEN, Forest, "of the Rock Garden",
      "At half health, drops two low temporary rocks when the ground has a clear way around",
      "Go around the rocks or wait for them to disappear!" },
    { TESS_CREATURE_RETURNING_TIDES, Forest, "of Returning Tides",
      "The first Water hit releases a wave that pulls the lead if blocked", "Step out of the blue wave. Blocking it can pull you closer!" },
    { TESS_CREATURE_DRY_WELLSPRING, Forest, "of the Dry Wellspring", "Marked claws drain mana after a recent cast", "Guard its marked claws after casting!" },
    { TESS_CREATURE_STOLEN_LIGHT, Forest, "of Stolen Light", "Its frontal block weakens the attacker's next Light attack", "Strike around its guard to keep your Light!" },
    { TESS_CREATURE_TEMPERED_ASH, Forest, "of Tempered Ash", "Din's Fire grants Fire resistance until hit by Water", "Wash its fire resistance away with Water!" },
    { TESS_CREATURE_BITTER_WIND, Forest, "of the Bitter Wind", "Its knockback slash applies Slow", "Watch for the follow-up slash!" },
    { TESS_CREATURE_SOOT_RING, Forest, "of the Soot Ring", "Releases smoke when its first slash is interrupted", "Expect smoke when you stop its slash!" },
    { TESS_CREATURE_ICE_LENS, Forest, "of the Ice Lens", "Absorbs one Ice hit and sends an ice bolt back", "Move aside after its first Ice hit!" },
    { TESS_CREATURE_SECOND_VENOM, Jabu, "of the Second Venom", "A second sting while Poisoned inflicts stronger Poison", "Block its next dive while Poisoned!" },
    { TESS_CREATURE_FEIGNING, Forest, "Feigning", "Fakes a windup, pauses, then winds up again to slash", "Watch for the second windup before it swings!" },
    { TESS_CREATURE_RIPHUNTER, Forest, "Riphunter", "Briefly hunts the fighter who spent a Burst", "It goes after whoever just used a Burst!" },
    { TESS_CREATURE_EMPTY_BANNER, Forest, "of the Empty Banner", "Its frontal guard strengthens as packmates fall", "Strike around its guard as the pack falls!" },
    { TESS_CREATURE_RALLYING_CRY, Forest, "of the Rallying Cry", "Briefly armors the first nearby wounded packmate", "Watch for the cry when a packmate is wounded!" },
    { TESS_CREATURE_SPLIT_PACK, Forest, "of the Split Pack", "Sends its nearest available packmate around its target", "Watch for a packmate circling around you!" },
    { TESS_CREATURE_GRUDGING, Forest, "Grudging", "Pursues the fighter who last staggered it", "It goes after the fighter who staggered it!" },
    { TESS_CREATURE_DUELIST, Forest, "Duelist", "Controls distance against the fighter targeting it", "Watch its spacing when you lock on!" },
    { TESS_CREATURE_STRAGGLEHOUND, Forest, "Stragglehound", "Closes on isolated fighters", "Stay near your allies to avoid its pursuit!" },
    { TESS_CREATURE_FRONTBREAKER, Forest, "Frontbreaker", "Closes on guarding fighters to slash at their guard", "Expect pressure when you raise your guard!" },
    { TESS_CREATURE_POUCHSNIFF, Forest, "Pouchsniff", "Pursues the fighter who just used a combat supply", "It goes after the fighter who used the supply!" },
    { TESS_CREATURE_WARDSEEKER, Forest, "Wardseeker", "Closes on fighters with a live ward", "It goes after allies with a ward!" },
    { TESS_CREATURE_CHASER, Forest, "Chaser", "Follows Link after repeated dodges away from its tell", "It follows when you dodge away twice!" },
    { TESS_CREATURE_BACKBITER, Forest, "Backbiter", "Closes on an exposed flank and turns slowly into its slash", "Watch your flank as it turns to strike!" },
    { TESS_CREATURE_REAR_GUARD, Forest, "of the Rear Guard", "Speeds nearby packmates' retreat with a warning cry", "Its warning makes the pack retreat faster!" },
    { TESS_CREATURE_FALSE_RETREAT, Forest, "of the False Retreat", "Withdraws before calling the pack back", "It calls the pack back after retreating!" },
    { TESS_CREATURE_ASHEN_WITNESSES, Fire, "of Ashen Witnesses", "Marks the fighter who defeats a nearby packmate with elemental weakness", "Keep the marked fighter away from elemental attacks!" },
    { TESS_CREATURE_BORROWED_BLADE, Forest, "of the Borrowed Blade", "Briefly hits harder after a packmate is parried", "It hits harder after you parry a packmate!" },
    { TESS_CREATURE_SHARED_FOOTING, Forest, "of Shared Footing", "Its brace halves knockback for nearby grounded packmates", "Its brace steadies the pack beside it!" },
    { TESS_CREATURE_SHIELD_LINE, Forest, "of the Shield Line", "Nearby packmates raise their guard during its slash", "The pack guards while it swings!" },
    { TESS_CREATURE_BELLHEADED, Forest, "Bellheaded", "Rings before a short interrupting pulse",
      "Back away or guard when you hear the bell!" },
    { TESS_CREATURE_GRAVELSPITTING, Forest, "Gravelspitting", "Throws one slow arcing stone",
      "Move aside while its stone is in the air!" },
    { TESS_CREATURE_SHARDCAST, Forest, "Shardcast", "Fires three shards after a stationary windup",
      "Interrupt its crouch or dodge the spread!" },
    { TESS_CREATURE_RICOCHETING, Forest, "Ricocheting", "Bounces one shot off a flat, clear floor",
      "Watch for the shot to bounce once!" },
    { TESS_CREATURE_THREADCASTING, Forest, "Threadcasting", "A short tether slows the first fighter it hits",
      "Block the tether or move out of its short reach!" },
    { TESS_CREATURE_SIPHONING, Forest, "Siphoning", "Recovers health when its marked shot deals damage",
      "Block the green shot to stop it healing!" },
    { TESS_CREATURE_SPARKTHROWING, Forest, "Sparkthrowing", "Charges visibly before firing a fast bolt",
      "Dodge when the bright charge reaches its peak!" },
    { TESS_CREATURE_ROOTCALLING, Forest, "Rootcalling", "Roots a grounded fighter who stays on its mark",
      "Leave the marked floor before its roots close!" },
    { TESS_CREATURE_MASKWEAVING, Forest, "Maskweaving", "Channels a ward against elemental attacks",
      "Interrupt the cast with a weapon or Hookshot!" },
    { TESS_CREATURE_WOVEN_CAGE, Forest, "of the Woven Cage",
      "Raises a temporary ward with a marked opening", "Strike through the gap between the gold lights!" },
    { TESS_CREATURE_BROKEN_MIRROR, Forest, "of the Broken Mirror",
      "Returns the lead's first eligible elemental arrow, then takes extra spell damage",
      "Expect a paid Fire, Ice or Light Arrow back. Use spells after the mirror breaks!" },
    { TESS_CREATURE_WRATHFUL, Forest, "Wrathful", "Hits harder for a short time after being wounded",
      "Guard its claws until the red sparks fade!" },
    { TESS_CREATURE_PANICKED, Forest, "Panicked", "Tries to retreat when first wounded to low health",
      "It tries to back away when weakened!" },
    { TESS_CREATURE_PATIENT_STINGER, Jabu, "of the Patient Stinger",
      "Recovers longer after a missed dive and poisons on its next hit",
      "Dodge the dive, then guard against its next sting!" },
    { TESS_CREATURE_OVERREACH, Jabu, "of the Overreach",
      "Recovers longer when its full dive is dodged", "Roll or hop out of its dive's path!" },
    { TESS_CREATURE_WOUNDTIGHT, Forest, "Woundtight", "Its first slash winds up faster after a visible call",
      "Watch for its first call and guard early!" },
    { TESS_CREATURE_BLOODIED, Forest, "Bloodied", "Closes faster on a wounded lead but eases off a healthy one",
      "Keep the lead above half health to slow its pursuit!" },
    { TESS_CREATURE_WAITING_BLADE, Forest, "of the Waiting Blade",
      "Waiting before its first claw swing makes it push shields harder",
      "Its first claw swing pushes harder the longer it waits!" },
    { TESS_CREATURE_SPLIT_TELL, Forest, "of the Split Tell", "Recovering feint breaks to a clean side hit",
      "Circle to its side during the false opening!" },
    { TESS_CREATURE_THIRD_BEAT, Forest, "of the Third Beat", "Every third slash warns longer and staggers harder",
      "Count the slashes and guard on the third!" },
    { TESS_CREATURE_HARDENED, Forest, "Hardened", "Gains temporary armor after surviving a heavy hit",
      "Wait for its armor to wear off before attacking again!" },
    { TESS_CREATURE_UNRAVELING, Forest, "Unraveling", "Loses an armor layer each time it survives a stagger",
      "Stagger it to strip its armor!" },
    { TESS_CREATURE_SUNDERING, Jabu, "Sundering", "A landed dive weakens the target's active Wound Knot armor",
      "Its dive weakens Wound Knot armor after it hits!" },
    { TESS_CREATURE_BREATHLESS, Forest, "Breathless", "Recovers after a quick opening slash",
      "Dodge its quick opening slash, then strike while it recovers!" },
    { TESS_CREATURE_REARING, Forest, "Rearing", "Raises its first claw sweep late in the windup",
      "Dodge when it raises its claws!" },
    { TESS_CREATURE_MARKED_PREY, Fire, "of the Marked Prey",
      "Marks the first fighter it hits and dives at them sooner",
      "Guard the first dive or move away when it marks you!" },
    { TESS_CREATURE_POTION_WATCH, Fire, "of the Potion Watch", "Turns toward a nearby fighter who uses a potion",
      "It turns to watch whoever uses a potion nearby!" },
    { TESS_CREATURE_LEDGEWISE, Forest, "Ledgewise", "Moves onto stable ground near a drop",
      "It backs away from ledges!" },
    { TESS_CREATURE_WALLGUARD, Forest, "Wallguard", "Turns to face you with a wall at its back",
      "It holds against the wall and turns to face you!" },
    { TESS_CREATURE_DIMMING_WARDS, Forest, "of Dimming Wards", "Its claws shorten the target's Fairy Aegis or Shield Stance",
      "Block with Link's shield to preserve ally wards!" },
    { TESS_CREATURE_GATEWATCHING, Forest, "Gatewatching", "Holds near its starting position until you are within reach",
      "It holds its ground until you move in close!" },
    { TESS_CREATURE_CROWDSHY, Forest, "Crowdshy", "Steps out of crowded ground before attacking",
      "Watch for its retreat when the pack closes in!" },
    { TESS_CREATURE_HAUNTBOUND, Forest, "Hauntbound", "Drifts away from direct Light damage before attacking again",
      "Strike it with Light to make it retreat!" },
    { TESS_CREATURE_POWER_DRAIN, Jabu, "of the Power Drain",
      "The first gold dive that hurts a fighter drains up to 3 Power",
      "Block or dodge the gold dive to keep your Power!" },
    { TESS_CREATURE_SOUNDING, Forest, "Sounding", "Turns faster toward unseen weapon hits and tracked shots",
      "It turns quickly toward hits from outside its view!" },
    { TESS_CREATURE_STAGGER_DEBT, Forest, "of the Stagger Debt",
      "Every third weak stagger leaves a longer opening",
      "Land three weak hits that stagger it to expose a longer opening!" },
    { TESS_CREATURE_TWIN_LANES, Forest, "of the Twin Lanes", "Alternates its shots between two marked lanes",
      "Watch the sparks to see which lane it will fire down!" },
    { TESS_CREATURE_UNSPENT_WRATH, Forest, "of Unspent Wrath",
      "An interrupted cast adds up to 2 claw damage for 150 ticks",
      "Guard its claws while the red sparks last!" },
    { TESS_CREATURE_BROKEN_PATTERN, Forest, "of the Broken Pattern",
      "Sidesteps after two committed slashes at the same fighter",
      "Expect a sidestep after its second slash at the same fighter!" },
    { TESS_CREATURE_SPENT_SHELL, Forest, "of the Spent Shell",
      "Leaves its guard open after its first stone deals damage",
      "Strike while it recovers from its first landed stone!" },
    { TESS_CREATURE_TIMEWORN, Jabu, "Timeworn", "Starts its dive from farther away and recovers longer after a miss",
      "Dodge the long dive and strike while it recovers!" },
    { TESS_CREATURE_LAST_STEP, Jabu, "of the Last Step",
      "A close dive briefly snares you when it lands after your dodge",
      "Move early or block to avoid the snare!" },
    { TESS_CREATURE_HARVEST_MOON, Forest, "of the Harvest Moon",
      "Its first successful low-health cast draws up to 3 HP from one healthy packmate",
      "Interrupt the cast or split it from the pack!" },
    { TESS_CREATURE_FADING_CREST, Forest, "of the Fading Crest",
      "Loses ranged resistance after each stone until it pauses",
      "Shoot just after it throws a stone!" },
    { TESS_CREATURE_MOONSTRUCK, Forest, "Moonstruck",
      "Alternates high and low claw sweeps",
      "Watch its forequarters to read the next sweep!" },
    { TESS_CREATURE_COLD_SHOULDER, Forest, "of the Cold Shoulder",
      "Turns away and presents a resistant side to the first Ice hit",
      "Its first Ice hit deals less damage!" },
    { TESS_CREATURE_DRUM_NEEDLE, Forest, "of Drum and Needle",
      "Alternates a marked close pulse and a single aimed dart",
      "Step beyond the ring or move sideways out of the dart's lane!" },
    { TESS_CREATURE_SUDDEN_SILENCE, Forest, "of the Sudden Silence",
      "A timed shield counter against its bolt seals casting for 150 frames",
      "Block its bolt just before impact, then strike!" },
    { TESS_CREATURE_THREE_SHELLS, Forest, "of Three Shells",
      "Three armor layers blunt physical hits. A heavy guard break sheds one.",
      "Break its raised guard with heavy hits!" },
    { TESS_CREATURE_ECHO_CHAMBER, Forest, "of the Echo Chamber",
      "Its sonic pulse deals more damage when it hits near a wall.",
      "Stay away from walls when it rings!" },
    { TESS_CREATURE_MARKED, Forest, "Marked",
      "Weak to Fire and Navi's Light magic\nFaster slashes until a weakness lands",
      "Use Fire or Navi's Light magic to slow its slashes!" },
    { TESS_CREATURE_CROSSED_WARD, Forest, "of the Crossed Ward",
      "A physical stagger briefly removes its magic resistance",
      "Stagger it with a physical hit, then use magic!" },
    { TESS_CREATURE_OPENFIELD, Forest, "Openfield", "Seeks clear space before attempting a charge",
      "Watch where it moves before it charges!" },
    { TESS_CREATURE_BEACON, Forest, "of the Beacon",
      "Its first threshold hit sends a visible invitation for eligible packmates to approach.",
      "Split it from its pack before dropping it to half health!" },
    { TESS_CREATURE_DEEP_BREATH, Forest, "of the Deep Breath",
      "A long slash briefly slows its recovery",
      "Dodge both swipes, then strike while it recovers!" },
    { TESS_CREATURE_HOLLOW_CALL, Forest, "of the Hollow Call",
      "Places false footsteps on nearby open ground during the fight.",
      "Those footsteps are a decoy. Watch the real Wolfos!" },
    { TESS_CREATURE_AFTERIMAGE, Forest, "Afterimage",
      "Leaves a harmless decoy where its charge begins.",
      "The pale silhouette is a decoy. Track the moving Wolfos!" },
    { TESS_CREATURE_UNSTEADY_CROWN, Jabu, "of the Unsteady Crown",
      "Takes less damage on the floor", "Hit it while it is airborne!" },
    { TESS_CREATURE_ECHOING, Forest, "Echoing",
      "Repeats a committed slash once with less damage.", "Watch for the second howl before its echoing slash!" },
    { TESS_CREATURE_OPEN_SEAM, Forest, "of the Open Seam",
      "A heavy block briefly exposes one flank.", "After a heavy block, strike its exposed side!" },
    { TESS_CREATURE_VEILED, Forest, "Veiled",
      "Fades during a sidestep and leaves a trail.", "Follow the glints when it sidesteps!" },
    { TESS_CREATURE_HOLLOW_STEP, Forest, "of the Hollow Step",
      "Leaves a decoy that vanishes when a projectile crosses it.", "Shoot through the decoy to see it disappear!" },
    { TESS_CREATURE_GLASS_HALL, Forest, "of the Glass Hall",
      "Breaking its spell ward releases a ring of slow shards", "Step between the shards when the ward breaks!" },
    { TESS_CREATURE_HOARDED_SPARK, Forest, "of the Hoarded Spark",
      "Stores a spark to add fire to its next bolt.", "Orange sparks warn of a fiery bolt!" },
    { TESS_CREATURE_FADING_FOOTPRINTS, Forest, "of Fading Footprints",
      "Briefly reappears when targeted after fading.", "Lock on when only its eyes and glints remain!" },
    { TESS_CREATURE_LANTERN_FLARE, Forest, "of the Lantern Flare",
      "Light damage makes it flash and lose its cloak.", "Use Light to break its cloak!" },
    { TESS_CREATURE_LAST_LANTERN, Forest, "of the Last Lantern",
      "Light puts out its lantern and marks a Shadow burst.", "Stay outside the violet circle!" },
    { TESS_CREATURE_FOGCALLER, Forest, "Fogcaller",
      "Mist hides its outline at range.", "Close in or draw it out of the mist!" },
    { TESS_CREATURE_RUNECLAD, Forest, "Runeclad",
      "Resists Ice until hurt, then Fire.", "Blue wards Ice. Orange wards Fire!" },
    { TESS_CREATURE_FAIR_FIGHT, Forest, "of the Fair Fight",
      "First wound powers its claws for 9 seconds", "Two fighters can break the orange glow. Hit within 5 seconds!" },
    { TESS_CREATURE_REVIVERS_BANE, Forest, "of the Reviver's Bane",
      "Pursues faster after a nearby party revival", "Give it room when a nearby fighter revives!" },
    { TESS_CREATURE_REFORMING, Forest, "Reforming",
      "Channels for 3 seconds to rebuild one broken ward", "Hit or stun it during the violet glow!" },
    { TESS_CREATURE_BELL_TOLL, Forest, "of the Bell Toll",
      "A full toll gives nearby packmates +1 claw damage for 3 seconds", "Interrupt the golden toll before it finishes!" },
    { TESS_CREATURE_MOTESPUN, Forest, "Motespun",
      "Circles you as a spark orbits its body", "Back away or interrupt the cast before the spark turns orange!" },
    { TESS_CREATURE_SNARELINE, Forest, "of the Snareline",
      "Throws a rope that snaps shut on the marked line", "Move off the rope before the knots meet!" },
    { TESS_CREATURE_WOUND_COLLECTOR, Jabu, "of the Wound Collector",
      "Stings inflict mild Poison and deal +1 to Slowed or Poisoned targets", "Block its next dive while Poisoned!" },
    { TESS_CREATURE_BORROWED_MOMENT, Forest, "of the Borrowed Moment",
      "Failed lock-on shots shorten its next bolt charge", "Interrupt early with a bow, slingshot or Hookshot!" },
    { TESS_CREATURE_RIVEN_TETHER, Forest, "of the Riven Tether",
      "Water breaks a tether. Later tether breaks deal +1 damage", "Tether it again and land another Water Follow-up!" },
    { TESS_CREATURE_SHORT_FUSE, Forest, "of the Short Fuse",
      "Two guard breaks by one fighter shorten the next charge", "Interrupt its bolt before the final dust ring!" },
    { TESS_CREATURE_VANISHING_RING, Forest, "of the Vanishing Ring",
      "A guard break snaps one tether on this foe", "Use Water Follow-up before breaking its guard!" },
    { TESS_CREATURE_RUNNING_TRACK, Forest, "of the Running Track",
      "Runs one lap around four marked corners", "Watch the corners and meet it on the way back!" },
    { TESS_CREATURE_PATHCUTTING, Forest, "Pathcutting",
      "Cuts across your escape route after a missed dash", "Change direction when it turns after a miss!" },
    { TESS_CREATURE_WALL_BOUNCE, Forest, "of the Wall Bounce",
      "Rebounds once off the marked wall", "Step clear of the return path or interrupt the charge!" },
    { TESS_CREATURE_CROSSFIRE, Forest, "Crossfire",
      "Flanks an advancing packmate to fire a bolt", "Watch where it stops and interrupt the charge!" },
    { TESS_CREATURE_SHADOW_TWIN, Forest, "of the Shadow Twin",
      "A violet twin copies the charge", "Only the named wolf fires a bolt!" },
    { TESS_CREATURE_BURIED_HOOK, Forest, "of the Buried Hook",
      "Fires a low hook that pulls one grounded fighter closer", "Block or sidestep the low hook!" },
    { TESS_CREATURE_LINKED_GUARD, Forest, "of the Linked Guard",
      "Shares 1 HP of a braced frontal hit with its nearest ready packmate",
      "Separate the pack or strike from the side!" },
    { TESS_CREATURE_IRON_RING, Forest, "of the Iron Ring",
      "Holds its guard through the first light stagger without reducing damage",
      "Strike again before the guard drops!" },
    { TESS_CREATURE_WARDED_FEET, Forest, "of Warded Feet",
      "Halves ground wave damage while guarding in place",
      "Wait for it to move before sending a ground wave!" },
    { TESS_CREATURE_HEAVY_MASK, Forest, "of the Heavy Mask",
      "Its intact mask softens hits near the ground",
      "Jump-strike the top of its guard with the Megaton Hammer to break the mask!" },
    { TESS_CREATURE_SPLIT_SHIELD, Forest, "of the Split Shield",
      "Faces two close threats while guarding; exposed from behind",
      "Circle behind its guard!" },
    { TESS_CREATURE_SHELTERING, Forest, "Sheltering",
      "Runs behind cover when wounded", "Cut off its escape or circle the obstacle!" },
    { TESS_CREATURE_LOST_TRAIL, Forest, "of the Lost Trail",
      "Loses sight of you behind obstacles", "Slip out of sight to make it stop and search!" },
    { TESS_CREATURE_SILENT_HUNT, Forest, "of the Silent Hunt",
      "Flanks around the last sight of its marked target", "Move after breaking its line of sight!" },
    { TESS_CREATURE_SECOND_THRUST, Forest, "of the Second Thrust",
      "Follows a dodged thrust with one shorter thrust", "Stay clear after dodging the first thrust!" },
    { TESS_CREATURE_OFFBEAT, Forest, "of the Offbeat",
      "A landed guard counter delays the lead's next basic sword recovery",
      "Stay clear of the claw after it guards!" },
    { TESS_CREATURE_FALLEN_CROWN, Forest, "of the Fallen Crown",
      "Drops an interrupting pulse after the lead's first landed Power Burst",
      "Clear the pulse after your first Power Burst connects!" },
    { TESS_CREATURE_RESTLESS, Forest, "Restless",
      "Recovers stamina faster while moving and slower while stationary",
      "It can slash again sooner if you let it keep moving!" },
    { TESS_CREATURE_QUICK_RESET, Forest, "of the Quick Reset",
      "An interrupted cast skips its next approach delay",
      "Watch for a quick approach if you stop its cast!" },
    { TESS_CREATURE_STOLEN_BREATH, Forest, "of Stolen Breath",
      "Its marked claw makes the next paid lead spell cost 4 more Magic",
      "Block the purple claw or wait for the mark to fade before casting!" },
    { TESS_CREATURE_GRIP, Forest, "of the Grip",
      "Heavy claws briefly halve the lead's Firm Ground resistance",
      "Guard the heavy claws to keep your footing!" },
    { TESS_CREATURE_BURNING_OATH, Forest, "of the Burning Oath",
      "Healing from a nearby packmate's fall adds Fire to its next hit",
      "Block or dodge its fiery claws after it heals!" },
    { TESS_CREATURE_WINDING_THREAD, Forest, "of the Winding Thread",
      "An active slowing tether lets its follow-up reach farther",
      "Block or dodge the first tether to prevent a longer follow-up!" },
    { TESS_CREATURE_RAISED_HEEL, Forest, "of the Raised Heel",
      "A leaping kick staggers its victim but leaves it off balance",
      "Dodge the rising feet! If the kick lands, strike while it recovers." },
    { TESS_CREATURE_LAST_WATCH, Forest, "of the Last Watch",
      "Sees through the mist of fallen packmates once alone",
      "Hide in the mist until the last packmate falls. Solid cover always works!" },
    { TESS_CREATURE_SALTBOUND, Forest, "Saltbound",
      "Resists the poison in Twin Needles. Water weakens its guard.",
      "After Ruto lands a Water hit, strike its guard with your sword!" },
    { TESS_CREATURE_SHALLOWSKIPPING, Forest, "Shallowskipping",
      "Hops to supported dry ground after a Water hit leaves shallows",
      "Watch for its short hop out of the water!" },
    { TESS_CREATURE_SAFE_SHORE, Forest, "of the Safe Shore",
      "From dry ground, winds up a dart when you step into its packmate's shallows",
      "Step back onto dry ground or raise your shield!" },
};

struct Member {
    Actor* actor = nullptr;
    u32 packOrderUntil = 0;
    u8 maxHealth = 0;
    bool prepared = false;
    bool defeated = false;
};
enum class SparkFlight : u8 { Unregistered, Plain, Fire };
enum class BorrowedMoment : u8 { Idle, Challenged, Released, Ready };
struct HoardedSparkAim {
    Actor* target = nullptr;
    u32 watchtowerCopy = 0;
    u8 fighter = TESS_RECRUIT_COUNT;
    bool marked = false;
};

struct CreatureHazard {
    ColliderCylinder collider{};
    Vec3f point{};
    s16 yaw = 0;
    s16 ticks = 0;
    s16 elapsed = 0;
    s16 radiusLimit = 0;
    s16 contactCooldown = 0;
    bool returning = false;
    bool registered = false;
    SparkFlight spark = SparkFlight::Unregistered;
    HoardedSparkAim sparkAim{};
    u32 sparkReleaseFrame = 0;
    bool windingThreadFollowup = false;
    u8 sparkTarget = TESS_RECRUIT_COUNT;
    bool accepted = false;
    f32 rise = 0.0f;
};

struct SuffixField {
    Vec3f point{};
    s16 radius = 0;
    u8 ticks = 0;
    u8 age = 0;
    bool knockedBack = false;
};

struct StolenLight {
    const Actor* attack = nullptr;
    bool next = false;
};

struct ChaserDodge {
    Actor* target = nullptr;
    Vec3f tellOrigin{}, tellTarget{}, dodgeOrigin{};
    u32 tellFrame = 0, sampleFrame = 0, lastDodge = 0;
    u8 dodges = 0;
    bool tracking = false, dodging = false, escaped = false;
};

struct RecentBurst {
    Actor* actor = nullptr;
    u32 frame = 0;
    u8 fighter = 0;
};

enum class FirstPackStrike { Pending, Packmate, Resolved };
enum class RetreatPhase { Ready, Withdrawing, Returning, Spent };

struct AshenMark {
    Actor* recipient = nullptr;
    u32 frame = 0;
};

struct FootingBrace {
    u32 frame = 0;
    u16 peers = 0;
};

struct SpareStepRecovery {
    const Actor* wearer = nullptr;
    u32 copy = 0;
    u32 until = 0;
};

struct Rootcall {
    Vec3f point{};
    const Actor* target = nullptr;
    u32 markUntil = 0;
    u32 rootUntil = 0;
    u32 lastInside = 0;
    u8 dwell = 0;
};

struct StingerDive {
    const Actor* stinger = nullptr;
    Vec3f origin{};
    const Actor* target = nullptr;
    Vec3f previousTarget{};
    f32 laneWidth = 0.0f;
    f32 previousOffset = 0.0f;
    u32 sampledFrame = 0;
    s16 yaw = 0;
    bool escaped = false;
    bool contacted = false;
};

enum class WaitingBladePhase : u8 { Waiting, FirstSwing, Spent };

struct WaitingBlade {
    u32 registeredFrame = 0;
    u8 waitTicks = 0;
    WaitingBladePhase phase = WaitingBladePhase::Waiting;
};

struct BrokenPattern {
    const Actor* target = nullptr;
    Vec3f goal{};
    u32 moveFrame = 0;
    u8 attacks = 0;
    bool moving = false;
};

struct CrossedWardHit {
    const Collider* attack = nullptr;
    const ColliderInfo* element = nullptr;
};

struct FairFight {
    const Actor* fire = nullptr;
    const Actor* spin = nullptr;
    u32 contactFrame = 0;
    u32 startFrame = 0;
    u32 lastFrame = 0;
    u64 contributors = 0;
    u8 lastFighter = TESS_RECRUIT_COUNT;
    bool spent = false;
};

enum class HighPerchPhase : u8 { Ready, Approaching, Seated, Dropping, Spent };

struct Encounter {
    const PackRoom* room = nullptr;
    Actor* boss = nullptr;
    Member members[3 * MaxNativePackSize]{};
    u8 count = 0;
    u8 remaining = 0;
    const CreatureAffix* affix = nullptr;
    bool leadGrowthFits = false;
    std::string label;
    float strength = 1.0f;
    BrokenPattern brokenPattern{};
    struct {
        u32 pendingCopy = 0;
        u32 copy = 0;
        u32 frame = 0;
    } lanternWatch;
    FairFight fairFight{};
    struct {
        Vec3f goal{};
        f32 remaining = 0;
        s16 bearing = 0;
        u8 ticks = 0;
        bool seen = false;
    } sight;
    struct {
        const Actor* target = nullptr;
        Vec3f lastSeen{};
        Vec3f flank{};
        f32 remaining = 0.0f;
        u32 observedFrame = 0;
        u8 recoveryTicks = 0;
        bool marked = false;
        bool triedFlank = false;
    } silentHunt;
    struct {
        u32 sweepFrame = 0;
        u32 contactFrame = 0;
        u8 contactHealth = 0;
        bool sweep = false;
        bool spent = false;
    } fallenCrown;
    u32 spentShellStoneFrame = 0;
    bool fadingCrestOpen = false;
    CrossedWardHit crossedWardPhysicalHits[2]{};
    u32 crossedWardPhysicalFrame = 0;
    u32 crossedWardOpenFrame = 0;
    bool crossedWardOpened = false;
    u8 spentShellOpeningTicks = 0;
    bool spentShellConnected = false;
    struct {
        CreatureHazard shot{};
        u32 frame = 0;
        bool checkedView = false;
        bool drawn = false;
        u8 shownBefore = 0;
        const Actor* contact = nullptr;
    } motespun{};
    struct {
        Vec3f prior{};
        u32 flightFrame = 0;
        const Player* lead = nullptr;
        f32 pull = 0.0f;
    } buriedHook{};
    CreatureHazard hazards[3]{};
    struct GlassShard {
        CreatureHazard shot{};
        u8 fighter = TESS_RECRUIT_COUNT;
    } glassShards[8]{};
    struct Snareline {
        Actor* owner = nullptr;
        Vec3f origin{}, center{};
        s16 yaw = 0;
        u32 frame = 0;
        bool checkedView = false;
        bool drawn = false;
        u8 warnings = 0;
        bool snapped = false;
        bool shield = false;
        GlassShard segments[5]{};
    } snareline{};
    Rootcall rootcall{};
    u32 maskWardUntil = 0;
    bool brokenMirrorSpent = false;
    struct {
        u32 start = 0;
        s16 gap = 0;
        bool live = false;
    } wovenCage;
    struct {
        Actor* pending = nullptr;
        Vec3f center{}, goal{}, previousLead{}, dartFrom{};
        f32 radius = 0.0f;
        u32 hitFrame = 0, opened = 0, drawFrame = 0, leadFrame = 0, dartFrame = 0, hopFrame = 0;
        bool confirmed = false, wet = false, drew = false, spent = false;
        bool hop = false, hopAirborne = false, casting = false, previousGround = false, previousWet = false;
    } shallows;
    u32 unspentWrathFrame = 0;
    u8 unspentWrath = 0;
    bool twinLaneRight = false;
    const Actor* stingturnVictim = nullptr;
    const Collider* stingturnNeedle = nullptr;
    u32 stingturnContactFrame = 0;
    struct {
        const Actor* wearer = nullptr;
        const Actor* target = nullptr;
        u32 pendingCopy = 0;
        u32 copy = 0;
        u32 frame = 0;
    } wardNeedle{};
    u32 suddenSilenceGuardFrame = 0;
    u32 suddenSilenceHitFrame = 0;
    u32 suddenSilenceFrame = 0;
    const Collider* suddenSilenceSwordReceiver = nullptr;
    const ColliderInfo* suddenSilenceSwordElement = nullptr;
    bool suddenSilenceGuard = false;
    bool suddenSilenceActive = false;
    bool hoardedSpark = false;
    HoardedSparkAim sparkWindup{};
    HoardedSparkAim sparkPrior{};
    BorrowedMoment borrowedMoment = BorrowedMoment::Idle;
    Vec3f drumNeedleOrigin{};
    f32 needleRise = 0.0f;
    bool drumNeedleDart = false;
    bool harvestMoonUsed = false;
    bool beaconUsed = false;
    u8 hollowCallTicks = 60;
    bool hollowCallRight = true;
    u8 threeShellsLayers = 3;
    bool threeShellsGuardPending = false;
    u32 threeShellsGuardFrame = 0;
    struct {
        u32 contactFrame = 0;
        u64 contacts = 0;
        u64 firstBreaks = 0;
        bool ready = false;
    } shortFuse{};
    u32 heavyMaskGuardFrame = 0;
    bool heavyMaskGuardPending = false;
    bool heavyMaskBroken = false;
    bool vanishingRingGuardPending = false;
    u32 vanishingRingGuardFrame = 0;
    u32 openSeamFrame = 0;
    u32 openSeamGuardFrame = 0;
    s8 openSeamSide = 0;
    u32 lowHealthUntil = 0;
    u32 hardenedFrom = 0;
    bool hasHardened = false;
    u8 unravelingLayersLost = 0;
    Vec3f dashOrigin{};
    u32 frostSlowUntil[TESS_RECRUIT_COUNT]{};
    struct {
        const Actor* recipient = nullptr;
        u8 fighter = TESS_RECRUIT_COUNT;
        bool followup = false;
        const Actor* pullOwner = nullptr;
        u32 pullUntil = 0;
        const Actor* salveWearer = nullptr;
        u32 salveCopy = 0;
    } windingThread{};
    struct {
        const Actor* recipient = nullptr;
        u32 frame = 0;
    } rescueLineGrip[TESS_RECRUIT_COUNT]{};
    SpareStepRecovery spareStep[TESS_RECRUIT_COUNT]{};
    bool emergencyPotionUsed = false;
    struct {
        const Actor* wearer = nullptr;
        const Actor* recipient = nullptr;
        u32 copy = 0;
        u32 frame = 0;
        u32 cycle = 0;
        s32 file = -1;
        u8 fighter = TESS_RECRUIT_COUNT;
    } hearthGift{};
    u8 poisonFrames[TESS_RECRUIT_COUNT]{};
    bool strongPoison[TESS_RECRUIT_COUNT]{};
    StingerDive stingerDive{};
    struct {
        HighPerchPhase phase = HighPerchPhase::Ready;
        Vec3f dartFrom{}, dartStep{};
        u32 started = 0, retryAt = 0, nextShot = 0, dartFrame = 0, observed = 0;
        u8 tell = 0;
    } highPerch;
    bool patientPoisonArmed = false;
    bool powerDrainSpent = false;
    WaitingBlade waitingBlade{};
    AshenMark ashenMarks[TESS_RECRUIT_COUNT]{};
    u32 borrowedBladeFrom = 0;
    u32 borrowedBladeUntil = 0;
    FootingBrace footingBrace[2]{};
    SuffixField suffixField{};
    u32 recentCastUntil[TESS_RECRUIT_COUNT]{};
    bool leadCastPending = false;
    RecentBurst riphunterBurst{};
    decltype(riphunterBurst) grudgingStagger{};
    ChaserDodge chaser{};
    u32 pathcuttingFrame = 0;
    decltype(riphunterBurst) pouchSupply{};
    bool reviversBaneActive = false;
    u32 reviversBaneFrame = 0;
    RecentBurst markedPrey{};
    RecentBurst potionWatch{};
    bool markedPreySeen = false;
    u8 potionWatchTicks = 0;
    StolenLight stolenLight[TESS_RECRUIT_COUNT]{};
    const Actor* ashFire = nullptr;
    bool temperedAsh = false;
    bool floodReleased = false;
    bool rockGardenSpent = false;
    struct {
        CreatureHazard wave{};
        u32 registeredFrame = 0;
        const Player* guard = nullptr;
        u32 guardFrame = 0;
    } returningTides{};
    bool rivenTetherBroken = false;
    bool stolenBreath = false;
    u32 stolenBreathFrame = 0;
    struct {
        const Player* recipient = nullptr;
        u32 frame = 0;
    } grip;
    struct {
        u32 hitFrame = 0;
        u32 wetFrame = 0;
        u32 blockedFrame = 0;
        bool pending = false;
        bool wet = false;
        bool blocked = false;
    } salt;
    bool burningOath = false;
    bool smokeReleased = false;
    bool iceAbsorbed = false;
    Vec3f projectileImpact{};
    u32 projectileFrame = 0;
    bool projectilePending = false;
    bool affixSeen = false;
    bool markedWeaknessExploited = false;
    u32 markedWeaknessHitFrame = 0;
    const Collider* markedWeaknessReceiver = nullptr;
    const ColliderInfo* markedWeaknessElement = nullptr;
    bool legacy = false;
    bool ironhideBroken = false;
    bool exposedArmored = false;
    bool emberArmorBroken = false;
    bool wardReady = false;
    bool reformingBroken = false;
    u16 bellPeers = 0;
    u32 bellFrame = 0;
    u32 linkedGuardFrame = 0;
    u8 linkedGuardHealth = 0;
    s16 wardCooldown = 0;
    u32 prismaticElement = 0;
    const Actor* absorbedFire = nullptr;
    const Collider* blockedAttack = nullptr;
    u32 blockedFrame = 0;
    const Actor* watchedShot = nullptr;
    u32 warningUntil = 0;
    u32 retreatUntil = 0;
    RetreatPhase retreatPhase = RetreatPhase::Ready;
    Vec3f retreatOrigin{}, retreatGoal{};
    struct {
        Vec3f corners[4]{};
        u32 frame = 0;
        u8 leg = 0; // 1 through 4, zero while idle.
        u8 tell = 0;
    } runningTrack{};
    struct {
        CollisionPoly* wall = nullptr;
        Vec3f contact{};
        u32 frame = 0;
        f32 step = 0.0f;
        bool returning = false;
        bool atFace = false;
    } wallBounce{};
    struct {
        Actor* peer = nullptr;
        Vec3f origin{}, goal{};
        f32 remaining = 0.0f;
        u32 frame = 0;
        u8 slot = 0;
        bool braced = false;
    } crossfire{};
    Vec3f crossfireStep{};
    u32 crossfireFlightFrame = 0;
    u32 callUntil = 0;
    u32 signalUntil = 0;
    u32 interceptUntil = 0;
    u32 firstStrikeFrame = 0;
    u32 splitRetryFrame = 0;
    u8 rallyMember = 0;
    u8 splitMember = 0;
    s8 splitDirection = 0;
    s16 chargeYaw = 0;
    s16 sentinelFacing = 0;
    bool chargeStarted = false;
    bool sentinelGuarding = false;
    FirstPackStrike firstStrike = FirstPackStrike::Pending;
} current;

bool IsThreadCast(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_THREADCASTING || id == TESS_CREATURE_WINDING_THREAD;
}

bool IsFollowupCast(TesseractCreatureAffix id) {
    if (id == TESS_CREATURE_BURIED_HOOK) return true;
    return IsThreadCast(id) || id == TESS_CREATURE_SIPHONING ||
           id == TESS_CREATURE_CROSSFIRE ||
           id == TESS_CREATURE_SPARKTHROWING || id == TESS_CREATURE_SUDDEN_SILENCE ||
           id == TESS_CREATURE_HOARDED_SPARK || id == TESS_CREATURE_BORROWED_MOMENT ||
           id == TESS_CREATURE_SHORT_FUSE || id == TESS_CREATURE_SHADOW_TWIN;
}

bool IsWolfosChannel(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_REFORMING || id == TESS_CREATURE_BELL_TOLL;
}

bool IsCreatureFieldCast(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_ROOTCALLING || id == TESS_CREATURE_MASKWEAVING ||
           id == TESS_CREATURE_WOVEN_CAGE;
}

bool IsLaneCast(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_TWIN_LANES || id == TESS_CREATURE_UNSPENT_WRATH ||
           id == TESS_CREATURE_QUICK_RESET;
}

bool IsArcingStoneCast(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_GRAVELSPITTING || id == TESS_CREATURE_SPENT_SHELL ||
           id == TESS_CREATURE_FADING_CREST;
}

bool IsSonicPulseCast(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_BELLHEADED || id == TESS_CREATURE_ECHO_CHAMBER;
}

bool IsCreatureCast(TesseractCreatureAffix id) {
    if (id == TESS_CREATURE_DRUM_NEEDLE || IsWolfosChannel(id)) return true;
    if (id == TESS_CREATURE_MOTESPUN) return true;
    if (id == TESS_CREATURE_HARVEST_MOON || id == TESS_CREATURE_HIGH_PERCH) return true;
    if (id == TESS_CREATURE_SNARELINE || id == TESS_CREATURE_SAFE_SHORE) return true;
    return IsArcingStoneCast(id) ||
           IsSonicPulseCast(id) || (id >= TESS_CREATURE_GRAVELSPITTING && id <= TESS_CREATURE_RICOCHETING) ||
           IsFollowupCast(id) ||
           IsCreatureFieldCast(id) || IsLaneCast(id);
}

// A distinct RNG stream from item placement and equipment rolls. Room keys stay fixed across visits.
unsigned RoomRandom(u32 seed, u32 cycle, u16 version, unsigned slot, unsigned stream) {
    std::minstd_rand rng(seed + 4099u * cycle + 131u * version + 65537u * (slot + 1u) + 31337u * stream);
    rng.discard(1);
    return rng();
}

const CreatureAffix* RollCreatureAffix(const TesseractCampaign& save, u8 slot) {
    // Keep the creature seed stream stable when a revision only changes certain pools.
    const u16 seedRules = std::min(save.rulesVersion, CreatureSeedRules);
    const unsigned gate = RoomRandom(save.seed, save.cycle, seedRules, slot, 1) % 100;
    if (gate >= 10) return nullptr;
    if (save.rulesVersion < 2) {
        const auto legacy = gate < 5 ? TESS_CREATURE_FLEET : TESS_CREATURE_TOWERING;
        for (const auto& affix : Affixes) {
            if (affix.id == legacy) return &affix;
        }
    }
    const unsigned roomMask = Rooms[slot].creatureRoom;
    const CreatureAffix* eligible[ARRAY_COUNT(Affixes)];
    unsigned count = 0;
    for (const auto& affix : Affixes) {
        // The eligible list is part of a seed's encounter rules.
        if (save.rulesVersion < 3 && affix.id >= TESS_CREATURE_DIMINUTIVE && affix.id <= TESS_CREATURE_NEEDLEPOINT) {
            continue;
        }
        if (save.rulesVersion < CreatureDefenseRules && affix.id >= TESS_CREATURE_IRONHIDE &&
            affix.id <= TESS_CREATURE_EXPOSED) {
            continue;
        }
        if (save.rulesVersion < CreatureElementRules && affix.id >= TESS_CREATURE_CINDERING &&
            affix.id <= TESS_CREATURE_SALTBOUND) {
            continue;
        }
        if (save.rulesVersion < CreaturePackRules && affix.id >= TESS_CREATURE_DOMINANT &&
            affix.id <= TESS_CREATURE_TRUCEBOUND) {
            continue;
        }
        if (save.rulesVersion < CreatureElementSuffixRules && affix.id >= TESS_CREATURE_LAST_CINDER &&
            affix.id <= TESS_CREATURE_SECOND_VENOM) {
            continue;
        }
        if (save.rulesVersion < CreatureFeigningRules && affix.id == TESS_CREATURE_FEIGNING) {
            continue;
        }
        if (save.rulesVersion < CreatureRiphunterRules && affix.id == TESS_CREATURE_RIPHUNTER) {
            continue;
        }
        if (save.rulesVersion < CreaturePackSuffixRules && affix.id == TESS_CREATURE_EMPTY_BANNER) {
            continue;
        }
        if (save.rulesVersion < CreatureRallySplitRules &&
            (affix.id == TESS_CREATURE_RALLYING_CRY || affix.id == TESS_CREATURE_SPLIT_PACK)) {
            continue;
        }
        if (save.rulesVersion < CreatureDuelRules &&
            (affix.id == TESS_CREATURE_GRUDGING || affix.id == TESS_CREATURE_DUELIST)) {
            continue;
        }
        if (save.rulesVersion < CreatureFocusRules &&
            (affix.id == TESS_CREATURE_STRAGGLEHOUND || affix.id == TESS_CREATURE_FRONTBREAKER)) {
            continue;
        }
        if (save.rulesVersion < CreatureSupplyRules &&
            (affix.id == TESS_CREATURE_POUCHSNIFF || affix.id == TESS_CREATURE_WARDSEEKER)) {
            continue;
        }
        if (save.rulesVersion < CreatureDodgeFlankRules &&
            (affix.id == TESS_CREATURE_CHASER || affix.id == TESS_CREATURE_BACKBITER)) {
            continue;
        }
        if (save.rulesVersion < CreatureRetreatRules &&
            (affix.id == TESS_CREATURE_REAR_GUARD || affix.id == TESS_CREATURE_FALSE_RETREAT)) {
            continue;
        }
        if (save.rulesVersion < CreatureWitnessRules &&
            (affix.id == TESS_CREATURE_ASHEN_WITNESSES || affix.id == TESS_CREATURE_BORROWED_BLADE)) {
            continue;
        }
        if (save.rulesVersion < CreatureFormationRules &&
            (affix.id == TESS_CREATURE_SHARED_FOOTING || affix.id == TESS_CREATURE_SHIELD_LINE)) {
            continue;
        }
        if (save.rulesVersion < CreatureCastRules && IsCreatureCast(affix.id)) continue;
        if (save.rulesVersion < CreatureFollowupCastRules && IsFollowupCast(affix.id)) continue;
        if (save.rulesVersion < CreatureFieldCastRules && IsCreatureFieldCast(affix.id)) continue;
        if (save.rulesVersion < CreatureLowHealthRules &&
            (affix.id == TESS_CREATURE_WRATHFUL || affix.id == TESS_CREATURE_PANICKED)) continue;
        if (save.rulesVersion < CreatureStingerRules &&
            (affix.id == TESS_CREATURE_PATIENT_STINGER || affix.id == TESS_CREATURE_OVERREACH)) continue;
        if (save.rulesVersion < CreaturePowerDrainRules && affix.id == TESS_CREATURE_POWER_DRAIN) continue;
        if (save.rulesVersion < CreatureOpeningPressureRules &&
            (affix.id == TESS_CREATURE_WOUNDTIGHT || affix.id == TESS_CREATURE_BLOODIED)) continue;
        if (save.rulesVersion < CreatureWaitingBladeRules && affix.id == TESS_CREATURE_WAITING_BLADE) continue;
        if (save.rulesVersion < CreatureSplitTellRules &&
            (affix.id == TESS_CREATURE_SPLIT_TELL || affix.id == TESS_CREATURE_THIRD_BEAT)) continue;
        if (save.rulesVersion < CreaturePressureArmorRules &&
            (affix.id == TESS_CREATURE_HARDENED || affix.id == TESS_CREATURE_UNRAVELING)) continue;
        if (save.rulesVersion < CreatureSunderingRules &&
            (affix.id == TESS_CREATURE_SUNDERING || affix.id == TESS_CREATURE_BREATHLESS)) continue;
        if (save.rulesVersion < CreatureRearingRules && affix.id == TESS_CREATURE_REARING) continue;
        if (save.rulesVersion < CreatureKeeseReactionRules &&
            (affix.id == TESS_CREATURE_MARKED_PREY || affix.id == TESS_CREATURE_POTION_WATCH)) continue;
        if (save.rulesVersion < CreatureTerrainTacticsRules &&
            (affix.id == TESS_CREATURE_LEDGEWISE || affix.id == TESS_CREATURE_WALLGUARD)) continue;
        if (save.rulesVersion < CreatureDimmingWardsRules && affix.id == TESS_CREATURE_DIMMING_WARDS) continue;
        if (save.rulesVersion < CreaturePositioningRules &&
            (affix.id == TESS_CREATURE_GATEWATCHING || affix.id == TESS_CREATURE_CROWDSHY)) continue;
        if (save.rulesVersion < CreatureHauntboundRules && affix.id == TESS_CREATURE_HAUNTBOUND) continue;
        if (save.rulesVersion < CreatureLaneCastRules && IsLaneCast(affix.id)) continue;
        if (save.rulesVersion < CreatureWolfosReactionRules &&
            (affix.id == TESS_CREATURE_SOUNDING || affix.id == TESS_CREATURE_STAGGER_DEBT)) continue;
        if (save.rulesVersion < CreaturePatternShellRules &&
            (affix.id == TESS_CREATURE_BROKEN_PATTERN || affix.id == TESS_CREATURE_SPENT_SHELL)) continue;
        if (save.rulesVersion < CreatureLateDiveRules &&
            (affix.id == TESS_CREATURE_TIMEWORN || affix.id == TESS_CREATURE_LAST_STEP)) continue;
        if (save.rulesVersion < CreatureHarvestMoonRules && affix.id == TESS_CREATURE_HARVEST_MOON) continue;
        if (save.rulesVersion < CreatureFadingCrestRules && affix.id == TESS_CREATURE_FADING_CREST) continue;
        if (save.rulesVersion < CreatureMoonstruckRules && affix.id == TESS_CREATURE_MOONSTRUCK) continue;
        if (save.rulesVersion < CreatureColdShoulderRules && affix.id == TESS_CREATURE_COLD_SHOULDER) continue;
        if (save.rulesVersion < CreatureDrumNeedleRules && affix.id == TESS_CREATURE_DRUM_NEEDLE) continue;
        if (save.rulesVersion < CreatureSuddenSilenceRules && affix.id == TESS_CREATURE_SUDDEN_SILENCE) continue;
        if (save.rulesVersion < CreatureThreeShellsRules && affix.id == TESS_CREATURE_THREE_SHELLS) continue;
        if (save.rulesVersion < CreatureEchoChamberRules && affix.id == TESS_CREATURE_ECHO_CHAMBER) continue;
        if (save.rulesVersion < CreatureMarkedRules && affix.id == TESS_CREATURE_MARKED) continue;
        if (save.rulesVersion < CreatureCrossedWardRules && affix.id == TESS_CREATURE_CROSSED_WARD) continue;
        if (save.rulesVersion < CreatureOpenfieldRules && affix.id == TESS_CREATURE_OPENFIELD) continue;
        if (save.rulesVersion < CreatureBeaconRules && affix.id == TESS_CREATURE_BEACON) continue;
        if (save.rulesVersion < CreatureDeepBreathRules && affix.id == TESS_CREATURE_DEEP_BREATH) continue;
        if (save.rulesVersion < CreatureHollowCallRules && affix.id == TESS_CREATURE_HOLLOW_CALL) continue;
        if (save.rulesVersion < CreatureAfterimageRules && affix.id == TESS_CREATURE_AFTERIMAGE) continue;
        if (save.rulesVersion < CreatureUnsteadyCrownRules && affix.id == TESS_CREATURE_UNSTEADY_CROWN) continue;
        if (save.rulesVersion < CreatureEchoingRules && affix.id == TESS_CREATURE_ECHOING) continue;
        if (save.rulesVersion < CreatureOpenSeamRules && affix.id == TESS_CREATURE_OPEN_SEAM) continue;
        if (save.rulesVersion < CreatureVeiledRules && affix.id == TESS_CREATURE_VEILED) continue;
        if (save.rulesVersion < CreatureHollowStepRules && affix.id == TESS_CREATURE_HOLLOW_STEP) continue;
        if (save.rulesVersion < CreatureGlassHallRules && affix.id == TESS_CREATURE_GLASS_HALL) continue;
        if (save.rulesVersion < CreatureHoardedSparkRules && affix.id == TESS_CREATURE_HOARDED_SPARK) continue;
        if (save.rulesVersion < CreatureConcealmentRules &&
            (affix.id == TESS_CREATURE_FADING_FOOTPRINTS || affix.id == TESS_CREATURE_LANTERN_FLARE)) continue;
        if (save.rulesVersion < CreatureLastLanternRules && affix.id == TESS_CREATURE_LAST_LANTERN) continue;
        if (save.rulesVersion < CreatureFogcallerRules && affix.id == TESS_CREATURE_FOGCALLER) continue;
        if (save.rulesVersion < CreatureRunecladRules && affix.id == TESS_CREATURE_RUNECLAD) continue;
        if (save.rulesVersion < CreatureFairFightRules && affix.id == TESS_CREATURE_FAIR_FIGHT) continue;
        if (save.rulesVersion < CreatureReviversBaneRules && affix.id == TESS_CREATURE_REVIVERS_BANE) continue;
        if (save.rulesVersion < CreatureChannelRules && IsWolfosChannel(affix.id)) continue;
        if (save.rulesVersion < CreatureMotespunRules && affix.id == TESS_CREATURE_MOTESPUN) continue;
        if (save.rulesVersion < CreatureSnarelineRules && affix.id == TESS_CREATURE_SNARELINE) continue;
        if (save.rulesVersion < CreatureWoundCollectorRules && affix.id == TESS_CREATURE_WOUND_COLLECTOR) continue;
        if (save.rulesVersion < CreatureBorrowedMomentRules && affix.id == TESS_CREATURE_BORROWED_MOMENT) continue;
        if (save.rulesVersion < CreatureRivenTetherRules && affix.id == TESS_CREATURE_RIVEN_TETHER) continue;
        if (save.rulesVersion < CreatureShortFuseRules && affix.id == TESS_CREATURE_SHORT_FUSE) continue;
        if (save.rulesVersion < CreatureVanishingRingRules && affix.id == TESS_CREATURE_VANISHING_RING) continue;
        if (save.rulesVersion < CreatureRunningTrackRules && affix.id == TESS_CREATURE_RUNNING_TRACK) continue;
        if (save.rulesVersion < CreaturePathcuttingRules && affix.id == TESS_CREATURE_PATHCUTTING) continue;
        if (save.rulesVersion < CreatureWallBounceRules && affix.id == TESS_CREATURE_WALL_BOUNCE) continue;
        if (save.rulesVersion < CreatureCrossfireRules && affix.id == TESS_CREATURE_CROSSFIRE) continue;
        if (save.rulesVersion < CreatureShadowTwinRules && affix.id == TESS_CREATURE_SHADOW_TWIN) continue;
        if (save.rulesVersion < CreatureBuriedHookRules && affix.id == TESS_CREATURE_BURIED_HOOK) continue;
        if (save.rulesVersion < CreatureGuardRules && affix.id == TESS_CREATURE_LINKED_GUARD) continue;
        if (save.rulesVersion < CreatureGuardRules && affix.id == TESS_CREATURE_IRON_RING) continue;
        if (save.rulesVersion < CreatureSplitShieldRules && affix.id == TESS_CREATURE_SPLIT_SHIELD) continue;
        if (save.rulesVersion < CreatureShelteringRules && affix.id == TESS_CREATURE_SHELTERING) continue;
        if (save.rulesVersion < CreatureSightRules && affix.id == TESS_CREATURE_LOST_TRAIL) continue;
        if (save.rulesVersion < CreatureRockGardenRules && affix.id == TESS_CREATURE_ROCK_GARDEN) continue;
        if (save.rulesVersion < CreatureReturningTidesRules && affix.id == TESS_CREATURE_RETURNING_TIDES) continue;
        if (save.rulesVersion < CreatureBrokenMirrorRules && affix.id == TESS_CREATURE_BROKEN_MIRROR) continue;
        if (save.rulesVersion < CreatureWovenCageRules && affix.id == TESS_CREATURE_WOVEN_CAGE) continue;
        if (save.rulesVersion < CreatureShallowskippingRules && affix.id == TESS_CREATURE_SHALLOWSKIPPING) continue;
        if (save.rulesVersion < CreatureSafeShoreRules && affix.id == TESS_CREATURE_SAFE_SHORE) continue;
        if (save.rulesVersion < CreatureFallenCrownRules && affix.id == TESS_CREATURE_FALLEN_CROWN) continue;
        if (save.rulesVersion < CreatureSecondThrustRules && affix.id == TESS_CREATURE_SECOND_THRUST) continue;
        if (save.rulesVersion < CreatureOffbeatRules && affix.id == TESS_CREATURE_OFFBEAT) continue;
        if (save.rulesVersion < CreatureRaisedHeelRules && affix.id == TESS_CREATURE_RAISED_HEEL) continue;
        if (save.rulesVersion < CreatureLastWatchRules && affix.id == TESS_CREATURE_LAST_WATCH) continue;
        if (save.rulesVersion < CreatureSaltboundRules && affix.id == TESS_CREATURE_SALTBOUND) continue;
        if (save.rulesVersion < CreatureGripRules && affix.id == TESS_CREATURE_GRIP) continue;
        if (save.rulesVersion < CreatureHighPerchRules && affix.id == TESS_CREATURE_HIGH_PERCH) continue;
        if (save.rulesVersion < CreatureSilentHuntRules && affix.id == TESS_CREATURE_SILENT_HUNT) continue;
        if (save.rulesVersion < CreatureRestlessRules && affix.id == TESS_CREATURE_RESTLESS) continue;
        if (save.rulesVersion < CreatureQuickResetRules && affix.id == TESS_CREATURE_QUICK_RESET) continue;
        if (save.rulesVersion < CreatureStolenBreathRules && affix.id == TESS_CREATURE_STOLEN_BREATH) continue;
        if (save.rulesVersion < CreatureBurningOathRules && affix.id == TESS_CREATURE_BURNING_OATH) continue;
        if (save.rulesVersion < CreatureWindingThreadRules && affix.id == TESS_CREATURE_WINDING_THREAD) continue;
        if (save.rulesVersion < CreatureWardedFeetRules && affix.id == TESS_CREATURE_WARDED_FEET) continue;
        if (save.rulesVersion < CreatureHeavyMaskRules && affix.id == TESS_CREATURE_HEAVY_MASK) continue;
        if (save.rulesVersion < CreatureLowArchRules && affix.id == TESS_CREATURE_LOW_ARCH) continue;
        if (affix.rooms & roomMask) eligible[count++] = &affix;
    }
    // Use different digits for selection so the gate cannot exclude identities in pools of 10 or 20.
    return count ? eligible[(RoomRandom(save.seed, save.cycle, seedRules, slot, 2) / 100) % count] : nullptr;
}

u8 StoryMilestones() {
    static const u16 flags[] = { EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP, EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP,
        EVENTCHKINF_USED_JABU_JABUS_BELLY_BLUE_WARP, EVENTCHKINF_TIME_TRAVELED_TO_ADULT,
        EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP, EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP,
        EVENTCHKINF_USED_WATER_TEMPLE_BLUE_WARP, EVENTCHKINF_OBTAINED_SPIRIT_MEDALLION,
        EVENTCHKINF_RETURNED_TO_TEMPLE_OF_TIME_WITH_ALL_MEDALLIONS };
    return static_cast<u8>(std::count_if(std::begin(flags), std::end(flags), [](u16 flag) {
        return Flags_GetEventChkInf(flag) != 0;
    }));
}

void ClearSnapshot() {
    auto& save = gSaveContext.ship.tesseract;
    save.encounterKey = save.encounterLevels = 0;
    save.encounterParticipants = save.encounterReserves = 0;
    save.encounterFighters = save.encounterMilestones = 0;
}

void Snapshot(u16 key) {
    auto& save = gSaveContext.ship.tesseract;
    if (save.encounterKey != key || !save.encounterFighters) {
        u64 fighters = 1;
        for (u8 id = 1; id < TESS_RECRUIT_COUNT; ++id) {
            if (Tesseract_IsInParty(id)) fighters |= u64{1} << id;
        }
        save.encounterKey = key;
        save.encounterMilestones = StoryMilestones();
        Tesseract_BeginEncounter(fighters);
    }
    const double average = static_cast<double>(save.encounterLevels) / std::max<int>(1, save.encounterFighters);
    // Compare the party to the expected level at this story point; each cycle adds a small independent increment.
    const double expected = 1.0 + 4.0 * save.encounterMilestones;
    current.strength = static_cast<float>(1.0 + 0.08 * save.encounterMilestones +
                                          0.012 * (average - expected) + 0.018 * save.cycle);
}

bool NamedLeadGrowthFits(PlayState* play, const Actor& lead) {
    // Test the original lead position before the affix roll. A blocked position keeps
    // the same named lead and affix, with no new growth at that position.
    auto base = lead.home.pos;
    if (lead.id == ACTOR_EN_FIREFLY) {
        base.y += 10.0f * NamedLeadGrowth;
        return !BgCheck_SphVsFirstPoly(&play->colCtx, &base, 15.0f * NamedLeadGrowth);
    }

    const bool wolf = lead.id == ACTOR_EN_WF;
    const f32 radius = (wolf ? 30.0f : 27.0f) * NamedLeadGrowth;
    const f32 height = (wolf ? 60.0f : 30.0f) * NamedLeadGrowth;
    base.y += 3.0f;
    auto upper = base;
    upper.y += height;
    if (BgCheck_SphVsFirstWall(&play->colCtx, &base, radius) ||
        BgCheck_SphVsFirstWall(&play->colCtx, &upper, radius)) return false;

    // Check overhead clearance across the body without treating the native floor
    // contact or the Stinger's emergence through the floor as an obstruction.
    const Vec3f offsets[] = { {}, { radius, 0, 0 }, { -radius, 0, 0 }, { 0, 0, radius }, { 0, 0, -radius } };
    for (const auto& offset : offsets) {
        Vec3f from = { base.x + offset.x, base.y, base.z + offset.z };
        Vec3f to = { from.x, upper.y, from.z };
        Vec3f hit;
        CollisionPoly* poly;
        s32 bg;
        if (BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, true, false, true, false, &bg)) {
            return false;
        }
    }
    return true;
}

u8 ScaleEnemyHealth(s32 health, s32 limit, f32 strength) {
    const auto baseline = static_cast<s32>(std::clamp(std::ceil(static_cast<f32>(health) * strength), 1.0f,
                                                      static_cast<f32>(limit)));
    return static_cast<u8>(std::min(Tesseract_ScaleRuleValue(baseline, TESS_RULE_HEALTH), limit));
}

void Prepare(Member& member, bool lead) {
    Actor* actor = member.actor;
    if (!actor || member.prepared || actor->init || !actor->update || !actor->colChkInfo.health) return;
    member.prepared = true;
    actor->colChkInfo.health = ScaleEnemyHealth(actor->colChkInfo.health, 255, current.strength);
    member.maxHealth = actor->colChkInfo.health;
    SetActorMaximumHealth(actor, member.maxHealth);
    if (!lead || !current.affix) return;
    if (current.legacy) {
        NameTag_RegisterForActorWithOptions(actor, current.label.c_str(), { "TesseractPack", 58, { 255, 213, 115, 255 }, false });
    } else {
        const std::string tag = current.label + "\n" + current.affix->effect;
        NameTag_RegisterForActorWithOptions(actor, tag.c_str(), { "TesseractPack", 24, { 255, 213, 115, 255 }, false, true });
    }
    if (actor->id == ACTOR_EN_WF) {
        reinterpret_cast<EnWf*>(actor)->affixMaxHealth = actor->colChkInfo.health;
    }
    if (current.affix->id >= TESS_CREATURE_LAST_CINDER && current.affix->id <= TESS_CREATURE_ICE_LENS) {
        current.affixSeen = true;
    }
    const bool small = current.affix->id == TESS_CREATURE_DIMINUTIVE;
    const bool towering = current.affix->id == TESS_CREATURE_TOWERING;
    // Towering's combined footprint stays at the existing Forest and Fire limit.
    const f32 size = small ? TESS_CREATURE_DIMINUTIVE_SCALE
                   : towering ? ToweringLeadScale
                   : current.leadGrowthFits ? NamedLeadGrowth : 1.0f;
    if (size == 1.0f) return;
    actor->scale.x *= size;
    actor->scale.y *= size;
    actor->scale.z *= size;
    if (actor->id == ACTOR_EN_WF) {
        auto* wolf = reinterpret_cast<EnWf*>(actor);
        for (auto* collider : { &wolf->colliderCylinderBody, &wolf->colliderCylinderTail }) {
            collider->dim.radius = static_cast<s16>(collider->dim.radius * size);
            collider->dim.height = static_cast<s16>(collider->dim.height * size);
            if (!towering) collider->dim.yShift = static_cast<s16>(collider->dim.yShift * size);
        }
        for (auto& limb : wolf->colliderSpheresElements) {
            limb.dim.scale *= size;
            if (!towering) limb.dim.worldSphere.radius = static_cast<s16>(limb.dim.modelSphere.radius * limb.dim.scale);
        }
        if (!towering) {
            actor->colChkInfo.cylRadius = static_cast<s16>(actor->colChkInfo.cylRadius * size);
            actor->colChkInfo.cylHeight = static_cast<s16>(actor->colChkInfo.cylHeight * size);
            actor->shape.shadowScale *= size;
        }
    } else if (actor->id == ACTOR_EN_FIREFLY) {
        auto* bat = reinterpret_cast<EnFirefly*>(actor);
        auto& sphere = bat->collider.elements[0].dim.worldSphere;
        sphere.radius = static_cast<s16>(sphere.radius * size);
    } else if (actor->id == ACTOR_EN_EIYER) {
        auto& cylinder = reinterpret_cast<EnEiyer*>(actor)->collider.dim;
        cylinder.radius = static_cast<s16>(cylinder.radius * size);
        cylinder.height = static_cast<s16>(cylinder.height * size);
        cylinder.yShift = static_cast<s16>(cylinder.yShift * size);
        actor->colChkInfo.cylRadius = static_cast<s16>(actor->colChkInfo.cylRadius * size);
        actor->colChkInfo.cylHeight = static_cast<s16>(actor->colChkInfo.cylHeight * size);
    }
    if (small || towering) current.affixSeen = true;
}

bool InRoom(PlayState* play, const PackRoom& room) {
    return play && play->sceneNum == room.scene && play->roomCtx.curRoom.num == room.room &&
           !IS_CUTSCENE_LAYER && !ResourceMgr_IsSceneMasterQuest(play->sceneNum);
}

bool LiveRoomCombatActor(const PlayState* play, const Actor& actor) {
    return play && gSaveContext.gameMode == GAMEMODE_NORMAL && !IS_CUTSCENE_LAYER && !Tesseract_TrialRunning() &&
           actor.update && !actor.init && actor.room >= 0 && actor.room == play->roomCtx.curRoom.num;
}

bool OrdinaryCombatEnemy(const PlayState* play, const Actor* actor) {
    if (actor->category != ACTORCAT_ENEMY || !(actor->flags & ACTOR_FLAG_HOSTILE) || !actor->colChkInfo.health ||
        !LiveRoomCombatActor(play, *actor)) return false;

    // These variants have independent native HP pools.
    switch (actor->id) {
        case ACTOR_EN_BW:
        case ACTOR_EN_SKB:
            return true;
        case ACTOR_EN_BILI:
            return actor->params == EN_BILI_TYPE_NORMAL;
        case ACTOR_EN_DEKUBABA:
            return actor->params == DEKUBABA_NORMAL || actor->params == DEKUBABA_BIG;
        case ACTOR_EN_DODONGO:
            return actor->params == EN_DODONGO_NORMAL;
        case ACTOR_EN_EIYER:
            return actor->params == 0xA; // Independent Stinger, outside the circling group.
        case ACTOR_EN_FIREFLY:
            return actor->params >= KEESE_FIRE_FLY && actor->params <= KEESE_ICE_FLY;
        case ACTOR_EN_MB:
            return actor->params >= -1 && actor->params <= 1; // Guard, club, and normalized patrol.
        case ACTOR_EN_RD:
            return actor->params >= -2 && actor->params <= 3; // Ordinary ReDead and Gibdo starts.
        case ACTOR_EN_ST:
            return actor->params >= 0 && actor->params <= 2; // Includes the Lens variant.
        case ACTOR_EN_TEST:
            // Forest Temple's lower hall uses -1 for a standard ground spawn.
            return actor->params == -1 ||
                   (actor->params >= STALFOS_TYPE_INVISIBLE && actor->params <= STALFOS_TYPE_CEILING);
        case ACTOR_EN_TITE:
            return actor->params == TEKTITE_RED || actor->params == TEKTITE_BLUE;
        case ACTOR_EN_WF:
            return actor->params == WOLFOS_NORMAL || actor->params == WOLFOS_WHITE;
        case ACTOR_EN_ZF:
            return actor->params == ENZF_TYPE_DINOLFOS || actor->params == ENZF_TYPE_LIZALFOS_LONE;
        default:
            return false;
    }
}

bool RatedNativeHealth(PlayState* play, const Actor* actor) {
    // Bongo's head spends this pool only after the native vulnerable-phase check.
    return OrdinaryCombatEnemy(play, actor) ||
           (actor->id == ACTOR_BOSS_SST && actor->category == ACTORCAT_BOSS && actor->params == BONGO_HEAD &&
            actor->colChkInfo.health && LiveRoomCombatActor(play, *actor) && play->sceneNum == SCENE_SHADOW_TEMPLE_BOSS &&
            !Flags_GetClear(play, actor->room));
}

bool NativeHostileProjectile(const PlayState* play, const Collider& attack) {
    const Actor& actor = *attack.actor;
    if (actor.category != ACTORCAT_PROP || (attack.atFlags & AT_TYPE_PLAYER) || !LiveRoomCombatActor(play, actor)) {
        return false;
    }
    // Octorok rocks and ordinary or Business Scrub nuts. Hint and stage nuts have scripted uses.
    return (actor.id == ACTOR_EN_OKUTA && actor.params == 0x10) ||
           (actor.id == ACTOR_EN_NUTSBALL && (actor.params == 0 || actor.params == 2));
}

struct RatedHealthAtInit {
    u8 health;
};
static ObjectExtension::Register<RatedHealthAtInit> RatedHealthAtInitRegister;

void ClearDepartedNamedLeads(PlayState* play) {
    if (!play || !gSaveContext.ship.tesseractEnabled || play->roomCtx.curRoom.num < 0) return;
    auto& defeated = gSaveContext.ship.tesseract.gear.namedLeadDefeated;
    if (!defeated) return;
    for (const auto& room : Rooms) {
        // The Boomerang room has a permanent native clear. Keep its latch through partial-clear saves.
        if (room.creatureRoom == Jabu || room.namedReward >= TESS_GEAR_NAMED_ROOMS) continue;
        if (play->sceneNum != room.scene || play->roomCtx.curRoom.num != room.room) {
            defeated &= ~(1u << room.namedReward);
        }
    }
}

bool HasCombatRecruit() {
    for (u8 id = TESS_RECRUIT_RAURU; id < TESS_RECRUIT_COUNT; ++id) {
        if (Tesseract_HasRecruit(id)) return true;
    }
    return false;
}

// Reserve one-based slots for packs. Only scale boss health pools independent of scripted phases.
constexpr u16 BossKeyBase = 0x100;
static_assert(ARRAY_COUNT(Rooms) < BossKeyBase);

u16 BossEncounterKey(PlayState* play) {
    if (!play || !gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < EncounterDamageRules ||
        gSaveContext.gameMode != GAMEMODE_NORMAL || play->roomCtx.curRoom.num < 0 || IS_CUTSCENE_LAYER) return 0;
    switch (play->sceneNum) {
        case SCENE_DEKU_TREE_BOSS:
        case SCENE_DODONGOS_CAVERN_BOSS:
            return BossKeyBase + play->sceneNum;
        default:
            return 0;
    }
}

f32 ScaleEnemyAttack(f32 damage, f32 strength) {
    const auto baseline = static_cast<s32>(std::clamp(std::round(damage * strength), 1.0f, 255.0f));
    return static_cast<f32>(std::min(Tesseract_ScaleRuleValue(baseline, TESS_RULE_DAMAGE), 255));
}

void PrepareBoss(Actor* actor) {
    // An unloaded object will finish here from OnActorInit after its native initialization.
    if (actor->init) return;
    const u16 key = BossEncounterKey(gPlayState);
    auto* king = actor->id == ACTOR_BOSS_DODONGO ? reinterpret_cast<BossDodongo*>(actor) : nullptr;
    // Gohma checks her unsigned HP byte as signed on the killing blow.
    const int hp = king ? king->health : static_cast<s8>(actor->colChkInfo.health);
    if (!key || !actor->update || hp <= 0 || actor->room != gPlayState->roomCtx.curRoom.num ||
        Flags_GetClear(gPlayState, actor->room)) {
        current.boss = nullptr;
        ClearSnapshot();
        return;
    }
    Snapshot(key);
    const auto maximum = ScaleEnemyHealth(hp, king ? 255 : 127, current.strength);
    ColliderJntSph* body;
    if (king) {
        king->health = maximum;
        body = &king->collider;
    } else {
        actor->colChkInfo.health = maximum;
        body = &reinterpret_cast<BossGoma*>(actor)->collider;
    }
    SetActorMaximumHealth(actor, maximum);
    for (s32 i = 0; i < body->count; ++i) {
        auto& damage = body->elements[i].info.toucher.damage;
        if (damage) damage = static_cast<u8>(ScaleEnemyAttack(damage, current.strength));
    }
}

void SpawnPack() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled) return;
    ClearDepartedNamedLeads(play);
    if (current.room && InRoom(play, *current.room)) return;
    if (current.room) {
        ClearSnapshot();
        current = Encounter();
    }
    if (BossEncounterKey(play) && !Flags_GetClear(play, play->roomCtx.curRoom.num)) {
        const s16 id = play->sceneNum == SCENE_DEKU_TREE_BOSS ? ACTOR_BOSS_GOMA : ACTOR_BOSS_DODONGO;
        for (Actor* a = play->actorCtx.actorLists[ACTORCAT_BOSS].head; a; a = a->next) {
            if (a->room != play->roomCtx.curRoom.num || a->id != id || GetActorListIndex(a) < 0) continue;
            if (current.boss != a) {
                current.boss = a;
                PrepareBoss(a);
            }
            return;
        }
    }
    current.boss = nullptr;
    const auto& save = gSaveContext.ship.tesseract;
    for (u8 slot = 0; slot < ARRAY_COUNT(Rooms); ++slot) {
        const auto& room = Rooms[slot];
        if (room.creatureRoom == Jabu && save.rulesVersion < VenomousRules) continue;
        if (!InRoom(play, room) || Flags_GetClear(play, room.room)) continue;
        const s8* nativeIndices = gSaveContext.sceneLayer >= SCENE_LAYER_ADULT_DAY && room.adultOriginals[0] >= 0
                                      ? room.adultOriginals
                                      : room.originals;
        Actor* originals[MaxNativePackSize]{};
        for (Actor* a = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; a; a = a->next) {
            if (a->room != room.room || a->id != room.species || !a->update) continue;
            if ((room.species == ACTOR_EN_TITE || room.species == ACTOR_EN_EIYER) && a->params != room.params) continue;
            const s16 index = GetActorListIndex(a);
            for (unsigned i = 0; i < room.nativeCount; ++i) {
                if (index == nativeIndices[i]) originals[i] = a;
            }
        }
        // A modified layout or absent native cohort keeps its own authored behavior.
        if (std::any_of(originals, originals + room.nativeCount, [](Actor* original) { return !original; })) continue;
        const unsigned added = room.nativeCount * (HasCombatRecruit() ? 2 : 1);
        // The open Trail uses normal field combat and XP as the player moves between enemies.
        const bool tracked = room.name != nullptr;
        if (tracked) {
            current.room = &room;
            for (unsigned i = 0; i < room.nativeCount; ++i) current.members[current.count++].actor = originals[i];
        }
        for (unsigned i = 0; i < added; ++i) {
            const Vec3f p = room.additions[i];
            Actor* extra = Actor_Spawn(&play->actorCtx, play, room.species, p.x, p.y, p.z, 0, 0, 0, room.params);
            if (tracked && extra && extra->update) current.members[current.count++].actor = extra;
        }
        if (!tracked) break;
        const bool completePack = current.count == room.nativeCount + added;
        current.remaining = current.count;
        Snapshot(slot + 1);
        if (completePack) {
            current.leadGrowthFits = NamedLeadGrowthFits(play, *current.members[0].actor);
            current.affix = RollCreatureAffix(save, slot);
        }
        if (current.affix) {
            current.legacy = save.rulesVersion < 2;
            if (current.legacy) {
                current.label = std::string(room.name) +
                    (current.affix->id == TESS_CREATURE_FLEET ? " - Super Speed" : " - Extra Large");
                current.affixSeen = true;
            } else if (std::string_view{current.affix->name}.starts_with("of ")) {
                current.label = std::string(room.name) + " " + current.affix->name;
            } else {
                current.label = std::string(current.affix->name) + " " + room.name;
            }
        }
        for (u8 i = 0; i < current.count; ++i) Prepare(current.members[i], i == 0);
        return;
    }
    ClearSnapshot();
}

Member* Find(const Actor* actor) {
    if (!actor) return nullptr;
    for (u8 i = 0; i < current.count; ++i) {
        if (current.members[i].actor == actor) return &current.members[i];
    }
    return nullptr;
}

void PackmateFell(PlayState* play, Actor* actor);
void TickPoison(PlayState* play);
void StartSuffixField(PlayState* play, const Actor* actor, s16 radius, u8 ticks);
void TickSuffixField(PlayState* play);
void TickHollowCall(PlayState* play);

struct NativeGearFight {
    s16 scene;
    s16 actor;
    u8 region;
    u8 claim;
};

constexpr NativeGearFight MinibossGear[] = {
    { SCENE_JABU_JABU, ACTOR_EN_BIGOKUTA, TESS_GEAR_WATER, 96 },
    { SCENE_WATER_TEMPLE, ACTOR_EN_TORCH2, TESS_GEAR_WATER, 97 },
    { SCENE_SPIRIT_TEMPLE_BOSS, ACTOR_EN_IK, TESS_GEAR_SPIRIT, 98 },
};

struct NativeDarkLink {};
static ObjectExtension::Register<NativeDarkLink> NativeDarkLinkRegister;

constexpr NativeGearFight BossGear[] = {
    { SCENE_DEKU_TREE_BOSS, ACTOR_BOSS_GOMA, TESS_GEAR_FOREST, 80 },
    { SCENE_DODONGOS_CAVERN_BOSS, ACTOR_BOSS_DODONGO, TESS_GEAR_FIRE, 81 },
    { SCENE_JABU_JABU_BOSS, ACTOR_BOSS_VA, TESS_GEAR_WATER, 82 },
    { SCENE_FOREST_TEMPLE_BOSS, ACTOR_BOSS_GANONDROF, TESS_GEAR_FOREST, 83 },
    { SCENE_FIRE_TEMPLE_BOSS, ACTOR_BOSS_FD2, TESS_GEAR_FIRE, 84 },
    { SCENE_WATER_TEMPLE_BOSS, ACTOR_BOSS_MO, TESS_GEAR_WATER, 85 },
    { SCENE_SPIRIT_TEMPLE_BOSS, ACTOR_BOSS_TW, TESS_GEAR_SPIRIT, 86 },
    { SCENE_SHADOW_TEMPLE_BOSS, ACTOR_BOSS_SST, TESS_GEAR_SHADOW, 87 },
    { SCENE_GANONDORF_BOSS, ACTOR_BOSS_GANON, TESS_GEAR_LIGHT, 88 },
};

bool CanAwardGear(const PlayState* play) {
    return play && gSaveContext.ship.tesseractEnabled && gSaveContext.gameMode == GAMEMODE_NORMAL &&
           !IS_CUTSCENE_LAYER;
}

u8 LootRegion(s16 scene) {
    switch (scene) {
        case SCENE_DEKU_TREE:
        case SCENE_FOREST_TEMPLE:
        case SCENE_KOKIRI_FOREST:
        case SCENE_LOST_WOODS:
        case SCENE_SACRED_FOREST_MEADOW: return TESS_GEAR_FOREST;
        case SCENE_DODONGOS_CAVERN:
        case SCENE_FIRE_TEMPLE:
        case SCENE_DEATH_MOUNTAIN_TRAIL:
        case SCENE_DEATH_MOUNTAIN_CRATER: return TESS_GEAR_FIRE;
        case SCENE_JABU_JABU:
        case SCENE_WATER_TEMPLE:
        case SCENE_ICE_CAVERN:
        case SCENE_ZORAS_RIVER:
        case SCENE_LAKE_HYLIA:
        case SCENE_ZORAS_FOUNTAIN: return TESS_GEAR_WATER;
        case SCENE_SPIRIT_TEMPLE:
        case SCENE_GERUDO_TRAINING_GROUND:
        case SCENE_GERUDO_VALLEY:
        case SCENE_DESERT_COLOSSUS:
        case SCENE_GERUDOS_FORTRESS:
        case SCENE_HAUNTED_WASTELAND: return TESS_GEAR_SPIRIT;
        case SCENE_SHADOW_TEMPLE:
        case SCENE_BOTTOM_OF_THE_WELL:
        case SCENE_GRAVEYARD: return TESS_GEAR_SHADOW;
        default: return TESS_GEAR_LIGHT;
    }
}

bool OrdinarySpecies(s16 actor) {
    switch (actor) {
        case ACTOR_EN_WF: case ACTOR_EN_FIREFLY: case ACTOR_EN_TITE: case ACTOR_EN_DEKUBABA:
        case ACTOR_EN_KAREBABA: case ACTOR_EN_OKUTA: case ACTOR_EN_REEBA: case ACTOR_EN_SKB:
        case ACTOR_EN_BUBBLE: case ACTOR_EN_CROW: case ACTOR_EN_ZF: case ACTOR_EN_DODONGO:
        case ACTOR_EN_AM: case ACTOR_EN_BB: case ACTOR_EN_BW: case ACTOR_EN_RD:
        case ACTOR_EN_VM: case ACTOR_EN_ST: return true;
        default: return false;
    }
}

bool IsNativeMiniboss(const PlayState* play, const Actor* actor) {
    switch (actor->id) {
        case ACTOR_EN_BIGOKUTA:
            // Both native spawns use the authored octopus platform. Actor_Kill leaves the link intact here.
            for (const auto* platform = play->actorCtx.actorLists[ACTORCAT_BG].head; platform;
                 platform = platform->next) {
                if (platform == actor->parent && platform->id == ACTOR_BG_BDAN_OBJECTS && platform->params == 0 &&
                    platform->child == actor && platform->room == actor->room && GetActorListIndex(platform) >= 0) {
                    return true;
                }
            }
            return false;
        case ACTOR_EN_TORCH2:
            return ObjectExtension::GetInstance().Has<NativeDarkLink>(actor);
        case ACTOR_EN_IK:
            // The Nabooru victory path sets the event just before reporting defeat.
            return actor->params == 0 && GetActorListIndex(actor) >= 0 &&
                   Flags_GetEventChkInf(EVENTCHKINF_FINISHED_NABOORU_BATTLE);
        default:
            return false;
    }
}

void AwardEnemyGear(Actor* actor, const Member* member) {
    auto* play = gPlayState;
    if (!CanAwardGear(play)) return;
    for (const auto& fight : MinibossGear) {
        if (play->sceneNum != fight.scene || actor->id != fight.actor) continue;
        if (IsNativeMiniboss(play, actor)) {
            TesseractGear::AwardFight(play, TesseractGear::FightReward::Miniboss, fight.claim, fight.region);
        }
        return;
    }
    const s16 index = GetActorListIndex(actor);
    if (actor->category != ACTORCAT_ENEMY || !OrdinarySpecies(actor->id) || (index < 0 && !member)) return;
    if (actor->room >= 0 && actor->room < 32 && Flags_GetClear(play, actor->room)) return;
    const u16 slot = index >= 0 ? u16(index) : u16(0x8000 + (member - current.members));
    const u32 identity = (u32(play->sceneNum) << 24) | (u32(u8(actor->room)) << 16) | slot;
    TesseractGear::OrdinaryDefeat(play, identity, LootRegion(play->sceneNum));
}

void AwardBossGear(void* ptr) {
    auto* play = gPlayState;
    if (!ptr || !CanAwardGear(play)) return;
    const auto* actor = static_cast<const Actor*>(ptr);
    if (actor == current.boss) {
        current.boss = nullptr;
        ClearSnapshot();
    }
    for (const auto& fight : BossGear) {
        if (play->sceneNum != fight.scene || actor->id != fight.actor) continue;
        TesseractGear::AwardFight(play, TesseractGear::FightReward::Boss, fight.claim, fight.region);
        return;
    }
}

void Defeat(void* ptr) {
    if (ptr == current.wardNeedle.target) current.wardNeedle = {};
    auto* actor = static_cast<Actor*>(ptr);
    if (!actor || !gSaveContext.ship.tesseractEnabled) return;
    auto* member = Find(actor);
    if (member && member->defeated) return;
    const bool namedLead = member == &current.members[0] && current.affix;
    auto& defeated = gSaveContext.ship.tesseract.gear.namedLeadDefeated;
    const u8 bit = namedLead ? 1u << current.room->namedReward : 0;
    const bool awardNamed = namedLead && !(defeated & bit) && CanAwardGear(gPlayState);
    if (actor->category == ACTORCAT_ENEMY && (!namedLead || awardNamed)) Tesseract_AwardEncounterXP(2);
    if (awardNamed) {
        defeated |= bit;
        const unsigned bonus = 2 * current.count;
        Tesseract_AwardEncounterXP(bonus);
        std::string message = current.label + " defeated. ";
        if (!current.legacy) message += std::string(current.affix->effect) + ". ";
        Notification::Emit({ .message = message + "Bonus XP +" + std::to_string(bonus), .fitMessage = true });
    }
    if (member) {
        member->defeated = true;
        if (namedLead) {
            current.stingerDive = {};
            current.motespun = {};
            current.bellPeers = 0;
            current.reviversBaneActive = false;
            current.snareline.owner = nullptr;
            current.rivenTetherBroken = false;
            current.stolenBreath = false;
            current.grip = {};
            current.burningOath = false;
            current.patientPoisonArmed = false;
            current.borrowedMoment = BorrowedMoment::Idle;
            current.waitingBlade = {};
            current.shortFuse = {};
        }
        if (current.splitMember && (namedLead || member == &current.members[current.splitMember])) {
            current.splitMember = 0;
        }
        --current.remaining;
        if (!namedLead) {
            PackmateFell(gPlayState, actor);
            auto* lead = current.members[0].actor;
            if (lead && member->prepared && actor->id == ACTOR_EN_WF &&
                Tesseract_CreatureAffix(lead) == TESS_CREATURE_LAST_WATCH && InRoom(gPlayState, *current.room)) {
                StartSuffixField(gPlayState, actor, 32, 60);
                if (current.remaining == 1) Tesseract_CreatureTell(gPlayState, lead);
            }
        }
        if (namedLead && InRoom(gPlayState, *current.room)) {
            if (current.affix->id == TESS_CREATURE_LAST_CINDER) StartSuffixField(gPlayState, actor, 32, 55);
            if (current.affix->id == TESS_CREATURE_COLD_WAKE) StartSuffixField(gPlayState, actor, 57, 115);
        }
        if (current.remaining == 0) ClearSnapshot();
    }
    if (awardNamed) TesseractGear::NamedDefeat(gPlayState, current.room->namedReward, current.room->region);
    if (!namedLead) AwardEnemyGear(actor, member);
}

Actor* RiphunterFighter(PlayState* play, u8 fighter);
u8 FighterId(PlayState* play, const Actor* actor);
bool HearthGiftActive(PlayState* play);
bool GripWindowLive(PlayState* play);
bool ReviversBanePursuit(PlayState* play, Actor* wolf);
void DefenseSparks(PlayState* play, Actor* actor, Color_RGBA8 color);
void TickBellToll(PlayState* play);
void TickShallows(PlayState* play);
bool ShoreLive(PlayState* play);

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::AfterSceneCommands>([](s16) {
        auto* play = gPlayState;
        // Scene commands also run before the initial room has been selected.
        if (!play || !gSaveContext.ship.tesseractEnabled || play->roomCtx.curRoom.num < 0) return;
        const auto key = gSaveContext.ship.tesseract.encounterKey;
        if (key && key == BossEncounterKey(play) && play->numSetupActors) return;
        if (key && (key > ARRAY_COUNT(Rooms) || !InRoom(play, Rooms[key - 1]) || !play->numSetupActors)) {
            ClearSnapshot();
        }
    });
    gi->RegisterGameHook<GameInteractor::OnSceneSpawnActors>(SpawnPack);
    gi->RegisterGameHook<GameInteractor::OnActorInit>([](void* ptr) {
        auto* actor = static_cast<Actor*>(ptr);
        if (!actor) return;
        if (actor == current.boss) PrepareBoss(actor);
        if (auto* m = Find(actor)) {
            Prepare(*m, m == &current.members[0]);
        } else if (Tesseract_ScaleRuleValue(100, TESS_RULE_HEALTH) != 100 && RatedNativeHealth(gPlayState, actor)) {
            // The room's scene-spawn hook assigns named pack membership after native initialization.
            ObjectExtension::GetInstance().Set<RatedHealthAtInit>(actor, { actor->colChkInfo.health });
        }
    });
    gi->RegisterGameHook<GameInteractor::OnActorUpdate>([](void* ptr) {
        auto* actor = static_cast<Actor*>(ptr);
        if (!gSaveContext.ship.tesseractEnabled || !actor ||
            (actor->category != ACTORCAT_ENEMY && actor->category != ACTORCAT_BOSS)) return;
        auto& extensions = ObjectExtension::GetInstance();
        const auto* initial = extensions.Get<RatedHealthAtInit>(actor);
        if (!initial) return;
        const bool prepare = actor->colChkInfo.health == initial->health && !Find(actor) &&
                             RatedNativeHealth(gPlayState, actor);
        extensions.Remove<RatedHealthAtInit>(actor);
        if (prepare) {
            actor->colChkInfo.health = ScaleEnemyHealth(actor->colChkInfo.health, 255, 1.0f);
            SetActorMaximumHealth(actor, actor->colChkInfo.health);
        }
    });
    gi->RegisterGameHook<GameInteractor::OnEnemyDefeat>(Defeat);
    // Filter hooks run after the general defeat hooks that credit XP and recover the party.
    gi->RegisterGameHookForFilter<GameInteractor::OnBossDefeat>([](void*) { return CanAwardGear(gPlayState); },
                                                               AwardBossGear);
    gi->RegisterGameHook<GameInteractor::OnPlayDrawEnd>([] { DrawShallows(gPlayState); });
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>([](void* ptr) {
        if (ptr == current.boss) current.boss = nullptr;
        if (ptr == current.members[0].actor) current.salt = {};
        if (ptr == current.shallows.pending || ptr == current.members[0].actor) current.shallows = {};
        if (ptr == current.wardNeedle.wearer || ptr == current.wardNeedle.target) current.wardNeedle = {};
        if (ptr == current.brokenPattern.target) current.brokenPattern = {};
        if (ptr == current.hearthGift.wearer || ptr == current.hearthGift.recipient) current.hearthGift = {};
        if (ptr == current.absorbedFire) current.absorbedFire = nullptr;
        if (ptr == current.watchedShot) current.watchedShot = nullptr;
        if (ptr == current.ashFire) current.ashFire = nullptr;
        if (ptr == current.riphunterBurst.actor) current.riphunterBurst = {};
        if (ptr == current.grudgingStagger.actor) current.grudgingStagger = {};
        if (ptr == current.fairFight.fire) current.fairFight.fire = nullptr;
        if (ptr == current.fairFight.spin) current.fairFight.spin = nullptr;
        if (ptr == current.chaser.target) current.chaser = {};
        if (ptr == current.sparkPrior.target) current.sparkPrior = {};
        if (ptr == current.sparkWindup.target) current.sparkWindup.target = nullptr;
        if (ptr == current.hazards[0].sparkAim.target) current.hazards[0].sparkAim = {};
        if (ptr == current.pouchSupply.actor) current.pouchSupply = {};
        if (ptr == current.markedPrey.actor) current.markedPrey = {};
        if (ptr == current.potionWatch.actor) {
            current.potionWatch = {};
            current.potionWatchTicks = 0;
        }
        for (auto& recovery : current.spareStep) {
            if (recovery.wearer == ptr) recovery = {};
        }
        for (auto& grip : current.rescueLineGrip) {
            if (grip.recipient == ptr) grip = {};
        }
        if (current.affix && current.affix->id == TESS_CREATURE_ASHEN_WITNESSES) {
            for (auto& mark : current.ashenMarks) {
                if (mark.recipient == ptr) mark = {};
            }
        }
        if (current.affix && current.affix->id == TESS_CREATURE_STOLEN_LIGHT) {
            for (auto& light : current.stolenLight) {
                if (light.attack == ptr) light.attack = nullptr;
            }
        }
        if (auto* m = Find(static_cast<Actor*>(ptr))) {
            if (current.splitMember && (m == &current.members[0] || m == &current.members[current.splitMember])) {
                current.splitMember = 0;
            }
            if (m == &current.members[0] && current.affix && IsCreatureCast(current.affix->id)) {
                for (auto& hazard : current.hazards) hazard = {};
            }
            if (m == &current.members[0]) {
                current.stingerDive = {};
                current.highPerch = {};
                current.motespun = {};
                current.buriedHook = {};
                current.returningTides = {};
                current.bellPeers = 0;
                current.linkedGuardHealth = 0;
                current.reviversBaneActive = false;
                current.snareline.owner = nullptr;
                current.rivenTetherBroken = false;
                current.stolenBreath = false;
                current.grip = {};
                current.burningOath = false;
                if (current.affix && current.affix->id == TESS_CREATURE_GLASS_HALL) {
                    for (auto& shard : current.glassShards) shard = {};
                }
                current.patientPoisonArmed = false;
                current.hoardedSpark = false;
                current.sparkWindup = {};
                current.sparkPrior = {};
                current.borrowedMoment = BorrowedMoment::Idle;
                current.waitingBlade = {};
                current.shortFuse = {};
                current.markedPrey = {};
                current.openSeamSide = 0;
                current.potionWatch = {};
                current.fairFight = {};
                current.potionWatchTicks = 0;
            }
            m->actor = nullptr;
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>([] {
        ClearDepartedNamedLeads(gPlayState);
        if (!current.room) return;
        if (!InRoom(gPlayState, *current.room)) {
            ClearSnapshot();
            current = Encounter();
            return;
        }
        for (u8 fighter = 1; fighter < TESS_RECRUIT_COUNT; ++fighter) {
            auto& grip = current.rescueLineGrip[fighter];
            if (grip.recipient &&
                (Tesseract_TrialRunning() || RiphunterFighter(gPlayState, fighter) != grip.recipient)) {
                grip = {};
            }
        }
        TickShallows(gPlayState);
        if (current.hearthGift.copy && !HearthGiftActive(gPlayState)) current.hearthGift = {};
        if (current.grip.recipient && !GripWindowLive(gPlayState)) current.grip = {};
        auto& ward = current.wardNeedle;
        if (ward.wearer && (ward.wearer != RiphunterFighter(gPlayState, TESS_RECRUIT_SHEIK) ||
                            !RiphunterFighter(gPlayState, TESS_RECRUIT_NONE) || Tesseract_TrialRunning() ||
                            gPlayState->roomCtx.status || gPlayState->transitionTrigger || gPlayState->transitionMode)) {
            ward = {};
        } else if (ward.target && gPlayState->gameplayFrames - ward.frame > TesseractGear::WardNeedleFrames) {
            // The outgoing mark can expire on the same update that a fresh needle awaits HP confirmation.
            ward.target = nullptr;
            ward.copy = 0;
            if (!ward.pendingCopy) ward.wearer = nullptr;
        }
        if ((current.shortFuse.firstBreaks || current.shortFuse.ready || current.shortFuse.contacts) &&
            (!RiphunterFighter(gPlayState, TESS_RECRUIT_NONE) || gPlayState->roomCtx.status ||
             gPlayState->transitionTrigger || gPlayState->transitionMode || Tesseract_TrialRunning())) {
            current.shortFuse = {};
        }
        if (current.borrowedMoment != BorrowedMoment::Idle &&
            (gSaveContext.health <= 0 || !GET_PLAYER(gPlayState) ||
             (GET_PLAYER(gPlayState)->stateFlags1 & PLAYER_STATE1_DEAD) || gPlayState->roomCtx.status ||
             gPlayState->transitionTrigger || gPlayState->transitionMode || Tesseract_TrialRunning())) {
            current.borrowedMoment = BorrowedMoment::Idle;
        }
        if (current.reviversBaneActive &&
            (gPlayState->gameplayFrames - current.reviversBaneFrame > ReviversBaneFrames ||
             !GET_PLAYER(gPlayState) || gSaveContext.health <= 0 ||
             (GET_PLAYER(gPlayState)->stateFlags1 & PLAYER_STATE1_DEAD) ||
             gPlayState->roomCtx.status || gPlayState->transitionTrigger != TRANS_TRIGGER_OFF ||
             gPlayState->transitionMode != TRANS_MODE_OFF || Tesseract_TrialRunning())) {
            current.reviversBaneActive = false;
        }
        if (auto& mark = current.markedPrey; mark.actor) {
            const u32 age = gPlayState->gameplayFrames - mark.frame;
            if (RiphunterFighter(gPlayState, mark.fighter) != mark.actor) {
                mark = {};
            } else if (age && age <= 30 && age % 10 == 0) {
                DefenseSparks(gPlayState, mark.actor, MarkedPreyColor);
            }
        }
        if (current.potionWatch.actor &&
            (gPlayState->gameplayFrames - current.potionWatch.frame >= PotionWatchWindow ||
             RiphunterFighter(gPlayState, current.potionWatch.fighter) != current.potionWatch.actor)) {
            current.potionWatch = {};
            current.potionWatchTicks = 0;
        }
        if (current.remaining && current.affix &&
            (current.affix->id == TESS_CREATURE_VENOMOUS || current.affix->id == TESS_CREATURE_SECOND_VENOM ||
             current.affix->id == TESS_CREATURE_PATIENT_STINGER ||
             current.affix->id == TESS_CREATURE_WOUND_COLLECTOR)) {
            TickPoison(gPlayState);
        }
        if (current.suffixField.ticks) TickSuffixField(gPlayState);
        if (current.bellPeers) TickBellToll(gPlayState);
        if (current.affix && current.affix->id == TESS_CREATURE_HOLLOW_CALL) TickHollowCall(gPlayState);
        if (current.affixSeen && current.members[0].actor && !current.members[0].defeated) {
            Tesseract_StoryNamedPack(gPlayState, current.members[0].actor, current.affix->id == TESS_CREATURE_FLEET,
                                     current.legacy ? nullptr : current.affix->warning);
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { current = Encounter(); });
}
static RegisterShipInitFunc init(Register);
}

extern "C" void Tesseract_MarkNativeDarkLink(const PlayState* play, const Actor* illusionRoom, const Actor* darkLink) {
    // Dark Link uses the Player update, which reads the actor's parent field.
    if (CanAwardGear(play) && play->sceneNum == SCENE_WATER_TEMPLE && darkLink && darkLink->id == ACTOR_EN_TORCH2 &&
        illusionRoom && illusionRoom->id == ACTOR_EN_BLKOBJ && darkLink->room == illusionRoom->room &&
        GetActorListIndex(illusionRoom) >= 0) {
        ObjectExtension::GetInstance().Set<NativeDarkLink>(darkLink, NativeDarkLink{});
    }
}

static bool ScaledBoss(PlayState* play, const Actor* actor) {
    if (!actor || actor != current.boss || actor->init || !actor->update) return false;
    const u16 key = BossEncounterKey(play);
    if (!key || gSaveContext.ship.tesseract.encounterKey != key || actor->room != play->roomCtx.curRoom.num) return false;
    // King Dodongo awards XP on the next update. Don't scale lingering breath after the killing hit.
    return actor->id == ACTOR_BOSS_DODONGO ? reinterpret_cast<const BossDodongo*>(actor)->health > 0
                                           : static_cast<s8>(actor->colChkInfo.health) > 0;
}

static f32 EncounterDefense(f32 damage) {
    return std::max(1.0f, std::round(damage / (1.0f + (current.strength - 1.0f) * 0.4f)));
}

extern "C" u8 Tesseract_KingDodongoBreathDamage(PlayState* play, const Actor* fire, u8 damage) {
    if (!fire || fire->id != ACTOR_EN_BDFIRE || fire->params < 0 || !ScaledBoss(play, fire->parent) ||
        fire->room != fire->parent->room || fire->parent->id != ACTOR_BOSS_DODONGO) return damage;
    return damage ? static_cast<u8>(ScaleEnemyAttack(damage, current.strength)) : 0;
}

// These boss scripts debit sword HP directly after testing their own vulnerability window.
extern "C" u8 Tesseract_BossSwordDamage(PlayState* play, const Actor* boss, u8 damage) {
    return damage && ScaledBoss(play, boss) ? static_cast<u8>(EncounterDefense(damage)) : damage;
}

extern "C" s32 Tesseract_ScaleDirectEnemyDamage(const PlayState* play, const Actor* actor, s32 damage, bool bounced) {
    // The actor's own attack script is responsible for accepting the hit before asking for its damage.
    if (bounced || !actor || !(actor->flags & ACTOR_FLAG_HOSTILE) || !LiveRoomCombatActor(play, *actor)) return damage;
    return Tesseract_ScaleRuleValue(damage, TESS_RULE_DAMAGE);
}

extern "C" f32 Tesseract_ScaleEncounterDamage(PlayState* play, const Collider* attack, const Actor* defender,
                                              f32 damage, f32* steadyDamage) {
    if (damage <= 0.0f || !attack || !attack->actor || !defender || !gSaveContext.ship.tesseractEnabled) return damage;

    const bool trackedRoom = current.room && gSaveContext.ship.tesseract.rulesVersion >= EncounterDamageRules &&
                             InRoom(play, *current.room);
    const bool customDamage = Tesseract_ScaleRuleValue(100, TESS_RULE_DAMAGE) != 100;
    if (!customDamage && (!trackedRoom || current.strength == 1.0f)) return damage;

    const auto fighting = [](const Actor* actor) {
        const auto* member = Find(actor);
        return member && member->prepared && !member->defeated && actor->update && actor->colChkInfo.health &&
               actor->room == current.room->room;
    };
    if ((attack->atFlags & AT_TYPE_ENEMY) && play && GET_PLAYER(play) &&
        RiphunterFighter(play, FighterId(play, defender)) == defender) {
        f32 strength = 1.0f;
        if (trackedRoom && fighting(attack->actor)) {
            strength = current.strength;
        } else if (!customDamage || (attack->atFlags & AT_BOUNCED) ||
                   (!OrdinaryCombatEnemy(play, attack->actor) && !NativeHostileProjectile(play, *attack))) {
            return damage;
        }
        if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage = ScaleEnemyAttack(*steadyDamage, strength);
        return ScaleEnemyAttack(damage, strength);
    }
    if (trackedRoom && current.strength != 1.0f && (attack->atFlags & AT_TYPE_PLAYER) && fighting(defender)) {
        return EncounterDefense(damage);
    }
    return damage;
}

extern "C" bool Tesseract_IsEncounterMember(const Actor* actor) {
    return gSaveContext.ship.tesseractEnabled && current.room && InRoom(gPlayState, *current.room) && Find(actor);
}

extern "C" f32 Tesseract_EncounterTravelSpeed(const Actor* actor) {
    const bool fleet = Tesseract_CreatureLegacy(actor) ? current.affix->id == TESS_CREATURE_FLEET
                                                      : Tesseract_CreatureAffix(actor) == TESS_CREATURE_FLEET;
    if (fleet) {
        return std::clamp(actor->speedXZ * 1.30f, -11.0f, 11.0f);
    }
    // The native move restores AI speed immediately afterward. Saria's cap still applies last.
    if (current.reviversBaneActive && actor == current.members[0].actor &&
        ReviversBanePursuit(gPlayState, current.members[0].actor)) {
        return std::min(actor->speedXZ * 1.25f, 10.0f);
    }
    return actor->speedXZ;
}

// Callers also require an active, hostile, targetable actor in the current room.
// A boss actor list can include body parts, doubles, missiles and scenery.
extern "C" bool Tesseract_IsBossBody(PlayState* play, const Actor* actor) {
    if (actor->category != ACTORCAT_BOSS || !actor->draw) return false;
    if (actor->id == ACTOR_BOSS_GANON2) {
        return play->sceneNum == SCENE_GANON_BOSS && static_cast<s8>(actor->colChkInfo.health) > 0;
    }
    for (const auto& boss : BossGear) {
        if (boss.scene != play->sceneNum || boss.actor != actor->id) continue;
        switch (actor->id) {
            case ACTOR_BOSS_DODONGO: return reinterpret_cast<const BossDodongo*>(actor)->health > 0;
            case ACTOR_BOSS_VA: return actor->params == -1; // Barinade's body uses a fight phase instead of HP.
            case ACTOR_BOSS_SST: return actor->params == BONGO_HEAD;
            case ACTOR_BOSS_FD2:
                return actor->parent && actor->parent->id == ACTOR_BOSS_FD && actor->parent->update &&
                       static_cast<s8>(actor->parent->colChkInfo.health) > 0;
            case ACTOR_BOSS_MO: return actor->params == 0 && actor->colChkInfo.health > 0;
            case ACTOR_BOSS_GANONDROF: return actor->params == 1 && actor->colChkInfo.health > 0;
            case ACTOR_BOSS_GANON:
            case ACTOR_BOSS_TW:
                if (actor->params >= 0x64) return false;
                break;
        }
        return static_cast<s8>(actor->colChkInfo.health) > 0;
    }
    return false;
}

extern "C" TesseractCreatureAffix Tesseract_CreatureAffix(const Actor* actor) {
    const auto& lead = current.members[0];
    return actor && actor == lead.actor && lead.prepared && !lead.defeated && current.affix &&
                   gSaveContext.ship.tesseractEnabled && actor->colChkInfo.health
               ? current.affix->id : TESS_CREATURE_ORDINARY;
}

extern "C" f32 Tesseract_CreaturePoseScale(const Actor* actor) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (affix == TESS_CREATURE_DIMINUTIVE) return TESS_CREATURE_DIMINUTIVE_SCALE;
    // Towering already has its separate native contact dimensions in Prepare.
    return affix != TESS_CREATURE_ORDINARY && affix != TESS_CREATURE_TOWERING && current.leadGrowthFits
               ? NamedLeadGrowth : 1.0f;
}

extern "C" bool Tesseract_CreatureLegacy(const Actor* actor) {
    return current.legacy && actor && current.members[0].actor == actor && !current.members[0].defeated;
}

extern "C" void Tesseract_CreatureTell(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_ORDINARY && InRoom(play, *current.room)) {
        current.affixSeen = true;
    }
}

namespace {
Vec3f Along(Vec3f point, s16 yaw, float distance) {
    point.x += Math_SinS(yaw) * distance;
    point.z += Math_CosS(yaw) * distance;
    return point;
}

bool ClearLine(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

bool WolfosSight(PlayState* play, const Actor& wolf, const Actor& target) {
    auto focus = wolf.world.pos;
    focus.y += 25.0f;
    return ClearLine(play, focus, target.focus.pos) && ClearLine(play, target.focus.pos, focus);
}

bool LastWatchSight(PlayState* play, const Actor& wolf, const Actor& target) {
    if (!WolfosSight(play, wolf, target)) return false;
    const auto& mist = current.suffixField;
    if (!mist.ticks || !mist.age) return true;
    if (current.remaining == 1 && current.count > 1 &&
        std::all_of(current.members + 1, current.members + current.count,
                    [](const Member& member) { return member.prepared && member.defeated; })) return true;

    // Clip against the same low mist bank drawn at the latest fallen packmate.
    const auto& from = wolf.world.pos;
    const auto& to = target.focus.pos;
    const f32 dx = to.x - from.x;
    const f32 dz = to.z - from.z;
    // Limit the ray to the mist's height before finding the nearest point in XZ.
    const f32 y = from.y + 25.0f - mist.point.y;
    const f32 dy = to.y - mist.point.y - y;
    f32 enter = 0.0f;
    f32 exit = 1.0f;
    if (dy == 0.0f) {
        if (y < 0.0f || y > 54.0f) return true;
    } else {
        const f32 bottom = -y / dy;
        const f32 top = (54.0f - y) / dy;
        enter = std::max(enter, std::min(bottom, top));
        exit = std::min(exit, std::max(bottom, top));
        if (enter > exit) return true;
    }
    const f32 length2 = dx * dx + dz * dz;
    const f32 projection = (mist.point.x - from.x) * dx + (mist.point.z - from.z) * dz;
    const f32 t = length2 > 0.0f ? std::clamp(projection / length2, enter, exit) : enter;
    const f32 x = from.x + t * dx - mist.point.x;
    const f32 z = from.z + t * dz - mist.point.z;
    return x * x + z * z > mist.radius * mist.radius;
}

bool SafeFloor(PlayState* play, Vec3f& point, bool stableTerrain = false) {
    Vec3f above = point;
    above.y += 22.0f;
    CollisionPoly* poly = nullptr;
    s32 bg;
    const auto floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &above);
    if (!poly || std::fabs(floor - point.y) > (stableTerrain ? 10.0f : 20.0f)) return false;
    if (stableTerrain) {
        if (bg != BGCHECK_SCENE || poly->normal.y < 0x6000 ||
            SurfaceType_GetSceneExitIndex(&play->colCtx, poly, bg)) return false;
        const auto property = func_80041EA4(&play->colCtx, poly, bg);
        if (property == FLOOR_PROPERTY_5 || property == FLOOR_PROPERTY_12) return false;
    }
    const auto type = SurfaceType_GetFloorType(&play->colCtx, poly, bg);
    if (type == FLOOR_TYPE_2 || type == FLOOR_TYPE_3 || type == FLOOR_TYPE_9) return false;
    point.y = floor;
    return true;
}

void Mark(PlayState* play, Vec3f point, Color_RGBA8 color) {
    Vec3f still{};
    Color_RGBA8 edge{ u8(color.r / 2), u8(color.g / 2), u8(color.b / 2), 255 };
    EffectSsKiraKira_SpawnSmall(play, &point, &still, &still, &color, &edge);
}

TesseractCreatureAffix PackAffix(PlayState* play) {
    const auto affix = Tesseract_CreatureAffix(current.members[0].actor);
    const bool pack = (affix >= TESS_CREATURE_DOMINANT && affix <= TESS_CREATURE_TRUCEBOUND) ||
                      affix == TESS_CREATURE_RALLYING_CRY || affix == TESS_CREATURE_SPLIT_PACK ||
                      affix == TESS_CREATURE_BURNING_OATH ||
                      affix == TESS_CREATURE_DUELIST || affix == TESS_CREATURE_STRAGGLEHOUND ||
                      affix == TESS_CREATURE_FRONTBREAKER || affix == TESS_CREATURE_WARDSEEKER ||
                      affix == TESS_CREATURE_CHASER || affix == TESS_CREATURE_BACKBITER ||
                      affix == TESS_CREATURE_REAR_GUARD || affix == TESS_CREATURE_FALSE_RETREAT ||
                      affix == TESS_CREATURE_SHIELD_LINE || affix == TESS_CREATURE_PANICKED;
    return pack && InRoom(play, *current.room) ? affix : TESS_CREATURE_ORDINARY;
}

Actor* LivePackMember(const Member& member) {
    auto* actor = member.actor;
    if (!actor || !member.prepared || member.defeated || !actor->update || !actor->colChkInfo.health ||
        !(actor->flags & ACTOR_FLAG_ATTENTION_ENABLED) || actor->room != current.room->room) return nullptr;
    if (actor->id == ACTOR_EN_WF && reinterpret_cast<EnWf*>(actor)->action == WOLFOS_ACTION_WAIT_TO_APPEAR) {
        return nullptr;
    }
    return actor;
}

bool PackmatesClose(PlayState* play, Actor* a, Actor* b, f32 range) {
    return std::fabs(a->world.pos.y - b->world.pos.y) < 46.0f && Actor_WorldDistXZToActor(a, b) < range &&
           ClearLine(play, a->focus.pos, b->focus.pos);
}

Actor* HarvestMoonDonor(PlayState* play, Actor* caster) {
    const int health = caster->colChkInfo.health;
    const int maximum = current.members[0].maxHealth;
    if (current.harvestMoonUsed || health < 1 || health >= maximum || 2 * health > maximum) return nullptr;

    Actor* donor = nullptr;
    f32 range = 150.0f;
    for (u8 i = 1; i < current.count; ++i) {
        const auto& member = current.members[i];
        auto* peer = LivePackMember(member);
        if (!peer || !member.maxHealth || peer->colChkInfo.health <= 1 ||
            2 * peer->colChkInfo.health <= member.maxHealth || !PackmatesClose(play, caster, peer, range)) continue;
        donor = peer;
        range = Actor_WorldDistXZToActor(caster, donor);
    }
    return donor;
}

void ReleaseHarvestMoon(PlayState* play, Actor* caster) {
    const auto& wolf = *reinterpret_cast<const EnWf*>(caster);
    if (wolf.action != WOLFOS_ACTION_AFFIX || wolf.affixTicks != wolf.affixActiveTicks) return;
    auto* donor = HarvestMoonDonor(play, caster);
    if (!donor) return;

    auto& casterHealth = caster->colChkInfo.health;
    auto& donorHealth = donor->colChkInfo.health;
    const int transfer = std::min({ 3, current.members[0].maxHealth - casterHealth, donorHealth - 1 });
    donorHealth -= transfer;
    casterHealth += transfer;
    current.harvestMoonUsed = true;

    constexpr Color_RGBA8 moonlight{ 255, 230, 143, 255 };
    const auto from = donor->focus.pos;
    const auto to = caster->focus.pos;
    for (const f32 part : { 0.25f, 0.5f, 0.75f }) {
        Mark(play, { from.x + part * (to.x - from.x), from.y + part * (to.y - from.y),
                     from.z + part * (to.z - from.z) }, moonlight);
    }
    DefenseSparks(play, caster, moonlight);
}

bool PackLeadStanding(const Actor* lead) {
    if (lead->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) return false;
    if (lead->id == ACTOR_EN_FIREFLY) return lead->colorFilterTimer == 0;
    const auto action = reinterpret_cast<const EnWf*>(lead)->action;
    return (lead->bgCheckFlags & BGCHECKFLAG_GROUND) && action != WOLFOS_ACTION_STUNNED &&
           action != WOLFOS_ACTION_DAMAGED && action != WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH;
}

void RallyWoundedPackmate(PlayState* play, Actor* lead) {
    if (current.rallyMember || lead->freezeTimer || !PackLeadStanding(lead)) return;
    for (u8 i = 1; i < current.count; ++i) {
        auto& member = current.members[i];
        auto* ally = LivePackMember(member);
        if (!ally || ally->id != ACTOR_EN_WF || !member.maxHealth ||
            2 * ally->colChkInfo.health > member.maxHealth || !PackmatesClose(play, lead, ally, 115.0f)) continue;
        current.rallyMember = i;
        member.packOrderUntil = play->gameplayFrames + 72;
        Audio_PlayActorSound2(lead, NA_SE_EN_WOLFOS_CRY);
        Tesseract_CreatureTell(play, lead);
        Mark(play, lead->focus.pos, { 255, 190, 85, 255 });
        Mark(play, ally->focus.pos, { 255, 190, 85, 255 });
        return;
    }
}

bool PackMovementReady(const Actor* actor) {
    if (actor->id != ACTOR_EN_WF || actor->freezeTimer || !PackLeadStanding(actor)) return false;
    const auto action = reinterpret_cast<const EnWf*>(actor)->action;
    return action == WOLFOS_ACTION_WAIT || action == WOLFOS_ACTION_RUN_AT_PLAYER ||
           action == WOLFOS_ACTION_RUN_AROUND_PLAYER || action == WOLFOS_ACTION_SEARCH_FOR_PLAYER ||
           action == WOLFOS_ACTION_SIDESTEP || action == WOLFOS_ACTION_PACK_MOVE;
}

bool FormationCombatLive(PlayState* play) {
    auto* player = GET_PLAYER(play);
    return player && player->actor.update && gSaveContext.health > 0 && !Player_InCsMode(play) &&
           play->transitionTrigger == TRANS_TRIGGER_OFF && play->transitionMode == TRANS_MODE_OFF;
}

void TickHollowCall(PlayState* play) {
    if (!Tesseract_FieldActive(play) || Tesseract_TrialRunning() || gSaveContext.health <= 0) return;
    auto* wolf = LivePackMember(current.members[0]);
    if (!wolf || wolf->id != ACTOR_EN_WF || wolf->freezeTimer) return;
    auto& listener = GET_PLAYER(play)->actor;
    const auto& feet = listener.world.pos;
    if (!(listener.bgCheckFlags & BGCHECKFLAG_GROUND) || std::fabs(feet.y - wolf->world.pos.y) > 25.0f ||
        Actor_WorldDistXZToActor(&listener, wolf) > 180.0f) return;
    if (--current.hollowCallTicks != 0) return;
    current.hollowCallTicks = 110;

    // Leave the native pool alone when every slot already carries a sound.
    if (std::all_of(play->soundSources, play->soundSources + ARRAY_COUNT(play->soundSources),
                    [](const SoundSource& source) { return source.countdown != 0; })) return;

    constexpr f32 Distance = 90.0f;
    const s16 towardWolf = Actor_WorldYawTowardActor(&listener, wolf);
    for (bool right : { current.hollowCallRight, !current.hollowCallRight }) {
        const auto yaw = static_cast<s16>(towardWolf + (right ? 0x4000 : -0x4000));
        auto point = Along(feet, yaw, Distance);
        if (!SafeFloor(play, point, true) || !Tesseract_CreatureLane(play, &feet, yaw, Distance)) continue;
        const bool occupied = std::any_of(current.members, current.members + current.count, [&](const Member& member) {
            auto* actor = member.actor;
            return actor && actor->update && !member.defeated && actor->colChkInfo.health &&
                   std::fabs(actor->world.pos.y - point.y) < 35.0f && Actor_WorldDistXZToPoint(actor, &point) < 36.0f;
        });
        if (occupied) continue;
        point.y += 16.0f;
        SoundSource_PlaySfxAtFixedWorldPos(play, &point, 20, NA_SE_EN_WOLFOS_WALK);
        current.hollowCallRight = !right;
        Tesseract_CreatureTell(play, wolf);
        return;
    }
}

constexpr f32 BeaconRange = 155.0f;
constexpr f32 BeaconStandoff = 50.0f;
constexpr u32 BeaconOrderTicks = 30;
constexpr Color_RGBA8 BeaconColor{ 103, 224, 242, 255 };

bool BeaconActive(PlayState* play, const Actor* lead) {
    if (!current.room || !InRoom(play, *current.room) || play->roomCtx.status ||
        !lead || lead != LivePackMember(current.members[0]) || lead->id != ACTOR_EN_WF ||
        Tesseract_CreatureAffix(lead) != TESS_CREATURE_BEACON || Tesseract_TrialRunning()) return false;

    const auto* player = GET_PLAYER(play);
    // Player_InCsMode also treats Hookshot travel as a cutscene.
    return player && player->actor.update && gSaveContext.health > 0 && !player->csAction &&
           !(player->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_LOADING | PLAYER_STATE1_IN_CUTSCENE)) &&
           play->csCtx.state == CS_STATE_IDLE &&
           play->transitionTrigger == TRANS_TRIGGER_OFF && play->transitionMode == TRANS_MODE_OFF;
}

bool BeaconApproach(PlayState* play, Actor* lead, Actor* peer, Vec3f& goal) {
    const f32 distance = Actor_WorldDistXZToActor(peer, lead);
    if (distance <= BeaconStandoff + 13.0f || !PackMovementReady(peer) ||
        !PackmatesClose(play, lead, peer, BeaconRange)) return false;

    const auto yaw = Actor_WorldYawTowardActor(peer, lead);
    const f32 travel = distance - BeaconStandoff;
    auto start = peer->world.pos;
    goal = Along(start, yaw, travel);
    if (!SafeFloor(play, start, true) || !SafeFloor(play, goal, true)) return false;
    for (const f32 offset : { -15.0f, 0.0f, 15.0f }) {
        const auto edge = Along(start, static_cast<s16>(yaw + 0x4000), offset);
        if (!Tesseract_CreatureLane(play, &edge, yaw, travel)) return false;
    }
    return true;
}

void SendBeacon(PlayState* play, Actor* lead) {
    if (current.beaconUsed || !BeaconActive(play, lead)) return;
    current.beaconUsed = true;
    Tesseract_CreatureTell(play, lead);
    DefenseSparks(play, lead, BeaconColor);

    for (u8 i = 1; i < current.count; ++i) {
        auto& member = current.members[i];
        auto* peer = LivePackMember(member);
        Vec3f goal{};
        if (!peer || !BeaconApproach(play, lead, peer, goal)) continue;
        member.packOrderUntil = play->gameplayFrames + BeaconOrderTicks;
        Mark(play, peer->focus.pos, BeaconColor);
        const auto& from = lead->focus.pos;
        const auto& to = peer->focus.pos;
        for (const f32 part : { 0.25f, 0.5f, 0.75f }) {
            Mark(play, { from.x + (to.x - from.x) * part, from.y + (to.y - from.y) * part,
                         from.z + (to.z - from.z) * part }, BeaconColor);
        }
    }
}

bool FormationPeer(PlayState* play, Actor* lead, Actor* peer, f32 range) {
    return peer->id == ACTOR_EN_WF && !peer->freezeTimer && PackLeadStanding(peer) &&
           std::fabs(lead->world.pos.y - peer->world.pos.y) < 22.0f && PackmatesClose(play, lead, peer, range);
}

bool ShieldLineReady(const Actor* peer) {
    const auto* wolf = reinterpret_cast<const EnWf*>(peer);
    return wolf->action == WOLFOS_ACTION_BLOCKING ? wolf->actionTimer > 0 : PackMovementReady(peer);
}

bool SplitPackWaypoint(PlayState* play, Actor* peer, Actor& target, s8 direction, Vec3f& goal) {
    const s16 bearing = Actor_WorldYawTowardActor(&target, peer);
    goal = Along(target.world.pos, static_cast<s16>(bearing + direction * 0x2000), 73.0f);
    Vec3f start = peer->world.pos;
    const f32 distance = Math_Vec3f_DistXZ(&start, &goal);
    if (distance <= 13.0f || !SafeFloor(play, goal)) return false;

    // A chord of the flank route must stay outside the player's immediate fight space.
    const f32 dx = goal.x - start.x;
    const f32 dz = goal.z - start.z;
    const f32 px = target.world.pos.x - start.x;
    const f32 pz = target.world.pos.z - start.z;
    const f32 fraction = std::clamp((px * dx + pz * dz) / (dx * dx + dz * dz), 0.0f, 1.0f);
    const f32 x = px - dx * fraction;
    const f32 z = pz - dz * fraction;
    return x * x + z * z >= 48.0f * 48.0f &&
           Tesseract_CreatureLane(play, &start, Math_Vec3f_Yaw(&start, &goal), distance);
}

TesseractPackOrder SplitPackOrder(PlayState* play, Actor* actor, Actor* lead, Actor& target, bool ready,
                                  Vec3f* destination) {
    if (actor != lead && (!current.splitMember || actor != current.members[current.splitMember].actor)) {
        return TESS_PACK_NO_ORDER;
    }
    const u32 frame = play->gameplayFrames;
    const bool liveOrder = !lead->freezeTimer && PackLeadStanding(lead) &&
        play->transitionTrigger == TRANS_TRIGGER_OFF && play->transitionMode == TRANS_MODE_OFF &&
        gSaveContext.health > 0 && PackmatesClose(play, lead, &target, 185.0f);
    if (!liveOrder) {
        current.splitMember = 0;
        return TESS_PACK_NO_ORDER;
    }
    const s16 leadBearing = Actor_WorldYawTowardActor(&target, lead);
    if (current.splitMember) {
        auto& member = current.members[current.splitMember];
        auto* peer = LivePackMember(member);
        Vec3f goal{};
        if (!peer || frame >= member.packOrderUntil || !PackMovementReady(peer) ||
            !PackmatesClose(play, peer, &target, 195.0f) ||
            Math_CosS(Actor_WorldYawTowardActor(&target, peer) - leadBearing) <= -0.80f ||
            !SplitPackWaypoint(play, peer, target, current.splitDirection, goal)) {
            current.splitMember = 0;
        } else if (actor == peer && ready) {
            *destination = goal;
            return TESS_PACK_ADVANCE;
        }
        return TESS_PACK_NO_ORDER;
    }
    if (actor != lead || !ready || frame < current.splitRetryFrame) return TESS_PACK_NO_ORDER;

    u8 nearest = 0;
    f32 nearestDistance = 145.0f;
    for (u8 i = 1; i < current.count; ++i) {
        auto* peer = LivePackMember(current.members[i]);
        if (!peer || !PackMovementReady(peer) || !PackmatesClose(play, lead, peer, nearestDistance) ||
            !PackmatesClose(play, peer, &target, 195.0f)) continue;
        nearest = i;
        nearestDistance = Actor_WorldDistXZToActor(lead, peer);
    }
    if (!nearest) return TESS_PACK_NO_ORDER;
    auto& member = current.members[nearest];
    const s16 angle = Actor_WorldYawTowardActor(&target, member.actor) - leadBearing;
    if (Math_CosS(angle) <= -0.80f) return TESS_PACK_NO_ORDER;
    s8 direction = angle < 0 ? -1 : 1;
    Vec3f goal{};
    if (!SplitPackWaypoint(play, member.actor, target, direction, goal)) {
        direction = -direction;
        if (!SplitPackWaypoint(play, member.actor, target, direction, goal)) return TESS_PACK_NO_ORDER;
    }

    current.splitMember = nearest;
    current.splitDirection = direction;
    current.splitRetryFrame = frame + 95;
    member.packOrderUntil = frame + 55;
    Audio_PlayActorSound2(lead, NA_SE_EN_WOLFOS_CRY);
    Tesseract_CreatureTell(play, lead);
    Mark(play, member.actor->focus.pos, { 165, 215, 255, 255 });
    return TESS_PACK_NO_ORDER;
}

bool RetreatLane(PlayState* play, Actor* actor, Actor& target, Vec3f& destination, f32 length) {
    const s16 away = static_cast<s16>(Actor_WorldYawTowardActor(actor, &target) + 0x8000);
    destination = Along(actor->world.pos, away, length);
    return Tesseract_CreatureLane(play, &actor->world.pos, away, length);
}

bool LowHealthActive(PlayState* play) {
    return current.lowHealthUntil && static_cast<s32>(current.lowHealthUntil - play->gameplayFrames) > 0;
}

TesseractPackOrder PanickedOrder(PlayState* play, Actor* wolf, Actor& target, bool ready, Vec3f& destination) {
    auto& phase = current.retreatPhase;
    if (!current.lowHealthUntil || phase == RetreatPhase::Spent) return TESS_PACK_NO_ORDER;
    if (!LowHealthActive(play) || !FormationCombatLive(play)) {
        phase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }

    if (phase == RetreatPhase::Ready) {
        if (!ready || wolf->freezeTimer) return TESS_PACK_NO_ORDER;
        if (!RetreatLane(play, wolf, target, destination, PanickedRetreatDistance)) {
            phase = RetreatPhase::Spent;
            return TESS_PACK_NO_ORDER;
        }
        phase = RetreatPhase::Withdrawing;
        current.retreatGoal = destination;
        return TESS_PACK_RETREAT;
    }

    const auto* native = reinterpret_cast<const EnWf*>(wolf);
    destination = current.retreatGoal;
    const f32 left = Actor_WorldDistXZToPoint(wolf, &destination);
    if (!ready || wolf->freezeTimer || native->action != WOLFOS_ACTION_PACK_MOVE ||
        native->packOrder != TESS_PACK_RETREAT || left <= 13.0f ||
        !Tesseract_CreatureLane(play, &wolf->world.pos, Actor_WorldYawTowardPoint(wolf, &destination), left)) {
        phase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }
    return TESS_PACK_RETREAT;
}

TesseractPackOrder TerrainWolfosOrder(PlayState* play, Actor* actor, Actor& target, TesseractCreatureAffix affix,
                                      Vec3f& destination) {
    if (!FormationCombatLive(play) || actor->freezeTimer || actor->xzDistToPlayer > 145.0f ||
        std::fabs(actor->yDistToPlayer) > (affix == TESS_CREATURE_WALLGUARD ? 32.0f : 60.0f)) {
        return TESS_PACK_NO_ORDER;
    }

    Vec3f feet = actor->world.pos;
    if (!SafeFloor(play, feet, true)) return TESS_PACK_NO_ORDER;
    Vec3f chest = feet;
    chest.y += 24.0f;
    Vec3f targetChest = target.world.pos;
    targetChest.y += 24.0f;
    if (!ClearLine(play, chest, targetChest)) return TESS_PACK_NO_ORDER;
    Vec3f hit;
    CollisionPoly* poly = nullptr;
    s32 bg;
    if (affix == TESS_CREATURE_WALLGUARD) {
        // A solid room wall must actually be behind the direction the Wolfos will face.
        const s16 facing = Actor_WorldYawTowardActor(actor, &target);
        Vec3f rear = Along(chest, facing + 0x8000, 60.0f);
        if (!BgCheck_EntityLineTest1(&play->colCtx, &chest, &rear, &hit, &poly, true, false, false, false, &bg) ||
            !poly || bg != BGCHECK_SCENE || std::abs(poly->normal.y) > COLPOLY_SNORMAL(0.2f) ||
            COLPOLY_GET_NORMAL(poly->normal.x) * Math_SinS(facing) +
                    COLPOLY_GET_NORMAL(poly->normal.z) * Math_CosS(facing) < 0.65f) {
            return TESS_PACK_NO_ORDER;
        }
        // Once lined up in close range, let the stock attack and defense decisions run.
        if (actor->xzDistToPlayer < 76.0f && Actor_IsFacingPlayer(actor, 0x0C00)) return TESS_PACK_NO_ORDER;
        return TESS_PACK_WALLGUARD;
    }

    const auto* wolf = reinterpret_cast<const EnWf*>(actor);
    const bool terrainOrder = wolf->action == WOLFOS_ACTION_PACK_MOVE &&
                              (wolf->packOrder == TESS_PACK_RETREAT || wolf->packOrder == TESS_PACK_HOLD);
    const bool withdrawing = terrainOrder && wolf->packOrder == TESS_PACK_RETREAT;
    const f32 lookAhead = withdrawing ? 54.0f : 32.0f;
    bool nearDrop = false;
    for (s32 i = 0; i < 8; ++i) {
        const s16 outward = static_cast<s16>(i * 0x2000);
        Vec3f end = Along(chest, outward, lookAhead);
        if (BgCheck_EntityLineTest1(&play->colCtx, &chest, &end, &hit, &poly, true, false, false, false, &bg)) continue;
        Vec3f above = end;
        const f32 lower = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &above);
        if (poly && lower >= feet.y - 22.0f) continue;
        nearDrop = true;

        const s16 inward = static_cast<s16>(outward + 0x8000);
        for (const s16 yaw : { inward, static_cast<s16>(inward - 0x2000), static_cast<s16>(inward + 0x2000) }) {
            if (!Tesseract_CreatureLane(play, &feet, yaw, 38.0f)) continue;
            bool supported = true;
            for (const f32 step : { 10.0f, 20.0f, 30.0f, 38.0f }) {
                Vec3f center = Along(feet, yaw, step);
                Vec3f left = Along(center, yaw - 0x4000, 12.0f);
                Vec3f right = Along(center, yaw + 0x4000, 12.0f);
                if (!SafeFloor(play, center, true) || !SafeFloor(play, left, true) || !SafeFloor(play, right, true)) {
                    supported = false;
                    break;
                }
            }
            if (!supported) continue;
            destination = Along(feet, yaw, 38.0f);
            return TESS_PACK_RETREAT;
        }
    }
    // Hold the buffer only while the direct approach remains unsafe.
    const bool checkApproach = nearDrop || (terrainOrder && feet.y - target.world.pos.y > 22.0f);
    if (checkApproach &&
        !Tesseract_CreatureLane(play, &feet, Actor_WorldYawTowardActor(actor, &target), actor->xzDistToPlayer)) {
        return TESS_PACK_HOLD;
    }
    return TESS_PACK_NO_ORDER;
}

TesseractPackOrder GatewatchingOrder(PlayState* play, Actor* wolf, Actor& target, Vec3f& destination) {
    constexpr f32 EnterReach = 78.0f;
    constexpr f32 HomeSectorRadius = 44.0f;
    const Vec3f feet = wolf->world.pos;
    const s16 toTarget = Actor_WorldYawTowardActor(wolf, &target);
    if (wolf->xzDistToPlayer <= EnterReach && std::fabs(wolf->yDistToPlayer) <= 24.0f &&
        Tesseract_CreatureLane(play, &feet, toTarget, wolf->xzDistToPlayer)) {
        return TESS_PACK_NO_ORDER;
    }

    const auto* native = reinterpret_cast<const EnWf*>(wolf);
    if (native->action != WOLFOS_ACTION_PACK_MOVE) Tesseract_CreatureTell(play, wolf);

    Vec3f home = wolf->home.pos;
    const f32 fromHome = Actor_WorldDistXZToPoint(wolf, &home);
    if (fromHome > HomeSectorRadius && SafeFloor(play, home, true)) {
        const s16 toHome = Actor_WorldYawTowardPoint(wolf, &home);
        const f32 step = std::min(fromHome, 42.0f);
        Vec3f goal = Along(feet, toHome, step);
        if (SafeFloor(play, goal, true) && Tesseract_CreatureLane(play, &feet, toHome, step)) {
            destination = goal;
            return TESS_PACK_ADVANCE;
        }
    }
    return TESS_PACK_HOLD;
}

bool StableWolfosLane(PlayState* play, const Vec3f& feet, s16 yaw, f32 distance) {
    if (!Tesseract_CreatureLane(play, &feet, yaw, distance)) return false;
    const s32 samples = std::max(1, static_cast<s32>(std::ceil(distance / 8.0f)));
    for (s32 i = 0; i <= samples; ++i) {
        Vec3f center = Along(feet, yaw, distance * i / samples);
        Vec3f left = Along(center, yaw - 0x4000, 10.0f);
        Vec3f right = Along(center, yaw + 0x4000, 10.0f);
        if (!SafeFloor(play, center, true) || !SafeFloor(play, left, true) || !SafeFloor(play, right, true)) {
            return false;
        }
    }
    return true;
}

TesseractPackOrder BrokenPatternOrder(PlayState* play, Actor* wolf, Actor* target, bool ready,
                                     Vec3f& destination) {
    auto& pattern = current.brokenPattern;
    if (!target || pattern.target != target || !FormationCombatLive(play) || !Tesseract_FieldActive(play) ||
        Tesseract_TrialRunning()) {
        pattern = {};
        return TESS_PACK_NO_ORDER;
    }
    if (!ready || wolf->freezeTimer || (wolf->flags & ACTOR_FLAG_ATTACHED_TO_ARROW)) {
        if (pattern.moving) pattern = {};
        return TESS_PACK_NO_ORDER;
    }

    auto feet = wolf->world.pos;
    const u32 frame = play->gameplayFrames;
    if (pattern.moving) {
        const f32 left = Math_Vec3f_DistXZ(&feet, &pattern.goal);
        const s16 yaw = Actor_WorldYawTowardPoint(wolf, &pattern.goal);
        if (left > 1.0f && frame - pattern.moveFrame < BrokenPatternMoveTicks &&
            StableWolfosLane(play, feet, yaw, left)) {
            destination = pattern.goal;
            return TESS_PACK_RETREAT;
        }
        pattern = {};
        return TESS_PACK_NO_ORDER;
    }
    if (pattern.attacks < 2) return TESS_PACK_NO_ORDER;

    // Try both sides of the actual second target. An unsafe route leaves the stock recovery in charge.
    pattern.attacks = 0;
    const s16 toward = Actor_WorldYawTowardActor(wolf, target);
    for (const s16 side : { 0x4000, -0x4000 }) {
        const s16 yaw = static_cast<s16>(toward + side);
        if (!StableWolfosLane(play, feet, yaw, BrokenPatternStep)) continue;
        pattern.goal = destination = Along(feet, yaw, BrokenPatternStep);
        pattern.moveFrame = frame;
        pattern.moving = true;
        Tesseract_CreatureTell(play, wolf);
        return TESS_PACK_RETREAT;
    }
    return TESS_PACK_NO_ORDER;
}

TesseractPackOrder CrowdshyOrder(PlayState* play, Actor* wolf, Actor& target, Vec3f& destination) {
    constexpr f32 CrowdRadius = 72.0f;
    constexpr f32 RetreatDistance = 42.0f;
    constexpr f32 SeparationGain = 8.0f;
    const Vec3f feet = wolf->world.pos;
    const u32 frame = play->gameplayFrames;
    const auto* native = reinterpret_cast<const EnWf*>(wolf);
    const bool withdrawing = current.retreatUntil && frame < current.retreatUntil &&
        native->action == WOLFOS_ACTION_PACK_MOVE && native->packOrder == TESS_PACK_RETREAT;
    if (!withdrawing) {
        current.retreatUntil = 0;
        if (frame < current.members[0].packOrderUntil || wolf->xzDistToPlayer > 130.0f ||
            std::fabs(wolf->yDistToPlayer) > 32.0f) return TESS_PACK_NO_ORDER;
    }

    const Vec3f origin = withdrawing ? current.retreatOrigin : feet;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    std::array<Actor*, ARRAY_COUNT(current.members) + ARRAY_COUNT(party) + 1> occupants{};
    size_t count = 0;
    auto addOccupant = [&](Actor* actor) {
        if (!actor || !actor->update || (actor->room >= 0 && actor->room != wolf->room) ||
            !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || std::fabs(actor->world.pos.y - feet.y) > 24.0f ||
            !ClearLine(play, wolf->focus.pos, actor->focus.pos)) return;
        const auto& pos = actor->world.pos;
        const f32 radius = CrowdRadius + RetreatDistance + 2.0f;
        if (std::hypot(pos.x - origin.x, pos.z - origin.z) > radius &&
            std::hypot(pos.x - feet.x, pos.z - feet.z) > radius) return;
        if (std::find(occupants.begin(), occupants.begin() + count, actor) == occupants.begin() + count) {
            occupants[count++] = actor;
        }
    };
    addOccupant(&target);
    for (u8 i = 1; i < current.count; ++i) addOccupant(LivePackMember(current.members[i]));
    for (u8 fighter : party) {
        if (fighter && Tesseract_IsInParty(fighter)) addOccupant(Tesseract_ActiveCompanion(fighter));
    }

    struct Density { unsigned nearby = 0; f32 nearest = CrowdRadius + RetreatDistance + 2.0f; };
    auto densityAt = [&](const Vec3f& point, f32 radius) {
        Density result;
        for (size_t i = 0; i < count; ++i) {
            const auto& other = occupants[i]->world.pos;
            const f32 distance = std::hypot(other.x - point.x, other.z - point.z);
            result.nearby += distance <= radius;
            result.nearest = std::min(result.nearest, distance);
        }
        return result;
    };
    const Density initial = densityAt(origin, CrowdRadius);
    auto improves = [&](Density candidate) {
        return candidate.nearby < initial.nearby && candidate.nearest >= initial.nearest + SeparationGain;
    };

    if (withdrawing) {
        const f32 remaining = Actor_WorldDistXZToPoint(wolf, &current.retreatGoal);
        // Check live spacing before handing control back, using the same actors at the start and the current position.
        if (initial.nearby >= 2 && !improves(densityAt(feet, CrowdRadius)) && remaining > 1.0f &&
            improves(densityAt(current.retreatGoal, CrowdRadius + 2.0f)) &&
            StableWolfosLane(play, feet, Actor_WorldYawTowardPoint(wolf, &current.retreatGoal), remaining)) {
            destination = current.retreatGoal;
            return TESS_PACK_RETREAT;
        }
        current.retreatUntil = 0;
        return TESS_PACK_NO_ORDER;
    }
    if (initial.nearby < 2) return TESS_PACK_NO_ORDER;

    Density best = initial;
    for (s32 i = 0; i < 8; ++i) {
        const s16 yaw = static_cast<s16>(i * 0x2000);
        const Vec3f goal = Along(feet, yaw, RetreatDistance);
        const Density candidate = densityAt(goal, CrowdRadius + 2.0f);
        if (!improves(candidate) || candidate.nearby > best.nearby ||
            (candidate.nearby == best.nearby && candidate.nearest <= best.nearest) ||
            !StableWolfosLane(play, feet, yaw, RetreatDistance)) continue;
        best = candidate;
        destination = goal;
    }
    if (best.nearby == initial.nearby) return TESS_PACK_NO_ORDER;

    current.retreatOrigin = feet;
    current.retreatGoal = destination;
    current.retreatUntil = frame + 10;
    current.members[0].packOrderUntil = frame + 60;
    Tesseract_CreatureTell(play, wolf);
    return TESS_PACK_RETREAT;
}

bool ReturnLane(PlayState* play, Actor* actor, Actor& target, Vec3f& destination) {
    const f32 distance = Actor_WorldDistXZToActor(actor, &target);
    if (distance <= 78.0f || !PackmatesClose(play, actor, &target, 195.0f)) return false;
    const s16 toward = Actor_WorldYawTowardActor(actor, &target);
    destination = Along(actor->world.pos, toward, distance - 62.0f);
    return Tesseract_CreatureLane(play, &actor->world.pos, toward, distance - 62.0f);
}

TesseractPackOrder FalseRetreatOrder(PlayState* play, Member& member, Actor* lead, Actor& target, bool ready,
                                    Vec3f& destination) {
    auto& phase = current.retreatPhase;
    const auto frame = play->gameplayFrames;
    auto* actor = member.actor;
    if (phase == RetreatPhase::Spent) return TESS_PACK_NO_ORDER;

    if (phase != RetreatPhase::Ready &&
        (frame >= current.retreatUntil || lead->freezeTimer || !PackLeadStanding(lead) ||
         !PackmatesClose(play, lead, &target, 195.0f))) {
        phase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }
    if (phase == RetreatPhase::Returning) {
        if (frame >= member.packOrderUntil) return TESS_PACK_NO_ORDER;
        if (ready && ReturnLane(play, actor, target, destination)) return TESS_PACK_ADVANCE;
        member.packOrderUntil = 0;
        return TESS_PACK_NO_ORDER;
    }
    if (actor != lead) return TESS_PACK_NO_ORDER;

    if (phase == RetreatPhase::Ready) {
        if (!ready) return TESS_PACK_NO_ORDER;
        if (Actor_WorldDistXZToActor(lead, &target) < 48.0f || !PackmatesClose(play, lead, &target, 108.0f) ||
            !RetreatLane(play, lead, target, destination, 54.0f)) return TESS_PACK_NO_ORDER;
        bool hasMate = false;
        for (u8 i = 1; i < current.count; ++i) {
            auto* peer = LivePackMember(current.members[i]);
            Vec3f peerGoal{};
            if (peer && PackMovementReady(peer) && PackmatesClose(play, lead, peer, 150.0f) &&
                ReturnLane(play, peer, target, peerGoal)) {
                hasMate = true;
                break;
            }
        }
        if (!hasMate) return TESS_PACK_NO_ORDER;

        current.retreatOrigin = lead->world.pos;
        current.retreatGoal = destination;
        current.retreatUntil = frame + 16;
        phase = RetreatPhase::Withdrawing;
        Tesseract_CreatureTell(play, lead);
        return TESS_PACK_RETREAT;
    }

    const auto* wolf = reinterpret_cast<const EnWf*>(lead);
    if (!ready || wolf->action != WOLFOS_ACTION_PACK_MOVE || wolf->packOrder != TESS_PACK_RETREAT) {
        phase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }

    // Require actual travel along the original retreat line.
    auto& origin = current.retreatOrigin;
    auto& goal = current.retreatGoal;
    const s16 yaw = Math_Vec3f_Yaw(&origin, &goal);
    const f32 away = (lead->world.pos.x - origin.x) * Math_SinS(yaw) +
                     (lead->world.pos.z - origin.z) * Math_CosS(yaw);
    if (away < 30.0f) {
        if (!Tesseract_CreatureLane(play, &lead->world.pos,
                                   Actor_WorldYawTowardPoint(lead, &goal),
                                   Math_Vec3f_DistXZ(&lead->world.pos, &goal))) {
            phase = RetreatPhase::Spent;
            return TESS_PACK_NO_ORDER;
        }
        destination = goal;
        return TESS_PACK_RETREAT;
    }

    const bool leadAdvances = ReturnLane(play, lead, target, destination);
    if (!leadAdvances && Actor_WorldDistXZToActor(lead, &target) > 78.0f) {
        phase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }
    const u32 until = frame + 28;
    bool heard = false;
    for (u8 i = 1; i < current.count; ++i) {
        auto& peerMember = current.members[i];
        auto* peer = LivePackMember(peerMember);
        Vec3f peerGoal{};
        if (!peer || !PackMovementReady(peer) || !PackmatesClose(play, lead, peer, 150.0f) ||
            !ReturnLane(play, peer, target, peerGoal)) continue;
        peerMember.packOrderUntil = until;
        Mark(play, peer->focus.pos, { 255, 198, 97, 255 });
        heard = true;
    }
    if (!heard) {
        phase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }

    member.packOrderUntil = leadAdvances ? until : 0;
    current.retreatUntil = until;
    phase = RetreatPhase::Returning;
    Audio_PlayActorSound2(lead, NA_SE_EN_WOLFOS_CRY);
    return leadAdvances ? TESS_PACK_ADVANCE : TESS_PACK_NO_ORDER;
}

void PackmateFell(PlayState* play, Actor* actor) {
    const auto affix = PackAffix(play);
    const bool oath = affix == TESS_CREATURE_BURNING_OATH;
    if (!oath && affix != TESS_CREATURE_SCAVENGING && affix != TESS_CREATURE_TRUCEBOUND) return;
    auto& member = current.members[0];
    auto* lead = LivePackMember(member);
    if (!lead) return;
    if ((oath || affix == TESS_CREATURE_SCAVENGING) && PackmatesClose(play, lead, actor, 115.0f) &&
        lead->colChkInfo.health < member.maxHealth) {
        lead->colChkInfo.health = static_cast<u8>(std::min<int>(member.maxHealth, lead->colChkInfo.health + 2));
        if (oath) {
            current.burningOath = true;
            Tesseract_CreatureTell(play, lead);
            Tesseract_CreatureElementTell(play, lead);
        }
        Mark(play, lead->focus.pos, { 128, 255, 111, 255 });
    } else if (affix == TESS_CREATURE_TRUCEBOUND && current.remaining == 1) {
        current.retreatUntil = play->gameplayFrames + 56;
    }
}

bool GiveNearbyPackOrder(PlayState* play, Actor* lead, u32 ticks, Color_RGBA8 cue) {
    bool heard = false;
    for (u8 i = 1; i < current.count; ++i) {
        auto& member = current.members[i];
        auto* ally = LivePackMember(member);
        if (ally && PackmatesClose(play, lead, ally, 150.0f)) {
            member.packOrderUntil = play->gameplayFrames + ticks;
            Mark(play, ally->focus.pos, cue);
            heard = true;
        }
    }
    return heard;
}

Actor* IncomingPackShot(PlayState* play, Actor* lead) {
    const auto* wolf = reinterpret_cast<const EnWf*>(lead);
    const auto& body = wolf->colliderCylinderBody.dim;
    for (auto* shot = play->actorCtx.actorLists[ACTORCAT_ITEMACTION].head; shot; shot = shot->next) {
        if (shot == current.watchedShot || shot->id != ACTOR_EN_ARROW || shot->init || !shot->update ||
            shot->parent || shot->speedXZ <= 4.0f) continue;
        const auto* arrow = reinterpret_cast<const EnArrow*>(shot);
        if (arrow->touchedPoly || !arrow->timer || !(arrow->collider.base.atFlags & AT_TYPE_PLAYER) ||
            (arrow->collider.base.atFlags & AT_HIT) ||
            (!arrow->isSariaArrow && (shot->params < ARROW_NORMAL_HORSE || shot->params > ARROW_SEED))) continue;

        const auto from = shot->world.pos;
        const f32 x = lead->world.pos.x - from.x;
        const f32 z = lead->world.pos.z - from.z;
        const f32 sinYaw = Math_SinS(shot->world.rot.y);
        const f32 cosYaw = Math_CosS(shot->world.rot.y);
        const f32 forward = x * sinYaw + z * cosYaw;
        if (forward <= body.radius || forward > 270.0f || forward > shot->speedXZ * 4.0f ||
            std::fabs(x * cosYaw - z * sinYaw) > body.radius) continue;
        const f32 duration = forward / shot->speedXZ;
        auto point = Along(from, shot->world.rot.y, forward);
        point.y += (shot->velocity.y + 0.5f * shot->gravity * duration) * duration;
        const f32 bodyBottom = lead->world.pos.y + body.yShift;
        if (point.y >= bodyBottom && point.y <= bodyBottom + body.height && ClearLine(play, from, point)) return shot;
    }
    return nullptr;
}

void WarnPack(PlayState* play, Actor* lead, Actor& target, bool rearGuard = false) {
    const auto frame = play->gameplayFrames;
    if (!PackLeadStanding(lead) || frame < current.warningUntil || (rearGuard && lead->freezeTimer)) return;
    if (auto* shot = IncomingPackShot(play, lead)) {
        current.watchedShot = shot;
        constexpr Color_RGBA8 warning{ 255, 198, 97, 255 };
        bool heard = false;
        if (rearGuard) {
            for (u8 i = 1; i < current.count; ++i) {
                auto& member = current.members[i];
                auto* ally = LivePackMember(member);
                Vec3f goal{};
                if (!ally || !PackMovementReady(ally) || !PackmatesClose(play, lead, ally, 150.0f) ||
                    !RetreatLane(play, ally, target, goal, 28.0f)) continue;
                member.packOrderUntil = frame + 9;
                Mark(play, ally->focus.pos, warning);
                heard = true;
            }
        } else {
            heard = GiveNearbyPackOrder(play, lead, 9, warning);
        }
        if (heard) {
            current.warningUntil = frame + (rearGuard ? 9 : 6);
            Mark(play, lead->focus.pos, warning);
            Audio_PlayActorSound2(lead, NA_SE_EN_WOLFOS_CRY);
            if (rearGuard) Tesseract_CreatureTell(play, lead);
        }
    }
}

void Fragment(PlayState* play, Vec3f point, Vec3f velocity, s16 scale) {
    Vec3f still{};
    EffectSsHahen_Spawn(play, &point, &velocity, &still, 0, scale, -1, 10, nullptr);
}

s16 OpenRadius(PlayState* play, const Vec3f& point, s16 radius) {
    for (int direction = 0; direction < 8 && radius >= 16; ++direction) {
        const s16 yaw = direction * 0x2000;
        while (radius >= 16 && !Tesseract_CreatureLane(play, &point, yaw, radius)) radius -= 8;
    }
    return radius;
}

ColliderCylinderInit HazardHitbox = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_ENEMY, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_DEKU_STICK, 0, 4 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 12, 18, 0, { 0, 0, 0 } }
};

bool StartHazard(PlayState* play, Actor* actor, CreatureHazard& hazard, Vec3f point, s16 yaw, s16 life) {
    if (hazard.ticks || hazard.registered) return false;
    hazard = {};
    hazard.point = point;
    hazard.yaw = yaw;
    hazard.ticks = life;
    Collider_InitCylinder(play, &hazard.collider);
    Collider_SetCylinder(play, &hazard.collider, actor, &HazardHitbox);
    return true;
}

void Strike(PlayState* play, CreatureHazard& hazard, s16 radius, s16 height, u8 damage, bool requireRegistration = false) {
    auto& collider = hazard.collider;
    const auto& p = hazard.point;
    collider.dim.pos = { s16(p.x), s16(p.y), s16(p.z) };
    collider.dim.radius = radius;
    collider.dim.height = height;
    collider.info.toucher.damage = damage;
    const bool entered = CollisionCheck_SetAT(play, &play->colChkCtx, &collider.base) >= 0;
    hazard.registered = entered || !requireRegistration;
}

bool CastOwnerActive(PlayState* play, const Actor* actor) {
    return actor && current.room && InRoom(play, *current.room) && actor == LivePackMember(current.members[0]) &&
           Tesseract_FieldActive(play) && !Tesseract_TrialRunning();
}

bool GripScopeLive(PlayState* play) {
    const auto* owner = current.members[0].actor;
    return play && gSaveContext.ship.tesseract.rulesVersion >= CreatureGripRules && !play->roomCtx.status &&
           Tesseract_CreatureAffix(owner) == TESS_CREATURE_GRIP && CastOwnerActive(play, owner) &&
           FormationCombatLive(play);
}

bool GripWindowLive(PlayState* play) {
    return current.grip.recipient && GripScopeLive(play) && current.grip.recipient == GET_PLAYER(play) &&
           play->gameplayFrames - current.grip.frame <= GripTicks;
}

bool FallenCrownPulseLive(PlayState* play, const Actor* actor) {
    // The pulse stays at the contact point even if the blow was fatal.
    return actor && actor == current.members[0].actor && actor->update &&
           current.affix && current.affix->id == TESS_CREATURE_FALLEN_CROWN && current.room &&
           actor->room == current.room->room && InRoom(play, *current.room) && !play->roomCtx.status &&
           FormationCombatLive(play) && Tesseract_FieldActive(play) && !Tesseract_TrialRunning();
}

bool ReviversBanePursuit(PlayState* play, Actor* wolf) {
    if (!play || Tesseract_CreatureAffix(wolf) != TESS_CREATURE_REVIVERS_BANE || wolf->id != ACTOR_EN_WF ||
        !CastOwnerActive(play, wolf) || !PackLeadStanding(wolf) || wolf->freezeTimer ||
        reinterpret_cast<const EnWf*>(wolf)->action != WOLFOS_ACTION_RUN_AT_PLAYER) return false;

    const u32 age = play->gameplayFrames - current.reviversBaneFrame;
    const s16 heading = static_cast<s16>(wolf->world.rot.y - wolf->yawTowardsPlayer);
    return age && age <= ReviversBaneFrames && gSaveContext.health > 0 && !Actor_OtherIsTargeted(play, wolf) &&
           wolf->speedXZ > 0.0f && wolf->speedXZ < 10.0f && wolf->xzDistToPlayer > 65.0f && ABS(heading) < 0x2000;
}

constexpr u32 SuddenSilenceFrames = 150;

bool SuddenSilenceMuted(const PlayState* play) {
    return current.suddenSilenceActive && play->gameplayFrames - current.suddenSilenceFrame < SuddenSilenceFrames;
}

bool MaskWardActive(PlayState* play, const Actor* actor) {
    return current.maskWardUntil && CastOwnerActive(play, actor) &&
           static_cast<s32>(current.maskWardUntil - play->gameplayFrames) > 0 &&
           reinterpret_cast<const EnWf*>(actor)->action == WOLFOS_ACTION_AFFIX;
}

bool WovenCageLive(PlayState* play, const Actor* wolf) {
    return current.wovenCage.live && play->gameplayFrames - current.wovenCage.start < WovenCageTicks &&
           CastOwnerActive(play, wolf) && FormationCombatLive(play) && !play->roomCtx.status &&
           !wolf->freezeTimer && PackLeadStanding(wolf) &&
           reinterpret_cast<const EnWf*>(wolf)->action == WOLFOS_ACTION_AFFIX;
}

bool WovenCageGap(s16 bearing) {
    return std::abs(static_cast<s16>(bearing - current.wovenCage.gap)) <= WovenCageGapHalfWidth;
}

void MarkWovenCage(PlayState* play, const Actor& wolf) {
    auto center = wolf.world.pos;
    center.y += 24.0f;
    for (s32 i = 0; i < 16; ++i) {
        const s16 bearing = static_cast<s16>(current.wovenCage.gap + i * 0x1000);
        if (WovenCageGap(bearing)) continue;
        auto knot = Along(center, bearing, WovenCageRadius);
        if (ClearLine(play, center, knot)) Mark(play, knot, { 185, 219, 255, 255 });
    }
    for (const int side : { -WovenCageGapHalfWidth, WovenCageGapHalfWidth }) {
        auto edge = Along(center, static_cast<s16>(current.wovenCage.gap + side), WovenCageRadius);
        if (ClearLine(play, center, edge)) Mark(play, edge, { 255, 218, 112, 255 });
    }
}

bool RootcallGrounded(PlayState* play, const Actor* target) {
    const auto* player = GET_PLAYER(play);
    return target == &player->actor && gSaveContext.health > 0 &&
           !(player->stateFlags1 & PLAYER_STATE1_DAMAGED) &&
           !(player->stateFlags3 & (PLAYER_STATE3_MIDAIR | PLAYER_STATE3_FLYING_WITH_HOOKSHOT)) &&
           (target->bgCheckFlags & BGCHECKFLAG_GROUND) && target->velocity.y <= 0.0f &&
           target->floorPoly && target->floorBgId == BGCHECK_SCENE &&
           std::fabs(target->world.pos.y - target->floorHeight) <= 4.0f;
}

Vec3f SonicPulseOrigin(const Actor& owner, Vec3f point, TesseractCreatureAffix affix) {
    if (affix != TESS_CREATURE_FALLEN_CROWN) point = owner.world.pos;
    point.y += 32.0f;
    return point;
}

bool RootcallFloor(PlayState* play, Vec3f& point) {
    auto above = point;
    above.y += 10.0f;
    CollisionPoly* poly = nullptr;
    s32 bg;
    const auto floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &above);
    if (!poly || bg != BGCHECK_SCENE || poly->normal.y < 0x6000 ||
        std::fabs(floor - point.y) > 4.0f || SurfaceType_GetSceneExitIndex(&play->colCtx, poly, bg)) return false;
    const auto type = SurfaceType_GetFloorType(&play->colCtx, poly, bg);
    const auto property = func_80041EA4(&play->colCtx, poly, bg);
    if (type == FLOOR_TYPE_2 || type == FLOOR_TYPE_3 || type == FLOOR_TYPE_9 ||
        property == FLOOR_PROPERTY_5 || property == FLOOR_PROPERTY_12) return false;
    point.y = floor;
    return true;
}

Vec3f CastMuzzle(const Actor& actor) {
    auto point = actor.world.pos;
    point.y += 32.0f;
    return point;
}

constexpr f32 HookHeight = 19.0f;
constexpr f32 HookPull = 14.0f;
// A stationary two-tick glint peaks in the current draw, without leaving a damaging-looking trail.
void HookGlint(PlayState* play, Vec3f point, s16 yaw, s16 scale) {
    EffectSsKiraKiraInitParams glint{};
    glint.pos = point;
    glint.primColor = { 255, 185, 90, 255 };
    glint.envColor = { 230, 68, 15, 255 };
    glint.scale = scale;
    glint.life = -2;
    glint.yaw = yaw;
    EffectSs_Spawn(play, EFFECT_SS_KIRAKIRA, 128, &glint);
}

Vec3f HookMuzzle(const Actor& actor) {
    auto point = actor.world.pos;
    point.y += HookHeight;
    return point;
}

bool HookFloor(PlayState* play, Vec3f point) {
    auto above = point;
    above.y += 10.0f;
    CollisionPoly* poly = nullptr;
    s32 bg;
    const f32 floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &above);
    if (!poly || bg != BGCHECK_SCENE || poly->normal.y < 0x7E00 || std::fabs(floor - point.y) > 1.0f ||
        SurfaceType_GetSceneExitIndex(&play->colCtx, poly, bg) ||
        SurfaceType_GetFloorType(&play->colCtx, poly, bg) != FLOOR_TYPE_0 ||
        func_80041EA4(&play->colCtx, poly, bg) != FLOOR_PROPERTY_0 ||
        SurfaceType_GetConveyorSpeed(&play->colCtx, poly, bg)) return false;
    WaterBox* water = nullptr;
    f32 surface = floor;
    return !WaterBox_GetSurface1(play, &play->colCtx, point.x, point.z, &surface, &water) || surface < floor;
}

bool HookLive(PlayState* play, const Actor* actor) {
    return play && play == gPlayState && CastOwnerActive(play, actor) &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_BURIED_HOOK &&
           actor->id == ACTOR_EN_WF && !actor->freezeTimer && FormationCombatLive(play) &&
           !play->roomCtx.status && PackLeadStanding(actor) && HookFloor(play, actor->world.pos);
}

bool DrumPulseClear(PlayState* play, const Vec3f& point) {
    auto center = point;
    center.y += 12.0f;
    for (int i = 0; i < 8; ++i) {
        for (const f32 radius : { DrumPulseRadius * 0.5f, static_cast<f32>(DrumPulseRadius) }) {
            auto sample = Along(point, static_cast<s16>(i * 0x2000), radius);
            if (!SafeFloor(play, sample, true) || std::fabs(sample.y - point.y) > 5.0f) return false;
            sample.y += 12.0f;
            if (!ClearLine(play, center, sample)) return false;
        }
    }
    return true;
}

Vec3f NeedleNextPoint(Vec3f point, s16 yaw, f32 rise) {
    point = Along(point, yaw, NeedleSpeed);
    point.y += rise;
    return point;
}

bool NeedleStepClear(PlayState* play, const Vec3f& from, const Vec3f& to, s16 halfWidth = NeedleRadius) {
    // Match Strike's integer collider centers. Two overlapping spheres cover the entire swept cylinder,
    // including its upper and lower rims. Allow two units for the dynamic poly query's rounded center.
    const Vec3f start{ f32(s16(from.x)), f32(s16(from.y)), f32(s16(from.z)) };
    const Vec3f step{ f32(s16(to.x)) - start.x, f32(s16(to.y)) - start.y, f32(s16(to.z)) - start.z };
    const f32 cylinderBound = std::sqrt(f32(halfWidth * halfWidth + NeedleHalfHeight * NeedleHalfHeight));
    const f32 radius = std::ceil(cylinderBound + 0.25f * std::sqrt(SQ(step.x) + SQ(step.y) + SQ(step.z)) + 2.0f);
    for (const f32 fraction : { 0.25f, 0.75f }) {
        Vec3f center{ start.x + fraction * step.x, start.y + fraction * step.y, start.z + fraction * step.z };
        if (!BgCheck_PosInStaticBoundingBox(&play->colCtx, &center) ||
            BgCheck_SphVsFirstPoly(&play->colCtx, &center, radius)) return false;
    }
    return true;
}

bool HookStepClear(PlayState* play, Vec3f from, Vec3f to) {
    auto foot = to;
    foot.y -= HookHeight;
    return HookFloor(play, foot) && NeedleStepClear(play, from, to);
}

bool HookLane(PlayState* play, const Actor* wolf, s16 yaw, f32 distance) {
    if (distance < 42.0f || distance > 92.0f || !HookLive(play, wolf) ||
        !RootcallGrounded(play, &GET_PLAYER(play)->actor)) return false;
    auto point = HookMuzzle(*wolf);
    if (!ClearLine(play, point, HookMuzzle(GET_PLAYER(play)->actor))) return false;
    for (f32 left = distance; left > 0.0f; left -= ThreadSpeed) {
        const auto next = Along(point, yaw, ThreadSpeed);
        if (!HookStepClear(play, point, next)) return false;
        point = next;
    }
    return true;
}

// The same straight segment must clear the pack and other solid actors. Fighters remain
// legitimate receivers of the bolt and are screened separately during the flank run.
bool CrossfireSpace(PlayState* play, const Actor* wolf, const Vec3f& from, const Vec3f& to) {
    const f32 dx = to.x - from.x;
    const f32 dz = to.z - from.z;
    const f32 lengthSq = dx * dx + dz * dz;
    for (const auto category : { ACTORCAT_ENEMY, ACTORCAT_PROP, ACTORCAT_BG, ACTORCAT_DOOR, ACTORCAT_CHEST,
                                 ACTORCAT_EXPLOSIVE, ACTORCAT_BOSS }) {
        for (const auto* other = play->actorCtx.actorLists[category].head; other; other = other->next) {
            if (other == wolf || !other->update || (other->room >= 0 && other->room != wolf->room) ||
                std::fabs(other->world.pos.y - from.y) > 80.0f) continue;
            const f32 x = other->world.pos.x - from.x;
            const f32 z = other->world.pos.z - from.z;
            const f32 t = lengthSq > 0.0f ? std::clamp((x * dx + z * dz) / lengthSq, 0.0f, 1.0f) : 0.0f;
            // Radius ten, plus two units for cylinder center truncation.
            const f32 gap = 12.0f + std::max(30.0f, static_cast<f32>(other->colChkInfo.cylRadius));
            if (SQ(x - dx * t) + SQ(z - dz * t) < SQ(gap)) return false;
        }
    }
    return true;
}

bool CrossfireStepClear(PlayState* play, const Actor* owner, const Vec3f& from, const Vec3f& to) {
    return NeedleStepClear(play, from, to, 10) && CrossfireSpace(play, owner, from, to);
}

// Use the same native screen coordinates as the name tags and view scissor.
// The caller supplies the cue's outer vertices and an inset for raster rounding.
bool CreatureCueVisible(PlayState* play, const Vec3f& point, f32 margin) {
    const auto& viewport = play->view.viewport;
    const f32 halfWidth = (viewport.rightX - viewport.leftX) * 0.5f;
    const f32 halfHeight = (viewport.bottomY - viewport.topY) * 0.5f;
    const f32 aperture = halfWidth * (OTRGetAspectRatio() / (4.0f / 3.0f));
    const s32 bars = std::clamp<s32>(static_cast<s32>(ShrinkWindow_GetCurrentVal()), 0, SCREEN_HEIGHT / 2);
    if (!(halfWidth > 0.0f && halfHeight > bars + margin && std::isfinite(aperture) && aperture > margin)) return false;

    auto source = point;
    Vec3f clip{};
    f32 w;
    SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &source, &clip, &w);
    return std::isfinite(w) && w > 0.0f && std::fabs(clip.z) < w &&
           std::fabs(clip.x) * halfWidth < (aperture - margin) * w &&
           std::fabs(clip.y) * halfHeight < (halfHeight - bars - margin) * w;
}

bool MotespunVisible(PlayState* play, const Vec3f& point) {
    if (!CreatureCueVisible(play, point, 1.0f)) return false;
    // All eight vertices of the submitted star lie within its four billboard tips.
    const auto& b = play->billboardMtxF;
    for (f32 tip : { -8.0f, 8.0f }) {
        const Vec3f x{ point.x + tip * b.xx, point.y + tip * b.yx, point.z + tip * b.zx };
        const Vec3f y{ point.x + tip * b.xy, point.y + tip * b.yy, point.z + tip * b.zy };
        if (!CreatureCueVisible(play, x, 1.0f) || !CreatureCueVisible(play, y, 1.0f)) return false;
    }
    return ClearLine(play, play->view.eye, point);
}

bool MotespunGround(PlayState* play, const Vec3f& point) {
    auto foot = point;
    return SafeFloor(play, foot, true) && std::fabs(foot.y - point.y) <= 4.0f;
}

bool MotespunLive(PlayState* play, Actor* actor) {
    return play && actor && actor->id == ACTOR_EN_WF && !actor->freezeTimer && !play->roomCtx.status &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_MOTESPUN && CastOwnerActive(play, actor) &&
           FormationCombatLive(play) && PackLeadStanding(actor) && MotespunGround(play, actor->world.pos);
}

bool MoteClear(PlayState* play, const Vec3f& origin, const Vec3f& previous, const Vec3f& point) {
    auto floor = point;
    floor.y -= 24.0f;
    // An eight-unit radius and half-height fit the existing swept cylinder test.
    return MotespunGround(play, floor) && ClearLine(play, origin, point) &&
           NeedleStepClear(play, previous, point);
}

bool SnarelineLive(PlayState* play, Actor* actor) {
    return play && CastOwnerActive(play, actor) && actor->id == ACTOR_EN_WF && !actor->freezeTimer &&
           !play->roomCtx.status && FormationCombatLive(play) && PackLeadStanding(actor) &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_SNARELINE;
}

Vec3f SnarelinePoint(Vec3f center, s16 yaw, int slot) {
    return Along(center, static_cast<s16>(yaw + 0x4000), slot * 14.0f);
}

// Test the five fixed cylinders and a way past either end, both at commitment and at release.
bool SnarelineClear(PlayState* play, const Actor& caster, Vec3f center, s16 yaw) {
    const auto muzzle = CastMuzzle(caster);
    if (std::fabs(muzzle.y - center.y) > 20.0f) return false;
    auto previous = SnarelinePoint(center, yaw, -5);
    for (int i = -5; i <= 5; ++i) {
        const auto point = SnarelinePoint(center, yaw, i);
        auto foot = point;
        foot.y -= 24.0f;
        if (!RootcallFloor(play, foot) || !NeedleStepClear(play, previous, point) ||
            (i >= -2 && i <= 2 && !ClearLine(play, muzzle, point))) return false;
        previous = point;
    }
    return true;
}

void MarkDrumNeedle(PlayState* play, s16 yaw) {
    auto origin = current.drumNeedleOrigin;
    if (!current.drumNeedleDart) {
        origin.y += 5.0f;
        for (int i = 0; i < 8; ++i) {
            Mark(play, Along(origin, static_cast<s16>(i * 0x2000), DrumPulseRadius), DrumPulseColor);
        }
        return;
    }
    origin.y += 32.0f;
    Mark(play, origin, NeedleDartColor);
    auto point = origin;
    for (int step = 1; step <= NeedleFlightTicks; ++step) {
        const auto next = NeedleNextPoint(point, yaw, current.needleRise);
        if (!NeedleStepClear(play, point, next)) break;
        point = next;
        if (step % 3 == 2) Mark(play, point, NeedleDartColor);
    }
}

void ReleaseDrumNeedle(PlayState* play, Actor* actor, s16 yaw, const Vec3f& ground) {
    const auto& origin = current.drumNeedleOrigin;
    if (!CastOwnerActive(play, actor) || actor->freezeTimer || !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        (actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) || Play_InCsMode(play) ||
        std::fabs(ground.y - origin.y) > 4.0f || std::hypot(ground.x - origin.x, ground.z - origin.z) > 6.0f) return;

    auto point = origin;
    if (!SafeFloor(play, point, true) || std::fabs(point.y - origin.y) > 2.0f) return;
    auto& hazard = current.hazards[0];
    if (current.drumNeedleDart) {
        point.y = origin.y + 32.0f;
        if (StartHazard(play, actor, hazard, point, yaw, NeedleFlightTicks)) hazard.rise = current.needleRise;
    } else if (DrumPulseClear(play, point) && StartHazard(play, actor, hazard, point, yaw, 1)) {
        hazard.radiusLimit = DrumPulseRadius;
    }
}

s16 TwinLaneYaw(s16 facing) {
    return static_cast<s16>(facing + (current.twinLaneRight ? TwinLaneOffset : -TwinLaneOffset));
}

bool LaneCastClear(PlayState* play, const Actor& actor, const Vec3f& start, s16 yaw) {
    return Tesseract_CreatureLane(play, &actor.world.pos, yaw, LaneCastRange) &&
           ClearLine(play, start, Along(start, yaw, LaneCastRange));
}

u8 UnspentWrathBonus(PlayState* play) {
    return play->gameplayFrames - current.unspentWrathFrame <= UnspentWrathTicks ? current.unspentWrath : 0;
}

bool AdvanceCast(PlayState* play, CreatureHazard& hazard, f32 speed, bool bouncing, Actor* owner) {
    auto from = hazard.point;
    auto next = Along(from, hazard.yaw, speed);
    next.y += hazard.rise;
    Vec3f hit;
    CollisionPoly* poly = nullptr;
    s32 bg = BGCHECK_SCENE;
    // Check both faces of entity-solid walls, floors and ceilings.
    if (!BgCheck_EntityLineTest1(&play->colCtx, &from, &next, &hit, &poly, true, true, true, false, &bg)) {
        hazard.point = next;
        return true;
    }
    if (!bouncing || hazard.returning || hazard.rise >= 0.0f || !poly || bg != BGCHECK_SCENE ||
        poly->normal.x || poly->normal.z || poly->normal.y != COLPOLY_SNORMAL(1.0f) ||
        SurfaceType_GetFloorType(&play->colCtx, poly, bg) != FLOOR_TYPE_0 ||
        func_80041EA4(&play->colCtx, poly, bg) != FLOOR_PROPERTY_0) return false;

    hazard.returning = true;
    hazard.rise = std::clamp(-hazard.rise * 0.68f, 3.0f, 6.5f);
    // The center struck this exact floor point. Start the next step just above its plane.
    hit.y += 2.0f;
    hazard.point = hit;
    Mark(play, hit, { 255, 206, 125, 255 });
    Audio_PlayActorSound2(owner, NA_SE_EV_STONE_BOUND);
    return true;
}

bool WindingThreadActive(PlayState* play, const Actor* owner) {
    const auto& tether = current.windingThread;
    if (!tether.recipient || !CastOwnerActive(play, owner) ||
        RiphunterFighter(play, tether.fighter) != tether.recipient) return false;
    const u32 until = current.frostSlowUntil[tether.fighter];
    return until && static_cast<s32>(until - play->gameplayFrames) > 0;
}

void TickCreatureCast(PlayState* play, Actor* owner, TesseractCreatureAffix id, CreatureHazard& hazard, int elapsed) {
    if (id == TESS_CREATURE_SAFE_SHORE) {
        auto& shore = current.shallows;
        const auto next = Along(hazard.point, hazard.yaw, SparkSpeed);
        if (!ShoreLive(play) || (elapsed && play->gameplayFrames - shore.dartFrame != 1u) ||
            !NeedleStepClear(play, hazard.point, next, 10)) {
            hazard.ticks = 0;
            return;
        }
        shore.dartFrom = hazard.point;
        shore.dartFrame = play->gameplayFrames;
        hazard.point = next;
        hazard.collider.dim.yShift = -8;
        Strike(play, hazard, 10, 16, 4, true);
        if (!hazard.registered) {
            hazard.ticks = 0;
            return;
        }
        Mark(play, next, { 139, 230, 255, 255 });
        Mark(play, Along(next, hazard.yaw, -8.0f), { 139, 230, 255, 255 });
        return;
    }
    if (id == TESS_CREATURE_DRUM_NEEDLE) {
        const bool pulse = hazard.radiusLimit != 0;
        if (!pulse) {
            const auto next = NeedleNextPoint(hazard.point, hazard.yaw, hazard.rise);
            if (!NeedleStepClear(play, hazard.point, next)) {
                hazard.ticks = 0;
                return;
            }
            hazard.point = next;
            hazard.collider.dim.yShift = -NeedleHalfHeight;
        }
        Strike(play, hazard, pulse ? DrumPulseRadius : NeedleRadius, pulse ? 25 : 2 * NeedleHalfHeight,
               pulse ? 4 : 3, true);
        if (!hazard.registered) {
            hazard.ticks = 0;
            return;
        }
        if (elapsed == 0) {
            MarkDrumNeedle(play, hazard.yaw);
            Audio_PlayActorSound2(owner, pulse ? NA_SE_EV_STONE_BOUND : NA_SE_IT_ARROW_SHOT);
            current.drumNeedleDart = pulse;
        }
        if (!pulse) Mark(play, hazard.point, NeedleDartColor);
        return;
    }
    if (IsSonicPulseCast(id) || id == TESS_CREATURE_FALLEN_CROWN) {
        const auto radius = static_cast<s16>(std::min(57, 30 + 9 * std::max(0, elapsed)));
        const auto origin = SonicPulseOrigin(*owner, hazard.point, id);
        for (int i = 0; i < 8; ++i) {
            auto mark = Along(hazard.point, static_cast<s16>(i * 0x2000), radius);
            mark.y += 10.0f;
            if (ClearLine(play, origin, mark)) Mark(play, mark, { 255, 225, 145, 255 });
        }
        if (elapsed >= 0) Strike(play, hazard, radius, 34, 2, true);
        return;
    }
    if (id == TESS_CREATURE_CROSSFIRE) {
        const auto next = Along(hazard.point, hazard.yaw, SparkSpeed);
        if (play->gameplayFrames - current.crossfireFlightFrame != 1u || !FormationCombatLive(play) ||
            play->roomCtx.status || !CrossfireStepClear(play, owner, hazard.point, next)) {
            hazard.ticks = 0;
            return;
        }
        current.crossfireStep = hazard.point;
        current.crossfireFlightFrame = play->gameplayFrames;
        hazard.point = next;
        hazard.collider.dim.yShift = -8;
        Strike(play, hazard, 10, 16, 5, true);
        if (!hazard.registered) {
            hazard.ticks = 0;
            return;
        }
        Mark(play, next, { 255, 245, 108, 255 });
        Mark(play, Along(next, hazard.yaw, -7.0f), { 255, 245, 108, 255 });
        return;
    }
    if (id == TESS_CREATURE_BURIED_HOOK) {
        const auto next = Along(hazard.point, hazard.yaw, ThreadSpeed);
        if ((elapsed && play->gameplayFrames - current.buriedHook.flightFrame != 1u) ||
            !HookLive(play, owner) || !HookStepClear(play, hazard.point, next) ||
            !ClearLine(play, HookMuzzle(*owner), next)) {
            hazard.ticks = 0;
            return;
        }
        current.buriedHook.prior = hazard.point;
        current.buriedHook.flightFrame = play->gameplayFrames;
        hazard.point = next;
        hazard.collider.dim.yShift = -8;
        Strike(play, hazard, 8, 16, 2, true);
        if (!hazard.registered) {
            hazard.ticks = 0;
            return;
        }
        HookGlint(play, next, hazard.yaw, 1700);
        for (int side : { -1, 1 }) {
            HookGlint(play, Along(next, static_cast<s16>(hazard.yaw + side * 0x6000), 7.0f), hazard.yaw, 1400);
        }
        for (int i = 1; i <= 3; ++i) {
            HookGlint(play, Along(next, hazard.yaw, -i * ThreadSpeed * (elapsed + 1) / 4), hazard.yaw, 900);
        }
        return;
    }
    if (IsFollowupCast(id)) {
        const bool thread = IsThreadCast(id);
        const bool siphon = id == TESS_CREATURE_SIPHONING;
        if (id == TESS_CREATURE_WINDING_THREAD && elapsed >= ThreadFlightTicks && !WindingThreadActive(play, owner)) {
            hazard.ticks = 0;
            return;
        }
        const f32 speed = thread ? ThreadSpeed : siphon ? SiphonSpeed : SparkSpeed;
        const bool challenged = id == TESS_CREATURE_BORROWED_MOMENT &&
                                current.borrowedMoment == BorrowedMoment::Released;
        if (!AdvanceCast(play, hazard, speed, false, owner)) {
            if (challenged) current.borrowedMoment = BorrowedMoment::Idle;
            hazard.ticks = 0;
            return;
        }
        const bool fiery = id == TESS_CREATURE_HOARDED_SPARK &&
            (hazard.spark == SparkFlight::Unregistered ? current.hoardedSpark : hazard.spark == SparkFlight::Fire);
        const auto color = fiery ? HoardedSparkColor : thread ? Color_RGBA8{ 150, 205, 255, 255 } :
            siphon ? Color_RGBA8{ 114, 235, 133, 255 } : Color_RGBA8{ 255, 245, 108, 255 };
        Mark(play, hazard.point, color);
        if (thread) {
            const auto muzzle = CastMuzzle(*owner);
            if (ClearLine(play, muzzle, hazard.point)) {
                for (f32 part : { 0.25f, 0.5f, 0.75f }) {
                    Mark(play, { muzzle.x + part * (hazard.point.x - muzzle.x),
                                 muzzle.y + part * (hazard.point.y - muzzle.y),
                                 muzzle.z + part * (hazard.point.z - muzzle.z) }, color);
                }
            }
        } else if (!siphon) {
            Mark(play, Along(hazard.point, hazard.yaw, -7.0f), color);
        }
        hazard.collider.dim.yShift = -8;
        Strike(play, hazard, thread || siphon ? 8 : 10, 16, thread ? 2 : siphon ? 3 : 5, true);
        if (challenged) {
            // A full AT list can reject an early step of this same bolt.
            if (hazard.registered) current.borrowedMoment = BorrowedMoment::Ready;
            else if (!hazard.ticks) current.borrowedMoment = BorrowedMoment::Idle;
        }
        // SetAT runs on every flight tick. Only the first successful registration makes or spends a charge.
        if (id == TESS_CREATURE_HOARDED_SPARK && hazard.registered && hazard.spark == SparkFlight::Unregistered) {
            hazard.spark = current.hoardedSpark ? SparkFlight::Fire : SparkFlight::Plain;
            current.hoardedSpark = !current.hoardedSpark;
            if (hazard.spark == SparkFlight::Plain) {
                current.sparkPrior = hazard.sparkAim;
            } else {
                current.sparkPrior = {};
                auto& aim = hazard.sparkAim;
                if (aim.watchtowerCopy && aim.watchtowerCopy == TesseractGear::WornWatchtowerCopy() &&
                    aim.target && RiphunterFighter(play, aim.fighter) == aim.target) {
                    DefenseSparks(play, aim.target, WatchtowerColor);
                } else {
                    aim.watchtowerCopy = 0;
                }
            }
        }
        return;
    }
    if (IsLaneCast(id)) {
        if (!AdvanceCast(play, hazard, ShardSpeed, false, owner)) {
            hazard.ticks = 0;
            return;
        }
        hazard.collider.dim.yShift = -8;
        Strike(play, hazard, 8, 16, 4, true);
        if (!hazard.registered) {
            hazard.ticks = 0;
            return;
        }
        Mark(play, hazard.point, { 197, 220, 235, 255 });
        if (id == TESS_CREATURE_TWIN_LANES && elapsed == 0) current.twinLaneRight = !current.twinLaneRight;
        return;
    }
    const bool shard = id == TESS_CREATURE_SHARDCAST;
    const bool ricochet = id == TESS_CREATURE_RICOCHETING;
    const f32 speed = shard ? ShardSpeed : ricochet ? RicochetSpeed : GravelSpeed;
    if (!AdvanceCast(play, hazard, speed, ricochet, owner)) {
        hazard.ticks = 0;
        return;
    }
    if (!shard) hazard.rise -= CreatureStoneGravity;
    const auto color = shard ? Color_RGBA8{ 197, 220, 235, 255 } :
        ricochet && hazard.returning ? Color_RGBA8{ 255, 214, 144, 255 } : Color_RGBA8{ 196, 155, 114, 255 };
    Mark(play, hazard.point, color);
    const s16 diameter = shard ? 12 : 16;
    const auto radius = static_cast<s16>(diameter / 2);
    hazard.collider.dim.yShift = static_cast<s16>(-radius);
    Strike(play, hazard, radius, diameter, shard ? 2 : 4, true);
    if (id == TESS_CREATURE_SPENT_SHELL && hazard.registered) current.spentShellStoneFrame = play->gameplayFrames;
    if (id == TESS_CREATURE_FADING_CREST && elapsed == 0) {
        if (hazard.registered) current.fadingCrestOpen = true;
        else hazard.ticks = 0;
    }
}

bool Advance(PlayState* play, CreatureHazard& hazard, float step) {
    auto next = Along(hazard.point, hazard.yaw, step);
    next.y += hazard.rise;
    auto a = hazard.point;
    auto b = next;
    a.y += 10.0f;
    b.y += 10.0f;
    if (!ClearLine(play, a, b)) return false;
    hazard.point = next;
    return true;
}

void FloorTell(PlayState* play, Actor* actor, Vec3f point, float radius) {
    Actor_SpawnFloorDustRing(play, actor, &point, radius, 7, 1.8f, 140, 12, false);
}

constexpr u32 ArmorBreakImpact = DMG_EXPLOSIVE | DMG_HAMMER;
constexpr u32 FireDamage = DMG_ARROW_FIRE | DMG_MAGIC_FIRE;
constexpr u32 IceDamage = DMG_ARROW_ICE | DMG_MAGIC_ICE;
constexpr u32 LightDamage = DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT;

bool HasElementHazard(TesseractCreatureAffix id) {
    return id == TESS_CREATURE_LUMINOUS || (id >= TESS_CREATURE_STEAMING && id <= TESS_CREATURE_RIMECLAD);
}

Actor* RiphunterFighter(PlayState* play, u8 fighter) {
    if (fighter == 0) {
        auto* player = GET_PLAYER(play);
        return player && player->actor.update && gSaveContext.health > 0 && !(player->stateFlags1 & PLAYER_STATE1_DEAD)
                   ? &player->actor : nullptr;
    }
    if (fighter >= TESS_RECRUIT_COUNT || !Tesseract_IsInParty(fighter)) return nullptr;

    auto* ally = Tesseract_ActiveCompanion(fighter);
    TesseractFighterSheet sheet{};
    return ally && ally->update && !ally->init && ally->room == play->roomCtx.curRoom.num &&
                   Tesseract_GetFighterSheet(fighter, &sheet) && sheet.currentHp > 0
               ? ally : nullptr;
}

bool HearthGiftRoomLive(PlayState* play) {
    return play && play == gPlayState && current.room && InRoom(play, *current.room) &&
           FormationCombatLive(play) && !play->roomCtx.status && !Tesseract_TrialRunning() &&
           Tesseract_FieldActive(play);
}

bool HearthGiftActive(PlayState* play) {
    const auto& ward = current.hearthGift;
    return ward.copy && HearthGiftRoomLive(play) && ward.file == gSaveContext.fileNum &&
           ward.cycle == gSaveContext.ship.tesseract.cycle &&
           play->gameplayFrames - ward.frame < TesseractGear::HearthGiftFrames &&
           ward.copy == TesseractGear::WornHearthGiftCopy() &&
           ward.wearer == RiphunterFighter(play, TESS_RECRUIT_RAURU) &&
           ward.recipient == RiphunterFighter(play, ward.fighter);
}

void GrantHearthGift(PlayState* play, u8 cured) {
    constexpr f32 reach = 160.0f;
    constexpr u8 rauru = TESS_RECRUIT_RAURU;
    if (cured == rauru || !HearthGiftRoomLive(play)) return;
    const u32 copy = TesseractGear::WornHearthGiftCopy();
    auto* wearer = RiphunterFighter(play, rauru);
    auto* target = RiphunterFighter(play, cured);
    if (!copy || !wearer || !target || wearer == target) return;

    f32 nearest = reach;
    u8 beneficiary = TESS_RECRUIT_COUNT;
    Actor* recipient = nullptr;
    for (u8 fighter = 0; fighter < TESS_RECRUIT_COUNT; ++fighter) {
        if (fighter == cured || fighter == rauru) continue;
        Actor* ally = RiphunterFighter(play, fighter);
        if (!ally || ally == target || ally == wearer || !PackmatesClose(play, target, ally, nearest)) continue;
        nearest = Actor_WorldDistXZToActor(target, ally);
        beneficiary = fighter;
        recipient = ally;
    }
    if (recipient) {
        current.hearthGift = { wearer, recipient, copy, play->gameplayFrames, gSaveContext.ship.tesseract.cycle,
                               gSaveContext.fileNum, beneficiary };
    }
}

u8 FighterId(PlayState* play, const Actor* actor) {
    if (actor == &GET_PLAYER(play)->actor) return 0;
    for (const u8 id : { TESS_RECRUIT_SARIA, TESS_RECRUIT_DARUNIA }) {
        if (actor == Tesseract_PilotAlly(id)) return id;
    }
    return Tesseract_FieldFighterId(actor);
}

void MarkRootcallSpot(PlayState* play, const Vec3f& point) {
    for (int i = 0; i < 8; ++i) {
        auto edge = Along(point, static_cast<s16>(i * 0x2000), RootcallRadius);
        edge.y += 4.0f;
        Mark(play, edge, RootcallColor);
    }
}

void TickRootcall(PlayState* play, Actor* wolf) {
    auto& root = current.rootcall;
    const u32 frame = play->gameplayFrames;
    if (!root.markUntil) {
        if (root.rootUntil && static_cast<s32>(root.rootUntil - frame) <= 0) root = {};
        return;
    }
    if (static_cast<s32>(root.markUntil - frame) <= 0) {
        root = {};
        return;
    }
    if ((root.markUntil - frame) % 4 == 0) MarkRootcallSpot(play, root.point);

    auto* target = RiphunterFighter(play, TESS_RECRUIT_NONE);
    if (!target || target != root.target || !RootcallGrounded(play, target) ||
        Actor_WorldDistXZToPoint(target, &root.point) > RootcallRadius ||
        std::fabs(target->world.pos.y - root.point.y) > 4.0f) {
        root.dwell = 0;
        return;
    }
    if (root.dwell && frame == root.lastInside) return;
    if (frame - root.lastInside != 1) root.dwell = 0;
    root.lastInside = frame;
    if (++root.dwell == RootcallDwellTicks) {
        root.markUntil = 0;
        root.rootUntil = frame + RootcallRootTicks;
        Mark(play, target->focus.pos, RootcallColor);
        Audio_PlayActorSound2(wolf, NA_SE_EN_WOLFOS_ATTACK);
    }
}

void DefenseSparks(PlayState* play, Actor* actor, Color_RGBA8 color) {
    auto center = actor->focus.pos;
    center.y += 6.0f;
    const s16 rotation = static_cast<s16>(play->gameplayFrames * 0x1200u);
    for (int i = 0; i < 3; ++i) {
        const s16 angle = static_cast<s16>(rotation + i * 0x5555);
        Mark(play, Along(center, angle, 20.0f), color);
    }
}

u16 BellTollPeers(PlayState* play, Actor* lead) {
    static_assert(ARRAY_COUNT(current.members) <= 16);
    u16 peers = 0;
    for (u8 i = 1; i < current.count; ++i) {
        Actor* peer = LivePackMember(current.members[i]);
        if (peer && FormationPeer(play, lead, peer, 170.0f)) peers |= 1u << i;
    }
    return peers;
}

bool BellTollLive(PlayState* play) {
    Actor* lead = current.members[0].actor;
    return Tesseract_CreatureAffix(lead) == TESS_CREATURE_BELL_TOLL && CastOwnerActive(play, lead) &&
           FormationCombatLive(play);
}

void TickBellToll(PlayState* play) {
    // Collision runs before actor updates. Keep the final boosted collision at age 60.
    const u32 age = play->gameplayFrames - current.bellFrame;
    if (age >= BellTollFrames || !BellTollLive(play)) {
        current.bellPeers = 0;
        return;
    }
    for (u8 i = 1; i < current.count; ++i) {
        if (!(current.bellPeers & (1u << i))) continue;
        auto* peer = LivePackMember(current.members[i]);
        if (!peer) current.bellPeers &= ~(1u << i);
        else if (age % 12 == 0) DefenseSparks(play, peer, BellTollColor);
    }
}

bool BellTollBoosted(PlayState* play, Actor* actor) {
    if (!current.bellPeers || !BellTollLive(play)) return false;
    const u32 age = play->gameplayFrames - current.bellFrame;
    if (!age || age > BellTollFrames) return false;
    const auto* peer = Find(actor);
    return peer && peer != &current.members[0] && actor == LivePackMember(*peer) &&
           (current.bellPeers & (1u << (peer - current.members)));
}

void StartSuffixField(PlayState* play, const Actor* actor, s16 radius, u8 ticks) {
    auto point = actor->world.pos;
    if (actor->floorPoly && actor->floorHeight > BGCHECK_Y_MIN) point.y = actor->floorHeight;
    if (!SafeFloor(play, point)) return;
    radius = OpenRadius(play, point, radius);
    if (radius >= 18) current.suffixField = { point, radius, ticks };
}

bool InSuffixField(const Vec3f& point, float radius, float height) {
    const auto& center = current.suffixField.point;
    const float dx = point.x - center.x;
    const float dz = point.z - center.z;
    return std::fabs(point.y - center.y) < height && dx * dx + dz * dz < radius * radius;
}

bool ReturningTidesLive(PlayState* play, const Actor* owner) {
    return play && play == gPlayState && !play->roomCtx.status && FormationCombatLive(play) &&
           Tesseract_CreatureAffix(owner) == TESS_CREATURE_RETURNING_TIDES && CastOwnerActive(play, owner);
}

void TickSuffixField(PlayState* play) {
    auto& field = current.suffixField;
    const auto id = current.affix->id;
    const bool returning = id == TESS_CREATURE_RETURNING_TIDES;
    auto& tides = current.returningTides;
    if (returning && (!ReturningTidesLive(play, tides.wave.collider.base.actor) ||
                      (tides.wave.registered && (tides.wave.collider.base.atFlags & AT_HIT)))) {
        field.ticks = 0;
        tides.wave.registered = false;
        return;
    }
    if (!Tesseract_FieldActive(play)) return;
    const auto age = field.age++;
    --field.ticks;
    const bool cinder = id == TESS_CREATURE_LAST_CINDER;
    const bool wave = id == TESS_CREATURE_FLOOD_MARK || returning;
    if (id == TESS_CREATURE_LAST_WATCH) {
        if (age % 3 == 0) {
            Vec3f rise{ 0.0f, 0.32f, 0.0f };
            Vec3f still{};
            Color_RGBA8 cloud{ 182, 205, 211, 154 };
            Color_RGBA8 edge{ 105, 135, 158, 0 };
            for (int i = 0; i < 5; ++i) {
                Vec3f point = Along(field.point, static_cast<s16>(age * 0x1257 + i * 0x3333),
                                    i ? field.radius * 0.6f : 0.0f);
                point.y += 16.0f + (i & 1) * 13.0f;
                EffectSsDust_Spawn(play, 1, &point, &rise, &still, &cloud, &edge, 166, 6,
                                   std::min<s16>(6, field.ticks + 1), 0);
            }
        }
        return;
    }
    if (id == TESS_CREATURE_SOOT_RING) {
        if (age % 3 == 0) {
            Vec3f point = Along(field.point, static_cast<s16>(age * 0x3777), static_cast<f32>(4 + age / 2));
            point.y += 8.0f;
            Vec3f rise{ 0.0f, 0.75f, 0.0f };
            Vec3f still{};
            Color_RGBA8 smoke{ 107, 104, 109, 205 };
            Color_RGBA8 edge{ 58, 54, 60, 0 };
            EffectSsDust_Spawn(play, 1, &point, &rise, &still, &smoke, &edge, 100, 6, 13, 0);
        }
        return;
    }
    const float radius = wave ? std::min<float>(field.radius, static_cast<f32>(15 + 5 * age)) : field.radius;
    if (age % (wave ? 2 : 5) == 0) {
        const Color_RGBA8 color = cinder ? Color_RGBA8{ 255, 126, 49, 255 } : Color_RGBA8{ 146, 220, 255, 255 };
        Vec3f point = field.point;
        if (cinder) {
            Vec3f rise{ 0.0f, 0.55f, 0.0f };
            Vec3f still{};
            EffectSsDFire_Spawn(play, &point, &rise, &still, 26, 3, 220, 4, 12);
        }
        point.y += 5.0f;
        for (int i = 0; i < 6; ++i) {
            Mark(play, Along(point, static_cast<s16>(i * 0x2AAA), radius - 2.0f), color);
        }
    }
    auto* player = GET_PLAYER(play);
    auto& lead = player->actor;
    if (returning) {
        if (age >= 4) {
            // The cylinder reaches an equipped shield and leaves native impact reactions to the receiver.
            Strike(play, tides.wave, static_cast<s16>(radius), 48, 0, true);
            tides.registeredFrame = play->gameplayFrames;
        }
        return;
    }
    if (wave && age >= 4 && !field.knockedBack && !player->knockbackType && !player->invincibilityTimer &&
        !(player->stateFlags1 & PLAYER_STATE1_DAMAGED) && (lead.bgCheckFlags & BGCHECKFLAG_GROUND) &&
        InSuffixField(lead.world.pos, radius, 18.0f)) {
        const s16 yaw = Math_Vec3f_Yaw(&field.point, &lead.world.pos);
        if (Tesseract_CreatureLane(play, &lead.world.pos, yaw, 20.0f)) {
            const bool dry = !(lead.bgCheckFlags & BGCHECKFLAG_WATER) &&
                             !(player->stateFlags1 & PLAYER_STATE1_IN_WATER);
            const int resist = dry && !Tesseract_TrialRunning() ?
                TesseractGear::SuffixBonus(0, TesseractGear::UncommonSuffix::PondReed) : 0;
            Actor_SetPlayerKnockbackSmallNoDamage(play, current.members[0].actor, 3.0f * (100 - resist) / 100.0f,
                                                 yaw, 6.0f);
            field.knockedBack = true;
        }
    }
    if (!cinder || age < 8 || (age - 8) % 18) return;
    for (u8 fighter = 0; fighter < TESS_RECRUIT_COUNT; ++fighter) {
        Actor* actor = fighter ? Tesseract_ActiveCompanion(fighter) : &lead;
        TesseractFighterSheet sheet{};
        if (!actor || !actor->update || !InSuffixField(actor->world.pos, radius, 15.0f) ||
            (!fighter && (player->invincibilityTimer || !(lead.bgCheckFlags & BGCHECKFLAG_GROUND))) ||
            !Tesseract_GetFighterSheet(fighter, &sheet) || !sheet.currentHp) continue;
        const int answer = Tesseract_WardensAnswerResistance(play, fighter, actor, nullptr);
        const int resistance = sheet.effective[TESS_AFFINITY_FIRE] + sheet.effective[TESS_AFFINITY_MAGIC] + answer +
                               Tesseract_CircleGuardResistance(play, fighter, actor) +
                               Tesseract_LightReturnsResistance(play, fighter, actor) +
                               Tesseract_WatchfulFriendResistance(play, fighter, actor) +
                               Tesseract_RuneplatedResistance(play, fighter, actor) +
                               Tesseract_GuardedThoughtResistance(play, fighter, actor) +
                               TesseractGear::SummitResistance(play, fighter, *actor) +
                               Tesseract_BreakwaterResistance(play, fighter, actor, TESS_AFFINITY_FIRE);
        const int mixture = Tesseract_MixtureResistance(play, fighter, actor, TESS_AFFINITY_FIRE);
        const auto resist = [](int points) { return (4 * (100 - std::clamp(points, -50, 75)) + 50) / 100; };
        const int damage = resist(resistance + mixture);
        const bool mixtureHelped = mixture && damage < resist(resistance);
        DefenseSparks(play, actor, { 255, 126, 49, 255 });
        const s32 before = sheet.currentHp;
        bool fairyConsumed = false;
        if (fighter) {
            const int hp = Tesseract_ChangeFighterHealth(play, fighter, -damage, fairyConsumed);
            if (fighter == TESS_RECRUIT_NABOORU && !fairyConsumed && hp > 0 && hp < before) {
                Tesseract_RuneplatedSpellLoss(play, actor);
            }
        } else {
            Health_ChangeBy(play, static_cast<s16>(-damage));
        }
        if ((answer || mixtureHelped) && Tesseract_GetFighterSheet(fighter, &sheet) && sheet.currentHp < before) {
            if (answer) Tesseract_SpendWardensAnswer(play, actor, nullptr);
            if (mixtureHelped && !fairyConsumed && sheet.currentHp > 0) {
                Tesseract_NoteMixtureProtection(play, fighter, actor, TESS_AFFINITY_FIRE, nullptr);
            }
        }
    }
}

void TickPoison(PlayState* play) {
    if (!Tesseract_FieldActive(play)) return;
    const bool secondVenom = current.affix->id == TESS_CREATURE_SECOND_VENOM;
    for (u8 fighter = 0; fighter < TESS_RECRUIT_COUNT; ++fighter) {
        auto& frames = current.poisonFrames[fighter];
        if (!frames) continue;
        --frames;
        const bool strong = secondVenom && current.strongPoison[fighter];
        const bool mild = (secondVenom && !strong) || current.affix->id == TESS_CREATURE_WOUND_COLLECTOR;
        if (frames % (mild ? MildPoisonTickInterval : PoisonTickInterval)) continue;
        Actor* actor = fighter ? Tesseract_ActiveCompanion(fighter) : &GET_PLAYER(play)->actor;
        TesseractFighterSheet sheet{};
        if (!actor || !actor->update || !Tesseract_GetFighterSheet(fighter, &sheet) || sheet.currentHp == 0) {
            frames = 0;
            continue;
        }
        const int resistance = std::clamp<int>(sheet.effective[TESS_AFFINITY_POISON] +
                                               TesseractGear::PoisonTickResistance(fighter) +
                                               Tesseract_HearthGiftPoisonResistance(play, fighter, actor), -50, 75);
        const int potency = mild ? 2 : strong ? 6 : 4;
        const int damage = (potency * (100 - resistance) + 50) / 100;
        DefenseSparks(play, actor, strong ? StrongPoisonColor : PoisonColor);
        const bool alive = fighter ? Tesseract_ChangeFighterHealth(play, fighter, -damage) > 0
                                   : Health_ChangeBy(play, static_cast<s16>(-damage)) != 0;
        if (!alive) frames = 0;
    }
}
}

extern "C" void Tesseract_ObserveWaitingBlade(PlayState* play, Actor* actor, bool registered) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_WAITING_BLADE || !InRoom(play, *current.room)) return;
    auto& waiting = current.waitingBlade;
    const u32 frame = play->gameplayFrames;
    if (waiting.phase == WaitingBladePhase::Spent) return;
    if (waiting.phase == WaitingBladePhase::FirstSwing) {
        if (!registered || frame - waiting.registeredFrame > 1) {
            waiting.phase = WaitingBladePhase::Spent;
            return;
        }
        waiting.registeredFrame = frame;
        return;
    }
    if (registered) {
        waiting.phase = WaitingBladePhase::FirstSwing;
        waiting.registeredFrame = frame;
        Tesseract_CreatureTell(play, actor);
        return;
    }

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const bool approach = wolf.action == WOLFOS_ACTION_WAIT || wolf.action == WOLFOS_ACTION_RUN_AT_PLAYER ||
                          wolf.action == WOLFOS_ACTION_RUN_AROUND_PLAYER || wolf.action == WOLFOS_ACTION_SIDESTEP ||
                          wolf.action == WOLFOS_ACTION_BLOCKING;
    auto* player = GET_PLAYER(play);
    if ((!approach && wolf.action != WOLFOS_ACTION_SLASH) || !player || !gSaveContext.health ||
        Player_InCsMode(play) || Tesseract_TrialRunning() || !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        actor->freezeTimer || actor->colorFilterTimer || waiting.waitTicks >= WaitingBladeMaximumTicks ||
        Actor_WorldDistXZToActor(actor, &player->actor) > 160.0f ||
        std::fabs(actor->world.pos.y - player->actor.world.pos.y) > 20.0f ||
        !ClearLine(play, actor->focus.pos, player->actor.focus.pos)) return;

    ++waiting.waitTicks;
    if (waiting.waitTicks % 15 == 0) {
        DefenseSparks(play, actor, { 255, 196, 98, 255 });
        Tesseract_CreatureTell(play, actor);
    }
}

extern "C" f32 Tesseract_WaitingBladeGuardScale(PlayState* play, const Collider* attack, const ColliderInfo* info) {
    auto& waiting = current.waitingBlade;
    if (waiting.phase != WaitingBladePhase::FirstSwing ||
        play->gameplayFrames - waiting.registeredFrame != 1 || !attack ||
        Tesseract_CreatureAffix(attack->actor) != TESS_CREATURE_WAITING_BLADE || !InRoom(play, *current.room)) return 1.0f;
    const auto& wolf = *reinterpret_cast<const EnWf*>(attack->actor);
    if (attack != &wolf.colliderSpheres.base ||
        (info != &wolf.colliderSpheresElements[0].info && info != &wolf.colliderSpheresElements[1].info)) return 1.0f;
    waiting.phase = WaitingBladePhase::Spent;
    return 1.0f + 0.5f * waiting.waitTicks / WaitingBladeMaximumTicks;
}

extern "C" void Tesseract_CreatureElementTell(PlayState* play, Actor* actor) {
    const auto id = Tesseract_CreatureAffix(actor);
    if (id == TESS_CREATURE_ORDINARY || !InRoom(play, *current.room)) return;
    switch (id) {
        case TESS_CREATURE_BURNING_OATH:
            if (!current.burningOath) break;
            [[fallthrough]];
        case TESS_CREATURE_CINDERING: {
            auto flame = Along(actor->focus.pos, actor->shape.rot.y, 15.0f);
            Vec3f rise{ 0.0f, 0.7f, 0.0f };
            Vec3f acceleration{};
            EffectSsDFire_Spawn(play, &flame, &rise, &acceleration, 20, 2, 220, 3, 9);
            DefenseSparks(play, actor, { 255, 110, 48, 255 });
            break;
        }
        case TESS_CREATURE_FROSTBITTEN:
        case TESS_CREATURE_RIMECLAD: DefenseSparks(play, actor, { 132, 224, 255, 255 }); break;
        case TESS_CREATURE_VENOMOUS:
        case TESS_CREATURE_SECOND_VENOM:
        case TESS_CREATURE_WOUND_COLLECTOR:
            Tesseract_CreatureTell(play, actor);
            DefenseSparks(play, actor, PoisonColor);
            break;
        case TESS_CREATURE_PATIENT_STINGER:
            Tesseract_CreatureTell(play, actor);
            if (current.patientPoisonArmed) DefenseSparks(play, actor, PoisonColor);
            break;
        case TESS_CREATURE_OVERREACH:
        case TESS_CREATURE_TIMEWORN:
            Tesseract_CreatureTell(play, actor);
            break;
        case TESS_CREATURE_LAST_STEP:
            Tesseract_CreatureTell(play, actor);
            DefenseSparks(play, actor, LastStepColor);
            break;
        case TESS_CREATURE_POWER_DRAIN:
            if (!current.powerDrainSpent) {
                Tesseract_CreatureTell(play, actor);
                DefenseSparks(play, actor, PowerDrainColor);
            }
            break;
        case TESS_CREATURE_STOLEN_BREATH:
            Tesseract_CreatureTell(play, actor);
            DefenseSparks(play, actor, StolenBreathColor);
            break;
        case TESS_CREATURE_DRY_WELLSPRING: DefenseSparks(play, actor, { 184, 199, 133, 255 }); break;
        case TESS_CREATURE_BITTER_WIND: DefenseSparks(play, actor, { 174, 222, 250, 255 }); break;
        case TESS_CREATURE_LUMINOUS: DefenseSparks(play, actor, { 255, 243, 148, 255 }); break;
        case TESS_CREATURE_PENUMBRA: DefenseSparks(play, actor, { 179, 94, 255, 255 }); break;
        case TESS_CREATURE_STEAMING: DefenseSparks(play, actor, { 220, 237, 238, 255 }); break;
        case TESS_CREATURE_EMBERCLAD:
            if (!current.emberArmorBroken) DefenseSparks(play, actor, { 255, 163, 65, 255 });
            break;
        default: break;
    }
}

static f32 StingerDiveOffset(const StingerDive& dive, const Vec3f& position) {
    return (position.x - dive.origin.x) * Math_CosS(dive.yaw) -
           (position.z - dive.origin.z) * Math_SinS(dive.yaw);
}

static bool StingerDiveCouldReach(const StingerDive& dive, const Actor& actor, const Player& player,
                                 const Vec3f& position, f32 contactRadius) {
    const f32 horizontal = Math_CosS(actor.world.rot.x);
    const f32 downward = -Math_SinS(actor.world.rot.x);
    if (horizontal <= 0.0f || downward <= 0.0f || !actor.floorPoly) return false;

    const f32 forward = (position.x - actor.world.pos.x) * Math_SinS(dive.yaw) +
                        (position.z - actor.world.pos.z) * Math_CosS(dive.yaw);
    // Intersect the remaining descent to the floor with the receiver's horizontal contact interval.
    const f32 slope = downward / horizontal;
    const f32 remaining = std::max(0.0f, actor.world.pos.y - actor.floorHeight) / slope;
    const f32 first = std::max(0.0f, forward - contactRadius);
    const f32 last = std::min(remaining, forward + contactRadius);
    if (first > last) return false;

    const auto& attack = reinterpret_cast<const EnEiyer*>(&actor)->collider.dim;
    const auto& body = player.cylinder.dim;
    const f32 attackBottom = actor.world.pos.y + static_cast<f32>(attack.yShift);
    const f32 bodyBottom = position.y + static_cast<f32>(body.yShift);
    return attackBottom - first * slope + static_cast<f32>(attack.height) >= bodyBottom &&
           attackBottom - last * slope <= bodyBottom + static_cast<f32>(body.height);
}

extern "C" bool Tesseract_TimewornDiveReady(PlayState* play, const Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_TIMEWORN || !CastOwnerActive(play, actor) ||
        actor->xzDistToPlayer >= TimewornDiveRange || !actor->floorPoly) return false;
    const auto* target = RiphunterFighter(play, TESS_RECRUIT_NONE);
    if (!target || !RootcallGrounded(play, target)) return false;

    auto floor = actor->world.pos;
    floor.y = actor->floorHeight;
    auto chest = target->world.pos;
    chest.y += 20.0f;
    auto from = actor->world.pos;
    const s16 yaw = Math_Vec3f_Yaw(&from, &chest);
    return Tesseract_CreatureLane(play, &floor, yaw, actor->xzDistToPlayer) &&
           ClearLine(play, actor->world.pos, chest);
}

extern "C" void Tesseract_StartStingerDive(PlayState* play, const Actor* actor) {
    const auto id = Tesseract_CreatureAffix(actor);
    if (id == TESS_CREATURE_POWER_DRAIN) {
        if (current.powerDrainSpent) return;
    } else if (id != TESS_CREATURE_WOUND_COLLECTOR &&
               id != TESS_CREATURE_PATIENT_STINGER && id != TESS_CREATURE_OVERREACH &&
               id != TESS_CREATURE_TIMEWORN && id != TESS_CREATURE_LAST_STEP) {
        return;
    }
    if (!InRoom(play, *current.room) || !Tesseract_FieldActive(play)) return;
    const bool lateDive = id == TESS_CREATURE_TIMEWORN || id == TESS_CREATURE_LAST_STEP;
    if (lateDive && !CastOwnerActive(play, actor)) return;

    auto& dive = current.stingerDive;
    dive = {};
    dive.stinger = actor;
    dive.sampledFrame = play->gameplayFrames;
    if (id != TESS_CREATURE_OVERREACH && id != TESS_CREATURE_LAST_STEP) return;

    const auto* player = GET_PLAYER(play);
    const auto& position = player->actor.world.pos;
    if (id == TESS_CREATURE_LAST_STEP) {
        const auto* target = RiphunterFighter(play, TESS_RECRUIT_NONE);
        if (target != &player->actor || !RootcallGrounded(play, target) ||
            actor->xzDistToPlayer >= LastStepCloseRange) return;
        dive.target = target;
    }
    // Ambush has no AT registration. This dive is the Stinger's only damaging attack.
    dive.origin = actor->world.pos;
    dive.yaw = actor->world.rot.y;
    dive.previousOffset = StingerDiveOffset(dive, position);
    dive.previousTarget = position;
    const auto& cylinder = reinterpret_cast<const EnEiyer*>(actor)->collider.dim;
    const f32 laneWidth = static_cast<f32>(cylinder.radius + player->cylinder.dim.radius);
    const f32 forward = (position.x - dive.origin.x) * Math_SinS(dive.yaw) +
                        (position.z - dive.origin.z) * Math_CosS(dive.yaw);
    if (forward >= 0.0f && std::fabs(dive.previousOffset) <= laneWidth && !Tesseract_PlayerDodging(player)) {
        dive.laneWidth = laneWidth;
    }
}

extern "C" void Tesseract_CancelStingerDive(const Actor* actor) {
    if (current.stingerDive.stinger == actor) current.stingerDive = {};
}

extern "C" s16 Tesseract_ObserveStingerDive(PlayState* play, const Actor* actor, u8 attackFlags, bool landing) {
    auto& dive = current.stingerDive;
    if (dive.stinger != actor) return 0;
    if ((attackFlags & (AT_ON | AT_HIT | AT_BOUNCED)) != AT_ON ||
        play->gameplayFrames - dive.sampledFrame != 1 ||
        !current.room || !InRoom(play, *current.room) || !Tesseract_FieldActive(play)) {
        dive = {};
        return 0;
    }
    dive.sampledFrame = play->gameplayFrames;
    const auto id = Tesseract_CreatureAffix(actor);
    const bool lastStep = id == TESS_CREATURE_LAST_STEP;
    const bool lateDive = lastStep || id == TESS_CREATURE_TIMEWORN;
    const auto* sweptPoly = actor->wallPoly;
    const auto* floorPoly = actor->floorPoly;
    // The native descending wall sweep can report the landing floor as a wall.
    const bool sweptFloor = (actor->bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) && sweptPoly && floorPoly &&
                            actor->wallBgId == actor->floorBgId && actor->floorBgId <= BGCHECK_SCENE &&
                            COLPOLY_GET_NORMAL(sweptPoly->normal.y) > 0.5f &&
                            sweptPoly->normal.x == floorPoly->normal.x &&
                            sweptPoly->normal.y == floorPoly->normal.y &&
                            sweptPoly->normal.z == floorPoly->normal.z && sweptPoly->dist == floorPoly->dist;
    const bool hitWall = (actor->bgCheckFlags & BGCHECKFLAG_WALL) && !sweptFloor;
    if ((lateDive && (!CastOwnerActive(play, actor) || hitWall)) ||
        (lastStep && dive.target != RiphunterFighter(play, TESS_RECRUIT_NONE))) {
        dive = {};
        return 0;
    }
    if ((id == TESS_CREATURE_OVERREACH || lastStep) && dive.laneWidth > 0.0f) {
        const auto* player = GET_PLAYER(play);
        const auto& position = player->actor.world.pos;
        const f32 offset = StingerDiveOffset(dive, position);
        if (std::fabs(offset) <= dive.laneWidth) {
            dive.escaped = false;
        } else if (std::fabs(dive.previousOffset) <= dive.laneWidth && Tesseract_PlayerDodging(player)) {
            if (lastStep) {
                auto previousBody = dive.previousTarget;
                previousBody.y += player->cylinder.dim.yShift + player->cylinder.dim.height * 0.5f;
                const f32 radiusAlong = std::sqrt(std::max(0.0f, SQ(dive.laneWidth) - SQ(dive.previousOffset)));
                dive.escaped = StingerDiveCouldReach(dive, *actor, *player, dive.previousTarget, radiusAlong) &&
                               ClearLine(play, actor->world.pos, previousBody);
            } else {
                dive.escaped = StingerDiveCouldReach(dive, *actor, *player, position, dive.laneWidth);
            }
        }
        dive.previousOffset = offset;
        dive.previousTarget = position;
    }
    if (!landing) return 0;
    const bool escaped = dive.escaped;
    const auto* target = dive.target;
    const bool missed = !dive.contacted && (actor->bgCheckFlags & BGCHECKFLAG_GROUND);
    dive = {};
    if (!missed) return 0;
    if (id == TESS_CREATURE_PATIENT_STINGER) {
        current.patientPoisonArmed = true;
        return 12;
    }
    if (id == TESS_CREATURE_TIMEWORN) return TimewornMissRecovery;
    if (lastStep && escaped && target && RootcallGrounded(play, target)) {
        auto floor = target->world.pos;
        if (RootcallFloor(play, floor)) {
            current.rootcall = { floor, target, 0, play->gameplayFrames + RootcallRootTicks };
            Mark(play, target->focus.pos, LastStepColor);
            MarkRootcallSpot(play, floor);
        }
    }
    return id == TESS_CREATURE_OVERREACH && escaped ? 18 : 0;
}

extern "C" bool Tesseract_CreatureFlank(const Actor* attacker, const Actor* target) {
    auto from = target->world.pos;
    auto to = attacker->world.pos;
    const s16 angle = Math_Vec3f_Yaw(&from, &to) - target->shape.rot.y;
    return std::abs(static_cast<int>(angle)) >= 0x4000;
}

extern "C" void Tesseract_CreatureDashStarted(Actor* actor) {
    current.dashOrigin = actor->world.pos;
}

extern "C" bool Tesseract_CreatureLightRing(const Collider* attack) {
    return attack == &current.hazards[0].collider.base && current.affix &&
           current.affix->id == TESS_CREATURE_LUMINOUS;
}

extern "C" bool Tesseract_CreatureShadowSpot(const Collider* attack) {
    return attack == &current.hazards[0].collider.base && current.affix &&
           current.affix->id == TESS_CREATURE_LAST_LANTERN;
}

extern "C" bool Tesseract_CreatureIceBolt(const Collider* attack) {
    return attack == &current.hazards[0].collider.base && current.affix &&
           current.affix->id == TESS_CREATURE_ICE_LENS;
}

extern "C" bool Tesseract_CreatureHoardedFire(const Collider* attack) {
    const auto& bolt = current.hazards[0];
    return attack == &bolt.collider.base && bolt.registered && bolt.spark == SparkFlight::Fire &&
           Tesseract_CreatureAffix(attack->actor) == TESS_CREATURE_HOARDED_SPARK;
}

static void NoteStingerDiveContact(PlayState* play, const Collider* attack, const Collider* receiver) {
    auto& dive = current.stingerDive;
    if (!dive.stinger || dive.contacted || !attack || attack->actor != dive.stinger ||
        (attack->atFlags & (AT_ON | AT_TYPE_ENEMY)) != (AT_ON | AT_TYPE_ENEMY) ||
        attack != &reinterpret_cast<const EnEiyer*>(dive.stinger)->collider.base ||
        !current.room || !InRoom(play, *current.room) || !Tesseract_FieldActive(play) ||
        play->gameplayFrames - dive.sampledFrame != 1) return;

    const auto* player = GET_PLAYER(play);
    const auto* target = receiver->actor;
    if (!target || RiphunterFighter(play, FighterId(play, target)) != target) return;
    if (target == &player->actor) {
        dive.contacted = receiver == &player->cylinder.base || receiver == &player->shieldQuad.base;
    } else {
        // Field companions and both pilot companions register only their body cylinder as enemy AC.
        dive.contacted = receiver->shape == COLSHAPE_CYLINDER && !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE));
    }
}

static bool HookRecipient(PlayState* play, const Actor* target) {
    if (!target) return false;
    const u8 id = FighterId(play, target);
    if (id >= TESS_RECRUIT_COUNT || id == TESS_RECRUIT_NAVI || RiphunterFighter(play, id) != target ||
        target->freezeTimer || (target->flags & (ACTOR_FLAG_HOOKSHOT_ATTACHED | ACTOR_FLAG_ATTACHED_TO_ARROW)) ||
        (target->bgCheckFlags & BGCHECKFLAG_WATER) || !HookFloor(play, target->world.pos)) return false;
    // The walking party bodies step on floor rays and do not maintain Link's bgCheckFlags.
    if (id != TESS_RECRUIT_NONE) return true;
    const auto* player = GET_PLAYER(play);
    // Ordinary grounded boots also prime hoverBootsTimer. Actual hovering clears GROUND.
    return !target->parent && !player->knockbackType &&
           !(player->stateFlags1 & (PLAYER_STATE1_CARRYING_ACTOR | PLAYER_STATE1_FLOOR_DISABLED)) &&
           !(player->stateFlags2 & PLAYER_STATE2_GRABBED_BY_ENEMY) &&
           !(player->stateFlags3 & (PLAYER_STATE3_MIDAIR | PLAYER_STATE3_FLYING_WITH_HOOKSHOT)) &&
           (target->bgCheckFlags & BGCHECKFLAG_GROUND) && target->velocity.y <= 0.0f &&
           target->floorPoly && target->floorBgId == BGCHECK_SCENE &&
           std::fabs(target->world.pos.y - target->floorHeight) <= 1.0f;
}

static bool RaisedHeelContact(const EnWf* wolf, u32 frame) {
    return wolf->heelStrike && wolf->action == WOLFOS_ACTION_RAISED_HEEL && !wolf->actor.freezeTimer &&
           frame - wolf->affixClawFrame == 1u;
}

extern "C" bool Tesseract_CreatureDodgeAttackReaches(PlayState* play, const Collider* attack) {
    // These attacks require receiver-specific line, footprint, or reservation rules.
    for (const auto& segment : current.snareline.segments) {
        if (attack == &segment.shot.collider.base) return false;
    }
    if (attack == &current.motespun.shot.collider.base || attack == &current.returningTides.wave.collider.base) {
        return false;
    }
    if (!current.affix) return true;
    if (current.affix->id == TESS_CREATURE_GLASS_HALL) {
        for (const auto& shard : current.glassShards) {
            if (attack == &shard.shot.collider.base) return false;
        }
    }
    for (const auto& hazard : current.hazards) {
        if (attack == &hazard.collider.base) return false;
    }
    if (attack->actor->id == ACTOR_EN_WF) {
        const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
        if (attack == &wolf->colliderSpheres.base) {
            const auto affix = Tesseract_CreatureAffix(attack->actor);
            const u32 frame = play->gameplayFrames;
            if (affix == TESS_CREATURE_RAISED_HEEL &&
                (wolf->heelStrike || wolf->action == WOLFOS_ACTION_RAISED_HEEL)) {
                return RaisedHeelContact(wolf, frame) && CastOwnerActive(play, attack->actor) &&
                       FormationCombatLive(play) && WolfosSight(play, *attack->actor, GET_PLAYER(play)->actor);
            }
            if (affix == TESS_CREATURE_LAST_WATCH) {
                return CastOwnerActive(play, attack->actor) && FormationCombatLive(play) && !play->roomCtx.status &&
                       LastWatchSight(play, *attack->actor, GET_PLAYER(play)->actor);
            }
            if (affix == TESS_CREATURE_LOST_TRAIL) {
                return CastOwnerActive(play, attack->actor) && FormationCombatLive(play) && !play->roomCtx.status &&
                       WolfosSight(play, *attack->actor, GET_PLAYER(play)->actor);
            }
            return (affix != TESS_CREATURE_REARING || EnWf_RearingClawsFresh(wolf, frame)) &&
                   (affix != TESS_CREATURE_MOONSTRUCK || frame - wolf->affixClawFrame == 1u);
        }
    }
    return true;
}

namespace {
constexpr Vec3f HighPerchSite{ -112.0f, 200.0f, 300.0f };
constexpr Vec3f HighPerchStair{ -72.0f, 125.0f, 300.0f };
constexpr f32 HighPerchFlySpeed = 4.5f;
constexpr f32 HighPerchDropSpeed = 3.0f;
constexpr u8 HighPerchTellTicks = 18;
constexpr Color_RGBA8 HighPerchColor{ 255, 177, 100, 255 };

bool HighPerchLive(PlayState* play, const Actor* keese) {
    return play && keese && keese->id == ACTOR_EN_FIREFLY &&
           Tesseract_CreatureAffix(keese) == TESS_CREATURE_HIGH_PERCH && !play->roomCtx.status &&
           CastOwnerActive(play, keese) && FormationCombatLive(play) &&
           !keese->freezeTimer && !(keese->flags & ACTOR_FLAG_ATTACHED_TO_ARROW);
}

bool HighPerchFloor(PlayState* play, Vec3f point) {
    const f32 y = point.y;
    return SafeFloor(play, point, true) && std::fabs(point.y - y) <= 2.0f;
}

bool HighPerchPad(PlayState* play, const Vec3f& point) {
    if (!HighPerchFloor(play, point)) return false;
    for (s32 i = 0; i < 4; ++i) {
        if (!HighPerchFloor(play, Along(point, static_cast<s16>(i * 0x4000), 5.0f))) return false;
    }
    return true;
}

bool HighPerchPositionClear(PlayState* play, const Actor* keese, const Vec3f& point) {
    for (const auto category : { ACTORCAT_PLAYER, ACTORCAT_ENEMY, ACTORCAT_NPC, ACTORCAT_PROP, ACTORCAT_BG }) {
        for (const auto* other = play->actorCtx.actorLists[category].head; other; other = other->next) {
            if (other == keese || !other->update || (other->room >= 0 && other->room != keese->room) ||
                std::fabs(other->world.pos.y - point.y) > 30.0f) continue;
            const f32 clearance = 10.0f + std::max(12.0f, static_cast<f32>(other->colChkInfo.cylRadius));
            if (SQ(other->world.pos.x - point.x) + SQ(other->world.pos.z - point.z) < SQ(clearance)) return false;
        }
    }
    return true;
}

bool HighPerchSeated(PlayState* play, const Actor* keese) {
    return (keese->bgCheckFlags & (BGCHECKFLAG_GROUND_STRICT | BGCHECKFLAG_WALL | BGCHECKFLAG_CEILING |
                                  BGCHECKFLAG_WATER)) == BGCHECKFLAG_GROUND_STRICT &&
           keese->floorPoly && keese->floorBgId == BGCHECK_SCENE &&
           std::fabs(keese->world.pos.y - HighPerchSite.y) <= 1.0f &&
           SQ(keese->world.pos.x - HighPerchSite.x) + SQ(keese->world.pos.z - HighPerchSite.z) <= SQ(2.0f) &&
           HighPerchFloor(play, keese->world.pos);
}

// The checked flight segment encloses the native 10-unit background wall probe.
bool HighPerchFlightStepClear(PlayState* play, Vec3f from, Vec3f to) {
    from.y += 14.0f;
    to.y += 14.0f;
    const f32 radius = 10.0f + Math_Vec3f_DistXYZ(&from, &to) * 0.25f;
    for (const f32 fraction : { 0.25f, 0.75f }) {
        Vec3f sample{ from.x + (to.x - from.x) * fraction, from.y + (to.y - from.y) * fraction,
                      from.z + (to.z - from.z) * fraction };
        if (BgCheck_SphVsFirstPoly(&play->colCtx, &sample, radius)) return false;
    }
    return true;
}

void LeaveHighPerch(PlayState* play) {
    auto& perch = current.highPerch;
    perch = {};
    perch.retryAt = play->gameplayFrames + 48u;
    current.hazards[0] = {};
}

Vec3f HighPerchMuzzle(const Actor& keese) {
    auto point = keese.world.pos;
    point.y += 38.0f;
    return point;
}

s16 HighPerchAim(PlayState* play, const Actor& keese, Vec3f& step) {
    const auto* player = GET_PLAYER(play);
    const auto& lead = player->actor;
    const f32 vertical = keese.world.pos.y - lead.world.pos.y;
    if (vertical < 38.0f || vertical > 96.0f || !(lead.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        player->cylinder.dim.height < 16 || !HighPerchFloor(play, lead.world.pos)) return 0;
    auto start = HighPerchMuzzle(keese);
    auto aim = lead.world.pos;
    const auto& body = player->cylinder.dim;
    aim.y += static_cast<f32>(body.yShift) + std::min(31.0f, static_cast<f32>(body.height) * 0.55f);
    const f32 range = Math_Vec3f_DistXZ(&start, &aim);
    if (range < 75.0f || range > 155.0f || !CreatureCueVisible(play, start, 2.0f) ||
        !ClearLine(play, play->view.eye, start)) return 0;
    const auto life = static_cast<s16>(std::ceil(Math_Vec3f_DistXYZ(&start, &aim) / 16.0f));
    const f32 fraction = 1.0f / static_cast<f32>(life);
    step = { (aim.x - start.x) * fraction, (aim.y - start.y) * fraction, (aim.z - start.z) * fraction };
    for (s16 tick = 0; tick < life; ++tick) {
        const Vec3f next{ start.x + step.x, start.y + step.y, start.z + step.z };
        if (!NeedleStepClear(play, start, next)) return 0;
        start = next;
    }
    return life;
}

void TickHighPerchShot(PlayState* play, Actor* actor) {
    auto& perch = current.highPerch;
    auto& shot = current.hazards[0];
    const u32 frame = play->gameplayFrames;
    if (shot.registered) {
        const auto flags = shot.collider.base.atFlags;
        shot.registered = false;
        if ((flags & (AT_HIT | AT_BOUNCED)) || shot.accepted || frame - perch.dartFrame != 1u) shot.ticks = 0;
    }
    if (shot.ticks) {
        const auto& step = perch.dartStep;
        const Vec3f next{ shot.point.x + step.x, shot.point.y + step.y, shot.point.z + step.z };
        if (!NeedleStepClear(play, shot.point, next)) {
            shot.ticks = 0;
            return;
        }
        perch.dartFrom = shot.point;
        perch.dartFrame = frame;
        shot.point = next;
        --shot.ticks;
        shot.collider.dim.yShift = -NeedleHalfHeight;
        Strike(play, shot, NeedleRadius, 2 * NeedleHalfHeight, 4, true);
        if (shot.registered) Mark(play, next, HighPerchColor);
        else shot.ticks = 0;
        return;
    }
    if (static_cast<s32>(frame - perch.nextShot) < 0) return;
    Vec3f step{};
    const s16 life = HighPerchAim(play, *actor, step);
    if (!life) {
        perch.tell = 0;
        return;
    }
    auto muzzle = HighPerchMuzzle(*actor);
    if (perch.tell == 0) {
        Audio_PlayActorSound2(actor, NA_SE_EN_FFLY_ATTACK);
        Tesseract_CreatureTell(play, actor);
    }
    if (perch.tell % 3u == 0) Mark(play, muzzle, HighPerchColor);
    if (++perch.tell < HighPerchTellTicks) return;
    perch.tell = 0;
    perch.nextShot = frame + 58u;
    auto aim = GET_PLAYER(play)->actor.world.pos;
    if (StartHazard(play, actor, shot, muzzle, Math_Vec3f_Yaw(&muzzle, &aim), life)) {
        perch.dartStep = step;
        Audio_PlayActorSound2(actor, NA_SE_IT_ARROW_SHOT);
    }
}

bool HighPerchDartContact(PlayState* play, const Collider* attack, const Collider* receiver) {
    auto& shot = current.hazards[0];
    const auto& perch = current.highPerch;
    if (!HighPerchLive(play, attack->actor) || perch.phase != HighPerchPhase::Seated || !shot.registered ||
        play->gameplayFrames - perch.dartFrame != 1u || !HighPerchSeated(play, attack->actor) ||
        !NeedleStepClear(play, perch.dartFrom, shot.point)) return false;
    const auto* player = GET_PLAYER(play);
    if (receiver != &player->cylinder.base && receiver != &player->shieldQuad.base) return false;
    if (receiver->actor != &player->actor ||
        !ClearLine(play, shot.point, player->actor.focus.pos)) return false;
    // Both shapes on the same target remain eligible for the native shield/body decision.
    shot.accepted = true;
    return true;
}
} // namespace

extern "C" bool Tesseract_StartKeeseHighPerch(PlayState* play, Actor* keese) {
    if (!HighPerchLive(play, keese)) return false;
    auto& perch = current.highPerch;
    if (perch.phase != HighPerchPhase::Ready || static_cast<s32>(play->gameplayFrames - perch.retryAt) < 0) {
        return false;
    }
    const auto& lead = GET_PLAYER(play)->actor;
    if (std::fabs(lead.world.pos.x) > 150.0f || lead.world.pos.z < 150.0f || lead.world.pos.z > 470.0f ||
        !HighPerchPad(play, HighPerchSite) || !HighPerchPad(play, HighPerchStair) ||
        !HighPerchPositionClear(play, keese, HighPerchSite)) return false;
    auto from = keese->world.pos;
    from.y += 14.0f;
    auto to = HighPerchSite;
    to.y += 14.0f;
    if (!ClearLine(play, from, to)) return false;
    perch.phase = HighPerchPhase::Approaching;
    perch.started = play->gameplayFrames;
    return true;
}

extern "C" TesseractKeesePerchMotion Tesseract_KeeseHighPerchStep(PlayState* play, Actor* keese, Vec3f* goal,
                                                                f32* speed) {
    auto& perch = current.highPerch;
    if (!HighPerchLive(play, keese)) {
        LeaveHighPerch(play);
        return TESS_KEESE_PERCH_LEAVE;
    }
    const u32 frame = play->gameplayFrames;
    const bool seated = HighPerchSeated(play, keese);
    if (perch.phase == HighPerchPhase::Approaching && seated) {
        perch.phase = HighPerchPhase::Seated;
        perch.nextShot = frame + 8u;
    }
    if (perch.phase == HighPerchPhase::Seated && seated) {
        auto site = HighPerchSite;
        if (Actor_WorldDistXZToPoint(&GET_PLAYER(play)->actor, &site) <= 225.0f) {
            if (frame - perch.observed != 1u) perch.tell = 0;
            perch.observed = frame;
            TickHighPerchShot(play, keese);
            return TESS_KEESE_PERCH_HOLD;
        }
    }
    if (perch.phase == HighPerchPhase::Approaching && frame - perch.started < 140u &&
        !(keese->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_CEILING))) {
        auto from = keese->world.pos;
        auto to = HighPerchSite;
        to.y -= 0.5f;
        const f32 distance = Math_Vec3f_DistXYZ(&from, &to);
        const f32 stepScale = static_cast<f32>(R_UPDATE_RATE) * 0.5f;
        if (stepScale > 0.0f && distance > 0.05f) {
            *speed = std::min(HighPerchFlySpeed, distance / stepScale);
            const f32 fraction = *speed * stepScale / distance;
            const Vec3f next{ from.x + (to.x - from.x) * fraction, from.y + (to.y - from.y) * fraction,
                              from.z + (to.z - from.z) * fraction };
            if (HighPerchFlightStepClear(play, from, next) && HighPerchPositionClear(play, keese, HighPerchSite)) {
                *goal = to;
                return TESS_KEESE_PERCH_FLY;
            }
        }
    }
    LeaveHighPerch(play);
    return TESS_KEESE_PERCH_LEAVE;
}

extern "C" void Tesseract_InterruptKeeseHighPerch(PlayState* play, Actor* keese, bool stunned) {
    auto& perch = current.highPerch;
    if (perch.phase != HighPerchPhase::Approaching && perch.phase != HighPerchPhase::Seated) return;
    if (stunned && perch.phase == HighPerchPhase::Seated && HighPerchLive(play, keese) &&
        HighPerchSeated(play, keese) && HighPerchPad(play, HighPerchStair) &&
        HighPerchPositionClear(play, keese, HighPerchStair)) {
        perch.phase = HighPerchPhase::Dropping;
        perch.started = play->gameplayFrames;
        current.hazards[0] = {};
        return;
    }
    LeaveHighPerch(play);
}

extern "C" bool Tesseract_KeeseHighPerchDrop(PlayState* play, Actor* keese, s16* yaw, f32* speed) {
    auto& perch = current.highPerch;
    if (keese != current.members[0].actor || perch.phase != HighPerchPhase::Dropping) return false;
    auto from = keese->world.pos;
    auto landing = HighPerchStair;
    landing.y = from.y;
    const f32 distance = Math_Vec3f_DistXZ(&from, &landing);
    *speed = 0.0f;
    *yaw = keese->world.rot.y;
    if ((keese->bgCheckFlags & BGCHECKFLAG_GROUND_STRICT) &&
        std::fabs(keese->world.pos.y - HighPerchStair.y) <= 2.0f && distance <= 3.0f &&
        HighPerchFloor(play, keese->world.pos)) {
        perch.phase = HighPerchPhase::Spent;
        Tesseract_CreatureTell(play, keese);
        return true;
    }
    const f32 stepScale = static_cast<f32>(R_UPDATE_RATE) * 0.5f;
    if (!HighPerchLive(play, keese) || !HighPerchPad(play, HighPerchStair) ||
        !HighPerchPositionClear(play, keese, HighPerchStair) || stepScale <= 0.0f ||
        play->gameplayFrames - perch.started >= 32u ||
        (keese->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_CEILING))) {
        perch.phase = HighPerchPhase::Spent;
        return true;
    }
    if (distance <= 0.5f) return true;
    *yaw = Math_Vec3f_Yaw(&from, &landing);
    const f32 travel = std::min(HighPerchDropSpeed * stepScale, distance);
    auto next = Along(from, *yaw, travel);
    next.y += std::max(keese->velocity.y + keese->gravity, keese->minVelocityY) * stepScale;
    if (HighPerchFlightStepClear(play, from, next)) *speed = travel / stepScale;
    else perch.phase = HighPerchPhase::Spent;
    return true;
}

extern "C" bool Tesseract_CreatureHazardReaches(const Collider* attack, const Collider* receiver) {
    const Actor* target = receiver->actor;
    if (current.affix && current.affix->id == TESS_CREATURE_HIGH_PERCH &&
        attack == &current.hazards[0].collider.base) return HighPerchDartContact(gPlayState, attack, receiver);
    if (attack && attack->actor && attack->actor->id == ACTOR_EN_ARROW) {
        const auto& arrow = *reinterpret_cast<const EnArrow*>(attack->actor);
        if (arrow.tesseractMirrorCaster && attack == &arrow.collider.base) {
            auto* play = gPlayState;
            if (!play) return false;
            const auto* player = GET_PLAYER(play);
            return target == arrow.tesseractMirrorCaster && target == &player->actor &&
                   arrow.actor.room == play->roomCtx.curRoom.num && !play->roomCtx.status &&
                   FormationCombatLive(play) &&
                   (receiver == &player->cylinder.base || receiver == &player->shieldQuad.base);
        }
    }
    auto& line = current.snareline;
    for (auto& segment : line.segments) {
        if (attack != &segment.shot.collider.base) continue;
        auto* play = gPlayState;
        if (!target || !line.owner || line.owner != attack->actor || !line.snapped ||
            line.warnings != 28 || !line.drawn || !segment.shot.registered ||
            !SnarelineLive(play, line.owner) || play->gameplayFrames - line.frame != 1u ||
            reinterpret_cast<EnWf*>(line.owner)->action != WOLFOS_ACTION_AFFIX ||
            !ClearLine(play, segment.shot.point, target->focus.pos)) return false;
        const auto* player = GET_PLAYER(play);
        const bool shield = receiver == &player->shieldQuad.base;
        if (target == &player->actor && receiver != &player->cylinder.base && !shield) return false;
        const u8 fighter = FighterId(play, target);
        if (fighter >= TESS_RECRUIT_COUNT || RiphunterFighter(play, fighter) != target) return false;
        // A late shield can supersede Link's body even on a segment reserved by a peer.
        // Keep that peer's local body receipt and reservation intact.
        if (shield) {
            if (line.shield) return false;
            line.shield = true;
            if (segment.fighter == TESS_RECRUIT_COUNT) segment.fighter = fighter;
            return true;
        }
        if ((target == &player->actor && line.shield) || segment.fighter != TESS_RECRUIT_COUNT) return false;
        // Reserve on the first body overlap, even if a ward intercepts it.
        for (const auto& other : line.segments) {
            if (other.fighter == fighter) return false;
        }
        segment.fighter = fighter;
        return true;
    }
    const auto& tides = current.returningTides;
    if (attack == &tides.wave.collider.base) {
        auto* play = gPlayState;
        if (!tides.wave.registered || !ReturningTidesLive(play, attack->actor) ||
            play->gameplayFrames - tides.registeredFrame != 1u) return false;
        const auto* player = GET_PLAYER(play);
        if (target != &player->actor || player->invincibilityTimer ||
            std::fabs(target->world.pos.y - tides.wave.point.y) >= 18.0f) return false;
        auto origin = tides.wave.point;
        origin.y += 20.0f;
        // A body checked after the shield must not replace its reciprocal AT record.
        return (receiver == &player->shieldQuad.base ||
                (receiver == &player->cylinder.base && !(attack->atFlags & AT_BOUNCED))) &&
               ClearLine(play, origin, target->focus.pos);
    }
    // Observe real overlap before a ward, shield or later receiver can replace the native AT record.
    NoteStingerDiveContact(gPlayState, attack, receiver);
    auto& mote = current.motespun;
    if (attack == &mote.shot.collider.base) {
        auto* play = gPlayState;
        auto* owner = attack->actor;
        if (!target || !mote.shot.registered || !mote.drawn || mote.shownBefore + 1 < MotespunWarningTicks ||
            !MotespunLive(play, owner) ||
            play->gameplayFrames - mote.frame != 1u || !Tesseract_WolfosInterruptibleCast(owner)) return false;
        auto center = owner->world.pos;
        center.y += 24.0f;
        const auto& point = mote.shot.point;
        if (!MoteClear(play, center, point, point) || !ClearLine(play, point, target->focus.pos) ||
            RiphunterFighter(play, FighterId(play, target)) != target) return false;
        const auto* player = GET_PLAYER(play);
        if (target == &player->actor && receiver != &player->cylinder.base &&
            receiver != &player->shieldQuad.base) return false;
        // Reserve before native arbitration, including a simultaneous shield and body overlap.
        if (mote.contact) return mote.contact == target;
        mote.contact = target;
        return true;
    }
    if (attack && current.affix && current.affix->id == TESS_CREATURE_GLASS_HALL) {
        for (auto& shard : current.glassShards) {
            if (attack != &shard.shot.collider.base) continue;
            auto* play = gPlayState;
            if (!shard.shot.registered || !target || !CastOwnerActive(play, attack->actor)) return false;
            const auto* player = GET_PLAYER(play);
            if (target == &player->actor && receiver != &player->cylinder.base &&
                receiver != &player->shieldQuad.base) return false;
            const u8 fighter = FighterId(play, target);
            if (fighter >= TESS_RECRUIT_COUNT || RiphunterFighter(play, fighter) != target ||
                !ClearLine(play, shard.shot.point, target->focus.pos)) return false;
            // One shard per fighter per ring. Let the same shard reach both shield and body for native arbitration.
            if (shard.fighter != TESS_RECRUIT_COUNT) return shard.fighter == fighter;
            for (const auto& other : current.glassShards) {
                if (other.fighter == fighter) return false;
            }
            shard.fighter = fighter;
            return true;
        }
    }
    if (gPlayState && attack && attack->actor && attack->actor->id == ACTOR_EN_WF) {
        const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
        const auto affix = Tesseract_CreatureAffix(attack->actor);
        const u32 frame = gPlayState->gameplayFrames;
        // Claws registered on the last visible update still need a clear path at contact.
        if (affix == TESS_CREATURE_RAISED_HEEL && attack == &wolf->colliderSpheres.base &&
            (wolf->heelStrike || wolf->action == WOLFOS_ACTION_RAISED_HEEL)) {
            return target && RaisedHeelContact(wolf, frame) && CastOwnerActive(gPlayState, attack->actor) &&
                   FormationCombatLive(gPlayState) && WolfosSight(gPlayState, *attack->actor, *target);
        }
        if (affix == TESS_CREATURE_LAST_WATCH && attack == &wolf->colliderSpheres.base) {
            auto* play = gPlayState;
            return target && CastOwnerActive(play, attack->actor) && FormationCombatLive(play) &&
                   !play->roomCtx.status && LastWatchSight(play, *attack->actor, GET_PLAYER(play)->actor) &&
                   (target == &GET_PLAYER(play)->actor || LastWatchSight(play, *attack->actor, *target));
        }
        if (affix == TESS_CREATURE_LOST_TRAIL && attack == &wolf->colliderSpheres.base) {
            auto* play = gPlayState;
            return target && CastOwnerActive(play, attack->actor) && FormationCombatLive(play) &&
                   !play->roomCtx.status && WolfosSight(play, *attack->actor, GET_PLAYER(play)->actor) &&
                   (target == &GET_PLAYER(play)->actor || WolfosSight(play, *attack->actor, *target));
        }
        if (attack == &wolf->colliderSpheres.base &&
            ((affix == TESS_CREATURE_REARING && !EnWf_RearingClawsFresh(wolf, frame)) ||
             (affix == TESS_CREATURE_MOONSTRUCK && frame - wolf->affixClawFrame != 1u))) {
            return false;
        }
    }
    if (current.chaser.tracking && target == current.chaser.target && attack && (attack->atFlags & AT_TYPE_ENEMY) &&
        Tesseract_CreatureAffix(attack->actor) == TESS_CREATURE_CHASER) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(attack->actor);
        if (attack == &wolf.colliderSpheres.base && wolf.slashStatus > 0) current.chaser.tracking = false;
    }
    const bool fallenCrown = current.affix && current.affix->id == TESS_CREATURE_FALLEN_CROWN;
    const bool shadowSpot = Tesseract_CreatureShadowSpot(attack);
    if (attack && current.affix && (IsCreatureCast(current.affix->id) || fallenCrown || shadowSpot)) {
        for (const auto& hazard : current.hazards) {
            if (attack != &hazard.collider.base) continue;
            // Keep the stock shield/body arbitration for the same receiver; do not hit a second fighter.
            auto* play = gPlayState;
            const bool active = fallenCrown ? FallenCrownPulseLive(play, attack->actor)
                                            : CastOwnerActive(play, attack->actor);
            if (!hazard.registered || !target || !active ||
                RiphunterFighter(play, FighterId(play, target)) != target ||
                ((attack->atFlags & (AT_HIT | AT_BOUNCED)) && attack->at != target)) return false;
            if (shadowSpot) {
                if (!FormationCombatLive(play) || play->roomCtx.status) return false;
                const auto* player = GET_PLAYER(play);
                if (target == &player->actor && receiver != &player->cylinder.base &&
                    receiver != &player->shieldQuad.base) return false;
                auto origin = hazard.point;
                origin.y += 8.0f;
                const f32 dx = origin.x - target->world.pos.x;
                const f32 dz = origin.z - target->world.pos.z;
                return dx * dx + dz * dz <= hazard.radiusLimit * hazard.radiusLimit &&
                       ClearLine(play, origin, target->focus.pos);
            }
            if (current.affix->id == TESS_CREATURE_BURIED_HOOK &&
                (play->gameplayFrames - current.buriedHook.flightFrame != 1u || !HookLive(play, attack->actor) ||
                 !HookStepClear(play, current.buriedHook.prior, hazard.point) ||
                 !ClearLine(play, HookMuzzle(*attack->actor), hazard.point))) {
                current.hazards[0].ticks = 0;
                return false;
            }
            if (current.affix->id == TESS_CREATURE_BURIED_HOOK && !HookRecipient(play, target)) return false;
            if (current.affix->id == TESS_CREATURE_SAFE_SHORE &&
                (!ShoreLive(play) || play->gameplayFrames - current.shallows.dartFrame != 1u ||
                 !NeedleStepClear(play, current.shallows.dartFrom, hazard.point, 10))) return false;
            if (current.affix->id == TESS_CREATURE_CROSSFIRE &&
                (play->gameplayFrames - current.crossfireFlightFrame != 1u || play->roomCtx.status ||
                 !FormationCombatLive(play) ||
                 !CrossfireStepClear(play, attack->actor, current.crossfireStep, hazard.point))) {
                current.hazards[0].ticks = 0;
                return false;
            }
            if ((IsThreadCast(current.affix->id) || current.affix->id == TESS_CREATURE_BURIED_HOOK ||
                 fallenCrown) && !(receiver->acFlags & AC_HARD)) {
                if (receiver->acFlags & AC_NO_DAMAGE) return false;
                // Link's shield can still stop the tether while his body cannot take a native hit.
                const auto* player = GET_PLAYER(play);
                if (target == &player->actor &&
                    (player->unk_A87 || player->invincibilityTimer || player->csAction ||
                     (player->stateFlags1 & PLAYER_STATE1_DAMAGED) ||
                     (player->meleeWeaponQuads[0].base.atFlags & AT_HIT) ||
                     (player->meleeWeaponQuads[1].base.atFlags & AT_HIT))) return false;
            }
            if (current.affix->id == TESS_CREATURE_DRUM_NEEDLE && hazard.radiusLimit) {
                // The marked floor footprint is exact, even if a receiver's cylinder overhangs it.
                auto origin = hazard.point;
                origin.y += 12.0f;
                auto floor = target->world.pos;
                return std::hypot(floor.x - origin.x, floor.z - origin.z) <= DrumPulseRadius &&
                       std::fabs(floor.y - hazard.point.y) <= 12.0f && SafeFloor(play, floor, true) &&
                       std::fabs(floor.y - hazard.point.y) <= 5.0f && ClearLine(play, origin, target->focus.pos);
            }
            const auto origin = IsSonicPulseCast(current.affix->id) || fallenCrown
                                    ? SonicPulseOrigin(*attack->actor, hazard.point, current.affix->id)
                                    : hazard.point;
            if (!ClearLine(play, origin, target->focus.pos)) return false;
            if (current.affix->id == TESS_CREATURE_CROSSFIRE || current.affix->id == TESS_CREATURE_BURIED_HOOK ||
                current.affix->id == TESS_CREATURE_SAFE_SHORE || Tesseract_CreatureHoardedFire(attack)) {
                const auto* player = GET_PLAYER(play);
                if (target == &player->actor && receiver != &player->cylinder.base &&
                    receiver != &player->shieldQuad.base) return false;
                // A ward can intercept before AT_HIT. Retire this shot even then, keeping shield arbitration.
                auto& bolt = current.hazards[0];
                const u8 fighter = FighterId(play, target);
                if (bolt.sparkTarget != TESS_RECRUIT_COUNT) return bolt.sparkTarget == fighter;
                bolt.sparkTarget = fighter;
                bolt.ticks = 0;
            }
            return true;
        }
    }
    if (Tesseract_CreatureIceBolt(attack)) {
        return target && ClearLine(gPlayState, current.hazards[0].point, target->focus.pos);
    }
    if (!Tesseract_CreatureLightRing(attack)) return true;
    if (!target) return false;
    const auto& hazard = current.hazards[0];
    const float x = target->world.pos.x - hazard.point.x;
    const float z = target->world.pos.z - hazard.point.z;
    const float outer = hazard.collider.dim.radius;
    const float inner = std::max(0.0f, outer - 17.0f);
    return x * x + z * z >= inner * inner && x * x + z * z <= outer * outer;
}

static void DropRockGarden(PlayState* play, Actor* wolf);

extern "C" void Tesseract_CreatureLowHealthHit(PlayState* play, Actor* actor, u8 previousHealth) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if ((affix != TESS_CREATURE_WRATHFUL && affix != TESS_CREATURE_PANICKED && affix != TESS_CREATURE_BEACON &&
         affix != TESS_CREATURE_ROCK_GARDEN) || !InRoom(play, *current.room)) return;

    const u8 half = current.members[0].maxHealth / 2;
    if (previousHealth <= half || actor->colChkInfo.health > half ||
        (affix == TESS_CREATURE_PANICKED && current.lowHealthUntil)) return;
    if (affix == TESS_CREATURE_ROCK_GARDEN) {
        if (!current.rockGardenSpent) {
            current.rockGardenSpent = true;
            DropRockGarden(play, actor);
        }
        return;
    }
    if (affix == TESS_CREATURE_BEACON) {
        SendBeacon(play, actor);
        return;
    }
    current.lowHealthUntil = play->gameplayFrames + LowHealthWindow;
    Tesseract_CreatureTell(play, actor);
    DefenseSparks(play, actor, affix == TESS_CREATURE_WRATHFUL ? WrathfulTell : PanickedTell);
    if (affix == TESS_CREATURE_WRATHFUL) Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
}

extern "C" void Tesseract_ApplyCreaturePressureArmor(PlayState* play, Actor* actor) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (!current.room || !InRoom(play, *current.room) || actor->colChkInfo.damage <= 1) return;

    const u32 age = play->gameplayFrames - current.hardenedFrom;
    int armor = 0;
    if (affix == TESS_CREATURE_HARDENED && current.hasHardened && age > 0 && age <= HardenedArmorTicks) {
        armor = HardenedArmorStrength;
    } else if (affix == TESS_CREATURE_UNRAVELING) {
        armor = UnravelingArmorLayers - current.unravelingLayersLost;
    }
    actor->colChkInfo.damage = static_cast<u8>(std::max(1, actor->colChkInfo.damage - armor));
}

extern "C" void Tesseract_RecordCreatureArmorStagger(PlayState* play, Actor* actor, u8 previousHealth, bool singleHit) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (!current.room || !InRoom(play, *current.room)) return;

    if (affix == TESS_CREATURE_HARDENED && singleHit &&
        previousHealth - actor->colChkInfo.health >= HardenedArmorThreshold) {
        current.hasHardened = true;
        current.hardenedFrom = play->gameplayFrames;
        Tesseract_CreatureTell(play, actor);
        DefenseSparks(play, actor, { 215, 189, 124, 255 });
    } else if (affix == TESS_CREATURE_UNRAVELING && current.unravelingLayersLost < UnravelingArmorLayers) {
        ++current.unravelingLayersLost;
        Tesseract_CreatureTell(play, actor);
        DefenseSparks(play, actor, { 204, 157, 113, 255 });
    }
}

static bool MixedCreatureSlash(PlayState* play, const Collider* attack, const Actor* target,
                               TesseractCreatureAffix id) {
    const bool oath = id == TESS_CREATURE_BURNING_OATH && current.burningOath;
    if ((!oath && id != TESS_CREATURE_CINDERING && id != TESS_CREATURE_PENUMBRA) ||
        !(attack->atFlags & AT_TYPE_ENEMY) || (attack->atFlags & AT_BOUNCED) ||
        !current.room || !InRoom(play, *current.room) || FighterId(play, target) >= TESS_RECRUIT_COUNT) return false;
    const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
    if (attack != &wolf->colliderSpheres.base || wolf->action != WOLFOS_ACTION_SLASH) return false;
    return oath || id == TESS_CREATURE_CINDERING ||
           (wolf->affixFlankSlash && Tesseract_CreatureFlank(attack->actor, target));
}

extern "C" bool Tesseract_CreatureMixedSlash(PlayState* play, const Collider* attack, const Actor* target) {
    return attack && attack->actor && target &&
           MixedCreatureSlash(play, attack, target, Tesseract_CreatureAffix(attack->actor));
}

void TesseractGear::ClearLanternWatch() {
    current.lanternWatch = {};
}

extern "C" void Tesseract_LanternWatchReveal(PlayState* play, Actor* actor) {
    if (!play || !actor || actor->id != ACTOR_EN_WF || !CastOwnerActive(play, actor) ||
        !FormationCombatLive(play) || play->roomCtx.status) return;
    const auto id = Tesseract_CreatureAffix(actor);
    const u32 copy = TesseractGear::WornLanternWatchCopy();
    if (!copy) return;
    auto& grant = current.lanternWatch;
    if (id != TESS_CREATURE_FADING_FOOTPRINTS) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
        if ((id != TESS_CREATURE_LANTERN_FLARE && id != TESS_CREATURE_LAST_LANTERN) ||
            !wolf.lanternBroken || !wolf.cloakRevealed || wolf.lanternHitFrame != play->gameplayFrames ||
            copy != grant.pendingCopy) return;
    }
    grant = { 0, copy, play->gameplayFrames };
}

static int LanternWatchResistance(PlayState* play, u8 fighter, u8 type) {
    const auto& grant = current.lanternWatch;
    if (fighter != TESS_RECRUIT_NONE || type != TESS_AFFINITY_SHADOW || !grant.copy ||
        grant.frame == play->gameplayFrames || play->gameplayFrames - grant.frame > TesseractGear::LanternWatchFrames ||
        grant.copy != TesseractGear::WornLanternWatchCopy() || !current.room || !InRoom(play, *current.room) ||
        !FormationCombatLive(play) || !Tesseract_FieldActive(play) || Tesseract_TrialRunning()) return 0;
    return TesseractGear::LanternWatchPoints;
}

static f32 CreatureElementDamage(PlayState* play, const Collider* attack, Actor* target, f32 damage,
                                 f32* steadyDamage, u8 type, f32 element, bool pureSpell) {
    const u8 fighter = FighterId(play, target);
    if (fighter >= TESS_RECRUIT_COUNT) return damage;
    TesseractFighterSheet sheet{};
    Tesseract_GetFighterSheet(fighter, &sheet);
    const int summit = type == TESS_AFFINITY_FIRE ? TesseractGear::SummitResistance(play, fighter, *target) : 0;
    const int bell = pureSpell && type == TESS_AFFINITY_LIGHT
                         ? Tesseract_WardingBellResistance(play, fighter, target) : 0;
    const int breakwater = Tesseract_BreakwaterResistance(play, fighter, target, type);
    const int mixture = Tesseract_MixtureResistance(play, fighter, target, type);
    const int resistance = sheet.effective[type] + sheet.effective[TESS_AFFINITY_MAGIC] + summit + bell + breakwater +
                           LanternWatchResistance(play, fighter, type) +
                           Tesseract_CircleGuardResistance(play, fighter, target) +
                           Tesseract_LightReturnsResistance(play, fighter, target) +
                           Tesseract_WatchfulFriendResistance(play, fighter, target) +
                           Tesseract_RuneplatedResistance(play, fighter, target) +
                           Tesseract_WardensAnswerResistance(play, fighter, target, attack) +
                           Tesseract_GuardedThoughtResistance(play, fighter, target);
    if (pureSpell) element = Tesseract_FieldGuardDamage(play, attack, target, damage);
    // A one-point Fire rider may be fully resisted without canceling the physical strike.
    const auto resist = [element, pureSpell](int points, f32* guarded) {
        const int applied = std::clamp(points, -50, 75);
        return !pureSpell && element == 1.0f ? std::round((100 - applied) / 100.0f)
                                             : Tesseract_ResistDamageWithSteady(element, applied, guarded);
    };
    const float adjusted = resist(resistance + mixture, pureSpell ? steadyDamage : nullptr);
    if (mixture && element > 0.0f) {
        f32 guardedWithoutMixture = 0.0f;
        const bool guardedSpell = pureSpell && steadyDamage && *steadyDamage > 0.0f;
        const f32 withoutMixture = resist(resistance, guardedSpell ? &guardedWithoutMixture : nullptr);
        const bool helped = guardedSpell ? guardedWithoutMixture > *steadyDamage : withoutMixture > adjusted;
        if (helped) Tesseract_NoteMixtureProtection(play, fighter, target, type, attack);
    }
    if (fighter == TESS_RECRUIT_NABOORU && adjusted > 0.0f) {
        Tesseract_RuneplatedElement(play, target, attack, pureSpell ? 0 : static_cast<u8>(damage));
    }
    if (pureSpell) return adjusted;
    if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += adjusted;
    return damage + adjusted;
}

extern "C" f32 Tesseract_CreatureAttackDamage(PlayState* play, const Collider* attack, Actor* target, f32 damage,
                                               f32* steadyDamage) {
    if (!(attack->atFlags & AT_TYPE_ENEMY) || (attack->atFlags & AT_BOUNCED)) return damage;
    const bool firstStrike = current.firstStrike == FirstPackStrike::Pending ||
        (current.firstStrike == FirstPackStrike::Packmate && current.firstStrikeFrame == play->gameplayFrames);
    if (firstStrike && damage > 0.0f &&
        PackAffix(play) == TESS_CREATURE_COMPETITIVE) {
        auto* member = Find(attack->actor);
        auto* player = GET_PLAYER(play);
        if (member && LivePackMember(*member) && player &&
            attack == &reinterpret_cast<const EnWf*>(attack->actor)->colliderSpheres.base &&
            FighterId(play, target) < TESS_RECRUIT_COUNT &&
            (target != &player->actor || (player->invincibilityTimer == 0 &&
                                          !(player->stateFlags1 & PLAYER_STATE1_DAMAGED) && !Player_InCsMode(play)))) {
            current.firstStrike = member == &current.members[0] ? FirstPackStrike::Resolved : FirstPackStrike::Packmate;
            current.firstStrikeFrame = play->gameplayFrames;
        }
    }
    const auto id = Tesseract_CreatureAffix(attack->actor);
    if (id == TESS_CREATURE_WRATHFUL && damage > 0.0f && LowHealthActive(play) && InRoom(play, *current.room)) {
        const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
        if (attack == &wolf->colliderSpheres.base && wolf->action == WOLFOS_ACTION_SLASH &&
            FighterId(play, target) < TESS_RECRUIT_COUNT) {
            constexpr f32 WrathfulDamage = 2.0f;
            if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += WrathfulDamage;
            return damage + WrathfulDamage;
        }
    }
    if (id == TESS_CREATURE_UNSPENT_WRATH && damage > 0.0f && CastOwnerActive(play, attack->actor)) {
        const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
        const f32 bonus = UnspentWrathBonus(play);
        if (bonus > 0.0f && attack == &wolf->colliderSpheres.base && wolf->action == WOLFOS_ACTION_SLASH &&
            wolf->slashStatus > 0 && FighterId(play, target) < TESS_RECRUIT_COUNT) {
            if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += bonus;
            return damage + bonus;
        }
    }
    if (Tesseract_CreatureShadowSpot(attack)) {
        if (!CastOwnerActive(play, attack->actor) || !current.hazards[0].registered) return 0.0f;
        return CreatureElementDamage(play, attack, target, damage, steadyDamage, TESS_AFFINITY_SHADOW, damage, true);
    }
    const bool ring = Tesseract_CreatureLightRing(attack);
    const bool bolt = id == TESS_CREATURE_ICE_LENS && Tesseract_CreatureIceBolt(attack);
    if (bolt && InRoom(play, *current.room)) {
        const u8 fighter = FighterId(play, target);
        TesseractFighterSheet sheet{};
        if (fighter >= TESS_RECRUIT_COUNT || !Tesseract_GetFighterSheet(fighter, &sheet)) return damage;
        const int resist = std::clamp(sheet.effective[TESS_AFFINITY_ICE] + sheet.effective[TESS_AFFINITY_MAGIC] +
                                          Tesseract_CircleGuardResistance(play, fighter, target) +
                                          Tesseract_LightReturnsResistance(play, fighter, target) +
                                          Tesseract_WatchfulFriendResistance(play, fighter, target) +
                                          Tesseract_RuneplatedResistance(play, fighter, target) +
                                          Tesseract_WardensAnswerResistance(play, fighter, target, attack) +
                                          Tesseract_GuardedThoughtResistance(play, fighter, target), -50, 75);
        const float element = Tesseract_FieldGuardDamage(play, attack, target, 5.0f);
        if (fighter == TESS_RECRUIT_NABOORU && element > 0.0f) Tesseract_RuneplatedElement(play, target, attack, 0);
        return Tesseract_ResistDamageWithSteady(element, resist, steadyDamage);
    }
    const bool spark = Tesseract_CreatureHoardedFire(attack);
    if (spark) {
        auto& shot = current.hazards[0];
        const auto& info = shot.collider.info;
        const auto* receiver = info.atHit;
        const auto* hit = info.atHitInfo;
        if (shot.accepted || damage <= 0.0f || !(attack->atFlags & AT_HIT) || attack->at != target ||
            !receiver || receiver->actor != target || receiver->ac != attack->actor ||
            !(receiver->acFlags & AC_HIT) || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
            !hit || hit->acHit != attack || hit->acHitInfo != &info ||
            (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
            !CastOwnerActive(play, attack->actor) || RiphunterFighter(play, shot.sparkTarget) != target) return damage;
        shot.accepted = true;
        const auto& aim = shot.sparkAim;
        if (aim.watchtowerCopy && aim.target == target && aim.fighter == shot.sparkTarget &&
            play->gameplayFrames - shot.sparkReleaseFrame < TesseractGear::WatchtowerTicks &&
            aim.watchtowerCopy == TesseractGear::WornWatchtowerCopy()) {
            // The Fire rider is added after the physical guard.
            constexpr f32 guard = TesseractGear::WatchtowerPhysicalGuard;
            damage = std::max(0.0f, damage - guard);
            if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage = std::max(0.0f, *steadyDamage - guard);
        }
    } else if (ring ? !InRoom(play, *current.room) : !MixedCreatureSlash(play, attack, target, id)) {
        return damage;
    }
    if (id == TESS_CREATURE_BURNING_OATH) return damage; // Spend only on a confirmed soft claw contact below.
    const u8 type = ring ? TESS_AFFINITY_LIGHT :
        (spark || id == TESS_CREATURE_CINDERING) ? TESS_AFFINITY_FIRE : TESS_AFFINITY_SHADOW;
    return CreatureElementDamage(play, attack, target, damage, steadyDamage, type, 4.0f, ring);
}

extern "C" bool Tesseract_GrantRescueLineGrip(PlayState* play, u8 fighter, const Actor* target) {
    if (!TesseractGear::WornRescueLineGrip() || !target || fighter == TESS_RECRUIT_NONE ||
        fighter >= TESS_RECRUIT_COUNT || !current.room || !InRoom(play, *current.room) || Tesseract_TrialRunning() ||
        RiphunterFighter(play, fighter) != target) {
        return false;
    }
    auto& grip = current.rescueLineGrip[fighter];
    if (grip.recipient == target) return false;
    grip = { target, play->gameplayFrames };
    return true;
}

extern "C" void Tesseract_ClearRescueLineGrip(u8 fighter) {
    if (fighter < TESS_RECRUIT_COUNT) current.rescueLineGrip[fighter] = {};
}

static bool RescueLineGripReady(PlayState* play, u8 fighter, const Actor* target) {
    if (fighter == TESS_RECRUIT_NONE || fighter >= TESS_RECRUIT_COUNT) return false;
    const auto& grip = current.rescueLineGrip[fighter];
    return grip.recipient && grip.recipient == target && play->gameplayFrames != grip.frame &&
           !Tesseract_TrialRunning() && RiphunterFighter(play, fighter) == target;
}

static void ApplyTimedSlow(PlayState* play, const Actor* wearer, u8 fighter, int duration, bool guarding,
                           bool accepted) {
    constexpr u32 SpareStepWindow = 180;
    TesseractFighterSheet sheet{};
    Tesseract_GetFighterSheet(fighter, &sheet);
    int resistance = sheet.effective[TESS_AFFINITY_SLOW];
    if (guarding && TesseractGear::EquippedMagicPrefix(fighter, TesseractGear::MagicPrefix::Ironroot)) {
        resistance += 25;
    }
    const u32 frame = play->gameplayFrames;
    auto& until = current.frostSlowUntil[fighter];
    auto& recovery = current.spareStep[fighter];
    const u32 copy = accepted ? TesseractGear::WornSpareStepCopy(fighter) : 0;
    if (current.windingThread.fighter == fighter) current.windingThread.pullUntil = 0;
    const bool stillSlowed = until && static_cast<s32>(until - frame) > 0;
    if (copy && recovery.wearer == wearer && recovery.copy == copy &&
        !stillSlowed && frame - recovery.until < SpareStepWindow) {
        resistance += TesseractGear::SpareStepResistance;
    }
    until = frame + duration * (100 - std::clamp(resistance, -50, 65)) / 100;
    // A roll contact keeps the native timer behavior without granting or consuming a recovery.
    if (accepted) recovery = copy ? SpareStepRecovery{ wearer, copy, until } : SpareStepRecovery{};
}

static void MarkKeesePrey(PlayState* play, const Collider* receiver, const ColliderInfo* info) {
    if (current.markedPreySeen || !current.room || !InRoom(play, *current.room) || play->roomCtx.status ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        Tesseract_TrialRunning()) return;
    auto* keese = LivePackMember(current.members[0]);
    auto* target = receiver->actor;
    if (!keese || keese->id != ACTOR_EN_FIREFLY || !target || receiver->shape != COLSHAPE_CYLINDER ||
        receiver->ac != keese || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;
    const auto* native = reinterpret_cast<const EnFirefly*>(keese);
    // The post-damage caller proves HP loss; the receiver proves the source even if another body last touched AT.
    if (native->actionFunc != EnFirefly_DiveAttack || native->affixDiveTell || info->acHit != &native->collider.base ||
        info->acHitInfo != &native->collider.elements[0].info) return;
    const u8 fighter = FighterId(play, target);
    if (fighter >= TESS_RECRUIT_COUNT) return;
    current.markedPreySeen = true;
    Tesseract_CreatureTell(play, keese);
    if (RiphunterFighter(play, fighter) == target) {
        current.markedPrey = { target, play->gameplayFrames, fighter };
        DefenseSparks(play, target, MarkedPreyColor);
    }
}

// The HP callback may have cleared AC_HIT. Use the fighter's own element, since one dive can hit multiple bodies.
static u8 WoundCollectorTarget(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    const auto& dive = current.stingerDive;
    const auto* stinger = dive.stinger;
    if (!stinger || !dive.contacted || !current.affixSeen || !current.room || !InRoom(play, *current.room) ||
        play->gameplayFrames - dive.sampledFrame != 1 || !Tesseract_FieldActive(play) ||
        Tesseract_CreatureAffix(stinger) != TESS_CREATURE_WOUND_COLLECTOR) return TESS_RECRUIT_COUNT;

    const auto& sting = reinterpret_cast<const EnEiyer*>(stinger)->collider;
    const auto* target = receiver->actor;
    if (!target || receiver->shape != COLSHAPE_CYLINDER || receiver->ac != stinger ||
        hit->acHit != &sting.base || hit->acHitInfo != &sting.info ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return TESS_RECRUIT_COUNT;
    const u8 fighter = FighterId(play, target);
    if (RiphunterFighter(play, fighter) != target) return TESS_RECRUIT_COUNT;
    if (fighter == TESS_RECRUIT_NONE) {
        const auto* player = GET_PLAYER(play);
        if (receiver != &player->cylinder.base || (player->shieldQuad.base.acFlags & AC_BOUNCED) ||
            (sting.base.atFlags & AT_BOUNCED)) return TESS_RECRUIT_COUNT;
    }
    return fighter;
}

// Sweep the actual integration, including Link's velocity, conveyor push and native OC displacement.
// A low opening is not enough for the fighter. Require flat dry ground and body clearance throughout.
static bool HookCorridor(PlayState* play, const Actor* wolf, const Actor* target, Vec3f from, Vec3f to) {
    const f32 length = Math_Vec3f_DistXZ(&from, &to);
    if (!(length > 0.0f && length <= 22.0f) || !CrossfireSpace(play, wolf, from, to)) return false;
    const s16 yaw = Math_Vec3f_Yaw(&from, &to);
    const int steps = static_cast<int>(std::ceil(length / 4.0f));
    for (int i = 0; i <= steps; ++i) {
        auto center = i == steps ? to : Along(from, yaw, length * i / steps);
        for (f32 side : { -20.0f, -10.0f, 0.0f, 10.0f, 20.0f }) {
            if (!HookFloor(play, Along(center, static_cast<s16>(yaw + 0x4000), side))) return false;
        }
        for (u8 id : { u8(0), gSaveContext.ship.tesseract.activeParty[0], gSaveContext.ship.tesseract.activeParty[1] }) {
            const auto* other = id ? Tesseract_ActiveCompanion(id) : &GET_PLAYER(play)->actor;
            if (other && other != target && id != TESS_RECRUIT_NAVI &&
                std::fabs(other->world.pos.y - center.y) < 70.0f &&
                std::hypot(other->world.pos.x - center.x, other->world.pos.z - center.z) < 34.0f) return false;
        }
        auto probe = center;
        probe.y += 6.0f;
        if (BgCheck_SphVsFirstWall(&play->colCtx, &probe, 23.0f)) return false;
        for (f32 height : { 26.0f, 42.0f, 58.0f }) {
            probe.y = center.y + height;
            if (BgCheck_SphVsFirstPoly(&play->colCtx, &probe, 23.0f)) return false;
        }
    }
    return true;
}

extern "C" void Tesseract_ReturningTidesGuard(PlayState* play, Player* player) {
    auto& tides = current.returningTides;
    const auto& wave = tides.wave.collider;
    if (!player || !tides.wave.registered || tides.guard || !ReturningTidesLive(play, wave.base.actor) ||
        play->gameplayFrames - tides.registeredFrame != 1u || player != GET_PLAYER(play) ||
        player->currentShield == PLAYER_SHIELD_NONE || player->invincibilityTimer ||
        !HookRecipient(play, &player->actor)) return;
    const auto& shield = player->shieldQuad;
    constexpr u8 hardBlock = AC_ON | AC_HARD | AC_HIT | AC_BOUNCED;
    constexpr u8 attackBlock = AT_ON | AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED;
    if ((shield.base.acFlags & (hardBlock | AC_NO_DAMAGE)) != hardBlock ||
        (shield.info.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        (wave.base.atFlags & (attackBlock | AT_TYPE_PLAYER)) != attackBlock ||
        shield.base.ac != wave.base.actor || shield.info.acHit != &wave.base || shield.info.acHitInfo != &wave.info ||
        wave.base.at != &player->actor || wave.info.atHit != &shield.base || wave.info.atHitInfo != &shield.info ||
        !(wave.info.toucherFlags & TOUCH_HIT)) return;

    tides.guard = player;
    tides.guardFrame = play->gameplayFrames;
}

extern "C" bool Tesseract_ReturningTidesPull(PlayState* play, Player* player) {
    auto& tides = current.returningTides;
    if (!player || tides.guard != player) return false;
    tides.guard = nullptr;
    Actor* wolf = tides.wave.collider.base.actor;
    if (!ReturningTidesLive(play, wolf) || play->gameplayFrames - tides.guardFrame != 1u ||
        player->currentShield == PLAYER_SHIELD_NONE || player->invincibilityTimer || player->pushedSpeed != 0.0f ||
        player->linearVelocity > 0.0f || (player->stateFlags1 & PLAYER_STATE1_DAMAGED) ||
        !HookRecipient(play, &player->actor)) return false;

    auto& lead = player->actor;
    auto start = lead.world.pos;
    auto origin = tides.wave.point;
    const f32 rate = R_UPDATE_RATE * 0.5f;
    const f32 range = Math_Vec3f_DistXZ(&start, &origin);
    if (!(rate > 0.0f && lead.velocity.y * rate >= -12.0f && range > 22.0f && range <= 80.0f) ||
        lead.colChkInfo.displacement.y != 0.0f) return false;

    const auto yaw = Math_Vec3f_Yaw(&start, &origin);
    const int resistance = TesseractGear::SuffixBonus(0, TesseractGear::UncommonSuffix::PondReed);
    const f32 pull = std::min(10.0f * (100 - resistance) / 100.0f, range - 22.0f);
    if (!(pull > 0.0f)) return false;
    const auto step = Along(start, yaw, pull);
    auto end = step;
    end.x += lead.colChkInfo.displacement.x;
    end.z += lead.colChkInfo.displacement.z;
    const f32 remaining = Math_Vec3f_DistXZ(&end, &origin);
    if (!(remaining >= 21.0f && remaining < range) || Math_Vec3f_DistXZ(&wolf->world.pos, &end) < 34.0f ||
        !HookCorridor(play, wolf, &lead, start, end)) return false;

    // Replace the pending recoil movement with one short grounded step; the guard animation continues.
    player->linearVelocity = 0.0f;
    lead.speedXZ = 0.0f;
    lead.velocity.x = (step.x - start.x) / rate;
    lead.velocity.z = (step.z - start.z) / rate;
    return true;
}

extern "C" bool Tesseract_RockGardenLive(PlayState* play, s8 room) {
    if (!play || play != gPlayState || play->roomCtx.status || room != play->roomCtx.curRoom.num ||
        !FormationCombatLive(play)) return false;
    const auto* wolf = current.members[0].actor;
    return Tesseract_CreatureAffix(wolf) == TESS_CREATURE_ROCK_GARDEN && CastOwnerActive(play, wolf);
}

static bool RockGardenFootprint(PlayState* play, const Actor* wolf, Vec3f point) {
    if (!HookFloor(play, point) || !CrossfireSpace(play, wolf, point, point)) return false;
    for (u8 fighter : gSaveContext.ship.tesseract.activeParty) {
        const auto* ally = Tesseract_ActiveCompanion(fighter);
        if (ally && ally->update && ally->room == wolf->room && fighter != TESS_RECRUIT_NAVI &&
            std::fabs(ally->world.pos.y - point.y) < 48.0f &&
            std::hypot(ally->world.pos.x - point.x, ally->world.pos.z - point.z) < 34.0f) return false;
    }
    for (int i = 0; i < 8; ++i) {
        if (!HookFloor(play, Along(point, static_cast<s16>(i * 0x2000), 26.0f))) return false;
    }
    point.y += 12.0f;
    return !BgCheck_SphVsFirstWall(&play->colCtx, &point, 16.0f) &&
           !BgCheck_SphVsFirstPoly(&play->colCtx, &point, 10.0f);
}

static bool RockGardenRoute(PlayState* play, const Actor* wolf, const Actor* lead, Vec3f from, Vec3f to) {
    const f32 length = Math_Vec3f_DistXZ(&from, &to);
    const s16 yaw = Math_Vec3f_Yaw(&from, &to);
    const int segments = static_cast<int>(std::ceil(length / 18.0f));
    auto previous = from;
    for (int i = 1; i <= segments; ++i) {
        const auto next = i == segments ? to : Along(from, yaw, length * i / segments);
        if (!HookCorridor(play, wolf, lead, previous, next)) return false;
        previous = next;
    }
    return true;
}

static void DropRockGarden(PlayState* play, Actor* wolf) {
    if (!Tesseract_RockGardenLive(play, wolf->room) || !wolf->colChkInfo.health) return;
    const auto* lead = &GET_PLAYER(play)->actor;
    if (!HookRecipient(play, lead)) return;

    auto from = lead->world.pos;
    auto owner = wolf->world.pos;
    const f32 range = Math_Vec3f_DistXZ(&from, &owner);
    if (range < 112.0f || range > 200.0f || std::fabs(from.y - owner.y) > 8.0f) return;

    const s16 yaw = Math_Vec3f_Yaw(&from, &owner);
    const s16 side = static_cast<s16>(yaw + 0x4000);
    const auto center = Along(from, yaw, 48.0f);
    const Vec3f spots[] = { Along(center, side, -11.0f), Along(center, side, 11.0f) };
    for (const auto& spot : spots) {
        if (!RockGardenFootprint(play, wolf, spot)) return;
    }
    bool bypass = false;
    for (const f32 offset : { -56.0f, 56.0f }) {
        const auto entry = Along(Along(from, yaw, 20.0f), side, offset);
        const auto beyond = Along(Along(from, yaw, 84.0f), side, offset);
        if (RockGardenRoute(play, wolf, lead, from, entry) && RockGardenRoute(play, wolf, lead, entry, beyond)) {
            bypass = true;
            break;
        }
    }
    if (!bypass) return;

    EnIshi* rocks[2]{};
    for (size_t i = 0; i < ARRAY_COUNT(spots); ++i) {
        const auto& p = spots[i];
        // Small native rock. The checked floor supplies Y and nonzero yaw avoids the stock random draw.
        rocks[i] = reinterpret_cast<EnIshi*>(
            Actor_Spawn(&play->actorCtx, play, ACTOR_EN_ISHI, p.x, p.y, p.z, 0, static_cast<s16>(i ? 0x3000 : 0x1000), 0, 0x20));
        if (!rocks[i] || !rocks[i]->actor.update || rocks[i]->actor.init) {
            for (auto* rock : rocks) {
                if (rock && rock->actor.update) Actor_Kill(&rock->actor);
            }
            return;
        }
    }
    for (auto* rock : rocks) {
        EnIshi_EnableGardenRock(rock, play);
        Mark(play, rock->actor.world.pos, { 229, 190, 138, 255 });
    }
    Tesseract_CreatureTell(play, wolf);
}

static bool HookDestination(PlayState* play, Actor* target, f32 pull, Vec3f& displacement) {
    auto* wolf = current.members[0].actor;
    if (!HookLive(play, wolf) || !HookRecipient(play, target) || !(pull > 0.0f) ||
        !ClearLine(play, HookMuzzle(*wolf), HookMuzzle(*target))) return false;
    auto start = target->world.pos;
    const f32 range = Math_Vec3f_DistXZ(&wolf->world.pos, &start);
    if (!(range > 34.0f && range <= 96.0f)) return false;
    const f32 fraction = std::min(range - 34.0f, pull) / range;
    displacement.x += (wolf->world.pos.x - start.x) * fraction;
    displacement.z += (wolf->world.pos.z - start.z) * fraction;
    auto end = start;
    if (target == &GET_PLAYER(play)->actor) {
        const f32 rate = R_UPDATE_RATE * 0.5f;
        // Only the normal descent into the current floor is allowed. Scene collision resolves Y as usual.
        if (!(rate > 0.0f && target->velocity.y * rate >= -12.0f) || displacement.y != 0.0f) return false;
        end.x += target->velocity.x * rate + displacement.x;
        end.z += target->velocity.z * rate + displacement.z;
    } else {
        end.x += displacement.x;
        end.z += displacement.z;
    }
    const f32 remaining = Math_Vec3f_DistXZ(&wolf->world.pos, &end);
    if (!(remaining >= 33.0f && remaining < range) || !HookCorridor(play, wolf, target, start, end)) return false;
    return target == &GET_PLAYER(play)->actor || Tesseract_PilotStep(play, *target, end);
}

static bool WindingThreadPullLive(PlayState* play, const Actor* owner, u8 fighter, const Actor* target) {
    const auto& tether = current.windingThread;
    return play && gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::TetherSalveRules &&
           target && fighter != TESS_RECRUIT_NONE && fighter != TESS_RECRUIT_NAVI && fighter < TESS_RECRUIT_COUNT &&
           owner && owner == tether.pullOwner && tether.recipient == target && tether.fighter == fighter &&
           tether.pullUntil && tether.pullUntil == current.frostSlowUntil[fighter] &&
           Tesseract_CreatureAffix(owner) == TESS_CREATURE_WINDING_THREAD && WindingThreadActive(play, owner);
}

static void PullWindingThread(PlayState* play, Actor* owner, u8 fighter, Actor* target) {
    if (!WindingThreadPullLive(play, owner, fighter, target)) return;

    auto& tether = current.windingThread;
    tether.pullUntil = 0;
    if (owner->freezeTimer || !PackLeadStanding(owner) || !HookFloor(play, owner->world.pos) ||
        !HookRecipient(play, target) || !ClearLine(play, HookMuzzle(*owner), HookMuzzle(*target))) return;
    auto start = target->world.pos;
    const f32 distance = Math_Vec3f_DistXZ(&owner->world.pos, &start);
    if (!(distance > 34.0f && distance <= WindingThreadRange)) return;

    const bool salved = tether.salveCopy && tether.salveCopy == TesseractGear::WornTetherSalveCopy() &&
                        tether.salveWearer == RiphunterFighter(play, TESS_RECRUIT_RAURU);
    const f32 pull = salved ? 5.0f : 10.0f;
    const f32 footing = 1.0f - TesseractGear::SuffixBonus(fighter, TesseractGear::CommonSuffix::FirmGround) * 0.01f;
    const f32 stability = 1.0f - Tesseract_HammersongResistance(play, fighter, target) * 0.01f;
    const int protection = Tesseract_HeldLineResistance(play, fighter, target);
    const f32 length = std::clamp(pull * footing * stability * (1.0f - 0.01f * protection), 0.0f, distance - 34.0f);
    auto end = start;
    end.x += (owner->world.pos.x - start.x) * (length / distance);
    end.z += (owner->world.pos.z - start.z) * (length / distance);
    if (HookCorridor(play, owner, target, start, end)) Tesseract_PilotStep(play, *target, end);
}

extern "C" void Tesseract_TetherSalveCommitted(PlayState* play, u8 provider, u8 recipient) {
    auto& tether = current.windingThread;
    if (provider != TESS_RECRUIT_RAURU || recipient == provider || tether.salveCopy ||
        !WindingThreadPullLive(play, tether.pullOwner, recipient, tether.recipient)) return;
    const u32 copy = TesseractGear::WornTetherSalveCopy();
    const auto* wearer = RiphunterFighter(play, provider);
    const u32 frame = play->gameplayFrames;
    const s32 remaining = static_cast<s32>(tether.pullUntil - frame);
    if (!copy || !wearer || remaining <= 1) return;

    const u32 oldUntil = tether.pullUntil;
    tether.pullUntil -= std::min<s32>(3, remaining - 1);
    tether.salveWearer = wearer;
    tether.salveCopy = copy;
    current.frostSlowUntil[recipient] = tether.pullUntil;
    auto& recovery = current.spareStep[recipient];
    if (recovery.wearer == tether.recipient && recovery.until == oldUntil) recovery.until = tether.pullUntil;
}

void TesseractGear::ClearTetherSalveCopy(u32 copy) {
    auto& tether = current.windingThread;
    if (copy && tether.salveCopy == copy) {
        tether.salveCopy = 0;
        tether.salveWearer = nullptr;
    }
}

extern "C" void Tesseract_ClearTetherSalveFighter(u8 fighter) {
    auto& tether = current.windingThread;
    if (fighter == tether.fighter) tether.pullUntil = 0;
    if (fighter == TESS_RECRUIT_RAURU) TesseractGear::ClearTetherSalveCopy(tether.salveCopy);
}

// The player has already moved when the HP callback runs. Keep only the next grounded flinch step.
extern "C" void Tesseract_BuriedHookFlinch(PlayState* play, Player* player, bool hammerWindup) {
    auto& hook = current.buriedHook;
    if (play && player && hook.lead == player && play->gameplayFrames - hook.flightFrame == 1u) {
        hook.pull = HookPull * Tesseract_HeroKnockbackScale(hammerWindup, true);
    }
}

extern "C" bool Tesseract_BuriedHookPull(PlayState* play, Player* player) {
    auto& hook = current.buriedHook;
    if (!play || !player || hook.lead != player) return false;
    hook.lead = nullptr;
    if (play->gameplayFrames - hook.flightFrame != 2u || !(player->stateFlags1 & PLAYER_STATE1_DAMAGED)) return false;
    Vec3f displacement = player->actor.colChkInfo.displacement;
    if (!HookDestination(play, &player->actor, hook.pull, displacement)) return false;
    player->actor.colChkInfo.displacement = displacement;
    return true;
}

static bool NativeWolfosClaw(const Collider* attack, const ColliderInfo* element);

extern "C" s16 Tesseract_CreatureSpellSurcharge(PlayState* play) {
    // Spell windup can enter a native item cutscene before payment.
    if (!current.stolenBreath || !play || gSaveContext.health <= 0 || !current.room ||
        !InRoom(play, *current.room) || play->roomCtx.status || play->transitionTrigger || play->transitionMode ||
        Tesseract_TrialRunning() || play->gameplayFrames - current.stolenBreathFrame >= StolenBreathTicks) return 0;
    const auto* owner = LivePackMember(current.members[0]);
    return Tesseract_CreatureAffix(owner) == TESS_CREATURE_STOLEN_BREATH ? StolenBreathMagic : 0;
}

extern "C" void Tesseract_CreatureSpellSurchargePaid(PlayState* play) {
    if (Tesseract_CreatureSpellSurcharge(play)) current.stolenBreath = false;
}

static void StolenBreathHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    auto* player = GET_PLAYER(play);
    const Collider* attack = hit->acHit;
    if (!player || receiver != &player->cylinder.base || gSaveContext.health <= 0 ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !NativeWolfosClaw(attack, hit->acHitInfo) || (attack->atFlags & AT_BOUNCED) ||
        receiver->ac != attack->actor || !CastOwnerActive(play, attack->actor)) return;

    const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
    if (wolf->action != WOLFOS_ACTION_SLASH || wolf->slashStatus <= 0) return;
    current.stolenBreath = true;
    current.stolenBreathFrame = play->gameplayFrames;
    Tesseract_CreatureTell(play, attack->actor);
    DefenseSparks(play, &player->actor, StolenBreathColor);
}

extern "C" bool Tesseract_CreatureGripWeakensFooting(PlayState* play) {
    return GripWindowLive(play) && play->gameplayFrames != current.grip.frame;
}

static void GripHeavyHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    if (!GripScopeLive(play) || GripWindowLive(play)) return;
    const auto* player = GET_PLAYER(play);
    if (receiver != &player->cylinder.base || hit != &player->cylinder.info ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;

    const auto* attack = hit->acHit;
    const auto* claw = hit->acHitInfo;
    if (!NativeWolfosClaw(attack, claw) || attack->actor != current.members[0].actor ||
        receiver->ac != attack->actor || (attack->atFlags & (AT_HIT | AT_BOUNCED)) != AT_HIT ||
        !(claw->toucherFlags & TOUCH_HIT) || claw->toucher.effect != HIT_SPECIAL_EFFECT_KNOCKBACK) return;
    const auto& wolf = *reinterpret_cast<const EnWf*>(attack->actor);
    if (wolf.action != WOLFOS_ACTION_SLASH || wolf.slashStatus <= 0) return;

    // This callback follows the player's HP debit. The launch that opened the window has already been calculated.
    current.grip = { player, play->gameplayFrames };
    DefenseSparks(play, &GET_PLAYER(play)->actor, GripColor);
}

extern "C" bool Tesseract_OffbeatOwnerActive(PlayState* play, const Actor* actor) {
    return play && CastOwnerActive(play, actor) && Tesseract_CreatureAffix(actor) == TESS_CREATURE_OFFBEAT;
}

static bool SaltboundLive(PlayState* play, const Actor* actor) {
    return play && actor && actor->id == ACTOR_EN_WF && !play->roomCtx.status &&
           gSaveContext.ship.tesseract.rulesVersion >= CreatureSaltboundRules &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_SALTBOUND && CastOwnerActive(play, actor) &&
           FormationCombatLive(play);
}

static bool SaltboundWet(PlayState* play, const Actor* actor) {
    const auto& salt = current.salt;
    return salt.wet && SaltboundLive(play, actor) && play->gameplayFrames != salt.wetFrame &&
           play->gameplayFrames - salt.wetFrame <= SaltboundWetTicks;
}

extern "C" bool Tesseract_SaltboundGuardBreak(PlayState* play, Actor* actor) {
    auto& salt = current.salt;
    if (!play || !salt.blocked || salt.blockedFrame != play->gameplayFrames || !SaltboundWet(play, actor) ||
        reinterpret_cast<const EnWf*>(actor)->action != WOLFOS_ACTION_BLOCKING) return false;
    salt = {};
    Tesseract_CreatureTell(play, actor);
    return true;
}

extern "C" void Tesseract_ObserveWolfosMeleeGuard(PlayState* play, const Collider* attack,
                                               const ColliderInfo* attackInfo, const Collider* receiver,
                                               const ColliderInfo* receiverInfo) {
    auto* actor = receiver->actor;
    const auto* player = GET_PLAYER(play);
    const bool offbeat = actor && actor->id == ACTOR_EN_WF && Tesseract_OffbeatOwnerActive(play, actor);
    if (!player || !actor || actor->id != ACTOR_EN_WF ||
        (!offbeat && (!(attackInfo->toucher.dmgFlags & DMG_SWORD) || !SaltboundWet(play, actor))) ||
        attack->actor != &player->actor || receiver->ac != &player->actor || attack->at != actor ||
        !(attackInfo->toucherFlags & TOUCH_HIT) || !(attackInfo->toucher.dmgFlags & (DMG_SWORD | DMG_HAMMER)) ||
        (attack->atFlags & (AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED)) != (AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED) ||
        (receiver->acFlags & (AC_HARD | AC_HIT | AC_BOUNCED | AC_NO_DAMAGE)) != (AC_HARD | AC_HIT | AC_BOUNCED) ||
        (receiverInfo->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE | BUMP_NO_AT_INFO)) != BUMP_HIT ||
        attackInfo->atHit != receiver || attackInfo->atHitInfo != receiverInfo ||
        receiverInfo->acHit != attack || receiverInfo->acHitInfo != attackInfo) return;

    auto& wolf = *reinterpret_cast<EnWf*>(actor);
    if (wolf.action != WOLFOS_ACTION_BLOCKING || receiver != &wolf.colliderSpheres.base ||
        (receiverInfo != &wolf.colliderSpheresElements[2].info &&
         receiverInfo != &wolf.colliderSpheresElements[3].info)) return;

    for (const auto& quad : player->meleeWeaponQuads) {
        if (attack == &quad.base && attackInfo == &quad.info) {
            if (offbeat) {
                wolf.offbeatPhase = WOLFOS_OFFBEAT_GUARDED;
            } else {
                current.salt.blockedFrame = play->gameplayFrames;
                current.salt.blocked = true;
            }
            return;
        }
    }
}

static void OffbeatCounterLanded(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    auto* player = GET_PLAYER(play);
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    if (!player || receiver != &player->cylinder.base || receiver->actor != &player->actor ||
        gSaveContext.health <= 0 || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !NativeWolfosClaw(attack, element) || !Tesseract_OffbeatOwnerActive(play, attack->actor) ||
        (attack->atFlags & (AT_HIT | AT_BOUNCED)) != AT_HIT || receiver->ac != attack->actor ||
        attack->at != &player->actor || element->atHit != receiver || element->atHitInfo != hit) return;

    auto* wolf = reinterpret_cast<EnWf*>(attack->actor);
    if (wolf->offbeatPhase != WOLFOS_OFFBEAT_COUNTER || wolf->action != WOLFOS_ACTION_SLASH ||
        wolf->slashStatus <= 0) return;
    wolf->offbeatPhase = WOLFOS_OFFBEAT_NONE;
    if (Tesseract_HeroMarkOffbeat(play, &wolf->actor)) Tesseract_CreatureTell(play, &wolf->actor);
}

static void CreatureCastAcceptedHit(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                    bool leadWasGuarding, bool fairyConsumed) {
    if (!current.affix) return;
    const auto id = current.affix->id;
    if (fairyConsumed && id != TESS_CREATURE_POWER_DRAIN) return;
    if (id == TESS_CREATURE_OFFBEAT) {
        OffbeatCounterLanded(play, receiver, info);
        return;
    }
    if (id == TESS_CREATURE_RAISED_HEEL) {
        const auto* attack = info->acHit;
        if (NativeWolfosClaw(attack, info->acHitInfo) && attack->actor == current.members[0].actor &&
            receiver->ac == attack->actor && !(receiver->acFlags & (AC_HARD | AC_BOUNCED | AC_NO_DAMAGE)) &&
            (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
            info->acHitInfo->toucher.effect == HIT_SPECIAL_EFFECT_KNOCKBACK) {
            auto* wolf = reinterpret_cast<EnWf*>(attack->actor);
            if (RaisedHeelContact(wolf, play->gameplayFrames)) {
                wolf->heelRecovery = 12;
            }
        }
        return;
    }
    if (id == TESS_CREATURE_STOLEN_BREATH) {
        StolenBreathHit(play, receiver, info);
        return;
    }
    if (id == TESS_CREATURE_GRIP) {
        GripHeavyHit(play, receiver, info);
        return;
    }
    if (id == TESS_CREATURE_WOUND_COLLECTOR) {
        // Only actual HP loss starts mild Poison. Further stings do not postpone its ticks.
        const u8 fighter = WoundCollectorTarget(play, receiver, info);
        if (fighter < TESS_RECRUIT_COUNT && !current.poisonFrames[fighter]) {
            current.poisonFrames[fighter] = MildPoisonDuration;
            DefenseSparks(play, receiver->actor, PoisonColor);
        }
        return;
    }
    if (id == TESS_CREATURE_FROSTBITTEN) {
        auto* target = receiver->actor;
        if (!target || !current.room || !InRoom(play, *current.room)) return;
        const u8 fighter = FighterId(play, target);
        if (!RescueLineGripReady(play, fighter, target)) return;
        const auto* keese = current.members[0].actor;
        if (!keese || Tesseract_CreatureAffix(keese) != id) return;
        const auto& dive = reinterpret_cast<const EnFirefly*>(keese)->collider;
        // The party HP callback follows AC_HIT consumption. The body element still owns this exact hit.
        if (receiver->shape == COLSHAPE_CYLINDER && receiver->ac == keese &&
            info->acHit == &dive.base && info->acHitInfo == &dive.elements[0].info &&
            (dive.base.atFlags & (AT_TYPE_ENEMY | AT_BOUNCED)) == AT_TYPE_ENEMY &&
            !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) &&
            (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT) {
            Tesseract_ClearRescueLineGrip(fighter);
        }
        return;
    }
    if (id == TESS_CREATURE_MARKED_PREY) {
        MarkKeesePrey(play, receiver, info);
        return;
    }
    if (id == TESS_CREATURE_DIMMING_WARDS) {
        if (receiver->shape == COLSHAPE_CYLINDER && info->acHit && info->acHitInfo &&
            receiver->ac == info->acHit->actor &&
            !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) &&
            (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT) {
            Tesseract_DimmingWardStrike(play, info->acHit, receiver->actor, info->acHitInfo);
        }
        return;
    }
    const bool powerDrain = id == TESS_CREATURE_POWER_DRAIN;
    if (id == TESS_CREATURE_PATIENT_STINGER || powerDrain) {
        if (powerDrain ? current.powerDrainSpent : !current.patientPoisonArmed) return;
        const auto* stinger = current.stingerDive.stinger;
        if (!stinger || !Tesseract_FieldActive(play) ||
            play->gameplayFrames - current.stingerDive.sampledFrame != 1 ||
            Tesseract_CreatureAffix(stinger) != id || !InRoom(play, *current.room)) return;
        const auto& cylinder = reinterpret_cast<const EnEiyer*>(stinger)->collider;
        const auto* attack = &cylinder.base;
        const auto* target = receiver->actor;
        // The HP callers can clear AC_HIT. The receiver element still identifies its own attack.
        if (!target || receiver->ac != stinger || info->acHit != attack || info->acHitInfo != &cylinder.info ||
            (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
            (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;
        const u8 fighter = FighterId(play, target);
        if (fighter >= TESS_RECRUIT_COUNT) return;
        if (fighter == TESS_RECRUIT_NONE) {
            const auto& shield = GET_PLAYER(play)->shieldQuad;
            if ((shield.base.acFlags & AC_BOUNCED) && shield.base.ac == stinger &&
                shield.info.acHit == attack && shield.info.acHitInfo == &cylinder.info) return;
        }

        if (powerDrain) {
            if (fighter != TESS_RECRUIT_NONE &&
                (Tesseract_ActiveCompanion(fighter, true) != target || target->room != play->roomCtx.curRoom.num ||
                 !Tesseract_IsInParty(fighter))) return;
            current.powerDrainSpent = true;
            if (Tesseract_DrainPower(fighter, 3)) DefenseSparks(play, receiver->actor, PowerDrainColor);
            return;
        }
        current.patientPoisonArmed = false;
        current.strongPoison[fighter] = false;
        current.poisonFrames[fighter] = PoisonDuration;
        DefenseSparks(play, receiver->actor, PoisonColor);
        return;
    }
    if (id == TESS_CREATURE_SPENT_SHELL) {
        const auto& stone = current.hazards[0].collider;
        auto* owner = stone.base.actor;
        // A post-HP receiver owns its contact. The caster may already have retired the AT this update.
        if (!current.spentShellConnected && play->gameplayFrames - current.spentShellStoneFrame == 1 &&
            receiver->actor && receiver->ac == owner && info->acHit == &stone.base && info->acHitInfo == &stone.info &&
            !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) &&
            (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT && CastOwnerActive(play, owner)) {
            current.spentShellConnected = true;
            current.spentShellOpeningTicks = SpentShellOpeningTicks;
            DefenseSparks(play, owner, SpentShellColor);
        }
        return;
    }
    if (!IsThreadCast(id) && id != TESS_CREATURE_SIPHONING && id != TESS_CREATURE_BURIED_HOOK) return;
    auto& hazard = current.hazards[0];
    const auto* attack = &hazard.collider.base;
    const auto& attackInfo = hazard.collider.info;
    auto* target = receiver->actor;
    if (!hazard.registered || hazard.accepted || !target ||
        receiver->ac != attack->actor || info->acHit != attack || info->acHitInfo != &attackInfo ||
        attack->at != target || attackInfo.atHit != receiver || attackInfo.atHitInfo != info ||
        !(info->bumperFlags & BUMP_HIT) || (info->bumperFlags & BUMP_NO_DAMAGE) ||
        !(attack->atFlags & AT_HIT) || (attack->atFlags & AT_BOUNCED) ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || !CastOwnerActive(play, attack->actor)) return;
    hazard.accepted = true;
    if (id == TESS_CREATURE_BURIED_HOOK) {
        const u8 fighter = FighterId(play, target);
        auto& hook = current.buriedHook;
        if (play->gameplayFrames - hook.flightFrame != 1u || hazard.sparkTarget != fighter ||
            (receiver->acFlags & AC_BOUNCED) || !(attack->atFlags & AT_TYPE_ENEMY) ||
            !(attackInfo.toucherFlags & TOUCH_HIT) || !HookLive(play, attack->actor) ||
            !HookRecipient(play, target)) return;
        if (!fighter) {
            hook.lead = GET_PLAYER(play);
        } else {
            const f32 footing = 1.0f - TesseractGear::SuffixBonus(fighter, TesseractGear::CommonSuffix::FirmGround) * 0.01f;
            const f32 stability = 1.0f - Tesseract_HammersongResistance(play, fighter, target) * 0.01f;
            Vec3f displacement{};
            const int protection = Tesseract_HeldLineResistance(play, fighter, target);
            HookDestination(play, target, HookPull * footing * stability * (1.0f - 0.01f * protection), displacement);
        }
        return;
    }
    if (IsThreadCast(id)) {
        const u8 fighter = FighterId(play, target);
        if (RiphunterFighter(play, fighter) != target ||
            (id == TESS_CREATURE_WINDING_THREAD && (receiver->acFlags & AC_BOUNCED))) return;
        const bool guarding = fighter == TESS_RECRUIT_NONE ? leadWasGuarding :
            Tesseract_FieldIsGuarding(play, fighter);
        if (RescueLineGripReady(play, fighter, target)) {
            Tesseract_ClearRescueLineGrip(fighter);
            return;
        }
        const bool winding = id == TESS_CREATURE_WINDING_THREAD;
        if (winding && hazard.windingThreadFollowup) PullWindingThread(play, attack->actor, fighter, target);
        ApplyTimedSlow(play, target, fighter, 40 - TesseractGear::RushingWaterTicks(fighter), guarding, true);
        if (winding && !hazard.windingThreadFollowup) {
            auto& tether = current.windingThread;
            tether = { target, fighter, false };
            if (gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::TetherSalveRules &&
                fighter != TESS_RECRUIT_NONE && fighter != TESS_RECRUIT_NAVI) {
                tether.pullUntil = current.frostSlowUntil[fighter];
                tether.pullOwner = attack->actor;
            }
            // The stock cooldown outlasts Slow. Only this accepted base shot opens the follow-up.
            reinterpret_cast<EnWf*>(attack->actor)->affixCooldown = 0;
        }
        DefenseSparks(play, target, { 150, 205, 255, 255 });
        return;
    }

    auto* caster = attack->actor;
    const auto cap = current.members[0].maxHealth;
    if (caster->colChkInfo.health >= cap) return;
    caster->colChkInfo.health = std::min<int>(cap, caster->colChkInfo.health + 3);
    DefenseSparks(play, target, { 114, 235, 133, 255 });
    DefenseSparks(play, caster, { 114, 235, 133, 255 });
}

extern "C" void Tesseract_CreatureCastAcceptedHit(PlayState* play, const Collider* receiver,
                                                const ColliderInfo* info, bool leadWasGuarding) {
    Tesseract_ConfirmMixtureProtection(play, FighterId(play, receiver->actor), *receiver, *info);
    if (receiver == &GET_PLAYER(play)->cylinder.base) {
        Tesseract_RookInjury(play, TESS_RECRUIT_NONE, *receiver, *info, gSaveContext.health > 0);
    }
    if (info->acHit) Tesseract_SpendWardensAnswer(play, receiver->actor, info->acHit);
    CreatureCastAcceptedHit(play, receiver, info, leadWasGuarding, false);
}

void Tesseract_CreatureFairySavedHit(PlayState* play, const Collider* receiver, const ColliderInfo* info) {
    CreatureCastAcceptedHit(play, receiver, info, false, true);
}

extern "C" void Tesseract_CreatureReceiveHit(PlayState* play, const Collider* attack, Actor* target) {
    if (!attack || !(attack->atFlags & AT_TYPE_ENEMY) || (attack->atFlags & AT_BOUNCED)) return;
    const auto id = Tesseract_CreatureAffix(attack->actor);
    const bool poison = id == TESS_CREATURE_VENOMOUS || id == TESS_CREATURE_SECOND_VENOM;
    const bool drain = id == TESS_CREATURE_DRY_WELLSPRING;
    if ((!poison && !drain && id != TESS_CREATURE_FROSTBITTEN) || !InRoom(play, *current.room)) return;
    if (id == TESS_CREATURE_FROSTBITTEN && attack != &reinterpret_cast<const EnFirefly*>(attack->actor)->collider.base) {
        return;
    }
    if (poison &&
        (!current.affixSeen || attack != &reinterpret_cast<const EnEiyer*>(attack->actor)->collider.base)) return;
    const u8 fighter = FighterId(play, target);
    if (fighter >= TESS_RECRUIT_COUNT) return;
    if (!fighter && (drain || id == TESS_CREATURE_SECOND_VENOM) && GET_PLAYER(play)->invincibilityTimer) return;
    if (poison) {
        auto& remaining = current.poisonFrames[fighter];
        const bool strong = id == TESS_CREATURE_SECOND_VENOM && remaining != 0;
        current.strongPoison[fighter] = strong;
        remaining = id == TESS_CREATURE_SECOND_VENOM && !strong ? MildPoisonDuration : PoisonDuration;
        DefenseSparks(play, target, strong ? StrongPoisonColor : PoisonColor);
        return;
    }
    if (drain) {
        const auto* wolf = reinterpret_cast<const EnWf*>(attack->actor);
        auto& recent = current.recentCastUntil[fighter];
        TesseractFighterSheet sheet{};
        if (attack == &wolf->colliderSpheres.base && wolf->action == WOLFOS_ACTION_SLASH && recent &&
            play->gameplayFrames <= recent && Tesseract_GetFighterSheet(fighter, &sheet) && sheet.currentMana > 0) {
            recent = 0;
            if (Tesseract_TrySpendMana(fighter, std::min(3, sheet.currentMana))) {
                DefenseSparks(play, target, { 184, 199, 133, 255 });
            }
        }
        return;
    }
    const auto* player = GET_PLAYER(play);
    const bool guarding = fighter == TESS_RECRUIT_NONE
        ? player->currentShield != PLAYER_SHIELD_NONE && (player->stateFlags1 & PLAYER_STATE1_SHIELDING)
        : Tesseract_FieldIsGuarding(play, fighter);
    const bool accepted = fighter != TESS_RECRUIT_NONE || player->invincibilityTimer == 0;
    // Defer a fitted companion's Frostbitten contact to the actual HP outcome.
    if (RescueLineGripReady(play, fighter, target)) return;
    ApplyTimedSlow(play, target, fighter, 44, guarding, accepted);
    DefenseSparks(play, target, { 132, 224, 255, 255 });
}

extern "C" void Tesseract_CreatureKnockbackHit(PlayState* play, const Collider* attack, Actor* target,
                                               bool wasGuarding) {
    if (!attack || (attack->atFlags & AT_BOUNCED) || Tesseract_CreatureAffix(attack->actor) != TESS_CREATURE_BITTER_WIND ||
        !InRoom(play, *current.room) || attack != &reinterpret_cast<const EnWf*>(attack->actor)->colliderSpheres.base) return;
    ApplyTimedSlow(play, target, TESS_RECRUIT_NONE, 70, wasGuarding, true);
    DefenseSparks(play, target, { 132, 224, 255, 255 });
}

extern "C" void Tesseract_CreatureBurstCommitted(PlayState* play, u8 fighter) {
    if (!current.room || !InRoom(play, *current.room)) return;
    auto* hunter = LivePackMember(current.members[0]);
    if (Tesseract_CreatureAffix(hunter) != TESS_CREATURE_RIPHUNTER) return;

    if (auto* spender = RiphunterFighter(play, fighter)) {
        current.riphunterBurst = { spender, play->gameplayFrames, fighter };
    }
}

extern "C" Actor* Tesseract_RiphunterTarget(PlayState* play, const Actor* hunter, u32* burstFrame) {
    const auto& burst = current.riphunterBurst;
    if (!burst.actor || !current.room || !InRoom(play, *current.room) ||
        play->gameplayFrames - burst.frame >= RiphunterWindow || Player_InCsMode(play) ||
        play->roomCtx.status != 0 || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        play->transitionMode != TRANS_MODE_OFF || hunter != LivePackMember(current.members[0])) return nullptr;

    auto* target = RiphunterFighter(play, burst.fighter);
    if (target != burst.actor || !PackmatesClose(play, current.members[0].actor, target, 160.0f)) return nullptr;

    *burstFrame = burst.frame;
    return target;
}

static u8 NativeHitFighter(PlayState* play, const ColliderInfo* hit) {
    if (!hit || !hit->acHit || !hit->acHitInfo || !(hit->bumperFlags & BUMP_HIT) ||
        (hit->bumperFlags & BUMP_NO_DAMAGE) || !(hit->acHit->atFlags & AT_TYPE_PLAYER) || !hit->acHit->actor) {
        return TESS_RECRUIT_COUNT;
    }
    const auto* attack = hit->acHit;
    const auto* source = attack->actor;
    const auto* player = GET_PLAYER(play);
    switch (source->id) {
        case ACTOR_EN_ARROW: {
            const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
            if (attack != &arrow.collider.base || arrow.isCsNut ||
                (source->parent && source->parent != &player->actor)) return TESS_RECRUIT_COUNT;
            if (arrow.isSariaArrow) return TESS_RECRUIT_SARIA;
            // The optional co-op actor uses the same projectile and drops its parent on release.
            return source->parent == &player->actor ||
                           !Actor_Find(&play->actorCtx, ACTOR_EN_PARTNER, ACTORCAT_ITEMACTION)
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        }
        case ACTOR_EN_BOM: {
            const auto& bomb = *reinterpret_cast<const EnBom*>(source);
            return source->params == BOMB_EXPLOSION && bomb.tesseractLeadOwned && attack == &bomb.explosionCollider.base
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        }
        case ACTOR_EN_BOOM:
            return source == player->boomerangActor && attack == &reinterpret_cast<const EnBoom*>(source)->collider.base
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        case ACTOR_ARMS_HOOK:
            return source->parent == &player->actor && attack == &reinterpret_cast<const ArmsHook*>(source)->collider.base
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        case ACTOR_EN_M_FIRE1:
            return source->params == 0 && attack == &reinterpret_cast<const EnMFire1*>(source)->collider.base &&
                           !Player_InCsMode(play) &&
                           !Actor_Find(&play->actorCtx, ACTOR_EN_PARTNER, ACTORCAT_ITEMACTION)
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        case ACTOR_EN_M_THUNDER:
            return attack == &reinterpret_cast<const EnMThunder*>(source)->collider.base
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        case ACTOR_MAGIC_FIRE:
            return attack == &reinterpret_cast<const MagicFire*>(source)->collider.base
                       ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
        default:
            return FighterId(play, source);
    }
}

// The native receiver owns this contribution, even when another target was hit by the same attack.
extern "C" bool Tesseract_OverwatcherAlly(PlayState* play, const ColliderInfo* hit) {
    const auto* attack = hit->acHit;
    const auto* source = attack->actor;
    if (source->id == ACTOR_EN_ARROW) {
        return RiphunterFighter(play, TESS_RECRUIT_NONE) && Tesseract_HeroOwnsArrowHit(attack, hit->acHitInfo);
    }
    const u8 fighter = NativeHitFighter(play, hit);
    const Actor* owner = RiphunterFighter(play, fighter);
    if (!owner || fighter == TESS_RECRUIT_SARIA) return false;
    if (source == &GET_PLAYER(play)->actor) {
        for (const auto& quad : GET_PLAYER(play)->meleeWeaponQuads) {
            if (attack == &quad.base && hit->acHitInfo == &quad.info) return true;
        }
        return false;
    }
    return !fighter || source == owner;
}

extern "C" u8 Tesseract_FarLanternTicks(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_FADING_FOOTPRINTS) return 0;
    const u8 extra = TesseractGear::WornFarLanternTicks();
    return extra && Math_Vec3f_DistXZ(&GET_PLAYER(play)->actor.world.pos, &actor->world.pos) >= 120.0f ? extra : 0;
}

extern "C" bool Tesseract_VeilsunderReady(PlayState* play, const Actor* actor, u32 copy) {
    if (!copy || !actor || actor->id != ACTOR_EN_WF || !(actor->flags & ACTOR_FLAG_HOSTILE) ||
        !Tesseract_FieldActive(play) || Tesseract_TrialRunning() || !current.room || !InRoom(play, *current.room)) return false;
    const auto affix = Tesseract_CreatureAffix(actor);
    return (affix == TESS_CREATURE_FADING_FOOTPRINTS || affix == TESS_CREATURE_LANTERN_FLARE ||
            affix == TESS_CREATURE_LAST_LANTERN) &&
           reinterpret_cast<const EnWf*>(actor)->cloakRevealed && TesseractGear::WornVeilsunderCopy() == copy;
}

extern "C" void Tesseract_ObserveVeilsunderHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    auto* actor = receiver ? receiver->actor : nullptr;
    if (!play || !actor || !hit || actor->id != ACTOR_EN_WF) return;
    auto& wolf = *reinterpret_cast<EnWf*>(actor);
    if (!wolf.cloakRevealed || (wolf.colliderSpheres.base.acFlags & AC_BOUNCED)) return;
    const bool body = receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
    const bool tail = receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
    if ((!body && !tail) || (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        !hit->acHit || !hit->acHitInfo || !hit->acHit->actor || receiver->ac != hit->acHit->actor ||
        (hit->acHit->atFlags & (AT_HIT | AT_TYPE_PLAYER)) != (AT_HIT | AT_TYPE_PLAYER) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;
    // Co-op arrows drop their parent on release. Require the Lead's exact native nock and collider.
    if (receiver->ac->id == ACTOR_EN_ARROW ? !Tesseract_HeroOwnsArrowHit(hit->acHit, hit->acHitInfo)
                                         : NativeHitFighter(play, hit) != TESS_RECRUIT_NONE) return;
    // Both cylinders can contribute. Only a real positive Lead contribution earns the pooled bonus.
    const u32 copy = TesseractGear::WornVeilsunderCopy();
    if (copy && Tesseract_VeilsunderReady(play, actor, copy)) {
        wolf.veilsunderCopy = copy;
        wolf.veilsunderHitFrame = play->gameplayFrames;
    }
}

extern "C" void Tesseract_FairFightLeadSpell(const Actor* spell) {
    if (!spell) return;
    if ((!current.affix || current.affix->id != TESS_CREATURE_FAIR_FIGHT) && !TesseractGear::WornSplitGuardCopy()) {
        return;
    }
    if (spell->id == ACTOR_MAGIC_FIRE) current.fairFight.fire = spell;
    if (spell->id == ACTOR_EN_M_THUNDER) current.fairFight.spin = spell;
}

static bool FairFightOwner(PlayState* play, const Actor* actor) {
    // A paid fire spell can reach an enemy before control returns to the player.
    return actor && actor->id == ACTOR_EN_WF && current.room && InRoom(play, *current.room) &&
           actor == LivePackMember(current.members[0]) && !Tesseract_TrialRunning() &&
           !play->transitionMode && !play->transitionTrigger && RiphunterFighter(play, TESS_RECRUIT_NONE);
}

static bool FairFightActive(u32 frame) {
    const auto& fight = current.fairFight;
    return !fight.spent && fight.lastFighter < TESS_RECRUIT_COUNT && frame - fight.startFrame < FairFightDuration;
}

static u8 PartyHitFighter(PlayState* play, const ColliderInfo* hit);

static u8 FairFightFighter(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    const auto& wolf = *reinterpret_cast<const EnWf*>(receiver->actor);
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const auto* source = receiver->ac;
    // This cylinder owns the contact even when the same attack also reached a different enemy.
    if (!attack || !element || !source || source != attack->actor ||
        (attack->atFlags & (AT_TYPE_PLAYER | AT_HIT)) != (AT_TYPE_PLAYER | AT_HIT) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        (wolf.colliderSpheres.base.acFlags & AC_BOUNCED) ||
        !((receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info) ||
          (receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info))) return TESS_RECRUIT_COUNT;

    return PartyHitFighter(play, hit);
}

static u8 PartyHitFighter(PlayState* play, const ColliderInfo* hit) {
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const auto* source = attack->actor;
    const auto* player = GET_PLAYER(play);
    if (source == &player->actor) {
        for (const auto& quad : player->meleeWeaponQuads) {
            if (attack == &quad.base && element == &quad.info) return TESS_RECRUIT_NONE;
        }
        return TESS_RECRUIT_COUNT;
    }
    if (source->id == ACTOR_EN_ARROW) {
        const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
        if (source->parent || arrow.isCsNut || attack != &arrow.collider.base || element != &arrow.collider.info) {
            return TESS_RECRUIT_COUNT;
        }
        if (arrow.isSariaArrow && Tesseract_SariaOwnsArrow(source)) return TESS_RECRUIT_SARIA;
        return Tesseract_HeroOwnsArrowHit(attack, element) ? TESS_RECRUIT_NONE : TESS_RECRUIT_COUNT;
    }
    if (source->id == ACTOR_EN_BOM) {
        const auto& bomb = *reinterpret_cast<const EnBom*>(source);
        if (element == &bomb.explosionColliderItems[0].info) return NativeHitFighter(play, hit);
    }
    if ((source->id == ACTOR_EN_M_THUNDER && source == current.fairFight.spin) ||
        (source->id == ACTOR_MAGIC_FIRE && source == current.fairFight.fire)) {
        const auto& ring = source->id == ACTOR_MAGIC_FIRE ? reinterpret_cast<const MagicFire*>(source)->collider
                                                         : reinterpret_cast<const EnMThunder*>(source)->collider;
        if (attack == &ring.base && element == &ring.info) return TESS_RECRUIT_NONE;
    }
    if (source->category != ACTORCAT_NPC || attack->shape != COLSHAPE_CYLINDER ||
        element != &reinterpret_cast<const ColliderCylinder*>(attack)->info) return TESS_RECRUIT_COUNT;
    const u8 fighter = FighterId(play, source);
    return fighter != TESS_RECRUIT_SARIA && source == RiphunterFighter(play, fighter) ? fighter : TESS_RECRUIT_COUNT;
}

static const Actor* PartyHitOwner(PlayState* play, const ColliderInfo* hit, u8 id) {
    const auto* owner = RiphunterFighter(play, id);
    if (id == TESS_RECRUIT_SARIA && owner != Tesseract_SariaArrowOwner(hit->acHit->actor)) return nullptr;
    return owner;
}

extern "C" const Actor* Tesseract_PartyHitOwner(PlayState* play, const ColliderInfo* hit) {
    if (!hit || !hit->acHit || !hit->acHitInfo || !hit->acHit->actor || !hit->acHit->actor->update) return nullptr;
    return PartyHitOwner(play, hit, PartyHitFighter(play, hit));
}

const Actor* Tesseract_SplitGuardAttacker(PlayState* play, const ColliderInfo* hit) {
    const u8 id = PartyHitFighter(play, hit);
    return id == TESS_RECRUIT_DARUNIA ? nullptr : PartyHitOwner(play, hit, id);
}

bool Tesseract_SplitGuardFighterLive(PlayState* play, const Actor* actor) {
    return actor && actor == RiphunterFighter(play, FighterId(play, actor));
}

extern "C" void Tesseract_ObserveFairFightDamage(PlayState* play, const Collider* receiver,
                                                 const ColliderInfo* hit, u8 accumulated) {
    auto& fight = current.fairFight;
    if (fight.spent || !FairFightOwner(play, receiver->actor)) return;
    // Only positive increments of the same native damage pool can share one HP debit.
    if (!accumulated) {
        fight.contactFrame = play->gameplayFrames;
        fight.contributors = 0;
    } else if (!fight.contributors || fight.contactFrame != play->gameplayFrames) {
        return;
    }
    const u8 fighter = FairFightFighter(play, receiver, hit);
    if (accumulated == 255 || !RiphunterFighter(play, fighter)) {
        fight.contributors = 0;
        return;
    }
    fight.contributors |= u64{1} << fighter;
}

extern "C" void Tesseract_FairFightDamageLanded(PlayState* play, Actor* actor) {
    auto& fight = current.fairFight;
    const u32 frame = play->gameplayFrames;
    if (!fight.contributors || fight.contactFrame != frame || !FairFightOwner(play, actor) || fight.spent) return;
    const u64 fighters = fight.contributors;
    fight.contributors = 0;
    const bool first = fight.lastFighter == TESS_RECRUIT_COUNT;
    if (!first && !FairFightActive(frame)) return;
    Tesseract_CreatureTell(play, actor);
    const u8 fighter = static_cast<u8>(std::countr_zero(fighters));
    if (!std::has_single_bit(fighters) ||
        (!first && fight.lastFighter != fighter && frame - fight.lastFrame <= FairFightPairWindow)) {
        fight.spent = true;
        DefenseSparks(play, actor, { 95, 235, 255, 255 });
        Notification::Emit({ .message = "Fair Fight broken! Claws back to normal.", .fitMessage = true });
        return;
    }
    if (first) {
        fight.startFrame = frame;
        Notification::Emit({ .message = "Claws +2! Have another fighter hit within 5 seconds.", .fitMessage = true });
    }
    fight.lastFrame = frame;
    fight.lastFighter = fighter;
}

static bool CreatureLightHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit, s16* away) {
    if (!Tesseract_FieldActive(play) || Tesseract_TrialRunning() || !current.room || !InRoom(play, *current.room) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || !hit->acHit || !hit->acHitInfo) return false;

    const auto* attack = hit->acHit;
    const auto* source = attack->actor;
    const auto* element = hit->acHitInfo;
    const u32 flags = element->toucher.dmgFlags;
    if (!source || !source->update || receiver->ac != source || !(attack->atFlags & AT_TYPE_PLAYER) ||
        (flags != DMG_ARROW_LIGHT && flags != DMG_MAGIC_LIGHT)) return false;

    if (source->id == ACTOR_EN_ARROW) {
        const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
        if (flags != DMG_ARROW_LIGHT || arrow.actor.params != ARROW_LIGHT || arrow.actor.parent ||
            attack != &arrow.collider.base || element != &arrow.collider.info) return false;
        // The detached arrow's flight yaw identifies the incoming direction for Link and co-op alike.
        if (away) *away = arrow.actor.world.rot.y;
        return true;
    }

    if (!away) return Tesseract_FieldLightHit(attack, element);
    return Tesseract_FieldLightShotYaw(play, attack, element, away);
}

extern "C" void Tesseract_ObserveLanternDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                                u8 accumulated) {
    auto* actor = receiver ? receiver->actor : nullptr;
    if (!play || !actor || !hit || actor->id != ACTOR_EN_WF) return;
    const auto affix = Tesseract_CreatureAffix(actor);
    if (affix != TESS_CREATURE_LANTERN_FLARE && affix != TESS_CREATURE_LAST_LANTERN) return;
    auto& wolf = *reinterpret_cast<EnWf*>(actor);
    if (wolf.lanternBroken) return;
    const u32 frame = play->gameplayFrames;
    const bool body = receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
    const bool tail = receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
    // Native damage pools the two cylinders. A later non-Light contribution cannot undo a real Light hit.
    if (!accumulated || wolf.lanternHitFrame != frame) {
        wolf.lanternHit = false;
        current.lanternWatch.pendingCopy = 0;
    }
    wolf.lanternHitFrame = frame;
    if ((body || tail) && !(wolf.colliderSpheres.base.acFlags & AC_BOUNCED) &&
        hit->acHit && (hit->acHit->atFlags & AT_HIT) && CreatureLightHit(play, receiver, hit, nullptr)) {
        wolf.lanternHit = true;
        if (FairFightFighter(play, receiver, hit) == TESS_RECRUIT_NONE &&
            hit->acHitInfo->atHit == receiver && hit->acHitInfo->atHitInfo == hit &&
            !(hit->acHit->atFlags & AT_BOUNCED)) {
            current.lanternWatch.pendingCopy = TesseractGear::WornLanternWatchCopy();
        }
    }
}

static void ObserveHauntboundLight(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    auto& wolf = *reinterpret_cast<EnWf*>(receiver->actor);
    const auto& body = wolf.colliderCylinderBody;
    const auto& tail = wolf.colliderCylinderTail;
    // Match the hurtbox Wolfos will consume. Ambiguous body/tail sources do not qualify.
    if (body.base.acFlags & AC_HIT) {
        if (receiver != &body.base || ((tail.base.acFlags & AC_HIT) &&
            (tail.info.acHit != hit->acHit || tail.info.acHitInfo != hit->acHitInfo))) return;
    } else if (receiver != &tail.base) {
        return;
    }

    s16 away;
    if (CreatureLightHit(play, receiver, hit, &away)) {
        wolf.hauntboundHitFrame = play->gameplayFrames;
        wolf.hauntboundYaw = away;
    }
}

static bool CreatureHitBearing(const Collider* receiver, const ColliderInfo* hit, const Actor* owner, s16* bearing) {
    auto* wolf = receiver->actor;
    const auto* source = receiver->ac;
    if (source->id == ACTOR_EN_ARROW) {
        *bearing = static_cast<s16>(source->world.rot.y + 0x8000);
    } else {
        Vec3f origin = source->world.pos;
        if (source != owner) {
            // Use the center of the registered hitbox, even if its actor moved after registration.
            const Vec3s* center;
            switch (source->id) {
                case ACTOR_EN_BOM: {
                    const auto& sphere = reinterpret_cast<const EnBom*>(source)->explosionColliderItems[0];
                    if (hit->acHitInfo != &sphere.info) return false;
                    center = &sphere.dim.worldSphere.center;
                    break;
                }
                case ACTOR_EN_M_THUNDER:
                case ACTOR_MAGIC_FIRE: {
                    const auto* ring = reinterpret_cast<const ColliderCylinder*>(hit->acHit);
                    if (hit->acHitInfo != &ring->info) return false;
                    center = &ring->dim.pos;
                    break;
                }
                default:
                    return false;
            }
            origin = { static_cast<f32>(center->x), static_cast<f32>(center->y), static_cast<f32>(center->z) };
        }
        if (Math_Vec3f_DistXZ(&wolf->world.pos, &origin) <= 1.0f) return false;
        *bearing = Math_Vec3f_Yaw(&wolf->world.pos, &origin);
    }
    return true;
}

extern "C" bool Tesseract_SplitTellSideHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    if (!receiver || !receiver->actor || !current.room || !InRoom(play, *current.room) || !GET_PLAYER(play) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT || !hit ||
        !hit->acHit || !hit->acHitInfo || !receiver->ac || hit->acHit->actor != receiver->ac) return false;

    const Actor* owner = RiphunterFighter(play, NativeHitFighter(play, hit));
    s16 bearing;
    if (!owner || !CreatureHitBearing(receiver, hit, owner, &bearing)) return false;
    const int side = std::abs(static_cast<int>(static_cast<s16>(bearing - receiver->actor->shape.rot.y)));
    return side >= 0x2AAA && side <= 0x5555;
}

static bool SoundingBearing(PlayState* play, const Collider* receiver, const ColliderInfo* hit, s16* bearing) {
    if ((receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !hit->acHit || !hit->acHitInfo || !receiver->ac || hit->acHit->actor != receiver->ac ||
        !(hit->acHit->atFlags & AT_TYPE_PLAYER)) return false;

    const Actor* source = receiver->ac;
    if (source->id == ACTOR_EN_ARROW) {
        const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
        if (arrow.actor.parent || arrow.isCsNut || hit->acHit != &arrow.collider.base ||
            hit->acHitInfo != &arrow.collider.info) return false;
        *bearing = static_cast<s16>(arrow.actor.world.rot.y + 0x8000);
        return true;
    }

    const Actor* owner = RiphunterFighter(play, NativeHitFighter(play, hit));
    if (!owner) return false;
    const auto* player = GET_PLAYER(play);
    if (source == &player->actor) {
        const auto& left = player->meleeWeaponQuads[0];
        const auto& right = player->meleeWeaponQuads[1];
        if ((hit->acHit != &left.base || hit->acHitInfo != &left.info) &&
            (hit->acHit != &right.base || hit->acHitInfo != &right.info)) return false;
    } else if (source == owner) {
        return Tesseract_FieldAttackBearing(play, hit->acHit, hit->acHitInfo, receiver->actor, bearing);
    }
    return CreatureHitBearing(receiver, hit, owner, bearing);
}

static bool LinkedGuardBraced(PlayState* play, const Actor* lead) {
    if (!play || !FairFightOwner(play, lead) || play->roomCtx.status || !PackLeadStanding(lead)) return false;
    const auto& wolf = *reinterpret_cast<const EnWf*>(lead);
    return wolf.action == WOLFOS_ACTION_BLOCKING && wolf.actionTimer > 0 &&
           !(wolf.colliderSpheres.base.acFlags & AC_BOUNCED);
}

static bool LinkedGuardBearing(PlayState* play, const Collider* receiver, const ColliderInfo* hit, s16* bearing) {
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const auto* source = receiver->ac;
    const auto& ctx = play->colChkCtx;
    if (!source || !source->update || source == receiver->actor || !attack || !element || attack->actor != source ||
        (source->room >= 0 && source->room != play->roomCtx.curRoom.num) ||
        (attack->atFlags & (AT_ON | AT_HIT | AT_TYPE_PLAYER)) != (AT_ON | AT_HIT | AT_TYPE_PLAYER) ||
        (element->toucherFlags & (TOUCH_ON | TOUCH_HIT)) != (TOUCH_ON | TOUCH_HIT) ||
        std::find(ctx.colAT, ctx.colAT + ctx.colATCount, attack) == ctx.colAT + ctx.colATCount) return false;

    // Resolve incoming direction before the attacker can update, turn or disappear.
    if (Tesseract_DaruniaWaveBearing(attack, element, bearing)) {
        return source == RiphunterFighter(play, TESS_RECRUIT_DARUNIA);
    }
    if (Tesseract_DaruniaMeleeContact(attack, element)) {
        return source == RiphunterFighter(play, TESS_RECRUIT_DARUNIA) &&
               CreatureHitBearing(receiver, hit, source, bearing);
    }
    if (SoundingBearing(play, receiver, hit, bearing)) return true;

    // Area attacks use the registered center. A centered blast has no frontal bearing.
    Vec3f origin;
    if (source->id == ACTOR_EN_BOM || source->id == ACTOR_EN_BOMBF) {
        if (attack->shape != COLSHAPE_JNTSPH) return false;
        const auto& blast = *reinterpret_cast<const ColliderJntSph*>(attack);
        if (blast.count != 1 || !blast.elements || element != &blast.elements[0].info) return false;
        Math_Vec3s_ToVec3f(&origin, &blast.elements[0].dim.worldSphere.center);
    } else if (source->category == ACTORCAT_NPC) {
        if (source != RiphunterFighter(play, FighterId(play, source)) || attack->shape != COLSHAPE_CYLINDER) return false;
        const auto& ring = *reinterpret_cast<const ColliderCylinder*>(attack);
        if (element != &ring.info) return false;
        // Only area casts lack a strike vector. Never infer a bearing from a missed or vertical projectile.
        if (source != Tesseract_DaruniaActor() &&
            (ring.dim.radius != 84 || (!Tesseract_FieldWaterSpell(attack, element) &&
                                       !Tesseract_FieldLightHit(attack, element)))) return false;
        Vec3s center = ring.dim.pos;
        Math_Vec3s_ToVec3f(&origin, &center);
    } else {
        // Thrown objects and reflected projectiles can carry native player-aligned damage.
        if (source == &GET_PLAYER(play)->actor || source->id == ACTOR_EN_ARROW ||
            source->id == ACTOR_MAGIC_FIRE || source->id == ACTOR_EN_M_THUNDER) return false;
        Vec3f from = source->prevPos;
        Vec3f to = source->world.pos;
        if (Math_Vec3f_DistXZ(&from, &to) <= 0.01f) return false;
        *bearing = Math_Vec3f_Yaw(&to, &from);
        return true;
    }
    auto& target = receiver->actor->world.pos;
    if (Math_Vec3f_DistXZ(&target, &origin) <= 1.0f) return false;
    *bearing = Math_Vec3f_Yaw(&target, &origin);
    return true;
}

extern "C" void Tesseract_ObserveLinkedGuard(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                              u8 accumulated) {
    if (!play || !receiver || !hit) return;
    const auto* lead = receiver->actor;
    const bool continuing = current.linkedGuardHealth && current.linkedGuardFrame == play->gameplayFrames;
    current.linkedGuardHealth = 0;
    if ((accumulated && !continuing) || accumulated == 255 || !LinkedGuardBraced(play, lead)) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(lead);
    const bool body = receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
    const bool tail = receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
    if ((!body && !tail) || (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;

    // The cylinders share one native damage pool. Never split it between unrelated contacts.
    const auto& other = body ? wolf.colliderCylinderTail : wolf.colliderCylinderBody;
    if ((other.base.acFlags & AC_HIT) &&
        (other.info.acHit != hit->acHit || other.info.acHitInfo != hit->acHitInfo)) return;
    s16 bearing;
    if (!LinkedGuardBearing(play, receiver, hit, &bearing) ||
        std::abs(static_cast<int>(static_cast<s16>(bearing - lead->shape.rot.y))) > 0x2AAA) return;
    current.linkedGuardFrame = play->gameplayFrames;
    current.linkedGuardHealth = lead->colChkInfo.health;
}

extern "C" void Tesseract_RedirectLinkedGuard(PlayState* play, Actor* lead) {
    const u8 before = current.linkedGuardHealth;
    current.linkedGuardHealth = 0;
    // Preserve at least one point on the lead. Overkill cannot be reduced by one real HP.
    if (!before || !play || current.linkedGuardFrame != play->gameplayFrames || lead->colChkInfo.health != before ||
        lead->colChkInfo.damage < 2 || lead->colChkInfo.damage > before || !LinkedGuardBraced(play, lead)) return;
    Actor* closest = nullptr;
    f32 range = 150.0f;
    for (u8 i = 1; i < current.count; ++i) {
        auto* peer = LivePackMember(current.members[i]);
        // Skip both pending damage and recently hurt peers that already restarted their guard.
        if (!peer || peer == lead || !peer->draw || peer->colorFilterTimer || peer->colChkInfo.health <= 1 ||
            peer->colChkInfo.damage || !FormationPeer(play, lead, peer, range)) continue;
        closest = peer;
        range = Actor_WorldDistXZToActor(lead, peer);
    }
    if (!closest) return;
    // Passive HP transfer only. No second attack, hurt response, contribution or kill.
    --lead->colChkInfo.damage;
    --closest->colChkInfo.health;
    Tesseract_CreatureTell(play, lead);
}

static void ObserveSounding(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    if (!Tesseract_FieldActive(play) || Tesseract_TrialRunning() || !current.room || !InRoom(play, *current.room)) return;
    auto& wolf = *reinterpret_cast<EnWf*>(receiver->actor);
    const auto& body = wolf.colliderCylinderBody;
    const auto& tail = wolf.colliderCylinderTail;
    if (body.base.acFlags & AC_HIT) {
        if (receiver != &body.base || ((tail.base.acFlags & AC_HIT) &&
            (tail.info.acHit != hit->acHit || tail.info.acHitInfo != hit->acHitInfo))) return;
    } else if (receiver != &tail.base) {
        return;
    }

    s16 bearing;
    if (SoundingBearing(play, receiver, hit, &bearing) &&
        std::abs(static_cast<int>(static_cast<s16>(bearing - wolf.actor.shape.rot.y))) > 0x4000) {
        wolf.soundingHitFrame = play->gameplayFrames;
        wolf.soundingHitYaw = bearing;
    }
}

extern "C" void Tesseract_GrudgingStagger(PlayState* play, Actor* wolf, const ColliderInfo* hit,
                                          const ColliderInfo* other) {
    if (!current.room || Tesseract_CreatureAffix(wolf) != TESS_CREATURE_GRUDGING || !InRoom(play, *current.room) ||
        !LivePackMember(current.members[0]) || !GET_PLAYER(play)) return;

    // Native damage is shared by both cylinders. Credit a fighter only if all contacts agree on the owner.
    const u8 fighter = NativeHitFighter(play, hit);
    if (fighter >= TESS_RECRUIT_COUNT || (other && NativeHitFighter(play, other) != fighter)) return;
    if (auto* owner = RiphunterFighter(play, fighter)) {
        current.grudgingStagger = { owner, play->gameplayFrames, fighter };
    }
}

extern "C" void Tesseract_AshenPackmateDefeated(PlayState* play, Actor* keese, const ColliderInfo* hit) {
    if (!current.room || !InRoom(play, *current.room) || !GET_PLAYER(play) ||
        Tesseract_CreatureAffix(current.members[0].actor) != TESS_CREATURE_ASHEN_WITNESSES) return;
    Actor* lead = LivePackMember(current.members[0]);
    const Member* peer = Find(keese);
    if (!lead || !peer || peer == &current.members[0] || !peer->prepared || peer->defeated ||
        keese->id != ACTOR_EN_FIREFLY || keese->room != current.room->room || keese->colChkInfo.health ||
        Actor_WorldDistXYZToActor(lead, keese) > 130.0f ||
        hit != &reinterpret_cast<EnFirefly*>(keese)->collider.elements[0].info) return;

    const u8 fighter = NativeHitFighter(play, hit);
    if (auto* recipient = RiphunterFighter(play, fighter)) {
        current.ashenMarks[fighter] = { recipient, play->gameplayFrames };
        Tesseract_CreatureTell(play, lead);
        DefenseSparks(play, recipient, { 255, 137, 84, 255 });
    }
}

static bool NativeWolfosClaw(const Collider* attack, const ColliderInfo* element) {
    if (!attack || !attack->actor || attack->actor->id != ACTOR_EN_WF || !element ||
        !(attack->atFlags & AT_TYPE_ENEMY)) return false;
    const auto& wolf = *reinterpret_cast<const EnWf*>(attack->actor);
    return attack == &wolf.colliderSpheres.base &&
           (element == &wolf.colliderSpheresElements[0].info || element == &wolf.colliderSpheresElements[1].info);
}

extern "C" bool Tesseract_IsSunderingDive(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    if (!attack || !attack->actor || attack->actor->id != ACTOR_EN_EIYER || !current.room ||
        !InRoom(play, *current.room) || Tesseract_CreatureAffix(attack->actor) != TESS_CREATURE_SUNDERING ||
        (attack->atFlags & (AT_ON | AT_TYPE_ENEMY)) != (AT_ON | AT_TYPE_ENEMY)) return false;
    const auto& stinger = *reinterpret_cast<const EnEiyer*>(attack->actor);
    return stinger.actionFunc == EnEiyer_DiveAttack && attack == &stinger.collider.base &&
           element == &stinger.collider.info;
}

extern "C" void Tesseract_DimmingWardStrike(PlayState* play, const Collider* attack, const Actor* target,
                                          const ColliderInfo* element) {
    if (!current.affix || current.affix->id != TESS_CREATURE_DIMMING_WARDS || !attack || !target) return;
    auto* attacker = attack->actor;
    if (!attacker || attacker->id != ACTOR_EN_WF || !CastOwnerActive(play, attacker)) return;
    auto& wolf = *reinterpret_cast<EnWf*>(attacker);
    // Absorbing wards retain the native registered collider, whose only attacking elements are its claws.
    if (element && !NativeWolfosClaw(attack, element)) return;
    // Both claw windows are part of the same committed native slash.
    if (wolf.dimmingSlashSpent || wolf.action != WOLFOS_ACTION_SLASH || wolf.slashStatus <= 0 ||
        attack != &wolf.colliderSpheres.base || !(attack->atFlags & AT_TYPE_ENEMY)) return;
    const u8 fighter = FighterId(play, target);
    if (fighter >= TESS_RECRUIT_COUNT || !Tesseract_FieldDimWard(play, fighter, target, attack, element == nullptr)) return;
    wolf.dimmingSlashSpent = true;
    Tesseract_CreatureTell(play, attacker);
    DefenseSparks(play, const_cast<Actor*>(target), { 174, 143, 220, 255 });
}

extern "C" u8 Tesseract_ThirdBeatStagger(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    // The native HP caller has already consumed AC_HIT. Its local collider and element still identify this hit.
    return receiver && hit && current.room && InRoom(play, *current.room) &&
           !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) &&
           (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
           NativeWolfosClaw(hit->acHit, hit->acHitInfo) && receiver->ac == hit->acHit->actor &&
           (Tesseract_CreatureAffix(receiver->ac) == TESS_CREATURE_THIRD_BEAT ||
            (Tesseract_CreatureAffix(receiver->ac) == TESS_CREATURE_RAISED_HEEL &&
             RaisedHeelContact(reinterpret_cast<const EnWf*>(receiver->ac), play->gameplayFrames))) &&
           hit->acHitInfo->toucher.effect == HIT_SPECIAL_EFFECT_KNOCKBACK ? 8 : 0;
}

extern "C" bool Tesseract_GroundedShockHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    const auto* target = receiver->actor;
    const auto& shock = current.hazards[0];
    if (!target || target->room != play->roomCtx.curRoom.num || play->roomCtx.status ||
        play->transitionTrigger || play->transitionMode || !current.affix ||
        (current.affix->id != TESS_CREATURE_CRACKED_FLOOR && current.affix->id != TESS_CREATURE_SECOND_BELL) ||
        !shock.registered || hit->acHit != &shock.collider.base || hit->acHitInfo != &shock.collider.info ||
        receiver->ac != shock.collider.base.actor || !CastOwnerActive(play, receiver->ac) ||
        (shock.collider.base.atFlags & (AT_ON | AT_TYPE_ENEMY | AT_HIT)) != (AT_ON | AT_TYPE_ENEMY | AT_HIT) ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE | BUMP_NO_AT_INFO)) != BUMP_HIT) return false;

    // Companion movement snaps to floor geometry without maintaining the player's ground flag.
    auto floor = target->world.pos;
    if (!SafeFloor(play, floor, true) || std::fabs(floor.y - target->world.pos.y) > 4.0f ||
        std::fabs(floor.y - shock.point.y) > 4.0f) return false;
    auto origin = shock.point;
    origin.y += 6.0f;
    floor.y += 6.0f;
    return ClearLine(play, origin, floor);
}

static bool BorrowedBladeActive(u32 frame) {
    return frame - current.borrowedBladeFrom < current.borrowedBladeUntil - current.borrowedBladeFrom;
}

extern "C" void Tesseract_CreaturePackmateParried(PlayState* play, const Collider* attack,
                                                const ColliderInfo* element) {
    if (!current.room || !InRoom(play, *current.room) || Tesseract_TrialRunning() ||
        Tesseract_CreatureAffix(current.members[0].actor) != TESS_CREATURE_BORROWED_BLADE ||
        !NativeWolfosClaw(attack, element)) return;
    const Member* peer = Find(attack->actor);
    Actor* lead = LivePackMember(current.members[0]);
    if (!lead || !peer || peer == &current.members[0] || !LivePackMember(*peer)) return;
    const u32 frame = play->gameplayFrames;
    // Both native guard paths activate on the next collision pass.
    if (!BorrowedBladeActive(frame)) current.borrowedBladeFrom = frame + 1;
    current.borrowedBladeUntil = frame + 1 + BorrowedBladeTicks;
    Tesseract_CreatureTell(play, lead);
    DefenseSparks(play, lead, { 255, 200, 112, 255 });
}

extern "C" void Tesseract_SuddenSilenceGuard(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    if (!current.affix || current.affix->id != TESS_CREATURE_SUDDEN_SILENCE) return;
    // A later timed guard supersedes an earlier counter, even when it catches an ordinary claw.
    current.suddenSilenceGuard = false;
    current.suddenSilenceSwordReceiver = nullptr;
    const auto& bolt = current.hazards[0];
    if (!bolt.registered || attack != &bolt.collider.base || element != &bolt.collider.info ||
        !CastOwnerActive(play, attack->actor)) return;

    current.suddenSilenceGuardFrame = play->gameplayFrames;
    current.suddenSilenceGuard = true;
}

extern "C" void Tesseract_ObserveSuddenSilenceDamage(PlayState* play, const Collider* receiver,
                                                   const ColliderInfo* hit) {
    if (!current.suddenSilenceGuard) return;
    const u32 age = play->gameplayFrames - current.suddenSilenceGuardFrame;
    const Actor* actor = receiver->actor;
    if (age == 0 || age > 30 || !Tesseract_HeroShieldCounterReady(play, actor) ||
        !CastOwnerActive(play, actor) || Tesseract_CreatureAffix(actor) != TESS_CREATURE_SUDDEN_SILENCE ||
        actor->id != ACTOR_EN_WF || (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const bool body = receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
    const bool tail = receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
    if ((!body && !tail) || (wolf.colliderSpheres.base.acFlags & AC_BOUNCED)) return;

    const auto& lead = *GET_PLAYER(play);
    const auto& first = lead.meleeWeaponQuads[0];
    const auto& second = lead.meleeWeaponQuads[1];
    const bool leadSword = (hit->acHit == &first.base && hit->acHitInfo == &first.info) ||
                           (hit->acHit == &second.base && hit->acHitInfo == &second.info);
    if (!leadSword || receiver->ac != &lead.actor || !(hit->acHit->atFlags & AT_TYPE_PLAYER) ||
        !(hit->acHitInfo->toucher.dmgFlags & DMG_SWORD)) return;

    // The damage pass pools both cylinders. Keep the exact sword contact even when the other adds damage.
    current.suddenSilenceHitFrame = play->gameplayFrames;
    current.suddenSilenceSwordReceiver = receiver;
    current.suddenSilenceSwordElement = hit->acHitInfo;
}

void TesseractGear::ClearWardNeedleTarget() {
    current.wardNeedle = {};
}

static bool StingturnWolfosCastPending(PlayState* play, const EnWf& wolf) {
    const auto affix = Tesseract_CreatureAffix(&wolf.actor);
    const u32 frame = play->gameplayFrames;
    if (affix == TESS_CREATURE_ROOTCALLING) {
        return current.rootcall.markUntil && static_cast<s32>(current.rootcall.markUntil - frame) > 0;
    }
    if (affix == TESS_CREATURE_MASKWEAVING) {
        return current.maskWardUntil && static_cast<s32>(current.maskWardUntil - frame) > 0;
    }
    if (affix == TESS_CREATURE_WOVEN_CAGE) return WovenCageLive(play, &wolf.actor);
    const bool authoredCast = IsCreatureCast(affix) || affix == TESS_CREATURE_SECOND_BELL ||
        affix == TESS_CREATURE_LONG_SHADOW || affix == TESS_CREATURE_RETURNING_SPARKS ||
        affix == TESS_CREATURE_BROKEN_TEETH;
    return authoredCast && wolf.affixTicks > wolf.affixActiveTicks;
}

extern "C" bool Tesseract_WolfosInterruptibleCast(const Actor* actor) {
    if (!actor || actor->id != ACTOR_EN_WF || actor->freezeTimer || !CastOwnerActive(gPlayState, actor)) return false;
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    return wolf.action == WOLFOS_ACTION_AFFIX && StingturnWolfosCastPending(gPlayState, wolf);
}

extern "C" void Tesseract_ObserveWolfosStingturn(PlayState* play, const Collider* receiver,
                                                 const ColliderInfo* hit, u8 accumulated) {
    const Actor* actor = receiver->actor;
    if (actor->id != ACTOR_EN_WF || !CastOwnerActive(play, actor) || actor->freezeTimer) return;
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    if (wolf.action != WOLFOS_ACTION_AFFIX || !StingturnWolfosCastPending(play, wolf)) return;

    const bool recorded = current.stingturnVictim == actor && current.stingturnContactFrame == play->gameplayFrames;
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const bool body = receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
    const bool tail = receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
    // The needle's AT report can name a later overlapping enemy. This receipt belongs to this Wolfos.
    const bool softContact = (body || tail) &&
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
        !(wolf.colliderSpheres.base.acFlags & AC_BOUNCED) &&
        attack && (attack->atFlags & (AT_HIT | AT_TYPE_PLAYER)) == (AT_HIT | AT_TYPE_PLAYER) &&
        receiver->ac == attack->actor;
    if (softContact) Tesseract_CrazegripNeedleContact(play, attack, element);
    const u32 wardCopy = softContact ? TesseractGear::WardNeedleContact(play, attack, element) : 0;
    const bool needle = wardCopy || (softContact && Tesseract_FieldStingturnNeedle(play, attack, element));
    if (!needle || (accumulated && (!recorded || current.stingturnNeedle != attack))) {
        if (recorded) current.stingturnNeedle = nullptr;
        return;
    }
    if (!accumulated) {
        auto& ward = current.wardNeedle;
        ward.pendingCopy = wardCopy;
        if (wardCopy) ward.wearer = attack->actor;
    }
    current.stingturnVictim = actor;
    current.stingturnNeedle = attack;
    current.stingturnContactFrame = play->gameplayFrames;
}

extern "C" s16 Tesseract_ConfirmWolfosStingturn(PlayState* play, Actor* actor) {
    if (current.stingturnVictim != actor || !current.stingturnNeedle ||
        current.stingturnContactFrame != play->gameplayFrames || !CastOwnerActive(play, actor) ||
        !StingturnWolfosCastPending(play, *reinterpret_cast<const EnWf*>(actor))) return 0;
    current.stingturnNeedle = nullptr;
    // EnWf_Update confirms AFFIX -> DAMAGED, actual HP loss and survival before this call.
    auto& ward = current.wardNeedle;
    if (ward.pendingCopy && ward.pendingCopy == TesseractGear::WornWardNeedleCopy() &&
        ward.wearer == RiphunterFighter(play, TESS_RECRUIT_SHEIK) && RiphunterFighter(play, TESS_RECRUIT_NONE)) {
        ward.target = actor;
        ward.copy = ward.pendingCopy;
        ward.frame = play->gameplayFrames;
    }
    ward.pendingCopy = 0;
    return TesseractGear::WornStingturn() ? TesseractGear::StingturnRecastUpdates : 0;
}

extern "C" void Tesseract_SuddenSilenceCounter(PlayState* play, Actor* actor) {
    const auto* receiver = current.suddenSilenceSwordReceiver;
    if (!current.suddenSilenceGuard || !receiver || current.suddenSilenceHitFrame != play->gameplayFrames ||
        !CastOwnerActive(play, actor) || receiver->actor != actor) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const auto& hit = (receiver == &wolf.colliderCylinderBody.base) ? wolf.colliderCylinderBody.info
                                                                   : wolf.colliderCylinderTail.info;
    // Native intake cleared AC_HIT, but the receiver's element still identifies the contributing contact.
    if ((receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        receiver->ac != &GET_PLAYER(play)->actor || hit.acHitInfo != current.suddenSilenceSwordElement) return;

    current.suddenSilenceGuard = false;
    current.suddenSilenceSwordReceiver = nullptr;
    current.suddenSilenceFrame = play->gameplayFrames;
    current.suddenSilenceActive = true;
    Tesseract_CreatureTell(play, actor);
    DefenseSparks(play, actor, { 172, 212, 255, 255 });
}

extern "C" Actor* Tesseract_GrudgingTarget(PlayState* play, const Actor* hunter, u32* staggerFrame) {
    const auto& stagger = current.grudgingStagger;
    if (!stagger.actor || !current.room || Tesseract_CreatureAffix(hunter) != TESS_CREATURE_GRUDGING || !InRoom(play, *current.room) ||
        play->gameplayFrames - stagger.frame >= GrudgingWindow || Player_InCsMode(play) ||
        play->roomCtx.status || play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        hunter != LivePackMember(current.members[0])) return nullptr;
    auto* target = RiphunterFighter(play, stagger.fighter);
    if (target != stagger.actor || !PackmatesClose(play, current.members[0].actor, target, 160.0f)) return nullptr;
    *staggerFrame = stagger.frame;
    return target;
}

extern "C" Actor* Tesseract_KeeseMarkedTarget(PlayState* play, const Actor* keese) {
    auto& mark = current.markedPrey;
    if (!mark.actor || Tesseract_CreatureAffix(keese) != TESS_CREATURE_MARKED_PREY || !CastOwnerActive(play, keese)) {
        return nullptr;
    }
    if (RiphunterFighter(play, mark.fighter) != mark.actor) mark = {};
    return mark.actor;
}

extern "C" void Tesseract_KeeseEndMarkedApproach(const Actor* keese) {
    if (keese == current.members[0].actor) current.markedPrey = {};
}

static bool NearPotionUser(Actor* keese, Actor* user) {
    return Actor_WorldDistXZToActor(keese, user) < PotionWatchRange &&
           std::fabs(keese->world.pos.y - user->world.pos.y) < PotionWatchHeight;
}

extern "C" void Tesseract_EmergencyPotionCommitted(PlayState* play, u8 recipient) {
    if (!play || !gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < TesseractGear::LegendaryRecoveryRules ||
        recipient >= TESS_RECRUIT_COUNT || !current.room || !current.affix || !current.remaining ||
        current.emergencyPotionUsed || !InRoom(play, *current.room) || play->roomCtx.status ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        Tesseract_TrialRunning() || !RiphunterFighter(play, TESS_RECRUIT_RAURU) ||
        std::none_of(current.members, current.members + current.count, LivePackMember)) return;

    current.emergencyPotionUsed = true;
    auto& until = current.frostSlowUntil[recipient];
    if (until && static_cast<s32>(until - play->gameplayFrames) > 0 && TesseractGear::WornSmallMercy()) {
        until = 0;
        current.spareStep[recipient] = {};
        GrantHearthGift(play, recipient);
        if (recipient != TESS_RECRUIT_RAURU && TesseractGear::WornCleanSpring()) {
            auto& wearerUntil = current.frostSlowUntil[TESS_RECRUIT_RAURU];
            const s32 remaining = static_cast<s32>(wearerUntil - play->gameplayFrames);
            if (wearerUntil && remaining > 1) {
                auto& recovery = current.spareStep[TESS_RECRUIT_RAURU];
                const u32 previousUntil = wearerUntil;
                wearerUntil = play->gameplayFrames + (remaining + 1) / 2;
                if (recovery.wearer == RiphunterFighter(play, TESS_RECRUIT_RAURU) &&
                    recovery.until == previousUntil) {
                    recovery.until = wearerUntil;
                }
            }
        }
        if (TesseractGear::WornSecondBreath()) {
            Tesseract_RestoreMana(TESS_RECRUIT_RAURU, TesseractGear::SecondBreathManaRefund);
        }
    }
}

extern "C" s32 Tesseract_HearthGiftPoisonResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    const auto& ward = current.hearthGift;
    return recipient && recipient == ward.recipient && fighter == ward.fighter && HearthGiftActive(play)
               ? TesseractGear::HearthGiftResistance : 0;
}

void TesseractGear::InvalidateWatchtowerCopy(u32 copy) {
    if (current.sparkWindup.watchtowerCopy == copy) current.sparkWindup.watchtowerCopy = 0;
    auto& aim = current.hazards[0].sparkAim;
    if (aim.watchtowerCopy == copy) aim.watchtowerCopy = 0;
}

void TesseractGear::ClearHearthGiftCopy(u32 copy) {
    if (current.hearthGift.copy == copy) current.hearthGift = {};
}

extern "C" void Tesseract_CreatureAllyRevived(PlayState* play, u8 fighter) {
    if (play && play == gPlayState) Tesseract_ClearTetherSalveFighter(fighter);
    if (play && play == gPlayState && current.hearthGift.copy &&
        (fighter == TESS_RECRUIT_RAURU || fighter == current.hearthGift.fighter)) {
        current.hearthGift = {};
    }
    // A Fairy can leave a living companion below its pre-hit HP. Retire that contact before the HP callback.
    if (play && play == gPlayState && current.affix && current.affix->id == TESS_CREATURE_BURIED_HOOK &&
        current.hazards[0].sparkTarget == fighter) {
        current.hazards[0].registered = false;
        current.buriedHook = {};
    }
    auto* wolf = current.members[0].actor;
    if (!play || play != gPlayState || !current.room || !InRoom(play, *current.room) ||
        Tesseract_CreatureAffix(wolf) != TESS_CREATURE_REVIVERS_BANE || wolf != LivePackMember(current.members[0]) ||
        play->roomCtx.status || play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        Tesseract_TrialRunning() || fighter >= TESS_RECRUIT_COUNT) return;

    // Commit-time proximity only. A companion's actor can still be in its down pose until its next update.
    auto* player = GET_PLAYER(play);
    if (!player || !player->actor.update || gSaveContext.health <= 0 ||
        (player->stateFlags1 & PLAYER_STATE1_DEAD)) return;
    Actor* ally = &player->actor;
    if (fighter) {
        TesseractFighterSheet sheet{};
        if (!Tesseract_IsInParty(fighter) || !Tesseract_GetFighterSheet(fighter, &sheet) ||
            sheet.currentHp <= 0) return;
        ally = Tesseract_ActiveCompanion(fighter, true);
        if (!ally || !ally->update || ally->init || ally->room != play->roomCtx.curRoom.num) return;
    }
    if (!PackmatesClose(play, wolf, ally, 160.0f)) return;

    current.reviversBaneFrame = play->gameplayFrames;
    current.reviversBaneActive = true;
    Tesseract_CreatureTell(play, wolf);
    Audio_PlayActorSound2(wolf, NA_SE_EN_WOLFOS_CRY);
}

extern "C" void Tesseract_CreatureSupplyCommitted(PlayState* play, u8 fighter, bool potion) {
    if (!play || !gSaveContext.ship.tesseractEnabled || !current.room || !InRoom(play, *current.room) ||
        play->roomCtx.status || play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        fighter >= TESS_RECRUIT_COUNT) return;
    const auto affix = Tesseract_CreatureAffix(current.members[0].actor);
    if (affix == TESS_CREATURE_POUCHSNIFF) {
        auto* hero = GET_PLAYER(play);
        Actor* actor = fighter == 0 ? (hero ? &hero->actor : nullptr) :
                       Tesseract_IsInParty(fighter) ? Tesseract_ActiveCompanion(fighter, true) : nullptr;
        if (actor && actor->update) current.pouchSupply = { actor, play->gameplayFrames, fighter };
    } else if (potion && affix == TESS_CREATURE_POTION_WATCH && !Tesseract_TrialRunning()) {
        auto* keese = LivePackMember(current.members[0]);
        auto* user = RiphunterFighter(play, fighter);
        // A manual drink commits before the stock end animation releases player control.
        if (keese && user && NearPotionUser(keese, user)) {
            current.potionWatch = { user, play->gameplayFrames, fighter };
            current.potionWatchTicks = PotionWatchTurnTicks;
        }
    }
}

extern "C" bool Tesseract_KeeseTurnToRemedy(PlayState* play, Actor* keese) {
    auto& watch = current.potionWatch;
    if (!watch.actor || Tesseract_CreatureAffix(keese) != TESS_CREATURE_POTION_WATCH ||
        (keese->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) || (keese->bgCheckFlags & BGCHECKFLAG_WALL) ||
        !CastOwnerActive(play, keese)) return false;
    auto* user = RiphunterFighter(play, watch.fighter);
    if (play->gameplayFrames - watch.frame >= PotionWatchWindow || user != watch.actor || !NearPotionUser(keese, user)) {
        watch = {};
        current.potionWatchTicks = 0;
        return false;
    }
    if (current.potionWatchTicks == PotionWatchTurnTicks) {
        DefenseSparks(play, keese, PotionWatchColor);
        Audio_PlayActorSound2(keese, NA_SE_EN_FFLY_FLY);
        Tesseract_CreatureTell(play, keese);
    }
    Math_ScaledStepToS(&keese->shape.rot.y, Actor_WorldYawTowardActor(keese, user), 0xA00);
    if (--current.potionWatchTicks == 0) watch = {};
    return true;
}

extern "C" Actor* Tesseract_PouchsniffTarget(PlayState* play, const Actor* hunter, u32* useFrame) {
    const auto& use = current.pouchSupply;
    if (!use.actor || !current.room || !InRoom(play, *current.room) ||
        Tesseract_CreatureAffix(hunter) != TESS_CREATURE_POUCHSNIFF || hunter != LivePackMember(current.members[0]) ||
        play->gameplayFrames - use.frame >= PouchsniffWindow || Player_InCsMode(play) || play->roomCtx.status ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF) return nullptr;
    auto* target = RiphunterFighter(play, use.fighter);
    if (target != use.actor || !PackmatesClose(play, current.members[0].actor, target, 160.0f)) return nullptr;
    *useFrame = use.frame;
    return target;
}

extern "C" void Tesseract_ClearMoonlitSlow(PlayState* play, const Actor* source) {
    if (Tesseract_CreatureAffix(source) != TESS_CREATURE_ORDINARY) {
        Tesseract_RecruitSlow(play, TESS_RECRUIT_NONE, true);
    }
}

extern "C" bool Tesseract_RecruitSlow(PlayState* play, u8 fighter, bool clear) {
    if (!gSaveContext.ship.tesseractEnabled || fighter >= TESS_RECRUIT_COUNT || !current.room ||
        !InRoom(play, *current.room)) return false;
    auto& until = current.frostSlowUntil[fighter];
    if (!until || static_cast<s32>(until - play->gameplayFrames) <= 0) return false;
    if (clear) {
        until = 0;
        current.spareStep[fighter] = {};
    }
    return true;
}

extern "C" bool Tesseract_RecruitPoison(PlayState* play, u8 fighter, bool clear) {
    if (!gSaveContext.ship.tesseractEnabled || fighter >= TESS_RECRUIT_COUNT || !current.room ||
        !InRoom(play, *current.room) || !current.poisonFrames[fighter]) return false;
    if (clear) {
        current.poisonFrames[fighter] = 0;
        current.strongPoison[fighter] = false;
    }
    return true;
}

extern "C" void Tesseract_CreatureMarkDodgeRewardSlash(PlayState* play, Actor* actor) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if ((affix != TESS_CREATURE_SECOND_THRUST && !Tesseract_HeroDodgeRewardsInterested(play)) ||
        affix == TESS_CREATURE_ORDINARY ||
        !CastOwnerActive(play, actor) || !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || actor->freezeTimer) return;
    auto* player = GET_PLAYER(play);
    auto focus = actor->world.pos;
    focus.y += 25.0f;
    if (player->focusActor != actor || Tesseract_PlayerDodging(player) ||
        std::abs(int(s16(Actor_WorldYawTowardActor(actor, &player->actor) - actor->shape.rot.y))) > 0x3000 ||
        !PackmatesClose(play, actor, &player->actor, 110.0f) || !CreatureCueVisible(play, focus, 8.0f) ||
        !ClearLine(play, player->actor.focus.pos, focus) || !ClearLine(play, play->view.eye, focus)) return;
    Mark(play, focus, { 255, 190, 85, 255 });
    Tesseract_HeroMarkDodgeRewardTell(play, actor);
}

extern "C" bool Tesseract_ObserveChaserDodge(PlayState* play, Actor* wolf, bool started, f32 slashFrame) {
    auto& chase = current.chaser;
    auto* player = GET_PLAYER(play);
    if (!current.room || !InRoom(play, *current.room) || wolf != LivePackMember(current.members[0]) ||
        !player || Player_InCsMode(play) || play->roomCtx.status || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        play->transitionMode != TRANS_MODE_OFF) {
        chase = {};
        return false;
    }
    auto* target = RiphunterFighter(play, TESS_RECRUIT_NONE);
    if (target != chase.target) chase = {};
    if (!target) return false;

    const u32 frame = play->gameplayFrames;
    const bool dodging = Tesseract_PlayerDodging(player);
    const auto& position = target->world.pos;
    if (started) {
        chase.target = target;
        chase.dodging = chase.escaped = false;
        const s16 angle = Actor_WorldYawTowardActor(wolf, target) - wolf->shape.rot.y;
        chase.tracking = !dodging && (wolf->bgCheckFlags & BGCHECKFLAG_GROUND) &&
                         (target->bgCheckFlags & BGCHECKFLAG_GROUND) && std::abs(static_cast<int>(angle)) <= 0x3000 &&
                         PackmatesClose(play, wolf, target, 110.0f);
        if (!chase.tracking) return false;
        chase.tellFrame = chase.sampleFrame = frame;
        chase.tellOrigin = wolf->world.pos;
        chase.tellTarget = position;
        Tesseract_CreatureTell(play, wolf);
        return true;
    }
    if (!chase.tracking) return false;
    if (slashFrame < 0.0f || wolf->freezeTimer || !(wolf->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        frame - chase.sampleFrame != 1 || frame - chase.tellFrame > 22) {
        chase.tracking = false;
        return false;
    }
    chase.sampleFrame = frame;
    if (!chase.dodging && dodging && slashFrame < 9.0f) {
        chase.dodging = true;
        chase.dodgeOrigin = target->prevPos;
    }
    if (chase.dodging && dodging && !chase.escaped) {
        const f32 x = chase.tellTarget.x - chase.tellOrigin.x;
        const f32 z = chase.tellTarget.z - chase.tellOrigin.z;
        const f32 length = std::hypot(x, z);
        const f32 outward = (position.x - chase.dodgeOrigin.x) * x + (position.z - chase.dodgeOrigin.z) * z;
        auto floor = Vec3f{ position.x, chase.tellTarget.y, position.z };
        chase.escaped = length > 0.0f && outward >= 16.0f * length && SafeFloor(play, floor);
    }
    // The collision pass for the first claw interval has finished by this sample.
    if (slashFrame >= 14.0f) {
        if (chase.escaped) {
            const bool repeat = chase.dodges && frame - chase.lastDodge < ChaserRepeatWindow;
            chase.dodges = repeat ? 2 : 1;
            chase.lastDodge = frame;
        }
        chase.tracking = false;
    }
    return false;
}

extern "C" void Tesseract_CreatureCastCommitted(PlayState* play, u8 fighter) {
    if (fighter >= TESS_RECRUIT_COUNT || !current.affix || current.affix->id != TESS_CREATURE_DRY_WELLSPRING ||
        !InRoom(play, *current.room)) return;
    if (fighter == 0) {
        // The native spell cutscene still prevents Link from taking a hit at commitment.
        current.leadCastPending = Tesseract_CreatureAffix(current.members[0].actor) == TESS_CREATURE_DRY_WELLSPRING;
    } else {
        current.recentCastUntil[fighter] = play->gameplayFrames + 105;
    }
}

extern "C" void Tesseract_CreatureLeadCastEnded(PlayState* play, bool recovered) {
    if (!current.leadCastPending) return;
    current.leadCastPending = false;
    if (recovered && Tesseract_CreatureAffix(current.members[0].actor) == TESS_CREATURE_DRY_WELLSPRING &&
        InRoom(play, *current.room)) current.recentCastUntil[0] = play->gameplayFrames + 105;
}

extern "C" void Tesseract_CreatureLightAttack(PlayState* play, u8 fighter, const Actor* attack) {
    if (fighter >= TESS_RECRUIT_COUNT || !current.affix || current.affix->id != TESS_CREATURE_STOLEN_LIGHT ||
        !InRoom(play, *current.room)) return;
    auto& light = current.stolenLight[fighter];
    light.attack = light.next ? attack : nullptr;
    light.next = false;
}

extern "C" void Tesseract_CreatureWaterHit(PlayState* play, Actor* target) {
    const auto id = Tesseract_CreatureAffix(target);
    const bool returning = id == TESS_CREATURE_RETURNING_TIDES;
    if ((id != TESS_CREATURE_FLOOD_MARK && id != TESS_CREATURE_TEMPERED_ASH && !returning) ||
        !InRoom(play, *current.room)) return;
    if ((id == TESS_CREATURE_FLOOD_MARK || returning) && !current.floodReleased) {
        if (returning && !ReturningTidesLive(play, target)) return;
        StartSuffixField(play, target, 53, 13);
        current.floodReleased = true;
        if (returning && current.suffixField.ticks) {
            StartHazard(play, target, current.returningTides.wave, current.suffixField.point, 0, current.suffixField.ticks);
        }
    } else if (id == TESS_CREATURE_TEMPERED_ASH && current.temperedAsh) {
        current.temperedAsh = false;
        DefenseSparks(play, target, { 132, 224, 255, 255 });
    }
}

extern "C" void Tesseract_CreatureInterrupted(PlayState* play, Actor* actor) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (affix == TESS_CREATURE_UNSPENT_WRATH && CastOwnerActive(play, actor)) {
        const int stacks = UnspentWrathBonus(play) + 1;
        current.unspentWrath = static_cast<u8>(std::min(stacks, int(UnspentWrathCap)));
        current.unspentWrathFrame = play->gameplayFrames;
        Tesseract_CreatureTell(play, actor);
        DefenseSparks(play, actor, UnspentWrathColor);
        return;
    }
    if (affix == TESS_CREATURE_QUICK_RESET && actor->id == ACTOR_EN_WF && CastOwnerActive(play, actor)) {
        reinterpret_cast<EnWf*>(actor)->quickResetPending = true;
        return;
    }
    if (affix == TESS_CREATURE_MOTESPUN) {
        current.motespun = {};
        return;
    }
    if (IsWolfosChannel(affix)) {
        // The hit already replaced the channel action, so there is no delayed release to cancel.
        DefenseSparks(play, actor, { 98, 247, 205, 255 });
        return;
    }
    if (affix == TESS_CREATURE_WOVEN_CAGE) {
        current.wovenCage = {};
        return;
    }
    if (affix == TESS_CREATURE_MASKWEAVING && current.maskWardUntil) {
        current.maskWardUntil = 0;
        DefenseSparks(play, actor, MaskWardColor);
        return;
    }
    if (affix == TESS_CREATURE_ROOTCALLING && current.rootcall.markUntil) {
        current.rootcall = {};
        return;
    }
    if (affix != TESS_CREATURE_SOOT_RING || !InRoom(play, *current.room) || current.smokeReleased) return;
    current.smokeReleased = true;
    StartSuffixField(play, actor, 27, 24);
}

namespace {
f32 RallyingCryDamage(PlayState* play, const Collider* attack, const Collider* target, const ColliderInfo* hit,
                      f32 damage) {
    if (!current.rallyMember || damage <= 1.0f || !(attack->atFlags & AT_TYPE_PLAYER) || !attack->actor ||
        (target->acFlags & (AC_HARD | AC_NO_DAMAGE)) || !(target->acFlags & AC_HIT) ||
        !(hit->bumperFlags & BUMP_HIT) || (hit->bumperFlags & BUMP_NO_DAMAGE) ||
        hit->acHit != attack || !hit->acHitInfo) return damage;
    const auto& member = current.members[current.rallyMember];
    auto* ally = LivePackMember(member);
    if (!ally || ally != target->actor || ally->freezeTimer > 1 ||
        !LivePackMember(current.members[0]) || play->gameplayFrames >= member.packOrderUntil) return damage;
    const auto* wolf = reinterpret_cast<const EnWf*>(ally);
    const bool body = target == &wolf->colliderCylinderBody.base && hit == &wolf->colliderCylinderBody.info;
    const bool tail = target == &wolf->colliderCylinderTail.base && hit == &wolf->colliderCylinderTail.info;
    if ((!body && !tail) || (wolf->colliderSpheres.base.acFlags & AC_BOUNCED) ||
        wolf->action < WOLFOS_ACTION_WAIT) return damage;
    return std::max(1.0f, damage - 1.0f);
}

f32 EmptyBannerDamage(const Collider* attack, const Collider* target, const ColliderInfo* hit, f32 damage) {
    auto* lead = LivePackMember(current.members[0]);
    if (!lead || lead != target->actor || lead->id != ACTOR_EN_WF || lead->freezeTimer > 1 ||
        !(attack->atFlags & AT_TYPE_PLAYER) || !attack->actor ||
        (target->acFlags & (AC_HARD | AC_NO_DAMAGE))) return damage;

    const auto* wolf = reinterpret_cast<const EnWf*>(lead);
    if (wolf->action != WOLFOS_ACTION_BLOCKING || target != &wolf->colliderCylinderBody.base ||
        hit != &wolf->colliderCylinderBody.info || hit->acHit != attack ||
        (wolf->colliderSpheres.base.acFlags & AC_BOUNCED)) return damage;

    const s16 approach = attack->actor->id == ACTOR_EN_ARROW
                            ? static_cast<s16>(attack->actor->world.rot.y + 0x8000)
                            : Actor_WorldYawTowardActor(lead, attack->actor);
    if (std::abs(static_cast<int>(static_cast<s16>(approach - lead->shape.rot.y))) > 0x3000) return damage;

    // Despawn and temporary loss of targeting do not count as pack defeats.
    const auto* first = std::begin(current.members) + 1;
    const auto* last = std::begin(current.members) + current.count;
    const auto fallen = std::count_if(first, last, [](const Member& member) {
        return member.prepared && member.defeated;
    });
    return damage - std::min(std::floor(damage * 0.5f), static_cast<f32>(fallen));
}
}

static u8 ShortFuseFighter(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    const u8 fighter = NativeHitFighter(play, hit);
    const auto* owner = RiphunterFighter(play, fighter);
    if (!owner) return TESS_RECRUIT_COUNT;
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const auto flags = element->toucher.dmgFlags;
    if (fighter == TESS_RECRUIT_NONE && flags == DMG_EXPLOSIVE && attack->actor->id == ACTOR_EN_BOM) {
        // NativeHitFighter verifies the Lead's ownership and the exploding bomb, including a detonated Bombchu.
        const auto& bomb = *reinterpret_cast<const EnBom*>(attack->actor);
        if (element == &bomb.explosionColliderItems[0].info) return fighter;
    }
    if (attack->actor != owner || (flags != DMG_HAMMER_SWING && flags != DMG_HAMMER_JUMP)) return TESS_RECRUIT_COUNT;
    if (fighter == TESS_RECRUIT_NONE) {
        for (const auto& quad : GET_PLAYER(play)->meleeWeaponQuads) {
            if (attack == &quad.base && element == &quad.info) return fighter;
        }
    } else if (fighter == TESS_RECRUIT_DARUNIA && attack->shape == COLSHAPE_CYLINDER &&
               element == &reinterpret_cast<const ColliderCylinder*>(attack)->info &&
               Tesseract_DaruniaAllowsHit(play, attack, receiver)) {
        return fighter;
    }
    return TESS_RECRUIT_COUNT;
}

extern "C" void Tesseract_ObserveWolfosHeavyGuard(PlayState* play, const Collider* attack,
                                               const ColliderInfo* attackInfo, const Collider* receiver,
                                               const ColliderInfo* receiverInfo) {
    auto* actor = receiver->actor;
    Tesseract_ObserveForgeGuard(play, attack, attackInfo, receiver, receiverInfo);
    if (!CastOwnerActive(play, actor) || actor->id != ACTOR_EN_WF) return;

    const auto affix = Tesseract_CreatureAffix(actor);
    const u32 frame = play->gameplayFrames;
    if (affix == TESS_CREATURE_THREE_SHELLS) {
        if (!current.threeShellsLayers ||
            (current.threeShellsGuardPending && current.threeShellsGuardFrame == frame)) return;
    } else if (affix != TESS_CREATURE_OPEN_SEAM && affix != TESS_CREATURE_SHORT_FUSE &&
               affix != TESS_CREATURE_VANISHING_RING && affix != TESS_CREATURE_HEAVY_MASK) {
        return;
    }

    if (!attack->actor || (attack->atFlags & (AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED)) !=
                              (AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED) ||
        !(attackInfo->toucher.dmgFlags & ArmorBreakImpact) || !(attackInfo->toucherFlags & TOUCH_HIT)) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    if (wolf.action != WOLFOS_ACTION_BLOCKING || receiver != &wolf.colliderSpheres.base ||
        (receiverInfo != &wolf.colliderSpheresElements[2].info && receiverInfo != &wolf.colliderSpheresElements[3].info) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_BOUNCED | AC_NO_DAMAGE)) !=
            (AC_HIT | AC_HARD | AC_BOUNCED) ||
        (receiverInfo->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE | BUMP_NO_AT_INFO)) != BUMP_HIT ||
        attack->at != actor || attackInfo->atHit != receiver || attackInfo->atHitInfo != receiverInfo ||
        receiver->ac != attack->actor || receiverInfo->acHit != attack || receiverInfo->acHitInfo != attackInfo) {
        return;
    }

    // This attack's guard contact is final. Another attack may later replace the guard's AC receipt.
    if (affix == TESS_CREATURE_THREE_SHELLS) {
        current.threeShellsGuardFrame = frame;
        current.threeShellsGuardPending = true;
        return;
    }
    if (affix == TESS_CREATURE_SHORT_FUSE) {
        const auto fighter = ShortFuseFighter(play, receiver, receiverInfo);
        if (fighter >= TESS_RECRUIT_COUNT) return;
        auto& fuse = current.shortFuse;
        if (fuse.contactFrame != frame) fuse.contacts = 0;
        fuse.contactFrame = frame;
        fuse.contacts |= u64{1} << fighter;
        return;
    }
    if (affix == TESS_CREATURE_HEAVY_MASK) {
        const auto* player = GET_PLAYER(play);
        if (current.heavyMaskBroken || !PackLeadStanding(actor) || actor->freezeTimer || wolf.actionTimer <= 0 ||
            receiverInfo != &wolf.colliderSpheresElements[2].info || !player || attack->actor != &player->actor ||
            player->heldItemAction != PLAYER_IA_HAMMER ||
            (player->meleeWeaponAnimation != PLAYER_MWA_JUMPSLASH_START &&
             player->meleeWeaponAnimation != PLAYER_MWA_JUMPSLASH_FINISH) ||
            attackInfo->toucher.dmgFlags != DMG_HAMMER_JUMP ||
            !((attack == &player->meleeWeaponQuads[0].base && attackInfo == &player->meleeWeaponQuads[0].info) ||
              (attack == &player->meleeWeaponQuads[1].base && attackInfo == &player->meleeWeaponQuads[1].info))) return;
        current.heavyMaskGuardFrame = frame;
        current.heavyMaskGuardPending = true;
        return;
    }
    if (affix == TESS_CREATURE_VANISHING_RING) {
        current.vanishingRingGuardFrame = frame;
        current.vanishingRingGuardPending = true;
        return;
    }

    // An overlapping soft hit never exploits this collision pass, even if another attack clears the shared bounce.
    current.openSeamGuardFrame = frame;
    if (current.openSeamSide && frame - current.openSeamFrame <= OpenSeamTicks) return;

    // Keep the block's native reaction. The opening is opposite the impact, with a stable side for centered blows.
    const auto& impact = receiverInfo->bumper.hitPos;
    const s16 yaw = actor->shape.rot.y;
    const f32 lateral = (impact.x - actor->world.pos.x) * Math_CosS(yaw) -
                        (impact.z - actor->world.pos.z) * Math_SinS(yaw);
    current.openSeamSide = lateral > 1.0f ? -1 : 1;
    current.openSeamFrame = frame;
}

extern "C" bool Tesseract_ThreeShellsGuardBreak(PlayState* play, Actor* actor) {
    if (!current.threeShellsLayers || !current.threeShellsGuardPending ||
        current.threeShellsGuardFrame != play->gameplayFrames || !CastOwnerActive(play, actor) ||
        actor->id != ACTOR_EN_WF || Tesseract_CreatureAffix(actor) != TESS_CREATURE_THREE_SHELLS) return false;
    current.threeShellsGuardPending = false;
    --current.threeShellsLayers;
    DefenseSparks(play, actor, { 203, 216, 233, 255 });
    return true;
}

extern "C" bool Tesseract_ShortFuseGuardBreak(PlayState* play, Actor* actor) {
    auto& fuse = current.shortFuse;
    if (!fuse.contacts || fuse.contactFrame != play->gameplayFrames || !CastOwnerActive(play, actor) ||
        Tesseract_CreatureAffix(actor) != TESS_CREATURE_SHORT_FUSE || actor->id != ACTOR_EN_WF ||
        reinterpret_cast<const EnWf*>(actor)->action != WOLFOS_ACTION_BLOCKING) return false;
    const u64 fighters = fuse.contacts;
    fuse.contacts = 0;
    // Two quads or spheres still break one guard. A simultaneous break by two fighters has no sole owner.
    if (!fuse.ready && std::has_single_bit(fighters)) {
        if (fuse.firstBreaks & fighters) {
            fuse.ready = true;
            DefenseSparks(play, actor, { 255, 157, 49, 255 });
        } else {
            fuse.firstBreaks |= fighters;
        }
    }
    return true;
}

extern "C" bool Tesseract_SpendShortFuse(const Actor* actor) {
    if (!current.shortFuse.ready || Tesseract_CreatureAffix(actor) != TESS_CREATURE_SHORT_FUSE) return false;
    current.shortFuse = {};
    return true;
}

extern "C" bool Tesseract_HeavyMaskGuardBreak(PlayState* play, Actor* actor) {
    if (!current.heavyMaskGuardPending) return false;
    current.heavyMaskGuardPending = false;
    if (current.heavyMaskBroken || current.heavyMaskGuardFrame != play->gameplayFrames ||
        !CastOwnerActive(play, actor) || actor->id != ACTOR_EN_WF ||
        Tesseract_CreatureAffix(actor) != TESS_CREATURE_HEAVY_MASK || !PackLeadStanding(actor) || actor->freezeTimer ||
        reinterpret_cast<const EnWf*>(actor)->action != WOLFOS_ACTION_BLOCKING) return false;
    current.heavyMaskBroken = true;
    DefenseSparks(play, actor, { 216, 191, 154 });
    return true;
}

extern "C" bool Tesseract_VanishingRingGuardBreak(PlayState* play, Actor* actor) {
    if (!current.vanishingRingGuardPending || current.vanishingRingGuardFrame != play->gameplayFrames ||
        !CastOwnerActive(play, actor) || actor->id != ACTOR_EN_WF ||
        Tesseract_CreatureAffix(actor) != TESS_CREATURE_VANISHING_RING ||
        reinterpret_cast<const EnWf*>(actor)->action != WOLFOS_ACTION_BLOCKING) return false;
    current.vanishingRingGuardPending = false;
    if (Tesseract_CancelRutoTether(play, actor)) {
        Tesseract_CreatureTell(play, actor);
        DefenseSparks(play, actor, { 132, 224, 255, 255 });
    }
    return true;
}

static f32 ThreeShellsDamage(PlayState* play, const Collider* attack, const Collider* receiver,
                            const ColliderInfo* hit, f32 damage, f32* steadyDamage) {
    const auto* actor = receiver->actor;
    if (!current.threeShellsLayers || damage <= 1.0f || !CastOwnerActive(play, actor) || actor->id != ACTOR_EN_WF ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !attack->actor || receiver->ac != attack->actor || hit->acHit != attack || !hit->acHitInfo ||
        !(attack->atFlags & AT_TYPE_PLAYER)) return damage;

    constexpr u32 physical = ArmorBreakImpact | DMG_SWORD | DMG_ARROW_NORMAL |
                             DMG_DEKU_STICK | DMG_SLINGSHOT | DMG_BOOMERANG | DMG_HOOKSHOT;
    if (!(hit->acHitInfo->toucher.dmgFlags & physical)) return damage;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    if ((receiver != &wolf.colliderCylinderBody.base && receiver != &wolf.colliderCylinderTail.base) ||
        (wolf.colliderSpheres.base.acFlags & AC_BOUNCED)) return damage;

    // Each accepted soft contact is reduced before native damage is pooled across the two cylinders.
    const auto resist = [](f32 amount) { return std::max(1.0f, amount - current.threeShellsLayers); };
    if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage = resist(*steadyDamage);
    return resist(damage);
}

static bool OpenSeamSoftContact(const ColliderCylinder& cylinder) {
    return (cylinder.base.acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
           (cylinder.info.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
}

static f32 OpenSeamDamage(PlayState* play, const Collider* attack, const Collider* receiver,
                         const ColliderInfo* hit, f32 damage) {
    const auto* actor = receiver->actor;
    const u32 age = play->gameplayFrames - current.openSeamFrame;
    if (damage < 1.0f || !current.openSeamSide || !age || age > OpenSeamTicks ||
        current.openSeamGuardFrame == play->gameplayFrames || !CastOwnerActive(play, actor) ||
        actor->id != ACTOR_EN_WF || actor->freezeTimer > 1 || !(attack->atFlags & AT_TYPE_PLAYER) ||
        !attack->actor || !attack->actor->update || receiver->ac != attack->actor || hit->acHit != attack ||
        !hit->acHitInfo) return damage;

    // A physical weapon can exploit a flank. Arrows, needles, spells and radial blasts use their normal damage.
    constexpr u32 melee = DMG_SWORD | DMG_DEKU_STICK | DMG_HAMMER;
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    if (!flags || (flags & ~melee)) return damage;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const auto& body = wolf.colliderCylinderBody;
    const auto& tail = wolf.colliderCylinderTail;
    const bool bodyHit = receiver == &body.base && hit == &body.info;
    const bool tailHit = receiver == &tail.base && hit == &tail.info;
    if ((!bodyHit && !tailHit) || wolf.action < WOLFOS_ACTION_WAIT ||
        (wolf.colliderSpheres.base.acFlags & AC_BOUNCED) ||
        !OpenSeamSoftContact(bodyHit ? body : tail)) return damage;

    // Native intake pools the cylinders. Give one bonus to a single strike and leave mixed sources alone.
    const auto& other = bodyHit ? tail : body;
    if (OpenSeamSoftContact(other) &&
        (!bodyHit || other.info.acHit != attack || other.info.acHitInfo != hit->acHitInfo)) return damage;

    s16 bearing;
    const bool darunia = Tesseract_DaruniaMeleeContact(attack, hit->acHitInfo);
    if (!(darunia ? CreatureHitBearing(receiver, hit, attack->actor, &bearing)
                  : SoundingBearing(play, receiver, hit, &bearing))) return damage;
    const auto side = static_cast<s16>(bearing - actor->shape.rot.y) * current.openSeamSide;
    if (side < 0x2AAA || side > 0x5555) return damage;

    // Keep the Wolfos's native rear and tail multipliers after this receiver's contribution is pooled.
    return damage + std::max(1.0f, std::floor(damage * 0.25f));
}

static bool EchoChamberWallHit(PlayState* play, const Collider* attack, const Collider* receiver,
                               const ColliderInfo* hit) {
    const auto& pulse = current.hazards[0];
    const auto* target = receiver->actor;
    if (!pulse.registered || attack != &pulse.collider.base || !(attack->atFlags & AT_TYPE_ENEMY) ||
        !CastOwnerActive(play, attack->actor) || !target || receiver->ac != attack->actor ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || hit->acHit != attack ||
        hit->acHitInfo != &pulse.collider.info) return false;
    const auto* player = GET_PLAYER(play);
    if (receiver == &player->cylinder.base && (player->shieldQuad.base.acFlags & AC_BOUNCED)) return false;

    // The collision pass supplies this receiver's hit point. The wall query excludes floors and ceilings.
    const auto& pos = hit->bumper.hitPos;
    Vec3f impact{ static_cast<f32>(pos.x), static_cast<f32>(pos.y), static_cast<f32>(pos.z) };
    return BgCheck_PosInStaticBoundingBox(&play->colCtx, &impact) &&
           BgCheck_SphVsFirstWall(&play->colCtx, &impact, 32.0f);
}

extern "C" bool Tesseract_MarkedAttacksFast(PlayState* play, const Actor* actor) {
    return play && current.room && InRoom(play, *current.room) && !current.markedWeaknessExploited &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_MARKED && actor == LivePackMember(current.members[0]);
}

extern "C" void Tesseract_ObserveMarkedWeakness(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    auto* actor = receiver->actor;
    if (!Tesseract_MarkedAttacksFast(play, actor) || actor->id != ACTOR_EN_WF ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !hit->acHit || !hit->acHitInfo || !receiver->ac || receiver->ac != hit->acHit->actor ||
        !(hit->acHit->atFlags & AT_TYPE_PLAYER)) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const bool body = receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
    const bool tail = receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
    if ((!body && !tail) || (wolf.colliderSpheres.base.acFlags & AC_BOUNCED)) return;

    // Native damage-table selection uses the highest set bit of the attack's mask.
    const u32 element = std::bit_floor(hit->acHitInfo->toucher.dmgFlags);
    if (!Tesseract_FieldTacticMatches(play, actor, TESS_TACTIC_ELEMENTAL_WEAKNESS, element)) return;
    current.markedWeaknessHitFrame = play->gameplayFrames;
    current.markedWeaknessReceiver = receiver;
    current.markedWeaknessElement = hit->acHitInfo;
}

extern "C" void Tesseract_MarkedWeaknessLanded(PlayState* play, Actor* actor) {
    const auto* receiver = current.markedWeaknessReceiver;
    if (!receiver || current.markedWeaknessHitFrame != play->gameplayFrames ||
        !Tesseract_MarkedAttacksFast(play, actor) || receiver->actor != actor) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const auto& hit = receiver == &wolf.colliderCylinderBody.base ? wolf.colliderCylinderBody.info
                                                                  : wolf.colliderCylinderTail.info;
    // Native intake cleared AC_HIT. The contributing body or tail still has its own soft hit receipt.
    if ((receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || !hit.acHit ||
        receiver->ac != hit.acHit->actor || hit.acHitInfo != current.markedWeaknessElement) return;

    current.markedWeaknessExploited = true;
    current.markedWeaknessReceiver = nullptr;
    DefenseSparks(play, actor, { 255, 213, 115, 255 });
}

namespace {
bool CrossedWardOwner(PlayState* play, const Actor* actor) {
    return current.room && InRoom(play, *current.room) && !Tesseract_TrialRunning() &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_CROSSED_WARD && actor->id == ACTOR_EN_WF &&
           actor == LivePackMember(current.members[0]);
}

bool CrossedWardOpen(const PlayState* play) {
    const u32 age = play->gameplayFrames - current.crossedWardOpenFrame;
    return current.crossedWardOpened && age > 0 && age <= 80;
}

bool CrossedWardMagic(const Collider* attack, const ColliderInfo* element) {
    constexpr u32 magic = FireDamage | IceDamage | LightDamage;
    const u32 flags = element->toucher.dmgFlags;
    if (flags && !(flags & ~magic)) return true;
    if (flags == DMG_DEKU_STICK && attack->actor->id == ACTOR_EN_ANUBICE_FIRE &&
        attack->actor->params == 1) {
        // Original Mirror Shield reflection can retain the wood damage entry on its fireball.
        const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(attack->actor);
        return attack == &fire.cylinder.base && element == &fire.cylinder.info;
    }
    return Tesseract_FieldWaterSpell(attack, element);
}

bool CrossedWardSoftHit(const Collider* attack, const Collider* receiver, const ColliderInfo* hit) {
    return (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == 0 &&
           (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
           attack && attack->actor && receiver->ac == attack->actor && hit->acHit == attack && hit->acHitInfo &&
           (attack->atFlags & AT_TYPE_PLAYER);
}

s32 WolfosSoftReceiver(const Collider* attack, const Collider* receiver, const ColliderInfo* hit) {
    if (!(receiver->acFlags & AC_HIT) || !CrossedWardSoftHit(attack, receiver, hit)) return -1;

    const auto& wolf = *reinterpret_cast<const EnWf*>(receiver->actor);
    if (wolf.colliderSpheres.base.acFlags & AC_BOUNCED) return -1;
    if (receiver == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info) return 0;
    if (receiver == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info) return 1;
    return -1;
}

extern "C" void Tesseract_SetFallenCrownSweep(PlayState* play, Player* player, bool active) {
    if (player != GET_PLAYER(play) || !current.affix || current.affix->id != TESS_CREATURE_FALLEN_CROWN) return;
    auto& crown = current.fallenCrown;
    crown.sweep = active;
    crown.sweepFrame = play->gameplayFrames;
}

extern "C" void Tesseract_ObserveFallenCrownDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                                 u8 accumulated) {
    auto& crown = current.fallenCrown;
    if (crown.spent || !FallenCrownPulseLive(play, receiver->actor)) return;
    const u32 frame = play->gameplayFrames;
    if (!accumulated) {
        crown.contactFrame = frame;
        crown.contactHealth = receiver->actor->colChkInfo.health;
    } else if (!crown.contactHealth || crown.contactFrame != frame) {
        return;
    }

    const auto& player = *GET_PLAYER(play);
    const auto* attack = hit->acHit;
    const auto* touch = hit->acHitInfo;
    // Every increment to this native damage pool must belong to the same paid lead sweep.
    const bool sweep = crown.sweep && frame - crown.sweepFrame <= 32u && player.meleeWeaponState > 0 &&
                       (player.stateFlags2 & PLAYER_STATE2_SPIN_ATTACKING) &&
                       (player.meleeWeaponAnimation == PLAYER_MWA_SPIN_ATTACK_1H ||
                        player.meleeWeaponAnimation == PLAYER_MWA_SPIN_ATTACK_2H);
    if (!sweep || WolfosSoftReceiver(attack, receiver, hit) < 0 ||
        (attack->atFlags & (AT_HIT | AT_TYPE_PLAYER | AT_BOUNCED)) != (AT_HIT | AT_TYPE_PLAYER) ||
        attack->actor != &player.actor || attack->at != receiver->actor ||
        touch->atHit != receiver || touch->atHitInfo != hit || !(touch->toucherFlags & TOUCH_HIT) ||
        (touch->toucher.dmgFlags != DMG_SLASH_MASTER && touch->toucher.dmgFlags != DMG_SLASH_KOKIRI &&
         touch->toucher.dmgFlags != DMG_SLASH_GIANT)) {
        crown.contactHealth = 0;
        return;
    }

    for (const auto& quad : player.meleeWeaponQuads) {
        if (attack == &quad.base && touch == &quad.info) return;
    }
    crown.contactHealth = 0;
}

extern "C" void Tesseract_FallenCrownDamageLanded(PlayState* play, Actor* actor, u8 healthBefore) {
    auto& crown = current.fallenCrown;
    if (crown.spent || !crown.contactHealth || crown.contactFrame != play->gameplayFrames ||
        crown.contactHealth != healthBefore || actor->colChkInfo.health >= healthBefore ||
        !FallenCrownPulseLive(play, actor)) return;
    crown.spent = true;
    auto point = actor->world.pos;
    auto& pulse = current.hazards[0];
    if (SafeFloor(play, point, true) &&
        StartHazard(play, actor, pulse, point, actor->shape.rot.y, 4 + FallenCrownTelegraphTicks)) {
        pulse.elapsed = -FallenCrownTelegraphTicks;
        Audio_PlayActorSound2(actor, NA_SE_EV_SHIP_BELL);
        Tesseract_CreatureTell(play, actor);
    }
}

extern "C" bool Tesseract_ReflectBrokenMirror(PlayState* play, Collider* receiver, ColliderInfo* hit) {
    Actor* wolf = receiver->actor;
    if (current.brokenMirrorSpent || Tesseract_CreatureAffix(wolf) != TESS_CREATURE_BROKEN_MIRROR ||
        !CastOwnerActive(play, wolf) || !FormationCombatLive(play) || play->roomCtx.status ||
        wolf->id != ACTOR_EN_WF || wolf->freezeTimer || !PackLeadStanding(wolf)) return false;

    const auto& native = *reinterpret_cast<const EnWf*>(wolf);
    Collider* attack = hit->acHit;
    if (native.action == WOLFOS_ACTION_BLOCKING || WolfosSoftReceiver(attack, receiver, hit) < 0 ||
        !Tesseract_HeroOwnsElementalHit(attack, hit->acHitInfo) ||
        (attack->atFlags & (AT_ON | AT_HIT | AT_TYPE_PLAYER | AT_TYPE_ENEMY | AT_BOUNCED)) !=
            (AT_ON | AT_HIT | AT_TYPE_PLAYER) ||
        attack->at != wolf || hit->acHitInfo->atHit != receiver || hit->acHitInfo->atHitInfo != hit ||
        !(hit->acHitInfo->toucherFlags & TOUCH_HIT)) return false;

    auto& arrow = *reinterpret_cast<EnArrow*>(attack->actor);
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    const u32 element = arrow.actor.params == ARROW_FIRE ? DMG_ARROW_FIRE
                       : arrow.actor.params == ARROW_ICE ? DMG_ARROW_ICE : DMG_ARROW_LIGHT;
    if (flags != element || !arrow.actor.update || !arrow.timer || arrow.touchedPoly || arrow.hitFlags ||
        arrow.hitActor || arrow.isSariaArrow || arrow.actor.speedXZ <= 0.0f || arrow.tesseractMirrorCaster ||
        (arrow.actor.room >= 0 && arrow.actor.room != wolf->room)) return false;

    auto* player = GET_PLAYER(play);
    if (RiphunterFighter(play, TESS_RECRUIT_NONE) != &player->actor) return false;
    const auto& body = player->cylinder.dim;
    if (body.height <= 0 || body.radius <= 0) return false;
    const Vec3s& point = hit->bumper.hitPos;
    Vec3f impact{ f32(point.x), f32(point.y), f32(point.z) };
    Vec3f aim{ f32(body.pos.x), f32(body.pos.y) + body.yShift + body.height * 0.5f, f32(body.pos.z) };
    const f32 range = Math_Vec3f_DistXZ(&impact, &aim);
    const s16 yaw = Math_Vec3f_Yaw(&impact, &aim);
    if (range < 45.0f || range > 210.0f || std::fabs(impact.y - aim.y) > 60.0f ||
        std::abs(static_cast<s16>(yaw - arrow.actor.world.rot.y)) < 0x4000 ||
        !ClearLine(play, impact, aim) || !ClearLine(play, aim, impact)) return false;

    // AC selection has finished. Begin the same arrow's new flight at the actual contact.
    current.brokenMirrorSpent = true;
    arrow.actor.world.pos = arrow.actor.prevPos = arrow.unk_210 = impact;
    arrow.actor.shape.rot.y = arrow.actor.world.rot.y = yaw;
    arrow.actor.world.rot.x = Math_Vec3f_Pitch(&impact, &aim);
    arrow.actor.room = play->roomCtx.curRoom.num;
    arrow.actor.gravity = 0.0f;
    Actor_SetProjectileSpeed(&arrow.actor, 22.0f);
    arrow.timer = 22;
    arrow.weaponInfo.active = false;
    Collider_ResetQuadAT(play, &arrow.collider.base);
    arrow.collider.base.atFlags = AT_ON | AT_TYPE_ENEMY;
    arrow.collider.info.toucher.damage = 4;
    arrow.collider.info.toucher.effect = flags == DMG_ARROW_FIRE ? HIT_SPECIAL_EFFECT_FIRE
                                        : flags == DMG_ARROW_ICE ? HIT_SPECIAL_EFFECT_ICE : HIT_SPECIAL_EFFECT_NONE;
    arrow.tesseractMirrorCaster = &player->actor;
    Tesseract_HeroForgetReflectedArrow(&arrow.actor);
    DefenseSparks(play, wolf, { 229, 183, 255, 255 });
    Audio_PlayActorSound2(wolf, NA_SE_IT_SHIELD_BOUND);
    Tesseract_CreatureTell(play, wolf);
    return true;
}

s32 CrossedWardReceiver(PlayState* play, const Collider* attack, const Collider* receiver, const ColliderInfo* hit) {
    return CrossedWardOwner(play, receiver->actor) ? WolfosSoftReceiver(attack, receiver, hit) : -1;
}

bool WardNeedleSpell(PlayState* play, const Collider* attack, const Collider* receiver, const ColliderInfo* hit) {
    const auto& ward = current.wardNeedle;
    // A released spell can connect during the player's casting animation.
    if (!ward.target || ward.target != receiver->actor || !current.room || !InRoom(play, *current.room) ||
        play->roomCtx.status || play->transitionTrigger || play->transitionMode || Tesseract_TrialRunning() ||
        ward.target != LivePackMember(current.members[0])) return false;
    const u32 age = play->gameplayFrames - ward.frame;
    return age && age <= TesseractGear::WardNeedleFrames && ward.target->id == ACTOR_EN_WF &&
           WolfosSoftReceiver(attack, receiver, hit) >= 0 && CrossedWardMagic(attack, hit->acHitInfo) &&
           ward.copy == TesseractGear::WornWardNeedleCopy() &&
           ward.wearer == RiphunterFighter(play, TESS_RECRUIT_SHEIK) && RiphunterFighter(play, TESS_RECRUIT_NONE);
}

bool CrossedWardPhysicalStun(const Collider* attack, const ColliderInfo* element) {
    const auto* source = attack->actor;
    switch (element->toucher.dmgFlags) {
        case DMG_DEKU_NUT: {
            if (source->id != ACTOR_EN_M_FIRE1) return false;
            const auto& nut = *reinterpret_cast<const EnMFire1*>(source);
            return attack == &nut.collider.base && element == &nut.collider.info;
        }
        case DMG_BOOMERANG: {
            if (source->id != ACTOR_EN_BOOM) return false;
            const auto& boomerang = *reinterpret_cast<const EnBoom*>(source);
            return attack == &boomerang.collider.base && element == &boomerang.collider.info;
        }
        case DMG_HOOKSHOT: {
            // Ruto's magic tethers share this flag but use a companion attack cylinder.
            if (source->id != ACTOR_ARMS_HOOK) return false;
            const auto& hook = *reinterpret_cast<const ArmsHook*>(source);
            return attack == &hook.collider.base && element == &hook.collider.info;
        }
        default:
            return false;
    }
}

bool CrossedWardFreshFreeze(PlayState* play, const Actor* actor, u16 previousFreeze) {
    return !previousFreeze && actor->freezeTimer && CrossedWardOwner(play, actor) &&
           (!current.crossedWardOpened || current.crossedWardOpenFrame != play->gameplayFrames) &&
           reinterpret_cast<const EnWf*>(actor)->action != WOLFOS_ACTION_STUNNED;
}

void OpenCrossedWard(PlayState* play, Actor* actor) {
    current.crossedWardOpenFrame = play->gameplayFrames;
    current.crossedWardOpened = true;
    DefenseSparks(play, actor, { 126, 201, 243, 255 });
}

f32 CrossedWardDamage(PlayState* play, const Collider* attack, const Collider* receiver, const ColliderInfo* hit,
                      f32 damage) {
    if (damage <= 1.0f || CrossedWardOpen(play) || CrossedWardReceiver(play, attack, receiver, hit) < 0 ||
        !CrossedWardMagic(attack, hit->acHitInfo)) return damage;
    // Scale only this receiver's magical contribution before the engine pools body and tail damage.
    return std::max(1.0f, std::floor(damage * 0.5f));
}
}

extern "C" f32 Tesseract_RivenTetherBonus(PlayState* play, const Collider* attack, const Collider* receiver) {
    Actor* lead = receiver ? receiver->actor : nullptr;
    if (Tesseract_CreatureAffix(lead) != TESS_CREATURE_RIVEN_TETHER || lead->id != ACTOR_EN_WF ||
        !CastOwnerActive(play, lead)) return 0.0f;

    // A sweep may touch several enemies. Read this Wolfos's own contact.
    const auto& wolf = *reinterpret_cast<const EnWf*>(lead);
    const auto& hit = receiver == &wolf.colliderCylinderBody.base ? wolf.colliderCylinderBody.info
                                                                : wolf.colliderCylinderTail.info;
    if (WolfosSoftReceiver(attack, receiver, &hit) < 0 || hit.acHitInfo->toucher.dmgFlags != DMG_ARROW_NORMAL ||
        !Tesseract_FieldWaterSpell(attack, hit.acHitInfo)) {
        return 0.0f;
    }

    if (current.rivenTetherBroken) return 1.0f;
    current.rivenTetherBroken = true;
    DefenseSparks(play, lead, { 132, 224, 255, 255 });
    return 0.0f;
}

extern "C" void Tesseract_ObserveCrossedWardDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    constexpr u32 physical = ArmorBreakImpact | DMG_SWORD | DMG_DEKU_STICK | DMG_SLINGSHOT |
                             DMG_ARROW_NORMAL | DMG_ARROW_UNK1 | DMG_ARROW_UNK2 | DMG_ARROW_UNK3 |
                             DMG_BOOMERANG | DMG_HOOKSHOT;
    const auto* attack = hit->acHit;
    const s32 index = CrossedWardReceiver(play, attack, receiver, hit);
    if (index < 0) return;
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    if (!flags || (flags & ~physical) || CrossedWardMagic(attack, hit->acHitInfo)) return;

    // CollisionCheck calls this only after the exact contact adds positive native integer damage.
    auto& hits = current.crossedWardPhysicalHits;
    if (current.crossedWardPhysicalFrame != play->gameplayFrames) {
        current.crossedWardPhysicalFrame = play->gameplayFrames;
        hits[0] = {};
        hits[1] = {};
    }
    hits[index] = { attack, hit->acHitInfo };
}

extern "C" void Tesseract_CrossedWardStagger(PlayState* play, Actor* actor) {
    if (!CrossedWardOwner(play, actor) || current.crossedWardPhysicalFrame != play->gameplayFrames) return;
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    const ColliderCylinder* cylinders[] = { &wolf.colliderCylinderBody, &wolf.colliderCylinderTail };
    auto& hits = current.crossedWardPhysicalHits;
    for (s32 i = 0; i < 2; ++i) {
        const auto& cylinder = *cylinders[i];
        // Native intake already cleared AC_HIT; its own soft receiver retains the contributing contact.
        if (!hits[i].element || hits[i].element != cylinder.info.acHitInfo ||
            !CrossedWardSoftHit(hits[i].attack, &cylinder.base, &cylinder.info)) continue;
        hits[0] = {};
        hits[1] = {};
        OpenCrossedWard(play, actor);
        return;
    }
}

extern "C" void Tesseract_CrossedWardStun(PlayState* play, const Collider* receiver, const ColliderInfo* hit) {
    auto* actor = receiver->actor;
    if (!CrossedWardOwner(play, actor) || !CrossedWardSoftHit(hit->acHit, receiver, hit) ||
        !CrossedWardPhysicalStun(hit->acHit, hit->acHitInfo)) return;
    OpenCrossedWard(play, actor);
}

extern "C" void Tesseract_CrossedWardCompanionStagger(PlayState* play, Actor* actor, u16 previousFreeze) {
    if (CrossedWardFreshFreeze(play, actor, previousFreeze)) OpenCrossedWard(play, actor);
}

extern "C" void Tesseract_CrossedWardGauntletStagger(PlayState* play, Actor* actor, const Collider* attack,
                                                      const ColliderInfo* element, u16 previousFreeze) {
    if (current.crossedWardPhysicalFrame != play->gameplayFrames || !CrossedWardFreshFreeze(play, actor, previousFreeze)) {
        return;
    }

    const Collider* receiver = element->atHit;
    const ColliderInfo* hit = element->atHitInfo;
    if (!receiver || receiver->actor != actor || !hit || hit->acHitInfo != element ||
        element->toucher.dmgFlags != DMG_SLASH_MASTER || !(element->toucherFlags & TOUCH_HIT)) return;

    const s32 index = CrossedWardReceiver(play, attack, receiver, hit);
    if (index < 0) return;

    // This freeze skips the Wolfos hurt update. Consume only the exact contribution that caused it.
    auto& contribution = current.crossedWardPhysicalHits[index];
    if (contribution.attack != attack || contribution.element != element) return;
    contribution = {};
    OpenCrossedWard(play, actor);
}

static bool EchoingClawHit(PlayState* play, const Collider* attack, const Collider* receiver, const ColliderInfo* hit) {
    // The attacker's shared AT fields can be overwritten by a different receiver in this collision pass.
    const auto* actor = attack->actor;
    if (!actor || actor->id != ACTOR_EN_WF || Tesseract_CreatureAffix(actor) != TESS_CREATURE_ECHOING ||
        !(attack->atFlags & AT_TYPE_ENEMY) || !CastOwnerActive(play, actor) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        receiver->ac != actor || hit->acHit != attack || FighterId(play, receiver->actor) >= TESS_RECRUIT_COUNT) {
        return false;
    }
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    return wolf.echoingPhase == WOLFOS_ECHOING_REPLAY && wolf.action == WOLFOS_ACTION_SLASH &&
           wolf.slashStatus > 0 && play->gameplayFrames - wolf.echoingFrame == 1 &&
           attack == &wolf.colliderSpheres.base &&
           (hit->acHitInfo == &wolf.colliderSpheresElements[0].info ||
            hit->acHitInfo == &wolf.colliderSpheresElements[1].info);
}

extern "C" f32 Tesseract_CreatureSuffixDamage(PlayState* play, const Collider* attack, const Collider* target,
                                              const ColliderInfo* hit, f32 damage, f32* steadyDamage) {
    if (current.burningOath && damage > 0.0f && NativeWolfosClaw(attack, hit->acHitInfo) &&
        Tesseract_CreatureAffix(attack->actor) == TESS_CREATURE_BURNING_OATH && CastOwnerActive(play, attack->actor) &&
        (target->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT && target->ac == attack->actor &&
        hit->acHit == attack && target->actor && RiphunterFighter(play, FighterId(play, target->actor)) == target->actor) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(attack->actor);
        const auto* player = GET_PLAYER(play);
        if (player && wolf.action == WOLFOS_ACTION_SLASH && wolf.slashStatus > 0 &&
            (target->actor != &player->actor ||
             (target == &player->cylinder.base && !(player->shieldQuad.base.acFlags & AC_BOUNCED) &&
              !(attack->atFlags & AT_BOUNCED) && player->unk_A87 == 0 && player->csAction == 0 &&
              !(player->meleeWeaponQuads[0].base.atFlags & AT_HIT) &&
              !(player->meleeWeaponQuads[1].base.atFlags & AT_HIT) &&
              player->invincibilityTimer == 0 && !(player->stateFlags1 & PLAYER_STATE1_DAMAGED)))) {
            current.burningOath = false;
            return CreatureElementDamage(play, attack, target->actor, damage, steadyDamage, TESS_AFFINITY_FIRE, 1.0f, false);
        }
    }
    if (damage > 0.0f && current.affix && current.affix->id == TESS_CREATURE_WOUND_COLLECTOR &&
        (target->acFlags & AC_HIT) && hit->acHit == attack) {
        const u8 fighter = WoundCollectorTarget(play, target, hit);
        if (fighter < TESS_RECRUIT_COUNT) {
            const u32 until = current.frostSlowUntil[fighter];
            if (current.poisonFrames[fighter] || (until && static_cast<s32>(until - play->gameplayFrames) > 0)) {
                if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += 1.0f;
                return damage + 1.0f;
            }
        }
    }
    if (damage > 0.0f && EchoingClawHit(play, attack, target, hit)) {
        if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage *= 0.5f;
        return damage * 0.5f;
    }
    if (damage > 0.0f) {
        const auto affix = Tesseract_CreatureAffix(target->actor);
        // Only native positive damage reaches this stage. Apply signed resistance before receiver pooling.
        if (WardNeedleSpell(play, attack, target, hit)) {
            damage = Tesseract_ResistDamageWithSteady(damage, -TesseractGear::WardNeedleReduction, nullptr);
        }
        if (affix == TESS_CREATURE_HAUNTBOUND) ObserveHauntboundLight(play, target, hit);
        if (affix == TESS_CREATURE_SOUNDING) ObserveSounding(play, target, hit);
        if (affix == TESS_CREATURE_CROSSED_WARD) {
            return CrossedWardDamage(play, attack, target, hit, damage);
        }
        if (affix == TESS_CREATURE_THREE_SHELLS) {
            return ThreeShellsDamage(play, attack, target, hit, damage, steadyDamage);
        }
        if (affix == TESS_CREATURE_OPEN_SEAM) {
            return OpenSeamDamage(play, attack, target, hit, damage);
        }
    }
    if (damage > 0.0f && current.affix && current.affix->id == TESS_CREATURE_ECHO_CHAMBER &&
        EchoChamberWallHit(play, attack, target, hit)) {
        constexpr f32 EchoDamage = 2.0f;
        if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += EchoDamage;
        return damage + EchoDamage;
    }
    if (damage > 0.0f && current.affix &&
        ((current.affix->id == TESS_CREATURE_FAIR_FIGHT && FairFightActive(play->gameplayFrames)) ||
         current.affix->id == TESS_CREATURE_BELL_TOLL) &&
        NativeWolfosClaw(attack, hit->acHitInfo) &&
        (current.affix->id == TESS_CREATURE_BELL_TOLL ? BellTollBoosted(play, attack->actor)
                                                     : CastOwnerActive(play, attack->actor)) &&
        target->actor && target->ac == attack->actor &&
        (target->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
        RiphunterFighter(play, FighterId(play, target->actor)) == target->actor) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(attack->actor);
        const auto* player = GET_PLAYER(play);
        if (wolf.action == WOLFOS_ACTION_SLASH && wolf.slashStatus > 0 &&
            !(target == &player->cylinder.base && (player->shieldQuad.base.acFlags & AC_BOUNCED))) {
            const f32 bonus = current.affix->id == TESS_CREATURE_BELL_TOLL ? 1.0f : 2.0f;
            if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += bonus;
            return damage + bonus;
        }
    }
    if (current.affix && (current.affix->id == TESS_CREATURE_ASHEN_WITNESSES ||
                          current.affix->id == TESS_CREATURE_BORROWED_BLADE) &&
        InRoom(play, *current.room) && attack->actor && hit->acHitInfo &&
        (attack->atFlags & AT_TYPE_ENEMY) && target->actor &&
        !(target->acFlags & (AC_HARD | AC_NO_DAMAGE)) && !(hit->bumperFlags & BUMP_NO_DAMAGE)) {
        const auto* player = GET_PLAYER(play);
        // A native shield bounce only takes priority over Link's own body damage.
        if (player && target == &player->cylinder.base && (player->shieldQuad.base.acFlags & AC_BOUNCED)) {
            return damage;
        }

        const auto addDamage = [steadyDamage, damage](f32 bonus) {
            if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += bonus;
            return damage + bonus;
        };
        if (current.affix->id == TESS_CREATURE_ASHEN_WITNESSES) {
            const u8 affinity = TesseractGear::IncomingAffinity(*attack->actor, hit->acHitInfo->toucher.effect);
            if (affinity == TESS_AFFINITY_FIRE || affinity == TESS_AFFINITY_ICE || affinity == TESS_AFFINITY_MAGIC) {
                const u8 fighter = FighterId(play, target->actor);
                if (fighter < TESS_RECRUIT_COUNT) {
                    const auto& mark = current.ashenMarks[fighter];
                    if (mark.recipient == target->actor && RiphunterFighter(play, fighter) == mark.recipient &&
                        play->gameplayFrames - mark.frame < AshenWitnessTicks) {
                        return addDamage(std::max(1.0f, std::floor(damage * 0.25f)));
                    }
                }
            }
        } else if (current.affix->id == TESS_CREATURE_BORROWED_BLADE &&
                   BorrowedBladeActive(play->gameplayFrames) &&
                   attack->actor == LivePackMember(current.members[0]) &&
                   NativeWolfosClaw(attack, hit->acHitInfo) &&
                   RiphunterFighter(play, FighterId(play, target->actor)) == target->actor) {
            return addDamage(2.0f);
        }
    }
    if (current.affix && current.affix->id == TESS_CREATURE_RALLYING_CRY && InRoom(play, *current.room)) {
        return RallyingCryDamage(play, attack, target, hit, damage);
    }
    if (current.affix && current.affix->id == TESS_CREATURE_EMPTY_BANNER && InRoom(play, *current.room)) {
        return EmptyBannerDamage(attack, target, hit, damage);
    }
    if (!current.affix || current.affix->id < TESS_CREATURE_LAST_CINDER || !InRoom(play, *current.room) ||
        !attack->actor || !hit->acHitInfo || !(attack->atFlags & AT_TYPE_PLAYER) ||
        ((attack->atFlags & AT_BOUNCED) && current.affix->id != TESS_CREATURE_FADING_CREST &&
         current.affix->id != TESS_CREATURE_WARDED_FEET &&
         current.affix->id != TESS_CREATURE_HEAVY_MASK &&
         current.affix->id != TESS_CREATURE_COLD_SHOULDER && current.affix->id != TESS_CREATURE_RUNECLAD) ||
        (target->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
        return damage;
    }
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    const auto halveDamage = [steadyDamage, damage]() {
        const auto halve = [](f32 amount) { return std::max(1.0f, std::floor(amount * 0.5f)); };
        if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage = halve(*steadyDamage);
        return halve(damage);
    };
    switch (current.affix->id) {
        case TESS_CREATURE_BROKEN_MIRROR:
            if (current.brokenMirrorSpent && damage > 0.0f && target->actor &&
                target->actor->id == ACTOR_EN_WF && CastOwnerActive(play, target->actor) &&
                WolfosSoftReceiver(attack, target, hit) >= 0 && CrossedWardMagic(attack, hit->acHitInfo)) {
                if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += 1.0f;
                return damage + 1.0f;
            }
            break;
        case TESS_CREATURE_WARDED_FEET: {
            const auto* actor = target->actor;
            if (!actor || actor->id != ACTOR_EN_WF || damage <= 1.0f || !CastOwnerActive(play, actor) ||
                !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || actor->speedXZ != 0.0f ||
                actor->prevPos.x != actor->world.pos.x || actor->prevPos.z != actor->world.pos.z) break;
            const auto& push = actor->colChkInfo.displacement;
            if (push.x != 0.0f || push.y != 0.0f || push.z != 0.0f) break;
            const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
            s16 bearing;
            if (wolf.action == WOLFOS_ACTION_BLOCKING && wolf.actionTimer > 0 &&
                WolfosSoftReceiver(attack, target, hit) >= 0 &&
                Tesseract_DaruniaWaveBearing(attack, hit->acHitInfo, &bearing) &&
                attack->actor == RiphunterFighter(play, TESS_RECRUIT_DARUNIA)) return halveDamage();
            break;
        }
        case TESS_CREATURE_HEAVY_MASK: {
            const auto* actor = target->actor;
            if (!current.heavyMaskBroken && damage > 1.0f && actor && actor->id == ACTOR_EN_WF &&
                CastOwnerActive(play, actor) && (actor->bgCheckFlags & BGCHECKFLAG_GROUND) &&
                hit->bumper.hitPos.y - actor->world.pos.y <= HeavyMaskLowHeight &&
                WolfosSoftReceiver(attack, target, hit) >= 0) return halveDamage();
            break;
        }
        case TESS_CREATURE_RUNECLAD: {
            const auto* actor = target->actor;
            if (!actor || actor->id != ACTOR_EN_WF || !CastOwnerActive(play, actor) ||
                damage <= 1.0f || (target->acFlags & (AC_HIT | AC_BOUNCED)) != AC_HIT ||
                (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
                target->ac != attack->actor || hit->acHit != attack) break;
            const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
            const bool body = target == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
            const bool tail = target == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
            if ((!body && !tail) || (wolf.colliderSpheres.base.acFlags & AC_BOUNCED)) break;
            // The visible rune applies to each positive contribution before the two cylinders are pooled.
            if (std::bit_floor(flags) & (wolf.fireRune ? FireDamage : IceDamage)) return halveDamage();
            break;
        }
        case TESS_CREATURE_COLD_SHOULDER: {
            const auto* source = attack->actor;
            auto* actor = target->actor;
            if (flags != DMG_ARROW_ICE || damage < 1.0f || actor == nullptr ||
                actor->colChkInfo.damage >= 255 || source->id != ACTOR_EN_ARROW || !source->update ||
                !CastOwnerActive(play, actor) || actor->id != ACTOR_EN_WF ||
                (target->acFlags & (AC_HIT | AC_BOUNCED)) != AC_HIT ||
                (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
                target->ac != source || hit->acHit != attack) break;

            const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
            if (arrow.actor.parent || arrow.actor.params != ARROW_ICE ||
                attack != &arrow.collider.base || hit->acHitInfo != &arrow.collider.info) break;

            auto& wolf = *reinterpret_cast<EnWf*>(actor);
            const bool body = target == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
            const bool tail = target == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
            // Both soft cylinders contribute damage. The other may belong to a different attack.
            if ((!body && !tail) || (wolf.colliderSpheres.base.acFlags & AC_BOUNCED) || wolf.coldShoulderUsed ||
                (wolf.coldShoulderPending && wolf.coldShoulderFrame == play->gameplayFrames)) break;

            // Spend only if native damage intake subsequently applies this collision pass.
            wolf.coldShoulderFrame = play->gameplayFrames;
            const s16 incoming = static_cast<s16>(arrow.actor.world.rot.y + 0x8000);
            const s16 side = static_cast<s16>(wolf.actor.shape.rot.y - incoming);
            wolf.coldShoulderYaw = static_cast<s16>(incoming + (side >= 0 ? 0x4000 : -0x4000));
            wolf.coldShoulderReceiver = target;
            wolf.coldShoulderAttack = attack;
            wolf.coldShoulderElement = hit->acHitInfo;
            wolf.coldShoulderPending = true;
            return halveDamage();
        }
        case TESS_CREATURE_FADING_CREST: {
            const auto* actor = target->actor;
            if (current.fadingCrestOpen || damage <= 1.0f || !(flags & DMG_RANGED) ||
                !CastOwnerActive(play, actor) || actor->id != ACTOR_EN_WF ||
                (target->acFlags & (AC_HIT | AC_BOUNCED)) != AC_HIT ||
                (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
                target->ac != attack->actor || hit->acHit != attack) break;

            const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
            const bool body = target == &wolf.colliderCylinderBody.base && hit == &wolf.colliderCylinderBody.info;
            const bool tail = target == &wolf.colliderCylinderTail.base && hit == &wolf.colliderCylinderTail.info;
            if ((!body && !tail) || (wolf.colliderSpheres.base.acFlags & AC_BOUNCED)) break;

            const auto* source = attack->actor;
            const ColliderQuad* projectile = nullptr;
            if (source->id == ACTOR_EN_ARROW && !source->parent) {
                projectile = &reinterpret_cast<const EnArrow*>(source)->collider;
            } else if (source->id == ACTOR_ARMS_HOOK) {
                projectile = &reinterpret_cast<const ArmsHook*>(source)->collider;
            }
            // Resist this attack before the engine pools damage across the Wolfos's receivers.
            if (projectile && attack == &projectile->base && hit->acHitInfo == &projectile->info) return halveDamage();
            break;
        }
        case TESS_CREATURE_COLD_WAKE: {
            const auto& pos = hit->bumper.hitPos;
            if ((flags & FireDamage) && current.suffixField.ticks &&
                InSuffixField({ f32(pos.x), f32(pos.y), f32(pos.z) }, current.suffixField.radius, 53.0f)) {
                return halveDamage();
            }
            break;
        }
        case TESS_CREATURE_STOLEN_LIGHT:
            if ((flags & LightDamage) && std::any_of(std::begin(current.stolenLight), std::end(current.stolenLight),
                    [&](const auto& light) { return light.attack == attack->actor; })) {
                return halveDamage();
            }
            break;
        case TESS_CREATURE_TEMPERED_ASH: {
            if (!(flags & FireDamage) || Tesseract_CreatureAffix(target->actor) != TESS_CREATURE_TEMPERED_ASH) break;
            const auto* wolf = reinterpret_cast<const EnWf*>(target->actor);
            if (wolf->colliderSpheres.base.acFlags & AC_BOUNCED) break;
            if (attack->actor->id == ACTOR_MAGIC_FIRE && (flags & DMG_MAGIC_FIRE) && attack->actor != current.ashFire) {
                current.ashFire = attack->actor;
                current.temperedAsh = true;
                DefenseSparks(play, target->actor, { 255, 145, 61, 255 });
            }
            if (current.temperedAsh) return halveDamage();
            break;
        }
        default:
            break;
    }
    return damage;
}

extern "C" void Tesseract_ModifyCreatureDamage(PlayState* play, Actor* actor, const ColliderInfo* hit, bool tailOnly) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (affix < TESS_CREATURE_IRONHIDE || affix > TESS_CREATURE_RIMECLAD || !InRoom(play, *current.room) ||
        !hit->acHitInfo) {
        return;
    }
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    auto* attack = hit->acHit;
    auto* source = attack ? attack->actor : nullptr;
    const u32 element = flags & (FireDamage | IceDamage | LightDamage);
    int damage = actor->colChkInfo.damage;
    switch (affix) {
        case TESS_CREATURE_IRONHIDE:
            if (!current.ironhideBroken && (flags & ArmorBreakImpact)) {
                current.ironhideBroken = true;
                Tesseract_ForgeIronhide(play, actor, hit);
                DefenseSparks(play, actor, { 255, 191, 110, 255 });
                Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
            }
            if (!current.ironhideBroken && damage > 0 &&
                (flags & (DMG_DEKU_STICK | DMG_SLASH | DMG_ARROW_NORMAL | DMG_SLINGSHOT))) {
                damage = std::max(1, damage / 2);
            }
            break;
        case TESS_CREATURE_GLASSBACK: {
            s16 incomingYaw = source ? Actor_WorldYawTowardActor(actor, source) : actor->yawTowardsPlayer;
            if (source && source->id == ACTOR_EN_ARROW) {
                incomingYaw = static_cast<s16>(source->world.rot.y + 0x8000);
            }
            const int angle = std::abs(static_cast<int>(static_cast<s16>(incomingYaw - actor->shape.rot.y)));
            if (tailOnly || angle > 19000) damage *= 5;
            else if (damage > 0 && angle <= 0x3000) damage = std::max(1, damage / 2);
            break;
        }
        case TESS_CREATURE_HIDEBOUND: {
            const auto* player = GET_PLAYER(play);
            const bool thrust = source == &player->actor && player->meleeWeaponAnimation >= PLAYER_MWA_STAB_1H &&
                                player->meleeWeaponAnimation <= PLAYER_MWA_STAB_COMBO_2H;
            if (damage > 0 && (flags & DMG_SWORD) && !thrust) damage = std::max(1, damage / 2);
            break;
        }
        case TESS_CREATURE_PRISMATIC:
            if (flags & (ArmorBreakImpact | DMG_DEKU_NUT | DMG_BOOMERANG | DMG_HOOKSHOT)) {
                current.prismaticElement = 0;
            } else if (damage > 0 && element) {
                const u32 family = (element & FireDamage) ? FireDamage : (element & IceDamage) ? IceDamage : LightDamage;
                if (current.prismaticElement == family) {
                    damage = std::max(1, damage / 2);
                } else {
                    current.prismaticElement = family;
                    const Color_RGBA8 color = family == FireDamage ? Color_RGBA8{ 255, 133, 88, 255 }
                                             : family == IceDamage ? Color_RGBA8{ 119, 209, 255, 255 }
                                                                   : Color_RGBA8{ 255, 239, 153, 255 };
                    DefenseSparks(play, actor, color);
                }
            }
            break;
        case TESS_CREATURE_EXPOSED:
            if (damage > 0) {
                if (!current.exposedArmored) damage += std::max(1, damage / 2);
                else if (flags & (DMG_SWORD | DMG_DEKU_STICK | DMG_SLINGSHOT | DMG_ARROW_NORMAL | DMG_HAMMER |
                                  DMG_EXPLOSIVE | DMG_HOOKSHOT | DMG_BOOMERANG)) {
                    damage = std::max(1, damage / 2);
                }
            }
            break;
        case TESS_CREATURE_DRENCHED:
            if (damage > 0 && (flags & FireDamage)) {
                damage = std::max(1, damage / 2);
                DefenseSparks(play, actor, { 125, 178, 215, 255 });
            } else if (damage > 0 && (flags & IceDamage)) {
                damage += std::max(1, damage / 2);
                DefenseSparks(play, actor, { 164, 239, 255, 255 });
            }
            break;
        case TESS_CREATURE_EMBERCLAD:
            if (!current.emberArmorBroken && damage > 0 && (flags & ArmorBreakImpact)) {
                current.emberArmorBroken = true;
                DefenseSparks(play, actor, { 255, 143, 50, 255 });
                Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
                Tesseract_CreatureHazard(play, actor, actor->shape.rot.y);
            } else if (!current.emberArmorBroken && damage > 0 &&
                       (flags & (DMG_DEKU_STICK | DMG_SWORD | DMG_ARROW_NORMAL | DMG_SLINGSHOT))) {
                damage = std::max(1, damage / 2);
            }
            break;
        default:
            break;
    }
    actor->colChkInfo.damage = static_cast<u8>(std::clamp(damage, 0, 255));
}

extern "C" bool Tesseract_NockBracePassesArrow(PlayState* play, const ColliderQuad* attack, const ColliderJntSph* guard,
                                                const ColliderJntSphElement* part) {
    const auto* source = attack->base.actor;
    const auto* target = guard->base.actor;
    if (!source || source->id != ACTOR_EN_ARROW || source->params != ARROW_NORMAL || !source->update ||
        !target || target->id != ACTOR_EN_WF || !(guard->base.acFlags & AC_HARD) ||
        attack->info.toucher.dmgFlags != DMG_ARROW_NORMAL || !(attack->base.atFlags & AT_TYPE_PLAYER)) return false;
    const auto affix = Tesseract_CreatureAffix(target);
    if (affix != TESS_CREATURE_LINKED_GUARD && affix != TESS_CREATURE_IRON_RING) return false;

    const auto& wolf = *reinterpret_cast<const EnWf*>(target);
    const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
    return guard == &wolf.colliderSpheres && (part == &wolf.colliderSpheresElements[2] ||
                                             part == &wolf.colliderSpheresElements[3]) &&
           wolf.nockBrace && wolf.action == WOLFOS_ACTION_BLOCKING && wolf.actionTimer > 0 &&
           (target->bgCheckFlags & BGCHECKFLAG_GROUND) && Tesseract_IsEncounterMember(target) &&
           Tesseract_FieldActive(play) && !Tesseract_TrialRunning() && !arrow.isCsNut && !arrow.isSariaArrow &&
           Tesseract_HeroOwnsArrowHit(&attack->base, &attack->info);
}

extern "C" bool Tesseract_IronRingLightHit(const Collider* attack, const ColliderInfo* element) {
    const u32 flags = element->toucher.dmgFlags;
    // Ruto's Water spells borrow the physical arrow entry, as do some of Sheik's needles.
    if (flags == DMG_ARROW_NORMAL) {
        const auto* source = attack->actor;
        if (!source) return false;
        if (source->id != ACTOR_EN_ARROW) return Tesseract_FieldFighterId(source) == TESS_RECRUIT_SHEIK;
        const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
        return !arrow.isCsNut && source->params == ARROW_NORMAL && attack == &arrow.collider.base &&
               element == &arrow.collider.info;
    }
    constexpr u32 light = DMG_DEKU_STICK | DMG_SLINGSHOT | DMG_SLASH_KOKIRI | DMG_SLASH_MASTER;
    return (flags & light) && !(flags & ~light);
}

extern "C" void Tesseract_TurnSplitShield(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_SPLIT_SHIELD || !CastOwnerActive(play, actor) ||
        actor->id != ACTOR_EN_WF || !FormationCombatLive(play) || play->roomCtx.status || actor->freezeTimer ||
        !PackLeadStanding(actor) || reinterpret_cast<const EnWf*>(actor)->action != WOLFOS_ACTION_BLOCKING) {
        return;
    }

    constexpr f32 reach = 90.0f;
    f32 nearDistance = reach;
    f32 farDistance = reach;
    s16 nearYaw = 0;
    s16 farYaw = 0;
    auto& facing = actor->shape.rot.y;
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        auto* threat = RiphunterFighter(play, id);
        if (!threat || std::fabs(threat->world.pos.y - actor->world.pos.y) > 36.0f) continue;

        const f32 distance = Actor_WorldDistXZToActor(actor, threat);
        if (distance < 1.0f || distance >= farDistance) continue;

        const s16 yaw = Actor_WorldYawTowardActor(actor, threat);
        // Keep the rear open. A fighter behind this guard cannot turn it around.
        if (std::abs(static_cast<s16>(yaw - facing)) > 0x4000 || !WolfosSight(play, *actor, *threat)) continue;

        if (distance < nearDistance) {
            farDistance = nearDistance;
            farYaw = nearYaw;
            nearDistance = distance;
            nearYaw = yaw;
        } else {
            farDistance = distance;
            farYaw = yaw;
        }
    }

    // Both threats must fit in the same forward arc.
    const s16 spread = static_cast<s16>(farYaw - nearYaw);
    if (farDistance == reach || std::abs(spread) > 0x5555) return;

    const s16 center = static_cast<s16>(nearYaw + spread / 2);
    Math_ScaledStepToS(&facing, center, 0x1800);
    actor->world.rot.y = facing;
}

bool WovenCageBlocks(PlayState* play, Actor* wolf, Collider* attack, const ColliderInfo* hit) {
    if (play->gameplayFrames - current.wovenCage.start < WovenCageWarningTicks ||
        !(attack->atFlags & AT_TYPE_PLAYER) || (attack->atFlags & AT_BOUNCED)) return false;

    auto* source = attack->actor;
    if (!source || !source->update || (source->room >= 0 && source->room != wolf->room)) return false;
    const u32 flags = hit->toucher.dmgFlags;
    if (source->id == ACTOR_EN_ARROW) {
        constexpr u32 ranged = DMG_ARROW_NORMAL | DMG_ARROW_FIRE | DMG_ARROW_ICE | DMG_ARROW_LIGHT | DMG_SLINGSHOT;
        if (!(flags & ranged) || (flags & ~ranged) || source->parent || source->speedXZ <= 0.0f) return false;
        return !WovenCageGap(static_cast<s16>(source->world.rot.y + 0x8000));
    }

    constexpr u32 melee = DMG_SWORD | DMG_HAMMER | DMG_DEKU_STICK;
    if (!(flags & melee) || (flags & ~melee) || RiphunterFighter(play, FighterId(play, source)) != source ||
        Actor_WorldDistXZToActor(wolf, source) < 1.0f) return false;
    return !WovenCageGap(Actor_WorldYawTowardActor(wolf, source));
}

extern "C" bool Tesseract_CreatureDefenseContact(PlayState* play, Collider* attack, ColliderInfo* attackInfo,
                                                Collider* receiver, ColliderInfo* receiverInfo) {
    auto* actor = receiver->actor;
    const auto affix = Tesseract_CreatureAffix(actor);
    const bool lens = affix == TESS_CREATURE_ICE_LENS;
    const bool mask = affix == TESS_CREATURE_MASKWEAVING;
    const bool cage = affix == TESS_CREATURE_WOVEN_CAGE;
    const bool glass = affix == TESS_CREATURE_GLASS_HALL;
    const bool reform = affix == TESS_CREATURE_REFORMING;
    if ((affix != TESS_CREATURE_PLATED && affix != TESS_CREATURE_WARDED && !reform && !glass && !lens && !mask &&
         !cage && affix != TESS_CREATURE_STOLEN_LIGHT) || !InRoom(play, *current.room)) return false;
    const u32 flags = attackInfo->toucher.dmgFlags;
    auto* source = attack->actor;
    const bool damaging = !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
                          !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE);
    if (affix == TESS_CREATURE_STOLEN_LIGHT) {
        const auto* wolf = reinterpret_cast<const EnWf*>(actor);
        if (source && receiver == &wolf->colliderSpheres.base && wolf->action == WOLFOS_ACTION_BLOCKING &&
            (receiver->acFlags & AC_HARD)) {
            const bool arrow = source->id == ACTOR_EN_ARROW && !reinterpret_cast<const EnArrow*>(source)->isSariaArrow;
            const u8 fighter = arrow ? 0 : FighterId(play, source);
            const s16 from = arrow ? static_cast<s16>(source->world.rot.y + 0x8000)
                                   : Actor_WorldYawTowardActor(actor, source);
            if (fighter < TESS_RECRUIT_COUNT &&
                std::abs(static_cast<int>(static_cast<s16>(from - actor->shape.rot.y))) <= 0x3000) {
                current.stolenLight[fighter].next = true;
                DefenseSparks(play, source, { 177, 155, 235, 255 });
            }
        }
        return false;
    }
    const bool sameContact = current.blockedAttack == attack && current.blockedFrame == play->gameplayFrames;
    if (affix == TESS_CREATURE_PLATED) {
        auto* wolf = reinterpret_cast<EnWf*>(actor);
        if (receiver != &wolf->colliderSpheres.base) {
            // The registered guard precedes its body. Keep the same deflected hit out of both hurtboxes.
            return sameContact;
        }
        current.blockedAttack = attack;
        current.blockedFrame = play->gameplayFrames;
        if (flags & TESS_CREATURE_LIGHT_PROJECTILE) {
            // Consume the plate in collision order so a second projectile in this tick can reach the body.
            for (auto& part : wolf->colliderSpheresElements) part.info.bumper.dmgFlags &= ~TESS_CREATURE_LIGHT_PROJECTILE;
        }
        return false;
    }

    if (!damaging || (!cage && !(flags & (lens ? IceDamage : (FireDamage | IceDamage | LightDamage))))) {
        return false;
    }
    if ((glass || reform) && (!source || actor->id != ACTOR_EN_WF || actor != LivePackMember(current.members[0]))) return false;
    if (reform && !(attack->atFlags & AT_TYPE_PLAYER)) return false;
    if (mask || glass || reform || cage) {
        const auto* wolf = reinterpret_cast<const EnWf*>(actor);
        if ((mask && !MaskWardActive(play, actor)) ||
            (receiver != &wolf->colliderCylinderBody.base && receiver != &wolf->colliderCylinderTail.base)) return false;
        if (cage) {
            if (!WovenCageLive(play, actor)) return false;
            // Each bounced arrow retains its own soft receiver even if another hit overwrites blockedAttack.
            const bool stoppedHere = source && source->id == ACTOR_EN_ARROW && attack->at == actor &&
                (attack->atFlags & (AT_HIT | AT_BOUNCED)) == (AT_HIT | AT_BOUNCED) &&
                (attackInfo->toucherFlags & TOUCH_HIT) &&
                ((attackInfo->atHit == &wolf->colliderCylinderBody.base &&
                  attackInfo->atHitInfo == &wolf->colliderCylinderBody.info) ||
                 (attackInfo->atHit == &wolf->colliderCylinderTail.base &&
                  attackInfo->atHitInfo == &wolf->colliderCylinderTail.info));
            if (sameContact || stoppedHere) return true;
            if (!WovenCageBlocks(play, actor, attack, attackInfo)) return false;
        }
    }
    // A second hurtbox can report the same hit. Din's Fire can also overlap the ward over many ticks.
    if (sameContact || (source && source == current.absorbedFire)) {
        return true;
    }
    if (!mask && !cage && (lens ? current.iceAbsorbed : !current.wardReady)) return false;
    if (lens) {
        current.iceAbsorbed = true;
        auto& bolt = current.hazards[0];
        auto aim = GET_PLAYER(play)->actor.focus.pos;
        auto origin = actor->focus.pos;
        if (StartHazard(play, actor, bolt, origin, Math_Vec3f_Yaw(&origin, &aim), 38)) {
            bolt.rise = std::clamp((aim.y - origin.y) * 7.0f /
                                  std::max(1.0f, Math_Vec3f_DistXZ(&origin, &aim)), -3.5f, 3.5f);
        }
    } else if (!mask && !cage) {
        current.wardReady = false;
        if (reform) current.reformingBroken = true;
        else current.wardCooldown = 110;
        if (glass) {
            // Fix all eight lanes at the break. The ring finishes well before the next ward can form.
            Tesseract_CreatureTell(play, actor);
            for (size_t i = 0; i < ARRAY_COUNT(current.glassShards); ++i) {
                auto& shard = current.glassShards[i];
                shard.fighter = TESS_RECRUIT_COUNT;
                const s16 yaw = static_cast<s16>(actor->shape.rot.y + i * 0x2000);
                StartHazard(play, actor, shard.shot, CastMuzzle(*actor), yaw, 48);
            }
        }
        Tesseract_FieldLightWardDispelled(play, attack, actor);
    }
    current.blockedAttack = attack;
    current.blockedFrame = play->gameplayFrames;
    if (source && source->id == ACTOR_MAGIC_FIRE) current.absorbedFire = source;
    if (source && source->id == ACTOR_EN_ARROW) {
        // Let the native arrow rebound without attaching the warded actor or crediting a landed attack.
        attack->atFlags |= AT_HIT | AT_BOUNCED;
        attack->at = actor;
        attackInfo->atHit = receiver;
        attackInfo->atHitInfo = receiverInfo;
        attackInfo->toucherFlags |= TOUCH_HIT;
    }
    DefenseSparks(play, actor, { 205, 242, 255, 255 });
    Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
    return true;
}

extern "C" void Tesseract_CreatureWardUpdate(PlayState* play, Actor* actor) {
    const auto affix = Tesseract_CreatureAffix(actor);
    const bool reform = affix == TESS_CREATURE_REFORMING;
    if ((!reform && affix != TESS_CREATURE_WARDED && affix != TESS_CREATURE_GLASS_HALL) ||
        !InRoom(play, *current.room)) return;
    if (reform && (current.reformingBroken || actor != LivePackMember(current.members[0]))) return;
    if (current.wardCooldown > 0 && --current.wardCooldown > 0) return;
    const Color_RGBA8 blue{ 117, 206, 255, 255 };
    if (!current.wardReady) {
        current.wardReady = true;
        DefenseSparks(play, actor, blue);
        Audio_PlayActorSound2(actor, NA_SE_EN_LIGHT_ARROW_HIT);
    } else if (play->gameplayFrames % 12 == 0) {
        DefenseSparks(play, actor, blue);
    }
}

extern "C" void Tesseract_CreatureArmorOnContact(PlayState* play, Actor* actor, const Collider* attack) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_EXPOSED || !InRoom(play, *current.room) ||
        current.exposedArmored || (attack->atFlags & (AT_HIT | AT_BOUNCED)) != AT_HIT || !attack->at) {
        return;
    }
    current.exposedArmored = true;
    DefenseSparks(play, actor, { 255, 205, 105, 255 });
    Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
}

extern "C" bool Tesseract_CreaturePackNearby(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_STEADFAST || !InRoom(play, *current.room)) return false;
    for (u8 i = 1; i < current.count; ++i) {
        const auto& member = current.members[i];
        auto* ally = member.actor;
        if (ally && member.prepared && !member.defeated && ally->update && ally->colChkInfo.health &&
            (ally->flags & ACTOR_FLAG_ATTENTION_ENABLED) && ally->room == actor->room &&
            std::fabs(ally->world.pos.y - actor->world.pos.y) < 40.0f &&
            Actor_WorldDistXZToActor(actor, ally) < 110.0f && ClearLine(play, actor->focus.pos, ally->focus.pos)) {
            return true;
        }
    }
    return false;
}

extern "C" bool Tesseract_CreatureDominant(PlayState* play, Actor* actor) {
    if (PackAffix(play) != TESS_CREATURE_DOMINANT) return false;
    auto* member = Find(actor);
    auto* lead = LivePackMember(current.members[0]);
    if (!lead || lead == actor || !member || !LivePackMember(*member) || !PackLeadStanding(lead) ||
        !PackmatesClose(play, lead, actor, 115.0f)) return false;
    if (play->gameplayFrames % 14 == 0) Mark(play, actor->focus.pos, { 255, 213, 115, 255 });
    return true;
}

extern "C" bool Tesseract_CreaturePackCharge(PlayState* play, Actor* actor, s16 yaw) {
    if (PackAffix(play) != TESS_CREATURE_VANGUARD || actor != current.members[0].actor ||
        current.chargeStarted || !Tesseract_CreatureLane(play, &actor->world.pos, yaw, 18.0f)) return false;
    current.chargeStarted = true;
    current.chargeYaw = yaw;
    GiveNearbyPackOrder(play, actor, 28, { 255, 213, 115, 255 });
    return true;
}

extern "C" bool Tesseract_CreaturePackChargeUsed(PlayState* play, Actor* actor) {
    return PackAffix(play) == TESS_CREATURE_VANGUARD && actor == current.members[0].actor && current.chargeStarted;
}

extern "C" bool Tesseract_CreatureQuickSlash(Actor* actor) {
    if (current.firstStrike != FirstPackStrike::Packmate ||
        PackAffix(gPlayState) != TESS_CREATURE_COMPETITIVE ||
        Tesseract_CreatureAffix(actor) != TESS_CREATURE_COMPETITIVE) return false;
    current.firstStrike = FirstPackStrike::Resolved;
    return true;
}

static TesseractPackOrder DuelistOrder(PlayState* play, Actor* wolf, Player* player, bool ready, Vec3f* destination) {
    if (!ready || player->zTargetActiveTimer < 5 || !(player->stateFlags1 & PLAYER_STATE1_HOSTILE_LOCK_ON) ||
        player->focusActor != wolf || player->autoLockOnActor == wolf || !gSaveContext.health ||
        play->roomCtx.status || play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        !PackmatesClose(play, wolf, &player->actor, 185.0f)) {
        return TESS_PACK_NO_ORDER;
    }
    const auto* native = reinterpret_cast<const EnWf*>(wolf);
    const bool moving = native->action == WOLFOS_ACTION_PACK_MOVE;
    const f32 distance = Actor_WorldDistXZToActor(wolf, &player->actor);
    const f32 close = moving && native->packOrder == TESS_PACK_RETREAT ? 74.0f : 56.0f;
    const f32 far = moving && native->packOrder == TESS_PACK_ADVANCE ? 88.0f : 112.0f;
    if (distance >= close && distance <= far) return TESS_PACK_NO_ORDER;

    const s16 bearing = Actor_WorldYawTowardActor(&player->actor, wolf);
    auto goal = Along(player->actor.world.pos, bearing, distance < close ? 89.0f : 73.0f);
    goal.y = wolf->world.pos.y;
    const f32 steps = Math_Vec3f_DistXZ(&wolf->world.pos, &goal);
    if (steps <= 13.0f || !Tesseract_CreatureLane(play, &wolf->world.pos,
                                               Actor_WorldYawTowardPoint(wolf, &goal), steps)) return TESS_PACK_NO_ORDER;
    *destination = goal;
    Tesseract_CreatureTell(play, wolf);
    return distance < close ? TESS_PACK_RETREAT : TESS_PACK_ADVANCE;
}

static TesseractPackOrder FocusPackOrder(PlayState* play, Actor* wolf, Player* player, TesseractCreatureAffix affix,
                                        bool ready, Vec3f* destination) {
    if (!ready || play->roomCtx.status || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        play->transitionMode != TRANS_MODE_OFF) return TESS_PACK_NO_ORDER;
    const auto* native = reinterpret_cast<const EnWf*>(wolf);
    const bool chasing = affix == TESS_CREATURE_CHASER;
    const bool flanking = affix == TESS_CREATURE_BACKBITER;
    const auto& chase = current.chaser;
    if (chasing && (chase.dodges < 2 || play->gameplayFrames - chase.lastDodge >= ChaserPursuitWindow)) {
        return TESS_PACK_NO_ORDER;
    }
    const bool seekingWard = affix == TESS_CREATURE_WARDSEEKER;
    const bool pressure = flanking || seekingWard || affix == TESS_CREATURE_FRONTBREAKER;
    if (pressure && native->affixCooldown) return TESS_PACK_NO_ORDER;

    Actor* fighters[TESS_RECRUIT_COUNT]{};
    int count = 0;
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        fighters[id] = RiphunterFighter(play, id);
        if (fighters[id]) ++count;
    }
    if (!pressure && !chasing && count < 2) return TESS_PACK_NO_ORDER;

    constexpr f32 reach = 168.0f;
    constexpr f32 clawRange = 43.0f;
    f32 nearest = reach;
    Actor* selected = nullptr;
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        auto* fighter = fighters[id];
        if (!fighter) continue;
        const f32 distance = Actor_WorldDistXZToActor(wolf, fighter);
        if (distance >= nearest || !PackmatesClose(play, wolf, fighter, reach)) continue;
        if (chasing) {
            if (fighter != chase.target || !(fighter->bgCheckFlags & BGCHECKFLAG_GROUND)) continue;
        } else if (flanking) {
            if (!fighter->draw || !Tesseract_CreatureFlank(wolf, fighter)) continue;
            if (id == TESS_RECRUIT_NONE) {
                if (!(fighter->bgCheckFlags & BGCHECKFLAG_GROUND)) continue;
            } else {
                // Field companions follow a floor ray without updating the native ground bit.
                auto support = fighter->world.pos;
                if (!SafeFloor(play, support) || std::fabs(support.y - fighter->world.pos.y) > 4.0f) continue;
            }
        } else if (seekingWard) {
            if (!Tesseract_FieldHasWard(play, id)) continue;
        } else if (pressure) {
            const bool guarding = id == 0
                ? player->currentShield != PLAYER_SHIELD_NONE && (player->stateFlags1 & PLAYER_STATE1_SHIELDING)
                : Tesseract_FieldIsGuarding(play, id);
            const auto facing = static_cast<s16>(Actor_WorldYawTowardActor(fighter, wolf) - fighter->shape.rot.y);
            if (!guarding || std::abs(static_cast<int>(facing)) > 0x4000) continue;
        } else if (std::any_of(std::begin(fighters), std::end(fighters), [&](Actor* other) {
                       return other && other != fighter && PackmatesClose(play, fighter, other, 88.0f);
                   })) continue;

        const f32 lane = distance > clawRange ? distance - 25.0f : distance;
        if ((pressure || distance > clawRange) &&
            !Tesseract_CreatureLane(play, &wolf->world.pos, Actor_WorldYawTowardActor(wolf, fighter), lane)) continue;
        selected = fighter;
        nearest = distance;
    }
    if (!selected) return TESS_PACK_NO_ORDER;
    if (nearest <= clawRange) {
        if (!pressure) return TESS_PACK_NO_ORDER;
        *destination = selected->world.pos;
        Tesseract_CreatureTell(play, wolf);
        return TESS_PACK_PRESS;
    }

    *destination = Along(wolf->world.pos, Actor_WorldYawTowardActor(wolf, selected), nearest - 25.0f);
    if (native->action != WOLFOS_ACTION_PACK_MOVE) Tesseract_CreatureTell(play, wolf);
    return TESS_PACK_ADVANCE;
}

extern "C" void Tesseract_RecordFootingBrace(PlayState* play, Actor* actor) {
    if (!current.room || !InRoom(play, *current.room) || !FormationCombatLive(play) ||
        actor != LivePackMember(current.members[0]) || actor->freezeTimer || !PackLeadStanding(actor)) return;

    u16 peers = 0;
    for (u8 i = 1; i < current.count; ++i) {
        auto* peer = LivePackMember(current.members[i]);
        if (peer && FormationPeer(play, actor, peer, SharedFootingRange)) peers |= 1u << i;
    }

    const u32 frame = play->gameplayFrames;
    const auto& last = current.footingBrace[(frame - 1) % 2];
    if (peers && (last.frame != frame - 1 || !last.peers)) {
        Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
        Tesseract_CreatureTell(play, actor);
        Mark(play, actor->focus.pos, { 180, 220, 135, 255 });
    }
    current.footingBrace[frame % 2] = { frame, peers };
}

extern "C" bool Tesseract_HasSharedFooting(PlayState* play, Actor* actor) {
    if (!gSaveContext.ship.tesseractEnabled || !current.affix ||
        current.affix->id != TESS_CREATURE_SHARED_FOOTING || !InRoom(play, *current.room) ||
        !FormationCombatLive(play) || actor->freezeTimer || !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        (actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW)) return false;

    // Native collision consumes the preceding frame's registered colliders. Its brace survives
    // either Wolfos update order when the same collision pass also hits the lead.
    const u32 collisionFrame = play->gameplayFrames - 1;
    const auto& brace = current.footingBrace[collisionFrame % 2];
    if (brace.frame != collisionFrame || !brace.peers) return false;
    auto* member = Find(actor);
    return member && LivePackMember(*member) && (brace.peers & (1u << (member - current.members)));
}

extern "C" void Tesseract_SignalShieldLine(PlayState* play, Actor* actor) {
    if (!current.room || !InRoom(play, *current.room) || !FormationCombatLive(play) ||
        actor != LivePackMember(current.members[0]) || actor->freezeTimer || !PackLeadStanding(actor)) return;

    bool signaled = false;
    for (u8 i = 1; i < current.count; ++i) {
        auto& member = current.members[i];
        auto* peer = LivePackMember(member);
        const bool eligible = peer && FormationPeer(play, actor, peer, ShieldLineRange) && ShieldLineReady(peer);
        member.packOrderUntil = eligible ? play->gameplayFrames + ShieldLineTicks : 0;
        if (eligible) {
            Mark(play, peer->focus.pos, { 155, 205, 255, 255 });
            signaled = true;
        }
    }
    if (signaled) {
        Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
        Tesseract_CreatureTell(play, actor);
    }
}

namespace {
constexpr f32 OpenfieldMinRange = 100.0f;
constexpr f32 OpenfieldMaxRange = 175.0f;
constexpr f32 OpenfieldMaxHeight = 20.0f;
constexpr f32 OpenfieldSeekDistance = 44.0f;
// Thirteen dash updates travel 91.35 speed units before Actor_UpdatePos applies the update rate.
constexpr f32 OpenfieldDashTravel = 92.0f;

bool OpenfieldActive(PlayState* play, const Actor* wolf) {
    return Tesseract_CreatureAffix(wolf) == TESS_CREATURE_OPENFIELD && CastOwnerActive(play, wolf) &&
           FormationCombatLive(play) && !wolf->freezeTimer && !(wolf->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) &&
           (wolf->bgCheckFlags & BGCHECKFLAG_GROUND);
}

bool OpenfieldCorridor(PlayState* play, const Vec3f& feet, s16 yaw, f32 length) {
    if (!(length > 0.0f) || !StableWolfosLane(play, feet, yaw, length)) return false;

    // Match the native Wolfos wall-check height and radius along the supported ground route.
    const s32 samples = std::max(1, static_cast<s32>(std::ceil(length / 8.0f)));
    for (s32 i = 0; i <= samples; ++i) {
        auto chest = Along(feet, yaw, length * i / samples);
        chest.y += 32.0f;
        if (BgCheck_SphVsFirstWall(&play->colCtx, &chest, 30.0f)) return false;
    }
    return true;
}

bool OpenfieldRange(Vec3f feet, const Actor& target) {
    Vec3f aim = target.world.pos;
    const f32 distance = Math_Vec3f_DistXZ(&feet, &aim);
    return distance > OpenfieldMinRange && distance < OpenfieldMaxRange &&
           std::fabs(feet.y - target.world.pos.y) <= OpenfieldMaxHeight;
}

bool WolfosLaneUnoccupied(PlayState* play, Actor* wolf, Vec3f from, Vec3f to, bool leavingContact = false);

// Screen the entire leg before committing and again from the actual feet before each movement.
bool RunningTrackLane(PlayState* play, Actor* wolf, Vec3f from, Vec3f to) {
    const f32 length = Math_Vec3f_DistXZ(&from, &to);
    const s16 yaw = Math_Vec3f_Yaw(&from, &to);
    if (length <= 1.0f || !OpenfieldCorridor(play, from, yaw, length)) return false;
    const s32 samples = static_cast<s32>(std::ceil(length / 8.0f));
    for (s32 i = 0; i <= samples; ++i) {
        auto point = Along(from, yaw, length * i / samples);
        if (!RootcallFloor(play, point)) return false;
        f32 surface = point.y;
        WaterBox* water = nullptr;
        if (WaterBox_GetSurface1(play, &play->colCtx, point.x, point.z, &surface, &water) && surface >= point.y) {
            return false;
        }
    }

    return WolfosLaneUnoccupied(play, wolf, from, to);
}

bool WolfosLaneUnoccupied(PlayState* play, Actor* wolf, Vec3f from, Vec3f to, bool leavingContact) {
    // Dynamic actors can occupy an otherwise clear stretch of static floor.
    const f32 dx = to.x - from.x;
    const f32 dz = to.z - from.z;
    for (const auto category : { ACTORCAT_PLAYER, ACTORCAT_NPC, ACTORCAT_ENEMY, ACTORCAT_PROP, ACTORCAT_BG,
                                 ACTORCAT_DOOR, ACTORCAT_CHEST, ACTORCAT_EXPLOSIVE, ACTORCAT_BOSS }) {
        for (const auto* other = play->actorCtx.actorLists[category].head; other; other = other->next) {
            if (other == wolf || !other->update || (other->room >= 0 && other->room != wolf->room) ||
                std::fabs(other->world.pos.y - from.y) > 80.0f) continue;
            const f32 x = other->world.pos.x - from.x;
            const f32 z = other->world.pos.z - from.z;
            const f32 t = std::clamp((x * dx + z * dz) / (dx * dx + dz * dz), 0.0f, 1.0f);
            const f32 clearance = 30.0f + std::max(18.0f, static_cast<f32>(other->colChkInfo.cylRadius));
            if (leavingContact && t == 0.0f && SQ(x - dx) + SQ(z - dz) >= SQ(clearance)) continue;
            if (SQ(x - dx * t) + SQ(z - dz * t) < SQ(clearance)) return false;
        }
    }
    return true;
}

TesseractPackOrder SilentHuntOrder(PlayState* play, Actor* wolf, bool ready, Vec3f& destination) {
    auto& hunt = current.silentHunt;
    const auto& native = *reinterpret_cast<const EnWf*>(wolf);
    if (!CastOwnerActive(play, wolf) || !FormationCombatLive(play) || play->roomCtx.status || wolf->freezeTimer ||
        native.action == WOLFOS_ACTION_WAIT_TO_APPEAR) {
        hunt = {};
        return TESS_PACK_NO_ORDER;
    }

    auto& target = GET_PLAYER(play)->actor;
    const u32 frame = play->gameplayFrames;
    if (hunt.target != &target || frame - hunt.observedFrame != 1u) hunt = {};
    hunt.target = &target;
    hunt.observedFrame = frame;

    const bool visible = WolfosSight(play, *wolf, target);
    if (!hunt.recoveryTicks) {
        if (visible) {
            const f32 range = Actor_WorldDistXZToActor(wolf, &target);
            if (range < 36.0f || range > 180.0f || std::fabs(wolf->world.pos.y - target.world.pos.y) > 48.0f) {
                hunt.marked = false;
            } else {
                if (ready && !hunt.marked) {
                    Mark(play, target.focus.pos, { 215, 205, 140, 255 });
                    hunt.marked = true;
                }
                if (hunt.marked) hunt.lastSeen = target.focus.pos;
            }
            return TESS_PACK_NO_ORDER;
        }
        if (!hunt.marked) return TESS_PACK_NO_ORDER;
        hunt.marked = false;
        hunt.recoveryTicks = 32;
        hunt.triedFlank = false;
    }

    if (--hunt.recoveryTicks == 0 || !ready) {
        hunt.remaining = 0.0f;
        return TESS_PACK_NO_ORDER;
    }

    const auto& push = wolf->colChkInfo.displacement;
    const bool canMove = R_UPDATE_RATE > 0.0f && !(wolf->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_WATER)) &&
                         push.x == 0.0f && push.y == 0.0f && push.z == 0.0f;
    if (hunt.remaining > 0.0f) {
        const f32 left = Actor_WorldDistXZToPoint(wolf, &hunt.flank);
        const f32 traveled = hunt.remaining - left;
        if (canMove && native.action == WOLFOS_ACTION_PACK_MOVE && native.packOrder == TESS_PACK_TRACK &&
            left > 1.0f && traveled > 0.0f && traveled <= R_UPDATE_RATE * 3.0f + 0.5f &&
            RunningTrackLane(play, wolf, wolf->world.pos, hunt.flank)) {
            hunt.remaining = left;
            destination = hunt.flank;
            return TESS_PACK_TRACK;
        }
        hunt.remaining = 0.0f;
    }

    if (canMove && !hunt.triedFlank) {
        hunt.triedFlank = true;
        // Commit to a side of the last visible point. Movement behind the cover cannot steer the flank.
        const s16 bearing = Actor_WorldYawTowardPoint(wolf, &hunt.lastSeen);
        for (const int turn : { 0x2000, -0x2000, 0x3000, -0x3000 }) {
            auto goal = Along(hunt.lastSeen, static_cast<s16>(bearing + 0x8000 + turn), 84.0f);
            goal.y = wolf->world.pos.y;
            const f32 length = Actor_WorldDistXZToPoint(wolf, &goal);
            if (length <= 13.0f || length > 128.0f || !RootcallFloor(play, goal)) continue;
            auto eye = goal;
            eye.y += 25.0f;
            if (!ClearLine(play, eye, hunt.lastSeen) || !ClearLine(play, hunt.lastSeen, eye) ||
                !RunningTrackLane(play, wolf, wolf->world.pos, goal)) continue;
            hunt.flank = destination = goal;
            hunt.remaining = length;
            return TESS_PACK_TRACK;
        }
    }

    if (!visible) {
        destination = hunt.lastSeen;
        return TESS_PACK_LOOK;
    }
    hunt.recoveryTicks = 0;
    return TESS_PACK_NO_ORDER;
}

// Cover must hide the center and both shoulders behind solid scene walls.
bool WolfosCover(PlayState* play, Vec3f eye, Vec3f feet) {
    const s16 across = static_cast<s16>(Math_Vec3f_Yaw(&eye, &feet) + 0x4000);
    feet.y += 25.0f;
    for (const f32 offset : { 0.0f, -20.0f, 20.0f }) {
        auto end = Along(feet, across, offset);
        CollisionPoly* wall = nullptr;
        Vec3f hit;
        s32 bg;
        // Match StaticLookup_AddPoly. Tree trunks can slope slightly on either face.
        if (!BgCheck_EntityLineTest1(&play->colCtx, &eye, &end, &hit, &wall, true, true, true, true, &bg) ||
            !wall || bg != BGCHECK_SCENE || wall->normal.y > COLPOLY_SNORMAL(0.5f) ||
            wall->normal.y < COLPOLY_SNORMAL(-0.8f) || SurfaceType_IsWallDamage(&play->colCtx, wall, bg) ||
            SurfaceType_GetSceneExitIndex(&play->colCtx, wall, bg) || ClearLine(play, end, eye)) return false;
    }
    return true;
}

TesseractPackOrder WolfosSightOrder(PlayState* play, Actor* wolf, bool ready, Vec3f& destination) {
    auto& sight = current.sight;
    auto& native = *reinterpret_cast<EnWf*>(wolf);
    const bool watch = current.affix->id == TESS_CREATURE_LAST_WATCH;
    const bool lost = watch || current.affix->id == TESS_CREATURE_LOST_TRAIL;
    const bool jumping = lost && native.action == WOLFOS_ACTION_TURN_TOWARDS_PLAYER &&
                         !(wolf->flags & ACTOR_FLAG_ATTACHED_TO_ARROW);
    if (!CastOwnerActive(play, wolf) || !FormationCombatLive(play) || play->roomCtx.status || wolf->freezeTimer ||
        (!PackLeadStanding(wolf) && !jumping) || native.action == WOLFOS_ACTION_WAIT_TO_APPEAR) {
        sight = {};
        return TESS_PACK_NO_ORDER;
    }
    auto& player = GET_PLAYER(play)->actor;
    if (lost) {
        if (watch ? LastWatchSight(play, *wolf, player) : WolfosSight(play, *wolf, player)) {
            sight.bearing = Actor_WorldYawTowardActor(wolf, &player);
            sight.seen = true;
            sight.ticks = 0;
            return TESS_PACK_NO_ORDER;
        }
        // An airborne somersault retains its momentum. Start the sweep only on landing.
        if (jumping && !(wolf->bgCheckFlags & BGCHECKFLAG_GROUND)) return TESS_PACK_LOOK;
        // A single sweep around the last visible bearing. Stay still until sight returns.
        if (sight.seen) {
            sight.seen = false;
            sight.ticks = 32;
            Tesseract_CreatureTell(play, wolf);
        } else if (!sight.ticks && native.action != WOLFOS_ACTION_PACK_MOVE) {
            sight.bearing = wolf->shape.rot.y;
        }
        s16 yaw = sight.bearing;
        if (sight.ticks) {
            --sight.ticks;
            yaw += static_cast<s16>(Math_SinS((32 - sight.ticks) * 0x800) * 0x2000);
        }
        destination = Along(wolf->world.pos, yaw, 40.0f);
        return TESS_PACK_LOOK;
    }

    const auto& push = wolf->colChkInfo.displacement;
    if (!ready || wolf->colChkInfo.health >= native.affixMaxHealth || R_UPDATE_RATE <= 0 ||
        push.x != 0.0f || push.y != 0.0f || push.z != 0.0f || !wolf->floorPoly || wolf->floorBgId != BGCHECK_SCENE ||
        (wolf->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_WATER))) {
        sight = {};
        return TESS_PACK_NO_ORDER;
    }
    if (sight.remaining > 0.0f || sight.ticks) {
        const f32 left = Actor_WorldDistXZToPoint(wolf, &sight.goal);
        if (native.action != WOLFOS_ACTION_PACK_MOVE ||
            (sight.remaining > 0.0f && (native.packOrder != TESS_PACK_TRACK || left >= sight.remaining ||
                                       sight.remaining - left > R_UPDATE_RATE * 3.0f + 0.5f))) {
            sight = {};
            return TESS_PACK_NO_ORDER;
        }
        if (left > 1.0f && sight.remaining > 0.0f &&
            WolfosCover(play, player.focus.pos, sight.goal) && RunningTrackLane(play, wolf, wolf->world.pos, sight.goal)) {
            sight.remaining = left;
            destination = sight.goal;
            return TESS_PACK_TRACK;
        }
        if (left <= 1.0f && WolfosCover(play, player.focus.pos, wolf->world.pos)) {
            if (sight.remaining > 0.0f) {
                sight.remaining = 0;
                sight.ticks = 16;
                Tesseract_CreatureTell(play, wolf);
            }
            --sight.ticks;
            destination = Along(wolf->world.pos, sight.bearing, 40.0f);
            return TESS_PACK_LOOK;
        }
        sight = {};
        return TESS_PACK_NO_ORDER;
    }

    if (native.affixCooldown || !WolfosSight(play, *wolf, player)) return TESS_PACK_NO_ORDER;
    native.affixCooldown = 8;
    const s16 bearing = Actor_WorldYawTowardActor(wolf, &player);
    for (const f32 distance : { 72.0f, 96.0f, 114.0f }) {
        for (const int turn : { 0x4000, -0x4000, 0x3000, -0x3000, 0x5000, -0x5000 }) {
            auto goal = Along(wolf->world.pos, static_cast<s16>(bearing + turn), distance);
            if (!RootcallFloor(play, goal) || !WolfosCover(play, player.focus.pos, goal) ||
                !RunningTrackLane(play, wolf, wolf->world.pos, goal)) continue;
            native.affixCooldown = 100;
            sight.bearing = bearing;
            sight.goal = destination = goal;
            sight.remaining = distance;
            return TESS_PACK_TRACK;
        }
    }
    return TESS_PACK_NO_ORDER;
}

// Compare both shooting positions against the same live approach, so movement of the
// target or the packmate alone cannot earn the shot.
bool CrossfireAngle(Vec3f target, Vec3f peer, Vec3f origin, Vec3f goal) {
    const s16 approach = Math_Vec3f_Yaw(&target, &peer);
    const int before = std::abs(int(s16(Math_Vec3f_Yaw(&target, &origin) - approach)));
    const int after = std::abs(int(s16(Math_Vec3f_Yaw(&target, &goal) - approach)));
    return after >= 0x1C72 && after >= before + 0x071C; // At least 40 degrees apart, improved by ten.
}

bool CrossfireLane(PlayState* play, Actor* wolf, Vec3f feet, s16 yaw) {
    auto& target = GET_PLAYER(play)->actor;
    const f32 range = Math_Vec3f_DistXZ(&feet, &target.world.pos);
    if (range < 100.0f || range > 194.0f || std::fabs(feet.y - target.world.pos.y) > 20.0f ||
        std::abs(int(s16(Math_Vec3f_Yaw(&feet, &target.world.pos) - yaw))) > 0x0400) return false;
    auto point = feet;
    point.y += 32.0f;
    if (!CreatureCueVisible(play, point, 1.0f) || !ClearLine(play, point, target.focus.pos)) return false;
    for (f32 left = range; left > 0.0f; left -= SparkSpeed) {
        auto next = Along(point, yaw, SparkSpeed);
        if (!CrossfireStepClear(play, wolf, point, next)) return false;
        point = next;
    }
    return true;
}

TesseractPackOrder CrossfireOrder(PlayState* play, Actor* wolf, bool ready, Vec3f& destination) {
    auto& flank = current.crossfire;
    auto& native = *reinterpret_cast<EnWf*>(wolf);
    const auto& push = wolf->colChkInfo.displacement;
    const u32 frame = play->gameplayFrames;
    if (!CastOwnerActive(play, wolf) || !FormationCombatLive(play) || play->roomCtx.status || !PackLeadStanding(wolf) ||
        wolf->freezeTimer || (wolf->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_WATER)) ||
        push.x != 0.0f || push.z != 0.0f || R_UPDATE_RATE <= 0) {
        flank = {};
        return TESS_PACK_NO_ORDER;
    }

    auto& target = GET_PLAYER(play)->actor;
    if (flank.peer) {
        auto* peer = flank.slot < current.count ? LivePackMember(current.members[flank.slot]) : nullptr;
        if (peer != flank.peer || frame - flank.frame != 1u || !FormationPeer(play, wolf, peer, 235.0f) ||
            !native.affixCooldown) {
            flank = {};
            return TESS_PACK_NO_ORDER;
        }
        flank.frame = frame;
        if (flank.braced) {
            if (native.action != WOLFOS_ACTION_AFFIX || native.affixTicks <= native.affixActiveTicks) flank = {};
            return TESS_PACK_NO_ORDER;
        }

        const f32 left = Actor_WorldDistXZToPoint(wolf, &flank.goal);
        if (!ready || native.action != WOLFOS_ACTION_PACK_MOVE || native.packOrder != TESS_PACK_TRACK ||
            left >= flank.remaining || flank.remaining - left > R_UPDATE_RATE * 3.0f + 0.5f ||
            !CrossfireAngle(target.world.pos, peer->world.pos, flank.origin, flank.goal)) {
            flank = {};
            return TESS_PACK_NO_ORDER;
        }
        if (left <= 1.0f) {
            if (Actor_WorldDistXZToPoint(wolf, &flank.origin) >= 46.0f &&
                CrossfireAngle(target.world.pos, peer->world.pos, flank.origin, wolf->world.pos) &&
                CrossfireLane(play, wolf, wolf->world.pos, Actor_WorldYawTowardActor(wolf, &target))) {
                flank.braced = true;
                return TESS_PACK_CROSSFIRE;
            }
            flank = {};
            return TESS_PACK_NO_ORDER;
        }
        if (!RunningTrackLane(play, wolf, wolf->world.pos, flank.goal)) {
            flank = {};
            return TESS_PACK_NO_ORDER;
        }
        flank.remaining = left;
        destination = flank.goal;
        return TESS_PACK_TRACK;
    }

    if (!ready || native.affixCooldown || native.action == WOLFOS_ACTION_PACK_MOVE ||
        !OpenfieldRange(wolf->world.pos, target) || !CreatureCueVisible(play, wolf->focus.pos, 1.0f) ||
        !ClearLine(play, wolf->focus.pos, target.focus.pos)) return TESS_PACK_NO_ORDER;
    for (u8 i = 1; i < current.count; ++i) {
        auto* peer = LivePackMember(current.members[i]);
        if (!peer || !FormationPeer(play, wolf, peer, 235.0f) ||
            reinterpret_cast<EnWf*>(peer)->action != WOLFOS_ACTION_RUN_AT_PLAYER ||
            !CreatureCueVisible(play, peer->focus.pos, 1.0f) || !ClearLine(play, peer->focus.pos, target.focus.pos))
            continue;
        const s16 heading = Actor_WorldYawTowardActor(peer, &target);
        const f32 advance = (peer->world.pos.x - peer->prevPos.x) * Math_SinS(heading) +
                            (peer->world.pos.z - peer->prevPos.z) * Math_CosS(heading);
        if (peer->speedXZ <= 0.0f || advance < 1.0f ||
            std::abs(int(s16(peer->world.rot.y - heading))) >= 0x2000) continue;
        const s16 toward = Actor_WorldYawTowardActor(wolf, &target);
        // A diagonal flank can clear a rear packmate that obstructs a pure sidestep.
        for (s16 side : { s16(toward - 0x4000), s16(toward + 0x4000),
                          s16(toward - 0x2000), s16(toward + 0x2000) }) {
            auto goal = Along(wolf->world.pos, side, 48.0f);
            if (!CrossfireAngle(target.world.pos, peer->world.pos, wolf->world.pos, goal) ||
                !RootcallFloor(play, goal) || !RunningTrackLane(play, wolf, wolf->world.pos, goal) ||
                !CrossfireLane(play, wolf, goal, Math_Vec3f_Yaw(&goal, &target.world.pos))) continue;
            flank.peer = peer;
            flank.slot = i;
            flank.frame = frame;
            flank.origin = wolf->world.pos;
            flank.goal = goal;
            flank.remaining = Actor_WorldDistXZToPoint(wolf, &goal);
            native.affixCooldown = 85;
            Tesseract_CreatureTell(play, wolf);
            Mark(play, CastMuzzle(*peer), { 255, 245, 108, 255 });
            destination = goal;
            return TESS_PACK_TRACK;
        }
    }
    return TESS_PACK_NO_ORDER;
}

TesseractPackOrder RunningTrackOrder(PlayState* play, Actor* wolf, bool ready, Vec3f& destination) {
    auto& track = current.runningTrack;
    auto& native = *reinterpret_cast<EnWf*>(wolf);
    const auto& push = wolf->colChkInfo.displacement;
    if (!ready || !CastOwnerActive(play, wolf) || !FormationCombatLive(play) || play->roomCtx.status ||
        wolf->freezeTimer || (wolf->bgCheckFlags & (BGCHECKFLAG_WATER | BGCHECKFLAG_WALL)) ||
        push.x != 0.0f || push.z != 0.0f || R_UPDATE_RATE <= 0) {
        track = {};
        return TESS_PACK_NO_ORDER;
    }

    const u32 frame = play->gameplayFrames;
    if (!track.leg) {
        const auto& target = GET_PLAYER(play)->actor;
        if (native.affixCooldown || native.action == WOLFOS_ACTION_PACK_MOVE ||
            !OpenfieldRange(wolf->world.pos, target) || !ClearLine(play, wolf->focus.pos, target.focus.pos) ||
            !CreatureCueVisible(play, wolf->focus.pos, 1.0f)) return TESS_PACK_NO_ORDER;

        // Pick a clear side once. The last corner is the exact starting point, independent of later target motion.
        constexpr f32 Side = 45.0f;
        const s16 toward = wolf->yawTowardsPlayer;
        for (s16 side : { s16(toward - 0x4000), s16(toward + 0x4000) }) {
            auto& point = track.corners;
            point[3] = wolf->world.pos;
            point[0] = Along(point[3], side, Side);
            point[1] = Along(point[0], toward, Side);
            point[2] = Along(point[3], toward, Side);
            if (!RunningTrackLane(play, wolf, point[3], point[0]) || !RunningTrackLane(play, wolf, point[0], point[1]) ||
                !RunningTrackLane(play, wolf, point[1], point[2]) || !RunningTrackLane(play, wolf, point[2], point[3])) {
                continue;
            }
            track.leg = 1;
            track.tell = 8;
            native.affixCooldown = 85;
            Tesseract_CreatureTell(play, wolf);
            Audio_PlayActorSound2(wolf, NA_SE_EN_WOLFOS_CRY);
            break;
        }
        if (!track.leg) return TESS_PACK_NO_ORDER;
    } else if (native.action != WOLFOS_ACTION_PACK_MOVE || frame - track.frame != 1 || !native.affixCooldown) {
        track = {};
        return TESS_PACK_NO_ORDER;
    }
    track.frame = frame;
    if (track.tell) {
        if (track.tell-- % 4 == 0) {
            for (auto point : track.corners) {
                point.y += 8.0f;
                Mark(play, point, { 255, 200, 75, 255 });
            }
        }
        return TESS_PACK_HOLD;
    }

    if (Actor_WorldDistXZToPoint(wolf, &track.corners[track.leg - 1]) <= 1.0f) {
        auto spark = wolf->world.pos;
        spark.y += 8.0f;
        Mark(play, spark, { 255, 200, 75, 255 });
        if (++track.leg > ARRAY_COUNT(track.corners)) {
            track = {};
            return TESS_PACK_NO_ORDER;
        }
    }
    destination = track.corners[track.leg - 1];
    if (!RunningTrackLane(play, wolf, wolf->world.pos, destination)) {
        track = {};
        return TESS_PACK_NO_ORDER;
    }
    return TESS_PACK_TRACK;
}

constexpr f32 BounceSpeed = 8.0f;
constexpr f32 BounceRadius = 30.0f; // EnWf_Update's native wall sphere, centered 32 units above the feet.
constexpr s16 BounceReturnTicks = 5;

bool BounceActive(PlayState* play, Actor* wolf) {
    if (!wolf || wolf->id != ACTOR_EN_WF) return false;
    const auto& push = wolf->colChkInfo.displacement;
    return Tesseract_CreatureAffix(wolf) == TESS_CREATURE_WALL_BOUNCE && CastOwnerActive(play, wolf) &&
           FormationCombatLive(play) && PackLeadStanding(wolf) && !play->roomCtx.status && !wolf->freezeTimer &&
           !(wolf->bgCheckFlags & BGCHECKFLAG_WATER) && wolf->floorBgId == BGCHECK_SCENE &&
           push.x == 0.0f && push.y == 0.0f && push.z == 0.0f;
}

f32 BounceDistance(const CollisionPoly& wall, const Vec3f& p) {
    return COLPOLY_GET_NORMAL(wall.normal.x) * p.x + COLPOLY_GET_NORMAL(wall.normal.z) * p.z + wall.dist;
}

bool BounceFace(CollisionPoly* wall, CollisionPoly* poly) {
    // Either triangle of a continuous face is fine. Reject a corner, edge or a different parallel wall.
    return poly && poly->normal.y == 0 && poly->normal.x == wall->normal.x && poly->normal.z == wall->normal.z &&
           poly->dist == wall->dist && poly->type == wall->type;
}

s16 BounceReflection(const CollisionPoly& wall, s16 yaw) {
    const s16 normal = Math_Atan2S(wall.normal.z, wall.normal.x);
    return static_cast<s16>(2 * normal - yaw + 0x8000);
}

bool BounceContactClear(PlayState* play, Vec3f point, CollisionPoly* wall) {
    const s16 normal = Math_Atan2S(wall->normal.z, wall->normal.x);
    for (f32 offset : { -10.0f, 0.0f, 10.0f }) {
        auto center = Along(point, static_cast<s16>(normal + 0x4000), offset);
        auto end = Along(center, normal, -BounceRadius - 2.0f);
        Vec3f hit;
        CollisionPoly* face = nullptr;
        s32 bg;
        if (!BgCheck_EntityLineTest1(&play->colCtx, &center, &end, &hit, &face, true, true, true, false, &bg) ||
            bg != BGCHECK_SCENE || !BounceFace(wall, face)) return false;
    }
    return true;
}

bool BounceRoute(PlayState* play, Actor* wolf, Vec3f from, Vec3f to, CollisionPoly* wall) {
    const f32 length = Math_Vec3f_DistXZ(&from, &to);
    if (!(length > 0.0f) || !WolfosLaneUnoccupied(play, wolf, from, to)) return false;
    const s16 yaw = Math_Vec3f_Yaw(&from, &to);
    const s32 samples = static_cast<s32>(std::ceil(length / 6.0f));
    for (s32 i = 0; i <= samples; ++i) {
        auto center = i == samples ? to : Along(from, yaw, length * i / samples);
        for (f32 side : { -15.0f, 0.0f, 15.0f }) {
            auto p = Along(center, static_cast<s16>(yaw + 0x4000), side);
            if (!RootcallFloor(play, p) || std::fabs(p.y - from.y) > 0.5f) return false;
            f32 surface = p.y;
            WaterBox* water = nullptr;
            if (WaterBox_GetSurface1(play, &play->colCtx, p.x, p.z, &surface, &water) && surface >= p.y) return false;
        }
        center.y += 32.0f;
        CollisionPoly* obstacle = nullptr;
        s32 bg;
        if (BgCheck_SphVsFirstDynaPoly(&play->colCtx, 0, &obstacle, &bg, &center, BounceRadius, wolf, 0)) return false;
        // Allow tangency only to the checked face. The actual collision response is always the engine's.
        const f32 gap = BounceDistance(*wall, center);
        if (gap < BounceRadius - 0.25f || (gap < BounceRadius + 1.0f && !BounceContactClear(play, center, wall))) {
            return false;
        }
        if (gap < BounceRadius + 1.0f) {
            center.x += 2.0f * COLPOLY_GET_NORMAL(wall->normal.x);
            center.z += 2.0f * COLPOLY_GET_NORMAL(wall->normal.z);
        }
        if (BgCheck_SphVsFirstWall(&play->colCtx, &center, BounceRadius)) return false;
    }
    return true;
}

bool OpenfieldChargeFrom(PlayState* play, Vec3f feet, const Actor& target, s16 yaw) {
    Vec3f aim = target.world.pos;
    const s16 error = Math_Vec3f_Yaw(&feet, &aim) - yaw;
    return OpenfieldRange(feet, target) && std::abs(error) <= 0x0800 &&
           OpenfieldCorridor(play, feet, yaw, OpenfieldDashTravel * (R_UPDATE_RATE * 0.5f));
}

TesseractPackOrder OpenfieldOrder(PlayState* play, Actor* actor, bool ready, Vec3f& destination) {
    if (!ready || !OpenfieldActive(play, actor)) {
        current.retreatUntil = 0;
        return TESS_PACK_NO_ORDER;
    }
    const auto* wolf = reinterpret_cast<const EnWf*>(actor);
    Vec3f feet = actor->world.pos;
    const u32 frame = play->gameplayFrames;
    if (current.retreatUntil) {
        const f32 remaining = Math_Vec3f_DistXZ(&feet, &current.retreatGoal);
        const s16 yaw = Math_Vec3f_Yaw(&feet, &current.retreatGoal);
        if (wolf->action == WOLFOS_ACTION_PACK_MOVE && wolf->packOrder == TESS_PACK_RETREAT && remaining > 1.0f &&
            static_cast<s32>(current.retreatUntil - frame) > 0 && OpenfieldCorridor(play, feet, yaw, remaining)) {
            destination = current.retreatGoal;
            return TESS_PACK_RETREAT;
        }
        current.retreatUntil = 0;
        return TESS_PACK_NO_ORDER;
    }

    const Actor& target = GET_PLAYER(play)->actor;
    Vec3f aim = target.world.pos;
    const u32 seekAgain = current.members[0].packOrderUntil;
    const bool canSeek = !seekAgain || static_cast<s32>(seekAgain - frame) <= 0;
    if (wolf->affixCooldown || !canSeek || !OpenfieldRange(feet, target)) return TESS_PACK_NO_ORDER;
    const s16 toward = Math_Vec3f_Yaw(&feet, &aim);
    if (OpenfieldChargeFrom(play, feet, target, toward)) return TESS_PACK_NO_ORDER;

    for (const s16 offset : { 0x4000, -0x4000, 0x6000, -0x6000 }) {
        const s16 escape = static_cast<s16>(toward + offset);
        Vec3f goal = Along(feet, escape, OpenfieldSeekDistance);
        if (!OpenfieldChargeFrom(play, goal, target, Math_Vec3f_Yaw(&goal, &aim)) ||
            !OpenfieldCorridor(play, feet, escape, OpenfieldSeekDistance)) continue;
        current.retreatGoal = destination = goal;
        current.retreatUntil = frame + 20;
        current.members[0].packOrderUntil = frame + 40;
        Tesseract_CreatureTell(play, actor);
        return TESS_PACK_RETREAT;
    }
    return TESS_PACK_NO_ORDER;
}
} // namespace

// The twin is a stationary image. Reject an obscured or occupied site without moving anyone.
extern "C" bool Tesseract_ShadowTwinVisible(PlayState* play, Actor* wolf, const Vec3f* feet) {
    if (!play || !wolf || !feet || wolf->id != ACTOR_EN_WF || play->roomCtx.status ||
        Tesseract_CreatureAffix(wolf) != TESS_CREATURE_SHADOW_TWIN || !CastOwnerActive(play, wolf) ||
        !FormationCombatLive(play) || !PackLeadStanding(wolf) || wolf->freezeTimer) return false;

    auto center = *feet;
    center.y += 32.0f;
    auto source = CastMuzzle(*wolf);
    if (!CreatureCueVisible(play, source, 12.0f) || !CreatureCueVisible(play, center, 20.0f) ||
        !ClearLine(play, play->view.eye, source) || !ClearLine(play, play->view.eye, center) ||
        !ClearLine(play, source, center)) return false;

    // Keep the two silhouettes apart even if the camera turns down the line between them.
    Vec3f real{}, copy{};
    f32 realW, copyW;
    SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &source, &real, &realW);
    SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &center, &copy, &copyW);
    const f32 width = (play->view.viewport.rightX - play->view.viewport.leftX) * 0.5f;
    if (std::fabs(real.x / realW - copy.x / copyW) * width < 36.0f) return false;

    if (BgCheck_SphVsFirstWall(&play->colCtx, &center, 30.0f)) return false;
    CollisionPoly* wall = nullptr;
    s32 bg;
    if (BgCheck_SphVsFirstDynaPoly(&play->colCtx, 0, &wall, &bg, &center, 30.0f, wolf, 0)) return false;
    for (int i = 0; i <= 8; ++i) {
        auto point = i == 8 ? *feet : Along(*feet, static_cast<s16>(i * 0x2000), 26.0f);
        if (!RootcallFloor(play, point) || std::fabs(point.y - feet->y) > 1.0f) return false;
        f32 waterY = point.y;
        WaterBox* water = nullptr;
        if (WaterBox_GetSurface1(play, &play->colCtx, point.x, point.z, &waterY, &water) &&
            waterY >= point.y) return false;
    }
    return WolfosLaneUnoccupied(play, wolf, Along(*feet, wolf->shape.rot.y, -10.0f),
                               Along(*feet, wolf->shape.rot.y, 10.0f));
}

extern "C" bool Tesseract_StartWallBounce(PlayState* play, Actor* wolf, s16* yaw) {
    if (!BounceActive(play, wolf) || (wolf->bgCheckFlags & BGCHECKFLAG_WALL) || R_UPDATE_RATE <= 0 ||
        !CreatureCueVisible(play, wolf->focus.pos, 1.0f) ||
        !ClearLine(play, CastMuzzle(*wolf), CastMuzzle(GET_PLAYER(play)->actor))) return false;

    auto start = CastMuzzle(*wolf);
    const f32 step = BounceSpeed * (R_UPDATE_RATE * 0.5f);
    // Commit to a bank behind the Wolfos once. No retargeting when Link moves.
    for (s32 offset : { 0, -0x1000, 0x1000, -0x2000, 0x2000, -0x3000, 0x3000 }) {
        const s16 heading = static_cast<s16>(wolf->yawTowardsPlayer + 0x8000 + offset);
        auto end = Along(start, heading, 13 * step + 48.0f);
        Vec3f hit;
        CollisionPoly* wall = nullptr;
        s32 bg;
        if (!BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &wall, true, true, true, false, &bg) ||
            !wall || bg != BGCHECK_SCENE || wall->normal.y || SurfaceType_IsWallDamage(&play->colCtx, wall, bg) ||
            SurfaceType_GetSceneExitIndex(&play->colCtx, wall, bg)) continue;
        const f32 nx = COLPOLY_GET_NORMAL(wall->normal.x);
        const f32 nz = COLPOLY_GET_NORMAL(wall->normal.z);
        const f32 closing = -(nx * Math_SinS(heading) + nz * Math_CosS(heading));
        if (closing < 0.65f) continue;
        // Predict a normal-only correction on the first overlapping step. Never move the wolf here.
        const f32 steps = std::ceil((BounceDistance(*wall, start) - BounceRadius) / (closing * step));
        if (steps < 5 || steps > 13) continue;
        auto contact = Along(wolf->world.pos, heading, steps * step);
        const f32 correction = BounceRadius - BounceDistance(*wall, contact);
        contact.x += correction * nx;
        contact.z += correction * nz;
        auto mark = contact;
        mark.y += 32.0f;
        auto goal = Along(contact, BounceReflection(*wall, heading), BounceReturnTicks * step);
        if (!CreatureCueVisible(play, mark, 1.0f) || !BounceContactClear(play, mark, wall) ||
            !BounceRoute(play, wolf, wolf->world.pos, contact, wall) || !BounceRoute(play, wolf, contact, goal, wall)) {
            continue;
        }
        *yaw = heading;
        current.wallBounce = { wall, contact, play->gameplayFrames, step, false, false };
        return true;
    }
    return false;
}

extern "C" bool Tesseract_WallBounceStep(PlayState* play, Actor* wolf) {
    auto& bank = current.wallBounce;
    auto& native = *reinterpret_cast<EnWf*>(wolf);
    if (!BounceActive(play, wolf) || !bank.wall || play->gameplayFrames - bank.frame != 1 ||
        bank.step != BounceSpeed * (R_UPDATE_RATE * 0.5f)) return false;
    bank.frame = play->gameplayFrames;
    if (native.affixTicks > native.affixActiveTicks) return wolf->speedXZ == 0.0f;
    if (wolf->speedXZ != BounceSpeed || wolf->world.rot.y != native.affixYaw) return false;

    auto next = Along(wolf->world.pos, native.affixYaw, bank.step);
    const f32 gap = BounceDistance(*bank.wall, next);
    bank.atFace = !bank.returning && gap <= BounceRadius;
    if (bank.returning) {
        if (gap <= BounceDistance(*bank.wall, wolf->world.pos)) return false;
    } else if (bank.atFace) {
        auto chest = next;
        chest.y += 32.0f;
        CollisionPoly* obstacle = nullptr;
        s32 bg;
        if (BgCheck_SphVsFirstDynaPoly(&play->colCtx, 0, &obstacle, &bg, &chest, BounceRadius, wolf, 0) ||
            !WolfosLaneUnoccupied(play, wolf, wolf->world.pos, next)) return false;
        next.x += (BounceRadius - gap) * COLPOLY_GET_NORMAL(bank.wall->normal.x);
        next.z += (BounceRadius - gap) * COLPOLY_GET_NORMAL(bank.wall->normal.z);
        if (Math_Vec3f_DistXZ(&next, &bank.contact) > 0.25f) return false;
    }
    return BounceRoute(play, wolf, wolf->world.pos, next, bank.wall);
}

extern "C" bool Tesseract_AdvanceWallBounce(PlayState* play, Actor* wolf) {
    auto& bank = current.wallBounce;
    auto& native = *reinterpret_cast<EnWf*>(wolf);
    if (!BounceActive(play, wolf) || !bank.wall || bank.frame != play->gameplayFrames) return false;
    if (native.affixTicks >= native.affixActiveTicks) {
        if (wolf->bgCheckFlags & BGCHECKFLAG_WALL) return false;
        if (native.affixTicks == native.affixActiveTicks) wolf->speedXZ = BounceSpeed;
        if (native.affixTicks % 4 == 0) {
            auto mark = bank.contact;
            mark.y += 12.0f;
            for (f32 fraction : { 0.5f, 1.0f }) {
                Mark(play, Along(mark, BounceReflection(*bank.wall, native.affixYaw),
                                 bank.step * BounceReturnTicks * fraction), { 109, 237, 255, 255 });
            }
            Mark(play, mark, { 255, 162, 48, 255 });
            mark.y += 20.0f;
            mark.x -= 27.0f * COLPOLY_GET_NORMAL(bank.wall->normal.x);
            mark.z -= 27.0f * COLPOLY_GET_NORMAL(bank.wall->normal.z);
            Mark(play, mark, { 255, 162, 48, 255 });
        }
        return true;
    }

    if (wolf->bgCheckFlags & BGCHECKFLAG_WALL) {
        // Only the first real, same-plane static collision can turn this dash.
        if (!bank.atFace || bank.returning || wolf->wallBgId != BGCHECK_SCENE || !BounceFace(bank.wall, wolf->wallPoly) ||
            Math_Vec3f_DistXZ(&wolf->world.pos, &bank.contact) > 0.5f ||
            BounceDistance(*bank.wall, wolf->prevPos) <= BounceRadius ||
            !BounceContactClear(play, CastMuzzle(*wolf), bank.wall)) return false;
        const s16 reflected = BounceReflection(*wolf->wallPoly, native.affixYaw);
        auto goal = Along(wolf->world.pos, reflected, bank.step * BounceReturnTicks);
        if (!BounceRoute(play, wolf, wolf->world.pos, goal, bank.wall)) return false;
        native.affixYaw = reflected;
        native.affixTicks = BounceReturnTicks;
        bank.returning = true;
        Mark(play, CastMuzzle(*wolf), { 109, 237, 255, 255 });
        Audio_PlayActorSound2(wolf, NA_SE_EV_STONE_BOUND);
        return true;
    }
    auto expected = Along(wolf->prevPos, native.affixYaw, bank.step);
    return !bank.atFace && Math_Vec3f_DistXZ(&wolf->world.pos, &expected) < 0.25f && native.affixTicks > 0 &&
           (bank.returning ? BounceDistance(*bank.wall, wolf->world.pos) > BounceDistance(*bank.wall, wolf->prevPos)
                           : BounceDistance(*bank.wall, wolf->world.pos) > BounceRadius);
}

extern "C" bool Tesseract_PathcuttingStep(PlayState* play, Actor* wolf, s16 yaw, bool starting, bool cutting) {
    if (Tesseract_CreatureAffix(wolf) != TESS_CREATURE_PATHCUTTING || !CastOwnerActive(play, wolf) ||
        !FormationCombatLive(play) || !PackLeadStanding(wolf) ||
        (wolf->bgCheckFlags & BGCHECKFLAG_WALL) || wolf->freezeTimer ||
        (!starting && play->gameplayFrames - current.pathcuttingFrame != 1)) return false;

    auto* target = &GET_PLAYER(play)->actor;
    if (std::fabs(wolf->world.pos.y - target->world.pos.y) > OpenfieldMaxHeight ||
        !ClearLine(play, CastMuzzle(*wolf), CastMuzzle(*target))) return false;
    const f32 rate = R_UPDATE_RATE * 0.5f;
    if (rate <= 0.0f) return false;
    if (starting) {
        if (!OpenfieldCorridor(play, wolf->world.pos, yaw, OpenfieldDashTravel * rate)) return false;
    } else {
        // Actor_UpdatePos adds the collision displacement to this update's committed velocity.
        const auto& push = wolf->colChkInfo.displacement;
        auto end = Along(wolf->world.pos, yaw, wolf->speedXZ * rate);
        end.x += push.x;
        end.z += push.z;
        const f32 travel = Math_Vec3f_DistXZ(&wolf->world.pos, &end);
        if (cutting && (!RootcallGrounded(play, target) || Actor_OtherIsTargeted(play, wolf) ||
                        Actor_WorldDistXZToActor(wolf, target) < 40.0f + travel)) return false;
        if (travel > 0.0f &&
            !OpenfieldCorridor(play, wolf->world.pos, Math_Vec3f_Yaw(&wolf->world.pos, &end), travel)) return false;
    }
    current.pathcuttingFrame = play->gameplayFrames;
    return true;
}

extern "C" bool Tesseract_PathcuttingTurn(PlayState* play, Actor* wolf, s16* yaw) {
    if (Tesseract_CreatureAffix(wolf) != TESS_CREATURE_PATHCUTTING || !CastOwnerActive(play, wolf) ||
        current.pathcuttingFrame != play->gameplayFrames) return false;
    auto* target = &GET_PLAYER(play)->actor;
    // The dash has no hitbox. Only an out-of-reach finish missed the ordinary slash opportunity.
    const f32 range = Actor_WorldDistXZToActor(wolf, target);
    if (wolf->xzDistToPlayer < 94.0f || range < 94.0f || range > 220.0f || Actor_OtherIsTargeted(play, wolf) ||
        !RootcallGrounded(play, target) || !PackLeadStanding(wolf) || (wolf->bgCheckFlags & BGCHECKFLAG_WALL) ||
        !ClearLine(play, CastMuzzle(*wolf), CastMuzzle(*target))) return false;

    // Extrapolate one visible, lateral or receding stride. No input reads or mid-run retargeting.
    auto& feet = target->world.pos;
    auto& prev = target->prevPos;
    const f32 stride = Math_Vec3f_DistXZ(&prev, &feet);
    if (stride < 1.5f || stride > 14.0f || Math_Vec3f_DistXZ(&wolf->world.pos, &prev) > range + 0.25f) return false;
    auto previousChest = prev;
    previousChest.y += 32.0f;
    if (!ClearLine(play, CastMuzzle(*wolf), previousChest)) return false;
    const s16 escape = Math_Vec3f_Yaw(&prev, &feet);
    if (target->speedXZ * Math_CosS(static_cast<s16>(target->world.rot.y - escape)) < 0.5f) return false;
    const f32 lead = std::min(48.0f, stride * 8.0f);
    auto goal = Along(feet, escape, lead);
    if (!StableWolfosLane(play, feet, escape, lead) || !SafeFloor(play, goal, true)) return false;
    const s16 turn = Math_Vec3f_Yaw(&wolf->world.pos, &goal);
    if (!OpenfieldCorridor(play, wolf->world.pos, turn, Math_Vec3f_DistXZ(&wolf->world.pos, &goal))) return false;
    goal.y += 32.0f;
    if (!ClearLine(play, CastMuzzle(*wolf), goal)) return false;
    *yaw = turn;
    return true;
}

extern "C" bool Tesseract_OpenfieldChargeReady(PlayState* play, const Actor* wolf, s16 yaw) {
    return OpenfieldActive(play, wolf) && OpenfieldChargeFrom(play, wolf->world.pos, GET_PLAYER(play)->actor, yaw);
}

extern "C" bool Tesseract_OpenfieldStepClear(PlayState* play, const Actor* wolf, s16 yaw, f32 distance) {
    return OpenfieldActive(play, wolf) && OpenfieldCorridor(play, wolf->world.pos, yaw, distance);
}

extern "C" TesseractPackOrder Tesseract_CreaturePackOrder(PlayState* play, Actor* actor, bool ready, bool recovering,
                                                         Vec3f* destination) {
    const auto affix = PackAffix(play);
    Actor* named = current.members[0].actor;
    const auto terrainAffix = Tesseract_CreatureAffix(named);
    if (actor && actor == named && actor->id == ACTOR_EN_WF &&
        (terrainAffix == TESS_CREATURE_SHELTERING || terrainAffix == TESS_CREATURE_LOST_TRAIL ||
         terrainAffix == TESS_CREATURE_LAST_WATCH)) {
        return WolfosSightOrder(play, actor, ready, *destination);
    }
    if (actor && actor == named && actor->id == ACTOR_EN_WF && terrainAffix == TESS_CREATURE_SILENT_HUNT) {
        return SilentHuntOrder(play, actor, ready, *destination);
    }
    if (actor && actor == named && actor->id == ACTOR_EN_WF && terrainAffix == TESS_CREATURE_CROSSFIRE) {
        return CrossfireOrder(play, actor, ready, *destination);
    }
    if (actor && actor == named && actor->id == ACTOR_EN_WF && terrainAffix == TESS_CREATURE_RUNNING_TRACK) {
        return RunningTrackOrder(play, actor, ready, *destination);
    }
    if (actor && actor == named && terrainAffix == TESS_CREATURE_OPENFIELD) {
        return OpenfieldOrder(play, actor, ready, *destination);
    }
    if (terrainAffix == TESS_CREATURE_BEACON) {
        if (!ready || actor == named || !BeaconActive(play, named)) {
            return TESS_PACK_NO_ORDER;
        }
        auto* member = Find(actor);
        if (!member || !LivePackMember(*member) || !member->packOrderUntil ||
            static_cast<s32>(member->packOrderUntil - play->gameplayFrames) <= 0) return TESS_PACK_NO_ORDER;
        if (BeaconApproach(play, named, actor, *destination)) return TESS_PACK_ADVANCE;
        member->packOrderUntil = 0;
        return TESS_PACK_NO_ORDER;
    }
    if (actor && actor == named && actor->id == ACTOR_EN_WF && terrainAffix == TESS_CREATURE_BROKEN_PATTERN &&
        current.room && InRoom(play, *current.room)) {
        auto* player = GET_PLAYER(play);
        return BrokenPatternOrder(play, actor, player ? &player->actor : nullptr, ready, *destination);
    }
    if (actor && actor == named && actor->id == ACTOR_EN_WF &&
        (terrainAffix == TESS_CREATURE_LEDGEWISE || terrainAffix == TESS_CREATURE_WALLGUARD ||
         terrainAffix == TESS_CREATURE_GATEWATCHING || terrainAffix == TESS_CREATURE_CROWDSHY)) {
        if (!ready || !current.room || !InRoom(play, *current.room) || Tesseract_TrialRunning()) {
            return TESS_PACK_NO_ORDER;
        }
        auto* target = GET_PLAYER(play);
        if (!target) return TESS_PACK_NO_ORDER;
        if (terrainAffix == TESS_CREATURE_GATEWATCHING || terrainAffix == TESS_CREATURE_CROWDSHY) {
            if (!FormationCombatLive(play) || actor->freezeTimer) return TESS_PACK_NO_ORDER;
            Vec3f feet = actor->world.pos;
            if (!SafeFloor(play, feet, true)) return TESS_PACK_NO_ORDER;
            return terrainAffix == TESS_CREATURE_GATEWATCHING ? GatewatchingOrder(play, actor, target->actor, *destination)
                                                             : CrowdshyOrder(play, actor, target->actor, *destination);
        }
        return TerrainWolfosOrder(play, actor, target->actor, terrainAffix, *destination);
    }
    if (affix == TESS_CREATURE_ORDINARY) return TESS_PACK_NO_ORDER;
    auto* member = Find(actor);
    auto* lead = LivePackMember(current.members[0]);
    auto* player = GET_PLAYER(play);
    if (!member || !LivePackMember(*member) || !lead || !player || Player_InCsMode(play)) {
        if (member == &current.members[0] && affix == TESS_CREATURE_SIGNALBRIGHT) current.callUntil = 0;
        if (member && affix == TESS_CREATURE_SHIELD_LINE) member->packOrderUntil = 0;
        if (affix == TESS_CREATURE_SPLIT_PACK && (!lead || !player || Player_InCsMode(play))) current.splitMember = 0;
        if (member && affix == TESS_CREATURE_FALSE_RETREAT && current.retreatPhase != RetreatPhase::Ready &&
            (!lead || !player || Player_InCsMode(play))) current.retreatPhase = RetreatPhase::Spent;
        return TESS_PACK_NO_ORDER;
    }
    const u32 frame = play->gameplayFrames;
    // The native Wolfos defense and slash states both select the player.
    auto& target = player->actor;
    if (affix == TESS_CREATURE_RALLYING_CRY) {
        if (actor == lead && ready && play->transitionTrigger == TRANS_TRIGGER_OFF &&
            play->transitionMode == TRANS_MODE_OFF && gSaveContext.health > 0) RallyWoundedPackmate(play, lead);
        return TESS_PACK_NO_ORDER;
    }
    if (affix == TESS_CREATURE_SPLIT_PACK) return SplitPackOrder(play, actor, lead, target, ready, destination);
    if (affix == TESS_CREATURE_PANICKED) {
        return actor == lead ? PanickedOrder(play, lead, target, ready, *destination) : TESS_PACK_NO_ORDER;
    }
    if (affix == TESS_CREATURE_REAR_GUARD || affix == TESS_CREATURE_FALSE_RETREAT) {
        if (!target.update || gSaveContext.health <= 0 || play->transitionTrigger != TRANS_TRIGGER_OFF ||
            play->transitionMode != TRANS_MODE_OFF) {
            if (current.retreatPhase != RetreatPhase::Ready) current.retreatPhase = RetreatPhase::Spent;
            return TESS_PACK_NO_ORDER;
        }
        if (affix == TESS_CREATURE_FALSE_RETREAT) {
            return FalseRetreatOrder(play, *member, lead, target, ready, *destination);
        }
        if (actor == lead) {
            WarnPack(play, lead, target, true);
        } else if (ready && frame < member->packOrderUntil &&
                   RetreatLane(play, actor, target, *destination, 28.0f)) {
            return TESS_PACK_HURRIED_RETREAT;
        }
        return TESS_PACK_NO_ORDER;
    }
    if (affix == TESS_CREATURE_SHIELD_LINE) {
        if (actor == lead || !member->packOrderUntil) return TESS_PACK_NO_ORDER;
        const auto* wolf = reinterpret_cast<const EnWf*>(lead);
        if (frame < member->packOrderUntil && FormationCombatLive(play) && !lead->freezeTimer &&
            PackLeadStanding(lead) && wolf->action == WOLFOS_ACTION_SLASH && wolf->skelAnime.curFrame < 20.0f &&
            FormationPeer(play, lead, actor, ShieldLineRange) && ShieldLineReady(actor)) return TESS_PACK_SHIELD_LINE;
        member->packOrderUntil = 0;
        return TESS_PACK_NO_ORDER;
    }
    if (affix == TESS_CREATURE_DUELIST) {
        return actor == lead ? DuelistOrder(play, actor, player, ready, destination) : TESS_PACK_NO_ORDER;
    }
    if (affix == TESS_CREATURE_STRAGGLEHOUND || affix == TESS_CREATURE_FRONTBREAKER ||
        affix == TESS_CREATURE_WARDSEEKER ||
        affix == TESS_CREATURE_CHASER || affix == TESS_CREATURE_BACKBITER) {
        return actor == lead ? FocusPackOrder(play, actor, player, affix, ready, destination) : TESS_PACK_NO_ORDER;
    }
    if (actor != lead) {
        if (!ready || frame >= member->packOrderUntil) return TESS_PACK_NO_ORDER;
        if (affix == TESS_CREATURE_WATCHFUL) return TESS_PACK_BLOCK;
        if (affix == TESS_CREATURE_VANGUARD && PackLeadStanding(lead)) {
            const auto index = member - current.members;
            const f32 side = (index % 2 ? -1.0f : 1.0f) * (22.0f + 14.0f * ((index - 1) / 2));
            *destination = Along(Along(lead->world.pos, current.chargeYaw, -38.0f),
                                 current.chargeYaw + 0x4000, side);
            return TESS_PACK_ADVANCE;
        }
        if (affix == TESS_CREATURE_SIGNALBRIGHT && PackmatesClose(play, actor, &target, 230.0f) &&
            actor->xzDistToPlayer > 70.0f) {
            *destination = Along(target.world.pos, Actor_WorldYawTowardActor(&target, actor), 62.0f);
            return TESS_PACK_ADVANCE;
        }
        return TESS_PACK_NO_ORDER;
    }

    if (affix == TESS_CREATURE_WATCHFUL) WarnPack(play, lead, target);
    if (affix == TESS_CREATURE_SIGNALBRIGHT && current.signalUntil && frame < current.signalUntil && frame % 6 == 0) {
        auto mark = target.focus.pos;
        mark.y += 12.0f;
        Mark(play, mark, { 255, 110, 236, 255 });
    }
    if (!ready && !recovering) {
        if (affix == TESS_CREATURE_SIGNALBRIGHT) current.callUntil = 0;
        return TESS_PACK_NO_ORDER;
    }
    if (affix == TESS_CREATURE_TRUCEBOUND && current.retreatUntil && frame < current.retreatUntil) {
        const s16 backward = actor->yawTowardsPlayer + 0x8000;
        *destination = Along(actor->world.pos, backward, 32.0f);
        return actor->xzDistToPlayer < 125.0f ? TESS_PACK_RETREAT : TESS_PACK_HOLD;
    }
    if (affix != TESS_CREATURE_MINDER && affix != TESS_CREATURE_FLOCKING && affix != TESS_CREATURE_SENTINEL &&
        affix != TESS_CREATURE_SIGNALBRIGHT) return TESS_PACK_NO_ORDER;

    Actor* nearest = nullptr;
    Actor* backLine = nullptr;
    f32 nearestDistance = affix == TESS_CREATURE_FLOCKING ? 230.0f : 145.0f;
    f32 backLineDistance = 108.0f;
    for (u8 i = 1; i < current.count; ++i) {
        const auto& ally = current.members[i];
        auto* other = LivePackMember(ally);
        if (!other || !PackmatesClose(play, lead, other, nearestDistance)) continue;
        if (affix != TESS_CREATURE_MINDER || 2 * other->colChkInfo.health <= ally.maxHealth) {
            const f32 distance = Actor_WorldDistXZToActor(lead, other);
            if (affix != TESS_CREATURE_SENTINEL) nearestDistance = distance;
            nearest = other;
        }
        if (affix == TESS_CREATURE_SENTINEL && current.sentinelGuarding &&
            Math_CosS(Actor_WorldYawTowardActor(lead, other) - current.sentinelFacing) < -0.25f &&
            PackmatesClose(play, other, &target, backLineDistance)) {
            const f32 distance = Actor_WorldDistXZToActor(other, &target);
            if (distance + 0.25f < Math_Vec3f_DistXZ(&other->world.pos, &target.prevPos)) {
                backLineDistance = distance;
                backLine = other;
            }
        }
    }
    if (!nearest) {
        if (affix == TESS_CREATURE_SENTINEL) {
            current.sentinelGuarding = false;
            current.interceptUntil = 0;
        }
        if (affix == TESS_CREATURE_SIGNALBRIGHT) current.callUntil = 0;
        return TESS_PACK_NO_ORDER;
    }

    switch (affix) {
        case TESS_CREATURE_MINDER:
            if (!recovering || !PackmatesClose(play, nearest, &target, 195.0f)) break;
            *destination = Along(nearest->world.pos, Actor_WorldYawTowardActor(nearest, &target), 37.0f);
            return TESS_PACK_COVER;
        case TESS_CREATURE_FLOCKING:
            if (nearestDistance < 98.0f || actor->xzDistToPlayer > 105.0f ||
                !PackmatesClose(play, lead, &target, 110.0f)) break;
            *destination = nearest->world.pos;
            return TESS_PACK_ADVANCE;
        case TESS_CREATURE_SENTINEL:
            if (actor->xzDistToPlayer > 220.0f) {
                current.sentinelGuarding = false;
                current.interceptUntil = 0;
                break;
            }
            if (!current.sentinelGuarding) {
                current.sentinelGuarding = true;
                current.sentinelFacing = actor->yawTowardsPlayer;
            }
            if (backLine) current.interceptUntil = frame + 14;
            if ((frame < current.interceptUntil || actor->xzDistToPlayer < 54.0f) &&
                PackmatesClose(play, actor, &target, 160.0f)) {
                *destination = target.world.pos;
                return TESS_PACK_INTERCEPT;
            }
            return TESS_PACK_HOLD;
        case TESS_CREATURE_SIGNALBRIGHT:
            if (current.signalUntil) break;
            if (!PackmatesClose(play, lead, &target, 200.0f)) {
                current.callUntil = 0;
                break;
            }
            if (!current.callUntil) {
                current.callUntil = frame + 12;
                Audio_PlayActorSound2(lead, NA_SE_EN_WOLFOS_CRY);
            }
            if (frame < current.callUntil) {
                if ((current.callUntil - frame) % 4 == 0) Mark(play, lead->focus.pos, { 255, 110, 236, 255 });
                return TESS_PACK_HOLD;
            }
            current.signalUntil = frame + 48;
            GiveNearbyPackOrder(play, lead, 48, { 255, 110, 236, 255 });
            Mark(play, target.focus.pos, { 255, 110, 236, 255 });
            break;
        default:
            break;
    }
    return TESS_PACK_NO_ORDER;
}

extern "C" bool Tesseract_CreatureFlightLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance) {
    return current.room && InRoom(play, *current.room) && ClearLine(play, *origin, Along(*origin, yaw, distance));
}

extern "C" bool Tesseract_CreatureLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance) {
    if (!current.room || !InRoom(play, *current.room)) return false;
    Vec3f start = *origin;
    start.y += 20;
    auto end = Along(start, yaw, distance);
    if (!ClearLine(play, start, end)) return false;
    for (float step = 0; step < distance; step += 15.0f) {
        auto point = Along(*origin, yaw, step);
        if (!SafeFloor(play, point)) return false;
    }
    end.y -= 20;
    return SafeFloor(play, end);
}

extern "C" bool Tesseract_HauntboundLane(PlayState* play, const Actor* actor, s16 yaw, f32 distance) {
    if (!Tesseract_FieldActive(play) || Tesseract_TrialRunning() || !current.room || !InRoom(play, *current.room) ||
        actor->room != current.room->room || actor->freezeTimer || (actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) ||
        (actor->bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_WALL)) != BGCHECKFLAG_GROUND) return false;

    constexpr f32 HalfWidth = 20.0f;
    const s32 samples = std::max(1, static_cast<s32>(std::ceil(distance / 8.0f)));
    for (f32 offset : { -HalfWidth, 0.0f, HalfWidth }) {
        const Vec3f feet = Along(actor->world.pos, static_cast<s16>(yaw + 0x4000), offset);
        Vec3f chest = feet;
        chest.y += 20.0f;
        if (!ClearLine(play, chest, Along(chest, yaw, distance))) return false;
        for (s32 i = 0; i <= samples; ++i) {
            auto floor = Along(feet, yaw, distance * i / samples);
            if (!SafeFloor(play, floor, true)) return false;
        }
    }
    return true;
}

extern "C" bool Tesseract_LowArchLane(PlayState* play, Actor* actor, f32 speed, s16* yaw) {
    auto* player = GET_PLAYER(play);
    auto& target = player->actor;
    const f32 step = speed * (R_UPDATE_RATE * 0.5f);
    const f32 distance = Math_Vec3f_DistXZ(&actor->world.pos, &target.world.pos);
    const auto& push = actor->colChkInfo.displacement;
    if (step <= 0.0f || distance < 36.0f + step || distance > 220.0f ||
        std::fabs(actor->world.pos.y - target.world.pos.y) > 38.0f || play->roomCtx.status ||
        Player_InCsMode(play) || (player->stateFlags1 & PLAYER_STATE1_DEAD) ||
        push.x != 0.0f || push.z != 0.0f) return false;

    const s16 heading = Actor_WorldYawTowardActor(actor, &target);
    if (!Tesseract_HauntboundLane(play, actor, heading, step) || !WolfosSight(play, *actor, target)) return false;
    *yaw = heading;
    return true;
}

extern "C" bool Tesseract_CreatureSwingClear(PlayState* play, const Actor* actor, const Sphere16* sphere) {
    if (!current.room || actor->room != current.room->room || !InRoom(play, *current.room) ||
        !(actor->bgCheckFlags & BGCHECKFLAG_GROUND)) return false;
    Vec3f center{ static_cast<float>(sphere->center.x), static_cast<float>(sphere->center.y),
                        static_cast<float>(sphere->center.z) };
    Vec3f origin = actor->world.pos;
    if (!SafeFloor(play, origin)) return false;
    origin.y += 22.0f;
    const s16 yaw = Math_Vec3f_Yaw(&origin, &center);
    for (const Vec3f edge : { Along(center, yaw, sphere->radius), Along(center, yaw - 0x4000, sphere->radius),
                            Along(center, yaw + 0x4000, sphere->radius) }) {
        if (!ClearLine(play, origin, edge)) return false;
        for (float fraction = 0.25f; fraction <= 1.0f; fraction += 0.25f) {
            Vec3f floor{ origin.x + (edge.x - origin.x) * fraction, actor->world.pos.y,
                         origin.z + (edge.z - origin.z) * fraction };
            if (!SafeFloor(play, floor)) return false;
        }
    }
    return true;
}

static EnWf* HollowStepOwner(PlayState* play) {
    const auto& member = current.members[0];
    if (!current.affix || current.affix->id != TESS_CREATURE_HOLLOW_STEP || !current.room ||
        !InRoom(play, *current.room)) return nullptr;
    auto* actor = LivePackMember(member);
    if (!actor || actor->id != ACTOR_EN_WF || Tesseract_CreatureAffix(actor) != TESS_CREATURE_HOLLOW_STEP) {
        return nullptr;
    }
    return reinterpret_cast<EnWf*>(actor);
}

static void HollowStepTravel(EnWf* wolf, PlayState* play, const Vec3f& start, const Vec3f& end,
                             const Vec3f* backgroundStop, const Vec3s* actorStop) {
    const Vec3f travel{ end.x - start.x, end.y - start.y, end.z - start.z };
    const f32 lengthSq = SQ(travel.x) + SQ(travel.y) + SQ(travel.z);
    if (lengthSq < 0.01f) return;
    const auto along = [&](const auto& point) {
        return ((point.x - start.x) * travel.x + (point.y - start.y) * travel.y +
                (point.z - start.z) * travel.z) / lengthSq;
    };
    f32 stop = 1.0f;
    if (backgroundStop) stop = std::min(stop, along(*backgroundStop));
    if (actorStop) stop = std::min(stop, along(*actorStop));
    if (stop <= 0.0f) return;
    const Vec3f limit{ start.x + travel.x * stop, start.y + travel.y * stop, start.z + travel.z * stop };
    EnWf_HollowStepCrossed(wolf, play, &start, &limit);
}

extern "C" void Tesseract_HollowStepHookWall(PlayState* play, const Vec3f* start, const Vec3f* end,
                                            const Vec3f* hit) {
    if (auto* wolf = HollowStepOwner(play)) HollowStepTravel(wolf, play, *start, *end, hit, nullptr);
}

extern "C" void Tesseract_HollowStepProjectile(PlayState* play, const ColliderQuad* quad) {
    auto* wolf = HollowStepOwner(play);
    if (!wolf) return;

    const auto& attack = quad->base;
    const auto& info = quad->info;
    const auto* source = attack.actor;
    if (!source || !source->update || !(attack.atFlags & AT_TYPE_PLAYER) ||
        !(info.toucherFlags & TOUCH_NEAREST) ||
        (source->room >= 0 && source->room != play->roomCtx.curRoom.num)) return;

    const Vec3f* backgroundStop = nullptr;
    bool stopsOnActor = false;
    bool stopsOnPassThroughElement = false;
    bool canCarryActor = false;
    switch (source->id) {
        case ACTOR_EN_ARROW: {
            const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
            if (quad != &arrow.collider || source->parent || arrow.isCsNut || arrow.hitActor ||
                source->params > ARROW_SEED) return;
            if (arrow.touchedPoly) backgroundStop = &source->world.pos;
            stopsOnActor = source->params != ARROW_NORMAL_LIT;
            stopsOnPassThroughElement = source->params == ARROW_SEED;
            canCarryActor = source->params < ARROW_SEED;
            break;
        }
        case ACTOR_EN_BOOM: {
            const auto& boom = *reinterpret_cast<const EnBoom*>(source);
            if (quad != &boom.collider) return;
            if (boom.hollowStepHitBackground) backgroundStop = &boom.hollowStepBackgroundHit;
            // The returning boomerang can still hit actors, but no longer reverses at those contacts.
            stopsOnActor = boom.returnTimer > 1 && !GET_PLAYER(play)->boomerangQuickRecall;
            stopsOnPassThroughElement = true;
            break;
        }
        case ACTOR_ARMS_HOOK: {
            const auto& hook = *reinterpret_cast<const ArmsHook*>(source);
            if (quad != &hook.collider || !hook.timer) return;
            stopsOnActor = true;
            break;
        }
        default:
            return;
    }

    const Vec3s* actorStop = nullptr;
    if (stopsOnActor && (attack.atFlags & AT_HIT)) {
        const auto* hit = info.atHitInfo;
        if (!hit || !info.atHit || !(info.toucherFlags & TOUCH_HIT) || info.atHit->actor != attack.at ||
            info.atHit->ac != source || hit->acHit != &attack || hit->acHitInfo != &info ||
            !(hit->bumperFlags & BUMP_HIT)) return;
        const auto* target = attack.at;
        const bool carries = canCarryActor && !(attack.atFlags & AT_BOUNCED) && target && target->update &&
                             (target->flags & ACTOR_FLAG_CAN_ATTACH_TO_ARROW);
        // A zero-damage result can still stop a projectile. Native flight uses the receiver element, not HP.
        if (!carries && (stopsOnPassThroughElement || hit->elemType != ELEMTYPE_UNK4)) {
            actorStop = &hit->bumper.hitPos;
        }
    }

    // Actual registered quad vertices are new base/tip, then old base/tip.
    const auto midpoint = [](const Vec3f& a, const Vec3f& b) {
        return Vec3f{ (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f };
    };
    const auto* vertices = quad->dim.quad;
    HollowStepTravel(wolf, play, midpoint(vertices[2], vertices[3]), midpoint(vertices[0], vertices[1]),
                     backgroundStop, actorStop);
}

extern "C" void Tesseract_CreatureProjectileImpact(PlayState* play, const Vec3f* impact, const Actor* target) {
    Actor* lead = current.members[0].actor;
    Vec3f point = *impact;
    if (Tesseract_CreatureAffix(lead) != TESS_CREATURE_SKITTERING || !InRoom(play, *current.room) || lead == target ||
        std::fabs(point.y - lead->world.pos.y) > 55 || Math_Vec3f_DistXZ(&point, &lead->world.pos) > 100) return;
    current.projectileImpact = point;
    current.projectileFrame = play->gameplayFrames;
    current.projectilePending = true;
}

extern "C" bool Tesseract_CreatureSkitter(PlayState* play, const Actor* actor, s16* yaw) {
    if (!current.projectilePending) return false;
    current.projectilePending = false;
    if (play->gameplayFrames - current.projectileFrame > 5) return false;
    Vec3f position = actor->world.pos;
    const s16 fromImpact = Math_Vec3f_Yaw(&current.projectileImpact, &position);
    const s16 left = actor->yawTowardsPlayer - 0x4000;
    const s16 right = actor->yawTowardsPlayer + 0x4000;
    const s16 first = Math_CosS(left - fromImpact) > 0 ? left : right;
    for (const s16 side : { first, static_cast<s16>(first + 0x8000) }) {
        if (Tesseract_CreatureLane(play, &actor->world.pos, side, 48)) {
            *yaw = side;
            return true;
        }
    }
    return false;
}

extern "C" void Tesseract_BrokenPatternSlash(PlayState* play, Actor* actor, const Actor* target) {
    const auto* player = GET_PLAYER(play);
    if (!target || !player || target != &player->actor || !FormationCombatLive(play) ||
        Tesseract_CreatureAffix(actor) != TESS_CREATURE_BROKEN_PATTERN || !CastOwnerActive(play, actor)) return;
    auto& pattern = current.brokenPattern;
    if (pattern.target != target) {
        pattern = {};
        pattern.target = target;
    }
    pattern.attacks = std::min(2, pattern.attacks + 1);
}

extern "C" bool Tesseract_SpentShellOpening(PlayState* play, const Actor* actor) {
    return current.spentShellOpeningTicks && Tesseract_CreatureAffix(actor) == TESS_CREATURE_SPENT_SHELL &&
           CastOwnerActive(play, actor);
}

extern "C" void Tesseract_SpentShellReceiverRegistered(PlayState* play, const Actor* actor) {
    if (Tesseract_SpentShellOpening(play, actor)) --current.spentShellOpeningTicks;
}

extern "C" s16 Tesseract_BeginSnareline(PlayState* play, Actor* actor, s16 yaw) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_SNARELINE ||
        !Tesseract_CreatureCastReady(play, actor, yaw)) return 0;
    auto& line = current.snareline;
    line = Encounter::Snareline();
    line.owner = actor;
    line.origin = CastMuzzle(*actor);
    line.center = GET_PLAYER(play)->actor.world.pos;
    line.center.y += 24.0f;
    line.yaw = yaw;
    line.frame = play->gameplayFrames;
    // The first action runs immediately. Left 39..30 throw, 29..8 hold, 7..2 close, 1 snap.
    return 39;
}

extern "C" bool Tesseract_AdvanceSnareline(PlayState* play, Actor* actor) {
    auto& line = current.snareline;
    if (line.owner != actor || !actor) return false;
    const auto left = reinterpret_cast<EnWf*>(actor)->affixTicks;
    if (!SnarelineLive(play, actor) || left <= 0 || line.snapped ||
        (left != 39 && play->gameplayFrames - line.frame != 1u)) {
        // Keep the native collider bytes intact for a receiver still consuming this pass.
        line.owner = nullptr;
        return false;
    }
    line.checkedView = line.drawn = false;
    line.frame = play->gameplayFrames;
    if (left > 1) return true;
    if (play->colChkCtx.colATCount + 5 > COLLISION_CHECK_AT_MAX ||
        !SnarelineClear(play, *actor, line.center, line.yaw)) {
        line.owner = nullptr;
        return false;
    }
    for (int i = 0; i < 5; ++i) {
        auto& shot = line.segments[i].shot;
        const auto point = SnarelinePoint(line.center, line.yaw, i - 2);
        if (!StartHazard(play, actor, shot, point, line.yaw, 1)) {
            line.owner = nullptr;
            return false;
        }
        shot.collider.dim.yShift = -8;
        Strike(play, shot, 8, 16, 2, true);
        if (!shot.registered) {
            line.owner = nullptr;
            return false;
        }
    }
    line.snapped = true;
    return true;
}

static bool SnarelineVisible(PlayState* play, const Vec3f& center, s16 yaw, f32 knot) {
    if (!CreatureCueVisible(play, center, 1.0f) || !ClearLine(play, play->view.eye, center)) return false;
    // Match the renderer's Y rotation for the two crossed ribbons and both end posts.
    const f32 angle = yaw * (static_cast<f32>(M_PI) / 32768.0f);
    const f32 c = std::cos(angle);
    const f32 s = std::sin(angle);
    const auto& b = play->billboardMtxF;
    for (f32 side : { -1.0f, 1.0f }) {
        const Vec3f tip{ center.x + c * side * 36.0f, center.y, center.z - s * side * 36.0f };
        const Vec3f diamond{ center.x + Math_CosS(yaw) * side * knot, center.y,
                             center.z - Math_SinS(yaw) * side * knot };
        if (!ClearLine(play, play->view.eye, tip) || !ClearLine(play, play->view.eye, diamond)) return false;
        for (f32 edge : { -1.0f, 1.0f }) {
            const f32 x = edge * 6.0f;
            const f32 y = edge * 8.0f;
            const f32 z = edge * 2.0f;
            if (!CreatureCueVisible(play, { tip.x, tip.y + y, tip.z }, 1.0f) ||
                !CreatureCueVisible(play, { tip.x + s * z, tip.y, tip.z + c * z }, 1.0f) ||
                !CreatureCueVisible(play, { diamond.x + b.xx * x, diamond.y + b.yx * x, diamond.z + b.zx * x }, 1.0f) ||
                !CreatureCueVisible(play, { diamond.x + b.xy * y, diamond.y + b.yy * y, diamond.z + b.zy * y }, 1.0f)) {
                return false;
            }
        }
    }
    return true;
}

extern "C" bool Tesseract_SnarelineMarker(PlayState* play, Actor* actor, Vec3f* center, f32* span, f32* knot) {
    auto& line = current.snareline;
    if (line.owner != actor || !actor || line.frame != play->gameplayFrames) return false;
    const auto left = reinterpret_cast<EnWf*>(actor)->affixTicks;
    const f32 t = left >= 30 ? (40 - left) * 0.1f : 1.0f;
    *center = { line.origin.x + (line.center.x - line.origin.x) * t,
                line.origin.y + (line.center.y - line.origin.y) * t,
                line.origin.z + (line.center.z - line.origin.z) * t };
    *span = t;
    *knot = left >= 8 ? 28.0f : (left - 1) * 4.0f;
    // Drawing gates contact only. Do not let camera movement interrupt the cast or alter its timing.
    if (!line.checkedView && left <= 29 && !play->pauseCtx.state && !play->pauseCtx.debugState) {
        line.checkedView = true;
        line.drawn = SnarelineVisible(play, line.center, line.yaw, *knot);
        // Require the full 22-tick hold and all six inward steps before the visible snap.
        if (line.drawn && left > 1) ++line.warnings;
    }
    return true;
}

extern "C" void Tesseract_BorrowedMomentShot(PlayState* play, const Actor* shot) {
    if (!play || !GET_PLAYER(play)) return;
    auto* player = GET_PLAYER(play);
    auto* target = player->focusActor;
    if (Tesseract_CreatureAffix(target) != TESS_CREATURE_BORROWED_MOMENT || !Player_CheckHostileLockOn(player) ||
        !Tesseract_CreatureCastWindingUp(target) || !FormationCombatLive(play)) return;
    // The Lead just detached this projectile. A nock, a dry click and a companion shot do not qualify.
    if (!shot || shot != player->heldActor || shot->parent || !shot->update) return;
    if (shot->id == ACTOR_ARMS_HOOK ||
        (shot->id == ACTOR_EN_ARROW && ((shot->params >= ARROW_NORMAL && shot->params <= ARROW_LIGHT) ||
                                        shot->params == ARROW_SEED))) {
        current.borrowedMoment = BorrowedMoment::Challenged;
    }
}

extern "C" bool Tesseract_SpendBorrowedMoment(const Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_BORROWED_MOMENT) return false;
    // Called only as a new brace starts. A canceled cast cannot carry an attempt into this one.
    const bool ready = current.borrowedMoment == BorrowedMoment::Ready;
    current.borrowedMoment = BorrowedMoment::Idle;
    return ready;
}

extern "C" void Tesseract_WindingThreadBegin(PlayState* play, const Actor* actor) {
    current.windingThread.followup = WindingThreadActive(play, actor);
    if (!current.windingThread.followup) current.windingThread = {};
}

static bool CreatureCastGroundReady(PlayState* play, Actor* actor) {
    if (!CastOwnerActive(play, actor) || actor->freezeTimer ||
        !(actor->bgCheckFlags & BGCHECKFLAG_GROUND)) return false;
    auto ground = actor->world.pos;
    if (!actor->floorPoly || actor->floorPoly->normal.y < 0x4000 || !SafeFloor(play, ground)) return false;
    const auto property = func_80041EA4(&play->colCtx, actor->floorPoly, actor->floorBgId);
    return property != FLOOR_PROPERTY_5 && property != FLOOR_PROPERTY_12;
}

namespace {
constexpr f32 ShallowDepth = 5.0f;
constexpr u32 ShallowLifetime = 150;
constexpr u32 ShallowRecoveryTicks = 55;
constexpr f32 ShallowHopDistance = 55.0f;
constexpr f32 ShallowHopSpeed = 7.0f;

// A residual, room-local Water field on verified dry support.
bool ShoreLive(PlayState* play) {
    if (!play || !current.affix || play->roomCtx.status) return false;
    const auto id = current.affix->id;
    return (id == TESS_CREATURE_SHALLOWSKIPPING || id == TESS_CREATURE_SAFE_SHORE) &&
           CastOwnerActive(play, current.members[0].actor) && FormationCombatLive(play);
}

bool ShoreFloor(PlayState* play, const Vec3f& point) {
    auto foot = point;
    if (!SafeFloor(play, foot, true) || std::fabs(foot.y - point.y) > 1.0f) return false;
    WaterBox* water = nullptr;
    f32 surface = foot.y;
    return !WaterBox_GetSurface1(play, &play->colCtx, foot.x, foot.z, &surface, &water) || surface < foot.y;
}

bool ShorePuddleLive(PlayState* play) {
    return ShoreLive(play) && current.shallows.wet &&
           play->gameplayFrames - current.shallows.opened < ShallowLifetime;
}

bool ShoreGrounded(PlayState* play, const Actor* actor) {
    return actor && (actor->bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_WATER)) == BGCHECKFLAG_GROUND &&
           ShoreFloor(play, actor->world.pos);
}

f32 ShoreDepth(PlayState* play, const Actor* actor) {
    if (!ShorePuddleLive(play) || !ShoreGrounded(play, actor)) return 0.0f;
    const auto& center = current.shallows.center;
    const f32 dx = actor->world.pos.x - center.x;
    const f32 dz = actor->world.pos.z - center.z;
    const f32 depth = center.y + ShallowDepth - actor->world.pos.y;
    return dx * dx + dz * dz < SQ(current.shallows.radius * 0.98f) && depth > 0.0f && depth <= ShallowDepth + 1.0f
               ? depth : 0.0f;
}

bool ShorePuddleSupport(PlayState* play, const Vec3f& center, f32 radius) {
    if (!ShoreFloor(play, center)) return false;
    auto middle = center;
    middle.y += ShallowDepth;
    for (s32 i = 0; i < 16; ++i) {
        for (f32 reach : { radius * 0.5f, radius }) {
            auto sample = Along(center, static_cast<s16>(i * 0x1000), reach);
            if (!ShoreFloor(play, sample)) return false;
            sample.y += ShallowDepth;
            if (!ClearLine(play, middle, sample)) return false;
        }
    }
    return true;
}

bool ShoreBodyLane(PlayState* play, Actor* actor, Vec3f start, Vec3f goal) {
    const f32 distance = Math_Vec3f_DistXZ(&start, &goal);
    if (distance <= 0.01f || distance > 63.0f || !WolfosLaneUnoccupied(play, actor, start, goal, true)) return false;
    const s16 yaw = Math_Vec3f_Yaw(&start, &goal);
    const s32 count = static_cast<s32>(std::ceil(distance / 5.0f));
    for (s32 i = 0; i <= count; ++i) {
        auto middle = i == count ? goal : Along(start, yaw, distance * static_cast<f32>(i) / static_cast<f32>(count));
        for (const f32 side : { -30.0f, 0.0f, 30.0f }) {
            if (!ShoreFloor(play, Along(middle, static_cast<s16>(yaw + 0x4000), side))) return false;
        }
        for (f32 height : { 31.0f, 55.0f, 79.0f }) {
            auto check = middle;
            check.y += height;
            if (BgCheck_SphVsFirstPoly(&play->colCtx, &check, 29.0f)) return false;
        }
    }
    return true;
}

bool ShoreCueDrawn(PlayState* play) {
    const auto& puddle = current.shallows;
    return puddle.drew && play->gameplayFrames - puddle.drawFrame <= 1u;
}

} // namespace

namespace {
struct CreatureGlow {
    Color_RGBA8 color;
    u8 priority;
};

constexpr CreatureGlow CreatureGlowFor(TesseractCreatureAffix affix) {
    // Elemental effects take precedence, then shape and magic, defense and pack
    // behavior, then general combat and movement. These are presentation priorities.
    switch (affix) {
        case TESS_CREATURE_ORDINARY:
            return {};
        case TESS_CREATURE_CINDERING:
        case TESS_CREATURE_EMBERCLAD:
        case TESS_CREATURE_LAST_CINDER:
        case TESS_CREATURE_TEMPERED_ASH:
        case TESS_CREATURE_BURNING_OATH:
            return { { 255, 100, 49, 255 }, 4 };
        case TESS_CREATURE_FROSTBITTEN:
        case TESS_CREATURE_RIMECLAD:
        case TESS_CREATURE_COLD_WAKE:
        case TESS_CREATURE_BITTER_WIND:
        case TESS_CREATURE_ICE_LENS:
        case TESS_CREATURE_COLD_SHOULDER:
            return { { 157, 202, 255, 255 }, 4 };
        case TESS_CREATURE_VENOMOUS:
        case TESS_CREATURE_SECOND_VENOM:
        case TESS_CREATURE_PATIENT_STINGER:
        case TESS_CREATURE_WOUND_COLLECTOR:
            return { { 150, 236, 91, 255 }, 4 };
        case TESS_CREATURE_DRENCHED:
        case TESS_CREATURE_STEAMING:
        case TESS_CREATURE_SALTBOUND:
        case TESS_CREATURE_FLOOD_MARK:
        case TESS_CREATURE_RETURNING_TIDES:
        case TESS_CREATURE_SHALLOWSKIPPING:
        case TESS_CREATURE_SAFE_SHORE:
            return { { 75, 167, 255, 255 }, 4 };
        case TESS_CREATURE_LUMINOUS:
        case TESS_CREATURE_RETURNING_SPARKS:
        case TESS_CREATURE_SPARKTHROWING:
        case TESS_CREATURE_HOARDED_SPARK:
        case TESS_CREATURE_CROSSFIRE:
            return { { 255, 238, 126, 255 }, 4 };
        case TESS_CREATURE_TOWERING:
        case TESS_CREATURE_HULKING:
        case TESS_CREATURE_REARING:
            return { { 255, 166, 67, 255 }, 3 };
        case TESS_CREATURE_DIMINUTIVE:
        case TESS_CREATURE_ROOTCALLING:
        case TESS_CREATURE_WOVEN_CAGE:
            return { { 83, 231, 171, 255 }, 3 };
        case TESS_CREATURE_PENUMBRA:
        case TESS_CREATURE_STOLEN_LIGHT:
        case TESS_CREATURE_POWER_DRAIN:
        case TESS_CREATURE_HAUNTBOUND:
        case TESS_CREATURE_HOLLOW_CALL:
        case TESS_CREATURE_VEILED:
        case TESS_CREATURE_FADING_FOOTPRINTS:
        case TESS_CREATURE_FOGCALLER:
        case TESS_CREATURE_SHADOW_TWIN:
        case TESS_CREATURE_STOLEN_BREATH:
            return { { 184, 125, 255, 255 }, 3 };
        case TESS_CREATURE_FLEET:
        case TESS_CREATURE_LIGHTFOOT:
        case TESS_CREATURE_RESTLESS:
        case TESS_CREATURE_QUICK_RESET:
            return { { 82, 228, 247, 255 }, 1 };
        default:
            if (affix >= TESS_CREATURE_IRONHIDE && affix <= TESS_CREATURE_EXPOSED) {
                return { { 155, 187, 229, 255 }, 2 };
            }
            if (affix >= TESS_CREATURE_DOMINANT && affix <= TESS_CREATURE_TRUCEBOUND) {
                return { { 245, 128, 182, 255 }, 2 };
            }
            return { { 239, 196, 120, 255 }, 1 };
    }
}

CreatureGlow StrongestCreatureGlow(std::initializer_list<TesseractCreatureAffix> affixes) {
    auto strongest = TESS_CREATURE_ORDINARY;
    CreatureGlow glow{};
    for (const auto affix : affixes) {
        const auto candidate = CreatureGlowFor(affix);
        // The stable affix ID breaks ties independently of selection order.
        if (candidate.priority > glow.priority || (candidate.priority == glow.priority && affix < strongest)) {
            strongest = affix;
            glow = candidate;
        }
    }
    return glow;
}
}

// The display-list macros redeclare the engine interpolation functions in their enclosing namespace.
extern "C" void Tesseract_DrawNamedCreatureGlow(PlayState* play, const Actor* actor, u8 visibility) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (!visibility || affix == TESS_CREATURE_ORDINARY || !InRoom(play, *current.room)) return;

    const auto glow = StrongestCreatureGlow({ affix });
    const f32 size = affix == TESS_CREATURE_TOWERING ? ToweringLeadScale : Tesseract_CreaturePoseScale(actor);
    const bool wolf = actor->id == ACTOR_EN_WF;
    const bool keese = actor->id == ACTOR_EN_FIREFLY;
    Vec3f center = actor->world.pos;
    center.y += actor->shape.yOffset * actor->scale.y + (wolf ? 30.0f : keese ? 9.0f : 5.0f) * size;
    const f32 width = (wolf ? 54.0f : keese ? 34.0f : 41.0f) * size;
    const f32 height = (wolf ? 50.0f : keese ? 25.0f : 30.0f) * size;

    // Put the soft glow behind the body so the depth test preserves the silhouette
    // and occludes the effect at walls. The model and its native tells draw normally.
    const Vec3f away = { center.x - play->view.eye.x, center.y - play->view.eye.y, center.z - play->view.eye.z };
    const f32 distance = std::sqrt(SQ(away.x) + SQ(away.y) + SQ(away.z));
    if (distance < 12.0f) return;
    const f32 setback = (wolf ? 23.0f : keese ? 14.0f : 21.0f) * size / distance;
    center.x += away.x * setback;
    center.y += away.y * setback;
    center.z += away.z * setback;

    auto* gfx = play->state.gfxCtx;
    constexpr s32 Sides = 8;
    auto* vertices = static_cast<Vtx*>(Graph_Alloc(gfx, (1 + Sides) * sizeof(Vtx)));
    if (!vertices) return;
    for (s32 i = 0; i <= Sides; ++i) {
        auto& vertex = vertices[i].v;
        vertices[i] = {};
        if (i != 0) {
            const s16 angle = static_cast<s16>((i - 1) * 0x2000);
            vertex.ob[0] = static_cast<s16>(std::lround(width * Math_CosS(angle)));
            vertex.ob[1] = static_cast<s16>(std::lround(height * Math_SinS(angle)));
        }
        vertex.cn[0] = glow.color.r;
        vertex.cn[1] = glow.color.g;
        vertex.cn[2] = glow.color.b;
        vertex.cn[3] = i == 0 ? static_cast<u8>((118 + glow.priority * 12) * visibility / 255) : 0;
    }

    OPEN_DISPS(gfx);
    FrameInterpolation_RecordOpenChild(&actor->focus.pos, 0);
    Matrix_Push();
    Matrix_Translate(center.x, center.y, center.z, MTXMODE_NEW);
    Matrix_ReplaceRotation(&play->billboardMtxF);
    Gfx_SetupDL_25Xlu(gfx);
    gSPMatrix(POLY_XLU_DISP++, MATRIX_NEWMTX(gfx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPClearGeometryMode(POLY_XLU_DISP++, G_LIGHTING | G_FOG | G_CULL_BOTH);
    gSPSetGeometryMode(POLY_XLU_DISP++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_SHADE, G_CC_PASS2);
    gSPVertex(POLY_XLU_DISP++, reinterpret_cast<uintptr_t>(vertices), 1 + Sides, 0);
    for (s32 i = 0; i < Sides; ++i) {
        gSP1Triangle(POLY_XLU_DISP++, 0, 1 + i, 1 + (i + 1) % Sides, 0);
    }
    Gfx_SetupDL_25Xlu(gfx);
    Matrix_Pop();
    FrameInterpolation_RecordCloseChild();
    CLOSE_DISPS(gfx);
}

static void DrawShallows(PlayState* play) {
    auto& puddle = current.shallows;
    if (!ShorePuddleLive(play)) return;
    auto surface = puddle.center;
    surface.y += ShallowDepth;
    if (!CreatureCueVisible(play, surface, 1.0f) || !ClearLine(play, play->view.eye, surface)) return;

    auto* gfx = play->state.gfxCtx;
    constexpr s32 Sides = 16;
    auto* verts = static_cast<Vtx*>(Graph_Alloc(gfx, (1 + 3 * Sides) * sizeof(Vtx)));
    if (!verts) return;
    const auto age = (play->gameplayFrames - puddle.opened) % 24u;
    const f32 ripple = (0.22f + static_cast<f32>(age) * 0.028f) * puddle.radius;
    verts[0] = {};
    for (s32 i = 0; i < Sides; ++i) {
        const s16 yaw = static_cast<s16>(i * 0x1000);
        const f32 radii[] = { puddle.radius, ripple, ripple + 2.0f };
        for (s32 band = 0; band < ARRAY_COUNT(radii); ++band) {
            const auto point = Along(Vec3f{}, yaw, radii[band]);
            auto& vertex = verts[1 + band * Sides + i];
            vertex = {};
            vertex.v.ob[0] = static_cast<s16>(std::lround(point.x));
            vertex.v.ob[1] = band == 0 ? 0 : 1;
            vertex.v.ob[2] = static_cast<s16>(std::lround(point.z));
        }
    }

    MtxF translation{};
    SkinMatrix_SetTranslate(&translation, surface.x, surface.y, surface.z);
    Mtx* matrix = SkinMatrix_MtxFToNewMtx(gfx, &translation);
    if (!matrix) return;
    OPEN_DISPS(gfx);
    Gfx_SetupDL_25Xlu(gfx);
    gSPMatrix(POLY_XLU_DISP++, matrix, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPClearGeometryMode(POLY_XLU_DISP++, G_LIGHTING | G_FOG | G_CULL_BOTH);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_PRIMITIVE, G_CC_PASS2);
    gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 59, 179, 231, 148);
    gSPVertex(POLY_XLU_DISP++, reinterpret_cast<uintptr_t>(verts), 1 + Sides, 0);
    for (s32 i = 0; i < Sides; ++i) {
        gSP1Triangle(POLY_XLU_DISP++, 0, 1 + i, 1 + (i + 1) % Sides, 0);
    }
    gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 194, 242, 255, 164 - 5 * age);
    gSPVertex(POLY_XLU_DISP++, reinterpret_cast<uintptr_t>(verts + 1 + Sides), 2 * Sides, 0);
    for (s32 i = 0; i < Sides; ++i) {
        const s32 next = (i + 1) % Sides;
        gSP2Triangles(POLY_XLU_DISP++, i, next, i + Sides, 0, next, next + Sides, i + Sides, 0);
    }
    Gfx_SetupDL_25Xlu(gfx);
    CLOSE_DISPS(gfx);
    puddle.drew = true;
    puddle.drawFrame = play->gameplayFrames;
}

namespace {
void TickShallows(PlayState* play) {
    auto& puddle = current.shallows;
    if (!ShoreLive(play) || (puddle.wet && !ShorePuddleLive(play))) {
        puddle = {};
        return;
    }
    auto* target = puddle.pending;
    if (!target) return;
    const auto* member = Find(target);
    const u32 age = play->gameplayFrames - puddle.hitFrame;
    if (!member || target != LivePackMember(*member) || (age && !puddle.confirmed) || age > ShallowRecoveryTicks) {
        puddle = {};
        return;
    }
    if (!puddle.confirmed || !PackMovementReady(target) || !ShoreGrounded(play, target)) return;
    const auto point = target->world.pos;
    puddle = {};
    for (const f32 radius : { 32.0f, 28.0f, 24.0f }) {
        if (!ShorePuddleSupport(play, point, radius)) continue;
        puddle.center = point;
        puddle.radius = radius;
        puddle.wet = true;
        puddle.opened = play->gameplayFrames;
        return;
    }
}

bool ShoreCastPose(PlayState* play, const Actor* owner, s16 yaw) {
    const auto* lead = RiphunterFighter(play, TESS_RECRUIT_NONE);
    if (!owner || !ShorePuddleLive(play) || !ShoreCueDrawn(play) || owner->freezeTimer ||
        !ShoreGrounded(play, owner) || ShoreDepth(play, owner) > 0.0f || ShoreDepth(play, lead) <= 0.0f) return false;
    auto from = CastMuzzle(*owner);
    auto to = lead->world.pos;
    to.y += 27.0f;
    const f32 distance = Math_Vec3f_DistXZ(&from, &to);
    const s16 bearing = Math_Vec3f_Yaw(&from, &to);
    return distance >= 50.0f && distance <= 152.0f && std::fabs(from.y - to.y) <= 20.0f &&
           std::abs(static_cast<s16>(bearing - yaw)) <= 0x500 && ClearLine(play, from, to) &&
           NeedleStepClear(play, from, Along(from, yaw, SparkSpeed), 10);
}
} // namespace

extern "C" f32 Tesseract_TwinNeedlePoison(PlayState* play, Actor* target, f32 potency) {
    if (!play || !target || target->id != ACTOR_EN_WF ||
        gSaveContext.ship.tesseract.rulesVersion < CreatureSaltboundRules ||
        !Tesseract_IsEncounterMember(target)) return potency;
    const int resistance = SaltboundLive(play, target) ? 50 : 0;
    DefenseSparks(play, target, PoisonColor);
    return Tesseract_ResistDamageWithSteady(potency, resistance, nullptr);
}

extern "C" void Tesseract_ObserveWolfosWaterHit(PlayState* play, Actor* target) {
    if (SaltboundLive(play, target)) {
        current.salt.hitFrame = play->gameplayFrames;
        current.salt.pending = true;
        return;
    }
    if (!ShoreLive(play) || !target || target->id != ACTOR_EN_WF || !target->colChkInfo.health ||
        target->room != current.room->room || !ShoreGrounded(play, target)) return;
    auto& puddle = current.shallows;
    const auto* member = Find(target);
    if (!member || target != LivePackMember(*member) || puddle.pending || puddle.wet ||
        (current.affix->id == TESS_CREATURE_SHALLOWSKIPPING ? member != &current.members[0]
                                                          : member == &current.members[0])) return;
    puddle.pending = target;
    puddle.hitFrame = play->gameplayFrames;
}

extern "C" void Tesseract_ConfirmWolfosWaterHit(PlayState* play, Actor* target, u8 previousHealth) {
    auto& salt = current.salt;
    if (salt.pending && target == current.members[0].actor && SaltboundLive(play, target)) {
        salt.pending = false;
        if (salt.hitFrame == play->gameplayFrames && target->colChkInfo.health &&
            target->colChkInfo.health < previousHealth) {
            salt.wet = true;
            salt.wetFrame = play->gameplayFrames;
            DefenseSparks(play, target, { 132, 224, 255, 255 });
        }
        return;
    }
    auto& puddle = current.shallows;
    if (target == puddle.pending && play->gameplayFrames == puddle.hitFrame &&
        target->colChkInfo.health && target->colChkInfo.health < previousHealth) puddle.confirmed = true;
}

extern "C" bool Tesseract_BeginShallowHop(PlayState* play, Actor* actor, s16* yaw) {
    auto& puddle = current.shallows;
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_SHALLOWSKIPPING || puddle.spent ||
        !ShoreCueDrawn(play) || !PackMovementReady(actor) || ShoreDepth(play, actor) <= 0.0f) return false;
    auto feet = actor->world.pos;
    const s16 away = Math_Vec3f_DistXZ(&puddle.center, &feet) > 1.0f ? Math_Vec3f_Yaw(&puddle.center, &feet)
                                                                    : actor->yawTowardsPlayer + 0x8000;
    for (s32 i = 0; i < 8; ++i) {
        const s16 direction = static_cast<s16>(away + i * 0x2000);
        auto goal = Along(feet, direction, ShallowHopDistance);
        if (Math_Vec3f_DistXZ(&goal, &puddle.center) < puddle.radius + 20.0f ||
            !ShoreBodyLane(play, actor, feet, goal)) continue;
        puddle.goal = goal;
        puddle.hop = true;
        puddle.hopFrame = play->gameplayFrames;
        puddle.spent = true;
        *yaw = direction;
        return true;
    }
    return false;
}

extern "C" f32 Tesseract_ShallowHopSpeed(PlayState* play, Actor* actor) {
    auto& puddle = current.shallows;
    if (!puddle.hop) return 0.0f;
    if (!ShorePuddleLive(play) || actor->freezeTimer || play->gameplayFrames - puddle.hopFrame != 1u) {
        puddle.hop = false;
        return 0.0f;
    }
    puddle.hopFrame = play->gameplayFrames;
    const f32 stepScale = static_cast<f32>(R_UPDATE_RATE) * 0.5f;
    auto foot = actor->world.pos;
    foot.y = puddle.goal.y;
    const auto& displacement = actor->colChkInfo.displacement;
    const f32 left = Math_Vec3f_DistXZ(&foot, &puddle.goal);
    if (left <= 1.0f) return 0.0f;
    if (stepScale <= 0.0f || displacement.x != 0.0f || displacement.z != 0.0f ||
        !ShoreBodyLane(play, actor, foot, puddle.goal)) {
        puddle.hop = false;
        return 0.0f;
    }
    actor->world.rot.y = Math_Vec3f_Yaw(&foot, &puddle.goal);
    return std::min(ShallowHopSpeed, left / stepScale);
}

extern "C" bool Tesseract_ShallowHopContinue(PlayState* play, Actor* actor) {
    auto& puddle = current.shallows;
    if (actor->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_CEILING)) puddle.hop = false;
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND)) {
        puddle.hopAirborne = true;
        return true;
    }
    if (!puddle.hopAirborne && actor->velocity.y > 0.0f && puddle.hop) return true;
    if (puddle.hop && puddle.hopAirborne && ShorePuddleLive(play) && ShoreGrounded(play, actor) &&
        ShoreDepth(play, actor) == 0.0f && Math_Vec3f_DistXZ(&actor->world.pos, &puddle.goal) <= 4.0f) {
        Tesseract_CreatureTell(play, actor);
    }
    puddle.hop = false;
    return false;
}

extern "C" bool Tesseract_BeginSafeShore(PlayState* play, Actor* actor, s16* yaw) {
    auto& puddle = current.shallows;
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_SAFE_SHORE || puddle.spent || !ShorePuddleLive(play)) return false;
    const auto* lead = RiphunterFighter(play, TESS_RECRUIT_NONE);
    if (!ShoreCueDrawn(play) || !ShoreGrounded(play, lead)) {
        puddle.previousGround = false;
        return false;
    }
    auto now = lead->world.pos;
    const bool wet = ShoreDepth(play, lead) > 0.0f;
    const f32 step = Math_Vec3f_DistXZ(&now, &puddle.previousLead);
    const bool entered = puddle.previousGround && !puddle.previousWet && wet &&
                         play->gameplayFrames - puddle.leadFrame == 1u && step > 0.1f && step <= 18.0f;
    puddle.previousGround = true;
    puddle.previousWet = wet;
    puddle.previousLead = now;
    puddle.leadFrame = play->gameplayFrames;
    if (!entered || !PackMovementReady(actor) || play->gameplayFrames - puddle.opened >= ShallowLifetime - 22u) {
        return false;
    }
    const s16 bearing = Math_Vec3f_Yaw(&actor->world.pos, &now);
    if (!ShoreCastPose(play, actor, bearing)) return false;
    puddle.spent = true;
    puddle.casting = true;
    *yaw = bearing;
    return true;
}

extern "C" bool Tesseract_CreatureCastReady(PlayState* play, Actor* actor, s16 yaw) {
    const auto id = Tesseract_CreatureAffix(actor);
    if (!IsCreatureCast(id) || !CreatureCastGroundReady(play, actor)) return false;
    auto& lead = GET_PLAYER(play)->actor;
    const auto distance = Math_Vec3f_DistXZ(&actor->world.pos, &lead.world.pos);
    const auto start = CastMuzzle(*actor);
    const auto aim = Vec3f{ lead.world.pos.x, lead.world.pos.y + 27.0f, lead.world.pos.z };
    if (id == TESS_CREATURE_MOTESPUN) {
        if (distance < 44.0f || distance > 76.0f || !MotespunLive(play, actor) || !ClearLine(play, start, aim) ||
            !Tesseract_HauntboundLane(play, actor, static_cast<s16>(yaw + 0x4000), 12.0f)) return false;
        // Leave the approach stairs before committing to an orbit.
        auto center = actor->world.pos;
        center.y += 24.0f;
        for (int i = 0; i < 8; ++i) {
            const auto point = Along(center, static_cast<s16>(yaw + i * 0x2000), 40.0f);
            if (!MoteClear(play, center, point, point)) return false;
        }
        return true;
    }
    if (id == TESS_CREATURE_SAFE_SHORE) return current.shallows.casting && ShoreCastPose(play, actor, yaw);
    if (id == TESS_CREATURE_BURIED_HOOK) return HookLane(play, actor, yaw, distance);
    if (IsWolfosChannel(id)) {
        if (distance < 45.0f || distance > 170.0f || !ClearLine(play, start, aim) ||
            !FormationCombatLive(play) || !PackLeadStanding(actor)) return false;
        if (id == TESS_CREATURE_REFORMING) return current.reformingBroken && !current.wardReady;
        return !current.bellPeers && BellTollPeers(play, actor);
    }
    if (id == TESS_CREATURE_SNARELINE) {
        return distance >= 84.0f && distance <= 144.0f && SnarelineLive(play, actor) &&
               RootcallGrounded(play, &lead) &&
               SnarelineClear(play, *actor, { lead.world.pos.x, lead.world.pos.y + 24.0f, lead.world.pos.z }, yaw);
    }
    if (IsSonicPulseCast(id)) {
        return distance >= 20.0f && distance <= 64.0f && ClearLine(play, start, aim);
    }
    if (id == TESS_CREATURE_ROOTCALLING) {
        return distance >= 64.0f && distance <= 125.0f && RootcallGrounded(play, &lead) &&
               ClearLine(play, start, aim);
    }
    if (id == TESS_CREATURE_HARVEST_MOON) {
        return distance >= 54.0f && distance <= 150.0f && ClearLine(play, start, aim) && HarvestMoonDonor(play, actor);
    }
    if (id == TESS_CREATURE_MASKWEAVING || id == TESS_CREATURE_WOVEN_CAGE) {
        return distance >= 45.0f && distance <= 145.0f && ClearLine(play, start, aim);
    }
    if (id == TESS_CREATURE_CROSSFIRE) {
        auto& flank = current.crossfire;
        const auto& native = *reinterpret_cast<const EnWf*>(actor);
        if (!flank.braced || flank.frame != play->gameplayFrames || native.action != WOLFOS_ACTION_AFFIX ||
            native.affixYaw != yaw || native.affixTicks < native.affixActiveTicks ||
            Actor_WorldDistXZToPoint(actor, &flank.goal) > 1.0f) return false;
        if (native.affixTicks > native.affixActiveTicks) return true;
        // A packmate can leave the firing angle or slip behind cover during the windup.
        auto* peer = flank.slot < current.count ? LivePackMember(current.members[flank.slot]) : nullptr;
        return peer && peer == flank.peer && FormationPeer(play, actor, peer, 235.0f) &&
               ClearLine(play, peer->focus.pos, lead.focus.pos) &&
               CrossfireAngle(lead.world.pos, peer->world.pos, flank.origin, actor->world.pos) &&
               CrossfireLane(play, actor, actor->world.pos, yaw);
    }
    if (IsFollowupCast(id)) {
        const bool thread = IsThreadCast(id);
        const bool siphon = id == TESS_CREATURE_SIPHONING;
        const bool silence = id == TESS_CREATURE_SUDDEN_SILENCE;
        if ((id == TESS_CREATURE_BORROWED_MOMENT || id == TESS_CREATURE_SHORT_FUSE ||
             id == TESS_CREATURE_SHADOW_TWIN) && !FormationCombatLive(play)) return false;
        if (silence && SuddenSilenceMuted(play)) return false;
        const f32 min = thread ? 42.0f : siphon ? 55.0f : silence ? 58.0f : 100.0f;
        const bool extended = id == TESS_CREATURE_WINDING_THREAD && WindingThreadActive(play, actor);
        const f32 max = thread ? (extended ? WindingThreadRange : ThreadRange) :
                                 siphon ? 116.0f : silence ? 118.0f : 194.0f;
        return distance >= min && distance <= max && std::fabs(start.y - aim.y) <= 20.0f &&
            ClearLine(play, start, aim) && ClearLine(play, start, Along(start, yaw, 18.0f));
    }
    if (IsLaneCast(id)) {
        const s16 lane = id == TESS_CREATURE_TWIN_LANES ? TwinLaneYaw(yaw) : yaw;
        return distance >= 76.0f && distance <= 142.0f && std::fabs(start.y - aim.y) <= 20.0f &&
               ClearLine(play, start, aim) && LaneCastClear(play, *actor, start, lane);
    }
    if (id == TESS_CREATURE_SPENT_SHELL && current.spentShellOpeningTicks) return false;
    const bool stone = IsArcingStoneCast(id);
    const f32 minimum = id == TESS_CREATURE_SHARDCAST ? 76.0f : stone ? 100.0f : 90.0f;
    const f32 maximum = id == TESS_CREATURE_SHARDCAST ? 157.0f : stone ? 202.0f : 143.0f;
    return distance >= minimum && distance <= maximum && std::fabs(start.y - aim.y) <= 29.0f &&
           ClearLine(play, start, aim) && ClearLine(play, start, Along(start, yaw, 14.0f));
}

static bool HoardedSparkRetargetLane(PlayState* play, const Actor& owner, const Actor& target, s16 yaw) {
    auto muzzle = CastMuzzle(owner);
    auto aim = target.world.pos;
    aim.y += 27.0f;
    const f32 distance = Math_Vec3f_DistXZ(&muzzle, &aim);
    return distance >= 100.0f && distance <= 194.0f && std::fabs(muzzle.y - aim.y) <= 20.0f &&
           ClearLine(play, muzzle, aim) && ClearLine(play, muzzle, Along(muzzle, yaw, 18.0f));
}

extern "C" bool Tesseract_BeginHoardedSpark(PlayState* play, Actor* actor, s16* yaw) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_HOARDED_SPARK) return false;
    const bool ordinary = Tesseract_CreatureCastReady(play, actor, *yaw);
    if (gSaveContext.ship.tesseract.rulesVersion < TesseractGear::WatchtowerRules) return ordinary;

    auto& pending = current.sparkWindup;
    pending = {};
    if (ordinary) {
        if (!current.hoardedSpark) {
            auto* lead = RiphunterFighter(play, TESS_RECRUIT_NONE);
            pending = { lead, 0, TESS_RECRUIT_NONE, lead && Tesseract_NaviMarked(actor) };
        }
        return true;
    }

    const auto& prior = current.sparkPrior;
    if (!current.hoardedSpark || !prior.target || !CreatureCastGroundReady(play, actor) ||
        !FormationCombatLive(play) || play->roomCtx.status) return false;

    auto best = std::numeric_limits<f32>::max();
    for (u8 fighter = 1; fighter < TESS_RECRUIT_COUNT; ++fighter) {
        if (fighter == TESS_RECRUIT_NAVI) continue;
        auto* target = RiphunterFighter(play, fighter);
        if (!target || target == prior.target) continue;
        const f32 distance = Actor_WorldDistXZToActor(actor, target);
        const s16 bearing = Actor_WorldYawTowardActor(actor, target);
        if (distance >= best || !HoardedSparkRetargetLane(play, *actor, *target, bearing)) continue;
        best = distance;
        *yaw = bearing;
        pending = { target, 0, fighter, false };
    }
    if (!pending.target) return false;
    if (prior.marked && Tesseract_NaviMarked(actor)) pending.watchtowerCopy = TesseractGear::WornWatchtowerCopy();
    return true;
}

// Movement uses the normal Wolfos integration and background collision pass, never an XZ write.
extern "C" bool Tesseract_MotespunStep(PlayState* play, Actor* actor) {
    auto& mote = current.motespun;
    const auto& shot = mote.shot;
    if (!MotespunLive(play, actor) || !shot.ticks || mote.contact ||
        play->gameplayFrames - mote.frame != 1u ||
        (shot.registered && (shot.collider.base.atFlags & (AT_HIT | AT_BOUNCED)))) {
        mote = {};
        return false;
    }
    const auto yaw = static_cast<s16>(Actor_WorldYawTowardActor(actor, &GET_PLAYER(play)->actor) + 0x4000);
    if (!Tesseract_HauntboundLane(play, actor, yaw, 12.0f)) {
        mote = {};
        return false;
    }
    actor->world.rot.y = actor->shape.rot.y = yaw;
    return true;
}

extern "C" bool Tesseract_AdvanceMotespun(PlayState* play, Actor* actor) {
    auto& mote = current.motespun;
    auto& shot = mote.shot;
    if (!MotespunLive(play, actor) || !Tesseract_WolfosInterruptibleCast(actor)) {
        mote = {};
        return false;
    }
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    auto center = actor->world.pos;
    center.y += 24.0f;
    // EnWf_StartAffix and the first action run in the same update.
    if (wolf.affixTicks == 49) {
        mote = {};
        if (!StartHazard(play, actor, shot, Along(center, wolf.affixYaw, 40.0f), wolf.affixYaw, 48)) return false;
    }
    auto next = Along(center, static_cast<s16>(shot.yaw + shot.elapsed * 0x800), 40.0f);
    if (!shot.ticks || Math_Vec3f_DistXZ(&shot.point, &next) > 12.0f ||
        !MoteClear(play, center, shot.point, next)) {
        mote = {};
        return false;
    }
    shot.point = next;
    mote.frame = play->gameplayFrames;
    // Count the previous submission once per active update. A missed view restarts only the warning.
    mote.shownBefore = mote.drawn ? mote.shownBefore + 1 : 0;
    mote.checkedView = mote.drawn = false;
    --shot.ticks;
    if (shot.elapsed++ >= 16) {
        shot.collider.dim.yShift = -8;
        Strike(play, shot, 8, 16, 2, true);
        if (!shot.registered) {
            mote = {};
            return false;
        }
    }
    return true;
}

extern "C" bool Tesseract_MotespunMarker(PlayState* play, Actor* actor, Vec3f* position, bool* armed) {
    auto& mote = current.motespun;
    if (mote.shot.collider.base.actor != actor || mote.frame != play->gameplayFrames ||
        !Tesseract_WolfosInterruptibleCast(actor)) return false;
    *position = mote.shot.point;
    *armed = mote.shot.registered;
    // The camera never advances or interrupts the channel. Only a shown sweep can make contact.
    if (!mote.checkedView && !play->pauseCtx.state && !play->pauseCtx.debugState) {
        mote.checkedView = true;
        mote.drawn = MotespunVisible(play, *position);
    }
    return true;
}

extern "C" bool Tesseract_BeginDrumNeedle(PlayState* play, Actor* actor, s16* yaw) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_DRUM_NEEDLE || !CastOwnerActive(play, actor) ||
        !RiphunterFighter(play, 0) || Play_InCsMode(play) || actor->freezeTimer ||
        !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || (actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) ||
        current.hazards[0].ticks || current.hazards[0].registered) return false;
    const auto& lead = GET_PLAYER(play)->actor;
    auto ground = actor->world.pos;
    if (!SafeFloor(play, ground, true) || std::fabs(actor->world.pos.y - ground.y) > 4.0f) return false;
    auto start = ground;
    start.y += 32.0f;
    Vec3f aim{ lead.world.pos.x, lead.world.pos.y + 27.0f, lead.world.pos.z };
    const f32 distance = Math_Vec3f_DistXZ(&start, &aim);
    // This caller has already moved and floor-corrected. The engine's actor yaw cache predates that step.
    const s16 bearing = Math_Vec3f_Yaw(&start, &aim);
    if (!ClearLine(play, start, aim)) return false;
    if (current.drumNeedleDart) {
        if (distance < 52.0f || distance > 153.0f || std::fabs(start.y - aim.y) > 20.0f) return false;
        const f32 rise = (aim.y - start.y) * NeedleSpeed / distance;
        if (!NeedleStepClear(play, start, NeedleNextPoint(start, bearing, rise))) return false;
        current.needleRise = rise;
    } else if (distance < 23.0f || distance > 57.0f || std::fabs(lead.world.pos.y - ground.y) > 12.0f ||
               !DrumPulseClear(play, ground)) {
        return false;
    }
    current.drumNeedleOrigin = ground;
    *yaw = bearing;
    return true;
}

// Called only by the live channel action, after native damage and stun have had their turn.
extern "C" bool Tesseract_AdvanceWolfosChannel(PlayState* play, Actor* actor) {
    const auto id = Tesseract_CreatureAffix(actor);
    if (!IsWolfosChannel(id) || !CastOwnerActive(play, actor) || !FormationCombatLive(play) ||
        actor->id != ACTOR_EN_WF || actor->freezeTimer || !PackLeadStanding(actor)) return false;
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    if (wolf.action != WOLFOS_ACTION_AFFIX || wolf.affixTicks < wolf.affixActiveTicks) return false;
    const bool reform = id == TESS_CREATURE_REFORMING;
    if (reform ? (!current.reformingBroken || current.wardReady) : current.bellPeers != 0) return false;

    const s16 left = wolf.affixTicks - wolf.affixActiveTicks;
    if (left > 0) {
        if (left % 5 == 0) DefenseSparks(play, actor, reform ? ReformingColor : BellTollColor);
        if (!reform && left == 20) Audio_PlayActorSound2(actor, NA_SE_EV_SHIP_BELL);
        return true;
    }

    if (reform) {
        current.reformingBroken = false;
        Tesseract_CreatureWardUpdate(play, actor);
    } else {
        // The toll reaches only living, visible packmates at completion. A later arrival never inherits it.
        current.bellPeers = BellTollPeers(play, actor);
        if (current.bellPeers) {
            current.bellFrame = play->gameplayFrames;
            Audio_PlayActorSound2(actor, NA_SE_EV_SHIP_BELL);
            TickBellToll(play);
        }
    }
    return false;
}

bool WovenCageApproach(PlayState* play, Actor* wolf, Vec3f feet, s16 gap) {
    auto center = wolf->world.pos;
    center.y += 24.0f;
    for (const int side : { -WovenCageGapHalfWidth, WovenCageGapHalfWidth }) {
        const auto post = Along(center, static_cast<s16>(gap + side), WovenCageRadius);
        if (!ClearLine(play, center, post)) return false;
    }

    constexpr f32 distance = WovenCageRadius + 20.0f;
    auto entrance = Along(wolf->world.pos, gap, distance);
    if (!RootcallFloor(play, entrance) || !OpenfieldCorridor(play, wolf->world.pos, gap, distance)) return false;
    const f32 approach = Math_Vec3f_DistXZ(&feet, &entrance);
    return approach <= 1.0f || OpenfieldCorridor(play, feet, Math_Vec3f_Yaw(&feet, &entrance), approach);
}

extern "C" s16 Tesseract_BeginCreatureFieldCast(PlayState* play, Actor* actor, s16 yaw) {
    const auto id = Tesseract_CreatureAffix(actor);
    if (!IsCreatureFieldCast(id) || !Tesseract_CreatureCastReady(play, actor, yaw)) return 0;
    if (id == TESS_CREATURE_WOVEN_CAGE) {
        if (!FormationCombatLive(play) || play->roomCtx.status || !PackLeadStanding(actor)) return 0;
        auto* target = &GET_PLAYER(play)->actor;
        if (!RootcallGrounded(play, target)) return 0;
        // The actor has already moved this update. Use its actual bearing to pick a reachable opening.
        const s16 bearing = Actor_WorldYawTowardActor(actor, target);
        for (const int offset : { 0x3000, -0x3000, 0 }) {
            const s16 gap = static_cast<s16>(bearing + offset);
            if (!WovenCageApproach(play, actor, target->world.pos, gap)) continue;
            current.wovenCage = { play->gameplayFrames, gap, true };
            MarkWovenCage(play, *actor);
            Audio_PlayActorSound2(actor, NA_SE_EN_LIGHT_ARROW_HIT);
            return WovenCageTicks;
        }
        return 0;
    }
    if (id == TESS_CREATURE_MASKWEAVING) {
        current.maskWardUntil = play->gameplayFrames + MaskWardTicks;
        current.absorbedFire = nullptr;
        DefenseSparks(play, actor, MaskWardColor);
        Audio_PlayActorSound2(actor, NA_SE_EN_LIGHT_ARROW_HIT);
        return MaskWardTicks;
    }

    auto* target = RiphunterFighter(play, TESS_RECRUIT_NONE);
    if (!target) return 0;
    auto point = target->world.pos;
    if (!RootcallFloor(play, point)) return 0;
    auto center = point;
    center.y += 15.0f;
    for (int i = 0; i < 8; ++i) {
        const s16 angle = static_cast<s16>(i * 0x2000);
        for (const f32 radius : { RootcallRadius * 0.5f, RootcallRadius }) {
            auto sample = Along(point, angle, radius);
            if (!RootcallFloor(play, sample)) return 0;
            sample.y += 15.0f;
            if (!ClearLine(play, center, sample)) return 0;
        }
    }
    current.rootcall = { point, target, play->gameplayFrames + RootcallMarkTicks };
    MarkRootcallSpot(play, point);
    return RootcallMarkTicks;
}

extern "C" bool Tesseract_CreatureGroundRooted(PlayState* play, const Actor* actor) {
    const auto& root = current.rootcall;
    return root.rootUntil && actor && actor == root.target &&
           CastOwnerActive(play, current.members[0].actor) &&
           static_cast<s32>(root.rootUntil - play->gameplayFrames) > 0 && RootcallGrounded(play, actor);
}

extern "C" bool Tesseract_CreatureCastWindingUp(const Actor* actor) {
    if (!actor || actor->id != ACTOR_EN_WF || !IsCreatureCast(Tesseract_CreatureAffix(actor)) ||
        !CastOwnerActive(gPlayState, actor) || actor->freezeTimer) return false;
    const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
    return wolf.action == WOLFOS_ACTION_AFFIX && wolf.affixTicks > wolf.affixActiveTicks;
}

extern "C" void Tesseract_FadingCrestPause(PlayState* play, const Actor* actor) {
    if (Tesseract_CreatureAffix(actor) == TESS_CREATURE_FADING_CREST && CastOwnerActive(play, actor)) {
        current.fadingCrestOpen = false;
    }
}

extern "C" void Tesseract_CreatureHazard(PlayState* play, Actor* actor, s16 yaw) {
    const auto id = Tesseract_CreatureAffix(actor);
    if (id == TESS_CREATURE_MOTESPUN) return;
    if (id == TESS_CREATURE_SNARELINE) return;
    if (id == TESS_CREATURE_CROSSFIRE) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
        if (wolf.affixTicks != wolf.affixActiveTicks) return;
    }
    if ((id < TESS_CREATURE_SECOND_BELL && id != TESS_CREATURE_BRISTLING && !HasElementHazard(id)) ||
        !InRoom(play, *current.room)) return;
    auto point = actor->world.pos;
    if (!SafeFloor(play, point)) return;
    auto& hazards = current.hazards;
    if (id == TESS_CREATURE_DRUM_NEEDLE) {
        ReleaseDrumNeedle(play, actor, yaw, point);
        return;
    }
    if (IsCreatureCast(id)) {
        HoardedSparkAim sparkAim{};
        if (id == TESS_CREATURE_HOARDED_SPARK &&
            gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::WatchtowerRules) {
            sparkAim = current.sparkWindup;
            current.sparkWindup = {};
        }
        const bool switched = sparkAim.fighter > TESS_RECRUIT_NONE && sparkAim.fighter < TESS_RECRUIT_COUNT;
        if (switched) {
            if (!current.hoardedSpark || !sparkAim.target || !CreatureCastGroundReady(play, actor) ||
                !FormationCombatLive(play) || play->roomCtx.status ||
                RiphunterFighter(play, sparkAim.fighter) != sparkAim.target ||
                !HoardedSparkRetargetLane(play, *actor, *sparkAim.target, yaw)) return;
        } else if (IsCreatureFieldCast(id) || !Tesseract_CreatureCastReady(play, actor, yaw)) {
            return;
        }
        if (id == TESS_CREATURE_HARVEST_MOON) {
            ReleaseHarvestMoon(play, actor);
            return;
        }
        if (IsSonicPulseCast(id)) {
            StartHazard(play, actor, hazards[0], point, yaw, 4);
            return;
        }
        if (id == TESS_CREATURE_BURIED_HOOK) {
            if (StartHazard(play, actor, hazards[0], HookMuzzle(*actor), yaw, 12)) current.buriedHook = {};
            return;
        }
        auto origin = CastMuzzle(*actor);
        auto& lead = GET_PLAYER(play)->actor;
        if (id == TESS_CREATURE_SAFE_SHORE) {
            const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
            if (wolf.action != WOLFOS_ACTION_AFFIX || wolf.affixTicks != wolf.affixActiveTicks ||
                wolf.affixYaw != yaw) return;
            current.shallows.casting = false;
            if (StartHazard(play, actor, hazards[0], origin, yaw, 10)) {
                Audio_PlayActorSound2(actor, NA_SE_IT_ARROW_SHOT);
            }
        } else if (IsLaneCast(id)) {
            const s16 lane = id == TESS_CREATURE_TWIN_LANES ? TwinLaneYaw(yaw) : yaw;
            StartHazard(play, actor, hazards[0], origin, lane, LaneCastFlightTicks);
        } else if (IsFollowupCast(id)) {
            const bool thread = IsThreadCast(id);
            const bool extended = id == TESS_CREATURE_WINDING_THREAD && WindingThreadActive(play, actor);
            const s16 flight = thread ? (extended ? WindingThreadFlightTicks : ThreadFlightTicks) : 14;
            const bool started = StartHazard(play, actor, hazards[0], origin, yaw, flight);
            if (started && sparkAim.target) {
                hazards[0].sparkAim = sparkAim;
                hazards[0].sparkReleaseFrame = play->gameplayFrames;
            }
            if (started && id == TESS_CREATURE_WINDING_THREAD) {
                hazards[0].windingThreadFollowup = current.windingThread.followup;
            }
            if (id == TESS_CREATURE_CROSSFIRE && started) current.crossfireFlightFrame = play->gameplayFrames;
            if (id == TESS_CREATURE_BORROWED_MOMENT && current.borrowedMoment == BorrowedMoment::Challenged) {
                current.borrowedMoment = started ? BorrowedMoment::Released : BorrowedMoment::Idle;
            }
        } else if (id == TESS_CREATURE_SHARDCAST) {
            for (int i = 0; i < 3; ++i) {
                const s16 direction = static_cast<s16>(yaw + (i - 1) * 0x0D00);
                StartHazard(play, actor, hazards[i], origin, direction, 22);
            }
        } else if (IsArcingStoneCast(id)) {
            const f32 flight = Math_Vec3f_DistXZ(&origin, &lead.world.pos) / GravelSpeed;
            const f32 rise = (lead.world.pos.y + 27.0f - origin.y) / flight +
                             0.5f * CreatureStoneGravity * (flight - 1.0f);
            if (StartHazard(play, actor, hazards[0], origin, yaw, 44)) hazards[0].rise = rise;
        } else if (StartHazard(play, actor, hazards[0], origin, yaw, 38)) {
            hazards[0].rise = -4.2f;
        }
        return;
    }
    switch (id) {
        case TESS_CREATURE_LAST_LANTERN: {
            if (!CastOwnerActive(play, actor) || !FormationCombatLive(play) || !SafeFloor(play, point, true)) break;
            const s16 radius = OpenRadius(play, point, 27);
            if (radius >= 19 && StartHazard(play, actor, hazards[0], point, yaw, LastLanternWarning + 1)) {
                hazards[0].radiusLimit = radius;
            }
            break;
        }
        case TESS_CREATURE_LUMINOUS: {
            const s16 radius = OpenRadius(play, point, 56);
            if (radius >= 24 && StartHazard(play, actor, hazards[0], point, yaw, 22)) {
                hazards[0].radiusLimit = radius;
                Audio_PlayActorSound2(actor, NA_SE_EN_LIGHT_ARROW_HIT);
            }
            break;
        }
        case TESS_CREATURE_STEAMING: {
            const Vec3f start = current.dashOrigin;
            auto end = point;
            const float traveled = Math_Vec3f_DistXZ(&current.dashOrigin, &end);
            if (traveled < 18.0f) break;
            const s16 trailYaw = Math_Vec3f_Yaw(&current.dashOrigin, &end);
            if (!Tesseract_CreatureLane(play, &start, trailYaw, traveled)) break;
            for (size_t i = 0; i < ARRAY_COUNT(hazards); ++i) {
                auto spot = Along(start, trailYaw, traveled * (i + 0.5f) / ARRAY_COUNT(hazards));
                if (!SafeFloor(play, spot)) continue;
                const s16 radius = OpenRadius(play, spot, 20);
                if (radius >= 16 && StartHazard(play, actor, hazards[i], spot, trailYaw, 52)) {
                    hazards[i].radiusLimit = radius;
                }
            }
            break;
        }
        case TESS_CREATURE_EMBERCLAD:
        case TESS_CREATURE_RIMECLAD: {
            const s16 radius = OpenRadius(play, point, id == TESS_CREATURE_EMBERCLAD ? 29 : 26);
            if (radius >= 18 && StartHazard(play, actor, hazards[0], point, yaw, 53)) {
                hazards[0].radiusLimit = radius;
                if (id == TESS_CREATURE_EMBERCLAD) hazards[0].collider.info.toucher.effect = HIT_SPECIAL_EFFECT_FIRE;
            }
            break;
        }
        case TESS_CREATURE_BRISTLING: {
            const s16 radius = OpenRadius(play, point, 29);
            if (radius >= 21 && StartHazard(play, actor, hazards[0], point, yaw, 7)) hazards[0].radiusLimit = radius;
            break;
        }
        case TESS_CREATURE_SECOND_BELL:
            if (!hazards[0].ticks && !hazards[0].registered) {
                const s16 radius = OpenRadius(play, point, 72);
                if (radius >= 24 && StartHazard(play, actor, hazards[0], point, yaw, 13)) {
                    hazards[0].radiusLimit = radius;
                }
            }
            break;
        case TESS_CREATURE_BROKEN_TEETH:
            for (int i = 0; i < 3; ++i) {
                const s16 angle = yaw + (i - 1) * 0x1100;
                if (Tesseract_CreatureLane(play, &point, angle, 66)) {
                    point.y += 11;
                    StartHazard(play, actor, hazards[i], point, angle, 13);
                    point.y -= 11;
                }
            }
            break;
        case TESS_CREATURE_LONG_SHADOW: {
            const auto left = Along(point, yaw - 0x4000, 16);
            const auto right = Along(point, yaw + 0x4000, 16);
            if (Tesseract_CreatureLane(play, &point, yaw, 110) && Tesseract_CreatureLane(play, &left, yaw, 110) &&
                Tesseract_CreatureLane(play, &right, yaw, 110)) {
                StartHazard(play, actor, hazards[0], point, yaw, 65);
            }
            break;
        }
        case TESS_CREATURE_SPLINTERS:
            if (Tesseract_CreatureLane(play, &point, yaw, 54)) {
                StartHazard(play, actor, hazards[0], Along(point, yaw, 34), yaw, 26);
            }
            break;
        case TESS_CREATURE_BRIAR_PATCH: {
            const s16 radius = OpenRadius(play, point, 27);
            if (radius >= 19 && StartHazard(play, actor, hazards[0], point, yaw, 58)) {
                hazards[0].radiusLimit = radius;
            }
            break;
        }
        case TESS_CREATURE_OPEN_GRATE:
            if (StartHazard(play, actor, hazards[0], point, yaw, 19)) {
                hazards[0].radiusLimit = OpenRadius(play, point, 44);
            }
            break;
        case TESS_CREATURE_STONE_RAIN:
            for (int i = 0; i < 3; ++i) {
                const s16 angle = yaw + i * 0x5555;
                if (!Tesseract_CreatureLane(play, &point, angle, 37)) continue;
                auto strike = Along(point, angle, 30);
                if (SafeFloor(play, strike) && OpenRadius(play, strike, 18) >= 16) {
                    StartHazard(play, actor, hazards[i], strike, angle, 24);
                }
            }
            break;
        case TESS_CREATURE_RETURNING_SPARKS:
            if (Tesseract_CreatureFlightLane(play, &actor->focus.pos, yaw, 50)) {
                point.y += 22;
                StartHazard(play, actor, hazards[0], point, yaw, 19);
            }
            break;
        case TESS_CREATURE_CRACKED_FLOOR:
            if (Tesseract_CreatureLane(play, &point, yaw, 64)) {
                point = Along(point, yaw, 60);
                if (SafeFloor(play, point)) {
                    const s16 radius = OpenRadius(play, point, 27);
                    if (radius >= 19 && StartHazard(play, actor, hazards[0], point, yaw, 12)) {
                        hazards[0].radiusLimit = radius;
                    }
                }
            }
            break;
        default:
            break;
    }
}

extern "C" void Tesseract_UpdateCreatureHazards(PlayState* play, Actor* actor) {
    if (actor && actor == current.members[0].actor && current.affix &&
        current.affix->id == TESS_CREATURE_WOVEN_CAGE) {
        if (!WovenCageLive(play, actor)) {
            current.wovenCage = {};
        } else if ((play->gameplayFrames - current.wovenCage.start) % 6 == 0) {
            MarkWovenCage(play, *actor);
        }
        return;
    }
    if (current.affix && current.affix->id == TESS_CREATURE_MOTESPUN && actor == current.members[0].actor) {
        if (!MotespunLive(play, actor) || !Tesseract_WolfosInterruptibleCast(actor)) current.motespun = {};
        return;
    }
    if (actor && current.affix && current.affix->id == TESS_CREATURE_GLASS_HALL && actor == current.members[0].actor) {
        const bool live = current.room && InRoom(play, *current.room) && actor == LivePackMember(current.members[0]);
        for (auto& shard : current.glassShards) {
            if (!live) {
                shard = {};
                continue;
            }
            auto& shot = shard.shot;
            shot.registered = false;
            if (!shot.ticks) continue;
            const auto next = Along(shot.point, shot.yaw, 4.0f);
            if (shard.fighter != TESS_RECRUIT_COUNT || !NeedleStepClear(play, shot.point, next)) {
                shot.ticks = 0;
                continue;
            }
            shot.point = next;
            --shot.ticks;
            // Telegraph the first 48 units. Retire any shard that cannot register.
            if (shot.elapsed++ >= 12) {
                shot.collider.dim.yShift = -6;
                Strike(play, shot, 6, 12, 2, true);
                if (!shot.registered) {
                    shot.ticks = 0;
                    continue;
                }
            }
            // Effects tick after the Wolfos. A fixed two-tick pulse peaks here, then scales to zero.
            EffectSsKiraKiraInitParams glint{};
            glint.pos = next;
            glint.primColor = { 174, 234, 255, 255 };
            glint.envColor = { 47, 140, 222, 255 };
            glint.scale = 1700;
            glint.life = -2;
            glint.yaw = shot.yaw;
            EffectSs_Spawn(play, EFFECT_SS_KIRAKIRA, 128, &glint);
        }
        return;
    }
    if (current.affix && current.affix->id == TESS_CREATURE_SNARELINE && actor == current.members[0].actor) {
        if (!SnarelineLive(play, actor) || reinterpret_cast<EnWf*>(actor)->action != WOLFOS_ACTION_AFFIX) {
            current.snareline.owner = nullptr;
        }
        return;
    }
    if (current.affix && current.affix->id == TESS_CREATURE_LAST_LANTERN && actor == current.members[0].actor &&
        (!CastOwnerActive(play, actor) || !FormationCombatLive(play) || play->roomCtx.status)) {
        current.hazards[0] = {};
        return;
    }
    if (current.affix && IsCreatureCast(current.affix->id) && actor == current.members[0].actor &&
        !CastOwnerActive(play, actor)) {
        for (auto& hazard : current.hazards) hazard = {};
        current.rootcall = {};
        current.buriedHook = {};
        // Suspending combat cancels the shot, but does not spend an earned charge.
        if (current.borrowedMoment != BorrowedMoment::Ready || !actor || !actor->colChkInfo.health) {
            current.borrowedMoment = BorrowedMoment::Idle;
        }
        current.maskWardUntil = 0;
        current.fadingCrestOpen = false;
        return;
    }
    auto id = Tesseract_CreatureAffix(actor);
    if (actor == current.members[0].actor && current.affix && current.affix->id == TESS_CREATURE_FALLEN_CROWN) {
        if (!FallenCrownPulseLive(play, actor)) {
            current.hazards[0] = {};
            current.fallenCrown.sweep = false;
            current.fallenCrown.contactHealth = 0;
            return;
        }
        id = current.affix->id;
    } else if (id == TESS_CREATURE_ORDINARY && actor == current.members[0].actor && current.affix &&
               HasElementHazard(current.affix->id)) {
        id = current.affix->id;
    }
    if ((id < TESS_CREATURE_SECOND_BELL && id != TESS_CREATURE_BRISTLING && !HasElementHazard(id)) ||
        !InRoom(play, *current.room)) return;
    if (id == TESS_CREATURE_BORROWED_MOMENT && current.borrowedMoment == BorrowedMoment::Challenged &&
        !Tesseract_CreatureCastWindingUp(actor)) {
        current.borrowedMoment = BorrowedMoment::Idle;
    }
    if (id == TESS_CREATURE_FAIR_FIGHT) {
        auto& fight = current.fairFight;
        if (fight.spent || fight.lastFighter == TESS_RECRUIT_COUNT) return;
        if (!FairFightActive(play->gameplayFrames)) {
            fight.spent = true;
        } else if ((play->gameplayFrames - fight.startFrame) % 8 == 0 && CastOwnerActive(play, actor)) {
            DefenseSparks(play, actor, FairFightColor);
        }
        return;
    }
    if (id == TESS_CREATURE_OPEN_SEAM) {
        if (!current.openSeamSide || !CastOwnerActive(play, actor)) return;
        const u32 age = play->gameplayFrames - current.openSeamFrame;
        if (age > OpenSeamTicks) {
            current.openSeamSide = 0;
        } else if (age % 4 == 0) {
            const s16 yaw = static_cast<s16>(actor->shape.rot.y + current.openSeamSide * 0x4000);
            auto seam = Along(actor->world.pos, yaw, 27.0f);
            seam.y += 19.0f;
            Vec3f still{};
            Color_RGBA8 bright{ 255, 218, 129, 255 };
            Color_RGBA8 edge{ 172, 74, 27, 255 };
            const s32 life = static_cast<s32>(std::min(6u, OpenSeamTicks - age + 1));
            EffectSsKiraKira_SpawnDispersed(play, &seam, &still, &still, &bright, &edge, 1000, life);
            seam.y += 11.0f;
            EffectSsKiraKira_SpawnDispersed(play, &seam, &still, &still, &bright, &edge, 1000, life);
        }
        return;
    }
    if (id == TESS_CREATURE_WRATHFUL) {
        if (LowHealthActive(play) && play->gameplayFrames % 8 == 0) DefenseSparks(play, actor, WrathfulTell);
        return;
    }
    if (id == TESS_CREATURE_ROOTCALLING) {
        TickRootcall(play, actor);
        return;
    }
    if (id == TESS_CREATURE_MASKWEAVING) {
        if (!MaskWardActive(play, actor)) {
            current.maskWardUntil = 0;
        } else if (play->gameplayFrames % 8 == 0) {
            DefenseSparks(play, actor, MaskWardColor);
        }
        return;
    }
    if (id == TESS_CREATURE_BRISTLING && reinterpret_cast<EnWf*>(actor)->action != WOLFOS_ACTION_AFFIX) {
        current.hazards[0].ticks = 0;
        current.hazards[0].registered = false;
        return;
    }
    if (id == TESS_CREATURE_BURIED_HOOK && Tesseract_CreatureCastWindingUp(actor)) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
        if (HookLive(play, actor)) {
            auto point = HookMuzzle(*actor);
            for (int i = 1; i <= 9; ++i) {
                const auto next = Along(point, wolf.affixYaw, ThreadSpeed);
                if (!HookStepClear(play, point, next)) break;
                if (i % 3 == 0) HookGlint(play, next, wolf.affixYaw, 1100);
                point = next;
            }
        }
    } else if (id == TESS_CREATURE_DRUM_NEEDLE && Tesseract_CreatureCastWindingUp(actor)) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
        if ((wolf.affixTicks - wolf.affixActiveTicks) % 5 == 4) MarkDrumNeedle(play, wolf.affixYaw);
    } else if (id == TESS_CREATURE_TWIN_LANES && Tesseract_CreatureCastWindingUp(actor)) {
        const auto& wolf = *reinterpret_cast<const EnWf*>(actor);
        if (wolf.affixTicks % 4 == 0 && Tesseract_CreatureCastReady(play, actor, wolf.affixYaw)) {
            const s16 lane = TwinLaneYaw(wolf.affixYaw);
            const auto start = CastMuzzle(*actor);
            const auto color = current.twinLaneRight ? Color_RGBA8{ 255, 210, 111, 255 } :
                                                      Color_RGBA8{ 133, 209, 255, 255 };
            for (const f32 distance : { 28.0f, 60.0f, 92.0f, 124.0f }) {
                Mark(play, Along(start, lane, distance), color);
            }
        }
    } else if (id == TESS_CREATURE_HOARDED_SPARK && current.hoardedSpark && play->gameplayFrames % 6 == 0) {
        DefenseSparks(play, actor, HoardedSparkColor);
    } else if (id == TESS_CREATURE_UNSPENT_WRATH && UnspentWrathBonus(play) && play->gameplayFrames % 8 == 0) {
        DefenseSparks(play, actor, UnspentWrathColor);
    }
    for (auto& hazard : current.hazards) {
        if (!hazard.ticks && !hazard.registered) continue;
        const auto flags = hazard.registered ? hazard.collider.base.atFlags : 0;
        hazard.registered = false;
        if (flags & (AT_HIT | AT_BOUNCED)) {
            if (id == TESS_CREATURE_SECOND_BELL && !hazard.returning && (flags & AT_BOUNCED) &&
                hazard.collider.base.at == &GET_PLAYER(play)->actor) {
                hazard.ticks = 29;
                hazard.elapsed = -16;
                hazard.returning = true;
                Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
            } else if (id == TESS_CREATURE_EMBERCLAD) {
                hazard.contactCooldown = 16;
            } else {
                hazard.ticks = 0;
                continue;
            }
        }
        if (!hazard.ticks) continue;
        const int elapsed = hazard.elapsed++;
        --hazard.ticks;
        auto point = hazard.point;
        switch (id) {
            case TESS_CREATURE_SAFE_SHORE:
            case TESS_CREATURE_DRUM_NEEDLE:
            case TESS_CREATURE_TWIN_LANES:
            case TESS_CREATURE_UNSPENT_WRATH:
            case TESS_CREATURE_QUICK_RESET:
            case TESS_CREATURE_BELLHEADED:
            case TESS_CREATURE_ECHO_CHAMBER:
            case TESS_CREATURE_FALLEN_CROWN:
            case TESS_CREATURE_SPENT_SHELL:
            case TESS_CREATURE_FADING_CREST:
            case TESS_CREATURE_GRAVELSPITTING:
            case TESS_CREATURE_SHARDCAST:
            case TESS_CREATURE_RICOCHETING:
            case TESS_CREATURE_BURIED_HOOK:
            case TESS_CREATURE_THREADCASTING:
            case TESS_CREATURE_WINDING_THREAD:
            case TESS_CREATURE_SIPHONING:
            case TESS_CREATURE_CROSSFIRE:
            case TESS_CREATURE_SPARKTHROWING:
            case TESS_CREATURE_SHADOW_TWIN:
            case TESS_CREATURE_HOARDED_SPARK:
            case TESS_CREATURE_BORROWED_MOMENT:
            case TESS_CREATURE_SHORT_FUSE:
            case TESS_CREATURE_SUDDEN_SILENCE:
                TickCreatureCast(play, actor, id, hazard, elapsed);
                break;
            case TESS_CREATURE_ICE_LENS:
                if (elapsed >= 9 && !Advance(play, hazard, 7.0f)) {
                    hazard.ticks = 0;
                    break;
                }
                if (elapsed % 2 == 0) Mark(play, hazard.point, { 156, 230, 255, 255 });
                if (elapsed >= 9) Strike(play, hazard, 7, 14, 5);
                break;
            case TESS_CREATURE_LAST_LANTERN: {
                // Keep the warning at the extinguished lamp even if the Wolfos retreats.
                if (elapsed % 3 == 0) {
                    point.y += 4.0f;
                    for (int i = 0; i < 8; ++i) {
                        Mark(play, Along(point, static_cast<s16>(i * 0x2000), hazard.radiusLimit),
                             { 194, 106, 255, 255 });
                    }
                }
                if (elapsed == LastLanternWarning && SafeFloor(play, point, true) &&
                    OpenRadius(play, point, hazard.radiusLimit) == hazard.radiusLimit) {
                    Strike(play, hazard, hazard.radiusLimit, 18, 5, true);
                }
                break;
            }
            case TESS_CREATURE_LUMINOUS: {
                const s16 radius = std::min<s16>(hazard.radiusLimit, 14 + std::max(0, elapsed - 10) * 5);
                if (elapsed % 3 == 0) {
                    point.y += 5.0f;
                    for (int i = 0; i < 8; ++i) {
                        Mark(play, Along(point, static_cast<s16>(i * 0x2000), radius), { 255, 244, 151, 255 });
                    }
                }
                if (elapsed >= 10) Strike(play, hazard, radius, 24, 5);
                break;
            }
            case TESS_CREATURE_STEAMING:
            case TESS_CREATURE_EMBERCLAD:
            case TESS_CREATURE_RIMECLAD: {
                const bool fire = id == TESS_CREATURE_EMBERCLAD;
                const Color_RGBA8 color = fire ? Color_RGBA8{ 255, 127, 45, 255 }
                                             : id == TESS_CREATURE_STEAMING ? Color_RGBA8{ 220, 237, 238, 255 }
                                                                           : Color_RGBA8{ 133, 224, 255, 255 };
                if (elapsed % 5 == 0) {
                    if (fire) {
                        Vec3f velocity{ 0.0f, 0.6f, 0.0f };
                        Vec3f acceleration{};
                        EffectSsDFire_Spawn(play, &point, &velocity, &acceleration, 26, 3, 220, 4, 12);
                    } else if (id == TESS_CREATURE_STEAMING) {
                        Vec3f velocity{ 0.0f, 0.75f, 0.0f };
                        Vec3f acceleration{};
                        Color_RGBA8 mist{ 224, 236, 238, 145 };
                        Color_RGBA8 edge{ 160, 182, 196, 0 };
                        EffectSsDust_Spawn(play, 1, &point, &velocity, &acceleration, &mist, &edge, 95, 6, 12, 0);
                    }
                    point.y += 6.0f;
                    Mark(play, point, color);
                    for (int i = 0; i < 5; ++i) {
                        const s16 angle = static_cast<s16>(i * 0x3333 + elapsed * 0x180);
                        Mark(play, Along(point, angle, hazard.radiusLimit - 3.0f), color);
                    }
                }
                if (hazard.contactCooldown > 0) --hazard.contactCooldown;
                if (fire && elapsed >= 9 && hazard.contactCooldown == 0) Strike(play, hazard, hazard.radiusLimit, 17, 4);
                break;
            }
            case TESS_CREATURE_BRISTLING:
                if (elapsed == 0) DefenseSparks(play, actor, { 250, 190, 93, 255 });
                Strike(play, hazard, hazard.radiusLimit, 31, 2);
                break;
            case TESS_CREATURE_SECOND_BELL: {
                if (elapsed < 0) {
                    if (elapsed % 5 == 0) Mark(play, Along(point, elapsed * 0x1000, 24), { 255, 205, 100, 255 });
                    break;
                }
                const s16 radius = std::min<s16>(hazard.radiusLimit, 20 + 5 * elapsed);
                if (elapsed % 3 == 0) FloorTell(play, actor, point, radius);
                Strike(play, hazard, radius, 23, 3);
                break;
            }
            case TESS_CREATURE_BROKEN_TEETH:
                if (!Advance(play, hazard, 6.0f)) hazard.ticks = 0;
                else {
                    if (elapsed == 0) reinterpret_cast<EnWf*>(actor)->affixLowHealth = true;
                    if (elapsed == 0 || elapsed == 5) {
                        Fragment(play, hazard.point,
                                 { 6.0f * Math_SinS(hazard.yaw), -1.4f, 6.0f * Math_CosS(hazard.yaw) }, 11);
                    }
                    Mark(play, hazard.point, { 255, 219, 165, 255 });
                    Strike(play, hazard, 10, 18, 2);
                }
                break;
            case TESS_CREATURE_LONG_SHADOW:
                if (elapsed % 9 == 0) {
                    for (int i = 0; i <= 5; ++i) {
                        auto edge = Along(point, hazard.yaw, 22.0f * i);
                        edge.y += 3;
                        Mark(play, Along(edge, hazard.yaw - 0x4000, 15), { 146, 83, 221, 255 });
                        Mark(play, Along(edge, hazard.yaw + 0x4000, 15), { 146, 83, 221, 255 });
                    }
                }
                break;
            case TESS_CREATURE_SPLINTERS:
                if (elapsed < 5 && !Advance(play, hazard, 3.0f)) hazard.ticks = 0;
                else {
                    if (elapsed % 3 == 0) {
                        point.y += 9;
                        Mark(play, point, { 242, 165, 87, 255 });
                        Mark(play, Along(point, elapsed * 0x1600, 12), { 242, 165, 87, 255 });
                    }
                    if (elapsed >= 4) Strike(play, hazard, 17, 18, 2);
                }
                break;
            case TESS_CREATURE_BRIAR_PATCH:
                if (elapsed % 7 == 0) {
                    point.y += 7;
                    for (int i = 0; i < 5; ++i) {
                        const s16 angle = static_cast<s16>(i * 0x3333 + elapsed * 0x180);
                        Mark(play, Along(point, angle, hazard.radiusLimit - 4.0f),
                             { 131, 215, 68, 255 });
                    }
                }
                break;
            case TESS_CREATURE_OPEN_GRATE: {
                if (elapsed % 4 == 0) FloorTell(play, actor, point, 22.0f + elapsed);
                auto* player = GET_PLAYER(play);
                auto& feet = player->actor.world.pos;
                const float radius = std::min<float>(hazard.radiusLimit, 20 + 1.25f * elapsed);
                if (elapsed >= 5 && std::fabs(feet.y - point.y) < 24 &&
                    (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && !Player_InCsMode(play) &&
                    Math_Vec3f_DistXZ(&point, &feet) < radius) {
                    Actor_SetPlayerKnockbackSmallNoDamage(play, actor, 3.0f, hazard.yaw, 7.5f);
                    hazard.ticks = 0;
                }
                point.y += 5 + elapsed * 2;
                if (elapsed % 3 == 0) Mark(play, point, { 204, 244, 255, 255 });
                break;
            }
            case TESS_CREATURE_STONE_RAIN:
                if (elapsed % 6 == 0) FloorTell(play, actor, point, 17);
                if (elapsed >= 7 && elapsed < 18) {
                    point.y += (18 - elapsed) * 6;
                    if (elapsed == 13) Fragment(play, point, { 0, -6, 0 }, 25);
                    else if (elapsed % 2) Mark(play, point, { 224, 193, 156, 255 });
                }
                if (elapsed >= 18) Strike(play, hazard, 17, 28, 4);
                break;
            case TESS_CREATURE_RETURNING_SPARKS: {
                const bool advanced = Advance(play, hazard, 7.0f);
                if (!advanced || (!hazard.returning && !hazard.ticks)) {
                    if (hazard.returning) {
                        hazard.ticks = 0;
                        break;
                    }
                    hazard.returning = true;
                    hazard.yaw += 0x8000;
                    hazard.ticks = static_cast<s16>(elapsed + (advanced ? 1 : 0));
                }
                Mark(play, hazard.point, hazard.returning ? Color_RGBA8{ 255, 165, 100, 255 }
                                                        : Color_RGBA8{ 116, 220, 255, 255 });
                if (advanced || hazard.ticks) Strike(play, hazard, 11, 19, 3);
                break;
            }
            case TESS_CREATURE_CRACKED_FLOOR:
                if (elapsed % 3 == 0)
                    FloorTell(play, actor, point, std::min<float>(hazard.radiusLimit, 9.0f + 2.0f * elapsed));
                if (elapsed >= 3) Strike(play, hazard, std::min<s16>(hazard.radiusLimit, 15 + elapsed), 13, 4);
                break;
            default:
                break;
        }
    }
}

static f32 ResistMovementSlow(PlayState* play, const Actor* fighter, f32 speed) {
    const u8 id = FighterId(play, fighter);
    const int resistance = Tesseract_SafePassageResistance(play, id, fighter);
    const f32 adjusted = speed + (1.0f - speed) * (resistance * 0.01f);
    const int stability = Tesseract_HammersongResistance(play, id, fighter);
    return adjusted + (1.0f - adjusted) * (stability * 0.01f);
}

extern "C" f32 Tesseract_CreatureElementSpeed(PlayState* play, const Actor* fighter) {
    if (!current.affix || !InRoom(play, *current.room)) return 1.0f;
    const auto id = current.affix->id;
    if (id == TESS_CREATURE_FROSTBITTEN || id == TESS_CREATURE_BITTER_WIND ||
        IsThreadCast(id)) {
        const u8 recipient = FighterId(play, fighter);
        return recipient < TESS_RECRUIT_COUNT && play->gameplayFrames < current.frostSlowUntil[recipient]
                   ? ResistMovementSlow(play, fighter, 0.55f) : 1.0f;
    }
    if ((id != TESS_CREATURE_STEAMING && id != TESS_CREATURE_RIMECLAD) || !current.members[0].actor) return 1.0f;
    if (fighter == &GET_PLAYER(play)->actor && !(fighter->bgCheckFlags & BGCHECKFLAG_GROUND)) return 1.0f;
    for (const auto& hazard : current.hazards) {
        if (hazard.ticks <= 0 || hazard.elapsed < 4 || std::fabs(fighter->world.pos.y - hazard.point.y) > 12.0f) continue;
        const float x = fighter->world.pos.x - hazard.point.x;
        const float z = fighter->world.pos.z - hazard.point.z;
        if (x * x + z * z < hazard.radiusLimit * hazard.radiusLimit) {
            return ResistMovementSlow(play, fighter, id == TESS_CREATURE_RIMECLAD ? 0.48f : 0.59f);
        }
    }
    return 1.0f;
}

extern "C" f32 Tesseract_CreatureTerrainSpeed(PlayState* play, const Actor* fighter) {
    if (fighter && fighter->id == ACTOR_PLAYER && ShoreDepth(play, fighter) > 0.0f) {
        return ResistMovementSlow(play, fighter, 0.85f);
    }
    const auto id = Tesseract_CreatureAffix(current.members[0].actor);
    const auto& hazard = current.hazards[0];
    if (!hazard.ticks || hazard.elapsed < 4 ||
        (id != TESS_CREATURE_LONG_SHADOW && id != TESS_CREATURE_BRIAR_PATCH) ||
        !InRoom(play, *current.room) || std::fabs(fighter->world.pos.y - hazard.point.y) > 16.0f) {
        return Tesseract_CreatureElementSpeed(play, fighter);
    }
    const float x = fighter->world.pos.x - hazard.point.x;
    const float z = fighter->world.pos.z - hazard.point.z;
    if (id == TESS_CREATURE_BRIAR_PATCH) {
        return x * x + z * z < hazard.radiusLimit * hazard.radiusLimit
                   ? ResistMovementSlow(play, fighter, 0.20f) : 1.0f;
    }
    const float sinYaw = Math_SinS(hazard.yaw);
    const float cosYaw = Math_CosS(hazard.yaw);
    const float forward = x * sinYaw + z * cosYaw;
    const float across = x * cosYaw - z * sinYaw;
    return forward > 0 && forward < 110 && std::fabs(across) < 16
               ? ResistMovementSlow(play, fighter, 0.52f) : 1.0f;
}
