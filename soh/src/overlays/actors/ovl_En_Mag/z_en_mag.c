/*
 * File: z_en_mag.c
 * Overlay: ovl_En_Mag
 * Description: Title Screen Manager & Logo
 */

#include "z_en_mag.h"
#include "soh/ResourceManagerHelpers.h"
#include <string.h>

#define FLAGS (ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED)

void EnMag_Init(Actor* thisx, PlayState* play);
void EnMag_Destroy(Actor* thisx, PlayState* play);
void EnMag_Update(Actor* thisx, PlayState* play);
void EnMag_Draw(Actor* thisx, PlayState* play);

const ActorInit En_Mag_InitVars = {
    ACTOR_EN_MAG,
    ACTORCAT_PROP,
    FLAGS,
    OBJECT_MAG,
    sizeof(EnMag),
    (ActorFunc)EnMag_Init,
    (ActorFunc)EnMag_Destroy,
    (ActorFunc)EnMag_Update,
    (ActorFunc)EnMag_Draw,
    NULL,
};

// #region SOH
typedef enum {
    FONT_TYPE_PAL,
    FONT_TYPE_NTSC,
} FontType;

const char* noControllerMsg[] = {
    "NO CONTROLLER",
    "CONTROLLER FEHLT",
    "MANETTE DEBRANCHEE",
};

static const char* pressStartMsg[] = {
    "PRESS START",
    "DRUCKE START",
    "APPUYEZ SUR START",
};

FontType sFontType;

// #endregion

static s16 sDelayTimer = 0;

void EnMag_Init(Actor* thisx, PlayState* play) {
    EnMag* this = (EnMag*)thisx;
    bool isMQ = ResourceMgr_IsGameMasterQuest();

    YREG(1) = 63;
    YREG(3) = 80;
    YREG(4) = 255;
    YREG(5) = 30;
    YREG(6) = 30;
    YREG(7) = 119;
    YREG(8) = 7;
    YREG(9) = 5;
    YREG(10) = 29;

    VREG(4) = 1;
    VREG(5) = 6;
    VREG(6) = 2;

    this->copyrightAlphaStep = 6;
    this->fadeOutAlphaStep = 10;

    VREG(19) = 99;
    VREG(21) = 9;
    VREG(23) = 10;
    VREG(24) = 8;

    this->effectScroll = 0;
    this->unk_E30C = 0;

    this->effectPrimColor[0] = 0.0f;
    this->effectPrimColor[1] = 100.0f;
    this->effectPrimColor[2] = 170.0f;
    this->effectEnvColor[0] = 0.0f;
    this->effectEnvColor[1] = 100.0f;
    this->effectEnvColor[2] = 0.0f;

    this->effectFadeInTimer = 40;

    this->effectFadeInState = this->effectPrimLodFrac = this->globalState = this->effectAlpha = this->mainAlpha =
        this->subAlpha = this->copyrightAlpha = 0.0f;

    if (gSaveContext.forceRisingButtonAlphas) {
        this->mainAlpha = 210;
        this->subAlpha = 255;
        this->copyrightAlpha = 255;

        this->effectPrimLodFrac = 128.0f;
        this->effectAlpha = 255.0f;

        if (!isMQ) {
            this->effectPrimColor[0] = 255.0f;
            this->effectPrimColor[1] = 255.0f;
            this->effectPrimColor[2] = 170;
            this->effectEnvColor[0] = 255.0f;
            this->effectEnvColor[1] = 100;
        } else {
            this->effectPrimColor[0] = 170;
            this->effectPrimColor[1] = 255.0f;
            this->effectPrimColor[2] = 255.0f;
            this->effectEnvColor[0] = 200.0f;
            this->effectEnvColor[1] = 255.0f;
            this->effectEnvColor[2] = 0;
        }

        gSaveContext.forceRisingButtonAlphas = false;
        this->globalState = MAG_STATE_DISPLAY;
        sDelayTimer = 20;
        gSaveContext.transFadeDuration = 1;
        gSaveContext.transWipeSpeed = 255;
    }

    // Default to PAL if it exists
    if (ResourceMgr_IsPalLoaded()) {
        Font_LoadOrderedFont(&this->font);
        sFontType = FONT_TYPE_PAL;
    } else {
        Font_LoadOrderedFontNTSC(&this->font);
        sFontType = FONT_TYPE_NTSC;
    }

    this->unk_E316 = 0;
    this->unk_E318 = 0;
    this->unk_E31C = 0;
    this->unk_E320 = 0;
}

void EnMag_Destroy(Actor* thisx, PlayState* play) {
}

void EnMag_Update(Actor* thisx, PlayState* play) {
    s32 pad[2];
    EnMag* this = (EnMag*)thisx;
    bool isMQ = ResourceMgr_IsGameMasterQuest();

    if (gSaveContext.fileNum != 0xFEDC) {
        if (this->globalState < MAG_STATE_DISPLAY) {
            if (CHECK_BTN_ALL(play->state.input[0].press.button, BTN_START) ||
                CHECK_BTN_ALL(play->state.input[0].press.button, BTN_A) ||
                CHECK_BTN_ALL(play->state.input[0].press.button, BTN_B)) {

                Audio_PlaySfxGeneral(NA_SE_SY_PIECE_OF_HEART, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);

                this->mainAlpha = 210;
                this->subAlpha = 255;
                this->copyrightAlpha = 255;

                this->effectPrimLodFrac = 128.0f;
                this->effectAlpha = 255.0f;

                if (!isMQ) {
                    this->effectPrimColor[0] = 255.0f;
                    this->effectPrimColor[1] = 255.0f;
                    this->effectPrimColor[2] = 170;
                    this->effectEnvColor[0] = 255.0f;
                    this->effectEnvColor[1] = 100;
                } else {
                    this->effectPrimColor[0] = 170;
                    this->effectPrimColor[1] = 255.0f;
                    this->effectPrimColor[2] = 255.0f;
                    this->effectEnvColor[0] = 200.0f;
                    this->effectEnvColor[1] = 255.0f;
                    this->effectEnvColor[2] = 0;
                }

                this->globalState = MAG_STATE_DISPLAY;
                sDelayTimer = 20;
                gSaveContext.transFadeDuration = 1;
                gSaveContext.transWipeSpeed = 255;
            }
        } else if (this->globalState >= MAG_STATE_DISPLAY) {
            if (sDelayTimer == 0) {
                if (CHECK_BTN_ALL(play->state.input[0].press.button, BTN_START) ||
                    CHECK_BTN_ALL(play->state.input[0].press.button, BTN_A) ||
                    CHECK_BTN_ALL(play->state.input[0].press.button, BTN_B)) {

                    if (play->transitionTrigger != TRANS_TRIGGER_START) {
                        Audio_SetCutsceneFlag(0);

                        Audio_PlaySfxGeneral(NA_SE_SY_PIECE_OF_HEART, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);

                        gSaveContext.gameMode = GAMEMODE_FILE_SELECT;
                        play->transitionTrigger = TRANS_TRIGGER_START;
                        play->transitionType = TRANS_TYPE_FADE_BLACK;
                    }

                    this->copyrightAlphaStep = 15;
                    this->fadeOutAlphaStep = 25;
                    this->globalState = MAG_STATE_FADE_OUT;
                }
            } else {
                sDelayTimer--;
            }
        }
    }

    if (this->globalState == MAG_STATE_FADE_IN) {
        if (this->effectFadeInState == 0) {
            this->effectAlpha += 6.375f;
            this->effectPrimLodFrac += 0.8f;

            this->effectPrimColor[0] += 6.375f;
            this->effectPrimColor[1] += 3.875f;
            this->effectPrimColor[2] += 2.125f;
            this->effectEnvColor[0] += 6.375f;
            this->effectEnvColor[1] += 3.875f;

            this->effectFadeInTimer--;

            if (this->effectFadeInTimer == 0) {
                this->effectPrimLodFrac = 32.0f;
                this->effectAlpha = 255.0f;

                this->effectPrimColor[0] = 255.0f;
                this->effectPrimColor[1] = 255.0f;
                this->effectPrimColor[2] = 255.0f;
                this->effectEnvColor[0] = 255.0f;
                this->effectEnvColor[1] = 255.0f;

                this->effectFadeInTimer = 40;
                this->effectFadeInState = 1;
            }
        } else if (this->effectFadeInState == 1) {
            if (!isMQ) {
                this->effectPrimColor[2] += -2.125f;
                this->effectEnvColor[1] += -3.875f;
            } else {
                this->effectPrimColor[0] += -2.125f;
                this->effectEnvColor[0] += -1.375f;
            }

            this->effectPrimLodFrac += 2.4f;

            this->effectFadeInTimer--;

            if (this->effectFadeInTimer == 0) {
                this->effectPrimLodFrac = 128.0f;

                if (!isMQ) {
                    this->effectPrimColor[2] = 170.0f;
                    this->effectEnvColor[1] = 100.0f;
                } else {
                    this->effectPrimColor[0] = 170.0f;
                    this->effectEnvColor[0] = 200.0f;
                }

                this->effectFadeInTimer = 32;
                this->effectFadeInState = 2;
            }
        }

        if (this->effectAlpha > 160) {
            this->mainAlpha += VREG(5);
            if (this->mainAlpha >= 210.0f) {
                this->mainAlpha = 210.0f;
            }

            if (this->mainAlpha >= 210) {
                this->subAlpha += VREG(6);
                if (this->subAlpha >= 255.0f) {
                    this->subAlpha = 255.0f;
                }

                if (this->subAlpha >= 200) {
                    this->copyrightAlpha += this->copyrightAlphaStep;
                    if (this->copyrightAlpha >= 255.0f) {
                        this->copyrightAlpha = 255.0f;
                        this->globalState = MAG_STATE_DISPLAY;
                        sDelayTimer = 20;
                    }
                }
            }
        }
    } else if (this->globalState == MAG_STATE_FADE_OUT) {
        this->effectAlpha -= this->fadeOutAlphaStep;
        if (this->effectAlpha < 0.0f) {
            this->effectAlpha = 0.0f;
        }

        this->mainAlpha -= this->fadeOutAlphaStep;
        if (this->mainAlpha < 0.0f) {
            this->mainAlpha = 0.0f;
        }

        this->subAlpha -= this->fadeOutAlphaStep;
        if (this->subAlpha < 0.0f) {
            this->subAlpha = 0.0f;
        }

        this->copyrightAlpha -= this->copyrightAlphaStep;
        if (this->copyrightAlpha < 0.0f) {
            this->copyrightAlpha = 0.0f;
            this->globalState = MAG_STATE_POST_DISPLAY;
        }
    }

    if (this->globalState == MAG_STATE_INITIAL) {
        if (Flags_GetEnv(play, 3)) {
            this->effectFadeInTimer = 40;
            this->globalState = MAG_STATE_FADE_IN;
        }
    } else if (this->globalState == MAG_STATE_DISPLAY) {
        if (Flags_GetEnv(play, 4)) {
            this->globalState = MAG_STATE_FADE_OUT;
        }
    }
}

static const ALIGN_ASSET(2) char sTitleOlderLink[] = "__OTR__textures/tesseract/TitleOlderLink";
static const ALIGN_ASSET(2) char sTitleWordmark[] = "__OTR__textures/tesseract/TitleWordmark";
static const ALIGN_ASSET(2) char sTitlePressStart[] = "__OTR__textures/tesseract/TitlePressStart";

// Texture rectangles use the centered 320 x 240 canvas at both 4:3 and wider aspect ratios.
static void EnMag_DrawTitleTexture(Gfx** gfxP, const char* texture, s16 x, s16 y, s16 width, s16 height, s16 scale,
                                   u8 alpha) {
    Gfx* gfx = *gfxP;
    s16 texWidth = width * scale;
    s16 texHeight = height * scale;

    Gfx_SetupDL_39Ptr(&gfx);
    gDPSetAlphaCompare(gfx++, G_AC_NONE);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, alpha);
    gDPSetTileCustom(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_32b, texWidth, texHeight, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                     G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gDPSetTextureImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_32b, texWidth, texture);
    gDPLoadSync(gfx++);
    gDPLoadTile(gfx++, G_TX_LOADTILE, 0, 0, (texWidth - 1) << 2, (texHeight - 1) << 2);
    gSPTextureRectangle(gfx++, x << 2, y << 2, (x + width) << 2, (y + height) << 2, G_TX_RENDERTILE, 0, 0,
                        scale << 10, scale << 10);
    *gfxP = gfx;
}

void EnMag_DrawBackdrop(PlayState* play, Gfx** gfxP) {
    EnMag* this = (EnMag*)Actor_Find(&play->actorCtx, ACTOR_EN_MAG, ACTORCAT_PROP);

    if (this == NULL || this->actor.init != NULL || this->globalState == MAG_STATE_POST_DISPLAY) {
        return;
    }

    f32 alpha = 221.0f + 23.0f * Math_CosS(gSaveContext.skyboxTime - 0x8000);
    if (this->globalState == MAG_STATE_FADE_OUT) {
        alpha *= this->effectAlpha / 255.0f;
    }
    if (alpha >= 1.0f) {
        EnMag_DrawTitleTexture(gfxP, sTitleOlderLink, 57, 0, 196, 146, 2, (u8)alpha);
    }
}

void EnMag_DrawCharTexture(Gfx** gfxP, u8* texture, s32 rectLeft, s32 rectTop) {
    Gfx* gfx = *gfxP;

    YREG(0) = 1024.0f / (YREG(1) / 100.0f);
    YREG(2) = 16.0f * (YREG(1) / 100.0f);

    gDPLoadTextureBlock_4b(gfx++, texture, G_IM_FMT_I, 16, 16, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                           G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSPTextureRectangle(gfx++, rectLeft << 2, rectTop << 2, (rectLeft + YREG(2)) << 2, (rectTop + YREG(2)) << 2,
                        G_TX_RENDERTILE, 0, 0, YREG(0), YREG(0));

    *gfxP = gfx;
}

// #region SOH - Translate Title Screen
bool EnMag_ShouldDrawNoController(Font* font, Gfx** gfxP, bool isActualText) {
    if (!CVarGetInteger(CVAR_SETTING("TitleScreenTranslation"), 0) || !ResourceMgr_IsPalLoaded()) {
        return true;
    }
    Gfx* gfx = *gfxP;
    u8 language = (gSaveContext.language == LANGUAGE_JPN) ? LANGUAGE_ENG : gSaveContext.language;
    s32 length = strlen(noControllerMsg[language]);
    u16 rectLeft = VREG(19) + ((length - 13) * -3);
    u16 rectTop = YREG(10) + 171;
    s32 i;

    if (!isActualText) {
        rectLeft++;
        rectTop++;
    }

    if (sFontType != FONT_TYPE_PAL) {
        Font_LoadOrderedFont(font);
        sFontType = FONT_TYPE_PAL;
    }

    for (i = 0; i < length; i++) {
        EnMag_DrawCharTexture(&gfx, font->fontBuf + (noControllerMsg[language][i] - '\x37') * FONT_CHAR_TEX_SIZE,
                              rectLeft, rectTop);
        if (noControllerMsg[language][i] == ' ') {
            rectLeft += VREG(23);
        } else {
            rectLeft += VREG(21);
        }
    }

    *gfxP = gfx;
    return false;
}

static bool EnMag_DrawTranslatedPressStart(Font* font, Gfx** gfxP, u8 alpha) {
    u8 language = gSaveContext.language;
    if (!CVarGetInteger(CVAR_SETTING("TitleScreenTranslation"), 0) || !ResourceMgr_IsPalLoaded() ||
        (language != LANGUAGE_GER && language != LANGUAGE_FRA)) {
        return false;
    }

    if (sFontType != FONT_TYPE_PAL) {
        Font_LoadOrderedFont(font);
        sFontType = FONT_TYPE_PAL;
    }

    Gfx* gfx = *gfxP;
    const char* message = pressStartMsg[language];
    Gfx_SetupDL_39Ptr(&gfx);
    gDPSetAlphaCompare(gfx++, G_AC_NONE);
    gDPSetCombineMode(gfx++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    for (s32 shadow = 1; shadow >= 0; shadow--) {
        s16 left = 144 + shadow;
        gDPPipeSync(gfx++);
        gDPSetPrimColor(gfx++, 0, 0, shadow ? 9 : 238, shadow ? 12 : 226, shadow ? 22 : 197, alpha);
        for (const char* letter = message; *letter != '\0'; letter++) {
            if (*letter != ' ') {
                EnMag_DrawCharTexture(&gfx, font->fontBuf + (*letter - '\x37') * FONT_CHAR_TEX_SIZE, left, 200 + shadow);
            }
            left += *letter == ' ' ? YREG(9) : YREG(8);
        }
    }
    *gfxP = gfx;
    return true;
}
// #endregion

static void EnMag_DrawInner(Actor* thisx, Gfx** gfxP) {
    static s16 textFadeDirection = 0;
    static s16 textFadeTimer = 0;
    static u8 noControllerFontIndices[2][12] = {
        { 0x17, 0x18, 0x0C, 0x18, 0x17, 0x1D, 0x1B, 0x18, 0x15, 0x15, 0x0E, 0x1B },
        { 0xB8, 0xB9, 0xAD, 0xB9, 0xB8, 0xBE, 0xBC, 0xB9, 0xB6, 0xB6, 0xAF, 0xBC },
    };
    EnMag* this = (EnMag*)thisx;
    Font* font = &this->font;
    Gfx* gfx = *gfxP;

    if (this->mainAlpha > 0.0f) {
        u8 alpha = (u8)(this->mainAlpha * (255.0f / 210.0f));
        EnMag_DrawTitleTexture(&gfx, sTitleWordmark, 143, 139, 106, 48, 4, alpha);
    }

    if (gSaveContext.fileNum == 0xFEDC) {
        // Draw "NO CONTROLLER" Text
        s16 textAlpha = CLAMP_MAX(textFadeTimer * 10, 255);
        u16 rectLeft;
        u16 i;

        Gfx_SetupDL_39Ptr(&gfx);
        gDPSetAlphaCompare(gfx++, G_AC_NONE);

        // Text Shadow
        gDPPipeSync(gfx++);
        gDPSetCombineLERP(gfx++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE,
                          0);
        gDPSetPrimColor(gfx++, 0, 0, 0, 0, 0, textAlpha);

        if (EnMag_ShouldDrawNoController(font, &gfx, false)) {
            rectLeft = VREG(19) + 1;
            for (i = 0; i < ARRAY_COUNT(noControllerFontIndices[sFontType]); i++) {
                EnMag_DrawCharTexture(&gfx, font->fontBuf + noControllerFontIndices[sFontType][i] * FONT_CHAR_TEX_SIZE,
                                      rectLeft, YREG(10) + 172);
                rectLeft += VREG(21);
                if (i == 1) {
                    rectLeft += VREG(23);
                }
            }
        }

        // Actual Text
        gDPPipeSync(gfx++);
        gDPSetPrimColor(gfx++, 0, 0, 100, 255, 255, textAlpha);

        if (EnMag_ShouldDrawNoController(font, &gfx, true)) {
            rectLeft = VREG(19);
            for (i = 0; i < ARRAY_COUNT(noControllerFontIndices[sFontType]); i++) {
                EnMag_DrawCharTexture(&gfx, font->fontBuf + noControllerFontIndices[sFontType][i] * FONT_CHAR_TEX_SIZE,
                                      rectLeft, YREG(10) + 171);
                rectLeft += VREG(21);
                if (i == 1) {
                    rectLeft += VREG(23);
                }
            }
        }
    } else if (this->copyrightAlpha > 0.0f) {
        u8 alpha = (u8)this->copyrightAlpha;
        if (!EnMag_DrawTranslatedPressStart(font, &gfx, alpha)) {
            EnMag_DrawTitleTexture(&gfx, sTitlePressStart, 144, 200, 34, 8, 4, alpha);
        }
    }

    if (textFadeDirection != 0) {
        if (--textFadeTimer == 0) {
            textFadeDirection = 0;
        }
    } else {
        if (++textFadeTimer >= 26) {
            textFadeDirection = 1;
        }
    }

    *gfxP = gfx;
}

void EnMag_Draw(Actor* thisx, PlayState* play) {
    s32 pad;
    Gfx* gfx;
    Gfx* gfxRef;

    OPEN_DISPS(play->state.gfxCtx);

    gfxRef = POLY_OPA_DISP;
    gfx = Graph_GfxPlusOne(gfxRef);
    gSPDisplayList(OVERLAY_DISP++, gfx);

    EnMag_DrawInner(thisx, &gfx);

    gSPEndDisplayList(gfx++);
    Graph_BranchDlist(gfxRef, gfx);
    POLY_OPA_DISP = gfx;

    CLOSE_DISPS(play->state.gfxCtx);
}
