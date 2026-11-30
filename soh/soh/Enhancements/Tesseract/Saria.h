#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

bool Tesseract_SariaCombatActive(PlayState* play);
bool Tesseract_SariaCanTarget(PlayState* play, const Actor* actor);
void Tesseract_SariaProcessInput(PlayState* play, Player* player, Input* input);

#ifdef __cplusplus
}
#endif
