#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

Gfx* Tesseract_GetOutfitPreviewTorso(GraphicsContext* gfx, bool child, bool linkle, u8 outfit);
bool Tesseract_OverrideLinkleForestLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot,
                                       bool leftOpen, bool rightOpen, const char* handPath, u8 eye, u8 mouth);
bool Tesseract_OverrideLinkleOutfitLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot,
                                        u8 outfit, u8 eye, u8 mouth);
Gfx* Tesseract_AnimatedHead(PlayState* play, u8 outfit, u8 eye, u8 mouth);
bool Tesseract_OverrideAppearanceLimb(s32 limb, Gfx** list, bool linkle, u8 outfit);

enum { TESS_WARDROBE_LOOK = 1, TESS_WARDROBE_ACCESSORY = 2, TESS_WARDROBE_MASK = 3 };
typedef struct {
    const char* look;
    const char* accessory;
    const char* lookRequirement;
    u16 accessoryPrice;
    u8 unlocked;
    u8 equipped;
} TesseractWardrobeInfo;

const char* Tesseract_OutfitName(u8 outfit);
const char* Tesseract_OutfitRequirement(u8 outfit);
bool Tesseract_BuyOutfit(u8 outfit);
bool Tesseract_GetWardrobeInfo(u8 recruit, TesseractWardrobeInfo* out);
bool Tesseract_SetWardrobe(u8 recruit, u8 part, bool equipped);
bool Tesseract_BuyWardrobeAccessory(u8 recruit);
void Tesseract_ReconcileWardrobe(TesseractCampaign* campaign, u8 fighter);
void Tesseract_UpdateWardrobeProgress(u8 fighter);
void Tesseract_PreviewWardrobe(u8 recruit, u8 equipped);
void Tesseract_ClearWardrobePreview(void);
u8 Tesseract_WardrobeVisible(u8 recruit);
bool Tesseract_WardrobeColors(u8 recruit, Color_RGB8* cloth, Color_RGB8* trim);
void Tesseract_DrawWardrobe(PlayState* play, const Actor* actor, u8 recruit, f32 height, f32 radius);
void Tesseract_DrawRolledWardrobe(PlayState* play, u8 recruit);

// Scripted and positional hero voice requests keep their original playback source and trigger.
f32* Tesseract_DefaultHeroVoicePitch(void);
f32 Tesseract_HeroVoiceRatio(void);

#ifdef __cplusplus
}

s32 Tesseract_FittedWardrobeLimb(u8 recruit);
void Tesseract_DrawFittedWardrobe(PlayState* play, const Actor* actor, u8 recruit, u8 parts);
#endif
