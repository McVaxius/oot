#pragma once

#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

bool Tesseract_IsEventTarget(const Actor* actor);
Actor* Tesseract_FindEventTarget(PlayState* play, Actor* origin);
bool Tesseract_EventWindingUp(const Actor* actor);

#ifdef __cplusplus
}
#endif
