#include "GearMenu.h"
#include "Campaign.h"
#include "Gear.hpp"
#include "Wallet.h"
#include "soh/Enhancements/FileSelectEnhancements.h"
#include "soh/cvar_prefixes.h"
#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

extern "C" {
#include "global.h"
#include "src/overlays/actors/ovl_En_Ossan/z_en_ossan.h"
}

namespace {
using namespace TesseractGear;
enum class Page { Home, Groups, Copies, Details, Wearers, Filters, Search, Fighters, Loadout, Pending, Offers, Compare, Sale, Confirm };
enum class Action { Equip, Unequip, Lock, Buy, Sell, Keep, Discard };
struct Filters {
    u8 slot = 0, fighter = 0, effect = 0, tier = 0, protection = 0, sort = 0;
    std::string search;
};
struct Screen {
    bool open = false, selling = false;
    bool readingOffer = false;
    int detailPage = 0;
    int previousRow[static_cast<int>(Page::Confirm) + 1]{};
    int merchant = -1;
    Page page = Page::Home, detailOrigin = Page::Copies, compareOrigin = Page::Details, afterConfirm = Page::Details;
    Page groupsOrigin = Page::Home, wearersOrigin = Page::Details;
    int cursor = 0, base = 0, fighter = 0, slot = 0, letter = 0;
    int pending = -1, offer = -1;
    u32 selected = 0, replacement = 0;
    Action action = Action::Equip;
    Filters filters;
    std::string status;
    std::string spokenFocus;
};
Screen ui;
PlayState* vendorPlay;
u32 vendorFrame;
int vendor = -1;
const char* const Merchants[] = { "Forest outfitter", "Goron smith", "Zora scholar" };
const struct BuyerPreference {
    const char* family;
    Effect affix;
} Preferences[] = { { "Bows", Interrupt }, { "Hammers", Stagger }, { "Foci", SpellWard } };
const char* const Orders[] = { "Base name", "Newest first", "Highest tier" };
const char* const Protection[] = { "All", "Locked", "Equipped", "Available" };
constexpr size_t SearchLength = 26;
constexpr int VisibleRows = 8;
struct Row { std::string text; int id; const char* blocked; };
using Rows = std::vector<Row>;
const auto& Data() { return gSaveContext.ship.tesseract.gear; }
const char* CopyProtectionReason(const TesseractGearCopy& copy) {
    if (copy.locked) return "This copy is locked";
    if (copy.wearer) return "This copy is equipped";
    return nullptr;
}
const char* SaleBlockReason(const TesseractGearCopy& copy, int owned, u32 payment) {
    if (owned <= Data().questBase[copy.base]) return "Quest minimum protects this copy";
    if (const char* reason = CopyProtectionReason(copy)) return reason;
    if (!payment) return "Buyer made no offer";
    if (payment > TESSERACT_RUPEE_CAP - Tesseract_GetRupees()) return "Purse cannot hold payment";
    return nullptr;
}
const char* EquipBlockReason(int fighter, const TesseractGearCopy& copy) {
    if (!Recruited(fighter)) return "This fighter has not joined";
    if (!Eligible(fighter, copy.base)) return "Gear type does not fit this fighter";
    if (!Eligible(fighter, copy)) return "Affix restricted for this fighter";
    return nullptr;
}
void Go(Page p) {
    ui.previousRow[static_cast<int>(ui.page)] = ui.cursor;
    ui.page = p;
    ui.cursor = ui.detailPage = 0;
    ui.readingOffer = false;
    ui.status.clear();
}
int Wrap(int x,int n) { return n ? (x+n)%n : 0; }
bool IsAccessory(int slot) { return slot==TESS_ACCESSORY_ONE || slot==TESS_ACCESSORY_TWO; }
int EquipSlot(u8 base) {
    return IsAccessory(Catalog[base].slot) && ui.slot==TESS_ACCESSORY_TWO ? TESS_ACCESSORY_TWO : Catalog[base].slot;
}
std::string Fold(std::string text) {
    std::transform(text.begin(),text.end(),text.begin(),[](unsigned char c){return char(std::tolower(c));}); return text;
}
std::string Who(const TesseractGearCopy& c) {
    if (!c.wearer || !Recruited(c.wearer-1)) return c.wearer ? "Equipped" : "In bag";
    return FighterName(c.wearer-1);
}
const TesseractGearCopy* Incoming() {
    if (ui.offer>=0 && ui.offer<TESS_GEAR_OFFERS) return &Data().offers[ui.offer].copy;
    if (ui.pending >= 0) return PendingCopy(ui.pending);
    return Find(ui.selected);
}
int FilterEffect(int effect) {
    switch (effect) {
        case FireResistance: return FireWard;
        case SpellMitigation: return SpellWard;
        case PhysicalArmor: return Armor;
        default: return effect;
    }
}

// Gear can roll before its intended wearer joins. Search the same text that the player can read.
std::string VisibleEffect(std::string text) {
    const auto word = [](unsigned char ch) { return std::isalnum(ch) || ch == '_'; };
    for (u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_SARIA, TESS_RECRUIT_DARUNIA, TESS_RECRUIT_RUTO,
                   TESS_RECRUIT_IMPA, TESS_RECRUIT_NABOORU, TESS_RECRUIT_SHEIK, TESS_RECRUIT_BIGGORON,
                   TESS_RECRUIT_NAVI, TESS_RECRUIT_DAMPE }) {
        if (Recruited(id)) continue;
        const std::string_view name = FighterName(id);
        size_t at = 0;
        while ((at = text.find(name, at)) != std::string::npos) {
            const size_t end = at + name.size();
            if ((at && word(text[at - 1])) || (end < text.size() && word(text[end]))) {
                at = end;
            } else {
                text.replace(at, name.size(), "???");
                at += 3;
            }
        }
    }
    return text;
}

constexpr int DetailRows = 5;
std::vector<std::string> DetailLines(const TesseractGearCopy& copy) {
    const std::string text = VisibleEffect(Detail(copy));
    std::vector<std::string> lines;
    for (size_t at = 0; at < text.size();) {
        size_t end = std::min(text.size(), at + 34);
        if (end < text.size()) {
            const size_t space = text.rfind(' ', end);
            if (space != std::string::npos && space > at) end = space;
        }
        lines.emplace_back(text, at, end - at);
        at = end;
        while (at < text.size() && text[at] == ' ') ++at;
    }
    return lines;
}

int PageCount(int lines) { return std::max(1, (lines + DetailRows - 1) / DetailRows); }

bool Match(const TesseractGearCopy& c) {
    auto& f=ui.filters;
    if (!c.id || (f.slot && Catalog[c.base].slot!=f.slot-1 && !(IsAccessory(Catalog[c.base].slot)&&IsAccessory(f.slot-1)))) return false;
    if (f.fighter && !Eligible(f.fighter-1,c)) return false;
    if (f.tier || f.effect) {
        const auto matches = [&](int tier, int effect) {
            return (!f.tier || f.tier - 1 == tier) && (!f.effect || f.effect == FilterEffect(effect));
        };
        const Effect suffix = SuffixStat(c);
        bool found = (PrefixName(c) && matches(PrefixTier(c), PrefixStat(c))) ||
                     (suffix != None && matches(SuffixTier(c), suffix));
        for (int i = 0; !found && i < 3 && c.affix[i]; ++i) {
            found = matches(c.tier[i], std::abs(c.affix[i]));
        }
        if (!found) return false;
    }
    if ((f.protection==1&&!c.locked)||(f.protection==2&&!c.wearer)||(f.protection==3&&(c.locked||c.wearer))) return false;
    return f.search.empty() || Fold(Catalog[c.base].name).find(f.search) != std::string::npos ||
           Fold(VisibleEffect(Detail(c))).find(f.search) != std::string::npos;
}
std::string CopyLabel(const TesseractGearCopy& c) {
    std::string s="#"+std::to_string(c.id)+" "+Tiers[Tier(c)];
    if (const char* prefix = PrefixName(c)) s += std::string(" ") + prefix;
    if (c.locked) s+=" [L]";
    if (c.wearer) s+=" "+Who(c);
    return s;
}
Rows Choices() {
    Rows rows;
    auto add = [&](std::string text, int id, const char* blocked = nullptr) { rows.push_back({ text, id, blocked }); };
    switch (ui.page) {
        case Page::Home:
            if (ui.merchant>=0) { add("Buy rolled gear",3); add("Sell gear",4); }
            add("Shared inventory",0);add("Fighter loadouts",1);add("Pending rewards",2);
            break;
        case Page::Groups: {
            struct Group { int base,count,tier;u32 newest; };
            std::vector<Group> groups;
            for (int b=1;b<TESS_GEAR_BASE_COUNT;++b) {
                Group g{b,0,-1,0};
                for (auto& c:Data().owned[b]) if (Match(c)) {++g.count;g.tier=std::max(g.tier,Tier(c));g.newest=std::max(g.newest,c.id);}
                if (g.count) groups.push_back(g);
            }
            std::sort(groups.begin(),groups.end(),[](const auto& a,const auto& b) {
                if (ui.filters.sort==1 && a.newest!=b.newest) return a.newest>b.newest;
                if (ui.filters.sort==2 && a.tier!=b.tier) return a.tier>b.tier;
                return std::string_view(Catalog[a.base].name)<Catalog[b.base].name;
            });
            for (auto& g:groups) add(std::string(Catalog[g.base].name)+"  "+std::to_string(Count(g.base))+"/10",g.base);
            break;
        }
        case Page::Copies:
            for (const auto& c:Data().owned[ui.base]) if (Match(c)) add(CopyLabel(c),int(c.id));
            if (ui.filters.sort) std::sort(rows.begin(),rows.end(),[](auto& a,auto& b){
                if (ui.filters.sort==2 && Tier(*Find(a.id))!=Tier(*Find(b.id))) return Tier(*Find(a.id))>Tier(*Find(b.id));
                return u32(a.id)>u32(b.id);
            });
            break;
        case Page::Details: {
            auto* c=Find(ui.selected);if (!c) break;
            if (ui.selling) add("Review sale quote",4);
            else {
                add("Compare and equip", 0);
                add("Unequip", 1, c->wearer ? nullptr : "This copy is in the bag");
            }
            add(c->locked ? "Unlock this copy" : "Lock this copy",2);add("Eligible wearers",3);
            break;
        }
        case Page::Fighters:
        case Page::Wearers: {
            const auto* copy = ui.page == Page::Wearers ? Incoming() : nullptr;
            if (ui.page == Page::Wearers && (!copy || !copy->id)) break;
            for (int f = 0; f < TESS_RECRUIT_COUNT; ++f) if (Recruited(f)) {
                const char* reason = copy ? EquipBlockReason(f, *copy) : nullptr;
                add(std::string(FighterName(f)) + (reason ? " [x]" : ""), f, reason);
            }
            break;
        }
        case Page::Filters: {
            const auto& f=ui.filters;
            add("Search: "+(f.search.empty()?std::string("Any"):f.search),0);
            add("Slot: "+std::string(f.slot ? Slots[f.slot-1] : "Any"),1);
            add("Fighter: "+std::string(f.fighter ? FighterName(f.fighter-1):"Any"),2);
            add("Affix: " + VisibleEffect(f.effect ? Effects[f.effect] : "Any"), 3);
            add("Tier: "+std::string(f.tier ? Tiers[f.tier-1] : "Any"),4);
            add("Status: "+std::string(Protection[f.protection]),5);add("Sort: "+std::string(Orders[f.sort]),6);
            add("Clear filters",7);break;
        }
        case Page::Loadout:
            for (int s=0;s<TESS_GEAR_SLOT_COUNT;++s) {
                const auto* c=Worn(ui.fighter,s);
                add(std::string(Slots[s])+"  "+(c ? Catalog[c->base].name : s==TESS_MAIN_HAND ? "Joining weapon":"Empty"),s);
            }
            break;
        case Page::Pending:
            for (int j = 0; j < PendingSlots(); ++j) {
                const auto* c = PendingCopy(j);
                if (c && c->id) add((j / 2 == TESS_GEAR_FINALE_CLAIM ? "Ganon: " : "") + std::string(Tiers[Tier(*c)]) +
                                        " " + Catalog[c->base].name, j);
            }
            break;
        case Page::Offers:
            for (int j=2*ui.merchant;j<2*ui.merchant+2;++j) {
                const auto& o = Data().offers[j];
                if (o.copy.id) {
                    add(std::string(Catalog[o.copy.base].name) + "  " + (o.sold ? "Sold" : Value(o.price)), j,
                        o.sold ? "This listing has sold" : nullptr);
                }
            }
            break;
        case Page::Compare: {
            auto* c=Incoming();if (!c || !c->id) break;
            if (ui.pending<0 && ui.offer<0) {
                add(FighterName(ui.fighter), 0, EquipBlockReason(ui.fighter, *c));
                break;
            }
            if (Count(c->base)<TESS_GEAR_CAP) add("Keep incoming copy",0);
            else for (const auto& mine:Data().owned[c->base]) if (mine.id)
                add("Replace " + CopyLabel(mine), int(mine.id), CopyProtectionReason(mine));
            if (ui.pending>=0) add("Discard incoming reward",-1);
            break;
        }
        case Page::Sale: add("Review and confirm",0);break;
        case Page::Confirm: add("Confirm",0);add("Cancel",1);break;
        default:break;
    }
    return rows;
}

void OpenFighterList(Page page) {
    Go(page);
    const auto rows = Choices();
    const auto current = std::find_if(rows.begin(), rows.end(), [](const Row& row) { return row.id == ui.fighter; });
    if (current != rows.end()) ui.cursor = static_cast<int>(current - rows.begin());
}

int NextFighter(int f,int direction) {
    do {f=Wrap(f+direction,TESS_RECRUIT_COUNT);} while (!Recruited(f));return f;
}
void Confirm(Action action,Page after) {
    ui.action=action;ui.afterConfirm=after;Go(Page::Confirm);
}
void ReturnTo(Page page) {
    Go(page);
    const int last = std::max(0, static_cast<int>(Choices().size()) - 1);
    ui.cursor = std::clamp(ui.previousRow[static_cast<int>(page)], 0, last);
}
void Back() {
    switch (ui.page) {
        case Page::Home:ui.open=false;break;
        case Page::Groups:ui.selling=false;ReturnTo(ui.groupsOrigin);break;
        case Page::Pending:case Page::Offers:case Page::Fighters:
            ui.pending=ui.offer=-1;ui.selling=false;ReturnTo(Page::Home);break;
        case Page::Loadout:OpenFighterList(Page::Fighters);break;
        case Page::Copies:ReturnTo(Page::Groups);break;
        case Page::Filters:ReturnTo(Page::Groups);break;
        case Page::Search:ReturnTo(Page::Filters);break;
        case Page::Details:ReturnTo(ui.detailOrigin);break;
        case Page::Wearers:ReturnTo(ui.wearersOrigin);break;
        case Page::Compare:ReturnTo(ui.compareOrigin);break;
        case Page::Sale:ReturnTo(Page::Details);break;
        case Page::Confirm:ReturnTo(ui.afterConfirm);break;
    }
}
void AdjustFilter(int row,int dir) {
    auto& f=ui.filters;
    switch (row) {
        case 1:f.slot=Wrap(f.slot+dir,TESS_GEAR_SLOT_COUNT+1);break;
        case 2:do { f.fighter=Wrap(f.fighter+dir,TESS_RECRUIT_COUNT+1); } while(f.fighter && !Recruited(f.fighter-1));break;
        case 3:
            // Skip reserved effects and aliases.
            do { f.effect = Wrap(f.effect + dir, AllEffectCount); }
            while (f.effect && (!Effects[f.effect][0] || FilterEffect(f.effect) != f.effect));
            break;
        case 4:f.tier=Wrap(f.tier+dir,8);break;
        case 5:f.protection=Wrap(f.protection+dir,4);break;
        case 6:f.sort=Wrap(f.sort+dir,3);break;
    }
}
void Commit(PlayState* play) {
    const auto* c=Incoming();
    bool ok=false;
    switch (ui.action) {
        case Action::Equip:ok=c && Equip(ui.selected,ui.fighter,EquipSlot(c->base));break;
        case Action::Unequip:ok=Unequip(ui.selected);break;
        case Action::Lock:ok=Lock(ui.selected);break;
        case Action::Sell:ok=Sell(ui.selected,ui.merchant);break;
        case Action::Buy:ok=Buy(ui.offer,ui.replacement);break;
        case Action::Keep:case Action::Discard:
            ok=ResolvePending(ui.pending,ui.replacement,ui.action==Action::Keep);break;
    }
    if (!ok) {Go(ui.afterConfirm);ui.status="Transaction unavailable";return;}
    Play_PerformSave(play);
    if (ui.action==Action::Sell) Go(Count(ui.base)?Page::Copies:Page::Groups);
    else if (ui.action==Action::Buy) {ui.offer=-1;Go(Page::Offers);}
    else if (ui.action==Action::Keep || ui.action==Action::Discard) {ui.pending=-1;Go(Page::Pending);}
    else Go(Page::Details);
    ui.status="Saved";
}
void Select(PlayState* play,const Row& row) {
    if (row.blocked) {
        ui.status = row.blocked;
        return;
    }
    int id=row.id;
    switch (ui.page) {
        case Page::Home:
            ui.pending=ui.offer=-1;ui.selling=id==4;
            ui.groupsOrigin = Page::Home;
            if (id == 1) OpenFighterList(Page::Fighters);
            else Go(id==2 ? Page::Pending : id==3 ? Page::Offers : Page::Groups);
            break;
        case Page::Groups:ui.base=id;Go(Page::Copies);break;
        case Page::Copies:ui.selected=u32(id);ui.detailOrigin=Page::Copies;Go(Page::Details);break;
        case Page::Fighters:ui.fighter=id;Go(Page::Loadout);break;
        case Page::Loadout: {
            ui.slot=id;
            if (auto* c=Worn(ui.fighter,id)) {ui.selected=c->id;ui.detailOrigin=Page::Loadout;Go(Page::Details);}
            else {
                ui.filters={};ui.filters.slot=id+1;ui.filters.fighter=ui.fighter+1;
                ui.groupsOrigin = Page::Loadout;
                Go(Page::Groups);
            }
            break;
        }
        case Page::Pending:ui.pending=id;ui.offer=-1;ui.compareOrigin=Page::Pending;Go(Page::Compare);break;
        case Page::Offers:ui.offer=id;ui.pending=-1;ui.compareOrigin=Page::Offers;Go(Page::Compare);break;
        case Page::Details:
            if (id==0) {ui.compareOrigin=Page::Details;Go(Page::Compare);}
            else if (id==1) Confirm(Action::Unequip,Page::Details);
            else if (id==2) Confirm(Action::Lock,Page::Details);
            else if (id==3) { ui.wearersOrigin = Page::Details; OpenFighterList(Page::Wearers); }
            else Go(Page::Sale);
            break;
        case Page::Wearers:ui.fighter=id;ui.compareOrigin=ui.pending>=0?Page::Pending:ui.offer>=0?Page::Offers:Page::Details;Go(Page::Compare);break;
        case Page::Filters:
            if (!id) {ui.letter=0;Go(Page::Search);}
            else if (id==7) {ui.filters={};Go(Page::Groups);}
            else AdjustFilter(id,1);
            break;
        case Page::Compare:
            if (ui.pending<0 && ui.offer<0) Confirm(Action::Equip,Page::Compare);
            else {
                ui.replacement=id>0 ? u32(id) : 0;
                if (ui.offer>=0 && Tesseract_GetRupees()<Data().offers[ui.offer].price) {ui.status="Insufficient rupees";return;}
                Confirm(ui.offer>=0 ? Action::Buy : id<0 ? Action::Discard : Action::Keep,Page::Compare);
            }
            break;
        case Page::Sale: {
            auto* c=Find(ui.selected);
            if (!c) return;
            if (const char* reason = SaleBlockReason(*c, Count(c->base), SaleQuote(*c, ui.merchant).Total())) {
                ui.status = reason;
                return;
            }
            Confirm(Action::Sell,Page::Sale);break;
        }
        case Page::Confirm:if (id) Back();else Commit(play);break;
        default:break;
    }
}
void Handle(PlayState* play) {
    auto& in=play->state.input[0];
    u16 p=in.press.button;
    int vertical=(p&BTN_DDOWN || (in.cur.stick_y < -28 && in.prev.stick_y >= -28)) ? 1 :
                 (p&BTN_DUP || (in.cur.stick_y > 28 && in.prev.stick_y <= 28)) ? -1 : 0;
    int horiz=(p&BTN_DRIGHT || (in.cur.stick_x > 28 && in.prev.stick_x <= 28)) ? 1 :
              (p&BTN_DLEFT || (in.cur.stick_x < -28 && in.prev.stick_x >= -28)) ? -1 : 0;
    if (ui.readingOffer && (p & (BTN_B | BTN_CLEFT))) {
        ui.readingOffer = false;
        ui.detailPage = 0;
        return;
    }
    if (p&BTN_B) {Back();return;}
    if (ui.page == Page::Compare && (ui.offer >= 0 || ui.pending >= 0) && (p & BTN_CLEFT)) {
        ui.readingOffer = true;
        return;
    }
    if (ui.readingOffer || (ui.page == Page::Details && horiz)) {
        if (const auto* copy = Incoming(); copy && horiz) {
            const int pages = PageCount(static_cast<int>(DetailLines(*copy).size()));
            ui.detailPage = Wrap(ui.detailPage + horiz, pages);
        }
        return;
    }
    if (ui.page==Page::Search) {
        if (horiz||vertical) ui.letter=Wrap(ui.letter+horiz+vertical,27);
        else if (p&BTN_A && ui.filters.search.size()<SearchLength) ui.filters.search+=ui.letter==26?' ':char('a'+ui.letter);
        else if (p&BTN_CLEFT && !ui.filters.search.empty()) ui.filters.search.pop_back();
        else if (p&BTN_R) Go(Page::Groups);
        return;
    }
    auto rows=Choices();
    ui.cursor=std::clamp(ui.cursor,0,std::max(0,int(rows.size())-1));
    if (vertical && !rows.empty()) {ui.cursor=Wrap(ui.cursor+vertical,int(rows.size()));ui.status.clear();}
    else if ((ui.page == Page::Fighters || ui.page == Page::Wearers) && horiz && !rows.empty()) {
        ui.cursor = std::clamp(ui.cursor + VisibleRows * horiz, 0, static_cast<int>(rows.size()) - 1);
        ui.status.clear();
    }
    else if (ui.page==Page::Groups && (p&BTN_CUP)) Go(Page::Filters);
    else if (ui.page==Page::Filters && horiz && !rows.empty()) AdjustFilter(rows[ui.cursor].id,horiz);
    else if (ui.page==Page::Loadout && horiz) ui.fighter=NextFighter(ui.fighter,horiz);
    else if (ui.page==Page::Compare && (p&BTN_CUP)) { ui.wearersOrigin = Page::Compare; OpenFighterList(Page::Wearers); }
    else if (ui.page == Page::Compare && ui.pending < 0 && ui.offer < 0 && (p & BTN_CDOWN)) {
        const auto* copy = Incoming();
        if (copy && IsAccessory(Catalog[copy->base].slot)) {
            ui.slot = EquipSlot(copy->base) == TESS_ACCESSORY_TWO ? TESS_ACCESSORY_ONE : TESS_ACCESSORY_TWO;
        }
    }
    else if (ui.page == Page::Compare && horiz && ui.pending < 0 && ui.offer < 0) {
        ui.fighter = NextFighter(ui.fighter, horiz);
        ui.status.clear();
    }
    else if ((p&BTN_A) && !rows.empty()) Select(play,rows[ui.cursor]);
}

enum class Ink { Paper, Gold, Green, Muted };
void Text(GfxPrint& pr,int x,int y,std::string_view text,Ink ink=Ink::Paper) {
    switch(ink) {
        case Ink::Gold:GfxPrint_SetColor(&pr,255,218,132,255);break;
        case Ink::Green:GfxPrint_SetColor(&pr,159,215,192,255);break;
        case Ink::Muted:GfxPrint_SetColor(&pr,161,157,148,255);break;
        default:GfxPrint_SetColor(&pr,243,239,224,255);break;
    }
    GfxPrint_SetPosPx(&pr,x,y);GfxPrint_Printf(&pr,"%.*s",int(text.size()),text.data());
}
void Lines(GfxPrint& pr, int x, int& y, const std::string& s, int cols = 36, Ink ink = Ink::Paper,
           int lineHeight = 10, int endY = 0) {
    for (size_t at = 0; at < s.size() && (!endY || y < endY);) {
        size_t len=std::min<size_t>(cols,s.size()-at);
        if (at+len<s.size()) {auto cut=s.rfind(' ',at+len);if(cut!=std::string::npos && cut>at) len=cut-at;}
        Text(pr,x,y,std::string_view(s).substr(at,len),ink);y+=lineHeight;at+=len;
        while (at<s.size() && s[at]==' ') ++at;
    }
}
void Panel(Gfx*& g,int x1,int y1,int x2,int y2,u16 color) {
    gDPPipeSync(g++);gDPSetCycleType(g++,G_CYC_FILL);gDPSetFillColor(g++,(u32(color)<<16)|color);gDPFillRectangle(g++,x1,y1,x2,y2);
}
constexpr int CompareGlyphWidth = 8;
constexpr int CompareColumnChars = 18;
constexpr int CompareLineHeight = 8;
constexpr int CompareLeftX = 16;
constexpr int CompareRightX = 164;
constexpr int CompareHeadingY = 34;
constexpr int CompareItemY = 44;
constexpr int CompareColumnEndY = 172;

void CompareAffix(GfxPrint& pr, int x, int& y, int tier, std::string_view value, const char* name, int endY) {
    if (endY && y >= endY) return;
    const std::string_view tierName = Tiers[tier];
    if (!name && tierName.size() + 1 + value.size() <= CompareColumnChars) {
        Text(pr, x, y, tierName, Ink::Gold);
        Text(pr, x + CompareGlyphWidth * static_cast<int>(tierName.size() + 1), y, value);
    } else {
        std::string heading(tierName);
        if (name) {
            heading += ' ';
            heading += name;
        }
        Lines(pr, x, y, heading, CompareColumnChars, Ink::Gold, CompareLineHeight, endY);
        if (endY && y >= endY) return;
        if (value.size() >= CompareColumnChars) {
            Lines(pr, x, y, std::string(value), CompareColumnChars, Ink::Paper, CompareLineHeight, endY);
            return;
        }
        Text(pr, x + CompareGlyphWidth, y, value);
    }
    y += CompareLineHeight;
}

std::string CompareSuffixValue(const TesseractGearCopy& copy) {
    switch (SuffixStat(copy)) {
        case WardingBellLightResistance:
            return "Ward block: target +" + std::to_string(WardingBellResistance) + "% Light resist " +
                   std::to_string(WardingBellTicks) + " ticks";
        case SafePassageMovementResistance:
            return "Rescue Line ally: " + std::to_string(SafePassageResistance) + "% less slow for " +
                   std::to_string(SafePassageTicks) + " ticks";
        case SupportManaCost:
            return "Pay full. Every " + std::to_string(ThirdCupCastCount) + "rd successful aid refunds " +
                   std::to_string(ThirdCupManaRefund) + " MP";
        default:
            return SuffixValue(copy, true);
    }
}

int CopyColumn(GfxPrint& pr, int x, const TesseractGearCopy* c, int endY) {
    if (!c || !c->id) {
        Text(pr, x, CompareItemY, "Empty", Ink::Muted);
        return CompareItemY + CompareLineHeight;
    }
    Text(pr, x, CompareItemY, std::string_view(Catalog[c->base].name).substr(0, CompareColumnChars), Ink::Gold);
    Text(pr, x, CompareItemY + CompareLineHeight, "#" + std::to_string(c->id), Ink::Green);
    Text(pr, x, CompareItemY + 2 * CompareLineHeight, Tiers[Tier(*c)], Ink::Green);
    int y = CompareItemY + 3 * CompareLineHeight;
    const int detailEndY = endY ? endY - CompareLineHeight : 0;
    if (const char* name = PrefixName(*c)) {
        CompareAffix(pr, x, y, PrefixTier(*c), VisibleEffect(PrefixValue(*c)), name, detailEndY);
    }
    if (const char* name = SuffixName(*c)) {
        CompareAffix(pr, x, y, SuffixTier(*c), VisibleEffect(CompareSuffixValue(*c)), name, detailEndY);
    }
    for (int i = 0; i < 3 && c->affix[i]; ++i) {
        const bool last = i == 2 || !c->affix[i + 1];
        const char* name = last && c->tier[i] == 6 ? ArtifactName(*c) : nullptr;
        const auto value = VisibleEffect(AffixValue(*c, i));
        if (!value.empty()) CompareAffix(pr, x, y, c->tier[i], value, name, detailEndY);
    }
    if (const char* power = BasePower(c->base)) {
        Lines(pr, x, y, VisibleEffect(power), CompareColumnChars, Ink::Green, CompareLineHeight, detailEndY);
    }
    if (detailEndY && y >= detailEndY) {
        Text(pr, x, y, "More in Details", Ink::Muted);
        y += CompareLineHeight;
    } else {
        std::string owner = Who(*c);
        if (c->locked) owner += " [L]";
        Lines(pr, x, y, owner, CompareColumnChars, Ink::Green, CompareLineHeight, endY);
    }
    return y;
}

void DrawUnequippedCopy(GfxPrint& pr, int& y, const TesseractGearCopy& copy) {
    Text(pr, CompareRightX, y, Slots[copy.slot], Ink::Green);
    y += CompareLineHeight;
    Lines(pr, CompareRightX, y, Catalog[copy.base].name, CompareColumnChars, Ink::Gold, CompareLineHeight);
    Text(pr, CompareRightX, y, "#" + std::to_string(copy.id), Ink::Green);
    y += 2 * CompareLineHeight;
}

std::string PrintableWearers(const TesseractGearCopy& copy) {
    std::string names;
    int count = 0;
    for (int fighter = 0; fighter < TESS_RECRUIT_COUNT; ++fighter) {
        if (!Recruited(fighter) || !Eligible(fighter, copy)) continue;
        if (count++) names += ", ";
        names += FighterName(fighter);
    }
    if (!count) return "None recruited";
    if (names.size() > 26) return std::to_string(count) + " eligible";
    return names;
}
const char* Title() {
    switch(ui.page) {
        case Page::Home:return ui.merchant>=0?Merchants[ui.merchant]:"Combat gear";
        case Page::Groups:return ui.selling?"Sell gear":"Shared inventory";
        case Page::Copies:return Catalog[ui.base].name;
        case Page::Details:return "Gear details";
        case Page::Wearers:return "Recruited wearers";
        case Page::Filters:return "Inventory filters";
        case Page::Search:return "Find gear by name or affix";
        case Page::Fighters:return "Fighter loadouts";
        case Page::Loadout:return "Fighter loadout";
        case Page::Pending:return "Pending rewards";
        case Page::Offers:return "Featured stock";
        case Page::Compare:return "Compare gear";
        case Page::Sale:return "Buyer quote";
        case Page::Confirm:return ui.action == Action::Sell ? "Confirm transaction" : "Confirm gear";
    }
    return "";
}

const char* GearControlHint(bool canChoose, int pages, bool accessory, bool equip) {
    if (ui.page == Page::Groups) return "A Open    C-Up Filters    B Back";
    if (ui.page == Page::Fighters || (ui.page == Page::Wearers && canChoose)) return "A Select  Left/Right Page  B Back";
    if (ui.page == Page::Wearers) return "Left/Right Page  B Back";
    if (ui.page == Page::Loadout) return "A Open  Left/Right Fighter  B Back";
    if (ui.page == Page::Details && pages > 1) return "Left/Right Text  A Select  B Back";
    if (ui.page == Page::Compare && (ui.offer >= 0 || ui.pending >= 0)) {
        return canChoose ? "A Pick C-Left Read C-Up List B Back" : "C-Left Read  C-Up List  B Back";
    }
    if (ui.page == Page::Compare) {
        if (accessory) return canChoose ? "A Equip C-Down Slot C-Up List B Back" : "C-Down Slot  C-Up Wearers  B Back";
        if (canChoose) return equip ? "A Equip  C-Up Wearers  B Back" : "A Choose  C-Up Wearers  B Back";
        return "C-Up Wearers  B Back";
    }
    return "A Select    B Back";
}

const TesseractGearCopy* ComparisonReplacement(const Rows& rows) {
    u32 replacement = ui.replacement;
    if (ui.page == Page::Compare && ui.cursor >= 0 && ui.cursor < static_cast<int>(rows.size())) {
        replacement = rows[ui.cursor].id > 0 ? static_cast<u32>(rows[ui.cursor].id) : 0;
    }
    return replacement ? Find(replacement) : nullptr;
}

void SpeakGearFocus(const Input& input) {
    if (!CVarGetInteger(CVAR_SETTING("A11yTTS"), 0)) {
        ui.spokenFocus.clear();
        return;
    }
    if (!ui.open || (!ui.spokenFocus.empty() && !input.press.button &&
                     input.cur.stick_x == input.prev.stick_x && input.cur.stick_y == input.prev.stick_y)) return;

    const auto rows = Choices();
    const auto* row = ui.cursor >= 0 && ui.cursor < static_cast<int>(rows.size()) ? &rows[ui.cursor] : nullptr;
    const auto* copy = Incoming();
    const bool offer = ui.offer >= 0 && ui.offer < TESS_GEAR_OFFERS;
    const bool equip = copy && copy->id && !offer && ui.pending < 0 &&
                       (ui.page == Page::Compare || (ui.page == Page::Confirm && ui.action == Action::Equip));
    const bool accessory = equip && IsAccessory(Catalog[copy->base].slot);
    int pages = 1;
    std::string text = ui.readingOffer ? "Gear details" : Title();
    const auto add = [&text](std::string_view part) {
        if (part.empty()) return;
        if (!text.empty()) text += ". ";
        text += part;
    };
    const auto addEffect = [&add](std::string value) { add(VisibleEffect(std::move(value))); };
    const auto addAffixes = [&addEffect](const TesseractGearCopy& item) {
        if (PrefixName(item)) addEffect(std::string(Tiers[PrefixTier(item)]) + " " + PrefixValue(item));
        if (const char* suffix = SuffixName(item)) {
            addEffect(std::string(Tiers[SuffixTier(item)]) + " " + suffix + ". " + CompareSuffixValue(item));
        }
        for (int i = 0; i < 3 && item.affix[i]; ++i) {
            const bool last = i == 2 || !item.affix[i + 1];
            if (last && item.tier[i] == 6) {
                if (const char* artifact = ArtifactName(item)) addEffect(artifact);
            }
            const auto value = AffixValue(item, i);
            if (!value.empty()) addEffect(std::string(Tiers[item.tier[i]]) + " " + value);
        }
        if (const char* power = BasePower(item.base)) addEffect(power);
    };
    if (ui.merchant >= 0 && (ui.page == Page::Home || ui.page == Page::Offers || ui.page == Page::Compare ||
                            ui.page == Page::Sale || ui.page == Page::Confirm)) {
        add("Purse " + Value(Tesseract_GetRupees()) + " rupees");
    }
    if (copy && copy->id && (ui.page == Page::Details || ui.readingOffer || ui.page == Page::Compare ||
                            ui.page == Page::Confirm || ui.page == Page::Sale)) {
        add(Catalog[copy->base].name);
        add(CopyLabel(*copy));
        if (ui.page == Page::Details || ui.readingOffer) {
            const auto lines = DetailLines(*copy);
            pages = PageCount(static_cast<int>(lines.size()));
            const int page = std::min(ui.detailPage, pages - 1);
            if (pages > 1) add("Text page " + std::to_string(page + 1) + " of " + std::to_string(pages));
            std::string description;
            for (int i = page * DetailRows; i < (page + 1) * DetailRows && i < static_cast<int>(lines.size()); ++i) {
                if (!description.empty()) description += ' ';
                description += lines[i];
            }
            add(description);
            add("Wearers " + PrintableWearers(*copy));
            if (Data().questBase[copy->base]) add("Quest sale minimum 1");
        } else if (ui.merchant >= 0 && (ui.page == Page::Sale || (ui.page == Page::Confirm && ui.action == Action::Sell))) {
            const Quote price = SaleQuote(*copy, ui.merchant);
            const int owned = Count(copy->base);
            const int minimum = Data().questBase[copy->base];
            const char* blocked = SaleBlockReason(*copy, owned, price.Total());
            add("Owned " + std::to_string(owned) + ", minimum " + std::to_string(minimum) +
                ", remaining " + std::to_string(blocked ? owned : owned - 1));
            if (blocked) add(blocked);
            add("Payment " + Value(price.Total()) + " rupees");
            if (price.basePremium || price.affixPremium) {
                add("Sale value " + Value(price.base) + ", base premium " + Value(price.basePremium) +
                    ", affix premium " + Value(price.affixPremium));
            }
        } else if (ui.page == Page::Compare || ui.page == Page::Confirm) {
            addAffixes(*copy);
            if (offer) {
                const u32 base = BuyBase(copy->base);
                const u32 price = Data().offers[ui.offer].price;
                add("Total " + Value(price) + " rupees. Base price " + Value(base) +
                    ", affix premium " + Value(price > base ? price - base : 0));
            }
            if (offer || ui.pending >= 0) {
                if (const auto* replacement = ComparisonReplacement(rows)) {
                    add("Replacement " + std::string(Catalog[replacement->base].name) + " " + CopyLabel(*replacement));
                    addAffixes(*replacement);
                }
            } else if (equip) {
                const int slot = EquipSlot(copy->base);
                add(Slots[slot]);
                if (!EquipBlockReason(ui.fighter, *copy)) {
                    const auto* current = Worn(ui.fighter, slot);
                    if (current && current != copy) {
                        add("Will unequip " + std::string(Catalog[current->base].name) + " " + CopyLabel(*current));
                        addAffixes(*current);
                    }
                    if (Catalog[copy->base].twoHanded) {
                        const auto* off = Worn(ui.fighter, TESS_OFF_HAND);
                        if (off && off != current && off != copy) {
                            add("Will unequip " + std::string(Catalog[off->base].name) + " " + CopyLabel(*off));
                        }
                    }
                }
            }
        }
    }
    if (ui.readingOffer) {
        add(pages > 1 ? "Left or right for text. B back" : "B back");
    } else if (ui.page == Page::Search) {
        add(ui.filters.search.empty() ? "Empty search" : ui.filters.search);
        add(ui.letter == 26 ? "Space" : std::string(1, static_cast<char>('a' + ui.letter)));
        add("Directions choose a letter. A add. C-Left delete. R search");
    } else {
        if (ui.page == Page::Loadout && Recruited(ui.fighter)) {
            add(FighterName(ui.fighter));
            add(ui.fighter == TESS_RECRUIT_NONE || Tesseract_IsInParty(ui.fighter) ? "Active" : "Reserve");
        }
        if (row) {
            add(row->text);
            if (row->blocked) add(row->blocked);
        } else if (rows.empty()) {
            add("No matches");
        }
        if (!row || !row->blocked || ui.status != row->blocked) add(ui.status);
        if (ui.page == Page::Filters) add("Left or right changes the filter");
        add(GearControlHint(row && !row->blocked, pages, accessory, equip));
    }
    if (text == ui.spokenFocus) return;
    ui.spokenFocus = text;
    SohFileSelect_SpeakAppearance(ui.spokenFocus.c_str());
}

void DrawContent(GfxPrint& pr) {
    const auto rows = Choices();
    const auto* copy = Incoming();
    const bool offer = ui.offer >= 0 && ui.offer < TESS_GEAR_OFFERS;
    const bool quote = ui.page == Page::Sale || (ui.page == Page::Confirm && ui.action == Action::Sell);
    const bool comparison = !quote && copy && copy->id && (ui.page == Page::Compare || ui.page == Page::Confirm);
    const bool equip = comparison && !offer && ui.pending < 0 && (ui.page == Page::Compare || ui.action == Action::Equip);
    const bool accessory = equip && IsAccessory(Catalog[copy->base].slot);
    const bool twoHanded = equip && Catalog[copy->base].twoHanded;
    const auto* selected = ui.cursor >= 0 && ui.cursor < static_cast<int>(rows.size()) ? &rows[ui.cursor] : nullptr;
    const bool canChoose = selected && !selected->blocked;
    int rowY = 58;
    std::string_view status = ui.status;
    if ((ui.page == Page::Compare || ui.page == Page::Wearers) && selected && selected->blocked) {
        status = selected->blocked;
    }

    Text(pr, 19, 21, ui.readingOffer ? "Gear details" : Title(), Ink::Gold);
    const std::string balance = "Rupees " + Value(Tesseract_GetRupees());
    Text(pr, 301 - 8 * static_cast<int>(balance.size()), comparison ? 21 : 34, balance, Ink::Green);
    int pages = 1;
    if ((ui.page == Page::Details || ui.readingOffer) && copy) {
        Text(pr, 20, 48, Catalog[copy->base].name, Ink::Gold);
        Text(pr, 20, 62, CopyLabel(*copy), Ink::Green);
        const auto lines = DetailLines(*copy);
        pages = PageCount(static_cast<int>(lines.size()));
        const int first = std::min(ui.detailPage, pages - 1) * DetailRows;
        for (int i = 0; i < DetailRows && first + i < static_cast<int>(lines.size()); ++i)
            Text(pr, 20, 76 + 10 * i, lines[first + i]);
        Text(pr, 20, 126, "Wearers " + PrintableWearers(*copy), Ink::Green);
        if (Data().questBase[copy->base]) Text(pr, 20, 136, "Quest sale minimum 1", Ink::Muted);
        if (pages > 1) Text(pr, 242, 48, std::to_string(first / DetailRows + 1) + "/" + std::to_string(pages), Ink::Gold);
        if (ui.readingOffer) {
            Text(pr, 20, 210, pages > 1 ? "Left/Right Text    B Back" : "B Back", Ink::Green);
            return;
        }
        rowY = 146;
    } else if (ui.page == Page::Home && ui.merchant >= 0) {
        const auto& preference = Preferences[ui.merchant];
        Text(pr, 20, 43, std::string(preference.family) + " / " + Effects[preference.affix], Ink::Green);
    } else if (ui.page == Page::Search) {
        Text(pr, 20, 61, ui.filters.search + "_", Ink::Gold);
        const char letter = ui.letter == 26 ? ' ' : static_cast<char>('a' + ui.letter);
        Text(pr, 20, 87, ui.letter == 26 ? "[Space]" : std::string("[") + letter + "]");
        Text(pr, 20, 160, "Directions choose a letter", Ink::Green);
        Text(pr, 20, 175, "A Add   C-Left Delete   R Search", Ink::Green);
    } else if (quote && copy && ui.merchant >= 0) {
        const Quote price = SaleQuote(*copy, ui.merchant);
        const int owned = Count(copy->base);
        const int minimum = Data().questBase[copy->base];
        const char* blocked = SaleBlockReason(*copy, owned, price.Total());
        const int remaining = blocked ? owned : owned - 1;
        if (blocked) status = blocked;

        const auto& preference = Preferences[ui.merchant];
        std::string baseLabel = "Base premium";
        std::string affixLabel = "Affix premium";
        if (price.basePremium) baseLabel += std::string(" (") + preference.family + ")";
        if (price.affixPremium) affixLabel += std::string(" (") + Effects[preference.affix] + ")";

        Text(pr, 20, 52, std::string(Catalog[copy->base].name) + " #" + std::to_string(copy->id), Ink::Gold);
        Text(pr, 20, 67, "Owned " + std::to_string(owned) + "  Minimum " + std::to_string(minimum) +
                             "  Remaining " + std::to_string(remaining));
        Text(pr, 20, 82, "Sale value  " + Value(price.base));
        Text(pr, 20, 94, baseLabel + "  " + Value(price.basePremium));
        Text(pr, 20, 106, affixLabel + "  " + Value(price.affixPremium));
        Text(pr, 20, 118, "Payment  " + Value(price.Total()), Ink::Green);
        rowY = 139;
    } else if (comparison) {
        const TesseractGearCopy* other = nullptr;
        const TesseractGearCopy* offHand = nullptr;
        const bool equipBlocked = equip && EquipBlockReason(ui.fighter, *copy);
        if (offer || ui.pending >= 0) {
            other = ComparisonReplacement(rows);
        } else if (!equipBlocked && Eligible(ui.fighter, *copy)) {
            other = Worn(ui.fighter, EquipSlot(copy->base));
            if (twoHanded) {
                const auto* wornOff = Worn(ui.fighter, TESS_OFF_HAND);
                if (wornOff != other && wornOff != copy) offHand = wornOff;
            }
        }
        Text(pr, CompareLeftX, CompareHeadingY,
             offer || ui.pending >= 0 ? "Incoming" : twoHanded ? "Selected (2-hand)" : "Selected", Ink::Gold);
        const char* heading = "Current loadout";
        if (offer || ui.pending >= 0) heading = "Replacement";
        else if (accessory) heading = Slots[EquipSlot(copy->base)];
        else if (offHand) heading = "Will unequip";
        else if (equipBlocked) heading = "Unavailable";
        Text(pr, CompareRightX, CompareHeadingY, heading, Ink::Gold);
        const int incomingEnd = CopyColumn(pr, CompareLeftX, copy, CompareColumnEndY);
        int replacementEnd = CompareItemY;
        if (offHand) {
            if (other && other != copy) DrawUnequippedCopy(pr, replacementEnd, *other);
            DrawUnequippedCopy(pr, replacementEnd, *offHand);
        } else if (!equipBlocked) {
            replacementEnd = CopyColumn(pr, CompareRightX, other, CompareColumnEndY);
        }
        const int columnsEnd = std::max(incomingEnd, replacementEnd);
        if (offer) {
            const u32 base = BuyBase(copy->base);
            const u32 price = Data().offers[ui.offer].price;
            const u32 premium = price > base ? price - base : 0;
            const int priceY = std::max(133, columnsEnd);
            Text(pr, 20, priceY, "Base price " + Value(base));
            Text(pr, 164, priceY, "Total " + Value(price), Ink::Green);
            Text(pr, 20, priceY + CompareLineHeight, "Affix premium " + Value(premium));
            rowY = priceY + 2 * CompareLineHeight;
        } else {
            rowY = std::max(149, columnsEnd + 6);
        }
    } else if (ui.page == Page::Loadout) {
        Text(pr, 20, 43, FighterName(ui.fighter), Ink::Green);
        Text(pr, 252, 43, ui.fighter == TESS_RECRUIT_NONE || Tesseract_IsInParty(ui.fighter) ? "Active" : "Reserve",
             Ink::Green);
    }

    const int choiceLimit = comparison ? 207 : 193;
    const int capacity = std::clamp((choiceLimit - rowY) / 11, 0, VisibleRows);
    const int count = static_cast<int>(rows.size());
    const int start = std::clamp(ui.cursor - capacity + 1, 0, std::max(0, count - capacity));
    for (int i = start; i < std::min(count, start + capacity); ++i) {
        const Row& row = rows[i];
        const Ink ink = row.blocked ? Ink::Muted : i == ui.cursor ? Ink::Gold : Ink::Paper;
        Text(pr, 17, rowY, i == ui.cursor ? ">" : " ", ink);
        Text(pr, 29, rowY, std::string_view(row.text).substr(0, 34), ink);
        rowY += 11;
    }
    if (rows.empty() && ui.page != Page::Search) Text(pr, 20, rowY, "No matches", Ink::Muted);
    const int controlsY = comparison ? 216 : 210;
    if (count > 1 && capacity < count) {
        Text(pr, comparison ? 262 : 256, comparison ? 205 : 187,
             std::to_string(ui.cursor + 1) + "/" + std::to_string(count), Ink::Muted);
    }
    if (!status.empty()) Text(pr, 20, comparison ? 205 : 197, status, Ink::Gold);
    Text(pr, 20, controlsY, GearControlHint(canChoose, pages, accessory, equip), Ink::Green);
}

void Draw(PlayState* play) {
    GraphicsContext* ctx = play->state.gfxCtx;
    Gfx* start = ctx->polyOpa.p;
    Gfx* gfx = Graph_GfxPlusOne(start);
    gSPDisplayList(ctx->overlay.p++, gfx);
    Panel(gfx, 9, 13, 309, 226, GPACK_RGBA5551(14, 20, 29, 1));
    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    GfxPrint printer{};
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, gfx);
    DrawContent(printer);
    gfx = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(start, gfx);
    ctx->polyOpa.p = gfx;
}

int Merchant(s16 shopkeeperType) {
    switch (shopkeeperType) {
        case OSSAN_TYPE_KOKIRI: return 0;
        case OSSAN_TYPE_GORON: return 1;
        case OSSAN_TYPE_ZORA: return 2;
        default: return -1;
    }
}
}

extern "C" void Tesseract_OpenGearMenu(void) {
    if (!gSaveContext.ship.tesseractEnabled) return;
    ui = {};
    ui.open = true;
}

extern "C" bool Tesseract_UpdateGearMenu(PlayState* play) {
    if (!gSaveContext.ship.tesseractEnabled || !ui.open || ui.merchant >= 0) return false;
    if (play->state.input[0].press.button & BTN_START) {
        ui.open = false;
        return false;
    }
    Handle(play);
    SpeakGearFocus(play->state.input[0]);
    return true;
}

extern "C" bool Tesseract_DrawGearMenu(PlayState* play) {
    if (!gSaveContext.ship.tesseractEnabled || !ui.open || ui.merchant >= 0) return false;
    Draw(play);
    return true;
}

extern "C" s32 Tesseract_UpdateGearShop(PlayState* play, s16 shopkeeperType) {
    const int merchant = Merchant(shopkeeperType);
    if (!gSaveContext.ship.tesseractEnabled || merchant < 0) return 0;
    const bool continuing = vendorPlay == play && vendor == merchant && play->gameplayFrames - vendorFrame <= 1;
    vendorPlay = play;
    vendorFrame = play->gameplayFrames;
    vendor = merchant;
    auto& input = play->state.input[0];
    if (!continuing && ui.merchant >= 0) ui = {};
    if (!ui.open || ui.merchant != merchant) {
        if (!(input.press.button & BTN_CUP) || Message_GetState(&play->msgCtx) != TEXT_STATE_CHOICE) return 0;
        ui = {};
        ui.open = true;
        ui.merchant = merchant;
        PrepareOffers(play, merchant);
    } else {
        Handle(play);
    }
    SpeakGearFocus(input);
    input.press.button &= ~(BTN_A | BTN_B | BTN_START | BTN_CUP | BTN_CDOWN | BTN_CLEFT | BTN_CRIGHT |
                            BTN_DUP | BTN_DDOWN | BTN_DLEFT | BTN_DRIGHT | BTN_R);
    return ui.open ? 1 : -1;
}

extern "C" void Tesseract_DrawGearShop(PlayState* play) {
    if (!gSaveContext.ship.tesseractEnabled || vendorPlay != play || play->gameplayFrames - vendorFrame > 1) return;
    if (ui.open && ui.merchant == vendor) {
        Draw(play);
    } else if (Message_GetState(&play->msgCtx) == TEXT_STATE_CHOICE) {
        GfxPrint printer{};
        GfxPrint_Init(&printer);
        GfxPrint_Open(&printer, play->state.gfxCtx->overlay.p);
        Text(printer, 20, 15, "C-Up  Combat gear", Ink::Gold);
        play->state.gfxCtx->overlay.p = GfxPrint_Close(&printer);
        GfxPrint_Destroy(&printer);
    }
}
