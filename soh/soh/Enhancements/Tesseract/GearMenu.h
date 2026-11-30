#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif
void Tesseract_OpenGearMenu(void);
bool Tesseract_UpdateGearMenu(PlayState* play);
bool Tesseract_DrawGearMenu(PlayState* play);
// A positive result handles this input. A negative result returns the caller to its stock greeting.
s32 Tesseract_UpdateGearShop(PlayState* play, s16 shopkeeperType);
void Tesseract_DrawGearShop(PlayState* play);
#ifdef __cplusplus
}
#endif
