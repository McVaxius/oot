#include "DungeonEvents.h"
#include "Adventurers.h"
#include "Campaign.h"
#include "Companions.h"
#include "Darunia.h"
#include "Gear.hpp"
#include "Progression.h"
#include "Story.h"
#include "Wallet.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <string>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "objects/object_box/object_box.h"
#include "objects/object_dekunuts/object_dekunuts.h"
#include "objects/object_sd/object_sd.h"
#include "objects/object_skb/object_skb.h"
extern PlayState* gPlayState;
}

namespace {
using Slot = u8;
enum Kind : u8 { Goblin, Rescue, Underway, Cache, Delver, Campsite };
constexpr Slot NoEvent = TESS_EVENT_COUNT;
constexpr u8 Available = TESS_EVENT_AVAILABLE;
constexpr u8 Active = TESS_EVENT_ACTIVE;
constexpr u8 Won = TESS_EVENT_WON;
constexpr u8 Lost = TESS_EVENT_LOST;
enum Role : s16 { First, Second, Friend, Marker };
struct EventRoom {
    s16 scene;
    s8 room;
    Vec3f center;
};

constexpr EventRoom Rooms[] = {
    { SCENE_FOREST_TEMPLE, 0, { 100, 309, 350 } },
    { SCENE_FIRE_TEMPLE, 0, { -100, 200, 12 } },
    { SCENE_JABU_JABU, 9, { 1680, -340, -4797 } },
};
constexpr EventRoom LegacyUnderwayRoom = { SCENE_FOREST_TEMPLE, 6, { 155, 467, -3222 } };

struct Placement {
    Kind kind;
    const char* name;
    const char* opening;
    u8 region = TESS_GEAR_REGION_COUNT;
    u8 claim = 0;
};
constexpr Placement Placements[] = {
    { Goblin, "Loot goblin", "A loot goblin is eyeing your purse." },
    { Rescue, "Traveler", "A traveler is cornered. Drive off the monsters." },
    { Underway, "Guard", "A guard is fighting off monsters. You can join in." },
    { Rescue, "Garden scout", "The garden scout is pinned against the wall." },
    { Cache, "Gardener's cache", "A sealed cache lies beside the garden walk.", TESS_GEAR_FOREST, 104 },
    { Campsite, "Root shelter", "Someone left a message at the root shelter." },
    { Goblin, "Cart-track goblin", "A goblin is waiting on the cart track." },
    { Underway, "Carter", "A carter is fighting to protect the loading bay." },
    { Delver, "Injured carter", "A carter near the lift needs medicine or an escort." },
    { Goblin, "Slag-walkway goblin", "A goblin has slipped onto the slag walkway." },
    { Cache, "Forge vault", "The lost shipment has a strange seal.", TESS_GEAR_FIRE, 105 },
    { Rescue, "Dock diver", "Monsters have trapped a diver at the dock." },
    { Delver, "Stranded diver", "A diver on the dry ledge needs a way back." },
    { Campsite, "Spillway camp", "A note beside the spillway is dated years from now." },
    { Underway, "Night watch", "A night-watch patrol is holding the crypt." },
    { Cache, "Memorial cache", "The patrol left a sealed cache at the memorial.", TESS_GEAR_SHADOW, 106 },
    { Delver, "Refuge guard", "A wounded caravan guard is waiting at the refuge." },
    { Campsite, "Lookout camp", "The lookout left a note outside its own time." },
};
static_assert(ARRAY_COUNT(Placements) == TESS_EVENT_COUNT && TESS_EVENT_COUNT <= 32);
static_assert(static_cast<int>(TESS_EVENT_COUNT) == TESS_DUNGEON_EVENT_SLOTS);
constexpr u16 JabuUnderwayRules = 15;
constexpr u16 EventTalk = 0x7F65;
constexpr u8 GuardHealth = 12;
constexpr u16 SmokeTicks = 50;
constexpr u8 EnemyCount = 2;
constexpr const char* EventTag = "TesseractDungeonEvent";

struct EventActor {
    Actor actor;
    SkelAnime skeleton;
    Vec3s joints[25];
    Vec3s morph[25];
    ColliderCylinder body;
    ColliderCylinder attack;
    const char* animation;
    u32 bodyRegistrationFrame;
    s16 cooldown;
    s16 windup;
    s16 flinch;
    s16 aggro;
};

Slot current = NoEvent;
s16 actorId = -1;
Actor* actors[4]{};
bool eventTalkAccepted = false;
s8 eventChoice = -1;
struct ShieldDraw {
    u32 frame;
    s32 acCountBeforeDraw;
    s8 equippedShield;
} shieldDraw{};

ColliderCylinderInit hurtbox = {
    { COLTYPE_HIT6, AT_NONE, AC_ON | AC_TYPE_PLAYER, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { static_cast<u32>(DMG_DEFAULT), 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 19, 38, 0, { 0, 0, 0 } }
};
ColliderCylinderInit hitbox = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_ENEMY, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_DEKU_STICK, 0, 4 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 16, 30, 0, { 0, 0, 0 } }
};
DamageTable damageTable = { {
    0, 2, 1, 3, 1, 2, 3, 2, 1, 2, 4, 4, 3, 4, 2, 2,
    2, 4, 3, 3, 0, 0, 1, 4, 2, 2, 8, 4, 1, 2, 5, 1,
} };

bool Is(Kind kind) {
    return current != NoEvent && Placements[current].kind == kind;
}

u32 EventBit(Slot slot) {
    return u32{1} << slot;
}

bool Participated(Slot slot) {
    return (gSaveContext.ship.tesseract.eventParticipation & EventBit(slot)) != 0;
}

void MarkParticipation(Slot slot) {
    gSaveContext.ship.tesseract.eventParticipation |= EventBit(slot);
}

u32& Stolen(Slot slot) {
    auto& save = gSaveContext.ship.tesseract;
    if (slot == TESS_EVENT_FOREST_GOBLIN) return save.goblinStolen;
    return save.dungeonEventStolen[slot == TESS_EVENT_CART_GOBLIN ? 0 : 1];
}

u16 NewEnemyPair() {
    const auto health = static_cast<u8>(Tesseract_ScaleRuleValue(6, TESS_RULE_HEALTH));
    return static_cast<u16>(health | (health << 8));
}

const EventRoom& LegacyRoom(Slot slot) {
    if (slot == TESS_EVENT_JABU_UNDERWAY && gSaveContext.ship.tesseract.rulesVersion < JabuUnderwayRules) {
        return LegacyUnderwayRoom;
    }
    return Rooms[slot];
}

bool EventPosition(PlayState* play, Slot slot, Vec3f& position) {
    if (!play || slot >= TESS_EVENT_COUNT) return false;
    if (slot >= ARRAY_COUNT(Rooms)) return Tesseract_BranchEventPosition(play, slot, &position);
    const auto& room = LegacyRoom(slot);
    position = room.center;
    return play->sceneNum == room.scene && play->roomCtx.curRoom.num == room.room;
}

bool InRoom(PlayState* play, Slot slot) {
    Vec3f position;
    return EventPosition(play, slot, position);
}

bool EventGrounded(PlayState* play, Vec3f& position) {
    if (current >= ARRAY_COUNT(Rooms)) return Tesseract_BranchSafeGround(play, &position);
    Vec3f ray = position;
    ray.y += 42.0f;
    CollisionPoly* poly;
    s32 bg;
    const f32 floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &ray);
    if (!poly || ray.y - floor > 77.0f || poly->normal.y < 0x4000) return false;
    position.y = floor;
    return true;
}

bool EventDestination(PlayState* play, Vec3f& position) {
    return Tesseract_BranchEventDestination(play, current, &position);
}

bool Close(const Vec3f& a, const Vec3f& b, f32 distance) {
    const f32 x = a.x - b.x;
    const f32 z = a.z - b.z;
    return std::fabs(a.y - b.y) < 55.0f && x * x + z * z <= distance * distance;
}

bool Visible(PlayState* play, const Actor& a, const Actor& b) {
    Vec3f from = a.focus.pos, to = b.focus.pos, hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

void Animate(EventActor& member, const char* animation, bool loop) {
    if (member.animation == animation) return;
    member.animation = animation;
    auto* resource = reinterpret_cast<AnimationHeader*>(const_cast<char*>(animation));
    Animation_Change(&member.skeleton, resource, 1.0f, 0, Animation_GetLastFrame(resource),
                     loop ? ANIMMODE_LOOP : ANIMMODE_ONCE, -2.0f);
}

void HoldAttackerStance(EventActor& member, float morphFrames) {
    if (member.animation == gStalchildUncurlingAnim && member.skeleton.playSpeed == 0.0f) return;
    member.animation = gStalchildUncurlingAnim;
    auto* resource = reinterpret_cast<AnimationHeader*>(const_cast<char*>(member.animation));
    // The end of the uncurl leaves both feet down and blends into the stock walk.
    const float standing = Animation_GetLastFrame(resource);
    Animation_Change(&member.skeleton, resource, 0.0f, standing, standing, ANIMMODE_ONCE, morphFrames);
}

bool Step(PlayState* play, Actor& actor, Vec3f goal, f32 speed) {
    const s16 yaw = Actor_WorldYawTowardPoint(&actor, &goal);
    Math_SmoothStepToS(&actor.shape.rot.y, yaw, 2, 0x1800, 0x80);
    Vec3f next = actor.world.pos;
    next.x += Math_SinS(actor.shape.rot.y) * speed;
    next.z += Math_CosS(actor.shape.rot.y) * speed;
    return Tesseract_PilotStep(play, actor, next);
}

bool MovedAway(Actor& actor) {
    Vec3f position;
    return EventPosition(gPlayState, current, position) && !Close(actor.world.pos, position, Is(Goblin) ? 145.0f : 125.0f);
}

void SetTag(Actor* actor, const char* label, u8 y) {
    NameTag_RegisterForActorWithOptions(actor, label, { EventTag, y, { 255, 219, 148, 255 }, false });
}

void RefreshTags() {
    NameTag_RemoveAllByTag(EventTag);
    auto& save = gSaveContext.ship.tesseract;
    const auto* partyMember = actors[Friend] ? Tesseract_GetAssignedEventPartyMember(current) : nullptr;
    if (Is(Goblin) && actors[First]) {
        const bool smoke = Participated(current) && save.eventClock[current] <= SmokeTicks;
        const std::string label = std::string(Placements[current].name) + (smoke ? " - Escaping!" : "");
        SetTag(actors[First], label.c_str(), 48);
    } else if ((Is(Rescue) || Is(Underway)) && actors[Friend]) {
        const std::string name = partyMember ? partyMember->name : Placements[current].name;
        const std::string label = name + "  " + std::to_string(save.eventHealth[current]) + "/" +
                                  std::to_string(GuardHealth);
        SetTag(actors[Friend], label.c_str(), 68);
    } else if (current != NoEvent && actors[Marker]) {
        SetTag(actors[Marker], Is(Campsite) && Participated(current) ? "Stashed supplies" : Placements[current].name, 45);
    } else if (Is(Delver) && actors[Friend]) {
        SetTag(actors[Friend], partyMember ? partyMember->name : Placements[current].name, 68);
    }
}

void RemoveActors() {
    current = NoEvent;
    shieldDraw = {};
    eventTalkAccepted = false;
    eventChoice = -1;
    NameTag_RemoveAllByTag(EventTag);
    for (Actor*& actor : actors) {
        Actor* member = actor;
        actor = nullptr;
        if (member && member->update) Actor_Kill(member);
    }
}

void Resolve(PlayState* play, bool won) {
    auto& save = gSaveContext.ship.tesseract;
    const Slot slot = current;
    if (slot == NoEvent || save.dungeonEventState[slot] != Active) return;
    const Kind kind = Placements[slot].kind;
    const bool helped = Participated(slot);
    save.dungeonEventState[slot] = !won ? Lost : kind == Underway && !helped && slot >= ARRAY_COUNT(Rooms)
                                                ? static_cast<u8>(TESS_EVENT_UNASSISTED) : Won;
    save.eventClock[slot] = 0;
    // Commit qualifying party credit with the event, before any reward can save.
    Tesseract_OnDungeonEventResolved(slot, save.dungeonEventState[slot]);
    if (won && kind == Cache) {
        Tesseract_AwardEncounterXP(12);
        TesseractGear::AwardFight(play, TesseractGear::FightReward::Miniboss, Placements[slot].claim,
                                  Placements[slot].region);
        Notification::Emit({ .message = "The curse is broken. Cache recovered, +12 XP." });
    } else if (won && (kind != Underway || helped)) {
        const s64 stolen = kind == Goblin ? Stolen(slot) : 0;
        const s64 payout = stolen ? 5 * stolen : kind == Goblin ? 15 : kind == Rescue ? 30 :
                           kind == Campsite ? 20 : kind == Delver ? 35 : 40;
        const s32 paid = Tesseract_ChangeRupees(payout);
        const u32 xp = kind == Goblin || kind == Campsite ? 5 : 10;
        Tesseract_AwardEncounterXP(xp);
        Notification::Emit({ .message = std::string(kind == Goblin ? "Goblin caught" : kind == Campsite ?
                                        "Stashed supplies recovered" : kind == Delver ? "Delver safe" : "Help rewarded") +
                                        "  +" + std::to_string(paid) + " rupees, +" + std::to_string(xp) + " XP" });
    } else if (won) {
        Notification::Emit({ .message = "The guard won the fight." });
    } else {
        Notification::Emit({ .message = kind == Goblin ? "The loot goblin escaped." : kind == Cache ?
                                        "You left the ambush." : "The rescue failed." });
    }
    RemoveActors();
    Play_PerformSave(play);
}

void UpdateGoblin(PlayState* play, EventActor& member, Actor& link) {
    auto& save = gSaveContext.ship.tesseract;
    Actor& actor = member.actor;
    auto& clock = save.eventClock[current];
    if (!Participated(current)) {
        if (Close(actor.world.pos, link.world.pos, 34.0f) && Visible(play, actor, link)) {
            const u32 purse = Tesseract_GetRupees();
            const u64 limit = 20 + 5 * static_cast<u64>(save.cycle);
            const u32 theft = purse ? static_cast<u32>(std::min<u64>(limit, std::max<u32>(1, purse / 100))) : 0;
            Stolen(current) = static_cast<u32>(-Tesseract_ChangeRupees(-static_cast<s64>(theft)));
            MarkParticipation(current);
            clock = 220;
            Play_PerformSave(play);
            if (Stolen(current)) {
                Notification::Emit({ .message = "Loot goblin stole " + std::to_string(Stolen(current)) + " rupees." });
            }
        } else {
            const Vec3f goal = MovedAway(actor) ? actor.home.pos : link.world.pos;
            const bool moving = Step(play, actor, goal, 4.3f);
            Animate(member, moving ? gDekuNutsRunAnim : gDekuNutsStandAnim, true);
        }
        return;
    }
    if (Stolen(current)) Tesseract_StoryDungeonEvent(play, &actor, 0);
    if (clock == 0) {
        Resolve(play, false);
        return;
    }
    if (clock <= SmokeTicks) {
        if (clock == SmokeTicks) RefreshTags();
        Tesseract_StoryDungeonEvent(play, &actor, 1);
        Animate(member, gDekuNutsGaspAnim, true);
        if (clock % 8 == 0) Actor_SpawnFloorDustRing(play, &actor, &actor.world.pos, 24, 6, 2.0f, 180, 20, false);
    } else {
        const s16 away = Actor_WorldYawTowardActor(&actor, &link) + 0x8000;
        Vec3f goal = actor.world.pos;
        goal.x += Math_SinS(away) * 55.0f;
        goal.z += Math_CosS(away) * 55.0f;
        if (MovedAway(actor)) goal = actor.home.pos;
        const bool moving = Step(play, actor, goal, 5.1f);
        Animate(member, moving ? gDekuNutsRunAnim : gDekuNutsStandAnim, true);
    }
    --clock;
}

void PositionStrike(EventActor& member) {
    Collider_UpdateCylinder(&member.actor, &member.attack);
    member.attack.dim.pos.x += static_cast<s16>(25 * Math_SinS(member.actor.shape.rot.y));
    member.attack.dim.pos.z += static_cast<s16>(25 * Math_CosS(member.actor.shape.rot.y));
}

bool ShieldBlocksGuardStrike(PlayState* play, EventActor& member) {
    Player* player = GET_PLAYER(play);
    if (play->gameplayFrames - shieldDraw.frame != 1u || player->currentShield == PLAYER_SHIELD_NONE ||
        player->currentShield != shieldDraw.equippedShield || !(player->stateFlags1 & PLAYER_STATE1_SHIELDING)) {
        return false;
    }
    auto& shield = player->shieldQuad;
    auto& quad = shield.dim.quad;
    PositionStrike(member);
    // Use the native shield quad's two triangles without hitting Link's body with a guard-bound blow.
    TriNorm first, second;
    Vec3f hit;
    Math3D_TriNorm(&first, &quad[2], &quad[3], &quad[1]);
    Math3D_TriNorm(&second, &quad[1], &quad[0], &quad[2]);
    if (!Math3D_CylTriVsIntersect(&member.attack.dim, &first, &hit) &&
        !Math3D_CylTriVsIntersect(&member.attack.dim, &second, &hit)) return false;
    if (shield.base.colType == COLTYPE_WOOD) {
        CollisionCheck_SpawnShieldParticlesWood(play, &hit, &member.actor.projectedPos);
    } else {
        CollisionCheck_SpawnShieldParticlesMetalSound(play, &hit, &member.actor.projectedPos);
    }
    return true;
}

void RecordDrawnShield() {
    PlayState* play = gPlayState;
    if (!Is(Underway) || !Tesseract_FieldActive(play) || !InRoom(play, current)) return;
    const auto& collision = play->colChkCtx;
    if (shieldDraw.acCountBeforeDraw >= collision.colACCount) return;
    // Follow the shield's actual AC registration. A skipped actor update can leave old entries in the list.
    const auto* end = collision.colAC + collision.colACCount;
    const Player* player = GET_PLAYER(play);
    if (std::find(collision.colAC + shieldDraw.acCountBeforeDraw, end, &player->shieldQuad.base) != end) {
        shieldDraw.frame = play->gameplayFrames;
        shieldDraw.equippedShield = player->currentShield;
    }
}

void HurtFriend(PlayState* play, Actor& ally) {
    auto& health = gSaveContext.ship.tesseract.eventHealth[current];
    if (health > 0) --health;
    if (!health) {
        Resolve(play, false);
        return;
    }
    Actor_SetColorFilter(&ally, 0x4000, 255, 0, 8);
    RefreshTags();
}

void UpdateAttacker(PlayState* play, EventActor& member, Actor& link) {
    Actor& actor = member.actor;
    Actor* ally = actors[Friend];
    if (!Is(Cache) && (!ally || !ally->update)) return;
    if (ally) Tesseract_StoryDungeonEvent(play, ally, 2);
    Actor& target = !ally || member.aggro > 0 ? link : *ally;
    if (member.aggro > 0) --member.aggro;
    if (member.cooldown > 0) --member.cooldown;
    if (member.windup > 0) {
        if (--member.windup == 0 && Close(actor.world.pos, target.world.pos, 48.0f) && Visible(play, actor, target)) {
            if (&target == &link) {
                PositionStrike(member);
                CollisionCheck_SetAT(play, &play->colChkCtx, &member.attack.base);
            } else if (Is(Underway) && ShieldBlocksGuardStrike(play, member)) {
                MarkParticipation(current);
            } else {
                HurtFriend(play, *ally);
            }
        }
        return;
    }
    if (Close(actor.world.pos, target.world.pos, 38.0f) && Visible(play, actor, target)) {
        actor.shape.rot.y = Actor_WorldYawTowardActor(&actor, &target);
        if (member.cooldown == 0) {
            member.windup = 13;
            member.cooldown = Is(Rescue) ? 36 : 56;
            Animate(member, gStalchildAttackingAnim, false);
        } else if (member.cooldown < 20 || member.animation == gStalchildWalkingAnim) {
            HoldAttackerStance(member, -2.0f);
        }
    } else {
        const Vec3f goal = MovedAway(actor) ? actor.home.pos : target.world.pos;
        if (Step(play, actor, goal, 2.8f)) {
            Animate(member, gStalchildWalkingAnim, true);
        } else {
            HoldAttackerStance(member, -2.0f);
        }
    }
}

void UpdateFriend(PlayState* play, EventActor& member) {
    Actor* target = actors[First] ? actors[First] : actors[Second];
    if (!target || !target->update) return;
    Actor& actor = member.actor;
    actor.shape.rot.y = Actor_WorldYawTowardActor(&actor, target);
    if (!Is(Underway)) return;
    if (member.cooldown > 0) --member.cooldown;
    if (member.windup > 0) {
        if (--member.windup == 0 && Close(actor.world.pos, target->world.pos, 62.0f) && Visible(play, actor, *target)) {
            auto& health = target->colChkInfo.health;
            health = health > 2 ? health - 2 : 0;
            Actor_SetColorFilter(target, 0x4000, 255, 0, 8);
        }
    } else if (!Close(actor.world.pos, target->world.pos, 38.0f)) {
        const bool moving = Step(play, actor, MovedAway(actor) ? actor.home.pos : target->world.pos, 2.1f);
        Animate(member, moving ? gEnHeishiWalkAnim : gEnHeishiIdleAnim, true);
    } else if (member.cooldown == 0) {
        member.windup = 14;
        member.cooldown = 34;
        Animate(member, gEnHeishiSlamSpearAnim, false);
    } else if (member.cooldown < 12) {
        Animate(member, gEnHeishiIdleAnim, true);
    }
    SkelAnime_Update(&member.skeleton);
}

void Init(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<EventActor*>(actor);
    if (actor->params == Marker) {
        const bool chest = Is(Cache) || Participated(current);
        Actor_SetScale(actor, chest ? 0.01f : 0.007f);
        Actor_SetFocus(actor, 22.0f);
        if (chest) {
            member.animation = gTreasureChestAnim_000128;
            auto* skeleton = reinterpret_cast<SkeletonHeader*>(const_cast<char*>(gTreasureChestSkel));
            auto* animation = reinterpret_cast<AnimationHeader*>(const_cast<char*>(member.animation));
            SkelAnime_Init(play, &member.skeleton, skeleton, animation, member.joints, member.morph, 5);
            Animation_Change(&member.skeleton, animation, 0.0f, 0.0f, 0.0f, ANIMMODE_ONCE, 0.0f);
        }
        return;
    }
    const bool friendly = actor->params == Friend;
    const bool goblin = Is(Goblin);
    const char* skeleton = friendly ? gEnHeishiSkel : goblin ? gDekuNutsSkel : gStalchildSkel;
    member.animation = friendly ? gEnHeishiIdleAnim : goblin ? gDekuNutsStandAnim : gStalchildUncurlingAnim;
    SkelAnime_Init(play, &member.skeleton, reinterpret_cast<SkeletonHeader*>(const_cast<char*>(skeleton)),
                   reinterpret_cast<AnimationHeader*>(const_cast<char*>(member.animation)), member.joints,
                   member.morph, friendly ? 17 : goblin ? 25 : 20);
    if (!friendly && !goblin) HoldAttackerStance(member, 0.0f);
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 18.0f);
    Actor_SetScale(actor, friendly ? 0.01f : goblin ? 0.017f : 0.012f);
    Actor_SetFocus(actor, friendly ? 55.0f : 29.0f);
    actor->targetMode = 3;
    if (friendly) return;
    actor->flags |= ACTOR_FLAG_HOSTILE | ACTOR_FLAG_ATTENTION_ENABLED;
    const auto& save = gSaveContext.ship.tesseract;
    const u8 shift = actor->params == Second ? 8 : 0;
    const u8 health = static_cast<u8>(save.dungeonEventEnemyHealth[current] >> shift);
    actor->colChkInfo.health = goblin ? save.eventHealth[current] : health;
    actor->colChkInfo.damageTable = &damageTable;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    Collider_InitCylinder(play, &member.body);
    Collider_SetCylinder(play, &member.body, actor, &hurtbox);
    Collider_InitCylinder(play, &member.attack);
    Collider_SetCylinder(play, &member.attack, actor, &hitbox);
    member.attack.info.toucher.damage = static_cast<u8>(Tesseract_ScaleRuleValue(hitbox.info.toucher.damage,
                                                                               TESS_RULE_DAMAGE));
}

void Destroy(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<EventActor*>(actor);
    if (member.animation) ResourceMgr_UnregisterSkeleton(&member.skeleton);
    if (actor->params == First || actor->params == Second) {
        Collider_DestroyCylinder(play, &member.body);
        Collider_DestroyCylinder(play, &member.attack);
    }
    for (Actor*& item : actors) if (item == actor) item = nullptr;
}

void OfferEventTalk(PlayState* play, Actor* actor) {
    if (actor->textId == EventTalk && Actor_ProcessTalkRequest(actor, play)) {
        eventTalkAccepted = true;
        return;
    }
    if (Tesseract_FieldActive(play) && play->msgCtx.msgMode == MSGMODE_NONE &&
        Visible(play, GET_PLAYER(play)->actor, *actor) && Actor_OfferTalk(actor, play, 74.0f)) {
        actor->textId = EventTalk;
    }
}

void UpdateDelver(PlayState* play, EventActor& member) {
    Actor& actor = member.actor;
    if (!Participated(current)) {
        OfferEventTalk(play, &actor);
        SkelAnime_Update(&member.skeleton);
        return;
    }
    Vec3f destination;
    if (!Tesseract_FieldActive(play) || !EventDestination(play, destination)) return;
    const auto& lead = GET_PLAYER(play)->actor;
    if (Close(actor.world.pos, destination, 42.0f) && Close(lead.world.pos, destination, 115.0f)) {
        Resolve(play, true);
        return;
    }
    const bool walking = !Close(actor.world.pos, lead.world.pos, 30.0f) &&
                         Close(actor.world.pos, lead.world.pos, 140.0f) && Visible(play, actor, lead) &&
                         Step(play, actor, lead.world.pos, 2.2f);
    Animate(member, walking ? gEnHeishiWalkAnim : gEnHeishiIdleAnim, true);
    SkelAnime_Update(&member.skeleton);
    Actor_SetFocus(&actor, 55.0f);
}

void Update(Actor* actor, PlayState* play) {
    if (current == NoEvent || !InRoom(play, current)) return;
    auto& member = *reinterpret_cast<EventActor*>(actor);
    if (actor->params == Marker) {
        OfferEventTalk(play, actor);
        return;
    }
    if (actor->params == Friend && Is(Delver)) {
        UpdateDelver(play, member);
        return;
    }
    if (!Tesseract_FieldActive(play)) return;
    auto& save = gSaveContext.ship.tesseract;
    if (actor->params == Friend) {
        UpdateFriend(play, member);
        Actor_SetFocus(actor, 55.0f);
        return;
    }
    const bool hit = (member.body.base.acFlags & AC_HIT) != 0;
    const bool damaged = actor->colChkInfo.damage > 0;
    const bool interrupted = hit && Is(Underway) && member.windup > 0 &&
                             play->gameplayFrames - member.bodyRegistrationFrame == 1u && member.body.info.acHitInfo &&
                             member.body.info.acHitInfo->toucher.dmgFlags == DMG_DEKU_NUT;
    if (hit && (damaged || interrupted)) {
        if (damaged) Actor_ApplyDamage(actor);
        member.flinch = 8;
        member.aggro = 75;
        member.windup = 0;
        Actor_SetColorFilter(actor, 0x4000, 255, 0, member.flinch);
        if (Is(Goblin)) {
            save.eventHealth[current] = actor->colChkInfo.health;
            if (Participated(current) && save.eventClock[current] <= SmokeTicks) {
                save.eventClock[current] = SmokeTicks + 45;
                RefreshTags();
                Notification::Emit({ .message = "Smoke interrupted." });
            }
        } else {
            MarkParticipation(current);
        }
    }
    if (!Is(Goblin)) {
        auto& pool = save.dungeonEventEnemyHealth[current];
        const u8 shift = actor->params == Second ? 8 : 0;
        pool = static_cast<u16>((pool & ~(0xFFu << shift)) | (static_cast<u16>(actor->colChkInfo.health) << shift));
    }
    if (!actor->colChkInfo.health) {
        if (Is(Goblin) || ++save.eventDefeats[current] >= EnemyCount) {
            Resolve(play, true);
        } else {
            actors[actor->params] = nullptr;
            Actor_Kill(actor);
        }
        return;
    }
    Collider_UpdateCylinder(actor, &member.body);
    if (CollisionCheck_SetAC(play, &play->colChkCtx, &member.body.base) >= 0) {
        member.bodyRegistrationFrame = play->gameplayFrames;
    }
    if (member.flinch > 0) {
        --member.flinch;
        Animate(member, Is(Goblin) ? gDekuNutsDamageAnim : gStalchildDamagedAnim, false);
    } else if (Is(Goblin)) {
        UpdateGoblin(play, member, GET_PLAYER(play)->actor);
    } else {
        UpdateAttacker(play, member, GET_PLAYER(play)->actor);
    }
    if (actor->update) {
        SkelAnime_Update(&member.skeleton);
        Actor_SetFocus(actor, 29.0f);
        Collider_UpdateCylinder(actor, &member.body);
    }
}

s32 DrawCacheLimb(PlayState*, s32 limb, Gfx** displayList, Vec3f*, Vec3s*, void*) {
    if (limb == 1) *displayList = (Gfx*)gTreasureChestChestFrontDL;
    if (limb == 3) *displayList = (Gfx*)gTreasureChestChestSideAndLidDL;
    return false;
}

void Draw(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<EventActor*>(actor);
    if (actor->params == Marker) {
        if (!member.animation) {
            Gfx_DrawDListOpa(play, (Gfx*)gSignRectangularDL);
            return;
        }
        // Both chest limbs call segment 8. Match the opaque EnBox path even after an NPC bound an eye texture.
        auto*& opa = play->state.gfxCtx->polyOpa.p;
        gDPPipeSync(opa++);
        gDPSetEnvColor(opa++, 0, 0, 0, 255);
        gSPSegment(opa++, 0x08, reinterpret_cast<uintptr_t>(gEmptyDL));
    }
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    SkelAnime_DrawSkeletonOpa(play, &member.skeleton, actor->params == Marker ? DrawCacheLimb : nullptr,
                             nullptr, actor);
}

bool Spawn(PlayState* play, Role role, Vec3f pos) {
    if (!EventGrounded(play, pos)) return false;
    actors[role] = Actor_Spawn(&play->actorCtx, play, actorId, pos.x, pos.y, pos.z, 0, 0, 0, role);
    return actors[role] && actors[role]->update;
}

bool Roll(Slot slot) {
    const auto& save = gSaveContext.ship.tesseract;
    if (slot >= ARRAY_COUNT(Rooms)) return true; // The branch is the discovery gate at each expansion site.
    const u16 campaignRules = std::min<u16>(save.rulesVersion, 2);
    // The Underway offer keeps its original seed salt when its placement changes.
    const s16 scene = slot == TESS_EVENT_JABU_UNDERWAY ? LegacyUnderwayRoom.scene : Rooms[slot].scene;
    std::minstd_rand rng(save.seed + 4099u * save.cycle + 131u * campaignRules +
                         65537u * (slot + 1u) + 65521u * scene + 31337u * 3u);
    rng.discard(1);
    return rng() % 100 < 30;
}

void Start(PlayState* play, Slot slot, Vec3f center) {
    auto& save = gSaveContext.ship.tesseract;
    if (actorId < 0) {
        ActorDBInit entry = { "Tesseract_DungeonEvent", "Optional dungeon event", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(EventActor),
                              Init, Destroy, Update, Draw, nullptr };
        actorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    const bool fresh = save.dungeonEventState[slot] == Available;
    current = slot;
    bool spawned;
    if (Is(Delver)) {
        spawned = Spawn(play, Friend, center);
    } else if (Is(Campsite) || (Is(Cache) && fresh)) {
        spawned = Spawn(play, Marker, center);
    } else {
        auto& pool = save.dungeonEventEnemyHealth[slot];
        if (fresh) {
            pool = NewEnemyPair();
            save.eventHealth[slot] = Is(Goblin) ? static_cast<u8>(pool) : GuardHealth;
        } else if (!Is(Goblin) && slot < ARRAY_COUNT(Rooms)) {
            // Older rescues and underway fights recorded defeats without tracking each attacker's HP.
            if (!pool) pool = NewEnemyPair();
            if (save.eventDefeats[slot] && (pool & 0xFF)) pool &= 0xFF;
        }
        const Vec3f first{ center.x - 38, center.y, center.z + 30 };
        const Vec3f second{ center.x + 34, center.y, center.z + 32 };
        spawned = (Is(Goblin) || (pool & 0xFF)) ? Spawn(play, First, first) : true;
        if (!Is(Goblin)) {
            if (pool >> 8) spawned = spawned && Spawn(play, Second, second);
            if (Is(Rescue) || Is(Underway)) spawned = spawned && Spawn(play, Friend, center);
        }
    }
    if (!spawned) {
        RemoveActors();
        return;
    }
    if (!Is(Cache)) save.dungeonEventState[slot] = Active;
    RefreshTags();
    const auto* partyMember = actors[Friend] ? Tesseract_GetAssignedEventPartyMember(slot) : nullptr;
    Notification::Emit({ .message = Is(Cache) && !fresh ? "Ambush! Defeat both guardians to recover the cache." :
                                                          partyMember ? partyMember->opening :
                                                          Placements[slot].opening });
}

std::string EventDialogue() {
    const auto choose = CustomMessage::TWO_WAY_CHOICE();
    if (Is(Cache)) return "A curse holds this cache shut.&" + choose + "%gBreak the seal&Leave it sealed%w";
    if (Is(Delver)) {
        const char* opening = Tesseract_GetAssignedEventPartyMember(current)
                                  ? "The caravan sent you. Can you get me to safety?&" : "Can you get me to safety?&";
        return opening + CustomMessage::THREE_WAY_CHOICE() +
               "%gEscort to safety&Give red potion&Leave%w";
    }
    if (Participated(current)) {
        const char* opening = LINK_IS_CHILD ? "The note led you here. You'll understand&its date when you're older.&"
                                           : "These supplies survived the years.&";
        return opening + choose + "%gTake the supplies&Leave them%w";
    }
    switch (current) {
        case TESS_EVENT_ROOT_CAMPSITE:
            return "A scout's note from another year.&'Look west along the garden wall.'&" + choose +
                   "%gRemember the clue&Leave%w";
        case TESS_EVENT_SPILLWAY_CAMPSITE:
            return "This diver's note is dated years away.&'Follow the west ledge to the north.'&" + choose +
                   "%gRemember the clue&Leave%w";
        default:
            return "A future traveler left these words.&'Follow this wall back toward the entrance.'&" + choose +
                   "%gRemember the clue&Leave%w";
    }
}

bool GiveMedicine(PlayState* play) {
    auto* items = gSaveContext.inventory.items;
    auto* bottle = std::find(items + SLOT_BOTTLE_1, items + SLOT_BOTTLE_4 + 1, ITEM_POTION_RED);
    if (bottle == items + SLOT_BOTTLE_4 + 1) return false;
    Tesseract_SetBottleContents(play, static_cast<u8>(bottle - items), ITEM_BOTTLE);
    return true;
}

void CommitChoice(PlayState* play, s8 choice) {
    if (Is(Delver) && choice == 1) {
        if (GiveMedicine(play)) Resolve(play, true);
        else Notification::Emit({ .message = "You have no red potion. You can still escort the delver." });
        return;
    }
    if (choice != 0) return;
    if (Is(Delver)) {
        MarkParticipation(current);
        Notification::Emit({ .message = "Stay beside the delver and walk to the safe landing." });
        Play_PerformSave(play);
    } else if (Is(Campsite)) {
        if (Participated(current)) {
            Resolve(play, true);
        } else {
            MarkParticipation(current);
            RemoveActors();
            Play_PerformSave(play);
        }
    } else if (Is(Cache)) {
        const Slot slot = current;
        Vec3f center;
        if (!EventPosition(play, slot, center)) return;
        auto& save = gSaveContext.ship.tesseract;
        save.dungeonEventEnemyHealth[slot] = NewEnemyPair();
        save.dungeonEventState[slot] = Active;
        RemoveActors();
        Start(play, slot, center);
        if (current != slot) save.dungeonEventState[slot] = Available;
        else Play_PerformSave(play);
    }
}

void LeaveEvent(PlayState* play) {
    auto& state = gSaveContext.ship.tesseract.dungeonEventState[current];
    if (Is(Goblin) && !Participated(current)) state = Available;
    if (state == Active && !Is(Delver) && !Is(Campsite)) {
        Resolve(play, false);
    } else {
        RemoveActors();
    }
}

// Warps can stop player updates before the room changes. Closing the game has no outgoing transfer.
void CheckDeparture() {
    PlayState* play = gPlayState;
    if (current == NoEvent || !play || play->transitionTrigger != TRANS_TRIGGER_START ||
        !gSaveContext.ship.tesseractEnabled || gSaveContext.gameMode != GAMEMODE_NORMAL) return;
    const auto& warp = gSaveContext.respawn[RESPAWN_MODE_TOP];
    if (gSaveContext.respawnFlag == RESPAWN_MODE_TOP + 1 && warp.entranceIndex == play->nextEntranceIndex &&
        warp.entranceIndex >= 0 && warp.entranceIndex < ENTR_MAX &&
        gEntranceTable[warp.entranceIndex].scene == play->sceneNum && warp.roomIndex == play->roomCtx.curRoom.num) {
        Vec3f center;
        if (EventPosition(play, current, center) &&
            (current < ARRAY_COUNT(Rooms) || Close(warp.pos, center, 325.0f))) return;
    }
    LeaveEvent(play);
}

void Tick() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled || play->roomCtx.status) return;
    auto& save = gSaveContext.ship.tesseract;
    Vec3f activeCenter;
    const bool leftArea = current != NoEvent &&
                          (!EventPosition(play, current, activeCenter) ||
                           (current >= ARRAY_COUNT(Rooms) && !Is(Delver) && !Is(Campsite) &&
                            save.dungeonEventState[current] == Active && Tesseract_FieldActive(play) &&
                            !Close(GET_PLAYER(play)->actor.world.pos, activeCenter, 325.0f)));
    if (leftArea) LeaveEvent(play);
    if (current != NoEvent && eventTalkAccepted && play->msgCtx.textId == EventTalk &&
        Message_GetState(&play->msgCtx) == TEXT_STATE_CHOICE && Message_ShouldAdvance(play)) {
        const u16 pressed = play->state.input[0].press.button;
        eventChoice = (pressed & (BTN_A | BTN_CUP)) ? static_cast<s8>(play->msgCtx.choiceIndex) : -1;
        eventTalkAccepted = false;
        Message_CloseTextbox(play);
    }
    if (current != NoEvent && play->msgCtx.msgMode == MSGMODE_NONE) {
        eventTalkAccepted = false;
        const s8 choice = eventChoice;
        eventChoice = -1;
        if (choice >= 0) CommitChoice(play, choice);
        if (current >= ARRAY_COUNT(Rooms) && current < NoEvent && Tesseract_FieldActive(play)) {
            const auto* contact = actors[Marker] ? actors[Marker] : Is(Delver) ? actors[Friend] : nullptr;
            if (contact && !Close(GET_PLAYER(play)->actor.world.pos, contact->world.pos, 245.0f)) RemoveActors();
        }
    }
    if (!Tesseract_FieldActive(play) || current != NoEvent || IS_CUTSCENE_LAYER ||
        ResourceMgr_IsSceneMasterQuest(play->sceneNum)) return;
    for (u8 i = 0; i < NoEvent; ++i) {
        const Slot slot = i;
        auto& state = save.dungeonEventState[slot];
        Vec3f center;
        if (!EventPosition(play, slot, center)) {
            // File Select reopens dungeons at the entrance. A live room departure was handled above.
            if (i < ARRAY_COUNT(Rooms) && state == Active && play->sceneNum != LegacyRoom(slot).scene) {
                state = slot == TESS_EVENT_FOREST_GOBLIN && !Participated(slot) ? Available : Lost;
            }
            continue;
        }
        if (Placements[slot].kind == Campsite && Participated(slot) &&
            !Tesseract_BranchEventDestination(play, slot, &center)) continue;
        if (state >= Won || (state == Available && !Roll(slot)) ||
            !Close(GET_PLAYER(play)->actor.world.pos, center, 165.0f) || !Tesseract_JobAllowsEvent(slot)) continue;
        // Jabu's native Boomerang chest records permanent clear after the Stingers die.
        const auto room = play->roomCtx.curRoom.num;
        if (slot == TESS_EVENT_JABU_UNDERWAY && play->sceneNum == SCENE_JABU_JABU && !Flags_GetClear(play, room)) {
            return;
        }
        // Start after the native room fight so the event cannot delay an ordinary room-clear check.
        bool occupied = false;
        for (Actor* actor = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; actor; actor = actor->next) {
            if (actor->room != room || !actor->update || (!actor->init && !actor->colChkInfo.health)) continue;
            if (i < ARRAY_COUNT(Rooms) || Close(actor->world.pos, center, 245.0f)) {
                occupied = true;
                break;
            }
        }
        if (occupied) continue;
        Start(play, slot, center);
        return;
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnGameFrameUpdate>(CheckDeparture);
    gi->RegisterGameHook<GameInteractor::OnOpenText>([](u16* id, bool* loadDefault) {
        if (*id != EventTalk || current == NoEvent || !(Is(Cache) || Is(Delver) || Is(Campsite))) return;
        CustomMessage message(EventDialogue());
        message.AutoFormat();
        message.LoadIntoFont();
        *loadDefault = false;
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDrawBegin>([] {
        if (!Is(Underway) || !gPlayState) return;
        shieldDraw = {};
        shieldDraw.acCountBeforeDraw = gPlayState->colChkCtx.colACCount;
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(RecordDrawnShield);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        current = NoEvent;
        shieldDraw = {};
        eventTalkAccepted = false;
        eventChoice = -1;
        for (Actor*& actor : actors) actor = nullptr;
        NameTag_RemoveAllByTag(EventTag);
    });
}
static RegisterShipInitFunc init(Register);
}

extern "C" u8 Tesseract_DungeonEventOutcome(u8 placement) {
    if (!gSaveContext.ship.tesseractEnabled || placement >= NoEvent) return Available;
    const auto state = gSaveContext.ship.tesseract.dungeonEventState[placement];
    return placement == TESS_EVENT_JABU_UNDERWAY && state == Won && !Participated(placement)
               ? static_cast<u8>(TESS_EVENT_UNASSISTED) : state;
}

extern "C" bool Tesseract_DungeonEventOffered(u8 placement) {
    return gSaveContext.ship.tesseractEnabled && placement < NoEvent &&
           (gSaveContext.ship.tesseract.dungeonEventState[placement] != Available || Roll(placement));
}

extern "C" Actor* Tesseract_DungeonEventContact(u8 placement) {
    auto* actor = current == placement && current < NoEvent ? actors[Friend] : nullptr;
    return actor && actor->update && InRoom(gPlayState, current) ? actor : nullptr;
}

namespace {
bool IsDungeonEventTarget(const Actor* actor) {
    return current != NoEvent && actor && actor->id == actorId && (actor->params == First || actor->params == Second) &&
           actors[actor->params] == actor && actor->update &&
           actor->colChkInfo.health;
}
}

extern "C" bool Tesseract_IsEventTarget(const Actor* actor) {
    return IsDungeonEventTarget(actor) || (actor && actor == Tesseract_RecruitEncounterFoe(gPlayState, true));
}

extern "C" bool Tesseract_EventWindingUp(const Actor* actor) {
    if (actor && actor == Tesseract_RecruitEncounterFoe(gPlayState, true)) {
        return Tesseract_RecruitFoeWindingUp(actor);
    }
    if (!IsDungeonEventTarget(actor)) return false;
    if (!Is(Goblin)) return reinterpret_cast<const EventActor*>(actor)->windup > 0;
    const auto& save = gSaveContext.ship.tesseract;
    return Participated(current) && save.eventClock[current] <= SmokeTicks;
}

extern "C" Actor* Tesseract_FindEventTarget(PlayState* play, Actor* origin) {
    if (!play || !origin) return nullptr;
    Actor* closest = nullptr;
    f32 best = 0;
    if (current != NoEvent && InRoom(play, current)) {
        for (Actor* actor : actors) {
            if (actor == origin || !IsDungeonEventTarget(actor) || !Visible(play, *origin, *actor)) continue;
            const f32 distance = Actor_WorldDistXZToActor(origin, actor);
            if (!closest || distance < best) {
                closest = actor;
                best = distance;
            }
        }
    }
    Actor* recruitFoe = Tesseract_RecruitEncounterFoe(play, true);
    if (recruitFoe && recruitFoe != origin && Visible(play, *origin, *recruitFoe) &&
        (!closest || Actor_WorldDistXZToActor(origin, recruitFoe) < best)) return recruitFoe;
    return closest;
}
