#include "Story.h"
#include "Campaign.h"
#include "DungeonEvents.h"
#include "Appearance.h"
#include "Saria.h"
#include "Progression.h"
#include "Gear.hpp"
#include "soh/ActorDB.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/custom-message/CustomMessageTypes.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/SaveManager.h"
#include "soh/ShipInit.hpp"

#include <algorithm>
#include <bit>
#include <cfloat>
#include <cstring>
#include <libultraship/bridge/resourcebridge.h>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "objects/object_link_boy/object_link_boy.h"
#include "objects/object_link_child/object_link_child.h"
#include "objects/object_sd/object_sd.h"
#include "objects/object_gi_hammer/object_gi_hammer.h"
#include "objects/object_gi_sword_1/object_gi_sword_1.h"
#include "objects/object_xc/object_xc.h"
#include "overlays/actors/ovl_Bg_Ice_Shelter/z_bg_ice_shelter.h"
extern PlayState* gPlayState;
float OTRGetAspectRatio(void);
void Player_StartTalking(PlayState* play, Actor* actor);
}

namespace {
enum StoryText : u16 {
    // Navi uses negative signed IDs for forced dialogue. Keep optional clues in the positive range.
    FirstLesson = 0x7E20, EmberLesson, IceLesson, TrialIntro, TrialComplete, ForgeRequest,
    ForgeProof, ForgeBlessing, ForgeJoin, MeetHero, PartyTalk, FourthMember, HeroJoined, QuestTalk, QuestNotice, AgeGreeting
};

// Bits 0-3 are the saved identities from the original four-entry log.
enum NaviMemoryBit {
    ForestSummons, VisitPrincess, TrustSheik, MountainClouds, EnterDekuTree, FindTalon, FindPrincess, AskSaria,
    ImpaClue, BombFlower, MountainFairy, WaterStone, FindRuto, ThreeStones, CastleMoat, TempleOfTime,
    ReturnToForest, ArcticWind, IronBoots, OtherSages, VillageWell, Nocturne, Desert, SpiritTemple,
    SilverGauntlets, TempleMeeting, SaveZelda, NaviMemoryBitCount
};
struct NaviMemory {
    u16 textId;
    const char* name;
    NaviMemoryBit bit;
};
// Field C-Up program order, including the Spirit Temple hint whose ID is out of order.
constexpr NaviMemory Memories[] = {
    { TEXT_NAVI_DEKU_TREE_SUMMONS, "The forest summons", ForestSummons },
    { TEXT_NAVI_CMON_BE_BRAVE, "Inside the Great Deku Tree", EnterDekuTree },
    { TEXT_NAVI_VISIT_THE_PRINCESS, "A visit to the princess", VisitPrincess },
    { TEXT_NAVI_FIND_MALONS_FATHER, "The ranch girl's request", FindTalon },
    { TEXT_NAVI_FIND_THE_PRINCESS, "Search the castle", FindPrincess },
    { TEXT_NAVI_WHAT_WOULD_SARIA_SAY, "What would Saria say?", AskSaria },
    { TEXT_NAVI_IMPA_SAID_DEATH_MOUNTAIN, "Impa's mountain clue", ImpaClue },
    { TEXT_NAVI_USE_BOMB_FLOWER, "A Bomb Flower", BombFlower },
    { TEXT_NAVI_FAIRY_LIVES_ON_DEATH_MOUNTAIN, "The mountain fairy", MountainFairy },
    { TEXT_NAVI_SARIA_KNOWS_ABOUT_STONES, "The other Spiritual Stone", WaterStone },
    { TEXT_NAVI_RUTO_INSIDE_JABUS_BELLY, "A search for Ruto", FindRuto },
    { TEXT_NAVI_COLLECTED_THREE_STONES, "Three Spiritual Stones", ThreeStones },
    { TEXT_NAVI_THREW_SOMETHING_IN_MOAT, "Something in the moat", CastleMoat },
    { TEXT_NAVI_CHECK_TEMPLE_OF_TIME, "The Temple of Time", TempleOfTime },
    { TEXT_NAVI_SHOULD_WE_BELIEVE_SHEIK, "The stranger in the temple", TrustSheik },
    { TEXT_NAVI_WHATS_GOING_ON_IN_FOREST, "Worries about the forest", ReturnToForest },
    { TEXT_NAVI_CLOUD_OVER_DEATH_MOUNTAIN, "Clouds over the mountain", MountainClouds },
    { TEXT_NAVI_ARTIC_WIND_IS_BLOWING, "An arctic wind", ArcticWind },
    { TEXT_NAVI_IRON_BOOTS_WEIGH_A_TON, "The heavy Iron Boots", IronBoots },
    { TEXT_NAVI_LOOK_FOR_SOMONE_WHO_KNOWS, "The other sages", OtherSages },
    { TEXT_NAVI_IT_CAME_OUT_OF_THE_WELL, "The village well", VillageWell },
    { TEXT_NAVI_HAVE_YOU_EVER_PLAYED_NOCTURNE, "Sheik's Nocturne", Nocturne },
    { TEXT_NAVI_WHERE_GANONDORF_WAS_BORN, "A lead in the desert", Desert },
    { TEXT_NAVI_WHO_BUILT_THE_SPIRIT_TEMPLE, "The Spirit Temple", SpiritTemple },
    { TEXT_NAVI_EQUIP_THE_SILVER_GAUNTLETS, "The Silver Gauntlets", SilverGauntlets },
    { TEXT_NAVI_WHO_IS_WAITING_FOR_US, "Someone is waiting", TempleMeeting },
    { TEXT_NAVI_SAVE_PRINCESS_ZELDA, "Rescue Princess Zelda", SaveZelda },
};
static_assert(ARRAY_COUNT(Memories) == TESS_NAVI_HINT_COUNT &&
              static_cast<unsigned>(NaviMemoryBitCount) == TESS_NAVI_HINT_COUNT);

u32 MemoryMask(u16 textId) {
    if (textId < TEXT_NAVI_DEKU_TREE_SUMMONS || textId > TEXT_NAVI_SAVE_PRINCESS_ZELDA) return 0;
    for (const auto& memory : Memories) {
        if (memory.textId == textId) return 1u << memory.bit;
    }
    return 0;
}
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

struct QuestDialogue {
    Actor* actor;
    const char* text;
    u8 recruit;
    u8 step;
    bool advance;
};

struct QuestSign {
    Actor actor;
    const char* text;
    u32 refreshedFrame;
    u8 step;
    bool advance;
};

enum class RemarkPriority : u8 { Ambient, Context, Warning, Urgent };

struct FollowupRemark {
    u8 recruit;
    u8 partner;
    const char* line;
    const char* talk;
};

s16 visitorId = -1;
s16 questSignId = -1;
Visitor* visitor;
QuestDialogue offeredQuestDialogue;
QuestDialogue activeQuestDialogue;

// The first four companions join as adults. The counterpart can first meet either lead at either age.
struct AgeLine {
    u8 recruit;
    u8 bit;
    const char* line;
};
constexpr AgeLine ageLines[] = {
    { TESS_RECRUIT_SHEIK, TESS_ZELDA_GREETING, "Zelda: I'm sorry. I thought opening the Door of Time would stop him. "
                              "This time I'm coming with you. Leave the Light Arrows to me!" },
    { TESS_RECRUIT_RUTO, 2, "Ruto: Don't even think about carrying me again! I can walk. "
                             "And if you fall in, I'll be the one carrying you." },
    { TESS_RECRUIT_MALON, 4, "Malon: Funny... I remember singing that song to you all those years ago. "
                              "But look at us! Was it only yesterday?" },
    { TESS_RECRUIT_EPONA, 8, "The little filly presses her nose into your palm. "
                              "She knows you, even here, seven years ago." },
    { TESS_RECRUIT_COUNTERPART, 16, "You too? For a moment I thought I'd have to go looking for you "
                                     "on the other side of that sword." },
};
const AgeLine* greeting;

const char* questNotice;
s8 replay = -1;
u16 notification;
const char* longerRemark;
Actor* bubbleActor;
Actor* bubbleSubject;
Actor* speakers[TESS_RECRUIT_COUNT] = {};
u64 talkCandidates;
u8 bubbleOwner;
u8 bubbleMeeting;
unsigned pendingRoomRemark;
unsigned bubbleTimer;
RemarkPriority bubblePriority;
FollowupRemark followup;
unsigned roomEvents;
u64 witnessMask;
s16 currentRoom = -1;
constexpr char BubbleTag[] = "TesseractPartyDialogue";
constexpr int BubbleOffset = 8;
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
    if (Tesseract_RecruitEncounterFoe(play, false) || Tesseract_FindEventTarget(play, &GET_PLAYER(play)->actor)) {
        return true;
    }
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
    bubbleTimer = bubbleOwner = bubbleMeeting = 0;
    pendingRoomRemark = 0;
    bubblePriority = RemarkPriority::Ambient;
    followup = {};
    longerRemark = nullptr;
}

bool Speak(Actor* actor, u8 recruit, Actor* subject, const char* shortText, const char* longText,
           RemarkPriority priority = RemarkPriority::Ambient) {
    if (!actor || !shortText || (bubbleActor && bubblePriority >= priority)) return false;
    ClearBubble();
    bubbleActor = actor;
    bubbleSubject = subject;
    bubbleOwner = recruit;
    bubblePriority = priority;
    bubbleTimer = 75;
    longerRemark = longText;
    NameTag_RegisterForActorWithOptions(actor, shortText, { BubbleTag, BubbleOffset, { 249, 240, 198, 255 }, true, true });
    return true;
}

void Forget(void* a) {
    if (a == visitor) visitor = nullptr;
    if (a == offeredQuestDialogue.actor) offeredQuestDialogue = {};
    if (a == activeQuestDialogue.actor) activeQuestDialogue = {};
    if (a == bubbleActor || a == bubbleSubject) ClearBubble();
    for (u8 recruit = 1; recruit < TESS_RECRUIT_COUNT; ++recruit) {
        if (a != speakers[recruit]) continue;
        speakers[recruit] = nullptr;
        talkCandidates &= ~(1ULL << recruit);
        witnessMask &= ~(1ULL << recruit);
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
    offeredQuestDialogue = {};
    activeQuestDialogue = {};
    questNotice = nullptr;
    greeting = nullptr;
    replay = -1;
    notification = 0;
    witnessMask = 0;
    talkCandidates = 0;
    for (Actor*& speaker : speakers) speaker = nullptr;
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
    { "Ready when you are.", "Take the other side!", "I'll cover you while you work. The choice of where we go is yours." },
    { "I'll watch the path.", "Behind me!", "I know what it means to keep a gate. Stay close and I'll take the first blow." },
    { "Listen past the trees.", "Something behind there!", "I can show you where it's hiding. You'll still need a clear path for the strike." },
    { "Ready for a quick review?", "Watch the windup!", "Look at its shoulders. A fighter usually tells you where the next blow is going." },
    { "No need to hurry the herd.", "Keep moving. I've got you!", "If your feet feel heavy, listen for my call and take one good step at a time." },
    { "Looks like a fine rest stop.", "Back from the wagon!", "A firm shove gives everyone room to breathe. I'll hold here while you move." },
    { "I know a better angle.", "Put it between us!", "Take the far side. I'll make sure it can't watch us both." },
    { "Easy there.", "Look out for the hooves!", "Epona noses your hand, then turns to keep the trail in sight." },
    { "I can roll through here.", "I'll roll in first!", "I'll roll in under its swing, then tuck back behind you if it gets rough." },
    { "A good stretch to roll.", "Clear my path!", "Point me at a gap. I'll stop short if the passage is too tight." },
    { "That stone holds a good edge.", "Set your feet!", "Brace with me before swinging. A weapon hits truer from solid footing." },
    { "Check the depth first.", "I'll stop that shot!", "Leave the distant trouble to me for a moment. My water shot can spoil its aim." },
    { "Keep the bottles upright.", "I'll cover you!", "Keep a potion ready if you want me to share it. I can buy us a moment with a bubble." },
    { "A broad path is best.", "Hold here with me!", "Choose where we need to stand. I'll defend the spot and keep the passage clear." },
    { "Watch where the light falls.", "The lantern caught it!", "A lantern helps the eye when a ghost hides. Look at what the light touches." },
    { "Mind your step, dear.", "I'll bring the flock!", "I've a remedy for a bad step or a sting. If we're crowded, the flock can make room." },
    { "There may be herbs nearby.", "Don't rub that sting!", "A remedy goes farther if we use it for the right ailment. Tell me what hit you." },
    { "Interesting air here.", "Watch how it reacts!", "Look at the effect before you swing again. The right mixture can change how a blow feels." },
    { "Worth waiting a moment.", "Let it take the bait.", "Some foes will follow a lure. Wait for one to turn away before you close in." },
    { "There's a rhythm to this.", "On the next beat!", "Hold the move you've prepared. I'll give you the beat to bring it out sooner." },
    { "Plenty of work here.", "Hold this corner!", "I'll make us somewhere to brace. Don't let the scuffle move behind it." },
    { "Check the doorway first.", "Step past my shield!", "I'll turn my shield sideways in a narrow passage. There's room for you to get through." },
    { "I hear the lanterns.", "That ghost will weaken!", "A shot through the lantern can take some fight out of a ghost. Watch for the light to dip." },
    { "A face for every occasion.", "Look at my little double!", "Let the decoy take its attention for a moment. It won't hold the foe much longer than that." },
    { "Richard sniffs the ground.", "Richard barks at a threat!", "Richard circles once, then sniffs toward the next bend in the trail." },
    { "The watch route is clear.", "Strike past my spear!", "I'll keep my spear between you and their guard. Take the opening when it comes." },
    { "There's a clear sightline.", "I'll take the archer!", "I'll look for whoever is shooting across the fight. Keep the near threats busy." },
    { "Remember the way back.", "Its guard is open!", "The first lapse in a guard is often the best. I'll call it when I see it." },
    { "Hear my echo?", "Follow the wrong tune!", "I'll play a note from the other side. See which sound the foe tries to follow." },
    { "Clear enough for a trade.", "A nut will stop that!", "Hold onto the supplies you need. A nut at the right moment may do the job." },
    { "Good soil to stand in.", "Come look this way!", "I can plant myself where there's room. Draw the foe past me and I'll get its attention." },
    { "Check the low corners.", "Don't pull on the snare!", "I've had enough practice with webs. Hold still and I'll help loosen the snare." },
    { "The road bends up ahead.", "A pack on the move!", "Watch the bend where the road disappears. I'll call if I see a group coming through." },
    { "My light will stay close.", "Look inside the shadow!", "I'll lead it toward my lantern. You may see where the darkness is weakest." },
    { "Your step is steady.", "I'll split its guard!", "An undead guard can still be turned aside. I'll open it for your next strike." },
    { "The shortest route is clear.", "I'll reach the straggler!", "Keep moving with the group. If someone gets slowed, I'll go back for them." },
    { "This road is under watch.", "Casters, stay close!", "I'll stand between a threatened caster and the next blow. Take the opening I leave." },
};
static_assert(ARRAY_COUNT(Remarks) == TESS_RECRUIT_COUNT);

struct RecruitQuest {
    u8 recruit;
    const char* region;
    const char* clue;
    const char* objectives[6];
};

constexpr RecruitQuest RecruitQuests[] = {
    { TESS_RECRUIT_MIDO, "Kokiri Forest", "There's a patrol notice by the gate to the Great Deku Tree.",
      { "Read the patrol sign at the gate again.",
        "Follow the path west from the gate and defeat the Gate raider by the next sign.",
        "Report back at the patrol sign by the gate." } },
    { TESS_RECRUIT_FADO, "Lost Woods", "Someone wants an adult to trace the path of a missing traveler.",
      { "Read the sign again in the clearing at the Kokiri Forest entrance to the Lost Woods.",
        "From the Kokiri Forest entrance, turn left and read the sign by the old trade spot.",
        "Read the sign north of the old trade spot to recover the folded tune.",
        "Read the sign in the clearing at the Kokiri Forest entrance to return the tune." } },
    { TESS_RECRUIT_KNOW_IT_ALL_BROTHER, "Kokiri Forest",
      "There's a practice post near the houses. Bring a shield and try its lesson.",
      { "Read the practice post again to start the lesson.",
        "Stand close and lock on to the practice post.",
        "Equip a shield, lock on again, and raise it when the post says Block now!",
        "Lock on again and side-hop or backflip when the post says Dodge now!" } },
    { TESS_RECRUIT_MALON, "Lon Lon Ranch", "Two horses have strayed. An adult rider can help bring them home.",
      { "Read the sign at the middle paddock gate from 5 PM until 5 AM.",
        "Find the first horse east of the gate. Walk it back to the middle gate, staying close.",
        "Walk up to the second horse west of the middle gate.",
        "Defeat the two raiders, then walk the horse back to the middle gate.",
        "Report at the middle gate from 5 AM until 10 AM." } },
    { TESS_RECRUIT_TALON, "Lon Lon Ranch", "An adult rider can help with a delivery to the eastern barn.",
      { "Read the delivery sign again near the middle paddock gate.",
        "Read the sign by the crate at the eastern barn to drop off the supplies.",
        "Defeat the raider that appears by the eastern barn crate.",
        "Report at the delivery sign by the middle gate." } },
    { TESS_RECRUIT_INGO, "Lon Lon Ranch", "An adult rider can take a rematch without a wager.",
      { "Read the race sign again west of the middle paddock gate.",
        "Start mounted at the middle gate. Ride east, south, west, then back to the gate in under 55 seconds.",
        "Report at the race sign west of the middle gate." } },
    { TESS_RECRUIT_EPONA, "Lon Lon Ranch", "An adult rider can try a course with their horse.",
      { "Play the ranch song on your ocarina by the eastern corral sign.",
        "Start mounted at the middle gate. Ride east, south, west, then back to the gate.",
        "Dismount, walk away from your horse, then come back and stand beside it.",
        "Read the sign at the eastern corral again." } },
    { TESS_RECRUIT_DARUNIAS_SON, "Goron City", "A training notice goes up in Goron City after the Fire Temple is cleared in adulthood.",
      { "Read the training notice on Goron City's middle ledge.",
        "Roll through all three amber markers on the ledge.",
        "On the trail below Dodongo's Cavern, raise your shield near the marked Tektite before defeating it.",
        "Return to the training notice on Goron City's middle ledge." } },
    { TESS_RECRUIT_ROLLING_GORON, "Goron City", "A timed course on the middle ring of Goron City is open in childhood.",
      { "Read the race notice on Goron City's middle ring.",
        "Pass the three silver markers in order within 25 seconds of the first.",
        "Defeat the marked Tektite on the lower Death Mountain Trail.",
        "Return to the race notice on Goron City's middle ring." } },
    { TESS_RECRUIT_MEDIGORON, "Goron City", "The blade shop needs to test a sample from the quarry.",
      { "Read the notice beside the blade shop in Goron City.",
        "Read the quarry marker near Dodongo's Cavern on Death Mountain Trail to take an ore sample.",
        "Bring the ore sample to the blade shop notice in Goron City.",
        "Defeat the marked Tektite on the quarry approach. In adulthood, look on the lower trail.",
        "Report back at the blade shop notice in Goron City." } },
    { TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR, "Zora's Domain", "In childhood, the waterfall game has another round after you win the first prize.",
      { "Read the notice beside the diving host above the waterfall.",
        "Win the Silver Scale first if needed, then collect all ten rupees in the timed waterfall dive.",
        "Go back to the notice beside the diving host above the waterfall." } },
    { TESS_RECRUIT_ZORA_SHOPKEEPER, "Zora's Domain", "In childhood, the Domain's shop is waiting for a crate from the river.",
      { "Read the shipment notice inside the Zora shop.",
        "Read the notice by the missing crate near the bean seller on Zora's River.",
        "Carry the crate past the bend on the bean seller's bank. Set it down by the delivery notice.",
        "Report back at the shipment notice inside the Zora shop." } },
    { TESS_RECRUIT_KING_ZORA, "Zora's Domain", "Once the throne room is thawed in adulthood, look for a notice about the Domain's supplies.",
      { "Read the supply notice beside the throne in Zora's Domain.",
        "Read the dispatch farther along the path to Zora's Fountain.",
        "Defeat the marked Blue Tektite at the supply landing on Lake Hylia's west shore.",
        "Report back at the supply notice beside the throne." } },
    { TESS_RECRUIT_DAMPE, "Graveyard", "After you've run the graveyard race in adulthood, a light returns to the old tunnel.",
      { "Enter the Graveyard from Kakariko and read the notice near the entrance.",
        "Enter the tunnel and stand still in the first light on the west side of the entrance platform.",
        "Cross the entrance platform and stand still in the second light on the east side.",
        "Stand still in the final light near the middle of the entrance platform.",
        "Defeat the Poe that appeared at the final light.",
        "Return to the Graveyard from Kakariko and read the notice near the entrance." } },
    { TESS_RECRUIT_CUCCO_LADY, "Kakariko Village", "In childhood, two more strays turn up after the village flock is back in its pen.",
      { "Read the notice beside the cucco pen in Kakariko.",
        "Look northwest of the pen for the first stray. Carry it back and set it down inside.",
        "Look northeast of the pen for the second stray. Carry it back and set it down inside.",
        "Defeat the bat by the cucco pen.",
        "Report back at the notice by the cucco pen." } },
    { TESS_RECRUIT_GRANNY, "Kakariko Village", "After the Odd Mushroom trade in adulthood, the back-alley potion shop needs fresh herbs.",
      { "Read the recipe request inside the back-alley potion shop.",
        "Pick up the sweetgrass by the carpenters in Kakariko Village.",
        "Pick up the duskleaf just inside the Graveyard, near the entrance you used.",
        "Pick up the watermint near where you entered Lake Hylia.",
        "Bring the herbs to the notice inside the back-alley potion shop." } },
    { TESS_RECRUIT_LAKESIDE_SCIENTIST, "Lake Hylia", "After the trade delivery in adulthood, the lakeside laboratory needs a fish for a test.",
      { "Read the notice near the workbench inside the Lakeside Laboratory.",
        "Bring a bottled fish out of the lab and read the sample marker just outside.",
        "Go back inside the lab and check the mixture at the test marker.",
        "Read the final report notice inside the laboratory." } },
    { TESS_RECRUIT_FISHING_POND_OWNER, "Fishing Pond", "After a prize catch, the pond needs one more fish for a survey.",
      { "Read the survey notice by the fishing counter.",
        "Reel in a fish of any size with the regular rod at the Fishing Pond.",
        "Report back at the survey notice by the counter." } },
    { TESS_RECRUIT_GURU_GURU, "Kakariko Windmill", "Once you know the Song of Storms, listen for the tune in the windmill.",
      { "Read the notice by the musician in Kakariko's windmill.",
        "Play the whole Song of Storms on your ocarina beside the windmill notice.",
        "Check the notice by the musician after you finish the song." } },
    { TESS_RECRUIT_CARPENTER_BOSS, "Kakariko Village", "In adulthood, Kakariko's repair crew is waiting for a bundle of timber.",
      { "Read the repair notice by the carpenters in Kakariko.",
        "Leave Kakariko for Hyrule Field and pick up the timber near where you enter the field.",
        "Return to the repair site by the carpenters and defeat the bat.",
        "Report back at the repair notice in Kakariko." } },
    { TESS_RECRUIT_RESCUED_CARPENTER, "Gerudo Valley", "Once the carpenters are free, one more stretch of road needs clearing in adulthood.",
      { "Read the notice inside the carpenters' tent in Gerudo Valley.",
        "Leave the tent and read the route marker near the door.",
        "Defeat the bat near the route marker outside the tent.",
        "Report back at the notice inside the carpenters' tent." } },
    { TESS_RECRUIT_POE_COLLECTOR, "Castle Town", "In adulthood, a lantern has gone dark on the field road by Castle Town.",
      { "Read the notice in the old guardhouse by the Castle Town drawbridge.",
        "Cross the drawbridge into Hyrule Field and look for the cold lantern near the road.",
        "Defeat the Poe by the cold lantern on the field road.",
        "Report back at the notice inside the old guardhouse." } },
    { TESS_RECRUIT_HAPPY_MASK_SALESMAN, "Castle Town", "After the mask trades in childhood, the shop is still missing one mask.",
      { "Read the notice inside the Happy Mask Shop.",
        "Leave the shop by day and read the trail marker near the door in the Market.",
        "Enter the Market back alley by day and pick up the mask near the entrance.",
        "Bring the mask back to the notice inside the Happy Mask Shop." } },
    { TESS_RECRUIT_RICHARD, "Castle Town", "After the lost dog is home, new tracks cross the Market square in childhood at night.",
      { "Read the trail marker near where you enter the Market at night.",
        "Follow the trail into the back alley at night and read the marker near the entrance.",
        "Defeat the bat in the back alley so the dog can get home.",
        "Read the notice inside the dog owner's house in the back alley." } },
    { TESS_RECRUIT_GERUDO_GUARD, "Gerudo Fortress", "The fortress watchpost is offering an honor match to adults.",
      { "Read the watchpost sign again to ask about the match.",
        "Speak to the contact by the watchpost and win the duel.",
        "Report back at the watchpost sign." } },
    { TESS_RECRUIT_ARCHERY_ATTENDANT, "Gerudo Fortress", "Adult riders can try an extra challenge at the archery range.",
      { "Read the archery range notice again for the next challenge.",
        "Score 1,600 in horseback archery, then read the results sign at the range.",
        "Dismount, speak to the foot match contact at the range, and win before time runs out.",
        "Report back at the archery range sign." } },
    { TESS_RECRUIT_TRAINING_GROUND_ATTENDANT, "Gerudo Training Ground",
      "An adult can try a timed match after collecting the last prize behind the keyed doors.",
      { "Read the notice again by the Training Ground entrance.",
        "Claim the last prize beyond the keyed doors. Speak to the contact there and win the timed match.",
        "Report back at the Training Ground entrance sign." } },
    { TESS_RECRUIT_SKULL_KID, "Lost Woods", "There's a clue by the short stump for a child who knows the forest song.",
      { "Read the clue again by the short stump in the Lost Woods.",
        "Play Saria's Song on your ocarina beside the short stump.",
        "Speak to the trail contact by the stump and follow the glimmer until it stops.",
        "Read the sign by the short stump to return the token." } },
    { TESS_RECRUIT_BUSINESS_SCRUB, "Grotto", "An underground stall needs help keeping its trade route open.",
      { "Read the notice again by the stall inside the grotto.",
        "Speak to the route contact by the stall, then stay close to the guide through the chamber.",
        "Speak to the contact again, then defeat the attacker to keep the traveler safe.",
        "Report back at the notice by the stall." } },
    { TESS_RECRUIT_PIERRE, "Lake Hylia", "As an adult, follow the song from the lakeside patch to two hidden perches.",
      { "Read the notice again by the scarecrow patch at Lake Hylia.",
        "Play the Scarecrow's Song at the hidden perch in Lake Hylia, then read the nearby sign.",
        "Play the Scarecrow's Song near the high ledges in the Fire Temple, then read the nearby sign.",
        "Report back at the notice by the scarecrow patch at Lake Hylia." } },
    { TESS_RECRUIT_SKULLTULA_FAMILY, "Kakariko Village",
      "A freed family member has left a note at the House of Skulltula.",
      { "Read the notice again inside the House of Skulltula.",
        "Speak to the contact near the Graveyard entrance, then stay close to the glimmer.",
        "Speak to the Graveyard contact again. Protect the traveler by defeating the attacker.",
        "Report back at the notice inside the House of Skulltula." } },
    { TESS_RECRUIT_KAEPORA_GAEBORA, "Hyrule Field", "A trail of perch signs is waiting for a child traveler.",
      { "Read the perch sign in Hyrule Field again.",
        "Read the sign near the summit of Death Mountain Trail.",
        "Read the sign near the Hyrule Field entrance to Zora's River.",
        "Speak to the contact at the first perch in Hyrule Field, then keep close to the guide in flight.",
        "Report back at the sign at the Hyrule Field perch." } },
    { TESS_RECRUIT_WANDERING_POE, "Haunted Wasteland", "A quiet lantern marks a trail an adult can follow.",
      { "Read the lantern sign again near where you entered the Wasteland.",
        "Speak to the contact by the entry marker and stay close as the lantern moves.",
        "Speak to the contact again, then defeat the attacker before it puts out the lantern.",
        "Report back at the sign near where you entered the Wasteland." } },
    { TESS_RECRUIT_STALFOS_CHALLENGER, "Forest Temple", "An adult can take a duel in a room they've already cleared.",
      { "Read the notice again in the cleared lower arena of the Forest Temple.",
        "Speak to the contact in that room and win the duel.",
        "Read the notice in the same room to report back." } },
    { TESS_RECRUIT_ZORA_COURIER, "Zora's Domain", "After you clear the Water Temple in adulthood, a sealed letter needs an escort.",
      { "Read the sealed letter notice again in Zora's Domain.",
        "Speak to the riverbank contact on Zora's River. Stay close to the courier and reach the marker in time.",
        "Speak to the riverbank contact again and protect the courier from the attacker.",
        "Report back at the sealed letter notice in Zora's Domain." } },
    { TESS_RECRUIT_HYRULE_GUARD, "Castle Town and Hyrule Field",
      "In childhood, look for a missing watchman's notice by the drawbridge.",
      { "Read the notice again inside the guardhouse by Castle Town's drawbridge.",
        "Speak to the patrol contact on the Hyrule Field side of the drawbridge, then follow the guide.",
        "Speak to the patrol contact again, then stay close and defeat the watchman's attacker.",
        "Report back at the guardhouse by the drawbridge." } },
};

static_assert(ARRAY_COUNT(RecruitQuests) == TESS_RECRUIT_COUNT - TESS_RECRUIT_MIDO);
static_assert([] {
    for (size_t i = 0; i < ARRAY_COUNT(RecruitQuests); ++i) {
        if (RecruitQuests[i].recruit != TESS_RECRUIT_MIDO + i) return false;
    }
    return true;
}());

const RecruitQuest* QuestFor(u8 recruit) {
    return recruit >= TESS_RECRUIT_MIDO && recruit < TESS_RECRUIT_COUNT ?
               &RecruitQuests[recruit - TESS_RECRUIT_MIDO] : nullptr;
}

u8 QuestLength(const RecruitQuest& quest) {
    u8 count = 0;
    while (count < ARRAY_COUNT(quest.objectives) && quest.objectives[count]) ++count;
    return count;
}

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
        case ForgeJoin: return "Let me come with you, brother. My wide cleave works well with the tactic Two or more enemies close together.";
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

struct HeroDraw {
    TesseractHeroCombatPose pose;
    u8 eye = 0;
    u8 mouth = 0;
    Vec3f nock{};
    u8 main = TESS_ITEM_NONE;
    u8 off = TESS_ITEM_NONE;

    bool Shield() const {
        return pose == TESS_HERO_COMBAT_SHIELD || off == TESS_TRAILKEEPER_SHIELD ||
               off == TESS_KITE_SHIELD || off == TESS_REED_BUCKLER;
    }

    bool Bow() const {
        return pose == TESS_HERO_COMBAT_BOW || pose == TESS_HERO_COMBAT_BOW_DRAW;
    }

    bool SwingWeapon() const {
        return pose == TESS_HERO_COMBAT_SWORD || (pose == TESS_HERO_COMBAT_SHIELD && main != TESS_SCOUT_SPEAR);
    }
};

s32 HeroLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot, void* arg) {
    const auto& draw = *static_cast<HeroDraw*>(arg);
    if (!LINK_IS_ADULT && limb == PLAYER_LIMB_ROOT) {
        pos->x *= 0.64f;
        pos->y *= 0.64f;
        pos->z *= 0.64f;
    }
    const bool sword = draw.SwingWeapon() &&
                       draw.main != TESS_SCOUT_BLADE && draw.main != TESS_GUARD_HAMMER;
    const bool openLeft = !draw.SwingWeapon() && !draw.Bow() && draw.pose != TESS_HERO_COMBAT_SPEAR;
    const bool openRight = !draw.Bow() && !draw.Shield() && draw.off != TESS_PARRY_KNIFE;
    const char* hand = nullptr;
    if (limb == PLAYER_LIMB_L_HAND) {
        if (sword) {
            hand = LINK_IS_ADULT ? gLinkAdultLeftHandHoldingMasterSwordNearDL : gLinkChildLeftFistAndKokiriSwordNearDL;
        } else if (openLeft) {
            hand = LINK_IS_ADULT ? gLinkAdultLeftHandNearDL : gLinkChildLeftHandNearDL;
        } else {
            hand = LINK_IS_ADULT ? gLinkAdultLeftHandClosedNearDL : gLinkChildLeftFistNearDL;
        }
    } else if (limb == PLAYER_LIMB_R_HAND) {
        if (draw.Shield()) {
            hand = LINK_IS_ADULT ? gLinkAdultRightHandHoldingHylianShieldNearDL : gLinkChildRightFistAndDekuShieldNearDL;
        } else if (openRight) {
            hand = LINK_IS_ADULT ? gLinkAdultRightHandNearDL : gLinkChildRightHandNearDL;
        } else {
            hand = LINK_IS_ADULT ? gLinkAdultRightHandClosedNearDL : gLinkChildRightHandClosedNearDL;
        }
    } else if (limb == PLAYER_LIMB_SHEATH) {
        *list = sword ? (Gfx*)(LINK_IS_ADULT ? gLinkAdultSheathNearDL : gLinkChildSheathNearDL)
                      : (Gfx*)(LINK_IS_ADULT ? gLinkAdultMasterSwordAndSheathNearDL : gLinkChildSwordAndSheathNearDL);
    }
    if (hand) *list = ResourceMgr_LoadGfxByName(hand);
    if (limb == PLAYER_LIMB_WAIST) *list = (Gfx*)(LINK_IS_ADULT ? gLinkAdultWaistNearDL : gLinkChildWaistNearDL);
    bool linkle = gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK;
    if (!linkle || !Tesseract_OverrideLinkleForestLimb(play, limb, list, pos, rot, openLeft, openRight, hand,
                                                       draw.eye, draw.mouth)) {
        Tesseract_OverrideAppearanceLimb(limb, list, linkle, TESS_OUTFIT_FOREST);
    }
    return 0;
}

// The guard's spear and fist share one mesh, including one mixed vertex batch.
// Leave the shaft, point and all material commands intact on a per-draw copy.
Gfx* ScoutSpear(PlayState* play) {
    const auto* source = ResourceMgr_LoadGfxByName(gEnHeishiSpearDL);
    constexpr size_t count = 100;
    if (!source || ResourceGetSizeByName(gEnHeishiSpearDL) != count * sizeof(Gfx) ||
        source[99].words.w0 >> 24 != G_ENDDL) return nullptr;
    auto* copy = static_cast<Gfx*>(Graph_Alloc(play->state.gfxCtx, count * sizeof(Gfx)));
    if (!copy) return nullptr;
    std::memcpy(copy, source, count * sizeof(Gfx));
    constexpr size_t fingers[] = { 33, 34, 35, 56, 57, 58, 73, 85, 86, 87, 88, 89, 90, 91 };
    for (size_t i : fingers) {
        const auto op = source[i].words.w0 >> 24;
        if (op != G_TRI1 && op != G_TRI2) return nullptr;
        gSPNoOp(&copy[i]);
    }
    return copy;
}

void HeroWeapon(PlayState* play, s32 limb, Gfx**, Vec3s*, void* arg) {
    auto& draw = *static_cast<HeroDraw*>(arg);
    Gfx*& opa = play->state.gfxCtx->polyOpa.p;
    const float palm = LINK_IS_ADULT ? 340.0f : 260.0f;
    const bool mainBlade = limb == PLAYER_LIMB_L_HAND && draw.SwingWeapon() &&
                           draw.main == TESS_SCOUT_BLADE;
    if (mainBlade || (limb == PLAYER_LIMB_R_HAND && draw.off == TESS_PARRY_KNIFE)) {
        Matrix_Push();
        Matrix_Translate(0.0f, palm, 0.0f, MTXMODE_APPLY);
        Tesseract_DrawScoutBlade(play, &opa, (mainBlade ? 36.0f : 19.0f) * (LINK_IS_ADULT ? 1.0f : 0.76f));
        Matrix_Pop();
    } else if (limb == PLAYER_LIMB_L_HAND && draw.SwingWeapon() && draw.main == TESS_GUARD_HAMMER) {
        // The get-item handle runs from (-26, -30, 26) toward the head along (+X, +Y, -Z).
        const float scale = LINK_IS_ADULT ? 45.0f : 34.0f;
        Matrix_Push();
        Matrix_Translate(0.0f, palm, 0.0f, MTXMODE_APPLY);
        Matrix_RotateZ(-0.69f, MTXMODE_APPLY);
        Matrix_RotateY(-M_PI / 4, MTXMODE_APPLY);
        Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        Matrix_Translate(18.0f, 19.0f, -18.0f, MTXMODE_APPLY);
        gSPMatrix(opa++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList(opa++, (Gfx*)gGiHammerDL);
        Matrix_Pop();
    } else if (limb == PLAYER_LIMB_L_HAND && draw.pose == TESS_HERO_COMBAT_SPEAR) {
        if (auto* spear = ScoutSpear(play)) {
            // Guard shaft is centered on X=405 and points down -Y. The hero thrusts along +X.
            Matrix_Push();
            Matrix_Translate(0.0f, palm, 0.0f, MTXMODE_APPLY);
            Matrix_RotateZ(M_PI / 2, MTXMODE_APPLY);
            Matrix_Translate(-405.0f, 0.0f, 45.0f, MTXMODE_APPLY);
            gSPMatrix(opa++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
            gSPDisplayList(opa++, spear);
            Matrix_Pop();
        }
    } else if (limb == PLAYER_LIMB_L_HAND && draw.pose == TESS_HERO_COMBAT_BOW_DRAW) {
        Vec3f fingers{ 0.0f, palm, 0.0f };
        Matrix_MultVec3f(&fingers, &draw.nock);
    } else if (limb == PLAYER_LIMB_R_HAND && draw.Bow()) {
        Matrix_Push();
        Matrix_Translate(0.0f, palm, 0.0f, MTXMODE_APPLY);
        const auto* nock = draw.pose == TESS_HERO_COMBAT_BOW_DRAW ? &draw.nock : nullptr;
        Tesseract_DrawCompanionBow(play, opa, nock, LINK_IS_ADULT ? 1.0f : 0.76f, 1.0f);
        Matrix_Pop();
    }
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
        static const char* const eyes[] = { gSheikEyeHalfClosedTex, gSheikEyeShutTex, gSheikEyeHalfClosedTex };
        const u32 blink = (play->gameplayFrames + 13) % 89;
        const char* eye = !v.practicing && blink < ARRAY_COUNT(eyes) ? eyes[blink] : gSheikEyeOpenTex;
        gSPSegment(opa++, 0x08, (uintptr_t)eye);
        gSPSegment(opa++, 0x09, (uintptr_t)eye);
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
    const bool targetedQuest = actor->id == questSignId && player->focusActor == actor;
    if (player->doorType != PLAYER_DOORTYPE_NONE || player->interactRangeActor || player->heldActor ||
        (player->focusActor && player->focusActor != actor) ||
        (player->talkActor && player->talkActor != actor && !targetedQuest) ||
        !Player_IsFacingActor(actor, 0x3000, play) ||
        actor->xzDistToPlayer > 76.0f || ABS(actor->yDistToPlayer) > 48.0f) return false;
    // Quest actors can offer during their own update, before some original NPCs.
    if (actor->id == visitorId || (actor->id == questSignId && !targetedQuest)) {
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
void ContinuePartyRemark(PlayState* play);
void CommitVisibleDialogue();
bool DialogueAnchorVisible(PlayState* play, Actor* actor);

void OpenText(u16* id, bool* loadDefault) {
    if (!Campaign()) return;
    auto& record = gSaveContext.ship.tesseract;
    if (*id == 0x305E && gPlayState->sceneNum == SCENE_DEATH_MOUNTAIN_TRAIL && LINK_IS_ADULT &&
        gSaveContext.bgsFlag && !Tesseract_HasRecruit(TESS_RECRUIT_BIGGORON)) {
        if (record.forgeStep == 0) *id = ForgeRequest;
        if (record.forgeStep == 3) *id = ForgeJoin;
    }
    const char* text = MessageFor(*id);
    if (*id == QuestTalk) {
        auto* player = GET_PLAYER(gPlayState);
        if (offeredQuestDialogue.actor && player && player->talkActor == offeredQuestDialogue.actor) {
            activeQuestDialogue = offeredQuestDialogue;
            text = activeQuestDialogue.text;
        }
        offeredQuestDialogue = {};
    } else if (*id == QuestNotice) {
        text = questNotice;
        questNotice = nullptr;
    }
    if (*id == AgeGreeting && greeting) text = greeting->line;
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
    // Keep the opening's original line breaks, color changes and timed fade.
    if (*id == 0x109F && *loadDefault && record.lead == TESS_LEAD_LINKLE && gSaveContext.language == LANGUAGE_ENG) {
        auto narration = CustomMessage::LoadVanillaMessageTableEntry(*id);
        if (narration.GetEnglish(MF_RAW).find("one boy") != std::string::npos) {
            narration.Replace("one boy", "one girl");
            narration.LoadIntoFont();
            *loadDefault = false;
        }
        return;
    }
    if (text) {
        CustomMessage msg(text);
        msg.AutoFormat();
        msg.LoadIntoFont();
        *loadDefault = false;
    }
}

void Discover(PlayState* play) {
    auto& r = gSaveContext.ship.tesseract;
    if (r.naviKnown == TESS_NAVI_HINT_MASK) return;

    // Discover a hint when its story is known, even if its native window has already closed.
    // Use story events for dungeon clears so shuffled medallions do not expose later entries.
    const auto event = [](u16 flag) { return Flags_GetEventChkInf(flag); };
    const auto discover = [&](NaviMemoryBit bit, bool reached) {
        if (reached) r.naviKnown |= 1u << bit;
    };
    const bool deku = event(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP);
    const bool dodongo = event(EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP);
    const bool jabu = event(EVENTCHKINF_USED_JABU_JABUS_BELLY_BLUE_WARP);
    const bool castleEscape = event(EVENTCHKINF_ZELDA_FLED_HYRULE_CASTLE);
    const bool zeldaLetter = event(EVENTCHKINF_OBTAINED_ZELDAS_LETTER) || castleEscape;
    const bool talonMoved = event(EVENTCHKINF_TALON_RETURNED_FROM_CASTLE) || zeldaLetter;
    const bool cavernOpen = event(EVENTCHKINF_BOMBED_DODONGOS_CAVERN_ENTRANCE) || dodongo;
    const bool kingMoved = event(EVENTCHKINF_KING_ZORA_MOVED) || jabu;
    const bool ocarinaScene = event(EVENTCHKINF_OBTAINED_OCARINA_OF_TIME);
    const bool pulledSword = event(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL);
    const bool adultStory = LINK_IS_ADULT || pulledSword || event(EVENTCHKINF_TIME_TRAVELED_TO_ADULT);
    const auto strength = CUR_UPG_VALUE(UPG_STRENGTH);

    discover(ForestSummons, true);
    discover(EnterDekuTree, event(EVENTCHKINF_DEKU_TREE_OPENED_MOUTH) || deku);
    discover(VisitPrincess, deku || zeldaLetter);
    discover(FindTalon, event(EVENTCHKINF_SPOKE_TO_CHILD_MALON_AT_CASTLE_OR_MARKET) ||
                            event(EVENTCHKINF_OBTAINED_POCKET_EGG) || talonMoved);
    discover(FindPrincess, talonMoved);
    discover(AskSaria, zeldaLetter);
    discover(ImpaClue, zeldaLetter && (event(EVENTCHKINF_LEARNED_SARIAS_SONG) ||
                                      CHECK_QUEST_ITEM(QUEST_SONG_SARIA) || cavernOpen ||
                                      event(EVENTCHKINF_ENTERED_DEATH_MOUNTAIN_TRAIL)));
    discover(BombFlower, cavernOpen || (strength > 0 && event(EVENTCHKINF_ENTERED_GORON_CITY)));
    discover(MountainFairy, dodongo);
    discover(WaterStone, dodongo && (gSaveContext.isMagicAcquired || event(EVENTCHKINF_ENTERED_ZORAS_DOMAIN) ||
                                    kingMoved));
    discover(FindRuto, kingMoved);
    discover(ThreeStones, (deku && dodongo && jabu) || castleEscape ||
                              (CHECK_QUEST_ITEM(QUEST_KOKIRI_EMERALD) && CHECK_QUEST_ITEM(QUEST_GORON_RUBY) &&
                               CHECK_QUEST_ITEM(QUEST_ZORA_SAPPHIRE)));
    discover(CastleMoat, castleEscape || ocarinaScene);
    discover(TempleOfTime, ocarinaScene || event(EVENTCHKINF_OPENED_THE_DOOR_OF_TIME) || pulledSword);

    if (!adultStory) return;
    const bool forest = event(EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP);
    const bool fire = event(EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP);
    const bool water = event(EVENTCHKINF_USED_WATER_TEMPLE_BLUE_WARP);
    const bool shadow = Flags_GetRandomizerInf(RAND_INF_DUNGEONS_DONE_SHADOW_TEMPLE);
    const bool spirit = Flags_GetRandomizerInf(RAND_INF_DUNGEONS_DONE_SPIRIT_TEMPLE) ||
                        event(EVENTCHKINF_OBTAINED_SPIRIT_MEDALLION);
    const bool wellScene = event(EVENTCHKINF_BONGO_BONGO_ESCAPED_FROM_WELL);
    const bool requiemScene = event(EVENTCHKINF_LEARNED_REQUIEM_OF_SPIRIT);
    const bool colossus = event(EVENTCHKINF_ENTERED_DESERT_COLOSSUS);
    const bool finalMeeting = Revealed();

    discover(TrustSheik, true);
    discover(ReturnToForest, INV_CONTENT(ITEM_HOOKSHOT) != ITEM_NONE || forest);
    discover(MountainClouds, forest || fire);
    discover(ArcticWind, fire || water || play->sceneNum == SCENE_ICE_CAVERN ||
                              event(EVENTCHKINF_LEARNED_SERENADE_OF_WATER));
    discover(IronBoots, CHECK_OWNED_EQUIP(EQUIP_TYPE_BOOTS, EQUIP_INV_BOOTS_IRON) || water);
    discover(OtherSages, water || wellScene || shadow);
    discover(VillageWell, wellScene || shadow);
    discover(Nocturne, wellScene || event(EVENTCHKINF_LEARNED_NOCTURNE_OF_SHADOW) || shadow);
    discover(Desert, shadow || colossus || spirit);
    discover(SpiritTemple, requiemScene || play->sceneNum == SCENE_SPIRIT_TEMPLE || spirit);
    discover(SilverGauntlets, (strength >= 2 && colossus) || spirit);
    discover(TempleMeeting, (forest && fire && water && shadow && spirit) || finalMeeting);
    discover(SaveZelda, finalMeeting || event(EVENTCHKINF_BEGAN_GANONDORF_BATTLE));
}

bool AtLesson(PlayState* play, unsigned step) {
    if (step >= 3 || !LINK_IS_ADULT || !Revealed()) return false;
    const auto& lesson = Lessons[step];
    Vec3f pos = lesson.position;
    return play->sceneNum == lesson.scene && play->roomCtx.curRoom.num == lesson.room &&
           Math_Vec3f_DistXYZ(&GET_PLAYER(play)->actor.world.pos, &pos) < 235.0f;
}

// A draw call can also cover a culled companion. Check the body against the camera and the scene.
bool AgeSpeakerVisible(PlayState* play, Actor* speaker) {
    auto* player = GET_PLAYER(play);
    if (!player || !Visible(play, &player->actor, speaker)) return false;
    Vec3f body = speaker->world.pos;
    body.y += 24.0f;
    Vec3f projected{};
    float depth;
    SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &body, &projected, &depth);
    if (depth <= 1.0f || ABS(projected.z) > depth || ABS(projected.y) > depth ||
        ABS(projected.x) > depth * OTRGetAspectRatio() / (4.0f / 3.0f)) return false;
    Vec3f from = play->view.eye;
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &body, &hit, &poly, true, true, true, true, &bg);
}

// Wait for a quiet moment with the companion in view. Never interrupt a fight, a lesson or native Talk.
bool GreetAfterAgeChange(PlayState* play, Player* player) {
    auto& save = gSaveContext.ship.tesseract;
    if (play->gameplayFrames < 45 || player->focusActor || player->naviTextId < 0 ||
        (player->actor.flags & ACTOR_FLAG_TALK) || player->actor.speedXZ != 0.0f || player->rideActor ||
        (player->stateFlags2 & PLAYER_STATE2_OCARINA_PLAYING) || Tesseract_TrialRunning() ||
        (bubbleActor && bubblePriority > RemarkPriority::Ambient)) return false;
    for (const auto& line : ageLines) {
        if (save.ageDiscoveries & line.bit) continue;
        const bool counterpart = line.recruit == TESS_RECRUIT_COUNTERPART;
        const u8 currentAge = LINK_IS_CHILD ? TESS_COUNTERPART_JOINED_CHILD : TESS_COUNTERPART_JOINED_ADULT;
        if (counterpart ? (save.ageDiscoveries & currentAge) : !LINK_IS_CHILD) continue;
        Actor* speaker = Speaker(line.recruit);
        if (!speaker || speaker->xzDistToPlayer > 150.0f || !AgeSpeakerVisible(play, speaker) ||
            !DialogueAnchorVisible(play, speaker) || HasThreat(play)) continue;
        if (counterpart && !(save.ageDiscoveries & (TESS_COUNTERPART_JOINED_CHILD | TESS_COUNTERPART_JOINED_ADULT))) {
            // Old files lack a recruitment age. Remember the first sighting and greet at the next age change.
            save.ageDiscoveries |= currentAge;
            continue;
        }
        // The other hero spawns at the player's feet. Let them walk apart before Talk freezes the party.
        if (counterpart && Actor_WorldDistXZToActor(speaker, &player->actor) < 40.0f) continue;
        greeting = &line;
        speaker->shape.rot.y = speaker->yawTowardsPlayer;
        // Native Talk owns the dismiss input. A bare textbox also lets A pull the sword at the pedestal.
        const u16 previousText = speaker->textId;
        speaker->textId = AgeGreeting;
        Player_StartTalking(play, speaker);
        speaker->textId = previousText;
        return true;
    }
    return false;
}

void Tick() {
    if (!Campaign()) return;
    PlayState* play = gPlayState;
    if (currentRoom != play->roomCtx.curRoom.num) {
        currentRoom = play->roomCtx.curRoom.num;
        roomEvents = 0;
        witnessMask = 0;
        offeredQuestDialogue = {};
        activeQuestDialogue = {};
        ClearBubble();
    }
    auto* player = GET_PLAYER(play);
    if (player && player->naviActor && play->msgCtx.talkActor == player->naviActor &&
        play->msgCtx.msgMode != MSGMODE_NONE) {
        gSaveContext.ship.tesseract.naviKnown |= MemoryMask(play->msgCtx.textId);
    }
    if (!Free(play)) return;
    if (bubbleActor && (bubbleTimer == 0 || --bubbleTimer == 0)) ContinuePartyRemark(play);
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
        if (Tesseract_NaviMemoryName(i) && !HasThreat(play) && player->naviTextId >= 0 &&
            !(player->actor.flags & ACTOR_FLAG_TALK)) {
            player->naviActor->textId = Memories[i].textId;
            Player_StartTalking(play, player->naviActor);
            return;
        }
    }
    if (GreetAfterAgeChange(play, player)) return;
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
    gi->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(CommitVisibleDialogue);
    gi->RegisterGameHook<GameInteractor::OnSceneInit>([](s16) { Reset(); });
    gi->RegisterGameHook<GameInteractor::OnCameraState>([](PlayState* play) {
        const u64 candidates = talkCandidates;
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
                followup = {};
            } else {
                ClearBubble();
            }
            return;
        }
        if (bubbleActor && (!Tesseract_IsInParty(bubbleOwner) || !Visible(play, &player->actor, bubbleActor) ||
                            (bubbleSubject && !Visible(play, bubbleActor, bubbleSubject)))) ClearBubble();
        if (bubbleActor && followup.recruit && (!Speaker(followup.recruit) || !Speaker(followup.partner))) {
            ClearBubble();
        }

        // Native actors have already offered Talk, doors and other interactions for the next player update.
        if (!candidates || player->talkActor || HasThreat(play)) return;
        Actor* chosen = nullptr;
        for (u8 recruit = 1; recruit < TESS_RECRUIT_COUNT; ++recruit) {
            if (!(candidates & (1ULL << recruit))) continue;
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
                    witnessMask |= 1ULL << recruit;
            }
        }
    });
}
static RegisterShipInitFunc registerStory(Register);

Actor* Speaker(u8 recruit) {
    if (!Campaign() || recruit == TESS_RECRUIT_NONE || recruit >= TESS_RECRUIT_COUNT || !Tesseract_IsInParty(recruit))
        return nullptr;
    // Compare borrowed addresses with the live room list before dereferencing.
    for (Actor* a = gPlayState->actorCtx.actorLists[ACTORCAT_NPC].head; a; a = a->next) {
        if (a == speakers[recruit] && a->update && (a->room < 0 || a->room == gPlayState->roomCtx.curRoom.num)) return a;
    }
    return nullptr;
}

constexpr unsigned CavernSealedSeen = 1u << 0;
constexpr unsigned PartyExchangeSeen = 1u << 8;
constexpr unsigned TimelineMeetingSeen = 1u << 9;
constexpr unsigned QuestRemarkSeen = 1u << 10;
constexpr unsigned AmbientRemarkSeen = 1u << 11;
constexpr unsigned CavernOpenedSeen = 1u << 15;

enum TimelineMemory : u8 {
    DaruniaMeeting = 1u << 0,
    MidoMeeting = 1u << 1,
    DampeMeeting = 1u << 2,
    NabooruMeeting = 1u << 3,
    IngoMeeting = 1u << 4,
    KingZoraMeeting = 1u << 5,
};

struct PartyExchange {
    s16 scene;
    u8 first;
    u8 second;
    const char* call;
    const char* response;
    const char* talk;
};

constexpr PartyExchange exchanges[] = {
    { SCENE_KOKIRI_FOREST, TESS_RECRUIT_SARIA, TESS_RECRUIT_MIDO, "Mido, who watches the gate now?",
      "We all take turns.", "We used to leave one person at the gate. Now every patrol knows the way home." },
    { SCENE_LON_LON_RANCH, TESS_RECRUIT_MALON, TESS_RECRUIT_TALON, "Leave the gate open, Dad.",
      "I'll count them from here.", "The infield is quieter after dusk. That's when we count the horses." },
    { SCENE_ZORAS_DOMAIN, TESS_RECRUIT_RUTO, TESS_RECRUIT_KING_ZORA, "Father, the court can help again.",
      "Keep the supply road clear.", "The ice is off the throne. Getting supplies back to the Domain will take longer." },
    { SCENE_GORON_CITY, TESS_RECRUIT_DARUNIA, TESS_RECRUIT_DARUNIAS_SON, "Ready for another lap, son?",
      "I'll take the inside bend!", "The inside bend is quicker. The outer path is the safe way down with company." },
    { SCENE_GRAVEYARD, TESS_RECRUIT_DAMPE, TESS_RECRUIT_CUCCO_LADY, "The path is quiet tonight.",
      "Good. Let the village rest.", "People take the upper path in daylight. After dark the low path goes easier underfoot." },
    { SCENE_KAKARIKO_VILLAGE, TESS_RECRUIT_CARPENTER_BOSS, TESS_RECRUIT_RESCUED_CARPENTER, "Still have your hammer?",
      "And a dry board to work on.", "We carried the good wood out of the rain. The rest can wait until tomorrow." },
    { SCENE_GERUDOS_FORTRESS, TESS_RECRUIT_NABOORU, TESS_RECRUIT_GERUDO_GUARD, "Any trouble at the post?",
      "The watch is settled.", "The guards here trade news at the end of each shift. The road is safer when they know who's out." },
};

bool DialogueAnchorVisible(PlayState* play, Actor* actor) {
    if (actor->xyzDistToPlayerSq >= 440000.0f) return false;
    // Check the dialogue anchor against the same depth and viewport limits as the name tag.
    Vec3f anchor = actor->world.pos;
    anchor.y = std::max(anchor.y, actor->focus.pos.y) + BubbleOffset + 16;
    Vec3f projected{};
    float depth = 0.0f;
    SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &anchor, &projected, &depth);
    if (depth <= 1.0f || projected.z < -depth) return false;

    const auto& viewport = play->view.viewport;
    const float halfWidth = (viewport.rightX - viewport.leftX) * 0.5f;
    const float visibleHalfWidth = halfWidth * (OTRGetAspectRatio() / (4.0f / 3.0f));
    if (visibleHalfWidth <= 8.0f || ABS(projected.x) * halfWidth > (visibleHalfWidth + 8.0f) * depth) return false;

    const auto& projection = play->viewProjectionMtxF;
    const auto& billboard = play->billboardMtxF;
    const float halfHeight = (viewport.bottomY - viewport.topY) * 0.5f;
    const float unitsX = (projection.xx * billboard.xx + projection.xy * billboard.yx +
                          projection.xz * billboard.zx) * halfWidth / depth;
    const float unitsY = (projection.yx * billboard.xy + projection.yy * billboard.yy +
                          projection.yz * billboard.zy) * halfHeight / depth;
    return unitsX > 0.0f && unitsY > 0.0f;
}

bool CanSeeRemark(PlayState* play, Actor* actor, Actor* subject) {
    auto* player = GET_PLAYER(play);
    return player && Visible(play, &player->actor, actor) && (!subject || Visible(play, actor, subject)) &&
           DialogueAnchorVisible(play, actor);
}

bool SpeakVisibleRemark(PlayState* play, Actor* actor, u8 recruit, Actor* subject, const char* call, const char* talk,
                        unsigned seen, RemarkPriority priority = RemarkPriority::Warning) {
    if (!CanSeeRemark(play, actor, subject) || !Speak(actor, recruit, subject, call, talk, priority)) return false;
    pendingRoomRemark = seen;
    return true;
}

bool SpeakMeeting(PlayState* play, Actor* actor, u8 recruit, Actor* subject, u8 meeting,
                  const char* call, const char* talk) {
    if (!SpeakVisibleRemark(play, actor, recruit, subject, call, talk, 0, RemarkPriority::Context)) return false;
    bubbleMeeting = meeting;
    return true;
}

void CommitVisibleDialogue() {
    if (!bubbleTimer || (!bubbleMeeting && !pendingRoomRemark) || !Campaign()) return;
    PlayState* play = gPlayState;
    if (!Free(play) || currentRoom != play->roomCtx.curRoom.num || !Tesseract_IsInParty(bubbleOwner) ||
        !CanSeeRemark(play, bubbleActor, bubbleSubject)) {
        bubbleTimer = 0;
        return;
    }

    roomEvents |= pendingRoomRemark;
    if (pendingRoomRemark & CavernOpenedSeen) witnessMask = 0;
    pendingRoomRemark = 0;
    if (!bubbleMeeting || !LINK_IS_CHILD) return;

    auto& save = gSaveContext.ship.tesseract;
    save.witnessedMeetings |= bubbleMeeting;
    save.meetingsThisCycle |= bubbleMeeting;
    roomEvents |= TimelineMeetingSeen;
    bubbleMeeting = 0;
}

struct TimelineMeeting {
    s16 scene;
    s16 nativeActor;
    u8 recruit;
    u8 memory;
    const char* call;
    const char* talk;
    s16 alternateScene = -1;
};

constexpr TimelineMeeting meetings[] = {
    { SCENE_KOKIRI_FOREST, ACTOR_EN_MD, TESS_RECRUIT_MIDO, MidoMeeting, "I remember that look.",
      "That's me at the gate again. Leave him to his watch. He'll speak for himself." },
    { SCENE_GRAVEYARD, ACTOR_EN_TK, TESS_RECRUIT_DAMPE, DampeMeeting, "I used to carry that shovel.",
      "He's still walking his rounds. Best put the light away and let him finish in peace." },
    { SCENE_SPIRIT_TEMPLE, ACTOR_EN_NB, TESS_RECRUIT_NABOORU, NabooruMeeting, "I know why she's waiting.",
      "She has her own work here. Whatever I remember, let her make the choice this time." },
    { SCENE_LON_LON_RANCH, ACTOR_EN_IN, TESS_RECRUIT_INGO, IngoMeeting, "I know that work.",
      "That's me on the old shift. Let him finish his work before you ask him anything.", SCENE_STABLE },
    { SCENE_ZORAS_DOMAIN, ACTOR_EN_KZ, TESS_RECRUIT_KING_ZORA, KingZoraMeeting, "I know that seat.",
      "I sat there when you were this age. Let this court answer for itself." },
};

void ContinuePartyRemark(PlayState* play) {
    const auto reply = followup;
    ClearBubble();
    if (!reply.recruit || !(roomEvents & PartyExchangeSeen) || HasThreat(play)) return;
    Actor* actor = Speaker(reply.recruit);
    if (Actor* partner = Speaker(reply.partner)) {
        SpeakVisibleRemark(play, actor, reply.recruit, partner, reply.line, reply.talk,
                           PartyExchangeSeen, RemarkPriority::Context);
    }
}

bool ContextRemark(PlayState* play, Actor* actor, u8 recruit) {
    auto& save = gSaveContext.ship.tesseract;
    if (LINK_IS_CHILD && !(roomEvents & TimelineMeetingSeen)) {
        for (const auto& meeting : meetings) {
            if (meeting.recruit != recruit || (save.meetingsThisCycle & meeting.memory) ||
                (meeting.scene != play->sceneNum && meeting.alternateScene != play->sceneNum)) continue;
            for (Actor* native = play->actorCtx.actorLists[ACTORCAT_NPC].head; native; native = native->next) {
                if (native->id != meeting.nativeActor) continue;
                const bool remembered = save.witnessedMeetings & meeting.memory;
                const char* line = remembered ? "We've met here before." : meeting.call;
                if (SpeakMeeting(play, actor, recruit, native, meeting.memory, line, meeting.talk)) return true;
            }
        }
    }
    if (!(roomEvents & PartyExchangeSeen)) {
        for (const auto& exchange : exchanges) {
            if (exchange.scene != play->sceneNum || exchange.first != recruit) continue;
            if (exchange.scene == SCENE_ZORAS_DOMAIN && !Tesseract_RoyalCourtThawed(play)) continue;
            Actor* other = Speaker(exchange.second);
            if (other && SpeakVisibleRemark(play, actor, recruit, other, exchange.call, exchange.talk,
                                            PartyExchangeSeen, RemarkPriority::Context)) {
                followup = { exchange.second, recruit, exchange.response, exchange.talk };
                return true;
            }
        }
    }
    // Comment only on optional work the player has already accepted in this scene's region.
    if (!(roomEvents & QuestRemarkSeen)) {
        struct LocalQuest { s16 scene; u8 recruit; };
        static constexpr LocalQuest local[] = {
            { SCENE_LON_LON_RANCH, TESS_RECRUIT_MALON }, { SCENE_GORON_CITY, TESS_RECRUIT_MEDIGORON },
            { SCENE_GRAVEYARD, TESS_RECRUIT_DAMPE }, { SCENE_GERUDOS_FORTRESS, TESS_RECRUIT_GERUDO_GUARD },
        };
        for (const auto& quest : local) {
            if (quest.scene != play->sceneNum) continue;
            const u8 step = Tesseract_RecruitQuestStep(quest.recruit);
            if (step > TESS_RECRUIT_QUEST_DISCOVERED && step != TESS_RECRUIT_QUEST_COMPLETE &&
                SpeakVisibleRemark(play, actor, recruit, nullptr, "Still work to do here.",
                                   "Check the rumor. We can pick up where we stopped.", QuestRemarkSeen,
                                   RemarkPriority::Context)) {
                return true;
            }
        }
    }
    return false;
}

void InitQuestSign(Actor* actor, PlayState*) {
    Actor_SetScale(actor, 0.01f);
    Actor_SetFocus(actor, 44.0f);
    actor->targetMode = 6;
}

void UpdateQuestSign(Actor* actor, PlayState* play) {
    const auto& sign = *reinterpret_cast<QuestSign*>(actor);
    const u8 recruit = static_cast<u8>(actor->params);
    const auto* player = GET_PLAYER(play);
    const bool talking = (play->msgCtx.talkActor == actor && play->msgCtx.msgMode != MSGMODE_NONE) ||
                         (player && player->talkActor == actor && (player->actor.flags & ACTOR_FLAG_TALK));
    if (!Campaign() || actor->room != play->roomCtx.curRoom.num || sign.step != Tesseract_RecruitQuestStep(recruit) ||
        (Tesseract_CanInteractRecruitQuest(play) && play->gameplayFrames - sign.refreshedFrame > 1)) {
        if (talking) Actor_ProcessTalkRequest(actor, play);
        else Actor_Kill(actor);
        return;
    }
    // During the drill A must remain available for the actual side hop or backflip.
    if (recruit == TESS_RECRUIT_KNOW_IT_ALL_BROTHER && sign.step >= 2 && sign.step <= 4) return;
    Tesseract_OfferRecruitQuestTalk(play, actor, recruit, sign.step, sign.text, sign.advance);
}

void DrawQuestSign(Actor*, PlayState* play) {
    Matrix_Translate(0.0f, 0.0f, -100.0f, MTXMODE_APPLY);
    Gfx_DrawDListOpa(play, (Gfx*)gSignRectangularDL);
}

const char* LegacyRumor(unsigned type) {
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

extern "C" u8 Tesseract_RecruitQuestStep(u8 recruit) {
    const auto* quest = QuestFor(recruit);
    if (!Campaign() || !quest) return TESS_RECRUIT_QUEST_HIDDEN;
    if (Tesseract_HasRecruit(recruit)) return TESS_RECRUIT_QUEST_COMPLETE;
    const u8 step = gSaveContext.ship.tesseract.recruitSteps[recruit];
    return step <= QuestLength(*quest) ? step : TESS_RECRUIT_QUEST_HIDDEN;
}

extern "C" bool Tesseract_DiscoverRecruitQuest(PlayState* play, u8 recruit) {
    if (!Campaign() || play != gPlayState || !QuestFor(recruit) ||
        Tesseract_RecruitQuestStep(recruit) != TESS_RECRUIT_QUEST_HIDDEN) return false;
    gSaveContext.ship.tesseract.recruitSteps[recruit] = TESS_RECRUIT_QUEST_DISCOVERED;
    return true;
}

extern "C" bool Tesseract_AdvanceRecruitQuest(PlayState* play, u8 recruit, u8 expectedStep) {
    const auto* quest = QuestFor(recruit);
    if (!Campaign() || play != gPlayState || !quest || expectedStep < TESS_RECRUIT_QUEST_DISCOVERED ||
        expectedStep >= QuestLength(*quest) || expectedStep != Tesseract_RecruitQuestStep(recruit)) return false;
    gSaveContext.ship.tesseract.recruitSteps[recruit] = expectedStep + 1;
    return true;
}

extern "C" bool Tesseract_CompleteRecruitQuest(PlayState* play, u8 recruit, u8 expectedStep) {
    const auto* quest = QuestFor(recruit);
    if (!Campaign() || play != gPlayState || gSaveContext.gameMode != GAMEMODE_NORMAL ||
        gSaveContext.fileNum >= SaveManager::MaxFiles || !quest || expectedStep != QuestLength(*quest) ||
        expectedStep != Tesseract_RecruitQuestStep(recruit) || !Tesseract_UnlockRecruit(recruit)) return false;

    gSaveContext.ship.tesseract.recruitSteps[recruit] = TESS_RECRUIT_QUEST_COMPLETE;
    Tesseract_UpdateWardrobeProgress(recruit);
    TesseractGear::AwardRecruitGear(recruit);
    Notification::Emit({ .message = std::string(TesseractGear::FighterName(recruit)) + " joined the party.",
                         .fitMessage = true });
    Audio_PlaySfxGeneral(NA_SE_SY_CORRECT_CHIME, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
    Play_PerformSave(play);
    return true;
}

extern "C" bool Tesseract_CanInteractRecruitQuest(PlayState* play) {
    return Campaign() && play == gPlayState && gSaveContext.gameMode == GAMEMODE_NORMAL && Free(play);
}

extern "C" bool Tesseract_RoyalCourtThawed(PlayState* play) {
    if (!play || play->sceneNum != SCENE_ZORAS_DOMAIN || play->roomCtx.curRoom.num != 0 ||
        !LINK_IS_ADULT || !Flags_GetInfTable(INFTABLE_138)) return false;
    // The flag can be set while the ice is still melting. Check live actors
    // because the King's child pointer can outlive the ice actor.
    for (Actor* ice = play->actorCtx.actorLists[ACTORCAT_BG].head; ice; ice = ice->next) {
        if (ice->id == ACTOR_BG_ICE_SHELTER && ice->update && ((ice->params >> 8) & 7) == RED_ICE_KING_ZORA) {
            return false;
        }
    }
    return true;
}

extern "C" bool Tesseract_ShowRecruitQuestText(PlayState* play, const char* text) {
    if (!text || !Tesseract_CanInteractRecruitQuest(play)) return false;
    questNotice = text;
    Message_StartTextbox(play, QuestNotice, nullptr);
    return true;
}

extern "C" void Tesseract_OfferRecruitQuestTalk(PlayState* play, Actor* actor, u8 recruit, u8 expectedStep,
                                               const char* text, bool advanceOnClose) {
    if (!Campaign() || play != gPlayState || !actor) return;
    if (actor->textId == QuestTalk) Actor_ProcessTalkRequest(actor, play);
    if (!text || !QuestFor(recruit) || expectedStep != Tesseract_RecruitQuestStep(recruit) ||
        !Tesseract_CanInteractRecruitQuest(play) || !MayOffer(play, actor) || HasThreat(play) ||
        !Visible(play, &GET_PLAYER(play)->actor, actor)) return;
    if (Actor_OfferTalk(actor, play, 76.0f)) {
        actor->textId = QuestTalk;
        offeredQuestDialogue = { actor, text, recruit, expectedStep, advanceOnClose };
    }
}

extern "C" Actor* Tesseract_FindRecruitQuestSign(PlayState* play, u8 recruit, u8 expectedStep) {
    if (!Campaign() || play != gPlayState || questSignId < 0 || !QuestFor(recruit) ||
        Tesseract_RecruitQuestStep(recruit) != expectedStep) return nullptr;
    for (Actor* actor = play->actorCtx.actorLists[ACTORCAT_NPC].head; actor; actor = actor->next) {
        if (actor->id == questSignId && actor->params == recruit && actor->room == play->roomCtx.curRoom.num &&
            actor->update && reinterpret_cast<QuestSign*>(actor)->step == expectedStep) return actor;
    }
    return nullptr;
}

extern "C" bool Tesseract_SpawnRecruitQuestSign(PlayState* play, u8 recruit, u8 expectedStep, Vec3f pos, s16 yaw,
                                               const char* text, bool advanceOnClose) {
    if (!text || !QuestFor(recruit) || !Tesseract_CanInteractRecruitQuest(play) ||
        Tesseract_RecruitQuestStep(recruit) != expectedStep) return false;
    if (questSignId < 0) {
        ActorDBInit entry = { "Tesseract_RecruitQuest", "Recruitment quest sign", -1, ACTORCAT_NPC,
                              ACTOR_FLAG_FRIENDLY | ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_UPDATE_CULLING_DISABLED,
                              OBJECT_GAMEPLAY_KEEP, sizeof(QuestSign), InitQuestSign, nullptr, UpdateQuestSign,
                              DrawQuestSign, nullptr };
        questSignId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    if (auto* actor = Tesseract_FindRecruitQuestSign(play, recruit, expectedStep)) {
        auto& sign = *reinterpret_cast<QuestSign*>(actor);
        sign.refreshedFrame = play->gameplayFrames;
        sign.text = text;
        sign.advance = advanceOnClose;
        return true;
    }
    pos.y += 55.0f;
    CollisionPoly* floor;
    s32 bg;
    const f32 floorY = BgCheck_EntityRaycastFloor3(&play->colCtx, &floor, &bg, &pos);
    if (!floor || floor->normal.y < 0x4000 || pos.y - floorY > 110.0f) return false;
    if (bg != BGCHECK_SCENE) {
        // The court's permanent ice is a separate floor above the stone, even after the King thaws.
        if (recruit != TESS_RECRUIT_KING_ZORA || !Tesseract_RoyalCourtThawed(play)) return false;
        const auto* ice = DynaPoly_GetActor(&play->colCtx, bg);
        if (!ice || ice->actor.id != ACTOR_BG_SPOT07_TAKI || ice->actor.params != 1) return false;
    }
    auto* actor = Actor_Spawn(&play->actorCtx, play, questSignId, pos.x, floorY, pos.z, 0, yaw, 0, recruit);
    if (!actor || !actor->update) return false;
    auto& sign = *reinterpret_cast<QuestSign*>(actor);
    sign.refreshedFrame = play->gameplayFrames;
    sign.step = expectedStep;
    sign.advance = advanceOnClose;
    sign.text = text;
    return true;
}

extern "C" size_t Tesseract_GetRumorCount() {
    if (!Campaign()) return 0;
    size_t count = 0;
    for (unsigned i = 0; i < 3; ++i) if (LegacyRumor(i)) ++count;
    for (const auto& quest : RecruitQuests) {
        const u8 step = Tesseract_RecruitQuestStep(quest.recruit);
        if (step >= TESS_RECRUIT_QUEST_DISCOVERED && step <= QuestLength(quest)) ++count;
    }
    return count;
}

extern "C" bool Tesseract_GetRumorInfo(size_t index, TesseractRumorInfo* out) {
    if (!out || !Campaign()) return false;
    for (unsigned i = 0; i < 3; ++i) {
        const char* line = LegacyRumor(i);
        if (line && index-- == 0) {
            *out = { nullptr, line, nullptr, 0, 0 };
            return true;
        }
    }
    for (const auto& quest : RecruitQuests) {
        const u8 step = Tesseract_RecruitQuestStep(quest.recruit);
        const u8 total = QuestLength(quest);
        if (step >= TESS_RECRUIT_QUEST_DISCOVERED && step <= total && index-- == 0) {
            const u8 progress = step - 1;
            *out = { quest.region, quest.clue, quest.objectives[progress], progress, total };
            return true;
        }
    }
    return false;
}

extern "C" const char* Tesseract_GetRumor(size_t index) {
    TesseractRumorInfo info{};
    return Tesseract_GetRumorInfo(index, &info) ? info.clue : nullptr;
}

extern "C" unsigned Tesseract_NaviHeardCount() {
    return Campaign() ? std::popcount(gSaveContext.ship.tesseract.naviHeard) : 0;
}
extern "C" unsigned Tesseract_NaviKnownCount() {
    return Campaign() ? std::popcount(gSaveContext.ship.tesseract.naviKnown) : 0;
}
extern "C" const char* Tesseract_NaviMemoryName(unsigned i) {
    return Campaign() && i < ARRAY_COUNT(Memories) && (gSaveContext.ship.tesseract.naviKnown & (1u << Memories[i].bit))
               ? Memories[i].name
               : nullptr;
}
extern "C" bool Tesseract_NaviMemoryHeard(unsigned i) {
    return Campaign() && i < ARRAY_COUNT(Memories) && (gSaveContext.ship.tesseract.naviHeard & (1u << Memories[i].bit));
}
extern "C" bool Tesseract_IsNaviStoryHint(u16 textId) {
    return MemoryMask(textId) != 0;
}
extern "C" bool Tesseract_ReplayNavi(unsigned i) {
    if (!Tesseract_NaviMemoryName(i) || replay >= 0 || HasThreat(gPlayState)) return false;
    replay = i;
    return true;
}

// Keep the party visible while a companion speaks. Field control and combat remain suspended.
extern "C" bool Tesseract_ShowAgeGreetingParty(PlayState* play) {
    return greeting && Campaign() && play == gPlayState && !play->roomCtx.status &&
           play->transitionMode == TRANS_MODE_OFF && play->transitionTrigger == TRANS_TRIGGER_OFF &&
           play->msgCtx.msgMode != MSGMODE_NONE && play->msgCtx.textId == AgeGreeting &&
           play->msgCtx.talkActor && play->msgCtx.talkActor == Speaker(greeting->recruit);
}

extern "C" void Tesseract_CompleteStoryText(PlayState* play, u16 id, bool skipped) {
    if (!Campaign() || play != gPlayState || play->transitionTrigger != TRANS_TRIGGER_OFF) return;
    if (id == AgeGreeting) {
        // A deliberate fast dismissal counts. A scene transition or lost speaker never consumes the line.
        if (greeting && play->msgCtx.talkActor && play->msgCtx.talkActor == Speaker(greeting->recruit)) {
            gSaveContext.ship.tesseract.ageDiscoveries |= greeting->bit;
        }
        greeting = nullptr;
        return;
    }
    if (id == QuestTalk) {
        const QuestDialogue dialogue = activeQuestDialogue;
        activeQuestDialogue = {};
        if (!skipped && dialogue.actor && play->msgCtx.talkActor == dialogue.actor) {
            if (!dialogue.advance) {
                Tesseract_AcceptRecruitEncounter(play, dialogue.actor, dialogue.recruit, dialogue.step);
                return;
            }
            const auto* quest = QuestFor(dialogue.recruit);
            if (dialogue.step == TESS_RECRUIT_QUEST_HIDDEN) {
                Tesseract_DiscoverRecruitQuest(play, dialogue.recruit);
            } else if (quest && dialogue.step == QuestLength(*quest)) {
                Tesseract_CompleteRecruitQuest(play, dialogue.recruit, dialogue.step);
            } else {
                Tesseract_AdvanceRecruitQuest(play, dialogue.recruit, dialogue.step);
            }
        }
        return;
    }
    auto& r = gSaveContext.ship.tesseract;
    auto* player = GET_PLAYER(play);
    if (player && player->naviActor && play->msgCtx.talkActor == player->naviActor) {
        const u32 bit = MemoryMask(id);
        if (bit) {
            r.naviKnown |= bit;
            if (!skipped && !(r.naviHeard & bit)) {
                r.naviHeard |= bit;
                if (r.naviHeard == TESS_NAVI_HINT_MASK && Tesseract_UnlockRecruit(TESS_RECRUIT_NAVI)) {
                    notification = FourthMember;
                }
            }
            return;
        }
    }
    if (skipped) return;
    if (id >= FirstLesson && id <= IceLesson && AtLesson(play, r.sheikStep) && id == FirstLesson + r.sheikStep) {
        ++r.sheikStep;
    } else if (id == TrialIntro && visitor && visitor->actor.params == TESS_RECRUIT_SHEIK && MeetingScene(play, TESS_RECRUIT_SHEIK)) {
        visitor->practicing = true;
        visitor->shieldTicks = 0;
        visitor->clock = 0;
        visitor->drill = 0;
        visitor->target.base.acFlags &= ~AC_HIT;
    } else if (id == MeetHero && visitor && visitor->actor.params == TESS_RECRUIT_COUNTERPART && MeetingScene(play, TESS_RECRUIT_COUNTERPART)) {
        if (Tesseract_UnlockRecruit(TESS_RECRUIT_COUNTERPART)) {
            notification = HeroJoined;
            Play_PerformSave(play);
        }
    } else if (id == ForgeRequest && gSaveContext.bgsFlag && !r.forgeStep) {
        r.forgeStep = 1;
    } else if (id == ForgeJoin && r.forgeStep == 3 && gSaveContext.bgsFlag) {
        if (Tesseract_UnlockRecruit(TESS_RECRUIT_BIGGORON)) {
            Notification::Emit({ .message = "Biggoron joined the party." });
        }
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

// Center the diagonal get-item hilt on the palm with the blade along local +X.
extern "C" void Tesseract_DrawScoutBlade(PlayState* play, Gfx** gfx, float scale) {
    Matrix_Push();
    Matrix_RotateZ(-M_PI / 4, MTXMODE_APPLY);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    Matrix_Translate(17.0f, 17.0f, 0.0f, MTXMODE_APPLY);
    gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
    gSPDisplayList((*gfx)++, (Gfx*)gGiKokiriSwordDL);
    Matrix_Pop();
}

extern "C" Gfx* Tesseract_ScoutSpear(PlayState* play) {
    return ScoutSpear(play);
}

extern "C" void Tesseract_DrawOppositeHero(PlayState* play, Vec3s* joints) {
    Tesseract_DrawOppositeHeroCombat(play, joints, TESS_HERO_COMBAT_REST);
}

extern "C" void Tesseract_DrawOppositeHeroCombat(PlayState* play, Vec3s* joints, TesseractHeroCombatPose pose) {
    HeroDraw draw{ pose };
    if ((pose == TESS_HERO_COMBAT_SWORD || pose == TESS_HERO_COMBAT_SPEAR || pose == TESS_HERO_COMBAT_SHIELD) &&
        !Tesseract_TrialRunning()) {
        const auto* main = TesseractGear::Worn(TESS_RECRUIT_COUNTERPART, TESS_MAIN_HAND);
        const auto* off = TesseractGear::Worn(TESS_RECRUIT_COUNTERPART, TESS_OFF_HAND);
        if (main) draw.main = main->base;
        if (off && off != main && pose != TESS_HERO_COMBAT_SHIELD) draw.off = off->base;
    }
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Gfx*& opa = play->state.gfxCtx->polyOpa.p;
    // Animate the visitor independently of the player's face and the gameplay random stream.
    static const char* const eyes[][3] = {
        { gLinkAdultEyesOpenTex, gLinkAdultEyesHalfTex, gLinkAdultEyesClosedfTex },
        { gLinkChildEyesOpenTex, gLinkChildEyesHalfTex, gLinkChildEyesClosedfTex },
    };
    static const char* const mouths[][2] = {
        { gLinkAdultMouth1Tex, gLinkAdultMouth2Tex }, { gLinkChildMouth1Tex, gLinkChildMouth2Tex },
    };
    const u32 blink = (play->gameplayFrames + 37) % 101;
    if (pose == TESS_HERO_COMBAT_REST && blink < 3) draw.eye = blink == 1 ? 2 : 1;
    if (greeting && greeting->recruit == TESS_RECRUIT_COUNTERPART && Tesseract_ShowAgeGreetingParty(play) &&
        play->msgCtx.msgMode == MSGMODE_TEXT_DISPLAYING) draw.mouth = (play->gameplayFrames >> 2) & 1;
    gSPSegment(opa++, 0x08, (uintptr_t)eyes[LINK_IS_CHILD][draw.eye]);
    gSPSegment(opa++, 0x09, (uintptr_t)mouths[LINK_IS_CHILD][draw.mouth]);
    // Adult Link calls this segment from his limbs. Skull Kid uses it to set black.
    gSPSegment(opa++, 0x0C, (uintptr_t)gCullBackDList);
    gDPSetEnvColor(opa++, 30, 105, 50, 255);
    SkelAnime& skeleton = GET_PLAYER(play)->skelAnime;
    SkelAnime_DrawFlexLod(play, skeleton.skeleton, joints, skeleton.dListCount, HeroLimb, HeroWeapon, &draw, 0);
}

extern "C" void Tesseract_UpdateCompanionTalk(PlayState* play, Actor* actor, u8 recruit) {
    if (!Campaign() || play != gPlayState || !actor || recruit == TESS_RECRUIT_NONE || recruit >= TESS_RECRUIT_COUNT ||
        !Tesseract_IsInParty(recruit)) return;
    speakers[recruit] = actor;
    if (actor->textId == PartyTalk) Actor_ProcessTalkRequest(actor, play);
    if (!Free(play) || !actor->isDrawn) return;
    if (recruit == TESS_RECRUIT_SHEIK && LINK_IS_CHILD &&
        !(gSaveContext.ship.tesseract.ageDiscoveries & TESS_ZELDA_SEEN) && AgeSpeakerVisible(play, actor)) {
        gSaveContext.ship.tesseract.ageDiscoveries |= TESS_ZELDA_SEEN;
    }
    talkCandidates |= 1ULL << recruit;
    const bool danger = HasThreat(play);
    if (!danger && (witnessMask & (1ULL << recruit)) &&
        Flags_GetEventChkInf(EVENTCHKINF_BOMBED_DODONGOS_CAVERN_ENTRANCE) &&
        SpeakVisibleRemark(play, actor, recruit, nullptr, "There's our way in.",
                           "The blast cleared the entrance. We can reach the cavern now.", CavernOpenedSeen,
                           RemarkPriority::Context)) {
        return;
    }
    if (recruit == TESS_RECRUIT_DARUNIA && LINK_IS_CHILD && !danger) {
        auto& save = gSaveContext.ship.tesseract;
        const bool remembered = save.witnessedMeetings & DaruniaMeeting;
        if (play->sceneNum == SCENE_GORON_CITY && !(roomEvents & TimelineMeetingSeen) &&
            !(save.meetingsThisCycle & DaruniaMeeting)) {
            for (Actor* npc = play->actorCtx.actorLists[ACTORCAT_NPC].head; npc; npc = npc->next) {
                if (npc->id != ACTOR_EN_DU) continue;
                const char* line = remembered ? "There's that scowl again." : "That's me all right.";
                if (SpeakMeeting(play, actor, recruit, npc, DaruniaMeeting, line,
                                 "I know that scowl. Let him speak for himself, brother.")) return;
            }
        }
        if (!(roomEvents & CavernSealedSeen) && play->sceneNum == SCENE_DEATH_MOUNTAIN_TRAIL &&
            !Flags_GetEventChkInf(EVENTCHKINF_BOMBED_DODONGOS_CAVERN_ENTRANCE)) {
            for (Actor* rock = play->actorCtx.actorLists[ACTORCAT_PROP].head; rock; rock = rock->next) {
                if (rock->id != ACTOR_BG_SPOT16_BOMBSTONE || rock->params != 0xFF) continue;
                if (SpeakVisibleRemark(play, actor, recruit, rock, "The cavern's\nstill sealed.",
                                       "Back here already, brother? That boulder is still in our way.",
                                       CavernSealedSeen, RemarkPriority::Context)) return;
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
            if (side < -0x1800 && side > -0x6000 && ABS((s32)approach) < 0x2600) {
                if (SpeakVisibleRemark(play, actor, recruit, e, LINK_IS_CHILD ? "Zelda. On your left." : "Sheik. On your left.",
                                       "The enemy was closing on your ally's left flank.", 2)) return;
            }
        }
    }
    if (danger && !(roomEvents & 4)) {
        Actor* enemy = GET_PLAYER(play)->focusActor;
        if (enemy && (enemy->flags & ACTOR_FLAG_HOSTILE)) {
            SpeakVisibleRemark(play, actor, recruit, enemy, Remarks[recruit].danger, Remarks[recruit].talk, 4);
        }
    } else if (!danger && actor->xzDistToPlayer < 150.0f && play->gameplayFrames > 45) {
        if (ContextRemark(play, actor, recruit)) return;
        if (!(roomEvents & AmbientRemarkSeen)) {
            SpeakVisibleRemark(play, actor, recruit, nullptr, Remarks[recruit].look, Remarks[recruit].talk,
                               AmbientRemarkSeen, RemarkPriority::Ambient);
        }
    }
}

extern "C" void Tesseract_CompanionSawGuardBreak(PlayState* play, Actor* target) {
    if (!Campaign() || !Free(play) || (roomEvents & 8)) return;
    Actor* saria = Speaker(TESS_RECRUIT_SARIA);
    if (saria && target) {
        const char* line = gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK ? "Now, Link!" : "Now, Linkle!";
        SpeakVisibleRemark(play, saria, TESS_RECRUIT_SARIA, target, line,
                           "The guard dropped just then. That's our opening.", 8, RemarkPriority::Urgent);
    }
}

extern "C" bool Tesseract_ScoutWarning(PlayState* play, Actor* actor, u8 recruit, Actor* threat, const char* line) {
    if (!Campaign() || !Free(play) || !actor || !actor->isDrawn || !threat ||
        !Tesseract_IsInParty(recruit) || (GET_PLAYER(play)->actor.flags & ACTOR_FLAG_TALK)) return false;
    // A trail mark can be heard before the enemy clears cover.
    if (!Speak(actor, recruit, recruit == TESS_RECRUIT_FADO ? nullptr : threat,
               line, nullptr, RemarkPriority::Urgent)) return false;
    bubbleTimer = 28;
    return true;
}

extern "C" bool Tesseract_NaviWarn(PlayState* play, Actor* threat, const char* line) {
    if (!Campaign() || !Free(play)) return false;
    Player* player = GET_PLAYER(play);
    Actor* navi = player->naviActor;
    if ((player->actor.flags & ACTOR_FLAG_TALK) || player->naviTextId < 0 ||
        !Visible(play, &player->actor, navi) || !Visible(play, navi, threat)) {
        return false;
    }
    if (!Speak(navi, TESS_RECRUIT_NAVI, threat, line, nullptr, RemarkPriority::Urgent)) return false;
    bubbleTimer = 28;
    return true;
}

extern "C" void Tesseract_StoryNamedPack(PlayState* play, Actor* lead, bool swift, const char* warning) {
    if (!Campaign() || !Free(play) || !lead || (roomEvents & 16)) return;
    for (u8 recruit : gSaveContext.ship.tesseract.activeParty) {
        Actor* actor = Speaker(recruit);
        const char* call = warning ? warning : swift ? "That one moves fast!" : "Watch its reach!";
        const char* response = warning ? nullptr : swift ? "The leader crosses the gap quickly. Keep space around you." :
                                                            "That leader has a long reach. Step outside its swing.";
        if (SpeakVisibleRemark(play, actor, recruit, lead, call, response, 16, RemarkPriority::Urgent)) break;
    }
}

extern "C" void Tesseract_StoryDungeonEvent(PlayState* play, Actor* subject, u8 cue) {
    static const char* calls[] = { "Our rupees!", "It's about to flee!", "Someone needs help!" };
    static const char* replies[] = { "I saw that thief reach for the purse.", "It was preparing to vanish in smoke.",
                                     "That traveler was already under attack when we arrived." };
    if (!Campaign() || !Free(play) || !subject || cue >= ARRAY_COUNT(calls)) return;
    const unsigned seen = 32u << cue;
    if (roomEvents & seen) return;
    for (u8 recruit : gSaveContext.ship.tesseract.activeParty) {
        Actor* speaker = Speaker(recruit);
        if (SpeakVisibleRemark(play, speaker, recruit, subject, calls[cue], replies[cue], seen, RemarkPriority::Urgent)) break;
    }
}

extern "C" void Tesseract_StoryRegionalOutcome(PlayState* play, Actor* subject, u8 cue) {
    static const char* calls[] = { "They're back.", "Some stalls are running low.", "The supplies are back." };
    static const char* replies[] = {
        "The returning party has had time to report. Ask them what happened before you set out.",
        "The stall has fewer goods than usual. Read the current price before you commit to a trade.",
        "The merchant has fresh stock again. Check what's on offer before you leave.",
    };
    if (!Campaign() || play != gPlayState || !Free(play) || !subject || cue >= ARRAY_COUNT(calls)) return;
    const unsigned seen = 1u << (12 + cue);
    if (roomEvents & seen) return;
    for (u8 recruit : gSaveContext.ship.tesseract.activeParty) {
        Actor* actor = Speaker(recruit);
        if (SpeakVisibleRemark(play, actor, recruit, subject, calls[cue], replies[cue], seen, RemarkPriority::Context)) break;
    }
}
