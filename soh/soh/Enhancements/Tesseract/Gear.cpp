#include "Gear.hpp"
#include "Campaign.h"
#include "Companions.h"
#include "Encounters.h"
#include "GearSave.h"
#include "HeroCombat.h"
#include "Progression.h"
#include "Wallet.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Notification/Notification.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>

extern "C" {
#include "global.h"
extern PlayState* gPlayState;
}

namespace TesseractGear {
static_assert(TESS_RECRUIT_COUNT < 64);
constexpr u64 WearerBit(u8 fighter) {
    return u64{ 1 } << fighter;
}

enum WearerMask : u64 {
    Hero = WearerBit(TESS_RECRUIT_NONE),
    Rauru = WearerBit(TESS_RECRUIT_RAURU),
    Saria = WearerBit(TESS_RECRUIT_SARIA),
    Darunia = WearerBit(TESS_RECRUIT_DARUNIA),
    Ruto = WearerBit(TESS_RECRUIT_RUTO),
    Impa = WearerBit(TESS_RECRUIT_IMPA),
    Nabooru = WearerBit(TESS_RECRUIT_NABOORU),
    Navi = WearerBit(TESS_RECRUIT_NAVI),
    Sheik = WearerBit(TESS_RECRUIT_SHEIK),
    Biggoron = WearerBit(TESS_RECRUIT_BIGGORON),
    Malon = WearerBit(TESS_RECRUIT_MALON),
    Dampe = WearerBit(TESS_RECRUIT_DAMPE),
    All = (WearerBit(TESS_RECRUIT_COUNT) - 1) & ~WearerBit(TESS_RECRUIT_COUNTERPART)
};

// Shared accessories cover natural attacks and combat forms that cannot hold conventional gear.
constexpr u64 NewGuardWearers =
    WearerBit(TESS_RECRUIT_MIDO) | WearerBit(TESS_RECRUIT_DARUNIAS_SON) | WearerBit(TESS_RECRUIT_ROLLING_GORON) |
    WearerBit(TESS_RECRUIT_MEDIGORON) | WearerBit(TESS_RECRUIT_KING_ZORA) | WearerBit(TESS_RECRUIT_CARPENTER_BOSS) |
    WearerBit(TESS_RECRUIT_RESCUED_CARPENTER) | WearerBit(TESS_RECRUIT_TRAINING_GROUND_ATTENDANT) |
    WearerBit(TESS_RECRUIT_STALFOS_CHALLENGER) | WearerBit(TESS_RECRUIT_HYRULE_GUARD);
constexpr u64 NewInterruptWearers =
    WearerBit(TESS_RECRUIT_KNOW_IT_ALL_BROTHER) | WearerBit(TESS_RECRUIT_INGO) |
    WearerBit(TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR) | WearerBit(TESS_RECRUIT_CUCCO_LADY) |
    WearerBit(TESS_RECRUIT_GERUDO_GUARD) | WearerBit(TESS_RECRUIT_ARCHERY_ATTENDANT) |
    WearerBit(TESS_RECRUIT_SKULL_KID) | WearerBit(TESS_RECRUIT_BUSINESS_SCRUB) | WearerBit(TESS_RECRUIT_ZORA_COURIER);
constexpr u64 NewFocusWearers =
    WearerBit(TESS_RECRUIT_ZORA_SHOPKEEPER) | WearerBit(TESS_RECRUIT_GRANNY) | WearerBit(TESS_RECRUIT_LAKESIDE_SCIENTIST) |
    WearerBit(TESS_RECRUIT_FISHING_POND_OWNER) | WearerBit(TESS_RECRUIT_GURU_GURU) | WearerBit(TESS_RECRUIT_POE_COLLECTOR) |
    WearerBit(TESS_RECRUIT_WANDERING_POE);
constexpr u64 NewWardWearers =
    WearerBit(TESS_RECRUIT_FADO) | WearerBit(TESS_RECRUIT_DAMPE) | WearerBit(TESS_RECRUIT_HAPPY_MASK_SALESMAN) |
    WearerBit(TESS_RECRUIT_PIERRE) | WearerBit(TESS_RECRUIT_SKULLTULA_FAMILY) | WearerBit(TESS_RECRUIT_KAEPORA_GAEBORA);
constexpr u64 NewRanchWearers =
    WearerBit(TESS_RECRUIT_MALON) | WearerBit(TESS_RECRUIT_TALON) | WearerBit(TESS_RECRUIT_INGO) |
    WearerBit(TESS_RECRUIT_EPONA) | WearerBit(TESS_RECRUIT_RICHARD);
static_assert((NewGuardWearers | NewInterruptWearers | NewFocusWearers | NewWardWearers | NewRanchWearers) ==
              (All & ~(WearerBit(TESS_RECRUIT_MIDO) - 1)));

constexpr u64 NewHammerWearers = WearerBit(TESS_RECRUIT_DARUNIAS_SON) | WearerBit(TESS_RECRUIT_ROLLING_GORON) |
                                WearerBit(TESS_RECRUIT_MEDIGORON) | WearerBit(TESS_RECRUIT_CARPENTER_BOSS) |
                                WearerBit(TESS_RECRUIT_RESCUED_CARPENTER);
constexpr u64 NewSpearWearers = WearerBit(TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR) | WearerBit(TESS_RECRUIT_ZORA_SHOPKEEPER) |
                               WearerBit(TESS_RECRUIT_KING_ZORA) | WearerBit(TESS_RECRUIT_GERUDO_GUARD) |
                               WearerBit(TESS_RECRUIT_ZORA_COURIER) | WearerBit(TESS_RECRUIT_INGO);
constexpr u64 NewRodWearers = WearerBit(TESS_RECRUIT_GRANNY) | WearerBit(TESS_RECRUIT_LAKESIDE_SCIENTIST) |
                              WearerBit(TESS_RECRUIT_POE_COLLECTOR);
constexpr u64 NewShieldWearers = WearerBit(TESS_RECRUIT_MIDO) | WearerBit(TESS_RECRUIT_TALON);

const Item Catalog[TESS_GEAR_BASE_COUNT] = {
    { "None", TESS_MAIN_HAND, 0, None, false },
    { "Field Sword", TESS_MAIN_HAND, Hero | Impa | Nabooru, Strength, false },
    { "Scout Blade", TESS_MAIN_HAND, Hero | Saria | Impa | Sheik | WearerBit(TESS_RECRUIT_TRAINING_GROUND_ATTENDANT),
      Dexterity, false },
    { "Scout Bow", TESS_MAIN_HAND, Hero | Saria | WearerBit(TESS_RECRUIT_ARCHERY_ATTENDANT), Interrupt, true },
    { "Guard Hammer", TESS_MAIN_HAND, Hero | Darunia | Biggoron | NewHammerWearers, Stagger, false },
    { "Scout Spear", TESS_MAIN_HAND, Hero | Ruto | Malon | NewSpearWearers, Dexterity, false },
    { "Channeling Rod", TESS_MAIN_HAND, Rauru | NewRodWearers, Intelligence, false },
    { "Fairy Bow", TESS_MAIN_HAND, Saria, Interrupt, true },
    { "Forge Hammer", TESS_MAIN_HAND, Darunia, Stagger, true },
    { "Water Tether", TESS_MAIN_HAND, Ruto, Wisdom, false },
    { "Dune Scimitar", TESS_MAIN_HAND, Nabooru, Strength, false },
    { "Fairy Focus", TESS_MAIN_HAND, Navi, Intelligence, false },
    { "Needle Set", TESS_MAIN_HAND, Sheik, Interrupt, false },
    { "Forge Greatblade", TESS_MAIN_HAND, Biggoron, Strength, true },
    { "Trailkeeper Shield", TESS_OFF_HAND, Hero | Impa | Nabooru | NewShieldWearers, Armor, false },
    { "Kite Shield", TESS_OFF_HAND, Hero | Darunia | Nabooru | Biggoron, Armor, false },
    { "Reed Buckler", TESS_OFF_HAND, Hero | Ruto | Malon | Dampe, Dexterity, false },
    { "Parry Knife", TESS_OFF_HAND, Hero | Saria | Impa | Sheik, Interrupt, false },
    { "Prism Focus", TESS_OFF_HAND, Hero | Rauru | Ruto, Intelligence, false },
    { "Star Lens", TESS_OFF_HAND, Rauru | Navi, Wisdom, false },
    { "Spirit Mirror", TESS_OFF_HAND, Nabooru, SpellWard, false },
    { "Smoke Kit", TESS_OFF_HAND, Sheik, Dexterity, false },
    { "Traveler Hood", TESS_HEAD, Hero | Saria | Impa | Sheik | Malon, Dexterity, false },
    { "Forge Helm", TESS_HEAD, Hero | Darunia | Nabooru | Biggoron, Armor, false },
    { "Spirit Circlet", TESS_HEAD, Hero | Rauru | Ruto | Navi | Dampe, Wisdom, false },
    { "Field Coat", TESS_BODY, Hero | Saria | Impa | Sheik | Malon, Stamina, false },
    { "Forge Plate", TESS_BODY, Hero | Darunia | Nabooru | Biggoron, Armor, false },
    { "Ward Mantle", TESS_BODY, Hero | Rauru | Ruto | Impa | Navi | Dampe, SpellWard, false },
    { "Leather Wraps", TESS_HANDS, Hero | Saria | Impa | Sheik | Biggoron | Malon | Dampe, Strength, false },
    { "Focus Bands", TESS_HANDS, Hero | Rauru | Saria | Ruto | Navi | Dampe, Intelligence, false },
    { "Forge Gauntlets", TESS_HANDS, Hero | Darunia | Nabooru | Biggoron, Stagger, false },
    { "Trail Boots", TESS_FEET, Hero | Saria | Impa | Sheik | Malon, Dexterity, false },
    { "Surestep Greaves", TESS_FEET, Hero | Darunia | Nabooru | Biggoron, Armor, false },
    { "Reed Sandals", TESS_FEET, Hero | Rauru | Ruto | Malon | Dampe, Wisdom, false },
    { "Shadow Treads", TESS_FEET, Impa, Dexterity, false },
    { "Fairy Anklets", TESS_FEET, Navi, SpellWard, false },
    { "Thorn Guard", TESS_ACCESSORY_ONE, Hero | Darunia | Nabooru | Biggoron | NewGuardWearers, Stagger, false },
    { "Quicksilver Wrap", TESS_ACCESSORY_ONE, Hero | Saria | Ruto | Impa | Sheik | NewInterruptWearers, Interrupt, false },
    { "Stillwater Band", TESS_ACCESSORY_ONE, Hero | Rauru | Saria | Ruto | Navi | NewFocusWearers, Wisdom, false },
    { "Echo Pendant", TESS_ACCESSORY_ONE, Hero | Rauru | Saria | Impa | Nabooru | Navi | NewWardWearers, SpellWard, false },
    { "Ranch Bell", TESS_ACCESSORY_ONE, Hero | Saria | Impa | Dampe | NewRanchWearers, Stamina, false },
    { "Iron Knot", TESS_ACCESSORY_ONE, Hero | Darunia | Impa | Sheik | Dampe, Strength, false },
    { "Field Bead", TESS_ACCESSORY_ONE, All, Stamina, false },
    { "Ranch Crook", TESS_MAIN_HAND, Malon, Stagger, false },
    { "Grave Spade", TESS_MAIN_HAND, Dampe, Stagger, false },
    { "Grave Lantern", TESS_OFF_HAND, Dampe, SpellWard, false },
};
const char* const Tiers[] = { "Basic", "Common", "Uncommon", "Magic", "Rare", "Legendary", "Artifact" };
const char* const Effects[] = { "", "Strength", "Dexterity", "Intelligence", "Wisdom", "Stamina", "Armor",
                                "Guard break", "Fire resist", "Spell resist", "Interrupt", "Max HP", "Max mana",
                                "Fire resist", "Ice resist", "Poison resist", "Hammer stagger", "Charged damage",
                                 "Arrow range", "Water damage", "Fire damage", "Ice damage", "Light damage",
                                 "Shadow damage", "Impact armor", "Spell resist", "Water resist", "Light resist",
                                 "Shadow resist", "Armor", "Slow resist", "Push resist", "Landing pace",
                                  "Bow recovery", "Still aim", "Water push resist", "Hot-room Fire resist",
                                  "Guard chip resist", "Cast guard", "Step aim", "Support movement", "Protect recovery",
                                  "Lead remedy", "Rauru remedy", "Poison tick resist",
                                  "Full-Power Poison tick resist", "Low-HP Rauru remedy", "Last Rauru remedy", "Fresh revival remedy",
                                  "Ground movement", "Targeted aim", "Spell damage", "Attack mana cost",
                                  "Slow recovery", "Support mana cost", "Basic cutting damage", "Shield stagger",
                                  "Heavy windup pushback", "Ward recipient Light resistance", "Safe Passage movement resistance",
                                   "Returning Guard recoil", "Revive ward", "Ward recipient mana", "Counterspell ward", "Ward expiry mana",
                                   "Shared Torch ward", "Emergency Slow cleanse", "Redoubt impact armor",
                                   "Charged miss recovery", "Water technique damage", "Own potion healing",
                                   "Rescue Slow skip", "Post-evasion stagger", "Isolated target aim", "Dispel weakness reveal", "Cast recovery delay", "Basic strike speed", "Weakness spell mana", "Ward recipient elemental resistance", "Cure mana refund", "Rescue support windup",
                                   "Cure Slow shortening", "Healed ally ward duration", "Dispel ally spell resistance", "Light weakness Power share",
                                   "Post-Undertow cast delay", "Mirror Guard recovery",
                                   "Burst movement", "Missed interrupt delay",
                                   "Revealed damage", "Distant reveal", "Displaced tether damage", "Tether Slow reduction",
                                   "Counter spell ward", "Guard spell resist", "Foe spell resist",
                                   "Interrupted foe follow-up", "Protected ally spell ward", "Ice escape",
                                   "Spell block recovery", "Unused guard recovery", "Consecutive spell resist", "Spell counter ally ward",
                                   "Guard break follow-up", "Guard break stability", "Fire resist duration", "Individual ward duration",
                                   "Hammer recovery", "Stagger shockwave", "Next ally stagger", "Stationary block",
                                   "Greatblade stagger", "Counter impact",
                                   "Counter heal", "Brace projectile block", "Stationary shot stagger", "Hammer windup",
                                   "Anti-air stagger", "Focused dodge mitigation", "Cure ally Poison resistance", "Stalfos windup",
                                   "Guard duration", "Revive healing", "Spell stagger", "Guard break spell damage",
                                   "Ground-shock stagger", "Guard break movement", "Aegis mana refund", "Dodge follow-up damage", "Clean dodge Power",
                                   "Shield Stance pull resist", "Sidestep Slow cleanse", "Nayru Magic cost", "Banked Fire damage", "Recovery support ally mana", "Bow hit Mana refund",
                                   "Warded lethal spell protection", "Flank step Slow resist", "Moving target aim", "Missed heavy recovery", "Pivot stagger",
                                   "Protected ally stagger", "Alternating hammer stagger", "Wet-target guard Water resist", "Shadow flank aim",
                                   "Shared flank stagger", "Revealed cloak Shadow resistance", "Charge dodge ranged guard",
                                   "Recovered Brace chip", "Tether shield against knockback", "Needle flight", "Party melee damage",
                                   "Tether pull reduction", "Retargeted projectile guard", "Shield Stance ally armor" };
const char* const Slots[] = { "Main hand", "Off hand", "Head", "Body", "Hands", "Feet", "Accessory 1", "Accessory 2" };

enum AffixTier : u8 { Basic, Common, Uncommon, Magic, Rare, Legendary, Artifact };
enum class Stream : u32 {
    Quest = 2, Vendor, OrdinaryChance, OrdinaryItem, NamedChance, NamedItem, Miniboss, Boss, Finale,
    QuestBasicPrefix, VendorBasicPrefix, OrdinaryBasicPrefix,
    QuestBasicSuffix, VendorBasicSuffix, OrdinaryBasicSuffix,
    NamedCommonPrefix, QuestCommonPrefix, VendorCommonPrefix, OrdinaryCommonPrefix,
    NamedCommonSuffix, QuestCommonSuffix, VendorCommonSuffix, OrdinaryCommonSuffix,
    QuestUncommonPrefix, VendorUncommonPrefix, OrdinaryUncommonPrefix, NamedUncommonPrefix,
    MinibossUncommonPrefix, BossUncommonPrefix,
    QuestUncommonSuffix, VendorUncommonSuffix, OrdinaryUncommonSuffix, NamedUncommonSuffix,
    MinibossUncommonSuffix, BossUncommonSuffix,
    BossMagicPrefix,
    NamedPoisonSuffix = 38, QuestPoisonSuffix, MinibossPoisonSuffix, BossPoisonSuffix,
    BossPouchSuffix = 42, BossFirstAidSuffix = 43, BossIronrootPrefix = 44, BossSpareStepSuffix = 45, BossThirdCupSuffix = 46,
    BossWardingBellSuffix = 47, BossSafePassageSuffix = 48,
    BossBorrowedCourageSuffix = 49, BossWoundKnotSuffix = 50, BossReturningGuardSuffix = 51,
    BossCarefulReviverSuffix = 52, BossSecondWatchSuffix = 53, BossCounterspellBellSuffix = 55,
    BossSharedTorchSuffix = 56, BossOpenPalmSuffix = 57,
    BossSmallMercySuffix = 58, BossRedoubtSuffix = 59,
    BossRescueLineGripPrefix = 61,
    BossEmptyHallSuffix = 62, BossFaintlightPrefix = 63,
    BossStingturnPrefix = 64, BossEarlyParryPrefix = 65, BossMarkedFocusPrefix = 66, BossBreakwaterPrefix = 67, BossSecondBreathSuffix = 68, BossAnsweredCallSuffix = 69,
    FightCleanSpringSuffix = 70, BossSharedWellSuffix = 71, BossLightReturnsPrefix = 72, BossDawnRelayPrefix = 73,
    BossStolenTimeSuffix = 74, BossKeptVowSuffix = 75,
    BossOathweightPrefix = 76, BossCrazegripPrefix = 77,
    BossVeilsunderPrefix = 78, BossFarLanternSuffix = 79,
    BossRipplingLinePrefix = 80, BossRushingWaterSuffix = 81, BossCircleGuardPrefix = 82, BossGuardedThoughtSuffix = 83,
    BossWardNeedlePrefix = 84, BossOverwatcherPrefix = 85, BossWatchfulFriendSuffix = 86,
    BossWinterDoorSuffix = 87, BossHollowGuardPrefix = 88, BossBrokenRhythmSuffix = 89,
    BossRuneplatedPrefix = 90, BossWardensAnswerPrefix = 91, BossOpeningCutPrefix = 92, BossHammersongPrefix = 93,
    BossShelteredFlameSuffix = 94, BossBorrowedShieldSuffix = 95,
    BossHammerbeatPrefix = 96, BossLastSlagPrefix = 97,
    BossSplitGuardPrefix = 98, BossSlowAndSureSuffix = 99,
    BossRelayCleavePrefix = 100, BossTremorMailPrefix = 101,
    BossRooksTradeSuffix = 102, BossHeldSparkSuffix = 103, BossBracedVolleyPrefix = 104, BossCounterweightPrefix = 105,
    BossSkysplitPrefix = 106, BossDuellingMantlePrefix = 107, BossPaleNotchPrefix = 108,
    BossHearthGiftSuffix = 109, BossCityWallSuffix = 110, BossQuietLensPrefix = 111,
    BossGuardbrandPrefix = 112, BossMeasuredStormSuffix = 116, BossEdgeKeeperPrefix = 117, BossForecasterSuffix = 118,
    BossHeldLineSuffix = 119, BossMoonlitRecoverySuffix = 120, BossStormBracePrefix = 121, BossCinderBankSuffix = 122,
    BossSharedBreathSuffix = 123, BossClearShotPrefix = 124, BossTemperedHeartSuffix = 125, BossQuietFeetSuffix = 126,
    BossMovingMarkPrefix = 127, BossIronReprisePrefix = 128, BossFocusedPivotPrefix = 129,
    BossShieldRelayPrefix = 130, BossForgeRhythmPrefix = 131, BossTideguardPrefix = 132,
    BossDuskThreadPrefix = 133, BossLeadFromFlankPrefix = 134, BossPriceOfArmorSuffix = 135,
    BossBreachwornPrefix = 136, MinibossUngroundedPrefix = 137, BossLanternWatchSuffix = 138, BossQuietPathSuffix = 139,
    BossMendedShieldSuffix = 140, BossDeepAnchorPrefix = 141, BossWindstepPrefix = 142, BossFirstThroughPrefix = 143,
    BossTetherSalveSuffix = 144,
    BossWatchtowerSuffix = 145, BossForgeRingSuffix = 146
};
constexpr u16 DodgeRewardRules = 137;
constexpr u8 EdgeKeeperId = 67;
constexpr u8 ForecasterId = 57;
constexpr u16 QuietPathRules = 175;
constexpr u8 QuietPathId = 48;
constexpr u16 MoonlitRecoveryRules = 140;
constexpr u8 MoonlitRecoveryId = 65;
constexpr u16 CircleGuardRules = 100;
constexpr u8 CircleGuardId = 48;
constexpr u16 GuardbrandRules = 132;
constexpr u8 GuardbrandId = 79;
constexpr u16 OverwatcherRules = 102;
constexpr u8 OverwatcherId = 62;
constexpr u8 MarkedFocusId = 50;
constexpr u32 GearRules = 2;
constexpr u16 BreakwaterRules = 83;
constexpr u8 BreakwaterId = 70;
constexpr u16 ShelteredFlameRules = 113;
constexpr u8 ShelteredFlameId = 32;
constexpr u16 SkysplitRules = 125;
constexpr u8 SkysplitId = static_cast<u8>(MagicPrefix::Skysplit);
constexpr u8 EarlyParryId = 55;
constexpr u16 WardNeedleRules = 102;
constexpr u8 WardNeedleId = 47;
constexpr u16 WindstepRules = 181;
constexpr u8 WindstepId = 80;
constexpr u16 StingturnRules = 81;
constexpr u8 StingturnId = 54;
constexpr u16 EmptyHallRules = 78;
constexpr u8 EmptyHallId = 40;
constexpr u16 FaintlightRules = 78;
constexpr u8 FaintlightId = 58;
constexpr u8 LightReturnsId = 66;
constexpr u16 LightReturnsRules = 90;
constexpr u8 DawnRelayId = 71;
constexpr u16 DawnRelayRules = 90;
constexpr u16 BasicSuffixRules = 4;
constexpr u16 CommonPrefixRules = 7;
constexpr u16 CommonSuffixRules = 10;
constexpr u16 UncommonSuffixRules = 12;
constexpr u16 RemedySuffixRules = 13;
constexpr u16 PoisonSuffixRules = 18;
constexpr u16 PouchSuffixRules = 20;
constexpr u16 NamedDrawbackRules = 26;
constexpr u16 UncommonDrawbackRules = 27;
constexpr u16 FootwearDrawbackRules = 30;
constexpr u16 PittedRules = 33;
constexpr u16 RescueLineGripRules = 73;
constexpr u8 RescueLineGripId = 77;
constexpr u16 QuietLensRules = 131;
constexpr u8 QuietLensId = 78;
constexpr u16 StormBraceRules = 143;
constexpr u8 StormBraceId = 69;
constexpr u16 ClearShotRules = 149;
constexpr u8 ClearShotId = 49;
constexpr u16 ShieldRelayRules = 159;
constexpr u8 ShieldRelayId = 42;
constexpr u16 TideguardRules = 163;
constexpr u8 TideguardId = 59;
constexpr u16 MovingMarkRules = 155;
constexpr u8 MovingMarkId = 44;
constexpr u16 FocusedPivotRules = 158;
constexpr u8 FocusedPivotId = 60;
constexpr u16 ForgeRhythmRules = 161;
constexpr u8 ForgeRhythmId = 63;
constexpr u16 PriceOfArmorRules = 168;
constexpr u8 PriceOfArmorSuffix = 95;
constexpr u16 DuskThreadRules = 167;
constexpr u8 DuskThreadId = 64;
constexpr u16 LeadFromFlankRules = 166;
constexpr u8 LeadFromFlankId = 73;
constexpr u16 AimDrawbackRules = 36;
constexpr u16 CasterDrawbackRules = 38;
constexpr u8 WarpedPrefix = 82;
constexpr u8 ColdFingersSuffix = 83;
constexpr u8 DullcorePrefix = 84;
constexpr u8 ChokedChannelPrefix = 89;
constexpr u16 WeaponDrawbackRules = 43;
constexpr u8 BluntPrefix = 81;
constexpr u8 FlimsyPrefix = 85;
constexpr u16 HeavyDrawbackRules = 44;
constexpr u8 UnbracedPrefix = 86;
constexpr u8 OverhungPrefix = 87;
constexpr u8 UngroundedPrefix = 95;
constexpr u16 UngroundedRules = 171;
constexpr u16 OverhungRules = 141;
constexpr u16 RemedyTechniqueDrawbackRules = 70;
constexpr u8 QuenchedPrefix = 94;
constexpr u8 LateReliefSuffix = 92;
constexpr u16 NarrowLedgeRules = 74;
constexpr u8 NarrowLedgeSuffix = 93;
constexpr u16 StolenTimeRules = 92;
constexpr u8 StolenTimeSuffix = 94;
constexpr u16 FirstAidRules = 24;
constexpr int FacetsetResistance = 15;
constexpr int FirstNamedClaim = 64;
constexpr int FirstQuestClaim = 112;
constexpr int RanchCrookClaim = 120;
constexpr int GraveToolsClaim = 121;
static_assert(GraveToolsClaim < TESS_GEAR_FINALE_CLAIM);
constexpr int FixedPendingSlots = TESS_GEAR_CLAIMS * 2;
constexpr u16 WarmetalRules = 21;
constexpr u16 IronrootRules = 34;
constexpr u16 CombatMagicPrefixRules = 23;
constexpr int WarmetalArmor = 12;

struct PrefixEntry {
    const char* name;
    const char* value;
    Effect stat;
    u64 bases;
    AffixTier tier = Basic;
    u16 drawbacks = 0;
};

static_assert(TESS_GEAR_BASE_COUNT <= 64);
constexpr u64 BaseBit(u8 base) { return u64{1} << base; }

constexpr u64 BodyGear = BaseBit(TESS_FIELD_COAT) | BaseBit(TESS_FORGE_PLATE) | BaseBit(TESS_WARD_MANTLE);

constexpr u64 HeadGear =
    BaseBit(TESS_TRAVELER_HOOD) | BaseBit(TESS_FORGE_HELM) | BaseBit(TESS_SPIRIT_CIRCLET);

constexpr u64 Accessories =
    BaseBit(TESS_THORN_GUARD) | BaseBit(TESS_QUICKSILVER_WRAP) | BaseBit(TESS_STILLWATER_BAND) |
    BaseBit(TESS_ECHO_PENDANT) | BaseBit(TESS_RANCH_BELL) | BaseBit(TESS_IRON_KNOT) | BaseBit(TESS_FIELD_BEAD);
constexpr u64 ManaGear = BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_STAR_LENS) |
                          BaseBit(TESS_SPIRIT_CIRCLET) | BaseBit(TESS_WARD_MANTLE) |
                          BaseBit(TESS_STILLWATER_BAND) | BaseBit(TESS_ECHO_PENDANT) | BaseBit(TESS_FIELD_BEAD);
constexpr u64 ResistanceBases = BodyGear | Accessories | BaseBit(TESS_TRAILKEEPER_SHIELD) |
                                BaseBit(TESS_KITE_SHIELD) | BaseBit(TESS_REED_BUCKLER);

constexpr u64 SlowDrawbackBases = BodyGear | BaseBit(TESS_TRAVELER_HOOD) | BaseBit(TESS_FORGE_HELM) |
                                  BaseBit(TESS_SPIRIT_CIRCLET) | BaseBit(TESS_TRAIL_BOOTS) |
                                  BaseBit(TESS_SURESTEP_GREAVES) | BaseBit(TESS_REED_SANDALS) |
                                  BaseBit(TESS_SHADOW_TREADS) | BaseBit(TESS_FAIRY_ANKLETS);

constexpr u64 GroundFootGear =
    BaseBit(TESS_TRAIL_BOOTS) | BaseBit(TESS_SURESTEP_GREAVES) | BaseBit(TESS_REED_SANDALS);

constexpr u16 LanternWatchRules = 173;
constexpr u8 LanternWatchId = 56;
constexpr u16 RevealHoodRules = 96;
constexpr u8 VeilsunderId = static_cast<u8>(MagicPrefix::Veilsunder);
constexpr u8 WinterDoorId = 33;
constexpr u16 WinterDoorRules = 107;
constexpr u8 FarLanternId = 34;
constexpr u16 DeepAnchorRules = 178;
constexpr u8 DeepAnchorId = 65;
constexpr u16 RipplingLineRules = 98;
constexpr u8 RipplingLineId = 46;
constexpr u16 RushingWaterRules = 98;
constexpr u8 RushingWaterId = 39;
constexpr u16 GuardedThoughtRules = 100;
constexpr u8 GuardedThoughtId = 35;
constexpr u16 OathweightRules = 94;
constexpr u8 OathweightPrefix = 91;
constexpr u16 CrazegripRules = 94;
constexpr u8 CrazegripPrefix = 92;
constexpr u16 GuardDrawbackRules = 108;
constexpr u8 HollowGuardPrefix = 90;
constexpr u8 BrokenRhythmSuffix = 91;
constexpr u16 RuneplatedRules = 109;
constexpr u8 RuneplatedId = static_cast<u8>(MagicPrefix::Runeplated);
constexpr u16 HammersongRules = 111;
constexpr u8 HammersongId = 74;
constexpr u16 HammerbeatRules = 115;
constexpr u8 HammerbeatId = 45;
constexpr u16 LastSlagRules = 115;
constexpr u8 LastSlagId = 68;
constexpr u16 IronRepriseRules = 157;
constexpr u8 IronRepriseId = 72;
constexpr u16 GuardFollowupRules = 118;
constexpr u8 SplitGuardId = 51;
constexpr u8 SlowAndSureId = 60;
constexpr u8 MendedShieldId = 44;
constexpr u16 MendedShieldRules = 177;
constexpr u16 ForgeFollowupRules = 120;
constexpr u8 RelayCleaveId = 52;
constexpr u16 FirstThroughRules = 182;
constexpr u8 FirstThroughId = 43;
constexpr u8 TremorMailId = 56;
constexpr u16 ForgeDefenseRules = 122;
constexpr u8 RooksTradeId = 76;
constexpr u16 CounterweightRules = 124;
constexpr u8 CounterweightId = 57;
constexpr u16 BracedVolleyRules = 123;
constexpr u8 BracedVolleyId = 53;
constexpr u16 PaleNotchRules = 129;
constexpr u8 DuellingMantleId = 75;
constexpr u8 PaleNotchId = 76;
constexpr u8 HeldSparkId = 77;
constexpr u16 WardensAnswerRules = 109;
constexpr u8 WardensAnswerId = 61;
constexpr u16 OpeningCutRules = 111;
constexpr u8 OpeningCutId = 41;
constexpr u16 BreachwornRules = 169;
constexpr u8 BreachwornPrefix = 93;

struct NamedDrawback {
    u8 id;
    const char* name;
    const char* value;
    Effect effect;
    AffixTier tier;
    int points;
    u64 bases;
    u16 rules = NamedDrawbackRules;
    bool prefix = false;
};

constexpr NamedDrawback NamedDrawbacks[] = {
    { 83, "Leadbound", "Dexterity -1", Dexterity, Basic, 1, BaseBit(TESS_QUICKSILVER_WRAP),
      NamedDrawbackRules, true },
    { 85, "of the Poor Seal", "Poison resist -15%", PoisonResistance, Common, 15, ResistanceBases },
    { 86, "of the Broken Hearth", "Fire resist -15%", FireResistance, Common, 15, ResistanceBases },
    { 87, "of the Frost Crack", "Ice resist -15%", IceResistance, Common, 15, ResistanceBases },
    { 88, "of the Damp Wick", "Light resist -15%", LightResistance, Uncommon, 15, ResistanceBases,
      UncommonDrawbackRules },
    { 89, "of the Split Ward", "Spell resist -15%", SpellMitigation, Uncommon, 15, ResistanceBases,
      UncommonDrawbackRules },
    { 90, "of Heavy Stitches", "Slow resist -20%", SlowResistance, Uncommon, 20, SlowDrawbackBases,
      UncommonDrawbackRules },
    { 81, "of the Leaking Flask", "Max mana -4", MaxMana, Basic, 4, ManaGear, ResourceDrawbackRules },
    { 82, "of the Thin Coat", "Max HP -4", MaxHealth, Basic, 4, BodyGear | Accessories, ResourceDrawbackRules },
    { 84, "of the Sore Heel", "Ground movement -5%", GroundMovement, Basic, 5,
      GroundFootGear | BaseBit(TESS_SHADOW_TREADS), FootwearDrawbackRules },
    { 88, "Pitted", "Armor -15", PhysicalArmor, Uncommon, 15, HeadGear | BodyGear, PittedRules, true },
    { WarpedPrefix, "Warped", "Lead base aim -25%  Saria locked aim +200", TargetedAim, Basic, 25,
      BaseBit(TESS_SCOUT_BOW) | BaseBit(TESS_FAIRY_BOW), AimDrawbackRules, true },
    { ColdFingersSuffix, "of Cold Fingers", "Lead base aim -25%  Saria locked aim +200", TargetedAim, Basic, 25,
      BaseBit(TESS_LEATHER_WRAPS) | BaseBit(TESS_FOCUS_BANDS), AimDrawbackRules },
    { DullcorePrefix, "Dullcore", "Spell damage -1", SpellDamage, Basic, 1,
      BaseBit(TESS_CHANNELING_ROD) | BaseBit(TESS_FAIRY_FOCUS), CasterDrawbackRules, true },
    { ChokedChannelPrefix, "Choked Channel", "Attack mana +2", AttackManaCost, Uncommon, 2,
      BaseBit(TESS_PRISM_FOCUS), CasterDrawbackRules, true },
    { BluntPrefix, "Blunt", "Basic slice damage -1", BasicCutDamage, Basic, 1,
      BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE), WeaponDrawbackRules, true },
    { FlimsyPrefix, "Flimsy", "Guard recoil +25%  recovery speed -25%", GuardHitStagger, Common, 25,
      BaseBit(TESS_TRAILKEEPER_SHIELD) | BaseBit(TESS_KITE_SHIELD) | BaseBit(TESS_REED_BUCKLER), WeaponDrawbackRules, true },
    { UnbracedPrefix, "Unbraced", "Windup push +25%", HeavyWindupPushback, Common, 25,
      BaseBit(TESS_GUARD_HAMMER), HeavyDrawbackRules, true },
    { QuenchedPrefix, "Quenched", "Water technique damage -1", WaterTechniqueDamage, Magic, 1,
      BaseBit(TESS_WATER_TETHER), RemedyTechniqueDrawbackRules, true },
    { LateReliefSuffix, "of Late Relief", "Own Red/Blue potion HP -25%", OwnPotionHealing, Magic, 25,
      BaseBit(TESS_FIELD_COAT), RemedyTechniqueDrawbackRules },
    { NarrowLedgeSuffix, "of the Narrow Ledge", "Roll or hop: for 90f, the first enemy hit adds 4f to grounded stagger",
      PostEvasionStagger, Rare, NarrowLedgeStaggerFrames, BaseBit(TESS_FIELD_COAT), NarrowLedgeRules },
    { StolenTimeSuffix, "of Stolen Time", "Undertow hold: next Rescue Line or Water Guard takes 3 extra ticks",
      StolenTimeWindup, Rare, StolenTimeTicks, BaseBit(TESS_WATER_TETHER), StolenTimeRules },
    { OathweightPrefix, "Oathweight", "Shadow Pass and 6 ticks after: movement speed -33%",
      BurstStride, Rare, 33, BaseBit(TESS_SHADOW_TREADS), OathweightRules, true },
    { CrazegripPrefix, "Crazegrip", "Missed needle interrupt: next basic takes 4 extra ticks",
      MissedInterruptWindup, Rare, CrazegripTicks, BaseBit(TESS_NEEDLE_SET), CrazegripRules, true },
    { HollowGuardPrefix, "Hollow Guard", "Spell recoil +6t", HollowGuardRecovery, Magic, GuardDrawbackTicks,
      BaseBit(TESS_SPIRIT_MIRROR), GuardDrawbackRules, true },
    { BrokenRhythmSuffix, "of Broken Rhythm", "Unused guard +6t", BrokenRhythmRecovery, Magic, GuardDrawbackTicks,
      BaseBit(TESS_SPIRIT_MIRROR), GuardDrawbackRules },
    { OverhungPrefix, "Overhung", "Missed charged spin: +2 recovery ticks", ChargedMissRecovery, Common,
      OverhungTicks, BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE), OverhungRules, true },
    { PriceOfArmorSuffix, "of the Price of Armor", "After losing your shield: ground speed -30% for 20 active ticks",
      PriceOfArmorRecovery, Rare, PriceOfArmorSpeedPenalty, BaseBit(TESS_KITE_SHIELD), PriceOfArmorRules },
    { BreachwornPrefix, "Breachworn", "After losing your shield: spell hits deal +2 damage for 60 ticks",
      BreachwornSpellDamage, Rare, BreachwornExtraDamage, BaseBit(TESS_KITE_SHIELD), BreachwornRules, true },
    { UngroundedPrefix, "Ungrounded", "Ruto: a damaging ground shock staggers you for 6 ticks",
      GroundShockStagger, Uncommon, 6, BaseBit(TESS_REED_SANDALS), UngroundedRules, true },
};

static const NamedDrawback* FindNamedDrawback(u8 id, bool prefix) {
    for (const auto& drawback : NamedDrawbacks) {
        if (drawback.id == id && drawback.prefix == prefix) return &drawback;
    }
    return nullptr;
}

static bool ValidNamedDrawback(const TesseractGearCopy& copy, const NamedDrawback& drawback);
constexpr u64 FieldShields =
    BaseBit(TESS_TRAILKEEPER_SHIELD) | BaseBit(TESS_KITE_SHIELD) | BaseBit(TESS_REED_BUCKLER);

// The table index plus one is the saved equipment prefix ID.
constexpr PrefixEntry Prefixes[] = {
    { "Keen", "+1 slice damage", None,
      BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE) | BaseBit(TESS_DUNE_SCIMITAR) |
          BaseBit(TESS_FORGE_GREATBLADE) },
    { "Heavy", "+1 impact damage", None, BaseBit(TESS_GUARD_HAMMER) | BaseBit(TESS_FORGE_HAMMER) },
    { "Truepoint", "+1 thrust damage", None, BaseBit(TESS_SCOUT_SPEAR) },
    { "Stalwart", "Firmer phys guard", None,
      BaseBit(TESS_TRAILKEEPER_SHIELD) | BaseBit(TESS_KITE_SHIELD) | BaseBit(TESS_REED_BUCKLER) |
          BaseBit(TESS_SPIRIT_MIRROR) },
    { "Steadyhand", "Tighter Z bow aim", None, BaseBit(TESS_SCOUT_BOW) },
    { "Quickdraw", "Needle ready -1", None, BaseBit(TESS_NEEDLE_SET) },
    { "Clearcast", "Intelligence +1", Intelligence,
      BaseBit(TESS_CHANNELING_ROD) | BaseBit(TESS_FAIRY_FOCUS) | BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_STAR_LENS) },
    { "Broadgrip", "Stamina +1", Stamina,
      BaseBit(TESS_SCOUT_BOW) | BaseBit(TESS_FAIRY_BOW) | BaseBit(TESS_FORGE_HAMMER) | BaseBit(TESS_FORGE_GREATBLADE) },
    { "Taut", "Dexterity +1", Dexterity, BaseBit(TESS_SCOUT_BOW) | BaseBit(TESS_FAIRY_BOW) | BaseBit(TESS_WATER_TETHER) },
    { "Balanced", "Strength +1", Strength,
      BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE) | BaseBit(TESS_GUARD_HAMMER) |
          BaseBit(TESS_SCOUT_SPEAR) | BaseBit(TESS_DUNE_SCIMITAR) },
    { "Tempered", "Hammer stagger +6", HammerStagger, BaseBit(TESS_GUARD_HAMMER) | BaseBit(TESS_FORGE_HAMMER),
      Common, (1u << Stagger) | (1u << Interrupt) },
    { "Whetstone", "Charged damage +2", ChargedDamage, BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE),
      Common, 1u << Strength },
    { "Farstrung", "Longer bow reach", ArrowRange, BaseBit(TESS_SCOUT_BOW) | BaseBit(TESS_FAIRY_BOW), Common },
    { "Flowing", "Water damage +2", WaterDamage, BaseBit(TESS_WATER_TETHER), Common },
    { "Clearflame", "Fire arrow dmg +2", FireDamage, BaseBit(TESS_SCOUT_BOW), Common },
    { "Coldforged", "Ice arrow dmg +2", IceDamage, BaseBit(TESS_SCOUT_BOW), Common },
    { "Dawncut", "Light damage +2", LightDamage,
      BaseBit(TESS_SCOUT_BOW) | BaseBit(TESS_CHANNELING_ROD) | BaseBit(TESS_FAIRY_FOCUS), Common, 1u << Intelligence },
    { "Nightcut", "Shadow Pass dmg+2", ShadowDamage, BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE),
      Common, 1u << Strength },
    { "Padded", "Impact armor +20", ImpactArmor, BodyGear, Common, 1u << Armor },
    { "Facetset", "Spell resist +15", SpellWard,
      BaseBit(TESS_FAIRY_FOCUS) | BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_STAR_LENS) | BaseBit(TESS_WARD_MANTLE),
      Common, (1u << SpellWard) | (1u << FireWard) },
    { "Needlewound", "Cast stagger +6", None, BaseBit(TESS_NEEDLE_SET), Uncommon, (1u << Stagger) | (1u << Interrupt) },
    { "Serrated", "Open guard dmg +2", None, BaseBit(TESS_FIELD_SWORD) | BaseBit(TESS_SCOUT_BLADE),
      Uncommon, 1u << Strength },
    { "Longbite", "Tip thrust dmg +2", None, BaseBit(TESS_SCOUT_SPEAR), Uncommon, 1u << Strength },
    { "Goblinwise", "Retreat shot dmg +2", None, BaseBit(TESS_SCOUT_BOW), Uncommon },
    { "Rookguard", "Front shot guard +", None, FieldShields, Uncommon },
    { "Sparkguard", "First spell guard +", None, FieldShields, Uncommon },
    { "Lowcenter", "Less windup push", None, BaseBit(TESS_GUARD_HAMMER), Uncommon },
    { "Fletched", "Tighter settled aim", None, BaseBit(TESS_SCOUT_BOW), Uncommon, 1u << Dexterity },
    { "Surechoke", "Tighter volley grouping", None, BaseBit(TESS_SCOUT_BOW) | BaseBit(TESS_FAIRY_BOW),
      Uncommon, 1u << Dexterity },
    { "Runner's", "Quicker draw after stop", None, BaseBit(TESS_SCOUT_BOW), Uncommon },
    { "Guardbreaker's", "Heavy guard stagger +12 ticks", None,
      BaseBit(TESS_FORGE_HAMMER), Magic, 1u << Stagger },
    { "Skysplit", "Rising hit: airborne Stalfos stagger", SkysplitStagger,
      BaseBit(TESS_FIELD_SWORD), Magic },
    { "Groundsplit", "Ground-shock damage +2", None,
      BaseBit(TESS_FORGE_HAMMER), Magic, 1u << Stagger },
    { "Braidbound", "Tether follow-up window +30 ticks", None, BaseBit(TESS_WATER_TETHER), Magic, 1u << Wisdom },
    { "Brightchannel", "Single Light hit +3", LightDamage, BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_FAIRY_FOCUS),
      Magic, 1u << Intelligence },
    { "Riverchannel", "Area Water damage +3", WaterDamage, BaseBit(TESS_PRISM_FOCUS), Magic, 1u << Intelligence },
    { "Veilsunder", "Lead hits deal +1 while a cloak is revealed",
      RevealedHitDamage, BaseBit(TESS_TRAVELER_HOOD), Magic },
    { "Warmetal", "Armor +12 at full Power", None, BodyGear, Magic, 1u << Armor },
    { "Ironroot", "Slow resist +25% while guarding", None, BodyGear, Magic },
    { "Runeplated", "Repeat resist +20%", RuneplatedSpellWard, BaseBit(TESS_SPIRIT_MIRROR), Magic },
};
static_assert(ARRAY_COUNT(Prefixes) == RuneplatedId);

static const PrefixEntry* PrefixFor(u8 prefix) {
    static constexpr PrefixEntry guardbrand{
        "Guardbrand", "Paid spell staggers a riposte-marked foe", GuardbrandStagger,
        BaseBit(TESS_DUNE_SCIMITAR), Legendary,
    };
    if (prefix == GuardbrandId) return &guardbrand;
    static constexpr PrefixEntry duellingMantle{
        "Duelling Mantle", "Clean focused dodge: next hit from that foe -25%", DuellingMantleMitigation,
        BaseBit(TESS_FIELD_COAT), Legendary,
    };
    if (prefix == DuellingMantleId) return &duellingMantle;
    static constexpr PrefixEntry counterweight{
        "Counterweight", "After shove: shorter hammer windup", CounterweightWindup, BaseBit(TESS_GUARD_HAMMER), Rare,
    };
    if (prefix == CounterweightId) return &counterweight;
    static constexpr PrefixEntry edgeKeeper{
        "Edge Keeper", "Dodge then strike +2", EdgeKeeperDamage, BaseBit(TESS_FIELD_SWORD), Legendary,
    };
    if (prefix == EdgeKeeperId) return &edgeKeeper;
    static constexpr PrefixEntry quietLens{
        "Quiet Lens", "Revive within 8 ticks of breaking line of sight to a foe: +4 HP",
        QuietLensRevive, BaseBit(TESS_STAR_LENS), Legendary,
    };
    if (prefix == QuietLensId) return &quietLens;
    static constexpr PrefixEntry stormBrace{
        "Storm Brace", "Guard a heavy named claw: next Nayru's Love costs 4 less Magic",
        StormBraceMagic, BaseBit(TESS_KITE_SHIELD), Legendary,
    };
    if (prefix == StormBraceId) return &stormBrace;
    static constexpr PrefixEntry clearShot{
        "Clear Shot", "Reacquired bow hit: restores 2 Mana", ClearShotMana, BaseBit(TESS_SCOUT_BOW), Rare,
    };
    if (prefix == ClearShotId) return &clearShot;
    static constexpr PrefixEntry shieldRelay{
        "Shield Relay", "Early Shield Stance: ally stagger +4", ShieldRelayStagger, BaseBit(TESS_SPIRIT_MIRROR), Rare,
    };
    if (prefix == ShieldRelayId) return &shieldRelay;
    static constexpr PrefixEntry tideguard{
        "Tideguard", "Wet block: Water resist +20%", TideguardWaterWard, BaseBit(TESS_REED_BUCKLER), Rare,
    };
    if (prefix == TideguardId) return &tideguard;
    static constexpr PrefixEntry movingMark{
        "Moving Mark", "Moving hit: ally bow aim +192", MovingMarkAim, BaseBit(TESS_FAIRY_BOW), Rare,
    };
    if (prefix == MovingMarkId) return &movingMark;
    static constexpr PrefixEntry focusedPivot{
        "Focused Pivot", "Miss then turn: thrust stagger", FocusedPivotStagger, BaseBit(TESS_SCOUT_SPEAR), Rare,
    };
    if (prefix == FocusedPivotId) return &focusedPivot;
    static constexpr PrefixEntry forgeRhythm{
        "Forge Rhythm", "Alternating guard break and Counter Slam: up to 6 stagger ticks",
        ForgeRhythmStagger, BaseBit(TESS_FORGE_HAMMER), Legendary,
    };
    if (prefix == ForgeRhythmId) return &forgeRhythm;
    static constexpr PrefixEntry leadFromFlank{
        "Lead from the Flank", "Two allies flank: brief shared stagger", LeadFromFlankStagger,
        BaseBit(TESS_SCOUT_BLADE), Legendary,
    };
    if (prefix == LeadFromFlankId) return &leadFromFlank;
    static constexpr PrefixEntry duskThread{
        "Dusk Thread", "Shadow flank: ally bow aim +192", DuskThreadAim, BaseBit(TESS_SHADOW_TREADS), Legendary,
    };
    if (prefix == DuskThreadId) return &duskThread;
    static constexpr PrefixEntry bracedVolley{
        "Braced Volley", "Stationary Long Pin stagger +4 ticks", BracedVolleyStagger, BaseBit(TESS_FAIRY_BOW), Rare,
    };
    if (prefix == BracedVolleyId) return &bracedVolley;
    static constexpr PrefixEntry paleNotch{
        "Pale Notch", "Long Pin: slower Stalfos windup", PaleNotchWindup, BaseBit(TESS_FAIRY_BOW), Legendary,
    };
    if (prefix == PaleNotchId) return &paleNotch;
    static constexpr PrefixEntry openingCut{
        "Opening Cut", "Next hit +1", OpeningCutDamage, BaseBit(TESS_FORGE_HAMMER), Rare,
    };
    if (prefix == OpeningCutId) return &openingCut;
    static constexpr PrefixEntry hammersong{
        "Hammersong", "Ally steadied 60t", HammersongMovement, BaseBit(TESS_FORGE_HAMMER), Legendary,
    };
    if (prefix == HammersongId) return &hammersong;
    static constexpr PrefixEntry hammerbeat{
        "Hammerbeat", "Recovery -8 ticks", HammerbeatRecovery, BaseBit(TESS_FORGE_HAMMER), Rare,
    };
    if (prefix == HammerbeatId) return &hammerbeat;
    static constexpr PrefixEntry lastSlag{
        "Last Slag", "Low HP shockwave", LastSlagShockwave, BaseBit(TESS_FORGE_HAMMER), Legendary,
    };
    if (prefix == LastSlagId) return &lastSlag;
    static constexpr PrefixEntry ironReprise{
        "Iron Reprise", "Perfect Brace: missed heavy recovery -8 ticks",
        IronRepriseRecovery, BaseBit(TESS_FORGE_HAMMER), Legendary,
    };
    if (prefix == IronRepriseId) return &ironReprise;
    static constexpr PrefixEntry splitGuard{
        "Split Guard", "Ally stagger +6t", SplitGuardStagger, BaseBit(TESS_FORGE_HAMMER), Rare,
    };
    if (prefix == SplitGuardId) return &splitGuard;
    static constexpr PrefixEntry relayCleave{
        "Relay Cleave", "Stagger +4 ticks", RelayCleaveStagger, BaseBit(TESS_FORGE_GREATBLADE), Rare,
    };
    if (prefix == RelayCleaveId) return &relayCleave;
    static constexpr PrefixEntry firstThrough{
        "First Through", "Two guard opens: party melee +2", FirstThroughDamage, BaseBit(TESS_FORGE_GREATBLADE),
        Legendary,
    };
    if (prefix == FirstThroughId) return &firstThrough;
    static constexpr PrefixEntry tremorMail{
        "Tremor Mail", "Counter damage +1", TremorMailImpact, BaseBit(TESS_FORGE_PLATE), Rare,
    };
    if (prefix == TremorMailId) return &tremorMail;
    static constexpr PrefixEntry wardensAnswer{
        "Warden's Answer", "Ally resist +20%", WardensAnswerSpellWard, BaseBit(TESS_SPIRIT_MIRROR), Legendary,
    };
    if (prefix == WardensAnswerId) return &wardensAnswer;
    static constexpr PrefixEntry lightReturns{
        "Light Returns", "Rauru's dispel: nearest ally +25% spell resist for 65 field ticks",
        LightReturnsSpellGuard, BaseBit(TESS_PRISM_FOCUS), Legendary,
    };
    if (prefix == LightReturnsId) return &lightReturns;
    static constexpr PrefixEntry markedFocus{
        "Marked Focus", "Reveal hit: +2 MP",
        MarkedFocusManaReturn, BaseBit(TESS_FIELD_BEAD), Rare,
    };
    if (prefix == MarkedFocusId) return &markedFocus;
    static constexpr PrefixEntry breakwater{
        "Breakwater", "Absorbed fireball: ally Fire resist +30% for 90f",
        BreakwaterResistance, BaseBit(TESS_PRISM_FOCUS), Legendary,
    };
    if (prefix == BreakwaterId) return &breakwater;
    static constexpr PrefixEntry earlyParry{
        "Early Parry", "First timed guard: next basic sword +25% speed",
        EarlyParryStrikeSpeed, BaseBit(TESS_FIELD_SWORD), Rare,
    };
    if (prefix == EarlyParryId) return &earlyParry;
    static constexpr PrefixEntry wardNeedle{
        "Ward Needle", "Spell -25% for 60f",
        WardNeedleSpellResistance, BaseBit(TESS_NEEDLE_SET), Rare,
    };
    if (prefix == WardNeedleId) return &wardNeedle;
    static constexpr PrefixEntry windstep{
        "Windstep", "Smoke Feint clean dodge: next needle reaches farther",
        WindstepFlight, BaseBit(TESS_NEEDLE_SET), Rare,
    };
    if (prefix == WindstepId) return &windstep;
    static constexpr PrefixEntry stingturn{
        "Stingturn", "Needle interrupt: recast +12f",
        StingturnRecastDelay, BaseBit(TESS_NEEDLE_SET), Rare,
    };
    if (prefix == StingturnId) return &stingturn;
    static constexpr PrefixEntry faintlight{
        "Faintlight", "Rauru's dispel: reveal weakness for 80 frames", DispelWeaknessReveal, BaseBit(TESS_FIELD_BEAD), Rare,
    };
    if (prefix == FaintlightId) return &faintlight;
    static constexpr PrefixEntry dawnRelay{
        "Dawn Relay", "Navi's Light reveal: first ally Light hit within 80f gives Navi +4 Power",
        DawnRelayPower, BaseBit(TESS_STAR_LENS), Legendary,
    };
    if (prefix == DawnRelayId) return &dawnRelay;
    static constexpr PrefixEntry overwatcher{
        "Overwatcher's", "Ally follow-up +1", OverwatcherFollowup, BaseBit(TESS_QUICKSILVER_WRAP), Legendary,
    };
    if (prefix == OverwatcherId) return &overwatcher;
    static constexpr PrefixEntry circleGuard{
        "Circle Guard", "Counter +20% spell",
        CircleGuardSpellWard, BaseBit(TESS_SPIRIT_MIRROR), Rare,
    };
    if (prefix == CircleGuardId) return &circleGuard;
    static constexpr PrefixEntry ripplingLine{
        "Rippling Line", "Moved +1 Water 60f",
        RipplingLineDamage, BaseBit(TESS_WATER_TETHER), Rare,
    };
    if (prefix == RipplingLineId) return &ripplingLine;
    static constexpr PrefixEntry deepAnchor{
        "Deep Anchor", "Active tether: shields Ruto from one knockback hit",
        DeepAnchorShield, BaseBit(TESS_WATER_TETHER), Legendary,
    };
    if (prefix == DeepAnchorId) return &deepAnchor;
    static constexpr PrefixEntry rescueLineGrip{
        "Rescue Line's Grip", "Rescued ally: skip one brief Slow", RescueLineGripSlowSkip, BaseBit(TESS_WATER_TETHER), Legendary,
    };
    if (prefix == RescueLineGripId) return &rescueLineGrip;
    return prefix && prefix <= ARRAY_COUNT(Prefixes) && Prefixes[prefix - 1].name ? &Prefixes[prefix - 1] : nullptr;
}

const char* PrefixName(const TesseractGearCopy& copy) {
    if (const auto* drawback = FindNamedDrawback(copy.prefix, true)) return drawback->name;
    const auto* prefix = PrefixFor(copy.prefix);
    return prefix ? prefix->name : nullptr;
}

const char* PrefixValue(const TesseractGearCopy& copy) {
    if (const auto* drawback = FindNamedDrawback(copy.prefix, true)) return drawback->value;
    const auto* prefix = PrefixFor(copy.prefix);
    return prefix ? prefix->value : nullptr;
}

int PrefixTier(const TesseractGearCopy& copy) {
    if (copy.prefix == BreachwornPrefix) return Legendary;
    if (const auto* drawback = FindNamedDrawback(copy.prefix, true)) return drawback->tier;
    const auto* prefix = PrefixFor(copy.prefix);
    return prefix ? prefix->tier : Basic;
}

Effect PrefixStat(const TesseractGearCopy& copy) {
    if (const auto* drawback = FindNamedDrawback(copy.prefix, true)) return drawback->effect;
    const auto* prefix = PrefixFor(copy.prefix);
    return prefix ? prefix->stat : None;
}

static bool CommonBand(const TesseractGearCopy& copy) {
    // Basic sources can reach Common through their existing positive compensation.
    return copy.tier[0] == Common || (copy.tier[0] == Basic && copy.tier[1] == Common && copy.affix[1] > 0);
}

static bool UncommonBand(const TesseractGearCopy& copy) {
    if (std::find(std::begin(copy.tier), std::end(copy.tier), Artifact) != std::end(copy.tier)) return false;
    // Lower sources need a positive compensation in band.
    return copy.tier[0] >= Uncommon || (copy.affix[1] > 0 && copy.tier[1] >= Uncommon) ||
           (copy.affix[2] > 0 && copy.tier[2] >= Uncommon);
}

static bool HigherAffixBand(const TesseractGearCopy& copy, AffixTier tier) {
    if (copy.tier[0] >= tier) return true;
    for (size_t i = 1; i < ARRAY_COUNT(copy.affix) && copy.affix[i]; ++i) {
        if (copy.affix[i] > 0 && copy.tier[i] >= tier) return true;
    }
    return false;
}

bool ValidPrefix(const TesseractGearCopy& copy, u8 prefix) {
    if ((prefix == GuardbrandId || prefix == ForgeRhythmId || prefix == LeadFromFlankId) &&
        copy.tier[0] != Legendary) return false;
    if (prefix == StormBraceId && copy.tier[0] != Legendary) return false;
    if ((prefix == ClearShotId || prefix == MovingMarkId || prefix == FocusedPivotId) && copy.tier[0] != Rare) return false;
    if (prefix == DuskThreadId && copy.tier[0] != Legendary) return false;
    if (prefix == DuellingMantleId && copy.tier[0] != Legendary) return false;
    if (prefix == CounterweightId && copy.tier[0] != Rare) return false;
    if (prefix == ShieldRelayId && copy.tier[0] != Rare) return false;
    if ((prefix == TideguardId || prefix == WindstepId) && copy.tier[0] != Rare) return false;
    if (prefix == EdgeKeeperId && copy.tier[0] != Legendary) return false;
    if (prefix == QuietLensId && copy.tier[0] != Legendary) return false;
    if ((prefix == OpeningCutId || prefix == BracedVolleyId) && copy.tier[0] != Rare) return false;
    if (prefix == RuneplatedId || prefix == WardensAnswerId) {
        if (prefix == WardensAnswerId && copy.tier[0] != Legendary) return false;
        const auto stat = copy.affix[0];
        if (copy.affix[1] || copy.affix[2] ||
            (stat != Stamina && stat != Armor && stat != FireWard && stat != SpellWard)) return false;
    }
    if ((prefix == HammersongId || prefix == PaleNotchId) && copy.tier[0] != Legendary) return false;
    if ((prefix == HammerbeatId || prefix == SplitGuardId) && copy.tier[0] != Rare) return false;
    if ((prefix == LastSlagId || prefix == IronRepriseId) && copy.tier[0] != Legendary) return false;
    if (prefix == RelayCleaveId && copy.tier[0] != Rare) return false;
    if (prefix == FirstThroughId && copy.tier[0] != Legendary) return false;
    if (prefix == CircleGuardId && copy.tier[0] != Rare) return false;
    if (prefix == TremorMailId && (copy.tier[0] != Rare || copy.affix[0] != Armor || copy.affix[1] || copy.affix[2])) {
        return false;
    }
    if (prefix == RipplingLineId && copy.tier[0] != Rare) return false;
    if (prefix == DeepAnchorId && copy.tier[0] != Legendary) return false;
    if (prefix == VeilsunderId && copy.suffix && copy.affix[2]) return false;
    if (const auto* drawback = FindNamedDrawback(prefix, true)) return ValidNamedDrawback(copy, *drawback);
    const auto* entry = PrefixFor(prefix);
    if (!entry || !copy.id || !copy.affix[0] || copy.artifact ||
        copy.base >= TESS_GEAR_BASE_COUNT || !(entry->bases & BaseBit(copy.base))) {
        return false;
    }
    if (entry->tier == Basic) {
        return copy.tier[0] == Basic && (entry->stat == None ||
            std::find(std::begin(copy.affix), std::end(copy.affix), -entry->stat) == std::end(copy.affix));
    }
    if (entry->tier == Rare || entry->tier == Legendary) {
        if (!HigherAffixBand(copy, entry->tier) || (copy.suffix && copy.affix[2])) return false;
    } else if (entry->tier == Magic) {
        if (copy.tier[0] != Magic) return false;
    } else if (entry->tier == Uncommon ? !UncommonBand(copy) : !CommonBand(copy)) {
        return false;
    }
    return std::none_of(std::begin(copy.affix), std::end(copy.affix), [&](s8 effect) {
        return effect < 0 && effect > -16 && (entry->drawbacks & (1u << -effect));
    });
}

struct SuffixEntry {
    const char* name;
    Effect effect;
    u8 points;
    u16 drawbacks;
    u64 bases;
    AffixTier tier = Basic;
};

constexpr u64 HandGear =
    BaseBit(TESS_LEATHER_WRAPS) | BaseBit(TESS_FOCUS_BANDS) | BaseBit(TESS_FORGE_GAUNTLETS);

// The table index plus one is the saved suffix identity.
constexpr SuffixEntry Suffixes[] = {
    { "of the Long Road", MaxHealth, 4, 1u << Stamina, BodyGear | Accessories },
    { "of the Deep Cup", MaxMana, 4, 1u << Wisdom, ManaGear },
    { "of Strong Hands", Strength, 1, 1u << Strength,
      BaseBit(TESS_LEATHER_WRAPS) | BaseBit(TESS_FORGE_GAUNTLETS) },
    { "of Sure Feet", Dexterity, 1, 1u << Dexterity,
      BaseBit(TESS_TRAIL_BOOTS) | BaseBit(TESS_SURESTEP_GREAVES) | BaseBit(TESS_REED_SANDALS) |
          BaseBit(TESS_SHADOW_TREADS) | BaseBit(TESS_FAIRY_ANKLETS) },
    { "of Clear Thought", Intelligence, 1, (1u << Intelligence) | (1u << SpellWard),
      BaseBit(TESS_TRAVELER_HOOD) | BaseBit(TESS_FORGE_HELM) | BaseBit(TESS_SPIRIT_CIRCLET) | Accessories },
    { "of Quiet Study", Wisdom, 1, 1u << Wisdom, BaseBit(TESS_WARD_MANTLE) | Accessories },
    { "of Easy Breathing", Stamina, 1, 1u << Stamina,
      BaseBit(TESS_TRAVELER_HOOD) | BaseBit(TESS_SPIRIT_CIRCLET) | BaseBit(TESS_FIELD_COAT) |
          BaseBit(TESS_WARD_MANTLE) | BaseBit(TESS_LEATHER_WRAPS) | BaseBit(TESS_FOCUS_BANDS) |
          BaseBit(TESS_TRAIL_BOOTS) | BaseBit(TESS_REED_SANDALS) | BaseBit(TESS_SHADOW_TREADS) |
          BaseBit(TESS_FAIRY_ANKLETS) | BaseBit(TESS_QUICKSILVER_WRAP) | BaseBit(TESS_RANCH_BELL) |
          BaseBit(TESS_FIELD_BEAD) },
    { "of the Peat Fire", FireResistance, 15, (1u << FireWard) | (1u << SpellWard), ResistanceBases },
    { "of the Warm Hearth", IceResistance, 15, 1u << SpellWard, ResistanceBases },
    { "of Fresh Water", PoisonResistance, 15, 1u << Stamina, ResistanceBases },
    { "of the Still Mind", SpellMitigation, 15, (1u << SpellWard) | (1u << FireWard),
      Accessories | BaseBit(TESS_WARD_MANTLE) | BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_STAR_LENS) |
          BaseBit(TESS_SPIRIT_CIRCLET), Common },
    { "of the Floodgate", WaterResistance, 15, 1u << SpellWard, ResistanceBases | BaseBit(TESS_PRISM_FOCUS), Common },
    { "of Daybreak", LightResistance, 15, 1u << SpellWard, ResistanceBases, Common },
    { "of Long Dusk", ShadowResistance, 15, 1u << SpellWard, ResistanceBases, Common },
    { "of the Iron Rib", PhysicalArmor, 15, 1u << Armor, BaseBit(TESS_FIELD_COAT) | BaseBit(TESS_WARD_MANTLE), Common },
    { "of the Level Trail", SlowResistance, 20, 1u << Strength,
      GroundFootGear | BaseBit(TESS_SHADOW_TREADS) | BaseBit(TESS_FAIRY_ANKLETS) | Accessories, Common },
    { "of Firm Ground", KnockbackResistance, 30, 1u << Stamina, GroundFootGear, Common },
    { "of Soft Landing", LandingRecovery, 50, 1u << Stamina, GroundFootGear, Common },
    { "of Trim Flight", BowRecovery, 35, 1u << Dexterity, HandGear, Common },
    { "of the Slow Step", StillAim, 192, 1u << Dexterity, BaseBit(TESS_SCOUT_BOW), Common },
    { "of the Packed Satchel", RemedyReceived, 20, 0,
      BaseBit(TESS_QUICKSILVER_WRAP) | BaseBit(TESS_RANCH_BELL), Uncommon },
    { "of the Fresh Bandage", RemedyDelivered, 20, 0,
      BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_CHANNELING_ROD), Uncommon },
    { "of the Clean Spring", CleanSpringSlow, 0, 0, BaseBit(TESS_STILLWATER_BAND), Uncommon },
    { "of the Pond Reed", WaterStagger, 40, 1u << Stamina, GroundFootGear, Uncommon },
    { "of the Summit", HazardFire, 25, (1u << FireWard) | (1u << SpellWard), BodyGear, Uncommon },
    { "of the Sturdy Sole", GuardChip, 40, 1u << Armor, BaseBit(TESS_SURESTEP_GREAVES), Uncommon },
    { "of the Amber Thread", CastGuard, 30, (1u << Intelligence) | (1u << SpellWard),
      BaseBit(TESS_CHANNELING_ROD) | BaseBit(TESS_FAIRY_FOCUS) | BaseBit(TESS_PRISM_FOCUS) |
          BaseBit(TESS_STAR_LENS) | BaseBit(TESS_SPIRIT_CIRCLET) | BaseBit(TESS_WARD_MANTLE) |
          BaseBit(TESS_FOCUS_BANDS), Uncommon },
    { "of Trim Fletching", StepAim, 128, 1u << Dexterity, BaseBit(TESS_SCOUT_BOW), Uncommon },
    { "of the Light Mantle", SupportMovement, 2, 1u << Dexterity,
      BaseBit(TESS_CHANNELING_ROD) | BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_WARD_MANTLE) |
          BaseBit(TESS_REED_SANDALS), Uncommon },
    { "of the Rested Hand", ProtectRecovery, 8, 1u << Stamina,
      BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_STAR_LENS) | BaseBit(TESS_SPIRIT_CIRCLET) |
          BaseBit(TESS_WARD_MANTLE) | BaseBit(TESS_STILLWATER_BAND) | BaseBit(TESS_ECHO_PENDANT), Uncommon },
};
static_assert(ARRAY_COUNT(Suffixes) == static_cast<u8>(UncommonSuffix::RestedHand));

constexpr u8 CleanSpringId = 23;
constexpr u8 ClearBloodId = 31;
constexpr u8 HeldLineId = 38;
constexpr u16 HeldLineRules = 139;
constexpr u8 SpareStepId = 43;
constexpr u8 ThirdCupId = 45;
constexpr u16 ThirdCupRules = 41;
constexpr u8 LongVigilId = 47;
constexpr u16 RevivalArmorRules = 51;
constexpr u8 BorrowedCourageId = 53;
constexpr u8 WoundKnotId = 55;
constexpr u8 WardingBellId = 49;
constexpr u16 WardingBellRules = 46;
constexpr u8 SafePassageId = 46;
constexpr u16 SafePassageRules = 49;
constexpr u8 SharedWellId = 58;
constexpr u8 ReturningGuardId = 59;
constexpr u16 ReturningGuardRules = 54;
constexpr u8 CarefulReviverId = 61;
constexpr u8 SecondWatchId = 64;
constexpr u8 SharedTorchId = 67;
constexpr u8 OpenPalmId = 70;
constexpr u8 SecondBreathId = 41;
constexpr u8 WatchfulFriendId = 42;
constexpr u16 WatchfulFriendRules = 105;
constexpr u8 BorrowedShieldId = 51;
constexpr u16 BorrowedShieldRules = 113;
constexpr u8 CityWallId = 78;
constexpr u16 CityWallRules = 130;
constexpr u8 SmallMercyId = 71;
constexpr u8 TetherSalveId = 96;
constexpr u8 HearthGiftId = 75;
constexpr u8 AnsweredCallId = 80;
constexpr u16 AnsweredCallRules = 86;
constexpr u8 QuietFeetId = 54;
constexpr u16 QuietFeetRules = 153;
constexpr u8 CinderBankId = 50;
constexpr u16 CinderBankRules = 147;
constexpr u8 SharedBreathId = 79;
constexpr u16 SharedBreathRules = 148;
constexpr u8 TemperedHeartId = 63;
constexpr u16 TemperedHeartRules = 152;
constexpr u8 WatchtowerId = 62;
constexpr u8 MeasuredStormId = 74;
constexpr u16 MeasuredStormRules = 136;
constexpr u8 KeptVowId = 68;
constexpr u16 KeptVowRules = 92;
constexpr u8 ForgeRingId = 66;
constexpr u16 ForgeRingRules = 190;
constexpr u8 RedoubtId = 72;
constexpr u16 RevealWardRules = 61;
constexpr u8 CounterspellBellId = 69;
constexpr u16 CounterspellBellRules = 59;
constexpr SuffixEntry ShelteredFlame = {
    "of the Sheltered Flame", ShelteredFlameDuration, ShelteredFlameTicks, 0, BaseBit(TESS_FORGE_PLATE), Magic,
};
constexpr SuffixEntry HeldLine = {
    "of the Held Line", HeldLineDisplacement, HeldLineReduction, 0, BaseBit(TESS_KITE_SHIELD), Magic,
};
constexpr SuffixEntry RushingWater = {
    "of Rushing Water", TetherSlowReduction, 10, 0, BaseBit(TESS_REED_SANDALS), Magic,
};
constexpr SuffixEntry GuardedThought = {
    "of Guarded Thought", GuardWindupResistance, 25, 0, BaseBit(TESS_FORGE_GAUNTLETS), Magic,
};
constexpr SuffixEntry WinterDoor = {
    "of the Winter Door", IceEscapeProgress, 25, 0, BaseBit(TESS_LEATHER_WRAPS), Magic,
};
constexpr SuffixEntry LanternWatch = {
    "of the Lantern Watch", LanternWatchShadowWard, LanternWatchPoints, 0, BaseBit(TESS_TRAVELER_HOOD), Rare,
};
constexpr SuffixEntry FarLantern = {
    "of the Far Lantern", RangedRevealTime, 15, 0, BaseBit(TESS_TRAVELER_HOOD), Magic,
};
constexpr SuffixEntry EmptyHall = {
    "of the Empty Hall", IsolatedTargetAim, 128, 0, BaseBit(TESS_SCOUT_BOW), Magic,
};
constexpr SuffixEntry ClearBlood = {
    "of Clear Blood", PoisonTickReduction, 30, 1u << Stamina, BodyGear | Accessories, Magic,
};
constexpr SuffixEntry SpareStep = {
    "of the Spare Step", SlowRecovery, SpareStepResistance, 0,
    GroundFootGear | BaseBit(TESS_SHADOW_TREADS), Rare,
};
constexpr SuffixEntry ThirdCup = {
    "of the Third Cup", SupportManaCost, ThirdCupManaRefund, 0, BaseBit(TESS_PRISM_FOCUS), Rare,
};
constexpr SuffixEntry LongVigil = {
    "of the Long Vigil", FullPowerPoisonTickReduction, 30, 1u << Stamina, BodyGear | Accessories, Rare,
};
constexpr SuffixEntry BorrowedCourage = {
    "of Borrowed Courage", ProtectRecovery, 0, 0, BaseBit(TESS_PRISM_FOCUS) | BaseBit(TESS_STAR_LENS), Rare,
};
constexpr SuffixEntry WoundKnot = {
    "of the Wound Knot", PhysicalArmor, 0, 0, BodyGear, Rare,
};
constexpr SuffixEntry WardingBell = {
    "of the Warding Bell", WardingBellLightResistance, WardingBellResistance, 0, BaseBit(TESS_PRISM_FOCUS), Rare,
};
constexpr SuffixEntry SafePassage = {
    "of Safe Passage", SafePassageMovementResistance, SafePassageResistance, 0, BaseBit(TESS_WATER_TETHER), Rare,
};
constexpr SuffixEntry SharedWell = {
    "of the Shared Well", SharedWellWardDuration, SharedWellWardTicks, 0, BaseBit(TESS_FIELD_BEAD), Rare,
};
constexpr SuffixEntry ReturningGuard = {
    "of the Returning Guard", ReturningGuardStrength, ReturningGuardRecoilReduction, 0, FieldShields, Rare,
};
constexpr SuffixEntry CarefulReviver = {
    "of the Careful Reviver", CarefulReviveDefense, 0, 0, BaseBit(TESS_PRISM_FOCUS), Legendary,
};
constexpr SuffixEntry SecondWatch = {
    "of Second Watch", SecondWatchMana, 0, 0, BaseBit(TESS_PRISM_FOCUS), Legendary,
};
constexpr SuffixEntry CounterspellBell = {
    "of the Counterspell Bell", CounterspellWardDefense, 0, 0, BaseBit(TESS_NEEDLE_SET), Legendary,
};

constexpr SuffixEntry SharedTorch = {
    "of the Shared Torch", SharedTorchDefense, 0, 0, BaseBit(TESS_STAR_LENS), Legendary,
};
constexpr SuffixEntry OpenPalm = {
    "of the Open Palm", OpenPalmMana, 0, 0, BaseBit(TESS_PRISM_FOCUS), Legendary,
};
constexpr SuffixEntry WatchfulFriend = {
    "of the Watchful Friend", WatchfulFriendSpellWard, 0, 0, BaseBit(TESS_SPIRIT_MIRROR), Rare,
};
constexpr SuffixEntry SlowAndSure = {
    "of Slow and Sure", SlowAndSureGuard, 0, 0, BaseBit(TESS_SURESTEP_GREAVES), Rare,
};
constexpr SuffixEntry RooksTrade = {
    "of the Rook's Trade", RooksTradeHeal, 0, 0, BaseBit(TESS_FORGE_HAMMER), Legendary,
};
constexpr SuffixEntry HeldSpark = {
    "of the Held Spark", HeldSparkGuard, 0, 0, BaseBit(TESS_SURESTEP_GREAVES), Legendary,
};
constexpr SuffixEntry BorrowedShield = {
    "of the Borrowed Shield", BorrowedShieldDuration, 0, 0, BaseBit(TESS_KITE_SHIELD), Rare,
};
constexpr SuffixEntry SecondBreath = {
    "of the Second Breath", SecondBreathCureRefund, SecondBreathManaRefund, 0, BaseBit(TESS_FIELD_BEAD), Rare,
};
constexpr SuffixEntry TetherSalve = {
    "of the Tether Salve", TetherSalvePull, 0, 0, BaseBit(TESS_PRISM_FOCUS), Legendary,
};
constexpr SuffixEntry SmallMercy = {
    "of the Small Mercy", SmallMercyCleanse, 0, 0, BaseBit(TESS_PRISM_FOCUS), Legendary,
};
constexpr SuffixEntry CityWall = {
    "of the City Wall", CityWallGuardDuration, 0, 0, BaseBit(TESS_KITE_SHIELD), Legendary,
};
constexpr SuffixEntry HearthGift = {
    "of the Hearth Gift", HearthGiftPoisonResistance, 0, 0, BaseBit(TESS_SPIRIT_CIRCLET), Legendary,
};
constexpr SuffixEntry ForgeRing = {
    "of the Forge Ring", ForgeRingArmor, 0, 0, BaseBit(TESS_KITE_SHIELD), Legendary,
};
constexpr SuffixEntry Redoubt = {
    "of the Redoubt", RedoubtImpactArmor, 0, 0, BaseBit(TESS_KITE_SHIELD), Legendary,
};

constexpr SuffixEntry KeptVow = {
    "of the Kept Vow", KeptVowGuardRecovery, 0, 0, BaseBit(TESS_SPIRIT_MIRROR), Legendary,
};

constexpr SuffixEntry AnsweredCall = {
    "of the Answered Call", AnsweredCallWindup, 0, 0, BaseBit(TESS_WATER_TETHER), Legendary,
};

constexpr SuffixEntry RescueBow = {
    "of the Rescue Bow", LowHealthRemedy, 10, 0, BaseBit(TESS_CHANNELING_ROD) | BaseBit(TESS_PRISM_FOCUS), Magic,
};
constexpr SuffixEntry FirstAid = {
    "of First Aid", RevivedRemedy, 20, 0, BaseBit(TESS_PRISM_FOCUS), Magic,
};
constexpr SuffixEntry LastRemedy = {
    "of the Last Remedy", LastAssignedRemedy, 25, 0, BaseBit(TESS_PRISM_FOCUS), Rare,
};

constexpr SuffixEntry QuietPath = {
    "of the Quiet Path", QuietPathRangedMitigation, 0, 0, BaseBit(TESS_TRAIL_BOOTS), Rare,
};
constexpr SuffixEntry Forecaster = {
    "of the Forecaster", ForecasterPower, 0, 0, BaseBit(TESS_TRAIL_BOOTS), Rare,
};
constexpr SuffixEntry MoonlitRecovery = {
    "of Moonlit Recovery", MoonlitRecoveryCleanse, 0, 0, BaseBit(TESS_TRAIL_BOOTS), Legendary,
};

constexpr SuffixEntry Watchtower = {
    "of the Watchtower", WatchtowerProjectileGuard, 0, 0, BaseBit(TESS_STAR_LENS), Legendary,
};

constexpr SuffixEntry MeasuredStorm = {
    "of the Measured Storm", MeasuredStormMana, 0, 0, BaseBit(TESS_STAR_LENS), Legendary,
};

constexpr SuffixEntry CinderBank = {
    "of the Cinder Bank", CinderBankFireDamage, CinderBankBonusDamage, 0, BaseBit(TESS_PRISM_FOCUS), Rare,
};

constexpr SuffixEntry SharedBreath = {
    "of Shared Breath", SharedBreathMana, 0, 0, BaseBit(TESS_PRISM_FOCUS), Legendary,
};

constexpr SuffixEntry TemperedHeart = {
    "of the Tempered Heart", TemperedHeartSurvival, 0, 0, BaseBit(TESS_WARD_MANTLE), Legendary,
};

constexpr SuffixEntry QuietFeet = {
    "of Quiet Feet", QuietFeetStepSlow, QuietFeetSlowResistance, 0, BaseBit(TESS_SHADOW_TREADS), Rare,
};

constexpr SuffixEntry MendedShield = {
    "of the Mended Shield", MendedShieldChip, 1, 0, BaseBit(TESS_SURESTEP_GREAVES), Rare,
};

static const SuffixEntry* SuffixFor(u8 suffix) {
    if (suffix == MendedShieldId) return &MendedShield;
    if (suffix == TemperedHeartId) return &TemperedHeart;
    if (suffix == QuietFeetId) return &QuietFeet;
    if (suffix == SharedBreathId) return &SharedBreath;
    if (suffix == CinderBankId) return &CinderBank;
    if (suffix == QuietPathId) return &QuietPath;
    if (suffix == ForecasterId) return &Forecaster;
    if (suffix == MoonlitRecoveryId) return &MoonlitRecovery;
    if (suffix == WatchtowerId) return &Watchtower;
    if (suffix == MeasuredStormId) return &MeasuredStorm;
    if (suffix == ShelteredFlameId) return &ShelteredFlame;
    if (suffix == RushingWaterId) return &RushingWater;
    if (suffix == GuardedThoughtId) return &GuardedThought;
    if (suffix == WinterDoorId) return &WinterDoor;
    if (suffix == LanternWatchId) return &LanternWatch;
    if (suffix == FarLanternId) return &FarLantern;
    if (suffix == static_cast<u8>(PouchSuffix::RescueBow)) return &RescueBow;
    if (suffix == static_cast<u8>(PouchSuffix::FirstAid)) return &FirstAid;
    if (suffix == static_cast<u8>(PouchSuffix::LastRemedy)) return &LastRemedy;
    if (suffix == EmptyHallId) return &EmptyHall;
    if (suffix == ClearBloodId) return &ClearBlood;
    if (suffix == SpareStepId) return &SpareStep;
    if (suffix == ThirdCupId) return &ThirdCup;
    if (suffix == LongVigilId) return &LongVigil;
    if (suffix == BorrowedCourageId) return &BorrowedCourage;
    if (suffix == WoundKnotId) return &WoundKnot;
    if (suffix == WardingBellId) return &WardingBell;
    if (suffix == SafePassageId) return &SafePassage;
    if (suffix == SharedWellId) return &SharedWell;
    if (suffix == ReturningGuardId) return &ReturningGuard;
    if (suffix == CarefulReviverId) return &CarefulReviver;
    if (suffix == SecondWatchId) return &SecondWatch;
    if (suffix == SharedTorchId) return &SharedTorch;
    if (suffix == OpenPalmId) return &OpenPalm;
    if (suffix == SecondBreathId) return &SecondBreath;
    if (suffix == WatchfulFriendId) return &WatchfulFriend;
    if (suffix == SlowAndSureId) return &SlowAndSure;
    if (suffix == RooksTradeId) return &RooksTrade;
    if (suffix == HeldSparkId) return &HeldSpark;
    if (suffix == BorrowedShieldId) return &BorrowedShield;
    if (suffix == SmallMercyId) return &SmallMercy;
    if (suffix == TetherSalveId) return &TetherSalve;
    if (suffix == HearthGiftId) return &HearthGift;
    if (suffix == KeptVowId) return &KeptVow;
    if (suffix == AnsweredCallId) return &AnsweredCall;
    if (suffix == ForgeRingId) return &ForgeRing;
    if (suffix == RedoubtId) return &Redoubt;
    if (suffix == CityWallId) return &CityWall;
    if (suffix == HeldLineId) return &HeldLine;
    if (suffix == CounterspellBellId) return &CounterspellBell;
    if (!suffix || suffix > ARRAY_COUNT(Suffixes)) return nullptr;
    const auto& entry = Suffixes[suffix - 1];
    return entry.name ? &entry : nullptr;
}

const char* SuffixName(const TesseractGearCopy& copy) {
    if (const auto* drawback = FindNamedDrawback(copy.suffix, false)) return drawback->name;
    const auto* suffix = SuffixFor(copy.suffix);
    return suffix ? suffix->name : nullptr;
}

std::string SuffixValue(const TesseractGearCopy& copy, bool compact) {
    if (copy.suffix == MendedShieldId) {
        return compact ? "Recovered Brace chip -1" :
                         "If another Stalfos wounds Darunia during Brace and it ends while he is still staggered, "
                         "his next successful Brace after recovery takes 1 less chip damage.";
    }
    if (copy.suffix == MoonlitRecoveryId) {
        return compact ? "Sidestep clears Slow" :
                         "Cleanly sidestep a marked attack to clear your active timed Slow.";
    }
    if (copy.suffix == QuietPathId) {
        return compact ? "Clean charge dodge: next ranged hit -25%" :
                         "Cleanly dodge a spear charge. Your next ranged hit within 60 ticks deals 25% less damage.";
    }
    if (copy.suffix == ForecasterId) {
        return compact ? "Clean dodge +4 Power" : "Dodge a marked enemy's telegraphed attack without contact to gain 4 Power, up to 100.";
    }
    if (copy.suffix == ShelteredFlameId) {
        return compact ? "Breakwater +20t" :
                         "While worn, Fire resistance granted to you by an ally's Breakwater lasts 20 ticks longer.";
    }
    if (copy.suffix == RushingWaterId) {
        return compact ? "Tether -10 ticks" : "Enemy tethers slow you for 10 fewer ticks before Slow resistance.";
    }
    if (copy.suffix == GuardedThoughtId) {
        return compact ? "Windup resist +25%" :
                         "Nabooru gains 25% spell resistance while winding up a guard.";
    }
    if (copy.suffix == BrokenRhythmSuffix && !compact) {
        return "A guard that expires unused takes 6 extra ticks to recover.";
    }
    if (copy.suffix == WinterDoorId) {
        return compact ? "Ice escape +25%" :
                         "When an enemy hit freezes the lead, escape starts 25% complete.";
    }
    if (copy.suffix == LanternWatchId) {
        return compact ? "Reveal: Shadow resist +25%" :
                         "Break a hidden foe's cloak with a lock or Light Arrow for +25% Shadow resist for 60 ticks.";
    }
    if (copy.suffix == FarLanternId) {
        return compact ? "Far lock +15 ticks" :
                         "Locking onto a hidden foe from 120 units away or farther adds 15 ticks to its temporary reveal.";
    }
    if (const auto* drawback = FindNamedDrawback(copy.suffix, false)) return drawback->value;
    if (copy.suffix == CleanSpringId) {
        return compact ? "Other ally cured: half own Slow" :
                         "When Rauru's assigned remedy clears another ally's Slow, halve his remaining Slow.";
    }
    if (copy.suffix == SharedWellId) {
        const auto duration = std::to_string(SharedWellWardTicks);
        if (compact) return "Healed ally: ward +" + duration + " ticks";
        return "After Rauru heals an ally with an assigned Red Potion, his next paid ward lasts " + duration +
               " ticks longer for that ally. A different recipient spends the opportunity. It expires after " +
               std::to_string(SharedWellActiveTicks) + " active ticks.";
    }
    if (copy.suffix == EmptyHallId) {
        return compact ? "Better aim at lone named enemy" :
                         "Manual lock-on improves bow aim against a named enemy with no other active threat nearby.";
    }
    if (copy.suffix == TemperedHeartId) {
        return compact ? "While warded: survive a lethal heavy spell" :
                         "While a temporary ward is active, the first heavy spell that would down this companion "
                         "leaves them at 1 HP. Once per fight.";
    }
    if (copy.suffix == SharedBreathId) {
        const auto refund = std::to_string(SharedBreathRefund);
        return compact ? "Recover, then Spell Ward: nearby caster +" + refund + " MP" :
                         "After Rauru recovers from a damaging hit, his next paid Spell Ward within " +
                             std::to_string(SharedBreathWindow) + " field ticks restores up to " + refund +
                             " MP to one other nearby caster.";
    }
    if (copy.suffix == QuietFeetId) {
        return compact ? "First flank step: half Slow penalty" :
                         "Impa's first step toward the flank ignores half of the Slow movement penalty.";
    }
    if (copy.suffix == CinderBankId) {
        const auto damage = std::to_string(CinderBankBonusDamage);
        return compact ? "Warded Fire hit: next Light Shot +" + damage + " Fire" :
                         "When Rauru loses HP to a Fire hit while warded, his next Light Shot adds " +
                             damage + " Fire damage on a susceptible enemy.";
    }
    if (copy.suffix == WatchtowerId) {
        const auto amount = std::to_string(WatchtowerPhysicalGuard);
        return compact ? "New aim: guard " + amount + " projectile damage" :
                         "When a marked enemy changes its projectile aim to another ally, that ally can absorb up to " +
                             amount + " physical damage from the shot for " + std::to_string(WatchtowerTicks) +
                             " ticks. Keep Navi's lens equipped.";
    }
    if (copy.suffix == MeasuredStormId) {
        const auto amount = std::to_string(MeasuredStormManaRefund);
        return compact ? "Aegis: Fire then Ice +" + amount + " MP" :
                         "Navi's paid Fairy Aegis absorbs Fire, then Ice on a later update. "
                         "Restore up to " + amount + " MP once for that Aegis. Keep equipped.";
    }
    if (copy.suffix == ThirdCupId) return "Pay full mana. Every 3rd successful support refunds " + std::to_string(ThirdCupManaRefund) + " MP";
    if (copy.suffix == BorrowedCourageId) {
        if (compact) return "Revive: half stagger time";
        return "For " + std::to_string(BorrowedCourageTicks) +
               " ticks after revival, Darunia, Impa, Nabooru, " + FighterName(TESS_RECRUIT_SHEIK) +
               ", Biggoron and the counterpart recover from stagger faster";
    }
    if (copy.suffix == WoundKnotId) {
        if (compact) {
            return std::to_string(WoundKnotThreshold) + "+ HP hit: +" +
                   std::to_string(WoundKnotResistance) + "% armor";
        }
        return "Survive a hit for " + std::to_string(WoundKnotThreshold) + "+ HP: +" +
               std::to_string(WoundKnotResistance) + "% pure physical resist for " + std::to_string(WoundKnotTicks) + " ticks";
    }
    if (copy.suffix == WardingBellId) {
        return "After Spell Ward absorbs a hit, its recipient gains +" + std::to_string(WardingBellResistance) +
               "% Light resistance for " + std::to_string(WardingBellTicks) + " field ticks";
    }
    if (copy.suffix == KeptVowId && copy.prefix == WardensAnswerId && !compact) {
        return "Block with Sun Mirror. Next Mirror Guard or upgrade can start up to " +
               std::to_string(KeptVowRecoveryTicks) + " ticks early for " + std::to_string(KeptVowActiveTicks) + " ticks.";
    }
    if (copy.suffix == KeptVowId) {
        const auto ticks = std::to_string(KeptVowRecoveryTicks);
        if (compact) return "Guard up to -" + ticks + "f";
        return "When Sun Mirror blocks a hit, the wearer can start their next Mirror Guard or regular upgrade up to " +
               ticks + " ticks early. Spent at guard start. Expires after " +
               std::to_string(KeptVowActiveTicks) + " active ticks.";
    }
    if (copy.suffix == AnsweredCallId) {
        const auto reduction = std::to_string(AnsweredCallWindupReduction);
        if (compact) return "Rescue: support -" + reduction + " windup";
        return "Rescue Line moves an ally below half HP farther from a foe. The next Rescue Line or Water Guard "
               "starts up to " + reduction + " windup ticks faster. The bonus is spent when casting begins and expires after " +
               std::to_string(AnsweredCallActiveTicks) + " active ticks.";
    }
    if (copy.suffix == SafePassageId) {
        return "Rescue Line reduces the rescued ally's movement slowdowns by " +
               std::to_string(SafePassageResistance) + "% for " + std::to_string(SafePassageTicks) + " field ticks";
    }
    if (copy.suffix == CarefulReviverId) {
        const auto ticks = std::to_string(CarefulReviveWardTicks);
        if (compact) return "Revive ward " + ticks + "f";
        return "The first paid combat Revive each fight gives its ally an " + ticks +
               "-frame ward against one enemy attack";
    }
    if (copy.suffix == CounterspellBellId) {
        const auto frames = std::to_string(CounterspellWardFrames);
        if (compact) return "Cast ward " + frames + "f";
        if (Tesseract_ShowZeldaIdentity())
            return "Interrupt an Anubis cast with a Light Arrow. For " + frames +
                   " frames, its next fireball cannot hurt Zelda.";
        return "Interrupt an Anubis cast with a needle. For " + frames +
               " frames, its next fireball cannot hurt Sheik.";
    }
    if (copy.suffix == SharedTorchId) {
        if (compact) return "Weak hit: ward";
        return "Navi's " + std::to_string(SharedTorchRevealFrames) +
               "-frame weakness reveal: the first ally to hurt that foe with a matching arrow or companion hit " +
               "gains a " + std::to_string(SharedTorchWardFrames) + "-frame one-hit ward.";
    }
    if (copy.suffix == WatchfulFriendId) {
        return compact ? "Ally ward +20%" :
                         "Block for a nearby ally to give them +20% spell resistance for 60 field ticks.";
    }
    if (copy.suffix == SlowAndSureId) {
        return compact ? "Still Brace -1" :
                         "Stand still through a Stalfos sword windup. Brace takes 1 less damage from that attack, "
                         "to a minimum of 1.";
    }
    if (copy.suffix == RooksTradeId) {
        return compact ? "Counter heal +4" :
                         "Once per encounter, follow a landed Counter Slam with another party hit on that foe "
                         "within 60 ticks. Restore 4 HP to its last victim.";
    }
    if (copy.suffix == HeldSparkId) {
        return compact ? "Block 1 shot" :
                         "Fill Power with Brace. Your next Brace blocks one eligible projectile.";
    }
    if (copy.suffix == HeldLineId) {
        const auto amount = std::to_string(HeldLineReduction);
        return compact ? "Shield Stance pull resist +" + amount + "%" :
                         "Nabooru resists " + amount + "% of hostile pull while Shield Stance covers a nearby ally.";
    }
    if (copy.suffix == CityWallId) {
        const auto bonus = std::to_string(CityWallGuardTicks);
        if (compact) return "Shield burns: ally guard +" + bonus + "t";
        return "When a blocked fire attack burns Link's Deku Shield, nearby allies have " +
               std::to_string(CityWallWindow) + " ticks to start a guard that lasts " + bonus + " ticks longer.";
    }
    if (copy.suffix == BorrowedShieldId) {
        const auto ticks = std::to_string(BorrowedShieldTicks);
        if (compact) return "Timed guard +" + ticks + "t";
        return "A timed guard adds " + ticks + " ticks to one unused ward protecting only the lead. "
               "Once per ward. Keep this shield equipped from the ward's start.";
    }
    if (copy.suffix == SecondBreathId) {
        const auto mana = std::to_string(SecondBreathManaRefund);
        return compact ? "Small Mercy cure restores " + mana + " MP" :
                         "With Small Mercy equipped, Rauru's first successful Slow cure per encounter "
                         "restores up to " + mana + " MP.";
    }
    if (copy.suffix == TetherSalveId) {
        return compact ? "Shorter tether and pull" :
                         "Rauru's Red Potion shortens a companion's Winding Thread by up to 3 ticks and halves its next pull.";
    }
    if (copy.suffix == SmallMercyId) {
        return compact ? "First emergency heal clears Slow" :
                         "Rauru's first assigned Red Potion heal at half health or less in a named pack "
                         "clears the target's active Slow.";
    }
    if (copy.suffix == HearthGiftId) {
        const auto resistance = std::to_string(HearthGiftResistance);
        const auto frames = std::to_string(HearthGiftFrames);
        return compact ? "Cure: nearby ally +" + resistance + "% Poison resist" :
                         "When Rauru's Small Mercy clears an ally's active Slow, the nearest other ally "
                         "within reach gains +" + resistance + "% Poison resistance for " + frames + " field ticks.";
    }
    if (copy.suffix == ForgeRingId) {
        const auto armor = std::to_string(ForgeRingBonus);
        return compact ? "Heavy guard: stance armor +" + armor :
                         "Block heavy melee in the first " + std::to_string(ForgeRingGuardTicks) +
                             " ticks of Mirror Guard. Within " + std::to_string(ForgeRingWindow) +
                             " ticks, the next Shield Stance gives both nearby allies +" + armor +
                             " physical armor while active.";
    }
    if (copy.suffix == RedoubtId) {
        const auto amount = std::to_string(RedoubtArmorBonus);
        return compact ? "Shield Stance: +" + amount + " impact armor" :
                         "The first time Shield Stance stops hits on two different allies in a fight, Nabooru gains " +
                             amount + " impact armor for " + std::to_string(RedoubtArmorFrames) + " frames.";
    }
    if (copy.suffix == OpenPalmId) {
        const auto mana = std::to_string(OpenPalmManaRestore);
        if (compact) return "Ward expiry: +" + mana + " MP";
        return "A paid Ward or Spell Ward cast at half HP or less restores up to " + mana +
               " MP to its ally if the ward expires unused.";
    }
    if (copy.suffix == SecondWatchId) {
        const auto mana = std::to_string(SecondWatchManaRestore);
        if (compact) return "Ward ally +" + mana + " MP";
        return "Rauru's paid Ward or Spell Ward restores up to " + mana +
               " MP to the protected ally on the first spell it absorbs";
    }
    if (copy.suffix == ReturningGuardId) {
        const auto reduction = std::to_string(ReturningGuardRecoilReduction);
        if (compact) return "2 foes: -" + reduction + "% push";
        return "Block 2 different enemies within " + std::to_string(ReturningGuardPairTicks) +
               " frames. Later shield recoil is " + reduction + "% weaker for " +
               std::to_string(ReturningGuardBoostTicks) + " frames";
    }
    const auto* suffix = SuffixFor(copy.suffix);
    if (!suffix) return {};
    const bool percent = (suffix->tier == Common && suffix->effect != PhysicalArmor && suffix->effect != StillAim) ||
                         suffix->effect == WaterStagger || suffix->effect == HazardFire || suffix->effect == GuardChip ||
                         suffix->effect == CastGuard || suffix->effect == RemedyReceived ||
                         suffix->effect == RemedyDelivered || suffix->effect == PoisonTickReduction ||
                         suffix->effect == FullPowerPoisonTickReduction || suffix->effect == LowHealthRemedy ||
                         suffix->effect == LastAssignedRemedy || suffix->effect == RevivedRemedy ||
                         suffix->effect == SlowRecovery;
    const char* sign = suffix->effect == ProtectRecovery ? " -" : " +";
    return std::string(Effects[suffix->effect]) + sign + std::to_string(suffix->points) + (percent ? "%" : "");
}

int SuffixTier(const TesseractGearCopy& copy) {
    if (copy.suffix == PriceOfArmorSuffix) return Legendary;
    if (const auto* drawback = FindNamedDrawback(copy.suffix, false)) return drawback->tier;
    const auto* suffix = SuffixFor(copy.suffix);
    return suffix ? suffix->tier : Basic;
}

Effect SuffixStat(const TesseractGearCopy& copy) {
    if (const auto* drawback = FindNamedDrawback(copy.suffix, false)) return drawback->effect;
    const auto* suffix = SuffixFor(copy.suffix);
    return suffix ? suffix->effect : None;
}

bool ValidSuffix(const TesseractGearCopy& copy, u8 suffix) {
    if (suffix == TetherSalveId && copy.tier[0] != Legendary) return false;
    if ((suffix == SharedBreathId || suffix == TemperedHeartId) && copy.tier[0] != Legendary) return false;
    if (suffix == ForgeRingId && copy.tier[0] != Legendary) return false;
    if (suffix == LanternWatchId && copy.tier[0] != Rare) return false;
    if ((suffix == QuietFeetId || suffix == MendedShieldId) && copy.tier[0] != Rare) return false;
    if (suffix == CinderBankId && copy.tier[0] != Rare) return false;
    if ((suffix == MeasuredStormId || suffix == WatchtowerId) && copy.tier[0] != Legendary) return false;
    if ((suffix == ForecasterId || suffix == QuietPathId) && copy.tier[0] != Rare) return false;
    if (suffix == MoonlitRecoveryId && copy.tier[0] != Legendary) return false;
    if ((suffix == RooksTradeId || suffix == HeldSparkId || suffix == HearthGiftId || suffix == CityWallId) &&
        copy.tier[0] != Legendary) return false;
    if ((suffix == WatchfulFriendId || suffix == BorrowedShieldId || suffix == SlowAndSureId) &&
        copy.tier[0] != Rare) return false;
    if ((suffix == WinterDoorId || suffix == FarLanternId || suffix == RushingWaterId ||
         suffix == GuardedThoughtId || suffix == ShelteredFlameId || suffix == HeldLineId) &&
        copy.tier[0] != Magic) return false;
    if (const auto* drawback = FindNamedDrawback(suffix, false)) return ValidNamedDrawback(copy, *drawback);
    const auto* entry = SuffixFor(suffix);
    if (!entry || !copy.id || !copy.affix[0] || copy.artifact ||
        copy.base >= TESS_GEAR_BASE_COUNT || !(entry->bases & BaseBit(copy.base)) ||
        (copy.prefix && copy.affix[2])) {
        return false;
    }
    if (entry->tier == Basic ? copy.tier[0] != Basic :
        entry->tier == Common ? !CommonBand(copy) :
        entry->tier == Uncommon ? !UncommonBand(copy) : !HigherAffixBand(copy, entry->tier)) return false;
    return std::none_of(std::begin(copy.affix), std::end(copy.affix), [&](s8 effect) {
        return effect < 0 && effect > -16 && (entry->drawbacks & (1u << -effect));
    });
}

static std::array<int, 5> CompensationPool(u8 base) {
    return { Catalog[base].effect, Stamina, Armor, FireWard, SpellWard };
}

static bool CompensatesPenalty(Effect penalty, int benefit) {
    if (benefit == penalty || (penalty == MaxHealth && benefit == Stamina) ||
        (penalty == MaxMana && benefit == Wisdom)) return true;
    if (penalty == PhysicalArmor && (benefit == Armor || benefit == ImpactArmor)) return true;
    if (penalty == FireResistance && (benefit == FireWard || benefit == HazardFire)) return true;
    if ((penalty == FireResistance || penalty == IceResistance || penalty == LightResistance ||
         penalty == SpellMitigation) && (benefit == SpellWard || benefit == SpellMitigation)) return true;
    if (penalty == SlowResistance && benefit == Strength) return true;
    if (penalty == TargetedAim && (benefit == StillAim || benefit == StepAim)) return true;
    if (penalty == SpellDamage && benefit == LightDamage) return true;
    if (penalty == WaterTechniqueDamage && benefit == WaterDamage) return true;
    if (penalty == OwnPotionHealing && benefit == RemedyReceived) return true;
    return penalty == PoisonResistance &&
           (benefit == Stamina || benefit == PoisonTickReduction || benefit == FullPowerPoisonTickReduction);
}

static bool ValidNamedDrawback(const TesseractGearCopy& copy, const NamedDrawback& drawback) {
    if ((drawback.effect == PriceOfArmorRecovery || drawback.effect == BreachwornSpellDamage) &&
        (copy.tier[0] != Rare || copy.affix[2])) return false;
    if (drawback.effect == HollowGuardRecovery || drawback.effect == BrokenRhythmRecovery) {
        if (copy.tier[0] != Magic || copy.affix[2] || (copy.affix[1] != Stamina && copy.affix[1] != Armor) ||
            (drawback.prefix ? copy.suffix != 0 : copy.prefix != 0)) return false;
    }
    if (drawback.effect == StolenTimeWindup && (copy.tier[0] != Rare || copy.affix[2])) return false;
    if (drawback.effect == GroundShockStagger &&
        (copy.tier[0] != Uncommon || copy.tier[1] != Magic || copy.affix[1] <= 0 || copy.affix[2])) return false;
    if ((drawback.effect == BurstStride || drawback.effect == MissedInterruptWindup) &&
        (copy.tier[0] != Rare || copy.affix[2])) return false;
    if (!copy.id || !copy.base || copy.base >= TESS_GEAR_BASE_COUNT || copy.artifact ||
        !(drawback.bases & BaseBit(copy.base)) || copy.tier[0] > drawback.tier ||
        (copy.affix[2] && (drawback.prefix ? copy.suffix != 0 : copy.prefix != 0))) return false;
    const auto innate = Catalog[copy.base].effect;
    // A Forge base's two innate Armor points cannot offset Pitted. Rolled Armor still disqualifies it.
    if (CompensatesPenalty(drawback.effect, innate) &&
        !(drawback.effect == PhysicalArmor && innate == Armor)) return false;

    // Positive name rolls keep their original results, even if that leaves no legal drawback on this copy.
    const auto* prefix = PrefixFor(copy.prefix);
    if (prefix && CompensatesPenalty(drawback.effect, prefix->stat)) return false;
    const auto* suffix = SuffixFor(copy.suffix);
    if (suffix && CompensatesPenalty(drawback.effect, suffix->effect)) return false;

    const int final = copy.affix[2] ? 2 : copy.affix[1] ? 1 : 0;
    const int benefit = copy.affix[final];
    const auto pool = CompensationPool(copy.base);
    if (final == 0 || std::find(pool.begin(), pool.end(), benefit) == pool.end() ||
        CompensatesPenalty(drawback.effect, benefit)) return false;
    bool matched = false;
    int originalPenalty = innate;
    for (int i = 0; i < final; ++i) {
        if (copy.tier[i + 1] != copy.tier[i] + 1 || benefit == originalPenalty) return false;
        if (copy.tier[i] == drawback.tier && copy.affix[i] == -drawback.effect) {
            matched = true;
        } else if (copy.affix[i] != -originalPenalty) {
            return false;
        }
        originalPenalty = originalPenalty == Stamina ? Armor : Stamina;
    }
    return matched;
}

bool ValidSignedAffix(s64 effect) {
    return (effect != 0 && effect > -EffectCount && effect < EffectCount) ||
           effect == -MaxHealth || effect == -MaxMana ||
           (effect >= -PoisonResistance && effect <= -FireResistance) ||
           effect == -PhysicalArmor ||
           effect == -LightResistance || effect == -SpellMitigation || effect == -SlowResistance ||
           effect == -GroundMovement || effect == -TargetedAim || effect == -SpellDamage || effect == -AttackManaCost ||
           effect == -BasicCutDamage || effect == -GuardHitStagger || effect == -HeavyWindupPushback
           || effect == -WaterTechniqueDamage || effect == -OwnPotionHealing || effect == -PostEvasionStagger ||
           effect == -StolenTimeWindup ||
           effect == -BurstStride || effect == -MissedInterruptWindup ||
           effect == -HollowGuardRecovery || effect == -BrokenRhythmRecovery || effect == -ChargedMissRecovery ||
           effect == -PriceOfArmorRecovery || effect == -BreachwornSpellDamage || effect == -GroundShockStagger;
}

bool ValidNamedDrawbackRoll(const TesseractGearCopy& copy, bool complete) {
    const auto* prefix = FindNamedDrawback(copy.prefix, true);
    const auto* suffix = FindNamedDrawback(copy.suffix, false);
    if (prefix && suffix) return false;
    if (prefix || suffix) return complete && ValidNamedDrawback(copy, prefix ? *prefix : *suffix);
    return std::none_of(std::begin(copy.affix), std::end(copy.affix), [](s8 effect) { return effect <= -EffectCount; });
}

static const NamedDrawback* NamedDrawbackAt(const TesseractGearCopy& copy, int index) {
    const auto* drawback = FindNamedDrawback(copy.prefix, true);
    if (!drawback) drawback = FindNamedDrawback(copy.suffix, false);
    return drawback && drawback->tier == copy.tier[index] && copy.affix[index] == -drawback->effect ? drawback : nullptr;
}

struct ArtifactPair {
    u8 base;
    u8 prefixId;
    const char* prefix;
    const char* suffix;
};
// EP096-EP100 and ES096-ES100. Suffix IDs are stored with an offset of 100.
constexpr ArtifactPair Artifacts[] = {
    { TESS_FAIRY_BOW, 96, "Canopy Pin", "of the Canopy Path" },
    { TESS_FORGE_HAMMER, 97, "Mountain Fault", "of the Molten Step" },
    { TESS_SPIRIT_MIRROR, 98, "Solar Aegis", "of the Twin Reflection" },
    { TESS_FORGE_GREATBLADE, 99, "Forged Horizon", "of the Forge Door" },
    { TESS_ECHO_PENDANT, 100, "Echo of the Fifth Note", "of the Returning Chime" },
};

static const ArtifactPair* ArtifactsFor(u8 base) {
    const auto* result = std::find_if(std::begin(Artifacts), std::end(Artifacts),
                                      [base](const auto& pair) { return pair.base == base; });
    return result != std::end(Artifacts) ? result : nullptr;
}

bool ValidArtifact(u8 base, u8 artifact) {
    const auto* pair = ArtifactsFor(base);
    return pair && (artifact == pair->prefixId || artifact == pair->prefixId + 100);
}

const char* ArtifactName(const TesseractGearCopy& copy) {
    const auto* pair = ArtifactsFor(copy.base);
    if (pair && copy.artifact == pair->prefixId) return pair->prefix;
    if (pair && copy.artifact == pair->prefixId + 100) return pair->suffix;
    return nullptr;
}

static TesseractGearState& State() { return gSaveContext.ship.tesseract.gear; }
static std::string lastReward;
const char* LastReward() { return lastReward.c_str(); }

bool Eligible(u8 fighter, u8 base) {
    if (fighter >= TESS_RECRUIT_COUNT || base == 0 || base >= TESS_GEAR_BASE_COUNT) return false;
    if (fighter == TESS_RECRUIT_COUNTERPART) fighter = TESS_RECRUIT_NONE;
    return Catalog[base].wearers & WearerBit(fighter);
}
bool Eligible(u8 fighter, const TesseractGearCopy& copy) {
    if (copy.suffix == TemperedHeartId &&
        fighter != TESS_RECRUIT_RAURU && fighter != TESS_RECRUIT_RUTO && fighter != TESS_RECRUIT_IMPA) return false;
    if (copy.prefix == CounterweightId && fighter != TESS_RECRUIT_NONE) return false;
    if (copy.prefix == ShieldRelayId && fighter != TESS_RECRUIT_NABOORU) return false;
    if (copy.prefix == TideguardId && fighter != TESS_RECRUIT_NONE) return false;
    if (copy.prefix == LeadFromFlankId && fighter != TESS_RECRUIT_IMPA) return false;
    if ((copy.prefix == StormBraceId || copy.prefix == ClearShotId || copy.prefix == FocusedPivotId) &&
        fighter != TESS_RECRUIT_NONE) return false;
    if ((copy.prefix == EdgeKeeperId || copy.suffix == ForecasterId || copy.suffix == MoonlitRecoveryId ||
         copy.suffix == QuietPathId) &&
        fighter != TESS_RECRUIT_NONE) return false;
    if (copy.prefix == TremorMailId && fighter != TESS_RECRUIT_DARUNIA) return false;
    if (copy.prefix == UngroundedPrefix && fighter != TESS_RECRUIT_RUTO) return false;
    if ((copy.suffix == SlowAndSureId || copy.suffix == RooksTradeId || copy.suffix == HeldSparkId ||
         copy.suffix == MendedShieldId) &&
        fighter != TESS_RECRUIT_DARUNIA) return false;
    if (copy.suffix == WinterDoorId && fighter != TESS_RECRUIT_NONE) return false;
    if (copy.prefix == OverwatcherId && fighter != TESS_RECRUIT_SARIA) return false;
    if (copy.suffix == GuardedThoughtId && fighter != TESS_RECRUIT_NABOORU) return false;
    if ((copy.prefix == VeilsunderId || copy.suffix == FarLanternId || copy.suffix == LanternWatchId) &&
        fighter != TESS_RECRUIT_NONE) return false;
    if (copy.prefix == DuellingMantleId && fighter != TESS_RECRUIT_NONE) return false;
    if (copy.prefix == DawnRelayId && fighter != TESS_RECRUIT_NAVI) return false;
    if (copy.suffix == SharedWellId && fighter != TESS_RECRUIT_RAURU) return false;
    if (copy.suffix == CleanSpringId && fighter != TESS_RECRUIT_RAURU) return false;
    if (copy.prefix == MarkedFocusId && fighter != TESS_RECRUIT_NONE && fighter != TESS_RECRUIT_RAURU) return false;
    if (copy.prefix == BreakwaterId && fighter != TESS_RECRUIT_RAURU && fighter != TESS_RECRUIT_RUTO) return false;
    if ((copy.prefix == EarlyParryId || copy.prefix == SkysplitId) && fighter != TESS_RECRUIT_NONE) return false;
    if (copy.suffix == EmptyHallId && fighter != TESS_RECRUIT_NONE) return false;
    if ((copy.prefix == FaintlightId || copy.prefix == LightReturnsId) && fighter != TESS_RECRUIT_RAURU) return false;
    if ((copy.suffix == NarrowLedgeSuffix || copy.suffix == PriceOfArmorSuffix) &&
        fighter != TESS_RECRUIT_NONE) return false;
    if (copy.suffix == LateReliefSuffix && fighter != TESS_RECRUIT_NONE) return false;
    if ((copy.prefix == BluntPrefix || copy.prefix == FlimsyPrefix || copy.prefix == UnbracedPrefix ||
         copy.prefix == OverhungPrefix) &&
        fighter != TESS_RECRUIT_NONE) return false;
    if ((copy.prefix == ChokedChannelPrefix || copy.suffix == ThirdCupId) &&
        fighter != TESS_RECRUIT_RAURU && fighter != TESS_RECRUIT_RUTO) return false;
    if (copy.suffix == BorrowedCourageId && fighter != TESS_RECRUIT_RAURU && fighter != TESS_RECRUIT_NAVI) return false;
    if ((copy.suffix == WardingBellId || copy.suffix == CarefulReviverId || copy.suffix == SecondWatchId ||
         copy.suffix == OpenPalmId || copy.suffix == SmallMercyId || copy.suffix == HearthGiftId ||
         copy.suffix == CinderBankId || copy.suffix == SharedBreathId || copy.suffix == TetherSalveId) &&
        fighter != TESS_RECRUIT_RAURU) return false;
    if ((copy.suffix == RedoubtId || copy.suffix == HeldLineId || copy.suffix == ForgeRingId) &&
        fighter != TESS_RECRUIT_NABOORU) return false;
    if ((copy.suffix == MeasuredStormId || copy.suffix == WatchtowerId) && fighter != TESS_RECRUIT_NAVI) return false;
    if (copy.suffix == SharedTorchId && fighter != TESS_RECRUIT_NAVI) return false;
    if (copy.suffix == SecondBreathId && fighter != TESS_RECRUIT_RAURU) return false;
    if ((copy.prefix == BreachwornPrefix || copy.suffix == ReturningGuardId || copy.suffix == BorrowedShieldId ||
         copy.suffix == CityWallId) &&
        fighter != TESS_RECRUIT_NONE) {
        return false;
    }
    return Eligible(fighter, copy.base) &&
           (fighter == TESS_RECRUIT_NONE || fighter == TESS_RECRUIT_SARIA ||
            (copy.prefix != WarpedPrefix && copy.suffix != ColdFingersSuffix));
}
bool Recruited(u8 fighter) { return fighter == 0 || Tesseract_HasRecruit(fighter); }
const char* FighterName(u8 fighter) {
    static constexpr const char* names[] = {
        "", "Rauru", "Saria", "Darunia", "Ruto", "Impa", "Nabooru", "Sheik", "Biggoron", "Navi", "",
        "Mido", "Fado", "Know-It-All Brother", "Malon", "Talon", "Ingo", "Epona",
        "Darunia's son", "Rolling Goron", "Medigoron", "Zora diving instructor", "Zora shopkeeper", "King Zora",
        "Dampe", "Cucco Lady", "Granny", "Lakeside scientist", "Fishing pond owner", "Guru-Guru", "Carpenter Boss",
        "Rescued carpenter", "Poe Collector", "Happy Mask Salesman", "Richard",
        "Gerudo fortress guard", "Horseback archery attendant", "Training Ground attendant", "Skull Kid",
        "Business Scrub", "Pierre", "Freed Skulltula family member", "Kaepora Gaebora", "Wandering Poe",
        "Stalfos challenger", "Zora Domain courier", "Hyrule guard",
    };
    static_assert(ARRAY_COUNT(names) == TESS_RECRUIT_COUNT);
    if (!fighter || fighter == TESS_RECRUIT_COUNTERPART) {
        return ((gSaveContext.ship.tesseract.lead == TESS_LEAD_LINKLE) != (fighter == TESS_RECRUIT_COUNTERPART)) ? "Linkle" : "Link";
    }
    // A benched recruit must not reveal the alternate identity before her first appearance.
    if (fighter == TESS_RECRUIT_SHEIK && Tesseract_ShowZeldaIdentity()) {
        return "Zelda";
    }
    return fighter < ARRAY_COUNT(names) ? names[fighter] : "";
}
int Count(u8 base) {
    if (base >= TESS_GEAR_BASE_COUNT) return 0;
    const auto& copies = State().owned[base];
    return static_cast<int>(std::count_if(std::begin(copies), std::end(copies), [](const auto& c) { return c.id != 0; }));
}
TesseractGearCopy* Find(u32 id) {
    if (id) for (auto& group : State().owned) for (auto& c : group) if (c.id == id) return &c;
    return nullptr;
}
TesseractGearCopy* Worn(u8 fighter, u8 slot) {
    for (auto& group : State().owned) for (auto& c : group) {
        if (c.id && c.wearer == fighter + 1 &&
            (c.slot == slot || (slot == TESS_OFF_HAND && Catalog[c.base].twoHanded))) return &c;
    }
    return nullptr;
}
bool WearsRanchCrook() {
    const auto* copy = Worn(TESS_RECRUIT_MALON, TESS_MAIN_HAND);
    return copy && copy->base == TESS_RANCH_CROOK;
}
bool WearsGraveLantern() {
    const auto* copy = Worn(TESS_RECRUIT_DAMPE, TESS_OFF_HAND);
    return copy && copy->base == TESS_GRAVE_LANTERN;
}
u32 WornSpareStepCopy(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < SpareStepRules) return 0;
    const auto* footwear = Worn(fighter, TESS_FEET);
    return footwear && footwear->suffix == SpareStepId && ValidSuffix(*footwear, SpareStepId) ? footwear->id : 0;
}
TesseractGearCopy* WornThirdCup(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ThirdCupRules) return nullptr;
    auto* focus = Worn(fighter, TESS_OFF_HAND);
    return focus && focus->suffix == ThirdCupId && Eligible(fighter, *focus) && ValidSuffix(*focus, ThirdCupId)
               ? focus : nullptr;
}
u32 WornBorrowedCourageCopy(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RevivalArmorRules) return 0;
    const auto* focus = Worn(fighter, TESS_OFF_HAND);
    return focus && focus->suffix == BorrowedCourageId && Eligible(fighter, *focus) &&
                   ValidSuffix(*focus, BorrowedCourageId) ? focus->id : 0;
}
u32 WornBreakwaterCopy(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < BreakwaterRules ||
        (fighter != TESS_RECRUIT_RAURU && fighter != TESS_RECRUIT_RUTO)) return 0;
    const auto* focus = Worn(fighter, TESS_OFF_HAND);
    return focus && focus->prefix == BreakwaterId && ValidPrefix(*focus, BreakwaterId) ? focus->id : 0;
}
u32 WornShelteredFlameCopy(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ShelteredFlameRules ||
        fighter >= TESS_RECRUIT_COUNT) return 0;
    const auto* plate = Worn(fighter, TESS_BODY);
    return plate && plate->suffix == ShelteredFlameId && Eligible(fighter, *plate) &&
           ValidSuffix(*plate, ShelteredFlameId) ? plate->id : 0;
}
u32 WornNarrowLedgeCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < NarrowLedgeRules) return 0;
    const auto* coat = Worn(TESS_RECRUIT_NONE, TESS_BODY);
    return coat && coat->suffix == NarrowLedgeSuffix && ValidSuffix(*coat, NarrowLedgeSuffix) ? coat->id : 0;
}
u32 WornMarkedFocusCopy(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < MarkedFocusRules ||
        (fighter != TESS_RECRUIT_NONE && fighter != TESS_RECRUIT_RAURU)) return 0;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* bead = Worn(fighter, slot);
        if (bead && bead->prefix == MarkedFocusId && ValidPrefix(*bead, MarkedFocusId)) return bead->id;
    }
    return 0;
}
u32 WornWoundKnotCopy(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RevivalArmorRules) return 0;
    const auto* armor = Worn(fighter, TESS_BODY);
    return armor && armor->suffix == WoundKnotId && Eligible(fighter, *armor) &&
                   ValidSuffix(*armor, WoundKnotId) ? armor->id : 0;
}
u32 WornLightReturnsCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LightReturnsRules) return 0;
    const auto* focus = Worn(TESS_RECRUIT_RAURU, TESS_OFF_HAND);
    return focus && focus->prefix == LightReturnsId && ValidPrefix(*focus, LightReturnsId) ? focus->id : 0;
}

static bool LeadRevealHood(const TesseractGearCopy& copy) {
    return copy.base == TESS_TRAVELER_HOOD && copy.tier[0] == Magic &&
           Eligible(TESS_RECRUIT_NONE, copy) && (!copy.prefix || ValidPrefix(copy, copy.prefix)) &&
           (!copy.suffix || ValidSuffix(copy, copy.suffix)) && ValidNamedDrawbackRoll(copy, true);
}

static const TesseractGearCopy* WornRevealHood() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RevealHoodRules) return nullptr;
    const auto* hood = Worn(TESS_RECRUIT_NONE, TESS_HEAD);
    return hood && LeadRevealHood(*hood) ? hood : nullptr;
}

u32 WornLanternWatchCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LanternWatchRules) return 0;
    const auto* hood = Worn(TESS_RECRUIT_NONE, TESS_HEAD);
    return hood && hood->suffix == LanternWatchId && ValidSuffix(*hood, LanternWatchId) &&
                   Eligible(TESS_RECRUIT_NONE, *hood) && (!hood->prefix || ValidPrefix(*hood, hood->prefix)) &&
                   ValidNamedDrawbackRoll(*hood, true)
               ? hood->id : 0;
}

u32 WornVeilsunderCopy() {
    const auto* hood = WornRevealHood();
    return hood && hood->prefix == VeilsunderId ? hood->id : 0;
}

u8 RushingWaterTicks(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RushingWaterRules) return 0;
    const auto* sandals = Worn(fighter, TESS_FEET);
    return sandals && sandals->suffix == RushingWaterId && Eligible(fighter, *sandals) &&
           ValidSuffix(*sandals, RushingWaterId) ? RushingWater.points : 0;
}

int GuardedThoughtBonus() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < GuardedThoughtRules) return 0;
    const auto* gloves = Worn(TESS_RECRUIT_NABOORU, TESS_HANDS);
    return gloves && gloves->suffix == GuardedThoughtId && Eligible(TESS_RECRUIT_NABOORU, *gloves) &&
           ValidSuffix(*gloves, GuardedThoughtId) ? GuardedThought.points : 0;
}

int WinterDoorBonus() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < WinterDoorRules) return 0;
    const auto* wraps = Worn(TESS_RECRUIT_NONE, TESS_HANDS);
    return wraps && wraps->suffix == WinterDoorId && Eligible(TESS_RECRUIT_NONE, *wraps) &&
           ValidSuffix(*wraps, WinterDoorId) ? WinterDoor.points : 0;
}

u8 WornFarLanternTicks() {
    const auto* hood = WornRevealHood();
    return hood && hood->suffix == FarLanternId ? FarLantern.points : 0;
}

u32 WornOathweightCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < OathweightRules) return 0;
    const auto* item = Worn(TESS_RECRUIT_IMPA, TESS_FEET);
    return item && item->prefix == OathweightPrefix && ValidPrefix(*item, OathweightPrefix) ? item->id : 0;
}

u32 WornOverhungCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < OverhungRules) return 0;
    const auto* blade = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return blade && blade->prefix == OverhungPrefix && ValidPrefix(*blade, OverhungPrefix) ? blade->id : 0;
}

u32 WornCrazegripCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CrazegripRules) return 0;
    const auto* item = Worn(TESS_RECRUIT_SHEIK, TESS_MAIN_HAND);
    return item && item->prefix == CrazegripPrefix && ValidPrefix(*item, CrazegripPrefix) ? item->id : 0;
}

u32 WornDawnRelayCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < DawnRelayRules) return 0;
    const auto* lens = Worn(TESS_RECRUIT_NAVI, TESS_OFF_HAND);
    return lens && lens->prefix == DawnRelayId && ValidPrefix(*lens, DawnRelayId) ? lens->id : 0;
}

u32 WornFaintlightCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < FaintlightRules) return 0;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* bead = Worn(TESS_RECRUIT_RAURU, slot);
        if (bead && bead->prefix == FaintlightId && ValidPrefix(*bead, FaintlightId)) return bead->id;
    }
    return 0;
}

s32 EmptyHallAimBonus() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < EmptyHallRules) return 0;
    const auto* bow = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return bow && bow->suffix == EmptyHallId && ValidSuffix(*bow, EmptyHallId) ? EmptyHall.points : 0;
}

bool WornWardingBell(u8 fighter) {
    if (fighter != TESS_RECRUIT_RAURU || !gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < WardingBellRules) return false;
    const auto* focus = Worn(fighter, TESS_OFF_HAND);
    return focus && focus->suffix == WardingBellId && ValidSuffix(*focus, WardingBellId);
}
bool WornRescueLineGrip() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RescueLineGripRules) return false;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->prefix == RescueLineGripId && ValidPrefix(*tether, RescueLineGripId);
}

u32 WornQuietLensCopy(u8 fighter) {
    if ((fighter != TESS_RECRUIT_RAURU && fighter != TESS_RECRUIT_NAVI) || !gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < QuietLensRules) return 0;
    const auto* lens = Worn(fighter, TESS_OFF_HAND);
    return lens && lens->prefix == QuietLensId && ValidPrefix(*lens, QuietLensId) ? lens->id : 0;
}

bool WornSafePassage() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < SafePassageRules) return false;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->suffix == SafePassageId && ValidSuffix(*tether, SafePassageId);
}
u32 WornFocusedPivotCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < FocusedPivotRules) return 0;
    const auto* spear = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return spear && spear->prefix == FocusedPivotId && ValidPrefix(*spear, FocusedPivotId) ? spear->id : 0;
}

u32 WornMovingMarkCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < MovingMarkRules) return 0;
    const auto* bow = Worn(TESS_RECRUIT_SARIA, TESS_MAIN_HAND);
    return bow && bow->prefix == MovingMarkId && ValidPrefix(*bow, MovingMarkId) ? bow->id : 0;
}

u32 WornLeadFromFlankCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LeadFromFlankRules) return 0;
    const auto* blade = Worn(TESS_RECRUIT_IMPA, TESS_MAIN_HAND);
    return blade && blade->prefix == LeadFromFlankId && ValidPrefix(*blade, LeadFromFlankId) ? blade->id : 0;
}

u32 WornForgeRhythmCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ForgeRhythmRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == ForgeRhythmId && ValidPrefix(*hammer, ForgeRhythmId) ? hammer->id : 0;
}

u32 WornBracedVolleyCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < BracedVolleyRules) return 0;
    const auto* bow = Worn(TESS_RECRUIT_SARIA, TESS_MAIN_HAND);
    return bow && bow->prefix == BracedVolleyId && ValidPrefix(*bow, BracedVolleyId) ? bow->id : 0;
}

u32 WornPaleNotchCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < PaleNotchRules) return 0;
    const auto* bow = Worn(TESS_RECRUIT_SARIA, TESS_MAIN_HAND);
    return bow && bow->prefix == PaleNotchId && ValidPrefix(*bow, PaleNotchId) ? bow->id : 0;
}

u32 WornOverwatcherCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < OverwatcherRules) return 0;
    for (const auto slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* wrap = Worn(TESS_RECRUIT_SARIA, slot);
        if (wrap && wrap->prefix == OverwatcherId && ValidPrefix(*wrap, OverwatcherId)) return wrap->id;
    }
    return 0;
}

u32 WornGuardbrandCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < GuardbrandRules) return 0;
    const auto* scimitar = Worn(TESS_RECRUIT_NABOORU, TESS_MAIN_HAND);
    return scimitar && scimitar->prefix == GuardbrandId && ValidPrefix(*scimitar, GuardbrandId) ? scimitar->id : 0;
}

u32 WornShieldRelayCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ShieldRelayRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->prefix == ShieldRelayId && ValidPrefix(*mirror, ShieldRelayId) ? mirror->id : 0;
}

u32 WornCircleGuardCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CircleGuardRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->prefix == CircleGuardId && ValidPrefix(*mirror, CircleGuardId) ? mirror->id : 0;
}
u32 WornDeepAnchorCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < DeepAnchorRules) return 0;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->prefix == DeepAnchorId && ValidPrefix(*tether, DeepAnchorId) ? tether->id : 0;
}

u32 WornRipplingLineCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RipplingLineRules) return 0;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->prefix == RipplingLineId && ValidPrefix(*tether, RipplingLineId) ? tether->id : 0;
}

u32 WornStolenTimeCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < StolenTimeRules) return 0;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->suffix == StolenTimeSuffix && ValidSuffix(*tether, StolenTimeSuffix) ? tether->id : 0;
}

u32 WornWatchfulFriendCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < WatchfulFriendRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->suffix == WatchfulFriendId && ValidSuffix(*mirror, WatchfulFriendId) ? mirror->id : 0;
}

u32 WornTideguardCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < TideguardRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->prefix == TideguardId && ValidPrefix(*shield, TideguardId) ? shield->id : 0;
}

u32 WornStormBraceCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < StormBraceRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->prefix == StormBraceId && ValidPrefix(*shield, StormBraceId) ? shield->id : 0;
}

u32 WornDuellingMantleCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < DuellingMantleRules) return 0;
    const auto* body = Worn(TESS_RECRUIT_NONE, TESS_BODY);
    return body && body->prefix == DuellingMantleId && ValidPrefix(*body, DuellingMantleId) ? body->id : 0;
}

u32 WornCounterweightCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CounterweightRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return hammer && hammer->prefix == CounterweightId && ValidPrefix(*hammer, CounterweightId) ? hammer->id : 0;
}

u32 WornOpeningCutCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < OpeningCutRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == OpeningCutId && ValidPrefix(*hammer, OpeningCutId) ? hammer->id : 0;
}

u32 WornHammersongCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < HammersongRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == HammersongId && ValidPrefix(*hammer, HammersongId) ? hammer->id : 0;
}

u32 WornHammerbeatCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < HammerbeatRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == HammerbeatId && ValidPrefix(*hammer, HammerbeatId) ? hammer->id : 0;
}

u32 WornSplitGuardCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < GuardFollowupRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == SplitGuardId && ValidPrefix(*hammer, SplitGuardId) ? hammer->id : 0;
}

u32 WornMendedShieldCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < MendedShieldRules) return 0;
    const auto* boots = Worn(TESS_RECRUIT_DARUNIA, TESS_FEET);
    return boots && boots->suffix == MendedShieldId && ValidSuffix(*boots, MendedShieldId) ? boots->id : 0;
}

u32 WornSlowAndSureCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < GuardFollowupRules) return 0;
    const auto* boots = Worn(TESS_RECRUIT_DARUNIA, TESS_FEET);
    return boots && boots->suffix == SlowAndSureId && ValidSuffix(*boots, SlowAndSureId) ? boots->id : 0;
}

u32 WornRelayCleaveCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ForgeFollowupRules) return 0;
    const auto* copy = Worn(TESS_RECRUIT_BIGGORON, TESS_MAIN_HAND);
    return copy && copy->prefix == RelayCleaveId && ValidPrefix(*copy, RelayCleaveId) ? copy->id : 0;
}

u32 WornFirstThroughCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < FirstThroughRules) return 0;
    const auto* copy = Worn(TESS_RECRUIT_BIGGORON, TESS_MAIN_HAND);
    return copy && copy->prefix == FirstThroughId && ValidPrefix(*copy, FirstThroughId) ? copy->id : 0;
}

u32 WornTremorMailCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ForgeFollowupRules) return 0;
    const auto* copy = Worn(TESS_RECRUIT_DARUNIA, TESS_BODY);
    return copy && copy->prefix == TremorMailId && ValidPrefix(*copy, TremorMailId) ? copy->id : 0;
}

u32 WornRooksTradeCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ForgeDefenseRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->suffix == RooksTradeId && ValidSuffix(*hammer, RooksTradeId) ? hammer->id : 0;
}

u32 WornHeldSparkCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ForgeDefenseRules) return 0;
    const auto* boots = Worn(TESS_RECRUIT_DARUNIA, TESS_FEET);
    return boots && boots->suffix == HeldSparkId && ValidSuffix(*boots, HeldSparkId) ? boots->id : 0;
}

u32 WornLastSlagCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LastSlagRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == LastSlagId && ValidPrefix(*hammer, LastSlagId) ? hammer->id : 0;
}

u32 WornIronRepriseCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < IronRepriseRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    return hammer && hammer->prefix == IronRepriseId && ValidPrefix(*hammer, IronRepriseId) ? hammer->id : 0;
}

u32 WornRuneplatedCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RuneplatedRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->prefix == RuneplatedId && ValidPrefix(*mirror, RuneplatedId) ? mirror->id : 0;
}

u32 WornWardensAnswerCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < WardensAnswerRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->prefix == WardensAnswerId && ValidPrefix(*mirror, WardensAnswerId) ? mirror->id : 0;
}

u32 WornHollowGuardCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < GuardDrawbackRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->prefix == HollowGuardPrefix && ValidPrefix(*mirror, HollowGuardPrefix) ? mirror->id : 0;
}

u32 WornBrokenRhythmCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < GuardDrawbackRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->suffix == BrokenRhythmSuffix && ValidSuffix(*mirror, BrokenRhythmSuffix) ? mirror->id : 0;
}

bool WearsTemperedHeart(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < TemperedHeartRules) {
        return false;
    }
    const auto* mantle = Worn(fighter, TESS_BODY);
    return mantle && mantle->suffix == TemperedHeartId && Eligible(fighter, *mantle) &&
           ValidSuffix(*mantle, TemperedHeartId);
}

u32 WornClearShotCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ClearShotRules) return 0;
    const auto* bow = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return bow && bow->prefix == ClearShotId && ValidPrefix(*bow, ClearShotId) ? bow->id : 0;
}

u32 WornDuskThreadCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < DuskThreadRules) return 0;
    const auto* treads = Worn(TESS_RECRUIT_IMPA, TESS_FEET);
    return treads && treads->prefix == DuskThreadId && ValidPrefix(*treads, DuskThreadId) ? treads->id : 0;
}

bool WornQuietFeet() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < QuietFeetRules) return false;
    const auto* treads = Worn(TESS_RECRUIT_IMPA, TESS_FEET);
    return treads && treads->suffix == QuietFeetId && ValidSuffix(*treads, QuietFeetId);
}

u32 WornCinderBankCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CinderBankRules) return 0;
    const auto* focus = Worn(TESS_RECRUIT_RAURU, TESS_OFF_HAND);
    return focus && focus->suffix == CinderBankId && ValidSuffix(*focus, CinderBankId) ? focus->id : 0;
}

u32 WornSharedBreathCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < SharedBreathRules) return 0;
    const auto* focus = Worn(TESS_RECRUIT_RAURU, TESS_OFF_HAND);
    return focus && focus->suffix == SharedBreathId && ValidSuffix(*focus, SharedBreathId) ? focus->id : 0;
}

u32 WornWatchtowerCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < WatchtowerRules ||
        !Tesseract_IsInParty(TESS_RECRUIT_NAVI)) return 0;
    const auto* lens = Worn(TESS_RECRUIT_NAVI, TESS_OFF_HAND);
    return lens && lens->suffix == WatchtowerId && ValidSuffix(*lens, WatchtowerId) ? lens->id : 0;
}

u32 WornMeasuredStormCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < MeasuredStormRules) return 0;
    const auto* lens = Worn(TESS_RECRUIT_NAVI, TESS_OFF_HAND);
    return lens && lens->suffix == MeasuredStormId && ValidSuffix(*lens, MeasuredStormId) ? lens->id : 0;
}

u32 WornKeptVowCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < KeptVowRules) return 0;
    const auto* mirror = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return mirror && mirror->suffix == KeptVowId && ValidSuffix(*mirror, KeptVowId) ? mirror->id : 0;
}

u32 WornAnsweredCallCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < AnsweredCallRules) return 0;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->suffix == AnsweredCallId && ValidSuffix(*tether, AnsweredCallId) ? tether->id : 0;
}

static u32 WornLegendarySupportCopy(u8 suffix) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LegendarySupportRules) {
        return 0;
    }
    const auto* focus = Worn(TESS_RECRUIT_RAURU, TESS_OFF_HAND);
    return focus && focus->suffix == suffix && Eligible(TESS_RECRUIT_RAURU, *focus) &&
                   ValidSuffix(*focus, suffix) ? focus->id : 0;
}
u32 WornCarefulReviverCopy() { return WornLegendarySupportCopy(CarefulReviverId); }
u32 WornSecondWatchCopy() { return WornLegendarySupportCopy(SecondWatchId); }
static u32 WornRevealWardCopy(u8 fighter, u8 suffix) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RevealWardRules) return 0;
    const auto* focus = Worn(fighter, TESS_OFF_HAND);
    return focus && focus->suffix == suffix && Eligible(fighter, *focus) && ValidSuffix(*focus, suffix)
               ? focus->id : 0;
}
u32 WornSharedTorchCopy() { return WornRevealWardCopy(TESS_RECRUIT_NAVI, SharedTorchId); }
u32 WornOpenPalmCopy() { return WornRevealWardCopy(TESS_RECRUIT_RAURU, OpenPalmId); }
bool WornSecondBreath() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < SecondBreathRules) return false;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* bead = Worn(TESS_RECRUIT_RAURU, slot);
        if (bead && bead->suffix == SecondBreathId && ValidSuffix(*bead, SecondBreathId)) return true;
    }
    return false;
}
bool WornCleanSpring() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CleanSpringRules) return false;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* band = Worn(TESS_RECRUIT_RAURU, slot);
        if (band && band->suffix == CleanSpringId && ValidSuffix(*band, CleanSpringId)) return true;
    }
    return false;
}
u32 WornSharedWellCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < SharedWellRules) return 0;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* bead = Worn(TESS_RECRUIT_RAURU, slot);
        if (bead && bead->suffix == SharedWellId && ValidSuffix(*bead, SharedWellId)) return bead->id;
    }
    return 0;
}
bool WornSmallMercy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LegendaryRecoveryRules) {
        return false;
    }
    const auto* focus = Worn(TESS_RECRUIT_RAURU, TESS_OFF_HAND);
    return focus && focus->suffix == SmallMercyId && ValidSuffix(*focus, SmallMercyId);
}
u32 WornTetherSalveCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < TetherSalveRules) return 0;
    const auto* focus = Worn(TESS_RECRUIT_RAURU, TESS_OFF_HAND);
    return focus && focus->suffix == TetherSalveId && ValidSuffix(*focus, TetherSalveId) ? focus->id : 0;
}
bool WornHeldLine() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < HeldLineRules) return false;
    const auto* shield = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return shield && shield->suffix == HeldLineId && ValidSuffix(*shield, HeldLineId);
}
u32 WornHearthGiftCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < HearthGiftRules) return 0;
    const auto* circlet = Worn(TESS_RECRUIT_RAURU, TESS_HEAD);
    return circlet && circlet->suffix == HearthGiftId && ValidSuffix(*circlet, HearthGiftId) ? circlet->id : 0;
}
u32 WornForgeRingCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ForgeRingRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return shield && shield->suffix == ForgeRingId && Eligible(TESS_RECRUIT_NABOORU, *shield) &&
                   ValidSuffix(*shield, ForgeRingId) ? shield->id : 0;
}
u32 WornRedoubtCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < LegendaryRecoveryRules) {
        return 0;
    }
    const auto* shield = Worn(TESS_RECRUIT_NABOORU, TESS_OFF_HAND);
    return shield && shield->suffix == RedoubtId && ValidSuffix(*shield, RedoubtId) ? shield->id : 0;
}
u32 WornWindstepCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < WindstepRules) return 0;
    const auto* needles = Worn(TESS_RECRUIT_SHEIK, TESS_MAIN_HAND);
    return needles && needles->prefix == WindstepId && ValidPrefix(*needles, WindstepId) &&
                   (!needles->suffix || ValidSuffix(*needles, needles->suffix)) && ValidNamedDrawbackRoll(*needles, true)
               ? needles->id : 0;
}

u32 WornWardNeedleCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < WardNeedleRules) return 0;
    const auto* needles = Worn(TESS_RECRUIT_SHEIK, TESS_MAIN_HAND);
    return needles && needles->prefix == WardNeedleId && Eligible(TESS_RECRUIT_SHEIK, *needles) &&
                   ValidPrefix(*needles, WardNeedleId) ? needles->id : 0;
}

bool WornStingturn() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < StingturnRules) return false;
    const auto* needles = Worn(TESS_RECRUIT_SHEIK, TESS_MAIN_HAND);
    return needles && needles->prefix == StingturnId && ValidPrefix(*needles, StingturnId);
}

u32 WornEdgeKeeperCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < DodgeRewardRules) return 0;
    const auto* sword = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return sword && sword->prefix == EdgeKeeperId && ValidPrefix(*sword, EdgeKeeperId) ? sword->id : 0;
}

u32 WornForecasterCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < DodgeRewardRules) return 0;
    const auto* boots = Worn(TESS_RECRUIT_NONE, TESS_FEET);
    return boots && boots->suffix == ForecasterId && ValidSuffix(*boots, ForecasterId) ? boots->id : 0;
}

u32 WornQuietPathCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < QuietPathRules) return 0;
    const auto* boots = Worn(TESS_RECRUIT_NONE, TESS_FEET);
    return boots && boots->suffix == QuietPathId && ValidSuffix(*boots, QuietPathId) ? boots->id : 0;
}

u32 WornMoonlitRecoveryCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < MoonlitRecoveryRules) return 0;
    const auto* boots = Worn(TESS_RECRUIT_NONE, TESS_FEET);
    return boots && boots->suffix == MoonlitRecoveryId && ValidSuffix(*boots, MoonlitRecoveryId) ? boots->id : 0;
}

u32 WornSkysplitCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < SkysplitRules) return 0;
    const auto* sword = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return sword && sword->prefix == SkysplitId && ValidPrefix(*sword, SkysplitId) ? sword->id : 0;
}

u32 WornEarlyParryCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < EarlyParryRules) return 0;
    const auto* sword = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return sword && sword->prefix == EarlyParryId && ValidPrefix(*sword, EarlyParryId) ? sword->id : 0;
}

u32 WornCounterspellBellCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CounterspellBellRules) return 0;
    const auto* needles = Worn(TESS_RECRUIT_SHEIK, TESS_MAIN_HAND);
    return needles && needles->suffix == CounterspellBellId && Eligible(TESS_RECRUIT_SHEIK, *needles) &&
                   ValidSuffix(*needles, CounterspellBellId) ? needles->id : 0;
}

u32 WornBorrowedShieldCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < BorrowedShieldRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->slot == TESS_OFF_HAND && shield->suffix == BorrowedShieldId &&
                   Eligible(TESS_RECRUIT_NONE, *shield) && ValidSuffix(*shield, BorrowedShieldId) &&
                   (!shield->prefix || ValidPrefix(*shield, shield->prefix)) && ValidNamedDrawbackRoll(*shield, true)
               ? shield->id : 0;
}

u32 WornPriceOfArmorCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < PriceOfArmorRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->slot == TESS_OFF_HAND && shield->suffix == PriceOfArmorSuffix &&
                   Eligible(TESS_RECRUIT_NONE, *shield) && ValidSuffix(*shield, PriceOfArmorSuffix) &&
                   (!shield->prefix || ValidPrefix(*shield, shield->prefix)) &&
                   ValidNamedDrawbackRoll(*shield, true) ? shield->id : 0;
}

u32 WornCityWallCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < CityWallRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->suffix == CityWallId && shield->wearer == TESS_RECRUIT_NONE + 1 &&
                   shield->slot == TESS_OFF_HAND && Eligible(TESS_RECRUIT_NONE, *shield) && ValidSuffix(*shield, CityWallId)
               ? shield->id : 0;
}

u32 WornBreachwornCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < BreachwornRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->prefix == BreachwornPrefix && shield->slot == TESS_OFF_HAND &&
                   Eligible(TESS_RECRUIT_NONE, *shield) && (!shield->suffix || ValidSuffix(*shield, shield->suffix)) &&
                   ValidNamedDrawbackRoll(*shield, true) ? shield->id : 0;
}

u32 WornReturningGuardCopy() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < ReturningGuardRules) return 0;
    const auto* shield = Worn(TESS_RECRUIT_NONE, TESS_OFF_HAND);
    return shield && shield->suffix == ReturningGuardId && Eligible(TESS_RECRUIT_NONE, *shield) &&
                   ValidSuffix(*shield, ReturningGuardId) ? shield->id : 0;
}
static bool EquippedPrefix(u8 fighter, u8 prefix) {
    if (!gSaveContext.ship.tesseractEnabled) return false;
    const auto* entry = PrefixFor(prefix);
    if (!entry) return false;
    for (u8 base = 1; base < TESS_GEAR_BASE_COUNT; ++base) {
        if (!(entry->bases & BaseBit(base)) || !Eligible(fighter, base)) continue;
        for (const auto& copy : State().owned[base]) {
            if (copy.id && copy.wearer == fighter + 1 && copy.slot == Catalog[base].slot &&
                copy.prefix == prefix) return true;
        }
    }
    return false;
}
bool EquippedBasicPrefix(u8 fighter, BasicPrefix prefix) {
    return EquippedPrefix(fighter, static_cast<u8>(prefix));
}
bool EquippedCommonPrefix(u8 fighter, CommonPrefix prefix) {
    return EquippedPrefix(fighter, static_cast<u8>(prefix));
}
bool EquippedUncommonPrefix(u8 fighter, UncommonPrefix prefix) {
    return gSaveContext.ship.tesseract.rulesVersion >= UncommonPrefixRules &&
           EquippedPrefix(fighter, static_cast<u8>(prefix));
}
bool EquippedMagicPrefix(u8 fighter, MagicPrefix prefix) {
    if (prefix == MagicPrefix::Skysplit) return fighter == TESS_RECRUIT_NONE && WornSkysplitCopy();
    if (prefix == MagicPrefix::Runeplated) return fighter == TESS_RECRUIT_NABOORU && WornRuneplatedCopy();
    if (prefix == MagicPrefix::Veilsunder) return fighter == TESS_RECRUIT_NONE && WornVeilsunderCopy();
    const u16 rules = prefix == MagicPrefix::Ironroot ? IronrootRules :
                      prefix == MagicPrefix::Warmetal ? WarmetalRules :
                      prefix < MagicPrefix::Brightchannel ? CombatMagicPrefixRules : MagicPrefixRules;
    return gSaveContext.ship.tesseract.rulesVersion >= rules &&
           EquippedPrefix(fighter, static_cast<u8>(prefix));
}
bool EquippedArtifact(u8 fighter, ArtifactEffect effect) {
    if (!gSaveContext.ship.tesseractEnabled) return false;
    const u8 artifact = static_cast<u8>(effect);
    for (const auto& pair : Artifacts) {
        if ((artifact != pair.prefixId && artifact != pair.prefixId + 100) || !Eligible(fighter, pair.base)) continue;
        const auto slot = Catalog[pair.base].slot;
        for (const auto& copy : State().owned[pair.base]) {
            if (!copy.id || copy.base != pair.base || copy.wearer != fighter + 1 || copy.artifact != artifact ||
                (copy.slot != slot && (slot != TESS_ACCESSORY_ONE || copy.slot != TESS_ACCESSORY_TWO))) continue;
            for (unsigned i = 0; i < ARRAY_COUNT(copy.affix) && copy.affix[i]; ++i) {
                if (copy.affix[i] > 0 && copy.tier[i] == Artifact) return true;
            }
        }
    }
    return false;
}
static bool HasGuardDrawback(const TesseractGearCopy& copy) {
    return copy.base == TESS_SPIRIT_MIRROR &&
           (copy.prefix == HollowGuardPrefix || copy.suffix == BrokenRhythmSuffix);
}

static void InvalidateShieldSource(const TesseractGearCopy& copy) {
    if (copy.suffix == ForgeRingId) InvalidateForgeRingCopy(copy.id);
    if (copy.suffix == WatchtowerId) InvalidateWatchtowerCopy(copy.id);
    if (copy.prefix == BreachwornPrefix) ClearBreachworn(copy.id);
    if (copy.suffix == CityWallId) Tesseract_InvalidateCityWall(copy.id);
    if (copy.suffix == BorrowedShieldId) Tesseract_ClearBorrowedShield(TESS_RECRUIT_NONE);
    if (copy.wearer && (copy.suffix == SharedTorchId || copy.artifact == static_cast<u8>(ArtifactEffect::SolarAegis))) {
        Tesseract_ClearBorrowedShield(static_cast<u8>(copy.wearer - 1), true);
    }
}

bool Equip(u32 id, u8 fighter, u8 slot) {
    auto* c = Find(id);
    if (!c || !Recruited(fighter) || !Eligible(fighter, *c) || slot >= TESS_GEAR_SLOT_COUNT) return false;
    auto& base = Catalog[c->base];
    if (base.slot != slot && !(base.slot == TESS_ACCESSORY_ONE && slot == TESS_ACCESSORY_TWO)) return false;
    const u32 priorRedoubt = fighter == TESS_RECRUIT_NABOORU && (slot == TESS_OFF_HAND || base.twoHanded)
                                 ? WornRedoubtCopy() : 0;
    if (c->prefix == BreakwaterId && c->wearer && (c->wearer != fighter + 1 || c->slot != slot)) {
        Tesseract_InvalidateBreakwater(c->id);
    }
    if (c->prefix == QuietLensId && c->wearer && c->wearer != fighter + 1) {
        InvalidateQuietLensCopy(c->id);
    }
    if (c->suffix == ShelteredFlameId && c->wearer && c->wearer != fighter + 1) {
        InvalidateShelteredFlameCopy(c->id);
    }
    const u32 priorVow = fighter == TESS_RECRUIT_NABOORU && (slot == TESS_OFF_HAND || base.twoHanded)
                             ? WornKeptVowCopy() : 0;
    if (c->prefix == DuellingMantleId && c->wearer != fighter + 1) ClearDuellingMantle(c->id);
    if (c->prefix == OverwatcherId && (c->wearer != fighter + 1 || c->slot != slot)) ClearOverwatcher();
    if (c->wearer && c->wearer != fighter + 1) Tesseract_InvalidateMarkedFocusCopy(c->id);
    if (auto* prior = Worn(fighter, slot)) {
        if (prior != c) InvalidateShieldSource(*prior);
        if (prior != c && prior->suffix == HearthGiftId) ClearHearthGiftCopy(prior->id);
        if (prior != c && prior->suffix == TetherSalveId) ClearTetherSalveCopy(prior->id);
        if (prior != c) Tesseract_InvalidateMarkedFocusCopy(prior->id);
        if (prior != c && prior->prefix == LightReturnsId) Tesseract_InvalidateLightReturns(prior->id);
        if (prior != c && prior->suffix == SharedWellId) InvalidateSharedWellCopy(prior->id);
        if (prior != c && prior->prefix == QuietLensId) InvalidateQuietLensCopy(prior->id);
        if (prior != c && prior->suffix == AnsweredCallId) InvalidateAnsweredCallCopy(prior->id);
        if (prior != c && prior->suffix == MeasuredStormId) InvalidateMeasuredStormCopy(prior->id);
        if (prior != c && prior->suffix == CinderBankId) InvalidateCinderBankCopy(prior->id);
        if (prior != c && prior->suffix == SharedBreathId) InvalidateSharedBreathCopy(prior->id);
        if (prior != c && prior->prefix == RipplingLineId) ClearRipplingLine();
        if (prior != c && prior->prefix == DeepAnchorId) ClearDeepAnchor();
        if (prior != c && prior->prefix == CircleGuardId) ClearCircleGuard();
        if (prior != c && HasGuardDrawback(*prior)) ClearGuardDrawbacks();
        if (prior != c && prior->prefix == RuneplatedId) ClearRuneplated();
        if (prior != c && prior->suffix == SlowAndSureId) ClearSlowAndSure();
        if (prior != c && prior->suffix == MendedShieldId) ClearMendedShield();
        if (prior != c && prior->prefix == RelayCleaveId) ClearRelayCleave();
        if (prior != c && prior->prefix == FirstThroughId) ClearFirstThrough();
        if (prior != c && prior->prefix == TremorMailId) ClearTremorMail();
        if (prior != c && prior->suffix == RooksTradeId) ClearRooksTrade();
        if (prior != c && prior->suffix == HeldSparkId) ClearHeldSpark();
        if (prior != c && prior->suffix == PriceOfArmorSuffix) ClearPriceOfArmor(prior->id);
        if (prior != c && prior->base == TESS_FORGE_HAMMER) ClearForgeBreak();
        if (prior != c && prior->prefix == HammersongId) Tesseract_ClearHammersong(TESS_RECRUIT_DARUNIA);
        if (prior != c && prior->prefix == WardensAnswerId) ClearWardensAnswer();
        if (prior != c && prior->suffix == WatchfulFriendId) Tesseract_ClearWatchfulFriend(TESS_RECRUIT_NABOORU);
        if (prior != c && prior->prefix == OverwatcherId) ClearOverwatcher();
        if (prior != c && prior->prefix == MovingMarkId) ClearMovingMark();
        if (prior != c && prior->prefix == FocusedPivotId) ClearFocusedPivot();
        if (prior != c && prior->prefix == LeadFromFlankId) ClearLeadFromFlank();
        if (prior != c && prior->suffix == StolenTimeSuffix) ClearStolenTime();
        if (prior != c && prior->prefix == BreakwaterId) Tesseract_InvalidateBreakwater(prior->id);
        if (prior != c && prior->suffix == ShelteredFlameId) InvalidateShelteredFlameCopy(prior->id);
        if (prior != c && prior->prefix == OathweightPrefix) ClearOathweight();
        if (prior != c && prior->suffix == LanternWatchId) ClearLanternWatch();
        if (prior != c && prior->prefix == DuskThreadId) ClearDuskThread();
        if (prior != c && prior->prefix == WardNeedleId) ClearWardNeedle();
        if (prior != c && prior->prefix == WindstepId) ClearWindstep();
        if (prior != c && prior->prefix == CrazegripPrefix) ClearCrazegrip();
        if (prior != c && prior->prefix == DuellingMantleId) ClearDuellingMantle(prior->id);
        if (prior != c && (prior->prefix == EdgeKeeperId || prior->suffix == ForecasterId ||
                           prior->suffix == MoonlitRecoveryId || prior->suffix == QuietPathId)) {
            Tesseract_ClearDodgeRewards(prior->id);
        }
        if (prior != c && prior->prefix == EarlyParryId) Tesseract_InvalidateEarlyParry(prior->id);
        if (prior != c && prior->prefix == CounterweightId) ClearCounterweight(prior->id);
        if (prior != c && prior->prefix == StormBraceId) ClearStormBrace(prior->id);
        if (prior != c && prior->prefix == TideguardId) ClearTideguard(prior->id);
        if (prior != c && prior->prefix == ClearShotId) InvalidateClearShotCopy(prior->id);
        if (prior != c && prior->prefix == ShieldRelayId) InvalidateShieldRelayCopy(prior->id);
        prior->wearer = 0;
    }
    if (base.twoHanded) {
        if (auto* off = Worn(fighter, TESS_OFF_HAND)) {
            if (off->prefix == StormBraceId) ClearStormBrace(off->id);
            if (off->suffix == PriceOfArmorSuffix) ClearPriceOfArmor(off->id);
            if (off->prefix == TideguardId) ClearTideguard(off->id);
            if (off->prefix == ShieldRelayId) InvalidateShieldRelayCopy(off->id);
            InvalidateShieldSource(*off);
            if (off->prefix == BreakwaterId) Tesseract_InvalidateBreakwater(off->id);
            if (off->prefix == QuietLensId) InvalidateQuietLensCopy(off->id);
            if (HasGuardDrawback(*off)) ClearGuardDrawbacks();
            if (off->prefix == RuneplatedId) ClearRuneplated();
            if (off->prefix == WardensAnswerId) ClearWardensAnswer();
            if (off->suffix == WatchfulFriendId) Tesseract_ClearWatchfulFriend(TESS_RECRUIT_NABOORU);
            if (off->suffix == TetherSalveId) ClearTetherSalveCopy(off->id);
            off->wearer = 0;
        }
    }
    c->wearer = fighter + 1;
    c->slot = slot;
    if (priorVow && priorVow != WornKeptVowCopy()) ClearKeptVow();
    if (priorRedoubt && priorRedoubt != WornRedoubtCopy()) Tesseract_InvalidateRedoubt();
    return true;
}
bool Unequip(u32 id) {
    auto* c = Find(id);
    if (!c || !c->wearer) return false;
    InvalidateShieldSource(*c);
    if (c->suffix == HearthGiftId) ClearHearthGiftCopy(c->id);
    if (c->suffix == TetherSalveId) ClearTetherSalveCopy(c->id);
    Tesseract_InvalidateMarkedFocusCopy(c->id);
    if (c->prefix == LightReturnsId) Tesseract_InvalidateLightReturns(c->id);
    if (c->suffix == SharedWellId) InvalidateSharedWellCopy(c->id);
    if (c->prefix == QuietLensId) InvalidateQuietLensCopy(c->id);
    if (c->suffix == KeptVowId) ClearKeptVow();
    if (c->suffix == AnsweredCallId) InvalidateAnsweredCallCopy(c->id);
    if (c->suffix == MeasuredStormId) InvalidateMeasuredStormCopy(c->id);
    if (c->suffix == CinderBankId) InvalidateCinderBankCopy(c->id);
    if (c->suffix == SharedBreathId) InvalidateSharedBreathCopy(c->id);
    if (c->prefix == RipplingLineId) ClearRipplingLine();
    if (c->prefix == DeepAnchorId) ClearDeepAnchor();
    if (c->prefix == CircleGuardId) ClearCircleGuard();
    if (HasGuardDrawback(*c)) ClearGuardDrawbacks();
    if (c->prefix == RuneplatedId) ClearRuneplated();
    if (c->suffix == SlowAndSureId) ClearSlowAndSure();
    if (c->suffix == MendedShieldId) ClearMendedShield();
    if (c->prefix == RelayCleaveId) ClearRelayCleave();
    if (c->prefix == FirstThroughId) ClearFirstThrough();
    if (c->prefix == TremorMailId) ClearTremorMail();
    if (c->suffix == RooksTradeId) ClearRooksTrade();
    if (c->suffix == HeldSparkId) ClearHeldSpark();
    if (c->suffix == PriceOfArmorSuffix) ClearPriceOfArmor(c->id);
    if (c->base == TESS_FORGE_HAMMER) ClearForgeBreak();
    if (c->prefix == HammersongId) Tesseract_ClearHammersong(TESS_RECRUIT_DARUNIA);
    if (c->prefix == WardensAnswerId) ClearWardensAnswer();
    if (c->suffix == WatchfulFriendId) Tesseract_ClearWatchfulFriend(TESS_RECRUIT_NABOORU);
    if (c->prefix == OverwatcherId) ClearOverwatcher();
    if (c->prefix == MovingMarkId) ClearMovingMark();
    if (c->prefix == FocusedPivotId) ClearFocusedPivot();
    if (c->prefix == LeadFromFlankId) ClearLeadFromFlank();
    if (c->suffix == StolenTimeSuffix) ClearStolenTime();
    if (c->prefix == BreakwaterId) Tesseract_InvalidateBreakwater(c->id);
    if (c->suffix == ShelteredFlameId) InvalidateShelteredFlameCopy(c->id);
    if (c->prefix == OathweightPrefix) ClearOathweight();
    if (c->suffix == LanternWatchId) ClearLanternWatch();
    if (c->prefix == DuskThreadId) ClearDuskThread();
    if (c->prefix == WardNeedleId) ClearWardNeedle();
    if (c->prefix == WindstepId) ClearWindstep();
    if (c->prefix == CrazegripPrefix) ClearCrazegrip();
    if (c->prefix == DuellingMantleId) ClearDuellingMantle(c->id);
    if (c->prefix == EdgeKeeperId || c->suffix == ForecasterId || c->suffix == MoonlitRecoveryId ||
        c->suffix == QuietPathId) {
        Tesseract_ClearDodgeRewards(c->id);
    }
    if (c->prefix == EarlyParryId) Tesseract_InvalidateEarlyParry(c->id);
    if (c->prefix == CounterweightId) ClearCounterweight(c->id);
    if (c->prefix == StormBraceId) ClearStormBrace(c->id);
    if (c->prefix == TideguardId) ClearTideguard(c->id);
    if (c->prefix == ClearShotId) InvalidateClearShotCopy(c->id);
    if (c->prefix == ShieldRelayId) InvalidateShieldRelayCopy(c->id);
    if (c->wearer == TESS_RECRUIT_NABOORU + 1 && c->suffix == RedoubtId) Tesseract_InvalidateRedoubt();
    c->wearer = 0;
    return true;
}
bool Lock(u32 id) {
    auto* c = Find(id);
    if (!c) return false;
    c->locked = !c->locked;
    return true;
}

static int Magnitude(u8 tier) { static const int points[] = { 1, 2, 3, 5, 7, 9, 12 }; return points[std::min<int>(tier,6)]; }
static int Modifier(const TesseractGearCopy& c, int effect) {
    int sum = Catalog[c.base].effect == effect ? 2 : 0;
    if (const auto* prefix = PrefixFor(c.prefix); prefix && prefix->tier == Basic && prefix->stat == effect) ++sum;
    if (const auto* suffix = SuffixFor(c.suffix); suffix && suffix->effect == effect) sum += suffix->points;
    for (int i = 0; i < 3 && c.affix[i]; ++i) {
        if (std::abs(c.affix[i]) != effect) continue;
        const auto* drawback = NamedDrawbackAt(c, i);
        sum += drawback ? -drawback->points : (c.affix[i] > 0 ? 1 : -1) * Magnitude(c.tier[i]);
    }
    return sum;
}
u8 UngroundedStagger(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < UngroundedRules ||
        fighter != TESS_RECRUIT_RUTO) return 0;
    const auto* sandals = Worn(fighter, TESS_FEET);
    return sandals && sandals->prefix == UngroundedPrefix && ValidNamedDrawbackRoll(*sandals, true)
               ? static_cast<u8>(-Modifier(*sandals, GroundShockStagger)) : 0;
}

s32 TremorMailArmor() {
    if (!WornTremorMailCopy()) return 0;
    const auto* plate = Worn(TESS_RECRUIT_DARUNIA, TESS_BODY);
    return Modifier(*plate, Armor) + Modifier(*plate, PhysicalArmor);
}
static int TotalModifier(u8 fighter, int effect) {
    int sum = 0;
    if (gSaveContext.ship.tesseractEnabled && fighter < TESS_RECRUIT_COUNT)
        for (const auto& group : State().owned) for (const auto& c : group)
            if (c.id && c.wearer == fighter + 1) sum += Modifier(c,effect);
    return sum;
}
s32 BonusHealth(u8 fighter) { return TotalModifier(fighter, MaxHealth); }
s32 BonusMana(u8 fighter) { return TotalModifier(fighter, MaxMana); }

s32 TargetedAimPenalty(u8 fighter) {
    if (gSaveContext.ship.tesseract.rulesVersion < AimDrawbackRules) return 0;
    return std::clamp(-TotalModifier(fighter, TargetedAim), 0, 50);
}

s32 SpellDamagePenalty(u8 fighter) {
    if (gSaveContext.ship.tesseract.rulesVersion < CasterDrawbackRules) return 0;
    return std::max(0, -TotalModifier(fighter, SpellDamage));
}

s32 WaterTechniquePenalty() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < RemedyTechniqueDrawbackRules) return 0;
    const auto* tether = Worn(TESS_RECRUIT_RUTO, TESS_MAIN_HAND);
    return tether && tether->prefix == QuenchedPrefix && ValidPrefix(*tether, QuenchedPrefix)
               ? -Modifier(*tether, WaterTechniqueDamage) : 0;
}

s32 AttackManaSurcharge(u8 fighter) {
    if (gSaveContext.ship.tesseract.rulesVersion < CasterDrawbackRules) return 0;
    return std::max(0, -TotalModifier(fighter, AttackManaCost));
}

s32 BasicCutPenalty() {
    if (gSaveContext.ship.tesseract.rulesVersion < WeaponDrawbackRules) return 0;
    return std::max(0, -TotalModifier(TESS_RECRUIT_NONE, BasicCutDamage));
}

s32 GuardHitStaggerPercent() {
    if (gSaveContext.ship.tesseract.rulesVersion < WeaponDrawbackRules) return 0;
    return std::max(0, -TotalModifier(TESS_RECRUIT_NONE, GuardHitStagger));
}

s32 HeavyWindupPushbackPercent() {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < HeavyDrawbackRules) return 0;
    const auto* hammer = Worn(TESS_RECRUIT_NONE, TESS_MAIN_HAND);
    return hammer && hammer->prefix == UnbracedPrefix && ValidPrefix(*hammer, UnbracedPrefix)
               ? -Modifier(*hammer, HeavyWindupPushback) : 0;
}

s32 PoisonTickResistance(u8 fighter) {
    if (gSaveContext.ship.tesseract.rulesVersion < PoisonSuffixRules) return 0;
    const int clearBlood = TotalModifier(fighter, PoisonTickReduction);
    return clearBlood + (Tesseract_FullPower(fighter) ? TotalModifier(fighter, FullPowerPoisonTickReduction) : 0);
}
s32 SuffixBonus(u8 fighter, CommonSuffix suffix) {
    return TotalModifier(fighter, Suffixes[static_cast<u8>(suffix) - 1].effect);
}

s32 SuffixBonus(u8 fighter, UncommonSuffix suffix) {
    const u8 id = static_cast<u8>(suffix);
    const u16 rules = id < static_cast<u8>(UncommonSuffix::PondReed) ? RemedySuffixRules : UncommonSuffixRules;
    if (gSaveContext.ship.tesseract.rulesVersion < rules) return 0;
    return TotalModifier(fighter, Suffixes[id - 1].effect);
}

s32 SuffixBonus(u8 fighter, PouchSuffix suffix) {
    const u16 rules = suffix == PouchSuffix::FirstAid ? FirstAidRules : PouchSuffixRules;
    if (gSaveContext.ship.tesseract.rulesVersion < rules || fighter != TESS_RECRUIT_RAURU) return 0;
    const auto* entry = SuffixFor(static_cast<u8>(suffix));
    return entry ? TotalModifier(fighter, entry->effect) : 0;
}

static int SuffixResistance(u8 fighter, u8 affinity) {
    switch (affinity) {
        case TESS_AFFINITY_FIRE: return TotalModifier(fighter, FireResistance);
        case TESS_AFFINITY_ICE: return TotalModifier(fighter, IceResistance);
        case TESS_AFFINITY_WATER: return TotalModifier(fighter, WaterResistance);
        case TESS_AFFINITY_LIGHT: return TotalModifier(fighter, LightResistance);
        case TESS_AFFINITY_SHADOW: return TotalModifier(fighter, ShadowResistance);
        case TESS_AFFINITY_MAGIC: return TotalModifier(fighter, SpellMitigation);
        case TESS_AFFINITY_SLOW: return TotalModifier(fighter, SlowResistance);
        case TESS_AFFINITY_POISON: return TotalModifier(fighter, PoisonResistance);
        default: return 0;
    }
}

s32 WaterContactResistance(u8 fighter, const Actor& source) {
    // Morpha's core and water tentacles use ordinary contact damage in the native colliders.
    return source.id == ACTOR_BOSS_MO ? SuffixResistance(fighter, TESS_AFFINITY_WATER) : 0;
}

u8 IncomingAffinity(const Actor& source, u8 hitEffect) {
    switch (hitEffect) {
        case HIT_SPECIAL_EFFECT_FIRE: return TESS_AFFINITY_FIRE;
        case HIT_SPECIAL_EFFECT_ICE: return TESS_AFFINITY_ICE;
        case HIT_SPECIAL_EFFECT_ELECTRIC: return TESS_AFFINITY_MAGIC;
        default: return source.id == ACTOR_EN_ST || source.id == ACTOR_EN_SW ? TESS_AFFINITY_POISON
                                                                          : TESS_AFFINITY_PHYSICAL;
    }
}

s32 ImpactArmorBonus(u8 fighter, u8 hitEffect) {
    return hitEffect == HIT_SPECIAL_EFFECT_KNOCKBACK && EquippedCommonPrefix(fighter, CommonPrefix::Padded) ? 20 : 0;
}

bool PurePhysicalContact(PlayState* play, const Collider& attack, const Actor& target, u8 hitEffect) {
    if (!attack.actor || IncomingAffinity(*attack.actor, hitEffect) != TESS_AFFINITY_PHYSICAL ||
        attack.actor->id == ACTOR_BOSS_MO || Tesseract_CreatureLightRing(&attack) ||
        Tesseract_CreatureShadowSpot(&attack) ||
        Tesseract_CreatureIceBolt(&attack) || Tesseract_CreatureHoardedFire(&attack)) return false;
    return !Tesseract_CreatureMixedSlash(play, &attack, &target);
}

s32 SummitResistance(PlayState* play, u8 fighter, const Actor& target) {
    if (!play || play->roomCtx.curRoom.behaviorType2 != ROOM_BEHAVIOR_TYPE2_3) return 0;
    const int bonus = SuffixBonus(fighter, UncommonSuffix::Summit);
    if (!bonus) return 0;
    const auto* player = GET_PLAYER(play);
    if (player && &target == &player->actor) {
        const bool standing = (target.bgCheckFlags & BGCHECKFLAG_GROUND) &&
                              !(player->stateFlags1 & PLAYER_STATE1_IN_WATER);
        return standing ? bonus : 0;
    }
    Vec3f point = target.world.pos;
    point.y += 19.0f;
    CollisionPoly* poly = nullptr;
    s32 bg;
    const f32 floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &point);
    return poly && std::abs(floor - target.world.pos.y) <= 4.0f ? bonus : 0;
}

s32 ResistGearDamage(PlayState* play, u8 fighter, const Actor& target, const ColliderInfo& hit,
                     const TesseractFighterSheet& sheet, s32 damage, bool trackMixture) {
    if (!hit.acHit || !(hit.acHit->atFlags & AT_TYPE_ENEMY) || !hit.acHit->actor || !hit.acHitInfo) return damage;
    const u8 hitEffect = hit.acHitInfo->toucher.effect;
    const u8 affinity = IncomingAffinity(*hit.acHit->actor, hitEffect);
    const bool spell = affinity == TESS_AFFINITY_FIRE || affinity == TESS_AFFINITY_ICE || affinity == TESS_AFFINITY_MAGIC;
    // Encounters already resisted the elemental component of these attacks.
    if (spell && (Tesseract_CreatureLightRing(hit.acHit) ||
                  Tesseract_CreatureShadowSpot(hit.acHit) || Tesseract_CreatureIceBolt(hit.acHit) ||
                  Tesseract_CreatureHoardedFire(hit.acHit) || Tesseract_CreatureMixedSlash(play, hit.acHit, &target))) {
        return damage;
    }
    int resistance = spell ? sheet.effective[affinity] : SuffixResistance(fighter, affinity);
    resistance += WaterContactResistance(fighter, *hit.acHit->actor);
    resistance += Tesseract_BreakwaterResistance(play, fighter, &target, affinity);
    const int mixture = Tesseract_MixtureResistance(play, fighter, &target, affinity);
    const s32 hearthGift = affinity == TESS_AFFINITY_POISON
                               ? Tesseract_HearthGiftPoisonResistance(play, fighter, &target) : 0;
    resistance += hearthGift;
    if (affinity == TESS_AFFINITY_PHYSICAL) {
        resistance += ImpactArmorBonus(fighter, hitEffect);
        const s32 woundKnot = Tesseract_WoundKnotArmor(play, fighter, &target);
        const s32 redoubt = fighter == TESS_RECRUIT_NABOORU && hitEffect == HIT_SPECIAL_EFFECT_KNOCKBACK &&
                                   Tesseract_RedoubtActive(play, &target)
                               ? RedoubtArmorBonus : 0;
        const s32 ring = Tesseract_ForgeRingArmor(play, fighter, &target);
        if ((woundKnot || redoubt || ring) && PurePhysicalContact(play, *hit.acHit, target, hitEffect)) {
            resistance += woundKnot + redoubt + ring;
        }
    }
    if (spell) {
        if (affinity != TESS_AFFINITY_MAGIC) resistance += sheet.effective[TESS_AFFINITY_MAGIC];
        resistance += Tesseract_CircleGuardResistance(play, fighter, &target);
        resistance += Tesseract_LightReturnsResistance(play, fighter, &target);
        resistance += Tesseract_WatchfulFriendResistance(play, fighter, &target);
        resistance += Tesseract_RuneplatedResistance(play, fighter, &target, &hit);
        if (damage > 0) resistance += Tesseract_WardensAnswerResistance(play, fighter, &target, hit.acHit);
        resistance += Tesseract_GuardedThoughtResistance(play, fighter, &target);
        if (affinity == TESS_AFFINITY_FIRE) resistance += SummitResistance(play, fighter, target);
    }
    const auto resist = [damage, spell, hearthGift](int points) {
        const int applied = spell || hearthGift ? std::clamp(points, -50, 75) : std::min(75, points);
        return std::max<s32>(1, (damage * (100 - applied) + 50) / 100);
    };
    const s32 result = resist(resistance + mixture);
    if (trackMixture && damage > 0 && mixture && result < resist(resistance)) {
        Tesseract_NoteMixtureProtection(play, fighter, &target, affinity, hit.acHit);
    }
    return result;
}

int Tier(const TesseractGearCopy& c) {
    return std::max({PrefixTier(c), SuffixTier(c), int(c.tier[0]), int(c.tier[1]), int(c.tier[2])});
}
std::string AffixValue(const TesseractGearCopy& c, int index) {
    if (NamedDrawbackAt(c, index)) return {};
    return std::string(Effects[std::abs(c.affix[index])]) + (c.affix[index] > 0 ? " +" : " -") +
           std::to_string(Magnitude(c.tier[index]));
}
const char* BasePower(u8 base) {
    switch (base) {
        case TESS_RANCH_CROOK: return "Rally Call range +20%";
        case TESS_GRAVE_SPADE: return "Grave Strike +1 damage to a foe revealed by Dampe";
        case TESS_GRAVE_LANTERN: return "Dampe's reveal lasts 30 more ticks";
        default: return nullptr;
    }
}
std::string Detail(const TesseractGearCopy& c) {
    std::string out;
    if (const char* prefix = PrefixName(c)) {
        const char* value = c.prefix == MarkedFocusId
                                ? "Paid Rauru Light or Din's Fire on revealed weakness: restores 2 spent Mana"
                                : PrefixValue(c);
        if (c.prefix == EdgeKeeperId) {
            value = "Cleanly dodge a marked attack to add 2 damage to your next sword hit.";
        }
        if (c.prefix == OpeningCutId) {
            value = "After the wearer breaks a guard, their next landed attack on that foe deals +1 damage.";
        }
        if (c.prefix == RuneplatedId) {
            value = "After taking spell damage, the wearer gains +20% spell resistance against the next damaging "
                    "spell within 40 active ticks. Losing HP to a non-spell hit breaks the chain.";
        }
        if (c.prefix == HammersongId) {
            value = "A hammer guard break reduces movement penalties and heavy knockback by 25% for the nearest "
                    "adjacent ally for 60 active ticks.";
        }
        if (c.prefix == TideguardId) {
            value = "Block a wet enemy with your shield to gain 20% Water resistance for 60 ticks. "
                    "Further blocks do not extend the ward. Keep equipped.";
        }
        if (c.prefix == ShieldRelayId) {
            value = "Shield Stance must stop a hit on an ally within 12 ticks. Their next landed hit within "
                    "30 ticks adds 4 stagger ticks. Keep equipped.";
        }
        if (c.prefix == ClearShotId) {
            value = "Regain sight of a locked foe, then hit it with your next arrow within 30 ticks to restore "
                    "up to 2 spent Mana.";
        }
        if (c.prefix == HammerbeatId) {
            value = "Stun a Stalfos or stagger a Wolfos with the hammer. The next hammer swing recovers 8 ticks "
                    "sooner. Does not stack. Keep equipped.";
        }
        if (c.prefix == SplitGuardId) {
            value = "Break a guard or Ironhide armor. The next other fighter to wound that foe adds 6 stagger ticks. "
                    "Keep equipped.";
        }
        if (c.prefix == RelayCleaveId) {
            value = "Wound two foes with one cleave. Your next single-target attack adds 4 stagger ticks if it wounds "
                    "a surviving foe. A miss spends the bonus. Keep equipped.";
        }
        if (c.prefix == FirstThroughId) {
            value = "Open two Stalfos guards with one Forge Cleave. For 60 updates, up to two later party melee hits "
                    "that cause damage deal up to 2 extra HP damage. Keep equipped.";
        }
        if (c.prefix == TremorMailId) {
            value = "When this plate absorbs part of a heavy physical hit, your next Counter Slam deals 1 extra "
                    "damage. Keep equipped.";
        }
        if (c.prefix == IronRepriseId) {
            value = "Perfect Brace: finish a missed heavy technique within 90 ticks to recover 8 ticks sooner.";
        }
        if (c.prefix == LastSlagId) {
            value = "After dropping below half HP, even if healed, the first hammer stun on a Stalfos or stagger "
                    "on a Wolfos sends a shockwave from the wearer to nearby foes the swing missed. Once per encounter. "
                    "Keep equipped.";
        }
        if (c.prefix == WardensAnswerId) {
            value = c.suffix == KeptVowId
                        ? "Spell counter grants nearest other ally +20% resist on next spell hit in 60 ticks."
                        : "After a successful counter against a spell, the nearest other ally gains +20% spell resistance "
                          "against their next spell hit within 60 active ticks.";
        }
        if (c.prefix == HollowGuardPrefix) {
            value = "A guard that absorbs a spell takes 6 extra ticks to recover.";
        }
        if (c.prefix == FocusedPivotId) {
            value = "After a missed thrust, turn at least 45 degrees. The lead's next thrust within 80 ticks "
                    "staggers an enemy for 4 ticks.";
        }
        if (c.prefix == LeadFromFlankId) {
            value = "Impa and the lead flank the same enemy within 45 ticks to stagger it for 6 ticks.";
        }
        if (c.prefix == ForgeRhythmId) {
            value = "Alternate heavy guard breaks and landed Counter Slams within 160 ticks. "
                    "Each alternation adds 2 stagger ticks, up to 6.";
        }
        if (c.prefix == DuskThreadId) {
            value = "Flank an immobilized foe with Shadow Pass. The lead's next manually targeted arrow against it "
                    "within 45 ticks gains 192 aim correction. Keep equipped.";
        }
        if (c.prefix == MovingMarkId) {
            value = "When Saria hits a moving foe, the lead's next manually targeted arrow against it "
                    "within 80 ticks gains 192 aim correction.";
        }
        if (c.prefix == BracedVolleyId) {
            value = "Stand still for six ticks before aiming Long Pin. On a damaging hit, the surviving target "
                    "is staggered four extra ticks.";
        }
        if (c.prefix == PaleNotchId) {
            value = "When Saria's Long Pin damages a grounded Stalfos that survives, its next grounded "
                    "downward slash takes two extra ticks to wind up.";
        }
        if (c.prefix == CounterweightId) {
            value = "Shield a Hulking Wolfos shove with this hammer equipped. The next grounded Megaton Hammer "
                    "swing skips one windup update.";
        }
        if (c.prefix == OverwatcherId) {
            value = "When Saria's aimed arrow interrupts a windup, the next hit on that foe by another "
                    "fighter deals +1 damage within 80 ticks.";
        }
        if (c.prefix == WardNeedleId) {
            value = "Interrupt a cast with a damaging needle to lower the surviving foe's spell resistance "
                    "by 25 points for 60 frames.";
        }
        if (c.prefix == CircleGuardId) {
            value = "A shield counter grants the wearer +20% spell resistance for 60 field ticks.";
        }
        if (c.prefix == RipplingLineId) {
            value = "Push, pull or carry a tethered foe. Water Follow-up or Current Sweep deals +1 damage "
                    "to that foe for 60 ticks while tethered.";
        }
        out = std::string(Tiers[PrefixTier(c)]) + " " + prefix + " - " + value;
    }
    if (const char* suffix = SuffixName(c)) {
        if (!out.empty()) out += out.back() == '.' ? " " : ", ";
        out += std::string(Tiers[SuffixTier(c)]) + " " + suffix + " - " + SuffixValue(c);
    }
    for (int i = 0; i < 3 && c.affix[i]; ++i) {
        const auto value = AffixValue(c, i);
        if (value.empty()) continue;
        if (!out.empty()) out += out.back() == '.' ? " " : ", ";
        out += Tiers[c.tier[i]];
        out += ' ';
        if (const char* artifact = c.tier[i] == Artifact ? ArtifactName(c) : nullptr) {
            out += artifact;
            out += " - ";
        }
        out += value;
    }
    if (const char* power = BasePower(c.base)) {
        if (!out.empty()) out += ". ";
        out += power;
    }
    return out.empty() ? "Unrolled" : out;
}
std::string Value(u32 value) {
    std::string s = std::to_string(value);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(i, ",");
    return s;
}

static std::mt19937 Dice(Stream source, u32 identity, u32 sequence = 0) {
    const auto& campaign = gSaveContext.ship.tesseract;
    // Creature pool revisions leave equipment generation on the established campaign stream.
    const u32 campaignRules = std::min<u32>(campaign.rulesVersion, 2);
    std::seed_seq seed{GearRules, campaignRules, campaign.seed, campaign.cycle, u32(source), identity, sequence};
    return std::mt19937(seed);
}

static void RollBasicPrefix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < BasicPrefixRules || copy.tier[0] != Basic) return;
    std::array<u8, static_cast<u8>(BasicPrefix::Balanced)> pool{};
    size_t count = 0;
    for (u8 prefix = 1; prefix <= pool.size(); ++prefix) {
        if (ValidPrefix(copy, prefix)) pool[count++] = prefix;
    }
    if (count) copy.prefix = pool[Dice(source, identity, sequence)() % count];
}

static void RollCommonPrefix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < CommonPrefixRules || !CommonBand(copy)) return;
    constexpr u8 first = static_cast<u8>(CommonPrefix::Tempered);
    constexpr u8 last = static_cast<u8>(CommonPrefix::Facetset);
    std::array<u8, last - first + 1> pool{};
    size_t count = 0;
    for (u8 prefix = first; prefix <= last; ++prefix) {
        if (ValidPrefix(copy, prefix)) pool[count++] = prefix;
    }
    if (count) copy.prefix = pool[Dice(source, identity, sequence)() % count];
}

static void RollUncommonPrefix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < UncommonPrefixRules || !UncommonBand(copy)) return;
    constexpr u8 first = static_cast<u8>(UncommonPrefix::Needlewound);
    constexpr u8 last = static_cast<u8>(UncommonPrefix::Runners);
    std::array<u8, last - first + 1> pool{};
    size_t count = 0;
    for (u8 prefix = first; prefix <= last; ++prefix) {
        if (ValidPrefix(copy, prefix)) pool[count++] = prefix;
    }
    if (count) copy.prefix = pool[Dice(source, identity, sequence)() % count];
}

static void RollMagicBossPrefix(TesseractGearCopy& copy, u32 claim) {
    const u16 rules = gSaveContext.ship.tesseract.rulesVersion;
    if (rules < MagicPrefixRules || copy.tier[0] != Magic || copy.prefix) return;
    constexpr u8 ironroot = static_cast<u8>(MagicPrefix::Ironroot);
    constexpr u8 warmetal = static_cast<u8>(MagicPrefix::Warmetal);
    constexpr u8 bright = static_cast<u8>(MagicPrefix::Brightchannel);
    constexpr u8 river = static_cast<u8>(MagicPrefix::Riverchannel);
    const bool brightEligible = ValidPrefix(copy, bright);
    const bool riverEligible = ValidPrefix(copy, river);
    if (brightEligible && riverEligible) {
        copy.prefix = Dice(Stream::BossMagicPrefix, claim)() % 2 ? river : bright;
    } else if (brightEligible || riverEligible) {
        copy.prefix = brightEligible ? bright : river;
    } else if (rules >= IronrootRules && ValidPrefix(copy, ironroot) &&
               Dice(Stream::BossIronrootPrefix, claim)() % 2 == 0) {
        copy.prefix = ironroot;
    } else if (rules >= WarmetalRules && ValidPrefix(copy, warmetal)) {
        copy.prefix = warmetal;
    } else if (rules >= CombatMagicPrefixRules) {
        constexpr u8 first = static_cast<u8>(MagicPrefix::Guardbreakers);
        constexpr u8 last = static_cast<u8>(MagicPrefix::Braidbound);
        std::array<u8, last - first + 1> pool{};
        size_t count = 0;
        for (u8 prefix = first; prefix <= last; ++prefix) {
            if (prefix != SkysplitId && ValidPrefix(copy, prefix)) pool[count++] = prefix;
        }
        if (count) copy.prefix = pool[count == 1 ? 0 : Dice(Stream::BossMagicPrefix, claim)() % count];
    }
}

static void RollBasicSuffix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < BasicSuffixRules || copy.tier[0] != Basic) return;
    auto rng = Dice(source, identity, sequence);
    if (rng() % 3 != 0) return;
    std::array<u8, static_cast<u8>(CommonSuffix::StillMind) - 1> pool{};
    size_t count = 0;
    for (u8 suffix = 1; suffix <= pool.size(); ++suffix) {
        if (ValidSuffix(copy, suffix)) pool[count++] = suffix;
    }
    if (count) copy.suffix = pool[rng() % count];
}

static void RollCommonSuffix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < CommonSuffixRules || copy.suffix || !CommonBand(copy)) return;
    auto rng = Dice(source, identity, sequence);
    if (rng() % 3 != 0) return;
    constexpr u8 first = static_cast<u8>(CommonSuffix::StillMind);
    constexpr u8 last = static_cast<u8>(CommonSuffix::SlowStep);
    std::array<u8, last - first + 1> pool{};
    size_t count = 0;
    for (u8 suffix = first; suffix <= last; ++suffix) {
        if (ValidSuffix(copy, suffix)) pool[count++] = suffix;
    }
    if (count) copy.suffix = pool[rng() % count];
}

static void RollUncommonSuffix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    const u16 rules = gSaveContext.ship.tesseract.rulesVersion;
    if (rules < UncommonSuffixRules || copy.suffix || !UncommonBand(copy)) return;
    auto rng = Dice(source, identity, sequence);
    if (rng() % 3 == 0) {
        constexpr u8 first = static_cast<u8>(UncommonSuffix::PondReed);
        constexpr u8 last = static_cast<u8>(UncommonSuffix::RestedHand);
        std::array<u8, last - first + 1> pool{};
        size_t count = 0;
        for (u8 suffix = first; suffix <= last; ++suffix) {
            if (ValidSuffix(copy, suffix)) pool[count++] = suffix;
        }
        if (count) {
            copy.suffix = pool[rng() % count];
            return;
        }
    }
    // Remedy suffixes are additional opportunities after the established Uncommon pool.
    if (rules < RemedySuffixRules || rng() % 3 != 0) return;
    const u8 received = static_cast<u8>(UncommonSuffix::PackedSatchel);
    const u8 delivered = static_cast<u8>(UncommonSuffix::FreshBandage);
    if (ValidSuffix(copy, received)) copy.suffix = received;
    else if (ValidSuffix(copy, delivered)) copy.suffix = delivered;
}

static void RollPoisonSuffix(TesseractGearCopy& copy, Stream source, u32 identity, u32 sequence = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < PoisonSuffixRules || copy.suffix) return;
    const u8 suffix = ValidSuffix(copy, LongVigilId) ? LongVigilId : ClearBloodId;
    if (ValidSuffix(copy, suffix) && Dice(source, identity, sequence)() % 3 == 0) copy.suffix = suffix;
}

static void RollBossPouchSuffix(TesseractGearCopy& copy, u32 claim) {
    if (gSaveContext.ship.tesseract.rulesVersion < PouchSuffixRules || copy.suffix) return;
    constexpr u8 rescueBow = static_cast<u8>(PouchSuffix::RescueBow);
    constexpr u8 lastRemedy = static_cast<u8>(PouchSuffix::LastRemedy);
    const bool canRescue = ValidSuffix(copy, rescueBow);
    const bool canBoostLast = ValidSuffix(copy, lastRemedy);
    if (!canRescue && !canBoostLast) return;

    auto rng = Dice(Stream::BossPouchSuffix, claim);
    if (rng() % 3 == 0) {
        copy.suffix = canBoostLast && (!canRescue || rng() % 2) ? lastRemedy : rescueBow;
    }
}

static bool Drops(Stream source, u32 identity, u32 odds, u32 sequence = 0) {
    auto rng = Dice(source, identity, sequence);
    constexpr u64 range = u64(std::mt19937::max()) + 1;
    const u64 limit = range - range % odds;
    auto value = rng();
    while (value >= limit) value = rng();
    return value % odds == 0;
}

static TesseractGearCopy Roll(u8 base, std::mt19937& rng, AffixTier startingTier) {
    TesseractGearCopy copy{};
    copy.id = ++State().lastId;
    copy.base = base;
    const auto* artifacts = ArtifactsFor(base);
    const int ceiling = artifacts ? Artifact : Legendary;
    int tier = startingTier;
    // A drawback always costs either the base's core combat benefit or Stamina. Final compensation
    // is a distinct positive effect so a higher listed tier cannot simply cancel the previous roll.
    int bad = Catalog[base].effect;
    for (int i = 0; i < 3; ++i) {
        copy.tier[i] = tier;
        if (i < 2 && tier < ceiling && rng() % (i ? 4 : 5) == 0) {
            copy.affix[i] = -bad;
            bad = bad == Stamina ? Armor : Stamina;
            ++tier;
            continue;
        }
        const auto pool = CompensationPool(base);
        int pos = rng() % pool.size();
        while (std::any_of(copy.affix, copy.affix+i, [&](s8 a){ return a == -pool[pos]; }))
            pos = (pos + 1) % pool.size();
        copy.affix[i] = pool[pos];
        if (tier == Artifact) copy.artifact = artifacts->prefixId + (rng() % 2 ? 100 : 0);
        break;
    }
    return copy;
}
static void NameRolledDrawback(TesseractGearCopy& copy, std::mt19937& rng, bool boss = false) {
    const auto rules = gSaveContext.ship.tesseract.rulesVersion;
    if (rules < (boss ? RemedyTechniqueDrawbackRules : NamedDrawbackRules) || copy.affix[0] >= 0 || copy.artifact) return;
    std::array<TesseractGearCopy, ARRAY_COUNT(NamedDrawbacks)> legal{};
    size_t count = 0;
    u16 selectedRules = 0;
    const auto competesWithPrefix = [](u8 id) {
        return id == WarpedPrefix || id == DullcorePrefix || id == BluntPrefix || id == FlimsyPrefix ||
               id == UnbracedPrefix || id == OverhungPrefix;
    };
    for (const auto& drawback : NamedDrawbacks) {
        if (drawback.effect == GroundShockStagger) continue;
        if (rules < drawback.rules || (count && drawback.rules != selectedRules)) break;
        if (!drawback.prefix && (drawback.id == NarrowLedgeSuffix || drawback.id == StolenTimeSuffix ||
                                 drawback.id == PriceOfArmorSuffix)) continue;
        if (drawback.prefix && (drawback.id == OathweightPrefix || drawback.id == CrazegripPrefix ||
                                drawback.id == BreachwornPrefix)) continue;
        if (drawback.effect == HollowGuardRecovery || drawback.effect == BrokenRhythmRecovery) continue;
        if (boss != (drawback.rules == RemedyTechniqueDrawbackRules)) continue;
        if (drawback.prefix ? copy.prefix && !competesWithPrefix(drawback.id) : copy.suffix != 0) continue;
        for (int i = 0; i < 2 && copy.affix[i] < 0; ++i) {
            if (copy.tier[i] != drawback.tier) continue;
            auto candidate = copy;
            candidate.affix[i] = -drawback.effect;
            (drawback.prefix ? candidate.prefix : candidate.suffix) = drawback.id;
            if (ValidNamedDrawbackRoll(candidate, true)) {
                selectedRules = drawback.rules;
                legal[count++] = candidate;
            }
        }
    }
    if (count) {
        const auto choice = rng();
        // These drawbacks can compete with a positive prefix on the same copy.
        if (!competesWithPrefix(legal[0].prefix) || !copy.prefix || choice % 3 == 0) copy = legal[choice % count];
    }
}

static TesseractGearCopy* AcquisitionCell(u8 base, u32 discard) {
    if (!base || base >= TESS_GEAR_BASE_COUNT) return nullptr;
    for (auto& c : State().owned[base]) if (!c.id) return discard ? nullptr : &c;
    for (auto& c : State().owned[base]) if (c.id == discard && !c.locked && !c.wearer) return &c;
    return nullptr;
}
// Grants and saves are immediate. Show the receipt after the item text closes.
static std::vector<std::string> rewardNotices;

static void ShowRewardNotices() {
    if (rewardNotices.empty() || !gPlayState || gPlayState->msgCtx.msgMode != MSGMODE_NONE) return;
    Player* player = GET_PLAYER(gPlayState);
    if (!player || (player->stateFlags1 & (PLAYER_STATE1_GETTING_ITEM | PLAYER_STATE1_IN_ITEM_CS))) return;
    for (const auto& message : rewardNotices) {
        Notification::Emit({ .message = message, .fitMessage = true });
    }
    rewardNotices.clear();
}

static void RevealReward(const TesseractGearCopy& copy, bool pending) {
    lastReward = std::string(Tiers[Tier(copy)]) + " ";
    if (const char* prefix = PrefixName(copy)) lastReward += std::string(prefix) + " ";
    lastReward += Catalog[copy.base].name;
    if (const char* suffix = SuffixName(copy)) lastReward += std::string(" ") + suffix;
    rewardNotices.push_back(lastReward +
                            (pending ? "\nCopy limit reached. Saved in Pending rewards." : "\nAdded to Shared inventory.") +
                            "\nWhen safe, pause on Quest Status.\nPress C-Down, then select Gear.");
    if (pending) lastReward += " (compare)";
}

static void Grant(const TesseractGearCopy& copy, int claim, int roll = 0) {
    auto* free = AcquisitionCell(copy.base, 0);
    if (free) *free = copy;
    else State().pending[claim][roll] = copy;
    RevealReward(copy, !free);
}

struct RecruitKit {
    u8 fighter;
    u8 claim;
    u8 bases[2];
};

constexpr RecruitKit RecruitKits[] = {
    { TESS_RECRUIT_MALON, RanchCrookClaim, { TESS_RANCH_CROOK } },
    { TESS_RECRUIT_DAMPE, GraveToolsClaim, { TESS_GRAVE_SPADE, TESS_GRAVE_LANTERN } },
};

void AwardRecruitGear(u8 fighter) {
    if (!gSaveContext.ship.tesseractEnabled || !Recruited(fighter)) return;
    const auto* kit = std::find_if(std::begin(RecruitKits), std::end(RecruitKits),
                                   [fighter](const auto& kit) { return kit.fighter == fighter; });
    if (kit == std::end(RecruitKits) || State().claims[kit->claim]) return;
    State().claims[kit->claim] = 1;
    for (int roll = 0; roll < ARRAY_COUNT(kit->bases) && kit->bases[roll]; ++roll) {
        auto rng = Dice(Stream::Quest, kit->claim, roll);
        const auto copy = Roll(kit->bases[roll], rng, Common);
        const u8 slot = Catalog[copy.base].slot;
        const bool emptySlot = !Worn(fighter, slot);
        Grant(copy, kit->claim, roll);
        State().questBase[copy.base] = 1;
        if (emptySlot) Equip(copy.id, fighter, slot);
    }
}

void EquipInheritedKits() {
    auto& gear = State();
    if (!gSaveContext.ship.tesseractEnabled || !gSaveContext.ship.tesseract.cycle || gear.lastId) return;
    // New cycles give inherited recruits basic copies before any reward can allocate a gear ID.
    for (const auto& kit : RecruitKits) {
        if (!Recruited(kit.fighter)) continue;
        for (u8 base : kit.bases) {
            if (!base) continue;
            auto& copy = gear.owned[base][0];
            copy = {};
            copy.id = ++gear.lastId;
            copy.base = base;
            gear.questBase[base] = 1;
            Equip(copy.id, kit.fighter, Catalog[base].slot);
        }
    }
}

int PendingSlots() {
    return FixedPendingSlots + (State().repeatable ? static_cast<int>(State().repeatable->copies.size()) : 0);
}

const TesseractGearCopy* PendingCopy(int index) {
    if (index < 0 || index >= PendingSlots()) return nullptr;
    if (index < FixedPendingSlots) return &State().pending[index / 2][index % 2];
    return &State().repeatable->copies[index - FixedPendingSlots];
}

bool ResolvePending(int index, u32 discard, bool keep) {
    const auto* pending = PendingCopy(index);
    if (!pending || !pending->id) return false;
    if (keep) {
        auto* cell = AcquisitionCell(pending->base, discard);
        if (!cell) return false;
        *cell = *pending;
    }
    if (index < FixedPendingSlots) {
        State().pending[index / 2][index % 2] = {};
    } else {
        auto& copies = State().repeatable->copies;
        copies.erase(copies.begin() + (index - FixedPendingSlots));
    }
    return true;
}

static const std::vector<u8> Regions[TESS_GEAR_REGION_COUNT] = {
    { TESS_SCOUT_BOW,TESS_SCOUT_BLADE,TESS_QUICKSILVER_WRAP,TESS_FAIRY_BOW,TESS_TRAVELER_HOOD,TESS_FIELD_COAT,
      TESS_TRAIL_BOOTS,TESS_LEATHER_WRAPS,TESS_RANCH_BELL,TESS_FIELD_BEAD },
    { TESS_GUARD_HAMMER,TESS_THORN_GUARD,TESS_FORGE_HAMMER,TESS_FORGE_PLATE,TESS_FORGE_HELM,TESS_FORGE_GAUNTLETS,
      TESS_SURESTEP_GREAVES,TESS_IRON_KNOT,TESS_KITE_SHIELD,TESS_FORGE_GREATBLADE },
    { TESS_SCOUT_SPEAR,TESS_WATER_TETHER,TESS_REED_BUCKLER,TESS_REED_SANDALS,TESS_STILLWATER_BAND,TESS_PRISM_FOCUS,
      TESS_FIELD_BEAD,TESS_FOCUS_BANDS },
    { TESS_DUNE_SCIMITAR,TESS_SPIRIT_MIRROR,TESS_SPIRIT_CIRCLET,TESS_FORGE_PLATE,TESS_TRAILKEEPER_SHIELD,
      TESS_FORGE_GREATBLADE,TESS_ECHO_PENDANT },
    { TESS_FIELD_SWORD,TESS_NEEDLE_SET,TESS_SMOKE_KIT,TESS_PARRY_KNIFE,TESS_SHADOW_TREADS,TESS_WARD_MANTLE,
      TESS_ECHO_PENDANT,TESS_IRON_KNOT },
    { TESS_FAIRY_FOCUS,TESS_CHANNELING_ROD,TESS_STAR_LENS,TESS_FAIRY_ANKLETS,TESS_WARD_MANTLE,TESS_STILLWATER_BAND,
      TESS_ECHO_PENDANT,TESS_TRAILKEEPER_SHIELD },
};

static void QuestGear(GetItemEntry item) {
    if (!gPlayState || !gSaveContext.ship.tesseractEnabled || item.modIndex != MOD_NONE) return;
    struct QuestBase { u16 item; u8 base; s16 challengeScene = -1; };
    static const QuestBase rewards[] = {
        { ITEM_BOW, TESS_SCOUT_BOW, SCENE_FOREST_TEMPLE },
        { ITEM_HAMMER, TESS_FORGE_HAMMER, SCENE_FIRE_TEMPLE },
        { ITEM_SHIELD_MIRROR, TESS_SPIRIT_MIRROR, SCENE_DESERT_COLOSSUS },
        { ITEM_SWORD_BGS, TESS_FORGE_GREATBLADE }, { ITEM_SWORD_KOKIRI, TESS_FIELD_SWORD },
        { ITEM_HOOKSHOT, TESS_WATER_TETHER, SCENE_WINDMILL_AND_DAMPES_GRAVE },
        { ITEM_TUNIC_GORON, TESS_FORGE_PLATE }, { ITEM_TUNIC_ZORA,TESS_WARD_MANTLE },
    };
    static_assert(FirstQuestClaim + ARRAY_COUNT(rewards) <= RanchCrookClaim);
    for (int i = 0; i < ARRAY_COUNT(rewards); ++i) {
        const auto& reward = rewards[i];
        const int claim = FirstQuestClaim + i;
        if (item.itemId != reward.item || State().claims[claim]) continue;
        auto rng = Dice(Stream::Quest, claim);
        const auto tier = gPlayState->sceneNum == reward.challengeScene ? Uncommon : Basic;
        auto copy = Roll(reward.base, rng, tier);
        RollBasicPrefix(copy, Stream::QuestBasicPrefix, claim);
        RollCommonPrefix(copy, Stream::QuestCommonPrefix, claim);
        RollUncommonPrefix(copy, Stream::QuestUncommonPrefix, claim);
        RollBasicSuffix(copy, Stream::QuestBasicSuffix, claim);
        RollCommonSuffix(copy, Stream::QuestCommonSuffix, claim);
        RollUncommonSuffix(copy, Stream::QuestUncommonSuffix, claim);
        RollPoisonSuffix(copy, Stream::QuestPoisonSuffix, claim);
        NameRolledDrawback(copy, rng);
        Grant(copy, claim);
        State().questBase[reward.base] = 1;
        State().claims[claim] = 1;
        Play_PerformSave(gPlayState);
        return;
    }
}
static void RegisterGear() {
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnItemReceive>(QuestGear);
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnPlayerUpdate>(ShowRewardNotices);
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        lastReward.clear();
        rewardNotices.clear();
    });
}
static RegisterShipInitFunc registerGear(RegisterGear);

static const u8 Listings[TESS_GEAR_OFFERS] = { TESS_SCOUT_BOW,TESS_QUICKSILVER_WRAP, TESS_GUARD_HAMMER,TESS_FORGE_PLATE,
                                                TESS_PRISM_FOCUS,TESS_ECHO_PENDANT };
u32 BuyBase(u8 base) {
    if (base == TESS_FORGE_PLATE || base == TESS_ECHO_PENDANT) return 48000;
    return Catalog[base].slot <= TESS_OFF_HAND ? 2200 : 960;
}
static u32 Premium(const TesseractGearCopy& c) {
    s32 points = 12 * (PrefixFor(c.prefix) ? Magnitude(PrefixTier(c)) : 0) +
                 12 * (SuffixFor(c.suffix) ? Magnitude(SuffixTier(c)) : 0);
    for (int i = 0; i < 3 && c.affix[i]; ++i)
        points += (c.affix[i] > 0 ? 12 : -8) * Magnitude(c.tier[i]);
    return BuyBase(c.base) * std::max(0,points) / 100;
}
void PrepareOffers(PlayState* play, int merchant) {
    if (merchant < 0 || merchant >= TESS_GEAR_OFFERS/2) return;
    bool changed = false;
    for (int i = merchant*2; i < merchant*2+2; ++i) {
        auto& offer = State().offers[i];
        if (offer.copy.id) continue;
        auto rng = Dice(Stream::Vendor, i);
        offer.copy = Roll(Listings[i], rng, Basic);
        RollBasicPrefix(offer.copy, Stream::VendorBasicPrefix, i);
        RollCommonPrefix(offer.copy, Stream::VendorCommonPrefix, i);
        RollUncommonPrefix(offer.copy, Stream::VendorUncommonPrefix, i);
        RollBasicSuffix(offer.copy, Stream::VendorBasicSuffix, i);
        RollCommonSuffix(offer.copy, Stream::VendorCommonSuffix, i);
        RollUncommonSuffix(offer.copy, Stream::VendorUncommonSuffix, i);
        NameRolledDrawback(offer.copy, rng);
        offer.price = BuyBase(offer.copy.base) + Premium(offer.copy);
        changed = true;
    }
    if (changed) Play_PerformSave(play);
}
bool Buy(int listing, u32 discard) {
    if (listing < 0 || listing >= TESS_GEAR_OFFERS) return false;
    auto& offer = State().offers[listing];
    if (!offer.copy.id || offer.sold || !offer.price || offer.price > Tesseract_GetRupees()) return false;
    auto* cell = AcquisitionCell(offer.copy.base,discard);
    if (!cell || Tesseract_ChangeRupees(-s64(offer.price)) != -s32(offer.price)) return false;
    *cell = offer.copy;
    offer.sold = 1;
    return true;
}
Quote SaleQuote(const TesseractGearCopy& c, int merchant) {
    Quote q{};
    if (!c.id || merchant < 0 || merchant >= TESS_GEAR_OFFERS/2) return q;
    q.base = (BuyBase(c.base)+Premium(c))/4;
    bool preferred = merchant == 0 ? (c.base == TESS_SCOUT_BOW || c.base == TESS_FAIRY_BOW) :
                     merchant == 1 ? (c.base == TESS_GUARD_HAMMER || c.base == TESS_FORGE_HAMMER) :
                                     (c.base == TESS_PRISM_FOCUS || c.base == TESS_STAR_LENS || c.base == TESS_FAIRY_FOCUS);
    if (preferred) q.basePremium = q.base/3;
    int effect = merchant == 0 ? Interrupt : merchant == 1 ? Stagger : SpellWard;
    if (std::find(std::begin(c.affix),std::end(c.affix),effect) != std::end(c.affix)) q.affixPremium = q.base/4;
    return q;
}
bool Sell(u32 id, int merchant) {
    auto* c = Find(id);
    if (!c || c->wearer || c->locked || Count(c->base) <= State().questBase[c->base]) return false;
    u32 total = SaleQuote(*c,merchant).Total();
    if (!total || total > TESSERACT_RUPEE_CAP - Tesseract_GetRupees()) return false;
    Tesseract_ChangeRupees(total);
    *c = {};
    return true;
}

static void GrantRepeatable(const TesseractGearCopy& copy) {
    auto* free = AcquisitionCell(copy.base, 0);
    if (free) *free = copy;
    else State().repeatable->copies.push_back(copy);
    RevealReward(copy, !free);
}

void OrdinaryDefeat(PlayState* play, u32 identity, u8 region) {
    if (region >= TESS_GEAR_REGION_COUNT) return;
    const u32 sequence = State().ordinaryDefeats++;
    if (!Drops(Stream::OrdinaryChance, identity, 1000, sequence)) return;
    auto rng = Dice(Stream::OrdinaryItem, identity, sequence);
    const auto& pool = Regions[region];
    auto copy = Roll(pool[rng() % pool.size()], rng, Basic);
    RollBasicPrefix(copy, Stream::OrdinaryBasicPrefix, identity, sequence);
    RollCommonPrefix(copy, Stream::OrdinaryCommonPrefix, identity, sequence);
    RollUncommonPrefix(copy, Stream::OrdinaryUncommonPrefix, identity, sequence);
    RollBasicSuffix(copy, Stream::OrdinaryBasicSuffix, identity, sequence);
    RollCommonSuffix(copy, Stream::OrdinaryCommonSuffix, identity, sequence);
    RollUncommonSuffix(copy, Stream::OrdinaryUncommonSuffix, identity, sequence);
    NameRolledDrawback(copy, rng);
    GrantRepeatable(copy);
    Play_PerformSave(play);
}

void NamedDefeat(PlayState* play, u8 encounter, u8 region) {
    if (encounter >= TESS_GEAR_NAMED_ROOMS || region >= TESS_GEAR_REGION_COUNT) return;
    auto& campaign = gSaveContext.ship.tesseract;
    auto& sequence = State().namedDefeats[encounter];
    if (!sequence && (campaign.namedClaims & (1u << encounter))) sequence = 1;
    const u32 defeat = sequence++;
    const int identity = FirstNamedClaim + encounter;
    if (Drops(Stream::NamedChance, identity, 100, defeat)) {
        auto rng = Dice(Stream::NamedItem, identity, defeat);
        const auto& pool = Regions[region];
        auto copy = Roll(pool[rng() % pool.size()], rng, Common);
        RollCommonPrefix(copy, Stream::NamedCommonPrefix, identity, defeat);
        RollUncommonPrefix(copy, Stream::NamedUncommonPrefix, identity, defeat);
        RollCommonSuffix(copy, Stream::NamedCommonSuffix, identity, defeat);
        RollUncommonSuffix(copy, Stream::NamedUncommonSuffix, identity, defeat);
        RollPoisonSuffix(copy, Stream::NamedPoisonSuffix, identity, defeat);
        NameRolledDrawback(copy, rng);
        GrantRepeatable(copy);
    }
    campaign.namedClaims |= 1u << encounter;
    Play_PerformSave(play);
}

bool AwardFight(PlayState* play, FightReward source, u16 claim, u8 region) {
    if (claim < FirstNamedClaim || claim >= FirstQuestClaim || region >= TESS_GEAR_REGION_COUNT ||
        State().claims[claim]) return false;
    const auto stream = source == FightReward::Miniboss ? Stream::Miniboss : Stream::Boss;
    auto rng = Dice(stream, claim);
    const auto& pool = Regions[region];
    const u8 base = pool[rng() % pool.size()];
    auto tier = Uncommon;
    if (source == FightReward::Boss) {
        const auto die = rng() % 100;
        tier = die < 75 ? Magic : die < 97 ? Rare : Legendary;
    }
    State().claims[claim] = 1;
    auto copy = Roll(base, rng, tier);
    RollUncommonPrefix(copy, source == FightReward::Miniboss ? Stream::MinibossUncommonPrefix :
                       Stream::BossUncommonPrefix, claim);
    if (source == FightReward::Boss) RollMagicBossPrefix(copy, claim);
    RollUncommonSuffix(copy, source == FightReward::Miniboss ? Stream::MinibossUncommonSuffix :
                       Stream::BossUncommonSuffix, claim);
    RollPoisonSuffix(copy, source == FightReward::Miniboss ? Stream::MinibossPoisonSuffix :
                     Stream::BossPoisonSuffix, claim);
    if (source == FightReward::Boss) {
        RollBossPouchSuffix(copy, claim);
        constexpr u8 firstAid = static_cast<u8>(PouchSuffix::FirstAid);
        if (gSaveContext.ship.tesseract.rulesVersion >= FirstAidRules && !copy.suffix &&
            ValidSuffix(copy, firstAid) && Dice(Stream::BossFirstAidSuffix, claim)() % 3 == 0) {
            copy.suffix = firstAid;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= SpareStepRules && !copy.suffix &&
            ValidSuffix(copy, SpareStepId) && Dice(Stream::BossSpareStepSuffix, claim)() % 3 == 0) {
            copy.suffix = SpareStepId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= ThirdCupRules && !copy.suffix &&
            ValidSuffix(copy, ThirdCupId) && Dice(Stream::BossThirdCupSuffix, claim)() % 3 == 0) {
            copy.suffix = ThirdCupId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= WardingBellRules && !copy.suffix &&
            ValidSuffix(copy, WardingBellId) && Dice(Stream::BossWardingBellSuffix, claim)() % 3 == 0) {
            copy.suffix = WardingBellId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= SafePassageRules && !copy.suffix &&
            ValidSuffix(copy, SafePassageId) && Dice(Stream::BossSafePassageSuffix, claim)() % 3 == 0) {
            copy.suffix = SafePassageId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= RevivalArmorRules && !copy.suffix &&
            ValidSuffix(copy, BorrowedCourageId) && Dice(Stream::BossBorrowedCourageSuffix, claim)() % 3 == 0) {
            copy.suffix = BorrowedCourageId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= RevivalArmorRules && !copy.suffix &&
            ValidSuffix(copy, WoundKnotId) && Dice(Stream::BossWoundKnotSuffix, claim)() % 3 == 0) {
            copy.suffix = WoundKnotId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= ReturningGuardRules && !copy.suffix &&
            ValidSuffix(copy, ReturningGuardId) && Dice(Stream::BossReturningGuardSuffix, claim)() % 3 == 0) {
            copy.suffix = ReturningGuardId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= LegendarySupportRules && !copy.suffix) {
            if (ValidSuffix(copy, CarefulReviverId) && Dice(Stream::BossCarefulReviverSuffix, claim)() % 3 == 0) {
                copy.suffix = CarefulReviverId;
            } else if (ValidSuffix(copy, SecondWatchId) && Dice(Stream::BossSecondWatchSuffix, claim)() % 3 == 0) {
                copy.suffix = SecondWatchId;
            }
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= CounterspellBellRules && !copy.suffix &&
            ValidSuffix(copy, CounterspellBellId) && Dice(Stream::BossCounterspellBellSuffix, claim)() % 3 == 0) {
            copy.suffix = CounterspellBellId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= RevealWardRules && !copy.suffix &&
            ValidSuffix(copy, OpenPalmId) && Dice(Stream::BossOpenPalmSuffix, claim)() % 3 == 0) {
            copy.suffix = OpenPalmId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= RevealWardRules && !copy.suffix &&
            ValidSuffix(copy, SharedTorchId) && Dice(Stream::BossSharedTorchSuffix, claim)() % 3 == 0) {
            copy.suffix = SharedTorchId;
        }
        if (gSaveContext.ship.tesseract.rulesVersion >= LegendaryRecoveryRules && !copy.suffix) {
            if (ValidSuffix(copy, SmallMercyId) && Dice(Stream::BossSmallMercySuffix, claim)() % 3 == 0) {
                copy.suffix = SmallMercyId;
            } else if (ValidSuffix(copy, RedoubtId) && Dice(Stream::BossRedoubtSuffix, claim)() % 3 == 0) {
                copy.suffix = RedoubtId;
            }
        }
    }
    NameRolledDrawback(copy, rng, source == FightReward::Boss);
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= RescueLineGripRules &&
        !copy.prefix && ValidPrefix(copy, RescueLineGripId) && Dice(Stream::BossRescueLineGripPrefix, claim)() % 3 == 0) {
        copy.prefix = RescueLineGripId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= NarrowLedgeRules &&
        copy.base == TESS_FIELD_COAT && !copy.suffix && copy.tier[0] == Rare && copy.affix[0] == -Stamina) {
        auto named = copy;
        named.affix[0] = -PostEvasionStagger;
        named.suffix = NarrowLedgeSuffix;
        if (ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= EmptyHallRules &&
        !copy.suffix && ValidSuffix(copy, EmptyHallId) && Dice(Stream::BossEmptyHallSuffix, claim)() % 3 == 0) {
        copy.suffix = EmptyHallId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= FaintlightRules &&
        !copy.prefix && ValidPrefix(copy, FaintlightId) && Dice(Stream::BossFaintlightPrefix, claim)() % 3 == 0) {
        copy.prefix = FaintlightId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= StingturnRules &&
        !copy.prefix && ValidPrefix(copy, StingturnId) && Dice(Stream::BossStingturnPrefix, claim)() % 3 == 0) {
        copy.prefix = StingturnId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= EarlyParryRules &&
        !copy.prefix && ValidPrefix(copy, EarlyParryId) && Dice(Stream::BossEarlyParryPrefix, claim)() % 3 == 0) {
        copy.prefix = EarlyParryId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= MarkedFocusRules &&
        !copy.prefix && ValidPrefix(copy, MarkedFocusId) && Dice(Stream::BossMarkedFocusPrefix, claim)() % 3 == 0) {
        copy.prefix = MarkedFocusId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= BreakwaterRules &&
        !copy.prefix && ValidPrefix(copy, BreakwaterId) && Dice(Stream::BossBreakwaterPrefix, claim)() % 3 == 0) {
        copy.prefix = BreakwaterId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= SecondBreathRules &&
        !copy.suffix && ValidSuffix(copy, SecondBreathId) && Dice(Stream::BossSecondBreathSuffix, claim)() % 3 == 0) {
        copy.suffix = SecondBreathId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= AnsweredCallRules &&
        !copy.suffix && ValidSuffix(copy, AnsweredCallId) && Dice(Stream::BossAnsweredCallSuffix, claim)() % 3 == 0) {
        copy.suffix = AnsweredCallId;
    }
    if (gSaveContext.ship.tesseract.rulesVersion >= CleanSpringRules && !copy.suffix &&
        ValidSuffix(copy, CleanSpringId) && Dice(Stream::FightCleanSpringSuffix, claim)() % 3 == 0) {
        copy.suffix = CleanSpringId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= SharedWellRules &&
        !copy.suffix && ValidSuffix(copy, SharedWellId) && Dice(Stream::BossSharedWellSuffix, claim)() % 3 == 0) {
        copy.suffix = SharedWellId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= LightReturnsRules &&
        !copy.prefix && ValidPrefix(copy, LightReturnsId) && Dice(Stream::BossLightReturnsPrefix, claim)() % 3 == 0) {
        copy.prefix = LightReturnsId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= DawnRelayRules &&
        !copy.prefix && ValidPrefix(copy, DawnRelayId) && Dice(Stream::BossDawnRelayPrefix, claim)() % 3 == 0) {
        copy.prefix = DawnRelayId;
    }
    // Rename only a rolled Rare penalty. Preserve its original Legendary compensation and any earlier name.
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= StolenTimeRules &&
        copy.base == TESS_WATER_TETHER && !copy.suffix && copy.tier[0] == Rare && copy.affix[0] == -Wisdom &&
        Dice(Stream::BossStolenTimeSuffix, claim)() % 3 == 0) {
        auto named = copy;
        named.affix[0] = -StolenTimeWindup;
        named.suffix = StolenTimeSuffix;
        if (ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= KeptVowRules &&
        !copy.suffix && ValidSuffix(copy, KeptVowId) && Dice(Stream::BossKeptVowSuffix, claim)() % 3 == 0) {
        copy.suffix = KeptVowId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= OathweightRules &&
        copy.base == TESS_SHADOW_TREADS && !copy.prefix && copy.tier[0] == Rare && copy.affix[0] == -Dexterity &&
        Dice(Stream::BossOathweightPrefix, claim)() % 3 == 0) {
        auto named = copy;
        named.affix[0] = -BurstStride;
        named.prefix = OathweightPrefix;
        if (ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= CrazegripRules &&
        copy.base == TESS_NEEDLE_SET && !copy.prefix && copy.tier[0] == Rare && copy.affix[0] == -Interrupt &&
        Dice(Stream::BossCrazegripPrefix, claim)() % 3 == 0) {
        auto named = copy;
        named.affix[0] = -MissedInterruptWindup;
        named.prefix = CrazegripPrefix;
        if (ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= RevealHoodRules &&
        copy.base == TESS_TRAVELER_HOOD && copy.tier[0] == Magic) {
        if (!copy.prefix && Dice(Stream::BossVeilsunderPrefix, claim)() % 3 == 0) {
            auto named = copy;
            named.prefix = VeilsunderId;
            if (LeadRevealHood(named)) copy = named;
        }
        if (!copy.suffix && Dice(Stream::BossFarLanternSuffix, claim)() % 3 == 0) {
            auto named = copy;
            named.suffix = FarLanternId;
            if (LeadRevealHood(named)) copy = named;
        }
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= RipplingLineRules &&
        !copy.prefix && ValidPrefix(copy, RipplingLineId) && Dice(Stream::BossRipplingLinePrefix, claim)() % 3 == 0) {
        copy.prefix = RipplingLineId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= RushingWaterRules &&
        !copy.suffix && ValidSuffix(copy, RushingWaterId) && Dice(Stream::BossRushingWaterSuffix, claim)() % 3 == 0) {
        copy.suffix = RushingWaterId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= CircleGuardRules &&
        !copy.prefix && ValidPrefix(copy, CircleGuardId) && Dice(Stream::BossCircleGuardPrefix, claim)() % 3 == 0) {
        copy.prefix = CircleGuardId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= GuardedThoughtRules &&
        !copy.suffix && ValidSuffix(copy, GuardedThoughtId) && Dice(Stream::BossGuardedThoughtSuffix, claim)() % 3 == 0) {
        copy.suffix = GuardedThoughtId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= WardNeedleRules &&
        !copy.prefix && ValidPrefix(copy, WardNeedleId) && Dice(Stream::BossWardNeedlePrefix, claim)() % 3 == 0) {
        copy.prefix = WardNeedleId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= OverwatcherRules &&
        !copy.prefix && ValidPrefix(copy, OverwatcherId) && Dice(Stream::BossOverwatcherPrefix, claim)() % 3 == 0) {
        copy.prefix = OverwatcherId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= WatchfulFriendRules &&
        !copy.suffix && ValidSuffix(copy, WatchfulFriendId) && Dice(Stream::BossWatchfulFriendSuffix, claim)() % 3 == 0) {
        copy.suffix = WatchfulFriendId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= WinterDoorRules &&
        !copy.suffix && ValidSuffix(copy, WinterDoorId) && Dice(Stream::BossWinterDoorSuffix, claim)() % 3 == 0) {
        copy.suffix = WinterDoorId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= GuardDrawbackRules &&
        copy.base == TESS_SPIRIT_MIRROR && !copy.prefix && !copy.suffix && !copy.artifact &&
        copy.tier[0] == Magic && copy.affix[0] == -SpellWard && copy.tier[1] == Rare &&
        (copy.affix[1] == Stamina || copy.affix[1] == Armor) && !copy.affix[2]) {
        auto named = copy;
        if (Dice(Stream::BossHollowGuardPrefix, claim)() % 3 == 0) {
            named.prefix = HollowGuardPrefix;
            named.affix[0] = -HollowGuardRecovery;
        } else if (Dice(Stream::BossBrokenRhythmSuffix, claim)() % 3 == 0) {
            named.suffix = BrokenRhythmSuffix;
            named.affix[0] = -BrokenRhythmRecovery;
        }
        if (ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= RuneplatedRules &&
        !copy.prefix && ValidPrefix(copy, RuneplatedId) && Dice(Stream::BossRuneplatedPrefix, claim)() % 3 == 0) {
        copy.prefix = RuneplatedId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= WardensAnswerRules &&
        !copy.prefix && ValidPrefix(copy, WardensAnswerId) && Dice(Stream::BossWardensAnswerPrefix, claim)() % 3 == 0) {
        copy.prefix = WardensAnswerId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= OpeningCutRules &&
        !copy.prefix && ValidPrefix(copy, OpeningCutId) && Dice(Stream::BossOpeningCutPrefix, claim)() % 3 == 0) {
        copy.prefix = OpeningCutId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= HammersongRules &&
        !copy.prefix && ValidPrefix(copy, HammersongId) && Dice(Stream::BossHammersongPrefix, claim)() % 3 == 0) {
        copy.prefix = HammersongId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ShelteredFlameRules &&
        !copy.suffix && ValidSuffix(copy, ShelteredFlameId) && Dice(Stream::BossShelteredFlameSuffix, claim)() % 3 == 0) {
        copy.suffix = ShelteredFlameId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= BorrowedShieldRules &&
        !copy.suffix && ValidSuffix(copy, BorrowedShieldId) && Dice(Stream::BossBorrowedShieldSuffix, claim)() % 3 == 0) {
        copy.suffix = BorrowedShieldId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= HammerbeatRules &&
        !copy.prefix && ValidPrefix(copy, HammerbeatId) && Dice(Stream::BossHammerbeatPrefix, claim)() % 3 == 0) {
        copy.prefix = HammerbeatId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= LastSlagRules &&
        !copy.prefix && ValidPrefix(copy, LastSlagId) && Dice(Stream::BossLastSlagPrefix, claim)() % 3 == 0) {
        copy.prefix = LastSlagId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= GuardFollowupRules &&
        !copy.prefix && ValidPrefix(copy, SplitGuardId) && Dice(Stream::BossSplitGuardPrefix, claim)() % 3 == 0) {
        copy.prefix = SplitGuardId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= GuardFollowupRules &&
        !copy.suffix && ValidSuffix(copy, SlowAndSureId) && Dice(Stream::BossSlowAndSureSuffix, claim)() % 3 == 0) {
        copy.suffix = SlowAndSureId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ForgeFollowupRules &&
        !copy.prefix && ValidPrefix(copy, RelayCleaveId) && Dice(Stream::BossRelayCleavePrefix, claim)() % 3 == 0) {
        copy.prefix = RelayCleaveId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ForgeFollowupRules &&
        !copy.prefix && ValidPrefix(copy, TremorMailId) && Dice(Stream::BossTremorMailPrefix, claim)() % 3 == 0) {
        copy.prefix = TremorMailId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ForgeDefenseRules &&
        !copy.suffix && ValidSuffix(copy, RooksTradeId) && Dice(Stream::BossRooksTradeSuffix, claim)() % 3 == 0) {
        copy.suffix = RooksTradeId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ForgeDefenseRules &&
        !copy.suffix && ValidSuffix(copy, HeldSparkId) && Dice(Stream::BossHeldSparkSuffix, claim)() % 3 == 0) {
        copy.suffix = HeldSparkId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= BracedVolleyRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Surechoke)) &&
        ValidPrefix(copy, BracedVolleyId) && Dice(Stream::BossBracedVolleyPrefix, claim)() % 3 == 0) {
        copy.prefix = BracedVolleyId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= CounterweightRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Lowcenter)) &&
        ValidPrefix(copy, CounterweightId) && Dice(Stream::BossCounterweightPrefix, claim)() % 3 == 0) {
        copy.prefix = CounterweightId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= SkysplitRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Serrated)) &&
        ValidPrefix(copy, SkysplitId) && Dice(Stream::BossSkysplitPrefix, claim)() % 3 == 0) {
        copy.prefix = SkysplitId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= DuellingMantleRules &&
        !copy.prefix && ValidPrefix(copy, DuellingMantleId) &&
        Dice(Stream::BossDuellingMantlePrefix, claim)() % 3 == 0) {
        copy.prefix = DuellingMantleId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= PaleNotchRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Surechoke)) &&
        ValidPrefix(copy, PaleNotchId) && Dice(Stream::BossPaleNotchPrefix, claim)() % 3 == 0) {
        copy.prefix = PaleNotchId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= HearthGiftRules &&
        !copy.suffix && ValidSuffix(copy, HearthGiftId) && Dice(Stream::BossHearthGiftSuffix, claim)() % 3 == 0) {
        copy.suffix = HearthGiftId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= CityWallRules &&
        !copy.suffix && ValidSuffix(copy, CityWallId) && Dice(Stream::BossCityWallSuffix, claim)() % 3 == 0) {
        copy.suffix = CityWallId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= DodgeRewardRules) {
        if ((!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Serrated)) &&
            ValidPrefix(copy, EdgeKeeperId) && Dice(Stream::BossEdgeKeeperPrefix, claim)() % 3 == 0) {
            copy.prefix = EdgeKeeperId;
        }
        if (!copy.suffix && ValidSuffix(copy, ForecasterId) && Dice(Stream::BossForecasterSuffix, claim)() % 3 == 0) {
            copy.suffix = ForecasterId;
        }
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= MoonlitRecoveryRules &&
        !copy.suffix && ValidSuffix(copy, MoonlitRecoveryId) && Dice(Stream::BossMoonlitRecoverySuffix, claim)() % 3 == 0) {
        copy.suffix = MoonlitRecoveryId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= HeldLineRules &&
        !copy.suffix && ValidSuffix(copy, HeldLineId) && Dice(Stream::BossHeldLineSuffix, claim)() % 3 == 0) {
        copy.suffix = HeldLineId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= QuietLensRules &&
        !copy.prefix && ValidPrefix(copy, QuietLensId) && Dice(Stream::BossQuietLensPrefix, claim)() % 3 == 0) {
        copy.prefix = QuietLensId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= GuardbrandRules &&
        !copy.prefix && ValidPrefix(copy, GuardbrandId) && Dice(Stream::BossGuardbrandPrefix, claim)() % 3 == 0) {
        copy.prefix = GuardbrandId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= StormBraceRules &&
        !copy.prefix && ValidPrefix(copy, StormBraceId) && Dice(Stream::BossStormBracePrefix, claim)() % 3 == 0) {
        copy.prefix = StormBraceId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= MeasuredStormRules &&
        !copy.suffix && ValidSuffix(copy, MeasuredStormId) && Dice(Stream::BossMeasuredStormSuffix, claim)() % 3 == 0) {
        copy.suffix = MeasuredStormId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= CinderBankRules &&
        !copy.suffix && ValidSuffix(copy, CinderBankId) && Dice(Stream::BossCinderBankSuffix, claim)() % 3 == 0) {
        copy.suffix = CinderBankId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= SharedBreathRules &&
        !copy.suffix && ValidSuffix(copy, SharedBreathId) && Dice(Stream::BossSharedBreathSuffix, claim)() % 3 == 0) {
        copy.suffix = SharedBreathId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ClearShotRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Runners)) &&
        ValidPrefix(copy, ClearShotId) && Dice(Stream::BossClearShotPrefix, claim)() % 3 == 0) {
        copy.prefix = ClearShotId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= TemperedHeartRules &&
        !copy.suffix && ValidSuffix(copy, TemperedHeartId) && Dice(Stream::BossTemperedHeartSuffix, claim)() % 3 == 0) {
        copy.suffix = TemperedHeartId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= QuietFeetRules &&
        !copy.suffix && ValidSuffix(copy, QuietFeetId) && Dice(Stream::BossQuietFeetSuffix, claim)() % 3 == 0) {
        copy.suffix = QuietFeetId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= MovingMarkRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Surechoke)) &&
        ValidPrefix(copy, MovingMarkId) && Dice(Stream::BossMovingMarkPrefix, claim)() % 3 == 0) {
        copy.prefix = MovingMarkId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= IronRepriseRules &&
        !copy.prefix && ValidPrefix(copy, IronRepriseId) && Dice(Stream::BossIronReprisePrefix, claim)() % 3 == 0) {
        copy.prefix = IronRepriseId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= FocusedPivotRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Longbite)) &&
        ValidPrefix(copy, FocusedPivotId) && Dice(Stream::BossFocusedPivotPrefix, claim)() % 3 == 0) {
        copy.prefix = FocusedPivotId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ShieldRelayRules &&
        !copy.prefix && ValidPrefix(copy, ShieldRelayId) && Dice(Stream::BossShieldRelayPrefix, claim)() % 3 == 0) {
        copy.prefix = ShieldRelayId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ForgeRhythmRules &&
        !copy.prefix && ValidPrefix(copy, ForgeRhythmId) && Dice(Stream::BossForgeRhythmPrefix, claim)() % 3 == 0) {
        copy.prefix = ForgeRhythmId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= TideguardRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Rookguard) ||
         copy.prefix == static_cast<u8>(UncommonPrefix::Sparkguard)) &&
        ValidPrefix(copy, TideguardId) && Dice(Stream::BossTideguardPrefix, claim)() % 3 == 0) {
        copy.prefix = TideguardId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= LeadFromFlankRules &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Serrated)) &&
        ValidPrefix(copy, LeadFromFlankId) && Dice(Stream::BossLeadFromFlankPrefix, claim)() % 3 == 0) {
        copy.prefix = LeadFromFlankId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= DuskThreadRules &&
        !copy.prefix && ValidPrefix(copy, DuskThreadId) && Dice(Stream::BossDuskThreadPrefix, claim)() % 3 == 0) {
        copy.prefix = DuskThreadId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= PriceOfArmorRules &&
        copy.base == TESS_KITE_SHIELD && !copy.suffix && copy.tier[0] == Rare && copy.affix[0] == -Armor &&
        Dice(Stream::BossPriceOfArmorSuffix, claim)() % 3 == 0) {
        auto named = copy;
        named.affix[0] = -PriceOfArmorRecovery;
        named.suffix = PriceOfArmorSuffix;
        if (ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= BreachwornRules &&
        copy.base == TESS_KITE_SHIELD && copy.tier[0] == Rare && copy.affix[0] == -Armor &&
        (!copy.prefix || copy.prefix == static_cast<u8>(UncommonPrefix::Rookguard) ||
         copy.prefix == static_cast<u8>(UncommonPrefix::Sparkguard)) &&
        Dice(Stream::BossBreachwornPrefix, claim)() % 3 == 0) {
        auto named = copy;
        named.prefix = BreachwornPrefix;
        named.affix[0] = -BreachwornSpellDamage;
        if (Eligible(TESS_RECRUIT_NONE, named) && ValidNamedDrawbackRoll(named, true) &&
            (!named.suffix || ValidSuffix(named, named.suffix))) copy = named;
    }
    if (source == FightReward::Miniboss && gSaveContext.ship.tesseract.rulesVersion >= UngroundedRules &&
        !copy.prefix && copy.base == TESS_REED_SANDALS && copy.affix[0] == -Wisdom) {
        auto named = copy;
        named.affix[0] = -GroundShockStagger;
        named.prefix = UngroundedPrefix;
        if (ValidNamedDrawbackRoll(named, true) && Dice(Stream::MinibossUngroundedPrefix, claim)() % 3 == 0) {
            copy = named;
        }
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= LanternWatchRules &&
        !copy.suffix && ValidSuffix(copy, LanternWatchId) && Dice(Stream::BossLanternWatchSuffix, claim)() % 3 == 0) {
        auto named = copy;
        named.suffix = LanternWatchId;
        if (Eligible(TESS_RECRUIT_NONE, named) && (!named.prefix || ValidPrefix(named, named.prefix)) &&
            ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= QuietPathRules &&
        !copy.suffix && ValidSuffix(copy, QuietPathId) && Dice(Stream::BossQuietPathSuffix, claim)() % 3 == 0) {
        copy.suffix = QuietPathId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= MendedShieldRules &&
        !copy.suffix && ValidSuffix(copy, MendedShieldId) && Dice(Stream::BossMendedShieldSuffix, claim)() % 3 == 0) {
        copy.suffix = MendedShieldId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= DeepAnchorRules &&
        !copy.prefix && ValidPrefix(copy, DeepAnchorId) && Dice(Stream::BossDeepAnchorPrefix, claim)() % 3 == 0) {
        copy.prefix = DeepAnchorId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= WindstepRules &&
        !copy.prefix && ValidPrefix(copy, WindstepId) && Dice(Stream::BossWindstepPrefix, claim)() % 3 == 0) {
        auto named = copy;
        named.prefix = WindstepId;
        if (Eligible(TESS_RECRUIT_SHEIK, named) && (!named.suffix || ValidSuffix(named, named.suffix)) &&
            ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= FirstThroughRules &&
        !copy.prefix && ValidPrefix(copy, FirstThroughId) && Dice(Stream::BossFirstThroughPrefix, claim)() % 3 == 0) {
        copy.prefix = FirstThroughId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= TetherSalveRules &&
        !copy.suffix && ValidSuffix(copy, TetherSalveId) && Dice(Stream::BossTetherSalveSuffix, claim)() % 3 == 0) {
        copy.suffix = TetherSalveId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= WatchtowerRules &&
        !copy.suffix && ValidSuffix(copy, WatchtowerId) && Dice(Stream::BossWatchtowerSuffix, claim)() % 3 == 0) {
        copy.suffix = WatchtowerId;
    }
    if (source == FightReward::Boss && gSaveContext.ship.tesseract.rulesVersion >= ForgeRingRules &&
        !copy.suffix && ValidSuffix(copy, ForgeRingId) && Dice(Stream::BossForgeRingSuffix, claim)() % 3 == 0) {
        auto named = copy;
        named.suffix = ForgeRingId;
        if (Eligible(TESS_RECRUIT_NABOORU, named) && (!named.prefix || ValidPrefix(named, named.prefix)) &&
            ValidNamedDrawbackRoll(named, true)) copy = named;
    }
    Grant(copy, claim);
    Play_PerformSave(play);
    return true;
}

bool AwardFinale() {
    constexpr int claim = TESS_GEAR_FINALE_CLAIM;
    if (State().claims[claim]) return false;
    auto rng = Dice(Stream::Finale, claim);
    const auto& pair = Artifacts[rng() % ARRAY_COUNT(Artifacts)];
    State().claims[claim] = 1;
    Grant(Roll(pair.base, rng, Artifact), claim);
    return true;
}
} // namespace TesseractGear

extern "C" f32 Tesseract_GearFootSpeed(u8 fighter) {
    using namespace TesseractGear;
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.rulesVersion < FootwearDrawbackRules) {
        return 1.0f;
    }
    const auto* footwear = Worn(fighter, TESS_FEET);
    return footwear ? 1.0f + Modifier(*footwear, GroundMovement) * 0.01f : 1.0f;
}

extern "C" s32 Tesseract_GearOwnPotionHeal(s32 amount) {
    using namespace TesseractGear;
    if (amount <= 0 || !gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < RemedyTechniqueDrawbackRules) return amount;
    const auto* coat = Worn(TESS_RECRUIT_NONE, TESS_BODY);
    if (!coat || coat->suffix != LateReliefSuffix || !ValidSuffix(*coat, LateReliefSuffix)) return amount;
    TesseractFighterSheet lead{};
    if (!Tesseract_GetFighterSheet(TESS_RECRUIT_NONE, &lead) || lead.currentHp >= lead.hp) return amount;
    const s32 available = std::min(amount, lead.hp - lead.currentHp);
    const s32 reduced = available * (100 + Modifier(*coat, OwnPotionHealing)) / 100;
    // The native accumulator steps by four. Reserve-only healing needs positive overflow after its first step.
    constexpr s32 healStep = 4;
    const s32 minimum = gSaveContext.health >= Tesseract_LeadHealthLimit() ? 2 * healStep : healStep;
    return std::min(amount, std::max(minimum, reduced / healStep * healStep));
}

extern "C" s32 Tesseract_GearBonus(u8 fighter, u8 stat) {
    return stat < TESS_STAT_COUNT ? TesseractGear::TotalModifier(fighter, TesseractGear::Strength + stat) : 0;
}
extern "C" s32 Tesseract_GearResistance(u8 fighter, u8 affinity) {
    using namespace TesseractGear;
    int resistance = SuffixResistance(fighter, affinity);
    if (affinity == TESS_AFFINITY_MAGIC && EquippedCommonPrefix(fighter, CommonPrefix::Facetset))
        resistance += FacetsetResistance;
    if (affinity == TESS_AFFINITY_FIRE) resistance += TotalModifier(fighter, FireWard);
    if (affinity == TESS_AFFINITY_MAGIC) resistance += TotalModifier(fighter, SpellWard);
    return resistance;
}
extern "C" s32 Tesseract_GearArmor(u8 fighter) {
    using namespace TesseractGear;
    s32 armor = TotalModifier(fighter, Armor) + TotalModifier(fighter, PhysicalArmor);
    if (Tesseract_FullPower(fighter) && EquippedMagicPrefix(fighter, MagicPrefix::Warmetal))
        armor += WarmetalArmor;
    return armor;
}
extern "C" s32 Tesseract_GearStagger(u8 fighter) {
    using namespace TesseractGear;
    return TotalModifier(fighter,Stagger)+TotalModifier(fighter,Interrupt);
}
