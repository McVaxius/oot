#pragma once

#include <libultraship/libultra.h>

typedef enum {
    TESS_ITEM_NONE, TESS_FIELD_SWORD, TESS_SCOUT_BLADE, TESS_SCOUT_BOW, TESS_GUARD_HAMMER, TESS_SCOUT_SPEAR,
    TESS_CHANNELING_ROD, TESS_FAIRY_BOW, TESS_FORGE_HAMMER, TESS_WATER_TETHER, TESS_DUNE_SCIMITAR,
    TESS_FAIRY_FOCUS, TESS_NEEDLE_SET, TESS_FORGE_GREATBLADE, TESS_TRAILKEEPER_SHIELD, TESS_KITE_SHIELD,
    TESS_REED_BUCKLER, TESS_PARRY_KNIFE, TESS_PRISM_FOCUS, TESS_STAR_LENS, TESS_SPIRIT_MIRROR, TESS_SMOKE_KIT,
    TESS_TRAVELER_HOOD, TESS_FORGE_HELM, TESS_SPIRIT_CIRCLET, TESS_FIELD_COAT, TESS_FORGE_PLATE,
    TESS_WARD_MANTLE, TESS_LEATHER_WRAPS, TESS_FOCUS_BANDS, TESS_FORGE_GAUNTLETS, TESS_TRAIL_BOOTS,
    TESS_SURESTEP_GREAVES, TESS_REED_SANDALS, TESS_SHADOW_TREADS, TESS_FAIRY_ANKLETS, TESS_THORN_GUARD,
    TESS_QUICKSILVER_WRAP, TESS_STILLWATER_BAND, TESS_ECHO_PENDANT, TESS_RANCH_BELL, TESS_IRON_KNOT,
    TESS_FIELD_BEAD, TESS_RANCH_CROOK, TESS_GRAVE_SPADE, TESS_GRAVE_LANTERN, TESS_GEAR_BASE_COUNT
} TesseractGearBase;

typedef enum {
    TESS_MAIN_HAND, TESS_OFF_HAND, TESS_HEAD, TESS_BODY, TESS_HANDS, TESS_FEET,
    TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO, TESS_GEAR_SLOT_COUNT
} TesseractGearSlot;

enum { TESS_GEAR_CAP = 10, TESS_GEAR_CLAIMS = 128, TESS_GEAR_OFFERS = 6 };
enum { TESS_GEAR_NAMED_ROOMS = 3, TESS_GEAR_FINALE_CLAIM = 127 };
typedef struct {
    u32 id; // Zero denotes an empty inventory cell. IDs remain stable when the item changes hands.
    u8 base;
    s8 affix[3]; // Positive or negative effect IDs; zero terminates the roll.
    u8 tier[3];
    u8 wearer; // Fighter ID plus one; zero means unequipped.
    u8 slot;
    u8 locked;
    u8 artifact;
    u8 prefix; // Saved equipment prefix ID; zero when the copy has none.
    u8 suffix; // Saved equipment suffix ID; zero when the copy has none.
    u8 thirdCupSuccesses; // Confirmed paid support casts on this copy, modulo three.
} TesseractGearCopy;
typedef struct {
    TesseractGearCopy copy;
    u32 price;
    u8 sold;
} TesseractGearOffer;
struct TesseractRepeatablePending;
typedef struct {
    TesseractGearCopy owned[TESS_GEAR_BASE_COUNT][TESS_GEAR_CAP];
    TesseractGearCopy pending[TESS_GEAR_CLAIMS][2];
    struct TesseractRepeatablePending* repeatable;
    TesseractGearOffer offers[TESS_GEAR_OFFERS];
    u8 claims[TESS_GEAR_CLAIMS];
    u8 questBase[TESS_GEAR_BASE_COUNT];
    u32 lastId;
    u32 ordinaryDefeats;
    u32 namedDefeats[TESS_GEAR_NAMED_ROOMS];
    u8 namedLeadDefeated;
} TesseractGearState;
