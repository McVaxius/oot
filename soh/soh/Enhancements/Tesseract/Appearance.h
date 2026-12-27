#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

Gfx* Tesseract_GetOutfitPreviewTorso(bool child, bool linkle, u8 outfit);
bool Tesseract_OverrideLinkleForestLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot,
                                       bool leftOpen, bool rightOpen, const char* handPath, u8 eye, u8 mouth);
Gfx* Tesseract_AnimatedHead(PlayState* play, u8 outfit, u8 eye, u8 mouth);
bool Tesseract_OverrideAppearanceLimb(s32 limb, Gfx** list, bool linkle, u8 outfit);

// Scripted and positional hero voice requests keep their original playback source and trigger.
f32* Tesseract_DefaultHeroVoicePitch(void);
f32 Tesseract_HeroVoiceRatio(void);

#ifdef __cplusplus
}
#endif
