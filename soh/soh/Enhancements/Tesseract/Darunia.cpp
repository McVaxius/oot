#include "Darunia.h"
#include "Gear.hpp"
#include "Saria.h"
#include "Campaign.h"
#include "Companions.h"
#include "Encounters.h"
#include "Progression.h"
#include "Story.h"
#include <algorithm>
#include <cmath>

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
void EnTest_SlashDown(EnTest* stalfos, PlayState* play);
void EnTest_Stunned(EnTest* stalfos, PlayState* play);
extern PlayState* gPlayState;
}

namespace {

using TesseractGear::ArtifactEffect;
using TesseractGear::EquippedArtifact;

constexpr float Reach = 60.0f;
constexpr s16 ImpactFrame = 32;
constexpr s16 GuardBreakTicks = 38;
constexpr u8 ShockwaveStunTicks = 12;
constexpr u8 GroundsplitDamage = 2;
constexpr u8 GuardbreakersStagger = 12;
constexpr s16 BraceTicks = 28;
constexpr s16 CounterTicks = 30;
constexpr u8 HammerLineStunTicks = 12;
constexpr u16 TimedBraceRules = 12;

struct HammerReaction {
    u32 frame;
    u8 health;
    u8 faultStun = 0;
};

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
    u8 action;
    s16 signatureCooldown;
    TesseractPartyBody body;
    Actor* brokenGuard;
    Actor* braceTarget;
    Actor* counterTarget;
    s16 brace;
    s16 counterTicks;
    bool burst;
    bool credited;
    bool steadied;
    bool megaton;
    bool shockwavePending;
    bool shockwave;
    bool wave;
    u8 waveStep;
    Vec3f waveOrigin;
    s16 waveYaw;
    Actor* struck[12];
    bool temperedContact[12];
    u8 stalfosStun[12];
    u32 hammerEffectFrame;
    u8 struckCount;
    Actor* shieldContacts[COLLISION_CHECK_AC_MAX];
    u8 shieldContactCount;
    HammerReaction hammerReactions[12];
    Vec3f faultOrigin;
    Vec3f foothold;
    u32 footholdFrame;
    u8 footholdAlly;
    bool faultPending;
    bool faultActive;
    bool perfectBrace;
    bool moltenCounter;
    Actor* moltenTarget;
    HammerReaction moltenContact;
};

Darunia* companion = nullptr;
s16 actorId = -1;
bool regrouping;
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
    darunia.shockwavePending = darunia.shockwave = false;
    if (darunia.faultActive) darunia.wave = false;
    darunia.faultPending = darunia.faultActive = darunia.moltenCounter = false;
    darunia.moltenTarget = nullptr;
    darunia.moltenContact = {};
    darunia.shieldContactCount = 0;
}

void ClearTimedBrace(Darunia& darunia) {
    if (darunia.braceTarget) {
        darunia.braceTarget = nullptr;
        darunia.brace = 0;
    }
}

void ClearCounter(Darunia& darunia) {
    darunia.counterTarget = nullptr;
    darunia.counterTicks = 0;
    darunia.perfectBrace = false;
}

u8 DirectStunTicks(u8 action) {
    if (action == TESS_ACTION_L40) return 24;
    if (action == TESS_ACTION_L70) return 30;
    return 0;
}

void Suspend(Darunia& darunia) {
    darunia.body.thirdBeatStagger = 0;
    ClearTimedBrace(darunia);
    ClearCounter(darunia);
    StopSwing(darunia);
    darunia.target = nullptr;
    darunia.opening = nullptr;
    darunia.feedbackTicks = 0;
    darunia.walking = false;
    darunia.label = nullptr;
    darunia.burst = darunia.wave = false;
    darunia.brokenGuard = nullptr;
    std::fill_n(darunia.hammerReactions, darunia.struckCount, HammerReaction{});
    darunia.footholdAlly = TESS_RECRUIT_NONE;
    darunia.moltenTarget = nullptr;
    darunia.moltenContact = {};
}

bool ClearLine(PlayState* play, Vec3f start, Vec3f end) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &start, &end, &hit, &poly, true, true, true, true, &bgId);
}

bool FootholdSurfaceAllowed(PlayState* play, CollisionPoly* poly, s32 bg) {
    if (!poly) return false;
    const auto property = func_80041EA4(&play->colCtx, poly, bg);
    return property != FLOOR_PROPERTY_5 && property != FLOOR_PROPERTY_12;
}

void PlaceFoothold(PlayState* play, Darunia& darunia, Actor* countered) {
    Vec3f from = darunia.actor.world.pos;
    from.y += 18.0f;
    Vec3f center = countered->world.pos;
    for (float advance : { 0.0f, 21.0f, 42.0f }) {
        Vec3f point{ center.x + Math_SinS(darunia.waveYaw) * advance, from.y,
                     center.z + Math_CosS(darunia.waveYaw) * advance };
        if (!ClearLine(play, from, point)) break;
        CollisionPoly* poly;
        s32 bg;
        point.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &point);
        if (!poly || poly->normal.y < 0x4000 || std::fabs(point.y - darunia.actor.world.pos.y) > 18.0f) continue;
        const auto type = SurfaceType_GetFloorType(&play->colCtx, poly, bg);
        if ((type != FLOOR_TYPE_2 && type != FLOOR_TYPE_3 && type != FLOOR_TYPE_9) ||
            !FootholdSurfaceAllowed(play, poly, bg)) continue;
        float closest = 135.0f;
        u8 recipient = TESS_RECRUIT_NONE;
        for (u8 id : gSaveContext.ship.tesseract.activeParty) {
            if (id == TESS_RECRUIT_DARUNIA || id == TESS_RECRUIT_NAVI || !Tesseract_IsInParty(id) ||
                (id == TESS_RECRUIT_SARIA && type != FLOOR_TYPE_9)) continue;
            Actor* ally = Tesseract_ActiveCompanion(id);
            if (!ally || !ally->update || ally->room != play->roomCtx.curRoom.num) continue;
            const float distance = Math_Vec3f_DistXYZ(&ally->world.pos, &point);
            Vec3f above = point;
            above.y += 18.0f;
            if (distance >= closest || !ClearLine(play, ally->focus.pos, above)) continue;
            closest = distance;
            recipient = id;
        }
        if (!recipient) continue;
        darunia.foothold = point;
        darunia.footholdAlly = recipient;
        darunia.footholdFrame = play->gameplayFrames;
        darunia.hitLabel = "Darunia: Molten Step";
        darunia.feedbackTicks = 19;
        Actor_SpawnFloorDustRing(play, &darunia.actor, &point, 25, 5, 2.0f, 180, 18, false);
        return;
    }
}

bool ClearSwing(PlayState* play, Darunia& darunia, Actor* enemy) {
    if (!Tesseract_SariaCanTarget(play, enemy) || Actor_WorldDistXZToActor(&darunia.actor, enemy) > Reach) {
        return false;
    }
    Vec3f start = darunia.actor.world.pos;
    start.y += 36.0f;
    return ClearLine(play, start, enemy->focus.pos);
}

bool ThreateningSlash(Darunia& darunia, EnTest& stalfos) {
    auto& foe = stalfos.actor;
    if (stalfos.actionFunc != EnTest_SlashDown ||
        (stalfos.skelAnime.curFrame >= 7.0f && !stalfos.meleeWeaponState) ||
        std::fabs(foe.world.pos.y - darunia.actor.world.pos.y) > 24.0f || foe.freezeTimer) {
        return false;
    }
    const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(&foe, &darunia.actor) - foe.shape.rot.y);
    return std::abs(static_cast<int>(angle)) < 0x3000;
}

bool CanHeavyCheck(PlayState* play, Darunia& darunia, EnTest& stalfos) {
    return ThreateningSlash(darunia, stalfos) &&
           (stalfos.skelAnime.curFrame < 7.0f || stalfos.meleeWeaponState > 0) &&
           ClearSwing(play, darunia, &stalfos.actor);
}

bool BracedContact(PlayState* play, const Darunia& darunia) {
    const auto& body = darunia.body.collider;
    Actor* foe = darunia.braceTarget;
    if (!darunia.brace || !(body.base.acFlags & AC_HIT) || !darunia.actor.colChkInfo.damage || !foe ||
        body.base.ac != foe || !Tesseract_FieldCanTarget(play, foe)) {
        return false;
    }
    const auto& sword = reinterpret_cast<const EnTest*>(foe)->swordCollider;
    return body.info.acHit == &sword.base && body.info.acHitInfo == &sword.info && sword.info.toucher.damage >= 16;
}

bool WalkToward(PlayState* play, Darunia& darunia, Vec3f point, float stopDistance) {
    Vec3f& pos = darunia.actor.world.pos;
    float distance = Math_Vec3f_DistXZ(&pos, &point);
    if (distance < stopDistance) {
        return false;
    }
    s16 yaw = Math_Vec3f_Yaw(&pos, &point);
    float speed = (distance > 100.0f ? 6.0f : 3.5f) * Tesseract_CreatureElementSpeed(play, &darunia.actor) *
                  Tesseract_GearFootSpeed(TESS_RECRUIT_DARUNIA);
    Vec3f next = { pos.x + Math_SinS(yaw) * speed, pos.y, pos.z + Math_CosS(yaw) * speed };
    if (!Tesseract_PilotStep(play, darunia.actor, next)) {
        return false;
    }
    Math_SmoothStepToS(&darunia.actor.shape.rot.y, yaw, 2, 0x2000, 0x80);
    darunia.stride += 0x0C00;
    return true;
}

void CreditStrike(PlayState* play, Darunia& darunia, Actor* target, u8 outcome, bool steadyContact) {
    if (darunia.burst) return;
    if (!darunia.credited) {
        Tesseract_RecordContribution(TESS_RECRUIT_DARUNIA, outcome);
        darunia.credited = true;
    }
    if (!darunia.steadied && steadyContact &&
        (darunia.action == TESS_ACTION_SIGNATURE || darunia.action == TESS_ACTION_MASTERY) &&
        !Tesseract_TrialRunning() && ClearSwing(play, darunia, target)) {
        darunia.steadied = true;
        Tesseract_SteadyDaruniaAlly(play, darunia.actor);
    }
}

void QueueShockwave(Darunia& darunia, const Actor& foe) {
    if (darunia.megaton && &foe == darunia.target && !darunia.shockwave) {
        darunia.waveOrigin = foe.world.pos;
        darunia.shockwavePending = true;
    }
}

void ResolveHit(PlayState* play, Darunia& darunia) {
    if (!darunia.pendingHit) return;
    darunia.pendingHit = false;
    bool shield = false;
    for (u8 i = 0; i < darunia.shieldContactCount; ++i) {
        Actor* foe = darunia.shieldContacts[i];
        if (!Tesseract_FieldCanTarget(play, foe)) continue;
        if (Tesseract_IsTrialTarget(foe)) {
            if (darunia.action == TESS_ACTION_SIGNATURE) {
                Tesseract_TrialEvent(TESS_RECRUIT_DARUNIA, TESS_TRIAL_GUARD_BREAK, foe);
                shield = true;
            }
            if (darunia.struckCount < ARRAY_COUNT(darunia.struck)) {
                darunia.struck[darunia.struckCount] = foe;
                darunia.temperedContact[darunia.struckCount] = false;
                darunia.hammerReactions[darunia.struckCount] = {};
                darunia.stalfosStun[darunia.struckCount++] = 0;
            }
            continue;
        }
        if (darunia.shockwave || DirectStunTicks(darunia.action) || darunia.action == TESS_ACTION_L55) continue;
        auto* stalfos = reinterpret_cast<EnTest*>(foe);
        stalfos->lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
        EnTest_SetupStunned(stalfos);
        const bool strong = darunia.burst || darunia.megaton || Tesseract_FullPower(TESS_RECRUIT_DARUNIA);
        const bool guardbreakers = !darunia.burst && !Tesseract_TrialRunning() &&
            TesseractGear::EquippedMagicPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::MagicPrefix::Guardbreakers);
        stalfos->actor.colorFilterTimer = GuardBreakTicks + (strong ? 12 : 0) +
                                         (guardbreakers ? GuardbreakersStagger : 0);
        darunia.brokenGuard = darunia.opening = foe;
        if (darunia.struckCount < ARRAY_COUNT(darunia.struck)) {
            darunia.struck[darunia.struckCount] = foe;
            darunia.temperedContact[darunia.struckCount] = false;
            darunia.hammerReactions[darunia.struckCount] = {};
            darunia.stalfosStun[darunia.struckCount++] = 0;
        }
        Tesseract_CompanionSawGuardBreak(play, foe);
        CreditStrike(play, darunia, foe, TESS_OUTCOME_INTERRUPT, false);
        QueueShockwave(darunia, *foe);
        if (darunia.wave && darunia.action != TESS_ACTION_L10 && !Tesseract_TrialRunning() &&
            EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MountainFault) &&
            Tesseract_UseEncounterArtifact(TESS_RECRUIT_DARUNIA)) {
            darunia.faultOrigin = foe->world.pos;
            darunia.faultPending = true;
        }
        shield = true;
    }
    darunia.shieldContactCount = 0;
    if (!shield && !(darunia.hammer.base.atFlags & AT_HIT)) return;
    const bool molten = darunia.footholdAlly && play->gameplayFrames - darunia.footholdFrame <= 1;
    darunia.hitLabel = shield ? "Darunia: Guard broken!" : molten ? "Darunia: Molten Step" : "Darunia: Hammer hit";
    darunia.feedbackTicks = 19;
    Audio_PlayActorSound2(&darunia.actor, NA_SE_IT_HAMMER_HIT);
}

void SubmitHammer(PlayState* play, Darunia& darunia, const Vec3f& pos, s16 radius) {
    darunia.hammer.dim.pos = { static_cast<s16>(pos.x), static_cast<s16>(pos.y), static_cast<s16>(pos.z) };
    darunia.hammer.dim.radius = radius;
    darunia.pendingHit = CollisionCheck_SetAT(play, &play->colChkCtx, &darunia.hammer.base) >= 0;
}

void StepWave(PlayState* play, Darunia& d) {
    const int steps = d.faultActive ? 3 : d.burst || d.action == TESS_ACTION_L100 ? 6 : 2;
    if (d.waveStep >= steps ||
        (d.faultActive && !EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MountainFault))) {
        d.faultActive = d.wave = false;
        return;
    }
    Vec3f next = d.waveOrigin;
    next.x += Math_SinS(d.waveYaw) * 28.0f;
    next.z += Math_CosS(d.waveYaw) * 28.0f;
    CollisionPoly* poly;
    s32 bg;
    Vec3f from = d.waveOrigin, hit;
    from.y += 18;
    next.y += 18;
    if (BgCheck_ProjectileLineTest(&play->colCtx, &from, &next, &hit, &poly, true, true, true, true, &bg)) {
        d.faultActive = d.wave = false;
        return;
    }
    next.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &next);
    if (!poly || std::fabs(next.y - d.waveOrigin.y) > 18) {
        d.faultActive = d.wave = false;
        return;
    }
    d.waveOrigin = next;
    ++d.waveStep;
    SubmitHammer(play, d, next, 28);
    Actor_SpawnFloorDustRing(play, &d.actor, &next, 20, 5, 2.0f, 180, 18, false);
}

void StartSwing(PlayState* play, Darunia& d, bool burst) {
    d.actor.shape.rot.y = Actor_WorldYawTowardPoint(&d.actor, &d.target->world.pos);
    d.waveYaw = d.actor.shape.rot.y;
    d.burst = burst;
    d.wave = d.credited = d.steadied = false;
    d.shockwavePending = d.shockwave = false;
    d.struckCount = 0;
    d.megaton = !burst && !Tesseract_TrialRunning() &&
                (d.action == TESS_ACTION_SIGNATURE || d.action == TESS_ACTION_PERSONAL || d.action == TESS_ACTION_MASTERY) &&
                Tesseract_CanUseTechnique(TESS_RECRUIT_DARUNIA, TESS_ACTION_PERSONAL);
    const bool counter = d.action == TESS_ACTION_L70;
    const bool reaction = counter || d.action == TESS_ACTION_L55;
    d.moltenCounter = counter && d.perfectBrace && d.target == d.counterTarget &&
                      !Tesseract_TrialRunning() && EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MoltenStep);
    if (counter || burst) ClearCounter(d);
    Animation_Change(&d.skeleton, (AnimationHeader*)gDaruniaHitLinkAnim, 1.5f, reaction ? 29.0f : 17.0f, 38.0f,
                     ANIMMODE_ONCE, -2.0f);
    d.swinging = true;
    d.walking = false;
    Audio_PlayActorSound2(&d.actor, NA_SE_IT_HAMMER_SWING);
}

void Swing(PlayState* play, Darunia& darunia) {
    const bool groundSlam = darunia.action == TESS_ACTION_L10;
    if (groundSlam) darunia.wave = false;
    darunia.shockwave = darunia.shockwavePending;
    if (darunia.shockwave) {
        darunia.shockwavePending = darunia.wave = false;
        SubmitHammer(play, darunia, darunia.waveOrigin, 32);
        Actor_SpawnFloorDustRing(play, &darunia.actor, &darunia.waveOrigin, 25, 5, 2.0f, 180, 18, false);
    } else if (darunia.faultPending) {
        darunia.faultPending = false;
        darunia.faultActive = darunia.wave = true;
        darunia.waveStep = 0;
        darunia.waveOrigin = darunia.faultOrigin;
    } else if (Animation_OnFrame(&darunia.skeleton, ImpactFrame) &&
        (darunia.burst || darunia.action == TESS_ACTION_L100 || darunia.action == TESS_ACTION_PERSONAL ||
         darunia.action == TESS_ACTION_SIGNATURE ||
         darunia.action == TESS_ACTION_MASTERY)) {
        darunia.wave = true;
        darunia.waveStep = 0;
        darunia.waveOrigin = darunia.actor.world.pos;
    } else if (Animation_OnFrame(&darunia.skeleton, ImpactFrame) && ClearSwing(play, darunia, darunia.target)) {
        const s16 yaw = Actor_WorldYawTowardPoint(&darunia.actor, &darunia.target->world.pos);
        if (groundSlam) {
            Vec3f contact = darunia.actor.world.pos;
            contact.x += Math_SinS(yaw) * 35.0f;
            contact.z += Math_CosS(yaw) * 35.0f;
            darunia.wave = true;
            darunia.waveYaw = yaw;
            Actor_SpawnFloorDustRing(play, &darunia.actor, &contact, 20, 5, 2.0f, 180, 18, false);
            SubmitHammer(play, darunia, contact, 42);
        } else {
            Collider_UpdateCylinder(&darunia.actor, &darunia.hammer);
            darunia.hammer.dim.radius = 25;
            darunia.hammer.dim.pos.x += static_cast<s16>(Math_SinS(yaw) * 35.0f);
            darunia.hammer.dim.pos.z += static_cast<s16>(Math_CosS(yaw) * 35.0f);
            darunia.pendingHit = CollisionCheck_SetAT(play, &play->colChkCtx, &darunia.hammer.base) >= 0;
        }
    }
    if (darunia.wave && !groundSlam) StepWave(play, darunia);
    if (darunia.skeleton.curFrame == darunia.skeleton.endFrame && !darunia.wave && !darunia.shockwave &&
        !darunia.faultPending && !darunia.pendingHit) {
        darunia.cooldown = 37;
        if (darunia.action != TESS_ACTION_BASIC) darunia.signatureCooldown = 59;
        darunia.burst = false;
        StopSwing(darunia);
    }
}

void Draw(Actor* actor, PlayState* play);

void Update(Actor* actor, PlayState* play) {
    auto& darunia = *reinterpret_cast<Darunia*>(actor);
    if (!Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) || actor->room != play->roomCtx.curRoom.num) {
        Actor_Kill(actor);
        return;
    }
    if (!darunia.body.down) Tesseract_UpdateCompanionTalk(play, actor, TESS_RECRUIT_DARUNIA);
    if (!Tesseract_FieldActive(play)) {
        Suspend(darunia);
        return;
    }
    const bool timedContact = BracedContact(play, darunia);
    const bool braced = darunia.braceTarget ? timedContact : darunia.brace > 0;
    const bool perfectBrace = timedContact && darunia.brace >= BraceTicks - 8;
    const int chipResistance = perfectBrace && !Tesseract_TrialRunning() ?
        TesseractGear::SuffixBonus(TESS_RECRUIT_DARUNIA, TesseractGear::UncommonSuffix::SturdySole) : 0;
    if (!Tesseract_UpdatePartyBody(play, *actor, darunia.body, TESS_RECRUIT_DARUNIA, braced, chipResistance)) {
        Suspend(darunia);
        darunia.brace = 0;
        darunia.label = "Darunia: Downed";
        actor->draw = nullptr;
        actor->isDrawn = false;
        return;
    }
    actor->draw = Draw;
    if (darunia.counterTicks &&
        (!--darunia.counterTicks || !Tesseract_FieldCanTarget(play, darunia.counterTarget))) {
        ClearCounter(darunia);
    }
    if (timedContact) {
        darunia.counterTarget = darunia.braceTarget;
        darunia.counterTicks = CounterTicks;
        darunia.perfectBrace = perfectBrace;
        ClearTimedBrace(darunia);
        darunia.hitLabel = "Darunia: Brace held!";
        darunia.feedbackTicks = 19;
    } else if (darunia.brace && !--darunia.brace) {
        darunia.braceTarget = nullptr;
    }
    if (darunia.signatureCooldown) --darunia.signatureCooldown;
    ResolveHit(play, darunia);
    const bool staggered = darunia.body.thirdBeatStagger != 0;
    if (staggered) {
        --darunia.body.thirdBeatStagger;
        if (darunia.braceTarget) {
            ClearTimedBrace(darunia);
        }
        // A released wave continues; an unreleased hammer swing cannot resume afterward.
        const bool released = darunia.wave || darunia.shockwave || darunia.shockwavePending || darunia.faultPending ||
                              (darunia.swinging && darunia.skeleton.curFrame >= ImpactFrame);
        if (!released) {
            darunia.burst = false;
            StopSwing(darunia);
            darunia.target = nullptr;
        }
    }
    if (darunia.opening && !Tesseract_DaruniaOpenedGuard(darunia.opening)) {
        darunia.opening = nullptr;
    }
    SkelAnime_Update(&darunia.skeleton);
    darunia.walking = false;
    if (darunia.cooldown > 0) {
        --darunia.cooldown;
    }
    if (darunia.swinging && !darunia.wave && !darunia.shockwave && !darunia.shockwavePending && !darunia.burst &&
        !darunia.faultPending &&
        !Tesseract_FieldCanTarget(play, darunia.target)) {
        StopSwing(darunia);
    }
    if (darunia.swinging) {
        Swing(play, darunia);
    } else if (!staggered && !darunia.braceTarget &&
               !Tesseract_TrialNeeds(TESS_RECRUIT_DARUNIA, TESS_TRIAL_RECOVERY)) {
        darunia.target = regrouping && !Tesseract_TrialRunning() ? nullptr : Tesseract_SelectPartyTarget(play, *actor, TESS_RECRUIT_DARUNIA,
                                                                            darunia.action, !darunia.signatureCooldown);
        if (darunia.target) {
            darunia.walking = WalkToward(play, darunia, darunia.target->world.pos, 45.0f);
            if (darunia.cooldown == 0 && ClearSwing(play, darunia, darunia.target)) {
                if (darunia.action == TESS_ACTION_L25 && darunia.target->id == ACTOR_EN_TEST &&
                    gSaveContext.ship.tesseract.rulesVersion >= TimedBraceRules && !Tesseract_TrialRunning()) {
                    if (!darunia.body.stagger &&
                        ThreateningSlash(darunia, *reinterpret_cast<EnTest*>(darunia.target))) {
                        darunia.actor.shape.rot.y = Actor_WorldYawTowardActor(actor, darunia.target);
                        darunia.walking = false;
                        darunia.braceTarget = darunia.target;
                        darunia.brace = BraceTicks;
                        darunia.signatureCooldown = 59;
                    }
                } else {
                    StartSwing(play, darunia, false);
                }
            }
        } else {
            Player* player = GET_PLAYER(play);
            Vec3f anchor = player->actor.world.pos;
            bool right = gSaveContext.ship.tesseract.activeParty[0] != TESS_RECRUIT_DARUNIA;
            s16 yaw = player->actor.shape.rot.y + (right ? 0x5000 : -0x5000);
            anchor.x += Math_SinS(yaw) * 48.0f;
            anchor.z += Math_CosS(yaw) * 48.0f;
            darunia.walking = WalkToward(play, darunia, anchor, 8.0f);
            if ((actor->xzDistToPlayer > 250.0f || std::fabs(actor->yDistToPlayer) > 75) && Tesseract_SafePartyAnchor(play, *player)) {
                actor->world.pos = player->actor.world.pos;
            }
        }
    }
    if (darunia.feedbackTicks > 0) {
        --darunia.feedbackTicks;
        darunia.label = darunia.hitLabel;
    } else if (darunia.burst) {
        darunia.label = "Darunia: Fault Line";
    } else if (regrouping) {
        darunia.label = "Darunia: Regroup";
    } else if (darunia.braceTarget) {
        darunia.label = "Darunia: Brace";
    } else if (darunia.swinging) {
        if (darunia.action == TESS_ACTION_L10) darunia.label = "Darunia: Ground Slam";
        else if (darunia.action == TESS_ACTION_L40) darunia.label = "Darunia: Guard Tremor";
        else if (darunia.action == TESS_ACTION_L55) darunia.label = "Darunia: Heavy Check";
        else if (darunia.action == TESS_ACTION_L70) darunia.label = "Darunia: Counter Slam";
        else if (darunia.action == TESS_ACTION_L100) darunia.label = "Darunia: Hammer Line";
        else darunia.label = darunia.megaton ? "Darunia: Megaton Strike" : "Darunia: Hammer strike";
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
    Tesseract_InitPartyBody(play, *actor, darunia.body, 20, 58);
    darunia.body.down = Tesseract_InitPartyHealth(*actor, TESS_RECRUIT_DARUNIA);
    if (darunia.body.down) {
        darunia.label = "Darunia: Downed";
        actor->draw = nullptr;
    }
    companion = &darunia;
}

void Destroy(Actor* actor, PlayState* play) {
    auto& darunia = *reinterpret_cast<Darunia*>(actor);
    Collider_DestroyCylinder(play, &darunia.hammer);
    Collider_DestroyCylinder(play, &darunia.body.collider);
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
    if (Tesseract_FieldActive(play) && Tesseract_IsInParty(TESS_RECRUIT_DARUNIA)) {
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
    if (companion || !Tesseract_FieldActive(play) || !Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) ||
        !Tesseract_SafePartyAnchor(play, *GET_PLAYER(play))) {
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
    // Farore's Wind can raise Link while the ground flag is still set.
    if (std::fabs(pos.y - player->actor.floorHeight) > 1.0f) return;
    Actor_Spawn(&play->actorCtx, play, actorId, pos.x, pos.y, pos.z, 0, player->actor.shape.rot.y, 0, 0);
}

void ForgetActor(void* ref) {
    if (!companion) {
        return;
    }
    if (companion->opening == ref) {
        companion->opening = nullptr;
    }
    if (companion->brokenGuard == ref) companion->brokenGuard = nullptr;
    if (companion->braceTarget == ref) ClearTimedBrace(*companion);
    if (companion->counterTarget == ref) ClearCounter(*companion);
    if (companion->moltenTarget == ref) {
        companion->moltenTarget = nullptr;
        companion->moltenContact = {};
    }
    for (u8 i = 0; i < companion->shieldContactCount; ++i) {
        if (companion->shieldContacts[i] == ref) companion->shieldContacts[i] = nullptr;
    }
    for (u8 i = 0; i < companion->struckCount; ++i) {
        if (companion->struck[i] == ref) companion->struck[i] = nullptr;
    }
    if (companion->target == ref) {
        companion->target = nullptr;
        if (!companion->burst && !companion->wave && !companion->shockwave && !companion->shockwavePending &&
            !companion->faultPending) {
            StopSwing(*companion);
        }
    }
    if (&companion->actor == ref) {
        companion = nullptr;
    }
}

void ApplyHammerEffect(void* ref) {
    if (!companion || !gPlayState) return;
    auto& d = *companion;
    if (d.moltenTarget == ref) {
        Actor* foe = d.moltenTarget;
        const auto contact = d.moltenContact;
        d.moltenTarget = nullptr;
        d.moltenContact = {};
        if (contact.frame == gPlayState->gameplayFrames && foe->colChkInfo.health < contact.health &&
            foe->update && (foe->room < 0 || foe->room == gPlayState->roomCtx.curRoom.num) &&
            Tesseract_FieldActive(gPlayState) && !Tesseract_TrialRunning() &&
            EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MoltenStep)) {
            PlaceFoothold(gPlayState, d, foe);
        }
    }
    if (gPlayState->gameplayFrames - d.hammerEffectFrame > 1) return;
    for (u8 i = 0; i < d.struckCount; ++i) {
        if (d.struck[i] != ref || (!d.temperedContact[i] && !d.stalfosStun[i] && !d.hammerReactions[i].health)) {
            continue;
        }
        Actor* foe = d.struck[i];
        const auto reaction = d.hammerReactions[i];
        d.hammerReactions[i] = {};
        const bool tempered = d.temperedContact[i];
        u8 stun = d.stalfosStun[i];
        d.temperedContact[i] = false;
        d.stalfosStun[i] = 0;
        if (!foe->colChkInfo.health || !Tesseract_FieldCanTarget(gPlayState, foe)) return;
        // Native updates can discard a registered hit. Apply the new reactions only after HP drops.
        if (reaction.health > foe->colChkInfo.health && reaction.frame == gPlayState->gameplayFrames) {
            if (reaction.faultStun) {
                stun = reaction.faultStun;
            } else if (d.action == TESS_ACTION_L100) {
                stun = HammerLineStunTicks;
            } else if (d.action == TESS_ACTION_L55 && (foe->bgCheckFlags & BGCHECKFLAG_GROUND)) {
                const s16 yaw = Actor_WorldYawTowardActor(&d.actor, foe);
                Vec3f next = foe->world.pos;
                next.x += Math_SinS(yaw) * 22.0f;
                next.z += Math_CosS(yaw) * 22.0f;
                if (Tesseract_PilotStep(gPlayState, *foe, next)) {
                    auto* stalfos = reinterpret_cast<EnTest*>(foe);
                    Collider_UpdateCylinder(foe, &stalfos->bodyCollider);
                    Actor_SetFocus(foe, 45.0f);
                }
            }
        }
        if (stun) {
            auto* stalfos = reinterpret_cast<EnTest*>(foe);
            const u8 ticks = stun + (tempered ? TesseractGear::TemperedStagger : 0);
            if (stalfos->actionFunc != EnTest_Stunned || foe->colorFilterTimer < ticks) {
                stalfos->lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
                EnTest_SetupStunned(stalfos);
                foe->colorFilterTimer = ticks;
            }
        } else if (tempered) {
            foe->freezeTimer = std::max<u16>(foe->freezeTimer, TesseractGear::TemperedStagger);
        }
        return;
    }
}

void RegisterDarunia() {
    auto* hooks = GameInteractor::Instance;
    hooks->RegisterGameHook<GameInteractor::OnPlayerUpdate>(EnsureDarunia);
    hooks->RegisterGameHook<GameInteractor::OnActorUpdate>(ApplyHammerEffect);
    hooks->RegisterGameHook<GameInteractor::OnActorKill>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnActorDestroy>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { companion = nullptr; regrouping = false; });
    hooks->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if (companion && !Tesseract_FieldActive(gPlayState)) {
            Suspend(*companion);
        }
    });
}
static RegisterShipInitFunc registerDarunia(RegisterDarunia);

} // namespace

const char* Tesseract_DaruniaFeedback() {
    return companion ? companion->label : nullptr;
}

Actor* Tesseract_DaruniaActor(bool includeDowned) {
    return companion && (includeDowned || !companion->body.down) ? &companion->actor : nullptr;
}

bool Tesseract_DaruniaTechniqueMatches(PlayState* play, Actor* target, u8 action) {
    if (!companion || !target || target->id != ACTOR_EN_TEST) return false;
    if (action == TESS_ACTION_L70) {
        return companion->counterTicks && target == companion->counterTarget && ClearSwing(play, *companion, target);
    }
    auto* stalfos = reinterpret_cast<EnTest*>(target);
    if (action == TESS_ACTION_L55) return CanHeavyCheck(play, *companion, *stalfos);
    return !stalfos->unk_7DE && !target->freezeTimer && stalfos->actionFunc != EnTest_Stunned;
}

bool Tesseract_StartDaruniaBurst(PlayState* play, Actor* target) {
    if (companion && companion->body.thirdBeatStagger) return false;
    if (!companion || companion->body.down || companion->swinging || companion->braceTarget ||
        companion->actor.room != play->roomCtx.curRoom.num ||
        !Tesseract_FieldCanTarget(play, target) || Actor_WorldDistXZToActor(&companion->actor, target) > 170.0f ||
        std::fabs(target->world.pos.y - companion->actor.world.pos.y) > 30.0f) return false;
    Vec3f from = companion->actor.world.pos, hit;
    from.y += 28;
    CollisionPoly* poly;
    s32 bg;
    if (BgCheck_ProjectileLineTest(&play->colCtx, &from, &target->focus.pos, &hit, &poly, true, true, true, true, &bg) ||
        !Tesseract_TrySpendPower(TESS_RECRUIT_DARUNIA)) return false;
    companion->target = target;
    companion->action = TESS_ACTION_SIGNATURE;
    StartSwing(play, *companion, true);
    return true;
}

f32 Tesseract_DaruniaHitDamage(PlayState* play, const Collider* attacker, const Collider* receiver, f32 damage) {
    if (!companion || attacker != &companion->hammer.base || !Tesseract_FieldCanTarget(play, receiver->actor)) return damage;
    auto& d = *companion;
    Actor* foe = receiver->actor;
    auto* shieldEnd = d.shieldContacts + d.shieldContactCount;
    if (std::find(d.shieldContacts, shieldEnd, foe) != shieldEnd) return damage;
    auto* stalfos = foe->id == ACTOR_EN_TEST ? reinterpret_cast<EnTest*>(foe) : nullptr;
    const bool stalfosBody = stalfos && receiver == &stalfos->bodyCollider.base;
    const bool field = !d.burst && !Tesseract_TrialRunning();
    const bool heavyCheck = !d.wave && d.target == foe && d.action == TESS_ACTION_L55;
    const bool hammerLine = d.wave && !d.faultActive && d.action == TESS_ACTION_L100;
    const bool groundSlam = d.wave && d.action == TESS_ACTION_L10;
    const bool directStun = !d.wave && d.target == foe && DirectStunTicks(d.action);
    if (stalfosBody && (d.faultActive || (field && (heavyCheck || hammerLine || directStun))) &&
        (stalfos->shieldCollider.base.acFlags & AC_BOUNCED)) {
        // Native Stalfos damage resolution discards its body hit when its own shield also bounced.
        return damage;
    }
    if (d.moltenCounter && field && directStun && stalfosBody && damage > 0.0f &&
        Tesseract_FieldCleaveBodyTakesDamage(receiver) &&
        stalfos->bodyCollider.info.acHit == attacker && stalfos->bodyCollider.info.acHitInfo == &d.hammer.info) {
        d.moltenCounter = false;
        d.moltenTarget = foe;
        d.moltenContact = { play->gameplayFrames, foe->colChkInfo.health };
    }
    const bool groundsplit = field && (groundSlam || hammerLine) && !d.shockwave && damage > 0.0f &&
        foe->category == ACTORCAT_ENEMY && (foe->bgCheckFlags & BGCHECKFLAG_GROUND) &&
        d.struckCount < ARRAY_COUNT(d.struck) &&
        std::find(d.struck, d.struck + d.struckCount, foe) == d.struck + d.struckCount &&
        Tesseract_FieldCleaveBodyTakesDamage(receiver) &&
        TesseractGear::EquippedMagicPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::MagicPrefix::Groundsplit);
    if (d.struckCount < ARRAY_COUNT(d.struck)) {
        auto& reaction = d.hammerReactions[d.struckCount];
        reaction = {};
        if (field && stalfosBody && damage > 0.0f && Tesseract_FieldCleaveBodyTakesDamage(receiver) &&
            stalfos->bodyCollider.info.acHit == attacker && stalfos->bodyCollider.info.acHitInfo == &d.hammer.info &&
            (hammerLine || (heavyCheck && (foe->bgCheckFlags & BGCHECKFLAG_GROUND) &&
                            CanHeavyCheck(play, d, *stalfos)))) {
            reaction = { play->gameplayFrames, foe->colChkInfo.health };
        }
        const bool tempered = damage > 0.0f && !d.burst && d.action != TESS_ACTION_BASIC &&
            (!d.wave || groundSlam) && !d.shockwave &&
            !Tesseract_TrialRunning() && foe->category == ACTORCAT_ENEMY && !(attacker->atFlags & AT_BOUNCED) &&
            !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
            TesseractGear::EquippedCommonPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::CommonPrefix::Tempered);
        if (d.faultActive && stalfosBody && !foe->freezeTimer && damage > 0.0f &&
            Tesseract_FieldCleaveBodyTakesDamage(receiver) && stalfos->bodyCollider.info.acHit == attacker &&
            stalfos->bodyCollider.info.acHitInfo == &d.hammer.info) {
            reaction = { play->gameplayFrames, foe->colChkInfo.health, ShockwaveStunTicks };
        }
        u8 stun = (groundSlam || d.shockwave) && stalfosBody && !foe->freezeTimer ? ShockwaveStunTicks : 0;
        if (!d.burst && !d.wave && d.target == foe && foe->id == ACTOR_EN_TEST && !foe->freezeTimer &&
            damage > 0.0f && !(attacker->atFlags & AT_BOUNCED) && !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
            !Tesseract_TrialRunning() && receiver == &reinterpret_cast<const EnTest*>(foe)->bodyCollider.base) {
            if (d.action == TESS_ACTION_L70 ||
                (d.action == TESS_ACTION_L40 && Tesseract_DaruniaTechniqueMatches(play, foe, d.action))) {
                if (Tesseract_CanUseTechnique(TESS_RECRUIT_DARUNIA, d.action)) stun = DirectStunTicks(d.action);
            }
        }
        d.struck[d.struckCount] = foe;
        d.temperedContact[d.struckCount] = tempered;
        d.stalfosStun[d.struckCount++] = stun;
        if (tempered || stun || reaction.health) d.hammerEffectFrame = play->gameplayFrames;
    }
    QueueShockwave(d, *foe);
    // The native damage pass chose this receiver. A peer's bounce does not discard its body hit.
    const bool steadyContact = !d.shockwave && !d.faultActive && damage > 0.0f &&
        foe->category == ACTORCAT_ENEMY &&
        Tesseract_FieldCleaveBodyTakesDamage(receiver);
    CreditStrike(play, d, foe, TESS_OUTCOME_HIT, steadyContact);
    TesseractFighterSheet sheet{};
    Tesseract_GetFighterSheet(TESS_RECRUIT_DARUNIA, &sheet);
    const int bonus = d.burst || d.action == TESS_ACTION_L100 ? 2 : d.megaton && foe == d.target ? 1 : 0;
    const bool heavy = !d.burst && d.action == TESS_ACTION_BASIC && !d.wave &&
                       !(attacker->atFlags & AT_BOUNCED) && !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
                       TesseractGear::EquippedBasicPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::BasicPrefix::Heavy);
    return damage + static_cast<f32>(std::min(8, sheet.melee / 15) + bonus + heavy +
                                     (groundsplit ? GroundsplitDamage : 0));
}

bool Tesseract_DaruniaMeleeContact(const Collider* attack, const ColliderInfo* element) {
    return companion && !companion->body.down && companion->pendingHit &&
           !companion->shockwave && !companion->faultActive && (!companion->wave || companion->action == TESS_ACTION_L10) &&
           attack == &companion->hammer.base && element == &companion->hammer.info;
}

bool Tesseract_DaruniaOpenedGuard(Actor* target) {
    return target && companion && companion->opening == target &&
           reinterpret_cast<EnTest*>(target)->actionFunc == EnTest_Stunned;
}

bool Tesseract_MoltenFoothold(PlayState* play, const Actor& ally, Vec3f point, CollisionPoly* poly, s32 bg) {
    return companion && !companion->body.down && companion->actor.room == play->roomCtx.curRoom.num &&
           Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) && Tesseract_IsInParty(companion->footholdAlly) &&
           Tesseract_ActiveCompanion(companion->footholdAlly) == &ally &&
           !Tesseract_TrialRunning() && play->gameplayFrames - companion->footholdFrame < 64 &&
           EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MoltenStep) &&
           std::fabs(companion->foothold.y - point.y) <= 6.0f &&
           Math_Vec3f_DistXZ(&companion->foothold, &point) <= 27.0f && FootholdSurfaceAllowed(play, poly, bg);
}

void Tesseract_DaruniaSetOrder(bool, bool regroup) {
    regrouping = regroup;
    if (companion && !companion->burst) {
        ClearTimedBrace(*companion);
        ClearCounter(*companion);
        companion->target = nullptr;
        companion->feedbackTicks = 0;
        std::fill_n(companion->hammerReactions, companion->struckCount, HammerReaction{});
        StopSwing(*companion);
    }
}

extern "C" bool Tesseract_DaruniaAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver) {
    if (!attacker->actor || attacker->actor->id != actorId) {
        return true;
    }
    if (!companion || attacker != &companion->hammer.base || !companion->pendingHit ||
        !Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) || !Tesseract_FieldActive(play) ||
        !Tesseract_FieldCanTarget(play, receiver->actor)) return false;
    auto& d = *companion;
    if (std::find(d.struck, d.struck + d.struckCount, receiver->actor) != d.struck + d.struckCount) return false;
    if (d.faultActive) {
        Actor* foe = receiver->actor;
        Vec3f origin = d.waveOrigin;
        origin.y += 25.0f;
        return (foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF) && !(receiver->acFlags & AC_HARD) &&
               std::fabs(d.waveOrigin.y - foe->world.pos.y) <= 18.0f &&
               Math_Vec3f_DistXZ(&origin, &foe->world.pos) <= 30.0f && ClearLine(play, origin, foe->focus.pos);
    }
    if (d.shockwave) {
        Vec3f origin = d.waveOrigin;
        const float distance = Math_Vec3f_DistXZ(&origin, &receiver->actor->world.pos);
        origin.y += 25.0f;
        return distance <= 36.0f &&
               std::fabs(d.waveOrigin.y - receiver->actor->world.pos.y) <= 18.0f &&
               ClearLine(play, origin, receiver->actor->focus.pos);
    }
    if (d.wave && d.action == TESS_ACTION_L10) {
        Actor* foe = receiver->actor;
        const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(&d.actor, foe) - d.waveYaw);
        Vec3f start = d.actor.world.pos;
        start.y += 36.0f;
        return Actor_WorldDistXZToActor(&d.actor, foe) <= 72.0f && std::abs(static_cast<int>(angle)) <= 0x3000 &&
               std::fabs(d.actor.world.pos.y - foe->world.pos.y) <= 24.0f && ClearLine(play, start, foe->focus.pos);
    }
    return receiver->actor == d.target ||
           (d.wave && (d.burst || d.action == TESS_ACTION_L100 || d.action == TESS_ACTION_L10));
}

extern "C" void Tesseract_DaruniaShieldContact(const Collider* attacker, const Collider* receiver) {
    if (!companion || attacker != &companion->hammer.base || !companion->pendingHit || !receiver->actor) return;
    auto& d = *companion;
    if (!Tesseract_IsTrialTarget(receiver->actor)) {
        if (receiver->actor->id != ACTOR_EN_TEST) return;
        auto* stalfos = reinterpret_cast<EnTest*>(receiver->actor);
        if (receiver != &stalfos->shieldCollider.base) return;
    }
    // The receiver's collision fields can be overwritten by other attacks before Darunia updates.
    auto* end = d.shieldContacts + d.shieldContactCount;
    if (std::find(d.shieldContacts, end, receiver->actor) == end && d.shieldContactCount < COLLISION_CHECK_AC_MAX) {
        d.shieldContacts[d.shieldContactCount++] = receiver->actor;
    }
}
