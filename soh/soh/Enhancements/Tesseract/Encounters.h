#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TESS_CREATURE_ORDINARY = 0,
    TESS_CREATURE_FLEET = 1,
    TESS_CREATURE_BOUNDING = 2,
    TESS_CREATURE_SKITTERING = 3,
    TESS_CREATURE_CHARGING = 4,
    TESS_CREATURE_CIRCLING = 5,
    TESS_CREATURE_RETREATING = 6,
    TESS_CREATURE_CORNERING = 7,
    TESS_CREATURE_RELENTLESS = 8,
    TESS_CREATURE_CREEPING = 9,
    TESS_CREATURE_WAYWARD = 10,
    TESS_CREATURE_TOWERING = 11,
    TESS_CREATURE_DIMINUTIVE = 12,
    TESS_CREATURE_HULKING = 13,
    TESS_CREATURE_ANCHORFOOT = 14,
    TESS_CREATURE_LIGHTFOOT = 15,
    TESS_CREATURE_LONGARMED = 16,
    TESS_CREATURE_LOWGUARD = 17,
    TESS_CREATURE_HIGHGUARD = 18,
    TESS_CREATURE_BROADSIDE = 19,
    TESS_CREATURE_NEEDLEPOINT = 20,
    TESS_CREATURE_SECOND_BELL = 101,
    TESS_CREATURE_BROKEN_TEETH = 102,
    TESS_CREATURE_FALLING_LEAF = 103,
    TESS_CREATURE_LONG_SHADOW = 104,
    TESS_CREATURE_SPLINTERS = 105,
    TESS_CREATURE_BRIAR_PATCH = 106,
    TESS_CREATURE_OPEN_GRATE = 107,
    TESS_CREATURE_STONE_RAIN = 108,
    TESS_CREATURE_RETURNING_SPARKS = 109,
    TESS_CREATURE_CRACKED_FLOOR = 110,
} TesseractCreatureAffix;

#define TESS_CREATURE_DIMINUTIVE_SCALE 0.80f

void Tesseract_MarkNativeDarkLink(const PlayState* play, const Actor* illusionRoom, const Actor* darkLink);
f32 Tesseract_ScaleEncounterDamage(const Actor* attacker, const Actor* defender, f32 damage);
f32 Tesseract_EncounterTravelSpeed(const Actor* actor);
TesseractCreatureAffix Tesseract_CreatureAffix(const Actor* actor);
bool Tesseract_CreatureLegacy(const Actor* actor);
void Tesseract_CreatureTell(PlayState* play, Actor* actor);
bool Tesseract_CreatureLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance);
bool Tesseract_CreatureFlightLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance);
bool Tesseract_CreatureSwingClear(PlayState* play, const Actor* actor, const Sphere16* sphere);
void Tesseract_CreatureProjectileImpact(PlayState* play, const Vec3f* impact, const Actor* target);
bool Tesseract_CreatureSkitter(PlayState* play, const Actor* actor, s16* yaw);
void Tesseract_CreatureHazard(PlayState* play, Actor* actor, s16 yaw);
void Tesseract_UpdateCreatureHazards(PlayState* play, Actor* actor);
f32 Tesseract_CreatureTerrainSpeed(PlayState* play, const Actor* fighter);

#ifdef __cplusplus
}
#endif
