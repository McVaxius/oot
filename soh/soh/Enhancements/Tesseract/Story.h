#pragma once

#include "z64.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

size_t Tesseract_GetRumorCount(void);
const char* Tesseract_GetRumor(size_t index);
unsigned Tesseract_NaviHeardCount(void);
unsigned Tesseract_NaviKnownCount(void);
const char* Tesseract_NaviMemoryName(unsigned index);
bool Tesseract_NaviMemoryHeard(unsigned index);
bool Tesseract_IsNaviStoryHint(u16 textId);
bool Tesseract_ReplayNavi(unsigned index);
void Tesseract_CompleteStoryText(PlayState* play, u16 textId, bool skipped);
void Tesseract_ForgeTektite(PlayState* play, const ColliderInfo* hit);
void Tesseract_FairyBlessing(void);
void Tesseract_DrawOppositeHero(PlayState* play, Vec3s* joints);
enum TesseractHeroCombatPose {
    TESS_HERO_COMBAT_REST,
    TESS_HERO_COMBAT_SWORD,
    TESS_HERO_COMBAT_SPEAR,
    TESS_HERO_COMBAT_BOW,
    TESS_HERO_COMBAT_SHIELD,
    TESS_HERO_COMBAT_BOW_DRAW,
};
Gfx* Tesseract_ScoutSpear(PlayState* play);
void Tesseract_DrawScoutBlade(PlayState* play, Gfx** gfx, float scale);
void Tesseract_DrawOppositeHeroCombat(PlayState* play, Vec3s* joints, enum TesseractHeroCombatPose pose);
void Tesseract_UpdateCompanionTalk(PlayState* play, Actor* actor, u8 recruit);
void Tesseract_CompanionSawGuardBreak(PlayState* play, Actor* target);
bool Tesseract_NaviWarn(PlayState* play, Actor* threat, const char* line);
void Tesseract_StoryNamedPack(PlayState* play, Actor* lead, bool swift, const char* warning);
void Tesseract_StoryDungeonEvent(PlayState* play, Actor* subject, u8 cue);

#ifdef __cplusplus
}
#endif
