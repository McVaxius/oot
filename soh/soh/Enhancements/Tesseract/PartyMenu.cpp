#include "PartyMenu.h"

#include <algorithm>
#include <libultraship/bridge/consolevariablebridge.h>
#include <string>
#include "Adventurers.h"
#include "Appearance.h"
#include "Campaign.h"
#include "Companions.h"
#include "DungeonEvents.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "GearMenu.h"
#include "NewGamePlus.h"
#include "Progression.h"
#include "Saria.h"
#include "Story.h"
#include "Wallet.h"
#include "soh/Enhancements/FileSelectEnhancements.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"
#include "soh/frame_interpolation.h"

extern "C" {
#include "global.h"
void KaleidoScope_DrawPlayerWork(PlayState* play);
extern int gPauseLinkFrameBuffer;
extern PlayState* gPlayState;
}

namespace {

enum class Page { Party, Orders, Presets, Rumors, Appearance, Navi, Stats, Techniques, Gear, Regions, Campaign,
                  Clears, Rebirth, Count };
enum class PresetView { List, Save, Apply };

constexpr const char* PageNames[] = { "Party", "Tactics",    "Presets", "Rumors",   "Appearance", "Navi", "Stats",
                                      "Techniques", "Gear", "Regions", "Campaign", "Clears",     "Rebirth" };
static_assert(ARRAY_COUNT(PageNames) == static_cast<int>(Page::Count));
constexpr int PartyRows = 8;
constexpr const char* Attributes[] = { "Strength", "Dexterity", "Intelligence", "Wisdom", "Stamina" };
static_assert(ARRAY_COUNT(Attributes) == TESS_STAT_COUNT);
constexpr const char* Conditions[] = { "Disabled",       "Enemy is winding up", "Leader has a target",
                                       "Enemy in reach", "Enemy is casting",    "Two or more enemies close together",
                                       "Ally is wounded", "Enemy's guard is up", "Enemy has an elemental weakness",
                                       "Downed ally", "Ally is slowed", "Enemy is concealed" };
constexpr const char* Targets[] = { "Nearest eligible enemy", "Leader's target", "Most wounded nearby ally",
                                    "Nearby downed ally" };
static_assert(ARRAY_COUNT(Conditions) == TESS_TACTIC_COUNT);
static_assert(ARRAY_COUNT(Targets) == TESS_TARGET_COUNT);

struct Rule {
    u8 condition;
    u8 target;
    u8 action;
};

struct Menu {
    bool open;
    Page page;
    int cursor;
    int partyCursor;
    int fighter;
    int fairyFighter;
    int editRow; // -1 outside the rule editor
    int field;
    Rule draft;
    int sheetView;
    u32 clearIndex;
    PresetView presetView;
    bool confirming;
    bool wardrobePurchase;
    bool wardrobeAlternate;
    bool marketView;
    u8 marketGood;
    const char* result;
};
Menu menu{};
bool fountainVisit = false;

int Wrap(int n, int count) {
    if (count <= 0) return 0;
    const int index = n % count;
    return index < 0 ? index + count : index;
}

const char* LeadName() {
    return TesseractGear::FighterName(TESS_RECRUIT_NONE);
}

const char* Name(u8 recruit) {
    if (recruit == TESS_RECRUIT_NONE) return "Empty";
    return Tesseract_HasRecruit(recruit) ? TesseractGear::FighterName(recruit) : "Unavailable";
}

const char* FighterName(u8 id) {
    return id == 0 ? LeadName() : Name(id);
}

const char* VisibleName(u8 recruit, size_t columns) {
    const char* name = Name(recruit);
    if (std::char_traits<char>::length(name) <= columns) return name;
    if (recruit == TESS_RECRUIT_SKULLTULA_FAMILY) return "Skulltula family member";
    if (recruit == TESS_RECRUIT_ARCHERY_ATTENDANT) return "Horseback archer";
    return name;
}

const char* VisibleFighterName(u8 id, size_t columns) {
    return id == TESS_RECRUIT_NONE ? LeadName() : VisibleName(id, columns);
}

const char* PartyRole(u8 recruit) {
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    if (recruit == TESS_RECRUIT_NONE) return "Lead";
    if (recruit == TESS_RECRUIT_NAVI) return "Fourth";
    if (recruit == party[0]) return "Ally 1";
    if (recruit == party[1]) return "Ally 2";
    return "Reserve";
}

struct Choices {
    u8 id[std::max<int>(TESS_RECRUIT_COUNT, TESS_NAVI_HINT_COUNT)]{};
    int count = 0;
    u8 At(int index) const {
        return index >= 0 && index < count ? id[index] : 0;
    }
};

Choices Available(Page page) {
    Choices choices;
    switch (page) {
        case Page::Party:
        case Page::Orders:
        case Page::Stats:
        case Page::Techniques:
        case Page::Rebirth:
        case Page::Appearance:
            if (page != Page::Party && page != Page::Orders) {
                choices.id[choices.count++] = 0;
            }
            for (u8 i = 1; i < TESS_RECRUIT_COUNT; ++i) {
                if (Tesseract_HasRecruit(i)) {
                    choices.id[choices.count++] = i;
                }
            }
            break;
        case Page::Navi:
            for (u8 i = 0; i < TESS_NAVI_HINT_COUNT; ++i) {
                if (Tesseract_NaviMemoryName(i)) {
                    choices.id[choices.count++] = i;
                }
            }
            break;
        default:
            break;
    }
    return choices;
}

bool IsQuestPage(PlayState* play) {
    return gSaveContext.ship.tesseractEnabled && gSaveContext.gameMode == GAMEMODE_NORMAL &&
           play->pauseCtx.state == 6 && play->pauseCtx.pageIndex == PAUSE_QUEST && play->pauseCtx.unk_1E4 == 0 &&
           play->pauseCtx.debugState == 0;
}

bool Safe(PlayState* play) {
    Player* player = GET_PLAYER(play);
    if (!player || player->actor.update == nullptr ||
        player->stateFlags1 &
            (PLAYER_STATE1_DEAD | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_CLIMBING_LADDER |
             PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_HANGING_OFF_LEDGE) ||
        player->stateFlags2 & PLAYER_STATE2_CRAWLING || play->transitionMode != TRANS_MODE_OFF ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->roomCtx.status != 0 || play->msgCtx.msgMode != 0 ||
        Play_InCsMode(play)) {
        return false;
    }
    if (Tesseract_RecruitEncounterFoe(play, false) || Tesseract_FindEventTarget(play, &player->actor)) return false;
    // Nearby hostile actors and boss arenas cover encounters that do not use the ordinary enemy music.
    for (const u8 category : { ACTORCAT_ENEMY, ACTORCAT_BOSS, ACTORCAT_NPC }) {
        for (Actor* actor = play->actorCtx.actorLists[category].head; actor; actor = actor->next) {
            if (actor->update && !Tesseract_IsTrialTarget(actor) && (actor->flags & ACTOR_FLAG_HOSTILE) &&
                (actor->room == -1 || actor->room == play->roomCtx.curRoom.num) &&
                (category == ACTORCAT_BOSS || (actor->xzDistToPlayer < 420.0f && ABS(actor->yDistToPlayer) < 180.0f))) {
                return false;
            }
        }
    }
    return true;
}

Rule ReadRule(u8 recruit, int row) {
    const auto& data = gSaveContext.ship.tesseract;
    return { data.tactics[recruit][row], data.tacticTargets[recruit][row], data.tacticActions[recruit][row] };
}

bool WriteRule(u8 recruit, int row, Rule rule) {
    return Tesseract_SetTacticRule(recruit, row, rule.condition, rule.target, rule.action);
}

const char* RuleEditConflict(u8 recruit, Rule rule) {
    return Tesseract_TacticEditConflict(recruit, rule.condition, rule.target, rule.action);
}

bool CanMoveRule(u8 recruit, Rule rule) {
    return Tesseract_CanUseTactic(recruit, rule.condition) &&
           Tesseract_ValidTacticRule(recruit, rule.condition, rule.target, rule.action);
}

void EnterPage(Page page) {
    menu.page = page;
    menu.cursor = page == Page::Party ? menu.partyCursor : 0;
    menu.editRow = -1;
    menu.fighter = 0;
    menu.fairyFighter = 0;
    menu.clearIndex = 0;
    menu.presetView = PresetView::List;
    menu.confirming = false;
    menu.wardrobePurchase = false;
    menu.wardrobeAlternate = true;
    menu.marketView = false;
    menu.marketGood = 0;
    menu.result = nullptr;
    Tesseract_ClearWardrobePreview();
    if (page == Page::Gear) {
        Tesseract_OpenGearMenu();
    }
    if (page == Page::Appearance) {
        menu.cursor = gSaveContext.ship.tesseract.outfit;
    }
}

int Direction(u16 pressed, u16 neg, u16 pos, int axis, int previous) {
    bool negative = (pressed & neg) || (axis <= -40 && previous > -40);
    bool positive = (pressed & pos) || (axis >= 40 && previous < 40);
    return static_cast<int>(positive) - static_cast<int>(negative);
}

int FighterDirection(u16 pressed, int horizontal) {
    const int jump = PartyRows * (static_cast<int>((pressed & BTN_CRIGHT) != 0) -
                                   static_cast<int>((pressed & BTN_CLEFT) != 0));
    return jump ? jump : horizontal;
}

void EditRule(u8 recruit, u16 pressed, int vertical, int horizontal) {
    const bool recovery = menu.draft.condition == TESS_TACTIC_WOUNDED || menu.draft.condition == TESS_TACTIC_DOWNED;
    menu.field = recovery ? 0 : Wrap(menu.field + vertical, 3);
    if (horizontal != 0) {
        menu.result = nullptr;
        if (menu.field == 0) {
            // OFF is always available. Never expose an undiscovered condition by stepping through its label.
            int next = menu.draft.condition;
            do {
                next = Wrap(next + horizontal, TESS_TACTIC_COUNT);
            } while (!Tesseract_CanEditTacticCondition(recruit, next));
            if (next == TESS_TACTIC_WOUNDED) {
                menu.draft.target = TESS_TARGET_WOUNDED;
                menu.draft.action = TESS_ACTION_RED_POTION;
            } else if (next == TESS_TACTIC_DOWNED) {
                menu.draft.target = TESS_TARGET_DOWNED;
                menu.draft.action = TESS_ACTION_REVIVE;
            } else if (recovery) {
                menu.draft.target = TESS_TARGET_NEAREST;
                menu.draft.action = TESS_ACTION_BASIC;
            }
            if (next == TESS_TACTIC_CONCEALED && !Tesseract_CanRevealWithTechnique(recruit, menu.draft.action)) {
                menu.draft.action = TESS_ACTION_SIGNATURE;
            }
            menu.draft.condition = next;
        } else if (menu.field == 1) {
            menu.draft.target = Wrap(menu.draft.target + horizontal, TESS_TARGET_WOUNDED);
        } else {
            const bool revealOnly = menu.draft.condition == TESS_TACTIC_CONCEALED &&
                                    Tesseract_CanRevealWithTechnique(recruit, TESS_ACTION_SIGNATURE);
            do {
                menu.draft.action = Wrap(menu.draft.action + horizontal, TESS_ACTION_COUNT);
            } while (revealOnly && !Tesseract_CanRevealWithTechnique(recruit, menu.draft.action));
        }
    }
    if (pressed & BTN_A) {
        if (WriteRule(recruit, menu.editRow, menu.draft)) {
            menu.result = nullptr;
            menu.editRow = -1;
        } else {
            const char* conflict = RuleEditConflict(recruit, menu.draft);
            menu.result = conflict ? conflict : "This rule is unavailable.";
        }
    } else if (pressed & BTN_B) {
        menu.result = nullptr;
        menu.editRow = -1;
    }
}

void UpdateOrders(const Choices& choices, u16 pressed, int vertical, int horizontal) {
    const int pouchRow = choices.count ? 1 + TESS_TACTIC_ROWS : 0;
    menu.cursor = Wrap(menu.cursor + vertical, pouchRow + 2);
    if (vertical || horizontal || (pressed & (BTN_CRIGHT | BTN_CLEFT))) menu.result = nullptr;
    if (menu.cursor == pouchRow + 1) {
        const auto fighters = Available(Page::Stats);
        menu.fairyFighter = Wrap(menu.fairyFighter + FighterDirection(pressed, horizontal), fighters.count);
        if (pressed & BTN_A) {
            const u8 fighter = fighters.At(menu.fairyFighter);
            const bool assign = !Tesseract_HasAssignedFairy(fighter);
            menu.result = Tesseract_AssignFairy(fighter, assign) ? (assign ? "Fairy assigned." : "Fairy unassigned.")
                                                               : "No unassigned fairy.";
        }
        return;
    }
    if (menu.cursor == pouchRow) {
        if (pressed & BTN_A) {
            const bool assign = !gSaveContext.ship.tesseract.redPotionAssigned;
            menu.result = Tesseract_AssignRedPotion(assign) ? (assign ? "Potion assigned." : "Potion unassigned.")
                                                          : "No Red Potion in a bottle.";
        }
        return;
    }
    if (menu.cursor == 0) {
        menu.fighter = Wrap(menu.fighter + FighterDirection(pressed, horizontal), choices.count);
        return;
    }
    u8 recruit = choices.At(menu.fighter);
    int row = menu.cursor - 1;
    if (pressed & BTN_A) {
        menu.result = nullptr;
        menu.editRow = row;
        menu.draft = ReadRule(recruit, row);
        menu.field = 0;
        return;
    }
    int other = row + static_cast<int>((pressed & BTN_CDOWN) != 0) - static_cast<int>((pressed & BTN_CUP) != 0);
    if (other >= 0 && other < TESS_TACTIC_ROWS && other != row) {
        const Rule first = ReadRule(recruit, row);
        const Rule second = ReadRule(recruit, other);
        if (CanMoveRule(recruit, first) && CanMoveRule(recruit, second)) {
            auto& data = gSaveContext.ship.tesseract;
            std::swap(data.tactics[recruit][row], data.tactics[recruit][other]);
            std::swap(data.tacticTargets[recruit][row], data.tacticTargets[recruit][other]);
            std::swap(data.tacticActions[recruit][row], data.tacticActions[recruit][other]);
            menu.cursor = other + 1;
            menu.result = "Rule moved.";
        } else {
            menu.result = "Edit unavailable rules first.";
        }
    }
}

void UpdatePresets(PlayState* play, u16 pressed, int vertical, int horizontal) {
    if (menu.presetView == PresetView::List) {
        if (vertical) {
            menu.cursor = Wrap(menu.cursor + vertical, TESS_PRESET_COUNT);
            menu.result = nullptr;
        }
        if (pressed & BTN_CRIGHT) {
            menu.presetView = PresetView::Save;
            menu.result = nullptr;
        } else if (pressed & BTN_A) {
            if (gSaveContext.ship.tesseract.presets[menu.cursor].saved) {
                menu.presetView = PresetView::Apply;
                menu.result = nullptr;
            } else {
                menu.result = "Empty preset. C-Right to save.";
            }
        }
        menu.fighter = 0;
        menu.field = 0;
        return;
    }
    if (pressed & BTN_B) {
        menu.presetView = PresetView::List;
        menu.result = nullptr;
        return;
    }
    menu.fighter = Wrap(menu.fighter + horizontal, 2);
    menu.field = Wrap(menu.field + vertical, TESS_TACTIC_ROWS);
    if (!(pressed & BTN_A)) return;
    if (!Safe(play)) {
        menu.result = "Find a safe place first.";
        return;
    }
    const bool saving = menu.presetView == PresetView::Save;
    if (!saving) {
        const auto& preset = gSaveContext.ship.tesseract.presets[menu.cursor];
        menu.result = Tesseract_PartyPresetConflict(&preset);
        if (menu.result) return;
    }
    if (!(saving ? Tesseract_SavePartyPreset(menu.cursor) : Tesseract_ApplyPartyPreset(menu.cursor))) {
        menu.result = saving ? "Check the current lineup and tactics." : "The preset could not be applied.";
        return;
    }
    Play_PerformSave(play);
    menu.presetView = PresetView::List;
    menu.result = saving ? "Preset saved." : "Preset applied.";
}

u8 WardrobePart() {
    return menu.cursor == 0 ? TESS_WARDROBE_LOOK : TESS_WARDROBE_ACCESSORY;
}

bool OutfitOwned(u8 outfit) {
    return (gSaveContext.ship.tesseract.ownedOutfits & (1 << outfit)) != 0;
}

void RefreshWardrobePreview(u8 fighter) {
    TesseractWardrobeInfo info{};
    if (!fighter || !Tesseract_GetWardrobeInfo(fighter, &info)) {
        Tesseract_ClearWardrobePreview();
        return;
    }
    const u8 part = WardrobePart();
    u8 shown = info.equipped & ~part;
    if (menu.wardrobeAlternate) shown |= part;
    Tesseract_PreviewWardrobe(fighter, shown);
}

void UpdateWardrobe(PlayState* play, const Choices& choices, u16 pressed, int vertical, int horizontal) {
    u8 fighter = choices.At(menu.fighter);
    if (menu.wardrobePurchase) {
        if (pressed & BTN_B) {
            menu.wardrobePurchase = false;
            return;
        }
        if (!(pressed & BTN_A)) return;
        menu.wardrobePurchase = false;
        TesseractWardrobeInfo info{};
        const u32 price = fighter && Tesseract_GetWardrobeInfo(fighter, &info) ? info.accessoryPrice : 0;
        if (!Safe(play)) {
            menu.result = "Find a safe place first.";
        } else if (Tesseract_GetRupees() < price) {
            menu.result = "Not enough rupees.";
        } else if (fighter ? Tesseract_BuyWardrobeAccessory(fighter)
                           : Tesseract_BuyOutfit(static_cast<u8>(menu.cursor))) {
            menu.result = "Purchased.";
            Play_PerformSave(play);
        } else {
            menu.result = fighter ? "Purchase unavailable for this file." : "Check the price and save slot.";
        }
        RefreshWardrobePreview(fighter);
        return;
    }
    const int moveFighter = FighterDirection(pressed, horizontal);
    if (moveFighter) {
        menu.fighter = Wrap(menu.fighter + moveFighter, choices.count);
        fighter = choices.At(menu.fighter);
        menu.cursor = fighter ? 0 : gSaveContext.ship.tesseract.outfit;
    }
    menu.cursor = Wrap(menu.cursor + vertical, fighter ? 2 : TESS_OUTFIT_COUNT);
    if (moveFighter || vertical) {
        menu.wardrobeAlternate = true;
        menu.result = nullptr;
    }
    if (fighter && (pressed & BTN_CDOWN)) menu.wardrobeAlternate = !menu.wardrobeAlternate;
    if (pressed & BTN_A) {
        if (!Safe(play)) {
            menu.result = "Find a safe place first.";
            return;
        }
        TesseractWardrobeInfo info{};
        if (!fighter) {
            const u8 outfit = static_cast<u8>(menu.cursor);
            if (OutfitOwned(outfit)) {
                if (Tesseract_SetOutfit(outfit)) menu.result = "Equipped.";
            } else if (outfit == TESS_OUTFIT_MOONWEAVE) {
                menu.wardrobePurchase = true;
            } else {
                const char* requirement = Tesseract_OutfitRequirement(outfit);
                menu.result = requirement && *requirement ? requirement : "This outfit is unavailable.";
            }
        } else if (Tesseract_GetWardrobeInfo(fighter, &info)) {
            const u8 part = WardrobePart();
            if (info.unlocked & part) {
                const bool wear = !(info.equipped & part);
                if (Tesseract_SetWardrobe(fighter, part, wear)) {
                    menu.wardrobeAlternate = wear;
                    menu.result = wear ? "Equipped." : "Removed.";
                }
            } else if (part == TESS_WARDROBE_ACCESSORY && info.accessoryPrice > 0) {
                menu.wardrobePurchase = true;
            } else {
                menu.result = info.lookRequirement;
            }
        }
    }
    RefreshWardrobePreview(fighter);
}

void UpdatePage(PlayState* play, u16 pressed, int vertical, int horizontal) {
    Choices choices = Available(menu.page);
    if (menu.page == Page::Gear && (pressed & BTN_A)) {
        Tesseract_OpenGearMenu();
        return;
    }
    if (menu.page == Page::Stats || menu.page == Page::Techniques || menu.page == Page::Rebirth) {
        const int fighterDirection = FighterDirection(pressed, horizontal);
        menu.fighter = Wrap(menu.fighter + fighterDirection, choices.count);
        u8 id = choices.At(menu.fighter);
        if (fighterDirection || vertical) {
            menu.result = nullptr;
        }
        if (menu.page == Page::Stats) {
            if (pressed & BTN_A) {
                menu.sheetView = Wrap(menu.sheetView + 1, *Tesseract_CurrentSeedText() ? 3 : 2);
                menu.cursor = 0;
            } else if (menu.sheetView == 2) {
                int pages = static_cast<int>((std::string(Tesseract_CurrentSeedText()).size() + 244) / 245);
                menu.cursor = Wrap(menu.cursor + vertical, pages);
            }
        } else if (menu.page == Page::Techniques) {
            menu.cursor = Wrap(menu.cursor + vertical, TESS_ACTION_COUNT);
            if (id == 0 && menu.cursor == TESS_ACTION_PERSONAL) {
                menu.cursor += vertical < 0 ? -1 : 1;
            }
            if (pressed & BTN_A) {
                if (menu.cursor == TESS_ACTION_PERSONAL || menu.cursor == TESS_ACTION_MASTERY) {
                    const char* reason = Tesseract_StartTrial(id, menu.cursor == TESS_ACTION_MASTERY);
                    menu.result = reason ? reason : "Press Start to enter practice.";
                }
            } else if ((pressed & BTN_CDOWN) && *Tesseract_TrialObjective()) {
                Tesseract_CancelTrial();
                menu.result = "Trial cancelled.";
            }
        } else {
            menu.cursor = Wrap(menu.cursor + vertical, TESS_STAT_COUNT);
            TesseractFighterSheet sheet{};
            if ((pressed & BTN_A) && fountainVisit && Tesseract_GetFighterSheet(id, &sheet) && sheet.level == 100) {
                menu.confirming = true;
            }
        }
        return;
    }
    if (menu.page == Page::Navi && Tesseract_CanUseTechnique(TESS_RECRUIT_NAVI, TESS_ACTION_PERSONAL) &&
        (pressed & BTN_CRIGHT)) {
        const bool humanoid = !gSaveContext.ship.tesseract.naviLook;
        if (Tesseract_SetNaviLook(humanoid)) menu.result = humanoid ? "Humanoid fairy equipped." : "Compact fairy equipped.";
        return;
    }
    if (menu.page == Page::Orders) {
        UpdateOrders(choices, pressed, vertical, horizontal);
        return;
    }
    if (menu.page == Page::Appearance) {
        UpdateWardrobe(play, choices, pressed, vertical, horizontal);
        return;
    }
    if (menu.page == Page::Presets) {
        UpdatePresets(play, pressed, vertical, horizontal);
        return;
    }
    if (menu.page == Page::Regions) {
        if (menu.marketView && !vertical && horizontal) {
            menu.marketGood = static_cast<u8>(Wrap(menu.marketGood + horizontal, TESS_MARKET_GOOD_COUNT));
        } else if (vertical || horizontal) {
            menu.cursor = Wrap(menu.cursor + (vertical ? vertical : horizontal), static_cast<int>(Tesseract_RegionCount()));
            menu.marketGood = 0;
        }
        if (pressed & BTN_A) menu.marketView = !menu.marketView;
        return;
    }
    if (menu.page == Page::Clears) {
        const u32 count = Tesseract_ClearCount(&gSaveContext.ship.tesseract);
        const int direction = vertical ? vertical : horizontal;
        if (count && direction) {
            menu.clearIndex = direction > 0 ? (menu.clearIndex + 1) % count :
                              menu.clearIndex == 0      ? count - 1 : menu.clearIndex - 1;
        }
        return;
    }
    int count = menu.page == Page::Rumors ? static_cast<int>(Tesseract_GetRumorCount()) : choices.count;
    menu.cursor = Wrap(menu.cursor + vertical, count);
    if ((menu.page == Page::Navi || menu.page == Page::Party) && (vertical || horizontal)) menu.result = nullptr;
    if (!count) {
        return;
    }
    if (menu.page == Page::Party && horizontal) {
        const int pages = (count + PartyRows - 1) / PartyRows;
        const int page = Wrap(menu.cursor / PartyRows + horizontal, pages);
        menu.cursor = std::min(page * PartyRows + menu.cursor % PartyRows, count - 1);
    }
    if (menu.page == Page::Party) menu.partyCursor = menu.cursor;
    u8 id = choices.At(menu.cursor);
    if (menu.page == Page::Party && (pressed & (BTN_A | BTN_CRIGHT))) {
        const u8 slot = (pressed & BTN_A) ? 0 : 1;
        const bool remove = id == gSaveContext.ship.tesseract.activeParty[slot];
        if (id == TESS_RECRUIT_NAVI) {
            menu.result = "Navi has her own slot.";
        } else if (Tesseract_SetPartySlot(slot, remove ? TESS_RECRUIT_NONE : id)) {
            menu.result = remove ? (slot ? "Ally 2 emptied." : "Ally 1 emptied.") :
                                   (slot ? "Ally 2 assigned." : "Ally 1 assigned.");
        } else {
            menu.result = "The ally is unavailable.";
        }
    } else if (menu.page == Page::Navi && (pressed & BTN_A)) {
        if (Tesseract_ReplayNavi(id)) {
            SohFileSelect_SpeakAppearance("Hint queued. Press Start to hear it.");
            menu.open = false;
        } else {
            menu.result = "Find a safe place to hear the hint.";
        }
    }
}

enum class Ink { White, Gold, Sage };

void Text(GfxPrint& printer, int x, int y, const std::string& text, Ink ink = Ink::White) {
    switch (ink) {
        case Ink::Gold:
            GfxPrint_SetColor(&printer, 255, 218, 132, 255);
            break;
        case Ink::Sage:
            GfxPrint_SetColor(&printer, 154, 207, 187, 255);
            break;
        default:
            GfxPrint_SetColor(&printer, 242, 244, 235, 255);
            break;
    }
    GfxPrint_SetPosPx(&printer, x, y);
    GfxPrint_Printf(&printer, "%s", text.c_str());
}

void Lines(GfxPrint& printer, int y, std::string line, int columns = 34, int lastY = 187, Ink ink = Ink::White) {
    while (!line.empty() && y <= lastY) {
        size_t cut = line.size();
        if (cut > static_cast<size_t>(columns)) {
            cut = line.rfind(' ', columns);
            if (cut == std::string::npos || cut == 0) {
                cut = columns;
            }
        }
        Text(printer, 23, y, line.substr(0, cut), ink);
        line.erase(0, cut);
        line.erase(0, line.find_first_not_of(' '));
        y += 11;
    }
}

void Row(GfxPrint& printer, int y, const std::string& label, bool selected) {
    if (selected) {
        Text(printer, 15, y, ">", Ink::Gold);
    }
    Text(printer, 26, y, label, selected ? Ink::Gold : Ink::White);
}

void Footer(GfxPrint& printer, const char* first, const char* second = "L/R Page       B Back") {
    Text(printer, 18, 199, first, Ink::Sage);
    Text(printer, 18, 212, second);
}

std::string AllyLabel(int slot, u8 recruit, size_t nameColumns = 0) {
    const char* name = nameColumns ? VisibleName(recruit, nameColumns) : Name(recruit);
    return "Ally " + std::to_string(slot + 1) + "  " + name;
}

void DrawParty(GfxPrint& printer, const Choices& choices) {
    const auto& data = gSaveContext.ship.tesseract;
    Text(printer, 18, 42, std::string(LeadName()) + " leads", Ink::Sage);
    Text(printer, 18, 55, AllyLabel(0, data.activeParty[0], 28));
    Text(printer, 18, 67, AllyLabel(1, data.activeParty[1], 28));
    if (!choices.count) {
        Lines(printer, 90, "No allies have joined yet.");
        Footer(printer, "Explore to discover recruit rumors.");
        return;
    }
    const int first = (menu.cursor / PartyRows) * PartyRows;
    for (int i = first; i < choices.count && i < first + PartyRows; ++i) {
        const u8 id = choices.id[i];
        const int y = 84 + 11 * (i - first);
        Row(printer, y, VisibleName(id, 26), i == menu.cursor);
        Text(printer, 242, y, PartyRole(id), Ink::Sage);
    }
    const u8 selected = choices.At(menu.cursor);
    Text(printer, 242, 178, std::to_string(menu.cursor + 1) + "/" + std::to_string(choices.count), Ink::Sage);
    if (menu.result) {
        Text(printer, 18, 178, menu.result, Ink::Gold);
    } else if (data.fighters[selected].downed) {
        Text(printer, 18, 178, "Downed", Ink::Gold);
    } else if (Tesseract_IsInParty(selected)) {
        Text(printer, 18, 178, "Approach to Talk in safety.", Ink::Sage);
    }
    if (selected == TESS_RECRUIT_NAVI) {
        Footer(printer, "Navi keeps both ally slots free.", "D-Pad List    L/R Tab    B Back");
    } else {
        Footer(printer, "A Ally 1   C-Right Ally 2 (toggle)", "Left/Right List  L/R Tab  B Back");
    }
}

const char* ActionName(u8 recruit, u8 action) {
    if (action == TESS_ACTION_RED_POTION) return "Use Red Potion";
    if (action == TESS_ACTION_REVIVE) return "Revive (3 mana)";
    const char* name = Tesseract_TechniqueName(recruit, action);
    return name && *name ? name : "Unavailable";
}

std::string ActionStatus(u8 recruit, u8 action) {
    std::string label = ActionName(recruit, action);
    if (action != TESS_ACTION_RED_POTION && !Tesseract_CanUseTechnique(recruit, action)) {
        const auto level = action == TESS_ACTION_REVIVE && recruit == TESS_RECRUIT_RAURU ?
                               Tesseract_TechniqueLevel(TESS_ACTION_L10) : Tesseract_TechniqueLevel(action);
        label += level ? " (Lv " + std::to_string(level) + ")" : " (Trial)";
    }
    return label;
}

const char* ConditionSummary(u8 condition) {
    if (condition == TESS_TACTIC_GROUP) return "Grouped enemies";
    if (condition == TESS_TACTIC_ELEMENTAL_WEAKNESS) return "Enemy is weak to an element";
    return condition < ARRAY_COUNT(Conditions) ? Conditions[condition] : "Unavailable";
}

void DrawRuleDetail(GfxPrint& printer, int y, u8 recruit, Rule rule) {
    if (rule.condition == TESS_TACTIC_OFF) return;
    const char* target = rule.target < ARRAY_COUNT(Targets) ? Targets[rule.target] : "Unavailable";
    Text(printer, 26, y, target, Ink::Sage);
    const char* conflict = RuleEditConflict(recruit, rule);
    Lines(printer, y + 11, ActionStatus(recruit, rule.action), 35, conflict ? y + 11 : y + 22);
    if (conflict) Text(printer, 26, y + 22, conflict, Ink::Gold);
}

void DrawOrders(GfxPrint& printer, const Choices& choices) {
    const int pouchRow = choices.count ? 1 + TESS_TACTIC_ROWS : 0;
    const bool pouchSelected = menu.cursor == pouchRow;
    const bool fairySelected = menu.cursor == pouchRow + 1;
    const bool assigned = gSaveContext.ship.tesseract.redPotionAssigned;
    const u8 stock = Tesseract_RedPotionStock();
    const char* pouchHint = assigned ? "A Unassign Red Potion"
                                    : stock ? "A Assign Red Potion" : "Fill a bottle with Red Potion";
    const std::string pouch = assigned ? "Pouch   Red Potion x" + std::to_string(stock)
                                       : "Pouch   Unassigned (Red Potion x" + std::to_string(stock) + ")";
    const u8 fairyFighter = Available(Page::Stats).At(menu.fairyFighter);
    const bool fairyAssigned = Tesseract_HasAssignedFairy(fairyFighter);
    const u8 fairyStock = Tesseract_UnassignedFairyStock();
    const std::string fairy = std::string("Fairy   ") + VisibleFighterName(fairyFighter, 26);
    const std::string fairyStatus = fairyAssigned ? "Protected" : std::to_string(fairyStock) + " unassigned";
    const char* fairyHint = fairyAssigned ? "Left/Right Fighter   A Unassign"
                            : fairyStock ? "Left/Right Fighter   A Assign" : "Left/Right Fighter   No free fairy";
    if (!choices.count) {
        Lines(printer, 72, "Recruit an ally to set their tactics.");
        if (menu.result) Text(printer, 26, 158, menu.result, Ink::Gold);
        else if (fairySelected) Text(printer, 26, 158, fairyStatus, Ink::Sage);
        Row(printer, 171, pouch, pouchSelected);
        Row(printer, 183, fairy, fairySelected);
        Footer(printer, fairySelected ? fairyHint : pouchHint);
        return;
    }
    const u8 id = choices.At(menu.fighter);
    if (menu.editRow >= 0) {
        Text(printer, 19, 45, std::string(VisibleName(id, 26)) + "   Rule " + std::to_string(menu.editRow + 1), Ink::Gold);
        const char* labels[] = { "Condition", "Target", "Action" };
        const std::string values[] = { ConditionSummary(menu.draft.condition),
                                       menu.draft.target < ARRAY_COUNT(Targets) ? Targets[menu.draft.target] :
                                                                                "Unavailable",
                                       ActionStatus(id, menu.draft.action) };
        for (int i = 0; i < 3; ++i) {
            const int y = 65 + i * 34;
            Row(printer, y, labels[i], menu.field == i);
            Lines(printer, y + 13, values[i], 35, y + 24);
        }
        const char* message = menu.result ? menu.result : RuleEditConflict(id, menu.draft);
        if (message) Text(printer, 26, 179, message, Ink::Gold);
        Footer(printer,
               menu.draft.condition == TESS_TACTIC_WOUNDED || menu.draft.condition == TESS_TACTIC_DOWNED ?
                   "Left/Right Change condition" : "Up/Down Field    Left/Right Change",
               "A Save rule      B Cancel");
        return;
    }
    Row(printer, 47, std::string("< ") + Name(id) + " >", menu.cursor == 0);
    Text(printer, 26, 58, PartyRole(id), Ink::Sage);
    for (int i = 0; i < TESS_TACTIC_ROWS; ++i) {
        const Rule rule = ReadRule(id, i);
        const int y = 70 + 11 * i;
        Row(printer, y, std::to_string(i + 1) + "  " + ConditionSummary(rule.condition), menu.cursor == i + 1);
    }
    if (menu.result) {
        Text(printer, 26, 154, menu.result, Ink::Gold);
    } else if (menu.cursor > 0 && menu.cursor < pouchRow) {
        DrawRuleDetail(printer, 136, id, ReadRule(id, menu.cursor - 1));
    } else if (fairySelected) {
        Text(printer, 26, 154, fairyStatus, Ink::Sage);
    }
    Row(printer, 171, pouch, pouchSelected);
    Row(printer, 183, fairy, fairySelected);
    Footer(printer,
           fairySelected ? fairyHint : pouchSelected ? pouchHint :
           menu.cursor == 0 ? "Left/Right Fighter  C-L/R Jump" : "A Edit    C-Up/C-Down Reorder");
}

void DrawPresets(GfxPrint& printer) {
    const auto& data = gSaveContext.ship.tesseract;
    const auto& preset = data.presets[menu.cursor];
    if (menu.presetView == PresetView::List) {
        for (int slot = 0; slot < TESS_PRESET_COUNT; ++slot) {
            const char* status = data.presets[slot].saved ? "Saved" : "Empty";
            Row(printer, 47 + slot * 14, "Preset " + std::to_string(slot + 1) + "   " + status, menu.cursor == slot);
        }
        if (preset.saved) {
            Text(printer, 26, 137, AllyLabel(0, preset.activeParty[0], 26), Ink::Sage);
            Text(printer, 26, 150, AllyLabel(1, preset.activeParty[1], 26), Ink::Sage);
        }
        const char* message = menu.result ? menu.result : preset.saved ? Tesseract_PartyPresetConflict(&preset) : nullptr;
        if (message) Text(printer, 26, 178, message, Ink::Gold);
        Footer(printer, preset.saved ? "A Review apply  C-Right Review save" : "C-Right Review save");
        return;
    }
    const bool saving = menu.presetView == PresetView::Save;
    const char* verb = saving ? (preset.saved ? "Replace" : "Save") : "Apply";
    Text(printer, 18, 45, std::string(verb) + " preset " + std::to_string(menu.cursor + 1), Ink::Gold);
    const auto& party = saving ? data.activeParty : preset.activeParty;
    for (int slot = 0; slot < 2; ++slot) {
        Text(printer, 26, 58 + slot * 12, AllyLabel(slot, party[slot], 26), slot == menu.fighter ? Ink::Gold : Ink::Sage);
    }
    const u8 recruit = party[menu.fighter];
    if (recruit == TESS_RECRUIT_NONE || !Tesseract_HasRecruit(recruit)) {
        Text(printer, 26, 97, recruit == TESS_RECRUIT_NONE ? "No tactics in this slot." : "Fighter unavailable.");
    } else {
        for (int row = 0; row < TESS_TACTIC_ROWS; ++row) {
            const u8 condition = saving ? data.tactics[recruit][row] : preset.tactics[menu.fighter][row];
            Row(printer, 86 + 11 * row, std::to_string(row + 1) + "  " + ConditionSummary(condition), menu.field == row);
        }
        const Rule rule = saving ? ReadRule(recruit, menu.field) :
                          Rule{ preset.tactics[menu.fighter][menu.field], preset.tacticTargets[menu.fighter][menu.field],
                                preset.tacticActions[menu.fighter][menu.field] };
        DrawRuleDetail(printer, 151, recruit, rule);
    }
    const char* conflict = saving ? nullptr : Tesseract_PartyPresetConflict(&preset);
    const char* message = menu.result ? menu.result : conflict;
    if (message) Text(printer, 18, 184, message, Ink::Gold);
    Footer(printer, "Left/Right Ally     Up/Down Rule",
           saving ? "A Confirm save   B Cancel" : conflict ? "B Back" : "A Confirm apply   B Cancel");
}

std::string CycleLabel(u32 cycle) {
    return !cycle ? "Original" : "NG+" + std::to_string(cycle);
}

std::string RankLabel(const TesseractDifficulty& difficulty) {
    std::string rank = Tesseract_DifficultyRank(&difficulty);
    if (rank != "Legacy") rank += "  " + std::to_string(Tesseract_DifficultyScore(&difficulty)) + "/14";
    return rank;
}

void DrawCampaign(GfxPrint& printer) {
    const auto& data = gSaveContext.ship.tesseract;
    Text(printer, 18, 47, "Current cycle  " + CycleLabel(data.cycle), Ink::Gold);
    Text(printer, 18, 60, "Clears         " + std::to_string(Tesseract_ClearCount(&data)), Ink::Sage);
    Text(printer, 18, 73, "Rank           " + RankLabel(data.difficulty), Ink::Sage);
    for (u8 rule = 0; rule < TESS_RULE_COUNT; ++rule) {
        const int y = 99 + rule * 15;
        Text(printer, 18, y, Tesseract_RuleLabel(rule));
        Text(printer, 180, y, Tesseract_RuleValue(&data.difficulty, rule));
    }
    Text(printer, 18, 179, data.completed ? "Current cycle complete" : "Current cycle in progress", Ink::Sage);
    Footer(printer, "Rules stay with this save.");
}

void DrawClears(GfxPrint& printer) {
    const auto& data = gSaveContext.ship.tesseract;
    const u32 count = Tesseract_ClearCount(&data);
    if (!count) {
        Text(printer, 18, 54, "No completed cycles.");
        Footer(printer, "");
        return;
    }
    const u32 index = std::min(menu.clearIndex, count - 1);
    Text(printer, 18, 48, "Clear " + std::to_string(index + 1) + "/" + std::to_string(count), Ink::Gold);
    const auto* record = Tesseract_GetClear(index);
    Text(printer, 18, 71, "Cycle  " + CycleLabel(record ? record->cycle : index));
    if (record) {
        const auto* seedEnd = std::find(record->seedText, record->seedText + TESS_SEED_TEXT_SIZE, '\0');
        const std::string seed(record->seedText, seedEnd);
        Text(printer, 18, 86, std::string("Lead   ") + (record->lead == TESS_LEAD_LINKLE ? "Linkle" : "Link"));
        Text(printer, 18, 101, std::string("Mode   ") + Tesseract_ModeLabel(record->mode));
        Text(printer, 18, 116, "Seed   " + (seed.empty() ? std::string("Unavailable") : seed));
        Text(printer, 18, 131, "Rank   " + RankLabel(record->difficulty), Ink::Sage);
    } else {
        Text(printer, 18, 86, "Rank   Legacy", Ink::Sage);
    }
    Footer(printer, count > 1 ? "Up/Down Browse clears" : "");
}

void DrawRumors(GfxPrint& printer) {
    const size_t count = Tesseract_GetRumorCount();
    TesseractRumorInfo info{};
    if (!count || !Tesseract_GetRumorInfo(menu.cursor, &info)) {
        Lines(printer, 74, "You have not heard any leads yet.");
        Footer(printer, "");
        return;
    }
    Text(printer, 18, 46, "Discovered lead " + std::to_string(menu.cursor + 1) + " / " + std::to_string(count),
         Ink::Gold);
    if (info.region) Text(printer, 23, 61, info.region, Ink::Sage);
    if (info.total) {
        Text(printer, 23, 74, "Progress " + std::to_string(info.progress) + "/" + std::to_string(info.total),
             Ink::Sage);
    }
    if (info.clue) Lines(printer, info.objective ? 91 : 86, info.clue, 35, info.objective ? 124 : 187);
    if (info.objective) {
        Text(printer, 23, 138, "Next objective", Ink::Gold);
        Lines(printer, 151, info.objective, 35);
    }
    Footer(printer, count > 1 ? "Up/Down Read another lead" : "");
}

void DrawWardrobe(GfxPrint& printer, const Choices& choices) {
    const u8 fighter = choices.At(menu.fighter);
    Text(printer, 18, 44, std::string("< ") + FighterName(fighter) + " >", Ink::Gold);
    if (menu.wardrobePurchase) {
        Text(printer, 18, 148, "Purse " + std::to_string(Tesseract_GetRupees()) + " rupees", Ink::Sage);
    }
    if (!fighter) {
        const auto& data = gSaveContext.ship.tesseract;
        for (u8 outfit = 0; outfit < TESS_OUTFIT_COUNT; ++outfit) {
            const int y = 61 + 15 * outfit;
            const char* name = Tesseract_OutfitName(outfit);
            Row(printer, y, name ? name : "Unavailable", menu.cursor == outfit);
            if (outfit == data.outfit) Text(printer, 160, y, "Worn", Ink::Sage);
        }
        const u8 outfit = static_cast<u8>(menu.cursor);
        if (!OutfitOwned(outfit)) {
            const char* requirement = Tesseract_OutfitRequirement(outfit);
            if (requirement && *requirement) Lines(printer, menu.wardrobePurchase ? 162 : 149, requirement, 22);
        }
        if (menu.result && !menu.wardrobePurchase) Lines(printer, 176, menu.result, 35);
        if (menu.wardrobePurchase) {
            Footer(printer, "A Confirm purchase   B Cancel", "");
        } else {
            const char* hint = OutfitOwned(outfit)             ? "Up/Down Preview   A Equip" :
                               outfit == TESS_OUTFIT_MOONWEAVE ? "Up/Down Preview   A Buy" : "Up/Down Preview";
            Footer(printer, hint, "Left/Right Fighter  L/R Tab  B Back");
        }
        return;
    }
    Text(printer, 18, 58, PartyRole(fighter), Ink::Sage);
    TesseractWardrobeInfo info{};
    if (!Tesseract_GetWardrobeInfo(fighter, &info)) {
        Text(printer, 18, 85, "No discovered styles.");
        Footer(printer, "Left/Right Fighter    C-L/R Jump");
        return;
    }
    const char* labels[] = { info.look, info.accessory };
    for (int row = 0; row < ARRAY_COUNT(labels); ++row) {
        const u8 part = row == 0 ? TESS_WARDROBE_LOOK : TESS_WARDROBE_ACCESSORY;
        const int y = 78 + 27 * row;
        Row(printer, y, labels[row], menu.cursor == row);
        Text(printer, 26, y + 11, (info.equipped & part) ? "Worn" : (info.unlocked & part) ? "Owned" : "Locked",
             Ink::Sage);
    }
    const u8 part = WardrobePart();
    const bool owned = (info.unlocked & part) != 0;
    const bool purchasable = !owned && part == TESS_WARDROBE_ACCESSORY && info.accessoryPrice;
    if (purchasable) {
        Text(printer, 26, 132, "Price " + std::to_string(info.accessoryPrice) + " rupees", Ink::Sage);
    } else if (!owned && info.lookRequirement) {
        Lines(printer, 132, info.lookRequirement, 22, 154);
    }
    if (menu.result) Lines(printer, 176, menu.result, 35);
    if (menu.wardrobePurchase) {
        Footer(printer, "A Confirm purchase    B Cancel", "");
    } else {
        Text(printer, 18, 167, menu.wardrobeAlternate ? "Preview: selected style" : "Preview: standard", Ink::Sage);
        const char* hint = purchasable           ? "A Buy    C-Down Toggle preview" :
                           (info.equipped & part) ? "A Remove   C-Down Toggle preview" :
                           owned                ? "A Equip   C-Down Toggle preview" : "C-Down Toggle preview";
        Footer(printer, hint, "Left/Right Fighter  L/R Tab  B Back");
    }
}

void DrawRegions(GfxPrint& printer) {
    TesseractRegionSummary region{};
    if (!Tesseract_GetRegionSummary(static_cast<u8>(menu.cursor), menu.marketGood, &region)) {
        Text(printer, 18, 54, "No regional reports.");
        Footer(printer, "");
        return;
    }
    Text(printer, 18, 45, region.market, Ink::Gold);
    Text(printer, 248, 45, std::to_string(menu.cursor + 1) + "/" + std::to_string(Tesseract_RegionCount()), Ink::Sage);
    if (menu.marketView) {
        Text(printer, 18, 71, region.product, Ink::Gold);
        Text(printer, 248, 71, std::to_string(menu.marketGood + 1) + "/" + std::to_string(TESS_MARKET_GOOD_COUNT),
             Ink::Sage);
        Text(printer, 18, 87, "Bundle " + std::to_string(region.bundle) + "     Stock " + std::to_string(region.stock));
        Text(printer, 18, 103, "Buy " + std::to_string(region.buyPrice) + "      Sell " + std::to_string(region.sellPrice));
        if (region.marketCause) Lines(printer, 125, region.marketCause, 35, 180);
        Footer(printer, "Up/Down Region    Left/Right Item", "A Party      L/R Page       B Back");
    } else {
        Text(printer, 18, 71, region.party, Ink::Gold);
        if (region.destination) Lines(printer, 87, region.destination, 35, 109);
        if (region.job) Lines(printer, 123, region.job, 35, 145);
        if (region.status) Lines(printer, 159, region.status, 35, 181);
        Footer(printer, "Up/Down Region       A Market");
    }
}

void DrawStats(GfxPrint& p, const TesseractFighterSheet& s) {
    if (menu.sheetView == 2) {
        Text(p, 18, 75, "New Game+" + std::to_string(gSaveContext.ship.tesseract.cycle), Ink::Gold);
        const std::string seed = Tesseract_CurrentSeedText();
        size_t pages = (seed.size() + 244) / 245;
        Text(p, 18, 95, "Seed   " + std::to_string(menu.cursor + 1) + " / " + std::to_string(pages), Ink::Sage);
        size_t first = 245 * menu.cursor;
        for (size_t offset = 0; first + offset < seed.size() && offset < 245; offset += 35) {
            Text(p, 18, 108 + 11 * static_cast<int>(offset / 35), seed.substr(first + offset, 35));
        }
        Footer(p, pages > 1 ? "Up/Down Seed pages   A Attributes" : "A Attributes");
        return;
    }
    if (menu.sheetView == 1) {
        Text(p, 18, 70, "Affinity       Base  Added  Total", Ink::Sage);
        for (int i = 0; i < TESS_AFFINITY_COUNT; ++i) {
            int y = 84 + i * 10;
            Text(p, 18, y, Tesseract_AffinityName(i));
            Text(p, 138, y, std::to_string(s.innate[i]) + "%");
            Text(p, 186, y, std::to_string(s.effective[i] - s.innate[i]) + "%");
            Text(p, 240, y, std::to_string(s.effective[i]) + "%", Ink::Gold);
        }
        Text(p, 18, 179, "Armor " + std::to_string(s.armor) + "     Stagger " + std::to_string(s.stagger));
    } else {
        Text(p, 18, 70, "Stat         Base Grow Perm Gear All", Ink::Sage);
        for (int i = 0; i < TESS_STAT_COUNT; ++i) {
            int y = 85 + i * 12;
            Text(p, 18, y, Attributes[i]);
            Text(p, 123, y, std::to_string(s.base[i]));
            Text(p, 163, y, std::to_string(s.growth[i]));
            Text(p, 203, y, std::to_string(s.permanent[i]));
            Text(p, 244, y, std::to_string(s.gear[i]));
            Text(p, 276, y, std::to_string(s.total[i]), Ink::Gold);
        }
        Text(p, 18, 151,
             "HP " + std::to_string(s.hp) + "  Mana " + std::to_string(s.mana) + "  Power " + std::to_string(s.power) +
                 "%");
        Text(p, 18, 164, "Melee " + std::to_string(s.melee) + "   Spell power " + std::to_string(s.spell));
        Text(p, 18, 177,
             s.level == 100 ? "Level cap reached" : std::to_string(s.xp) + " / " + std::to_string(s.nextXp) + " XP",
             Ink::Sage);
    }
    Footer(p, menu.sheetView == 0            ? "Left/Right Fighter   A Resistances"
              : *Tesseract_CurrentSeedText() ? "Left/Right Fighter   A Seed"
                                             : "Left/Right Fighter   A Attributes");
}

constexpr const char* recruitTips[] = {
    "Step in front of a nearby ally to block a melee attack.",
    "Call out a hidden threat. The mark helps the lead once the path is clear.",
    "Warn the party when a visible enemy prepares to strike.",
    "Clear a nearby ally's slow. A Ranch Crook extends the call.",
    "Hold the line and push back a foe closing on the post.",
    "Deal extra damage when another fighter is on the opposite side of the foe.",
    "Kick a grounded foe back if the path behind it is safe.",
    "Roll into a foe, brace for a hit and withdraw toward the lead.",
    "Roll into a target and scatter nearby foes on safe ground.",
    "Block a heavy blow to make an opening for the lead.",
    "Fire a water shot to stop a caster before it releases a fireball.",
    "Shield a nearby ally from a hit. Assign a Red Potion to allow first aid.",
    "Anchor the defense in place and protect nearby allies.",
    "Expose a hidden Poe. The Grave Lantern prolongs the reveal.",
    "Clear poison or slow. Use Cucco Swarm to stagger vulnerable foes.",
    "Spend mana per dose to treat a poisoned ally.",
    "Give an ally temporary resistance against elemental damage.",
    "Hook a grounded foe and draw it closer over safe ground.",
    "Speed up a party member's action while they prepare it.",
    "Set a defensive post and cover an ally against close attacks.",
    "Guard an ally at a narrow approach without blocking the path.",
    "Weaken a Poe with a spirit shot and expose it to a follow-up hit.",
    "Turn a susceptible foe toward a decoy on one side.",
    "Bark at danger and draw a foe's attention with a close hit.",
    "Use a spear hit to open the target to the lead's next attack.",
    "Prioritize a ranged threat among the targets allowed by the order.",
    "Recognize a broken guard and strike quickly during the opening.",
    "Fire a decoy shot to turn a susceptible foe aside.",
    "Interrupt a windup with a nut. Set a wounded ally order to use the pouch.",
    "Plant your feet to draw attention. Regroup to move again.",
    "Free a nearby slowed ally and shield them against the next hit.",
    "Call out an approaching pack before it reaches the party.",
    "Draw attention and leave the enemy open to a follow-up strike.",
    "Strike a Stalfos shield to break its guard.",
    "Reach a distant slowed ally and remove the movement penalty.",
    "Cover a nearby caster or an ally preparing a support action.",
};
static_assert(ARRAY_COUNT(recruitTips) == TESS_RECRUIT_COUNT - TESS_RECRUIT_MIDO);

void DrawTechniques(GfxPrint& p, u8 id) {
    constexpr int visibleRows = 5;
    int first = menu.cursor >= visibleRows ? menu.cursor - visibleRows + 1 : 0;
    for (int i = first; i < TESS_ACTION_COUNT && i < first + visibleRows; ++i) {
        if (id == 0 && i == TESS_ACTION_PERSONAL)
            continue;
        bool available = Tesseract_CanUseTechnique(id, i);
        int y = 72 + (i - first) * 17;
        Row(p, y, ActionName(id, i), menu.cursor == i);
        const bool permanent = i == TESS_ACTION_PERSONAL || i == TESS_ACTION_MASTERY;
        Text(p, 228, y, available ? (permanent ? "Permanent" : "Ready") :
                                    "Lv " + std::to_string(Tesseract_TechniqueLevel(i)), Ink::Sage);
    }
    const char* objective = Tesseract_TrialObjective();
    if (menu.result) {
        Lines(p, 156, menu.result);
    } else if (objective && *objective) {
        Lines(p, 156, objective);
    } else if (id >= TESS_RECRUIT_MIDO && id < TESS_RECRUIT_COUNT && menu.cursor == TESS_ACTION_SIGNATURE) {
        Lines(p, 156, recruitTips[id - TESS_RECRUIT_MIDO]);
    } else if (menu.cursor == TESS_ACTION_PERSONAL || menu.cursor == TESS_ACTION_MASTERY) {
        if (menu.cursor == TESS_ACTION_PERSONAL) {
            Lines(p, 156, "Start in the Temple of Time nave. Each active fighter needs Lv 50 to clear.");
        } else {
            Lines(p, 156, id ? "Mastery in the Temple nave. Needs Lv 85 and this fighter's personal upgrade."
                             : "Lead mastery in the Temple nave. Needs Lv 85.");
        }
    } else {
        Text(p, 20, 161, std::string("Burst: ") + Tesseract_BurstName(id), Ink::Sage);
        Text(p, 20, 175, "Z + D-Right: Power Bursts", Ink::Sage);
    }
    Footer(p, (objective && *objective) ? "C-Down Cancel trial" : "Up/Down Move    Left/Right Fighter",
           "A Start trial    L/R Page    B Back");
}

void DrawRebirth(GfxPrint& p, u8 id, const TesseractFighterSheet& s) {
    int stat = menu.cursor;
    if (menu.confirming) {
        Text(p, 18, 70, std::string(Attributes[stat]) + " gains 1 permanently", Ink::Gold);
        Text(p, 18, 89, "Virtual level " + std::to_string(s.virtualLevel) + " > " + std::to_string(s.virtualLevel + 1));
        Text(p, 18, 103, "Actual level 100 > 1     XP > 0");
        Text(p, 18, 117,
             "Rebirths " + std::to_string(s.rebirths) + " > " + std::to_string(static_cast<u64>(s.rebirths) + 1));
        Text(p, 18, 133,
             std::string(Attributes[stat]) + " " + std::to_string(s.total[stat]) + " > " +
                 std::to_string(s.base[stat] + s.permanent[stat] + 1 + s.gear[stat]));
        Lines(p, 154, "Level growth resets. Gear and permanent techniques carry over.");
        Footer(p, "A Confirm and save", "B Keep current level");
        return;
    }
    for (int i = 0; i < TESS_STAT_COUNT; ++i) {
        int y = 76 + i * 16;
        Row(p, y, Attributes[i], stat == i);
        Text(p, 170, y, "+" + std::to_string(s.permanent[i]) + " > +" + std::to_string(s.permanent[i] + 1), Ink::Sage);
    }
    Text(p, 18, 162,
         menu.result      ? menu.result
         : s.level == 100 ? "Eligible for Rebirth"
                          : "Requires actual level 100",
         Ink::Gold);
    Footer(p, "Up/Down Stat    Left/Right Fighter", "A Review Rebirth    L/R Page  B Back");
}

int PageCount() {
    return static_cast<int>(Page::Count) - (fountainVisit ? 0 : 1);
}

void DrawPage(GfxPrint& printer) {
    const int at = static_cast<int>(menu.page);
    // At 320x240 full tab labels fit three at a time. Shoulder buttons remain in the same order on every page.
    Text(printer, 16, 17, std::string("< ") + PageNames[Wrap(at - 1, PageCount())], Ink::Sage);
    Text(printer, 120, 17, PageNames[at], Ink::Gold);
    std::string next = std::string(PageNames[Wrap(at + 1, PageCount())]) + " >";
    Text(printer, 305 - 8 * static_cast<int>(next.size()), 17, next, Ink::Sage);
    Choices choices = Available(menu.page);
    const auto& data = gSaveContext.ship.tesseract;
    switch (menu.page) {
        case Page::Rebirth:
        case Page::Stats:
        case Page::Techniques: {
            u8 id = choices.At(menu.fighter);
            TesseractFighterSheet sheet{};
            if (Tesseract_GetFighterSheet(id, &sheet)) {
                Text(printer, 18, 42, VisibleFighterName(id, 26), Ink::Gold);
                Text(printer, 233, 42, PartyRole(id), Ink::Sage);
                Text(printer, 18, 55,
                     "Actual level " + std::to_string(sheet.level) + "   Rebirths " + std::to_string(sheet.rebirths),
                     Ink::Sage);
                if (menu.page == Page::Stats && menu.sheetView != 2) {
                    Text(printer, 18, 188, "Virtual " + std::to_string(sheet.virtualLevel), Ink::Sage);
                }
                if (menu.page == Page::Stats) {
                    DrawStats(printer, sheet);
                } else if (menu.page == Page::Rebirth) {
                    DrawRebirth(printer, id, sheet);
                } else {
                    DrawTechniques(printer, id);
                }
            }
            break;
        }
        case Page::Party:
            DrawParty(printer, choices);
            break;
        case Page::Gear:
            Text(printer, 18, 64, "Equipment and shared inventory", Ink::Gold);
            Footer(printer, "A Open gear");
            break;
        case Page::Orders:
            DrawOrders(printer, choices);
            break;
        case Page::Presets:
            DrawPresets(printer);
            break;
        case Page::Regions:
            DrawRegions(printer);
            break;
        case Page::Campaign:
            DrawCampaign(printer);
            break;
        case Page::Clears:
            DrawClears(printer);
            break;
        case Page::Rumors:
            DrawRumors(printer);
            break;
        case Page::Appearance:
            DrawWardrobe(printer, choices);
            break;
        case Page::Navi: {
            const std::string total = "/" + std::to_string(TESS_NAVI_HINT_COUNT);
            Text(printer, 18, 47, "Found " + std::to_string(Tesseract_NaviKnownCount()) + total + "   Heard " +
                                      std::to_string(Tesseract_NaviHeardCount()) + total, Ink::Gold);
            if (!choices.count) {
                Lines(printer, 78, "Navi's hints appear here as you travel.");
            }
            constexpr int visibleRows = 7;
            const int first = (menu.cursor / visibleRows) * visibleRows;
            for (int i = first; i < choices.count && i < first + visibleRows; ++i) {
                const int y = 69 + 16 * (i - first);
                const u8 id = choices.id[i];
                Row(printer, y, Tesseract_NaviMemoryName(id), i == menu.cursor);
                Text(printer, 248, y, Tesseract_NaviMemoryHeard(id) ? "Heard" : "Found", Ink::Sage);
            }
            if (choices.count > visibleRows) {
                Text(printer, 236, 184, std::to_string(menu.cursor + 1) + "/" + std::to_string(choices.count), Ink::Sage);
            }
            const bool canSwitchLook = Tesseract_CanUseTechnique(TESS_RECRUIT_NAVI, TESS_ACTION_PERSONAL);
            if (canSwitchLook) {
                Text(printer, 18, 184, data.naviLook ? "Look: Humanoid fairy" : "Look: Compact fairy", Ink::Gold);
            }
            const char* hint = choices.count ? (canSwitchLook ? "A Queue hint    C-Right Look" : "A Queue hint")
                                             : (canSwitchLook ? "C-Right Switch look" : "");
            Footer(printer, menu.result ? menu.result : hint,
                   choices.count ? "Start Hear   L/R Tab   B Back" : "L/R Tab       B Back");
            break;
        }
        default:
            break;
    }
}

void SpeakFocus(bool entering) {
    if (!CVarGetInteger(CVAR_SETTING("A11yTTS"), 0)) return;
    std::string text;
    const auto add = [&text](const std::string& part) {
        if (part.empty()) return;
        if (!text.empty()) text += ". ";
        text += part;
    };
    if (entering) add(PageNames[static_cast<int>(menu.page)]);
    if (menu.result) {
        add(menu.result);
        SohFileSelect_SpeakAppearance(text.c_str());
        return;
    }
    const auto& data = gSaveContext.ship.tesseract;
    const Choices choices = Available(menu.page);
    const u8 fighter = choices.At(menu.fighter);
    const auto addRule = [&](u8 owner, Rule rule) {
        add(ConditionSummary(rule.condition));
        if (rule.condition != TESS_TACTIC_OFF && rule.target < ARRAY_COUNT(Targets)) add(Targets[rule.target]);
        if (rule.condition != TESS_TACTIC_OFF) {
            add(ActionStatus(owner, rule.action));
            if (const char* conflict = RuleEditConflict(owner, rule)) add(conflict);
        }
    };
    switch (menu.page) {
        case Page::Party: {
            if (entering) {
                add(std::string(LeadName()) + " leads");
                add(AllyLabel(0, data.activeParty[0]));
                add(AllyLabel(1, data.activeParty[1]));
            }
            const u8 selected = choices.At(menu.cursor);
            if (!selected) {
                add("No allies have joined yet");
            } else {
                add(Name(selected));
                add(selected == TESS_RECRUIT_NAVI ? "Fourth fighter" : PartyRole(selected));
                if (data.fighters[selected].downed) add("Downed");
                else if (Tesseract_IsInParty(selected)) add("Approach to Talk in safety.");
                if (selected == TESS_RECRUIT_NAVI) add("Navi keeps both ally slots free.");
            }
            break;
        }
        case Page::Orders: {
            const int pouch = choices.count ? TESS_TACTIC_ROWS + 1 : 0;
            if (menu.cursor == pouch) {
                add(data.redPotionAssigned ? "Red Potion assigned" : "Red Potion unassigned");
            } else if (menu.cursor == pouch + 1) {
                const u8 owner = Available(Page::Stats).At(menu.fairyFighter);
                add(std::string(FighterName(owner)) + (Tesseract_HasAssignedFairy(owner) ? " has a fairy" : " has no fairy"));
            } else {
                add(Name(fighter));
                if (menu.editRow >= 0) {
                    add("Editing rule " + std::to_string(menu.editRow + 1));
                    if (menu.field == 0) add(ConditionSummary(menu.draft.condition));
                    else if (menu.field == 1 && menu.draft.target < ARRAY_COUNT(Targets)) add(Targets[menu.draft.target]);
                    else if (menu.field == 2) add(ActionStatus(fighter, menu.draft.action));
                    if (const char* conflict = RuleEditConflict(fighter, menu.draft)) add(conflict);
                } else if (menu.cursor > 0) {
                    add("Rule " + std::to_string(menu.cursor));
                    addRule(fighter, ReadRule(fighter, menu.cursor - 1));
                } else {
                    add(PartyRole(fighter));
                }
            }
            break;
        }
        case Page::Presets: {
            const auto& preset = data.presets[menu.cursor];
            add("Preset " + std::to_string(menu.cursor + 1));
            const bool saving = menu.presetView == PresetView::Save;
            if (!saving && !preset.saved) {
                add("Empty");
                break;
            }
            const auto& party = saving ? data.activeParty : preset.activeParty;
            if (menu.presetView == PresetView::List) {
                add(AllyLabel(0, party[0]));
                add(AllyLabel(1, party[1]));
            } else {
                add(saving ? (preset.saved ? "Confirm replacement" : "Confirm save") : "Review before applying");
                add(AllyLabel(menu.fighter, party[menu.fighter]));
                const u8 owner = party[menu.fighter];
                if (Tesseract_HasRecruit(owner)) {
                    const Rule rule = saving ? ReadRule(owner, menu.field)
                                             : Rule{ preset.tactics[menu.fighter][menu.field],
                                                     preset.tacticTargets[menu.fighter][menu.field],
                                                     preset.tacticActions[menu.fighter][menu.field] };
                    add("Rule " + std::to_string(menu.field + 1));
                    addRule(owner, rule);
                }
                if (saving) add("A confirms. B cancels");
            }
            if (!saving) {
                const char* conflict = Tesseract_PartyPresetConflict(&preset);
                if (conflict) add(conflict);
            }
            break;
        }
        case Page::Rumors: {
            TesseractRumorInfo info{};
            if (Tesseract_GetRumorInfo(menu.cursor, &info)) {
                if (info.region) add(info.region);
                if (info.clue) add(info.clue);
                if (info.objective) add(info.objective);
                if (info.total) add(std::to_string(info.progress) + " of " + std::to_string(info.total) + " done");
            } else {
                add("No discovered rumors");
            }
            break;
        }
        case Page::Appearance: {
            add(FighterName(fighter));
            add(PartyRole(fighter));
            if (!fighter) {
                const u8 outfit = static_cast<u8>(menu.cursor);
                add(Tesseract_OutfitName(outfit));
                if (outfit == data.outfit) add("Worn");
                else if (OutfitOwned(outfit)) add("Owned");
                else add(Tesseract_OutfitRequirement(outfit));
            } else {
                TesseractWardrobeInfo info{};
                if (Tesseract_GetWardrobeInfo(fighter, &info)) {
                    const u8 part = WardrobePart();
                    add(part == TESS_WARDROBE_LOOK ? info.look : info.accessory);
                    if (info.equipped & part) add("Worn");
                    else if (info.unlocked & part) add("Owned");
                    else if (part == TESS_WARDROBE_LOOK && info.lookRequirement) add(info.lookRequirement);
                    else add(std::to_string(info.accessoryPrice) + " rupees");
                }
            }
            if (menu.wardrobePurchase) add("A confirms the purchase. B cancels");
            else if (fighter) add(menu.wardrobeAlternate ? "Previewing selected style" : "Previewing standard style");
            break;
        }
        case Page::Navi: {
            const u8 id = choices.At(menu.cursor);
            const char* hint = choices.count ? Tesseract_NaviMemoryName(id) : nullptr;
            add(hint ? hint : "No hints found");
            if (hint) add(Tesseract_NaviMemoryHeard(id) ? "Heard" : "Found");
            if (Tesseract_CanUseTechnique(TESS_RECRUIT_NAVI, TESS_ACTION_PERSONAL)) {
                add(data.naviLook ? "Humanoid fairy" : "Compact fairy");
            }
            break;
        }
        case Page::Stats:
        case Page::Techniques:
        case Page::Rebirth:
            add(FighterName(fighter));
            add(PartyRole(fighter));
            if (menu.page == Page::Techniques) {
                add(ActionStatus(fighter, menu.cursor));
                if (fighter >= TESS_RECRUIT_MIDO && fighter < TESS_RECRUIT_COUNT &&
                    menu.cursor == TESS_ACTION_SIGNATURE && !menu.result && !*Tesseract_TrialObjective()) {
                    add(recruitTips[fighter - TESS_RECRUIT_MIDO]);
                }
            } else if (menu.page == Page::Rebirth) {
                add(Attributes[menu.cursor]);
                TesseractFighterSheet sheet{};
                if (Tesseract_GetFighterSheet(fighter, &sheet) && sheet.level != 100) add("Requires actual level 100");
            } else {
                add(menu.sheetView == 0 ? "Attributes" : menu.sheetView == 1 ? "Resistances" : "Seed");
                TesseractFighterSheet sheet{};
                if (menu.sheetView == 0 && Tesseract_GetFighterSheet(fighter, &sheet)) {
                    add("Level " + std::to_string(sheet.level));
                    for (int stat = 0; stat < TESS_STAT_COUNT; ++stat) {
                        add(std::string(Attributes[stat]) + " " + std::to_string(sheet.total[stat]));
                    }
                } else if (menu.sheetView == 1 && Tesseract_GetFighterSheet(fighter, &sheet)) {
                    for (int affinity = 0; affinity < TESS_AFFINITY_COUNT; ++affinity) {
                        add(std::string(Tesseract_AffinityName(affinity)) + " " + std::to_string(sheet.effective[affinity]) + "%");
                    }
                } else if (menu.sheetView == 2) {
                    add(Tesseract_CurrentSeedText());
                }
            }
            if (menu.confirming) add("A confirms Rebirth. B cancels");
            break;
        case Page::Regions: {
            TesseractRegionSummary region{};
            if (!Tesseract_GetRegionSummary(static_cast<u8>(menu.cursor), menu.marketGood, &region)) break;
            add(region.market);
            if (menu.marketView) {
                add(region.product);
                add(std::to_string(region.bundle) + " per bundle");
                add(std::to_string(region.stock) + " bundles left. Buy for " + std::to_string(region.buyPrice) +
                    ", sell for " + std::to_string(region.sellPrice) + " rupees");
                if (region.marketCause) add(region.marketCause);
            } else {
                add(region.party);
                if (region.destination) add(region.destination);
                if (region.job) add(region.job);
                if (region.status) add(region.status);
            }
            break;
        }
        case Page::Campaign:
            add("Current cycle " + CycleLabel(data.cycle));
            add(std::to_string(Tesseract_ClearCount(&data)) + " completed clears");
            add("Rank " + RankLabel(data.difficulty));
            for (u8 rule = 0; rule < TESS_RULE_COUNT; ++rule) {
                add(std::string(Tesseract_RuleLabel(rule)) + " " + Tesseract_RuleValue(&data.difficulty, rule));
            }
            add(data.completed ? "Current cycle complete" : "Current cycle in progress");
            add("Rules stay with this save.");
            break;
        case Page::Clears: {
            const u32 count = Tesseract_ClearCount(&data);
            if (!count) {
                add("No completed cycles");
                break;
            }
            add("Clear " + std::to_string(menu.clearIndex + 1) + " of " + std::to_string(count));
            add(CycleLabel(menu.clearIndex));
            const auto* record = Tesseract_GetClear(menu.clearIndex);
            if (record) {
                add(record->lead == TESS_LEAD_LINKLE ? "Linkle" : "Link");
                add(Tesseract_ModeLabel(record->mode));
                add(std::string(record->seedText, std::find(record->seedText, record->seedText + TESS_SEED_TEXT_SIZE, '\0')));
                add(RankLabel(record->difficulty));
            } else {
                add("Legacy");
            }
            break;
        }
        default:
            break;
    }
    if (!text.empty()) SohFileSelect_SpeakAppearance(text.c_str());
}

void Panel(Gfx*& gfx, int left, int top, int right, int bottom, u16 color) {
    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_FILL);
    gDPSetFillColor(gfx++, (static_cast<u32>(color) << 16) | color);
    gDPFillRectangle(gfx++, left, top, right, bottom);
}

void DrawPreview(Gfx*& gfx) {
    constexpr int width = PAUSE_EQUIP_PLAYER_WIDTH;
    constexpr int height = PAUSE_EQUIP_PLAYER_HEIGHT;
    gDPPipeSync(gfx++);
    gDPSetOtherMode(gfx++, G_TF_BILERP | G_TT_NONE | G_TL_TILE | G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE,
                    G_AC_NONE | G_ZS_PRIM | G_RM_XLU_SURF | G_RM_XLU_SURF2);
    gDPSetCombineMode(gfx++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetTileCustom(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK,
                     G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gDPSetTextureImageFB(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, gPauseLinkFrameBuffer);
    gSPTextureRectangle(gfx++, 209 << 2, 60 << 2, (209 + width) << 2, (60 + height) << 2, G_TX_RENDERTILE, 0, 0,
                        1 << 10, 1 << 10);
}

void DrawStylePreview(Gfx*& gfx, u8 fighter) {
    Color_RGB8 cloth{}, trim{};
    if (!Tesseract_WardrobeColors(fighter, &cloth, &trim)) return;
    const u8 parts = Tesseract_WardrobeVisible(fighter);
    Panel(gfx, 211, 75, 298, 151, GPACK_RGBA5551(67, 103, 90, 1));
    Panel(gfx, 213, 77, 296, 149, GPACK_RGBA5551(24, 45, 43, 1));
    if (parts & TESS_WARDROBE_LOOK) {
        const u16 color = GPACK_RGBA5551(cloth.r, cloth.g, cloth.b, 1);
        Panel(gfx, 229, 93, 279, 120, color);
        Panel(gfx, 235, 121, 273, 130, color);
        Panel(gfx, 245, 131, 263, 136, color);
    }
    if (parts & TESS_WARDROBE_ACCESSORY) {
        const u16 color = GPACK_RGBA5551(trim.r, trim.g, trim.b, 1);
        Panel(gfx, 261, 92, 267, 108, color);
        Panel(gfx, 257, 96, 271, 104, color);
    }
}

struct BurstSelector {
    bool open;
    bool heroRequested;
    int selected;
    u16 consume;
    const char* feedback;
    int feedbackTicks;
};
BurstSelector bursts{};

Choices ActiveFighters() {
    Choices choices;
    choices.id[choices.count++] = 0;
    for (u8 ally : gSaveContext.ship.tesseract.activeParty) {
        if (ally && Tesseract_IsInParty(ally)) {
            choices.id[choices.count++] = ally;
        }
    }
    if (Tesseract_HasRecruit(TESS_RECRUIT_NAVI)) {
        choices.id[choices.count++] = TESS_RECRUIT_NAVI;
    }
    return choices;
}

bool CanCommand(PlayState* play) {
    return play && gSaveContext.ship.tesseractEnabled && GameInteractor::IsPlayerInControl() &&
           play->transitionTrigger == TRANS_TRIGGER_OFF && play->transitionMode == TRANS_MODE_OFF &&
           play->roomCtx.status == 0 && !Play_InCsMode(play) &&
           !(GET_PLAYER(play)->stateFlags1 &
             (PLAYER_STATE1_IN_WATER | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_CLIMBING_LADDER |
              PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_HANGING_OFF_LEDGE)) &&
           !(GET_PLAYER(play)->stateFlags2 & PLAYER_STATE2_CRAWLING);
}

bool BurstFighterDown(u8 id, const TesseractFighterSheet& sheet) {
    if (!sheet.currentHp) return true;
    return id != 0 && Tesseract_ActiveCompanion(id, true) && !Tesseract_ActiveCompanion(id);
}

void SpeakBurstFocus(u8 id, bool opening) {
    if (!CVarGetInteger(CVAR_SETTING("A11yTTS"), 0)) return;
    TesseractFighterSheet sheet{};
    if (!Tesseract_GetFighterSheet(id, &sheet)) return;
    std::string text = opening ? "Power Bursts. " : "";
    text += std::string(FighterName(id)) + ". " + Tesseract_BurstName(id) + ". ";
    if (BurstFighterDown(id, sheet)) {
        text += "Downed. " + std::to_string(sheet.power) + " percent charge.";
    } else if (sheet.power == 100) {
        text += "Ready.";
    } else {
        text += std::to_string(sheet.power) + " percent charge.";
    }
    SohFileSelect_SpeakAppearance(text.c_str());
}

void BurstResult(bool committed, const char* blocked = nullptr) {
    bursts.heroRequested = false;
    bursts.feedback = committed ? "Burst released" : blocked ? blocked : "No opening. Charge retained.";
    bursts.feedbackTicks = 24;
    bursts.open = !committed;
    SohFileSelect_SpeakAppearance(bursts.feedback);
}

} // namespace

// Keep the display-list macro declarations in the global C API's namespace.
extern "C" void Tesseract_DrawCombatPanel(PlayState* play) {
    if (!CanCommand(play)) {
        return;
    }
    if (Tesseract_TrialRunning()) {
        OPEN_DISPS(play->state.gfxCtx);
        Gfx* start = POLY_OPA_DISP;
        Gfx* gfx = Graph_GfxPlusOne(start);
        gSPDisplayList(OVERLAY_DISP++, gfx);
        Panel(gfx, 7, 156, 312, 220, GPACK_RGBA5551(12, 31, 32, 1));
        GfxPrint p;
        GfxPrint_Init(&p);
        GfxPrint_Open(&p, gfx);
        Lines(p, 160, Tesseract_TrialObjective());
        Lines(p, 184, Tesseract_TrialPrompt(), 35, 195, Ink::Gold);
        Text(p, 17, 207, "Z + D-Down Exit    Hits left " + std::to_string(3 - Tesseract_TrialMisses()));
        gfx = GfxPrint_Close(&p);
        GfxPrint_Destroy(&p);
        gSPEndDisplayList(gfx++);
        Graph_BranchDlist(start, gfx);
        POLY_OPA_DISP = gfx;
        CLOSE_DISPS(play->state.gfxCtx);
        return;
    }
    if (!bursts.open && !bursts.feedbackTicks) return;
    Choices active = ActiveFighters();
    constexpr int rowHeight = 20;
    const int rows = bursts.open ? active.count : 0;
    const int bottom = 115 + rows * rowHeight;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx* start = POLY_OPA_DISP;
    Gfx* gfx = Graph_GfxPlusOne(start);
    gSPDisplayList(OVERLAY_DISP++, gfx);
    // Once the command commits, keep the target and the ally receiving the effect visible.
    if (bursts.open) {
        Panel(gfx, 8, 76, 311, bottom, GPACK_RGBA5551(12, 31, 32, 1));
    } else {
        Panel(gfx, 8, 172, 138, 190, GPACK_RGBA5551(12, 31, 32, 1));
    }
    GfxPrint p;
    GfxPrint_Init(&p);
    GfxPrint_Open(&p, gfx);
    if (bursts.open) Text(p, 17, 80, "Power Bursts", Ink::Gold);
    for (int i = 0; i < rows; ++i) {
        u8 id = active.id[i];
        TesseractFighterSheet sheet{};
        if (Tesseract_GetFighterSheet(id, &sheet)) {
            const int y = 94 + i * rowHeight;
            const bool selected = bursts.selected == i;
            Row(p, y, VisibleFighterName(id, 28), selected);
            const std::string power = std::to_string(sheet.power) + "%";
            if (BurstFighterDown(id, sheet)) {
                Text(p, 261, y, "DOWNED", Ink::Sage);
                Text(p, 261, y + 10, power, Ink::Sage);
            } else {
                const bool ready = sheet.power == 100;
                Text(p, 261, y, ready ? "READY" : power, ready ? Ink::Gold : Ink::Sage);
            }
            Text(p, 26, y + 10, Tesseract_BurstName(id), selected ? Ink::Gold : Ink::Sage);
        }
    }
    Text(p, 17, bursts.open ? bottom - 14 : 177,
         bursts.feedbackTicks ? bursts.feedback : "D-Pad Choose    A Use    B Back");
    gfx = GfxPrint_Close(&p);
    GfxPrint_Destroy(&p);
    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(start, gfx);
    POLY_OPA_DISP = gfx;
    CLOSE_DISPS(play->state.gfxCtx);
}

namespace {

void ResetVisit() {
    fountainVisit = false;
    bursts = {};
    menu.open = false;
}

void RegisterMenu() {
    auto* hooks = GameInteractor::Instance;
    hooks->RegisterGameHook<GameInteractor::OnPlayDestroy>(ResetVisit);
    hooks->RegisterGameHook<GameInteractor::OnSceneInit>([](s16) { ResetVisit(); });
    hooks->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if ((bursts.open || bursts.consume || bursts.feedbackTicks) && !CanCommand(gPlayState)) {
            bursts = {};
        }
    });
}
static RegisterShipInitFunc registerMenu(RegisterMenu);

} // namespace

extern "C" bool Tesseract_SariaBurstSelected(PlayState* play) {
    return bursts.open && CanCommand(play) && Tesseract_FullPower(TESS_RECRUIT_SARIA) &&
           ActiveFighters().At(bursts.selected) == TESS_RECRUIT_SARIA;
}

extern "C" bool Tesseract_CommitHeroSweep(PlayState* play, Player* player) {
    if (!bursts.heroRequested || !CanCommand(play) || player != GET_PLAYER(play)) {
        return false;
    }
    Actor* target = player->focusActor;
    if (!target || !target->update || !(target->flags & ACTOR_FLAG_HOSTILE) || target->colChkInfo.health == 0 ||
        (target->category != ACTORCAT_ENEMY && target->category != ACTORCAT_BOSS) ||
        (target->room >= 0 && target->room != play->roomCtx.curRoom.num) || target->xzDistToPlayer > 135.0f ||
        ABS(target->yDistToPlayer) > 65.0f || !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
        return false;
    }
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;
    if (BgCheck_ProjectileLineTest(&play->colCtx, &player->actor.focus.pos, &target->focus.pos, &hit, &poly, true, true,
                                   true, true, &bgId) ||
        !Tesseract_TrySpendPower(0)) {
        return false;
    }
    Tesseract_CreatureBurstCommitted(play, 0);
    BurstResult(true);
    return true;
}

extern "C" void Tesseract_BurstInput(PlayState* play, Player* player, Input* input) {
    if (!CanCommand(play) || Tesseract_TrialRunning()) {
        bursts = {};
        return;
    }
    // The previous frame's sword opportunity may have been preempted, for example by a hit or a roll.
    if (bursts.heroRequested) {
        BurstResult(false);
    }
    if (bursts.feedbackTicks) {
        --bursts.feedbackTicks;
    }
    u16 pressed = input->press.button;
    u16 held = input->cur.button;
    bursts.consume &= held;
    if (!bursts.open && (held & BTN_Z) && (pressed & BTN_DRIGHT) && !Safe(play)) {
        bursts.open = true;
        bursts.selected = 0;
        bursts.feedbackTicks = 0;
        bursts.consume |= BTN_DRIGHT;
        SpeakBurstFocus(0, true);
    } else if (bursts.open) {
        Choices choices = ActiveFighters();
        const int previous = bursts.selected;
        int step = static_cast<int>((pressed & BTN_DDOWN) != 0) - static_cast<int>((pressed & BTN_DUP) != 0);
        bursts.selected = Wrap(bursts.selected + step, choices.count);
        if (step) bursts.feedbackTicks = 0;
        bursts.consume |= pressed & (BTN_DDOWN | BTN_DUP | BTN_A | BTN_B | BTN_DRIGHT);
        if (pressed & (BTN_B | BTN_DRIGHT)) {
            bursts.open = false;
            bursts.feedbackTicks = 0;
        } else if (pressed & BTN_A) {
            u8 id = choices.At(bursts.selected);
            if (!Tesseract_FullPower(id)) {
                bursts.feedback = "Power Meter is not full.";
                bursts.feedbackTicks = 24;
                SohFileSelect_SpeakAppearance(bursts.feedback);
            } else if (id == 0) {
                bursts.heroRequested = true;
            } else {
                const char* blocked = nullptr;
                const bool committed = (id == TESS_RECRUIT_DARUNIA || id == TESS_RECRUIT_SARIA)
                                           ? Tesseract_StartPilotBurst(play, id)
                                           : Tesseract_StartFieldBurst(play, id, &blocked);
                if (committed) Tesseract_CreatureBurstCommitted(play, id);
                BurstResult(committed, blocked);
            }
        } else if (bursts.selected != previous) {
            SpeakBurstFocus(choices.At(bursts.selected), false);
        }
    }
    input->press.button &= ~bursts.consume;
    input->cur.button &= ~bursts.consume;
}

extern "C" u8 Tesseract_PreviewOutfit() {
    if (menu.open && menu.page == Page::Appearance && menu.fighter == 0 && gPlayState && IsQuestPage(gPlayState)) {
        return static_cast<u8>(menu.cursor);
    }
    return gSaveContext.ship.tesseract.outfit;
}

extern "C" void Tesseract_OfferRebirth() {
    fountainVisit = gSaveContext.ship.tesseractEnabled;
    if (fountainVisit && gPlayState) Tesseract_RestParty(gPlayState);
}

extern "C" bool Tesseract_UpdatePartyMenu(PlayState* play) {
    if (!IsQuestPage(play)) {
        if (menu.open && menu.page == Page::Appearance) Tesseract_ClearWardrobePreview();
        menu.open = false;
        return false;
    }
    Input& input = play->state.input[0];
    u16 pressed = input.press.button;
    if (!menu.open) {
        if (!(pressed & BTN_CDOWN) || !Safe(play)) {
            return false;
        }
        menu = {};
        menu.open = true;
        EnterPage(fountainVisit ? Page::Rebirth : Page::Party);
        SpeakFocus(true);
        return true;
    }
    if (menu.page == Page::Gear && Tesseract_UpdateGearMenu(play)) {
        return true;
    }
    if (pressed & BTN_START) {
        if (menu.page == Page::Appearance) Tesseract_ClearWardrobePreview();
        menu.open = false;
        return false; // Continue through the native unpause transaction.
    }
    int vertical = Direction(pressed, BTN_DUP, BTN_DDOWN, -input.cur.stick_y, -input.prev.stick_y);
    int horizontal = Direction(pressed, BTN_DLEFT, BTN_DRIGHT, input.cur.stick_x, input.prev.stick_x);
    const Menu previous = menu;
    if (menu.confirming) {
        if (pressed & BTN_B) {
            menu.confirming = false;
        } else if (pressed & BTN_A) {
            u8 fighter = Available(Page::Rebirth).At(menu.fighter);
            if (fountainVisit && Safe(play) && Tesseract_Rebirth(fighter, menu.cursor)) {
                Play_PerformSave(play);
                menu.result = "Rebirth complete.";
            }
            menu.confirming = false;
        }
    } else if (menu.editRow >= 0) {
        EditRule(Available(Page::Orders).At(menu.fighter), pressed, vertical, horizontal);
    } else if (menu.page == Page::Presets && menu.presetView != PresetView::List) {
        UpdatePresets(play, pressed, vertical, horizontal);
    } else if (menu.page == Page::Appearance && menu.wardrobePurchase) {
        UpdateWardrobe(play, Available(Page::Appearance), pressed, vertical, horizontal);
    } else if (pressed & BTN_B) {
        if (menu.page == Page::Appearance) Tesseract_ClearWardrobePreview();
        menu.open = false;
    } else if (pressed & (BTN_L | BTN_R)) {
        int next = static_cast<int>(menu.page) + ((pressed & BTN_R) ? 1 : -1);
        EnterPage(static_cast<Page>(Wrap(next, PageCount())));
    } else {
        UpdatePage(play, pressed, vertical, horizontal);
    }
    // The stock quest page also handles input while drawing. Hide the closing press from that same frame.
    if (!menu.open) {
        input.press.button &= ~(BTN_A | BTN_B);
    } else if (menu.page != previous.page || menu.cursor != previous.cursor || menu.fighter != previous.fighter ||
               menu.fairyFighter != previous.fairyFighter || menu.field != previous.field ||
               menu.editRow != previous.editRow || menu.draft.condition != previous.draft.condition ||
               menu.draft.target != previous.draft.target || menu.draft.action != previous.draft.action ||
               menu.presetView != previous.presetView || menu.result != previous.result ||
               menu.wardrobePurchase != previous.wardrobePurchase || menu.wardrobeAlternate != previous.wardrobeAlternate ||
               menu.marketView != previous.marketView || menu.marketGood != previous.marketGood ||
               menu.clearIndex != previous.clearIndex ||
               menu.sheetView != previous.sheetView || menu.confirming != previous.confirming) {
        SpeakFocus(menu.page != previous.page);
    }
    return true;
}

extern "C" bool Tesseract_ShouldDrawPartyMenu(PlayState* play) {
    return menu.open && IsQuestPage(play) && R_PAUSE_MENU_MODE >= 3;
}

extern "C" bool Tesseract_DrawPartyMenu(PlayState* play) {
    if (!Tesseract_ShouldDrawPartyMenu(play)) {
        return false;
    }
    if (menu.page == Page::Gear && Tesseract_DrawGearMenu(play)) {
        return true;
    }
    const bool appearance = menu.page == Page::Appearance && menu.fighter == 0;
    if (appearance) {
        KaleidoScope_DrawPlayerWork(play);
    }
    OPEN_DISPS(play->state.gfxCtx);
    Gfx* start = POLY_OPA_DISP;
    Gfx* gfx = Graph_GfxPlusOne(start);
    gSPDisplayList(OVERLAY_DISP++, gfx);
    Panel(gfx, 7, 7, 312, 230, GPACK_RGBA5551(71, 101, 91, 1));
    Panel(gfx, 9, 9, 310, 228, GPACK_RGBA5551(12, 31, 32, 1));
    Panel(gfx, 10, 34, 309, 34, GPACK_RGBA5551(172, 148, 93, 1));
    Panel(gfx, 10, 192, 309, 192, GPACK_RGBA5551(71, 101, 91, 1));
    if (appearance) {
        DrawPreview(gfx);
    } else if (menu.page == Page::Appearance) {
        DrawStylePreview(gfx, Available(Page::Appearance).At(menu.fighter));
    }
    GfxPrint printer;
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, gfx);
    DrawPage(printer);
    gfx = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(start, gfx);
    POLY_OPA_DISP = gfx;
    CLOSE_DISPS(play->state.gfxCtx);
    return true;
}

extern "C" void Tesseract_DrawPartyMenuHint(PlayState* play) {
    if (!IsQuestPage(play)) {
        return;
    }
    OPEN_DISPS(play->state.gfxCtx);
    Gfx* start = POLY_OPA_DISP;
    Gfx* gfx = Graph_GfxPlusOne(start);
    gSPDisplayList(OVERLAY_DISP++, gfx);
    GfxPrint printer;
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, gfx);
    Text(printer, 12, 10,
         Safe(play) ? (fountainVisit ? "C-Down  Great Fairy Rebirth" : "C-Down  Party") : "Party: find a safe place",
         Ink::Gold);
    gfx = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(start, gfx);
    POLY_OPA_DISP = gfx;
    CLOSE_DISPS(play->state.gfxCtx);
}
