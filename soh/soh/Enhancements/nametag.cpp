#include <libultraship/bridge/consolevariablebridge.h>

#include "nametag.h"
#include "soh/Enhancements/cosmetics/cosmeticsTypes.h"
#include <vector>
#include <algorithm>
#include "soh/frame_interpolation.h"
#include "soh/Enhancements/custom-message/CustomMessageInterfaceAddon.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipUtils.h"

extern "C" {
#include "z64.h"
#include "macros.h"
#include "soh/cvar_prefixes.h"
#include "functions.h"
#include "textures/message_static/message_static.h"
extern PlayState* gPlayState;
float OTRGetAspectRatio(void);
}

struct NameTag {
    Actor* actor;
    std::string text;          // Original text
    std::string processedText; // Text filtered for supported font textures
    const char* tag;           // Tag identifier
    Color_RGBA8 textColor;     // Text color override. Global color is used if alpha is 0
    int16_t height;            // Textbox height
    int16_t width;             // Textbox width
    int16_t yOffset;           // Addition Y offset
    bool noZBuffer;            // Allow rendering over geometry
    bool fitViewport;
    u32 barFrame = 0;
    float barX = 0.0f;
    float barY = 0.0f;
    float packX = 0.0f;
    float packHalfWidth = 0.0f;
    float packTop = 0.0f;
    float packBottom = 0.0f;
    Mtx* mtx;                  // Allocated Mtx for rendering
    Vtx* vtx;                  // Allocated Vtx for rendering
};

static std::vector<NameTag> nameTags;
static std::vector<Gfx> nameTagDl;
static bool sMirrorWorldActive = false;

void NameTag_RegisterHooks();

void FreeNameTag(NameTag* nameTag) {
    if (nameTag->vtx != nullptr) {
        free(nameTag->vtx);
        nameTag->vtx = nullptr;
    }
    if (nameTag->mtx != nullptr) {
        delete nameTag->mtx;
        nameTag->mtx = nullptr;
    }
}

// The world pass places the fitted pack tag before the stock HUD draws its target bar.
extern "C" void NameTag_PositionPackBar(Actor* actor, float* x, float* y) {
    for (const auto& tag : nameTags) {
        if (tag.barFrame != gPlayState->state.frames) continue;
        if (tag.actor == actor && tag.barY > 0.0f) {
            *x = tag.barX;
            *y = SCREEN_HEIGHT * 0.5f - tag.barY;
            return;
        }

        // A different lock keeps its own projected X. Test its stock 80 x 12 footprint before the HUD slide.
        const float center = SCREEN_HEIGHT * 0.5f - *y;
        if (tag.actor == actor || tag.packHalfWidth <= 0.0f || fabsf(*x - tag.packX) >= tag.packHalfWidth + 40.0f ||
            center + 6.0f <= tag.packTop || center - 6.0f >= tag.packBottom) continue;

        // Leave two units above the tag. At the top HUD inset, mirror the stock 40-unit offset below the lock.
        const auto& viewport = gPlayState->view.viewport;
        const float above = tag.packTop - 8.0f;
        if (above >= viewport.topY + 70.0f) {
            *y = SCREEN_HEIGHT * 0.5f - above;
        } else if (center + 80.0f <= viewport.bottomY - 38.0f) {
            // The HUD will slide up by half this excess. Mirror that motion with the bar below the lock.
            const float slide = std::max(0.0f, gPlayState->actorCtx.targetCtx.unk_44 - 120.0f);
            *y -= 80.0f + slide;
        }
        return;
    }
}

// One objective, one remark, two ally roles, up to three regional contacts, a pack tag and its bar.
// Their anchors can all hit the same HUD inset in a close camera view.
struct PartyLabelLayout {
    struct Box {
        float left, right, top, bottom;
    };
    Box placed[9];
    int count = 0;
    bool hasObjective = false;

    void Reserve(float center, float halfWidth, float height, float bottom) {
        if (count < static_cast<int>(ARRAY_COUNT(placed))) {
            placed[count++] = { center - halfWidth, center + halfWidth, bottom - height, bottom };
        }
    }

    float Place(float center, float halfWidth, float height, float preferred, float first, float last) {
        // The guard counter and timer occupy y=65..73. Leave their row clear during recruitment.
        if (hasObjective) first = std::min(last, std::max(first, 75.0f + height));
        const float start = std::clamp(preferred, first, last);
        float best = start;
        float leastOverlap = height * (count + 1);
        auto consider = [&](float bottom) {
            if (bottom < first || bottom > last) return;
            float overlap = 0.0f;
            for (int i = 0; i < count; ++i) {
                const auto& other = placed[i];
                if (center + halfWidth <= other.left || center - halfWidth >= other.right) continue;
                const float topEdge = std::max(bottom - height, other.top - 1.0f);
                overlap += std::max(0.0f, std::min(bottom, other.bottom + 1.0f) - topEdge);
            }
            if (overlap < leastOverlap || (overlap == leastOverlap && fabsf(bottom - start) < fabsf(best - start))) {
                best = bottom;
                leastOverlap = overlap;
            }
        };
        consider(start);
        if (leastOverlap > 0.0f) {
            consider(first);
            consider(last);
        }
        for (int i = 0; i < count; ++i) {
            consider(placed[i].top - 1.0f);
            consider(placed[i].bottom + 1.0f + height);
        }
        Reserve(center, halfWidth, height, best);
        return best;
    }
};

static bool IsRecruitLabel(const NameTag& label) {
    return label.tag && strcmp(label.tag, "TesseractDesertRecruit") == 0;
}

static bool IsPartyDialogue(const NameTag& label) {
    return label.tag && strcmp(label.tag, "TesseractPartyDialogue") == 0;
}

static void DrawNameTag(PlayState* play, NameTag* nameTag, PartyLabelLayout& partyLabels) {
    nameTag->barY = 0.0f;
    nameTag->packHalfWidth = 0.0f;
    if (nameTag->actor == nullptr || nameTag->actor->draw == nullptr || !nameTag->actor->isDrawn ||
        nameTag->vtx == nullptr || nameTag->mtx == nullptr) {
        return;
    }

    // Name tag is too far away to meaningfully read, don't bother rendering it
    if (nameTag->actor->xyzDistToPlayerSq > 440000.0f) {
        return;
    }

    // Fade out name tags that are far away
    float alpha = 1.0f;
    if (nameTag->actor->xyzDistToPlayerSq > 360000.0f) {
        alpha = (440000.0f - nameTag->actor->xyzDistToPlayerSq) / 80000.0f;
    }

    float scale = 75.0f / 100.f;

    size_t numChar = nameTag->processedText.length();
    // No text to render
    if (numChar == 0) {
        return;
    }

    Color_RGBA8 textboxColor = { 0, 0, 0, 80 };
    Color_RGBA8 textColor = { 255, 255, 255, 255 };

    if (CVarGetInteger(CVAR_COSMETIC("HUD.NameTagActorBackground.Changed"), 0)) {
        textboxColor = CVarGetColor(CVAR_COSMETIC("HUD.NameTagActorBackground.Value"), textboxColor);
    }
    if (CVarGetInteger(CVAR_COSMETIC("HUD.NameTagActorText.Changed"), 0)) {
        textColor = CVarGetColor(CVAR_COSMETIC("HUD.NameTagActorText.Value"), textColor);
    }

    Vec3f anchor = nameTag->actor->world.pos;
    if (nameTag->fitViewport || (nameTag->actor->flags & ACTOR_FLAG_ATTENTION_ENABLED)) {
        anchor.y = std::max(anchor.y, nameTag->actor->focus.pos.y);
    }
    anchor.y += nameTag->yOffset + 16;

    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float textboxPadding = 0.0f;
    if (nameTag->fitViewport) {
        Vec3f projected;
        float depth;
        SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &anchor, &projected, &depth);
        if (depth <= 1.0f || projected.z < -depth) return;

        const auto& viewport = play->view.viewport;
        const float halfWidth = (viewport.rightX - viewport.leftX) * 0.5f;
        const float halfHeight = (viewport.bottomY - viewport.topY) * 0.5f;
        const float visibleHalfWidth = halfWidth * (OTRGetAspectRatio() / (4.0f / 3.0f));
        const float screenX = projected.x * halfWidth / depth;
        const float screenY = viewport.topY + halfHeight - projected.y * halfHeight / depth;
        if (visibleHalfWidth <= 8.0f || fabsf(screenX) > visibleHalfWidth + 8.0f) return;

        // Measure projected screen units along the same camera axes as the billboard.
        const MtxF& projection = play->viewProjectionMtxF;
        const MtxF& billboard = play->billboardMtxF;
        const float unitsX = (projection.xx * billboard.xx + projection.xy * billboard.yx +
                              projection.xz * billboard.zx) * halfWidth / depth;
        const float unitsY = (projection.yx * billboard.xy + projection.yy * billboard.yy +
                              projection.yz * billboard.zy) * halfHeight / depth;
        if (unitsX <= 0.0f || unitsY <= 0.0f) return;

        const float insetX = visibleHalfWidth - 8.0f;
        scale = std::min({ scale, 0.62f / unitsY, 2.0f * insetX / (nameTag->width * unitsX) });
        const float halfTagWidth = std::min(insetX, nameTag->width * scale * unitsX * 0.5f);
        const float tagHeight = nameTag->height * scale * unitsY;
        // The stock HUD occupies the top of the view and the map fills the lower corner.
        const float insetTop = viewport.topY + 64.0f + tagHeight;
        const float insetBottom = std::max(insetTop, viewport.bottomY - 102.0f);
        offsetX = (std::clamp(screenX, -insetX + halfTagWidth, insetX - halfTagWidth) - screenX) / unitsX;
        float preferredBottom = screenY;
        // When a Stinger rises into the top HUD inset, the clamped two-line label
        // can cover both wings. Put the label and its bar below the body if that
        // leaves more room, keeping the same viewport limits in either position.
        const bool isPack = nameTag->tag && strcmp(nameTag->tag, "TesseractPack") == 0;
        if (screenY < insetTop && nameTag->actor->id == ACTOR_EN_EIYER && isPack) {
            Vec3f body;
            float bodyDepth;
            SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &nameTag->actor->world.pos, &body, &bodyDepth);
            if (bodyDepth > 1.0f) {
                const float bodyY = viewport.topY + halfHeight - body.y * halfHeight / bodyDepth;
                const float spaceAbove = bodyY - insetTop;
                const float spaceBelow = insetBottom - tagHeight - bodyY;
                if (spaceBelow > spaceAbove) {
                    // Clear the enlarged glow (30 world units at 1.15x) plus a small screen-space gap.
                    preferredBottom = bodyY + tagHeight + 4.0f + 36.0f * unitsY;
                }
            }
        }
        float labelBottom = std::clamp(preferredBottom, insetTop, insetBottom);
        if (IsRecruitLabel(*nameTag) || IsPartyDialogue(*nameTag) ||
            (nameTag->tag && (strcmp(nameTag->tag, "TesseractZoraRole") == 0 ||
                              strcmp(nameTag->tag, "TesseractRegionalContact") == 0))) {
            labelBottom = partyLabels.Place(screenX + offsetX * unitsX, halfTagWidth, tagHeight, labelBottom,
                                             insetTop, insetBottom);
        }
        offsetY = (screenY - labelBottom) / unitsY;
        textboxPadding = 4.0f;

        // Keep the uncustomized actor bar beside the name, above the effect and the targeting triangles.
        const auto& target = play->actorCtx.targetCtx;
        if (isPack && target.targetedActor && nameTag->actor->category == ACTORCAT_ENEMY &&
            CVarGetInteger(CVAR_ENHANCEMENT("EnemyHealthBar"), 0) &&
            CVarGetInteger(CVAR_COSMETIC("HUD.EnemyHealthBar.PosType"), ENEMYHEALTH_ANCHOR_ACTOR) == ENEMYHEALTH_ANCHOR_ACTOR &&
            !CVarGetInteger(CVAR_COSMETIC("HUD.EnemyHealthBar.PosX"), 0) &&
            !CVarGetInteger(CVAR_COSMETIC("HUD.EnemyHealthBar.PosY"), 0) &&
            !CVarGetInteger(CVAR_COSMETIC("HUD.EnemyHealthBar.Width.Changed"), 0)) {
            const size_t end = nameTag->processedText.find('\n');
            if (target.targetedActor != nameTag->actor && end != std::string::npos && end > 0 && alpha > 0.0f) {
                nameTag->packX = (sMirrorWorldActive ? -1.0f : 1.0f) * (screenX + offsetX * unitsX);
                nameTag->packHalfWidth = halfTagWidth;
                nameTag->packBottom = screenY - offsetY * unitsY;
                nameTag->packTop = nameTag->packBottom - tagHeight;
                nameTag->barFrame = play->state.frames;
            } else if (target.targetedActor == nameTag->actor && end != std::string::npos && end > 0) {
                // Last title glyph's right vertex. The stock bar stays 80 x 12 HUD units as the tag recedes.
                const float title = (textboxPadding + nameTag->vtx[end * 4 + 1].v.ob[0]) * scale * unitsX;
                const float row = std::max(2.0f * halfTagWidth, title + 88.0f);
                const float lift = std::max(0.0f, 13.0f - (16.0f + textboxPadding) * scale * unitsY);
                if (row <= 2.0f * insetX && insetTop + lift <= insetBottom) {
                    const float sign = sMirrorWorldActive ? -1.0f : 1.0f;
                    const float left = std::clamp(sign * screenX - halfTagWidth, -insetX, insetX - row);
                    const float bottom = std::clamp(preferredBottom, insetTop + lift, insetBottom);
                    offsetX = (sign * (left + halfTagWidth) - screenX) / unitsX;
                    offsetY = (screenY - bottom) / unitsY;
                    nameTag->barX = left + row - 44.0f;
                    nameTag->barY = bottom - tagHeight - lift + 6.0f;
                    nameTag->barFrame = play->state.frames;
                    // Match the stock bar's slide in Interface_DrawEnemyHealthBar. Layout uses unmirrored X.
                    if (target.unk_48 && target.unk_44 < 500.0f) {
                        const float slide = std::max(0.0f, target.unk_44 - 120.0f) * 0.5f;
                        partyLabels.Reserve(sign * nameTag->barX, 40.0f, 12.0f, nameTag->barY + 6.0f - slide);
                    }
                }
            }
        }
        // Fitting the bar can move the two-line tag on both axes.
        if (isPack && alpha > 0.0f) {
            partyLabels.Reserve(screenX + offsetX * unitsX, halfTagWidth, tagHeight, screenY - offsetY * unitsY);
        }
    }

    // Set position, billboard effect, scale (with mirror mode), then center nametag
    FrameInterpolation_RecordOpenChild(nameTag->actor, 0);
    Matrix_Translate(anchor.x, anchor.y, anchor.z, MTXMODE_NEW);
    Matrix_ReplaceRotation(&play->billboardMtxF);
    if (nameTag->fitViewport) Matrix_Translate(offsetX, offsetY, 0.0f, MTXMODE_APPLY);
    Matrix_Scale(scale * (sMirrorWorldActive ? -1.0f : 1.0f), -scale, 1.0f, MTXMODE_APPLY);
    Matrix_Translate(-nameTag->width / 2.0f + textboxPadding, -nameTag->height + textboxPadding, 0.0f, MTXMODE_APPLY);
    Matrix_ToMtx(nameTag->mtx, (char*)__FILE__, __LINE__);

    nameTagDl.push_back(gsSPMatrix(nameTag->mtx, G_MTX_PUSH | G_MTX_LOAD | G_MTX_MODELVIEW));

    // textbox
    nameTagDl.push_back(gsSPVertex(nameTag->vtx, 4, 0));
    nameTagDl.push_back(gsDPSetPrimColor(0, 0, textboxColor.r, textboxColor.g, textboxColor.b, textboxColor.a * alpha));

    // Multi-instruction macro, need to insert all to the dl buffer
    Gfx textboxTexture[] = { gsDPLoadTextureBlock_4b(gDefaultMessageBackgroundTex, G_IM_FMT_I, 128, 64, 0, G_TX_MIRROR,
                                                     G_TX_NOMIRROR, 7, 0, G_TX_NOLOD, G_TX_NOLOD) };
    nameTagDl.insert(nameTagDl.end(), std::begin(textboxTexture), std::end(textboxTexture));

    nameTagDl.push_back(gsSP1Quadrangle(0, 2, 3, 1, 0));

    // text
    if (nameTag->textColor.a == 0) {
        nameTagDl.push_back(gsDPSetPrimColor(0, 0, textColor.r, textColor.g, textColor.b, textColor.a * alpha));
    } else {
        nameTagDl.push_back(gsDPSetPrimColor(0, 0, nameTag->textColor.r, nameTag->textColor.g, nameTag->textColor.b,
                                             nameTag->textColor.a * alpha));
    }

    for (size_t i = 0, vtxGroup = 0; i < numChar; i++) {
        // A maximum of 64 Vtx can be loaded at once by gSPVertex, or basically 16 characters
        // handle loading groups of 16 chars at a time until there are no more left to load
        if (i % 16 == 0) {
            size_t numVtxToLoad = std::min<size_t>(numChar - i, 16) * 4;
            nameTagDl.push_back(gsSPVertex(&(nameTag->vtx)[4 + (vtxGroup * 16 * 4)], numVtxToLoad, 0));
            vtxGroup++;
        }

        uintptr_t texture = (uintptr_t)Ship_GetCharFontTexture(nameTag->processedText[i]);
        int16_t vertexStart = 4 * (i % 16);

        // Multi-instruction macro, need to insert all to the dl buffer
        Gfx charTexture[] = { gsDPLoadTextureBlock_4b(texture, G_IM_FMT_I, FONT_CHAR_TEX_WIDTH, FONT_CHAR_TEX_HEIGHT, 0,
                                                      G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                                                      G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD) };
        nameTagDl.insert(nameTagDl.end(), std::begin(charTexture), std::end(charTexture));

        nameTagDl.push_back(gsSP1Quadrangle(vertexStart, vertexStart + 2, vertexStart + 3, vertexStart + 1, 0));
    }

    nameTagDl.push_back(gsSPPopMatrix(G_MTX_MODELVIEW));

    FrameInterpolation_RecordCloseChild();
}

// Draw all the name tags by leveraging a system heap buffer for majority of the graphics commands
void DrawNameTags() {
    if (gPlayState == nullptr || nameTags.size() == 0) {
        return;
    }

    nameTagDl.clear();

    OPEN_DISPS(gPlayState->state.gfxCtx);

    // Setup before rendering name tags
    POLY_XLU_DISP = Gfx_SetupDL_39(POLY_XLU_DISP);

    nameTagDl.push_back(gsDPSetAlphaCompare(G_AC_NONE));
    nameTagDl.push_back(
        gsDPSetCombineLERP(0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0));

    bool zbufferEnabled = false;

    PartyLabelLayout partyLabels;
    partyLabels.hasObjective = std::any_of(nameTags.begin(), nameTags.end(), IsRecruitLabel);

    auto draw = [&](NameTag& nameTag) {
        // Toggle ZBuffer mode based on last state and next tag
        if (zbufferEnabled == nameTag.noZBuffer) {
            if (nameTag.noZBuffer) {
                nameTagDl.push_back(gsSPClearGeometryMode(G_ZBUFFER));
                zbufferEnabled = false;
            } else {
                nameTagDl.push_back(gsSPSetGeometryMode(G_ZBUFFER));
                zbufferEnabled = true;
            }
        }

        DrawNameTag(gPlayState, &nameTag, partyLabels);
    };

    // Keep the world tags in depth order. Place party warnings once the enemy and bar bounds are known.
    for (auto& nameTag : nameTags) {
        if (!IsPartyDialogue(nameTag)) draw(nameTag);
    }
    for (auto& nameTag : nameTags) {
        if (IsPartyDialogue(nameTag)) draw(nameTag);
    }

    // End the display list buffer
    nameTagDl.push_back(gsSPEndDisplayList());

    gSPDisplayList(POLY_XLU_DISP++, nameTagDl.data());

    CLOSE_DISPS(gPlayState->state.gfxCtx);
}

void UpdateNameTags() {
    // Leveraging ZBuffer above allows the name tags to be obscured by OPA surfaces based on depth.
    // However, XLU surfaces do not calculate depth with regards to other XLU surfaces.
    // With multiple name tags, a tag can only obscure other tags based on draw order.
    // Here we sort the tags so that actors further away from the camera are ordered first.
    std::sort(nameTags.begin(), nameTags.end(), [](const NameTag& a, const NameTag& b) {
        if (a.actor == nullptr || b.actor == nullptr) {
            return a.actor != nullptr;
        }

        f32 aDistToCamera = Actor_WorldDistXZToPoint(a.actor, &gPlayState->mainCamera.eye);
        f32 bDistToCamera = Actor_WorldDistXZToPoint(b.actor, &gPlayState->mainCamera.eye);

        return aDistToCamera > bDistToCamera;
    });

    sMirrorWorldActive = CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0);
}

extern "C" void NameTag_RegisterForActorWithOptions(Actor* actor, const char* text, NameTagOptions options) {
    std::string processedText = std::string(Interface_ReplaceSpecialCharacters((char*)text));

    // Strip out unsupported characters
    // 172 is max supported texture for the in-game font system,
    // and filter anything less than a space but not the newline or nul characters
    processedText.erase(
        std::remove_if(processedText.begin(), processedText.end(),
                       [](const char& c) { return (uint8_t)c > 172 || (c < ' ' && c != '\n' && c != '\0'); }),
        processedText.end());

    size_t numChar = processedText.length();
    int16_t numLines = 1;
    int16_t offsetX = 0;
    int16_t maxOffsetX = 0;

    // 4 vertex per character plus one extra group of 4 for the textbox
    Vtx* vertices = (Vtx*)calloc(sizeof(Vtx[4]), numChar + 1);

    // Set all the char vtx first to get the total size for the textbox
    for (size_t i = 0; i < numChar; i++) {
        if (processedText[i] == '\n') {
            offsetX = 0;
            numLines++;
        }

        int16_t charWidth = (int16_t)(Ship_GetCharFontWidth(processedText[i]));

        Ship_CreateQuadVertexGroup(&(vertices)[(i + 1) * 4], offsetX, (numLines - 1) * 16, charWidth, 16, 0);
        offsetX += charWidth;

        if (offsetX > maxOffsetX) {
            maxOffsetX = offsetX;
        }
    }

    // Vtx for textbox, add +/- 4 in all directions
    int16_t height = (numLines * 16) + 8;
    int16_t width = maxOffsetX + 8;
    Ship_CreateQuadVertexGroup(vertices, -4, -4, width, height, 0);

    // Update the texture coordinates to consume the full textbox texture size (including mirror region)
    vertices[1].v.tc[0] = 256 << 5;
    vertices[2].v.tc[1] = 64 << 5;
    vertices[3].v.tc[0] = 256 << 5;
    vertices[3].v.tc[1] = 64 << 5;

    NameTag nameTag;
    nameTag.actor = actor;
    nameTag.text = std::string(text);
    nameTag.processedText = processedText;
    nameTag.tag = options.tag;
    nameTag.textColor = options.textColor;
    nameTag.height = height;
    nameTag.width = width;
    nameTag.yOffset = options.yOffset;
    nameTag.noZBuffer = options.noZBuffer;
    nameTag.fitViewport = options.fitViewport;
    nameTag.mtx = new Mtx();
    nameTag.vtx = vertices;

    nameTags.push_back(nameTag);

    NameTag_RegisterHooks();
}

extern "C" void NameTag_RegisterForActor(Actor* actor, const char* text) {
    NameTag_RegisterForActorWithOptions(actor, text, {});
}

extern "C" void NameTag_RemoveAllForActor(Actor* actor) {
    for (auto it = nameTags.begin(); it != nameTags.end();) {
        if (it->actor == actor) {
            FreeNameTag(&(*it));
            it = nameTags.erase(it);
        } else {
            it++;
        }
    }

    NameTag_RegisterHooks();
}

extern "C" void NameTag_RemoveAllByTag(const char* tag) {
    for (auto it = nameTags.begin(); it != nameTags.end();) {
        if (it->tag != nullptr && strcmp(it->tag, tag) == 0) {
            FreeNameTag(&(*it));
            it = nameTags.erase(it);
        } else {
            it++;
        }
    }

    NameTag_RegisterHooks();
}

void RemoveAllNameTags() {
    for (auto& nameTag : nameTags) {
        FreeNameTag(&nameTag);
    }

    nameTags.clear();

    NameTag_RegisterHooks();
}

void NameTag_RegisterHooks() {
    static HOOK_ID gameStatUpdateHookID = 0;
    static HOOK_ID drawHookID = 0;
    static HOOK_ID playDestroyHookID = 0;
    static HOOK_ID actorDestroyHookID = 0;
    static bool sRegisteredHooks = false;

    // Hooks already (un)registered based on nametags
    if ((nameTags.size() > 0) == sRegisteredHooks) {
        return;
    }

    GameInteractor::Instance->UnregisterGameHook<GameInteractor::OnGameFrameUpdate>(gameStatUpdateHookID);
    GameInteractor::Instance->UnregisterGameHook<GameInteractor::OnPlayDrawEnd>(drawHookID);
    GameInteractor::Instance->UnregisterGameHook<GameInteractor::OnPlayDestroy>(playDestroyHookID);
    GameInteractor::Instance->UnregisterGameHook<GameInteractor::OnActorDestroy>(actorDestroyHookID);
    gameStatUpdateHookID = 0;
    drawHookID = 0;
    playDestroyHookID = 0;
    actorDestroyHookID = 0;
    sRegisteredHooks = false;

    if (nameTags.size() == 0) {
        return;
    }

    sRegisteredHooks = true;

    // Reorder tags every frame to mimic depth rendering
    gameStatUpdateHookID =
        GameInteractor::Instance->RegisterGameHook<GameInteractor::OnGameFrameUpdate>(UpdateNameTags);

    // Render name tags at the end of the Play World drawing
    drawHookID = GameInteractor::Instance->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(DrawNameTags);

    // Remove all name tags on play state destroy as all actors are removed anyways
    playDestroyHookID = GameInteractor::Instance->RegisterGameHook<GameInteractor::OnPlayDestroy>(RemoveAllNameTags);

    // Remove all name tags for actor on destroy
    actorDestroyHookID = GameInteractor::Instance->RegisterGameHook<GameInteractor::OnActorDestroy>(
        [](void* actor) { NameTag_RemoveAllForActor((Actor*)actor); });
}
