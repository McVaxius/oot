#include "DungeonEvents.h"
#include "Companions.h"
#include "Darunia.h"
#include "Progression.h"
#include "Story.h"
#include "Wallet.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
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
#include "objects/object_dekunuts/object_dekunuts.h"
#include "objects/object_sd/object_sd.h"
#include "objects/object_skb/object_skb.h"
extern PlayState* gPlayState;
}

namespace {
enum Slot : u8 { Goblin, Rescue, Underway, NoEvent };
enum Outcome : u8 { Available, Active, Won, Lost };
enum Role : s16 { First, Second, Friend };
struct EventRoom {
    s16 scene;
    s8 room;
    Vec3f center;
    const char* description;
};

constexpr EventRoom Rooms[] = {
    { SCENE_FOREST_TEMPLE, 0, { 100, 309, 350 }, "A loot goblin is eyeing your purse." },
    { SCENE_FIRE_TEMPLE, 0, { -100, 200, 12 }, "A traveler is cornered. Drive off the monsters." },
    { SCENE_JABU_JABU, 9, { 1680, -340, -4797 }, "A guard is fighting off monsters. You can join in." },
};
constexpr EventRoom LegacyUnderwayRoom = { SCENE_FOREST_TEMPLE, 6, { 155, 467, -3222 },
                                           Rooms[Underway].description };
constexpr u16 JabuUnderwayRules = 15;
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
Actor* actors[3]{};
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

const EventRoom& RoomFor(Slot slot) {
    if (slot == Underway && gSaveContext.ship.tesseract.rulesVersion < JabuUnderwayRules) return LegacyUnderwayRoom;
    return Rooms[slot];
}

bool InRoom(const PlayState* play, Slot slot) {
    const auto& room = RoomFor(slot);
    return play && play->sceneNum == room.scene && play->roomCtx.curRoom.num == room.room;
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

bool Step(PlayState* play, Actor& actor, Vec3f goal, f32 speed) {
    const s16 yaw = Actor_WorldYawTowardPoint(&actor, &goal);
    Math_SmoothStepToS(&actor.shape.rot.y, yaw, 2, 0x1800, 0x80);
    Vec3f next = actor.world.pos;
    next.x += Math_SinS(actor.shape.rot.y) * speed;
    next.z += Math_CosS(actor.shape.rot.y) * speed;
    return Tesseract_PilotStep(play, actor, next);
}

bool MovedAway(Actor& actor) {
    return !Close(actor.world.pos, RoomFor(current).center, current == Goblin ? 145.0f : 125.0f);
}

void SetTag(Actor* actor, const char* label, u8 y) {
    NameTag_RegisterForActorWithOptions(actor, label, { EventTag, y, { 255, 219, 148, 255 }, false });
}

void RefreshTags() {
    NameTag_RemoveAllByTag(EventTag);
    auto& save = gSaveContext.ship.tesseract;
    if (current == Goblin && actors[First]) {
        const bool smoke = (save.eventParticipation & 1u) && save.eventClock[Goblin] <= SmokeTicks;
        SetTag(actors[First], smoke ? "Loot goblin - Escaping!" : "Loot goblin", 48);
    } else if (current != NoEvent && actors[Friend]) {
        const std::string name = current == Rescue ? "Traveler" : "Guard";
        const std::string label = name + "  " + std::to_string(save.eventHealth[current]) + "/" +
                                  std::to_string(GuardHealth);
        SetTag(actors[Friend], label.c_str(), 68);
    }
}

void RemoveActors() {
    current = NoEvent;
    shieldDraw = {};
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
    save.dungeonEventState[slot] = won ? Won : Lost;
    save.eventClock[slot] = 0;
    if (won && (slot != Underway || (save.eventParticipation & (1u << slot)))) {
        const s64 payout = slot == Goblin && save.goblinStolen ? 5 * static_cast<s64>(save.goblinStolen) :
                           slot == Goblin ? 15 : slot == Rescue ? 30 : 40;
        const s32 paid = Tesseract_ChangeRupees(payout);
        const u32 xp = slot == Goblin ? 5 : 10;
        Tesseract_AwardEncounterXP(xp);
        Notification::Emit({ .message = std::string(slot == Goblin ? "Goblin caught" : "Help rewarded") +
                                        "  +" + std::to_string(paid) + " rupees, +" + std::to_string(xp) + " XP" });
    } else if (won) {
        Notification::Emit({ .message = "The guard won the fight." });
    } else {
        Notification::Emit({ .message = slot == Goblin ? "The loot goblin escaped." : "The rescue failed." });
    }
    RemoveActors();
    Play_PerformSave(play);
}

void UpdateGoblin(PlayState* play, EventActor& member, Actor& link) {
    auto& save = gSaveContext.ship.tesseract;
    Actor& actor = member.actor;
    auto& clock = save.eventClock[Goblin];
    if (!(save.eventParticipation & 1u)) {
        if (Close(actor.world.pos, link.world.pos, 34.0f) && Visible(play, actor, link)) {
            const u32 purse = Tesseract_GetRupees();
            const u64 limit = 20 + 5 * static_cast<u64>(save.cycle);
            const u32 theft = purse ? static_cast<u32>(std::min<u64>(limit, std::max<u32>(1, purse / 100))) : 0;
            save.goblinStolen = static_cast<u32>(-Tesseract_ChangeRupees(-static_cast<s64>(theft)));
            save.eventParticipation |= 1u;
            clock = 220;
            Play_PerformSave(play);
            if (save.goblinStolen) {
                Notification::Emit({ .message = "Loot goblin stole " + std::to_string(save.goblinStolen) + " rupees." });
            }
        } else {
            const Vec3f goal = MovedAway(actor) ? actor.home.pos : link.world.pos;
            const bool moving = Step(play, actor, goal, 4.3f);
            Animate(member, moving ? gDekuNutsRunAnim : gDekuNutsStandAnim, true);
        }
        return;
    }
    if (save.goblinStolen) Tesseract_StoryDungeonEvent(play, &actor, 0);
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
    if (current != Underway || !Tesseract_FieldActive(play) || !InRoom(play, Underway)) return;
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
    if (!ally || !ally->update) return;
    Tesseract_StoryDungeonEvent(play, ally, 2);
    Actor& target = member.aggro > 0 ? link : *ally;
    if (member.aggro > 0) --member.aggro;
    if (member.cooldown > 0) --member.cooldown;
    if (member.windup > 0) {
        if (--member.windup == 0 && Close(actor.world.pos, target.world.pos, 48.0f) && Visible(play, actor, target)) {
            if (&target == &link) {
                PositionStrike(member);
                CollisionCheck_SetAT(play, &play->colChkCtx, &member.attack.base);
            } else if (current == Underway && ShieldBlocksGuardStrike(play, member)) {
                gSaveContext.ship.tesseract.eventParticipation |= 1u << Underway;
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
            member.cooldown = current == Rescue ? 36 : 56;
            Animate(member, gStalchildAttackingAnim, false);
        } else if (member.cooldown < 20) {
            Animate(member, gStalchildWalkingAnim, true);
        }
    } else {
        const Vec3f goal = MovedAway(actor) ? actor.home.pos : target.world.pos;
        Step(play, actor, goal, 2.8f);
        Animate(member, gStalchildWalkingAnim, true);
    }
}

void UpdateFriend(PlayState* play, EventActor& member) {
    Actor* target = actors[First] ? actors[First] : actors[Second];
    if (!target || !target->update) return;
    Actor& actor = member.actor;
    actor.shape.rot.y = Actor_WorldYawTowardActor(&actor, target);
    if (current != Underway) return;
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
    const bool friendly = actor->params == Friend;
    const bool goblin = current == Goblin;
    const char* skeleton = friendly ? gEnHeishiSkel : goblin ? gDekuNutsSkel : gStalchildSkel;
    member.animation = friendly ? gEnHeishiIdleAnim : goblin ? gDekuNutsStandAnim : gStalchildWalkingAnim;
    SkelAnime_Init(play, &member.skeleton, reinterpret_cast<SkeletonHeader*>(const_cast<char*>(skeleton)),
                   reinterpret_cast<AnimationHeader*>(const_cast<char*>(member.animation)), member.joints,
                   member.morph, friendly ? 17 : goblin ? 25 : 20);
    ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 18.0f);
    Actor_SetScale(actor, friendly ? 0.01f : goblin ? 0.017f : 0.012f);
    Actor_SetFocus(actor, friendly ? 55.0f : 29.0f);
    actor->targetMode = 3;
    if (friendly) return;
    actor->flags |= ACTOR_FLAG_HOSTILE | ACTOR_FLAG_ATTENTION_ENABLED;
    actor->colChkInfo.health = goblin ? gSaveContext.ship.tesseract.eventHealth[Goblin] : 6;
    actor->colChkInfo.damageTable = &damageTable;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    Collider_InitCylinder(play, &member.body);
    Collider_SetCylinder(play, &member.body, actor, &hurtbox);
    Collider_InitCylinder(play, &member.attack);
    Collider_SetCylinder(play, &member.attack, actor, &hitbox);
}

void Destroy(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<EventActor*>(actor);
    ResourceMgr_UnregisterSkeleton(&member.skeleton);
    if (actor->params != Friend) {
        Collider_DestroyCylinder(play, &member.body);
        Collider_DestroyCylinder(play, &member.attack);
    }
    for (Actor*& item : actors) if (item == actor) item = nullptr;
}

void Update(Actor* actor, PlayState* play) {
    if (current == NoEvent || !InRoom(play, current)) return;
    if (!Tesseract_FieldActive(play)) return;
    auto& member = *reinterpret_cast<EventActor*>(actor);
    auto& save = gSaveContext.ship.tesseract;
    if (actor->params == Friend) {
        UpdateFriend(play, member);
        Actor_SetFocus(actor, 55.0f);
        return;
    }
    const bool hit = (member.body.base.acFlags & AC_HIT) != 0;
    const bool damaged = actor->colChkInfo.damage > 0;
    const bool interrupted = hit && current == Underway && member.windup > 0 &&
                             play->gameplayFrames - member.bodyRegistrationFrame == 1u && member.body.info.acHitInfo &&
                             member.body.info.acHitInfo->toucher.dmgFlags == DMG_DEKU_NUT;
    if (hit && (damaged || interrupted)) {
        if (damaged) Actor_ApplyDamage(actor);
        member.flinch = 8;
        member.aggro = 75;
        member.windup = 0;
        Actor_SetColorFilter(actor, 0x4000, 255, 0, member.flinch);
        if (current == Goblin) {
            save.eventHealth[Goblin] = actor->colChkInfo.health;
            if ((save.eventParticipation & 1u) && save.eventClock[Goblin] <= SmokeTicks) {
                save.eventClock[Goblin] = SmokeTicks + 45;
                RefreshTags();
                Notification::Emit({ .message = "Smoke interrupted." });
            }
        } else {
            save.eventParticipation |= 1u << current;
        }
    }
    if (!actor->colChkInfo.health) {
        if (current == Goblin || ++save.eventDefeats[current] >= EnemyCount) {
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
        Animate(member, current == Goblin ? gDekuNutsDamageAnim : gStalchildDamagedAnim, false);
    } else if (current == Goblin) {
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

void Draw(Actor* actor, PlayState* play) {
    auto& member = *reinterpret_cast<EventActor*>(actor);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    SkelAnime_DrawSkeletonOpa(play, &member.skeleton, nullptr, nullptr, actor);
}

bool Spawn(PlayState* play, Role role, Vec3f pos) {
    CollisionPoly* poly;
    s32 bg;
    pos.y += 42.0f;
    const f32 floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &pos);
    if (!poly || pos.y - floor > 77.0f || poly->normal.y < 0x4000) return false;
    actors[role] = Actor_Spawn(&play->actorCtx, play, actorId, pos.x, floor, pos.z, 0, 0, 0, role);
    return actors[role] && actors[role]->update;
}

bool Roll(Slot slot) {
    const auto& save = gSaveContext.ship.tesseract;
    const u16 campaignRules = std::min<u16>(save.rulesVersion, 2);
    // The Underway offer keeps its original seed salt when its placement changes.
    const s16 scene = slot == Underway ? LegacyUnderwayRoom.scene : Rooms[slot].scene;
    std::minstd_rand rng(save.seed + 4099u * save.cycle + 131u * campaignRules +
                         65537u * (slot + 1u) + 65521u * scene + 31337u * 3u);
    rng.discard(1);
    return rng() % 100 < 30;
}

void Start(PlayState* play, Slot slot) {
    auto& save = gSaveContext.ship.tesseract;
    if (actorId < 0) {
        ActorDBInit entry = { "Tesseract_DungeonEvent", "Optional dungeon event", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(EventActor),
                              Init, Destroy, Update, Draw, nullptr };
        actorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    const bool fresh = save.dungeonEventState[slot] == Available;
    if (fresh) save.eventHealth[slot] = slot == Goblin ? 6 : GuardHealth;
    current = slot;
    const auto& room = RoomFor(slot);
    const Vec3f c = room.center;
    bool spawned = Spawn(play, First, { c.x - 38, c.y, c.z + 30 });
    if (slot != Goblin) {
        if (!save.eventDefeats[slot]) spawned = spawned && Spawn(play, Second, { c.x + 34, c.y, c.z + 32 });
        spawned = spawned && Spawn(play, Friend, c);
    }
    if (!spawned) {
        RemoveActors();
        return;
    }
    save.dungeonEventState[slot] = Active;
    RefreshTags();
    Notification::Emit({ .message = room.description });
}

void Tick() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled || play->roomCtx.status) return;
    auto& save = gSaveContext.ship.tesseract;
    if (current != NoEvent && !InRoom(play, current)) {
        if (current == Goblin && !(save.eventParticipation & 1u)) {
            save.dungeonEventState[Goblin] = Available;
            RemoveActors();
        } else {
            Resolve(play, false);
        }
    }
    if (!Tesseract_FieldActive(play) || current != NoEvent || IS_CUTSCENE_LAYER ||
        ResourceMgr_IsSceneMasterQuest(play->sceneNum)) return;
    for (u8 i = 0; i < NoEvent; ++i) {
        const Slot slot = static_cast<Slot>(i);
        auto& state = save.dungeonEventState[slot];
        if (!InRoom(play, slot)) {
            if (state == Active) state = slot == Goblin && !(save.eventParticipation & 1u) ? Available : Lost;
            continue;
        }
        const auto& room = RoomFor(slot);
        if (state >= Won || (state == Available && !Roll(slot)) ||
            !Close(GET_PLAYER(play)->actor.world.pos, room.center, 165.0f)) continue;
        // Jabu's native Boomerang chest records permanent clear after the Stingers die.
        if (room.scene == SCENE_JABU_JABU && !Flags_GetClear(play, room.room)) return;
        // Start after the native room fight so the event cannot delay an ordinary room-clear check.
        for (Actor* actor = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; actor; actor = actor->next) {
            if (actor->room == room.room && actor->update && (actor->init || actor->colChkInfo.health)) return;
        }
        Start(play, slot);
        return;
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Tick);
    gi->RegisterGameHook<GameInteractor::OnPlayDrawBegin>([] {
        if (current != Underway || !gPlayState) return;
        shieldDraw = {};
        shieldDraw.acCountBeforeDraw = gPlayState->colChkCtx.colACCount;
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(RecordDrawnShield);
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        current = NoEvent;
        shieldDraw = {};
        for (Actor*& actor : actors) actor = nullptr;
        NameTag_RemoveAllByTag(EventTag);
    });
}
static RegisterShipInitFunc init(Register);
}

extern "C" bool Tesseract_IsEventTarget(const Actor* actor) {
    return current != NoEvent && actor && actor->id == actorId && actor->params != Friend && actor->update &&
           actor->colChkInfo.health;
}

extern "C" bool Tesseract_EventWindingUp(const Actor* actor) {
    if (!Tesseract_IsEventTarget(actor)) return false;
    if (current != Goblin) return reinterpret_cast<const EventActor*>(actor)->windup > 0;
    const auto& save = gSaveContext.ship.tesseract;
    return (save.eventParticipation & 1u) && save.eventClock[Goblin] <= SmokeTicks;
}

extern "C" Actor* Tesseract_FindEventTarget(PlayState* play, Actor* origin) {
    if (!origin || current == NoEvent || !InRoom(play, current)) return nullptr;
    Actor* closest = nullptr;
    f32 best = 0;
    for (Actor* actor : actors) {
        if (actor == origin || !Tesseract_IsEventTarget(actor) || !Visible(play, *origin, *actor)) continue;
        const f32 distance = Actor_WorldDistXZToActor(origin, actor);
        if (!closest || distance < best) {
            closest = actor;
            best = distance;
        }
    }
    return closest;
}
