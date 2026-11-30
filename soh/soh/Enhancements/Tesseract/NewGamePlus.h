#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

// Source choices are original slot indices. The selected destination is always an empty slot.
void Tesseract_RefreshClearFiles(int destination);
bool Tesseract_IsClearSource(int slot);
u32 Tesseract_ClearPurse(int slot);
u32 Tesseract_ClearCycle(int slot);
// An unavailable source or the first campaign selection uses the new-file appearance.
void Tesseract_ClearAppearance(int slot, u8* lead, u8* outfit);
bool Tesseract_PrepareNewCycle(int source, int destination, u8 lead, u8 outfit);
bool Tesseract_NewCycleSaved(int slot);
bool Tesseract_StartSeedGeneration(void);
bool Tesseract_SeedReady(void);
const char* Tesseract_InputSeed(void);
const char* Tesseract_GeneratedSeed(void);
const char* Tesseract_CurrentSeedText(void);
u32 Tesseract_CampaignSeed(void);
void Tesseract_PresetGenerationStarted(void);
void Tesseract_PresetGenerationFinished(bool succeeded);
bool Tesseract_GeneratingPreset(void);
bool Tesseract_InSeedSetup(void);
void Tesseract_LeaveSeedSetup(void);
void Tesseract_MarkFinale(PlayState* play);

#ifdef __cplusplus
}
#endif
