#pragma once

#include "z64save.h"

struct PlayState;

#ifdef __cplusplus
extern "C" {
#endif

#define TESSERACT_NEW_RUN_RULES_VERSION 190

void Tesseract_InitCampaign(u8 lead, u8 outfit);
void Tesseract_InitRun(u8 lead, u8 outfit, u8 mode, const char* seed);
void Tesseract_DefaultCampaign(TesseractCampaign* out, u8 lead, u8 outfit);
void Tesseract_InheritCampaign(const TesseractCampaign* source);
void Tesseract_RestoreLegacySages(void);
bool Tesseract_HasRecruit(u8 recruit);
bool Tesseract_UnlockRecruit(u8 recruit);
bool Tesseract_CanRecruitCounterpart(void);
bool Tesseract_IsInParty(u8 recruit);
bool Tesseract_SetPartySlot(u8 slot, u8 recruit);
bool Tesseract_SetOutfit(u8 outfit);
bool Tesseract_CanUseTactic(u8 recruit, u8 tactic);
bool Tesseract_SetTacticRule(u8 recruit, u8 row, u8 tactic, u8 target, u8 action);
bool Tesseract_IsRedPotionOrder(u8 recruit, u8 tactic, u8 target, u8 action);
bool Tesseract_IsReviveOrder(u8 recruit, u8 tactic, u8 target, u8 action);
bool Tesseract_ValidTacticRule(u8 recruit, u8 tactic, u8 target, u8 action);
u8 Tesseract_RedPotionStock(void);
bool Tesseract_AssignRedPotion(bool assigned);
bool Tesseract_UseRedPotion(struct PlayState* play, u8 provider, u8 recipient);
u8 Tesseract_BottleFairyOwner(u8 slot);
bool Tesseract_HasAssignedFairy(u8 fighter);
u8 Tesseract_UnassignedFairyStock(void);
bool Tesseract_AssignFairy(u8 fighter, bool assigned);
bool Tesseract_ConsumeFighterFairy(struct PlayState* play, u8 fighter);

#ifdef __cplusplus
}
#endif
