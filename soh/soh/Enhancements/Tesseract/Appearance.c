#include "Appearance.h"
#include "global.h"
#include "soh/ResourceManagerHelpers.h"

typedef struct {
    const char* head[TESS_OUTFIT_COUNT];
    const char* linkTorso[TESS_OUTFIT_COUNT];
    const char* linkleTorso[TESS_OUTFIT_COUNT];
    const char* waist[TESS_OUTFIT_COUNT];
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
    Gfx* parts[] = {
        ResourceMgr_LoadGfxByName(heads[child]),
        ResourceMgr_LoadGfxByName(eyes[child][eye]),
        ResourceMgr_LoadGfxByName(mouths[child][mouth]),
        outfit <= TESS_OUTFIT_TRAIL ? ResourceMgr_LoadGfxByName(hoods[child][outfit]) : NULL,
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

Gfx* Tesseract_GetOutfitPreviewTorso(bool child, bool linkle, u8 outfit) {
    if (outfit >= TESS_OUTFIT_COUNT) {
        return NULL;
    }
    const LeadMeshes* meshes = &sMeshes[child];
    const char* path = linkle ? meshes->linkleTorso[outfit] : meshes->linkTorso[outfit];
    return path ? ResourceMgr_LoadGfxByName(path) : NULL;
}

bool Tesseract_OverrideAppearanceLimb(s32 limb, Gfx** list, bool linkle, u8 outfit) {
    if (*list == NULL || outfit >= TESS_OUTFIT_COUNT || (!linkle && outfit == TESS_OUTFIT_FOREST)) {
        return false;
    }

    const LeadMeshes* meshes = &sMeshes[LINK_IS_CHILD];
    const char* path = NULL;
    switch (limb) {
        case PLAYER_LIMB_HEAD:
            if (!linkle) {
                return false;
            }
            path = meshes->head[outfit];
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
            path = linkle ? meshes->linkleTorso[outfit] : meshes->linkTorso[outfit];
            break;
        case PLAYER_LIMB_WAIST:
            path = meshes->waist[outfit];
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
    Gfx* mesh = ResourceMgr_LoadGfxByName(path);
    if (mesh == NULL) {
        return false;
    }
    *list = mesh;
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
