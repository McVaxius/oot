#pragma once

#include "z64.h"

#ifdef __cplusplus
bool Tesseract_GoronShellWardrobe(float tuck);
bool Tesseract_BeginGoronRollDraw(PlayState* play, const void* key, u8 recruit, float tuck, float angle,
                                 float footLift);
void Tesseract_EndGoronRollDraw();

void Tesseract_PoseZoraEscort(SkelAnime& skeleton, float scale, float distance, float& phase, float& step);
void Tesseract_SteadyDaruniaAlly(PlayState* play, Actor& darunia);
void Tesseract_HeavyCheckMoved(PlayState* play, Actor& darunia, Actor& foe);
bool Tesseract_CancelRutoTether(PlayState* play, const Actor* target);
s16 Tesseract_PartyHitGearRecovery(PlayState* play, u8 fighter, const Collider& body, const ColliderInfo& hit, s32 loss);
s32 Tesseract_ForgeRingArmor(PlayState* play, u8 fighter, const Actor* target);
s32 Tesseract_WoundKnotArmor(PlayState* play, u8 fighter, const Actor* target);
void Tesseract_ClearGearDefense(u8 fighter);
void Tesseract_ClearSharedWell(u8 fighter);
void Tesseract_ClearWatchfulFriend(u8 fighter);
void Tesseract_ClearShieldRelay(u8 fighter);
s16 Tesseract_UseDuskThread(PlayState* play, const Actor* target);
void Tesseract_HammersongBreak(PlayState* play, Actor& darunia);
void Tesseract_ClearHammersong(u8 fighter);
int Tesseract_HammersongResistance(PlayState* play, u8 fighter, const Actor* recipient);
void Tesseract_ClearWardensAnswer(u8 fighter);
void Tesseract_BorrowedShieldGuard(PlayState* play);
void Tesseract_ClearBorrowedShield(u8 fighter, bool gearOnly = false);
void Tesseract_InvalidateCityWall(u32 copy);
int Tesseract_TakeCityWallGuard(PlayState* play, u8 fighter, Actor& recipient);
int Tesseract_WardensAnswerResistance(PlayState* play, u8 fighter, const Actor* target, const Collider* attack);
void Tesseract_SpendWardensAnswer(PlayState* play, const Actor* target, const Collider* attack);
int Tesseract_WatchfulFriendResistance(PlayState* play, u8 fighter, const Actor* recipient);
int Tesseract_RuneplatedResistance(PlayState* play, u8 fighter, const Actor* recipient,
                                 const ColliderInfo* body = nullptr);
void Tesseract_RuneplatedElement(PlayState* play, Actor* target, const Collider* attack, u8 physical);
void Tesseract_RuneplatedSpellLoss(PlayState* play, Actor* target);
bool Tesseract_FieldLightHit(const Collider* attack, const ColliderInfo* element);
bool Tesseract_FieldLightShotYaw(PlayState* play, const Collider* attack, const ColliderInfo* element, s16* yaw);
bool Tesseract_FieldAttackBearing(PlayState* play, const Collider* attack, const ColliderInfo* element,
                                  const Actor* receiver, s16* bearing);
void Tesseract_CrazegripNeedleContact(PlayState* play, const Collider* attack, const ColliderInfo* element);
bool Tesseract_FieldStingturnNeedle(PlayState* play, const Collider* attack, const ColliderInfo* element);
bool Tesseract_FieldCleaveBodyTakesDamage(const Collider* receiver);
bool Tesseract_NativeGuardProjectile(PlayState* play, const Collider* attack);
f32 Tesseract_FieldGuardDamage(PlayState* play, const Collider* attack, const Actor* receiver, f32 damage);
f32 Tesseract_FieldOpeningBonus(PlayState* play, const Actor* target);
int Tesseract_BreakwaterResistance(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity);
int Tesseract_MixtureResistance(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity);
void Tesseract_NoteMixtureProtection(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity,
                                    const Collider* attack);
void Tesseract_ConfirmMixtureProtection(PlayState* play, u8 fighter, const Collider& receiver,
                                       const ColliderInfo& hit);
void Tesseract_InvalidateBreakwater(u32 copy);
void Tesseract_ClearBreakwater(u8 fighter);
int Tesseract_WardingBellResistance(PlayState* play, u8 fighter, const Actor* target);
int Tesseract_SafePassageResistance(PlayState* play, u8 fighter, const Actor* target);
int Tesseract_HeldLineResistance(PlayState* play, u8 fighter, const Actor* target);
void Tesseract_InvalidateMarkedFocusCopy(u32 copy);
void Tesseract_InvalidateLightReturns(u32 copy);
int Tesseract_CircleGuardResistance(PlayState* play, u8 fighter, const Actor* recipient);
int Tesseract_LightReturnsResistance(PlayState* play, u8 fighter, const Actor* recipient);
int Tesseract_GuardedThoughtResistance(PlayState* play, u8 fighter, const Actor* recipient);
void Tesseract_ObserveElementalHit(PlayState* play, u8 fighter, const Collider* receiver, u32 damageFlags);
bool Tesseract_FieldDimWard(PlayState* play, u8 fighter, const Actor* target, const Collider* attack, bool absorbed);
u8 Tesseract_FieldFighterId(const Actor* actor);
bool Tesseract_CanRevealWithTechnique(u8 fighter, u8 action);
const char* Tesseract_TacticActionConflict(u8 fighter, u8 tactic, u8 action);

extern "C" {
#endif

const Actor* Tesseract_PeekLeadSteady(PlayState* play, u32* grantFrame);
void Tesseract_ConsumeLeadSteady(PlayState* play, const Actor* source, u32 grantFrame);
void Tesseract_RecordWoundKnot(PlayState* play, u8 fighter, const Collider* body, const ColliderInfo* hit, s32 loss);
void Tesseract_AnubisFireballSpawned(PlayState* play, const Actor* caster, const Actor* fireball);
void Tesseract_ObserveLeadFromFlank(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                   u8 accumulated);
void Tesseract_ObserveSharedTorchDamage(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                       u8 accumulated);
void Tesseract_RecordPaidDinsFire(PlayState* play, const Actor* spell, u16 cost);
void Tesseract_ObserveMarkedFocusDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                       u8 accumulated);
void Tesseract_MarkedFocusDamageLanded(Actor* target, u8 healthBefore);
void Tesseract_BeginRelayCollision(PlayState* play);
bool Tesseract_FieldCanTarget(PlayState* play, const Actor* target);
bool Tesseract_FieldHasWard(PlayState* play, u8 fighter);
bool Tesseract_FieldIsGuarding(PlayState* play, u8 fighter);
bool Tesseract_LeadShieldBurnReceipt(PlayState* play, const Player* player);
void Tesseract_CityWallShieldBroken(PlayState* play, Player* player);
bool Tesseract_FieldActive(PlayState* play);
ColliderCylinder* Tesseract_WindstepBody(PlayState* play, const Collider* attack, Cylinder16* start);
void Tesseract_WitnessWindstep();
bool Tesseract_FieldWindingUp(Actor* target);
bool Tesseract_FieldTacticMatches(PlayState* play, Actor* target, u8 tactic, u32 attackDamageFlags);
bool Tesseract_FieldAllowsReceiver(const Actor* receiver);
bool Tesseract_FieldAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver);
void Tesseract_ObserveFirstThroughCleave(PlayState* play, const Collider* attack);
void Tesseract_ObserveFirstThroughDamage(PlayState* play, const Collider* receiver, const ColliderInfo* info,
                                        u8 accumulated);
u8 Tesseract_FirstThroughDamageBonus(Actor* actor);
bool Tesseract_NaviMarked(const Actor* target);
bool Tesseract_DrawNaviForm(PlayState* play, Actor* fairy);
bool Tesseract_BurstGambitMatches(const Actor* target, u8 action);
bool Tesseract_FieldDefends(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                            const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f* hit);
bool Tesseract_FieldBreaksGuard(PlayState* play, const Collider* attack, Actor* receiver);
void Tesseract_FieldLightWardDispelled(PlayState* play, const Collider* attack, Actor* target);
void Tesseract_ProjectileMovedTether(PlayState* play, const Actor* source, Actor* foe, const Vec3f* from);
bool Tesseract_FieldWaterSpell(const Collider* attack, const ColliderInfo* element);
f32 Tesseract_FieldHitDamage(PlayState* play, const Collider* attack, const Collider* target, f32 damage);

#ifdef __cplusplus
}
#endif
