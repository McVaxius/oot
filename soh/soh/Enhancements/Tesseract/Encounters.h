#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

void Tesseract_MarkNativeDarkLink(const PlayState* play, const Actor* illusionRoom, const Actor* darkLink);
f32 Tesseract_ScaleEncounterDamage(const Actor* attacker, const Actor* defender, f32 damage);
f32 Tesseract_EncounterTravelSpeed(const Actor* actor);

#ifdef __cplusplus
}
#endif
