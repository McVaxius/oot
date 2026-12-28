#include "Story.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ShipInit.hpp"
#include "soh/frame_interpolation.h"
#include <cmath>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "overlays/actors/ovl_En_Diving_Game/z_en_diving_game.h"
#include "overlays/actors/ovl_En_Go2/z_en_go2.h"
extern PlayState* gPlayState;
void Player_Action_Roll(Player* player, PlayState* play);
}

bool OTRfunc_800982FC(ObjectContext* objectCtx, s32 bankIndex, s16 objectId);

namespace {
constexpr u8 Son = TESS_RECRUIT_DARUNIAS_SON;
constexpr u8 Roller = TESS_RECRUIT_ROLLING_GORON;
constexpr u8 Smith = TESS_RECRUIT_MEDIGORON;
constexpr u8 Diver = TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR;
constexpr u8 Merchant = TESS_RECRUIT_ZORA_SHOPKEEPER;
constexpr u8 King = TESS_RECRUIT_KING_ZORA;
constexpr u8 First = TESS_RECRUIT_QUEST_HIDDEN;
constexpr u8 Joined = TESS_RECRUIT_QUEST_COMPLETE;

struct Place {
    s16 scene;
    s8 room;
    Vec3f pos;
    s16 yaw;
};

// Contact points are offset from stock NPCs, paths and entrances so their original interactions remain available.
constexpr Place SonBoard{ SCENE_GORON_CITY, 3, { 300, 397, -414 }, 0 };
constexpr Place RollerBoard{ SCENE_GORON_CITY, 3, { 520, 399, 438 }, -0x4000 };
constexpr Place SmithBoard{ SCENE_GORON_CITY, 2, { -840, 400, 1280 }, 0x4000 };
constexpr Place DiverBoard{ SCENE_ZORAS_DOMAIN, 0, { -212, 857, -1075 }, -0x4000 };
constexpr Place DiverPoolBoard{ SCENE_ZORAS_DOMAIN, 1, { -212, 857, -1075 }, -0x4000 };
constexpr Place MerchantBoard{ SCENE_ZORA_SHOP, 0, { -67, 0, -88 }, 0 };
constexpr Place KingBoard{ SCENE_ZORAS_DOMAIN, 0, { 610, 996, -1900 }, 0 };
constexpr Place OreFace{ SCENE_DEATH_MOUNTAIN_TRAIL, 0, { -1550, 681, -670 }, 0x4000 };
constexpr Place Cargo{ SCENE_ZORAS_RIVER, 0, { -700, 100, -301 }, 0 };
constexpr Place CargoDestination{ SCENE_ZORAS_RIVER, 0, { -545, 100, -170 }, 0 };
constexpr Place SupplyPoint{ SCENE_ZORAS_DOMAIN, 0, { 559, 996, -2270 }, 0 };

constexpr Vec3f SonCircuit[] = { { 300, 396, -525 }, { 300, 397, -630 }, { 300, 399, -735 } };
constexpr Vec3f RollerCircuit[] = { { 506, 399, 525 }, { 451, 400, 305 }, { 472, 397, 109 } };
constexpr u32 RollerLimit = 20 * 25;

struct Course {
    u8 checkpoint;
    u32 started;
};
Course sonCourse{}, rollerCourse{};
s16 markerId = -1;
Actor* checkpoints[2]{};
Actor* supplyCrate;
u8 cargoCheckpoint;

struct Defense {
    u8 recruit;
    u8 step;
    Place place;
    Vec3f enemyHome;
    const char* hint;
};

constexpr Defense SonDefense{ Son, 3, { SCENE_DEATH_MOUNTAIN_TRAIL, 0, { -2010, 367, 1012 }, 0 },
                              { -1993, 368, 1012 }, "Raise your shield near the trail Tektite, then defeat it." };
constexpr Defense RollerDefense{ Roller, 3, { SCENE_DEATH_MOUNTAIN_TRAIL, 0, { -2015, 257, 1960 }, 0 },
                                 { -2012, 258, 1953 }, "Defeat the Tektite on the lower return path." };
constexpr Defense SmithDefense{ Smith, 4, { SCENE_DEATH_MOUNTAIN_TRAIL, 0, { -2015, 414, 662 }, 0 },
                                { -1996, 414, 683 }, "Defeat the Tektite along the quarry approach." };
constexpr Defense SmithAdultDefense{ Smith, 4, { SCENE_DEATH_MOUNTAIN_TRAIL, 0, { -2015, 257, 1922 }, 0 },
                                     { -1798, 245, 1922 }, "Defeat the Tektite on the lower quarry path." };
constexpr Defense KingDefense{ King, 3, { SCENE_LAKE_HYLIA, 0, { -2850, -1033, 3027 }, 0 },
                               { -2842, -1032, 2954 }, "Defeat the blue Tektite on the western lakeshore." };

struct DefenseAttempt {
    const Defense* objective;
    Actor* target;
    bool guarded;
};
DefenseAttempt defenses[4]{};

bool In(const PlayState* play, const Place& place) {
    return play->sceneNum == place.scene && play->roomCtx.curRoom.num == place.room;
}

bool Near(const Vec3f& a, const Vec3f& b, float distance, float height = 45.0f) {
    const float x = a.x - b.x;
    const float z = a.z - b.z;
    return x * x + z * z <= distance * distance && std::fabs(a.y - b.y) < height;
}

Actor* FindNpc(PlayState* play, s16 id, int subtype = -1) {
    for (Actor* actor = play->actorCtx.actorLists[ACTORCAT_NPC].head; actor; actor = actor->next) {
        if (actor->id == id && actor->update && (subtype < 0 || (actor->params & 0x1F) == subtype)) return actor;
    }
    return nullptr;
}

void Board(PlayState* play, u8 recruit, u8 step, const Place& place, const char* text, bool advance) {
    if (In(play, place)) {
        Tesseract_SpawnRecruitQuestSign(play, recruit, step, place.pos, place.yaw, text, advance);
    }
}

void Progress(PlayState* play, u8 recruit, u8 step, const char* text) {
    if (Tesseract_AdvanceRecruitQuest(play, recruit, step)) {
        Sfx_PlaySfxCentered(NA_SE_SY_CORRECT_CHIME);
        Notification::Emit({ .message = text, .fitMessage = true });
    }
}

void CheckpointInit(Actor* actor, PlayState*) {
    Actor_SetScale(actor, 0.025f);
    Actor_SetFocus(actor, 24.0f);
    constexpr const char* labels[] = { "Roll here 1/3", "Roll here 2/3", "Roll here 3/3",
                                      "Checkpoint 1/3", "Checkpoint 2/3", "Checkpoint 3/3" };
    NameTag_RegisterForActorWithOptions(actor, labels[actor->params],
                                         { "TesseractMountainCheckpoint", 24, { 255, 219, 125, 255 }, false, true });
}

void CheckpointUpdate(Actor* actor, PlayState* play) {
    actor->shape.rot.y += 0x200;
    actor->world.pos.y = actor->home.pos.y + 10.0f + 5.0f * Math_SinS(play->gameplayFrames * 0x600);
}

} // namespace

static void DrawMountainCheckpoint(Actor* actor, PlayState* play) {
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x08, (uintptr_t)(actor->params < 3 ? gRupeeOrangeTex : gRupeeSilverTex));
    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPDisplayList(POLY_OPA_DISP++, (Gfx*)gRupeeDL);
    CLOSE_DISPS(play->state.gfxCtx);
}

namespace {
void ClearCheckpoint(Actor*& marker) {
    if (Actor* actor = marker) {
        marker = nullptr;
        Actor_Kill(actor);
    }
}

void MarkCheckpoint(PlayState* play, Actor*& marker, const Vec3f& position, u8 number) {
    if (marker && marker->params == number) return;
    ClearCheckpoint(marker);
    if (markerId < 0) {
        ActorDBInit entry = { "Tesseract_Mountain_Checkpoint", "Tesseract mountain checkpoint", -1, ACTORCAT_PROP,
                              ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(Actor),
                              CheckpointInit, nullptr, CheckpointUpdate, DrawMountainCheckpoint, nullptr };
        markerId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    marker = Actor_Spawn(&play->actorCtx, play, markerId, position.x, position.y, position.z, 0, 0, 0, number);
}

void RunCourse(PlayState* play, u8 recruit, u8 step, const Place& board, Course& course, Actor*& marker,
               const Vec3f (&points)[3], bool roll) {
    if (!In(play, board) || step != 2) {
        course = {};
        ClearCheckpoint(marker);
        return;
    }
    if (!roll && course.checkpoint && play->gameplayFrames - course.started >= RollerLimit) {
        course = {};
        Sfx_PlaySfxCentered(NA_SE_SY_ERROR);
        Notification::Emit({ .message = "Time ran out. Return to the first silver marker to try again.",
                             .fitMessage = true });
    }
    const auto& point = points[course.checkpoint];
    MarkCheckpoint(play, marker, point, course.checkpoint + (roll ? 0 : 3));
    auto* player = GET_PLAYER(play);
    if (!Near(player->actor.world.pos, point, 35.0f) ||
        (roll && (player->actionFunc != Player_Action_Roll || !player->av1.actionVar1 || player->av2.bonked))) return;
    if (course.checkpoint == 0) course.started = play->gameplayFrames;
    ClearCheckpoint(marker);
    if (++course.checkpoint < 3) {
        Sfx_PlaySfxCentered(NA_SE_SY_CORRECT_CHIME);
        return;
    }
    course = {};
    Progress(play, recruit, 2, roll ? "Training rolls complete. Raise your shield near a Tektite below the mountain,"
                                     " then defeat it."
                                   : "Course complete. Clear the Tektite from the lower Death Mountain Trail.");
}

void WatchDefense(PlayState* play, const Defense& defense, bool eligible, DefenseAttempt& attempt) {
    if (!eligible || !In(play, defense.place) || Tesseract_RecruitQuestStep(defense.recruit) != defense.step) {
        attempt = {};
        return;
    }
    const auto* player = GET_PLAYER(play);
    if (!attempt.target && Near(player->actor.world.pos, defense.place.pos, 220.0f, 100.0f)) {
        for (Actor* actor = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; actor; actor = actor->next) {
            if (actor->id != ACTOR_EN_TITE || !actor->update || !actor->colChkInfo.health ||
                !Near(actor->home.pos, defense.enemyHome, 18.0f, 18.0f)) continue;
            attempt = { &defense, actor, false };
            NameTag_RegisterForActorWithOptions(actor, "Recruitment objective",
                                                 { "TesseractMountainDefense", 32, { 255, 219, 125, 255 }, false, true });
            break;
        }
    }
    if (attempt.target && defense.recruit == Son && (player->stateFlags1 & PLAYER_STATE1_SHIELDING) &&
        Near(player->actor.world.pos, attempt.target->world.pos, 110.0f)) {
        attempt.guarded = true;
    }
}

void Defeated(void* defeated) {
    auto* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled || !GET_PLAYER(play)) return;
    for (auto& attempt : defenses) {
        if (!attempt.target || defeated != attempt.target) continue;
        const auto& defense = *attempt.objective;
        const bool inRange = Near(GET_PLAYER(play)->actor.world.pos, attempt.target->world.pos, 235.0f, 100.0f);
        const bool trained = defense.recruit != Son || attempt.guarded;
        attempt = {};
        if (In(play, defense.place) && inRange && trained) {
            Progress(play, defense.recruit, defense.step,
                     defense.recruit == Smith ? "Quarry test complete. Report to the smith in Goron City."
                     : defense.recruit == King ? "The supply route is clear. Report to the throne in Zora's Domain."
                     : "The trail is safe. Report back at the training board in Goron City.");
        } else if (defense.recruit == Son && !trained) {
            Notification::Emit({ .message = "Guard near a live Tektite before defeating it. Leave and return to retry.",
                                 .fitMessage = true });
        }
    }
}

void ForgetActor(void* gone) {
    for (Actor*& marker : checkpoints) {
        if (marker == gone) marker = nullptr;
    }
    if (supplyCrate == gone) {
        supplyCrate = nullptr;
        cargoCheckpoint = 0;
    }
    for (auto& attempt : defenses) {
        if (attempt.target == gone) attempt = {};
    }
}

void Mountain(PlayState* play) {
    const bool freeMountain = Flags_GetEventChkInf(EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP);
    const u8 son = Tesseract_RecruitQuestStep(Son);
    const u8 roller = Tesseract_RecruitQuestStep(Roller);
    const u8 smith = Tesseract_RecruitQuestStep(Smith);
    if (LINK_IS_ADULT && freeMountain) {
        if (son == First || son == 1) {
            Board(play, Son, son, SonBoard,
                  son == First ? "The young defender left a training notice. Read it again to take the course."
                               : "Roll through the three amber markers on this ledge. Then test your guard on the trail.",
                  true);
        } else if (son == 4 || son == Joined) {
            Board(play, Son, son, SonBoard,
                  son == 4 ? "Your training partner saw your defense and offers to guard your party."
                           : "Keep your shield ready as you finish a roll.", son == 4);
        }
        Board(play, Son, 3, SonBoard,
              "Test your guard against the Tektite on the trail below the cavern. Raise your shield near it, then win.",
              false);
    }
    RunCourse(play, Son, LINK_IS_ADULT && freeMountain ? son : First, SonBoard, sonCourse, checkpoints[0], SonCircuit, true);
    WatchDefense(play, SonDefense, LINK_IS_ADULT && freeMountain, defenses[0]);

    if (!LINK_IS_ADULT && (roller != First || (In(play, RollerBoard) &&
        (FindNpc(play, ACTOR_EN_GO2, GORON_CITY_ROLLING_BIG) || Flags_GetInfTable(INFTABLE_11E))))) {
        if (roller == First || roller == 1) {
            Board(play, Roller, roller, RollerBoard,
                  roller == First ? "A rider posted a challenge above the city. Read it again to accept."
                                  : "Pass the three silver markers in order. The 25-second course starts at the first.",
                  true);
        } else if (roller == 3 || roller == 4 || roller == Joined) {
            Board(play, Roller, roller, RollerBoard,
                  roller == 3 ? RollerDefense.hint : roller == 4 ? "The course host offers to join your party."
                                                                 : "Keep moving between the course markers.",
                  roller == 4);
        }
    }
    RunCourse(play, Roller, !LINK_IS_ADULT ? roller : First, RollerBoard, rollerCourse, checkpoints[1], RollerCircuit, false);
    WatchDefense(play, RollerDefense, !LINK_IS_ADULT, defenses[1]);

    if (smith == First && In(play, SmithBoard) && FindNpc(play, ACTOR_EN_GM)) {
        Board(play, Smith, smith, SmithBoard, "The smith needs test ore. Read again to take his quarry request.", true);
    } else if (smith == 1) {
        Board(play, Smith, smith, SmithBoard, "Bring a sample from the marked quarry by Dodongo's Cavern.", true);
    } else if (smith == 2) {
        Board(play, Smith, smith, OreFace, "Take the loose ore sample back to the smith in Goron City.", true);
    } else if (smith == 3) {
        Board(play, Smith, smith, SmithBoard,
              "Deliver the test ore. The smith needs the quarry path clear while he works.", true);
    } else if (smith == 4) {
        Board(play, Smith, smith, SmithBoard,
              "Drive off the Tektite on the Death Mountain Trail quarry approach, then report here.", false);
    } else if (smith == 5 || smith == Joined) {
        Board(play, Smith, smith, SmithBoard,
              smith == 5 ? "The ore passed the test. Your contact offers to join you."
                         : "A sound blade starts with a good sample.", smith == 5);
    }
    WatchDefense(play, LINK_IS_ADULT ? SmithAdultDefense : SmithDefense, true, defenses[2]);
}

void ObserveDive(void* updated) {
    auto* actor = static_cast<Actor*>(updated);
    auto* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled || LINK_IS_ADULT || play->sceneNum != SCENE_ZORAS_DOMAIN ||
        actor->id != ACTOR_EN_DIVING_GAME || Tesseract_RecruitQuestStep(Diver) != 2) return;
    const auto* dive = reinterpret_cast<EnDivingGame*>(actor);
    // The stock game sets this result only after all ten phase-two rupees are collected in time.
    if (dive->phase == ENDIVINGGAME_PHASE_ENDED && actor->textId == 0x405D &&
        Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_SILVER_SCALE)) {
        Tesseract_AdvanceRecruitQuest(play, Diver, 2);
    }
}

void ClearCrate() {
    if (Actor* crate = supplyCrate) {
        supplyCrate = nullptr;
        Actor_Kill(crate);
    }
    cargoCheckpoint = 0;
}

void CarryCargo(PlayState* play, u8 step) {
    auto* player = GET_PLAYER(play);
    if (!In(play, Cargo) || step != 3) {
        if (supplyCrate && player->heldActor != supplyCrate) ClearCrate();
        return;
    }
    if (!supplyCrate && Near(player->actor.world.pos, Cargo.pos, 220.0f)) {
        // The vanilla small crate uses this object bank and supports carrying, placement and breakage.
        const s32 bank = Object_GetIndex(&play->objectCtx, OBJECT_GAMEPLAY_DANGEON_KEEP);
        if (bank < 0) {
            auto& objects = play->objectCtx;
            if (play->roomCtx.prevRoom.num >= 0 || objects.num >= OBJECT_EXCHANGE_BANK_MAX - 1) return;
            // Queue a replaceable room bank through the port's object loader.
            OTRfunc_800982FC(&objects, objects.num, OBJECT_GAMEPLAY_DANGEON_KEEP);
            ++objects.num;
        } else if (Object_IsLoaded(&play->objectCtx, bank)) {
            supplyCrate = Actor_Spawn(&play->actorCtx, play, ACTOR_OBJ_KIBAKO, Cargo.pos.x, Cargo.pos.y, Cargo.pos.z,
                                      0, 0, 0, 0x1F);
            if (supplyCrate) {
                NameTag_RegisterForActorWithOptions(supplyCrate, "Zora shop shipment",
                                                     { "TesseractRiverCargo", 34, { 255, 219, 125, 255 }, false, true });
            }
        }
    }
    if (!supplyCrate) return;
    if (player->heldActor == supplyCrate && (player->stateFlags1 & PLAYER_STATE1_CARRYING_ACTOR)) {
        if (Near(player->actor.world.pos, { -621, 100, -252 }, 42.0f)) cargoCheckpoint = 1;
        return;
    }
    if (cargoCheckpoint && !supplyCrate->parent && std::fabs(supplyCrate->speedXZ) < 0.1f &&
        Near(supplyCrate->world.pos, CargoDestination.pos, 45.0f, 20.0f)) {
        ClearCrate();
        Progress(play, Merchant, 3, "The shipment is ready for the shop. Report to the shopkeeper in Zora's Domain.");
    }
}

void Water(PlayState* play) {
    const u8 diver = Tesseract_RecruitQuestStep(Diver);
    if (!LINK_IS_ADULT) {
        const Place& board = In(play, DiverPoolBoard) ? DiverPoolBoard : DiverBoard;
        if (diver == First && In(play, board) && FindNpc(play, ACTOR_EN_DIVING_GAME)) {
            Board(play, Diver, diver, board, "The waterfall instructor has an expanded challenge. Read again to accept.", true);
        } else if (diver == 1 || diver == 2) {
            Board(play, Diver, diver, board,
                  "Beat the waterfall's ten-rupee dive. Win the first round and claim its prize if you still need it.",
                  diver == 1);
        } else if (diver == 3 || diver == Joined) {
            Board(play, Diver, diver, board,
                  diver == 3 ? "Your contact at the waterfall offers to travel with you."
                             : "Dive straight down when the bell rings.", diver == 3);
        }
    }

    const u8 merchant = Tesseract_RecruitQuestStep(Merchant);
    if (!LINK_IS_ADULT) {
        if (merchant == First && In(play, MerchantBoard) && FindNpc(play, ACTOR_EN_OSSAN, 7)) {
            Board(play, Merchant, merchant, MerchantBoard,
                  "The shop is missing a shipment from the bean seller's bank. Read again to help.", true);
        } else if (merchant == 1) {
            Board(play, Merchant, merchant, MerchantBoard, "Look near the bean seller on Zora's River.", true);
        } else if (merchant == 2) {
            Board(play, Merchant, merchant, Cargo, "Found the shipment. Put it down at the marked bend along this bank.", true);
        } else if (merchant == 3) {
            Board(play, Merchant, merchant, CargoDestination,
                  "Set down the crate here. Carry it past the bend between this board and the bean seller first.", false);
        } else if (merchant == 4 || merchant == Joined) {
            Board(play, Merchant, merchant, MerchantBoard,
                  merchant == 4 ? "Your contact thanks you for saving the shipment and offers to travel with you."
                                : "A recovered shipment means a stocked shelf.", merchant == 4);
        }
    }
    CarryCargo(play, LINK_IS_ADULT ? First : merchant);

    const u8 king = Tesseract_RecruitQuestStep(King);
    Actor* kingActor = LINK_IS_ADULT && In(play, KingBoard) ? FindNpc(play, ACTOR_EN_KZ) : nullptr;
    const bool icePresent = kingActor && kingActor->child && kingActor->child->id == ACTOR_BG_ICE_SHELTER &&
                            kingActor->child->update;
    if (kingActor && Flags_GetInfTable(INFTABLE_138) && !icePresent) {
        if (king == First) {
            Board(play, King, king, KingBoard, "A thawed royal court has posted a supply request. Read again to help.", true);
        } else if (king == 1) {
            Board(play, King, king, KingBoard, "Read the dispatch farther up the path to Zora's Fountain.", true);
        } else if (king == 2) {
            Board(play, King, king, SupplyPoint,
                  "The dispatch points to Lake Hylia. Clear the blue Tektite at the western lakeshore supply landing.", true);
        } else if (king == 3) {
            Board(play, King, king, KingBoard, KingDefense.hint, false);
        } else if (king == 4 || king == Joined) {
            Board(play, King, king, KingBoard,
                  king == 4 ? "The court confirms the supply route is safe. An ally offers to join your party."
                            : "Keep the recovery route open for the rest of the domain.", king == 4);
        }
    }
    WatchDefense(play, KingDefense, LINK_IS_ADULT, defenses[3]);
}

void UpdateRoutes() {
    auto* play = gPlayState;
    if (!Tesseract_CanInteractRecruitQuest(play) || !GET_PLAYER(play)) return;
    Mountain(play);
    Water(play);
}

void EndRoutes() {
    sonCourse = {};
    rollerCourse = {};
    checkpoints[0] = checkpoints[1] = nullptr;
    supplyCrate = nullptr;
    cargoCheckpoint = 0;
    for (auto& attempt : defenses) attempt = {};
}

void Register() {
    auto* hooks = GameInteractor::Instance;
    hooks->RegisterGameHook<GameInteractor::OnPlayerUpdate>(UpdateRoutes);
    hooks->RegisterGameHookForID<GameInteractor::OnActorUpdate>(ACTOR_EN_DIVING_GAME, ObserveDive);
    hooks->RegisterGameHookForID<GameInteractor::OnEnemyDefeat>(ACTOR_EN_TITE, Defeated);
    hooks->RegisterGameHook<GameInteractor::OnActorKill>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnActorDestroy>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnPlayDestroy>(EndRoutes);
}
static RegisterShipInitFunc init(Register);
} // namespace
