#pragma once

#include <nlohmann/json_fwd.hpp>
#include "tesseract_gear.h"
#include "z64save.h"
#include <vector>

struct TesseractRepeatablePending {
    std::vector<TesseractGearCopy> copies;
    std::vector<TesseractClearRecord> clears;
};

TesseractRepeatablePending& Tesseract_ActivePending();
void Tesseract_LoadGear(const nlohmann::json& data, TesseractGearState& out,
                       TesseractRepeatablePending* repeatable = nullptr);
void Tesseract_SaveGear(nlohmann::json& data, const TesseractGearState& state);
