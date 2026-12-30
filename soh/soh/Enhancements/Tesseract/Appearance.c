#include "Appearance.h"
#include "global.h"
#include "objects/object_link_boy/object_link_boy.h"
#include "objects/object_link_child/object_link_child.h"
#include "soh/ResourceManagerHelpers.h"
#include <libultraship/bridge/resourcebridge.h>
#include <string.h>

typedef struct {
    const char* head[TESS_STARTING_OUTFIT_COUNT];
    const char* linkTorso[TESS_STARTING_OUTFIT_COUNT];
    const char* linkleTorso[TESS_STARTING_OUTFIT_COUNT];
    const char* waist[TESS_STARTING_OUTFIT_COUNT];
    const char* sleeve;
    const char* leg;
    const char* boot;
} LeadMeshes;

#define ADULT(mesh) "objects/tesseract/lead/Adult/" mesh ".xml"
#define CHILD(mesh) "objects/tesseract/lead/Child/" mesh ".xml"
static const LeadMeshes sMeshes[] = {
    { { ADULT("HeadForest"), ADULT("HeadTrail"), ADULT("Face") },
      { NULL, ADULT("LinkTrailTorso"), ADULT("LinkWayfarerTorso") },
      { ADULT("LinkleForestTorso"), ADULT("LinkleTrailTorso"), ADULT("LinkleWayfarerTorso") },
      { ADULT("ForestWaist"), ADULT("TrailWaist"), ADULT("WayfarerWaist") },
      ADULT("Sleeve"), ADULT("Leg"), ADULT("Boot") },
    { { CHILD("HeadForest"), CHILD("HeadTrail"), CHILD("Face") },
      { NULL, CHILD("LinkTrailTorso"), CHILD("LinkWayfarerTorso") },
      { CHILD("LinkleForestTorso"), CHILD("LinkleTrailTorso"), CHILD("LinkleWayfarerTorso") },
      { CHILD("ForestWaist"), CHILD("TrailWaist"), CHILD("WayfarerWaist") },
      CHILD("Sleeve"), CHILD("Leg"), CHILD("Boot") },
};

extern PlayState* gPlayState;

static u8 OutfitCut(u8 outfit) {
    if (outfit == TESS_OUTFIT_CRIMSON_MANTLE) return TESS_OUTFIT_TRAIL;
    if (outfit == TESS_OUTFIT_MOONWEAVE) return TESS_OUTFIT_WAYFARER;
    return outfit;
}

static Gfx* OutfitMaterial(GraphicsContext* gfx, const char* path, u8 outfit) {
    Gfx* original = ResourceMgr_LoadGfxByName(path);
    if (!original || !gfx || outfit < TESS_STARTING_OUTFIT_COUNT) return original;

    static const u32 colors[][3][2] = {
        { { 0x1E4851FF, 0x772A3BFF }, { 0x326C70FF, 0xC0524DFF }, { 0xB78C4EFF, 0xECD096FF } },
        { { 0x865B3EFF, 0x353F68FF }, { 0x46486EFF, 0x64859AFF }, { 0x54557AFF, 0x87B2BAFF } },
    };
    const size_t count = ResourceGetSizeByName(path) / sizeof(Gfx);
    if (!count || original[count - 1].words.w0 >> 24 != G_ENDDL) return original;
    Gfx* shaded = Graph_Alloc(gfx, count * sizeof(Gfx));
    if (!shaded) return original;
    memcpy(shaded, original, count * sizeof(Gfx));
    const u32 (*palette)[2] = colors[outfit - TESS_STARTING_OUTFIT_COUNT];
    for (size_t i = 0; i < count; ++i) {
        if (shaded[i].words.w0 >> 24 != G_SETPRIMCOLOR) continue;
        for (size_t j = 0; j < ARRAY_COUNT(colors[0]); ++j) {
            if (shaded[i].words.w1 == palette[j][0]) {
                shaded[i].words.w1 = palette[j][1];
                break;
            }
        }
    }
    return shaded;
}

Gfx* Tesseract_AnimatedHead(PlayState* play, u8 outfit, u8 eye, u8 mouth) {
    static const char* eyes[][8] = {
        { ADULT("EyesOpen"), ADULT("EyesHalf"), ADULT("EyesClosed"), ADULT("EyesLeft"), ADULT("EyesRight"),
          ADULT("EyesShock"), ADULT("EyesIntent"), ADULT("EyesSqueeze") },
        { CHILD("EyesOpen"), CHILD("EyesHalf"), CHILD("EyesClosed"), CHILD("EyesLeft"), CHILD("EyesRight"),
          CHILD("EyesShock"), CHILD("EyesIntent"), CHILD("EyesSqueeze") },
    };
    static const char* mouths[][4] = {
        { ADULT("MouthRest"), ADULT("MouthParted"), ADULT("MouthOpen"), ADULT("MouthSmile") },
        { CHILD("MouthRest"), CHILD("MouthParted"), CHILD("MouthOpen"), CHILD("MouthSmile") },
    };
    static const char* heads[] = { ADULT("HeadBase"), CHILD("HeadBase") };
    static const char* hoods[][2] = { { ADULT("HoodForest"), ADULT("HoodTrail") },
                                      { CHILD("HoodForest"), CHILD("HoodTrail") } };
    bool child = LINK_IS_CHILD;
    const u8 cut = OutfitCut(outfit);
    Gfx* parts[] = {
        ResourceMgr_LoadGfxByName(heads[child]),
        ResourceMgr_LoadGfxByName(eyes[child][eye]),
        ResourceMgr_LoadGfxByName(mouths[child][mouth]),
        cut <= TESS_OUTFIT_TRAIL ? OutfitMaterial(play->state.gfxCtx, hoods[child][cut], outfit) : NULL,
    };
    Gfx* commands = Graph_Alloc(play->state.gfxCtx, (ARRAY_COUNT(parts) + 1) * sizeof(Gfx));
    Gfx* cursor = commands;
    for (size_t i = 0; i < ARRAY_COUNT(parts); ++i) {
        if (parts[i]) {
            gSPDisplayList(cursor++, parts[i]);
        }
    }
    gSPEndDisplayList(cursor);
    return commands;
}
#undef CHILD
#undef ADULT

Gfx* Tesseract_GetOutfitPreviewTorso(GraphicsContext* gfx, bool child, bool linkle, u8 outfit) {
    if (outfit >= TESS_OUTFIT_COUNT) {
        return NULL;
    }
    const LeadMeshes* meshes = &sMeshes[child];
    const u8 cut = OutfitCut(outfit);
    const char* path = linkle ? meshes->linkleTorso[cut] : meshes->linkTorso[cut];
    return path ? OutfitMaterial(gfx, path, outfit) : NULL;
}

bool Tesseract_OverrideAppearanceLimb(s32 limb, Gfx** list, bool linkle, u8 outfit) {
    if (*list == NULL || outfit >= TESS_OUTFIT_COUNT || (!linkle && outfit == TESS_OUTFIT_FOREST)) {
        return false;
    }

    const LeadMeshes* meshes = &sMeshes[LINK_IS_CHILD];
    const u8 cut = OutfitCut(outfit);
    const char* path = NULL;
    switch (limb) {
        case PLAYER_LIMB_HEAD:
            if (!linkle) {
                return false;
            }
            if (outfit >= TESS_STARTING_OUTFIT_COUNT && gPlayState != NULL) {
                *list = Tesseract_AnimatedHead(gPlayState, outfit, 0, 0);
                return true;
            }
            path = meshes->head[cut];
            break;
        case PLAYER_LIMB_HAT:
            if (!linkle) {
                return false;
            }
            // Linkle's hood follows her head mesh.
            *list = NULL;
            return true;
        case PLAYER_LIMB_COLLAR:
            // The mantle or scarf already contains its neckline.
            *list = NULL;
            return true;
        case PLAYER_LIMB_TORSO:
            path = linkle ? meshes->linkleTorso[cut] : meshes->linkTorso[cut];
            break;
        case PLAYER_LIMB_WAIST:
            path = meshes->waist[cut];
            break;
        case PLAYER_LIMB_R_SHOULDER:
        case PLAYER_LIMB_L_SHOULDER:
            path = meshes->sleeve;
            break;
        case PLAYER_LIMB_R_THIGH:
        case PLAYER_LIMB_L_THIGH:
            path = meshes->leg;
            break;
        case PLAYER_LIMB_R_SHIN:
        case PLAYER_LIMB_L_SHIN:
            path = meshes->boot;
            break;
        default:
            return false;
    }
    Gfx* mesh = OutfitMaterial(gPlayState ? gPlayState->state.gfxCtx : NULL, path, outfit);
    if (mesh == NULL) {
        return false;
    }
    *list = mesh;
    return true;
}

typedef struct {
    u8 first;
    u8 second;
} LinkleJointPair;

// Indices address the original player flex transforms. The torso is written after its override.
static const u8 sLinkleMatrixSlots[] = { 0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 13, 14, 15, 17 };
static const LinkleJointPair sLinkleJointPairs[] = {
    { 0, 14 }, { 0, 1 }, { 0, 4 }, { 1, 2 }, { 2, 3 }, { 4, 5 }, { 5, 6 },
    { 7, 14 }, { 8, 14 }, { 11, 14 }, { 8, 9 }, { 9, 10 }, { 11, 12 }, { 12, 13 },
};

#include "LinkleBindPose.inc"

// The fitted mesh stores painted RGB in the normal bytes. Keep that detail and
// modulate it by the room's ambient light and the mean of its two fill lights.
static void LinkleRoomLight(PlayState* play, Gfx* command) {
    u8 color[3];
    for (size_t i = 0; i < ARRAY_COUNT(color); ++i) {
        const int fill = play->envCtx.dirLight1.params.dir.color[i] + play->envCtx.dirLight2.params.dir.color[i];
        const int value = play->lightCtx.ambientColor[i] + fill / 2;
        color[i] = value > 255 ? 255 : value;
    }
    gDPSetPrimColor(command, 0, 0, color[0], color[1], color[2], 255);
}

// Leave the same one-cycle texture and shade combiner as the original fitted
// material. Native weapons and the tunic use their own colors and lighting.
static Gfx* LinkleEndLight(Gfx* cursor) {
    gDPPipeSync(cursor++);
    gDPSetCycleType(cursor++, G_CYC_1CYCLE);
    gDPSetCombineLERP(cursor++, TEXEL0, 0, SHADE, 0, 0, 0, 0, 1, TEXEL0, 0, SHADE, 0, 0, 0, 0, 1);
    gDPSetPrimColor(cursor++, 0, 0, 255, 255, 255, 255);
    return cursor;
}

static Gfx* LinkleGrip(PlayState* play, const char* path) {
    Gfx* grip = ResourceMgr_LoadGfxByName(path);
    if (grip == NULL) return NULL;
    Gfx* draw = Graph_Alloc(play->state.gfxCtx, 8 * sizeof(Gfx));
    if (draw == NULL) return NULL;
    Gfx* cursor = draw;
    gDPPipeSync(cursor++);
    LinkleRoomLight(play, cursor++);
    gSPDisplayList(cursor++, grip);
    cursor = LinkleEndLight(cursor);
    gSPEndDisplayList(cursor);
    return draw;
}

static Gfx* LinkleDrawFitted(PlayState* play, Gfx* mesh, Gfx* tunic, bool child, bool leftOpen, bool rightOpen,
                             Vec3f* pos, Vec3s* rot, u8 eye, u8 mouth) {
    static const char* left[] = { "objects/tesseract/linkle/Adult/LeftHand.xml",
                                  "objects/tesseract/linkle/Child/LeftHand.xml" };
    static const char* right[] = { "objects/tesseract/linkle/Adult/RightHand.xml",
                                   "objects/tesseract/linkle/Child/RightHand.xml" };
    static const char* materials[][4] = {
        { "objects/tesseract/linkle/Adult/Material.xml", "objects/tesseract/linkle/Adult/MaterialBlink.xml",
          "objects/tesseract/linkle/Adult/MaterialSpeaking.xml", "objects/tesseract/linkle/Adult/MaterialBlinkSpeaking.xml" },
        { "objects/tesseract/linkle/Child/Material.xml", "objects/tesseract/linkle/Child/MaterialBlink.xml",
          "objects/tesseract/linkle/Child/MaterialSpeaking.xml", "objects/tesseract/linkle/Child/MaterialBlinkSpeaking.xml" },
    };
    enum { jointCount = ARRAY_COUNT(sLinkleMatrixSlots), blendSteps = 3 };
    const size_t matrixCount = jointCount + ARRAY_COUNT(sLinkleJointPairs) * blendSteps;
    Mtx* matrices = Graph_Alloc(play->state.gfxCtx, matrixCount * sizeof(*matrices));
    Mtx* native = *play->flexLimbOverrideMTX - sLinkleMatrixSlots[jointCount - 1];
    MtxF pose[jointCount];
    MtxF torso;
    Matrix_Push();
    Matrix_TranslateRotateZYX(pos, rot);
    Matrix_Get(&torso);
    Matrix_Pop();
    for (size_t joint = 0; joint < jointCount; ++joint) {
        MtxF current = torso;
        if (joint != jointCount - 1) {
            Matrix_MtxToMtxF(native + sLinkleMatrixSlots[joint], &current);
        }
        MtxF inverseBind = sLinkleInverseBind[child][joint];
        SkinMatrix_MtxFMtxFMult(&current, &inverseBind, &pose[joint]);
        Matrix_MtxFToMtx(&pose[joint], matrices + joint);
    }
    for (size_t pair = 0; pair < ARRAY_COUNT(sLinkleJointPairs); ++pair) {
        const LinkleJointPair* joints = sLinkleJointPairs + pair;
        for (uint8_t step = 1; step <= blendSteps; ++step) {
            f32 weight = step * (1.0f / (blendSteps + 1));
            MtxF blended;
            for (size_t column = 0; column < 4; ++column) {
                for (size_t row = 0; row < 4; ++row) {
                    f32 first = pose[joints->first].mf[column][row];
                    f32 second = pose[joints->second].mf[column][row];
                    blended.mf[column][row] = first + (second - first) * weight;
                }
            }
            Matrix_MtxFToMtx(&blended, matrices + jointCount + pair * blendSteps + step - 1);
        }
    }

    const bool blink = eye == 1 || eye == 2 || eye == 7;
    const size_t materialIndex = (mouth == 1 || mouth == 2 ? 2 : 0) + blink;
    Gfx* material = ResourceMgr_LoadGfxByName(materials[child][materialIndex]);
    Gfx* openLeft = leftOpen ? ResourceMgr_LoadGfxByName(left[child]) : NULL;
    Gfx* openRight = rightOpen ? ResourceMgr_LoadGfxByName(right[child]) : NULL;
    Gfx* commands = Graph_Alloc(play->state.gfxCtx, 16 * sizeof(Gfx));
    Gfx* cursor = commands;
    if (tunic != NULL) {
        gSPDisplayList(cursor++, tunic);
    }
    gSPSegment(cursor++, 0x0E, (uintptr_t)matrices);
    if (material != NULL) {
        gSPDisplayList(cursor++, material);
        LinkleRoomLight(play, cursor++);
    }
    gSPDisplayList(cursor++, mesh);
    if (openLeft != NULL) {
        gSPDisplayList(cursor++, openLeft);
    }
    if (openRight != NULL) {
        gSPDisplayList(cursor++, openRight);
    }
    cursor = LinkleEndLight(cursor);
    gSPTexture(cursor++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gSPSetGeometryMode(cursor++, G_LIGHTING | G_CULL_BACK);
    gSPSegment(cursor++, 0x0E, (uintptr_t)gZBuffer);
    gSPMatrix(cursor++, *play->flexLimbOverrideMTX, G_MTX_LOAD);
    gSPEndDisplayList(cursor);
    return commands;
}

// Draw the fitted head with the outfit torso. At this point both flex transforms
// are available, including the blend between the adult braids and the shoulders.
bool Tesseract_OverrideLinkleOutfitLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot,
                                        u8 outfit, u8 eye, u8 mouth) {
    static const char* heads[] = { "objects/tesseract/linkle/Adult/Head.xml",
                                    "objects/tesseract/linkle/Child/Head.xml" };
    if (*list == NULL || outfit >= TESS_OUTFIT_COUNT ||
        (limb != PLAYER_LIMB_HEAD && limb != PLAYER_LIMB_HAT && limb != PLAYER_LIMB_TORSO)) {
        return false;
    }

    const bool child = LINK_IS_CHILD;
    Gfx* head = ResourceMgr_LoadGfxByName(heads[child]);
    if (head == NULL) {
        return false;
    }
    if (limb == PLAYER_LIMB_TORSO) {
        Gfx* tunic = Tesseract_GetOutfitPreviewTorso(play->state.gfxCtx, child, true, outfit);
        *list = LinkleDrawFitted(play, head, tunic ? tunic : *list, child, false, false, pos, rot, eye, mouth);
    } else {
        *list = NULL;
    }
    return true;
}

// A native sword and its hand share one display list. Keep the weapon commands in their
// original order and omit just the hand. The renderer caches pointers in vertex offsets,
// so identify the reviewed ranges by instruction slot, including both words of extended ops.
static Gfx* LinkleHeldSword(PlayState* play, Gfx* sword, const char* path, bool child, bool far) {
    static const char* grips[] = { "objects/tesseract/linkle/Adult/LeftSwordGrip.xml",
                                   "objects/tesseract/linkle/Child/LeftSwordGrip.xml" };
    // Master Sword draws its hand last. Kokiri Sword draws it before the hilt's pipe sync.
    const size_t count = child ? (far ? 90 : 92) : (far ? 167 : 190);
    const size_t hand = child ? 25 : (far ? 98 : 120);
    const size_t resume = child ? (far ? 38 : 39) : count - 1;
    if (ResourceGetDataByName(path) != sword || ResourceGetSizeByName(path) != count * sizeof(Gfx) ||
        (sword[hand].words.w0 >> 24) != G_VTX_OTR_HASH || (sword[count - 1].words.w0 >> 24) != G_ENDDL ||
        (child && (sword[resume].words.w0 >> 24) != G_RDPPIPESYNC)) {
        return NULL;
    }

    Gfx* grip = LinkleGrip(play, grips[child]);
    if (grip == NULL) {
        return NULL;
    }
    const size_t tail = count - 1 - resume;
    Gfx* draw = Graph_Alloc(play->state.gfxCtx, (hand + tail + 2) * sizeof(Gfx));
    memcpy(draw, sword, hand * sizeof(Gfx));
    memcpy(draw + hand, sword + resume, tail * sizeof(Gfx));
    gSPDisplayList(draw + hand + tail, grip);
    gSPEndDisplayList(draw + hand + tail + 1);
    return draw;
}

typedef struct {
    u8 vertices;
    u8 end;
} LinkleShieldHandBatch;

typedef struct {
    const char* path;
    u16 count;
    u8 handCount;
    LinkleShieldHandBatch hand[5];
} LinkleShieldFit;

static Gfx* LinkleHeldShield(PlayState* play, Gfx* shield, const char* path, const char* fist) {
    // The adult display lists interleave the hand and shield. Leave every state change
    // and vertex load in place and suppress only the reviewed hand triangle batches.
    static const LinkleShieldFit fits[] = {
        { gLinkAdultRightHandHoldingHylianShieldNearDL, 157, 5, { { 60, 69 }, { 78, 82 }, { 98, 101 },
                                                               { 137, 140 }, { 151, 156 } } },
        { gLinkAdultRightHandHoldingHylianShieldFarDL, 91, 2, { { 41, 47 }, { 85, 90 } } },
        { gLinkAdultRightHandHoldingMirrorShieldNearDL, 180, 5, { { 77, 85 }, { 94, 99 }, { 115, 118 },
                                                                { 127, 130 }, { 141, 146 } } },
        { gLinkAdultRightHandHoldingMirrorShieldFarDL, 151, 4, { { 26, 34 }, { 50, 53 }, { 62, 65 }, { 76, 81 } } },
        { gLinkChildRightFistAndDekuShieldNearDL, 78, 1, { { 64, 77 } } },
        { gLinkChildRightFistAndDekuShieldFarDL, 66, 1, { { 54, 65 } } },
    };
    const LinkleShieldFit* fit = NULL;
    for (size_t i = 0; i < ARRAY_COUNT(fits); ++i) {
        if (strcmp(path, fits[i].path) == 0) {
            fit = &fits[i];
            break;
        }
    }
    if (fit == NULL || ResourceGetDataByName(path) != shield || ResourceGetSizeByName(path) != fit->count * sizeof(Gfx) ||
        (shield[fit->count - 1].words.w0 >> 24) != G_ENDDL) {
        return NULL;
    }

    for (size_t batch = 0; batch < fit->handCount; ++batch) {
        const LinkleShieldHandBatch* hand = &fit->hand[batch];
        if ((shield[hand->vertices].words.w0 >> 24) != G_VTX_OTR_HASH) return NULL;
        for (size_t i = hand->vertices + 2; i < hand->end; ++i) {
            const uintptr_t opcode = shield[i].words.w0 >> 24;
            if (opcode != G_TRI1 && opcode != G_TRI2) return NULL;
        }
    }
    Gfx* grip = LinkleGrip(play, fist);
    if (grip == NULL) return NULL;
    Gfx* draw = Graph_Alloc(play->state.gfxCtx, (fit->count + 1) * sizeof(Gfx));
    if (draw == NULL) return NULL;
    memcpy(draw, shield, fit->count * sizeof(Gfx));
    for (size_t batch = 0; batch < fit->handCount; ++batch) {
        const LinkleShieldHandBatch* hand = &fit->hand[batch];
        for (size_t i = hand->vertices + 2; i < hand->end; ++i) {
            gSPNoOp(draw + i);
        }
    }
    gSPDisplayList(draw + fit->count - 1, grip);
    gSPEndDisplayList(draw + fit->count);
    return draw;
}

static Gfx* LinkleHand(PlayState* play, Gfx* native, const char* path, bool child, bool left) {
    static const char* fists[][2][2] = {
        { { gLinkAdultRightHandClosedNearDL, gLinkAdultRightHandClosedFarDL },
          { gLinkAdultLeftHandClosedNearDL, gLinkAdultLeftHandClosedFarDL } },
        { { gLinkChildRightHandClosedNearDL, gLinkChildRightHandClosedFarDL },
          { gLinkChildLeftFistNearDL, gLinkChildLeftFistFarDL } },
    };
    static const char* fitted[][2] = {
        { "objects/tesseract/linkle/Adult/RightFist.xml", "objects/tesseract/linkle/Adult/LeftFist.xml" },
        { "objects/tesseract/linkle/Child/RightFist.xml", "objects/tesseract/linkle/Child/LeftFist.xml" },
    };
    static const char* swords[][2] = {
        { gLinkAdultLeftHandHoldingMasterSwordNearDL, gLinkAdultLeftHandHoldingMasterSwordFarDL },
        { gLinkChildLeftFistAndKokiriSwordNearDL, gLinkChildLeftFistAndKokiriSwordFarDL },
    };
    if (path != NULL) {
        // Use the resolved mesh. A shield slot can resolve to a bare fist at either age.
        for (size_t lod = 0; lod < 2; ++lod) {
            if (strcmp(path, fists[child][left][lod]) == 0) {
                return LinkleGrip(play, fitted[child][left]);
            }
            if (left && strcmp(path, swords[child][lod]) == 0) {
                return LinkleHeldSword(play, native, path, child, lod != 0);
            }
        }
        if (!left) return LinkleHeldShield(play, native, path, fitted[child][left]);
    }
    return NULL;
}

bool Tesseract_OverrideLinkleForestLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot,
                                       bool leftOpen, bool rightOpen, const char* handPath, u8 eye, u8 mouth) {
    static const char* paths[] = { "objects/tesseract/linkle/Adult/Body.xml",
                                   "objects/tesseract/linkle/Child/Body.xml" };
    bool child = LINK_IS_CHILD;
    Gfx* body = ResourceMgr_LoadGfxByName(paths[child]);
    if (body == NULL || *list == NULL) {
        return false;
    }
    switch (limb) {
        case PLAYER_LIMB_TORSO:
            *list = LinkleDrawFitted(play, body, NULL, child, leftOpen, rightOpen, pos, rot, eye, mouth);
            return true;
        case PLAYER_LIMB_L_HAND:
        case PLAYER_LIMB_R_HAND: {
            bool left = limb == PLAYER_LIMB_L_HAND;
            if (!(left ? leftOpen : rightOpen)) {
                Gfx* hand = LinkleHand(play, *list, handPath, child, left);
                if (hand == NULL) {
                    return false;
                }
                *list = hand;
                return true;
            }
            break;
        }
        case PLAYER_LIMB_WAIST:
        case PLAYER_LIMB_HEAD:
        case PLAYER_LIMB_HAT:
        case PLAYER_LIMB_COLLAR:
        case PLAYER_LIMB_L_SHOULDER:
        case PLAYER_LIMB_L_FOREARM:
        case PLAYER_LIMB_R_SHOULDER:
        case PLAYER_LIMB_R_FOREARM:
        case PLAYER_LIMB_L_THIGH:
        case PLAYER_LIMB_L_SHIN:
        case PLAYER_LIMB_L_FOOT:
        case PLAYER_LIMB_R_THIGH:
        case PLAYER_LIMB_R_SHIN:
        case PLAYER_LIMB_R_FOOT:
            break;
        default:
            return false;
    }
    *list = NULL;
    return true;
}


// Two semitones at both ages. Audio requests retain the frequency pointer until playback ends.
static f32 sLinkleVoiceRatio = 1.122462f;

f32* Tesseract_DefaultHeroVoicePitch(void) {
    return gSaveContext.ship.tesseractEnabled && gSaveContext.ship.tesseract.lead == TESS_LEAD_LINKLE
               ? &sLinkleVoiceRatio : &gSfxDefaultFreqAndVolScale;
}

f32 Tesseract_HeroVoiceRatio(void) {
    return *Tesseract_DefaultHeroVoicePitch();
}
