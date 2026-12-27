#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

void Tesseract_HeroBeginSwing(PlayState* play, Player* player);
typedef enum { TESS_OFFBEAT_NORMAL, TESS_OFFBEAT_HOLD, TESS_OFFBEAT_RESUME } TesseractOffbeatRecovery;
bool Tesseract_HeroMarkOffbeat(PlayState* play, const Actor* source);
TesseractOffbeatRecovery Tesseract_HeroOffbeatRecovery(PlayState* play, Player* player);
void Tesseract_HeroInterruptOffbeatRecovery(void);
void Tesseract_HeroBeginCrouchStab(PlayState* play, Player* player);
void Tesseract_HeroThrustRegistered(PlayState* play, const Collider* attack);
void Tesseract_HeroFinishSwing(PlayState* play, Player* player);
void Tesseract_HeroThrustRecoil(PlayState* play, Player* player);
void Tesseract_HeroObservePivot(PlayState* play, const Collider* receiver, const ColliderInfo* info, u8 accumulated);
void Tesseract_HeroChargeReleased(PlayState* play, Player* player);
void Tesseract_HeroSpinCreated(Actor* spin);
void Tesseract_HeroSpinContact(PlayState* play, const Collider* attack, const Actor* target);
typedef enum { TESS_SPIN_NORMAL, TESS_SPIN_HOLD, TESS_SPIN_RESUME } TesseractSpinRecovery;
TesseractSpinRecovery Tesseract_HeroSpinRecovery(PlayState* play, Player* player);
void Tesseract_HeroNockArrow(PlayState* play, Player* player);
bool Tesseract_HeroOwnsArrowHit(const Collider* attack, const ColliderInfo* element);
void Tesseract_HeroObserveClearShot(PlayState* play, const Collider* receiver, const ColliderInfo* info, u8 accumulated);
bool Tesseract_HeroOwnsElementalHit(const Collider* attack, const ColliderInfo* element);
void Tesseract_HeroForgetReflectedArrow(Actor* arrow);
void Tesseract_HeroTrackBowAim(PlayState* play, Player* player);
void Tesseract_HeroLandQuickStep(PlayState* play, Player* player);
f32 Tesseract_HeroBowReadySpeed(PlayState* play, Player* player);
f32 Tesseract_HeroBowRecoverySpeed(PlayState* play, Player* player);
u8 Tesseract_HeroArrowExtraFlight(Actor* arrow);
void Tesseract_HeroAimArrow(PlayState* play, Actor* arrow);
f32 Tesseract_HeroResistDamage(const Actor* source, u8 hitEffect, f32 damage);
f32 Tesseract_ResistDamageWithSteady(f32 damage, s32 resistance, f32* steadyDamage);
f32 Tesseract_HeroCollisionDamage(PlayState* play, Collider* receiver, ColliderInfo* info, f32 damage,
                                  f32* steadyDamage);
const Actor* Tesseract_ApplyLeadSteadyHit(PlayState* play, Player* player, u32* grantFrame);
bool Tesseract_TektiteBodyTakesDamage(const Collider* receiver);
void Tesseract_HeroObserveSkysplit(PlayState* play, const Collider* receiver, const ColliderInfo* info);
void Tesseract_HeroDamageLanded(Actor* target);
void Tesseract_HeroClearShotLanded(Actor* target, u8 healthBefore);
bool Tesseract_HeroQuickCast(PlayState* play, Player* player);
void Tesseract_HeroUpdateHandling(PlayState* play, Player* player, Input* input);
void Tesseract_HeroArmBreachworn(PlayState* play, const Player* player);
bool Tesseract_HeroGuarded(PlayState* play, Player* player, f32* recoilPlaySpeed);
bool Tesseract_HeroSpendCounterweight(PlayState* play, Player* player);
s16 Tesseract_HeroStormBraceCost(PlayState* play, Player* player, s16 cost);
void Tesseract_HeroStormBraceReserved(PlayState* play, Player* player);
bool Tesseract_HeroStormBraceCanPay(PlayState* play, Player* player, s16 cost);
void Tesseract_HeroStormBracePaid(void);
void Tesseract_HeroStormBraceCancel(PlayState* play);
void Tesseract_HeroEarlyParryStrike(PlayState* play, Player* player);
bool Tesseract_HeroShieldCounterReady(const PlayState* play, const Actor* target);
typedef enum {
    TESS_DODGE_REWARD_NONE,
    TESS_DODGE_REWARD_ROLL,
    TESS_DODGE_REWARD_BACKFLIP,
    TESS_DODGE_REWARD_SIDESTEP,
} TesseractDodgeRewardMotion;

void Tesseract_HeroBeginRewardDodge(PlayState* play, Player* player, TesseractDodgeRewardMotion motion);
void Tesseract_HeroRewardDodgeBeforeAction(PlayState* play, Player* player, TesseractDodgeRewardMotion motion);
void Tesseract_HeroLandRewardDodge(PlayState* play, Player* player, TesseractDodgeRewardMotion motion);
void Tesseract_HeroRegisterDodgeRewardBody(PlayState* play, Player* player, TesseractDodgeRewardMotion motion, s32 bodyIndex);
const Actor* Tesseract_HeroRewardDodgeCollisionTarget(PlayState* play, const CollisionCheckContext* ctx, Cylinder16* start);
void Tesseract_HeroWitnessRewardDodge(PlayState* play, const Collider* attack);
void Tesseract_HeroCheckDodgeRewardCollision(PlayState* play, const CollisionCheckContext* ctx);
void Tesseract_HeroDodgeRewardContact(PlayState* play, const Collider* receiver);

bool Tesseract_HeroDodgeRewardsInterested(PlayState* play);
void Tesseract_HeroMarkDodgeRewardTell(PlayState* play, const Actor* source);
const Collider* Tesseract_HeroDodgeRewardClaws(const Actor* source);
void Tesseract_ClearDodgeRewards(u32 copy);
void Tesseract_HeroCaptureEdgeKeeper(PlayState* play);
void Tesseract_HeroObserveEdgeKeeper(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                    u8 accumulated);
u8 Tesseract_HeroEdgeKeeperManualDamage(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                       u8 damage, u8 health);
typedef enum {
    TESS_DODGE_MITIGATION_NONE,
    TESS_DODGE_MITIGATION_MANTLE,
    TESS_DODGE_MITIGATION_QUIET_PATH,
} TesseractDodgeMitigation;

void Tesseract_HeroBeginDodgeDamage(void);
void Tesseract_HeroObserveDodgeDamage(PlayState* play, const Collider* body, const ColliderInfo* hit, u8 accumulated);
TesseractDodgeMitigation Tesseract_HeroApplyDodgeMitigation(PlayState* play, Player* player, u8 unguardedDamage);
void Tesseract_HeroConsumeDodgeMitigation(TesseractDodgeMitigation mitigation);
void Tesseract_HeroEvaded(PlayState* play, Player* player);
void Tesseract_HeroLandEvasion(PlayState* play, Player* player);
s8 Tesseract_HeroEvasionStagger(PlayState* play, Player* player);
void Tesseract_HeroArmPriceOfArmor(PlayState* play, const Player* player);
void Tesseract_HeroTickPriceOfArmor(PlayState* play, const Player* player, bool movable);
f32 Tesseract_HeroPriceOfArmorSpeed(PlayState* play, const Player* player);
f32 Tesseract_HeroCombatSpeed(Player* player);
s32 Tesseract_HeroIceThreshold(void);
void Tesseract_HeroWinterDoor(PlayState* play, Player* player);
f32 Tesseract_HeroKnockbackScale(bool hammerWindup, bool acceptedHit);
s32 Tesseract_HeroLandingPace(void);
void Tesseract_HeroShieldHit(PlayState* play, Collider* attacker, Collider* shield);
bool Tesseract_HeroBrokeGuard(const PlayState* play, const Actor* target);

#ifdef __cplusplus
}
#endif
