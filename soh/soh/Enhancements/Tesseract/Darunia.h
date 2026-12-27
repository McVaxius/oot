#pragma once

#include "z64.h"

#ifdef __cplusplus
bool Tesseract_PilotStep(PlayState* play, Actor& actor, Vec3f point);
bool Tesseract_MoltenFoothold(PlayState* play, const Actor& ally, Vec3f point, CollisionPoly* poly, s32 bg);
bool Tesseract_SafePartyAnchor(PlayState* play, const Player& player);
Actor* Tesseract_SelectPartyTarget(PlayState* play, Actor& actor, u8 fighter, u8& action, bool signatureReady);
bool Tesseract_DaruniaTechniqueMatches(PlayState* play, Actor* target, u8 action);
bool Tesseract_DaruniaMeleeContact(const Collider* attack, const ColliderInfo* element);
bool Tesseract_DaruniaWaveBearing(const Collider* attack, const ColliderInfo* element, s16* bearing);
bool Tesseract_DaruniaOpenedGuard(Actor* target);
bool Tesseract_StartDaruniaBurst(PlayState* play, Actor* target);
f32 Tesseract_DaruniaHitDamage(PlayState* play, const Collider* attacker, const Collider* receiver, f32 damage);
void Tesseract_DaruniaSetOrder(bool focus, bool regroup);
const char* Tesseract_DaruniaFeedback();
Actor* Tesseract_DaruniaActor(bool includeDowned = false);
struct TesseractPartyBody {
    ColliderCylinder collider;
    s16 recovery;
    s16 stagger;
    u8 thirdBeatStagger;
    bool down;
};
void Tesseract_InitPartyBody(PlayState* play, Actor& actor, TesseractPartyBody& body, s16 radius, s16 height);
bool Tesseract_UpdatePartyBody(PlayState* play, Actor& actor, TesseractPartyBody& body, u8 fighter, bool brace,
                              s32 chipResistance = 0, bool slowAndSure = false);

const Actor* Tesseract_SplitGuardAttacker(PlayState* play, const ColliderInfo* hit);
bool Tesseract_SplitGuardFighterLive(PlayState* play, const Actor* actor);
void Tesseract_RookInjury(PlayState* play, u8 fighter, const Collider& body, const ColliderInfo& hit, bool survived);
void Tesseract_ForgetRookVictim(u8 fighter);
void Tesseract_ChargeHeldSpark(PlayState* play, Actor& actor);
bool Tesseract_HeldSparkBlocks(PlayState* play, const Collider* attack, const Collider* receiver);
void Tesseract_StopGuardProjectile(const Collider* attack);
void Tesseract_ResetHammerEncounter();
void Tesseract_DaruniaBracePaid(PlayState* play, const Actor& actor);
bool Tesseract_DaruniaMendedBlock(PlayState* play, const Actor& actor);
void Tesseract_DaruniaMendedPaid(PlayState* play, const Actor& actor, bool braced);
void Tesseract_TremorMailPaid(PlayState* play, const Actor& actor, s32 armor, s32 armored);
void Tesseract_DaruniaLostHalfHealth(PlayState* play);
void Tesseract_ObserveForgeGuard(PlayState* play, const Collider* attack, const ColliderInfo* element,
                                 const Collider* receiver, const ColliderInfo* hit);
void Tesseract_ForgeIronhide(PlayState* play, Actor* target, const ColliderInfo* hit);
extern "C" {
#endif

bool Tesseract_DaruniaAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver);
void Tesseract_DaruniaShieldContact(const Collider* attacker, const Collider* receiver);
void Tesseract_ForgeGuardDropped(PlayState* play, Actor* target);
void Tesseract_ForgeWolfosStagger(PlayState* play, Actor* target, u8 previousHealth);
void Tesseract_SplitGuardDamageLanded(Actor* target, u8 previousHealth);
void Tesseract_ObserveForgeDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                   u8 accumulated);
bool Tesseract_OpeningCutBonus(Actor* target);

#ifdef __cplusplus
}
#endif
