#pragma once

#include "z64.h"

#ifdef __cplusplus
#include "Progression.h"

constexpr s16 TesseractPartyDownTicks = 100;
s16 Tesseract_InitPartyHealth(Actor& actor, u8 fighter);
bool Tesseract_UpdatePartyHealth(PlayState* play, Actor& actor, u8 fighter, s16& down, TesseractFighterSheet& sheet);

extern "C" {
#endif

bool Tesseract_SariaCombatActive(PlayState* play);
bool Tesseract_SariaCanTarget(PlayState* play, const Actor* actor);
bool Tesseract_StartPilotBurst(PlayState* play, u8 fighter);
Actor* Tesseract_PilotAlly(u8 fighter);
bool Tesseract_IsPilotAlly(const Actor* actor);
f32 Tesseract_PilotHitDamage(PlayState* play, const Collider* attacker, const Collider* receiver, f32 damage);
void Tesseract_SariaProcessInput(PlayState* play, Player* player, Input* input);

#ifdef __cplusplus
}
#endif
