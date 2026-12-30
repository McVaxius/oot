#include "Story.h"
#include "Campaign.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/ShipInit.hpp"
#include <cmath>
#include <initializer_list>

extern "C" {
#include "global.h"
#include "src/overlays/actors/ovl_En_Poh/z_en_poh.h"
extern PlayState* gPlayState;
}

bool OTRfunc_800982FC(ObjectContext* objectCtx, s32 bankIndex, s16 objectId);

namespace {
enum class Task { Talk, Lantern, Cucco, Fight, Fish, Song, Sample };

struct Stop {
    s16 scene;
    s16 contact;
    const char* text;
    Task task = Task::Talk;
    s16 hostile = -1;
    Vec3f position{};
    s16 prop = -1;
};

// These marked floors are on the entrance side of the stock race's automatic Talk range.
constexpr Vec3f KeeperMark{ -60, -470, -1760 };
constexpr Stop Dampe[] = {
    { SCENE_GRAVEYARD, -1, "Return to the old race tunnel. Look for three lights near its entrance." },
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, -1, "Stand still in the light to uncover what is hiding here.",
      Task::Lantern, ACTOR_EN_POH, { -220, -470, -1710 }, GID_POE },
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, -1, "Follow the second light across the entrance platform and hold still.",
      Task::Lantern, ACTOR_EN_POH, { 100, -470, -1680 }, GID_POE },
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, -1, "Hold still beneath the last light to reveal the keeper.",
      Task::Lantern, ACTOR_EN_POH, KeeperMark, GID_POE },
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, -1, "The Grave Lantern cannot be recovered while its keeper still fights.",
      Task::Fight, ACTOR_EN_POH, KeeperMark },
    { SCENE_GRAVEYARD, -1, "The lantern is back. There are other dark paths we can light together." },
};
constexpr Stop CuccoLady[] = {
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_NIW_LADY, "Bring two strays back to the pen. Listen for the first by the path." },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_NIW_LADY, "Set the first stray down inside the pen.",
      Task::Cucco, -1, { 330, 80, 1610 } },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_NIW_LADY, "The other stray is nearby. Bring it back to the same pen.",
      Task::Cucco, -1, { 330, 80, 1610 } },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_NIW_LADY, "Drive the bat away from the pen.", Task::Fight, ACTOR_EN_FIREFLY },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_NIW_LADY, "The pen is safe. I'll bring a better remedy for the road." },
};
constexpr Stop Granny[] = {
    { SCENE_POTION_SHOP_GRANNY, ACTOR_EN_DS, "Find three herbs for a separate recipe. Start in the village." },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_DAIKU_KAKARIKO, "You gathered sweetgrass. Look in the graveyard for duskleaf.",
      Task::Talk, -1, {}, GID_GRASS },
    { SCENE_GRAVEYARD, -1, "You gathered duskleaf. The last sprig grows beside Lake Hylia.",
      Task::Talk, -1, {}, GID_GRASS },
    { SCENE_LAKE_HYLIA, -1, "You gathered watermint. Take this bundle to the potion shop.",
      Task::Talk, -1, {}, GID_GRASS },
    { SCENE_POTION_SHOP_GRANNY, ACTOR_EN_DS, "These are the right herbs. I'll brew remedies for your party." },
};
constexpr Stop Scientist[] = {
    { SCENE_LAKESIDE_LABORATORY, ACTOR_EN_MK, "Bring a bottled fish to the sample marker outside. You can keep the fish." },
    { SCENE_LAKE_HYLIA, -1, "Bring this bottled fish to the laboratory to test the mixture.", Task::Sample },
    { SCENE_LAKESIDE_LABORATORY, ACTOR_EN_MK, "Mix the sample. The mixture brightens in still air; the test worked.",
      Task::Talk, -1, {}, GID_ODD_POTION },
    { SCENE_LAKESIDE_LABORATORY, ACTOR_EN_MK, "The test is recorded. I'll test new mixtures in the field with you." },
};
constexpr Stop Fisher[] = {
    { SCENE_FISHING_POND, ACTOR_FISHING, "You already set a record. Reel in another fish of any size for my survey." },
    { SCENE_FISHING_POND, ACTOR_FISHING, "Use the regular fishing rod. We only need to see the fish you reel in.", Task::Fish },
    { SCENE_FISHING_POND, ACTOR_FISHING, "A useful catch. I'll head out with you and try my bait on rougher water." },
};
constexpr Stop Guru[] = {
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, ACTOR_EN_FU, "Play the Song of Storms here again so I can check the tune." },
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, ACTOR_EN_FU, "Play the whole Song of Storms on your ocarina.", Task::Song },
    { SCENE_WINDMILL_AND_DAMPES_GRAVE, ACTOR_EN_FU, "That's the tune I remembered. I'll keep time for your party." },
};
constexpr Stop Foreman[] = {
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_DAIKU_KAKARIKO, "The village repair needs a timber bundle from the field." },
    { SCENE_HYRULE_FIELD, -1, "You picked up the repair timber. Bring it to the village and protect the work.",
      Task::Talk, -1, {}, GID_STICK },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_DAIKU_KAKARIKO, "Drive the bat away from the repair site.", Task::Fight, ACTOR_EN_FIREFLY },
    { SCENE_KAKARIKO_VILLAGE, ACTOR_EN_DAIKU_KAKARIKO, "The repair is finished. I can take a turn guarding your crew." },
};
constexpr Stop Carpenter[] = {
    { SCENE_CARPENTERS_TENT, ACTOR_EN_DAIKU, "The bridge road needs an escort before the others can use it." },
    { SCENE_GERUDO_VALLEY, -1, "You've reached the return road. Clear the threat at the approach." },
    { SCENE_GERUDO_VALLEY, -1, "Defend the return route from the bat.", Task::Fight, ACTOR_EN_FIREFLY },
    { SCENE_CARPENTERS_TENT, ACTOR_EN_DAIKU, "The route is safe. I know a few ways to keep a narrow passage clear." },
};
constexpr Stop Collector[] = {
    { SCENE_MARKET_GUARD_HOUSE, ACTOR_EN_GB, "One lantern went dark on the field road. Look for its flame." },
    { SCENE_HYRULE_FIELD, -1, "The lost lantern burns with a cold flame. Its owner is coming.",
      Task::Talk, -1, {}, GID_BIG_POE },
    { SCENE_HYRULE_FIELD, -1, "Defeat the lantern's Poe to collect it safely.", Task::Fight, ACTOR_EN_POH },
    { SCENE_MARKET_GUARD_HOUSE, ACTOR_EN_GB, "A dangerous spirit, safely accounted for. I'll help find the next." },
};
constexpr Stop MaskSalesman[] = {
    { SCENE_HAPPY_MASK_SHOP, ACTOR_EN_OSSAN, "One mask disappeared after the trades. Start in the market by day." },
    { SCENE_MARKET_DAY, -1, "A dropped strap leads into the back alley." },
    { SCENE_BACK_ALLEY_DAY, -1, "You found the extra mask tucked behind the stalls. Return it to the shop.",
      Task::Talk, -1, {}, GID_MASK_BUNNY },
    { SCENE_HAPPY_MASK_SHOP, ACTOR_EN_OSSAN, "You found my other mask. I can teach your party a distraction of its own." },
};
constexpr Stop Richard[] = {
    { SCENE_MARKET_NIGHT, -1, "A lost dog has caught another scent. Follow the trail into the back alley." },
    { SCENE_BACK_ALLEY_NIGHT, -1, "The scent leads past a bat. Make the way home safe for the dog." },
    { SCENE_BACK_ALLEY_NIGHT, -1, "Clear the alley so the dog can get home.", Task::Fight, ACTOR_EN_FIREFLY },
    { SCENE_DOG_LADY_HOUSE, ACTOR_EN_HY, "My dog wants to go with you. He knows where danger likes to hide." },
};

struct Route {
    const Stop* stops;
    u8 count;
    const char* clue;
    const char* revisit;
};

constexpr Route Routes[] = {
    { Dampe, ARRAY_COUNT(Dampe), "A light below the graveyard has returned since the race.",
      "The lantern is at rest. The old race still waits for anyone quick enough." },
    { CuccoLady, ARRAY_COUNT(CuccoLady), "The bird keeper needs help with another stray.",
      "The stray is home. The other cuccos are settling down." },
    { Granny, ARRAY_COUNT(Granny), "A new recipe calls for herbs that grow beyond the shop.",
      "That herb blend keeps well as long as you keep it dry." },
    { Scientist, ARRAY_COUNT(Scientist), "The laboratory has a test to run after the delivery.",
      "The lake sample proved the mixture. Now we can test it on the road." },
    { Fisher, ARRAY_COUNT(Fisher), "A second catch could help with a survey of the pond.",
      "I recorded your catch. The pond is still open if you want another round." },
    { Guru, ARRAY_COUNT(Guru), "An old tune still needs settling in the windmill.",
      "I can still hear that tune above the wheel." },
    { Foreman, ARRAY_COUNT(Foreman), "The village repair crew needs one last bundle of timber.",
      "The repair is holding. We can leave the crew to their next job." },
    { Carpenter, ARRAY_COUNT(Carpenter), "A worker is waiting to clear the road over the valley.",
      "The bridge road is safe again. Thanks for seeing it through." },
    { Collector, ARRAY_COUNT(Collector), "A lantern has gone dark on the field road.",
      "The cold lantern belongs on its shelf now." },
    { MaskSalesman, ARRAY_COUNT(MaskSalesman), "The shop has marked one more mask missing.",
      "That mask is back on the shelf. I'll keep a closer eye on it." },
    { Richard, ARRAY_COUNT(Richard), "An old trail has turned up again in the market at night.",
      "Richard always remembers a friend who brings him home." },
};
static_assert(ARRAY_COUNT(Routes) == TESS_RECRUIT_RICHARD - TESS_RECRUIT_DAMPE + 1);

void DrawQuestProp(Actor* actor, PlayState* play) {
    if (actor->params < TESS_RECRUIT_DAMPE || actor->params > TESS_RECRUIT_RICHARD) return;
    const auto& route = Routes[actor->params - TESS_RECRUIT_DAMPE];
    const u8 step = Tesseract_RecruitQuestStep(static_cast<u8>(actor->params));
    if (!step || step > route.count) return;
    const s16 prop = route.stops[step - 1].prop;
    if (prop < 0) return;
    Matrix_Push();
    Matrix_Translate(0.0f, 2100.0f, 0.0f, MTXMODE_APPLY);
    Matrix_RotateY(play->gameplayFrames * 0.042f, MTXMODE_APPLY);
    Matrix_Scale(65.0f, 65.0f, 65.0f, MTXMODE_APPLY);
    GetItem_Draw(play, prop);
    Matrix_Pop();
}

bool Eligible(u8 recruit, u8 step) {
    const auto trade = INV_CONTENT(ITEM_TRADE_ADULT);
    switch (recruit) {
        case TESS_RECRUIT_DAMPE:
            return LINK_IS_ADULT && HIGH_SCORE(HS_DAMPE_RACE) > 0;
        case TESS_RECRUIT_CUCCO_LADY:
            return LINK_IS_CHILD && Flags_GetItemGetInf(ITEMGETINF_0C);
        case TESS_RECRUIT_GRANNY:
            return LINK_IS_ADULT && (Flags_GetItemGetInf(ITEMGETINF_30) ||
                   (trade >= ITEM_ODD_POTION && trade <= ITEM_CLAIM_CHECK));
        case TESS_RECRUIT_LAKESIDE_SCIENTIST:
            // Only this cycle's quest record proves delivery after the Eyedrops revert.
            // An inherited recruit also reports COMPLETE, but has no local quest record.
            return LINK_IS_ADULT && ((step >= TESS_RECRUIT_QUEST_DISCOVERED &&
                                      gSaveContext.ship.tesseract.recruitSteps[recruit] == step) ||
                                     (trade >= ITEM_EYEDROPS && trade <= ITEM_CLAIM_CHECK) || gSaveContext.bgsFlag ||
                                     Flags_GetRandomizerInf(RAND_INF_ADULT_TRADES_LH_TRADE_FROG));
        case TESS_RECRUIT_FISHING_POND_OWNER:
            return (HIGH_SCORE(HS_FISHING) & (HS_FISH_PRIZE_CHILD | HS_FISH_PRIZE_ADULT)) ||
                   Flags_GetRandomizerInf(RAND_INF_CHILD_FISHING) || Flags_GetRandomizerInf(RAND_INF_ADULT_FISHING);
        case TESS_RECRUIT_GURU_GURU:
            return CHECK_QUEST_ITEM(QUEST_SONG_STORMS);
        case TESS_RECRUIT_CARPENTER_BOSS:
            return LINK_IS_ADULT;
        case TESS_RECRUIT_RESCUED_CARPENTER:
            return LINK_IS_ADULT && GET_EVENTCHKINF_CARPENTERS_FREE_ALL();
        case TESS_RECRUIT_POE_COLLECTOR:
            return LINK_IS_ADULT && (HIGH_SCORE(HS_POE_POINTS) >= 100 || Flags_GetRandomizerInf(RAND_INF_10_BIG_POES));
        case TESS_RECRUIT_HAPPY_MASK_SALESMAN:
            return LINK_IS_CHILD && (Flags_GetEventChkInf(EVENTCHKINF_PAID_BACK_BUNNY_HOOD_FEE) ||
                                     Flags_GetRandomizerInf(RAND_INF_CHILD_TRADES_MASK_TRUTH));
        case TESS_RECRUIT_RICHARD:
            return LINK_IS_CHILD && Flags_GetInfTable(INFTABLE_191);
        default:
            return false;
    }
}

Actor* encounter;
u8 encounterRecruit;
u8 encounterStep;
s8 encounterRoom;
s16 encounterScene;
bool encounterDefeated;
u8 lanternStep;
u8 lanternHold;
u8 lanternVisible;
Actor* stray;
bool carriedStray;
u8 pendingNativeAction;
constexpr char EncounterTag[] = "TesseractVillageQuestFoe";
constexpr char StrayTag[] = "TesseractVillageCucco";

bool GroundAt(PlayState* play, Vec3f& position) {
    const float originalY = position.y;
    position.y += 54.0f;
    CollisionPoly* poly = nullptr;
    s32 bg = 0;
    const float floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &position);
    if (!poly || bg != BGCHECK_SCENE || floor < originalY - 40.0f || floor > originalY + 27.0f ||
        poly->normal.y < 0x5500) return false;
    position.y = floor;
    return true;
}

bool ClearApproach(PlayState* play, Vec3f from, Vec3f to) {
    from.y += 27.0f;
    to.y += 27.0f;
    Vec3f hit{};
    CollisionPoly* wall = nullptr;
    s32 bg = 0;
    return !BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &wall, true, false, false, false, &bg);
}

bool Place(PlayState* play, const Stop& stop, Vec3f& point) {
    if (stop.task != Task::Cucco && (stop.position.x || stop.position.y || stop.position.z)) {
        point = stop.position;
        return GroundAt(play, point);
    }
    // Keep notices on the public side of the counters. The pond owner also
    // moves to the dock at spawn, leaving his home position under water.
    switch (stop.scene) {
        case SCENE_FISHING_POND:
            point = { -96, 0, 1228 };
            return GroundAt(play, point);
        case SCENE_POTION_SHOP_GRANNY:
            point = { -104, 0, 200 };
            return GroundAt(play, point);
        case SCENE_HAPPY_MASK_SHOP:
            point = { -76, 0, 69 };
            return GroundAt(play, point);
        case SCENE_MARKET_GUARD_HOUSE:
            point = { -53, 0, 12 };
            return GroundAt(play, point);
    }
    Actor* contact = nullptr;
    for (int category = 0; category < ACTORCAT_MAX && !contact; ++category) {
        for (Actor* actor = play->actorCtx.actorLists[category].head; actor; actor = actor->next) {
            if (actor->id == stop.contact && actor->update && actor->draw &&
                (actor->room < 0 || actor->room == play->roomCtx.curRoom.num)) {
                contact = actor;
                break;
            }
        }
    }
    if (!contact && stop.contact == ACTOR_EN_FU) return false;
    const auto* entrance = play->linkActorEntry;
    if (!contact && !entrance) return false;
    Vec3f origin = contact ? contact->home.pos : Vec3f{ float(entrance->pos.x), float(entrance->pos.y),
                                                       float(entrance->pos.z) };
    if (stop.task == Task::Cucco && contact) {
        point = { stop.position.x, origin.y, stop.position.z };
        if (GroundAt(play, point) && ClearApproach(play, origin, point)) return true;
    }
    const s16 yaw = contact ? contact->home.rot.y : entrance->rot.y;
    for (const s16 turn : { 0, 0x4000, -0x4000, -0x8000 }) {
        point = origin;
        point.x += Math_SinS(yaw + turn) * 115.0f;
        point.z += Math_CosS(yaw + turn) * 115.0f;
        if (GroundAt(play, point) && ClearApproach(play, origin, point)) return true;
    }
    return false;
}

bool Near(PlayState* play, const Vec3f& point, float radius) {
    const auto& pos = GET_PLAYER(play)->actor.world.pos;
    const float dx = pos.x - point.x;
    const float dz = pos.z - point.z;
    return dx * dx + dz * dz < radius * radius && std::abs(pos.y - point.y) < 65.0f;
}

bool QuestPoeObjectReady(PlayState* play) {
    if (play->roomCtx.status || play->roomCtx.prevRoom.num >= 0) return false;
    auto& objects = play->objectCtx;
    const s32 slot = Object_GetIndex(&objects, OBJECT_POH);
    if (slot >= 0) return Object_IsLoaded(&objects, slot);

    // En_Poh checks for its own object bank even when Shipwright can spawn the actor through gameplay_keep.
    if (objects.num >= OBJECT_EXCHANGE_BANK_MAX - 1) return false;
    OTRfunc_800982FC(&objects, objects.num, OBJECT_POH);
    ++objects.num;
    return false; // Object_UpdateBank marks the room slot loaded on a later update.
}

void Fight(PlayState* play, const Stop& stop, u8 recruit, u8 step, const Vec3f& marker, bool distant = false) {
    if (encounter || !Near(play, marker, 110.0f)) return;
    Vec3f position{};
    const s16 yaw = GET_PLAYER(play)->actor.shape.rot.y;
    bool hasFloor = false;
    for (const s16 turn : { 0, 0x4000, -0x4000, -0x8000 }) {
        position = marker;
        const float distance = distant ? 145.0f : 72.0f;
        position.x += Math_SinS(yaw + turn) * distance;
        position.z += Math_CosS(yaw + turn) * distance;
        if (!Near(play, position, 45.0f) && GroundAt(play, position) &&
            ClearApproach(play, GET_PLAYER(play)->actor.world.pos, position)) {
            hasFloor = true;
            break;
        }
    }
    if (!hasFloor || (stop.hostile == ACTOR_EN_POH && !QuestPoeObjectReady(play))) return;
    if (stop.hostile == ACTOR_EN_FIREFLY) position.y += 42.0f;
    // The ordinary Poe and ordinary flying Keese do not write story switches.
    const s16 params = stop.hostile == ACTOR_EN_FIREFLY ? 2 : 0;
    Actor* enemy = Actor_Spawn(&play->actorCtx, play, stop.hostile, position.x, position.y, position.z, 0, yaw, 0, params);
    if (!enemy || !enemy->update) return;
    // Actor_RemoveFromCategory sets the stock room-clear flag for a room-owned last enemy.
    enemy->room = -1;
    encounter = enemy;
    encounterRecruit = recruit;
    encounterStep = step;
    encounterRoom = play->roomCtx.curRoom.num;
    encounterScene = play->sceneNum;
    encounterDefeated = false;
    if (stop.task != Task::Lantern) {
        const char* name = recruit == TESS_RECRUIT_DAMPE ? "Keeper of the Grave Lantern" :
                           recruit == TESS_RECRUIT_POE_COLLECTOR ? "The Cold Lantern" : "Roosting Keese";
        NameTag_RegisterForActorWithOptions(enemy, name, { EncounterTag, 30, { 255, 219, 148, 255 }, false });
    }
}

void Forget(void* actor) {
    if (actor == encounter) {
        encounter = nullptr;
        if (encounterRecruit == TESS_RECRUIT_DAMPE && encounterStep < 5) lanternHold = lanternVisible = 0;
        NameTag_RemoveAllByTag(EncounterTag);
    }
    if (actor == stray) {
        stray = nullptr;
        carriedStray = false;
        NameTag_RemoveAllByTag(StrayTag);
    }
}

bool ReturnStray(PlayState* play, u8 step, const Vec3f& pen) {
    if (!stray) {
        // Away from the seven native quest birds, whose locations carry the original pen flags.
        for (const float distance : { 320.0f, 258.0f }) {
            Vec3f point = pen;
            point.z -= distance;
            point.x += step == 2 ? -65.0f : 65.0f;
            if (!GroundAt(play, point)) continue;
            stray = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_NIW, point.x, point.y, point.z, 0, 0, 0, 0);
            if (stray && stray->update) break;
            stray = nullptr;
        }
        if (!stray) return false;
        // The original pen counts only props. This optional bird must not set one of its seven flags.
        Actor_ChangeCategory(play, &play->actorCtx, stray, ACTORCAT_NPC);
        NameTag_RegisterForActorWithOptions(stray, "Stray cucco", { StrayTag, 20, { 255, 225, 155, 255 }, false });
    }
    if (GET_PLAYER(play)->heldActor == stray) {
        carriedStray = true;
        return false;
    }
    const auto& pos = stray->world.pos;
    if (!carriedStray || stray->parent || !(stray->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        std::abs(pos.x - 330.0f) >= 90.0f || std::abs(pos.z - 1610.0f) >= 190.0f) return false;
    Actor_Kill(stray);
    return Tesseract_AdvanceRecruitQuest(play, TESS_RECRUIT_CUCCO_LADY, step);
}

void WatchLantern(PlayState* play, const Stop& stop, u8 step, const Vec3f& marker) {
    constexpr u8 recruit = TESS_RECRUIT_DAMPE;
    if (lanternStep != step) {
        lanternStep = step;
        lanternHold = lanternVisible = 0;
    }
    const bool held = Near(play, marker, 46.0f) && std::abs(GET_PLAYER(play)->actor.speedXZ) <= 1.5f;
    if (!held && !encounter) {
        lanternHold = 0;
        return;
    }
    if (lanternHold < 24) {
        ++lanternHold;
        if (lanternHold % 6 == 0) {
            Vec3f spark = marker;
            spark.y += 25.0f;
            Vec3f velocity{ 0.0f, 0.8f, 0.0f };
            Vec3f acceleration{};
            EffectSsKiraKira_SpawnSmallYellow(play, &spark, &velocity, &acceleration);
        }
        return;
    }
    if (!encounter) Fight(play, stop, recruit, step, marker, true);
    if (!encounter || encounterRecruit != recruit || encounterStep != step || !encounter->draw) return;
    const auto& ghost = *reinterpret_cast<EnPoh*>(encounter);
    if (ghost.lightColor.a != 255 || !Near(play, marker, 150.0f)) return;
    if (lanternVisible == 0) {
        const char* name = step == 4 ? "Keeper of the Grave Lantern" : "Lantern shadow";
        NameTag_RegisterForActorWithOptions(encounter, name, { EncounterTag, 30, { 255, 219, 148, 255 }, false });
    }
    if (lanternVisible < 12) ++lanternVisible;
    if (lanternVisible < 12 || !Tesseract_AdvanceRecruitQuest(play, recruit, step)) return;
    if (step < 4) Actor_Kill(encounter);
    else encounterStep = 5;
}

void Tick() {
    PlayState* play = gPlayState;
    if (play && encounter && (play->sceneNum != encounterScene || play->roomCtx.curRoom.num != encounterRoom)) {
        Actor_Kill(encounter);
    }
    if (!Tesseract_CanInteractRecruitQuest(play)) return;
    if (pendingNativeAction) {
        const u8 recruit = pendingNativeAction;
        pendingNativeAction = 0;
        Tesseract_AdvanceRecruitQuest(play, recruit, 2);
    }
    for (u8 i = 0; i < ARRAY_COUNT(Routes); ++i) {
        const u8 recruit = TESS_RECRUIT_DAMPE + i;
        const u8 step = Tesseract_RecruitQuestStep(recruit);
        const auto& route = Routes[i];
        const bool complete = step == TESS_RECRUIT_QUEST_COMPLETE;
        if ((!complete && step > route.count) || !Eligible(recruit, step)) continue;
        const auto& stop = route.stops[complete ? route.count - 1 : step ? step - 1 : 0];
        if (play->sceneNum != stop.scene) continue;
        if (recruit == TESS_RECRUIT_DAMPE && stop.scene == SCENE_WINDMILL_AND_DAMPES_GRAVE &&
            (play->roomCtx.curRoom.num != 0 || gSaveContext.timerState != TIMER_STATE_OFF)) continue;
        Vec3f marker{};
        if (!Place(play, stop, marker) || !Near(play, marker, 440.0f)) continue;
        if (!step) {
            Tesseract_SpawnRecruitQuestSign(play, recruit, step, marker, 0, route.clue, true);
            continue;
        }
        if (complete) {
            Tesseract_SpawnRecruitQuestSign(play, recruit, step, marker, 0, route.revisit, false);
            continue;
        }
        if (stop.task == Task::Fight) {
            Fight(play, stop, recruit, step, marker);
            if (encounter) continue;
        }
        if (stop.task == Task::Lantern) WatchLantern(play, stop, step, marker);
        if (stop.task == Task::Cucco && ReturnStray(play, step, marker)) {
            Tesseract_ShowRecruitQuestText(play, step == 2 ? "The first stray is home." : "Both strays are home.");
            return;
        }
        bool hasFish = false;
        if (stop.task == Task::Sample) {
            for (int slot = SLOT_BOTTLE_1; slot <= SLOT_BOTTLE_4; ++slot) {
                if (gSaveContext.inventory.items[slot] == ITEM_FISH) {
                    hasFish = true;
                    break;
                }
            }
        }
        if ((stop.task != Task::Sample || hasFish) &&
            Tesseract_SpawnRecruitQuestSign(play, recruit, step, marker, 0, stop.text, stop.task == Task::Talk || hasFish) &&
            stop.prop >= 0) {
            auto* prop = Tesseract_FindRecruitQuestSign(play, recruit, step);
            if (prop) prop->draw = DrawQuestProp;
        }
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnActorKill>(Forget);
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>(Forget);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        if (encounter) Forget(encounter);
        if (stray) Forget(stray);
        lanternStep = lanternHold = lanternVisible = 0;
        pendingNativeAction = 0;
    });
    gi->RegisterGameHook<GameInteractor::OnEnemyDefeat>([](void* actor) {
        if (actor != encounter || encounterDefeated) return;
        if (encounterRecruit == TESS_RECRUIT_DAMPE && encounterStep < 5) return;
        encounterDefeated = Tesseract_AdvanceRecruitQuest(gPlayState, encounterRecruit, encounterStep);
        if (encounterDefeated) NameTag_RemoveAllByTag(EncounterTag);
    });
    gi->RegisterGameHook<GameInteractor::OnOcarinaSongAction>([] {
        constexpr u8 recruit = TESS_RECRUIT_GURU_GURU;
        auto* play = gPlayState;
        if (play && play->sceneNum == SCENE_WINDMILL_AND_DAMPES_GRAVE &&
            play->msgCtx.lastPlayedSong == OCARINA_SONG_STORMS && Tesseract_RecruitQuestStep(recruit) == 2) {
            Vec3f point{};
            if (Place(play, Guru[1], point) && Near(play, point, 235.0f)) pendingNativeAction = recruit;
        }
    });
    gi->RegisterGameHookForID<GameInteractor::OnVanillaBehavior>(VB_FISHING_CATCH_FISH,
                                                                [](GIVanillaBehavior, bool* result, va_list) {
        constexpr u8 recruit = TESS_RECRUIT_FISHING_POND_OWNER;
        if (*result && gPlayState && gPlayState->sceneNum == SCENE_FISHING_POND &&
            Tesseract_RecruitQuestStep(recruit) == 2) {
            pendingNativeAction = recruit;
        }
    });
}

RegisterShipInitFunc registerVillageRecruitment(Register);
} // namespace
