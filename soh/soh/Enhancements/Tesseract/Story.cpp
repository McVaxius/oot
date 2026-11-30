#include "Story.h"
#include "Campaign.h"
#include "DungeonEvents.h"
#include "Appearance.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/custom-message/CustomMessageTypes.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

#include <cfloat>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "objects/object_link_boy/object_link_boy.h"
#include "objects/object_link_child/object_link_child.h"
#include "objects/object_xc/object_xc.h"
extern PlayState* gPlayState;
void Player_StartTalking(PlayState* play, Actor* actor);
}

namespace {
enum StoryText : u16 {
    // Navi uses negative signed IDs for forced dialogue. Keep optional clues in the positive range.
    FirstLesson = 0x7E20, EmberLesson, IceLesson, TrialIntro, TrialComplete, ForgeRequest,
    ForgeProof, ForgeBlessing, ForgeJoin, MeetHero, PartyTalk, FourthMember, HeroJoined
};

constexpr u16 MemoryIds[] = { TEXT_NAVI_DEKU_TREE_SUMMONS, TEXT_NAVI_VISIT_THE_PRINCESS,
                               TEXT_NAVI_SHOULD_WE_BELIEVE_SHEIK, TEXT_NAVI_CLOUD_OVER_DEATH_MOUNTAIN };
constexpr const char* MemoryNames[] = { "The forest summons", "A visit to the princess",
                                        "The stranger in the temple", "Clouds over the mountain" };
constexpr const char* SheikHints[] = {
    "Forest: Return to the clearing where you learned the Minuet.",
    "Mountain: Trace the next lesson to the bridge over the crater.",
    "Ice: Seek the chamber where the frozen song was taught.",
    "Forest: A sparring partner waits in the Minuet clearing."
};
constexpr const char* ForgeHints[] = {
    "Mountain: A swordsmith wants to hear how his blade holds up.",
    "Mountain: Defeat a Tektite with the swordsmith's great blade.",
    "Fountain: Take proof of the blade to a Great Fairy for her blessing.",
    "Summit: Return the enchanted charm to its maker."
};

struct Lesson {
    s16 scene;
    s8 room;
    Vec3f position;
};
const Lesson Lessons[] = {
    { SCENE_SACRED_FOREST_MEADOW, 0, { -184, 480, -2640 } },
    { SCENE_DEATH_MOUNTAIN_CRATER, 1, { -340, 460, -331 } },
    { SCENE_ICE_CAVERN, 7, { -1108, 290, 660 } }
};

struct Visitor {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[PLAYER_LIMB_MAX + 1];
    Vec3s morph[17];
    ColliderCylinder target;
    Vec3f strikePosition;
    s16 clock;
    u8 drill;
    u8 shieldTicks;
    bool evading;
    bool practicing;
    const char* cue;
};

s16 visitorId = -1;
Visitor* visitor;
s8 replay = -1;
u16 notification;
const char* longerRemark;
Actor* bubbleActor;
Actor* bubbleSubject;
Actor* speakers[TESS_RECRUIT_COUNT] = {};
u32 talkCandidates;
u8 bubbleOwner;
unsigned bubbleTimer;
bool roomRemark;
unsigned roomEvents;
u32 witnessMask;
s16 currentRoom = -1;
constexpr char BubbleTag[] = "TesseractPartyDialogue";
constexpr char DrillTag[] = "TesseractPractice";

bool Campaign() {
    return gPlayState && gSaveContext.ship.tesseractEnabled;
}

bool Free(PlayState* play) {
    return play && GameInteractor::IsPlayerInControl() && !IS_CUTSCENE_LAYER && !Play_InCsMode(play) &&
           Play_GetActiveCamId(play) == CAM_ID_MAIN && !play->haltAllActors &&
           play->transitionMode == TRANS_MODE_OFF && play->transitionTrigger == TRANS_TRIGGER_OFF &&
           play->roomCtx.status == 0 && play->msgCtx.msgMode == MSGMODE_NONE;
}

bool Revealed() {
    return Flags_GetEventChkInf(EVENTCHKINF_RETURNED_TO_TEMPLE_OF_TIME_WITH_ALL_MEDALLIONS);
}

bool HasThreat(PlayState* play) {
    if (Tesseract_FindEventTarget(play, &GET_PLAYER(play)->actor)) return true;
    for (int category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
        for (Actor* a = play->actorCtx.actorLists[category].head; a; a = a->next) {
            if (a->update && (a->flags & ACTOR_FLAG_HOSTILE) && a->xzDistToPlayer < 380.0f &&
                (a->room < 0 || a->room == play->roomCtx.curRoom.num)) {
                return true;
            }
        }
    }
    return false;
}

bool Visible(PlayState* play, Actor* viewer, Actor* subject) {
    if (!viewer || !subject || !subject->update || !subject->draw || !subject->isDrawn ||
        (subject->room >= 0 && subject->room != play->roomCtx.curRoom.num) ||
        Actor_WorldDistXZToActor(viewer, subject) > 480.0f) {
        return false;
    }
    Vec3f from = viewer->world.pos;
    Vec3f to = subject->world.pos;
    from.y += 35.0f;
    to.y += 24.0f;
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

void ClearBubble() {
    if (bubbleActor) {
        NameTag_RemoveAllByTag(BubbleTag);
    }
    bubbleActor = bubbleSubject = nullptr;
    bubbleTimer = bubbleOwner = 0;
    longerRemark = nullptr;
}

void Speak(Actor* actor, u8 recruit, Actor* subject, const char* shortText, const char* longText) {
    ClearBubble();
    bubbleActor = actor;
    bubbleSubject = subject;
    bubbleOwner = recruit;
    bubbleTimer = 75;
    longerRemark = longText;
    NameTag_RegisterForActorWithOptions(actor, shortText, { BubbleTag, 8, { 249, 240, 198, 255 }, true, true });
}

void Forget(void* a) {
    if (a == visitor) visitor = nullptr;
    if (a == bubbleActor || a == bubbleSubject) ClearBubble();
    for (u8 recruit = 1; recruit < TESS_RECRUIT_COUNT; ++recruit) {
        if (a != speakers[recruit]) continue;
        speakers[recruit] = nullptr;
        talkCandidates &= ~(1u << recruit);
        witnessMask &= ~(1u << recruit);
        auto* player = Campaign() ? GET_PLAYER(gPlayState) : nullptr;
        if (player && player->talkActor == a && !(player->actor.flags & ACTOR_FLAG_TALK)) {
            player->talkActor = nullptr;
            player->talkActorDistance = FLT_MAX;
        }
        break;
    }
}

void Reset() {
    visitor = nullptr;
    replay = -1;
    notification = 0;
    witnessMask = 0;
    talkCandidates = 0;
    for (Actor*& speaker : speakers) speaker = nullptr;
    roomRemark = false;
    roomEvents = 0;
    currentRoom = -1;
    ClearBubble();
}

struct Lines {
    const char* look;
    const char* danger;
    const char* talk;
};
const Lines Remarks[] = {
    {},
    { "Let your eyes adjust.", "Stay within reach.", "Light finds narrow openings. I will watch for one while you lead." },
    { "Listen for footsteps.", "I have a clear shot!", "Keep their attention and leave me a clear line for my arrows." },
    { "Solid footing here.", "Stand clear of my hammer!", "A sturdy guard can still be shaken. Watch for my hammer to open it." },
    { "Keep up with me!", "I can reach that one.", "Let the enemy come close. My tether can draw it out of position." },
    { "Check both sides.", "Watch the flank.", "Give a foe two threats to follow and it will turn its back to one." },
    { "A quiet stretch.", "Keep the pressure on!", "I will turn a careless blow aside. Watch what the enemy leaves open." },
    { "Listen before we move.", "Watch its hands.", "Watch an attacker's hands. A small motion can give away the whole strike." },
    { "Room for a good swing.", "Clear the blade!", "This charm keeps me light on my feet. Give the blade a little room, brother." },
    { "I'll stay close.", "Follow the light!", "Watch the light on your target. That is where our next strike can count." },
    { "Ready when you are.", "Take the other side!", "I'll cover you while you work. The choice of where we go is yours." }
};

const char* MessageFor(u16 id) {
    switch (id) {
        case FirstLesson: return "Three phrases make a song. The forest gives the first. Find the bridge where the Bolero began.";
        case EmberLesson: return "The fire holds the second phrase. Seek the chamber of blue ice where the Serenade was taught.";
        case IceLesson: return "The final note rings clear. Return to the Minuet clearing. Someone is waiting to practice.";
        case TrialIntro: return "Three lessons. Face me and raise your shield as I strike. Then dodge the marked blow. Last, strike my hand before I finish casting.";
        case TrialComplete: return "Sheik joined the party. You learned Enemy is casting. Use it to interrupt a caster before the spell lands.";
        case ForgeRequest: return "Brother, prove my blade in a real fight! Finish a Tektite with my sword. Ask a Great Fairy to bless my travel charm afterward.";
        case ForgeProof: return "That cut will do. Take the smith's charm to a Great Fairy and ask for her blessing.";
        case ForgeBlessing: return "The Great Fairy enchanted the travel charm. Return to its maker at the mountain summit.";
        case ForgeJoin: return "Biggoron joined the party. You learned Two or more enemies close together. Use a wide cleave against a gathered group.";
        case MeetHero: return gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK ?
            "I'm Linkle. Looks like we took different roads to get here. Let me take the next one with you!" :
            "I'm Link. We made it here from opposite directions. I'll walk the next stretch with you.";
        case FourthMember: return "Navi joined the combat party! Both ally slots stay available. Watch for her light on your target.";
        case HeroJoined: return gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK ?
            "Linkle joined the party. Choose her in an ally slot whenever you want to travel together." :
            "Link joined the party. Choose him in an ally slot whenever you want to travel together.";
        default: return nullptr;
    }
}

ColliderCylinderInit targetInit = {
    { COLTYPE_NONE, AT_NONE, AC_ON | AC_TYPE_PLAYER, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { DMG_SWORD, 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 24, 66, 0, { 0, 0, 0 } }
};

void Cue(Visitor& v, const char* text) {
    if (v.cue == text) return;
    NameTag_RemoveAllByTag(DrillTag);
    v.cue = text;
    if (text) NameTag_RegisterForActorWithOptions(&v.actor, text, { DrillTag, 60, { 250, 220, 156, 255 }, false });
}

void Init(Actor* actor, PlayState* play) {
    auto& v = *reinterpret_cast<Visitor*>(actor);
    visitor = &v;
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 16.0f);
    Actor_SetScale(actor, 0.01f);
    Actor_SetFocus(actor, LINK_IS_ADULT ? 52.0f : 36.0f);
    actor->targetMode = 6;
    if (actor->params == TESS_RECRUIT_SHEIK) {
        SkelAnime_InitFlex(play, &v.skeleton, (FlexSkeletonHeader*)gSheikSkel, (AnimationHeader*)gSheikIdleAnim,
                           v.joints, v.morph, 17);
        Collider_InitCylinder(play, &v.target);
        Collider_SetCylinder(play, &v.target, actor, &targetInit);
    }
}

void Destroy(Actor* actor, PlayState* play) {
    auto& v = *reinterpret_cast<Visitor*>(actor);
    if (actor->params == TESS_RECRUIT_SHEIK) {
        Collider_DestroyCylinder(play, &v.target);
        ResourceMgr_UnregisterSkeleton(&v.skeleton);
        Cue(v, nullptr);
    }
    Forget(actor);
}

s32 HeroLimb(PlayState*, s32 limb, Gfx** list, Vec3f* pos, Vec3s*, void*) {
    if (!LINK_IS_ADULT && limb == PLAYER_LIMB_ROOT) {
        pos->x *= 0.64f;
        pos->y *= 0.64f;
        pos->z *= 0.64f;
    }
    if (limb == PLAYER_LIMB_L_HAND) *list = (Gfx*)(LINK_IS_ADULT ? gLinkAdultLeftHandNearDL : gLinkChildLeftHandNearDL);
    if (limb == PLAYER_LIMB_R_HAND) *list = (Gfx*)(LINK_IS_ADULT ? gLinkAdultRightHandNearDL : gLinkChildRightHandNearDL);
    if (limb == PLAYER_LIMB_SHEATH) *list = (Gfx*)(LINK_IS_ADULT ? gLinkAdultMasterSwordAndSheathNearDL : gLinkChildSwordAndSheathNearDL);
    if (limb == PLAYER_LIMB_WAIST) *list = (Gfx*)(LINK_IS_ADULT ? gLinkAdultWaistNearDL : gLinkChildWaistNearDL);
    Tesseract_OverrideAppearanceLimb(limb, list, gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK, TESS_OUTFIT_FOREST);
    return 0;
}

bool MeetingScene(PlayState* play, u8 recruit) {
    if (recruit == TESS_RECRUIT_COUNTERPART)
        return play->sceneNum == SCENE_TEMPLE_OF_TIME && play->roomCtx.curRoom.num == 1 &&
               Tesseract_CanRecruitCounterpart() && !Tesseract_HasRecruit(recruit);
    return LINK_IS_ADULT && Revealed() && play->sceneNum == SCENE_SACRED_FOREST_MEADOW &&
           play->roomCtx.curRoom.num == 0 && gSaveContext.ship.tesseract.sheikStep == 3 && !Tesseract_HasRecruit(recruit);
}

void Draw(Actor* actor, PlayState* play) {
    if (!Campaign() || IS_CUTSCENE_LAYER || play->csCtx.state != CS_STATE_IDLE ||
        !MeetingScene(play, static_cast<u8>(actor->params)) || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        (Play_InCsMode(play) && GET_PLAYER(play)->talkActor != actor)) return;
    auto& v = *reinterpret_cast<Visitor*>(actor);
    if (actor->params == TESS_RECRUIT_COUNTERPART) {
        Tesseract_DrawOppositeHero(play, v.joints);
    } else {
        Gfx_SetupDL_25Opa(play->state.gfxCtx);
        Gfx*& opa = play->state.gfxCtx->polyOpa.p;
        gSPSegment(opa++, 0x08, (uintptr_t)gSheikEyeOpenTex);
        gSPSegment(opa++, 0x09, (uintptr_t)gSheikEyeOpenTex);
        SkelAnime_DrawSkeletonOpa(play, &v.skeleton, nullptr, nullptr, nullptr);
    }
}

void Practice(Visitor& v, PlayState* play) {
    auto* player = GET_PLAYER(play);
    if (v.actor.xzDistToPlayer > 240.0f) {
        v.practicing = false;
        Cue(v, nullptr);
        return;
    }
    ++v.clock;
    if (v.clock == 1) {
        Cue(v, v.drill == 0 ? "Guard as I strike!" : v.drill == 1 ? "Dodge my next strike!" : "Interrupt my cast!");
        Animation_MorphToPlayOnce(&v.skeleton, (AnimationHeader*)(v.drill == 2 ? gSheikShowingTriforceOnHandAnim :
                                                                 gSheikDefenseStanceAnim), -2.0f);
        v.strikePosition = player->actor.world.pos;
        v.evading = false;
    }
    const bool shielding = (player->stateFlags1 & PLAYER_STATE1_SHIELDING) != 0;
    v.shieldTicks = shielding ? (v.shieldTicks < 100 ? v.shieldTicks + 1 : 100) : 0;
    if (v.clock == 17 && v.drill < 2) {
        v.strikePosition = player->actor.world.pos;
        Cue(v, v.drill == 0 ? "Strike!" : "Move!");
        Animation_MorphToPlayOnce(&v.skeleton, (AnimationHeader*)gSheikHittingGroundAnim, -2.0f);
    }
    if (v.drill == 1 && v.clock >= 17 && player->focusActor == &v.actor &&
        (play->state.input[0].press.button & BTN_A) && (ABS(play->state.input[0].cur.stick_x) > 15 ||
                                                         play->state.input[0].cur.stick_y < -15)) v.evading = true;

    bool success = false;
    if (v.drill == 2) {
        success = v.clock >= 7 && v.clock <= 34 && (v.target.base.acFlags & AC_HIT) &&
                  v.target.base.ac == &player->actor;
        v.target.base.acFlags &= ~AC_HIT;
        Collider_UpdateCylinder(&v.actor, &v.target);
        CollisionCheck_SetAC(play, &play->colChkCtx, &v.target.base);
    } else if (v.clock == 24) {
        success = v.drill == 0 ? v.actor.xzDistToPlayer < 115.0f && v.shieldTicks && v.shieldTicks <= 10 &&
                                Player_IsFacingActor(&v.actor, 0x2800, play) :
                                v.evading && Math_Vec3f_DistXZ(&player->actor.world.pos, &v.strikePosition) > 28.0f;
    }
    if (success) {
        Audio_PlayActorSound2(&v.actor, NA_SE_SY_CORRECT_CHIME);
        if (++v.drill == 3) {
            v.practicing = false;
            Cue(v, nullptr);
            if (Tesseract_UnlockRecruit(TESS_RECRUIT_SHEIK)) notification = TrialComplete;
        } else {
            Cue(v, "Good. Again.");
            v.clock = -18;
        }
    } else if (v.clock == 35) {
        Cue(v, "Try that one again.");
        v.clock = -18;
    }
}

bool MayOffer(PlayState* play, Actor* actor) {
    auto* player = GET_PLAYER(play);
    if (player->doorType != PLAYER_DOORTYPE_NONE || player->interactRangeActor || player->heldActor ||
        (player->focusActor && player->focusActor != actor) ||
        (player->talkActor && player->talkActor != actor) || !Player_IsFacingActor(actor, 0x3000, play) ||
        actor->xzDistToPlayer > 76.0f || ABS(actor->yDistToPlayer) > 48.0f) return false;
    // Visitors offer during their own update, before some of the original NPCs.
    if (actor->id == visitorId) {
        for (Actor* npc = play->actorCtx.actorLists[ACTORCAT_NPC].head; npc; npc = npc->next) {
            if (npc != actor && npc->id < ACTOR_ID_MAX && npc->update && npc->draw && npc->isDrawn &&
                (npc->flags & ACTOR_FLAG_ATTENTION_ENABLED) && npc->xzDistToPlayer < 95.0f) return false;
        }
    }
    return true;
}

void Update(Actor* actor, PlayState* play) {
    auto& v = *reinterpret_cast<Visitor*>(actor);
    if (!MeetingScene(play, static_cast<u8>(actor->params)) || !Campaign() || IS_CUTSCENE_LAYER) {
        Actor_Kill(actor);
        return;
    }
    if (actor->params == TESS_RECRUIT_SHEIK) SkelAnime_Update(&v.skeleton);
    else {
        auto* idle = (LinkAnimationHeader*)gPlayerAnim_link_normal_wait;
        const int frames = Animation_GetLastFrame(idle) + 1;
        if (frames > 0) AnimationContext_SetLoadFrame(play, idle, play->gameplayFrames % frames, PLAYER_LIMB_MAX, v.joints);
    }
    Actor_ProcessTalkRequest(actor, play);
    if (!Free(play)) {
        Cue(v, nullptr);
        return;
    }
    Math_SmoothStepToS(&actor->shape.rot.y, actor->yawTowardsPlayer, 4, 0x400, 0);
    if (v.practicing) Practice(v, play);
    else if (MayOffer(play, actor) && !HasThreat(play)) {
        actor->textId = actor->params == TESS_RECRUIT_SHEIK ? TrialIntro : MeetHero;
        Actor_OfferTalk(actor, play, 76.0f);
    }
}

void EnsureVisitor(PlayState* play) {
    const u8 recruit = play->sceneNum == SCENE_TEMPLE_OF_TIME ? TESS_RECRUIT_COUNTERPART : TESS_RECRUIT_SHEIK;
    if (visitor || !MeetingScene(play, recruit)) return;
    if (visitorId < 0) {
        ActorDBInit entry = { "Tesseract_Visitor", "Tesseract quest visitor", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_FRIENDLY | ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_UPDATE_CULLING_DISABLED,
                              OBJECT_GAMEPLAY_KEEP, sizeof(Visitor), Init, Destroy, Update, Draw, nullptr };
        visitorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    Vec3f pos = recruit == TESS_RECRUIT_COUNTERPART ? Vec3f{ -105, 0, 1730 } : Vec3f{ 35, 525, -2630 };
    CollisionPoly* poly;
    s32 bg;
    pos.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &pos);
    if (pos.y > BGCHECK_Y_MIN) Actor_Spawn(&play->actorCtx, play, visitorId, pos.x, pos.y, pos.z, 0, 0, 0, recruit);
}

Actor* Speaker(u8 recruit);

void OpenText(u16* id, bool* loadDefault) {
    if (!Campaign()) return;
    auto& record = gSaveContext.ship.tesseract;
    if (*id == 0x305E && gPlayState->sceneNum == SCENE_DEATH_MOUNTAIN_TRAIL && LINK_IS_ADULT &&
        gSaveContext.bgsFlag && !Tesseract_HasRecruit(TESS_RECRUIT_BIGGORON)) {
        if (record.forgeStep == 0) *id = ForgeRequest;
        if (record.forgeStep == 3) *id = ForgeJoin;
    }
    const char* text = MessageFor(*id);
    if (*id == PartyTalk) {
        // Player_StartTalking sets the chosen actor before Message_OpenText runs.
        auto* player = GET_PLAYER(gPlayState);
        for (u8 recruit = 1; player && recruit < TESS_RECRUIT_COUNT; ++recruit) {
            Actor* speaker = Speaker(recruit);
            if (!speaker || speaker != player->talkActor) continue;
            text = Remarks[recruit].talk;
            if (speaker == bubbleActor && longerRemark && currentRoom == gPlayState->roomCtx.curRoom.num &&
                (!bubbleSubject || Visible(gPlayState, speaker, bubbleSubject))) {
                text = longerRemark;
            }
            break;
        }
    }
    ClearBubble();
    if (text) {
        CustomMessage msg(text);
        msg.AutoFormat();
        msg.LoadIntoFont();
        *loadDefault = false;
    }
}

void Discover(PlayState* play) {
    auto& r = gSaveContext.ship.tesseract;
    // All four are native optional C-up hints in the 9.3.1 message table.
    // Earlier hints remain replayable once their contemporary story has passed.
    if (LINK_IS_CHILD || Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) r.naviKnown |= 1;
    if (Flags_GetEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP)) r.naviKnown |= 2;
    if (LINK_IS_ADULT || Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) r.naviKnown |= 4;
    if (Flags_GetEventChkInf(EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP)) r.naviKnown |= 8;
    const u16 nativeHint = ElfMessage_GetCUpText(play);
    for (unsigned i = 0; i < 4; ++i) if (nativeHint == MemoryIds[i]) r.naviKnown |= 1u << i;
}

bool AtLesson(PlayState* play, unsigned step) {
    if (step >= 3 || !LINK_IS_ADULT || !Revealed()) return false;
    const auto& lesson = Lessons[step];
    Vec3f pos = lesson.position;
    return play->sceneNum == lesson.scene && play->roomCtx.curRoom.num == lesson.room &&
           Math_Vec3f_DistXYZ(&GET_PLAYER(play)->actor.world.pos, &pos) < 235.0f;
}

void Tick() {
    if (!Campaign()) return;
    PlayState* play = gPlayState;
    if (currentRoom != play->roomCtx.curRoom.num) {
        currentRoom = play->roomCtx.curRoom.num;
        roomRemark = false;
        roomEvents = 0;
        witnessMask = 0;
        ClearBubble();
    }
    if (!Free(play)) return;
    if (bubbleActor && (bubbleTimer == 0 || --bubbleTimer == 0)) ClearBubble();
    auto* player = GET_PLAYER(play);
    if (!player || !player->naviActor || !player->naviActor->update) return;
    Discover(play);
    if (notification && !HasThreat(play)) {
        const u16 id = notification;
        notification = 0;
        Message_StartTextbox(play, id, player->naviActor);
        return;
    }
    if (replay >= 0) {
        const unsigned i = replay;
        replay = -1;
        if ((gSaveContext.ship.tesseract.naviKnown & (1u << i)) && !HasThreat(play)) {
            player->naviActor->textId = MemoryIds[i];
            Player_StartTalking(play, player->naviActor);
            return;
        }
    }
    EnsureVisitor(play);
    const unsigned step = gSaveContext.ship.tesseract.sheikStep;
    if (!Tesseract_HasRecruit(TESS_RECRUIT_SHEIK) && AtLesson(play, step) &&
        !player->focusActor && player->naviTextId >= 0) {
        player->naviTextId = FirstLesson + step;
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnOpenText>(OpenText);
    gi->RegisterGameHook<GameInteractor::OnActorKill>(Forget);
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>(Forget);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>(Reset);
    gi->RegisterGameHook<GameInteractor::OnSceneInit>([](s16) { Reset(); });
    gi->RegisterGameHook<GameInteractor::OnCameraState>([](PlayState* play) {
        const u32 candidates = talkCandidates;
        talkCandidates = 0;
        const bool switchingRooms = play->transitionMode != TRANS_MODE_OFF ||
                                    play->transitionTrigger != TRANS_TRIGGER_OFF || play->roomCtx.status != 0;
        if (switchingRooms) witnessMask = 0;
        auto* player = Campaign() ? GET_PLAYER(play) : nullptr;
        if (!player || !Free(play)) {
            if (bubbleActor && player && !switchingRooms && currentRoom == play->roomCtx.curRoom.num &&
                play->msgCtx.msgMode == MSGMODE_NONE && play->csCtx.state == CS_STATE_IDLE && player->csAction == 0 &&
                player->talkActor == bubbleActor && (player->actor.flags & ACTOR_FLAG_TALK) &&
                player->actor.textId == PartyTalk) {
                // Native Talk can wait for Link to put an item away before opening the textbox.
                if (bubbleTimer) NameTag_RemoveAllByTag(BubbleTag);
                bubbleTimer = 0;
            } else {
                ClearBubble();
            }
            return;
        }
        if (bubbleActor && (!Tesseract_IsInParty(bubbleOwner) || !Visible(play, &player->actor, bubbleActor) ||
                            (bubbleSubject && !Visible(play, bubbleActor, bubbleSubject)))) ClearBubble();

        // Native actors have already offered Talk, doors and other interactions for the next player update.
        if (!candidates || player->talkActor || HasThreat(play)) return;
        Actor* chosen = nullptr;
        for (u8 recruit = 1; recruit < TESS_RECRUIT_COUNT; ++recruit) {
            if (!(candidates & (1u << recruit))) continue;
            Actor* actor = Speaker(recruit);
            if (actor && MayOffer(play, actor) && Visible(play, &player->actor, actor) &&
                (!chosen || actor->xzDistToPlayer < chosen->xzDistToPlayer)) chosen = actor;
        }
        if (chosen && Actor_OfferTalk(chosen, play, 76.0f)) chosen->textId = PartyTalk;
    });
    gi->RegisterGameHook<GameInteractor::OnFlagSet>([](s16 type, s16 flag) {
        if (!Campaign() || type != FLAG_EVENT_CHECK_INF || flag != EVENTCHKINF_BOMBED_DODONGOS_CAVERN_ENTRANCE ||
            gPlayState->sceneNum != SCENE_DEATH_MOUNTAIN_TRAIL) return;
        for (Actor* rock = gPlayState->actorCtx.actorLists[ACTORCAT_PROP].head; rock; rock = rock->next) {
            if (rock->id != ACTOR_BG_SPOT16_BOMBSTONE || rock->params != 0xFF) continue;
            for (u8 recruit : gSaveContext.ship.tesseract.activeParty) {
                Actor* actor = Speaker(recruit);
                if (actor && actor->draw && actor->isDrawn && Visible(gPlayState, actor, rock))
                    witnessMask |= 1u << recruit;
            }
        }
    });
}
static RegisterShipInitFunc registerStory(Register);

Actor* Speaker(u8 recruit) {
    if (recruit == TESS_RECRUIT_NONE || recruit > TESS_RECRUIT_COUNTERPART || !Tesseract_IsInParty(recruit)) return nullptr;
    // Compare borrowed addresses with the live room list before dereferencing.
    for (Actor* a = gPlayState->actorCtx.actorLists[ACTORCAT_NPC].head; a; a = a->next) {
        if (a == speakers[recruit] && a->update && (a->room < 0 || a->room == gPlayState->roomCtx.curRoom.num)) return a;
    }
    return nullptr;
}

unsigned CountBits(u8 bits) {
    unsigned n = 0;
    for (unsigned i = 0; i < 4; ++i) n += (bits >> i) & 1;
    return n;
}

const char* Rumor(unsigned type) {
    if (!Campaign()) return nullptr;
    auto& r = gSaveContext.ship.tesseract;
    if (type == 0 && Revealed() && !Tesseract_HasRecruit(TESS_RECRUIT_SHEIK) && r.sheikStep < 4)
        return SheikHints[r.sheikStep];
    if (type == 1 && gSaveContext.bgsFlag && !Tesseract_HasRecruit(TESS_RECRUIT_BIGGORON) && r.forgeStep < 4)
        return ForgeHints[r.forgeStep];
    if (type == 2 && Tesseract_CanRecruitCounterpart() && !Tesseract_HasRecruit(TESS_RECRUIT_COUNTERPART))
        return "Temple of Time: Someone has followed your travels to the nave.";
    return nullptr;
}
} // namespace

extern "C" size_t Tesseract_GetRumorCount() {
    size_t count = 0;
    for (unsigned i = 0; i < 3; ++i) if (Rumor(i)) ++count;
    return count;
}

extern "C" const char* Tesseract_GetRumor(size_t index) {
    for (unsigned i = 0; i < 3; ++i) {
        const char* line = Rumor(i);
        if (line && index-- == 0) return line;
    }
    return nullptr;
}

extern "C" unsigned Tesseract_NaviHeardCount() {
    return Campaign() ? CountBits(gSaveContext.ship.tesseract.naviHeard) : 0;
}
extern "C" unsigned Tesseract_NaviKnownCount() {
    return Campaign() ? CountBits(gSaveContext.ship.tesseract.naviKnown) : 0;
}
extern "C" const char* Tesseract_NaviMemoryName(unsigned i) {
    return Campaign() && i < 4 && (gSaveContext.ship.tesseract.naviKnown & (1u << i)) ? MemoryNames[i] : nullptr;
}
extern "C" bool Tesseract_ReplayNavi(unsigned i) {
    if (!Tesseract_NaviMemoryName(i) || replay >= 0 || HasThreat(gPlayState)) return false;
    replay = i;
    return true;
}

extern "C" void Tesseract_CompleteStoryText(PlayState* play, u16 id, bool skipped) {
    if (!Campaign() || play != gPlayState || play->transitionTrigger != TRANS_TRIGGER_OFF) return;
    auto& r = gSaveContext.ship.tesseract;
    auto* player = GET_PLAYER(play);
    if (play->msgCtx.talkActor == player->naviActor && player->naviActor && !skipped) {
        for (unsigned i = 0; i < 4; ++i) {
            if (id != MemoryIds[i]) continue;
            r.naviKnown |= 1u << i;
            r.naviHeard |= 1u << i;
            if (r.naviHeard == 15 && Tesseract_UnlockRecruit(TESS_RECRUIT_NAVI)) notification = FourthMember;
            return;
        }
    }
    if (id >= FirstLesson && id <= IceLesson && AtLesson(play, r.sheikStep) && id == FirstLesson + r.sheikStep) {
        ++r.sheikStep;
    } else if (id == TrialIntro && visitor && visitor->actor.params == TESS_RECRUIT_SHEIK && MeetingScene(play, TESS_RECRUIT_SHEIK)) {
        visitor->practicing = true;
        visitor->shieldTicks = 0;
        visitor->clock = 0;
        visitor->drill = 0;
        visitor->target.base.acFlags &= ~AC_HIT;
    } else if (id == MeetHero && visitor && visitor->actor.params == TESS_RECRUIT_COUNTERPART && MeetingScene(play, TESS_RECRUIT_COUNTERPART)) {
        if (Tesseract_UnlockRecruit(TESS_RECRUIT_COUNTERPART)) notification = HeroJoined;
    } else if (id == ForgeRequest && gSaveContext.bgsFlag && !r.forgeStep) {
        r.forgeStep = 1;
    } else if (id == ForgeJoin && r.forgeStep == 3 && gSaveContext.bgsFlag) {
        Tesseract_UnlockRecruit(TESS_RECRUIT_BIGGORON);
    }
}

extern "C" void Tesseract_ForgeTektite(PlayState* play, const ColliderInfo* hit) {
    if (!Campaign() || gSaveContext.ship.tesseract.forgeStep != 1 || !gSaveContext.bgsFlag ||
        !hit || !hit->acHit || !hit->acHitInfo || hit->acHit->actor != &GET_PLAYER(play)->actor ||
        !(hit->acHitInfo->toucher.dmgFlags & (DMG_SLASH_GIANT | DMG_SPIN_GIANT | DMG_JUMP_GIANT))) return;
    gSaveContext.ship.tesseract.forgeStep = 2;
    notification = ForgeProof;
}

extern "C" void Tesseract_FairyBlessing() {
    if (Campaign() && gSaveContext.ship.tesseract.forgeStep == 2) {
        gSaveContext.ship.tesseract.forgeStep = 3;
        notification = ForgeBlessing;
    }
}

extern "C" void Tesseract_DrawOppositeHero(PlayState* play, Vec3s* joints) {
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Gfx*& opa = play->state.gfxCtx->polyOpa.p;
    gSPSegment(opa++, 0x08, (uintptr_t)(LINK_IS_ADULT ? gLinkAdultEyesOpenTex : gLinkChildEyesOpenTex));
    gSPSegment(opa++, 0x09, (uintptr_t)(LINK_IS_ADULT ? gLinkAdultMouth1Tex : gLinkChildMouth1Tex));
    gDPSetEnvColor(opa++, 30, 105, 50, 255);
    SkelAnime& skeleton = GET_PLAYER(play)->skelAnime;
    SkelAnime_DrawFlexLod(play, skeleton.skeleton, joints, skeleton.dListCount, HeroLimb, nullptr, nullptr, 0);
}

extern "C" void Tesseract_UpdateCompanionTalk(PlayState* play, Actor* actor, u8 recruit) {
    if (!Campaign() || !actor || recruit == TESS_RECRUIT_NONE || recruit > TESS_RECRUIT_COUNTERPART ||
        !(Tesseract_IsInParty(recruit) || (recruit == TESS_RECRUIT_NAVI && Tesseract_HasRecruit(recruit)))) return;
    speakers[recruit] = actor;
    if (actor->textId == PartyTalk) Actor_ProcessTalkRequest(actor, play);
    if (!Free(play) || !actor->isDrawn) return;
    talkCandidates |= 1u << recruit;
    const bool danger = HasThreat(play);
    if (!danger && (witnessMask & (1u << recruit)) && Flags_GetEventChkInf(EVENTCHKINF_BOMBED_DODONGOS_CAVERN_ENTRANCE)) {
        witnessMask = 0;
        Speak(actor, recruit, nullptr, "There's our way in.", "The blast cleared the entrance. We can reach the cavern now.");
        return;
    }
    if (recruit == TESS_RECRUIT_DARUNIA && LINK_IS_CHILD && !danger) {
        if (play->sceneNum == SCENE_GORON_CITY && !(gSaveContext.ship.tesseract.witnessedMeetings & 1)) {
            for (Actor* npc = play->actorCtx.actorLists[ACTORCAT_NPC].head; npc; npc = npc->next) {
                if (npc->id != ACTOR_EN_DU || !Visible(play, actor, npc)) continue;
                Speak(actor, recruit, npc, "That's me all right.", "I know that scowl. Let him speak for himself, brother.");
                gSaveContext.ship.tesseract.witnessedMeetings |= 1;
                return;
            }
        }
        if (!(roomEvents & 1) && play->sceneNum == SCENE_DEATH_MOUNTAIN_TRAIL &&
            !Flags_GetEventChkInf(EVENTCHKINF_BOMBED_DODONGOS_CAVERN_ENTRANCE)) {
            for (Actor* rock = play->actorCtx.actorLists[ACTORCAT_PROP].head; rock; rock = rock->next) {
                if (rock->id != ACTOR_BG_SPOT16_BOMBSTONE || rock->params != 0xFF || !Visible(play, actor, rock)) continue;
                Speak(actor, recruit, rock, "The cavern's\nstill sealed.", "Back here already, brother? That boulder is still in our way.");
                roomEvents |= 1;
                return;
            }
        }
    }
    if (danger && recruit == TESS_RECRUIT_IMPA && Tesseract_IsInParty(TESS_RECRUIT_SHEIK) && !(roomEvents & 2)) {
        Actor* sheik = Speaker(TESS_RECRUIT_SHEIK);
        if (sheik) for (Actor* e = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; e; e = e->next) {
            if (!(e->flags & ACTOR_FLAG_HOSTILE) || e->speedXZ < 1.0f || Actor_WorldDistXZToActor(e, sheik) > 160.0f)
                continue;
            const s16 side = Actor_WorldYawTowardActor(sheik, e) - sheik->shape.rot.y;
            const s16 approach = Actor_WorldYawTowardActor(e, sheik) - e->world.rot.y;
            if (side < -0x1800 && side > -0x6000 && ABS((s32)approach) < 0x2600 && Visible(play, actor, e)) {
                Speak(actor, recruit, e, "Sheik. On your left.", "The enemy was closing on your ally's left flank.");
                roomEvents |= 2;
                return;
            }
        }
    }
    if (danger && !bubbleActor && !(roomEvents & 4)) {
        Actor* enemy = GET_PLAYER(play)->focusActor;
        if (enemy && (enemy->flags & ACTOR_FLAG_HOSTILE) && Visible(play, actor, enemy)) {
            Speak(actor, recruit, enemy, Remarks[recruit].danger, Remarks[recruit].talk);
            roomEvents |= 4;
        }
    } else if (!danger && !bubbleActor && !roomRemark && actor->xzDistToPlayer < 150.0f && play->gameplayFrames > 45) {
        roomRemark = true;
        Speak(actor, recruit, nullptr, Remarks[recruit].look, Remarks[recruit].talk);
    }
}

extern "C" void Tesseract_CompanionSawGuardBreak(PlayState* play, Actor* target) {
    if (!Campaign() || !Free(play) || (roomEvents & 8)) return;
    Actor* saria = Speaker(TESS_RECRUIT_SARIA);
    if (saria && Visible(play, saria, target)) {
        roomEvents |= 8;
        const char* line = gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK ? "Now, Link!" : "Now, Linkle!";
        Speak(saria, TESS_RECRUIT_SARIA, target, line, "The guard dropped just then. That's our opening.");
    }
}

extern "C" bool Tesseract_NaviWarn(PlayState* play, Actor* threat, const char* line) {
    if (!Campaign() || !Free(play)) return false;
    Player* player = GET_PLAYER(play);
    Actor* navi = player->naviActor;
    if ((player->actor.flags & ACTOR_FLAG_TALK) || player->naviTextId < 0 ||
        !Visible(play, &player->actor, navi) || !Visible(play, navi, threat)) {
        return false;
    }
    Speak(navi, TESS_RECRUIT_NAVI, threat, line, nullptr);
    bubbleTimer = 28;
    return true;
}

extern "C" void Tesseract_StoryNamedPack(PlayState* play, Actor* lead, bool swift) {
    if (!Campaign() || !Free(play) || (roomEvents & 16)) return;
    for (u8 recruit : gSaveContext.ship.tesseract.activeParty) {
        Actor* actor = Speaker(recruit);
        if (actor && Visible(play, actor, lead)) {
            roomEvents |= 16;
            Speak(actor, recruit, lead, swift ? "That one moves fast!" : "Watch its reach!",
                  swift ? "We saw how quickly the leader could cross the gap. Keep space around you." :
                          "That leader has a longer reach than the others. Step outside its swing.");
            break;
        }
    }
}

extern "C" void Tesseract_StoryDungeonEvent(PlayState* play, Actor* subject, u8 cue) {
    static const char* calls[] = { "Our rupees!", "It's about to flee!", "Someone needs help!" };
    static const char* replies[] = { "I saw that thief reach for the purse.", "It was preparing to vanish in smoke.",
                                     "That traveler was already under attack when we arrived." };
    if (!Campaign() || !Free(play) || cue >= ARRAY_COUNT(calls)) return;
    const unsigned seen = 32u << cue;
    if (roomEvents & seen) return;
    for (u8 recruit : gSaveContext.ship.tesseract.activeParty) {
        Actor* speaker = Speaker(recruit);
        if (speaker && Visible(play, speaker, subject)) {
            roomEvents |= seen;
            Speak(speaker, recruit, subject, calls[cue], replies[cue]);
            break;
        }
    }
}
