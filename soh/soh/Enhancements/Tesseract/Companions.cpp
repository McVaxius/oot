#include "Companions.h"
#include "Campaign.h"
#include "Darunia.h"
#include "DungeonEvents.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "HeroCombat.h"
#include "Progression.h"
#include "Saria.h"
#include "Story.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <string>
#include <vector>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "objects/object_rl/object_rl.h"
#include "objects/object_ru2/object_ru2.h"
#include "objects/object_im/object_im.h"
#include "objects/object_nb/object_nb.h"
#include "objects/object_xc/object_xc.h"
#include "objects/object_oF1d_map/object_oF1d_map.h"
#include "objects/object_gi_longsword/object_gi_longsword.h"
#include "objects/object_gi_shield_3/object_gi_shield_3.h"
#include "src/overlays/actors/ovl_En_Anubice/z_en_anubice.h"
#include "src/overlays/actors/ovl_En_Anubice_Fire/z_en_anubice_fire.h"
#include "src/overlays/actors/ovl_En_Nutsball/z_en_nutsball.h"
#include "src/overlays/actors/ovl_En_Okuta/z_en_okuta.h"
#include "src/overlays/actors/ovl_En_Bb/z_en_bb.h"
#include "src/overlays/actors/ovl_En_Ik/z_en_ik.h"
#include "src/overlays/actors/ovl_En_Mb/z_en_mb.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
#include "src/overlays/actors/ovl_En_Tite/z_en_tite.h"
#include "src/overlays/actors/ovl_En_Wf/z_en_wf.h"
#include "src/overlays/actors/ovl_Magic_Fire/z_magic_fire.h"
void EnAnubice_ShootFireball(EnAnubice*, PlayState*);
void EnAnubice_SetupIdle(EnAnubice*, PlayState*);
void EnBb_Green(EnBb*, PlayState*);
void EnMb_SpearGuardPrepareAndCharge(EnMb*, PlayState*);
void EnMb_SpearPatrolPrepareAndCharge(EnMb*, PlayState*);
void EnMb_SetupSpearEndChargeQuick(EnMb*);
void EnTest_SlashDown(EnTest*, PlayState*);
void EnTest_SlashDownEnd(EnTest*, PlayState*);
void EnTest_Recoil(EnTest*, PlayState*);
void EnTest_Stunned(EnTest*, PlayState*);
void EnTest_SetupRecoil(EnTest*);
extern PlayState* gPlayState;
}

namespace {

using TesseractGear::ArtifactEffect;
using TesseractGear::BasicPrefix;
using TesseractGear::EquippedArtifact;
using TesseractGear::CommonPrefix;
using TesseractGear::CommonPrefixDamage;
using TesseractGear::EquippedBasicPrefix;
using TesseractGear::EquippedCommonPrefix;
using TesseractGear::EquippedUncommonPrefix;
using TesseractGear::SuffixBonus;
using TesseractGear::UncommonPrefix;
using TesseractGear::UncommonSuffix;

constexpr s16 GreenFlameOn = 0; // BBGREEN_FLAME_ON in EnBb
constexpr s16 GreenFlameOff = 1;
constexpr int RauruReactionWindup = 3;
constexpr float ScoutSpearRange = 86.0f;
constexpr float ScoutSpearTipRange = 60.0f;
constexpr u16 NeedlewoundStagger = 6;
constexpr u32 DispelFollowupTicks = 72;
constexpr int SuppressMagicTicks = 24;
constexpr int GuardWeakenerTicks = 30;
constexpr float DispellingCircleRadius = 84.0f;
constexpr u16 RutoTetherWindow = 100;
constexpr u16 BraidboundTicks = 30;
constexpr float ShieldStanceRange = 130.0f;
constexpr int ShieldStanceTicks = 36;
constexpr float MirrorReturnRange = 240.0f;
constexpr int TemperedGuardTicks = 180;
constexpr int SteadyCleaveTicks = 65;
constexpr u32 SteadyAllyWindow = 60;
constexpr u32 ForgeFollowupWindow = 45;
constexpr u32 ArmorSeamWindow = 72;
constexpr int ForgeFollowupWindup = 6;
constexpr float QuarryOverheadHeight = 26.0f;
constexpr int CurrentSweepRadius = 84;
constexpr u32 HoverPivotWindow = 75;
constexpr int ThrustCounterWindup = 2;
constexpr u32 SheikFeintWindow = 48;
constexpr u32 LeadOpeningWindow = 36;
constexpr float FeintStrikeRange = 84.0f;

struct Kit {
    u8 id;
    const char *skeleton, *idle, *walk, *strike, *eye, *face;
    float range;
    int windup, cooldown;
    u32 damage;
    Color_RGBA8 color;
};

const Kit kits[] = {
    { TESS_RECRUIT_RAURU, object_rl_Skel_007B38, object_rl_Anim_000A3C, object_rl_Anim_000A3C,
      object_rl_Anim_00040C, object_rl_Tex_003620, object_rl_Tex_003620, 360, 9, 34, DMG_ARROW_LIGHT, {255,215,75,255} },
    { TESS_RECRUIT_RUTO, gAdultRutoSkel, gAdultRutoIdleAnim, gAdultRutoIdleAnim, gAdultRutoRaisingArmsUpAnim,
      gAdultRutoEyeOpenTex, gAdultRutoEyeOpenTex, 190, 7, 33, DMG_HOOKSHOT, {80,200,255,255} },
    { TESS_RECRUIT_IMPA, gImpaSkel, gImpaIdleAnim, gImpaIdleAnim, gImpaThrowDekuNutAnim,
      gImpaEyeOpenTex, gImpaEyeOpenTex, 67, 4, 23, DMG_SLASH_MASTER, {170,145,255,255} },
    { TESS_RECRUIT_NABOORU, gNabooruSkel, gNabooruStandingHandsOnHipsAnim, gNabooruWalkingAnim,
      gNabooruPuttingHandsTogetherCastingMagicAnim, gNabooruEyeOpenTex, gNabooruEyeOpenTex, 74, 8, 29, DMG_SLASH_MASTER,
      {255,170,85,255} },
    { TESS_RECRUIT_SHEIK, gSheikSkel, gSheikIdleAnim, gSheikWalkingAnim, gSheikThrowingNutAnim,
      gSheikEyeOpenTex, gSheikEyeOpenTex, 260, 4, 23, DMG_SLINGSHOT, {195,195,220,255} },
    { TESS_RECRUIT_BIGGORON, gGoronSkel, gGoronAnim_003768, gGoronAnim_010590, gGoronAnim_0038E4,
      gGoronCsEyeOpenTex, gGoronCsMouthNeutralTex, 92, 16, 47, DMG_SLASH_GIANT, {255,145,65,255} },
    // The original fairy remains responsible for movement, speech, light and targeting.
    { TESS_RECRUIT_NAVI, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 280, 5, 43, DMG_MAGIC_LIGHT,
      {105,210,255,255} },
    { TESS_RECRUIT_COUNTERPART, nullptr, gPlayerAnim_link_normal_wait, gPlayerAnim_link_normal_run_free,
      gPlayerAnim_link_fighter_normal_kiru, nullptr, nullptr, 65, 6, 26, DMG_SLASH_MASTER, {120,220,120,255} },
};

struct AllyWard {
    struct Charge {
        Actor* ally;
        const Collider* contact;
        const Actor* threat;
        u32 contactFrame;
        Vec3f hit;
        u8 id;
        bool pending;
        bool spell;
        int dimmedTicks = 0;
    };
    std::array<Charge, 3> charges;
    const Collider* shieldContact;
    u32 shieldFrame;
    int ticks;
    bool aegis;
    u32 thirdCupCopy;
    bool wardingBell;
    u32 secondWatchCopy;
    u32 openPalmCopy;
};

bool WardChargeActive(const AllyWard& ward, const AllyWard::Charge& charge) {
    return charge.ally && ward.ticks > charge.dimmedTicks;
}

constexpr int GuardSweepWindup = 3;
constexpr int GuardSweepRadius = 42;
constexpr float GuardSweepGroupRange = 60.0f;
constexpr float GuardSweepPush = 18.0f;

struct GuardSweep {
    struct Hit {
        Actor* foe;
        u8 health;
    };
    std::array<Hit, 2> hits;
    Actor* ally;
    u8 allyId;
    u32 releaseFrame;
};

enum class ForgePhase { None, Ready, Windup, Swing, Contact, Seam };

struct ForgeFollowup {
    Actor* target;
    u32 frame;
    ForgePhase phase;
};

enum class ShadowPassPhase { Approach, FirstCut, Exit, SecondCut };

struct ShadowPassRoute {
    Vec3f flank, exit;
    Actor* second;
    ShadowPassPhase phase;
};

struct ForgedHorizonHit {
    Actor* target;
    Actor* sweepPeer;
    Vec3f origin, contact;
    float reach, impactY;
    u32 frame;
    s16 yaw;
    u8 health;
    bool confirmed;
};

enum class StrikeBearing : u8 { Unknown, Melee, Projectile };

struct Fighter {
    Actor actor;
    SkelAnime skel;
    Vec3s heroJoints[PLAYER_LIMB_MAX + 1];
    ColliderCylinder attack;
    ColliderCylinder body;
    const Kit* kit;
    Actor* target;
    Actor* lastTarget;
    Actor* blockedThreat;
    Actor* baited;
    Actor* feintTarget;
    u32 feintFrame;
    bool twinSecond;
    Actor* opening;
    u32 openingFrame;
    Actor* dispelled;
    u32 lightReturnsCastCopy;
    Actor* lightReturnsBubble;
    u32 lightReturnsBubbleFrame;
    Actor* suppressedGuard;
    Actor* weakenedGuard;
    u32 guardFrame;
    u32 blockFrame;
    u32 dispelFrame;
    u32 suppressionFrame;
    int suppressedFlameTicks;
    std::array<Actor*, 2> tethered;
    u32 tetherFrame;
    u16 tetherWindow;
    const char* pose;
    Vec3f shot, velocity, shotOrigin;
    u32 lightShotContactFrame;
    u32 strikeBearingFrame;
    Vec3f strikeBearingVector;
    StrikeBearing strikeBearing;
    int windup, cooldown, flight, recovery, guarding, signatureCooldown, heroFrame;
    u8 hitProtection;
    u8 thirdBeatStagger;
    int ward, recentBlock, recentFeint, evade, follow, recoverGuard;
    int temperedGuard, steadyCleave;
    bool down;
    u8 action, remedyRecipient;
    bool signature, moving, burst, credited, shortenedSuppression;
    bool protectRecovery, cleanLanding, quickCounter;
    struct {
        u32 copy;
        u32 frame;
        s16 scene;
        s8 room;
        u8 ticks;
    } answeredCall;
    struct {
        u32 intentCopy, shotCopy, pendingCopy;
    } crazegrip;
    struct {
        u32 burstCopy;
        u32 pendingCopy;
        bool submitted;
    } stolenTime;
    struct {
        Actor* recipient;
        u32 copy;
        u8 recipientId;
        u8 ticks;
    } sharedWell;
    AllyWard naviWard;
    AllyWard spellWard;
    Vec3f impaActionPosition, interceptEnd;
    bool interceptSecond, interceptLocked;
    struct {
        const Collider* body;
        const ColliderInfo* element;
        u32 frame;
        u8 health;
        bool landed;
    } interceptHit{};
    ShadowPassRoute shadowPass;
    Actor* mirrorProjectile;
    Vec3f mirrorHit;
    u8 mirrorDamage;
    bool mirrorPending;
    GuardSweep guardSweep{};
    ForgeFollowup forge;
    bool setFeetContact;
    struct {
        Actor* target;
        u32 frame;
        u8 health;
    } counterpartStagger;
    Actor* lastInspected{};
    bool inspectionRecovery{};
    bool focusedMarkLocked{};
    Actor* heavyBlock{};
    AllyWard shieldStance{};
    AllyWard solarWard{};
    bool forgedHorizonContact;
    ForgedHorizonHit horizonHit{};
    decltype(counterpartStagger) riposteStagger{};
    struct {
        Actor* attacker;
        u32 copy;
        u32 impactFrame;
        u8 health;
        bool released;
        bool riposte;
    } circleReply{};
    struct {
        EnTestActionFunc action;
        const void* animation;
        float frame;
    } riposteSwing{};
    Actor* flanked{};
    u32 flankFrame{};
    Actor* feintAlly{};
    struct {
        Actor* target;
        u32 frame;
        u8 health;
    } pivotHit{};
    Actor* brightchannelTarget{};
};

s16 actorId = -1;
Fighter* active[TESS_RECRUIT_COUNT]{};
struct Mark { Actor* enemy; int ticks; };
std::vector<Mark> marks;
std::vector<Actor*> warnedWindups;
bool focusing = false, regrouping = false;
struct GearDefenseGrant {
    const Actor* recipient;
    u32 frame;
    u32 copy;
    s8 room;
    u8 wearer;
    bool sundered = false;
};
std::array<GearDefenseGrant, TESS_RECRUIT_COUNT> borrowedCourage{}, woundKnot{};
struct CarefulReviveWard {
    GearDefenseGrant grant;
    const Collider* contact;
    const Actor* threat;
    u32 contactFrame;
    u8 recipient;
} carefulReviveWard{};
struct CounterspellWard {
    const Actor* caster;
    const Actor* fireball;
    const Actor* wearer;
    u32 frame;
    u32 copy;
    s8 room;
    bool absorbed = false;
};
std::vector<CounterspellWard> counterspellWards;
struct SteadyAlly {
    Actor* source;
    Actor* recipient;
    u32 frame;
    u8 id;
} steadyAlly;
struct FieldResistanceGrant {
    Actor* recipient;
    u32 frame;
    s8 room;
    u8 ticks;
};
std::array<FieldResistanceGrant, TESS_RECRUIT_COUNT> wardingBell{}, safePassage{};
struct LightReturnsGrant {
    FieldResistanceGrant protection;
    const Actor* caster;
    u32 copy;
    s16 scene;
    u8 recipient;
} lightReturns;
struct CircleGuard {
    FieldResistanceGrant protection;
    u32 copy;
    s16 scene;
} circleGuard;
u32 fieldResistanceTick{};

struct PendingElementalHit {
    Actor* foe;
    u32 frame;
};
std::array<PendingElementalHit, TESS_RECRUIT_COUNT> elementalHits;

ColliderCylinderInit attackInit = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_SLASH_MASTER, 0, 2 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 12, 24, 0, { 0, 0, 0 } }
};
ColliderCylinderInit bodyInit = {
    { COLTYPE_HIT3, AT_NONE, AC_ON | AC_TYPE_ENEMY, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { 0xFFFFFFFF, 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 15, 42, 0, { 0, 0, 0 } }
};

bool FieldActive(PlayState* play) {
    if (!play || play != gPlayState || !gSaveContext.ship.tesseractEnabled || !GameInteractor::IsPlayerInControl() ||
        play->roomCtx.status || play->transitionTrigger || play->transitionMode || Play_InCsMode(play)) {
        return false;
    }
    Player* player = GET_PLAYER(play);
    constexpr u32 suspended = PLAYER_STATE1_DEAD | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_CLIMBING_LEDGE |
                              PLAYER_STATE1_HANGING_OFF_LEDGE | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_IN_WATER;
    return !(player->stateFlags1 & suspended) && !(player->stateFlags2 & PLAYER_STATE2_CRAWLING);
}

bool Clear(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

Vec3f Origin(Fighter& f) {
    Vec3f start = f.actor.world.pos;
    if (f.kit->id != TESS_RECRUIT_NAVI) {
        start.y += 31.0f;
    }
    return start;
}

bool CanReach(PlayState* play, Fighter& f, Actor* target, float distance) {
    if (!Tesseract_FieldCanTarget(play, target)) {
        return false;
    }
    Vec3f origin = Origin(f);
    return Math_Vec3f_DistXYZ(&origin, &target->focus.pos) <= distance && Clear(play, origin, target->focus.pos);
}

bool Casting(Actor* target) {
    if (Tesseract_IsTrialTarget(target)) {
        return Tesseract_TrialNeeds(TESS_RECRUIT_SHEIK, TESS_TRIAL_CASTER_INTERRUPT) &&
               Tesseract_TrialWindingUp(target);
    }
    if (target->id != ACTOR_EN_ANUBICE) {
        return false;
    }
    auto* caster = reinterpret_cast<EnAnubice*>(target);
    return caster->actionFunc == EnAnubice_ShootFireball && caster->skelAnime.curFrame < 12.0f;
}

bool WindingUp(Actor* target) {
    if (Tesseract_IsTrialTarget(target)) return Tesseract_TrialWindingUp(target);
    if (Tesseract_EventWindingUp(target) || Tesseract_CreatureCastWindingUp(target)) return true;
    if (target->id == ACTOR_EN_TEST) {
        auto* stalfos = reinterpret_cast<EnTest*>(target);
        return stalfos->actionFunc == EnTest_SlashDown && stalfos->skelAnime.curFrame < 7.0f;
    }
    return Casting(target);
}

bool GuardUp(const Actor* target) {
    switch (target->id) {
        case ACTOR_EN_TEST:
            return reinterpret_cast<const EnTest*>(target)->unk_7DE != 0;
        case ACTOR_EN_WF:
            return reinterpret_cast<const EnWf*>(target)->action == WOLFOS_ACTION_BLOCKING;
        case ACTOR_EN_BB: {
            const auto* bubble = reinterpret_cast<const EnBb*>(target);
            return bubble->actionFunc == EnBb_Green && bubble->actionState == GreenFlameOn &&
                   bubble->flameScaleX >= 20.0f;
        }
        default:
            return false;
    }
}

bool FreshMagicGuard(const Actor* target) {
    return target && target->id == ACTOR_EN_BB && GuardUp(target) &&
           reinterpret_cast<const EnBb*>(target)->actionVar2 > 1;
}

bool MagicGuardDown(const Actor* target) {
    if (!target || target->id != ACTOR_EN_BB) return false;
    const auto& bubble = *reinterpret_cast<const EnBb*>(target);
    return bubble.actionFunc == EnBb_Green && bubble.actionState == GreenFlameOff && bubble.timer > 0;
}

bool IsDispelShot(u8 action) {
    return action == TESS_ACTION_L25 || action == TESS_ACTION_L70;
}

bool IsRauruFieldDispel(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_RAURU && !f.burst && !Tesseract_TrialRunning() &&
           (IsDispelShot(f.action) || f.action == TESS_ACTION_L55);
}

bool CanFollowDispel(PlayState* play, const Fighter& f, const Actor* target) {
    return f.dispelled == target && play->gameplayFrames - f.dispelFrame <= DispelFollowupTicks &&
           MagicGuardDown(target);
}

void UpdateSuppression(PlayState* play, Fighter& f) {
    Actor* guard = f.suppressedGuard;
    const u32 age = play->gameplayFrames - f.suppressionFrame;
    if (!guard || age == 0) return;
    if (!Tesseract_FieldCanTarget(play, guard) || (!f.shortenedSuppression && age > 2)) {
        f.suppressedGuard = nullptr;
        return;
    }
    auto& bubble = *reinterpret_cast<EnBb*>(guard);
    if (bubble.actionFunc != EnBb_Green) {
        f.suppressedGuard = nullptr;
        return;
    }
    if (f.shortenedSuppression) {
        if (bubble.actionState == GreenFlameOn) {
            // Resume the time left on the original buff when the native flame relights.
            bubble.actionVar2 = f.suppressedFlameTicks - SuppressMagicTicks - 1;
            f.suppressedGuard = nullptr;
        } else if (bubble.actionState != GreenFlameOff) {
            f.suppressedGuard = nullptr;
        }
    } else if (MagicGuardDown(guard)) {
        if (f.suppressedFlameTicks <= SuppressMagicTicks + 1) {
            // Its natural expiry falls inside the suppression, so keep its normal downtime at that point.
            bubble.timer += f.suppressedFlameTicks - 1;
            f.suppressedGuard = nullptr;
        } else {
            bubble.timer = SuppressMagicTicks;
            f.shortenedSuppression = true;
        }
    }
}

bool WeakToElement(const Actor* target, u32 attackDamageFlags) {
    constexpr u32 elementalDamage = DMG_FIRE | DMG_ARROW_ICE | DMG_MAGIC_ICE | DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT;
    const DamageTable* table = target->colChkInfo.damageTable;
    if (!table || !std::has_single_bit(attackDamageFlags) || !(attackDamageFlags & elementalDamage)) {
        return false;
    }
    // Native table entries store health damage in the low nibble. Use the normal projectile as the baseline.
    return (table->table[std::countr_zero(attackDamageFlags)] & 0xF) >
           (table->table[std::countr_zero(static_cast<u32>(DMG_ARROW_NORMAL))] & 0xF);
}

bool Grouped(PlayState* play, Actor* target) {
    if (Actor* event = Tesseract_FindEventTarget(play, target);
        event && Math_Vec3f_DistXYZ(&event->world.pos, &target->world.pos) < 100) return true;
    for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
        if (other != target && Tesseract_FieldCanTarget(play, other) &&
            Math_Vec3f_DistXYZ(&other->world.pos, &target->world.pos) < 100 && Clear(play, other->focus.pos, target->focus.pos)) {
            return true;
        }
    }
    return false;
}

bool IsCaster(int id) {
    return id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_RUTO || id == TESS_RECRUIT_NAVI;
}

bool IsNaviAllyWard(u8 id, u8 action) {
    return id == TESS_RECRUIT_NAVI && (action == TESS_ACTION_L70 || action == TESS_ACTION_L100);
}

bool IsRauruWard(u8 id, u8 action) {
    return id == TESS_RECRUIT_RAURU && (action == TESS_ACTION_L10 || action == TESS_ACTION_L40);
}

bool IsWardTechnique(u8 id, u8 action, bool burst) {
    switch (id) {
        case TESS_RECRUIT_RAURU: return Tesseract_TrialRunning() && IsRauruWard(id, action);
        case TESS_RECRUIT_RUTO: return action == TESS_ACTION_L55;
        case TESS_RECRUIT_NAVI:
            return !burst && (Tesseract_TrialNeeds(id, TESS_TRIAL_WARD) || action == TESS_ACTION_PERSONAL);
        default: return false;
    }
}

bool IsRadiantShot(const Fighter& f) {
    return !f.burst && (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_PERSONAL) &&
           Tesseract_CanUseTechnique(TESS_RECRUIT_RAURU, TESS_ACTION_PERSONAL);
}

bool HasFieldMastery(const Fighter& f) {
    return !f.burst && !f.down && f.actor.colChkInfo.health && !Tesseract_TrialRunning() &&
           Tesseract_IsInParty(f.kit->id) && Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_MASTERY);
}

bool IsMasterySignature(const Fighter& f) {
    return (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_PERSONAL) && HasFieldMastery(f);
}

u16 ManaCost(int id, u8 action) {
    if (!IsCaster(id) || action == TESS_ACTION_BASIC || action == TESS_ACTION_SIGNATURE) {
        return 0;
    }
    const u16 base = action == TESS_ACTION_L100 ? 8 : 3;
    const bool damaging = (id == TESS_RECRUIT_RAURU && (action == TESS_ACTION_PERSONAL || action == TESS_ACTION_L55)) ||
                          (id == TESS_RECRUIT_RUTO && (action == TESS_ACTION_L70 || action == TESS_ACTION_L100));
    return base + (damaging && !Tesseract_TrialRunning() ? TesseractGear::AttackManaSurcharge(id) : 0);
}

bool PreparingSupport(u8 id, u8 action) {
    return IsRauruWard(id, action) || IsNaviAllyWard(id, action) ||
           (id == TESS_RECRUIT_RUTO && (action == TESS_ACTION_L10 || action == TESS_ACTION_L55)) ||
           action == TESS_ACTION_REVIVE;
}

void ProtectedAlly(Fighter& f) {
    if (f.cooldown && !f.burst && !Tesseract_TrialRunning() &&
        SuffixBonus(f.kit->id, UncommonSuffix::RestedHand)) {
        f.protectRecovery = true;
    }
}

bool PouchReady(PlayState* play) {
    Player* player = GET_PLAYER(play);
    return gSaveContext.ship.tesseract.redPotionAssigned && Tesseract_RedPotionStock() &&
           Player_ActionToBottle(player, player->itemAction) < 0 && Player_GetBottleHeld(player) < 0;
}

bool CombatNearby(PlayState* play, Fighter& f, bool includeBosses = false) {
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (CanReach(play, f, foe, 450)) return true;
    }
    if (includeBosses) {
        Vec3f origin = Origin(f);
        for (Actor* boss = play->actorCtx.actorLists[ACTORCAT_BOSS].head; boss; boss = boss->next) {
            if (!boss->init && boss->update && (boss->flags & ACTOR_FLAG_HOSTILE) &&
                (boss->room < 0 || boss->room == play->roomCtx.curRoom.num) &&
                Math_Vec3f_DistXYZ(&origin, &boss->focus.pos) <= 450.0f && Clear(play, origin, boss->focus.pos)) {
                return true;
            }
        }
    }
    return CanReach(play, f, Tesseract_FindEventTarget(play, &f.actor), 450);
}

Actor* RecoveryAlly(PlayState* play, Fighter& f, u8 id, bool revive, TesseractFighterSheet& sheet) {
    if (id == f.kit->id || (id && !Tesseract_IsInParty(id)) ||
        (!id && (revive || gSaveContext.healthAccumulator))) {
        return nullptr;
    }
    Actor* ally = id ? Tesseract_ActiveCompanion(id, revive) : &GET_PLAYER(play)->actor;
    if (!ally || ally->init || !ally->update || (ally->room >= 0 && ally->room != play->roomCtx.curRoom.num) ||
        !Tesseract_GetFighterSheet(id, &sheet) || (revive ? sheet.currentHp != 0 :
                                                sheet.currentHp <= 0 || sheet.currentHp >= sheet.hp)) {
        return nullptr;
    }
    Vec3f from = Origin(f);
    Vec3f to = ally->world.pos;
    if (id != TESS_RECRUIT_NAVI) to.y += 28.0f;
    return Math_Vec3f_DistXYZ(&from, &to) <= 145.0f && Clear(play, from, to) ? ally : nullptr;
}

bool VisibleInRoom(PlayState* play, const Actor* actor) {
    return actor && !actor->init && actor->update && actor->draw && actor->isDrawn &&
           (actor->room < 0 || actor->room == play->roomCtx.curRoom.num);
}

bool CanBait(PlayState* play, Fighter& sheik, Actor* foe) {
    return VisibleInRoom(play, foe) && foe->id == ACTOR_EN_TEST && !foe->freezeTimer && WindingUp(foe) &&
           Actor_WorldDistXZToActor(&sheik.actor, foe) <= 72.0f &&
           std::fabs(foe->world.pos.y - sheik.actor.world.pos.y) <= 38.0f;
}

bool IsWoundedFeint(u8 fighter, u8 action) {
    return (fighter == TESS_RECRUIT_IMPA && action == TESS_ACTION_L55) ||
           (fighter == TESS_RECRUIT_SHEIK && action == TESS_ACTION_L70);
}

Actor* WoundedFeintAlly(PlayState* play, Fighter& f, Actor* foe, const Actor* committed = nullptr) {
    if (f.recovery || !VisibleInRoom(play, foe) || foe->category != ACTORCAT_ENEMY ||
        foe->id != ACTOR_EN_TEST || foe->freezeTimer || !CanReach(play, f, foe, committed ? 88.0f : f.kit->range)) return nullptr;
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    if (stalfos.actionFunc != EnTest_SlashDown) return nullptr;
    // Native SlashDown stops tracking Link at frame 4, before the active sword sweep.
    if (!committed && (stalfos.skelAnime.curFrame < 4.0f || stalfos.skelAnime.curFrame >= 7.0f ||
        Actor_WorldDistXZToActor(&f.actor, foe) > 72.0f ||
        std::fabs(f.actor.world.pos.y - foe->world.pos.y) > 38.0f)) return nullptr;

    const bool screen = f.kit->id == TESS_RECRUIT_SHEIK;
    const s16 decoyYaw = Actor_WorldYawTowardActor(foe, &f.actor);
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 ids[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    for (u8 id : ids) {
        if (id == TESS_RECRUIT_NAVI) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = RecoveryAlly(play, f, id, false, sheet);
        if ((committed && ally != committed) || !VisibleInRoom(play, ally) ||
            Actor_WorldDistXZToActor(foe, ally) > (screen ? 88.0f : 90.0f) ||
            std::fabs(ally->world.pos.y - foe->world.pos.y) > 38.0f ||
            !Clear(play, foe->focus.pos, ally->focus.pos)) continue;
        const s16 allyYaw = Actor_WorldYawTowardActor(foe, ally);
        const s16 incoming = allyYaw - foe->shape.rot.y;
        const s16 diverted = allyYaw - (committed ? foe->shape.rot.y : decoyYaw);
        if ((committed || std::abs(static_cast<int>(incoming)) <= (screen ? 0x3000 : 0x27FF)) &&
            std::abs(static_cast<int>(diverted)) > (screen ? 0x5200 : 0x3000)) return ally;
    }
    return nullptr;
}

void ClearWoundedFeint(Fighter& f) {
    f.feintAlly = f.baited = nullptr;
    f.recentFeint = 0;
}

bool IsRutoWaterAttack(u8 action) {
    return action == TESS_ACTION_L70 || action == TESS_ACTION_L100;
}

bool IsRutoFieldWater(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning() && IsRutoWaterAttack(f.action);
}

bool CanTakeRutoWater(PlayState* play, const Actor* target) {
    if (!Tesseract_FieldCanTarget(play, target) || target->category != ACTORCAT_ENEMY ||
        !target->colChkInfo.health || !target->colChkInfo.damageTable) {
        return false;
    }
    const auto& table = target->colChkInfo.damageTable->table;
    // Native damage entries pack the damage amount in the low nibble.
    return table[std::countr_zero(static_cast<u32>(DMG_HOOKSHOT))] &&
           (table[std::countr_zero(static_cast<u32>(DMG_ARROW_NORMAL))] & 0xF);
}

bool RutoWaterTarget(PlayState* play, Fighter& ruto, Actor* target) {
    return target && play->gameplayFrames - ruto.tetherFrame <= ruto.tetherWindow &&
           std::find(ruto.tethered.begin(), ruto.tethered.end(), target) != ruto.tethered.end() &&
           VisibleInRoom(play, target) && CanTakeRutoWater(play, target) && CanReach(play, ruto, target, ruto.kit->range);
}

bool RutoSweepTarget(PlayState* play, Fighter& ruto, Actor* target) {
    if (!RutoWaterTarget(play, ruto, target)) return false;
    Actor* anchor = ruto.target;
    return target == anchor || (RutoWaterTarget(play, ruto, anchor) &&
           Math_Vec3f_DistXYZ(&anchor->focus.pos, &target->focus.pos) <= CurrentSweepRadius &&
           Clear(play, anchor->focus.pos, target->focus.pos));
}

bool RutoWaterBlocked(const PlayState* play, const Actor* receiver) {
    // These actors discard a body hit if their own native guard bounced during the collision pass.
    switch (receiver->id) {
        case ACTOR_EN_WF:
            // Plated already rejects the matching attack in collision order and accepts other body hits.
            if (Tesseract_CreatureAffix(receiver) == TESS_CREATURE_PLATED) return false;
            break;
        case ACTOR_EN_AM:
        case ACTOR_EN_DODONGO:
        case ACTOR_EN_GELDB:
        case ACTOR_EN_IK:
        case ACTOR_EN_MB:
        case ACTOR_EN_PEEHAT:
        case ACTOR_EN_TEST: break;
        default: return false;
    }
    const auto& collision = play->colChkCtx;
    for (s32 i = 0; i < collision.colACCount; ++i) {
        const Collider* guard = collision.colAC[i];
        if (guard && guard->actor == receiver && (guard->acFlags & AC_BOUNCED)) return true;
    }
    return false;
}

// The damage callback has already admitted a positive soft collider element.
bool LightHitDealsDamage(const PlayState* play, const Actor* foe) {
    if (foe->freezeTimer > 1 || RutoWaterBlocked(play, foe)) return false;
    const u8 effect = foe->colChkInfo.damageEffect;
    switch (foe->id) {
        case ACTOR_EN_TEST:
            // Native Stalfos discards another Light hit during its existing stun.
            return reinterpret_cast<const EnTest*>(foe)->unk_7C8 != 0xB;
        case ACTOR_EN_BB: {
            const auto& bubble = *reinterpret_cast<const EnBb*>(foe);
            constexpr u8 down = 3;
            constexpr u8 stunned = 4;
            if (bubble.action != down && foe->params >= ENBB_RED && (bubble.collider.base.atFlags & AT_BOUNCED)) {
                return false;
            }
            return effect == 0x8 ? bubble.action != stunned : bubble.action != down || bubble.timer < 190;
        }
        case ACTOR_EN_IK: {
            const auto& knuckle = *reinterpret_cast<const EnIk*>(foe);
            // Armored Knuckles ignore the native Light Arrow reaction until their armor breaks.
            return knuckle.unk_2F8 != 2 && knuckle.unk_2F8 != 3 &&
                   effect != 0 && effect != 0xD && (effect != 0xE || knuckle.armorStatusFlag);
        }
        case ACTOR_EN_TITE:
            return Tesseract_TektiteBodyTakesDamage(&reinterpret_cast<const EnTite*>(foe)->collider.base);
        default:
            return true;
    }
}

bool IsShadowPass(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_IMPA && f.burst && f.action == TESS_ACTION_SIGNATURE;
}

bool IsImpaFlank(Actor& target, Vec3f position) {
    const s16 angle = Actor_WorldYawTowardPoint(&target, &position) - target.shape.rot.y;
    return std::abs(static_cast<int>(angle)) > 0x3000;
}

bool HazardousFloor(PlayState* play, CollisionPoly* poly, s32 bg);

bool ImpaGroundRoute(PlayState* play, Vec3f start, Vec3f& end) {
    const float distance = Math_Vec3f_DistXZ(&start, &end);
    if (distance < 5.0f || distance > 72.0f) return false;
    const int steps = static_cast<int>(std::ceil(distance / 8.0f));
    Vec3f prior = start;
    for (int step = 0; step <= steps; ++step) {
        const float fraction = static_cast<float>(step) / steps;
        Vec3f point{ start.x + fraction * (end.x - start.x), prior.y + 19.0f,
                     start.z + fraction * (end.z - start.z) };
        CollisionPoly* poly;
        s32 bg;
        point.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &point);
        if (!poly || poly->normal.y < 0x4000 || std::fabs(point.y - start.y) > 16.0f ||
            std::fabs(point.y - prior.y) > 8.0f || HazardousFloor(play, poly, bg)) return false;
        const auto property = func_80041EA4(&play->colCtx, poly, bg);
        if (property == FLOOR_PROPERTY_5 || property == FLOOR_PROPERTY_12) return false;
        Vec3f from{ prior.x, prior.y + 19.0f, prior.z }, to{ point.x, point.y + 19.0f, point.z };
        if (!step) {
            if (std::fabs(point.y - start.y) > 2.0f) return false;
        } else {
            Vec3f hit;
            if (BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, true, true, true, false, &bg) ||
                BgCheck_EntitySphVsWall1(&play->colCtx, &hit, &point, &prior, 12.0f, &poly, 24.0f)) return false;
        }
        prior = point;
    }
    end = prior;
    return true;
}

Vec3f ImpaPositionAround(const Actor& target, s16 angle, float radius) {
    return { target.world.pos.x + Math_SinS(angle) * radius, target.world.pos.y,
             target.world.pos.z + Math_CosS(angle) * radius };
}

bool IsThrustCounter(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_IMPA && f.action == TESS_ACTION_L70 && !f.burst && !Tesseract_TrialRunning();
}

bool SpearWindingUp(const Actor& foe, int ticksNeeded) {
    if (foe.id != ACTOR_EN_MB || foe.freezeTimer) return false;
    const auto& moblin = reinterpret_cast<const EnMb&>(foe);
    return moblin.attack == 0 && moblin.timer3 >= ticksNeeded &&
           (moblin.actionFunc == EnMb_SpearGuardPrepareAndCharge || moblin.actionFunc == EnMb_SpearPatrolPrepareAndCharge);
}

bool ThrustCounterTarget(PlayState* play, Fighter& impa, Actor* foe, int ticksNeeded, Vec3f& aim) {
    if (!VisibleInRoom(play, foe) ||
        foe->category != ACTORCAT_ENEMY || !SpearWindingUp(*foe, ticksNeeded) ||
        !CanReach(play, impa, foe, impa.kit->range)) return false;
    Vec3f origin = Origin(impa);
    const s16 facing = Actor_WorldYawTowardPoint(foe, &origin) - foe->shape.rot.y;
    if (std::abs(static_cast<int>(facing)) >= 0x2400) return false;
    const auto& front = reinterpret_cast<const EnMb*>(foe)->frontShielding.elements[0].dim.vtx;
    // The native front tris were placed by the Moblin's draw.
    aim = { (front[1].x + front[2].x) * 0.5f, (front[1].y + front[2].y) * 0.5f,
            (front[1].z + front[2].z) * 0.5f };
    return Math_Vec3f_DistXYZ(&origin, &aim) <= impa.kit->range - 12.0f && Clear(play, origin, aim);
}

bool IsTwinIntercept(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_IMPA && f.action == TESS_ACTION_L100 && !f.burst && !Tesseract_TrialRunning();
}

bool ImpaInterceptPosition(PlayState* play, Actor& target, Vec3f at) {
    const float distance = Math_Vec3f_DistXZ(&at, &target.world.pos);
    const Vec3f body{ at.x, at.y + 31.0f, at.z };
    return distance >= 23.0f && distance <= 58.0f && std::fabs(at.y - target.world.pos.y) <= 22.0f &&
           Clear(play, body, target.focus.pos);
}

bool TwinInterceptRoute(PlayState* play, Fighter& impa, Actor* foe, Vec3f& first, Vec3f& second) {
    if (!VisibleInRoom(play, foe) || foe->category != ACTORCAT_ENEMY || !CanReach(play, impa, foe, impa.kit->range)) {
        return false;
    }
    const DamageTable* table = foe->colChkInfo.damageTable;
    if (!table || !(table->table[std::countr_zero(static_cast<u32>(DMG_SLASH_MASTER))] & 0xF)) return false;

    Vec3f from = impa.actor.world.pos;
    const s16 bearing = Actor_WorldYawTowardPoint(foe, &from);
    for (const int direction : { 1, -1 }) {
        first = ImpaPositionAround(*foe, bearing + direction * 0x1800, 40.0f);
        second = ImpaPositionAround(*foe, bearing + direction * 0x3800, 40.0f);
        if (ImpaGroundRoute(play, from, first) && ImpaInterceptPosition(play, *foe, first) &&
            ImpaGroundRoute(play, first, second) && ImpaInterceptPosition(play, *foe, second)) return true;
    }
    return false;
}

bool ShadowPassTarget(PlayState* play, const Actor* foe) {
    if (!VisibleInRoom(play, foe) || !Tesseract_FieldCanTarget(play, foe) || foe->category != ACTORCAT_ENEMY) return false;
    const DamageTable* table = foe->colChkInfo.damageTable;
    return !table || (table->table[std::countr_zero(static_cast<u32>(DMG_SLASH_MASTER))] & 0xF);
}

bool ShadowPassInReach(PlayState* play, Actor* foe, Vec3f at) {
    const Vec3f body{ at.x, at.y + 31.0f, at.z };
    return ShadowPassTarget(play, foe) && Math_Vec3f_DistXZ(&at, &foe->world.pos) <= 42.0f &&
           std::fabs(at.y - foe->world.pos.y) <= 22.0f && Clear(play, body, foe->focus.pos);
}

bool HoverPivotPosition(PlayState* play, Fighter& impa, Actor* foe, Vec3f& end) {
    if (impa.recovery || foe != impa.flanked || !VisibleInRoom(play, foe) ||
        play->gameplayFrames - impa.flankFrame > HoverPivotWindow ||
        !CanReach(play, impa, foe, impa.kit->range)) return false;
    Vec3f from = impa.actor.world.pos;
    if (!IsImpaFlank(*foe, from)) return false;
    const s16 bearing = Actor_WorldYawTowardPoint(foe, &from);
    const s16 facing = bearing - foe->shape.rot.y;
    const float radius = std::max(48.0f, Actor_WorldDistXZToActor(&impa.actor, foe) + 12.0f);
    end = ImpaPositionAround(*foe, bearing + (facing < 0 ? -0x1600 : 0x1600), radius);
    return Math_Vec3f_DistXZ(&from, &end) <= 52.0f && ImpaGroundRoute(play, from, end);
}

bool FindShadowPass(PlayState* play, Fighter& impa, Actor* foe, ShadowPassRoute& route) {
    if (!ShadowPassTarget(play, foe)) return false;
    Vec3f start = impa.actor.world.pos;
    const s16 bearing = Actor_WorldYawTowardPoint(foe, &start);
    bool found = false;
    for (const int direction : { 1, -1 }) {
        ShadowPassRoute candidate{};
        candidate.flank = ImpaPositionAround(*foe, bearing + direction * 0x3400, 36.0f);
        candidate.exit = ImpaPositionAround(*foe, bearing + direction * 0x5C00, 36.0f);
        if (!IsImpaFlank(*foe, candidate.flank) || !ImpaGroundRoute(play, start, candidate.flank) ||
            !ShadowPassInReach(play, foe, candidate.flank) ||
            !ImpaGroundRoute(play, candidate.flank, candidate.exit)) continue;
        float nearest = 42.0f;
        for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
            if (other == foe) continue;
            const float distance = Math_Vec3f_DistXZ(&candidate.exit, &other->world.pos);
            if (distance < nearest && distance < Math_Vec3f_DistXZ(&candidate.flank, &other->world.pos) &&
                ShadowPassInReach(play, other, candidate.exit)) {
                candidate.second = other;
                nearest = distance;
            }
        }
        if (!found || candidate.second) route = candidate;
        if (candidate.second) return true;
        found = true;
    }
    return found;
}

bool IsSheikCasterNeedle(u8 action) {
    return action == TESS_ACTION_L25 || action == TESS_ACTION_L55;
}

bool IsSheikFieldCasterNeedle(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_SHEIK && !f.burst && !Tesseract_TrialRunning() && IsSheikCasterNeedle(f.action);
}

bool ExposedCaster(Actor* foe) {
    return foe->id == ACTOR_EN_ANUBICE && !foe->freezeTimer && Casting(foe) &&
           foe->shape.yOffset == 0.0f && !reinterpret_cast<const EnAnubice*>(foe)->isKnockedback;
}

bool SheikCasterNeedleTarget(PlayState* play, Fighter& sheik, Actor* foe) {
    return VisibleInRoom(play, foe) && CanReach(play, sheik, foe, sheik.kit->range) && ExposedCaster(foe);
}

bool IsSheikFeintFollowup(u8 action) {
    return action == TESS_ACTION_L10 || action == TESS_ACTION_L40;
}

bool IsSheikFieldFeintFollowup(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_SHEIK && !f.burst && !Tesseract_TrialRunning() && IsSheikFeintFollowup(f.action);
}

bool SheikFeintFollowupTarget(PlayState* play, Fighter& sheik, Actor* foe, u8 action) {
    return !sheik.baited && foe && foe == sheik.feintTarget && foe->id == ACTOR_EN_TEST &&
           play->gameplayFrames - sheik.feintFrame <= SheikFeintWindow && VisibleInRoom(play, foe) &&
           CanReach(play, sheik, foe, action == TESS_ACTION_L40 ? FeintStrikeRange : sheik.kit->range);
}

bool IsTwinNeedles(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_SHEIK && f.action == TESS_ACTION_L100 && !f.burst && !Tesseract_TrialRunning();
}

bool ExposedForTwinNeedles(PlayState* play, Fighter& sheik, Actor* foe) {
    if (!VisibleInRoom(play, foe) || !CanReach(play, sheik, foe, sheik.kit->range)) return false;
    if (foe->freezeTimer || GuardUp(foe) || (foe->colorFilterTimer && (foe->colorFilterParams & 0x4000))) return false;
    if (foe->id == ACTOR_EN_TEST) {
        const auto action = reinterpret_cast<const EnTest*>(foe)->actionFunc;
        const bool feint = foe == sheik.feintTarget && play->gameplayFrames - sheik.feintFrame <= SheikFeintWindow;
        return (action == EnTest_SlashDown && feint) ||
               action == EnTest_SlashDownEnd || action == EnTest_Recoil || action == EnTest_Stunned;
    }
    if (foe->id == ACTOR_EN_WF) {
        const int action = reinterpret_cast<const EnWf*>(foe)->action;
        return action == WOLFOS_ACTION_STUNNED || action == WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH;
    }
    return false;
}

Actor* SecondNeedleTarget(PlayState* play, Fighter& sheik, const Actor* first) {
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe != first && ExposedForTwinNeedles(play, sheik, foe)) return foe;
    }
    return nullptr;
}

void ClearSheikFeint(Fighter& sheik) {
    sheik.baited = sheik.feintTarget = nullptr;
    sheik.recentFeint = 0;
}

bool BiggoronField(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_BIGGORON && !f.burst && !Tesseract_TrialRunning();
}

bool IsGuardSweep(const Fighter& f) {
    return BiggoronField(f) && f.action == TESS_ACTION_L25;
}

bool BiggoronReaction(u8 action) {
    return action == TESS_ACTION_L55 || action == TESS_ACTION_L70;
}

bool ForgeCleave(u8 action) {
    return action == TESS_ACTION_SIGNATURE || action == TESS_ACTION_PERSONAL || action == TESS_ACTION_L40;
}

bool BiggoronGuardUp(const Actor* foe) {
    if (foe->id == ACTOR_EN_IK) {
        // The native Iron Knuckle registers its hard shield in block state 9.
        return reinterpret_cast<const EnIk*>(foe)->unk_2F8 == 9;
    }
    return (foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF) && GuardUp(foe);
}

bool ExposedIronKnuckle(const Actor* foe) {
    return foe->id == ACTOR_EN_IK && (foe->params & 0xFF) != 0 &&
           (reinterpret_cast<const EnIk*>(foe)->armorStatusFlag & 1);
}

bool ForgeBodyAvailable(const Actor* foe) {
    if (foe->id == ACTOR_EN_IK) {
        // Wait for the armor-loss stagger to finish and for the native body hurtbox to return.
        const auto& knuckle = *reinterpret_cast<const EnIk*>(foe);
        return !foe->colorFilterTimer && knuckle.unk_2F8 > 3 && !BiggoronGuardUp(foe);
    }
    return !GuardUp(foe) && !(foe->colorFilterTimer && (foe->colorFilterParams & 0x4000));
}

bool ForgeFollowupTarget(PlayState* play, Fighter& f, Actor* foe) {
    return foe && foe == f.forge.target && VisibleInRoom(play, foe) && CanReach(play, f, foe, f.kit->range) &&
           ForgeBodyAvailable(foe);
}

GuardSweep SelectGuardSweep(PlayState* play, Fighter& f, Actor* foe, bool releasing);

bool BiggoronOrderTarget(PlayState* play, Fighter& f, Actor* foe, u8 action) {
    if (action == TESS_ACTION_L25 && !Tesseract_TrialRunning()) {
        return !f.cooldown && SelectGuardSweep(play, f, foe, false).ally;
    }
    if (action == TESS_ACTION_L40) {
        return CanReach(play, f, foe, 450) && VisibleInRoom(play, foe) && BiggoronGuardUp(foe);
    }
    if (action != TESS_ACTION_L55 && action != TESS_ACTION_L70 && action != TESS_ACTION_L100) {
        return CanReach(play, f, foe, 450);
    }
    if (f.recovery || !CanReach(play, f, foe, f.kit->range) || !VisibleInRoom(play, foe)) return false;
    if (action == TESS_ACTION_L55) return f.setFeetContact && f.recentBlock && f.blockedThreat == foe;
    if (!ExposedIronKnuckle(foe) || !ForgeBodyAvailable(foe)) return false;
    if (action == TESS_ACTION_L70) return f.forge.phase == ForgePhase::Seam && f.forge.target == foe;
    Vec3f above = foe->focus.pos;
    above.y += QuarryOverheadHeight;
    return Clear(play, Origin(f), above) && Clear(play, above, foe->focus.pos);
}

Actor* NearbyWardAlly(PlayState* play, Fighter& f, u8 id, TesseractFighterSheet& sheet) {
    Actor* ally = id == TESS_RECRUIT_NONE ? &GET_PLAYER(play)->actor :
                  Tesseract_IsInParty(id) ? Tesseract_ActiveCompanion(id) : nullptr;
    if (!VisibleInRoom(play, ally) || !Tesseract_GetFighterSheet(id, &sheet) || sheet.currentHp <= 0 ||
        Actor_WorldDistXZToActor(&f.actor, ally) > 83 || std::fabs(f.actor.world.pos.y - ally->world.pos.y) > 60) {
        return nullptr;
    }
    Vec3f body = ally->world.pos;
    body.y += 28.0f;
    return Clear(play, Origin(f), body) ? ally : nullptr;
}

bool IsMirrorReturn(u8 action) {
    return action == TESS_ACTION_L40 || action == TESS_ACTION_L100;
}

bool IsNabooruMirror(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() && IsMirrorReturn(f.action);
}

Actor* IncomingMirrorFire(PlayState* play, Fighter& f, Actor* caster) {
    const bool twin = EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::TwinReflection);
    if (!VisibleInRoom(play, caster) || caster->id != ACTOR_EN_ANUBICE || !Tesseract_FieldCanTarget(play, caster) ||
        (!twin && !CanReach(play, f, caster, MirrorReturnRange)) ||
        Actor_WorldDistXZToActor(&f.actor, caster) > MirrorReturnRange) return nullptr;

    TesseractFighterSheet sheet{};
    Actor* lead = NearbyWardAlly(play, f, TESS_RECRUIT_NONE, sheet);
    Vec3f mouth = reinterpret_cast<EnAnubice*>(caster)->fireballPos;
    for (Actor* ball = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; ball; ball = ball->next) {
        if (ball->id != ACTOR_EN_ANUBICE_FIRE || ball->params != 0 || !VisibleInRoom(play, ball)) continue;
        const auto& fire = *reinterpret_cast<EnAnubiceFire*>(ball);
        const auto& velocity = ball->velocity;
        const float speedSquared = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z;
        if (!fire.unk_15A || speedSquared < 1.0f || !(fire.cylinder.base.atFlags & AT_TYPE_ENEMY) ||
            (fire.cylinder.base.atFlags & (AT_HIT | AT_BOUNCED))) continue;

        // Anubis spawns the fireball without a parent. Match its original spawn to the casting mouth.
        Vec3f spawn = ball->home.pos;
        spawn.y -= 15.0f;
        const float distance = Math_Vec3f_DistXYZ(&spawn, &mouth);
        if (distance > 48.0f || (!twin && !Clear(play, ball->world.pos, caster->focus.pos))) continue;
        bool belongsToCaster = true;
        for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
            if (other == caster || other->id != ACTOR_EN_ANUBICE || !Tesseract_FieldCanTarget(play, other)) continue;
            Vec3f otherMouth = reinterpret_cast<EnAnubice*>(other)->fireballPos;
            if (Math_Vec3f_DistXYZ(&spawn, &otherMouth) <= distance + 8.0f) {
                belongsToCaster = false;
                break;
            }
        }
        if (!belongsToCaster) continue;

        for (Actor* ally : { &f.actor, lead }) {
            if (!ally) continue;
            Vec3f body = ally->world.pos;
            body.y += 22.0f;
            const Vec3f delta{ body.x - ball->world.pos.x, body.y - ball->world.pos.y, body.z - ball->world.pos.z };
            const float ticks = (delta.x * velocity.x + delta.y * velocity.y + delta.z * velocity.z) / speedSquared;
            if (ticks < -0.75f || ticks > std::min(9.0f, static_cast<float>(fire.unk_15A))) continue;
            Vec3f nearest{ ball->world.pos.x + ticks * velocity.x, ball->world.pos.y + ticks * velocity.y,
                           ball->world.pos.z + ticks * velocity.z };
            if (Math_Vec3f_DistXYZ(&nearest, &body) < 32.0f && Clear(play, ball->world.pos, body)) return ball;
        }
    }
    return nullptr;
}

void Spark(PlayState* play, Vec3f point, Color_RGBA8 color);

Actor* MirrorReturnTarget(PlayState* play, Fighter& f, Vec3f at) {
    if (!VisibleInRoom(play, f.target) || !Tesseract_FieldCanTarget(play, f.target) ||
        Actor_WorldDistXZToActor(&f.actor, f.target) > MirrorReturnRange) return nullptr;
    if (Clear(play, at, f.target->focus.pos)) {
        return CanReach(play, f, f.target, MirrorReturnRange) ? f.target : nullptr;
    }
    if (!EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::TwinReflection)) return nullptr;
    Actor* best = nullptr;
    float closest = MirrorReturnRange;
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe == f.target || !Tesseract_FieldCanTarget(play, foe) || !VisibleInRoom(play, foe) ||
            Tesseract_IsEventTarget(foe)) continue;
        const float range = Math_Vec3f_DistXYZ(&at, &foe->focus.pos);
        if (range >= closest || !Clear(play, at, foe->focus.pos)) continue;
        closest = range;
        best = foe;
    }
    return best;
}

void GiveSolarWard(PlayState* play, Fighter& f) {
    if (Tesseract_TrialRunning() || !EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::SolarAegis)) return;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    AllyWard ward{};
    float closest = 83.0f;
    for (u8 id : { static_cast<u8>(TESS_RECRUIT_NONE), party[0], party[1] }) {
        if (id == TESS_RECRUIT_NABOORU) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = NearbyWardAlly(play, f, id, sheet);
        if (!ally) continue;
        const float distance = Actor_WorldDistXZToActor(&f.actor, ally);
        const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(&f.actor, ally) - f.actor.shape.rot.y);
        if (distance >= closest || std::abs(static_cast<int>(angle)) > 0x4800) continue;
        ward.charges[0].ally = ally;
        ward.charges[0].id = id;
        ward.ticks = 65;
        closest = distance;
    }
    if (ward.ticks) {
        f.solarWard = ward;
        Spark(play, ward.charges[0].ally->focus.pos, f.kit->color);
    }
}

void ReflectAnubisFireball(EnAnubiceFire& fire, Vec3f velocity) {
    fire.actor.params = 1;
    fire.cylinder.base.atFlags &= ~(AT_HIT | AT_BOUNCED | AT_TYPE_ENEMY);
    fire.cylinder.base.atFlags |= AT_TYPE_PLAYER;
    fire.cylinder.info.toucher.dmgFlags = DMG_ARROW_FIRE;
    fire.unk_15A = 30;
    fire.actor.velocity = velocity;
}

void ResolveMirrorReturn(PlayState* play, Fighter& f) {
    if (!f.mirrorPending) return;
    Actor* ball = f.mirrorProjectile;
    f.mirrorPending = false;
    f.mirrorProjectile = nullptr;
    const u8 id = f.kit->id;
    const bool aimed = IsNabooruMirror(f);
    if (aimed) f.guarding = 0;
    if (id != TESS_RECRUIT_NABOORU || f.burst || Tesseract_TrialRunning() || !FieldActive(play) || regrouping ||
        !Tesseract_IsInParty(id) || !Tesseract_CanUseTechnique(id, f.action) || !VisibleInRoom(play, ball) ||
        ball->id != ACTOR_EN_ANUBICE_FIRE || ball->params != 0) return;

    auto& fire = *reinterpret_cast<EnAnubiceFire*>(ball);
    const u8 flags = fire.cylinder.base.atFlags;
    if (!fire.unk_15A || !(flags & AT_TYPE_ENEMY) || (flags & (AT_HIT | AT_BOUNCED))) return;
    if (!aimed) {
        const auto velocity = fire.actor.velocity;
        ReflectAnubisFireball(fire, { -velocity.x, -velocity.y, -velocity.z });
        f.guarding = 0;
        f.recentBlock = 18;
    } else {
        Vec3f at = ball->world.pos;
        Actor* destination = MirrorReturnTarget(play, f, at);
        if (!destination) return;
        Vec3f aim = destination->focus.pos;
        const float distance = Math_Vec3f_DistXYZ(&at, &aim);
        if (distance < 1.0f) return;
        const Vec3f direction{ aim.x - at.x, aim.y - at.y, aim.z - at.z };
        if (f.action == TESS_ACTION_L40) {
            const float step = 15.0f / distance;
            ReflectAnubisFireball(fire, { direction.x * step, direction.y * step, direction.z * step });
        } else {
            // Spend the fireball at contact and send its power along the clear lane to its caster.
            fire.cylinder.base.atFlags &= ~(AT_HIT | AT_BOUNCED | AT_TYPE_ENEMY);
            fire.unk_15A = 0;
            fire.actor.velocity = {};
            f.attack.info.toucher.dmgFlags = DMG_ARROW_FIRE;
            f.target = destination;
            f.shot = at;
            f.flight = static_cast<int>(std::ceil(distance / 12.0f));
            f.velocity = { direction.x / f.flight, direction.y / f.flight, direction.z / f.flight };
        }
    }
    if (HasFieldMastery(f)) f.temperedGuard = TemperedGuardTicks;
    GiveSolarWard(play, f);
    if (aimed) Audio_PlayActorSound2(ball, NA_SE_IT_SHIELD_REFLECT_SW);
    Spark(play, f.mirrorHit, f.kit->color);
    Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
}

Actor* LivingWardAlly(PlayState* play, u8 id) {
    Actor* ally = id == TESS_RECRUIT_NONE ? &GET_PLAYER(play)->actor :
                  Tesseract_IsInParty(id) ? Tesseract_ActiveCompanion(id) : nullptr;
    return ally && !ally->init && ally->update && (ally->room < 0 || ally->room == play->roomCtx.curRoom.num) &&
                   (id == TESS_RECRUIT_NONE ? gSaveContext.health > 0 : ally->colChkInfo.health > 0) ? ally : nullptr;
}

bool LiveAnsweredCall(PlayState* play, const Fighter& ruto) {
    const auto& call = ruto.answeredCall;
    return call.ticks && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && play->sceneNum == call.scene && play->roomCtx.curRoom.num == call.room &&
           LivingWardAlly(play, TESS_RECRUIT_RUTO) == &ruto.actor &&
           TesseractGear::WornAnsweredCallCopy() == call.copy;
}

bool LiveCircleGuard(PlayState* play) {
    return circleGuard.protection.recipient && !Tesseract_TrialRunning() && !play->roomCtx.status &&
           !play->transitionTrigger && !play->transitionMode && play->sceneNum == circleGuard.scene &&
           play->roomCtx.curRoom.num == circleGuard.protection.room &&
           LivingWardAlly(play, TESS_RECRUIT_NABOORU) == circleGuard.protection.recipient &&
           TesseractGear::WornCircleGuardCopy() == circleGuard.copy;
}

bool LiveLightReturns(PlayState* play) {
    const auto& grant = lightReturns;
    return grant.protection.recipient && !Tesseract_TrialRunning() && !play->roomCtx.status &&
           !play->transitionTrigger && !play->transitionMode && play->sceneNum == grant.scene &&
           play->roomCtx.curRoom.num == grant.protection.room &&
           LivingWardAlly(play, TESS_RECRUIT_RAURU) == grant.caster &&
           LivingWardAlly(play, grant.recipient) == grant.protection.recipient &&
           (grant.recipient != TESS_RECRUIT_NONE || !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_DEAD)) &&
           TesseractGear::WornLightReturnsCopy() == grant.copy;
}

bool LiveFieldResistance(PlayState* play, u8 id, const FieldResistanceGrant& grant) {
    return grant.recipient && grant.ticks && grant.room == play->roomCtx.curRoom.num &&
           LivingWardAlly(play, id) == grant.recipient;
}

bool FieldResistanceActive(PlayState* play, u8 id, const Actor* recipient, const FieldResistanceGrant& grant) {
    return recipient && grant.recipient == recipient && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->gameplayFrames != grant.frame && LiveFieldResistance(play, id, grant);
}

bool LiveGearDefense(PlayState* play, u8 id, const GearDefenseGrant& grant, u32 ticks) {
    if (!grant.recipient || grant.room != play->roomCtx.curRoom.num || play->gameplayFrames - grant.frame > ticks) {
        return false;
    }
    if (id == TESS_RECRUIT_NONE) return &GET_PLAYER(play)->actor == grant.recipient && gSaveContext.health > 0;
    return Tesseract_IsInParty(id) && Tesseract_ActiveCompanion(id, true) == grant.recipient &&
           !gSaveContext.ship.tesseract.fighters[id].downed;
}

bool GearDefenseActive(PlayState* play, u8 id, const Actor* recipient, const GearDefenseGrant& grant, u32 ticks) {
    return recipient && grant.recipient == recipient && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->gameplayFrames != grant.frame && LiveGearDefense(play, id, grant, ticks);
}

bool LiveCarefulReviveWard(PlayState* play) {
    const auto& ward = carefulReviveWard;
    return ward.grant.recipient && !Tesseract_TrialRunning() &&
           Tesseract_IsInParty(ward.grant.wearer) && TesseractGear::WornCarefulReviverCopy() == ward.grant.copy &&
           LiveGearDefense(play, ward.recipient, ward.grant, TesseractGear::CarefulReviveWardTicks) &&
           (!ward.contact || play->gameplayFrames - ward.contactFrame <= 1);
}

bool AbsorbCarefulReviveWard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                             const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = carefulReviveWard;
    if (ward.grant.recipient != receiver->actor || !LiveCarefulReviveWard(play) ||
        ward.grant.frame == play->gameplayFrames || receiver->shape != COLSHAPE_CYLINDER ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !attack->actor->update || (attack->actor->room >= 0 && attack->actor->room != ward.grant.room)) return false;
    if (ward.contact) {
        if (ward.contact != attack || ward.threat != attack->actor) return false;
    } else {
        ward.contact = attack;
        ward.threat = attack->actor;
        if (const auto* rauru = active[TESS_RECRUIT_RAURU]) Spark(play, hit, rauru->kit->color);
    }
    ward.contactFrame = play->gameplayFrames;
    return true;
}

bool LiveCounterspellWard(PlayState* play, const CounterspellWard& ward, u32 copy) {
    return ward.copy == copy && !Tesseract_TrialRunning() &&
           ward.room == play->roomCtx.curRoom.num &&
           play->gameplayFrames - ward.frame <= TesseractGear::CounterspellWardFrames &&
           LivingWardAlly(play, TESS_RECRUIT_SHEIK) == ward.wearer &&
           Tesseract_FieldCanTarget(play, ward.caster);
}

void ArmCounterspellWard(PlayState* play, const Fighter& sheik, const EnAnubice& caster) {
    if (!FieldActive(play) || Tesseract_TrialRunning() || sheik.burst ||
        LivingWardAlly(play, TESS_RECRUIT_SHEIK) != &sheik.actor ||
        sheik.attack.info.toucher.dmgFlags != DMG_SLINGSHOT ||
        sheik.attack.info.atHitInfo != &caster.collider.info ||
        caster.collider.base.ac != &sheik.actor || caster.collider.info.acHitInfo != &sheik.attack.info) return;
    if (const u32 copy = TesseractGear::WornCounterspellBellCopy()) {
        std::erase_if(counterspellWards, [&](const CounterspellWard& ward) { return ward.caster == &caster.actor; });
        counterspellWards.push_back({ &caster.actor, nullptr, &sheik.actor, play->gameplayFrames, copy,
                                      play->roomCtx.curRoom.num });
    }
}

void CancelAnubisCast(PlayState* play, const Fighter& sheik, EnAnubice& caster, bool exposedNeedle, bool bounced) {
    EnAnubice_SetupIdle(&caster, play);
    if (exposedNeedle) ArmCounterspellWard(play, sheik, caster);
    if (bounced || regrouping || !FieldActive(play) || Tesseract_TrialRunning() ||
        LivingWardAlly(play, TESS_RECRUIT_SHEIK) != &sheik.actor) return;

    const auto& body = caster.collider;
    const auto& attack = sheik.attack;
    if (attack.info.toucher.dmgFlags != DMG_SLINGSHOT ||
        (body.base.acFlags & (AC_HIT | AC_BOUNCED | AC_HARD | AC_NO_DAMAGE)) != AC_HIT ||
        (body.info.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        attack.base.actor != &sheik.actor || attack.info.atHit != &body.base ||
        attack.info.atHitInfo != &body.info || body.base.ac != &sheik.actor ||
        body.info.acHit != &attack.base || body.info.acHitInfo != &attack.info) return;

    if (TesseractGear::WornStingturn()) caster.stingturnRecastTimer = TesseractGear::StingturnRecastUpdates;
}

bool AbsorbCounterspellWard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                           const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto* sheik = active[TESS_RECRUIT_SHEIK];
    if (counterspellWards.empty() || !sheik || receiver != &sheik->body.base ||
        receiverInfo != &sheik->body.info || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense) {
        return false;
    }
    const auto found = std::find_if(counterspellWards.begin(), counterspellWards.end(),
                                    [attack](const CounterspellWard& ward) { return ward.fireball == attack->actor; });
    if (found == counterspellWards.end() || !LiveCounterspellWard(play, *found, TesseractGear::WornCounterspellBellCopy()) ||
        !attack->actor->update || attack->actor->id != ACTOR_EN_ANUBICE_FIRE ||
        attack->actor->params != 0 || (attack->actor->room >= 0 && attack->actor->room != found->room)) return false;
    const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(attack->actor);
    if (attack != &fire.cylinder.base || attackInfo != &fire.cylinder.info || !fire.unk_15A) return false;
    if (!found->absorbed) {
        found->absorbed = true;
        Spark(play, hit, sheik->kit->color);
    }
    return true;
}

bool CanReceiveBorrowedCourage(u8 fighter) {
    switch (fighter) {
        case TESS_RECRUIT_DARUNIA:
        case TESS_RECRUIT_IMPA:
        case TESS_RECRUIT_NABOORU:
        case TESS_RECRUIT_SHEIK:
        case TESS_RECRUIT_BIGGORON:
        case TESS_RECRUIT_COUNTERPART: return true;
        default: return false;
    }
}

bool AcceptedGearBodyHit(const Collider& body, const ColliderInfo& hit) {
    const Collider* attack = hit.acHit;
    return body.actor && attack && attack->actor && body.ac == attack->actor &&
           (attack->atFlags & AT_TYPE_ENEMY) && hit.acHitInfo &&
           !(body.acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) &&
           (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
}

bool LiveSteadyAlly(PlayState* play) {
    return steadyAlly.source && steadyAlly.recipient && !regrouping && !Tesseract_TrialRunning() &&
           play->gameplayFrames - steadyAlly.frame <= SteadyAllyWindow &&
           Tesseract_CanUseTechnique(TESS_RECRUIT_DARUNIA, TESS_ACTION_MASTERY) &&
           LivingWardAlly(play, TESS_RECRUIT_DARUNIA) == steadyAlly.source &&
           LivingWardAlly(play, steadyAlly.id) == steadyAlly.recipient;
}

bool HasSteadyAlly(PlayState* play, const Actor* target) {
    return target == steadyAlly.recipient && play->gameplayFrames != steadyAlly.frame && LiveSteadyAlly(play);
}

AllyWard SelectShieldStance(PlayState* play, Fighter& f) {
    AllyWard stance{};
    TesseractFighterSheet sheet{};
    Actor* lead = NearbyWardAlly(play, f, TESS_RECRUIT_NONE, sheet);
    if (!lead) return stance;
    for (u8 id : gSaveContext.ship.tesseract.activeParty) {
        if (id == TESS_RECRUIT_NONE || id == TESS_RECRUIT_NABOORU || id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = NearbyWardAlly(play, f, id, sheet);
        if (!ally) continue;
        stance.charges[0].ally = lead;
        stance.charges[0].id = TESS_RECRUIT_NONE;
        stance.charges[1].ally = ally;
        stance.charges[1].id = id;
        stance.ticks = ShieldStanceTicks;
        break;
    }
    return stance;
}

AllyWard SelectRauruWard(PlayState* play, Fighter& rauru, u8 action) {
    AllyWard ward{};
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 allies[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    const bool telegraphed = action == TESS_ACTION_L40;
    float lowestRatio = 0.5f;
    auto& charge = ward.charges[0];
    for (u8 id : allies) {
        // Anubis telegraphs a fireball aimed at the lead.
        if (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI || (telegraphed && id != TESS_RECRUIT_NONE)) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = NearbyWardAlly(play, rauru, id, sheet);
        if (!ally) continue;
        const float ratio = static_cast<float>(sheet.currentHp) / sheet.hp;
        if (!telegraphed && (ratio > lowestRatio || (ratio == lowestRatio && charge.ally))) continue;
        lowestRatio = ratio;
        charge.ally = ally;
        charge.id = id;
        ward.ticks = 65;
    }
    return ward;
}

bool RauruWardThreat(PlayState* play, Actor* foe, u8 action) {
    return VisibleInRoom(play, foe) && foe->id == ACTOR_EN_ANUBICE &&
           (action == TESS_ACTION_L10 || Casting(foe));
}

AllyWard SelectNaviWard(PlayState* play, Fighter& navi, u8 action) {
    AllyWard ward{};
    if (!VisibleInRoom(play, GET_PLAYER(play)->naviActor)) return ward;
    ward.aegis = action == TESS_ACTION_L100;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 allies[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    float lowestRatio = 0.5f;
    for (size_t i = 0; i < ARRAY_COUNT(allies); ++i) {
        const u8 id = allies[i];
        if (i != 0 && (id == TESS_RECRUIT_NONE || id == TESS_RECRUIT_NAVI || (i == 2 && id == allies[1]))) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = NearbyWardAlly(play, navi, id, sheet);
        if (!ally) continue;
        if (!ward.aegis) {
            const float ratio = static_cast<float>(sheet.currentHp) / sheet.hp;
            if (ratio > lowestRatio || (ratio == lowestRatio && ward.charges[0].ally)) continue;
            lowestRatio = ratio;
        }
        auto& charge = ward.charges[ward.aegis ? i : 0];
        charge.ally = ally;
        charge.id = id;
        ward.ticks = ward.aegis ? 110 : 65;
    }
    return ward;
}

bool AbsorbSolarWard(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                     const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = f.solarWard;
    auto& charge = ward.charges[0];
    if (!ward.ticks || f.down || charge.ally != receiver->actor || Tesseract_TrialRunning() ||
        !EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::SolarAegis) ||
        LivingWardAlly(play, TESS_RECRUIT_NABOORU) != &f.actor || LivingWardAlly(play, charge.id) != charge.ally ||
        (attack->atFlags & AT_BOUNCED) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense) return false;
    const u32 frame = play->gameplayFrames;
    Player* player = GET_PLAYER(play);
    if (charge.id == TESS_RECRUIT_NONE && (receiver != &player->cylinder.base || player->invincibilityTimer ||
        (ward.shieldContact && ward.shieldFrame == frame))) return false;
    if (charge.contact) {
        if (charge.contact != attack || charge.threat != attack->actor || frame - charge.contactFrame > 1) return false;
        charge.contactFrame = frame;
        return true;
    }
    charge.contact = attack;
    charge.threat = attack->actor;
    charge.contactFrame = frame;
    charge.hit = hit;
    charge.pending = true;
    return true;
}

bool AbsorbNaviWard(PlayState* play, Fighter& navi, const Collider* attack, const ColliderInfo* attackInfo,
                    const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = navi.naviWard;
    Player* player = GET_PLAYER(play);
    if (!ward.ticks || Tesseract_TrialRunning() || navi.down || !Tesseract_IsInParty(TESS_RECRUIT_NAVI) ||
        navi.actor.room != play->roomCtx.curRoom.num || !VisibleInRoom(play, player->naviActor) ||
        !VisibleInRoom(play, attack->actor) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE)) {
        return false;
    }
    const u32 frame = play->gameplayFrames;
    if (receiver->actor == &player->actor && (player->invincibilityTimer != 0 ||
        (ward.shieldContact == attack && ward.shieldFrame == frame))) {
        return false;
    }
    auto charge = std::find_if(ward.charges.begin(), ward.charges.end(), [&](const AllyWard::Charge& candidate) {
        return candidate.ally == receiver->actor;
    });
    TesseractFighterSheet sheet{};
    if (charge == ward.charges.end() || !WardChargeActive(ward, *charge) ||
        NearbyWardAlly(play, navi, charge->id, sheet) != charge->ally) return false;
    // An active slash or projectile can overlap the same body for several collision passes.
    if (charge->contact) {
        if (charge->contact != attack || charge->threat != attack->actor || frame - charge->contactFrame > 1) return false;
        charge->contactFrame = frame;
        return true;
    }
    const auto& touch = attackInfo->toucher;
    const int damage = touch.damage - receiverInfo->bumper.defense;
    const bool severeEffect = touch.effect == HIT_SPECIAL_EFFECT_FIRE || touch.effect == HIT_SPECIAL_EFFECT_ICE ||
                              touch.effect == HIT_SPECIAL_EFFECT_ELECTRIC || touch.effect == HIT_SPECIAL_EFFECT_KNOCKBACK ||
                              Tesseract_CreatureHoardedFire(attack);
    if (damage <= 0 || (ward.aegis && damage < 0x10 && !severeEffect)) return false;
    charge->contact = attack;
    charge->threat = attack->actor;
    charge->contactFrame = frame;
    charge->hit = hit;
    charge->pending = true;
    charge->spell = attack->actor->id == ACTOR_EN_ANUBICE_FIRE && attack->actor->params == 0;
    return true;
}

bool AbsorbRauruWard(PlayState* play, Fighter& rauru, const Collider* attack, const ColliderInfo* attackInfo,
                     const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = rauru.spellWard;
    auto& charge = ward.charges[0];
    Actor* ball = attack->actor;
    if (!ward.ticks || charge.ally != receiver->actor || rauru.down ||
        rauru.actor.room != play->roomCtx.curRoom.num || !Tesseract_IsInParty(TESS_RECRUIT_RAURU) ||
        Tesseract_TrialRunning() || ball->id != ACTOR_EN_ANUBICE_FIRE || ball->params != 0 ||
        !VisibleInRoom(play, ball) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense) {
        return false;
    }
    const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(ball);
    if (attack != &fire.cylinder.base || !fire.unk_15A) return false;
    const u32 frame = play->gameplayFrames;
    if (charge.id == TESS_RECRUIT_NONE && (GET_PLAYER(play)->invincibilityTimer ||
        (ward.shieldContact == attack && ward.shieldFrame == frame))) {
        return false;
    }
    TesseractFighterSheet sheet{};
    if (NearbyWardAlly(play, rauru, charge.id, sheet) != charge.ally) return false;
    if (charge.pending) return charge.contact == attack && charge.contactFrame == frame;
    charge.contact = attack;
    charge.threat = ball;
    charge.contactFrame = frame;
    charge.hit = hit;
    charge.pending = true;
    return true;
}

void NoteWardShieldContact(PlayState* play, AllyWard& ward, const Collider* attack) {
    if (!ward.ticks) return;
    ward.shieldContact = attack;
    ward.shieldFrame = play->gameplayFrames;
    // The native body cylinder can be tested before the shield quad. Give priority to the real shield hit.
    auto& lead = ward.charges[0];
    if (lead.id == TESS_RECRUIT_NONE && lead.pending && lead.contact == attack &&
        lead.contactFrame == ward.shieldFrame) {
        lead.contact = nullptr;
        lead.threat = nullptr;
        lead.pending = false;
    }
}

void RestoreReturningChime(u8 wearer, u8 ally) {
    if (EquippedArtifact(wearer, ArtifactEffect::ReturningChime) && Tesseract_UseEncounterArtifact(wearer)) {
        Tesseract_RestoreMana(ally, 3);
    }
}

bool IsNabooruRiposte(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && f.action == TESS_ACTION_L55 &&
           !Tesseract_TrialRunning();
}

bool WaterGuardProjectile(PlayState* play, const Collider* attack) {
    const Actor* source = attack->actor;
    if (source->init || !source->update || (source->room >= 0 && source->room != play->roomCtx.curRoom.num)) {
        return false;
    }
    switch (source->id) {
        case ACTOR_EN_ANUBICE_FIRE: {
            const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(source);
            return source->params == 0 && fire.unk_15A && attack == &fire.cylinder.base;
        }
        case ACTOR_EN_NUTSBALL:
            return attack == &reinterpret_cast<const EnNutsball*>(source)->collider.base;
        case ACTOR_EN_OKUTA:
            return source->params == 0x10 && attack == &reinterpret_cast<const EnOkuta*>(source)->collider.base;
        default:
            return false;
    }
}

bool AbsorbRutoWaterGuard(PlayState* play, Fighter& ruto, const Collider* attack, const ColliderInfo* attackInfo,
                         const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = ruto.spellWard;
    auto& charge = ward.charges[0];
    Player* player = GET_PLAYER(play);
    Actor* ally = receiver->actor;
    const u32 frame = play->gameplayFrames;
    if (!ward.ticks || ruto.burst || regrouping || Tesseract_TrialRunning() ||
        !Tesseract_IsInParty(TESS_RECRUIT_RUTO) ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_RUTO, TESS_ACTION_L55) || ally == &ruto.actor ||
        (receiver->acFlags & AC_NO_DAMAGE) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !WaterGuardProjectile(play, attack)) {
        return false;
    }
    if (charge.pending) return charge.ally == ally && charge.contact == attack && charge.contactFrame == frame;
    // The native attack visits multiple receivers. Only Link's own shield can veto his body.
    u8 id = TESS_RECRUIT_NONE;
    if (ally == &player->actor) {
        if (receiver != &player->cylinder.base || player->invincibilityTimer ||
            (ward.shieldContact && ward.shieldFrame == frame)) return false;
    } else {
        if (receiver->shape != COLSHAPE_CYLINDER) return false;
        for (u8 member : gSaveContext.ship.tesseract.activeParty) {
            if (member && Tesseract_ActiveCompanion(member) == ally) {
                id = member;
                break;
            }
        }
        if (id == TESS_RECRUIT_NONE) return false;
    }
    TesseractFighterSheet sheet{};
    if (NearbyWardAlly(play, ruto, id, sheet) != ally) return false;
    charge = { ally, attack, attack->actor, frame, hit, id, true };
    return true;
}

bool ResolveWaterGuardPeerHit(PlayState* play, Fighter& ruto, const Collider* attack, const Actor* target) {
    auto& ward = ruto.spellWard;
    // A provisional Link contact can mask a peer until the native shield pass is complete.
    if (!ward.ticks || ward.charges[0].pending || !ward.shieldContact ||
        ward.shieldFrame != play->gameplayFrames || target == &GET_PLAYER(play)->actor) {
        return false;
    }

    const auto& collision = play->colChkCtx;
    for (s32 i = 0; i < collision.colACCount; ++i) {
        Collider* receiver = collision.colAC[i];
        if (!receiver || receiver->actor != target || receiver->shape != COLSHAPE_CYLINDER ||
            !(receiver->acFlags & AC_HIT) || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
            continue;
        }
        const auto& info = reinterpret_cast<ColliderCylinder*>(receiver)->info;
        if (receiver->ac != attack->actor || info.acHit != attack || !info.acHitInfo ||
            !(info.bumperFlags & BUMP_HIT)) {
            continue;
        }
        const auto& point = info.bumper.hitPos;
        const Vec3f hit = { static_cast<f32>(point.x), static_cast<f32>(point.y), static_cast<f32>(point.z) };
        if (AbsorbRutoWaterGuard(play, ruto, attack, info.acHitInfo, receiver, &info, hit)) {
            // The normal companion update treats even a zero-damage AC hit as a stagger.
            receiver->acFlags &= ~AC_HIT;
            return true;
        }
    }
    return false;
}

void CreditThirdCup(u8 caster, u32 paidCopy) {
    if (!paidCopy || Tesseract_TrialRunning()) return;
    auto* cup = TesseractGear::WornThirdCup(caster);
    if (!cup || cup->id != paidCopy) return;
    if (++cup->thirdCupSuccesses == TesseractGear::ThirdCupCastCount) {
        cup->thirdCupSuccesses = 0;
        Tesseract_RestoreMana(caster, TesseractGear::ThirdCupManaRefund);
    }
}

void ResolveRutoWaterGuard(PlayState* play, Fighter& ruto) {
    auto& ward = ruto.spellWard;
    if (!ward.ticks) return;
    if (ruto.burst || regrouping || Tesseract_TrialRunning()) {
        ward = {};
        return;
    }
    const auto charge = ward.charges[0];
    if (charge.pending && charge.threat && charge.threat->update && charge.contactFrame == play->gameplayFrames) {
        // A different ally can be protected even when Link bounces the same projectile.
        // Let the native projectile handle that bounce before its own update.
        if (!(charge.contact->atFlags & AT_BOUNCED)) {
            if (charge.threat->id == ACTOR_EN_ANUBICE_FIRE) {
                auto& fire = *reinterpret_cast<EnAnubiceFire*>(const_cast<Actor*>(charge.threat));
                fire.unk_15A = 0;
                fire.actor.velocity = {};
            } else {
                // Nuts and Octorok rocks use AT_HIT for their native impact.
                const_cast<Collider*>(charge.contact)->atFlags |= AT_HIT;
            }
        }
        Spark(play, charge.hit, ruto.kit->color);
        Tesseract_RecordContribution(TESS_RECRUIT_RUTO, TESS_OUTCOME_SUPPORT);
        CreditThirdCup(TESS_RECRUIT_RUTO, ward.thirdCupCopy);
        if (IsWardTechnique(TESS_RECRUIT_RUTO, ruto.action, ruto.burst)) ProtectedAlly(ruto);
        ward = {};
        return;
    }
    ward.charges[0] = {};
    if (!--ward.ticks) ward = {};
}

// Only the automatic reply to this block can earn the ward. An ordinary later Basic cannot.
void ObserveCircleGuardDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || !f->circleReply.released || f->circleReply.attacker != receiver->actor) return;
    auto& reply = f->circleReply;
    if (reply.impactFrame != play->gameplayFrames || f->strikeBearingFrame != reply.impactFrame ||
        f->strikeBearing != StrikeBearing::Melee || !f->recentBlock || f->blockedThreat != reply.attacker ||
        f->target != reply.attacker || (f->action != TESS_ACTION_BASIC && !IsNabooruRiposte(*f)) ||
        f->burst || f->recovery || regrouping || Tesseract_TrialRunning() || !FieldActive(play) ||
        LivingWardAlly(play, TESS_RECRUIT_NABOORU) != &f->actor || TesseractGear::WornCircleGuardCopy() != reply.copy ||
        hit->acHit != &f->attack.base || hit->acHitInfo != &f->attack.info || receiver->ac != &f->actor ||
        f->attack.base.actor != &f->actor || !(f->attack.base.atFlags & AT_TYPE_PLAYER) ||
        (receiver->acFlags & AC_BOUNCED) || (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !Tesseract_FieldCleaveBodyTakesDamage(receiver) || !Tesseract_FieldCanTarget(play, reply.attacker) ||
        (accumulated && !reply.health)) {
        reply = {}; // An unrelated positive contribution makes the same enemy's total ambiguous.
        return;
    }
    reply.health = reply.attacker->colChkInfo.health;
    reply.riposte = IsNabooruRiposte(*f);
}

void FinishCircleGuard(PlayState* play, Actor* target, bool riposte, bool stagger = false) {
    auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || !f->circleReply.health || f->circleReply.attacker != target ||
        f->circleReply.riposte != riposte) return;
    const auto reply = f->circleReply;
    f->circleReply = {};
    if (!FieldActive(play) || Tesseract_TrialRunning() || regrouping || reply.impactFrame != play->gameplayFrames ||
        f->blockedThreat != target || LivingWardAlly(play, TESS_RECRUIT_NABOORU) != &f->actor ||
        TesseractGear::WornCircleGuardCopy() != reply.copy ||
        (stagger ? target->freezeTimer != 5 : target->colChkInfo.health >= reply.health)) return;

    circleGuard = { { &f->actor, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::CircleGuardTicks },
                    reply.copy, play->sceneNum };
    Spark(play, f->actor.focus.pos, f->kit->color);
}

bool IsFocusedMark(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_NAVI && !f.burst && f.action == TESS_ACTION_L25 && !Tesseract_TrialRunning();
}

bool GuardSweepVulnerable(PlayState* play, Fighter& f, Actor* foe) {
    if (!VisibleInRoom(play, foe) || !CanReach(play, f, foe, f.kit->range) || Tesseract_IsEventTarget(foe) ||
        !foe->colChkInfo.health || foe->freezeTimer || !(foe->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        (foe->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) || foe->colChkInfo.mass == MASS_IMMOVABLE ||
        !ForgeBodyAvailable(foe)) return false;
    // These grounded foes have native body damage and consume collision displacement in their movement.
    return foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF || foe->id == ACTOR_EN_TITE;
}

bool GuardSweepThreat(PlayState* play, Actor* foe, Actor* ally, bool releasing) {
    if (!ally || Actor_WorldDistXZToActor(foe, ally) > 110.0f ||
        std::fabs(foe->world.pos.y - ally->world.pos.y) > 55.0f) return false;
    if (ally == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer) return false;
    if (foe->id == ACTOR_EN_TEST) {
        const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
        if (stalfos.actionFunc != EnTest_SlashDown || stalfos.skelAnime.curFrame >= (releasing ? 9.0f : 5.0f)) {
            return false;
        }
    } else if (foe->id == ACTOR_EN_WF) {
        const auto& wolfos = *reinterpret_cast<const EnWf*>(foe);
        if (wolfos.action != WOLFOS_ACTION_SLASH || wolfos.skelAnime.curFrame >= (releasing ? 9.0f : 5.0f) ||
            Actor_WorldDistXZToActor(foe, ally) > 65.0f) return false;
    } else {
        return false;
    }
    const s16 facing = Actor_WorldYawTowardActor(foe, ally) - foe->shape.rot.y;
    return std::abs(static_cast<int>(facing)) < 0x3000 && Clear(play, foe->focus.pos, ally->focus.pos);
}

bool GuardSweepPeer(PlayState* play, Fighter& f, Actor* foe, Actor* peer) {
    if (peer == foe || !VisibleInRoom(play, peer) || !CanReach(play, f, peer, f.kit->range) ||
        Actor_WorldDistXZToActor(foe, peer) > GuardSweepGroupRange ||
        std::fabs(foe->world.pos.y - peer->world.pos.y) > 24.0f) return false;
    const s16 angle = Actor_WorldYawTowardActor(&f.actor, peer) - Actor_WorldYawTowardActor(&f.actor, foe);
    return std::abs(static_cast<int>(angle)) < 0x4000 && Clear(play, foe->focus.pos, peer->focus.pos);
}

GuardSweep SelectGuardSweep(PlayState* play, Fighter& f, Actor* foe, bool releasing) {
    if (f.recovery || !GuardSweepVulnerable(play, f, foe)) return {};
    GuardSweep sweep{};
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    for (u8 id : { static_cast<u8>(TESS_RECRUIT_NONE), party[0], party[1] }) {
        if (id == TESS_RECRUIT_BIGGORON || id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = LivingWardAlly(play, id);
        if (GuardSweepThreat(play, foe, ally, releasing)) {
            sweep.ally = ally;
            sweep.allyId = id;
            break;
        }
    }
    if (!sweep.ally) return {};
    float closest = GuardSweepGroupRange + 1.0f;
    for (Actor* peer = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; peer; peer = peer->next) {
        if (!GuardSweepPeer(play, f, foe, peer) || !GuardSweepVulnerable(play, f, peer)) continue;
        const float distance = Actor_WorldDistXZToActor(foe, peer);
        if (distance < closest) {
            sweep.hits[1].foe = peer;
            closest = distance;
        }
    }
    if (!sweep.hits[1].foe) return {};
    sweep.hits[0].foe = foe;
    return sweep;
}

bool FocusedMarkThreat(PlayState* play, Actor* foe, bool releasing) {
    if (!VisibleInRoom(play, foe) || !(foe->flags & ACTOR_FLAG_HOSTILE) || foe->freezeTimer) return false;
    if (foe->id == ACTOR_EN_ANUBICE) {
        Actor* lead = LivingWardAlly(play, TESS_RECRUIT_NONE);
        if (!lead || !Casting(foe) || Actor_WorldDistXZToActor(foe, lead) > 280.0f) return false;
        const auto* caster = reinterpret_cast<const EnAnubice*>(foe);
        Vec3f from = caster->fireballPos;
        Vec3f to = lead->world.pos;
        from.y += 15.0f;
        to.y += 25.0f;
        return Clear(play, from, to);
    }
    if (foe->id != ACTOR_EN_TEST) return false;
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    // The ordinary cast windup may finish during the damaging part of the selected slash.
    if (stalfos.actionFunc != EnTest_SlashDown || stalfos.skelAnime.curFrame >= (releasing ? 11.0f : 7.0f)) return false;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 allies[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    for (u8 id : allies) {
        if (id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = LivingWardAlly(play, id);
        if (!ally || Actor_WorldDistXZToActor(foe, ally) > 110.0f ||
            std::fabs(foe->world.pos.y - ally->world.pos.y) > 65.0f) continue;
        const s16 yaw = Actor_WorldYawTowardActor(foe, ally) - foe->shape.rot.y;
        if (std::abs(static_cast<int>(yaw)) < 0x3000 && Clear(play, foe->focus.pos, ally->focus.pos)) return true;
    }
    return false;
}

unsigned NaviWeaknesses(const Actor* foe) {
    const bool fire = WeakToElement(foe, DMG_ARROW_FIRE) || WeakToElement(foe, DMG_MAGIC_FIRE);
    const bool ice = WeakToElement(foe, DMG_ARROW_ICE);
    const bool light = WeakToElement(foe, DMG_ARROW_LIGHT) || WeakToElement(foe, DMG_MAGIC_LIGHT);
    return fire + 2 * ice + 4 * light;
}

struct DawnRelayMark {
    const Actor* target;
    const Actor* marker;
    u32 copy;
    u32 frame;
    s8 room;
    const Collider* attack = nullptr;
    const Actor* attacker = nullptr;
    u32 hitFrame = 0;
    u8 health = 0;
    u8 fighter = TESS_RECRUIT_NONE;
};
std::vector<DawnRelayMark> dawnRelayMarks;

bool LiveDawnRelay(PlayState* play, const DawnRelayMark& mark, u32 copy) {
    return copy && mark.copy == copy && play->roomCtx.curRoom.num == mark.room &&
           play->gameplayFrames - mark.frame < TesseractGear::DawnRelayFrames &&
           LivingWardAlly(play, TESS_RECRUIT_NAVI) == mark.marker;
}

void RecordDawnRelay(PlayState* play, const Fighter& navi, const Actor* target) {
    const u32 copy = TesseractGear::WornDawnRelayCopy();
    if (!copy || Tesseract_TrialRunning() || !FieldActive(play) ||
        LivingWardAlly(play, TESS_RECRUIT_NAVI) != &navi.actor || !Tesseract_FieldCanTarget(play, target) ||
        (NaviWeaknesses(target) & 4) == 0) return;
    std::erase_if(dawnRelayMarks, [target](const DawnRelayMark& mark) { return mark.target == target; });
    dawnRelayMarks.push_back({ target, &navi.actor, copy, play->gameplayFrames, play->roomCtx.curRoom.num });
}

void ObserveDawnRelayDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    const auto mark = std::find_if(dawnRelayMarks.begin(), dawnRelayMarks.end(), [receiver](const DawnRelayMark& entry) {
        return entry.target == receiver->actor;
    });
    if (mark == dawnRelayMarks.end()) return;
    const auto* attack = hit->acHit;
    const auto* source = attack ? attack->actor : nullptr;
    if (mark->attack && mark->hitFrame == play->gameplayFrames && mark->attack == attack && mark->attacker == source) return;
    mark->attack = nullptr;
    if (accumulated || !source || !source->update || !hit->acHitInfo || receiver->ac != source ||
        !(attack->atFlags & AT_TYPE_PLAYER) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || !FieldActive(play) || Tesseract_TrialRunning() ||
        !receiver->actor->colChkInfo.health || !Tesseract_FieldCanTarget(play, receiver->actor) ||
        mark->frame == play->gameplayFrames || !LiveDawnRelay(play, *mark, TesseractGear::WornDawnRelayCopy())) return;
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    if ((flags != DMG_ARROW_LIGHT && flags != DMG_MAGIC_LIGHT) || !WeakToElement(receiver->actor, flags)) return;

    u8 fighter = TESS_RECRUIT_NONE;
    const auto* rauru = active[TESS_RECRUIT_RAURU];
    if (rauru && source == &rauru->actor && attack == &rauru->attack.base && hit->acHitInfo == &rauru->attack.info) {
        fighter = TESS_RECRUIT_RAURU;
    } else if (!Tesseract_HeroOwnsElementalHit(attack, hit->acHitInfo)) {
        return;
    }
    const Actor* attacker = LivingWardAlly(play, fighter);
    if (!attacker || (fighter != TESS_RECRUIT_NONE && attacker != source)) return;
    mark->attack = attack;
    mark->attacker = source;
    mark->hitFrame = play->gameplayFrames;
    mark->health = receiver->actor->colChkInfo.health;
    mark->fighter = fighter;
}

void FinishDawnRelayDamage(PlayState* play, const Actor* target, u8 healthBefore) {
    const auto mark = std::find_if(dawnRelayMarks.begin(), dawnRelayMarks.end(),
                                   [target](const DawnRelayMark& entry) { return entry.target == target; });
    if (mark == dawnRelayMarks.end() || !mark->attack) return;
    mark->attack = nullptr;
    const auto* attacker = play ? LivingWardAlly(play, mark->fighter) : nullptr;
    if (!play || !FieldActive(play) || Tesseract_TrialRunning() || !attacker ||
        (mark->fighter != TESS_RECRUIT_NONE && attacker != mark->attacker) ||
        mark->hitFrame != play->gameplayFrames || mark->health != healthBefore || target->colChkInfo.health >= healthBefore ||
        !LiveDawnRelay(play, *mark, TesseractGear::WornDawnRelayCopy())) return;
    auto& power = gSaveContext.ship.tesseract.fighters[TESS_RECRUIT_NAVI].power;
    power = static_cast<u8>(std::min(100, power + TesseractGear::DawnRelayPowerShare));
    dawnRelayMarks.erase(mark);
}

struct MarkedFocusReveal {
    const Actor* target;
    const Actor* provider;
    u32 frame;
    u32 copy;
    unsigned weaknesses;
    s8 room;
    u8 fighter;
};
struct MarkedFocusCast {
    const Actor* source;
    u32 frame;
    u32 copy;
    s8 room;
    s16 magicTarget;
};
struct MarkedFocusHit {
    const Actor* target;
    const Actor* source;
    u32 frame;
    u32 castFrame;
    u8 fighter;
    u8 health;
};
std::vector<MarkedFocusReveal> markedFocusReveals;
std::vector<MarkedFocusHit> markedFocusHits;
std::array<MarkedFocusCast, TESS_RECRUIT_RAURU + 1> markedFocusCasts;

bool LiveMarkedFocusReveal(PlayState* play, const MarkedFocusReveal& mark) {
    if (play->roomCtx.curRoom.num != mark.room ||
        play->gameplayFrames - mark.frame >= TesseractGear::MarkedFocusRevealFrames ||
        LivingWardAlly(play, mark.fighter) != mark.provider || !Tesseract_FieldCanTarget(play, mark.target)) return false;
    if (!mark.copy) return true;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* item = TesseractGear::Worn(mark.fighter, slot);
        if (item && item->id == mark.copy) return true;
    }
    return false;
}

void RecordMarkedFocusReveal(PlayState* play, const Fighter& provider, const Actor* foe, u32 copy = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < TesseractGear::MarkedFocusRules ||
        Tesseract_TrialRunning() || !Tesseract_FieldCanTarget(play, foe) ||
        LivingWardAlly(play, provider.kit->id) != &provider.actor) return;
    const unsigned weaknesses = NaviWeaknesses(foe);
    if (!weaknesses) return;
    std::erase_if(markedFocusReveals, [play, foe, &provider](const MarkedFocusReveal& mark) {
        return mark.target == foe && mark.provider == &provider.actor && mark.frame == play->gameplayFrames;
    });
    markedFocusReveals.push_back({ foe, &provider.actor, play->gameplayFrames, copy, weaknesses,
                                   play->roomCtx.curRoom.num, provider.kit->id });
}

bool MarkedFocusFindsWeakness(PlayState* play, Actor* target, u32 flags) {
    if (!WeakToElement(target, flags)) return false;
    // The authored Marked tag expressly tells the player about Fire and Navi's Light magic.
    if (flags == DMG_MAGIC_FIRE && Tesseract_CreatureAffix(target) == TESS_CREATURE_MARKED) return true;
    const unsigned weakness = flags == DMG_MAGIC_FIRE ? 1 : 4;
    return std::any_of(markedFocusReveals.begin(), markedFocusReveals.end(), [&](const MarkedFocusReveal& mark) {
        return mark.target == target && (mark.weaknesses & weakness) && mark.frame != play->gameplayFrames &&
               LiveMarkedFocusReveal(play, mark);
    });
}

bool MarkedFocusField(PlayState* play) {
    return play && play == gPlayState && gSaveContext.ship.tesseractEnabled &&
           gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::MarkedFocusRules && !play->roomCtx.status && !play->pauseCtx.state && !play->transitionMode &&
           !play->transitionTrigger && !Tesseract_TrialRunning();
}

bool LiveMarkedFocusCast(PlayState* play, u8 fighter, const MarkedFocusCast& cast) {
    return cast.source && cast.copy && play->roomCtx.curRoom.num == cast.room &&
           play->gameplayFrames - cast.frame <= 100 && TesseractGear::WornMarkedFocusCopy(fighter) == cast.copy &&
           LivingWardAlly(play, fighter) && (fighter == TESS_RECRUIT_NONE || LivingWardAlly(play, fighter) == cast.source);
}

bool MarkedFocusMagicPaid(const MarkedFocusCast& cast) {
    return gSaveContext.magicState == MAGIC_STATE_METER_FLASH_1 && gSaveContext.magicTarget == cast.magicTarget &&
           gSaveContext.magic == cast.magicTarget;
}

const char* NaviInspection(const Actor* foe) {
    if (!foe->colChkInfo.damageTable) return "No weakness data.";
    constexpr const char* lines[] = {
        "No clear elemental weakness.", "Weak to fire!", "Weak to ice!", "Weak to fire and ice!",
        "Weak to light!", "Weak to fire and light!", "Weak to ice and light!", "Weak to fire, ice and light!",
    };
    return lines[NaviWeaknesses(foe)];
}

struct FaintlightReveal {
    Actor* target;
    const Actor* caster;
    u32 frame;
    u32 copy;
    s8 room;
};
constexpr char FaintlightTag[] = "TesseractFaintlight";
std::vector<FaintlightReveal> faintlightReveals;

void RefreshFaintlightTags() {
    NameTag_RemoveAllByTag(FaintlightTag);
    for (const auto& reveal : faintlightReveals) {
        NameTag_RegisterForActorWithOptions(reveal.target, NaviInspection(reveal.target),
                                            { FaintlightTag, 24, { 255, 226, 156, 255 }, false, true });
    }
}

void RevealDispelWeakness(PlayState* play, const Fighter& caster, Actor* target) {
    const u32 copy = TesseractGear::WornFaintlightCopy();
    if (!copy || !FieldActive(play) || Tesseract_TrialRunning() ||
        LivingWardAlly(play, TESS_RECRUIT_RAURU) != &caster.actor || !NaviWeaknesses(target)) return;

    std::erase_if(faintlightReveals, [target](const FaintlightReveal& reveal) { return reveal.target == target; });
    faintlightReveals.push_back({ target, &caster.actor, play->gameplayFrames, copy, play->roomCtx.curRoom.num });
    RefreshFaintlightTags();
    RecordMarkedFocusReveal(play, caster, target, copy);
}

bool InterruptibleCast(Actor* foe) {
    return foe && (Casting(foe) || Tesseract_WolfosInterruptibleCast(foe));
}

Actor* Choose(PlayState* play, Fighter& f, u8& action, u8& remedyRecipient, const char*& warningText,
              bool* focusedMarkLocked = nullptr, bool allowInspect = true, bool* interruptOrder = nullptr) {
    auto& campaign = gSaveContext.ship.tesseract;
    const int id = f.kit->id;
    if (Tesseract_TrialRunning()) {
        Actor* target = Tesseract_TrialTarget(play, id, action);
        return CanReach(play, f, target, 450) ? target : nullptr;
    }
    Actor* lock = GET_PLAYER(play)->focusActor;
    if (focusing) {
        action = f.signatureCooldown ? TESS_ACTION_BASIC : TESS_ACTION_SIGNATURE;
        return CanReach(play, f, lock, 450) ? lock : nullptr;
    }
    Actor* inspectionTarget = nullptr;
    for (int row = 0; row < TESS_TACTIC_ROWS; ++row) {
        const u8 tactic = campaign.tactics[id][row];
        const u8 selector = campaign.tacticTargets[id][row];
        action = campaign.tacticActions[id][row];
        const bool warning = id == TESS_RECRUIT_NAVI &&
                             (action == TESS_ACTION_L10 || action == TESS_ACTION_L55 || action == TESS_ACTION_MASTERY);
        // A ready warning can take precedence over an earlier Inspect Weakness row.
        if (inspectionTarget && !warning) continue;
        const bool revive = Tesseract_IsReviveOrder(id, tactic, selector, action);
        if (revive || Tesseract_IsRedPotionOrder(id, tactic, selector, action)) {
            if (f.cooldown || f.signatureCooldown || !CombatNearby(play, f, revive)) continue;
            if (revive) {
                TesseractFighterSheet caster{};
                if (!Tesseract_CanUseTechnique(id, action) || !Tesseract_GetFighterSheet(id, &caster) ||
                    caster.currentMana < TesseractReviveManaCost) continue;
            } else if (!PouchReady(play)) {
                continue;
            }
            Actor* selected = nullptr;
            float lowestRatio = 1.0f;
            for (u8 recipient = 0; recipient < TESS_RECRUIT_COUNT; ++recipient) {
                TesseractFighterSheet sheet{};
                if (Actor* ally = RecoveryAlly(play, f, recipient, revive, sheet)) {
                    const float ratio = static_cast<float>(sheet.currentHp) / sheet.hp;
                    if (ratio < lowestRatio) {
                        selected = ally;
                        lowestRatio = ratio;
                        remedyRecipient = recipient;
                    }
                }
            }
            if (selected) return selected;
            continue;
        }
        const bool masterySignature = action == TESS_ACTION_MASTERY &&
                                      (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_IMPA ||
                                       id == TESS_RECRUIT_RUTO || id == TESS_RECRUIT_SHEIK ||
                                       id == TESS_RECRUIT_BIGGORON || id == TESS_RECRUIT_NABOORU ||
                                       id == TESS_RECRUIT_COUNTERPART);
        const bool focusedMark = id == TESS_RECRUIT_NAVI && action == TESS_ACTION_L25;
        const bool inspect = id == TESS_RECRUIT_NAVI && action == TESS_ACTION_L40;
        const bool replacesInspection = warning && f.inspectionRecovery;
        if (inspect && !allowInspect) continue;
        const bool allyWard = IsNaviAllyWard(id, action);
        const bool spellWard = IsRauruWard(id, action);
        const bool waterAttack = id == TESS_RECRUIT_RUTO && IsRutoWaterAttack(action);
        const bool woundedFeint = IsWoundedFeint(id, action);
        const bool hoverPivot = id == TESS_RECRUIT_IMPA && action == TESS_ACTION_L40;
        const bool twinIntercept = id == TESS_RECRUIT_IMPA && action == TESS_ACTION_L100 && !Tesseract_TrialRunning();
        const bool thrustCounter = id == TESS_RECRUIT_IMPA && action == TESS_ACTION_L70 && !Tesseract_TrialRunning();
        const bool casterNeedle = id == TESS_RECRUIT_SHEIK && IsSheikCasterNeedle(action);
        const bool feintFollowup = id == TESS_RECRUIT_SHEIK && IsSheikFeintFollowup(action);
        const bool twinNeedles = id == TESS_RECRUIT_SHEIK && action == TESS_ACTION_L100 && !Tesseract_TrialRunning();
        const bool mirrorReturn = id == TESS_RECRUIT_NABOORU && IsMirrorReturn(action);
        const bool riposte = id == TESS_RECRUIT_NABOORU && action == TESS_ACTION_L55;
        const bool shieldStance = id == TESS_RECRUIT_NABOORU && action == TESS_ACTION_L70;
        const bool biggoron = id == TESS_RECRUIT_BIGGORON;
        const bool biggoronReaction = biggoron && BiggoronReaction(action);
        if (tactic == TESS_TACTIC_OFF || !Tesseract_CanUseTactic(id, tactic) ||
            selector >= TESS_TARGET_WOUNDED || !Tesseract_CanUseTechnique(id, action) ||
            (action != TESS_ACTION_BASIC && !riposte && !biggoronReaction && !feintFollowup &&
              f.signatureCooldown && !replacesInspection) ||
            ((warning || inspect || allyWard || spellWard || casterNeedle || shieldStance || woundedFeint || hoverPivot ||
              twinIntercept || thrustCounter || twinNeedles) && f.cooldown && !replacesInspection) ||
            (mirrorReturn && f.cooldown) || ((mirrorReturn || riposte || shieldStance) && f.recovery) ||
            (tactic == TESS_TACTIC_ELEMENTAL_WEAKNESS &&
             (warning || allyWard || spellWard || mirrorReturn || shieldStance || IsWardTechnique(id, action, false)))) {
            continue;
        }
        if (masterySignature) action = TESS_ACTION_SIGNATURE;
        if (ManaCost(id, action)) {
            TesseractFighterSheet sheet{};
            if (!Tesseract_GetFighterSheet(id, &sheet) || sheet.currentMana < ManaCost(id, action)) {
                continue;
            }
        }
        if (allyWard && (f.naviWard.ticks || !SelectNaviWard(play, f, action).ticks)) continue;
        if (spellWard && (f.spellWard.ticks || !SelectRauruWard(play, f, action).ticks)) continue;
        if ((riposte && !f.heavyBlock) || (shieldStance && !SelectShieldStance(play, f).ticks)) continue;
        Actor* best = nullptr;
        float bestDist = 451;
        const float advance = warning && Tesseract_CanUseTechnique(id, TESS_ACTION_MASTERY) ? 3.0f : 0.0f;
        const bool requiresLock = selector == TESS_TARGET_LINK || tactic == TESS_TACTIC_FOCUS;
        auto consider = [&](Actor* foe) {
            if (requiresLock && foe != lock) {
                return;
            }
            if (warning && ((foe->id != ACTOR_EN_TEST && foe->id != ACTOR_EN_ANUBICE) ||
                            !foe->draw || !foe->isDrawn)) {
                return;
            }
            if (allyWard && !VisibleInRoom(play, foe)) return;
            if (inspect && (!VisibleInRoom(play, foe) || !(foe->flags & ACTOR_FLAG_HOSTILE))) return;
            if (riposte && (foe != f.heavyBlock || !VisibleInRoom(play, foe) ||
                            !CanReach(play, f, foe, f.kit->range))) return;
            if (shieldStance && (!VisibleInRoom(play, foe) || !CanReach(play, f, foe, ShieldStanceRange))) return;
            Vec3f first{}, second{};
            const bool reachable = woundedFeint ? WoundedFeintAlly(play, f, foe) != nullptr :
                                   hoverPivot ? HoverPivotPosition(play, f, foe, first) :
                                   twinIntercept ? TwinInterceptRoute(play, f, foe, first, second) :
                                   thrustCounter ? ThrustCounterTarget(play, f, foe, ThrustCounterWindup + 2, first) :
                                   mirrorReturn ? IncomingMirrorFire(play, f, foe) != nullptr :
                                   casterNeedle ? SheikCasterNeedleTarget(play, f, foe) :
                                   feintFollowup ? SheikFeintFollowupTarget(play, f, foe, action) :
                                   twinNeedles ? ExposedForTwinNeedles(play, f, foe) && SecondNeedleTarget(play, f, foe) :
                                   waterAttack ? RutoWaterTarget(play, f, foe) :
                                   biggoron ? BiggoronOrderTarget(play, f, foe, action) :
                                   CanReach(play, f, foe, warning || focusedMark || inspect || allyWard ||
                                                            spellWard ? f.kit->range : 450);
            if (focusedMark && (!reachable || !FocusedMarkThreat(play, foe, false))) return;
            if (masterySignature && id == TESS_RECRUIT_SHEIK && !CanBait(play, f, foe)) return;
            if (masterySignature && id == TESS_RECRUIT_COUNTERPART && !WindingUp(foe)) return;
            const bool cleaveGuard = biggoron && action == TESS_ACTION_L40 && tactic == TESS_TACTIC_GUARD_UP;
            const bool inspectWeakness = inspect && tactic == TESS_TACTIC_ELEMENTAL_WEAKNESS;
            const bool thrustInterrupt = thrustCounter && tactic == TESS_TACTIC_INTERRUPT;
            if (!reachable || (!cleaveGuard && !thrustInterrupt &&
                               !(inspectWeakness ? NaviWeaknesses(foe) != 0 :
                                 Tesseract_FieldTacticMatches(play, foe, tactic, f.kit->damage)))) {
                return;
            }
            if (id == TESS_RECRUIT_RAURU) {
                if (masterySignature && !FreshMagicGuard(foe)) return;
                if (spellWard && !RauruWardThreat(play, foe, action)) return;
                if ((IsDispelShot(action) || action == TESS_ACTION_L100) && !FreshMagicGuard(foe)) return;
                if (action == TESS_ACTION_L55 && !CanFollowDispel(play, f, foe)) return;
            }
            const char* line = nullptr;
            if (warning) {
                if (foe->freezeTimer || !(foe->flags & ACTOR_FLAG_HOSTILE) || foe->xzDistToPlayer > f.kit->range ||
                    !WindingUp(foe) || std::find(warnedWindups.begin(), warnedWindups.end(), foe) != warnedWindups.end()) {
                    return;
                }
                const bool heavy = action == TESS_ACTION_L55;
                if (foe->id == ACTOR_EN_TEST) {
                    const auto* stalfos = reinterpret_cast<const EnTest*>(foe);
                    const float cueFrame = heavy ? 5.0f : 3.0f;
                    if (stalfos->skelAnime.curFrame >= cueFrame - advance && foe->xzDistToPlayer <= 115.0f &&
                        std::fabs(foe->yDistToPlayer) <= 65.0f && Actor_IsFacingPlayer(foe, 0x3000)) {
                        line = heavy ? "Heavy slash!" : "Watch its sword!";
                    }
                } else if (foe->id == ACTOR_EN_ANUBICE && !heavy) {
                    const auto* anubis = reinterpret_cast<const EnAnubice*>(foe);
                    if (anubis->skelAnime.curFrame >= 5.0f - advance) line = "Fireball incoming!";
                }
                if (!line) return;
            }
            float dist = Actor_WorldDistXZToActor(&f.actor, foe) - (foe == f.lastTarget ? 15.0f : 0.0f);
            if (dist < bestDist) {
                best = foe;
                bestDist = dist;
                warningText = line;
            }
        };
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) consider(foe);
        Actor* event = Tesseract_FindEventTarget(play, &f.actor);
        if (event && event->category != ACTORCAT_ENEMY) consider(event);
        if (best) {
            if (!inspect) {
                if (focusedMarkLocked) *focusedMarkLocked = focusedMark && requiresLock;
                if (interruptOrder && id == TESS_RECRUIT_SHEIK) {
                    *interruptOrder = tactic == TESS_TACTIC_CASTING || tactic == TESS_TACTIC_INTERRUPT;
                }
                return best;
            }
            if (best != f.lastInspected) inspectionTarget = best;
        }
    }
    if (inspectionTarget) {
        action = TESS_ACTION_L40;
        warningText = NaviInspection(inspectionTarget);
    }
    return inspectionTarget;
}

bool HazardousFloor(PlayState* play, CollisionPoly* poly, s32 bg) {
    u32 type = SurfaceType_GetFloorType(&play->colCtx, poly, bg);
    return type == FLOOR_TYPE_2 || type == FLOOR_TYPE_3 || type == FLOOR_TYPE_9;
}

bool Step(PlayState* play, Actor& actor, Vec3f goal, float speed, bool hover = false, bool* crossedStrip = nullptr) {
    Vec3f from = actor.world.pos;
    float distance = Math_Vec3f_DistXZ(&from, &goal);
    if (distance < 5) {
        return false;
    }
    const float ratio = std::min(1.0f, speed * Tesseract_CreatureTerrainSpeed(play, &actor) / distance);
    Vec3f next{ from.x + (goal.x-from.x)*ratio, from.y + 19, from.z + (goal.z-from.z)*ratio };
    from.y += 19;
    if (!Clear(play, from, next)) {
        return false;
    }
    CollisionPoly* poly;
    s32 bg;
    float floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &next);
    const Vec3f ground{ next.x, floor, next.z };
    if (!poly || std::fabs(floor-actor.world.pos.y) > 21.0f ||
        (HazardousFloor(play, poly, bg) && !Tesseract_MoltenFoothold(play, actor, ground, poly, bg)) ||
        Tesseract_TrialOnStrip(&actor, next)) {
        return false;
    }
    Vec3f midpoint{ (from.x+next.x)*0.5f, next.y, (from.z+next.z)*0.5f };
    CollisionPoly* midPoly;
    s32 midBg;
    float midFloor = BgCheck_EntityRaycastFloor3(&play->colCtx, &midPoly, &midBg, &midpoint);
    const bool strip = Tesseract_TrialOnStrip(&actor, midpoint);
    midpoint.y = midFloor;
    if ((!midPoly || midFloor < floor - 21 || strip ||
        (HazardousFloor(play, midPoly, midBg) && !Tesseract_MoltenFoothold(play, actor, midpoint, midPoly, midBg))) &&
        !hover) return false;
    next.y = floor;
    Math_SmoothStepToS(&actor.shape.rot.y, Actor_WorldYawTowardPoint(&actor, &next), 2, 0x2500, 0x40);
    actor.world.pos = next;
    if (crossedStrip) *crossedStrip = strip;
    return true;
}

Vec3f FormationPoint(PlayState* play, const Fighter& f) {
    Player* link = GET_PLAYER(play);
    bool right = gSaveContext.ship.tesseract.activeParty[0] != f.kit->id;
    s16 angle = link->actor.shape.rot.y + (right ? 0x5600 : -0x5600);
    Vec3f goal = link->actor.world.pos;
    goal.x += Math_SinS(angle) * 57;
    goal.z += Math_CosS(angle) * 57;
    return goal;
}

void Formation(PlayState* play, Fighter& f) {
    Player* link = GET_PLAYER(play);
    const Vec3f goal = FormationPoint(play, f);
    if (f.actor.xzDistToPlayer > 260.0f && (link->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
        f.actor.world.pos = link->actor.world.pos;
    }
    const float speed = (f.actor.xzDistToPlayer > 90 ? 7.0f : 4.0f) * Tesseract_GearFootSpeed(f.kit->id);
    f.moving = Step(play, f.actor, goal, speed);
}

void MoveDuringSupport(PlayState* play, Fighter& f) {
    if (f.windup <= 1 || f.burst || f.kit->id == TESS_RECRUIT_NAVI || Tesseract_TrialRunning() ||
        !PreparingSupport(f.kit->id, f.action)) return;
    const int speed = std::min(2, SuffixBonus(f.kit->id, UncommonSuffix::LightMantle));
    if (!speed) return;
    f.moving = Step(play, f.actor, FormationPoint(play, f), speed * Tesseract_GearFootSpeed(f.kit->id));
    if (f.moving) Collider_UpdateCylinder(&f.actor, &f.body);
}

void Spark(PlayState* play, Vec3f point, Color_RGBA8 color) {
    Vec3f vel{0, 0.6f, 0}, accel{};
    Color_RGBA8 white{255,255,255,255};
    EffectSsKiraKira_SpawnFocused(play, &point, &vel, &accel, &white, &color, 900, 8);
}

void SubmitHit(PlayState* play, Fighter& f, Vec3f pos, int radius,
               StrikeBearing bearing = StrikeBearing::Unknown) {
    auto& dim = f.attack.dim;
    dim.radius = radius;
    dim.height = radius * 2;
    dim.pos = { static_cast<s16>(pos.x), static_cast<s16>(pos.y - radius), static_cast<s16>(pos.z) };
    f.attack.base.atFlags |= AT_ON;
    const s32 slot = CollisionCheck_SetAT(play, &play->colChkCtx, &f.attack.base);
    f.strikeBearing = slot >= 0 ? bearing : StrikeBearing::Unknown;
    f.strikeBearingFrame = play->gameplayFrames + 1;
    if (f.stolenTime.burstCopy && f.burst && f.kit->id == TESS_RECRUIT_RUTO) {
        f.stolenTime.submitted = slot >= 0 && f.action == TESS_ACTION_SIGNATURE &&
                                 f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT;
    }
    if (f.strikeBearing == StrikeBearing::Melee) {
        f.strikeBearingVector = f.actor.world.pos;
    } else if (f.strikeBearing == StrikeBearing::Projectile) {
        f.strikeBearingVector = f.velocity;
    }
    if (f.kit->id == TESS_RECRUIT_RAURU || f.kit->id == TESS_RECRUIT_NAVI) {
        f.lightShotContactFrame = bearing == StrikeBearing::Projectile && slot >= 0 ? play->gameplayFrames + 1 : 0;
    }
}

void MoveImpa(Fighter& impa, Vec3f at) {
    impa.actor.world.pos = at;
    impa.moving = true;
    Collider_UpdateCylinder(&impa.actor, &impa.body);
}

void ImpaIntercept(PlayState* play, Fighter& impa, Vec3f at) {
    MoveImpa(impa, at);
    impa.actor.shape.rot.y = Actor_WorldYawTowardActor(&impa.actor, impa.target);
    Vec3f strike = impa.target->world.pos;
    strike.y = at.y + 28.0f;
    SubmitHit(play, impa, strike, 19, StrikeBearing::Melee);
    Spark(play, Origin(impa), impa.kit->color);
    Spark(play, strike, impa.kit->color);
}

void EndShadowPass(Fighter& impa) {
    impa.shadowPass = {};
    impa.target = impa.lastTarget = nullptr;
    impa.windup = 0;
    impa.burst = impa.signature = false;
    // The native AT pass can still hold this collider after a target is destroyed.
    impa.attack.base.atFlags &= ~(AT_ON | AT_HIT | AT_BOUNCED);
    impa.attack.base.at = nullptr;
}

void TickShadowPass(PlayState* play, Fighter& impa) {
    auto& route = impa.shadowPass;
    if (route.phase == ShadowPassPhase::SecondCut) {
        EndShadowPass(impa);
        return;
    }
    if (route.phase == ShadowPassPhase::FirstCut) {
        if (!impa.credited && (!ShadowPassInReach(play, impa.target, impa.actor.world.pos) ||
                              !IsImpaFlank(*impa.target, impa.actor.world.pos))) {
            EndShadowPass(impa);
            return;
        }
        impa.target = impa.lastTarget = route.second;
        route.second = nullptr;
        route.phase = ShadowPassPhase::Exit;
    }
    const bool approach = route.phase == ShadowPassPhase::Approach;
    Vec3f destination = approach ? route.flank : route.exit;
    if (((approach || impa.target) && !ShadowPassInReach(play, impa.target, destination)) ||
        (approach && !IsImpaFlank(*impa.target, destination))) {
        EndShadowPass(impa);
        return;
    }
    Vec3f start = impa.actor.world.pos;
    constexpr float stride = 16.0f;
    const int steps = static_cast<int>(std::ceil(Math_Vec3f_DistXZ(&start, &destination) / stride));
    // Recheck the whole remaining leg in case a moving platform or shutter changed the route.
    if (!ImpaGroundRoute(play, start, destination)) {
        EndShadowPass(impa);
        return;
    }
    if (impa.windup && --impa.windup) return;
    if (steps > 1) {
        Vec3f next{ start.x + (destination.x - start.x) / steps, start.y,
                    start.z + (destination.z - start.z) / steps };
        if (!ImpaGroundRoute(play, start, next)) {
            EndShadowPass(impa);
            return;
        }
        impa.actor.shape.rot.y = Actor_WorldYawTowardPoint(&impa.actor, &next);
        MoveImpa(impa, next);
        return;
    }
    if (!impa.target) {
        MoveImpa(impa, destination);
        EndShadowPass(impa);
        return;
    }
    route.phase = approach ? ShadowPassPhase::FirstCut : ShadowPassPhase::SecondCut;
    impa.credited = false;
    impa.attack.info.toucher.dmgFlags = DMG_SLASH_MASTER;
    ImpaIntercept(play, impa, destination);
}

void LaunchShot(Fighter& f, Vec3f from, Vec3f aim, float speed) {
    const u8 id = f.kit->id;
    const u32 flags = f.attack.info.toucher.dmgFlags;
    const bool brightchannel = !f.burst && !Tesseract_TrialRunning() &&
                               (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI) &&
                               (flags == DMG_ARROW_LIGHT || flags == DMG_MAGIC_LIGHT) &&
                               TesseractGear::EquippedMagicPrefix(id, TesseractGear::MagicPrefix::Brightchannel);
    f.brightchannelTarget = brightchannel ? f.target : nullptr;
    f.shot = f.shotOrigin = from;
    if (id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning()) {
        const u32 copy = TesseractGear::WornCrazegripCopy();
        // Only a released interrupt-capable needle commits the attempt. Smoke and canceled windups do not.
        if (copy && flags == DMG_SLINGSHOT &&
            (IsSheikCasterNeedle(f.action) || f.crazegrip.intentCopy == copy || InterruptibleCast(f.target))) {
            f.crazegrip.shotCopy = copy;
        }
        f.crazegrip.intentCopy = 0;
    }
    const float ratio = speed / std::max(1.0f, Math_Vec3f_DistXYZ(&from, &aim));
    f.velocity = { (aim.x-from.x)*ratio, (aim.y-from.y)*ratio, (aim.z-from.z)*ratio };
    f.flight = static_cast<int>(std::ceil(f.kit->range / speed));
}

void MarkTarget(Actor* enemy, int ticks) {
    for (auto& mark : marks) {
        if (mark.enemy == enemy) {
            mark.ticks = ticks;
            return;
        }
    }
    marks.push_back({enemy, ticks});
}

bool IsGuardTechnique(const Fighter& f) {
    const u8 action = f.action;
    switch (f.kit->id) {
        case TESS_RECRUIT_NABOORU: return f.burst || (f.signature && action != TESS_ACTION_L55 && !f.recentBlock);
        case TESS_RECRUIT_BIGGORON: return action == TESS_ACTION_L10;
        case TESS_RECRUIT_COUNTERPART: {
            if (f.burst || !f.signature || f.recentBlock || !f.target) return false;
            if (WindingUp(f.target)) return true;
            if (f.target->id != ACTOR_EN_TEST || !IsMasterySignature(f)) return false;
            const auto& foe = *reinterpret_cast<const EnTest*>(f.target);
            // The windup can finish just as a Stalfos is committing to the slash.
            return foe.actionFunc == EnTest_SlashDown && foe.skelAnime.curFrame < 10.0f;
        }
        default: return IsWardTechnique(f.kit->id, action, f.burst);
    }
}

bool BasicScoutSpear(u8 fighter, u8 action) {
    if (action != TESS_ACTION_BASIC || (fighter != TESS_RECRUIT_RUTO && fighter != TESS_RECRUIT_COUNTERPART) ||
        gSaveContext.ship.tesseract.rulesVersion < TesseractGear::BasicPrefixRules || Tesseract_TrialRunning()) {
        return false;
    }
    const auto* main = TesseractGear::Worn(fighter, TESS_MAIN_HAND);
    return main && main->base == TESS_SCOUT_SPEAR;
}

bool Smoke(PlayState* play, Fighter& f, Actor* feintAlly = nullptr) {
    Actor_SpawnFloorDustRing(play, &f.actor, &f.actor.world.pos, 18, 6, 3.0f, 300, 30, false);
    if (Tesseract_IsTrialTarget(f.target)) {
        Tesseract_TrialFeint(f.target, &f.actor);
        return false;
    }
    if (!WindingUp(f.target) || f.target->id != ACTOR_EN_TEST) return false;

    const bool sheik = f.kit->id == TESS_RECRUIT_SHEIK;
    const bool bait = sheik && !f.burst && !Tesseract_TrialRunning() &&
        (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_PERSONAL) &&
        (Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_L10) ||
         Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_PERSONAL)) && CanBait(play, f, f.target);
    f.target->shape.rot.y = Actor_WorldYawTowardPoint(f.target, &f.actor.world.pos);
    f.target->world.rot.y = f.target->shape.rot.y;
    if (bait || !sheik || feintAlly) {
        f.recentFeint = 20;
        f.baited = f.target;
        f.feintAlly = feintAlly;
    }
    return bait || feintAlly;
}

void OpenForLead(PlayState* play, Fighter& f, Actor* target) {
    f.opening = target;
    f.openingFrame = play->gameplayFrames;
    Spark(play, target->focus.pos, f.kit->color);
}

void CheckWoundedFeint(PlayState* play, Fighter& f, Actor* foe) {
    if (!f.feintAlly || f.baited != foe) return;
    if (!FieldActive(play) || regrouping || f.down || !f.recentFeint || f.burst || Tesseract_TrialRunning() ||
        !IsWoundedFeint(f.kit->id, f.action) ||
        !WoundedFeintAlly(play, f, foe, f.feintAlly)) {
        ClearWoundedFeint(f);
        return;
    }
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    const s16 facing = Actor_WorldYawTowardActor(foe, &f.actor) - foe->shape.rot.y;
    if (stalfos.meleeWeaponState <= 0 || std::abs(static_cast<int>(facing)) > 0x2200) return;
    if (f.kit->id == TESS_RECRUIT_SHEIK) {
        f.feintTarget = foe;
        f.feintFrame = play->gameplayFrames;
    }
    Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_SUPPORT);
    Spark(play, foe->focus.pos, f.kit->color);
    ClearWoundedFeint(f);
}

void CheckSheikFeint(PlayState* play, Fighter& f) {
    if (f.burst || Tesseract_TrialRunning()) {
        ClearSheikFeint(f);
        return;
    }
    if (f.feintTarget && play->gameplayFrames - f.feintFrame > SheikFeintWindow) f.feintTarget = nullptr;
    if (!f.baited) return;
    if (!f.recentFeint || !Tesseract_FieldCanTarget(play, f.baited) || f.baited->freezeTimer) {
        f.baited = nullptr;
        f.recentFeint = 0;
        return;
    }

    auto& foe = *reinterpret_cast<EnTest*>(f.baited);
    if (foe.actionFunc != EnTest_SlashDown) {
        f.baited = nullptr;
        f.recentFeint = 0;
        return;
    }
    if (foe.meleeWeaponState <= 0 || !CanReach(play, f, &foe.actor, 88.0f)) return;
    const s16 facing = Actor_WorldYawTowardPoint(&foe.actor, &f.actor.world.pos) - foe.actor.shape.rot.y;
    if (std::abs(static_cast<int>(facing)) > 0x2200) return;

    f.feintTarget = &foe.actor;
    f.feintFrame = play->gameplayFrames;
    f.baited = nullptr;
    f.recentFeint = 0;
    if (IsMasterySignature(f)) OpenForLead(play, f, &foe.actor);
    else Spark(play, foe.actor.focus.pos, f.kit->color);
}

bool BreakMagicGuard(Actor* target) {
    return FreshMagicGuard(target) && EnBb_TryBreakGreenGuard(reinterpret_cast<EnBb*>(target));
}

void GrantLightReturns(PlayState* play, Fighter& rauru) {
    const u32 copy = rauru.lightReturnsCastCopy;
    rauru.lightReturnsCastCopy = 0;
    rauru.lightReturnsBubble = nullptr;
    if (!copy || !FieldActive(play) || Tesseract_TrialRunning() ||
        TesseractGear::WornLightReturnsCopy() != copy ||
        LivingWardAlly(play, TESS_RECRUIT_RAURU) != &rauru.actor) return;

    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 candidates[] = { TESS_RECRUIT_NONE, party[0], party[1], TESS_RECRUIT_NAVI };
    Actor* recipient = nullptr;
    u8 recipientId = TESS_RECRUIT_NONE;
    float nearest = 0.0f;
    for (u8 id : candidates) {
        if (id == TESS_RECRUIT_RAURU || id >= TESS_RECRUIT_COUNT) continue;
        TesseractFighterSheet sheet{};
        auto* candidate = NearbyWardAlly(play, rauru, id, sheet);
        if (!candidate || LivingWardAlly(play, id) != candidate) continue;
        const float distance = Actor_WorldDistXZToActor(&rauru.actor, candidate);
        if (!recipient || distance < nearest) {
            recipient = candidate;
            recipientId = id;
            nearest = distance;
        }
    }
    if (!recipient) return;
    lightReturns = { { recipient, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::LightReturnsTicks },
                      &rauru.actor, copy, play->sceneNum, recipientId };
    Spark(play, recipient->focus.pos, rauru.kit->color);
}

void ObserveLightReturnsBubble(PlayState* play, Fighter& rauru, Actor* bubble) {
    if (!rauru.lightReturnsCastCopy || rauru.lightReturnsBubble) return;
    rauru.lightReturnsBubble = bubble;
    rauru.lightReturnsBubbleFrame = play->gameplayFrames;
}

void FinishLightReturnsBubble(PlayState* play, Actor* bubble) {
    auto* rauru = active[TESS_RECRUIT_RAURU];
    if (!rauru || bubble != rauru->lightReturnsBubble) return;
    const u32 age = play->gameplayFrames - rauru->lightReturnsBubbleFrame;
    if (age <= 1 && Tesseract_FieldCanTarget(play, bubble) && MagicGuardDown(bubble)) {
        GrantLightReturns(play, *rauru);
    } else if (age >= 1 || !Tesseract_FieldCanTarget(play, bubble)) {
        rauru->lightReturnsCastCopy = 0;
        rauru->lightReturnsBubble = nullptr;
    }
}

void CreditHit(Fighter& f);

bool LiveSharedWell(PlayState* play, const Fighter& rauru) {
    const auto& well = rauru.sharedWell;
    return well.ticks && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && LivingWardAlly(play, TESS_RECRUIT_RAURU) == &rauru.actor &&
           LivingWardAlly(play, well.recipientId) == well.recipient &&
           TesseractGear::WornSharedWellCopy() == well.copy;
}

void Fire(PlayState* play, Fighter& f) {
    const int id = f.kit->id;
    const bool forgeFollowup = BiggoronField(f) && f.forge.phase == ForgePhase::Windup;
    const bool focusedCleave = BiggoronField(f) && (BiggoronReaction(f.action) || f.action == TESS_ACTION_L100);
    if (forgeFollowup && (!Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL) || !ForgeFollowupTarget(play, f, f.target))) {
        f.forge = {};
        return;
    }
    if (focusedCleave && (!Tesseract_CanUseTechnique(id, f.action) || !BiggoronOrderTarget(play, f, f.target, f.action))) {
        return;
    }
    if (BiggoronField(f) && f.action == TESS_ACTION_L40 && !Tesseract_CanUseTechnique(id, f.action)) return;
    const bool guardSweep = IsGuardSweep(f);
    if (guardSweep) {
        if (!Tesseract_CanUseTechnique(id, f.action)) return;
        f.guardSweep = SelectGuardSweep(play, f, f.target, true);
        if (!f.guardSweep.ally) return;
        f.guardSweep.releaseFrame = play->gameplayFrames;
    }
    const bool mirrorReturn = IsNabooruMirror(f);
    if (mirrorReturn) {
        if (!Tesseract_CanUseTechnique(id, f.action)) return;
        f.mirrorProjectile = IncomingMirrorFire(play, f, f.target);
        if (!f.mirrorProjectile) return;
        if (EquippedArtifact(id, ArtifactEffect::TwinReflection) &&
            !MirrorReturnTarget(play, f, f.mirrorProjectile->world.pos)) {
            f.mirrorProjectile = nullptr;
            return;
        }
    }
    const bool riposte = IsNabooruRiposte(f);
    const bool shieldStance = id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() &&
                              f.action == TESS_ACTION_L70;
    if (riposte && (!Tesseract_CanUseTechnique(id, f.action) || f.recovery || f.target != f.heavyBlock ||
        !VisibleInRoom(play, f.target) || !CanReach(play, f, f.target, f.kit->range))) return;
    if (shieldStance) {
        if (!Tesseract_CanUseTechnique(id, f.action) || f.recovery || !VisibleInRoom(play, f.target) ||
            !CanReach(play, f, f.target, ShieldStanceRange)) return;
        f.shieldStance = SelectShieldStance(play, f);
        if (!f.shieldStance.ticks) return;
    }
    const bool casterNeedle = IsSheikFieldCasterNeedle(f);
    if (casterNeedle && (!Tesseract_CanUseTechnique(id, f.action) || !SheikCasterNeedleTarget(play, f, f.target))) {
        return;
    }
    const bool twinNeedles = IsTwinNeedles(f);
    if (twinNeedles && (!Tesseract_CanUseTechnique(id, f.action) || !ExposedForTwinNeedles(play, f, f.target) ||
                        !SecondNeedleTarget(play, f, f.target))) return;
    const bool feintFollowup = IsSheikFieldFeintFollowup(f);
    if (feintFollowup &&
        (!Tesseract_CanUseTechnique(id, f.action) || !SheikFeintFollowupTarget(play, f, f.target, f.action))) return;
    const bool waterAttack = IsRutoFieldWater(f);
    if (waterAttack && !RutoWaterTarget(play, f, f.target)) return;
    const bool hoverPivot = id == TESS_RECRUIT_IMPA && f.action == TESS_ACTION_L40 && !f.burst &&
                            !Tesseract_TrialRunning();
    Vec3f pivotPosition{};
    if (hoverPivot && (!Tesseract_CanUseTechnique(id, f.action) ||
        !HoverPivotPosition(play, f, f.target, pivotPosition))) return;
    Vec3f first{}, second{};
    if (IsThrustCounter(f) && (!Tesseract_CanUseTechnique(id, f.action) ||
        !ThrustCounterTarget(play, f, f.target, ThrustCounterWindup, first) ||
        Math_Vec3f_DistXYZ(&f.actor.world.pos, &f.impaActionPosition) > 4.0f)) return;
    if (IsTwinIntercept(f) && (!Tesseract_CanUseTechnique(id, f.action) ||
        !TwinInterceptRoute(play, f, f.target, first, second))) return;
    Actor* feintAlly = nullptr;
    if (!f.burst && !Tesseract_TrialRunning() && IsWoundedFeint(id, f.action)) {
        if (!Tesseract_CanUseTechnique(id, f.action)) return;
        feintAlly = WoundedFeintAlly(play, f, f.target);
        if (!feintAlly) return;
    }
    AllyWard ward{};
    if (!f.burst && !Tesseract_TrialRunning()) {
        if (IsNaviAllyWard(id, f.action)) {
            if (!VisibleInRoom(play, f.target)) return;
            ward = SelectNaviWard(play, f, f.action);
            if (!ward.ticks) return;
        } else if (IsRauruWard(id, f.action)) {
            if (!Tesseract_CanUseTechnique(id, f.action) || !RauruWardThreat(play, f.target, f.action)) return;
            ward = SelectRauruWard(play, f, f.action);
            if (!ward.ticks) return;
        }
    }
    const bool dispel = IsRauruFieldDispel(f);
    if (dispel) {
        if (!Tesseract_CanUseTechnique(id, f.action)) return;
        if (IsDispelShot(f.action) ? !FreshMagicGuard(f.target) : !CanFollowDispel(play, f, f.target)) return;
    }
    const bool circle = id == TESS_RECRUIT_RAURU && !f.burst && !Tesseract_TrialRunning() &&
                        f.action == TESS_ACTION_L100;
    if (circle && (!Tesseract_CanUseTechnique(id, f.action) || !FreshMagicGuard(f.target))) return;
    if (IsFocusedMark(f) && (!Tesseract_CanUseTechnique(id, f.action) ||
        (f.focusedMarkLocked && f.target != GET_PLAYER(play)->focusActor) ||
        !CanReach(play, f, f.target, f.kit->range) || !FocusedMarkThreat(play, f.target, true))) return;
    const int mana = f.burst ? 0 : ManaCost(id, f.action);
    u32 thirdCupCopy = 0;
    if (mana) {
        if (!Tesseract_TrySpendMana(id, mana)) return;
        const bool support = IsRauruWard(id, f.action) ||
                             (id == TESS_RECRUIT_RUTO && (f.action == TESS_ACTION_L10 || f.action == TESS_ACTION_L55));
        if (support && mana > TesseractGear::ThirdCupManaRefund && !Tesseract_TrialRunning()) {
            if (const auto* cup = TesseractGear::WornThirdCup(id)) thirdCupCopy = cup->id;
        }
        if (IsCaster(id)) Tesseract_CreatureCastCommitted(play, id);
    }
    if (id == TESS_RECRUIT_RAURU) {
        auto& cast = markedFocusCasts[id];
        cast = {};
        if (mana >= TesseractGear::MarkedFocusRefund && !Tesseract_TrialRunning() &&
            (f.action == TESS_ACTION_PERSONAL || f.action == TESS_ACTION_L55)) {
            if (const u32 copy = TesseractGear::WornMarkedFocusCopy(id)) {
                cast = { &f.actor, play->gameplayFrames, copy, play->roomCtx.curRoom.num };
            }
        }
    }
    if (id == TESS_RECRUIT_RAURU) {
        f.lightReturnsCastCopy = (mana || f.burst || IsRadiantShot(f)) && !Tesseract_TrialRunning()
                                     ? TesseractGear::WornLightReturnsCopy() : 0;
        f.lightReturnsBubble = nullptr;
    }
    f.credited = false;
    f.brightchannelTarget = nullptr;
    Vec3f from = Origin(f);
    Vec3f aim = f.target->focus.pos;
    f.actor.shape.rot.y = Math_Vec3f_Yaw(&from, &aim);
    f.inspectionRecovery = false;
    f.cooldown = f.kit->cooldown - (f.cleanLanding ? 8 : 0);
    f.cleanLanding = false;
    f.protectRecovery = false;
    if (f.signature) {
        f.signatureCooldown = f.cooldown + 20;
    }
    if (ward.ticks) {
        if (mana && IsRauruWard(id, f.action) && f.sharedWell.ticks) {
            if (LiveSharedWell(play, f) && ward.charges[0].ally == f.sharedWell.recipient &&
                ward.charges[0].id == f.sharedWell.recipientId) {
                ward.ticks += TesseractGear::SharedWellWardTicks;
            }
            f.sharedWell = {};
        }
        ward.thirdCupCopy = thirdCupCopy;
        ward.wardingBell = mana && id == TESS_RECRUIT_RAURU && f.action == TESS_ACTION_L40 &&
                           TesseractGear::WornWardingBell(id);
        if (mana && id == TESS_RECRUIT_RAURU) {
            ward.secondWatchCopy = TesseractGear::WornSecondWatchCopy();
            const auto& charge = ward.charges[0];
            TesseractFighterSheet sheet{};
            if (const u32 copy = TesseractGear::WornOpenPalmCopy();
                copy && NearbyWardAlly(play, f, charge.id, sheet) == charge.ally && sheet.currentHp <= sheet.hp / 2) {
                ward.openPalmCopy = copy;
            }
        }
        if (id == TESS_RECRUIT_RAURU) f.spellWard = ward;
        else f.naviWard = ward;
        for (const auto& charge : ward.charges) {
            if (charge.ally) Spark(play, charge.ally->focus.pos, f.kit->color);
        }
        return;
    }
    if (hoverPivot) {
        MoveImpa(f, pivotPosition);
        f.actor.shape.rot.y = Actor_WorldYawTowardActor(&f.actor, f.target);
        f.evade = 7;
        f.flanked = nullptr;
        Spark(play, Origin(f), f.kit->color);
        return;
    }
    if (feintAlly) {
        Smoke(play, f, feintAlly);
        return;
    }
    // Hookshot establishes the tether. Water takes the native projectile damage response.
    f.attack.info.toucher.dmgFlags = waterAttack ? DMG_ARROW_NORMAL : f.kit->damage;
    if (IsThrustCounter(f)) {
        SubmitHit(play, f, first, 16, StrikeBearing::Melee);
        Spark(play, first, f.kit->color);
        return;
    }
    if (IsTwinIntercept(f)) {
        f.interceptSecond = false;
        f.interceptLocked = GET_PLAYER(play)->focusActor == f.target;
        f.interceptHit = {};
        f.impaActionPosition = first;
        f.interceptEnd = { second.x - f.target->world.pos.x, 0.0f, second.z - f.target->world.pos.z };
        ImpaIntercept(play, f, first);
        return;
    }
    f.forgedHorizonContact = false;
    f.horizonHit = {};
    if (guardSweep) {
        const Vec3f peer = f.guardSweep.hits[1].foe->world.pos;
        const Vec3f primary = f.target->world.pos;
        aim = { (primary.x + peer.x) * 0.5f, (primary.y + peer.y) * 0.5f + 25.0f,
                (primary.z + peer.z) * 0.5f };
        SubmitHit(play, f, aim, GuardSweepRadius, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    if (forgeFollowup || focusedCleave) {
        if (forgeFollowup) {
            f.forge.phase = ForgePhase::Swing;
            f.forge.frame = play->gameplayFrames;
        } else if (f.action == TESS_ACTION_L100) {
            // The native giant-sword jump entry supplies the overhead damage response.
            f.attack.info.toucher.dmgFlags = DMG_JUMP_GIANT;
            Vec3f above = aim;
            above.y += QuarryOverheadHeight;
            Spark(play, above, f.kit->color);
            aim.y += 8.0f;
        }
        SubmitHit(play, f, aim, 18, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    if (riposte) {
        f.heavyBlock = nullptr;
        aim.y = f.target->world.pos.y + 25.0f;
        SubmitHit(play, f, aim, 19, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    if (twinNeedles) {
        f.twinSecond = false;
        // Use the normal arrow entry so the native Stalfos body applies damage even during stun.
        f.attack.info.toucher.dmgFlags = DMG_ARROW_NORMAL;
        LaunchShot(f, from, aim, 28.0f);
        return;
    }
    if (casterNeedle) {
        LaunchShot(f, from, aim, f.action == TESS_ACTION_L55 ? 56.0f : 42.0f);
        return;
    }
    if (feintFollowup) {
        if (f.action == TESS_ACTION_L40) {
            f.attack.info.toucher.dmgFlags = DMG_SLASH_MASTER;
            SubmitHit(play, f, aim, 16, StrikeBearing::Melee);
            Spark(play, aim, f.kit->color);
        } else {
            // Stalfos use the native arrow damage entry for the needle follow-up.
            f.attack.info.toucher.dmgFlags = DMG_ARROW_NORMAL;
            LaunchShot(f, from, aim, 28.0f);
        }
        return;
    }
    // Let enemies interpret their native elemental, grapple and weapon damage types.
    if (id == TESS_RECRUIT_COUNTERPART && LINK_IS_CHILD) {
        f.attack.info.toucher.dmgFlags = DMG_SLASH_KOKIRI;
    }
    if (mirrorReturn || shieldStance || IsGuardTechnique(f)) {
        if (id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning()) {
            f.spellWard = {};
            f.spellWard.ticks = 65;
            f.spellWard.thirdCupCopy = thirdCupCopy;
        } else if (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI || id == TESS_RECRUIT_RUTO) {
            f.ward = f.action == TESS_ACTION_L100 ? 110 : 65;
        } else {
            f.guarding = f.burst ? 58 : shieldStance ? f.shieldStance.ticks : 23;
            if (id == TESS_RECRUIT_NABOORU && f.temperedGuard && HasFieldMastery(f)) {
                f.temperedGuard = 0;
                f.guarding += 10;
            }
        }
        Spark(play, from, f.kit->color);
        if (shieldStance) {
            f.shieldStance.ticks = f.guarding;
            for (const auto& charge : f.shieldStance.charges) {
                if (charge.ally) Spark(play, charge.ally->focus.pos, f.kit->color);
            }
        }
        return;
    }
    if ((id == TESS_RECRUIT_SHEIK && f.signature) || (id == TESS_RECRUIT_IMPA && f.action == TESS_ACTION_L25)) {
        // Let a baited native swing commit before sending a follow-up.
        if (Smoke(play, f)) return;
    }
    if (id == TESS_RECRUIT_RUTO && f.action == TESS_ACTION_L10) {
        const u32 answeredCallCopy = mana && !Tesseract_TrialRunning() ? TesseractGear::WornAnsweredCallCopy() : 0;
        for (u8 other : gSaveContext.ship.tesseract.activeParty) {
            if (!other || other >= TESS_RECRUIT_COUNT || other == id) continue;
            Actor* ally = active[other] && !active[other]->down ? &active[other]->actor : Tesseract_PilotAlly(other);
            if (!ally) continue;
            Vec3f goal = GET_PLAYER(play)->actor.world.pos;
            float prior = Actor_WorldDistXZToActor(ally, f.target);
            TesseractFighterSheet rescued{};
            const bool belowHalf = answeredCallCopy && LivingWardAlly(play, other) == ally &&
                                   Tesseract_GetFighterSheet(other, &rescued) && rescued.currentHp > 0 &&
                                   2 * rescued.currentHp < rescued.hp;
            if (prior < 75 && Math_Vec3f_DistXZ(&goal,&f.target->world.pos) > prior + 12 &&
                Step(play, *ally, goal, 50)) {
                bool showGearEffect = Tesseract_GrantRescueLineGrip(play, other, ally);
                if (belowHalf && Actor_WorldDistXZToActor(ally, f.target) > prior) {
                    f.answeredCall = { answeredCallCopy, play->gameplayFrames, play->sceneNum,
                                       play->roomCtx.curRoom.num, TesseractGear::AnsweredCallActiveTicks };
                    showGearEffect = true;
                }
                if (!Tesseract_TrialRunning() && TesseractGear::WornSafePassage()) {
                    const FieldResistanceGrant grant{ ally, play->gameplayFrames, play->roomCtx.curRoom.num,
                                                      TesseractGear::SafePassageTicks };
                    if (LiveFieldResistance(play, other, grant)) {
                        safePassage[other] = grant;
                        showGearEffect = true;
                    }
                }
                if (showGearEffect) Spark(play, ally->focus.pos, f.kit->color);
                Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
                CreditThirdCup(id, thirdCupCopy);
                ProtectedAlly(f);
                break;
            }
        }
        return;
    }
    if (circle) {
        if (!BreakMagicGuard(f.target)) return;
        ObserveLightReturnsBubble(play, f, f.target);
        RevealDispelWeakness(play, f, f.target);
        Spark(play, aim, f.kit->color);
        f.dispelled = f.target;
        f.dispelFrame = play->gameplayFrames;
        CreditHit(f);
        for (int angle = 0; angle < 0x10000; angle += 0x2000) {
            const s16 direction = static_cast<s16>(angle);
            const Vec3f edge{ aim.x + Math_SinS(direction) * DispellingCircleRadius, aim.y,
                              aim.z + Math_CosS(direction) * DispellingCircleRadius };
            if (Clear(play, aim, edge)) Spark(play, edge, f.kit->color);
        }
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
            if (foe != f.target && Tesseract_FieldCanTarget(play, foe) &&
                Math_Vec3f_DistXYZ(&aim, &foe->focus.pos) <= DispellingCircleRadius &&
                Clear(play, aim, foe->focus.pos) && BreakMagicGuard(foe)) {
                ObserveLightReturnsBubble(play, f, foe);
                RevealDispelWeakness(play, f, foe);
                Spark(play, foe->focus.pos, f.kit->color);
            }
        }
        return;
    }
    if (waterAttack && f.action == TESS_ACTION_L100) {
        SubmitHit(play, f, aim, CurrentSweepRadius);
        for (Actor* foe : f.tethered) {
            if (RutoSweepTarget(play, f, foe)) Spark(play, foe->focus.pos, f.kit->color);
        }
        return;
    }
    if (f.attack.info.toucher.dmgFlags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT)) {
        Tesseract_CreatureLightAttack(play, id, &f.actor);
    }
    if ((f.burst || f.action == TESS_ACTION_L100) && (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI ||
                                                       id == TESS_RECRUIT_RUTO)) {
        SubmitHit(play, f, aim, 84);
        Spark(play, aim, f.kit->color);
        return;
    }
    if (!f.burst && BasicScoutSpear(id, f.action)) {
        // Use the native physical damage response. The narrow forward contact is the spear thrust.
        f.attack.info.toucher.dmgFlags = id == TESS_RECRUIT_COUNTERPART && LINK_IS_CHILD ? DMG_SLASH_KOKIRI : DMG_SLASH_MASTER;
        const float reach = std::min(ScoutSpearRange - 16.0f, Actor_WorldDistXZToActor(&f.actor, f.target));
        from.x += Math_SinS(f.actor.shape.rot.y) * reach;
        from.z += Math_CosS(f.actor.shape.rot.y) * reach;
        SubmitHit(play, f, from, 18, StrikeBearing::Melee);
        Spark(play, from, f.kit->color);
        return;
    }
    if (f.kit->range < 100) {
        if (id == TESS_RECRUIT_COUNTERPART) {
            static f32 linkPitch = 1.0f, linklePitch = 1.122462f;
            Audio_PlaySfxGeneral(LINK_IS_CHILD ? NA_SE_VO_LI_SWORD_N_KID : NA_SE_VO_LI_SWORD_N, &f.actor.projectedPos,
                                 4, gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK ? &linklePitch : &linkPitch,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        }
        float reach = std::min(f.kit->range - 16, Actor_WorldDistXZToActor(&f.actor, f.target));
        from.x += Math_SinS(f.actor.shape.rot.y) * reach;
        from.z += Math_CosS(f.actor.shape.rot.y) * reach;
        const int radius = f.burst || f.action == TESS_ACTION_L100 ? 62 : id == TESS_RECRUIT_BIGGORON ? 42 : 25;
        SubmitHit(play, f, from, radius, StrikeBearing::Melee);
        Spark(play, from, f.kit->color);
        return;
    }
    if (dispel && f.action == TESS_ACTION_L55) f.dispelled = nullptr;
    LaunchShot(f, from, aim, id == TESS_RECRUIT_SHEIK ? 28.0f : 20.0f);
}

void TickShot(PlayState* play, Fighter& f) {
    Vec3f next{ f.shot.x + f.velocity.x, f.shot.y + f.velocity.y, f.shot.z + f.velocity.z };
    if (!Clear(play, f.shot, next)) {
        f.flight = 0;
        return;
    }
    --f.flight;
    f.shot = next;
    Spark(play, next, f.kit->color);
    const int radius = IsNabooruMirror(f) && f.action == TESS_ACTION_L100 ? 8 : 14;
    SubmitHit(play, f, next, radius, StrikeBearing::Projectile);
}

void CreditHit(Fighter& f) {
    if (f.credited) {
        return;
    }
    f.credited = true;
    if (IsShadowPass(f)) return;
    const int id = f.kit->id;
    if (IsTwinNeedles(f)) {
        if (!f.twinSecond) {
            Tesseract_RecordContribution(id, TESS_OUTCOME_HIT);
            f.follow = 4;
        }
        return;
    }
    if (IsTwinIntercept(f)) {
        if (!f.interceptSecond) Tesseract_RecordContribution(id, TESS_OUTCOME_HIT);
        return;
    }
    if (!f.burst) {
        Tesseract_RecordContribution(id, TESS_OUTCOME_HIT);
    }
    if ((id == TESS_RECRUIT_IMPA || id == TESS_RECRUIT_SHEIK || id == TESS_RECRUIT_COUNTERPART) &&
        (f.burst || f.action == TESS_ACTION_L100)) {
        f.follow = 4;
    }
}

bool FieldBodyBlocked(const Actor* target) {
    // These actors discard a soft body hit when their own native guard bounces.
    switch (target->id) {
        case ACTOR_EN_TEST:
            return reinterpret_cast<const EnTest*>(target)->shieldCollider.base.acFlags & AC_BOUNCED;
        case ACTOR_EN_WF:
            // Plated already rejects the matching attack before its body can register the hit.
            return Tesseract_CreatureAffix(target) != TESS_CREATURE_PLATED &&
                   (reinterpret_cast<const EnWf*>(target)->colliderSpheres.base.acFlags & AC_BOUNCED);
        case ACTOR_EN_IK:
            return reinterpret_cast<const EnIk*>(target)->shieldCollider.base.acFlags & AC_BOUNCED;
        default:
            return false;
    }
}

void ResolveShieldStance(PlayState* play, Fighter& f) {
    auto& stance = f.shieldStance;
    if (!stance.ticks) return;
    if (!f.guarding || f.burst || regrouping || Tesseract_TrialRunning() ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70)) {
        stance = {};
        return;
    }
    const u32 frame = play->gameplayFrames;
    for (auto& charge : stance.charges) {
        if (!WardChargeActive(stance, charge)) {
            charge = {};
            continue;
        }
        if (LivingWardAlly(play, charge.id) != charge.ally) {
            charge = {};
            continue;
        }
        if (charge.pending) {
            charge.pending = false;
            // The native shield suppresses Link's body response for the entire collision pass.
            if (charge.id == TESS_RECRUIT_NONE && stance.shieldContact && stance.shieldFrame == charge.contactFrame) {
                charge.contact = nullptr;
                charge.threat = nullptr;
                continue;
            }
            if (charge.contactFrame == frame) {
                Spark(play, charge.hit, f.kit->color);
                Tesseract_RecordContribution(TESS_RECRUIT_NABOORU, TESS_OUTCOME_GUARD);
                Tesseract_DimmingWardStrike(play, charge.contact, charge.ally, nullptr);
            }
        }
        if (charge.contact && (!charge.threat || frame - charge.contactFrame > 1)) charge = {};
    }
}

void ResolveHit(PlayState* play, Fighter& f) {
    // Resolve the registered Undertow once, including misses. A previous tether can still have a pending hit at commit.
    const u32 undertow = f.stolenTime.submitted && f.strikeBearingFrame == play->gameplayFrames
                             ? f.stolenTime.burstCopy : 0;
    if (f.stolenTime.submitted) {
        f.stolenTime.submitted = false;
        f.stolenTime.burstCopy = 0;
    }
    if (!f.flight || (f.attack.base.atFlags & AT_HIT)) f.brightchannelTarget = nullptr;
    if (f.guardSweep.ally && play->gameplayFrames - f.guardSweep.releaseFrame > 1) f.guardSweep = {};
    if (f.counterpartStagger.target) f.counterpartStagger = {};
    if (f.riposteStagger.target) f.riposteStagger = {};
    f.pivotHit = {};
    if (f.interceptSecond) f.interceptHit = {};
    if (f.quickCounter && !f.follow) f.quickCounter = false;
    if (IsThrustCounter(f)) {
        const bool bounced = (f.attack.base.atFlags & AT_BOUNCED) != 0;
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
        if (!bounced || f.windup || !Tesseract_CanUseTechnique(f.kit->id, f.action) ||
            !VisibleInRoom(play, f.target) || !CanReach(play, f, f.target, f.kit->range) ||
            !SpearWindingUp(*f.target, 1)) return;
        // Only this Moblin's front tris admit this strike. BUMP_NO_AT_INFO suppresses AT_HIT.
        EnMb_SetupSpearEndChargeQuick(reinterpret_cast<EnMb*>(f.target));
        Spark(play, f.target->focus.pos, f.kit->color);
        Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_INTERRUPT);
        return;
    }
    if (IsGuardSweep(f)) {
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
        return;
    }
    // Iron Knuckle shields can bounce a hit without setting AT_HIT.
    if (BiggoronField(f) && f.action == TESS_ACTION_L40 && (f.attack.base.atFlags & AT_BOUNCED) &&
        Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_L40)) {
        f.cooldown = std::min(f.cooldown, 24);
        f.signatureCooldown = std::min(f.signatureCooldown, 38);
    }
    if (!(f.attack.base.atFlags & AT_HIT)) {
        if (IsNabooruRiposte(f) || (BiggoronField(f) && f.action == TESS_ACTION_L40)) {
            f.attack.base.atFlags &= ~AT_BOUNCED;
        }
        return;
    }
    Actor* hit = f.attack.base.at;
    bool bounced = (f.attack.base.atFlags & AT_BOUNCED) != 0;
    f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    f.attack.base.at = nullptr;
    f.flight = 0;
    if (!Tesseract_FieldCanTarget(play, hit)) {
        return;
    }
    const int id = f.kit->id;
    if (id == TESS_RECRUIT_IMPA && f.credited && hit == f.target && !f.burst && !f.recovery && !Tesseract_TrialRunning() &&
        Tesseract_CanUseTechnique(id, TESS_ACTION_L40) && hit->category == ACTORCAT_ENEMY &&
        VisibleInRoom(play, hit) && hit->colChkInfo.damage && IsImpaFlank(*hit, f.actor.world.pos)) {
        const auto* body = f.attack.info.atHit;
        const auto* touch = f.attack.info.atHitInfo;
        if (body && body->actor == hit && touch && touch->acHit == &f.attack.base &&
            touch->acHitInfo == &f.attack.info && (touch->bumperFlags & BUMP_HIT) &&
            !(touch->bumperFlags & BUMP_NO_DAMAGE) && Tesseract_FieldCleaveBodyTakesDamage(body)) {
            f.pivotHit = { hit, play->gameplayFrames, hit->colChkInfo.health };
        }
    }
    if (IsRutoFieldWater(f) || IsSheikFieldFeintFollowup(f) || IsTwinNeedles(f)) return;
    const auto* casterBody = id == TESS_RECRUIT_SHEIK && hit->id == ACTOR_EN_ANUBICE ?
                             &reinterpret_cast<const EnAnubice*>(hit)->collider : nullptr;
    const bool needleContact = !bounced && casterBody && ExposedCaster(hit) &&
                               f.attack.info.atHit == &casterBody->base && casterBody->info.acHit == &f.attack.base;
    const bool needleWound = needleContact && !f.burst && !Tesseract_TrialRunning() &&
                             f.attack.info.toucher.dmgFlags == DMG_SLINGSHOT &&
                             EquippedUncommonPrefix(id, UncommonPrefix::Needlewound);
    if (IsSheikFieldCasterNeedle(f)) {
        // Anubis is immune to needle damage. Its native body still registers the contact.
        if (hit == f.target && needleContact) {
            if (f.action == TESS_ACTION_L55) {
                auto& caster = *reinterpret_cast<EnAnubice*>(hit);
                CancelAnubisCast(play, f, caster, true, bounced);
            }
            f.crazegrip.shotCopy = 0; // Prepared Needle also earns interrupt credit without canceling the cast.
            hit->freezeTimer = (f.action == TESS_ACTION_L25 ? 10 : 7) + (needleWound ? NeedlewoundStagger : 0);
            Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
            Spark(play, hit->focus.pos, f.kit->color);
        }
        return;
    }
    if (IsNabooruRiposte(f)) {
        const auto* body = f.attack.info.atHit;
        const auto* contact = f.attack.info.atHitInfo;
        if (!f.recovery && !bounced && hit == f.target && hit == f.blockedThreat && f.credited &&
            hit->colChkInfo.damage > 0 && body && body->actor == hit && contact && contact->acHit == &f.attack.base &&
            contact->acHitInfo == &f.attack.info && (contact->bumperFlags & BUMP_HIT) &&
            !(contact->bumperFlags & BUMP_NO_DAMAGE) && Tesseract_FieldCleaveBodyTakesDamage(body)) {
            // Wait until the native enemy update applies damage before installing a freeze.
            f.riposteStagger = { hit, play->gameplayFrames, hit->colChkInfo.health };
        }
        return;
    }
    if (bounced) {
        if (id == TESS_RECRUIT_BIGGORON && f.signature && Tesseract_IsTrialTarget(hit)) {
            Tesseract_TrialEvent(id, TESS_TRIAL_GUARD_BREAK, hit);
            f.recoverGuard = 15;
            return;
        }
        const bool fieldCleave = BiggoronField(f) && ForgeCleave(f.action);
        const bool ordinaryBiggoron = id == TESS_RECRUIT_BIGGORON &&
            (f.burst || Tesseract_TrialRunning() || f.action == TESS_ACTION_MASTERY ||
             (fieldCleave && hit->id == ACTOR_EN_TEST &&
              f.attack.info.atHit == &reinterpret_cast<EnTest*>(hit)->shieldCollider.base));
        if (hit->id == ACTOR_EN_TEST && (f.signature || f.burst) &&
            (id == TESS_RECRUIT_COUNTERPART || ordinaryBiggoron)) {
            EnTest_SetupRecoil(reinterpret_cast<EnTest*>(hit));
            Tesseract_CompanionSawGuardBreak(play, hit);
            Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
            f.recoverGuard = 15;
        }
        return;
    }
    if (id == TESS_RECRUIT_NAVI) {
        MarkTarget(hit, Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL) ? 85 : 44);
        Tesseract_TrialEvent(id, TESS_TRIAL_MARK, hit);
    } else if (id == TESS_RECRUIT_RUTO && !hit->freezeTimer &&
               f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT) {
        bool tetherLanded = false;
        if (std::fabs(hit->speedXZ) > 0.5f) {
            Tesseract_TrialEvent(id, TESS_TRIAL_TETHER, hit);
        }
        if (!Tesseract_IsTrialTarget(hit)) {
            const bool longTether = f.action == TESS_ACTION_L40 && !f.burst && !Tesseract_TrialRunning();
            const Collider* hurtbox = f.attack.info.atHit;
            tetherLanded = !f.burst && !Tesseract_TrialRunning() &&
                           (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_L40 ||
                            f.action == TESS_ACTION_PERSONAL) &&
                           hurtbox && hurtbox->actor == hit &&
                           !(hurtbox->acFlags & (AC_HARD | AC_NO_DAMAGE)) && f.attack.info.atHitInfo &&
                           !(f.attack.info.atHitInfo->bumperFlags & BUMP_NO_DAMAGE) && CanTakeRutoWater(play, hit);
            if (longTether) {
                tetherLanded = tetherLanded && hit == f.target && (hurtbox->acFlags & AC_HIT) &&
                               f.attack.info.atHitInfo->acHit == &f.attack.base &&
                               f.attack.info.atHitInfo->acHitInfo == &f.attack.info && !FieldBodyBlocked(hit);
            }
            if (!longTether || tetherLanded) {
                hit->freezeTimer = f.action == TESS_ACTION_L40 || f.burst ? 12 : 6;
                const auto* undertowHit = f.attack.info.atHitInfo;
                if (undertow && f.burst && hurtbox && hurtbox->actor == hit && undertowHit &&
                    (hurtbox->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE)) == AC_HIT &&
                    (undertowHit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
                    hurtbox->ac == &f.actor && undertowHit->acHit == &f.attack.base &&
                    undertowHit->acHitInfo == &f.attack.info && !Tesseract_TrialRunning() &&
                    LivingWardAlly(play, TESS_RECRUIT_RUTO) == &f.actor &&
                    TesseractGear::WornStolenTimeCopy() == undertow) {
                    f.stolenTime.pendingCopy = undertow;
                }
            }
            if (tetherLanded) {
                f.tethered = { hit, nullptr };
                f.tetherFrame = play->gameplayFrames;
                const auto* contact = f.attack.info.atHitInfo;
                const bool braided = hit == f.target && (hurtbox->acFlags & AC_HIT) && hurtbox->ac == &f.actor &&
                    contact->acHit == &f.attack.base && contact->acHitInfo == &f.attack.info &&
                    (contact->bumperFlags & BUMP_HIT) && !FieldBodyBlocked(hit) &&
                    TesseractGear::EquippedMagicPrefix(id, TesseractGear::MagicPrefix::Braidbound);
                f.tetherWindow = RutoTetherWindow + (braided ? BraidboundTicks : 0);
                if (hit == f.target && IsMasterySignature(f) && (hurtbox->acFlags & AC_HIT) &&
                    f.attack.info.atHitInfo->acHit == &f.attack.base && !FieldBodyBlocked(hit) &&
                    CanReach(play, f, hit, f.kit->range)) {
                    OpenForLead(play, f, hit);
                }
            }
        }
        if (f.burst || (f.signature && Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL))) {
            for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
                if (other != hit && Tesseract_FieldCanTarget(play, other) &&
                    Math_Vec3f_DistXYZ(&hit->focus.pos, &other->focus.pos) < 92 && Clear(play, hit->focus.pos, other->focus.pos)) {
                    if (tetherLanded && !other->freezeTimer && CanTakeRutoWater(play, other)) f.tethered[1] = other;
                    other->freezeTimer = 6;
                    Spark(play, other->focus.pos, f.kit->color);
                    break;
                }
            }
        }
    } else if (f.kit->id == TESS_RECRUIT_SHEIK && Casting(hit)) {
        if (Tesseract_IsTrialTarget(hit)) {
            Tesseract_TrialEvent(id, TESS_TRIAL_CASTER_INTERRUPT, hit);
        } else {
            auto& caster = *reinterpret_cast<EnAnubice*>(hit);
            CancelAnubisCast(play, f, caster, needleContact, bounced);
            f.crazegrip.shotCopy = 0;
            if (needleWound) hit->freezeTimer = NeedlewoundStagger;
        }
        Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
    } else if (id == TESS_RECRUIT_IMPA) {
        s16 flank = Actor_WorldYawTowardPoint(hit, &f.actor.world.pos) - hit->shape.rot.y;
        if (std::abs(static_cast<int>(flank)) > 0x3000) {
            Tesseract_TrialEvent(id, TESS_TRIAL_FLANK, hit);
        }
    } else if ((id == TESS_RECRUIT_NABOORU || id == TESS_RECRUIT_COUNTERPART) && f.recentBlock) {
        const bool practice = Tesseract_TrialRunning();
        if (hit == f.blockedThreat) Tesseract_TrialEvent(id, TESS_TRIAL_COUNTER, hit);
        if (f.action == TESS_ACTION_L25 || Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL)) {
            if (id == TESS_RECRUIT_NABOORU || practice) {
                const u16 previousFreeze = hit->freezeTimer;
                hit->freezeTimer = std::max<u16>(hit->freezeTimer, 5);
                // The upgraded reply freezes before the enemy can process HP. Require its own fresh stagger.
                if (!previousFreeze && id == TESS_RECRUIT_NABOORU && !practice && hit == f.blockedThreat) {
                    FinishCircleGuard(play, hit, false, true);
                }
                if (!previousFreeze && id == TESS_RECRUIT_NABOORU && !practice && !regrouping &&
                    Tesseract_CreatureAffix(hit) == TESS_CREATURE_CROSSED_WARD && FieldActive(play) &&
                    LivingWardAlly(play, id) == &f.actor && f.attack.base.actor == &f.actor) {
                    Tesseract_CrossedWardGauntletStagger(play, hit, &f.attack.base, &f.attack.info, previousFreeze);
                }
            } else if (!f.burst && !f.recovery && f.credited && hit == f.blockedThreat &&
                       hit->colChkInfo.damage > 0) {
                const auto* body = f.attack.info.atHit;
                const auto* contact = f.attack.info.atHitInfo;
                if (body && body->actor == hit && contact && contact->acHit == &f.attack.base &&
                    (contact->bumperFlags & BUMP_HIT) && !(contact->bumperFlags & BUMP_NO_DAMAGE) &&
                    Tesseract_FieldCleaveBodyTakesDamage(body)) {
                    // Freezing here would skip the enemy update that applies and clears this damage.
                    f.counterpartStagger = { hit, play->gameplayFrames, hit->colChkInfo.health };
                }
            }
        }
    }
}

void Animate(Fighter& f, PlayState* play) {
    const char* pose = f.windup || f.guarding ? f.kit->strike : f.moving ? f.kit->walk : f.kit->idle;
    if (!pose) {
        return;
    }
    if (f.kit->id == TESS_RECRUIT_COUNTERPART) {
        if (f.windup && !f.burst && BasicScoutSpear(f.kit->id, f.action)) {
            pose = gPlayerAnim_link_fighter_pierce_kiru;
        }
        f.heroFrame = pose != f.pose ? 0 : (f.heroFrame + 1) % (Animation_GetLastFrame((void*)pose) + 1);
        AnimationContext_SetLoadFrame(play, (LinkAnimationHeader*)pose, f.heroFrame, PLAYER_LIMB_MAX, f.heroJoints);
    } else {
        if (f.pose != pose) {
            Animation_MorphToLoop(&f.skel, (AnimationHeader*)pose, -3.0f);
        }
        SkelAnime_Update(&f.skel);
    }
    f.pose = pose;
}

void Cancel(Fighter& f, bool keepFieldEffects = false) {
    f.circleReply = {};
    f.crazegrip.intentCopy = f.crazegrip.shotCopy = 0;
    f.brightchannelTarget = nullptr;
    if (f.interceptSecond && f.interceptHit.body) f.attack.base.atFlags &= ~AT_ON;
    f.interceptSecond = f.interceptLocked = false;
    f.interceptHit = {};
    f.riposteSwing = {};
    f.counterpartStagger = {};
    f.riposteStagger = {};
    f.pivotHit = {};
    f.flanked = nullptr;
    if (f.feintAlly) ClearWoundedFeint(f);
    if (IsShadowPass(f)) EndShadowPass(f);
    if (f.kit->id == TESS_RECRUIT_SHEIK) ClearSheikFeint(f);
    f.twinSecond = false;
    f.target = nullptr;
    f.lastTarget = nullptr;
    f.lastInspected = nullptr;
    f.focusedMarkLocked = false;
    f.windup = f.flight = f.guarding = 0;
    f.burst = false;
    f.cleanLanding = false;
    f.protectRecovery = false;
    if (IsThrustCounter(f) || (f.quickCounter && !f.follow)) f.attack.base.atFlags &= ~AT_ON;
    f.quickCounter = false;
    f.follow = f.evade = f.ward = 0;
    if (f.kit->id == TESS_RECRUIT_RUTO) f.spellWard = {};
    f.mirrorProjectile = nullptr;
    f.mirrorDamage = 0;
    f.mirrorPending = false;
    f.heavyBlock = nullptr;
    f.shieldStance = {};
    f.forge = {};
    f.guardSweep = {};
    f.setFeetContact = false;
    if (!keepFieldEffects) {
        f.sharedWell = {};
        f.naviWard = {};
        f.spellWard = {};
        f.solarWard = {};
        f.horizonHit = {};
        f.dispelled = nullptr;
        f.weakenedGuard = nullptr;
        f.tethered = {};
    }
    f.blockedThreat = nullptr;
    f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    f.attack.base.at = nullptr;
}

void Incapacitate(Fighter& f) {
    Cancel(f);
    f.crazegrip = {};
    f.answeredCall = {};
    f.stolenTime = {};
    f.opening = nullptr;
    f.temperedGuard = f.steadyCleave = 0;
    if (steadyAlly.recipient == &f.actor) steadyAlly = {};
    f.body.base.acFlags &= ~AC_HIT;
    f.recentBlock = f.recentFeint = f.recoverGuard = 0;
    f.thirdBeatStagger = 0;
    f.baited = nullptr;
    if (f.kit->id == TESS_RECRUIT_NAVI) marks.clear();
    f.actor.draw = nullptr;
    f.actor.isDrawn = false;
}

bool ChoosesNabooruRiposte(PlayState* play, Fighter& f) {
    u8 action = TESS_ACTION_BASIC;
    u8 remedyRecipient = 0;
    const char* warningText = nullptr;
    return Choose(play, f, action, remedyRecipient, warningText) == f.heavyBlock && action == TESS_ACTION_L55;
}

constexpr u32 TwinInterceptDelay = 3;
constexpr u32 TwinInterceptWindow = 24;

bool CanContinueTwinIntercept(PlayState* play, Fighter& f) {
    const u32 age = play->gameplayFrames - f.interceptHit.frame;
    return IsTwinIntercept(f) && !f.down && !f.recovery && !regrouping &&
           (f.interceptHit.landed || age == 0) &&
           Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
           Tesseract_FieldCanTarget(play, f.target) &&
           (!(focusing || f.interceptLocked) || GET_PLAYER(play)->focusActor == f.target) &&
           Math_Vec3f_DistXYZ(&f.actor.world.pos, &f.impaActionPosition) <= 4.0f &&
           age < TwinInterceptWindow;
}

int SpendCrazegrip(Fighter& f) {
    const u32 copy = f.crazegrip.pendingCopy;
    if (!copy || f.kit->id != TESS_RECRUIT_SHEIK) return 0;
    f.crazegrip.pendingCopy = 0;
    return !Tesseract_TrialRunning() && copy == TesseractGear::WornCrazegripCopy() ?
        TesseractGear::CrazegripTicks : 0;
}

void Fight(PlayState* play, Fighter& f) {
    if (!f.thirdBeatStagger && f.interceptHit.body) {
        if (CanContinueTwinIntercept(play, f)) return;
        f.interceptHit = {};
    }
    if (!f.thirdBeatStagger && IsShadowPass(f)) {
        TickShadowPass(play, f);
        return;
    }
    if (!f.thirdBeatStagger && Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_RECOVERY) &&
        Tesseract_IsTrialTarget(f.lastTarget)) {
        if (!f.recoverGuard && Actor_WorldDistXZToActor(&f.actor, f.lastTarget) < 104) {
            Vec3f goal = f.actor.world.pos;
            s16 away = Actor_WorldYawTowardPoint(f.lastTarget, &goal);
            goal.x += Math_SinS(away) * 9;
            goal.z += Math_CosS(away) * 9;
            f.moving = Step(play, f.actor, goal, 6);
        }
        return;
    }
    const bool mirrorReturn = IsNabooruMirror(f);
    if (f.flight) {
        if (IsTwinNeedles(f)) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action) && ExposedForTwinNeedles(play, f, f.target)) {
                TickShot(play, f);
            } else {
                f.flight = 0;
            }
            return;
        }
        if (IsSheikFieldFeintFollowup(f)) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action) &&
                SheikFeintFollowupTarget(play, f, f.target, f.action)) {
                TickShot(play, f);
            } else {
                f.flight = 0;
            }
            return;
        }
        if (mirrorReturn && f.action == TESS_ACTION_L100) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
                Tesseract_FieldCanTarget(play, f.target)) {
                TickShot(play, f);
            } else {
                f.flight = 0;
            }
            // Keep the final flight tick's target and action until its native collision resolves.
            return;
        }
        TickShot(play, f);
        // The final shot segment still needs its selected receiver for native collision.
        if (IsFocusedMark(f)) return;
    }
    const bool nabooruField = f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning();
    if (nabooruField && f.action == TESS_ACTION_L70 && f.guarding) {
        if (Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
            CanReach(play, f, f.target, ShieldStanceRange)) return;
        f.guarding = 0;
        f.shieldStance = {};
    }
    if (mirrorReturn && f.guarding) {
        if (Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
            VisibleInRoom(play, f.mirrorProjectile) && f.mirrorProjectile->params == 0 &&
            reinterpret_cast<const EnAnubiceFire*>(f.mirrorProjectile)->unk_15A &&
            (CanReach(play, f, f.target, MirrorReturnRange) ||
             (EquippedArtifact(f.kit->id, ArtifactEffect::TwinReflection) &&
              MirrorReturnTarget(play, f, f.mirrorProjectile->world.pos)))) {
            return;
        }
        f.guarding = 0;
        f.mirrorProjectile = nullptr;
    }
    if (f.thirdBeatStagger) return;
    if (f.windup) {
        if (f.action == TESS_ACTION_RED_POTION || f.action == TESS_ACTION_REVIVE) {
            const bool revive = f.action == TESS_ACTION_REVIVE;
            TesseractFighterSheet sheet{};
            if (focusing || Tesseract_TrialRunning() || (!revive && !PouchReady(play)) || !f.target ||
                RecoveryAlly(play, f, f.remedyRecipient, revive, sheet) != f.target) {
                f.windup = 0;
                f.target = nullptr;
                return;
            }
            if (revive) MoveDuringSupport(play, f);
            if (--f.windup == 0) {
                const auto* cup = revive ? TesseractGear::WornThirdCup(f.kit->id) : nullptr;
                const u32 thirdCupCopy = cup ? cup->id : 0;
                if (CombatNearby(play, f, revive) &&
                    (revive ? Tesseract_ReviveAlly(f.kit->id, f.remedyRecipient)
                            : Tesseract_UseRedPotion(play, f.kit->id, f.remedyRecipient))) {
                    if (!revive && !Tesseract_TrialRunning() && f.kit->id == TESS_RECRUIT_RAURU &&
                        f.remedyRecipient != TESS_RECRUIT_RAURU && f.remedyRecipient != TESS_RECRUIT_NAVI &&
                        LivingWardAlly(play, f.remedyRecipient) == f.target) {
                        if (const u32 copy = TesseractGear::WornSharedWellCopy()) {
                            f.sharedWell = { f.target, copy, f.remedyRecipient, TesseractGear::SharedWellActiveTicks };
                        }
                    }
                    Spark(play, f.target->focus.pos, revive ? f.kit->color : Color_RGBA8{ 255, 100, 130, 255 });
                    if (f.remedyRecipient) Sfx_PlaySfxCentered(NA_SE_SY_HP_RECOVER);
                    Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_SUPPORT);
                    CreditThirdCup(f.kit->id, thirdCupCopy);
                    if (revive && f.kit->id == TESS_RECRUIT_RAURU &&
                        Tesseract_RecordFirstPaidCombatRevive(f.kit->id)) {
                        if (const u32 copy = TesseractGear::WornCarefulReviverCopy()) {
                            carefulReviveWard = {};
                            carefulReviveWard.recipient = f.remedyRecipient;
                            carefulReviveWard.grant = { f.target, play->gameplayFrames, copy,
                                                        play->roomCtx.curRoom.num, f.kit->id };
                        }
                    }
                    if (revive && CanReceiveBorrowedCourage(f.remedyRecipient)) {
                        if (const u32 copy = TesseractGear::WornBorrowedCourageCopy(f.kit->id)) {
                            borrowedCourage[f.remedyRecipient] = {
                                f.target, play->gameplayFrames, copy, play->roomCtx.curRoom.num, f.kit->id
                            };
                        }
                    }
                    f.inspectionRecovery = false;
                    f.cooldown = f.kit->cooldown;
                    f.protectRecovery = false;
                    f.signatureCooldown = 46;
                }
                f.target = nullptr;
            }
            return;
        }
        const float range = !f.burst && BasicScoutSpear(f.kit->id, f.action) ? ScoutSpearRange : f.kit->range;
        if (!CanReach(play, f, f.target, range) || (focusing && f.target != GET_PLAYER(play)->focusActor)) {
            f.windup = 0;
            f.cleanLanding = false;
            if (f.forge.phase == ForgePhase::Windup) f.forge = {};
            return;
        }
        MoveDuringSupport(play, f);
        if (--f.windup == 0) {
            Fire(play, f);
        }
        return;
    }
    if (BiggoronField(f)) {
        if (f.action == TESS_ACTION_L10 && f.guarding) return;
        if (f.forge.phase == ForgePhase::Ready) {
            Actor* foe = f.forge.target;
            if (f.recovery || (focusing && foe != GET_PLAYER(play)->focusActor) || !VisibleInRoom(play, foe) ||
                !CanReach(play, f, foe, f.kit->range)) {
                f.forge = {};
            } else {
                // The NPC updates before the enemy consumes the first collision and starts its flinch.
                if (play->gameplayFrames - f.forge.frame >= 2 && ForgeBodyAvailable(foe)) {
                    f.target = f.lastTarget = foe;
                    f.action = TESS_ACTION_PERSONAL;
                    f.signature = true;
                    f.forge.phase = ForgePhase::Windup;
                    f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &foe->world.pos);
                    f.windup = ForgeFollowupWindup;
                }
                return;
            }
        }
    }
    if (f.follow) {
        if (--f.follow) return;
        if (IsTwinNeedles(f)) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action)) {
                if (Actor* second = SecondNeedleTarget(play, f, f.target)) {
                    f.target = f.lastTarget = second;
                    f.twinSecond = true;
                    f.credited = false;
                    Vec3f from = Origin(f);
                    Vec3f aim = second->focus.pos;
                    f.actor.shape.rot.y = Math_Vec3f_Yaw(&from, &aim);
                    LaunchShot(f, from, aim, 28.0f);
                }
            }
            return;
        }
        if (f.circleReply.copy && f.recentBlock && f.blockedThreat == f.circleReply.attacker) {
            f.circleReply.released = true;
            f.circleReply.impactFrame = play->gameplayFrames + 1;
        }
        if (nabooruField && f.heavyBlock) {
            if (ChoosesNabooruRiposte(play, f)) {
                f.target = f.heavyBlock;
                f.action = TESS_ACTION_L55;
                f.signature = true;
                Fire(play, f);
                if (!f.heavyBlock) return;
            }
            f.heavyBlock = nullptr;
            f.riposteSwing = {};
        }
        const bool reachable = CanReach(play, f, f.target, f.kit->range);
        if (f.quickCounter && (!reachable || f.recovery || f.target != f.blockedThreat || !HasFieldMastery(f))) {
            f.quickCounter = false;
            return;
        }
        if (reachable) {
            // Twin Needles has already returned. This reachable follow-up fires a Basic directly.
            if (const int delay = SpendCrazegrip(f)) {
                f.follow = delay;
                return;
            }
            bool wasBurst = f.burst;
            f.burst = false;
            f.action = TESS_ACTION_BASIC;
            f.signature = false;
            Fire(play, f);
            if (f.quickCounter) f.cooldown = std::min(f.cooldown, 14);
            f.credited = wasBurst;
        }
        return;
    }
    u8 action = TESS_ACTION_BASIC;
    u8 remedyRecipient = 0;
    const char* warningText = nullptr;
    bool focusedMarkLocked = false;
    bool interruptOrder = false;
    Actor* chosen = Choose(play, f, action, remedyRecipient, warningText, &focusedMarkLocked, true, &interruptOrder);
    // A launched attack retains its target and action through collision resolution.
    if (f.flight || (f.attack.base.atFlags & AT_HIT)) {
        return;
    }
    if (warningText && action == TESS_ACTION_L40 && !Tesseract_NaviWarn(play, chosen, warningText)) {
        // If the speech channel is unavailable, keep the ordinary tactics fallback.
        warningText = nullptr;
        chosen = Choose(play, f, action, remedyRecipient, warningText, &focusedMarkLocked, false);
    }
    f.target = chosen;
    if (!f.target) {
        if (f.kit->id != TESS_RECRUIT_NAVI) {
            Formation(play, f);
        }
        return;
    }
    if (action == TESS_ACTION_RED_POTION || action == TESS_ACTION_REVIVE) {
        if (!f.cooldown) {
            f.action = action;
            f.remedyRecipient = remedyRecipient;
            f.burst = f.signature = false;
            f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &f.target->world.pos);
            f.windup = f.kit->windup;
        }
        return;
    }
    if (warningText) {
        if ((action == TESS_ACTION_L40 || Tesseract_NaviWarn(play, f.target, warningText)) &&
            Tesseract_TrySpendMana(f.kit->id, ManaCost(f.kit->id, action))) {
            f.inspectionRecovery = action == TESS_ACTION_L40;
            if (f.inspectionRecovery) {
                f.lastInspected = f.target;
                RecordDawnRelay(play, f, f.target);
                RecordMarkedFocusReveal(play, f, f.target);
                Tesseract_CreatureCastCommitted(play, f.kit->id);
            } else {
                warnedWindups.push_back(f.target);
            }
            f.cooldown = f.kit->cooldown;
            f.signatureCooldown = f.cooldown + 20;
        }
        return;
    }
    f.lastTarget = f.target;
    if (f.kit->id == TESS_RECRUIT_BIGGORON && !Tesseract_TrialRunning() && BiggoronReaction(action)) {
        f.action = action;
        f.signature = true;
        f.burst = false;
        f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &f.target->world.pos);
        f.windup = ForgeFollowupWindup - 2;
        return;
    }
    if (nabooruField && (IsMirrorReturn(action) || action == TESS_ACTION_L70)) {
        f.action = action;
        f.signature = true;
        f.burst = false;
        Fire(play, f);
        return;
    }
    const bool woundedFeint = !Tesseract_TrialRunning() && IsWoundedFeint(f.kit->id, action);
    if (woundedFeint && (f.cooldown || f.flight)) return;
    if (woundedFeint || (f.kit->id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning() && IsSheikFeintFollowup(action))) {
        f.action = action;
        f.signature = true;
        f.burst = false;
        Fire(play, f);
        return;
    }
    if (Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_FEINT) &&
        Actor_WorldDistXZToActor(&f.actor, f.target) > 50) {
        f.moving = Step(play, f.actor, f.target->world.pos, 5);
        return;
    }
    const float range = BasicScoutSpear(f.kit->id, action) ? ScoutSpearRange : f.kit->range;
    if (f.kit->id != TESS_RECRUIT_NAVI && !CanReach(play, f, f.target, range)) {
        f.moving = Step(play, f.actor, f.target->world.pos, 5.0f * Tesseract_GearFootSpeed(f.kit->id));
        return;
    }
    const int basicRecovery = f.protectRecovery && action == TESS_ACTION_BASIC ?
        std::min(8, SuffixBonus(f.kit->id, UncommonSuffix::RestedHand)) : 0;
    if (f.cooldown <= basicRecovery && !f.flight && CanReach(play, f, f.target, range)) {
        Vec3f flank{};
        const bool thrustCounter = f.kit->id == TESS_RECRUIT_IMPA && action == TESS_ACTION_L70 &&
                                   !Tesseract_TrialRunning();
        const bool impaMove = f.kit->id == TESS_RECRUIT_IMPA &&
                              (action == TESS_ACTION_L40 || action == TESS_ACTION_L100) && !Tesseract_TrialRunning();
        if (f.kit->id == TESS_RECRUIT_IMPA && action != TESS_ACTION_BASIC && !impaMove && !thrustCounter) {
            flank = f.target->world.pos;
            const s16 angle = f.target->shape.rot.y + 0x5300;
            flank.x += Math_SinS(angle) * 35;
            flank.z += Math_CosS(angle) * 35;
            if (Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_HOVER)) {
                if (Math_Vec3f_DistXZ(&f.actor.world.pos, &flank) < 14) {
                    flank.x = f.target->world.pos.x - Math_SinS(angle) * 35;
                    flank.z = f.target->world.pos.z - Math_CosS(angle) * 35;
                }
                Tesseract_TrialHoverStrip(&f.actor, flank);
            }
        }
        if (!Tesseract_TrialReady(f.kit->id, f.target, f.kit->windup)) return;
        f.focusedMarkLocked = focusedMarkLocked;
        if (f.kit->id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning()) {
            // A requested interrupt can already be late by the time the needle leaves Sheik's hand.
            const u32 copy = TesseractGear::WornCrazegripCopy();
            f.crazegrip.intentCopy = copy && interruptOrder && InterruptibleCast(f.target) ? copy : 0;
        }
        f.action = action;
        f.signature = action != TESS_ACTION_BASIC;
        f.burst = false;
        f.cleanLanding = false;
        f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &f.target->world.pos);
        if (IsGuardSweep(f)) {
            f.windup = GuardSweepWindup;
            return;
        }
        if (IsSheikFieldCasterNeedle(f) && action == TESS_ACTION_L55) {
            f.windup = 1;
            return;
        }
        if (thrustCounter) {
            f.impaActionPosition = f.actor.world.pos;
            f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
            f.windup = ThrustCounterWindup;
            return;
        }
        if (f.signature && f.kit->id == TESS_RECRUIT_IMPA && !impaMove) {
            bool crossedStrip = false;
            if (Step(play, f.actor, flank, 36.0f, true, &crossedStrip)) {
                f.evade = 7;
                f.cleanLanding = IsMasterySignature(f);
                if (crossedStrip) Tesseract_TrialEvent(f.kit->id, TESS_TRIAL_HOVER, f.target);
            }
        }
        const bool rauruReaction = f.kit->id == TESS_RECRUIT_RAURU && !Tesseract_TrialRunning() &&
                                   (action == TESS_ACTION_L40 || action == TESS_ACTION_L55);
        f.windup = rauruReaction ? RauruReactionWindup : f.kit->windup - (f.cleanLanding ? 2 : 0);
        if (f.kit->id == TESS_RECRUIT_RAURU && Tesseract_UseQuickCast(play, f.kit->id)) {
            f.windup = std::max(1, f.windup / 2);
        }
        if (f.windup > 1 && f.kit->id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning() &&
            (action == TESS_ACTION_BASIC || IsSheikCasterNeedle(action) || action == TESS_ACTION_L100) &&
            EquippedBasicPrefix(f.kit->id, BasicPrefix::Quickdraw)) {
            --f.windup;
        }
        if (action == TESS_ACTION_BASIC) f.windup += SpendCrazegrip(f);
        if (f.kit->id == TESS_RECRUIT_RUTO && PreparingSupport(f.kit->id, action) &&
            f.windup > 1 && LiveAnsweredCall(play, f)) {
            f.windup = std::max(1, f.windup - TesseractGear::AnsweredCallWindupReduction);
            f.answeredCall = {};
        }
        if (f.stolenTime.pendingCopy && f.kit->id == TESS_RECRUIT_RUTO && PreparingSupport(f.kit->id, action)) {
            if (!Tesseract_TrialRunning() && f.stolenTime.pendingCopy == TesseractGear::WornStolenTimeCopy()) {
                f.windup += TesseractGear::StolenTimeTicks;
            }
            f.stolenTime.pendingCopy = 0;
        }
    }
}

void Draw(Actor* actor, PlayState* play);

void Update(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    const int id = f.kit->id;
    if (id == TESS_RECRUIT_RUTO && (f.stolenTime.pendingCopy || f.stolenTime.burstCopy) &&
        (Tesseract_TrialRunning() || play->roomCtx.status || play->transitionTrigger || play->transitionMode)) {
        f.stolenTime = {};
    }
    if (id == TESS_RECRUIT_SHEIK && (f.crazegrip.intentCopy || f.crazegrip.shotCopy || f.crazegrip.pendingCopy) &&
        (Tesseract_TrialRunning() || play->roomCtx.status || play->transitionTrigger || play->transitionMode)) {
        f.crazegrip = {};
    }
    if (actor->room != play->roomCtx.curRoom.num || !Tesseract_IsInParty(id)) {
        Actor_Kill(actor);
        return;
    }
    if (!FieldActive(play)) {
        f.thirdBeatStagger = 0;
        Cancel(f);
        f.opening = nullptr;
        f.temperedGuard = f.steadyCleave = 0;
        return;
    }
    if (Tesseract_TrialRunning()) f.temperedGuard = f.steadyCleave = 0;
    if (f.opening && (play->gameplayFrames - f.openingFrame > LeadOpeningWindow || Tesseract_TrialRunning())) {
        f.opening = nullptr;
    }
    UpdateSuppression(play, f);
    if (f.dispelled && play->gameplayFrames - f.dispelFrame > DispelFollowupTicks) f.dispelled = nullptr;
    if (id == TESS_RECRUIT_RUTO && play->gameplayFrames - f.tetherFrame > f.tetherWindow) f.tethered = {};
    f.moving = false;
    const bool wasDown = f.down != 0;
    TesseractFighterSheet sheet{};
    if (!Tesseract_UpdatePartyHealth(*actor, id, f.down, sheet)) {
        Incapacitate(f);
        return;
    }
    if (f.sharedWell.ticks && (!LiveSharedWell(play, f) || --f.sharedWell.ticks == 0)) {
        f.sharedWell = {};
    }
    if (auto& call = f.answeredCall; call.ticks && call.frame != play->gameplayFrames) {
        call.frame = play->gameplayFrames;
        if (--call.ticks == 0) call = {};
    }
    actor->draw = Draw;
    if (wasDown) {
        f.body.base.acFlags &= ~AC_HIT;
        f.recovery = 30;
    }
    if (id == TESS_RECRUIT_NAVI) {
        Actor* fairy = GET_PLAYER(play)->naviActor;
        if (!fairy || !fairy->update) {
            Cancel(f);
            return;
        }
        actor->world.pos = fairy->world.pos;
        if (f.naviWard.ticks) {
            for (auto& charge : f.naviWard.charges) {
                if (!WardChargeActive(f.naviWard, charge)) {
                    charge = {};
                    continue;
                }
                if (charge.pending) {
                    Spark(play, charge.hit, f.kit->color);
                    Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
                    if (IsNaviAllyWard(id, f.action)) ProtectedAlly(f);
                    if (charge.spell) RestoreReturningChime(id, charge.id);
                    const bool leadShieldWon = charge.id == TESS_RECRUIT_NONE && f.naviWard.shieldContact &&
                                               f.naviWard.shieldFrame == charge.contactFrame;
                    if (f.naviWard.aegis && !leadShieldWon && charge.contactFrame == play->gameplayFrames) {
                        Tesseract_DimmingWardStrike(play, charge.contact, charge.ally, nullptr);
                    }
                    charge.pending = false;
                }
                if (charge.contact && (!charge.threat || charge.contactFrame != play->gameplayFrames)) charge = {};
            }
            if (--f.naviWard.ticks == 0 || !CombatNearby(play, f) ||
                std::none_of(f.naviWard.charges.begin(), f.naviWard.charges.end(),
                    [](const AllyWard::Charge& charge) { return charge.ally != nullptr; })) {
                f.naviWard = {};
            }
        }
        std::erase_if(warnedWindups, [](Actor* enemy) { return !WindingUp(enemy); });
        marks.erase(std::remove_if(marks.begin(), marks.end(), [&](Mark& m) {
            if (!Tesseract_FieldCanTarget(play, m.enemy) || --m.ticks <= 0) return true;
            if (m.ticks % 5 == 0) Spark(play, m.enemy->focus.pos, f.kit->color);
            return false;
        }), marks.end());
    } else {
        Tesseract_UpdateCompanionTalk(play, actor, id);
    }
    ResolveShieldStance(play, f);
    u8 thirdBeatStagger = 0;
    if (f.body.base.acFlags & AC_HIT) {
        f.body.base.acFlags &= ~AC_HIT;
        s16 actionRecovery = 16;
        if (actor->colChkInfo.damage) {
            const int loss = TesseractGear::ResistGearDamage(
                play, id, *actor, f.body.info, sheet, std::max(1, actor->colChkInfo.damage * 3 - sheet.armor / 12));
            bool fairyConsumed;
            const int hp = Tesseract_ChangeFighterHealth(play, id, -loss, fairyConsumed);
            actor->colChkInfo.health = std::clamp(hp, 0, 255);
            if (hp >= 0 && hp < sheet.currentHp) {
                Tesseract_CreatureCastAcceptedHit(play, &f.body.base, &f.body.info, false);
            } else if (fairyConsumed) {
                Tesseract_CreatureFairySavedHit(play, &f.body.base, &f.body.info);
            }
            if (hp > 0 && hp < sheet.currentHp && loss < sheet.currentHp) {
                actionRecovery = Tesseract_PartyHitGearRecovery(play, id, f.body.base, f.body.info, sheet.currentHp - hp);
                if (const u8 extra = Tesseract_ThirdBeatStagger(play, &f.body.base, &f.body.info)) {
                    thirdBeatStagger = actionRecovery + extra;
                }
            }
        }
        if (!actor->colChkInfo.health) {
            f.down = true;
            Incapacitate(f);
            return;
        }
        if (IsShadowPass(f)) EndShadowPass(f);
        if (IsTwinIntercept(f) && (f.windup || f.interceptHit.body)) Cancel(f, true);
        if (IsThrustCounter(f)) Cancel(f, true);
        if (id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() &&
            (f.mirrorProjectile || f.shieldStance.ticks || f.heavyBlock ||
             (f.flight && f.action == TESS_ACTION_L100))) Cancel(f, true);
        if (BiggoronField(f) && (f.forge.target || f.setFeetContact || BiggoronReaction(f.action) ||
            IsGuardSweep(f) ||
            f.action == TESS_ACTION_L100 || f.action == TESS_ACTION_L10)) Cancel(f, true);
        f.recoverGuard = 0;
        f.recovery = actionRecovery;
        if (actionRecovery < 16) f.hitProtection = 16;
        f.cleanLanding = false;
    }
    if (!f.recovery && !f.hitProtection) {
        Collider_UpdateCylinder(actor, &f.body);
        CollisionCheck_SetAC(play, &play->colChkCtx, &f.body.base);
    }
    if (f.recovery) --f.recovery;
    if (f.hitProtection) --f.hitProtection;
    ResolveMirrorReturn(play, f);
    if (f.guarding && --f.guarding == 0) {
        f.mirrorProjectile = nullptr;
        f.shieldStance = {};
    } else if (f.shieldStance.ticks) {
        f.shieldStance.ticks = f.guarding;
    }
    if (f.ward) --f.ward;
    if (f.recentBlock) --f.recentBlock;
    if (f.recentFeint && --f.recentFeint == 0 && f.feintAlly) ClearWoundedFeint(f);
    if (f.temperedGuard) --f.temperedGuard;
    if (f.steadyCleave) --f.steadyCleave;
    if (f.evade) --f.evade;
    if (f.recoverGuard) --f.recoverGuard;
    if (f.cooldown && --f.cooldown == 0) {
        f.protectRecovery = false;
    }
    if (f.signatureCooldown && --f.signatureCooldown == 0) f.inspectionRecovery = false;
    if (id == TESS_RECRUIT_RUTO) {
        ResolveRutoWaterGuard(play, f);
    } else if (f.spellWard.ticks) {
        const auto& charge = f.spellWard.charges[0];
        if (f.spellWard.openPalmCopy && TesseractGear::WornOpenPalmCopy() != f.spellWard.openPalmCopy) {
            f.spellWard.openPalmCopy = 0;
        }
        if (charge.pending) {
            // Let the native shield resolve first, then extinguish the absorbed fireball.
            if (charge.threat && charge.threat->update && charge.threat->params == 0) {
                auto& fire = *reinterpret_cast<EnAnubiceFire*>(const_cast<Actor*>(charge.threat));
                fire.unk_15A = 0;
                fire.actor.velocity = {};
                if (f.spellWard.secondWatchCopy && charge.contact == &fire.cylinder.base &&
                    charge.contactFrame == play->gameplayFrames && charge.id != id &&
                    LivingWardAlly(play, charge.id) == charge.ally && !Tesseract_TrialRunning() &&
                    TesseractGear::WornSecondWatchCopy() == f.spellWard.secondWatchCopy) {
                    Tesseract_RestoreMana(charge.id, TesseractGear::SecondWatchManaRestore);
                }
                if (f.spellWard.wardingBell && charge.contactFrame == play->gameplayFrames &&
                    !Tesseract_TrialRunning() && charge.ally && LivingWardAlly(play, charge.id) == charge.ally) {
                    using namespace TesseractGear;
                    wardingBell[charge.id] = { charge.ally, play->gameplayFrames, play->roomCtx.curRoom.num, WardingBellTicks };
                    const auto message = "Warding Bell grants " + std::string(FighterName(charge.id)) + " +" +
                                         std::to_string(WardingBellResistance) + "% Light resistance for " +
                                         std::to_string(WardingBellTicks) + " field ticks.";
                    Notification::Emit({ .message = message });
                }
            }
            Spark(play, charge.hit, f.kit->color);
            Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            CreditThirdCup(id, f.spellWard.thirdCupCopy);
            if (IsRauruWard(id, f.action)) ProtectedAlly(f);
            RestoreReturningChime(id, charge.id);
            f.spellWard = {};
        } else if (LivingWardAlly(play, charge.id) != charge.ally) {
            f.spellWard = {};
        } else if (--f.spellWard.ticks == 0) {
            TesseractFighterSheet recipient{};
            if (f.spellWard.openPalmCopy && !charge.contact && !regrouping &&
                !Tesseract_TrialRunning() &&
                Tesseract_GetFighterSheet(charge.id, &recipient) &&
                recipient.currentMana < recipient.mana) {
                Tesseract_RestoreMana(charge.id, TesseractGear::OpenPalmManaRestore);
                Spark(play, charge.ally->focus.pos, f.kit->color);
            }
            f.spellWard = {};
        }
    }
    if (f.solarWard.ticks) {
        auto& charge = f.solarWard.charges[0];
        if (charge.pending) {
            Spark(play, charge.hit, f.kit->color);
            charge.pending = false;
        }
        if (--f.solarWard.ticks == 0 || LivingWardAlly(play, charge.id) != charge.ally ||
            (charge.contact && (!charge.threat || play->gameplayFrames - charge.contactFrame > 1))) f.solarWard = {};
    }
    if (Actor* guard = f.weakenedGuard) {
        const u32 age = play->gameplayFrames - f.guardFrame;
        if (age > 2 || Tesseract_TrialRunning() || !Tesseract_FieldCanTarget(play, guard)) {
            f.weakenedGuard = nullptr;
        } else if (age != 0 && MagicGuardDown(guard)) {
            auto& bubble = *reinterpret_cast<EnBb*>(guard);
            // The native flame countdown reaches zero when the Bubble consumes this break.
            if (bubble.actionVar2 == 0) bubble.timer += GuardWeakenerTicks;
            f.weakenedGuard = nullptr;
        }
    }
    if (f.flanked && (Tesseract_TrialRunning() || play->gameplayFrames - f.flankFrame > HoverPivotWindow ||
                      !Tesseract_FieldCanTarget(play, f.flanked))) f.flanked = nullptr;
    if (f.riposteSwing.action &&
        (play->gameplayFrames - f.blockFrame > 2 || (IsNabooruRiposte(f) && !f.heavyBlock))) {
        f.riposteSwing = {};
    }
    ResolveHit(play, f);
    // The last flight segment already has flight == 0 at submission. Resolve its collision first.
    if (f.crazegrip.shotCopy && !f.flight) {
        if (f.crazegrip.shotCopy == TesseractGear::WornCrazegripCopy()) {
            f.crazegrip.pendingCopy = f.crazegrip.shotCopy;
        }
        f.crazegrip.shotCopy = 0;
    }
    if (id == TESS_RECRUIT_SHEIK && !f.feintAlly) CheckSheikFeint(play, f);
    if (BiggoronField(f)) {
        if (!f.recentBlock || (f.action == TESS_ACTION_L55 && !f.windup)) f.setFeetContact = false;
        if (f.forge.target) {
            const u32 age = play->gameplayFrames - f.forge.frame;
            if (!Tesseract_FieldCanTarget(play, f.forge.target) ||
                age > (f.forge.phase == ForgePhase::Seam ? ArmorSeamWindow : ForgeFollowupWindow) ||
                f.forge.phase == ForgePhase::Swing ||
                (f.forge.phase == ForgePhase::Seam && f.action == TESS_ACTION_L70 && !f.windup)) {
                f.forge = {};
            } else if (f.forge.phase == ForgePhase::Contact && age >= 2) {
                // The enemy consumes the hit on its own update and exposes its own armor.
                if (ExposedIronKnuckle(f.forge.target)) {
                    f.forge.phase = ForgePhase::Seam;
                    Spark(play, f.forge.target->focus.pos, f.kit->color);
                } else {
                    f.forge = {};
                }
            }
        }
    }
    if (thirdBeatStagger) {
        // Preserve the native damage and prior-hit reactions before canceling uncommitted actions.
        f.thirdBeatStagger = thirdBeatStagger;
        if (f.windup && !f.flight && f.burst) f.burst = f.signature = false;
        f.windup = f.follow = 0;
    }
    if (f.thirdBeatStagger) {
        f.moving = false;
        if (f.flight) Fight(play, f); // A released shot still moves and resolves normally.
        --f.thirdBeatStagger;
    } else if (regrouping && !f.burst && !Tesseract_TrialRunning()) {
        Cancel(f);
        if (id != TESS_RECRUIT_NAVI) {
            Formation(play, f);
        }
    } else {
        Fight(play, f);
    }
    Animate(f, play);
    Actor_SetFocus(actor, 42);
}

void Init(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    f.kit = &kits[actor->params];
    active[f.kit->id] = &f;
    f.down = Tesseract_InitPartyHealth(*actor, f.kit->id);
    if (f.down) actor->draw = nullptr;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    Actor_SetScale(actor, 0.01f);
    if (f.kit->id != TESS_RECRUIT_NAVI) {
        ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 14.0f);
    }
    if (f.kit->skeleton) {
        SkelAnime_InitFlex(play, &f.skel, (FlexSkeletonHeader*)f.kit->skeleton, (AnimationHeader*)f.kit->idle,
                           nullptr, nullptr, 0);
    }
    Collider_InitCylinder(play, &f.attack);
    Collider_SetCylinder(play, &f.attack, actor, &attackInit);
    Collider_InitCylinder(play, &f.body);
    Collider_SetCylinder(play, &f.body, actor, &bodyInit);
    if (f.kit->id == TESS_RECRUIT_NAVI) {
        f.body.dim.radius = 8;
        f.body.dim.height = 16;
        f.body.dim.yShift = -8;
    }
    Animate(f, play);
}

void Destroy(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    if (active[f.kit->id] == &f) {
        active[f.kit->id] = nullptr;
    }
    if (f.kit->id == TESS_RECRUIT_NAVI) {
        marks.clear();
        warnedWindups.clear();
    }
    if (f.kit->skeleton) {
        SkelAnime_Free(&f.skel, play);
    }
    Collider_DestroyCylinder(play, &f.attack);
    Collider_DestroyCylinder(play, &f.body);
}

void Equipment(PlayState* play, s32 limb, Gfx**, Vec3s*, void* ref, Gfx** gfx) {
    auto& f = *static_cast<Fighter*>(ref);
    GraphicsContext* gfxCtx = play->state.gfxCtx;
    u32 frame = play->state.frames;
    const char* mesh;
    Gfx* scroll;
    float scale;
    if (f.kit->id == TESS_RECRUIT_BIGGORON && limb == 13) {
        mesh = gGiBiggoronSwordDL;
        scroll = Gfx_TwoTexScrollEx(gfxCtx, 0, frame, 0, 32, 32, 1, 0, 0, 32, 32, 1, 0, 0, 0);
        scale = 60.0f;
    } else if (f.kit->id == TESS_RECRUIT_NABOORU && limb == 11) {
        mesh = gGiMirrorShieldDL;
        scroll = Gfx_TwoTexScrollEx(gfxCtx, 0, 0, (frame * 2) % 256, 64, 64, 1, 0, frame % 128, 32, 32, 0, 2, 0, 1);
        scale = 32.0f;
    } else {
        return;
    }

    Matrix_Push();
    Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    gSPMatrix((*gfx)++, MATRIX_NEWMTX(gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
    // Get-item meshes call segment 8 as a display list. The skeleton uses it for eyes.
    gSPSegment((*gfx)++, 0x08, (uintptr_t)scroll);
    gSPDisplayList((*gfx)++, (Gfx*)mesh);
    gSPSegment((*gfx)++, 0x08, (uintptr_t)f.kit->eye);
    Matrix_Pop();
}

void Draw(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    if (!FieldActive(play) || f.down || !Tesseract_IsInParty(f.kit->id)) {
        return;
    }
    if (f.kit->id == TESS_RECRUIT_COUNTERPART) {
        Tesseract_DrawOppositeHero(play, f.heroJoints);
    } else if (f.kit->skeleton) {
        Gfx*& opa = play->state.gfxCtx->polyOpa.p;
        gSPSegment(opa++, 0x08, (uintptr_t)f.kit->eye);
        gSPSegment(opa++, 0x09, (uintptr_t)f.kit->face);
        func_80034BA0(play, &f.skel, nullptr, Equipment, actor, 255);
    }
}

void SpawnParty() {
    PlayState* play = gPlayState;
    if (!FieldActive(play)) {
        return;
    }
    for (size_t i = 0; i < ARRAY_COUNT(kits); ++i) {
        if (active[kits[i].id] || !Tesseract_IsInParty(kits[i].id)) {
            continue;
        }
        if (actorId < 0) {
            ActorDBInit entry = { "Tesseract_Companion", "Campaign companion", -1, ACTORCAT_NPC,
                                  ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(Fighter),
                                  Init, Destroy, Update, Draw, nullptr };
            actorId = ActorDB::Instance->AddEntry(entry).entry.id;
        }
        Player& player = *GET_PLAYER(play);
        Actor& link = player.actor;
        // Farore's Wind raises Link after the ground check. Wait for his feet to reach the floor.
        if (kits[i].id != TESS_RECRUIT_NAVI &&
            (std::fabs(link.world.pos.y - link.floorHeight) > 1.0f || !Tesseract_SafePartyAnchor(play, player) ||
             HazardousFloor(play, link.floorPoly, link.floorBgId))) {
            continue;
        }
        Actor_Spawn(&play->actorCtx, play, actorId, link.world.pos.x, link.world.pos.y, link.world.pos.z,
                    0, link.shape.rot.y, 0, static_cast<s16>(i));
    }
}

void FinishNabooruRiposte(Actor* target) {
    Fighter* nabooru = active[TESS_RECRUIT_NABOORU];
    if (!nabooru || nabooru->riposteStagger.target != target) return;
    const auto pending = nabooru->riposteStagger;
    nabooru->riposteStagger = {};
    PlayState* play = gPlayState;
    if (!FieldActive(play) || pending.frame != play->gameplayFrames || regrouping || nabooru->recovery ||
        !IsNabooruRiposte(*nabooru) || LivingWardAlly(play, TESS_RECRUIT_NABOORU) != &nabooru->actor ||
        nabooru->blockedThreat != target ||
        target->colChkInfo.health >= pending.health) return;
    FinishCircleGuard(play, target, true);
    Tesseract_RecordContribution(TESS_RECRUIT_NABOORU, TESS_OUTCOME_HIT);
    if (target->colChkInfo.health && Tesseract_FieldCanTarget(play, target)) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, 10);
    }
}

void FinishTwinIntercept(Actor* target) {
    Fighter* impa = active[TESS_RECRUIT_IMPA];
    if (!impa || impa->target != target || !impa->interceptHit.body) return;
    auto& hit = impa->interceptHit;
    PlayState* play = gPlayState;
    if (!FieldActive(play)) {
        hit = {};
        return;
    }
    if (!hit.landed) {
        if (play->gameplayFrames != hit.frame || target->colChkInfo.health >= hit.health) {
            hit = {};
            return;
        }
        hit.landed = true;
    }
    if (!CanContinueTwinIntercept(play, *impa)) {
        hit = {};
        return;
    }
    if (play->gameplayFrames - hit.frame < TwinInterceptDelay || target->freezeTimer ||
        (target->colorFilterTimer && (target->colorFilterParams & 0x4000))) return;

    // The enemy updates after Impa and registers the same soft body for the next collision pass.
    const auto& collision = play->colChkCtx;
    const auto end = collision.colAC + collision.colACCount;
    if (std::find(collision.colAC, end, hit.body) == end ||
        !(hit.body->acFlags & AC_ON) || (hit.body->acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
        !(hit.element->bumperFlags & BUMP_ON) || (hit.element->bumperFlags & BUMP_NO_DAMAGE) ||
        !(hit.element->bumper.dmgFlags & DMG_SLASH_MASTER)) return;

    Vec3f destination{ target->world.pos.x + impa->interceptEnd.x, target->world.pos.y,
                       target->world.pos.z + impa->interceptEnd.z };
    if (!CanReach(play, *impa, target, impa->kit->range) ||
        !ImpaGroundRoute(play, impa->actor.world.pos, destination) ||
        !ImpaInterceptPosition(play, *target, destination)) return;

    impa->interceptSecond = true;
    impa->credited = false;
    ImpaIntercept(play, *impa, destination);
}

void ConfirmForgedHorizon(Actor* target) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || biggoron->horizonHit.target != target || biggoron->horizonHit.confirmed) return;
    auto& hit = biggoron->horizonHit;
    if (!gPlayState || hit.frame != gPlayState->gameplayFrames || target->colChkInfo.health >= hit.health) {
        hit = {};
        return;
    }
    hit.confirmed = true;
}

void FinishForgedHorizon(PlayState* play) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || !biggoron->horizonHit.health) return;
    auto hit = biggoron->horizonHit;
    biggoron->horizonHit = {};

    if (!hit.confirmed || hit.frame != play->gameplayFrames || !FieldActive(play) || regrouping ||
        Tesseract_TrialRunning() || LivingWardAlly(play, TESS_RECRUIT_BIGGORON) != &biggoron->actor ||
        !EquippedArtifact(TESS_RECRUIT_BIGGORON, ArtifactEffect::ForgedHorizon)) return;

    // Finish after all native enemy updates so later peers still process this pass's damage.
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe == hit.target || foe == hit.sweepPeer || (foe->id != ACTOR_EN_TEST && foe->id != ACTOR_EN_WF) ||
            !Tesseract_FieldCanTarget(play, foe) || !VisibleInRoom(play, foe) ||
            std::fabs(foe->world.pos.y - hit.impactY) > 24.0f) continue;
        const s16 angle = static_cast<s16>(Math_Vec3f_Yaw(&hit.origin, &foe->world.pos) - hit.yaw);
        const float distance = Math_Vec3f_DistXZ(&hit.origin, &foe->world.pos);
        if (std::abs(static_cast<int>(angle)) > 0x1500 || distance < hit.reach || distance > hit.reach + 72.0f ||
            !Clear(play, hit.origin, foe->focus.pos) || !Clear(play, hit.contact, foe->focus.pos)) continue;
        const u16 previousFreeze = foe->freezeTimer;
        foe->freezeTimer = std::max<u16>(foe->freezeTimer, 13);
        Tesseract_CrossedWardCompanionStagger(play, foe, previousFreeze);
        Spark(play, foe->focus.pos, biggoron->kit->color);
    }
}

void FinishGuardSweep(Actor* target) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || !biggoron->guardSweep.ally) return;
    auto& sweep = biggoron->guardSweep;
    auto hit = std::find_if(sweep.hits.begin(), sweep.hits.end(),
                            [target](const GuardSweep::Hit& hit) { return hit.foe == target; });
    if (hit == sweep.hits.end() || !hit->health) return;
    const u8 health = hit->health;
    hit->health = 0;
    PlayState* play = gPlayState;
    if (FieldActive(play) && play->gameplayFrames - sweep.releaseFrame == 1 && !regrouping &&
        IsGuardSweep(*biggoron) && !biggoron->recovery &&
        LivingWardAlly(play, TESS_RECRUIT_BIGGORON) == &biggoron->actor && target->colChkInfo.health < health) {
        CreditHit(*biggoron);
    }
}

void Forget(void* ref) {
    if (ref == circleGuard.protection.recipient) circleGuard = {};
    if (ref == lightReturns.caster || ref == lightReturns.protection.recipient) lightReturns = {};
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && ref == rauru->lightReturnsBubble) {
        rauru->lightReturnsCastCopy = 0;
        rauru->lightReturnsBubble = nullptr;
    }
    std::erase_if(dawnRelayMarks, [ref](const DawnRelayMark& mark) {
        return mark.target == ref || mark.marker == ref;
    });
    std::erase_if(markedFocusReveals, [ref](const MarkedFocusReveal& mark) {
        return mark.target == ref || mark.provider == ref;
    });
    std::erase_if(markedFocusHits, [ref](const MarkedFocusHit& hit) {
        return hit.target == ref || hit.source == ref;
    });
    for (auto& cast : markedFocusCasts) if (cast.source == ref) cast = {};
    if (std::erase_if(faintlightReveals, [ref](const FaintlightReveal& reveal) {
            return reveal.target == ref || reveal.caster == ref;
        })) RefreshFaintlightTags();
    ConfirmForgedHorizon(static_cast<Actor*>(ref));
    FinishGuardSweep(static_cast<Actor*>(ref));
    FinishNabooruRiposte(static_cast<Actor*>(ref));
    for (auto& hit : elementalHits) {
        if (hit.foe == ref) hit = {};
    }
    if (steadyAlly.source == ref || steadyAlly.recipient == ref) steadyAlly = {};
    if (carefulReviveWard.grant.recipient == ref || carefulReviveWard.threat == ref) carefulReviveWard = {};
    std::erase_if(counterspellWards, [ref](const CounterspellWard& ward) {
        return ward.caster == ref || ward.fireball == ref || ward.wearer == ref;
    });
    for (auto* grants : { &borrowedCourage, &woundKnot }) {
        for (auto& grant : *grants) {
            if (grant.recipient == ref) grant = {};
        }
    }
    for (auto& grant : wardingBell) {
        if (grant.recipient == ref) grant = {};
    }
    for (auto& grant : safePassage) {
        if (grant.recipient == ref) grant = {};
    }
    for (Fighter* f : active) {
        if (!f) {
            continue;
        }
        auto& sweep = f->guardSweep;
        if (sweep.ally == ref) sweep = {};
        for (auto& hit : sweep.hits) {
            if (hit.foe == ref) hit = {};
        }
        if (f->horizonHit.target == ref) f->horizonHit.target = nullptr;
        if (f->horizonHit.sweepPeer == ref) f->horizonHit.sweepPeer = nullptr;
        if (f->counterpartStagger.target == ref) f->counterpartStagger = {};
        if (f->pivotHit.target == ref) f->pivotHit = {};
        if (f->feintAlly && (f->feintAlly == ref || f->baited == ref)) ClearWoundedFeint(*f);
        if (f->lastInspected == ref) f->lastInspected = nullptr;
        if (f->brightchannelTarget == ref) f->brightchannelTarget = nullptr;
        if (f->flanked == ref) f->flanked = nullptr;
        if (f->shadowPass.second == ref) f->shadowPass.second = nullptr;
        if (f->target == ref || f->lastTarget == ref) {
            if ((IsShadowPass(*f) && f->shadowPass.phase == ShadowPassPhase::FirstCut && f->credited) ||
                (IsGuardSweep(*f) && sweep.ally)) {
                f->target = f->lastTarget = nullptr;
            } else {
                Cancel(*f, true);
            }
        }
        if (f->body.base.ac == ref) {
            f->body.base.ac = nullptr;
        }
        if (f->blockedThreat == ref) {
            f->circleReply = {};
            f->riposteSwing = {};
            f->blockedThreat = nullptr;
            f->setFeetContact = false;
        }
        if (f->heavyBlock == ref) f->heavyBlock = nullptr;
        for (auto& charge : f->shieldStance.charges) {
            if (charge.ally == ref) charge = {};
            if (charge.threat == ref) charge.threat = nullptr;
        }
        if (f->forge.target == ref) f->forge = {};
        if (f->baited == ref) f->baited = nullptr;
        if (f->feintTarget == ref) f->feintTarget = nullptr;
        if (f->opening == ref) f->opening = nullptr;
        if (f->dispelled == ref) f->dispelled = nullptr;
        if (f->suppressedGuard == ref) f->suppressedGuard = nullptr;
        if (f->weakenedGuard == ref) f->weakenedGuard = nullptr;
        for (Actor*& enemy : f->tethered) {
            if (enemy == ref) enemy = nullptr;
        }
        if (f->attack.base.at == ref) {
            f->attack.base.at = nullptr;
        }
        if (f->mirrorProjectile == ref) {
            f->mirrorProjectile = nullptr;
            f->mirrorPending = false;
            f->guarding = 0;
        }
        for (auto& charge : f->naviWard.charges) {
            if (charge.ally == ref) charge = {};
            if (charge.threat == ref) charge.threat = nullptr;
        }
        auto& spellCharge = f->spellWard.charges[0];
        if (spellCharge.ally == ref) f->spellWard = {};
        else if (spellCharge.threat == ref) spellCharge.threat = nullptr;
        auto& solarCharge = f->solarWard.charges[0];
        if (solarCharge.ally == ref) f->solarWard = {};
        else if (solarCharge.threat == ref) solarCharge.threat = nullptr;
    }
    marks.erase(std::remove_if(marks.begin(), marks.end(), [ref](const Mark& m) { return m.enemy == ref; }), marks.end());
    std::erase(warnedWindups, static_cast<Actor*>(ref));
}

void FinishImpaFlank(Actor* target) {
    Fighter* impa = active[TESS_RECRUIT_IMPA];
    if (!impa || impa->pivotHit.target != target) return;
    const auto pending = impa->pivotHit;
    impa->pivotHit = {};
    PlayState* play = gPlayState;
    if (FieldActive(play) && pending.frame == play->gameplayFrames && !regrouping && !Tesseract_TrialRunning() &&
        LivingWardAlly(play, TESS_RECRUIT_IMPA) == &impa->actor && !impa->burst && !impa->recovery &&
        Tesseract_FieldCanTarget(play, target) && target->colChkInfo.health && target->colChkInfo.health < pending.health) {
        impa->flanked = target;
        impa->flankFrame = pending.frame;
    }
}

void FinishCounterpartStagger(Actor* target) {
    Fighter* counterpart = active[TESS_RECRUIT_COUNTERPART];
    if (!counterpart || counterpart->counterpartStagger.target != target) return;
    const auto pending = counterpart->counterpartStagger;
    counterpart->counterpartStagger = {};
    PlayState* play = gPlayState;
    if (FieldActive(play) && pending.frame == play->gameplayFrames && !regrouping && !Tesseract_TrialRunning() &&
        LivingWardAlly(play, TESS_RECRUIT_COUNTERPART) == &counterpart->actor && !counterpart->recovery && !counterpart->burst &&
        counterpart->blockedThreat == target && Tesseract_FieldCanTarget(play, target) &&
        target->colChkInfo.health && target->colChkInfo.health < pending.health) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, 5);
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(SpawnParty);
    gi->RegisterGameHook<GameInteractor::OnActorKill>(Forget);
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>(Forget);
    gi->RegisterGameHook<GameInteractor::OnActorUpdate>([](void* ref) {
        FinishLightReturnsBubble(gPlayState, static_cast<Actor*>(ref));
        FinishNabooruRiposte(static_cast<Actor*>(ref));
        auto* target = static_cast<Actor*>(ref);
        FinishCounterpartStagger(target);
        FinishGuardSweep(target);
        ConfirmForgedHorizon(target);
        FinishImpaFlank(target);
        FinishTwinIntercept(target);
        if (target->id == ACTOR_EN_TEST) {
            for (u8 id : { TESS_RECRUIT_IMPA, TESS_RECRUIT_SHEIK }) {
                if (active[id]) CheckWoundedFeint(gPlayState, *active[id], target);
            }
        }
        if (target->id != ACTOR_EN_TEST && target->id != ACTOR_EN_ANUBICE) return;
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            auto& hit = elementalHits[id];
            if (hit.foe != target) continue;
            const u32 age = gPlayState->gameplayFrames - hit.frame;
            hit = {};
            if (age > 2 || !FieldActive(gPlayState) || Tesseract_TrialRunning()) continue;
            const bool attackContinued = target->id == ACTOR_EN_TEST ?
                reinterpret_cast<EnTest*>(target)->actionFunc == EnTest_SlashDown :
                reinterpret_cast<EnAnubice*>(target)->actionFunc == EnAnubice_ShootFireball;
            if (!attackContinued) {
                Tesseract_OpenQuickCast(gPlayState, id);
                Spark(gPlayState, target->focus.pos, { 224, 209, 255, 255 });
            }
        }
    });
    gi->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if (!gPlayState) return;
        FinishForgedHorizon(gPlayState);
        std::erase_if(dawnRelayMarks, [](const DawnRelayMark& mark) {
            return !LiveDawnRelay(gPlayState, mark, TesseractGear::WornDawnRelayCopy());
        });
        std::erase_if(markedFocusReveals, [](const MarkedFocusReveal& mark) {
            return !LiveMarkedFocusReveal(gPlayState, mark);
        });
        std::erase_if(markedFocusHits, [](const MarkedFocusHit& hit) {
            return gPlayState->gameplayFrames - hit.frame > 1;
        });
        for (u8 id : { TESS_RECRUIT_NONE, TESS_RECRUIT_RAURU }) {
            auto& cast = markedFocusCasts[id];
            if (cast.source && !LiveMarkedFocusCast(gPlayState, id, cast)) cast = {};
        }
        const bool fieldActive = FieldActive(gPlayState);
        if (auto* ruto = active[TESS_RECRUIT_RUTO]; ruto && ruto->answeredCall.ticks && !LiveAnsweredCall(gPlayState, *ruto)) {
            ruto->answeredCall = {};
        }
        if (!faintlightReveals.empty()) {
            const auto* rauru = LivingWardAlly(gPlayState, TESS_RECRUIT_RAURU);
            const u32 copy = TesseractGear::WornFaintlightCopy();
            if (std::erase_if(faintlightReveals, [rauru, copy](const FaintlightReveal& reveal) {
                    return Tesseract_TrialRunning() || !copy || reveal.copy != copy || reveal.caster != rauru ||
                           gPlayState->roomCtx.curRoom.num != reveal.room ||
                           gPlayState->gameplayFrames - reveal.frame >= TesseractGear::FaintlightFrames ||
                           !Tesseract_FieldCanTarget(gPlayState, reveal.target);
                })) RefreshFaintlightTags();
        }
        if (steadyAlly.source && (!fieldActive || !LiveSteadyAlly(gPlayState))) steadyAlly = {};
        const bool defenseEnabled = gSaveContext.ship.tesseractEnabled && !Tesseract_TrialRunning();
        if (!LiveCarefulReviveWard(gPlayState)) carefulReviveWard = {};
        if (!counterspellWards.empty()) {
            const u32 copy = TesseractGear::WornCounterspellBellCopy();
            std::erase_if(counterspellWards, [copy](const CounterspellWard& ward) {
                return !LiveCounterspellWard(gPlayState, ward, copy);
            });
        }
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            auto& courage = borrowedCourage[id];
            auto& armor = woundKnot[id];
            if (courage.recipient &&
                (!defenseEnabled || !LiveGearDefense(gPlayState, id, courage, TesseractGear::BorrowedCourageTicks) ||
                 TesseractGear::WornBorrowedCourageCopy(courage.wearer) != courage.copy)) courage = {};
            if (armor.recipient &&
                (!defenseEnabled || !LiveGearDefense(gPlayState, id, armor, TesseractGear::WoundKnotTicks) ||
                 TesseractGear::WornWoundKnotCopy(id) != armor.copy)) armor = {};
        }
        const u32 frame = gPlayState->gameplayFrames;
        const bool resistanceTick = fieldActive && frame != fieldResistanceTick;
        fieldResistanceTick = frame;
        if (auto* f = active[TESS_RECRUIT_NABOORU]; f && f->circleReply.copy &&
            (f->blockedThreat != f->circleReply.attacker || !f->recentBlock ||
             (f->circleReply.released && frame + 1 != f->circleReply.impactFrame))) f->circleReply = {};
        if (circleGuard.protection.recipient &&
            (!LiveCircleGuard(gPlayState) || (resistanceTick && frame != circleGuard.protection.frame &&
                                             --circleGuard.protection.ticks == 0))) circleGuard = {};
        if (lightReturns.protection.recipient &&
            (!LiveLightReturns(gPlayState) || (resistanceTick && frame != lightReturns.protection.frame &&
                                             --lightReturns.protection.ticks == 0))) lightReturns = {};
        if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->lightReturnsBubble &&
            (frame - rauru->lightReturnsBubbleFrame > 1 || gPlayState->roomCtx.status ||
             gPlayState->transitionTrigger || gPlayState->transitionMode)) {
            rauru->lightReturnsCastCopy = 0;
            rauru->lightReturnsBubble = nullptr;
        }
        const bool resistanceField = gSaveContext.ship.tesseractEnabled && !Tesseract_TrialRunning();
        for (auto* grants : { &wardingBell, &safePassage }) {
            for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
                auto& grant = (*grants)[id];
                if (grant.recipient && (!resistanceField || !LiveFieldResistance(gPlayState, id, grant) ||
                    (resistanceTick && frame != grant.frame && --grant.ticks == 0))) grant = {};
            }
        }
        if (gSaveContext.ship.tesseractEnabled && !fieldActive) {
            for (Fighter* f : active) {
                if (f) {
                    Cancel(*f);
                    f->opening = nullptr;
                    f->temperedGuard = f->steadyCleave = 0;
                }
            }
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        lightReturns = {};
        circleGuard = {};
        markedFocusReveals.clear();
        dawnRelayMarks.clear();
        markedFocusHits.clear();
        markedFocusCasts.fill({});
        if (!faintlightReveals.empty()) {
            faintlightReveals.clear();
            NameTag_RemoveAllByTag(FaintlightTag);
        }
        steadyAlly = {};
        borrowedCourage.fill({});
        carefulReviveWard = {};
        counterspellWards.clear();
        woundKnot.fill({});
        wardingBell.fill({});
        safePassage.fill({});
        fieldResistanceTick = 0;
        elementalHits.fill({});
        std::fill_n(active, TESS_RECRUIT_COUNT, nullptr);
        marks.clear();
        warnedWindups.clear();
        focusing = regrouping = false;
    });
}
static RegisterShipInitFunc registerFieldCompanions(Register);
} // namespace

void TesseractGear::ClearStolenTime() {
    if (auto* ruto = active[TESS_RECRUIT_RUTO]) ruto->stolenTime = {};
}

void TesseractGear::ClearCrazegrip() {
    if (auto* wearer = active[TESS_RECRUIT_SHEIK]) wearer->crazegrip = {};
}

void TesseractGear::InvalidateAnsweredCallCopy(u32 copy) {
    if (auto* ruto = active[TESS_RECRUIT_RUTO]; ruto && ruto->answeredCall.copy == copy) {
        ruto->answeredCall = {};
    }
}

void TesseractGear::ClearCircleGuard() {
    if (auto* f = active[TESS_RECRUIT_NABOORU]) f->circleReply = {};
    circleGuard = {};
}

int Tesseract_CircleGuardResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    return fighter == TESS_RECRUIT_NABOORU && play &&
           FieldResistanceActive(play, fighter, recipient, circleGuard.protection) && LiveCircleGuard(play)
               ? TesseractGear::CircleGuardResistancePercent : 0;
}

int Tesseract_LightReturnsResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    return recipient && fighter == lightReturns.recipient && lightReturns.protection.recipient == recipient &&
           play && FieldActive(play) && play->gameplayFrames != lightReturns.protection.frame && LiveLightReturns(play)
               ? TesseractGear::LightReturnsResistancePercent : 0;
}

int Tesseract_GuardedThoughtResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    if (fighter != TESS_RECRUIT_NABOORU || !recipient) return 0;
    const auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || &f->actor != recipient || f->windup <= 0 || !f->signature || !f->target ||
        !FieldActive(play) || Tesseract_TrialRunning() || LivingWardAlly(play, fighter) != recipient) return 0;
    // Fire installs Sun Mirror after its own windup, even if an older guard is still up.
    if (f->burst) {
        if (f->action != TESS_ACTION_SIGNATURE) return 0;
    } else if (f->action != TESS_ACTION_SIGNATURE && f->action != TESS_ACTION_L10 &&
               f->action != TESS_ACTION_L25 && f->action != TESS_ACTION_PERSONAL &&
               f->action != TESS_ACTION_MASTERY) {
        return 0;
    }
    return IsGuardTechnique(*f) ? TesseractGear::GuardedThoughtBonus() : 0;
}

void Tesseract_InvalidateLightReturns(u32 copy) {
    if (lightReturns.copy == copy) lightReturns = {};
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->lightReturnsCastCopy == copy) {
        rauru->lightReturnsCastCopy = 0;
        rauru->lightReturnsBubble = nullptr;
    }
}

void Tesseract_InvalidateMarkedFocusCopy(u32 copy) {
    std::erase_if(dawnRelayMarks, [copy](const DawnRelayMark& mark) { return mark.copy == copy; });
    if (!copy) return;
    for (auto& cast : markedFocusCasts) if (cast.copy == copy) cast = {};
    std::erase_if(markedFocusReveals, [copy](const MarkedFocusReveal& mark) { return mark.copy == copy; });
}

int Tesseract_WardingBellResistance(PlayState* play, u8 fighter, const Actor* target) {
    return fighter < TESS_RECRUIT_COUNT && FieldResistanceActive(play, fighter, target, wardingBell[fighter])
               ? TesseractGear::WardingBellResistance : 0;
}

int Tesseract_SafePassageResistance(PlayState* play, u8 fighter, const Actor* target) {
    return fighter < TESS_RECRUIT_COUNT && FieldResistanceActive(play, fighter, target, safePassage[fighter])
               ? TesseractGear::SafePassageResistance : 0;
}

extern "C" void Tesseract_RecordWoundKnot(PlayState* play, u8 fighter, const Collider* body,
                                         const ColliderInfo* hit, s32 loss) {
    if (loss <= 0 || fighter >= TESS_RECRUIT_COUNT || !FieldActive(play) || Tesseract_TrialRunning() ||
        !body || !hit || !AcceptedGearBodyHit(*body, *hit)) return;
    const bool sundering = Tesseract_IsSunderingDive(play, hit->acHit, hit->acHitInfo);
    if (loss < TesseractGear::WoundKnotThreshold && !sundering) return;
    if (const u32 copy = TesseractGear::WornWoundKnotCopy(fighter)) {
        auto& grant = woundKnot[fighter];
        if (sundering && grant.copy == copy &&
            GearDefenseActive(play, fighter, body->actor, grant, TesseractGear::WoundKnotTicks)) {
            if (!grant.sundered) {
                grant.sundered = true;
                Tesseract_CreatureTell(play, hit->acHit->actor);
                Spark(play, body->actor->focus.pos, { 215, 144, 93, 255 });
            }
            // Keep the original deadline even when this hit meets the normal renewal threshold.
            return;
        }
        if (loss < TesseractGear::WoundKnotThreshold) return;
        grant = { body->actor, play->gameplayFrames, copy, play->roomCtx.curRoom.num, fighter };
        if (!LiveGearDefense(play, fighter, grant, TesseractGear::WoundKnotTicks)) grant = {};
    }
}

s32 Tesseract_WoundKnotArmor(PlayState* play, u8 fighter, const Actor* target) {
    if (fighter >= TESS_RECRUIT_COUNT) return 0;
    const auto& grant = woundKnot[fighter];
    if (!GearDefenseActive(play, fighter, target, grant, TesseractGear::WoundKnotTicks) ||
        TesseractGear::WornWoundKnotCopy(fighter) != grant.copy) return 0;
    return grant.sundered ? 10 : TesseractGear::WoundKnotResistance;
}

s16 Tesseract_PartyHitGearRecovery(PlayState* play, u8 fighter, const Collider& body, const ColliderInfo& hit, s32 loss) {
    Tesseract_RecordWoundKnot(play, fighter, &body, &hit, loss);
    if (!CanReceiveBorrowedCourage(fighter)) return 16;
    const auto& courage = borrowedCourage[fighter];
    return GearDefenseActive(play, fighter, body.actor, courage, TesseractGear::BorrowedCourageTicks) &&
                   TesseractGear::WornBorrowedCourageCopy(courage.wearer) == courage.copy &&
                   AcceptedGearBodyHit(body, hit) ? 8 : 16;
}

void TesseractGear::InvalidateSharedWellCopy(u32 copy) {
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->sharedWell.copy == copy) {
        rauru->sharedWell = {};
    }
}

void Tesseract_ClearSharedWell(u8 fighter) {
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->sharedWell.ticks &&
        (fighter == TESS_RECRUIT_RAURU || rauru->sharedWell.recipientId == fighter)) {
        rauru->sharedWell = {};
    }
}

void Tesseract_ClearGearDefense(u8 fighter) {
    if (fighter == TESS_RECRUIT_NABOORU) TesseractGear::ClearCircleGuard();
    if (fighter == TESS_RECRUIT_SHEIK) TesseractGear::ClearCrazegrip();
    Tesseract_ClearSharedWell(fighter);
    if (fighter == TESS_RECRUIT_RAURU || fighter == lightReturns.recipient) lightReturns = {};
    if (fighter == TESS_RECRUIT_RAURU && active[fighter]) {
        active[fighter]->lightReturnsCastCopy = 0;
        active[fighter]->lightReturnsBubble = nullptr;
    }
    if (fighter == TESS_RECRUIT_NAVI) dawnRelayMarks.clear();
    if (fighter == TESS_RECRUIT_RUTO && active[fighter]) {
        active[fighter]->answeredCall = {};
        TesseractGear::ClearStolenTime();
    }
    Tesseract_ClearRescueLineGrip(fighter);
    if (carefulReviveWard.recipient == fighter) carefulReviveWard = {};
    if (fighter == TESS_RECRUIT_SHEIK) counterspellWards.clear();
    borrowedCourage[fighter] = {};
    woundKnot[fighter] = {};
}

bool Tesseract_FieldLightHit(const Collider* attack, const ColliderInfo* element) {
    // Area Light also registers through SubmitHit. Use the actual AC contact even after a freeze flash.
    if (!element || (element->toucher.dmgFlags != DMG_MAGIC_LIGHT && element->toucher.dmgFlags != DMG_ARROW_LIGHT)) {
        return false;
    }
    for (const u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_NAVI }) {
        const Fighter* caster = active[id];
        if (caster && attack == &caster->attack.base && element == &caster->attack.info &&
            attack->actor == &caster->actor) return true;
    }
    return false;
}

bool Tesseract_FieldLightShotYaw(PlayState* play, const Collider* attack, const ColliderInfo* element, s16* yaw) {
    // This is read during native AC damage, before ResolveHit or another cast updates the shot.
    for (const u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_NAVI }) {
        const Fighter* caster = active[id];
        if (!caster || attack != &caster->attack.base || element != &caster->attack.info) continue;

        const Vec3f& velocity = caster->velocity;
        if (!caster->lightShotContactFrame || caster->lightShotContactFrame != play->gameplayFrames ||
            std::hypot(velocity.x, velocity.z) <= 0.01f) return false;
        *yaw = Math_Atan2S(velocity.z, velocity.x);
        return true;
    }
    return false;
}

static bool LiveSheikNeedle(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    const auto* sheik = active[TESS_RECRUIT_SHEIK];
    return sheik && LivingWardAlly(play, TESS_RECRUIT_SHEIK) == &sheik->actor &&
           attack == &sheik->attack.base && element == &sheik->attack.info && attack->actor == &sheik->actor &&
           element->toucher.dmgFlags == DMG_SLINGSHOT && sheik->strikeBearing == StrikeBearing::Projectile;
}

bool Tesseract_FieldStingturnNeedle(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    return !regrouping && LiveSheikNeedle(play, attack, element);
}

void Tesseract_CrazegripNeedleContact(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    auto* sheik = active[TESS_RECRUIT_SHEIK];
    if (sheik && sheik->crazegrip.shotCopy && LiveSheikNeedle(play, attack, element)) {
        sheik->crazegrip.shotCopy = 0;
    }
}

bool Tesseract_FieldAttackBearing(PlayState* play, const Collider* attack, const ColliderInfo* element,
                                  const Actor* receiver, s16* bearing) {
    for (const Fighter* fighter : active) {
        if (!fighter || attack != &fighter->attack.base || element != &fighter->attack.info ||
            fighter->strikeBearingFrame != play->gameplayFrames) continue;
        Vec3f vector = fighter->strikeBearingVector;
        switch (fighter->strikeBearing) {
            case StrikeBearing::Melee: {
                Vec3f target = receiver->world.pos;
                if (Math_Vec3f_DistXZ(&target, &vector) <= 1.0f) return false;
                *bearing = Math_Vec3f_Yaw(&target, &vector);
                return true;
            }
            case StrikeBearing::Projectile:
                if (std::hypot(vector.x, vector.z) <= 0.01f) return false;
                *bearing = static_cast<s16>(Math_Atan2S(vector.z, vector.x) + 0x8000);
                return true;
            default:
                return false;
        }
    }
    return false;
}

Actor* Tesseract_ActiveCompanion(u8 fighter, bool includeDowned) {
    if (fighter >= ARRAY_COUNT(active)) return nullptr;
    if (active[fighter] && (includeDowned || !active[fighter]->down)) return &active[fighter]->actor;
    return Tesseract_PilotAlly(fighter, includeDowned);
}

void Tesseract_EndTrialTechniques(u8 fighter) {
    steadyAlly = {};
    carefulReviveWard = {};
    counterspellWards.clear();
    borrowedCourage.fill({});
    woundKnot.fill({});
    wardingBell.fill({});
    safePassage.fill({});
    if (fighter < ARRAY_COUNT(active) && active[fighter]) {
        auto& f = *active[fighter];
        Cancel(f);
        f.opening = nullptr;
        f.temperedGuard = f.steadyCleave = 0;
        f.recentBlock = f.recoverGuard = 0;
    }
}

void Tesseract_SteadyDaruniaAlly(PlayState* play, Actor& darunia) {
    if (!FieldActive(play) || regrouping || Tesseract_TrialRunning() ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_DARUNIA, TESS_ACTION_MASTERY) ||
        LivingWardAlly(play, TESS_RECRUIT_DARUNIA) != &darunia) return;

    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 ids[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    Vec3f from = darunia.world.pos;
    from.y += 36.0f;
    float closest = 70.0f;
    Actor* recipient = nullptr;
    u8 recipientId = TESS_RECRUIT_NONE;
    for (u8 id : ids) {
        if (id == TESS_RECRUIT_DARUNIA || id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = LivingWardAlly(play, id);
        if (!ally) continue;
        Vec3f to = ally->world.pos;
        to.y += 28.0f;
        const float distance = Math_Vec3f_DistXYZ(&from, &to);
        if (distance < closest && Clear(play, from, to)) {
            closest = distance;
            recipient = ally;
            recipientId = id;
        }
    }
    if (recipient) {
        steadyAlly = { &darunia, recipient, play->gameplayFrames, recipientId };
        Spark(play, recipient->focus.pos, { 255, 165, 70, 255 });
    }
}

extern "C" const Actor* Tesseract_PeekLeadSteady(PlayState* play, u32* grantFrame) {
    if (!steadyAlly.source || !FieldActive(play) || !HasSteadyAlly(play, &GET_PLAYER(play)->actor)) return nullptr;
    if (grantFrame) *grantFrame = steadyAlly.frame;
    return steadyAlly.source;
}

extern "C" void Tesseract_ConsumeLeadSteady(PlayState* play, const Actor* source, u32 grantFrame) {
    if (play && play == gPlayState && source && steadyAlly.source == source && steadyAlly.frame == grantFrame &&
        steadyAlly.recipient == &GET_PLAYER(play)->actor) {
        steadyAlly = {};
    }
}

bool Tesseract_FieldCleaveBodyTakesDamage(const Collider* receiver) {
    const Actor* target = receiver->actor;
    return (receiver->acFlags & AC_HIT) && !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
           target->freezeTimer <= 1 && !FieldBodyBlocked(target) &&
           (target->id != ACTOR_EN_TITE || Tesseract_TektiteBodyTakesDamage(receiver));
}

f32 Tesseract_FieldOpeningBonus(PlayState* play, const Actor* target) {
    if (!FieldActive(play) || regrouping || Tesseract_TrialRunning() || !Tesseract_FieldCanTarget(play, target) ||
        FieldBodyBlocked(target)) {
        return 0.0f;
    }
    bool opened = false;
    for (u8 id : { TESS_RECRUIT_RUTO, TESS_RECRUIT_SHEIK }) {
        Fighter* f = active[id];
        if (f && f->opening == target && play->gameplayFrames - f->openingFrame <= LeadOpeningWindow &&
            !f->down && f->actor.colChkInfo.health && !f->actor.init && f->actor.update &&
            f->actor.room == play->roomCtx.curRoom.num && Tesseract_IsInParty(id) &&
            Tesseract_CanUseTechnique(id, TESS_ACTION_MASTERY)) {
            f->opening = nullptr;
            opened = true;
        }
    }
    return opened ? 2.0f : 0.0f;
}

bool Tesseract_FieldDimWard(PlayState* play, u8 id, const Actor* target, const Collider* attack, bool absorbed) {
    if (!FieldActive(play) || regrouping || Tesseract_TrialRunning() || LivingWardAlly(play, id) != target) return false;
    constexpr int DimmingWardTicks = 16;
    // Keep protection for the rest of the very slash this charge already absorbed.
    constexpr int CommittedSlashGraceTicks = 12;
    const auto dim = [&](AllyWard& ward) {
        for (auto& charge : ward.charges) {
            if (!WardChargeActive(ward, charge) || charge.ally != target || charge.id != id) continue;
            if (absorbed ? charge.contact != attack || charge.contactFrame != play->gameplayFrames :
                           charge.pending || charge.contact) continue;
            const int floor = absorbed ? CommittedSlashGraceTicks : 1;
            const int remaining = ward.ticks - charge.dimmedTicks;
            const int loss = std::clamp(remaining - floor, 0, DimmingWardTicks);
            if (!loss) return false;
            charge.dimmedTicks += loss;
            return true;
        }
        return false;
    };

    TesseractFighterSheet sheet{};
    const auto nearby = [&](u8 caster, Fighter* owner) {
        return owner && LivingWardAlly(play, caster) == &owner->actor && NearbyWardAlly(play, *owner, id, sheet) == target;
    };
    auto* nabooru = active[TESS_RECRUIT_NABOORU];
    if (nearby(TESS_RECRUIT_NABOORU, nabooru) && nabooru->action == TESS_ACTION_L70 && nabooru->guarding &&
        !nabooru->burst && Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70) &&
        dim(nabooru->shieldStance)) return true;

    auto* navi = active[TESS_RECRUIT_NAVI];
    return nearby(TESS_RECRUIT_NAVI, navi) && navi->naviWard.aegis &&
           VisibleInRoom(play, GET_PLAYER(play)->naviActor) && dim(navi->naviWard);
}

extern "C" bool Tesseract_FieldHasWard(PlayState* play, u8 id) {
    if (!FieldActive(play) || regrouping || Tesseract_TrialRunning()) return false;
    auto* target = LivingWardAlly(play, id);
    if (!target) return false;
    if (id == TESS_RECRUIT_NONE && gSaveContext.nayrusLoveTimer > 0 && gSaveContext.nayrusLoveTimer < 1200) {
        for (const Actor* spell = play->actorCtx.actorLists[ACTORCAT_ITEMACTION].head; spell; spell = spell->next) {
            if (spell->id == ACTOR_MAGIC_DARK && !spell->init && spell->update) return true;
        }
    }

    auto hasCharge = [target, id](const AllyWard& ward) {
        return ward.ticks && std::any_of(ward.charges.begin(), ward.charges.end(), [&](const auto& charge) {
            return WardChargeActive(ward, charge) && charge.ally == target && charge.id == id && !charge.pending &&
                   !charge.contact;
        });
    };
    for (u8 caster : { TESS_RECRUIT_NAVI, TESS_RECRUIT_RAURU, TESS_RECRUIT_RUTO, TESS_RECRUIT_NABOORU }) {
        auto* owner = active[caster];
        if (!owner || LivingWardAlly(play, caster) != &owner->actor) continue;
        if (caster == TESS_RECRUIT_NABOORU) {
            if (EquippedArtifact(caster, ArtifactEffect::SolarAegis) && hasCharge(owner->solarWard)) return true;
            TesseractFighterSheet sheet{};
            if (owner->action == TESS_ACTION_L70 && owner->guarding && !owner->burst &&
                Tesseract_CanUseTechnique(caster, TESS_ACTION_L70) && hasCharge(owner->shieldStance) &&
                NearbyWardAlly(play, *owner, id, sheet) == target) return true;
            continue;
        }
        if (owner->ward && Actor_WorldDistXZToActor(&owner->actor, target) <= 83.0f &&
            std::fabs(owner->actor.world.pos.y - target->world.pos.y) <= 60.0f) return true;

        const bool navi = caster == TESS_RECRUIT_NAVI;
        const bool water = caster == TESS_RECRUIT_RUTO;
        if (navi && !VisibleInRoom(play, GET_PLAYER(play)->naviActor)) continue;
        if (water && (id == caster || id == TESS_RECRUIT_NAVI || owner->burst ||
                      !Tesseract_CanUseTechnique(caster, TESS_ACTION_L55))) continue;
        const auto& ward = navi ? owner->naviWard : owner->spellWard;
        if (!ward.ticks || (water ? ward.charges[0].pending : !hasCharge(ward))) continue;
        TesseractFighterSheet sheet{};
        if (NearbyWardAlly(play, *owner, id, sheet) == target) return true;
    }
    return false;
}

extern "C" bool Tesseract_FieldIsGuarding(PlayState* play, u8 fighter) {
    if (fighter >= TESS_RECRUIT_COUNT || !FieldActive(play) || regrouping) return false;
    const auto* ally = active[fighter];
    return ally && !ally->down && !ally->recovery && ally->guarding;
}

extern "C" bool Tesseract_FieldCanTarget(PlayState* play, const Actor* target) {
    if (!play || !gSaveContext.ship.tesseractEnabled || !target || target->init || !target->update ||
        (target->room >= 0 && target->room != play->roomCtx.curRoom.num)) {
        return false;
    }
    if (Tesseract_IsEventTarget(target)) return true;
    if (target->category != ACTORCAT_ENEMY ||
        !(target->flags & ACTOR_FLAG_HOSTILE) || !(target->flags & ACTOR_FLAG_ATTENTION_ENABLED)) {
        return false;
    }
    if (target->id == ACTOR_EN_ANUBICE) {
        return !reinterpret_cast<const EnAnubice*>(target)->isFallingOver;
    }
    // The iron knuckle in Nabooru's story has its own cutscene-controlled defeat.
    return target->colChkInfo.health && !(target->id == ACTOR_EN_IK && (target->params & 0xFF) == 0);
}

extern "C" bool Tesseract_FieldActive(PlayState* play) {
    return FieldActive(play);
}

extern "C" bool Tesseract_FieldWindingUp(Actor* target) {
    return target && WindingUp(target);
}

void Tesseract_ObserveElementalHit(PlayState* play, u8 fighter, const Collider* receiver, u32 damageFlags) {
    constexpr u32 elemental = DMG_ARROW_FIRE | DMG_ARROW_ICE | DMG_ARROW_LIGHT |
                              DMG_MAGIC_FIRE | DMG_MAGIC_ICE | DMG_MAGIC_LIGHT;
    if (!(damageFlags & elemental) || !TesseractGear::EquippedArtifact(fighter, TesseractGear::ArtifactEffect::FifthNote) ||
        !receiver || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || !FieldActive(play) ||
        Tesseract_TrialRunning()) return;
    Actor* foe = receiver->actor;
    if (!Tesseract_FieldCanTarget(play, foe) || foe->freezeTimer || !WindingUp(foe)) return;
    if (foe->id == ACTOR_EN_ANUBICE) {
        if (receiver != &reinterpret_cast<EnAnubice*>(foe)->collider.base) return;
    } else if (foe->id == ACTOR_EN_TEST) {
        if (receiver != &reinterpret_cast<EnTest*>(foe)->bodyCollider.base) return;
    } else {
        return;
    }
    // Observe the native hit response before granting the shorter cast.
    elementalHits[fighter] = { foe, play->gameplayFrames };
}

extern "C" void Tesseract_MarkedFocusDamageLanded(Actor* target, u8 healthBefore) {
    FinishCircleGuard(gPlayState, target, false);
    if (!dawnRelayMarks.empty()) FinishDawnRelayDamage(gPlayState, target, healthBefore);
    if (markedFocusHits.empty()) return;
    const auto hit = std::find_if(markedFocusHits.begin(), markedFocusHits.end(),
                                  [target](const MarkedFocusHit& entry) { return entry.target == target; });
    if (hit == markedFocusHits.end()) return;
    const auto receipt = *hit;
    markedFocusHits.erase(hit);
    auto* play = gPlayState;
    auto& cast = markedFocusCasts[receipt.fighter];
    if (!MarkedFocusField(play) || play->gameplayFrames != receipt.frame || healthBefore != receipt.health ||
        target->colChkInfo.health >= healthBefore || cast.source != receipt.source || cast.frame != receipt.castFrame ||
        !LiveMarkedFocusCast(play, receipt.fighter, cast) ||
        (receipt.fighter == TESS_RECRUIT_NONE && !MarkedFocusMagicPaid(cast))) return;
    cast = {}; // One refund even if the same native spell damages several enemies.
    Tesseract_RestoreMana(receipt.fighter, TesseractGear::MarkedFocusRefund);
}

extern "C" void Tesseract_RecordPaidDinsFire(PlayState* play, const Actor* spell, u16 cost) {
    const u32 copy = TesseractGear::WornMarkedFocusCopy(TESS_RECRUIT_NONE);
    if (!copy || !MarkedFocusField(play) || cost < TesseractGear::MarkedFocusRefund ||
        gSaveContext.magic - gSaveContext.magicTarget != cost) return;
    markedFocusCasts[TESS_RECRUIT_NONE] = { spell, play->gameplayFrames, copy, play->roomCtx.curRoom.num,
                                          gSaveContext.magicTarget };
}

extern "C" void Tesseract_ObserveMarkedFocusDamage(PlayState* play, const Collider* receiver,
                                                  const ColliderInfo* hit, u8 accumulated) {
    ObserveCircleGuardDamage(play, receiver, hit, accumulated);
    if (!dawnRelayMarks.empty()) ObserveDawnRelayDamage(play, receiver, hit, accumulated);
    if (!MarkedFocusField(play)) return;
    Actor* target = receiver->actor;
    const auto* attack = hit->acHit;
    const auto* source = attack ? attack->actor : nullptr;
    const auto prior = std::find_if(markedFocusHits.begin(), markedFocusHits.end(),
                                    [target](const MarkedFocusHit& entry) { return entry.target == target; });
    if (prior != markedFocusHits.end()) {
        if (prior->frame == play->gameplayFrames && prior->source == source) return;
        markedFocusHits.erase(prior);
    }
    // A different positive contributor makes the native damage total ambiguous.
    if (!source || accumulated || !hit->acHitInfo || receiver->ac != attack->actor ||
        !(attack->atFlags & AT_TYPE_PLAYER) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !Tesseract_FieldCanTarget(play, target) || !target->colChkInfo.health) return;
    const bool dinsFire = source->id == ACTOR_MAGIC_FIRE;
    const u8 fighter = dinsFire ? TESS_RECRUIT_NONE : TESS_RECRUIT_RAURU;
    const auto& cast = markedFocusCasts[fighter];
    if (cast.source != source || !LiveMarkedFocusCast(play, fighter, cast)) return;
    if (dinsFire) {
        const auto& fire = *reinterpret_cast<const MagicFire*>(source);
        if (attack != &fire.collider.base || hit->acHitInfo != &fire.collider.info || !MarkedFocusMagicPaid(cast)) return;
    } else {
        const auto* rauru = active[TESS_RECRUIT_RAURU];
        if (!rauru || source != &rauru->actor || attack != &rauru->attack.base || hit->acHitInfo != &rauru->attack.info ||
            !FieldActive(play) || regrouping) return;
    }
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    if (flags != (dinsFire ? DMG_MAGIC_FIRE : DMG_ARROW_LIGHT) || !MarkedFocusFindsWeakness(play, target, flags)) return;
    markedFocusHits.push_back({ target, source, play->gameplayFrames, cast.frame, fighter, target->colChkInfo.health });
}

extern "C" bool Tesseract_FieldTacticMatches(PlayState* play, Actor* target, u8 tactic, u32 attackDamageFlags) {
    if (!Tesseract_FieldCanTarget(play, target)) return false;
    switch (tactic) {
        case TESS_TACTIC_INTERRUPT: return WindingUp(target);
        case TESS_TACTIC_CASTING: return Casting(target);
        case TESS_TACTIC_GROUP: return Grouped(play, target);
        case TESS_TACTIC_FOCUS: return GET_PLAYER(play)->focusActor == target;
        case TESS_TACTIC_ATTACK: return true;
        case TESS_TACTIC_GUARD_UP: return GuardUp(target);
        case TESS_TACTIC_ELEMENTAL_WEAKNESS: return WeakToElement(target, attackDamageFlags);
        default: return false;
    }
}

extern "C" bool Tesseract_FieldAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver) {
    Actor* source = attacker->actor;
    if (!source || source->id != actorId) {
        return true;
    }
    auto& f = *reinterpret_cast<Fighter*>(source);
    if (!FieldActive(play) || f.down || !Tesseract_FieldCanTarget(play, receiver->actor)) {
        return false;
    }
    if (IsFocusedMark(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               Clear(play, f.shot, f.target->focus.pos);
    }
    if (IsNabooruRiposte(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               receiver->actor == f.blockedThreat && VisibleInRoom(play, f.target) &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) &&
               CanReach(play, f, f.target, f.kit->range);
    }
    if (f.quickCounter && !f.follow) {
        // The native counter may hit the blocked foe's body or guard, never a nearby foe.
        return attacker == &f.attack.base && receiver->actor == f.blockedThreat &&
               receiver->actor == f.target && CanReach(play, f, f.target, f.kit->range);
    }
    if (IsShadowPass(f)) {
        const auto phase = f.shadowPass.phase;
        return attacker == &f.attack.base && receiver->actor == f.target &&
               (phase == ShadowPassPhase::FirstCut || phase == ShadowPassPhase::SecondCut) &&
               ShadowPassInReach(play, f.target, f.actor.world.pos) &&
               (phase != ShadowPassPhase::FirstCut || IsImpaFlank(*f.target, f.actor.world.pos));
    }
    if (!f.burst && BasicScoutSpear(f.kit->id, f.action)) {
        return attacker == &f.attack.base && receiver->actor == f.target;
    }
    if (IsSheikFieldFeintFollowup(f)) {
        if (attacker != &f.attack.base || receiver->actor != f.target ||
            !Tesseract_CanUseTechnique(f.kit->id, f.action) ||
            !SheikFeintFollowupTarget(play, f, f.target, f.action)) return false;
        const auto& foe = *reinterpret_cast<const EnTest*>(f.target);
        return receiver == &foe.bodyCollider.base || receiver == &foe.shieldCollider.base;
    }
    if (IsTwinNeedles(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) && ExposedForTwinNeedles(play, f, f.target);
    }
    if (IsSheikFieldCasterNeedle(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) && SheikCasterNeedleTarget(play, f, f.target);
    }
    if (IsRauruFieldDispel(f)) {
        const Actor* target = receiver->actor;
        if (attacker != &f.attack.base || target != f.target || target->id != ACTOR_EN_BB ||
            receiver != &reinterpret_cast<const EnBb*>(target)->collider.base ||
            !Tesseract_CanUseTechnique(f.kit->id, f.action)) return false;
        return IsDispelShot(f.action) ? FreshMagicGuard(target) : MagicGuardDown(target);
    }
    if (f.kit->id == TESS_RECRUIT_RUTO && f.action == TESS_ACTION_L40 && !f.burst && !Tesseract_TrialRunning()) {
        return attacker == &f.attack.base && f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT &&
               receiver->actor == f.target && CanTakeRutoWater(play, f.target);
    }
    if (IsRutoFieldWater(f)) {
        if (attacker != &f.attack.base) return false;
        Actor* target = receiver->actor;
        if (f.action == TESS_ACTION_L70) return target == f.target && RutoWaterTarget(play, f, target);
        return RutoSweepTarget(play, f, target);
    }
    if (IsNabooruMirror(f) && f.action == TESS_ACTION_L100) {
        return attacker == &f.attack.base && receiver->actor == f.target && VisibleInRoom(play, f.target) &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) && Clear(play, f.shot, f.target->focus.pos);
    }
    if (IsThrustCounter(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
               SpearWindingUp(*f.target, 1) && CanReach(play, f, f.target, f.kit->range) &&
               receiver == &reinterpret_cast<const EnMb*>(f.target)->frontShielding.base;
    }
    if (IsTwinIntercept(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target && VisibleInRoom(play, f.target) &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) &&
               (!(focusing || f.interceptLocked) || GET_PLAYER(play)->focusActor == f.target) &&
               ImpaInterceptPosition(play, *f.target, f.actor.world.pos);
    }
    if (f.kit->id == TESS_RECRUIT_BIGGORON) {
        if (BiggoronField(f)) {
            Actor* foe = receiver->actor;
            if (IsGuardSweep(f)) {
                const auto& sweep = f.guardSweep;
                Actor* primary = sweep.hits[0].foe;
                Actor* peer = sweep.hits[1].foe;
                return attacker == &f.attack.base && (foe == primary || foe == peer) &&
                       play->gameplayFrames - sweep.releaseFrame == 1 && !f.recovery &&
                       Tesseract_CanUseTechnique(f.kit->id, f.action) && sweep.ally &&
                       LivingWardAlly(play, sweep.allyId) == sweep.ally && GuardSweepVulnerable(play, f, primary) &&
                       GuardSweepThreat(play, primary, sweep.ally, true) && GuardSweepPeer(play, f, primary, peer);
            }
            if (f.forge.phase == ForgePhase::Swing) {
                return attacker == &f.attack.base && ForgeFollowupTarget(play, f, foe) &&
                       Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_PERSONAL);
            }
            if (BiggoronReaction(f.action) || f.action == TESS_ACTION_L100) {
                if (attacker != &f.attack.base || foe != f.target || !Tesseract_CanUseTechnique(f.kit->id, f.action) ||
                    !BiggoronOrderTarget(play, f, foe, f.action)) return false;
                return f.action == TESS_ACTION_L55 || receiver == &reinterpret_cast<const EnIk*>(foe)->bodyCollider.base;
            }
            // Only the selected foe can supply Cleave Recovery's native guard contact.
            if (f.action == TESS_ACTION_L40 &&
                (attacker != &f.attack.base || foe != f.target || !Tesseract_CanUseTechnique(f.kit->id, f.action) ||
                 !CanReach(play, f, foe, f.kit->range))) return false;
        }
        s16 angle = Actor_WorldYawTowardPoint(source, &receiver->actor->world.pos) - source->shape.rot.y;
        return std::abs(static_cast<int>(angle)) < 0x4000 && Clear(play, Origin(f), receiver->actor->focus.pos);
    }
    if (f.burst || f.action == TESS_ACTION_L100) return Clear(play, Origin(f), receiver->actor->focus.pos);
    return true;
}

extern "C" bool Tesseract_NaviMarked(const Actor* target) {
    return target && !marks.empty() && Tesseract_IsInParty(TESS_RECRUIT_NAVI) &&
           std::any_of(marks.begin(), marks.end(), [target](const Mark& m) { return m.enemy == target; });
}

extern "C" void Tesseract_FieldOrder(bool focus, bool regroup) {
    focusing = focus;
    regrouping = regroup;
    if (regroup) steadyAlly = {};
    for (Fighter* f : active) {
        if (f) {
            Cancel(*f);
            if (regroup) {
                f->opening = nullptr;
                f->temperedGuard = f->steadyCleave = 0;
            }
        }
    }
}

extern "C" bool Tesseract_StartFieldBurst(PlayState* play, u8 id) {
    if (id >= TESS_RECRUIT_COUNT || !FieldActive(play) || !active[id] || !Tesseract_IsInParty(id)) {
        return false;
    }
    Fighter& f = *active[id];
    Actor* foe = GET_PLAYER(play)->focusActor;
    TesseractFighterSheet sheet{};
    if (f.down || f.thirdBeatStagger || f.flight || f.actor.room != play->roomCtx.curRoom.num ||
        !CanReach(play, f, foe, f.kit->range) ||
        !Tesseract_GetFighterSheet(id, &sheet) || sheet.currentHp == 0) {
        return false;
    }
    ShadowPassRoute route{};
    if (id == TESS_RECRUIT_IMPA && (f.recovery || IsShadowPass(f) || !FindShadowPass(play, f, foe, route))) {
        return false;
    }
    if (!Tesseract_TrySpendPower(id)) return false;
    if (id == TESS_RECRUIT_RUTO) {
        f.stolenTime.burstCopy = Tesseract_TrialRunning() ? 0 : TesseractGear::WornStolenTimeCopy();
        f.stolenTime.submitted = false;
    }
    if (id == TESS_RECRUIT_NABOORU && f.solarWard.ticks) f.solarWard = {};
    f.guardSweep = {};
    if (id == TESS_RECRUIT_RUTO) f.spellWard = {};
    f.riposteSwing = {};
    f.counterpartStagger = {};
    f.riposteStagger = {};
    f.pivotHit = {};
    f.flanked = nullptr;
    if (f.feintAlly) ClearWoundedFeint(f);
    if (f.quickCounter) {
        if (!f.follow) f.attack.base.atFlags &= ~AT_ON;
        f.quickCounter = false;
        f.follow = 0;
    }
    f.opening = nullptr;
    if (id == TESS_RECRUIT_SHEIK) ClearSheikFeint(f);
    if (id == TESS_RECRUIT_SHEIK) {
        if (!f.burst && f.action == TESS_ACTION_L100) f.follow = 0;
        f.twinSecond = false;
    }
    if (id == TESS_RECRUIT_IMPA) {
        if (f.interceptSecond && f.interceptHit.body) f.attack.base.atFlags &= ~AT_ON;
        f.interceptHit = {};
        f.interceptSecond = f.interceptLocked = false;
        f.cleanLanding = false;
        f.shadowPass = route;
        f.follow = 0;
        f.evade = 0;
        f.credited = false;
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
    }
    if (id == TESS_RECRUIT_NABOORU && (f.mirrorProjectile || f.shieldStance.ticks || f.heavyBlock)) {
        f.guarding = f.follow = 0;
        f.mirrorProjectile = f.heavyBlock = nullptr;
        f.mirrorPending = false;
        f.shieldStance = {};
    }
    if (id == TESS_RECRUIT_BIGGORON) {
        f.guarding = 0;
        f.setFeetContact = false;
        if (f.forge.phase != ForgePhase::Seam) f.forge = {};
    }
    if (id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning()) {
        const u32 copy = TesseractGear::WornCrazegripCopy();
        f.crazegrip.intentCopy = copy && InterruptibleCast(foe) ? copy : 0;
    }
    f.target = f.lastTarget = foe;
    f.burst = f.signature = true;
    f.action = TESS_ACTION_SIGNATURE;
    f.windup = f.kit->windup;
    f.cooldown = id == TESS_RECRUIT_IMPA ? f.kit->cooldown : 0;
    f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &foe->world.pos);
    return true;
}

extern "C" void Tesseract_FieldLightWardDispelled(PlayState* play, const Collider* attack, Actor* target) {
    auto* rauru = active[TESS_RECRUIT_RAURU];
    if (!rauru || !rauru->burst || attack != &rauru->attack.base || attack->actor != &rauru->actor ||
        !(rauru->attack.info.toucher.dmgFlags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT))) return;

    GrantLightReturns(play, *rauru);
    RevealDispelWeakness(play, *rauru, target);
}

extern "C" bool Tesseract_FieldBreaksGuard(PlayState* play, const Collider* attack, Actor* receiver) {
    if (!attack->actor || attack->actor->id != actorId || !receiver || receiver->id != ACTOR_EN_BB ||
        !Tesseract_FieldCanTarget(play, receiver)) {
        return false;
    }
    auto& f = *reinterpret_cast<Fighter*>(attack->actor);
    if (f.kit->id != TESS_RECRUIT_RAURU) return false;
    auto* bubble = reinterpret_cast<EnBb*>(receiver);
    if (IsRadiantShot(f)) {
        const bool admitted = FreshMagicGuard(receiver) && attack == &f.attack.base &&
                              (attack->atFlags & (AT_HIT | AT_BOUNCED)) == AT_HIT && attack->at == receiver &&
                              f.attack.info.atHit == &bubble->collider.base;
        const bool weaken = !f.credited && IsMasterySignature(f) && admitted &&
                            CanReach(play, f, receiver, f.kit->range);
        if (!EnBb_TryBreakGreenGuard(bubble)) return false;
        if (admitted) {
            ObserveLightReturnsBubble(play, f, receiver);
            RevealDispelWeakness(play, f, receiver);
        }
        if (weaken) {
            f.weakenedGuard = receiver;
            f.guardFrame = play->gameplayFrames;
        }
    } else {
        if (!IsRauruFieldDispel(f) || !IsDispelShot(f.action) || attack != &f.attack.base ||
            !(attack->atFlags & AT_HIT) || (attack->atFlags & AT_BOUNCED) || attack->at != receiver ||
            f.target != receiver || f.attack.info.atHit != &bubble->collider.base || !FreshMagicGuard(receiver)) {
            return false;
        }
        const int flameTicks = bubble->actionVar2;
        if (!EnBb_TryBreakGreenGuard(bubble)) return false;
        ObserveLightReturnsBubble(play, f, receiver);
        RevealDispelWeakness(play, f, receiver);
        if (f.action == TESS_ACTION_L70) {
            f.suppressedGuard = receiver;
            f.suppressionFrame = play->gameplayFrames;
            f.suppressedFlameTicks = flameTicks;
            f.shortenedSuppression = false;
        } else {
            f.dispelled = receiver;
            f.dispelFrame = play->gameplayFrames;
        }
    }
    Spark(play, receiver->focus.pos, f.kit->color);
    CreditHit(f);
    return true;
}

f32 Tesseract_FieldGuardDamage(PlayState* play, const Collider* attack, const Actor* target, f32 damage) {
    if (Fighter* ruto = active[TESS_RECRUIT_RUTO];
        ruto && !ruto->down && ruto->actor.room == play->roomCtx.curRoom.num && damage > 0.0f &&
        attack && attack->actor && target && (attack->atFlags & AT_TYPE_ENEMY) && FieldActive(play) &&
        ResolveWaterGuardPeerHit(play, *ruto, attack, target)) {
        return 0.0f;
    }
    if (!attack || !attack->actor || !target || damage <= 1.0f ||
        !(attack->atFlags & AT_TYPE_ENEMY) || (attack->atFlags & AT_BOUNCED)) return damage;
    if (!FieldActive(play) || Tesseract_TrialRunning() || target == &GET_PLAYER(play)->actor) return damage;
    const Actor* threat = attack->actor;
    if (!threat->update || (threat->room >= 0 && threat->room != play->roomCtx.curRoom.num)) return damage;

    if (target->id == actorId) {
        for (const Fighter* caster : active) {
            if (!caster || &caster->actor != target) continue;
            const u8 id = caster->kit->id;
            if (caster->windup && !caster->burst && !caster->down && caster->action != TESS_ACTION_RED_POTION &&
                ManaCost(id, caster->action)) {
                const int guard = std::min(75, SuffixBonus(id, UncommonSuffix::AmberThread));
                if (guard) damage = std::max(1.0f, std::floor(damage * (100 - guard) / 100.0f));
            }
            break;
        }
    }

    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    const bool steadyCleave = biggoron && &biggoron->actor == target && biggoron->steadyCleave > 0 &&
                             biggoron->steadyCleave < SteadyCleaveTicks && !biggoron->down &&
                             Tesseract_CanUseTechnique(TESS_RECRUIT_BIGGORON, TESS_ACTION_MASTERY) &&
                             LivingWardAlly(play, TESS_RECRUIT_BIGGORON) == target;
    const bool steadiedAlly = HasSteadyAlly(play, target);
    if (steadyCleave) biggoron->steadyCleave = 0;
    if (steadiedAlly) steadyAlly = {};
    return steadyCleave || steadiedAlly ? std::max(1.0f, std::floor(damage * (2.0f / 3.0f))) : damage;
}

bool GuardSweepContact(const Fighter& f, const Collider& body, const ColliderInfo& info) {
    return info.acHit == &f.attack.base && info.acHitInfo == &f.attack.info && (info.bumperFlags & BUMP_HIT) &&
           !(info.bumperFlags & BUMP_NO_DAMAGE) && Tesseract_FieldCleaveBodyTakesDamage(&body);
}

bool GuardSweepBody(const Fighter& f, const Actor* foe, const Collider* receiver) {
    const auto hit = [&](const Collider& body, const ColliderInfo& info) {
        return (!receiver || receiver == &body) && GuardSweepContact(f, body, info);
    };
    switch (foe->id) {
        case ACTOR_EN_TEST: {
            const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
            return hit(stalfos.bodyCollider.base, stalfos.bodyCollider.info);
        }
        case ACTOR_EN_WF: {
            const auto& wolfos = *reinterpret_cast<const EnWf*>(foe);
            return hit(wolfos.colliderCylinderTail.base, wolfos.colliderCylinderTail.info) ||
                   hit(wolfos.colliderCylinderBody.base, wolfos.colliderCylinderBody.info);
        }
        case ACTOR_EN_TITE: {
            const auto& tektite = *reinterpret_cast<const EnTite*>(foe);
            return hit(tektite.collider.base, tektite.colliderItem.info);
        }
        default:
            return false;
    }
}

void ApplyGuardSweepPush(PlayState* play, const GuardSweep& sweep, GuardSweep::Hit& hit) {
    Actor* foe = hit.foe;
    hit.health = foe->colChkInfo.health;
    const s16 yaw = Actor_WorldYawTowardActor(sweep.ally, foe);
    const Vec3f start = foe->world.pos;
    Vec3f end{ start.x + Math_SinS(yaw) * GuardSweepPush, start.y, start.z + Math_CosS(yaw) * GuardSweepPush };
    if (!ImpaGroundRoute(play, start, end)) return;
    // Native movement consumes this push and preserves the enemy's regular damage response.
    foe->colChkInfo.displacement.x += end.x - start.x;
    foe->colChkInfo.displacement.z += end.z - start.z;
}

extern "C" bool Tesseract_FieldWaterSpell(const Collider* attack, const ColliderInfo* element) {
    const auto* ruto = active[TESS_RECRUIT_RUTO];
    if (!ruto || ruto->down || !ruto->actor.colChkInfo.health || attack != &ruto->attack.base ||
        attack->actor != &ruto->actor || element != &ruto->attack.info || Tesseract_TrialRunning()) return false;

    const u32 flags = element->toucher.dmgFlags;
    return ruto->burst ? flags == DMG_HOOKSHOT : IsRutoWaterAttack(ruto->action) && flags == DMG_ARROW_NORMAL;
}

extern "C" f32 Tesseract_FieldHitDamage(PlayState* play, const Collider* attack, const Collider* target, f32 damage) {
    const Actor* receiver = target ? target->actor : nullptr;
    if (!attack || !attack->actor || attack->actor->id != actorId || !Tesseract_FieldCanTarget(play, receiver) || damage <= 0) {
        return damage;
    }
    auto& f = *reinterpret_cast<Fighter*>(attack->actor);
    const int id = f.kit->id;
    const u32 flags = f.attack.info.toucher.dmgFlags;
    const bool shadowPass = IsShadowPass(f);
    if (f.quickCounter && !f.follow &&
        (f.credited || receiver != f.blockedThreat || (attack->atFlags & AT_BOUNCED))) return 0.0f;
    // A cut admits just one actor, so a bounce here is from that actor's own guard.
    if (shadowPass && (f.credited || receiver != f.target || (attack->atFlags & AT_BOUNCED))) return 0.0f;
    if (IsNabooruMirror(f) && f.action == TESS_ACTION_L100) {
        if (attack != &f.attack.base || receiver != f.target || f.credited || (attack->atFlags & AT_BOUNCED)) {
            return 0.0f;
        }
        CreditHit(f);
        return std::max(damage, static_cast<f32>(f.mirrorDamage));
    }
    if (BiggoronField(f)) {
        const bool bounced = (attack->atFlags & AT_BOUNCED) != 0;
        const bool forgeFollowup = f.forge.phase == ForgePhase::Swing;
        if (f.forge.phase == ForgePhase::Contact && f.forge.frame == play->gameplayFrames) return 0.0f;
        if (forgeFollowup || BiggoronReaction(f.action) || f.action == TESS_ACTION_L100) {
            if (f.credited || bounced || receiver != f.target) return 0.0f;
            if (forgeFollowup) {
                f.forge.phase = ForgePhase::Contact;
                f.forge.frame = play->gameplayFrames;
            }
            if (forgeFollowup || BiggoronReaction(f.action)) damage += 2.0f;
        } else if (!bounced && receiver == f.target && ForgeCleave(f.action) &&
                   receiver->category == ACTORCAT_ENEMY && !Tesseract_IsEventTarget(receiver) &&
                   Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL) &&
                   VisibleInRoom(play, receiver) && CanReach(play, f, f.target, f.kit->range)) {
            // A separate follow-through is earned only by a damaging cleave on the selected foe.
            f.forge = { f.target, play->gameplayFrames, ForgePhase::Ready };
        }
    }
    const bool waterAttack = IsRutoFieldWater(f) && flags == DMG_ARROW_NORMAL;
    if (waterAttack) {
        // Native damage has reached this receiver's hurtbox. Spend its own tether once.
        auto tether = std::find(f.tethered.begin(), f.tethered.end(), receiver);
        if (tether == f.tethered.end() || RutoWaterBlocked(play, receiver)) return 0.0f;
        *tether = nullptr;
        if (f.action == TESS_ACTION_L100 && attack == &f.attack.base &&
            TesseractGear::EquippedMagicPrefix(id, TesseractGear::MagicPrefix::Riverchannel)) {
            damage += TesseractGear::MagicChannelDamage;
        }
        Tesseract_CreatureWaterHit(play, const_cast<Actor*>(receiver));
    }
    if (f.brightchannelTarget == receiver && !f.burst && !Tesseract_TrialRunning() && attack == &f.attack.base &&
        LightHitDealsDamage(play, receiver)) {
        f.brightchannelTarget = nullptr;
        damage += TesseractGear::MagicChannelDamage;
    }
    // Native AC damage already checked this receiver's collider and element.
    const bool lightAttack = (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI) &&
                             (flags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT));
    if ((waterAttack && EquippedCommonPrefix(id, CommonPrefix::Flowing)) ||
        (lightAttack && EquippedCommonPrefix(id, CommonPrefix::Dawncut)) ||
        (shadowPass && (flags & DMG_SLASH) && EquippedCommonPrefix(id, CommonPrefix::Nightcut))) {
        damage += CommonPrefixDamage;
    }
    if (id == TESS_RECRUIT_RAURU && f.signature && Tesseract_IsTrialTarget(receiver)) {
        Tesseract_TrialEvent(id, TESS_TRIAL_LIGHT_OPENING, receiver);
    }
    if (id == TESS_RECRUIT_RAURU && receiver->id == ACTOR_EN_BB &&
        (receiver->params == ENBB_GREEN || receiver->params == ENBB_GREEN_BIG)) {
        auto* bubble = reinterpret_cast<EnBb*>(const_cast<Actor*>(receiver));
        if (bubble->flameScaleY < 15.0f) {
            if (f.action == TESS_ACTION_L55) damage += 1;
        } else if (f.burst || f.action == TESS_ACTION_L100 ||
                   (Tesseract_TrialRunning() && IsDispelShot(f.action)) ||
                   (f.signature && !IsRadiantShot(f) && Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL))) {
            const auto& contact = bubble->collider.elements[0].info;
            // Daybreak can hit other receivers. Only this Bubble's own contact identifies its dispel.
            const bool admitted = f.lightReturnsCastCopy && active[TESS_RECRUIT_RAURU] == &f &&
                attack == &f.attack.base && (attack->atFlags & AT_TYPE_PLAYER) &&
                target == &bubble->collider.base && target->ac == &f.actor &&
                (target->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
                contact.acHit == attack && contact.acHitInfo == &f.attack.info &&
                (contact.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
                f.attack.info.toucher.dmgFlags == DMG_ARROW_LIGHT && FreshMagicGuard(receiver);
            // A green Bubble's own flame timer changes its defense and renders the extinguished aura.
            bubble->actionVar2 = 1;
            if (admitted) ObserveLightReturnsBubble(play, f, &bubble->actor);
            Spark(play, bubble->actor.focus.pos, f.kit->color);
        }
    }
    GuardSweep::Hit* sweepHit = nullptr;
    if (IsGuardSweep(f)) {
        auto& sweep = f.guardSweep;
        auto hit = std::find_if(sweep.hits.begin(), sweep.hits.end(),
                                [receiver](const GuardSweep::Hit& hit) { return hit.foe == receiver; });
        if (attack != &f.attack.base || play->gameplayFrames - sweep.releaseFrame != 1 || !sweep.ally ||
            hit == sweep.hits.end() || hit->health || !GuardSweepBody(f, receiver, target)) return 0.0f;
        sweepHit = &*hit;
    }
    const bool spearThrust = !f.burst && BasicScoutSpear(id, f.action);
    const Collider* hurtbox = f.attack.info.atHit;
    const bool cleanHit = sweepHit || (!(attack->atFlags & AT_BOUNCED) && hurtbox && hurtbox->actor == receiver &&
        !(hurtbox->acFlags & (AC_HARD | AC_NO_DAMAGE)) && f.attack.info.atHitInfo &&
        !(f.attack.info.atHitInfo->bumperFlags & BUMP_NO_DAMAGE));
    if (IsTwinNeedles(f) && (f.credited || (attack->atFlags & AT_BOUNCED))) return 0.0f;
    if (IsSheikFieldFeintFollowup(f)) {
        if (attack != &f.attack.base || !cleanHit || f.credited || f.target != receiver ||
            f.feintTarget != receiver || receiver->id != ACTOR_EN_TEST) return 0.0f;
        const auto& foe = *reinterpret_cast<const EnTest*>(receiver);
        // Stalfos discard a body hit if their own shield bounced in the same native pass.
        if (hurtbox != &foe.bodyCollider.base || foe.bodyCollider.info.acHit != attack ||
            (foe.shieldCollider.base.acFlags & AC_BOUNCED)) return 0.0f;
        f.feintTarget = nullptr;
        if (f.action == TESS_ACTION_L40) damage += 2.0f;
    }
    if (IsTwinIntercept(f)) {
        const auto* contact = f.attack.info.atHitInfo;
        if (attack != &f.attack.base || receiver != f.target || f.credited || !cleanHit || hurtbox != target ||
            (f.interceptSecond && target != f.interceptHit.body) ||
            contact->acHit != attack || contact->acHitInfo != &f.attack.info ||
            !(contact->bumperFlags & BUMP_HIT) || !Tesseract_FieldCleaveBodyTakesDamage(target)) return 0.0f;
        if (!f.interceptSecond) f.interceptHit = { target, contact, play->gameplayFrames, receiver->colChkInfo.health };
    }
    const bool riposte = IsNabooruRiposte(f);
    if (riposte) {
        const auto* contact = f.attack.info.atHitInfo;
        if (attack != &f.attack.base || f.credited || receiver != f.target || receiver != f.blockedThreat ||
            !cleanHit || contact->acHit != attack || contact->acHitInfo != &f.attack.info ||
            !Tesseract_FieldCleaveBodyTakesDamage(hurtbox)) return 0.0f;
        damage += 2.0f;
    }
    if (cleanHit && !f.burst && (f.attack.info.toucher.dmgFlags & DMG_SLASH)) {
        const auto prefix = spearThrust ? BasicPrefix::Truepoint : BasicPrefix::Keen;
        if (EquippedBasicPrefix(id, prefix)) damage += 1.0f;
        if (spearThrust && EquippedUncommonPrefix(id, UncommonPrefix::Longbite)) {
            Vec3f receiverPosition = receiver->world.pos;
            const f32 distance = Math_Vec3f_DistXZ(&f.actor.world.pos, &receiverPosition);
            if (distance >= ScoutSpearTipRange && distance <= ScoutSpearRange) damage += 2.0f;
        }
    }
    TesseractFighterSheet sheet{};
    if (Tesseract_GetFighterSheet(id, &sheet)) {
        damage += std::min(8, (IsCaster(id) && !spearThrust ? sheet.spell : sheet.melee) / 15);
    }
    if (f.burst || (f.action == TESS_ACTION_L100 && !(id == TESS_RECRUIT_IMPA && f.interceptSecond))) {
        damage += 2;
    } else if (!f.signature && Tesseract_FullPower(id)) {
        damage += 1;
    }
    if (id == TESS_RECRUIT_NAVI && f.burst) {
        MarkTarget(const_cast<Actor*>(receiver), 75);
    }
    if (id == TESS_RECRUIT_RAURU && cleanHit && !f.burst && !f.credited && !(attack->atFlags & AT_BOUNCED)) {
        Tesseract_ObserveElementalHit(play, id, hurtbox, f.attack.info.toucher.dmgFlags);
    }
    const bool canopyRanged = (id == TESS_RECRUIT_RAURU && f.action != TESS_ACTION_L100) ||
                              (id == TESS_RECRUIT_SHEIK && f.action != TESS_ACTION_L40);
    if (canopyRanged && damage > 0 && !f.burst && !f.credited && cleanHit && hurtbox == target &&
        attack == &f.attack.base && Tesseract_UseCanopyPath(play, target, f.shotOrigin, f.attack.info.toucher.dmgFlags)) damage += 2.0f;
    if (BiggoronField(f) && !f.forgedHorizonContact && damage > 0.0f && attack == &f.attack.base &&
        receiver == f.target && f.forge.phase != ForgePhase::Swing && f.forge.phase != ForgePhase::Contact &&
        (ForgeCleave(f.action) || sweepHit) && !Tesseract_IsEventTarget(receiver) &&
        EquippedArtifact(id, ArtifactEffect::ForgedHorizon) && Tesseract_FieldCleaveBodyTakesDamage(target)) {
        // Preserve the lane of the selected body contact across native actor updates.
        f.forgedHorizonContact = true;
        f.horizonHit = { f.target, sweepHit ? f.guardSweep.hits[1].foe : nullptr, Origin(f), f.target->focus.pos,
                         Actor_WorldDistXZToActor(&f.actor, f.target), f.target->world.pos.y,
                         play->gameplayFrames, f.actor.shape.rot.y, f.target->colChkInfo.health, false };
    }

    const bool lightCast = (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI) &&
                           (f.attack.info.toucher.dmgFlags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT));
    if (lightCast && attack == &f.attack.base && damage > 1.0f &&
        !(target->acFlags & (AC_HARD | AC_NO_DAMAGE)) && !Tesseract_IsTrialTarget(receiver)) {
        const s32 penalty = TesseractGear::SpellDamagePenalty(id);
        if (penalty && LightHitDealsDamage(play, receiver)) damage = std::max(1.0f, damage - penalty);
    }

    if (waterAttack && attack == &f.attack.base && !(target->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
        const s32 penalty = TesseractGear::WaterTechniquePenalty();
        if (penalty && damage > 1.0f) damage = std::max(1.0f, damage - penalty);
    }

    if (sweepHit) ApplyGuardSweepPush(play, f.guardSweep, *sweepHit);
    else if (riposte) f.credited = true;
    else CreditHit(f);
    return damage;
}

extern "C" void Tesseract_ObserveSteadyCleave(PlayState* play, const Collider* attack, const Collider* receiver,
                                              const ColliderInfo* receiverInfo) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || attack != &biggoron->attack.base || receiverInfo->acHit != attack ||
        !(receiverInfo->bumperFlags & BUMP_HIT) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE)) return;
    auto& f = *biggoron;
    Actor* target = receiver->actor;
    if (f.steadyCleave == SteadyCleaveTicks || !ForgeCleave(f.action) || f.forge.phase == ForgePhase::Contact ||
        !HasFieldMastery(f) || !target || target->category != ACTORCAT_ENEMY || Tesseract_IsEventTarget(target) ||
        !Tesseract_FieldCleaveBodyTakesDamage(receiver) || !CanReach(play, f, target, f.kit->range)) return;
    f.steadyCleave = SteadyCleaveTicks;
    Spark(play, f.actor.focus.pos, f.kit->color);
}

bool AbsorbShieldStance(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                       const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& stance = f.shieldStance;
    if (!stance.ticks || f.action != TESS_ACTION_L70 || !f.guarding || f.burst || Tesseract_TrialRunning() ||
        (receiver->acFlags & AC_NO_DAMAGE) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70) ||
        LivingWardAlly(play, TESS_RECRUIT_NABOORU) != &f.actor || !VisibleInRoom(play, attack->actor) ||
        !Clear(play, Origin(f), hit)) return false;

    Actor* threat = attack->actor;
    const s16 angle = Actor_WorldYawTowardActor(&f.actor, threat) - f.actor.shape.rot.y;
    if (std::abs(static_cast<int>(angle)) > 0x4800) return false;
    Player* player = GET_PLAYER(play);
    Actor* target = receiver->actor;
    const u32 frame = play->gameplayFrames;
    const bool lead = target == &player->actor;
    const bool leadShieldContact = stance.shieldContact && stance.shieldFrame == frame;
    if (lead && (receiver != &player->cylinder.base || player->invincibilityTimer || leadShieldContact)) return false;
    if ((attack->atFlags & AT_BOUNCED) && (lead || !leadShieldContact || stance.shieldContact != attack)) return false;

    auto charge = std::find_if(stance.charges.begin(), stance.charges.end(),
                               [target](const AllyWard::Charge& c) { return c.ally == target; });
    TesseractFighterSheet sheet{};
    if (charge == stance.charges.end() || !WardChargeActive(stance, *charge) ||
        NearbyWardAlly(play, f, charge->id, sheet) != target) return false;
    if (charge->contact) {
        if (charge->contact != attack || charge->threat != threat || frame - charge->contactFrame > 1) return false;
        charge->contactFrame = frame;
        return true;
    }

    charge->contact = attack;
    charge->threat = threat;
    charge->contactFrame = frame;
    charge->hit = hit;
    charge->pending = true;
    return true;
}

extern "C" void Tesseract_AnubisFireballSpawned(PlayState* play, const Actor* caster, const Actor* fireball) {
    if (!fireball || counterspellWards.empty()) return;
    const auto found = std::find_if(counterspellWards.begin(), counterspellWards.end(),
                                    [caster](const CounterspellWard& ward) { return ward.caster == caster; });
    if (found != counterspellWards.end() && !found->fireball && found->frame != play->gameplayFrames &&
        LiveCounterspellWard(play, *found, TesseractGear::WornCounterspellBellCopy())) {
        found->fireball = fireball;
    }
}

extern "C" bool Tesseract_FieldDefends(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                                      const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f* hit) {
    if (!Tesseract_TrialAllowsReceiver(attack, receiver)) return true;
    if (!attack->actor || !receiver->actor || !(attack->atFlags & AT_TYPE_ENEMY) || !FieldActive(play)) {
        return false;
    }
    Fighter* navi = active[TESS_RECRUIT_NAVI];
    Fighter* rauru = active[TESS_RECRUIT_RAURU];
    Fighter* nabooru = active[TESS_RECRUIT_NABOORU];
    if (receiver->acFlags & AC_HARD) {
        if (receiver == &GET_PLAYER(play)->shieldQuad.base) {
            if (navi) NoteWardShieldContact(play, navi->naviWard, attack);
            if (rauru) NoteWardShieldContact(play, rauru->spellWard, attack);
            if (auto* ruto = active[TESS_RECRUIT_RUTO]) {
                auto& ward = ruto->spellWard;
                NoteWardShieldContact(play, ward, attack);
                auto& lead = ward.charges[0];
                // Any bounce on Link's shield wins over his body for this pass.
                if (lead.pending && lead.id == TESS_RECRUIT_NONE && lead.contactFrame == ward.shieldFrame) {
                    lead = {};
                }
            }
            if (nabooru) {
                NoteWardShieldContact(play, nabooru->shieldStance, attack);
                auto& solar = nabooru->solarWard;
                if (solar.ticks) {
                    NoteWardShieldContact(play, solar, attack);
                    auto& lead = solar.charges[0];
                    // A native shield bounce takes priority over Link's body for the whole pass.
                    if (lead.id == TESS_RECRUIT_NONE && lead.pending && lead.contactFrame == solar.shieldFrame) {
                        lead.contact = nullptr;
                        lead.threat = nullptr;
                        lead.pending = false;
                    }
                }
            }
            if (nabooru && nabooru->mirrorProjectile == attack->actor &&
                attack->actor->id == ACTOR_EN_ANUBICE_FIRE &&
                attack == &reinterpret_cast<const EnAnubiceFire*>(attack->actor)->cylinder.base) {
                if (IsNabooruMirror(*nabooru)) nabooru->guarding = 0;
                nabooru->mirrorProjectile = nullptr;
                nabooru->mirrorPending = false;
            }
        }
        return false;
    }
    Actor* target = receiver->actor;
    if (target != &GET_PLAYER(play)->actor && target->id != actorId && !Tesseract_IsPilotAlly(target)) {
        return false;
    }
    Actor* threat = attack->actor;
    const bool projectile = threat->id == ACTOR_EN_ANUBICE_FIRE || threat->id == ACTOR_EN_NUTSBALL ||
                            (threat->id == ACTOR_EN_OKUTA && threat->params == 0x10) || Tesseract_TrialProjectile(attack);
    const bool magic = threat->id == ACTOR_EN_ANUBICE_FIRE;
    for (Fighter* defender : active) {
        if (!defender || defender->down || defender->actor.room != play->roomCtx.curRoom.num) continue;
        Fighter& f = *defender;
        const int id = f.kit->id;
        if (Tesseract_IsTrialTarget(threat) && !Tesseract_TrialNeeds(id, TESS_TRIAL_WARD) &&
            !Tesseract_TrialNeeds(id, TESS_TRIAL_BLOCK) && !Tesseract_TrialNeeds(id, TESS_TRIAL_PROJECTILE_GUARD) &&
            !Tesseract_TrialNeeds(id, TESS_TRIAL_EVADE)) continue;
        if (id == TESS_RECRUIT_NABOORU && f.shieldStance.ticks) {
            if (AbsorbShieldStance(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) return true;
            continue;
        }
        if (IsNabooruMirror(f) && f.guarding) {
            const bool damaging = !(receiver->acFlags & AC_NO_DAMAGE) && !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE) &&
                                  attackInfo->toucher.damage > receiverInfo->bumper.defense;
            const s16 angle = Actor_WorldYawTowardPoint(&f.actor, &threat->world.pos) - f.actor.shape.rot.y;
            if (!damaging || !magic || threat != f.mirrorProjectile || threat->params != 0 ||
                (attack->atFlags & (AT_HIT | AT_BOUNCED)) || std::abs(static_cast<int>(angle)) > 0x4800 ||
                !Tesseract_CanUseTechnique(id, f.action) || LivingWardAlly(play, id) != &f.actor ||
                !VisibleInRoom(play, threat) || !Clear(play, Origin(f), *hit) ||
                (target == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer)) continue;

            TesseractFighterSheet sheet{};
            if (target != &f.actor && NearbyWardAlly(play, f, TESS_RECRUIT_NONE, sheet) != target) continue;
            const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(threat);
            if (attack != &fire.cylinder.base || !fire.unk_15A) continue;
            Vec3f at = fire.actor.world.pos;
            Actor* destination = MirrorReturnTarget(play, f, at);
            if (!destination || Math_Vec3f_DistXYZ(&at, &destination->focus.pos) < 1.0f) continue;

            // Allow a later native shield-quad contact with this same fireball to take priority.
            if (!f.mirrorPending) {
                f.mirrorHit = *hit;
                f.mirrorDamage = attackInfo->toucher.damage;
                f.mirrorPending = true;
            }
            return true;
        }
        if (id == TESS_RECRUIT_NABOORU && f.mirrorPending && threat != f.mirrorProjectile) continue;
        const u32 blockAge = play->gameplayFrames - f.blockFrame;
        if (f.riposteSwing.action && f.blockedThreat == threat && blockAge <= 2) {
            const auto& stalfos = *reinterpret_cast<const EnTest*>(threat);
            const bool ownSword = receiver == &f.body.base && receiverInfo == &f.body.info &&
                                  attack == &stalfos.swordCollider.base && attackInfo == &stalfos.swordCollider.info &&
                                  stalfos.meleeWeaponState > 0 && stalfos.actionFunc == f.riposteSwing.action &&
                                  stalfos.skelAnime.animation == f.riposteSwing.animation &&
                                  stalfos.skelAnime.curFrame >= f.riposteSwing.frame;
            const bool replying = ownSword && f.follow && f.heavyBlock == threat && ChoosesNabooruRiposte(play, f);
            if (ownSword && !f.recovery && !f.burst && !regrouping && !Tesseract_TrialRunning() &&
                Tesseract_CanUseTechnique(id, TESS_ACTION_L55) &&
                (blockAge == 0 || replying || (IsNabooruRiposte(f) && !f.heavyBlock))) return true;
            // The selected Riposte protects only this sword's contact with Nabooru's own body.
            if (!blockAge) continue;
        }
        if (f.blockedThreat == threat && !blockAge) {
            if (BiggoronField(f) && f.action == TESS_ACTION_L10 && target != &f.actor) continue;
            return true;
        }
        if (f.evade && target == &f.actor) {
            f.evade = 0;
            f.recovery = 7;
            if (Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL)) f.follow = 2;
            Tesseract_TrialEvent(id, TESS_TRIAL_EVADE, threat);
            Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
            Spark(play, *hit, f.kit->color);
            return true;
        }
        if (id == TESS_RECRUIT_RUTO && projectile &&
            AbsorbRutoWaterGuard(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) return true;
        if (!f.guarding && !f.ward) continue;
        if (&f.actor != target && (Actor_WorldDistXZToActor(&f.actor, target) > 83 ||
            (!f.ward && id != TESS_RECRUIT_NABOORU))) continue;
        if (std::fabs(target->world.pos.y - f.actor.world.pos.y) > 60) continue;
        if (f.ward) {
            if ((id == TESS_RECRUIT_RAURU && !magic) || (id == TESS_RECRUIT_RUTO && !projectile)) continue;
            f.ward = 0;
            Tesseract_TrialEvent(id, TESS_TRIAL_WARD, threat);
            Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            if (IsWardTechnique(id, f.action, f.burst)) ProtectedAlly(f);
        } else {
            s16 angle = Actor_WorldYawTowardPoint(&f.actor, &threat->world.pos) - f.actor.shape.rot.y;
            if (std::abs(static_cast<int>(angle)) > 0x4800) continue;
            const bool realContact = !(receiver->acFlags & AC_NO_DAMAGE) &&
                !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE) &&
                attackInfo->toucher.damage > receiverInfo->bumper.defense;
            const bool setFeet = BiggoronField(f) && f.action == TESS_ACTION_L10;
            if (setFeet) {
                if (!realContact || !Tesseract_CanUseTechnique(id, TESS_ACTION_L10)) continue;
                f.setFeetContact = !projectile && attackInfo->toucher.damage >= 0x10 &&
                    !(attack->atFlags & AT_BOUNCED) && target == LivingWardAlly(play, id) &&
                    VisibleInRoom(play, threat) && CanReach(play, f, threat, f.kit->range) && Clear(play, Origin(f), *hit);
            }
            f.circleReply = {};
            if (id == TESS_RECRUIT_NABOORU) f.riposteSwing = {};
            if (id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() && !projectile && realContact &&
                receiver == &f.body.base && receiverInfo == &f.body.info && target == LivingWardAlly(play, id) &&
                attackInfo->toucher.damage >= 0x10 && !(attack->atFlags & AT_BOUNCED) &&
                Tesseract_CanUseTechnique(id, TESS_ACTION_L55) && VisibleInRoom(play, threat) &&
                CanReach(play, f, threat, f.kit->range) && Clear(play, Origin(f), *hit)) {
                f.heavyBlock = threat;
                if (threat->id == ACTOR_EN_TEST) {
                    const auto& stalfos = *reinterpret_cast<const EnTest*>(threat);
                    if (attack == &stalfos.swordCollider.base && attackInfo == &stalfos.swordCollider.info &&
                        stalfos.meleeWeaponState > 0 && ChoosesNabooruRiposte(play, f)) {
                        f.riposteSwing = { stalfos.actionFunc, stalfos.skelAnime.animation, stalfos.skelAnime.curFrame };
                    }
                }
            }
            if (magic && id == TESS_RECRUIT_NABOORU && (f.burst || f.action == TESS_ACTION_L10 ||
                f.action == TESS_ACTION_L40 || f.action == TESS_ACTION_L100 || Tesseract_CanUseTechnique(id,TESS_ACTION_PERSONAL))) {
                auto& fire = *reinterpret_cast<EnAnubiceFire*>(threat);
                if (!f.burst && !Tesseract_TrialRunning()) {
                    const bool damaging = !(receiver->acFlags & AC_NO_DAMAGE) &&
                                          !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE) &&
                                          attackInfo->toucher.damage > receiverInfo->bumper.defense;
                    if (!damaging || attack != &fire.cylinder.base || threat->params != 0 || !fire.unk_15A ||
                        (attack->atFlags & (AT_HIT | AT_BOUNCED)) || !VisibleInRoom(play, threat) ||
                        !Clear(play, Origin(f), *hit) ||
                        (target == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer)) continue;
                    if (f.mirrorPending) {
                        if (f.mirrorProjectile == threat) return true;
                        continue;
                    }
                    // Keep the projectile enemy-aligned until Link's shield has also been checked.
                    f.mirrorProjectile = threat;
                    f.mirrorHit = *hit;
                    f.mirrorPending = true;
                    return true;
                }
                const bool solarContact = attack == &fire.cylinder.base && threat->params == 0 &&
                    fire.unk_15A && realContact && !(attack->atFlags & AT_BOUNCED) && Clear(play, Origin(f), *hit);
                const auto velocity = fire.actor.velocity;
                ReflectAnubisFireball(fire, { -velocity.x, -velocity.y, -velocity.z });
                if (solarContact) GiveSolarWard(play, f);
            }
            const bool earlyGuard = id == TESS_RECRUIT_COUNTERPART && f.guarding >= 16;
            f.guarding = 0;
            f.recentBlock = 18;
            if (!setFeet && Tesseract_FieldCanTarget(play, threat)) {
                const bool cleanBlock = earlyGuard && realContact && !f.recovery && !projectile &&
                    !(attack->atFlags & AT_BOUNCED) && IsMasterySignature(f) &&
                    receiver == &f.body.base && receiverInfo == &f.body.info &&
                    target == LivingWardAlly(play, id) && CanReach(play, f, threat, f.kit->range) &&
                    Clear(play, Origin(f), *hit);
                const bool stalwart = (id == TESS_RECRUIT_NABOORU || id == TESS_RECRUIT_COUNTERPART) &&
                    realContact && !magic && !(attack->atFlags & AT_BOUNCED) &&
                    (attackInfo->toucher.effect == HIT_SPECIAL_EFFECT_NONE ||
                     attackInfo->toucher.effect == HIT_SPECIAL_EFFECT_KNOCKBACK) &&
                    EquippedBasicPrefix(id, BasicPrefix::Stalwart);
                f.target = threat;
                f.follow = cleanBlock || stalwart ? 1 : 2;
                if (id == TESS_RECRUIT_NABOORU && realContact && !projectile && !(attack->atFlags & AT_BOUNCED) &&
                    !(receiver->acFlags & AC_HARD) && !Tesseract_TrialRunning() && FieldActive(play) &&
                    LivingWardAlly(play, id) == &f.actor) {
                    if (const u32 copy = TesseractGear::WornCircleGuardCopy()) {
                        f.circleReply = { threat, copy };
                    }
                }
                f.quickCounter = cleanBlock;
                if (cleanBlock) {
                    Tesseract_CreaturePackmateParried(play, attack, attackInfo);
                    f.cooldown = std::min(f.cooldown, 14);
                    f.signatureCooldown = std::min(f.signatureCooldown, 32);
                }
            }
            Tesseract_TrialEvent(id, projectile ? TESS_TRIAL_PROJECTILE_GUARD : TESS_TRIAL_BLOCK, threat);
            Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
        }
        Spark(play, *hit, f.kit->color);
        f.blockedThreat = threat;
        f.blockFrame = play->gameplayFrames;
        return true;
    }
    return (rauru && AbsorbRauruWard(play, *rauru, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           (navi && AbsorbNaviWard(play, *navi, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           (nabooru && AbsorbSolarWard(play, *nabooru, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           AbsorbCarefulReviveWard(play, attack, attackInfo, receiver, receiverInfo, *hit) ||
           AbsorbCounterspellWard(play, attack, attackInfo, receiver, receiverInfo, *hit) ||
           Tesseract_TrialAttackMissed(attack, receiver);
}

// Six vertices form a tapered piece with baked directional light. Each limb has its own
// proportions and palette, so a body, a flared mantle and thin wings share the same topology.
static Vtx fairyPiece[] = {
    {{{0, 1, 0},0,{0,0},{255,255,255,255}}}, {{{-1, 0, 0},0,{0,0},{181,181,205,255}}},
    {{{0, 0, 1},0,{0,0},{230,230,246,255}}}, {{{1, 0, 0},0,{0,0},{214,214,236,255}}},
    {{{0, 0,-1},0,{0,0},{162,162,191,255}}}, {{{0,-1, 0},0,{0,0},{144,144,177,255}}},
};

static void FairyPiece(PlayState* play, Gfx*& gfx, Vec3f pos, Vec3f scale, float tilt, Color_RGBA8 color) {
    Matrix_Push();
    Matrix_Translate(pos.x,pos.y,pos.z,MTXMODE_APPLY);
    Matrix_RotateZ(tilt,MTXMODE_APPLY);
    Matrix_Scale(scale.x,scale.y,scale.z,MTXMODE_APPLY);
    gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_MODELVIEW | G_MTX_NOPUSH | G_MTX_LOAD);
    gDPSetPrimColor(gfx++, 0, 0, color.r, color.g, color.b, color.a);
    gSPVertex(gfx++, reinterpret_cast<uintptr_t>(fairyPiece), 6, 0);
    gSP2Triangles(gfx++, 0,1,2,0, 0,2,3,0);
    gSP2Triangles(gfx++, 0,3,4,0, 0,4,1,0);
    gSP2Triangles(gfx++, 5,2,1,0, 5,3,2,0);
    gSP2Triangles(gfx++, 5,4,3,0, 5,1,4,0);
    Matrix_Pop();
}

extern "C" bool Tesseract_DrawNaviForm(PlayState* play, Actor* fairy) {
    if (!active[TESS_RECRUIT_NAVI] || active[TESS_RECRUIT_NAVI]->down || GET_PLAYER(play)->naviActor != fairy ||
        !FieldActive(play) ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_NAVI, TESS_ACTION_PERSONAL)) return false;
    const bool tall = gSaveContext.ship.tesseract.naviLook != 0;
    Color_RGBA8 skin{208,233,252,255}, hair{211,226,255,255}, ink{22,57,94,255};
    Color_RGBA8 mantle{44,139,210,255}, hem{127,224,255,255}, wings{171,240,255,200};
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Gfx*& gfx = play->state.gfxCtx->polyOpa.p;
    gDPPipeSync(gfx++);
    gSPClearGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK | G_CULL_FRONT);
    gDPSetCombineLERP(gfx++, SHADE,0,PRIMITIVE,0, 0,0,0,PRIMITIVE, SHADE,0,PRIMITIVE,0, 0,0,0,PRIMITIVE);
    Matrix_Push();
    // Retain Navi's native fade/shrink scale and hover path. Local units below are game units at full size.
    Matrix_Scale(125,125,125,MTXMODE_APPLY);
    const float h = tall ? 1.0f : 0.55f;
    float flap = 0.26f * Math_SinS(static_cast<s16>(play->gameplayFrames * 0x2E00));
    for (int side : {-1,1}) {
        const float d = static_cast<float>(side);
        FairyPiece(play,gfx,{d*(tall?6.8f:5.0f),4*h,-2.2f},{2.4f,tall?8.5f:5.8f,0.65f},d*(-0.75f+flap),wings);
        FairyPiece(play,gfx,{d*4.2f,-1*h,-2},{1.5f,4.5f*h,0.5f},d*(0.8f-flap),hem);
        FairyPiece(play,gfx,{d*2.1f,-6*h,0},{1.2f,4.0f*h,1.05f},d*0.08f,ink);
        FairyPiece(play,gfx,{d*3.2f,1*h,0.2f},{0.95f,3.2f*h,0.9f},d*0.32f,skin);
    }
    FairyPiece(play,gfx,{0,1*h,0},{3,4*h,1.8f},0,mantle);
    FairyPiece(play,gfx,{0,-2*h,0},{tall?3.9f:4.8f,2.9f*h,2.7f},0,hem);
    FairyPiece(play,gfx,{0,6*h,0.15f},{2.5f,3,2.2f},0,skin);
    FairyPiece(play,gfx,{0,7.6f*h,-0.8f},{2.9f,2.6f,2.45f},0,hair);
    FairyPiece(play,gfx,{0,6*h,-2},{1.6f,tall?5.3f:2.2f,1.4f},-0.15f,hair);
    for (int side : {-1,1}) FairyPiece(play,gfx,{side*1.0f,6*h,1.64f},{0.42f,0.52f,0.31f},0,ink);
    Matrix_Pop();
    gSPSetGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK);
    return true;
}
