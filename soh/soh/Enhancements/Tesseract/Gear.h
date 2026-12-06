#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TESS_GEAR_FOREST, TESS_GEAR_FIRE, TESS_GEAR_WATER, TESS_GEAR_SPIRIT, TESS_GEAR_SHADOW, TESS_GEAR_LIGHT,
    TESS_GEAR_REGION_COUNT
} TesseractGearRegion;
s32 Tesseract_GearBonus(u8 fighter, u8 stat);
s32 Tesseract_GearResistance(u8 fighter, u8 affinity);
s32 Tesseract_GearArmor(u8 fighter);
s32 Tesseract_GearStagger(u8 fighter);
f32 Tesseract_GearFootSpeed(u8 fighter);
s32 Tesseract_GearOwnPotionHeal(s32 amount);

#ifdef __cplusplus
}
#endif
