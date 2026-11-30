#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TESS_GEAR_FOREST, TESS_GEAR_FIRE, TESS_GEAR_WATER, TESS_GEAR_SPIRIT, TESS_GEAR_SHADOW, TESS_GEAR_LIGHT,
    TESS_GEAR_REGION_COUNT
} TesseractGearRegion;
bool Tesseract_AwardGear(PlayState* play, u16 rewardId, u8 region, bool named);
s32 Tesseract_GearBonus(u8 fighter, u8 stat);
s32 Tesseract_GearResistance(u8 fighter, u8 affinity);
s32 Tesseract_GearArmor(u8 fighter);
s32 Tesseract_GearStagger(u8 fighter);

#ifdef __cplusplus
}
#endif
