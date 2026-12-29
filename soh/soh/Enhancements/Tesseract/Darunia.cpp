#include "Darunia.h"
#include "Appearance.h"
#include "Saria.h"
#include "Campaign.h"
#include "Companions.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "Progression.h"
#include "Story.h"
#include <algorithm>
#include <cmath>

#include "soh/ActorDB.h"
#include "soh/frame_interpolation.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "global.h"
#include "objects/object_du/object_du.h"
#include "objects/object_gi_hammer/object_gi_hammer.h"
#include "objects/object_gi_shield_2/object_gi_shield_2.h"
#include "objects/object_oF1d_map/object_oF1d_map.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
#include "src/overlays/actors/ovl_En_Wf/z_en_wf.h"
Gfx* func_80034B28(GraphicsContext* gfxCtx);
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
constexpr float SwingStart = 17.0f;
constexpr float ReactionSwingStart = 29.0f;
constexpr float SwingRecovery = 38.0f;
constexpr float RollRadius = 23.0f;
constexpr float StrideDistance = 48.0f;
constexpr s16 StrideSwing = 0x1500;
constexpr u8 GuardBreakTicks = 38;
constexpr u8 StrongGuardBreakTicks = 50;
constexpr u8 GuardbreakersStagger = 12;
constexpr u8 GroundsplitDamage = 2;
constexpr s16 TechniqueCooldown = 59;
constexpr s16 BraceTicks = 28;
constexpr s16 CounterTicks = 30;
constexpr int MaxStrikeTargets = 12;

constexpr u32 ForgeRhythmWindow = 160;
constexpr u8 ForgeRhythmStepTicks = 2;
constexpr u8 ForgeRhythmMaxStacks = 3;

enum class ForgeRhythmStep : u8 { GuardBreak, Counter };

struct ForgeRhythm {
    Actor* counterTarget;
    u32 copy, frame;
    u8 stacks;
    ForgeRhythmStep last;
};

enum class Wave : u8 { None, Forward, Arc, Shockwave, Fault };
enum class HitEffect : u8 { None, Stagger, Tremor, Push, Counter, LineStagger, FaultStagger };

// Each actual receiver can keep a break until the next distinct swing lands on it.
struct ForgeContact {
    Actor* target;
    u32 frame;
    u8 guard, damage;
    bool opened, ready;
    bool dropped, alreadyStunned;
    u8 priorHealth;
    bool split, followUp, paid;
    u32 breakFrame;
    const Actor* attacker;
};

// The pulse has its own AT so it cannot replace a traveling line or a queued Megaton hit.
struct SlagPulse {
    u32 copy;
    bool queued;
    bool registered;
    u32 frame;
    Vec3f center;
    Actor* excluded[MaxStrikeTargets * 2];
    u8 count;
};

// A collision is a candidate until the same body actually pays HP. A new hit during a
// committed slam can charge the next counter without changing the one already in flight.
struct TremorMail {
    u32 contactCopy, frame;
    u8 damage;
    u32 ready, impact;
};

struct RookTrade {
    Actor* foe;
    Actor* victim;
    u8 fighter;
    u32 copy;
    bool braced, swinging, landed;
    u32 landedFrame;
    const Actor* source;
    u32 contactFrame;
    u8 priorHealth;
    bool counter;
};

struct HeldSpark {
    u32 worn, ready, guard;
    const Collider* missile;
    u32 frame;
};

enum class RepriseSwing : u8 { None, Ready, Released, Contact };

struct IronReprise {
    u32 copy;
    u32 frame;
    RepriseSwing swing;
};

enum class MendedPhase : u8 { None, Bypassed, Recovering, Ready };

struct MendedSwordContact {
    const Actor* source;
    u32 frame;
    u8 damage;
};

struct Darunia {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[18];
    Vec3s morph[18];
    ColliderCylinder hammer;
    Actor* target;
    Actor* opening;
    ForgeContact forge[MaxStrikeTargets];
    u32 forgeCopy;
    ForgeRhythm rhythm;
    u32 staggerCopy;
    u32 nextRecovery;
    bool quickRecovery;
    SlagPulse slag;
    ColliderCylinder pulse;
    const char* label;
    const char* hitLabel;
    s16 cooldown;
    s16 feedbackTicks;
    u16 stride;
    u16 rollAngle;
    float travelStep;
    float strideWeight;
    float rollTuck;
    bool uncurling;
    bool walking;
    bool swinging;
    bool pendingHit;
    u8 action;
    s16 signatureCooldown;
    TesseractPartyBody body;
    Actor* braceTarget;
    Actor* counterTarget;
    s16 braceTicks;
    s16 cityWallBraceBonus;
    Vec3f planted;
    u32 plantedCopy, plantedSince, plantedFrame;
    TremorMail mail;
    RookTrade trades[2];
    u32 rookBraceCopy;
    HeldSpark spark;
    IronReprise reprise;
    s16 counterTicks;
    bool burst;
    bool credited;
    bool steadied;
    bool megaton;
    bool shockwavePending;
    Wave wave;
    u8 waveStep;
    Vec3f waveOrigin;
    s16 waveYaw;
    Actor* struck[MaxStrikeTargets];
    HitEffect hitEffects[MaxStrikeTargets];
    u8 hitStagger[MaxStrikeTargets];
    u32 hitFrames[MaxStrikeTargets];
    u8 struckCount;
    Actor* shieldContacts[COLLISION_CHECK_AC_MAX];
    u8 shieldContactCount;
    Vec3f faultOrigin, foothold;
    u32 footholdFrame;
    u8 footholdAlly;
    bool faultPending, perfectBrace, moltenCounter;
    u8 reactionHealth[MaxStrikeTargets];
    u8 moltenHitSlot; // Zero, or one plus the accepted strike index.
    MendedSwordContact mendedContact;
    u32 mendedCopy;
    MendedPhase mendedPhase;
};

Darunia* companion = nullptr;
s16 actorId = -1;
bool lastSlagSpent;
bool rookSpent;
constexpr u32 TradeWindow = 60;
constexpr int HammerbeatTicks = 8;
constexpr s16 SlagRadius = 48;
ColliderCylinderInit hammerInit = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_HAMMER_SWING, 0, 0 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 25, 44, 12, { 0, 0, 0 } },
};

constexpr u8 OwnHammer = 1;
constexpr u8 OtherHit = 2;

ForgeContact* ForgeTarget(Darunia& d, Actor* target, u32 frame, bool create) {
    ForgeContact* available = nullptr;
    for (auto& contact : d.forge) {
        if (contact.target == target) {
            if (contact.frame != frame) {
                contact.frame = frame;
                contact.guard = contact.damage = 0;
                contact.dropped = contact.alreadyStunned = false;
                contact.priorHealth = 0;
                contact.attacker = nullptr;
                contact.followUp = contact.paid = false;
            }
            return &contact;
        }
        if (!available && (!contact.target || (!contact.opened && !contact.split && contact.frame != frame))) {
            available = &contact;
        }
    }
    if (!create || !available) return nullptr;
    *available = {};
    available->target = target;
    available->frame = frame;
    return available;
}

bool ForgeActive(PlayState* play, Darunia& d, Actor* target) {
    return d.forgeCopy && !d.body.down && Tesseract_FieldActive(play) && !Tesseract_TrialRunning() &&
           Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) && d.actor.room == play->roomCtx.curRoom.num &&
           Tesseract_FieldCanTarget(play, target);
}

u8 ForgeSource(PlayState* play, Darunia& d, const Collider* attack, const ColliderInfo* element) {
    if (attack != &d.hammer.base || attack->actor != &d.actor || element != &d.hammer.info || !d.pendingHit ||
        element->toucher.dmgFlags != DMG_HAMMER_SWING || !(attack->atFlags & AT_TYPE_PLAYER)) return OtherHit;
    const auto& ctx = play->colChkCtx;
    for (s32 i = 0; i < ctx.colATCount; ++i) {
        if (ctx.colAT[i] == attack) return OwnHammer;
    }
    return OtherHit;
}

bool LivingHammerOwner(PlayState* play, const Darunia& d) {
    TesseractFighterSheet sheet{};
    return Tesseract_FieldActive(play) && !Tesseract_TrialRunning() && d.actor.update &&
           !d.body.down && d.actor.room == play->roomCtx.curRoom.num && Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) &&
           Tesseract_GetFighterSheet(TESS_RECRUIT_DARUNIA, &sheet) && sheet.currentHp > 0;
}

u8 AdvanceForgeRhythm(PlayState* play, Darunia& d, ForgeRhythmStep step) {
    if (!d.forgeCopy || d.forgeCopy != TesseractGear::WornForgeRhythmCopy() || !LivingHammerOwner(play, d)) {
        return 0;
    }
    auto& rhythm = d.rhythm;
    const u32 frame = play->gameplayFrames;
    if (rhythm.copy != d.forgeCopy || frame - rhythm.frame > ForgeRhythmWindow) {
        rhythm.copy = d.forgeCopy;
        rhythm.frame = frame;
        rhythm.stacks = 0;
        rhythm.last = step;
    } else if (rhythm.last != step) {
        rhythm.frame = frame;
        rhythm.last = step;
        rhythm.stacks = std::min<u8>(rhythm.stacks + 1, ForgeRhythmMaxStacks);
    }
    return rhythm.stacks * ForgeRhythmStepTicks;
}

u8 ForgeRhythmGuardBreak(PlayState* play, Darunia& d, Actor* foe) {
    if (d.burst || (d.action != TESS_ACTION_SIGNATURE && d.action != TESS_ACTION_PERSONAL &&
                    d.action != TESS_ACTION_MASTERY && d.action != TESS_ACTION_L100)) return 0;
    const auto* contact = ForgeTarget(d, foe, play->gameplayFrames, false);
    if (!contact || contact->guard != OwnHammer || (contact->damage & OtherHit)) return 0;
    return AdvanceForgeRhythm(play, d, ForgeRhythmStep::GuardBreak);
}

void HammerStagger(PlayState* play, Darunia& d, Actor* target, bool guard) {
    if (!d.staggerCopy || d.staggerCopy != d.forgeCopy || !ForgeActive(play, d, target) ||
        !target->colChkInfo.health || !LivingHammerOwner(play, d)) return;
    const auto* hit = ForgeTarget(d, target, play->gameplayFrames, false);
    if (!hit || (!guard && hit->alreadyStunned) || (hit->damage & OtherHit) || (hit->guard & OtherHit)) return;
    if (guard) {
        if (hit->guard != OwnHammer) return;
    } else if (hit->damage != OwnHammer || target->colChkInfo.health >= hit->priorHealth) {
        return;
    }

    if (d.staggerCopy == TesseractGear::WornHammerbeatCopy()) {
        d.nextRecovery = d.staggerCopy;
    } else if (!lastSlagSpent && d.slag.copy == d.staggerCopy && d.slag.copy == TesseractGear::WornLastSlagCopy()) {
        lastSlagSpent = true;
        d.slag.queued = true;
    }
}

void ForgeBreak(PlayState* play, Darunia& d, Actor* target, bool fresh = true) {
    if (!ForgeActive(play, d, target)) return;
    auto* contact = ForgeTarget(d, target, play->gameplayFrames, false);
    if (!contact || contact->guard != OwnHammer) return;
    if (d.staggerCopy) return; // Keep the receipt until the enemy's reaction is known.
    contact->guard = 0;
    if (d.forgeCopy == TesseractGear::WornOpeningCutCopy()) {
        contact->opened = true;
        contact->ready = false;
    } else if (d.forgeCopy == TesseractGear::WornHammersongCopy()) {
        Tesseract_HammersongBreak(play, d.actor);
    } else if (fresh && d.forgeCopy == TesseractGear::WornSplitGuardCopy() && LivingHammerOwner(play, d) &&
               !(contact->damage & OtherHit)) {
        // A single mark on this enemy, even if two shield elements broke together.
        contact->split = true;
        contact->breakFrame = play->gameplayFrames;
    }
}

bool IronRepriseReady(PlayState* play, const Darunia& d) {
    return d.reprise.copy && play->gameplayFrames - d.reprise.frame < TesseractGear::IronRepriseWindow &&
           d.reprise.copy == TesseractGear::WornIronRepriseCopy() && LivingHammerOwner(play, d);
}

void StopSwing(Darunia& darunia) {
    darunia.reprise.swing = RepriseSwing::None;
    darunia.rhythm.counterTarget = nullptr;
    for (auto& trade : darunia.trades) trade.swinging = false;
    darunia.mail.impact = 0;
    darunia.quickRecovery = false;
    if (darunia.swinging) {
        Animation_MorphToLoop(&darunia.skeleton, (AnimationHeader*)gDaruniaIdleAnim, -2.0f);
        darunia.swinging = false;
    }
    darunia.pendingHit = false;
    darunia.wave = Wave::None;
    darunia.shockwavePending = false;
    darunia.faultPending = false;
    darunia.moltenCounter = false;
    darunia.moltenHitSlot = 0;
    darunia.shieldContactCount = 0;
}

void ClearBrace(Darunia& darunia) {
    darunia.spark.worn = darunia.spark.guard = 0;
    darunia.rookBraceCopy = 0;
    darunia.braceTicks = darunia.cityWallBraceBonus = darunia.counterTicks = 0;
    darunia.braceTarget = darunia.counterTarget = nullptr;
    darunia.perfectBrace = false;
}

bool KeepSplitGuard(PlayState* play, const Darunia& d) {
    return d.forgeCopy && play && play == gPlayState && !play->transitionTrigger && !play->transitionMode &&
           !play->roomCtx.status && play->roomCtx.curRoom.num == d.actor.room && gSaveContext.health > 0 &&
           !Tesseract_TrialRunning() && !d.body.down && d.forgeCopy == TesseractGear::WornSplitGuardCopy() &&
           Tesseract_SplitGuardFighterLive(play, &d.actor);
}

void Suspend(Darunia& darunia) {
    darunia.plantedCopy = 0;
    // A pause alone need not erase an unused grant. Unequipping and party changes still clear it.
    const bool paused = gPlayState && gPlayState->pauseCtx.state && !Tesseract_TrialRunning() &&
                        !darunia.body.down && gPlayState->roomCtx.curRoom.num == darunia.actor.room;
    const u32 recovery = paused ? darunia.nextRecovery : 0;
    const u32 slag = paused && !lastSlagSpent ? darunia.slag.copy : 0;
    const auto reprise = paused ? darunia.reprise : IronReprise{};
    if (!paused || darunia.mendedPhase == MendedPhase::Bypassed) TesseractGear::ClearMendedShield();
    if (!paused || gPlayState->roomCtx.status || gPlayState->transitionTrigger || gPlayState->transitionMode ||
        gSaveContext.health <= 0) {
        darunia.mail = {};
        darunia.spark = {};
        TesseractGear::ClearRooksTrade();
    }
    // A menu or a Lead spell can temporarily suspend Darunia without ending the fight.
    if (!KeepSplitGuard(gPlayState, darunia)) TesseractGear::ClearForgeBreak();
    darunia.nextRecovery = recovery;
    darunia.slag.copy = slag;
    darunia.reprise = reprise;
    darunia.body.thirdBeatStagger = 0;
    StopSwing(darunia);
    ClearBrace(darunia);
    darunia.target = nullptr;
    darunia.opening = nullptr;
    darunia.feedbackTicks = 0;
    darunia.walking = false;
    darunia.travelStep = darunia.strideWeight = darunia.rollTuck = 0.0f;
    darunia.rollAngle = 0;
    darunia.uncurling = false;
    darunia.label = nullptr;
    darunia.burst = false;
    darunia.struckCount = 0;
    darunia.footholdAlly = TESS_RECRUIT_NONE;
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

EnTest* Stalfos(Actor* foe) {
    return foe && foe->id == ACTOR_EN_TEST ? reinterpret_cast<EnTest*>(foe) : nullptr;
}

bool ThreateningSlash(PlayState* play, Darunia& darunia, Actor* foe) {
    auto* stalfos = Stalfos(foe);
    if (!stalfos || stalfos->actionFunc != EnTest_SlashDown ||
        (stalfos->skelAnime.curFrame >= 7.0f && !stalfos->meleeWeaponState) || !ClearSwing(play, darunia, foe) ||
        std::fabs(foe->world.pos.y - darunia.actor.world.pos.y) > 24.0f || foe->freezeTimer) {
        return false;
    }
    const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(foe, &darunia.actor) - foe->shape.rot.y);
    return std::abs(static_cast<int>(angle)) < 0x3000;
}

bool HeavyCheckThreat(PlayState* play, Darunia& darunia, Actor* foe) {
    if (!ThreateningSlash(play, darunia, foe)) return false;
    const auto* stalfos = Stalfos(foe);
    return stalfos->skelAnime.curFrame < 7.0f || stalfos->meleeWeaponState > 0;
}

bool BracedContact(PlayState* play, Darunia& darunia) {
    const auto& body = darunia.body.collider;
    if (!darunia.braceTicks || !(body.base.acFlags & AC_HIT) || !darunia.actor.colChkInfo.damage ||
        !darunia.braceTarget || body.base.ac != darunia.braceTarget ||
        !Tesseract_FieldCanTarget(play, darunia.braceTarget)) {
        return false;
    }
    const auto* stalfos = Stalfos(darunia.braceTarget);
    return stalfos && body.info.acHit == &stalfos->swordCollider.base &&
           body.info.acHitInfo == &stalfos->swordCollider.info && body.info.acHitInfo->toucher.damage >= 16;
}

bool MendedSwordPaid(PlayState* play, const Darunia& d) {
    const auto& body = d.body.collider;
    const auto& contact = d.mendedContact;
    return contact.source && contact.source == body.base.ac && contact.frame == play->gameplayFrames &&
           contact.damage == d.actor.colChkInfo.damage && LivingHammerOwner(play, d);
}

void AdvanceMendedShield(Darunia& d, s16 braceBefore, bool braced) {
    if (d.mendedPhase == MendedPhase::Bypassed) {
        if (braced || !braceBefore || !d.body.recovery || !d.body.stagger) {
            d.mendedCopy = 0;
            d.mendedPhase = MendedPhase::None;
        } else if (!d.braceTicks) {
            d.mendedPhase = MendedPhase::Recovering;
        }
    } else if (d.mendedPhase == MendedPhase::Recovering && !d.body.recovery && !d.body.stagger) {
        d.mendedPhase = MendedPhase::Ready;
    }
}

bool StillPlanted(const Darunia& d) {
    const auto& p = d.actor.world.pos;
    return p.x == d.planted.x && p.y == d.planted.y && p.z == d.planted.z;
}

// NPC movement finishes before the enemy sets up its attack. A turn or raising Brace in place is fine.
void TrackFooting(PlayState* play, Darunia& d) {
    const u32 copy = Tesseract_TrialRunning() ? 0 : TesseractGear::WornSlowAndSureCopy();
    if (copy && (copy != d.plantedCopy || d.plantedFrame + 1 != play->gameplayFrames ||
                 d.walking || !StillPlanted(d))) {
        d.plantedSince = play->gameplayFrames;
        d.planted = d.actor.world.pos;
    }
    d.plantedCopy = copy;
    d.plantedFrame = play->gameplayFrames;
}

// BracedContact has matched Darunia's sole body receiver to this exact Stalfos sword and element.
// The previous update registered AT. The current collision resolves before either actor moves again.
bool HeldThroughTell(PlayState* play, Darunia& d) {
    if (!d.plantedCopy || d.plantedFrame + 1 != play->gameplayFrames ||
        d.plantedCopy != TesseractGear::WornSlowAndSureCopy() || Tesseract_TrialRunning()) return false;
    const auto& enemy = *Stalfos(d.braceTarget);
    return enemy.swordATFrame == d.plantedFrame && enemy.swordTellFrame != enemy.swordATFrame &&
           d.plantedFrame - enemy.swordTellFrame <= d.plantedFrame - d.plantedSince;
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
    const Vec3f previous = pos;
    Vec3f next = { pos.x + Math_SinS(yaw) * speed, pos.y, pos.z + Math_CosS(yaw) * speed };
    if (!Tesseract_PilotStep(play, darunia.actor, next)) {
        return false;
    }
    Math_SmoothStepToS(&darunia.actor.shape.rot.y, yaw, 2, 0x2000, 0x80);
    darunia.travelStep = std::hypot(pos.x - previous.x, pos.z - previous.z);
    return true;
}

void UpdateTravelPose(Darunia& darunia, bool canRoll) {
    const float step = darunia.walking ? darunia.travelStep : 0.0f;
    const float stride = std::min(step / 3.5f, 1.0f);
    darunia.strideWeight += std::clamp(stride - darunia.strideWeight, -0.25f, 0.3f);
    // Phase follows accepted floor steps. A blocked step or a formation snap cannot spin the model.
    darunia.stride += static_cast<u16>(std::min(step, 8.0f) * (65536.0f / StrideDistance));
    if (!canRoll) {
        darunia.rollTuck = 0.0f;
        darunia.rollAngle = 0;
        darunia.uncurling = false;
        return;
    }

    const bool fast = step >= (darunia.rollTuck > 0.0f && !darunia.uncurling ? 4.75f : 5.25f);
    darunia.uncurling = !fast && darunia.rollTuck > 0.0f;
    darunia.rollTuck = std::clamp(darunia.rollTuck + (fast ? 0.25f : -0.25f), 0.0f, 1.0f);
    if (darunia.rollTuck == 1.0f) {
        darunia.rollAngle += static_cast<u16>(step * (32768.0f / (M_PI * RollRadius)));
    } else {
        darunia.rollAngle = 0;
    }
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
    if (darunia.megaton && &foe == darunia.target && darunia.wave != Wave::Shockwave) {
        darunia.waveOrigin = foe.world.pos;
        darunia.shockwavePending = true;
    }
}

void ResolveHit(PlayState* play, Darunia& darunia) {
    if (!darunia.pendingHit) return;
    darunia.pendingHit = false;
    if (darunia.reprise.swing == RepriseSwing::Released &&
        ((darunia.hammer.base.atFlags & (AT_HIT | AT_BOUNCED)) || darunia.shieldContactCount)) {
        darunia.reprise.swing = RepriseSwing::Contact;
    }
    bool shield = false;
    const bool blocked = darunia.shieldContactCount != 0;
    for (u8 i = 0; i < darunia.shieldContactCount; ++i) {
        Actor* foe = darunia.shieldContacts[i];
        if (!Tesseract_FieldCanTarget(play, foe)) continue;
        if (Tesseract_IsTrialTarget(foe)) {
            if (darunia.action == TESS_ACTION_SIGNATURE) {
                Tesseract_TrialEvent(TESS_RECRUIT_DARUNIA, TESS_TRIAL_GUARD_BREAK, foe);
                shield = true;
            }
        } else if (auto* stalfos = Stalfos(foe); stalfos && darunia.wave != Wave::Shockwave &&
                   darunia.action != TESS_ACTION_L40 && darunia.action != TESS_ACTION_L55 && darunia.action != TESS_ACTION_L70) {
            const bool fresh = stalfos->actionFunc != EnTest_Stunned && !foe->freezeTimer;
            stalfos->lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
            EnTest_SetupStunned(stalfos);
            const bool strong = darunia.burst || darunia.megaton || Tesseract_FullPower(TESS_RECRUIT_DARUNIA);
            const bool guardbreakers = !darunia.burst && !Tesseract_TrialRunning() &&
                TesseractGear::EquippedMagicPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::MagicPrefix::Guardbreakers);
            const u8 rhythm = fresh ? ForgeRhythmGuardBreak(play, darunia, foe) : 0;
            stalfos->actor.colorFilterTimer = (strong ? StrongGuardBreakTicks : GuardBreakTicks) +
                                             (guardbreakers ? GuardbreakersStagger : 0) + rhythm;
            darunia.opening = foe;
            if (fresh) HammerStagger(play, darunia, foe, true);
            ForgeBreak(play, darunia, foe, fresh);
            Tesseract_CompanionSawGuardBreak(play, foe);
            CreditStrike(play, darunia, foe, TESS_OUTCOME_INTERRUPT, false);
            QueueShockwave(darunia, *foe);
            if (darunia.wave == Wave::Forward && !Tesseract_TrialRunning() &&
                EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MountainFault) &&
                Tesseract_UseEncounterArtifact(TESS_RECRUIT_DARUNIA)) {
                darunia.faultOrigin = foe->world.pos;
                darunia.faultPending = true;
            }
            shield = true;
        }
        if (darunia.struckCount < MaxStrikeTargets) {
            darunia.struck[darunia.struckCount] = foe;
            darunia.hitEffects[darunia.struckCount] = HitEffect::None;
            darunia.hitStagger[darunia.struckCount++] = 0;
        }
    }
    darunia.shieldContactCount = 0;
    if (!shield && !(darunia.hammer.base.atFlags & AT_HIT)) return;
    const bool molten = darunia.footholdAlly && play->gameplayFrames - darunia.footholdFrame <= 1;
    darunia.hitLabel = shield ? "Darunia: Guard broken!" : molten ? "Darunia: Molten Step" :
                       blocked ? "Darunia: Hammer blocked" : "Darunia: Hammer hit";
    darunia.feedbackTicks = 19;
    Audio_PlayActorSound2(&darunia.actor, NA_SE_IT_HAMMER_HIT);
}

void SubmitHammer(PlayState* play, Darunia& darunia, const Vec3f& pos, s16 radius) {
    darunia.hammer.dim.pos = { static_cast<s16>(pos.x), static_cast<s16>(pos.y), static_cast<s16>(pos.z) };
    darunia.hammer.dim.radius = radius;
    darunia.pendingHit = CollisionCheck_SetAT(play, &play->colChkCtx, &darunia.hammer.base) >= 0;
    if (darunia.pendingHit && darunia.reprise.swing == RepriseSwing::Ready) {
        darunia.reprise.swing = RepriseSwing::Released;
    }
}

void StepWave(PlayState* play, Darunia& d) {
    const int steps = d.wave == Wave::Fault ? 3 : d.burst || d.action == TESS_ACTION_L100 ? 6 : 2;
    if (d.waveStep >= steps || (d.wave == Wave::Fault &&
        !EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MountainFault))) {
        d.wave = Wave::None;
        return;
    }
    Vec3f next = d.waveOrigin;
    next.x += Math_SinS(d.waveYaw) * 28.0f;
    next.z += Math_CosS(d.waveYaw) * 28.0f;
    CollisionPoly* poly;
    s32 bg;
    Vec3f from = d.waveOrigin;
    from.y += 18;
    next.y += 18;
    if (!ClearLine(play, from, next)) {
        d.wave = Wave::None;
        return;
    }
    next.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &next);
    if (!poly || std::fabs(next.y - d.waveOrigin.y) > 18) {
        d.wave = Wave::None;
        return;
    }
    d.waveOrigin = next;
    ++d.waveStep;
    SubmitHammer(play, d, next, 28);
    Actor_SpawnFloorDustRing(play, &d.actor, &next, 20, 5, 2.0f, 180, 18, false);
}

void ExcludeFromSlag(Darunia& d, Actor* target) {
    auto& pulse = d.slag;
    if (!d.staggerCopy || (lastSlagSpent && !pulse.queued) || pulse.count >= ARRAY_COUNT(pulse.excluded)) return;
    auto* end = pulse.excluded + pulse.count;
    if (std::find(pulse.excluded, end, target) == end) pulse.excluded[pulse.count++] = target;
}

void ReleaseSlag(PlayState* play, Darunia& d) {
    auto& pulse = d.slag;
    if (!pulse.queued || d.swinging) return;
    pulse.queued = false;
    if (!pulse.copy || pulse.copy != TesseractGear::WornLastSlagCopy() || !LivingHammerOwner(play, d)) return;
    pulse.center = d.actor.world.pos;
    pulse.frame = play->gameplayFrames;
    Collider_UpdateCylinder(&d.actor, &d.pulse);
    pulse.registered = CollisionCheck_SetAT(play, &play->colChkCtx, &d.pulse.base) >= 0;
    if (pulse.registered) {
        // PilotStep updates world.pos, not actor.floorHeight. Draw the ring at the actual feet.
        for (s32 i = 0; i < 8; ++i) {
            const s16 yaw = static_cast<s16>(i * 0x2000);
            Vec3f velocity{ Math_SinS(yaw) * 2.0f, 0.5f, Math_CosS(yaw) * 2.0f };
            Vec3f pos{ pulse.center.x + velocity.x * 14.0f, pulse.center.y + 2.0f,
                       pulse.center.z + velocity.z * 14.0f };
            Vec3f accel{ 0.0f, 0.1f, 0.0f };
            func_8002865C(play, &pos, &velocity, &accel, 180, 18);
        }
    }
}

bool SlagAllowsHit(PlayState* play, Darunia& d, Actor* foe) {
    const auto& pulse = d.slag;
    if (!pulse.registered || play->gameplayFrames - pulse.frame != 1 || pulse.count >= ARRAY_COUNT(pulse.excluded) ||
        !pulse.copy || pulse.copy != TesseractGear::WornLastSlagCopy() || !LivingHammerOwner(play, d) ||
        !Tesseract_FieldCanTarget(play, foe) ||
        foe->category != ACTORCAT_ENEMY || !foe->colChkInfo.health ||
        std::find(pulse.excluded, pulse.excluded + pulse.count, foe) != pulse.excluded + pulse.count) return false;
    Vec3f center = pulse.center;
    Vec3f to = foe->world.pos;
    if (std::fabs(center.y - to.y) > 18.0f || Math_Vec3f_DistXZ(&center, &to) > SlagRadius) return false;
    center.y += 18.0f;
    to.y += 18.0f;
    return ClearLine(play, center, to) && ClearLine(play, center, foe->focus.pos);
}

void StartSwing(PlayState* play, Darunia& d, bool burst) {
    ReleaseSlag(play, d); // A final line hit can resolve after the NPC's update.
    const u32 beat = Tesseract_TrialRunning() ? 0 : TesseractGear::WornHammerbeatCopy();
    d.staggerCopy = beat;
    if (!beat && !Tesseract_TrialRunning()) d.staggerCopy = TesseractGear::WornLastSlagCopy();
    if (!lastSlagSpent) d.slag.count = 0;
    // Spend only on a distinct committed hammer swing. Brace never enters this path.
    d.quickRecovery = beat && d.nextRecovery == beat;
    d.nextRecovery = 0;
    u32 copy = Tesseract_TrialRunning() ? 0 : TesseractGear::WornOpeningCutCopy();
    if (!copy && !Tesseract_TrialRunning()) copy = TesseractGear::WornHammersongCopy();
    if (!copy && !Tesseract_TrialRunning()) copy = TesseractGear::WornSplitGuardCopy();
    if (!copy) copy = d.staggerCopy;
    const u32 rhythm = !burst && !Tesseract_TrialRunning() ? TesseractGear::WornForgeRhythmCopy() : 0;
    if (!copy) copy = rhythm;
    d.rhythm.counterTarget = rhythm && copy == rhythm && d.action == TESS_ACTION_L70 &&
                             d.counterTicks && d.target == d.counterTarget ? d.target : nullptr;
    for (auto& contact : d.forge) {
        if (contact.split && copy && copy == d.forgeCopy) continue;
        if (contact.opened && copy && copy == d.forgeCopy) contact.ready = true;
        else contact = {};
    }
    d.forgeCopy = copy;
    d.actor.shape.rot.y = Actor_WorldYawTowardPoint(&d.actor, &d.target->world.pos);
    d.waveYaw = d.actor.shape.rot.y;
    d.burst = burst;
    d.reprise.swing =
        !burst && d.action != TESS_ACTION_BASIC && IronRepriseReady(play, d) ? RepriseSwing::Ready : RepriseSwing::None;
    d.wave = Wave::None;
    d.shockwavePending = d.credited = d.steadied = false;
    d.struckCount = 0;
    d.moltenHitSlot = 0;
    d.megaton = !burst && !Tesseract_TrialRunning() &&
                (d.action == TESS_ACTION_SIGNATURE || d.action == TESS_ACTION_PERSONAL || d.action == TESS_ACTION_MASTERY) &&
                Tesseract_CanUseTechnique(TESS_RECRUIT_DARUNIA, TESS_ACTION_PERSONAL);
    const bool reaction = d.action == TESS_ACTION_L55 || d.action == TESS_ACTION_L70;
    d.moltenCounter = d.action == TESS_ACTION_L70 && d.perfectBrace && d.target == d.counterTarget &&
                      !Tesseract_TrialRunning() && EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MoltenStep);
    if (d.action == TESS_ACTION_L70) {
        for (auto& trade : d.trades) {
            if (trade.braced && !burst && d.counterTicks && d.target == d.counterTarget && d.target == trade.foe &&
                trade.copy == TesseractGear::WornRooksTradeCopy() && LivingHammerOwner(play, d)) {
                trade.swinging = true;
            }
            trade.braced = false;
        }
        // Commit before releasing the hammer. Cancelling, missing or striking a shield spends it.
        if (d.mail.ready && !burst && d.counterTicks && d.target && d.target == d.counterTarget &&
            d.mail.ready == TesseractGear::WornTremorMailCopy() && LivingHammerOwner(play, d)) {
            d.mail.impact = d.mail.ready;
            d.mail.ready = 0;
        }
        ClearBrace(d);
    }
    Animation_Change(&d.skeleton, (AnimationHeader*)gDaruniaHitLinkAnim, 1.5f,
                     reaction ? ReactionSwingStart : SwingStart, SwingRecovery, ANIMMODE_ONCE, -2.0f);
    d.swinging = true;
    d.walking = false;
    Audio_PlayActorSound2(&d.actor, NA_SE_IT_HAMMER_SWING);
}

void Swing(PlayState* play, Darunia& darunia) {
    if (darunia.wave == Wave::Arc || darunia.wave == Wave::Shockwave) darunia.wave = Wave::None;
    if (darunia.shockwavePending) {
        darunia.shockwavePending = false;
        darunia.wave = Wave::Shockwave;
        SubmitHammer(play, darunia, darunia.waveOrigin, 32);
        Actor_SpawnFloorDustRing(play, &darunia.actor, &darunia.waveOrigin, 25, 5, 2.0f, 180, 18, false);
    } else if (darunia.faultPending) {
        darunia.faultPending = false;
        darunia.wave = Wave::Fault;
        darunia.waveStep = 0;
        darunia.waveOrigin = darunia.faultOrigin;
    } else if (Animation_OnFrame(&darunia.skeleton, ImpactFrame)) {
        if (darunia.burst || darunia.action == TESS_ACTION_L100 || darunia.action == TESS_ACTION_PERSONAL ||
            darunia.action == TESS_ACTION_SIGNATURE || darunia.action == TESS_ACTION_MASTERY) {
            darunia.wave = Wave::Forward;
            darunia.waveStep = 0;
            darunia.waveOrigin = darunia.actor.world.pos;
        } else if (ClearSwing(play, darunia, darunia.target)) {
            const s16 yaw = Actor_WorldYawTowardPoint(&darunia.actor, &darunia.target->world.pos);
            Vec3f contact = darunia.actor.world.pos;
            contact.x += Math_SinS(yaw) * 35.0f;
            contact.z += Math_CosS(yaw) * 35.0f;
            if (darunia.action == TESS_ACTION_L10) {
                darunia.wave = Wave::Arc;
                darunia.waveYaw = yaw;
                Actor_SpawnFloorDustRing(play, &darunia.actor, &contact, 20, 5, 2.0f, 180, 18, false);
            }
            SubmitHammer(play, darunia, contact, darunia.wave == Wave::Arc ? 42 : 25);
        }
    }
    if (darunia.wave == Wave::Forward || darunia.wave == Wave::Fault) StepWave(play, darunia);
    if (darunia.skeleton.curFrame == darunia.skeleton.endFrame && darunia.wave == Wave::None && !darunia.pendingHit) {
        int saved = darunia.quickRecovery && darunia.staggerCopy &&
                    darunia.staggerCopy == TesseractGear::WornHammerbeatCopy() &&
                    LivingHammerOwner(play, darunia) ? HammerbeatTicks : 0;
        if (darunia.reprise.swing == RepriseSwing::Released && IronRepriseReady(play, darunia)) {
            darunia.reprise = {};
            saved = TesseractGear::IronRepriseTicks;
        }
        darunia.cooldown = static_cast<s16>(37 - saved);
        if (darunia.action != TESS_ACTION_BASIC) {
            darunia.signatureCooldown = static_cast<s16>(TechniqueCooldown - saved);
        }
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
    if (darunia.plantedCopy && !StillPlanted(darunia)) darunia.plantedCopy = 0;
    if (darunia.mail.ready || darunia.mail.impact) {
        const u32 copy = TesseractGear::WornTremorMailCopy();
        if (Tesseract_TrialRunning() || (darunia.mail.ready && darunia.mail.ready != copy) ||
            (darunia.mail.impact && darunia.mail.impact != copy)) darunia.mail = {};
    }
    auto& spark = darunia.spark;
    if (spark.missile) {
        if (spark.frame == play->gameplayFrames && spark.missile->actor && spark.missile->actor->update) {
            Tesseract_StopGuardProjectile(spark.missile);
        }
        spark.missile = nullptr;
    }
    if (darunia.mendedCopy && (darunia.mendedCopy != TesseractGear::WornMendedShieldCopy() ||
                              !LivingHammerOwner(play, darunia))) TesseractGear::ClearMendedShield();
    const s16 braceBefore = darunia.braceTicks;
    const bool braced = BracedContact(play, darunia);
    const s16 ordinaryBraceTicks = darunia.braceTicks - darunia.cityWallBraceBonus;
    const bool perfectBrace = braced && ordinaryBraceTicks >= BraceTicks - 8;
    const int chipResistance = perfectBrace && !Tesseract_TrialRunning() ?
        TesseractGear::SuffixBonus(TESS_RECRUIT_DARUNIA, TesseractGear::UncommonSuffix::SturdySole) : 0;
    const bool slowAndSure = braced && ordinaryBraceTicks > 0 && HeldThroughTell(play, darunia);
    if (!Tesseract_UpdatePartyBody(play, *actor, darunia.body, TESS_RECRUIT_DARUNIA, braced, chipResistance,
                                   slowAndSure)) {
        Suspend(darunia);
        darunia.label = "Darunia: Downed";
        actor->draw = nullptr;
        actor->isDrawn = false;
        return;
    }
    actor->draw = Draw;
    if (darunia.counterTicks && !--darunia.counterTicks) darunia.counterTarget = nullptr;
    if (braced) {
        darunia.perfectBrace = perfectBrace;
        darunia.counterTarget = darunia.braceTarget;
        darunia.counterTicks = CounterTicks;
        darunia.braceTicks = 0;
        darunia.hitLabel = "Darunia: Brace held!";
        darunia.feedbackTicks = 19;
    } else if (darunia.braceTicks) {
        --darunia.braceTicks;
    }
    AdvanceMendedShield(darunia, braceBefore, braced);
    if (!darunia.braceTicks) {
        darunia.cityWallBraceBonus = 0;
        darunia.braceTarget = nullptr;
        spark.worn = spark.guard = 0;
        darunia.rookBraceCopy = 0;
    }
    if (darunia.signatureCooldown) --darunia.signatureCooldown;
    ResolveHit(play, darunia);
    const bool staggered = darunia.body.thirdBeatStagger != 0;
    if (staggered) {
        --darunia.body.thirdBeatStagger;
        if (darunia.braceTicks) {
            darunia.braceTicks = darunia.cityWallBraceBonus = 0;
            darunia.braceTarget = nullptr;
        }
        // A released wave continues; an unreleased hammer swing cannot resume afterward.
        const bool released = darunia.wave != Wave::None || darunia.shockwavePending || darunia.faultPending ||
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
    darunia.travelStep = 0.0f;
    if (darunia.cooldown > 0) {
        --darunia.cooldown;
    }
    if (darunia.swinging && darunia.wave == Wave::None && !darunia.shockwavePending && !darunia.faultPending &&
        !darunia.burst &&
        !Tesseract_FieldCanTarget(play, darunia.target)) {
        StopSwing(darunia);
    }
    if (darunia.swinging) {
        Swing(play, darunia);
    } else if (!staggered && !darunia.braceTicks &&
               !Tesseract_TrialNeeds(TESS_RECRUIT_DARUNIA, TESS_TRIAL_RECOVERY)) {
        darunia.target = Tesseract_SelectPartyTarget(play, *actor, TESS_RECRUIT_DARUNIA,
                                                      darunia.action, !darunia.signatureCooldown);
        if (darunia.target && Tesseract_IsBurstAction(darunia.action)) {
            if (Tesseract_TrySpendPower(TESS_RECRUIT_DARUNIA)) {
                darunia.walking = false;
                darunia.action = TESS_ACTION_SIGNATURE;
                StartSwing(play, darunia, true);
                Tesseract_CreatureBurstCommitted(play, TESS_RECRUIT_DARUNIA);
            }
        } else if (darunia.target) {
            darunia.walking = WalkToward(play, darunia, darunia.target->world.pos, 45.0f);
            if (darunia.cooldown == 0 && ClearSwing(play, darunia, darunia.target)) {
                if (darunia.action == TESS_ACTION_L25) {
                    darunia.actor.shape.rot.y = Actor_WorldYawTowardActor(actor, darunia.target);
                    darunia.walking = false;
                    darunia.braceTarget = darunia.target;
                    darunia.braceTicks = BraceTicks;
                    darunia.cityWallBraceBonus = 0;
                    if (LivingHammerOwner(play, darunia)) {
                        darunia.rookBraceCopy = TesseractGear::WornRooksTradeCopy();
                        spark.worn = TesseractGear::WornHeldSparkCopy();
                        spark.guard = spark.ready == spark.worn ? spark.ready : 0;
                        if (!darunia.burst && !darunia.rookBraceCopy && !spark.worn) {
                            darunia.cityWallBraceBonus = Tesseract_TakeCityWallGuard(play, TESS_RECRUIT_DARUNIA, *actor);
                            darunia.braceTicks += darunia.cityWallBraceBonus;
                        }
                    }
                    spark.ready = 0;
                    darunia.signatureCooldown = TechniqueCooldown;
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
                darunia.travelStep = 0.0f;
                darunia.rollTuck = 0.0f;
            }
        }
    }
    ReleaseSlag(play, darunia);
    if (darunia.feedbackTicks > 0) {
        --darunia.feedbackTicks;
        darunia.label = darunia.hitLabel;
    } else if (darunia.burst) {
        darunia.label = "Darunia: Fault Line";
    } else if (darunia.braceTicks) {
        darunia.label = "Darunia: Brace";
    } else if (darunia.swinging) {
        switch (darunia.action) {
            case TESS_ACTION_L10: darunia.label = "Darunia: Ground Slam"; break;
            case TESS_ACTION_L40: darunia.label = "Darunia: Guard Tremor"; break;
            case TESS_ACTION_L55: darunia.label = "Darunia: Heavy Check"; break;
            case TESS_ACTION_L70: darunia.label = "Darunia: Counter Slam"; break;
            default: darunia.label = darunia.megaton ? "Darunia: Megaton Strike" : "Darunia: Hammer strike"; break;
        }
    } else {
        darunia.label = darunia.target && darunia.walking ? "Darunia: Closing in" : nullptr;
    }
    UpdateTravelPose(darunia, !staggered && !darunia.target && !darunia.swinging && !darunia.braceTicks &&
                                  !Tesseract_TrialRunning());
    TrackFooting(play, darunia);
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
    Collider_InitCylinder(play, &darunia.pulse);
    Collider_SetCylinder(play, &darunia.pulse, actor, &hammerInit);
    darunia.pulse.dim.radius = SlagRadius;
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
    Collider_DestroyCylinder(play, &darunia.pulse);
    Collider_DestroyCylinder(play, &darunia.body.collider);
    ResourceMgr_UnregisterSkeleton(&darunia.skeleton);
    if (companion == &darunia) {
        companion = nullptr;
    }
}

constexpr int LeftShoulder = 10;
constexpr int RightShoulder = 13;
constexpr int LeftHand = LeftShoulder + 2;
constexpr int RightHand = RightShoulder + 2;
constexpr int Root = 1;
constexpr int LeftHip = 3;
constexpr int RightHip = 6;
constexpr int Chest = 9;
constexpr float KiteScale = 41.0f;

Vec3f GripAdd(Vec3f a, Vec3f b) {
    return { a.x + b.x, a.y + b.y, a.z + b.z };
}

Vec3f GripScale(Vec3f v, float scale) {
    return { v.x * scale, v.y * scale, v.z * scale };
}

Vec3f GripDifference(Vec3f a, Vec3f b) {
    return GripAdd(a, GripScale(b, -1.0f));
}

float GripDot(Vec3f a, Vec3f b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3f GripCross(Vec3f a, Vec3f b) {
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}

Vec3f GripDirection(Vec3f v) {
    const float length = std::sqrt(GripDot(v, v));
    return length > 0.001f ? GripScale(v, 1.0f / length) : Vec3f{ 0.0f, 0.0f, 1.0f };
}

struct GripAxes {
    Vec3f x, y, z;

    Vec3f Local(Vec3f direction) const {
        return { GripDot(x, direction), GripDot(y, direction), GripDot(z, direction) };
    }
};

GripAxes GripFrame(Vec3f x, Vec3f y) {
    x = GripDirection(x);
    const Vec3f z = GripDirection(GripCross(x, y));
    return { x, GripCross(z, x), z };
}

MtxF GripMatrix(GripAxes axes, Vec3f position = {}) {
    MtxF matrix{};
    matrix.xx = axes.x.x;
    matrix.yx = axes.x.y;
    matrix.zx = axes.x.z;
    matrix.xy = axes.y.x;
    matrix.yy = axes.y.y;
    matrix.zy = axes.y.z;
    matrix.xz = axes.z.x;
    matrix.yz = axes.z.y;
    matrix.zz = axes.z.z;
    matrix.xw = position.x;
    matrix.yw = position.y;
    matrix.zw = position.z;
    matrix.ww = 1.0f;
    return matrix;
}

Vec3s GripRotation(const GripAxes& parent, const GripAxes& desired) {
    MtxF relative = GripMatrix({ parent.Local(desired.x), parent.Local(desired.y), parent.Local(desired.z) });
    Vec3s rotation;
    Matrix_MtxFToZYXRotS(&relative, &rotation, false);
    return rotation;
}

struct DrawEquipment {
    const Darunia& darunia;
    MtxF base{};
    MtxF hammer{};
    MtxF shield{};
    Vec3s rootPosition{};
    Vec3s rootRotation{};
    Vec3s chestRotation{};
    Vec3s arms[6]{};
    float hammerScale = 0.0f;
    float rearHeel = 0.0f;
    bool forge = false;
    bool kite = false;
    bool hideEquipment = false;
};

void FitArm(DrawEquipment& draw, MtxF& chest, int shoulder, Vec3f palm, Vec3f handle) {
    const bool left = shoulder == LeftShoulder;
    void** skeleton = draw.darunia.skeleton.skeleton;
    const auto* shoulderLimb = static_cast<const StandardLimb*>(SEGMENTED_TO_VIRTUAL(skeleton[shoulder - 1]));
    const auto* elbowLimb = static_cast<const StandardLimb*>(SEGMENTED_TO_VIRTUAL(skeleton[shoulder]));
    const auto* wristLimb = static_cast<const StandardLimb*>(SEGMENTED_TO_VIRTUAL(skeleton[shoulder + 1]));
    Vec3f shoulderOffset{ static_cast<float>(shoulderLimb->jointPos.x), static_cast<float>(shoulderLimb->jointPos.y),
                          static_cast<float>(shoulderLimb->jointPos.z) };
    Vec3f origin;
    SkinMatrix_Vec3fMtxFMultXYZ(&chest, &shoulderOffset, &origin);
    const GripAxes chestAxes{ { chest.xx, chest.yx, chest.zx }, { chest.xy, chest.yy, chest.zy },
                              { chest.xz, chest.yz, chest.zz } };
    const Vec3f reach = GripDifference(palm, origin);
    const Vec3f handX = GripCross(handle, GripCross(reach, handle));
    const GripAxes hand = GripFrame(handX, handle);
    const Vec3f wrist = GripDifference(palm, GripAdd(GripScale(hand.x, 450.0f), GripScale(hand.y, -130.0f)));
    const Vec3f toWrist = GripDifference(wrist, origin);
    const Vec3f direction = GripDirection(toWrist);
    const float upperLength = elbowLimb->jointPos.x;
    const float forearmLength = wristLimb->jointPos.x;
    const float distance = std::clamp(std::sqrt(GripDot(toWrist, toWrist)),
                                      upperLength - forearmLength + 1.0f, upperLength + forearmLength - 1.0f);
    const float along = (upperLength * upperLength - forearmLength * forearmLength + distance * distance) /
                        (2.0f * distance);
    const Vec3f pole{ left ? 1.0f : -1.0f, -0.6f, -0.25f };
    const Vec3f bend = GripDirection(GripCross(direction, GripCross(pole, direction)));
    const Vec3f elbow = GripAdd(GripScale(direction, along),
                               GripScale(bend, std::sqrt(std::max(0.0f, upperLength * upperLength - along * along))));
    const GripAxes upper = GripFrame(elbow, bend);
    const GripAxes forearm = GripFrame(GripDifference(GripScale(direction, distance), elbow), bend);
    Vec3s* arm = draw.arms + (left ? 0 : 3);
    arm[0] = GripRotation(chestAxes, upper);
    arm[1] = GripRotation(upper, forearm);
    arm[2] = GripRotation(forearm, hand);
}

struct HammerPose {
    Vec3f hand;
    Vec3f shaft;
    Vec3f torso;
    float rearHeel;
};

HammerPose BlendHammer(HammerPose a, HammerPose b, float fraction) {
    const float weight = std::clamp(fraction, 0.0f, 1.0f);
    return { GripAdd(a.hand, GripScale(GripDifference(b.hand, a.hand), weight)),
             GripAdd(a.shaft, GripScale(GripDifference(b.shaft, a.shaft), weight)),
             GripAdd(a.torso, GripScale(GripDifference(b.torso, a.torso), weight)),
             a.rearHeel + (b.rearHeel - a.rearHeel) * weight };
}

HammerPose SwingPose(const Darunia& d, bool forge) {
    constexpr HammerPose ready{ { -950.0f, 3900.0f, 1900.0f }, { -0.55f, 0.73f, 0.38f }, {}, 0.0f };
    if (!d.swinging) return ready;

    constexpr float crestFrame = 26.0f;
    constexpr float driveFrame = 29.0f;
    constexpr float settleFrame = 35.0f;
    constexpr HammerPose crest{ { -1375.0f, 6500.0f, 1260.0f }, { -0.54f, 0.76f, -0.36f },
                                { -1550.0f, -2100.0f, 850.0f }, 480.0f };
    constexpr HammerPose drive{ { -1050.0f, 5150.0f, 2550.0f }, { -0.60f, 0.38f, 0.70f },
                                { -530.0f, -820.0f, 460.0f }, 780.0f };
    constexpr HammerPose impact{ { -700.0f, 3300.0f, 2700.0f }, { -0.31f, -0.76f, 0.57f },
                                 { 1880.0f, 2250.0f, -620.0f }, 1030.0f };
    constexpr HammerPose settle{ { -780.0f, 3460.0f, 2360.0f }, { -0.49f, -0.17f, 0.86f },
                                 { 920.0f, 900.0f, -240.0f }, -200.0f };
    // The quick reactions begin at 29. They use the same contact and heel settle.
    constexpr HammerPose reaction{ { -1330.0f, 5480.0f, 1540.0f }, { -0.66f, 0.65f, -0.37f },
                                   { -980.0f, -1050.0f, 480.0f }, 380.0f };
    const bool quick = d.action == TESS_ACTION_L55 || d.action == TESS_ACTION_L70;
    const float frame = d.skeleton.curFrame;
    const HammerPose raised = forge ? crest : BlendHammer(ready, crest, .82f);
    if (frame < crestFrame) {
        return BlendHammer(ready, raised, (frame - SwingStart) / (crestFrame - SwingStart));
    }
    if (frame < driveFrame) {
        return BlendHammer(raised, drive, (frame - crestFrame) / (driveFrame - crestFrame));
    }
    if (frame <= ImpactFrame) {
        return BlendHammer(quick ? reaction : drive, impact, (frame - driveFrame) / (ImpactFrame - driveFrame));
    }
    if (frame < settleFrame) {
        return BlendHammer(impact, settle, (frame - ImpactFrame) / (settleFrame - ImpactFrame));
    }
    return BlendHammer(settle, ready, (frame - settleFrame) / (SwingRecovery - settleFrame));
}

void FitEquipment(DrawEquipment& draw) {
    const auto& d = draw.darunia;
    const auto* main = TesseractGear::Worn(TESS_RECRUIT_DARUNIA, TESS_MAIN_HAND);
    const auto* off = TesseractGear::Worn(TESS_RECRUIT_DARUNIA, TESS_OFF_HAND);
    draw.forge = main && main->base == TESS_FORGE_HAMMER;
    // Worn can return the two-handed main item when queried for the off hand.
    draw.kite = !draw.forge && off && off->base == TESS_KITE_SHIELD;
    draw.hammerScale = draw.forge ? 55.0f : 43.0f;

    const HammerPose hammer = SwingPose(d, draw.forge);
    draw.rearHeel = hammer.rearHeel;
    draw.rootPosition = d.joints[0];
    draw.rootRotation = d.joints[Root];
    const float tuck = d.rollTuck;
    const float spring = d.uncurling ? tuck * (1.0f - tuck) * 2900.0f : 0.0f;
    draw.rootPosition.y += static_cast<s16>(spring - 1760.0f * tuck);
    draw.rootRotation.x += static_cast<s16>(0x1A00 * tuck);
    draw.hideEquipment = tuck >= 0.5f;
    if (!d.swinging && !d.braceTicks && tuck == 0.0f) {
        const s16 plant = static_cast<s16>(StrideSwing * d.strideWeight * Math_SinS(static_cast<s16>(d.stride)));
        draw.rootPosition.y -= static_cast<s16>((1.0f - Math_CosS(plant)) * 2100.0f);
    }
    draw.chestRotation = d.joints[Chest];
    // Apply the weight in body space. Fit the palms against the same chest rotation the skeleton draws.
    if (d.swinging || tuck > 0.0f) {
        MtxF nativeTorso;
        MtxF bodyWeight;
        MtxF weightedTorso;
        SkinMatrix_SetTranslateRotateZYX(&nativeTorso, draw.chestRotation.x, draw.chestRotation.y, draw.chestRotation.z,
                                        0.0f, 0.0f, 0.0f);
        SkinMatrix_SetTranslateRotateZYX(&bodyWeight, static_cast<s16>(hammer.torso.x + 0x1700 * tuck),
                                        static_cast<s16>(hammer.torso.y), static_cast<s16>(hammer.torso.z),
                                        0.0f, 0.0f, 0.0f);
        SkinMatrix_MtxFMtxFMult(&bodyWeight, &nativeTorso, &weightedTorso);
        Matrix_MtxFToZYXRotS(&weightedTorso, &draw.chestRotation, false);
    }
    if (draw.hideEquipment) return;
    MtxF root;
    MtxF torso;
    MtxF chest;
    SkinMatrix_SetTranslateRotateZYX(&root, draw.rootRotation.x, draw.rootRotation.y, draw.rootRotation.z,
                                    draw.rootPosition.x, draw.rootPosition.y, draw.rootPosition.z);
    SkinMatrix_SetTranslateRotateZYX(&torso, draw.chestRotation.x, draw.chestRotation.y, draw.chestRotation.z, 0.0f,
                                    0.0f, 0.0f);
    SkinMatrix_MtxFMtxFMult(&root, &torso, &chest);

    const Vec3f shaft = GripDirection(hammer.shaft);
    FitArm(draw, chest, RightShoulder, hammer.hand, shaft);
    if (draw.forge) {
        // Both palms fit distinct points on the same narrow shaft.
        FitArm(draw, chest, LeftShoulder, GripAdd(hammer.hand, GripScale(shaft, -18.0f * draw.hammerScale)),
               GripScale(shaft, -1.0f));
    } else if (draw.kite) {
        const bool braced = d.braceTicks > 0;
        const Vec3f palm = braced ? Vec3f{ 1200.0f, 4200.0f, 2500.0f } : Vec3f{ 2400.0f, 2950.0f, 1000.0f };
        const Vec3f up{ 0.0f, 1.0f, 0.0f };
        const Vec3f face = GripDirection(braced ? Vec3f{ 0.22f, 0.0f, 1.0f } : Vec3f{ 1.0f, 0.0f, 0.46f });
        // The stock Hylian shield faces +Z. Its back sits beside the support palm.
        FitArm(draw, chest, LeftShoulder, palm, up);
        draw.shield = GripMatrix({ GripCross(up, face), up, face }, GripAdd(palm, GripScale(face, 210.0f)));
    }

    // The stock pickup mesh has a diagonal shaft. Orient it using its shaft
    // and head axes, then bring the main grip station to the right palm.
    constexpr float diagonal = 0.577350269f;
    constexpr float halfDiagonal = 0.707106781f;
    const GripAxes model = GripFrame({ diagonal, diagonal, -diagonal }, { halfDiagonal, 0.0f, halfDiagonal });
    const GripAxes fitted = GripFrame(shaft, { 0.0f, 0.0f, 1.0f });
    const auto fitAxis = [&](Vec3f basis) {
        const Vec3f local = model.Local(basis);
        return GripAdd(GripScale(fitted.x, local.x),
                       GripAdd(GripScale(fitted.y, local.y), GripScale(fitted.z, local.z)));
    };
    draw.hammer = GripMatrix({ fitAxis({ 1.0f, 0.0f, 0.0f }), fitAxis({ 0.0f, 1.0f, 0.0f }),
                               fitAxis({ 0.0f, 0.0f, 1.0f }) },
                             GripAdd(hammer.hand, GripScale(shaft, 23.0f * draw.hammerScale)));
}

s32 DrawPose(PlayState*, s32 limb, Gfx**, Vec3f* pos, Vec3s* rot, void* arg, Gfx**) {
    const auto& draw = *static_cast<DrawEquipment*>(arg);
    const auto& d = draw.darunia;
    if (limb == Root) {
        *pos = { static_cast<float>(draw.rootPosition.x), static_cast<float>(draw.rootPosition.y),
                 static_cast<float>(draw.rootPosition.z) };
        *rot = draw.rootRotation;
    } else if (limb == Chest) {
        *rot = draw.chestRotation;
    } else if (limb >= LeftHip && limb <= RightHip + 2) {
        const bool left = limb < RightHip;
        const int joint = limb - (left ? LeftHip : RightHip);
        if (d.rollTuck > 0.0f) {
            constexpr int fold[] = { -0x2100, 0x3300, -0x1000 };
            rot->z += static_cast<s16>(fold[joint] * d.rollTuck);
        } else if (d.swinging) {
            if (!left && joint == 2) rot->z += static_cast<s16>(draw.rearHeel);
        } else if (!d.braceTicks && d.strideWeight > 0.0f) {
            const s16 phase = static_cast<s16>(d.stride + (left ? 0 : 0x8000));
            const float swing = Math_SinS(phase);
            const float lift = std::max(0.0f, Math_CosS(phase));
            const float angle[] = { -StrideSwing * swing, 0x0B00 * lift, 0x1100 * swing - 0x0900 * lift };
            rot->z += static_cast<s16>(angle[joint] * d.strideWeight);
        }
    } else if (draw.hideEquipment) {
        if (limb == LeftShoulder + 1 || limb == RightShoulder + 1) {
            rot->z += static_cast<s16>(0x2500 * d.rollTuck);
        }
    } else if (limb >= LeftShoulder && limb <= LeftHand && (draw.forge || draw.kite)) {
        *rot = draw.arms[limb - LeftShoulder];
    } else if (limb >= RightShoulder && limb <= RightHand) {
        *rot = draw.arms[3 + limb - RightShoulder];
    }
    return 0;
}

void DrawHandItem(PlayState* play, s32 limb, Gfx**, Vec3s*, void* arg, Gfx** gfx) {
    auto& draw = *static_cast<DrawEquipment*>(arg);
    const bool hammer = limb == RightHand;
    if (draw.hideEquipment || (!hammer && (limb != LeftHand || !draw.kite))) return;
    const float scale = hammer ? draw.hammerScale : KiteScale;
    Matrix_Push();
    Matrix_Put(&draw.base);
    Matrix_Mult(hammer ? &draw.hammer : &draw.shield, MTXMODE_APPLY);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
    gSPDisplayList((*gfx)++, hammer ? (Gfx*)gGiHammerDL : (Gfx*)gGiHylianShieldDL);
    Matrix_Pop();
}

void Draw(Actor* actor, PlayState* play) {
    if (!Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) ||
        (!Tesseract_FieldActive(play) && !Tesseract_ShowAgeGreetingParty(play))) return;
    auto& darunia = *reinterpret_cast<Darunia*>(actor);
    auto* gfx = play->state.gfxCtx;
    Gfx*& opa = gfx->polyOpa.p;
    if (darunia.rollTuck == 1.0f) {
        Gfx_SetupDL_25Opa(gfx);
        Matrix_Push();
        FrameInterpolation_RecordOpenChild(&darunia.rollAngle, 0);
        Matrix_Translate(0.0f, 100.0f * RollRadius, 0.0f, MTXMODE_APPLY);
        Matrix_RotateX(BINANG_TO_RAD(static_cast<s16>(darunia.rollAngle)), MTXMODE_APPLY);
        Matrix_Scale(RollRadius / 20.0f, RollRadius / 20.0f, RollRadius / 20.0f, MTXMODE_APPLY);
        gSPMatrix(opa++, MATRIX_NEWMTX(gfx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPDisplayList(opa++, (Gfx*)gGoronDL_00C140);
        Tesseract_DrawRolledWardrobe(play, TESS_RECRUIT_DARUNIA);
        FrameInterpolation_RecordCloseChild();
        Matrix_Pop();
        return;
    }
    const bool blink = !darunia.swinging && (play->gameplayFrames + 72) % 113 < 2;
    gSPSegment(opa++, 0x08, (uintptr_t)(blink ? gDaruniaEyeShutTex : gDaruniaEyeOpenTex));
    gSPSegment(opa++, 0x09, (uintptr_t)gDaruniaMouthSeriousTex);
    gSPSegment(opa++, 0x0A, (uintptr_t)gDaruniaNoseSeriousTex);
    DrawEquipment equipment{ darunia };
    Matrix_Get(&equipment.base);
    FitEquipment(equipment);
    Gfx_SetupDL_25Opa(gfx);
    gDPPipeSync(opa++);
    gDPSetEnvColor(opa++, 0, 0, 0, 255);
    gDPPipeSync(opa++);
    gSPSegment(opa++, 0x0C, reinterpret_cast<uintptr_t>(func_80034B28(gfx)));
    opa = SkelAnime_DrawFlex(play, darunia.skeleton.skeleton, darunia.skeleton.jointTable,
                            darunia.skeleton.dListCount, DrawPose, DrawHandItem, &equipment, opa);
    Matrix_Push();
    Matrix_Translate(0.0f, static_cast<float>(equipment.rootPosition.y - darunia.joints[0].y), 0.0f, MTXMODE_APPLY);
    Tesseract_DrawWardrobe(play, actor, TESS_RECRUIT_DARUNIA, 58.0f, 20.0f);
    Matrix_Pop();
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
    for (auto& trade : companion->trades) {
        if (trade.foe == ref) trade = {};
        if (trade.victim == ref) trade.victim = nullptr;
        if (trade.source == ref) trade.source = nullptr;
    }
    if (companion->spark.missile && companion->spark.missile->actor == ref) companion->spark.missile = nullptr;
    for (auto& contact : companion->forge) {
        if (contact.target == ref) contact = {};
        if (contact.attacker == ref) contact.attacker = nullptr;
    }
    auto& pulse = companion->slag;
    for (u8 i = 0; i < pulse.count; ++i) {
        if (pulse.excluded[i] == ref) pulse.excluded[i] = nullptr;
    }
    if (companion->opening == ref) {
        companion->opening = nullptr;
    }
    if (companion->braceTarget == ref) {
        companion->braceTarget = nullptr;
        companion->braceTicks = companion->cityWallBraceBonus = 0;
    }
    if (companion->rhythm.counterTarget == ref) companion->rhythm.counterTarget = nullptr;
    if (companion->counterTarget == ref) {
        companion->counterTarget = nullptr;
        companion->counterTicks = 0;
    }
    for (u8 i = 0; i < companion->shieldContactCount; ++i) {
        if (companion->shieldContacts[i] == ref) companion->shieldContacts[i] = nullptr;
    }
    for (u8 i = 0; i < companion->struckCount; ++i) {
        if (companion->struck[i] == ref) {
            companion->struck[i] = nullptr;
            if (companion->moltenHitSlot == i + 1) companion->moltenHitSlot = 0;
        }
    }
    if (companion->target == ref) {
        companion->target = nullptr;
        if (!companion->burst && companion->wave == Wave::None && !companion->shockwavePending &&
            !companion->faultPending) StopSwing(*companion);
    }
    if (&companion->actor == ref) {
        companion = nullptr;
    }
}

void ApplyHammerEffect(void* ref) {
    if (!companion) return;
    auto& darunia = *companion;
    if (ref) {
        for (auto& trade : darunia.trades) {
            if (trade.foe == ref && !trade.foe->colChkInfo.health) trade = {};
        }
    }
    if (darunia.forgeCopy && ref) {
        const auto* actor = static_cast<const Actor*>(ref);
        if ((actor->id == ACTOR_EN_TEST || actor->id == ACTOR_EN_WF) && !actor->colChkInfo.health) {
            for (auto& contact : darunia.forge) {
                if (contact.target == actor) contact = {};
            }
        }
    }
    for (u8 i = 0; i < darunia.struckCount; ++i) {
        const bool molten = darunia.moltenHitSlot == i + 1;
        if (darunia.struck[i] != ref ||
            (darunia.hitEffects[i] == HitEffect::None && !darunia.hitStagger[i] && !molten)) continue;
        Actor* foe = darunia.struck[i];
        HitEffect effect = darunia.hitEffects[i];
        const u8 stagger = darunia.hitStagger[i];
        const u8 reactionHealth = darunia.reactionHealth[i];
        darunia.hitEffects[i] = HitEffect::None;
        darunia.hitStagger[i] = 0;
        darunia.reactionHealth[i] = 0;
        PlayState* play = gPlayState;
        if (molten) {
            darunia.moltenHitSlot = 0;
            // The native update can reject a registered body contact.
            if (play && play->gameplayFrames == darunia.hitFrames[i] && foe->colChkInfo.health < reactionHealth &&
                foe->update && (foe->room < 0 || foe->room == play->roomCtx.curRoom.num) &&
                Tesseract_FieldActive(play) && !Tesseract_TrialRunning() &&
                EquippedArtifact(TESS_RECRUIT_DARUNIA, ArtifactEffect::MoltenStep)) {
                PlaceFoothold(play, darunia, foe);
            }
        }
        if (!Tesseract_FieldCanTarget(play, foe) || play->gameplayFrames - darunia.hitFrames[i] > 1) return;
        if ((effect == HitEffect::Push || effect == HitEffect::LineStagger || effect == HitEffect::FaultStagger) &&
            (play->gameplayFrames != darunia.hitFrames[i] || !foe->colChkInfo.health ||
             foe->colChkInfo.health >= reactionHealth)) {
            // The native update can discard a registered hit without taking HP.
            effect = HitEffect::None;
        }
        if (stagger && foe->colChkInfo.health && (effect == HitEffect::None || effect == HitEffect::Push)) {
            foe->freezeTimer = std::max<u16>(foe->freezeTimer, stagger);
        }
        if (effect == HitEffect::None) return;
        if (effect == HitEffect::Push) {
            if (!(foe->bgCheckFlags & BGCHECKFLAG_GROUND)) return;
            const s16 yaw = Actor_WorldYawTowardActor(&darunia.actor, foe);
            Vec3f next = foe->world.pos;
            next.x += Math_SinS(yaw) * 22.0f;
            next.z += Math_CosS(yaw) * 22.0f;
            if (Tesseract_PilotStep(play, *foe, next)) {
                Tesseract_HeavyCheckMoved(play, darunia.actor, *foe);
                auto* stalfos = Stalfos(foe);
                Collider_UpdateCylinder(foe, &stalfos->bodyCollider);
                Actor_SetFocus(foe, 45.0f);
            }
        } else {
            auto* stalfos = Stalfos(foe);
            const u8 ticks = static_cast<u8>((effect == HitEffect::Counter ? 30 : effect == HitEffect::Tremor ? 24 : 12) +
                                             stagger);
            if (stalfos->actionFunc != EnTest_Stunned || foe->colorFilterTimer < ticks) {
                const bool fresh = stalfos->actionFunc != EnTest_Stunned;
                stalfos->lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
                EnTest_SetupStunned(stalfos);
                foe->colorFilterTimer = ticks;
                if (fresh) HammerStagger(play, darunia, foe, false);
            }
        }
        return;
    }
}

ForgeContact* CurrentSplitGuard(Actor* target) {
    if (!companion || !companion->forgeCopy || !gPlayState) return nullptr;
    for (auto& hit : companion->forge) {
        if (hit.target == target && hit.frame == gPlayState->gameplayFrames && (hit.split || hit.paid)) return &hit;
    }
    return nullptr;
}

void FinishSplitGuard(void* ref) {
    auto* target = static_cast<Actor*>(ref);
    auto* hit = CurrentSplitGuard(target);
    if (!hit || !hit->paid) return;
    hit->paid = false;
    if (!hit->attacker || !target->colChkInfo.health || !Tesseract_FieldCanTarget(gPlayState, target) ||
        !KeepSplitGuard(gPlayState, *companion) || !Tesseract_SplitGuardFighterLive(gPlayState, hit->attacker)) return;
    // Actor_UpdateAll decrements before testing. From rest, seven skips six updates.
    target->freezeTimer = static_cast<u16>(std::min<u32>(0xFFFF, std::max<u16>(1, target->freezeTimer) + 6));
}

void RegisterDarunia() {
    auto* hooks = GameInteractor::Instance;
    hooks->RegisterGameHook<GameInteractor::OnPlayerUpdate>(EnsureDarunia);
    hooks->RegisterGameHook<GameInteractor::OnActorKill>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnActorDestroy>(ForgetActor);
    hooks->RegisterGameHook<GameInteractor::OnActorUpdate>(ApplyHammerEffect);
    // Filters run after ordinary hit reactions, including Saria's pin and the counterpart's stagger.
    hooks->RegisterGameHookForFilter<GameInteractor::OnActorUpdate>([](void* ref) {
        const auto* actor = static_cast<const Actor*>(ref);
        return companion && companion->forgeCopy && gPlayState &&
               (actor->id == ACTOR_EN_TEST || actor->id == ACTOR_EN_WF);
    }, FinishSplitGuard);
    hooks->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { companion = nullptr; });
    hooks->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if (companion && Tesseract_TrialRunning()) {
            TesseractGear::ClearRooksTrade();
            TesseractGear::ClearHeldSpark();
        }
        if (companion && (companion->mail.ready || companion->mail.impact) && Tesseract_TrialRunning()) {
            companion->mail = {};
        }
        if (companion && !Tesseract_FieldActive(gPlayState)) {
            Suspend(*companion);
        } else if (companion && (companion->forgeCopy || companion->nextRecovery || companion->slag.copy ||
                                 companion->reprise.copy) &&
                   Tesseract_TrialRunning()) {
            TesseractGear::ClearForgeBreak();
        }
    });
}
static RegisterShipInitFunc registerDarunia(RegisterDarunia);

} // namespace

void TesseractGear::ClearMendedShield() {
    if (!companion) return;
    companion->mendedContact = {};
    companion->mendedCopy = 0;
    companion->mendedPhase = MendedPhase::None;
}

void TesseractGear::ClearSlowAndSure() {
    if (companion) companion->plantedCopy = 0;
}

void TesseractGear::ClearTremorMail() {
    if (companion) companion->mail = {};
}

void TesseractGear::ClearHeldSpark() {
    if (companion) companion->spark = {};
}

void Tesseract_ChargeHeldSpark(PlayState* play, Actor& actor) {
    if (!companion || &actor != &companion->actor || !companion->braceTicks || !companion->braceTarget ||
        !LivingHammerOwner(play, *companion)) return;
    auto& spark = companion->spark;
    if (spark.worn == TesseractGear::WornHeldSparkCopy()) spark.ready = spark.worn;
}

bool Tesseract_HeldSparkBlocks(PlayState* play, const Collider* attack, const Collider* receiver) {
    if (!companion || receiver != &companion->body.collider.base || !companion->braceTicks ||
        !companion->spark.guard || !companion->braceTarget || companion->actor.freezeTimer > 1 ||
        !Tesseract_FieldCanTarget(play, companion->braceTarget) || !LivingHammerOwner(play, *companion) ||
        companion->spark.guard != TesseractGear::WornHeldSparkCopy()) return false;
    // A shield may be processed before or after this body. Never swallow a native bounce.
    const auto& shield = GET_PLAYER(play)->shieldQuad;
    if ((attack->atFlags & (AT_HIT | AT_BOUNCED)) &&
        !((shield.base.acFlags & AC_BOUNCED) && shield.info.acHit == attack)) return false;
    companion->spark.guard = 0;
    companion->spark.missile = attack;
    companion->spark.frame = play->gameplayFrames;
    return true;
}

void TesseractGear::ClearRooksTrade() {
    if (!companion) return;
    companion->rookBraceCopy = 0;
    for (auto& trade : companion->trades) trade = {};
}

void Tesseract_ForgetRookVictim(u8 fighter) {
    if (!companion) return;
    if (fighter == TESS_RECRUIT_DARUNIA) TesseractGear::ClearRooksTrade();
    for (auto& trade : companion->trades) {
        if (trade.fighter == fighter) trade.victim = nullptr;
    }
}

// Called only after the party HP debit. A lethal hit supersedes the prior victim even on a Fairy save.
void Tesseract_RookInjury(PlayState* play, u8 fighter, const Collider& body, const ColliderInfo& hit, bool survived) {
    if (!companion || rookSpent || !body.ac || body.ac->id != ACTOR_EN_TEST || !body.ac->update ||
        (body.ac->room >= 0 && body.ac->room != play->roomCtx.curRoom.num)) return;
    auto& d = *companion;
    const auto& sword = Stalfos(body.ac)->swordCollider;
    if (hit.acHit != &sword.base || hit.acHitInfo != &sword.info || sword.base.actor != body.ac ||
        !(sword.base.atFlags & AT_TYPE_ENEMY) || !(hit.bumperFlags & BUMP_HIT) ||
        (body.acFlags & (AC_HARD | AC_BOUNCED | AC_NO_DAMAGE)) || !LivingHammerOwner(play, d)) return;
    const u32 copy = TesseractGear::WornRooksTradeCopy();
    if (!copy) return;
    RookTrade* record = nullptr;
    for (auto& trade : d.trades) {
        if (trade.foe == body.ac) record = &trade;
    }
    // Every qualifying counter starts with a paid sword hit on Darunia. Keep the previous
    // foe's follow-up window independent if a new Brace starts as that window ends.
    if (fighter == TESS_RECRUIT_DARUNIA && survived && d.rookBraceCopy == copy &&
        d.braceTicks && d.braceTarget == body.ac && sword.info.toucher.damage >= 16) {
        if (!record) {
            for (auto& trade : d.trades) {
                if (!trade.landed || play->gameplayFrames - trade.landedFrame > TradeWindow) {
                    trade = {};
                    record = &trade;
                    break;
                }
            }
        }
        if (record) {
            record->copy = copy;
            record->foe = body.ac;
            record->braced = true;
        }
    }
    if (!record || record->copy != copy) return;
    record->victim = survived ? body.actor : nullptr;
    record->fighter = fighter;
}

void Tesseract_ResetHammerEncounter() {
    if (companion) companion->rhythm = {};
    rookSpent = false;
    TesseractGear::ClearRooksTrade();
    TesseractGear::ClearHeldSpark();
    TesseractGear::ClearTremorMail();
    lastSlagSpent = false;
    if (companion && (companion->staggerCopy || companion->nextRecovery || companion->slag.copy ||
                      companion->reprise.copy || (companion->forgeCopy && companion->forgeCopy == TesseractGear::WornSplitGuardCopy()))) {
        TesseractGear::ClearForgeBreak();
    }
}

void Tesseract_DaruniaLostHalfHealth(PlayState* play) {
    if (!lastSlagSpent && companion && LivingHammerOwner(play, *companion)) {
        companion->slag.copy = TesseractGear::WornLastSlagCopy();
    }
}

bool Tesseract_DaruniaMendedBlock(PlayState* play, const Actor& actor) {
    return companion && &actor == &companion->actor && companion->mendedPhase == MendedPhase::Ready &&
           companion->mendedCopy == TesseractGear::WornMendedShieldCopy() && MendedSwordPaid(play, *companion);
}

void Tesseract_DaruniaMendedPaid(PlayState* play, const Actor& actor, bool braced) {
    if (!companion || &actor != &companion->actor || !MendedSwordPaid(play, *companion)) return;
    auto& d = *companion;
    if (braced) {
        if (Tesseract_DaruniaMendedBlock(play, actor)) TesseractGear::ClearMendedShield();
    } else if (d.mendedPhase == MendedPhase::None && d.braceTicks && !d.cityWallBraceBonus &&
               d.braceTarget && d.braceTarget != d.mendedContact.source &&
               Tesseract_FieldCanTarget(play, d.braceTarget)) {
        const u32 copy = TesseractGear::WornMendedShieldCopy();
        if (copy) {
            d.mendedCopy = copy;
            d.mendedPhase = MendedPhase::Bypassed;
        }
    }
}

void Tesseract_DaruniaBracePaid(PlayState* play, const Actor& actor) {
    if (!companion || &actor != &companion->actor || !LivingHammerOwner(play, *companion) ||
        companion->braceTicks - companion->cityWallBraceBonus < BraceTicks - 8) return;
    if (const u32 copy = TesseractGear::WornIronRepriseCopy()) {
        companion->reprise = { copy, play->gameplayFrames, RepriseSwing::None };
    }
}

void TesseractGear::ClearForgeBreak() {
    if (!companion) return;
    companion->forgeCopy = 0;
    companion->rhythm = {};
    companion->staggerCopy = companion->nextRecovery = 0;
    companion->quickRecovery = false;
    companion->slag = {};
    companion->reprise = {};
    for (auto& contact : companion->forge) contact = {};
}

// Called after the final heavy contact, including nearest-quad arbitration. A simultaneous
// break by another fighter cannot be attributed to this hammer.
void Tesseract_ObserveForgeGuard(PlayState* play, const Collider* attack, const ColliderInfo* element,
                                 const Collider* receiver, const ColliderInfo* hit) {
    Actor* target = receiver->actor;
    if (!companion || !companion->forgeCopy || !target ||
        (target->id != ACTOR_EN_WF && target->id != ACTOR_EN_TEST) ||
        (receiver->acFlags & (AC_HARD | AC_HIT | AC_BOUNCED | AC_NO_DAMAGE)) != (AC_HARD | AC_HIT | AC_BOUNCED) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE | BUMP_NO_AT_INFO)) != BUMP_HIT ||
        (attack->atFlags & (AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED)) != (AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED) ||
        !(element->toucherFlags & TOUCH_HIT) || attack->at != target || element->atHit != receiver ||
        element->atHitInfo != hit || receiver->ac != attack->actor || hit->acHit != attack || hit->acHitInfo != element)
        return;
    if (target->id == ACTOR_EN_TEST) {
        const auto& shield = reinterpret_cast<const EnTest*>(target)->shieldCollider;
        if (receiver != &shield.base || hit != &shield.info) return;
    } else {
        const auto& wolf = *reinterpret_cast<const EnWf*>(target);
        if (wolf.action != WOLFOS_ACTION_BLOCKING || receiver != &wolf.colliderSpheres.base ||
            (hit != &wolf.colliderSpheresElements[2].info && hit != &wolf.colliderSpheresElements[3].info)) return;
    }
    if (auto* contact = ForgeTarget(*companion, target, play->gameplayFrames, true)) {
        contact->guard |= ForgeSource(play, *companion, attack, element);
    }
}

extern "C" void Tesseract_ForgeGuardDropped(PlayState* play, Actor* target) {
    if (companion && companion->staggerCopy) {
        auto* hit = ForgeTarget(*companion, target, play->gameplayFrames, false);
        if (hit && hit->guard == OwnHammer) hit->dropped = true;
    }
    if (companion) ForgeBreak(play, *companion, target);
}

extern "C" void Tesseract_ForgeWolfosStagger(PlayState* play, Actor* target, u8 previousHealth) {
    if (!companion || !companion->staggerCopy) return;
    auto* hit = ForgeTarget(*companion, target, play->gameplayFrames, false);
    if (!hit) return;
    if (hit->dropped) HammerStagger(play, *companion, target, true);
    else if (target->colChkInfo.health < previousHealth) HammerStagger(play, *companion, target, false);
}

static const Actor* SplitGuardSource(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                     bool includeHammer = false) {
    const Actor* target = receiver->actor;
    if (!hit->acHit || !hit->acHitInfo || !receiver->ac || hit->acHit->actor != receiver->ac ||
        (hit->acHit->atFlags & (AT_HIT | AT_TYPE_PLAYER)) != (AT_HIT | AT_TYPE_PLAYER) ||
        (receiver->acFlags & (AC_HIT | AC_BOUNCED | AC_NO_DAMAGE | AC_HARD)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return nullptr;
    // Only this enemy's own bounce can veto the hit. A different receiver can change AT_BOUNCED.
    if (target->id == ACTOR_EN_TEST) {
        const auto& foe = *reinterpret_cast<const EnTest*>(target);
        if ((foe.shieldCollider.base.acFlags & AC_BOUNCED) ||
            receiver != &foe.bodyCollider.base || hit != &foe.bodyCollider.info) return nullptr;
    } else {
        const auto& foe = *reinterpret_cast<const EnWf*>(target);
        if ((foe.colliderSpheres.base.acFlags & AC_BOUNCED) ||
            !((receiver == &foe.colliderCylinderBody.base && hit == &foe.colliderCylinderBody.info) ||
              (receiver == &foe.colliderCylinderTail.base && hit == &foe.colliderCylinderTail.info))) return nullptr;
    }
    if (includeHammer && companion && ForgeSource(play, *companion, hit->acHit, hit->acHitInfo) == OwnHammer) {
        return &companion->actor;
    }
    const auto& ctx = play->colChkCtx;
    for (s32 i = 0; i < ctx.colATCount; ++i) {
        if (ctx.colAT[i] == hit->acHit) return Tesseract_SplitGuardAttacker(play, hit);
    }
    return nullptr;
}

// A collision alone cannot certify a Slam or its follow-up. Keep only unmixed registered
// body contributions for the same native HP pass, independently of the weapon prefix.
static void ObserveTrade(PlayState* play, Darunia& d, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    for (auto& trade : d.trades) {
        if (trade.foe != receiver->actor || (!trade.swinging && !trade.landed)) continue;
        trade.source = accumulated ? nullptr : SplitGuardSource(play, receiver, hit, true);
        trade.contactFrame = play->gameplayFrames;
        trade.priorHealth = trade.foe->colChkInfo.health;
        trade.counter = trade.source == &d.actor && trade.swinging && d.swinging && d.wave == Wave::None &&
                        d.action == TESS_ACTION_L70 && !d.burst && d.target == trade.foe;
    }
}

static void FinishTrade(PlayState* play, Darunia& d, Actor* foe, u8 previousHealth) {
    for (auto& trade : d.trades) {
        if (trade.foe != foe || !trade.source || trade.contactFrame != play->gameplayFrames ||
            previousHealth != trade.priorHealth || foe->colChkInfo.health >= previousHealth) continue;
        const auto* source = trade.source;
        trade.source = nullptr;
        if (!LivingHammerOwner(play, d) || trade.copy != TesseractGear::WornRooksTradeCopy() ||
            !Tesseract_SplitGuardFighterLive(play, source)) continue;
        const u32 age = play->gameplayFrames - trade.landedFrame;
        if (trade.landed && age && age <= TradeWindow) {
            // The first distinct follow-up spends this opportunity even if no healing is possible.
            trade.landed = false;
            const u8 id = trade.fighter;
            TesseractFighterSheet sheet{};
            if (Tesseract_SplitGuardFighterLive(play, trade.victim) &&
                trade.victim == (id ? Tesseract_ActiveCompanion(id) : &GET_PLAYER(play)->actor) &&
                Tesseract_GetFighterSheet(id, &sheet) && sheet.currentHp > 0 && sheet.currentHp < sheet.hp) {
                const s32 before = sheet.currentHp;
                if (id) {
                    Tesseract_ChangeFighterHealth(play, id, 4);
                } else {
                    Health_ChangeBy(play, 4);
                }
                if (Tesseract_GetFighterSheet(id, &sheet) && sheet.currentHp > before) {
                    rookSpent = true;
                    TesseractGear::ClearRooksTrade();
                    return;
                }
            }
        }
        if (trade.counter && foe->colChkInfo.health) {
            trade.swinging = false;
            trade.landed = true;
            trade.landedFrame = play->gameplayFrames;
        }
    }
}

static void FinishForgeRhythmCounter(PlayState* play, Darunia& d, Actor* target, u8 previousHealth) {
    if (d.rhythm.counterTarget != target) return;
    d.rhythm.counterTarget = nullptr;
    const auto* contact = ForgeTarget(d, target, play->gameplayFrames, false);
    if (!contact || contact->damage != OwnHammer || contact->guard || contact->priorHealth != previousHealth ||
        !target->colChkInfo.health || target->colChkInfo.health >= previousHealth || !ForgeActive(play, d, target)) return;
    for (u8 i = 0; i < d.struckCount; ++i) {
        if (d.struck[i] == target && d.hitFrames[i] == play->gameplayFrames && d.hitEffects[i] == HitEffect::Counter) {
            d.hitStagger[i] = AdvanceForgeRhythm(play, d, ForgeRhythmStep::Counter);
            return;
        }
    }
}

extern "C" void Tesseract_SplitGuardDamageLanded(Actor* target, u8 previousHealth) {
    if (companion && target->id == ACTOR_EN_TEST && gPlayState) {
        FinishForgeRhythmCounter(gPlayState, *companion, target, previousHealth);
    }
    if (companion && target->id == ACTOR_EN_TEST && gPlayState && !rookSpent) {
        FinishTrade(gPlayState, *companion, target, previousHealth);
    }
    if (target->id != ACTOR_EN_TEST && target->id != ACTOR_EN_WF) return;
    auto* hit = CurrentSplitGuard(target);
    if (!hit || !hit->split || hit->breakFrame == gPlayState->gameplayFrames ||
        !hit->followUp || target->colChkInfo.health >= previousHealth) return;
    // An ambiguous positive pool spends the opportunity without attributing it to anyone.
    hit->split = false;
    hit->paid = hit->attacker && hit->damage == OtherHit && !hit->guard && hit->priorHealth == previousHealth &&
                target->colChkInfo.health && KeepSplitGuard(gPlayState, *companion);
}

// This runs in native damage accumulation, before either fighter updates. Darunia has
// one body cylinder. A second positive contribution invalidates the whole attribution.
static void ObserveTremorMail(PlayState* play, Darunia& d, const Collider* receiver, const ColliderInfo* hit,
                              u8 accumulated) {
    auto& mail = d.mail;
    mail.contactCopy = 0;
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    if (accumulated || receiver != &d.body.collider.base || hit != &d.body.collider.info ||
        (receiver->acFlags & (AC_HIT | AC_BOUNCED | AC_HARD | AC_NO_DAMAGE)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || !attack || !element ||
        !receiver->ac || attack->actor != receiver->ac || element->toucher.damage < 16 ||
        (attack->atFlags & (AT_TYPE_ENEMY | AT_HIT)) != (AT_TYPE_ENEMY | AT_HIT) ||
        !(element->toucherFlags & TOUCH_HIT)) return;
    const u32 copy = TesseractGear::WornTremorMailCopy();
    const auto* source = attack->actor;
    const auto& ctx = play->colChkCtx;
    const auto end = ctx.colAT + ctx.colATCount;
    if (!copy || std::find(ctx.colAT, end, attack) == end || !source->update ||
        (source->room >= 0 && source->room != d.actor.room) ||
        (source->category != ACTORCAT_ENEMY && source->category != ACTORCAT_BOSS) ||
        !LivingHammerOwner(play, d) ||
        !TesseractGear::PurePhysicalContact(play, *attack, d.actor, element->toucher.effect)) return;
    mail.contactCopy = copy;
    mail.frame = play->gameplayFrames;
    mail.damage = d.actor.colChkInfo.damage;
}

void Tesseract_TremorMailPaid(PlayState* play, const Actor& actor, s32 armor, s32 armored) {
    if (!companion || &actor != &companion->actor) return;
    auto& mail = companion->mail;
    const u32 copy = mail.contactCopy;
    mail.contactCopy = 0;
    if (!copy || mail.frame != play->gameplayFrames || mail.damage != actor.colChkInfo.damage ||
        copy != TesseractGear::WornTremorMailCopy() || !LivingHammerOwner(play, *companion)) return;
    // Compare at the armor step, before Brace, resistance or Slow and Sure round the loss.
    const s32 plate = TesseractGear::TremorMailArmor();
    if (plate > 0 && armored < mail.damage && armored < std::max(1, mail.damage - (armor - plate) / 3)) {
        mail.ready = copy;
    }
}

static void ObserveMendedSword(PlayState* play, Darunia& d, const Collider* receiver, const ColliderInfo* hit,
                               u8 accumulated) {
    d.mendedContact = {};
    if (!d.braceTicks || accumulated || !TesseractGear::WornMendedShieldCopy() ||
        receiver != &d.body.collider.base || hit != &d.body.collider.info ||
        (receiver->acFlags & (AC_HIT | AC_BOUNCED | AC_HARD | AC_NO_DAMAGE)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || !LivingHammerOwner(play, d)) return;

    const auto* stalfos = Stalfos(receiver->ac);
    if (!stalfos || !Tesseract_FieldCanTarget(play, receiver->ac) ||
        play->gameplayFrames - stalfos->swordATFrame != 1u ||
        hit->acHit != &stalfos->swordCollider.base || hit->acHitInfo != &stalfos->swordCollider.info ||
        hit->acHit->actor != receiver->ac || hit->acHit->at != &d.actor || hit->acHitInfo->atHit != receiver ||
        hit->acHitInfo->atHitInfo != hit || !(hit->acHitInfo->toucherFlags & TOUCH_HIT) ||
        (hit->acHit->atFlags & (AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED)) != (AT_TYPE_ENEMY | AT_HIT)) return;
    d.mendedContact = { receiver->ac, play->gameplayFrames, d.actor.colChkInfo.damage };
}

extern "C" void Tesseract_ObserveForgeDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                              u8 accumulated) {
    Actor* target = receiver->actor;
    if (companion && target == &companion->actor) {
        ObserveTremorMail(play, *companion, receiver, hit, accumulated);
        ObserveMendedSword(play, *companion, receiver, hit, accumulated);
        return;
    }
    if (companion && target->id == ACTOR_EN_TEST && !rookSpent) {
        ObserveTrade(play, *companion, receiver, hit, accumulated);
    }
    if (!companion || !companion->forgeCopy || (target->id != ACTOR_EN_WF && target->id != ACTOR_EN_TEST)) return;
    if (auto* contact = ForgeTarget(*companion, target, play->gameplayFrames, true)) {
        const bool soft = (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE)) == AC_HIT &&
                          (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
                          receiver->ac == &companion->actor;
        if (contact->split && contact->breakFrame != play->gameplayFrames) {
            const Actor* fighter = SplitGuardSource(play, receiver, hit);
            if (fighter) contact->followUp = true;
            if (!accumulated && !contact->damage) {
                contact->attacker = fighter;
                contact->priorHealth = target->colChkInfo.health;
            } else if (accumulated == 255 || contact->attacker != fighter) {
                contact->attacker = nullptr;
            }
        }
        contact->damage |= soft ? ForgeSource(play, *companion, hit->acHit, hit->acHitInfo) : OtherHit;
        if (companion->rhythm.counterTarget == target) {
            if (accumulated || SplitGuardSource(play, receiver, hit, true) != &companion->actor) {
                contact->damage |= OtherHit;
            } else {
                contact->priorHealth = target->colChkInfo.health;
            }
        }
        if (companion->staggerCopy) {
            contact->priorHealth = target->colChkInfo.health;
            if (const auto* stalfos = Stalfos(target)) {
                contact->alreadyStunned = stalfos->actionFunc == EnTest_Stunned ||
                                          (stalfos->shieldCollider.base.acFlags & AC_BOUNCED);
            }
        }
    }
}

void Tesseract_ForgeIronhide(PlayState* play, Actor* target, const ColliderInfo* hit) {
    if (!companion || !companion->forgeCopy || hit->acHit != &companion->hammer.base ||
        hit->acHitInfo != &companion->hammer.info) return;
    auto* contact = ForgeTarget(*companion, target, play->gameplayFrames, false);
    if (contact && contact->damage == OwnHammer) {
        contact->guard = OwnHammer;
        ForgeBreak(play, *companion, target);
    }
}

extern "C" bool Tesseract_OpeningCutBonus(Actor* target) {
    if (!companion || !companion->forgeCopy || !gPlayState || !target->colChkInfo.damage ||
        !target->colChkInfo.health || (target->id != ACTOR_EN_WF && target->id != ACTOR_EN_TEST)) return false;
    auto* contact = ForgeTarget(*companion, target, gPlayState->gameplayFrames, false);
    if (!contact || !contact->ready || !(contact->damage & OwnHammer)) return false;
    // Spend at the native HP sink even if another positive contribution prevents the bonus.
    contact->opened = contact->ready = false;
    return contact->damage == OwnHammer && ForgeActive(gPlayState, *companion, target) &&
           companion->forgeCopy == TesseractGear::WornOpeningCutCopy();
}

const char* Tesseract_DaruniaFeedback() {
    return companion ? companion->label : nullptr;
}

Actor* Tesseract_DaruniaActor(bool includeDowned) {
    return companion && (includeDowned || !companion->body.down) ? &companion->actor : nullptr;
}

bool Tesseract_DaruniaTechniqueMatches(PlayState* play, Actor* target, u8 action) {
    if (!companion) return false;
    auto& darunia = *companion;
    switch (action) {
        case TESS_ACTION_L25: return !darunia.body.stagger && ThreateningSlash(play, darunia, target);
        case TESS_ACTION_L40: {
            const auto* stalfos = Stalfos(target);
            return stalfos && !stalfos->unk_7DE && !target->freezeTimer && stalfos->actionFunc != EnTest_Stunned;
        }
        case TESS_ACTION_L55: return HeavyCheckThreat(play, darunia, target);
        case TESS_ACTION_L70:
            return darunia.counterTicks && target == darunia.counterTarget && ClearSwing(play, darunia, target);
        default: return true;
    }
}

bool Tesseract_CanDaruniaBurst(PlayState* play, Actor* target) {
    if (companion && (companion->body.thirdBeatStagger || companion->cooldown)) return false;
    if (!companion || companion->body.down || companion->swinging || companion->braceTicks ||
        companion->actor.room != play->roomCtx.curRoom.num ||
        !Tesseract_FieldCanTarget(play, target) || Actor_WorldDistXZToActor(&companion->actor, target) > 170.0f ||
        std::fabs(target->world.pos.y - companion->actor.world.pos.y) > 30.0f) return false;
    Vec3f from = companion->actor.world.pos, hit;
    from.y += 28;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &target->focus.pos, &hit, &poly,
                                       true, true, true, true, &bg);
}

f32 Tesseract_DaruniaHitDamage(PlayState* play, const Collider* attacker, const Collider* receiver, f32 damage) {
    if (companion && attacker == &companion->pulse.base) {
        // Native physical damage once per actor, without bonus damage, Power, or hammer effects.
        auto& pulse = companion->slag;
        if (!SlagAllowsHit(play, *companion, receiver->actor)) return 0;
        pulse.excluded[pulse.count++] = receiver->actor;
        return damage;
    }
    if (!companion || attacker != &companion->hammer.base || !Tesseract_FieldCanTarget(play, receiver->actor)) return damage;
    auto& d = *companion;
    Actor* foe = receiver->actor;
    ExcludeFromSlag(d, foe);
    auto* shieldEnd = d.shieldContacts + d.shieldContactCount;
    if (std::find(d.shieldContacts, shieldEnd, foe) != shieldEnd) return damage;
    const auto* stalfos = Stalfos(foe);
    const bool stalfosBody = stalfos && receiver == &stalfos->bodyCollider.base;
    const bool field = !d.burst && !Tesseract_TrialRunning();
    const bool direct = d.wave == Wave::None && d.target == foe;
    const bool heavyCheck = direct && d.action == TESS_ACTION_L55;
    const bool hammerLine = d.wave == Wave::Forward && d.action == TESS_ACTION_L100;
    const bool directStun = direct && (d.action == TESS_ACTION_L40 || d.action == TESS_ACTION_L70);
    const bool fault = d.wave == Wave::Fault;
    if (stalfosBody && (fault || (field && (heavyCheck || hammerLine || directStun))) &&
        (stalfos->shieldCollider.base.acFlags & AC_BOUNCED)) {
        // Native Stalfos damage resolution discards this body hit when its own shield also bounced.
        return damage;
    }

    HitEffect effect = HitEffect::None;
    bool molten = false;
    bool tremor = false;
    if ((field || fault) && stalfosBody && damage > 0.0f && Tesseract_FieldCleaveBodyTakesDamage(receiver) &&
        stalfos->bodyCollider.info.acHit == attacker && stalfos->bodyCollider.info.acHitInfo == &d.hammer.info) {
        molten = field && d.moltenCounter && direct && d.action == TESS_ACTION_L70;
        if (field && direct && d.action == TESS_ACTION_L70 && d.mail.impact && d.swinging &&
            d.mail.impact == TesseractGear::WornTremorMailCopy() && LivingHammerOwner(play, d) &&
            receiver->ac == &d.actor &&
            (stalfos->bodyCollider.info.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
            ForgeSource(play, d, attacker, &d.hammer.info) == OwnHammer) {
            tremor = true;
            d.mail.impact = 0;
        }
        if (fault && !foe->freezeTimer) {
            effect = HitEffect::FaultStagger;
        } else if (hammerLine) {
            effect = HitEffect::LineStagger;
        } else if (heavyCheck && (foe->bgCheckFlags & BGCHECKFLAG_GROUND) && HeavyCheckThreat(play, d, foe)) {
            effect = HitEffect::Push;
        }
    }
    if (stalfosBody && !foe->freezeTimer) {
        if (d.action == TESS_ACTION_L40 && Tesseract_DaruniaTechniqueMatches(play, foe, d.action)) {
            effect = HitEffect::Tremor;
        } else if (d.action == TESS_ACTION_L70) {
            effect = HitEffect::Counter;
        } else if (d.wave == Wave::Arc || d.wave == Wave::Shockwave) {
            effect = HitEffect::Stagger;
        }
    }
    const bool groundsplit = field && (d.wave == Wave::Arc || hammerLine) && damage > 0.0f &&
        foe->category == ACTORCAT_ENEMY && (foe->bgCheckFlags & BGCHECKFLAG_GROUND) &&
        d.struckCount < MaxStrikeTargets &&
        std::find(d.struck, d.struck + d.struckCount, foe) == d.struck + d.struckCount &&
        Tesseract_FieldCleaveBodyTakesDamage(receiver) &&
        TesseractGear::EquippedMagicPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::MagicPrefix::Groundsplit);
    if (d.struckCount < MaxStrikeTargets) {
        d.struck[d.struckCount] = foe;
        d.hitFrames[d.struckCount] = play->gameplayFrames;
        const bool needsHpLoss = molten || effect == HitEffect::Push || effect == HitEffect::LineStagger ||
                                 effect == HitEffect::FaultStagger;
        d.reactionHealth[d.struckCount] = needsHpLoss ? foe->colChkInfo.health : 0;
        if (molten) {
            d.moltenCounter = false;
            d.moltenHitSlot = d.struckCount + 1;
        }
        const bool tempered = !d.burst && d.action != TESS_ACTION_BASIC && d.wave != Wave::Shockwave &&
            d.wave != Wave::Fault && !Tesseract_TrialRunning() && foe->category == ACTORCAT_ENEMY &&
            !(attacker->atFlags & AT_BOUNCED) && !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
            TesseractGear::EquippedCommonPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::CommonPrefix::Tempered);
        d.hitStagger[d.struckCount] = tempered ? TesseractGear::TemperedStagger : 0;
        d.hitEffects[d.struckCount++] = effect;
    }
    QueueShockwave(d, *foe);
    // The native damage pass chose this receiver. A peer's bounce does not discard its body hit.
    const bool steadyContact = d.wave == Wave::Forward && damage > 0.0f &&
        foe->category == ACTORCAT_ENEMY && Tesseract_FieldCleaveBodyTakesDamage(receiver);
    CreditStrike(play, d, foe, TESS_OUTCOME_HIT, steadyContact);
    TesseractFighterSheet sheet{};
    Tesseract_GetFighterSheet(TESS_RECRUIT_DARUNIA, &sheet);
    const int bonus = d.burst || d.action == TESS_ACTION_L100 ? 2 : d.megaton && foe == d.target ? 1 : 0;
    const bool heavy = !d.burst && d.action == TESS_ACTION_BASIC && d.wave == Wave::None &&
                       !(attacker->atFlags & AT_BOUNCED) &&
                       TesseractGear::EquippedBasicPrefix(TESS_RECRUIT_DARUNIA, TesseractGear::BasicPrefix::Heavy);
    return damage + static_cast<f32>(std::min(8, sheet.melee / 15) + bonus + heavy + tremor +
                                     (groundsplit ? GroundsplitDamage : 0));
}

bool Tesseract_DaruniaWaveBearing(const Collider* attack, const ColliderInfo* element, s16* bearing) {
    if (!companion || companion->body.down || !companion->pendingHit ||
        (companion->wave != Wave::Forward && companion->wave != Wave::Fault) ||
        attack != &companion->hammer.base || element != &companion->hammer.info) return false;
    *bearing = static_cast<s16>(companion->waveYaw + 0x8000);
    return true;
}

bool Tesseract_DaruniaMeleeContact(const Collider* attack, const ColliderInfo* element) {
    return companion && !companion->body.down && companion->pendingHit &&
           (companion->wave == Wave::None || companion->wave == Wave::Arc) &&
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

extern "C" bool Tesseract_DaruniaAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver) {
    if (companion && attacker == &companion->pulse.base) return SlagAllowsHit(play, *companion, receiver->actor);
    if (!attacker->actor || attacker->actor->id != actorId) {
        return true;
    }
    if (!companion || attacker != &companion->hammer.base || !companion->pendingHit ||
        !Tesseract_IsInParty(TESS_RECRUIT_DARUNIA) || !Tesseract_FieldActive(play) ||
        !Tesseract_FieldCanTarget(play, receiver->actor)) return false;
    auto& d = *companion;
    Actor* foe = receiver->actor;
    if (std::find(d.struck, d.struck + d.struckCount, foe) != d.struck + d.struckCount) return false;
    if (d.wave == Wave::Fault) {
        Vec3f start = d.waveOrigin;
        start.y += 25.0f;
        return (foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF) && !(receiver->acFlags & AC_HARD) &&
               std::fabs(d.waveOrigin.y - foe->world.pos.y) <= 18.0f &&
               Math_Vec3f_DistXZ(&d.waveOrigin, &foe->world.pos) <= 30.0f && ClearLine(play, start, foe->focus.pos);
    }
    if (d.wave == Wave::Arc) {
        const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(&d.actor, foe) - d.waveYaw);
        Vec3f start = d.actor.world.pos;
        start.y += 36.0f;
        return Actor_WorldDistXZToActor(&d.actor, foe) <= 72.0f && std::abs(static_cast<int>(angle)) <= 0x3000 &&
               std::fabs(d.actor.world.pos.y - foe->world.pos.y) <= 24.0f && ClearLine(play, start, foe->focus.pos);
    }
    if (d.wave == Wave::Shockwave) {
        Vec3f start = d.waveOrigin;
        start.y += 25.0f;
        return Math_Vec3f_DistXZ(&d.waveOrigin, &foe->world.pos) <= 36.0f &&
               std::fabs(d.waveOrigin.y - foe->world.pos.y) <= 18.0f && ClearLine(play, start, foe->focus.pos);
    }
    return foe == d.target || (d.wave == Wave::Forward && (d.burst || d.action == TESS_ACTION_L100));
}

extern "C" void Tesseract_DaruniaShieldContact(const Collider* attacker, const Collider* receiver) {
    if (!companion || attacker != &companion->hammer.base || !companion->pendingHit || !receiver->actor) return;
    auto& d = *companion;
    ExcludeFromSlag(d, receiver->actor);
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
