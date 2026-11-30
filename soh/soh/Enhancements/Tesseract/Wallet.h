#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TESSERACT_RUPEE_CAP 999999999U

u32 Tesseract_GetRupees(void);
s32 Tesseract_ChangeRupees(s64 delta);
void Tesseract_SyncWallet(void);

#ifdef __cplusplus
}
#endif
