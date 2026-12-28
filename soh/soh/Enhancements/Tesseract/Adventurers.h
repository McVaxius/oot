#pragma once

#include "z64.h"
#include <cstddef>

struct TesseractRegionSummary {
    const char* market;
    const char* party;
    const char* product;
    const char* destination;
    const char* job;
    const char* status;
    const char* marketCause;
    u16 buyPrice;
    u16 sellPrice;
    u8 stock;
    u8 bundle;
};

std::size_t Tesseract_RegionCount();
bool Tesseract_GetRegionSummary(u8 region, TesseractRegionSummary* out);
void Tesseract_OnDungeonEventResolved(u8 placement, u8 outcome);
