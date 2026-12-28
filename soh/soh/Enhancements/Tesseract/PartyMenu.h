#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

bool Tesseract_UpdatePartyMenu(PlayState* play);
bool Tesseract_ShouldDrawPartyMenu(PlayState* play);
bool Tesseract_DrawPartyMenu(PlayState* play);
void Tesseract_DrawPartyMenuHint(PlayState* play);
void Tesseract_OfferRebirth(void);
void Tesseract_BurstInput(PlayState* play, Player* player, Input* input);
void Tesseract_DrawCombatPanel(PlayState* play);
bool Tesseract_SariaBurstSelected(PlayState* play);
bool Tesseract_CommitHeroSweep(PlayState* play, Player* player);
u8 Tesseract_PreviewOutfit(void);

#ifdef __cplusplus
}
#endif
