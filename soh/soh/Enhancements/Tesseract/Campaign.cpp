#include "Campaign.h"
#include "Darunia.h"
#include "Companions.h"
#include "Encounters.h"
#include "soh/util.h"
#include "Gear.hpp"
#include "GearSave.h"
#include "Progression.h"

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <cstring>

extern "C" {
#include "global.h"
}

namespace {
constexpr TesseractDifficulty defaultRules = { 1, { 1, 1, 2, 1, 2 } };
constexpr u64 allRecruits = (1ULL << TESS_RECRUIT_COUNT) - 2;
constexpr u64 heroPrerequisites = allRecruits & ~(1ULL << TESS_RECRUIT_COUNTERPART);
static_assert(TESS_RECRUIT_COUNTERPART == 10 && TESS_RECRUIT_COUNT == 47);

// Forest, Fire and Water store the blue-warp event. Spirit and Shadow store the
// dungeon-clear flags even in the original quest. Shuffled reward ownership is independent.
struct SageMilestone {
    s16 type;
    s16 flag;
    u8 recruit;
};
constexpr SageMilestone milestones[] = {
    { FLAG_EVENT_CHECK_INF, EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP, TESS_RECRUIT_SARIA },
    { FLAG_EVENT_CHECK_INF, EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP, TESS_RECRUIT_DARUNIA },
    { FLAG_EVENT_CHECK_INF, EVENTCHKINF_USED_WATER_TEMPLE_BLUE_WARP, TESS_RECRUIT_RUTO },
    { FLAG_RANDOMIZER_INF, RAND_INF_DUNGEONS_DONE_SHADOW_TEMPLE, TESS_RECRUIT_IMPA },
    { FLAG_RANDOMIZER_INF, RAND_INF_DUNGEONS_DONE_SPIRIT_TEMPLE, TESS_RECRUIT_NABOORU },
};

bool IsRecruit(u8 recruit) {
    return recruit > TESS_RECRUIT_NONE && recruit < TESS_RECRUIT_COUNT;
}

bool CanLearnRevive(u8 recruit) {
    return recruit == TESS_RECRUIT_RAURU || recruit == TESS_RECRUIT_NAVI;
}

bool CanUsePartyPotion(u8 recruit) {
    return recruit == TESS_RECRUIT_RAURU || recruit == TESS_RECRUIT_BUSINESS_SCRUB ||
           recruit == TESS_RECRUIT_ZORA_SHOPKEEPER;
}

void RegisterRecruitment() {
    REGISTER_VB_SHOULD(VB_GIVE_ITEM_LIGHT_MEDALLION, { Tesseract_UnlockRecruit(TESS_RECRUIT_RAURU); });
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnFlagSet>([](s16 type, s16 flag) {
        if (gSaveContext.ship.tesseractEnabled) {
            for (const auto& milestone : milestones) {
                if (type == milestone.type && flag == milestone.flag) {
                    Tesseract_UnlockRecruit(milestone.recruit);
                    break;
                }
            }
        }
    });
}
static RegisterShipInitFunc registerRecruitment(RegisterRecruitment);
} // namespace

void Tesseract_DefaultDifficulty(TesseractDifficulty* out) {
    *out = defaultRules;
}

u8 Tesseract_RuleChoice(const TesseractDifficulty* rules, u8 rule) {
    if (rule >= TESS_RULE_COUNT) return 0;
    if (!rules || rules->version != defaultRules.version || rules->choices[rule] > 2) {
        return defaultRules.choices[rule];
    }
    return rules->choices[rule];
}

u8 Tesseract_DifficultyScore(const TesseractDifficulty* rules) {
    if (!rules || rules->version != defaultRules.version) return 0;
    u8 score = 0;
    for (u8 rule = 0; rule < TESS_RULE_COUNT; ++rule) {
        score += Tesseract_RuleChoice(rules, rule) * ((rule == TESS_RULE_DAMAGE || rule == TESS_RULE_HEALTH) ? 2 : 1);
    }
    return score;
}

const char* Tesseract_DifficultyRank(const TesseractDifficulty* rules) {
    if (!rules || rules->version != defaultRules.version) return "Legacy";
    const u8 points = Tesseract_DifficultyScore(rules);
    if (points < 4) return "Cucco";
    if (points < 6) return "Adventurer";
    if (points < 8) return "Knight";
    if (points < 11) return "Hero";
    return points < 14 ? "Sage" : "Grand Sage";
}

const char* Tesseract_RuleLabel(u8 rule) {
    static const char* const labels[] = { "Enemy damage", "Enemy HP", "Ally recovery", "Supply healing", "Reserve XP" };
    static_assert(ARRAY_COUNT(labels) == TESS_RULE_COUNT);
    return rule < TESS_RULE_COUNT ? labels[rule] : "";
}

const char* Tesseract_RuleValue(const TesseractDifficulty* rules, u8 rule) {
    static const char* const values[][3] = {
        { "75%", "100%", "125%" }, { "75%", "100%", "125%" }, { "Full HP", "Half HP", "Minimal" },
        { "125%", "100%", "75%" }, { "Full", "Half", "None" },
    };
    static_assert(ARRAY_COUNT(values) == TESS_RULE_COUNT);
    return rule < TESS_RULE_COUNT ? values[rule][Tesseract_RuleChoice(rules, rule)] : "";
}

s32 Tesseract_ScaleRuleValue(s32 value, u8 rule) {
    if (!gSaveContext.ship.tesseractEnabled || value <= 0 ||
        (rule != TESS_RULE_HEALTH && rule != TESS_RULE_DAMAGE && rule != TESS_RULE_SUPPLIES)) return value;
    const int choice = Tesseract_RuleChoice(&gSaveContext.ship.tesseract.difficulty, rule);
    const int quarters = rule == TESS_RULE_SUPPLIES ? 5 - choice : 3 + choice;
    return static_cast<s32>(std::clamp<s64>((static_cast<s64>(value) * quarters + 2) / 4, 1, INT32_MAX));
}

u32 Tesseract_ClearCount(const TesseractCampaign* campaign) {
    return campaign->cycle + static_cast<u32>(campaign->completed && campaign->cycle != UINT32_MAX);
}

const TesseractClearRecord* Tesseract_GetClear(u32 index) {
    const auto& campaign = gSaveContext.ship.tesseract;
    if (!gSaveContext.ship.tesseractEnabled || !campaign.gear.repeatable || index < campaign.legacyClears) return nullptr;
    const auto& entries = campaign.gear.repeatable->clears;
    const auto record = std::lower_bound(entries.begin(), entries.end(), index,
                                         [](const TesseractClearRecord& entry, u32 cycle) { return entry.cycle < cycle; });
    return record != entries.end() && record->cycle == index ? &*record : nullptr;
}

void Tesseract_DefaultCampaign(TesseractCampaign* out, u8 lead, u8 outfit) {
    TesseractCampaign& campaign = *out;
    campaign = {};
    campaign.rulesVersion = 1;
    campaign.difficulty = defaultRules;
    campaign.difficulty.version = 0;
    campaign.lead = lead < TESS_LEAD_COUNT ? lead : TESS_LEAD_LINK;
    campaign.ownedOutfits = (1 << TESS_OUTFIT_FOREST) | (1 << TESS_OUTFIT_TRAIL) | (1 << TESS_OUTFIT_WAYFARER);
    campaign.outfit = outfit < TESS_STARTING_OUTFIT_COUNT ? outfit : TESS_OUTFIT_FOREST;
    for (auto& fighter : campaign.fighters) {
        fighter.level = 1;
    }
    for (u8 recruit = TESS_RECRUIT_RAURU; recruit < TESS_RECRUIT_COUNT; ++recruit) {
        campaign.tactics[recruit][0] = TESS_TACTIC_INTERRUPT;
        campaign.tactics[recruit][1] = TESS_TACTIC_FOCUS;
        campaign.tactics[recruit][2] = TESS_TACTIC_ATTACK;
        campaign.tacticActions[recruit][0] = TESS_ACTION_SIGNATURE;
        campaign.tacticTargets[recruit][1] = TESS_TARGET_LINK;
    }
    for (u8 recruit : { TESS_RECRUIT_ZORA_SHOPKEEPER, TESS_RECRUIT_KING_ZORA, TESS_RECRUIT_CUCCO_LADY,
                        TESS_RECRUIT_GRANNY, TESS_RECRUIT_LAKESIDE_SCIENTIST, TESS_RECRUIT_GURU_GURU,
                        TESS_RECRUIT_ZORA_COURIER }) {
        campaign.tactics[recruit][0] = TESS_TACTIC_ATTACK;
    }
    campaign.tactics[TESS_RECRUIT_MALON][0] = TESS_TACTIC_ALLY_SLOWED;
    campaign.tactics[TESS_RECRUIT_DAMPE][0] = TESS_TACTIC_CONCEALED;
    for (u8 recruit : { TESS_RECRUIT_TALON, TESS_RECRUIT_INGO, TESS_RECRUIT_EPONA, TESS_RECRUIT_DARUNIAS_SON,
                        TESS_RECRUIT_ROLLING_GORON, TESS_RECRUIT_FISHING_POND_OWNER,
                        TESS_RECRUIT_POE_COLLECTOR, TESS_RECRUIT_GERUDO_GUARD,
                        TESS_RECRUIT_ARCHERY_ATTENDANT, TESS_RECRUIT_TRAINING_GROUND_ATTENDANT,
                        TESS_RECRUIT_WANDERING_POE, TESS_RECRUIT_SKULLTULA_FAMILY }) {
        campaign.tactics[recruit][0] = TESS_TACTIC_ATTACK;
    }
    campaign.tactics[TESS_RECRUIT_STALFOS_CHALLENGER][0] = TESS_TACTIC_GUARD_UP;
}

void Tesseract_InitCampaign(u8 lead, u8 outfit) {
    gSaveContext.ship.tesseractEnabled = true;
    Tesseract_DefaultCampaign(&gSaveContext.ship.tesseract, lead, outfit);
    // Install the extra priority only on creation. Loading old files and inheriting NG+ keep saved rows intact.
    auto& campaign = gSaveContext.ship.tesseract;
    for (u8 id = TESS_RECRUIT_RAURU; id < TESS_RECRUIT_COUNT; ++id) {
        for (int row = TESS_TACTIC_ROWS - 1; row > 0; --row) {
            campaign.tactics[id][row] = campaign.tactics[id][row - 1];
            campaign.tacticTargets[id][row] = campaign.tacticTargets[id][row - 1];
            campaign.tacticActions[id][row] = campaign.tacticActions[id][row - 1];
        }
        campaign.tactics[id][0] = TESS_TACTIC_ATTACK;
        campaign.tacticTargets[id][0] = TESS_TARGET_NEAREST;
        campaign.tacticActions[id][0] = TESS_ACTION_BURST_NAMED;
    }
    auto& pending = Tesseract_ActivePending();
    pending.copies.clear();
    pending.clears.clear();
    gSaveContext.ship.tesseract.gear.repeatable = &pending;
    Tesseract_CancelTrial();
}

void Tesseract_InitRun(u8 lead, u8 outfit, u8 mode, const char* seed) {
    Tesseract_InitCampaign(lead, outfit);
    auto& campaign = gSaveContext.ship.tesseract;
    campaign.mode = mode;
    campaign.seed = SohUtils::Hash(seed);
    snprintf(campaign.seedText, sizeof(campaign.seedText), "%s", seed);
    campaign.rulesVersion = TESSERACT_NEW_RUN_RULES_VERSION;
    campaign.difficulty = defaultRules;
}

void Tesseract_InheritCampaign(const TesseractCampaign* source) {
    if (!source || !gSaveContext.ship.tesseractEnabled) return;
    auto& next = gSaveContext.ship.tesseract;
    next.cycle = source->cycle == UINT32_MAX ? UINT32_MAX : source->cycle + 1;
    next.rupees = source->rupees;
    next.ownedOutfits |= source->ownedOutfits;
    memcpy(next.wardrobeUnlocked, source->wardrobeUnlocked, sizeof(next.wardrobeUnlocked));
    memcpy(next.wardrobeEquipped, source->wardrobeEquipped, sizeof(next.wardrobeEquipped));
    next.recruits = source->recruits;
    next.learnedOrders = source->learnedOrders;
    next.difficulty = source->difficulty;
    next.legacyClears = source->legacyClears;
    if (source->gear.repeatable && next.gear.repeatable) {
        next.gear.repeatable->clears = source->gear.repeatable->clears;
    }
    memcpy(next.presets, source->presets, sizeof(next.presets));
    next.naviLook = source->naviLook;
    next.witnessedMeetings = source->witnessedMeetings;
    next.meetingsThisCycle = 0;
    next.ageDiscoveries = source->ageDiscoveries;
    next.naviKnown = source->naviKnown;
    next.naviHeard = source->naviHeard;
    memcpy(next.activeParty, source->activeParty, sizeof(next.activeParty));
    memcpy(next.tactics, source->tactics, sizeof(next.tactics));
    memcpy(next.tacticTargets, source->tacticTargets, sizeof(next.tacticTargets));
    memcpy(next.tacticActions, source->tacticActions, sizeof(next.tacticActions));
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        auto& fighter = next.fighters[id];
        const auto& prior = source->fighters[id];
        memcpy(fighter.permanent, prior.permanent, sizeof(fighter.permanent));
        fighter.upgrade = prior.upgrade;
        fighter.trialCleared = prior.upgrade;
        fighter.mastery = prior.mastery;
    }
}

void Tesseract_RestoreLegacySages(void) {
    if (Flags_GetEventChkInf(EVENTCHKINF_TIME_TRAVELED_TO_ADULT)) {
        gSaveContext.ship.tesseract.recruits |= 1ULL << TESS_RECRUIT_RAURU;
    }
    for (const auto& milestone : milestones) {
        bool reached = milestone.type == FLAG_EVENT_CHECK_INF
                           ? Flags_GetEventChkInf(milestone.flag)
                           : Flags_GetRandomizerInf(static_cast<RandomizerInf>(milestone.flag));
        if (reached) {
            gSaveContext.ship.tesseract.recruits |= 1ULL << milestone.recruit;
        }
    }
}

bool Tesseract_HasRecruit(u8 recruit) {
    return gSaveContext.ship.tesseractEnabled && IsRecruit(recruit) &&
           (gSaveContext.ship.tesseract.recruits & (1ULL << recruit));
}

bool Tesseract_ShowZeldaIdentity(void) {
    // Keep the reveal out of the roster and technique lists until her first appearance.
    return LINK_IS_CHILD && Tesseract_HasRecruit(TESS_RECRUIT_SHEIK) &&
           (gSaveContext.ship.tesseract.ageDiscoveries & (TESS_ZELDA_SEEN | TESS_ZELDA_GREETING));
}

bool Tesseract_CanRecruitCounterpart(void) {
    return gSaveContext.ship.tesseractEnabled &&
           (gSaveContext.ship.tesseract.recruits & heroPrerequisites) == heroPrerequisites;
}

bool Tesseract_UnlockRecruit(u8 recruit) {
    if (!gSaveContext.ship.tesseractEnabled || !IsRecruit(recruit) || Tesseract_HasRecruit(recruit) ||
        (recruit == TESS_RECRUIT_COUNTERPART && !Tesseract_CanRecruitCounterpart())) {
        return false;
    }
    auto& campaign = gSaveContext.ship.tesseract;
    Tesseract_AwardQuestXP();
    campaign.recruits |= 1ULL << recruit;
    if (recruit == TESS_RECRUIT_SHEIK) {
        campaign.learnedOrders |= TESS_ORDER_ENEMY_CASTING;
    } else if (recruit == TESS_RECRUIT_BIGGORON) {
        campaign.learnedOrders |= TESS_ORDER_ENEMY_GROUPED;
    } else if (recruit == TESS_RECRUIT_MALON) {
        campaign.learnedOrders |= TESS_ORDER_ALLY_SLOWED;
    } else if (recruit == TESS_RECRUIT_DAMPE) {
        campaign.learnedOrders |= TESS_ORDER_CONCEALED;
    } else if (recruit == TESS_RECRUIT_COUNTERPART) {
        campaign.ageDiscoveries |= LINK_IS_CHILD ? TESS_COUNTERPART_JOINED_CHILD : TESS_COUNTERPART_JOINED_ADULT;
    }
    return true;
}

bool Tesseract_IsInParty(u8 recruit) {
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    return Tesseract_HasRecruit(recruit) && (recruit == TESS_RECRUIT_NAVI || party[0] == recruit || party[1] == recruit);
}

bool Tesseract_SetPartySlot(u8 slot, u8 recruit) {
    auto& party = gSaveContext.ship.tesseract.activeParty;
    if (!gSaveContext.ship.tesseractEnabled || slot >= ARRAY_COUNT(party) || recruit == TESS_RECRUIT_NAVI ||
        (recruit != TESS_RECRUIT_NONE && !Tesseract_HasRecruit(recruit))) {
        return false;
    }
    const u8 previous = party[slot];
    if (recruit != TESS_RECRUIT_NONE && party[1 - slot] == recruit) {
        party[1 - slot] = party[slot];
    }
    party[slot] = recruit;
    if (previous != TESS_RECRUIT_NONE && !Tesseract_IsInParty(previous)) {
        Tesseract_ClearBreakwater(previous);
        if (previous == TESS_RECRUIT_NABOORU) TesseractGear::ClearKeptVow();
        if (previous == TESS_RECRUIT_NABOORU) TesseractGear::ClearGuardDrawbacks();
        if (previous == TESS_RECRUIT_IMPA) TesseractGear::ClearOathweight();
        if (previous == TESS_RECRUIT_DARUNIA) TesseractGear::ClearForgeBreak();
        if (previous == TESS_RECRUIT_DARUNIA) TesseractGear::ClearSlowAndSure();
        if (previous == TESS_RECRUIT_DARUNIA) TesseractGear::ClearMendedShield();
        if (previous == TESS_RECRUIT_DARUNIA) TesseractGear::ClearTremorMail();
        Tesseract_ForgetRookVictim(previous);
        if (previous == TESS_RECRUIT_DARUNIA) TesseractGear::ClearHeldSpark();
        if (previous == TESS_RECRUIT_SHEIK) TesseractGear::ClearWardNeedle();
        if (previous == TESS_RECRUIT_SHEIK) TesseractGear::ClearCrazegrip();
        Tesseract_ClearSharedWell(previous);
        Tesseract_ClearTetherSalveFighter(previous);
        Tesseract_ClearWatchfulFriend(previous);
        Tesseract_ClearShieldRelay(previous);
        Tesseract_ClearHammersong(previous);
        Tesseract_ClearWardensAnswer(previous);
        Tesseract_ClearBorrowedShield(previous);
        if (previous == TESS_RECRUIT_RUTO) TesseractGear::ClearRipplingLine();
        if (previous == TESS_RECRUIT_BIGGORON) {
            TesseractGear::ClearRelayCleave();
            TesseractGear::ClearFirstThrough();
        }
        if (previous == TESS_RECRUIT_NABOORU) TesseractGear::ClearCircleGuard();
        if (previous == TESS_RECRUIT_NABOORU) TesseractGear::ClearRuneplated();
        if (previous == TESS_RECRUIT_SARIA) TesseractGear::ClearOverwatcher();
        if (previous == TESS_RECRUIT_RUTO) TesseractGear::ClearStolenTime();
    }
    return true;
}

const char* Tesseract_PartyPresetConflict(const TesseractPartyPreset* preset) {
    if (!gSaveContext.ship.tesseractEnabled || !preset || !preset->saved) return "Empty preset";
    const auto& party = preset->activeParty;
    if (party[0] && party[0] == party[1]) return "Duplicate ally";
    for (u8 slot = 0; slot < ARRAY_COUNT(party); ++slot) {
        const u8 id = party[slot];
        if (!id) continue;
        if (id == TESS_RECRUIT_NAVI) return "Navi has her own slot";
        if (!Tesseract_HasRecruit(id)) return "Ally unavailable";
        for (u8 row = 0; row < TESS_TACTIC_ROWS; ++row) {
            const u8 tactic = preset->tactics[slot][row];
            if (!Tesseract_CanUseTactic(id, tactic) ||
                !Tesseract_ValidTacticRule(id, tactic, preset->tacticTargets[slot][row],
                                           preset->tacticActions[slot][row])) return "Order unavailable";
        }
    }
    return nullptr;
}

bool Tesseract_SavePartyPreset(u8 slot) {
    auto& campaign = gSaveContext.ship.tesseract;
    if (!gSaveContext.ship.tesseractEnabled || slot >= TESS_PRESET_COUNT) return false;
    TesseractPartyPreset next{};
    next.saved = true;
    for (u8 i = 0; i < ARRAY_COUNT(next.activeParty); ++i) {
        const u8 id = campaign.activeParty[i];
        if (id == TESS_RECRUIT_NONE) continue;
        if (!Tesseract_HasRecruit(id)) return false;
        next.activeParty[i] = id;
        memcpy(next.tactics[i], campaign.tactics[id], TESS_TACTIC_ROWS);
        memcpy(next.tacticTargets[i], campaign.tacticTargets[id], TESS_TACTIC_ROWS);
        memcpy(next.tacticActions[i], campaign.tacticActions[id], TESS_TACTIC_ROWS);
    }
    if (Tesseract_PartyPresetConflict(&next)) return false;
    campaign.presets[slot] = next;
    return true;
}

bool Tesseract_ApplyPartyPreset(u8 slot) {
    auto& campaign = gSaveContext.ship.tesseract;
    if (slot >= TESS_PRESET_COUNT) return false;
    const auto& preset = campaign.presets[slot];
    if (Tesseract_PartyPresetConflict(&preset)) return false;
    // Move retained fighters before replacing a slot so they keep their active effects.
    const u8 first = preset.activeParty[1] && campaign.activeParty[0] == preset.activeParty[1] ? 1 : 0;
    for (u8 i = 0; i < ARRAY_COUNT(preset.activeParty); ++i) {
        const u8 dest = first ^ i;
        const u8 id = preset.activeParty[dest];
        Tesseract_SetPartySlot(dest, id);
        if (!id) continue;
        memcpy(campaign.tactics[id], preset.tactics[dest], TESS_TACTIC_ROWS);
        memcpy(campaign.tacticTargets[id], preset.tacticTargets[dest], TESS_TACTIC_ROWS);
        memcpy(campaign.tacticActions[id], preset.tacticActions[dest], TESS_TACTIC_ROWS);
    }
    return true;
}

bool Tesseract_SetOutfit(u8 outfit) {
    auto& campaign = gSaveContext.ship.tesseract;
    if (!gSaveContext.ship.tesseractEnabled || outfit >= TESS_OUTFIT_COUNT || !(campaign.ownedOutfits & (1 << outfit))) {
        return false;
    }
    campaign.outfit = outfit;
    return true;
}

bool Tesseract_CanUseTactic(u8 recruit, u8 tactic) {
    if (!Tesseract_HasRecruit(recruit) || tactic >= TESS_TACTIC_COUNT) {
        return false;
    }
    const u64 learned = gSaveContext.ship.tesseract.learnedOrders;
    return (tactic != TESS_TACTIC_CASTING || (learned & TESS_ORDER_ENEMY_CASTING)) &&
           (tactic != TESS_TACTIC_GROUP || (learned & TESS_ORDER_ENEMY_GROUPED)) &&
           (tactic != TESS_TACTIC_ALLY_SLOWED || (learned & TESS_ORDER_ALLY_SLOWED)) &&
           (tactic != TESS_TACTIC_CONCEALED || (learned & TESS_ORDER_CONCEALED)) &&
           (tactic != TESS_TACTIC_WOUNDED || CanUsePartyPotion(recruit)) &&
           (tactic != TESS_TACTIC_DOWNED || CanLearnRevive(recruit));
}

bool Tesseract_IsRedPotionOrder(u8 recruit, u8 tactic, u8 target, u8 action) {
    return CanUsePartyPotion(recruit) && tactic == TESS_TACTIC_WOUNDED && target == TESS_TARGET_WOUNDED &&
           action == TESS_ACTION_RED_POTION;
}

bool Tesseract_IsReviveOrder(u8 recruit, u8 tactic, u8 target, u8 action) {
    return CanLearnRevive(recruit) && tactic == TESS_TACTIC_DOWNED && target == TESS_TARGET_DOWNED &&
           action == TESS_ACTION_REVIVE;
}

bool Tesseract_ValidTacticRule(u8 recruit, u8 tactic, u8 target, u8 action) {
    return (tactic < TESS_TACTIC_COUNT && tactic != TESS_TACTIC_WOUNDED && tactic != TESS_TACTIC_DOWNED &&
            target < TESS_TARGET_WOUNDED && (action < TESS_ACTION_COUNT || Tesseract_IsBurstAction(action))) ||
           Tesseract_IsRedPotionOrder(recruit, tactic, target, action) ||
           Tesseract_IsReviveOrder(recruit, tactic, target, action);
}

static const char* UnsupportedTacticCondition(u8 recruit, u8 tactic) {
    if (tactic == TESS_TACTIC_ALLY_SLOWED && (recruit == TESS_RECRUIT_SARIA || recruit == TESS_RECRUIT_DARUNIA)) {
        return "This ally can't react to Slow.";
    }
    if (tactic == TESS_TACTIC_CONCEALED && !Tesseract_CanRevealWithTechnique(recruit, TESS_ACTION_SIGNATURE)) {
        return "This ally can't reveal enemies.";
    }
    return nullptr;
}

bool Tesseract_CanEditTacticCondition(u8 recruit, u8 tactic) {
    return Tesseract_CanUseTactic(recruit, tactic) && !UnsupportedTacticCondition(recruit, tactic);
}

const char* Tesseract_TacticEditConflict(u8 recruit, u8 tactic, u8 target, u8 action) {
    // Save decoding and preset copying also accept the stored form of older rules.
    if (!Tesseract_CanUseTactic(recruit, tactic) || !Tesseract_ValidTacticRule(recruit, tactic, target, action)) {
        return "This rule is unavailable.";
    }
    if (const char* conflict = UnsupportedTacticCondition(recruit, tactic)) return conflict;
    return Tesseract_TacticActionConflict(recruit, tactic, action);
}

bool Tesseract_SetTacticRule(u8 recruit, u8 row, u8 tactic, u8 target, u8 action) {
    if (row >= TESS_TACTIC_ROWS || Tesseract_TacticEditConflict(recruit, tactic, target, action)) {
        return false;
    }
    auto& campaign = gSaveContext.ship.tesseract;
    campaign.tactics[recruit][row] = tactic;
    campaign.tacticTargets[recruit][row] = target;
    campaign.tacticActions[recruit][row] = action;
    return true;
}

u8 Tesseract_RedPotionStock(void) {
    const auto* items = gSaveContext.inventory.items;
    return static_cast<u8>(std::count(items + SLOT_BOTTLE_1, items + SLOT_BOTTLE_4 + 1, ITEM_POTION_RED));
}

void Tesseract_SetBottleContents(PlayState* play, u8 slot, u8 item) {
    if (slot < SLOT_BOTTLE_1 || slot > SLOT_BOTTLE_4) return;
    gSaveContext.inventory.items[slot] = item;
    // Fairy reservations belong to a particular bottle. Red Potion permission applies to future stock too.
    gSaveContext.ship.tesseract.fairyOwner[slot - SLOT_BOTTLE_1] = 0;
    for (auto* equips : { &gSaveContext.equips, &gSaveContext.childEquips, &gSaveContext.adultEquips }) {
        for (u8 button = 1; button < ARRAY_COUNT(equips->buttonItems); ++button) {
            if (equips->cButtonSlots[button - 1] != slot) continue;
            equips->buttonItems[button] = item;
            if (equips == &gSaveContext.equips) Interface_LoadItemIcon1(play, button);
        }
    }
}

bool Tesseract_AssignRedPotion(bool assigned) {
    if (!gSaveContext.ship.tesseractEnabled || (assigned && !Tesseract_RedPotionStock())) return false;
    gSaveContext.ship.tesseract.redPotionAssigned = assigned;
    return true;
}

bool Tesseract_UseRedPotion(PlayState* play, u8 provider, u8 recipient) {
    if (!play || !gSaveContext.ship.tesseractEnabled || !gSaveContext.ship.tesseract.redPotionAssigned ||
        (recipient != 0 && !Tesseract_IsInParty(recipient))) {
        return false;
    }
    auto* items = gSaveContext.inventory.items;
    auto* end = items + SLOT_BOTTLE_4 + 1;
    auto* potion = std::find(items + SLOT_BOTTLE_1, end, ITEM_POTION_RED);
    TesseractFighterSheet sheet{};
    if (potion == end || !Tesseract_GetFighterSheet(recipient, &sheet) || sheet.currentHp <= 0 ||
        sheet.currentHp >= sheet.hp) {
        return false;
    }
    using TesseractGear::PouchSuffix;
    using TesseractGear::SuffixBonus;
    using TesseractGear::UncommonSuffix;
    const s32 hpBefore = sheet.currentHp;
    const bool emergency = provider == TESS_RECRUIT_RAURU && hpBefore <= sheet.hp / 2;
    const s32 missing = sheet.hp - hpBefore;
    s32 amount = missing;
    if (recipient == 0) {
        int bonus = SuffixBonus(recipient, UncommonSuffix::PackedSatchel) +
                    SuffixBonus(provider, UncommonSuffix::FreshBandage);
        if (Tesseract_RecentlyRevived(play, recipient)) bonus += SuffixBonus(provider, PouchSuffix::FirstAid);
        const int rescue = SuffixBonus(provider, PouchSuffix::RescueBow);
        TesseractFighterSheet caster{};
        if (rescue && Tesseract_GetFighterSheet(provider, &caster) && caster.currentHp > 0 &&
            caster.currentHp <= caster.hp / 4) {
            bonus += rescue;
        }
        if (std::find(potion + 1, end, ITEM_POTION_RED) == end) {
            bonus += SuffixBonus(provider, PouchSuffix::LastRemedy);
        }
        amount = std::min<int>(MAX_HEALTH * (100 + bonus) / 100, missing);
        amount = std::min(missing, Tesseract_ScaleRuleValue(amount, TESS_RULE_SUPPLIES));
        Health_ChangeBy(play, static_cast<s16>(amount));
        Tesseract_GetFighterSheet(recipient, &sheet);
        if (sheet.currentHp <= hpBefore) return false;
    } else if (Tesseract_ChangeFighterHealth(play, recipient, Tesseract_ScaleRuleValue(amount, TESS_RULE_SUPPLIES)) <= hpBefore) {
        return false;
    }

    Tesseract_ClearRecentRevival(recipient);
    Tesseract_SetBottleContents(play, static_cast<u8>(potion - items), ITEM_BOTTLE);
    Tesseract_CreatureSupplyCommitted(play, provider, true);
    Tesseract_TetherSalveCommitted(play, provider, recipient);
    if (emergency) Tesseract_EmergencyPotionCommitted(play, recipient);
    return true;
}

u8 Tesseract_BottleFairyOwner(u8 slot) {
    if (!gSaveContext.ship.tesseractEnabled || slot < SLOT_BOTTLE_1 || slot > SLOT_BOTTLE_4 ||
        gSaveContext.inventory.items[slot] != ITEM_FAIRY) return 0;
    return gSaveContext.ship.tesseract.fairyOwner[slot - SLOT_BOTTLE_1];
}

bool Tesseract_HasAssignedFairy(u8 fighter) {
    for (u8 slot = SLOT_BOTTLE_1; slot <= SLOT_BOTTLE_4; ++slot) {
        if (Tesseract_BottleFairyOwner(slot) == fighter + 1) return true;
    }
    return false;
}

u8 Tesseract_UnassignedFairyStock(void) {
    u8 stock = 0;
    for (u8 slot = SLOT_BOTTLE_1; slot <= SLOT_BOTTLE_4; ++slot) {
        if (gSaveContext.inventory.items[slot] == ITEM_FAIRY && !Tesseract_BottleFairyOwner(slot)) ++stock;
    }
    return stock;
}

bool Tesseract_AssignFairy(u8 fighter, bool assigned) {
    if (!gSaveContext.ship.tesseractEnabled || (fighter && !Tesseract_HasRecruit(fighter)) ||
        assigned == Tesseract_HasAssignedFairy(fighter)) return false;
    for (u8 slot = SLOT_BOTTLE_1; slot <= SLOT_BOTTLE_4; ++slot) {
        if (gSaveContext.inventory.items[slot] == ITEM_FAIRY &&
            Tesseract_BottleFairyOwner(slot) == (assigned ? 0 : fighter + 1)) {
            gSaveContext.ship.tesseract.fairyOwner[slot - SLOT_BOTTLE_1] = assigned ? fighter + 1 : 0;
            return true;
        }
    }
    return false;
}

bool Tesseract_ConsumeFighterFairy(PlayState* play, u8 fighter) {
    if (!play || !gSaveContext.ship.tesseractEnabled || (fighter && !Tesseract_IsInParty(fighter))) return false;
    if (fighter == TESS_RECRUIT_DARUNIA || (!fighter && gSaveContext.health <= 0)) TesseractGear::ClearForgeBreak();
    if (fighter == TESS_RECRUIT_DARUNIA || (!fighter && gSaveContext.health <= 0)) TesseractGear::ClearSlowAndSure();
    if (fighter == TESS_RECRUIT_DARUNIA || (!fighter && gSaveContext.health <= 0)) TesseractGear::ClearMendedShield();
    if (fighter == TESS_RECRUIT_DARUNIA || (!fighter && gSaveContext.health <= 0)) TesseractGear::ClearTremorMail();
    if (!fighter && gSaveContext.health <= 0) {
        Tesseract_ClearBreakwater(fighter);
        TesseractGear::ClearRooksTrade();
        TesseractGear::ClearHeldSpark();
        TesseractGear::ClearRelayCleave();
        TesseractGear::ClearFirstThrough();
        TesseractGear::ClearWardNeedle();
        Tesseract_ClearSharedWell(fighter);
        Tesseract_ClearWatchfulFriend(fighter);
        Tesseract_ClearShieldRelay(fighter);
        Tesseract_ClearHammersong(fighter);
        Tesseract_ClearWardensAnswer(fighter);
        Tesseract_ClearBorrowedShield(fighter);
    }
    u8 available = SLOT_NONE;
    for (u8 slot = SLOT_BOTTLE_1; slot <= SLOT_BOTTLE_4; ++slot) {
        if (gSaveContext.inventory.items[slot] != ITEM_FAIRY) continue;
        const u8 owner = Tesseract_BottleFairyOwner(slot);
        if (owner == fighter + 1) {
            Tesseract_SetBottleContents(play, slot, ITEM_BOTTLE);
            Tesseract_CreatureSupplyCommitted(play, fighter, false);
            return true;
        }
        if (!fighter && !owner && available == SLOT_NONE) available = slot;
    }
    if (available == SLOT_NONE) return false;
    const auto& equips = gSaveContext.equips;
    for (u8 button = 1; button < ARRAY_COUNT(equips.buttonItems); ++button) {
        const u8 slot = equips.cButtonSlots[button - 1];
        if (equips.buttonItems[button] == ITEM_FAIRY && slot >= SLOT_BOTTLE_1 && slot <= SLOT_BOTTLE_4 &&
            gSaveContext.inventory.items[slot] == ITEM_FAIRY && !Tesseract_BottleFairyOwner(slot)) {
            available = slot;
            break;
        }
    }
    Tesseract_SetBottleContents(play, available, ITEM_BOTTLE);
    Tesseract_CreatureSupplyCommitted(play, fighter, false);
    return true;
}
