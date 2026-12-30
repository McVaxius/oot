#pragma once

#include "z64.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char* region;
    const char* clue;
    const char* objective;
    u8 progress;
    u8 total;
} TesseractRumorInfo;

enum { TESS_RECRUIT_QUEST_HIDDEN, TESS_RECRUIT_QUEST_DISCOVERED, TESS_RECRUIT_QUEST_COMPLETE = 0xFF };
u8 Tesseract_RecruitQuestStep(u8 recruit);
bool Tesseract_DiscoverRecruitQuest(PlayState* play, u8 recruit);
bool Tesseract_AdvanceRecruitQuest(PlayState* play, u8 recruit, u8 expectedStep);
bool Tesseract_CompleteRecruitQuest(PlayState* play, u8 recruit, u8 expectedStep);
bool Tesseract_CanInteractRecruitQuest(PlayState* play);
bool Tesseract_RoyalCourtThawed(PlayState* play);
bool Tesseract_ShowRecruitQuestText(PlayState* play, const char* text);
void Tesseract_OfferRecruitQuestTalk(PlayState* play, Actor* actor, u8 recruit, u8 expectedStep, const char* text,
                                    bool advanceOnClose);
bool Tesseract_SpawnRecruitQuestSign(PlayState* play, u8 recruit, u8 expectedStep, Vec3f pos, s16 yaw, const char* text,
                                    bool advanceOnClose);
Actor* Tesseract_FindRecruitQuestSign(PlayState* play, u8 recruit, u8 expectedStep);
void Tesseract_AcceptRecruitEncounter(PlayState* play, Actor* contact, u8 recruit, u8 step);
Actor* Tesseract_RecruitEncounterFoe(PlayState* play, bool protectOnly);
bool Tesseract_RecruitFoeWindingUp(const Actor* actor);
size_t Tesseract_GetRumorCount(void);
const char* Tesseract_GetRumor(size_t index);
bool Tesseract_GetRumorInfo(size_t index, TesseractRumorInfo* out);
unsigned Tesseract_NaviHeardCount(void);
unsigned Tesseract_NaviKnownCount(void);
const char* Tesseract_NaviMemoryName(unsigned index);
bool Tesseract_NaviMemoryHeard(unsigned index);
bool Tesseract_IsNaviStoryHint(u16 textId);
bool Tesseract_ReplayNavi(unsigned index);
bool Tesseract_ShowAgeGreetingParty(PlayState* play);
void Tesseract_CompleteStoryText(PlayState* play, u16 textId, bool skipped);
void Tesseract_ForgeTektite(PlayState* play, const ColliderInfo* hit);
void Tesseract_FairyBlessing(void);
void Tesseract_DrawOppositeHero(PlayState* play, Vec3s* joints);
enum TesseractHeroCombatPose {
    TESS_HERO_COMBAT_REST,
    TESS_HERO_COMBAT_SWORD,
    TESS_HERO_COMBAT_SPEAR,
    TESS_HERO_COMBAT_BOW,
    TESS_HERO_COMBAT_SHIELD,
    TESS_HERO_COMBAT_BOW_DRAW,
};
Gfx* Tesseract_ScoutSpear(PlayState* play);
void Tesseract_DrawScoutBlade(PlayState* play, Gfx** gfx, float scale);
void Tesseract_DrawOppositeHeroCombat(PlayState* play, Vec3s* joints, enum TesseractHeroCombatPose pose);
void Tesseract_UpdateCompanionTalk(PlayState* play, Actor* actor, u8 recruit);
void Tesseract_CompanionSawGuardBreak(PlayState* play, Actor* target);
bool Tesseract_ScoutWarning(PlayState* play, Actor* actor, u8 recruit, Actor* threat, const char* line);
bool Tesseract_NaviWarn(PlayState* play, Actor* threat, const char* line);
void Tesseract_StoryNamedPack(PlayState* play, Actor* lead, bool swift, const char* warning);
void Tesseract_StoryDungeonEvent(PlayState* play, Actor* subject, u8 cue);
enum { TESS_STORY_PARTY_RETURNED, TESS_STORY_MARKET_SHORTAGE, TESS_STORY_MARKET_RESTOCKED };
void Tesseract_StoryRegionalOutcome(PlayState* play, Actor* subject, u8 cue);

#ifdef __cplusplus
}
#endif
