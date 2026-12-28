#pragma once

#include "z64save.h"

#ifdef __cplusplus
#include "z64.h"
#endif

struct Actor;
struct PlayState;

typedef enum {
    TESS_AFFINITY_PHYSICAL, TESS_AFFINITY_FIRE, TESS_AFFINITY_ICE, TESS_AFFINITY_WATER, TESS_AFFINITY_LIGHT,
    TESS_AFFINITY_SHADOW, TESS_AFFINITY_MAGIC, TESS_AFFINITY_SLOW, TESS_AFFINITY_POISON, TESS_AFFINITY_COUNT
} TesseractAffinity;
typedef enum { TESS_OUTCOME_HIT, TESS_OUTCOME_GUARD, TESS_OUTCOME_INTERRUPT, TESS_OUTCOME_SUPPORT } TesseractOutcome;
typedef enum {
    TESS_TRIAL_LIGHT_OPENING, TESS_TRIAL_INTERRUPT, TESS_TRIAL_MOVING_SHOT, TESS_TRIAL_GUARD_BREAK, TESS_TRIAL_RECOVERY,
    TESS_TRIAL_TETHER, TESS_TRIAL_RESCUE, TESS_TRIAL_HOVER, TESS_TRIAL_EVADE, TESS_TRIAL_FLANK,
    TESS_TRIAL_PROJECTILE_GUARD, TESS_TRIAL_BLOCK, TESS_TRIAL_COUNTER, TESS_TRIAL_FEINT, TESS_TRIAL_CASTER_INTERRUPT,
    TESS_TRIAL_MARK, TESS_TRIAL_WARD, TESS_TRIAL_RESCUE_SHOT, TESS_TRIAL_FOLLOW_UP,
    TESS_TRIAL_COMPANION_HIT, TESS_TRIAL_COMPANION_SUPPORT
} TesseractTrialEvent;
typedef struct {
    u8 level, power;
    u32 xp, nextXp, rebirths;
    u64 virtualLevel;
    s32 base[TESS_STAT_COUNT], growth[TESS_STAT_COUNT], permanent[TESS_STAT_COUNT];
    s32 gear[TESS_STAT_COUNT], total[TESS_STAT_COUNT];
    s32 hp, currentHp, mana, currentMana, melee, spell, armor, stagger;
    s16 innate[TESS_AFFINITY_COUNT], effective[TESS_AFFINITY_COUNT];
} TesseractFighterSheet;

#ifdef __cplusplus
extern "C" {
#endif

// Fighter zero is the current player lead. Companion fighter IDs are the recruit IDs.
bool Tesseract_GetFighterSheet(u8 fighter, TesseractFighterSheet* out);
u32 Tesseract_XpToNextLevel(u8 level);
f32 Tesseract_ActiveAverage(void);
void Tesseract_AwardQuestXP(void);
void Tesseract_AwardEncounterXP(u32 xp);
void Tesseract_BeginEncounter(u64 participants);
bool Tesseract_Rebirth(u8 fighter, u8 stat);
bool Tesseract_CanUseTechnique(u8 fighter, u8 action);
const char* Tesseract_TechniqueName(u8 fighter, u8 action);
u8 Tesseract_TechniqueLevel(u8 action);
const char* Tesseract_AffinityName(u8 affinity);
const char* Tesseract_BurstName(u8 fighter);
void Tesseract_RecordContribution(u8 fighter, u8 outcome);
bool Tesseract_FullPower(u8 fighter);
bool Tesseract_TrySpendPower(u8 fighter);
bool Tesseract_DrainPower(u8 fighter, u8 amount);
bool Tesseract_TrySpendMana(u8 fighter, u16 amount);
void Tesseract_RestoreMana(u8 fighter, u16 amount);
s32 Tesseract_ChangeFighterHealth(struct PlayState* play, u8 fighter, s32 amount);
bool Tesseract_ReviveAlly(u8 caster, u8 recipient);
bool Tesseract_RecordFirstPaidCombatRevive(u8 caster);
bool Tesseract_RecentlyRevived(struct PlayState* play, u8 fighter);
void Tesseract_ClearRecentRevival(u8 fighter);
void Tesseract_RestParty(struct PlayState* play);
s16 Tesseract_LeadHealthLimit(void);
s16 Tesseract_LeadMagicLimit(s16 nativeLimit);
void Tesseract_ClampLeadMagic(void);
s16 Tesseract_LeadHealthChange(s16 amount);
void Tesseract_FillLeadMagic(void);
void Tesseract_RestoreLeadMagicOverflow(s16 amount);
const char* Tesseract_StartTrial(u8 fighter, bool mastery);
void Tesseract_TrialEvent(u8 fighter, u8 event, const struct Actor* opponent);
bool Tesseract_TrialNeeds(u8 fighter, u8 event);
bool Tesseract_TrialRunning(void);
bool Tesseract_IsTrialTarget(const struct Actor* opponent);
const char* Tesseract_TrialPrompt(void);
u8 Tesseract_TrialMisses(void);
const char* Tesseract_TrialObjective(void);
void Tesseract_CancelTrial(void);
bool Tesseract_SetNaviLook(u8 look);

#ifdef __cplusplus
}

bool Tesseract_ReviveAlly(u8 caster, u8 recipient, bool quietLens);
s32 Tesseract_ChangeFighterHealth(PlayState* play, u8 fighter, s32 amount, bool& fairyConsumed);
Actor* Tesseract_TrialTarget(PlayState* play, u8 fighter, u8& action);
void Tesseract_RecordEarlyParry(PlayState* play);
bool Tesseract_UseEarlyParry(PlayState* play);
void Tesseract_InvalidateEarlyParry(u32 copy);
bool Tesseract_UseEncounterArtifact(u8 fighter);
bool Tesseract_UseTemperedHeart(PlayState* play, u8 fighter);
void Tesseract_RecordRedoubtProtection(PlayState* play, const Actor* wearer, u8 recipient, const Actor* ally);
bool Tesseract_RedoubtActive(PlayState* play, const Actor* wearer);
void Tesseract_InvalidateRedoubt();
void Tesseract_OpenQuickCast(PlayState* play, u8 fighter);
bool Tesseract_UseQuickCast(PlayState* play, u8 fighter);
u8 Tesseract_ExpansionTrialEvent(u8 fighter);
void Tesseract_TrialLeadStrike(const Actor* opponent);
constexpr u16 TesseractReviveManaCost = 3;
constexpr u16 TesseractRecruitAidManaCost = 3;
Actor* Tesseract_ActiveCompanion(u8 fighter, bool includeDowned = false);
void Tesseract_EndTrialTechniques(u8 fighter);
bool Tesseract_TrialReady(u8 fighter, const Actor* target, int windup);
bool Tesseract_TrialWindingUp(const Actor* target);
void Tesseract_TrialFeint(Actor* foe, Actor* fighter);
bool Tesseract_TrialProjectile(const Collider* attack);
bool Tesseract_TrialAttackMissed(const Collider* attack, const Collider* receiver);
bool Tesseract_TrialAllowsReceiver(const Collider* attack, const Collider* receiver);
bool Tesseract_TrialInput(PlayState* play, Input* input);
void Tesseract_TrialHoverStrip(Actor* fighter, const Vec3f& landing);
bool Tesseract_TrialOnStrip(const Actor* fighter, const Vec3f& position);
#endif
