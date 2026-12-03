#pragma once

#include "z64.h"

#ifdef __cplusplus
f32 Tesseract_FieldGuardDamage(PlayState* play, const Collider* attack, const Actor* target, f32 damage);
f32 Tesseract_FieldOpeningBonus(PlayState* play, const Actor* target);

extern "C" {
#endif

bool Tesseract_FieldCanTarget(PlayState* play, const Actor* target);
bool Tesseract_FieldActive(PlayState* play);
bool Tesseract_FieldWindingUp(Actor* target);
bool Tesseract_FieldTacticMatches(PlayState* play, Actor* target, u8 tactic, u32 attackDamageFlags);
bool Tesseract_FieldAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver);
bool Tesseract_NaviMarked(const Actor* target);
bool Tesseract_DrawNaviForm(PlayState* play, Actor* fairy);
void Tesseract_FieldOrder(bool focus, bool regroup);
bool Tesseract_StartFieldBurst(PlayState* play, u8 fighter);
bool Tesseract_FieldDefends(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                            const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f* hit);
bool Tesseract_FieldBreaksGuard(PlayState* play, const Collider* attack, Actor* receiver);
f32 Tesseract_FieldHitDamage(PlayState* play, const Collider* attack, const Actor* receiver, f32 damage);

#ifdef __cplusplus
}
#endif
