#pragma once

#include "z64.h"
#include <cstddef>

struct TesseractRegionSummary {
    const char* market;
    const char* landmark;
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

struct TesseractEventPartyMember {
    const char* name;
    const char* opening;
};

std::size_t Tesseract_RegionCount();
bool Tesseract_GetRegionSummary(u8 region, u8 good, TesseractRegionSummary* out);
bool Tesseract_JobAllowsEvent(u8 placement);
const TesseractEventPartyMember* Tesseract_GetAssignedEventPartyMember(u8 placement);
void Tesseract_OnDungeonEventResolved(u8 placement, u8 outcome);
