#include "Saria.h"
#include "Darunia.h"

#include <cmath>
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "global.h"
#include "objects/object_gi_bow/object_gi_bow.h"
#include "objects/object_sa/object_sa.h"
#include "src/overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
void EnTest_SlashDown(EnTest* stalfos, PlayState* play);
extern PlayState* gPlayState;
}

namespace {

constexpr int LowerStalfosRoom = 6;
// Both fights share a room. Lower-floor actors stand at 467, upper-floor actors at 827.
constexpr float FloorBoundary = 650.0f;
constexpr float LowestSafeFloor = 440.0f;
constexpr float BowRange = 450.0f;
constexpr int ArrowCooldown = 28;

enum class Order { Auto, Focus, Regroup };
enum class Pose { Wait, Run, Aim };

struct Saria {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[17];
    Vec3s morph[17];
    Actor* target;
    Order order;
    Pose pose;
    const char* label;
    const char* commandLabel;
    int windup;
    int cooldown;
    int commandTicks;
    bool interrupt;
    u16 claimedButtons;
};

Saria* companion = nullptr;
s16 actorId = -1;

} // namespace

bool Tesseract_InPilotRoom(PlayState* play) {
    return play && play == gPlayState && gSaveContext.ship.tesseractEnabled &&
           gSaveContext.ship.quest.id == QUEST_NORMAL && play->sceneNum == SCENE_FOREST_TEMPLE &&
           play->roomCtx.curRoom.num == LowerStalfosRoom && !ResourceMgr_IsGameMasterQuest();
}

namespace {

void SetPose(Saria& saria, Pose pose) {
    if (saria.pose == pose) {
        return;
    }
    saria.pose = pose;
    if (pose == Pose::Aim) {
        Animation_MorphToPlayOnce(&saria.skeleton, (AnimationHeader*)gSariaExtendRightArmAnim, -2.0f);
    } else {
        const char* anim = pose == Pose::Run ? gSariaRunAnim : gSariaWaitArmsToSideAnim;
        Animation_MorphToLoop(&saria.skeleton, (AnimationHeader*)anim, -3.0f);
    }
}

void CancelShot(Saria& saria) {
    saria.target = nullptr;
    saria.windup = 0;
    saria.interrupt = false;
}

Vec3f Muzzle(const Saria& saria) {
    Vec3f pos = saria.actor.world.pos;
    pos.y += 29.0f;
    pos.x += 9.0f * Math_SinS(saria.actor.shape.rot.y);
    pos.z += 9.0f * Math_CosS(saria.actor.shape.rot.y);
    return pos;
}

bool CanShoot(PlayState* play, Saria& saria, Actor* enemy) {
    if (!Tesseract_SariaCanTarget(play, enemy)) {
        return false;
    }
    Vec3f start = Muzzle(saria);
    if (Math_Vec3f_DistXYZ(&start, &enemy->focus.pos) > BowRange) {
        return false;
    }
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &start, &enemy->focus.pos, &hit, &poly, true, true, true, true,
                                       &bgId);
}

bool IsWindingUp(Actor* enemy) {
    auto* stalfos = reinterpret_cast<EnTest*>(enemy);
    return stalfos->actionFunc == EnTest_SlashDown && stalfos->skelAnime.curFrame < 7.0f;
}

Actor* ChooseTarget(PlayState* play, Saria& saria, Actor* lockOn) {
    if (saria.order == Order::Focus) {
        return CanShoot(play, saria, lockOn) ? lockOn : nullptr;
    }
    Actor* best = nullptr;
    int bestRank = 5;
    float bestDistance = BowRange + 1.0f;
    for (Actor* enemy = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; enemy; enemy = enemy->next) {
        if (!CanShoot(play, saria, enemy)) {
            continue;
        }
        int rank = 4;
        if (IsWindingUp(enemy)) {
            rank = 0;
        } else if (Tesseract_DaruniaOpenedGuard(enemy)) {
            rank = 1;
        } else if (enemy == lockOn) {
            rank = 2;
        } else if (enemy == saria.target) {
            rank = 3;
        }
        float distance = Actor_WorldDistXZToActor(&saria.actor, enemy);
        if (rank < bestRank || (rank == bestRank && distance < bestDistance)) {
            best = enemy;
            bestRank = rank;
            bestDistance = distance;
        }
    }
    return best;
}

} // namespace

// Both companions check the next foot placement. The upper arena and hole between floors are outside the pilot.
bool Tesseract_PilotStep(PlayState* play, Actor& actor, Vec3f point) {
    Vec3f from = actor.world.pos;
    from.y += 18.0f;
    point.y = from.y;
    CollisionPoly* poly;
    Vec3f hit;
    s32 bgId;
    if (BgCheck_EntityLineTest1(&play->colCtx, &from, &point, &hit, &poly, true, false, false, false, &bgId)) {
        return false;
    }
    float floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bgId, &point);
    if (floor < LowestSafeFloor || std::fabs(floor - actor.world.pos.y) > 18.0f) {
        return false;
    }
    point.y = floor;
    actor.world.pos = point;
    return true;
}

namespace {

bool Follow(PlayState* play, Saria& saria, Player* player) {
    Vec3f anchor = player->actor.world.pos;
    s16 angle = player->actor.shape.rot.y - 0x5000;
    float distance = saria.order == Order::Regroup ? 36.0f : 67.0f;
    anchor.x += Math_SinS(angle) * distance;
    anchor.z += Math_CosS(angle) * distance;
    const Vec3f& pos = saria.actor.world.pos;
    float separation = Math_Vec3f_DistXZ(&saria.actor.world.pos, &anchor);
    if (separation < 9.0f) {
        return false;
    }
    float step = separation > 90.0f ? 6.0f : 3.5f;
    Vec3f next = { pos.x + (anchor.x - pos.x) * step / separation, pos.y,
                   pos.z + (anchor.z - pos.z) * step / separation };
    s16 yaw = Math_Vec3f_Yaw(&saria.actor.world.pos, &anchor);
    if (!Tesseract_PilotStep(play, saria.actor, next)) {
        // A distant companion may regroup at Link's last grounded position in this supported room.
        if (saria.actor.xzDistToPlayer > 180.0f && (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
            saria.actor.world.pos = player->actor.world.pos;
        }
        return false;
    }
    Math_SmoothStepToS(&saria.actor.shape.rot.y, yaw, 2, 0x2000, 0x80);
    return true;
}

void Update(Actor* actor, PlayState* play) {
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    if (!Tesseract_InPilotRoom(play)) {
        Actor_Kill(actor);
        return;
    }
    if (!Tesseract_SariaCombatActive(play)) {
        CancelShot(saria);
        saria.label = nullptr;
        return;
    }
    Player* player = GET_PLAYER(play);
    Actor* chosen = saria.order == Order::Regroup ? nullptr : ChooseTarget(play, saria, player->focusActor);
    if (chosen != saria.target) {
        CancelShot(saria);
        saria.target = chosen;
    }
    if (saria.cooldown > 0) {
        --saria.cooldown;
    }
    bool walking = false;
    if (saria.windup == 0) {
        walking = Follow(play, saria, player);
    }
    if (chosen && saria.cooldown == 0) {
        actor->shape.rot.y = Actor_WorldYawTowardPoint(actor, &chosen->focus.pos);
        bool interrupt = IsWindingUp(chosen);
        if (saria.interrupt && !interrupt) {
            saria.windup = 0;
        }
        if (saria.windup == 0 || (interrupt && !saria.interrupt)) {
            saria.interrupt = interrupt;
            saria.windup = (interrupt || Tesseract_DaruniaOpenedGuard(chosen)) ? 3 : 9;
        }
        SetPose(saria, Pose::Aim);
        if (--saria.windup == 0) {
            if (CanShoot(play, saria, chosen)) {
                Vec3f start = Muzzle(saria);
                Actor* arrow = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_ARROW, start.x, start.y, start.z,
                                           Math_Vec3f_Pitch(&start, &chosen->focus.pos),
                                           Math_Vec3f_Yaw(&start, &chosen->focus.pos), 0, ARROW_SARIA);
                if (arrow) {
                    saria.cooldown = ArrowCooldown;
                }
            }
            saria.interrupt = false;
        }
    } else {
        SetPose(saria, walking ? Pose::Run : Pose::Wait);
    }
    if (saria.commandTicks > 0) {
        saria.label = saria.commandLabel;
    } else if (saria.order == Order::Regroup) {
        saria.label = "Saria: Regroup";
    } else if (saria.order == Order::Focus && !chosen) {
        saria.label = "Saria: No clear target";
    } else if (saria.windup > 0) {
        saria.label = saria.interrupt ? "Saria: Interrupt!" :
                      Tesseract_DaruniaOpenedGuard(chosen) ? "Saria: Cover shot" : "Saria: Taking aim";
    } else if (saria.cooldown > ArrowCooldown - 8) {
        saria.label = "Saria: Arrow away";
    } else {
        saria.label = nullptr;
    }
    if (saria.commandTicks > 0) {
        --saria.commandTicks;
    }
    SkelAnime_Update(&saria.skeleton);
    Actor_SetFocus(actor, 36.0f);
}

void Init(Actor* actor, PlayState* play) {
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    Actor_SetScale(actor, 0.01f);
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 12.0f);
    SkelAnime_InitFlex(play, &saria.skeleton, (FlexSkeletonHeader*)gSariaSkel,
                       (AnimationHeader*)gSariaWaitArmsToSideAnim, saria.joints, saria.morph, 17);
    companion = &saria;
}

void Destroy(Actor* actor, PlayState*) {
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    if (&saria == companion) {
        companion = nullptr;
    }
    ResourceMgr_UnregisterSkeleton(&saria.skeleton);
}

void DrawBow(PlayState* play, s32 limb, Gfx**, Vec3s*, void*, Gfx** gfx) {
    if (limb == 15) {
        Matrix_Push();
        Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
        Matrix_Scale(35.0f, 35.0f, 35.0f, MTXMODE_APPLY);
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, (Gfx*)gGiBowDL);
        Matrix_Pop();
    }
}

void Draw(Actor* actor, PlayState* play) {
    if (!Tesseract_SariaCombatActive(play)) {
        return;
    }
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    Gfx*& opa = play->state.gfxCtx->polyOpa.p;
    gSPSegment(opa++, 0x08, (uintptr_t)gSariaEyeOpenTex);
    gSPSegment(opa++, 0x09, (uintptr_t)gSariaEyeOpenTex);
    gSPSegment(opa++, 0x0A, (uintptr_t)gSariaMouthClosed2Tex);
    func_80034BA0(play, &saria.skeleton, nullptr, DrawBow, actor, 255);
}

void EnsureSaria() {
    PlayState* play = gPlayState;
    if (companion || !Tesseract_SariaCombatActive(play)) {
        return;
    }
    if (actorId < 0) {
        ActorDBInit entry = { "Tesseract_Saria", "Saria (Tesseract)", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(Saria),
                              Init, Destroy, Update, Draw, nullptr };
        actorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    Player* player = GET_PLAYER(play);
    Vec3f spawn = player->actor.world.pos;
    Actor_Spawn(&play->actorCtx, play, actorId, spawn.x, spawn.y, spawn.z, 0, player->actor.shape.rot.y, 0, 0);
}

void ForgetActor(void* ref) {
    if (companion && companion->target == ref) {
        CancelShot(*companion);
    }
    if (companion && &companion->actor == ref) {
        companion = nullptr;
    }
}

void DrawPartyFeedback() {
    const char* saria = companion ? companion->label : nullptr;
    const char* darunia = Tesseract_DaruniaFeedback();
    if ((!saria && !darunia) || !Tesseract_SariaCombatActive(gPlayState)) {
        return;
    }
    auto* ctx = gPlayState->state.gfxCtx;
    Gfx* start = ctx->polyOpa.p;
    Gfx* gfx = Graph_GfxPlusOne(start);
    gSPDisplayList(ctx->overlay.p++, gfx);
    GfxPrint printer{};
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, gfx);
    if (saria) {
        GfxPrint_SetPosPx(&printer, 12, 167);
        GfxPrint_SetColor(&printer, 201, 255, 183, 255);
        GfxPrint_Printf(&printer, "%s", saria);
    }
    if (darunia) {
        GfxPrint_SetPosPx(&printer, 12, 178);
        GfxPrint_SetColor(&printer, 255, 190, 100, 255);
        GfxPrint_Printf(&printer, "%s", darunia);
    }
    gfx = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(start, gfx);
    ctx->polyOpa.p = gfx;
}

void RegisterSaria() {
    auto* interactor = GameInteractor::Instance;
    interactor->RegisterGameHook<GameInteractor::OnPlayerUpdate>(EnsureSaria);
    interactor->RegisterGameHook<GameInteractor::OnActorKill>(ForgetActor);
    interactor->RegisterGameHook<GameInteractor::OnActorDestroy>(ForgetActor);
    interactor->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(DrawPartyFeedback);
    interactor->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        // Actor updates can be frozen by a cutscene or pause before the actor receives another simulation tick.
        if (companion && !Tesseract_SariaCombatActive(gPlayState)) {
            CancelShot(*companion);
            companion->label = nullptr;
        }
    });
    interactor->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { companion = nullptr; });
}
static RegisterShipInitFunc registerSaria(RegisterSaria);

} // namespace

extern "C" bool Tesseract_SariaCombatActive(PlayState* play) {
    if (!Tesseract_InPilotRoom(play) || !GameInteractor::IsPlayerInControl() || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        play->transitionMode != TRANS_MODE_OFF || play->roomCtx.status != 0 || Play_InCsMode(play)) {
        return false;
    }
    Player* player = GET_PLAYER(play);
    constexpr u32 unsupported = PLAYER_STATE1_DEAD | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_CLIMBING_LEDGE |
                                PLAYER_STATE1_HANGING_OFF_LEDGE | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_IN_WATER;
    return !(player->stateFlags1 & unsupported) && !(player->stateFlags2 & PLAYER_STATE2_CRAWLING) &&
           player->actor.world.pos.y >= LowestSafeFloor && player->actor.world.pos.y < FloorBoundary;
}

extern "C" bool Tesseract_SariaCanTarget(PlayState* play, const Actor* actor) {
    return Tesseract_InPilotRoom(play) && actor && actor->id == ACTOR_EN_TEST && actor->category == ACTORCAT_ENEMY &&
           actor->init == nullptr && actor->update != nullptr && actor->room == LowerStalfosRoom &&
           actor->home.pos.y < FloorBoundary && actor->world.pos.y < FloorBoundary && actor->colChkInfo.health > 0 &&
           (actor->flags & ACTOR_FLAG_HOSTILE) && (actor->flags & ACTOR_FLAG_ATTENTION_ENABLED);
}

extern "C" void Tesseract_SariaProcessInput(PlayState* play, Player* player, Input* input) {
    if (!companion || !input || !Tesseract_SariaCombatActive(play) || player != GET_PLAYER(play)) {
        return;
    }
    // Use Link's post-targeting input copy. A direction already held when Z goes down belongs to the upstream action.
    constexpr u16 directions = BTN_DUP | BTN_DDOWN;
    u16 held = input->cur.button & directions;
    u16 pressed = input->press.button & directions;
    companion->claimedButtons &= held;
    if ((input->cur.button & BTN_Z) && pressed) {
        companion->claimedButtons |= pressed;
        if (held == BTN_DUP || held == BTN_DDOWN) {
            Order requested = held == BTN_DUP ? Order::Focus : Order::Regroup;
            if (companion->order == requested) {
                companion->order = Order::Auto;
                companion->commandLabel = "Saria: Auto";
                CancelShot(*companion);
            } else if (requested == Order::Focus && !CanShoot(play, *companion, player->focusActor)) {
                companion->commandLabel = "Saria: No clear target";
            } else {
                companion->order = requested;
                companion->commandLabel = requested == Order::Focus ? "Saria: Focus" : "Saria: Regroup";
                CancelShot(*companion);
            }
            Tesseract_DaruniaSetRegroup(companion->order == Order::Regroup);
            companion->commandTicks = 20;
        }
    }
    input->press.button &= ~companion->claimedButtons;
    input->cur.button &= ~companion->claimedButtons;
}
