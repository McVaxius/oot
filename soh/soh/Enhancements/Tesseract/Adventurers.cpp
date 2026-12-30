#include "Adventurers.h"
#include "Campaign.h"
#include "DungeonEvents.h"
#include "Story.h"
#include "Wallet.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <string>
#include <utility>

extern "C" {
#include "global.h"
#include "objects/object_daiku/object_daiku.h"
#include "objects/object_gla/object_gla.h"
#include "objects/object_oF1d_map/object_oF1d_map.h"
#include "objects/object_sd/object_sd.h"
#include "objects/object_shopnuts/object_shopnuts.h"
#include "objects/object_zo/object_zo.h"
extern PlayState* gPlayState;
}

namespace {
enum Job : u8 { Offered, Accepted, Helped, Refused, Failed };
enum ContactKind : u8 { Merchant, Party, BranchContact, ContactCount };
enum TextId : u16 { MarketText = 0x7E40, GoodsText, TradeText, ConfirmText, JobText, ResultText };
enum class Good : u8 { Red, Green, Stick, Nut, Seed, Bomb, Arrow };

struct Product {
    const char* name;
    u8 item;
    u8 bundle;
    u8 buy;
    u8 capacityUpgrade;
};
constexpr u8 Bottle = 0xFF;
constexpr Product products[] = {
    { "Red potion", ITEM_POTION_RED, 1, 30, Bottle },
    { "Green potion", ITEM_POTION_GREEN, 1, 25, Bottle },
    { "Deku sticks", ITEM_STICK, 2, 10, UPG_STICKS },
    { "Deku nuts", ITEM_NUT, 5, 16, UPG_NUTS },
    { "Deku seeds", ITEM_SLINGSHOT, 5, 12, UPG_BULLET_BAG },
    { "Bombs", ITEM_BOMB, 5, 24, UPG_BOMB_BAG },
    { "Arrows", ITEM_BOW, 5, 15, UPG_QUIVER },
};

struct Pose {
    const char* skeleton;
    const char* idle;
    const char* eyes[3];
    const char* mouth;
    f32 scale;
    f32 focus;
    bool flex = true;
};
constexpr Pose poses[] = {
    { gBusinessScrubSkel, gBusinessScrubNervousIdleAnim, {}, nullptr, 0.01f, 31.0f, false },
    { object_daiku_Skel_007958, object_daiku_Anim_007DE0, {}, nullptr, 0.008f, 49.0f },
    { gGoronSkel, gGoronAnim_003768, { gGoronCsEyeOpenTex, gGoronCsEyeHalfTex, gGoronCsEyeClosedTex },
      gGoronCsMouthNeutralTex, 0.01f, 47.0f },
    { gZoraSkel, gZoraIdleAnim, { gZoraEyeOpenTex, gZoraEyeHalfTex, gZoraEyeClosedTex }, nullptr, 0.01f, 50.0f },
    { gEnHeishiSkel, gEnHeishiIdleAnim, {}, nullptr, 0.01f, 53.0f, false },
    { gGerudoPurpleSkel, gGerudoPurpleLookingAboutAnim,
      { gGerudoPurpleEyeOpenTex, gGerudoPurpleEyeHalfTex, gGerudoPurpleEyeClosedTex }, nullptr, 0.01f, 52.0f },
};

struct MarketSite {
    s8 room;
    Vec3f merchant;
    Vec3f party;
    s16 yaw;
    const char* landmark;
};

struct Region {
    s16 scene;
    s16 branch;
    u8 event;
    u8 localRecruit;
    Good goods[TESS_MARKET_GOOD_COUNT];
    const char* name;
    const char* party;
    const char* contact;
    const char* destination;
    const char* greeting;
    const char* request;
    const char* job;
    const char* helped;
    const char* failed;
    MarketSite site;
    TesseractEventPartyMember branchMember{};
};
constexpr Region regions[] = {
    { SCENE_KOKIRI_FOREST, SCENE_FOREST_TEMPLE, TESS_EVENT_GARDEN_RESCUE, TESS_RECRUIT_MIDO,
      { Good::Red, Good::Stick, Good::Nut },
      "Forest market", "Forest scouts", "Lark, scout captain", "Forest Temple garden",
      "We gather Deku sticks and nuts for the stall by Saria's house.",
      "One of our scouts is trapped in the Forest Temple garden.",
      "Go down the steps and fight off the monsters by the west wall.",
      "The scout is home and the forest remedies are back in stock.",
      "The scout's pack was lost. Remedies are short until our next delivery.",
      { 0, { 300, 0, 460 }, { 490, 0, 460 }, 0, "Lawn in front of Saria's house" },
      { "Forest scout", "The forest scouts' lookout is pinned against the garden wall." } },
    { SCENE_LON_LON_RANCH, SCENE_DODONGOS_CAVERN, TESS_EVENT_LOADING_FIGHT, TESS_RECRUIT_TALON,
      { Good::Seed, Good::Red, Good::Nut },
      "Ranch market", "Field carters", "Orin, lead carter", "Dodongo's Cavern loading bay",
      "We haul supplies from the cavern to the ranch.",
      "Our cart's under attack in Dodongo's Cavern!",
      "Head east from the main cavern. Help the carter in the loading bay.",
      "We brought the cart back whole. The ranch stall is stocked again.",
      "The freight was lost. We need more provisions until the next cart.",
      { 0, { 955, 0, -2900 }, { 955, 0, -2705 }, -0x4000, "Yard wall by the stable" },
      { "Field carter", "The field carters are under attack. Help defend the loading bay." } },
    { SCENE_GORON_CITY, SCENE_FIRE_TEMPLE, TESS_EVENT_FORGE_CACHE, TESS_RECRUIT_MEDIGORON,
      { Good::Bomb, Good::Nut, Good::Red },
      "Mountain market", "Forge crew", "Flint, forge hauler", "Fire Temple forge vault",
      "We carry bombs up here so you can stock up before the trail.",
      "Our shipment's past the upper west door in the Fire Temple.",
      "Cross the bridge. Break the seal and defeat both guardians.",
      "The recovered shipment made it to the city. Metalwork supplies are easier to get.",
      "The vault shipment never arrived. We are awaiting replacement supplies.",
      { 3, { -435, 600, 805 }, { -250, 600, 835 }, 0, "Upper ring by the trail entrance" } },
    { SCENE_LAKE_HYLIA, SCENE_WATER_TEMPLE, TESS_EVENT_DOCK_RESCUE, TESS_RECRUIT_ZORA_COURIER,
      { Good::Green, Good::Red, Good::Arrow },
      "Lake market", "Lakeside divers", "Neri, dive leader", "Water Temple maintenance dock",
      "We bring up treasures from the lake and trade them for supplies.",
      "One of our divers is cornered inside the Water Temple!",
      "Follow the upper path north. Save the diver at the dock.",
      "The diver brought the salvage back. We can restock the restorative shelf.",
      "We lost the salvage. Restoratives are short until the next dive.",
      { 0, { -2240, -883.2f, 2040 }, { -2360, -904.1f, 2200 }, -0x8000, "Rise along the field path" },
      { "Lakeside diver", "Monsters have cornered a member of the lakeside party at the dock." } },
    { SCENE_KAKARIKO_VILLAGE, SCENE_SHADOW_TEMPLE, TESS_EVENT_CRYPT_FIGHT, TESS_RECRUIT_HYRULE_GUARD,
      { Good::Nut, Good::Red, Good::Stick },
      "Village market", "Night watch", "Linn, watch lead", "Shadow Temple side crypt",
      "We keep watch over this lane while the village sleeps.",
      "The night watch needs help in the Shadow Temple.",
      "Go west around the inner wall. Help the patrol fight in the crypt.",
      "The watch remembers your help. Protective supplies are back on the shelf.",
      "The watch came back short of supplies. The next shift will resupply us.",
      { 0, { -640, 0, 615 }, { -450, 0, 640 }, 0, "Lower lane past the guest house" },
      { "Night watch guard", "The night watch is fighting in the crypt. You can join in." } },
    { SCENE_GERUDO_VALLEY, SCENE_SPIRIT_TEMPLE, TESS_EVENT_REFUGE_DELVER, TESS_RECRUIT_GERUDO_GUARD,
      { Good::Arrow, Good::Green, Good::Bomb },
      "Desert market", "Caravan guards", "Sahra, caravan escort", "Spirit Temple caravan refuge",
      "We rest our horses here before we cross the bridge.",
      "One of our guards is hurt inside the Spirit Temple.",
      "Look east of the entrance. Heal the guard or lead them to safety.",
      "The guard made it back. The reopened stop can supply the next caravan.",
      "The guard did not make it back with supplies. Another caravan must restock us.",
      { 0, { 2530, -236.65f, 480 }, { 2550, -252.29f, 670 }, 0x4000, "Field path before the bridge" },
      { "Caravan guard", "The caravan guards' escort is wounded and waiting at the refuge." } },
};
static_assert(ARRAY_COUNT(regions) == TESS_REGIONAL_PARTY_COUNT && ARRAY_COUNT(poses) == ARRAY_COUNT(regions));

struct Contact {
    Actor actor;
    SkelAnime skeleton;
    bool animated;
    bool restocked;
};
struct TradeQuote {
    u32 day = 0;
    u16 buy = 0;
    u16 sell = 0;
    u8 stock = 0;
};
struct Conversation {
    Actor* owner = nullptr;
    u16 textId = 0;
    TradeQuote quote{};
    u8 good = 0;
    bool selling = false;
    std::string text;
};
s16 contactId = -1;
Actor* contacts[ContactCount]{};
Conversation speech;
constexpr const char* ContactTag = "TesseractRegionalContact";

u32 Day() {
    return static_cast<u32>(std::max<s32>(0, gSaveContext.totalDays)) + 1u;
}

u8 Age() {
    return LINK_IS_ADULT ? 1 : 2;
}

u8 RegionOf(const Actor* actor) {
    return static_cast<u8>(actor->params / ContactCount);
}

ContactKind KindOf(const Actor* actor) {
    return static_cast<ContactKind>(actor->params % ContactCount);
}

bool ActiveCampaign(PlayState* play) {
    return play && gSaveContext.ship.tesseractEnabled && gSaveContext.gameMode == GAMEMODE_NORMAL &&
           !IS_CUTSCENE_LAYER && GET_PLAYER(play);
}

bool StableRoom(PlayState* play) {
    return ActiveCampaign(play) && !play->pauseCtx.state && !play->roomCtx.status && !play->haltAllActors &&
           play->transitionMode == TRANS_MODE_OFF && play->transitionTrigger == TRANS_TRIGGER_OFF &&
           play->csCtx.state == CS_STATE_IDLE;
}

const Product& ProductAt(u8 region, u8 good) {
    return products[static_cast<u8>(regions[region].goods[good])];
}

auto& PartyState(u8 region) {
    return gSaveContext.ship.tesseract.regionalParties[region];
}

bool HasMatchingAcceptedJob(u8 region) {
    const auto& party = PartyState(region);
    return party.job == Accepted && party.arrivalAge == Age();
}

bool CanRetryDeclinedJob(const TesseractRegionalParty& party) {
    return party.job == Refused && party.arrivalAge == Age() && Day() >= party.dueDay;
}

auto& MarketState(u8 region) {
    return gSaveContext.ship.tesseract.regionalMarkets[region];
}

void FillMarket(u8 region, u32 day, TesseractRegionalMarket& market, bool shortage) {
    const bool helped = PartyState(region).job == Helped;
    const bool localQuest = Tesseract_HasRecruit(regions[region].localRecruit);
    market.lastRestockDay = day;
    for (u8 i = 0; i < TESS_MARKET_GOOD_COUNT; ++i) {
        market.stock[i] = static_cast<u8>(i == 0 && shortage ? 1 : 3 + helped + (i == 0 && localQuest));
        market.demand[i] = i == 0 && shortage ? 3 : 0;
    }
}

TesseractRegionalMarket CurrentMarket(u8 region) {
    auto market = MarketState(region);
    const u32 day = Day();
    if (!market.lastRestockDay || market.lastRestockDay < day) {
        const auto& party = PartyState(region);
        FillMarket(region, day, market, party.job == Failed && day < party.dueDay);
    }
    return market;
}

const char* MarketCause(u8 region, u8 good, const TesseractRegionalMarket& market) {
    if (market.demand[good] >= 3 && PartyState(region).job == Failed && Day() < PartyState(region).dueDay)
        return "Shipment lost";
    if (market.stock[good] == 0) return "Sold out";
    if (market.demand[good] >= 2) return "Local demand is high";
    if (PartyState(region).job == Helped) {
        return Day() < PartyState(region).dueDay ? "Supplies on the way" : "The party returned with supplies";
    }
    if (good == 0 && Tesseract_HasRecruit(regions[region].localRecruit)) return "Local quest improved supply";
    return "Regular supply";
}

TradeQuote Quote(u8 region, u8 good, const TesseractRegionalMarket& market) {
    const auto& product = ProductAt(region, good);
    const u8 stock = market.stock[good];
    const bool supported = PartyState(region).job == Helped ||
                           (!good && Tesseract_HasRecruit(regions[region].localRecruit));
    const int factor = 100 + 8 * market.demand[good] + (stock <= 1 ? 6 : 0) - (supported ? 12 : 0);
    return { Day(), static_cast<u16>((product.buy * factor + 50) / 100),
             static_cast<u16>(std::max<int>(1, product.buy / 3)), stock };
}

bool JobVisible(u8 region) {
    if (LINK_IS_CHILD && regions[region].event != TESS_EVENT_LOADING_FIGHT) return false;
    const auto& party = PartyState(region);
    return (party.job != Accepted && party.job != Refused) || party.arrivalAge == Age();
}

const char* JobStatus(u8 region) {
    const auto& party = PartyState(region);
    if (party.job == Helped) return Day() < party.dueDay ? "Returning with supplies" : "Returned safely";
    if (party.job == Failed) return Day() < party.dueDay ? "Returning short of supplies" : "Returned after a loss";
    const u8 outcome = Tesseract_DungeonEventOutcome(regions[region].event);
    if (outcome == TESS_EVENT_UNASSISTED) return "Fight ended without your help";
    if (outcome >= TESS_EVENT_WON) return "Job closed";
    if (party.job == Accepted) {
        return outcome == TESS_EVENT_ACTIVE ? "Job underway" : "On the route";
    }
    if (party.job == Refused && !CanRetryDeclinedJob(party)) return "Help declined";
    if (ResourceMgr_IsSceneMasterQuest(regions[region].branch)) return "Route unavailable in this layout";
    return "Help wanted";
}

bool Home(u8 region, PlayState* play) {
    return regions[region].scene == play->sceneNum;
}

bool AtBranch(u8 region, PlayState* play, Vec3f* position) {
    return Tesseract_BranchEventPosition(play, regions[region].event, position);
}

void SaveChange(PlayState* play) {
    Play_PerformSave(play);
}

void ResolveJob(u8 region, u8 outcome) {
    if (!HasMatchingAcceptedJob(region)) return;
    auto& party = PartyState(region);
    auto market = CurrentMarket(region);
    const bool won = outcome == TESS_EVENT_WON;
    party.job = won ? Helped : outcome == TESS_EVENT_UNASSISTED ? Refused : Failed;
    const u32 day = Day();
    party.dueDay = day + 1u;
    if (won) {
        ++market.stock[0];
        market.stock[0] = std::min<u8>(market.stock[0], 5);
        market.demand[0] = 0;
    } else if (party.job == Failed) {
        market.stock[0] = std::min<u8>(market.stock[0], 1);
        market.demand[0] = std::max<u8>(market.demand[0], 3);
    }
    MarketState(region) = market;
}

u8 FindBottle(u8 item) {
    for (u8 slot = SLOT_BOTTLE_1; slot <= SLOT_BOTTLE_4; ++slot) {
        if (gSaveContext.inventory.items[slot] == item) return slot;
    }
    return ITEM_NONE;
}

const char* Trade(PlayState* play, u8 region) {
    auto market = CurrentMarket(region);
    const auto current = Quote(region, speech.good, market);
    const bool sell = speech.selling;
    if (current.day != speech.quote.day || current.stock != speech.quote.stock ||
        current.buy != speech.quote.buy || current.sell != speech.quote.sell) return "The quote changed. Ask again.";
    if (!sell && !current.stock) return "Sold out. Come back after the next dawn.";
    if (sell && current.stock >= 5) return "We have no room for more of that.";
    const u32 rupees = Tesseract_GetRupees();
    if ((!sell && rupees < current.buy) || (sell && rupees > TESSERACT_RUPEE_CAP - current.sell))
        return sell ? "There is not enough room in your purse." : "You do not have enough rupees.";
    const auto& product = ProductAt(region, speech.good);
    if (product.capacityUpgrade == Bottle) {
        const u8 slot = FindBottle(sell ? product.item : ITEM_BOTTLE);
        if (slot == ITEM_NONE) return sell ? "You are not carrying that potion." : "Bring an empty bottle.";
        Tesseract_SetBottleContents(play, slot, sell ? static_cast<u8>(ITEM_BOTTLE) : product.item);
    } else {
        if (INV_CONTENT(product.item) != product.item) return "Bring the proper equipment for that supply.";
        const int amount = AMMO(product.item);
        const int capacity = CUR_CAPACITY(product.capacityUpgrade);
        if (sell ? amount < product.bundle : amount + product.bundle > capacity)
            return sell ? "You are not carrying a full bundle." : "Make room for a full bundle.";
        AMMO(product.item) = static_cast<s8>(sell ? amount - product.bundle : amount + product.bundle);
    }
    if (sell) {
        Tesseract_ChangeRupees(current.sell);
        ++market.stock[speech.good];
        if (market.demand[speech.good]) --market.demand[speech.good];
    } else {
        Tesseract_ChangeRupees(-static_cast<s32>(current.buy));
        --market.stock[speech.good];
        if (market.demand[speech.good] < 4) ++market.demand[speech.good];
    }
    MarketState(region) = market;
    SaveChange(play);
    return sell ? "Sale complete." : "Purchase complete.";
}

std::string Choice(const char* first, const char* second, const char* third = nullptr) {
    if (third) return CustomMessage::THREE_WAY_CHOICE() + "%g" + first + "&" + second + "&" + third + "%w";
    return CustomMessage::TWO_WAY_CHOICE() + "%g" + first + "&" + second + "%w";
}

std::string JobTextFor(const Actor* actor) {
    const u8 region = RegionOf(actor);
    const auto& record = regions[region];
    if (!JobVisible(region)) return record.greeting;
    const auto& party = PartyState(region);
    if (party.job == Helped) {
        if (Day() < party.dueDay) return "The party is on the way back with supplies. Check again at dawn.";
        if (region == 0) return std::string(record.helped) + "^The scouts also found an old campsite by the roots.";
        return record.helped;
    }
    if (party.job == Failed) {
        return Day() < party.dueDay ? record.failed : "Replacement supplies arrived at dawn. The market is open.";
    }
    const u8 outcome = Tesseract_DungeonEventOutcome(record.event);
    if (outcome == TESS_EVENT_UNASSISTED) return "The fight ended without your help. The usual stock is on the shelf.";
    if (outcome >= TESS_EVENT_WON) return std::string("The work at ") + record.destination + " has ended.";
    if (party.job == Accepted) {
        return std::string(record.request) + "&" + record.job;
    }
    if (party.job == Refused && !CanRetryDeclinedJob(party))
        return "We remember you passed on the job. Check back after our next shift.";
    if (ResourceMgr_IsSceneMasterQuest(record.branch))
        return "The path we use is closed in this layout. The market is open.";
    return std::string(record.request) + "&" + record.job + "^Will you help?&" +
           Choice("Help the party", "Decline", "Leave");
}

void SetSpeech(Actor* owner, u16 id, std::string text) {
    speech.owner = owner;
    speech.textId = id;
    speech.text = std::move(text);
    owner->textId = id;
}

void Continue(PlayState* play, Actor* owner, u16 id, std::string text) {
    SetSpeech(owner, id, std::move(text));
    Message_ContinueTextbox(play, id);
}

void ReadyTalk(Actor* actor) {
    const u8 region = RegionOf(actor);
    if (KindOf(actor) == Merchant) {
        std::string greeting = regions[region].name;
        if (!contacts[Party] && JobVisible(region)) greeting += std::string("&") + JobStatus(region);
        SetSpeech(actor, MarketText, greeting + "&" + Choice("Trade supplies", "Leave"));
    } else {
        SetSpeech(actor, JobText, JobTextFor(actor));
    }
}

void ActOnChoice(Actor* actor, PlayState* play) {
    const u8 region = RegionOf(actor);
    const u8 selected = play->msgCtx.choiceIndex;
    switch (speech.textId) {
        case MarketText:
            if (selected == 0) {
                Continue(play, actor, GoodsText, "Choose a supply.&" +
                             Choice(ProductAt(region, 0).name, ProductAt(region, 1).name, ProductAt(region, 2).name));
                return;
            }
            break;
        case GoodsText:
            if (selected < TESS_MARKET_GOOD_COUNT) {
                speech.good = selected;
                const auto& product = ProductAt(region, selected);
                const auto market = CurrentMarket(region);
                speech.quote = Quote(region, selected, market);
                std::string text = std::string(product.name) + " x" + std::to_string(product.bundle) +
                                   "  Stock " + std::to_string(speech.quote.stock) +
                                   "&" + MarketCause(region, selected, market) + "&Next delivery at dawn." +
                                   "^Buy " + std::to_string(speech.quote.buy) + "  Sell " + std::to_string(speech.quote.sell) +
                                   "&" + Choice("Buy one bundle", "Sell one bundle", "Leave");
                Continue(play, actor, TradeText, std::move(text));
                return;
            }
            break;
        case TradeText:
            if (selected < 2) {
                speech.selling = selected == 1;
                const auto& product = ProductAt(region, speech.good);
                const auto price = speech.selling ? speech.quote.sell : speech.quote.buy;
                Continue(play, actor, ConfirmText, std::string(speech.selling ? "Sell " : "Buy ") + product.name +
                             " x" + std::to_string(product.bundle) + "&Total " + std::to_string(price) + " rupees.&" +
                             Choice("Confirm", "Cancel"));
                return;
            }
            break;
        case ConfirmText:
            if (selected == 0) {
                Continue(play, actor, ResultText, Trade(play, region));
                return;
            }
            break;
        case JobText: {
            auto& party = PartyState(region);
            if (selected < 2 && !ResourceMgr_IsSceneMasterQuest(regions[region].branch) &&
                JobVisible(region) &&
                Tesseract_DungeonEventOutcome(regions[region].event) < TESS_EVENT_WON &&
                (party.job == Offered || CanRetryDeclinedJob(party))) {
                party.job = selected == 0 ? Accepted : Refused;
                party.arrivalAge = Age();
                party.dueDay = Day() + 1u;
                SaveChange(play);
                Continue(play, actor, ResultText, selected == 0
                    ? std::string("Thank you!&") + regions[region].job
                    : "We will continue without you.");
                return;
            }
            break;
        }
    }
    Message_CloseTextbox(play);
}

bool ClearLine(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

void ContactInit(Actor* actor, PlayState* play) {
    auto& contact = *reinterpret_cast<Contact*>(actor);
    const u8 region = RegionOf(actor);
    const auto& pose = poses[region];
    auto* animation = reinterpret_cast<AnimationHeader*>(const_cast<char*>(pose.idle));
    if (pose.flex) {
        SkelAnime_InitFlex(play, &contact.skeleton,
                           reinterpret_cast<FlexSkeletonHeader*>(const_cast<char*>(pose.skeleton)), animation,
                           nullptr, nullptr, 0);
    } else {
        SkelAnime_Init(play, &contact.skeleton, reinterpret_cast<SkeletonHeader*>(const_cast<char*>(pose.skeleton)),
                       animation, nullptr, nullptr, 0);
    }
    contact.animated = true;
    contact.restocked = false;
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 16.0f);
    Actor_SetScale(actor, pose.scale);
    Actor_SetFocus(actor, pose.focus);
    actor->targetMode = 3;
    NameTag_RegisterForActorWithOptions(actor, KindOf(actor) == Merchant ? regions[region].name : regions[region].contact,
                                       { ContactTag, 10, { 225, 226, 168, 255 }, false, true });
}

void ContactDestroy(Actor* actor, PlayState* play) {
    auto& contact = *reinterpret_cast<Contact*>(actor);
    if (contact.animated) {
        ResourceMgr_UnregisterSkeleton(&contact.skeleton);
        SkelAnime_Free(&contact.skeleton, play);
    }
    NameTag_RemoveAllForActor(actor);
    if (speech.owner == actor) speech = {};
    auto& current = contacts[KindOf(actor)];
    if (current == actor) current = nullptr;
}

void DrawCarterHair(PlayState* play, s32 limb, Gfx** list, Vec3s*, void* ref) {
    // Like EnDaiku, finish the open head mesh while its matrix is still active.
    if (limb != 15 || !*list) return;
    const auto* hair = KindOf(static_cast<Actor*>(ref)) == Merchant ? object_daiku_DL_005BD0 : object_daiku_DL_005990;
    gSPDisplayList(play->state.gfxCtx->polyOpa.p++, (Gfx*)hair);
}

void ContactDraw(Actor* actor, PlayState* play) {
    auto& contact = *reinterpret_cast<Contact*>(actor);
    const auto& pose = poses[RegionOf(actor)];
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    auto*& opa = play->state.gfxCtx->polyOpa.p;
    if (pose.eyes[0]) {
        // Stagger the shopkeeper and the local party contact without consuming gameplay RNG.
        constexpr u8 blink[] = { 1, 2, 1 };
        const u32 phase = (play->gameplayFrames + 29 * actor->params) % 89;
        const char* eye = pose.eyes[phase < ARRAY_COUNT(blink) ? blink[phase] : 0];
        gSPSegment(opa++, 0x08, reinterpret_cast<uintptr_t>(eye));
        gSPSegment(opa++, 0x09, reinterpret_cast<uintptr_t>(pose.mouth ? pose.mouth : eye));
    }
    if (pose.flex) {
        const bool carter = pose.skeleton == object_daiku_Skel_007958 && contact.skeleton.limbCount == 17;
        SkelAnime_DrawFlexOpa(play, contact.skeleton.skeleton, contact.skeleton.jointTable,
                             contact.skeleton.dListCount, nullptr, carter ? DrawCarterHair : nullptr, actor);
    } else {
        SkelAnime_DrawSkeletonOpa(play, &contact.skeleton, nullptr, nullptr, actor);
    }
}

void ContactUpdate(Actor* actor, PlayState* play) {
    if (!StableRoom(play) || actor->room != play->roomCtx.curRoom.num) return;
    auto& contact = *reinterpret_cast<Contact*>(actor);
    auto* player = GET_PLAYER(play);
    SkelAnime_Update(&contact.skeleton);
    if (player->talkActor == actor) {
        Actor_ProcessTalkRequest(actor, play);
        if (speech.owner != actor || speech.textId != play->msgCtx.textId) return;
        const u16 pressed = play->state.input[0].press.button;
        if (pressed & BTN_B) {
            Message_CloseTextbox(play);
        } else if ((pressed & BTN_A) && Message_GetState(&play->msgCtx) == TEXT_STATE_CHOICE &&
                   Message_ShouldAdvance(play)) {
            ActOnChoice(actor, play);
        }
        return;
    }
    if (!Tesseract_CanInteractRecruitQuest(play) || Tesseract_FindEventTarget(play, &player->actor) ||
        player->talkActor || actor->xzDistToPlayer > 85.0f ||
        !ClearLine(play, player->actor.focus.pos, actor->focus.pos)) return;
    const u8 region = RegionOf(actor);
    const auto& party = PartyState(region);
    if (KindOf(actor) == Party && (party.job == Helped || party.job == Failed)) {
        Tesseract_StoryRegionalOutcome(play, actor, TESS_STORY_PARTY_RETURNED);
    } else if (KindOf(actor) == Merchant) {
        auto& market = MarketState(region);
        const u32 previousDay = market.lastRestockDay;
        market = CurrentMarket(region);
        // The day's delivery belongs to the market. Its conversation belongs to this visit.
        if (previousDay && previousDay < market.lastRestockDay) contact.restocked = true;
        const bool soldOut = std::any_of(std::begin(market.stock), std::end(market.stock),
                                         [](u8 stock) { return stock == 0; });
        if (soldOut || (party.job == Failed && Day() < party.dueDay)) {
            contact.restocked = false;
            Tesseract_StoryRegionalOutcome(play, actor, TESS_STORY_MARKET_SHORTAGE);
        } else if (contact.restocked) {
            Tesseract_StoryRegionalOutcome(play, actor, TESS_STORY_MARKET_RESTOCKED);
        }
    }
    Math_SmoothStepToS(&actor->shape.rot.y, actor->yawTowardsPlayer, 4, 0x400, 0);
    if (Actor_OfferTalk(actor, play, 76.0f)) ReadyTalk(actor);
}

bool DryFloor(PlayState* play, Vec3f& point) {
    const f32 reference = point.y;
    point.y += 65.0f;
    CollisionPoly* floor;
    s32 bg;
    const auto y = BgCheck_EntityRaycastFloor3(&play->colCtx, &floor, &bg, &point);
    if (!floor || bg != BGCHECK_SCENE || floor->normal.y < 0x6000 || std::fabs(reference - y) > 55.0f) return false;
    const u32 floorType = SurfaceType_GetFloorType(&play->colCtx, floor, bg);
    if (floorType == FLOOR_TYPE_2 || floorType == FLOOR_TYPE_3 || floorType == FLOOR_TYPE_9 ||
        SurfaceType_GetSceneExitIndex(&play->colCtx, floor, bg)) return false;
    f32 water = y;
    WaterBox* box;
    if (WaterBox_GetSurface1(play, &play->colCtx, point.x, point.z, &water, &box) && water > y + 3.0f) return false;
    point.y = y;
    return true;
}

Vec3f Offset(Vec3f point, s16 yaw, f32 distance) {
    point.x += Math_SinS(yaw) * distance;
    point.z += Math_CosS(yaw) * distance;
    return point;
}

bool OpenSpot(PlayState* play, const Vec3f& anchor, Vec3f& spot) {
    if (!DryFloor(play, spot)) return false;
    Vec3f from = anchor, to = spot;
    from.y += 35.0f;
    to.y += 35.0f;
    if (!ClearLine(play, from, to)) return false;
    for (s16 side : { 0, 0x4000, -0x4000, -0x8000 }) {
        auto edge = Offset(spot, side, 19.0f);
        if (!DryFloor(play, edge) || std::fabs(edge.y - spot.y) > 12.0f) return false;
        edge.y += 35.0f;
        if (!ClearLine(play, to, edge)) return false;
    }
    for (const Actor* npc = play->actorCtx.actorLists[ACTORCAT_NPC].head; npc; npc = npc->next) {
        const auto& pos = npc->world.pos;
        if (npc->update && std::fabs(pos.y - spot.y) < 28.0f &&
            std::hypot(pos.x - spot.x, pos.z - spot.z) < 65.0f) return false;
    }
    return true;
}

void Spawn(PlayState* play, u8 region, ContactKind kind, const Vec3f& anchor, s16 yaw) {
    if (contacts[kind]) return;
    const auto& player = GET_PLAYER(play)->actor.world.pos;
    if (std::fabs(anchor.y - player.y) > 110.0f || std::hypot(anchor.x - player.x, anchor.z - player.z) > 350.0f)
        return;
    if (contactId < 0) {
        ActorDBInit entry = { "Tesseract_RegionalContact", "Regional adventurer or merchant", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_FRIENDLY | ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_UPDATE_CULLING_DISABLED,
                              OBJECT_GAMEPLAY_KEEP, sizeof(Contact), ContactInit, ContactDestroy, ContactUpdate,
                              ContactDraw, nullptr };
        contactId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    const s16 params = region * ContactCount + kind;
    if (kind != BranchContact) {
        // A home stall stays put across entrances. A blocked spot waits until
        // it is clear instead of moving to a different side of the player.
        Vec3f point = anchor;
        if (OpenSpot(play, Offset(anchor, yaw, 48.0f), point)) {
            contacts[kind] = Actor_Spawn(&play->actorCtx, play, contactId, point.x, point.y, point.z, 0, yaw, 0, params);
        }
        return;
    }
    const s16 lead = -0x3000;
    for (f32 distance : { 110.0f, 170.0f, 76.0f }) {
        for (s16 offset : { lead, static_cast<s16>(lead + lead / 2), static_cast<s16>(lead / 2),
                            static_cast<s16>(lead * 2) }) {
            Vec3f point = Offset(anchor, static_cast<s16>(yaw + offset), distance);
            if (!OpenSpot(play, anchor, point)) continue;
            contacts[kind] = Actor_Spawn(&play->actorCtx, play, contactId, point.x, point.y, point.z, 0,
                                        static_cast<s16>(yaw + offset + 0x8000), 0, params);
            return;
        }
    }
}

void Remove(ContactKind kind, PlayState* play) {
    auto*& actor = contacts[kind];
    if (actor && (actor->room != play->roomCtx.curRoom.num || GET_PLAYER(play)->talkActor != actor)) {
        if (actor->update) Actor_Kill(actor);
        actor = nullptr;
    }
}

void Tick() {
    auto* play = gPlayState;
    if (!StableRoom(play)) return;
    bool home = false, partyHere = false, branch = false;
    for (u8 region = 0; region < ARRAY_COUNT(regions); ++region) {
        const auto& party = PartyState(region);
        const auto& route = regions[region];
        Vec3f point{};
        // Events with a friendly actor already represent the party at the job site.
        if (!branch && !route.branchMember.name && HasMatchingAcceptedJob(region) &&
            Tesseract_DungeonEventOutcome(route.event) == TESS_EVENT_AVAILABLE &&
            AtBranch(region, play, &point)) {
            branch = true;
            Spawn(play, region, BranchContact, point, Math_Vec3f_Yaw(&point, &GET_PLAYER(play)->actor.world.pos));
        }
        const auto& site = route.site;
        if (home || !Home(region, play) || site.room != play->roomCtx.curRoom.num) continue;
        home = true;
        Spawn(play, region, Merchant, site.merchant, site.yaw);
        partyHere = (party.job != Accepted || Tesseract_DungeonEventOutcome(regions[region].event) >= TESS_EVENT_WON) &&
                    ((!party.arrivalAge || party.arrivalAge == Age()) && (party.job == Offered || Day() >= party.dueDay));
        if (partyHere) Spawn(play, region, Party, site.party, site.yaw);
    }
    if (!home) Remove(Merchant, play);
    if (!partyHere) Remove(Party, play);
    if (!branch) Remove(BranchContact, play);
}

void OpenText(u16* id, bool* loadDefault) {
    if (*id < MarketText || *id > ResultText || *id != speech.textId || !speech.owner || !gPlayState ||
        GET_PLAYER(gPlayState)->talkActor != speech.owner) return;
    CustomMessage message(speech.text);
    message.AutoFormat();
    message.LoadIntoFont();
    *loadDefault = false;
}

void Reset() {
    std::fill_n(contacts, ContactCount, nullptr);
    speech = {};
    NameTag_RemoveAllByTag(ContactTag);
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnOpenText>(OpenText);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>(Reset);
    gi->RegisterGameHook<GameInteractor::OnLoadFile>([](int32_t) { Reset(); });
}
static RegisterShipInitFunc initRegionalAdventurers(Register);
} // namespace

bool Tesseract_JobAllowsEvent(u8 placement) {
    // Each placement has one outcome across both ages. Reserve it for the party that accepted the job.
    for (u8 region = 0; region < ARRAY_COUNT(regions); ++region) {
        if (regions[region].event == placement) {
            return PartyState(region).job != Accepted || HasMatchingAcceptedJob(region);
        }
    }
    return true;
}

const TesseractEventPartyMember* Tesseract_GetAssignedEventPartyMember(u8 placement) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.gameMode != GAMEMODE_NORMAL) return nullptr;
    for (u8 region = 0; region < ARRAY_COUNT(regions); ++region) {
        const auto& route = regions[region];
        if (route.event == placement && route.branchMember.name && HasMatchingAcceptedJob(region)) {
            return &route.branchMember;
        }
    }
    return nullptr;
}

void Tesseract_OnDungeonEventResolved(u8 placement, u8 outcome) {
    for (u8 region = 0; region < ARRAY_COUNT(regions); ++region) {
        if (regions[region].event == placement) {
            ResolveJob(region, outcome);
            return;
        }
    }
}

std::size_t Tesseract_RegionCount() {
    return ARRAY_COUNT(regions);
}

bool Tesseract_GetRegionSummary(u8 region, u8 good, TesseractRegionSummary* out) {
    if (!out || !gSaveContext.ship.tesseractEnabled || region >= ARRAY_COUNT(regions) ||
        good >= TESS_MARKET_GOOD_COUNT) return false;
    const auto& data = regions[region];
    const auto market = CurrentMarket(region);
    const auto quote = Quote(region, good, market);
    const auto& product = ProductAt(region, good);
    const bool showJob = JobVisible(region);
    *out = { data.name, data.site.landmark, data.party, product.name, showJob ? data.destination : nullptr,
             showJob ? data.job : data.greeting, showJob ? JobStatus(region) : nullptr,
             MarketCause(region, good, market), quote.buy, quote.sell, quote.stock, product.bundle };
    return true;
}
