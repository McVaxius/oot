#pragma once

#include "Gear.h"
#include "Progression.h"
#include <string>

namespace TesseractGear {
enum Effect {
    None, Strength, Dexterity, Intelligence, Wisdom, Stamina, Armor, Stagger, FireWard, SpellWard, Interrupt,
    EffectCount, // Limit for the legacy signed rolls.
    MaxHealth = EffectCount, MaxMana, FireResistance, IceResistance, PoisonResistance,
    HammerStagger, ChargedDamage, ArrowRange, WaterDamage, FireDamage, IceDamage, LightDamage, ShadowDamage,
    ImpactArmor, SpellMitigation, WaterResistance, LightResistance, ShadowResistance, PhysicalArmor,
    SlowResistance, KnockbackResistance, LandingRecovery, BowRecovery, StillAim,
    WaterStagger, HazardFire, GuardChip, CastGuard, StepAim, SupportMovement, ProtectRecovery,
    RemedyReceived, RemedyDelivered, PoisonTickReduction, FullPowerPoisonTickReduction,
    LowHealthRemedy, LastAssignedRemedy, RevivedRemedy, GroundMovement, TargetedAim, SpellDamage, AttackManaCost, SlowRecovery,
    SupportManaCost, BasicCutDamage, GuardHitStagger, HeavyWindupPushback, WardingBellLightResistance, SafePassageMovementResistance,
    ReturningGuardStrength, CarefulReviveDefense, SecondWatchMana, CounterspellWardDefense, OpenPalmMana, SharedTorchDefense,
    SmallMercyCleanse = 66, RedoubtImpactArmor, ChargedMissRecovery,
    WaterTechniqueDamage = 69, OwnPotionHealing,
    RescueLineGripSlowSkip = 71,
    PostEvasionStagger = 72, IsolatedTargetAim, DispelWeaknessReveal,
    StingturnRecastDelay = 75, EarlyParryStrikeSpeed = 76, MarkedFocusManaReturn = 77, BreakwaterResistance = 78, SecondBreathCureRefund = 79, AnsweredCallWindup = 80,
    CleanSpringSlow = 81, SharedWellWardDuration = 82,
    LightReturnsSpellGuard = 83, DawnRelayPower = 84, StolenTimeWindup = 85, KeptVowGuardRecovery = 86,
    BurstStride = 87, MissedInterruptWindup = 88,
    RevealedHitDamage = 89, RangedRevealTime = 90, RipplingLineDamage = 91,
    TetherSlowReduction = 92, CircleGuardSpellWard = 93, GuardWindupResistance = 94, WardNeedleSpellResistance = 95,
    OverwatcherFollowup = 96, WatchfulFriendSpellWard = 97, IceEscapeProgress = 98,
    HollowGuardRecovery = 99, BrokenRhythmRecovery = 100, RuneplatedSpellWard = 101,
    WardensAnswerSpellWard = 102, OpeningCutDamage = 103,
    HammersongMovement = 104, ShelteredFlameDuration = 105, BorrowedShieldDuration = 106,
    HammerbeatRecovery = 107, LastSlagShockwave = 108,
    SplitGuardStagger = 109, SlowAndSureGuard = 110,
    RelayCleaveStagger = 111, TremorMailImpact = 112,
    RooksTradeHeal = 113, HeldSparkGuard = 114, BracedVolleyStagger = 115, CounterweightWindup = 116,
    SkysplitStagger = 117, DuellingMantleMitigation = 118, HearthGiftPoisonResistance = 119, PaleNotchWindup = 120,
    CityWallGuardDuration = 121, QuietLensRevive = 122, GuardbrandStagger = 123,
    BreachwornSpellDamage = 124, GroundShockStagger = 125, PriceOfArmorRecovery = 126, MeasuredStormMana = 127,
    EdgeKeeperDamage = 128, ForecasterPower = 129, HeldLineDisplacement = 130,
    MoonlitRecoveryCleanse = 131, StormBraceMagic = 132, CinderBankFireDamage = 133, SharedBreathMana = 134, ClearShotMana = 135,
    TemperedHeartSurvival = 136, QuietFeetStepSlow = 137, MovingMarkAim = 138, IronRepriseRecovery = 139,
    FocusedPivotStagger = 140, ShieldRelayStagger = 141, ForgeRhythmStagger = 142, TideguardWaterWard = 143,
    DuskThreadAim = 144, LeadFromFlankStagger = 145,
    LanternWatchShadowWard = 146, QuietPathRangedMitigation = 147,
    MendedShieldChip = 148, DeepAnchorShield = 149,
    WindstepFlight = 150, FirstThroughDamage = 151, TetherSalvePull = 152,
    WatchtowerProjectileGuard = 153, ForgeRingArmor = 154, AllEffectCount
};
enum class FightReward { Miniboss, Boss };
constexpr u16 BasicPrefixRules = 3;
constexpr u8 ShieldRelayBlockTicks = 12;
constexpr u8 ShieldRelayTicks = 30;
constexpr u8 ShieldRelayStaggerTicks = 4;
u8 UngroundedStagger(u8 fighter);
u32 WornShieldRelayCopy();
void InvalidateShieldRelayCopy(u32 copy);
constexpr u16 UncommonPrefixRules = 11;
constexpr u16 MagicPrefixRules = 17;
constexpr u16 ResourceDrawbackRules = 29;
constexpr u16 SpareStepRules = 40;
constexpr u32 NarrowLedgeWindow = 90;
constexpr s8 NarrowLedgeStaggerFrames = 4;
constexpr int SpareStepResistance = 30;
constexpr u8 ThirdCupCastCount = 3;
constexpr u16 ThirdCupManaRefund = 1;
constexpr u16 WatchtowerRules = 186;
constexpr u32 WatchtowerTicks = 48;
constexpr int WatchtowerPhysicalGuard = 4;
u32 WornWatchtowerCopy();
void InvalidateWatchtowerCopy(u32 copy);
constexpr u16 MeasuredStormManaRefund = 2;
u32 WornMeasuredStormCopy();
void InvalidateMeasuredStormCopy(u32 copy);
constexpr u8 CinderBankBonusDamage = 2;
u32 WornCinderBankCopy();
void InvalidateCinderBankCopy(u32 copy);
constexpr u8 QuietFeetSlowResistance = 50;
bool WornQuietFeet();
constexpr u32 ClearShotTicks = 30;
constexpr u16 ClearShotRefund = 2;
u32 WornClearShotCopy();
void InvalidateClearShotCopy(u32 copy);
bool WearsTemperedHeart(u8 fighter);
constexpr u32 SharedBreathWindow = 36;
constexpr u16 SharedBreathRefund = 2;
u32 WornSharedBreathCopy();
void InvalidateSharedBreathCopy(u32 copy);
constexpr u8 BorrowedCourageTicks = 100;
constexpr u8 WoundKnotTicks = 80;
constexpr s32 WoundKnotThreshold = 16;
constexpr s32 WoundKnotResistance = 25;
constexpr int WardingBellResistance = 30;
constexpr u8 WardingBellTicks = 90;
constexpr int SafePassageResistance = 25;
constexpr u8 SafePassageTicks = 80;
constexpr u32 ReturningGuardPairTicks = 90;
constexpr u32 ReturningGuardBoostTicks = 100;
constexpr int ReturningGuardRecoilReduction = 25;
constexpr u16 LegendarySupportRules = 56;
constexpr u8 CarefulReviveWardTicks = 80;
constexpr u16 SecondWatchManaRestore = 2;
constexpr u8 SharedTorchRevealFrames = 60;
constexpr u8 SharedTorchWardFrames = 65;
constexpr u16 OpenPalmManaRestore = 2;
constexpr u16 LegendaryRecoveryRules = 64;
constexpr u32 ForgeRingGuardTicks = 8;
constexpr u32 ForgeRingWindow = 180;
constexpr s32 ForgeRingBonus = 20;
u32 WornForgeRingCopy();
void InvalidateForgeRingCopy(u32 copy);
constexpr u32 RedoubtArmorFrames = 60;
constexpr s32 RedoubtArmorBonus = 20;
constexpr u32 CounterspellWardFrames = 100;
enum class BasicPrefix : u8 {
    Keen = 1, Heavy, Truepoint, Stalwart, Steadyhand, Quickdraw, Clearcast, Broadgrip, Taut, Balanced
};
enum class CommonPrefix : u8 {
    Tempered = 11, Whetstone, Farstrung, Flowing, Clearflame, Coldforged, Dawncut, Nightcut, Padded, Facetset
};
enum class UncommonPrefix : u8 {
    Needlewound = 21, Serrated, Longbite, Goblinwise, Rookguard, Sparkguard, Lowcenter, Fletched, Surechoke, Runners
};
enum class MagicPrefix : u8 {
    Guardbreakers = 31, Skysplit, Groundsplit = 33, Braidbound, Brightchannel, Riverchannel, Veilsunder = 37, Warmetal = 38, Ironroot,
    Runeplated = 40
};
constexpr int MagicChannelDamage = 3;
enum class CommonSuffix : u8 {
    StillMind = 11, Floodgate, Daybreak, LongDusk, IronRib, LevelTrail, FirmGround, SoftLanding, TrimFlight, SlowStep
};
enum class UncommonSuffix : u8 {
    PackedSatchel = 21, FreshBandage,
    PondReed = 24, Summit, SturdySole, AmberThread, TrimFletching, LightMantle, RestedHand
};
enum class PouchSuffix : u8 { RescueBow = 36, FirstAid = 37, LastRemedy = 52 };
constexpr int CommonPrefixDamage = 2;
constexpr u8 TemperedStagger = 6;
constexpr u8 SkysplitStaggerTicks = 6;
enum class ArtifactEffect : u8 {
    CanopyPin = 96, MountainFault, SolarAegis, ForgedHorizon, FifthNote,
    CanopyPath = 196, MoltenStep, TwinReflection, ForgeDoor, ReturningChime
};
struct Item {
    const char* name;
    u8 slot;
    u64 wearers;
    u8 effect;
    bool twoHanded;
};
struct Quote {
    u32 base, basePremium, affixPremium;
    u32 Total() const { return base + basePremium + affixPremium; }
};
extern const Item Catalog[TESS_GEAR_BASE_COUNT];
extern const char* const Tiers[7];
extern const char* const Effects[AllEffectCount];
extern const char* const Slots[TESS_GEAR_SLOT_COUNT];
bool Eligible(u8 fighter, u8 base);
bool Eligible(u8 fighter, const TesseractGearCopy& copy);
bool Recruited(u8 fighter);
const char* FighterName(u8 fighter);
int Count(u8 base);
int Tier(const TesseractGearCopy& copy);
const char* PrefixName(const TesseractGearCopy& copy);
const char* PrefixValue(const TesseractGearCopy& copy);
int PrefixTier(const TesseractGearCopy& copy);
Effect PrefixStat(const TesseractGearCopy& copy);
bool ValidPrefix(const TesseractGearCopy& copy, u8 prefix);
bool ValidSignedAffix(s64 effect);
bool ValidNamedDrawbackRoll(const TesseractGearCopy& copy, bool complete);
bool EquippedBasicPrefix(u8 fighter, BasicPrefix prefix);
bool EquippedCommonPrefix(u8 fighter, CommonPrefix prefix);
bool EquippedUncommonPrefix(u8 fighter, UncommonPrefix prefix);
bool EquippedMagicPrefix(u8 fighter, MagicPrefix prefix);
const char* SuffixName(const TesseractGearCopy& copy);
std::string SuffixValue(const TesseractGearCopy& copy, bool compact = false);
int SuffixTier(const TesseractGearCopy& copy);
Effect SuffixStat(const TesseractGearCopy& copy);
bool ValidSuffix(const TesseractGearCopy& copy, u8 suffix);
s32 SuffixBonus(u8 fighter, CommonSuffix suffix);
s32 SuffixBonus(u8 fighter, UncommonSuffix suffix);
s32 SuffixBonus(u8 fighter, PouchSuffix suffix);
s32 BonusHealth(u8 fighter);
s32 BonusMana(u8 fighter);
s32 TargetedAimPenalty(u8 fighter);
s32 SpellDamagePenalty(u8 fighter);
s32 WaterTechniquePenalty();
s32 AttackManaSurcharge(u8 fighter);
s32 BasicCutPenalty();
s32 GuardHitStaggerPercent();
s32 HeavyWindupPushbackPercent();
s32 PoisonTickResistance(u8 fighter);
u8 IncomingAffinity(const Actor& source, u8 hitEffect);
bool PurePhysicalContact(PlayState* play, const Collider& attack, const Actor& target, u8 hitEffect);
s32 WaterContactResistance(u8 fighter, const Actor& source);
s32 ImpactArmorBonus(u8 fighter, u8 hitEffect);
s32 SummitResistance(PlayState* play, u8 fighter, const Actor& target);
s32 ResistGearDamage(PlayState* play, u8 fighter, const Actor& target, const ColliderInfo& hit,
                     const TesseractFighterSheet& sheet, s32 damage, bool trackMixture = false);
const char* ArtifactName(const TesseractGearCopy& copy);
bool ValidArtifact(u8 base, u8 artifact);
bool EquippedArtifact(u8 fighter, ArtifactEffect effect);
const char* BasePower(u8 base);
std::string AffixValue(const TesseractGearCopy& copy, int index);
std::string Detail(const TesseractGearCopy& copy);
std::string Value(u32 value);
Quote SaleQuote(const TesseractGearCopy& copy, int merchant);
u32 BuyBase(u8 base);
bool Equip(u32 id, u8 fighter, u8 slot);
bool Unequip(u32 id);
bool Lock(u32 id);
bool Sell(u32 id, int merchant);
bool Buy(int listing, u32 discard);
int PendingSlots();
const TesseractGearCopy* PendingCopy(int index);
bool ResolvePending(int index, u32 discard, bool keep);
void OrdinaryDefeat(PlayState* play, u32 identity, u8 region);
void NamedDefeat(PlayState* play, u8 encounter, u8 region);
bool AwardFight(PlayState* play, FightReward source, u16 claim, u8 region);
bool AwardFinale();
void AwardRecruitGear(u8 fighter);
void EquipInheritedKits();
void PrepareOffers(PlayState* play, int merchant);
TesseractGearCopy* Find(u32 id);
TesseractGearCopy* Worn(u8 fighter, u8 slot);
bool WearsRanchCrook();
bool WearsGraveLantern();
u32 WornSpareStepCopy(u8 fighter);
TesseractGearCopy* WornThirdCup(u8 fighter);
u32 WornBorrowedCourageCopy(u8 fighter);
constexpr u16 MarkedFocusRules = 83;
constexpr u16 MarkedFocusRefund = 2;
constexpr u32 MarkedFocusRevealFrames = 80;
u32 WornMarkedFocusCopy(u8 fighter);
u32 WornWoundKnotCopy(u8 fighter);
constexpr u32 FaintlightFrames = 80;
u32 WornFaintlightCopy();
constexpr int LightReturnsResistancePercent = 25;
constexpr u8 LightReturnsTicks = 65;
u32 WornLightReturnsCopy();
constexpr u8 DawnRelayPowerShare = 4;
constexpr u32 DawnRelayFrames = 80;
u32 WornDawnRelayCopy();
constexpr float OathweightSpeed = 0.67f;
constexpr u8 OathweightRecoveryTicks = 6;
constexpr u32 LanternWatchFrames = 60;
constexpr u8 LanternWatchPoints = 25;
u32 WornLanternWatchCopy();
void ClearLanternWatch();
u32 WornVeilsunderCopy();
int WinterDoorBonus();
u8 WornFarLanternTicks();
u8 RushingWaterTicks(u8 fighter);
int GuardedThoughtBonus();
u32 WornOathweightCopy();
void ClearOathweight();
u32 WornDuskThreadCopy();
void ClearDuskThread();
constexpr int KeptVowRecoveryTicks = 8;
constexpr u8 KeptVowActiveTicks = 60;
u32 WornKeptVowCopy();
void ClearKeptVow();
constexpr u8 GuardDrawbackTicks = 6;
u32 WornHollowGuardCopy();
u32 WornBrokenRhythmCopy();
void ClearGuardDrawbacks();
constexpr u8 RuneplatedTicks = 40;
constexpr int RuneplatedResistancePercent = 20;
u32 WornRuneplatedCopy();
void ClearRuneplated();
constexpr u8 HammersongTicks = 60;
constexpr int HammersongPercent = 25;
u32 WornHammersongCopy();
u32 WornHammerbeatCopy();
u32 WornSplitGuardCopy();
u32 WornMendedShieldCopy();
void ClearMendedShield();
u32 WornSlowAndSureCopy();
void ClearSlowAndSure();
u32 WornRelayCleaveCopy();
void ClearRelayCleave();
constexpr u8 FirstThroughWindow = 60;
constexpr u8 FirstThroughDebits = 2;
constexpr u8 FirstThroughBonus = 2;
u32 WornFirstThroughCopy();
void ClearFirstThrough();
u32 WornTremorMailCopy();
void ClearTremorMail();
s32 TremorMailArmor();
u32 WornRooksTradeCopy();
void ClearRooksTrade();
u32 WornHeldSparkCopy();
void ClearHeldSpark();
u32 WornLastSlagCopy();
constexpr u32 IronRepriseWindow = 90;
constexpr s16 IronRepriseTicks = 8;
u32 WornIronRepriseCopy();
constexpr u8 WardensAnswerTicks = 60;
constexpr int WardensAnswerResistancePercent = 20;
u32 WornWardensAnswerCopy();
void ClearWardensAnswer();
constexpr u8 BorrowedShieldTicks = 20;
u32 WornBorrowedShieldCopy();
constexpr u32 CityWallWindow = 120;
constexpr int CityWallGuardTicks = 12;
u32 WornCityWallCopy();
constexpr u32 BreachwornTicks = 60;
constexpr int BreachwornExtraDamage = 2;
u32 WornBreachwornCopy();
void ClearBreachworn(u32 copy);
constexpr u8 PriceOfArmorTicks = 20;
constexpr u8 PriceOfArmorSpeedPenalty = 30;
u32 WornPriceOfArmorCopy();
void ClearPriceOfArmor(u32 copy);
constexpr int HeldLineReduction = 25;
bool WornHeldLine();
u32 WornOpeningCutCopy();
constexpr u16 DuellingMantleRules = 126;
constexpr int DuellingMantlePercent = 25;
u32 WornDuellingMantleCopy();
void ClearDuellingMantle(u32 copy);
u32 WornCounterweightCopy();
void ClearCounterweight(u32 copy);
u32 WornStormBraceCopy();
void ClearStormBrace(u32 copy);
constexpr u8 TideguardWaterResistance = 20;
constexpr u8 TideguardTicks = 60;
u32 WornTideguardCopy();
void ClearTideguard(u32 copy);
void ClearForgeBreak();
s32 EmptyHallAimBonus();
bool WornWardingBell(u8 fighter);
bool WornSafePassage();
constexpr int AnsweredCallWindupReduction = 3;
constexpr u8 AnsweredCallActiveTicks = 120;
u32 WornAnsweredCallCopy();
void InvalidateAnsweredCallCopy(u32 copy);
constexpr int CrazegripTicks = 4;
constexpr u8 OverhungTicks = 2;
u32 WornOverhungCopy();
u32 WornCrazegripCopy();
void ClearCrazegrip();
constexpr s8 StolenTimeTicks = 3;
u32 WornDeepAnchorCopy();
void ClearDeepAnchor();
u32 WornRipplingLineCopy();
void ClearRipplingLine();
constexpr u8 CircleGuardTicks = 60;
constexpr int CircleGuardResistancePercent = 20;
u32 WornCircleGuardCopy();
u32 WornGuardbrandCopy();
void ClearCircleGuard();
constexpr u8 WatchfulFriendTicks = 60;
constexpr int WatchfulFriendResistancePercent = 20;
u32 WornWatchfulFriendCopy();
u32 WornOverwatcherCopy();
u32 WornMovingMarkCopy();
void ClearMovingMark();
u32 WornFocusedPivotCopy();
void ClearFocusedPivot();
constexpr u8 LeadFromFlankWindow = 45;
constexpr u8 LeadFromFlankStaggerTicks = 6;
u32 WornLeadFromFlankCopy();
void ClearLeadFromFlank();
u32 WornForgeRhythmCopy();
u32 WornBracedVolleyCopy();
u32 WornPaleNotchCopy();
void ClearOverwatcher();
u32 WornStolenTimeCopy();
void ClearStolenTime();
bool WornRescueLineGrip();
constexpr u8 QuietLensCastFrames = 8;
constexpr int QuietLensReviveHp = 4;
u32 WornQuietLensCopy(u8 fighter);
void InvalidateQuietLensCopy(u32 copy);
u32 WornReturningGuardCopy();
u32 WornNarrowLedgeCopy();
u32 WornCarefulReviverCopy();
u32 WornSecondWatchCopy();
u32 WornSharedTorchCopy();
u32 WornOpenPalmCopy();
constexpr u16 SharedWellRules = 88;
constexpr u8 SharedWellActiveTicks = 180;
constexpr int SharedWellWardTicks = 20;
u32 WornSharedWellCopy();
void InvalidateSharedWellCopy(u32 copy);
bool WornSmallMercy();
constexpr u16 TetherSalveRules = 185;
u32 WornTetherSalveCopy();
void ClearTetherSalveCopy(u32 copy);
constexpr u16 HearthGiftRules = 128;
constexpr u32 HearthGiftFrames = 120;
constexpr s32 HearthGiftResistance = 25;
u32 WornHearthGiftCopy();
void ClearHearthGiftCopy(u32 copy);
constexpr u16 CleanSpringRules = 88;
bool WornCleanSpring();
constexpr u16 SecondBreathRules = 86;
constexpr u16 SecondBreathManaRefund = 2;
bool WornSecondBreath();
u32 WornRedoubtCopy();
constexpr u32 WardNeedleFrames = 60;
constexpr int WardNeedleReduction = 25;
constexpr u8 WindstepExtraFlight = 2;
u32 WornWindstepCopy();
void ClearWindstep();
u32 WornWardNeedleCopy();
u32 WardNeedleContact(PlayState* play, const Collider* attack, const ColliderInfo* element);
void ClearWardNeedle();
void ClearWardNeedleTarget();
constexpr u8 StingturnRecastUpdates = 12;
bool WornStingturn();
constexpr u16 EarlyParryRules = 81;
constexpr f32 EarlyParrySwordRate = 1.25f;
u32 WornSkysplitCopy();
u32 WornEarlyParryCopy();
u32 WornEdgeKeeperCopy();
u32 WornForecasterCopy();
constexpr u32 QuietPathTicks = 60;
constexpr int QuietPathMitigationPercent = 25;
u32 WornQuietPathCopy();
u32 WornMoonlitRecoveryCopy();
u32 WornCounterspellBellCopy();
constexpr int BreakwaterResistancePercent = 30;
constexpr u8 BreakwaterTicks = 90;
u32 WornBreakwaterCopy(u8 fighter);
constexpr u8 ShelteredFlameTicks = 20;
u32 WornShelteredFlameCopy(u8 fighter);
void InvalidateShelteredFlameCopy(u32 copy);
const char* LastReward();
} // namespace TesseractGear
