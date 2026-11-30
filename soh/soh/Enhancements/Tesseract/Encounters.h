#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

f32 Tesseract_ScaleEncounterDamage(const Actor* attacker, const Actor* defender, f32 damage);
f32 Tesseract_EncounterTravelSpeed(const Actor* actor);

#ifdef __cplusplus
}
#endif
