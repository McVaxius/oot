#include "PartyMenu.h"

#include <string>
#include "Campaign.h"
#include "Companions.h"
#include "DungeonEvents.h"
#include "Encounters.h"
#include "GearMenu.h"
#include "NewGamePlus.h"
#include "Progression.h"
#include "Saria.h"
#include "Story.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/frame_interpolation.h"

extern "C" {
#include "global.h"
void KaleidoScope_DrawPlayerWork(PlayState* play);
extern int gPauseLinkFrameBuffer;
extern PlayState* gPlayState;
}

namespace {

enum class Page { Party, Orders, Rumors, Appearance, Navi, Stats, Techniques, Gear, Rebirth, Count };

constexpr const char* PageNames[] = { "Party",      "Tactics",    "Rumors", "Appearance", "Navi",
                                      "Stat sheet", "Techniques", "Gear",   "Rebirth" };
constexpr const char* Attributes[] = { "Strength", "Dexterity", "Intelligence", "Wisdom", "Stamina" };
static_assert(ARRAY_COUNT(Attributes) == TESS_STAT_COUNT);
constexpr const char* Outfits[] = { "Forest starter", "Trail mantle", "Wayfarer tunic" };
constexpr const char* Conditions[] = { "Disabled",       "Enemy is winding up", "Leader has a target",
                                       "Enemy in reach", "Enemy is casting",    "Two or more enemies close together",
                                       "Ally is wounded", "Enemy's guard is up", "Enemy has an elemental weakness",
                                       "Downed ally" };
constexpr const char* Targets[] = { "Nearest eligible enemy", "Leader's target", "Most wounded nearby ally",
                                    "Nearby downed ally" };
static_assert(ARRAY_COUNT(Conditions) == TESS_TACTIC_COUNT && ARRAY_COUNT(Outfits) == TESS_OUTFIT_COUNT);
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
    int fighter;
    int fairyFighter;
    int editRow; // -1 outside the rule editor
    int field;
    Rule draft;
    int sheetView;
    bool confirming;
    const char* result;
};
Menu menu{};
bool fountainVisit = false;

int Wrap(int n, int count) {
    return count > 0 ? (n + count) % count : 0;
}

const char* LeadName() {
    return gSaveContext.ship.tesseract.lead == TESS_LEAD_LINKLE ? "Linkle" : "Link";
}

const char* Name(u8 recruit) {
    static constexpr const char* names[] = { "Empty", "Rauru",   "Saria", "Darunia",  "Ruto",
                                             "Impa",  "Nabooru", "Sheik", "Biggoron", "Navi" };
    if (recruit == TESS_RECRUIT_COUNTERPART) {
        return gSaveContext.ship.tesseract.lead == TESS_LEAD_LINKLE ? "Link" : "Linkle";
    }
    return recruit < ARRAY_COUNT(names) ? names[recruit] : "Empty";
}

const char* FighterName(u8 id) {
    return id == 0 ? LeadName() : Name(id);
}

struct Choices {
    u8 id[TESS_NAVI_HINT_COUNT]{};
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
            if (page == Page::Stats || page == Page::Techniques || page == Page::Rebirth) {
                choices.id[choices.count++] = 0;
            }
            for (u8 i = 1; i < TESS_RECRUIT_COUNT; ++i) {
                if (Tesseract_HasRecruit(i)) {
                    choices.id[choices.count++] = i;
                }
            }
            break;
        case Page::Appearance:
            for (u8 i = 0; i < TESS_OUTFIT_COUNT; ++i) {
                if (gSaveContext.ship.tesseract.ownedOutfits & (1 << i)) {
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
    if (Tesseract_FindEventTarget(play, &player->actor)) return false;
    // Nearby hostile actors and boss arenas cover encounters that do not use the ordinary enemy music.
    for (const u8 category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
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

void WriteRule(u8 recruit, int row, Rule rule) {
    Tesseract_SetTacticRule(recruit, row, rule.condition, rule.target, rule.action);
}

void EnterPage(Page page) {
    menu.page = page;
    menu.cursor = 0;
    menu.editRow = -1;
    menu.fighter = 0;
    menu.fairyFighter = 0;
    menu.confirming = false;
    menu.result = nullptr;
    if (page == Page::Gear) {
        Tesseract_OpenGearMenu();
    }
    if (page == Page::Appearance) {
        Choices options = Available(page);
        for (int i = 0; i < options.count; ++i) {
            if (options.id[i] == gSaveContext.ship.tesseract.outfit) {
                menu.cursor = i;
            }
        }
    }
}

int Direction(u16 pressed, u16 neg, u16 pos, int axis, int previous) {
    bool negative = (pressed & neg) || (axis <= -40 && previous > -40);
    bool positive = (pressed & pos) || (axis >= 40 && previous < 40);
    return static_cast<int>(positive) - static_cast<int>(negative);
}

void EditRule(u8 recruit, u16 pressed, int vertical, int horizontal) {
    const bool recovery = menu.draft.condition == TESS_TACTIC_WOUNDED || menu.draft.condition == TESS_TACTIC_DOWNED;
    menu.field = recovery ? 0 : Wrap(menu.field + vertical, 3);
    if (horizontal != 0) {
        if (menu.field == 0) {
            // OFF is always available. Never expose an undiscovered condition by stepping through its label.
            int next = menu.draft.condition;
            do {
                next = Wrap(next + horizontal, TESS_TACTIC_COUNT);
            } while (!Tesseract_CanUseTactic(recruit, next));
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
            menu.draft.condition = next;
        } else if (menu.field == 1) {
            menu.draft.target = Wrap(menu.draft.target + horizontal, TESS_TARGET_WOUNDED);
        } else {
            menu.draft.action = Wrap(menu.draft.action + horizontal, TESS_ACTION_COUNT);
        }
    }
    if (pressed & BTN_A) {
        WriteRule(recruit, menu.editRow, menu.draft);
        menu.editRow = -1;
    } else if (pressed & BTN_B) {
        menu.editRow = -1;
    }
}

void UpdateOrders(const Choices& choices, u16 pressed, int vertical, int horizontal) {
    const int pouchRow = choices.count ? 1 + TESS_TACTIC_ROWS : 0;
    menu.cursor = Wrap(menu.cursor + vertical, pouchRow + 2);
    if (menu.cursor == pouchRow + 1) {
        const auto fighters = Available(Page::Stats);
        menu.fairyFighter = Wrap(menu.fairyFighter + horizontal, fighters.count);
        if (pressed & BTN_A) {
            const u8 fighter = fighters.At(menu.fairyFighter);
            Tesseract_AssignFairy(fighter, !Tesseract_HasAssignedFairy(fighter));
        }
        return;
    }
    if (menu.cursor == pouchRow) {
        if (pressed & BTN_A) {
            Tesseract_AssignRedPotion(!gSaveContext.ship.tesseract.redPotionAssigned);
        }
        return;
    }
    if (menu.cursor == 0) {
        menu.fighter = Wrap(menu.fighter + horizontal, choices.count);
        return;
    }
    u8 recruit = choices.At(menu.fighter);
    int row = menu.cursor - 1;
    if (pressed & BTN_A) {
        menu.editRow = row;
        menu.draft = ReadRule(recruit, row);
        menu.field = 0;
        return;
    }
    int other = row + static_cast<int>((pressed & BTN_CDOWN) != 0) - static_cast<int>((pressed & BTN_CUP) != 0);
    if (other >= 0 && other < TESS_TACTIC_ROWS && other != row) {
        Rule first = ReadRule(recruit, row);
        WriteRule(recruit, row, ReadRule(recruit, other));
        WriteRule(recruit, other, first);
        menu.cursor = other + 1;
    }
}

void UpdatePage(u16 pressed, int vertical, int horizontal) {
    Choices choices = Available(menu.page);
    if (menu.page == Page::Gear && (pressed & BTN_A)) {
        Tesseract_OpenGearMenu();
        return;
    }
    if (menu.page == Page::Stats || menu.page == Page::Techniques || menu.page == Page::Rebirth) {
        menu.fighter = Wrap(menu.fighter + horizontal, choices.count);
        u8 id = choices.At(menu.fighter);
        if (horizontal || vertical) {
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
        Tesseract_SetNaviLook(!gSaveContext.ship.tesseract.naviLook);
        return;
    }
    if (menu.page == Page::Orders) {
        UpdateOrders(choices, pressed, vertical, horizontal);
        return;
    }
    int count = menu.page == Page::Rumors ? static_cast<int>(Tesseract_GetRumorCount()) : choices.count;
    menu.cursor = Wrap(menu.cursor + vertical, count);
    if (!count) {
        return;
    }
    u8 id = choices.At(menu.cursor);
    if (menu.page == Page::Party && id != TESS_RECRUIT_NAVI && (pressed & (BTN_A | BTN_CRIGHT))) {
        u8 slot = (pressed & BTN_A) ? 0 : 1;
        Tesseract_SetPartySlot(slot, id == gSaveContext.ship.tesseract.activeParty[slot] ? TESS_RECRUIT_NONE : id);
    } else if (menu.page == Page::Appearance && (pressed & BTN_A)) {
        Tesseract_SetOutfit(id);
    } else if (menu.page == Page::Navi && (pressed & BTN_A) && Tesseract_ReplayNavi(id)) {
        menu.open = false;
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

void Lines(GfxPrint& printer, int y, std::string line, int columns = 34) {
    while (!line.empty() && y <= 187) {
        size_t cut = line.size();
        if (cut > static_cast<size_t>(columns)) {
            cut = line.rfind(' ', columns);
            if (cut == std::string::npos || cut == 0) {
                cut = columns;
            }
        }
        Text(printer, 23, y, line.substr(0, cut));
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

void DrawParty(GfxPrint& printer, const Choices& choices) {
    const auto& data = gSaveContext.ship.tesseract;
    Text(printer, 18, 43, std::string(LeadName()) + " leads", Ink::Sage);
    Text(printer, 18, 57, std::string("Ally 1  ") + Name(data.activeParty[0]));
    Text(printer, 162, 57, std::string("Ally 2  ") + Name(data.activeParty[1]));
    if (!choices.count) {
        Lines(printer, 90, "No allies have joined yet.");
        Footer(printer, "Explore to discover recruit rumors.");
        return;
    }
    for (int i = 0; i < choices.count; ++i) {
        u8 id = choices.id[i];
        int y = 76 + 11 * i;
        const char* role = id == data.activeParty[0]   ? "Ally 1"
                           : id == data.activeParty[1] ? "Ally 2"
                           : id == TESS_RECRUIT_NAVI   ? "Fourth member"
                                                       : "Reserve";
        Row(printer, y, Name(id), i == menu.cursor);
        Text(printer, 168, y, role, Ink::Sage);
        if (data.fighters[id].downed) Text(printer, 104, y, "Downed", Ink::Gold);
    }
    u8 selected = choices.At(menu.cursor);
    if (selected == TESS_RECRUIT_NAVI) {
        Footer(printer, "Navi keeps both ally slots free.");
    } else {
        if (Tesseract_IsInParty(selected)) {
            Text(printer, 18, 182, "Approach " + std::string(Name(selected)) + " to Talk in safety.", Ink::Sage);
        }
        Footer(printer, "A Ally 1    C-Right Ally 2", "Repeat to remove.  L/R Page  B Back");
    }
}

const char* ActionName(u8 recruit, u8 action) {
    if (action == TESS_ACTION_RED_POTION) return "Use Red Potion";
    if (action == TESS_ACTION_REVIVE) return "Revive (3 mana)";
    return Tesseract_TechniqueName(recruit, action);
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
    const std::string fairy = std::string("Fairy   ") + FighterName(fairyFighter) +
                              (fairyAssigned ? " protected" : " (" + std::to_string(fairyStock) + " free)");
    const char* fairyHint = fairyAssigned ? "Left/Right Fighter   A Unassign"
                            : fairyStock ? "Left/Right Fighter   A Assign" : "Left/Right Fighter   No free fairy";
    if (!choices.count) {
        Lines(printer, 72, "Recruit an ally to set their tactics.");
        Row(printer, 171, pouch, pouchSelected);
        Row(printer, 183, fairy, fairySelected);
        Footer(printer, fairySelected ? fairyHint : pouchHint);
        return;
    }
    u8 id = choices.At(menu.fighter);
    if (menu.editRow >= 0) {
        Text(printer, 19, 45, std::string(Name(id)) + "   Rule " + std::to_string(menu.editRow + 1), Ink::Gold);
        const char* labels[] = { "Condition", "Target", "Action" };
        const char* values[] = { Conditions[menu.draft.condition], Targets[menu.draft.target],
                                 ActionName(id, menu.draft.action) };
        for (int i = 0; i < 3; ++i) {
            int y = 65 + i * 39;
            Row(printer, y, labels[i], menu.field == i);
            Text(printer, 26, y + 13, values[i], Ink::Sage);
        }
        Footer(printer,
               menu.draft.condition == TESS_TACTIC_WOUNDED || menu.draft.condition == TESS_TACTIC_DOWNED ?
                   "Left/Right Change condition" : "Up/Down Field    Left/Right Change",
               "A Save rule      B Cancel");
        return;
    }
    Row(printer, 47, std::string("< ") + Name(id) + " >", menu.cursor == 0);
    for (int i = 0; i < TESS_TACTIC_ROWS; ++i) {
        Rule rule = ReadRule(id, i);
        int y = 65 + 34 * i;
        const char* condition = rule.condition == TESS_TACTIC_GROUP ? "Grouped enemies" : Conditions[rule.condition];
        Row(printer, y, std::to_string(i + 1) + "  " + condition, menu.cursor == i + 1);
        if (rule.condition != TESS_TACTIC_OFF) {
            Text(printer, 49, y + 11, Targets[rule.target], Ink::Sage);
            std::string action = ActionName(id, rule.action);
            if (rule.action != TESS_ACTION_RED_POTION && !Tesseract_CanUseTechnique(id, rule.action)) {
                const auto level = rule.action == TESS_ACTION_REVIVE && id == TESS_RECRUIT_RAURU ?
                                   Tesseract_TechniqueLevel(TESS_ACTION_L10) : Tesseract_TechniqueLevel(rule.action);
                action += level ? " (Lv " + std::to_string(level) + ")" : " (Trial)";
            }
            Text(printer, 33, y + 22, action);
        }
    }
    Row(printer, 171, pouch, pouchSelected);
    Row(printer, 183, fairy, fairySelected);
    Footer(printer,
           fairySelected ? fairyHint : pouchSelected ? pouchHint :
           menu.cursor == 0 ? "Left/Right Fighter   Down Rules" : "A Edit    C-Up/C-Down Reorder");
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

void DrawTechniques(GfxPrint& p, u8 id) {
    constexpr int visibleRows = 5;
    int first = menu.cursor >= visibleRows ? menu.cursor - visibleRows + 1 : 0;
    for (int i = first; i < TESS_ACTION_COUNT && i < first + visibleRows; ++i) {
        if (id == 0 && i == TESS_ACTION_PERSONAL)
            continue;
        bool available = Tesseract_CanUseTechnique(id, i);
        int y = 72 + (i - first) * 17;
        Row(p, y, Tesseract_TechniqueName(id, i), menu.cursor == i);
        const bool permanent = i == TESS_ACTION_PERSONAL || i == TESS_ACTION_MASTERY;
        Text(p, 228, y, available ? (permanent ? "Permanent" : "Ready") :
                                    "Lv " + std::to_string(Tesseract_TechniqueLevel(i)), Ink::Sage);
    }
    const char* objective = Tesseract_TrialObjective();
    if (menu.result) {
        Lines(p, 156, menu.result);
    } else if (objective && *objective) {
        Lines(p, 156, objective);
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
                Text(printer, 18, 42, std::string(FighterName(id)) + " (" + std::to_string(sheet.virtualLevel) + ")",
                     Ink::Gold);
                Text(printer, 18, 55,
                     "Actual level " + std::to_string(sheet.level) + "   Rebirths " + std::to_string(sheet.rebirths),
                     Ink::Sage);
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
        case Page::Rumors: {
            size_t count = Tesseract_GetRumorCount();
            if (count) {
                Text(printer, 19, 48,
                     "Discovered lead " + std::to_string(menu.cursor + 1) + " / " + std::to_string(count), Ink::Gold);
                const char* rumor = Tesseract_GetRumor(menu.cursor);
                if (rumor) {
                    Lines(printer, 75, rumor);
                }
            } else {
                Lines(printer, 74, "You have not heard any leads yet.");
            }
            Footer(printer, count > 1 ? "Up/Down Read another lead" : "");
            break;
        }
        case Page::Appearance:
            Text(printer, 18, 45, std::string(LeadName()) + (LINK_IS_ADULT ? " / Adult" : " / Child"), Ink::Sage);
            for (int i = 0; i < choices.count; ++i) {
                int y = 73 + i * 32;
                Row(printer, y, Outfits[choices.id[i]], menu.cursor == i);
                if (choices.id[i] == data.outfit) {
                    Text(printer, 26, y + 11, "Equipped", Ink::Sage);
                }
            }
            Footer(printer, "Up/Down Preview    A Equip");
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
            Footer(printer, choices.count ? (canSwitchLook ? "A Pick  Start Hear  C-Right Look" : "A Select    Start Replay")
                                          : (canSwitchLook ? "C-Right Switch look" : ""));
            break;
        }
        default:
            break;
    }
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

void BurstResult(bool committed) {
    bursts.heroRequested = false;
    bursts.feedback = committed ? "Burst released" : "No opening. Charge retained.";
    bursts.feedbackTicks = 24;
    bursts.open = !committed;
}

} // namespace

// Keep the display-list macro declarations in the global C API's namespace.
static void DrawBursts() {
    if (!CanCommand(gPlayState)) {
        return;
    }
    if (Tesseract_TrialRunning()) {
        OPEN_DISPS(gPlayState->state.gfxCtx);
        Gfx* start = POLY_OPA_DISP;
        Gfx* gfx = Graph_GfxPlusOne(start);
        gSPDisplayList(OVERLAY_DISP++, gfx);
        Panel(gfx, 7, 156, 312, 216, GPACK_RGBA5551(12, 31, 32, 1));
        GfxPrint p;
        GfxPrint_Init(&p);
        GfxPrint_Open(&p, gfx);
        Lines(p, 160, Tesseract_TrialObjective());
        Text(p, 17, 185, Tesseract_TrialPrompt(), Ink::Gold);
        Text(p, 17, 202, "Z + D-Down Exit    Hits left " + std::to_string(3 - Tesseract_TrialMisses()));
        gfx = GfxPrint_Close(&p);
        GfxPrint_Destroy(&p);
        gSPEndDisplayList(gfx++);
        Graph_BranchDlist(start, gfx);
        POLY_OPA_DISP = gfx;
        CLOSE_DISPS(gPlayState->state.gfxCtx);
        return;
    }
    if (!bursts.open && !bursts.feedbackTicks) return;
    Choices active = ActiveFighters();
    int rows = bursts.open ? active.count : 0;
    int bottom = 115 + rows * 13;
    OPEN_DISPS(gPlayState->state.gfxCtx);
    Gfx* start = POLY_OPA_DISP;
    Gfx* gfx = Graph_GfxPlusOne(start);
    gSPDisplayList(OVERLAY_DISP++, gfx);
    Panel(gfx, 8, 76, 311, bottom, GPACK_RGBA5551(12, 31, 32, 1));
    GfxPrint p;
    GfxPrint_Init(&p);
    GfxPrint_Open(&p, gfx);
    Text(p, 17, 80, "Power Bursts", Ink::Gold);
    for (int i = 0; i < rows; ++i) {
        u8 id = active.id[i];
        TesseractFighterSheet sheet{};
        if (Tesseract_GetFighterSheet(id, &sheet)) {
            int y = 94 + i * 13;
            Row(p, y, std::string(FighterName(id)) + "  " + Tesseract_BurstName(id), bursts.selected == i);
            Text(p, 261, y, sheet.power == 100 ? "READY" : std::to_string(sheet.power) + "%",
                 sheet.power == 100 ? Ink::Gold : Ink::Sage);
        }
    }
    Text(p, 17, bottom - 14, bursts.feedbackTicks ? bursts.feedback : "D-Pad Choose    A Use    B Back");
    gfx = GfxPrint_Close(&p);
    GfxPrint_Destroy(&p);
    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(start, gfx);
    POLY_OPA_DISP = gfx;
    CLOSE_DISPS(gPlayState->state.gfxCtx);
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
    hooks->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(DrawBursts);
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
    } else if (bursts.open) {
        Choices choices = ActiveFighters();
        int step = static_cast<int>((pressed & BTN_DDOWN) != 0) - static_cast<int>((pressed & BTN_DUP) != 0);
        bursts.selected = Wrap(bursts.selected + step, choices.count);
        bursts.consume |= pressed & (BTN_DDOWN | BTN_DUP | BTN_A | BTN_B | BTN_DRIGHT);
        if (pressed & (BTN_B | BTN_DRIGHT)) {
            bursts.open = false;
            bursts.feedbackTicks = 0;
        } else if (pressed & BTN_A) {
            u8 id = choices.At(bursts.selected);
            if (!Tesseract_FullPower(id)) {
                bursts.feedback = "Power Meter is not full.";
                bursts.feedbackTicks = 24;
            } else if (id == 0) {
                bursts.heroRequested = true;
            } else {
                const bool committed = (id == TESS_RECRUIT_DARUNIA || id == TESS_RECRUIT_SARIA)
                                           ? Tesseract_StartPilotBurst(play, id)
                                           : Tesseract_StartFieldBurst(play, id);
                if (committed) Tesseract_CreatureBurstCommitted(play, id);
                BurstResult(committed);
            }
        }
    }
    input->press.button &= ~bursts.consume;
    input->cur.button &= ~bursts.consume;
}

extern "C" u8 Tesseract_PreviewOutfit() {
    if (menu.open && menu.page == Page::Appearance && gPlayState && IsQuestPage(gPlayState)) {
        return Available(Page::Appearance).At(menu.cursor);
    }
    return gSaveContext.ship.tesseract.outfit;
}

extern "C" void Tesseract_OfferRebirth() {
    fountainVisit = gSaveContext.ship.tesseractEnabled;
    if (fountainVisit && gPlayState) Tesseract_RestParty(gPlayState);
}

extern "C" bool Tesseract_UpdatePartyMenu(PlayState* play) {
    if (!IsQuestPage(play)) {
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
        return true;
    }
    if (menu.page == Page::Gear && Tesseract_UpdateGearMenu(play)) {
        return true;
    }
    if (pressed & BTN_START) {
        menu.open = false;
        return false; // Continue through the native unpause transaction.
    }
    int vertical = Direction(pressed, BTN_DUP, BTN_DDOWN, -input.cur.stick_y, -input.prev.stick_y);
    int horizontal = Direction(pressed, BTN_DLEFT, BTN_DRIGHT, input.cur.stick_x, input.prev.stick_x);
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
    } else if (pressed & BTN_B) {
        menu.open = false;
    } else if (pressed & (BTN_L | BTN_R)) {
        int next = static_cast<int>(menu.page) + ((pressed & BTN_R) ? 1 : -1);
        EnterPage(static_cast<Page>(Wrap(next, PageCount())));
    } else {
        UpdatePage(pressed, vertical, horizontal);
    }
    // The stock quest page also handles input while drawing. Hide the closing press from that same frame.
    if (!menu.open) {
        input.press.button &= ~(BTN_A | BTN_B);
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
    bool appearance = menu.page == Page::Appearance;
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
