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
u8 Tesseract_ClearOwnedOutfits(int slot);
u8 Tesseract_ClearMode(int slot);
const char* Tesseract_ModeLabel(u8 mode);
bool Tesseract_PrepareFirstCampaign(int destination, u8 lead, u8 outfit, u8 mode, const char* seed,
                                    const TesseractDifficulty* difficulty);
bool Tesseract_PrepareNewCycle(int source, int destination, u8 lead, u8 outfit, const char* seed);
bool Tesseract_CampaignSaved(int slot);
bool Tesseract_ValidSeed(const char* seed);
void Tesseract_GenerateSeedText(char* seed);
bool Tesseract_StartSeedGeneration(const char* seed);
bool Tesseract_SeedReady(const char* seed);
void Tesseract_DiscardPreset(void);
const char* Tesseract_CurrentSeedText(void);
void Tesseract_PresetGenerationStarted(void);
void Tesseract_PresetGenerationFinished(bool succeeded);
bool Tesseract_GeneratingPreset(void);
bool Tesseract_InSeedSetup(void);
void Tesseract_LeaveSeedSetup(void);
void Tesseract_MarkFinale(PlayState* play);

#ifdef __cplusplus
}
#endif
