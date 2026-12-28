#include "HeroCombat.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include "Companions.h"
#include "Darunia.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "Progression.h"
#include "Saria.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "global.h"
#include "src/overlays/actors/ovl_Boss_Mo/z_boss_mo.h"
#include "src/overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "src/overlays/actors/ovl_En_Ik/z_en_ik.h"
#include "src/overlays/actors/ovl_En_Mb/z_en_mb.h"
#include "src/overlays/actors/ovl_En_M_Thunder/z_en_m_thunder.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
#include "src/overlays/actors/ovl_En_Tite/z_en_tite.h"
#include "src/overlays/actors/ovl_En_Wf/z_en_wf.h"
void EnTest_Jumpslash(EnTest* stalfos, PlayState* play);
void EnTest_SlashDownEnd(EnTest* stalfos, PlayState* play);
void EnTest_SetupStunned(EnTest* stalfos);
extern PlayState* gPlayState;
}

namespace {
using TesseractGear::BasicPrefix;
using TesseractGear::EquippedBasicPrefix;
using TesseractGear::CommonPrefix;
using TesseractGear::CommonPrefixDamage;
using TesseractGear::CommonSuffix;
using TesseractGear::EquippedCommonPrefix;
using TesseractGear::EquippedUncommonPrefix;
using TesseractGear::SuffixBonus;
using TesseractGear::UncommonPrefix;
using TesseractGear::UncommonSuffix;
using TesseractGear::UncommonPrefixRules;
using TesseractGear::WaterContactResistance;

struct Contact {
    Actor* source;
    u32 frame;
    bool counter;
    u8 staggerTicks;
    bool hammer;
    struct {
        const ColliderQuad* sword;
        u32 copy;
        u8 health;
        u8 damage;
    } skysplit{};
    struct {
        const Collider* receiver;
        const ColliderInfo* hit;
        u32 copy;
        u8 health;
    } edge{};
    struct {
        u32 copy;
        u8 health;
    } pivot{};
};

std::unordered_map<Actor*, Contact> contacts;
struct Projectile {
    Vec3f origin;
    bool credited;
    u8 stillAimTicks = 0;
    bool runnersDraw = false;
    bool goblinwise = false;
    bool leadNocked = false;
};
std::unordered_map<Actor*, Projectile> projectiles;

enum class ClearShotPhase { Unseen, Visible, Blocked, Regained, Released, Contact, Applying };

struct ClearShotSight {
    const Actor* target = nullptr;
    const Actor* arrow = nullptr;
    u32 copy = 0;
    u32 regainedFrame = 0;
    u32 hitFrame = 0;
    u8 hitHealth = 0;
    s8 room = 0;
    ClearShotPhase phase = ClearShotPhase::Unseen;
} clearShot;

struct ClearShotReward {
    u32 copy = 0;
    s8 room = 0;
} clearShotReward;

constexpr u32 OffbeatWindow = 80;
constexpr u8 OffbeatRecoveryTicks = 4;
struct OffbeatRecovery {
    const Actor* source;
    u32 frame, heldFrame;
    u8 remaining;
    bool holding;
} offbeat;

bool swingCredited = false;
bool chargedSwing = false;
Actor* spinRing = nullptr;
u32 overhungCopy = 0;
u8 overhungTicks = 0;
bool guardArmed = false;
bool guardMagicSpent = false;
bool bowGroundMoving = false;
bool bowStopPending = false;
u32 bowStopFrame;
Actor* quickStepTarget;
u32 quickStepFrame;
u32 guardFrame;
Actor* guarded;
Actor* evaded;
Actor* comboTarget;
u32 counterFrame;
u32 evadeFrame;
u32 comboFrame;
int comboHits = 0;
constexpr u8 HeroGuardBreakTicks = 15;

struct ReturningGuardState {
    const Actor* first = nullptr;
    u32 firstFrame = 0;
    u32 boostFrame = 0;
    u32 shieldCopy = 0;
    s8 nativeShield = PLAYER_SHIELD_NONE;
    int room = -1;
    bool boosted = false;
};
ReturningGuardState returningGuard;

struct NarrowLedgeState {
    const Player* player = nullptr;
    u32 frame = 0;
    u32 copy = 0;
    int room = -1;
};
NarrowLedgeState narrowLedge;

struct PriceOfArmorState {
    const PlayState* play;
    const Player* wearer;
    u32 copy;
    u32 frame;
    int file;
    int scene;
    int room;
    u8 remaining;
    bool slowed;
};
PriceOfArmorState priceOfArmor;

struct CounterweightState {
    u32 copy;
    s8 room;
};
CounterweightState counterweight;

constexpr s16 StormBraceMagicSaved = 4;
struct StormBraceState {
    u32 copy;
    u32 frame;
    s8 room;
    u8 shield;
};
StormBraceState stormBrace;
struct TideguardState {
    const Player* player;
    u32 copy;
    u32 frame;
    s16 scene;
    s8 room;
    u8 shield;
};
TideguardState tideguard{};
struct StormBracePreview {
    u32 copy;
    u32 frame;
    bool reserved;
};
StormBracePreview stormBracePreview;

bool StormBraceLive(PlayState* play, const Player* player) {
    return stormBrace.copy && play && player == GET_PLAYER(play) && gSaveContext.health > 0 &&
           !(player->stateFlags1 & PLAYER_STATE1_DEAD) && player->currentShield == stormBrace.shield &&
           !play->roomCtx.status && !play->transitionTrigger && !play->transitionMode &&
           stormBrace.room == play->roomCtx.curRoom.num && !Tesseract_TrialRunning() &&
           stormBrace.copy == TesseractGear::WornStormBraceCopy();
}

bool CounterweightLive(PlayState* play) {
    const auto* player = play ? GET_PLAYER(play) : nullptr;
    return counterweight.copy && player && gSaveContext.health > 0 &&
        !(player->stateFlags1 & PLAYER_STATE1_DEAD) && !play->roomCtx.status &&
        !play->transitionTrigger && !play->transitionMode && !Tesseract_TrialRunning() &&
        counterweight.room == play->roomCtx.curRoom.num &&
        counterweight.copy == TesseractGear::WornCounterweightCopy();
}

bool NarrowLedgePlayable(PlayState* play, const Player* player) {
    return player && player == GET_PLAYER(play) && gSaveContext.health > 0 &&
           !(player->stateFlags1 & PLAYER_STATE1_DEAD) && !play->roomCtx.status &&
           !play->transitionTrigger && !play->transitionMode && !Player_InCsMode(play) &&
           !Tesseract_TrialRunning();
}

bool TideguardLive(PlayState* play, const Player* player) {
    return tideguard.copy && play && player == tideguard.player && NarrowLedgePlayable(play, player) &&
           play->sceneNum == tideguard.scene && play->roomCtx.curRoom.num == tideguard.room &&
           player->currentShield == tideguard.shield &&
           play->gameplayFrames - tideguard.frame <= TesseractGear::TideguardTicks &&
           TesseractGear::WornTideguardCopy() == tideguard.copy;
}

void PruneNarrowLedge(PlayState* play) {
    if (!narrowLedge.copy) return;
    if (!play || !NarrowLedgePlayable(play, narrowLedge.player) ||
        narrowLedge.room != play->roomCtx.curRoom.num ||
        play->gameplayFrames - narrowLedge.frame > TesseractGear::NarrowLedgeWindow ||
        TesseractGear::WornNarrowLedgeCopy() != narrowLedge.copy) {
        narrowLedge = {};
    }
}

struct DodgeRewardCopies {
    const Player* wearer = nullptr;
    const Actor* attacker = nullptr;
    u32 sword = 0;
    u32 boots = 0;
    u32 moonlit = 0;
    u32 mantle = 0;
    s8 room = -1;
    bool secondThrust = false;
    u32 quietPath = 0;
};

struct DodgeRewardAttempt {
    DodgeRewardCopies target;
    const PlayState* play = nullptr;
    Cylinder16 start{};
    Vec3s origin{};
    TesseractDodgeRewardMotion motion = TESS_DODGE_REWARD_NONE;
    u32 beginFrame = 0;
    u32 registeredFrame = 0;
    u32 checkedFrame = 0;
    s32 bodyIndex = -1;
    s16 health = 0;
    u32 hpSpent = 0;
    bool witnessed = false;
    bool quietPathWitnessed = false;
    bool landed = false;
};
DodgeRewardAttempt dodgeRewardAttempt;
struct EdgeKeeperGrant {
    const Player* wearer;
    u32 sword;
    s8 room;
};
EdgeKeeperGrant edgeKeeper;

struct DodgeRewardTell {
    const PlayState* play = nullptr;
    const Actor* source = nullptr;
    u32 frame = 0;
};
DodgeRewardTell dodgeRewardTell;

bool Hostile(const Actor* actor);

bool DodgeRewardsActive(PlayState* play, const Player* player) {
    return play && player && player == GET_PLAYER(play) && NarrowLedgePlayable(play, player) &&
           Tesseract_FieldActive(play);
}

bool DodgeRewardEquipped() {
    auto& target = dodgeRewardAttempt.target;
    if (target.sword && target.sword != TesseractGear::WornEdgeKeeperCopy()) target.sword = 0;
    if (target.boots && target.boots != TesseractGear::WornForecasterCopy()) target.boots = 0;
    if (target.moonlit && target.moonlit != TesseractGear::WornMoonlitRecoveryCopy()) target.moonlit = 0;
    if (target.mantle && target.mantle != TesseractGear::WornDuellingMantleCopy()) target.mantle = 0;
    if (target.quietPath && target.quietPath != TesseractGear::WornQuietPathCopy()) target.quietPath = 0;
    return target.sword || target.boots || target.moonlit || target.mantle || target.secondThrust || target.quietPath;
}

bool EdgeKeeperReady(PlayState* play) {
    if (!edgeKeeper.sword) return false;
    const auto* player = play ? GET_PLAYER(play) : nullptr;
    if (!DodgeRewardsActive(play, player) || edgeKeeper.wearer != player || edgeKeeper.room != play->roomCtx.curRoom.num ||
        edgeKeeper.sword != TesseractGear::WornEdgeKeeperCopy()) {
        edgeKeeper = {};
    }
    return edgeKeeper.sword != 0;
}

bool EdgeKeeperSword(PlayState* play, const Collider& receiver, const ColliderInfo& hit) {
    const auto& player = *GET_PLAYER(play);
    if (player.heldItemAction < PLAYER_IA_SWORD_MASTER || player.heldItemAction > PLAYER_IA_SWORD_BIGGORON ||
        (player.stateFlags1 & (PLAYER_STATE1_DAMAGED | PLAYER_STATE1_INPUT_DISABLED)) ||
        !receiver.actor || !receiver.actor->update ||
        !(receiver.actor->flags & ACTOR_FLAG_HOSTILE) ||
        (receiver.actor->category != ACTORCAT_ENEMY && receiver.actor->category != ACTORCAT_BOSS) ||
        receiver.ac != &player.actor || (receiver.acFlags & (AC_HARD | AC_BOUNCED)) ||
        (hit.bumperFlags & BUMP_NO_DAMAGE)) return false;
    return true;
}

struct FocusedPivot {
    u32 copy;
    u32 frame;
    s16 yaw;
    s8 room;
    bool swinging;
    bool contact;
    bool bonus;
};
FocusedPivot pivot{};
bool pivotCrouched;
// Player movement can finish and chain before an enemy applies this frame's damage.
u32 pendingPivotCopy;

bool PivotLive(PlayState* play, const Player* player) {
    return play && pivot.copy && pivot.room == play->roomCtx.curRoom.num && NarrowLedgePlayable(play, player) &&
           !(player->stateFlags1 & (PLAYER_STATE1_DAMAGED | PLAYER_STATE1_INPUT_DISABLED)) &&
           pivot.copy == TesseractGear::WornFocusedPivotCopy() && play->gameplayFrames - pivot.frame <= 80;
}

struct EdgeSwordReceiver {
    const Collider* receiver;
    const ColliderInfo* hit;
};
EdgeSwordReceiver edgeSwords[2]{};
u32 edgeSwordFrame;
u32 edgeSwordCopy;

bool CapturedEdgeSword(PlayState* play, const Collider* receiver, const ColliderInfo* info) {
    if (!EdgeKeeperReady(play) || edgeSwordCopy != edgeKeeper.sword || edgeSwordFrame != play->gameplayFrames) {
        return false;
    }
    for (const auto& sword : edgeSwords) {
        if (sword.receiver == receiver && sword.hit == info) return true;
    }
    return false;
}

bool RewardDodgeClear(const Player& player) {
    return !(player.stateFlags1 & (PLAYER_STATE1_DAMAGED | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_INPUT_DISABLED)) &&
           !(player.stateFlags2 & (PLAYER_STATE2_GRABBED_BY_ENEMY | PLAYER_STATE2_PAUSE_MOST_UPDATING |
                                   PLAYER_STATE2_FROZEN)) &&
           !(player.actor.bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_CEILING | BGCHECKFLAG_WATER | BGCHECKFLAG_CRUSHED)) && !player.actor.parent;
}

bool RewardDodgeLive(PlayState* play, Player* player) {
    const auto& target = dodgeRewardAttempt.target;
    return DodgeRewardEquipped() && dodgeRewardAttempt.play == play && target.wearer == player &&
           DodgeRewardsActive(play, player) &&
           target.room == play->roomCtx.curRoom.num && player->focusActor == target.attacker &&
           player->autoLockOnActor != target.attacker && player->zTargetActiveTimer >= 5 &&
           Player_CheckHostileLockOn(player) && Hostile(target.attacker) &&
           (target.attacker->room < 0 || target.attacker->room == target.room) &&
           RewardDodgeClear(*player) && dodgeRewardAttempt.health == gSaveContext.health &&
           dodgeRewardAttempt.hpSpent == gSaveContext.ship.tesseract.fighters[0].hpSpent;
}

bool RewardDodgeBodyValid(const Player& player) {
    const auto& body = player.cylinder.dim;
    if (body.radius <= 0) return false;
    // During a backflip the head and feet can cross at the same integer height.
    // Only an airborne flip with a previously recorded upright start can pass through that pose.
    return body.height > 0 ||
           (body.height == 0 && dodgeRewardAttempt.motion == TESS_DODGE_REWARD_BACKFLIP &&
            dodgeRewardAttempt.start.height > 0 && (player.stateFlags2 & PLAYER_STATE2_HOPPING) &&
            !(player.actor.bgCheckFlags & BGCHECKFLAG_GROUND));
}

bool RewardDodgeBodyRegistered(PlayState* play, const CollisionCheckContext* ctx) {
    if (!DodgeRewardEquipped() || dodgeRewardAttempt.play != play || ctx != &play->colChkCtx) return false;
    const auto* player = GET_PLAYER(play);
    return player && dodgeRewardAttempt.target.wearer == player && dodgeRewardAttempt.bodyIndex >= 0 &&
           dodgeRewardAttempt.bodyIndex < ctx->colACCount && play->gameplayFrames - dodgeRewardAttempt.registeredFrame == 1u &&
           ctx->colAC[dodgeRewardAttempt.bodyIndex] == &player->cylinder.base &&
           (player->cylinder.base.acFlags & (AC_ON | AC_TYPE_ENEMY | AC_HARD | AC_NO_DAMAGE)) ==
               (AC_ON | AC_TYPE_ENEMY) &&
           (player->cylinder.info.bumperFlags & (BUMP_ON | BUMP_NO_DAMAGE)) == BUMP_ON &&
           RewardDodgeBodyValid(*player);
}

bool DodgeRewardBodyOrShieldContact(const Player& player) {
    return ((player.cylinder.base.acFlags | player.shieldQuad.base.acFlags) & (AC_HIT | AC_BOUNCED)) ||
           ((player.cylinder.info.bumperFlags | player.shieldQuad.info.bumperFlags) & BUMP_HIT) ||
           player.actor.colChkInfo.damage;
}

bool Hostile(const Actor* actor) {
    return actor && actor->update && actor->colChkInfo.health && (actor->flags & ACTOR_FLAG_HOSTILE) &&
           (actor->category == ACTORCAT_ENEMY || actor->category == ACTORCAT_BOSS);
}

struct DuellingMantleGrant {
    const Player* wearer = nullptr;
    const Actor* attacker = nullptr;
    u32 copy = 0;
    s8 room = -1;
};
DuellingMantleGrant duellingMantle;

struct QuietPathGrant {
    const PlayState* play;
    const Player* wearer;
    u32 copy;
    u32 frame;
    u32 cycle;
    s32 file;
    s16 scene;
    s8 room;
};
QuietPathGrant quietPathGrant{};

void PruneQuietPath(PlayState* play, const Player* player) {
    if (quietPathGrant.copy &&
        (!DodgeRewardsActive(play, player) || quietPathGrant.play != play || quietPathGrant.wearer != player ||
         quietPathGrant.scene != play->sceneNum || quietPathGrant.room != play->roomCtx.curRoom.num ||
         quietPathGrant.file != gSaveContext.fileNum || quietPathGrant.cycle != gSaveContext.ship.tesseract.cycle ||
         play->gameplayFrames - quietPathGrant.frame > TesseractGear::QuietPathTicks ||
         TesseractGear::WornQuietPathCopy() != quietPathGrant.copy)) {
        quietPathGrant = {};
    }
}

struct DodgeDamageHit {
    const PlayState* play = nullptr;
    const Collider* attack = nullptr;
    const ColliderInfo* element = nullptr;
    u32 frame = 0;
    u8 damage = 0;
};
DodgeDamageHit dodgeDamageHit;

bool NativeDodgeDamageContact(const Player& player, const Collider& body, const ColliderInfo& hit) {
    const auto* attack = hit.acHit;
    const auto* element = hit.acHitInfo;
    return &body == &player.cylinder.base && &hit == &player.cylinder.info &&
           (body.acFlags & (AC_HIT | AC_BOUNCED | AC_HARD | AC_NO_DAMAGE)) == AC_HIT &&
           (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
           attack && attack->actor && element &&
           (attack->atFlags & (AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED)) == (AT_TYPE_ENEMY | AT_HIT) &&
           attack->actor == body.ac && attack->at == &player.actor &&
           (element->toucherFlags & TOUCH_HIT) && element->atHit == &body && element->atHitInfo == &hit;
}

void ResetDuellingMantle() {
    duellingMantle = {};
}

void PruneDuellingMantle(PlayState* play) {
    const auto* player = play ? GET_PLAYER(play) : nullptr;
    if (duellingMantle.copy && (!play || !NarrowLedgePlayable(play, player) || player != duellingMantle.wearer ||
        duellingMantle.room != play->roomCtx.curRoom.num || !Hostile(duellingMantle.attacker) ||
        (duellingMantle.attacker->room >= 0 && duellingMantle.attacker->room != duellingMantle.room) ||
        TesseractGear::WornDuellingMantleCopy() != duellingMantle.copy)) {
        ResetDuellingMantle();
    }
}

bool TideguardWetContact(PlayState* play, const Collider& attack, const ColliderInfo& element) {
    const auto* enemy = attack.actor;
    if (!Hostile(enemy) || enemy->init || (enemy->room >= 0 && enemy->room != play->roomCtx.curRoom.num)) {
        return false;
    }
    if (enemy->id == ACTOR_BOSS_MO) {
        if (play->sceneNum != SCENE_WATER_TEMPLE_BOSS) return false;
        const auto& morpha = *reinterpret_cast<const BossMo*>(enemy);
        // The native core carries water and sheds droplets even on dry platforms.
        return enemy->params != BOSSMO_TENTACLE && morpha.drawActor &&
               &attack == &morpha.coreCollider.base && &element == &morpha.coreCollider.info;
    }
    return (enemy->bgCheckFlags & BGCHECKFLAG_WATER) || Tesseract_CreatureAffix(enemy) == TESS_CREATURE_DRENCHED;
}

void RecordTideguardBlock(PlayState* play, const Player& player, const ColliderInfo& shield) {
    if (!play || player.currentShield == PLAYER_SHIELD_NONE) return;
    const u32 copy = TesseractGear::WornTideguardCopy();
    if (!copy || !NarrowLedgePlayable(play, &player) || TideguardLive(play, &player)) return;
    const auto& receiver = player.shieldQuad.base;
    const auto* attack = shield.acHit;
    const auto* element = shield.acHitInfo;
    // The caller has already seen Link's actual shield recoil. Bind the exact reciprocal contact.
    if (receiver.actor != &player.actor || &shield != &player.shieldQuad.info ||
        (receiver.acFlags & (AC_ON | AC_HIT | AC_HARD | AC_BOUNCED | AC_NO_DAMAGE)) !=
            (AC_ON | AC_HIT | AC_HARD | AC_BOUNCED) ||
        (shield.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !attack || !element || receiver.ac != attack->actor ||
        (attack->atFlags & (AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED)) != (AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED) ||
        attack->at != &player.actor || element->atHit != &receiver || element->atHitInfo != &shield ||
        !(element->toucherFlags & TOUCH_HIT) || element->toucher.damage <= shield.bumper.defense ||
        !TideguardWetContact(play, *attack, *element)) return;
    tideguard = { &player, copy, play->gameplayFrames, play->sceneNum, play->roomCtx.curRoom.num,
                  static_cast<u8>(player.currentShield) };
}

int TideguardResistance(PlayState* play, const Actor& source, const Collider* attack) {
    if (!attack || source.id != ACTOR_BOSS_MO || attack->actor != &source ||
        (attack->atFlags & (AT_TYPE_ENEMY | AT_BOUNCED)) != AT_TYPE_ENEMY ||
        !play || play->sceneNum != SCENE_WATER_TEMPLE_BOSS || !Hostile(&source) || source.init ||
        (source.room >= 0 && source.room != play->roomCtx.curRoom.num) ||
        !TideguardLive(play, GET_PLAYER(play)) || play->gameplayFrames == tideguard.frame) return 0;

    const auto& morpha = reinterpret_cast<const BossMo&>(source);
    const bool waterContact = source.params == BOSSMO_TENTACLE ? attack == &morpha.tentCollider.base
                                                               : morpha.drawActor && attack == &morpha.coreCollider.base;
    return waterContact ? TesseractGear::TideguardWaterResistance : 0;
}

struct BreachwornGrant {
    const PlayState* play;
    const Player* wearer;
    u32 copy;
    u32 frame;
    u32 cycle;
    s32 file;
    s16 scene;
    s8 room;
    bool pending;
};
BreachwornGrant breachworn{};

bool BreachwornLive(PlayState* play) {
    if (!breachworn.copy) return false;
    const auto* player = play ? GET_PLAYER(play) : nullptr;
    if (!player || play != gPlayState || play != breachworn.play || player != breachworn.wearer ||
        !gSaveContext.health || (player->stateFlags1 & PLAYER_STATE1_DEAD) || Tesseract_TrialRunning() ||
        play->roomCtx.status || play->transitionTrigger || play->transitionMode ||
        play->sceneNum != breachworn.scene || play->roomCtx.curRoom.num != breachworn.room ||
        gSaveContext.ship.tesseract.cycle != breachworn.cycle || gSaveContext.fileNum != breachworn.file ||
        TesseractGear::WornBreachwornCopy() != breachworn.copy) {
        breachworn = {};
        return false;
    }

    if (breachworn.pending) {
        if (play->gameplayFrames == breachworn.frame || Message_GetState(&play->msgCtx) != TEXT_STATE_NONE) return false;
        breachworn.frame = play->gameplayFrames;
        breachworn.pending = false;
    }
    if (play->gameplayFrames - breachworn.frame < TesseractGear::BreachwornTicks) return true;
    breachworn = {};
    return false;
}

bool BreachwornContact(PlayState* play, const Player& player, const Collider& body, const ColliderInfo& hit) {
    if (!breachworn.copy || &body != &player.cylinder.base || &hit != &player.cylinder.info ||
        (body.acFlags & (AC_HIT | AC_BOUNCED | AC_HARD | AC_NO_DAMAGE)) != AC_HIT ||
        (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return false;

    const auto* attack = hit.acHit;
    const auto* element = hit.acHitInfo;
    const auto* threat = attack ? attack->actor : nullptr;
    if (!threat || threat->init || !threat->update || (threat->room >= 0 && threat->room != play->roomCtx.curRoom.num) ||
        body.ac != threat || attack->at != &player.actor || !element ||
        (attack->atFlags & (AT_TYPE_ALL | AT_HIT | AT_BOUNCED)) != (AT_TYPE_ENEMY | AT_HIT) ||
        !(element->toucherFlags & TOUCH_HIT) || element->atHit != &body || element->atHitInfo != &hit) return false;

    const u8 type = TesseractGear::IncomingAffinity(*threat, element->toucher.effect);
    return (type == TESS_AFFINITY_FIRE || type == TESS_AFFINITY_ICE || type == TESS_AFFINITY_MAGIC) &&
           !Tesseract_CreatureHoardedFire(attack) && !Tesseract_CreatureMixedSlash(play, attack, &player.actor) &&
           BreachwornLive(play);
}

// Both prefixes use the stock shield recoil and this reciprocal named claw receipt.
void RecordHeavyNamedGuard(PlayState* play, Player& player, const ColliderInfo& shield) {
    const u32 hammerCopy = TesseractGear::WornCounterweightCopy();
    const u32 shieldCopy = TesseractGear::WornStormBraceCopy();
    if ((!hammerCopy && !shieldCopy) || !Tesseract_FieldActive(play) ||
        !(player.actor.bgCheckFlags & BGCHECKFLAG_GROUND)) return;

    const auto* attack = shield.acHit;
    const auto* contact = shield.acHitInfo;
    const auto* enemy = attack->actor;
    if (enemy->id != ACTOR_EN_WF || !Hostile(enemy) || enemy->room != play->roomCtx.curRoom.num ||
        contact->toucher.effect != HIT_SPECIAL_EFFECT_KNOCKBACK ||
        (attack->atFlags & (AT_HIT | AT_BOUNCED)) != (AT_HIT | AT_BOUNCED) ||
        attack->at != &player.actor || contact->atHit != &player.shieldQuad.base ||
        contact->atHitInfo != &shield || !(contact->toucherFlags & TOUCH_HIT)) return;

    const auto& wolf = *reinterpret_cast<const EnWf*>(enemy);
    if (attack != &wolf.colliderSpheres.base ||
        (contact != &wolf.colliderSpheresElements[0].info && contact != &wolf.colliderSpheresElements[1].info)) return;

    const auto affix = Tesseract_CreatureAffix(enemy);
    if (hammerCopy && affix == TESS_CREATURE_HULKING) {
        counterweight = { hammerCopy, play->roomCtx.curRoom.num };
    }
    if (shieldCopy && affix != TESS_CREATURE_ORDINARY && !StormBraceLive(play, &player)) {
        stormBrace = { shieldCopy, play->gameplayFrames, play->roomCtx.curRoom.num, static_cast<u8>(player.currentShield) };
    }
}

void PruneReturningGuard(PlayState* play) {
    if (!returningGuard.shieldCopy) return;
    const auto* player = play ? GET_PLAYER(play) : nullptr;
    if (!player || gSaveContext.health <= 0 || (player->stateFlags1 & PLAYER_STATE1_DEAD) ||
        player->currentShield != returningGuard.nativeShield || play->roomCtx.curRoom.num != returningGuard.room ||
        play->roomCtx.status || play->transitionTrigger || play->transitionMode || Play_InCsMode(play) ||
        Tesseract_TrialRunning() || TesseractGear::WornReturningGuardCopy() != returningGuard.shieldCopy) {
        returningGuard = {};
        return;
    }
    const u32 frame = play->gameplayFrames;
    if (returningGuard.boosted) {
        if (frame - returningGuard.boostFrame > TesseractGear::ReturningGuardBoostTicks) returningGuard = {};
    } else if (frame - returningGuard.firstFrame > TesseractGear::ReturningGuardPairTicks) {
        returningGuard = {};
    }
}

void ApplyReturningGuard(PlayState* play, Player& player, const Actor& source) {
    PruneReturningGuard(play);
    if (!Tesseract_FieldActive(play)) return;
    const u32 frame = play->gameplayFrames;
    if (returningGuard.boosted) {
        if (frame != returningGuard.boostFrame && !Player_IsChildWithHylianShield(&player) &&
            player.linearVelocity < 0.0f) {
            player.linearVelocity *= 1.0f - 0.01f * TesseractGear::ReturningGuardRecoilReduction;
        }
        return;
    }
    if (!Hostile(&source) || (source.room >= 0 && source.room != play->roomCtx.curRoom.num)) return;
    if (returningGuard.shieldCopy) {
        if (&source == returningGuard.first) {
            returningGuard.firstFrame = frame;
            return;
        }
        returningGuard.first = nullptr;
        returningGuard.boostFrame = frame;
        returningGuard.boosted = true;
        return;
    }
    if (const u32 copy = TesseractGear::WornReturningGuardCopy(); copy) {
        returningGuard = { &source, frame, 0, copy, player.currentShield, play->roomCtx.curRoom.num };
    }
}

bool SkysplitAirborne(PlayState* play, const EnTest& stalfos) {
    const auto& actor = stalfos.actor;
    return Tesseract_FieldActive(play) && actor.room == play->roomCtx.curRoom.num &&
           stalfos.actionFunc == EnTest_Jumpslash &&
           !(actor.bgCheckFlags & BGCHECKFLAG_GROUND) && actor.floorPoly &&
           actor.floorBgId <= BGCHECK_SCENE && actor.floorHeight > BGCHECK_Y_MIN &&
           actor.world.pos.y > actor.floorHeight;
}

bool OpeningHitDealsDamage(const Collider& receiver, const ColliderInfo& hit, bool clean) {
    if (!(receiver.acFlags & AC_HIT) || (receiver.acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
        !(hit.bumperFlags & BUMP_HIT) || (hit.bumperFlags & BUMP_NO_DAMAGE)) return false;

    const Actor& target = *receiver.actor;
    switch (target.id) {
        case ACTOR_EN_TEST: {
            const auto& stalfos = reinterpret_cast<const EnTest&>(target);
            const u32 flags = hit.acHitInfo->toucher.dmgFlags;
            // Native Stalfos ignores seeds and won't take another freezing hit while stunned.
            const bool repeatsStun = stalfos.unk_7C8 == 0xB && (flags & (DMG_ARROW_ICE | DMG_ARROW_LIGHT));
            return &receiver == &stalfos.bodyCollider.base && !(flags & (DMG_SLINGSHOT | DMG_MAGIC_FIRE)) &&
                   !repeatsStun;
        }
        case ACTOR_EN_TITE: {
            const auto& tektite = reinterpret_cast<const EnTite&>(target);
            return &hit == &tektite.colliderItem.info && Tesseract_TektiteBodyTakesDamage(&receiver);
        }
        case ACTOR_EN_WF: {
            const auto& wolfos = reinterpret_cast<const EnWf&>(target);
            return &receiver == &wolfos.colliderCylinderBody.base || &receiver == &wolfos.colliderCylinderTail.base;
        }
        case ACTOR_EN_IK: {
            const auto& knuckle = reinterpret_cast<const EnIk&>(target);
            const u8 reaction = target.colChkInfo.damageEffect;
            // Native armored Knuckles reject the projectile reaction until their armor breaks.
            return &receiver == &knuckle.bodyCollider.base && knuckle.unk_2F8 != 2 && knuckle.unk_2F8 != 3 &&
                   reaction != 0 && reaction != 0xD && (reaction != 0xE || knuckle.armorStatusFlag);
        }
        default:
            return clean;
    }
}

bool FieldBow(const PlayState* play, const Player* player, const Actor* arrow) {
    return arrow && arrow->id == ACTOR_EN_ARROW && arrow->params >= ARROW_NORMAL && arrow->params <= ARROW_LIGHT &&
           !(player->stateFlags1 & PLAYER_STATE1_ON_HORSE) && gSaveContext.minigameState == 0 &&
           play->shootingGalleryStatus == 0;
}

bool ClearShotScope(PlayState* play) {
    return Tesseract_FieldActive(play) && !Tesseract_TrialRunning() && gSaveContext.health &&
           gSaveContext.minigameState == 0 && play->shootingGalleryStatus == 0;
}

bool ClearShotTarget(PlayState* play, const Actor* target) {
    return Hostile(target) && (target->room < 0 || target->room == play->roomCtx.curRoom.num);
}

bool ClearShotVisible(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

void RestoreClearShotMana() {
    if (!clearShotReward.copy) return;
    switch (gSaveContext.magicState) {
        case MAGIC_STATE_CONSUME_SETUP:
        case MAGIC_STATE_CONSUME:
        case MAGIC_STATE_METER_FLASH_2:
        case MAGIC_STATE_METER_FLASH_3:
            // Wait for the native charge to reach its original target.
            return;
    }
    clearShotReward = {};
    TesseractFighterSheet sheet{};
    if (gSaveContext.isMagicAcquired && Tesseract_GetFighterSheet(TESS_RECRUIT_NONE, &sheet) &&
        sheet.currentMana < sheet.mana) {
        const int amount = std::min<int>(TesseractGear::ClearShotRefund, sheet.mana - sheet.currentMana);
        Tesseract_RestoreMana(TESS_RECRUIT_NONE, amount);
    }
}

void UpdateClearShot(PlayState* play) {
    const u32 copy = TesseractGear::WornClearShotCopy();
    if (!copy || !ClearShotScope(play)) {
        clearShot = {};
        clearShotReward = {};
        return;
    }
    const s8 room = play->roomCtx.curRoom.num;
    if (clearShotReward.copy != copy || clearShotReward.room != room) clearShotReward = {};
    RestoreClearShotMana();
    if (clearShot.copy != copy || clearShot.room != room || !ClearShotTarget(play, clearShot.target) ||
        (clearShot.phase >= ClearShotPhase::Regained &&
         play->gameplayFrames - clearShot.regainedFrame > TesseractGear::ClearShotTicks)) {
        clearShot = {};
    }
    if (clearShot.phase >= ClearShotPhase::Released) return;

    auto* player = GET_PLAYER(play);
    Actor* lock = Player_CheckHostileLockOn(player) ? player->focusActor : nullptr;
    const Actor* target = lock ? lock : clearShot.target;
    if (!ClearShotTarget(play, target)) {
        clearShot = {};
        return;
    }
    if (target != clearShot.target) clearShot = { .target = target, .copy = copy, .room = room };
    const bool visible = ClearShotVisible(play, player->actor.focus.pos, target->focus.pos);
    if (!visible) {
        if (clearShot.phase != ClearShotPhase::Unseen) clearShot.phase = ClearShotPhase::Blocked;
    } else if (clearShot.phase == ClearShotPhase::Blocked) {
        clearShot.phase = ClearShotPhase::Regained;
        clearShot.regainedFrame = play->gameplayFrames;
    } else if (lock && clearShot.phase == ClearShotPhase::Unseen) {
        clearShot.phase = ClearShotPhase::Visible;
    } else if (!lock && clearShot.phase == ClearShotPhase::Visible) {
        clearShot = {};
    }
}

bool BowStationary(const Player& player) {
    const auto& actor = player.actor;
    return (actor.bgCheckFlags & BGCHECKFLAG_GROUND) && !(player.stateFlags1 & PLAYER_STATE1_IN_WATER) &&
           std::abs(player.linearVelocity) <= 0.1f && std::abs(player.pushedSpeed) <= 0.1f &&
           std::abs(actor.world.pos.x - actor.prevPos.x) <= 0.1f &&
           std::abs(actor.world.pos.z - actor.prevPos.z) <= 0.1f;
}

void Forget(void* ptr) {
    Actor* actor = static_cast<Actor*>(ptr);
    if (spinRing == actor) spinRing = nullptr;
    contacts.erase(actor);
    projectiles.erase(actor);
    if (clearShot.target == actor || clearShot.arrow == actor) clearShot = {};
    if (offbeat.source == actor) offbeat = {};
    for (auto it = contacts.begin(); it != contacts.end();) {
        if (it->second.source == actor) {
            it = contacts.erase(it);
        } else {
            ++it;
        }
    }
    if (guarded == actor)
        guarded = nullptr;
    // Preserve the recent block even if its owner dies. A reused address is a new enemy.
    if (returningGuard.first == actor) returningGuard.first = nullptr;
    if (evaded == actor)
        evaded = nullptr;
    if (dodgeRewardTell.source == actor) dodgeRewardTell = {};
    if (dodgeRewardAttempt.target.attacker == actor) dodgeRewardAttempt = {};
    if (duellingMantle.attacker == actor || (duellingMantle.wearer && &duellingMantle.wearer->actor == actor)) {
        ResetDuellingMantle();
    }
    if (comboTarget == actor)
        comboTarget = nullptr;
    if (quickStepTarget == actor)
        quickStepTarget = nullptr;
}

void Reset() {
    offbeat = {};
    contacts.clear();
    projectiles.clear();
    clearShot = {};
    clearShotReward = {};
    guarded = evaded = comboTarget = nullptr;
    quickStepTarget = nullptr;
    swingCredited = chargedSwing = guardArmed = false;
    spinRing = nullptr;
    overhungCopy = 0;
    guardMagicSpent = bowGroundMoving = bowStopPending = false;
    comboHits = 0;
    returningGuard = {};
    narrowLedge = {};
    priceOfArmor = {};
    counterweight = {};
    stormBrace = {};
    pivot = {};
    tideguard = {};
    pendingPivotCopy = 0;
    pivotCrouched = false;
    stormBracePreview = {};
    breachworn = {};
    Tesseract_ClearDodgeRewards(0);
}

void RegisterHero() {
    auto* hooks = GameInteractor::Instance;
    hooks->RegisterGameHook<GameInteractor::OnPlayDestroy>(Reset);
    hooks->RegisterGameHook<GameInteractor::OnSceneInit>([](s16) { Reset(); });
    hooks->RegisterGameHook<GameInteractor::OnActorDestroy>(Forget);
    hooks->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        UpdateClearShot(gPlayState);
        PruneReturningGuard(gPlayState);
        PruneNarrowLedge(gPlayState);
        if (counterweight.copy && !CounterweightLive(gPlayState)) counterweight = {};
        const auto* player = gPlayState ? GET_PLAYER(gPlayState) : nullptr;
        if (stormBrace.copy && !StormBraceLive(gPlayState, player)) stormBrace = {};
        if (tideguard.copy && !TideguardLive(gPlayState, player)) tideguard = {};
        if (pivot.copy && !PivotLive(gPlayState, player)) pivot = {};
        EdgeKeeperReady(gPlayState);
        PruneDuellingMantle(gPlayState);
        PruneQuietPath(gPlayState, player);
        BreachwornLive(gPlayState);
        if (dodgeRewardAttempt.target.wearer &&
            (!gPlayState || !RewardDodgeLive(gPlayState, GET_PLAYER(gPlayState)) ||
             gPlayState->gameplayFrames - dodgeRewardAttempt.registeredFrame > 1u)) dodgeRewardAttempt = {};
    });
}
static RegisterShipInitFunc registerHero(RegisterHero);
} // namespace

extern "C" bool Tesseract_TektiteBodyTakesDamage(const Collider* receiver) {
    if (!receiver || !receiver->actor || receiver->actor->id != ACTOR_EN_TITE) return false;
    const Actor& target = *receiver->actor;
    const auto& tektite = reinterpret_cast<const EnTite&>(target);
    // Native EnTiteAction values are private to z_en_tite.c.
    constexpr u8 idleAction = 0x6;
    constexpr u8 stunnedAction = 0x7;
    const u8 effect = target.colChkInfo.damageEffect;
    if (receiver != &tektite.collider.base || tektite.action < idleAction || effect == 0xE) return false;
    if (effect == 1 || effect == 0xF) return tektite.action != stunnedAction;
    // Actor_UpdateAll decrements the native red filter before EnTite checks damage.
    return target.colorFilterTimer <= 1 || !(target.colorFilterParams & 0x4000);
}

void TesseractGear::ClearFocusedPivot() {
    pivot = {};
    pendingPivotCopy = 0;
}

extern "C" void Tesseract_HeroBeginCrouchStab(PlayState* play, Player* player) {
    if (player != GET_PLAYER(play)) return;
    if (pivot.swinging) pivot = {};
    pivotCrouched = true;
}

// Only an active quad admitted to the collision pass can start a thrust.
extern "C" void Tesseract_HeroThrustRegistered(PlayState* play, const Collider* attack) {
    const auto* player = GET_PLAYER(play);
    if (pivot.swinging || !player || player->meleeWeaponAnimation < PLAYER_MWA_STAB_1H ||
        player->meleeWeaponAnimation > PLAYER_MWA_STAB_COMBO_2H ||
        player->heldItemAction < PLAYER_IA_SWORD_MASTER || player->heldItemAction > PLAYER_IA_SWORD_BIGGORON ||
        (attack != &player->meleeWeaponQuads[0].base && attack != &player->meleeWeaponQuads[1].base) ||
        !(attack->atFlags & AT_TYPE_PLAYER) || !NarrowLedgePlayable(play, player)) return;
    const auto copy = TesseractGear::WornFocusedPivotCopy();
    if (!copy) return;
    const s16 heading = pivotCrouched ? player->yaw : player->actor.shape.rot.y;
    const s16 delta = static_cast<s16>(heading - pivot.yaw);
    const bool turned = PivotLive(play, player) && std::abs(static_cast<int>(delta)) >= 0x2000;
    pivot = { copy, play->gameplayFrames, heading, play->roomCtx.curRoom.num, true, false, turned };
}

extern "C" void Tesseract_HeroThrustRecoil(PlayState* play, Player* player) {
    if (pivot.swinging && player == GET_PLAYER(play)) pivot.contact = true;
}

extern "C" void Tesseract_HeroFinishSwing(PlayState* play, Player* player) {
    if (!pivot.swinging || player != GET_PLAYER(play)) return;
    if (!PivotLive(play, player) || pivot.contact) {
        pivot = {};
        return;
    }
    pivot.frame = play->gameplayFrames;
    pivot.swinging = pivot.bonus = false;
}

extern "C" bool Tesseract_HeroMarkOffbeat(PlayState* play, const Actor* source) {
    if (!Tesseract_OffbeatOwnerActive(play, source)) return false;
    if (offbeat.source && (offbeat.holding || play->gameplayFrames - offbeat.frame <= OffbeatWindow)) {
        return false;
    }
    offbeat = { .source = source, .frame = play->gameplayFrames };
    return true;
}

extern "C" TesseractOffbeatRecovery Tesseract_HeroOffbeatRecovery(PlayState* play, Player* player) {
    if (player != GET_PLAYER(play) || !offbeat.source) return TESS_OFFBEAT_NORMAL;
    const u32 frame = play->gameplayFrames;
    const s32 motion = player->meleeWeaponAnimation;
    const bool basic = motion <= PLAYER_MWA_STAB_COMBO_2H ||
                       motion == PLAYER_MWA_BACKSLASH_RIGHT || motion == PLAYER_MWA_BACKSLASH_LEFT;
    const bool valid = Tesseract_OffbeatOwnerActive(play, offbeat.source) && gSaveContext.health > 0 &&
                       player->skelAnime.curFrame == player->skelAnime.endFrame &&
                       (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && basic &&
                       player->heldItemAction >= PLAYER_IA_SWORD_MASTER &&
                       player->heldItemAction <= PLAYER_IA_SWORD_BIGGORON;
    if (!offbeat.holding) {
        if (frame - offbeat.frame > OffbeatWindow || !Tesseract_OffbeatOwnerActive(play, offbeat.source)) {
            offbeat = {};
            return TESS_OFFBEAT_NORMAL;
        }
        if (!valid) return TESS_OFFBEAT_NORMAL;
        offbeat.holding = true;
        offbeat.remaining = OffbeatRecoveryTicks;
    } else if (valid && frame == offbeat.heldFrame) {
        return TESS_OFFBEAT_HOLD;
    } else if (!valid || frame - offbeat.heldFrame != 1 || !offbeat.remaining) {
        offbeat = {};
        return TESS_OFFBEAT_RESUME;
    }
    --offbeat.remaining;
    offbeat.heldFrame = frame;
    return TESS_OFFBEAT_HOLD;
}

extern "C" void Tesseract_HeroInterruptOffbeatRecovery(void) {
    if (offbeat.holding) offbeat = {};
}

extern "C" void Tesseract_HeroBeginSwing(PlayState* play, Player* player) {
    if (player == GET_PLAYER(play)) {
        Tesseract_HeroInterruptOffbeatRecovery();
        swingCredited = chargedSwing = false;
        pivotCrouched = false;
        if (pivot.swinging) pivot = {}; // Interrupted thrusts never count as misses.
        overhungCopy = 0;
    }
}

extern "C" void Tesseract_HeroChargeReleased(PlayState* play, Player* player) {
    if (player != GET_PLAYER(play)) return;
    chargedSwing = player->unk_858 > 0.15f;
    if (chargedSwing && player->heldItemAction >= PLAYER_IA_SWORD_MASTER &&
        player->heldItemAction <= PLAYER_IA_SWORD_BIGGORON && !Tesseract_TrialRunning()) {
        overhungCopy = TesseractGear::WornOverhungCopy();
        overhungTicks = TesseractGear::OverhungTicks;
    }
}

extern "C" void Tesseract_HeroSpinCreated(Actor* spin) {
    spinRing = spin;
}

extern "C" void Tesseract_HeroSpinContact(PlayState* play, const Collider* attack, const Actor* target) {
    if (pivot.swinging && (attack == &GET_PLAYER(play)->meleeWeaponQuads[0].base ||
                           attack == &GET_PLAYER(play)->meleeWeaponQuads[1].base)) pivot.contact = true;
    if (!overhungCopy || !Hostile(target)) return;
    const auto* player = GET_PLAYER(play);
    // A blocked spin still connected. The charged ring can also reach beyond both blade quads.
    if (attack == &player->meleeWeaponQuads[0].base || attack == &player->meleeWeaponQuads[1].base ||
        (spinRing && attack->actor == spinRing)) overhungCopy = 0;
}

extern "C" TesseractSpinRecovery Tesseract_HeroSpinRecovery(PlayState* play, Player* player) {
    if (!overhungCopy || player != GET_PLAYER(play)) return TESS_SPIN_NORMAL;
    if (!chargedSwing || player->meleeWeaponAnimation < PLAYER_MWA_SPIN_ATTACK_1H ||
        !NarrowLedgePlayable(play, player) || overhungCopy != TesseractGear::WornOverhungCopy()) {
        overhungCopy = 0;
        return TESS_SPIN_NORMAL;
    }
    // A short spin can enter its return animation before the last ring collision.
    // Let that animation run normally until the outcome is known.
    if (spinRing && spinRing->update && reinterpret_cast<EnMThunder*>(spinRing)->spinAttackTimer > 1.0f / 16.0f) {
        return TESS_SPIN_NORMAL;
    }
    if (overhungTicks) {
        --overhungTicks;
        return TESS_SPIN_HOLD;
    }
    overhungCopy = 0;
    return TESS_SPIN_RESUME;
}

extern "C" void Tesseract_HeroNockArrow(PlayState* play, Player* player) {
    Actor* arrow = player->heldActor;
    if (arrow && arrow->id == ACTOR_EN_ARROW) {
        auto& shot = projectiles[arrow] = { arrow->world.pos, false };
        shot.leadNocked = player == GET_PLAYER(play) && arrow->parent == &player->actor;
        if (FieldBow(play, player, arrow)) {
            shot.runnersDraw = bowStopPending && play->gameplayFrames - bowStopFrame <= 10 &&
                BowStationary(*player) && EquippedUncommonPrefix(0, UncommonPrefix::Runners);
            bowStopPending = false;
        }
    }
}

constexpr u8 StillAimReady = 8;
constexpr u8 StillAimExpires = 28;
constexpr u32 QuickStepAimWindow = 45;

extern "C" void Tesseract_HeroForgetReflectedArrow(Actor* arrow) {
    projectiles.erase(arrow);
    if (clearShot.arrow == arrow) clearShot = {};
}

extern "C" bool Tesseract_HeroOwnsElementalHit(const Collider* attack, const ColliderInfo* element) {
    const auto* source = attack->actor;
    return source->params >= ARROW_FIRE && source->params <= ARROW_LIGHT &&
           Tesseract_HeroOwnsArrowHit(attack, element);
}

extern "C" bool Tesseract_HeroOwnsArrowHit(const Collider* attack, const ColliderInfo* element) {
    const auto* source = attack->actor;
    if (source->id != ACTOR_EN_ARROW || source->parent) return false;
    const auto shot = projectiles.find(attack->actor);
    if (shot == projectiles.end() || !shot->second.leadNocked) return false;
    const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
    return attack == &arrow.collider.base && element == &arrow.collider.info;
}

extern "C" void Tesseract_HeroTrackBowAim(PlayState* play, Player* player) {
    if (!FieldBow(play, player, player->heldActor)) return;
    const auto shot = projectiles.find(player->heldActor);
    if (shot == projectiles.end()) return;

    auto& ticks = shot->second.stillAimTicks;
    if (!BowStationary(*player)) {
        ticks = 0;
    } else if (ticks < StillAimExpires) {
        ++ticks;
    }
}

extern "C" void Tesseract_HeroLandQuickStep(PlayState* play, Player* player) {
    if (!Hostile(player->focusActor) || Tesseract_TrialRunning() ||
        !SuffixBonus(0, UncommonSuffix::TrimFletching)) return;
    quickStepTarget = player->focusActor;
    quickStepFrame = play->gameplayFrames;
}

extern "C" f32 Tesseract_HeroBowReadySpeed(PlayState* play, Player* player) {
    if (!FieldBow(play, player, player->heldActor)) return 1.0f;
    const auto shot = projectiles.find(player->heldActor);
    return shot != projectiles.end() && shot->second.runnersDraw ? 1.4f : 1.0f;
}

extern "C" f32 Tesseract_HeroBowRecoverySpeed(PlayState* play, Player* player) {
    if (!FieldBow(play, player, player->heldActor)) return 1.0f;
    return Tesseract_HeroBowReadySpeed(play, player) * (1.0f + SuffixBonus(0, CommonSuffix::TrimFlight) * 0.01f);
}

extern "C" u8 Tesseract_HeroArrowExtraFlight(Actor* arrow) {
    if (arrow->params < ARROW_NORMAL || arrow->params > ARROW_LIGHT || !projectiles.contains(arrow)) return 0;
    return EquippedCommonPrefix(0, CommonPrefix::Farstrung) ? 2 : 0;
}

extern "C" void Tesseract_HeroAimArrow(PlayState* play, Actor* arrow) {
    Player* player = GET_PLAYER(play);
    Actor* lock = player->focusActor;
    const auto shot = projectiles.find(arrow);
    if (shot == projectiles.end()) return;
    shot->second.origin = arrow->world.pos;
    const bool fieldBow = FieldBow(play, player, arrow);
    shot->second.goblinwise = fieldBow && !Tesseract_TrialRunning() &&
                              EquippedUncommonPrefix(0, UncommonPrefix::Goblinwise);
    if (!Hostile(lock) || (lock->room >= 0 && lock->room != play->roomCtx.curRoom.num) ||
        !Player_CheckHostileLockOn(player)) {
        return;
    }
    if (fieldBow && shot->second.leadNocked && clearShot.phase == ClearShotPhase::Regained &&
        lock == clearShot.target && clearShot.room == play->roomCtx.curRoom.num &&
        clearShot.copy == TesseractGear::WornClearShotCopy() && ClearShotScope(play) &&
        play->gameplayFrames - clearShot.regainedFrame <= TesseractGear::ClearShotTicks &&
        ClearShotVisible(play, arrow->world.pos, lock->focus.pos)) {
        clearShot.arrow = arrow;
        clearShot.phase = ClearShotPhase::Released;
    }
    TesseractFighterSheet sheet{};
    if (!Tesseract_GetFighterSheet(0, &sheet))
        return;
    s16 correction = std::min(720, 12 + sheet.total[TESS_STAT_DEXTERITY] * 2);
    if (fieldBow && player->zTargetActiveTimer >= 5 && player->autoLockOnActor != lock && !Tesseract_TrialRunning()) {
        correction -= correction * TesseractGear::TargetedAimPenalty(TESS_RECRUIT_NONE) / 100;
        if (shot->second.leadNocked) correction += Tesseract_UseMovingMark(play, lock);
        if (shot->second.leadNocked) correction += Tesseract_UseDuskThread(play, lock);
    }
    if (Tesseract_CanUseTechnique(0, TESS_ACTION_L70))
        correction += 140;
    if (arrow->params == ARROW_NORMAL && EquippedBasicPrefix(0, BasicPrefix::Steadyhand)) correction += 128;
    if (shot->second.stillAimTicks >= StillAimReady && shot->second.stillAimTicks < StillAimExpires) {
        correction += static_cast<s16>(SuffixBonus(0, CommonSuffix::SlowStep));
    }
    if (fieldBow && shot->second.stillAimTicks == StillAimExpires && !Tesseract_TrialRunning() &&
        BowStationary(*player) && EquippedUncommonPrefix(0, UncommonPrefix::Fletched)) {
        correction += 256;
    }
    if (fieldBow && lock == quickStepTarget && play->gameplayFrames - quickStepFrame <= QuickStepAimWindow &&
        (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && !Tesseract_TrialRunning()) {
        correction += static_cast<s16>(SuffixBonus(0, UncommonSuffix::TrimFletching));
        quickStepTarget = nullptr;
    }
    if (const s32 bonus = TesseractGear::EmptyHallAimBonus();
        bonus && fieldBow && player->zTargetActiveTimer >= 5 && player->autoLockOnActor != lock &&
        !Tesseract_TrialRunning() && Tesseract_FieldCanTarget(play, lock) &&
        Tesseract_CreatureAffix(lock) != TESS_CREATURE_ORDINARY &&
        !Tesseract_FieldTacticMatches(play, lock, TESS_TACTIC_GROUP, 0)) {
        correction += bonus;
    }
    Math_ScaledStepToS(&arrow->world.rot.y, Math_Vec3f_Yaw(&arrow->world.pos, &lock->focus.pos), correction);
    Math_ScaledStepToS(&arrow->world.rot.x, Math_Vec3f_Pitch(&arrow->world.pos, &lock->focus.pos), correction);
}

void TesseractGear::ClearPriceOfArmor(u32 copy) {
    if (priceOfArmor.copy == copy) priceOfArmor = {};
}

extern "C" void Tesseract_HeroArmPriceOfArmor(PlayState* play, const Player* player) {
    const u32 copy = TesseractGear::WornPriceOfArmorCopy();
    if (!copy) return;
    priceOfArmor = { play, player, copy, play->gameplayFrames, gSaveContext.fileNum, play->sceneNum,
                     play->roomCtx.curRoom.num, TesseractGear::PriceOfArmorTicks, false };
}

static bool PriceOfArmorGrounded(const Player* player) {
    return (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) &&
           !(player->stateFlags1 & (PLAYER_STATE1_IN_WATER | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_DAMAGED |
                                    PLAYER_STATE1_HANGING_OFF_LEDGE | PLAYER_STATE1_CLIMBING_LEDGE |
                                    PLAYER_STATE1_CLIMBING_LADDER));
}

extern "C" void Tesseract_HeroTickPriceOfArmor(PlayState* play, const Player* player, bool movable) {
    if (!priceOfArmor.copy) return;
    if (priceOfArmor.play != play || priceOfArmor.wearer != player || priceOfArmor.file != gSaveContext.fileNum ||
        priceOfArmor.scene != play->sceneNum || priceOfArmor.room != play->roomCtx.curRoom.num ||
        gSaveContext.health <= 0 || (player->stateFlags1 & PLAYER_STATE1_DEAD) || Tesseract_TrialRunning() ||
        priceOfArmor.copy != TesseractGear::WornPriceOfArmorCopy()) {
        priceOfArmor = {};
        return;
    }
    // The burn frame is already stamped. Preserve the last active result for all speed queries in that update.
    if (priceOfArmor.frame == play->gameplayFrames) return;
    if (!priceOfArmor.remaining) {
        priceOfArmor = {};
        return;
    }
    priceOfArmor.frame = play->gameplayFrames;
    priceOfArmor.slowed = movable && PriceOfArmorGrounded(player) &&
                          !(player->stateFlags1 & PLAYER_STATE1_INPUT_DISABLED) && !play->roomCtx.status &&
                          !play->transitionMode && !Player_InCsMode(play) &&
                          Message_GetState(&play->msgCtx) == TEXT_STATE_NONE;
    if (priceOfArmor.slowed) --priceOfArmor.remaining;
}

extern "C" f32 Tesseract_HeroPriceOfArmorSpeed(PlayState* play, const Player* player) {
    return priceOfArmor.slowed && priceOfArmor.play == play && priceOfArmor.wearer == player &&
                   priceOfArmor.frame == play->gameplayFrames && PriceOfArmorGrounded(player)
               ? (100 - TesseractGear::PriceOfArmorSpeedPenalty) / 100.0f
               : 1.0f;
}

extern "C" f32 Tesseract_HeroCombatSpeed(Player* player) {
    if (!Hostile(player->focusActor) || !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        player->stateFlags1 & (PLAYER_STATE1_IN_WATER | PLAYER_STATE1_ON_HORSE)) {
        return 1.0f;
    }
    TesseractFighterSheet sheet{};
    return Tesseract_GetFighterSheet(0, &sheet) ? 1.0f + std::min(0.035f, sheet.total[TESS_STAT_DEXTERITY] * 0.00035f)
                                                : 1.0f;
}

extern "C" s32 Tesseract_HeroIceThreshold() {
    TesseractFighterSheet sheet{};
    return Tesseract_GetFighterSheet(0, &sheet) ? 100 - std::clamp<int>(sheet.effective[TESS_AFFINITY_SLOW], -50, 65)
                                                : 100;
}

extern "C" void Tesseract_HeroWinterDoor(PlayState* play, Player* player) {
    if (!play || !player || player != GET_PLAYER(play) || player->av2.actionVar2 != 0) return;
    const auto& body = player->cylinder;
    const Actor* source = body.base.ac;
    const auto* hit = body.info.acHitInfo;
    if (!hit || body.base.actor != &player->actor || !Hostile(source) ||
        (source->room >= 0 && source->room != play->roomCtx.curRoom.num) ||
        (body.base.acFlags & (AC_HARD | AC_NO_DAMAGE)) || (body.info.bumperFlags & BUMP_NO_DAMAGE) ||
        hit->toucher.effect != HIT_SPECIAL_EFFECT_ICE || hit->toucher.damage <= body.info.bumper.defense ||
        player->actor.category != ACTORCAT_PLAYER || gSaveContext.health <= 0 ||
        (player->stateFlags1 & PLAYER_STATE1_DEAD) || play->roomCtx.status || play->transitionTrigger ||
        play->transitionMode || Player_InCsMode(play) || Tesseract_TrialRunning()) return;

    // Native escape breaks the ice when progress exceeds the threshold.
    if (const int bonus = TesseractGear::WinterDoorBonus()) {
        player->av2.actionVar2 = static_cast<s16>((Tesseract_HeroIceThreshold() + 1) * bonus / 100);
    }
}

extern "C" f32 Tesseract_HeroKnockbackScale(bool hammerWindup, bool acceptedHit) {
    f32 resistance = static_cast<f32>(SuffixBonus(0, CommonSuffix::FirmGround));
    if (acceptedHit && resistance > 0.0f && Tesseract_CreatureGripWeakensFooting(gPlayState)) {
        resistance *= 0.5f;
    }
    f32 footing = 1.0f - resistance * 0.01f;
    if (acceptedHit && gPlayState) {
        footing *= 1.0f - Tesseract_HammersongResistance(gPlayState, 0, &GET_PLAYER(gPlayState)->actor) * 0.01f;
    }
    if (!hammerWindup || Tesseract_TrialRunning()) return footing;
    const f32 heavy = acceptedHit ? TesseractGear::HeavyWindupPushbackPercent() * 0.01f : 0.0f;
    return footing * (EquippedUncommonPrefix(0, UncommonPrefix::Lowcenter) ? 0.6f : 1.0f) * (1.0f + heavy);
}

extern "C" s32 Tesseract_HeroLandingPace() {
    return SuffixBonus(0, CommonSuffix::SoftLanding);
}

extern "C" void Tesseract_HeroUpdateHandling(PlayState* play, Player* player, Input* input) {
    if (input->press.button & BTN_R) {
        guardFrame = play->gameplayFrames;
        guardArmed = true;
        // Shield recoil can clear PLAYER_STATE1_SHIELDING during the same R hold.
        guardMagicSpent = false;
    }
    if (!(input->cur.button & BTN_R))
        guardArmed = false;
    if (gSaveContext.ship.tesseract.rulesVersion < UncommonPrefixRules) return;
    if (player->focusActor != quickStepTarget) quickStepTarget = nullptr;
    if (!(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        player->stateFlags1 & (PLAYER_STATE1_IN_WATER | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_DAMAGED) ||
        Player_InCsMode(play) || Tesseract_TrialRunning()) {
        bowGroundMoving = bowStopPending = false;
        quickStepTarget = nullptr;
        return;
    }
    const bool moving = !BowStationary(*player);
    if (moving) {
        bowStopPending = false;
    } else if (bowGroundMoving) {
        bowStopFrame = play->gameplayFrames;
        bowStopPending = true;
    }
    bowGroundMoving = moving;
}

extern "C" bool Tesseract_HeroGuarded(PlayState* play, Player* player, f32* recoilPlaySpeed) {
    const auto& shield = player->shieldQuad.info;
    const bool shieldBlock = player->currentShield != PLAYER_SHIELD_NONE && !Tesseract_TrialRunning() &&
        (player->shieldQuad.base.acFlags & (AC_HIT | AC_BOUNCED)) == (AC_HIT | AC_BOUNCED) &&
        (shield.bumperFlags & BUMP_HIT) && shield.acHit && shield.acHitInfo &&
        shield.acHit->actor && shield.acHit->actor == player->shieldQuad.base.ac &&
        (shield.acHit->atFlags & (AT_TYPE_ENEMY | AT_BOUNCED)) == (AT_TYPE_ENEMY | AT_BOUNCED);
    if (recoilPlaySpeed && shieldBlock) {
        const f32 extra = TesseractGear::GuardHitStaggerPercent() * 0.01f;
        if (player->linearVelocity < 0.0f) {
            RecordHeavyNamedGuard(play, *player, shield);
            const f32 pressure = Tesseract_WaitingBladeGuardScale(play, shield.acHit, shield.acHitInfo);
            player->linearVelocity *= (1.0f + extra) * pressure;
        }
        *recoilPlaySpeed *= 1.0f - extra;
    }
    if (shieldBlock) {
        ApplyReturningGuard(play, *player, *shield.acHit->actor);
        RecordTideguardBlock(play, *player, shield);
        Tesseract_ReturningTidesGuard(play, player);
    }
    if (shield.acHit && (shield.acHit->atFlags & AT_TYPE_ENEMY) && shield.acHitInfo &&
        (shield.acHitInfo->toucher.effect == HIT_SPECIAL_EFFECT_NONE ||
         shield.acHitInfo->toucher.effect == HIT_SPECIAL_EFFECT_KNOCKBACK) &&
        EquippedBasicPrefix(0, BasicPrefix::Stalwart)) {
        player->linearVelocity *= 0.75f;
    }
    if (gSaveContext.ship.tesseract.rulesVersion >= UncommonPrefixRules &&
        player->currentShield != PLAYER_SHIELD_NONE && !Tesseract_TrialRunning() &&
        shield.acHit && (shield.acHit->atFlags & AT_TYPE_ENEMY) && shield.acHitInfo && shield.acHit->actor) {
        const Actor& source = *shield.acHit->actor;
        const u8 affinity = TesseractGear::IncomingAffinity(source, shield.acHitInfo->toucher.effect);
        if (affinity == TESS_AFFINITY_PHYSICAL &&
            (source.id == ACTOR_EN_NUTSBALL || (source.id == ACTOR_EN_OKUTA && source.params != 0))) {
            const s16 incoming = source.world.rot.y - (player->actor.shape.rot.y + 0x8000);
            if (std::abs(static_cast<int>(incoming)) <= 0x3000 &&
                EquippedUncommonPrefix(0, UncommonPrefix::Rookguard)) {
                player->linearVelocity *= 0.55f;
            }
        } else if (!guardMagicSpent && (affinity == TESS_AFFINITY_FIRE || affinity == TESS_AFFINITY_ICE ||
                   affinity == TESS_AFFINITY_MAGIC || Tesseract_CreatureLightRing(shield.acHit) ||
                   Tesseract_CreatureShadowSpot(shield.acHit) ||
                   Tesseract_CreatureIceBolt(shield.acHit))) {
            guardMagicSpent = true;
            // The native shield absorbs the hit. Mitigate the recoil on its first spell contact.
            if (EquippedUncommonPrefix(0, UncommonPrefix::Sparkguard)) player->linearVelocity *= 0.4f;
        }
    }
    if (!guardArmed || play->gameplayFrames - guardFrame > 8 || !player->shieldQuad.base.ac ||
        !player->shieldQuad.info.acHit || !(player->shieldQuad.info.acHit->atFlags & AT_TYPE_ENEMY))
        return false;
    guardArmed = false;
    guarded = player->shieldQuad.base.ac;
    counterFrame = play->gameplayFrames;
    if (shieldBlock && shield.acHit->at == &player->actor &&
        shield.acHitInfo->atHit == &player->shieldQuad.base && shield.acHitInfo->atHitInfo == &shield) {
        Tesseract_RecordEarlyParry(play);
        Tesseract_BorrowedShieldGuard(play);
    }
    if (Tesseract_CanUseTechnique(TESS_RECRUIT_NONE, TESS_ACTION_L10)) {
        Tesseract_SuddenSilenceGuard(play, shieldBlock ? shield.acHit : nullptr,
                                   shieldBlock ? shield.acHitInfo : nullptr);
    }
    Tesseract_RecordContribution(0, TESS_OUTCOME_GUARD);
    Tesseract_TrialEvent(0, TESS_TRIAL_BLOCK, guarded);
    if ((player->shieldQuad.base.acFlags & AC_BOUNCED) && shield.acHit->actor == guarded &&
        (shield.acHit->atFlags & AT_BOUNCED)) {
        Tesseract_CreaturePackmateParried(play, shield.acHit, shield.acHitInfo);
    }
    return Tesseract_CanUseTechnique(0, TESS_ACTION_MASTERY);
}

void TesseractGear::ClearCounterweight(u32 copy) {
    if (counterweight.copy == copy) counterweight = {};
}

void TesseractGear::ClearTideguard(u32 copy) {
    if (tideguard.copy == copy) tideguard = {};
}

void TesseractGear::ClearStormBrace(u32 copy) {
    if (stormBrace.copy == copy) stormBrace = {};
}

extern "C" s16 Tesseract_HeroStormBraceCost(PlayState* play, Player* player, s16 cost) {
    return StormBraceLive(play, player) ? cost - StormBraceMagicSaved : cost;
}

extern "C" void Tesseract_HeroStormBraceReserved(PlayState* play, Player* player) {
    stormBracePreview = { 0, 0, true };
    if (StormBraceLive(play, player)) {
        stormBracePreview.copy = stormBrace.copy;
        stormBracePreview.frame = stormBrace.frame;
    }
}

bool SameStormBrace() {
    return stormBracePreview.copy && stormBracePreview.copy == stormBrace.copy &&
           stormBracePreview.frame == stormBrace.frame;
}

extern "C" bool Tesseract_HeroStormBraceCanPay(PlayState* play, Player* player, s16 cost) {
    if (!stormBracePreview.reserved || gSaveContext.magicState != MAGIC_STATE_METER_FLASH_2) return false;
    if (SameStormBrace() && StormBraceLive(play, player)) cost -= StormBraceMagicSaved;
    else stormBracePreview.copy = 0;
    if (gSaveContext.magic < cost) return false;
    gSaveContext.magicTarget = gSaveContext.magic - cost;
    return true;
}

extern "C" void Tesseract_HeroStormBracePaid() {
    if (SameStormBrace()) stormBrace = {};
    stormBracePreview = {};
}

extern "C" void Tesseract_HeroStormBraceCancel(PlayState* play) {
    if (stormBracePreview.reserved && gSaveContext.magicState == MAGIC_STATE_METER_FLASH_2) Magic_Reset(play);
    stormBracePreview = {};
}

extern "C" bool Tesseract_HeroSpendCounterweight(PlayState* play, Player* player) {
    if (!CounterweightLive(play) || player != GET_PLAYER(play) || !Tesseract_FieldActive(play) ||
        player->heldItemAction != PLAYER_IA_HAMMER || !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) return false;
    counterweight = {};
    return true;
}

extern "C" void Tesseract_HeroEarlyParryStrike(PlayState* play, Player* player) {
    if (player != GET_PLAYER(play) || player->skelAnime.curFrame != 0.0f ||
        player->heldItemAction < PLAYER_IA_SWORD_MASTER || player->heldItemAction > PLAYER_IA_SWORD_BIGGORON) return;
    const s32 motion = player->meleeWeaponAnimation;
    const bool basic = motion <= PLAYER_MWA_STAB_COMBO_2H ||
                       motion == PLAYER_MWA_BACKSLASH_RIGHT || motion == PLAYER_MWA_BACKSLASH_LEFT;
    if (basic && Tesseract_UseEarlyParry(play)) player->skelAnime.playSpeed *= TesseractGear::EarlyParrySwordRate;
}

extern "C" bool Tesseract_HeroShieldCounterReady(const PlayState* play, const Actor* target) {
    return target && target == guarded && play->gameplayFrames - counterFrame <= 30 &&
           Tesseract_CanUseTechnique(TESS_RECRUIT_NONE, TESS_ACTION_L10);
}

extern "C" void Tesseract_HeroLandEvasion(PlayState* play, Player* player) {
    if (!NarrowLedgePlayable(play, player)) return;
    if (const u32 copy = TesseractGear::WornNarrowLedgeCopy(); copy) {
        narrowLedge = { player, play->gameplayFrames, copy, play->roomCtx.curRoom.num };
    }
}

extern "C" s8 Tesseract_HeroEvasionStagger(PlayState* play, Player* player) {
    PruneNarrowLedge(play);
    if (!narrowLedge.copy || narrowLedge.player != player) return 0;
    narrowLedge = {};
    return TesseractGear::NarrowLedgeStaggerFrames;
}

extern "C" void Tesseract_HeroBeginRewardDodge(PlayState* play, Player* player, TesseractDodgeRewardMotion motion) {
    if (player != GET_PLAYER(play)) return;
    dodgeRewardAttempt = {};
    if (!DodgeRewardsActive(play, player) || !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND_STRICT) ||
        !RewardDodgeClear(*player) || DodgeRewardBodyOrShieldContact(*player) || !Player_CheckHostileLockOn(player) ||
        player->zTargetActiveTimer < 5 || player->focusActor == player->autoLockOnActor ||
        !Hostile(player->focusActor)) return;
    const auto* target = player->focusActor;
    const s8 room = play->roomCtx.curRoom.num;
    if (target->room >= 0 && target->room != room) return;
    const bool marked = dodgeRewardTell.play == play && dodgeRewardTell.source == target &&
                        play->gameplayFrames - dodgeRewardTell.frame <= 8u && target->id == ACTOR_EN_WF &&
                        reinterpret_cast<const EnWf*>(target)->skelAnime.curFrame < 9.0f;
    const u32 sword = marked ? TesseractGear::WornEdgeKeeperCopy() : 0;
    const u32 boots = marked ? TesseractGear::WornForecasterCopy() : 0;
    const u32 moonlit = marked && motion == TESS_DODGE_REWARD_SIDESTEP ? TesseractGear::WornMoonlitRecoveryCopy() : 0;
    const u32 mantle = TesseractGear::WornDuellingMantleCopy();
    const bool thrust = marked && Tesseract_CreatureAffix(target) == TESS_CREATURE_SECOND_THRUST &&
                        reinterpret_cast<const EnWf*>(target)->thrustPhase == WOLFOS_THRUST_FIRST;
    const u32 quietPath = target->id == ACTOR_EN_MB && EnMb_IsSpearCharge(reinterpret_cast<const EnMb*>(target))
                             ? TesseractGear::WornQuietPathCopy() : 0;
    if (!(sword || boots || moonlit || mantle || thrust || quietPath)) return;
    dodgeRewardAttempt.target = { player, target, sword, boots, moonlit, mantle, room, thrust, quietPath };
    if (marked) dodgeRewardTell = {};
    dodgeRewardAttempt.play = play;
    dodgeRewardAttempt.motion = motion;
    dodgeRewardAttempt.beginFrame = play->gameplayFrames;
    const auto& origin = player->actor.world.pos;
    dodgeRewardAttempt.origin = { static_cast<s16>(origin.x), static_cast<s16>(origin.y), static_cast<s16>(origin.z) };
    dodgeRewardAttempt.health = gSaveContext.health;
    dodgeRewardAttempt.hpSpent = gSaveContext.ship.tesseract.fighters[0].hpSpent;
}

extern "C" void Tesseract_HeroRewardDodgeBeforeAction(PlayState* play, Player* player, TesseractDodgeRewardMotion motion) {
    if (!DodgeRewardEquipped() || dodgeRewardAttempt.target.wearer != player) return;
    if (!RewardDodgeLive(play, player) || dodgeRewardAttempt.checkedFrame != play->gameplayFrames ||
        (!dodgeRewardAttempt.landed && dodgeRewardAttempt.motion != motion)) {
        dodgeRewardAttempt = {};
        return;
    }
    if (dodgeRewardAttempt.landed) {
        if (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
            const auto& reward = dodgeRewardAttempt.target;
            if (reward.secondThrust && Tesseract_CreatureAffix(reward.attacker) == TESS_CREATURE_SECOND_THRUST) {
                auto* wolf = reinterpret_cast<EnWf*>(player->focusActor);
                if (wolf->action == WOLFOS_ACTION_SLASH && wolf->thrustPhase == WOLFOS_THRUST_WITNESSED) {
                    wolf->thrustPhase = WOLFOS_THRUST_DODGED;
                }
            }
            if (reward.mantle) duellingMantle = { player, reward.attacker, reward.mantle, reward.room };
            if (reward.quietPath && dodgeRewardAttempt.quietPathWitnessed) {
                quietPathGrant = { play, player, reward.quietPath, play->gameplayFrames,
                                   gSaveContext.ship.tesseract.cycle, gSaveContext.fileNum, play->sceneNum, reward.room };
            }
            if (dodgeRewardAttempt.target.sword) {
                edgeKeeper = { player, dodgeRewardAttempt.target.sword, dodgeRewardAttempt.target.room };
            }
            if (dodgeRewardAttempt.target.boots) {
                auto& power = gSaveContext.ship.tesseract.fighters[TESS_RECRUIT_NONE].power;
                power = static_cast<u8>(std::min(100, power + 4));
            }
            if (dodgeRewardAttempt.target.moonlit) {
                Tesseract_ClearMoonlitSlow(play, dodgeRewardAttempt.target.attacker);
            }
        }
        dodgeRewardAttempt = {};
    }
}

extern "C" void Tesseract_HeroLandRewardDodge(PlayState* play, Player* player, TesseractDodgeRewardMotion motion) {
    if (!DodgeRewardEquipped() || dodgeRewardAttempt.target.wearer != player) return;
    if (!dodgeRewardAttempt.witnessed || dodgeRewardAttempt.motion != motion || !RewardDodgeLive(play, player) ||
        !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND_STRICT)) {
        dodgeRewardAttempt = {};
        return;
    }
    dodgeRewardAttempt.landed = true;
}

extern "C" void Tesseract_HeroRegisterDodgeRewardBody(PlayState* play, Player* player, TesseractDodgeRewardMotion motion,
                                                s32 bodyIndex) {
    if (!DodgeRewardEquipped()) return;
    if (bodyIndex < 0 || !RewardDodgeBodyValid(*player) ||
        !RewardDodgeLive(play, player) ||
        (!dodgeRewardAttempt.landed && dodgeRewardAttempt.motion != motion)) {
        dodgeRewardAttempt = {};
        return;
    }
    if (dodgeRewardAttempt.beginFrame == play->gameplayFrames) {
        dodgeRewardAttempt.start = player->cylinder.dim;
        dodgeRewardAttempt.start.pos = dodgeRewardAttempt.origin;
        dodgeRewardAttempt.checkedFrame = play->gameplayFrames;
    }
    dodgeRewardAttempt.bodyIndex = bodyIndex;
    dodgeRewardAttempt.registeredFrame = play->gameplayFrames;
}

extern "C" const Actor* Tesseract_HeroRewardDodgeCollisionTarget(PlayState* play, const CollisionCheckContext* ctx,
                                                            Cylinder16* start) {
    const auto& attempt = dodgeRewardAttempt;
    if (!RewardDodgeBodyRegistered(play, ctx) || attempt.landed || !Hostile(attempt.target.attacker) ||
        (attempt.witnessed && (!attempt.target.quietPath || attempt.quietPathWitnessed))) return nullptr;
    *start = dodgeRewardAttempt.start;
    return dodgeRewardAttempt.target.attacker;
}

extern "C" void Tesseract_HeroWitnessRewardDodge(PlayState* play, const Collider* attack) {
    if (!DodgeRewardEquipped()) return;
    auto& attempt = dodgeRewardAttempt;
    const auto& target = attempt.target;
    if (target.quietPath && target.attacker == attack->actor &&
        EnMb_SpearChargeQuadIsCurrent(reinterpret_cast<const EnMb*>(target.attacker), attack, play->gameplayFrames)) {
        attempt.quietPathWitnessed = true;
    }
    if (attempt.witnessed) return;
    attempt.witnessed = true;
    if (target.secondThrust && target.wearer->focusActor == target.attacker &&
        Tesseract_CreatureAffix(target.attacker) == TESS_CREATURE_SECOND_THRUST) {
        auto* wolf = reinterpret_cast<EnWf*>(target.wearer->focusActor);
        if (wolf->action == WOLFOS_ACTION_SLASH && wolf->thrustPhase == WOLFOS_THRUST_FIRST) {
            wolf->thrustPhase = WOLFOS_THRUST_WITNESSED;
        }
    }
}

extern "C" void Tesseract_HeroCheckDodgeRewardCollision(PlayState* play, const CollisionCheckContext* ctx) {
    if (!RewardDodgeBodyRegistered(play, ctx)) return;
    if (DodgeRewardBodyOrShieldContact(*dodgeRewardAttempt.target.wearer)) {
        dodgeRewardAttempt = {};
        return;
    }
    dodgeRewardAttempt.checkedFrame = play->gameplayFrames;
}

extern "C" void Tesseract_HeroDodgeRewardContact(PlayState* play, const Collider* receiver) {
    if (!RewardDodgeBodyRegistered(play, &play->colChkCtx)) return;
    const auto* player = dodgeRewardAttempt.target.wearer;
    if (receiver == &player->cylinder.base || receiver == &player->shieldQuad.base) dodgeRewardAttempt = {};
}

extern "C" bool Tesseract_HeroDodgeRewardsInterested(PlayState* play) {
    return play && DodgeRewardsActive(play, GET_PLAYER(play)) &&
           (TesseractGear::WornEdgeKeeperCopy() || TesseractGear::WornForecasterCopy() ||
            TesseractGear::WornMoonlitRecoveryCopy());
}

extern "C" void Tesseract_HeroMarkDodgeRewardTell(PlayState* play, const Actor* source) {
    dodgeRewardTell = { play, source, play->gameplayFrames };
}

extern "C" const Collider* Tesseract_HeroDodgeRewardClaws(const Actor* source) {
    return source && source->id == ACTOR_EN_WF ? &reinterpret_cast<const EnWf*>(source)->colliderSpheres.base : nullptr;
}

extern "C" void Tesseract_ClearDodgeRewards(u32 copy) {
    if (!copy) {
        dodgeRewardAttempt = {};
        ResetDuellingMantle();
        quietPathGrant = {};
        dodgeDamageHit = {};
        dodgeRewardTell = {};
        edgeKeeper = {};
        edgeSwordCopy = 0;
        return;
    }
    if (dodgeRewardAttempt.target.sword == copy) dodgeRewardAttempt.target.sword = 0;
    if (dodgeRewardAttempt.target.boots == copy) dodgeRewardAttempt.target.boots = 0;
    if (dodgeRewardAttempt.target.moonlit == copy) dodgeRewardAttempt.target.moonlit = 0;
    if (dodgeRewardAttempt.target.quietPath == copy) dodgeRewardAttempt.target.quietPath = 0;
    if (quietPathGrant.copy == copy) quietPathGrant = {};
    TesseractGear::ClearDuellingMantle(copy);
    if (edgeKeeper.sword == copy) edgeKeeper = {};
    if (edgeSwordCopy == copy) edgeSwordCopy = 0;
}

extern "C" void Tesseract_HeroCaptureEdgeKeeper(PlayState* play) {
    edgeSwords[0] = edgeSwords[1] = {};
    edgeSwordCopy = 0;
    if (!EdgeKeeperReady(play)) return;
    const auto* player = GET_PLAYER(play);
    static_assert(ARRAY_COUNT(player->meleeWeaponQuads) == ARRAY_COUNT(edgeSwords));
    edgeSwordFrame = play->gameplayFrames;
    edgeSwordCopy = edgeKeeper.sword;
    for (u32 i = 0; i < ARRAY_COUNT(edgeSwords); ++i) {
        const auto& sword = player->meleeWeaponQuads[i];
        const auto* receiver = sword.info.atHit;
        const auto* hit = sword.info.atHitInfo;
        if (receiver && hit && hit->acHit == &sword.base && hit->acHitInfo == &sword.info &&
            (sword.info.toucher.dmgFlags & DMG_SWORD) && sword.base.actor == &player->actor &&
            (sword.base.atFlags & (AT_HIT | AT_TYPE_PLAYER | AT_BOUNCED)) == (AT_HIT | AT_TYPE_PLAYER) &&
            sword.base.at == receiver->actor && (sword.info.toucherFlags & TOUCH_HIT) &&
            EdgeKeeperSword(play, *receiver, *hit)) edgeSwords[i] = { receiver, hit };
    }
}

extern "C" void Tesseract_HeroObservePivot(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                          u8 accumulated) {
    if (!pivot.bonus) return;
    auto hit = contacts.find(receiver->actor);
    if (hit == contacts.end() || hit->second.frame != play->gameplayFrames) return;
    auto& grant = hit->second.pivot;
    grant = {};
    const auto* player = GET_PLAYER(play);
    if (accumulated || !pivot.contact || !PivotLive(play, player) || hit->second.source != &player->actor ||
        receiver->actor->category != ACTORCAT_ENEMY || !EdgeKeeperSword(play, *receiver, *info) ||
        (receiver->acFlags & (AC_HIT | AC_NO_DAMAGE)) != AC_HIT || !(info->bumperFlags & BUMP_HIT)) return;
    for (const auto& sword : player->meleeWeaponQuads) {
        if (info->acHit == &sword.base && info->acHitInfo == &sword.info && sword.base.at == receiver->actor &&
            sword.base.actor == &player->actor && (sword.info.toucherFlags & TOUCH_HIT) &&
            sword.info.atHit == receiver && sword.info.atHitInfo == info && (sword.info.toucher.dmgFlags & DMG_SLASH) &&
            (sword.base.atFlags & (AT_HIT | AT_TYPE_PLAYER | AT_BOUNCED)) == (AT_HIT | AT_TYPE_PLAYER)) {
            grant = { pivot.copy, receiver->actor->colChkInfo.health };
            pendingPivotCopy = pivot.copy;
        }
    }
}

extern "C" void Tesseract_HeroObserveEdgeKeeper(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                                u8 accumulated) {
    if (!EdgeKeeperReady(play)) return;
    auto found = contacts.find(receiver->actor);
    if (found == contacts.end() || found->second.frame != play->gameplayFrames) return;
    // Reject mixed hits here so native armor and weak spots can scale a single sword hit.
    auto& edge = found->second.edge;
    edge = {};
    if (!accumulated && !(receiver->acFlags & AC_NO_DAMAGE) && CapturedEdgeSword(play, receiver, info)) {
        edge = { receiver, info, edgeKeeper.sword, receiver->actor->colChkInfo.health };
    }
}

extern "C" u8 Tesseract_HeroEdgeKeeperManualDamage(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                                  u8 damage, u8 health) {
    if (!damage || !health || !CapturedEdgeSword(play, receiver, info)) return damage;
    edgeKeeper = {};
    return damage >= health ? damage : static_cast<u8>(std::min<int>(health, damage + 2));
}

void TesseractGear::ClearDuellingMantle(u32 copy) {
    if (dodgeRewardAttempt.target.mantle == copy) dodgeRewardAttempt.target.mantle = 0;
    if (duellingMantle.copy == copy) ResetDuellingMantle();
}

extern "C" void Tesseract_HeroBeginDodgeDamage(void) {
    dodgeDamageHit = {};
}

extern "C" void Tesseract_HeroObserveDodgeDamage(PlayState* play, const Collider* body, const ColliderInfo* hit,
                                                 u8 accumulated) {
    if (!duellingMantle.copy && !quietPathGrant.copy) return;
    const auto* player = GET_PLAYER(play);
    if (!player || body->actor != &player->actor) return;
    const u8 damage = player->actor.colChkInfo.damage;
    if (body != &player->cylinder.base && damage == accumulated) return;
    // Reject a mixed player debit even if the final total happens to equal the first contact.
    const bool hasContribution = dodgeDamageHit.play == play && dodgeDamageHit.frame == play->gameplayFrames;
    dodgeDamageHit = { play, nullptr, nullptr, play->gameplayFrames, 0 };
    if (hasContribution || accumulated || !damage || !NativeDodgeDamageContact(*player, *body, *hit)) return;
    dodgeDamageHit = { play, hit->acHit, hit->acHitInfo, play->gameplayFrames, damage };
}

extern "C" TesseractDodgeMitigation Tesseract_HeroApplyDodgeMitigation(PlayState* play, Player* player,
                                                                       u8 unguardedDamage) {
    PruneDuellingMantle(play);
    PruneQuietPath(play, player);
    const auto staged = dodgeDamageHit;
    dodgeDamageHit = {};
    const auto& body = player->cylinder;
    auto& damage = player->actor.colChkInfo.damage;
    if ((!duellingMantle.copy && !quietPathGrant.copy) || !DodgeRewardsActive(play, player) ||
        staged.play != play || !staged.attack || staged.frame != play->gameplayFrames || !damage ||
        unguardedDamage != staged.damage || body.info.acHit != staged.attack ||
        body.info.acHitInfo != staged.element || !NativeDodgeDamageContact(*player, body.base, body.info)) {
        return TESS_DODGE_MITIGATION_NONE;
    }
    if (duellingMantle.copy && duellingMantle.wearer == player && body.base.ac == duellingMantle.attacker &&
        Hostile(body.base.ac)) {
        damage = static_cast<u8>(std::max(1, (damage * (100 - TesseractGear::DuellingMantlePercent) + 50) / 100));
        return TESS_DODGE_MITIGATION_MANTLE;
    }
    if (quietPathGrant.copy && play->gameplayFrames != quietPathGrant.frame &&
        (staged.attack->atFlags & AT_TYPE_ALL) == AT_TYPE_ENEMY && staged.attack->shape == COLSHAPE_CYLINDER &&
        staged.element == &reinterpret_cast<const ColliderCylinder*>(staged.attack)->info &&
        Tesseract_NativeGuardProjectile(play, staged.attack)) {
        damage = static_cast<u8>(std::max(1, damage * (100 - TesseractGear::QuietPathMitigationPercent) / 100));
        return TESS_DODGE_MITIGATION_QUIET_PATH;
    }
    return TESS_DODGE_MITIGATION_NONE;
}

extern "C" void Tesseract_HeroConsumeDodgeMitigation(TesseractDodgeMitigation mitigation) {
    if (mitigation == TESS_DODGE_MITIGATION_MANTLE) ResetDuellingMantle();
    if (mitigation == TESS_DODGE_MITIGATION_QUIET_PATH) quietPathGrant = {};
}

extern "C" void Tesseract_HeroEvaded(PlayState* play, Player* player) {
    const auto& body = player->cylinder;
    Actor* source = body.base.ac;
    const Collider* attack = body.info.acHit;
    if (player->invincibilityTimer < 0 && (body.base.acFlags & AC_HIT) && (body.info.bumperFlags & BUMP_HIT) &&
        attack && body.info.acHitInfo && (attack->atFlags & AT_TYPE_ENEMY) && attack->actor == source && Hostile(source)) {
        evaded = source;
        evadeFrame = play->gameplayFrames;
    }
}

static f32 LeadSteadyRawDamage(f32 damage) {
    return damage > 1.0f ? std::max(1.0f, std::floor(damage * (2.0f / 3.0f))) : 0.0f;
}

extern "C" f32 Tesseract_ResistDamageWithSteady(f32 damage, s32 resistance, f32* steadyDamage) {
    const auto resist = [resistance](f32 amount) {
        return std::max(1.0f, std::round(amount * (100 - resistance) / 100.0f));
    };
    if (steadyDamage) {
        const f32 guarded = LeadSteadyRawDamage(damage);
        *steadyDamage = guarded > 0.0f ? resist(guarded) : 0.0f;
    }
    return resist(damage);
}

static f32 HeroResistDamage(const Actor* source, u8 hitEffect, f32 damage, f32* steadyDamage,
                            s32 woundKnotArmor = 0, const Collider* attack = nullptr) {
    TesseractFighterSheet sheet{};
    if (!Tesseract_GetFighterSheet(0, &sheet)) {
        if (steadyDamage) *steadyDamage = LeadSteadyRawDamage(damage);
        return damage;
    }
    const u8 type = TesseractGear::IncomingAffinity(*source, hitEffect);
    const Actor* recipient = gPlayState ? &GET_PLAYER(gPlayState)->actor : nullptr;
    const int mixture = recipient ? Tesseract_MixtureResistance(gPlayState, 0, recipient, type) : 0;
    int resistance = sheet.effective[type] + WaterContactResistance(0, *source);
    resistance += TideguardResistance(gPlayState, *source, attack);
    if (type == TESS_AFFINITY_POISON && gPlayState && GET_PLAYER(gPlayState)) {
        resistance += Tesseract_HearthGiftPoisonResistance(gPlayState, 0, &GET_PLAYER(gPlayState)->actor);
    }
    if (gPlayState) {
        resistance += Tesseract_BreakwaterResistance(gPlayState, 0, &GET_PLAYER(gPlayState)->actor, type);
    }
    if (type == TESS_AFFINITY_FIRE || type == TESS_AFFINITY_ICE)
        resistance += sheet.effective[TESS_AFFINITY_MAGIC];
    if (gPlayState && (type == TESS_AFFINITY_FIRE || type == TESS_AFFINITY_ICE || type == TESS_AFFINITY_MAGIC)) {
        resistance += Tesseract_LightReturnsResistance(gPlayState, 0, &GET_PLAYER(gPlayState)->actor);
        resistance += Tesseract_WatchfulFriendResistance(gPlayState, 0, &GET_PLAYER(gPlayState)->actor);
        if (attack && damage > 0.0f && !Tesseract_CreatureHoardedFire(attack) &&
            !Tesseract_CreatureMixedSlash(gPlayState, attack, &GET_PLAYER(gPlayState)->actor)) {
            resistance += Tesseract_WardensAnswerResistance(gPlayState, 0, &GET_PLAYER(gPlayState)->actor, attack);
        }
    }
    if (type == TESS_AFFINITY_FIRE && gPlayState)
        resistance += TesseractGear::SummitResistance(gPlayState, 0, GET_PLAYER(gPlayState)->actor);
    if (type == TESS_AFFINITY_PHYSICAL) {
        resistance += sheet.armor + TesseractGear::ImpactArmorBonus(0, hitEffect) + woundKnotArmor;
    }
    const f32 result = Tesseract_ResistDamageWithSteady(damage, std::clamp(resistance + mixture, -50, 75), steadyDamage);
    if (attack && mixture && damage > 0.0f) {
        f32 guardedWithoutMixture = 0.0f;
        const f32 withoutMixture = Tesseract_ResistDamageWithSteady(
            damage, std::clamp(resistance, -50, 75), steadyDamage ? &guardedWithoutMixture : nullptr);
        const bool helped = steadyDamage && *steadyDamage > 0.0f ? guardedWithoutMixture > *steadyDamage
                                                                : withoutMixture > result;
        if (helped) Tesseract_NoteMixtureProtection(gPlayState, 0, recipient, type, attack);
    }
    return result;
}

void TesseractGear::ClearBreachworn(u32 copy) {
    if (breachworn.copy == copy) breachworn = {};
}

extern "C" void Tesseract_HeroArmBreachworn(PlayState* play, const Player* player) {
    const u32 copy = TesseractGear::WornBreachwornCopy();
    if (!copy) return;
    breachworn = { play, player, copy, play->gameplayFrames, gSaveContext.ship.tesseract.cycle,
                   gSaveContext.fileNum, play->sceneNum, play->roomCtx.curRoom.num, true };
}

extern "C" f32 Tesseract_HeroResistDamage(const Actor* source, u8 hitEffect, f32 damage) {
    return HeroResistDamage(source, hitEffect, damage, nullptr);
}

extern "C" f32 Tesseract_HeroCollisionDamage(PlayState* play, Collider* receiver, ColliderInfo* info, f32 damage,
                                             f32* steadyDamage) {
    Actor* source = info->acHit ? info->acHit->actor : nullptr;
    if (!source || !info->acHitInfo || damage <= 0.0f)
        return damage;
    Player* player = GET_PLAYER(play);
    Actor* target = receiver->actor;
    if (info->acHit->atFlags & AT_TYPE_ENEMY) {
        damage = Tesseract_FieldGuardDamage(play, info->acHit, target, damage);
    }
    auto& touch = info->acHitInfo->toucher;
    const auto shot = projectiles.find(source);
    const bool arrow = source->id == ACTOR_EN_ARROW && shot != projectiles.end();
    const bool magic = source->id == ACTOR_MAGIC_FIRE;
    const bool clean = (info->acHit->atFlags & AT_TYPE_PLAYER) && !(info->acHit->atFlags & AT_BOUNCED) &&
                       !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) && !(info->bumperFlags & BUMP_NO_DAMAGE);
    if (clean && (arrow || magic)) {
        Tesseract_ObserveElementalHit(play, 0, receiver, touch.dmgFlags);
        if (arrow && FieldBow(play, player, source) &&
            Tesseract_UseCanopyPath(play, receiver, shot->second.origin, touch.dmgFlags)) damage += 2.0f;
    }
    if (target == &player->actor && (info->acHit->atFlags & AT_TYPE_ENEMY)) {
        const s32 armor = Tesseract_WoundKnotArmor(play, TESS_RECRUIT_NONE, target) +
                          Tesseract_ForgeRingArmor(play, TESS_RECRUIT_NONE, target);
        f32 resisted = HeroResistDamage(source, touch.effect, damage, steadyDamage,
                                        armor && TesseractGear::PurePhysicalContact(play, *info->acHit, *target,
                                                                                   touch.effect) ? armor : 0,
                                        receiver == &player->cylinder.base ? info->acHit : nullptr);
        if (damage > 0.0f && BreachwornContact(play, *player, *receiver, *info)) {
            resisted += TesseractGear::BreachwornExtraDamage;
            if (steadyDamage && *steadyDamage > 0.0f) *steadyDamage += TesseractGear::BreachwornExtraDamage;
        }
        return resisted;
    }
    if (!Hostile(target) || !(info->acHit->atFlags & AT_TYPE_PLAYER))
        return damage;
    if (clean && source == &player->actor && (touch.dmgFlags & DMG_HAMMER)) {
        if ((touch.dmgFlags & DMG_HAMMER_JUMP) && !Tesseract_TrialRunning() &&
            EquippedCommonPrefix(0, CommonPrefix::Tempered)) {
            contacts[target] = { source, play->gameplayFrames, false, TesseractGear::TemperedStagger, true };
        }
        if ((touch.dmgFlags & DMG_HAMMER_SWING) && EquippedBasicPrefix(0, BasicPrefix::Heavy)) {
            return std::min(250.0f, damage + 1.0f);
        }
    }
    if (clean && source->id == ACTOR_EN_M_THUNDER &&
        reinterpret_cast<EnMThunder*>(source)->spinChargePercent > 0.15f &&
        EquippedCommonPrefix(0, CommonPrefix::Whetstone)) {
        return std::min(250.0f, damage + CommonPrefixDamage);
    }
    bool sword = source == &player->actor && (touch.dmgFlags & DMG_SWORD);
    TesseractFighterSheet sheet{};
    if ((!sword && !arrow && !magic) || !Tesseract_GetFighterSheet(0, &sheet))
        return damage;
    bool spell = magic || (touch.dmgFlags & (DMG_ARROW_FIRE | DMG_ARROW_ICE | DMG_ARROW_LIGHT));
    f32 result = damage + std::clamp((spell ? sheet.spell : sheet.melee) - 2, 0, 45) / 4;
    // A nearest quad can retain a bounce from a previous receiver after selecting this hit.
    if (OpeningHitDealsDamage(*receiver, *info, clean)) result += Tesseract_FieldOpeningBonus(play, target);
    if (clean && arrow &&
        (((touch.dmgFlags & DMG_ARROW_FIRE) && EquippedCommonPrefix(0, CommonPrefix::Clearflame)) ||
         ((touch.dmgFlags & DMG_ARROW_ICE) && EquippedCommonPrefix(0, CommonPrefix::Coldforged)) ||
         ((touch.dmgFlags & DMG_ARROW_LIGHT) && EquippedCommonPrefix(0, CommonPrefix::Dawncut)))) {
        result += CommonPrefixDamage;
    }
    if (clean && arrow && shot->second.goblinwise && target->id == ACTOR_EN_WF &&
        EnWf_IsEscaping(reinterpret_cast<const EnWf*>(target))) {
        result += 2.0f;
    }
    bool timing = false;
    if (sword) {
        if (clean && (touch.dmgFlags & DMG_SLASH) && target->id == ACTOR_EN_TEST && !Tesseract_TrialRunning() &&
            player->heldItemAction >= PLAYER_IA_SWORD_MASTER && player->heldItemAction <= PLAYER_IA_SWORD_BIGGORON &&
            EquippedUncommonPrefix(0, UncommonPrefix::Serrated)) {
            const auto& stalfos = *reinterpret_cast<const EnTest*>(target);
            if ((!stalfos.unk_7DE && stalfos.actionFunc == EnTest_SlashDownEnd) ||
                Tesseract_DaruniaOpenedGuard(target)) {
                result += 2.0f;
            }
        }
        if (clean && chargedSwing && player->meleeWeaponAnimation >= PLAYER_MWA_SPIN_ATTACK_1H &&
            EquippedCommonPrefix(0, CommonPrefix::Whetstone)) {
            result += CommonPrefixDamage;
        }
        if (touch.dmgFlags & DMG_SLASH) {
            const s32 motion = player->meleeWeaponAnimation;
            const bool thrust = motion >= PLAYER_MWA_STAB_1H && motion <= PLAYER_MWA_STAB_COMBO_2H;
            const bool slice = motion <= PLAYER_MWA_LEFT_COMBO_2H ||
                               motion == PLAYER_MWA_BACKSLASH_RIGHT || motion == PLAYER_MWA_BACKSLASH_LEFT;
            if (clean && ((thrust && EquippedBasicPrefix(0, BasicPrefix::Truepoint)) ||
                          (slice && EquippedBasicPrefix(0, BasicPrefix::Keen)))) {
                result += 1.0f;
            }
            const bool softHit = (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE)) == AC_HIT &&
                                 (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
            if (softHit && slice && motion >= PLAYER_MWA_FORWARD_SLASH_1H &&
                ((info->acHit == &player->meleeWeaponQuads[0].base && info->acHitInfo == &player->meleeWeaponQuads[0].info) ||
                 (info->acHit == &player->meleeWeaponQuads[1].base && info->acHitInfo == &player->meleeWeaponQuads[1].info))) {
                result -= TesseractGear::BasicCutPenalty();
            }
        }
        const u32 frame = play->gameplayFrames;
        timing = Tesseract_HeroShieldCounterReady(play, target) ||
                 (target == evaded && frame - evadeFrame <= 30 && Tesseract_CanUseTechnique(0, TESS_ACTION_L40));
        bool opening = Tesseract_DaruniaOpenedGuard(target);
        if (timing)
            result += 1.0f;
        if (opening && Tesseract_CanUseTechnique(0, TESS_ACTION_L25))
            result += 1.0f;
        if (opening && Tesseract_CanUseTechnique(0, TESS_ACTION_L55))
            result += 1.0f;
    }
    bool full = sword && Tesseract_FullPower(0) && (touch.dmgFlags & DMG_SLASH);
    if (full)
        result += 1.0f;
    // A spell actor can damage several enemies or tick repeatedly. Treat its whole lifetime as one contribution.
    if (magic)
        projectiles.try_emplace(source, Projectile{ source->world.pos, false });
    contacts[target] = { source, play->gameplayFrames, timing, static_cast<u8>(full ? 2 : 0), false };
    return std::clamp(std::round(result), 1.0f, 250.0f);
}

extern "C" void Tesseract_HeroObserveSkysplit(PlayState* play, const Collider* receiver,
                                            const ColliderInfo* info) {
    Actor* target = receiver->actor;
    if (!LINK_IS_ADULT || Tesseract_TrialRunning()) return;
    const u32 copy = TesseractGear::WornSkysplitCopy();
    if (!copy) return;

    const auto& player = *GET_PLAYER(play);
    const auto motion = player.meleeWeaponAnimation;
    if (motion != PLAYER_MWA_FORWARD_COMBO_1H && motion != PLAYER_MWA_FORWARD_COMBO_2H) return;
    if (player.heldItemAction != PLAYER_IA_SWORD_MASTER && player.heldItemAction != PLAYER_IA_SWORD_BIGGORON) return;

    const auto& stalfos = *reinterpret_cast<const EnTest*>(target);
    if (receiver != &stalfos.bodyCollider.base || info != &stalfos.bodyCollider.info ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        receiver->ac != &player.actor || (stalfos.shieldCollider.base.acFlags & AC_BOUNCED) ||
        !SkysplitAirborne(play, stalfos)) return;

    auto contact = contacts.find(target);
    if (contact == contacts.end() || contact->second.source != &player.actor ||
        contact->second.frame != play->gameplayFrames) return;

    for (const auto& sword : player.meleeWeaponQuads) {
        if (info->acHit != &sword.base || info->acHitInfo != &sword.info) continue;
        const u32 flags = sword.info.toucher.dmgFlags;
        if (sword.base.actor == &player.actor && sword.base.at == target &&
            (sword.base.atFlags & (AT_HIT | AT_TYPE_PLAYER | AT_BOUNCED)) == (AT_HIT | AT_TYPE_PLAYER) &&
            sword.info.atHit == receiver && sword.info.atHitInfo == info && (sword.info.toucherFlags & TOUCH_HIT) &&
            (flags == DMG_SLASH_MASTER || flags == DMG_SLASH_GIANT) && sword.dim.quad[1].y > sword.dim.quad[3].y) {
            contact->second.skysplit = { &sword, copy, target->colChkInfo.health, target->colChkInfo.damage };
        }
        return;
    }
}

void TesseractGear::InvalidateClearShotCopy(u32 copy) {
    if (clearShot.copy == copy) clearShot = {};
    if (clearShotReward.copy == copy) clearShotReward = {};
}

extern "C" void Tesseract_HeroObserveClearShot(PlayState* play, const Collider* receiver,
                                                const ColliderInfo* info, u8 accumulated) {
    if (clearShot.phase != ClearShotPhase::Released || accumulated || receiver->actor != clearShot.target ||
        clearShot.room != play->roomCtx.curRoom.num || clearShot.copy != TesseractGear::WornClearShotCopy() ||
        !ClearShotScope(play) || play->gameplayFrames - clearShot.regainedFrame > TesseractGear::ClearShotTicks) {
        return;
    }
    const auto* attack = info->acHit;
    const auto* touch = info->acHitInfo;
    if (!attack || !touch || attack->actor != clearShot.arrow || receiver->ac != clearShot.arrow ||
        attack->at != clearShot.target || (attack->atFlags & (AT_HIT | AT_TYPE_PLAYER | AT_BOUNCED)) !=
                                              (AT_HIT | AT_TYPE_PLAYER) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || touch->atHit != receiver ||
        touch->atHitInfo != info || !Tesseract_HeroOwnsArrowHit(attack, touch)) {
        return;
    }
    clearShot.hitFrame = play->gameplayFrames;
    clearShot.hitHealth = receiver->actor->colChkInfo.health;
    clearShot.phase = ClearShotPhase::Contact;
}

extern "C" void Tesseract_HeroDamageLanded(Actor* target) {
    auto hit = contacts.find(target);
    if (!gPlayState || hit == contacts.end())
        return;
    Contact impact = hit->second;
    contacts.erase(hit);
    if (gPlayState->gameplayFrames - impact.frame > 2)
        return;
    if (impact.hammer) {
        if (target->category == ACTORCAT_ENEMY && target->colChkInfo.health > target->colChkInfo.damage) {
            target->freezeTimer = std::max<u16>(target->freezeTimer, impact.staggerTicks);
        }
        return;
    }
    if (clearShot.phase == ClearShotPhase::Contact && target == clearShot.target &&
        impact.source == clearShot.arrow && impact.frame == clearShot.hitFrame &&
        impact.frame == gPlayState->gameplayFrames && target->colChkInfo.damage &&
        clearShot.hitHealth == target->colChkInfo.health) {
        clearShot.phase = ClearShotPhase::Applying;
    }
    bool sword = impact.source == &GET_PLAYER(gPlayState)->actor;
    if (impact.pivot.copy && sword && pendingPivotCopy == impact.pivot.copy &&
        impact.frame == gPlayState->gameplayFrames && NarrowLedgePlayable(gPlayState, GET_PLAYER(gPlayState)) &&
        impact.pivot.copy == TesseractGear::WornFocusedPivotCopy() &&
        target->colChkInfo.health == impact.pivot.health && target->colChkInfo.damage &&
        target->colChkInfo.damage < impact.pivot.health) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, 4);
        pendingPivotCopy = 0;
        pivot.bonus = false;
    }
    // The native HP sink follows immediately. Any later or additional damage cancels this stagger.
    const auto& skysplit = impact.skysplit;
    if (skysplit.sword && sword && target->id == ACTOR_EN_TEST && impact.frame == gPlayState->gameplayFrames &&
        skysplit.copy == TesseractGear::WornSkysplitCopy() && target->colChkInfo.health == skysplit.health &&
        target->colChkInfo.damage == skysplit.damage && skysplit.damage < skysplit.health) {
        const auto& stalfos = *reinterpret_cast<const EnTest*>(target);
        const auto& body = stalfos.bodyCollider;
        if (body.base.ac == impact.source && body.info.acHit == &skysplit.sword->base &&
            body.info.acHitInfo == &skysplit.sword->info && SkysplitAirborne(gPlayState, stalfos)) {
            target->freezeTimer = std::max<u16>(target->freezeTimer, TesseractGear::SkysplitStaggerTicks);
        }
    }
    const auto& edge = impact.edge;
    if (edge.copy && EdgeKeeperReady(gPlayState) && edge.copy == edgeKeeper.sword &&
        impact.frame == gPlayState->gameplayFrames && edge.health == target->colChkInfo.health &&
        target->colChkInfo.damage && CapturedEdgeSword(gPlayState, edge.receiver, edge.hit)) {
        target->colChkInfo.damage = static_cast<u8>(std::min<int>(255, target->colChkInfo.damage + 2));
        edgeKeeper = {};
    }
    auto arrow = projectiles.find(impact.source);
    if ((!sword && arrow == projectiles.end()) || (sword ? swingCredited : arrow->second.credited))
        return;
    if (sword)
        swingCredited = true;
    else
        arrow->second.credited = true;
    Tesseract_RecordContribution(0, TESS_OUTCOME_HIT);
    if (sword) Tesseract_TrialLeadStrike(target);
    if (impact.counter) {
        Tesseract_TrialEvent(0, TESS_TRIAL_COUNTER, target);
        guarded = evaded = nullptr;
    }
    if (impact.staggerTicks && target->category == ACTORCAT_ENEMY && target->colChkInfo.health > 0) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, impact.staggerTicks);
    }
}

extern "C" void Tesseract_HeroClearShotLanded(Actor* target, u8 healthBefore) {
    if (clearShot.phase != ClearShotPhase::Applying || target != clearShot.target ||
        target->colChkInfo.health >= healthBefore || healthBefore != clearShot.hitHealth ||
        !ClearShotScope(gPlayState) || clearShot.hitFrame != gPlayState->gameplayFrames ||
        clearShot.room != gPlayState->roomCtx.curRoom.num || clearShot.copy != TesseractGear::WornClearShotCopy()) {
        return;
    }
    clearShotReward = { clearShot.copy, clearShot.room };
    clearShot = {};
    RestoreClearShotMana();
}

extern "C" bool Tesseract_HeroQuickCast(PlayState* play, Player* player) {
    return player == GET_PLAYER(play) && Tesseract_UseQuickCast(play, 0);
}

extern "C" void Tesseract_HeroShieldHit(PlayState* play, Collider* attacker, Collider* shield) {
    Player* player = GET_PLAYER(play);
    if (attacker->actor != &player->actor || !shield->actor || shield->actor->id != ACTOR_EN_TEST ||
        shield != &reinterpret_cast<EnTest*>(shield->actor)->shieldCollider.base || swingCredited ||
        !Tesseract_CanUseTechnique(0, TESS_ACTION_L100))
        return;
    swingCredited = true;
    const u32 frame = play->gameplayFrames;
    if (comboTarget != shield->actor || frame - comboFrame > 45)
        comboHits = 0;
    comboTarget = shield->actor;
    comboFrame = frame;
    if (++comboHits >= 2) {
        comboHits = 0;
        auto* stalfos = reinterpret_cast<EnTest*>(comboTarget);
        stalfos->lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
        EnTest_SetupStunned(stalfos);
        stalfos->actor.colorFilterTimer = HeroGuardBreakTicks;
        Tesseract_RecordContribution(0, TESS_OUTCOME_INTERRUPT);
    }
}

extern "C" bool Tesseract_HeroBrokeGuard(const PlayState* play, const Actor* target) {
    // Only the second shield hit leaves a target with a zero hit count.
    return target && comboTarget == target && comboHits == 0 && play->gameplayFrames - comboFrame < HeroGuardBreakTicks;
}
