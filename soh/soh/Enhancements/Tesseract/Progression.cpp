#include "Progression.h"
#include "Appearance.h"
#include "Campaign.h"
#include "Companions.h"
#include "Darunia.h"
#include "DungeonEvents.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "HeroCombat.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Notification/Notification.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

extern "C" {
#include "global.h"
#include "objects/object_skb/object_skb.h"
extern PlayState* gPlayState;
}

namespace {
struct Profile {
    u8 base[TESS_STAT_COUNT], growth[TESS_STAT_COUNT]; // Growth points per ten levels.
    u8 affinity;
};
constexpr Profile profiles[] = {
    {{7,7,5,5,7}, {6,6,4,4,6}, TESS_AFFINITY_PHYSICAL}, // Lead
    {{3,4,9,9,5}, {3,4,9,8,4}, TESS_AFFINITY_LIGHT},
    {{4,10,5,6,5}, {4,9,5,6,4}, TESS_AFFINITY_SLOW},
    {{10,3,3,4,10}, {9,3,3,4,9}, TESS_AFFINITY_FIRE},
    {{5,7,7,7,5}, {4,6,7,7,4}, TESS_AFFINITY_WATER},
    {{6,9,5,5,6}, {6,8,4,4,6}, TESS_AFFINITY_SHADOW},
    {{8,6,4,5,8}, {7,5,4,5,7}, TESS_AFFINITY_PHYSICAL},
    {{5,10,6,5,5}, {4,9,6,4,5}, TESS_AFFINITY_SHADOW},
    {{11,3,3,3,11}, {10,3,2,3,10}, TESS_AFFINITY_FIRE},
    {{2,8,9,10,3}, {2,7,8,9,2}, TESS_AFFINITY_LIGHT},
    {{7,7,5,5,7}, {6,6,4,4,6}, TESS_AFFINITY_PHYSICAL},
    {{6,7,4,5,7}, {6,7,4,5,7}, TESS_AFFINITY_PHYSICAL}, // Mido
    {{3,8,7,8,4}, {3,8,7,8,4}, TESS_AFFINITY_MAGIC}, // Fado
    {{4,6,8,8,5}, {4,6,8,8,5}, TESS_AFFINITY_LIGHT}, // Know-It-All Brother
    {{4,7,6,9,6}, {4,7,6,9,6}, TESS_AFFINITY_SLOW}, // Malon
    {{8,4,4,6,8}, {8,4,4,5,8}, TESS_AFFINITY_PHYSICAL}, // Talon
    {{7,8,4,4,7}, {7,8,4,3,6}, TESS_AFFINITY_PHYSICAL}, // Ingo
    {{9,7,3,3,9}, {8,7,2,3,8}, TESS_AFFINITY_SLOW}, // Epona
    {{8,5,4,4,9}, {8,5,3,4,9}, TESS_AFFINITY_FIRE}, // Darunia's son
    {{9,6,3,3,9}, {9,5,3,3,8}, TESS_AFFINITY_FIRE}, // Rolling Goron
    {{9,3,5,5,10}, {8,3,5,5,9}, TESS_AFFINITY_FIRE}, // Medigoron
    {{5,8,7,6,5}, {5,8,7,6,5}, TESS_AFFINITY_WATER}, // Diving Instructor
    {{4,6,7,9,6}, {4,6,7,8,6}, TESS_AFFINITY_WATER}, // Zora Shopkeeper
    {{8,3,6,7,10}, {8,3,5,6,9}, TESS_AFFINITY_WATER}, // King Zora
    {{6,5,8,7,6}, {5,5,8,7,6}, TESS_AFFINITY_SHADOW}, // Dampé
    {{4,8,6,8,5}, {4,7,6,8,5}, TESS_AFFINITY_POISON}, // Cucco Lady
    {{3,5,8,10,5}, {3,5,8,9,5}, TESS_AFFINITY_POISON}, // Granny
    {{3,5,10,8,5}, {3,5,9,8,5}, TESS_AFFINITY_ICE}, // Lakeside Scientist
    {{6,8,5,6,6}, {6,8,5,6,5}, TESS_AFFINITY_WATER}, // Fishing Pond Owner
    {{4,6,8,8,5}, {4,6,8,8,5}, TESS_AFFINITY_MAGIC}, // Guru-Guru
    {{8,4,4,5,9}, {8,4,4,5,8}, TESS_AFFINITY_PHYSICAL}, // Carpenter Boss
    {{7,6,4,5,8}, {7,6,4,5,8}, TESS_AFFINITY_PHYSICAL}, // Rescued Carpenter
    {{4,6,9,8,5}, {4,6,8,8,5}, TESS_AFFINITY_SHADOW}, // Poe Collector
    {{4,7,8,7,5}, {4,7,8,7,5}, TESS_AFFINITY_MAGIC}, // Happy Mask Salesman
    {{5,9,4,5,6}, {5,8,4,5,6}, TESS_AFFINITY_SLOW}, // Richard
    {{7,8,4,5,7}, {7,8,4,5,6}, TESS_AFFINITY_PHYSICAL}, // Gerudo Guard
    {{5,10,5,5,5}, {5,9,5,5,5}, TESS_AFFINITY_SLOW}, // Archery Attendant
    {{7,7,5,5,7}, {7,7,5,5,7}, TESS_AFFINITY_PHYSICAL}, // Training Ground Attendant
    {{3,9,8,7,4}, {3,8,8,7,4}, TESS_AFFINITY_SHADOW}, // Skull Kid
    {{4,8,7,7,5}, {4,8,7,6,5}, TESS_AFFINITY_POISON}, // Business Scrub
    {{5,5,7,7,9}, {5,5,7,7,8}, TESS_AFFINITY_PHYSICAL}, // Pierre
    {{4,8,7,7,6}, {4,7,7,7,6}, TESS_AFFINITY_POISON}, // Skulltula Family Member
    {{5,8,7,8,5}, {5,7,7,8,5}, TESS_AFFINITY_LIGHT}, // Kaepora Gaebora
    {{4,7,9,7,5}, {4,7,8,7,5}, TESS_AFFINITY_SHADOW}, // Wandering Poe
    {{8,7,4,4,8}, {8,7,4,4,8}, TESS_AFFINITY_SHADOW}, // Stalfos Challenger
    {{4,9,6,8,5}, {4,8,6,8,5}, TESS_AFFINITY_WATER}, // Zora Courier
    {{7,6,4,6,8}, {7,6,4,6,8}, TESS_AFFINITY_PHYSICAL}, // Hyrule Guard
};
static_assert(ARRAY_COUNT(profiles) == TESS_RECRUIT_COUNT);
constexpr const char* moves[][TESS_ACTION_COUNT] = {
    {"Attack","Sword and Guard","Shield Counter","Focused Strike","Dodge Counter","Guard Follow-up","Focus Shot","", "Knight's Recovery","Shield-break Combo"},
    {"Attack","Light Shot","Ward","Dispelling Shot","Spell Ward","Dispel Follow-up","Suppress Magic","Radiant Shot","Guard Weakener","Dispelling Circle"},
    {"Attack","Cover Shot","Pinning Arrow","Interrupt Shot","Long Pin","Slowing Arrow","Overwatch","Split Shot","Rescue Shot","Forest Volley"},
    {"Attack","Hammer Strike","Ground Slam","Brace","Guard Tremor","Heavy Check","Counter Slam","Megaton Strike","Steadying Strike","Hammer Line"},
    {"Attack","Tether","Rescue Line","Water Burst","Long Tether","Water Guard","Water Follow-up","Double Tether","Tether Opening","Current Sweep"},
    {"Attack","Hover Step","Flank Strike","Feint","Hover Pivot","Decoy Feint","Thrust Counter","Hover Counter","Clean Landing","Twin Intercept"},
    {"Attack","Mirror Guard","Reflect","Gauntlet Counter","Aimed Reflection","Scimitar Riposte","Shield Stance","Mirror Bastion","Tempered Guard","Mirror Lance"},
    {"Attack","Smoke Feint","Needle Follow-up","Prepared Needle","Feint Strike","Caster Interrupt","Smoke Screen","Sure Feint","Open Guard","Twin Needles"},
    {"Attack","Forge Cleave","Set Feet","Guard Sweep","Cleave Recovery","Retaliation","Armor Seam","Forge Follow-through","Steady Cleave","Quarry Break"},
    {"Attack","Weakness Mark","Early Warning","Focused Mark","Inspect Weakness","Heavy Warning","Wounded Ward","Great Fairy Ward","Forewarning","Fairy Aegis"},
    {"Attack","Sword and Guard","Shield Counter","Focused Strike","Dodge Counter","Guard Follow-up","Focus Shot","Knight's Counter","Knight's Recovery","Shield-break Combo"},
};
constexpr const char* bursts[] = {"Hero's Sweep","Daybreak","Canopy Volley","Fault Line","Undertow","Shadow Pass",
                                  "Sun Mirror","Vanishing Act","Forge Splitter","Fairy Flare","Hero's Sweep"};
constexpr const char* expansionBursts[] = {
    "Forest Watch", "Hidden Trail", "Patrol Warning", "Ranch Rally", "Crate Break", "Saddle Sweep", "Wild Gallop",
    "Cinder Roll", "Mountain Charge", "Quarry Stand", "Deep Current", "Reef Bubble", "Royal Bulwark",
    "Lantern Light", "Cucco Swarm", "Herbal Reserve", "Elemental Mixture", "Big Catch", "Windmill Tempo",
    "Timber Stand", "Narrow Defense", "Spirit Lantern", "Masked Diversion", "Pack Alarm",
    "Desert Opening", "Steady Volley", "First Breach", "Lost Woods Echo", "Scrub Volley", "Scarecrow Stand",
    "Web Break", "Overhead Warning", "Will-o'-the-Wisp", "Bone Breaker", "River Rescue", "Castle Watch",
};
constexpr const char* expansionSignatures[] = {
    "Intercept", "Trail Mark", "Lookout", "Rally Call", "Crate Guard", "Flank Strike", "Hind Kick",
    "Guard Roll", "Scatter Roll", "Forge Guard", "Water Shot", "Bubble Guard", "Royal Stand",
    "Lantern Strike", "Remedy", "Herbal Remedy", "Element Ward", "Bait Hook", "Quick Tempo",
    "Timber Guard", "Close Cover", "Spectral Shot", "Mask Feint", "Warning Bark",
    "Spear Opening", "Countershot", "Guard Read", "Decoy Shot", "Nut Shot", "Plant Feet",
    "Cut Snare", "Pack Watch", "Ghost Light", "Shield Splitter", "Swift Relief", "Caster Cover",
};
static_assert(ARRAY_COUNT(moves) == TESS_RECRUIT_MIDO);
static_assert(ARRAY_COUNT(bursts) == TESS_RECRUIT_MIDO);
static_assert(ARRAY_COUNT(expansionBursts) + TESS_RECRUIT_MIDO == TESS_RECRUIT_COUNT);
static_assert(ARRAY_COUNT(expansionSignatures) == ARRAY_COUNT(expansionBursts));
constexpr const char* affinities[] = {"Physical","Fire","Ice","Water","Light","Shadow","Magic","Slow","Poison"};
constexpr u8 PersonalTrialLevel = 50;
constexpr u8 MasteryTrialLevel = 85;
constexpr u8 requiredLevels[] = {1,1,10,25,40,55,70,PersonalTrialLevel,MasteryTrialLevel,100};
struct Drill {
    u8 count;
    u8 events[4];
    u8 secondOpponentAt = 0;
};
constexpr Drill personalDrills[] = {
    {},
    {1,{TESS_TRIAL_LIGHT_OPENING}},
    {2,{TESS_TRIAL_INTERRUPT,TESS_TRIAL_MOVING_SHOT}},
    {2,{TESS_TRIAL_GUARD_BREAK,TESS_TRIAL_RECOVERY}},
    {2,{TESS_TRIAL_TETHER,TESS_TRIAL_RESCUE}},
    {3,{TESS_TRIAL_HOVER,TESS_TRIAL_EVADE,TESS_TRIAL_FLANK}},
    {3,{TESS_TRIAL_PROJECTILE_GUARD,TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER}},
    {2,{TESS_TRIAL_FEINT,TESS_TRIAL_CASTER_INTERRUPT},1},
    {2,{TESS_TRIAL_GUARD_BREAK,TESS_TRIAL_RECOVERY}},
    {2,{TESS_TRIAL_MARK,TESS_TRIAL_WARD}},
    {2,{TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER}},
};
constexpr Drill masteryDrills[] = {
    {4,{TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER,TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER},2},
    {2,{TESS_TRIAL_LIGHT_OPENING,TESS_TRIAL_LIGHT_OPENING},1},
    {2,{TESS_TRIAL_RESCUE_SHOT,TESS_TRIAL_RESCUE_SHOT},1},
    {3,{TESS_TRIAL_GUARD_BREAK,TESS_TRIAL_RECOVERY,TESS_TRIAL_GUARD_BREAK},2},
    {2,{TESS_TRIAL_TETHER,TESS_TRIAL_FOLLOW_UP}},
    {2,{TESS_TRIAL_EVADE,TESS_TRIAL_HOVER}},
    {4,{TESS_TRIAL_PROJECTILE_GUARD,TESS_TRIAL_PROJECTILE_GUARD,TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER},1},
    {2,{TESS_TRIAL_FEINT,TESS_TRIAL_FOLLOW_UP}},
    {4,{TESS_TRIAL_GUARD_BREAK,TESS_TRIAL_RECOVERY,TESS_TRIAL_GUARD_BREAK,TESS_TRIAL_RECOVERY},2},
    {3,{TESS_TRIAL_WARD,TESS_TRIAL_WARD,TESS_TRIAL_MARK},1},
    {4,{TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER,TESS_TRIAL_BLOCK,TESS_TRIAL_COUNTER},2},
};
static_assert(ARRAY_COUNT(personalDrills) == TESS_RECRUIT_MIDO);
static_assert(ARRAY_COUNT(masteryDrills) == TESS_RECRUIT_MIDO);
constexpr const char* objectives[] = {
    "Light Shot through the open spell ward", "Interrupt the windup with an arrow", "Swing as Saria's arrow lands",
    "Break the armored guard", "Get through the counterattack", "Tether the moving opponent", "Run away from the tether",
    "Hover Step across the marked strip", "Hover Step through the incoming strike", "Strike the exposed flank",
    "Mirror Guard a shot aimed at you", "Block the telegraphed blow", "Counter through the opening",
    "Use Smoke Feint to draw the strike", "Lock the other foe and interrupt its cast", "Mark the opponent",
    "Have Navi ward the incoming spell", "Interrupt the strike aimed at the lead", "Strike while the opening lasts",
    "Land the fighter's ordered action on the practice opponent",
    "Use the fighter's ordered support action on an ally",
};
static_assert(ARRAY_COUNT(objectives) == TESS_TRIAL_COMPANION_SUPPORT + 1);
constexpr s16 bossIds[] = { ACTOR_BOSS_GOMA, ACTOR_BOSS_DODONGO, ACTOR_BOSS_VA, ACTOR_BOSS_GANONDROF, ACTOR_BOSS_FD2,
                            ACTOR_BOSS_MO, ACTOR_BOSS_SST, ACTOR_BOSS_TW, ACTOR_BOSS_GANON, ACTOR_BOSS_GANON2 };

struct Trial {
    bool active, mastery, ordered, complete, failed, strip, hit;
    u8 fighter, step, misses;
    Drill drill;
    s16 clock;
    u16 elapsed;
    u32 stripReadyFrame;
    Actor* opponents[2];
    Actor* bait;
    Actor* strikeTarget;
    Vec3f origin, rescueFrom, stripCenter, stripNormal;
};
Trial trial{};
s16 trialActorId = -1;
constexpr s16 WindupStart = 32;
constexpr s16 StrikeFrame = 68;
constexpr s16 CycleEnd = 112;
constexpr f32 PracticeRadius = 235.0f;
constexpr f32 PracticeMeleeReach = 92.0f;

struct PracticeOpponent {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[20], morph[20];
    ColliderCylinder body, attack;
    Vec3f shot, shotVelocity;
    s16 shotTicks;
    bool projectile;
};
ColliderCylinderInit practiceBody = {
    { COLTYPE_HIT6, AT_NONE, AC_ON | AC_TYPE_PLAYER, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { 0xFFFFFFFF, 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 22, 48, 0, { 0, 0, 0 } },
};
ColliderCylinderInit practiceAttack = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_ENEMY, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_DEKU_STICK, 0, 4 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 23, 35, 0, { 0, 0, 0 } },
};
struct XPRecipients {
    u64 active = 0;
    u64 reserves = 0;
};
XPRecipients ordinaryRecipients;
u16 trackedEncounter;
s16 combatScene = -1, combatRoom = -1;
u8 quietFrames;
struct RedoubtProtection {
    const Actor* wearer = nullptr;
    u32 copy = 0;
    u32 started = 0;
    u8 firstId = TESS_RECRUIT_COUNT;
    bool used = false;
} redoubt;
u32 contributionFrame[TESS_RECRUIT_COUNT];
constexpr u32 FirstAidWindow = 120;
struct RecentRevival {
    u32 frame = 0;
    s16 scene = -1;
    s16 room = -1;
};
RecentRevival recentRevivals[TESS_RECRUIT_COUNT];
bool leadReviving;

void RememberRevival(PlayState* play, u8 id) {
    if (!play) return;
    recentRevivals[id] = { play->gameplayFrames, play->sceneNum, play->roomCtx.curRoom.num };
    Tesseract_CreatureAllyRevived(play, id);
}

void TrackLeadRevival(PlayState* play) {
    const auto state = play->gameOverCtx.state;
    const bool down = (GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_DEAD) || gSaveContext.health <= 0;
    if (down) {
        recentRevivals[0] = {};
        if (state >= GAMEOVER_REVIVE_START && state <= GAMEOVER_REVIVE_FADE_OUT) {
            leadReviving = true;
        } else if (state != GAMEOVER_INACTIVE) {
            leadReviving = false;
        }
    } else if (leadReviving && !gSaveContext.healthAccumulator) {
        leadReviving = false;
        RememberRevival(play, 0);
    }
}
u64 encounterArtifactUsers;
u64 encounterPaidRevivers;
u64 encounterTemperedHeartUsers;
struct EarlyParry {
    s16 scene = -1;
    s16 room = -1;
    u16 encounter = 0;
    u32 copy = 0;
    bool sawGuard = false;
    u8 orphanQuietFrames = 0;
};
EarlyParry earlyParry;

void SyncEarlyParry(PlayState* play) {
    const u16 encounter = gSaveContext.ship.tesseract.encounterKey;
    if (earlyParry.scene != play->sceneNum || earlyParry.room != play->roomCtx.curRoom.num ||
        earlyParry.encounter != encounter) {
        earlyParry = { play->sceneNum, play->roomCtx.curRoom.num, encounter };
    }
}
struct QuickCast {
    u32 frame;
    s16 room;
    bool ready;
};
QuickCast quickCasts[TESS_RECRUIT_COUNT];

bool Owned(u8 id) {
    return gSaveContext.ship.tesseractEnabled && (id == 0 || Tesseract_HasRecruit(id));
}
bool Active(u8 id) {
    return Owned(id) && (id == 0 || Tesseract_IsInParty(id));
}
u64 ActiveMask() {
    u64 mask = 0;
    for (u8 i = 0; i < TESS_RECRUIT_COUNT; ++i) {
        if (Active(i)) mask |= 1ULL << i;
    }
    return mask;
}

XPRecipients CaptureXPRecipients(u64 eligible = std::numeric_limits<u64>::max()) {
    const u64 active = ActiveMask();
    // A deployed fighter outside the combat snapshot is ineligible for both shares.
    const u64 reserves = gSaveContext.ship.tesseract.recruits & ~active & ~1ULL;
    return { active & eligible, reserves };
}

bool FightNearby(PlayState* play, float range = 380.0f) {
    for (auto category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
        for (Actor* a = play->actorCtx.actorLists[category].head; a; a = a->next) {
            if (a->update && !Tesseract_IsTrialTarget(a) && (a->flags & ACTOR_FLAG_HOSTILE) &&
                (category == ACTORCAT_BOSS || a->xzDistToPlayer < range) &&
                (a->room < 0 || a->room == play->roomCtx.curRoom.num)) return true;
        }
    }
    return false;
}

void RecoverDowned() {
    const u8 recovery = Tesseract_RuleChoice(&gSaveContext.ship.tesseract.difficulty, TESS_RULE_RECOVERY);
    for (u8 id = TESS_RECRUIT_RAURU; id < TESS_RECRUIT_COUNT; ++id) {
        auto& fighter = gSaveContext.ship.tesseract.fighters[id];
        if (!fighter.downed) continue;
        TesseractFighterSheet sheet{};
        if (!Tesseract_GetFighterSheet(id, &sheet)) continue;
        const s32 restored = recovery == 0 ? sheet.hp : recovery == 1 ? std::max(1, sheet.hp / 2) : 1;
        fighter.hpSpent = sheet.hp - restored;
        fighter.downed = false;
    }
}

const Drill& CurrentDrill() { return trial.drill; }
u8 TrialPhase() { return CurrentDrill().events[trial.step]; }
bool UseSecondOpponent() {
    const u8 secondOpponentAt = CurrentDrill().secondOpponentAt;
    return secondOpponentAt && trial.step >= secondOpponentAt;
}

bool InPracticeRoom(PlayState* play) {
    return play && play->sceneNum == SCENE_TEMPLE_OF_TIME && play->roomCtx.curRoom.num == 1 &&
           !IS_CUTSCENE_LAYER && !play->transitionTrigger && !play->transitionMode;
}

Actor* CurrentOpponent() {
    return trial.opponents[UseSecondOpponent()];
}

bool IsProjectilePhase(u8 phase) {
    return phase == TESS_TRIAL_PROJECTILE_GUARD || phase == TESS_TRIAL_WARD || phase == TESS_TRIAL_CASTER_INTERRUPT;
}

bool IsAttackPhase(u8 phase) {
    return phase == TESS_TRIAL_BLOCK || phase == TESS_TRIAL_EVADE || phase == TESS_TRIAL_FEINT ||
           phase == TESS_TRIAL_RECOVERY || phase == TESS_TRIAL_INTERRUPT ||
           phase == TESS_TRIAL_RESCUE_SHOT || IsProjectilePhase(phase);
}

bool HasWoundedAlly(u8 fighter) {
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        TesseractFighterSheet sheet{};
        if (id != fighter && Active(id) && (!id || Tesseract_ActiveCompanion(id)) &&
            Tesseract_GetFighterSheet(id, &sheet) &&
            sheet.currentHp > 0 && sheet.currentHp < sheet.hp) return true;
    }
    return false;
}

void PracticeSpark(PlayState* play, Vec3f pos, Color_RGBA8 color) {
    Vec3f velocity{0, 0.5f, 0}, acceleration{};
    Color_RGBA8 white{255, 255, 255, 255};
    EffectSsKiraKira_SpawnFocused(play, &pos, &velocity, &acceleration, &white, &color, 850, 9);
}

bool PracticeFloor(PlayState* play, Vec3f& point) {
    CollisionPoly* poly;
    s32 bg;
    const f32 y = point.y;
    point.y += 35;
    point.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &point);
    return poly && poly->normal.y > 0x6500 && std::fabs(point.y - y) < 18;
}

Vec3f Offset(Vec3f center, s16 yaw, float distance) {
    center.x += Math_SinS(yaw) * distance;
    center.z += Math_CosS(yaw) * distance;
    return center;
}

void PracticeInit(Actor* actor, PlayState* play) {
    auto& foe = *reinterpret_cast<PracticeOpponent*>(actor);
    SkelAnime_Init(play, &foe.skeleton, (SkeletonHeader*)gStalchildSkel, (AnimationHeader*)gStalchildWalkingAnim,
                   foe.joints, foe.morph, ARRAY_COUNT(foe.joints));
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 18.0f);
    Actor_SetScale(actor, 0.014f);
    Actor_SetFocus(actor, 32.0f);
    actor->targetMode = 3;
    actor->colChkInfo.health = 100;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    Collider_InitCylinder(play, &foe.body);
    Collider_SetCylinder(play, &foe.body, actor, &practiceBody);
    Collider_InitCylinder(play, &foe.attack);
    Collider_SetCylinder(play, &foe.attack, actor, &practiceAttack);
}

void PracticeDestroy(Actor* actor, PlayState* play) {
    auto& foe = *reinterpret_cast<PracticeOpponent*>(actor);
    ResourceMgr_UnregisterSkeleton(&foe.skeleton);
    Collider_DestroyCylinder(play, &foe.body);
    Collider_DestroyCylinder(play, &foe.attack);
    for (auto& opponent : trial.opponents) {
        if (opponent == actor) opponent = nullptr;
    }
}

void PracticeDraw(Actor* actor, PlayState* play) {
    auto& foe = *reinterpret_cast<PracticeOpponent*>(actor);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    SkelAnime_DrawSkeletonOpa(play, &foe.skeleton, nullptr, nullptr, actor);
}

void PracticeStrike(PlayState* play, PracticeOpponent& foe, Vec3f pos) {
    foe.attack.dim.pos = { static_cast<s16>(pos.x), static_cast<s16>(pos.y), static_cast<s16>(pos.z) };
    CollisionCheck_SetAT(play, &play->colChkCtx, &foe.attack.base);
}

void PracticeUpdate(Actor* actor, PlayState* play) {
    if (!Tesseract_TrialRunning() || !Tesseract_FieldActive(play)) return;
    auto& foe = *reinterpret_cast<PracticeOpponent*>(actor);
    const u8 phase = TrialPhase();
    const bool current = actor == CurrentOpponent();
    auto* player = GET_PLAYER(play);
    const bool moving = current && (phase == TESS_TRIAL_MOVING_SHOT || phase == TESS_TRIAL_TETHER ||
                                    (phase == TESS_TRIAL_COMPANION_HIT && trial.mastery && trial.step == 1));
    actor->speedXZ = moving ? 1.0f : 0.0f;
    if (moving) {
        Vec3f prior = actor->world.pos;
        Vec3f next = Offset(actor->home.pos, actor->home.rot.y + 0x4000, Math_SinS(trial.clock * 850) * 25);
        if (PracticeFloor(play, next)) actor->world.pos = next;
        actor->speedXZ = Math_Vec3f_DistXZ(&prior, &actor->world.pos);
    }
    Actor* fighter = Tesseract_ActiveCompanion(trial.fighter);
    const bool atLead = !trial.fighter || IsProjectilePhase(phase) || phase == TESS_TRIAL_RESCUE_SHOT;
    Actor* target = atLead ? &player->actor : fighter;
    if (phase == TESS_TRIAL_FEINT && !trial.bait) target = &player->actor;
    if (phase == TESS_TRIAL_FLANK) target = &player->actor;

    if (current && target && phase != TESS_TRIAL_COUNTER) {
        actor->shape.rot.y = Actor_WorldYawTowardActor(actor, target);
    }
    if ((foe.body.base.acFlags & AC_HIT) && actor->colChkInfo.damage > 0) {
        Tesseract_HeroDamageLanded(actor);
        Actor_SetColorFilter(actor, 0x4000, 160, 0, 5);
    }
    if (current && (phase == TESS_TRIAL_GUARD_BREAK ||
                    (phase == TESS_TRIAL_LIGHT_OPENING && trial.clock < WindupStart))) {
        foe.body.base.acFlags |= AC_HARD;
    } else {
        foe.body.base.acFlags &= ~AC_HARD;
    }
    Collider_UpdateCylinder(actor, &foe.body);
    if (current) CollisionCheck_SetAC(play, &play->colChkCtx, &foe.body.base);

    const bool attack = IsAttackPhase(phase);
    if (current && attack && trial.clock == WindupStart) {
        Animation_MorphToPlayOnce(&foe.skeleton, (AnimationHeader*)gStalchildAttackingAnim, -2.0f);
        Audio_PlayActorSound2(actor, NA_SE_EN_STALKID_ATTACK);
    }
    if (current && attack && trial.clock >= WindupStart && trial.clock < StrikeFrame && trial.clock % 5 == 0) {
        PracticeSpark(play, actor->focus.pos, {255, 91, 52, 255});
    }
    if (current && trial.clock == StrikeFrame && attack && target) {
        trial.strikeTarget = target;
        foe.projectile = IsProjectilePhase(phase);
        const f32 distance = Actor_WorldDistXZToActor(actor, target);
        if (foe.projectile && distance < 175.0f && distance > 1.0f) {
            foe.shot = Offset(actor->world.pos, actor->shape.rot.y, 12);
            foe.shot.y += 10;
            const Vec3f aim = target->world.pos;
            const float ratio = 11.0f / distance;
            foe.shotVelocity = { (aim.x - foe.shot.x) * ratio, 0, (aim.z - foe.shot.z) * ratio };
            foe.shotTicks = 24;
        } else if (!foe.projectile && (distance <= PracticeMeleeReach || phase == TESS_TRIAL_RECOVERY) &&
                   (phase != TESS_TRIAL_FEINT || trial.bait)) {
            PracticeStrike(play, foe, Offset(actor->world.pos, actor->shape.rot.y, 38));
        }
    }
    if (current && foe.shotTicks && trial.clock >= StrikeFrame) {
        --foe.shotTicks;
        foe.shot.x += foe.shotVelocity.x;
        foe.shot.z += foe.shotVelocity.z;
        Vec3f flare = foe.shot;
        flare.y += 18;
        PracticeSpark(play, flare, {111, 189, 255, 255});
        PracticeStrike(play, foe, foe.shot);
    } else if (!current || trial.clock < WindupStart) {
        foe.shotTicks = 0;
    }
    if (current && phase == TESS_TRIAL_LIGHT_OPENING && trial.clock % 6 == 0) {
        PracticeSpark(play, actor->focus.pos, trial.clock < WindupStart ? Color_RGBA8{95, 128, 255, 255}
                                                                        : Color_RGBA8{255, 229, 126, 255});
    }
    if (current && phase == TESS_TRIAL_GUARD_BREAK && trial.clock % 8 == 0) {
        auto shield = Offset(actor->focus.pos, actor->shape.rot.y, 14);
        PracticeSpark(play, shield, {214, 218, 230, 255});
    }
    if (current && moving) SkelAnime_Update(&foe.skeleton);
    if (current && attack && trial.clock >= StrikeFrame - 15) SkelAnime_Update(&foe.skeleton);
    Actor_SetFocus(actor, 32.0f);
}

bool SpawnPractice(PlayState* play) {
    if (trialActorId < 0) {
        ActorDBInit entry = { "Tesseract_PracticeOpponent", "Personal trial opponent", -1, ACTORCAT_ENEMY,
                              ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE | ACTOR_FLAG_UPDATE_CULLING_DISABLED,
                              OBJECT_GAMEPLAY_KEEP, sizeof(PracticeOpponent), PracticeInit, PracticeDestroy,
                              PracticeUpdate, PracticeDraw, nullptr };
        trialActorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    const auto& link = GET_PLAYER(play)->actor;
    const bool twoOpponents = CurrentDrill().secondOpponentAt != 0;
    const s16 offsets[] = { 0, 0x4000, -0x4000, static_cast<s16>(0x8000) };
    for (s16 offset : offsets) {
        const s16 yaw = link.shape.rot.y + offset;
        Vec3f front = Offset(link.world.pos, yaw, 83);
        Vec3f side = Offset(front, yaw + 0x4000, 61);
        if (!PracticeFloor(play, front) || (twoOpponents && !PracticeFloor(play, side))) continue;
        Vec3f from = link.focus.pos, to{front.x, front.y + 30, front.z}, hit;
        CollisionPoly* poly;
        s32 bg;
        if (BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg)) continue;
        if (twoOpponents) {
            to = {side.x, side.y + 30, side.z};
            if (BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg))
                continue;
        }
        trial.opponents[0] = Actor_Spawn(&play->actorCtx, play, trialActorId, front.x, front.y, front.z,
                                         0, yaw + 0x8000, 0, 0);
        if (twoOpponents && trial.opponents[0]) {
            trial.opponents[1] = Actor_Spawn(&play->actorCtx, play, trialActorId, side.x, side.y, side.z,
                                             0, yaw + 0x8000, 0, 1);
            if (!trial.opponents[1]) return false;
        }
        trial.origin = link.world.pos;
        return trial.opponents[0] != nullptr;
    }
    return false;
}

void TickTrial(PlayState* play) {
    if (!trial.active) return;
    auto* player = GET_PLAYER(play);
    if (!InPracticeRoom(play) || !Active(trial.fighter) || (player->stateFlags1 & PLAYER_STATE1_DEAD)) {
        Tesseract_CancelTrial();
        return;
    }
    if (trial.complete) {
        auto& fighter = gSaveContext.ship.tesseract.fighters[trial.fighter];
        const bool mastery = trial.mastery;
        if (mastery ? fighter.mastery : fighter.upgrade) {
            Tesseract_CancelTrial();
            return;
        }
        if (mastery) {
            if (fighter.level < MasteryTrialLevel || (trial.fighter && !fighter.upgrade)) {
                Tesseract_CancelTrial();
                Notification::Emit({ .message = "Mastery requires this fighter at Lv 85 and any required personal upgrade." });
                return;
            }
            fighter.mastery = true;
        } else {
            std::string blockers;
            const u64 lineup = ActiveMask();
            for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
                const u8 level = gSaveContext.ship.tesseract.fighters[id].level;
                if (!(lineup & (1ULL << id)) || level >= PersonalTrialLevel) continue;
                blockers += '\n';
                blockers += TesseractGear::FighterName(id);
                blockers += " Lv " + std::to_string(level);
            }
            if (!blockers.empty()) {
                Tesseract_CancelTrial();
                Notification::Emit({ .message = "All active fighters need Lv 50." + blockers });
                return;
            }
            fighter.trialCleared = fighter.upgrade = true;
            Tesseract_UpdateWardrobeProgress(trial.fighter);
        }
        Tesseract_CancelTrial();
        Notification::Emit({ .message = mastery ? "Mastery learned." : "Personal upgrade learned." });
        Play_PerformSave(play);
        return;
    }
    if (!Tesseract_FieldActive(play)) return;
    if (!trial.opponents[0] && !trial.elapsed && !SpawnPractice(play)) {
        Tesseract_CancelTrial();
        Notification::Emit({ .message = "Move to open ground in the nave and try again." });
        return;
    }
    if (trial.failed || !trial.opponents[0] || !CurrentOpponent() || ++trial.elapsed > 3600 ||
        Math_Vec3f_DistXZ(&player->actor.world.pos, &trial.origin) > PracticeRadius) {
        Tesseract_CancelTrial();
        Notification::Emit({ .message = "Practice ended. Start again from Techniques." });
        return;
    }
    if (++trial.clock > CycleEnd) {
        trial.clock = 0;
        trial.strikeTarget = nullptr;
        trial.bait = nullptr;
        trial.hit = false;
    }
    const u8 phase = TrialPhase();
    Actor* foe = CurrentOpponent();
    if ((phase == TESS_TRIAL_COUNTER || phase == TESS_TRIAL_FOLLOW_UP) &&
        trial.clock >= (trial.mastery ? 27 : 35)) {
        --trial.step;
        trial.clock = 0;
        trial.ordered = false;
        trial.bait = nullptr;
        return;
    }
    if (phase == TESS_TRIAL_RESCUE) {
        if (Math_Vec3f_DistXZ(&player->actor.world.pos, &trial.rescueFrom) >= 49 &&
            Actor_WorldDistXZToActor(foe, &player->actor) >= 115 && Tesseract_SafePartyAnchor(play, *player)) {
            Tesseract_TrialEvent(trial.fighter, TESS_TRIAL_RESCUE, foe);
            return;
        }
        if (trial.clock >= 95) {
            if (++trial.misses >= 3) trial.failed = true;
            --trial.step;
            trial.clock = 0;
            trial.ordered = false;
            return;
        }
        if (trial.clock % 5 == 0) {
            auto far = Offset(trial.rescueFrom, Actor_WorldYawTowardPoint(foe, &trial.rescueFrom), 64);
            far.y += 5;
            PracticeSpark(play, far, {103, 209, 245, 255});
            PracticeSpark(play, foe->focus.pos, {103, 209, 245, 255});
        }
    }
    if (phase == TESS_TRIAL_HOVER && trial.strip && trial.clock % 7 == 0) {
        for (f32 span : {-12.0f, 0.0f, 12.0f}) {
            Vec3f point{ trial.stripCenter.x - trial.stripNormal.z * span, trial.stripCenter.y + 3,
                         trial.stripCenter.z + trial.stripNormal.x * span };
            PracticeSpark(play, point, {255, 92, 119, 255});
        }
    }
    if (phase == TESS_TRIAL_RECOVERY && trial.fighter == TESS_RECRUIT_BIGGORON &&
        trial.clock == StrikeFrame + 3 && trial.strikeTarget && !trial.hit &&
        Actor_WorldDistXZToActor(foe, trial.strikeTarget) > 87) {
        Tesseract_TrialEvent(trial.fighter, TESS_TRIAL_RECOVERY, foe);
    }
}
int LeadBonus(u8 stat) {
    const auto& f = gSaveContext.ship.tesseract.fighters[0];
    const int growth = (f.level - 1) * profiles[0].growth[stat] / 10;
    return std::max(0, growth + static_cast<s32>(f.permanent[stat]) + Tesseract_GearBonus(0, stat));
}
int StoryMagicCapacity() {
    return gSaveContext.isMagicAcquired ? (gSaveContext.isDoubleMagicAcquired ? 96 : 48) : 0;
}
int LeadHealthBonus() {
    return 2 * LeadBonus(TESS_STAT_STAMINA) + TesseractGear::BonusHealth(0);
}
int LeadManaBonus() {
    return LeadBonus(TESS_STAT_WISDOM) + TesseractGear::BonusMana(0);
}
s16 LeadHealthLimit(int bonus) {
    return std::max(1, gSaveContext.healthCapacity + std::min(0, bonus));
}
s16 LeadMagicLimit(int bonus) {
    return std::max(0, StoryMagicCapacity() + std::min(0, bonus));
}
void Tick() {
    if (!gSaveContext.ship.tesseractEnabled || !gPlayState || !GET_PLAYER(gPlayState)) return;
    auto* play = gPlayState;
    TickTrial(play);
    if (gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::ResourceDrawbackRules) {
        gSaveContext.health = std::min(gSaveContext.health, Tesseract_LeadHealthLimit());
        Tesseract_ClampLeadMagic();
    }
    // Refill the native meter from its reserve between actions. Native aiming, cancellation,
    // meter animation and Lens tick costs continue to operate on the original meter.
    if (gSaveContext.isMagicAcquired && gSaveContext.magicCapacity > gSaveContext.magic &&
        (gSaveContext.magicState == MAGIC_STATE_IDLE || gSaveContext.magicState == MAGIC_STATE_CONSUME_LENS)) {
        auto& spent = gSaveContext.ship.tesseract.fighters[0].manaSpent;
        const int bonus = std::max(0, LeadManaBonus());
        const int available = bonus - std::min<u32>(spent, bonus);
        const int restore = std::min<int>(gSaveContext.magicCapacity - gSaveContext.magic, available);
        gSaveContext.magic += restore;
        spent += restore;
    }
    const auto room = play->roomCtx.curRoom.num;
    if (gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::EarlyParryRules) SyncEarlyParry(play);
    if (combatScene != play->sceneNum || combatRoom != room) {
        std::fill_n(recentRevivals, TESS_RECRUIT_COUNT, RecentRevival{});
        leadReviving = false;
        combatScene = play->sceneNum;
        combatRoom = room;
        ordinaryRecipients = {};
        trackedEncounter = 0;
        quietFrames = 0;
        encounterArtifactUsers = encounterPaidRevivers = encounterTemperedHeartUsers = 0;
        Tesseract_ResetHammerEncounter();
        redoubt = {};
        std::fill_n(quickCasts, TESS_RECRUIT_COUNT, QuickCast{});
    }
    TrackLeadRevival(play);
    const u16 encounterKey = gSaveContext.ship.tesseract.encounterKey;
    // Leaving the room clears tracking above. A tracked pack that ends in place has resolved.
    if (trackedEncounter && !encounterKey) {
        Tesseract_ResetHammerEncounter();
        RecoverDowned();
        redoubt = {};
    }
    trackedEncounter = encounterKey;
    if (!trial.active && !play->pauseCtx.state && !play->transitionTrigger && !play->transitionMode &&
        !play->roomCtx.status) {
        if (FightNearby(play, ordinaryRecipients.active ? 450.0f : 380.0f) ||
            Tesseract_FindEventTarget(play, &GET_PLAYER(play)->actor)) {
            if (!ordinaryRecipients.active) ordinaryRecipients = CaptureXPRecipients();
            quietFrames = 0;
        } else if (ordinaryRecipients.active && !encounterKey && Tesseract_FieldActive(play) && ++quietFrames >= 30) {
            RecoverDowned();
            ordinaryRecipients = {};
            quietFrames = 0;
            encounterArtifactUsers = encounterPaidRevivers = encounterTemperedHeartUsers = 0;
            Tesseract_ResetHammerEncounter();
            redoubt = {};
            earlyParry = {};
        }

        // A timed projectile guard can precede or occur outside ordinary proximity tracking.
        if (!ordinaryRecipients.active && !encounterKey && earlyParry.sawGuard &&
            Tesseract_FieldActive(play) && ++earlyParry.orphanQuietFrames >= 30) {
            earlyParry = {};
        }
    }
}
void Award(XPRecipients recipients, u32 amount) {
    if (!gSaveContext.ship.tesseractEnabled || !amount) return;
    auto& campaign = gSaveContext.ship.tesseract;
    const u8 reserveShare = Tesseract_RuleChoice(&campaign.difficulty, TESS_RULE_RESERVE_XP);
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        const u64 bit = 1ULL << id;
        const bool active = recipients.active & bit;
        if ((!active && (reserveShare == 2 || !(recipients.reserves & bit))) || !Owned(id)) continue;
        auto& f = campaign.fighters[id];
        const u8 startingLevel = f.level;
        u64 xp = amount;
        if (!active && reserveShare == 1) {
            xp += f.reserveHalf;
            f.reserveHalf = static_cast<u8>(xp % 2);
            xp /= 2;
        }
        u64 remaining = f.xp + xp;
        while (f.level < 100 && remaining >= Tesseract_XpToNextLevel(f.level)) {
            remaining -= Tesseract_XpToNextLevel(f.level++);
        }
        f.xp = f.level == 100 ? 0 : static_cast<u32>(remaining);
        if (f.level == 100) f.reserveHalf = 0;
        if (f.level > startingLevel) Tesseract_UpdateWardrobeProgress(id);
    }
}
void BossDefeat(void* ptr) {
    if (!gSaveContext.ship.tesseractEnabled || !ptr) return;
    auto& claims = gSaveContext.ship.tesseract.bossClaims;
    for (size_t i = 0; i < ARRAY_COUNT(bossIds); ++i) {
        if (static_cast<Actor*>(ptr)->id == bossIds[i]) {
            if (!(claims & (1u << i))) {
                claims |= 1u << i;
                Tesseract_AwardEncounterXP(220);
            }
            RecoverDowned();
            return;
        }
    }
}
bool QuestFlag(s16 flag) {
    switch (flag) {
        case EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP:
        case EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP:
        case EVENTCHKINF_USED_JABU_JABUS_BELLY_BLUE_WARP:
        case EVENTCHKINF_LEARNED_SARIAS_SONG:
        case EVENTCHKINF_LEARNED_ZELDAS_LULLABY:
        case EVENTCHKINF_LEARNED_SUNS_SONG:
        case EVENTCHKINF_LEARNED_SONG_OF_STORMS:
        case EVENTCHKINF_LEARNED_SONG_OF_TIME:
        case EVENTCHKINF_EPONA_OBTAINED:
        case EVENTCHKINF_OPENED_THE_DOOR_OF_TIME:
        case EVENTCHKINF_DRAINED_WELL_IN_KAKARIKO:
        case EVENTCHKINF_RAINBOW_BRIDGE_BUILT:
        case EVENTCHKINF_PAID_BACK_KEATON_MASK_FEE:
        case EVENTCHKINF_PAID_BACK_SKULL_MASK_FEE:
        case EVENTCHKINF_PAID_BACK_SPOOKY_MASK_FEE:
        case EVENTCHKINF_PAID_BACK_BUNNY_HOOD_FEE:
            return true;
        default: return false;
    }
}
void ResetRuntime() {
    std::fill_n(recentRevivals, TESS_RECRUIT_COUNT, RecentRevival{});
    leadReviving = false;
    ordinaryRecipients = {};
    trackedEncounter = quietFrames = 0;
    combatScene = combatRoom = -1;
    trial = {};
    earlyParry = {};
    std::fill_n(contributionFrame, TESS_RECRUIT_COUNT, UINT32_MAX);
    encounterArtifactUsers = encounterPaidRevivers = encounterTemperedHeartUsers = 0;
    Tesseract_ResetHammerEncounter();
    redoubt = {};
    std::fill_n(quickCasts, TESS_RECRUIT_COUNT, QuickCast{});
}
void RegisterProgression() {
    auto gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>(ResetRuntime);
    gi->RegisterGameHook<GameInteractor::OnLoadFile>([](int32_t) { ResetRuntime(); });
    gi->RegisterGameHook<GameInteractor::OnBossDefeat>(BossDefeat);
    gi->RegisterGameHook<GameInteractor::OnSceneFlagSet>([](s16 scene, s16 type, s16 flag) {
        if (type == FLAG_SCENE_CLEAR && gPlayState && gSaveContext.ship.tesseractEnabled &&
            scene == gPlayState->sceneNum && flag == gPlayState->roomCtx.curRoom.num &&
            ordinaryRecipients.active && !gSaveContext.ship.tesseract.encounterKey && !trial.active) {
            RecoverDowned();
        }
        auto& claims = gSaveContext.ship.tesseract.chestClaims;
        if (gSaveContext.ship.tesseractEnabled && type == FLAG_SCENE_TREASURE && scene >= 0 &&
            static_cast<size_t>(scene) < ARRAY_COUNT(claims) && flag >= 0 && flag < 32 &&
            !(claims[scene] & (1u << flag))) {
            claims[scene] |= 1u << flag;
            Award(CaptureXPRecipients(), 40);
        }
    });
    gi->RegisterGameHook<GameInteractor::OnFlagSet>([](s16 type, s16 flag) {
        if (type == FLAG_EVENT_CHECK_INF && QuestFlag(flag)) Tesseract_AwardQuestXP();
    });
}
static RegisterShipInitFunc initProgression(RegisterProgression);
} // namespace

u32 Tesseract_XpToNextLevel(u8 level) {
    return level >= 100 ? 0 : 15u + 3u * level;
}
void Tesseract_AwardQuestXP(void) {
    Award(CaptureXPRecipients(), 100);
}
void Tesseract_BeginEncounter(u64 participants) {
    if (!gSaveContext.ship.tesseractEnabled) return;
    earlyParry = {};
    encounterArtifactUsers = encounterPaidRevivers = encounterTemperedHeartUsers = 0;
    Tesseract_ResetHammerEncounter();
    redoubt = {};
    auto& campaign = gSaveContext.ship.tesseract;
    const auto recipients = CaptureXPRecipients(participants | 1ULL);
    campaign.encounterParticipants = recipients.active;
    campaign.encounterReserves = recipients.reserves;
    campaign.encounterLevels = campaign.encounterFighters = 0;
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        if (campaign.encounterParticipants & (1ULL << id)) {
            campaign.encounterLevels += campaign.fighters[id].level;
            ++campaign.encounterFighters;
        }
    }
}
void Tesseract_AwardEncounterXP(u32 xp) {
    const auto& campaign = gSaveContext.ship.tesseract;
    const auto recipients = campaign.encounterKey
                                ? XPRecipients{ campaign.encounterParticipants, campaign.encounterReserves }
                                : ordinaryRecipients;
    Award(recipients.active ? recipients : CaptureXPRecipients(), xp);
}
f32 Tesseract_ActiveAverage(void) {
    unsigned total = 0, count = 0;
    for (u8 i = 0; i < TESS_RECRUIT_COUNT; ++i) {
        if (!Active(i)) continue;
        total += gSaveContext.ship.tesseract.fighters[i].level;
        ++count;
    }
    return count ? static_cast<f32>(total) / count : 0.0f;
}
bool Tesseract_GetFighterSheet(u8 id, TesseractFighterSheet* sheet) {
    if (!sheet || !Owned(id)) return false;
    auto& s = *sheet;
    s = {};
    const auto& f = gSaveContext.ship.tesseract.fighters[id];
    const auto& profile = profiles[id];
    s.level = f.level;
    s.xp = f.xp;
    s.nextXp = Tesseract_XpToNextLevel(f.level);
    s.power = f.power;
    for (u8 i = 0; i < TESS_STAT_COUNT; ++i) {
        s.base[i] = profile.base[i];
        s.growth[i] = (s.level - 1) * profile.growth[i] / 10;
        s.permanent[i] = static_cast<s32>(f.permanent[i]);
        s.gear[i] = Tesseract_GearBonus(id, i);
        s.total[i] = std::max(0, s.base[i] + s.growth[i] + s.permanent[i] + s.gear[i]);
        s.rebirths += f.permanent[i];
    }
    s.virtualLevel = static_cast<u64>(s.rebirths) * 100 + s.level;
    s.innate[profile.affinity] = 15;
    for (u8 i = 0; i < TESS_AFFINITY_COUNT; ++i) {
        s.effective[i] = s.innate[i] + Tesseract_GearResistance(id, i);
    }
    const s32 strength = s.total[TESS_STAT_STRENGTH], intelligence = s.total[TESS_STAT_INTELLIGENCE];
    const s32 stamina = s.total[TESS_STAT_STAMINA], wisdom = s.total[TESS_STAT_WISDOM];
    s.effective[TESS_AFFINITY_MAGIC] += std::min(60, intelligence / 4);
    s.effective[TESS_AFFINITY_SLOW] += std::min(60, strength / 3);
    s.effective[TESS_AFFINITY_POISON] += std::min(60, stamina / 3);
    s.hp = id == 0 ? gSaveContext.healthCapacity + 2 * std::max(0, stamina - profile.base[TESS_STAT_STAMINA]) : 24 + 2 * stamina;
    s.hp = std::max(1, s.hp + TesseractGear::BonusHealth(id));
    const s32 hpSpent = std::min<u32>(f.hpSpent, s.hp);
    s.currentHp = id == 0 ? std::min<int>(gSaveContext.health, s.hp) +
                             std::max(0, s.hp - gSaveContext.healthCapacity - hpSpent)
                          : f.downed ? 0 : std::max(1, s.hp - hpSpent);
    const s32 bonusMana = TesseractGear::BonusMana(id);
    s.mana = id == 0 ? (gSaveContext.isMagicAcquired ? StoryMagicCapacity() +
        std::max(0, wisdom - profile.base[TESS_STAT_WISDOM]) + bonusMana : 0) : 8 + wisdom * 2 + bonusMana;
    s.mana = std::max(0, s.mana);
    const s32 manaSpent = std::min<u32>(f.manaSpent, s.mana);
    s.currentMana = id == 0 ? std::min<int>(gSaveContext.magic, s.mana) +
                               std::max(0, s.mana - StoryMagicCapacity() - manaSpent)
                            : s.mana - manaSpent;
    s.melee = 1 + strength / 5;
    s.spell = 1 + intelligence / 5;
    s.armor = Tesseract_GearArmor(id);
    s.stagger = 1 + strength / 8 + Tesseract_GearStagger(id);
    return true;
}
bool Tesseract_Rebirth(u8 id, u8 stat) {
    if (!Owned(id) || stat >= TESS_STAT_COUNT) return false;
    auto& f = gSaveContext.ship.tesseract.fighters[id];
    if (f.level != 100 || f.permanent[stat] >= 1000000) return false;
    ++f.permanent[stat];
    f.level = 1;
    f.xp = 0;
    f.reserveHalf = 0;
    return true;
}
bool Tesseract_CanUseTechnique(u8 id, u8 action) {
    if (!Owned(id)) return false;
    const auto& f = gSaveContext.ship.tesseract.fighters[id];
    if (action == TESS_ACTION_REVIVE) {
        return (id == TESS_RECRUIT_RAURU && f.level >= requiredLevels[TESS_ACTION_L10]) ||
               (id == TESS_RECRUIT_NAVI && f.upgrade);
    }
    if (action >= TESS_ACTION_COUNT) return false;
    if (action == TESS_ACTION_PERSONAL) return id && f.upgrade;
    if (action == TESS_ACTION_MASTERY) return f.mastery;
    return f.level >= requiredLevels[action];
}
u8 Tesseract_TechniqueLevel(u8 action) { return action < TESS_ACTION_COUNT ? requiredLevels[action] : 0; }
const char* Tesseract_TechniqueName(u8 id, u8 action) {
    if (id >= TESS_RECRUIT_COUNT || action >= TESS_ACTION_COUNT) return "";
    if (id < TESS_RECRUIT_MIDO) return moves[id][action];
    if (action == TESS_ACTION_SIGNATURE) return expansionSignatures[id - TESS_RECRUIT_MIDO];
    constexpr const char* expansionMoves[] = {
        "Attack", "Focused Attack", "Quick Strike", "Opening Strike", "Coordinated Strike",
        "Extended Reach", "Quick Follow-up", "Improved Attack", "Mastered Attack", "Finishing Strike",
    };
    if (id == TESS_RECRUIT_MALON) {
        if (action == TESS_ACTION_L10) return "First Aid";
        if (action == TESS_ACTION_L25) return "Regroup Call";
        if (action == TESS_ACTION_L55) return "Quick First Aid";
        if (action == TESS_ACTION_PERSONAL) return "Shared Rally";
        if (action == TESS_ACTION_MASTERY) return "Mastered Rally";
        if (action == TESS_ACTION_L100) return "All Together";
    }
    if (action == TESS_ACTION_L40 &&
        (id == TESS_RECRUIT_DAMPE || id == TESS_RECRUIT_FADO || id == TESS_RECRUIT_POE_COLLECTOR))
        return "Reveal";
    if (id == TESS_RECRUIT_DAMPE) {
        if (action == TESS_ACTION_L10) return "Grave Strike";
        if (action == TESS_ACTION_L25) return "Lantern Diversion";
    }
    const u8 role = Tesseract_ExpansionTrialEvent(id);
    if (role == TESS_TRIAL_BLOCK) {
        if (action == TESS_ACTION_PERSONAL) return "Improved Brace";
        if (action == TESS_ACTION_MASTERY) return "Mastered Brace";
    }
    if (role == TESS_TRIAL_COMPANION_SUPPORT) {
        constexpr const char* shopkeeper[] = {
            "Potion Handout", "Reaching Bubble", "Distant Bubble", "Quick Handout", "Shared Bubble",
            "Merchant's Bubble", "Lasting Bubble", "Reef Guard",
        };
        constexpr const char* king[] = {
            "Quick Stand", "Wide Stand", "Reach of the Throne", "Quick Reguard", "Guard the Line",
            "Royal Escort", "Steadfast Stand", "Domain Defense",
        };
        constexpr const char* cucco[] = {
            "Quick Cleanse", "Reaching Cleanse", "Distant Cleanse", "Quick Remedy", "Shared Remedy",
            "Cucco Keeper's Care", "Double Cleanse", "Pen Remedy",
        };
        constexpr const char* granny[] = {
            "Quick Antidote", "Reaching Antidote", "Distant Antidote", "Quick Mixture", "Shared Antidote",
            "Herbal Reserve", "Restorative Antidote", "Herbal Stores",
        };
        constexpr const char* scientist[] = {
            "Quick Ward", "Reaching Ward", "Distant Ward", "Quick Mixture", "Shared Element Ward",
            "Tested Mixture", "Lasting Element Ward", "Lakeside Ward",
        };
        constexpr const char* guru[] = {
            "Instant Tempo", "Reaching Tempo", "Distant Tempo", "Quick Reprise", "Stronger Tempo",
            "Windmill Cadence", "Mastered Tempo", "Tempo Crest",
        };
        constexpr const char* courier[] = {
            "Quick Relief", "Reaching Relief", "Distant Relief", "Quick Return", "Shared Relief",
            "River Dispatch", "Far Dispatch", "River Relief",
        };
        if (action >= TESS_ACTION_L10 && action <= TESS_ACTION_L100) {
            const auto slot = action - TESS_ACTION_L10;
            switch (id) {
                case TESS_RECRUIT_ZORA_SHOPKEEPER: return shopkeeper[slot];
                case TESS_RECRUIT_KING_ZORA: return king[slot];
                case TESS_RECRUIT_CUCCO_LADY: return cucco[slot];
                case TESS_RECRUIT_GRANNY: return granny[slot];
                case TESS_RECRUIT_LAKESIDE_SCIENTIST: return scientist[slot];
                case TESS_RECRUIT_GURU_GURU: return guru[slot];
                case TESS_RECRUIT_ZORA_COURIER: return courier[slot];
                default: break;
            }
        }
    }
    return expansionMoves[action];
}
const char* Tesseract_AffinityName(u8 id) { return id < TESS_AFFINITY_COUNT ? affinities[id] : ""; }
const char* Tesseract_BurstName(u8 id) {
    if (id >= TESS_RECRUIT_COUNT) return "";
    return id < TESS_RECRUIT_MIDO ? bursts[id] : expansionBursts[id - TESS_RECRUIT_MIDO];
}
void Tesseract_RecordContribution(u8 id, u8 outcome) {
    constexpr u8 charge[] = { 12, 16, 20, 16 };
    if (!Active(id) || trial.active || outcome >= ARRAY_COUNT(charge)) return;
    if (gPlayState) {
        if (contributionFrame[id] == gPlayState->gameplayFrames) return;
        contributionFrame[id] = gPlayState->gameplayFrames;
    }
    auto& power = gSaveContext.ship.tesseract.fighters[id].power;
    power = static_cast<u8>(std::min(100, power + charge[outcome]));
}
bool Tesseract_FullPower(u8 id) { return Owned(id) && !trial.active && gSaveContext.ship.tesseract.fighters[id].power == 100; }
bool Tesseract_TrySpendPower(u8 id) {
    if (!Active(id) || !Tesseract_FullPower(id)) return false;
    gSaveContext.ship.tesseract.fighters[id].power = 0;
    return true;
}
bool Tesseract_DrainPower(u8 id, u8 amount) {
    if (id >= TESS_RECRUIT_COUNT || !Active(id) || trial.active) return false;
    auto& power = gSaveContext.ship.tesseract.fighters[id].power;
    const u8 drained = std::min(power, amount);
    power -= drained;
    return drained != 0;
}
bool Tesseract_TrySpendMana(u8 id, u16 amount) {
    TesseractFighterSheet sheet;
    if (!Active(id) || !Tesseract_GetFighterSheet(id, &sheet) || sheet.currentMana < amount) return false;
    if (id == 0) {
        Tesseract_ClampLeadMagic();
        const auto native = std::min<int>(amount, gSaveContext.magic);
        gSaveContext.magic -= native;
        amount -= native;
    }
    gSaveContext.ship.tesseract.fighters[id].manaSpent += amount;
    return true;
}
void Tesseract_RecordEarlyParry(PlayState* play) {
    if (gSaveContext.ship.tesseract.rulesVersion < TesseractGear::EarlyParryRules ||
        trial.active || !gSaveContext.health || !Tesseract_FieldActive(play)) return;
    SyncEarlyParry(play);
    earlyParry.orphanQuietFrames = 0;
    if (!earlyParry.sawGuard) {
        earlyParry.sawGuard = true;
        earlyParry.copy = TesseractGear::WornEarlyParryCopy();
    }
}

bool Tesseract_UseEarlyParry(PlayState* play) {
    if (!earlyParry.copy || trial.active || !gSaveContext.health || !Tesseract_FieldActive(play)) return false;
    SyncEarlyParry(play);
    const u32 copy = earlyParry.copy;
    earlyParry.copy = 0;
    return copy && copy == TesseractGear::WornEarlyParryCopy();
}

void Tesseract_InvalidateEarlyParry(u32 copy) {
    if (earlyParry.copy == copy) earlyParry.copy = 0;
}

bool Tesseract_UseEncounterArtifact(u8 id) {
    if (id >= TESS_RECRUIT_COUNT || !Active(id) || trial.active || (encounterArtifactUsers & (1ULL << id))) return false;
    encounterArtifactUsers |= 1ULL << id;
    return true;
}
static bool InFieldEncounter(PlayState* play) {
    return Tesseract_FieldActive(play) && !trial.active && combatScene == play->sceneNum &&
           combatRoom == play->roomCtx.curRoom.num &&
           (ordinaryRecipients.active || gSaveContext.ship.tesseract.encounterKey);
}

static bool RedoubtLivingAlly(PlayState* play, u8 id, const Actor* actor) {
    if (!actor) return false;
    if (id == TESS_RECRUIT_NONE) return actor == &GET_PLAYER(play)->actor && gSaveContext.health > 0;
    return Tesseract_IsInParty(id) && Tesseract_ActiveCompanion(id) == actor && actor->update && !actor->init &&
           actor->colChkInfo.health && (actor->room < 0 || actor->room == play->roomCtx.curRoom.num);
}

void Tesseract_RecordRedoubtProtection(PlayState* play, const Actor* wearer, u8 recipient, const Actor* ally) {
    constexpr u8 Nabooru = TESS_RECRUIT_NABOORU;
    if (redoubt.used || wearer == ally || !InFieldEncounter(play) || !RedoubtLivingAlly(play, Nabooru, wearer) ||
        !RedoubtLivingAlly(play, recipient, ally)) return;
    const u32 copy = TesseractGear::WornRedoubtCopy();
    if (!copy) return;

    if (redoubt.copy != copy || redoubt.wearer != wearer) {
        redoubt = { wearer, copy, 0, recipient };
    } else if (redoubt.firstId != recipient) {
        redoubt.started = play->gameplayFrames;
        redoubt.used = true;
    }
}

bool Tesseract_RedoubtActive(PlayState* play, const Actor* wearer) {
    if (!redoubt.used || !redoubt.copy || redoubt.wearer != wearer || !InFieldEncounter(play) ||
        !RedoubtLivingAlly(play, TESS_RECRUIT_NABOORU, wearer) ||
        TesseractGear::WornRedoubtCopy() != redoubt.copy) return false;
    const u32 age = play->gameplayFrames - redoubt.started;
    return age && age <= TesseractGear::RedoubtArmorFrames;
}

void Tesseract_InvalidateRedoubt() {
    redoubt = { .used = redoubt.used };
}

void Tesseract_OpenQuickCast(PlayState* play, u8 id) {
    if (id >= TESS_RECRUIT_COUNT || trial.active ||
        !TesseractGear::EquippedArtifact(id, TesseractGear::ArtifactEffect::FifthNote)) return;
    quickCasts[id] = { play->gameplayFrames, play->roomCtx.curRoom.num, true };
}
bool Tesseract_UseQuickCast(PlayState* play, u8 id) {
    if (id >= TESS_RECRUIT_COUNT || trial.active ||
        !TesseractGear::EquippedArtifact(id, TesseractGear::ArtifactEffect::FifthNote)) return false;
    auto& cast = quickCasts[id];
    const bool available = cast.ready && cast.room == play->roomCtx.curRoom.num &&
                           play->gameplayFrames - cast.frame <= 90;
    cast = {};
    return available;
}
void Tesseract_RestoreMana(u8 id, u16 amount) {
    if (!Owned(id)) return;
    if (id == 0 && gSaveContext.isMagicAcquired) {
        const int limit = Tesseract_LeadMagicLimit(StoryMagicCapacity());
        const int fill = std::min<int>(amount, std::max(0, limit - gSaveContext.magic));
        gSaveContext.magic += fill;
        amount -= fill;
    }
    auto& spent = gSaveContext.ship.tesseract.fighters[id].manaSpent;
    spent -= std::min<u32>(spent, amount);
}
s32 Tesseract_ChangeFighterHealth(PlayState* play, u8 id, s32 amount) {
    bool fairyConsumed;
    return Tesseract_ChangeFighterHealth(play, id, amount, fairyConsumed);
}

s32 Tesseract_ChangeFighterHealth(PlayState* play, u8 id, s32 amount, bool& fairyConsumed) {
    fairyConsumed = false;
    TesseractFighterSheet sheet;
    if (!id || !Tesseract_GetFighterSheet(id, &sheet) || !sheet.currentHp) return -1;
    auto& fighter = gSaveContext.ship.tesseract.fighters[id];
    int next = std::clamp(sheet.currentHp + amount, 0, sheet.hp);
    if (!next) {
        Tesseract_ClearGearDefense(id);
        if (Tesseract_ConsumeFighterFairy(play, id)) {
            fairyConsumed = true;
            next = std::max(1, sheet.hp / 2);
            Sfx_PlaySfxCentered(NA_SE_EV_FIATY_HEAL);
        } else {
            recentRevivals[id] = {};
        }
    }
    fighter.hpSpent = sheet.hp - next;
    fighter.downed = next == 0;
    // A living loss crosses half once, independent of the source of damage or later healing.
    if (id == TESS_RECRUIT_DARUNIA && !fairyConsumed && next > 0 && sheet.currentHp * 2 >= sheet.hp &&
        next * 2 < sheet.hp && InFieldEncounter(play)) {
        Tesseract_DaruniaLostHalfHealth(play);
    }
    if (fairyConsumed) RememberRevival(play, id);
    return next;
}

bool Tesseract_ReviveAlly(u8 caster, u8 recipient) {
    return Tesseract_ReviveAlly(caster, recipient, false);
}

bool Tesseract_ReviveAlly(u8 caster, u8 recipient, bool quietLens) {
    if (!recipient || caster == recipient || !Active(caster) || !Active(recipient) || trial.active ||
        !Tesseract_CanUseTechnique(caster, TESS_ACTION_REVIVE)) return false;
    auto& fighters = gSaveContext.ship.tesseract.fighters;
    if (fighters[caster].downed || !fighters[recipient].downed) return false;
    TesseractFighterSheet sheet{};
    if (!Tesseract_GetFighterSheet(recipient, &sheet) || !Tesseract_TrySpendMana(caster, TesseractReviveManaCost)) {
        return false;
    }
    const int reviveHp = std::max(1, sheet.hp / 4);
    const int restored = quietLens ? std::min<int>(sheet.hp, reviveHp + TesseractGear::QuietLensReviveHp) : reviveHp;
    fighters[recipient].hpSpent = sheet.hp - restored;
    fighters[recipient].downed = false;
    RememberRevival(gPlayState, recipient);
    return true;
}

bool Tesseract_UseTemperedHeart(PlayState* play, u8 fighter) {
    if (!fighter || fighter >= TESS_RECRUIT_COUNT || !InFieldEncounter(play)) return false;
    const u64 bit = 1ULL << fighter;
    if ((encounterTemperedHeartUsers & bit) || !TesseractGear::WearsTemperedHeart(fighter) ||
        !Tesseract_FieldHasWard(play, fighter)) return false;
    encounterTemperedHeartUsers |= bit;
    return true;
}

bool Tesseract_RecordFirstPaidCombatRevive(u8 caster) {
    if (caster >= TESS_RECRUIT_COUNT ||
        gSaveContext.ship.tesseract.rulesVersion < TesseractGear::LegendarySupportRules) return false;
    const u64 bit = 1ULL << caster;
    if (encounterPaidRevivers & bit) return false;
    encounterPaidRevivers |= bit;
    return true;
}

bool Tesseract_RecentlyRevived(PlayState* play, u8 id) {
    if (!play || id >= TESS_RECRUIT_COUNT || combatScene != play->sceneNum ||
        combatRoom != play->roomCtx.curRoom.num) return false;
    const auto& revival = recentRevivals[id];
    return revival.scene == play->sceneNum && revival.room == play->roomCtx.curRoom.num &&
           play->gameplayFrames - revival.frame <= FirstAidWindow;
}

void Tesseract_ClearRecentRevival(u8 id) {
    if (id < TESS_RECRUIT_COUNT) recentRevivals[id] = {};
}

void Tesseract_RestParty(PlayState* play) {
    if (!gSaveContext.ship.tesseractEnabled) return;
    std::fill_n(recentRevivals, TESS_RECRUIT_COUNT, RecentRevival{});
    leadReviving = false;
    for (auto& fighter : gSaveContext.ship.tesseract.fighters) {
        fighter.hpSpent = fighter.manaSpent = 0;
        fighter.downed = false;
    }
    const s16 healthLimit = Tesseract_LeadHealthLimit();
    if (gSaveContext.health < healthLimit) Health_ChangeBy(play, healthLimit);
    if (gSaveContext.isMagicAcquired && gSaveContext.magic < Tesseract_LeadMagicLimit(StoryMagicCapacity())) {
        Magic_Fill(play);
    }
}

s16 Tesseract_LeadHealthLimit(void) {
    if (!gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < TesseractGear::ResourceDrawbackRules) return gSaveContext.healthCapacity;
    return LeadHealthLimit(LeadHealthBonus());
}
s16 Tesseract_LeadMagicLimit(s16 nativeLimit) {
    if (!gSaveContext.ship.tesseractEnabled ||
        gSaveContext.ship.tesseract.rulesVersion < TesseractGear::ResourceDrawbackRules) return nativeLimit;
    const int bonus = LeadManaBonus();
    return bonus < 0 ? std::min(nativeLimit, LeadMagicLimit(bonus)) : nativeLimit;
}
void Tesseract_ClampLeadMagic(void) {
    const s16 current = gSaveContext.magic;
    const s16 limit = Tesseract_LeadMagicLimit(current);
    if (limit == current) return;
    switch (gSaveContext.magicState) {
        case MAGIC_STATE_CONSUME_SETUP:
        case MAGIC_STATE_CONSUME:
        case MAGIC_STATE_METER_FLASH_2:
        case MAGIC_STATE_METER_FLASH_3:
            // A lower capacity must preserve the amount still owed by a pending spend.
            gSaveContext.magicTarget = std::max(0, gSaveContext.magicTarget - (current - limit));
            break;
        default: break;
    }
    gSaveContext.magic = static_cast<s8>(limit);
}
s16 Tesseract_LeadHealthChange(s16 amount) {
    if (!gSaveContext.ship.tesseractEnabled || !amount) return amount;
    auto& spent = gSaveContext.ship.tesseract.fighters[0].hpSpent;
    if (amount < 0) {
        const int bonus = std::max(0, LeadHealthBonus());
        const int available = bonus - std::min<u32>(spent, bonus);
        const int absorb = std::min<int>(-amount, available);
        spent += absorb;
        return static_cast<s16>(amount + absorb);
    }
    const int overflow = std::max(0, gSaveContext.health + amount - gSaveContext.healthCapacity);
    spent -= std::min<u32>(spent, overflow);
    return amount;
}
void Tesseract_FillLeadMagic(void) {
    if (gSaveContext.ship.tesseractEnabled) gSaveContext.ship.tesseract.fighters[0].manaSpent = 0;
}
void Tesseract_RestoreLeadMagicOverflow(s16 amount) {
    if (!gSaveContext.ship.tesseractEnabled) return;
    auto& spent = gSaveContext.ship.tesseract.fighters[0].manaSpent;
    const int overflow = std::max(0, gSaveContext.magic + amount - gSaveContext.magicCapacity);
    spent -= std::min<u32>(spent, overflow);
}
bool Tesseract_SetNaviLook(u8 look) {
    if (look > 1 || !Tesseract_CanUseTechnique(TESS_RECRUIT_NAVI, TESS_ACTION_PERSONAL)) return false;
    gSaveContext.ship.tesseract.naviLook = look;
    return true;
}
const char* Tesseract_StartTrial(u8 id, bool mastery) {
    if (trial.active) return "Finish or cancel the current trial.";
    if (!Active(id)) return "Assign this fighter to the active party.";
    const auto& f = gSaveContext.ship.tesseract.fighters[id];
    if (mastery) {
        if (f.mastery) return "Mastery already learned.";
        if (f.level < MasteryTrialLevel) return "This fighter needs Lv 85 for mastery.";
        if (id && !f.upgrade) return "Earn this fighter's personal upgrade first.";
    } else {
        if (!id) return "Choose the lead's mastery trial.";
        if (f.upgrade) return "Personal upgrade already learned.";
        if (f.level < PersonalTrialLevel) return "This fighter needs Lv 50 to start.";
    }
    if (!InPracticeRoom(gPlayState)) return "Start practice in the Temple of Time nave.";
    Player* player = GET_PLAYER(gPlayState);
    if (!Tesseract_SafePartyAnchor(gPlayState, *player) || FightNearby(gPlayState) ||
        gPlayState->csCtx.state != CS_STATE_IDLE) return "Stand on clear ground in the nave.";
    const bool leadStrike = mastery && (id == TESS_RECRUIT_RUTO || id == TESS_RECRUIT_SHEIK);
    if ((!id || (id == TESS_RECRUIT_SARIA && !mastery) || leadStrike) && !CUR_EQUIP_VALUE(EQUIP_TYPE_SWORD))
        return "Equip the lead's sword.";
    if (!id && !CUR_EQUIP_VALUE(EQUIP_TYPE_SHIELD)) return "Equip the lead's shield.";
    TesseractFighterSheet sheet{};
    if (!Tesseract_GetFighterSheet(id, &sheet) || sheet.currentHp == 0) return "Wait for the fighter to recover.";
    Drill drill{};
    if (id < TESS_RECRUIT_MIDO) {
        drill = (mastery ? masteryDrills : personalDrills)[id];
    } else {
        const u8 event = Tesseract_ExpansionTrialEvent(id);
        if (event == TESS_TRIAL_COMPANION_SUPPORT) {
            if (!HasWoundedAlly(id)) return "Bring a wounded, standing ally to practice support.";
            if (sheet.currentMana < TesseractRecruitAidManaCost) return "Restore this fighter's mana before practice.";
        }
        drill = mastery ? Drill{2,{event, TESS_TRIAL_COMPANION_HIT},1} : Drill{1,{event}};
    }
    trial.active = true;
    trial.mastery = mastery;
    trial.fighter = id;
    trial.drill = drill;
    return nullptr;
}
void Tesseract_CancelTrial(void) {
    Actor* first = trial.opponents[0];
    Actor* second = trial.opponents[1];
    if (trial.active) Tesseract_EndTrialTechniques(trial.fighter);
    trial = {};
    for (Actor* actor : {first, second}) {
        if (actor && actor->update) Actor_Kill(actor);
    }
}
bool Tesseract_TrialRunning(void) { return trial.active && trial.opponents[0] && !trial.complete && !trial.failed; }
bool Tesseract_IsTrialTarget(const Actor* actor) {
    return actor && (actor == trial.opponents[0] || actor == trial.opponents[1]);
}
const char* Tesseract_TrialObjective(void) {
    if (!trial.active) return "";
    if (trial.mastery && trial.fighter == TESS_RECRUIT_DARUNIA && TrialPhase() == TESS_TRIAL_GUARD_BREAK)
        return "Stay beside Darunia as he breaks the guard";
    if (TrialPhase() == TESS_TRIAL_COMPANION_HIT && trial.mastery && trial.step == 1)
        return "Use the fighter's basic attack on the moving second opponent";
    return objectives[TrialPhase()];
}
bool Tesseract_TrialNeeds(u8 id, u8 event) {
    return Tesseract_TrialRunning() && trial.fighter == id && Active(id) && TrialPhase() == event;
}
void Tesseract_TrialEvent(u8 id, u8 event, const Actor* opponent) {
    if (!Tesseract_TrialNeeds(id, event) || !opponent || opponent != CurrentOpponent()) return;
    if (id >= TESS_RECRUIT_MIDO && !trial.ordered) return;
    if (trial.mastery && id == TESS_RECRUIT_DARUNIA && event == TESS_TRIAL_GUARD_BREAK) {
        Actor* darunia = Tesseract_ActiveCompanion(id);
        if (!darunia || Actor_WorldDistXZToActor(darunia, &GET_PLAYER(gPlayState)->actor) > 65.0f) return;
    }
    if (event == TESS_TRIAL_TETHER) trial.rescueFrom = GET_PLAYER(gPlayState)->actor.world.pos;
    if (trial.step + 1 == CurrentDrill().count) {
        trial.complete = true;
        return;
    }
    ++trial.step;
    trial.clock = 0;
    trial.hit = false;
    trial.ordered = TrialPhase() == TESS_TRIAL_COUNTER || TrialPhase() == TESS_TRIAL_RECOVERY;
    trial.strikeTarget = nullptr;
}

void Tesseract_TrialLeadStrike(const Actor* opponent) {
    Tesseract_TrialEvent(trial.fighter, TESS_TRIAL_FOLLOW_UP, opponent);
}

Actor* Tesseract_TrialTarget(PlayState* play, u8 id, u8& action) {
    if (!Tesseract_TrialRunning() || id != trial.fighter || !trial.ordered) return nullptr;
    const u8 phase = TrialPhase();
    if (phase == TESS_TRIAL_RESCUE || phase == TESS_TRIAL_RECOVERY || phase == TESS_TRIAL_FOLLOW_UP)
        return nullptr;
    Actor* foe = CurrentOpponent();
    if (foe != GET_PLAYER(play)->focusActor && phase != TESS_TRIAL_COUNTER) return nullptr;
    if (phase == TESS_TRIAL_RESCUE_SHOT) action = TESS_ACTION_MASTERY;
    else if ((id >= TESS_RECRUIT_MIDO && trial.mastery && trial.step == 1) ||
             id == TESS_RECRUIT_SARIA || phase == TESS_TRIAL_COUNTER || phase == TESS_TRIAL_CASTER_INTERRUPT)
        action = TESS_ACTION_BASIC;
    else action = TESS_ACTION_SIGNATURE;
    return foe;
}

bool Tesseract_TrialReady(u8 id, const Actor* target, int windup) {
    if (!Tesseract_IsTrialTarget(target)) return true;
    if (trial.fighter != id || !trial.ordered || target != CurrentOpponent()) return false;
    switch (TrialPhase()) {
        case TESS_TRIAL_LIGHT_OPENING:
            return trial.clock >= WindupStart && trial.clock + windup < CycleEnd - 12;
        case TESS_TRIAL_INTERRUPT:
        case TESS_TRIAL_RESCUE_SHOT:
        case TESS_TRIAL_CASTER_INTERRUPT:
            return trial.clock >= WindupStart && trial.clock + windup < StrikeFrame - 6;
        case TESS_TRIAL_FEINT:
            return !trial.bait && trial.clock + windup >= WindupStart && trial.clock + windup < StrikeFrame - 4;
        case TESS_TRIAL_HOVER:
            return trial.strip && gPlayState->gameplayFrames >= trial.stripReadyFrame;
        case TESS_TRIAL_EVADE:
            return trial.clock >= StrikeFrame - 6 && trial.clock < StrikeFrame;
        case TESS_TRIAL_BLOCK:
        case TESS_TRIAL_PROJECTILE_GUARD:
        case TESS_TRIAL_WARD:
            return trial.clock + windup >= StrikeFrame - 8 && trial.clock + windup < StrikeFrame;
        default:
            return true;
    }
}

bool Tesseract_TrialWindingUp(const Actor* target) {
    if (!Tesseract_TrialRunning() || target != CurrentOpponent() || trial.clock < WindupStart || trial.clock >= StrikeFrame)
        return false;
    const u8 phase = TrialPhase();
    if (phase != TESS_TRIAL_RESCUE_SHOT) return IsAttackPhase(phase);
    const auto& lead = GET_PLAYER(gPlayState)->actor.world.pos;
    return std::hypot(target->world.pos.x - lead.x, target->world.pos.z - lead.z) <= PracticeMeleeReach;
}

void Tesseract_TrialFeint(Actor* foe, Actor* fighter) {
    if (Tesseract_TrialNeeds(TESS_RECRUIT_SHEIK, TESS_TRIAL_FEINT) && Tesseract_TrialWindingUp(foe)) {
        trial.bait = fighter;
    }
}

bool Tesseract_TrialProjectile(const Collider* attack) {
    return Tesseract_IsTrialTarget(attack->actor) &&
           reinterpret_cast<const PracticeOpponent*>(attack->actor)->projectile;
}

bool Tesseract_TrialAllowsReceiver(const Collider* attack, const Collider* receiver) {
    return !Tesseract_IsTrialTarget(attack->actor) ||
           (Tesseract_TrialRunning() && attack->actor == CurrentOpponent() && receiver->actor == trial.strikeTarget);
}

bool Tesseract_TrialAttackMissed(const Collider* attack, const Collider* receiver) {
    if (!Tesseract_IsTrialTarget(attack->actor)) return false;
    if (receiver->acFlags & AC_HARD) return false;
    // A practice blow uses the native collision tests and shield contacts, and costs one attempt on a body hit.
    if (trial.hit) return true;
    if (receiver->actor == &GET_PLAYER(gPlayState)->actor &&
        (GET_PLAYER(gPlayState)->stateFlags1 & PLAYER_STATE1_SHIELDING)) return true;
    trial.hit = true;
    auto& foe = *reinterpret_cast<PracticeOpponent*>(attack->actor);
    foe.shotTicks = 0;
    if (Tesseract_TrialNeeds(TESS_RECRUIT_DARUNIA, TESS_TRIAL_RECOVERY)) {
        Tesseract_TrialEvent(TESS_RECRUIT_DARUNIA, TESS_TRIAL_RECOVERY, attack->actor);
    } else if (Tesseract_TrialNeeds(TESS_RECRUIT_SHEIK, TESS_TRIAL_FEINT) && receiver->actor == trial.bait) {
        Tesseract_TrialEvent(TESS_RECRUIT_SHEIK, TESS_TRIAL_FEINT, attack->actor);
    } else {
        Actor_SetColorFilter(receiver->actor, 0x4000, 160, 0, 9);
        if (++trial.misses >= 3) trial.failed = true;
    }
    return true;
}

bool Tesseract_TrialInput(PlayState* play, Input* input) {
    if (!trial.active) return false;
    const u16 held = input->cur.button;
    const u16 pressed = input->press.button;
    if (!(held & BTN_Z)) return true;
    constexpr u16 commands = BTN_DUP | BTN_DDOWN;
    input->cur.button &= ~commands;
    input->press.button &= ~commands;
    if (pressed & BTN_DDOWN) {
        Tesseract_CancelTrial();
        Notification::Emit({ .message = "Practice cancelled." });
    } else if ((pressed & BTN_DUP) && Tesseract_TrialRunning() && trial.fighter &&
               GET_PLAYER(play)->focusActor == CurrentOpponent() &&
               (TrialPhase() != TESS_TRIAL_LIGHT_OPENING || (trial.clock >= WindupStart && trial.clock < CycleEnd - 20))) {
        trial.ordered = true;
    }
    return true;
}

void Tesseract_TrialHoverStrip(Actor* fighter, const Vec3f& landing) {
    if (trial.strip || !Tesseract_TrialNeeds(TESS_RECRUIT_IMPA, TESS_TRIAL_HOVER)) return;
    const auto& from = fighter->world.pos;
    const f32 length = std::hypot(landing.x - from.x, landing.z - from.z);
    if (length < 12) return;
    trial.stripNormal = { (landing.x - from.x) / length, 0, (landing.z - from.z) / length };
    const f32 half = std::min(36.0f, length) / 2;
    trial.stripCenter = { from.x + trial.stripNormal.x * half, from.y, from.z + trial.stripNormal.z * half };
    trial.strip = true;
    trial.stripReadyFrame = gPlayState->gameplayFrames + 15;
}

bool Tesseract_TrialOnStrip(const Actor* fighter, const Vec3f& position) {
    if (!trial.strip || !Tesseract_TrialNeeds(TESS_RECRUIT_IMPA, TESS_TRIAL_HOVER) ||
        fighter != Tesseract_ActiveCompanion(TESS_RECRUIT_IMPA)) return false;
    const f32 x = position.x - trial.stripCenter.x, z = position.z - trial.stripCenter.z;
    return std::fabs(x * trial.stripNormal.x + z * trial.stripNormal.z) < 5 &&
           std::fabs(x * trial.stripNormal.z - z * trial.stripNormal.x) < 18;
}

u8 Tesseract_TrialMisses() { return trial.misses; }

const char* Tesseract_TrialPrompt() {
    if (!Tesseract_TrialRunning()) return "";
    if (UseSecondOpponent() && GET_PLAYER(gPlayState)->focusActor != CurrentOpponent())
        return "Z-target the second opponent";
    switch (TrialPhase()) {
        case TESS_TRIAL_LIGHT_OPENING:
            if (trial.ordered) return "Light Shot ordered";
            return trial.clock >= WindupStart && trial.clock < CycleEnd - 20 ? "Ward open: Z + D-Up" : "Wait for the gold opening";
        case TESS_TRIAL_BLOCK:
            if (!trial.fighter) {
                return trial.clock >= StrikeFrame - 6 && trial.clock <= StrikeFrame ? "Guard now: R" : "Move close and face your opponent";
            }
            break;
        case TESS_TRIAL_COUNTER:
            return !trial.fighter ? "Release R and strike with B" : "Keep the target in reach";
        case TESS_TRIAL_FOLLOW_UP: return "Strike with B before the opening closes";
        case TESS_TRIAL_RESCUE_SHOT:
            return trial.ordered ? "Stay within reach of the opponent" : "Z + D-Up to call Rescue Shot";
        case TESS_TRIAL_RESCUE: return "Run toward the blue marker";
        case TESS_TRIAL_RECOVERY: return "Watch for the return strike";
        case TESS_TRIAL_MOVING_SHOT:
            return trial.ordered ? "Press B as the arrow lands" : "Z + D-Up to call Cover Shot";
        case TESS_TRIAL_COMPANION_SUPPORT:
            return trial.ordered ? "Keep the wounded ally in reach" : "Z + D-Up to order support";
        case TESS_TRIAL_COMPANION_HIT:
            if (trial.mastery && trial.step == 1)
                return trial.ordered ? "Keep the second opponent in reach" : "Z + D-Up to order a basic attack";
            break;
    }
    return trial.ordered ? "Order ready. Keep Z-targeting" : "Z + D-Up to order the joining move";
}
