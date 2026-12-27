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

void EmptyBottle(PlayState* play, u8 slot) {
    gSaveContext.inventory.items[slot] = ITEM_BOTTLE;
    gSaveContext.ship.tesseract.fairyOwner[slot - SLOT_BOTTLE_1] = 0;
    for (auto* equips : { &gSaveContext.equips, &gSaveContext.childEquips, &gSaveContext.adultEquips }) {
        for (u8 button = 1; button < ARRAY_COUNT(equips->buttonItems); ++button) {
            if (equips->cButtonSlots[button - 1] == slot) {
                equips->buttonItems[button] = ITEM_BOTTLE;
                if (equips == &gSaveContext.equips) Interface_LoadItemIcon1(play, button);
            }
        }
    }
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

void Tesseract_DefaultCampaign(TesseractCampaign* out, u8 lead, u8 outfit) {
    TesseractCampaign& campaign = *out;
    campaign = {};
    campaign.rulesVersion = 1;
    campaign.lead = lead < TESS_LEAD_COUNT ? lead : TESS_LEAD_LINK;
    campaign.ownedOutfits = (1 << TESS_OUTFIT_FOREST) | (1 << TESS_OUTFIT_TRAIL) | (1 << TESS_OUTFIT_WAYFARER);
    campaign.outfit = outfit < TESS_OUTFIT_COUNT ? outfit : TESS_OUTFIT_FOREST;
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
}

void Tesseract_InitCampaign(u8 lead, u8 outfit) {
    gSaveContext.ship.tesseractEnabled = true;
    Tesseract_DefaultCampaign(&gSaveContext.ship.tesseract, lead, outfit);
    auto& pending = Tesseract_ActivePending();
    pending.copies.clear();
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
}

void Tesseract_InheritCampaign(const TesseractCampaign* source) {
    if (!source || !gSaveContext.ship.tesseractEnabled) return;
    auto& next = gSaveContext.ship.tesseract;
    next.cycle = source->cycle == UINT32_MAX ? UINT32_MAX : source->cycle + 1;
    next.rupees = source->rupees;
    next.ownedOutfits |= source->ownedOutfits;
    next.recruits = source->recruits;
    next.learnedOrders = source->learnedOrders;
    next.naviLook = source->naviLook;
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
        gSaveContext.ship.tesseract.recruits |= 1u << TESS_RECRUIT_RAURU;
    }
    for (const auto& milestone : milestones) {
        bool reached = milestone.type == FLAG_EVENT_CHECK_INF
                           ? Flags_GetEventChkInf(milestone.flag)
                           : Flags_GetRandomizerInf(static_cast<RandomizerInf>(milestone.flag));
        if (reached) {
            gSaveContext.ship.tesseract.recruits |= 1u << milestone.recruit;
        }
    }
}

bool Tesseract_HasRecruit(u8 recruit) {
    return gSaveContext.ship.tesseractEnabled && IsRecruit(recruit) &&
           (gSaveContext.ship.tesseract.recruits & (1u << recruit));
}

bool Tesseract_CanRecruitCounterpart(void) {
    constexpr u16 required = (1u << TESS_RECRUIT_COUNTERPART) - (1u << TESS_RECRUIT_RAURU);
    return gSaveContext.ship.tesseractEnabled && (gSaveContext.ship.tesseract.recruits & required) == required;
}

bool Tesseract_UnlockRecruit(u8 recruit) {
    if (!gSaveContext.ship.tesseractEnabled || !IsRecruit(recruit) || Tesseract_HasRecruit(recruit) ||
        (recruit == TESS_RECRUIT_COUNTERPART && !Tesseract_CanRecruitCounterpart())) {
        return false;
    }
    auto& campaign = gSaveContext.ship.tesseract;
    Tesseract_AwardQuestXP();
    campaign.recruits |= 1u << recruit;
    if (recruit == TESS_RECRUIT_SHEIK) {
        campaign.learnedOrders |= TESS_ORDER_ENEMY_CASTING;
    } else if (recruit == TESS_RECRUIT_BIGGORON) {
        campaign.learnedOrders |= TESS_ORDER_ENEMY_GROUPED;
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
    const u8 learned = gSaveContext.ship.tesseract.learnedOrders;
    return (tactic != TESS_TACTIC_CASTING || (learned & TESS_ORDER_ENEMY_CASTING)) &&
           (tactic != TESS_TACTIC_GROUP || (learned & TESS_ORDER_ENEMY_GROUPED)) &&
           (tactic != TESS_TACTIC_WOUNDED || recruit == TESS_RECRUIT_RAURU) &&
           (tactic != TESS_TACTIC_DOWNED || CanLearnRevive(recruit));
}

bool Tesseract_IsRedPotionOrder(u8 recruit, u8 tactic, u8 target, u8 action) {
    return recruit == TESS_RECRUIT_RAURU && tactic == TESS_TACTIC_WOUNDED && target == TESS_TARGET_WOUNDED &&
           action == TESS_ACTION_RED_POTION;
}

bool Tesseract_IsReviveOrder(u8 recruit, u8 tactic, u8 target, u8 action) {
    return CanLearnRevive(recruit) && tactic == TESS_TACTIC_DOWNED && target == TESS_TARGET_DOWNED &&
           action == TESS_ACTION_REVIVE;
}

bool Tesseract_ValidTacticRule(u8 recruit, u8 tactic, u8 target, u8 action) {
    return (tactic < TESS_TACTIC_COUNT && tactic != TESS_TACTIC_WOUNDED && tactic != TESS_TACTIC_DOWNED &&
            target < TESS_TARGET_WOUNDED && action < TESS_ACTION_COUNT) ||
           Tesseract_IsRedPotionOrder(recruit, tactic, target, action) ||
           Tesseract_IsReviveOrder(recruit, tactic, target, action);
}

bool Tesseract_SetTacticRule(u8 recruit, u8 row, u8 tactic, u8 target, u8 action) {
    if (row >= TESS_TACTIC_ROWS || !Tesseract_CanUseTactic(recruit, tactic) ||
        !Tesseract_ValidTacticRule(recruit, tactic, target, action)) {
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
        Health_ChangeBy(play, static_cast<s16>(amount));
        Tesseract_GetFighterSheet(recipient, &sheet);
        if (sheet.currentHp <= hpBefore) return false;
    } else if (Tesseract_ChangeFighterHealth(play, recipient, amount) <= hpBefore) {
        return false;
    }

    Tesseract_ClearRecentRevival(recipient);
    EmptyBottle(play, static_cast<u8>(potion - items));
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
            EmptyBottle(play, slot);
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
    EmptyBottle(play, available);
    Tesseract_CreatureSupplyCommitted(play, fighter, false);
    return true;
}
