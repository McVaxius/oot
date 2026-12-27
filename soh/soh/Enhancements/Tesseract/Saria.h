#pragma once

#include "z64.h"

#ifdef __cplusplus
#include "Progression.h"

bool Tesseract_InitPartyHealth(Actor& actor, u8 fighter);
bool Tesseract_UpdatePartyHealth(Actor& actor, u8 fighter, bool& down, TesseractFighterSheet& sheet);
Actor* Tesseract_PilotAlly(u8 fighter, bool includeDowned = false);
bool Tesseract_SariaOwnsArrow(const Actor* actor);
void Tesseract_DrawCompanionBow(PlayState* play, Gfx*& gfx, const Vec3f* nock, float scale, float weight);
void Tesseract_ObserveOverwatcherDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                        u8 accumulated);
const Actor* Tesseract_SariaArrowOwner(const Actor* arrow);
s16 Tesseract_UseMovingMark(PlayState* play, const Actor* target);
bool Tesseract_UseCanopyPath(PlayState* play, const Collider* receiver, Vec3f origin, u32 damageFlags);

extern "C" {
#endif

void Tesseract_ConfirmWolfosOverwatcher(PlayState* play, Actor* target);
bool Tesseract_OverwatcherBonus(Actor* target);
bool Tesseract_SariaCombatActive(PlayState* play);
f32 Tesseract_SariaCapWolfosTravel(PlayState* play, const Actor* actor, f32 travelSpeed);
f32 Tesseract_SariaCapStalfosJumpslash(PlayState* play, const Actor* actor);
bool Tesseract_SariaCanTarget(PlayState* play, const Actor* actor);
bool Tesseract_StartPilotBurst(PlayState* play, u8 fighter);
bool Tesseract_IsPilotAlly(const Actor* actor);
f32 Tesseract_PilotHitDamage(PlayState* play, const Collider* attacker, const Collider* receiver, f32 damage);
void Tesseract_SariaProcessInput(PlayState* play, Player* player, Input* input);

#ifdef __cplusplus
}
#endif
