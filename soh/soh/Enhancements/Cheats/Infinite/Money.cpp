#include "soh/Enhancements/Tesseract/Wallet.h"
#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "z64save.h"
#include "variables.h"
#include "macros.h"
extern SaveContext gSaveContext;
extern s32 Flags_GetRandomizerInf(RandomizerInf flag);
}

#define CVAR_INFINITE_MONEY_NAME CVAR_CHEAT("InfiniteMoney")
#define CVAR_INFINITE_MONEY_DEFAULT 0
#define CVAR_INFINITE_MONEY_VALUE CVarGetInteger(CVAR_INFINITE_MONEY_NAME, CVAR_INFINITE_MONEY_DEFAULT)

void OnGameFrameUpdateInfiniteMoney() {
    if (!GameInteractor::IsSaveLoaded(true) || (IS_RANDO && !Flags_GetRandomizerInf(RAND_INF_HAS_WALLET))) {
        return;
    }

    if (gSaveContext.ship.tesseractEnabled) {
        u32 capacity = CUR_CAPACITY(UPG_WALLET);
        if (Tesseract_GetRupees() < capacity) {
            Tesseract_ChangeRupees(capacity - Tesseract_GetRupees());
        }
    } else {
        gSaveContext.rupees = CUR_CAPACITY(UPG_WALLET);
    }
}

void RegisterInfiniteMoney() {
    COND_HOOK(OnGameFrameUpdate, CVAR_INFINITE_MONEY_VALUE, OnGameFrameUpdateInfiniteMoney);
}

static RegisterShipInitFunc initFunc(RegisterInfiniteMoney, { CVAR_INFINITE_MONEY_NAME });
