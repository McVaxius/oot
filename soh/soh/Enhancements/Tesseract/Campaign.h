#pragma once

#include "z64save.h"

struct PlayState;

#ifdef __cplusplus
extern "C" {
#endif

#define TESSERACT_NEW_RUN_RULES_VERSION 190

void Tesseract_DefaultDifficulty(TesseractDifficulty* out);
u8 Tesseract_RuleChoice(const TesseractDifficulty* rules, u8 rule);
u8 Tesseract_DifficultyScore(const TesseractDifficulty* rules);
const char* Tesseract_DifficultyRank(const TesseractDifficulty* rules);
const char* Tesseract_RuleLabel(u8 rule);
const char* Tesseract_RuleValue(const TesseractDifficulty* rules, u8 rule);
s32 Tesseract_ScaleRuleValue(s32 value, u8 rule);
u32 Tesseract_ClearCount(const TesseractCampaign* campaign);
const TesseractClearRecord* Tesseract_GetClear(u32 index);
bool Tesseract_SavePartyPreset(u8 slot);
bool Tesseract_ApplyPartyPreset(u8 slot);
const char* Tesseract_PartyPresetConflict(const TesseractPartyPreset* preset);

void Tesseract_InitCampaign(u8 lead, u8 outfit);
void Tesseract_InitRun(u8 lead, u8 outfit, u8 mode, const char* seed);
void Tesseract_DefaultCampaign(TesseractCampaign* out, u8 lead, u8 outfit);
void Tesseract_InheritCampaign(const TesseractCampaign* source);
void Tesseract_RestoreLegacySages(void);
bool Tesseract_HasRecruit(u8 recruit);
bool Tesseract_ShowZeldaIdentity(void);
bool Tesseract_UnlockRecruit(u8 recruit);
bool Tesseract_CanRecruitCounterpart(void);
bool Tesseract_IsInParty(u8 recruit);
bool Tesseract_SetPartySlot(u8 slot, u8 recruit);
bool Tesseract_SetOutfit(u8 outfit);
static inline bool Tesseract_IsBurstAction(u8 action) {
    return action >= TESS_ACTION_BURST_ANY && action <= TESS_ACTION_BURST_BOSS;
}

bool Tesseract_CanUseTactic(u8 recruit, u8 tactic);
bool Tesseract_CanEditTacticCondition(u8 recruit, u8 tactic);
const char* Tesseract_TacticEditConflict(u8 recruit, u8 tactic, u8 target, u8 action);
bool Tesseract_SetTacticRule(u8 recruit, u8 row, u8 tactic, u8 target, u8 action);
bool Tesseract_IsRedPotionOrder(u8 recruit, u8 tactic, u8 target, u8 action);
bool Tesseract_IsReviveOrder(u8 recruit, u8 tactic, u8 target, u8 action);
bool Tesseract_ValidTacticRule(u8 recruit, u8 tactic, u8 target, u8 action);
u8 Tesseract_RedPotionStock(void);
void Tesseract_SetBottleContents(struct PlayState* play, u8 slot, u8 item);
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
