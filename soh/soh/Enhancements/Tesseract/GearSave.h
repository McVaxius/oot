#pragma once

#include <nlohmann/json_fwd.hpp>
#include "tesseract_gear.h"
void Tesseract_LoadGear(const nlohmann::json& data, TesseractGearState& out);
void Tesseract_SaveGear(nlohmann::json& data, const TesseractGearState& state);
