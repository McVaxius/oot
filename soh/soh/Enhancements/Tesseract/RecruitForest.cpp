#include "Story.h"
#include "Campaign.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ShipInit.hpp"
#include <cmath>

extern "C" {
#include "global.h"
#include "objects/object_horse_normal/object_horse_normal.h"
#include "overlays/actors/ovl_En_Horse/z_en_horse.h"
extern PlayState* gPlayState;
}

namespace {
constexpr u8 Mido = TESS_RECRUIT_MIDO;
constexpr u8 Fado = TESS_RECRUIT_FADO;
constexpr u8 Brother = TESS_RECRUIT_KNOW_IT_ALL_BROTHER;
constexpr u8 Malon = TESS_RECRUIT_MALON;
constexpr u8 Talon = TESS_RECRUIT_TALON;
constexpr u8 Ingo = TESS_RECRUIT_INGO;
constexpr u8 Epona = TESS_RECRUIT_EPONA;
constexpr u8 Joined = TESS_RECRUIT_QUEST_COMPLETE;
constexpr char PracticeTag[] = "TesseractKokiriLesson";
constexpr Vec3f Paddock = { 150, 0, -1880 };
constexpr Vec3f FirstHorse = { 1100, 0, -2070 };
constexpr Vec3f SecondHorse = { -1100, 0, -1900 };

struct Patrol {
    u8 recruit;
    u8 step = 0;
    u8 victories = 0;
    Actor* opponents[2]{};
};
Patrol gatePatrol{ Mido };
Patrol horsePatrol{ Malon };
Patrol cratePatrol{ Talon };
Patrol* const Patrols[]{ &gatePatrol, &horsePatrol, &cratePatrol };
struct Lesson {
    u8 clock;
    u8 shieldTicks;
    bool dodging;
    Vec3f mark;
} lesson;
struct Lap {
    u8 checkpoint;
    u16 ticks;
} lap;
struct RanchHorse {
    Actor actor;
    Skin skin;
    bool moving;
    bool following;
    u8 alarm;
};
s16 horseId = -1;
RanchHorse* stray;
Actor* courseMount;
bool steppedAway;
bool heardCall;

bool RanchAvailable(PlayState* play) {
    // The native obstacle race keeps its results flag set after returning to the normal ranch.
    return play && play->sceneNum == SCENE_LON_LON_RANCH && LINK_IS_ADULT &&
           Flags_GetEventChkInf(EVENTCHKINF_EPONA_OBTAINED) &&
           GET_EVENTINF_HORSES_STATE() == EVENTINF_HORSES_STATE_0 && !GET_EVENTINF(EVENTINF_HORSES_0A);
}

bool Near(const Vec3f& a, const Vec3f& b, float radius) {
    const float dx = a.x - b.x;
    const float dz = a.z - b.z;
    return dx * dx + dz * dz < radius * radius && std::abs(a.y - b.y) < 100.0f;
}

void Board(PlayState* play, u8 recruit, u8 step, Vec3f position, const char* text, bool progress = true) {
    if (Near(GET_PLAYER(play)->actor.world.pos, position, 650.0f)) {
        Tesseract_SpawnRecruitQuestSign(play, recruit, step, position, 0, text, progress && step != Joined);
    }
}

// A quest can only credit its own live opponents. Despawning an enemy never counts as a victory.
void Defend(PlayState* play, Patrol& patrol, u8 step, Vec3f site, u8 count) {
    if (!Near(GET_PLAYER(play)->actor.world.pos, site, 190.0f)) return;
    patrol.step = step;
    for (u8 i = 0; i < count; ++i) {
        if (patrol.opponents[i] || (patrol.victories & (1u << i))) continue;
        auto* enemy = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_FIREFLY, site.x + (i ? 85.0f : -85.0f),
                                  site.y + 70.0f, site.z + 38.0f, 0, 0, 0, 2);
        if (!enemy || !enemy->update) continue;
        enemy->room = -1; // Quest Keese must never set a room's stock clear flag.
        patrol.opponents[i] = enemy;
        NameTag_RegisterForActorWithOptions(enemy, patrol.recruit == Mido ? "Gate raider" : "Ranch raider",
                                            { "TesseractRanchRaid", 28, { 255, 188, 96, 255 }, false });
    }
}

void Defeat(void* actor) {
    if (!actor || !gPlayState || !gSaveContext.ship.tesseractEnabled) return;
    for (auto* patrol : Patrols) {
        for (u8 i = 0; i < ARRAY_COUNT(patrol->opponents); ++i) {
            if (actor != patrol->opponents[i]) continue;
            const u8 mask = 1u << i;
            if (patrol->victories & mask) return;
            patrol->victories |= mask;
            if (patrol->recruit != Malon) {
                if (Tesseract_AdvanceRecruitQuest(gPlayState, patrol->recruit, patrol->step)) {
                    Notification::Emit({ .message = patrol->recruit == Mido ? "Gate patrol clear. Report at the gate." :
                                                                              "Crate secure. Return to the ranch hand.",
                                         .fitMessage = true });
                }
                *patrol = { patrol->recruit };
            } else if (patrol->victories == 3) {
                Notification::Emit({ .message = "Both raiders are gone. Walk the horse back to the gate.",
                                     .fitMessage = true });
            }
            return;
        }
    }
}

void Practice(PlayState* play) {
    const u8 step = Tesseract_RecruitQuestStep(Brother);
    // Keep the approach and sidestep clear of the pickup rocks outside Mido's house.
    constexpr Vec3f post{ -400, 0, -255 };
    const char* directions[] = {
        "A lesson is waiting here for a traveler with a shield.",
        "Try the practice post. Lock on, raise your shield on the signal, then sidestep the next blow.",
        "Stand close and lock on to this post.",
        "Lock on. Raise your shield as the strike lands.",
        "Lock on. When the mark appears, jump sideways or back.",
    };
    Board(play, Brother, step, post, step == Joined ? "Keep watching the windup, even in a crowd." : directions[step],
          step < 2);
    if (step < 2 || step == Joined) return;
    auto* target = Tesseract_FindRecruitQuestSign(play, Brother, step);
    auto* player = GET_PLAYER(play);
    if (!target || !Near(player->actor.world.pos, post, 200.0f) ||
        (player->focusActor != target && !lesson.dodging)) {
        if (lesson.clock) NameTag_RemoveAllByTag(PracticeTag);
        lesson = {};
        return;
    }
    if (step == 2) {
        Tesseract_AdvanceRecruitQuest(play, Brother, step);
        Notification::Emit({ .message = "Target locked. Lock on again for the shield lesson.", .fitMessage = true });
        return;
    }
    const auto cue = [&](const char* text) {
        NameTag_RemoveAllByTag(PracticeTag);
        NameTag_RegisterForActorWithOptions(target, text, { PracticeTag, 8, { 255, 240, 160, 255 }, false, true });
    };
    const bool guard = step == 3;
    if (++lesson.clock == 1) cue(guard ? "Get ready to block" : "Get ready to dodge");
    if (lesson.clock == 17) {
        lesson.mark = player->actor.world.pos;
        cue(guard ? "Block now!" : "Dodge now!");
        Audio_PlayActorSound2(target, NA_SE_SY_DECIDE);
    }
    if (player->stateFlags1 & PLAYER_STATE1_SHIELDING) ++lesson.shieldTicks;
    else lesson.shieldTicks = 0;
    if (!guard && lesson.clock >= 17 && (player->stateFlags2 & PLAYER_STATE2_HOPPING)) lesson.dodging = true;
    if (lesson.clock == 26) {
        const bool passed = guard ? lesson.shieldTicks > 0 && lesson.shieldTicks <= 12 &&
                                        Player_IsFacingActor(target, 0x2800, play) && target->xzDistToPlayer < 125.0f :
                                    lesson.dodging && Math_Vec3f_DistXZ(&player->actor.world.pos, &lesson.mark) > 28;
        if (passed) {
            NameTag_RemoveAllByTag(PracticeTag);
            lesson = {};
            if (guard) {
                Tesseract_AdvanceRecruitQuest(play, Brother, step);
                Notification::Emit({ .message = "Good guard. Lock on again for the dodge.", .fitMessage = true });
            } else {
                Tesseract_CompleteRecruitQuest(play, Brother, step);
            }
            return;
        }
        cue(guard ? "Stay close. Block on the signal." : "Use a side jump or backflip.");
    }
    if (lesson.clock == 58) lesson = {};
}

void Forest(PlayState* play) {
    Practice(play);
    if (!LINK_IS_ADULT && !Flags_GetEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP) &&
        !Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_KOKIRI_EMERALD_DEKU_TREE_DEAD) &&
        !CHECK_QUEST_ITEM(QUEST_KOKIRI_EMERALD)) return;
    const u8 step = Tesseract_RecruitQuestStep(Mido);
    if (step == 2) {
        constexpr Vec3f patrolSite{ 990, 0, 270 };
        Board(play, Mido, step, patrolSite, "Drive the bat away from the path.", false);
        Defend(play, gatePatrol, step, patrolSite, 1);
    } else {
        Board(play, Mido, step, { 1350, 0, 100 },
              step == 0 ? "The keeper of the forest gate has asked for a patrol." :
              step == 1 ? "Follow the path west from this gate. Clear the raider by the next marker." :
              step == 3 ? "The path is safe. I'll help guard your party too." : "The gate patrol still has a clear path.");
    }
}

void Woods(PlayState* play) {
    if (!LINK_IS_ADULT) return;
    const u8 step = Tesseract_RecruitQuestStep(Fado);
    const auto trade = INV_CONTENT(ITEM_TRADE_ADULT);
    if (!step && !gSaveContext.bgsFlag && !(trade >= ITEM_SAW && trade <= ITEM_CLAIM_CHECK) &&
        !Flags_GetRandomizerInf(RAND_INF_ADULT_TRADES_HAS_SAW) &&
        !Flags_GetRandomizerInf(RAND_INF_ADULT_TRADES_GV_TRADE_SAW)) return;
    if (play->roomCtx.curRoom.num == 0 && (step < 2 || step == 4 || step == Joined)) {
        Board(play, Fado, step, { 0, 0, 109 },
              step == 0 ? "A forest voice asks about the traveler who traded a mushroom." :
              step == 1 ? "Turn left from the forest entrance. Read the trail beside the old trade spot." :
              step == 4 ? "He wanted the song remembered. Let me bring it along." : "We still remember the traveler.");
    } else if (play->roomCtx.curRoom.num == 9) {
        if (step == 2) Board(play, Fado, step, { -1010, 0, 80 }, "His last footprints turn north. Look beyond the path.");
        if (step == 3) Board(play, Fado, step, { -1080, 0, -100 },
                             "You found a folded tune. Bring it back to the clearing at the forest entrance.");
    }
}

void InitHorse(Actor* actor, PlayState* play) {
    auto* horse = reinterpret_cast<RanchHorse*>(actor);
    Actor_SetScale(actor, 0.009f);
    Actor_SetFocus(actor, 80.0f);
    Skin_Init(play, &horse->skin, (SkeletonHeader*)gHorseNormalSkel, (AnimationHeader*)gHorseNormalIdleAnim);
    Animation_PlayLoop(&horse->skin.skelAnime, (AnimationHeader*)gHorseNormalIdleAnim);
    NameTag_RegisterForActorWithOptions(actor, "Lost horse", { "TesseractLostHorse", 65, { 255, 224, 160, 255 }, false });
}

void FreeHorse(Actor* actor, PlayState* play) {
    auto* horse = reinterpret_cast<RanchHorse*>(actor);
    if (stray == horse) stray = nullptr;
    Skin_Free(play, &horse->skin);
}

void DrawHorse(Actor* actor, PlayState* play) {
    func_800A6360(actor, play, &reinterpret_cast<RanchHorse*>(actor)->skin, nullptr, nullptr, true);
}

bool StepHorse(PlayState* play, Actor* actor, s16 heading, float speed) {
    Vec3f next = actor->world.pos;
    next.x += Math_SinS(heading) * speed;
    next.z += Math_CosS(heading) * speed;
    if (next.x < -1180 || next.x > 1210 || next.z < -2120 || next.z > -1620) return false;
    Vec3f from = actor->world.pos;
    from.y += 44;
    next.y += 44;
    CollisionPoly* poly = nullptr;
    s32 bg;
    Vec3f hit;
    if (BgCheck_EntityLineTest1(&play->colCtx, &from, &next, &hit, &poly, true, false, false, true, &bg)) return false;
    const float floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &next);
    if (!poly || bg != BGCHECK_SCENE || poly->normal.y < 0x6000 || std::abs(floor - actor->world.pos.y) > 8) return false;
    next.y = floor;
    actor->world.pos = next;
    return true;
}

void GuideHorse(Actor* actor, PlayState* play) {
    auto& horse = *reinterpret_cast<RanchHorse*>(actor);
    const u8 step = Tesseract_RecruitQuestStep(Malon);
    if (!RanchAvailable(play) || step < 2 || step > 4 || actor->params != (step == 2 ? 1 : 2)) {
        Actor_Kill(actor);
        return;
    }
    if (!Tesseract_CanInteractRecruitQuest(play)) return;
    const auto& lead = GET_PLAYER(play)->actor.world.pos;
    if (!horse.following && Near(lead, actor->world.pos, 120.0f) && !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_ON_HORSE)) {
        horse.following = true;
        if (step == 3) {
            Tesseract_AdvanceRecruitQuest(play, Malon, step);
            horse.alarm = 24;
        }
        Notification::Emit({ .message = step == 2 ? "Walk back to the middle gate. Stay close." :
                                                      "Keep the raiders away from the second horse!",
                             .fitMessage = true });
    }
    if (step == 4 && horse.following && horsePatrol.victories != 3) Defend(play, horsePatrol, step, actor->world.pos, 2);
    const bool bolt = horse.alarm != 0;
    const bool safe = step == 2 || (step == 4 && horsePatrol.victories == 3);
    const bool move = bolt || (horse.following && safe && actor->xzDistToPlayer > 88 && actor->xzDistToPlayer < 360 &&
                               !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_ON_HORSE));
    if (horse.following && actor->xzDistToPlayer > 360) {
        horse.following = false;
        Notification::Emit({ .message = "The horse stopped. Walk back to it to resume.", .fitMessage = true });
    }
    bool moved = false;
    if (move) {
        // Stay on the level strip outside the paddock, away from fences, buildings and the live mount.
        const s16 heading = bolt ? 0x4000 : actor->yawTowardsPlayer;
        Math_SmoothStepToS(&actor->shape.rot.y, heading, 3, 0x1000, 0x100);
        actor->world.rot.y = actor->shape.rot.y;
        moved = StepHorse(play, actor, heading, bolt ? 6.0f : 3.8f);
        if (bolt) --horse.alarm;
    }
    if (horse.moving != moved) {
        horse.moving = moved;
        Animation_MorphToLoop(&horse.skin.skelAnime,
                              (AnimationHeader*)(moved ? gHorseNormalWalkingAnim : gHorseNormalIdleAnim), -3.0f);
    }
    SkelAnime_Update(&horse.skin.skelAnime);
    if (horse.following && safe && Near(actor->world.pos, Paddock, 145.0f) && Near(lead, Paddock, 220.0f) &&
        Tesseract_AdvanceRecruitQuest(play, Malon, step)) {
        Notification::Emit({ .message = step == 2 ? "One home. Find the second horse west of the gate." :
                                                      "Both horses are safe. Return to the middle gate at dawn.",
                             .fitMessage = true });
        if (step == 4) horsePatrol = { Malon };
        Actor_Kill(actor);
    }
}

void Rescue(PlayState* play) {
    const u8 step = Tesseract_RecruitQuestStep(Malon);
    const u16 time = gSaveContext.dayTime;
    if (step == Joined) {
        Board(play, Malon, step, Paddock, "Both horses are resting. The route home is safe.");
    } else if (step < 2) {
        const bool dusk = time >= CLOCK_TIME(17, 0) || time < CLOCK_TIME(5, 0);
        Board(play, Malon, step, Paddock,
              !dusk ? "Come back to this gate at dusk. The horses are restless after dark." :
              !step ? "A familiar melody carries from the corral. Two horses are missing." :
                      "Find the horse east of here on foot. Walk it back to this gate. Then look to the west.", dusk);
    } else if (step == 5) {
        const bool dawn = time >= CLOCK_TIME(5, 0) && time < CLOCK_TIME(10, 0);
        Board(play, Malon, step, Paddock, dawn ? "Both back by sunrise! I'll come along and keep everyone together." :
              "Both horses are safe. Pass time out in the field and return here at dawn.", dawn);
    } else {
        Board(play, Malon, step, Paddock, step == 2 ? "Look east along the track. Return on foot with the horse." :
              "Look west along the track. Keep the raiders away, then walk the horse home.", false);
        if (stray) return;
        if (horseId < 0) {
            ActorDBInit entry = { "Tesseract_RanchStray", "Lost ranch horse", -1, ACTORCAT_NPC,
                                  ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_HORSE_NORMAL, sizeof(RanchHorse),
                                  InitHorse, FreeHorse, GuideHorse, DrawHorse, nullptr };
            horseId = ActorDB::Instance->AddEntry(entry).entry.id;
        }
        const auto& pos = step == 2 ? FirstHorse : SecondHorse;
        auto* horse = Actor_Spawn(&play->actorCtx, play, horseId, pos.x, pos.y, pos.z, 0, step == 2 ? -0x4000 : 0x4000,
                                  0, step == 2 ? 1 : 2);
        if (horse && horse->update) stray = reinterpret_cast<RanchHorse*>(horse);
    }
}

bool IsMount(Actor* actor) {
    if (!actor || actor->id != ACTOR_EN_HORSE || !actor->update || actor->init) return false;
    const auto* horse = reinterpret_cast<EnHorse*>(actor);
    return horse->type == HORSE_EPONA && horse->action != ENHORSE_ACT_INACTIVE;
}

void Ride(PlayState* play) {
    const u8 duel = Tesseract_RecruitQuestStep(Ingo);
    const u8 bond = Tesseract_RecruitQuestStep(Epona);
    const auto* player = GET_PLAYER(play);
    if (duel != 2) {
        Board(play, Ingo, duel, { -300, 0, -1900 },
              duel == 0 ? "A challenger is asking for one more race. No wagers." :
              duel == 1 ? "Beat my 55-second lap on your horse. Start at the middle gate. Ride east, south, west and back." :
              duel == 3 ? "You beat my time, fair and square. I'll ride with you." : "That was a fair race.");
    }
    Board(play, Epona, bond, { 700, 0, -1820 },
          bond == 0 ? "A second call here might strengthen your bond with your horse." :
          bond == 1 ? "Play the ranch song on your ocarina here." :
          bond == 2 ? "Ride from the middle gate past the east, south and west turns, then back to the gate." :
          bond == 3 ? "Dismount. Step back, then stand beside your horse." :
          bond == 4 ? "Your horse knows your call. She can join your party on foot." : "Your bond holds wherever you travel.",
          bond == 0 || bond == 4);
    if (heardCall) {
        heardCall = false;
        if (bond == 1 && Tesseract_AdvanceRecruitQuest(play, Epona, bond)) {
            Notification::Emit({ .message = "Mount up. Ride east from the middle gate, then south, west and home.",
                                 .fitMessage = true });
        }
    }
    auto* mount = player->rideActor;
    if (!(player->stateFlags1 & PLAYER_STATE1_ON_HORSE) || !IsMount(mount)) {
        lap = {};
        if (bond == 3) {
            for (auto* a = play->actorCtx.actorLists[ACTORCAT_BG].head; a; a = a->next) {
                if (!IsMount(a) || (courseMount && courseMount != a)) continue;
                // Reloading a completed lap keeps the objective but recreates the native horse.
                if (!courseMount) courseMount = a;
                if (!Near(a->world.pos, player->actor.world.pos, 165.0f)) steppedAway = true;
                if (steppedAway && Near(a->world.pos, player->actor.world.pos, 105.0f) &&
                    Tesseract_AdvanceRecruitQuest(play, Epona, bond)) {
                    Notification::Emit({ .message = "Together again. Return to the eastern corral sign.",
                                         .fitMessage = true });
                    break;
                }
            }
        }
        return;
    }
    if (duel != 2 && bond != 2) return;
    constexpr Vec3f turns[] = { { 1700, 1, -540 }, { 117, 1, 488 }, { -1700, 1, -540 } };
    const auto& pos = mount->world.pos;
    const bool gate = pos.x >= -200 && pos.x <= 80 && pos.z >= -2300 && pos.z <= -1470;
    if (!lap.ticks) {
        if (gate) {
            lap.ticks = 1;
            Notification::Emit({ .message = duel == 2 ? "Go! Beat 55 seconds. Ride east." : "Ride east to the first turn.",
                                 .fitMessage = true });
        }
        return;
    }
    if (lap.ticks < UINT16_MAX) ++lap.ticks;
    if (lap.checkpoint < ARRAY_COUNT(turns)) {
        if (Near(pos, turns[lap.checkpoint], 400)) {
            ++lap.checkpoint;
            Notification::Emit({ .message = lap.checkpoint == 1 ? "East turn. Ride south!" :
                                              lap.checkpoint == 2 ? "South turn. Ride west!" : "West turn. Return to the gate!",
                                 .fitMessage = true });
        }
    } else if (gate) {
        if (bond == 2 && Tesseract_AdvanceRecruitQuest(play, Epona, bond)) {
            courseMount = mount;
            steppedAway = false;
        }
        if (duel == 2 && lap.ticks < 55 * 20) Tesseract_AdvanceRecruitQuest(play, Ingo, duel);
        Notification::Emit({ .message = duel == 2 && lap.ticks >= 55 * 20 ? "Time to beat: 55 seconds. Cross the gate to retry." :
                            bond == 2 ? "Lap complete. Dismount, walk away, then return to your horse." : "You won! Report west of the gate.",
                             .fitMessage = true });
        lap = {};
    }
}

void Delivery(PlayState* play) {
    const u8 step = Tesseract_RecruitQuestStep(Talon);
    if (step < 2 || step >= 4) {
        Board(play, Talon, step, { -190, 0, -1600 },
              step == 0 ? "A ranch hand has one more delivery before the gate closes." :
              step == 1 ? "Take these supplies to the crate by the eastern barn. Protect it from thieves." :
              step == 4 ? "All accounted for. I'll help protect the next delivery." : "The barn is well stocked.");
    } else {
        constexpr Vec3f delivery{ 1160, 0, -2260 };
        Board(play, Talon, step, delivery, step == 2 ? "You put the supplies in the crate. A raider is closing in!" :
              "Protect the delivery.", step == 2);
        if (step == 3) Defend(play, cratePatrol, step, delivery, 1);
    }
}

void Update() {
    auto* play = gPlayState;
    if (!Tesseract_CanInteractRecruitQuest(play)) return;
    if (play->sceneNum == SCENE_KOKIRI_FOREST) Forest(play);
    if (play->sceneNum == SCENE_LOST_WOODS) Woods(play);
    if (!RanchAvailable(play)) {
        lap = {};
        heardCall = false;
        return;
    }
    Rescue(play);
    Delivery(play);
    Ride(play);
}

void Forget(void* actor) {
    for (auto* patrol : Patrols) {
        for (auto& opponent : patrol->opponents) {
            if (actor == opponent) opponent = nullptr;
        }
    }
    if (actor == stray) stray = nullptr;
    if (actor == courseMount) {
        courseMount = nullptr;
        steppedAway = false;
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(Update);
    gi->RegisterGameHook<GameInteractor::OnEnemyDefeat>(Defeat);
    gi->RegisterGameHook<GameInteractor::OnActorKill>(Forget);
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>(Forget);
    gi->RegisterGameHook<GameInteractor::OnOcarinaSongAction>([] {
        if (RanchAvailable(gPlayState) && gPlayState->msgCtx.lastPlayedSong == OCARINA_SONG_EPONAS &&
            Tesseract_RecruitQuestStep(Epona) == 1) heardCall = true;
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        NameTag_RemoveAllByTag(PracticeTag);
        for (auto* patrol : Patrols) *patrol = { patrol->recruit };
        lesson = {};
        lap = {};
        stray = nullptr;
        courseMount = nullptr;
        steppedAway = false;
        heardCall = false;
    });
}

RegisterShipInitFunc registerForestRecruitment(Register);
} // namespace
