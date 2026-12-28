#include "Appearance.h"
#include "Campaign.h"
#include "Wallet.h"
#include "soh/SaveManager.h"

extern "C" {
#include "global.h"
}

namespace {
enum Family : u8 { Forest, Ranch, Mountain, Water, Work, Desert, Mystic, Spectral, Fairy };

constexpr Family families[] = {
    Forest, Mystic, Forest, Mountain, Water, Desert, Desert, Mystic, Mountain, Fairy, Forest,
    Forest, Forest, Forest, Ranch, Ranch, Ranch, Ranch,
    Mountain, Mountain, Mountain, Water, Water, Water,
    Spectral, Ranch, Work, Work, Water, Mystic, Work, Work, Spectral, Mystic, Ranch,
    Desert, Desert, Desert, Forest, Forest, Ranch, Work, Mystic, Spectral, Spectral, Water, Desert,
};
static_assert(ARRAY_COUNT(families) == TESS_RECRUIT_COUNT);

struct OutfitFamily {
    const char* look;
    const char* accessory;
    Color_RGB8 cloth;
    Color_RGB8 trim;
    u16 cost;
};

constexpr OutfitFamily styles[] = {
    { "Forest patrol", "Amber leaf pin", { 59, 109, 73 }, { 233, 185, 86 }, 60 },
    { "Ranch bandanna", "Brass trail tag", { 164, 68, 48 }, { 238, 198, 111 }, 55 },
    { "Quarry wrap", "Copper clasp", { 111, 59, 46 }, { 239, 155, 98 }, 70 },
    { "River sash", "Pearl clasp", { 45, 124, 148 }, { 204, 239, 233 }, 65 },
    { "Workshop apron", "Tin trade badge", { 73, 87, 139 }, { 211, 220, 233 }, 50 },
    { "Dune scarf", "Bronze sun pin", { 147, 63, 62 }, { 239, 181, 91 }, 75 },
    { "Twilight stole", "Silver star pin", { 84, 68, 148 }, { 202, 203, 248 }, 80 },
    { "Vigil veil", "Ember seal", { 99, 57, 127 }, { 255, 164, 87 }, 65 },
    { "Prism wings", "Dewdrop charm", { 165, 111, 234 }, { 255, 220, 157 }, 60 },
};
static_assert(ARRAY_COUNT(styles) == Fairy + 1);

struct FittedPanel {
    Vec3f origin;
    Vec3s rotation;
    Vec3f scale;
};

struct FittedWardrobe {
    u8 recruit, limb;
    FittedPanel panels[2];
    Vec3f accessory;
    float accessoryScale;
};

// These pieces sit just above the stock torso or cloak in the named limb's frame.
constexpr FittedWardrobe fittedWardrobes[] = {
    { TESS_RECRUIT_KAEPORA_GAEBORA, 1,
      { { { 0.4122f, 1.8727f, 3.7968f }, { 220, 2218, -29632 }, { 0.255f, 0.15f, 0.04f } },
        { { 0.3753f, 1.8568f, -3.6485f }, { -32539, 2442, 3136 }, { 0.255f, 0.15f, 0.04f } } },
      { -0.0368f, 1.5783f, 3.7705f }, 0.1425f },
    { TESS_RECRUIT_WANDERING_POE, 5,
      { { { 3.2609f, -7.79f, -11.9114f }, { -31759, -9048, -17152 }, { 0.42f, 0.248f, 0.04f } },
        { { -2.0343f, 12.3349f, -1.7904f }, { 0, 16384, 16889 }, { 0.945f, 0.558f, 0.04f } } },
      { 2.9767f, -8.393f, -11.3378f }, 0.2356f },
    { TESS_RECRUIT_KING_ZORA, 8,
      { { { 26.3635f, 25.5114f, 13.8796f }, { 30268, -15679, 16384 }, { 0.51f, 0.24f, 0.04f } },
        { { 9.3212f, -15.8799f, 9.1427f }, { 515, 15611, -16384 }, { 0.935f, 0.44f, 0.04f } } },
      { 26.6156f, 25.6009f, 14.8959f }, 0.2280f },
};

const FittedWardrobe* FindFittedWardrobe(u8 recruit) {
    for (const auto& fit : fittedWardrobes) {
        if (fit.recruit == recruit) return &fit;
    }
    return nullptr;
}

struct LeadOutfit {
    const char* name;
    const char* requirement;
    u16 cost;
};

constexpr LeadOutfit leadOutfits[] = {
    { "Forest starter", "", 0 }, { "Trail mantle", "", 0 }, { "Wayfarer tunic", "", 0 },
    { "Crimson mantle", "Reach lead level 25.", 0 },
    { "Moonweave tunic", "Buy for 180 rupees.", 180 },
};
static_assert(ARRAY_COUNT(leadOutfits) == TESS_OUTFIT_COUNT);

u8 previewRecruit;
u8 previewParts;

bool WardrobeFighter(u8 recruit) {
    return recruit > TESS_RECRUIT_NONE && recruit < TESS_RECRUIT_COUNT && Tesseract_HasRecruit(recruit);
}

bool Purchase(u16 cost) {
    return cost && gSaveContext.fileNum < SaveManager::MaxFiles &&
           Tesseract_ChangeRupees(-static_cast<s64>(cost)) == -static_cast<s32>(cost);
}

// Each piece is drawn in the companion's local frame. Only visual calls use this geometry.
Vtx fabric[] = {
    {{{-7, 2, 0}, 0, {0, 0}, {220, 220, 220, 255}}}, {{{7, 2, 0}, 0, {0, 0}, {255, 255, 255, 255}}},
    {{{-8, -5, -2}, 0, {0, 0}, {148, 148, 148, 255}}}, {{{8, -5, -2}, 0, {0, 0}, {180, 180, 180, 255}}},
    {{{0, -7, -1}, 0, {0, 0}, {206, 206, 206, 255}}},
};

Vtx badge[] = {
    {{{0, 2, 0}, 0, {0, 0}, {255, 255, 255, 255}}}, {{{-2, 0, 0}, 0, {0, 0}, {208, 208, 208, 255}}},
    {{{0, -2, 0}, 0, {0, 0}, {153, 153, 153, 255}}}, {{{2, 0, 0}, 0, {0, 0}, {241, 241, 241, 255}}},
    {{{0, 0, 1}, 0, {0, 0}, {255, 255, 255, 255}}},
};

void SewPiece(PlayState* play, Gfx*& gfx, Vec3f position, Vec3f scale, Color_RGB8 color, bool pin) {
    Matrix_Push();
    Matrix_Translate(position.x, position.y, position.z, MTXMODE_APPLY);
    Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
    gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_MODELVIEW | G_MTX_NOPUSH | G_MTX_LOAD);
    gDPSetPrimColor(gfx++, 0, 0, color.r, color.g, color.b, 255);
    if (pin) {
        gSPVertex(gfx++, reinterpret_cast<uintptr_t>(badge), ARRAY_COUNT(badge), 0);
        gSP2Triangles(gfx++, 0, 1, 4, 0, 1, 2, 4, 0);
        gSP2Triangles(gfx++, 2, 3, 4, 0, 3, 0, 4, 0);
    } else {
        gSPVertex(gfx++, reinterpret_cast<uintptr_t>(fabric), ARRAY_COUNT(fabric), 0);
        gSP2Triangles(gfx++, 0, 2, 4, 0, 0, 4, 1, 0);
        gSP1Triangle(gfx++, 1, 4, 3, 0);
    }
    Matrix_Pop();
}

void SewFittedPiece(PlayState* play, Gfx*& gfx, const Vec3f& origin, const Vec3s& rotation,
                    const Vec3f& scale, Color_RGB8 color, bool pin) {
    Matrix_Push();
    Matrix_Translate(origin.x, origin.y, origin.z, MTXMODE_APPLY);
    Matrix_RotateZYX(rotation.x, rotation.y, rotation.z, MTXMODE_APPLY);
    SewPiece(play, gfx, {}, scale, color, pin);
    Matrix_Pop();
}

Gfx*& BeginWardrobeDraw(PlayState* play) {
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Gfx*& gfx = play->state.gfxCtx->polyOpa.p;
    gDPPipeSync(gfx++);
    gSPClearGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK | G_CULL_FRONT);
    gDPSetCombineLERP(gfx++, SHADE, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE,
                      SHADE, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE);
    return gfx;
}
} // namespace

extern "C" const char* Tesseract_OutfitName(u8 outfit) {
    return outfit < TESS_OUTFIT_COUNT ? leadOutfits[outfit].name : "";
}

extern "C" const char* Tesseract_OutfitRequirement(u8 outfit) {
    return outfit < TESS_OUTFIT_COUNT ? leadOutfits[outfit].requirement : "";
}

extern "C" bool Tesseract_BuyOutfit(u8 outfit) {
    auto& campaign = gSaveContext.ship.tesseract;
    if (!gSaveContext.ship.tesseractEnabled || outfit >= TESS_OUTFIT_COUNT || (campaign.ownedOutfits & (1 << outfit)) ||
        !Purchase(leadOutfits[outfit].cost)) return false;
    campaign.ownedOutfits |= 1 << outfit;
    return true;
}

extern "C" bool Tesseract_GetWardrobeInfo(u8 recruit, TesseractWardrobeInfo* out) {
    if (!out || !WardrobeFighter(recruit)) return false;
    const auto& save = gSaveContext.ship.tesseract;
    const auto& style = styles[families[recruit]];
    const char* requirement = recruit >= TESS_RECRUIT_MIDO ? "Finish the recruitment quest." :
                                                             "Reach level 15 or finish the personal trial.";
    *out = { style.look, style.accessory, requirement, style.cost, save.wardrobeUnlocked[recruit],
             save.wardrobeEquipped[recruit] };
    return true;
}

extern "C" bool Tesseract_SetWardrobe(u8 recruit, u8 part, bool equipped) {
    if (!WardrobeFighter(recruit) || (part != TESS_WARDROBE_LOOK && part != TESS_WARDROBE_ACCESSORY)) return false;
    auto& save = gSaveContext.ship.tesseract;
    if (equipped && !(save.wardrobeUnlocked[recruit] & part)) return false;
    if (equipped) save.wardrobeEquipped[recruit] |= part;
    else save.wardrobeEquipped[recruit] &= ~part;
    return true;
}

extern "C" bool Tesseract_BuyWardrobeAccessory(u8 recruit) {
    if (!WardrobeFighter(recruit)) return false;
    auto& save = gSaveContext.ship.tesseract;
    if ((save.wardrobeUnlocked[recruit] & TESS_WARDROBE_ACCESSORY) || !Purchase(styles[families[recruit]].cost)) {
        return false;
    }
    save.wardrobeUnlocked[recruit] |= TESS_WARDROBE_ACCESSORY;
    return true;
}

extern "C" void Tesseract_ReconcileWardrobe(TesseractCampaign* campaign, u8 fighter) {
    if (!campaign || fighter >= TESS_RECRUIT_COUNT) return;
    auto& save = *campaign;
    if (fighter == 0) {
        if (save.fighters[0].level >= 25) save.ownedOutfits |= 1 << TESS_OUTFIT_CRIMSON_MANTLE;
        return;
    }
    if (!(save.recruits & (1ULL << fighter))) {
        save.wardrobeUnlocked[fighter] = 0;
        save.wardrobeEquipped[fighter] = 0;
        return;
    }
    const auto& progress = save.fighters[fighter];
    if (fighter >= TESS_RECRUIT_MIDO || progress.level >= 15 || progress.upgrade) {
        save.wardrobeUnlocked[fighter] |= TESS_WARDROBE_LOOK;
    }
    save.wardrobeEquipped[fighter] &= save.wardrobeUnlocked[fighter];
}

extern "C" void Tesseract_UpdateWardrobeProgress(u8 fighter) {
    if (gSaveContext.ship.tesseractEnabled) Tesseract_ReconcileWardrobe(&gSaveContext.ship.tesseract, fighter);
}

extern "C" void Tesseract_PreviewWardrobe(u8 recruit, u8 equipped) {
    if (!WardrobeFighter(recruit)) return;
    previewRecruit = recruit;
    previewParts = equipped & TESS_WARDROBE_MASK;
}

extern "C" void Tesseract_ClearWardrobePreview() {
    previewRecruit = TESS_RECRUIT_NONE;
    previewParts = 0;
}

extern "C" u8 Tesseract_WardrobeVisible(u8 recruit) {
    if (!WardrobeFighter(recruit)) return 0;
    return recruit == previewRecruit ? previewParts : gSaveContext.ship.tesseract.wardrobeEquipped[recruit];
}

extern "C" bool Tesseract_WardrobeColors(u8 recruit, Color_RGB8* cloth, Color_RGB8* trim) {
    if (!cloth || !trim || !WardrobeFighter(recruit)) return false;
    const auto& style = styles[families[recruit]];
    *cloth = style.cloth;
    *trim = style.trim;
    return true;
}

extern "C" void Tesseract_DrawWardrobe(PlayState* play, const Actor* actor, u8 recruit, f32 height, f32 radius) {
    const u8 parts = Tesseract_WardrobeVisible(recruit);
    if (!parts || !actor || actor->scale.x <= 0.0f || actor->scale.y <= 0.0f || actor->scale.z <= 0.0f) return;
    const auto family = families[recruit];
    const auto& style = styles[family];
    const bool groundAnimal = recruit == TESS_RECRUIT_EPONA || recruit == TESS_RECRUIT_RICHARD;
    const bool flyer = recruit == TESS_RECRUIT_KAEPORA_GAEBORA || family == Spectral;
    const float chest = height * (groundAnimal ? 0.85f : flyer ? 0.66f : 0.77f);
    const float depth = radius * (groundAnimal ? 0.78f : 0.65f);
    const float width = radius * (groundAnimal ? 0.71f : 0.92f);
    Matrix_Push();
    if (recruit == TESS_RECRUIT_NAVI) {
        // Convert from the fairy's full-size scale while retaining native shrink.
        Matrix_Scale(125.0f, 125.0f, 125.0f, MTXMODE_APPLY);
    } else {
        Matrix_Scale(1.0f / actor->scale.x, 1.0f / actor->scale.y, 1.0f / actor->scale.z, MTXMODE_APPLY);
    }
    Gfx*& gfx = BeginWardrobeDraw(play);
    if (parts & TESS_WARDROBE_LOOK) {
        SewPiece(play, gfx, { 0, chest, depth }, { width / 8, height / 52, 1 }, style.cloth, false);
        Matrix_Push();
        Matrix_RotateY(3.14159265f, MTXMODE_APPLY);
        SewPiece(play, gfx, { 0, chest, depth }, { width / 8, height / 46, 1 }, style.cloth, false);
        Matrix_Pop();
    }
    if (parts & TESS_WARDROBE_ACCESSORY) {
        const float size = height / 33;
        SewPiece(play, gfx, { width * 0.48f, chest + 1.5f, depth + 1.5f }, { size, size, size }, style.trim, true);
    }
    Matrix_Pop();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
}

s32 Tesseract_FittedWardrobeLimb(u8 recruit) {
    const auto* fit = FindFittedWardrobe(recruit);
    return fit ? fit->limb : 0;
}

void Tesseract_DrawFittedWardrobe(PlayState* play, const Actor* actor, u8 recruit, u8 parts) {
    if (!parts || !actor || actor->scale.x <= 0.0f || actor->scale.y <= 0.0f || actor->scale.z <= 0.0f) return;
    const auto* fit = FindFittedWardrobe(recruit);
    if (!fit) return;
    const auto& style = styles[families[recruit]];
    Matrix_Push();
    Matrix_Scale(1.0f / actor->scale.x, 1.0f / actor->scale.y, 1.0f / actor->scale.z, MTXMODE_APPLY);
    Gfx*& gfx = BeginWardrobeDraw(play);
    if (parts & TESS_WARDROBE_LOOK) {
        for (const auto& panel : fit->panels) {
            SewFittedPiece(play, gfx, panel.origin, panel.rotation, panel.scale, style.cloth, false);
        }
    }
    if (parts & TESS_WARDROBE_ACCESSORY) {
        const float size = fit->accessoryScale;
        SewFittedPiece(play, gfx, fit->accessory, fit->panels[0].rotation, { size, size, 0.04f }, style.trim, true);
    }
    Matrix_Pop();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
}

extern "C" void Tesseract_DrawRolledWardrobe(PlayState* play, u8 recruit) {
    const u8 parts = Tesseract_WardrobeVisible(recruit);
    if (!parts) return;

    const auto& style = styles[families[recruit]];
    Gfx*& gfx = BeginWardrobeDraw(play);
    // These offsets sit just beyond the front and back surfaces of the rolled Goron mesh.
    if (parts & TESS_WARDROBE_LOOK) {
        SewPiece(play, gfx, { 0, 0, 2000 }, { 90, 100, 25 }, style.cloth, false);
        Matrix_Push();
        Matrix_RotateY(3.14159265f, MTXMODE_APPLY);
        SewPiece(play, gfx, { 0, 0, 2160 }, { 90, 100, 25 }, style.cloth, false);
        Matrix_Pop();
    }
    if (parts & TESS_WARDROBE_ACCESSORY) {
        SewPiece(play, gfx, { 420, 350, 2040 }, { 115, 115, 115 }, style.trim, true);
    }
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
}
