#include "Darunia.h"
#include "Saria.h"

#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "global.h"
#include "objects/object_du/object_du.h"
#include "objects/object_gi_hammer/object_gi_hammer.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
void EnTest_SetupStunned(EnTest* stalfos);
void EnTest_Stunned(EnTest* stalfos, PlayState* play);
extern PlayState* gPlayState;
}

namespace {

constexpr float Reach = 60.0f;
constexpr s16 ImpactFrame = 32;
constexpr s16 GuardBreakTicks = 38;

struct Darunia {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[18];
    Vec3s morph[18];
    ColliderCylinder hammer;
    Actor* target;
    Actor* opening;
    const char* label;
    const char* hitLabel;
    s16 cooldown;
    s16 feedbackTicks;
    s16 stride;
    bool walking;
    bool swinging;
    bool pendingHit;
    bool regroup;
};

Darunia* companion = nullptr;
s16 actorId = -1;
ColliderCylinderInit hammerInit = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_HAMMER_SWING, 0, 0 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 25, 44, 12, { 0, 0, 0 } },
};

void StopSwing(Darunia& darunia) {
    if (darunia.swinging) {
        Animation_MorphToLoop(&darunia.skeleton, (AnimationHeader*)gDaruniaIdleAnim, -2.0f);
        darunia.swinging = false;
    }
    darunia.pendingHit = false;
}

void Suspend(Darunia& darunia) {
    StopSwing(darunia);
    darunia.target = nullptr;
    darunia.opening = nullptr;
    darunia.feedbackTicks = 0;
    darunia.walking = false;
    darunia.label = nullptr;
}

bool ClearSwing(PlayState* play, Darunia& darunia, Actor* enemy) {
    if (!Tesseract_SariaCanTarget(play, enemy) || Actor_WorldDistXZToActor(&darunia.actor, enemy) > Reach) {
        return false;
    }
    Vec3f start = darunia.actor.world.pos;
    start.y += 36.0f;
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &start, &enemy->focus.pos, &hit, &poly, true, true, true, true,
                                       &bgId);
}

Actor* ChooseTarget(PlayState* play, Darunia& darunia) {
    Actor* best = nullptr;
    int bestRank = 4;
    float bestDistance = 0.0f;
    for (Actor* enemy = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; enemy; enemy = enemy->next) {
        if (!Tesseract_SariaCanTarget(play, enemy) || enemy->xzDistToPlayer > 350.0f) {
            continue;
        }
        // unk_7DE drives shield registration in EnTest_Update.
        bool guarding = reinterpret_cast<EnTest*>(enemy)->unk_7DE != 0;
        int rank = guarding ? 0 : enemy == GET_PLAYER(play)->focusActor ? 1 : enemy == darunia.target ? 2 : 3;
        float distance = Actor_WorldDistXZToActor(&darunia.actor, enemy);
        if (rank < bestRank || (rank == bestRank && distance < bestDistance)) {
            best = enemy;
            bestRank = rank;
            bestDistance = distance;
        }
    }
    return best;
}

bool WalkToward(PlayState* play, Darunia& darunia, Vec3f point, float stopDistance) {
    Vec3f& pos = darunia.actor.world.pos;
    float distance = Math_Vec3f_DistXZ(&pos, &point);
    if (distance < stopDistance) {
        return false;
    }
    s16 yaw = Math_Vec3f_Yaw(&pos, &point);
    float speed = distance > 100.0f ? 6.0f : 3.5f;
    Vec3f next = { pos.x + Math_SinS(yaw) * speed, pos.y, pos.z + Math_CosS(yaw) * speed };
    if (!Tesseract_PilotStep(play, darunia.actor, next)) {
        return false;
    }
    Math_SmoothStepToS(&darunia.actor.shape.rot.y, yaw, 2, 0x2000, 0x80);
    darunia.stride += 0x0C00;
    return true;
}

void ResolveHit(PlayState* play, Darunia& darunia) {
    if (!darunia.pendingHit) {
        return;
    }
    darunia.pendingHit = false;
    Collider& hammer = darunia.hammer.base;
    if (!(hammer.atFlags & AT_HIT) || hammer.at != darunia.target || !Tesseract_SariaCanTarget(play, darunia.target)) {
        return;
    }
    if (hammer.atFlags & AT_BOUNCED) {
        auto* stalfos = reinterpret_cast<EnTest*>(darunia.target);
        // The native stun lowers the shield and keeps the body's AC collider hittable by Link and Saria.
        stalfos->lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
        EnTest_SetupStunned(stalfos);
        stalfos->actor.colorFilterTimer = GuardBreakTicks;
        darunia.opening = darunia.target;
        darunia.hitLabel = "Darunia: Guard broken!";
    } else {
        darunia.hitLabel = "Darunia: Hammer hit";
    }
    darunia.feedbackTicks = 19;
    Audio_PlayActorSound2(&darunia.actor, NA_SE_IT_HAMMER_HIT);
}

void Swing(PlayState* play, Darunia& darunia) {
    if (Animation_OnFrame(&darunia.skeleton, ImpactFrame) && ClearSwing(play, darunia, darunia.target)) {
        s16 yaw = Actor_WorldYawTowardPoint(&darunia.actor, &darunia.target->world.pos);
        Collider_UpdateCylinder(&darunia.actor, &darunia.hammer);
        darunia.hammer.dim.pos.x += static_cast<s16>(Math_SinS(yaw) * 35.0f);
        darunia.hammer.dim.pos.z += static_cast<s16>(Math_CosS(yaw) * 35.0f);
        darunia.pendingHit = CollisionCheck_SetAT(play, &play->colChkCtx, &darunia.hammer.base) >= 0;
    }
    if (darunia.skeleton.curFrame == darunia.skeleton.endFrame) {
        darunia.cooldown = 37;
        StopSwing(darunia);
    }
}

void Update(Actor* actor, PlayState* play) {
    auto& darunia = *reinterpret_cast<Darunia*>(actor);
    if (!Tesseract_InPilotRoom(play)) {
        Actor_Kill(actor);
        return;
    }
    if (!Tesseract_SariaCombatActive(play)) {
        Suspend(darunia);
        return;
    }
    ResolveHit(play, darunia);
    if (darunia.opening && !Tesseract_DaruniaOpenedGuard(darunia.opening)) {
        darunia.opening = nullptr;
    }
    SkelAnime_Update(&darunia.skeleton);
    darunia.walking = false;
    if (darunia.cooldown > 0) {
        --darunia.cooldown;
    }
    if (darunia.swinging && !Tesseract_SariaCanTarget(play, darunia.target)) {
        StopSwing(darunia);
    }
    if (darunia.swinging) {
        Swing(play, darunia);
    } else {
        darunia.target = darunia.regroup ? nullptr : ChooseTarget(play, darunia);
        if (darunia.target) {
            darunia.walking = WalkToward(play, darunia, darunia.target->world.pos, 45.0f);
            if (darunia.cooldown == 0 && ClearSwing(play, darunia, darunia.target)) {
                actor->shape.rot.y = Actor_WorldYawTowardPoint(actor, &darunia.target->world.pos);
                Animation_Change(&darunia.skeleton, (AnimationHeader*)gDaruniaHitLinkAnim, 1.5f, 17.0f, 38.0f,
                                 ANIMMODE_ONCE, -2.0f);
                darunia.swinging = true;
                darunia.walking = false;
                Audio_PlayActorSound2(actor, NA_SE_IT_HAMMER_SWING);
            }
        } else {
            Player* player = GET_PLAYER(play);
            Vec3f anchor = player->actor.world.pos;
            s16 yaw = player->actor.shape.rot.y + 0x5000;
            anchor.x += Math_SinS(yaw) * 48.0f;
            anchor.z += Math_CosS(yaw) * 48.0f;
            darunia.walking = WalkToward(play, darunia, anchor, 8.0f);
            if (!darunia.walking && actor->xzDistToPlayer > 180.0f && (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
                actor->world.pos = player->actor.world.pos;
            }
        }
    }
    if (darunia.feedbackTicks > 0) {
        --darunia.feedbackTicks;
        darunia.label = darunia.hitLabel;
    } else if (darunia.regroup) {
        darunia.label = "Darunia: Regroup";
    } else if (darunia.swinging) {
        darunia.label = "Darunia: Hammer strike";
    } else {
        darunia.label = darunia.target && darunia.walking ? "Darunia: Closing in" : nullptr;
    }
    Actor_SetFocus(actor, 68.0f);
}

void Init(Actor* actor, PlayState* play) {
    auto& darunia = *reinterpret_cast<Darunia*>(actor);
    Actor_SetScale(actor, 0.01f);
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 26.0f);
    SkelAnime_InitFlex(play, &darunia.skeleton, (FlexSkeletonHeader*)gDaruniaSkel, (AnimationHeader*)gDaruniaIdleAnim,
                       darunia.joints, darunia.morph, 18);
    Collider_InitCylinder(play, &darunia.hammer);
    Collider_SetCylinder(play, &darunia.hammer, actor, &hammerInit);
    companion = &darunia;
}

void Destroy(Actor* actor, PlayState* play) {
    auto& darunia = *reinterpret_cast<Darunia*>(actor);
    Collider_DestroyCylinder(play, &darunia.hammer);
    ResourceMgr_UnregisterSkeleton(&darunia.skeleton);
    if (companion == &darunia) {
        companion = nullptr;
    }
}

s32 DrawStride(PlayState*, s32 limb, Gfx**, Vec3f*, Vec3s* rot, void* arg, Gfx**) {
    auto& darunia = *static_cast<Darunia*>(arg);
    if (darunia.walking && (limb == 3 || limb == 6)) {
        s16 angle = static_cast<s16>(Math_SinS(darunia.stride) * 0x0E00);
        rot->y += limb == 3 ? angle : -angle;
    }
    return 0;
}

void DrawHammer(PlayState* play, s32 limb, Gfx**, Vec3s*, void*, Gfx** gfx) {
    if (limb == 15) {
        Matrix_Push();
        Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
        Matrix_Scale(55.0f, 55.0f, 55.0f, MTXMODE_APPLY);
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, (Gfx*)gGiHammerDL);
        Matrix_Pop();
    }
}

void Draw(Actor* actor, PlayState* play) {
    if (Tesseract_SariaCombatActive(play)) {
        auto& darunia = *reinterpret_cast<Darunia*>(actor);
        Gfx*& opa = play->state.gfxCtx->polyOpa.p;
        gSPSegment(opa++, 0x08, (uintptr_t)gDaruniaEyeOpenTex);
        gSPSegment(opa++, 0x09, (uintptr_t)gDaruniaMouthSeriousTex);
        gSPSegment(opa++, 0x0A, (uintptr_t)gDaruniaNoseSeriousTex);
        func_80034BA0(play, &darunia.skeleton, DrawStride, DrawHammer, actor, 255);
    }
}

void EnsureDarunia() {
    PlayState* play = gPlayState;
    if (companion || !Tesseract_SariaCombatActive(play)) {
        return;
    }
    if (actorId < 0) {
        ActorDBInit entry = { "Tesseract_Darunia", "Darunia (Tesseract)", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(Darunia),
                              Init, Destroy, Update, Draw, nullptr };
        actorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    Player* player = GET_PLAYER(play);
    Vec3f pos = player->actor.world.pos;
    Actor_Spawn(&play->actorCtx, play, actorId, pos.x, pos.y, pos.z, 0, player->actor.shape.rot.y, 0, 0);
}

void ForgetActor(void* ref) {
    if (!companion) {
        return;
    }
    if (companion->opening == ref) {
        companion->opening = nullptr;
    }
    if (companion->target == ref) {
        companion->target = nullptr;
        StopSwing(*companion);
    }
    if (&companion->actor == ref) {
        companion = nullptr;
    }
}

void RegisterDarunia() {
    auto* hooks = GameInteractor::Instance;
    hooks->RegisterGameHook<GameInteractor::OnPlayerUpdate>(EnsureDarunia);
    hooks->RegisterGameHook<GameInteractor::OnActorKill>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnActorDestroy>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { companion = nullptr; });
    hooks->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if (companion && !Tesseract_SariaCombatActive(gPlayState)) {
            Suspend(*companion);
        }
    });
}
static RegisterShipInitFunc registerDarunia(RegisterDarunia);

} // namespace

const char* Tesseract_DaruniaFeedback() {
    return companion ? companion->label : nullptr;
}

bool Tesseract_DaruniaOpenedGuard(Actor* target) {
    return target && companion && companion->opening == target &&
           reinterpret_cast<EnTest*>(target)->actionFunc == EnTest_Stunned;
}

void Tesseract_DaruniaSetRegroup(bool regroup) {
    if (companion && companion->regroup != regroup) {
        companion->regroup = regroup;
        companion->target = nullptr;
        companion->feedbackTicks = 0;
        StopSwing(*companion);
    }
}

extern "C" bool Tesseract_DaruniaAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver) {
    if (!attacker->actor || attacker->actor->id != actorId) {
        return true;
    }
    return companion && attacker == &companion->hammer.base && companion->pendingHit &&
           receiver->actor == companion->target && Tesseract_SariaCombatActive(play) &&
           Tesseract_SariaCanTarget(play, receiver->actor);
}
