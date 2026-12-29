#include "Story.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "Campaign.h"
#include "Companions.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include "soh/frame_interpolation.h"

extern "C" {
#include "global.h"
#include "objects/object_dekunuts/object_dekunuts.h"
#include "objects/object_geldb/object_geldb.h"
#include "objects/object_owl/object_owl.h"
#include "objects/object_po_field/object_po_field.h"
#include "objects/object_sd/object_sd.h"
#include "objects/object_sk2/object_sk2.h"
#include "objects/object_zo/object_zo.h"
extern PlayState* gPlayState;
}

namespace {

enum class Task : u8 { Notice, Archery, Song, Scarecrow, Duel, TimedDuel, Trail, Escort, Protect, Report };
enum class Model : u8 { Guard, Gerudo, Stalfos, Scrub, Poe, Zora, Owl };
enum class Role : s16 { Contact, Guide, Foe };

struct Stage {
    u8 recruit;
    u8 step;
    s16 scene;
    s8 room;
    s16 anchor;
    Task task;
    Model model;
    const char* label;
    const char* text;
};

constexpr s8 AnyRoom = -1;
constexpr s16 Entrance = -1;
constexpr s16 ArcheryPost = -2;
constexpr s16 FortressWatch = -3;
constexpr s16 WoodsClearing = -4;
constexpr s16 TrainingRoom = -5;
constexpr s16 ForestArena = -6;
constexpr s16 ScrubStall = -7;
constexpr s16 Drawbridge = -8;
constexpr s16 FieldPerch = -9;
constexpr s16 SummitPerch = -10;
constexpr s16 RiverPerch = -11;

constexpr Stage Stages[] = {
    { TESS_RECRUIT_GERUDO_GUARD, 1, SCENE_GERUDOS_FORTRESS, 0, FortressWatch, Task::Notice, Model::Guard,
      "Watchpost challenge", "The prisoners are safe. Find the watchpost again and accept an honor "
                             "match." },
    { TESS_RECRUIT_GERUDO_GUARD, 2, SCENE_GERUDOS_FORTRESS, 0, FortressWatch, Task::Duel, Model::Gerudo, "Honor match",
      "Win a fair fight. Wait for the blade, then strike during the recovery." },
    { TESS_RECRUIT_GERUDO_GUARD, 3, SCENE_GERUDOS_FORTRESS, 0, FortressWatch, Task::Report, Model::Guard,
      "Watchpost report", "You won fairly. I'd trust you to hold an opening with me." },

    { TESS_RECRUIT_ARCHERY_ATTENDANT, 1, SCENE_GERUDOS_FORTRESS, 1, ArcheryPost, Task::Notice, Model::Guard,
      "Archery notice", "A clean horseback round opens a new bracket. Score 1,600 at the range." },
    { TESS_RECRUIT_ARCHERY_ATTENDANT, 2, SCENE_GERUDOS_FORTRESS, 1, ArcheryPost, Task::Archery, Model::Guard,
      "Archery results", "The range recorded 1,600 points. Return to this sign for the foot "
                         "match." },
    { TESS_RECRUIT_ARCHERY_ATTENDANT, 3, SCENE_GERUDOS_FORTRESS, 1, ArcheryPost, Task::TimedDuel, Model::Gerudo,
      "Foot match", "Dismount and win the practice match before time runs out." },
    { TESS_RECRUIT_ARCHERY_ATTENDANT, 4, SCENE_GERUDOS_FORTRESS, 1, ArcheryPost, Task::Report, Model::Guard,
      "Range report", "You held your ground on foot as well. I can cover you at range." },

    { TESS_RECRUIT_TRAINING_GROUND_ATTENDANT, 1, SCENE_GERUDO_TRAINING_GROUND, 0, Entrance, Task::Notice, Model::Guard,
      "Training notice", "Claim the last prize beyond the keyed doors. The optional timed match begins there." },
    { TESS_RECRUIT_TRAINING_GROUND_ATTENDANT, 2, SCENE_GERUDO_TRAINING_GROUND, AnyRoom, TrainingRoom, Task::TimedDuel,
      Model::Stalfos, "Training match", "Win before time runs out. The room's original reward is already "
                                        "settled." },
    { TESS_RECRUIT_TRAINING_GROUND_ATTENDANT, 3, SCENE_GERUDO_TRAINING_GROUND, 0, Entrance, Task::Report, Model::Guard,
      "Training report", "You spotted the opening under pressure. I can help you find the next "
                         "one." },

    { TESS_RECRUIT_SKULL_KID, 1, SCENE_LOST_WOODS, 9, WoodsClearing, Task::Notice, Model::Guard, "Woods clue",
      "Play Saria's Song in this "
      "clearing. Listen for an answer "
      "when the melody ends." },
    { TESS_RECRUIT_SKULL_KID, 2, SCENE_LOST_WOODS, 9, WoodsClearing, Task::Song, Model::Guard, "Listen for an answer",
      "The melody was heard. Follow the "
      "small traces from this clearing to "
      "find the token." },
    { TESS_RECRUIT_SKULL_KID, 3, SCENE_LOST_WOODS, 9, WoodsClearing, Task::Trail, Model::Poe, "Token trail",
      "Keep close to the glimmer. It will stop where "
      "the lost token can be recovered." },
    { TESS_RECRUIT_SKULL_KID, 4, SCENE_LOST_WOODS, 9, WoodsClearing, Task::Report, Model::Guard, "Return the token",
      "You knew the tune and found my token. Come find me in your party." },

    { TESS_RECRUIT_BUSINESS_SCRUB, 1, SCENE_GROTTOS, 9, ScrubStall, Task::Notice, Model::Scrub, "Closed trade route",
      "A seller needs a safe way through. Follow the trail from this stall." },
    { TESS_RECRUIT_BUSINESS_SCRUB, 2, SCENE_GROTTOS, 9, ScrubStall, Task::Trail, Model::Scrub, "Check the trade route",
      "Follow the route marker to the other side of the chamber." },
    { TESS_RECRUIT_BUSINESS_SCRUB, 3, SCENE_GROTTOS, 9, ScrubStall, Task::Protect, Model::Scrub, "Protect the route",
      "Keep the traveler close and drive off the attacker before it reaches "
      "them." },
    { TESS_RECRUIT_BUSINESS_SCRUB, 4, SCENE_GROTTOS, 9, ScrubStall, Task::Report, Model::Scrub, "Trade route report",
      "The route is open. I have a few things that can help your party." },

    { TESS_RECRUIT_PIERRE, 1, SCENE_LAKE_HYLIA, 0, ACTOR_EN_KAKASI3, Task::Notice, Model::Guard, "Song remembered",
      "The song has been remembered. Call for "
      "the scarecrow from a hidden perch in "
      "Lake Hylia." },
    { TESS_RECRUIT_PIERRE, 2, SCENE_LAKE_HYLIA, 0, ACTOR_EN_KAKASI2, Task::Scarecrow, Model::Guard,
      "First hidden perch", "That's the first perch. Find the other near the high ledges in the Fire "
                            "Temple." },
    { TESS_RECRUIT_PIERRE, 3, SCENE_FIRE_TEMPLE, AnyRoom, ACTOR_EN_KAKASI2, Task::Scarecrow, Model::Guard,
      "Second hidden perch", "That's the second perch. Go back to the scarecrow's patch at the lake." },
    { TESS_RECRUIT_PIERRE, 4, SCENE_LAKE_HYLIA, 0, ACTOR_EN_KAKASI3, Task::Report, Model::Guard, "Song trail report",
      "You found both perches. I can hold a spot for your party, too." },

    { TESS_RECRUIT_SKULLTULA_FAMILY, 1, SCENE_HOUSE_OF_SKULLTULA, 0, Entrance, Task::Notice, Model::Guard,
      "A family's favor", "Someone has been freed. Follow the signs in the graveyard and look "
                          "for a trail marker." },
    { TESS_RECRUIT_SKULLTULA_FAMILY, 2, SCENE_GRAVEYARD, AnyRoom, Entrance, Task::Trail, Model::Poe, "Family trail",
      "The glimmer will show where "
      "someone disappeared. Stay close "
      "through each turn." },
    { TESS_RECRUIT_SKULLTULA_FAMILY, 3, SCENE_GRAVEYARD, AnyRoom, Entrance, Task::Protect, Model::Poe,
      "Free the trapped traveler", "Stay near the trapped traveler and beat the creature guarding the path." },
    { TESS_RECRUIT_SKULLTULA_FAMILY, 4, SCENE_HOUSE_OF_SKULLTULA, 0, Entrance, Task::Report, Model::Guard,
      "Family report", "You found our missing traveler. Let me watch for snares on your next "
                       "journey." },

    { TESS_RECRUIT_KAEPORA_GAEBORA, 1, SCENE_HYRULE_FIELD, 0, FieldPerch, Task::Notice, Model::Guard,
      "An old traveler's sign", "Visit the mountain trail and the river. Look up for the first perch." },
    { TESS_RECRUIT_KAEPORA_GAEBORA, 2, SCENE_DEATH_MOUNTAIN_TRAIL, 0, SummitPerch, Task::Notice, Model::Guard,
      "Mountain perch", "The trail mark points to the next perch, by the entrance to Zora's "
                        "River." },
    { TESS_RECRUIT_KAEPORA_GAEBORA, 3, SCENE_ZORAS_RIVER, 0, RiverPerch, Task::Notice, Model::Guard,
      "River perch", "The last mark points back to "
                     "Hyrule Field. Keep the moving "
                     "light in reach." },
    { TESS_RECRUIT_KAEPORA_GAEBORA, 4, SCENE_HYRULE_FIELD, 0, FieldPerch, Task::Escort, Model::Owl,
      "Follow the flight", "Keep the flight in view. Follow it around the turns without leaving the "
                           "trail." },
    { TESS_RECRUIT_KAEPORA_GAEBORA, 5, SCENE_HYRULE_FIELD, 0, FieldPerch, Task::Report, Model::Guard,
      "Traveler's report", "You read the flight path well. I can warn you when a pack is coming." },

    { TESS_RECRUIT_WANDERING_POE, 1, SCENE_HAUNTED_WASTELAND, AnyRoom, Entrance, Task::Notice, Model::Poe,
      "Quiet lantern", "The light won't attack. "
                       "Follow it out of the clearing "
                       "when you're ready." },
    { TESS_RECRUIT_WANDERING_POE, 2, SCENE_HAUNTED_WASTELAND, AnyRoom, Entrance, Task::Escort, Model::Poe,
      "Guide the lantern", "Walk with the lantern. It will turn aside if you leave it behind." },
    { TESS_RECRUIT_WANDERING_POE, 3, SCENE_HAUNTED_WASTELAND, AnyRoom, Entrance, Task::Protect, Model::Poe,
      "Defend the lantern", "Keep the light from going out. Drive the attacker back before it reaches "
                            "the lantern." },
    { TESS_RECRUIT_WANDERING_POE, 4, SCENE_HAUNTED_WASTELAND, AnyRoom, Entrance, Task::Report, Model::Poe,
      "Return the lantern", "I can travel now. I'll show you which shadows aren't empty." },

    { TESS_RECRUIT_STALFOS_CHALLENGER, 1, SCENE_FOREST_TEMPLE, 6, ForestArena, Task::Notice, Model::Guard,
      "Room of the salute", "The room is already clear. Salute the challenger here to begin a "
                            "separate duel." },
    { TESS_RECRUIT_STALFOS_CHALLENGER, 2, SCENE_FOREST_TEMPLE, 6, ForestArena, Task::Duel, Model::Stalfos,
      "Salute and duel", "Stand your ground. Watch the shield and counter after the strike." },
    { TESS_RECRUIT_STALFOS_CHALLENGER, 3, SCENE_FOREST_TEMPLE, 6, ForestArena, Task::Report, Model::Guard,
      "Duel report", "I recognize your salute and your skill. You have my sword." },

    { TESS_RECRUIT_ZORA_COURIER, 1, SCENE_ZORAS_DOMAIN, 0, ACTOR_EN_KANBAN, Task::Notice, Model::Zora, "Sealed letter",
      "After the thaw, meet the "
      "courier on the riverbank and "
      "take the letter upstream." },
    { TESS_RECRUIT_ZORA_COURIER, 2, SCENE_ZORAS_RIVER, AnyRoom, Entrance, Task::Escort, Model::Zora,
      "Escort the courier", "Stay close and reach the river marker before the courier has to turn "
                            "back." },
    { TESS_RECRUIT_ZORA_COURIER, 3, SCENE_ZORAS_RIVER, AnyRoom, Entrance, Task::Protect, Model::Zora,
      "Protect the letter", "Protect the courier from the attacker at the last crossing." },
    { TESS_RECRUIT_ZORA_COURIER, 4, SCENE_ZORAS_DOMAIN, 0, ACTOR_EN_KANBAN, Task::Report, Model::Zora, "Courier report",
      "You got the letter through "
      "safely. Count on me when "
      "the party gets split up." },

    { TESS_RECRUIT_HYRULE_GUARD, 1, SCENE_MARKET_GUARD_HOUSE, 0, Entrance, Task::Notice, Model::Guard,
      "Missing watchman", "Follow the missing watchman's route from the field side of the castle "
                          "drawbridge." },
    { TESS_RECRUIT_HYRULE_GUARD, 2, SCENE_HYRULE_FIELD, 0, Drawbridge, Task::Trail, Model::Guard, "Watchman's route",
      "Follow the patrol trail. The watchman left signs at each turn." },
    { TESS_RECRUIT_HYRULE_GUARD, 3, SCENE_HYRULE_FIELD, 0, Drawbridge, Task::Protect, Model::Guard, "Finish the watch",
      "Help the watchman complete the last patrol. Stay close while the road is "
      "under attack." },
    { TESS_RECRUIT_HYRULE_GUARD, 4, SCENE_MARKET_GUARD_HOUSE, 0, Entrance, Task::Report, Model::Guard, "Watch report",
      "You brought the watchman home. I'll cover your party on the next road." },
};

struct Pose {
    const char* skeleton;
    const char* idle;
    const char* move;
    const char* strike;
    u8 limbs;
    bool flex;
    f32 scale;
    f32 focus;
    f32 hitFrame;
    u16 windupSound;
    const char* eyes[3] = {};
};

const Pose Poses[] = {
    { gEnHeishiSkel, gEnHeishiIdleAnim, gEnHeishiWalkAnim, nullptr, 17, false, .01f, 52, 0, 0 },
    { gGerudoRedSkel, gGerudoRedNeutralAnim, gGerudoRedWalkAnim, gGerudoRedSlashAnim, 24, true, .012f, 52, 4,
      NA_SE_EN_GERUDOFT_ATTACK, { gGerudoRedEyeOpenTex, gGerudoRedEyeHalfTex, gGerudoRedEyeShutTex } },
    { gStalfosSkel, gStalfosMiddleGuardAnim, gStalfosSlowAdvanceAnim, gStalfosDownSlashAnim, 61, false, .015f, 61, 9,
      NA_SE_EN_STAL_SAKEBI },
    { gDekuNutsSkel, gDekuNutsStandAnim, gDekuNutsRunAnim, nullptr, 25, false, .016f, 25, 0, 0 },
    { gPoeFieldSkel, gPoeFieldFloatAnim, gPoeFieldFloatAnim, nullptr, 10, false, .01f, 42, 0, 0 },
    { gZoraSkel, gZoraIdleAnim, gZoraIdleAnim, nullptr, 20, true, .01f, 52, 0, 0,
      { gZoraEyeOpenTex, gZoraEyeHalfTex, gZoraEyeClosedTex } },
    { gOwlFlyingSkel, gOwlGlideAnim, gOwlFlyAnim, nullptr, 21, true, .012f, 28, 0, 0,
      { gObjOwlEyeOpenTex, gObjOwlEyeHalfTex, gObjOwlEyeClosedTex } },
};

struct RecruitActor {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[61];
    Vec3s morph[61];
    ColliderCylinder body;
    ColliderCylinder attack;
    const Pose* pose;
    const char* animation;
    Vec3f aim;
    float stepPhase, stepWeight;
    u8 recovery;
    u8 aggro;
    bool attacking;
    bool spentStrike;
};

struct Encounter {
    const Stage* stage;
    Actor* contact;
    Actor* guide;
    Actor* foe;
    Vec3f origin;
    Vec3f points[3];
    u16 timer;
    s8 room;
    u8 point;
    u8 guardHealth;
    bool pending;
    bool active;
    const char* notice;
};

constexpr const char* QuestTag = "TesseractDesertRecruit";
Encounter encounter{};
s16 actorId = -1;

ColliderCylinderInit bodyInit = {
    { COLTYPE_HIT6, AT_NONE, AC_ON | AC_TYPE_PLAYER, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { static_cast<u32>(DMG_DEFAULT), 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 23, 58, 0, { 0, 0, 0 } },
};
ColliderCylinderInit attackInit = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_ENEMY, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_DEKU_STICK, 0, 4 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 20, 35, 4, { 0, 0, 0 } },
};
DamageTable damageTable = { {
    0, 2, 1, 3, 1, 2, 3, 2, 1, 2, 4, 4, 3, 4, 2, 2, 2, 4, 3, 3, 0, 0, 1, 4, 2, 2, 8, 4, 1, 2, 5, 1,
} };

bool Permitted(u8 recruit) {
    switch (recruit) {
        case TESS_RECRUIT_GERUDO_GUARD:
        case TESS_RECRUIT_TRAINING_GROUND_ATTENDANT:
            return LINK_IS_ADULT && GET_EVENTCHKINF_CARPENTERS_FREE_ALL();
        case TESS_RECRUIT_ARCHERY_ATTENDANT:
            return LINK_IS_ADULT && GET_EVENTCHKINF_CARPENTERS_FREE_ALL() &&
                   GET_EVENTCHKINF(EVENTCHKINF_EPONA_OBTAINED) && HIGH_SCORE(HS_HBA) >= 1000;
        case TESS_RECRUIT_SKULL_KID:
            return !LINK_IS_ADULT && CHECK_QUEST_ITEM(QUEST_SONG_SARIA);
        case TESS_RECRUIT_PIERRE:
            return LINK_IS_ADULT && GET_EVENTCHKINF(EVENTCHKINF_PLAYED_SONG_FOR_SCARECROW_AS_ADULT);
        case TESS_RECRUIT_SKULLTULA_FAMILY:
            return gSaveContext.inventory.gsTokens >= 10;
        case TESS_RECRUIT_ZORA_COURIER:
            return LINK_IS_ADULT && GET_EVENTCHKINF(EVENTCHKINF_USED_WATER_TEMPLE_BLUE_WARP);
        case TESS_RECRUIT_WANDERING_POE:
        case TESS_RECRUIT_STALFOS_CHALLENGER:
            return LINK_IS_ADULT;
        case TESS_RECRUIT_KAEPORA_GAEBORA:
        case TESS_RECRUIT_HYRULE_GUARD:
            return !LINK_IS_ADULT;
        default:
            return true;
    }
}

u8 TrainingPrizeFlag(PlayState* play) {
    return ResourceMgr_IsSceneMasterQuest(play->sceneNum) ? 0x04 : 0x0C;
}

bool SameSite(PlayState* play, const Stage& stage) {
    const s8 room = play->roomCtx.curRoom.num;
    return stage.scene == play->sceneNum && (stage.room == AnyRoom || stage.room == room) &&
           (stage.anchor != TrainingRoom || Flags_GetTreasure(play, TrainingPrizeFlag(play))) &&
           (stage.anchor != ForestArena || Flags_GetClear(play, room));
}

bool Close(const Vec3f& a, const Vec3f& b, f32 range) {
    const f32 x = a.x - b.x;
    const f32 z = a.z - b.z;
    return std::fabs(a.y - b.y) < 64 && x * x + z * z <= range * range;
}

bool Line(PlayState* play, Vec3f a, Vec3f b, f32 height) {
    a.y += height;
    b.y += height;
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &a, &b, &hit, &poly, true, true, true, true, &bg);
}

Vec3f Offset(Vec3f point, s16 yaw, f32 distance) {
    point.x += Math_SinS(yaw) * distance;
    point.z += Math_CosS(yaw) * distance;
    return point;
}

bool Floor(PlayState* play, Vec3f& point) {
    Vec3f probe = point;
    probe.y += 65;
    CollisionPoly* poly;
    s32 bg;
    const f32 y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &probe);
    if (!poly || bg != BGCHECK_SCENE || std::fabs(point.y - y) > 34 || poly->normal.y < 0x5800) return false;
    f32 waterY = y;
    WaterBox* box;
    if (WaterBox_GetSurface1(play, &play->colCtx, point.x, point.z, &waterY, &box) && y + 8 < waterY) return false;
    point.y = y;
    return true;
}

bool HostilesNear(PlayState* play, const Vec3f& location) {
    for (const u8 category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
        for (Actor* actor = play->actorCtx.actorLists[category].head; actor; actor = actor->next) {
            if (actor->update && (actor->flags & ACTOR_FLAG_HOSTILE) &&
                (actor->room == -1 || actor->room == play->roomCtx.curRoom.num) &&
                Close(actor->world.pos, location, 280.0f))
                return true;
        }
    }
    return false;
}

Actor* FindAnchor(PlayState* play, const Stage& stage) {
    const auto& player = GET_PLAYER(play)->actor;
    for (const u8 category : { ACTORCAT_NPC, ACTORCAT_PROP, ACTORCAT_BG, ACTORCAT_ENEMY, ACTORCAT_MISC, ACTORCAT_CHEST }) {
        for (Actor* actor = play->actorCtx.actorLists[category].head; actor; actor = actor->next) {
            if (!actor->update || (actor->room != -1 && actor->room != play->roomCtx.curRoom.num)) continue;
            if (stage.anchor == FortressWatch && actor->id == ACTOR_EN_GE1 && (actor->params & 0xFF) == 0x46)
                return actor;
            if (stage.anchor == ArcheryPost && actor->id == ACTOR_EN_GE1 && (actor->params & 0xFF) == 0x45)
                return actor;
            if (stage.anchor == TrainingRoom && actor->id == ACTOR_EN_BOX &&
                (actor->params & 0x1F) == TrainingPrizeFlag(play)) return actor;
            if (stage.anchor >= 0 && actor->id == stage.anchor &&
                (stage.task != Task::Scarecrow ||
                 (actor->draw && actor->isDrawn && Close(player.world.pos, actor->world.pos, 72.0f)))) return actor;
        }
    }
    return nullptr;
}

bool SitePosition(PlayState* play, const Stage& stage, Vec3f& position) {
    const Actor& player = GET_PLAYER(play)->actor;
    Vec3f center;
    s16 yaw = 0;
    switch (stage.anchor) {
        case WoodsClearing:
            center = { -951, 20, 52 }; // The short stump used to play Saria's Song.
            break;
        case ScrubStall:
            center = { 2362, 0, 707 };
            break;
        case FieldPerch:
            center = { 4284, -156, 7877 };
            break;
        case SummitPerch:
            center = { -42, 3298, -4409 };
            yaw = 0xAAB;
            break;
        case RiverPerch:
            center = { -1397, 100, 426 };
            break;
        case ForestArena:
            center = { 155, 467, -3222 };
            break;
        case Drawbridge:
            center = { 160, 0, 1415 };
            yaw = -0xE39;
            break;
        default: {
            if (const Actor* anchor = FindAnchor(play, stage)) {
                center = anchor->home.pos;
                yaw = stage.task == Task::Scarecrow ? anchor->home.rot.y : anchor->shape.rot.y;
            } else if (stage.anchor == ArcheryPost || stage.anchor == TrainingRoom ||
                       stage.task == Task::Scarecrow || !play->linkActorEntry) {
                return false;
            } else {
                const auto& entry = *play->linkActorEntry;
                center = { static_cast<f32>(entry.pos.x), static_cast<f32>(entry.pos.y), static_cast<f32>(entry.pos.z) };
                yaw = entry.rot.y;
            }
            break;
        }
    }
    if (!Close(player.world.pos, center, 440.0f)) return false;
    const int lane = (stage.recruit - TESS_RECRUIT_GERUDO_GUARD) % 3;
    const f32 distance = stage.task == Task::Scarecrow ? 55.0f : 83.0f + 24.0f * lane;
    const s16 turns[] = { 0, 0x4000, -0x4000, static_cast<s16>(0x8000) };
    for (const s16 turn : turns) {
        position = Offset(center, static_cast<s16>(yaw + turn), distance);
        if (Floor(play, position) && Line(play, player.world.pos, position, 28.0f)) return true;
    }
    return false;
}

void Tag(Actor* actor, const char* label, s16 height) {
    NameTag_RegisterForActorWithOptions(actor, label, { QuestTag, height, { 255, 224, 164, 255 }, false, true });
}

void Remove(Actor*& actor) {
    Actor* previous = actor;
    actor = nullptr;
    if (previous && previous->update) Actor_Kill(previous);
}

void ClearEncounter() {
    Remove(encounter.contact);
    Remove(encounter.guide);
    Remove(encounter.foe);
    encounter = {};
}

void EndEncounter(PlayState* play, bool won) {
    const Stage* stage = encounter.stage;
    ClearEncounter();
    if (won && Tesseract_AdvanceRecruitQuest(play, stage->recruit, stage->step)) {
        encounter.notice = "Objective complete. Check the Rumors tab for the next step.";
        Audio_PlaySfxGeneral(NA_SE_SY_CORRECT_CHIME, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
    } else {
        encounter.notice = "The attempt ended. Return to the marker to try again.";
    }
}

void Animate(RecruitActor& member, const char* animation, bool loop) {
    if (member.animation == animation) return;
    member.animation = animation;
    auto* resource = reinterpret_cast<AnimationHeader*>(const_cast<char*>(animation));
    Animation_Change(&member.skeleton, resource, 1.0f, 0, Animation_GetLastFrame(resource),
                     loop ? ANIMMODE_LOOP : ANIMMODE_ONCE, -2.0f);
}

void Init(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<RecruitActor*>(actor);
    const auto role = static_cast<Role>(actor->params);
    Model model = encounter.stage->model;
    if (role == Role::Foe && encounter.stage->task == Task::Protect) {
        model = Model::Stalfos;
    } else if (role == Role::Contact && (model == Model::Gerudo || model == Model::Stalfos || model == Model::Owl)) {
        model = Model::Guard;
    }
    const auto& pose = Poses[static_cast<u8>(model)];
    member.pose = &pose;
    auto* animation = reinterpret_cast<AnimationHeader*>(const_cast<char*>(pose.idle));
    if (pose.flex) {
        SkelAnime_InitFlex(play, &member.skeleton,
                           reinterpret_cast<FlexSkeletonHeader*>(const_cast<char*>(pose.skeleton)), animation,
                           member.joints, member.morph, pose.limbs);
    } else {
        SkelAnime_Init(play, &member.skeleton, reinterpret_cast<SkeletonHeader*>(const_cast<char*>(pose.skeleton)),
                       animation, member.joints, member.morph, pose.limbs);
    }
    member.animation = pose.idle;
    member.stepPhase = member.stepWeight = 0.0f;
    const float hover = role == Role::Guide && model == Model::Owl ? 3200.0f : 0.0f;
    ActorShape_Init(&actor->shape, hover, ActorShadow_DrawCircle, 17.0f);
    Actor_SetScale(actor, pose.scale);
    Actor_SetFocus(actor, pose.focus);
    actor->targetMode = 3;
    if (role != Role::Foe) return;
    // NPC category leaves temporary room-clear state and normal enemy spawns
    // alone.
    actor->flags &= ~ACTOR_FLAG_FRIENDLY;
    actor->flags |= ACTOR_FLAG_HOSTILE | ACTOR_FLAG_ATTENTION_ENABLED;
    actor->colChkInfo.health = encounter.stage->task == Task::Protect ? 5 : 9;
    actor->colChkInfo.damageTable = &damageTable;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    Collider_InitCylinder(play, &member.body);
    Collider_SetCylinder(play, &member.body, actor, &bodyInit);
    Collider_InitCylinder(play, &member.attack);
    Collider_SetCylinder(play, &member.attack, actor, &attackInit);
}

void Forget(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<RecruitActor*>(actor);
    if (member.pose) ResourceMgr_UnregisterSkeleton(&member.skeleton);
    if (member.pose && actor->params == static_cast<s16>(Role::Foe)) {
        Collider_DestroyCylinder(play, &member.body);
        Collider_DestroyCylinder(play, &member.attack);
    }
    NameTag_RemoveAllForActor(actor);
    if (actor == encounter.contact) encounter.contact = nullptr;
    if (actor == encounter.guide) encounter.guide = nullptr;
    if (actor == encounter.foe) encounter.foe = nullptr;
}

bool Step(PlayState* play, Actor& actor, Vec3f goal, f32 speed) {
    const s16 yaw = Actor_WorldYawTowardPoint(&actor, &goal);
    Math_SmoothStepToS(&actor.shape.rot.y, yaw, 2, 0x2400, 0x100);
    Vec3f next = Offset(actor.world.pos, actor.shape.rot.y, speed);
    if (!Floor(play, next) || !Line(play, actor.world.pos, next, 20)) return false;
    actor.world.pos = next;
    return true;
}

void UpdateGuide(RecruitActor& member, PlayState* play) {
    const Stage& stage = *encounter.stage;
    Actor& actor = member.actor;
    const Actor& player = GET_PLAYER(play)->actor;
    if (stage.task == Task::Protect || !Close(actor.world.pos, player.world.pos, 155.0f)) {
        Animate(member, member.pose->idle, true);
        return;
    }
    const Vec3f goal = encounter.points[encounter.point];
    if (Close(actor.world.pos, goal, 12.0f)) {
        if (Close(player.world.pos, goal, 65.0f) && ++encounter.point == ARRAY_COUNT(encounter.points)) {
            EndEncounter(play, true);
        }
        Animate(member, member.pose->idle, true);
        return;
    }
    const bool moving = Step(play, actor, goal, stage.task == Task::Trail ? 2.8f : 3.7f);
    Animate(member, moving ? member.pose->move : member.pose->idle, true);
}

void UpdateOpponent(RecruitActor& member, PlayState* play) {
    Actor& actor = member.actor;
    const Pose& pose = *member.pose;
    const Actor& player = GET_PLAYER(play)->actor;
    if (member.body.base.acFlags & AC_HIT) {
        member.body.base.acFlags &= ~AC_HIT;
        if (!(member.body.base.acFlags & AC_HARD) && actor.colChkInfo.damage > 0) {
            Actor_ApplyDamage(&actor);
            if (actor.colChkInfo.health == 0) {
                EndEncounter(play, true);
                return;
            }
            member.attacking = false;
            member.aggro = 70;
            member.recovery = 10;
            Actor_SetColorFilter(&actor, 0x4000, 180, 0, 8);
        }
    }
    const bool threatensGuide = encounter.guide && !member.aggro;
    Vec3f target = threatensGuide ? encounter.guide->world.pos : player.world.pos;
    if (member.aggro) --member.aggro;
    if (member.attacking) {
        const f32 frame = member.skeleton.curFrame;
        if (!member.spentStrike && frame >= std::min(pose.hitFrame, member.skeleton.endFrame)) {
            member.spentStrike = true;
            if (Line(play, actor.world.pos, member.aim, 22.0f)) {
                if (threatensGuide && Close(member.aim, target, 28.0f)) {
                    Actor_SetColorFilter(encounter.guide, 0x4000, 180, 0, 8);
                    if (--encounter.guardHealth == 0) {
                        EndEncounter(play, false);
                        return;
                    }
                }
                Collider_UpdateCylinder(&actor, &member.attack);
                member.attack.dim.pos.x = static_cast<s16>(member.aim.x);
                member.attack.dim.pos.z = static_cast<s16>(member.aim.z);
                CollisionCheck_SetAT(play, &play->colChkCtx, &member.attack.base);
            }
        }
        if (frame >= member.skeleton.endFrame) {
            member.attacking = false;
            member.recovery = 18;
        }
    } else if (member.recovery) {
        --member.recovery;
        Animate(member, pose.idle, true);
    } else if (Close(actor.world.pos, target, 57.0f) && Line(play, actor.world.pos, target, 22.0f)) {
        actor.shape.rot.y = Actor_WorldYawTowardPoint(&actor, &target);
        member.aim = Offset(actor.world.pos, actor.shape.rot.y, 44.0f);
        member.attacking = true;
        member.spentStrike = false;
        Animate(member, pose.strike, false);
        Audio_PlayActorSound2(&actor, pose.windupSound);
    } else {
        const bool moving = Close(target, encounter.origin, 285.0f) && Step(play, actor, target, 3.3f);
        Animate(member, moving ? pose.move : pose.idle, true);
    }
    if (encounter.stage->task != Task::Protect && !member.attacking && !member.recovery &&
        Close(actor.world.pos, target, 77.0f)) {
        member.body.base.acFlags |= AC_HARD;
    } else {
        member.body.base.acFlags &= ~AC_HARD;
    }
    Collider_UpdateCylinder(&actor, &member.body);
    CollisionCheck_SetAC(play, &play->colChkCtx, &member.body.base);
}

void Update(Actor* actor, PlayState* play) {
    if (!encounter.stage || encounter.room != play->roomCtx.curRoom.num || !SameSite(play, *encounter.stage)) return;
    auto& member = *reinterpret_cast<RecruitActor*>(actor);
    const auto role = static_cast<Role>(actor->params);
    const bool courier = role == Role::Guide && encounter.stage->task == Task::Escort &&
                         encounter.stage->model == Model::Zora;
    const Vec3f start = actor->world.pos;
    if (role == Role::Contact) {
        const auto& stage = *encounter.stage;
        Tesseract_OfferRecruitQuestTalk(play, actor, stage.recruit, stage.step, stage.text, false);
    } else if (encounter.active && Tesseract_FieldActive(play)) {
        if (role == Role::Guide)
            UpdateGuide(member, play);
        else
            UpdateOpponent(member, play);
    } else {
        return;
    }
    if (actor->update) {
        SkelAnime_Update(&member.skeleton);
        if (courier) {
            // A blocked step or a wait for the player settles the feet without advancing the stride.
            const float distance = std::hypot(actor->world.pos.x - start.x, actor->world.pos.z - start.z);
            Tesseract_PoseZoraEscort(member.skeleton, member.pose->scale, distance, member.stepPhase, member.stepWeight);
        }
        Actor_SetFocus(actor, member.pose->focus);
    }
}

void Draw(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<RecruitActor*>(actor);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    auto*& opa = play->state.gfxCtx->polyOpa.p;
    if (member.pose->eyes[0]) {
        constexpr u8 blink[] = { 1, 2, 1 };
        const u32 phase = (play->gameplayFrames + 23 * actor->params + 11) % 83;
        const u8 eye = !member.attacking && phase < ARRAY_COUNT(blink) ? blink[phase] : 0;
        gSPSegment(opa++, 0x08, reinterpret_cast<uintptr_t>(member.pose->eyes[eye]));
    } else if (member.pose == &Poses[static_cast<u8>(Model::Poe)]) {
        gSPSegment(opa++, 0x08, reinterpret_cast<uintptr_t>(Gfx_EnvColor(play->state.gfxCtx, 255, 255, 210, 255)));
        gSPSegment(opa++, 0x0A, reinterpret_cast<uintptr_t>(Gfx_EnvColor(play->state.gfxCtx, 255, 85, 0, 255)));
        gSPSegment(opa++, 0x0C, reinterpret_cast<uintptr_t>(D_80116280 + 2));
    }
    if (member.pose->flex) {
        SkelAnime_DrawFlexOpa(play, member.skeleton.skeleton, member.joints, member.skeleton.dListCount, nullptr,
                              nullptr, actor);
    } else {
        SkelAnime_DrawSkeletonOpa(play, &member.skeleton, nullptr, nullptr, actor);
    }
}

Actor* Spawn(PlayState* play, Role role, const Vec3f& point, s16 yaw) {
    if (actorId < 0) {
        ActorDBInit entry = { "Tesseract_DesertRecruit",
                              "Optional recruit encounter",
                              -1,
                              ACTORCAT_NPC,
                              ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY,
                              OBJECT_GAMEPLAY_KEEP,
                              sizeof(RecruitActor),
                              Init,
                              Forget,
                              Update,
                              Draw,
                              nullptr };
        actorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    return Actor_Spawn(&play->actorCtx, play, actorId, point.x, point.y, point.z, 0, yaw, 0, static_cast<s16>(role));
}

bool BuildTrail(PlayState* play, Task task, Vec3f origin, s16 yaw, Vec3f (&points)[3]) {
    const s16 turns[] = { 0, 0x2000, -0x2000, 0x4000, -0x4000, 0x6000, -0x6000, static_cast<s16>(0x8000) };
    const int count = task == Task::Duel || task == Task::TimedDuel ? 1 : ARRAY_COUNT(points);
    for (const s16 turn : turns) {
        const s16 heading = static_cast<s16>(yaw + turn);
        Vec3f from = origin;
        bool usable = true;
        for (int i = 0; i < count; ++i) {
            points[i] = Offset(origin, heading, 55.0f + 45.0f * i);
            points[i] = Offset(points[i], static_cast<s16>(heading + 0x4000), i == 1 ? 26.0f : 0.0f);
            Vec3f middle{ (from.x + points[i].x) * .5f, (from.y + points[i].y) * .5f, (from.z + points[i].z) * .5f };
            if (!Floor(play, points[i]) || !Floor(play, middle) || !Line(play, from, points[i], 16.0f)) {
                usable = false;
                break;
            }
            from = points[i];
        }
        if (usable) return true;
    }
    return false;
}

void Begin(PlayState* play) {
    const Stage& stage = *encounter.stage;
    const Player& player = *GET_PLAYER(play);
    encounter.pending = false;
    if (stage.recruit == TESS_RECRUIT_ARCHERY_ATTENDANT && (player.stateFlags1 & PLAYER_STATE1_ON_HORSE)) {
        encounter.notice = "Dismount before starting the foot match.";
        return;
    }
    encounter.origin = player.actor.world.pos;
    if (HostilesNear(play, encounter.origin) ||
        !BuildTrail(play, stage.task, encounter.origin, player.actor.shape.rot.y, encounter.points)) {
        encounter.notice = "Clear nearby threats and stand on open ground by the marker.";
        return;
    }
    const bool duel = stage.task == Task::Duel || stage.task == Task::TimedDuel;
    Vec3f point = encounter.points[duel ? 0 : 2];
    const s16 yaw = Math_Vec3f_Yaw(&point, &encounter.origin);
    if (duel || stage.task == Task::Protect) {
        encounter.foe = Spawn(play, Role::Foe, point, yaw);
        if (encounter.foe) Tag(encounter.foe, duel ? "Sparring opponent" : "Route attacker", 70);
    }
    if (!duel) {
        encounter.guide = Spawn(play, Role::Guide, encounter.points[0], yaw);
        if (encounter.guide) {
            if (stage.task == Task::Protect) {
                encounter.guide->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
            } else {
                Tag(encounter.guide, "Follow", 63);
            }
        }
    }
    if ((!duel && !encounter.guide) || ((duel || stage.task == Task::Protect) && !encounter.foe)) {
        EndEncounter(play, false);
        return;
    }
    Remove(encounter.contact);
    encounter.guardHealth = 3;
    encounter.point = 0;
    encounter.timer = stage.task == Task::TimedDuel ? 500 : stage.task == Task::Escort ? 350 : 900;
    encounter.active = true;
}

void PlayedSong() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled || gSaveContext.gameMode != GAMEMODE_NORMAL || IS_CUTSCENE_LAYER ||
        play->msgCtx.lastPlayedSong != OCARINA_SONG_SARIAS || Tesseract_RecruitQuestStep(TESS_RECRUIT_SKULL_KID) != 2 ||
        !Permitted(TESS_RECRUIT_SKULL_KID))
        return;
    for (const Stage& stage : Stages) {
        if (stage.task != Task::Song || !SameSite(play, stage)) continue;
        Vec3f place;
        if (SitePosition(play, stage, place) && Close(GET_PLAYER(play)->actor.world.pos, place, 160.0f) &&
            Tesseract_AdvanceRecruitQuest(play, stage.recruit, stage.step))
            encounter.notice = stage.text;
        return;
    }
}

void Tick() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled || gSaveContext.gameMode != GAMEMODE_NORMAL) return;
    if (encounter.stage && (encounter.room != play->roomCtx.curRoom.num || !SameSite(play, *encounter.stage))) {
        ClearEncounter();
    }
    Player* player = GET_PLAYER(play);
    if (!player || player->stateFlags1 & PLAYER_STATE1_DEAD) {
        ClearEncounter();
        return;
    }
    if (encounter.active) {
        if (encounter.stage->recruit == TESS_RECRUIT_ARCHERY_ATTENDANT &&
            (player->stateFlags1 & PLAYER_STATE1_ON_HORSE)) {
            EndEncounter(play, false);
            return;
        }
        if (!Tesseract_FieldActive(play)) return;
        const Task task = encounter.stage->task;
        const bool expectFoe = task == Task::Duel || task == Task::TimedDuel || task == Task::Protect;
        const bool expectGuide = task == Task::Trail || task == Task::Escort || task == Task::Protect;
        if (!--encounter.timer || !Close(player->actor.world.pos, encounter.origin, 330.0f) ||
            (expectGuide && !encounter.guide) || (expectFoe && !encounter.foe))
            EndEncounter(play, false);
        return;
    }
    if (!Tesseract_CanInteractRecruitQuest(play)) return;
    if (encounter.notice && Tesseract_ShowRecruitQuestText(play, encounter.notice)) {
        encounter.notice = nullptr;
        return;
    }
    if (encounter.pending) {
        if (!encounter.stage || !encounter.contact || !encounter.contact->update ||
            Tesseract_RecruitQuestStep(encounter.stage->recruit) != encounter.stage->step) {
            ClearEncounter();
            return;
        }
        Begin(play);
        return;
    }
    if (encounter.contact && Close(player->actor.world.pos, encounter.contact->world.pos, 170.0f)) return;
    if (encounter.contact) ClearEncounter();
    for (const Stage& stage : Stages) {
        if (!SameSite(play, stage) || !Permitted(stage.recruit)) continue;
        const u8 step = Tesseract_RecruitQuestStep(stage.recruit);
        const bool discover = step == TESS_RECRUIT_QUEST_HIDDEN && stage.step == 1;
        const bool repeat = step == TESS_RECRUIT_QUEST_COMPLETE && stage.task == Task::Report;
        if (!discover && !repeat && step != stage.step) continue;
        if (stage.task == Task::Song) continue;
        if (stage.task == Task::Archery && HIGH_SCORE(HS_HBA) < 1600) continue;
        Vec3f point;
        if (!SitePosition(play, stage, point) || !Close(player->actor.world.pos, point, 155.0f)) continue;
        if (discover || repeat || stage.task == Task::Report || stage.task == Task::Notice ||
            stage.task == Task::Archery || stage.task == Task::Scarecrow) {
            const char* dialogue = repeat ? "I'm ready when your party needs me." : stage.text;
            Tesseract_SpawnRecruitQuestSign(play, stage.recruit, step, point,
                                            static_cast<s16>(player->actor.shape.rot.y + 0x8000), dialogue, !repeat);
        } else if (!encounter.contact && !HostilesNear(play, point)) {
            encounter.stage = &stage;
            encounter.room = play->roomCtx.curRoom.num;
            encounter.contact = Spawn(play, Role::Contact, point, static_cast<s16>(player->actor.shape.rot.y + 0x8000));
            if (encounter.contact)
                Tag(encounter.contact, stage.label, 66);
            else
                ClearEncounter();
        }
    }
}

} // namespace

// OPEN_DISPS declares the interpolation hooks at block scope. Keep their global C linkage.
static void DrawDesertRecruitStatus() {
    PlayState* play = gPlayState;
    if (!encounter.active || !Tesseract_FieldActive(play)) return;
    const Task task = encounter.stage->task;
    if (task != Task::TimedDuel && task != Task::Escort && task != Task::Protect) return;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx* start = POLY_OPA_DISP;
    Gfx* list = Graph_GfxPlusOne(start);
    gSPDisplayList(OVERLAY_DISP++, list);
    GfxPrint printer;
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, list);
    GfxPrint_SetColor(&printer, 255, 224, 164, 255);
    if (task == Task::Protect) {
        GfxPrint_SetPosPx(&printer, 84, 65);
        GfxPrint_Printf(&printer, "Protect - Guard %u/3", static_cast<unsigned>(encounter.guardHealth));
    } else {
        const unsigned seconds = (encounter.timer + 19) / 20;
        GfxPrint_SetPosPx(&printer, seconds < 10 ? 132 : 128, 65);
        GfxPrint_Printf(&printer, "Time %us", seconds);
    }
    list = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
    gSPEndDisplayList(list++);
    Graph_BranchDlist(start, list);
    POLY_OPA_DISP = list;
    CLOSE_DISPS(play->state.gfxCtx);
}

namespace {
void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnOcarinaSongAction>(PlayedSong);
    gi->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(DrawDesertRecruitStatus);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { encounter = {}; });
}
static RegisterShipInitFunc registerRecruitment(Register);

} // namespace

extern "C" void Tesseract_AcceptRecruitEncounter(PlayState* play, Actor* contact, u8 recruit, u8 step) {
    const Stage* stage = encounter.stage;
    if (!play || !contact || encounter.contact != contact || !contact->update || !stage || encounter.active ||
        stage->recruit != recruit || stage->step != step || Tesseract_RecruitQuestStep(recruit) != step ||
        encounter.room != play->roomCtx.curRoom.num || !SameSite(play, *stage)) return;
    // Begin on the first free update after the player confirms this encounter's instructions.
    encounter.pending = true;
}

extern "C" Actor* Tesseract_RecruitEncounterFoe(PlayState* play, bool protectOnly) {
    Actor* foe = encounter.foe;
    const Stage* stage = encounter.stage;
    if (!play || play != gPlayState || !gSaveContext.ship.tesseractEnabled || !encounter.active || !stage || !foe ||
        (protectOnly && stage->task != Task::Protect) || encounter.room != play->roomCtx.curRoom.num ||
        !SameSite(play, *stage) || Tesseract_RecruitQuestStep(stage->recruit) != stage->step ||
        foe->id != actorId || foe->params != static_cast<s16>(Role::Foe) || foe->room != encounter.room ||
        foe->init || !foe->update || !foe->colChkInfo.health ||
        !CHECK_FLAG_ALL(foe->flags, ACTOR_FLAG_HOSTILE | ACTOR_FLAG_ATTENTION_ENABLED)) {
        return nullptr;
    }
    return foe;
}

extern "C" bool Tesseract_RecruitFoeWindingUp(const Actor* actor) {
    if (!actor || actor != Tesseract_RecruitEncounterFoe(gPlayState, true)) return false;
    const auto& foe = *reinterpret_cast<const RecruitActor*>(actor);
    return foe.attacking && !foe.spentStrike;
}
