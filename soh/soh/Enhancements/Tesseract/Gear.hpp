#pragma once

#include "Gear.h"
#include <string>

namespace TesseractGear {
enum Effect { None, Strength, Dexterity, Intelligence, Wisdom, Stamina, Armor, Stagger, FireWard, SpellWard, Interrupt,
              EffectCount };
struct Item {
    const char* name;
    u8 slot;
    u16 wearers;
    u8 effect;
    bool twoHanded;
};
struct Quote {
    u32 base, basePremium, affixPremium;
    u32 Total() const { return base + basePremium + affixPremium; }
};
extern const Item Catalog[TESS_GEAR_BASE_COUNT];
extern const char* const Tiers[7];
extern const char* const Effects[EffectCount];
extern const char* const Slots[TESS_GEAR_SLOT_COUNT];
bool Eligible(u8 fighter, u8 base);
bool Recruited(u8 fighter);
const char* FighterName(u8 fighter);
int Count(u8 base);
int Tier(const TesseractGearCopy& copy);
std::string Detail(const TesseractGearCopy& copy);
std::string Value(u32 value);
Quote SaleQuote(const TesseractGearCopy& copy, int merchant);
u32 BuyBase(u8 base);
bool Equip(u32 id, u8 fighter, u8 slot);
bool Unequip(u32 id);
bool Lock(u32 id);
bool Sell(u32 id, int merchant);
bool Buy(int listing, u32 discard);
bool ResolvePending(int claim, int roll, u32 discard, bool keep);
void PrepareOffers(PlayState* play, int merchant);
TesseractGearCopy* Find(u32 id);
TesseractGearCopy* Worn(u8 fighter, u8 slot);
const char* LastReward();
} // namespace TesseractGear
