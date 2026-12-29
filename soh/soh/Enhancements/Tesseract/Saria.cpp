#include "Saria.h"
#include "Appearance.h"
#include "Darunia.h"
#include "DungeonEvents.h"
#include "Campaign.h"
#include "Companions.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "Progression.h"
#include "Story.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>
#include "fast/resource/type/DisplayList.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "objects/object_gi_bow/object_gi_bow.h"
#include "objects/object_link_boy/object_link_boy.h"
#include "objects/object_sa/object_sa.h"
#include "src/overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
#include "src/overlays/actors/ovl_En_Wf/z_en_wf.h"
void EnTest_Jumpslash(EnTest* stalfos, PlayState* play);
void EnTest_Recoil(EnTest* stalfos, PlayState* play);
void EnTest_SlashDownEnd(EnTest* stalfos, PlayState* play);
void EnTest_Stunned(EnTest* stalfos, PlayState* play);
Gfx* func_80034B28(GraphicsContext* gfxCtx);
extern PlayState* gPlayState;
}

namespace {

using TesseractGear::ArtifactEffect;
using TesseractGear::EquippedArtifact;

constexpr float BowRange = 450.0f;
constexpr int ArrowCooldown = 28;
constexpr int BowReleaseTicks = 12;
constexpr s16 LongPinTicks = 28;
constexpr s16 BracedVolleyStaggerTicks = 4;
constexpr int BracedVolleyFootingTicks = 6;
constexpr s16 SlowTicks = 40;
constexpr float SlowedAdvanceSpeed = 3.0f;

enum class Pose { Wait, Run };
enum class Control { Pin, Slow };

struct BowOpening {
    Actor* target;
    Vec3f origin;
    u32 frame;
};

struct Saria {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[17];
    Vec3s morph[17];
    Actor* target;
    Pose pose;
    const char* label;
    const char* commandLabel;
    int windup;
    int drawTicks;
    int releaseTicks;
    s16 releaseYaw;
    int cooldown;
    int commandTicks;
    bool interrupt;
    bool leaderTarget;
    u8 action;
    int signatureCooldown;
    TesseractPartyBody body;
    BowOpening canopyPin, canopyPath;
    Vec3f footingPosition;
    u32 footingFrame, footingCopy, bracedAimCopy;
    int stillTicks;
    u32 facingFrame;
    s16 drawYaw;
    float pivotStep;
    bool facingSampled;
};

Saria* companion = nullptr;
s16 actorId = -1;
struct Shot {
    Actor* arrow;
    Actor* target;
    unsigned volley;
    u8 action;
    bool burst;
    bool credited;
    Vec3f origin;
    bool cover, canopyPin, artifactImpact;
    u32 overwatcherCopy;
    Actor* owner;
    u32 bracedVolleyCopy;
    u32 paleNotchCopy;
    u32 movingMarkCopy;
};
struct ArrowControl {
    Actor* enemy;
    Control effect;
    s16 ticks;
    const Collider* pinAttack = nullptr;
    const Collider* pinReceiver = nullptr;
    u32 pinFrame = 0;
    u8 pinHealth = 0;
    u32 bracedCopy = 0;
    u32 paleNotchCopy = 0;
    const Actor* paleNotchOwner = nullptr;
};
std::vector<Shot> shots;
std::vector<ArrowControl> arrowControls;
unsigned volley;
ColliderCylinderInit bodyInit = {
    { COLTYPE_HIT3, AT_NONE, AC_ON | AC_TYPE_ENEMY, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { 0xFFFFFFFF, 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 14, 39, 0, { 0, 0, 0 } },
};

} // namespace

namespace {

void SetPose(Saria& saria, Pose pose) {
    if (saria.pose == pose) {
        return;
    }
    saria.pose = pose;
    const char* anim = pose == Pose::Run ? gSariaRunAnim : gSariaWaitArmsToSideAnim;
    Animation_MorphToLoop(&saria.skeleton, (AnimationHeader*)anim, -3.0f);
}

void CancelShot(Saria& saria) {
    saria.target = nullptr;
    saria.windup = 0;
    saria.drawTicks = 0;
    saria.interrupt = false;
    saria.bracedAimCopy = 0;
}

Vec3f Muzzle(const Saria& saria, s16 yaw) {
    Vec3f pos = saria.actor.world.pos;
    pos.y += 29.0f;
    pos.x += 9.0f * Math_SinS(yaw);
    pos.z += 9.0f * Math_CosS(yaw);
    return pos;
}

Vec3f Muzzle(const Saria& saria) {
    return Muzzle(saria, saria.actor.shape.rot.y);
}

bool ClearLine(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bgId);
}

bool CanShoot(PlayState* play, const Saria& saria, const Actor* enemy, s16 yaw) {
    if (!Tesseract_SariaCanTarget(play, enemy)) {
        return false;
    }
    Vec3f start = Muzzle(saria, yaw);
    const float range = BowRange + (TesseractGear::EquippedCommonPrefix(TESS_RECRUIT_SARIA,
        TesseractGear::CommonPrefix::Farstrung) ? 100.0f : 0.0f);
    Vec3f aim = enemy->focus.pos;
    return Math_Vec3f_DistXYZ(&start, &aim) <= range && ClearLine(play, start, aim);
}

bool CanShoot(PlayState* play, const Saria& saria, const Actor* enemy) {
    return CanShoot(play, saria, enemy, saria.actor.shape.rot.y);
}

bool ThreatensWoundedAlly(PlayState* play, Actor* foe) {
    // A native arrow body hit stops this slash. Fire casts and escape windups have different hit rules.
    if (foe->id != ACTOR_EN_TEST || foe->freezeTimer || !Tesseract_FieldWindingUp(foe)) {
        return false;
    }
    auto inDanger = [&](u8 fighter, Actor* ally) {
        if (!ally || !ally->update || (ally->room >= 0 && ally->room != play->roomCtx.curRoom.num) ||
            std::fabs(ally->world.pos.y - foe->world.pos.y) > 65.0f ||
            Actor_WorldDistXZToActor(foe, ally) > 110.0f) {
            return false;
        }
        const s16 angle = Actor_WorldYawTowardActor(foe, ally) - foe->shape.rot.y;
        TesseractFighterSheet sheet{};
        return std::abs(static_cast<int>(angle)) < 0x3000 && Tesseract_GetFighterSheet(fighter, &sheet) &&
               sheet.currentHp > 0 && sheet.currentHp < sheet.hp && ClearLine(play, foe->focus.pos, ally->focus.pos);
    };
    if (inDanger(0, &GET_PLAYER(play)->actor)) return true;
    for (u8 fighter : gSaveContext.ship.tesseract.activeParty) {
        if (fighter != TESS_RECRUIT_SARIA && Tesseract_IsInParty(fighter) &&
            inDanger(fighter, Tesseract_ActiveCompanion(fighter))) {
            return true;
        }
    }
    return false;
}

bool IsGuarded(Actor* foe) {
    return foe->id == ACTOR_EN_TEST && reinterpret_cast<EnTest*>(foe)->unk_7DE != 0;
}

bool Exposed(Actor* foe) {
    if (foe->id == ACTOR_EN_TEST) {
        const auto action = reinterpret_cast<EnTest*>(foe)->actionFunc;
        return !IsGuarded(foe) &&
               (action == EnTest_Stunned || action == EnTest_Recoil || action == EnTest_SlashDownEnd);
    }
    if (foe->id == ACTOR_EN_WF) {
        const auto action = reinterpret_cast<EnWf*>(foe)->action;
        return action == WOLFOS_ACTION_STUNNED || action == WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH;
    }
    return false;
}

bool AdvancingFast(const Actor& foe, f32 speed) {
    const s16 angle = foe.world.rot.y - foe.yawTowardsPlayer;
    return speed > SlowedAdvanceSpeed && std::abs(static_cast<int>(angle)) < 0x2000;
}

bool Charging(Actor* foe) {
    return AdvancingFast(*foe, foe->speedXZ) &&
           ((foe->id == ACTOR_EN_TEST && reinterpret_cast<EnTest*>(foe)->actionFunc == EnTest_Jumpslash) ||
            (foe->id == ACTOR_EN_WF && reinterpret_cast<EnWf*>(foe)->action == WOLFOS_ACTION_RUN_AT_PLAYER));
}

bool PaleNotchTarget(PlayState* play, const Actor& foe) {
    return foe.id == ACTOR_EN_TEST && foe.colChkInfo.health && foe.room >= 0 &&
           foe.room == play->roomCtx.curRoom.num && (foe.bgCheckFlags & BGCHECKFLAG_GROUND) &&
           foe.floorPoly && std::fabs(foe.world.pos.y - foe.floorHeight) <= 1.0f;
}

bool CanopyPathBody(const Collider* receiver, u32 damageFlags) {
    const Actor* target = receiver->actor;
    if (target->id == ACTOR_EN_TEST) {
        const auto& stalfos = *reinterpret_cast<const EnTest*>(target);
        if (receiver != &stalfos.bodyCollider.base || (damageFlags & DMG_SLINGSHOT) ||
            (stalfos.unk_7C8 == 0xB && (damageFlags & (DMG_ARROW_ICE | DMG_ARROW_LIGHT | DMG_MAGIC_ICE)))) return false;
    } else if (!Tesseract_IsEventTarget(target) || receiver->shape != COLSHAPE_CYLINDER || receiver->atFlags != AT_NONE) {
        // The hostile dungeon event actors have one AC cylinder and no shield.
        return false;
    }
    return Tesseract_FieldCleaveBodyTakesDamage(receiver);
}

bool SariaTechniqueMatches(PlayState* play, Actor* foe, u8 action) {
    switch (action) {
        case TESS_ACTION_L40: return !foe->freezeTimer && Exposed(foe);
        case TESS_ACTION_L55: return !foe->freezeTimer && Charging(foe);
        // Body-arrow hits stop the Stalfos slash. Anubis casts are immune to normal arrow damage.
        case TESS_ACTION_L70: return !foe->freezeTimer && foe->id == ACTOR_EN_TEST && Tesseract_FieldWindingUp(foe);
        case TESS_ACTION_MASTERY: return ThreatensWoundedAlly(play, foe);
        default: return true;
    }
}

bool Reachable(PlayState* play, Actor& actor, u8 fighter, Actor* enemy) {
    if (fighter == TESS_RECRUIT_SARIA) {
        return companion && CanShoot(play, *companion, enemy);
    }
    return Tesseract_FieldCanTarget(play, enemy) && enemy->xzDistToPlayer < 350.0f &&
           std::fabs(actor.world.pos.y - enemy->world.pos.y) < 65.0f;
}

} // namespace

Actor* Tesseract_SelectPartyTarget(PlayState* play, Actor& actor, u8 fighter, u8& action, bool signatureReady) {
    Actor* lock = GET_PLAYER(play)->focusActor;
    if (Tesseract_TrialRunning()) {
        Actor* target = Tesseract_TrialTarget(play, fighter, action);
        return target && Reachable(play, actor, fighter, target) ? target : nullptr;
    }
    const auto& campaign = gSaveContext.ship.tesseract;
    const u32 attackDamageFlags = fighter == TESS_RECRUIT_SARIA ? DMG_ARROW_NORMAL : DMG_HAMMER_SWING;
    for (int row = 0; row < TESS_TACTIC_ROWS; ++row) {
        u8 tactic = campaign.tactics[fighter][row];
        u8 move = campaign.tacticActions[fighter][row];
        const bool burst = Tesseract_IsBurstAction(move);
        const bool braceCounter = fighter == TESS_RECRUIT_DARUNIA && move == TESS_ACTION_L70;
        if (tactic == TESS_TACTIC_OFF || !Tesseract_CanUseTactic(fighter, tactic) ||
            (burst ? (!Tesseract_FullPower(fighter) || Tesseract_TacticActionConflict(fighter, tactic, move)) :
                     (!Tesseract_CanUseTechnique(fighter, move) ||
                      (move != TESS_ACTION_BASIC && !signatureReady && !braceCounter)))) {
            continue;
        }
        Actor* best = nullptr;
        float closest = 0.0f;
        bool bestOpening = false;
        auto consider = [&](Actor* foe) {
            if ((campaign.tacticTargets[fighter][row] == TESS_TARGET_LINK && foe != lock) ||
                !Tesseract_FieldTacticMatches(play, foe, tactic, attackDamageFlags)) return;
            if (burst) {
                if (!Tesseract_BurstGambitMatches(foe, move)) return;
                if (fighter == TESS_RECRUIT_SARIA) {
                    if (!companion || companion->cooldown || companion->windup || companion->releaseTicks ||
                        !CanShoot(play, *companion, foe, Actor_WorldYawTowardPoint(&actor, &foe->focus.pos))) return;
                } else if (!Tesseract_CanDaruniaBurst(play, foe)) return;
            } else if (!Reachable(play, actor, fighter, foe) ||
                       (fighter == TESS_RECRUIT_SARIA && !SariaTechniqueMatches(play, foe, move)) ||
                       (fighter == TESS_RECRUIT_DARUNIA && !Tesseract_DaruniaTechniqueMatches(play, foe, move))) {
                return;
            }
            bool opening = !burst && (fighter == TESS_RECRUIT_DARUNIA ? IsGuarded(foe) :
                                       Tesseract_DaruniaOpenedGuard(foe));
            float distance = Actor_WorldDistXZToActor(&actor, foe);
            if (!best || (opening && !bestOpening) || (opening == bestOpening && distance < closest)) {
                best = foe;
                closest = distance;
                bestOpening = opening;
            }
        };
        for (const auto category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
            for (Actor* foe = play->actorCtx.actorLists[category].head; foe; foe = foe->next) consider(foe);
        }
        if (Tesseract_IsEventTarget(lock)) consider(lock);
        if (Actor* event = Tesseract_FindEventTarget(play, &actor); event && event != lock) consider(event);
        if (best) {
            if (fighter == TESS_RECRUIT_SARIA) {
                companion->leaderTarget = tactic == TESS_TACTIC_FOCUS || campaign.tacticTargets[fighter][row] == TESS_TARGET_LINK;
            }
            action = move;
            return best;
        }
    }
    return nullptr;
}

static bool SafeFloor(PlayState* play, CollisionPoly* poly, s32 bg) {
    if (!poly || poly->normal.y < 0x4000) return false;
    auto property = func_80041EA4(&play->colCtx, poly, bg);
    return property != FLOOR_PROPERTY_5 && property != FLOOR_PROPERTY_12 &&
           SurfaceType_GetFloorType(&play->colCtx, poly, bg) != 9;
}

bool Tesseract_SafePartyAnchor(PlayState* play, const Player& player) {
    return (player.actor.bgCheckFlags & BGCHECKFLAG_GROUND) &&
           SafeFloor(play, player.actor.floorPoly, player.actor.floorBgId);
}

bool Tesseract_InitPartyHealth(Actor& actor, u8 fighter) {
    TesseractFighterSheet sheet{};
    bool down = false;
    Tesseract_UpdatePartyHealth(actor, fighter, down, sheet);
    return down;
}

bool Tesseract_UpdatePartyHealth(Actor& actor, u8 fighter, bool& down, TesseractFighterSheet& sheet) {
    if (!Tesseract_GetFighterSheet(fighter, &sheet)) return false;
    actor.colChkInfo.health = std::clamp(sheet.currentHp, 0, 255);
    down = sheet.currentHp == 0;
    return !down;
}

void Tesseract_InitPartyBody(PlayState* play, Actor& actor, TesseractPartyBody& body, s16 radius, s16 height) {
    Collider_InitCylinder(play, &body.collider);
    Collider_SetCylinder(play, &body.collider, &actor, &bodyInit);
    body.collider.dim.radius = radius;
    body.collider.dim.height = height;
}

bool Tesseract_UpdatePartyBody(PlayState* play, Actor& actor, TesseractPartyBody& body, u8 fighter, bool brace,
                              s32 chipResistance, bool slowAndSure) {
    const bool wasDown = body.down != 0;
    TesseractFighterSheet sheet{};
    if (!Tesseract_UpdatePartyHealth(actor, fighter, body.down, sheet)) {
        body.collider.base.acFlags &= ~AC_HIT;
        return false;
    }
    if (wasDown) {
        body.collider.base.acFlags &= ~AC_HIT;
        body.recovery = 25;
        body.stagger = body.recovery;
        body.thirdBeatStagger = 0;
    }
    if (body.collider.base.acFlags & AC_HIT) {
        body.collider.base.acFlags &= ~AC_HIT;
        if (actor.colChkInfo.damage > 0) {
            const int armored = std::max(1, actor.colChkInfo.damage - sheet.armor / 3);
            int damage = armored;
            if (brace) {
                damage = std::max(1, damage / 3);
                damage = std::max(1, damage * (100 - chipResistance) / 100);
                const bool charging = fighter == TESS_RECRUIT_DARUNIA && !Tesseract_FullPower(fighter);
                Tesseract_RecordContribution(fighter, TESS_OUTCOME_GUARD);
                if (charging && Tesseract_FullPower(fighter)) Tesseract_ChargeHeldSpark(play, actor);
            }
            damage = TesseractGear::ResistGearDamage(play, fighter, actor, body.collider.info, sheet, damage, true);
            if (brace && slowAndSure && damage > 1) --damage;
            if (brace && damage > 1 && Tesseract_DaruniaMendedBlock(play, actor)) --damage;
            bool fairyConsumed;
            const int hp = Tesseract_ChangeFighterHealth(play, fighter, -damage, fairyConsumed);
            if (fairyConsumed || (hp >= 0 && hp < sheet.currentHp)) {
                Tesseract_RookInjury(play, fighter, body.collider.base, body.collider.info, !fairyConsumed && hp > 0);
            }
            actor.colChkInfo.health = std::clamp(hp, 0, 255);
            if (fighter == TESS_RECRUIT_DARUNIA && !fairyConsumed && hp > 0 && damage > 0 &&
                hp == sheet.currentHp - damage) {
                Tesseract_TremorMailPaid(play, actor, sheet.armor, armored);
                if (brace) Tesseract_DaruniaBracePaid(play, actor);
                Tesseract_DaruniaMendedPaid(play, actor, brace);
            }
            if (hp >= 0 && hp < sheet.currentHp) {
                Tesseract_CreatureCastAcceptedHit(play, &body.collider.base, &body.collider.info, false);
            } else if (fairyConsumed) {
                Tesseract_CreatureFairySavedHit(play, &body.collider.base, &body.collider.info);
            }
            body.recovery = 16;
            body.stagger = body.recovery;
            if (hp > 0 && hp < sheet.currentHp && damage < sheet.currentHp) {
                body.stagger = Tesseract_PartyHitGearRecovery(
                    play, fighter, body.collider.base, body.collider.info, sheet.currentHp - hp);
                if (const u8 extra = Tesseract_ThirdBeatStagger(play, &body.collider.base, &body.collider.info)) {
                    body.thirdBeatStagger = body.stagger + extra;
                }
            }
            if (!hp) {
                body.down = true;
                return false;
            }
        }
    }
    if (body.recovery) --body.recovery;
    else {
        Collider_UpdateCylinder(&actor, &body.collider);
        CollisionCheck_SetAC(play, &play->colChkCtx, &body.collider.base);
    }
    if (body.stagger) --body.stagger;
    return true;
}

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
    point.y = floor;
    if (std::fabs(floor - actor.world.pos.y) > 18.0f || !poly || (!SafeFloor(play, poly, bgId) &&
        (poly->normal.y < 0x4000 || SurfaceType_GetFloorType(&play->colCtx, poly, bgId) != FLOOR_TYPE_9 ||
         !Tesseract_MoltenFoothold(play, actor, point, poly, bgId)))) {
        return false;
    }
    actor.world.pos = point;
    return true;
}

namespace {

bool Follow(PlayState* play, Saria& saria, Player* player) {
    if ((saria.actor.xzDistToPlayer > 250 || std::fabs(saria.actor.yDistToPlayer) > 75) &&
        Tesseract_SafePartyAnchor(play, *player)) {
        saria.actor.world.pos = player->actor.world.pos;
    }
    Vec3f anchor = player->actor.world.pos;
    bool right = gSaveContext.ship.tesseract.activeParty[0] != TESS_RECRUIT_SARIA;
    s16 angle = player->actor.shape.rot.y + (right ? 0x5000 : -0x5000);
    constexpr float distance = 67.0f;
    anchor.x += Math_SinS(angle) * distance;
    anchor.z += Math_CosS(angle) * distance;
    const Vec3f& pos = saria.actor.world.pos;
    float separation = Math_Vec3f_DistXZ(&saria.actor.world.pos, &anchor);
    if (separation < 9.0f) {
        return false;
    }
    float step = (separation > 90.0f ? 6.0f : 3.5f) * Tesseract_CreatureElementSpeed(play, &saria.actor) *
                 Tesseract_GearFootSpeed(TESS_RECRUIT_SARIA);
    Vec3f next = { pos.x + (anchor.x - pos.x) * step / separation, pos.y,
                   pos.z + (anchor.z - pos.z) * step / separation };
    s16 yaw = Math_Vec3f_Yaw(&saria.actor.world.pos, &anchor);
    if (!Tesseract_PilotStep(play, saria.actor, next)) {
        return false;
    }
    Math_SmoothStepToS(&saria.actor.shape.rot.y, yaw, 2, 0x2000, 0x80);
    return true;
}

bool Shoot(PlayState* play, Saria& saria, Actor* foe, u8 action, bool burst, unsigned group, bool primary = false) {
    if (!CanShoot(play, saria, foe)) return false;
    Vec3f start = Muzzle(saria);
    const bool trial = Tesseract_TrialRunning();
    const bool canopyPin = !burst && !trial && saria.canopyPin.target == foe &&
        play->gameplayFrames - saria.canopyPin.frame <= 85 &&
        EquippedArtifact(TESS_RECRUIT_SARIA, ArtifactEffect::CanopyPin);
    s16 yaw = Math_Vec3f_Yaw(&start, &foe->focus.pos);
    Player* player = GET_PLAYER(play);
    if (primary && saria.leaderTarget && !burst && !trial && !canopyPin && player && player->focusActor == foe &&
        Player_CheckHostileLockOn(player) && player->zTargetActiveTimer >= 5 && player->autoLockOnActor != foe) {
        constexpr int AimYawPerPercent = 8;
        yaw = static_cast<s16>(yaw + AimYawPerPercent * TesseractGear::TargetedAimPenalty(TESS_RECRUIT_SARIA));
    }
    Actor* arrow = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_ARROW, start.x, start.y, start.z,
                               Math_Vec3f_Pitch(&start, &foe->focus.pos), yaw, 0, ARROW_SARIA);
    if (arrow) {
        const bool cover = action == TESS_ACTION_SIGNATURE ||
                           (action == TESS_ACTION_BASIC && Tesseract_DaruniaOpenedGuard(foe));
        const bool longPin = primary && !burst && !trial && action == TESS_ACTION_L40;
        shots.push_back({ arrow, foe, group, action, burst, false, start, cover, canopyPin, false,
                          trial ? 0u : TesseractGear::WornOverwatcherCopy(), &saria.actor,
                          longPin ? saria.bracedAimCopy : 0u,
                          longPin && foe->id == ACTOR_EN_TEST ? TesseractGear::WornPaleNotchCopy() : 0u,
                          trial ? 0u : TesseractGear::WornMovingMarkCopy() });
        if (canopyPin) saria.canopyPin = {};
    }
    return arrow != nullptr;
}

bool FireVolley(PlayState* play, Saria& saria, Actor* target, u8 action, bool burst) {
    unsigned group = ++volley;
    if (!Shoot(play, saria, target, action, burst, group, true)) return false;
    int extra = burst || action == TESS_ACTION_L100 ? 2 :
                action == TESS_ACTION_PERSONAL ||
                    ((action == TESS_ACTION_BASIC || (action == TESS_ACTION_SIGNATURE && !Tesseract_TrialRunning())) &&
                     Tesseract_CanUseTechnique(TESS_RECRUIT_SARIA, TESS_ACTION_PERSONAL)) ? 1 : 0;
    if (extra && !Tesseract_TrialRunning() && TesseractGear::EquippedUncommonPrefix(
            TESS_RECRUIT_SARIA, TesseractGear::UncommonPrefix::Surechoke)) {
        Vec3f muzzle = Muzzle(saria);
        const s16 primaryYaw = Math_Vec3f_Yaw(&muzzle, &target->focus.pos);
        std::array<Actor*, 2> closest{};
        std::array<int, 2> separation{ 0x8001, 0x8001 };
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
            if (foe == target || Actor_WorldDistXZToActor(target, foe) > 170.0f || !CanShoot(play, saria, foe))
                continue;
            const int angle = std::abs(static_cast<s16>(Math_Vec3f_Yaw(&muzzle, &foe->focus.pos) - primaryYaw));
            if (angle < separation[0]) {
                closest[1] = closest[0];
                separation[1] = separation[0];
                closest[0] = foe;
                separation[0] = angle;
            } else if (angle < separation[1]) {
                closest[1] = foe;
                separation[1] = angle;
            }
        }
        for (Actor* foe : closest) {
            if (!extra || !foe) break;
            if (Shoot(play, saria, foe, action, burst, group)) --extra;
        }
    } else {
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe && extra; foe = foe->next) {
            if (foe != target && Actor_WorldDistXZToActor(target, foe) <= 170.0f &&
                Shoot(play, saria, foe, action, burst, group)) --extra;
        }
    }
    saria.cooldown = ArrowCooldown;
    saria.releaseTicks = BowReleaseTicks;
    saria.releaseYaw = saria.actor.shape.rot.y;
    if (action != TESS_ACTION_BASIC) saria.signatureCooldown = 46;
    return true;
}

void Draw(Actor* actor, PlayState* play);

void Update(Actor* actor, PlayState* play) {
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    if (!Tesseract_IsInParty(TESS_RECRUIT_SARIA) || actor->room != play->roomCtx.curRoom.num) {
        Actor_Kill(actor);
        return;
    }
    if (!saria.body.down) Tesseract_UpdateCompanionTalk(play, actor, TESS_RECRUIT_SARIA);
    if (!Tesseract_SariaCombatActive(play)) {
        saria.body.thirdBeatStagger = 0;
        CancelShot(saria);
        saria.footingCopy = 0;
        saria.releaseTicks = 0;
        saria.canopyPin = saria.canopyPath = {};
        saria.label = nullptr;
        return;
    }
    if (!Tesseract_UpdatePartyBody(play, *actor, saria.body, TESS_RECRUIT_SARIA, false)) {
        CancelShot(saria);
        saria.footingCopy = 0;
        saria.releaseTicks = 0;
        saria.canopyPin = saria.canopyPath = {};
        saria.commandTicks = 0;
        saria.label = "Saria: Downed";
        actor->draw = nullptr;
        actor->isDrawn = false;
        return;
    }
    actor->draw = Draw;
    if (saria.releaseTicks > 0) --saria.releaseTicks;
    Player* player = GET_PLAYER(play);
    // A full meter can win the very first ready tick, before a lower row starts another windup.
    if (saria.cooldown > 0) --saria.cooldown;
    if (saria.signatureCooldown > 0) --saria.signatureCooldown;
    u8 action = TESS_ACTION_BASIC;
    const bool staggered = saria.body.thirdBeatStagger != 0;
    if (staggered) --saria.body.thirdBeatStagger;
    Actor* chosen = staggered ? nullptr :
        Tesseract_SelectPartyTarget(play, *actor, TESS_RECRUIT_SARIA, action, !saria.signatureCooldown);
    if (chosen != saria.target || action != saria.action) {
        CancelShot(saria);
        saria.target = chosen;
        saria.action = action;
    }
    Vec3f beforeFollow = actor->world.pos;
    bool walking = false;
    if (!staggered && saria.windup == 0 && !(chosen && Tesseract_IsBurstAction(action))) {
        walking = Follow(play, saria, player);
    }
    const u32 bracedBow = !staggered && !Tesseract_TrialRunning() ? TesseractGear::WornBracedVolleyCopy() : 0;
    const bool steady = bracedBow && bracedBow == saria.footingCopy &&
        play->gameplayFrames - saria.footingFrame == 1 &&
        Math_Vec3f_DistXYZ(&saria.footingPosition, &beforeFollow) == 0.0f &&
        Math_Vec3f_DistXYZ(&beforeFollow, &actor->world.pos) == 0.0f;
    if (!steady) saria.stillTicks = 0;
    if (!steady || saria.bracedAimCopy != bracedBow) saria.bracedAimCopy = 0;
    saria.footingPosition = actor->world.pos;
    saria.footingFrame = play->gameplayFrames;
    saria.footingCopy = bracedBow;
    if (chosen && Tesseract_IsBurstAction(action)) {
        actor->shape.rot.y = Actor_WorldYawTowardPoint(actor, &chosen->focus.pos);
        // FireVolley can fail when the native arrow pool is full. Only a launched volley costs Power.
        if (FireVolley(play, saria, chosen, TESS_ACTION_SIGNATURE, true) &&
            Tesseract_TrySpendPower(TESS_RECRUIT_SARIA)) {
            Tesseract_CreatureBurstCommitted(play, TESS_RECRUIT_SARIA);
            saria.commandLabel = "Saria: Canopy Volley";
            saria.commandTicks = 25;
        }
        CancelShot(saria);
        SetPose(saria, Pose::Wait);
    } else if (chosen && saria.cooldown == 0 &&
        (saria.windup || Tesseract_TrialReady(TESS_RECRUIT_SARIA, chosen, 4))) {
        actor->shape.rot.y = Actor_WorldYawTowardPoint(actor, &chosen->focus.pos);
        bool interrupt = Tesseract_FieldWindingUp(chosen);
        if (saria.interrupt && !interrupt) {
            saria.windup = 0;
        }
        if (saria.windup == 0 || (interrupt && !saria.interrupt)) {
            saria.interrupt = interrupt;
            saria.windup = action == TESS_ACTION_MASTERY || action == TESS_ACTION_L70 ? 2 :
                           (action == TESS_ACTION_L40 || action == TESS_ACTION_L55 || interrupt ||
                            Tesseract_DaruniaOpenedGuard(chosen)) ? 3 : 9;
            saria.drawTicks = saria.windup;
            saria.bracedAimCopy = action == TESS_ACTION_L40 && saria.stillTicks >= BracedVolleyFootingTicks ?
                bracedBow : 0;
        }
        saria.stillTicks = 0;
        SetPose(saria, Pose::Wait);
        if (--saria.windup == 0) {
            FireVolley(play, saria, chosen, saria.action, false);
            saria.interrupt = false;
            saria.bracedAimCopy = 0;
        }
    } else {
        if (steady) saria.stillTicks = std::min(saria.stillTicks + 1, BracedVolleyFootingTicks);
        SetPose(saria, walking ? Pose::Run : Pose::Wait);
    }
    if (saria.commandTicks > 0) {
        saria.label = saria.commandLabel;
    } else if (saria.windup > 0) {
        switch (saria.action) {
            case TESS_ACTION_L40: saria.label = "Saria: Long Pin"; break;
            case TESS_ACTION_L55: saria.label = "Saria: Slowing Arrow"; break;
            case TESS_ACTION_L70: saria.label = "Saria: Overwatch"; break;
            case TESS_ACTION_MASTERY: saria.label = "Saria: Rescue Shot"; break;
            default:
                saria.label = saria.interrupt ? "Saria: Interrupt!" : saria.action == TESS_ACTION_SIGNATURE ?
                              "Saria: Pinning Arrow" : Tesseract_DaruniaOpenedGuard(chosen) ? "Saria: Cover shot" : "Saria: Taking aim";
                break;
        }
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
    Tesseract_InitPartyBody(play, *actor, saria.body, 13, 39);
    saria.body.down = Tesseract_InitPartyHealth(*actor, TESS_RECRUIT_SARIA);
    if (saria.body.down) {
        saria.label = "Saria: Downed";
        actor->draw = nullptr;
    }
}

void Destroy(Actor* actor, PlayState* play) {
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    if (&saria == companion) {
        companion = nullptr;
    }
    ResourceMgr_UnregisterSkeleton(&saria.skeleton);
    Collider_DestroyCylinder(play, &saria.body.collider);
}

constexpr s32 ChestLimb = 9;
constexpr s32 LeftHandLimb = 12;
constexpr s32 RightHandLimb = 15;
constexpr s32 HeadLimb = 16;
constexpr s32 LeftThighLimb = 3;
constexpr s32 RightThighLimb = 6;

// Both rigs point the arm bones along local +X. Saria's limb offsets supply her
// proportions. Link's root and upper rotations combine into her single chest joint.
constexpr PlayerLimb LinkBowJoints[] = {
    PLAYER_LIMB_UPPER,
    PLAYER_LIMB_L_SHOULDER, PLAYER_LIMB_L_FOREARM, PLAYER_LIMB_L_HAND,
    PLAYER_LIMB_R_SHOULDER, PLAYER_LIMB_R_FOREARM, PLAYER_LIMB_R_HAND,
    PLAYER_LIMB_HEAD,
};

Vec3s BlendBowJoint(const Vec3s& from, const Vec3s& to, float weight) {
    auto angle = [weight](s16 a, s16 b) {
        return static_cast<s16>(a + static_cast<int>(static_cast<s16>(b - a) * weight));
    };
    return { angle(from.x, to.x), angle(from.y, to.y), angle(from.z, to.z) };
}

void SampleBowPose(const Saria& saria, Vec3s (&frame)[PLAYER_LIMB_MAX], float& weight) {
    weight = 0.0f;
    const char* clip;
    float progress;
    if (saria.windup > 0 && saria.action == TESS_ACTION_MASTERY) {
        // Rescue Shot has one visible aim tick before its native release.
        clip = gPlayerAnim_link_bow_bow_wait;
        progress = 0.0f;
        weight = 1.0f;
    } else if (saria.windup > 0) {
        progress = static_cast<float>(saria.drawTicks - saria.windup) / (saria.drawTicks - 1);
        clip = progress >= 1.0f ? gPlayerAnim_link_bow_bow_wait : gPlayerAnim_link_bow_bow_ready;
        if (progress >= 1.0f) progress = 0.0f;
        weight = std::min(1.0f, (saria.drawTicks - saria.windup) / 2.0f);
    } else if (saria.releaseTicks > 0) {
        const int elapsed = BowReleaseTicks - saria.releaseTicks;
        clip = elapsed < 3 ? gPlayerAnim_link_bow_bow_shoot : gPlayerAnim_link_bow_bow_shoot_end;
        progress = elapsed < 3 ? elapsed / 2.0f : (elapsed - 3) / (BowReleaseTicks - 4.0f);
        weight = std::min(1.0f, saria.releaseTicks / 4.0f);
    } else {
        return;
    }

    auto* animation = reinterpret_cast<LinkAnimationHeader*>(ResourceMgr_LoadAnimByName(clip));
    if (!animation || !animation->segment || animation->common.frameCount <= 0) {
        weight = 0.0f;
        return;
    }

    // Player frames store a translation, the joint rotations, and an extra s16.
    constexpr size_t FrameStride = sizeof(frame) + sizeof(s16);
    const auto* data = static_cast<const char*>(animation->segment);
    const float sample = progress * (animation->common.frameCount - 1);
    const int first = static_cast<int>(sample);
    std::memcpy(frame, data + FrameStride * first, sizeof(frame));
    if (first + 1 < animation->common.frameCount && sample > first) {
        Vec3s next[PLAYER_LIMB_MAX];
        std::memcpy(next, data + FrameStride * (first + 1), sizeof(next));
        for (PlayerLimb limb : LinkBowJoints) {
            frame[limb] = BlendBowJoint(frame[limb], next[limb], sample - first);
        }
        frame[PLAYER_LIMB_ROOT] = BlendBowJoint(frame[PLAYER_LIMB_ROOT], next[PLAYER_LIMB_ROOT], sample - first);
    }
}

struct SariaBowDraw {
    const Saria& saria;
    Vec3s frame[PLAYER_LIMB_MAX];
    float weight;
    Vec3f nock;
    s16 aimTurn;
    bool scoutBlade = false;
    bool parryKnife = false;
};

void TrackSariaDrawFacing(Saria& saria, u32 frame, float releaseWeight) {
    const s16 actorYaw = saria.actor.shape.rot.y;
    const s16 releaseTurn = static_cast<s16>(saria.releaseYaw - actorYaw);
    const s16 desired = static_cast<s16>(actorYaw + static_cast<int>(releaseTurn * releaseWeight));
    if (!saria.facingSampled || frame - saria.facingFrame > 1) {
        saria.drawYaw = desired;
        saria.pivotStep = 0.0f;
        saria.facingSampled = true;
    } else if (frame != saria.facingFrame) {
        constexpr int TurnStep = 0x1600;
        const int delta = static_cast<s16>(desired - saria.drawYaw);
        // An immediate volley can commit before a full turn. Keep its upper body aimed at release.
        const int limit = saria.releaseTicks == BowReleaseTicks ? std::max(TurnStep, std::abs(delta) - 0x4000) : TurnStep;
        const int step = std::clamp(delta, -limit, limit);
        saria.drawYaw = static_cast<s16>(saria.drawYaw + step);
        const float pivot = std::clamp(static_cast<float>(step) / TurnStep, -1.0f, 1.0f);
        saria.pivotStep += std::clamp(pivot - saria.pivotStep, -0.5f, 0.5f);
    }
    saria.facingFrame = frame;
}

s32 DrawBowPose(PlayState*, s32 limb, Gfx**, Vec3f* pos, Vec3s* rot, void* arg, Gfx**) {
    const auto& bow = *static_cast<SariaBowDraw*>(arg);
    const auto& saria = bow.saria;
    if (limb == 1) {
        const s16 turn = static_cast<s16>(saria.drawYaw - saria.actor.shape.rot.y);
        if (turn) {
            const float x = pos->x, z = pos->z;
            const float sine = Math_SinS(turn), cosine = Math_CosS(turn);
            pos->x = cosine * x + sine * z;
            pos->z = cosine * z - sine * x;
            rot->y = static_cast<s16>(rot->y + turn);
        }
    }
    if (saria.pose == Pose::Wait) {
        // Lift the stepping foot and keep its pitch through the bend. The opposite leg retains its stance.
        const int first = saria.pivotStep > 0.0f ? LeftThighLimb : RightThighLimb;
        constexpr s16 bend[] = { -2800, 5000, -2200 };
        if (limb >= first && limb < first + static_cast<s32>(std::size(bend))) {
            rot->z += static_cast<s16>(bend[limb - first] * std::fabs(saria.pivotStep));
        }
    }
    if (bow.weight == 0.0f) return 0;
    if (limb < ChestLimb || limb >= ChestLimb + static_cast<s32>(std::size(LinkBowJoints))) return 0;
    Vec3s pose = bow.frame[LinkBowJoints[limb - ChestLimb]];
    if (limb == ChestLimb || limb == HeadLimb) {
        Matrix_Push();
        if (limb == ChestLimb) {
            const Vec3s& root = bow.frame[PLAYER_LIMB_ROOT];
            Matrix_RotateZYX(root.x, root.y, root.z, MTXMODE_NEW);
            Matrix_RotateZYX(pose.x, pose.y, pose.z, MTXMODE_APPLY);
        } else {
            Matrix_RotateZYX(pose.x, pose.y, pose.z, MTXMODE_NEW);
            // Link's head faces along local +X. Saria's head faces along +Y.
            Matrix_RotateZYX(0, 0, -0x4000, MTXMODE_APPLY);
        }
        MtxF joint;
        Matrix_Get(&joint);
        Matrix_MtxFToZYXRotS(&joint, &pose, false);
        Matrix_Pop();
    }
    *rot = BlendBowJoint(*rot, pose, bow.weight);
    if (limb == ChestLimb && bow.aimTurn) {
        // The chest is a root child alongside the waist, so this turn leaves the feet alone.
        Matrix_Push();
        Matrix_RotateY(BINANG_TO_RAD(bow.aimTurn), MTXMODE_NEW);
        Matrix_RotateZYX(rot->x, rot->y, rot->z, MTXMODE_APPLY);
        MtxF joint;
        Matrix_Get(&joint);
        Matrix_MtxFToZYXRotS(&joint, rot, false);
        Matrix_Pop();
    }
    return 0;
}

Gfx* LinkBowWithoutGlove(PlayState* play) {
    // Link's stock near display list draws the bow before the glove. Stop at
    // the final bow vertex batch so Saria keeps her own hand mesh.
    const auto list = std::dynamic_pointer_cast<Fast::DisplayList>(
        ResourceMgr_GetResourceByNameHandlingMQ(dgLinkAdultRightHandHoldingBowNearDL + 7));
    if (!list) return nullptr;
    const auto& commands = list->Instructions;
    // The renderer replaces the original 0x420 vertex offset with a cached pointer
    // once the lead draws this bow. The last bow batch still occupies the same slot.
    if (commands.size() != 138 || commands[47].words.w0 != 0x3200600C) return nullptr;
    const auto lastBowVertices = commands.begin() + 47;
    if (lastBowVertices[2].words.w0 >> 24 != G_TRI2 || lastBowVertices[3].words.w0 >> 24 != G_RDPPIPESYNC) {
        return nullptr;
    }
    const size_t count = lastBowVertices - commands.begin() + 3;
    auto* body = static_cast<Gfx*>(Graph_Alloc(play->state.gfxCtx, (count + 1) * sizeof(Gfx)));
    if (!body) return nullptr;
    std::copy_n(commands.begin(), count, body);
    gSPEndDisplayList(&body[count]);
    return body;
}

void DrawNockedArrow(PlayState* play, Gfx*& gfx, Vec3f nock, Vec3f guide) {
    if (Math_Vec3f_DistXYZ(&nock, &guide) < 1.0f) return;
    Matrix_Push();
    Matrix_Translate(nock.x, nock.y, nock.z, MTXMODE_NEW);
    Matrix_RotateY(BINANG_TO_RAD(Math_Vec3f_Yaw(&nock, &guide)) + M_PI / 2, MTXMODE_APPLY);
    Matrix_RotateZ(BINANG_TO_RAD(Math_Vec3f_Pitch(&nock, &guide)), MTXMODE_APPLY);
    Matrix_Scale(0.009f, 0.009f, 0.009f, MTXMODE_APPLY);
    Matrix_Translate(-1958.0f, 0.0f, 0.0f, MTXMODE_APPLY);
    gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
    gSPDisplayList(gfx++, (Gfx*)gArrowNearDL);
    Matrix_Pop();
}

void DrawBow(PlayState* play, s32 limb, Gfx**, Vec3s*, void* arg, Gfx** gfx) {
    auto& bow = *static_cast<SariaBowDraw*>(arg);
    if ((limb == LeftHandLimb && bow.parryKnife) || (limb == RightHandLimb && bow.scoutBlade)) {
        Matrix_Push();
        Matrix_Translate(260.0f, 0.0f, 0.0f, MTXMODE_APPLY);
        Matrix_RotateZ(limb == LeftHandLimb ? -M_PI / 3 : M_PI / 3, MTXMODE_APPLY);
        Tesseract_DrawScoutBlade(play, gfx, limb == LeftHandLimb ? 14.0f : 23.0f);
        Matrix_Pop();
        return;
    }
    const bool drawn = bow.saria.windup > 0 && bow.weight == 1.0f;
    if (limb == LeftHandLimb && drawn) {
        Vec3f fingers{ 360.0f, 20.0f, 0.0f };
        Matrix_MultVec3f(&fingers, &bow.nock);
    }
    if (limb != RightHandLimb) return;

    Matrix_Push();
    Matrix_Translate(260.0f, 0.0f, 0.0f, MTXMODE_APPLY);
    Tesseract_DrawCompanionBow(play, *gfx, drawn ? &bow.nock : nullptr, 0.66f, bow.weight);
    Matrix_Pop();
}
} // namespace

void Tesseract_DrawCompanionBow(PlayState* play, Gfx*& gfx, const Vec3f* nock, float scale, float weight) {
    Matrix_Push();
    if (Gfx* body = LinkBowWithoutGlove(play)) {
        Matrix_RotateZ(-(1.0f - weight) * M_PI / 3, MTXMODE_APPLY);
        Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        Matrix_Translate(0.0f, -340.0f, 0.0f, MTXMODE_APPLY);
        gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList(gfx++, body);

        Vec3f arrowGuide{ 100.0f, 560.0f, 0.0f };
        Vec3f guide;
        Matrix_MultVec3f(&arrowGuide, &guide);
        Matrix_Translate(0.0f, -360.4f, 0.0f, MTXMODE_APPLY);
        Vec3f origin{};
        Vec3f midpoint;
        Matrix_MultVec3f(&origin, &midpoint);
        MtxF string;
        Matrix_Get(&string);
        if (nock) {
            // Link's string mesh has fixed endpoints on X and its center at Y=-1160.
            // Aim the Y axis at the fingers while the other hand holds the endpoints.
            string.xy = (midpoint.x - nock->x) / 1160.0f;
            string.yy = (midpoint.y - nock->y) / 1160.0f;
            string.zy = (midpoint.z - nock->z) / 1160.0f;
        } else {
            string.xy = string.yy = string.zy = 0.0f;
        }
        Matrix_Put(&string);
        gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList(gfx++, (Gfx*)gLinkAdultBowStringDL);
        if (nock) DrawNockedArrow(play, gfx, *nock, guide);
    } else {
        Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
        Matrix_RotateY(3 * M_PI / 4, MTXMODE_APPLY);
        Matrix_Scale(26.0f, 26.0f, 26.0f, MTXMODE_APPLY);
        Matrix_Translate(0.0f, -8.0f, 0.0f, MTXMODE_APPLY);
        gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList(gfx++, (Gfx*)gGiBowDL);
    }
    Matrix_Pop();
}

namespace {
void Draw(Actor* actor, PlayState* play) {
    const bool combatActive = Tesseract_SariaCombatActive(play);
    if (!combatActive && !(Tesseract_IsInParty(TESS_RECRUIT_SARIA) && Tesseract_ShowAgeGreetingParty(play))) {
        return;
    }
    Saria& saria = *reinterpret_cast<Saria*>(actor);
    Gfx*& opa = play->state.gfxCtx->polyOpa.p;
    const u32 blink = (play->gameplayFrames + 29) % 97;
    const char* eye = saria.windup || saria.releaseTicks || blink >= 3 ? gSariaEyeOpenTex :
                      blink == 1 ? gSariaEyeClosedTex : gSariaEyeHalfTex;
    gSPSegment(opa++, 0x08, (uintptr_t)eye);
    gSPSegment(opa++, 0x09, (uintptr_t)eye);
    gSPSegment(opa++, 0x0A, (uintptr_t)gSariaMouthClosed2Tex);
    SariaBowDraw bow{ saria };
    if (combatActive) SampleBowPose(saria, bow.frame, bow.weight);
    const bool releasing = combatActive && !saria.windup && saria.releaseTicks > 0;
    TrackSariaDrawFacing(saria, play->gameplayFrames, releasing ? std::min(1.0f, saria.releaseTicks / 4.0f) : 0.0f);
    const s16 facing = releasing ? saria.releaseYaw : actor->shape.rot.y;
    const int turn = static_cast<s16>(facing - saria.drawYaw);
    bow.aimTurn = static_cast<s16>((releasing ? turn : std::clamp(turn, -0x2000, 0x2000)) * bow.weight);
    // Her signature shots use both hands from the first ready tick through recovery.
    if (!saria.windup && !saria.releaseTicks && !Tesseract_TrialRunning()) {
        const auto* main = TesseractGear::Worn(TESS_RECRUIT_SARIA, TESS_MAIN_HAND);
        const auto* off = TesseractGear::Worn(TESS_RECRUIT_SARIA, TESS_OFF_HAND);
        bow.scoutBlade = main && main->base == TESS_SCOUT_BLADE;
        bow.parryKnife = off && off->base == TESS_PARRY_KNIFE && (!main || bow.scoutBlade);
    }
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    gDPPipeSync(opa++);
    gDPSetEnvColor(opa++, 0, 0, 0, 255);
    gDPPipeSync(opa++);
    gSPSegment(opa++, 0x0C, reinterpret_cast<uintptr_t>(func_80034B28(play->state.gfxCtx)));
    opa = SkelAnime_DrawFlex(play, saria.skeleton.skeleton, saria.skeleton.jointTable,
                            saria.skeleton.dListCount, DrawBowPose, DrawBow, &bow, opa);
    Matrix_Push();
    const s16 wardrobeTurn = static_cast<s16>(saria.drawYaw + bow.aimTurn - actor->shape.rot.y);
    Matrix_RotateY(BINANG_TO_RAD(wardrobeTurn), MTXMODE_APPLY);
    Tesseract_DrawWardrobe(play, actor, TESS_RECRUIT_SARIA, 39.0f, 14.0f);
    Matrix_Pop();
}

void EnsureSaria() {
    PlayState* play = gPlayState;
    if (companion || !Tesseract_SariaCombatActive(play) || !Tesseract_SafePartyAnchor(play, *GET_PLAYER(play))) {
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
    // Farore's Wind can raise Link while the ground flag is still set.
    if (std::fabs(spawn.y - player->actor.floorHeight) > 1.0f) return;
    Actor_Spawn(&play->actorCtx, play, actorId, spawn.x, spawn.y, spawn.z, 0, player->actor.shape.rot.y, 0, 0);
}

constexpr u32 OverwatcherTicks = 80;

// Only the struck enemy's own damage response can confirm that the arrow stopped its windup.
struct Overwatcher {
    Actor* target;
    u32 copy, cycle;
    s16 scene;
    s8 room;
    bool marked = false;
    u32 since = 0;
    const Collider* attack = nullptr;
    u32 frame = 0;
    u8 health = 0;
    bool opener = false;
    bool landed = false;
};
std::vector<Overwatcher> overwatchers;

struct MovingMark {
    Actor* target;
    u32 copy;
    u32 frame;
    u8 health;
};
MovingMark movingHit{}, movingMark{};

bool MovingMarkLive(PlayState* play, const MovingMark& mark) {
    return play && mark.target && companion && !companion->body.down && companion->actor.update &&
           companion->actor.room == play->roomCtx.curRoom.num && mark.copy == TesseractGear::WornMovingMarkCopy() &&
           Tesseract_SariaCombatActive(play) && Tesseract_FieldCanTarget(play, mark.target) &&
           !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger && !play->transitionMode;
}

void FinishMovingMark(PlayState* play, void* ref) {
    if (movingHit.target != ref) return;
    const auto hit = movingHit;
    movingHit = {};
    if (hit.frame == play->gameplayFrames && MovingMarkLive(play, hit) &&
        hit.target->colChkInfo.health && hit.target->colChkInfo.health < hit.health) {
        movingMark = hit;
        companion->commandLabel = "Saria: Moving Mark";
        companion->commandTicks = 20;
    }
}

bool LiveOverwatcher(PlayState* play, const Overwatcher& entry) {
    return play && companion && !companion->body.down && companion->actor.update && gSaveContext.health > 0 &&
           play->sceneNum == entry.scene && play->roomCtx.curRoom.num == entry.room && !play->roomCtx.status &&
           !play->transitionTrigger && !play->transitionMode && !Tesseract_TrialRunning() &&
           gSaveContext.ship.tesseract.cycle == entry.cycle && Tesseract_IsInParty(TESS_RECRUIT_SARIA) &&
           entry.target->update && entry.target->colChkInfo.health &&
           TesseractGear::WornOverwatcherCopy() == entry.copy;
}

bool OverwatcherWindup(Actor* target) {
    if (target->freezeTimer) return false;
    if (target->id == ACTOR_EN_WF) return Tesseract_WolfosInterruptibleCast(target);
    return (target->id == ACTOR_EN_TEST || Tesseract_IsEventTarget(target)) && Tesseract_FieldWindingUp(target);
}

void FinishOverwatcher(PlayState* play, void* ref, bool wolfos) {
    for (auto& entry : overwatchers) {
        if (entry.target != ref || !entry.landed || (entry.target->id == ACTOR_EN_WF) != wolfos) continue;
        entry.landed = false;
        auto* target = entry.target;
        if (!LiveOverwatcher(play, entry) || entry.frame != play->gameplayFrames ||
            target->colChkInfo.health >= entry.health) continue;
        if (!wolfos && Tesseract_FieldWindingUp(target)) continue;
        entry.marked = true;
        entry.since = play->gameplayFrames;
        companion->commandLabel = "Saria: Overwatcher's mark";
        companion->commandTicks = 20;
    }
}

void ForgetActor(void* ref) {
    if (companion && &companion->actor == ref) TesseractGear::ClearMovingMark();
    if (movingHit.target == ref) movingHit = {};
    if (movingMark.target == ref) movingMark = {};
    if (companion && &companion->actor == ref) TesseractGear::ClearOverwatcher();
    for (auto& control : arrowControls) {
        if (control.paleNotchOwner == ref) control.paleNotchOwner = nullptr;
    }
    std::erase_if(overwatchers, [ref](const Overwatcher& entry) { return entry.target == ref; });
    shots.erase(std::remove_if(shots.begin(), shots.end(), [ref](const Shot& s) { return s.arrow == ref; }), shots.end());
    for (Shot& shot : shots) {
        if (shot.target == ref) shot.target = nullptr;
        if (shot.owner == ref) shot.owner = nullptr;
    }
    std::erase_if(arrowControls, [ref](const ArrowControl& control) { return control.enemy == ref; });
    if (companion && companion->target == ref) {
        CancelShot(*companion);
    }
    if (companion && companion->canopyPin.target == ref) companion->canopyPin = {};
    if (companion && companion->canopyPath.target == ref) companion->canopyPath = {};
    if (companion && &companion->actor == ref) {
        companion = nullptr;
    }
}

void DrawPartyFeedback() {
    const char* saria = companion ? companion->label : nullptr;
    const char* darunia = Tesseract_DaruniaFeedback();
    if ((!saria && !darunia) || !Tesseract_FieldActive(gPlayState)) {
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
    interactor->RegisterGameHook<GameInteractor::OnActorUpdate>([](void* ref) {
        FinishMovingMark(gPlayState, ref);
        FinishOverwatcher(gPlayState, ref, false);
        for (auto it = arrowControls.begin(); it != arrowControls.end();) {
            if (it->enemy != ref) { ++it; continue; }
            if (Tesseract_FieldCanTarget(gPlayState, it->enemy)) {
                if (it->effect == Control::Pin) {
                    s16 ticks = it->ticks;
                    const bool paidPin = it->pinHealth > it->enemy->colChkInfo.health &&
                        it->pinFrame == gPlayState->gameplayFrames && !Tesseract_TrialRunning() && companion &&
                        !companion->body.down && companion->actor.room == gPlayState->roomCtx.curRoom.num &&
                        Tesseract_SariaCombatActive(gPlayState);
                    if (paidPin && it->bracedCopy && it->bracedCopy == TesseractGear::WornBracedVolleyCopy()) {
                        ticks += BracedVolleyStaggerTicks;
                    }
                    if (paidPin && it->paleNotchCopy && it->paleNotchOwner == &companion->actor &&
                        it->paleNotchCopy == TesseractGear::WornPaleNotchCopy() &&
                        PaleNotchTarget(gPlayState, *it->enemy)) {
                        auto& stalfos = *reinterpret_cast<EnTest*>(it->enemy);
                        if (stalfos.paleNotchWindup == STALFOS_PALE_NOTCH_NONE) {
                            stalfos.paleNotchWindup = STALFOS_PALE_NOTCH_PENDING;
                        }
                    }
                    it->enemy->freezeTimer = std::max<s16>(it->enemy->freezeTimer, ticks);
                } else if (it->ticks > 0) {
                    if (it->enemy->id == ACTOR_EN_WF && AdvancingFast(*it->enemy, it->enemy->speedXZ)) {
                        it->enemy->speedXZ = SlowedAdvanceSpeed;
                    }
                    // The native movement hook also sees the final tick before the next update.
                    --it->ticks;
                    ++it;
                    continue;
                }
            }
            it = arrowControls.erase(it);
        }
    });
    interactor->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(DrawPartyFeedback);
    interactor->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if (movingHit.target && (!gPlayState || movingHit.frame != gPlayState->gameplayFrames)) movingHit = {};
        if (movingMark.target && (!MovingMarkLive(gPlayState, movingMark) ||
                                  gPlayState->gameplayFrames - movingMark.frame > 80)) movingMark = {};
        std::erase_if(overwatchers, [](const Overwatcher& entry) {
            return !LiveOverwatcher(gPlayState, entry) ||
                   (gPlayState->gameplayFrames != entry.frame &&
                    (!entry.marked || gPlayState->gameplayFrames - entry.since > OverwatcherTicks));
        });
        // Actor updates can be frozen by a cutscene or pause before the actor receives another simulation tick.
        if (companion && !Tesseract_SariaCombatActive(gPlayState)) {
            CancelShot(*companion);
            companion->footingCopy = 0;
            for (auto& shot : shots) {
                shot.bracedVolleyCopy = 0;
                shot.paleNotchCopy = 0;
                shot.movingMarkCopy = 0;
            }
            companion->label = nullptr;
        }
    });
    interactor->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        companion = nullptr;
        shots.clear();
        arrowControls.clear();
        movingHit = movingMark = {};
        overwatchers.clear();
    });
}
static RegisterShipInitFunc registerSaria(RegisterSaria);

} // namespace

extern "C" void Tesseract_ConfirmWolfosOverwatcher(PlayState* play, Actor* target) {
    FinishOverwatcher(play, target, true);
}

void TesseractGear::ClearMovingMark() {
    movingHit = movingMark = {};
    for (auto& shot : shots) shot.movingMarkCopy = 0;
}

s16 Tesseract_UseMovingMark(PlayState* play, const Actor* target) {
    if (!target || movingMark.target != target || !MovingMarkLive(play, movingMark) ||
        play->gameplayFrames - movingMark.frame > 80) return 0;
    movingMark = {};
    return 192;
}

void TesseractGear::ClearOverwatcher() {
    overwatchers.clear();
    for (auto& shot : shots) shot.overwatcherCopy = 0;
}

void Tesseract_ObserveOverwatcherDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                        u8 accumulated) {
    if (!companion || (shots.empty() && overwatchers.empty())) return;
    Actor* target = receiver->actor;
    auto it = std::find_if(overwatchers.begin(), overwatchers.end(),
                           [target](const Overwatcher& e) { return e.target == target; });
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const auto* source = attack ? attack->actor : nullptr;
    const bool soft = source && receiver->ac == source && element &&
                      (attack->atFlags & (AT_TYPE_PLAYER | AT_HIT)) == (AT_TYPE_PLAYER | AT_HIT) &&
                      (receiver->acFlags & (AC_HIT | AC_NO_DAMAGE | AC_HARD | AC_BOUNCED)) == AC_HIT &&
                      (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
    if (accumulated) {
        if (movingHit.target == target) movingHit = {};
        // Both Long Pin affixes need an unambiguous native debit from the aimed arrow.
        for (auto& control : arrowControls) {
            if (control.enemy == target && control.pinFrame == play->gameplayFrames) control.pinHealth = 0;
        }
        // Multiple cylinders can belong to one arrow. Mixed sources cannot earn or spend the mark.
        if (it != overwatchers.end() && (!soft || it->attack != attack)) it->attack = nullptr;
        return;
    }
    if (it != overwatchers.end()) it->attack = nullptr;
    if (!soft || !Tesseract_FieldCanTarget(play, target) || Tesseract_TrialRunning()) return;
    if (target->id == ACTOR_EN_TEST) {
        const auto& foe = *reinterpret_cast<const EnTest*>(target);
        if (receiver != &foe.bodyCollider.base || (foe.shieldCollider.base.acFlags & AC_BOUNCED)) return;
    } else if (target->id == ACTOR_EN_WF) {
        const auto& foe = *reinterpret_cast<const EnWf*>(target);
        if ((receiver != &foe.colliderCylinderBody.base && receiver != &foe.colliderCylinderTail.base) ||
            (foe.colliderSpheres.base.acFlags & AC_BOUNCED)) return;
    } else if (!Tesseract_IsEventTarget(target)) return;

    const bool opening = source->id == ACTOR_EN_ARROW && reinterpret_cast<const EnArrow*>(source)->isSariaArrow;
    if (opening) {
        const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
        // TOUCH_NEAREST can replace a harder, farther overlap without clearing the shared AT bounce.
        if (attack != &arrow.collider.base || element != &arrow.collider.info || attack->at != target ||
            element->atHit != receiver || element->atHitInfo != hit || !Tesseract_SariaCombatActive(play)) return;
        if (!(attack->atFlags & AT_BOUNCED)) {
            for (auto& control : arrowControls) {
                if (control.enemy == target && control.pinFrame == play->gameplayFrames &&
                    control.pinAttack == attack && control.pinReceiver == receiver) {
                    control.pinHealth = target->colChkInfo.health;
                }
            }
        }
        const auto shot = std::find_if(shots.begin(), shots.end(), [source](const Shot& s) { return s.arrow == source; });
        if (shot == shots.end() || shot->target != target) return;
        if (shot->movingMarkCopy && !(attack->atFlags & AT_BOUNCED) && shot->owner == &companion->actor &&
            shot->movingMarkCopy == TesseractGear::WornMovingMarkCopy() &&
            Math_Vec3f_DistXZ(&target->world.pos, &target->prevPos) > 0.5f) {
            movingHit = { target, shot->movingMarkCopy, play->gameplayFrames, target->colChkInfo.health };
        }
        if (!OverwatcherWindup(target) || !shot->overwatcherCopy ||
            shot->overwatcherCopy != TesseractGear::WornOverwatcherCopy()) return;
        if (it == overwatchers.end()) {
            overwatchers.push_back({ target, shot->overwatcherCopy, gSaveContext.ship.tesseract.cycle,
                                     play->sceneNum, play->roomCtx.curRoom.num });
            it = overwatchers.end() - 1;
        }
    } else if (it == overwatchers.end() || !it->marked || !Tesseract_OverwatcherAlly(play, hit)) {
        return;
    }
    it->attack = attack;
    it->frame = play->gameplayFrames;
    it->health = target->colChkInfo.health;
    it->opener = opening;
    it->landed = false;
}

// Called at the actual positive HP subtraction, after the enemy's native armor and shield decisions.
extern "C" bool Tesseract_OverwatcherBonus(Actor* target) {
    for (auto& entry : overwatchers) {
        if (entry.target != target || !entry.attack || !LiveOverwatcher(gPlayState, entry) ||
            entry.frame != gPlayState->gameplayFrames || entry.health != target->colChkInfo.health) continue;
        entry.attack = nullptr;
        if (entry.opener) {
            entry.landed = OverwatcherWindup(target);
            return false;
        }
        const u32 age = gPlayState->gameplayFrames - entry.since;
        if (!entry.marked || !age || age > OverwatcherTicks) return false;
        entry.marked = false;
        return true;
    }
    return false;
}

bool Tesseract_SariaOwnsArrow(const Actor* actor) {
    return std::any_of(shots.begin(), shots.end(), [actor](const Shot& shot) { return shot.arrow == actor; });
}

extern "C" bool Tesseract_SariaCombatActive(PlayState* play) {
    return Tesseract_FieldActive(play) && Tesseract_IsInParty(TESS_RECRUIT_SARIA);
}

namespace {

bool HasTravelSlow(const Actor* actor) {
    // The native damage reaction takes precedence on the frame the arrow lands.
    return std::any_of(arrowControls.begin(), arrowControls.end(), [actor](const ArrowControl& control) {
        return control.enemy == actor && control.effect == Control::Slow && control.ticks < SlowTicks;
    });
}

} // namespace

extern "C" f32 Tesseract_SariaCapWolfosTravel(PlayState* play, const Actor* actor, f32 travelSpeed) {
    const bool normalPursuit = actor->id == ACTOR_EN_WF &&
                               reinterpret_cast<const EnWf*>(actor)->action == WOLFOS_ACTION_RUN_AT_PLAYER;
    if (travelSpeed < actor->speedXZ || (!normalPursuit && travelSpeed == actor->speedXZ) ||
        !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || !AdvancingFast(*actor, travelSpeed)) {
        return travelSpeed;
    }
    return HasTravelSlow(actor) && Tesseract_FieldCanTarget(play, actor) ? SlowedAdvanceSpeed : travelSpeed;
}

extern "C" f32 Tesseract_SariaCapStalfosJumpslash(PlayState* play, const Actor* actor) {
    const f32 speed = actor->speedXZ;
    return AdvancingFast(*actor, speed) && HasTravelSlow(actor) && Tesseract_FieldCanTarget(play, actor)
               ? SlowedAdvanceSpeed
               : speed;
}

extern "C" bool Tesseract_SariaCanTarget(PlayState* play, const Actor* actor) {
    return Tesseract_FieldCanTarget(play, actor);
}

bool Tesseract_UseCanopyPath(PlayState* play, const Collider* receiver, Vec3f origin, u32 damageFlags) {
    if (!receiver || !companion || companion->body.down || companion->actor.room != play->roomCtx.curRoom.num ||
        !Tesseract_SariaCombatActive(play) || Tesseract_TrialRunning() ||
        !EquippedArtifact(TESS_RECRUIT_SARIA, ArtifactEffect::CanopyPath)) return false;
    auto& opening = companion->canopyPath;
    const Actor* target = receiver->actor;
    const u32 age = play->gameplayFrames - opening.frame;
    if (!target || opening.target != target || age == 0 || age > 60 ||
        !Tesseract_FieldCanTarget(play, target) || !CanopyPathBody(receiver, damageFlags)) return false;
    Vec3f aim = target->focus.pos;
    const s16 turn = static_cast<s16>(Math_Vec3f_Yaw(&opening.origin, &aim) - Math_Vec3f_Yaw(&origin, &aim));
    if (std::abs(static_cast<int>(turn)) > 0x2000 ||
        !ClearLine(play, opening.origin, aim) || !ClearLine(play, origin, aim)) return false;
    opening = {};
    companion->commandLabel = "Saria: Canopy Path";
    companion->commandTicks = 20;
    return true;
}

const Actor* Tesseract_SariaArrowOwner(const Actor* arrow) {
    for (const auto& shot : shots) {
        if (shot.arrow == arrow) return shot.owner;
    }
    return nullptr;
}

Actor* Tesseract_PilotAlly(u8 fighter, bool includeDowned) {
    if (fighter == TESS_RECRUIT_DARUNIA) return Tesseract_DaruniaActor(includeDowned);
    return fighter == TESS_RECRUIT_SARIA && companion && (includeDowned || !companion->body.down) ?
           &companion->actor : nullptr;
}

extern "C" bool Tesseract_IsPilotAlly(const Actor* actor) {
    return actor && (actor == Tesseract_PilotAlly(TESS_RECRUIT_SARIA) || actor == Tesseract_DaruniaActor());
}

extern "C" f32 Tesseract_PilotHitDamage(PlayState* play, const Collider* attacker, const Collider* receiver, f32 damage) {
    if (!attacker || !attacker->actor || !receiver || !receiver->actor || damage <= 0) return damage;
    if (attacker->actor->category == ACTORCAT_NPC) return Tesseract_DaruniaHitDamage(play, attacker, receiver, damage);
    if (attacker->actor->id != ACTOR_EN_ARROW || !reinterpret_cast<EnArrow*>(attacker->actor)->isSariaArrow ||
        !Tesseract_SariaCombatActive(play) || !Tesseract_FieldCanTarget(play, receiver->actor) ||
        (attacker->atFlags & AT_BOUNCED)) return damage;
    auto shot = std::find_if(shots.begin(), shots.end(), [attacker](const Shot& s) { return s.arrow == attacker->actor; });
    if (shot == shots.end()) return damage;
    Actor* target = receiver->actor;
    const bool rescue = shot->action == TESS_ACTION_MASTERY;
    if (rescue && !Tesseract_TrialRunning() && target->id == ACTOR_EN_TEST) {
        const auto& stalfos = *reinterpret_cast<const EnTest*>(target);
        // The native shield can cancel body damage from a different attack in the same pass.
        if (receiver != &stalfos.bodyCollider.base || (stalfos.shieldCollider.base.acFlags & AC_BOUNCED)) {
            return damage;
        }
    }
    const bool practiceRescue = rescue && Tesseract_TrialNeeds(TESS_RECRUIT_SARIA, TESS_TRIAL_RESCUE_SHOT);
    const bool interrupt = rescue
        ? shot->target == target && (practiceRescue ? Tesseract_TrialWindingUp(target) : ThreatensWoundedAlly(play, target))
        : Tesseract_FieldWindingUp(target);
    if (!shot->credited && !shot->burst) {
        Tesseract_RecordContribution(TESS_RECRUIT_SARIA, interrupt ? TESS_OUTCOME_INTERRUPT : TESS_OUTCOME_HIT);
        for (Shot& other : shots) if (other.volley == shot->volley) other.credited = true;
        if (rescue && interrupt && companion && !companion->commandTicks) {
            companion->commandLabel = "Saria: Rescue Shot";
            companion->commandTicks = 20;
        }
    }
    if (interrupt) {
        Tesseract_TrialEvent(TESS_RECRUIT_SARIA, practiceRescue ? TESS_TRIAL_RESCUE_SHOT : TESS_TRIAL_INTERRUPT, target);
    }
    if (shot->action == TESS_ACTION_BASIC && GET_PLAYER(play)->meleeWeaponState &&
        Math_Vec3f_DistXZ(&target->world.pos, &target->prevPos) > 0.5f) {
        Tesseract_TrialEvent(TESS_RECRUIT_SARIA, TESS_TRIAL_MOVING_SHOT, target);
    }
    TesseractFighterSheet sheet{};
    Tesseract_GetFighterSheet(TESS_RECRUIT_SARIA, &sheet);
    // Apply arrow control after the enemy consumes this frame's native hit.
    s16 pin = 10;
    bool longPin = false;
    if (shot->burst) pin = 22;
    else switch (shot->action) {
        case TESS_ACTION_BASIC: pin = Tesseract_FullPower(TESS_RECRUIT_SARIA) ? 4 : 0; break;
        case TESS_ACTION_L10: pin = 18; break;
        case TESS_ACTION_L40:
            longPin = shot->target == target && SariaTechniqueMatches(play, target, shot->action);
            pin = longPin ? LongPinTicks : 0;
            break;
        case TESS_ACTION_L55: {
            pin = 0;
            if (shot->target != target || Tesseract_TrialRunning() ||
                !Tesseract_CanUseTechnique(TESS_RECRUIT_SARIA, shot->action) ||
                !SariaTechniqueMatches(play, target, shot->action) || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
                break;
            }
            if (target->id == ACTOR_EN_TEST) {
                const auto& stalfos = *reinterpret_cast<const EnTest*>(target);
                if (receiver != &stalfos.bodyCollider.base || (stalfos.shieldCollider.base.acFlags & AC_BOUNCED)) {
                    break;
                }
            } else {
                const auto& wolfos = *reinterpret_cast<const EnWf*>(target);
                if (receiver != &wolfos.colliderCylinderBody.base && receiver != &wolfos.colliderCylinderTail.base) {
                    break;
                }
            }
            const bool alreadySlowed = std::any_of(arrowControls.begin(), arrowControls.end(),
                [target](const ArrowControl& control) { return control.enemy == target && control.effect == Control::Slow; });
            if (!alreadySlowed) arrowControls.push_back({target, Control::Slow, SlowTicks});
            break;
        }
        case TESS_ACTION_L70: pin = 0; break;
        case TESS_ACTION_MASTERY: pin = interrupt ? 10 : 0; break;
    }
    if (!shot->artifactImpact && !shot->burst && shot->target == target && companion && !companion->body.down &&
        companion->actor.room == play->roomCtx.curRoom.num && !Tesseract_TrialRunning() &&
        !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) && ClearLine(play, shot->origin, target->focus.pos)) {
        if (target->id == ACTOR_EN_WF ||
            (target->id == ACTOR_EN_TEST && receiver == &reinterpret_cast<EnTest*>(target)->bodyCollider.base)) {
            shot->artifactImpact = true;
            const bool pinHit = (shot->canopyPin || shot->cover) && Tesseract_FieldCleaveBodyTakesDamage(receiver) &&
                                EquippedArtifact(TESS_RECRUIT_SARIA, ArtifactEffect::CanopyPin);
            if (pinHit && shot->canopyPin) {
                pin = std::max<s16>(pin, 18);
                companion->commandLabel = "Saria: Canopy Pin";
                companion->commandTicks = 20;
            } else if (pinHit) {
                companion->canopyPin = { target, shot->origin, play->gameplayFrames };
            }
        }
        if (interrupt && !target->freezeTimer && CanopyPathBody(receiver, DMG_ARROW_NORMAL) &&
            EquippedArtifact(TESS_RECRUIT_SARIA, ArtifactEffect::CanopyPath)) {
            shot->artifactImpact = true;
            companion->canopyPath = { target, shot->origin, play->gameplayFrames };
        }
    }
    if (pin > 0) {
        ArrowControl control{target, Control::Pin, static_cast<s16>(pin + std::min(5, sheet.stagger / 5))};
        if (shot->bracedVolleyCopy && shot->owner && shot->target == target &&
            shot->bracedVolleyCopy == TesseractGear::WornBracedVolleyCopy()) {
            control.bracedCopy = shot->bracedVolleyCopy;
        }
        if (longPin && shot->paleNotchCopy && companion && shot->owner == &companion->actor &&
            !companion->body.down && companion->actor.room == play->roomCtx.curRoom.num &&
            PaleNotchTarget(play, *target) && shot->paleNotchCopy == TesseractGear::WornPaleNotchCopy()) {
            control.paleNotchCopy = shot->paleNotchCopy;
            control.paleNotchOwner = shot->owner;
        }
        if (control.bracedCopy || control.paleNotchCopy) {
            control.pinAttack = attacker;
            control.pinReceiver = receiver;
            control.pinFrame = play->gameplayFrames;
        }
        arrowControls.push_back(control);
    }
    return damage + std::min(8, sheet.total[TESS_STAT_DEXTERITY] / 18);
}
