#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TESS_EVENT_FOREST_GOBLIN,
    TESS_EVENT_FIRE_RESCUE,
    TESS_EVENT_JABU_UNDERWAY,
    TESS_EVENT_GARDEN_RESCUE,
    TESS_EVENT_GARDEN_CACHE,
    TESS_EVENT_ROOT_CAMPSITE,
    TESS_EVENT_CART_GOBLIN,
    TESS_EVENT_LOADING_FIGHT,
    TESS_EVENT_LIFT_DELVER,
    TESS_EVENT_SLAG_GOBLIN,
    TESS_EVENT_FORGE_CACHE,
    TESS_EVENT_DOCK_RESCUE,
    TESS_EVENT_LEDGE_DELVER,
    TESS_EVENT_SPILLWAY_CAMPSITE,
    TESS_EVENT_CRYPT_FIGHT,
    TESS_EVENT_MEMORIAL_CACHE,
    TESS_EVENT_REFUGE_DELVER,
    TESS_EVENT_LOOKOUT_CAMPSITE,
    TESS_EVENT_COUNT
} TesseractDungeonEvent;

typedef enum {
    TESS_EVENT_AVAILABLE,
    TESS_EVENT_ACTIVE,
    TESS_EVENT_WON,
    TESS_EVENT_LOST,
    TESS_EVENT_UNASSISTED
} TesseractDungeonEventResult;

u8 Tesseract_DungeonEventOutcome(u8 placement);
bool Tesseract_DungeonEventOffered(u8 placement);
Actor* Tesseract_DungeonEventContact(u8 placement);
bool Tesseract_BranchEventPosition(PlayState* play, u8 placement, Vec3f* position);
bool Tesseract_BranchEventDestination(PlayState* play, u8 placement, Vec3f* position);
bool Tesseract_BranchSafeGround(PlayState* play, Vec3f* position);
bool Tesseract_IsEventTarget(const Actor* actor);
Actor* Tesseract_FindEventTarget(PlayState* play, Actor* origin);
bool Tesseract_EventWindingUp(const Actor* actor);

#ifdef __cplusplus
}
#endif
