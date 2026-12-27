/*
 * File: z_en_wf.c
 * Overlay: ovl_En_Wf
 * Description: Wolfos (Normal and White)
 */

#include "z_en_wf.h"
#include "soh/Enhancements/Tesseract/Companions.h"
#include "soh/Enhancements/Tesseract/Darunia.h"
#include "soh/Enhancements/Tesseract/Encounters.h"
#include "soh/Enhancements/Tesseract/Progression.h"
#include "soh/Enhancements/Tesseract/Saria.h"
#include "vt.h"
#include "overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "overlays/actors/ovl_En_Encount1/z_en_encount1.h"
#include "overlays/effects/ovl_Effect_Ss_KiraKira/z_eff_ss_kirakira.h"
#include "objects/object_wf/object_wf.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include <string.h>
#include "soh/frame_interpolation.h"

#define FLAGS (ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE | ACTOR_FLAG_UPDATE_CULLING_DISABLED)

enum {
    WOLFOS_HOLLOW_STEP_NONE,
    WOLFOS_HOLLOW_STEP_STARTING,
    WOLFOS_HOLLOW_STEP_SEPARATING,
    WOLFOS_HOLLOW_STEP_READY,
    WOLFOS_HOLLOW_STEP_FRAMES = 48,
};

void EnWf_Init(Actor* thisx, PlayState* play);
void EnWf_Destroy(Actor* thisx, PlayState* play);
void EnWf_Update(Actor* thisx, PlayState* play);
void EnWf_Draw(Actor* thisx, PlayState* play);

void EnWf_SetupWaitToAppear(EnWf* this);
void EnWf_WaitToAppear(EnWf* this, PlayState* play);
void EnWf_SetupWait(EnWf* this);
void EnWf_Wait(EnWf* this, PlayState* play);
void EnWf_SetupRunAtPlayer(EnWf* this, PlayState* play);
void EnWf_RunAtPlayer(EnWf* this, PlayState* play);
void EnWf_SetupSearchForPlayer(EnWf* this);
void EnWf_SearchForPlayer(EnWf* this, PlayState* play);
void EnWf_SetupRunAroundPlayer(EnWf* this);
void EnWf_RunAroundPlayer(EnWf* this, PlayState* play);
void EnWf_SetupSlash(EnWf* this);
void EnWf_Slash(EnWf* this, PlayState* play);
void EnWf_RecoilFromBlockedSlash(EnWf* this, PlayState* play);
void EnWf_SetupBackflipAway(EnWf* this);
void EnWf_BackflipAway(EnWf* this, PlayState* play);
void EnWf_Stunned(EnWf* this, PlayState* play);
void EnWf_Damaged(EnWf* this, PlayState* play);
static bool EnWf_StartHauntboundDrift(EnWf* this, PlayState* play);
void EnWf_SetupSomersaultAndAttack(EnWf* this);
void EnWf_SomersaultAndAttack(EnWf* this, PlayState* play);
void EnWf_SetupBlocking(EnWf* this);
void EnWf_Blocking(EnWf* this, PlayState* play);
void EnWf_SetupSidestep(EnWf* this, PlayState* play);
void EnWf_Sidestep(EnWf* this, PlayState* play);
void EnWf_SetupDie(EnWf* this);
void EnWf_Die(EnWf* this, PlayState* play);
s32 EnWf_DodgeRanged(PlayState* play, EnWf* this);

static ColliderJntSphElementInit sJntSphItemsInit[4] = {
    {
        {
            ELEMTYPE_UNK0,
            { 0xFFCFFFFF, 0x00, 0x04 },
            { 0x00000000, 0x00, 0x00 },
            TOUCH_ON | TOUCH_SFX_NORMAL,
            BUMP_NONE,
            OCELEM_NONE,
        },
        { WOLFOS_LIMB_FRONT_RIGHT_CLAW, { { 0, 0, 0 }, 15 }, 100 },
    },
    {
        {
            ELEMTYPE_UNK0,
            { 0xFFCFFFFF, 0x00, 0x04 },
            { 0x00000000, 0x00, 0x00 },
            TOUCH_ON | TOUCH_SFX_NORMAL,
            BUMP_NONE,
            OCELEM_NONE,
        },
        { WOLFOS_LIMB_FRONT_LEFT_CLAW, { { 0, 0, 0 }, 15 }, 100 },
    },
    {
        {
            ELEMTYPE_UNK1,
            { 0x00000000, 0x00, 0x00 },
            { 0xFFC1FFFF, 0x00, 0x00 },
            TOUCH_NONE,
            BUMP_ON | BUMP_HOOKABLE,
            OCELEM_ON,
        },
        { WOLFOS_LIMB_HEAD, { { 800, 0, 0 }, 25 }, 100 },
    },
    {
        {
            ELEMTYPE_UNK1,
            { 0x00000000, 0x00, 0x00 },
            { 0xFFC1FFFF, 0x00, 0x00 },
            TOUCH_NONE,
            BUMP_ON | BUMP_HOOKABLE,
            OCELEM_ON,
        },
        { WOLFOS_LIMB_THORAX, { { 0, 0, 0 }, 30 }, 100 },
    },
};

static ColliderJntSphInit sJntSphInit = {
    {
        COLTYPE_METAL,
        AT_ON | AT_TYPE_ENEMY,
        AC_ON | AC_HARD | AC_TYPE_PLAYER,
        OC1_ON | OC1_TYPE_ALL,
        OC2_TYPE_1,
        COLSHAPE_JNTSPH,
    },
    ARRAY_COUNT(sJntSphItemsInit),
    sJntSphItemsInit,
};

static ColliderCylinderInit sBodyCylinderInit = {
    {
        COLTYPE_HIT5,
        AT_NONE,
        AC_ON | AC_TYPE_PLAYER,
        OC1_NONE,
        OC2_NONE,
        COLSHAPE_CYLINDER,
    },
    {
        ELEMTYPE_UNK1,
        { 0x00000000, 0x00, 0x00 },
        { 0xFFCFFFFF, 0x00, 0x00 },
        TOUCH_NONE,
        BUMP_ON,
        OCELEM_NONE,
    },
    { 20, 50, 0, { 0, 0, 0 } },
};

static ColliderCylinderInit sTailCylinderInit = {
    {
        COLTYPE_HIT5,
        AT_NONE,
        AC_ON | AC_TYPE_PLAYER,
        OC1_NONE,
        OC2_NONE,
        COLSHAPE_CYLINDER,
    },
    {
        ELEMTYPE_UNK1,
        { 0x00000000, 0x00, 0x00 },
        { 0xFFCFFFFF, 0x00, 0x00 },
        TOUCH_NONE,
        BUMP_ON,
        OCELEM_NONE,
    },
    { 15, 20, -15, { 0, 0, 0 } },
};

typedef enum {
    /*  0 */ ENWF_DMGEFF_NONE,
    /*  1 */ ENWF_DMGEFF_STUN,
    /*  6 */ ENWF_DMGEFF_ICE_MAGIC = 6,
    /* 13 */ ENWF_DMGEFF_LIGHT_MAGIC = 13,
    /* 14 */ ENWF_DMGEFF_FIRE,
    /* 15 */ ENWF_DMGEFF_UNDEF // used like STUN in the code, but not in the table
} EnWfDamageEffect;

static DamageTable sDamageTable = {
    /* Deku nut      */ DMG_ENTRY(0, ENWF_DMGEFF_STUN),
    /* Deku stick    */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Slingshot     */ DMG_ENTRY(1, ENWF_DMGEFF_NONE),
    /* Explosive     */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Boomerang     */ DMG_ENTRY(0, ENWF_DMGEFF_STUN),
    /* Normal arrow  */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Hammer swing  */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Hookshot      */ DMG_ENTRY(0, ENWF_DMGEFF_STUN),
    /* Kokiri sword  */ DMG_ENTRY(1, ENWF_DMGEFF_NONE),
    /* Master sword  */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Giant's Knife */ DMG_ENTRY(4, ENWF_DMGEFF_NONE),
    /* Fire arrow    */ DMG_ENTRY(4, ENWF_DMGEFF_FIRE),
    /* Ice arrow     */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Light arrow   */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Unk arrow 1   */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Unk arrow 2   */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Unk arrow 3   */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Fire magic    */ DMG_ENTRY(4, ENWF_DMGEFF_FIRE),
    /* Ice magic     */ DMG_ENTRY(0, ENWF_DMGEFF_ICE_MAGIC),
    /* Light magic   */ DMG_ENTRY(3, ENWF_DMGEFF_LIGHT_MAGIC),
    /* Shield        */ DMG_ENTRY(0, ENWF_DMGEFF_NONE),
    /* Mirror Ray    */ DMG_ENTRY(0, ENWF_DMGEFF_NONE),
    /* Kokiri spin   */ DMG_ENTRY(1, ENWF_DMGEFF_NONE),
    /* Giant spin    */ DMG_ENTRY(4, ENWF_DMGEFF_NONE),
    /* Master spin   */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Kokiri jump   */ DMG_ENTRY(2, ENWF_DMGEFF_NONE),
    /* Giant jump    */ DMG_ENTRY(8, ENWF_DMGEFF_NONE),
    /* Master jump   */ DMG_ENTRY(4, ENWF_DMGEFF_NONE),
    /* Unknown 1     */ DMG_ENTRY(0, ENWF_DMGEFF_NONE),
    /* Unblockable   */ DMG_ENTRY(0, ENWF_DMGEFF_NONE),
    /* Hammer jump   */ DMG_ENTRY(4, ENWF_DMGEFF_NONE),
    /* Unknown 2     */ DMG_ENTRY(0, ENWF_DMGEFF_NONE),
};

const ActorInit En_Wf_InitVars = {
    ACTOR_EN_WF,
    ACTORCAT_ENEMY,
    FLAGS,
    OBJECT_WF,
    sizeof(EnWf),
    (ActorFunc)EnWf_Init,
    (ActorFunc)EnWf_Destroy,
    (ActorFunc)EnWf_Update,
    (ActorFunc)EnWf_Draw,
    NULL,
};

static InitChainEntry sInitChain[] = {
    ICHAIN_F32(targetArrowOffset, 2000, ICHAIN_CONTINUE),
    ICHAIN_F32_DIV1000(gravity, -3000, ICHAIN_STOP),
};

void EnWf_SetupAction(EnWf* this, EnWfActionFunc actionFunc) {
    this->offbeatPhase = WOLFOS_OFFBEAT_NONE;
    this->actionFunc = actionFunc;
}

void EnWf_Init(Actor* thisx, PlayState* play) {
    s32 pad;
    EnWf* this = (EnWf*)thisx;

    Actor_ProcessInitChain(thisx, sInitChain);
    thisx->colChkInfo.damageTable = &sDamageTable;
    ActorShape_Init(&thisx->shape, 0.0f, ActorShadow_DrawCircle, 0.0f);
    thisx->focus.pos = thisx->world.pos;
    thisx->colChkInfo.mass = MASS_HEAVY;
    thisx->colChkInfo.health = 8;
    thisx->colChkInfo.cylRadius = 50;
    thisx->colChkInfo.cylHeight = 100;
    this->switchFlag = (thisx->params >> 8) & 0xFF;
    thisx->params &= 0xFF;
    this->eyeIndex = 0;
    this->riphunterBurstFrame = play->gameplayFrames - 1u;
    this->woundtightCalled = false;
    this->slashSequence = 0;
    this->thirdBeatAttacks = 0;
    this->thirdBeatStrong = false;
    this->thirdBeatRegistered = false;
    this->breathlessOpening = false;
    this->breathlessSpent = false;
    this->moonstruckNextLow = false;
    this->hollowStepPhase = WOLFOS_HOLLOW_STEP_NONE;
    this->afterimageActive = false;
    this->unk_2F4 = 10.0f; // Set and not used
    this->echoingPhase = WOLFOS_ECHOING_NONE;
    this->fogTicks = this->fogCooldown = 0;
    this->fireRune = false;
    this->veiledFrame = 0;
    this->concealedDrawFrame = play->gameplayFrames - 2u;
    this->veilsunderHitFrame = this->veilsunderCopy = 0;
    this->cloakRevealed = false;
    this->lanternHitFrame = 0;
    this->fadeTicks = this->revealTicks = 0;
    this->previouslyFocused = this->lanternHit = this->lanternBroken = false;
    this->nockBrace = false;
    this->ironRingSpent = false;
    this->veiledUsed = this->veiledActive = false;

    Collider_InitJntSph(play, &this->colliderSpheres);
    Collider_SetJntSph(play, &this->colliderSpheres, thisx, &sJntSphInit, this->colliderSpheresElements);
    Collider_InitCylinder(play, &this->colliderCylinderBody);
    Collider_SetCylinder(play, &this->colliderCylinderBody, thisx, &sBodyCylinderInit);
    Collider_InitCylinder(play, &this->colliderCylinderTail);
    Collider_SetCylinder(play, &this->colliderCylinderTail, thisx, &sTailCylinderInit);

    if (thisx->params == WOLFOS_NORMAL) {
        SkelAnime_InitFlex(play, &this->skelAnime, &gWolfosNormalSkel, &gWolfosWaitingAnim, this->jointTable,
                           this->morphTable, WOLFOS_LIMB_MAX);
        Actor_SetScale(thisx, 0.0075f);
        thisx->naviEnemyId = 0x4C; // Wolfos
    } else {                       // WOLFOS_WHITE
        SkelAnime_InitFlex(play, &this->skelAnime, &gWolfosWhiteSkel, &gWolfosWaitingAnim, this->jointTable,
                           this->morphTable, WOLFOS_LIMB_MAX);
        Actor_SetScale(thisx, 0.01f);
        this->colliderSpheres.elements[0].info.toucher.damage = this->colliderSpheres.elements[1].info.toucher.damage =
            8;
        thisx->naviEnemyId = 0x57; // White Wolfos
    }

    EnWf_SetupWaitToAppear(this);

    if ((this->switchFlag != 0xFF) && Flags_GetSwitch(play, this->switchFlag)) {
        Actor_Kill(thisx);
    }
}

void EnWf_Destroy(Actor* thisx, PlayState* play) {
    EnWf* this = (EnWf*)thisx;

    Collider_DestroyJntSph(play, &this->colliderSpheres);
    Collider_DestroyCylinder(play, &this->colliderCylinderBody);
    Collider_DestroyCylinder(play, &this->colliderCylinderTail);

    if ((this->actor.params != WOLFOS_NORMAL) && (this->switchFlag != 0xFF)) {
        func_800F5B58();
    }

    if (this->actor.parent != NULL) {
        EnEncount1* parent = (EnEncount1*)this->actor.parent;

        if (parent->actor.update != NULL) {
            if (parent->curNumSpawn > 0) {
                parent->curNumSpawn--;
            }

            osSyncPrintf("\n\n");
            // "☆☆☆☆☆ Number of concurrent events ☆☆☆☆☆"
            osSyncPrintf(VT_FGCOL(GREEN) "☆☆☆☆☆ 同時発生数 ☆☆☆☆☆%d\n" VT_RST, parent->curNumSpawn);
            osSyncPrintf("\n\n");
        }
    }
}

static bool EnWf_CanChooseSlash(const EnWf* this) {
    return this->affixCooldown == 0 || Tesseract_CreatureAffix(&this->actor) != TESS_CREATURE_RESTLESS;
}

s32 EnWf_ChangeAction(PlayState* play, EnWf* this, s16 mustChoose) {
    Player* player = GET_PLAYER(play);
    s32 pad;
    s16 wallYawDiff;
    s16 playerYawDiff;
    Actor* explosive;

    wallYawDiff = this->actor.wallYaw - this->actor.shape.rot.y;
    wallYawDiff = ABS(wallYawDiff);
    playerYawDiff = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;
    playerYawDiff = ABS(playerYawDiff);

    if (func_800354B4(play, &this->actor, 100.0f, 0x2710, 0x2EE0, this->actor.shape.rot.y)) {
        if (player->meleeWeaponAnimation == 0x11) {
            EnWf_SetupBlocking(this);
            return true;
        }

        if ((play->gameplayFrames % 2) != 0) {
            EnWf_SetupBlocking(this);
            return true;
        }
    }

    if (func_800354B4(play, &this->actor, 100.0f, 0x5DC0, 0x2AA8, this->actor.shape.rot.y)) {
        this->actor.shape.rot.y = this->actor.world.rot.y = this->actor.yawTowardsPlayer;

        if ((this->actor.bgCheckFlags & BGCHECKFLAG_WALL) && (ABS(wallYawDiff) < 0x2EE0) &&
            (this->actor.xzDistToPlayer < 120.0f)) {
            EnWf_SetupSomersaultAndAttack(this);
            return true;
        } else if (player->meleeWeaponAnimation == 0x11) {
            EnWf_SetupBlocking(this);
            return true;
        } else if ((this->actor.xzDistToPlayer < 80.0f) && (play->gameplayFrames % 2) != 0) {
            EnWf_SetupBlocking(this);
            return true;
        } else {
            EnWf_SetupBackflipAway(this);
            return true;
        }
    }

    explosive = Actor_FindNearby(play, &this->actor, -1, ACTORCAT_EXPLOSIVE, 80.0f);

    if (explosive != NULL) {
        this->actor.shape.rot.y = this->actor.world.rot.y = this->actor.yawTowardsPlayer;

        if (((this->actor.bgCheckFlags & BGCHECKFLAG_WALL) && (wallYawDiff < 0x2EE0)) ||
            (explosive->id == ACTOR_EN_BOM_CHU)) {
            if ((explosive->id == ACTOR_EN_BOM_CHU) && (Actor_WorldDistXYZToActor(&this->actor, explosive) < 80.0f) &&
                (s16)((this->actor.shape.rot.y - explosive->world.rot.y) + 0x8000) < 0x3E80) {
                EnWf_SetupSomersaultAndAttack(this);
                return true;
            } else {
                EnWf_SetupSidestep(this, play);
                return true;
            }
        } else {
            EnWf_SetupBackflipAway(this);
            return true;
        }
    }

    if (mustChoose) {
        s16 playerFacingAngleDiff;

        if (playerYawDiff >= 0x1B58) {
            EnWf_SetupSidestep(this, play);
            return true;
        }

        playerFacingAngleDiff = player->actor.shape.rot.y - this->actor.shape.rot.y;

        if ((this->actor.xzDistToPlayer <= 80.0f) && !Actor_OtherIsTargeted(play, &this->actor) &&
            (((play->gameplayFrames % 8) != 0) || (ABS(playerFacingAngleDiff) < 0x38E0)) &&
            EnWf_CanChooseSlash(this)) {
            EnWf_SetupSlash(this);
            return true;
        }

        EnWf_SetupRunAroundPlayer(this);
        return true;
    }
    return false;
}

void EnWf_SetupWaitToAppear(EnWf* this) {
    Animation_Change(&this->skelAnime, &gWolfosRearingUpFallingOverAnim, 0.5f, 0.0f, 7.0f, ANIMMODE_ONCE_INTERP, 0.0f);
    this->actor.world.pos.y = this->actor.home.pos.y - 5.0f;
    this->actionTimer = 20;
    this->unk_300 = false;
    this->action = WOLFOS_ACTION_WAIT_TO_APPEAR;
    this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    this->actor.scale.y = 0.0f;
    this->actor.gravity = 0.0f;
    EnWf_SetupAction(this, EnWf_WaitToAppear);
}

void EnWf_WaitToAppear(EnWf* this, PlayState* play) {
    if (this->actionTimer >= 6) {
        this->actor.world.pos.y = this->actor.home.pos.y - 5.0f;

        if (this->actor.xzDistToPlayer < 240.0f) {
            this->actionTimer = 5;
            this->actor.flags |= ACTOR_FLAG_ATTENTION_ENABLED;

            // Disable miniboss music with Enemy Randomizer because the music would keep
            // playing if the enemy was never defeated, which is common with Enemy Randomizer.
            if ((this->actor.params != WOLFOS_NORMAL) && (this->switchFlag != 0xFF) &&
                !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemies"), 0)) {
                func_800F5ACC(NA_BGM_MINI_BOSS);
            }
        }
    } else if (this->actionTimer != 0) {
        f32 shadow = 70.0f * Tesseract_CreaturePoseScale(&this->actor);
        this->actor.scale.y += this->actor.scale.x * 0.2f;
        this->actor.world.pos.y += 0.5f;
        Math_SmoothStepToF(&this->actor.shape.shadowScale, shadow, 1.0f, 14.0f, 0.0f);
        this->actionTimer--;

        if (this->actionTimer == 0) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_APPEAR);
        }
    } else { // actionTimer == 0
        if (SkelAnime_Update(&this->skelAnime)) {
            this->actor.scale.y = this->actor.scale.x;
            this->actor.gravity = -2.0f;
            EnWf_SetupWait(this);
        }
    }
}

void EnWf_SetupWait(EnWf* this) {
    Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -4.0f);
    this->action = WOLFOS_ACTION_WAIT;
    this->actionTimer = (Rand_ZeroOne() * 10.0f) + 2.0f;
    this->actor.speedXZ = 0.0f;
    this->actor.world.rot.y = this->actor.shape.rot.y;
    EnWf_SetupAction(this, EnWf_Wait);
}

void EnWf_Wait(EnWf* this, PlayState* play) {
    Player* player;
    s32 pad;
    s16 angle;

    player = GET_PLAYER(play);
    SkelAnime_Update(&this->skelAnime);

    if (this->unk_2E2 != 0) {
        angle = (this->actor.yawTowardsPlayer - this->actor.shape.rot.y) - this->unk_4D4.y;

        if (ABS(angle) > 0x2000) {
            this->unk_2E2--;
            return;
        }

        this->unk_2E2 = 0;
    }

    angle = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;
    angle = ABS(angle);

    if (!EnWf_DodgeRanged(play, this)) {
        // Only use of unk_2E0: never not zero, so this if block never runs
        if (this->unk_2E0 != 0) {
            this->unk_2E0--;

            if (angle >= 0x1FFE) {
                return;
            }
            this->unk_2E0 = 0;
        } else {
            if (EnWf_ChangeAction(play, this, false)) {
                return;
            }
        }

        angle = player->actor.shape.rot.y - this->actor.shape.rot.y;
        angle = ABS(angle);

        if ((this->actor.xzDistToPlayer < 80.0f) && (player->meleeWeaponState != 0) && (angle >= 0x1F40)) {
            this->actor.shape.rot.y = this->actor.world.rot.y = this->actor.yawTowardsPlayer;
            EnWf_SetupRunAroundPlayer(this);
        } else {
            if (this->quickResetPending) {
                this->quickResetPending = false;
                if (Tesseract_CreatureAffix(&this->actor) == TESS_CREATURE_QUICK_RESET &&
                    Tesseract_FieldActive(play) && !Tesseract_TrialRunning()) {
                    this->actionTimer = 1; // The ordinary decrement makes this approach ready now.
                }
            }
            this->actionTimer--;

            if (this->actionTimer == 0) {
                if (Actor_IsFacingPlayer(&this->actor, 0x1555)) {
                    if (Rand_ZeroOne() > 0.3f) {
                        EnWf_SetupRunAtPlayer(this, play);
                    } else {
                        EnWf_SetupRunAroundPlayer(this);
                    }
                } else {
                    EnWf_SetupSearchForPlayer(this);
                }
                if ((play->gameplayFrames & 95) == 0) {
                    Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
                }
            }
        }
    }
}

void EnWf_SetupRunAtPlayer(EnWf* this, PlayState* play) {
    f32 lastFrame = Animation_GetLastFrame(&gWolfosRunningAnim);

    Animation_Change(&this->skelAnime, &gWolfosRunningAnim, 1.0f, 0.0f, lastFrame, ANIMMODE_LOOP_INTERP, -4.0f);
    this->action = WOLFOS_ACTION_RUN_AT_PLAYER;
    if (Tesseract_CreatureAffix(&this->actor) == TESS_CREATURE_FLEET && !Tesseract_CreatureLegacy(&this->actor)) {
        this->affixTicks = 6;
        this->actor.speedXZ = 0.0f;
        Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
    }
    EnWf_SetupAction(this, EnWf_RunAtPlayer);
}

void EnWf_RunAtPlayer(EnWf* this, PlayState* play) {
    s32 animPrevFrame;
    s32 sp58;
    s32 pad;
    f32 baseRange = 0.0f;
    s16 playerFacingAngleDiff;
    Player* player = GET_PLAYER(play);
    s32 playSpeed;
    f32 approachSpeed = 8.0f;
    f32 approachStep = 1.5f;
    f32 slashRange = 90.0f;
    const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);

    if (affix == TESS_CREATURE_FLEET && this->affixTicks > 0) {
        SkelAnime_Update(&this->skelAnime);
        if (--this->affixTicks == 0) {
            Tesseract_CreatureTell(play, &this->actor);
        }
        return;
    }

    if (!EnWf_DodgeRanged(play, this)) {
        Math_SmoothStepToS(&this->actor.shape.rot.y, this->actor.yawTowardsPlayer, 1, 0x2EE, 0);
        this->actor.world.rot.y = this->actor.shape.rot.y;

        if (Actor_OtherIsTargeted(play, &this->actor)) {
            baseRange = 150.0f;
        } else if (affix == TESS_CREATURE_BLOODIED && !Player_InCsMode(play)) {
            // The native pursuit and slash both target the lead. Use the full live HP pool, including reserve.
            TesseractFighterSheet target;
            if (Tesseract_GetFighterSheet(0, &target) && target.currentHp > 0) {
                const bool wounded = target.currentHp <= target.hp / 2;
                approachSpeed = wounded ? 10.0f : 5.0f;
                approachStep = wounded ? 2.0f : 1.0f;
                slashRange = wounded ? 90.0f : 70.0f;
                Tesseract_CreatureTell(play, &this->actor);
            }
        }

        if (this->actor.xzDistToPlayer <= (50.0f + baseRange)) {
            Math_SmoothStepToF(&this->actor.speedXZ, -8.0f, 1.0f, 1.5f, 0.0f);
        } else if ((65.0f + baseRange) < this->actor.xzDistToPlayer) {
            Math_SmoothStepToF(&this->actor.speedXZ, approachSpeed, 1.0f, approachStep, 0.0f);
        } else {
            Math_SmoothStepToF(&this->actor.speedXZ, 0.0f, 1.0f, 6.65f, 0.0f);
        }

        this->skelAnime.playSpeed = this->actor.speedXZ * 0.175f;
        playerFacingAngleDiff = player->actor.shape.rot.y - this->actor.shape.rot.y;
        playerFacingAngleDiff = ABS(playerFacingAngleDiff);

        if ((this->actor.xzDistToPlayer < (150.0f + baseRange)) && (player->meleeWeaponState != 0) &&
            (playerFacingAngleDiff >= 8000)) {
            this->actor.shape.rot.y = this->actor.world.rot.y = this->actor.yawTowardsPlayer;

            if (Rand_ZeroOne() > 0.7f) {
                EnWf_SetupRunAroundPlayer(this);
                return;
            }
        }

        animPrevFrame = this->skelAnime.curFrame;
        SkelAnime_Update(&this->skelAnime);
        sp58 = this->skelAnime.curFrame - ABS(this->skelAnime.playSpeed);
        playSpeed = (f32)ABS(this->skelAnime.playSpeed);

        if (!Actor_IsFacingPlayer(&this->actor, 0x11C7)) {
            if (Rand_ZeroOne() > 0.5f) {
                EnWf_SetupRunAroundPlayer(this);
            } else {
                EnWf_SetupWait(this);
            }
        } else if (this->actor.xzDistToPlayer < (slashRange + baseRange)) {
            s16 temp_v1 = player->actor.shape.rot.y - this->actor.shape.rot.y;

            if (!Actor_OtherIsTargeted(play, &this->actor) &&
                ((Rand_ZeroOne() > 0.03f) || ((this->actor.xzDistToPlayer <= 80.0f) && (ABS(temp_v1) < 0x38E0))) &&
                EnWf_CanChooseSlash(this)) {
                EnWf_SetupSlash(this);
            } else if (Actor_OtherIsTargeted(play, &this->actor) && (Rand_ZeroOne() > 0.5f)) {
                EnWf_SetupBackflipAway(this);
            } else {
                EnWf_SetupRunAroundPlayer(this);
            }
        }

        if (!EnWf_ChangeAction(play, this, false)) {
            if ((play->gameplayFrames & 95) == 0) {
                Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
            }
            if ((animPrevFrame != (s32)this->skelAnime.curFrame) && (sp58 <= 0) && ((playSpeed + animPrevFrame) > 0)) {
                Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_WALK);
                Actor_SpawnFloorDustRing(play, &this->actor, &this->actor.world.pos, 20.0f, 3, 3.0f, 50, 50, true);
            }
        }
    }
}

void EnWf_SetupSearchForPlayer(EnWf* this) {
    Animation_MorphToLoop(&this->skelAnime, &gWolfosSidesteppingAnim, -4.0f);
    this->action = WOLFOS_ACTION_SEARCH_FOR_PLAYER;
    EnWf_SetupAction(this, EnWf_SearchForPlayer);
}

void EnWf_SearchForPlayer(EnWf* this, PlayState* play) {
    s16 yawDiff;
    s16 phi_v1;
    f32 phi_f2;

    if (!EnWf_DodgeRanged(play, this) && !EnWf_ChangeAction(play, this, false)) {
        yawDiff = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;
        phi_v1 = (yawDiff > 0) ? (yawDiff * 0.25f) + 2000.0f : (yawDiff * 0.25f) - 2000.0f;
        this->actor.shape.rot.y += phi_v1;
        this->actor.world.rot.y = this->actor.shape.rot.y;

        if (yawDiff > 0) {
            phi_f2 = phi_v1 * 0.5f;
            phi_f2 = CLAMP_MAX(phi_f2, 1.0f);
        } else {
            phi_f2 = phi_v1 * 0.5f;
            phi_f2 = CLAMP_MIN(phi_f2, -1.0f);
        }

        this->skelAnime.playSpeed = -phi_f2;
        SkelAnime_Update(&this->skelAnime);

        if (Actor_IsFacingPlayer(&this->actor, 0x1555)) {
            if (Rand_ZeroOne() > 0.8f) {
                EnWf_SetupRunAroundPlayer(this);
            } else {
                EnWf_SetupRunAtPlayer(this, play);
            }
        }

        if ((play->gameplayFrames & 95) == 0) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
        }
    }
}

void EnWf_SetupRunAroundPlayer(EnWf* this) {
    f32 lastFrame = Animation_GetLastFrame(&gWolfosRunningAnim);

    Animation_Change(&this->skelAnime, &gWolfosRunningAnim, 1.0f, 0.0f, lastFrame, ANIMMODE_LOOP_INTERP, -4.0f);

    if (Rand_ZeroOne() > 0.5f) {
        this->runAngle = 16000;
    } else {
        this->runAngle = -16000;
    }

    this->skelAnime.playSpeed = this->actor.speedXZ = 6.0f;
    this->skelAnime.playSpeed *= 0.175f;
    this->actor.world.rot.y = this->actor.shape.rot.y;
    this->actionTimer = (Rand_ZeroOne() * 30.0f) + 30.0f;
    this->action = WOLFOS_ACTION_RUN_AROUND_PLAYER;
    this->runSpeed = 0.0f;

    EnWf_SetupAction(this, EnWf_RunAroundPlayer);
}

void EnWf_RunAroundPlayer(EnWf* this, PlayState* play) {
    s16 angle1;
    s16 angle2;
    s32 pad;
    f32 baseRange = 0.0f;
    s32 animPrevFrame;
    s32 animFrameSpeedDiff;
    s32 animSpeed;
    Player* player = GET_PLAYER(play);

    Math_SmoothStepToS(&this->actor.shape.rot.y, this->actor.yawTowardsPlayer + this->runAngle, 1, 4000, 1);

    if (!EnWf_DodgeRanged(play, this) && !EnWf_ChangeAction(play, this, false)) {
        this->actor.world.rot.y = this->actor.shape.rot.y;
        angle1 = player->actor.shape.rot.y + this->runAngle + 0x8000;

        // Actor_TestFloorInDirection is useless here (see comment below)
        if ((this->actor.bgCheckFlags & BGCHECKFLAG_WALL) ||
            !Actor_TestFloorInDirection(&this->actor, play, this->actor.speedXZ, this->actor.shape.rot.y)) {
            angle2 = (this->actor.bgCheckFlags & BGCHECKFLAG_WALL)
                         ? (this->actor.wallYaw - this->actor.yawTowardsPlayer) - this->runAngle
                         : 0;

            // This is probably meant to reverse direction if the edge of a floor is encountered, but does nothing
            // unless bgCheckFlags & 8 anyway, since angle2 = 0 otherwise
            if (ABS(angle2) > 0x2EE0) {
                this->runAngle = -this->runAngle;
            }
        }

        if (Actor_OtherIsTargeted(play, &this->actor)) {
            baseRange = 150.0f;
        }

        if (this->actor.xzDistToPlayer <= (60.0f + baseRange)) {
            Math_SmoothStepToF(&this->runSpeed, -4.0f, 1.0f, 1.5f, 0.0f);
        } else if ((80.0f + baseRange) < this->actor.xzDistToPlayer) {
            Math_SmoothStepToF(&this->runSpeed, 4.0f, 1.0f, 1.5f, 0.0f);
        } else {
            Math_SmoothStepToF(&this->runSpeed, 0.0f, 1.0f, 6.65f, 0.0f);
        }

        if (this->runSpeed != 0.0f) {
            this->actor.world.pos.x += Math_SinS(this->actor.shape.rot.y) * this->runSpeed;
            this->actor.world.pos.z += Math_CosS(this->actor.shape.rot.y) * this->runSpeed;
        }

        if (ABS(this->runSpeed) < ABS(this->actor.speedXZ)) {
            this->skelAnime.playSpeed = this->actor.speedXZ * 0.175f;
        } else {
            this->skelAnime.playSpeed = this->runSpeed * 0.175f;
        }

        this->skelAnime.playSpeed = CLAMP(this->skelAnime.playSpeed, -3.0f, 3.0f);
        animPrevFrame = this->skelAnime.curFrame;
        SkelAnime_Update(&this->skelAnime);
        animFrameSpeedDiff = this->skelAnime.curFrame - ABS(this->skelAnime.playSpeed);
        animSpeed = (f32)ABS(this->skelAnime.playSpeed);

        if ((animPrevFrame != (s32)this->skelAnime.curFrame) && (animFrameSpeedDiff <= 0) &&
            (animSpeed + animPrevFrame > 0)) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_WALK);
            Actor_SpawnFloorDustRing(play, &this->actor, &this->actor.world.pos, 20.0f, 3, 3.0f, 50, 50, true);
        }

        if ((play->gameplayFrames & 95) == 0) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
        }

        if ((Math_CosS(angle1 - this->actor.shape.rot.y) < -0.85f) && !Actor_OtherIsTargeted(play, &this->actor) &&
            (this->actor.xzDistToPlayer <= 80.0f) && EnWf_CanChooseSlash(this)) {
            EnWf_SetupSlash(this);
        } else {
            this->actionTimer--;

            if (this->actionTimer == 0) {
                if (Actor_OtherIsTargeted(play, &this->actor) && (Rand_ZeroOne() > 0.5f)) {
                    EnWf_SetupBackflipAway(this);
                } else {
                    EnWf_SetupWait(this);
                    this->actionTimer = (Rand_ZeroOne() * 3.0f) + 1.0f;
                }
            }
        }
    }
}

static bool EnWf_UsesThrust(TesseractCreatureAffix affix) {
    return affix == TESS_CREATURE_NEEDLEPOINT || affix == TESS_CREATURE_SECOND_THRUST;
}

static bool EnWf_UsesHeavyClaw(TesseractCreatureAffix affix) {
    return affix == TESS_CREATURE_HULKING || affix == TESS_CREATURE_GRIP;
}

static bool EnWf_UsesReachAttack(TesseractCreatureAffix affix) {
    return affix == TESS_CREATURE_LONGARMED || affix == TESS_CREATURE_BROADSIDE || EnWf_UsesThrust(affix);
}

static bool EnWf_SlashActive(TesseractCreatureAffix affix, s32 frame) {
    return (frame >= 9 && frame <= 12) || (!EnWf_UsesThrust(affix) && frame >= 17 && frame <= 19);
}

static void EnWf_SlashTell(EnWf* this, PlayState* play) {
    Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
    Actor_SpawnFloorDustRing(play, &this->actor, &this->actor.world.pos, 24, 4, 2.4f, 150, 15, false);
    Tesseract_CreatureTell(play, &this->actor);
}

static void EnWf_FeignSlash(EnWf* this, PlayState* play) {
    if (this->actionTimer > 0) {
        if (--this->actionTimer == 0) {
            EnWf_SetupSlash(this);
            EnWf_SlashTell(this, play);
        } else {
            SkelAnime_Update(&this->skelAnime);
        }
        return;
    }

    if (this->skelAnime.curFrame == 0.0f) EnWf_SlashTell(this, play);
    if (SkelAnime_Update(&this->skelAnime)) {
        Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -2.0f);
        this->actionTimer = 12;
    }
}

static void EnWf_SlashRecovery(EnWf* this, PlayState* play) {
    (void)play;
    SkelAnime_Update(&this->skelAnime);
    if (!(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || --this->actionTimer == 0) {
        EnWf_SetupWait(this);
    }
}

static void EnWf_SetupSlashRecovery(EnWf* this, s32 ticks) {
    Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -3.0f);
    this->action = WOLFOS_ACTION_BREATHLESS_RECOVER;
    this->actionTimer = ticks;
    EnWf_SetupAction(this, EnWf_SlashRecovery);
}

enum { WOLFOS_RESTLESS_STAMINA = 36 };

void EnWf_SetupSlash(EnWf* this) {
    TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    Animation_PlayOnce(&this->skelAnime, &gWolfosSlashingAnim);
    this->colliderSpheres.base.atFlags &= ~AT_BOUNCED;
    this->actor.shape.rot.y = this->actor.yawTowardsPlayer;
    this->actor.speedXZ = 0.0f;
    if (affix == TESS_CREATURE_FRONTBREAKER || affix == TESS_CREATURE_WARDSEEKER ||
        affix == TESS_CREATURE_BACKBITER) this->riphunterSlash = false;
    if ((affix == TESS_CREATURE_FEIGNING || affix == TESS_CREATURE_SPLIT_TELL) &&
        this->action != WOLFOS_ACTION_FEIGN_SLASH) {
        this->action = WOLFOS_ACTION_FEIGN_SLASH;
        this->actionTimer = 0;
        this->slashStatus = 0;
        this->colliderSpheres.base.atFlags &= ~AT_HIT;
        this->skelAnime.endFrame = 6.0f;
        EnWf_SetupAction(this, EnWf_FeignSlash);
        return;
    }
    this->action = WOLFOS_ACTION_SLASH;
    if (affix == TESS_CREATURE_RESTLESS) this->affixCooldown = WOLFOS_RESTLESS_STAMINA;
    this->dimmingSlashSpent = false;
    if (affix == TESS_CREATURE_ECHOING) {
        if (this->echoingPhase != WOLFOS_ECHOING_PURSUIT) this->echoingPhase = WOLFOS_ECHOING_TRACKING;
        this->slashStatus = 0;
    }
    if (affix == TESS_CREATURE_MOONSTRUCK) {
        this->moonstruckLow = this->moonstruckNextLow;
        this->moonstruckRegistered = false;
        this->slashStatus = 0;
    }
    if (affix == TESS_CREATURE_BROKEN_PATTERN) {
        this->brokenPatternTarget = NULL;
        this->brokenPatternRegistered = false;
    }
    ++this->slashSequence;
    this->actionTimer = 7;
    this->skelAnime.endFrame = 20.0f;
    if (affix == TESS_CREATURE_BREATHLESS) {
        this->breathlessOpening = !this->breathlessSpent;
        if (this->breathlessOpening) this->skelAnime.playSpeed = 1.8f;
    } else if (affix == TESS_CREATURE_DEEP_BREATH) {
        this->skelAnime.playSpeed = 0.60f;
    }
    if (affix == TESS_CREATURE_THIRD_BEAT) {
        this->thirdBeatStrong = this->thirdBeatAttacks == 2;
        this->thirdBeatRegistered = false;
        const u8 effect = this->thirdBeatStrong ? HIT_SPECIAL_EFFECT_KNOCKBACK : HIT_SPECIAL_EFFECT_NONE;
        this->colliderSpheresElements[0].info.toucher.effect = effect;
        this->colliderSpheresElements[1].info.toucher.effect = effect;
    }

    this->packQuickSlash = Tesseract_CreatureQuickSlash(&this->actor);
    if (this->packQuickSlash) {
        this->skelAnime.playSpeed = 1.5f;
        Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
    }
    if (affix == TESS_CREATURE_CINDERING || affix == TESS_CREATURE_PENUMBRA) {
        this->skelAnime.playSpeed = 0.60f;
        this->affixFlankSlash = false;
    }
    if (affix == TESS_CREATURE_CREEPING || affix == TESS_CREATURE_CRACKED_FLOOR) {
        this->actor.world.rot.y = this->actor.shape.rot.y;
        this->skelAnime.playSpeed = affix == TESS_CREATURE_CREEPING ? 0.48f : 0.63f;
        this->affixSlashContact = false;
        this->affixTremor = false;
        this->colliderSpheres.base.atFlags &= ~AT_HIT;
        if (affix == TESS_CREATURE_CRACKED_FLOOR) {
            this->colliderSpheresElements[0].info.toucher.damage = 6;
            this->colliderSpheresElements[1].info.toucher.damage = 6;
        }
    }
    if (EnWf_UsesHeavyClaw(affix)) {
        this->skelAnime.playSpeed = 0.55f;
        this->colliderSpheresElements[0].info.toucher.effect = HIT_SPECIAL_EFFECT_KNOCKBACK;
        this->colliderSpheresElements[1].info.toucher.effect = HIT_SPECIAL_EFFECT_KNOCKBACK;
    } else if (affix == TESS_CREATURE_BROADSIDE) {
        this->skelAnime.playSpeed = 0.65f;
    } else if (EnWf_UsesThrust(affix)) {
        if (affix == TESS_CREATURE_SECOND_THRUST) {
            this->thrustPhase = WOLFOS_THRUST_FIRST;
            this->thrustWait = 0;
            this->affixSlashContact = false;
            this->colliderSpheres.base.atFlags &= ~AT_HIT;
        }
        this->skelAnime.playSpeed = 0.70f;
        this->skelAnime.endFrame = 14.0f;
        this->actionTimer = 0;
        this->actor.world.rot.y = this->actor.shape.rot.y;
    }
    EnWf_SetupAction(this, EnWf_Slash);
}

enum {
    WOLFOS_ECHOING_TELL_UPDATES = 18,
    WOLFOS_ECHOING_PURSUIT_UPDATES = 90,
};

static bool EnWf_EchoingReady(const EnWf* this, PlayState* play) {
    const Actor* actor = &this->actor;
    return actor->params == WOLFOS_NORMAL && (actor->bgCheckFlags & BGCHECKFLAG_GROUND) &&
           !(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) && !actor->freezeTimer &&
           Tesseract_CreatureAffix(actor) == TESS_CREATURE_ECHOING && Tesseract_IsEncounterMember(actor) &&
           Tesseract_FieldActive(play) && !Tesseract_TrialRunning();
}

static bool EnWf_EchoingInReach(EnWf* this, PlayState* play) {
    const Actor* actor = &this->actor;
    return actor->xzDistToPlayer < 90.0f && fabsf(actor->yDistToPlayer) <= 38.0f &&
           !Actor_OtherIsTargeted(play, &this->actor) &&
           Tesseract_CreatureLane(play, &actor->world.pos, actor->yawTowardsPlayer, actor->xzDistToPlayer);
}

static void EnWf_EchoingTell(EnWf* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    if (--this->actionTimer == 0) {
        const s16 yaw = this->actor.shape.rot.y;
        EnWf_SetupSlash(this);
        this->actor.shape.rot.y = this->actor.world.rot.y = yaw;
        this->echoingPhase = WOLFOS_ECHOING_REPLAY;
    } else if (this->actionTimer == WOLFOS_ECHOING_TELL_UPDATES / 2) {
        EnWf_SlashTell(this, play);
    }
}

static void EnWf_StartEchoingTell(EnWf* this, PlayState* play) {
    this->echoingPhase = WOLFOS_ECHOING_TELL;
    this->action = WOLFOS_ACTION_ECHOING_TELL;
    this->actionTimer = WOLFOS_ECHOING_TELL_UPDATES;
    this->slashStatus = 0;
    this->actor.speedXZ = 0.0f;
    this->actor.shape.rot.y = this->actor.world.rot.y = this->actor.yawTowardsPlayer;
    Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -3.0f);
    EnWf_SetupAction(this, EnWf_EchoingTell);
    EnWf_SlashTell(this, play);
}

static bool EnWf_FinishEchoingSlash(EnWf* this, PlayState* play) {
    const bool registered = this->echoingPhase == WOLFOS_ECHOING_REGISTERED;
    this->echoingPhase = WOLFOS_ECHOING_NONE;
    if (!registered || !EnWf_EchoingReady(this, play)) return false;

    if (EnWf_EchoingInReach(this, play)) {
        EnWf_StartEchoingTell(this, play);
    } else {
        this->echoingPhase = WOLFOS_ECHOING_PURSUIT;
        this->echoingPursuitTicks = WOLFOS_ECHOING_PURSUIT_UPDATES;
        EnWf_SetupRunAtPlayer(this, play);
    }
    return true;
}

static bool EnWf_SecondThrust(EnWf* this, PlayState* play) {
    Actor* actor = &this->actor;
    if (this->affixSlashContact || !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || actor->freezeTimer ||
        (actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) || !Tesseract_FieldActive(play) ||
        Player_InCsMode(play) || Tesseract_TrialRunning() || play->roomCtx.status ||
        play->transitionTrigger || play->transitionMode) return false;

    // Wait only for an actual near miss to settle. A blocked claw or ordinary whiff never chains.
    if (this->thrustPhase == WOLFOS_THRUST_WITNESSED && this->thrustWait < 6) {
        ++this->thrustWait;
        return true;
    }
    if (this->thrustPhase != WOLFOS_THRUST_DODGED || !Actor_IsFacingPlayer(actor, 0x3000) ||
        !Tesseract_CreatureLane(play, &actor->world.pos, actor->yawTowardsPlayer, 54.0f)) return false;
    this->thrustPhase = WOLFOS_THRUST_REPLY;
    Animation_Change(&this->skelAnime, &gWolfosSlashingAnim, 1.0f, 4.0f, 14.0f, ANIMMODE_ONCE, -3.0f);
    this->affixYaw = actor->yawTowardsPlayer;
    EnWf_SlashTell(this, play);
    return true;
}

void EnWf_Slash(EnWf* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    s16 shapeAngleDiff = player->actor.shape.rot.y - this->actor.shape.rot.y;
    s16 yawAngleDiff = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;
    s32 curFrame = this->skelAnime.curFrame;
    TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    if (affix == TESS_CREATURE_BROKEN_PATTERN && !this->brokenPatternRegistered) {
        this->brokenPatternTarget = &player->actor;
    }
    bool heavy = affix == TESS_CREATURE_CRACKED_FLOOR;
    const bool deepBreath = affix == TESS_CREATURE_DEEP_BREATH;

    shapeAngleDiff = ABS(shapeAngleDiff);
    yawAngleDiff = ABS(yawAngleDiff);
    this->actor.speedXZ = 0.0f;

    if (this->packQuickSlash && curFrame >= 7) {
        this->packQuickSlash = false;
        this->skelAnime.playSpeed = 1.0f;
    }
    if (affix == TESS_CREATURE_MARKED) {
        if (this->skelAnime.curFrame == 0.0f && Tesseract_MarkedAttacksFast(play, &this->actor)) {
            this->skelAnime.playSpeed = 1.5f;
            EnWf_SlashTell(this, play);
        } else if (curFrame >= 8 && this->skelAnime.playSpeed > 1.0f) {
            // Keep both native active windows and their claw sweeps at stock speed.
            this->skelAnime.playSpeed = 1.0f;
        }
    }
    if (affix == TESS_CREATURE_WOUNDTIGHT) {
        if (!this->woundtightCalled && curFrame == 0) {
            this->woundtightCalled = true;
            this->skelAnime.playSpeed = 2.0f;
            EnWf_SlashTell(this, play);
        } else if (curFrame >= 7 && this->skelAnime.playSpeed > 1.0f) {
            this->skelAnime.playSpeed = 1.0f;
        }
    }
    if (affix == TESS_CREATURE_BREATHLESS && this->breathlessOpening) {
        if (this->skelAnime.curFrame == 0.0f) EnWf_SlashTell(this, play);
        if (curFrame >= 7) this->skelAnime.playSpeed = 1.0f;
    }
    if (deepBreath) {
        if (this->skelAnime.curFrame == 0.0f) EnWf_SlashTell(this, play);
        if (curFrame >= 8) this->skelAnime.playSpeed = 1.0f;
    }
    if (affix == TESS_CREATURE_THIRD_BEAT && this->thirdBeatStrong) {
        if (this->skelAnime.curFrame == 0.0f) {
            this->skelAnime.playSpeed = 0.60f;
            EnWf_SlashTell(this, play);
        } else if (curFrame >= 8) {
            this->skelAnime.playSpeed = 1.0f;
        }
    }
    if (affix == TESS_CREATURE_PENUMBRA && curFrame == 0) {
        this->affixFlankSlash = Tesseract_CreatureFlank(&this->actor, &player->actor);
    }
    if (affix == TESS_CREATURE_CINDERING || (affix == TESS_CREATURE_PENUMBRA && this->affixFlankSlash)) {
        if (curFrame < 8 && play->gameplayFrames % 4 == 0) {
            Tesseract_CreatureElementTell(play, &this->actor);
        }
    }
    if ((affix == TESS_CREATURE_CINDERING || affix == TESS_CREATURE_PENUMBRA) && curFrame >= 8) {
        this->skelAnime.playSpeed = 1.0f;
    }
    if ((affix == TESS_CREATURE_CREEPING || heavy) && curFrame < 8) {
        if (curFrame <= 1) Tesseract_CreatureTell(play, &this->actor);
        if (affix == TESS_CREATURE_CREEPING && this->actor.xzDistToPlayer > 46 &&
            Tesseract_CreatureLane(play, &this->actor.world.pos, this->actor.world.rot.y, 8)) {
            this->actor.speedXZ = 2.1f;
        }
    } else if (affix == TESS_CREATURE_CREEPING || heavy) {
        this->skelAnime.playSpeed = 1.0f;
    }
    if (EnWf_UsesHeavyClaw(affix) || EnWf_UsesReachAttack(affix)) {
        if (affix == TESS_CREATURE_SECOND_THRUST && this->thrustPhase == WOLFOS_THRUST_REPLY && curFrame < 9) {
            Math_ScaledStepToS(&this->actor.shape.rot.y, this->affixYaw, 0x1000);
            this->actor.world.rot.y = this->actor.shape.rot.y;
        }
        if (curFrame <= 1) Tesseract_CreatureTell(play, &this->actor);
        if (curFrame >= 8 && affix != TESS_CREATURE_BROADSIDE) this->skelAnime.playSpeed = 1.0f;
        if (EnWf_UsesThrust(affix) && (affix == TESS_CREATURE_NEEDLEPOINT || this->thrustPhase != WOLFOS_THRUST_REPLY) &&
            curFrame >= 8 && curFrame < 12 &&
            Tesseract_CreatureLane(play, &this->actor.world.pos, this->actor.world.rot.y, 14.0f)) {
            this->actor.speedXZ = 3.5f;
        }
    }
    if (affix == TESS_CREATURE_SECOND_THRUST && curFrame >= 14 && EnWf_SecondThrust(this, play)) {
        this->slashStatus = 0;
        return;
    }
    if (heavy && curFrame >= 20 && !this->affixSlashContact && !this->affixTremor && this->affixCooldown == 0) {
        this->affixTremor = true;
        this->affixCooldown = 70;
        Tesseract_CreatureHazard(play, &this->actor, this->actor.world.rot.y);
    }

    if (affix == TESS_CREATURE_BACKBITER && this->riphunterSlash && curFrame < 9) {
        if (!(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
            (this->actor.flags & ACTOR_FLAG_ATTACHED_TO_ARROW) || Player_InCsMode(play)) {
            this->riphunterSlash = false;
            this->slashStatus = 0;
            EnWf_SetupWait(this);
            return;
        }
        Math_ScaledStepToS(&this->actor.shape.rot.y, this->affixYaw, 0x500);
        this->actor.world.rot.y = this->actor.shape.rot.y;
    }
    if (EnWf_SlashActive(affix, curFrame)) {
        if (this->slashStatus == 0) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_ATTACK);
        }

        this->slashStatus = 1;
    } else {
        this->slashStatus = 0;
    }
    if ((affix == TESS_CREATURE_DRY_WELLSPRING || affix == TESS_CREATURE_STOLEN_BREATH) &&
        curFrame < 8 && play->gameplayFrames % 4 == 0) {
        Tesseract_CreatureElementTell(play, &this->actor);
    }
    if (affix == TESS_CREATURE_BITTER_WIND) {
        u8 effect = curFrame >= 17 ? HIT_SPECIAL_EFFECT_KNOCKBACK : HIT_SPECIAL_EFFECT_NONE;
        this->colliderSpheresElements[0].info.toucher.effect = effect;
        this->colliderSpheresElements[1].info.toucher.effect = effect;
        if (curFrame >= 13 && curFrame < 17 && play->gameplayFrames % 3 == 0) {
            Tesseract_CreatureElementTell(play, &this->actor);
        }
    }

    if (this->riphunterSlash) {
        if (SkelAnime_Update(&this->skelAnime)) {
            this->riphunterSlash = false;
            this->slashStatus = 0;
            EnWf_SetupWait(this);
        }
        return;
    }

    if ((!deepBreath && !heavy && !EnWf_UsesReachAttack(affix) && (curFrame == 15) &&
         !Actor_IsTargeted(play, &this->actor) &&
         (!Actor_IsFacingPlayer(&this->actor, 0x2000) || (this->actor.xzDistToPlayer >= 100.0f))) ||
        SkelAnime_Update(&this->skelAnime)) {
        if (deepBreath) {
            // Both claw windows are part of this slash. Recover before any new attack.
            if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
                EnWf_SetupSlashRecovery(this, 18);
                this->skelAnime.playSpeed = 0.5f;
            } else {
                EnWf_SetupWait(this);
            }
        } else if ((curFrame != 15) && (this->actionTimer != 0)) {
            this->actor.shape.rot.y += (s16)(3276.0f * (1.5f + (this->actionTimer - 4) * 0.4f));
            Actor_SpawnFloorDustRing(play, &this->actor, &this->actor.world.pos, 15.0f, 1, 2.0f, 50, 50, true);
            this->actionTimer--;
        } else if (affix == TESS_CREATURE_ECHOING && EnWf_FinishEchoingSlash(this, play)) {
            // A second active claw window is still part of the same slash.
            return;
        } else if (affix == TESS_CREATURE_BREATHLESS && this->breathlessOpening && this->breathlessSpent &&
                   curFrame >= 20 && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
            this->breathlessOpening = false;
            EnWf_SetupSlashRecovery(this, 24);
        } else if (!Actor_IsFacingPlayer(&this->actor, 0x1554) && (curFrame != 15)) {
            EnWf_SetupWait(this);
            this->actionTimer = (Rand_ZeroOne() * 5.0f) + 5.0f;

            if (yawAngleDiff > 13000) {
                this->unk_2E2 = 7;
            }
        } else if ((Rand_ZeroOne() > 0.7f) || (this->actor.xzDistToPlayer >= 120.0f)) {
            EnWf_SetupWait(this);
            this->actionTimer = (Rand_ZeroOne() * 5.0f) + 5.0f;
        } else {
            this->actor.world.rot.y = this->actor.yawTowardsPlayer;

            if (Rand_ZeroOne() > 0.7f) {
                EnWf_SetupSidestep(this, play);
            } else if (shapeAngleDiff <= 10000) {
                if (yawAngleDiff > 16000) {
                    this->actor.world.rot.y = this->actor.yawTowardsPlayer;
                    EnWf_SetupRunAroundPlayer(this);
                } else {
                    EnWf_ChangeAction(play, this, true);
                }
            } else {
                EnWf_SetupRunAroundPlayer(this);
            }
        }
    }
}

void EnWf_SetupRecoilFromBlockedSlash(EnWf* this) {
    f32 endFrame = 1.0f;

    if ((s32)this->skelAnime.curFrame >= 16) {
        endFrame = 15.0f;
    }

    Animation_Change(&this->skelAnime, &gWolfosSlashingAnim, -0.5f, this->skelAnime.curFrame - 1.0f, endFrame,
                     ANIMMODE_ONCE_INTERP, 0.0f);
    this->action = WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH;
    this->slashStatus = 0;
    EnWf_SetupAction(this, EnWf_RecoilFromBlockedSlash);
}

void EnWf_RecoilFromBlockedSlash(EnWf* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    s16 angle1 = player->actor.shape.rot.y - this->actor.shape.rot.y;
    s16 angle2 = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;

    angle1 = ABS(angle1);
    angle2 = ABS(angle2);

    if (SkelAnime_Update(&this->skelAnime)) {
        const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
        if (affix == TESS_CREATURE_ECHOING && EnWf_FinishEchoingSlash(this, play)) return;
        if (affix == TESS_CREATURE_DEEP_BREATH) {
            EnWf_SetupWait(this);
        } else if (!Actor_IsFacingPlayer(&this->actor, 0x1554)) {
            EnWf_SetupWait(this);
            this->actionTimer = (Rand_ZeroOne() * 5.0f) + 5.0f;

            if (angle2 > 0x32C8) {
                this->unk_2E2 = 30;
            }
        } else {
            if ((Rand_ZeroOne() > 0.7f) || (this->actor.xzDistToPlayer >= 120.0f)) {
                EnWf_SetupWait(this);
                this->actionTimer = (Rand_ZeroOne() * 5.0f) + 5.0f;
            } else {
                this->actor.world.rot.y = this->actor.yawTowardsPlayer;

                if (Rand_ZeroOne() > 0.7f) {
                    EnWf_SetupSidestep(this, play);
                } else if (angle1 <= 0x2710) {
                    if (angle2 > 0x3E80) {
                        this->actor.world.rot.y = this->actor.yawTowardsPlayer;
                        EnWf_SetupRunAroundPlayer(this);
                    } else {
                        EnWf_ChangeAction(play, this, true);
                    }
                } else {
                    EnWf_SetupRunAroundPlayer(this);
                }
            }
        }
    }
}

static void EnWf_TickHollowStepDecoy(EnWf* this, PlayState* play);

void EnWf_SetupBackflipAway(EnWf* this) {
    if (!this->afterimageActive && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) &&
        Tesseract_CreatureAffix(&this->actor) == TESS_CREATURE_HOLLOW_STEP) {
        this->hollowStepPhase = WOLFOS_HOLLOW_STEP_STARTING;
    }
    Animation_MorphToPlayOnce(&this->skelAnime, &gWolfosBackflippingAnim, -3.0f);
    this->actor.speedXZ = -6.0f;
    this->actor.shape.rot.y = this->actor.world.rot.y = this->actor.yawTowardsPlayer;
    this->actionTimer = 0;
    this->unk_300 = true;
    this->action = WOLFOS_ACTION_BACKFLIP_AWAY;
    Audio_PlayActorSound2(&this->actor, NA_SE_EN_STAL_JUMP);
    EnWf_SetupAction(this, EnWf_BackflipAway);
}

void EnWf_BackflipAway(EnWf* this, PlayState* play) {
    EnWf_TickHollowStepDecoy(this, play);
    if (SkelAnime_Update(&this->skelAnime)) {
        if (!Actor_OtherIsTargeted(play, &this->actor) && (this->actor.xzDistToPlayer < 170.0f) &&
            (this->actor.xzDistToPlayer > 140.0f) && (Rand_ZeroOne() < 0.2f)) {
            EnWf_SetupRunAtPlayer(this, play);
        } else if ((play->gameplayFrames % 2) != 0) {
            EnWf_SetupSidestep(this, play);
        } else {
            EnWf_SetupWait(this);
        }
    }
    if ((play->state.frames & 95) == 0) {
        Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
    }
}

void EnWf_SetupStunned(EnWf* this) {
    this->soundingTurning = false;
    this->staggerDebtRecovery = 0;

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        this->actor.speedXZ = 0.0f;
    }

    Audio_PlayActorSound2(&this->actor, NA_SE_EN_GOMA_JR_FREEZE);
    Animation_PlayOnceSetSpeed(&this->skelAnime, &gWolfosDamagedAnim, 0.0f);
    this->action = WOLFOS_ACTION_STUNNED;
    EnWf_SetupAction(this, EnWf_Stunned);
}

void EnWf_Stunned(EnWf* this, PlayState* play) {
    if (this->actor.colorFilterTimer > 0 && Tesseract_CreatureDominant(play, &this->actor)) {
        --this->actor.colorFilterTimer;
    }
    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) {
        this->actor.speedXZ = 0.0f;
    }

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        if (this->actor.speedXZ < 0.0f) {
            this->actor.speedXZ += 0.05f;
        }

        this->unk_300 = false;
    }

    if ((this->actor.colorFilterTimer == 0) && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
        if (this->actor.colChkInfo.health == 0) {
            EnWf_SetupDie(this);
        } else {
            EnWf_ChangeAction(play, this, true);
        }
    }
}

void EnWf_SetupDamaged(EnWf* this) {
    this->soundingTurning = false;
    this->staggerDebtRecovery = 0;

    Animation_MorphToPlayOnce(&this->skelAnime, &gWolfosDamagedAnim, -4.0f);

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        this->unk_300 = false;
        this->actor.speedXZ = Tesseract_CreatureAffix(&this->actor) == TESS_CREATURE_ANCHORFOOT ? -1.0f : -4.0f;
    } else {
        this->unk_300 = true;
    }

    this->unk_2E2 = 0;
    this->actor.world.rot.y = this->actor.yawTowardsPlayer;
    Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_DAMAGE);
    this->action = WOLFOS_ACTION_DAMAGED;
    EnWf_SetupAction(this, EnWf_Damaged);
}

void EnWf_Damaged(EnWf* this, PlayState* play) {
    s16 angleToWall;

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) {
        this->actor.speedXZ = 0.0f;
    }

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        if (this->actor.speedXZ < 0.0f) {
            this->actor.speedXZ += 0.05f;
        }

        this->unk_300 = false;
    }

    TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    const bool sounding = affix == TESS_CREATURE_SOUNDING && this->soundingTurning &&
                          Tesseract_FieldActive(play) && !Tesseract_TrialRunning();
    Math_SmoothStepToS(&this->actor.shape.rot.y, sounding ? this->soundingYaw : this->actor.yawTowardsPlayer, 1,
                       sounding ? 9000 : 4500, 0);

    if (affix != TESS_CREATURE_STEADFAST && affix != TESS_CREATURE_GROUNDED) {
        this->skelAnime.playSpeed = Tesseract_CreatureDominant(play, &this->actor) ? 1.5f : 1.0f;
    }
    bool finished = false;
    if (this->hauntboundPending) {
        if (affix != TESS_CREATURE_HAUNTBOUND || !Tesseract_FieldActive(play) || Tesseract_TrialRunning()) {
            this->hauntboundPending = false;
        } else {
            if (!SkelAnime_Update(&this->skelAnime)) return;
            this->hauntboundPending = false;
            finished = true;
            if (EnWf_StartHauntboundDrift(this, play)) return;
        }
    }

    if (this->staggerDebtRecovery) {
        if (affix != TESS_CREATURE_STAGGER_DEBT || !Tesseract_FieldActive(play) || Tesseract_TrialRunning()) {
            this->staggerDebtRecovery = 0;
        } else {
            if (!SkelAnime_Update(&this->skelAnime) || !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
                (this->actor.colorFilterTimer && (this->actor.colorFilterParams & 0x4000))) return;
            this->actor.speedXZ = 0.0f;
            --this->staggerDebtRecovery;
            this->staggerDebtExposed = true;
            return;
        }
    }

    if (!EnWf_ChangeAction(play, this, false) && (finished || SkelAnime_Update(&this->skelAnime))) {
        if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
            angleToWall = this->actor.wallYaw - this->actor.shape.rot.y;
            angleToWall = ABS(angleToWall);

            if ((this->actor.bgCheckFlags & BGCHECKFLAG_WALL) && (ABS(angleToWall) < 12000) &&
                (this->actor.xzDistToPlayer < 120.0f)) {
                EnWf_SetupSomersaultAndAttack(this);
            } else if (!EnWf_DodgeRanged(play, this)) {
                if ((this->actor.xzDistToPlayer <= 80.0f) && !Actor_OtherIsTargeted(play, &this->actor) &&
                    ((play->gameplayFrames % 8) != 0)) {
                    EnWf_SetupSlash(this);
                } else if (Rand_ZeroOne() > 0.5f) {
                    EnWf_SetupWait(this);
                    this->actionTimer = (Rand_ZeroOne() * 5.0f) + 5.0f;
                    this->unk_2E2 = 30;
                } else {
                    EnWf_SetupBackflipAway(this);
                }
            }
        }
    }
}

void EnWf_SetupSomersaultAndAttack(EnWf* this) {
    f32 lastFrame = Animation_GetLastFrame(&gWolfosBackflippingAnim);

    Animation_Change(&this->skelAnime, &gWolfosBackflippingAnim, -1.0f, lastFrame, 0.0f, ANIMMODE_ONCE, -3.0f);
    this->actionTimer = 0;
    this->unk_300 = false;
    this->action = WOLFOS_ACTION_TURN_TOWARDS_PLAYER;
    this->actor.speedXZ = 6.5f;
    this->actor.velocity.y = 15.0f;
    Audio_PlayActorSound2(&this->actor, NA_SE_EN_STAL_JUMP);
    this->actor.world.rot.y = this->actor.shape.rot.y;
    EnWf_SetupAction(this, EnWf_SomersaultAndAttack);
}

void EnWf_SomersaultAndAttack(EnWf* this, PlayState* play) {
    Math_SmoothStepToS(&this->actor.shape.rot.y, this->actor.yawTowardsPlayer, 1, 4000, 1);

    if (this->actor.velocity.y >= 5.0f) {
        //! @bug unk_4C8 and unk_4BC are used but not set (presumably intended to be feet positions like other actors)
        func_800355B8(play, &this->unk_4C8);
        func_800355B8(play, &this->unk_4BC);
    }

    bool animationDone = SkelAnime_Update(&this->skelAnime);
    TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    bool landed = this->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH;
    bool quickLanding = affix == TESS_CREATURE_LIGHTFOOT && landed;
    if (affix == TESS_CREATURE_RIMECLAD && landed) {
        Tesseract_CreatureHazard(play, &this->actor, this->actor.shape.rot.y);
    }
    if ((animationDone || quickLanding) && (this->actor.bgCheckFlags & (1 | 2))) {
        this->actor.world.rot.y = this->actor.shape.rot.y = this->actor.yawTowardsPlayer;
        this->actor.shape.rot.x = 0;
        this->actor.speedXZ = this->actor.velocity.y = 0.0f;
        this->actor.world.pos.y = this->actor.floorHeight;

        if (!Actor_OtherIsTargeted(play, &this->actor)) {
            EnWf_SetupSlash(this);
        } else {
            EnWf_SetupWait(this);
        }
    }
}

void EnWf_SetupBlocking(EnWf* this) {
    f32 lastFrame = Animation_GetLastFrame(&gWolfosBlockingAnim);
    const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    bool plated = affix == TESS_CREATURE_PLATED;

    // The native guard animation can restart in place without leaving the stance.
    if (affix == TESS_CREATURE_IRON_RING && this->action != WOLFOS_ACTION_BLOCKING) {
        this->ironRingSpent = false;
    }

    if (this->slashStatus != 0) {
        this->slashStatus = -1;
    }

    // A normal guard can start on the very update that ends a nock brace.
    this->nockBrace = false;
    if (plated && this->action != WOLFOS_ACTION_BLOCKING) {
        for (s32 i = 2; i < ARRAY_COUNT(this->colliderSpheresElements); ++i) {
            u32 flags = sJntSphItemsInit[i].info.bumper.dmgFlags;
            flags &= ~(DMG_ARROW | DMG_SLINGSHOT | DMG_BOOMERANG | DMG_HOOKSHOT);
            this->colliderSpheresElements[i].info.bumper.dmgFlags = flags | TESS_CREATURE_LIGHT_PROJECTILE;
        }
    }
    this->actor.speedXZ = 0.0f;
    this->action = WOLFOS_ACTION_BLOCKING;
    this->actionTimer = plated ? 32 : 10;

    Animation_Change(&this->skelAnime, &gWolfosBlockingAnim, 0.0f, 0.0f, lastFrame, ANIMMODE_ONCE_INTERP, -4.0f);
    EnWf_SetupAction(this, EnWf_Blocking);
}

void EnWf_Blocking(EnWf* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    s32 pad;

    const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    if (affix == TESS_CREATURE_SPLIT_SHIELD) {
        Tesseract_TurnSplitShield(play, &this->actor);
    } else if (affix == TESS_CREATURE_LUMINOUS && play->gameplayFrames % 6 == 0) {
        Tesseract_CreatureElementTell(play, &this->actor);
    }
    if (this->actionTimer != 0) {
        this->actionTimer--;
    } else {
        this->skelAnime.playSpeed = 1.0f;
    }

    if (SkelAnime_Update(&this->skelAnime)) {
        s16 yawDiff = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;

        if ((ABS(yawDiff) <= 0x4000) && (this->actor.xzDistToPlayer < 60.0f) &&
            (ABS(this->actor.yDistToPlayer) < 50.0f)) {
            if (func_800354B4(play, &this->actor, 100.0f, 10000, 0x4000, this->actor.shape.rot.y)) {
                if (player->meleeWeaponAnimation == 0x11) {
                    EnWf_SetupBlocking(this);
                } else if ((play->gameplayFrames % 2) != 0) {
                    EnWf_SetupBlocking(this);
                } else {
                    EnWf_SetupBackflipAway(this);
                }

            } else {
                s16 angleFacingLink = player->actor.shape.rot.y - this->actor.shape.rot.y;

                if (!Actor_OtherIsTargeted(play, &this->actor) &&
                    (((play->gameplayFrames % 2) != 0) || (ABS(angleFacingLink) < 0x38E0))) {
                    const bool offbeat = this->offbeatPhase == WOLFOS_OFFBEAT_GUARDED;
                    EnWf_SetupSlash(this);
                    if (offbeat) this->offbeatPhase = WOLFOS_OFFBEAT_COUNTER;
                } else {
                    EnWf_SetupRunAroundPlayer(this);
                }
            }
        } else {
            EnWf_SetupRunAroundPlayer(this);
        }
    } else if (this->actionTimer == 0) {
        if (func_800354B4(play, &this->actor, 100.0f, 10000, 0x4000, this->actor.shape.rot.y)) {
            if (player->meleeWeaponAnimation == 0x11) {
                EnWf_SetupBlocking(this);
            } else if ((play->gameplayFrames % 2) != 0) {
                EnWf_SetupBlocking(this);
            } else {
                EnWf_SetupBackflipAway(this);
            }
        }
    }
}

void EnWf_SetupSidestep(EnWf* this, PlayState* play) {
    s16 angle;
    Player* player;
    f32 lastFrame = Animation_GetLastFrame(&gWolfosRunningAnim);

    Animation_Change(&this->skelAnime, &gWolfosRunningAnim, 1.0f, 0.0f, lastFrame, ANIMMODE_LOOP_INTERP, -4.0f);

    player = GET_PLAYER(play);
    angle = player->actor.shape.rot.y + this->runAngle;

    if (Math_SinS(angle - this->actor.yawTowardsPlayer) > 0.0f) {
        this->runAngle = 16000;
    } else if (Math_SinS(angle - this->actor.yawTowardsPlayer) < 0.0f) {
        this->runAngle = -16000;
    } else if (Rand_ZeroOne() > 0.5f) {
        this->runAngle = 16000;
    } else {
        this->runAngle = -16000;
    }

    this->skelAnime.playSpeed = this->actor.speedXZ = 6.0f;
    this->skelAnime.playSpeed *= 0.175f;
    this->actor.world.rot.y = this->actor.shape.rot.y;
    this->runSpeed = 0.0f;
    this->actionTimer = (Rand_ZeroOne() * 10.0f) + 5.0f;
    this->action = WOLFOS_ACTION_SIDESTEP;

    EnWf_SetupAction(this, EnWf_Sidestep);
}

void EnWf_Sidestep(EnWf* this, PlayState* play) {
    s16 angleDiff1;
    Player* player = GET_PLAYER(play);
    s32 animPrevFrame;
    s32 animFrameSpeedDiff;
    s32 animSpeed;
    f32 baseRange = 0.0f;

    Math_SmoothStepToS(&this->actor.shape.rot.y, this->actor.yawTowardsPlayer + this->runAngle, 1, 3000, 1);

    // Actor_TestFloorInDirection is useless here (see comment below)
    if ((this->actor.bgCheckFlags & BGCHECKFLAG_WALL) ||
        !Actor_TestFloorInDirection(&this->actor, play, this->actor.speedXZ, this->actor.shape.rot.y)) {
        s16 angle = (this->actor.bgCheckFlags & BGCHECKFLAG_WALL)
                        ? (this->actor.wallYaw - this->actor.yawTowardsPlayer) - this->runAngle
                        : 0;

        // This is probably meant to reverse direction if the edge of a floor is encountered, but does nothing
        // unless bgCheckFlags & 8 anyway, since angle = 0 otherwise
        if (ABS(angle) > 0x2EE0) {
            this->runAngle = -this->runAngle;
        }
    }

    this->actor.world.rot.y = this->actor.shape.rot.y;

    if (Actor_OtherIsTargeted(play, &this->actor)) {
        baseRange = 150.0f;
    }

    if (this->actor.xzDistToPlayer <= (60.0f + baseRange)) {
        Math_SmoothStepToF(&this->runSpeed, -4.0f, 1.0f, 1.5f, 0.0f);
    } else if ((80.0f + baseRange) < this->actor.xzDistToPlayer) {
        Math_SmoothStepToF(&this->runSpeed, 4.0f, 1.0f, 1.5f, 0.0f);
    } else {
        Math_SmoothStepToF(&this->runSpeed, 0.0f, 1.0f, 6.65f, 0.0f);
    }

    if (this->runSpeed != 0.0f) {
        this->actor.world.pos.x += Math_SinS(this->actor.shape.rot.y) * this->runSpeed;
        this->actor.world.pos.z += Math_CosS(this->actor.shape.rot.y) * this->runSpeed;
    }

    if (ABS(this->runSpeed) < ABS(this->actor.speedXZ)) {
        this->skelAnime.playSpeed = this->actor.speedXZ * 0.175f;
    } else {
        this->skelAnime.playSpeed = this->runSpeed * 0.175f;
    }

    this->skelAnime.playSpeed = CLAMP(this->skelAnime.playSpeed, -3.0f, 3.0f);

    animPrevFrame = this->skelAnime.curFrame;
    SkelAnime_Update(&this->skelAnime);
    animFrameSpeedDiff = this->skelAnime.curFrame - ABS(this->skelAnime.playSpeed);
    animSpeed = (f32)ABS(this->skelAnime.playSpeed);

    if (!EnWf_ChangeAction(play, this, false)) {
        this->actionTimer--;

        if (this->actionTimer == 0) {
            angleDiff1 = player->actor.shape.rot.y - this->actor.yawTowardsPlayer;
            angleDiff1 = ABS(angleDiff1);

            if (angleDiff1 >= 0x3A98) {
                EnWf_SetupWait(this);
                this->actionTimer = (Rand_ZeroOne() * 3.0f) + 1.0f;
            } else {
                Player* player2 = GET_PLAYER(play);
                s16 angleDiff2 = player2->actor.shape.rot.y - this->actor.yawTowardsPlayer;

                this->actor.world.rot.y = this->actor.shape.rot.y;

                if ((this->actor.xzDistToPlayer <= 80.0f) && !Actor_OtherIsTargeted(play, &this->actor) &&
                    (((play->gameplayFrames % 4) == 0) || (ABS(angleDiff2) < 0x38E0)) &&
                    EnWf_CanChooseSlash(this)) {
                    EnWf_SetupSlash(this);
                } else {
                    EnWf_SetupRunAtPlayer(this, play);
                }
            }
        }

        if ((animPrevFrame != (s32)this->skelAnime.curFrame) && (animFrameSpeedDiff <= 0) &&
            ((animSpeed + animPrevFrame) > 0)) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_WALK);
            Actor_SpawnFloorDustRing(play, &this->actor, &this->actor.world.pos, 20.0f, 3, 3.0f, 50, 50, true);
        }

        if ((play->gameplayFrames & 95) == 0) {
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
        }
    }
}

void EnWf_SetupDie(EnWf* this) {
    Animation_MorphToPlayOnce(&this->skelAnime, &gWolfosRearingUpFallingOverAnim, -4.0f);
    this->actor.world.rot.y = this->actor.yawTowardsPlayer;

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        this->unk_300 = false;
        this->actor.speedXZ = -6.0f;
    } else {
        this->unk_300 = true;
    }

    this->action = WOLFOS_ACTION_DIE;
    this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    this->actionTimer = this->skelAnime.animLength;
    Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_DEAD);
    EnWf_SetupAction(this, EnWf_Die);
    GameInteractor_ExecuteOnEnemyDefeat(&this->actor);
}

void EnWf_Die(EnWf* this, PlayState* play) {
    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) {
        this->actor.speedXZ = 0.0f;
    }

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        Math_SmoothStepToF(&this->actor.speedXZ, 0.0f, 1.0f, 0.5f, 0.0f);
        this->unk_300 = false;
    }

    if (SkelAnime_Update(&this->skelAnime)) {
        Item_DropCollectibleRandom(play, &this->actor, &this->actor.world.pos, 0xD0);

        if (this->switchFlag != 0xFF) {
            Flags_SetSwitch(play, this->switchFlag);
        }

        Actor_Kill(&this->actor);
    } else {
        s32 i;
        Vec3f pos;
        Vec3f velAndAccel = { 0.0f, 0.5f, 0.0f };

        this->actionTimer--;

        for (i = ((s32)this->skelAnime.animLength - this->actionTimer) >> 1; i >= 0; i--) {
            pos.x = Rand_CenteredFloat(60.0f) + this->actor.world.pos.x;
            pos.z = Rand_CenteredFloat(60.0f) + this->actor.world.pos.z;
            pos.y = Rand_CenteredFloat(50.0f) + (this->actor.world.pos.y + 20.0f);
            EffectSsDeadDb_Spawn(play, &pos, &velAndAccel, &velAndAccel, 100, 0, 255, 255, 255, 255, 0, 0, 255, 1, 9,
                                 true);
        }
    }
}

void func_80B36F40(EnWf* this, PlayState* play) {
    if (this->action == WOLFOS_ACTION_PACK_MOVE && this->packOrder == TESS_PACK_LOOK) {
        this->unk_4D4.y = 0;
        return;
    }
    if ((this->action == WOLFOS_ACTION_WAIT) && (this->unk_2E2 != 0)) {
        this->unk_4D4.y = Math_SinS(this->unk_2E2 * 4200) * 8920.0f;
    } else if (this->action != WOLFOS_ACTION_STUNNED) {
        if (this->action != WOLFOS_ACTION_SLASH && this->action != WOLFOS_ACTION_RIPHUNT) {
            Math_SmoothStepToS(&this->unk_4D4.y, this->actor.yawTowardsPlayer - this->actor.shape.rot.y, 1, 1500, 0);
            this->unk_4D4.y = CLAMP(this->unk_4D4.y, -0x3127, 0x3127);
        } else {
            this->unk_4D4.y = 0;
        }
    }
}

static bool EnWf_CanTakeHit(EnWf* this, TesseractCreatureAffix affix) {
    return this->action >= WOLFOS_ACTION_WAIT ||
           (affix == TESS_CREATURE_STAGGER_DEBT && this->action == WOLFOS_ACTION_DAMAGED &&
            this->staggerDebtExposed) ||
           (affix == TESS_CREATURE_GROUNDED &&
            (this->action == WOLFOS_ACTION_BACKFLIP_AWAY || this->action == WOLFOS_ACTION_TURN_TOWARDS_PLAYER));
}

enum {
    WOLFOS_FADE_TICKS = 8,
    WOLFOS_FOOTPRINT_REVEAL = 30,
    WOLFOS_LANTERN_FLASH = 8,
};

static void EnWf_LanternFlash(PlayState* play, const Actor* actor) {
    // A local burst clear of the red hit filter. No damaging collider or full-screen flash.
    EffectSsKiraKiraInitParams glint = { 0 };
    glint.pos = actor->world.pos;
    glint.pos.y += 37.0f;
    glint.primColor = (Color_RGBA8){ 255, 250, 204, 255 };
    glint.envColor = (Color_RGBA8){ 255, 172, 38, 255 };
    glint.scale = 3000;
    glint.life = -WOLFOS_LANTERN_FLASH;
    for (s32 i = 0; i < 4; ++i) {
        glint.yaw = (s16)(i * 0x4000);
        glint.velocity.x = 5.0f * Math_SinS(glint.yaw);
        glint.velocity.z = 5.0f * Math_CosS(glint.yaw);
        EffectSs_Spawn(play, EFFECT_SS_KIRAKIRA, 128, &glint);
    }
}

static u8 EnWf_ApplyHitDamage(EnWf* this, PlayState* play, TesseractCreatureAffix affix, bool redHurt) {
    const u8 healthBefore = this->actor.colChkInfo.health;
    if (this->veilsunderCopy && this->veilsunderHitFrame == play->gameplayFrames) {
        // Apply once to the accepted native pool after the body/tail multiplier.
        if (healthBefore && this->actor.colChkInfo.damage && this->actor.colChkInfo.damage < 255 &&
            Tesseract_VeilsunderReady(play, &this->actor, this->veilsunderCopy)) {
            ++this->actor.colChkInfo.damage;
        }
        this->veilsunderCopy = 0;
    }
    const u8 health = Actor_ApplyDamage(&this->actor);
    Tesseract_ConfirmWolfosWaterHit(play, &this->actor, healthBefore);
    if (affix == TESS_CREATURE_FAIR_FIGHT && health && health < healthBefore) {
        Tesseract_FairFightDamageLanded(play, &this->actor);
    }
    if (affix == TESS_CREATURE_FALLEN_CROWN && health < healthBefore) {
        Tesseract_FallenCrownDamageLanded(play, &this->actor, healthBefore);
    }
    if ((affix == TESS_CREATURE_LANTERN_FLARE || affix == TESS_CREATURE_LAST_LANTERN) && this->lanternHit &&
        this->lanternHitFrame == play->gameplayFrames && health < healthBefore) {
        if (affix == TESS_CREATURE_LANTERN_FLARE) EnWf_LanternFlash(play, &this->actor);
        if (health) {
            // An already visible Lantern can break its cloak, but it was never revealed from hiding.
            this->cloakRevealed = this->fadeTicks == WOLFOS_FADE_TICKS &&
                                  play->gameplayFrames - this->concealedDrawFrame == 1;
            this->lanternBroken = true;
            if (this->cloakRevealed) Tesseract_LanternWatchReveal(play, &this->actor);
            this->fadeTicks = 0;
            if (affix == TESS_CREATURE_LAST_LANTERN) {
                this->revealTicks = 0;
                Tesseract_CreatureHazard(play, &this->actor, this->actor.shape.rot.y);
            } else {
                this->revealTicks = WOLFOS_LANTERN_FLASH;
            }
            Tesseract_CreatureTell(play, &this->actor);
        }
    }
    if (affix == TESS_CREATURE_RUNECLAD && !this->fireRune && health && health < healthBefore) {
        this->fireRune = true;
        Tesseract_CreatureTell(play, &this->actor);
    }
    if (affix == TESS_CREATURE_MARKED && health && health < healthBefore) {
        Tesseract_MarkedWeaknessLanded(play, &this->actor);
    }
    if (affix == TESS_CREATURE_SUDDEN_SILENCE && health && health < healthBefore) {
        Tesseract_SuddenSilenceCounter(play, &this->actor);
    }
    if (affix != TESS_CREATURE_COLD_SHOULDER || !this->coldShoulderPending ||
        this->coldShoulderFrame != play->gameplayFrames || health >= healthBefore) {
        return health;
    }

    // CollisionCheck_Damage sums both cylinders. Native intake only prefers the body for its hit response.
    const ColliderCylinder* cylinder = this->coldShoulderReceiver == &this->colliderCylinderBody.base
                                           ? &this->colliderCylinderBody
                                           : &this->colliderCylinderTail;
    const ColliderInfo* hit = &cylinder->info;
    if (&cylinder->base == this->coldShoulderReceiver && (hit->bumperFlags & BUMP_HIT) &&
        hit->acHit == this->coldShoulderAttack && hit->acHitInfo == this->coldShoulderElement) {
        this->coldShoulderUsed = true;
        if (health && redHurt) {
            this->coldShoulderTurning = true;
            Tesseract_CreatureTell(play, &this->actor);
        }
    }
    return health;
}

static bool EnWf_HasDamageEffectHit(const ColliderCylinder* receiver) {
    return (receiver->base.acFlags & (AC_HIT | AC_NO_DAMAGE)) == AC_HIT &&
           (receiver->info.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
}

void EnWf_UpdateDamage(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    const bool shellBreak =
        (affix == TESS_CREATURE_SALTBOUND && Tesseract_SaltboundGuardBreak(play, &this->actor)) ||
        (affix == TESS_CREATURE_THREE_SHELLS && Tesseract_ThreeShellsGuardBreak(play, &this->actor)) ||
        (affix == TESS_CREATURE_SHORT_FUSE && Tesseract_ShortFuseGuardBreak(play, &this->actor)) ||
        (affix == TESS_CREATURE_VANISHING_RING && Tesseract_VanishingRingGuardBreak(play, &this->actor));
    if (shellBreak) Tesseract_ForgeGuardDropped(play, &this->actor);
    const bool maskBreak = affix == TESS_CREATURE_HEAVY_MASK && Tesseract_HeavyMaskGuardBreak(play, &this->actor);
    if (this->colliderSpheres.base.acFlags & AC_BOUNCED) {
        this->colliderSpheres.base.acFlags &= ~(AC_HIT | AC_BOUNCED);
        if (affix == TESS_CREATURE_LUMINOUS && this->action == WOLFOS_ACTION_BLOCKING) {
            for (s32 i = 2; i < ARRAY_COUNT(this->colliderSpheresElements); ++i) {
                const ColliderInfo* guard = &this->colliderSpheresElements[i].info;
                if ((guard->bumperFlags & BUMP_HIT) && guard->acHitInfo &&
                    (guard->acHitInfo->toucher.dmgFlags & (DMG_HAMMER | DMG_EXPLOSIVE))) {
                    Tesseract_ForgeGuardDropped(play, &this->actor);
                    Tesseract_CreatureHazard(play, &this->actor, this->actor.shape.rot.y);
                    EnWf_SetupDamaged(this);
                    break;
                }
            }
        }
        if (affix != TESS_CREATURE_PLATED) {
            this->colliderCylinderBody.base.acFlags &= ~AC_HIT;
            this->colliderCylinderTail.base.acFlags &= ~AC_HIT;
            if (shellBreak || maskBreak) EnWf_SetupDamaged(this);
            return;
        }
    }
    if ((this->colliderCylinderBody.base.acFlags & AC_HIT) ||
        (this->colliderCylinderTail.base.acFlags & AC_HIT)) {
        if (EnWf_CanTakeHit(this, affix)) {
            s16 yawDiff = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;
            bool tailOnly = !(this->colliderCylinderBody.base.acFlags & AC_HIT);
            const ColliderInfo* incoming = tailOnly ? &this->colliderCylinderTail.info : &this->colliderCylinderBody.info;
            const ColliderInfo* other = !tailOnly && (this->colliderCylinderTail.base.acFlags & AC_HIT)
                                                ? &this->colliderCylinderTail.info : NULL;

            const bool splitTell = affix == TESS_CREATURE_SPLIT_TELL && this->action == WOLFOS_ACTION_FEIGN_SLASH;
            const Collider* receiver = tailOnly ? &this->colliderCylinderTail.base : &this->colliderCylinderBody.base;
            const bool sideHit = splitTell && this->actor.colChkInfo.damage > 0 &&
                                 (!other || (other->acHit == incoming->acHit && other->acHitInfo == incoming->acHitInfo)) &&
                                 Tesseract_SplitTellSideHit(play, receiver, incoming);
            const bool freshDebt = affix == TESS_CREATURE_STAGGER_DEBT && this->action != WOLFOS_ACTION_DAMAGED;
            const bool ringReady = affix == TESS_CREATURE_IRON_RING && this->action == WOLFOS_ACTION_BLOCKING &&
                                   !this->ironRingSpent && this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_NONE &&
                                   Tesseract_IsEncounterMember(&this->actor);
            const bool softHit = (freshDebt || ringReady) &&
                                   Tesseract_FieldActive(play) && !Tesseract_TrialRunning() &&
                                   (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
                                   (incoming->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
                                   incoming->acHit && incoming->acHitInfo && receiver->ac &&
                                   receiver->ac == incoming->acHit->actor &&
                                   (incoming->acHit->atFlags & AT_TYPE_PLAYER) &&
                                   (!other || (other->acHit == incoming->acHit &&
                                               other->acHitInfo == incoming->acHitInfo));

            const bool lightGuardHit = ringReady && softHit &&
                                       Tesseract_IronRingLightHit(incoming->acHit, incoming->acHitInfo);

            const ColliderCylinder* crossedWardStunReceiver = NULL;
            if (affix == TESS_CREATURE_CROSSED_WARD && this->action != WOLFOS_ACTION_STUNNED &&
                this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_STUN) {
                // Native AC registers the tail before the body. The last damage-table contact sets the effect.
                if (EnWf_HasDamageEffectHit(&this->colliderCylinderBody)) {
                    crossedWardStunReceiver = &this->colliderCylinderBody;
                } else if (EnWf_HasDamageEffectHit(&this->colliderCylinderTail)) {
                    crossedWardStunReceiver = &this->colliderCylinderTail;
                }
            }

            if (affix != TESS_CREATURE_GLASSBACK && (tailOnly || ABS(yawDiff) > 19000)) {
                this->actor.colChkInfo.damage *= 4;
            }

            this->colliderCylinderBody.base.acFlags &= ~AC_HIT;
            this->colliderCylinderTail.base.acFlags &= ~AC_HIT;
            if ((affix >= TESS_CREATURE_IRONHIDE && affix <= TESS_CREATURE_EXPOSED) ||
                affix == TESS_CREATURE_DRENCHED || affix == TESS_CREATURE_EMBERCLAD) {
                Tesseract_ModifyCreatureDamage(play, &this->actor, incoming, tailOnly);
            }

            if (this->actor.colChkInfo.damageEffect != ENWF_DMGEFF_ICE_MAGIC) {
                const bool stunningHit = this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_STUN ||
                                         this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_UNDEF;
                const bool pressureArmor = (affix == TESS_CREATURE_HARDENED || affix == TESS_CREATURE_UNRAVELING) &&
                                           incoming->acHit && incoming->acHitInfo &&
                                           (incoming->bumperFlags & BUMP_HIT) &&
                                           !(incoming->bumperFlags & BUMP_NO_DAMAGE) &&
                                           (!stunningHit || this->action != WOLFOS_ACTION_STUNNED);
                const u8 pressureHealth = this->actor.colChkInfo.health;
                if (pressureArmor) Tesseract_ApplyCreaturePressureArmor(play, &this->actor);

                const bool sharedFooting = affix == TESS_CREATURE_ORDINARY && this->actor.colChkInfo.damage > 0 &&
                                           Tesseract_HasSharedFooting(play, &this->actor);
                this->damageEffect = this->actor.colChkInfo.damageEffect;
                Actor_SetDropFlag(&this->actor, &this->colliderCylinderBody.info, 1);
                this->slashStatus = 0;
                if (affix == TESS_CREATURE_GROUNDED && !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
                    this->actor.velocity.y = CLAMP_MAX(this->actor.velocity.y, 0.0f);
                    this->actor.colChkInfo.displacement.y = CLAMP_MAX(this->actor.colChkInfo.displacement.y, 0.0f);
                    this->actor.speedXZ *= 0.35f;
                }
                bool steadfast = affix == TESS_CREATURE_STEADFAST && Tesseract_CreaturePackNearby(play, &this->actor);

                if (stunningHit) {
                    if (this->action != WOLFOS_ACTION_STUNNED) {
                        s16 stun = 80;
                        if (steadfast) stun = 40;
                        else if (affix == TESS_CREATURE_GROUNDED) stun = 105;
                        Actor_SetColorFilter(&this->actor, 0, 120, 0, stun);
                        const u8 health = EnWf_ApplyHitDamage(this, play, affix, false);
                        EnWf_SetupStunned(this);
                        if (health && crossedWardStunReceiver) {
                            Tesseract_CrossedWardStun(play, &crossedWardStunReceiver->base, &crossedWardStunReceiver->info);
                        }
                        this->hauntboundPending = false;
                        if (affix == TESS_CREATURE_GRUDGING) {
                            Tesseract_GrudgingStagger(play, &this->actor, incoming, other);
                        }
                    }
                } else { // LIGHT_MAGIC, FIRE, NONE
                    Actor_SetColorFilter(&this->actor, 0x4000, 255, 0, 8);

                    if (this->damageEffect == ENWF_DMGEFF_FIRE) {
                        this->fireTimer = 40;
                    }

                    const u8 healthBefore = this->actor.colChkInfo.health;
                    const u8 health = EnWf_ApplyHitDamage(this, play, affix, true);
                    this->hauntboundPending = affix == TESS_CREATURE_HAUNTBOUND &&
                                              this->hauntboundHitFrame == play->gameplayFrames &&
                                              health > 0 && health < healthBefore;
                    const bool brokeFeint = sideHit && health < healthBefore;
                    if (health == 0) {
                        EnWf_SetupDie(this);
                        Enemy_StartFinishingBlow(play, &this->actor);
                    } else if (lightGuardHit && health < healthBefore && healthBefore - health <= 2) {
                        // The native damage and red invulnerability have already been applied.
                        this->ironRingSpent = true;
                        Audio_PlayActorSound2(&this->actor, NA_SE_IT_SHIELD_BOUND);
                        Tesseract_CreatureTell(play, &this->actor);
                    } else if (!splitTell || brokeFeint) {
                        EnWf_SetupDamaged(this);
                        if (affix == TESS_CREATURE_CROSSED_WARD && health < healthBefore) {
                            Tesseract_CrossedWardStagger(play, &this->actor);
                        }
                        if (affix == TESS_CREATURE_SOUNDING && health < healthBefore &&
                            this->soundingHitFrame && this->soundingHitFrame == play->gameplayFrames) {
                            this->soundingTurning = true;
                            this->soundingYaw = this->soundingHitYaw;
                            Tesseract_CreatureTell(play, &this->actor);
                        }
                        if (freshDebt && softHit && health < healthBefore && healthBefore - health <= 2 &&
                            ++this->staggerDebt == 3) {
                            this->staggerDebt = 0;
                            this->staggerDebtRecovery = 12;
                            Tesseract_CreatureTell(play, &this->actor);
                        }
                        if (sharedFooting) this->actor.speedXZ *= 0.5f;
                        if (affix == TESS_CREATURE_GRUDGING && this->actor.colChkInfo.damage > 0) {
                            Tesseract_GrudgingStagger(play, &this->actor, incoming, other);
                        }
                        if (steadfast) this->skelAnime.playSpeed *= 1.65f;
                        else if (affix == TESS_CREATURE_GROUNDED) this->skelAnime.playSpeed *= 0.75f;
                    }
                }
                if (pressureArmor &&
                    (this->action == WOLFOS_ACTION_STUNNED ||
                     (this->action == WOLFOS_ACTION_DAMAGED && this->actor.colChkInfo.health < pressureHealth))) {
                    // Both hurtboxes can report one attack. Distinct contacts cannot prove a single heavy hit.
                    const bool singleHit = !other ||
                                           (other->acHit == incoming->acHit && other->acHitInfo == incoming->acHitInfo);
                    Tesseract_RecordCreatureArmorStagger(play, &this->actor, pressureHealth, singleHit);
                }
            }
        }
    }

    // A later attack can clear the shared bounce without undoing an earlier resolved guard break.
    // Let any surviving native body hit choose the reaction first.
    if ((shellBreak || maskBreak) && this->action == WOLFOS_ACTION_BLOCKING) EnWf_SetupDamaged(this);
}

typedef enum {
    WOLFOS_AFFIX_LEAP,
    WOLFOS_AFFIX_DASH,
    WOLFOS_AFFIX_SKITTER,
    WOLFOS_AFFIX_CIRCLE,
    WOLFOS_AFFIX_RETREAT,
    WOLFOS_AFFIX_CORNER,
    WOLFOS_AFFIX_WEAVE,
    WOLFOS_AFFIX_CAST,
    WOLFOS_AFFIX_LIGHTFOOT,
    WOLFOS_AFFIX_BRACE,
    WOLFOS_AFFIX_CHANNEL,
    WOLFOS_AFFIX_MOTESPUN,
    WOLFOS_AFFIX_SNARELINE,
    WOLFOS_AFFIX_PATH_DASH,
    WOLFOS_AFFIX_PATHCUT,
    WOLFOS_AFFIX_WALL_BOUNCE,
    WOLFOS_AFFIX_SHALLOWS,
} EnWfAffixMotion;

bool EnWf_IsEscaping(const EnWf* this) {
    return Tesseract_CreatureAffix(&this->actor) == TESS_CREATURE_RETREATING && this->action == WOLFOS_ACTION_AFFIX &&
           this->affixMode == WOLFOS_AFFIX_RETREAT && this->affixTicks > 0 && this->affixTicks <= this->affixActiveTicks;
}

static bool EnWf_AfterimageRoom(PlayState* play, const Actor* actor) {
    return play->sceneNum == SCENE_FOREST_TEMPLE && play->roomCtx.curRoom.num == 0 && actor->room == 0 &&
           actor->params == WOLFOS_NORMAL && !play->roomCtx.status && play->transitionTrigger == TRANS_TRIGGER_OFF &&
           play->transitionMode == TRANS_MODE_OFF && !IS_CUTSCENE_LAYER && !Tesseract_TrialRunning();
}

enum { WOLFOS_AFTERIMAGE_FRAMES = 16 };

static void EnWf_CopyDecoyPose(EnWf* this) {
    this->afterimageRotation = this->actor.shape.rot;
    this->afterimageScale = this->actor.scale;
    memcpy(this->afterimageJoints, this->jointTable, sizeof(this->afterimageJoints));
    // Snapshot the native head adjustment; the decoy never runs a live Wolfos draw callback.
    this->afterimageJoints[WOLFOS_LIMB_HEAD].y -= this->unk_4D4.y;
    this->afterimageJoints[WOLFOS_LIMB_EYES].y -= this->unk_4D4.y;
    this->afterimageEyeIndex = this->eyeIndex;
}

static void EnWf_LeaveAfterimage(EnWf* this, PlayState* play, Vec3f origin) {
    this->afterimagePosition = origin;
    this->afterimagePosition.y += this->actor.shape.yOffset * this->actor.scale.y;
    EnWf_CopyDecoyPose(this);
    this->afterimageFrame = play->gameplayFrames;
    this->afterimageActive = true;
}

static u32 EnWf_DecoyLifetime(TesseractCreatureAffix affix) {
    if (affix == TESS_CREATURE_AFTERIMAGE) return WOLFOS_AFTERIMAGE_FRAMES;
    if (affix == TESS_CREATURE_HOLLOW_STEP) return WOLFOS_HOLLOW_STEP_FRAMES;
    return 0;
}

static bool EnWf_HollowStepVisible(EnWf* this, PlayState* play) {
    return this->afterimageActive && EnWf_AfterimageRoom(play, &this->actor) &&
           this->hollowStepPhase == WOLFOS_HOLLOW_STEP_READY &&
           play->gameplayFrames - this->afterimageFrame < WOLFOS_HOLLOW_STEP_FRAMES;
}

void EnWf_HollowStepCrossed(EnWf* this, PlayState* play, const Vec3f* start, const Vec3f* end) {
    if (!EnWf_HollowStepVisible(this, play)) return;

    const Vec3f* pose = &this->afterimagePosition;
    Sphere16 silhouette = { { (s16)pose->x, (s16)(pose->y + 24.0f), (s16)pose->z }, 23 };
    Linef segment = { *start, *end };
    if (!Math3D_LineVsSph(&silhouette, &segment)) return;

    this->afterimageActive = false;
    this->hollowStepPhase = WOLFOS_HOLLOW_STEP_NONE;
    for (s32 i = 0; i < 4; ++i) {
        const s16 yaw = (s16)(this->afterimageRotation.y + i * 0x4000);
        EffectSsKiraKiraInitParams glint = { 0 };
        glint.pos = (Vec3f){ pose->x, pose->y + 24.0f, pose->z };
        glint.velocity = (Vec3f){ Math_SinS(yaw) * 2.0f, 1.4f, Math_CosS(yaw) * 2.0f };
        glint.accel.y = -0.1f;
        glint.primColor = (Color_RGBA8){ 218, 167, 255, 255 };
        glint.envColor = (Color_RGBA8){ 106, 61, 196, 255 };
        glint.scale = 1900;
        glint.life = -10; // Native fixed pulse with no gameplay RNG draws.
        glint.yaw = yaw;
        EffectSs_Spawn(play, EFFECT_SS_KIRAKIRA, 128, &glint);
    }
}

static void EnWf_TickHollowStepDecoy(EnWf* this, PlayState* play) {
    if (this->hollowStepPhase == WOLFOS_HOLLOW_STEP_STARTING) {
        this->hollowStepPhase = WOLFOS_HOLLOW_STEP_NONE;
        if (!EnWf_AfterimageRoom(play, &this->actor) ||
            Math_Vec3f_DistXZ(&this->actor.prevPos, &this->actor.world.pos) < 1.0f) return;
        EnWf_LeaveAfterimage(this, play, this->actor.prevPos);
        this->hollowStepPhase = WOLFOS_HOLLOW_STEP_SEPARATING;
    }
    if (this->hollowStepPhase == WOLFOS_HOLLOW_STEP_SEPARATING &&
        Math_Vec3f_DistXZ(&this->actor.world.pos, &this->afterimagePosition) >= 34.0f) {
        this->hollowStepPhase = WOLFOS_HOLLOW_STEP_READY;
    }
}

static bool EnWf_IsSparkCast(TesseractCreatureAffix affix) {
    return affix == TESS_CREATURE_SPARKTHROWING || affix == TESS_CREATURE_SUDDEN_SILENCE ||
           affix == TESS_CREATURE_CROSSFIRE ||
           affix == TESS_CREATURE_HOARDED_SPARK || affix == TESS_CREATURE_BORROWED_MOMENT ||
           affix == TESS_CREATURE_SHORT_FUSE || affix == TESS_CREATURE_SHADOW_TWIN;
}

static void EnWf_AffixAction(EnWf* this, PlayState* play) {
    Actor* actor = &this->actor;
    TesseractCreatureAffix affix = Tesseract_CreatureAffix(actor);
    EnWfAffixMotion motion = this->affixMode;
    s16 left = --this->affixTicks;
    const bool pathDash = motion == WOLFOS_AFFIX_PATH_DASH;
    const bool completedDash = pathDash && left == 0;
    if (pathDash) motion = WOLFOS_AFFIX_DASH;

    SkelAnime_Update(&this->skelAnime);
    if (motion == WOLFOS_AFFIX_SHALLOWS) {
        if (!Tesseract_ShallowHopContinue(play, actor) || left == 0) EnWf_SetupWait(this);
        return;
    }
    if (motion == WOLFOS_AFFIX_WALL_BOUNCE) {
        if (!Tesseract_AdvanceWallBounce(play, actor)) {
            EnWf_SetupWait(this);
            return;
        }
        Math_ScaledStepToS(&actor->shape.rot.y, this->affixYaw, 0x2000);
        if (left == this->affixActiveTicks) {
            Animation_MorphToLoop(&this->skelAnime, &gWolfosRunningAnim, -3.0f);
        }
        actor->world.rot.y = this->affixYaw;
        return;
    }
    if ((pathDash || motion == WOLFOS_AFFIX_PATHCUT) && left < this->affixActiveTicks) {
        // Require forward progress on every actual step, including the thirteenth.
        const f32 advance = (actor->world.pos.x - actor->prevPos.x) * Math_SinS(this->affixYaw) +
                            (actor->world.pos.z - actor->prevPos.z) * Math_CosS(this->affixYaw);
        if (actor->speedXZ <= 0.0f || advance < actor->speedXZ * (R_UPDATE_RATE * 0.5f) * 0.75f ||
            (actor->bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_WALL)) != BGCHECKFLAG_GROUND) {
            EnWf_SetupWait(this);
            return;
        }
    }
    if (motion == WOLFOS_AFFIX_PATHCUT) {
        Math_ScaledStepToS(&actor->shape.rot.y, this->affixYaw, 0x1800);
        if (left > this->affixActiveTicks) return;
        if (left == this->affixActiveTicks) Animation_MorphToLoop(&this->skelAnime, &gWolfosRunningAnim, -3.0f);
        actor->world.rot.y = this->affixYaw;
        actor->speedXZ = 5.0f;
        if (left == 0) EnWf_SetupWait(this);
        return;
    }
    if (motion == WOLFOS_AFFIX_SNARELINE) {
        if (!Tesseract_AdvanceSnareline(play, actor)) EnWf_SetupWait(this);
        return;
    }
    if (motion == WOLFOS_AFFIX_CHANNEL) {
        if (!Tesseract_AdvanceWolfosChannel(play, actor)) EnWf_SetupWait(this);
        return;
    }
    if (motion == WOLFOS_AFFIX_MOTESPUN) {
        if (!Tesseract_AdvanceMotespun(play, actor)) EnWf_SetupWait(this);
        return;
    }
    if ((affix == TESS_CREATURE_CROSSFIRE || affix == TESS_CREATURE_SAFE_SHORE) &&
        left >= this->affixActiveTicks && !Tesseract_CreatureCastReady(play, actor, this->affixYaw)) {
        EnWf_SetupWait(this);
        return;
    }
    if (left > this->affixActiveTicks) {
        if (EnWf_IsSparkCast(affix) && left % 4 == 0) {
            // A shortened charge skips the first two rings but keeps the final warning size and sound.
            const f32 radius = 16.0f + (this->affixActiveTicks + 34 - left) * 1.5f;
            Actor_SpawnFloorDustRing(play, actor, &actor->world.pos, radius, 8, 3.5f, 210, 14, false);
            if (left == this->affixActiveTicks + 15) Audio_PlayActorSound2(actor, NA_SE_IT_SWORD_CHARGE);
        }
        if ((affix == TESS_CREATURE_STEAMING || affix == TESS_CREATURE_RIMECLAD || affix == TESS_CREATURE_PENUMBRA) &&
            left % 4 == 0) {
            Tesseract_CreatureElementTell(play, actor);
        }
        return;
    }
    if (left == this->affixActiveTicks) {
        if (affix == TESS_CREATURE_OPENFIELD && !Tesseract_OpenfieldChargeReady(play, actor, this->affixYaw)) {
            EnWf_SetupWait(this);
            return;
        }
        if (affix == TESS_CREATURE_VANGUARD && !Tesseract_CreaturePackCharge(play, actor, this->affixYaw)) {
            EnWf_SetupWait(this);
            return;
        }
        if (affix == TESS_CREATURE_STEAMING) Tesseract_CreatureDashStarted(actor);
        if (motion == WOLFOS_AFFIX_LIGHTFOOT) {
            if (!Tesseract_CreatureLane(play, &actor->world.pos, this->affixYaw, 65.0f)) {
                EnWf_SetupWait(this);
                return;
            }
            actor->shape.rot.y = this->affixYaw;
            EnWf_SetupSomersaultAndAttack(this);
            actor->speedXZ = 3.6f;
            actor->velocity.y = 10.0f;
            return;
        } else if (motion == WOLFOS_AFFIX_LEAP) {
            f32 end = Animation_GetLastFrame(&gWolfosBackflippingAnim);
            Animation_Change(&this->skelAnime, &gWolfosBackflippingAnim, -1.0f, end, 0.0f, ANIMMODE_ONCE, -3.0f);
            actor->velocity.y = 10.0f;
            Audio_PlayActorSound2(actor, NA_SE_EN_STAL_JUMP);
        } else if (motion == WOLFOS_AFFIX_CAST || motion == WOLFOS_AFFIX_BRACE) {
            if (affix != TESS_CREATURE_ROOTCALLING && affix != TESS_CREATURE_MASKWEAVING &&
                affix != TESS_CREATURE_WOVEN_CAGE) {
                Tesseract_CreatureHazard(play, actor, this->affixYaw);
                if (affix != TESS_CREATURE_DRUM_NEEDLE && affix != TESS_CREATURE_SAFE_SHORE) {
                    const bool spark = EnWf_IsSparkCast(affix);
                    Audio_PlayActorSound2(actor, spark ? NA_SE_EN_FANTOM_THUNDER : NA_SE_EN_WOLFOS_ATTACK);
                }
            }
        } else {
            Animation_MorphToLoop(&this->skelAnime, &gWolfosRunningAnim, -3.0f);
        }
    }

    if (motion == WOLFOS_AFFIX_CAST || motion == WOLFOS_AFFIX_BRACE) {
        if (left == 0) EnWf_SetupWait(this);
        return;
    }

    if (motion == WOLFOS_AFFIX_CIRCLE || motion == WOLFOS_AFFIX_CORNER || motion == WOLFOS_AFFIX_WEAVE) {
        if (motion == WOLFOS_AFFIX_WEAVE && left == this->affixActiveTicks / 2) this->affixSide = -this->affixSide;
        this->affixYaw = actor->yawTowardsPlayer + this->affixSide;
    }
    actor->world.rot.y = this->affixYaw;
    if (affix == TESS_CREATURE_OPENFIELD) {
        const f32 nextSpeed = CLAMP_MAX(actor->speedXZ + 1.35f, 9.0f);
        if (left > 0 && !Tesseract_OpenfieldStepClear(play, actor, this->affixYaw, nextSpeed * R_UPDATE_RATE * 0.5f)) {
            EnWf_SetupWait(this);
            return;
        }
    } else if (motion != WOLFOS_AFFIX_LEAP || (actor->bgCheckFlags & BGCHECKFLAG_GROUND)) {
        if (!Tesseract_CreatureLane(play, &actor->world.pos, actor->world.rot.y, 12)) {
            this->affixTicks = left = 0;
        }
    } else if (!Tesseract_CreatureFlightLane(play, &actor->world.pos, actor->world.rot.y, 12)) {
        actor->speedXZ = 0.0f;
        this->affixTicks = left = 0;
    }
    if (left > 0) {
        if (motion == WOLFOS_AFFIX_DASH) {
            Math_StepToF(&actor->speedXZ, 9.0f, 1.35f);
            if (affix == TESS_CREATURE_AFTERIMAGE && left == this->affixActiveTicks &&
                EnWf_AfterimageRoom(play, actor)) {
                EnWf_LeaveAfterimage(this, play, actor->world.pos);
            }
        } else {
            actor->speedXZ = motion == WOLFOS_AFFIX_LEAP ? 7.0f : 4.7f;
        }
        if (motion == WOLFOS_AFFIX_RETREAT || motion == WOLFOS_AFFIX_SKITTER) {
            actor->shape.rot.y = actor->yawTowardsPlayer;
        } else {
            Math_ScaledStepToS(&actor->shape.rot.y, this->affixYaw, 0x1C00);
        }
        return;
    }

    actor->speedXZ = 0;
    if (motion == WOLFOS_AFFIX_LEAP && !(actor->bgCheckFlags & BGCHECKFLAG_GROUND)) {
        this->affixTicks = 1;
        return;
    }
    if (affix == TESS_CREATURE_OPEN_GRATE) {
        Tesseract_CreatureHazard(play, actor, this->affixYaw);
    } else if (affix == TESS_CREATURE_STEAMING) {
        Tesseract_CreatureHazard(play, actor, this->affixYaw);
    }
    if (affix != TESS_CREATURE_OPEN_GRATE && motion != WOLFOS_AFFIX_RETREAT && motion != WOLFOS_AFFIX_SKITTER &&
               actor->xzDistToPlayer < 94 && !Actor_OtherIsTargeted(play, actor)) {
        EnWf_SetupSlash(this);
        return;
    }
    if (completedDash && Tesseract_PathcuttingTurn(play, actor, &this->affixYaw)) {
        // Keep the original charge cooldown. Show the committed heading for six updates before running.
        this->affixMode = WOLFOS_AFFIX_PATHCUT;
        this->affixActiveTicks = 8;
        this->affixTicks = 6 + this->affixActiveTicks;
        Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -3.0f);
        Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
        Actor_SpawnFloorDustRing(play, actor, &actor->world.pos, 24, 4, 2.4f, 150, 15, false);
        return;
    }
    EnWf_SetupRunAtPlayer(this, play);
}

static void EnWf_StartAffix(EnWf* this, PlayState* play, EnWfAffixMotion motion, s16 yaw, s16 tell, s16 active) {
    this->affixMode = motion;
    this->affixYaw = yaw;
    this->affixSide = yaw - this->actor.yawTowardsPlayer;
    this->affixTicks = tell + active;
    this->affixActiveTicks = active;
    this->affixCooldown = 85;
    this->action = WOLFOS_ACTION_AFFIX;
    this->slashStatus = 0;
    this->actor.speedXZ = 0.0f;
    this->actor.shape.rot.y = this->actor.yawTowardsPlayer;
    if (motion == WOLFOS_AFFIX_SHALLOWS) {
        const f32 end = Animation_GetLastFrame(&gWolfosBackflippingAnim);
        Animation_Change(&this->skelAnime, &gWolfosBackflippingAnim, -1.0f, end, 0.0f, ANIMMODE_ONCE, -3.0f);
        this->actor.world.rot.y = this->actor.shape.rot.y = yaw;
        this->actor.velocity.y = 12.0f;
        Audio_PlayActorSound2(&this->actor, NA_SE_EN_STAL_JUMP);
        EnWf_SetupAction(this, EnWf_AffixAction);
        return;
    }
    if (motion == WOLFOS_AFFIX_MOTESPUN) {
        Animation_MorphToLoop(&this->skelAnime, &gWolfosRunningAnim, -3.0f);
        this->skelAnime.playSpeed = 0.175f;
        Audio_PlayActorSound2(&this->actor, NA_SE_EN_GANON_CHARGE_MASIC);
        Tesseract_CreatureTell(play, &this->actor);
        EnWf_SetupAction(this, EnWf_AffixAction);
        return;
    }
    if (motion == WOLFOS_AFFIX_BRACE || motion == WOLFOS_AFFIX_CHANNEL) {
        Animation_Change(&this->skelAnime, &gWolfosBlockingAnim, 0.0f, 0.0f,
                         Animation_GetLastFrame(&gWolfosBlockingAnim), ANIMMODE_ONCE_INTERP, -3.0f);
    } else {
        Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -3.0f);
    }
    if (tell > 1) {
        const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
        const bool bell = affix == TESS_CREATURE_BELLHEADED || affix == TESS_CREATURE_ECHO_CHAMBER ||
                          affix == TESS_CREATURE_BELL_TOLL;
        const bool spark = EnWf_IsSparkCast(affix);
        Audio_PlayActorSound2(&this->actor, bell ? NA_SE_EV_SHIP_BELL :
                             spark ? NA_SE_EN_GANON_CHARGE_MASIC : NA_SE_EN_WOLFOS_CRY);
        Actor_SpawnFloorDustRing(play, &this->actor, &this->actor.world.pos, 24, 4, 2.4f, 150, 15, false);
    }
    Tesseract_CreatureTell(play, &this->actor);
    EnWf_SetupAction(this, EnWf_AffixAction);
}

static bool EnWf_HighProjectile(EnWf* this, PlayState* play) {
    Actor* actor = &this->actor;
    Player* player = GET_PLAYER(play);
    Actor* projectile = player->heldActor;
    bool nocked = projectile != NULL && projectile->id == ACTOR_EN_ARROW && projectile->parent == &player->actor &&
                  (player->stateFlags1 & PLAYER_STATE1_READY_TO_FIRE);
    if (!nocked) projectile = Actor_GetProjectileActor(play, actor, 220.0f);
    if (projectile == NULL || (!nocked && projectile->speedXZ <= 3.0f)) return false;

    f32 x = actor->world.pos.x - projectile->world.pos.x;
    f32 z = actor->world.pos.z - projectile->world.pos.z;
    f32 sinYaw = Math_SinS(projectile->world.rot.y);
    f32 cosYaw = Math_CosS(projectile->world.rot.y);
    f32 forward = x * sinYaw + z * cosYaw;
    s16 angle = Actor_WorldYawTowardActor(actor, projectile) - actor->shape.rot.y;
    if (forward < 12.0f || forward > 220.0f || fabsf(x * cosYaw - z * sinYaw) > 20.0f || ABS(angle) > 0x3800) {
        return false;
    }

    f32 height = projectile->world.pos.y - actor->world.pos.y;
    if (nocked) {
        f32 cosPitch = Math_CosS(projectile->world.rot.x);
        if (cosPitch < 0.4f) return false;
        height -= forward * Math_SinS(projectile->world.rot.x) / cosPitch;
    } else {
        f32 travel = forward / projectile->speedXZ;
        height += projectile->velocity.y * travel + 0.5f * projectile->gravity * travel * travel;
    }
    return height >= 35.0f && height <= 54.0f;
}

static u32 EnWf_OverheadAttack(EnWf* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    if (!func_800354B4(play, &this->actor, 93.0f, 0x2800, 0x2800, this->actor.shape.rot.y)) return 0;

    const u32 attackFlags = player->meleeWeaponQuads[0].info.toucher.dmgFlags;
    if (player->meleeWeaponAnimation <= PLAYER_MWA_FORWARD_COMBO_2H) return attackFlags & (DMG_SLASH | DMG_DEKU_STICK);
    switch (player->meleeWeaponAnimation) {
        case PLAYER_MWA_JUMPSLASH_START:
        case PLAYER_MWA_JUMPSLASH_FINISH:
            return attackFlags & (DMG_JUMP_SLASH | DMG_HAMMER_JUMP);
        case PLAYER_MWA_HAMMER_FORWARD:
            return attackFlags & DMG_HAMMER_SWING;
        default:
            return 0;
    }
}

enum {
    WOLFOS_LOW_GUARD_TICKS = 16,
    WOLFOS_LOW_GUARD_BLEND_TICKS = 3,
};

static const f32 sLowArchSpeed = 1.75f;

static void EnWf_SteerLowArch(EnWf* this, PlayState* play) {
    Actor* actor = &this->actor;
    s16 yaw;
    // Both the previous and next collision passes must already be fully crouched.
    bool crawling = this->affixTicks <= WOLFOS_LOW_GUARD_TICKS - WOLFOS_LOW_GUARD_BLEND_TICKS &&
                    this->affixTicks > WOLFOS_LOW_GUARD_BLEND_TICKS &&
                    Tesseract_LowArchLane(play, actor, sLowArchSpeed, &yaw);
    actor->speedXZ = crawling ? sLowArchSpeed : 0.0f;
    this->skelAnime.playSpeed = crawling ? 0.45f : 0.0f;
    if (crawling) {
        actor->world.rot.y = yaw;
        Math_ScaledStepToS(&actor->shape.rot.y, yaw, 0x1800);
    }
}

static void EnWf_ShapeGuard(EnWf* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    if (--this->affixTicks == 0 || !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) EnWf_SetupWait(this);
}

static void EnWf_StartShapeGuard(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    const bool low = affix != TESS_CREATURE_HIGHGUARD;
    if (affix == TESS_CREATURE_LOW_ARCH) {
        Animation_MorphToLoop(&this->skelAnime, &gWolfosRunningAnim, -2.0f);
        this->skelAnime.playSpeed = 0.0f;
    } else if (low) {
        Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -2.0f);
    } else {
        Animation_Change(&this->skelAnime, &gWolfosBlockingAnim, 0.0f, 0.0f,
                         Animation_GetLastFrame(&gWolfosBlockingAnim), ANIMMODE_ONCE_INTERP, -2.0f);
    }
    this->action = WOLFOS_ACTION_SHAPE_GUARD;
    this->slashStatus = 0;
    this->actor.speedXZ = 0.0f;
    this->affixCooldown = 42;
    this->affixTicks = low ? WOLFOS_LOW_GUARD_TICKS : 13;
    Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
    Tesseract_CreatureTell(play, &this->actor);
    EnWf_SetupAction(this, EnWf_ShapeGuard);
}

static void EnWf_RaisedHeel(EnWf* this, PlayState* play) {
    if (!Tesseract_FieldActive(play) || Tesseract_TrialRunning() ||
        !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        Tesseract_CreatureAffix(&this->actor) != TESS_CREATURE_RAISED_HEEL) {
        EnWf_SetupWait(this);
        return;
    }

    this->actor.speedXZ = 0.0f;
    if (this->actionTimer > 0) {
        SkelAnime_Update(&this->skelAnime);
        if (--this->actionTimer == 0) {
            // The stock flip lifts both hind paws through the committed forward lane.
            Animation_PlayOnce(&this->skelAnime, &gWolfosBackflippingAnim);
            Audio_PlayActorSound2(&this->actor, NA_SE_EN_STAL_JUMP);
        }
        return;
    }

    const f32 previous = this->skelAnime.curFrame;
    if (!SkelAnime_Update(&this->skelAnime)) {
        this->heelStrike = previous < 3.0f && this->skelAnime.curFrame >= 3.0f && this->skelAnime.curFrame < 4.0f;
        return;
    }
    if (this->heelRecovery) {
        // Hold the vulnerable landing pose. Only an actual body injury earns this opening.
        --this->heelRecovery;
        return;
    }
    EnWf_SetupWait(this);
}

static void EnWf_TryAffix(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    Actor* actor = &this->actor;
    Player* player = GET_PLAYER(play);
    f32 distance = actor->xzDistToPlayer;
    s16 toward = actor->yawTowardsPlayer;
    s16 angle;
    bool clear;

    if (affix == TESS_CREATURE_SAFE_SHORE) {
        if (!(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) && Tesseract_BeginSafeShore(play, actor, &angle)) {
            EnWf_StartAffix(this, play, WOLFOS_AFFIX_CAST, angle, 12, 8);
        }
        return;
    }
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || fabsf(actor->yDistToPlayer) > 38 ||
        Player_InCsMode(play) || distance > 220 || actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW ||
        this->action == WOLFOS_ACTION_AFFIX || this->action == WOLFOS_ACTION_SHAPE_GUARD) return;

    if (affix == TESS_CREATURE_SHALLOWSKIPPING) {
        if (Tesseract_BeginShallowHop(play, actor, &angle)) {
            EnWf_StartAffix(this, play, WOLFOS_AFFIX_SHALLOWS, angle, 1, 20);
        }
        return;
    }

    if (affix == TESS_CREATURE_RELENTLESS && this->affixRetryDash) {
        if (this->action == WOLFOS_ACTION_DAMAGED && this->skelAnime.curFrame < 9.0f) return;
        if (this->action == WOLFOS_ACTION_STUNNED) return;
        this->affixRetryDash = false;
        this->affixCooldown = 32;
        Tesseract_CreatureTell(play, actor);
        EnWf_SetupRunAtPlayer(this, play);
        actor->speedXZ = 4.5f;
        return;
    }

    if (affix == TESS_CREATURE_RETREATING && this->affixRetreat) {
        if (this->action == WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH && this->skelAnime.curFrame > this->skelAnime.endFrame + 3)
            return;
        if (this->action == WOLFOS_ACTION_DAMAGED || this->action == WOLFOS_ACTION_STUNNED) {
            this->affixRetreat = false;
            return;
        }
        this->affixRetreat = false;
        angle = toward + 0x8000;
        if (Tesseract_CreatureLane(play, &actor->world.pos, angle, 49)) {
            EnWf_StartAffix(this, play, WOLFOS_AFFIX_RETREAT, angle, 1, 11);
            return;
        }
    }

    if (affix == TESS_CREATURE_BRIAR_PATCH) {
        if (distance <= 87) {
            this->affixMeleeRange = true;
            this->affixMeleePoint = actor->world.pos;
        } else if (distance > 112 && this->affixMeleeRange) {
            this->affixMeleeRange = false;
            const f32 distanceFromOldPosition = Math_Vec3f_DistXZ(&this->affixMeleePoint, &player->actor.world.pos);
            if (!this->affixCooldown && distance > distanceFromOldPosition + 16) {
                this->affixCooldown = 95;
                Tesseract_CreatureTell(play, actor);
                Tesseract_CreatureHazard(play, actor, toward);
            }
        }
    }

    if (affix == TESS_CREATURE_SKITTERING && this->affixCooldown == 0 &&
        (this->action == WOLFOS_ACTION_BLOCKING || this->action == WOLFOS_ACTION_SIDESTEP) &&
        Tesseract_CreatureSkitter(play, actor, &angle)) {
        EnWf_StartAffix(this, play, WOLFOS_AFFIX_SKITTER, angle, 1, 11);
        return;
    }

    if (this->affixCooldown > 0 ||
        (this->action != WOLFOS_ACTION_WAIT && this->action != WOLFOS_ACTION_RUN_AT_PLAYER &&
         this->action != WOLFOS_ACTION_RUN_AROUND_PLAYER && this->action != WOLFOS_ACTION_SEARCH_FOR_PLAYER)) return;

    switch (affix) {
        case TESS_CREATURE_RAISED_HEEL:
            if (distance >= 25.0f && distance <= 48.0f && fabsf(actor->yDistToPlayer) <= 12.0f &&
                Tesseract_FieldActive(play) && !Tesseract_TrialRunning() &&
                Tesseract_CreatureLane(play, &actor->world.pos, toward, 42.0f)) {
                this->action = WOLFOS_ACTION_RAISED_HEEL;
                this->actionTimer = 9;
                this->affixCooldown = 76;
                this->heelRecovery = 0;
                this->slashStatus = 0;
                actor->speedXZ = 0.0f;
                actor->shape.rot.y = actor->world.rot.y = toward;
                Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -2.0f);
                EnWf_SetupAction(this, EnWf_RaisedHeel);
                Tesseract_CreatureTell(play, actor);
            }
            break;
        case TESS_CREATURE_MOTESPUN:
            toward = Actor_WorldYawTowardActor(actor, &player->actor);
            if (Tesseract_CreatureCastReady(play, actor, toward)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_MOTESPUN, toward, 49, 1);
            }
            break;
        case TESS_CREATURE_DRUM_NEEDLE:
            if (Tesseract_BeginDrumNeedle(play, actor, &angle)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, angle, 20, 13);
                actor->shape.rot.y = angle;
            }
            break;
        case TESS_CREATURE_LINKED_GUARD:
        case TESS_CREATURE_IRON_RING:
            if (distance > 64 && distance < 175 && player->heldActor && player->heldActor->id == ACTOR_EN_ARROW &&
                player->heldActor->params == ARROW_NORMAL && player->heldActor->parent == &player->actor &&
                (player->stateFlags1 & PLAYER_STATE1_READY_TO_FIRE) && Player_IsFacingActor(actor, 0x2800, play) &&
                Tesseract_FieldActive(play) && Tesseract_IsEncounterMember(actor) && !Tesseract_TrialRunning()) {
                actor->shape.rot.y = Actor_WorldYawTowardActor(actor, &player->actor);
                this->affixCooldown = 85;
                EnWf_SetupBlocking(this);
                // Blocking runs immediately, leaving 32 planted collision passes.
                this->actionTimer = 33;
                this->nockBrace = true;
                Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
                Tesseract_CreatureTell(play, actor);
            }
            break;
        case TESS_CREATURE_PLATED:
            if (distance > 64 && distance < 175 && player->heldActor && player->heldActor->id == ACTOR_EN_ARROW &&
                player->heldActor->parent == &player->actor && (player->stateFlags1 & PLAYER_STATE1_READY_TO_FIRE) &&
                Player_IsFacingActor(actor, 0x2800, play)) {
                actor->shape.rot.y = toward;
                this->affixCooldown = 85;
                Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
                EnWf_SetupBlocking(this);
            }
            break;
        case TESS_CREATURE_HARVEST_MOON:
        case TESS_CREATURE_TWIN_LANES:
        case TESS_CREATURE_UNSPENT_WRATH:
        case TESS_CREATURE_QUICK_RESET:
        case TESS_CREATURE_BELLHEADED:
        case TESS_CREATURE_ECHO_CHAMBER:
        case TESS_CREATURE_SPENT_SHELL:
        case TESS_CREATURE_FADING_CREST:
        case TESS_CREATURE_GRAVELSPITTING:
        case TESS_CREATURE_SHARDCAST:
        case TESS_CREATURE_RICOCHETING:
            if (Tesseract_CreatureCastReady(play, actor, toward)) {
                const bool bell = affix == TESS_CREATURE_BELLHEADED || affix == TESS_CREATURE_ECHO_CHAMBER;
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, toward, bell ? 15 : 19, 13);
            }
            break;
        case TESS_CREATURE_REFORMING:
        case TESS_CREATURE_BELL_TOLL:
            if (Tesseract_CreatureCastReady(play, actor, toward)) {
                // TryAffix runs just before the first action update. Leave 60 or 40 full interrupt windows.
                const s16 channel = affix == TESS_CREATURE_REFORMING ? 60 : 40;
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_CHANNEL, toward, channel + 1, 1);
            }
            break;
        case TESS_CREATURE_SNARELINE: {
            toward = Actor_WorldYawTowardActor(actor, &player->actor);
            const s16 tell = Tesseract_BeginSnareline(play, actor, toward);
            if (tell) EnWf_StartAffix(this, play, WOLFOS_AFFIX_SNARELINE, toward, tell, 1);
            break;
        }
        case TESS_CREATURE_ROOTCALLING:
        case TESS_CREATURE_WOVEN_CAGE:
        case TESS_CREATURE_MASKWEAVING: {
            const s16 duration = Tesseract_BeginCreatureFieldCast(play, actor, toward);
            if (duration) EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, toward, duration, 1);
            break;
        }
        case TESS_CREATURE_SHADOW_TWIN:
            if (EnWf_AfterimageRoom(play, actor) && Tesseract_CreatureCastReady(play, actor, toward)) {
                // Pick one flank before committing. The image cannot jump sides during this charge.
                for (s32 side = -1; side <= 1; side += 2) {
                    Vec3f spot = actor->world.pos;
                    spot.x += side * 76.0f * Math_CosS(toward);
                    spot.z -= side * 76.0f * Math_SinS(toward);
                    if (!Tesseract_ShadowTwinVisible(play, actor, &spot)) continue;
                    this->afterimagePosition = spot;
                    this->afterimageFrame = play->gameplayFrames;
                    EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, toward, 34, 13);
                    break;
                }
            }
            break;
        case TESS_CREATURE_BURIED_HOOK:
        case TESS_CREATURE_THREADCASTING:
        case TESS_CREATURE_WINDING_THREAD:
        case TESS_CREATURE_SIPHONING:
        case TESS_CREATURE_SPARKTHROWING:
        case TESS_CREATURE_BORROWED_MOMENT:
        case TESS_CREATURE_SHORT_FUSE:
        case TESS_CREATURE_SUDDEN_SILENCE:
            if (Tesseract_CreatureCastReady(play, actor, toward)) {
                const bool spark = EnWf_IsSparkCast(affix);
                if (affix == TESS_CREATURE_WINDING_THREAD) Tesseract_WindingThreadBegin(play, actor);
                const bool quick =
                    (affix == TESS_CREATURE_BORROWED_MOMENT && Tesseract_SpendBorrowedMoment(actor)) ||
                    (affix == TESS_CREATURE_SHORT_FUSE && Tesseract_SpendShortFuse(actor));
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, toward, quick ? 26 : spark ? 34 : 20, 13);
            }
            break;
        case TESS_CREATURE_HOARDED_SPARK:
            angle = toward;
            if (Tesseract_BeginHoardedSpark(play, actor, &angle)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, angle, 34, 13);
                actor->shape.rot.y = angle;
            }
            break;
        case TESS_CREATURE_BRISTLING:
            if (distance < 82 && Tesseract_CreatureLane(play, &actor->world.pos, toward, 30)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, toward, 14, 8);
            }
            break;
        case TESS_CREATURE_LOW_ARCH:
        case TESS_CREATURE_LOWGUARD:
            if (EnWf_HighProjectile(this, play) &&
                (affix == TESS_CREATURE_LOWGUARD || Tesseract_LowArchLane(play, actor, sLowArchSpeed, &angle))) {
                EnWf_StartShapeGuard(this, play, affix);
            }
            break;
        case TESS_CREATURE_HIGHGUARD:
            if (EnWf_OverheadAttack(this, play)) EnWf_StartShapeGuard(this, play, affix);
            break;
        case TESS_CREATURE_LIGHTFOOT:
        case TESS_CREATURE_RIMECLAD:
            if (distance > 72 && distance < 118 && !Actor_OtherIsTargeted(play, actor) &&
                Tesseract_CreatureLane(play, &actor->world.pos, toward, 65.0f)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_LIGHTFOOT, toward, 9, 1);
            }
            break;
        case TESS_CREATURE_BOUNDING:
            if (distance > 103 && distance < 190 && Tesseract_CreatureLane(play, &actor->world.pos, toward, 88))
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_LEAP, toward, 13, 14);
            break;
        case TESS_CREATURE_SKITTERING:
            if (Tesseract_CreatureSkitter(play, actor, &angle))
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_SKITTER, angle, 1, 11);
            break;
        case TESS_CREATURE_OPENFIELD:
            angle = Actor_WorldYawTowardActor(actor, &player->actor);
            if (Tesseract_OpenfieldChargeReady(play, actor, angle)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_DASH, angle, 15, 13);
                actor->shape.rot.y = angle;
            }
            break;
        case TESS_CREATURE_WALL_BOUNCE:
            if (distance > 78 && distance < 180 && Tesseract_StartWallBounce(play, actor, &angle)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_WALL_BOUNCE, angle, 15, 13);
            }
            break;
        case TESS_CREATURE_PATHCUTTING:
            if (distance > 100 && distance < 175 && Tesseract_PathcuttingStep(play, actor, toward, true, false)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_PATH_DASH, toward, 15, 13);
            }
            break;
        case TESS_CREATURE_AFTERIMAGE:
            if (!EnWf_AfterimageRoom(play, actor)) break;
            // Fall through to the existing committed charge.
        case TESS_CREATURE_CHARGING:
        case TESS_CREATURE_RELENTLESS:
        case TESS_CREATURE_OPEN_GRATE:
        case TESS_CREATURE_STEAMING:
        case TESS_CREATURE_VANGUARD:
            if (affix == TESS_CREATURE_VANGUARD && Tesseract_CreaturePackChargeUsed(play, actor)) break;
            if (distance > 100 && distance < 175 && Tesseract_CreatureLane(play, &actor->world.pos, toward, 87))
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_DASH, toward, 15, 13);
            break;
        case TESS_CREATURE_PENUMBRA:
            if (distance > 54 && distance < 100 && !Tesseract_CreatureFlank(actor, &player->actor)) {
                const s16 side = Math_SinS(player->actor.shape.rot.y - toward) >= 0.0f ? -0x3800 : 0x3800;
                angle = toward + side;
                if (Tesseract_CreatureLane(play, &actor->world.pos, angle, 55)) {
                    EnWf_StartAffix(this, play, WOLFOS_AFFIX_CIRCLE, angle, 8, 20);
                }
            }
            break;
        case TESS_CREATURE_CIRCLING:
            if (distance > 57 && distance < 145 && (player->stateFlags1 & PLAYER_STATE1_SHIELDING) &&
                Player_IsFacingActor(actor, 0x3800, play)) {
                angle = toward - 0x3300;
                if (!Tesseract_CreatureLane(play, &actor->world.pos, angle, 55)) angle = toward + 0x3300;
                if (Tesseract_CreatureLane(play, &actor->world.pos, angle, 55))
                    EnWf_StartAffix(this, play, WOLFOS_AFFIX_CIRCLE, angle, 5, 14);
            }
            break;
        case TESS_CREATURE_CORNERING: {
            if (distance < 65 || distance > 153) break;
            s16 axis = toward + 0x4000;
            bool playerLeft = Tesseract_CreatureLane(play, &player->actor.world.pos, axis, 97);
            bool playerRight = Tesseract_CreatureLane(play, &player->actor.world.pos, axis + 0x8000, 97);
            if (playerLeft == playerRight) break;
            angle = toward + (playerLeft ? 0x2400 : -0x2400);
            if (Tesseract_CreatureLane(play, &actor->world.pos, angle, 56))
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_CORNER, angle, 6, 14);
            break;
        }
        case TESS_CREATURE_WAYWARD:
            angle = toward - 0x2800;
            if (distance > 83 && distance < 156 && Tesseract_CreatureLane(play, &actor->world.pos, angle, 36) &&
                Tesseract_CreatureLane(play, &actor->world.pos, toward + 0x2800, 36))
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_WEAVE, angle, 8, 16);
            break;
        case TESS_CREATURE_SECOND_BELL:
        case TESS_CREATURE_LONG_SHADOW:
        case TESS_CREATURE_RETURNING_SPARKS:
            clear = affix == TESS_CREATURE_SECOND_BELL ||
                    Tesseract_CreatureLane(play, &actor->world.pos, toward, affix == TESS_CREATURE_LONG_SHADOW ? 110 : 52);
            if (distance > 38 && distance < (affix == TESS_CREATURE_SECOND_BELL ? 95 : 170) && clear)
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_CAST, toward, 15, 8);
            break;
        case TESS_CREATURE_BROKEN_TEETH:
            if (!this->affixLowHealth && actor->colChkInfo.health <= this->affixMaxHealth / 2 &&
                Tesseract_CreatureLane(play, &actor->world.pos, toward, 66)) {
                EnWf_StartAffix(this, play, WOLFOS_AFFIX_CAST, toward, 12, 8);
            }
            break;
        default:
            break;
    }
}

static bool EnWf_ReachContact(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    bool clear = false;
    bool fresh = play->gameplayFrames - this->affixClawFrame <= 1;
    for (s32 i = 0; i < 2; i++) {
        ColliderJntSphElement* claw = &this->colliderSpheresElements[i];
        claw->info.toucherFlags &= ~TOUCH_ON;
        if (fresh && (!EnWf_UsesThrust(affix) || i == 0) &&
            Tesseract_CreatureSwingClear(play, &this->actor, &claw->dim.worldSphere)) {
            claw->info.toucherFlags |= TOUCH_ON;
            clear = true;
        }
    }
    return clear;
}

static void EnWf_HauntboundDrift(EnWf* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
}

static bool EnWf_StartHauntboundDrift(EnWf* this, PlayState* play) {
    Actor* actor = &this->actor;
    static const s16 offsets[] = { 0, -0x2000, 0x2000 };
    const f32 distance = 36.0f;
    for (s32 i = 0; i < ARRAY_COUNT(offsets); ++i) {
        const s16 yaw = this->hauntboundYaw + offsets[i];
        if (!Tesseract_HauntboundLane(play, actor, yaw, distance)) continue;

        this->hauntboundGoal = actor->world.pos;
        this->hauntboundGoal.x += Math_SinS(yaw) * distance;
        this->hauntboundGoal.z += Math_CosS(yaw) * distance;
        this->hauntboundTicks = 18;
        this->action = WOLFOS_ACTION_HAUNTBOUND_DRIFT;
        this->slashStatus = 0;
        actor->speedXZ = 0.0f;
        Animation_MorphToLoop(&this->skelAnime, &gWolfosRunningAnim, -3.0f);
        this->skelAnime.playSpeed = 0.65f;
        EnWf_SetupAction(this, EnWf_HauntboundDrift);
        Tesseract_CreatureTell(play, actor);
        return true;
    }
    return false;
}

static void EnWf_SteerHauntbound(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    Actor* actor = &this->actor;
    const f32 remaining = Math_Vec3f_DistXZ(&actor->world.pos, &this->hauntboundGoal);
    const s16 yaw = Actor_WorldYawTowardPoint(actor, &this->hauntboundGoal);
    const f32 speedRate = R_UPDATE_RATE * 0.5f;
    const f32 step = CLAMP_MAX(remaining, 2.5f * speedRate);
    const s16 turnFromLight = yaw - this->hauntboundYaw;
    if (affix != TESS_CREATURE_HAUNTBOUND || !this->hauntboundTicks || remaining <= 1.0f || speedRate <= 0.0f ||
        ABS(turnFromLight) >= 0x4000 || !Tesseract_HauntboundLane(play, actor, yaw, step)) {
        EnWf_SetupWait(this);
        return;
    }
    --this->hauntboundTicks;
    actor->world.rot.y = yaw;
    actor->speedXZ = step / speedRate;
    Math_ScaledStepToS(&actor->shape.rot.y, yaw, 0x1800);
}

static void EnWf_PackMove(EnWf* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    if (this->packOrder == TESS_PACK_COVER && this->packCoverTicks > 0) --this->packCoverTicks;
}

static void EnWf_TryPackOrder(EnWf* this, PlayState* play) {
    Actor* actor = &this->actor;
    bool grounded = (actor->bgCheckFlags & BGCHECKFLAG_GROUND) && !(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW);
    bool moving = this->action == WOLFOS_ACTION_PACK_MOVE;
    const TesseractCreatureAffix affix = Tesseract_CreatureAffix(actor);
    const bool nextPatternSlash = affix == TESS_CREATURE_BROKEN_PATTERN && this->action == WOLFOS_ACTION_SLASH &&
                                  this->skelAnime.curFrame == 0.0f && !this->brokenPatternRegistered;
    bool ready = grounded && (moving || nextPatternSlash || this->action == WOLFOS_ACTION_WAIT ||
                              this->action == WOLFOS_ACTION_RUN_AT_PLAYER ||
                              this->action == WOLFOS_ACTION_RUN_AROUND_PLAYER ||
                              this->action == WOLFOS_ACTION_SEARCH_FOR_PLAYER || this->action == WOLFOS_ACTION_SIDESTEP);
    bool recovering = grounded &&
        ((this->action == WOLFOS_ACTION_DAMAGED && this->skelAnime.curFrame >= 7.0f) ||
         (this->action == WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH &&
          this->skelAnime.curFrame <= this->skelAnime.endFrame + 3.0f) ||
         (moving && this->packOrder == TESS_PACK_COVER && this->packCoverTicks > 0));
    Vec3f destination;
    TesseractPackOrder order = Tesseract_CreaturePackOrder(play, actor, ready, recovering, &destination);

    if (order == TESS_PACK_NO_ORDER) {
        if (moving) EnWf_SetupWait(this);
        return;
    }
    if (order == TESS_PACK_CROSSFIRE) {
        const s16 yaw = Actor_WorldYawTowardActor(actor, &GET_PLAYER(play)->actor);
        EnWf_StartAffix(this, play, WOLFOS_AFFIX_BRACE, yaw, 34, 13);
        actor->shape.rot.y = yaw;
        return;
    }
    if (order == TESS_PACK_BLOCK || order == TESS_PACK_SHIELD_LINE) {
        if (order == TESS_PACK_BLOCK || this->action != WOLFOS_ACTION_BLOCKING) {
            actor->shape.rot.y = actor->world.rot.y = actor->yawTowardsPlayer;
            EnWf_SetupBlocking(this);
        }
        // Let the native block animation finish once the named Wolfos stops swinging.
        if (order == TESS_PACK_SHIELD_LINE) this->actionTimer = 2;
        return;
    }
    if (order == TESS_PACK_PRESS) {
        const s16 yaw = Actor_WorldYawTowardPoint(actor, &destination);
        const s16 previousYaw = actor->shape.rot.y;
        const bool backbiter = Tesseract_CreatureAffix(actor) == TESS_CREATURE_BACKBITER;
        EnWf_SetupSlash(this);
        actor->shape.rot.y = actor->world.rot.y = backbiter ? previousYaw : yaw;
        if (backbiter) this->affixYaw = yaw;
        this->riphunterSlash = true;
        this->affixCooldown = 32;
        return;
    }
    if (order == TESS_PACK_INTERCEPT && actor->xzDistToPlayer < 76.0f &&
        Tesseract_CreatureLane(play, &actor->world.pos, actor->yawTowardsPlayer, 32.0f)) {
        EnWf_SetupSlash(this);
        return;
    }

    f32 speed = 0.0f;
    s16 yaw = actor->yawTowardsPlayer;
    if (order == TESS_PACK_LOOK) {
        yaw = Actor_WorldYawTowardPoint(actor, &destination);
    } else if (order != TESS_PACK_HOLD && order != TESS_PACK_WALLGUARD) {
        const f32 distance = Math_Vec3f_DistXZ(&actor->world.pos, &destination);
        const bool straightRetreat = order == TESS_PACK_RETREAT &&
            (affix == TESS_CREATURE_CROWDSHY || affix == TESS_CREATURE_BROKEN_PATTERN ||
             affix == TESS_CREATURE_OPENFIELD);
        if (straightRetreat || order == TESS_PACK_TRACK) {
            // These validated routes steer straight and stop at the requested endpoint.
            const f32 speedRate = R_UPDATE_RATE * 0.5f;
            if (distance > 1.0f && speedRate > 0.0f) {
                yaw = Actor_WorldYawTowardPoint(actor, &destination);
                speed = CLAMP_MAX(distance / speedRate, 6.0f);
            }
        } else if (distance > 13.0f) {
            yaw = Actor_WorldYawTowardPoint(actor, &destination);
            const bool ledgewise = order == TESS_PACK_RETREAT &&
                                   Tesseract_CreatureAffix(actor) == TESS_CREATURE_LEDGEWISE;
            if (order == TESS_PACK_RETREAT && !ledgewise &&
                !Tesseract_CreatureLane(play, &actor->world.pos, yaw, 22.0f)) {
                yaw += 0x2000;
                if (!Tesseract_CreatureLane(play, &actor->world.pos, yaw, 22.0f)) yaw -= 0x4000;
            }
            if (ledgewise || Tesseract_CreatureLane(play, &actor->world.pos, yaw, 13.0f)) {
                if (order == TESS_PACK_HURRIED_RETREAT) {
                    speed = 8.0f;
                } else {
                    speed = order == TESS_PACK_INTERCEPT || order == TESS_PACK_RETREAT ? 6.0f : 5.0f;
                }
            }
        }
    }
    if (!moving || (speed == 0.0f) != (actor->speedXZ == 0.0f)) {
        Animation_MorphToLoop(&this->skelAnime, speed == 0.0f ? &gWolfosWaitingAnim : &gWolfosRunningAnim, -3.0f);
    }
    if (order == TESS_PACK_COVER && (!moving || this->packOrder != TESS_PACK_COVER)) this->packCoverTicks = 22;
    if (order == TESS_PACK_RETREAT && (!moving || this->packOrder != TESS_PACK_RETREAT)) {
        Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
    }

    if ((!moving || this->packOrder != order) &&
        (order == TESS_PACK_WALLGUARD ||
         (order == TESS_PACK_RETREAT && Tesseract_CreatureAffix(actor) == TESS_CREATURE_LEDGEWISE))) {
        Tesseract_CreatureTell(play, actor);
    }
    this->packOrder = order;
    this->action = WOLFOS_ACTION_PACK_MOVE;
    this->slashStatus = 0;
    actor->speedXZ = speed;
    actor->world.rot.y = yaw;
    const bool facePlayer = (speed == 0.0f && order != TESS_PACK_LOOK) || order == TESS_PACK_COVER ||
                            order == TESS_PACK_RETREAT || order == TESS_PACK_HURRIED_RETREAT;
    const s16 facing = facePlayer ? actor->yawTowardsPlayer : yaw;
    Math_ScaledStepToS(&actor->shape.rot.y, facing, 0x1800);
    EnWf_SetupAction(this, EnWf_PackMove);
}

static void EnWf_RiphunterRun(EnWf* this, PlayState* play) {
    this->skelAnime.playSpeed = this->actor.speedXZ * 0.175f;
    SkelAnime_Update(&this->skelAnime);
}

static void EnWf_UpdateDirectedHunt(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    Actor* actor = &this->actor;
    if (this->action != WOLFOS_ACTION_SLASH) this->riphunterSlash = false;
    bool pursuing = this->action == WOLFOS_ACTION_RIPHUNT;
    // Once the first claw is active, let the native swing resolve at its committed yaw.
    bool winding = this->riphunterSlash && this->skelAnime.curFrame <= 9.0f;
    bool ready = this->action == WOLFOS_ACTION_WAIT || this->action == WOLFOS_ACTION_RUN_AT_PLAYER ||
                 this->action == WOLFOS_ACTION_RUN_AROUND_PLAYER || this->action == WOLFOS_ACTION_SEARCH_FOR_PLAYER ||
                 this->action == WOLFOS_ACTION_SIDESTEP;
    if (!ready && !pursuing && !winding) return;

    u32 targetFrame = 0;
    Actor* target;
    if (affix == TESS_CREATURE_POUCHSNIFF) {
        target = Tesseract_PouchsniffTarget(play, actor, &targetFrame);
    } else if (affix == TESS_CREATURE_GRUDGING) {
        target = Tesseract_GrudgingTarget(play, actor, &targetFrame);
    } else {
        target = Tesseract_RiphunterTarget(play, actor, &targetFrame);
    }
    bool grounded = (actor->bgCheckFlags & BGCHECKFLAG_GROUND) && !(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW);
    if (pursuing || winding) {
        if (!target || !grounded || targetFrame != this->riphunterBurstFrame) {
            this->riphunterSlash = false;
            this->slashStatus = 0;
            EnWf_SetupWait(this);
            return;
        }
        if (winding) return;
    } else {
        if (!target || !grounded || targetFrame == this->riphunterBurstFrame) return;
        this->riphunterBurstFrame = targetFrame;
        EnWf_SetupRunAtPlayer(this, play);
        this->action = WOLFOS_ACTION_RIPHUNT;
        EnWf_SetupAction(this, EnWf_RiphunterRun);
        Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
        Tesseract_CreatureTell(play, actor);
    }

    s16 yaw = Actor_WorldYawTowardActor(actor, target);
    Math_ScaledStepToS(&actor->shape.rot.y, yaw, 0x1800);
    actor->world.rot.y = actor->shape.rot.y;
    s16 turn = yaw - actor->shape.rot.y;
    if (ABS(turn) <= 0x800 && Actor_WorldDistXZToActor(actor, target) <= 42.0f) {
        EnWf_SetupSlash(this);
        actor->shape.rot.y = actor->world.rot.y = yaw;
        this->riphunterSlash = true;
    } else {
        actor->speedXZ = ABS(turn) <= 0x2000 && Tesseract_CreatureLane(play, &actor->world.pos, actor->world.rot.y, 14)
                             ? 7.0f : 0.0f;
    }
}

static bool EnWf_SpentShellReady(const EnWf* this) {
    const Actor* actor = &this->actor;
    return (actor->bgCheckFlags & BGCHECKFLAG_GROUND) && !(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) &&
           !actor->freezeTimer && actor->colChkInfo.damageEffect != ENWF_DMGEFF_ICE_MAGIC &&
           (!actor->colorFilterTimer || !(actor->colorFilterParams & 0x4000));
}

static void EnWf_SpentShellOpen(EnWf* this, PlayState* play) {
    if (!EnWf_SpentShellReady(this) || !Tesseract_SpentShellOpening(play, &this->actor)) {
        EnWf_SetupWait(this);
        return;
    }
    SkelAnime_Update(&this->skelAnime);
}

enum {
    WOLFOS_VEILED_FRAMES = 12,
    WOLFOS_VEILED_TRAIL_FRAMES = 8,
};

static bool EnWf_VeiledReady(const EnWf* this, PlayState* play) {
    const Actor* actor = &this->actor;
    return this->action == WOLFOS_ACTION_SIDESTEP && EnWf_AfterimageRoom(play, actor) &&
           Tesseract_IsEncounterMember(actor) && Tesseract_FieldActive(play) &&
           (actor->bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_WALL)) == BGCHECKFLAG_GROUND &&
           actor->speedXZ > 0.0f && !(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) &&
           !actor->freezeTimer && !actor->colorFilterTimer && !this->fireTimer &&
           actor->colChkInfo.damageEffect != ENWF_DMGEFF_ICE_MAGIC;
}

static void EnWf_VeiledTrail(PlayState* play, const Vec3f* origin, u32 age) {
    EffectSsKiraKiraInitParams glint = { 0 };
    glint.pos = *origin;
    glint.pos.y += 16.0f;
    glint.velocity.y = 0.6f;
    glint.primColor = (Color_RGBA8){ 143, 249, 226, 255 };
    glint.envColor = (Color_RGBA8){ 44, 131, 120, 255 };
    glint.scale = 1700;
    // This native sparkle mode uses a fixed pulse instead of drawing from the gameplay RNG.
    glint.life = -CLAMP_MAX(WOLFOS_VEILED_TRAIL_FRAMES, (s32)(WOLFOS_VEILED_FRAMES - age));
    glint.yaw = (s16)(age * 0x1000);
    EffectSs_Spawn(play, EFFECT_SS_KIRAKIRA, 128, &glint);
}

static void EnWf_UpdateVeiled(EnWf* this, PlayState* play, s32 previousAction) {
    if (this->action != WOLFOS_ACTION_SIDESTEP || previousAction != WOLFOS_ACTION_SIDESTEP) {
        this->veiledUsed = this->veiledActive = false;
        return;
    }

    const Actor* actor = &this->actor;
    const f32 dx = actor->world.pos.x - actor->prevPos.x;
    const f32 dz = actor->world.pos.z - actor->prevPos.z;
    const f32 lateral = dx * Math_CosS(actor->yawTowardsPlayer) - dz * Math_SinS(actor->yawTowardsPlayer);
    if (!EnWf_VeiledReady(this, play) || fabsf(lateral) < 2.0f) {
        this->veiledActive = false;
        return;
    }
    if (!this->veiledUsed) {
        this->veiledUsed = this->veiledActive = true;
        this->veiledFrame = play->gameplayFrames;
    }
    const u32 age = play->gameplayFrames - this->veiledFrame;
    if (age >= WOLFOS_VEILED_FRAMES) this->veiledActive = false;
    if (this->veiledActive && age % 3 == 0) EnWf_VeiledTrail(play, &actor->prevPos, age);
}

static u8 EnWf_VeiledTint(const EnWf* this, PlayState* play) {
    const u32 age = play->gameplayFrames - this->veiledFrame;
    if (!this->veiledActive || age >= WOLFOS_VEILED_FRAMES || !EnWf_VeiledReady(this, play) ||
        Tesseract_CreatureAffix(&this->actor) != TESS_CREATURE_VEILED) {
        return 0;
    }
    const u32 edge = CLAMP_MAX(age + 1, WOLFOS_VEILED_FRAMES - age);
    return (u8)(CLAMP_MAX(edge, 4u) * 48u);
}

static bool EnWf_CloakAction(const EnWf* this) {
    // Keep the entire guard and attack pose visible. A stunned Wolfos is still a stationary Light target.
    const bool quiet = this->action == WOLFOS_ACTION_WAIT || this->action == WOLFOS_ACTION_RUN_AT_PLAYER ||
                       this->action == WOLFOS_ACTION_SEARCH_FOR_PLAYER || this->action == WOLFOS_ACTION_RUN_AROUND_PLAYER ||
                       this->action == WOLFOS_ACTION_SIDESTEP || this->action == WOLFOS_ACTION_STUNNED;
    return quiet && !this->fireTimer && !this->actor.freezeTimer &&
           (!this->actor.colorFilterTimer || this->action == WOLFOS_ACTION_STUNNED);
}

static void EnWf_UpdateCloak(EnWf* this, PlayState* play, TesseractCreatureAffix affix) {
    Actor* actor = &this->actor;
    Player* player = GET_PLAYER(play);
    const bool focused = player->focusActor == actor;
    // The player can use friendly movement while carrying a throwable. Check hostility on the target.
    const bool acquired = focused && !this->previouslyFocused && player->autoLockOnActor != actor &&
                          player->zTargetActiveTimer == 15 && actor->isTargeted &&
                          (player->stateFlags1 & PLAYER_STATE1_Z_TARGETING) &&
                          CHECK_FLAG_ALL(actor->flags, ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE);
    this->previouslyFocused = focused;
    if (!actor->colChkInfo.health || !EnWf_AfterimageRoom(play, actor) || !Tesseract_FieldActive(play)) {
        if (!this->lanternBroken) this->cloakRevealed = false;
        this->fadeTicks = this->revealTicks = 0;
        return;
    }

    if (this->lanternBroken) {
        if (this->lanternHitFrame != play->gameplayFrames && this->revealTicks) --this->revealTicks;
        return;
    }
    if (affix == TESS_CREATURE_LAST_LANTERN && this->action != WOLFOS_ACTION_WAIT_TO_APPEAR &&
        play->gameplayFrames % 3 == 0) {
        Vec3f lamp = actor->world.pos;
        Vec3f still = { 0 };
        Color_RGBA8 glow = { 255, 203, 71, 255 };
        Color_RGBA8 edge = { 229, 108, 14, 255 };
        lamp.y += 42.0f;
        EffectSsKiraKira_SpawnSmall(play, &lamp, &still, &still, &glow, &edge);
    }
    if (affix == TESS_CREATURE_FADING_FOOTPRINTS && acquired &&
        play->gameplayFrames - this->concealedDrawFrame == 1 && this->fadeTicks == WOLFOS_FADE_TICKS) {
        Tesseract_LanternWatchReveal(play, actor);
        this->revealTicks = WOLFOS_FOOTPRINT_REVEAL + Tesseract_FarLanternTicks(play, actor);
        Tesseract_CreatureTell(play, actor);
    }
    // Damage resolves before cloak update. Preserve the last visible tick through the next AC pass.
    this->cloakRevealed = this->revealTicks != 0;
    if (this->revealTicks || !EnWf_CloakAction(this)) {
        this->fadeTicks = 0;
        if (this->revealTicks) --this->revealTicks;
        return;
    }
    if (this->fadeTicks < WOLFOS_FADE_TICKS) ++this->fadeTicks;
    if (this->fadeTicks == WOLFOS_FADE_TICKS && !(play->gameplayFrames & 3)) {
        EnWf_VeiledTrail(play, &actor->world.pos, 0);
    }
}

enum { WOLFOS_FOG_TICKS = 40, WOLFOS_FOG_INTERVAL = 120 };

static bool EnWf_FogReady(const EnWf* this, PlayState* play) {
    const Actor* actor = &this->actor;
    // Never hide the attack, block, stun or hit reaction. The patch stays where it was called.
    const bool quiet = this->action == WOLFOS_ACTION_WAIT || this->action == WOLFOS_ACTION_SEARCH_FOR_PLAYER ||
                       this->action == WOLFOS_ACTION_RUN_AT_PLAYER || this->action == WOLFOS_ACTION_RUN_AROUND_PLAYER ||
                       this->action == WOLFOS_ACTION_SIDESTEP;
    return quiet && actor->xzDistToPlayer >= 120.0f && actor->colChkInfo.health &&
           EnWf_AfterimageRoom(play, actor) && Tesseract_FieldActive(play) && Tesseract_IsEncounterMember(actor) &&
           (actor->bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_WALL | BGCHECKFLAG_WATER)) == BGCHECKFLAG_GROUND &&
           actor->floorBgId == BGCHECK_SCENE && actor->floorPoly && actor->floorPoly->normal.y >= 0x6000 &&
           !actor->colorFilterTimer && !actor->freezeTimer && !this->fireTimer &&
           !(actor->flags & ACTOR_FLAG_ATTACHED_TO_ARROW);
}

static void EnWf_UpdateFog(EnWf* this, PlayState* play) {
    if (this->fogCooldown) --this->fogCooldown;
    if (this->fogTicks) --this->fogTicks;
    if (!this->fogCooldown && EnWf_FogReady(this, play)) {
        this->fogCenter = this->actor.world.pos;
        this->fogTicks = WOLFOS_FOG_TICKS;
        this->fogCooldown = WOLFOS_FOG_INTERVAL;
        Tesseract_CreatureTell(play, &this->actor);
    }
}

static bool EnWf_InFog(const EnWf* this, PlayState* play) {
    const Vec3f* pos = &this->actor.world.pos;
    return this->fogTicks && EnWf_FogReady(this, play) && fabsf(pos->y - this->fogCenter.y) < 12.0f &&
           SQ(pos->x - this->fogCenter.x) + SQ(pos->z - this->fogCenter.z) <= SQ(42.0f);
}

static void EnWf_RecoverRestlessStamina(EnWf* this, s32 motion, bool wasGrounded) {
    if (this->affixCooldown == 0 || !this->actor.colChkInfo.health || motion == WOLFOS_ACTION_SLASH ||
        this->action == WOLFOS_ACTION_SLASH) {
        return;
    }

    const Actor* actor = &this->actor;
    const bool traveling = motion == WOLFOS_ACTION_RUN_AT_PLAYER || motion == WOLFOS_ACTION_RUN_AROUND_PLAYER ||
                           motion == WOLFOS_ACTION_SIDESTEP;
    const f32 dx = actor->world.pos.x - actor->prevPos.x;
    const f32 dz = actor->world.pos.z - actor->prevPos.z;
    // Use actual grounded travel, excluding contact displacement and attack movement.
    const bool moving = traveling && wasGrounded && (actor->bgCheckFlags & BGCHECKFLAG_GROUND) &&
                        actor->colChkInfo.displacement.x == 0.0f && actor->colChkInfo.displacement.z == 0.0f &&
                        SQ(dx) + SQ(dz) >= 1.0f;
    const s16 recovered = moving ? 3 : 1;
    this->affixCooldown = CLAMP_MIN(this->affixCooldown - recovered, 0);
}

void EnWf_Update(Actor* thisx, PlayState* play) {
    s32 pad;
    EnWf* this = (EnWf*)thisx;
    TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    const f32 poseScale = Tesseract_CreaturePoseScale(&this->actor);
    s32 before = this->action;
    const f32 beforeSlashFrame = this->skelAnime.curFrame;
    if (this->echoingPhase != WOLFOS_ECHOING_NONE) {
        if (!EnWf_EchoingReady(this, play) || play->gameplayFrames - this->echoingFrame != 1) {
            this->echoingPhase = WOLFOS_ECHOING_NONE;
            if (this->action == WOLFOS_ACTION_ECHOING_TELL || this->action == WOLFOS_ACTION_SLASH ||
                this->action == WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH) {
                this->slashStatus = 0;
                EnWf_SetupWait(this);
            }
        } else if (this->echoingPhase == WOLFOS_ECHOING_PURSUIT && --this->echoingPursuitTicks == 0) {
            this->echoingPhase = WOLFOS_ECHOING_NONE;
        }
    }
    if (this->afterimageActive &&
        (!EnWf_AfterimageRoom(play, &this->actor) ||
         play->gameplayFrames - this->afterimageFrame >= EnWf_DecoyLifetime(affix))) {
        this->afterimageActive = false;
        this->hollowStepPhase = WOLFOS_HOLLOW_STEP_NONE;
    }
    if (this->hollowStepPhase == WOLFOS_HOLLOW_STEP_STARTING && this->action != WOLFOS_ACTION_BACKFLIP_AWAY) {
        this->hollowStepPhase = WOLFOS_HOLLOW_STEP_NONE;
    }
    const bool unreleasedBrace = (affix == TESS_CREATURE_UNSPENT_WRATH || affix == TESS_CREATURE_QUICK_RESET) &&
                                 before == WOLFOS_ACTION_AFFIX && this->affixMode == WOLFOS_AFFIX_BRACE &&
                                 this->affixTicks > this->affixActiveTicks;
    u8 health = this->actor.colChkInfo.health;
    if ((affix == TESS_CREATURE_CRACKED_FLOOR || affix == TESS_CREATURE_SECOND_THRUST) &&
        before == WOLFOS_ACTION_SLASH &&
        this->colliderSpheres.base.atFlags & (AT_HIT | AT_BOUNCED)) this->affixSlashContact = true;

    if (affix == TESS_CREATURE_EXPOSED && before == WOLFOS_ACTION_SLASH) {
        Tesseract_CreatureArmorOnContact(play, &this->actor, &this->colliderSpheres.base);
    } else if ((affix == TESS_CREATURE_WARDED || affix == TESS_CREATURE_GLASS_HALL ||
                affix == TESS_CREATURE_REFORMING) &&
               before != WOLFOS_ACTION_WAIT_TO_APPEAR) {
        Tesseract_CreatureWardUpdate(play, &this->actor);
    }
    if (affix == TESS_CREATURE_EMBERCLAD && before != WOLFOS_ACTION_WAIT_TO_APPEAR && play->gameplayFrames % 18 == 0) {
        Tesseract_CreatureElementTell(play, &this->actor);
    }
    if (affix == TESS_CREATURE_COLD_SHOULDER && this->coldShoulderTurning &&
        (this->actor.colorFilterTimer <= 4 || this->action != WOLFOS_ACTION_DAMAGED)) {
        this->coldShoulderTurning = false;
    }
    this->heelStrike = false;
    if (before == WOLFOS_ACTION_RAISED_HEEL) {
        for (s32 i = 0; i < 2; ++i) {
            this->colliderSpheresElements[i].info.toucher.effect = HIT_SPECIAL_EFFECT_NONE;
            this->colliderSpheresElements[i].info.toucherFlags |= TOUCH_ON;
        }
    }
    EnWf_UpdateDamage(this, play, affix);
    // Damaged may choose another action later in this update. A renewed flinch is not a new stagger.
    if (before != WOLFOS_ACTION_DAMAGED && before != WOLFOS_ACTION_STUNNED &&
        this->action == WOLFOS_ACTION_DAMAGED && this->actor.colChkInfo.health) {
        Tesseract_ForgeWolfosStagger(play, &this->actor, health);
    }
    if (this->echoingPhase != WOLFOS_ECHOING_NONE &&
        (health != this->actor.colChkInfo.health || this->action == WOLFOS_ACTION_DAMAGED ||
         this->action == WOLFOS_ACTION_STUNNED)) {
        if (this->action == WOLFOS_ACTION_ECHOING_TELL ||
            (this->echoingPhase == WOLFOS_ECHOING_REPLAY && this->action == WOLFOS_ACTION_SLASH)) {
            this->slashStatus = 0;
            EnWf_SetupWait(this);
        }
        this->echoingPhase = WOLFOS_ECHOING_NONE;
    }
    if (affix == TESS_CREATURE_COLD_SHOULDER) this->coldShoulderPending = false;
    // Damage intake uses the previous update's exposure, including its last registered tick.
    this->staggerDebtExposed = false;
    if ((affix == TESS_CREATURE_WRATHFUL || affix == TESS_CREATURE_PANICKED || affix == TESS_CREATURE_BEACON ||
         affix == TESS_CREATURE_ROCK_GARDEN) && this->actor.colChkInfo.health < health) {
        Tesseract_CreatureLowHealthHit(play, &this->actor, health);
    }
    if (before == WOLFOS_ACTION_AFFIX && this->action == WOLFOS_ACTION_DAMAGED &&
        this->actor.colChkInfo.health && this->actor.colChkInfo.health < health) {
        // Damaged can choose a new action later in this update. Confirm the interruption here.
        Tesseract_ConfirmWolfosOverwatcher(play, &this->actor);
        // These authored casts share the existing cooldown. Leave damage recovery and movement alone.
        this->affixCooldown += Tesseract_ConfirmWolfosStingturn(play, &this->actor);
    }
    if (before == WOLFOS_ACTION_AFFIX &&
        (affix == TESS_CREATURE_ROOTCALLING || affix == TESS_CREATURE_MASKWEAVING ||
         affix == TESS_CREATURE_WOVEN_CAGE || affix == TESS_CREATURE_REFORMING || affix == TESS_CREATURE_BELL_TOLL ||
         (unreleasedBrace && this->actor.colChkInfo.health)) &&
        (this->action == WOLFOS_ACTION_STUNNED ||
         (this->action == WOLFOS_ACTION_DAMAGED && this->actor.colChkInfo.health < health))) {
        Tesseract_CreatureInterrupted(play, &this->actor);
    }
    if (!this->actor.colChkInfo.health) Tesseract_UpdateCreatureHazards(play, &this->actor);

    if (affix != TESS_CREATURE_ORDINARY && this->actor.colChkInfo.health) {
        bool stagger = (this->action == WOLFOS_ACTION_DAMAGED || this->action == WOLFOS_ACTION_STUNNED) &&
                       (before != this->action || health != this->actor.colChkInfo.health);
        if (affix != TESS_CREATURE_RESTLESS && this->affixCooldown > 0) --this->affixCooldown;
        if (stagger && affix == TESS_CREATURE_RELENTLESS && before == WOLFOS_ACTION_AFFIX &&
            this->affixMode == WOLFOS_AFFIX_DASH && this->affixTicks < this->affixActiveTicks) {
            this->affixRetryDash = true;
        } else if (stagger && affix == TESS_CREATURE_STONE_RAIN && this->affixCooldown == 0) {
            this->affixCooldown = 88;
            Tesseract_CreatureTell(play, &this->actor);
            Tesseract_CreatureHazard(play, &this->actor, this->actor.yawTowardsPlayer);
        } else if (stagger && affix == TESS_CREATURE_SOOT_RING && before == WOLFOS_ACTION_SLASH) {
            Tesseract_CreatureInterrupted(play, &this->actor);
        } else if (stagger && affix == TESS_CREATURE_ANCHORFOOT && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
            Tesseract_CreatureTell(play, &this->actor);
        }
        Tesseract_UpdateCreatureHazards(play, &this->actor);
        if (this->action == WOLFOS_ACTION_SLASH && this->colliderSpheres.base.atFlags & AT_BOUNCED &&
            this->colliderSpheres.base.at == &GET_PLAYER(play)->actor &&
            (affix == TESS_CREATURE_RETREATING || affix == TESS_CREATURE_SPLINTERS)) {
            if (affix == TESS_CREATURE_RETREATING) {
                this->affixRetreat = true;
            } else if (this->affixCooldown == 0) {
                this->affixCooldown = 66;
                Tesseract_CreatureTell(play, &this->actor);
                Tesseract_CreatureHazard(play, &this->actor, this->actor.shape.rot.y);
            }
            EnWf_SetupRecoilFromBlockedSlash(this);
        }
    }

    if (this->action == WOLFOS_ACTION_AFFIX && this->affixMode == WOLFOS_AFFIX_SHALLOWS &&
        this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_ICE_MAGIC) {
        EnWf_SetupWait(this);
    }
    if (this->action == WOLFOS_ACTION_AFFIX && this->affixMode == WOLFOS_AFFIX_WALL_BOUNCE &&
        (this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_ICE_MAGIC ||
         !Tesseract_WallBounceStep(play, &this->actor))) {
        EnWf_SetupWait(this);
    }

    if (this->action == WOLFOS_ACTION_AFFIX &&
        (this->affixMode == WOLFOS_AFFIX_PATH_DASH || this->affixMode == WOLFOS_AFFIX_PATHCUT) &&
        (this->actor.colChkInfo.damageEffect == ENWF_DMGEFF_ICE_MAGIC ||
         !Tesseract_PathcuttingStep(play, &this->actor, this->affixYaw, false,
                                  this->affixMode == WOLFOS_AFFIX_PATHCUT))) {
        EnWf_SetupWait(this);
    }

    if (affix == TESS_CREATURE_SPENT_SHELL && this->action >= WOLFOS_ACTION_WAIT &&
        this->action != WOLFOS_ACTION_STUNNED && this->action != WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH &&
        this->action != WOLFOS_ACTION_SPENT_SHELL_OPEN && EnWf_SpentShellReady(this) &&
        Tesseract_SpentShellOpening(play, &this->actor)) {
        // This native action registers the ordinary soft body and tail, with no guard or outgoing claw.
        this->actor.speedXZ = 0.0f;
        this->slashStatus = 0;
        this->action = WOLFOS_ACTION_SPENT_SHELL_OPEN;
        Animation_MorphToLoop(&this->skelAnime, &gWolfosWaitingAnim, -3.0f);
        EnWf_SetupAction(this, EnWf_SpentShellOpen);
    }

    if (this->actor.colChkInfo.damageEffect != ENWF_DMGEFF_ICE_MAGIC) {
        const bool trailLeap = (affix == TESS_CREATURE_LOST_TRAIL || affix == TESS_CREATURE_LAST_WATCH) &&
                               this->action == WOLFOS_ACTION_TURN_TOWARDS_PLAYER;
        if (!trailLeap) EnWf_TryPackOrder(this, play);
        if (this->action == WOLFOS_ACTION_HAUNTBOUND_DRIFT) EnWf_SteerHauntbound(this, play, affix);
        if (affix == TESS_CREATURE_RIPHUNTER || affix == TESS_CREATURE_GRUDGING || affix == TESS_CREATURE_POUCHSNIFF) {
            EnWf_UpdateDirectedHunt(this, play, affix);
        }
        f32 speed = this->actor.speedXZ;
        if (this->action == WOLFOS_ACTION_RUN_AT_PLAYER || this->action == WOLFOS_ACTION_RIPHUNT) {
            this->actor.speedXZ = Tesseract_SariaCapWolfosTravel(play, &this->actor,
                                                               Tesseract_EncounterTravelSpeed(&this->actor));
        } else if (this->action == WOLFOS_ACTION_RUN_AROUND_PLAYER && Tesseract_CreatureLegacy(&this->actor)) {
            this->actor.speedXZ = Tesseract_EncounterTravelSpeed(&this->actor);
        }
        if (affix == TESS_CREATURE_ANCHORFOOT && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
            this->actor.colChkInfo.displacement.x *= 0.25f;
            this->actor.colChkInfo.displacement.z *= 0.25f;
        }
        if (this->action == WOLFOS_ACTION_AFFIX && this->affixMode == WOLFOS_AFFIX_SHALLOWS) {
            this->actor.speedXZ = Tesseract_ShallowHopSpeed(play, &this->actor);
        }
        if (this->action == WOLFOS_ACTION_AFFIX && this->affixMode == WOLFOS_AFFIX_MOTESPUN) {
            if (Tesseract_MotespunStep(play, &this->actor)) {
                this->actor.speedXZ = 1.0f;
            } else {
                EnWf_SetupWait(this);
                speed = 0.0f;
            }
        }
        if (affix == TESS_CREATURE_LOW_ARCH && this->action == WOLFOS_ACTION_SHAPE_GUARD) {
            EnWf_SteerLowArch(this, play);
        }
        const s32 motion = this->action;
        const bool wasGrounded = this->actor.bgCheckFlags & BGCHECKFLAG_GROUND;
        Actor_MoveXZGravity(&this->actor);
        this->actor.speedXZ = speed;
        Actor_UpdateBgCheckInfo(play, &this->actor, 32.0f * poseScale, 30.0f * poseScale, 60.0f * poseScale, 0x1D);
        // Check the actual landing before the native somersault can face Link or start a slash.
        bool blindLeap = false;
        if (trailLeap) {
            if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
                EnWf_TryPackOrder(this, play);
            } else {
                Vec3f unused;
                blindLeap = Tesseract_CreaturePackOrder(play, &this->actor, false, false, &unused) == TESS_PACK_LOOK;
            }
        }
        if (blindLeap) {
            this->slashStatus = 0;
            SkelAnime_Update(&this->skelAnime);
        } else {
            if (affix != TESS_CREATURE_ORDINARY && this->actor.colChkInfo.health) EnWf_TryAffix(this, play, affix);
            this->actionFunc(this, play);
        }
        if (this->echoingPhase == WOLFOS_ECHOING_PURSUIT && this->action == WOLFOS_ACTION_SLASH) {
            if (EnWf_EchoingReady(this, play) && EnWf_EchoingInReach(this, play)) {
                EnWf_StartEchoingTell(this, play);
            } else {
                this->echoingPhase = WOLFOS_ECHOING_TRACKING;
            }
        }
        if (affix == TESS_CREATURE_FADING_CREST &&
            (this->action == WOLFOS_ACTION_WAIT || Tesseract_CreatureCastWindingUp(&this->actor))) {
            Tesseract_FadingCrestPause(play, &this->actor);
        }
        if (affix == TESS_CREATURE_CHASER) {
            const bool slashing = this->action == WOLFOS_ACTION_SLASH;
            const f32 slashFrame = slashing ? this->skelAnime.curFrame : -1.0f;
            const bool started = slashing && (before != WOLFOS_ACTION_SLASH || slashFrame < beforeSlashFrame);
            if (Tesseract_ObserveChaserDodge(play, &this->actor, started, slashFrame)) {
                Audio_PlayActorSound2(&this->actor, NA_SE_EN_WOLFOS_CRY);
            }
        }
        if (blindLeap) {
            this->unk_4D4.y = 0;
        } else {
            func_80B36F40(this, play);
        }
        if (affix == TESS_CREATURE_RESTLESS) EnWf_RecoverRestlessStamina(this, motion, wasGrounded);
    }

    if (this->actor.bgCheckFlags & (1 | 2)) {
        func_800359B8(&this->actor, this->actor.shape.rot.y, &this->actor.shape.rot);
    } else {
        Math_SmoothStepToS(&this->actor.shape.rot.x, 0, 1, 1000, 0);
        Math_SmoothStepToS(&this->actor.shape.rot.z, 0, 1, 1000, 0);
    }

    if (affix == TESS_CREATURE_ANCHORFOOT) {
        this->actor.colChkInfo.mass = (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ? MASS_IMMOVABLE : MASS_HEAVY;
    } else if ((affix == TESS_CREATURE_LOWGUARD || affix == TESS_CREATURE_LOW_ARCH) &&
               this->action != WOLFOS_ACTION_WAIT_TO_APPEAR) {
        f32 height = 1.0f;
        if (this->action == WOLFOS_ACTION_SHAPE_GUARD) {
            // Ease in and out so the AC cylinders follow the visible crouch.
            const f32 blendIn = (WOLFOS_LOW_GUARD_TICKS - this->affixTicks) / (f32)WOLFOS_LOW_GUARD_BLEND_TICKS;
            const f32 blendOut = this->affixTicks / (f32)WOLFOS_LOW_GUARD_BLEND_TICKS;
            const f32 blend = CLAMP_MAX(blendIn, blendOut);
            height -= 0.42f * CLAMP_MAX(blend, 1.0f);
        }
        this->actor.scale.y = this->actor.scale.x * height;
        height *= poseScale;
        this->colliderCylinderBody.dim.height = sBodyCylinderInit.dim.height * height;
        this->colliderCylinderTail.dim.height = sTailCylinderInit.dim.height * height;
        this->colliderCylinderTail.dim.yShift = sTailCylinderInit.dim.yShift * height;
    }

    if (affix == TESS_CREATURE_FADING_FOOTPRINTS || affix == TESS_CREATURE_LANTERN_FLARE ||
        affix == TESS_CREATURE_LAST_LANTERN) {
        EnWf_UpdateCloak(this, play, affix);
        this->lanternHit = false;
    }
    if (affix == TESS_CREATURE_FOGCALLER) EnWf_UpdateFog(this, play);
    if (affix == TESS_CREATURE_VEILED) {
        EnWf_UpdateVeiled(this, play, before);
    } else {
        this->veiledUsed = this->veiledActive = false;
    }

    CollisionCheck_SetOC(play, &play->colChkCtx, &this->colliderSpheres.base);

    if (affix == TESS_CREATURE_PLATED && this->action == WOLFOS_ACTION_BLOCKING) {
        CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderSpheres.base);
    }
    if (EnWf_CanTakeHit(this, affix)) {
        if ((this->actor.colorFilterTimer == 0) || !(this->actor.colorFilterParams & 0x4000)) {
            Collider_UpdateCylinder(&this->actor, &this->colliderCylinderBody);
            const s32 tail = CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderCylinderTail.base);
            const s32 body = CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderCylinderBody.base);
            if (this->action == WOLFOS_ACTION_SPENT_SHELL_OPEN && EnWf_SpentShellReady(this) && (tail >= 0 || body >= 0)) {
                Tesseract_SpentShellReceiverRegistered(play, &this->actor);
            }
        }
    }

    if (affix == TESS_CREATURE_HIGHGUARD) {
        bool raised = this->action == WOLFOS_ACTION_SHAPE_GUARD && this->affixTicks <= 11 && this->affixTicks > 3 &&
                      play->gameplayFrames - this->affixClawFrame <= 1;
        u32 guard = raised ? EnWf_OverheadAttack(this, play) : 0;
        for (s32 i = 0; i < ARRAY_COUNT(this->colliderSpheresElements); i++) {
            this->colliderSpheresElements[i].info.bumper.dmgFlags =
                guard ? (i < 2 ? guard : 0) : sJntSphItemsInit[i].info.bumper.dmgFlags;
            this->colliderSpheresElements[i].info.bumperFlags =
                guard ? (i < 2 ? BUMP_ON : BUMP_NONE) : sJntSphItemsInit[i].info.bumperFlags;
        }
        if (guard) CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderSpheres.base);
    }
    if (this->nockBrace && (this->action != WOLFOS_ACTION_BLOCKING || this->actionTimer <= 0 ||
                            !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
                            (affix != TESS_CREATURE_LINKED_GUARD && affix != TESS_CREATURE_IRON_RING) ||
                            !Tesseract_FieldActive(play) || !Tesseract_IsEncounterMember(&this->actor) ||
                            Tesseract_TrialRunning())) {
        this->nockBrace = false;
    }
    if (this->action == WOLFOS_ACTION_BLOCKING && affix != TESS_CREATURE_PLATED) {
        if (affix == TESS_CREATURE_IRONHIDE || affix == TESS_CREATURE_EMBERCLAD) {
            for (s32 i = 2; i < ARRAY_COUNT(this->colliderSpheresElements); ++i) {
                this->colliderSpheresElements[i].info.bumper.dmgFlags &= ~(DMG_HAMMER | DMG_EXPLOSIVE);
            }
        }
        const s32 guardSlot = CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderSpheres.base);
        if (affix == TESS_CREATURE_SHARED_FOOTING && this->actionTimer > 0 && guardSlot >= 0) {
            Tesseract_RecordFootingBrace(play, &this->actor);
        }
    }

    bool attackRegistered = false;
    if (this->action == WOLFOS_ACTION_RAISED_HEEL && this->heelStrike &&
        affix == TESS_CREATURE_RAISED_HEEL) {
        // One active pose. A culled draw leaves both elements disabled.
        this->affixClawFrame = play->gameplayFrames - 1u;
        for (s32 i = 0; i < 2; ++i) {
            this->colliderSpheresElements[i].info.toucherFlags &= ~TOUCH_ON;
            this->colliderSpheresElements[i].info.toucher.effect = HIT_SPECIAL_EFFECT_KNOCKBACK;
        }
        attackRegistered = CollisionCheck_SetAT(play, &play->colChkCtx, &this->colliderSpheres.base) >= 0;
    } else if (this->slashStatus > 0) {
        if (!(this->colliderSpheres.base.atFlags & AT_BOUNCED)) {
            if (!EnWf_UsesReachAttack(affix) ||
                (this->action == WOLFOS_ACTION_SLASH && EnWf_ReachContact(this, play, affix))) {
                attackRegistered = CollisionCheck_SetAT(play, &play->colChkCtx, &this->colliderSpheres.base) >= 0;
            }
        } else {
            EnWf_SetupRecoilFromBlockedSlash(this);
        }
    }
    if ((this->echoingPhase == WOLFOS_ECHOING_TRACKING || this->echoingPhase == WOLFOS_ECHOING_REGISTERED ||
         this->echoingPhase == WOLFOS_ECHOING_REPLAY) &&
        this->action != WOLFOS_ACTION_SLASH && this->action != WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH) {
        this->echoingPhase = WOLFOS_ECHOING_NONE;
    }
    if (this->echoingPhase != WOLFOS_ECHOING_NONE) {
        this->echoingFrame = play->gameplayFrames;
        if (this->echoingPhase == WOLFOS_ECHOING_TRACKING && attackRegistered && EnWf_EchoingReady(this, play) &&
            this->action == WOLFOS_ACTION_SLASH) {
            this->echoingPhase = WOLFOS_ECHOING_REGISTERED;
        }
    }
    if (affix == TESS_CREATURE_WAITING_BLADE) {
        Tesseract_ObserveWaitingBlade(play, &this->actor, attackRegistered && this->action == WOLFOS_ACTION_SLASH);
    }
    if (attackRegistered && this->action == WOLFOS_ACTION_SLASH && affix == TESS_CREATURE_BROKEN_PATTERN &&
        !this->brokenPatternRegistered) {
        // Both native claw windows belong to this one committed slash, even when they miss or bounce.
        this->brokenPatternRegistered = true;
        Tesseract_BrokenPatternSlash(play, &this->actor, this->brokenPatternTarget);
    }
    if (affix == TESS_CREATURE_MOONSTRUCK) {
        const u32 frame = play->gameplayFrames;
        this->moonstruckATFrame = attackRegistered && this->action == WOLFOS_ACTION_SLASH ? frame : frame - 1u;
    }
    if (attackRegistered && this->action == WOLFOS_ACTION_SLASH && affix == TESS_CREATURE_BREATHLESS) {
        this->breathlessSpent = true;
    }
    if (attackRegistered && this->action == WOLFOS_ACTION_SLASH && affix == TESS_CREATURE_THIRD_BEAT &&
        !this->thirdBeatRegistered) {
        // A registered slash counts even on a miss. Both native claw windows share this ordinal.
        this->thirdBeatRegistered = true;
        this->thirdBeatAttacks = (this->thirdBeatAttacks + 1) % 3;
    }
    if (this->action == WOLFOS_ACTION_SLASH &&
        (before != WOLFOS_ACTION_SLASH || this->skelAnime.curFrame < beforeSlashFrame)) {
        Tesseract_CreatureMarkDodgeRewardSlash(play, &this->actor);
    }
    if (affix == TESS_CREATURE_SHIELD_LINE && this->action == WOLFOS_ACTION_SLASH &&
        (before != WOLFOS_ACTION_SLASH || this->skelAnime.curFrame < beforeSlashFrame)) {
        Tesseract_SignalShieldLine(play, &this->actor);
    }
    if (affix == TESS_CREATURE_BACKBITER && this->action != WOLFOS_ACTION_SLASH) this->riphunterSlash = false;

    this->actor.focus.pos = this->actor.world.pos;
    this->actor.focus.pos.y += 25.0f * poseScale;

    if (this->eyeIndex == 0) {
        if ((Rand_ZeroOne() < 0.2f) && ((play->gameplayFrames % 4) == 0) && (this->actor.colorFilterTimer == 0)) {
            this->eyeIndex++;
        }
    } else {
        this->eyeIndex = (this->eyeIndex + 1) & 3;
    }
    if (affix == TESS_CREATURE_SHADOW_TWIN && Tesseract_CreatureCastWindingUp(&this->actor)) {
        EnWf_CopyDecoyPose(this);
    }
}

static f32 EnWf_RearingClawBlend(const EnWf* this) {
    const f32 frame = this->skelAnime.curFrame;
    if (this->action != WOLFOS_ACTION_SLASH || frame <= 6.0f || frame >= 16.0f) return 0.0f;

    // Draw advances past the frame tested by Slash. Hold the lift through the first AT sweep only.
    const f32 rise = CLAMP_MAX((frame - 6.0f) / 3.0f, 1.0f);
    return CLAMP_MAX(rise, (16.0f - frame) * 0.5f);
}

bool EnWf_RearingClawsFresh(const EnWf* this, u32 frame) {
    // Reject a culled pose only if either the drawn or scheduled claws are raised.
    return (!this->rearingClawsRaised && EnWf_RearingClawBlend(this) == 0.0f) ||
           frame - this->affixClawFrame == 1;
}

static f32 EnWf_MoonstruckBlend(const EnWf* this) {
    const f32 frame = this->skelAnime.curFrame;
    // Slash tests the old frame. Draw must keep the pose through the active frame after that test.
    if (frame >= this->skelAnime.endFrame && this->slashStatus == 0) return 0.0f;
    return CLAMP((frame - 2.0f) * 0.25f, 0.0f, 1.0f);
}

static void EnWf_PoseMoonstruckClaw(EnWf* this, PlayState* play, s32 limbIndex, f32 blend, Vec3f* pos) {
    const s32 index = limbIndex == WOLFOS_LIMB_FRONT_LEFT_CLAW;
    const ColliderJntSphElementDim* dim = &this->colliderSpheresElements[index].dim;
    const f32 radius = dim->modelSphere.radius * dim->scale;
    Vec3f center;
    Matrix_MultVec3f(pos, &center);
    const f32 height = center.y - this->actor.world.pos.y;
    const f32 target = this->moonstruckLow ? CLAMP(height, 17.0f, 27.0f) : CLAMP(height, 43.0f, 52.0f);
    const f32 lift = blend * (target - height) / SQ(this->actor.scale.x);
    MtxF parent;
    Matrix_Get(&parent);
    Vec3f posed = { pos->x + parent.yx * lift, pos->y + parent.yy * lift, pos->z + parent.yz * lift };

    // These spheres have zero model-space centers. Predict the exact native post-limb transform and rounding.
    Matrix_MultVec3f(&posed, &center);
    center.x = (s16)center.x;
    center.y = (s16)center.y;
    center.z = (s16)center.z;
    Vec3f above = { center.x, center.y + radius, center.z };
    CollisionPoly* floor;
    s32 bgId;
    const f32 floorY = BgCheck_EntityRaycastFloor3(&play->colCtx, &floor, &bgId, &above);
    if (!floor || (center.y - floorY) * COLPOLY_GET_NORMAL(floor->normal.y) <= radius ||
        BgCheck_SphVsFirstPoly(&play->colCtx, &center, radius)) return;

    *pos = posed;
    this->moonstruckSafeClaws |= 1u << index;
}

static void EnWf_PositionClaw(EnWf* this, TesseractCreatureAffix affix, f32 blend, Vec3f* pos) {
    Actor* actor = &this->actor;
    Vec3f claw;
    Matrix_MultVec3f(pos, &claw);
    f32 x = claw.x - actor->world.pos.x;
    f32 z = claw.z - actor->world.pos.z;
    f32 sinYaw = Math_SinS(actor->shape.rot.y);
    f32 cosYaw = Math_CosS(actor->shape.rot.y);
    f32 forward = x * sinYaw + z * cosYaw;
    f32 side = x * cosYaw - z * sinYaw;
    f32 forwardOffset = 0.0f;
    f32 sideOffset = 0.0f;
    f32 heightOffset = 0.0f;

    if (affix == TESS_CREATURE_REARING) {
        heightOffset = 18.0f;
    } else if (affix == TESS_CREATURE_LONGARMED) {
        forwardOffset = CLAMP(59.0f - forward, 0.0f, 18.0f);
    } else if (affix == TESS_CREATURE_BROADSIDE) {
        sideOffset = CLAMP(side * 0.65f, -20.0f, 20.0f);
    } else if (affix == TESS_CREATURE_HIGHGUARD) {
        forwardOffset = CLAMP(forward, 17.0f, 31.0f) - forward;
        f32 height = claw.y - actor->world.pos.y;
        heightOffset = CLAMP(height, 41.0f, 50.0f) - height;
    } else {
        const bool reply = affix == TESS_CREATURE_SECOND_THRUST && this->thrustPhase == WOLFOS_THRUST_REPLY;
        forwardOffset = (reply ? 54.0f : 72.0f) - forward;
        sideOffset = -side * 0.85f;
        f32 height = claw.y - actor->world.pos.y;
        heightOffset = CLAMP(height, 26.0f, 40.0f) - height;
    }

    // The parent matrix has uniform actor scale. Transpose its rotated axes to move the visible claw and its sphere.
    MtxF parent;
    Matrix_Get(&parent);
    const f32 inverse = blend / SQ(actor->scale.x);
    const f32 dx = (forwardOffset * sinYaw + sideOffset * cosYaw) * inverse;
    const f32 dy = heightOffset * inverse;
    const f32 dz = (forwardOffset * cosYaw - sideOffset * sinYaw) * inverse;
    pos->x += parent.xx * dx + parent.yx * dy + parent.zx * dz;
    pos->y += parent.xy * dx + parent.yy * dy + parent.zy * dz;
    pos->z += parent.xz * dx + parent.yz * dy + parent.zz * dz;
}

s32 EnWf_OverrideLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, void* thisx) {
    EnWf* this = (EnWf*)thisx;

    if ((limbIndex == WOLFOS_LIMB_HEAD) || (limbIndex == WOLFOS_LIMB_EYES)) {
        rot->y -= this->unk_4D4.y;
    }
    if ((this->action == WOLFOS_ACTION_SLASH || this->action == WOLFOS_ACTION_SHAPE_GUARD) &&
        (limbIndex == WOLFOS_LIMB_FRONT_RIGHT_CLAW || limbIndex == WOLFOS_LIMB_FRONT_LEFT_CLAW)) {
        TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
        f32 frame = this->skelAnime.curFrame;
        if (affix == TESS_CREATURE_REARING) {
            const f32 blend = EnWf_RearingClawBlend(this);
            if (blend > 0.0f) EnWf_PositionClaw(this, affix, blend, pos);
        } else if (affix == TESS_CREATURE_MOONSTRUCK) {
            const f32 blend = EnWf_MoonstruckBlend(this);
            if (blend > 0.0f) EnWf_PoseMoonstruckClaw(this, play, limbIndex, blend, pos);
        } else if (affix == TESS_CREATURE_HIGHGUARD && this->action == WOLFOS_ACTION_SHAPE_GUARD) {
            f32 blend = CLAMP((13.0f - this->affixTicks) * 0.5f, 0.0f, 1.0f);
            EnWf_PositionClaw(this, affix, blend, pos);
        } else if (EnWf_UsesReachAttack(affix) &&
                   (!EnWf_UsesThrust(affix) || limbIndex == WOLFOS_LIMB_FRONT_RIGHT_CLAW)) {
            f32 offset = CLAMP(frame - 7.0f, 0.0f, 2.0f);
            offset = CLAMP_MAX(offset, 14.0f - frame);
            if (!EnWf_UsesThrust(affix) && frame >= 15.0f) {
                offset = CLAMP(frame - 15.0f, 0.0f, 2.0f);
                offset = CLAMP_MAX(offset, 21.0f - frame);
            }
            if (offset > 0.0f) EnWf_PositionClaw(this, affix, offset * 0.5f, pos);
        }
    }

    return false;
}

static s32 EnWf_CloakedLimb(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, void* thisx) {
    // Leave the eyes visible even if the effect pool is full. Preserve every native post-limb collider transform.
    EnWf_OverrideLimbDraw(play, limbIndex, dList, pos, rot, thisx);
    if (limbIndex != WOLFOS_LIMB_EYES) *dList = NULL;
    return false;
}

void EnWf_PostLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3s* rot, void* thisx) {
    static Vec3f colliderVec = { 1200.0f, 0.0f, 0.0f };
    static Vec3f bodyPartVec = { 0.0f, 0.0f, 0.0f };
    EnWf* this = (EnWf*)thisx;
    s32 bodyPartIndex = -1;

    Collider_UpdateSpheres(limbIndex, &this->colliderSpheres);
    if ((this->action == WOLFOS_ACTION_SLASH || this->action == WOLFOS_ACTION_SHAPE_GUARD ||
         this->rearingClawsRaised) &&
        (limbIndex == WOLFOS_LIMB_FRONT_RIGHT_CLAW || limbIndex == WOLFOS_LIMB_FRONT_LEFT_CLAW)) {
        TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
        if (affix == TESS_CREATURE_REARING) {
            this->rearingClawsRaised = EnWf_RearingClawBlend(this) > 0.0f;
            this->affixClawFrame = play->gameplayFrames;
        } else if (EnWf_UsesReachAttack(affix) || affix == TESS_CREATURE_HIGHGUARD) {
            ColliderJntSphElement* claw = &this->colliderSpheresElements[limbIndex == WOLFOS_LIMB_FRONT_LEFT_CLAW];
            const f32 size = Tesseract_CreaturePoseScale(&this->actor);
            if (affix == TESS_CREATURE_BROADSIDE || affix == TESS_CREATURE_HIGHGUARD) {
                claw->dim.worldSphere.radius = 19.0f * size;
            }
            if (EnWf_UsesThrust(affix)) claw->dim.worldSphere.radius = 9.0f * size;
            this->affixClawFrame = play->gameplayFrames;
        }
    }

    if (limbIndex == WOLFOS_LIMB_TAIL) {
        Vec3f colliderPos;

        bodyPartIndex = -1;
        Matrix_MultVec3f(&colliderVec, &colliderPos);
        this->colliderCylinderTail.dim.pos.x = colliderPos.x;
        this->colliderCylinderTail.dim.pos.y = colliderPos.y;
        this->colliderCylinderTail.dim.pos.z = colliderPos.z;
    }

    if ((this->fireTimer != 0) || ((this->actor.colorFilterTimer != 0) && (this->actor.colorFilterParams & 0x4000))) {
        switch (limbIndex) {
            case WOLFOS_LIMB_EYES:
                bodyPartIndex = 0;
                break;
            case WOLFOS_LIMB_FRONT_RIGHT_LOWER_LEG:
                bodyPartIndex = 1;
                break;
            case WOLFOS_LIMB_FRONT_LEFT_LOWER_LEG:
                bodyPartIndex = 2;
                break;
            case WOLFOS_LIMB_THORAX:
                bodyPartIndex = 3;
                break;
            case WOLFOS_LIMB_ABDOMEN:
                bodyPartIndex = 4;
                break;
            case WOLFOS_LIMB_TAIL:
                bodyPartIndex = 5;
                break;
            case WOLFOS_LIMB_BACK_RIGHT_SHIN:
                bodyPartIndex = 6;
                break;
            case 37:
                //! @bug There is no limb with index this large, so bodyPartsPos[7] is uninitialised. Thus a flame will
                //! be drawn at 0,0,0 when the Wolfos is on fire.
                bodyPartIndex = 7;
                break;
            case WOLFOS_LIMB_BACK_RIGHT_PASTERN:
                bodyPartIndex = 8;
                break;
            case WOLFOS_LIMB_BACK_LEFT_PAW:
                bodyPartIndex = 9;
                break;
        }

        if (bodyPartIndex >= 0) {
            Vec3f bodyPartPos;

            Matrix_MultVec3f(&bodyPartVec, &bodyPartPos);
            this->bodyPartsPos[bodyPartIndex].x = bodyPartPos.x;
            this->bodyPartsPos[bodyPartIndex].y = bodyPartPos.y;
            this->bodyPartsPos[bodyPartIndex].z = bodyPartPos.z;
        }
    }
}

static void* sWolfosNormalEyeTextures[] = { gWolfosNormalEyeOpenTex, gWolfosNormalEyeHalfTex, gWolfosNormalEyeNarrowTex,
                                            gWolfosNormalEyeHalfTex };
static void* sWolfosWhiteEyeTextures[] = { gWolfosWhiteEyeOpenTex, gWolfosWhiteEyeHalfTex, gWolfosWhiteEyeNarrowTex,
                                           gWolfosWhiteEyeHalfTex };

// One draw-local echo of the eight-point charge rings. It leaves no dust or collision after a cancel.
static void EnWf_DrawTwinRing(EnWf* this, PlayState* play, u8 pulse) {
    static Vtx ring[] = {
        {{{ 26,0,  0}, 0, {0,0}, {255,255,255,255}}}, {{{ 23,0,  0}, 0, {0,0}, {255,255,255,255}}},
        {{{ 18,0, 18}, 0, {0,0}, {255,255,255,255}}}, {{{ 16,0, 16}, 0, {0,0}, {255,255,255,255}}},
        {{{  0,0, 26}, 0, {0,0}, {255,255,255,255}}}, {{{  0,0, 23}, 0, {0,0}, {255,255,255,255}}},
        {{{-18,0, 18}, 0, {0,0}, {255,255,255,255}}}, {{{-16,0, 16}, 0, {0,0}, {255,255,255,255}}},
        {{{-26,0,  0}, 0, {0,0}, {255,255,255,255}}}, {{{-23,0,  0}, 0, {0,0}, {255,255,255,255}}},
        {{{-18,0,-18}, 0, {0,0}, {255,255,255,255}}}, {{{-16,0,-16}, 0, {0,0}, {255,255,255,255}}},
        {{{  0,0,-26}, 0, {0,0}, {255,255,255,255}}}, {{{  0,0,-23}, 0, {0,0}, {255,255,255,255}}},
        {{{ 18,0,-18}, 0, {0,0}, {255,255,255,255}}}, {{{ 16,0,-16}, 0, {0,0}, {255,255,255,255}}},
    };
    const Vec3f* p = &this->afterimagePosition;
    const f32 scale = (16.0f + (this->affixActiveTicks + 34 - this->affixTicks) * 1.5f) / 66.0f;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Xlu(play->state.gfxCtx);
    gSPClearGeometryMode(POLY_XLU_DISP++, G_LIGHTING | G_FOG | G_CULL_BACK);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_PRIMITIVE, G_CC_PASS2);
    FrameInterpolation_RecordOpenChild(&this->afterimagePosition, (s32)this->afterimageFrame);
    Matrix_Push();
    Matrix_Translate(p->x, p->y + 3.0f, p->z, MTXMODE_NEW);
    Matrix_Scale(scale, 1.0f, scale, MTXMODE_APPLY);
    gSPMatrix(POLY_XLU_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex(POLY_XLU_DISP++, (uintptr_t)ring, 16, 0);
    gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 190, 110, 255, pulse);
    for (s32 i = 0; i < 16; i += 2) {
        const s32 j = (i + 2) % 16;
        gSP2Triangles(POLY_XLU_DISP++, i, i + 1, j, 0, j, i + 1, j + 1, 0);
    }
    Matrix_Pop();
    FrameInterpolation_RecordCloseChild();
    Gfx_SetupDL_25Xlu(play->state.gfxCtx);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void EnWf_DrawAfterimage(EnWf* this, PlayState* play) {
    const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    const bool hollowStep = affix == TESS_CREATURE_HOLLOW_STEP;
    const u32 age = play->gameplayFrames - this->afterimageFrame;
    const bool twin = affix == TESS_CREATURE_SHADOW_TWIN;
    if (twin) {
        if (this->affixMode != WOLFOS_AFFIX_BRACE || !EnWf_AfterimageRoom(play, &this->actor) ||
            !Tesseract_CreatureCastWindingUp(&this->actor) ||
            !Tesseract_ShadowTwinVisible(play, &this->actor, &this->afterimagePosition)) return;
    } else if (!this->afterimageActive || age >= EnWf_DecoyLifetime(affix) ||
               !EnWf_AfterimageRoom(play, &this->actor) || (hollowStep && !EnWf_HollowStepVisible(this, play))) {
        return;
    }

    // The grayscale command tints the textured model independently of its native limb materials.
    // Dim the tint toward the end of the afterimage's lifetime.
    // Mirror the four-update dust beats of the true caster without emitting particles or sound.
    const u8 brightness = twin ? (u8)(255 - ((-this->affixTicks) & 3) * 24) :
                          hollowStep ? 220 : (u8)(255 - age * 12);
    if (twin) EnWf_DrawTwinRing(this, play, brightness);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(sWolfosNormalEyeTextures[this->afterimageEyeIndex]));
    gDPSetGrayscaleColor(POLY_OPA_DISP++, twin ? brightness * 3 / 4 : hollowStep ? 172 : brightness / 2,
                         twin ? brightness / 3 : hollowStep ? 122 : brightness * 4 / 5, brightness, 255);
    gSPGrayscale(POLY_OPA_DISP++, true);

    FrameInterpolation_RecordOpenChild(&this->afterimageFrame, (s32)this->afterimageFrame);
    Matrix_Push();
    Matrix_SetTranslateRotateYXZ(this->afterimagePosition.x, this->afterimagePosition.y, this->afterimagePosition.z,
                                 &this->afterimageRotation);
    Matrix_Scale(this->afterimageScale.x, this->afterimageScale.y, this->afterimageScale.z, MTXMODE_APPLY);
    SkelAnime_DrawFlexOpa(play, this->skelAnime.skeleton, this->afterimageJoints, this->skelAnime.dListCount,
                         NULL, NULL, NULL);
    Matrix_Pop();
    FrameInterpolation_RecordCloseChild();

    gSPGrayscale(POLY_OPA_DISP++, false);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void EnWf_DrawFog(EnWf* this, PlayState* play) {
    // Two soft-edged wisps at a world-space anchor. No lingering particles after a close approach.
    static Vtx mist[] = {
        {{{  0,   0, 0}, 0, {0,0}, {180,218,217,204}}}, {{{-65,   0, 0}, 0, {0,0}, {85,149,147,0}}},
        {{{-40,  22, 0}, 0, {0,0}, {156,200,195,0}}},   {{{  0,  31, 0}, 0, {0,0}, {197,226,224,0}}},
        {{{ 42,  23, 0}, 0, {0,0}, {145,197,190,0}}},   {{{ 65,   0, 0}, 0, {0,0}, {85,149,147,0}}},
        {{{ 38, -22, 0}, 0, {0,0}, {95,161,149,0}}},    {{{  0, -27, 0}, 0, {0,0}, {63,115,119,0}}},
        {{{-45, -20, 0}, 0, {0,0}, {95,161,149,0}}},
    };
    const Vec3f* p = &this->fogCenter;
    const f32 drift = 12.0f * Math_SinS((s16)(this->fogTicks * 0x600));
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Xlu(play->state.gfxCtx);
    gSPClearGeometryMode(POLY_XLU_DISP++, G_LIGHTING | G_FOG | G_CULL_BACK);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_SHADE, G_CC_PASS2);
    FrameInterpolation_RecordOpenChild(&this->fogCenter, 0);
    Matrix_Push();
    for (s32 i = 0; i < 2; ++i) {
        Matrix_Translate(p->x, p->y + (i ? 40.0f : 21.0f), p->z, MTXMODE_NEW);
        Matrix_Mult(&play->billboardMtxF, MTXMODE_APPLY);
        Matrix_Translate(i ? drift : -drift, 0.0f, i ? 32.0f : 22.0f, MTXMODE_APPLY);
        gSPMatrix(POLY_XLU_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPVertex(POLY_XLU_DISP++, (uintptr_t)mist, 9, 0);
        gSP2Triangles(POLY_XLU_DISP++, 0,1,2,0, 0,2,3,0);
        gSP2Triangles(POLY_XLU_DISP++, 0,3,4,0, 0,4,5,0);
        gSP2Triangles(POLY_XLU_DISP++, 0,5,6,0, 0,6,7,0);
        gSP2Triangles(POLY_XLU_DISP++, 0,7,8,0, 0,8,1,0);
    }
    Matrix_Pop();
    FrameInterpolation_RecordCloseChild();
    Gfx_SetupDL_25Xlu(play->state.gfxCtx);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void EnWf_DrawMote(EnWf* this, PlayState* play) {
    Vec3f point;
    bool armed;
    if (!Tesseract_MotespunMarker(play, &this->actor, &point, &armed)) return;

    // Submit the moving star itself, independent of particle pool pressure.
    static Vtx star[] = {
        {{{ -8, 0, 0}, 0, {0,0}, {255,255,255,255}}}, {{{ 0, 8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{  8, 0, 0}, 0, {0,0}, {255,255,255,255}}}, {{{ 0,-8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{ -3, 3, 0}, 0, {0,0}, {255,255,255,255}}}, {{{ 3, 3, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{  3,-3, 0}, 0, {0,0}, {255,255,255,255}}}, {{{-3,-3, 0}, 0, {0,0}, {255,255,255,255}}},
    };
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    gSPClearGeometryMode(POLY_OPA_DISP++, G_LIGHTING | G_FOG | G_CULL_BACK);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_PASS, G_RM_AA_ZB_OPA_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PASS2);
    FrameInterpolation_RecordOpenChild(&this->affixMode, armed);
    Matrix_Push();
    Matrix_Translate(point.x, point.y, point.z, MTXMODE_NEW);
    Matrix_Mult(&play->billboardMtxF, MTXMODE_APPLY);
    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex(POLY_OPA_DISP++, (uintptr_t)star, 8, 0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, armed ? 255 : 42, armed ? 95 : 232, armed ? 12 : 255, 255);
    gSP2Triangles(POLY_OPA_DISP++, 0,4,7,0, 1,5,4,0);
    gSP2Triangles(POLY_OPA_DISP++, 2,6,5,0, 3,7,6,0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, armed ? 132 : 255, 255);
    gSP2Triangles(POLY_OPA_DISP++, 4,5,6,0, 4,6,7,0);
    Matrix_Pop();
    FrameInterpolation_RecordCloseChild();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void EnWf_DrawRune(EnWf* this, PlayState* play) {
    // Keep the rune below the pack label, beside the lock arrows. Switch flanks near the right edge.
    static Vtx rune[] = {
        {{{-12,  8, 0}, 0, {0,0}, {255,255,255,255}}}, {{{12, 8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{  0,-13, 0}, 0, {0,0}, {255,255,255,255}}}, {{{-6, 4, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{  6,  4, 0}, 0, {0,0}, {255,255,255,255}}}, {{{ 0,-6, 0}, 0, {0,0}, {255,255,255,255}}},
    };
    const Vec3f* p = &this->actor.world.pos;
    const bool fire = this->fireRune;
    const bool left = this->actor.projectedPos.x > 0.5f * this->actor.projectedW;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    gSPClearGeometryMode(POLY_OPA_DISP++, G_LIGHTING | G_FOG | G_CULL_BACK);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_PASS, G_RM_AA_ZB_OPA_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PASS2);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, fire ? 255 : 75, fire ? 119 : 239, fire ? 25 : 255, 255);
    FrameInterpolation_RecordOpenChild(&this->fireRune, (s32)fire | (left ? 2 : 0));
    Matrix_Push();
    Matrix_Translate(p->x, p->y + 64.0f, p->z, MTXMODE_NEW);
    Matrix_Mult(&play->billboardMtxF, MTXMODE_APPLY);
    Matrix_Translate(left ? -40.0f : 40.0f, -32.0f, 0.0f, MTXMODE_APPLY);
    Matrix_Scale(0.6f, 0.6f, 1.0f, MTXMODE_APPLY);
    if (fire) Matrix_RotateZ((f32)M_PI, MTXMODE_APPLY);
    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex(POLY_OPA_DISP++, (uintptr_t)rune, 6, 0);
    gSP2Triangles(POLY_OPA_DISP++, 0,1,4,0, 0,4,3,0);
    gSP2Triangles(POLY_OPA_DISP++, 1,2,5,0, 1,5,4,0);
    gSP2Triangles(POLY_OPA_DISP++, 2,0,3,0, 2,3,5,0);
    Matrix_Pop();
    FrameInterpolation_RecordCloseChild();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void EnWf_DrawSnareline(EnWf* this, PlayState* play) {
    Vec3f center;
    f32 span;
    f32 knot;
    if (!Tesseract_SnarelineMarker(play, &this->actor, &center, &span, &knot)) return;

    // Crossed ribbons keep the full damage strip visible from above and from ground level.
    static Vtx rope[] = {
        {{{-36, -2, 0}, 0, {0,0}, {255,255,255,255}}}, {{{36, -2, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{ 36,  2, 0}, 0, {0,0}, {255,255,255,255}}}, {{{-36, 2, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{-36, 0, -2}, 0, {0,0}, {255,255,255,255}}}, {{{36, 0, -2}, 0, {0,0}, {255,255,255,255}}},
        {{{ 36, 0,  2}, 0, {0,0}, {255,255,255,255}}}, {{{-36, 0, 2}, 0, {0,0}, {255,255,255,255}}},
        {{{-36, -8, 0}, 0, {0,0}, {255,255,255,255}}}, {{{-32, -8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{-32,  8, 0}, 0, {0,0}, {255,255,255,255}}}, {{{-36,  8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{ 32, -8, 0}, 0, {0,0}, {255,255,255,255}}}, {{{ 36, -8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{ 36,  8, 0}, 0, {0,0}, {255,255,255,255}}}, {{{ 32,  8, 0}, 0, {0,0}, {255,255,255,255}}},
    };
    static Vtx weight[] = {
        {{{-6, 0, 0}, 0, {0,0}, {255,255,255,255}}}, {{{0, 8, 0}, 0, {0,0}, {255,255,255,255}}},
        {{{ 6, 0, 0}, 0, {0,0}, {255,255,255,255}}}, {{{0,-8, 0}, 0, {0,0}, {255,255,255,255}}},
    };
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    gSPClearGeometryMode(POLY_OPA_DISP++, G_LIGHTING | G_FOG | G_CULL_BACK);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_PASS, G_RM_AA_ZB_OPA_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PASS2);
    FrameInterpolation_RecordOpenChild(&this->affixYaw, this->affixYaw);
    Matrix_Push();
    Matrix_Translate(center.x, center.y, center.z, MTXMODE_NEW);
    Matrix_RotateY(this->affixYaw * ((f32)M_PI / 32768.0f), MTXMODE_APPLY);
    Matrix_Scale(span, 1.0f, 1.0f, MTXMODE_APPLY);
    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex(POLY_OPA_DISP++, (uintptr_t)rope, 16, 0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, knot < 28.0f ? 58 : 167, 24, 255);
    gSP2Triangles(POLY_OPA_DISP++, 0,1,2,0, 0,2,3,0);
    gSP2Triangles(POLY_OPA_DISP++, 4,5,6,0, 4,6,7,0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 164, 255);
    gSP2Triangles(POLY_OPA_DISP++, 8,9,10,0, 8,10,11,0);
    gSP2Triangles(POLY_OPA_DISP++, 12,13,14,0, 12,14,15,0);
    Matrix_Pop();
    for (s32 side = -1; side <= 1; side += 2) {
        f32 distance = side * knot * span;
        Matrix_Push();
        Matrix_Translate(center.x + Math_CosS(this->affixYaw) * distance, center.y,
                         center.z - Math_SinS(this->affixYaw) * distance, MTXMODE_NEW);
        Matrix_Mult(&play->billboardMtxF, MTXMODE_APPLY);
        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPVertex(POLY_OPA_DISP++, (uintptr_t)weight, 4, 0);
        gSP2Triangles(POLY_OPA_DISP++, 0,1,2,0, 0,2,3,0);
        Matrix_Pop();
    }
    FrameInterpolation_RecordCloseChild();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    CLOSE_DISPS(play->state.gfxCtx);
}

void EnWf_Draw(Actor* thisx, PlayState* play) {
    EnWf* this = (EnWf*)thisx;

    EnWf_DrawAfterimage(this, play);
    OPEN_DISPS(play->state.gfxCtx);

    // This conditional will always evaluate to true, since unk_300 is false whenever action is
    // WOLFOS_ACTION_WAIT_TO_APPEAR.
    if ((this->action != WOLFOS_ACTION_WAIT_TO_APPEAR) || !this->unk_300) {
        Gfx_SetupDL_25Opa(play->state.gfxCtx);

        if (this->actor.params == WOLFOS_NORMAL) {
            gSPSegment(POLY_OPA_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(sWolfosNormalEyeTextures[this->eyeIndex]));
        } else {
            gSPSegment(POLY_OPA_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(sWolfosWhiteEyeTextures[this->eyeIndex]));
        }

        const bool moonSlash = this->action == WOLFOS_ACTION_SLASH &&
                               Tesseract_CreatureAffix(thisx) == TESS_CREATURE_MOONSTRUCK;
        if (moonSlash) {
            this->moonstruckSafeClaws = 0;
            this->affixClawFrame = play->gameplayFrames - 1u;
        }
        const bool coldShoulder = this->coldShoulderTurning && this->action == WOLFOS_ACTION_DAMAGED &&
                                  play->gameplayFrames - this->coldShoulderFrame < 4u &&
                                  thisx->colorFilterTimer > 4 && (thisx->colorFilterParams & 0x4000) &&
                                  Tesseract_CreatureAffix(thisx) == TESS_CREATURE_COLD_SHOULDER;
        if (coldShoulder) {
            // Both the rendered skeleton and its post-limb colliders use the same flank pose.
            Vec3s flank = thisx->shape.rot;
            flank.y = this->coldShoulderYaw;
            Matrix_Push();
            Matrix_SetTranslateRotateYXZ(thisx->world.pos.x, thisx->world.pos.y + thisx->shape.yOffset * thisx->scale.y,
                                         thisx->world.pos.z, &flank);
            Matrix_Scale(thisx->scale.x, thisx->scale.y, thisx->scale.z, MTXMODE_APPLY);
        }
        const TesseractCreatureAffix affix = Tesseract_CreatureAffix(thisx);
        const bool cloaker = (affix == TESS_CREATURE_FADING_FOOTPRINTS || affix == TESS_CREATURE_LANTERN_FLARE ||
                              affix == TESS_CREATURE_LAST_LANTERN) &&
                             EnWf_AfterimageRoom(play, thisx);
        const bool flare = cloaker && this->lanternBroken && this->revealTicks;
        const bool cloak = cloaker && this->fadeTicks && !this->lanternBroken && EnWf_CloakAction(this);
        const bool hidden = cloak && this->fadeTicks == WOLFOS_FADE_TICKS;
        const u8 veil = cloak ? (u8)(this->fadeTicks * 30) : EnWf_VeiledTint(this, play);
        const bool fog = affix == TESS_CREATURE_FOGCALLER && EnWf_InFog(this, play);
        if (fog) {
            EnWf_DrawFog(this, play);
            gDPSetGrayscaleColor(POLY_OPA_DISP++, 122, 173, 164, 224);
            gSPGrayscale(POLY_OPA_DISP++, true);
        } else if (flare) {
            gDPSetGrayscaleColor(POLY_OPA_DISP++, 255, 223, 92, this->revealTicks * 30);
            gSPGrayscale(POLY_OPA_DISP++, true);
        } else if (veil && !hidden) {
            // Blend the stock material toward a shadow tint and leave its real alpha and limb transforms intact.
            gDPSetGrayscaleColor(POLY_OPA_DISP++, 52, 103, 92, veil);
            gSPGrayscale(POLY_OPA_DISP++, true);
        }
        const bool kick = affix == TESS_CREATURE_RAISED_HEEL && this->action == WOLFOS_ACTION_RAISED_HEEL &&
                          this->heelStrike;
        if (kick) {
            this->colliderSpheresElements[0].dim.limb = WOLFOS_LIMB_BACK_RIGHT_PAW;
            this->colliderSpheresElements[1].dim.limb = WOLFOS_LIMB_BACK_LEFT_PAW;
        }
        SkelAnime_DrawSkeletonOpa(play, &this->skelAnime, hidden ? EnWf_CloakedLimb : EnWf_OverrideLimbDraw,
                                 EnWf_PostLimbDraw, &this->actor);
        if (kick) {
            this->colliderSpheresElements[0].dim.limb = WOLFOS_LIMB_FRONT_RIGHT_CLAW;
            this->colliderSpheresElements[1].dim.limb = WOLFOS_LIMB_FRONT_LEFT_CLAW;
            this->affixClawFrame = play->gameplayFrames;
            EnWf_ReachContact(this, play, affix);
        }
        if (hidden) this->concealedDrawFrame = play->gameplayFrames;
        if (fog || flare || (veil && !hidden)) gSPGrayscale(POLY_OPA_DISP++, false);
        if (coldShoulder) Matrix_Pop();
        if (!hidden && this->action != WOLFOS_ACTION_WAIT_TO_APPEAR) {
            Tesseract_DrawNamedCreatureGlow(play, thisx, fog ? 160 : 255 - veil);
        }
        if (Tesseract_CreatureAffix(thisx) == TESS_CREATURE_RUNECLAD &&
            this->action != WOLFOS_ACTION_WAIT_TO_APPEAR && EnWf_AfterimageRoom(play, thisx)) {
            EnWf_DrawRune(this, play);
        }
        if (affix == TESS_CREATURE_MOTESPUN) EnWf_DrawMote(this, play);
        if (affix == TESS_CREATURE_SNARELINE) EnWf_DrawSnareline(this, play);
        if (moonSlash && this->moonstruckATFrame == play->gameplayFrames && this->moonstruckSafeClaws == 3) {
            // Both posed spheres now belong to this native AT. Contact itself is optional.
            this->affixClawFrame = play->gameplayFrames;
            if (!this->moonstruckRegistered) {
                this->moonstruckRegistered = true;
                this->moonstruckNextLow = !this->moonstruckLow;
            }
        }

        if (this->fireTimer != 0) {
            this->actor.colorFilterTimer++;
            this->fireTimer--;

            if ((this->fireTimer % 4) == 0) {
                s32 fireIndex = this->fireTimer >> 2;

                EffectSsEnFire_SpawnVec3s(play, &this->actor, &this->bodyPartsPos[fireIndex], 75, 0, 0, fireIndex);
            }
        }
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

s32 EnWf_DodgeRanged(PlayState* play, EnWf* this) {
    const TesseractCreatureAffix affix = Tesseract_CreatureAffix(&this->actor);
    if (affix == TESS_CREATURE_LOWGUARD || affix == TESS_CREATURE_LOW_ARCH) return false;
    Actor* actor = Actor_GetProjectileActor(play, &this->actor, 600.0f);

    if (actor != NULL) {
        s16 angleToFacing;
        s16 pad;
        f32 dist;

        angleToFacing = Actor_WorldYawTowardActor(&this->actor, actor) - this->actor.shape.rot.y;
        this->actor.world.rot.y = (u16)this->actor.shape.rot.y & 0xFFFF;
        dist = Actor_WorldDistXYZToPoint(&this->actor, &actor->world.pos);

        if ((ABS(angleToFacing) < 0x2EE0) && (sqrt(dist) < 400.0)) {
            EnWf_SetupBlocking(this);
        } else {
            this->actor.world.rot.y = this->actor.shape.rot.y + 0x3FFF;
            if ((ABS(angleToFacing) < 0x2000) || (ABS(angleToFacing) > 0x5FFF)) {
                EnWf_SetupSidestep(this, play);
                this->actor.speedXZ *= 2.0f;
            } else if (ABS(angleToFacing) < 0x5FFF) {
                EnWf_SetupBackflipAway(this);
            }
        }
        return true;
    }

    return false;
}
