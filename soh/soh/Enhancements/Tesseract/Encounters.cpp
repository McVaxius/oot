#include "Encounters.h"
#include "Campaign.h"
#include "Gear.h"
#include "Progression.h"
#include "Story.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ObjectExtension/ActorListIndex.h"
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
    bool completePack = false;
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

bool HasCombatRecruit() {
    for (u8 id = TESS_RECRUIT_RAURU; id < TESS_RECRUIT_COUNT; ++id) {
        if (Tesseract_HasRecruit(id)) return true;
    }
    return false;
}

void SpawnPack() {
    PlayState* play = gPlayState;
    if (!play || !gSaveContext.ship.tesseractEnabled) return;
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
        current.completePack = current.count == NativePackSize + added;
        current.remaining = current.count;
        Snapshot(slot);
        auto& save = gSaveContext.ship.tesseract;
        const unsigned roll = RoomRoll(save.seed, save.cycle, save.rulesVersion, slot, 1);
        if (current.completePack && roll < 10) {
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

void Defeat(void* ptr) {
    auto* actor = static_cast<Actor*>(ptr);
    if (!actor || !gSaveContext.ship.tesseractEnabled) return;
    auto* member = Find(actor);
    if (member && member->defeated) return;
    if (actor->category == ACTORCAT_ENEMY) Tesseract_AwardEncounterXP(2);
    if (!member) return;
    member->defeated = true;
    if (--current.remaining != 0) return;
    auto& save = gSaveContext.ship.tesseract;
    const u32 bit = 1u << current.slot;
    const bool award = current.completePack && !(save.namedClaims & bit);
    if (award) {
        save.namedClaims |= bit;
        if (current.affix != Ordinary) {
            const unsigned bonus = 2 * current.count;
            Tesseract_AwardEncounterXP(bonus);
            Notification::Emit({ .message = current.label + " defeated. Bonus XP +" + std::to_string(bonus) });
        }
    }
    ClearSnapshot();
    if (award) Tesseract_AwardGear(gPlayState, 64 + current.slot, current.room->region, current.affix != Ordinary);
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
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>([](void* ptr) {
        if (auto* m = Find(static_cast<Actor*>(ptr))) {
            if (!m->defeated) current.completePack = false;
            m->actor = nullptr;
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>([] {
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
