#include "Wallet.h"
#include "global.h"

u32 Tesseract_GetRupees(void) {
    return gSaveContext.ship.tesseract.rupees;
}

void Tesseract_SyncWallet(void) {
    if (gSaveContext.ship.tesseractEnabled) {
        // Original shops read the balance available at the current wallet tier.
        u32 capacity = IS_RANDO && !Flags_GetRandomizerInf(RAND_INF_HAS_WALLET) ? 0 : CUR_CAPACITY(UPG_WALLET);
        u32 balance = Tesseract_GetRupees();
        gSaveContext.rupees = (s16)MIN(balance, capacity);
        gSaveContext.rupeeAccumulator = 0;
    }
}

s32 Tesseract_ChangeRupees(s64 delta) {
    if (!gSaveContext.ship.tesseractEnabled) {
        return 0;
    }
    s64 balance = Tesseract_GetRupees();
    if (delta < -balance) {
        return 0;
    }
    s32 change = (s32)MIN(delta, (s64)TESSERACT_RUPEE_CAP - balance);
    gSaveContext.ship.tesseract.rupees = (u32)(balance + change);
    Tesseract_SyncWallet();
    return change;
}
