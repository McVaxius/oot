#include "Encounters.h"
#include "Campaign.h"
#include "Gear.hpp"
#include "Progression.h"
#include "Story.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ObjectExtension/ActorListIndex.h"
#include "soh/ObjectExtension/ObjectExtension.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <string>

extern "C" {
#include "global.h"
#include "overlays/actors/ovl_En_Firefly/z_en_firefly.h"
#include "overlays/actors/ovl_En_Tite/z_en_tite.h"
#include "overlays/actors/ovl_En_Wf/z_en_wf.h"
extern PlayState* gPlayState;
}

namespace {
constexpr u8 NativePackSize = 2;
constexpr u16 CreatureDefenseRules = 4;
enum CreatureRoom : u8 { Forest = 1, Fire = 2 };

struct PackRoom {
    s16 scene;
    s8 room;
    s16 species;
    s16 params;
    s8 originals[NativePackSize]; // Source room actor-list indices, in lead order.
    Vec3f additions[2 * NativePackSize]; // The first pair is used before recruitment.
    u8 region;
    const char* name;
    u8 creatureRoom;
    s8 adultOriginals[NativePackSize] = { -1, -1 };
};

const PackRoom Rooms[] = {
    { SCENE_FOREST_TEMPLE, 0, ACTOR_EN_WF, static_cast<s16>(0xFF00), { 0, 1 },
      { { -23, 309, 361 }, { 249, 309, 407 }, { -35, 309, 510 }, { 267, 309, 496 } }, TESS_GEAR_FOREST,
      "Bramble", Forest },
    { SCENE_FIRE_TEMPLE, 0, ACTOR_EN_FIREFLY, 0, { 0, 4 },
      { { -105, 360, 12 }, { 105, 373, 12 }, { -78, 344, -84 }, { 78, 354, -84 } },
      TESS_GEAR_FIRE, "Cinderwing", Fire },
    // Lower Trail bend and slope. Leave the other red Tektites in their authored positions.
    { SCENE_DEATH_MOUNTAIN_TRAIL, 0, ACTOR_EN_TITE, TEKTITE_RED, { 9, 11 },
      { { -2050, 264, 1840 }, { -2040, 322, 1370 }, { -1930, 262, 2000 }, { -1890, 332, 1290 } },
      TESS_GEAR_REGION_COUNT, nullptr, 0, { 7, 6 } },
};

struct CreatureAffix {
    TesseractCreatureAffix id;
    u8 rooms;
    const char* name;
    const char* effect;
    const char* warning;
};

constexpr CreatureAffix Affixes[] = {
    { TESS_CREATURE_FLEET, Forest | Fire, "Fleet", "Super Speed during pursuit", "It picks up speed after the tell!" },
    { TESS_CREATURE_BOUNDING, Forest, "Bounding", "Leaps across a gap", "It's about to leap!" },
    { TESS_CREATURE_SKITTERING, Forest, "Skittering", "Sidesteps nearby projectile impacts", "It moves when a shot lands nearby!" },
    { TESS_CREATURE_CHARGING, Forest, "Charging", "Plants its feet, then charges", "Clear its charge lane!" },
    { TESS_CREATURE_CIRCLING, Forest, "Circling", "Flanks a raised shield", "It's circling your guard!" },
    { TESS_CREATURE_RETREATING, Forest, "Retreating", "Backs away after a block", "It backs off when you block!" },
    { TESS_CREATURE_CORNERING, Forest, "Cornering", "Approaches from the open side", "It's cutting off the open floor!" },
    { TESS_CREATURE_RELENTLESS, Forest, "Relentless", "Quickly recovers from a stopped dash", "It's already coming back!" },
    { TESS_CREATURE_CREEPING, Forest, "Creeping", "Creeps forward in a long feint", "Wait for the real swing!" },
    { TESS_CREATURE_WAYWARD, Forest, "Wayward", "Changes lanes before swinging", "Watch the change of direction!" },
    { TESS_CREATURE_TOWERING, Forest | Fire, "Towering", "Extra Large with longer reach", "Watch its reach!" },
    { TESS_CREATURE_DIMINUTIVE, Forest | Fire, "Diminutive", "Smaller body and hitboxes", "Aim at its smaller body!" },
    { TESS_CREATURE_HULKING, Forest, "Hulking", "Slow windup with a staggering blow", "Get clear before the heavy slash!" },
    { TESS_CREATURE_ANCHORFOOT, Forest, "Anchorfoot", "Resists being pushed while grounded", "It braces on the ground!" },
    { TESS_CREATURE_LIGHTFOOT, Forest, "Lightfoot", "Recovers quickly after a leap", "Be ready as it lands!" },
    { TESS_CREATURE_LONGARMED, Forest, "Longarmed", "Reaches farther during its swing", "Give its claws more room!" },
    { TESS_CREATURE_LOWGUARD, Forest, "Lowguard", "Ducks high projectiles", "Aim low when it crouches!" },
    { TESS_CREATURE_HIGHGUARD, Forest, "Highguard", "Raises a guard against overhead swings", "Strike around its raised guard!" },
    { TESS_CREATURE_BROADSIDE, Forest, "Broadside", "Sweeps a wider arc more slowly", "Back away from the wide sweep!" },
    { TESS_CREATURE_NEEDLEPOINT, Forest, "Needlepoint", "Thrusts farther in a narrow lane", "Step to the side of its thrust!" },
    { TESS_CREATURE_SECOND_BELL, Forest, "of the Second Bell", "A blocked pulse rings again", "A block can trigger another pulse!" },
    { TESS_CREATURE_BROKEN_TEETH, Forest, "of Broken Teeth", "Spits fragments at low health", "Watch for the scatter!" },
    { TESS_CREATURE_FALLING_LEAF, Fire, "of the Falling Leaf", "Drifts sideways late in its dive", "The dive is veering sideways!" },
    { TESS_CREATURE_LONG_SHADOW, Forest, "of the Long Shadow", "A shadow lane slows movement", "Stay clear of the shadow lane!" },
    { TESS_CREATURE_SPLINTERS, Forest, "of Splinters", "A shield impact leaves splinters", "Move away from the shield impact!" },
    { TESS_CREATURE_BRIAR_PATCH, Forest, "of the Briar Patch", "Leaves briars when it backs out", "Watch the ground where it withdrew!" },
    { TESS_CREATURE_OPEN_GRATE, Forest, "of the Open Grate", "Its charge ends in an upward gust", "Stand clear when the charge ends!" },
    { TESS_CREATURE_STONE_RAIN, Forest, "of Stone Rain", "A stagger marks falling stones", "Look out for those marked spots!" },
    { TESS_CREATURE_RETURNING_SPARKS, Forest, "of Returning Sparks", "A missed spark returns once", "The spark can come back!" },
    { TESS_CREATURE_CRACKED_FLOOR, Forest, "of the Cracked Floor", "A missed heavy slash causes a tremor", "Move clear of the missed swing!" },
    { TESS_CREATURE_IRONHIDE, Forest, "Ironhide", "Resists basic hits until an impact breaks its guard", "A hammer or blast can break its armor!" },
    { TESS_CREATURE_GLASSBACK, Forest, "Glassback", "Resists front hits and takes extra damage from behind", "Try striking from behind!" },
    { TESS_CREATURE_PLATED, Forest, "Plated", "Deflects one light shot each time it raises its guard", "The raised plates turn aside the first light shot!" },
    { TESS_CREATURE_HIDEBOUND, Forest, "Hidebound", "Resists slashes and takes normal impact damage", "Try a blunt weapon instead!" },
    { TESS_CREATURE_BRISTLING, Forest, "Bristling", "Counters nearby contact after bracing", "Step back when it braces!" },
    { TESS_CREATURE_PRISMATIC, Forest, "Prismatic", "Resists the last element until staggered", "Change elements or stagger it!" },
    { TESS_CREATURE_GROUNDED, Forest, "Grounded", "Cuts off airborne knock-up and staggers longer", "A stun holds it for longer!" },
    { TESS_CREATURE_WARDED, Forest | Fire, "Warded", "A renewing ward absorbs one spell or elemental arrow", "Watch for its ward to fade!" },
    { TESS_CREATURE_STEADFAST, Forest, "Steadfast", "Recovers from stagger faster near its pack", "Split it from the pack first!" },
    { TESS_CREATURE_EXPOSED, Forest, "Exposed", "Starts vulnerable and gains armor when its first attack lands", "Strike early and block its claws!" },
};

struct Member {
    Actor* actor = nullptr;
    bool prepared = false;
    bool defeated = false;
};
struct CreatureHazard {
    ColliderCylinder collider{};
    Vec3f point{};
    s16 yaw = 0;
    s16 ticks = 0;
    s16 elapsed = 0;
    s16 radiusLimit = 0;
    bool returning = false;
    bool registered = false;
};

struct Encounter {
    const PackRoom* room = nullptr;
    Member members[3 * NativePackSize]{};
    u8 count = 0;
    u8 remaining = 0;
    u8 slot = 0;
    const CreatureAffix* affix = nullptr;
    std::string label;
    float strength = 1.0f;
    CreatureHazard hazards[3]{};
    Vec3f projectileImpact{};
    u32 projectileFrame = 0;
    bool projectilePending = false;
    bool affixSeen = false;
    bool legacy = false;
    bool ironhideBroken = false;
    bool exposedArmored = false;
    bool wardReady = false;
    s16 wardCooldown = 0;
    u32 prismaticElement = 0;
    const Actor* absorbedFire = nullptr;
    const Collider* blockedAttack = nullptr;
    u32 blockedFrame = 0;
} current;

// A distinct RNG stream from item placement and equipment rolls. Room keys stay fixed across visits.
unsigned RoomRandom(u32 seed, u32 cycle, u16 version, unsigned slot, unsigned stream) {
    std::minstd_rand rng(seed + 4099u * cycle + 131u * version + 65537u * (slot + 1u) + 31337u * stream);
    rng.discard(1);
    return rng();
}

const CreatureAffix* RollCreatureAffix(const TesseractCampaign& save, u8 slot) {
    const unsigned gate = RoomRandom(save.seed, save.cycle, save.rulesVersion, slot, 1) % 100;
    if (gate >= 10) return nullptr;
    if (save.rulesVersion < 2) {
        const auto legacy = gate < 5 ? TESS_CREATURE_FLEET : TESS_CREATURE_TOWERING;
        for (const auto& affix : Affixes) {
            if (affix.id == legacy) return &affix;
        }
    }
    const unsigned roomMask = Rooms[slot].creatureRoom;
    const CreatureAffix* eligible[ARRAY_COUNT(Affixes)];
    unsigned count = 0;
    for (const auto& affix : Affixes) {
        // The eligible list is part of a seed's encounter rules.
        if (save.rulesVersion < 3 && affix.id >= TESS_CREATURE_DIMINUTIVE && affix.id <= TESS_CREATURE_NEEDLEPOINT) {
            continue;
        }
        if (save.rulesVersion < CreatureDefenseRules && affix.id >= TESS_CREATURE_IRONHIDE &&
            affix.id <= TESS_CREATURE_EXPOSED) {
            continue;
        }
        if (affix.rooms & roomMask) eligible[count++] = &affix;
    }
    // Use different digits for selection so the gate cannot exclude identities in pools of 10 or 20.
    return count ? eligible[(RoomRandom(save.seed, save.cycle, save.rulesVersion, slot, 2) / 100) % count] : nullptr;
}

u8 StoryMilestones() {
    static const u16 flags[] = { EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP, EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP,
        EVENTCHKINF_USED_JABU_JABUS_BELLY_BLUE_WARP, EVENTCHKINF_TIME_TRAVELED_TO_ADULT,
        EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP, EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP,
        EVENTCHKINF_USED_WATER_TEMPLE_BLUE_WARP, EVENTCHKINF_OBTAINED_SPIRIT_MEDALLION,
        EVENTCHKINF_RETURNED_TO_TEMPLE_OF_TIME_WITH_ALL_MEDALLIONS };
    return static_cast<u8>(std::count_if(std::begin(flags), std::end(flags), [](u16 flag) {
        return Flags_GetEventChkInf(flag) != 0;
    }));
}

void ClearSnapshot() {
    auto& save = gSaveContext.ship.tesseract;
    save.encounterKey = save.encounterParticipants = save.encounterLevels = 0;
    save.encounterFighters = save.encounterMilestones = 0;
}

void Snapshot(unsigned slot) {
    auto& save = gSaveContext.ship.tesseract;
    if (save.encounterKey != slot + 1 || !save.encounterFighters) {
        u16 fighters = 1;
        for (u8 id = 1; id < TESS_RECRUIT_COUNT; ++id) {
            if (Tesseract_IsInParty(id)) fighters |= (1u << id);
        }
        save.encounterKey = slot + 1;
        save.encounterMilestones = StoryMilestones();
        Tesseract_BeginEncounter(fighters);
    }
    const double average = static_cast<double>(save.encounterLevels) / std::max<int>(1, save.encounterFighters);
    // Compare the party to the expected level at this story point; each cycle adds a small independent increment.
    const double expected = 1.0 + 4.0 * save.encounterMilestones;
    current.strength = static_cast<float>(1.0 + 0.08 * save.encounterMilestones +
                                          0.012 * (average - expected) + 0.018 * save.cycle);
}

void Prepare(Member& member, bool lead) {
    Actor* actor = member.actor;
    if (!actor || member.prepared || actor->init || !actor->update || !actor->colChkInfo.health) return;
    member.prepared = true;
    actor->colChkInfo.health = static_cast<u8>(std::clamp(std::ceil(actor->colChkInfo.health * current.strength),
                                                          1.0f, 255.0f));
    if (!lead || !current.affix) return;
    if (current.legacy) {
        NameTag_RegisterForActorWithOptions(actor, current.label.c_str(), { "TesseractPack", 58, { 255, 213, 115, 255 }, false });
    } else {
        const std::string tag = current.label + "\n" + current.affix->effect;
        NameTag_RegisterForActorWithOptions(actor, tag.c_str(), { "TesseractPack", 24, { 255, 213, 115, 255 }, false, true });
    }
    if (current.affix->id == TESS_CREATURE_BROKEN_TEETH) {
        reinterpret_cast<EnWf*>(actor)->affixMaxHealth = actor->colChkInfo.health;
    }
    const bool small = current.affix->id == TESS_CREATURE_DIMINUTIVE;
    if (!small && current.affix->id != TESS_CREATURE_TOWERING) return;
    const float size = small ? TESS_CREATURE_DIMINUTIVE_SCALE : 1.25f;
    actor->scale.x *= size;
    actor->scale.y *= size;
    actor->scale.z *= size;
    if (actor->id == ACTOR_EN_WF) {
        auto* wolf = reinterpret_cast<EnWf*>(actor);
        for (auto* collider : { &wolf->colliderCylinderBody, &wolf->colliderCylinderTail }) {
            collider->dim.radius = static_cast<s16>(collider->dim.radius * size);
            collider->dim.height = static_cast<s16>(collider->dim.height * size);
            if (small) collider->dim.yShift = static_cast<s16>(collider->dim.yShift * size);
        }
        for (auto& limb : wolf->colliderSpheresElements) {
            limb.dim.scale *= size;
            if (small) limb.dim.worldSphere.radius = static_cast<s16>(limb.dim.modelSphere.radius * limb.dim.scale);
        }
        if (small) {
            actor->colChkInfo.cylRadius = static_cast<s16>(actor->colChkInfo.cylRadius * size);
            actor->colChkInfo.cylHeight = static_cast<s16>(actor->colChkInfo.cylHeight * size);
            actor->shape.shadowScale *= size;
        }
    } else {
        auto* bat = reinterpret_cast<EnFirefly*>(actor);
        auto& sphere = bat->collider.elements[0].dim.worldSphere;
        sphere.radius = static_cast<s16>(sphere.radius * size);
    }
    current.affixSeen = true;
}

bool InRoom(PlayState* play, const PackRoom& room) {
    return play && play->sceneNum == room.scene && play->roomCtx.curRoom.num == room.room &&
           !IS_CUTSCENE_LAYER && !ResourceMgr_IsSceneMasterQuest(play->sceneNum);
}

void ClearDepartedNamedLeads(PlayState* play) {
    if (!play || !gSaveContext.ship.tesseractEnabled || play->roomCtx.curRoom.num < 0) return;
    auto& defeated = gSaveContext.ship.tesseract.gear.namedLeadDefeated;
    for (u8 slot = 0; defeated && slot < TESS_GEAR_NAMED_ROOMS; ++slot) {
        if (play->sceneNum != Rooms[slot].scene || play->roomCtx.curRoom.num != Rooms[slot].room) {
            defeated &= ~(1u << slot);
        }
    }
}

bool HasCombatRecruit() {
    for (u8 id = TESS_RECRUIT_RAURU; id < TESS_RECRUIT_COUNT; ++id) {
        if (Tesseract_HasRecruit(id)) return true;
    }
    return false;
}

void SpawnPack() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled) return;
    ClearDepartedNamedLeads(play);
    if (current.room && InRoom(play, *current.room)) return;
    if (current.room) {
        ClearSnapshot();
        current = {};
    }
    for (u8 slot = 0; slot < ARRAY_COUNT(Rooms); ++slot) {
        const auto& room = Rooms[slot];
        if (!InRoom(play, room) || Flags_GetClear(play, room.room)) continue;
        const s8* nativeIndices = gSaveContext.sceneLayer >= SCENE_LAYER_ADULT_DAY && room.adultOriginals[0] >= 0
                                      ? room.adultOriginals
                                      : room.originals;
        Actor* originals[NativePackSize]{};
        for (Actor* a = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; a; a = a->next) {
            if (a->room != room.room || a->id != room.species || !a->update) continue;
            if (room.species == ACTOR_EN_TITE && a->params != room.params) continue;
            const s16 index = GetActorListIndex(a);
            for (unsigned i = 0; i < NativePackSize; ++i) {
                if (index == nativeIndices[i]) originals[i] = a;
            }
        }
        // A modified layout or absent native cohort keeps its own authored behavior.
        if (!originals[0] || !originals[1]) continue;
        const unsigned added = NativePackSize * (HasCombatRecruit() ? 2 : 1);
        // The open Trail uses normal field combat and XP as the player moves between enemies.
        const bool tracked = room.name != nullptr;
        if (tracked) {
            current.room = &room;
            current.slot = slot;
            for (Actor* original : originals) current.members[current.count++].actor = original;
        }
        for (unsigned i = 0; i < added; ++i) {
            const Vec3f p = room.additions[i];
            Actor* extra = Actor_Spawn(&play->actorCtx, play, room.species, p.x, p.y, p.z, 0, 0, 0, room.params);
            if (tracked && extra && extra->update) current.members[current.count++].actor = extra;
        }
        if (!tracked) break;
        const bool completePack = current.count == NativePackSize + added;
        current.remaining = current.count;
        Snapshot(slot);
        const auto& save = gSaveContext.ship.tesseract;
        if (completePack) current.affix = RollCreatureAffix(save, slot);
        if (current.affix) {
            current.legacy = save.rulesVersion < 2;
            if (current.legacy) {
                current.label = std::string(room.name) +
                    (current.affix->id == TESS_CREATURE_FLEET ? " - Super Speed" : " - Extra Large");
                current.affixSeen = true;
            } else if (current.affix->id >= TESS_CREATURE_SECOND_BELL) {
                current.label = std::string(room.name) + " " + current.affix->name;
            } else {
                current.label = std::string(current.affix->name) + " " + room.name;
            }
        }
        for (u8 i = 0; i < current.count; ++i) Prepare(current.members[i], i == 0);
        return;
    }
    ClearSnapshot();
}

Member* Find(const Actor* actor) {
    if (!actor) return nullptr;
    for (u8 i = 0; i < current.count; ++i) {
        if (current.members[i].actor == actor) return &current.members[i];
    }
    return nullptr;
}

struct NativeGearFight {
    s16 scene;
    s16 actor;
    u8 region;
    u8 claim;
};

constexpr NativeGearFight MinibossGear[] = {
    { SCENE_JABU_JABU, ACTOR_EN_BIGOKUTA, TESS_GEAR_WATER, 96 },
    { SCENE_WATER_TEMPLE, ACTOR_EN_TORCH2, TESS_GEAR_WATER, 97 },
    { SCENE_SPIRIT_TEMPLE_BOSS, ACTOR_EN_IK, TESS_GEAR_SPIRIT, 98 },
};

struct NativeDarkLink {};
static ObjectExtension::Register<NativeDarkLink> NativeDarkLinkRegister;

constexpr NativeGearFight BossGear[] = {
    { SCENE_DEKU_TREE_BOSS, ACTOR_BOSS_GOMA, TESS_GEAR_FOREST, 80 },
    { SCENE_DODONGOS_CAVERN_BOSS, ACTOR_BOSS_DODONGO, TESS_GEAR_FIRE, 81 },
    { SCENE_JABU_JABU_BOSS, ACTOR_BOSS_VA, TESS_GEAR_WATER, 82 },
    { SCENE_FOREST_TEMPLE_BOSS, ACTOR_BOSS_GANONDROF, TESS_GEAR_FOREST, 83 },
    { SCENE_FIRE_TEMPLE_BOSS, ACTOR_BOSS_FD2, TESS_GEAR_FIRE, 84 },
    { SCENE_WATER_TEMPLE_BOSS, ACTOR_BOSS_MO, TESS_GEAR_WATER, 85 },
    { SCENE_SPIRIT_TEMPLE_BOSS, ACTOR_BOSS_TW, TESS_GEAR_SPIRIT, 86 },
    { SCENE_SHADOW_TEMPLE_BOSS, ACTOR_BOSS_SST, TESS_GEAR_SHADOW, 87 },
    { SCENE_GANONDORF_BOSS, ACTOR_BOSS_GANON, TESS_GEAR_LIGHT, 88 },
};

bool CanAwardGear(const PlayState* play) {
    return play && gSaveContext.ship.tesseractEnabled && gSaveContext.gameMode == GAMEMODE_NORMAL &&
           !IS_CUTSCENE_LAYER;
}

u8 LootRegion(s16 scene) {
    switch (scene) {
        case SCENE_DEKU_TREE:
        case SCENE_FOREST_TEMPLE:
        case SCENE_KOKIRI_FOREST:
        case SCENE_LOST_WOODS:
        case SCENE_SACRED_FOREST_MEADOW: return TESS_GEAR_FOREST;
        case SCENE_DODONGOS_CAVERN:
        case SCENE_FIRE_TEMPLE:
        case SCENE_DEATH_MOUNTAIN_TRAIL:
        case SCENE_DEATH_MOUNTAIN_CRATER: return TESS_GEAR_FIRE;
        case SCENE_JABU_JABU:
        case SCENE_WATER_TEMPLE:
        case SCENE_ICE_CAVERN:
        case SCENE_ZORAS_RIVER:
        case SCENE_LAKE_HYLIA:
        case SCENE_ZORAS_FOUNTAIN: return TESS_GEAR_WATER;
        case SCENE_SPIRIT_TEMPLE:
        case SCENE_GERUDO_TRAINING_GROUND:
        case SCENE_GERUDO_VALLEY:
        case SCENE_DESERT_COLOSSUS:
        case SCENE_GERUDOS_FORTRESS:
        case SCENE_HAUNTED_WASTELAND: return TESS_GEAR_SPIRIT;
        case SCENE_SHADOW_TEMPLE:
        case SCENE_BOTTOM_OF_THE_WELL:
        case SCENE_GRAVEYARD: return TESS_GEAR_SHADOW;
        default: return TESS_GEAR_LIGHT;
    }
}

bool OrdinarySpecies(s16 actor) {
    switch (actor) {
        case ACTOR_EN_WF: case ACTOR_EN_FIREFLY: case ACTOR_EN_TITE: case ACTOR_EN_DEKUBABA:
        case ACTOR_EN_KAREBABA: case ACTOR_EN_OKUTA: case ACTOR_EN_REEBA: case ACTOR_EN_SKB:
        case ACTOR_EN_BUBBLE: case ACTOR_EN_CROW: case ACTOR_EN_ZF: case ACTOR_EN_DODONGO:
        case ACTOR_EN_AM: case ACTOR_EN_BB: case ACTOR_EN_BW: case ACTOR_EN_RD:
        case ACTOR_EN_VM: case ACTOR_EN_ST: return true;
        default: return false;
    }
}

bool IsNativeMiniboss(const PlayState* play, const Actor* actor) {
    switch (actor->id) {
        case ACTOR_EN_BIGOKUTA:
            // Both native spawns use the authored octopus platform. Actor_Kill leaves the link intact here.
            for (const auto* platform = play->actorCtx.actorLists[ACTORCAT_BG].head; platform;
                 platform = platform->next) {
                if (platform == actor->parent && platform->id == ACTOR_BG_BDAN_OBJECTS && platform->params == 0 &&
                    platform->child == actor && platform->room == actor->room && GetActorListIndex(platform) >= 0) {
                    return true;
                }
            }
            return false;
        case ACTOR_EN_TORCH2:
            return ObjectExtension::GetInstance().Has<NativeDarkLink>(actor);
        case ACTOR_EN_IK:
            // The Nabooru victory path sets the event just before reporting defeat.
            return actor->params == 0 && GetActorListIndex(actor) >= 0 &&
                   Flags_GetEventChkInf(EVENTCHKINF_FINISHED_NABOORU_BATTLE);
        default:
            return false;
    }
}

void AwardEnemyGear(Actor* actor, const Member* member) {
    auto* play = gPlayState;
    if (!CanAwardGear(play)) return;
    for (const auto& fight : MinibossGear) {
        if (play->sceneNum != fight.scene || actor->id != fight.actor) continue;
        if (IsNativeMiniboss(play, actor)) {
            TesseractGear::AwardFight(play, TesseractGear::FightReward::Miniboss, fight.claim, fight.region);
        }
        return;
    }
    const s16 index = GetActorListIndex(actor);
    if (actor->category != ACTORCAT_ENEMY || !OrdinarySpecies(actor->id) || (index < 0 && !member)) return;
    if (actor->room >= 0 && actor->room < 32 && Flags_GetClear(play, actor->room)) return;
    const u16 slot = index >= 0 ? u16(index) : u16(0x8000 + (member - current.members));
    const u32 identity = (u32(play->sceneNum) << 24) | (u32(u8(actor->room)) << 16) | slot;
    TesseractGear::OrdinaryDefeat(play, identity, LootRegion(play->sceneNum));
}

void AwardBossGear(void* ptr) {
    auto* play = gPlayState;
    if (!ptr || !CanAwardGear(play)) return;
    const auto* actor = static_cast<const Actor*>(ptr);
    for (const auto& fight : BossGear) {
        if (play->sceneNum != fight.scene || actor->id != fight.actor) continue;
        TesseractGear::AwardFight(play, TesseractGear::FightReward::Boss, fight.claim, fight.region);
        return;
    }
}

void Defeat(void* ptr) {
    auto* actor = static_cast<Actor*>(ptr);
    if (!actor || !gSaveContext.ship.tesseractEnabled) return;
    auto* member = Find(actor);
    if (member && member->defeated) return;
    const bool namedLead = member == &current.members[0] && current.affix;
    auto& defeated = gSaveContext.ship.tesseract.gear.namedLeadDefeated;
    const u8 bit = 1u << current.slot;
    const bool awardNamed = namedLead && !(defeated & bit) && CanAwardGear(gPlayState);
    if (actor->category == ACTORCAT_ENEMY && (!namedLead || awardNamed)) Tesseract_AwardEncounterXP(2);
    if (awardNamed) {
        defeated |= bit;
        const unsigned bonus = 2 * current.count;
        Tesseract_AwardEncounterXP(bonus);
        std::string message = current.label + " defeated. ";
        if (!current.legacy) message += std::string(current.affix->effect) + ". ";
        Notification::Emit({ .message = message + "Bonus XP +" + std::to_string(bonus) });
    }
    if (member) {
        member->defeated = true;
        if (--current.remaining == 0) ClearSnapshot();
    }
    if (awardNamed) TesseractGear::NamedDefeat(gPlayState, current.slot, current.room->region);
    if (!namedLead) AwardEnemyGear(actor, member);
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::AfterSceneCommands>([](s16) {
        auto* play = gPlayState;
        // Scene commands also run before the initial room has been selected.
        if (!play || !gSaveContext.ship.tesseractEnabled || play->roomCtx.curRoom.num < 0) return;
        const auto key = gSaveContext.ship.tesseract.encounterKey;
        if (key && (key > ARRAY_COUNT(Rooms) || !InRoom(play, Rooms[key - 1]) || !play->numSetupActors)) {
            ClearSnapshot();
        }
    });
    gi->RegisterGameHook<GameInteractor::OnSceneSpawnActors>(SpawnPack);
    gi->RegisterGameHook<GameInteractor::OnActorInit>([](void* ptr) {
        if (auto* m = Find(static_cast<Actor*>(ptr))) Prepare(*m, m == &current.members[0]);
    });
    gi->RegisterGameHook<GameInteractor::OnEnemyDefeat>(Defeat);
    // Filter hooks run after the general defeat hooks that credit XP and recover the party.
    gi->RegisterGameHookForFilter<GameInteractor::OnBossDefeat>([](void*) { return CanAwardGear(gPlayState); },
                                                               AwardBossGear);
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>([](void* ptr) {
        if (current.absorbedFire == ptr) current.absorbedFire = nullptr;
        if (auto* m = Find(static_cast<Actor*>(ptr))) {
            m->actor = nullptr;
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>([] {
        ClearDepartedNamedLeads(gPlayState);
        if (!current.room) return;
        if (!InRoom(gPlayState, *current.room)) {
            ClearSnapshot();
            current = {};
        } else if (current.affixSeen && current.members[0].actor && !current.members[0].defeated) {
            Tesseract_StoryNamedPack(gPlayState, current.members[0].actor, current.affix->id == TESS_CREATURE_FLEET,
                                     current.legacy ? nullptr : current.affix->warning);
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] { current = {}; });
}
static RegisterShipInitFunc init(Register);
}

extern "C" void Tesseract_MarkNativeDarkLink(const PlayState* play, const Actor* illusionRoom, const Actor* darkLink) {
    // Dark Link uses the Player update, which reads the actor's parent field.
    if (CanAwardGear(play) && play->sceneNum == SCENE_WATER_TEMPLE && darkLink && darkLink->id == ACTOR_EN_TORCH2 &&
        illusionRoom && illusionRoom->id == ACTOR_EN_BLKOBJ && darkLink->room == illusionRoom->room &&
        GetActorListIndex(illusionRoom) >= 0) {
        ObjectExtension::GetInstance().Set<NativeDarkLink>(darkLink, NativeDarkLink{});
    }
}

extern "C" f32 Tesseract_ScaleEncounterDamage(const Actor* attacker, const Actor* defender, f32 damage) {
    if (!current.room || damage <= 0.0f || !gSaveContext.ship.tesseractEnabled) return damage;
    if (Find(attacker)) return std::clamp(std::round(damage * current.strength), 1.0f, 255.0f);
    if (Find(defender)) return std::max(1.0f, std::round(damage / (1.0f + (current.strength - 1.0f) * 0.4f)));
    return damage;
}

extern "C" f32 Tesseract_EncounterTravelSpeed(const Actor* actor) {
    const bool fleet = Tesseract_CreatureLegacy(actor) ? current.affix->id == TESS_CREATURE_FLEET
                                                      : Tesseract_CreatureAffix(actor) == TESS_CREATURE_FLEET;
    if (fleet) {
        return std::clamp(actor->speedXZ * 1.30f, -11.0f, 11.0f);
    }
    return actor->speedXZ;
}

extern "C" TesseractCreatureAffix Tesseract_CreatureAffix(const Actor* actor) {
    const auto& lead = current.members[0];
    return actor && actor == lead.actor && lead.prepared && !lead.defeated && current.affix &&
                   gSaveContext.ship.tesseractEnabled && actor->colChkInfo.health
               ? current.affix->id : TESS_CREATURE_ORDINARY;
}

extern "C" bool Tesseract_CreatureLegacy(const Actor* actor) {
    return current.legacy && actor && current.members[0].actor == actor && !current.members[0].defeated;
}

extern "C" void Tesseract_CreatureTell(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_ORDINARY && InRoom(play, *current.room)) {
        current.affixSeen = true;
    }
}

namespace {
Vec3f Along(Vec3f point, s16 yaw, float distance) {
    point.x += Math_SinS(yaw) * distance;
    point.z += Math_CosS(yaw) * distance;
    return point;
}

bool ClearLine(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

bool SafeFloor(PlayState* play, Vec3f& point) {
    Vec3f above = point;
    above.y += 22.0f;
    CollisionPoly* poly = nullptr;
    s32 bg;
    const auto floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &above);
    if (!poly || std::fabs(floor - point.y) > 20.0f) return false;
    const auto type = SurfaceType_GetFloorType(&play->colCtx, poly, bg);
    if (type == FLOOR_TYPE_2 || type == FLOOR_TYPE_3 || type == FLOOR_TYPE_9) return false;
    point.y = floor;
    return true;
}

void Mark(PlayState* play, Vec3f point, Color_RGBA8 color) {
    Vec3f still{};
    Color_RGBA8 edge{ u8(color.r / 2), u8(color.g / 2), u8(color.b / 2), 255 };
    EffectSsKiraKira_SpawnSmall(play, &point, &still, &still, &color, &edge);
}

constexpr u32 ArmorBreakImpact = DMG_EXPLOSIVE | DMG_HAMMER;
constexpr u32 FireDamage = DMG_ARROW_FIRE | DMG_MAGIC_FIRE;
constexpr u32 IceDamage = DMG_ARROW_ICE | DMG_MAGIC_ICE;
constexpr u32 LightDamage = DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT;

void DefenseSparks(PlayState* play, Actor* actor, Color_RGBA8 color) {
    auto center = actor->focus.pos;
    center.y += 6.0f;
    const s16 rotation = static_cast<s16>(play->gameplayFrames * 0x1200u);
    for (int i = 0; i < 3; ++i) {
        const s16 angle = static_cast<s16>(rotation + i * 0x5555);
        Mark(play, Along(center, angle, 20.0f), color);
    }
}

void Fragment(PlayState* play, Vec3f point, Vec3f velocity, s16 scale) {
    Vec3f still{};
    EffectSsHahen_Spawn(play, &point, &velocity, &still, 0, scale, -1, 10, nullptr);
}

s16 OpenRadius(PlayState* play, const Vec3f& point, s16 radius) {
    for (int direction = 0; direction < 8 && radius >= 16; ++direction) {
        const s16 yaw = direction * 0x2000;
        while (radius >= 16 && !Tesseract_CreatureLane(play, &point, yaw, radius)) radius -= 8;
    }
    return radius;
}

ColliderCylinderInit HazardHitbox = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_ENEMY, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_DEKU_STICK, 0, 4 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 12, 18, 0, { 0, 0, 0 } }
};

bool StartHazard(PlayState* play, Actor* actor, CreatureHazard& hazard, Vec3f point, s16 yaw, s16 life) {
    if (hazard.ticks || hazard.registered) return false;
    hazard = {};
    hazard.point = point;
    hazard.yaw = yaw;
    hazard.ticks = life;
    Collider_InitCylinder(play, &hazard.collider);
    Collider_SetCylinder(play, &hazard.collider, actor, &HazardHitbox);
    return true;
}

void Strike(PlayState* play, CreatureHazard& hazard, s16 radius, s16 height, u8 damage) {
    auto& collider = hazard.collider;
    const auto& p = hazard.point;
    collider.dim.pos = { s16(p.x), s16(p.y), s16(p.z) };
    collider.dim.radius = radius;
    collider.dim.height = height;
    collider.info.toucher.damage = damage;
    CollisionCheck_SetAT(play, &play->colChkCtx, &collider.base);
    hazard.registered = true;
}

bool Advance(PlayState* play, CreatureHazard& hazard, float step) {
    const auto next = Along(hazard.point, hazard.yaw, step);
    auto a = hazard.point;
    auto b = next;
    a.y += 10.0f;
    b.y += 10.0f;
    if (!ClearLine(play, a, b)) return false;
    hazard.point = next;
    return true;
}

void FloorTell(PlayState* play, Actor* actor, Vec3f point, float radius) {
    Actor_SpawnFloorDustRing(play, actor, &point, radius, 7, 1.8f, 140, 12, false);
}
}

extern "C" bool Tesseract_CreatureFlightLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance) {
    return current.room && InRoom(play, *current.room) && ClearLine(play, *origin, Along(*origin, yaw, distance));
}

extern "C" void Tesseract_ModifyCreatureDamage(PlayState* play, Actor* actor, const ColliderInfo* hit, bool tailOnly) {
    const auto affix = Tesseract_CreatureAffix(actor);
    if (affix < TESS_CREATURE_IRONHIDE || affix > TESS_CREATURE_EXPOSED || !InRoom(play, *current.room) ||
        !hit->acHitInfo) {
        return;
    }
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    auto* attack = hit->acHit;
    auto* source = attack ? attack->actor : nullptr;
    const u32 element = flags & (FireDamage | IceDamage | LightDamage);
    int damage = actor->colChkInfo.damage;
    switch (affix) {
        case TESS_CREATURE_IRONHIDE:
            if (!current.ironhideBroken && (flags & ArmorBreakImpact)) {
                current.ironhideBroken = true;
                DefenseSparks(play, actor, { 255, 191, 110, 255 });
                Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
            }
            if (!current.ironhideBroken && damage > 0 &&
                (flags & (DMG_DEKU_STICK | DMG_SLASH | DMG_ARROW_NORMAL | DMG_SLINGSHOT))) {
                damage = std::max(1, damage / 2);
            }
            break;
        case TESS_CREATURE_GLASSBACK: {
            s16 incomingYaw = source ? Actor_WorldYawTowardActor(actor, source) : actor->yawTowardsPlayer;
            if (source && source->id == ACTOR_EN_ARROW) {
                incomingYaw = static_cast<s16>(source->world.rot.y + 0x8000);
            }
            const int angle = std::abs(static_cast<int>(static_cast<s16>(incomingYaw - actor->shape.rot.y)));
            if (tailOnly || angle > 19000) damage *= 5;
            else if (damage > 0 && angle <= 0x3000) damage = std::max(1, damage / 2);
            break;
        }
        case TESS_CREATURE_HIDEBOUND: {
            const auto* player = GET_PLAYER(play);
            const bool thrust = source == &player->actor && player->meleeWeaponAnimation >= PLAYER_MWA_STAB_1H &&
                                player->meleeWeaponAnimation <= PLAYER_MWA_STAB_COMBO_2H;
            if (damage > 0 && (flags & DMG_SWORD) && !thrust) damage = std::max(1, damage / 2);
            break;
        }
        case TESS_CREATURE_PRISMATIC:
            if (flags & (ArmorBreakImpact | DMG_DEKU_NUT | DMG_BOOMERANG | DMG_HOOKSHOT)) {
                current.prismaticElement = 0;
            } else if (damage > 0 && element) {
                const u32 family = (element & FireDamage) ? FireDamage : (element & IceDamage) ? IceDamage : LightDamage;
                if (current.prismaticElement == family) {
                    damage = std::max(1, damage / 2);
                } else {
                    current.prismaticElement = family;
                    const Color_RGBA8 color = family == FireDamage ? Color_RGBA8{ 255, 133, 88, 255 }
                                             : family == IceDamage ? Color_RGBA8{ 119, 209, 255, 255 }
                                                                   : Color_RGBA8{ 255, 239, 153, 255 };
                    DefenseSparks(play, actor, color);
                }
            }
            break;
        case TESS_CREATURE_EXPOSED:
            if (damage > 0) {
                if (!current.exposedArmored) damage += std::max(1, damage / 2);
                else if (flags & (DMG_SWORD | DMG_DEKU_STICK | DMG_SLINGSHOT | DMG_ARROW_NORMAL | DMG_HAMMER |
                                  DMG_EXPLOSIVE | DMG_HOOKSHOT | DMG_BOOMERANG)) {
                    damage = std::max(1, damage / 2);
                }
            }
            break;
        default:
            break;
    }
    actor->colChkInfo.damage = static_cast<u8>(std::clamp(damage, 0, 255));
}

extern "C" bool Tesseract_CreatureDefenseContact(PlayState* play, Collider* attack, ColliderInfo* attackInfo,
                                                Collider* receiver, ColliderInfo* receiverInfo) {
    auto* actor = receiver->actor;
    const auto affix = Tesseract_CreatureAffix(actor);
    if ((affix != TESS_CREATURE_PLATED && affix != TESS_CREATURE_WARDED) || !InRoom(play, *current.room)) {
        return false;
    }
    const u32 flags = attackInfo->toucher.dmgFlags;
    const bool damaging = !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
                          !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE);
    const bool sameContact = current.blockedAttack == attack && current.blockedFrame == play->gameplayFrames;
    if (affix == TESS_CREATURE_PLATED) {
        auto* wolf = reinterpret_cast<EnWf*>(actor);
        if (receiver != &wolf->colliderSpheres.base) {
            // The registered guard precedes its body. Keep the same deflected hit out of both hurtboxes.
            return sameContact;
        }
        current.blockedAttack = attack;
        current.blockedFrame = play->gameplayFrames;
        if (flags & TESS_CREATURE_LIGHT_PROJECTILE) {
            // Consume the plate in collision order so a second projectile in this tick can reach the body.
            for (auto& part : wolf->colliderSpheresElements) part.info.bumper.dmgFlags &= ~TESS_CREATURE_LIGHT_PROJECTILE;
        }
        return false;
    }

    if (!(flags & (FireDamage | IceDamage | LightDamage)) || !damaging) {
        return false;
    }
    const auto* source = attack->actor;
    // A second hurtbox can report the same hit. Din's Fire can also overlap the ward over many ticks.
    if (sameContact || (source && source == current.absorbedFire)) {
        return true;
    }
    if (!current.wardReady) return false;
    current.wardReady = false;
    current.wardCooldown = 110;
    current.blockedAttack = attack;
    current.blockedFrame = play->gameplayFrames;
    if (source && source->id == ACTOR_MAGIC_FIRE) current.absorbedFire = source;
    if (source && source->id == ACTOR_EN_ARROW) {
        // Let the native arrow rebound without attaching the warded actor or crediting a landed attack.
        attack->atFlags |= AT_HIT | AT_BOUNCED;
        attack->at = actor;
        attackInfo->atHit = receiver;
        attackInfo->atHitInfo = receiverInfo;
        attackInfo->toucherFlags |= TOUCH_HIT;
    }
    DefenseSparks(play, actor, { 205, 242, 255, 255 });
    Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
    return true;
}

extern "C" void Tesseract_CreatureWardUpdate(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_WARDED || !InRoom(play, *current.room)) return;
    if (current.wardCooldown > 0 && --current.wardCooldown > 0) return;
    const Color_RGBA8 blue{ 117, 206, 255, 255 };
    if (!current.wardReady) {
        current.wardReady = true;
        DefenseSparks(play, actor, blue);
        Audio_PlayActorSound2(actor, NA_SE_EN_LIGHT_ARROW_HIT);
    } else if (play->gameplayFrames % 12 == 0) {
        DefenseSparks(play, actor, blue);
    }
}

extern "C" void Tesseract_CreatureArmorOnContact(PlayState* play, Actor* actor, const Collider* attack) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_EXPOSED || !InRoom(play, *current.room) ||
        current.exposedArmored || (attack->atFlags & (AT_HIT | AT_BOUNCED)) != AT_HIT || !attack->at) {
        return;
    }
    current.exposedArmored = true;
    DefenseSparks(play, actor, { 255, 205, 105, 255 });
    Audio_PlayActorSound2(actor, NA_SE_IT_SHIELD_BOUND);
}

extern "C" bool Tesseract_CreaturePackNearby(PlayState* play, Actor* actor) {
    if (Tesseract_CreatureAffix(actor) != TESS_CREATURE_STEADFAST || !InRoom(play, *current.room)) return false;
    for (u8 i = 1; i < current.count; ++i) {
        const auto& member = current.members[i];
        auto* ally = member.actor;
        if (ally && member.prepared && !member.defeated && ally->update && ally->colChkInfo.health &&
            (ally->flags & ACTOR_FLAG_ATTENTION_ENABLED) && ally->room == actor->room &&
            std::fabs(ally->world.pos.y - actor->world.pos.y) < 40.0f &&
            Actor_WorldDistXZToActor(actor, ally) < 110.0f && ClearLine(play, actor->focus.pos, ally->focus.pos)) {
            return true;
        }
    }
    return false;
}

extern "C" bool Tesseract_CreatureLane(PlayState* play, const Vec3f* origin, s16 yaw, f32 distance) {
    if (!current.room || !InRoom(play, *current.room)) return false;
    Vec3f start = *origin;
    start.y += 20;
    auto end = Along(start, yaw, distance);
    if (!ClearLine(play, start, end)) return false;
    for (float step = 0; step < distance; step += 15.0f) {
        auto point = Along(*origin, yaw, step);
        if (!SafeFloor(play, point)) return false;
    }
    end.y -= 20;
    return SafeFloor(play, end);
}

extern "C" bool Tesseract_CreatureSwingClear(PlayState* play, const Actor* actor, const Sphere16* sphere) {
    if (!current.room || actor->room != current.room->room || !InRoom(play, *current.room) ||
        !(actor->bgCheckFlags & BGCHECKFLAG_GROUND)) return false;
    Vec3f center{ static_cast<float>(sphere->center.x), static_cast<float>(sphere->center.y),
                        static_cast<float>(sphere->center.z) };
    Vec3f origin = actor->world.pos;
    if (!SafeFloor(play, origin)) return false;
    origin.y += 22.0f;
    const s16 yaw = Math_Vec3f_Yaw(&origin, &center);
    for (const Vec3f edge : { Along(center, yaw, sphere->radius), Along(center, yaw - 0x4000, sphere->radius),
                            Along(center, yaw + 0x4000, sphere->radius) }) {
        if (!ClearLine(play, origin, edge)) return false;
        for (float fraction = 0.25f; fraction <= 1.0f; fraction += 0.25f) {
            Vec3f floor{ origin.x + (edge.x - origin.x) * fraction, actor->world.pos.y,
                         origin.z + (edge.z - origin.z) * fraction };
            if (!SafeFloor(play, floor)) return false;
        }
    }
    return true;
}

extern "C" void Tesseract_CreatureProjectileImpact(PlayState* play, const Vec3f* impact, const Actor* target) {
    Actor* lead = current.members[0].actor;
    Vec3f point = *impact;
    if (Tesseract_CreatureAffix(lead) != TESS_CREATURE_SKITTERING || !InRoom(play, *current.room) || lead == target ||
        std::fabs(point.y - lead->world.pos.y) > 55 || Math_Vec3f_DistXZ(&point, &lead->world.pos) > 100) return;
    current.projectileImpact = point;
    current.projectileFrame = play->gameplayFrames;
    current.projectilePending = true;
}

extern "C" bool Tesseract_CreatureSkitter(PlayState* play, const Actor* actor, s16* yaw) {
    if (!current.projectilePending) return false;
    current.projectilePending = false;
    if (play->gameplayFrames - current.projectileFrame > 5) return false;
    Vec3f position = actor->world.pos;
    const s16 fromImpact = Math_Vec3f_Yaw(&current.projectileImpact, &position);
    const s16 left = actor->yawTowardsPlayer - 0x4000;
    const s16 right = actor->yawTowardsPlayer + 0x4000;
    const s16 first = Math_CosS(left - fromImpact) > 0 ? left : right;
    for (const s16 side : { first, static_cast<s16>(first + 0x8000) }) {
        if (Tesseract_CreatureLane(play, &actor->world.pos, side, 48)) {
            *yaw = side;
            return true;
        }
    }
    return false;
}

extern "C" void Tesseract_CreatureHazard(PlayState* play, Actor* actor, s16 yaw) {
    const auto id = Tesseract_CreatureAffix(actor);
    if ((id < TESS_CREATURE_SECOND_BELL && id != TESS_CREATURE_BRISTLING) || !InRoom(play, *current.room)) return;
    auto point = actor->world.pos;
    if (!SafeFloor(play, point)) return;
    auto& hazards = current.hazards;
    switch (id) {
        case TESS_CREATURE_BRISTLING: {
            const s16 radius = OpenRadius(play, point, 29);
            if (radius >= 21 && StartHazard(play, actor, hazards[0], point, yaw, 7)) hazards[0].radiusLimit = radius;
            break;
        }
        case TESS_CREATURE_SECOND_BELL:
            if (!hazards[0].ticks && !hazards[0].registered) {
                const s16 radius = OpenRadius(play, point, 72);
                if (radius >= 24 && StartHazard(play, actor, hazards[0], point, yaw, 13)) {
                    hazards[0].radiusLimit = radius;
                }
            }
            break;
        case TESS_CREATURE_BROKEN_TEETH:
            for (int i = 0; i < 3; ++i) {
                const s16 angle = yaw + (i - 1) * 0x1100;
                if (Tesseract_CreatureLane(play, &point, angle, 66)) {
                    point.y += 11;
                    StartHazard(play, actor, hazards[i], point, angle, 13);
                    point.y -= 11;
                }
            }
            break;
        case TESS_CREATURE_LONG_SHADOW: {
            const auto left = Along(point, yaw - 0x4000, 16);
            const auto right = Along(point, yaw + 0x4000, 16);
            if (Tesseract_CreatureLane(play, &point, yaw, 110) && Tesseract_CreatureLane(play, &left, yaw, 110) &&
                Tesseract_CreatureLane(play, &right, yaw, 110)) {
                StartHazard(play, actor, hazards[0], point, yaw, 65);
            }
            break;
        }
        case TESS_CREATURE_SPLINTERS:
            if (Tesseract_CreatureLane(play, &point, yaw, 54)) {
                StartHazard(play, actor, hazards[0], Along(point, yaw, 34), yaw, 26);
            }
            break;
        case TESS_CREATURE_BRIAR_PATCH: {
            const s16 radius = OpenRadius(play, point, 27);
            if (radius >= 19 && StartHazard(play, actor, hazards[0], point, yaw, 58)) {
                hazards[0].radiusLimit = radius;
            }
            break;
        }
        case TESS_CREATURE_OPEN_GRATE:
            if (StartHazard(play, actor, hazards[0], point, yaw, 19)) {
                hazards[0].radiusLimit = OpenRadius(play, point, 44);
            }
            break;
        case TESS_CREATURE_STONE_RAIN:
            for (int i = 0; i < 3; ++i) {
                const s16 angle = yaw + i * 0x5555;
                if (!Tesseract_CreatureLane(play, &point, angle, 37)) continue;
                auto strike = Along(point, angle, 30);
                if (SafeFloor(play, strike) && OpenRadius(play, strike, 18) >= 16) {
                    StartHazard(play, actor, hazards[i], strike, angle, 24);
                }
            }
            break;
        case TESS_CREATURE_RETURNING_SPARKS:
            if (Tesseract_CreatureFlightLane(play, &actor->focus.pos, yaw, 50)) {
                point.y += 22;
                StartHazard(play, actor, hazards[0], point, yaw, 19);
            }
            break;
        case TESS_CREATURE_CRACKED_FLOOR:
            if (Tesseract_CreatureLane(play, &point, yaw, 64)) {
                point = Along(point, yaw, 60);
                if (SafeFloor(play, point)) {
                    const s16 radius = OpenRadius(play, point, 27);
                    if (radius >= 19 && StartHazard(play, actor, hazards[0], point, yaw, 12)) {
                        hazards[0].radiusLimit = radius;
                    }
                }
            }
            break;
        default:
            break;
    }
}

extern "C" void Tesseract_UpdateCreatureHazards(PlayState* play, Actor* actor) {
    const auto id = Tesseract_CreatureAffix(actor);
    if ((id < TESS_CREATURE_SECOND_BELL && id != TESS_CREATURE_BRISTLING) || !InRoom(play, *current.room)) return;
    if (id == TESS_CREATURE_BRISTLING && reinterpret_cast<EnWf*>(actor)->action != WOLFOS_ACTION_AFFIX) {
        current.hazards[0] = {};
        return;
    }
    for (auto& hazard : current.hazards) {
        if (!hazard.ticks && !hazard.registered) continue;
        const auto flags = hazard.registered ? hazard.collider.base.atFlags : 0;
        hazard.registered = false;
        if (flags & (AT_HIT | AT_BOUNCED)) {
            if (id == TESS_CREATURE_SECOND_BELL && !hazard.returning && (flags & AT_BOUNCED) &&
                hazard.collider.base.at == &GET_PLAYER(play)->actor) {
                hazard.ticks = 29;
                hazard.elapsed = -16;
                hazard.returning = true;
                Audio_PlayActorSound2(actor, NA_SE_EN_WOLFOS_CRY);
            } else {
                hazard.ticks = 0;
                continue;
            }
        }
        if (!hazard.ticks) continue;
        const int elapsed = hazard.elapsed++;
        --hazard.ticks;
        auto point = hazard.point;
        switch (id) {
            case TESS_CREATURE_BRISTLING:
                if (elapsed == 0) DefenseSparks(play, actor, { 250, 190, 93, 255 });
                Strike(play, hazard, hazard.radiusLimit, 31, 2);
                break;
            case TESS_CREATURE_SECOND_BELL: {
                if (elapsed < 0) {
                    if (elapsed % 5 == 0) Mark(play, Along(point, elapsed * 0x1000, 24), { 255, 205, 100, 255 });
                    break;
                }
                const s16 radius = std::min<s16>(hazard.radiusLimit, 20 + 5 * elapsed);
                if (elapsed % 3 == 0) FloorTell(play, actor, point, radius);
                Strike(play, hazard, radius, 23, 3);
                break;
            }
            case TESS_CREATURE_BROKEN_TEETH:
                if (!Advance(play, hazard, 6.0f)) hazard.ticks = 0;
                else {
                    if (elapsed == 0) reinterpret_cast<EnWf*>(actor)->affixLowHealth = true;
                    if (elapsed == 0 || elapsed == 5) {
                        Fragment(play, hazard.point,
                                 { 6.0f * Math_SinS(hazard.yaw), -1.4f, 6.0f * Math_CosS(hazard.yaw) }, 11);
                    }
                    Mark(play, hazard.point, { 255, 219, 165, 255 });
                    Strike(play, hazard, 10, 18, 2);
                }
                break;
            case TESS_CREATURE_LONG_SHADOW:
                if (elapsed % 9 == 0) {
                    for (int i = 0; i <= 5; ++i) {
                        auto edge = Along(point, hazard.yaw, 22.0f * i);
                        edge.y += 3;
                        Mark(play, Along(edge, hazard.yaw - 0x4000, 15), { 146, 83, 221, 255 });
                        Mark(play, Along(edge, hazard.yaw + 0x4000, 15), { 146, 83, 221, 255 });
                    }
                }
                break;
            case TESS_CREATURE_SPLINTERS:
                if (elapsed < 5 && !Advance(play, hazard, 3.0f)) hazard.ticks = 0;
                else {
                    if (elapsed % 3 == 0) {
                        point.y += 9;
                        Mark(play, point, { 242, 165, 87, 255 });
                        Mark(play, Along(point, elapsed * 0x1600, 12), { 242, 165, 87, 255 });
                    }
                    if (elapsed >= 4) Strike(play, hazard, 17, 18, 2);
                }
                break;
            case TESS_CREATURE_BRIAR_PATCH:
                if (elapsed % 7 == 0) {
                    point.y += 7;
                    for (int i = 0; i < 5; ++i) {
                        const s16 angle = static_cast<s16>(i * 0x3333 + elapsed * 0x180);
                        Mark(play, Along(point, angle, hazard.radiusLimit - 4.0f),
                             { 131, 215, 68, 255 });
                    }
                }
                break;
            case TESS_CREATURE_OPEN_GRATE: {
                if (elapsed % 4 == 0) FloorTell(play, actor, point, 22.0f + elapsed);
                auto* player = GET_PLAYER(play);
                auto& feet = player->actor.world.pos;
                const float radius = std::min<float>(hazard.radiusLimit, 20 + 1.25f * elapsed);
                if (elapsed >= 5 && std::fabs(feet.y - point.y) < 24 &&
                    (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && !Player_InCsMode(play) &&
                    Math_Vec3f_DistXZ(&point, &feet) < radius) {
                    Actor_SetPlayerKnockbackSmallNoDamage(play, actor, 3.0f, hazard.yaw, 7.5f);
                    hazard.ticks = 0;
                }
                point.y += 5 + elapsed * 2;
                if (elapsed % 3 == 0) Mark(play, point, { 204, 244, 255, 255 });
                break;
            }
            case TESS_CREATURE_STONE_RAIN:
                if (elapsed % 6 == 0) FloorTell(play, actor, point, 17);
                if (elapsed >= 7 && elapsed < 18) {
                    point.y += (18 - elapsed) * 6;
                    if (elapsed == 13) Fragment(play, point, { 0, -6, 0 }, 25);
                    else if (elapsed % 2) Mark(play, point, { 224, 193, 156, 255 });
                }
                if (elapsed >= 18) Strike(play, hazard, 17, 28, 4);
                break;
            case TESS_CREATURE_RETURNING_SPARKS: {
                const bool advanced = Advance(play, hazard, 7.0f);
                if (!advanced || (!hazard.returning && !hazard.ticks)) {
                    if (hazard.returning) {
                        hazard.ticks = 0;
                        break;
                    }
                    hazard.returning = true;
                    hazard.yaw += 0x8000;
                    hazard.ticks = static_cast<s16>(elapsed + (advanced ? 1 : 0));
                }
                Mark(play, hazard.point, hazard.returning ? Color_RGBA8{ 255, 165, 100, 255 }
                                                        : Color_RGBA8{ 116, 220, 255, 255 });
                if (advanced || hazard.ticks) Strike(play, hazard, 11, 19, 3);
                break;
            }
            case TESS_CREATURE_CRACKED_FLOOR:
                if (elapsed % 3 == 0)
                    FloorTell(play, actor, point, std::min<float>(hazard.radiusLimit, 9.0f + 2.0f * elapsed));
                if (elapsed >= 3) Strike(play, hazard, std::min<s16>(hazard.radiusLimit, 15 + elapsed), 13, 4);
                break;
            default:
                break;
        }
    }
}

extern "C" f32 Tesseract_CreatureTerrainSpeed(PlayState* play, const Actor* fighter) {
    const auto id = Tesseract_CreatureAffix(current.members[0].actor);
    const auto& hazard = current.hazards[0];
    if (!hazard.ticks || hazard.elapsed < 4 ||
        (id != TESS_CREATURE_LONG_SHADOW && id != TESS_CREATURE_BRIAR_PATCH) ||
        !InRoom(play, *current.room) || std::fabs(fighter->world.pos.y - hazard.point.y) > 16.0f) return 1.0f;
    const float x = fighter->world.pos.x - hazard.point.x;
    const float z = fighter->world.pos.z - hazard.point.z;
    if (id == TESS_CREATURE_BRIAR_PATCH) {
        return x * x + z * z < hazard.radiusLimit * hazard.radiusLimit ? 0.20f : 1.0f;
    }
    const float sinYaw = Math_SinS(hazard.yaw);
    const float cosYaw = Math_CosS(hazard.yaw);
    const float forward = x * sinYaw + z * cosYaw;
    const float across = x * cosYaw - z * sinYaw;
    return forward > 0 && forward < 110 && std::fabs(across) < 16 ? 0.52f : 1.0f;
}
