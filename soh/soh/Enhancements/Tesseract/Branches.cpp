#include "DungeonEvents.h"
#include "Companions.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include <cmath>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
extern PlayState* gPlayState;
}

namespace {
struct Location {
    s8 room;
    Vec3f point;
};

struct RouteSign {
    Location location;
    s16 yaw;
    const char* text;
};

struct Branch {
    s16 scene;
    RouteSign entrance;
    RouteSign returnSign;
};

// Each route uses the existing walkable rooms and stock doors. No entrance or room-clear flag is replaced.
constexpr Branch Branches[] = {
    { SCENE_FOREST_TEMPLE,
      { { 2, { 70, 383, -764 } }, 0, "Garden loop.&Take the courtyard steps down. Look for the scout west of the steps and the cache farther northeast. The shelter is by the north end." },
      { { 2, { 244, 243, -1095 } }, -0x8000, "Main hall.&Follow the garden floor south and climb the wide steps back to the entrance hall." } },
    { SCENE_DODONGOS_CAVERN,
      { { 0, { 970, 0, -335 } }, -0x4000, "Freight passage.&Go east through the loading bay. Break through the south wall opposite the pair of pots to reach the lift store." },
      { { 11, { 2510, 0, 252 } }, 0, "Main cavern.&Go north through the door, follow the straight corridor and turn west at the freight floor." } },
    { SCENE_FIRE_TEMPLE,
      { { 0, { -172, 200, 83 } }, 0, "Cooled forge.&Stay on the upper stone landing and go through the west door. The vault is on the other side of the bridge." },
      { { 2, { -495, 200, 33 } }, -0x4000, "Temple entrance.&Return east across the bridge and through the same door. Keep to the stone landing above the fire." } },
    { SCENE_WATER_TEMPLE,
      { { 0, { -455, 780, 48 } }, 0, "Maintenance channel.&Follow this upper walkway north to the dock and east to the dry ledge. Both sides remain above the water." },
      { { 0, { -355, 780, 106 } }, 0, "Main chamber.&Follow the west ledge south back to the landing. Stay on the high walk and retrace the way you entered." } },
    { SCENE_SHADOW_TEMPLE,
      { { 0, { -1125, -63, -185 } }, 0, "Burial passage.&Go west around the inner wall to find the patrol. The memorial lies in the north recess on the way back." },
      { { 0, { -1300, -63, -204 } }, -0x4000, "Main hall.&Follow the passage east around the wall. Keep to the corridor and retrace the entry path." } },
    { SCENE_SPIRIT_TEMPLE,
      { { 0, { -57, -150, 745 } }, 0, "Caravan refuge.&Use the open floor beside the entrance. A guard is on the east side, and a lookout left a note along the west wall." },
      { { 0, { 45, -150, 730 } }, 0, "Desert entrance.&Use the doorway behind this landing to return to the colossus. The stairs north lead into the main temple." } },
};

struct BranchEvent {
    u8 branch;
    Location location;
    Vec3f destination{}; // Only delver escorts and campsite clues have a second point.
};

constexpr BranchEvent Sites[] = {
    { 0, { 2, { -150, 243, -1190 } } },                       // Garden rescue
    { 0, { 2, { 455, 243, -2020 } } },                        // Gardener's cache
    { 0, { 2, { 120, 243, -1990 } }, { -270, 243, -1920 } },  // Root shelter
    { 1, { 1, { 1580, 0, -330 } } },                          // Cart track
    { 1, { 1, { 2255, 0, -325 } } },                          // Loading bay
    { 1, { 11, { 2640, 0, 500 } }, { 2555, 0, 245 } },        // Lift store
    { 2, { 0, { -325, 200, 50 } } },                          // Slag walkway
    { 2, { 2, { -610, 200, -15 } } },                         // Forge vault
    { 3, { 0, { -175, 780, -474 } } },                        // North dock
    { 3, { 0, { 120, 780, -165 } }, { 115, 780, -428 } },     // Dry ledge
    { 3, { 0, { -460, 780, -246 } }, { -470, 780, -455 } },   // Spillway camp
    { 4, { 0, { -1610, -63, -340 } } },                       // Crypt
    { 4, { 0, { -820, -63, -315 } } },                        // Memorial recess
    { 5, { 0, { 255, -150, 550 } }, { 80, -150, 720 } },      // Refuge guard
    { 5, { 0, { -250, -150, 495 } }, { -265, -150, 710 } },   // Lookout camp
};

constexpr u8 FirstBranchEvent = TESS_EVENT_GARDEN_RESCUE;
static_assert(FirstBranchEvent + ARRAY_COUNT(Sites) == TESS_EVENT_COUNT);
constexpr u16 BranchText = 0x7F66;
s16 signType = -1;
Actor* signs[2]{};

bool InBranchRoom(PlayState* play, const Branch& branch, const Location& location) {
    return play && gSaveContext.ship.tesseractEnabled && play->sceneNum == branch.scene &&
           play->roomCtx.curRoom.num == location.room && !IS_CUTSCENE_LAYER &&
           !ResourceMgr_IsSceneMasterQuest(play->sceneNum);
}

bool Ground(PlayState* play, Vec3f& point) {
    Vec3f ray = point;
    ray.y += 36.0f;
    CollisionPoly* poly = nullptr;
    s32 bg;
    const f32 surface = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &ray);
    if (!poly || poly->normal.y < 0x5000 || std::fabs(surface - point.y) > 18.0f ||
        SurfaceType_GetFloorType(&play->colCtx, poly, bg) != 0 ||
        SurfaceType_GetSceneExitIndex(&play->colCtx, poly, bg) != 0) return false;
    f32 water = surface;
    WaterBox* box;
    if (WaterBox_GetSurface1(play, &play->colCtx, point.x, point.z, &water, &box) && water > surface - 2.0f) {
        return false;
    }
    point.y = surface;
    return true;
}

bool Near(const Vec3f& from, const Vec3f& to, f32 distance) {
    const f32 x = from.x - to.x;
    const f32 z = from.z - to.z;
    return std::fabs(from.y - to.y) < 65.0f && x * x + z * z < distance * distance;
}

void InitSign(Actor* sign, PlayState*) {
    Actor_SetScale(sign, 0.01f);
    Actor_SetFocus(sign, 38.0f);
    sign->textId = BranchText;
}

void DestroySign(Actor* sign, PlayState*) {
    for (auto& existing : signs) {
        if (existing == sign) existing = nullptr;
    }
}

void DrawSign(Actor*, PlayState* play) {
    Gfx_DrawDListOpa(play, (Gfx*)gSignRectangularDL);
}

void UpdateSign(Actor* sign, PlayState* play) {
    if (Actor_ProcessTalkRequest(sign, play)) return;
    if (play->msgCtx.talkActor == sign && play->msgCtx.msgMode != MSGMODE_NONE) return;
    const auto& branch = Branches[sign->params / 2];
    const auto& guide = sign->params % 2 ? branch.returnSign : branch.entrance;
    if (!InBranchRoom(play, branch, guide.location) ||
        !Near(GET_PLAYER(play)->actor.world.pos, sign->world.pos, 460.0f)) {
        Actor_Kill(sign);
    } else if (Tesseract_FieldActive(play) && play->msgCtx.msgMode == MSGMODE_NONE) {
        Vec3f from = GET_PLAYER(play)->actor.focus.pos;
        Vec3f to = sign->focus.pos;
        Vec3f hit;
        CollisionPoly* poly;
        s32 bg;
        if (!BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg)) {
            Actor_OfferTalk(sign, play, 69.0f);
        }
    }
}

void Tick() {
    auto* play = gPlayState;
    if (!Tesseract_FieldActive(play)) return;
    for (u8 i = 0; i < ARRAY_COUNT(Branches); ++i) {
        const auto& branch = Branches[i];
        if (branch.scene != play->sceneNum) continue;
        const RouteSign* guides[] = { &branch.entrance, &branch.returnSign };
        for (u8 side = 0; side < ARRAY_COUNT(guides); ++side) {
            const auto& guide = *guides[side];
            auto point = guide.location.point;
            if (signs[side] || !InBranchRoom(play, branch, guide.location) ||
                !Near(GET_PLAYER(play)->actor.world.pos, point, 385.0f) || !Ground(play, point)) continue;
            if (signType < 0) {
                ActorDBInit entry = { "Tesseract_RouteSign", "Optional route sign", -1, ACTORCAT_NPC,
                                      ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(Actor),
                                      InitSign, DestroySign, UpdateSign, DrawSign, nullptr };
                signType = ActorDB::Instance->AddEntry(entry).entry.id;
            }
            signs[side] = Actor_Spawn(&play->actorCtx, play, signType, point.x, point.y, point.z, 0, guide.yaw, 0,
                                      static_cast<s16>(2 * i + side));
        }
        break;
    }
}

void OpenText(u16* id, bool* loadDefault) {
    if (*id != BranchText || !gPlayState) return;
    const Actor* sign = GET_PLAYER(gPlayState)->talkActor;
    if (!sign || (sign != signs[0] && sign != signs[1])) return;
    const auto& branch = Branches[sign->params / 2];
    const auto& guide = sign->params % 2 ? branch.returnSign : branch.entrance;
    CustomMessage message(guide.text);
    message.AutoFormat();
    message.LoadIntoFont();
    *loadDefault = false;
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnOpenText>(OpenText);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { signs[0] = signs[1] = nullptr; });
}
static RegisterShipInitFunc init(Register);
}

extern "C" bool Tesseract_BranchEventPosition(PlayState* play, u8 placement, Vec3f* position) {
    if (!position || placement < FirstBranchEvent || placement >= TESS_EVENT_COUNT) return false;
    const auto& site = Sites[placement - FirstBranchEvent];
    if (!InBranchRoom(play, Branches[site.branch], site.location)) return false;
    auto point = site.location.point;
    if (!Ground(play, point)) return false;
    *position = point;
    return true;
}

extern "C" bool Tesseract_BranchEventDestination(PlayState* play, u8 placement, Vec3f* position) {
    if (!position || placement < FirstBranchEvent || placement >= TESS_EVENT_COUNT) return false;
    const auto& site = Sites[placement - FirstBranchEvent];
    auto point = site.destination;
    if ((point.x == 0.0f && point.y == 0.0f && point.z == 0.0f) ||
        !InBranchRoom(play, Branches[site.branch], site.location) || !Ground(play, point)) return false;
    *position = point;
    return true;
}

extern "C" bool Tesseract_BranchSafeGround(PlayState* play, Vec3f* position) {
    return play && position && Ground(play, *position);
}
