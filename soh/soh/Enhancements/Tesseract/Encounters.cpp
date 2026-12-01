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

struct PackRoom {
    s16 scene;
    s8 room;
    s16 species;
    s16 params;
    s8 originals[NativePackSize]; // Source room actor-list indices, in lead order.
    Vec3f additions[2 * NativePackSize]; // The first pair is used before recruitment.
    u8 region;
    const char* name;
    s8 adultOriginals[NativePackSize] = { -1, -1 };
};

const PackRoom Rooms[] = {
    { SCENE_FOREST_TEMPLE, 0, ACTOR_EN_WF, static_cast<s16>(0xFF00), { 0, 1 },
      { { -23, 309, 361 }, { 249, 309, 407 }, { -35, 309, 510 }, { 267, 309, 496 } }, TESS_GEAR_FOREST,
      "Bramble" },
    { SCENE_FIRE_TEMPLE, 0, ACTOR_EN_FIREFLY, 0, { 0, 4 },
      { { -105, 360, 12 }, { 105, 373, 12 }, { -78, 344, -84 }, { 78, 354, -84 } },
      TESS_GEAR_FIRE, "Cinderwing" },
    // Lower Trail bend and slope. Leave the other red Tektites in their authored positions.
    { SCENE_DEATH_MOUNTAIN_TRAIL, 0, ACTOR_EN_TITE, TEKTITE_RED, { 9, 11 },
      { { -2050, 264, 1840 }, { -2040, 322, 1370 }, { -1930, 262, 2000 }, { -1890, 332, 1290 } },
      TESS_GEAR_REGION_COUNT, nullptr, { 7, 6 } },
};

enum Affix { Ordinary, SuperSpeed, ExtraLarge };
struct Member {
    Actor* actor = nullptr;
    bool prepared = false;
    bool defeated = false;
};
struct Encounter {
    const PackRoom* room = nullptr;
    Member members[3 * NativePackSize]{};
    u8 count = 0;
    u8 remaining = 0;
    u8 slot = 0;
    Affix affix = Ordinary;
    std::string label;
    float strength = 1.0f;
} current;

// A distinct RNG stream from item placement and equipment rolls. Room keys stay fixed across visits.
unsigned RoomRoll(u32 seed, u32 cycle, u16 version, unsigned slot, unsigned stream) {
    std::minstd_rand rng(seed + 4099u * cycle + 131u * version + 65537u * (slot + 1u) + 31337u * stream);
    rng.discard(1);
    return rng() % 100;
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
    if (!lead || current.affix == Ordinary) return;
    NameTag_RegisterForActorWithOptions(actor, current.label.c_str(), { "TesseractPack", 58, { 255, 213, 115, 255 }, false });
    if (current.affix != ExtraLarge) return;
    constexpr float size = 1.25f;
    actor->scale.x *= size;
    actor->scale.y *= size;
    actor->scale.z *= size;
    if (actor->id == ACTOR_EN_WF) {
        auto* wolf = reinterpret_cast<EnWf*>(actor);
        for (auto* collider : { &wolf->colliderCylinderBody, &wolf->colliderCylinderTail }) {
            collider->dim.radius = static_cast<s16>(collider->dim.radius * size);
            collider->dim.height = static_cast<s16>(collider->dim.height * size);
        }
        for (auto& limb : wolf->colliderSpheresElements) limb.dim.scale *= size;
    } else {
        auto* bat = reinterpret_cast<EnFirefly*>(actor);
        auto& sphere = bat->collider.elements[0].dim.worldSphere;
        sphere.radius = static_cast<s16>(sphere.radius * size);
    }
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
        auto& save = gSaveContext.ship.tesseract;
        const unsigned roll = RoomRoll(save.seed, save.cycle, save.rulesVersion, slot, 1);
        if (completePack && roll < 10) {
            current.affix = roll < 5 ? SuperSpeed : ExtraLarge;
            current.label = std::string(room.name) + (current.affix == SuperSpeed ? " - Super Speed" : " - Extra Large");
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
    const bool namedLead = member == &current.members[0] && current.affix != Ordinary;
    auto& defeated = gSaveContext.ship.tesseract.gear.namedLeadDefeated;
    const u8 bit = 1u << current.slot;
    const bool awardNamed = namedLead && !(defeated & bit) && CanAwardGear(gPlayState);
    if (actor->category == ACTORCAT_ENEMY && (!namedLead || awardNamed)) Tesseract_AwardEncounterXP(2);
    if (awardNamed) {
        defeated |= bit;
        const unsigned bonus = 2 * current.count;
        Tesseract_AwardEncounterXP(bonus);
        Notification::Emit({ .message = current.label + " defeated. Bonus XP +" + std::to_string(bonus) });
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
        } else if (current.affix != Ordinary && current.members[0].actor && !current.members[0].defeated) {
            Tesseract_StoryNamedPack(gPlayState, current.members[0].actor, current.affix == SuperSpeed);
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
    if (current.affix == SuperSpeed && current.members[0].actor == actor && !current.members[0].defeated) {
        return std::clamp(actor->speedXZ * 1.30f, -11.0f, 11.0f);
    }
    return actor->speedXZ;
}
