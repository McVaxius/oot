#pragma once

#include "z64.h"

#ifdef __cplusplus
bool Tesseract_InPilotRoom(PlayState* play);
bool Tesseract_PilotStep(PlayState* play, Actor& actor, Vec3f point);
bool Tesseract_DaruniaOpenedGuard(Actor* target);
void Tesseract_DaruniaSetRegroup(bool regroup);
const char* Tesseract_DaruniaFeedback();

extern "C" {
#endif

bool Tesseract_DaruniaAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver);

#ifdef __cplusplus
}
#endif
