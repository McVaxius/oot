#include "Companions.h"
#include "Appearance.h"
#include "Campaign.h"
#include "Darunia.h"
#include "DungeonEvents.h"
#include "Encounters.h"
#include "Gear.hpp"
#include "HeroCombat.h"
#include "Progression.h"
#include "Saria.h"
#include "Story.h"
#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/nametag.h"
#include "soh/Notification/Notification.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"
#include "soh/frame_interpolation.h"
#include "soh/resource/type/Skeleton.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <libultraship/bridge/consolevariablebridge.h>
#include <limits>
#include <string>
#include <vector>

extern "C" {
#include "global.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "objects/object_rl/object_rl.h"
#include "objects/object_ru1/object_ru1.h"
#include "objects/object_ru2/object_ru2.h"
#include "objects/object_im/object_im.h"
#include "objects/object_nb/object_nb.h"
#include "objects/object_xc/object_xc.h"
#include "objects/object_oF1d_map/object_oF1d_map.h"
#include "objects/object_geldb/object_geldb.h"
#include "objects/object_ane/object_ane.h"
#include "objects/object_boj/object_boj.h"
#include "objects/object_daiku/object_daiku.h"
#include "objects/object_dog/object_dog.h"
#include "objects/object_ds/object_ds.h"
#include "objects/object_fa/object_fa.h"
#include "objects/object_fish/object_fish.h"
#include "objects/object_fu/object_fu.h"
#include "objects/object_ge1/object_ge1.h"
#include "objects/object_gla/object_gla.h"
#include "objects/object_horse/object_horse.h"
#include "objects/object_horse_link_child/object_horse_link_child.h"
#include "objects/object_in/object_in.h"
#include "objects/object_ka/object_ka.h"
#include "objects/object_km1/object_km1.h"
#include "objects/object_kw1/object_kw1.h"
#include "objects/object_kz/object_kz.h"
#include "objects/object_ma1/object_ma1.h"
#include "objects/object_ma2/object_ma2.h"
#include "objects/object_masterzoora/object_masterzoora.h"
#include "objects/object_md/object_md.h"
#include "objects/object_mk/object_mk.h"
#include "objects/object_niw/object_niw.h"
#include "objects/object_os/object_os.h"
#include "objects/object_os_anime/object_os_anime.h"
#include "objects/object_owl/object_owl.h"
#include "objects/object_poh/object_poh.h"
#include "objects/object_ps/object_ps.h"
#include "objects/object_sd/object_sd.h"
#include "objects/object_shopnuts/object_shopnuts.h"
#include "objects/object_sk2/object_sk2.h"
#include "objects/object_skj/object_skj.h"
#include "objects/object_ta/object_ta.h"
#include "objects/object_tk/object_tk.h"
#include "objects/object_toryo/object_toryo.h"
#include "objects/object_zl1/object_zl1.h"
#include "objects/object_zo/object_zo.h"
#include "overlays/ovl_En_Sth/ovl_En_Sth.h"
#include "objects/object_gi_arrow/object_gi_arrow.h"
#include "objects/object_gi_bomb_1/object_gi_bomb_1.h"
#include "objects/object_gi_bow/object_gi_bow.h"
#include "objects/object_gi_glasses/object_gi_glasses.h"
#include "objects/object_gi_hammer/object_gi_hammer.h"
#include "objects/object_gi_hookshot/object_gi_hookshot.h"
#include "objects/object_gi_longsword/object_gi_longsword.h"
#include "objects/object_gi_shield_1/object_gi_shield_1.h"
#include "objects/object_gi_shield_2/object_gi_shield_2.h"
#include "objects/object_gi_stick/object_gi_stick.h"
#include "objects/object_gi_shield_3/object_gi_shield_3.h"
#include "src/overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "src/overlays/actors/ovl_En_Anubice/z_en_anubice.h"
#include "src/overlays/actors/ovl_En_Anubice_Fire/z_en_anubice_fire.h"
#include "src/overlays/actors/ovl_En_Nutsball/z_en_nutsball.h"
#include "src/overlays/actors/ovl_En_Okuta/z_en_okuta.h"
#include "src/overlays/actors/ovl_En_Poh/z_en_poh.h"
#include "src/overlays/actors/ovl_En_Bb/z_en_bb.h"
#include "src/overlays/actors/ovl_En_Ge1/z_en_ge1.h"
#include "src/overlays/actors/ovl_En_Ik/z_en_ik.h"
#include "src/overlays/actors/ovl_En_In/z_en_in.h"
#include "src/overlays/actors/ovl_En_Ma2/z_en_ma2.h"
#include "src/overlays/actors/ovl_En_Mb/z_en_mb.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
#include "src/overlays/actors/ovl_En_Tite/z_en_tite.h"
#include "src/overlays/actors/ovl_En_Wf/z_en_wf.h"
#include "src/overlays/actors/ovl_Magic_Fire/z_magic_fire.h"
void SkelAnime_GetFrameData(AnimationHeader*, s32, s32, Vec3s*);
void EnAnubice_ShootFireball(EnAnubice*, PlayState*);
void EnAnubice_SetupIdle(EnAnubice*, PlayState*);
void EnPoh_Idle(EnPoh*, PlayState*);
void EnBb_Green(EnBb*, PlayState*);
void EnMb_SpearGuardPrepareAndCharge(EnMb*, PlayState*);
void EnMb_SpearPatrolPrepareAndCharge(EnMb*, PlayState*);
void EnMb_SetupSpearEndChargeQuick(EnMb*);
void EnTest_SlashDown(EnTest*, PlayState*);
void EnTest_SlashDownEnd(EnTest*, PlayState*);
void EnTest_Recoil(EnTest*, PlayState*);
void EnTest_Stunned(EnTest*, PlayState*);
void EnTest_SetupRecoil(EnTest*);
void EnTest_SetupStunned(EnTest*);
void EnTest_OpenFirstThroughGuard(EnTest*);
extern PlayState* gPlayState;
}

bool Tesseract_GoronShellWardrobe(float tuck) {
    return tuck >= 0.65f;
}

bool Tesseract_BeginGoronRollDraw(PlayState* play, const void* key, u8 recruit, float tuck, float angle,
                                 float footLift) {
    float bodySize = 1.0f;
    float bodyHeight = 0.0f;
    float bodyDepth = 0.0f;
    if (tuck > 0.0f) {
        const auto ease = [](float t) {
            t = std::clamp(t, 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        };
        const float blend = ease((tuck - 0.30f) / 0.40f);
        const float shellReveal = ease((blend - 0.15f) / 0.85f);
        const bool darunia = recruit == TESS_RECRUIT_DARUNIA;
        const float shellSize = darunia ? 1.15f : 1.0f;

        // Lower the shell onto the floor using the silhouette of the stock mesh in its spin plane.
        constexpr float support[][2] = {
            { -1763, -735 }, { -1134, -1795 }, { 415, -2082 }, { 1725, -1519 }, { 2026, -31 },
            { 1896, 821 }, { 1106, 1696 }, { 685, 1921 }, { -76, 1893 }, { -1241, 1416 },
        };
        const float sinAngle = std::sin(angle);
        const float cosAngle = std::cos(angle);
        float shellCenter = 0.0f;
        for (const auto& point : support) {
            shellCenter = std::max(shellCenter, point[1] * sinAngle - point[0] * cosAngle);
        }
        shellCenter *= shellSize;

        auto* gfx = play->state.gfxCtx;
        Gfx_SetupDL_25Opa(gfx);
        Gfx*& opa = gfx->polyOpa.p;
        Matrix_Push();
        FrameInterpolation_RecordOpenChild(key, 0);
        // Keep this draw through the last curled tick so interpolation can take the shell down to subpixel size.
        const float reveal = std::max(0.0001f, shellReveal);
        Matrix_Translate(0.0f, shellCenter * reveal, 0.0f, MTXMODE_APPLY);
        Matrix_RotateX(angle, MTXMODE_APPLY);
        Matrix_Scale(shellSize * reveal, shellSize * reveal, shellSize * reveal, MTXMODE_APPLY);
        gSPMatrix(opa++, MATRIX_NEWMTX(gfx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPDisplayList(opa++, (Gfx*)gGoronDL_00C140);
        if (Tesseract_GoronShellWardrobe(tuck)) Tesseract_DrawRolledWardrobe(play, recruit);
        FrameInterpolation_RecordCloseChild();
        Matrix_Pop();
        if (tuck >= 1.0f) return false;

        // Tuck the limbs inside the growing shell around the center of the folded body.
        bodySize -= 0.82f * blend;
        const float bodyCenter = darunia ? 3250.0f : 3100.0f;
        const float bodyForward = darunia ? 350.0f : 250.0f;
        bodyHeight = (1.0f - bodySize) * bodyCenter + blend * (shellCenter - bodyCenter) +
                     bodySize * (1.0f - blend) * footLift;
        bodyDepth = (1.0f - bodySize - blend) * bodyForward;
    }
    Matrix_Push();
    FrameInterpolation_RecordOpenChild(key, 1);
    Matrix_Translate(0.0f, bodyHeight, bodyDepth, MTXMODE_APPLY);
    Matrix_Scale(bodySize, bodySize, bodySize, MTXMODE_APPLY);
    return true;
}

void Tesseract_EndGoronRollDraw() {
    FrameInterpolation_RecordCloseChild();
    Matrix_Pop();
}

namespace {

using TesseractGear::ArtifactEffect;
using TesseractGear::BasicPrefix;
using TesseractGear::EquippedArtifact;
using TesseractGear::EquippedBasicPrefix;
using TesseractGear::CommonPrefix;
using TesseractGear::CommonPrefixDamage;
using TesseractGear::EquippedCommonPrefix;
using TesseractGear::EquippedUncommonPrefix;
using TesseractGear::UncommonPrefix;
using TesseractGear::UncommonSuffix;
using TesseractGear::SuffixBonus;

void Spark(PlayState* play, Vec3f point, Color_RGBA8 color);

constexpr int RejoinPoseTicks = 6;
constexpr int NaviCastPoseTicks = 6;
constexpr int GreenFlameOn = 0;
constexpr int GreenFlameOff = 1;
constexpr int SteadyCleaveTicks = 65;
constexpr u32 SteadyAllyWindow = 60;
constexpr u32 ForgeFollowupWindow = 45;
constexpr u32 ArmorSeamWindow = 72;
constexpr int ForgeFollowupWindup = 6;
constexpr float QuarryOverheadHeight = 26.0f;
constexpr int RauruReactionWindup = 3;
constexpr int DispelFollowupTicks = 72;
constexpr int SuppressMagicTicks = 24;
constexpr float DispellingCircleRadius = 84.0f;
// The opening lasts through Ruto's usual signature cooldown and a basic attack between casts.
constexpr u16 RutoTetherWindow = 100;
constexpr u16 BraidboundTicks = 30;
constexpr u32 RipplingLineTicks = 60;
constexpr int CurrentSweepRadius = 84;
constexpr u32 HoverPivotWindow = 75;
constexpr int ThrustCounterWindup = 2;
constexpr float ScoutSpearRange = 86.0f;
constexpr float CounterpartFocusRange = 220.0f;
constexpr float CounterpartFocusSpeed = 28.0f;
constexpr float CounterpartDodgeDistance = 18.0f;
constexpr int CounterpartDodgeTicks = 11;
constexpr int CounterpartReturnTicks = 8;
constexpr int ShieldCutHoldTicks = 3;
constexpr int CounterpartBreakTicks = 36;
constexpr float ScoutSpearTipRange = 60.0f;
constexpr u16 NeedlewoundStagger = 6;
constexpr float MirrorReturnRange = 240.0f;
constexpr float ShieldStanceRange = 130.0f;
constexpr int ShieldStanceTicks = 36;
constexpr u32 SheikFeintWindow = 48;
constexpr u32 WindstepNeedleWindow = 64;
constexpr f32 WindstepDistance = 30.0f;
constexpr f32 SheikNeedleSpeed = 28.0f;
constexpr float FeintStrikeRange = 84.0f;

enum class RecruitRole : u8 { Attack, Guard, Support };
enum class RecruitRig : u8 { Flex, Rigid, Horse };
enum class RecruitAidKind : u8 { None, TrialHeal, Rally, Bubble, Anchor, Cleanse, Remedy, Mixture, Tempo,
                                Dispatch, Potion, Swarm, Rescue };

struct RecruitProtection {
    Actor* ally;
    const Collider* contact;
    u32 frame;
    u32 contactFrame;
    u8 id;
    u8 ticks;
    u8 affinity;
    u8 resistance;
    bool paid;
    bool credited;
};

struct Kit {
    u8 id;
    const char *skeleton, *idle, *walk, *strike, *eye, *face;
    float range;
    int windup, cooldown;
    u32 damage;
    Color_RGBA8 color;
    RecruitRole role = RecruitRole::Attack;
    RecruitRig rig = RecruitRig::Flex;
    float scale = 0.01f;
    u8 bodyRadius = 0;
    u8 bodyHeight = 0;
    u8 lift = 0;
};

constexpr Kit kits[] = {
    { TESS_RECRUIT_RAURU, object_rl_Skel_007B38, object_rl_Anim_000A3C, object_rl_Anim_000A3C,
      object_rl_Anim_00040C, object_rl_Tex_003620, object_rl_Tex_003620, 360, 9, 34, DMG_ARROW_LIGHT, {255,215,75,255} },
    { TESS_RECRUIT_RUTO, gAdultRutoSkel, gAdultRutoIdleAnim, gAdultRutoIdleAnim, gAdultRutoRaisingArmsUpAnim,
      gAdultRutoEyeOpenTex, gAdultRutoEyeOpenTex, 190, 7, 33, DMG_HOOKSHOT, {80,200,255,255} },
    { TESS_RECRUIT_IMPA, gImpaSkel, gImpaIdleAnim, gImpaIdleAnim, gImpaThrowDekuNutAnim,
      gImpaEyeOpenTex, gImpaEyeOpenTex, 67, 4, 23, DMG_SLASH_MASTER, {170,145,255,255} },
    { TESS_RECRUIT_NABOORU, gNabooruSkel, gNabooruStandingHandsOnHipsAnim, gNabooruWalkingAnim,
      gNabooruPuttingHandsTogetherCastingMagicAnim, gNabooruEyeOpenTex, gNabooruEyeOpenTex, 74, 8, 29, DMG_SLASH_MASTER,
      {255,170,85,255} },
    { TESS_RECRUIT_SHEIK, gSheikSkel, gSheikIdleAnim, gSheikWalkingAnim, gSheikThrowingNutAnim,
      gSheikEyeOpenTex, gSheikEyeOpenTex, 260, 4, 23, DMG_SLINGSHOT, {195,195,220,255} },
    { TESS_RECRUIT_BIGGORON, gGoronSkel, gGoronAnim_003768, gGoronAnim_010590, gGoronAnim_0038E4,
      gGoronCsEyeOpenTex, gGoronCsMouthNeutralTex, 92, 16, 47, DMG_SLASH_GIANT, {255,145,65,255} },
    // The original fairy remains responsible for movement, speech, light and targeting.
    { TESS_RECRUIT_NAVI, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 280, 5, 43, DMG_MAGIC_LIGHT,
      {105,210,255,255} },
    { TESS_RECRUIT_COUNTERPART, nullptr, gPlayerAnim_link_normal_wait, gPlayerAnim_link_normal_run_free,
      gPlayerAnim_link_fighter_normal_kiru, nullptr, nullptr, 65, 6, 26, DMG_SLASH_MASTER, {120,220,120,255} },
    { TESS_RECRUIT_MIDO, gMidoSkel, gMidoHandsOnHipsIdleAnim, gMidoWalkingAnim,
      gMidoSlamAnim, gMidoEyeOpenTex, nullptr, 56, 8, 24, DMG_SLASH_KOKIRI,
      { 96, 205, 120, 255 }, RecruitRole::Guard },
    { TESS_RECRUIT_FADO, gKw1Skel, gKokiriIdleAnim, gKokiriIdleAnim,
      gKokiriStandingRightArmUpAnim, nullptr, nullptr, 200, 8, 28, DMG_ARROW_LIGHT,
      { 110, 224, 150, 255 } },
    { TESS_RECRUIT_KNOW_IT_ALL_BROTHER, gKm1Skel, gKokiriIdleAnim, gKokiriIdleAnim,
      gKokiriPunchingAnim, nullptr, nullptr, 52, 7, 24, DMG_SLASH_KOKIRI,
      { 130, 210, 65, 255 } },
    { TESS_RECRUIT_MALON, gMalonAdultSkel, gMalonAdultIdleAnim, gMalonAdultIdleAnim,
      gMalonAdultIdleAnim, gMalonAdultEyeOpenTex, gMalonAdultMouthNeutralTex, 59, 8, 27, DMG_DEKU_STICK,
      { 245, 148, 114, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_TALON, gTalonSkel, gTalonStandAnim, gTalonRunAnim,
      gTalonStandAnim, gTalonEyeOpenTex, gTalonHeadSkinTex, 57, 8, 28, DMG_DEKU_STICK,
      { 231, 146, 101, 255 }, RecruitRole::Guard },
    { TESS_RECRUIT_INGO, gIngoSkel, object_in_Anim_001CC0, object_in_Anim_001CC0,
      object_in_Anim_001CC0, gIngoEyeOpenTex, gIngoHeadGradient2Tex, 69, 9, 28, DMG_SLASH_MASTER,
      { 215, 140, 60, 255 } },
    { TESS_RECRUIT_EPONA, gChildEponaSkel, gChildEponaIdleAnim, gChildEponaTrottingAnim,
      gChildEponaWhinnyAnim, gChildEponaEyeOpenTex, nullptr, 61, 9, 31, DMG_DEKU_STICK,
      { 239, 160, 100, 255 }, RecruitRole::Attack, RecruitRig::Horse, 0.004f, 17, 36 },
    { TESS_RECRUIT_DARUNIAS_SON, gGoronSkel, gGoronAnim_003768, gGoronAnim_010590,
      gGoronAnim_0038E4, gGoronCsEyeOpenTex, gGoronCsMouthSmileTex, 61, 9, 25, DMG_HAMMER,
      { 242, 170, 95, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.0075f, 14, 34 },
    { TESS_RECRUIT_ROLLING_GORON, gGoronSkel, gGoronAnim_003768, gGoronAnim_010590,
      gGoronAnim_0038E4, gGoronCsEyeOpenTex, gGoronCsMouthNeutralTex, 68, 10, 27, DMG_HAMMER,
      { 239, 148, 61, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.009f, 16, 40 },
    { TESS_RECRUIT_MEDIGORON, gGoronSkel, gGoronAnim_003768, gGoronAnim_010590,
      gGoronAnim_0038E4, gGoronCsEyeOpenTex, gGoronCsMouthNeutralTex, 74, 13, 34, DMG_HAMMER,
      { 248, 162, 76, 255 }, RecruitRole::Guard, RecruitRig::Flex, 0.0105f, 18, 44 },
    { TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR, gZoraSkel, gZoraHandsOnHipsTappingFootAnim, gZoraIdleAnim,
      gZoraThrowRupeesAnim, gZoraEyeOpenTex, nullptr, 190, 8, 28, DMG_ARROW_NORMAL,
      { 93, 191, 246, 255 } },
    { TESS_RECRUIT_ZORA_SHOPKEEPER, gZoraSkel, gZoraShopkeeperAnim, gZoraIdleAnim,
      gZoraThrowRupeesAnim, gZoraEyeOpenTex, nullptr, 68, 8, 29, DMG_SLASH_MASTER,
      { 106, 203, 238, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_KING_ZORA, gKzSkel, gKzIdleAnim, gKzMweepAnim,
      gKzMweepAnim, gKzEyeOpenTex, nullptr, 62, 10, 34, DMG_DEKU_STICK,
      { 154, 194, 252, 255 }, RecruitRole::Support, RecruitRig::Flex, 0.005f, 19, 44 },
    { TESS_RECRUIT_DAMPE, gDampeSkel, gDampeRestAnim, gDampeWalkAnim,
      gDampeDigAnim, gDampeEyeOpenTex, nullptr, 64, 10, 28, DMG_HAMMER,
      { 251, 186, 106, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.01f, 14, 42, 6 },
    { TESS_RECRUIT_CUCCO_LADY, gCuccoLadySkel, gObjOsAnim_07D0, gObjOsAnim_07D0,
      gObjOsAnim_A630, gCuccoLadyEyeOpenTex, nullptr, 170, 8, 29, DMG_SLINGSHOT,
      { 240, 174, 130, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_GRANNY, gPotionShopLadySkel, gPotionShopLadyAnim, gPotionShopLadyAnim,
      gPotionShopLadyAnim, nullptr, nullptr, 162, 9, 32, DMG_ARROW_FIRE,
      { 224, 116, 179, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_LAKESIDE_SCIENTIST, object_mk_Skel_005DF0, object_mk_Anim_000D88, object_mk_Anim_000D88,
      object_mk_Anim_000724, nullptr, nullptr, 192, 9, 30, DMG_ARROW_ICE,
      { 146, 214, 242, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_FISHING_POND_OWNER, gFishingOwnerSkel, gFishingOwnerAnim, gFishingOwnerAnim,
      gFishingOwnerAnim, gFishingOwnerEyeOpenTex, nullptr, 190, 10, 30, DMG_HOOKSHOT,
      { 118, 214, 179, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.0065f },
    { TESS_RECRUIT_GURU_GURU, gWindmillManSkel, gWindmillManPlayStillAnim, gWindmillManPlayStillAnim,
      gWindmillManPlayAndMoveHeadAnim, gWindmillManEyeClosedTex, gWindmillManMouthOpenTex, 156, 8, 25, DMG_ARROW_NORMAL,
      { 242, 204, 107, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_CARPENTER_BOSS, object_toryo_Skel_007150, object_toryo_Anim_000E50, object_daiku_Anim_000C44,
      object_daiku_Anim_007DE0, nullptr, nullptr, 66, 9, 29, DMG_HAMMER,
      { 240, 171, 102, 255 }, RecruitRole::Guard },
    { TESS_RECRUIT_RESCUED_CARPENTER, object_daiku_Skel_007958, object_daiku_Anim_007DE0, object_daiku_Anim_000C44,
      object_daiku_Anim_007DE0, nullptr, nullptr, 63, 8, 26, DMG_HAMMER,
      { 220, 159, 94, 255 }, RecruitRole::Guard },
    { TESS_RECRUIT_POE_COLLECTOR, gPoeSellerSkel, gPoeSellerIdleAnim, gPoeSellerIdleAnim,
      gPoeSellerSwingStickAnim, nullptr, nullptr, 184, 10, 31, DMG_MAGIC_LIGHT,
      { 230, 158, 95, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.00625f },
    { TESS_RECRUIT_HAPPY_MASK_SALESMAN, gHappyMaskSalesmanSkel, gHappyMaskSalesmanIdleAnim, gHappyMaskSalesmanIdleAnim,
      gHappyMaskSalesmanIdleAnim, gHappyMaskSalesmanEyeClosedTex, nullptr, 190, 10, 29, DMG_ARROW_NORMAL,
      { 238, 174, 135, 255 } },
    { TESS_RECRUIT_RICHARD, gDogSkel, gDogSitAnim, gDogRunAnim,
      gDogBarkAnim, nullptr, nullptr, 48, 7, 22, DMG_DEKU_STICK,
      { 255, 230, 210, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.0075f, 11, 21 },
    { TESS_RECRUIT_GERUDO_GUARD, gGerudoPurpleSkel, gGerudoPurpleLookingAboutAnim, gGerudoPurpleWalkingAnim,
      gGerudoPurpleLookingAboutAnim, gGerudoPurpleEyeOpenTex, nullptr, 84, 8, 27, DMG_SLASH_MASTER,
      { 209, 137, 249, 255 } },
    { TESS_RECRUIT_ARCHERY_ATTENDANT, gGerudoWhiteSkel, gGerudoWhiteIdleAnim, gGerudoWhiteIdleAnim,
      gGerudoWhiteIdleAnim, gGerudoWhiteEyeOpenTex, nullptr, 240, 8, 23, DMG_ARROW_NORMAL,
      { 240, 204, 144, 255 } },
    { TESS_RECRUIT_TRAINING_GROUND_ATTENDANT, gGerudoWhiteSkel, gGerudoWhiteIdleAnim, gGerudoWhiteIdleAnim,
      gGerudoWhiteIdleAnim, gGerudoWhiteEyeOpenTex, nullptr, 72, 8, 27, DMG_SLASH_MASTER,
      { 236, 128, 110, 255 } },
    { TESS_RECRUIT_SKULL_KID, gSkullKidSkel, gSkullKidPlayFluteAnim, gSkullKidWalkToPlayerAnim,
      gSkullKidShootNeedleAnim, nullptr, nullptr, 200, 7, 23, DMG_SLINGSHOT,
      { 240, 180, 86, 255 } },
    { TESS_RECRUIT_BUSINESS_SCRUB, gBusinessScrubSkel, gBusinessScrubNervousIdleAnim, gBusinessScrubNervousIdleAnim,
      gBusinessScrubAnim_1EC, nullptr, nullptr, 174, 8, 26, DMG_SLINGSHOT,
      { 171, 224, 110, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.01f, 12, 27 },
    { TESS_RECRUIT_PIERRE, object_ka_Skel_0065B0, object_ka_Anim_000214, object_ka_Anim_000214,
      object_ka_Anim_000214, nullptr, nullptr, 59, 9, 30, DMG_DEKU_STICK,
      { 230, 164, 96, 255 }, RecruitRole::Guard },
    { TESS_RECRUIT_SKULLTULA_FAMILY, object_boj_Skel_0000F0, sChildDanceAnim, sChildDanceAnim,
      sChildDanceAnim, nullptr, nullptr, 61, 8, 26, DMG_SLASH_KOKIRI,
      { 222, 183, 101, 255 } },
    { TESS_RECRUIT_KAEPORA_GAEBORA, gOwlFlyingSkel, gOwlGlideAnim, gOwlFlyAnim,
      gOwlFlyAnim, gObjOwlEyeOpenTex, nullptr, 62, 8, 27, DMG_DEKU_STICK,
      { 228, 202, 128, 255 }, RecruitRole::Attack, RecruitRig::Flex, 0.006f, 13, 30, 19 },
    { TESS_RECRUIT_WANDERING_POE, gPoeSkel, gPoeFloatAnim, gPoeFloatAnim,
      gPoeAttackAnim, nullptr, nullptr, 185, 9, 30, DMG_ARROW_FIRE,
      { 141, 174, 250, 255 }, RecruitRole::Attack, RecruitRig::Rigid, 0.008f, 12, 30, 12 },
    { TESS_RECRUIT_STALFOS_CHALLENGER, gStalfosSkel, gStalfosMiddleGuardAnim, gStalfosSlowAdvanceAnim,
      gStalfosDownSlashAnim, nullptr, nullptr, 73, 10, 26, DMG_SLASH_MASTER,
      { 210, 216, 193, 255 }, RecruitRole::Attack, RecruitRig::Rigid, 0.0115f, 16, 52 },
    { TESS_RECRUIT_ZORA_COURIER, gZoraSkel, gZoraIdleAnim, gZoraIdleAnim,
      gZoraSurfaceAnim, gZoraEyeOpenTex, nullptr, 68, 7, 24, DMG_SLASH_MASTER,
      { 102, 223, 239, 255 }, RecruitRole::Support },
    { TESS_RECRUIT_HYRULE_GUARD, gEnHeishiSkel, gEnHeishiIdleAnim, gEnHeishiWalkAnim,
      gEnHeishiSlamSpearAnim, nullptr, nullptr, 83, 9, 28, DMG_SLASH_MASTER,
      { 213, 206, 148, 255 }, RecruitRole::Guard, RecruitRig::Rigid },
};

constexpr bool ExpansionRecruit(u8 id) {
    return id >= TESS_RECRUIT_MIDO && id < TESS_RECRUIT_COUNT;
}

constexpr const Kit* FindKit(u8 id) {
    for (const auto& kit : kits) {
        if (kit.id == id) return &kit;
    }
    return nullptr;
}

constexpr Kit childZeldaKit = [] {
    Kit kit = *FindKit(TESS_RECRUIT_SHEIK);
    kit.skeleton = gChildZelda1Skel;
    kit.idle = kit.walk = gChildZelda1Anim_00438;
    kit.strike = gChildZelda1Anim_138E0;
    kit.eye = gChildZelda1EyeOpenLookingUpRightTex;
    kit.face = gChildZelda1MouthNeutralTex;
    kit.damage = DMG_ARROW_LIGHT;
    kit.color = { 255, 224, 124, 255 };
    return kit;
}();

static_assert([] {
    for (u8 id = TESS_RECRUIT_MIDO; id < TESS_RECRUIT_COUNT; ++id) {
        const auto* kit = FindKit(id);
        if (!kit || !kit->skeleton || !kit->idle || !kit->walk || !kit->strike) return false;
    }
    for (size_t left = 0; left < ARRAY_COUNT(kits); ++left) {
        for (size_t right = left + 1; right < ARRAY_COUNT(kits); ++right) {
            if (kits[left].id == kits[right].id) return false;
        }
    }
    return true;
}());

// Keep the shield's eligibility on the individual ward, so replacing or spending it
// cannot pass time to a new grant. Party clocks never take part.
struct BorrowedShieldGrant {
    u32 copy;
    u32 frame;
    s8 room;
    bool extended;
};

struct AllyWard {
    struct Charge {
        Actor* ally;
        const Collider* contact;
        const Actor* threat;
        u32 contactFrame;
        Vec3f hit;
        u8 id;
        bool pending;
        bool spell;
        int dimmedTicks = 0;
        bool shieldRelay;
        u8 breakwaterAffinity = TESS_AFFINITY_PHYSICAL;
        u8 measuredStormEffect{};
    };
    std::array<Charge, 3> charges;
    const Collider* shieldContact;
    u32 shieldFrame;
    int ticks;
    bool aegis;
    u32 thirdCupCopy;
    bool wardingBell;
    u32 secondWatchCopy;
    u32 openPalmCopy;
    u32 breakwaterCopy;
    bool hollowGuardSpent;
    u32 shieldRelayCopy;
    // Keep the armor recipients after their one-use guard charges retire.
    u32 forgeRingCopy;
    Actor* forgeRingLead;
    Actor* forgeRingPeer;
    u8 forgeRingPeerId;
    u32 shieldRelayFrame;
    BorrowedShieldGrant borrowed;
    struct {
        u32 copy;
        u32 fireFrame;
        bool sawFire;
    } measuredStorm{};
};

bool WardChargeActive(const AllyWard& ward, const AllyWard::Charge& charge) {
    return charge.ally && ward.ticks > charge.dimmedTicks;
}

constexpr int GuardSweepWindup = 3;
constexpr int GuardSweepRadius = 42;
constexpr float GuardSweepGroupRange = 60.0f;
constexpr float GuardSweepPush = 18.0f;

struct GuardSweep {
    struct Hit {
        Actor* foe;
        u8 health;
        Vec3f pushStart;
        f32 pushX, pushZ;
    };
    std::array<Hit, 2> hits;
    Actor* ally;
    u8 allyId;
    u32 releaseFrame;
};

enum class ForgePhase { None, Ready, Windup, Swing, Contact, Seam };

struct ForgeFollowup {
    Actor* target;
    u32 frame;
    ForgePhase phase;
};

enum class ShadowPassPhase { Approach, FirstCut, Exit, SecondCut };

struct ShadowPassRoute {
    Vec3f flank, exit;
    Actor* second;
    ShadowPassPhase phase;
};

struct ForgedHorizonHit {
    Actor* target;
    Actor* sweepPeer;
    Vec3f origin, contact;
    float reach, impactY;
    u32 frame;
    s16 yaw;
    u8 health;
    bool confirmed;
};

struct ForgeDoorHit {
    const Collider* attack;
    const Actor* threat;
    Vec3f position;
    u32 frame;
    bool peer;
};

enum class StrikeBearing : u8 { Unknown, Melee, Projectile };

struct FighterAnimation {
    const char* releaseClip;
    struct {
        u64 recipients;
        u32 frame;
        s8 room;
        RecruitAidKind kind;
        u8 first;
        bool burstBlock;
    } aid;
    s16 aidTurn, guardReplyYaw;
    Vec3f moveStart;
    Vec3s heroMorph[PLAYER_LIMB_MAX];
    float loopFrame, stridePhase, strideAmount;
    float rollAngle, curl;
    u8 spring;
    bool following;
    float groundStepPhase, groundStepWeight;
    int blendTicks, releaseAge, dodgeTicks;
    int counterReturnTicks;
    TesseractHeroCombatPose grip, releaseGrip;
    u8 mainModel, offModel, releaseAction, rejoinTicks, naviCastTicks;
    bool releaseBurst, releaseSpear, releaseSmoke, releaseLantern, guardReply;
    u8 kickReturnTicks;
    s16 kickBearing;
};

struct Fighter {
    Actor actor;
    SkelAnime skel;
    Skin skin;
    Vec3s heroJoints[PLAYER_LIMB_MAX + 1];
    ColliderCylinder attack;
    ColliderCylinder body;
    const Kit* kit;
    Actor* target;
    Actor* lastTarget;
    Actor* blockedThreat;
    struct {
        const Collider* attack;
        const ColliderInfo* attackInfo;
        const Collider* receiver;
        const ColliderInfo* receiverInfo;
        const Actor* recipient;
        bool projectile;
    } recruitGuardContact;
    bool recruitGuardUsed;
    Actor* baited;
    Actor* opening;
    Actor* weakenedGuard;
    Actor* dispelled;
    Actor* lanternTarget;
    u32 lightReturnsCastCopy;
    Actor* lightReturnsBubble;
    u32 lightReturnsBubbleFrame;
    Actor* suppressedGuard;
    u32 blockFrame;
    u32 openingFrame;
    u32 scoutFrame;
    u8 freedAlly;
    u32 guardFrame;
    u32 dispelFrame;
    u32 lanternFrame;
    u32 suppressionFrame;
    int suppressedFlameTicks;
    const char* pose;
    Vec3f shot, velocity, shotOrigin;
    u32 lightShotContactFrame;
    u32 strikeBearingFrame;
    Vec3f strikeBearingVector;
    StrikeBearing strikeBearing;
    int windup, cooldown, flight, recovery, guarding, signatureCooldown, poseWindup;
    u8 hitProtection, blockedFormation;
    u8 actionStagger;
    int ward, recentBlock, recentFeint, evade, follow, recoverGuard, temperedGuard, steadyCleave;
    bool down;
    u8 action, remedyRecipient;
    bool signature, moving, burst, credited, cleanLanding, quickCounter, shortenedSuppression;
    bool recruitSlowOrder, recruitRevealOrder, lanternPending, lanternExtension;
    std::array<RecruitProtection, 3> recruitProtection;
    SkelAnime auxiliarySkel;
    const SkeletonHeader* seatedLegsHeader;
    struct {
        Vec3f start, step;
        Actor* target;
        std::array<Actor*, 3> contacted;
        u8 ticks, count;
    } cuccoRush;
    bool protectRecovery;
    bool counterpartComboSecond;
    u32 counterpartDodgeTell;
    struct {
        Actor* threat;
        Vec3f from;
        u32 copy, clearFrame, breakFrame;
        bool ready, boosted;
    } quietLens{};
    struct {
        u32 copy;
        u32 frame;
        s16 scene;
        s8 room;
        u8 ticks;
    } answeredCall;
    struct {
        u32 intentCopy, shotCopy, pendingCopy;
    } crazegrip;
    struct {
        Actor* threat;
        Cylinder16 start;
        u32 copy, tellFrame, stepFrame, bodyFrame;
        s32 bodySlot;
        bool stepped, witnessed;
    } windstep;
    u32 windstepCopy, windstepFrame;
    u32 wardNeedleShotCopy = 0;
    struct {
        u32 burstCopy;
        u32 pendingCopy;
        bool submitted;
    } stolenTime;
    struct {
        Actor* recipient;
        u32 copy;
        u8 recipientId;
        u8 ticks;
    } sharedWell;
    struct {
        u32 copy;
        bool installed;
        const Collider* contact;
        u32 frame;
        u8 ticks;
    } keptVow;
    struct {
        u32 hollow, broken;
        const Collider* contact;
        u32 frame, shieldFrame;
        bool lead;
    } guardDrawback;
    AllyWard naviWard;
    AllyWard spellWard;
    struct {
        u32 bankedCopy;
        u32 shotCopy;
    } cinderBank;
    struct {
        u32 copy;
        u32 frame;
        bool recovering;
    } sharedBreath{};
    std::array<Actor*, 2> tethered;
    u32 tetherFrame;
    u16 tetherWindow;
    u32 ripplingCopy;
    struct {
        u32 copy;
        const Actor* threat;
        u16 swing;
        bool spent;
    } deepAnchor;
    std::array<u16, 2> rippleFrom; // First eligible tether age per target, zero until displaced.
    Actor* flanked;
    u32 flankFrame;
    Vec3f impaActionPosition, interceptEnd;
    bool interceptSecond, interceptLocked;
    struct {
        const Collider* body;
        const ColliderInfo* element;
        u32 frame;
        u8 health;
        bool landed;
    } interceptHit{};
    ShadowPassRoute shadowPass;
    struct {
        u32 copy;
        u8 ticks;
    } oathweight;
    struct {
        const Actor* target;
        u32 copy;
        u32 frame;
    } duskThread;
    Actor* mirrorProjectile;
    Vec3f mirrorHit;
    bool mirrorPending;
    struct {
        u32 guardCopy;
        u32 guardFrame;
        u32 earnedCopy;
        u32 earnedFrame;
        s16 scene;
        s8 room;
    } forgeRing;
    Actor* heavyBlock;
    AllyWard shieldStance;
    AllyWard solarWard;
    int forgeBarrierTicks;
    bool forgedHorizonContact;
    ForgedHorizonHit horizonHit{};
    ForgeDoorHit forgeDoorHit{};
    u8 mirrorDamage;
    Actor* feintTarget;
    u32 feintFrame;
    bool sureFeint, twinSecond;
    GuardSweep guardSweep{};
    ForgeFollowup forge;
    bool setFeetContact;
    struct {
        Actor* target;
        u32 frame;
        u8 health;
    } counterpartStagger;
    Actor* lastInspected{};
    bool inspectionRecovery{};
    bool focusedMarkLocked{};
    decltype(counterpartStagger) riposteStagger{};
    struct {
        Actor* attacker;
        u32 copy;
        u32 impactFrame;
        u8 health;
        bool released;
        bool riposte;
        const Collider* spell;
        bool blockedLead;
    } circleReply{};
    u32 answerGuardCopy{};
    struct {
        EnTestActionFunc action;
        const void* animation;
        float frame;
    } riposteSwing{};
    Actor* feintAlly{};
    u8 feintApproachTicks{};
    struct {
        Actor* target;
        u32 frame;
        u8 health;
    } pivotHit{};
    Actor* brightchannelTarget{};
    u8 cityWallGuardBonus{};
    FighterAnimation animation;
};

s16 actorId = -1;
Fighter* active[TESS_RECRUIT_COUNT]{};
struct Mark { Actor* enemy; int ticks; };
std::vector<Mark> marks;
std::vector<Actor*> warnedWindups;
struct GearDefenseGrant {
    const Actor* recipient;
    u32 frame;
    u32 copy;
    s8 room;
    u8 wearer;
    bool sundered = false;
};
std::array<GearDefenseGrant, TESS_RECRUIT_COUNT> borrowedCourage{}, woundKnot{};
struct CarefulReviveWard {
    GearDefenseGrant grant;
    const Collider* contact;
    const Actor* threat;
    u32 contactFrame;
    u8 recipient;
} carefulReviveWard{};
struct LeadFlankSequence {
    Actor* target;
    const Actor* lead;
    const Actor* impa;
    const Actor* first = nullptr;
    const Actor* pending = nullptr;
    u32 copy;
    u32 firstFrame = 0;
    u32 hitFrame = 0;
    s16 scene;
    s8 room;
    u8 health = 0;
};
std::vector<LeadFlankSequence> leadFlankSequences;

struct SharedTorchReveal {
    Actor* enemy;
    const Actor* navi;
    u32 frame;
    u32 copy;
    u32 weaknesses;
    s8 room;
    const Actor* fighter;
    u32 hitFrame;
    u8 health;
    u8 fighterId;
};
std::vector<SharedTorchReveal> sharedTorchReveals;
struct SharedTorchWard {
    GearDefenseGrant grant;
    const Actor* navi;
    const Collider* contact;
    const Actor* threat;
    u32 contactFrame;
    u32 shieldFrame;
    BorrowedShieldGrant borrowed;
};
std::array<SharedTorchWard, TESS_RECRUIT_COUNT> sharedTorchWards{};
struct CounterspellWard {
    const Actor* caster;
    const Actor* fireball;
    const Actor* wearer;
    u32 frame;
    u32 copy;
    s8 room;
    bool absorbed = false;
};
std::vector<CounterspellWard> counterspellWards;
struct SteadyAlly {
    Actor* source;
    Actor* recipient;
    u32 frame;
    u8 id;
} steadyAlly;
struct FieldResistanceGrant {
    Actor* recipient;
    u32 frame;
    s8 room;
    u8 ticks;
};
std::array<FieldResistanceGrant, TESS_RECRUIT_COUNT> wardingBell{}, safePassage{};
struct HammersongGrant {
    FieldResistanceGrant protection;
    Actor* darunia;
    u32 copy;
    s16 scene;
    u8 recipient;
    u32 lastTick;
} hammersong;
struct LightReturnsGrant {
    FieldResistanceGrant protection;
    const Actor* caster;
    u32 copy;
    s16 scene;
    u8 recipient;
} lightReturns;
struct WardensAnswer {
    FieldResistanceGrant protection;
    const Actor* wearer;
    u32 copy;
    s16 scene;
    u8 recipient;
    u32 lastTick;
    const Collider* attack;
    u32 hitFrame;
    BorrowedShieldGrant borrowed;
} wardensAnswer;
struct CircleGuard {
    FieldResistanceGrant protection;
    u32 copy;
    s16 scene;
} circleGuard;
struct Runeplated {
    FieldResistanceGrant protection;
    u32 copy;
    s16 scene;
} runeplated;
// Only the exact body contact that contributed to the guard's HP debit can renew protection.
struct RuneplatedHit {
    const Collider* attack;
    const ColliderInfo* element;
    u32 frame;
    u32 copy;
    u8 total;
    u8 physical;
} runeHit;
struct WatchfulFriend {
    Actor* wearer;
    u32 copy;
    s16 scene;
    s8 room;
    u32 shieldFrame;
    struct Ally {
        FieldResistanceGrant ward;
        Actor* pending;
        const Collider* confirmation;
        u32 frame;
    };
    std::array<Ally, TESS_RECRUIT_COUNT> allies;
} watchfulFriend;
struct ShieldRelayGrant {
    const Actor* wearer;
    const Actor* recipient;
    u32 copy;
    u32 frame;
    u32 cycle;
    s32 file;
    s16 scene;
    s8 room;
};
struct ShieldRelayHit {
    Actor* target;
    u32 frame;
    u32 grantFrame;
    u32 copy;
    u8 id;
    u8 health;
};
std::array<ShieldRelayGrant, TESS_RECRUIT_COUNT> shieldRelayGrants{};
std::vector<ShieldRelayHit> shieldRelayHits;
struct BreakwaterGrant {
    FieldResistanceGrant protection;
    const Actor* caster;
    u32 copy;
    u8 casterId;
    u8 affinity;
    u32 shelteredCopy;
};
std::array<BreakwaterGrant, TESS_RECRUIT_COUNT> breakwater{};
u32 fieldResistanceTick{};
struct PendingElementalHit {
    Actor* foe;
    u32 frame;
};
std::array<PendingElementalHit, TESS_RECRUIT_COUNT> elementalHits;

ColliderCylinderInit attackInit = {
    { COLTYPE_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { DMG_SLASH_MASTER, 0, 2 }, { 0, 0, 0 }, TOUCH_ON | TOUCH_SFX_NORMAL, BUMP_NONE, OCELEM_NONE },
    { 12, 24, 0, { 0, 0, 0 } }
};
ColliderCylinderInit bodyInit = {
    { COLTYPE_HIT3, AT_NONE, AC_ON | AC_TYPE_ENEMY, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEMTYPE_UNK0, { 0, 0, 0 }, { 0xFFFFFFFF, 0, 0 }, TOUCH_NONE, BUMP_ON, OCELEM_NONE },
    { 15, 42, 0, { 0, 0, 0 } }
};

bool FieldActive(PlayState* play) {
    if (!play || play != gPlayState || !gSaveContext.ship.tesseractEnabled || !GameInteractor::IsPlayerInControl() ||
        play->roomCtx.status || play->transitionTrigger || play->transitionMode || Play_InCsMode(play)) {
        return false;
    }
    Player* player = GET_PLAYER(play);
    constexpr u32 suspended = PLAYER_STATE1_DEAD | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_CLIMBING_LEDGE |
                              PLAYER_STATE1_HANGING_OFF_LEDGE | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_IN_WATER;
    return !(player->stateFlags1 & suspended) && !(player->stateFlags2 & PLAYER_STATE2_CRAWLING);
}

bool Clear(PlayState* play, Vec3f from, Vec3f to) {
    Vec3f hit;
    CollisionPoly* poly;
    s32 bg;
    return !BgCheck_ProjectileLineTest(&play->colCtx, &from, &to, &hit, &poly, true, true, true, true, &bg);
}

Vec3f Origin(Fighter& f) {
    Vec3f start = f.actor.world.pos;
    if (f.kit->id != TESS_RECRUIT_NAVI) {
        start.y += f.kit->bodyHeight ? f.kit->bodyHeight * 0.7f : 31.0f;
        if (f.kit->lift) start.y += f.body.dim.yShift;
    }
    return start;
}

bool CanReach(PlayState* play, Fighter& f, Actor* target, float distance) {
    if (!Tesseract_FieldCanTarget(play, target)) {
        return false;
    }
    Vec3f origin = Origin(f);
    return Math_Vec3f_DistXYZ(&origin, &target->focus.pos) <= distance && Clear(play, origin, target->focus.pos);
}

bool ConcealedPoe(const Actor* foe) {
    if (!foe || foe->id != ACTOR_EN_POH || foe->category != ACTORCAT_ENEMY ||
        !foe->update || !foe->draw || !foe->colChkInfo.health || !(foe->flags & ACTOR_FLAG_HOSTILE)) return false;
    const auto& poe = *reinterpret_cast<const EnPoh*>(foe);
    return poe.actionFunc == EnPoh_Idle && poe.lightColor.a == 0 && poe.visibilityTimer > 1;
}

bool RecruitSignature(u8 action) {
    return action == TESS_ACTION_SIGNATURE || action == TESS_ACTION_PERSONAL || action == TESS_ACTION_MASTERY;
}

bool RecruitFinisher(const Fighter& f) {
    return f.burst || f.action == TESS_ACTION_L100 || RecruitSignature(f.action);
}

bool DecoyFighter(u8 id) {
    return id == TESS_RECRUIT_HAPPY_MASK_SALESMAN || id == TESS_RECRUIT_RICHARD ||
           id == TESS_RECRUIT_SKULL_KID || id == TESS_RECRUIT_WANDERING_POE;
}

bool RecruitRoll(u8 id, u8 action, bool burst) {
    return (id == TESS_RECRUIT_DARUNIAS_SON || id == TESS_RECRUIT_ROLLING_GORON) &&
           (burst || RecruitSignature(action));
}

constexpr std::array<u8, 11> OpeningFighters = {
    TESS_RECRUIT_RUTO, TESS_RECRUIT_SHEIK, TESS_RECRUIT_FADO,
    TESS_RECRUIT_GERUDO_GUARD, TESS_RECRUIT_TRAINING_GROUND_ATTENDANT,
    TESS_RECRUIT_KNOW_IT_ALL_BROTHER, TESS_RECRUIT_RICHARD, TESS_RECRUIT_KAEPORA_GAEBORA,
    TESS_RECRUIT_WANDERING_POE, TESS_RECRUIT_POE_COLLECTOR, TESS_RECRUIT_MEDIGORON,
};

bool RecruitReveal(u8 id, u8 action) {
    return (id == TESS_RECRUIT_DAMPE || id == TESS_RECRUIT_FADO || id == TESS_RECRUIT_POE_COLLECTOR) &&
           (RecruitSignature(action) || action == TESS_ACTION_L40 || action == TESS_ACTION_L100);
}

bool SpearWindingUp(const Actor& foe, int ticksNeeded);
bool VisibleInRoom(PlayState* play, const Actor* actor);

// Meadow patrols disable player targeting. Only Impa's counter can use their visible spear windup.
bool CanParrySpear(PlayState* play, Fighter& impa, Actor* foe, float range) {
    if (!play || !gSaveContext.ship.tesseractEnabled || !VisibleInRoom(play, foe) ||
        foe->category != ACTORCAT_ENEMY || !(foe->flags & ACTOR_FLAG_HOSTILE) || !foe->colChkInfo.health ||
        !SpearWindingUp(*foe, 1)) return false;
    Vec3f from = Origin(impa);
    return Math_Vec3f_DistXYZ(&from, &foe->focus.pos) <= range && Clear(play, from, foe->focus.pos);
}

bool CanReachRecruitAction(PlayState* play, Fighter& f, Actor* foe, float range, u8 action) {
    if (f.kit->id == TESS_RECRUIT_IMPA && action == TESS_ACTION_L70 && !Tesseract_TrialRunning()) {
        return CanParrySpear(play, f, foe, range);
    }
    if (ExpansionRecruit(f.kit->id) && ConcealedPoe(foe)) {
        if (!RecruitReveal(f.kit->id, action) ||
            (foe->room >= 0 && foe->room != play->roomCtx.curRoom.num)) return false;
        Vec3f from = Origin(f);
        return Math_Vec3f_DistXYZ(&from, &foe->focus.pos) <= range && Clear(play, from, foe->focus.pos);
    }
    return CanReach(play, f, foe, range);
}

bool Mastered(u8 id) {
    return !Tesseract_TrialRunning() && Tesseract_IsInParty(id) && Tesseract_CanUseTechnique(id, TESS_ACTION_MASTERY);
}

Actor* LivingAlly(PlayState* play, u8 id) {
    Actor* ally = id == TESS_RECRUIT_NONE ? &GET_PLAYER(play)->actor :
                 Tesseract_IsInParty(id) ? Tesseract_ActiveCompanion(id) : nullptr;
    return ally && !ally->init && ally->update && (ally->room < 0 || ally->room == play->roomCtx.curRoom.num) &&
                   (id == TESS_RECRUIT_NONE ? gSaveContext.health > 0 : ally->colChkInfo.health > 0) ? ally : nullptr;
}

struct RecruitAid {
    Actor* ally = nullptr;
    u8 id = TESS_RECRUIT_NONE;
    bool slow = false;
};

RecruitAid FindRecruitAid(PlayState* play, Fighter& f, bool slowOnly, u64 excluded = 0, bool preferSlow = true) {
    const u8 id = f.kit->id;
    const float reach = id == TESS_RECRUIT_MALON && preferSlow && TesseractGear::WearsRanchCrook()
                            ? 156.0f : 130.0f;
    RecruitAid wounded{};
    float lowest = 1.0f;
    Vec3f from = Origin(f);
    for (u8 recipient = 0; recipient < TESS_RECRUIT_COUNT; ++recipient) {
        if (recipient == id || (excluded & (1ULL << recipient))) continue;
        Actor* ally = LivingAlly(play, recipient);
        if (!ally || Math_Vec3f_DistXYZ(&from, &ally->focus.pos) > reach ||
            !Clear(play, from, ally->focus.pos)) continue;
        if ((slowOnly || (preferSlow && id == TESS_RECRUIT_MALON)) &&
            Tesseract_RecruitSlow(play, recipient, false)) {
            return { ally, recipient, true };
        }
        TesseractFighterSheet sheet{};
        if (slowOnly || !Tesseract_GetFighterSheet(recipient, &sheet) || !sheet.hp || !sheet.currentHp) continue;
        const float remaining = static_cast<float>(sheet.currentHp) / sheet.hp;
        if (remaining < lowest) {
            lowest = remaining;
            wounded = { ally, recipient, false };
        }
    }
    return wounded;
}

bool ApplyRecruitAid(PlayState* play, const RecruitAid& aid, s32 amount) {
    if (!aid.ally) return false;
    if (aid.slow) return Tesseract_RecruitSlow(play, aid.id, true);
    TesseractFighterSheet before{}, after{};
    if (!Tesseract_GetFighterSheet(aid.id, &before) || before.currentHp >= before.hp) return false;
    amount = std::min(amount, before.hp - before.currentHp);
    if (aid.id != TESS_RECRUIT_NONE) {
        return Tesseract_ChangeFighterHealth(play, aid.id, amount) > before.currentHp;
    }
    Health_ChangeBy(play, static_cast<s16>(amount));
    return Tesseract_GetFighterSheet(aid.id, &after) && after.currentHp > before.currentHp;
}

Actor* RallyRetreat(PlayState* play, Fighter& f, Actor& threat) {
    Actor& lead = GET_PLAYER(play)->actor;
    const float leadDistance = Actor_WorldDistXZToActor(&threat, &lead);
    for (const u8 id : gSaveContext.ship.tesseract.activeParty) {
        if (!id || id == f.kit->id) continue;
        Actor* ally = LivingAlly(play, id);
        if (!ally || Actor_WorldDistXZToActor(&f.actor, ally) > 110.0f) continue;
        const float danger = Actor_WorldDistXZToActor(&threat, ally);
        if (danger < 75.0f && leadDistance > danger + 15.0f &&
            std::fabs(ally->world.pos.y - lead.world.pos.y) <= 20.0f &&
            Clear(play, Origin(f), ally->focus.pos)) return ally;
    }
    return nullptr;
}

void ResolveRecruitLantern(PlayState* play, Fighter& f) {
    Actor* target = f.lanternTarget;
    if (!target) return;
    const u32 age = play->gameplayFrames - f.lanternFrame;
    if (!target->update || target->category != ACTORCAT_ENEMY || !target->colChkInfo.health ||
        (target->room >= 0 && target->room != play->roomCtx.curRoom.num) ||
        age > (f.lanternPending ? 45u : 120u)) {
        f.lanternTarget = nullptr;
        return;
    }
    auto& poe = *reinterpret_cast<EnPoh*>(target);
    if (f.lanternPending && age && poe.lightColor.a == 255 && poe.actionFunc == EnPoh_Idle) {
        f.lanternPending = false;
        f.lanternFrame = play->gameplayFrames;
        if (f.lanternExtension && TesseractGear::WearsGraveLantern()) {
            poe.visibilityTimer = static_cast<s16>(std::min<int>(poe.visibilityTimer + 30,
                                                                 std::numeric_limits<s16>::max()));
        }
    }
}

bool GraveStrikeLanternBonus(PlayState* play, const Fighter& f, const Actor* target) {
    if (f.kit->id != TESS_RECRUIT_DAMPE || !target || target->id != ACTOR_EN_POH ||
        target != f.lanternTarget || f.lanternPending || Tesseract_TrialRunning() ||
        play->gameplayFrames - f.lanternFrame > 120 || !Tesseract_FieldCanTarget(play, target) ||
        reinterpret_cast<const EnPoh*>(target)->lightColor.a != 255) return false;

    const auto* spade = TesseractGear::Worn(TESS_RECRUIT_DAMPE, TESS_MAIN_HAND);
    return spade && spade->base == TESS_GRAVE_SPADE;
}

constexpr u8 CityWallRecipients[] = {
    TESS_RECRUIT_DARUNIA, TESS_RECRUIT_NABOORU, TESS_RECRUIT_BIGGORON, TESS_RECRUIT_COUNTERPART,
};
struct CityWallGrant {
    Actor* wearer;
    Actor* recipient;
    u32 copy;
    u32 frame;
    u32 cycle;
    s32 file;
    s16 scene;
    s8 room;
};
std::array<CityWallGrant, TESS_RECRUIT_COUNT> cityWallGrants{};

bool CityWallAdjacent(PlayState* play, Actor& wearer, Actor& recipient) {
    Vec3f end = recipient.world.pos;
    end.y += 31.0f;
    return Actor_WorldDistXZToActor(&wearer, &recipient) <= 64.0f &&
           std::fabs(wearer.world.pos.y - recipient.world.pos.y) <= 32.0f &&
           Clear(play, wearer.focus.pos, end);
}

bool LiveCityWall(PlayState* play, u8 id, const CityWallGrant& grant) {
    return grant.copy && grant.wearer && grant.recipient && play && play == gPlayState && !Tesseract_TrialRunning() &&
           !play->roomCtx.status && !play->transitionTrigger && !play->transitionMode &&
           grant.scene == play->sceneNum && grant.room == play->roomCtx.curRoom.num &&
           grant.cycle == gSaveContext.ship.tesseract.cycle && grant.file == gSaveContext.fileNum &&
           play->gameplayFrames - grant.frame < TesseractGear::CityWallWindow &&
           grant.wearer == LivingAlly(play, TESS_RECRUIT_NONE) &&
           !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_DEAD) &&
           LivingAlly(play, id) == grant.recipient && TesseractGear::WornCityWallCopy() == grant.copy;
}

bool PlainCityWallGuard(const Fighter& f) {
    if (f.burst || f.ward || f.shieldStance.ticks) return false;
    switch (f.kit->id) {
        case TESS_RECRUIT_BIGGORON:
            return f.action == TESS_ACTION_L10 && !f.forgeBarrierTicks;
        case TESS_RECRUIT_COUNTERPART:
            return f.action == TESS_ACTION_SIGNATURE;
        case TESS_RECRUIT_NABOORU:
            return f.action == TESS_ACTION_SIGNATURE && !f.mirrorProjectile && !f.mirrorPending && !f.solarWard.ticks &&
                   !Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_PERSONAL) &&
                   !(f.temperedGuard && Mastered(TESS_RECRUIT_NABOORU)) &&
                   !TesseractGear::GuardedThoughtBonus() && !TesseractGear::WornCircleGuardCopy() &&
                   !TesseractGear::WornWardensAnswerCopy() && !TesseractGear::WornWatchfulFriendCopy() &&
                   !TesseractGear::WornHollowGuardCopy() && !TesseractGear::WornBrokenRhythmCopy();
        default:
            return false;
    }
}

bool LiveAnsweredCall(PlayState* play, const Fighter& ruto) {
    const auto& call = ruto.answeredCall;
    return call.ticks && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && play->sceneNum == call.scene && play->roomCtx.curRoom.num == call.room &&
           LivingAlly(play, TESS_RECRUIT_RUTO) == &ruto.actor &&
           TesseractGear::WornAnsweredCallCopy() == call.copy;
}

bool LiveCircleGuard(PlayState* play) {
    return circleGuard.protection.recipient && !Tesseract_TrialRunning() && !play->roomCtx.status &&
           !play->transitionTrigger && !play->transitionMode && play->sceneNum == circleGuard.scene &&
           play->roomCtx.curRoom.num == circleGuard.protection.room &&
           LivingAlly(play, TESS_RECRUIT_NABOORU) == circleGuard.protection.recipient &&
           TesseractGear::WornCircleGuardCopy() == circleGuard.copy;
}

bool LiveRuneplated(PlayState* play) {
    const auto& ward = runeplated.protection;
    return ward.recipient && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && play->sceneNum == runeplated.scene && play->roomCtx.curRoom.num == ward.room &&
           LivingAlly(play, TESS_RECRUIT_NABOORU) == ward.recipient &&
           TesseractGear::WornRuneplatedCopy() == runeplated.copy;
}

void ObserveRuneplatedHit(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    const auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || receiver != &f->body.base || hit != &f->body.info) return;
    const auto* attack = hit->acHit;
    const auto* element = hit->acHitInfo;
    const auto& guard = f->actor;
    const auto copy = TesseractGear::WornRuneplatedCopy();
    const auto part = runeHit;
    runeHit = {};
    if (!copy || accumulated || !FieldActive(play) || Tesseract_TrialRunning() ||
        &guard != LivingAlly(play, TESS_RECRUIT_NABOORU) || receiver->actor != &guard || !attack || !element ||
        !(attack->atFlags & AT_TYPE_ENEMY) || !attack->actor || receiver->ac != attack->actor ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;
    const u8 total = guard.colChkInfo.damage;
    if (part.frame == play->gameplayFrames && part.attack == attack && part.copy == copy && !part.element) {
        if (total > part.physical) runeHit = { attack, element, part.frame, copy, total, part.physical };
        return;
    }
    const u8 affinity = TesseractGear::IncomingAffinity(*attack->actor, element->toucher.effect);
    if (affinity == TESS_AFFINITY_FIRE || affinity == TESS_AFFINITY_ICE || affinity == TESS_AFFINITY_MAGIC) {
        runeHit = { attack, element, play->gameplayFrames, copy, total, 0 };
    }
}

bool RuneplatedBody(PlayState* play, const Actor& guard, const ColliderInfo& hit) {
    return runeHit.copy && runeHit.frame == play->gameplayFrames && runeHit.total == guard.colChkInfo.damage &&
           runeHit.attack == hit.acHit && runeHit.element && runeHit.element == hit.acHitInfo &&
           runeHit.copy == TesseractGear::WornRuneplatedCopy();
}

void FinishRuneplated(PlayState* play, Fighter& f, const TesseractFighterSheet& sheet, int loss) {
    const bool spell = RuneplatedBody(play, f.actor, f.body.info);
    const int physical = runeHit.physical;
    runeHit = {};
    // A mixed strike must cost more HP than its physical component alone.
    if (spell && (!physical || loss > TesseractGear::ResistGearDamage(
                         play, TESS_RECRUIT_NABOORU, f.actor, f.body.info, sheet,
                         std::max(1, physical * 3 - sheet.armor / 12)))) {
        Tesseract_RuneplatedSpellLoss(play, &f.actor);
    } else {
        runeplated = {};
    }
}

bool LiveWatchfulFriend(PlayState* play) {
    const auto& guard = watchfulFriend;
    return guard.copy && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && guard.scene == play->sceneNum && guard.room == play->roomCtx.curRoom.num &&
           guard.wearer == LivingAlly(play, TESS_RECRUIT_NABOORU) &&
           TesseractGear::WornWatchfulFriendCopy() == guard.copy;
}

bool LiveWardensAnswer(PlayState* play) {
    const auto& grant = wardensAnswer;
    return grant.copy && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && play->sceneNum == grant.scene && play->roomCtx.curRoom.num == grant.protection.room &&
           (grant.protection.ticks || grant.lastTick == play->gameplayFrames) &&
           LivingAlly(play, TESS_RECRUIT_NABOORU) == grant.wearer &&
           LivingAlly(play, grant.recipient) == grant.protection.recipient &&
           (grant.recipient != TESS_RECRUIT_NONE || !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_DEAD)) &&
           TesseractGear::WornWardensAnswerCopy() == grant.copy;
}

bool LiveHammersong(PlayState* play) {
    const auto& grant = hammersong;
    return grant.copy && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && grant.scene == play->sceneNum && grant.protection.room == play->roomCtx.curRoom.num &&
           (grant.protection.ticks || grant.lastTick == play->gameplayFrames) &&
           LivingAlly(play, TESS_RECRUIT_DARUNIA) == grant.darunia &&
           LivingAlly(play, grant.recipient) == grant.protection.recipient &&
           (grant.recipient != TESS_RECRUIT_NONE || !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_DEAD)) &&
           TesseractGear::WornHammersongCopy() == grant.copy;
}

bool LiveLightReturns(PlayState* play) {
    const auto& grant = lightReturns;
    return grant.protection.recipient && !Tesseract_TrialRunning() && !play->roomCtx.status &&
           !play->transitionTrigger && !play->transitionMode && play->sceneNum == grant.scene &&
           play->roomCtx.curRoom.num == grant.protection.room &&
           LivingAlly(play, TESS_RECRUIT_RAURU) == grant.caster &&
           LivingAlly(play, grant.recipient) == grant.protection.recipient &&
           (grant.recipient != TESS_RECRUIT_NONE || !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_DEAD)) &&
           TesseractGear::WornLightReturnsCopy() == grant.copy;
}

bool LiveFieldResistance(PlayState* play, u8 id, const FieldResistanceGrant& grant) {
    return grant.recipient && grant.ticks && grant.room == play->roomCtx.curRoom.num &&
           LivingAlly(play, id) == grant.recipient;
}

bool FieldResistanceActive(PlayState* play, u8 id, const Actor* recipient, const FieldResistanceGrant& grant) {
    return recipient && grant.recipient == recipient && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->gameplayFrames != grant.frame && LiveFieldResistance(play, id, grant);
}

void RemoveShelteredFlame(BreakwaterGrant& grant) {
    // Keep the original expiry. If only the bonus ticks remain, the protection ends now.
    if (grant.protection.ticks <= TesseractGear::ShelteredFlameTicks) {
        grant = {};
    } else {
        grant.protection.ticks -= TesseractGear::ShelteredFlameTicks;
        grant.shelteredCopy = 0;
    }
}

bool LiveBreakwater(PlayState* play, u8 id, BreakwaterGrant& grant) {
    if (grant.shelteredCopy && TesseractGear::WornShelteredFlameCopy(id) != grant.shelteredCopy) {
        RemoveShelteredFlame(grant);
    }
    return LiveFieldResistance(play, id, grant.protection) &&
           LivingAlly(play, grant.casterId) == grant.caster &&
           TesseractGear::WornBreakwaterCopy(grant.casterId) == grant.copy;
}

bool LiveGearDefense(PlayState* play, u8 id, const GearDefenseGrant& grant, u32 ticks) {
    if (!grant.recipient || grant.room != play->roomCtx.curRoom.num || play->gameplayFrames - grant.frame > ticks) {
        return false;
    }
    if (id == TESS_RECRUIT_NONE) return &GET_PLAYER(play)->actor == grant.recipient && gSaveContext.health > 0;
    return Tesseract_IsInParty(id) && Tesseract_ActiveCompanion(id, true) == grant.recipient &&
           !gSaveContext.ship.tesseract.fighters[id].downed;
}

bool GearDefenseActive(PlayState* play, u8 id, const Actor* recipient, const GearDefenseGrant& grant, u32 ticks) {
    return recipient && grant.recipient == recipient && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->gameplayFrames != grant.frame && LiveGearDefense(play, id, grant, ticks);
}

bool LiveCarefulReviveWard(PlayState* play) {
    const auto& ward = carefulReviveWard;
    return ward.grant.recipient && !Tesseract_TrialRunning() &&
           Tesseract_IsInParty(ward.grant.wearer) && TesseractGear::WornCarefulReviverCopy() == ward.grant.copy &&
           LiveGearDefense(play, ward.recipient, ward.grant, TesseractGear::CarefulReviveWardTicks) &&
           (!ward.contact || play->gameplayFrames - ward.contactFrame <= 1);
}

bool AbsorbCarefulReviveWard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                             const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = carefulReviveWard;
    if (ward.grant.recipient != receiver->actor || !LiveCarefulReviveWard(play) ||
        ward.grant.frame == play->gameplayFrames || receiver->shape != COLSHAPE_CYLINDER ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !attack->actor->update || (attack->actor->room >= 0 && attack->actor->room != ward.grant.room)) return false;
    if (ward.contact) {
        if (ward.contact != attack || ward.threat != attack->actor) return false;
    } else {
        ward.contact = attack;
        ward.threat = attack->actor;
        if (const auto* rauru = active[TESS_RECRUIT_RAURU]) Spark(play, hit, rauru->kit->color);
    }
    ward.contactFrame = play->gameplayFrames;
    return true;
}

bool LiveCounterspellWard(PlayState* play, const CounterspellWard& ward, u32 copy) {
    return ward.copy == copy && !Tesseract_TrialRunning() &&
           ward.room == play->roomCtx.curRoom.num &&
           play->gameplayFrames - ward.frame <= TesseractGear::CounterspellWardFrames &&
           LivingAlly(play, TESS_RECRUIT_SHEIK) == ward.wearer &&
           Tesseract_FieldCanTarget(play, ward.caster);
}

void ArmCounterspellWard(PlayState* play, const Fighter& sheik, const EnAnubice& caster) {
    if (!FieldActive(play) || Tesseract_TrialRunning() || sheik.burst ||
        LivingAlly(play, TESS_RECRUIT_SHEIK) != &sheik.actor ||
        sheik.attack.info.toucher.dmgFlags != sheik.kit->damage ||
        sheik.attack.info.atHitInfo != &caster.collider.info ||
        caster.collider.base.ac != &sheik.actor || caster.collider.info.acHitInfo != &sheik.attack.info) return;
    if (const u32 copy = TesseractGear::WornCounterspellBellCopy()) {
        std::erase_if(counterspellWards, [&](const CounterspellWard& ward) { return ward.caster == &caster.actor; });
        counterspellWards.push_back({ &caster.actor, nullptr, &sheik.actor, play->gameplayFrames, copy,
                                      play->roomCtx.curRoom.num });
    }
}

void CancelAnubisCast(PlayState* play, const Fighter& sheik, EnAnubice& caster, bool exposedNeedle, bool bounced) {
    EnAnubice_SetupIdle(&caster, play);
    if (exposedNeedle) ArmCounterspellWard(play, sheik, caster);
    if (bounced || !FieldActive(play) || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_SHEIK) != &sheik.actor) return;

    const auto& body = caster.collider;
    const auto& attack = sheik.attack;
    if (attack.info.toucher.dmgFlags != sheik.kit->damage ||
        (body.base.acFlags & (AC_HIT | AC_BOUNCED | AC_HARD | AC_NO_DAMAGE)) != AC_HIT ||
        (body.info.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        attack.base.actor != &sheik.actor || attack.info.atHit != &body.base ||
        attack.info.atHitInfo != &body.info || body.base.ac != &sheik.actor ||
        body.info.acHit != &attack.base || body.info.acHitInfo != &attack.info) return;

    if (TesseractGear::WornStingturn()) caster.stingturnRecastTimer = TesseractGear::StingturnRecastUpdates;
}

bool AbsorbCounterspellWard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                           const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto* sheik = active[TESS_RECRUIT_SHEIK];
    if (counterspellWards.empty() || !sheik || receiver != &sheik->body.base ||
        receiverInfo != &sheik->body.info || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense) {
        return false;
    }
    const auto found = std::find_if(counterspellWards.begin(), counterspellWards.end(),
                                    [attack](const CounterspellWard& ward) { return ward.fireball == attack->actor; });
    if (found == counterspellWards.end() || !LiveCounterspellWard(play, *found, TesseractGear::WornCounterspellBellCopy()) ||
        !attack->actor->update || attack->actor->id != ACTOR_EN_ANUBICE_FIRE ||
        attack->actor->params != 0 || (attack->actor->room >= 0 && attack->actor->room != found->room)) return false;
    const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(attack->actor);
    if (attack != &fire.cylinder.base || attackInfo != &fire.cylinder.info || !fire.unk_15A) return false;
    if (!found->absorbed) {
        found->absorbed = true;
        Spark(play, hit, sheik->kit->color);
    }
    return true;
}

bool LiveSharedTorchReveal(PlayState* play, const SharedTorchReveal& reveal, u32 copy) {
    return reveal.copy == copy && reveal.room == play->roomCtx.curRoom.num &&
           play->gameplayFrames - reveal.frame <= TesseractGear::SharedTorchRevealFrames &&
           LivingAlly(play, TESS_RECRUIT_NAVI) == reveal.navi && !Tesseract_TrialRunning();
}

BorrowedShieldGrant BorrowedShieldFor(PlayState* play, u8 recipient) {
    if (recipient != TESS_RECRUIT_NONE || Tesseract_TrialRunning()) return {};
    return { TesseractGear::WornBorrowedShieldCopy(), play->gameplayFrames, play->roomCtx.curRoom.num, false };
}

bool LiveSharedTorchWard(PlayState* play, u8 id, const SharedTorchWard& ward, u32 copy) {
    return ward.grant.copy == copy && !Tesseract_TrialRunning() &&
           LivingAlly(play, TESS_RECRUIT_NAVI) == ward.navi && LivingAlly(play, id) == ward.grant.recipient &&
           LiveGearDefense(play, id, ward.grant, TesseractGear::SharedTorchWardFrames +
                           (ward.borrowed.extended ? TesseractGear::BorrowedShieldTicks : 0)) &&
           (!ward.contact || play->gameplayFrames - ward.contactFrame <= 1);
}

void FinishSharedTorchHit(PlayState* play, const Actor* enemy) {
    const auto reveal = std::find_if(sharedTorchReveals.begin(), sharedTorchReveals.end(),
                                     [enemy](const SharedTorchReveal& entry) { return entry.enemy == enemy; });
    if (reveal == sharedTorchReveals.end() || !reveal->fighter) return;
    const auto* fighter = reveal->fighter;
    reveal->fighter = nullptr;
    if (play->gameplayFrames != reveal->hitFrame || enemy->colChkInfo.health >= reveal->health ||
        !FieldActive(play) || !LiveSharedTorchReveal(play, *reveal, TesseractGear::WornSharedTorchCopy()) ||
        LivingAlly(play, reveal->fighterId) != fighter) return;

    auto& ward = sharedTorchWards[reveal->fighterId];
    ward = {};
    ward.grant = { fighter, play->gameplayFrames, reveal->copy, reveal->room, TESS_RECRUIT_NAVI };
    ward.navi = reveal->navi;
    ward.borrowed = BorrowedShieldFor(play, reveal->fighterId);
    sharedTorchReveals.erase(reveal);
    Spark(play, fighter->focus.pos, { 105, 210, 255, 255 });
}

void NoteSharedTorchShield(PlayState* play) {
    auto& ward = sharedTorchWards[TESS_RECRUIT_NONE];
    if (!ward.grant.recipient) return;
    const u32 frame = play->gameplayFrames;
    ward.shieldFrame = frame;
    // A native Link shield bounce supersedes his body response for the whole pass.
    if (ward.contact && ward.contactFrame == frame) {
        ward.contact = nullptr;
        ward.threat = nullptr;
    }
}

bool AbsorbSharedTorchWard(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                            const Collider* receiver, const ColliderInfo* receiverInfo) {
    if (receiver->shape != COLSHAPE_CYLINDER || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !attack->actor->update ||
        (attack->actor->room >= 0 && attack->actor->room != play->roomCtx.curRoom.num)) return false;
    const auto ward = std::find_if(sharedTorchWards.begin(), sharedTorchWards.end(),
                                   [receiver](const SharedTorchWard& entry) { return entry.grant.recipient == receiver->actor; });
    if (ward == sharedTorchWards.end()) return false;
    const u8 id = static_cast<u8>(ward - sharedTorchWards.begin());
    const u32 frame = play->gameplayFrames;
    if (ward->grant.frame == frame || (ward->contact && ward->contact != attack) ||
        !LiveSharedTorchWard(play, id, *ward, TesseractGear::WornSharedTorchCopy())) return false;
    if (id == TESS_RECRUIT_NONE) {
        const auto* player = GET_PLAYER(play);
        if (receiver != &player->cylinder.base || player->invincibilityTimer ||
            ward->shieldFrame == frame) return false;
    }
    ward->contact = attack;
    ward->contactFrame = frame;
    ward->threat = attack->actor;
    return true;
}

bool CanReceiveBorrowedCourage(u8 fighter) {
    switch (fighter) {
        case TESS_RECRUIT_DARUNIA:
        case TESS_RECRUIT_IMPA:
        case TESS_RECRUIT_NABOORU:
        case TESS_RECRUIT_SHEIK:
        case TESS_RECRUIT_BIGGORON:
        case TESS_RECRUIT_COUNTERPART: return true;
        default: return false;
    }
}

bool AcceptedGearBodyHit(const Collider& body, const ColliderInfo& hit) {
    const Collider* attack = hit.acHit;
    return body.actor && attack && attack->actor && body.ac == attack->actor &&
           (attack->atFlags & AT_TYPE_ENEMY) && hit.acHitInfo &&
           !(body.acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) &&
           (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
}

bool LiveSteadyAlly(PlayState* play) {
    return steadyAlly.source && steadyAlly.recipient &&
           play->gameplayFrames - steadyAlly.frame <= SteadyAllyWindow && Mastered(TESS_RECRUIT_DARUNIA) &&
           LivingAlly(play, TESS_RECRUIT_DARUNIA) == steadyAlly.source &&
           LivingAlly(play, steadyAlly.id) == steadyAlly.recipient;
}

bool HasSteadyAlly(PlayState* play, const Actor* target) {
    return target == steadyAlly.recipient && play->gameplayFrames != steadyAlly.frame && LiveSteadyAlly(play);
}

bool Casting(Actor* target) {
    if (Tesseract_IsTrialTarget(target)) {
        return Tesseract_TrialNeeds(TESS_RECRUIT_SHEIK, TESS_TRIAL_CASTER_INTERRUPT) &&
               Tesseract_TrialWindingUp(target);
    }
    if (target->id != ACTOR_EN_ANUBICE) {
        return false;
    }
    auto* caster = reinterpret_cast<EnAnubice*>(target);
    return caster->actionFunc == EnAnubice_ShootFireball && caster->skelAnime.curFrame < 12.0f;
}

bool WindingUp(Actor* target) {
    if (Tesseract_IsTrialTarget(target)) return Tesseract_TrialWindingUp(target);
    if (Tesseract_EventWindingUp(target) || Tesseract_CreatureCastWindingUp(target)) return true;
    if (target->id == ACTOR_EN_TEST) {
        auto* stalfos = reinterpret_cast<EnTest*>(target);
        return stalfos->actionFunc == EnTest_SlashDown && stalfos->skelAnime.curFrame < 7.0f;
    }
    return Casting(target);
}

bool GuardUp(const Actor* target) {
    switch (target->id) {
        case ACTOR_EN_TEST:
            return reinterpret_cast<const EnTest*>(target)->unk_7DE != 0;
        case ACTOR_EN_WF:
            return reinterpret_cast<const EnWf*>(target)->action == WOLFOS_ACTION_BLOCKING;
        case ACTOR_EN_BB: {
            const auto* bubble = reinterpret_cast<const EnBb*>(target);
            return bubble->actionFunc == EnBb_Green && bubble->actionState == GreenFlameOn &&
                   bubble->flameScaleX >= 20.0f;
        }
        default:
            return false;
    }
}

bool FreshMagicGuard(const Actor* target) {
    return target->id == ACTOR_EN_BB && GuardUp(target) &&
           reinterpret_cast<const EnBb*>(target)->actionVar2 > 1;
}

bool MagicGuardDown(const Actor* target) {
    if (target->id != ACTOR_EN_BB) return false;
    const auto& bubble = *reinterpret_cast<const EnBb*>(target);
    return bubble.actionFunc == EnBb_Green && bubble.actionState == GreenFlameOff && bubble.timer > 0;
}

bool IsDispelShot(u8 action) {
    return action == TESS_ACTION_L25 || action == TESS_ACTION_L70;
}

bool CanFollowDispel(PlayState* play, const Fighter& f, const Actor* target) {
    return f.dispelled == target && play->gameplayFrames - f.dispelFrame <= DispelFollowupTicks &&
           MagicGuardDown(target);
}

void UpdateSuppression(PlayState* play, Fighter& f) {
    Actor* guard = f.suppressedGuard;
    const u32 age = play->gameplayFrames - f.suppressionFrame;
    if (!guard || age == 0) return;
    if (!Tesseract_FieldCanTarget(play, guard) || (!f.shortenedSuppression && age > 2)) {
        f.suppressedGuard = nullptr;
        return;
    }
    auto& bubble = *reinterpret_cast<EnBb*>(guard);
    if (bubble.actionFunc != EnBb_Green) {
        f.suppressedGuard = nullptr;
        return;
    }
    if (f.shortenedSuppression) {
        if (bubble.actionState == GreenFlameOn) {
            // The flame resumes the time left on its original buff instead of starting a fresh full buff.
            bubble.actionVar2 = f.suppressedFlameTicks - SuppressMagicTicks - 1;
            f.suppressedGuard = nullptr;
        } else if (bubble.actionState != GreenFlameOff) {
            f.suppressedGuard = nullptr;
        }
    } else if (MagicGuardDown(guard)) {
        if (f.suppressedFlameTicks <= SuppressMagicTicks + 1) {
            // Its natural expiry falls inside the suppression, so keep its normal downtime at that point.
            bubble.timer += f.suppressedFlameTicks - 1;
            f.suppressedGuard = nullptr;
        } else {
            bubble.timer = SuppressMagicTicks;
            f.shortenedSuppression = true;
        }
    }
}

bool CanBait(Fighter& f, Actor* foe) {
    return foe->id == ACTOR_EN_TEST && !foe->freezeTimer && WindingUp(foe) &&
           Actor_WorldDistXZToActor(&f.actor, foe) <= 72.0f &&
           std::fabs(foe->world.pos.y - f.actor.world.pos.y) <= 38.0f;
}

bool WeakToElement(const Actor* target, u32 attackDamageFlags) {
    constexpr u32 elementalDamage = DMG_FIRE | DMG_ARROW_ICE | DMG_MAGIC_ICE | DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT;
    const DamageTable* table = target->colChkInfo.damageTable;
    if (!table || !std::has_single_bit(attackDamageFlags) || !(attackDamageFlags & elementalDamage)) {
        return false;
    }
    // Native table entries store health damage in the low nibble. Use the normal projectile as the baseline.
    return (table->table[std::countr_zero(attackDamageFlags)] & 0xF) >
           (table->table[std::countr_zero(static_cast<u32>(DMG_ARROW_NORMAL))] & 0xF);
}

bool Grouped(PlayState* play, Actor* target) {
    if (Actor* event = Tesseract_FindEventTarget(play, target);
        event && Math_Vec3f_DistXYZ(&event->world.pos, &target->world.pos) < 100) return true;
    for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
        if (other != target && Tesseract_FieldCanTarget(play, other) &&
            Math_Vec3f_DistXYZ(&other->world.pos, &target->world.pos) < 100 && Clear(play, other->focus.pos, target->focus.pos)) {
            return true;
        }
    }
    return false;
}

bool IsCaster(int id) {
    return id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_RUTO || id == TESS_RECRUIT_NAVI;
}

bool IsNaviAllyWard(u8 id, u8 action) {
    return id == TESS_RECRUIT_NAVI && (action == TESS_ACTION_L70 || action == TESS_ACTION_L100);
}

bool IsRauruWard(u8 id, u8 action) {
    return id == TESS_RECRUIT_RAURU && (action == TESS_ACTION_L10 || action == TESS_ACTION_L40);
}

bool IsWardTechnique(u8 id, u8 action, bool burst) {
    switch (id) {
        case TESS_RECRUIT_RUTO: return action == TESS_ACTION_L55;
        case TESS_RECRUIT_NAVI:
            return !burst && (Tesseract_TrialNeeds(id, TESS_TRIAL_WARD) || action == TESS_ACTION_PERSONAL);
        default: return false;
    }
}

bool IsRadiantShot(const Fighter& f) {
    return !f.burst && (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_PERSONAL) &&
           Tesseract_CanUseTechnique(TESS_RECRUIT_RAURU, TESS_ACTION_PERSONAL);
}

bool IsMasterySignature(const Fighter& f) {
    return !f.burst && f.actor.colChkInfo.health && (f.action == TESS_ACTION_SIGNATURE ||
        f.action == TESS_ACTION_PERSONAL) && Mastered(f.kit->id);
}

u16 ManaCost(int id, u8 action) {
    if (!IsCaster(id) || action == TESS_ACTION_BASIC || action == TESS_ACTION_SIGNATURE) {
        return 0;
    }
    const u16 base = action == TESS_ACTION_L100 ? 8 : 3;
    const bool damaging = (id == TESS_RECRUIT_RAURU && (action == TESS_ACTION_PERSONAL || action == TESS_ACTION_L55)) ||
                          (id == TESS_RECRUIT_RUTO && (action == TESS_ACTION_L70 || action == TESS_ACTION_L100));
    return base + (damaging && !Tesseract_TrialRunning() ? TesseractGear::AttackManaSurcharge(id) : 0);
}

bool PreparingSupport(u8 id, u8 action) {
    return IsRauruWard(id, action) || IsNaviAllyWard(id, action) ||
           (id == TESS_RECRUIT_RUTO && (action == TESS_ACTION_L10 || action == TESS_ACTION_L55)) ||
           action == TESS_ACTION_REVIVE;
}

void ProtectedAlly(Fighter& f) {
    if (f.cooldown && !f.burst && !Tesseract_TrialRunning() &&
        SuffixBonus(f.kit->id, UncommonSuffix::RestedHand)) {
        f.protectRecovery = true;
    }
}

bool PouchReady(PlayState* play) {
    Player* player = GET_PLAYER(play);
    return gSaveContext.ship.tesseract.redPotionAssigned && Tesseract_RedPotionStock() &&
           Player_ActionToBottle(player, player->itemAction) < 0 && Player_GetBottleHeld(player) < 0;
}

bool CombatNearby(PlayState* play, Fighter& f, bool includeBosses = false) {
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (CanReach(play, f, foe, 450)) return true;
    }
    if (includeBosses) {
        Vec3f origin = Origin(f);
        for (Actor* boss = play->actorCtx.actorLists[ACTORCAT_BOSS].head; boss; boss = boss->next) {
            if (!boss->init && boss->update && (boss->flags & ACTOR_FLAG_HOSTILE) &&
                (boss->room < 0 || boss->room == play->roomCtx.curRoom.num) &&
                Math_Vec3f_DistXYZ(&origin, &boss->focus.pos) <= 450.0f && Clear(play, origin, boss->focus.pos)) {
                return true;
            }
        }
    }
    return CanReach(play, f, Tesseract_FindEventTarget(play, &f.actor), 450);
}

RecruitAidKind FieldAid(u8 id, u8 action, bool burst) {
    if (!ExpansionRecruit(id) || FindKit(id)->role != RecruitRole::Support) return RecruitAidKind::None;
    if (!burst && (action == TESS_ACTION_BASIC || action >= TESS_ACTION_COUNT)) return RecruitAidKind::None;
    if (Tesseract_TrialRunning()) return RecruitSignature(action) || burst ? RecruitAidKind::TrialHeal
                                                                         : RecruitAidKind::None;
    if (!burst && (id == TESS_RECRUIT_MALON || id == TESS_RECRUIT_ZORA_SHOPKEEPER) &&
        (action == TESS_ACTION_L10 || action == TESS_ACTION_L55)) return RecruitAidKind::Potion;
    if (!burst && id == TESS_RECRUIT_MALON && !RecruitSignature(action) && action != TESS_ACTION_L100)
        return RecruitAidKind::None;
    switch (id) {
        case TESS_RECRUIT_MALON: return RecruitAidKind::Rally;
        case TESS_RECRUIT_ZORA_SHOPKEEPER: return RecruitAidKind::Bubble;
        case TESS_RECRUIT_KING_ZORA: return RecruitAidKind::Anchor;
        case TESS_RECRUIT_CUCCO_LADY: return burst ? RecruitAidKind::Swarm : RecruitAidKind::Cleanse;
        case TESS_RECRUIT_GRANNY: return RecruitAidKind::Remedy;
        case TESS_RECRUIT_LAKESIDE_SCIENTIST: return RecruitAidKind::Mixture;
        case TESS_RECRUIT_GURU_GURU: return RecruitAidKind::Tempo;
        case TESS_RECRUIT_ZORA_COURIER: return RecruitAidKind::Dispatch;
        default: return RecruitAidKind::None;
    }
}

struct RecruitAidCast {
    RecruitAidKind kind;
    float reach;
    u16 mana;
    int limit;
    u8 ticks;
    u8 strength;
};

RecruitAidCast AidCast(u8 id, u8 action, bool burst) {
    const auto kind = FieldAid(id, action, burst);
    const bool full = !burst && Tesseract_FullPower(id);
    const bool mastered = !burst && Mastered(id);
    const bool wide = burst || action == TESS_ACTION_L100;
    const bool shared = wide || action == TESS_ACTION_PERSONAL || action == TESS_ACTION_L70;
    const bool extended = action == TESS_ACTION_L40 || action == TESS_ACTION_L55;
    const int reach = extended ? 28 : action == TESS_ACTION_L25 ? 16 : 0;
    RecruitAidCast cast{ kind, 130.0f, TesseractRecruitAidManaCost, 1, 0, 0 };
    if (burst || kind == RecruitAidKind::Potion) cast.mana = 0;
    switch (kind) {
        case RecruitAidKind::TrialHeal:
            cast.strength = burst ? 24 : 8;
            cast.limit = burst ? 3 : 1;
            break;
        case RecruitAidKind::Rally:
            cast.reach = (TesseractGear::WearsRanchCrook() ? 156.0f : 130.0f) +
                         (full ? 24.0f : 0.0f) + (wide ? 30.0f : 0.0f);
            cast.limit = wide ? 3 : 1 + full + (mastered || shared);
            break;
        case RecruitAidKind::Bubble:
            cast.reach += reach;
            cast.limit = wide ? 3 : 1 + (shared || mastered);
            cast.ticks = 35 + (full ? 22 : 0) + (mastered ? 15 : 0) + (burst ? 38 : 0);
            break;
        case RecruitAidKind::Anchor:
            cast.reach = 56.0f + reach + (full ? 16.0f : 0.0f) + (wide ? 26.0f : 0.0f);
            cast.limit = wide ? 3 : 1 + (shared || mastered);
            cast.ticks = 32 + (full ? 14 : 0) + (mastered ? 22 : 0) + (burst ? 32 : 0);
            break;
        case RecruitAidKind::Cleanse:
            cast.reach += reach + (full ? 25.0f : 0.0f);
            cast.limit = wide ? 3 : 1 + (shared || mastered);
            cast.strength = mastered ? 2 : 1;
            break;
        case RecruitAidKind::Remedy:
            cast.reach += reach;
            // Each antidote is charged individually against Granny's existing mana reserve.
            cast.mana = burst ? 0 : full ? 4 : 6;
            cast.limit = wide ? 3 : 1 + shared;
            cast.strength = burst ? 12 : mastered ? 8 : 0;
            break;
        case RecruitAidKind::Mixture:
            cast.reach += reach;
            cast.limit = wide ? 3 : 1 + shared;
            cast.ticks = 42 + (mastered ? 25 : 0) + (burst ? 32 : 0);
            cast.strength = burst ? 35 : full ? 28 : 20;
            break;
        case RecruitAidKind::Tempo:
            cast.reach += reach + (mastered ? 28.0f : 0.0f);
            cast.strength = burst ? 12 : 2 + (full ? 2 : 0) + (mastered ? 2 : 0) + (shared ? 2 : 0) +
                                         (action == TESS_ACTION_L100 ? 3 : 0);
            break;
        case RecruitAidKind::Dispatch:
            cast.reach = 205.0f + reach + (full ? 45.0f : 0.0f) + (mastered ? 35.0f : 0.0f);
            cast.limit = wide ? 3 : 1 + shared;
            break;
        default:
            break;
    }
    return cast;
}

bool AidProtectionLive(PlayState* play, const Fighter& source, const RecruitProtection& ward) {
    return ward.ticks && !source.down && FieldActive(play) && !Tesseract_TrialRunning() &&
           LivingAlly(play, source.kit->id) == &source.actor && LivingAlly(play, ward.id) == ward.ally &&
           play->gameplayFrames - ward.frame < ward.ticks &&
           (source.kit->id == TESS_RECRUIT_LAKESIDE_SCIENTIST || !ward.contact ||
            ward.contactFrame == play->gameplayFrames);
}

bool CuccoSwarmTarget(PlayState* play, Actor* foe) {
    if (!Tesseract_FieldCanTarget(play, foe) || ConcealedPoe(foe) || foe->freezeTimer) return false;
    // These ordinary enemy bodies provide a native zero-damage Deku Nut stun response.
    return foe->id == ACTOR_EN_TITE || foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF;
}

RecruitAid PlanSupport(PlayState* play, Fighter& f, const RecruitAidCast& cast, u64 excluded = 0) {
    if (cast.kind == RecruitAidKind::Potion || cast.kind == RecruitAidKind::TrialHeal)
        return FindRecruitAid(play, f, false, excluded, false);
    RecruitAid best{};
    float priority = std::numeric_limits<float>::lowest();
    Vec3f from = Origin(f);
    for (u8 recipient = 0; recipient < TESS_RECRUIT_COUNT; ++recipient) {
        if ((recipient == f.kit->id && cast.kind != RecruitAidKind::Anchor) ||
            (excluded & (1ULL << recipient))) continue;
        Actor* ally = LivingAlly(play, recipient);
        if (!ally) continue;
        const float distance = Math_Vec3f_DistXYZ(&from, &ally->focus.pos);
        if (distance > cast.reach || !Clear(play, from, ally->focus.pos)) continue;
        float score = -distance;
        switch (cast.kind) {
            case RecruitAidKind::Rally:
            case RecruitAidKind::Dispatch:
                if (!Tesseract_RecruitSlow(play, recipient, false)) continue;
                if (cast.kind == RecruitAidKind::Dispatch) score = distance;
                break;
            case RecruitAidKind::Remedy:
                if (!Tesseract_RecruitPoison(play, recipient, false)) continue;
                break;
            case RecruitAidKind::Cleanse:
                if (Tesseract_RecruitPoison(play, recipient, false)) score += cast.reach;
                else if (!Tesseract_RecruitSlow(play, recipient, false)) continue;
                break;
            case RecruitAidKind::Tempo:
                if (!active[recipient] || active[recipient]->windup <= 1 || active[recipient]->actionStagger) continue;
                score = static_cast<float>(active[recipient]->windup);
                break;
            case RecruitAidKind::Bubble:
            case RecruitAidKind::Anchor:
            case RecruitAidKind::Mixture: {
                const auto& grants = f.recruitProtection;
                if (std::any_of(grants.begin(), grants.end(), [&](const RecruitProtection& ward) {
                    return ward.id == recipient && AidProtectionLive(play, f, ward);
                })) continue;
                TesseractFighterSheet sheet{};
                if (!Tesseract_GetFighterSheet(recipient, &sheet) || !sheet.hp) continue;
                score = -static_cast<float>(sheet.currentHp) / sheet.hp;
                break;
            }
            default:
                continue;
        }
        if (score > priority) {
            best = { ally, recipient, false };
            priority = score;
        }
    }
    return best;
}

bool ReadyRecruitAid(PlayState* play, Fighter& f, u8 action, Actor* foe, bool burst = false) {
    const auto cast = AidCast(f.kit->id, action, burst);
    if (!Tesseract_TrialRunning() && !CombatNearby(play, f)) return false;
    if (cast.kind == RecruitAidKind::Swarm) return f.auxiliarySkel.skeleton && CuccoSwarmTarget(play, foe);
    if (cast.kind == RecruitAidKind::Potion && !PouchReady(play)) return false;
    TesseractFighterSheet sheet{};
    return (!cast.mana || (Tesseract_GetFighterSheet(f.kit->id, &sheet) && sheet.currentMana >= cast.mana)) &&
           PlanSupport(play, f, cast).ally;
}

Actor* RecoveryAlly(PlayState* play, Fighter& f, u8 id, bool revive, TesseractFighterSheet& sheet) {
    if (id == f.kit->id || (id && !Tesseract_IsInParty(id)) ||
        (!id && (revive || gSaveContext.healthAccumulator))) {
        return nullptr;
    }
    Actor* ally = id ? Tesseract_ActiveCompanion(id, revive) : &GET_PLAYER(play)->actor;
    if (!ally || ally->init || !ally->update || (ally->room >= 0 && ally->room != play->roomCtx.curRoom.num) ||
        !Tesseract_GetFighterSheet(id, &sheet) || (revive ? sheet.currentHp != 0 :
                                                sheet.currentHp <= 0 || sheet.currentHp >= sheet.hp)) {
        return nullptr;
    }
    Vec3f from = Origin(f);
    Vec3f to = ally->world.pos;
    if (id != TESS_RECRUIT_NAVI) to.y += 28.0f;
    return Math_Vec3f_DistXYZ(&from, &to) <= 145.0f && Clear(play, from, to) ? ally : nullptr;
}

bool VisibleInRoom(PlayState* play, const Actor* actor) {
    return actor && !actor->init && actor->update && actor->draw && actor->isDrawn &&
           (actor->room < 0 || actor->room == play->roomCtx.curRoom.num);
}

bool CounterpartGuardFollowup(u8 action) {
    return action == TESS_ACTION_L25 || action == TESS_ACTION_L55;
}

bool CounterpartTechnique(u8 action) {
    return CounterpartGuardFollowup(action) || action == TESS_ACTION_L40 ||
           action == TESS_ACTION_L70 || action == TESS_ACTION_L100;
}

bool IsCounterpartTechnique(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_COUNTERPART && !f.burst && !Tesseract_TrialRunning() &&
           CounterpartTechnique(f.action);
}

bool CounterpartOpening(const PlayState* play, const Fighter& f, Actor* foe) {
    return foe->id == ACTOR_EN_TEST && !GuardUp(foe) &&
           reinterpret_cast<const EnTest*>(foe)->actionFunc == EnTest_Stunned &&
           (f.opening == foe || Tesseract_DaruniaOpenedGuard(foe) || Tesseract_HeroBrokeGuard(play, foe));
}

bool CounterpartOrderTarget(PlayState* play, Fighter& f, Actor* foe, u8 action, bool dodged = false,
                            bool approach = false) {
    // Select a guarded foe for pursuit. Fight still requires melee range before the combo starts.
    const float range = action == TESS_ACTION_L70 ? CounterpartFocusRange :
                        approach && action == TESS_ACTION_L100 ? 450.0f : f.kit->range;
    if (f.recovery || f.hitProtection || f.actionStagger || f.guarding || !VisibleInRoom(play, foe) ||
        !Tesseract_CanUseTechnique(f.kit->id, action) || !CanReach(play, f, foe, range)) return false;
    if (action == TESS_ACTION_L70) {
        Player* lead = GET_PLAYER(play);
        return foe == lead->focusActor && Player_CheckHostileLockOn(lead);
    }
    if (CounterpartGuardFollowup(action)) return CounterpartOpening(play, f, foe);
    if (foe->id != ACTOR_EN_TEST) return false;
    if (action == TESS_ACTION_L100) return GuardUp(foe);
    return dodged || WindingUp(foe);
}

bool BiggoronField(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_BIGGORON && !f.burst && !Tesseract_TrialRunning();
}

bool IsGuardSweep(const Fighter& f) {
    return BiggoronField(f) && f.action == TESS_ACTION_L25;
}

bool BiggoronReaction(u8 action) {
    return action == TESS_ACTION_L55 || action == TESS_ACTION_L70;
}

bool ForgeCleave(u8 action) {
    return action == TESS_ACTION_SIGNATURE || action == TESS_ACTION_PERSONAL || action == TESS_ACTION_L40;
}

bool BiggoronGuardUp(const Actor* foe) {
    if (foe->id == ACTOR_EN_IK) {
        // The native Iron Knuckle registers its hard shield in block state 9.
        return reinterpret_cast<const EnIk*>(foe)->unk_2F8 == 9;
    }
    return (foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF) && GuardUp(foe);
}

bool ExposedIronKnuckle(const Actor* foe) {
    return foe->id == ACTOR_EN_IK && (foe->params & 0xFF) != 0 &&
           (reinterpret_cast<const EnIk*>(foe)->armorStatusFlag & 1);
}

bool ForgeBodyAvailable(const Actor* foe) {
    if (foe->id == ACTOR_EN_IK) {
        // Wait for the armor-loss stagger to finish and for the native body hurtbox to return.
        const auto& knuckle = *reinterpret_cast<const EnIk*>(foe);
        return !foe->colorFilterTimer && knuckle.unk_2F8 > 3 && !BiggoronGuardUp(foe);
    }
    return !GuardUp(foe) && !(foe->colorFilterTimer && (foe->colorFilterParams & 0x4000));
}

bool ForgeFollowupTarget(PlayState* play, Fighter& f, Actor* foe) {
    return foe && foe == f.forge.target && VisibleInRoom(play, foe) && CanReach(play, f, foe, f.kit->range) &&
           ForgeBodyAvailable(foe);
}

GuardSweep SelectGuardSweep(PlayState* play, Fighter& f, Actor* foe, bool releasing);

bool BiggoronOrderTarget(PlayState* play, Fighter& f, Actor* foe, u8 action) {
    if (action == TESS_ACTION_L25 && !Tesseract_TrialRunning()) {
        return !f.cooldown && SelectGuardSweep(play, f, foe, false).ally;
    }
    if (action == TESS_ACTION_L40) {
        return CanReach(play, f, foe, 450) && VisibleInRoom(play, foe) && BiggoronGuardUp(foe);
    }
    if (action != TESS_ACTION_L55 && action != TESS_ACTION_L70 && action != TESS_ACTION_L100) {
        return CanReach(play, f, foe, 450);
    }
    if (f.recovery || !CanReach(play, f, foe, f.kit->range) || !VisibleInRoom(play, foe)) return false;
    if (action == TESS_ACTION_L55) return f.setFeetContact && f.recentBlock && f.blockedThreat == foe;
    if (!ExposedIronKnuckle(foe) || !ForgeBodyAvailable(foe)) return false;
    if (action == TESS_ACTION_L70) return f.forge.phase == ForgePhase::Seam && f.forge.target == foe;
    Vec3f above = foe->focus.pos;
    above.y += QuarryOverheadHeight;
    return Clear(play, Origin(f), above) && Clear(play, above, foe->focus.pos);
}

bool IsSheikFeintFollowup(u8 action) {
    return action == TESS_ACTION_L10 || action == TESS_ACTION_L40;
}

bool IsSheikCasterNeedle(u8 action) {
    return action == TESS_ACTION_L25 || action == TESS_ACTION_L55;
}

bool IsSheikTechnique(u8 action) {
    return IsSheikFeintFollowup(action) || IsSheikCasterNeedle(action) || action == TESS_ACTION_L70 ||
           action == TESS_ACTION_L100;
}

bool IsSheikFieldTechnique(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_SHEIK && !f.burst && !Tesseract_TrialRunning() && IsSheikTechnique(f.action);
}

bool IsSureFeintShot(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_SHEIK && f.action == TESS_ACTION_BASIC &&
           f.attack.info.toucher.dmgFlags == DMG_ARROW_NORMAL && !Tesseract_TrialRunning();
}

bool HasFeintOpening(PlayState* play, const Fighter& sheik, const Actor* foe) {
    return foe && foe == sheik.feintTarget && play->gameplayFrames - sheik.feintFrame <= SheikFeintWindow;
}

bool PhysicalFeintArrow(PlayState* play, const Fighter& f, const Actor* foe, u8 action) {
    return action == TESS_ACTION_L10 || action == TESS_ACTION_L100 ||
           (action == TESS_ACTION_BASIC && f.sureFeint && HasFeintOpening(play, f, foe));
}

// Check the chosen move, since Zelda also has physical follow-ups and non-damaging smoke tricks.
u32 GambitDamage(PlayState* play, const Fighter& f, const Actor* foe, u8 action) {
    if (f.kit != &childZeldaKit) return f.kit->damage;
    if (PhysicalFeintArrow(play, f, foe, action)) return DMG_ARROW_NORMAL;
    if (action == TESS_ACTION_L40) return DMG_SLASH_MASTER;
    return action == TESS_ACTION_BASIC || IsSheikCasterNeedle(action) ? DMG_ARROW_LIGHT : 0;
}

bool ExposedCaster(Actor* foe) {
    return foe->id == ACTOR_EN_ANUBICE && !foe->freezeTimer && Casting(foe) &&
           foe->shape.yOffset == 0.0f && !reinterpret_cast<const EnAnubice*>(foe)->isKnockedback;
}

bool IsWoundedFeint(u8 fighter, u8 action) {
    return (fighter == TESS_RECRUIT_IMPA && action == TESS_ACTION_L55) ||
           (fighter == TESS_RECRUIT_SHEIK && action == TESS_ACTION_L70);
}

Actor* WoundedFeintAlly(PlayState* play, Fighter& f, Actor* foe, const Actor* committed = nullptr) {
    if (f.recovery || !VisibleInRoom(play, foe) || foe->category != ACTORCAT_ENEMY ||
        foe->id != ACTOR_EN_TEST || foe->freezeTimer || !CanReach(play, f, foe, committed ? 88.0f : f.kit->range)) return nullptr;
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    if (stalfos.actionFunc != EnTest_SlashDown) return nullptr;
    // Native SlashDown stops tracking Link at frame 4, before the active sword sweep.
    if (!committed && (stalfos.skelAnime.curFrame < 4.0f || stalfos.skelAnime.curFrame >= 7.0f ||
        Actor_WorldDistXZToActor(&f.actor, foe) > 72.0f ||
        std::fabs(f.actor.world.pos.y - foe->world.pos.y) > 38.0f)) return nullptr;

    const bool screen = f.kit->id == TESS_RECRUIT_SHEIK;
    const s16 decoyYaw = Actor_WorldYawTowardActor(foe, &f.actor);
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 ids[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    for (u8 id : ids) {
        if (id == TESS_RECRUIT_NAVI) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = RecoveryAlly(play, f, id, false, sheet);
        if ((committed && ally != committed) || !VisibleInRoom(play, ally) ||
            Actor_WorldDistXZToActor(foe, ally) > (screen ? 88.0f : 90.0f) ||
            std::fabs(ally->world.pos.y - foe->world.pos.y) > 38.0f ||
            !Clear(play, foe->focus.pos, ally->focus.pos)) continue;
        const s16 allyYaw = Actor_WorldYawTowardActor(foe, ally);
        const s16 incoming = allyYaw - foe->shape.rot.y;
        const s16 diverted = allyYaw - (committed ? foe->shape.rot.y : decoyYaw);
        if ((committed || std::abs(static_cast<int>(incoming)) <= (screen ? 0x3000 : 0x27FF)) &&
            std::abs(static_cast<int>(diverted)) > (screen ? 0x5200 : 0x3000)) return ally;
    }
    return nullptr;
}

void ClearWoundedFeint(Fighter& f) {
    f.feintAlly = f.baited = nullptr;
    f.recentFeint = 0;
}

bool ExposedForTwinNeedles(PlayState* play, const Fighter& sheik, Actor* foe) {
    if (foe->freezeTimer || GuardUp(foe) || (foe->colorFilterTimer && (foe->colorFilterParams & 0x4000))) return false;
    if (foe->id == ACTOR_EN_TEST) {
        const auto action = reinterpret_cast<const EnTest*>(foe)->actionFunc;
        return (action == EnTest_SlashDown && HasFeintOpening(play, sheik, foe)) ||
               action == EnTest_SlashDownEnd || action == EnTest_Recoil || action == EnTest_Stunned;
    }
    if (foe->id == ACTOR_EN_WF) {
        const int action = reinterpret_cast<const EnWf*>(foe)->action;
        return action == WOLFOS_ACTION_STUNNED || action == WOLFOS_ACTION_RECOIL_FROM_BLOCKED_SLASH;
    }
    return false;
}

bool SheikTechniqueTarget(PlayState* play, Fighter& sheik, Actor* foe, u8 action) {
    if (!VisibleInRoom(play, foe) || !CanReach(play, sheik, foe,
        action == TESS_ACTION_L40 ? FeintStrikeRange : sheik.kit->range)) return false;
    if (IsSheikFeintFollowup(action)) return !sheik.baited && HasFeintOpening(play, sheik, foe);
    if (IsSheikCasterNeedle(action)) return ExposedCaster(foe);
    if (action == TESS_ACTION_L70) return WoundedFeintAlly(play, sheik, foe) != nullptr;
    return ExposedForTwinNeedles(play, sheik, foe);
}

Actor* SecondNeedleTarget(PlayState* play, Fighter& sheik, Actor* first) {
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe != first && SheikTechniqueTarget(play, sheik, foe, TESS_ACTION_L100)) return foe;
    }
    return nullptr;
}

bool IsImpaTechnique(u8 action) {
    return action == TESS_ACTION_L40 || action == TESS_ACTION_L55 ||
           action == TESS_ACTION_L70 || action == TESS_ACTION_L100;
}

bool IsImpaFieldTechnique(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_IMPA && !f.burst && !Tesseract_TrialRunning() && IsImpaTechnique(f.action);
}

bool IsTwinIntercept(const Fighter& f) {
    return IsImpaFieldTechnique(f) && f.action == TESS_ACTION_L100;
}

bool IsShadowPass(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_IMPA && f.burst && f.action == TESS_ACTION_SIGNATURE;
}

bool IsImpaFlank(Actor& target, Vec3f position) {
    const s16 angle = Actor_WorldYawTowardPoint(&target, &position) - target.shape.rot.y;
    return std::abs(static_cast<int>(angle)) > 0x3000;
}

bool SpearWindingUp(const Actor& foe, int ticksNeeded) {
    if (foe.id != ACTOR_EN_MB || foe.freezeTimer) return false;
    const auto& moblin = reinterpret_cast<const EnMb&>(foe);
    return moblin.attack == 0 && moblin.timer3 >= ticksNeeded &&
           (moblin.actionFunc == EnMb_SpearGuardPrepareAndCharge || moblin.actionFunc == EnMb_SpearPatrolPrepareAndCharge);
}

bool HazardousFloor(PlayState* play, CollisionPoly* poly, s32 bg);

bool ImpaGroundRoute(PlayState* play, Vec3f start, Vec3f& end, bool shadowPass = false) {
    const float distance = Math_Vec3f_DistXZ(&start, &end);
    if (distance < 5.0f || distance > (shadowPass ? 72.0f : 52.0f)) return false;
    const int steps = static_cast<int>(std::ceil(distance / 8.0f));
    Vec3f prior = start;
    for (int step = shadowPass ? 0 : 1; step <= steps; ++step) {
        const float fraction = static_cast<float>(step) / steps;
        Vec3f point{ start.x + fraction * (end.x - start.x), prior.y + 19.0f,
                     start.z + fraction * (end.z - start.z) };
        CollisionPoly* poly;
        s32 bg;
        point.y = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &point);
        if (!poly || poly->normal.y < 0x4000 || std::fabs(point.y - start.y) > 16.0f ||
            std::fabs(point.y - prior.y) > 8.0f || HazardousFloor(play, poly, bg)) return false;
        const auto property = func_80041EA4(&play->colCtx, poly, bg);
        if (property == FLOOR_PROPERTY_5 || property == FLOOR_PROPERTY_12) return false;
        Vec3f from{ prior.x, prior.y + 19.0f, prior.z }, to{ point.x, point.y + 19.0f, point.z };
        if (!step) {
            if (std::fabs(point.y - start.y) > 2.0f) return false;
        } else if (shadowPass) {
            Vec3f hit;
            if (BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, true, true, true, false, &bg) ||
                BgCheck_EntitySphVsWall1(&play->colCtx, &hit, &point, &prior, 12.0f, &poly, 24.0f)) return false;
        } else if (!Clear(play, from, to)) return false;
        prior = point;
    }
    end = prior;
    return true;
}

Vec3f ImpaPositionAround(const Actor& target, s16 angle, float radius) {
    return { target.world.pos.x + Math_SinS(angle) * radius, target.world.pos.y,
             target.world.pos.z + Math_CosS(angle) * radius };
}

bool HoverPivotPosition(PlayState* play, Fighter& impa, Actor* foe, Vec3f& end) {
    if (impa.recovery || foe != impa.flanked || !VisibleInRoom(play, foe) ||
        play->gameplayFrames - impa.flankFrame > HoverPivotWindow ||
        !CanReach(play, impa, foe, impa.kit->range)) return false;
    Vec3f from = impa.actor.world.pos;
    if (!IsImpaFlank(*foe, from)) return false;
    const s16 bearing = Actor_WorldYawTowardPoint(foe, &from);
    const s16 facing = bearing - foe->shape.rot.y;
    const float radius = std::max(48.0f, Actor_WorldDistXZToActor(&impa.actor, foe) + 12.0f);
    end = ImpaPositionAround(*foe, bearing + (facing < 0 ? -0x1600 : 0x1600), radius);
    return Math_Vec3f_DistXZ(&from, &end) <= 52.0f && ImpaGroundRoute(play, from, end, true);
}

bool ImpaInterceptPosition(PlayState* play, Actor& target, Vec3f at) {
    const float distance = Math_Vec3f_DistXZ(&at, &target.world.pos);
    const Vec3f body{ at.x, at.y + 31.0f, at.z };
    return distance >= 23.0f && distance <= 58.0f && std::fabs(at.y - target.world.pos.y) <= 22.0f &&
           Clear(play, body, target.focus.pos);
}

bool ShadowPassTarget(PlayState* play, const Actor* foe) {
    if (!VisibleInRoom(play, foe) || !Tesseract_FieldCanTarget(play, foe) || foe->category != ACTORCAT_ENEMY) return false;
    const DamageTable* table = foe->colChkInfo.damageTable;
    return !table || (table->table[std::countr_zero(static_cast<u32>(DMG_SLASH_MASTER))] & 0xF);
}

bool ShadowPassInReach(PlayState* play, Actor* foe, Vec3f at) {
    const Vec3f body{ at.x, at.y + 31.0f, at.z };
    return ShadowPassTarget(play, foe) && Math_Vec3f_DistXZ(&at, &foe->world.pos) <= 42.0f &&
           std::fabs(at.y - foe->world.pos.y) <= 22.0f && Clear(play, body, foe->focus.pos);
}

bool FindShadowPass(PlayState* play, Fighter& impa, Actor* foe, ShadowPassRoute& route) {
    if (!ShadowPassTarget(play, foe)) return false;
    Vec3f start = impa.actor.world.pos;
    const s16 bearing = Actor_WorldYawTowardPoint(foe, &start);
    bool found = false;
    for (const int direction : { 1, -1 }) {
        ShadowPassRoute candidate{};
        candidate.flank = ImpaPositionAround(*foe, bearing + direction * 0x3400, 36.0f);
        candidate.exit = ImpaPositionAround(*foe, bearing + direction * 0x5C00, 36.0f);
        if (!IsImpaFlank(*foe, candidate.flank) || !ImpaGroundRoute(play, start, candidate.flank, true) ||
            !ShadowPassInReach(play, foe, candidate.flank) ||
            !ImpaGroundRoute(play, candidate.flank, candidate.exit, true)) continue;
        float nearest = 42.0f;
        for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
            if (other == foe) continue;
            const float distance = Math_Vec3f_DistXZ(&candidate.exit, &other->world.pos);
            if (distance < nearest && distance < Math_Vec3f_DistXZ(&candidate.flank, &other->world.pos) &&
                ShadowPassInReach(play, other, candidate.exit)) {
                candidate.second = other;
                nearest = distance;
            }
        }
        if (!found || candidate.second) route = candidate;
        if (candidate.second) return true;
        found = true;
    }
    return found;
}

bool ImpaTechniqueReady(PlayState* play, Fighter& impa, Actor* foe, u8 action, Vec3f& first, Vec3f& second,
                        int thrustTicks) {
    if (!VisibleInRoom(play, foe) || foe->category != ACTORCAT_ENEMY ||
        !CanReachRecruitAction(play, impa, foe, impa.kit->range, action)) {
        return false;
    }
    if (action == TESS_ACTION_L55) return WoundedFeintAlly(play, impa, foe) != nullptr;
    Vec3f from = impa.actor.world.pos;
    const s16 bearing = Actor_WorldYawTowardPoint(foe, &from);
    const s16 facing = bearing - foe->shape.rot.y;
    if (action == TESS_ACTION_L70) {
        if (!SpearWindingUp(*foe, thrustTicks) || std::abs(static_cast<int>(facing)) >= 0x2400) return false;
        const auto& front = reinterpret_cast<const EnMb*>(foe)->frontShielding.elements[0].dim.vtx;
        // Aim the short parry at the center of the native frontal shielding.
        first = { (front[1].x + front[2].x) * 0.5f, (front[1].y + front[2].y) * 0.5f,
                  (front[1].z + front[2].z) * 0.5f };
        Vec3f origin = Origin(impa);
        return Math_Vec3f_DistXYZ(&origin, &first) <= impa.kit->range - 12.0f && Clear(play, origin, first);
    }
    if (action == TESS_ACTION_L40) return HoverPivotPosition(play, impa, foe, first);
    const DamageTable* table = foe->colChkInfo.damageTable;
    if (!table || !(table->table[std::countr_zero(static_cast<u32>(DMG_SLASH_MASTER))] & 0xF)) return false;
    for (const int direction : { 1, -1 }) {
        first = ImpaPositionAround(*foe, bearing + direction * 0x1800, 40.0f);
        second = ImpaPositionAround(*foe, bearing + direction * 0x3800, 40.0f);
        if (ImpaGroundRoute(play, from, first) && ImpaInterceptPosition(play, *foe, first) &&
            ImpaGroundRoute(play, first, second) && ImpaInterceptPosition(play, *foe, second)) return true;
    }
    return false;
}

bool IsRutoWaterAttack(u8 action) {
    return action == TESS_ACTION_L70 || action == TESS_ACTION_L100;
}

bool CanTakeRutoWater(PlayState* play, const Actor* target) {
    if (!Tesseract_FieldCanTarget(play, target) || target->category != ACTORCAT_ENEMY ||
        !target->colChkInfo.health || !target->colChkInfo.damageTable) {
        return false;
    }
    const auto& table = target->colChkInfo.damageTable->table;
    // Native damage entries pack the damage amount in the low nibble.
    return table[std::countr_zero(static_cast<u32>(DMG_HOOKSHOT))] &&
           (table[std::countr_zero(static_cast<u32>(DMG_ARROW_NORMAL))] & 0xF);
}

bool RutoWaterTarget(PlayState* play, Fighter& ruto, Actor* target) {
    return target && play->gameplayFrames - ruto.tetherFrame <= ruto.tetherWindow &&
           std::find(ruto.tethered.begin(), ruto.tethered.end(), target) != ruto.tethered.end() &&
           VisibleInRoom(play, target) && CanTakeRutoWater(play, target) && CanReach(play, ruto, target, ruto.kit->range);
}

bool RutoSweepTarget(PlayState* play, Fighter& ruto, Actor* target) {
    if (!RutoWaterTarget(play, ruto, target)) return false;
    Actor* anchor = ruto.target;
    return target == anchor || (RutoWaterTarget(play, ruto, anchor) &&
           Math_Vec3f_DistXYZ(&anchor->focus.pos, &target->focus.pos) <= CurrentSweepRadius &&
           Clear(play, anchor->focus.pos, target->focus.pos));
}

bool RutoWaterBlocked(const PlayState* play, const Actor* receiver) {
    // These actors discard a body hit if their own native guard bounced during the collision pass.
    switch (receiver->id) {
        case ACTOR_EN_WF:
            // Plated already rejects the matching attack in collision order and accepts other body hits.
            if (Tesseract_CreatureAffix(receiver) == TESS_CREATURE_PLATED) return false;
            break;
        case ACTOR_EN_AM:
        case ACTOR_EN_DODONGO:
        case ACTOR_EN_GELDB:
        case ACTOR_EN_IK:
        case ACTOR_EN_MB:
        case ACTOR_EN_PEEHAT:
        case ACTOR_EN_TEST: break;
        default: return false;
    }
    const auto& collision = play->colChkCtx;
    for (s32 i = 0; i < collision.colACCount; ++i) {
        const Collider* guard = collision.colAC[i];
        if (guard && guard->actor == receiver && (guard->acFlags & AC_BOUNCED)) return true;
    }
    return false;
}

// The damage callback has already admitted a positive soft collider element.
bool LightHitDealsDamage(const PlayState* play, const Actor* foe) {
    if (foe->freezeTimer > 1 || RutoWaterBlocked(play, foe)) return false;
    const u8 effect = foe->colChkInfo.damageEffect;
    switch (foe->id) {
        case ACTOR_EN_TEST:
            // Native Stalfos discards another Light hit during its existing stun.
            return reinterpret_cast<const EnTest*>(foe)->unk_7C8 != 0xB;
        case ACTOR_EN_BB: {
            const auto& bubble = *reinterpret_cast<const EnBb*>(foe);
            constexpr u8 down = 3;
            constexpr u8 stunned = 4;
            if (bubble.action != down && foe->params >= ENBB_RED && (bubble.collider.base.atFlags & AT_BOUNCED)) {
                return false;
            }
            return effect == 0x8 ? bubble.action != stunned : bubble.action != down || bubble.timer < 190;
        }
        case ACTOR_EN_IK: {
            const auto& knuckle = *reinterpret_cast<const EnIk*>(foe);
            // Armored Knuckles ignore the native Light Arrow reaction until their armor breaks.
            return knuckle.unk_2F8 != 2 && knuckle.unk_2F8 != 3 &&
                   effect != 0 && effect != 0xD && (effect != 0xE || knuckle.armorStatusFlag);
        }
        case ACTOR_EN_TITE:
            return Tesseract_TektiteBodyTakesDamage(&reinterpret_cast<const EnTite*>(foe)->collider.base);
        default:
            return true;
    }
}

void BankCinder(PlayState* play, Fighter& f, int before, int after, bool fairyConsumed) {
    if (f.kit->id != TESS_RECRUIT_RAURU || fairyConsumed || after <= 0 || after >= before ||
        !AcceptedGearBodyHit(f.body.base, f.body.info) ||
        f.body.info.acHitInfo->toucher.effect != HIT_SPECIAL_EFFECT_FIRE ||
        !Tesseract_FieldHasWard(play, TESS_RECRUIT_RAURU)) return;
    f.cinderBank.bankedCopy = TesseractGear::WornCinderBankCopy();
}

void ReleaseCinderShot(PlayState* play, Fighter& f) {
    if (f.kit->id != TESS_RECRUIT_RAURU || f.action != TESS_ACTION_SIGNATURE || f.burst ||
        f.attack.info.toucher.dmgFlags != DMG_ARROW_LIGHT || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_RAURU) != &f.actor) return;
    if (f.cinderBank.bankedCopy && f.cinderBank.bankedCopy == TesseractGear::WornCinderBankCopy()) {
        f.cinderBank.shotCopy = f.cinderBank.bankedCopy;
    }
    f.cinderBank.bankedCopy = 0;
}

int CinderShotDamage(PlayState* play, Fighter& f, const Collider* attack, const Collider* target,
                     bool cleanHit) {
    if (!f.cinderBank.shotCopy || !cleanHit || f.credited || attack != &f.attack.base ||
        target != f.attack.info.atHit || f.attack.info.atHitInfo->acHit != attack ||
        f.attack.info.atHitInfo->acHitInfo != &f.attack.info ||
        (f.attack.info.atHitInfo->bumperFlags & BUMP_HIT) == 0 ||
        !LightHitDealsDamage(play, target->actor)) return 0;

    const u32 copy = f.cinderBank.shotCopy;
    f.cinderBank.shotCopy = 0;
    if (copy != TesseractGear::WornCinderBankCopy() || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_RAURU) != &f.actor ||
        !(f.attack.info.atHitInfo->bumper.dmgFlags & DMG_ARROW_FIRE)) return 0;
    // The rider follows the native Fire-arrow damage entry without replacing the Light reaction.
    const auto* table = target->actor->colChkInfo.damageTable;
    if (table && !(table->table[std::countr_zero(static_cast<u32>(DMG_ARROW_FIRE))] & 0xF)) return 0;
    return TesseractGear::CinderBankBonusDamage;
}

Actor* NearbyWardAlly(PlayState* play, Fighter& f, u8 id, TesseractFighterSheet& sheet) {
    Actor* ally = id == TESS_RECRUIT_NONE ? &GET_PLAYER(play)->actor :
                  Tesseract_IsInParty(id) ? Tesseract_ActiveCompanion(id) : nullptr;
    if (!VisibleInRoom(play, ally) || !Tesseract_GetFighterSheet(id, &sheet) || sheet.currentHp <= 0 ||
        Actor_WorldDistXZToActor(&f.actor, ally) > 83 || std::fabs(f.actor.world.pos.y - ally->world.pos.y) > 60) {
        return nullptr;
    }
    Vec3f body = ally->world.pos;
    body.y += 28.0f;
    return Clear(play, Origin(f), body) ? ally : nullptr;
}

void BeginSharedBreathRecovery(Fighter& f, int previousHp, int hp, bool fairyConsumed) {
    f.sharedBreath = {};
    if (f.kit->id == TESS_RECRUIT_RAURU && !fairyConsumed && hp > 0 && hp < previousHp &&
        !Tesseract_TrialRunning() && AcceptedGearBodyHit(f.body.base, f.body.info)) {
        if (const u32 copy = TesseractGear::WornSharedBreathCopy()) {
            f.sharedBreath = { copy, 0, true };
        }
    }
}

void FinishSharedBreathRecovery(PlayState* play, Fighter& f) {
    if (f.sharedBreath.recovering) {
        f.sharedBreath.frame = play->gameplayFrames;
        f.sharedBreath.recovering = false;
    }
}

void CreditSharedBreath(PlayState* play, Fighter& f) {
    if (!f.sharedBreath.copy || f.sharedBreath.recovering || f.recovery ||
        play->gameplayFrames - f.sharedBreath.frame >= TesseractGear::SharedBreathWindow ||
        f.sharedBreath.copy != TesseractGear::WornSharedBreathCopy() || !FieldActive(play) ||
        Tesseract_TrialRunning()) return;

    f.sharedBreath = {};
    Actor* nearest = nullptr;
    u8 recipient = TESS_RECRUIT_COUNT;
    f32 distance = 0.0f;
    for (const u8 id : { TESS_RECRUIT_RUTO, TESS_RECRUIT_NAVI }) {
        TesseractFighterSheet sheet{};
        auto* ally = NearbyWardAlly(play, f, id, sheet);
        if (!ally || sheet.currentMana >= sheet.mana) continue;
        const f32 range = Actor_WorldDistXZToActor(&f.actor, ally);
        if (!nearest || range < distance) {
            nearest = ally;
            recipient = id;
            distance = range;
        }
    }
    if (nearest) {
        Tesseract_RestoreMana(recipient, TesseractGear::SharedBreathRefund);
        Spark(play, nearest->focus.pos, f.kit->color);
    }
}

// Snapshot the actual denied body hit. A guard pose, the guard's target and later
// duplicate contacts suppressed by blockedThreat do not establish a protected ally.
void NoteWatchfulBlock(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                       const Collider* receiver, const ColliderInfo* receiverInfo, bool deferred) {
    if (!watchfulFriend.copy || !f.guarding || watchfulFriend.wearer != &f.actor ||
        receiver->actor == &f.actor || !LiveWatchfulFriend(play) ||
        receiver->shape != COLSHAPE_CYLINDER || receiverInfo != &reinterpret_cast<const ColliderCylinder*>(receiver)->info ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense) return;

    const auto& party = gSaveContext.ship.tesseract.activeParty;
    for (u8 id : { static_cast<u8>(TESS_RECRUIT_NONE), party[0], party[1] }) {
        if (id >= TESS_RECRUIT_COUNT || LivingAlly(play, id) != receiver->actor) continue;
        if (id == TESS_RECRUIT_NONE) {
            const auto* player = GET_PLAYER(play);
            if (receiver != &player->cylinder.base || player->invincibilityTimer ||
                (attack->atFlags & AT_BOUNCED)) return;
        } else if (active[id] ? receiver != &active[id]->body.base : !Tesseract_IsPilotAlly(receiver->actor)) {
            return;
        }
        // Each admission site already checked the guard's native ally range.
        // A single reflected projectile may overlap Nabooru before the protected body.
        if (deferred && !f.shieldStance.ticks &&
            std::any_of(watchfulFriend.allies.begin(), watchfulFriend.allies.end(), [&](const auto& prior) {
                return prior.pending && prior.frame == play->gameplayFrames && prior.confirmation == attack;
            })) return;

        auto& ally = watchfulFriend.allies[id];
        ally.pending = receiver->actor;
        ally.confirmation = deferred ? attack : nullptr;
        ally.frame = play->gameplayFrames;
        return;
    }
}

// Resolve after the full collision pass. Mirror returns and Shield Stance must
// also have committed this exact attack through their native guard paths.
void FinishWatchfulBlock(PlayState* play, Fighter& f, const Collider* confirmed = nullptr,
                         u8 protectedId = TESS_RECRUIT_COUNT) {
    if (watchfulFriend.wearer != &f.actor || !LiveWatchfulFriend(play)) return;
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        auto& ally = watchfulFriend.allies[id];
        if (!ally.pending || ally.confirmation != confirmed || ally.frame != play->gameplayFrames ||
            (protectedId != TESS_RECRUIT_COUNT && protectedId != id)) continue;
        Actor* target = ally.pending;
        ally.pending = nullptr;
        if ((id == TESS_RECRUIT_NONE && watchfulFriend.shieldFrame == ally.frame) ||
            LivingAlly(play, id) != target) continue;
        ally.ward = { target, ally.frame, watchfulFriend.room, TesseractGear::WatchfulFriendTicks };
        Spark(play, target->focus.pos, f.kit->color);
    }
}

bool IsMirrorReturn(u8 action) {
    return action == TESS_ACTION_L40 || action == TESS_ACTION_L100;
}

Actor* IncomingMirrorFire(PlayState* play, Fighter& f, Actor* caster) {
    const bool twin = EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::TwinReflection);
    if (!VisibleInRoom(play, caster) || caster->id != ACTOR_EN_ANUBICE || !Tesseract_FieldCanTarget(play, caster) ||
        (!twin && !CanReach(play, f, caster, MirrorReturnRange)) ||
        Actor_WorldDistXZToActor(&f.actor, caster) > MirrorReturnRange) return nullptr;

    TesseractFighterSheet sheet{};
    Actor* lead = NearbyWardAlly(play, f, TESS_RECRUIT_NONE, sheet);
    Vec3f mouth = reinterpret_cast<EnAnubice*>(caster)->fireballPos;
    for (Actor* ball = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; ball; ball = ball->next) {
        if (ball->id != ACTOR_EN_ANUBICE_FIRE || ball->params != 0 || !VisibleInRoom(play, ball)) continue;
        const auto& fire = *reinterpret_cast<EnAnubiceFire*>(ball);
        const auto& velocity = ball->velocity;
        const float speedSquared = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z;
        if (!fire.unk_15A || speedSquared < 1.0f || !(fire.cylinder.base.atFlags & AT_TYPE_ENEMY) ||
            (fire.cylinder.base.atFlags & (AT_HIT | AT_BOUNCED))) continue;

        // Anubis spawns the fireball without a parent. Match its original spawn to the casting mouth.
        Vec3f spawn = ball->home.pos;
        spawn.y -= 15.0f;
        const float distance = Math_Vec3f_DistXYZ(&spawn, &mouth);
        if (distance > 48.0f || (!twin && !Clear(play, ball->world.pos, caster->focus.pos))) continue;
        bool belongsToCaster = true;
        for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
            if (other == caster || other->id != ACTOR_EN_ANUBICE || !Tesseract_FieldCanTarget(play, other)) continue;
            Vec3f otherMouth = reinterpret_cast<EnAnubice*>(other)->fireballPos;
            if (Math_Vec3f_DistXYZ(&spawn, &otherMouth) <= distance + 8.0f) {
                belongsToCaster = false;
                break;
            }
        }
        if (!belongsToCaster) continue;

        for (Actor* ally : { &f.actor, lead }) {
            if (!ally) continue;
            Vec3f body = ally->world.pos;
            body.y += 22.0f;
            const Vec3f delta{ body.x - ball->world.pos.x, body.y - ball->world.pos.y, body.z - ball->world.pos.z };
            const float ticks = (delta.x * velocity.x + delta.y * velocity.y + delta.z * velocity.z) / speedSquared;
            if (ticks < -0.75f || ticks > std::min(9.0f, static_cast<float>(fire.unk_15A))) continue;
            Vec3f nearest{ ball->world.pos.x + ticks * velocity.x, ball->world.pos.y + ticks * velocity.y,
                           ball->world.pos.z + ticks * velocity.z };
            if (Math_Vec3f_DistXYZ(&nearest, &body) < 32.0f && Clear(play, ball->world.pos, body)) return ball;
        }
    }
    return nullptr;
}

Actor* MirrorReturnTarget(PlayState* play, Fighter& f, Vec3f at) {
    if (!VisibleInRoom(play, f.target) || !Tesseract_FieldCanTarget(play, f.target) ||
        Actor_WorldDistXZToActor(&f.actor, f.target) > MirrorReturnRange) return nullptr;
    if (Clear(play, at, f.target->focus.pos)) {
        return CanReach(play, f, f.target, MirrorReturnRange) ? f.target : nullptr;
    }
    if (!EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::TwinReflection)) return nullptr;
    Actor* best = nullptr;
    float closest = MirrorReturnRange;
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe == f.target || !Tesseract_FieldCanTarget(play, foe) || !VisibleInRoom(play, foe) ||
            Tesseract_IsEventTarget(foe)) continue;
        const float range = Math_Vec3f_DistXYZ(&at, &foe->focus.pos);
        if (range >= closest || !Clear(play, at, foe->focus.pos)) continue;
        closest = range;
        best = foe;
    }
    return best;
}

void GiveSolarWard(PlayState* play, Fighter& f) {
    if (Tesseract_TrialRunning() || !EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::SolarAegis)) return;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    AllyWard ward{};
    float closest = 83.0f;
    for (u8 id : { static_cast<u8>(TESS_RECRUIT_NONE), party[0], party[1] }) {
        if (id == TESS_RECRUIT_NABOORU) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = NearbyWardAlly(play, f, id, sheet);
        if (!ally) continue;
        const float distance = Actor_WorldDistXZToActor(&f.actor, ally);
        const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(&f.actor, ally) - f.actor.shape.rot.y);
        if (distance >= closest || std::abs(static_cast<int>(angle)) > 0x4800) continue;
        ward.charges[0].ally = ally;
        ward.charges[0].id = id;
        ward.ticks = 65;
        closest = distance;
    }
    if (ward.ticks) {
        ward.borrowed = BorrowedShieldFor(play, ward.charges[0].id);
        f.solarWard = ward;
        Spark(play, ward.charges[0].ally->focus.pos, f.kit->color);
    }
}

void ReflectAnubisFireball(EnAnubiceFire& fire, Vec3f velocity) {
    fire.actor.params = 1;
    fire.cylinder.base.atFlags &= ~(AT_HIT | AT_BOUNCED | AT_TYPE_ENEMY);
    fire.cylinder.base.atFlags |= AT_TYPE_PLAYER;
    fire.cylinder.info.toucher.dmgFlags = DMG_ARROW_FIRE;
    fire.unk_15A = 30;
    fire.actor.velocity = velocity;
}

void ResolveMirrorReturn(PlayState* play, Fighter& f) {
    if (!f.mirrorPending) return;
    Actor* ball = f.mirrorProjectile;
    f.mirrorPending = false;
    f.mirrorProjectile = nullptr;
    const u8 id = f.kit->id;
    const bool aimed = IsMirrorReturn(f.action);
    if (aimed) f.guarding = 0;
    if (id != TESS_RECRUIT_NABOORU || f.burst || Tesseract_TrialRunning() ||
        !FieldActive(play) || LivingAlly(play, id) != &f.actor ||
        !Tesseract_CanUseTechnique(id, f.action) || !VisibleInRoom(play, ball) ||
        ball->id != ACTOR_EN_ANUBICE_FIRE || ball->params != 0) return;

    auto& fire = *reinterpret_cast<EnAnubiceFire*>(ball);
    const u8 flags = fire.cylinder.base.atFlags;
    if (!fire.unk_15A || !(flags & AT_TYPE_ENEMY) || (flags & (AT_HIT | AT_BOUNCED))) return;
    if (!aimed) {
        const auto velocity = fire.actor.velocity;
        ReflectAnubisFireball(fire, { -velocity.x, -velocity.y, -velocity.z });
        f.guarding = 0;
        f.recentBlock = 18;
    } else {
        Vec3f at = ball->world.pos;
        Actor* destination = MirrorReturnTarget(play, f, at);
        if (!destination) return;

        Vec3f aim = destination->focus.pos;
        const float distance = Math_Vec3f_DistXYZ(&at, &aim);
        if (distance < 1.0f) return;
        const Vec3f direction{ aim.x - at.x, aim.y - at.y, aim.z - at.z };
        if (f.action == TESS_ACTION_L40) {
            const float step = 15.0f / distance;
            ReflectAnubisFireball(fire, { direction.x * step, direction.y * step, direction.z * step });
        } else {
            // Spend the fireball at contact. Its power travels in a narrow, target-only strike.
            fire.cylinder.base.atFlags &= ~(AT_HIT | AT_BOUNCED | AT_TYPE_ENEMY);
            fire.unk_15A = 0;
            fire.actor.velocity = {};
            f.attack.info.toucher.dmgFlags = DMG_ARROW_FIRE;
            f.target = destination;
            f.shot = at;
            f.flight = static_cast<int>(std::ceil(distance / 12.0f));
            f.velocity = { direction.x / f.flight, direction.y / f.flight, direction.z / f.flight };
        }
    }
    if (Mastered(id)) f.temperedGuard = 180;
    FinishWatchfulBlock(play, f, &fire.cylinder.base);
    GiveSolarWard(play, f);
    if (aimed) Audio_PlayActorSound2(ball, NA_SE_IT_SHIELD_REFLECT_SW);
    Spark(play, f.mirrorHit, f.kit->color);
    Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
}

bool ForgeRingLive(PlayState* play, Fighter& f) {
    return !f.down && !f.burst && !Tesseract_TrialRunning() && FieldActive(play) &&
           f.forgeRing.scene == play->sceneNum && f.forgeRing.room == play->roomCtx.curRoom.num &&
           LivingAlly(play, TESS_RECRUIT_NABOORU) == &f.actor &&
           Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70);
}

void BeginForgeRingGuard(PlayState* play, Fighter& f) {
    auto& ring = f.forgeRing;
    ring.guardCopy = 0;
    if (f.action != TESS_ACTION_SIGNATURE || !f.signature || f.burst || f.recovery) return;
    const u32 copy = TesseractGear::WornForgeRingCopy();
    if (!copy) return;
    if (ring.scene != play->sceneNum || ring.room != play->roomCtx.curRoom.num) ring = {};
    ring.scene = play->sceneNum;
    ring.room = play->roomCtx.curRoom.num;
    if (!ForgeRingLive(play, f)) return;
    ring.guardCopy = copy;
    ring.guardFrame = play->gameplayFrames;
}

void ForgeRingHeavyBlock(PlayState* play, Fighter& f) {
    auto& ring = f.forgeRing;
    const u32 age = play->gameplayFrames - ring.guardFrame;
    if (ring.guardCopy && age && age <= TesseractGear::ForgeRingGuardTicks && !f.recovery &&
        f.action == TESS_ACTION_SIGNATURE && f.signature && ForgeRingLive(play, f) &&
        ring.guardCopy == TesseractGear::WornForgeRingCopy()) {
        ring.earnedCopy = ring.guardCopy;
        ring.earnedFrame = play->gameplayFrames;
    }
    ring.guardCopy = 0;
}

void CommitForgeRing(PlayState* play, Fighter& f) {
    auto& ring = f.forgeRing;
    auto& stance = f.shieldStance;
    const u32 age = play->gameplayFrames - ring.earnedFrame;
    if (ring.earnedCopy && age && age <= TesseractGear::ForgeRingWindow && ForgeRingLive(play, f) &&
        ring.earnedCopy == TesseractGear::WornForgeRingCopy()) {
        stance.forgeRingCopy = ring.earnedCopy;
        stance.forgeRingLead = stance.charges[0].ally;
        stance.forgeRingPeer = stance.charges[1].ally;
        stance.forgeRingPeerId = stance.charges[1].id;
    }
    ring.guardCopy = ring.earnedCopy = 0;
}

AllyWard SelectShieldStance(PlayState* play, Fighter& f) {
    AllyWard stance{};
    TesseractFighterSheet sheet{};
    Actor* lead = NearbyWardAlly(play, f, TESS_RECRUIT_NONE, sheet);
    if (!lead) return stance;
    for (u8 id : gSaveContext.ship.tesseract.activeParty) {
        if (id == TESS_RECRUIT_NONE || id == TESS_RECRUIT_NABOORU || id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = NearbyWardAlly(play, f, id, sheet);
        if (!ally) continue;
        stance.charges[0].ally = lead;
        stance.charges[0].id = TESS_RECRUIT_NONE;
        stance.charges[1].ally = ally;
        stance.charges[1].id = id;
        stance.ticks = ShieldStanceTicks;
        break;
    }
    return stance;
}

AllyWard SelectRauruWard(PlayState* play, Fighter& rauru, u8 action) {
    AllyWard ward{};
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 allies[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    const bool telegraphed = action == TESS_ACTION_L40;
    float lowestRatio = 0.5f;
    for (u8 id : allies) {
        // Anubis telegraphs a fireball aimed at the lead.
        if (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI || (telegraphed && id != TESS_RECRUIT_NONE)) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = NearbyWardAlly(play, rauru, id, sheet);
        if (!ally) continue;
        const float ratio = static_cast<float>(sheet.currentHp) / sheet.hp;
        auto& charge = ward.charges[0];
        if (!telegraphed && (ratio > lowestRatio || (ratio == lowestRatio && charge.ally))) continue;
        lowestRatio = ratio;
        charge.ally = ally;
        charge.id = id;
        ward.ticks = 65;
    }
    return ward;
}

bool RauruWardThreat(PlayState* play, Actor* foe, u8 action) {
    return foe->id == ACTOR_EN_ANUBICE && VisibleInRoom(play, foe) &&
           (action == TESS_ACTION_L10 || Casting(foe));
}

AllyWard SelectNaviWard(PlayState* play, Fighter& navi, u8 action) {
    AllyWard ward{};
    if (!VisibleInRoom(play, GET_PLAYER(play)->naviActor)) return ward;
    ward.aegis = action == TESS_ACTION_L100;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 allies[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    float lowestRatio = 0.5f;
    for (size_t i = 0; i < ARRAY_COUNT(allies); ++i) {
        const u8 id = allies[i];
        if (i != 0 && (id == TESS_RECRUIT_NONE || id == TESS_RECRUIT_NAVI || (i == 2 && id == allies[1]))) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = NearbyWardAlly(play, navi, id, sheet);
        if (!ally) continue;
        if (!ward.aegis) {
            const float ratio = static_cast<float>(sheet.currentHp) / sheet.hp;
            if (ratio > lowestRatio || (ratio == lowestRatio && ward.charges[0].ally)) continue;
            lowestRatio = ratio;
        }
        auto& charge = ward.charges[ward.aegis ? i : 0];
        charge.ally = ally;
        charge.id = id;
        ward.ticks = ward.aegis ? 110 : 65;
    }
    return ward;
}

bool AbsorbNaviWard(PlayState* play, Fighter& navi, const Collider* attack, const ColliderInfo* attackInfo,
                    const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = navi.naviWard;
    Player* player = GET_PLAYER(play);
    if (!ward.ticks || Tesseract_TrialRunning() || navi.down || !Tesseract_IsInParty(TESS_RECRUIT_NAVI) ||
        navi.actor.room != play->roomCtx.curRoom.num || !VisibleInRoom(play, player->naviActor) ||
        !VisibleInRoom(play, attack->actor) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE)) {
        return false;
    }
    const u32 frame = play->gameplayFrames;
    if (receiver->actor == &player->actor && (player->invincibilityTimer != 0 ||
        (ward.shieldContact == attack && ward.shieldFrame == frame))) {
        return false;
    }
    auto charge = std::find_if(ward.charges.begin(), ward.charges.end(), [&](const AllyWard::Charge& candidate) {
        return candidate.ally == receiver->actor;
    });
    TesseractFighterSheet sheet{};
    if (charge == ward.charges.end() || !WardChargeActive(ward, *charge) ||
        NearbyWardAlly(play, navi, charge->id, sheet) != charge->ally) return false;
    // An active slash or projectile can overlap the same body for several collision passes.
    if (charge->contact) {
        if (charge->contact != attack || charge->threat != attack->actor || frame - charge->contactFrame > 1) return false;
        charge->contactFrame = frame;
        return true;
    }
    const auto& touch = attackInfo->toucher;
    const int damage = touch.damage - receiverInfo->bumper.defense;
    const bool hoardedFire = Tesseract_CreatureHoardedFire(attack);
    const bool severeEffect = touch.effect == HIT_SPECIAL_EFFECT_FIRE || touch.effect == HIT_SPECIAL_EFFECT_ICE ||
                              touch.effect == HIT_SPECIAL_EFFECT_ELECTRIC || touch.effect == HIT_SPECIAL_EFFECT_KNOCKBACK ||
                              hoardedFire;
    if (damage <= 0 || (ward.aegis && damage < 0x10 && !severeEffect)) return false;
    charge->contact = attack;
    charge->threat = attack->actor;
    charge->contactFrame = frame;
    charge->hit = hit;
    charge->pending = true;
    charge->spell = attack->actor->id == ACTOR_EN_ANUBICE_FIRE && attack->actor->params == 0;
    if (ward.measuredStorm.copy) {
        charge->measuredStormEffect = hoardedFire ? static_cast<u8>(HIT_SPECIAL_EFFECT_FIRE) : touch.effect;
    }
    return true;
}

void CreditMeasuredStorm(PlayState* play, Fighter& navi, const AllyWard::Charge& charge) {
    auto& ward = navi.naviWard;
    auto& storm = ward.measuredStorm;
    if (!storm.copy || !ward.aegis || Tesseract_TrialRunning() || !FieldActive(play) ||
        LivingAlly(play, TESS_RECRUIT_NAVI) != &navi.actor ||
        TesseractGear::WornMeasuredStormCopy() != storm.copy ||
        !charge.contact || !charge.threat || charge.contactFrame != play->gameplayFrames ||
        LivingAlly(play, charge.id) != charge.ally ||
        (charge.id == TESS_RECRUIT_NONE && ward.shieldContact == charge.contact &&
         ward.shieldFrame == charge.contactFrame)) return;

    if (charge.measuredStormEffect == HIT_SPECIAL_EFFECT_FIRE) {
        if (!storm.sawFire) {
            storm.sawFire = true;
            storm.fireFrame = charge.contactFrame;
        }
    } else if (charge.measuredStormEffect == HIT_SPECIAL_EFFECT_ICE && storm.sawFire &&
               storm.fireFrame != charge.contactFrame) {
        storm = {};
        Tesseract_RestoreMana(TESS_RECRUIT_NAVI, TesseractGear::MeasuredStormManaRefund);
    }
}

u8 BreakwaterContactAffinity(const Collider& attack, const ColliderInfo& attackInfo) {
    // Anubis's fireball is the elemental projectile these native wards accept.
    if (attack.actor->id == ACTOR_EN_ANUBICE_FIRE && attack.actor->params == 0 &&
        (attack.atFlags & AT_TYPE_ENEMY) && attackInfo.toucher.effect == HIT_SPECIAL_EFFECT_FIRE) {
        const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(attack.actor);
        if (&attack == &fire.cylinder.base && &attackInfo == &fire.cylinder.info) return TESS_AFFINITY_FIRE;
    }
    return TESS_AFFINITY_PHYSICAL;
}

void GrantBreakwater(PlayState* play, const Fighter& caster, const AllyWard& ward,
                     const AllyWard::Charge& charge) {
    const u8 casterId = caster.kit->id;
    if (!ward.breakwaterCopy || charge.breakwaterAffinity == TESS_AFFINITY_PHYSICAL ||
        charge.id == casterId || !charge.ally || !charge.contact || charge.contact->actor != charge.threat ||
        charge.contactFrame != play->gameplayFrames ||
        (charge.id == TESS_RECRUIT_NONE &&
         ((charge.contact->atFlags & AT_BOUNCED) ||
          (ward.shieldContact == charge.contact && ward.shieldFrame == charge.contactFrame))) ||
        !FieldActive(play) || Tesseract_TrialRunning() ||
        TesseractGear::WornBreakwaterCopy(casterId) != ward.breakwaterCopy) return;

    BreakwaterGrant grant{
        { charge.ally, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::BreakwaterTicks },
        &caster.actor, ward.breakwaterCopy, casterId, charge.breakwaterAffinity, 0,
    };
    if (!LiveBreakwater(play, charge.id, grant)) return;
    if (grant.affinity == TESS_AFFINITY_FIRE) {
        grant.shelteredCopy = TesseractGear::WornShelteredFlameCopy(charge.id);
        if (grant.shelteredCopy) grant.protection.ticks += TesseractGear::ShelteredFlameTicks;
    }
    breakwater[charge.id] = grant;
}

bool AbsorbRauruWard(PlayState* play, Fighter& rauru, const Collider* attack, const ColliderInfo* attackInfo,
                     const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = rauru.spellWard;
    auto& charge = ward.charges[0];
    Actor* ball = attack->actor;
    if (!ward.ticks || charge.ally != receiver->actor || rauru.down ||
        rauru.actor.room != play->roomCtx.curRoom.num || !Tesseract_IsInParty(TESS_RECRUIT_RAURU) ||
        Tesseract_TrialRunning() || ball->id != ACTOR_EN_ANUBICE_FIRE || ball->params != 0 ||
        !VisibleInRoom(play, ball) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense) {
        return false;
    }
    const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(ball);
    if (attack != &fire.cylinder.base || !fire.unk_15A) return false;
    const u32 frame = play->gameplayFrames;
    if (charge.id == TESS_RECRUIT_NONE && (GET_PLAYER(play)->invincibilityTimer ||
        (ward.shieldContact == attack && ward.shieldFrame == frame))) {
        return false;
    }
    TesseractFighterSheet sheet{};
    if (NearbyWardAlly(play, rauru, charge.id, sheet) != charge.ally) return false;
    if (charge.pending) return charge.contact == attack && charge.contactFrame == frame;
    charge.contact = attack;
    charge.threat = ball;
    charge.contactFrame = frame;
    charge.hit = hit;
    charge.pending = true;
    charge.breakwaterAffinity =
        ward.breakwaterCopy && (charge.id != TESS_RECRUIT_NONE || receiver == &GET_PLAYER(play)->cylinder.base)
            ? BreakwaterContactAffinity(*attack, *attackInfo)
            : TESS_AFFINITY_PHYSICAL;
    return true;
}

void NoteWardShieldContact(PlayState* play, AllyWard& ward, const Collider* attack) {
    if (!ward.ticks) return;
    ward.shieldContact = attack;
    ward.shieldFrame = play->gameplayFrames;
    // Both the body and shield can overlap the same attack in either order.
    auto& lead = ward.charges[0];
    if (lead.id == TESS_RECRUIT_NONE && lead.pending && lead.contact == attack &&
        lead.contactFrame == ward.shieldFrame) {
        lead.contact = nullptr;
        lead.threat = nullptr;
        lead.pending = false;
    }
}

bool NativeGuardProjectile(PlayState* play, const Collider* attack) {
    const Actor* source = attack->actor;
    if (source->init || !source->update || (source->room >= 0 && source->room != play->roomCtx.curRoom.num)) {
        return false;
    }
    switch (source->id) {
        case ACTOR_EN_ANUBICE_FIRE: {
            const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(source);
            return source->params == 0 && fire.unk_15A && attack == &fire.cylinder.base;
        }
        case ACTOR_EN_NUTSBALL:
            return attack == &reinterpret_cast<const EnNutsball*>(source)->collider.base;
        case ACTOR_EN_OKUTA:
            return source->params == 0x10 && attack == &reinterpret_cast<const EnOkuta*>(source)->collider.base;
        default:
            return false;
    }
}

bool AbsorbForgeDoor(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                     const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    const u8 id = TESS_RECRUIT_BIGGORON;
    if (!f.forgeBarrierTicks || f.actor.freezeTimer > 1 || LivingAlly(play, id) != &f.actor ||
        Tesseract_TrialRunning() || !EquippedArtifact(id, ArtifactEffect::ForgeDoor) ||
        !NativeGuardProjectile(play, attack) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        Actor_WorldDistXZToActor(&f.actor, receiver->actor) > 82.0f || !VisibleInRoom(play, attack->actor) ||
        std::fabs(f.actor.world.pos.y - hit.y) > 65.0f || !Clear(play, Origin(f), hit)) return false;

    const Player* player = GET_PLAYER(play);
    const bool lead = receiver->actor == &player->actor;
    const auto& shield = player->shieldQuad;
    const bool sameShieldBounce = (shield.base.acFlags & AC_BOUNCED) && shield.info.acHit == attack &&
                                  shield.info.acHitInfo == attackInfo;
    if (lead && (receiver != &player->cylinder.base || player->invincibilityTimer || sameShieldBounce)) return false;
    if ((attack->atFlags & (AT_BOUNCED | AT_HIT)) && !sameShieldBounce) return false;

    const s16 angle = static_cast<s16>(Actor_WorldYawTowardActor(&f.actor, attack->actor) - f.actor.shape.rot.y);
    if (std::abs(static_cast<int>(angle)) > 0x3000) return false;

    auto& pending = f.forgeDoorHit;
    if (pending.threat && pending.frame == play->gameplayFrames) {
        if (pending.attack != attack || pending.threat != attack->actor) return false;
        // A peer's admitted contact remains eligible even if Link shields the same missile.
        if (!lead && !pending.peer) {
            pending.position = hit;
            pending.peer = true;
        }
    } else {
        pending = { attack, attack->actor, hit, play->gameplayFrames, !lead };
    }
    return true;
}

void ResolveForgeDoor(PlayState* play, Fighter& f) {
    const auto hit = f.forgeDoorHit;
    f.forgeDoorHit = {};
    if (!hit.threat || !f.forgeBarrierTicks || hit.frame != play->gameplayFrames ||
        !hit.threat->update || !EquippedArtifact(TESS_RECRUIT_BIGGORON, ArtifactEffect::ForgeDoor)) return;

    f.forgeBarrierTicks = 0;
    Tesseract_StopGuardProjectile(hit.attack);
    Spark(play, hit.position, f.kit->color);
}

bool AbsorbRutoWaterGuard(PlayState* play, Fighter& ruto, const Collider* attack, const ColliderInfo* attackInfo,
                         const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = ruto.spellWard;
    auto& charge = ward.charges[0];
    Player* player = GET_PLAYER(play);
    Actor* ally = receiver->actor;
    const u32 frame = play->gameplayFrames;
    if (!ward.ticks || ruto.burst || Tesseract_TrialRunning() ||
        !Tesseract_IsInParty(TESS_RECRUIT_RUTO) ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_RUTO, TESS_ACTION_L55) || ally == &ruto.actor ||
        (receiver->acFlags & AC_NO_DAMAGE) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !NativeGuardProjectile(play, attack)) {
        return false;
    }
    if (charge.pending) return charge.ally == ally && charge.contact == attack && charge.contactFrame == frame;
    // The native attack visits multiple receivers. Only Link's own shield can veto his body.
    u8 id = TESS_RECRUIT_NONE;
    if (ally == &player->actor) {
        if (receiver != &player->cylinder.base || player->invincibilityTimer ||
            (ward.shieldContact && ward.shieldFrame == frame)) return false;
    } else {
        if (receiver->shape != COLSHAPE_CYLINDER) return false;
        for (u8 member : gSaveContext.ship.tesseract.activeParty) {
            if (member && Tesseract_ActiveCompanion(member) == ally) {
                id = member;
                break;
            }
        }
        if (id == TESS_RECRUIT_NONE) return false;
    }
    TesseractFighterSheet sheet{};
    if (NearbyWardAlly(play, ruto, id, sheet) != ally) return false;
    charge = { ally, attack, attack->actor, frame, hit, id, true };
    if (ward.breakwaterCopy && !(receiver->acFlags & AC_HARD)) {
        charge.breakwaterAffinity = BreakwaterContactAffinity(*attack, *attackInfo);
    }
    return true;
}

bool ResolveWaterGuardPeerHit(PlayState* play, Fighter& ruto, const Collider* attack, const Actor* target) {
    auto& ward = ruto.spellWard;
    // A provisional Link contact can mask a peer until the native shield pass is complete.
    if (!ward.ticks || ward.charges[0].pending || !ward.shieldContact ||
        ward.shieldFrame != play->gameplayFrames || target == &GET_PLAYER(play)->actor) {
        return false;
    }

    const auto& collision = play->colChkCtx;
    for (s32 i = 0; i < collision.colACCount; ++i) {
        Collider* receiver = collision.colAC[i];
        if (!receiver || receiver->actor != target || receiver->shape != COLSHAPE_CYLINDER ||
            !(receiver->acFlags & AC_HIT) || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
            continue;
        }
        const auto& info = reinterpret_cast<ColliderCylinder*>(receiver)->info;
        if (receiver->ac != attack->actor || info.acHit != attack || !info.acHitInfo ||
            !(info.bumperFlags & BUMP_HIT)) {
            continue;
        }
        const auto& point = info.bumper.hitPos;
        const Vec3f hit = { static_cast<f32>(point.x), static_cast<f32>(point.y), static_cast<f32>(point.z) };
        if (AbsorbRutoWaterGuard(play, ruto, attack, info.acHitInfo, receiver, &info, hit)) {
            // The normal companion update treats even a zero-damage AC hit as a stagger.
            receiver->acFlags &= ~AC_HIT;
            return true;
        }
    }
    return false;
}

void CreditThirdCup(u8 caster, u32 paidCopy) {
    if (!paidCopy || Tesseract_TrialRunning()) return;
    auto* cup = TesseractGear::WornThirdCup(caster);
    if (!cup || cup->id != paidCopy) return;
    if (++cup->thirdCupSuccesses == TesseractGear::ThirdCupCastCount) {
        cup->thirdCupSuccesses = 0;
        Tesseract_RestoreMana(caster, TesseractGear::ThirdCupManaRefund);
    }
}

void ResolveRutoWaterGuard(PlayState* play, Fighter& ruto) {
    auto& ward = ruto.spellWard;
    if (!ward.ticks) return;
    if (ruto.burst || Tesseract_TrialRunning()) {
        ward = {};
        return;
    }
    const auto charge = ward.charges[0];
    if (charge.pending && charge.threat && charge.threat->update && charge.contactFrame == play->gameplayFrames) {
        // A different ally can be protected even when Link bounces the same projectile.
        // Let the native projectile handle that bounce before its own update.
        if (!(charge.contact->atFlags & AT_BOUNCED)) {
            if (charge.threat->id == ACTOR_EN_ANUBICE_FIRE) {
                auto& fire = *reinterpret_cast<EnAnubiceFire*>(const_cast<Actor*>(charge.threat));
                fire.unk_15A = 0;
                fire.actor.velocity = {};
            } else {
                // Nuts and Octorok rocks use AT_HIT for their native impact.
                const_cast<Collider*>(charge.contact)->atFlags |= AT_HIT;
            }
        }
        GrantBreakwater(play, ruto, ward, charge);
        Spark(play, charge.hit, ruto.kit->color);
        Tesseract_RecordContribution(TESS_RECRUIT_RUTO, TESS_OUTCOME_SUPPORT);
        CreditThirdCup(TESS_RECRUIT_RUTO, ward.thirdCupCopy);
        if (IsWardTechnique(TESS_RECRUIT_RUTO, ruto.action, ruto.burst)) ProtectedAlly(ruto);
        ward = {};
        return;
    }
    ward.charges[0] = {};
    if (!--ward.ticks) ward = {};
}

bool AbsorbSolarWard(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                     const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& ward = f.solarWard;
    auto& charge = ward.charges[0];
    if (!ward.ticks || f.down || charge.ally != receiver->actor || Tesseract_TrialRunning() ||
        !EquippedArtifact(TESS_RECRUIT_NABOORU, ArtifactEffect::SolarAegis) ||
        LivingAlly(play, TESS_RECRUIT_NABOORU) != &f.actor || LivingAlly(play, charge.id) != charge.ally ||
        (attack->atFlags & AT_BOUNCED) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense) return false;
    const u32 frame = play->gameplayFrames;
    Player* player = GET_PLAYER(play);
    if (charge.id == TESS_RECRUIT_NONE && (receiver != &player->cylinder.base || player->invincibilityTimer ||
        (ward.shieldContact && ward.shieldFrame == frame))) return false;
    if (charge.contact) {
        if (charge.contact != attack || charge.threat != attack->actor || frame - charge.contactFrame > 1) return false;
        charge.contactFrame = frame;
        return true;
    }
    charge.contact = attack;
    charge.threat = attack->actor;
    charge.contactFrame = frame;
    charge.hit = hit;
    charge.pending = true;
    return true;
}

void RestoreReturningChime(u8 wearer, u8 ally) {
    if (EquippedArtifact(wearer, ArtifactEffect::ReturningChime) && Tesseract_UseEncounterArtifact(wearer)) {
        Tesseract_RestoreMana(ally, 3);
    }
}

bool IsNabooruRiposte(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && f.action == TESS_ACTION_L55 &&
           !Tesseract_TrialRunning();
}

bool IsGauntletCounter(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && f.action == TESS_ACTION_L25 &&
           !Tesseract_TrialRunning() && Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_L25);
}

void GiveWardensAnswer(PlayState* play, Fighter& f, u32 copy) {
    if (LiveWardensAnswer(play)) return; // No refresh or second recipient.
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    float nearest = 0.0f;
    Actor* recipient = nullptr;
    u8 fighter = TESS_RECRUIT_NONE;
    const u8 candidates[] = { TESS_RECRUIT_NONE, party[0], party[1], TESS_RECRUIT_NAVI };
    for (u8 id : candidates) {
        if (id == TESS_RECRUIT_NABOORU || id >= TESS_RECRUIT_COUNT) continue;
        TesseractFighterSheet sheet{};
        auto* ally = NearbyWardAlly(play, f, id, sheet);
        if (!ally || ally != LivingAlly(play, id)) continue;
        const float distance = Actor_WorldDistXZToActor(&f.actor, ally);
        if (!recipient || distance < nearest) {
            recipient = ally;
            fighter = id;
            nearest = distance;
        }
    }
    if (!recipient) return;
    wardensAnswer = { { recipient, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::WardensAnswerTicks },
                      &f.actor, copy, play->sceneNum, fighter };
    wardensAnswer.borrowed = BorrowedShieldFor(play, fighter);
    Spark(play, recipient->focus.pos, f.kit->color);
}

u32 WornReplyCopy(bool spell) {
    return spell ? TesseractGear::WornWardensAnswerCopy() : TesseractGear::WornCircleGuardCopy();
}

// Only the automatic reply to this block can earn the ward. An ordinary later Basic cannot.
void ObserveCircleGuardDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || !f->circleReply.released || f->circleReply.attacker != receiver->actor) return;
    auto& reply = f->circleReply;
    if (reply.impactFrame != play->gameplayFrames || f->strikeBearingFrame != reply.impactFrame ||
        f->strikeBearing != StrikeBearing::Melee || !f->recentBlock || f->blockedThreat != reply.attacker ||
        f->target != reply.attacker ||
        (f->action != TESS_ACTION_BASIC && !IsGauntletCounter(*f) && !IsNabooruRiposte(*f)) ||
        f->burst || f->recovery || Tesseract_TrialRunning() || !FieldActive(play) ||
        LivingAlly(play, TESS_RECRUIT_NABOORU) != &f->actor || WornReplyCopy(reply.spell != nullptr) != reply.copy ||
        hit->acHit != &f->attack.base || hit->acHitInfo != &f->attack.info || receiver->ac != &f->actor ||
        f->attack.base.actor != &f->actor || !(f->attack.base.atFlags & AT_TYPE_PLAYER) ||
        (receiver->acFlags & AC_BOUNCED) || (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !Tesseract_FieldCleaveBodyTakesDamage(receiver) || !Tesseract_FieldCanTarget(play, reply.attacker) ||
        (accumulated && !reply.health)) {
        reply = {}; // An unrelated positive contribution makes the same enemy's total ambiguous.
        return;
    }
    reply.health = reply.attacker->colChkInfo.health;
    reply.riposte = IsNabooruRiposte(*f);
}

void FinishCircleGuard(PlayState* play, Actor* target, bool riposte, bool stagger = false) {
    auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || !f->circleReply.health || f->circleReply.attacker != target ||
        f->circleReply.riposte != riposte) return;
    const auto reply = f->circleReply;
    f->circleReply = {};
    if (!FieldActive(play) || Tesseract_TrialRunning() || reply.impactFrame != play->gameplayFrames ||
        f->blockedThreat != target || LivingAlly(play, TESS_RECRUIT_NABOORU) != &f->actor ||
        WornReplyCopy(reply.spell != nullptr) != reply.copy ||
        (stagger ? target->freezeTimer != 5 : target->colChkInfo.health >= reply.health)) return;

    if (reply.spell) {
        GiveWardensAnswer(play, *f, reply.copy);
        return;
    }
    circleGuard = { { &f->actor, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::CircleGuardTicks },
                    reply.copy, play->sceneNum };
    Spark(play, f->actor.focus.pos, f->kit->color);
}

bool IsFocusedMark(const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_NAVI && !f.burst && f.action == TESS_ACTION_L25 && !Tesseract_TrialRunning();
}

bool GuardSweepVulnerable(PlayState* play, Fighter& f, Actor* foe) {
    if (!VisibleInRoom(play, foe) || !CanReach(play, f, foe, f.kit->range) || Tesseract_IsEventTarget(foe) ||
        !foe->colChkInfo.health || foe->freezeTimer || !(foe->bgCheckFlags & BGCHECKFLAG_GROUND) ||
        (foe->flags & ACTOR_FLAG_ATTACHED_TO_ARROW) || foe->colChkInfo.mass == MASS_IMMOVABLE ||
        !ForgeBodyAvailable(foe)) return false;
    // These grounded foes have native body damage and consume collision displacement in their movement.
    return foe->id == ACTOR_EN_TEST || foe->id == ACTOR_EN_WF || foe->id == ACTOR_EN_TITE;
}

bool GuardSweepThreat(PlayState* play, Actor* foe, Actor* ally, bool releasing) {
    if (!ally || Actor_WorldDistXZToActor(foe, ally) > 110.0f ||
        std::fabs(foe->world.pos.y - ally->world.pos.y) > 55.0f) return false;
    if (ally == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer) return false;
    if (foe->id == ACTOR_EN_TEST) {
        const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
        if (stalfos.actionFunc != EnTest_SlashDown || stalfos.skelAnime.curFrame >= (releasing ? 9.0f : 5.0f)) {
            return false;
        }
    } else if (foe->id == ACTOR_EN_WF) {
        const auto& wolfos = *reinterpret_cast<const EnWf*>(foe);
        if (wolfos.action != WOLFOS_ACTION_SLASH || wolfos.skelAnime.curFrame >= (releasing ? 9.0f : 5.0f) ||
            Actor_WorldDistXZToActor(foe, ally) > 65.0f) return false;
    } else {
        return false;
    }
    const s16 facing = Actor_WorldYawTowardActor(foe, ally) - foe->shape.rot.y;
    return std::abs(static_cast<int>(facing)) < 0x3000 && Clear(play, foe->focus.pos, ally->focus.pos);
}

bool GuardSweepPeer(PlayState* play, Fighter& f, Actor* foe, Actor* peer) {
    if (peer == foe || !VisibleInRoom(play, peer) || !CanReach(play, f, peer, f.kit->range) ||
        Actor_WorldDistXZToActor(foe, peer) > GuardSweepGroupRange ||
        std::fabs(foe->world.pos.y - peer->world.pos.y) > 24.0f) return false;
    const s16 angle = Actor_WorldYawTowardActor(&f.actor, peer) - Actor_WorldYawTowardActor(&f.actor, foe);
    return std::abs(static_cast<int>(angle)) < 0x4000 && Clear(play, foe->focus.pos, peer->focus.pos);
}

GuardSweep SelectGuardSweep(PlayState* play, Fighter& f, Actor* foe, bool releasing) {
    if (f.recovery || !GuardSweepVulnerable(play, f, foe)) return {};
    GuardSweep sweep{};
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    for (u8 id : { static_cast<u8>(TESS_RECRUIT_NONE), party[0], party[1] }) {
        if (id == TESS_RECRUIT_BIGGORON || id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = LivingAlly(play, id);
        if (GuardSweepThreat(play, foe, ally, releasing)) {
            sweep.ally = ally;
            sweep.allyId = id;
            break;
        }
    }
    if (!sweep.ally) return {};
    float closest = GuardSweepGroupRange + 1.0f;
    for (Actor* peer = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; peer; peer = peer->next) {
        if (!GuardSweepPeer(play, f, foe, peer) || !GuardSweepVulnerable(play, f, peer)) continue;
        const float distance = Actor_WorldDistXZToActor(foe, peer);
        if (distance < closest) {
            sweep.hits[1].foe = peer;
            closest = distance;
        }
    }
    if (!sweep.hits[1].foe) return {};
    sweep.hits[0].foe = foe;
    return sweep;
}

bool FocusedMarkThreat(PlayState* play, Actor* foe, bool releasing) {
    if (!VisibleInRoom(play, foe) || !(foe->flags & ACTOR_FLAG_HOSTILE) || foe->freezeTimer) return false;
    if (foe->id == ACTOR_EN_ANUBICE) {
        Actor* lead = LivingAlly(play, TESS_RECRUIT_NONE);
        if (!lead || !Casting(foe) || Actor_WorldDistXZToActor(foe, lead) > 280.0f) return false;
        const auto* caster = reinterpret_cast<const EnAnubice*>(foe);
        Vec3f from = caster->fireballPos;
        Vec3f to = lead->world.pos;
        from.y += 15.0f;
        to.y += 25.0f;
        return Clear(play, from, to);
    }
    if (foe->id != ACTOR_EN_TEST) return false;
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    // The ordinary cast windup may finish during the damaging part of the selected slash.
    if (stalfos.actionFunc != EnTest_SlashDown || stalfos.skelAnime.curFrame >= (releasing ? 11.0f : 7.0f)) return false;
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 allies[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    for (u8 id : allies) {
        if (id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = LivingAlly(play, id);
        if (!ally || Actor_WorldDistXZToActor(foe, ally) > 110.0f ||
            std::fabs(foe->world.pos.y - ally->world.pos.y) > 65.0f) continue;
        const s16 yaw = Actor_WorldYawTowardActor(foe, ally) - foe->shape.rot.y;
        if (std::abs(static_cast<int>(yaw)) < 0x3000 && Clear(play, foe->focus.pos, ally->focus.pos)) return true;
    }
    return false;
}

unsigned NaviWeaknesses(const Actor* foe) {
    const bool fire = WeakToElement(foe, DMG_ARROW_FIRE) || WeakToElement(foe, DMG_MAGIC_FIRE);
    const bool ice = WeakToElement(foe, DMG_ARROW_ICE);
    const bool light = WeakToElement(foe, DMG_ARROW_LIGHT) || WeakToElement(foe, DMG_MAGIC_LIGHT);
    return fire + 2 * ice + 4 * light;
}

void RevealSharedTorch(PlayState* play, const Fighter& navi, Actor* enemy) {
    if (Tesseract_TrialRunning() || LivingAlly(play, TESS_RECRUIT_NAVI) != &navi.actor) return;
    const u32 copy = TesseractGear::WornSharedTorchCopy();
    if (!copy) return;
    constexpr u32 elements[] = { DMG_ARROW_FIRE, DMG_MAGIC_FIRE, DMG_ARROW_ICE, DMG_ARROW_LIGHT, DMG_MAGIC_LIGHT };
    u32 weaknesses = 0;
    for (u32 element : elements) {
        if (WeakToElement(enemy, element)) weaknesses |= element;
    }
    if (!weaknesses) return;
    std::erase_if(sharedTorchReveals, [enemy](const SharedTorchReveal& entry) { return entry.enemy == enemy; });
    sharedTorchReveals.push_back({ enemy, &navi.actor, play->gameplayFrames, copy, weaknesses,
                                   play->roomCtx.curRoom.num });
}

struct DawnRelayMark {
    const Actor* target;
    const Actor* marker;
    u32 copy;
    u32 frame;
    s8 room;
    const Collider* attack = nullptr;
    const Actor* attacker = nullptr;
    u32 hitFrame = 0;
    u8 health = 0;
    u8 fighter = TESS_RECRUIT_NONE;
};
std::vector<DawnRelayMark> dawnRelayMarks;

bool LiveDawnRelay(PlayState* play, const DawnRelayMark& mark, u32 copy) {
    return copy && mark.copy == copy && play->roomCtx.curRoom.num == mark.room &&
           play->gameplayFrames - mark.frame < TesseractGear::DawnRelayFrames &&
           LivingAlly(play, TESS_RECRUIT_NAVI) == mark.marker;
}

void RecordDawnRelay(PlayState* play, const Fighter& navi, const Actor* target) {
    const u32 copy = TesseractGear::WornDawnRelayCopy();
    if (!copy || Tesseract_TrialRunning() || !FieldActive(play) ||
        LivingAlly(play, TESS_RECRUIT_NAVI) != &navi.actor || !Tesseract_FieldCanTarget(play, target) ||
        (NaviWeaknesses(target) & 4) == 0) return;
    std::erase_if(dawnRelayMarks, [target](const DawnRelayMark& mark) { return mark.target == target; });
    dawnRelayMarks.push_back({ target, &navi.actor, copy, play->gameplayFrames, play->roomCtx.curRoom.num });
}

void ObserveDawnRelayDamage(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    const auto mark = std::find_if(dawnRelayMarks.begin(), dawnRelayMarks.end(), [receiver](const DawnRelayMark& entry) {
        return entry.target == receiver->actor;
    });
    if (mark == dawnRelayMarks.end()) return;
    const auto* attack = hit->acHit;
    const auto* source = attack ? attack->actor : nullptr;
    if (mark->attack && mark->hitFrame == play->gameplayFrames && mark->attack == attack && mark->attacker == source) return;
    mark->attack = nullptr;
    if (accumulated || !source || !source->update || !hit->acHitInfo || receiver->ac != source ||
        !(attack->atFlags & AT_TYPE_PLAYER) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT || !FieldActive(play) || Tesseract_TrialRunning() ||
        !receiver->actor->colChkInfo.health || !Tesseract_FieldCanTarget(play, receiver->actor) ||
        mark->frame == play->gameplayFrames || !LiveDawnRelay(play, *mark, TesseractGear::WornDawnRelayCopy())) return;
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    if ((flags != DMG_ARROW_LIGHT && flags != DMG_MAGIC_LIGHT) || !WeakToElement(receiver->actor, flags)) return;

    u8 fighter = TESS_RECRUIT_NONE;
    const auto* rauru = active[TESS_RECRUIT_RAURU];
    if (rauru && source == &rauru->actor && attack == &rauru->attack.base && hit->acHitInfo == &rauru->attack.info) {
        fighter = TESS_RECRUIT_RAURU;
    } else if (!Tesseract_HeroOwnsElementalHit(attack, hit->acHitInfo)) {
        return;
    }
    const Actor* attacker = LivingAlly(play, fighter);
    if (!attacker || (fighter != TESS_RECRUIT_NONE && attacker != source)) return;
    mark->attack = attack;
    mark->attacker = source;
    mark->hitFrame = play->gameplayFrames;
    mark->health = receiver->actor->colChkInfo.health;
    mark->fighter = fighter;
}

void FinishDawnRelayDamage(PlayState* play, const Actor* target, u8 healthBefore) {
    const auto mark = std::find_if(dawnRelayMarks.begin(), dawnRelayMarks.end(),
                                   [target](const DawnRelayMark& entry) { return entry.target == target; });
    if (mark == dawnRelayMarks.end() || !mark->attack) return;
    mark->attack = nullptr;
    const auto* attacker = play ? LivingAlly(play, mark->fighter) : nullptr;
    if (!play || !FieldActive(play) || Tesseract_TrialRunning() || !attacker ||
        (mark->fighter != TESS_RECRUIT_NONE && attacker != mark->attacker) ||
        mark->hitFrame != play->gameplayFrames || mark->health != healthBefore || target->colChkInfo.health >= healthBefore ||
        !LiveDawnRelay(play, *mark, TesseractGear::WornDawnRelayCopy())) return;
    auto& power = gSaveContext.ship.tesseract.fighters[TESS_RECRUIT_NAVI].power;
    power = static_cast<u8>(std::min(100, power + TesseractGear::DawnRelayPowerShare));
    dawnRelayMarks.erase(mark);
}

struct MarkedFocusReveal {
    const Actor* target;
    const Actor* provider;
    u32 frame;
    u32 copy;
    unsigned weaknesses;
    s8 room;
    u8 fighter;
};
struct MarkedFocusCast {
    const Actor* source;
    u32 frame;
    u32 copy;
    s8 room;
    s16 magicTarget;
};
struct MarkedFocusHit {
    const Actor* target;
    const Actor* source;
    u32 frame;
    u32 castFrame;
    u8 fighter;
    u8 health;
};
std::vector<MarkedFocusReveal> markedFocusReveals;
std::vector<MarkedFocusHit> markedFocusHits;
std::array<MarkedFocusCast, TESS_RECRUIT_RAURU + 1> markedFocusCasts;

bool LiveMarkedFocusReveal(PlayState* play, const MarkedFocusReveal& mark) {
    if (play->roomCtx.curRoom.num != mark.room ||
        play->gameplayFrames - mark.frame >= TesseractGear::MarkedFocusRevealFrames ||
        LivingAlly(play, mark.fighter) != mark.provider || !Tesseract_FieldCanTarget(play, mark.target)) return false;
    if (!mark.copy) return true;
    for (const u8 slot : { TESS_ACCESSORY_ONE, TESS_ACCESSORY_TWO }) {
        const auto* item = TesseractGear::Worn(mark.fighter, slot);
        if (item && item->id == mark.copy) return true;
    }
    return false;
}

void RecordMarkedFocusReveal(PlayState* play, const Fighter& provider, const Actor* foe, u32 copy = 0) {
    if (gSaveContext.ship.tesseract.rulesVersion < TesseractGear::MarkedFocusRules ||
        Tesseract_TrialRunning() || !Tesseract_FieldCanTarget(play, foe) ||
        LivingAlly(play, provider.kit->id) != &provider.actor) return;
    const unsigned weaknesses = NaviWeaknesses(foe);
    if (!weaknesses) return;
    std::erase_if(markedFocusReveals, [play, foe, &provider](const MarkedFocusReveal& mark) {
        return mark.target == foe && mark.provider == &provider.actor && mark.frame == play->gameplayFrames;
    });
    markedFocusReveals.push_back({ foe, &provider.actor, play->gameplayFrames, copy, weaknesses,
                                   play->roomCtx.curRoom.num, provider.kit->id });
}

bool MarkedFocusFindsWeakness(PlayState* play, Actor* target, u32 flags) {
    if (!WeakToElement(target, flags)) return false;
    // The authored Marked tag expressly tells the player about Fire and Navi's Light magic.
    if (flags == DMG_MAGIC_FIRE && Tesseract_CreatureAffix(target) == TESS_CREATURE_MARKED) return true;
    const unsigned weakness = flags == DMG_MAGIC_FIRE ? 1 : 4;
    return std::any_of(markedFocusReveals.begin(), markedFocusReveals.end(), [&](const MarkedFocusReveal& mark) {
        return mark.target == target && (mark.weaknesses & weakness) && mark.frame != play->gameplayFrames &&
               LiveMarkedFocusReveal(play, mark);
    });
}

bool MarkedFocusField(PlayState* play) {
    return play && play == gPlayState && gSaveContext.ship.tesseractEnabled &&
           gSaveContext.ship.tesseract.rulesVersion >= TesseractGear::MarkedFocusRules && !play->roomCtx.status && !play->pauseCtx.state && !play->transitionMode &&
           !play->transitionTrigger && !Tesseract_TrialRunning();
}

bool LiveMarkedFocusCast(PlayState* play, u8 fighter, const MarkedFocusCast& cast) {
    return cast.source && cast.copy && play->roomCtx.curRoom.num == cast.room &&
           play->gameplayFrames - cast.frame <= 100 && TesseractGear::WornMarkedFocusCopy(fighter) == cast.copy &&
           LivingAlly(play, fighter) && (fighter == TESS_RECRUIT_NONE || LivingAlly(play, fighter) == cast.source);
}

bool MarkedFocusMagicPaid(const MarkedFocusCast& cast) {
    return gSaveContext.magicState == MAGIC_STATE_METER_FLASH_1 && gSaveContext.magicTarget == cast.magicTarget &&
           gSaveContext.magic == cast.magicTarget;
}

constexpr u32 GuardbrandMarkUpdates = 100;
constexpr u32 GuardbrandStaggerUpdates = 4;

struct GuardbrandContact {
    const Actor* target;
    u32 frame;
    u32 copy;
    u8 health;
    bool landed;
};
GuardbrandContact guardbrandCounter{};

struct GuardbrandCast {
    const Actor* source;
    u8 action;
    s16 magicTarget;
};
struct GuardbrandMark {
    const Actor* wearer;
    const Actor* target;
    u32 frame;
    u32 copy;
    s16 scene;
    s8 room;
    std::array<GuardbrandCast, TESS_RECRUIT_COUNT> casts;
    GuardbrandContact spell;
} guardbrand{};

bool LiveGuardbrand(PlayState* play) {
    return guardbrand.target && play && play == gPlayState && !Tesseract_TrialRunning() &&
           !play->roomCtx.status && !play->transitionTrigger && !play->transitionMode &&
           play->sceneNum == guardbrand.scene && play->roomCtx.curRoom.num == guardbrand.room &&
           play->gameplayFrames - guardbrand.frame < GuardbrandMarkUpdates &&
           LivingAlly(play, TESS_RECRUIT_NABOORU) == guardbrand.wearer &&
           TesseractGear::WornGuardbrandCopy() == guardbrand.copy &&
           guardbrand.target->update && guardbrand.target->colChkInfo.health;
}

void RecordGuardbrandCompanionCast(PlayState* play, const Fighter& fighter, u16 paidMana) {
    if (!guardbrand.target) return;
    const u8 id = fighter.kit->id;
    auto& cast = guardbrand.casts[id];
    cast = {};
    const bool light = id == TESS_RECRUIT_RAURU &&
                       (fighter.action == TESS_ACTION_PERSONAL || fighter.action == TESS_ACTION_L55);
    const bool water = id == TESS_RECRUIT_RUTO && IsRutoWaterAttack(fighter.action);
    if (paidMana && !fighter.burst && (light || water) && LiveGuardbrand(play)) {
        cast = { &fighter.actor, fighter.action, 0 };
    }
}


bool LiveShieldRelay(PlayState* play, u8 id, const ShieldRelayGrant& grant) {
    return grant.copy && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->gameplayFrames - grant.frame <= TesseractGear::ShieldRelayTicks &&
           play->sceneNum == grant.scene && play->roomCtx.curRoom.num == grant.room &&
           gSaveContext.ship.tesseract.cycle == grant.cycle && gSaveContext.fileNum == grant.file &&
           LivingAlly(play, id) == grant.recipient &&
           LivingAlly(play, TESS_RECRUIT_NABOORU) == grant.wearer &&
           TesseractGear::WornShieldRelayCopy() == grant.copy;
}

void CommitShieldRelayBlock(PlayState* play, const Fighter& f, const AllyWard::Charge& charge) {
    if (!charge.shieldRelay || !f.shieldStance.shieldRelayCopy ||
        !FieldActive(play) || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_NABOORU) != &f.actor ||
        charge.id >= TESS_RECRUIT_COUNT || charge.ally == &f.actor ||
        LivingAlly(play, charge.id) != charge.ally) return;
    const u32 copy = TesseractGear::WornShieldRelayCopy();
    if (copy != f.shieldStance.shieldRelayCopy) return;

    auto& grant = shieldRelayGrants[charge.id];
    if (LiveShieldRelay(play, charge.id, grant)) return;
    grant = { &f.actor, charge.ally, copy, play->gameplayFrames, gSaveContext.ship.tesseract.cycle,
              gSaveContext.fileNum, play->sceneNum, play->roomCtx.curRoom.num };
    Spark(play, charge.ally->focus.pos, f.kit->color);
}

bool GuardbrandBodyContact(PlayState* play, const Collider& receiver, const ColliderInfo& hit) {
    return hit.acHit && hit.acHitInfo && hit.acHit->actor == receiver.ac && (hit.acHit->atFlags & AT_TYPE_PLAYER) &&
           !(hit.acHit->atFlags & AT_BOUNCED) &&
           (receiver.acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
           (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
           Tesseract_FieldCanTarget(play, receiver.actor) && receiver.actor->colChkInfo.health;
}


void ObserveShieldRelayHit(PlayState* play, const Collider& receiver, const ColliderInfo& hit, u8 accumulated) {
    Actor* target = receiver.actor;
    if (accumulated) {
        std::erase_if(shieldRelayHits, [target](const ShieldRelayHit& prior) { return prior.target == target; });
        return;
    }
    if (!(receiver.acFlags & AC_HIT) || !hit.acHit || !hit.acHitInfo ||
        (hit.acHit->atFlags & AT_BOUNCED) || !GuardbrandBodyContact(play, receiver, hit)) return;
    const auto* owner = Tesseract_PartyHitOwner(play, &hit);
    if (!owner) return;
    const u8 field = Tesseract_FieldFighterId(owner);
    if (field < TESS_RECRUIT_COUNT &&
        (hit.acHit != &active[field]->attack.base || hit.acHitInfo != &active[field]->attack.info)) return;

    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        const auto& grant = shieldRelayGrants[id];
        if (grant.recipient != owner || play->gameplayFrames == grant.frame || !LiveShieldRelay(play, id, grant)) continue;
        shieldRelayHits.push_back({ target, play->gameplayFrames, grant.frame, grant.copy, id,
                                    target->colChkInfo.health });
        return;
    }
}

void FinishShieldRelayHit(PlayState* play, Actor* target) {
    const auto hit = std::find_if(shieldRelayHits.begin(), shieldRelayHits.end(),
                                  [target](const ShieldRelayHit& pending) { return pending.target == target; });
    if (hit == shieldRelayHits.end()) return;
    const auto pending = *hit;
    shieldRelayHits.erase(hit);
    auto& grant = shieldRelayGrants[pending.id];
    if (!play || pending.frame != play->gameplayFrames || pending.grantFrame != grant.frame ||
        pending.copy != grant.copy || !LiveShieldRelay(play, pending.id, grant) ||
        target->colChkInfo.health >= pending.health) return;

    grant = {};
    if (!target->colChkInfo.health || !Tesseract_FieldCanTarget(play, target)) return;
    const u32 ticks = std::max<u32>(1, target->freezeTimer) + TesseractGear::ShieldRelayStaggerTicks;
    target->freezeTimer = std::min<u32>(ticks, std::numeric_limits<u16>::max());
}

void ObserveGuardbrand(PlayState* play, const Collider& receiver, const ColliderInfo& hit, u8 accumulated) {
    const Actor* target = receiver.actor;
    if (accumulated) {
        if (guardbrandCounter.target == target) guardbrandCounter = {};
        if (guardbrand.spell.target == target) guardbrand.spell = {};
        return;
    }
    const auto* nabooru = active[TESS_RECRUIT_NABOORU];
    if (target != guardbrand.target && (!nabooru || hit.acHit != &nabooru->attack.base)) return;
    const u32 copy = TesseractGear::WornGuardbrandCopy();
    if (!copy || play->pauseCtx.state || !GuardbrandBodyContact(play, receiver, hit)) return;

    const Actor* source = hit.acHit->actor;
    if (nabooru && source == &nabooru->actor && IsNabooruRiposte(*nabooru) && nabooru->credited &&
        !nabooru->recovery && FieldActive(play) &&
        LivingAlly(play, TESS_RECRUIT_NABOORU) == source && nabooru->target == target &&
        nabooru->blockedThreat == target && hit.acHit == &nabooru->attack.base &&
        hit.acHitInfo == &nabooru->attack.info && nabooru->attack.info.atHit == &receiver &&
        nabooru->attack.info.atHitInfo == &hit && Tesseract_FieldCleaveBodyTakesDamage(&receiver)) {
        guardbrandCounter = { target, play->gameplayFrames, copy, target->colChkInfo.health, false };
        return;
    }

    if (target != guardbrand.target || !LiveGuardbrand(play) || !source || !source->update) return;
    const bool fire = source->id == ACTOR_MAGIC_FIRE;
    const u8 id = fire ? TESS_RECRUIT_NONE : Tesseract_FieldFighterId(source);
    if (id != TESS_RECRUIT_RAURU && id != TESS_RECRUIT_RUTO && !fire) return;
    const auto& cast = guardbrand.casts[id];
    if (cast.source != source || !LivingAlly(play, id)) return;
    if (fire) {
        const auto& spell = *reinterpret_cast<const MagicFire*>(source);
        if (hit.acHit != &spell.collider.base || hit.acHitInfo != &spell.collider.info ||
            hit.acHitInfo->toucher.dmgFlags != DMG_MAGIC_FIRE || gSaveContext.magicState != MAGIC_STATE_METER_FLASH_1 ||
            gSaveContext.magicTarget != cast.magicTarget || gSaveContext.magic != cast.magicTarget) return;
    } else {
        const auto* fighter = active[id];
        if (!fighter || LivingAlly(play, id) != source || fighter->burst || fighter->recovery ||
            fighter->action != cast.action || fighter->strikeBearingFrame != play->gameplayFrames ||
            hit.acHit != &fighter->attack.base || hit.acHitInfo != &fighter->attack.info || !FieldActive(play)) return;
        const u32 flags = hit.acHitInfo->toucher.dmgFlags;
        if (flags != (id == TESS_RECRUIT_RAURU ? DMG_ARROW_LIGHT : DMG_ARROW_NORMAL)) return;
    }
    guardbrand.spell = { target, play->gameplayFrames, copy, target->colChkInfo.health, false };
}

void FinishGuardbrandSpell(PlayState* play, Actor* target) {
    if (guardbrand.spell.target != target) return;
    const auto spell = guardbrand.spell;
    guardbrand.spell = {};
    if (!spell.landed || !LiveGuardbrand(play) || spell.copy != guardbrand.copy ||
        play->gameplayFrames != spell.frame ||
        target->colChkInfo.health >= spell.health) return;

    guardbrand = {};
    // Actor_UpdateAll decrements before checking whether to resume the enemy update.
    const u32 ticks = std::max<u32>(1, target->freezeTimer) + GuardbrandStaggerUpdates;
    target->freezeTimer = std::min<u32>(ticks, std::numeric_limits<u16>::max());
}

const char* NaviInspection(const Actor* foe) {
    if (!foe->colChkInfo.damageTable) return "No weakness data.";
    constexpr const char* lines[] = {
        "No clear elemental weakness.", "Weak to fire!", "Weak to ice!", "Weak to fire and ice!",
        "Weak to light!", "Weak to fire and light!", "Weak to ice and light!", "Weak to fire, ice and light!",
    };
    return lines[NaviWeaknesses(foe)];
}

struct FaintlightReveal {
    Actor* target;
    const Actor* caster;
    u32 frame;
    u32 copy;
    s8 room;
};
constexpr char FaintlightTag[] = "TesseractFaintlight";
std::vector<FaintlightReveal> faintlightReveals;

void RefreshFaintlightTags() {
    NameTag_RemoveAllByTag(FaintlightTag);
    for (const auto& reveal : faintlightReveals) {
        NameTag_RegisterForActorWithOptions(reveal.target, NaviInspection(reveal.target),
                                            { FaintlightTag, 24, { 255, 226, 156, 255 }, false, true });
    }
}

void RevealDispelWeakness(PlayState* play, const Fighter& caster, Actor* target) {
    const u32 copy = TesseractGear::WornFaintlightCopy();
    if (!copy || !FieldActive(play) || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_RAURU) != &caster.actor || !NaviWeaknesses(target)) return;

    std::erase_if(faintlightReveals, [target](const FaintlightReveal& reveal) { return reveal.target == target; });
    faintlightReveals.push_back({ target, &caster.actor, play->gameplayFrames, copy, play->roomCtx.curRoom.num });
    RefreshFaintlightTags();
    RecordMarkedFocusReveal(play, caster, target, copy);
}

// A paid Burst can wind up over an older guard. Only Fire installs the new Sun Mirror.
bool LiveKeptVow(PlayState* play, const Fighter& f) {
    return f.keptVow.copy && !Tesseract_TrialRunning() && LivingAlly(play, TESS_RECRUIT_NABOORU) == &f.actor &&
           TesseractGear::WornKeptVowCopy() == f.keptVow.copy;
}

void UpdateKeptVow(PlayState* play, Fighter& f) {
    auto& vow = f.keptVow;
    if (!vow.copy) return;
    if (!LiveKeptVow(play, f)) {
        vow = {};
    } else if (vow.contact) {
        // The collision pass and any deferred fireball return have now finished.
        if (vow.frame != play->gameplayFrames || f.guarding || f.recentBlock != 18) {
            vow = {};
            return;
        }
        vow.contact = nullptr;
        vow.installed = false;
        vow.ticks = TesseractGear::KeptVowActiveTicks;
    } else if (vow.ticks) {
        if (--vow.ticks == 0) vow = {};
    } else if (vow.installed ? !f.guarding : !f.burst || !f.windup) {
        vow = {};
    }
}

// These actions take the ordinary guard windup. Recent-block attacks and the
// separate immediate techniques must wait for their own normal admission.
int KeptVowRecovery(const Fighter& f, u8 action) {
    if (!f.keptVow.ticks || f.recentBlock || f.kit->id != TESS_RECRUIT_NABOORU) return 0;
    switch (action) {
        case TESS_ACTION_SIGNATURE:
        case TESS_ACTION_L10:
        case TESS_ACTION_L25:
        case TESS_ACTION_PERSONAL:
        case TESS_ACTION_MASTERY: return TesseractGear::KeptVowRecoveryTicks;
        default: return 0;
    }
}

bool InterruptibleCast(Actor* foe) {
    return foe && (Casting(foe) || Tesseract_WolfosInterruptibleCast(foe));
}

bool RangedThreat(Actor* foe) {
    return InterruptibleCast(foe) || Tesseract_CreatureCastWindingUp(foe) ||
           foe->id == ACTOR_EN_OKUTA || foe->id == ACTOR_EN_DEKUNUTS || foe->id == ACTOR_EN_ANUBICE;
}

bool CanStartFieldBurst(PlayState* play, Fighter& f, Actor* foe, ShadowPassRoute& route);
void StartFieldBurst(PlayState* play, Fighter& f, Actor* foe);

struct RescueLine {
    Actor* ally = nullptr;
    u8 id = TESS_RECRUIT_NONE;
    Vec3f landing{};
};

RescueLine PlanRescueLine(PlayState* play, Actor* foe);

struct FeintApproach {
    Actor* foe{};
    Vec3f landing{};
    bool move{};
};

constexpr int FeintApproachWindow = 40;
constexpr int FeintFallbackWindow = 20;
bool PlanFeintApproach(PlayState* play, Fighter& f, Actor* foe, FeintApproach& approach);

Actor* Choose(PlayState* play, Fighter& f, u8& action, u8& remedyRecipient, const char*& warningText,
              bool* focusedMarkLocked = nullptr, bool allowInspect = true, bool* interruptOrder = nullptr,
              FeintApproach* approach = nullptr) {
    auto& campaign = gSaveContext.ship.tesseract;
    const int id = f.kit->id;
    f.recruitSlowOrder = f.recruitRevealOrder = false;
    if (Tesseract_TrialRunning()) {
        Actor* target = Tesseract_TrialTarget(play, id, action);
        return CanReach(play, f, target, 450) ? target : nullptr;
    }
    Actor* lock = GET_PLAYER(play)->focusActor;
    Actor* inspectionTarget = nullptr;
    for (int row = 0; row < TESS_TACTIC_ROWS; ++row) {
        const u8 tactic = campaign.tactics[id][row];
        const u8 selector = campaign.tacticTargets[id][row];
        action = campaign.tacticActions[id][row];
        const bool warning = id == TESS_RECRUIT_NAVI &&
                             (action == TESS_ACTION_L10 || action == TESS_ACTION_L55 || action == TESS_ACTION_MASTERY);
        // A ready warning can take precedence over an earlier Inspect Weakness row.
        if (inspectionTarget && !warning) continue;
        const bool mastery = action == TESS_ACTION_MASTERY && id != TESS_RECRUIT_NAVI;
        const bool revive = Tesseract_IsReviveOrder(id, tactic, selector, action);
        if (revive || Tesseract_IsRedPotionOrder(id, tactic, selector, action)) {
            if (f.cooldown || f.signatureCooldown || !CombatNearby(play, f, revive)) continue;
            if (revive) {
                TesseractFighterSheet caster{};
                if (!Tesseract_CanUseTechnique(id, action) || !Tesseract_GetFighterSheet(id, &caster) ||
                    caster.currentMana < TesseractReviveManaCost) continue;
            } else if (!PouchReady(play)) {
                continue;
            }
            Actor* selected = nullptr;
            float lowestRatio = 1.0f;
            for (u8 recipient = 0; recipient < TESS_RECRUIT_COUNT; ++recipient) {
                TesseractFighterSheet sheet{};
                if (Actor* ally = RecoveryAlly(play, f, recipient, revive, sheet)) {
                    const float ratio = static_cast<float>(sheet.currentHp) / sheet.hp;
                    if (ratio < lowestRatio) {
                        selected = ally;
                        lowestRatio = ratio;
                        remedyRecipient = recipient;
                    }
                }
            }
            if (selected) return selected;
            continue;
        }
        // Choose is also called to preview a riposte. It must never commit or consume Power.
        if (Tesseract_IsBurstAction(action)) {
            if (tactic == TESS_TACTIC_OFF || f.cooldown || f.recovery || !Tesseract_FullPower(id) ||
                !Tesseract_CanUseTactic(id, tactic) ||
                Tesseract_TacticActionConflict(id, tactic, action)) continue;
            Actor* best = nullptr;
            float distance = 0;
            auto consider = [&](Actor* foe) {
                if ((selector == TESS_TARGET_LINK && foe != lock) ||
                    !Tesseract_FieldTacticMatches(play, foe, tactic, GambitDamage(play, f, foe, action)) ||
                    !Tesseract_BurstGambitMatches(foe, action)) return;
                ShadowPassRoute route{};
                if (!CanStartFieldBurst(play, f, foe, route)) return;
                float d = Actor_WorldDistXZToActor(&f.actor, foe);
                if (!best || d < distance) {
                    best = foe;
                    distance = d;
                }
            };
            for (const auto category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
                for (Actor* foe = play->actorCtx.actorLists[category].head; foe; foe = foe->next) consider(foe);
            }
            if (Tesseract_IsEventTarget(lock)) consider(lock);
            if (Actor* event = Tesseract_FindEventTarget(play, &f.actor); event && event != lock) consider(event);
            if (best) return best;
            continue;
        }
        const bool focusedMark = id == TESS_RECRUIT_NAVI && action == TESS_ACTION_L25;
        const bool inspect = id == TESS_RECRUIT_NAVI && action == TESS_ACTION_L40;
        const bool replacesInspection = warning && f.inspectionRecovery;
        if (inspect && !allowInspect) continue;
        const bool allyWard = IsNaviAllyWard(id, action);
        const bool spellWard = IsRauruWard(id, action);
        const bool waterAttack = id == TESS_RECRUIT_RUTO && IsRutoWaterAttack(action);
        const bool impaTechnique = id == TESS_RECRUIT_IMPA && IsImpaTechnique(action);
        const bool sheikTechnique = id == TESS_RECRUIT_SHEIK && IsSheikTechnique(action);
        const bool feintFollowup = sheikTechnique && IsSheikFeintFollowup(action);
        const bool biggoron = id == TESS_RECRUIT_BIGGORON;
        const bool biggoronReaction = biggoron && BiggoronReaction(action);
        const bool counterpart = id == TESS_RECRUIT_COUNTERPART && CounterpartTechnique(action);
        const bool counterpartFollowup = counterpart && CounterpartGuardFollowup(action);
        const bool mirrorReturn = id == TESS_RECRUIT_NABOORU && IsMirrorReturn(action);
        const bool riposte = id == TESS_RECRUIT_NABOORU && action == TESS_ACTION_L55;
        const bool shieldStance = id == TESS_RECRUIT_NABOORU && action == TESS_ACTION_L70;
        if (tactic == TESS_TACTIC_OFF || !Tesseract_CanUseTactic(id, tactic) ||
            selector >= TESS_TARGET_WOUNDED || !Tesseract_CanUseTechnique(id, action) ||
            (action != TESS_ACTION_BASIC && !riposte && !feintFollowup && !biggoronReaction &&
              !counterpartFollowup && f.signatureCooldown > KeptVowRecovery(f, action) && !replacesInspection) ||
            ((warning || inspect || allyWard || spellWard || impaTechnique || mirrorReturn || shieldStance ||
              (sheikTechnique && !feintFollowup)) && f.cooldown && !replacesInspection) ||
            (tactic == TESS_TACTIC_ELEMENTAL_WEAKNESS &&
             (warning || allyWard || spellWard || mirrorReturn || shieldStance ||
              (sheikTechnique && action == TESS_ACTION_L70) || IsWardTechnique(id, action, false)))) {
            continue;
        }
        if (mastery && !ExpansionRecruit(id)) action = TESS_ACTION_SIGNATURE;
        const auto aidKind = FieldAid(id, action, false);
        const bool recruitSupport = aidKind != RecruitAidKind::None;
        const bool needsSlow = tactic == TESS_TACTIC_ALLY_SLOWED;
        const bool checksSlowAtRelease = aidKind == RecruitAidKind::Rally || aidKind == RecruitAidKind::Dispatch;
        const bool needsConceal = tactic == TESS_TACTIC_CONCEALED;
        if (needsSlow && !checksSlowAtRelease && !FindRecruitAid(play, f, true).ally) continue;
        if (needsConceal && !RecruitReveal(id, action)) continue;
        if (recruitSupport && !ReadyRecruitAid(play, f, action, lock)) continue;
        const bool rallyRetreat = id == TESS_RECRUIT_MALON && action == TESS_ACTION_L25;
        const bool setLantern = id == TESS_RECRUIT_DAMPE && action == TESS_ACTION_L25;
        if (ManaCost(id, action)) {
            TesseractFighterSheet sheet{};
            if (!Tesseract_GetFighterSheet(id, &sheet) || sheet.currentMana < ManaCost(id, action)) {
                continue;
            }
        }
        if (allyWard && (f.naviWard.ticks || !SelectNaviWard(play, f, action).ticks)) continue;
        if (spellWard && (f.spellWard.ticks || !SelectRauruWard(play, f, action).ticks)) continue;
        if (((mirrorReturn || riposte || shieldStance) && f.recovery) || (riposte && !f.heavyBlock) ||
            (shieldStance && !SelectShieldStance(play, f).ticks)) continue;
        Actor* best = nullptr;
        float bestDist = 451;
        FeintApproach flank{};
        const float advance = warning && Tesseract_CanUseTechnique(id, TESS_ACTION_MASTERY) ? 3.0f : 0.0f;
        const bool requiresLock = selector == TESS_TARGET_LINK || tactic == TESS_TACTIC_FOCUS ||
                                  (counterpart && action == TESS_ACTION_L70);
        auto consider = [&](Actor* foe) {
            if (requiresLock && foe != lock) {
                return;
            }
            if (needsConceal && !ConcealedPoe(foe)) return;
            if (rallyRetreat && !RallyRetreat(play, f, *foe)) return;
            if (setLantern && !CanBait(f, foe)) return;
            if (ExpansionRecruit(id) && !recruitSupport) {
                if (action == TESS_ACTION_L10 && !WindingUp(foe) && !GraveStrikeLanternBonus(play, f, foe)) return;
                if (action == TESS_ACTION_L25 && !rallyRetreat && !setLantern &&
                    (WindingUp(foe) || GuardUp(foe))) return;
                if (action == TESS_ACTION_L40 &&
                    (foe != lock && !ConcealedPoe(foe))) return;
                if (id == TESS_RECRUIT_DAMPE && action == TESS_ACTION_L70 &&
                    (foe != f.lanternTarget || f.lanternPending)) return;
            }
            if (warning && ((foe->id != ACTOR_EN_TEST && foe->id != ACTOR_EN_ANUBICE) ||
                            !foe->draw || !foe->isDrawn)) {
                return;
            }
            if (allyWard && !VisibleInRoom(play, foe)) return;
            if (inspect && (!VisibleInRoom(play, foe) || !(foe->flags & ACTOR_FLAG_HOSTILE))) return;
            if (riposte && (foe != f.heavyBlock || !VisibleInRoom(play, foe) ||
                            !CanReach(play, f, foe, f.kit->range))) return;
            if (shieldStance && (!VisibleInRoom(play, foe) || !CanReach(play, f, foe, ShieldStanceRange))) return;
            Vec3f first{}, second{};
            const bool reachable = mirrorReturn ? IncomingMirrorFire(play, f, foe) != nullptr :
                                   impaTechnique ? ImpaTechniqueReady(play, f, foe, action, first, second,
                                                                       ThrustCounterWindup + 2) :
                                   sheikTechnique ? SheikTechniqueTarget(play, f, foe, action) :
                                   waterAttack ? RutoWaterTarget(play, f, foe) :
                                   biggoron ? BiggoronOrderTarget(play, f, foe, action) :
                                   counterpart ? CounterpartOrderTarget(play, f, foe, action, false, true) :
                                   CanReachRecruitAction(play, f, foe, warning || focusedMark || inspect || allyWard ||
                                                                          spellWard ? f.kit->range : 450, action);
            if (focusedMark && (!reachable || !FocusedMarkThreat(play, foe, false))) return;
            if (id == TESS_RECRUIT_RUTO && action == TESS_ACTION_L10 &&
                (!reachable || !PlanRescueLine(play, foe).ally)) return;
            const bool thrustInterrupt = impaTechnique && action == TESS_ACTION_L70 &&
                                         (tactic == TESS_TACTIC_INTERRUPT || tactic == TESS_TACTIC_ATTACK);
            const bool cleaveGuard = biggoron && action == TESS_ACTION_L40 && tactic == TESS_TACTIC_GUARD_UP;
            const bool inspectWeakness = inspect && tactic == TESS_TACTIC_ELEMENTAL_WEAKNESS;
            // A real release on this row takes precedence over getting into position for a later slash.
            if (!reachable && approach && !best && IsWoundedFeint(id, action) &&
                (needsSlow || Tesseract_FieldTacticMatches(play, foe, tactic, GambitDamage(play, f, foe, action))) &&
                (!flank.foe || Actor_WorldDistXZToActor(&f.actor, foe) < Actor_WorldDistXZToActor(&f.actor, flank.foe))) {
                PlanFeintApproach(play, f, foe, flank);
            }
            if (!reachable || (!thrustInterrupt && !cleaveGuard &&
                               !(needsSlow || needsConceal || (inspectWeakness ? NaviWeaknesses(foe) != 0 :
                                 Tesseract_FieldTacticMatches(play, foe, tactic, GambitDamage(play, f, foe, action)))))) {
                return;
            }
            if (sheikTechnique && action == TESS_ACTION_L100 && !SecondNeedleTarget(play, f, foe)) return;
            if (id == TESS_RECRUIT_RAURU) {
                if (spellWard && !RauruWardThreat(play, foe, action)) return;
                if ((IsDispelShot(action) || action == TESS_ACTION_L100) && !FreshMagicGuard(foe)) return;
                if (action == TESS_ACTION_L55 && !CanFollowDispel(play, f, foe)) return;
            }
            if (mastery && ((id == TESS_RECRUIT_RAURU && !FreshMagicGuard(foe)) ||
                            (id == TESS_RECRUIT_SHEIK && !CanBait(f, foe)) ||
                            (id == TESS_RECRUIT_COUNTERPART && !WindingUp(foe)))) {
                return;
            }
            const char* line = nullptr;
            if (warning) {
                if (foe->freezeTimer || !(foe->flags & ACTOR_FLAG_HOSTILE) || foe->xzDistToPlayer > f.kit->range ||
                    !WindingUp(foe) || std::find(warnedWindups.begin(), warnedWindups.end(), foe) != warnedWindups.end()) {
                    return;
                }
                const bool heavy = action == TESS_ACTION_L55;
                if (foe->id == ACTOR_EN_TEST) {
                    const auto* stalfos = reinterpret_cast<const EnTest*>(foe);
                    const float cueFrame = heavy ? 5.0f : 3.0f;
                    if (stalfos->skelAnime.curFrame >= cueFrame - advance && foe->xzDistToPlayer <= 115.0f &&
                        std::fabs(foe->yDistToPlayer) <= 65.0f && Actor_IsFacingPlayer(foe, 0x3000)) {
                        line = heavy ? "Heavy slash!" : "Watch its sword!";
                    }
                } else if (foe->id == ACTOR_EN_ANUBICE && !heavy) {
                    const auto* anubis = reinterpret_cast<const EnAnubice*>(foe);
                    if (anubis->skelAnime.curFrame >= 5.0f - advance) line = "Fireball incoming!";
                }
                if (!line) return;
            }
            float dist = Actor_WorldDistXZToActor(&f.actor, foe) - (foe == f.lastTarget ? 15.0f : 0.0f);
            if (id == TESS_RECRUIT_ARCHERY_ATTENDANT && RangedThreat(foe)) dist -= 460.0f;
            if (id == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT &&
                (Tesseract_HeroBrokeGuard(play, foe) || Tesseract_DaruniaOpenedGuard(foe))) dist -= 460.0f;
            if (dist < bestDist) {
                best = foe;
                bestDist = dist;
                warningText = line;
            }
        };
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) consider(foe);
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_BOSS].head; foe; foe = foe->next) {
            if (Tesseract_FieldCanTarget(play, foe)) consider(foe);
        }
        Actor* event = Tesseract_FindEventTarget(play, &f.actor);
        if (event && event->category != ACTORCAT_ENEMY) consider(event);
        if (best) {
            if (!inspect) {
                f.recruitSlowOrder = needsSlow && !checksSlowAtRelease;
                f.recruitRevealOrder = needsConceal;
                if (focusedMarkLocked) *focusedMarkLocked = focusedMark && requiresLock;
                if (interruptOrder && id == TESS_RECRUIT_SHEIK) {
                    *interruptOrder = tactic == TESS_TACTIC_CASTING || tactic == TESS_TACTIC_INTERRUPT;
                }
                return best;
            }
            if (best != f.lastInspected) inspectionTarget = best;
        } else if (flank.foe) {
            *approach = flank;
            return flank.foe;
        }
    }
    if (inspectionTarget) {
        action = TESS_ACTION_L40;
        warningText = NaviInspection(inspectionTarget);
    }
    return inspectionTarget;
}

bool HazardousFloor(PlayState* play, CollisionPoly* poly, s32 bg) {
    u32 type = SurfaceType_GetFloorType(&play->colCtx, poly, bg);
    return type == FLOOR_TYPE_2 || type == FLOOR_TYPE_3 || type == FLOOR_TYPE_9;
}

bool PlanStep(PlayState* play, Actor& actor, Vec3f goal, float speed, Vec3f& landing, bool hover = false,
              bool* crossedStrip = nullptr, int slowResistance = 0, bool requireFloor = false) {
    Vec3f from = actor.world.pos;
    float distance = Math_Vec3f_DistXZ(&from, &goal);
    if (distance < 5) {
        return false;
    }
    const float terrainSpeed = Tesseract_CreatureTerrainSpeed(play, &actor);
    const float pace = terrainSpeed + std::max(0.0f, 1.0f - terrainSpeed) * (slowResistance * 0.01f);
    const float ratio = std::min(1.0f, speed * pace / distance);
    Vec3f next{ from.x + (goal.x-from.x)*ratio, from.y + 19, from.z + (goal.z-from.z)*ratio };
    from.y += 19;
    if (!Clear(play, from, next)) {
        return false;
    }
    CollisionPoly* poly;
    s32 bg;
    float floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &next);
    const Vec3f ground{ next.x, floor, next.z };
    // Floor3 also reports upward-facing walls. A small step can climb one a little at a time.
    if (!poly || (requireFloor && poly->normal.y <= COLPOLY_SNORMAL(0.5f)) ||
        std::fabs(floor-actor.world.pos.y) > 21.0f ||
        (HazardousFloor(play, poly, bg) && !Tesseract_MoltenFoothold(play, actor, ground, poly, bg)) ||
        Tesseract_TrialOnStrip(&actor, next)) {
        return false;
    }
    Vec3f midpoint{ (from.x+next.x)*0.5f, next.y, (from.z+next.z)*0.5f };
    CollisionPoly* midPoly;
    s32 midBg;
    float midFloor = BgCheck_EntityRaycastFloor3(&play->colCtx, &midPoly, &midBg, &midpoint);
    const bool strip = Tesseract_TrialOnStrip(&actor, midpoint);
    midpoint.y = midFloor;
    if ((!midPoly || (requireFloor && midPoly->normal.y <= COLPOLY_SNORMAL(0.5f)) ||
        midFloor < floor - 21 || strip ||
        (HazardousFloor(play, midPoly, midBg) && !Tesseract_MoltenFoothold(play, actor, midpoint, midPoly, midBg))) &&
        !hover) return false;
    next.y = floor;
    landing = next;
    if (crossedStrip) *crossedStrip = strip;
    return true;
}

void ApplyStep(Actor& actor, Vec3f next) {
    Math_SmoothStepToS(&actor.shape.rot.y, Actor_WorldYawTowardPoint(&actor, &next), 2, 0x2500, 0x40);
    actor.world.pos = next;
}

bool Step(PlayState* play, Actor& actor, Vec3f goal, float speed, bool hover = false, bool* crossedStrip = nullptr,
          int slowResistance = 0) {
    Vec3f next;
    if (!PlanStep(play, actor, goal, speed, next, hover, crossedStrip, slowResistance)) return false;
    ApplyStep(actor, next);
    return true;
}

RescueLine PlanRescueLine(PlayState* play, Actor* foe) {
    Vec3f goal = GET_PLAYER(play)->actor.world.pos;
    for (u8 id : gSaveContext.ship.tesseract.activeParty) {
        if (!id || id >= TESS_RECRUIT_COUNT || id == TESS_RECRUIT_RUTO) continue;
        Actor* ally = LivingAlly(play, id);
        if (!ally) continue;
        const float prior = Actor_WorldDistXZToActor(ally, foe);
        if (prior >= 75 || Math_Vec3f_DistXZ(&goal, &foe->world.pos) <= prior + 12) continue;
        Vec3f landing;
        if (PlanStep(play, *ally, goal, 50, landing) && Math_Vec3f_DistXZ(&landing, &foe->world.pos) > prior) {
            return { ally, id, landing };
        }
    }
    return {};
}

Vec3f FormationPoint(PlayState* play, const Fighter& f) {
    Player* link = GET_PLAYER(play);
    bool right = gSaveContext.ship.tesseract.activeParty[0] != f.kit->id;
    s16 angle = link->actor.shape.rot.y + (right ? 0x5600 : -0x5600);
    Vec3f goal = link->actor.world.pos;
    goal.x += Math_SinS(angle) * 57;
    goal.z += Math_CosS(angle) * 57;
    return goal;
}

float OathweightPace(const Fighter& f) {
    return f.oathweight.copy ? TesseractGear::OathweightSpeed : 1.0f;
}

bool RecruitStepClear(PlayState* play, Vec3f start, Vec3f end, float radius, float height) {
    const s16 travel = Math_Vec3f_Yaw(&start, &end);
    const float x = Math_CosS(travel) * radius;
    const float z = -Math_SinS(travel) * radius;
    const float sideY = height * 0.7f;
    return Clear(play, { start.x + x, start.y + sideY, start.z + z },
                 { end.x + x, end.y + sideY, end.z + z }) &&
           Clear(play, { start.x - x, start.y + sideY, start.z - z },
                 { end.x - x, end.y + sideY, end.z - z }) &&
           Clear(play, { end.x, end.y + 3.0f, end.z }, { end.x, end.y + height, end.z });
}

bool PlanFeintApproach(PlayState* play, Fighter& f, Actor* foe, FeintApproach& approach) {
    if (f.recovery || f.baited || (f.feintApproachTicks && f.feintApproachTicks <= FeintFallbackWindow) ||
        !VisibleInRoom(play, foe) || foe->id != ACTOR_EN_TEST || foe->category != ACTORCAT_ENEMY ||
        foe->freezeTimer || !CanReach(play, f, foe, 190.0f) ||
        std::fabs(f.actor.world.pos.y - foe->world.pos.y) > 38.0f) return false;

    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 ids[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    for (u8 id : ids) {
        if (id == TESS_RECRUIT_NAVI) continue;
        TesseractFighterSheet sheet{};
        Actor* ally = RecoveryAlly(play, f, id, false, sheet);
        if (!VisibleInRoom(play, ally) || Actor_WorldDistXZToActor(foe, ally) > 110.0f ||
            std::fabs(ally->world.pos.y - foe->world.pos.y) > 38.0f ||
            !Clear(play, foe->focus.pos, ally->focus.pos)) continue;
        const s16 bearing = Actor_WorldYawTowardActor(foe, ally);
        const s16 incoming = bearing - foe->shape.rot.y;
        if (std::abs(static_cast<int>(incoming)) > 0x3000) continue;

        // Circle on the nearer side. Short arcs keep the path outside the Stalfos body.
        const s16 offset = Actor_WorldYawTowardActor(foe, &f.actor) - bearing;
        const int angle = f.kit->id == TESS_RECRUIT_SHEIK ? 0x5C00 : 0x4000;
        const int arc = std::min(angle, std::abs(static_cast<int>(offset)) + 0x2000);
        const s16 yaw = bearing + (offset < 0 ? -arc : arc);
        Vec3f goal = foe->world.pos;
        goal.x += 46.0f * Math_SinS(yaw);
        goal.z += 46.0f * Math_CosS(yaw);
        if (Math_Vec3f_DistXZ(&f.actor.world.pos, &goal) < 5.0f) {
            approach = { foe, {}, false };
            return true;
        }
        Vec3f next;
        if (PlanStep(play, f.actor, goal, 5.0f * Tesseract_GearFootSpeed(f.kit->id), next) &&
            RecruitStepClear(play, f.actor.world.pos, next, f.body.dim.radius * 0.72f, f.body.dim.height)) {
            approach = { foe, next, true };
            return true;
        }
    }
    return false;
}

bool RecruitStep(PlayState* play, Fighter& f, Vec3f goal, float speed) {
    const Vec3f start = f.actor.world.pos;
    const s16 yaw = f.actor.shape.rot.y;
    if (!Step(play, f.actor, goal, speed)) return false;
    if (!f.kit->bodyRadius ||
        RecruitStepClear(play, start, f.actor.world.pos, f.kit->bodyRadius * 0.72f, f.kit->bodyHeight)) {
        return true;
    }
    f.actor.world.pos = start;
    f.actor.shape.rot.y = yaw;
    return false;
}

enum class FormationStep { Held, Moved, PeerBlocked };

bool FormationCombatNearby(PlayState* play, Player& link) {
    // A side step is only for quiet travel. Check the room once per obstructed step.
    for (const auto category : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
        for (Actor* foe = play->actorCtx.actorLists[category].head; foe; foe = foe->next) {
            if (!foe->init && foe->update && (foe->flags & ACTOR_FLAG_HOSTILE) &&
                (foe->room < 0 || foe->room == play->roomCtx.curRoom.num) &&
                Actor_WorldDistXZToActor(foe, &link.actor) < 500.0f) {
                return true;
            }
        }
    }
    return Tesseract_FindEventTarget(play, &link.actor) != nullptr;
}

bool FormationSpacing(const Vec3f& start, const Vec3f& end, const Vec3f& peerStart, const Vec3f& peerEnd,
                      float spacing) {
    const Vec3f from{ start.x - peerStart.x, 0.0f, start.z - peerStart.z };
    const Vec3f to{ end.x - peerEnd.x, 0.0f, end.z - peerEnd.z };
    const Vec3f travel{ to.x - from.x, 0.0f, to.z - from.z };
    const float initial = SQXZ(from);
    const float radial = from.x * travel.x + from.z * travel.z;
    // A companion stacked at spawn or rejoin can step out of the overlap.
    if (initial < SQ(spacing)) return radial >= 0.0f && SQXZ(to) > initial;
    const float length = SQXZ(travel);
    if (length == 0.0f) return true;
    const float closest = std::clamp(-radial / length, 0.0f, 1.0f);
    return SQ(from.x + closest * travel.x) + SQ(from.z + closest * travel.z) >= SQ(spacing);
}

FormationStep StepInFormation(PlayState* play, Fighter& f, Player& link, Vec3f goal, float speed, bool recruit) {
    Vec3f start = f.actor.world.pos;
    const s16 yaw = f.actor.shape.rot.y;
    // A clear center line can still leave half a follower inside a doorpost.
    // The native check also reports tangency, so measure the actual wall push.
    const auto wallPush = [&](Vec3f at) {
        Vec3f clear;
        CollisionPoly* wall;
        const float center = f.body.dim.yShift + f.body.dim.height * 0.5f;
        if (!BgCheck_EntitySphVsWall1(&play->colCtx, &clear, &at, &at, f.body.dim.radius, &wall, center)) {
            return Vec3f{};
        }
        return Vec3f{ clear.x - at.x, 0.0f, clear.z - at.z };
    };
    const auto depthSq = [](Vec3f v) { return v.x * v.x + v.z * v.z; };
    const auto advance = [&](Vec3f point, float radius, float height) {
        Vec3f next;
        const auto plan = [&](Vec3f to) {
            return PlanStep(play, f.actor, to, speed, next, false, nullptr, 0, !f.kit->lift) &&
                   (!radius || RecruitStepClear(play, start, next, radius * 0.72f, height));
        };
        if (!plan(point)) return false;
        const Vec3f push = wallPush(next);
        const float depth = depthSq(push);
        constexpr float toleranceSq = 0.01f * 0.01f;
        if (depth > toleranceSq && depth >= depthSq(wallPush(start))) {
            // The flank goal can lie beyond a corridor wall. Follow along it
            // using the same terrain checks, and allow a crowded start to escape.
            const float along = ((point.x - start.x) * push.z - (point.z - start.z) * push.x) / depth;
            const Vec3f slide{ start.x + along * push.z, point.y, start.z - along * push.x };
            if (!plan(slide) || depthSq(wallPush(next)) > toleranceSq) return false;
        }
        ApplyStep(f.actor, next);
        return true;
    };
    if (!advance(goal, recruit ? f.kit->bodyRadius : 0.0f, f.kit->bodyHeight)) return FormationStep::Held;
    // Keep long-distance catch-up and flight on their existing paths.
    if (f.kit->lift || f.actor.xzDistToPlayer > 120.0f || f.guarding || f.animation.releaseClip ||
        link.focusActor || Tesseract_TrialRunning()) return FormationStep::Moved;

    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 peerId = party[party[0] == f.kit->id ? 1 : 0];
    const Fighter* peer = peerId && peerId < TESS_RECRUIT_COUNT ? active[peerId] : nullptr;
    if (!peer || peer == &f || LivingAlly(play, peerId) != &peer->actor || peer->kit->lift ||
        peer->windup || peer->flight || peer->guarding || peer->follow || peer->actionStagger ||
        peer->animation.releaseClip || Tesseract_FieldCanTarget(play, peer->target)) return FormationStep::Moved;

    Vec3f peerEnd = peer->actor.world.pos;
    Vec3f peerStart = peerEnd;
    const float spacing = f.body.dim.radius + peer->body.dim.radius + 4.0f;
    const bool peerMoved = peer->moving && peer->animation.following && !peer->animation.rejoinTicks;
    Vec3f peerPrevious = peerMoved ? peer->actor.prevPos : peerEnd;
    const float reach = spacing + Math_Vec3f_DistXZ(&start, &f.actor.world.pos) +
                        Math_Vec3f_DistXZ(&peerPrevious, &peerEnd);
    if (Math_Vec3f_DistXZ(&start, &peerEnd) > reach) return FormationStep::Moved;
    if (peerMoved) {
        // Companions update in NPC list order. Use the current sweep of a peer that already stepped.
        for (const Actor* prior = f.actor.prev; prior; prior = prior->prev) {
            if (prior != &peer->actor) continue;
            peerStart = peerPrevious;
            break;
        }
    }
    const Vec3f end = f.actor.world.pos;
    if (std::min(start.y, end.y) >= std::max(peerStart.y, peerEnd.y) + peer->body.dim.height ||
        std::min(peerStart.y, peerEnd.y) >= std::max(start.y, end.y) + f.body.dim.height ||
        FormationSpacing(start, end, peerStart, peerEnd, spacing) ||
        !Clear(play, { start.x, start.y + 19.0f, start.z }, { peerEnd.x, peerEnd.y + 19.0f, peerEnd.z }) ||
        FormationCombatNearby(play, link)) return FormationStep::Moved;

    // Both allies prefer the same turn relative to their own heading, so they can pass on opposite sides.
    constexpr s16 detours[] = { 0x2000, -0x2000, 0x3555, -0x3555, 0x4AAB, -0x4AAB };
    const s16 heading = Math_Vec3f_Yaw(&start, &goal);
    const float distance = Math_Vec3f_DistXZ(&start, &goal);
    for (const s16 offset : detours) {
        f.actor.world.pos = start;
        f.actor.shape.rot.y = yaw;
        const s16 direction = heading + offset;
        const Vec3f side{ start.x + Math_SinS(direction) * distance, goal.y,
                          start.z + Math_CosS(direction) * distance };
        if (advance(side, f.body.dim.radius, f.body.dim.height) &&
            FormationSpacing(start, f.actor.world.pos, peerStart, peerEnd, spacing)) {
            return FormationStep::Moved;
        }
    }
    f.actor.world.pos = start;
    f.actor.shape.rot.y = yaw;
    return FormationStep::PeerBlocked;
}

void Formation(PlayState* play, Fighter& f) {
    f.animation.following = true;
    Player* link = GET_PLAYER(play);
    const Vec3f goal = FormationPoint(play, f);
    const float distance = f.actor.xzDistToPlayer;
    const float speed = (distance > 90 ? 7.0f : 4.0f) * Tesseract_GearFootSpeed(f.kit->id);
    if (ExpansionRecruit(f.kit->id)) {
        const FormationStep step = StepInFormation(play, f, *link, goal, speed, true);
        f.moving = step == FormationStep::Moved;
        if (f.moving || distance < 85.0f) {
            f.blockedFormation = 0;
        } else if (step != FormationStep::PeerBlocked && f.blockedFormation < 45) {
            ++f.blockedFormation;
        }
        if ((distance > 260.0f || f.blockedFormation == 45) &&
            Tesseract_SafePartyAnchor(play, *link) && link->actor.floorPoly &&
            std::fabs(link->actor.world.pos.y - link->actor.floorHeight) <= 1.0f &&
            !HazardousFloor(play, link->actor.floorPoly, link->actor.floorBgId)) {
            f.actor.world.pos = link->actor.world.pos;
            f.animation.moveStart = f.actor.world.pos;
            f.animation.rejoinTicks = RejoinPoseTicks + 1;
            f.blockedFormation = 0;
        }
        return;
    }
    if (distance > 260.0f && (link->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
        f.actor.world.pos = link->actor.world.pos;
        f.animation.moveStart = f.actor.world.pos;
        f.animation.rejoinTicks = RejoinPoseTicks + 1;
    }
    f.moving = StepInFormation(play, f, *link, goal, speed * OathweightPace(f), false) == FormationStep::Moved;
}

void MoveDuringSupport(PlayState* play, Fighter& f) {
    if (f.windup <= 1 || f.burst || f.kit->id == TESS_RECRUIT_NAVI || Tesseract_TrialRunning() ||
        !PreparingSupport(f.kit->id, f.action)) return;
    const int speed = std::min(2, SuffixBonus(f.kit->id, UncommonSuffix::LightMantle));
    if (!speed) return;
    f.moving = Step(play, f.actor, FormationPoint(play, f), speed * Tesseract_GearFootSpeed(f.kit->id));
    if (f.moving) Collider_UpdateCylinder(&f.actor, &f.body);
}

void Spark(PlayState* play, Vec3f point, Color_RGBA8 color) {
    Vec3f vel{0, 0.6f, 0}, accel{};
    Color_RGBA8 white{255,255,255,255};
    EffectSsKiraKira_SpawnFocused(play, &point, &vel, &accel, &white, &color, 900, 8);
}

// One registered swing can admit several colliders for each foe. Keep only one
// positive pool per actor, then count the native HP debits, including lethal hits.
enum class RelayPhase { Idle, Cleave, Ready, Single, Stagger };
struct RelayCleave {
    struct Hit {
        const Actor* target;
        u8 health;
    };
    RelayPhase phase{};
    const Actor* owner{};
    const Actor* selected{};
    u32 copy{}, frame{};
    s32 slot{};
    s16 scene{};
    s8 room{};
    bool resolving{}, first{};
    std::vector<Hit> hits;
} relayCleave;

bool LiveRelayCleave(PlayState* play) {
    const auto& relay = relayCleave;
    return play && relay.owner && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && play->sceneNum == relay.scene && play->roomCtx.curRoom.num == relay.room &&
           gSaveContext.health > 0 && LivingAlly(play, TESS_RECRUIT_BIGGORON) == relay.owner &&
           TesseractGear::WornRelayCleaveCopy() == relay.copy;
}

void RegisterRelayCleave(PlayState* play, const Fighter& f, s32 slot) {
    if (slot < 0) return;
    auto& relay = relayCleave;
    // A new submission reuses the same collider, never the old registration.
    if (relay.owner && (relay.phase != RelayPhase::Ready || !LiveRelayCleave(play))) relay = {};
    // The automatic Forge Follow-through belongs to the previous order.
    if (f.forge.phase == ForgePhase::Swing || Tesseract_TrialRunning()) return;
    const bool single = !f.burst && (f.action == TESS_ACTION_L40 || BiggoronReaction(f.action) ||
                                     f.action == TESS_ACTION_L100);
    if (single) {
        if (relay.phase != RelayPhase::Ready) return;
        // Spend on registration even if the single-target use misses or bounces.
        relay.phase = RelayPhase::Single;
        relay.selected = f.target;
    } else {
        if (relay.phase == RelayPhase::Ready || f.attack.info.toucher.dmgFlags != DMG_SLASH_GIANT) return;
        const u32 copy = TesseractGear::WornRelayCleaveCopy();
        if (!copy) return;
        relay = {};
        relay.phase = RelayPhase::Cleave;
        relay.owner = &f.actor;
        relay.copy = copy;
        relay.scene = play->sceneNum;
        relay.room = play->roomCtx.curRoom.num;
    }
    relay.resolving = false;
    relay.slot = slot;
}

void ObserveRelayCleave(PlayState* play, const Collider* receiver, const ColliderInfo* hit, u8 accumulated) {
    auto& relay = relayCleave;
    Actor* foe = receiver->actor;
    if ((relay.phase != RelayPhase::Cleave && relay.phase != RelayPhase::Single) ||
        !relay.resolving || relay.frame != play->gameplayFrames ||
        (relay.phase == RelayPhase::Single && relay.selected != foe)) return;
    const auto* owner = active[TESS_RECRUIT_BIGGORON];
    const auto& ctx = play->colChkCtx;
    if (!owner || &owner->actor != relay.owner || relay.slot >= ctx.colATCount ||
        ctx.colAT[relay.slot] != &owner->attack.base) return;
    // AT's last receiver and bounce are shared across the swing. Use this AC's own contact.
    const bool ours = hit->acHit == &owner->attack.base && hit->acHitInfo == &owner->attack.info &&
                      receiver->ac == relay.owner && hit->acHit->actor == relay.owner &&
                      (receiver->acFlags & (AC_HIT | AC_HARD | AC_BOUNCED | AC_NO_DAMAGE)) == AC_HIT &&
                      (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT;
    const auto prior = std::find_if(relay.hits.begin(), relay.hits.end(),
                                    [foe](const RelayCleave::Hit& h) { return h.target == foe; });
    if (prior != relay.hits.end()) {
        if (!ours) prior->health = 0; // A second positive contributor makes this foe ambiguous.
        return;
    }
    if (ours && !accumulated && foe->colChkInfo.health && Tesseract_FieldCanTarget(play, foe) &&
        FieldActive(play) && LiveRelayCleave(play)) {
        relay.hits.push_back({ foe, foe->colChkInfo.health });
    }
}

void RelayCleaveLanded(Actor* target, u8 healthBefore, u8 healthAfter) {
    auto& relay = relayCleave;
    if (relay.hits.empty() || !gPlayState || relay.frame != gPlayState->gameplayFrames ||
        healthAfter >= healthBefore) return;
    const auto hit = std::find_if(relay.hits.begin(), relay.hits.end(),
                                  [target](const RelayCleave::Hit& h) { return h.target == target; });
    if (hit == relay.hits.end() || !hit->health || hit->health != healthBefore || !LiveRelayCleave(gPlayState)) return;
    hit->health = 0;
    if (relay.phase == RelayPhase::Single) {
        if (healthAfter) relay.phase = RelayPhase::Stagger;
    } else if (relay.phase == RelayPhase::Cleave) {
        if (relay.first) {
            relay.phase = RelayPhase::Ready;
            relay.resolving = false;
            relay.hits.clear();
        } else {
            relay.first = true;
        }
    }
}

// These two enemies consume their own AC hit without calling Actor_ApplyDamage.
// OnActorUpdate runs after the native reaction and before CollisionCheck_ResetDamage.
void FinishManualRelayCleave(Actor* target) {
    const auto& relay = relayCleave;
    if (relay.hits.empty() || (target->id != ACTOR_EN_DEKUBABA && target->id != ACTOR_EN_GOMA) ||
        !target->colChkInfo.damage || !gPlayState || relay.frame != gPlayState->gameplayFrames) return;
    const auto hit = std::find_if(relay.hits.begin(), relay.hits.end(),
                                  [target](const RelayCleave::Hit& h) { return h.target == target; });
    if (hit == relay.hits.end() || !hit->health) return;
    u8 after = target->colChkInfo.health;
    // Gohma larvae subtract sword damage in a byte and test the result as signed.
    // A lethal overkill can wrap to 254. Egg destruction alone never debits HP.
    if (target->id == ACTOR_EN_GOMA) {
        if (static_cast<s8>(hit->health) <= 0) return;
        if (static_cast<s8>(after) <= 0) after = 0;
    }
    RelayCleaveLanded(target, hit->health, after);
}

void FinishRelayCleave(Actor* target) {
    FinishManualRelayCleave(target);
    if (relayCleave.phase != RelayPhase::Stagger || relayCleave.selected != target) return;
    if (FieldActive(gPlayState) && relayCleave.frame == gPlayState->gameplayFrames &&
        LiveRelayCleave(gPlayState) && target->colChkInfo.health && Tesseract_FieldCanTarget(gPlayState, target)) {
        // Actor_UpdateAll decrements before testing. Add four skips after the native hit reaction.
        target->freezeTimer = static_cast<u16>(std::min<u32>(0xFFFF, std::max<u16>(1, target->freezeTimer) + 4));
    }
    relayCleave = {};
}

struct FirstThroughScope {
    const PlayState* play;
    const Actor* owner;
    u32 copy;
    u32 frame;
    s16 scene;
    s8 room;
};

struct FirstThroughCleave {
    FirstThroughScope scope;
    s32 slot;
    bool observed;
    std::array<Actor*, 2> shields;
} firstThroughCleave{};

struct FirstThroughWindow {
    FirstThroughScope scope;
    u8 remaining;
} firstThroughWindow{};

struct FirstThroughDebit {
    const Actor* receiver;
    const Actor* source;
    const Collider* body;
    const ColliderInfo* bumper;
    const Collider* attack;
    const ColliderInfo* toucher;
    u8 fighter;
    u8 health;
    u8 damage;
};

u32 firstThroughDebitFrame{};
std::vector<FirstThroughDebit> firstThroughDebits;

bool LiveFirstThroughScope(PlayState* play, const FirstThroughScope& scope) {
    return scope.owner && scope.play == play && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->sceneNum == scope.scene && play->roomCtx.curRoom.num == scope.room &&
           LivingAlly(play, TESS_RECRUIT_BIGGORON) == scope.owner &&
           TesseractGear::WornFirstThroughCopy() == scope.copy;
}

bool LiveFirstThroughWindow(PlayState* play) {
    return firstThroughWindow.remaining && LiveFirstThroughScope(play, firstThroughWindow.scope) &&
           play->gameplayFrames - firstThroughWindow.scope.frame <= TesseractGear::FirstThroughWindow;
}

bool FirstThroughEligibleCleave(const Fighter& f) {
    return BiggoronField(f) && f.signature && !f.down && !f.recovery &&
           (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_PERSONAL) &&
           f.forge.phase != ForgePhase::Swing && f.attack.base.shape == COLSHAPE_CYLINDER &&
           f.attack.dim.radius == 42 && f.attack.dim.height == 84 &&
           f.attack.info.toucher.dmgFlags == DMG_SLASH_GIANT && f.strikeBearing == StrikeBearing::Melee;
}

void RegisterFirstThrough(PlayState* play, const Fighter& f, s32 slot) {
    firstThroughCleave = {};
    if (slot < 0 || !FirstThroughEligibleCleave(f) || LiveFirstThroughWindow(play)) return;
    const u32 copy = TesseractGear::WornFirstThroughCopy();
    if (!copy) return;
    const FirstThroughScope scope{ play, &f.actor, copy, f.strikeBearingFrame, play->sceneNum,
                                  play->roomCtx.curRoom.num };
    if (LiveFirstThroughScope(play, scope)) firstThroughCleave = { scope, slot, false, {} };
}

bool FirstThroughShield(PlayState* play, const Fighter& f, const Actor* actor) {
    if (!actor || actor->id != ACTOR_EN_TEST || actor->category != ACTORCAT_ENEMY || !actor->colChkInfo.health ||
        !Tesseract_FieldCanTarget(play, actor) || Tesseract_IsEventTarget(actor) || Tesseract_IsTrialTarget(actor)) {
        return false;
    }
    const auto& stalfos = *reinterpret_cast<const EnTest*>(actor);
    const auto& shield = stalfos.shieldCollider;
    constexpr u8 required = AC_ON | AC_HARD | AC_HIT | AC_BOUNCED | AC_TYPE_PLAYER;
    return stalfos.unk_7DE != 0 && shield.base.actor == actor && shield.base.ac == &f.actor &&
           (shield.base.acFlags & (required | AC_NO_DAMAGE)) == required &&
           (shield.info.bumperFlags & (BUMP_ON | BUMP_HIT | BUMP_NO_AT_INFO | BUMP_NO_DAMAGE)) ==
               (BUMP_ON | BUMP_HIT) &&
           shield.info.acHit == &f.attack.base && shield.info.acHitInfo == &f.attack.info;
}

bool ResolveFirstThrough(PlayState* play, Fighter& f, Actor* lastHit, bool bounced) {
    if (f.kit->id != TESS_RECRUIT_BIGGORON || firstThroughCleave.scope.owner != &f.actor) return false;
    const auto cleave = firstThroughCleave;
    firstThroughCleave = {};
    if (!bounced || !cleave.observed || !cleave.shields[0] || !cleave.shields[1] ||
        play->gameplayFrames != cleave.scope.frame || !LiveFirstThroughScope(play, cleave.scope) ||
        !FirstThroughEligibleCleave(f)) return false;
    size_t verified = 0;
    for (const Actor* actor = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; actor; actor = actor->next) {
        if ((actor == cleave.shields[0] || actor == cleave.shields[1]) && FirstThroughShield(play, f, actor)) {
            ++verified;
        }
    }
    if (verified != cleave.shields.size()) return false;

    // Keep the collision latches intact. Each enemy still runs its stock blocked-hit damage response.
    for (Actor* shield : cleave.shields) EnTest_OpenFirstThroughGuard(reinterpret_cast<EnTest*>(shield));
    Actor* noticed = lastHit == cleave.shields[1] ? lastHit : cleave.shields[0];
    Tesseract_CompanionSawGuardBreak(play, noticed);
    Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_INTERRUPT);
    f.recoverGuard = 15;
    firstThroughWindow = { cleave.scope, TesseractGear::FirstThroughDebits };
    return true;
}

bool BasicScoutSpear(u8 fighter, u8 action);

bool ChildRuto(const Fighter& f) {
    return f.kit->skeleton == gRutoChildSkel;
}

enum ChildRutoLimb {
    ChildRutoChest = 8,
    ChildRutoLeftFin = 10,
    ChildRutoLeftHand = 11,
    ChildRutoRightUpperArm = 12,
    ChildRutoRightHand = 14,
};

TesseractHeroCombatPose AttackGrip(const Fighter& f) {
    if (f.kit->id != TESS_RECRUIT_COUNTERPART) return TESS_HERO_COMBAT_REST;
    if (IsCounterpartTechnique(f) && f.action == TESS_ACTION_L70) return TESS_HERO_COMBAT_BOW;
    if (!f.burst && BasicScoutSpear(f.kit->id, f.action)) return TESS_HERO_COMBAT_SPEAR;
    return TESS_HERO_COMBAT_SWORD;
}

const char* AttackClip(const Fighter& f, TesseractHeroCombatPose grip) {
    if (f.kit == &childZeldaKit && grip == TESS_HERO_COMBAT_BOW) return f.kit->idle;
    if (f.kit->id == TESS_RECRUIT_RUTO && !f.burst && BasicScoutSpear(f.kit->id, f.action)) {
        return f.kit->idle;
    }
    switch (grip) {
        case TESS_HERO_COMBAT_BOW: return gPlayerAnim_link_bow_bow_shoot;
        case TESS_HERO_COMBAT_SPEAR: return gPlayerAnim_link_fighter_pierce_kiru;
        case TESS_HERO_COMBAT_SWORD:
            if (IsCounterpartTechnique(f) && f.action == TESS_ACTION_L100 && f.counterpartComboSecond)
                return gPlayerAnim_link_fighter_normal_kiru_finsh;
            break;
        case TESS_HERO_COMBAT_REST:
            if (f.kit->id == TESS_RECRUIT_COUNTERPART &&
                (f.action == TESS_ACTION_RED_POTION || f.action == TESS_ACTION_REVIVE))
                return gPlayerAnim_link_bottle_read;
            break;
        default: break;
    }
    return f.kit->strike;
}

void ShowRelease(Fighter& f, TesseractHeroCombatPose grip) {
    auto& visual = f.animation;
    visual.releaseGrip = grip;
    visual.releaseClip = AttackClip(f, grip);
    visual.releaseAction = f.action;
    visual.releaseBurst = f.burst;
    visual.releaseSpear = f.kit->id == TESS_RECRUIT_RUTO && visual.releaseClip == f.kit->idle;
    visual.guardReply = f.kit->id == TESS_RECRUIT_HYRULE_GUARD && f.action == TESS_ACTION_BASIC &&
                        f.recentBlock && f.target && f.target == f.blockedThreat;
    if (visual.guardReply) visual.guardReplyYaw = f.actor.shape.rot.y;
    visual.releaseSmoke = false;
    visual.releaseLantern = false;
    visual.releaseAge = 0;
    visual.dodgeTicks = 0;
    visual.counterReturnTicks = IsCounterpartTechnique(f) && f.action == TESS_ACTION_L40 ? CounterpartReturnTicks : 0;
    if (f.kit->id == TESS_RECRUIT_NAVI) visual.naviCastTicks = NaviCastPoseTicks + 1;
}

void ShowRelease(Fighter& f) {
    ShowRelease(f, AttackGrip(f));
}

struct EponaKickRig {
    int limbCount;
    int rightHipJoint, leftHipJoint;
    int rightHoofLimb, leftHoofLimb;
    float springLift, springReach;
};

constexpr EponaKickRig FoalKickRig{ 46, 32, 40, 35, 43, 1000.0f, 1000.0f };
// The saddle adds a limb before both hind legs. Match the riding horse at adult age.
constexpr EponaKickRig AdultKickRig{ 47, 33, 41, 36, 44, 172.0f, 355.0f };
constexpr float AdultEponaScale = 0.01f;
constexpr int EponaKickRecoveryTicks = 6;
constexpr int AdultKickReturnTicks = 8;

const EponaKickRig& EponaRig(const Fighter& f) {
    return f.kit->skeleton == gEponaSkel ? AdultKickRig : FoalKickRig;
}

bool EponaHindKick(const Fighter& f, u8 action, bool burst) {
    return f.kit->id == TESS_RECRUIT_EPONA && !burst && RecruitSignature(action) &&
           f.skin.skelAnime.limbCount == EponaRig(f).limbCount + 1;
}

float EponaKickEase(float t) {
    return t * t * (3.0f - 2.0f * t);
}

void PoseEponaForelegs(const Fighter& f, Vec3s* joints) {
    const auto& visual = f.animation;
    const u8 action = f.windup ? f.action : visual.releaseAction;
    if (action == TESS_ACTION_RED_POTION || action == TESS_ACTION_REVIVE ||
        f.skin.skelAnime.limbCount != EponaRig(f).limbCount + 1) return;

    // The two horses share the neck and front legs. Keep the rear feet planted
    // while one knee folds back, then reach forward on the existing hit tick.
    SkelAnime_GetFrameData((AnimationHeader*)f.kit->idle, 0, f.skin.skelAnime.limbCount, joints);
    float lift = 0.0f;
    float reach;
    if (f.windup) {
        const float phase = 1.0f - static_cast<float>(f.windup) / f.poseWindup;
        reach = EponaKickEase(std::max(0.0f, 3.0f * phase - 2.0f));
        lift = EponaKickEase(std::min(1.0f, 1.5f * phase)) - reach;
    } else {
        // SamplePose has already advanced the counter. Hold through contact.
        reach = 1.0f - EponaKickEase(std::clamp((visual.releaseAge - 2) / 5.0f, 0.0f, 1.0f));
    }
    constexpr struct { int joint; s16 lifted, extended; } pose[] = {
        { 8, -1100, 300 },    { 9, 1100, -300 },   { 10, -1900, 5100 }, { 11, -600, 2200 }, { 12, 700, -1700 },
        { 16, -1000, -6600 }, { 17, 5600, -2300 }, { 18, 5200, 3900 },  { 19, -3000, 1400 },
        { 24, -500, -3300 },  { 25, 2800, -1100 }, { 26, 2600, 2450 },  { 27, -1500, 1400 },
    };
    for (const auto& part : pose) {
        // Blend offsets before wrapping the shoulder angle across the signed boundary.
        joints[part.joint].z += static_cast<s16>(std::lround(part.lifted * lift + part.extended * reach));
    }
}

void PoseEponaHindKick(const EponaKickRig& rig, Vec3s* joints, float turn, float coil, float spring) {
    // Pivot the full-size horse behind the actor origin. At half a turn this takes
    // 37.38 units off the reach so the hind hooves still land 29.38 units forward.
    const bool adult = &rig == &AdultKickRig;
    const float pivot = adult ? 1869.0f : 0.0f;
    const float clearance = adult ? 500.0f * coil * (1.0f - coil) + 1600.0f * spring * (1.0f - spring)
                                  : -125.0f * coil;
    const s16 yaw = static_cast<s16>(static_cast<s32>(std::lround(turn * 65536.0f)));
    const float x = joints[0].x;
    const float z = joints[0].z + pivot;
    const float cosine = Math_CosS(yaw);
    const float sine = Math_SinS(yaw);
    joints[0].x = static_cast<s16>(std::lround(cosine * x + sine * z));
    joints[0].y += static_cast<s16>(std::lround(rig.springLift * spring + clearance));
    joints[0].z = static_cast<s16>(std::lround(cosine * z - sine * x - pivot + rig.springReach * spring));
    joints[1].y += yaw;

    // Joint-table entries for the two rear hips, knees, hocks and hooves.
    constexpr s16 folded[] = { -31000, 22600, -15500, 5600 };
    constexpr s16 extended[] = { -8500, -1000, 1000, 2000 };
    for (const int hip : { rig.rightHipJoint, rig.leftHipJoint }) {
        for (size_t i = 0; i < ARRAY_COUNT(folded); ++i) {
            s16& angle = joints[hip + i].z;
            angle += static_cast<s16>(std::lround((folded[i] - angle) * coil + (extended[i] - angle) * spring));
        }
    }
}

int LastFrame(const char* clip);
int ContactFrame(const char* clip, int last);

// Follow through above the point of contact before putting the rear feet down.
// The hit itself still uses the unmodified half-turn pose on the release tick.
void PoseAdultKickRelease(Fighter& f, Vec3s* joints) {
    auto& visual = f.animation;
    const int age = visual.releaseAge - 1;
    if (age == 0) visual.kickBearing = f.actor.shape.rot.y;
    const float land = EponaKickEase(std::clamp((age - 3) / 3.0f, 0.0f, 1.0f));
    const float lift = EponaKickEase(std::min(age / 2.0f, 1.0f)) * (1.0f - land);
    if (age < 4) {
        SkelAnime_GetFrameData((AnimationHeader*)f.kit->strike, ContactFrame(f.kit->strike, LastFrame(f.kit->strike)),
                               AdultKickRig.limbCount + 1, joints);
    }
    PoseEponaHindKick(AdultKickRig, joints, 0.5f, 0.0f, 1.0f - land);
    for (const int hip : { AdultKickRig.rightHipJoint, AdultKickRig.leftHipJoint }) {
        joints[hip].z += static_cast<s16>(std::lround(4500.0f * lift));
    }
    joints[1].y += visual.kickBearing - f.actor.shape.rot.y;
    visual.kickReturnTicks = AdultKickReturnTicks;
}

Vec3f EponaKickContact(Fighter& f) {
    const auto& rig = EponaRig(f);
    std::array<Vec3s, AdultKickRig.limbCount + 1> joints{};
    auto* clip = (AnimationHeader*)f.kit->strike;
    SkelAnime_GetFrameData(clip, ContactFrame(f.kit->strike, LastFrame(f.kit->strike)),
                           rig.limbCount + 1, joints.data());
    PoseEponaHindKick(rig, joints.data(), 0.5f, 0.0f, 1.0f);

    Skin skin = f.skin;
    skin.skelAnime.jointTable = joints.data();
    std::array<MtxF, AdultKickRig.limbCount> limbMatrices{};
    Skin_ApplyAnimTransformations(&skin, limbMatrices.data(), &f.actor, true);
    const auto& right = limbMatrices[rig.rightHoofLimb];
    const auto& left = limbMatrices[rig.leftHoofLimb];
    Vec3f midpoint{ (right.xw + left.xw) * 0.5f, (right.yw + left.yw) * 0.5f,
                    (right.zw + left.zw) * 0.5f };
    Vec3f world{};
    SkinMatrix_Vec3fMtxFMultXYZ(&skin.mtx, &midpoint, &world);
    return world;
}

void SubmitHit(PlayState* play, Fighter& f, Vec3f pos, int radius,
               StrikeBearing bearing = StrikeBearing::Unknown, int halfHeight = 0) {
    if (bearing != StrikeBearing::Projectile) ShowRelease(f);
    if (!halfHeight) halfHeight = radius;
    auto& dim = f.attack.dim;
    dim.radius = radius;
    dim.height = halfHeight * 2;
    dim.pos = { static_cast<s16>(pos.x), static_cast<s16>(pos.y - halfHeight), static_cast<s16>(pos.z) };
    f.attack.base.atFlags |= AT_ON;
    const s32 slot = CollisionCheck_SetAT(play, &play->colChkCtx, &f.attack.base);
    f.strikeBearing = slot >= 0 ? bearing : StrikeBearing::Unknown;
    f.strikeBearingFrame = play->gameplayFrames + 1;
    if (f.kit->id == TESS_RECRUIT_BIGGORON) RegisterFirstThrough(play, f, slot);
    if (f.kit->id == TESS_RECRUIT_BIGGORON && bearing == StrikeBearing::Melee) {
        RegisterRelayCleave(play, f, slot);
    }
    if (f.stolenTime.burstCopy && f.burst && f.kit->id == TESS_RECRUIT_RUTO) {
        f.stolenTime.submitted = slot >= 0 && f.action == TESS_ACTION_SIGNATURE &&
                                 f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT;
    }
    if (f.strikeBearing == StrikeBearing::Melee) {
        f.strikeBearingVector = f.actor.world.pos;
    } else if (f.strikeBearing == StrikeBearing::Projectile) {
        f.strikeBearingVector = f.velocity;
    }
    if (f.kit->id == TESS_RECRUIT_RAURU || f.kit->id == TESS_RECRUIT_NAVI) {
        f.lightShotContactFrame = bearing == StrikeBearing::Projectile && slot >= 0 ? play->gameplayFrames + 1 : 0;
    }
}

void MoveImpa(Fighter& impa, Vec3f at) {
    impa.actor.world.pos = at;
    impa.moving = true;
    Collider_UpdateCylinder(&impa.actor, &impa.body);
}

void ImpaIntercept(PlayState* play, Fighter& impa, Vec3f at) {
    MoveImpa(impa, at);
    impa.actor.shape.rot.y = Actor_WorldYawTowardActor(&impa.actor, impa.target);
    Vec3f strike = impa.target->world.pos;
    strike.y = at.y + 28.0f;
    SubmitHit(play, impa, strike, 19, StrikeBearing::Melee);
    Spark(play, Origin(impa), impa.kit->color);
    Spark(play, strike, impa.kit->color);
}

void EndShadowPass(Fighter& impa) {
    impa.shadowPass = {};
    impa.target = impa.lastTarget = nullptr;
    impa.windup = 0;
    impa.burst = impa.signature = false;
    // The native AT pass can still hold this collider after a target is destroyed.
    impa.attack.base.atFlags &= ~(AT_ON | AT_HIT | AT_BOUNCED);
    impa.attack.base.at = nullptr;
}

void TickShadowPass(PlayState* play, Fighter& impa) {
    auto& route = impa.shadowPass;
    if (route.phase == ShadowPassPhase::SecondCut) {
        EndShadowPass(impa);
        return;
    }
    if (route.phase == ShadowPassPhase::FirstCut) {
        if (!impa.credited && (!ShadowPassInReach(play, impa.target, impa.actor.world.pos) ||
                              !IsImpaFlank(*impa.target, impa.actor.world.pos))) {
            EndShadowPass(impa);
            return;
        }
        impa.target = impa.lastTarget = route.second;
        route.second = nullptr;
        route.phase = ShadowPassPhase::Exit;
    }
    const bool approach = route.phase == ShadowPassPhase::Approach;
    Vec3f destination = approach ? route.flank : route.exit;
    if (((approach || impa.target) && !ShadowPassInReach(play, impa.target, destination)) ||
        (approach && !IsImpaFlank(*impa.target, destination))) {
        EndShadowPass(impa);
        return;
    }
    Vec3f start = impa.actor.world.pos;
    // Even the shortest split must clear ImpaGroundRoute's 5-unit minimum.
    // The final move and either cut still use the original checked destination.
    const float stride = 16.0f * OathweightPace(impa);
    const int steps = static_cast<int>(std::ceil(Math_Vec3f_DistXZ(&start, &destination) / stride));
    // Recheck the whole remaining leg in case a moving platform or shutter changed the route.
    if (!ImpaGroundRoute(play, start, destination, true)) {
        EndShadowPass(impa);
        return;
    }
    if (impa.windup && --impa.windup) return;
    if (steps > 1) {
        Vec3f next{ start.x + (destination.x - start.x) / steps, start.y,
                    start.z + (destination.z - start.z) / steps };
        if (!ImpaGroundRoute(play, start, next, true)) {
            EndShadowPass(impa);
            return;
        }
        impa.actor.shape.rot.y = Actor_WorldYawTowardPoint(&impa.actor, &next);
        MoveImpa(impa, next);
        return;
    }
    if (!impa.target) {
        MoveImpa(impa, destination);
        EndShadowPass(impa);
        return;
    }
    route.phase = approach ? ShadowPassPhase::FirstCut : ShadowPassPhase::SecondCut;
    impa.credited = false;
    impa.attack.info.toucher.dmgFlags = DMG_SLASH_MASTER;
    ImpaIntercept(play, impa, destination);
    // The flank is the trigger. A pinned actor need not register a damage receiver until it thaws.
    if (approach && impa.duskThread.copy && impa.strikeBearing == StrikeBearing::Melee &&
        impa.target->freezeTimer && FieldActive(play) &&
        !Tesseract_TrialRunning() && LivingAlly(play, TESS_RECRUIT_IMPA) == &impa.actor &&
        impa.duskThread.copy == TesseractGear::WornDuskThreadCopy()) {
        impa.duskThread.target = impa.target;
        impa.duskThread.frame = play->gameplayFrames;
    }
}

void MarkTarget(Actor* enemy, int ticks) {
    for (auto& mark : marks) {
        if (mark.enemy == enemy) {
            mark.ticks = ticks;
            return;
        }
    }
    marks.push_back({enemy, ticks});
}

bool IsRecruitGuard(const Fighter& f) {
    return ExpansionRecruit(f.kit->id) && f.kit->role == RecruitRole::Guard;
}

bool IsGuardTechnique(const Fighter& f) {
    const u8 action = f.action;
    if (IsRecruitGuard(f)) {
        return f.burst || RecruitSignature(action);
    }
    switch (f.kit->id) {
        case TESS_RECRUIT_NABOORU: return f.burst || (f.signature && action != TESS_ACTION_L55 && !f.recentBlock);
        case TESS_RECRUIT_BIGGORON: return action == TESS_ACTION_L10;
        case TESS_RECRUIT_COUNTERPART: {
            if (f.burst || !f.signature || f.recentBlock || !f.target || IsCounterpartTechnique(f)) return false;
            if (WindingUp(f.target)) return true;
            if (f.target->id != ACTOR_EN_TEST || !IsMasterySignature(f)) return false;
            const auto& foe = *reinterpret_cast<const EnTest*>(f.target);
            // The windup can finish just as a Stalfos is committing to the slash.
            return foe.actionFunc == EnTest_SlashDown && foe.skelAnime.curFrame < 10.0f;
        }
        default: return IsWardTechnique(f.kit->id, action, f.burst);
    }
}

bool BasicScoutSpear(u8 fighter, u8 action) {
    if (action != TESS_ACTION_BASIC ||
        (fighter != TESS_RECRUIT_RUTO && fighter != TESS_RECRUIT_COUNTERPART && !ExpansionRecruit(fighter)) ||
        gSaveContext.ship.tesseract.rulesVersion < TesseractGear::BasicPrefixRules || Tesseract_TrialRunning()) {
        return false;
    }
    const auto* main = TesseractGear::Worn(fighter, TESS_MAIN_HAND);
    return main && main->base == TESS_SCOUT_SPEAR;
}

bool WindstepAvailable(PlayState* play, const Fighter& f) {
    return f.kit->id == TESS_RECRUIT_SHEIK && !f.burst && !f.down && !Tesseract_TrialRunning() &&
           FieldActive(play) && LivingAlly(play, TESS_RECRUIT_SHEIK) == &f.actor;
}

bool LiveWindstepNeedle(PlayState* play, const Fighter& f) {
    return f.windstepCopy && play->gameplayFrames - f.windstepFrame <= WindstepNeedleWindow &&
           WindstepAvailable(play, f) && f.windstepCopy == TesseractGear::WornWindstepCopy();
}

f32 WindstepNeedleRange(PlayState* play, const Fighter& f, const Actor* target, u8 action) {
    if (ExpansionRecruit(f.kit->id)) {
        const float range = f.kit->range;
        // The practice swing only reaches 38 + 23 + the recruit's body radius.
        // Brace inside that overlap so the trial still needs a real contact.
        if (IsRecruitGuard(f) && Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_BLOCK)) return std::min(range, 62.0f);
        const float extension = range < 100.0f ? 13.0f : 38.0f;
        if (FieldAid(f.kit->id, action, false) != RecruitAidKind::None ||
            (f.kit->id == TESS_RECRUIT_MALON && action == TESS_ACTION_L25)) {
            return std::max(165.0f, range);
        }
        if (action == TESS_ACTION_L55) return range + extension;
        if (RecruitReveal(f.kit->id, action) && ConcealedPoe(target)) return 155.0f;
    }
    return f.kit->range +
           (action == TESS_ACTION_BASIC && LiveWindstepNeedle(play, f) &&
            !(f.sureFeint && HasFeintOpening(play, f, target))
                ? TesseractGear::WindstepExtraFlight * SheikNeedleSpeed : 0.0f);
}

void ArmWindstep(PlayState* play, Fighter& f, EnTest& foe) {
    if (!WindstepAvailable(play, f) || foe.actionFunc != EnTest_SlashDown ||
        foe.skelAnime.curFrame >= 7.0f || !(foe.actor.bgCheckFlags & BGCHECKFLAG_GROUND)) return;
    const f32 distance = Actor_WorldDistXZToActor(&f.actor, &foe.actor);
    if (distance < 32.0f || distance > 55.0f ||
        std::fabs(f.actor.world.pos.y - foe.actor.world.pos.y) > 8.0f) return;
    if (const u32 copy = TesseractGear::WornWindstepCopy()) {
        f.windstep = { &foe.actor, {}, copy, foe.swordTellFrame, 0, 0, -1, false, false };
    }
}

bool WindstepSidestep(PlayState* play, Fighter& f, EnTest& foe) {
    auto& step = f.windstep;
    auto from = f.actor.world.pos;
    from.y += 19.0f;
    CollisionPoly* poly;
    s32 bg;
    const f32 floor = BgCheck_EntityRaycastFloor3(&play->colCtx, &poly, &bg, &from);
    if (!poly || std::fabs(floor - f.actor.world.pos.y) > 1.0f || HazardousFloor(play, poly, bg) ||
        Tesseract_CreatureGroundRooted(play, &f.actor)) return false;
    auto origin = f.actor.world.pos;
    const s16 oldFacing = f.actor.shape.rot.y;
    const s16 flank = Actor_WorldYawTowardActor(&foe.actor, &f.actor);
    for (const s16 turn : { s16(0x4000), s16(-0x4000) }) {
        const s16 angle = flank + turn;
        const Vec3f goal{ origin.x + WindstepDistance * Math_SinS(angle), origin.y,
                          origin.z + WindstepDistance * Math_CosS(angle) };
        if (!Step(play, f.actor, goal, WindstepDistance)) continue;
        if (std::fabs(f.actor.world.pos.y - origin.y) > 1.0f ||
            Math_Vec3f_DistXZ(&f.actor.world.pos, &origin) < 18.0f) {
            f.actor.world.pos = origin;
            f.actor.shape.rot.y = oldFacing;
            continue;
        }
        step.start = f.body.dim;
        step.start.pos = { s16(origin.x), s16(origin.y), s16(origin.z) };
        step.stepFrame = play->gameplayFrames;
        step.stepped = true;
        f.moving = true;
        return true;
    }
    return false;
}

bool UpdateWindstep(PlayState* play, Fighter& f) {
    if (f.windstepCopy && !LiveWindstepNeedle(play, f)) f.windstepCopy = 0;
    auto& step = f.windstep;
    if (!step.copy) return false;
    if (!WindstepAvailable(play, f) || step.copy != TesseractGear::WornWindstepCopy() ||
        f.recovery || f.hitProtection || f.actionStagger || f.actor.colChkInfo.damage ||
        (f.body.base.acFlags & (AC_HIT | AC_BOUNCED)) || !VisibleInRoom(play, step.threat) ||
        !Tesseract_FieldCanTarget(play, step.threat) || step.threat->freezeTimer ||
        play->gameplayFrames - step.tellFrame > 20u) {
        step = {};
        return false;
    }
    auto& foe = *reinterpret_cast<EnTest*>(step.threat);
    if (foe.actionFunc != EnTest_SlashDown || foe.swordTellFrame != step.tellFrame) {
        step = {};
        return false;
    }
    const f32 pose = foe.skelAnime.curFrame;
    if (!step.stepped) {
        if (pose < 4.0f) return false;
        if (pose > 8.0f || foe.meleeWeaponState > 0 || !WindstepSidestep(play, f, foe)) {
            step = {};
            return false;
        }
    } else if (pose >= 11.0f && foe.meleeWeaponState <= 0) {
        // The previous collision pass has cleared the last live downswing blade.
        if (step.witnessed && play->gameplayFrames - foe.swordATFrame == 2u) {
            f.windstepCopy = step.copy;
            f.windstepFrame = play->gameplayFrames;
        }
        step = {};
        return false;
    }
    return true;
}

bool Smoke(PlayState* play, Fighter& f, Actor* feintAlly = nullptr) {
    ShowRelease(f);
    f.animation.releaseSmoke = true;
    Actor_SpawnFloorDustRing(play, &f.actor, &f.actor.world.pos, 18, 6, 3.0f, 300, 30, false);
    if (Tesseract_IsTrialTarget(f.target)) {
        Tesseract_TrialFeint(f.target, &f.actor);
        return false;
    }
    if (WindingUp(f.target) && f.target->id == ACTOR_EN_TEST) {
        const bool sheik = f.kit->id == TESS_RECRUIT_SHEIK && !f.burst && !Tesseract_TrialRunning();
        const bool followup = sheik && (Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_L10) ||
            Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_PERSONAL));
        const bool bait = (IsMasterySignature(f) || (followup && VisibleInRoom(play, f.target))) && CanBait(f, f.target);
        f.target->shape.rot.y = Actor_WorldYawTowardPoint(f.target, &f.actor.world.pos);
        f.target->world.rot.y = f.target->shape.rot.y;
        if (bait || feintAlly) {
            f.recentFeint = 20;
            f.baited = f.target;
            f.feintAlly = feintAlly;
            if (sheik && bait && !feintAlly) ArmWindstep(play, f, *reinterpret_cast<EnTest*>(f.target));
        }
        return bait || feintAlly;
    }
    return false;
}

void OpenForLead(PlayState* play, Fighter& f, Actor* enemy) {
    f.opening = enemy;
    f.openingFrame = play->gameplayFrames;
    Spark(play, enemy->focus.pos, f.kit->color);
}

void ScoutThreat(PlayState* play, Fighter& f) {
    const u8 id = f.kit->id;
    if (id != TESS_RECRUIT_FADO && id != TESS_RECRUIT_KNOW_IT_ALL_BROTHER &&
        id != TESS_RECRUIT_KAEPORA_GAEBORA && id != TESS_RECRUIT_RICHARD &&
        id != TESS_RECRUIT_TRAINING_GROUND_ATTENDANT) return;
    if (Tesseract_TrialRunning() || f.down || f.actionStagger ||
        (f.scoutFrame && play->gameplayFrames - f.scoutFrame < 50)) return;
    auto& lead = GET_PLAYER(play)->actor;
    const float range = (id == TESS_RECRUIT_KAEPORA_GAEBORA ? 360.0f : 240.0f) +
                        (Tesseract_FullPower(id) ? 80.0f : 0.0f);
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (!Tesseract_FieldCanTarget(play, foe) || !foe->draw || ConcealedPoe(foe) ||
            foe->xzDistToPlayer > range || std::fabs(foe->yDistToPlayer) > 100.0f ||
            Actor_WorldDistXZToActor(&f.actor, foe) > range) continue;
        const char* line = nullptr;
        if (id == TESS_RECRUIT_FADO) {
            if (Clear(play, lead.focus.pos, foe->focus.pos)) continue;
            const s16 offset = Actor_WorldYawTowardActor(&lead, foe) - lead.shape.rot.y;
            line = std::abs(static_cast<int>(offset)) > 0x6000 ? "Behind us, past cover!" :
                   offset > 0x1000 ? "Behind cover on the left!" :
                   offset < -0x1000 ? "Behind cover on the right!" : "Behind cover ahead!";
        } else {
            if (!VisibleInRoom(play, foe) || !Clear(play, Origin(f), foe->focus.pos) || foe->freezeTimer) continue;
            if (id == TESS_RECRUIT_KNOW_IT_ALL_BROTHER && WindingUp(foe))
                line = RangedThreat(foe) ? "Incoming! Dodge!" : "Strike coming! Block!";
            if (id == TESS_RECRUIT_RICHARD && (WindingUp(foe) || foe->speedXZ > 1.0f))
                line = "Ruff! Ruff!";
            if (id == TESS_RECRUIT_KAEPORA_GAEBORA && foe->xzDistToPlayer > 100.0f &&
                foe->speedXZ > 0.5f && Actor_IsFacingPlayer(foe, 0x3000) && Grouped(play, foe))
                line = "A pack is closing in!";
            if (id == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT &&
                (Tesseract_HeroBrokeGuard(play, foe) || Tesseract_DaruniaOpenedGuard(foe)))
                line = "Guard broken! Strike now!";
        }
        if (!line || !Tesseract_ScoutWarning(play, &f.actor, id, foe, line)) continue;
        f.scoutFrame = play->gameplayFrames;
        OpenForLead(play, f, foe);
        break;
    }
}

void CheckWoundedFeint(PlayState* play, Fighter& f, Actor* foe) {
    if (!f.feintAlly || f.baited != foe) return;
    if (!FieldActive(play) || f.down || !f.recentFeint || f.burst || Tesseract_TrialRunning() ||
        !IsWoundedFeint(f.kit->id, f.action) ||
        !WoundedFeintAlly(play, f, foe, f.feintAlly)) {
        ClearWoundedFeint(f);
        return;
    }
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    const s16 facing = Actor_WorldYawTowardActor(foe, &f.actor) - foe->shape.rot.y;
    if (stalfos.meleeWeaponState <= 0 || std::abs(static_cast<int>(facing)) > 0x2200) return;
    if (f.kit->id == TESS_RECRUIT_SHEIK) {
        f.feintTarget = foe;
        f.feintFrame = play->gameplayFrames;
        f.sureFeint = false;
    }
    Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_SUPPORT);
    Spark(play, foe->focus.pos, f.kit->color);
    ClearWoundedFeint(f);
}

void CheckFeint(PlayState* play, Fighter& f) {
    if (!f.recentFeint || !f.baited || f.burst || Tesseract_TrialRunning() ||
        !CanReach(play, f, f.baited, 88.0f) || f.baited->id != ACTOR_EN_TEST || f.baited->freezeTimer) {
        return;
    }
    auto& foe = *reinterpret_cast<EnTest*>(f.baited);
    if (foe.actionFunc != EnTest_SlashDown || foe.meleeWeaponState <= 0) return;
    const s16 facing = Actor_WorldYawTowardPoint(&foe.actor, &f.actor.world.pos) - foe.actor.shape.rot.y;
    if (std::abs(static_cast<int>(facing)) > 0x2200) return;
    const bool mastery = IsMasterySignature(f);
    f.feintTarget = &foe.actor;
    f.feintFrame = play->gameplayFrames;
    f.sureFeint = (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_PERSONAL) &&
                  Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_PERSONAL);
    if (f.sureFeint) f.cooldown = std::min(f.cooldown, 4);
    if (mastery) OpenForLead(play, f, &foe.actor);
    else Spark(play, foe.actor.focus.pos, f.kit->color);
    f.recentFeint = 0;
    f.baited = nullptr;
}

bool BreakMagicGuard(Actor* target) {
    return FreshMagicGuard(target) && EnBb_TryBreakGreenGuard(reinterpret_cast<EnBb*>(target));
}

void OpenDispelFollowup(PlayState* play, Fighter& f, Actor* target) {
    f.dispelled = target;
    f.dispelFrame = play->gameplayFrames;
}

void GrantLightReturns(PlayState* play, Fighter& rauru) {
    const u32 copy = rauru.lightReturnsCastCopy;
    rauru.lightReturnsCastCopy = 0;
    rauru.lightReturnsBubble = nullptr;
    if (!copy || !FieldActive(play) || Tesseract_TrialRunning() ||
        TesseractGear::WornLightReturnsCopy() != copy ||
        LivingAlly(play, TESS_RECRUIT_RAURU) != &rauru.actor) return;

    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 candidates[] = { TESS_RECRUIT_NONE, party[0], party[1], TESS_RECRUIT_NAVI };
    Actor* recipient = nullptr;
    u8 recipientId = TESS_RECRUIT_NONE;
    float nearest = 0.0f;
    for (u8 id : candidates) {
        if (id == TESS_RECRUIT_RAURU || id >= TESS_RECRUIT_COUNT) continue;
        TesseractFighterSheet sheet{};
        auto* candidate = NearbyWardAlly(play, rauru, id, sheet);
        if (!candidate || LivingAlly(play, id) != candidate) continue;
        const float distance = Actor_WorldDistXZToActor(&rauru.actor, candidate);
        if (!recipient || distance < nearest) {
            recipient = candidate;
            recipientId = id;
            nearest = distance;
        }
    }
    if (!recipient) return;
    lightReturns = { { recipient, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::LightReturnsTicks },
                      &rauru.actor, copy, play->sceneNum, recipientId };
    Spark(play, recipient->focus.pos, rauru.kit->color);
}

void ObserveLightReturnsBubble(PlayState* play, Fighter& rauru, Actor* bubble) {
    if (!rauru.lightReturnsCastCopy || rauru.lightReturnsBubble) return;
    rauru.lightReturnsBubble = bubble;
    rauru.lightReturnsBubbleFrame = play->gameplayFrames;
}

void FinishLightReturnsBubble(PlayState* play, Actor* bubble) {
    auto* rauru = active[TESS_RECRUIT_RAURU];
    if (!rauru || bubble != rauru->lightReturnsBubble) return;
    const u32 age = play->gameplayFrames - rauru->lightReturnsBubbleFrame;
    if (age <= 1 && Tesseract_FieldCanTarget(play, bubble) && MagicGuardDown(bubble)) {
        GrantLightReturns(play, *rauru);
    } else if (age >= 1 || !Tesseract_FieldCanTarget(play, bubble)) {
        rauru->lightReturnsCastCopy = 0;
        rauru->lightReturnsBubble = nullptr;
    }
}

void CreditHit(Fighter& f);

void LaunchShot(PlayState* play, Fighter& f, Vec3f from, Vec3f aim, float speed) {
    ShowRelease(f, f.kit == &childZeldaKit ? TESS_HERO_COMBAT_BOW : AttackGrip(f));
    const u8 id = f.kit->id;
    const u32 flags = f.attack.info.toucher.dmgFlags;
    const bool brightchannel = !f.burst && !Tesseract_TrialRunning() &&
                               (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI) &&
                               (flags == DMG_ARROW_LIGHT || flags == DMG_MAGIC_LIGHT) &&
                               TesseractGear::EquippedMagicPrefix(id, TesseractGear::MagicPrefix::Brightchannel);
    f.brightchannelTarget = brightchannel ? f.target : nullptr;
    f.shot = f.shotOrigin = from;
    // Both ages use the same earned projectile effects. Feint follow-ups still use physical arrows.
    f.wardNeedleShotCopy = id == TESS_RECRUIT_SHEIK && flags == f.kit->damage && !Tesseract_TrialRunning()
                               ? TesseractGear::WornWardNeedleCopy() : 0;
    if (id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning()) {
        const u32 copy = TesseractGear::WornCrazegripCopy();
        // Only a released interrupt-capable needle commits the attempt. Smoke and canceled windups do not.
        if (copy && flags == f.kit->damage &&
            (IsSheikCasterNeedle(f.action) || f.crazegrip.intentCopy == copy || InterruptibleCast(f.target))) {
            f.crazegrip.shotCopy = copy;
        }
        f.crazegrip.intentCopy = 0;
    }
    const float ratio = speed / std::max(1.0f, Math_Vec3f_DistXYZ(&from, &aim));
    f.velocity = { (aim.x-from.x)*ratio, (aim.y-from.y)*ratio, (aim.z-from.z)*ratio };
    const float range = IsCounterpartTechnique(f) && f.action == TESS_ACTION_L70 ? CounterpartFocusRange :
                        ExpansionRecruit(id) ? WindstepNeedleRange(play, f, f.target, f.action) : f.kit->range;
    f.flight = static_cast<int>(std::ceil(range / speed));
    if (id == TESS_RECRUIT_SHEIK && flags == f.kit->damage && LiveWindstepNeedle(play, f)) {
        f.flight += TesseractGear::WindstepExtraFlight;
        f.windstepCopy = 0;
    }
}

bool LiveSharedWell(PlayState* play, const Fighter& rauru) {
    const auto& well = rauru.sharedWell;
    return well.ticks && !Tesseract_TrialRunning() && !play->roomCtx.status && !play->transitionTrigger &&
           !play->transitionMode && LivingAlly(play, TESS_RECRUIT_RAURU) == &rauru.actor &&
           LivingAlly(play, well.recipientId) == well.recipient &&
           TesseractGear::WornSharedWellCopy() == well.copy;
}

void StartCuccoRush(PlayState* play, Fighter& f) {
    f.cuccoRush = {};
    Vec3f from = Origin(f);
    Vec3f to = f.target->focus.pos;
    f.cuccoRush.start = from;
    f.cuccoRush.step = { (to.x - from.x) / 10.0f, (to.y - from.y) / 10.0f, (to.z - from.z) / 10.0f };
    f.cuccoRush.ticks = 15;
    Sfx_PlaySfxCentered(NA_SE_EV_CHICKEN_CRY_A);
}

bool ApplyFieldSupport(PlayState* play, Fighter& f, const RecruitAidCast& cast, const RecruitAid& aid) {
    switch (cast.kind) {
        case RecruitAidKind::TrialHeal:
            return ApplyRecruitAid(play, aid, cast.strength);
        case RecruitAidKind::Rally:
        case RecruitAidKind::Dispatch:
            return Tesseract_RecruitSlow(play, aid.id, true);
        case RecruitAidKind::Cleanse: {
            const bool poison = Tesseract_RecruitPoison(play, aid.id, true);
            const bool slow = (!poison || cast.strength > 1) && Tesseract_RecruitSlow(play, aid.id, true);
            return poison || slow;
        }
        case RecruitAidKind::Remedy:
            if (!Tesseract_RecruitPoison(play, aid.id, true)) return false;
            if (cast.strength) ApplyRecruitAid(play, aid, cast.strength);
            return true;
        case RecruitAidKind::Potion:
            return PouchReady(play) && Tesseract_UseRedPotion(play, f.kit->id, aid.id);
        case RecruitAidKind::Tempo:
            if (Fighter* ally = active[aid.id]; ally && ally->windup > 1 && !ally->actionStagger) {
                ally->windup = std::max(1, ally->windup - cast.strength);
                return true;
            }
            return false;
        case RecruitAidKind::Bubble:
        case RecruitAidKind::Anchor:
        case RecruitAidKind::Mixture: {
            auto& grants = f.recruitProtection;
            auto slot = std::find_if(grants.begin(), grants.end(), [&](const RecruitProtection& ward) {
                return !AidProtectionLive(play, f, ward);
            });
            if (slot == grants.end()) return false;
            *slot = { aid.ally, nullptr, play->gameplayFrames, 0, aid.id, cast.ticks, TESS_AFFINITY_COUNT,
                      cast.strength, f.burst, false };
            if (cast.kind == RecruitAidKind::Anchor) f.guarding = cast.ticks;
            return true;
        }
        default:
            return false;
    }
}

void ReleaseFieldSupport(PlayState* play, Fighter& f, const RecruitAidCast& cast) {
    const u8 id = f.kit->id;
    if (!ReadyRecruitAid(play, f, f.action, f.target, f.burst)) return;
    if (cast.kind == RecruitAidKind::Swarm) {
        StartCuccoRush(play, f);
    } else {
        u64 helped = 0;
        u8 first = TESS_RECRUIT_NONE;
        for (int i = 0; i < cast.limit; ++i) {
            const auto aid = PlanSupport(play, f, cast, helped);
            const u16 cost = i == 0 || cast.kind == RecruitAidKind::Remedy ? cast.mana : 0;
            if (!aid.ally || (cost && !Tesseract_TrySpendMana(id, cost))) break;
            if (!ApplyFieldSupport(play, f, cast, aid)) {
                if (cost) Tesseract_RestoreMana(id, cost);
                break;
            }
            if (!helped) first = aid.id;
            helped |= 1ULL << aid.id;
            Spark(play, aid.ally->focus.pos, f.kit->color);
        }
        if (!helped) return;
        f.animation.aid = { helped, play->gameplayFrames, play->roomCtx.curRoom.num, cast.kind, first, false };
        // Protection earns its field contribution when it actually changes a hit.
        if (!f.burst && !cast.ticks) Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
        Tesseract_TrialEvent(id, TESS_TRIAL_COMPANION_SUPPORT, f.target);
    }
    ShowRelease(f);
    f.cooldown = f.action == TESS_ACTION_L55 ? f.kit->cooldown / 2 : f.kit->cooldown;
    f.signatureCooldown = f.cooldown + (f.action == TESS_ACTION_L100 ? 60 : 20);
}

void Fire(PlayState* play, Fighter& f) {
    const u8 id = f.kit->id;
    if (ExpansionRecruit(id)) {
        if ((!f.burst && !Tesseract_CanUseTechnique(id, f.action)) ||
            (f.recruitRevealOrder && !ConcealedPoe(f.target)) ||
            (f.recruitSlowOrder && !FindRecruitAid(play, f, true).ally)) return;
        if (id == TESS_RECRUIT_DAMPE && f.action == TESS_ACTION_L10 && !f.burst &&
            !Tesseract_TrialRunning() && f.target->id == ACTOR_EN_POH &&
            !GraveStrikeLanternBonus(play, f, f.target)) return;
        if (!Tesseract_TrialRunning() && id == TESS_RECRUIT_SKULLTULA_FAMILY && RecruitFinisher(f)) {
            const auto aid = FindRecruitAid(play, f, true);
            if (aid.ally && Actor_WorldDistXZToActor(&f.actor, aid.ally) <= 83.0f &&
                Tesseract_RecruitSlow(play, aid.id, true)) {
                f.freedAlly = aid.id;
                f.ward = f.burst ? 75 : Tesseract_FullPower(id) ? 50 : 30;
                Spark(play, aid.ally->focus.pos, f.kit->color);
                if (!f.burst) Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            }
        }
        const auto cast = AidCast(id, f.action, f.burst);
        if (cast.kind != RecruitAidKind::None) {
            ReleaseFieldSupport(play, f, cast);
            return;
        }
        if (!f.burst && id == TESS_RECRUIT_MALON && f.action == TESS_ACTION_L25) {
            Actor* ally = RallyRetreat(play, f, *f.target);
            if (!ally) return;
            const float danger = Actor_WorldDistXZToActor(f.target, ally);
            Vec3f goal = GET_PLAYER(play)->actor.world.pos;
            const Vec3f start = ally->world.pos;
            const s16 yaw = ally->shape.rot.y;
            if (!Step(play, *ally, goal, 22.0f)) return;
            if (Actor_WorldDistXZToActor(f.target, ally) <= danger) {
                ally->world.pos = start;
                ally->shape.rot.y = yaw;
                return;
            }
            ShowRelease(f);
            Spark(play, ally->world.pos, f.kit->color);
            f.cooldown = f.kit->cooldown;
            f.signatureCooldown = f.cooldown + 20;
            Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            return;
        }
        if (!f.burst && id == TESS_RECRUIT_DAMPE && f.action == TESS_ACTION_L25) {
            if (!CanBait(f, f.target)) return;
            const s16 yaw = Actor_WorldYawTowardPoint(f.target, &f.actor.world.pos);
            if (std::abs(static_cast<s16>(f.target->shape.rot.y - yaw)) < 0x1000) return;
            f.target->shape.rot.y = f.target->world.rot.y = yaw;
            ShowRelease(f);
            f.animation.releaseLantern = true;
            Spark(play, Origin(f), f.kit->color);
            f.cooldown = f.kit->cooldown;
            f.signatureCooldown = f.cooldown + 20;
            Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            return;
        }
        if (RecruitReveal(id, f.action) && ConcealedPoe(f.target)) {
            auto& poe = *reinterpret_cast<EnPoh*>(f.target);
            poe.visibilityTimer = 1;
            if (id == TESS_RECRUIT_DAMPE) {
                f.lanternTarget = f.target;
                f.lanternFrame = play->gameplayFrames;
                f.lanternPending = true;
                f.lanternExtension = TesseractGear::WearsGraveLantern();
            }
            ShowRelease(f);
            f.animation.releaseLantern = true;
            Spark(play, f.target->focus.pos, f.kit->color);
            f.cooldown = f.kit->cooldown;
            f.signatureCooldown = f.cooldown + 20;
            if (!f.burst) Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            return;
        }
        if (RecruitRoll(id, f.action, f.burst)) {
            const float speed = f.burst || id == TESS_RECRUIT_ROLLING_GORON ? 18.0f : 12.0f;
            f.moving = RecruitStep(play, f, f.target->world.pos, speed);
            if (f.moving) Collider_UpdateCylinder(&f.actor, &f.body);
        }
    }
    const bool counterpart = IsCounterpartTechnique(f);
    if (counterpart && !CounterpartOrderTarget(play, f, f.target, f.action, f.action == TESS_ACTION_L40)) return;
    const bool forgeFollowup = BiggoronField(f) && f.forge.phase == ForgePhase::Windup;
    const bool focusedCleave = BiggoronField(f) && (BiggoronReaction(f.action) || f.action == TESS_ACTION_L100);
    if (forgeFollowup && (!Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL) || !ForgeFollowupTarget(play, f, f.target))) {
        f.forge = {};
        return;
    }
    if (focusedCleave && (!Tesseract_CanUseTechnique(id, f.action) || !BiggoronOrderTarget(play, f, f.target, f.action))) {
        return;
    }
    if (BiggoronField(f) && f.action == TESS_ACTION_L40 && !Tesseract_CanUseTechnique(id, f.action)) return;
    const bool guardSweep = IsGuardSweep(f);
    if (guardSweep) {
        if (!Tesseract_CanUseTechnique(id, f.action)) return;
        f.guardSweep = SelectGuardSweep(play, f, f.target, true);
        if (!f.guardSweep.ally) return;
        f.guardSweep.releaseFrame = play->gameplayFrames;
    }
    const bool nabooruField = id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning();
    const bool mirrorReturn = nabooruField && IsMirrorReturn(f.action);
    const bool riposte = nabooruField && f.action == TESS_ACTION_L55;
    const bool shieldStance = nabooruField && f.action == TESS_ACTION_L70;
    if (mirrorReturn || riposte || shieldStance) {
        if (!Tesseract_CanUseTechnique(id, f.action) || !VisibleInRoom(play, f.target)) return;
        if (mirrorReturn) {
            f.mirrorProjectile = IncomingMirrorFire(play, f, f.target);
            if (!f.mirrorProjectile) return;
            if (EquippedArtifact(id, ArtifactEffect::TwinReflection) &&
                !MirrorReturnTarget(play, f, f.mirrorProjectile->world.pos)) {
                f.mirrorProjectile = nullptr;
                return;
            }
        }
        if (riposte && (f.recovery || f.target != f.heavyBlock || !CanReach(play, f, f.target, f.kit->range))) return;
        if (shieldStance) {
            if (!CanReach(play, f, f.target, ShieldStanceRange)) return;
            f.shieldStance = SelectShieldStance(play, f);
            if (!f.shieldStance.ticks) return;
        }
    }
    const bool impaTechnique = IsImpaFieldTechnique(f);
    Actor* feintAlly = nullptr;
    if (!f.burst && !Tesseract_TrialRunning() && IsWoundedFeint(id, f.action)) {
        feintAlly = WoundedFeintAlly(play, f, f.target);
        if (!feintAlly) return;
    }
    const bool sheikTechnique = IsSheikFieldTechnique(f);
    if (sheikTechnique) {
        if (!Tesseract_CanUseTechnique(id, f.action) || !SheikTechniqueTarget(play, f, f.target, f.action)) return;
        if (f.action == TESS_ACTION_L100 && !SecondNeedleTarget(play, f, f.target)) return;
        f.twinSecond = false;
    }
    Vec3f first{}, second{};
    if (impaTechnique && (Math_Vec3f_DistXYZ(&f.actor.world.pos, &f.impaActionPosition) > 4.0f ||
        !Tesseract_CanUseTechnique(id, f.action) ||
        !ImpaTechniqueReady(play, f, f.target, f.action, first, second, 2))) return;
    const bool waterAttack = id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning() &&
                             IsRutoWaterAttack(f.action);
    if (waterAttack && !RutoWaterTarget(play, f, f.target)) return;
    AllyWard ward{};
    if (!f.burst && !Tesseract_TrialRunning() && IsNaviAllyWard(id, f.action)) {
        if (!VisibleInRoom(play, f.target)) return;
        ward = SelectNaviWard(play, f, f.action);
        if (!ward.ticks) return;
    }
    if (id == TESS_RECRUIT_RAURU && !f.burst && !Tesseract_TrialRunning()) {
        if ((IsRauruWard(id, f.action) || IsDispelShot(f.action) ||
             f.action == TESS_ACTION_L55 || f.action == TESS_ACTION_L100) &&
            !Tesseract_CanUseTechnique(id, f.action)) return;
        if (IsRauruWard(id, f.action)) {
            if (!RauruWardThreat(play, f.target, f.action)) return;
            ward = SelectRauruWard(play, f, f.action);
            if (!ward.ticks) return;
        }
        if ((IsDispelShot(f.action) || f.action == TESS_ACTION_L100) && !FreshMagicGuard(f.target)) return;
        if (f.action == TESS_ACTION_L55 && !CanFollowDispel(play, f, f.target)) return;
    }
    if (IsFocusedMark(f) && (!Tesseract_CanUseTechnique(id, f.action) ||
        (f.focusedMarkLocked && f.target != GET_PLAYER(play)->focusActor) ||
        !CanReach(play, f, f.target, f.kit->range) || !FocusedMarkThreat(play, f.target, true))) return;
    // An ally can leave danger or lose safe footing during Ruto's windup.
    RescueLine rescue;
    if (id == TESS_RECRUIT_RUTO && f.action == TESS_ACTION_L10) {
        rescue = PlanRescueLine(play, f.target);
        if (!rescue.ally) return;
    }
    const int mana = f.burst ? 0 : ManaCost(id, f.action);
    u32 thirdCupCopy = 0;
    if (mana) {
        if (!Tesseract_TrySpendMana(id, mana)) return;
        const bool support = IsRauruWard(id, f.action) ||
                             (id == TESS_RECRUIT_RUTO && (f.action == TESS_ACTION_L10 || f.action == TESS_ACTION_L55));
        if (support && mana > TesseractGear::ThirdCupManaRefund && !Tesseract_TrialRunning()) {
            if (const auto* cup = TesseractGear::WornThirdCup(id)) thirdCupCopy = cup->id;
        }
        if (IsCaster(id)) Tesseract_CreatureCastCommitted(play, id);
    }
    f.cinderBank.shotCopy = 0;
    RecordGuardbrandCompanionCast(play, f, mana);
    if (id == TESS_RECRUIT_RAURU) {
        auto& cast = markedFocusCasts[id];
        cast = {};
        if (mana >= TesseractGear::MarkedFocusRefund && !Tesseract_TrialRunning() &&
            (f.action == TESS_ACTION_PERSONAL || f.action == TESS_ACTION_L55)) {
            if (const u32 copy = TesseractGear::WornMarkedFocusCopy(id)) {
                cast = { &f.actor, play->gameplayFrames, copy, play->roomCtx.curRoom.num };
            }
        }
    }
    if (id == TESS_RECRUIT_RAURU) {
        f.lightReturnsCastCopy = (mana || f.burst || IsRadiantShot(f)) && !Tesseract_TrialRunning()
                                     ? TesseractGear::WornLightReturnsCopy() : 0;
        f.lightReturnsBubble = nullptr;
    }
    f.credited = false;
    f.brightchannelTarget = nullptr;
    Vec3f from = Origin(f);
    Vec3f aim = f.target->focus.pos;
    f.actor.shape.rot.y = Math_Vec3f_Yaw(&from, &aim);
    f.inspectionRecovery = false;
    // An older Sun Mirror can still be visible when a new action replaces its recovery.
    f.guardDrawback = {};
    f.answerGuardCopy = 0;
    f.cooldown = f.kit->cooldown - (f.cleanLanding ? 8 : 0);
    if (ExpansionRecruit(id) && f.action == TESS_ACTION_L70) f.cooldown = std::max(8, f.cooldown - 12);
    f.protectRecovery = false;
    f.cleanLanding = false;
    if (f.signature) {
        f.signatureCooldown = f.cooldown + 20;
    }
    if (ward.ticks) {
        ShowRelease(f);
        if (mana && IsRauruWard(id, f.action) && f.sharedWell.ticks) {
            if (LiveSharedWell(play, f) && ward.charges[0].ally == f.sharedWell.recipient &&
                ward.charges[0].id == f.sharedWell.recipientId) {
                ward.ticks += TesseractGear::SharedWellWardTicks;
            }
            f.sharedWell = {};
        }
        ward.thirdCupCopy = thirdCupCopy;
        if (mana && id == TESS_RECRUIT_NAVI && ward.aegis) {
            ward.measuredStorm.copy = TesseractGear::WornMeasuredStormCopy();
        }
        ward.wardingBell = mana && id == TESS_RECRUIT_RAURU && f.action == TESS_ACTION_L40 &&
                           TesseractGear::WornWardingBell(id);
        if (mana && id == TESS_RECRUIT_RAURU) {
            ward.breakwaterCopy = TesseractGear::WornBreakwaterCopy(id);
            ward.secondWatchCopy = TesseractGear::WornSecondWatchCopy();
            const auto& charge = ward.charges[0];
            TesseractFighterSheet sheet{};
            if (const u32 copy = TesseractGear::WornOpenPalmCopy();
                copy && NearbyWardAlly(play, f, charge.id, sheet) == charge.ally && sheet.currentHp <= sheet.hp / 2) {
                ward.openPalmCopy = copy;
            }
        }
        if (!ward.aegis) ward.borrowed = BorrowedShieldFor(play, ward.charges[0].id);
        if (id == TESS_RECRUIT_RAURU) f.spellWard = ward;
        else f.naviWard = ward;
        if (mana && id == TESS_RECRUIT_RAURU && f.action == TESS_ACTION_L40) CreditSharedBreath(play, f);
        u64 recipients = 0;
        for (const auto& charge : ward.charges) {
            if (!charge.ally) continue;
            recipients |= 1ULL << charge.id;
            Spark(play, charge.ally->focus.pos, f.kit->color);
        }
        f.animation.aid = { recipients, play->gameplayFrames, play->roomCtx.curRoom.num, RecruitAidKind::None, 0, false };
        return;
    }
    f.attack.info.toucher.dmgFlags = f.kit->damage;
    if (id == TESS_RECRUIT_BUSINESS_SCRUB && RecruitFinisher(f) &&
        !Tesseract_TrialRunning() && WindingUp(f.target)) {
        f.attack.info.toucher.dmgFlags = DMG_DEKU_NUT;
    }
    f.forgedHorizonContact = false;
    f.horizonHit = {};
    if (BiggoronField(f) && f.action == TESS_ACTION_L25 && EquippedArtifact(id, ArtifactEffect::ForgeDoor)) {
        f.forgeBarrierTicks = 12;
        Spark(play, from, f.kit->color);
    }
    if (guardSweep) {
        const Vec3f peer = f.guardSweep.hits[1].foe->world.pos;
        const Vec3f primary = f.target->world.pos;
        aim = { (primary.x + peer.x) * 0.5f, (primary.y + peer.y) * 0.5f + 25.0f,
                (primary.z + peer.z) * 0.5f };
        SubmitHit(play, f, aim, GuardSweepRadius, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    if (forgeFollowup || focusedCleave) {
        if (forgeFollowup) {
            f.forge.phase = ForgePhase::Swing;
            f.forge.frame = play->gameplayFrames;
        } else if (f.action == TESS_ACTION_L100) {
            // The native giant-sword jump entry supplies the overhead damage response.
            f.attack.info.toucher.dmgFlags = DMG_JUMP_GIANT;
            Vec3f above = aim;
            above.y += QuarryOverheadHeight;
            Spark(play, above, f.kit->color);
            aim.y += 8.0f;
        }
        SubmitHit(play, f, aim, 18, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    // Stalfos ignore seed impacts. The earned physical strikes use native arrow and blade responses.
    if (id == TESS_RECRUIT_SHEIK && (sheikTechnique || (f.action == TESS_ACTION_BASIC && !Tesseract_TrialRunning())) &&
        PhysicalFeintArrow(play, f, f.target, f.action)) {
        f.attack.info.toucher.dmgFlags = DMG_ARROW_NORMAL;
    }
    if (riposte) {
        f.heavyBlock = nullptr;
        aim.y = f.target->world.pos.y + 25.0f;
        SubmitHit(play, f, aim, 19, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    if (impaTechnique) {
        switch (f.action) {
            case TESS_ACTION_L40:
                MoveImpa(f, first);
                ShowRelease(f);
                f.actor.shape.rot.y = Actor_WorldYawTowardActor(&f.actor, f.target);
                f.evade = 7;
                f.flanked = nullptr;
                Spark(play, Origin(f), f.kit->color);
                return;
            case TESS_ACTION_L55:
                Smoke(play, f, feintAlly);
                return;
            case TESS_ACTION_L70:
                SubmitHit(play, f, first, 16, StrikeBearing::Melee);
                Spark(play, first, f.kit->color);
                return;
            case TESS_ACTION_L100:
                f.interceptSecond = false;
                f.interceptLocked = GET_PLAYER(play)->focusActor == f.target;
                f.interceptHit = {};
                f.impaActionPosition = first;
                f.interceptEnd = { second.x - f.target->world.pos.x, 0.0f, second.z - f.target->world.pos.z };
                ImpaIntercept(play, f, first);
                return;
        }
    }
    if (sheikTechnique && f.action == TESS_ACTION_L70) {
        Smoke(play, f, feintAlly);
        return;
    }
    if (sheikTechnique && f.action == TESS_ACTION_L40) {
        f.attack.info.toucher.dmgFlags = DMG_SLASH_MASTER;
        SubmitHit(play, f, aim, 16, StrikeBearing::Melee);
        Spark(play, aim, f.kit->color);
        return;
    }
    // Use the native non-elemental projectile damage response for Ruto's water hits.
    if (waterAttack) f.attack.info.toucher.dmgFlags = DMG_ARROW_NORMAL;
    // Let enemies interpret their native elemental, grapple and weapon damage types.
    if (id == TESS_RECRUIT_COUNTERPART && LINK_IS_CHILD) {
        f.attack.info.toucher.dmgFlags = DMG_SLASH_KOKIRI;
    }
    if (mirrorReturn || shieldStance || IsGuardTechnique(f)) {
        f.animation.releaseClip = nullptr;
        if (id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning()) {
            ShowRelease(f);
            f.spellWard = {};
            f.spellWard.ticks = 65;
            f.spellWard.thirdCupCopy = thirdCupCopy;
            if (mana && f.action == TESS_ACTION_L55) {
                f.spellWard.breakwaterCopy = TesseractGear::WornBreakwaterCopy(id);
            }
        } else if (id == TESS_RECRUIT_NAVI || id == TESS_RECRUIT_RUTO) {
            ShowRelease(f);
            f.ward = f.action == TESS_ACTION_L100 ? 110 : 65;
        } else {
            f.guarding = f.burst ? 58 : shieldStance ? f.shieldStance.ticks : 23;
            if (IsRecruitGuard(f)) {
                f.recruitGuardContact = {};
                f.recruitGuardUsed = false;
                if (!Tesseract_TrialRunning() && !f.burst) {
                    if (id == TESS_RECRUIT_MEDIGORON || id == TESS_RECRUIT_PIERRE) f.guarding = 34;
                    if (id == TESS_RECRUIT_CARPENTER_BOSS) f.guarding = 44;
                    if (f.action == TESS_ACTION_PERSONAL) f.guarding += 6;
                    if (Mastered(id)) f.guarding += 10;
                }
            }
            if (ExpansionRecruit(id) && Tesseract_FullPower(id)) f.guarding += 8;
            f.cityWallGuardBonus = !shieldStance && !mirrorReturn && PlainCityWallGuard(f) ?
                                       Tesseract_TakeCityWallGuard(play, id, f.actor) : 0;
            f.guarding += f.cityWallGuardBonus;
            if (id == TESS_RECRUIT_NABOORU && !Tesseract_TrialRunning()) {
                BeginForgeRingGuard(play, f);
                f.answerGuardCopy = TesseractGear::WornWardensAnswerCopy();
                f.guardDrawback.hollow = TesseractGear::WornHollowGuardCopy();
                f.guardDrawback.broken = TesseractGear::WornBrokenRhythmCopy();
                f.guardDrawback.shieldFrame = play->gameplayFrames - 1;
                const auto copy = TesseractGear::WornWatchfulFriendCopy();
                if (copy && !LiveWatchfulFriend(play)) {
                    watchfulFriend = {};
                    watchfulFriend.wearer = &f.actor;
                    watchfulFriend.copy = copy;
                    watchfulFriend.scene = play->sceneNum;
                    watchfulFriend.room = play->roomCtx.curRoom.num;
                    watchfulFriend.shieldFrame = play->gameplayFrames - 1;
                }
            }
            if (f.keptVow.copy && !f.keptVow.ticks) {
                if (f.burst && LiveKeptVow(play, f)) f.keptVow.installed = true;
                else f.keptVow = {};
            }
            if (id == TESS_RECRUIT_NABOORU && !f.burst && f.temperedGuard && Mastered(id)) {
                f.temperedGuard = 0;
                f.guarding += 10;
            }
        }
        Spark(play, from, f.kit->color);
        if (shieldStance) {
            f.shieldStance.ticks = f.guarding;
            CommitForgeRing(play, f);
            f.shieldStance.shieldRelayCopy = TesseractGear::WornShieldRelayCopy();
            f.shieldStance.shieldRelayFrame = play->gameplayFrames;
            for (const auto& charge : f.shieldStance.charges) {
                if (charge.ally) Spark(play, charge.ally->focus.pos, f.kit->color);
            }
        }
        return;
    }
    if ((id == TESS_RECRUIT_SHEIK && f.signature && !sheikTechnique) ||
        (id == TESS_RECRUIT_IMPA && f.action == TESS_ACTION_L25)) {
        // A baited swing stays intact so the enemy can commit to the decoy.
        if (Smoke(play, f) && id == TESS_RECRUIT_SHEIK) return;
    }
    if (rescue.ally) {
        Actor* ally = rescue.ally;
        const u8 other = rescue.id;
        ApplyStep(*ally, rescue.landing);
        ShowRelease(f);
        f.animation.aid = { 1ULL << other, play->gameplayFrames, play->roomCtx.curRoom.num,
                            RecruitAidKind::Rescue, other, false };
        bool showGearEffect = Tesseract_GrantRescueLineGrip(play, other, ally);
        const u32 answeredCallCopy = mana && !Tesseract_TrialRunning() ? TesseractGear::WornAnsweredCallCopy() : 0;
        TesseractFighterSheet rescued{};
        if (answeredCallCopy && Tesseract_GetFighterSheet(other, &rescued) && rescued.currentHp > 0 &&
            2 * rescued.currentHp < rescued.hp) {
            f.answeredCall = { answeredCallCopy, play->gameplayFrames, play->sceneNum,
                               play->roomCtx.curRoom.num, TesseractGear::AnsweredCallActiveTicks };
            showGearEffect = true;
        }
        if (!Tesseract_TrialRunning() && TesseractGear::WornSafePassage()) {
            const FieldResistanceGrant grant{ ally, play->gameplayFrames, play->roomCtx.curRoom.num,
                                              TesseractGear::SafePassageTicks };
            if (LiveFieldResistance(play, other, grant)) {
                safePassage[other] = grant;
                showGearEffect = true;
            }
        }
        if (showGearEffect) Spark(play, ally->focus.pos, f.kit->color);
        Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
        CreditThirdCup(id, thirdCupCopy);
        ProtectedAlly(f);
        return;
    }
    if (id == TESS_RECRUIT_RAURU && f.action == TESS_ACTION_L100) {
        if (!BreakMagicGuard(f.target)) return;
        ShowRelease(f);
        ObserveLightReturnsBubble(play, f, f.target);
        RevealDispelWeakness(play, f, f.target);
        Spark(play, aim, f.kit->color);
        OpenDispelFollowup(play, f, f.target);
        CreditHit(f);
        for (int angle = 0; angle < 0x10000; angle += 0x2000) {
            const s16 direction = static_cast<s16>(angle);
            const Vec3f edge{ aim.x + Math_SinS(direction) * DispellingCircleRadius, aim.y,
                              aim.z + Math_CosS(direction) * DispellingCircleRadius };
            if (Clear(play, aim, edge)) Spark(play, edge, f.kit->color);
        }
        for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
            if (foe != f.target && Tesseract_FieldCanTarget(play, foe) && FreshMagicGuard(foe) &&
                Math_Vec3f_DistXYZ(&aim, &foe->focus.pos) <= DispellingCircleRadius &&
                Clear(play, aim, foe->focus.pos) && BreakMagicGuard(foe)) {
                ObserveLightReturnsBubble(play, f, foe);
                RevealDispelWeakness(play, f, foe);
                Spark(play, foe->focus.pos, f.kit->color);
            }
        }
        return;
    }
    if (waterAttack && f.action == TESS_ACTION_L100) {
        SubmitHit(play, f, aim, CurrentSweepRadius);
        for (Actor* foe : f.tethered) {
            if (RutoSweepTarget(play, f, foe)) Spark(play, foe->focus.pos, f.kit->color);
        }
        return;
    }
    if (f.attack.info.toucher.dmgFlags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT)) {
        Tesseract_CreatureLightAttack(play, id, &f.actor);
    }
    if ((f.burst || f.action == TESS_ACTION_L100) && (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI ||
                                                       id == TESS_RECRUIT_RUTO)) {
        SubmitHit(play, f, aim, 84);
        Spark(play, aim, f.kit->color);
        return;
    }
    const bool coverSpear = id == TESS_RECRUIT_HYRULE_GUARD && f.action == TESS_ACTION_BASIC &&
                            f.recruitGuardUsed && f.recentBlock && f.target == f.blockedThreat;
    const bool scoutSpear = !f.burst && BasicScoutSpear(id, f.action);
    if (coverSpear || scoutSpear) {
        // Use the native physical damage response. The narrow forward contact is the spear thrust.
        f.attack.info.toucher.dmgFlags = id == TESS_RECRUIT_COUNTERPART && LINK_IS_CHILD ? DMG_SLASH_KOKIRI : DMG_SLASH_MASTER;
        const float range = scoutSpear ? ScoutSpearRange : f.kit->range;
        const float reach = std::min(range - 16.0f, Actor_WorldDistXZToActor(&f.actor, f.target));
        from.x += Math_SinS(f.actor.shape.rot.y) * reach;
        from.z += Math_CosS(f.actor.shape.rot.y) * reach;
        SubmitHit(play, f, from, 18, StrikeBearing::Melee);
        Spark(play, from, f.kit->color);
        return;
    }
    if (counterpart && f.action == TESS_ACTION_L70) {
        f.attack.info.toucher.dmgFlags = DMG_ARROW_NORMAL;
        LaunchShot(play, f, from, aim, CounterpartFocusSpeed);
        return;
    }
    if (EponaHindKick(f, f.action, f.burst)) {
        f.actor.shape.rot.y = Actor_WorldYawTowardActor(&f.actor, f.target);
        const Vec3f hooves = EponaKickContact(f);
        constexpr int Radius = 25;
        constexpr int HalfHeight = 9;
        Vec3f hit = hooves;
        hit.y = std::clamp(hit.y, from.y - Radius + HalfHeight, from.y + Radius - HalfHeight);
        SubmitHit(play, f, hit, Radius, StrikeBearing::Melee, HalfHeight);
        Spark(play, hooves, f.kit->color);
        return;
    }
    if (f.kit->range < 100) {
        if (id == TESS_RECRUIT_COUNTERPART) {
            static f32 linkPitch = 1.0f, linklePitch = 1.122462f;
            Audio_PlaySfxGeneral(LINK_IS_CHILD ? NA_SE_VO_LI_SWORD_N_KID : NA_SE_VO_LI_SWORD_N, &f.actor.projectedPos,
                                 4, gSaveContext.ship.tesseract.lead == TESS_LEAD_LINK ? &linklePitch : &linkPitch,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        }
        const float range = ExpansionRecruit(id) ? WindstepNeedleRange(play, f, f.target, f.action) : f.kit->range;
        float reach = std::min(range - 16, Actor_WorldDistXZToActor(&f.actor, f.target));
        from.x += Math_SinS(f.actor.shape.rot.y) * reach;
        from.z += Math_CosS(f.actor.shape.rot.y) * reach;
        const int radius = f.burst || (f.action == TESS_ACTION_L100 && !counterpart) ? 62 :
                           id == TESS_RECRUIT_BIGGORON ? 42 : 25;
        SubmitHit(play, f, from, radius, StrikeBearing::Melee);
        Spark(play, from, f.kit->color);
        return;
    }
    if (id == TESS_RECRUIT_RAURU && f.action == TESS_ACTION_L55) f.dispelled = nullptr;
    float speed = sheikTechnique && f.action == TESS_ACTION_L55 ? 56.0f :
                        sheikTechnique && f.action == TESS_ACTION_L25 ? 42.0f : id == TESS_RECRUIT_SHEIK ? SheikNeedleSpeed : 20.0f;
    if (ExpansionRecruit(id) && !f.burst && Tesseract_FullPower(id)) speed *= 1.2f;
    ReleaseCinderShot(play, f);
    LaunchShot(play, f, from, aim, speed);
}

void TickShot(PlayState* play, Fighter& f) {
    Vec3f next{ f.shot.x + f.velocity.x, f.shot.y + f.velocity.y, f.shot.z + f.velocity.z };
    if (!Clear(play, f.shot, next)) {
        f.flight = 0;
        return;
    }
    --f.flight;
    f.shot = next;
    Spark(play, next, f.kit->color);
    const int radius = f.kit->id == TESS_RECRUIT_NABOORU && f.action == TESS_ACTION_L100 ? 8 : 14;
    SubmitHit(play, f, next, radius, StrikeBearing::Projectile);
}

Vec3f CuccoRushPoint(const Fighter& f, int step) {
    const auto& rush = f.cuccoRush;
    return { rush.start.x + rush.step.x * step, rush.start.y + rush.step.y * step,
             rush.start.z + rush.step.z * step };
}

bool CuccoRushBody(const Collider& receiver) {
    if (receiver.acFlags & (AC_HARD | AC_NO_DAMAGE)) return false;
    switch (receiver.actor->id) {
        case ACTOR_EN_TITE: return &receiver == &reinterpret_cast<const EnTite*>(receiver.actor)->collider.base;
        case ACTOR_EN_TEST: return &receiver == &reinterpret_cast<const EnTest*>(receiver.actor)->bodyCollider.base;
        case ACTOR_EN_WF: {
            const auto* wolf = reinterpret_cast<const EnWf*>(receiver.actor);
            return &receiver == &wolf->colliderCylinderBody.base || &receiver == &wolf->colliderCylinderTail.base;
        }
        default: return false;
    }
}

void TickCuccoRush(PlayState* play, Fighter& f) {
    auto& rush = f.cuccoRush;
    const int step = 16 - rush.ticks;
    Vec3f point = CuccoRushPoint(f, step);
    if (!Clear(play, CuccoRushPoint(f, step - 1), point)) {
        rush = {};
        return;
    }
    --rush.ticks;
    SkelAnime_Update(&f.auxiliarySkel);
    Spark(play, point, f.kit->color);
    if (rush.count >= rush.contacted.size()) return;
    float nearest = 53.0f;
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (!CuccoSwarmTarget(play, foe) || !Clear(play, point, foe->focus.pos) ||
            std::find(rush.contacted.begin(), rush.contacted.end(), foe) != rush.contacted.end()) continue;
        const float distance = Math_Vec3f_DistXYZ(&point, &foe->focus.pos);
        if (distance < nearest) {
            nearest = distance;
            rush.target = foe;
        }
    }
    if (!rush.target) return;
    f.shot = point;
    f.attack.info.toucher.dmgFlags = DMG_DEKU_NUT;
    f.attack.info.toucher.damage = 0;
    f.attack.info.toucher.effect = 0;
    SubmitHit(play, f, point, 38, StrikeBearing::Projectile);
}

void CreditHit(Fighter& f) {
    if (f.credited) {
        return;
    }
    f.credited = true;
    if (IsShadowPass(f)) return;
    const int id = f.kit->id;
    if (IsSheikFieldTechnique(f) && f.action == TESS_ACTION_L100) {
        if (!f.twinSecond) {
            Tesseract_RecordContribution(id, TESS_OUTCOME_HIT);
            f.follow = 4;
        }
        return;
    }
    if (IsTwinIntercept(f)) {
        if (!f.interceptSecond) Tesseract_RecordContribution(id, TESS_OUTCOME_HIT);
        return;
    }
    if (!f.burst) {
        Tesseract_RecordContribution(id, TESS_OUTCOME_HIT);
    }
    if ((id == TESS_RECRUIT_IMPA || id == TESS_RECRUIT_SHEIK || id == TESS_RECRUIT_COUNTERPART) &&
        (f.burst || (f.action == TESS_ACTION_L100 && !IsCounterpartTechnique(f)))) {
        f.follow = 4;
    }
}

bool LeadOpeningBlocked(const Actor* target) {
    // These actors discard a soft body hit when their own native guard bounces.
    switch (target->id) {
        case ACTOR_EN_TEST:
            return reinterpret_cast<const EnTest*>(target)->shieldCollider.base.acFlags & AC_BOUNCED;
        case ACTOR_EN_WF:
            // Plated already rejects the matching attack before its body can register the hit.
            return Tesseract_CreatureAffix(target) != TESS_CREATURE_PLATED &&
                   (reinterpret_cast<const EnWf*>(target)->colliderSpheres.base.acFlags & AC_BOUNCED);
        case ACTOR_EN_IK:
            return reinterpret_cast<const EnIk*>(target)->shieldCollider.base.acFlags & AC_BOUNCED;
        default:
            return false;
    }
}

void ExtendGuardRecovery(Fighter& f) {
    // Both action clocks tick before Fight below. A ready clock would allow a start this update.
    f.cooldown = std::max(1, f.cooldown) + TesseractGear::GuardDrawbackTicks;
    f.signatureCooldown = std::max(1, f.signatureCooldown) + TesseractGear::GuardDrawbackTicks;
    f.guardDrawback = {};
}

void ResolveGuardDrawbacks(PlayState* play, Fighter& f) {
    auto& guard = f.guardDrawback;
    if (!guard.hollow && !guard.broken) return;
    if (Tesseract_TrialRunning() || LivingAlly(play, TESS_RECRUIT_NABOORU) != &f.actor ||
        (guard.hollow && guard.hollow != TesseractGear::WornHollowGuardCopy()) ||
        (guard.broken && guard.broken != TesseractGear::WornBrokenRhythmCopy())) {
        guard = {};
        return;
    }
    // The generic guard was consumed at collision. Check its stop after all shield contacts.
    if (guard.contact && guard.frame == play->gameplayFrames && f.blockFrame == guard.frame &&
        !f.guarding && f.recentBlock == 18 && (!guard.lead || guard.shieldFrame != guard.frame)) {
        ExtendGuardRecovery(f);
    } else if (!f.guarding) {
        guard = {};
    }
}

void ResolveShieldStance(PlayState* play, Fighter& f) {
    auto& stance = f.shieldStance;
    if (!stance.ticks) return;
    if (!f.guarding || f.burst || Tesseract_TrialRunning() ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70)) {
        stance = {};
        f.guardDrawback = {};
        return;
    }
    const u32 frame = play->gameplayFrames;
    for (auto& charge : stance.charges) {
        if (!WardChargeActive(stance, charge)) {
            charge = {};
            continue;
        }
        if (LivingAlly(play, charge.id) != charge.ally) {
            charge = {};
            continue;
        }
        if (charge.pending) {
            charge.pending = false;
            // The native shield suppresses Link's body response for the entire collision pass.
            if (charge.id == TESS_RECRUIT_NONE && stance.shieldContact && stance.shieldFrame == charge.contactFrame) {
                charge.contact = nullptr;
                charge.threat = nullptr;
                continue;
            }
            if (charge.contactFrame == frame) {
                Spark(play, charge.hit, f.kit->color);
                Tesseract_RecordContribution(TESS_RECRUIT_NABOORU, TESS_OUTCOME_GUARD);
                Tesseract_DimmingWardStrike(play, charge.contact, charge.ally, nullptr);
                FinishWatchfulBlock(play, f, charge.contact, charge.id);
                CommitShieldRelayBlock(play, f, charge);
                // A committed stance charge makes this guard used, even if its other charge expires.
                f.guardDrawback.broken = 0;
                if (charge.spell && f.guardDrawback.hollow) {
                    ExtendGuardRecovery(f);
                    stance.hollowGuardSpent = true;
                }
                Tesseract_RecordRedoubtProtection(play, &f.actor, charge.id, charge.ally);
            }
        }
        if (charge.contact && (!charge.threat || frame - charge.contactFrame > 1)) charge = {};
    }
}

bool RecruitDisplace(PlayState* play, Fighter& f, Actor& foe, float distance) {
    if (!GuardSweepVulnerable(play, f, &foe)) return false;
    const s16 yaw = Actor_WorldYawTowardActor(&f.actor, &foe);
    Vec3f start = foe.world.pos;
    if (distance < 0) {
        distance = std::max(distance, 42.0f - Actor_WorldDistXZToActor(&f.actor, &foe));
        if (distance >= 0) return false;
    }
    Vec3f end{ start.x + distance * Math_SinS(yaw), start.y, start.z + distance * Math_CosS(yaw) };
    if (!ImpaGroundRoute(play, start, end, true)) return false;
    foe.colChkInfo.displacement.x += end.x - start.x;
    foe.colChkInfo.displacement.z += end.z - start.z;
    return true;
}

bool RecruitFlank(PlayState* play, Fighter& f, Actor& foe) {
    const s16 bearing = Actor_WorldYawTowardActor(&foe, &f.actor);
    for (u8 id : { u8(TESS_RECRUIT_NONE), gSaveContext.ship.tesseract.activeParty[0],
                   gSaveContext.ship.tesseract.activeParty[1] }) {
        if (id == f.kit->id) continue;
        auto* ally = LivingAlly(play, id);
        if (ally && Actor_WorldDistXZToActor(ally, &foe) < 95.0f &&
            std::fabs(foe.world.pos.y - ally->world.pos.y) < 48.0f &&
            std::abs(int(s16(Actor_WorldYawTowardActor(&foe, ally) - bearing))) > 0x5000 &&
            Clear(play, ally->focus.pos, foe.focus.pos)) return true;
    }
    return false;
}

// These effects require the intended body to accept the attack. A hook, a nut or
// an arrow striking an immune caster can have a native effect without HP damage.
void RecruitContact(PlayState* play, Fighter& f, Actor& foe) {
    const auto* body = f.attack.info.atHit;
    const auto* hit = f.attack.info.atHitInfo;
    if (f.target != &foe || !RecruitFinisher(f) || Tesseract_TrialRunning() || Tesseract_IsEventTarget(&foe) ||
        !body || !hit || body->actor != &foe || body->ac != &f.actor || hit->acHit != &f.attack.base ||
        hit->acHitInfo != &f.attack.info || !(hit->bumperFlags & BUMP_HIT) ||
        (body->acFlags & (AC_HARD | AC_BOUNCED)) || !VisibleInRoom(play, &foe)) return;
    const u8 id = f.kit->id;
    const bool strong = f.burst || f.action == TESS_ACTION_L100 || Tesseract_FullPower(id);
    const float shove = (strong ? 28.0f : 16.0f) + (Mastered(id) ? 6.0f : 0.0f);
    bool effective = false;
    if ((id == TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR || id == TESS_RECRUIT_BUSINESS_SCRUB) &&
        Casting(&foe) && body == &reinterpret_cast<EnAnubice&>(foe).collider.base) {
        EnAnubice_SetupIdle(&reinterpret_cast<EnAnubice&>(foe), play);
        effective = true;
    } else if (id == TESS_RECRUIT_FISHING_POND_OWNER) {
        effective = RecruitDisplace(play, f, foe, -shove);
    } else if (f.credited && DecoyFighter(id) && !foe.freezeTimer && !GuardUp(&foe) &&
               (foe.id == ACTOR_EN_TEST || foe.id == ACTOR_EN_WF || foe.id == ACTOR_EN_TITE)) {
        // Leave the enemy in its own AI state. The decoy briefly turns its attack
        // away from the lead, while the dog and the Poe draw it to their own side.
        const bool decoy = id == TESS_RECRUIT_SKULL_KID || id == TESS_RECRUIT_HAPPY_MASK_SALESMAN;
        const s16 yaw = Actor_WorldYawTowardActor(&foe, &f.actor) +
                        (decoy ? (id == TESS_RECRUIT_SKULL_KID ? 0x4000 : -0x4000) : 0);
        Vec3f cue = foe.focus.pos;
        cue.x += 28.0f * Math_SinS(yaw);
        cue.z += 28.0f * Math_CosS(yaw);
        if (Clear(play, foe.focus.pos, cue)) {
            foe.shape.rot.y = foe.world.rot.y = yaw;
            Spark(play, cue, f.kit->color);
            effective = true;
        }
    } else if (f.credited && id == TESS_RECRUIT_EPONA) {
        effective = RecruitDisplace(play, f, foe, shove);
    } else if (f.credited && id == TESS_RECRUIT_ROLLING_GORON) {
        effective = RecruitDisplace(play, f, foe, shove);
        for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
            if (other != &foe && Actor_WorldDistXZToActor(&foe, other) < 55.0f &&
                RecruitDisplace(play, f, *other, shove * 0.6f)) Spark(play, other->focus.pos, f.kit->color);
        }
    } else if (f.credited && id == TESS_RECRUIT_DARUNIAS_SON) {
        f.ward = strong ? 26 : 16;
        effective = true;
    }
    if (!effective) return;
    Spark(play, foe.focus.pos, f.kit->color);
    if (!f.burst && !f.credited) Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
}

void ResolveHit(PlayState* play, Fighter& f) {
    if (auto& rush = f.cuccoRush; rush.target) {
        const auto* body = f.attack.info.atHit;
        const auto* part = f.attack.info.atHitInfo;
        if ((f.attack.base.atFlags & (AT_HIT | AT_BOUNCED)) == AT_HIT && f.attack.base.at == rush.target &&
            Tesseract_FieldCanTarget(play, rush.target) && body && body->actor == rush.target && CuccoRushBody(*body) &&
            part && part->acHit == &f.attack.base && part->acHitInfo == &f.attack.info &&
            (part->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT) {
            rush.contacted[rush.count++] = rush.target;
            Spark(play, rush.target->focus.pos, f.kit->color);
        }
        rush.target = nullptr;
        f.attack.info.toucher = attackInit.info.toucher;
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
        return;
    }
    // Resolve the registered Undertow once, including misses. A previous tether can still have a pending hit at commit.
    const u32 undertow = f.stolenTime.submitted && f.strikeBearingFrame == play->gameplayFrames
                             ? f.stolenTime.burstCopy : 0;
    if (f.stolenTime.submitted) {
        f.stolenTime.submitted = false;
        f.stolenTime.burstCopy = 0;
    }
    if (!f.flight || (f.attack.base.atFlags & AT_HIT)) f.brightchannelTarget = nullptr;
    if (f.guardSweep.ally && play->gameplayFrames - f.guardSweep.releaseFrame > 1) f.guardSweep = {};
    if (f.counterpartStagger.target) f.counterpartStagger = {};
    if (f.riposteStagger.target) f.riposteStagger = {};
    f.pivotHit = {};
    if (f.interceptSecond) f.interceptHit = {};
    // The registered counter's native collision pass has finished, even on a miss.
    if (f.quickCounter && !f.follow) f.quickCounter = false;
    if (IsImpaFieldTechnique(f) && f.action == TESS_ACTION_L70) {
        // A preparing Moblin registers frontal shielding and withholds its body hurtbox.
        const bool parried = (f.attack.base.atFlags & AT_BOUNCED) != 0;
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
        if (parried && !f.windup && Tesseract_CanUseTechnique(f.kit->id, f.action) &&
            CanParrySpear(play, f, f.target, f.kit->range)) {
            EnMb_SetupSpearEndChargeQuick(reinterpret_cast<EnMb*>(f.target));
            Spark(play, f.target->focus.pos, f.kit->color);
            Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_INTERRUPT);
        }
        return;
    }
    if (IsGuardSweep(f)) {
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
        return;
    }
    // Iron Knuckle shields can bounce a hit without setting AT_HIT.
    if (BiggoronField(f) && f.action == TESS_ACTION_L40 && (f.attack.base.atFlags & AT_BOUNCED) &&
        Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_L40)) {
        f.cooldown = std::min(f.cooldown, 24);
        f.signatureCooldown = std::min(f.signatureCooldown, 38);
    }
    if (!(f.attack.base.atFlags & AT_HIT)) {
        if (IsCounterpartTechnique(f) && f.action == TESS_ACTION_L100 && !f.follow) f.counterpartComboSecond = false;
        if (IsNabooruRiposte(f) || (BiggoronField(f) && f.action == TESS_ACTION_L40)) {
            f.attack.base.atFlags &= ~AT_BOUNCED;
        }
        return;
    }
    Actor* hit = f.attack.base.at;
    bool bounced = (f.attack.base.atFlags & AT_BOUNCED) != 0;
    f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    f.attack.base.at = nullptr;
    f.flight = 0;
    if (ResolveFirstThrough(play, f, hit, bounced)) return;
    if (!Tesseract_FieldCanTarget(play, hit)) {
        return;
    }
    const int id = f.kit->id;
    if (!bounced && ExpansionRecruit(id) && f.kit->role == RecruitRole::Attack) {
        RecruitContact(play, f, *hit);
    }
    if (id == TESS_RECRUIT_IMPA && f.credited && hit == f.target && !f.burst && !f.recovery && !Tesseract_TrialRunning() &&
        Tesseract_CanUseTechnique(id, TESS_ACTION_L40) && hit->category == ACTORCAT_ENEMY &&
        VisibleInRoom(play, hit) && hit->colChkInfo.damage && IsImpaFlank(*hit, f.actor.world.pos)) {
        const auto* body = f.attack.info.atHit;
        const auto* touch = f.attack.info.atHitInfo;
        if (body && body->actor == hit && touch && touch->acHit == &f.attack.base &&
            touch->acHitInfo == &f.attack.info && (touch->bumperFlags & BUMP_HIT) &&
            !(touch->bumperFlags & BUMP_NO_DAMAGE) && Tesseract_FieldCleaveBodyTakesDamage(body)) {
            f.pivotHit = { hit, play->gameplayFrames, hit->colChkInfo.health };
        }
    }
    const auto* casterBody = id == TESS_RECRUIT_SHEIK && hit->id == ACTOR_EN_ANUBICE ?
                             &reinterpret_cast<const EnAnubice*>(hit)->collider : nullptr;
    const bool needleContact = !bounced && casterBody && ExposedCaster(hit) &&
                               f.attack.info.atHit == &casterBody->base && casterBody->info.acHit == &f.attack.base;
    const bool needleWound = needleContact && !f.burst && !Tesseract_TrialRunning() &&
                             f.attack.info.toucher.dmgFlags == f.kit->damage &&
                             EquippedUncommonPrefix(id, UncommonPrefix::Needlewound);
    if (IsSheikFieldTechnique(f)) {
        // Anubis is immune to needle damage. Its native body still registers the contact.
        if (hit == f.target && IsSheikCasterNeedle(f.action) && needleContact) {
            if (f.action == TESS_ACTION_L55) {
                auto& caster = *reinterpret_cast<EnAnubice*>(hit);
                CancelAnubisCast(play, f, caster, true, bounced);
            }
            f.crazegrip.shotCopy = 0; // Prepared Needle also earns interrupt credit without canceling the cast.
            hit->freezeTimer = (f.action == TESS_ACTION_L25 ? 10 : 7) + (needleWound ? NeedlewoundStagger : 0);
            Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
            Spark(play, hit->focus.pos, f.kit->color);
        }
        return;
    }
    if (id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning() && IsRutoWaterAttack(f.action)) return;
    if (IsNabooruRiposte(f)) {
        const auto* body = f.attack.info.atHit;
        const auto* contact = f.attack.info.atHitInfo;
        if (!f.recovery && !bounced && hit == f.target && hit == f.blockedThreat && f.credited &&
            hit->colChkInfo.damage > 0 && body && body->actor == hit && contact && contact->acHit == &f.attack.base &&
            contact->acHitInfo == &f.attack.info && (contact->bumperFlags & BUMP_HIT) &&
            !(contact->bumperFlags & BUMP_NO_DAMAGE) && Tesseract_FieldCleaveBodyTakesDamage(body)) {
            // Wait until the native enemy update applies damage before installing a freeze.
            f.riposteStagger = { hit, play->gameplayFrames, hit->colChkInfo.health };
        }
        return;
    }
    if (IsCounterpartTechnique(f)) {
        if (f.action != TESS_ACTION_L100) return;
        const bool second = f.counterpartComboSecond;
        f.counterpartComboSecond = false;
        if (!bounced || hit != f.target || f.strikeBearingFrame != play->gameplayFrames ||
            !CounterpartOrderTarget(play, f, hit, f.action)) return;
        auto& stalfos = *reinterpret_cast<EnTest*>(hit);
        auto& shield = stalfos.shieldCollider;
        if (f.attack.info.atHit != &shield.base || f.attack.info.atHitInfo != &shield.info ||
            !(shield.base.acFlags & AC_BOUNCED) || shield.info.acHit != &f.attack.base ||
            shield.info.acHitInfo != &f.attack.info) return;
        if (!second) {
            f.counterpartComboSecond = true;
            f.follow = 4;
            return;
        }
        stalfos.lastDamageEffect = 1; // STALFOS_DMGEFF_STUN
        EnTest_SetupStunned(&stalfos);
        hit->colorFilterTimer = CounterpartBreakTicks;
        f.opening = hit;
        f.openingFrame = play->gameplayFrames;
        Tesseract_CompanionSawGuardBreak(play, hit);
        Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
        return;
    }
    if (bounced) {
        if (id == TESS_RECRUIT_STALFOS_CHALLENGER && hit == f.target && (f.signature || f.burst) &&
            !Tesseract_TrialRunning() && hit->id == ACTOR_EN_TEST && VisibleInRoom(play, hit)) {
            auto& foe = *reinterpret_cast<EnTest*>(hit);
            if (f.attack.info.atHit == &foe.shieldCollider.base &&
                foe.shieldCollider.info.acHit == &f.attack.base &&
                foe.shieldCollider.info.acHitInfo == &f.attack.info) {
                EnTest_OpenFirstThroughGuard(&foe);
                Spark(play, hit->focus.pos, f.kit->color);
                if (!f.burst) Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
            }
            return;
        }
        if (id == TESS_RECRUIT_BIGGORON && f.signature && Tesseract_IsTrialTarget(hit)) {
            Tesseract_TrialEvent(id, TESS_TRIAL_GUARD_BREAK, hit);
            f.recoverGuard = 15;
            return;
        }
        const bool fieldCleave = BiggoronField(f) && ForgeCleave(f.action);
        if (hit->id == ACTOR_EN_TEST && (f.signature || f.burst) &&
            (id == TESS_RECRUIT_COUNTERPART || (id == TESS_RECRUIT_BIGGORON &&
             (f.burst || Tesseract_TrialRunning() ||
              (fieldCleave && f.attack.info.atHit == &reinterpret_cast<EnTest*>(hit)->shieldCollider.base))))) {
            EnTest_SetupRecoil(reinterpret_cast<EnTest*>(hit));
            Tesseract_CompanionSawGuardBreak(play, hit);
            Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
            f.recoverGuard = 15;
        }
        return;
    }
    if (id == TESS_RECRUIT_NAVI) {
        MarkTarget(hit, Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL) ? 85 : 44);
        Tesseract_TrialEvent(id, TESS_TRIAL_MARK, hit);
    } else if (f.kit->id == TESS_RECRUIT_RUTO && !hit->freezeTimer &&
               f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT) {
        bool tetherLanded = false;
        if (std::fabs(hit->speedXZ) > 0.5f) {
            Tesseract_TrialEvent(id, TESS_TRIAL_TETHER, hit);
        }
        if (!Tesseract_IsTrialTarget(hit)) {
            const bool longTether = f.action == TESS_ACTION_L40 && !f.burst && !Tesseract_TrialRunning();
            const Collider* hurtbox = f.attack.info.atHit;
            const bool bodyHit = hurtbox && hurtbox->actor == hit && f.attack.info.atHitInfo &&
                                 !(hurtbox->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
                                 !(f.attack.info.atHitInfo->bumperFlags & BUMP_NO_DAMAGE);
            tetherLanded = !f.burst && !Tesseract_TrialRunning() && f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT &&
                           bodyHit && CanTakeRutoWater(play, hit) &&
                           (f.action == TESS_ACTION_SIGNATURE || f.action == TESS_ACTION_L40 ||
                            f.action == TESS_ACTION_PERSONAL);
            if (longTether) {
                tetherLanded = tetherLanded && hit == f.target && (hurtbox->acFlags & AC_HIT) &&
                               f.attack.info.atHitInfo->acHit == &f.attack.base &&
                               f.attack.info.atHitInfo->acHitInfo == &f.attack.info && !LeadOpeningBlocked(hit);
            }
            if (!longTether || tetherLanded) {
                hit->freezeTimer = f.action == TESS_ACTION_L40 || f.burst ? 12 : 6;
                const auto* undertowHit = f.attack.info.atHitInfo;
                if (undertow && f.burst && hurtbox && hurtbox->actor == hit && undertowHit &&
                    (hurtbox->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE)) == AC_HIT &&
                    (undertowHit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
                    hurtbox->ac == &f.actor && undertowHit->acHit == &f.attack.base &&
                    undertowHit->acHitInfo == &f.attack.info && !Tesseract_TrialRunning() &&
                    LivingAlly(play, TESS_RECRUIT_RUTO) == &f.actor &&
                    TesseractGear::WornStolenTimeCopy() == undertow) {
                    f.stolenTime.pendingCopy = undertow;
                }
            }
            if (tetherLanded) {
                f.tethered = { hit, nullptr };
                f.tetherFrame = play->gameplayFrames;
                f.ripplingCopy = TesseractGear::WornRipplingLineCopy();
                f.deepAnchor = {};
                f.deepAnchor.copy = TesseractGear::WornDeepAnchorCopy();
                f.rippleFrom = {};
                const auto* contact = f.attack.info.atHitInfo;
                const bool braided = hit == f.target && (hurtbox->acFlags & AC_HIT) && hurtbox->ac == &f.actor &&
                    contact->acHit == &f.attack.base && contact->acHitInfo == &f.attack.info &&
                    (contact->bumperFlags & BUMP_HIT) && !LeadOpeningBlocked(hit) &&
                    TesseractGear::EquippedMagicPrefix(id, TesseractGear::MagicPrefix::Braidbound);
                f.tetherWindow = RutoTetherWindow + (braided ? BraidboundTicks : 0);
                if (hit == f.target && IsMasterySignature(f) && (hurtbox->acFlags & AC_HIT) &&
                    f.attack.info.atHitInfo->acHit == &f.attack.base && !LeadOpeningBlocked(hit) &&
                    CanReach(play, f, hit, f.kit->range)) {
                    OpenForLead(play, f, hit);
                }
            }
        }
        if (f.burst || (f.signature && Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL))) {
            for (Actor* other = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; other; other = other->next) {
                if (other != hit && Tesseract_FieldCanTarget(play, other) &&
                    Math_Vec3f_DistXYZ(&hit->focus.pos, &other->focus.pos) < 92 && Clear(play, hit->focus.pos, other->focus.pos)) {
                    if (tetherLanded && !other->freezeTimer && CanTakeRutoWater(play, other)) f.tethered[1] = other;
                    other->freezeTimer = 6;
                    Spark(play, other->focus.pos, f.kit->color);
                    break;
                }
            }
        }
    } else if (f.kit->id == TESS_RECRUIT_SHEIK && Casting(hit)) {
        if (Tesseract_IsTrialTarget(hit)) {
            Tesseract_TrialEvent(id, TESS_TRIAL_CASTER_INTERRUPT, hit);
        } else {
            auto& caster = *reinterpret_cast<EnAnubice*>(hit);
            CancelAnubisCast(play, f, caster, needleContact, bounced);
            f.crazegrip.shotCopy = 0;
            if (needleWound) hit->freezeTimer = NeedlewoundStagger;
        }
        Tesseract_RecordContribution(id, TESS_OUTCOME_INTERRUPT);
    } else if (id == TESS_RECRUIT_IMPA) {
        if (IsImpaFlank(*hit, f.actor.world.pos)) {
            Tesseract_TrialEvent(id, TESS_TRIAL_FLANK, hit);
        }
    } else if ((id == TESS_RECRUIT_NABOORU || id == TESS_RECRUIT_COUNTERPART) && f.recentBlock) {
        const bool practice = Tesseract_TrialRunning();
        if (hit == f.blockedThreat) Tesseract_TrialEvent(id, TESS_TRIAL_COUNTER, hit);
        if (f.action == TESS_ACTION_L25 || Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL)) {
            if (id == TESS_RECRUIT_NABOORU || practice) {
                const u16 previousFreeze = hit->freezeTimer;
                hit->freezeTimer = std::max<u16>(hit->freezeTimer, 5);
                // The upgraded reply freezes before the enemy can process HP. Require its own fresh stagger.
                if (!previousFreeze && id == TESS_RECRUIT_NABOORU && !practice && hit == f.blockedThreat) {
                    FinishCircleGuard(play, hit, false, true);
                }
                if (!previousFreeze && id == TESS_RECRUIT_NABOORU && !practice &&
                    Tesseract_CreatureAffix(hit) == TESS_CREATURE_CROSSED_WARD && FieldActive(play) &&
                    LivingAlly(play, id) == &f.actor && f.attack.base.actor == &f.actor) {
                    Tesseract_CrossedWardGauntletStagger(play, hit, &f.attack.base, &f.attack.info, previousFreeze);
                }
            } else if (!f.burst && !f.recovery && f.credited && hit == f.blockedThreat &&
                       hit->colChkInfo.damage > 0) {
                const auto* body = f.attack.info.atHit;
                const auto* contact = f.attack.info.atHitInfo;
                if (body && body->actor == hit && contact && contact->acHit == &f.attack.base &&
                    (contact->bumperFlags & BUMP_HIT) && !(contact->bumperFlags & BUMP_NO_DAMAGE) &&
                    Tesseract_FieldCleaveBodyTakesDamage(body)) {
                    // Freezing here would skip the enemy update that applies and clears this damage.
                    f.counterpartStagger = { hit, play->gameplayFrames, hit->colChkInfo.health };
                }
            }
        }
    }
}

struct PoseSample {
    const char* clip;
    TesseractHeroCombatPose grip;
    int frame;
    bool blend;
};

int LastFrame(const char* clip) {
    return std::max(0, static_cast<int>(Animation_GetLastFrame((void*)clip)));
}

int ContactFrame(const char* clip, int last) {
    // The lead uses these frames for its one-handed slash, follow-up, and stab.
    if (clip == gPlayerAnim_link_fighter_normal_kiru) return std::min(4, last);
    if (clip == gPlayerAnim_link_fighter_normal_kiru_finsh) return std::min(5, last);
    if (clip == gPlayerAnim_link_fighter_pierce_kiru) return std::min(3, last);
    if (clip == gBusinessScrubAnim_1EC) return std::min(6, last);
    return (last * 3) / 5;
}

PoseSample LoopPose(Fighter& f, const char* clip, TesseractHeroCombatPose grip, float speed) {
    auto& animation = f.animation;
    if (clip != f.pose) animation.loopFrame = 0.0f;
    else animation.loopFrame = std::fmod(animation.loopFrame + speed, LastFrame(clip) + 1.0f);
    return { clip, grip, static_cast<int>(animation.loopFrame), true };
}

// The attack pose and equipment mounts use the child Zelda skeleton's one-based joint indices.
enum ZeldaLimb {
    ZeldaRoot = 1, ZeldaLeftLeg = 3, ZeldaRightFoot = 6, ZeldaUpperDress = 7,
    ZeldaTorso = 10, ZeldaLeftForearm = 12, ZeldaLeftHand = 13,
    ZeldaRightUpperArm = 14, ZeldaRightForearm = 15, ZeldaRightHand = 16, ZeldaHead = 17,
};

constexpr int ZeldaBowRecoveryTicks = 7;
constexpr int ZeldaBladeRecoveryTicks = 8;

bool ZeldaFeintStrike(const Fighter& f) {
    const auto& a = f.animation;
    return f.kit == &childZeldaKit && f.skel.limbCount == ZeldaHead + 1 && a.releaseClip && !a.releaseBurst &&
           !a.releaseSmoke && a.releaseAction == TESS_ACTION_L40 && !Tesseract_TrialRunning();
}

bool ZeldaBowWindup(const Fighter& f) {
    if (f.kit != &childZeldaKit || f.action == TESS_ACTION_RED_POTION || f.action == TESS_ACTION_REVIVE) return false;
    // Signatures without a field technique prepare the existing smoke feint.
    if (!IsSheikFieldTechnique(f)) return !f.signature;
    return f.action != TESS_ACTION_L40 && f.action != TESS_ACTION_L70;
}

bool DampeLanternWindup(const Fighter& f) {
    return f.action == TESS_ACTION_L25 || (RecruitReveal(f.kit->id, f.action) && ConcealedPoe(f.target));
}

constexpr int MidoSlamContactFrame = 5;
constexpr int StalfosSlashContactFrame = 10;
constexpr std::array<int, 7> DogBarkReleaseFrames{ 13, 14, 18, 21, 24, 27, 29 };

PoseSample SamplePose(Fighter& f, float distance) {
    auto& animation = f.animation;
    const u8 id = f.kit->id;
    const bool hero = id == TESS_RECRUIT_COUNTERPART;
    if (f.windup) {
        animation.releaseClip = nullptr;
        animation.counterReturnTicks = 0;
        f.poseWindup = std::max(f.poseWindup, f.windup);
        const int elapsed = f.poseWindup - f.windup;
        if (ZeldaBowWindup(f)) {
            const auto grip = f.windup == 1 ? TESS_HERO_COMBAT_BOW_DRAW : TESS_HERO_COMBAT_BOW;
            return { f.kit->idle, grip, 0, false };
        }
        const auto grip = (f.action == TESS_ACTION_RED_POTION || f.action == TESS_ACTION_REVIVE)
                              ? TESS_HERO_COMBAT_REST : AttackGrip(f);
        if (grip == TESS_HERO_COMBAT_BOW) {
            const int hold = std::min(2, f.poseWindup);
            if (f.windup <= hold) return { gPlayerAnim_link_bow_bow_wait, TESS_HERO_COMBAT_BOW_DRAW, 0, false };
            const char* ready = gPlayerAnim_link_bow_bow_ready;
            const int frame = (elapsed + 1) * LastFrame(ready) / (f.poseWindup - hold);
            return { ready, grip, frame, false };
        }
        if (hero && IsGuardTechnique(f)) {
            const char* raise = gPlayerAnim_link_normal_defense;
            return { raise, TESS_HERO_COMBAT_SHIELD, (elapsed + 1) * LastFrame(raise) / f.poseWindup, false };
        }
        if (id == TESS_RECRUIT_MIDO && IsGuardTechnique(f)) {
            const char* raise = gMidoRaiseHand1Anim;
            const int frame = elapsed * LastFrame(raise) / std::max(1, f.poseWindup - 1);
            return { raise, grip, frame, true };
        }
        if (id == TESS_RECRUIT_KAEPORA_GAEBORA ||
            (id == TESS_RECRUIT_DAMPE && DampeLanternWindup(f))) {
            return { f.kit->idle, grip, 0, true };
        }
        const char* clip = AttackClip(f, grip);
        const int last = LastFrame(clip);
        int windupEnd = ContactFrame(clip, last);
        if (id == TESS_RECRUIT_RUTO && clip == f.kit->idle) windupEnd = 0;
        else if (clip == gRutoChildBringArmsUpAnim || clip == gSkullKidShootNeedleAnim) windupEnd = last;
        else if (clip == gMidoSlamAnim) windupEnd = MidoSlamContactFrame;
        else if (clip == gDogBarkAnim) windupEnd = DogBarkReleaseFrames.front();
        else if (clip == gStalfosDownSlashAnim) windupEnd = StalfosSlashContactFrame;
        else if (clip == gDampeDigAnim) windupEnd = 20;
        const int frame = elapsed * windupEnd / f.poseWindup;
        return { clip, grip, frame, f.poseWindup > 2 };
    }
    f.poseWindup = 0;
    if (ZeldaFeintStrike(f)) {
        if (animation.releaseAge++ < ZeldaBladeRecoveryTicks) {
            return { f.kit->idle, TESS_HERO_COMBAT_REST, 0, false };
        }
        animation.releaseClip = nullptr;
    }
    if (f.kit == &childZeldaKit && animation.releaseClip && animation.releaseGrip == TESS_HERO_COMBAT_BOW) {
        if (animation.releaseAge++ < ZeldaBowRecoveryTicks) {
            return { f.kit->idle, TESS_HERO_COMBAT_BOW, 0, false };
        }
        animation.releaseClip = nullptr;
    }
    if (animation.releaseClip && animation.releaseSpear) {
        if (animation.releaseAge++ < 7) {
            return { animation.releaseClip, animation.releaseGrip, 0, false };
        }
        animation.releaseClip = nullptr;
    }
    if (animation.releaseClip == gRutoChildBringArmsUpAnim) {
        const int age = animation.releaseAge++;
        if (age < 2) return { gRutoChildHoldArmsUpAnim, TESS_HERO_COMBAT_REST, age, true };
        const int frame = (age - 2) * 2;
        if (frame <= LastFrame(gRutoChildBringHandsDownAnim)) {
            return { gRutoChildBringHandsDownAnim, TESS_HERO_COMBAT_REST, frame, true };
        }
        animation.releaseClip = nullptr;
    }
    if (animation.releaseClip) {
        const char* clip = animation.releaseClip;
        const int age = animation.releaseAge++;
        const int last = LastFrame(clip);
        int frame;
        if (id == TESS_RECRUIT_KAEPORA_GAEBORA || (id == TESS_RECRUIT_DAMPE && animation.releaseLantern)) {
            if (age < 8) return { f.kit->idle, animation.releaseGrip, 0, false };
            frame = last + 2;
        } else if (clip == gSkullKidShootNeedleAnim) {
            // The native actor fires at the final frame, then reverses the shot.
            frame = age < 5 ? std::max(0, last - 2 * std::max(0, age - 1)) : last + 2;
        } else if (clip == gDogBarkAnim) {
            frame = age < static_cast<int>(DogBarkReleaseFrames.size()) ?
                        std::min(DogBarkReleaseFrames[age], last) : last + 2;
        } else if (clip == gStalfosDownSlashAnim) {
            if (age < 2) return { clip, animation.releaseGrip, std::min(StalfosSlashContactFrame + age, last), false };
            clip = gStalfosRecoverFromDownSlashAnim;
            frame = (age - 2) * 2;
        } else if (clip == gDampeDigAnim) {
            // The stock shovel hits the soil at frame 32. Recover through the lift.
            frame = age <= 5 ? 32 + age * 2 : last + 2;
        } else if (clip == gMidoSlamAnim) {
            frame = MidoSlamContactFrame + std::max(0, age * 2 - 1);
        } else if (hero && animation.counterReturnTicks > CounterpartReturnTicks) {
            // The attack is queued now. Sweep through the last arc into next tick's collision.
            frame = age == 0 ? std::max(0, ContactFrame(clip, last) - 1) : last + 2;
        } else if (animation.releaseGrip == TESS_HERO_COMBAT_BOW) {
            constexpr int ReleaseTicks = 3;
            if (age < ReleaseTicks) return { clip, animation.releaseGrip, age * last / (ReleaseTicks - 1), false };
            clip = gPlayerAnim_link_bow_bow_shoot_end;
            frame = (age - ReleaseTicks) * 2;
        } else {
            frame = ContactFrame(clip, last) + age * 2;
        }
        const int end = clip == animation.releaseClip ? last : LastFrame(clip);
        // Rig-specific release poses need time to settle even when the source pose is a single frame.
        const bool fitted = id == TESS_RECRUIT_BIGGORON || (ExpansionRecruit(id) &&
                            id != TESS_RECRUIT_EPONA && id != TESS_RECRUIT_RICHARD && id != TESS_RECRUIT_SKULL_KID &&
                            id != TESS_RECRUIT_STALFOS_CHALLENGER && id != TESS_RECRUIT_DAMPE);
        if (frame <= end + 1 || (fitted && age < 8)) {
            return { clip, animation.releaseGrip, std::min(frame, end), false };
        }
        animation.releaseClip = nullptr;
    }
    // Sink into the cut before rising. Keep the hold out of releaseClip, which affects formation.
    if (animation.counterReturnTicks > CounterpartReturnTicks) {
        --animation.counterReturnTicks;
        return { f.kit->strike, TESS_HERO_COMBAT_SWORD, LastFrame(f.kit->strike), false };
    }
    if (animation.counterReturnTicks) {
        const char* end = gPlayerAnim_link_fighter_normal_kiru_end;
        const int elapsed = CounterpartReturnTicks - animation.counterReturnTicks--;
        return { end, TESS_HERO_COMBAT_SWORD, elapsed * LastFrame(end) / (CounterpartReturnTicks - 1), false };
    }
    if (hero && f.action == TESS_ACTION_L40 && (f.evade || f.follow) && IsCounterpartTechnique(f)) {
        // Ready the blade on the tell and drop into the cut on the actual sidestep.
        const int frame = f.follow ? 2 : std::min(1, CounterpartDodgeTicks - f.evade);
        return { f.kit->strike, TESS_HERO_COMBAT_SWORD, std::min(frame, LastFrame(f.kit->strike)), !f.follow };
    }
    if (animation.dodgeTicks > 0) {
        const char* dodge = gPlayerAnim_link_fighter_Lside_jump;
        const int frame = (4 - animation.dodgeTicks--) * LastFrame(dodge) / 4;
        return { dodge, TESS_HERO_COMBAT_REST, frame, false };
    }
    // Keep the shield up across the contact tick while the return swing is pending.
    if (hero && !f.actionStagger && (f.guarding || (f.follow && f.signature && f.recentBlock &&
                                                   f.target == f.blockedThreat && !IsCounterpartTechnique(f)))) {
        auto guard = LoopPose(f, gPlayerAnim_link_normal_defense_wait, TESS_HERO_COMBAT_SHIELD, 1.0f);
        guard.blend = false;
        return guard;
    }
    if (f.guarding && !f.actionStagger) {
        if (ChildRuto(f)) return LoopPose(f, gRutoChildHoldArmsUpAnim, TESS_HERO_COMBAT_REST, 1.0f);
        if (id == TESS_RECRUIT_MIDO) return LoopPose(f, gMidoHaltAnim, TESS_HERO_COMBAT_REST, 1.0f);
        const char* clip = f.kit->strike;
        return { clip, TESS_HERO_COMBAT_REST, ContactFrame(clip, LastFrame(clip)), true };
    }
    if (distance > 0.0f && f.kit->walk != f.kit->idle) {
        if (id == TESS_RECRUIT_STALFOS_CHALLENGER && animation.following && distance >= 3.0f) {
            // Match EnTest's fast advance, scaled to the shorter stride of the companion.
            const float speed = distance * 0.2f * (0.015f / f.kit->scale);
            return LoopPose(f, gStalfosFastAdvanceAnim, TESS_HERO_COMBAT_REST, std::min(speed, 2.5f));
        }
        const char* clip = f.kit->walk;
        if (hero && distance < (f.pose == f.kit->walk ? 4.5f : 5.5f))
            clip = gPlayerAnim_link_normal_walk_free;
        return LoopPose(f, clip, TESS_HERO_COMBAT_REST, std::clamp(distance / 4.0f, 0.2f, 2.0f));
    }
    return LoopPose(f, f.kit->idle, TESS_HERO_COMBAT_REST, 1.0f);
}

void PoseCarpenter(const Fighter& f, const PoseSample& sample, Vec3s* joints, float distance);
void PoseMalonStride(Fighter& f, float distance);

// The shared Goron walk lifts only the left boot. Solve the two 1150/1050-unit legs
// against alternating planted feet, independent of the render rate and each recruit's size.
bool HasGoronJoints(const Fighter& f) {
    return f.kit->skeleton == gGoronSkel && f.skel.limbCount == 18 && f.skel.jointTable;
}

void PoseGoron(Fighter& f, float distance) {
    auto& a = f.animation;
    auto* j = f.skel.jointTable;
    const bool release = a.releaseClip != nullptr;
    const bool rollAttack = (f.windup && RecruitRoll(f.kit->id, f.action, f.burst)) ||
                            (release && RecruitRoll(f.kit->id, a.releaseAction, a.releaseBurst));
    const bool running = a.following && !f.windup && !release && !f.guarding && !f.recovery &&
                         !a.rejoinTicks && distance > (a.curl > 0 ? 4.8f : 5.6f);
    const bool tuck = running || (rollAttack && (f.windup ? f.windup <= f.poseWindup / 2 + 2 : a.releaseAge <= 4));
    a.curl = std::clamp(a.curl + (tuck ? 0.34f : -0.34f), 0.0f, 1.0f);
    if (a.curl >= 1.0f) {
        const float travel = distance / (1700.0f * f.kit->scale);
        a.rollAngle = std::fmod(a.rollAngle + (rollAttack ? std::max(travel, 0.6f) : travel), 2.0f * M_PI);
        a.spring = 6;
        return;
    }
    const float fold = a.curl;
    const float rebound = a.spring && !tuck ? std::sin((6 - a.spring) * M_PI / 6.0f) : 0.0f;
    if (a.spring) --a.spring;
    const bool striking = !rollAttack && !f.guarding && (f.windup || release);
    const float step = std::clamp(distance / 3.0f, 0.0f, 1.0f);
    const float phase = a.stridePhase;
    const float sway = step * std::sin(phase * 2.0f * M_PI);
    const float dip = 650.0f * fold + 145.0f * step + 100.0f * std::fabs(sway) +
                      (f.guarding ? 180.0f : 0.0f) - 90.0f * rebound;
    j[0] = { static_cast<s16>(105.0f * sway), static_cast<s16>(2590.0f - dip), 50 };
    j[1] = {};
    j[2] = { -0x4000, 0, -0x4000 };
    j[3] = {};
    for (int thigh : { 4, 7 }) {
        const float t = std::fmod(phase + (thigh == 4 ? 0.0f : 0.5f), 1.0f);
        // Travel back at ground speed during stance. The returning foot clears the floor.
        const float swing = std::max(0.0f, 2.0f * t - 1.0f);
        const float z = step * 780.0f * (t < 0.5f ? 1.0f - 4.0f * t : -std::cos(swing * M_PI));
        const float y = j[0].y - 500.0f - 340.0f * step * std::sin(swing * M_PI);
        const float d = std::min(2200.0f, std::sqrt(y * y + z * z));
        const float hip = std::atan2(-z, y) - std::acos(std::clamp((d*d + 220000.0f) / (2300.0f*d), -1.0f, 1.0f));
        const float bend = std::acos(std::clamp((d*d - 2425000.0f) / 2415000.0f, -1.0f, 1.0f));
        j[thigh] = { 0, 0, static_cast<s16>(hip * (32768.0f / M_PI)) };
        j[thigh+1] = { 0, 0, static_cast<s16>(bend * (32768.0f / M_PI)) };
        j[thigh+2] = { 0, static_cast<s16>(thigh == 4 ? -2400 : 2400),
                       static_cast<s16>(-0x4000 - j[thigh].z - j[thigh+1].z) };
    }

    // Fitted chest, weapon arm and supporting arm, in degrees. Keep the blade outside the
    // belly as it rises, bring both hands together for contact and follow through low.
    using Pose = std::array<Vec3s, 7>;
    static constexpr Pose walk = {{ {90,0,90}, {3,-42,165}, {-48,18,-52}, {8,1,52},
                                    {1,46,183}, {15,-16,-52}, {-14,-74,2} }};
    static constexpr Pose guard = {{ {90,0,96}, {-9,-50,155}, {-46,18,-54}, {8,22,52},
                                     {11,24,159}, {37,-16,-82}, {-14,-72,-4} }};
    static constexpr Pose raise = {{ {94,16,88}, {-46,-71,149}, {-54,18,-77}, {8,54,61},
                                     {9,16,138}, {29,-16,-61}, {-14,-39,4} }};
    static constexpr Pose hit = {{ {86,-8,114}, {31,-40,131}, {-86,18,-53}, {-5,65,89},
                                   {-57,-5,116}, {27,-16,-69}, {-14,-44,3} }};
    static constexpr Pose finish = {{ {86,-8,114}, {39,-36,129}, {-61,18,-63}, {2,44,89},
                                      {-58,1,128}, {22,-16,-75}, {-14,-29,7} }};
    const Pose* from = &walk;
    const Pose* to = &guard;
    float mix = f.guarding || f.target || f.cooldown || rollAttack ? 1.0f : 0.0f;
    if (striking && f.windup) {
        const float wind = static_cast<float>(f.poseWindup - f.windup + 1) / (f.poseWindup + 1);
        from = wind < 0.68f ? &guard : &raise;
        to = wind < 0.68f ? &raise : &hit;
        mix = wind < 0.68f ? wind / 0.68f : (wind - 0.68f) / 0.32f;
    } else if (striking) {
        from = a.releaseAge < 4 ? &hit : &finish;
        to = a.releaseAge < 4 ? &finish : &guard;
        mix = a.releaseAge < 4 ? (a.releaseAge - 1) / 3.0f : std::min(1.0f, (a.releaseAge - 4) / 4.0f);
    }
    const float ease = mix * mix * (3.0f - 2.0f * mix);
    const auto angle = [ease](s16 x, s16 y) {
        return static_cast<s16>(static_cast<int>((x + (y - x) * ease) * (32768.0f / 180)));
    };
    for (size_t i = 0; i < from->size(); ++i) {
        const auto& u = (*from)[i];
        const auto& v = (*to)[i];
        j[10+i] = { angle(u.x,v.x), angle(u.y,v.y), angle(u.z,v.z) };
    }
    j[10].y += static_cast<s16>(850.0f * sway);
    j[10].z += static_cast<s16>(6900.0f * fold - 1600.0f * rebound);
    j[17] = { 0, 0, static_cast<s16>(3000.0f * fold - 0.55f * (j[10].z - 0x4000)) };
}

struct GroundedRecruitRig {
    float thigh, shin, hip, ankle, stepDistance, kneeRoom;
};

void PoseGroundedRecruitLeg(Vec3s* joints, float thigh, float shin, float down, float forward) {
    constexpr float AngleUnits = 32768.0f / static_cast<float>(M_PI);
    const float lengthSquared = down * down + forward * forward;
    const float cosine = (lengthSquared - thigh * thigh - shin * shin) / (2 * thigh * shin);
    const float knee = std::acos(std::clamp(cosine, -1.0f, 1.0f));
    const float hip = std::atan2(-forward, down) - std::atan2(shin * std::sin(knee), thigh + shin * std::cos(knee));
    joints[0] = { 0, 0, static_cast<s16>(std::lround(hip * AngleUnits)) };
    joints[1] = { 0, 0, static_cast<s16>(std::lround(knee * AngleUnits)) };
    joints[2].z = static_cast<s16>(-0x4000 - joints[0].z - joints[1].z);
}

constexpr GroundedRecruitRig ZoraRig{ 1400, 1500, 250, 440, 42, 62 };

float GroundedEase(float value) {
    return value * value * (3.0f - 2.0f * value);
}

void PoseZoraKokiriStride(Vec3s* joints, const GroundedRecruitRig& rig, float scale, float distance, float& phase,
                          float& step, int fighter = -1, bool ready = false, float prepare = 0, float contact = 0) {
    const float targetStep = std::min(distance / 2.5f, 1.0f);
    step += std::clamp(targetStep - step, -0.42f, 0.52f);
    phase = std::fmod(phase + distance / rig.stepDistance, 1.0f);
    const float amplitude = step * rig.stepDistance / (4.0f * scale);
    const float brace = ready ? (1.0f - step) * 185.0f : 0.0f;
    const float weightShift = (1.0f - step) * (140.0f * contact - 75.0f * prepare);
    const float legReach = rig.thigh + rig.shin - rig.kneeRoom;
    const float footReach = amplitude + brace + std::fabs(weightShift);
    const float kneeBend = (ready ? 55.0f : 0.0f) + 130.0f * prepare + 60.0f * contact;
    const float pelvis = std::sqrt(legReach * legReach - footReach * footReach) - kneeBend;
    joints[0] = { 0, static_cast<s16>(std::lround(rig.hip + rig.ankle + pelvis)), static_cast<s16>(std::lround(weightShift)) };

    for (int leg = 0; leg < 2; ++leg) {
        const float cycle = std::fmod(phase + 0.5f * leg, 1.0f);
        const float swing = std::max(0.0f, 2.0f * cycle - 1.0f);
        // The stance half travels backward by half a stride as the actor moves forward.
        const float foot = cycle < 0.5f ? 1.0f - 4.0f * cycle : 2.0f * GroundedEase(swing) - 1.0f;
        const float lift = 0.86f * amplitude * swing * (1.0f - swing);
        const float forward = amplitude * foot + (leg ? brace : -brace) - weightShift;
        // Both right leg segments on the freed family rig are one model unit shorter.
        const float trim = fighter == TESS_RECRUIT_SKULLTULA_FAMILY && leg == 1 ? 1.0f : 0.0f;
        PoseGroundedRecruitLeg(&joints[2 + 3 * leg], rig.thigh - trim, rig.shin - trim, pelvis - lift, forward);
    }

    constexpr int Torso = 8;
    constexpr int LeftShoulder = 9, LeftElbow = 10;
    constexpr int RightShoulder = 12, RightElbow = 13;
    const float counterSwing = step * std::sin(phase * 2.0f * static_cast<float>(M_PI));
    // The Kokiri idle pose holds both hands behind the hips. Free the arms before a punch or cast.
    const bool freeHands = fighter == TESS_RECRUIT_SKULLTULA_FAMILY || fighter == TESS_RECRUIT_KNOW_IT_ALL_BROTHER ||
                           fighter == TESS_RECRUIT_FADO;
    if (freeHands) {
        joints[LeftShoulder] = ready ? Vec3s{ 2400, -2600, 28236 } : Vec3s{ 2100, -1800, 32036 };
        joints[RightShoulder] = ready ? Vec3s{ -2600, 3000, 28536 } : Vec3s{ -2100, 1800, 32036 };
        joints[LeftElbow] = ready ? Vec3s{ 0, 1100, -12000 } : Vec3s{ 0, 500, -2600 };
        joints[RightElbow] = ready ? Vec3s{ 0, -800, -13000 } : Vec3s{ 0, -500, -2600 };
        if (fighter == TESS_RECRUIT_FADO && !ready) {
            joints[LeftShoulder].y = -3600;
            joints[RightShoulder].y = 3600;
        }
    }
    const int readyBend = ready && !freeHands ? 2100 : 0;
    joints[Torso].x += static_cast<s16>(650.0f * counterSwing);
    joints[Torso].z += static_cast<s16>((ready ? 700.0f : 0.0f) + 780.0f * step);
    joints[LeftShoulder].z += static_cast<s16>(1700.0f * counterSwing - readyBend);
    joints[RightShoulder].z -= static_cast<s16>(1700.0f * counterSwing + readyBend);
    joints[LeftElbow].z -= readyBend;
    joints[RightElbow].z -= readyBend;
}

void PoseFadoCast(const Fighter& f, Vec3s* joints, float contact) {
    // Gather with both hands, then send the right palm forward before the projectile leaves.
    Vec3s gather[] = { { 2400, -2600, 25000 }, { 0, 1100, -17200 }, { 0, 0, 2500 },
                       { -2600, 3700, 26400 }, { 0, -1300, -19000 }, { -1800, 0, 4200 } };
    Vec3s release[] = { { 2300, -2200, 25300 }, { 0, 950, -17000 }, { 0, 0, 900 },
                        { -1800, 4600, 20000 }, { 0, -1800, -15500 }, { -4800, 0, 1000 } };
    const float phase = f.windup ? 1.0f - static_cast<float>(f.windup - 1) / std::max(f.poseWindup, f.windup) : 1.0f;
    const float weight = f.windup ? GroundedEase(std::min(1.0f, phase / 0.55f)) : contact;
    const float drive = GroundedEase(std::clamp((phase - 0.55f) / 0.45f, 0.0f, 1.0f));
    joints[8].x += static_cast<s16>(weight * std::lerp(650.0f, -550.0f, drive));
    joints[8].z += static_cast<s16>(weight * std::lerp(-900.0f, 1100.0f, drive));
    SkelAnime_InterpFrameTable(ARRAY_COUNT(gather), gather, gather, release, drive);
    SkelAnime_InterpFrameTable(ARRAY_COUNT(gather), &joints[9], &joints[9], gather, weight);
}

void PoseZoraKokiriFamily(Fighter& f, float distance) {
    const u8 id = f.kit->id;
    const bool zora = id == TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR || id == TESS_RECRUIT_ZORA_SHOPKEEPER ||
                      id == TESS_RECRUIT_ZORA_COURIER;
    const bool fado = id == TESS_RECRUIT_FADO;
    const bool brother = id == TESS_RECRUIT_KNOW_IT_ALL_BROTHER;
    const bool family = id == TESS_RECRUIT_SKULLTULA_FAMILY;
    if ((!zora && !fado && !brother && !family) || f.skel.limbCount != (zora ? 20 : 16)) return;

    constexpr GroundedRecruitRig fadoRig{ 800, 750, 300, 350, 28, 50 };
    constexpr GroundedRecruitRig brotherRig{ 650, 600, 600, 350, 25, 48 };
    constexpr GroundedRecruitRig familyRig{ 1401, 1451, 459, 417, 40, 165 };
    const auto& rig = zora ? ZoraRig : fado ? fadoRig : brother ? brotherRig : familyRig;
    auto& animation = f.animation;
    auto* joints = f.skel.jointTable;
    // The freed family's child rigs share the Kokiri joint order. Fit the root to its longer legs below.
    const char* neutral = zora ? gZoraIdleAnim : gKokiriIdleAnim;
    SkelAnime_GetFrameData((AnimationHeader*)neutral, 0, f.skel.limbCount, joints);

    const bool released = animation.releaseClip != nullptr;
    const bool ready = f.target || f.guarding || f.windup || released;
    float prepare = f.windup ? GroundedEase(std::clamp(1.0f - static_cast<float>(f.windup - 1) / f.poseWindup, 0.0f, 1.0f))
                             : 0.0f;
    float contact = released ? 1.0f - GroundedEase(std::clamp((animation.releaseAge - 2) / 5.0f, 0.0f, 1.0f)) :
                               f.guarding ? 1.0f : 0.0f;
    const u8 action = released ? animation.releaseAction : f.action;
    const bool punch = (brother || family) && action != TESS_ACTION_RED_POTION && action != TESS_ACTION_REVIVE;
    if (punch && f.windup) {
        // Lead with the left arm. Drive the right hand through the final third of the windup.
        const float phase = static_cast<float>(f.poseWindup - f.windup + 1) / (f.poseWindup + 1);
        contact = GroundedEase(std::clamp(3.0f * phase - 2.0f, 0.0f, 1.0f));
        prepare = GroundedEase(std::clamp(1.5f * phase, 0.0f, 1.0f)) - contact;
    }
    PoseZoraKokiriStride(joints, rig, f.kit->scale, distance, animation.groundStepPhase, animation.groundStepWeight,
                         id, ready, prepare, contact);
    constexpr int Torso = 8;
    constexpr int LeftShoulder = 9, LeftElbow = 10;
    constexpr int RightShoulder = 12, RightElbow = 13, RightHand = 14;
    if (!f.windup && !released && !f.guarding) return;

    const bool burst = released ? animation.releaseBurst : f.burst;
    const auto aid = FieldAid(id, action, burst);
    const bool remedy = aid == RecruitAidKind::Potion || action == TESS_ACTION_RED_POTION || action == TESS_ACTION_REVIVE;
    const bool reveal = fado && (released ? animation.releaseLantern : RecruitReveal(id, action) && ConcealedPoe(f.target));
    if (fado && !remedy && !reveal) {
        PoseFadoCast(f, joints, contact);
        return;
    }
    const bool ward = aid == RecruitAidKind::Bubble || aid == RecruitAidKind::TrialHeal || f.guarding || reveal;
    const bool launch = id == TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR || fado;
    const bool thrust = !burst && BasicScoutSpear(id, action);
    const bool dispatch = aid == RecruitAidKind::Dispatch;
    const bool wide = burst || action == TESS_ACTION_L100;

    const bool cast = (launch && !thrust) || ward || dispatch || remedy;
    const float leftSupport = ward ? 1.0f : dispatch || (family && (f.ward || RecruitFinisher(f))) ? 0.68f : 0.35f;
    joints[Torso].x += static_cast<s16>(cast ? 1000.0f * (prepare - contact) : 3400.0f * prepare - 3300.0f * contact);
    joints[Torso].z += static_cast<s16>(-1100.0f * prepare + (wide ? 2700.0f : 1900.0f) * contact);
    if (punch && !cast) {
        joints[LeftShoulder].z += static_cast<s16>(-6400.0f * prepare + 2200.0f * contact);
        joints[LeftElbow].z += static_cast<s16>(3000.0f * prepare + 5800.0f * contact);
        joints[RightShoulder].y += static_cast<s16>(12500.0f * prepare - 5350.0f * contact);
        joints[RightShoulder].z += static_cast<s16>(7500.0f * prepare - 15400.0f * contact);
        joints[RightElbow].z += static_cast<s16>(-7800.0f * prepare + 11800.0f * contact);
        return;
    }
    joints[RightShoulder].y += static_cast<s16>(cast ? 650.0f * prepare - 900.0f * contact :
                                                       3400.0f * prepare - (thrust ? 950.0f : 3000.0f) * contact);
    joints[RightShoulder].z += static_cast<s16>((cast ? -5400.0f : 5700.0f) * prepare -
                                               (remedy ? 6600.0f : 11900.0f) * contact);
    joints[RightElbow].z += static_cast<s16>(-5400.0f * prepare + (remedy ? -4300.0f : 2500.0f) * contact);
    joints[RightHand].z += static_cast<s16>((thrust ? -2100.0f : 1400.0f) * contact);
    joints[LeftShoulder].z -= static_cast<s16>(leftSupport * (4300.0f * prepare + 9700.0f * contact));
    joints[LeftElbow].z -= static_cast<s16>(leftSupport * (5300.0f * prepare - 1200.0f * contact));
}

bool UsesBorrowedLegs(u8 id) {
    return id == TESS_RECRUIT_GRANNY || id == TESS_RECRUIT_FISHING_POND_OWNER ||
           id == TESS_RECRUIT_LAKESIDE_SCIENTIST || id == TESS_RECRUIT_HAPPY_MASK_SALESMAN;
}

constexpr int SeatedLegLimbCount = 16;
constexpr int SeatedLegJointCount = SeatedLegLimbCount + 1;

bool HasSeatedLegs(const Fighter& f) {
    const auto& legs = f.auxiliarySkel;
    // The live skeleton patcher can swap these pointers without resizing the joint table.
    return f.seatedLegsHeader && legs.skeletonHeader == f.seatedLegsHeader &&
           legs.skeleton == f.seatedLegsHeader->segment && legs.limbCount == SeatedLegJointCount &&
           legs.dListCount == SeatedLegLimbCount && legs.jointTable;
}

Vec3f SeatedLegScale(u8 id) {
    if (id == TESS_RECRUIT_GRANNY) return { 0.56f, 0.80f, 0.56f };
    if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST) return { 0.67f, 0.72f, 0.65f };
    if (id == TESS_RECRUIT_HAPPY_MASK_SALESMAN) return { 0.67f, 0.79f, 0.64f };
    return { 0.75f, 1.0f, 0.67f };
}

void PlantBorrowedBoots(SkelAnime& legs) {
    // These heel and toe vertices bound the soles through the borrowed idle/walk blend.
    constexpr Vec3f sole[] = { { 1334.0f, 608.0f, -471.0f }, { 993.0f, 607.0f, 440.0f },
                              { -251.0f, 599.0f, 333.0f } };
    auto* joints = legs.jointTable;
    Vec3f root{ static_cast<float>(joints[0].x), static_cast<float>(joints[0].y), static_cast<float>(joints[0].z) };
    float floor = std::numeric_limits<float>::max();
    Matrix_Push();
    Matrix_Translate(0.0f, 0.0f, 0.0f, MTXMODE_NEW);
    Matrix_TranslateRotateZYX(&root, &joints[1]);
    for (const int hip : { 2, 5 }) {
        Matrix_Push();
        for (int index = hip; index < hip + 3; ++index) {
            const auto& pos = static_cast<const StandardLimb*>(legs.skeleton[index - 1])->jointPos;
            Vec3f offset{ static_cast<float>(pos.x), static_cast<float>(pos.y), static_cast<float>(pos.z) };
            Matrix_TranslateRotateZYX(&offset, &joints[index]);
        }
        for (auto point : sole) {
            if (hip == 5) point.z = -point.z;
            Vec3f transformed;
            Matrix_MultVec3f(&point, &transformed);
            floor = std::min(floor, transformed.y);
        }
        Matrix_Pop();
    }
    Matrix_Pop();
    joints[0].y = static_cast<s16>(std::lround(joints[0].y - floor));
}

bool SampleSeatedLegs(Fighter& f) {
    if (!HasSeatedLegs(f)) return false;
    auto& legs = f.auxiliarySkel;

    const bool granny = f.kit->id == TESS_RECRUIT_GRANNY;
    const float stride = f.animation.strideAmount * (granny ? 0.6f : 0.85f);
    // The borrowed rig uses joint slots zero through seven for the root and lower body.
    constexpr int legJoints = 8;
    std::array<Vec3s, legJoints> moving{};
    SkelAnime_GetFrameData((AnimationHeader*)object_daiku_Anim_000600, 0, legJoints, legs.jointTable);
    if (stride > 0.0f) {
        const int frame = static_cast<int>(f.animation.stridePhase * (LastFrame(object_daiku_Anim_000C44) + 1));
        SkelAnime_GetFrameData((AnimationHeader*)object_daiku_Anim_000C44, frame, legJoints, moving.data());
        SkelAnime_InterpFrameTable(legJoints, legs.jointTable, legs.jointTable, moving.data(), stride);
    }
    PlantBorrowedBoots(legs);
    const auto scale = SeatedLegScale(f.kit->id);
    const auto& hip = legs.jointTable[0];
    f.skel.jointTable[0] = { static_cast<s16>(hip.x * scale.x), static_cast<s16>(hip.y * scale.y),
                            static_cast<s16>(hip.z * scale.z) };
    return true;
}

struct SeatedGesture {
    float prepare;
    float reach;
};

SeatedGesture SeatedReleasePose(const Fighter& f) {
    if (f.windup) {
        const float prepare = 1.0f - static_cast<float>(f.windup) / std::max(f.poseWindup, f.windup);
        return { prepare, 0.0f };
    }
    if (f.animation.releaseClip) {
        const float reach = std::clamp((7.0f - f.animation.releaseAge) / 6.0f, 0.0f, 1.0f);
        return { 0.0f, reach * reach * (3.0f - 2.0f * reach) };
    }
    return { 0.0f, f.kit->id == TESS_RECRUIT_KING_ZORA && f.guarding ? 0.4f : 0.0f };
}

void FitSeatedArm(Vec3s& joint, Vec3s prepare, Vec3s reach, const SeatedGesture& gesture) {
    const auto aim = [&gesture](s16 angle, s16 draw, s16 extend) {
        return static_cast<s16>(angle + static_cast<s16>(draw - angle) * gesture.prepare +
                                static_cast<s16>(extend - angle) * gesture.reach);
    };
    joint = { aim(joint.x, prepare.x, reach.x), aim(joint.y, prepare.y, reach.y), aim(joint.z, prepare.z, reach.z) };
}

void PosePoeCollector(Fighter& f, float step, const SeatedGesture& gesture) {
    auto* joints = f.skel.jointTable;
    // Remove the shop offset and set the robe's original legs under its body.
    joints[0].y = -1000;
    joints[0].z = -2000;
    for (const int hip : { 3, 5 }) {
        const int swing = static_cast<int>((hip == 3 ? step : -step) * 2900.0f);
        joints[hip].z = static_cast<s16>(-0x4000 + swing);
        joints[hip + 1].z = static_cast<s16>(-8250 - swing + std::max(0, swing) / 2);
    }
    // Retain the original stick swing and turn the robe into its follow-through.
    joints[7].x += static_cast<s16>(1300.0f * gesture.reach - 700.0f * step);
}

void PoseKingZora(Fighter& f, float step, const SeatedGesture& gesture) {
    auto* joints = f.skel.jointTable;
    constexpr s16 FootAngle = -3300;
    constexpr float SoleBelowAnkle = 1805.0f;
    constexpr float HipBelowRoot = 2000.0f;
    float extension = 0.0f;
    joints[1] = { -0x4000, 0, -0x4000 };
    for (const int hip : { 2, 5 }) {
        const float swing = hip == 2 ? step : -step;
        const s16 thigh = static_cast<s16>(-8500.0f - 2350.0f * swing);
        const s16 knee = static_cast<s16>(11300.0f + 3100.0f * std::max(0.0f, swing) + 700.0f * gesture.prepare);
        const s16 shin = static_cast<s16>(thigh + knee);
        joints[hip] = { 0, 0, thigh };
        joints[hip + 1] = { 0, 0, knee };
        joints[hip + 2] = { 0, 0, static_cast<s16>(FootAngle - shin) };
        // The original thigh and shin offsets are 2700 and 3748. Plant the lower sole.
        extension = std::max(extension, 2700.0f * Math_CosS(thigh) + 3748.0f * Math_CosS(shin));
    }
    joints[0].x = static_cast<s16>(230.0f * step);
    joints[0].y = static_cast<s16>(HipBelowRoot + extension + SoleBelowAnkle);
    joints[0].z = -3000;
    joints[8].z += static_cast<s16>(step * 650.0f - gesture.reach * 950.0f);
    joints[9].z += static_cast<s16>(1300.0f * gesture.prepare - 4200.0f * gesture.reach);
    joints[10].z += static_cast<s16>(1700.0f * gesture.prepare - 5700.0f * gesture.reach);
}

void PoseKingZoraBrace(const Fighter& f, s32 limb, Vec3f& position, Vec3s& rotation) {
    if (f.skel.limbCount != 12 || limb < 8 || limb > 10) return;
    const bool preparing = f.windup && FieldAid(f.kit->id, f.action, f.burst) == RecruitAidKind::Anchor;
    if (!preparing && !f.guarding) return;

    const auto gesture = SeatedReleasePose(f);
    const float hold = GroundedEase(std::clamp((f.guarding - 1.0f) / 5.0f, 0.0f, 1.0f));
    const float brace = preparing ? 0.82f * GroundedEase(gesture.prepare)
                                  : hold * (0.85f + (f.animation.releaseClip ? 0.15f * gesture.reach : 0.0f));
    if (limb == 8) {
        rotation.z += static_cast<s16>(1500.0f * brace);
        return;
    }
    // The wrists attach directly to the mantle. Slide their roots under its front edge as he leans in.
    const bool left = limb == 9;
    position.x += 2480.0f * brace;
    position.y += 1820.0f * brace;
    position.z += (left ? 710.0f : -710.0f) * brace;
    FitSeatedArm(rotation, rotation, { rotation.x, static_cast<s16>(left ? -4600 : 4600), 8000 }, { 0.0f, brace });
}

void PoseSeatedRecruits(Fighter& f, float distance) {
    const u8 id = f.kit->id;
    if (id != TESS_RECRUIT_GRANNY && id != TESS_RECRUIT_POE_COLLECTOR &&
        id != TESS_RECRUIT_FISHING_POND_OWNER && id != TESS_RECRUIT_KING_ZORA) return;
    if (f.skel.limbCount != (id == TESS_RECRUIT_GRANNY ? 6 : id == TESS_RECRUIT_FISHING_POND_OWNER ? 9 : 12)) return;

    auto* joints = f.skel.jointTable;
    const auto gesture = SeatedReleasePose(f);
    const float phase = f.animation.stridePhase * (2.0f * static_cast<float>(M_PI));
    const float step = std::sin(phase) * (id == TESS_RECRUIT_KING_ZORA ? std::min(distance / 4.0f, 1.0f)
                                                                       : f.animation.strideAmount);
    switch (id) {
        case TESS_RECRUIT_GRANNY:
            SampleSeatedLegs(f);
            joints[1].y -= 9083; // Face along the walking direction instead of toward the shop counter.
            joints[3].z += static_cast<s16>(550.0f * step);
            FitSeatedArm(joints[4], { 1600, -8000, -4800 }, { 1600, -13000, -7000 }, gesture);
            break;
        case TESS_RECRUIT_POE_COLLECTOR:
            PosePoeCollector(f, step, gesture);
            break;
        case TESS_RECRUIT_FISHING_POND_OWNER:
            SampleSeatedLegs(f);
            joints[1].y += static_cast<s16>(900.0f * step);
            FitSeatedArm(joints[5], { -4100, 6800, 12900 }, { -4100, 2600, 19100 }, gesture);
            FitSeatedArm(joints[6], { -277, 0, 15200 }, { -277, 1000, -2100 }, gesture);
            FitSeatedArm(joints[7], { -4000, 1000, 5200 }, { 0, 0, 0 }, gesture);
            break;
        case TESS_RECRUIT_KING_ZORA:
            PoseKingZora(f, step, gesture);
            break;
    }
}

void PoseTownRecruits(Fighter& f, const PoseSample& sample, float distance) {
    const u8 id = f.kit->id;
    const bool cuccoLady = id == TESS_RECRUIT_CUCCO_LADY;
    const bool guru = id == TESS_RECRUIT_GURU_GURU;
    const bool scrub = id == TESS_RECRUIT_BUSINESS_SCRUB;
    const bool pierre = id == TESS_RECRUIT_PIERRE;
    if (!cuccoLady && !guru && !scrub && !pierre && id != TESS_RECRUIT_LAKESIDE_SCIENTIST &&
        id != TESS_RECRUIT_HAPPY_MASK_SALESMAN) return;
    const int jointCount = cuccoLady || guru ? 16 : scrub ? 18 : pierre ? 28 :
                           id == TESS_RECRUIT_LAKESIDE_SCIENTIST ? 13 : 9;
    if (f.skel.limbCount != jointCount) return;

    auto* joints = f.skel.jointTable;
    auto& animation = f.animation;
    const float phase = animation.stridePhase;
    const float turn = phase * (2.0f * static_cast<float>(M_PI));
    const float step = animation.strideAmount;
    const auto gesture = SeatedReleasePose(f);
    const float prepare = gesture.prepare;
    const float reach = gesture.reach;
    if (cuccoLady || guru) {
        constexpr GroundedRecruitRig cuccoRig{ 1200, 1500, 459, 574, 30, 65 };
        constexpr GroundedRecruitRig guruRig{ 1200, 1500, 250, 399, 30, 180 };
        const auto& rig = cuccoLady ? cuccoRig : guruRig;
        if (step > 0.0f || f.windup || animation.releaseClip) {
            const float span = step * rig.stepDistance / (4.0f * f.kit->scale);
            const float down = std::sqrt((rig.thigh + rig.shin - rig.kneeRoom) *
                                         (rig.thigh + rig.shin - rig.kneeRoom) - span * span);
            joints[0].y = static_cast<s16>(rig.hip + rig.ankle + down);
            joints[1] = { -0x4000, 0, -0x4000 };
            for (int leg = 0; leg < 2; ++leg) {
                const float cycle = std::fmod(phase + 0.5f * leg, 1.0f);
                const float rise = std::max(0.0f, 2.0f * cycle - 1.0f);
                const float foot = cycle < 0.5f ? 1.0f - 4.0f * cycle : -std::cos(rise * M_PI);
                auto* hip = &joints[2 + leg * 3];
                hip[2] = { 0, static_cast<s16>(leg ? 1150 : -1150), 0 };
                PoseGroundedRecruitLeg(hip, rig.thigh, rig.shin, down - 0.38f * span * std::sin(rise * M_PI), span * foot);
            }
        }
        if (cuccoLady) {
            const float swing = step * std::sin(turn);
            joints[8].z += static_cast<s16>(-1050.0f * prepare + 2300.0f * reach);
            joints[9].z += static_cast<s16>(-1300.0f * swing - 2100.0f * reach);
            joints[12].z += static_cast<s16>(1300.0f * swing + 3400.0f * prepare - 6000.0f * reach);
            joints[13].z += static_cast<s16>(-2850.0f * prepare + 3650.0f * reach);
        } else {
            // Turn the chest, box, crank and horn together. The native animation keeps the hands on the instrument.
            joints[8].x += static_cast<s16>(600.0f * step * std::sin(turn) + 1300.0f * (prepare - reach));
            joints[8].z += static_cast<s16>(-1450.0f * prepare + 3450.0f * reach);
        }
        return;
    }

    if (scrub || pierre) {
        const bool hopping = step > 0.0f && !f.windup && !animation.releaseClip && !f.guarding;
        const float lift = distance > 0.0f ? 1.0f : step;
        const float hop = std::sin(phase * static_cast<float>(M_PI));
        if (hopping && scrub) {
            const int frame = static_cast<int>(std::lround(6.0f * hop * lift));
            SkelAnime_GetFrameData((AnimationHeader*)gBusinessScrubLeaveBurrowAnim, frame, f.skel.limbCount, joints);
        }
        if (hopping) {
            joints[0].y += static_cast<s16>((scrub ? 410.0f : 690.0f) * hop * hop * lift);
            // Ease the visible body between landings without moving the collision cylinder.
            const float travelOffset = phase * phase * (3.0f - 2.0f * phase) - phase;
            joints[0].z += static_cast<s16>(30.0f * travelOffset * lift / f.kit->scale);
        }
        if (scrub && sample.clip == gBusinessScrubAnim_1EC) {
            // The native spitter lives in a burrow. Align its exposed feet to the companion's ground.
            joints[0].y = 2241;
        } else if (pierre) {
            // The rigid stake plants first. Only the straw body above it winds and sweeps.
            joints[2].y += static_cast<s16>(-2100.0f * hop * (hopping ? step : 0.0f) + 3000.0f * prepare -
                                            4200.0f * reach - (f.guarding ? 1250.0f : 0.0f));
            joints[2].x += static_cast<s16>(-4100.0f * prepare + 5500.0f * reach);
            joints[12].y += static_cast<s16>(-1400.0f * reach);
            joints[18].y += static_cast<s16>(2600.0f * prepare - 3200.0f * reach);
        }
        return;
    }

    const bool borrowedLegs = SampleSeatedLegs(f);
    if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST) {
        // Keep the forward chin and rounded shoulders while lifting the head out of the lab hunch.
        joints[9].z -= 850;
        joints[10].z -= 6850;
        joints[11].z += 1900;
        joints[2].x += static_cast<s16>(720.0f * step * std::sin(turn));
        joints[2].z += static_cast<s16>(-1150.0f * prepare + 2850.0f * reach);
        joints[3].z -= static_cast<s16>(2600.0f * prepare + 5000.0f * reach);
        joints[4].z += static_cast<s16>(-2400.0f * prepare + 3900.0f * reach);
        joints[6].z -= static_cast<s16>(4500.0f * prepare + 6900.0f * reach);
        joints[7].z += static_cast<s16>(-3400.0f * prepare + 6200.0f * reach);
    } else {
        // The stock shopkeeper has only a torso. Seat its hem over the borrowed hips.
        if (borrowedLegs) {
            joints[0].y += 400;
            joints[0].z -= 240;
        }
        joints[1].x += static_cast<s16>(450.0f * step * std::sin(turn));
        // Open the left hand to the side while the right hand makes the release gesture.
        FitSeatedArm(joints[2], { 8415, -6732, 20520 }, { 10541, -9296, 17615 }, gesture);
        FitSeatedArm(joints[3], { -8874, 5992, -17872 }, { -12613, 2487, -20755 }, gesture);
        FitSeatedArm(joints[5], { -636, 22299, -3975 }, { -8732, 31585, -16956 }, gesture);
        FitSeatedArm(joints[6], { 11458, 4430, 27602 }, { 6898, 961, 7286 }, gesture);
    }
}

bool AdultSheikBladePose(const Fighter& f, u8 action, bool burst) {
    return f.kit->skeleton == gSheikSkel && !burst && !Tesseract_TrialRunning() && action == TESS_ACTION_L40;
}

float SageAndBladeEase(float value) {
    const float t = std::clamp(value, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

void PoseSageAndBladeTravel(Fighter& f, const PoseSample& sample, Vec3s* joints, float distance) {
    const bool impa = f.kit->id == TESS_RECRUIT_IMPA;
    const bool nabooru = f.kit->id == TESS_RECRUIT_NABOORU;
    const bool sheik = f.kit->skeleton == gSheikSkel;
    auto& animation = f.animation;
    if (f.kit->id == TESS_RECRUIT_RAURU && f.skel.limbCount == 11) {
        // Leave at least five updates per step even when catching up to the lead.
        constexpr float Stride = 56.0f;
        const bool casting = f.windup || animation.releaseClip || f.guarding;
        const float advance = std::min(distance / Stride, 0.1f);
        animation.groundStepPhase = std::fmod(animation.groundStepPhase + advance, 1.0f);
        const float targetWeight = casting ? 0.0f : std::min(distance / 3.0f, 1.0f);
        animation.groundStepWeight += std::clamp(targetWeight - animation.groundStepWeight, -0.38f, 0.48f);
        if (!casting) {
            // The robe is a single floor-pivoted limb. Counterturn it under the shoulders
            // and swing the sleeves past the sash without lifting the hem off the ground.
            const float phase = animation.groundStepPhase * (2.0f * static_cast<float>(M_PI));
            const float step = animation.groundStepWeight * std::sin(phase);
            const float weight = animation.groundStepWeight * std::cos(phase);
            joints[0].x += static_cast<s16>(155.0f * weight);
            joints[2].x += static_cast<s16>(780.0f * step);
            joints[2].z += static_cast<s16>(440.0f * weight);
            joints[3].z += static_cast<s16>(2900.0f * step);
            joints[4].z -= static_cast<s16>(420.0f * step);
            joints[6].z -= static_cast<s16>(2900.0f * step);
            joints[7].z += static_cast<s16>(420.0f * step);
            joints[10].y -= static_cast<s16>(1080.0f * step);
        } else if (f.action != TESS_ACTION_RED_POTION && f.action != TESS_ACTION_REVIVE) {
            const float prepare = f.windup && f.poseWindup
                                      ? SageAndBladeEase(1.0f - static_cast<float>(f.windup - 1) / f.poseWindup) : 0.0f;
            const float settle = animation.releaseClip
                                     ? 1.0f - SageAndBladeEase((animation.releaseAge - 1) / 6.0f) : 0.0f;
            joints[2].x += static_cast<s16>(-700.0f * prepare + 480.0f * settle);
        }
        return;
    }
    if ((!impa && !nabooru && !sheik) || f.skel.limbCount != (nabooru ? 19 : 17)) return;

    constexpr GroundedRecruitRig ImpaLegs{ 1650, 1500, 400, 385, 43, 45 };
    constexpr GroundedRecruitRig NabooruLegs{ 1500, 1414, -150, 285, 39, 46 };
    constexpr GroundedRecruitRig SheikLegs{ 1250, 1250, 350, 420, 37, 40 };
    const auto& rig = impa ? ImpaLegs : nabooru ? NabooruLegs : SheikLegs;
    const float targetWeight = std::min(distance / 2.8f, 1.0f);
    animation.groundStepWeight += std::clamp(targetWeight - animation.groundStepWeight, -0.40f, 0.50f);
    animation.groundStepPhase = std::fmod(animation.groundStepPhase + distance / rig.stepDistance, 1.0f);
    if (f.evade || sample.clip == gPlayerAnim_link_fighter_Lside_jump || f.windup || animation.releaseClip ||
        f.guarding || animation.groundStepWeight <= 0.0f) {
        return;
    }

    const float step = animation.groundStepWeight;
    const float amplitude = step * rig.stepDistance / (4.0f * f.kit->scale);
    const float limit = rig.thigh + rig.shin - rig.kneeRoom;
    const float down = std::sqrt(limit * limit - amplitude * amplitude);
    joints[0] = { 0, static_cast<s16>(std::lround(rig.hip + rig.ankle + down)), 0 };
    joints[1] = sheik ? Vec3s{ 0x7FFF, 0, 0 } : Vec3s{};
    if (!nabooru) joints[2] = sheik ? Vec3s{ 0x4000, 0, 0x4000 } : Vec3s{ -0x4000, 0, -0x4000 };
    for (int leg = 0; leg < 2; ++leg) {
        const float cycle = std::fmod(animation.groundStepPhase + 0.5f * leg, 1.0f);
        const float swing = std::max(0.0f, 2.0f * cycle - 1.0f);
        const float travel = cycle < 0.5f ? 1.0f - 4.0f * cycle : 2.0f * SageAndBladeEase(swing) - 1.0f;
        const float lift = amplitude * swing * (1.0f - swing);
        Vec3s* lower = &joints[(nabooru ? 2 : 3) + 3 * leg];
        const float thigh = sheik && leg == 0 ? 1251.0f : rig.thigh;
        PoseGroundedRecruitLeg(lower, thigh, rig.shin, down - lift, amplitude * travel);
        if (nabooru) {
            // Her thighs attach to an upright root. The other two rigs have a down-facing pelvis.
            MtxF rest, bend, thighPose;
            SkinMatrix_SetRotateZYX(&rest, -0x4000, 0, -0x4000);
            SkinMatrix_SetRotateZYX(&bend, 0, 0, lower[0].z);
            SkinMatrix_MtxFMtxFMult(&rest, &bend, &thighPose);
            Matrix_MtxFToZYXRotS(&thighPose, &lower[0], false);
        }
    }
}

struct BladeArmPose {
    Vec3f upper, forearm, edge;
};

Vec3f BladeDirection(Vec3f a, Vec3f b, float mix) {
    return { a.x + (b.x - a.x) * mix, a.y + (b.y - a.y) * mix, a.z + (b.z - a.z) * mix };
}

BladeArmPose BlendBladeArm(const BladeArmPose& a, const BladeArmPose& b, float mix) {
    return { BladeDirection(a.upper, b.upper, mix), BladeDirection(a.forearm, b.forearm, mix),
             BladeDirection(a.edge, b.edge, mix) };
}

MtxF BladeArmBasis(Vec3f x, Vec3f y) {
    guNormalize(&x.x, &x.y, &x.z);
    Vec3f z;
    Math3D_Vec3f_Cross(&x, &y, &z);
    guNormalize(&z.x, &z.y, &z.z);
    Math3D_Vec3f_Cross(&z, &x, &y);
    MtxF basis{};
    basis.xx = x.x; basis.yx = x.y; basis.zx = x.z;
    basis.xy = y.x; basis.yy = y.y; basis.zy = y.z;
    basis.xz = z.x; basis.yz = z.y; basis.zz = z.z;
    basis.ww = 1.0f;
    return basis;
}

void BladeRelativeJoint(const MtxF& parent, MtxF desired, Vec3s& joint) {
    MtxF inverse = parent, relative;
    std::swap(inverse.xy, inverse.yx);
    std::swap(inverse.xz, inverse.zx);
    std::swap(inverse.yz, inverse.zy);
    SkinMatrix_MtxFMtxFMult(&inverse, &desired, &relative);
    Matrix_MtxFToZYXRotS(&relative, &joint, false);
}

void FitBladeArm(const MtxF& chest, Vec3s* joints, const BladeArmPose& pose, bool shield) {
    const MtxF upper = BladeArmBasis(pose.upper, { 0.0f, 1.0f, 0.3f });
    Vec3f elbowGuide{ 0.0f, 1.0f, 0.3f };
    if (shield) {
        Vec3f z = pose.edge;
        Vec3f axis = pose.forearm;
        Math3D_Vec3f_Cross(&z, &axis, &elbowGuide);
    }
    const MtxF forearm = BladeArmBasis(pose.forearm, elbowGuide);
    BladeRelativeJoint(chest, upper, joints[0]);
    BladeRelativeJoint(upper, forearm, joints[1]);
    if (shield) return;
    // The sword mesh points along the palm's -Y axis. Keep that axis along the strike.
    Vec3f edge{ -pose.edge.x, -pose.edge.y, -pose.edge.z };
    Vec3f across{ -1.0f, 0.2f, 0.1f };
    Vec3f normal;
    Math3D_Vec3f_Cross(&across, &edge, &normal);
    Math3D_Vec3f_Cross(&edge, &normal, &across);
    const MtxF palm = BladeArmBasis(across, edge);
    BladeRelativeJoint(forearm, palm, joints[2]);
}

void PoseRecruitBlade(const Fighter& f, const PoseSample& sample, Vec3s* joints) {
    if (ZeldaFeintStrike(f)) {
        // Feint Strike hits immediately. Start extended, sweep across and settle back into guard.
        constexpr BladeArmPose contact{ { -.12f, .10f, .99f }, { .18f, .18f, .97f }, { -.25f, .32f, .91f } };
        constexpr BladeArmPose across{ { .24f, -.23f, .94f }, { .67f, -.17f, .72f }, { .94f, -.20f, .25f } };
        constexpr BladeArmPose guard{ { -.35f, -.84f, .41f }, { .09f, -.12f, .98f }, { -.45f, .49f, .74f } };
        const int age = f.animation.releaseAge - 1;
        const float sweep = SageAndBladeEase(age / 3.0f);
        const float settle = SageAndBladeEase((age - 3.0f) / (ZeldaBladeRecoveryTicks - 4));
        const float lean = 1.0f - settle;
        MtxF root, torso, chest;
        SkinMatrix_SetRotateZYX(&root, joints[ZeldaRoot].x, joints[ZeldaRoot].y, joints[ZeldaRoot].z);
        joints[ZeldaTorso].x += static_cast<s16>(5200.0f * sweep * lean);
        joints[ZeldaTorso].z += static_cast<s16>(1500.0f * lean);
        SkinMatrix_SetRotateZYX(&torso, joints[ZeldaTorso].x, joints[ZeldaTorso].y, joints[ZeldaTorso].z);
        SkinMatrix_MtxFMtxFMult(&root, &torso, &chest);
        FitBladeArm(chest, &joints[ZeldaRightUpperArm], BlendBladeArm(BlendBladeArm(contact, across, sweep), guard, settle), false);
        return;
    }
    const bool impa = f.kit->skeleton == gImpaSkel;
    const bool nabooru = f.kit->skeleton == gNabooruSkel;
    const bool sheik = f.kit->skeleton == gSheikSkel;
    if ((!impa && !nabooru && !sheik) || f.skel.limbCount != (nabooru ? 19 : 17) || f.evade ||
        sample.clip == gPlayerAnim_link_fighter_Lside_jump) {
        return;
    }
    const auto& animation = f.animation;
    const bool released = animation.releaseClip != nullptr;
    const u8 action = released ? animation.releaseAction : f.action;
    const bool burst = released ? animation.releaseBurst : f.burst;
    if (action == TESS_ACTION_RED_POTION || action == TESS_ACTION_REVIVE || animation.releaseSmoke ||
        (impa && (action == TESS_ACTION_L25 || action == TESS_ACTION_L55))) return;
    if (impa && action == TESS_ACTION_L40) return; // The flank step keeps its own landing.
    if (nabooru && IsMirrorReturn(action) && (f.windup || f.guarding || released)) return;

    const bool guard = !released && nabooru && !f.actionStagger &&
                       (f.guarding || (f.windup && (IsGuardTechnique(f) || action == TESS_ACTION_L70)));
    const bool attacking = f.windup || released;
    if (sheik && !AdultSheikBladePose(f, action, burst)) return;
    if (!attacking && !guard && (sheik || !TesseractGear::Worn(f.kit->id, TESS_MAIN_HAND))) return;

    constexpr BladeArmPose low{ { -.28f, -.94f, .20f }, { .13f, -.62f, .77f }, { -.35f, -.84f, .38f } };
    constexpr BladeArmPose ready{ { -.36f, -.83f, .44f }, { .12f, -.15f, .98f }, { -.38f, .34f, .86f } };
    constexpr BladeArmPose raised{ { -.73f, .18f, -.65f }, { -.19f, .82f, .54f }, { -.40f, .78f, .47f } };
    constexpr BladeArmPose cut{ { .12f, -.43f, .90f }, { .27f, -.30f, .91f }, { .29f, -.32f, .90f } };
    constexpr BladeArmPose parry{ { -.28f, -.70f, .65f }, { .24f, .46f, .86f }, { -.24f, .65f, .71f } };
    constexpr BladeArmPose mirrorLow{ { .35f, -.91f, .22f }, { .05f, -.64f, .76f }, { .82f, .04f, .56f } };
    constexpr BladeArmPose mirrorRaised{ { .34f, -.47f, .82f }, { -.42f, .14f, .90f }, { .13f, .04f, .99f } };
    constexpr BladeArmPose support{ { .49f, -.71f, .51f }, { -.16f, .19f, .97f }, { -.35f, -.29f, -.89f } };
    const float prep = f.windup && f.poseWindup
                           ? 1.0f - static_cast<float>(f.windup - 1) / f.poseWindup : 0.0f;
    float release = 0.0f;
    if (released) {
        const int last = LastFrame(animation.releaseClip);
        const int recovery = std::max(1, (last + 1 - ContactFrame(animation.releaseClip, last)) / 2);
        release = 1.0f - SageAndBladeEase(static_cast<float>(animation.releaseAge - 1) / recovery);
    }
    const float gather = attacking ? SageAndBladeEase(prep / .62f) : 0.0f;
    const float drive = attacking ? 0.62f * SageAndBladeEase((prep - .65f) / .35f) : 0.0f;
    BladeArmPose sword = f.target || attacking ? ready : low;
    if (guard) sword = BlendBladeArm(sword, parry, f.windup ? SageAndBladeEase(prep) : 1.0f);
    else if (released) sword = BlendBladeArm(ready, cut, release);
    else if (f.windup) sword = BlendBladeArm(BlendBladeArm(ready, raised, gather), cut, drive);

    const int torso = nabooru ? 8 : 9;
    const int left = nabooru ? 9 : 10;
    const int right = nabooru ? 12 : 13;
    if (attacking || guard) {
        std::array<Vec3s, 19> relaxed{};
        SkelAnime_GetFrameData((AnimationHeader*)f.kit->idle, 0, f.skel.limbCount, relaxed.data());
        // A strike uses the standing feet rather than the throw or casting pose underneath it.
        std::copy_n(relaxed.data(), torso, joints);
        joints[torso] = relaxed[torso];
    }
    MtxF root, chest, actionWeight, tilted, parent;
    const auto& rootAngles = joints[1];
    auto& chestAngles = joints[torso];
    SkinMatrix_SetRotateZYX(&root, rootAngles.x, rootAngles.y, rootAngles.z);
    SkinMatrix_SetRotateZYX(&chest, chestAngles.x, chestAngles.y, chestAngles.z);
    const float travel = std::max(drive, release);
    const s16 pitch = static_cast<s16>(-850.0f * gather + 1400.0f * travel);
    const s16 turn = static_cast<s16>(-2050.0f * gather + 4050.0f * travel);
    // Sheik's stock root flips the local Y and Z axes.
    SkinMatrix_SetRotateZYX(&actionWeight, pitch, sheik ? -turn : turn, 0);
    SkinMatrix_MtxFMtxFMult(&actionWeight, &chest, &tilted);
    Matrix_MtxFToZYXRotS(&tilted, &chestAngles, false);
    SkinMatrix_MtxFMtxFMult(&root, &tilted, &parent);
    FitBladeArm(parent, &joints[right], sword, false);
    if (nabooru) {
        const float lift = guard ? (f.windup ? SageAndBladeEase(prep) : 1.0f) : 0.0f;
        FitBladeArm(parent, &joints[left], BlendBladeArm(mirrorLow, mirrorRaised, lift), true);
    } else if (attacking) {
        // If Impa carries a parry knife, the off-hand mount points along +Y.
        FitBladeArm(parent, &joints[left], support, false);
    }
}

void PoseRecruitStrikeGesture(const Fighter& f, const PoseSample& sample, Vec3s* joints) {
    const u8 id = f.kit->id;
    const bool dog = id == TESS_RECRUIT_RICHARD && sample.clip == gDogBarkAnim;
    const bool owl = id == TESS_RECRUIT_KAEPORA_GAEBORA && sample.clip == gOwlGlideAnim;
    const bool lantern = id == TESS_RECRUIT_DAMPE && sample.clip == gDampeRestAnim &&
                         (f.windup ? DampeLanternWindup(f) : f.animation.releaseLantern);
    if ((!dog && !owl && !lantern) || (!f.windup && !f.animation.releaseClip)) return;
    if (f.skel.limbCount != (dog ? 13 : owl ? 21 : 18)) return;

    const float progress = f.windup ?
        static_cast<float>(f.poseWindup - f.windup) / std::max(1, f.poseWindup - 1) : 0.0f;
    const float prepare = progress * progress * (3.0f - 2.0f * progress);
    const float settle = f.windup ? 1.0f :
        std::clamp((f.animation.releaseAge - 1) / (dog ? 6.0f : 7.0f), 0.0f, 1.0f);
    const float reach = 1.0f - settle * settle * (3.0f - 2.0f * settle);
    if (dog) {
        // Rock back on the bark preparation, then reach with both forepaws.
        joints[0].y += static_cast<s16>(110.0f * prepare + 100.0f * reach);
        joints[0].z += static_cast<s16>(-320.0f * prepare + 1200.0f * reach);
        joints[3].z += static_cast<s16>(650.0f * prepare + 1400.0f * reach);
        for (const int foreleg : { 8, 9 }) {
            joints[foreleg].z -= static_cast<s16>(2500.0f * reach);
        }
    } else if (owl) {
        // Use the outstretched glide wings while pitching forward and extending the talons.
        joints[0].y += static_cast<s16>(350.0f * reach);
        joints[0].z += static_cast<s16>(550.0f * reach);
        joints[1].y += static_cast<s16>(1200.0f * prepare - 900.0f * reach);
        const s16 bank = static_cast<s16>(1800.0f * prepare - 2800.0f * reach);
        joints[6].z += bank;
        joints[10].z -= bank;
        for (const int talon : { 14, 17 }) {
            joints[talon].z += static_cast<s16>(2000.0f * prepare - 15600.0f * reach);
            joints[talon + 1].z -= static_cast<s16>(2200.0f * reach);
        }
    } else {
        // Raise the lantern on its original hand joint and lower it toward the resting grip.
        joints[12].z -= static_cast<s16>(900.0f * prepare + 4000.0f * reach);
        joints[13].z += static_cast<s16>(400.0f * prepare - 1800.0f * reach);
        joints[14].z += static_cast<s16>(2200.0f * reach);
    }
}

// Combat can keep a hostile target while the support animation faces the ally being helped.
// Rotate the model only. Pathfinding, facing checks and the collider keep the actor's bearing.
void UpdateSupportTurn(Fighter& f, PlayState* play) {
    if (!ExpansionRecruit(f.kit->id) || f.kit->role != RecruitRole::Support) return;
    auto& visual = f.animation;
    Actor* recipient = nullptr;
    if (f.windup) {
        const auto cast = AidCast(f.kit->id, f.action, f.burst);
        if (cast.kind != RecruitAidKind::None && cast.kind != RecruitAidKind::Swarm) {
            recipient = PlanSupport(play, f, cast).ally;
        }
    } else if (visual.aid.recipients && visual.aid.room == play->roomCtx.curRoom.num &&
               play->gameplayFrames - visual.aid.frame < 5 && visual.releaseClip) {
        recipient = LivingAlly(play, visual.aid.first);
    }
    s16 turn = 0;
    if (recipient && recipient != &f.actor && Actor_WorldDistXZToActor(&f.actor, recipient) > 5.0f) {
        turn = Actor_WorldYawTowardActor(&f.actor, recipient) - f.actor.shape.rot.y;
    }
    Math_SmoothStepToS(&visual.aidTurn, turn, 2, 0x2800, 0x200);
}

void Animate(Fighter& f, PlayState* play) {
    auto& animation = f.animation;
    UpdateSupportTurn(f, play);
    if (animation.naviCastTicks) --animation.naviCastTicks;
    if (f.windup || animation.releaseClip || f.guarding) animation.rejoinTicks = 0;
    if (animation.rejoinTicks) --animation.rejoinTicks;
    if (!f.kit->idle) return;
    const float distance = f.moving ? Math_Vec3f_DistXZ(&animation.moveStart, &f.actor.world.pos) : 0.0f;
    const PoseSample sample = SamplePose(f, distance);
    const bool hero = f.kit->id == TESS_RECRUIT_COUNTERPART;
    SkelAnime& skel = f.kit->rig == RecruitRig::Horse ? f.skin.skelAnime : f.skel;
    Vec3s* joints = hero ? f.heroJoints : skel.jointTable;
    Vec3s* previous = hero ? animation.heroMorph : skel.morphTable;
    const int limbCount = hero ? static_cast<int>(PLAYER_LIMB_MAX) : skel.limbCount;
    constexpr int BlendTicks = 3;
    // The adult horse unwinds the pivot separately over the natural idle or stride.
    if (f.windup || f.kit->skeleton != gEponaSkel || limbCount != AdultKickRig.limbCount + 1) {
        animation.kickReturnTicks = 0;
    }
    if (!sample.blend || animation.kickReturnTicks) {
        animation.blendTicks = 0;
    } else if (f.pose && sample.clip != f.pose) {
        std::copy_n(joints, limbCount, previous);
        animation.blendTicks = BlendTicks;
    }
    if (hero) {
        AnimationContext_SetLoadFrame(play, (LinkAnimationHeader*)sample.clip, sample.frame, limbCount, joints);
        if (sample.grip == TESS_HERO_COMBAT_SHIELD && !BasicScoutSpear(f.kit->id, TESS_ACTION_BASIC)) {
            // Cock the weapon arm while the shield arm and planted legs keep the native brace.
            const bool ready = sample.frame || sample.clip == gPlayerAnim_link_normal_defense_wait;
            joints[PLAYER_LIMB_L_SHOULDER].z = ready ? 0x0800 : 0x3400;
            joints[PLAYER_LIMB_L_FOREARM].z = ready ? -0x3600 : -0x2800;
            joints[PLAYER_LIMB_L_HAND].y = ready ? -0x0C00 : 0;
        }
    } else {
        SkelAnime_GetFrameData((AnimationHeader*)sample.clip, sample.frame, limbCount, joints);
    }
    if (sample.clip == gRutoChildWalkAnim && limbCount == 17) {
        // The scene walk faces back toward the entrance and starts off center.
        // Keep the native sway and bob around the companion's own world position.
        joints[0].x = static_cast<s16>(-313 - joints[0].x);
        joints[0].z = static_cast<s16>(-1040 - joints[0].z);
        joints[1].y = static_cast<s16>(joints[1].y + 0x8000);
    } else if (limbCount == 17 && (sample.clip == gRutoChildBringArmsUpAnim ||
                                  sample.clip == gRutoChildHoldArmsUpAnim || sample.clip == gRutoChildBringHandsDownAnim)) {
        // Keep the standing root and legs under the native casting gesture.
        SkelAnime_GetFrameData((AnimationHeader*)gRutoChildWait2Anim, 0, ChildRutoChest, joints);
    }
    if (animation.blendTicks) {
        SkelAnime_InterpFrameTable(limbCount, joints, joints, previous, animation.blendTicks-- / (BlendTicks + 1.0f));
    }
    if (EponaHindKick(f, f.action, f.burst) && f.windup && sample.clip == f.kit->strike) {
        const float turn = 1.0f - static_cast<float>(f.windup) / f.poseWindup;
        const float coil = std::clamp((turn - 0.3f) / 0.7f, 0.0f, 1.0f);
        const bool adult = f.kit->skeleton == gEponaSkel;
        const float pivot = adult ? std::min(turn * 1.5f, 1.0f) : turn;
        const float reach = adult && f.windup == 1 ? 0.32f : 0.0f;
        PoseEponaHindKick(EponaRig(f), joints, 0.5f * EponaKickEase(pivot), EponaKickEase(coil) * (1.0f - reach), reach);
    } else if (animation.releaseClip && sample.clip == f.kit->strike &&
               EponaHindKick(f, animation.releaseAction, animation.releaseBurst)) {
        if (f.kit->skeleton == gEponaSkel) {
            PoseAdultKickRelease(f, joints);
        } else {
            const float age = static_cast<float>(animation.releaseAge - 1) / EponaKickRecoveryTicks;
            const float settle = EponaKickEase(std::clamp(age, 0.0f, 1.0f));
            PoseEponaHindKick(FoalKickRig, joints, 0.5f + 0.5f * settle, 0.0f, 1.0f - settle);
        }
    } else if (animation.kickReturnTicks && !animation.releaseClip) {
        const float remaining = EponaKickEase(static_cast<float>(--animation.kickReturnTicks) / AdultKickReturnTicks);
        const s16 correction = animation.kickBearing - f.actor.shape.rot.y;
        PoseEponaHindKick(AdultKickRig, joints, 0.5f * remaining, 0.0f, 0.0f);
        joints[1].y += static_cast<s16>(std::lround(correction * remaining));
    } else if (f.kit->id == TESS_RECRUIT_EPONA && sample.clip == f.kit->strike &&
               (f.windup || animation.releaseClip)) {
        PoseEponaForelegs(f, joints);
    }
    f.pose = sample.clip;
    animation.grip = sample.grip;
    const float stride = sample.clip == f.kit->idle && f.kit->walk == f.kit->idle
                             ? std::min(distance / 4.0f, 1.0f) : 0.0f;
    animation.strideAmount += std::clamp(stride - animation.strideAmount, -0.33f, 0.5f);
    const bool goron = HasGoronJoints(f);
    const float strideLength = goron ? 3120.0f * f.kit->scale : 30.0f;
    if (distance > 0.0f) animation.stridePhase = std::fmod(animation.stridePhase + distance / strideLength, 1.0f);
    if (goron) PoseGoron(f, distance);
    PoseSeatedRecruits(f, distance);
    PoseCarpenter(f, sample, joints, distance);
    PoseMalonStride(f, distance);
    PoseZoraKokiriFamily(f, distance);
    PoseTownRecruits(f, sample, distance);
    PoseSageAndBladeTravel(f, sample, joints, distance);
    PoseRecruitBlade(f, sample, joints);
    PoseRecruitStrikeGesture(f, sample, joints);
}

void PoseCarpenter(const Fighter& f, const PoseSample& sample, Vec3s* joints, float distance) {
    const bool foreman = f.kit->id == TESS_RECRUIT_CARPENTER_BOSS;
    if ((!foreman && f.kit->id != TESS_RECRUIT_RESCUED_CARPENTER) || f.skel.limbCount != 17) return;

    // Both rigs share the joint order. The foreman's thigh and shin lengths differ.
    constexpr int Torso = 8;
    constexpr int LeftShoulder = 9;
    struct UpperPose {
        Vec3s torso;
        Vec3s arms[6];
    };
    constexpr UpperPose raised{
        { -4900, 0, -31500 },
        { { 2200, -4600, 26800 }, { 0, -3200, -4500 }, { 3116, 2497, 760 },
          { -2200, 6500, 3500 }, { 1000, 0, 6200 }, { -1800, -4300, 4200 } },
    };
    constexpr UpperPose struck{
        { 2800, 0, -27600 },
        { { 1600, -5800, 26400 }, { 0, 1500, -5500 }, { 3116, 2497, 760 },
          { -2200, 3900, 17500 }, { -1000, 0, -2400 }, { 1000, -4200, 15800 } },
    };
    constexpr UpperPose braced{
        { 0, 0, -28100 },
        { { 2200, 6000, 20500 }, { 0, -7500, 3400 }, { 3500, -3300, -2900 },
          { -2200, -6000, 20500 }, { 0, 7500, 3400 }, { -12000, -4000, 0 } },
    };

    const bool travelling = sample.clip == f.kit->walk;
    const float stride = std::clamp(distance / 5.0f, 0.35f, 1.0f);
    if (travelling && stride < 1.0f) {
        std::array<Vec3s, 17> standing{};
        SkelAnime_GetFrameData((AnimationHeader*)object_daiku_Anim_007DE0, 0, f.skel.limbCount, standing.data());
        SkelAnime_InterpFrameTable(f.skel.limbCount, joints, standing.data(), joints, stride);
    }

    const auto ease = [](float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    };
    const auto blend = [](Vec3s a, Vec3s b, float weight) {
        const auto axis = [weight](s16 start, s16 end) {
            return static_cast<s16>(start + std::lround(static_cast<s16>(end - start) * weight));
        };
        return Vec3s{ axis(a.x, b.x), axis(a.y, b.y), axis(a.z, b.z) };
    };
    const bool releasing = f.animation.releaseClip && sample.clip == f.kit->strike;
    const u8 action = releasing ? f.animation.releaseAction : f.action;
    const bool guarding = f.windup ? IsGuardTechnique(f) : f.guarding && !f.actionStagger && !releasing;
    const float prep = f.windup ? 1.0f - static_cast<float>(f.windup) / f.poseWindup : 1.0f;
    if (!travelling && (guarding || f.windup || releasing) && action != TESS_ACTION_RED_POTION &&
        action != TESS_ACTION_REVIVE) {
        const float strength = f.windup ? ease(prep / 0.58f) :
                               releasing ? 1.0f - ease((f.animation.releaseAge - 1) / 4.0f) : 1.0f;
        const float drive = ease((prep - 0.60f) / 0.40f);
        joints[Torso] = blend(joints[Torso], guarding ? braced.torso : blend(raised.torso, struck.torso, drive), strength);
        for (size_t i = 0; i < ARRAY_COUNT(braced.arms); ++i) {
            const Vec3s goal = guarding ? braced.arms[i] : blend(raised.arms[i], struck.arms[i], drive);
            joints[LeftShoulder + i] = blend(joints[LeftShoulder + i], goal, strength);
        }
        const float kneeBend = strength * (guarding ? 1.0f : 0.55f);
        for (int thigh : { 2, 5 }) {
            joints[thigh].z -= static_cast<s16>(std::lround(1700.0f * kneeBend));
            joints[thigh + 1].z += static_cast<s16>(std::lround(3000.0f * kneeBend));
            joints[thigh + 2].z -= static_cast<s16>(std::lround(1300.0f * kneeBend));
        }
    }

    // Fit each boot through its own hip, knee and ankle chain before shifting the visual root.
    MtxF root;
    SkinMatrix_SetTranslateRotateZYX(&root, joints[1].x, joints[1].y, joints[1].z,
                                     joints[0].x, joints[0].y, joints[0].z);
    float lowestSole = FLT_MAX;
    for (int thigh : { 2, 5 }) {
        MtxF foot = root;
        for (int joint = thigh; joint <= thigh + 2; ++joint) {
            const auto* limb = (const StandardLimb*)SEGMENTED_TO_VIRTUAL(f.skel.skeleton[joint - 1]);
            const auto& angle = joints[joint];
            const auto& position = limb->jointPos;
            MtxF part, next;
            SkinMatrix_SetTranslateRotateZYX(&part, angle.x, angle.y, angle.z, position.x, position.y, position.z);
            SkinMatrix_MtxFMtxFMult(&foot, &part, &next);
            foot = next;
        }
        lowestSole = std::min(lowestSole, foot.yw + foot.yy * (foreman ? 620.0f : 600.0f));
    }
    // Retain some airborne lift at speed while preventing a planted foot from sinking.
    if (travelling && lowestSole > 0.0f) lowestSole *= 1.0f - 0.55f * stride;
    joints[0].y -= static_cast<s16>(std::lround(lowestSole));
}

void ClearActionPose(Fighter& f) {
    f.animation.releaseClip = nullptr;
    f.animation.releaseAge = f.animation.dodgeTicks = f.poseWindup = 0;
    f.animation.counterReturnTicks = 0;
    f.animation.naviCastTicks = 0;
}

void Cancel(Fighter& f, bool keepFieldEffects = false, bool finishRelease = false) {
    f.feintApproachTicks = 0;
    if (!finishRelease || f.windup) ClearActionPose(f);
    if (!keepFieldEffects) f.recruitProtection = {};
    if (f.cuccoRush.target) {
        f.attack.info.toucher = attackInit.info.toucher;
        f.attack.base.atFlags &= ~(AT_ON | AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
    }
    f.cuccoRush = {};
    if (guardbrand.target) guardbrand.casts[f.kit->id] = {};
    f.cinderBank = {};
    f.quietLens = {};
    f.sharedBreath = {};
    f.circleReply = {};
    f.answerGuardCopy = 0;
    f.wardNeedleShotCopy = 0;
    f.crazegrip.intentCopy = f.crazegrip.shotCopy = 0;
    f.windstep = {};
    f.windstepCopy = 0;
    if (!keepFieldEffects || !f.keptVow.ticks) f.keptVow = {};
    f.guardDrawback = {};
    f.brightchannelTarget = nullptr;
    f.riposteSwing = {};
    f.counterpartStagger = {};
    f.riposteStagger = {};
    if (IsShadowPass(f)) EndShadowPass(f);
    f.target = nullptr;
    f.lastTarget = nullptr;
    f.lastInspected = nullptr;
    f.focusedMarkLocked = false;
    f.windup = f.flight = f.guarding = 0;
    f.recruitGuardContact = {};
    f.recruitGuardUsed = false;
    if (f.kit->id == TESS_RECRUIT_MEDIGORON) f.opening = nullptr;
    f.cityWallGuardBonus = 0;
    f.burst = false;
    f.protectRecovery = false;
    if (f.quickCounter && !f.follow) f.attack.base.atFlags &= ~AT_ON;
    f.follow = f.evade = f.ward = 0;
    f.counterpartComboSecond = false;
    f.counterpartDodgeTell = 0;
    if (f.kit->id == TESS_RECRUIT_RUTO) f.spellWard = {};
    f.recentFeint = 0;
    f.baited = nullptr;
    f.feintTarget = nullptr;
    f.sureFeint = f.twinSecond = false;
    f.cleanLanding = f.quickCounter = false;
    f.pivotHit = {};
    f.flanked = nullptr;
    if (f.feintAlly) ClearWoundedFeint(f);
    if (f.interceptSecond && f.interceptHit.body) f.attack.base.atFlags &= ~AT_ON;
    f.interceptSecond = f.interceptLocked = false;
    f.interceptHit = {};
    if (!keepFieldEffects) f.forgeRing = {};
    else f.forgeRing.guardCopy = 0;
    f.mirrorProjectile = f.heavyBlock = nullptr;
    f.mirrorPending = false;
    f.shieldStance = {};
    f.forge = {};
    f.guardSweep = {};
    f.setFeetContact = false;
    if (!keepFieldEffects) {
        f.sharedWell = {};
        f.naviWard = {};
        f.spellWard = {};
        f.solarWard = {};
        f.forgeBarrierTicks = 0;
        f.horizonHit = {};
        f.forgeDoorHit = {};
        f.dispelled = nullptr;
        f.tethered = {};
        f.ripplingCopy = 0;
        f.deepAnchor = {};
    }
    f.blockedThreat = nullptr;
    f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    f.attack.base.at = nullptr;
}

void ClearMastery(Fighter& f) {
    f.opening = f.weakenedGuard = nullptr;
    f.lanternTarget = nullptr;
    f.temperedGuard = f.steadyCleave = 0;
}

void Incapacitate(Fighter& f) {
    Cancel(f);
    cityWallGrants[f.kit->id] = {};
    f.oathweight = {};
    f.crazegrip = {};
    f.duskThread = {};
    f.answeredCall = {};
    f.stolenTime = {};
    ClearMastery(f);
    if (steadyAlly.recipient == &f.actor) steadyAlly = {};
    f.body.base.acFlags &= ~AC_HIT;
    f.recentBlock = f.recentFeint = f.recoverGuard = 0;
    f.actionStagger = 0;
    f.baited = nullptr;
    if (f.kit->id == TESS_RECRUIT_NAVI) marks.clear();
    f.actor.draw = nullptr;
    f.actor.isDrawn = false;
}

bool ChoosesNabooruRiposte(PlayState* play, Fighter& f) {
    u8 action = TESS_ACTION_BASIC;
    u8 remedyRecipient = 0;
    const char* warningText = nullptr;
    return Choose(play, f, action, remedyRecipient, warningText) == f.heavyBlock && action == TESS_ACTION_L55;
}

constexpr u32 TwinInterceptDelay = 3;
constexpr u32 TwinInterceptWindow = 24;

bool CanContinueTwinIntercept(PlayState* play, Fighter& f) {
    const u32 age = play->gameplayFrames - f.interceptHit.frame;
    return IsTwinIntercept(f) && !f.down && !f.recovery &&
           (f.interceptHit.landed || age == 0) &&
           Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
           Tesseract_FieldCanTarget(play, f.target) &&
           (!f.interceptLocked || GET_PLAYER(play)->focusActor == f.target) &&
           Math_Vec3f_DistXYZ(&f.actor.world.pos, &f.impaActionPosition) <= 4.0f &&
           age < TwinInterceptWindow;
}

int SpendCrazegrip(Fighter& f) {
    const u32 copy = f.crazegrip.pendingCopy;
    if (!copy || f.kit->id != TESS_RECRUIT_SHEIK) return 0;
    f.crazegrip.pendingCopy = 0;
    return !Tesseract_TrialRunning() && copy == TesseractGear::WornCrazegripCopy() ?
        TesseractGear::CrazegripTicks : 0;
}

void ObserveQuietLens(PlayState* play, Fighter& f) {
    auto& lens = f.quietLens;
    const u8 id = f.kit->id;
    const u32 worn = TesseractGear::WornQuietLensCopy(id);
    const u32 copy = worn && !Tesseract_TrialRunning() && !f.actionStagger &&
                     Tesseract_CanUseTechnique(id, TESS_ACTION_REVIVE) ? worn : 0;
    if (lens.copy != copy) lens = {};
    if (!copy) return;
    lens.copy = copy;
    if (!f.windup || f.action != TESS_ACTION_REVIVE) lens.boosted = false;

    const u32 frame = play->gameplayFrames;
    if (frame - lens.breakFrame > TesseractGear::QuietLensCastFrames) lens.ready = false;
    Vec3f from = Origin(f);
    Actor* previous = lens.threat;
    if (Tesseract_FieldCanTarget(play, previous) &&
        Math_Vec3f_DistXYZ(&from, &previous->focus.pos) <= 450.0f) {
        if (Clear(play, from, previous->focus.pos)) {
            lens.from = from;
            lens.clearFrame = frame;
            return;
        }
        // The wearer's prior position still sees this same enemy.
        if (frame - lens.clearFrame == 1 && Clear(play, lens.from, previous->focus.pos)) {
            lens.breakFrame = frame;
            lens.ready = true;
        }
    }

    lens.threat = nullptr;
    float nearest = 450.0f;
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe == previous || !Tesseract_FieldCanTarget(play, foe)) continue;
        const float range = Math_Vec3f_DistXYZ(&from, &foe->focus.pos);
        if (range > nearest || !Clear(play, from, foe->focus.pos)) continue;
        lens.threat = foe;
        nearest = range;
    }
    if (lens.threat) {
        lens.from = from;
        lens.clearFrame = frame;
    }
}

bool RecruitGuardReady(PlayState* play, const Fighter& f) {
    return f.guarding && !f.recovery && !f.hitProtection && !f.actionStagger && !f.actor.freezeTimer &&
           !play->roomCtx.status && !play->transitionTrigger && !play->transitionMode &&
           LivingAlly(play, f.kit->id) == &f.actor;
}

bool RepelClosingFoe(PlayState* play, Fighter& f, Actor* foe) {
    if (foe->speedXZ <= 0.5f) return false;
    Vec3f post = f.actor.world.pos;
    const float distance = Math_Vec3f_DistXZ(&post, &foe->world.pos);
    const s16 yaw = Actor_WorldYawTowardActor(&f.actor, foe);
    if (distance < 12.0f || Math_Vec3f_DistXZ(&post, &foe->prevPos) - distance < 0.5f ||
        std::abs(static_cast<s16>(yaw - f.actor.shape.rot.y)) > 0x3800) return false;

    return RecruitDisplace(play, f, *foe, 18.0f);
}

bool DrawPierreSlash(PlayState* play, Fighter& f, Actor* foe) {
    if (!VisibleInRoom(play, foe) || !CanBait(f, foe) || !CanReach(play, f, foe, f.kit->range)) return false;
    const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
    // The native downward slash stops tracking Link at frame four. Turn that swing before its sword goes live.
    if (stalfos.skelAnime.curFrame < 4.0f || stalfos.skelAnime.curFrame >= 7.0f) return false;
    Actor* lead = LivingAlly(play, TESS_RECRUIT_NONE);
    if (!lead || Actor_WorldDistXZToActor(foe, lead) > 98.0f || !Actor_IsFacingPlayer(foe, 0x2200) ||
        !Clear(play, foe->focus.pos, lead->focus.pos)) return false;
    const s16 yaw = Actor_WorldYawTowardActor(foe, &f.actor);
    if (std::abs(static_cast<s16>(yaw - foe->shape.rot.y)) < 0x1800) return false;
    foe->shape.rot.y = foe->world.rot.y = yaw;
    return true;
}

void Fight(PlayState* play, Fighter& f) {
    ObserveQuietLens(play, f);
    if (f.kit->id == TESS_RECRUIT_DARUNIAS_SON && f.ward && !f.windup && !f.actionStagger &&
        !Tesseract_TrialRunning() && Tesseract_FieldCanTarget(play, f.target)) {
        auto& lead = GET_PLAYER(play)->actor;
        const s16 yaw = Actor_WorldYawTowardActor(f.target, &lead);
        const Vec3f rear{ lead.world.pos.x + Math_SinS(yaw) * 30.0f, lead.world.pos.y,
                          lead.world.pos.z + Math_CosS(yaw) * 30.0f };
        f.moving = RecruitStep(play, f, rear, 8.0f);
        f.actor.shape.rot.y = Actor_WorldYawTowardActor(&f.actor, f.target);
        return;
    }
    if (f.cuccoRush.ticks) {
        TickCuccoRush(play, f);
        return;
    }
    if (f.guarding && (IsRecruitGuard(f) || f.kit->id == TESS_RECRUIT_KING_ZORA)) {
        const u8 id = f.kit->id;
        if ((id == TESS_RECRUIT_TALON || id == TESS_RECRUIT_PIERRE) && !f.recruitGuardUsed &&
            !Tesseract_TrialRunning() && RecruitGuardReady(play, f) &&
            Tesseract_FieldCanTarget(play, f.target)) {
            if (id == TESS_RECRUIT_TALON && RepelClosingFoe(play, f, f.target)) {
                f.recruitGuardUsed = true;
                ShowRelease(f);
                Spark(play, f.target->focus.pos, f.kit->color);
                if (!f.burst) Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
            } else if (id == TESS_RECRUIT_PIERRE && DrawPierreSlash(play, f, f.target)) {
                f.recruitGuardUsed = true;
                Spark(play, f.target->focus.pos, f.kit->color);
            }
        }
        return;
    }
    if (!f.actionStagger && f.interceptHit.body) {
        if (CanContinueTwinIntercept(play, f)) return;
        f.interceptHit = {};
    }
    if (!f.actionStagger && IsShadowPass(f)) {
        TickShadowPass(play, f);
        return;
    }
    const bool nabooruField = f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning();
    if (!f.actionStagger && Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_RECOVERY) &&
        Tesseract_IsTrialTarget(f.lastTarget)) {
        if (!f.recoverGuard && Actor_WorldDistXZToActor(&f.actor, f.lastTarget) < 104) {
            Vec3f goal = f.actor.world.pos;
            s16 away = Actor_WorldYawTowardPoint(f.lastTarget, &goal);
            goal.x += Math_SinS(away) * 9;
            goal.z += Math_CosS(away) * 9;
            f.moving = Step(play, f.actor, goal, 6);
        }
        return;
    }
    if (f.flight) {
        if (ExpansionRecruit(f.kit->id)) {
            TickShot(play, f);
            return;
        }
        if (IsCounterpartTechnique(f) && f.action == TESS_ACTION_L70) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
                Tesseract_FieldCanTarget(play, f.target)) TickShot(play, f);
            else f.flight = 0;
            return;
        }
        if (IsSureFeintShot(f)) {
            if (HasFeintOpening(play, f, f.target) && VisibleInRoom(play, f.target) &&
                CanReach(play, f, f.target, f.kit->range)) TickShot(play, f);
            else f.flight = 0;
            return;
        }
        if (IsSheikFieldTechnique(f)) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action) && SheikTechniqueTarget(play, f, f.target, f.action)) {
                TickShot(play, f);
            } else {
                f.flight = 0;
            }
            return;
        }
        if (nabooruField && f.action == TESS_ACTION_L100) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
                Tesseract_FieldCanTarget(play, f.target)) {
                TickShot(play, f);
            } else {
                f.flight = 0;
            }
            return;
        }
        TickShot(play, f);
        // The final shot segment still needs its selected receiver for native collision.
        if (IsFocusedMark(f)) return;
        // The final flight tick still submits a collider that resolves after the actor update.
        if (f.kit->id == TESS_RECRUIT_RAURU && (IsDispelShot(f.action) || f.action == TESS_ACTION_L55)) return;
        if (f.kit->id == TESS_RECRUIT_RUTO && f.action == TESS_ACTION_L70) return;
    }
    if (nabooruField && f.guarding && (IsMirrorReturn(f.action) || f.action == TESS_ACTION_L70)) {
        if (Tesseract_CanUseTechnique(f.kit->id, f.action) && VisibleInRoom(play, f.target) &&
            (f.action == TESS_ACTION_L70 ? CanReach(play, f, f.target, ShieldStanceRange) :
             f.mirrorProjectile && f.mirrorProjectile->params == 0 && VisibleInRoom(play, f.mirrorProjectile) &&
             reinterpret_cast<const EnAnubiceFire*>(f.mirrorProjectile)->unk_15A &&
             (CanReach(play, f, f.target, MirrorReturnRange) ||
              (EquippedArtifact(f.kit->id, ArtifactEffect::TwinReflection) &&
               MirrorReturnTarget(play, f, f.mirrorProjectile->world.pos))))) {
            return;
        }
        f.guarding = 0;
        f.mirrorProjectile = nullptr;
        f.shieldStance = {};
    }
    if (f.actionStagger) return;
    if (f.windup) {
        if (f.action == TESS_ACTION_RED_POTION || f.action == TESS_ACTION_REVIVE) {
            const bool revive = f.action == TESS_ACTION_REVIVE;
            TesseractFighterSheet sheet{};
            if (Tesseract_TrialRunning() || (!revive && !PouchReady(play)) || !f.target ||
                RecoveryAlly(play, f, f.remedyRecipient, revive, sheet) != f.target) {
                f.quietLens.boosted = false;
                f.windup = 0;
                f.target = nullptr;
                return;
            }
            if (revive) MoveDuringSupport(play, f);
            if (--f.windup == 0) {
                const bool quietLens = f.quietLens.boosted;
                f.quietLens.boosted = false;
                const auto* cup = revive ? TesseractGear::WornThirdCup(f.kit->id) : nullptr;
                const u32 thirdCupCopy = cup ? cup->id : 0;
                if (CombatNearby(play, f, revive) &&
                    (revive ? Tesseract_ReviveAlly(f.kit->id, f.remedyRecipient, quietLens)
                            : Tesseract_UseRedPotion(play, f.kit->id, f.remedyRecipient))) {
                    ShowRelease(f, TESS_HERO_COMBAT_REST);
                    f.animation.aid = { 1ULL << f.remedyRecipient, play->gameplayFrames, play->roomCtx.curRoom.num,
                                        RecruitAidKind::Potion, f.remedyRecipient, false };
                    if (!revive && !Tesseract_TrialRunning() && f.kit->id == TESS_RECRUIT_RAURU &&
                        f.remedyRecipient != TESS_RECRUIT_RAURU && f.remedyRecipient != TESS_RECRUIT_NAVI &&
                        LivingAlly(play, f.remedyRecipient) == f.target) {
                        if (const u32 copy = TesseractGear::WornSharedWellCopy()) {
                            f.sharedWell = { f.target, copy, f.remedyRecipient, TesseractGear::SharedWellActiveTicks };
                        }
                    }
                    Spark(play, f.target->focus.pos, revive ? f.kit->color : Color_RGBA8{ 255, 100, 130, 255 });
                    if (f.remedyRecipient) Sfx_PlaySfxCentered(NA_SE_SY_HP_RECOVER);
                    Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_SUPPORT);
                    CreditThirdCup(f.kit->id, thirdCupCopy);
                    if (revive && f.kit->id == TESS_RECRUIT_RAURU &&
                        Tesseract_RecordFirstPaidCombatRevive(f.kit->id)) {
                        if (const u32 copy = TesseractGear::WornCarefulReviverCopy()) {
                            carefulReviveWard = {};
                            carefulReviveWard.recipient = f.remedyRecipient;
                            carefulReviveWard.grant = { f.target, play->gameplayFrames, copy,
                                                        play->roomCtx.curRoom.num, f.kit->id };
                        }
                    }
                    if (revive && CanReceiveBorrowedCourage(f.remedyRecipient)) {
                        if (const u32 copy = TesseractGear::WornBorrowedCourageCopy(f.kit->id)) {
                            borrowedCourage[f.remedyRecipient] = {
                                f.target, play->gameplayFrames, copy, play->roomCtx.curRoom.num, f.kit->id
                            };
                        }
                    }
                    f.inspectionRecovery = false;
                    f.cooldown = f.kit->cooldown;
                    f.protectRecovery = false;
                    f.signatureCooldown = 46;
                }
                f.target = nullptr;
            }
            return;
        }
        const bool counterpart = IsCounterpartTechnique(f);
        const float range = !f.burst && BasicScoutSpear(f.kit->id, f.action) ? ScoutSpearRange :
                            WindstepNeedleRange(play, f, f.target, f.action);
        if (counterpart ? !CounterpartOrderTarget(play, f, f.target, f.action) :
                          !CanReachRecruitAction(play, f, f.target, range, f.action)) {
            f.windup = 0;
            f.cleanLanding = false;
            if (f.forge.phase == ForgePhase::Windup) f.forge = {};
            return;
        }
        MoveDuringSupport(play, f);
        if (--f.windup == 0) {
            Fire(play, f);
        }
        return;
    }
    if (BiggoronField(f)) {
        if (f.action == TESS_ACTION_L10 && f.guarding) return;
        if (f.forge.phase == ForgePhase::Ready) {
            Actor* foe = f.forge.target;
            if (f.recovery || !VisibleInRoom(play, foe) ||
                !CanReach(play, f, foe, f.kit->range)) {
                f.forge = {};
            } else {
                // The NPC updates before the enemy consumes the first collision and starts its flinch.
                if (play->gameplayFrames - f.forge.frame >= 2 && ForgeBodyAvailable(foe)) {
                    f.target = f.lastTarget = foe;
                    f.action = TESS_ACTION_PERSONAL;
                    f.signature = true;
                    f.forge.phase = ForgePhase::Windup;
                    f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &foe->world.pos);
                    f.windup = ForgeFollowupWindup;
                }
                return;
            }
        }
    }
    if (IsCounterpartTechnique(f) && f.action == TESS_ACTION_L40 && f.evade) return;
    if (f.follow) {
        if (--f.follow != 0) return;
        if (IsCounterpartTechnique(f) && (f.action == TESS_ACTION_L40 || f.action == TESS_ACTION_L100)) {
            Fire(play, f);
            return;
        }
        if (IsSheikFieldTechnique(f) && f.action == TESS_ACTION_L100) {
            if (Tesseract_CanUseTechnique(f.kit->id, f.action)) {
                if (Actor* second = SecondNeedleTarget(play, f, f.target)) {
                    f.target = f.lastTarget = second;
                    f.twinSecond = true;
                    f.credited = false;
                    Vec3f from = Origin(f);
                    Vec3f aim = second->focus.pos;
                    f.actor.shape.rot.y = Math_Vec3f_Yaw(&from, &aim);
                    LaunchShot(play, f, from, aim, SheikNeedleSpeed);
                }
            }
            return;
        }
        if (f.circleReply.copy && f.recentBlock && f.blockedThreat == f.circleReply.attacker) {
            f.circleReply.released = true;
            f.circleReply.impactFrame = play->gameplayFrames + 1;
        }
        const bool gauntletReply = f.heavyBlock && f.heavyBlock == f.blockedThreat && f.target == f.heavyBlock &&
                                   IsGauntletCounter(f);
        if (nabooruField && f.heavyBlock) {
            if (ChoosesNabooruRiposte(play, f)) {
                f.target = f.heavyBlock;
                f.action = TESS_ACTION_L55;
                f.signature = true;
                Fire(play, f);
                if (!f.heavyBlock) return;
            }
            f.heavyBlock = nullptr;
            if (!gauntletReply) f.riposteSwing = {};
        }
        const bool reachable = CanReach(play, f, f.target, f.kit->range);
        if (f.quickCounter && (!reachable || f.recovery || f.target != f.blockedThreat || !IsMasterySignature(f))) {
            f.quickCounter = false;
            return;
        }
        if (reachable) {
            // Use the ordinary swing. Only a heavy block carries Gauntlet Counter through to impact.
            if (const int delay = SpendCrazegrip(f)) {
                f.follow = delay;
                return;
            }
            bool wasBurst = f.burst;
            f.burst = false;
            f.action = gauntletReply ? TESS_ACTION_L25 : TESS_ACTION_BASIC;
            f.signature = false;
            Fire(play, f);
            // A guard reply has no separate sword windup.
            if (f.kit->id == TESS_RECRUIT_COUNTERPART &&
                f.animation.releaseClip == gPlayerAnim_link_fighter_normal_kiru) {
                f.animation.counterReturnTicks = CounterpartReturnTicks + ShieldCutHoldTicks;
            }
            if (f.quickCounter) f.cooldown = std::min(f.cooldown, 14);
            f.credited = wasBurst;
        }
        if (f.kit->id == TESS_RECRUIT_HYRULE_GUARD) f.recruitGuardUsed = false;
        return;
    }
    u8 action = TESS_ACTION_BASIC;
    u8 remedyRecipient = 0;
    const char* warningText = nullptr;
    bool focusedMarkLocked = false;
    bool interruptOrder = false;
    FeintApproach approach{};
    Actor* chosen = Choose(play, f, action, remedyRecipient, warningText, &focusedMarkLocked, true, &interruptOrder,
                           &approach);
    // A launched attack retains its target and action through collision resolution.
    if (f.flight || (f.attack.base.atFlags & AT_HIT)) {
        return;
    }
    if (approach.foe) {
        // Reevaluate every tick. Leave lower rows a turn if the enemy never commits.
        if (!f.feintApproachTicks) f.feintApproachTicks = FeintApproachWindow + FeintFallbackWindow;
        f.target = approach.foe;
        f.moving = approach.move;
        if (approach.move) ApplyStep(f.actor, approach.landing);
        else f.actor.shape.rot.y = Actor_WorldYawTowardActor(&f.actor, f.target);
        return;
    }
    if (warningText && action == TESS_ACTION_L40 && !Tesseract_NaviWarn(play, chosen, warningText)) {
        // If the speech channel is unavailable, keep the ordinary tactics fallback.
        warningText = nullptr;
        chosen = Choose(play, f, action, remedyRecipient, warningText, &focusedMarkLocked, false);
    }
    if (chosen && Tesseract_IsBurstAction(action)) {
        StartFieldBurst(play, f, chosen);
        return;
    }
    f.target = chosen;
    if (!f.target) {
        if (f.kit->id != TESS_RECRUIT_NAVI) {
            Formation(play, f);
        }
        return;
    }
    if (action == TESS_ACTION_RED_POTION || action == TESS_ACTION_REVIVE) {
        if (!f.cooldown) {
            f.action = action;
            f.remedyRecipient = remedyRecipient;
            f.burst = f.signature = false;
            f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &f.target->world.pos);
            f.windup = f.kit->windup;
            if (action == TESS_ACTION_REVIVE) {
                f.quietLens.boosted = f.quietLens.ready;
                f.quietLens.ready = false;
            }
            if (action == TESS_ACTION_REVIVE && Tesseract_UseQuickCast(play, f.kit->id)) {
                f.windup = std::max(1, f.windup / 2);
            }
        }
        return;
    }
    if (warningText) {
        if ((action == TESS_ACTION_L40 || Tesseract_NaviWarn(play, f.target, warningText)) &&
            Tesseract_TrySpendMana(f.kit->id, ManaCost(f.kit->id, action))) {
            ShowRelease(f);
            f.inspectionRecovery = action == TESS_ACTION_L40;
            if (f.inspectionRecovery) {
                f.lastInspected = f.target;
                RecordDawnRelay(play, f, f.target);
                RecordMarkedFocusReveal(play, f, f.target);
                RevealSharedTorch(play, f, f.target);
                Tesseract_CreatureCastCommitted(play, f.kit->id);
            } else {
                warnedWindups.push_back(f.target);
            }
            f.cooldown = f.kit->cooldown;
            f.signatureCooldown = f.cooldown + 20;
        }
        return;
    }
    f.lastTarget = f.target;
    if (f.kit->id == TESS_RECRUIT_BIGGORON && !Tesseract_TrialRunning() && BiggoronReaction(action)) {
        f.action = action;
        f.signature = true;
        f.burst = false;
        f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &f.target->world.pos);
        f.windup = ForgeFollowupWindup - 2;
        return;
    }
    if (f.kit->id == TESS_RECRUIT_NABOORU && !Tesseract_TrialRunning() &&
        (IsMirrorReturn(action) || action == TESS_ACTION_L70)) {
        f.action = action;
        f.signature = true;
        f.burst = false;
        Fire(play, f);
        return;
    }
    if (f.kit->id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning() &&
        (IsSheikFeintFollowup(action) || action == TESS_ACTION_L70)) {
        f.action = action;
        f.signature = true;
        f.burst = false;
        Fire(play, f);
        return;
    }
    if (Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_FEINT) &&
        Actor_WorldDistXZToActor(&f.actor, f.target) > 50) {
        f.moving = Step(play, f.actor, f.target->world.pos, 5);
        return;
    }
    const bool counterpartFocus = f.kit->id == TESS_RECRUIT_COUNTERPART && !Tesseract_TrialRunning() &&
                                  action == TESS_ACTION_L70;
    const float range = counterpartFocus ? CounterpartFocusRange :
                        BasicScoutSpear(f.kit->id, action) ? ScoutSpearRange :
                        WindstepNeedleRange(play, f, f.target, action);
    if (f.kit->id != TESS_RECRUIT_NAVI && !CanReachRecruitAction(play, f, f.target, range, action)) {
        const float speed = 5.0f * Tesseract_GearFootSpeed(f.kit->id) * OathweightPace(f);
        f.moving = ExpansionRecruit(f.kit->id) ? RecruitStep(play, f, f.target->world.pos, speed) :
                                                Step(play, f.actor, f.target->world.pos, speed);
        return;
    }
    const int basicRecovery = f.protectRecovery && action == TESS_ACTION_BASIC ?
        std::min(8, SuffixBonus(f.kit->id, UncommonSuffix::RestedHand)) : 0;
    const int guardRecovery = KeptVowRecovery(f, action);
    if (f.cooldown <= std::max(basicRecovery, guardRecovery) && !f.flight &&
        CanReachRecruitAction(play, f, f.target, range, action)) {
        const bool impaTechnique = f.kit->id == TESS_RECRUIT_IMPA && !Tesseract_TrialRunning() && IsImpaTechnique(action);
        Vec3f flank{};
        if (f.kit->id == TESS_RECRUIT_IMPA && action != TESS_ACTION_BASIC && !impaTechnique) {
            flank = f.target->world.pos;
            const s16 angle = f.target->shape.rot.y + 0x5300;
            flank.x += Math_SinS(angle) * 35;
            flank.z += Math_CosS(angle) * 35;
            if (Tesseract_TrialNeeds(f.kit->id, TESS_TRIAL_HOVER)) {
                if (Math_Vec3f_DistXZ(&f.actor.world.pos, &flank) < 14) {
                    flank.x = f.target->world.pos.x - Math_SinS(angle) * 35;
                    flank.z = f.target->world.pos.z - Math_CosS(angle) * 35;
                }
                Tesseract_TrialHoverStrip(&f.actor, flank);
            }
        }
        if (!Tesseract_TrialReady(f.kit->id, f.target, f.kit->windup)) return;
        if (guardRecovery) f.keptVow = {};
        f.focusedMarkLocked = focusedMarkLocked;
        if (f.kit->id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning()) {
            // A requested interrupt can already be late by the time the needle leaves Sheik's hand.
            const u32 copy = TesseractGear::WornCrazegripCopy();
            f.crazegrip.intentCopy = copy && interruptOrder && InterruptibleCast(f.target) ? copy : 0;
        }
        f.action = action;
        f.signature = action != TESS_ACTION_BASIC;
        f.burst = false;
        f.cleanLanding = false;
        f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &f.target->world.pos);
        if (IsCounterpartTechnique(f)) {
            f.counterpartComboSecond = false;
            if (action == TESS_ACTION_L40) {
                f.counterpartDodgeTell = reinterpret_cast<const EnTest*>(f.target)->swordTellFrame;
                f.evade = CounterpartDodgeTicks;
                return;
            }
        }
        if (IsGuardSweep(f)) {
            f.windup = GuardSweepWindup;
            return;
        }
        if (impaTechnique) {
            f.impaActionPosition = f.actor.world.pos;
            if (action == TESS_ACTION_L55) {
                Fire(play, f);
            } else if (action == TESS_ACTION_L70) {
                f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
                f.windup = ThrustCounterWindup;
            } else {
                f.windup = f.kit->windup;
            }
            return;
        }
        if (f.signature && f.kit->id == TESS_RECRUIT_IMPA) {
            bool crossedStrip = false;
            const int slowResistance = !Tesseract_TrialRunning() && TesseractGear::WornQuietFeet()
                                           ? TesseractGear::QuietFeetSlowResistance : 0;
            if (Step(play, f.actor, flank, 36.0f, true, &crossedStrip, slowResistance)) {
                f.evade = 7;
                f.cleanLanding = IsMasterySignature(f);
                if (crossedStrip) Tesseract_TrialEvent(f.kit->id, TESS_TRIAL_HOVER, f.target);
            }
        }
        const bool reaction = f.kit->id == TESS_RECRUIT_RAURU && (action == TESS_ACTION_L40 || action == TESS_ACTION_L55);
        const bool casterInterrupt = f.kit->id == TESS_RECRUIT_SHEIK && action == TESS_ACTION_L55;
        f.windup = reaction ? RauruReactionWindup : casterInterrupt ? 1 : f.kit->windup - (f.cleanLanding ? 2 : 0);
        if (ExpansionRecruit(f.kit->id) && !Tesseract_TrialRunning()) {
            const u8 recruit = f.kit->id;
            if (action == TESS_ACTION_L10) f.windup = std::max(2, f.windup / 2);
            // Stalfos tracks Link through frame three. Turn the slash on frames four to six, before CanBait closes.
            if (recruit == TESS_RECRUIT_DAMPE && action == TESS_ACTION_L25) f.windup = 4;
            if (RecruitSignature(action) && IsRecruitGuard(f)) {
                // An interrupt order must brace before the short downward slash lands.
                if (WindingUp(f.target) || recruit == TESS_RECRUIT_TALON) f.windup = 3;
                if (action == TESS_ACTION_MASTERY) f.windup = std::max(1, f.windup - 2);
            }
            if (FieldAid(recruit, action, false) == RecruitAidKind::Tempo)
                f.windup = action == TESS_ACTION_L10 || Tesseract_FullPower(recruit) ? 1 : 2;
            if (RecruitSignature(action)) {
                if ((recruit == TESS_RECRUIT_BUSINESS_SCRUB || recruit == TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR) &&
                    WindingUp(f.target)) f.windup = 2;
                if (recruit == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT &&
                    (Tesseract_HeroBrokeGuard(play, f.target) || Tesseract_DaruniaOpenedGuard(f.target))) f.windup = 2;
                if (f.kit->role == RecruitRole::Attack &&
                    (Tesseract_FullPower(recruit) || action == TESS_ACTION_MASTERY))
                    f.windup = std::max(1, f.windup - 2);
            }
        }
        if (f.windup > 1 && f.kit->id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning() &&
            (action == TESS_ACTION_BASIC || IsSheikCasterNeedle(action) || action == TESS_ACTION_L100) &&
            EquippedBasicPrefix(f.kit->id, BasicPrefix::Quickdraw)) {
            --f.windup;
        }
        if (action == TESS_ACTION_BASIC) f.windup += SpendCrazegrip(f);
        if (IsCaster(f.kit->id) && Tesseract_UseQuickCast(play, f.kit->id)) {
            f.windup = std::max(1, f.windup / 2);
        }
        if (f.kit->id == TESS_RECRUIT_RUTO && PreparingSupport(f.kit->id, action) &&
            f.windup > 1 && LiveAnsweredCall(play, f)) {
            f.windup = std::max(1, f.windup - TesseractGear::AnsweredCallWindupReduction);
            f.answeredCall = {};
        }
        if (f.stolenTime.pendingCopy && f.kit->id == TESS_RECRUIT_RUTO && PreparingSupport(f.kit->id, action)) {
            if (!Tesseract_TrialRunning() && f.stolenTime.pendingCopy == TesseractGear::WornStolenTimeCopy()) {
                f.windup += TesseractGear::StolenTimeTicks;
            }
            f.stolenTime.pendingCopy = 0;
        }
    }
}

void Draw(Actor* actor, PlayState* play);

int TemperedHeartLoss(PlayState* play, const Fighter& fighter, int loss, int hp) {
    constexpr int HeavyTouchDamage = 16;
    const auto& body = fighter.body;
    const auto& hit = body.info;
    const auto* attack = hit.acHit;
    const auto* element = hit.acHitInfo;
    if (hp <= 0 || loss < hp || !attack || !element || !attack->actor || body.base.ac != attack->actor ||
        attack->at != &fighter.actor || (attack->atFlags & (AT_HIT | AT_TYPE_ENEMY | AT_BOUNCED)) !=
                                             (AT_HIT | AT_TYPE_ENEMY) ||
        (body.base.acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        element->atHit != &body.base || element->atHitInfo != &hit ||
        element->toucher.damage - hit.bumper.defense < HeavyTouchDamage) return loss;

    const auto affinity = TesseractGear::IncomingAffinity(*attack->actor, element->toucher.effect);
    if ((affinity != TESS_AFFINITY_FIRE && affinity != TESS_AFFINITY_ICE && affinity != TESS_AFFINITY_MAGIC) ||
        Tesseract_CreatureMixedSlash(play, attack, &fighter.actor) ||
        !Tesseract_UseTemperedHeart(play, fighter.kit->id)) return loss;
    return hp - 1;
}

void Update(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    const u8 id = f.kit->id;
    if (id == TESS_RECRUIT_NABOORU && (f.forgeRing.guardCopy || f.forgeRing.earnedCopy || f.shieldStance.forgeRingCopy)) {
        if (!ForgeRingLive(play, f)) {
            f.forgeRing = {};
            f.shieldStance.forgeRingCopy = 0;
        } else {
            if (play->gameplayFrames - f.forgeRing.guardFrame > TesseractGear::ForgeRingGuardTicks)
                f.forgeRing.guardCopy = 0;
            if (play->gameplayFrames - f.forgeRing.earnedFrame > TesseractGear::ForgeRingWindow)
                f.forgeRing.earnedCopy = 0;
        }
    }
    if (id == TESS_RECRUIT_RAURU && (f.cinderBank.bankedCopy || f.cinderBank.shotCopy) &&
        (Tesseract_TrialRunning() || play->roomCtx.status || play->transitionTrigger || play->transitionMode)) {
        f.cinderBank = {};
    }
    if (id == TESS_RECRUIT_RUTO && (f.stolenTime.pendingCopy || f.stolenTime.burstCopy) &&
        (Tesseract_TrialRunning() || play->roomCtx.status || play->transitionTrigger || play->transitionMode)) {
        f.stolenTime = {};
    }
    if (id == TESS_RECRUIT_IMPA && f.duskThread.copy) {
        const bool expired = f.duskThread.target ? play->gameplayFrames - f.duskThread.frame > 45u : !IsShadowPass(f);
        if (expired || f.down || Tesseract_TrialRunning() || play->roomCtx.status ||
            play->transitionTrigger || play->transitionMode) f.duskThread = {};
    }
    if (id == TESS_RECRUIT_IMPA && f.oathweight.copy &&
        (Tesseract_TrialRunning() || play->roomCtx.status || play->transitionTrigger || play->transitionMode)) {
        f.oathweight = {};
    }
    if (id == TESS_RECRUIT_SHEIK && (f.crazegrip.intentCopy || f.crazegrip.shotCopy || f.crazegrip.pendingCopy) &&
        (Tesseract_TrialRunning() || play->roomCtx.status || play->transitionTrigger || play->transitionMode)) {
        f.crazegrip = {};
    }
    if (actor->room != play->roomCtx.curRoom.num || !Tesseract_IsInParty(id)) {
        Actor_Kill(actor);
        return;
    }
    if (!FieldActive(play)) {
        f.actionStagger = 0;
        Cancel(f);
        ClearMastery(f);
        return;
    }
    UpdateSuppression(play, f);
    if (id == TESS_RECRUIT_DAMPE) ResolveRecruitLantern(play, f);
    f.moving = false;
    f.animation.following = false;
    f.animation.moveStart = actor->world.pos;
    if (f.oathweight.copy && f.oathweight.copy != TesseractGear::WornOathweightCopy()) f.oathweight = {};
    const bool recoveringPass = f.oathweight.copy && !IsShadowPass(f);
    const bool wasDown = f.down != 0;
    TesseractFighterSheet sheet{};
    if (!Tesseract_UpdatePartyHealth(*actor, id, f.down, sheet)) {
        Incapacitate(f);
        return;
    }
    if (f.sharedWell.ticks && (!LiveSharedWell(play, f) || --f.sharedWell.ticks == 0)) {
        f.sharedWell = {};
    }
    if (auto& call = f.answeredCall; call.ticks && call.frame != play->gameplayFrames) {
        call.frame = play->gameplayFrames;
        if (--call.ticks == 0) call = {};
    }
    actor->draw = Draw;
    if (wasDown) {
        f.body.base.acFlags &= ~AC_HIT;
        f.recovery = 30;
    }
    if (id == TESS_RECRUIT_NAVI) {
        Actor* fairy = GET_PLAYER(play)->naviActor;
        if (!fairy || !fairy->update) {
            Cancel(f);
            return;
        }
        actor->world.pos = fairy->world.pos;
        if (f.naviWard.ticks) {
            for (auto& charge : f.naviWard.charges) {
                if (!WardChargeActive(f.naviWard, charge)) {
                    charge = {};
                    continue;
                }
                if (charge.pending) {
                    CreditMeasuredStorm(play, f, charge);
                    Spark(play, charge.hit, f.kit->color);
                    Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
                    if (IsNaviAllyWard(id, f.action)) ProtectedAlly(f);
                    if (charge.spell) RestoreReturningChime(id, charge.id);
                    const bool leadShieldWon = charge.id == TESS_RECRUIT_NONE && f.naviWard.shieldContact &&
                                               f.naviWard.shieldFrame == charge.contactFrame;
                    if (f.naviWard.aegis && !leadShieldWon && charge.contactFrame == play->gameplayFrames) {
                        Tesseract_DimmingWardStrike(play, charge.contact, charge.ally, nullptr);
                    }
                    charge.pending = false;
                }
                if (charge.contact && (!charge.threat || charge.contactFrame != play->gameplayFrames)) charge = {};
            }
            if (--f.naviWard.ticks == 0 || !CombatNearby(play, f) ||
                std::none_of(f.naviWard.charges.begin(), f.naviWard.charges.end(),
                    [](const AllyWard::Charge& charge) { return charge.ally != nullptr; })) {
                f.naviWard = {};
            }
        }
        std::erase_if(warnedWindups, [](Actor* enemy) { return !WindingUp(enemy); });
        marks.erase(std::remove_if(marks.begin(), marks.end(), [&](Mark& m) {
            if (!Tesseract_FieldCanTarget(play, m.enemy) || --m.ticks <= 0) return true;
            if (m.ticks % 5 == 0) Spark(play, m.enemy->focus.pos, f.kit->color);
            return false;
        }), marks.end());
    } else {
        Tesseract_UpdateCompanionTalk(play, actor, id);
        ScoutThreat(play, f);
    }
    if (id == TESS_RECRUIT_NABOORU) FinishWatchfulBlock(play, f);
    ResolveGuardDrawbacks(play, f);
    ResolveShieldStance(play, f);
    if (id == TESS_RECRUIT_BIGGORON) ResolveForgeDoor(play, f);
    if (f.recruitGuardContact.attack) {
        const auto contact = f.recruitGuardContact;
        f.recruitGuardContact = {};
        // Native shield and body receivers have finished before actor updates begin.
        if (contact.projectile && f.blockFrame == play->gameplayFrames && NativeGuardProjectile(play, contact.attack)) {
            Tesseract_StopGuardProjectile(contact.attack);
        }
    }
    u8 actionStagger = 0;
    if (f.body.base.acFlags & AC_HIT) {
        f.body.base.acFlags &= ~AC_HIT;
        if (IsRecruitGuard(f) && !Tesseract_TrialRunning()) {
            f.guarding = f.cityWallGuardBonus = 0;
            f.recruitGuardUsed = false;
            if (id == TESS_RECRUIT_MEDIGORON) f.opening = nullptr;
        }
        s16 actionRecovery = 16;
        if (actor->colChkInfo.damage) {
            const int ordinaryLoss = TesseractGear::ResistGearDamage(
                play, id, *actor, f.body.info, sheet, std::max(1, actor->colChkInfo.damage * 3 - sheet.armor / 12),
                true);
            const int loss = TemperedHeartLoss(play, f, ordinaryLoss, sheet.currentHp);
            bool fairyConsumed;
            const int hp = Tesseract_ChangeFighterHealth(play, id, -loss, fairyConsumed);
            BankCinder(play, f, sheet.currentHp, hp, fairyConsumed);
            BeginSharedBreathRecovery(f, sheet.currentHp, hp, fairyConsumed);
            if (fairyConsumed || (hp >= 0 && hp < sheet.currentHp)) {
                Tesseract_RookInjury(play, id, f.body.base, f.body.info, !fairyConsumed && hp > 0);
            }
            actor->colChkInfo.health = std::clamp(hp, 0, 255);
            if (hp >= 0 && hp < sheet.currentHp) {
                Tesseract_CreatureCastAcceptedHit(play, &f.body.base, &f.body.info, false);
            } else if (fairyConsumed) {
                Tesseract_CreatureFairySavedHit(play, &f.body.base, &f.body.info);
            }
            if (hp > 0 && hp < sheet.currentHp && loss < sheet.currentHp) {
                if (id == TESS_RECRUIT_NABOORU && !fairyConsumed) {
                    FinishRuneplated(play, f, sheet, sheet.currentHp - hp);
                }
                actionRecovery = Tesseract_PartyHitGearRecovery(play, id, f.body.base, f.body.info, sheet.currentHp - hp);
                if (const u8 extra = Tesseract_ThirdBeatStagger(play, &f.body.base, &f.body.info)) {
                    actionStagger = actionRecovery + extra;
                } else if (!fairyConsumed) {
                    const u8 stagger = TesseractGear::UngroundedStagger(id);
                    if (stagger && Tesseract_GroundedShockHit(play, &f.body.base, &f.body.info)) {
                        actionStagger = stagger;
                    }
                }
            }
        }
        if (!actor->colChkInfo.health) {
            f.down = true;
            Incapacitate(f);
            return;
        }
        if (IsShadowPass(f)) EndShadowPass(f);
        if (IsImpaFieldTechnique(f) && (f.windup || f.follow || f.interceptHit.body || f.action == TESS_ACTION_L70)) {
            Cancel(f, true);
        }
        if (id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() &&
            (f.mirrorProjectile || f.shieldStance.ticks || f.heavyBlock ||
             (f.flight && f.action == TESS_ACTION_L100))) Cancel(f, true);
        if (BiggoronField(f) && (f.forge.target || f.setFeetContact || BiggoronReaction(f.action) ||
            IsGuardSweep(f) ||
            f.action == TESS_ACTION_L100 || f.action == TESS_ACTION_L10)) Cancel(f, true);
        f.recoverGuard = 0;
        f.recovery = actionRecovery;
        if (actionRecovery < 16) f.hitProtection = 16;
        f.cleanLanding = false;
    }
    const bool windstep = id == TESS_RECRUIT_SHEIK && UpdateWindstep(play, f);
    const u8 lift = f.kit->lift;
    const Vec3f liftCheckPos = actor->world.pos;
    const s16 previousLift = f.body.dim.yShift;
    // Reach uses the starting pose. A move can cross a low ceiling, but only grant one rise per tick.
    const auto updateLift = [&](const Vec3f& at) {
        const bool headroom = Clear(play, { at.x, at.y + 3.0f, at.z },
                                        { at.x, at.y + f.kit->bodyHeight + lift, at.z });
        f.body.dim.yShift = headroom ? static_cast<s16>(std::min<int>(lift, previousLift + 4)) : 0;
        actor->shape.yOffset = f.body.dim.yShift / f.kit->scale;
    };
    if (lift) updateLift(liftCheckPos);
    bool bodyRegistered = false;
    if (!f.recovery && !f.hitProtection) {
        Collider_UpdateCylinder(actor, &f.body);
        const auto slot = CollisionCheck_SetAC(play, &play->colChkCtx, &f.body.base);
        bodyRegistered = slot >= 0;
        if (windstep) {
            f.windstep.bodySlot = slot;
            f.windstep.bodyFrame = play->gameplayFrames;
        }
    }
    if (f.recovery && --f.recovery == 0) FinishSharedBreathRecovery(play, f);
    if (f.hitProtection) --f.hitProtection;
    ResolveMirrorReturn(play, f);
    UpdateKeptVow(play, f);
    if (f.guarding && --f.guarding == 0) {
        f.recruitGuardUsed = false;
        f.cityWallGuardBonus = 0;
        if (f.guardDrawback.broken) ExtendGuardRecovery(f);
        // Stance holds Basic until this update. Preserve the spent delay beyond that hold,
        // without adding it twice for a late block or lengthening a canceled stance.
        if (f.shieldStance.hollowGuardSpent) {
            f.cooldown = std::max<int>(f.cooldown, TesseractGear::GuardDrawbackTicks + 1);
        }
        f.guardDrawback = {};
        f.answerGuardCopy = 0;
        f.mirrorProjectile = nullptr;
        f.shieldStance = {};
    } else if (f.shieldStance.ticks) {
        f.shieldStance.ticks = f.guarding;
    }
    if (f.ward) --f.ward;
    if (f.recentBlock) --f.recentBlock;
    if (f.recentFeint && --f.recentFeint == 0 && f.feintAlly) ClearWoundedFeint(f);
    if (f.feintApproachTicks) --f.feintApproachTicks;
    if (Tesseract_TrialRunning()) f.temperedGuard = f.steadyCleave = 0;
    if (f.temperedGuard) --f.temperedGuard;
    if (f.steadyCleave) --f.steadyCleave;
    if (f.forgeBarrierTicks) --f.forgeBarrierTicks;
    if (f.evade) --f.evade;
    if (f.recoverGuard) --f.recoverGuard;
    if (f.cooldown) {
        if (--f.cooldown == 0) f.protectRecovery = false;
    }
    if (f.signatureCooldown && --f.signatureCooldown == 0) f.inspectionRecovery = false;
    if (id == TESS_RECRUIT_RUTO) {
        if (Tesseract_TrialRunning()) f.ripplingCopy = 0;
        ResolveRutoWaterGuard(play, f);
    } else if (f.spellWard.ticks) {
        const auto& charge = f.spellWard.charges[0];
        if (f.spellWard.openPalmCopy && TesseractGear::WornOpenPalmCopy() != f.spellWard.openPalmCopy) {
            f.spellWard.openPalmCopy = 0;
        }
        if (charge.pending) {
            // Let the shield resolve first, then extinguish the absorbed fireball with its native lifetime.
            if (charge.threat && charge.threat->update && charge.threat->params == 0) {
                auto& fire = *reinterpret_cast<EnAnubiceFire*>(const_cast<Actor*>(charge.threat));
                fire.unk_15A = 0;
                fire.actor.velocity = {};
                GrantBreakwater(play, f, f.spellWard, charge);
                if (f.spellWard.secondWatchCopy && charge.contact == &fire.cylinder.base &&
                    charge.contactFrame == play->gameplayFrames && charge.id != id &&
                    LivingAlly(play, charge.id) == charge.ally && !Tesseract_TrialRunning() &&
                    TesseractGear::WornSecondWatchCopy() == f.spellWard.secondWatchCopy) {
                    Tesseract_RestoreMana(charge.id, TesseractGear::SecondWatchManaRestore);
                }
                if (f.spellWard.wardingBell && charge.contactFrame == play->gameplayFrames &&
                    !Tesseract_TrialRunning() && charge.ally && LivingAlly(play, charge.id) == charge.ally) {
                    using namespace TesseractGear;
                    wardingBell[charge.id] = { charge.ally, play->gameplayFrames, play->roomCtx.curRoom.num, WardingBellTicks };
                    const auto message = "Warding Bell grants " + std::string(FighterName(charge.id)) + " +" +
                                         std::to_string(WardingBellResistance) + "% Light resistance for " +
                                         std::to_string(WardingBellTicks) + " field ticks.";
                    Notification::Emit({ .message = message });
                }
            }
            Spark(play, charge.hit, f.kit->color);
            Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            CreditThirdCup(id, f.spellWard.thirdCupCopy);
            if (IsRauruWard(id, f.action)) ProtectedAlly(f);
            RestoreReturningChime(id, charge.id);
            f.spellWard = {};
        } else if (LivingAlly(play, charge.id) != charge.ally) {
            f.spellWard = {};
        } else if (--f.spellWard.ticks == 0) {
            TesseractFighterSheet recipient{};
            if (f.spellWard.openPalmCopy && !charge.contact &&
                !Tesseract_TrialRunning() &&
                Tesseract_GetFighterSheet(charge.id, &recipient) &&
                recipient.currentMana < recipient.mana) {
                Tesseract_RestoreMana(charge.id, TesseractGear::OpenPalmManaRestore);
                Spark(play, charge.ally->focus.pos, f.kit->color);
            }
            f.spellWard = {};
        }
    }
    if (f.solarWard.ticks) {
        auto& charge = f.solarWard.charges[0];
        if (charge.pending) {
            Spark(play, charge.hit, f.kit->color);
            charge.pending = false;
        }
        if (--f.solarWard.ticks == 0 || LivingAlly(play, charge.id) != charge.ally ||
            (charge.contact && (!charge.threat || play->gameplayFrames - charge.contactFrame > 1))) f.solarWard = {};
    }
    if (f.dispelled && play->gameplayFrames - f.dispelFrame > DispelFollowupTicks) f.dispelled = nullptr;
    if (Actor* guard = f.weakenedGuard) {
        const u32 age = play->gameplayFrames - f.guardFrame;
        if (age > 2 || Tesseract_TrialRunning() || !Tesseract_FieldCanTarget(play, guard)) {
            f.weakenedGuard = nullptr;
        } else if (age != 0 && MagicGuardDown(guard)) {
            auto& bubble = *reinterpret_cast<EnBb*>(guard);
            // The native flame countdown reaches zero when the Bubble consumes this break.
            if (bubble.actionVar2 == 0) bubble.timer += 30;
            f.weakenedGuard = nullptr;
        }
    }
    if (f.baited) {
        if (!f.feintAlly) CheckFeint(play, f);
        if (!f.recentFeint) f.baited = nullptr;
    }
    if (f.feintTarget && play->gameplayFrames - f.feintFrame > SheikFeintWindow) {
        f.feintTarget = nullptr;
        f.sureFeint = false;
    }
    if (f.opening && (play->gameplayFrames - f.openingFrame > 36 || Tesseract_TrialRunning())) {
        f.opening = nullptr;
    }
    if (f.flanked && (Tesseract_TrialRunning() || play->gameplayFrames - f.flankFrame > HoverPivotWindow ||
                     !Tesseract_FieldCanTarget(play, f.flanked))) f.flanked = nullptr;
    if (f.riposteSwing.action &&
        (play->gameplayFrames - f.blockFrame > 2 || (IsNabooruRiposte(f) && !f.heavyBlock))) {
        f.riposteSwing = {};
    }
    ResolveHit(play, f);
    // The last flight segment already has flight == 0 at submission. Resolve its collision first.
    if (f.crazegrip.shotCopy && !f.flight) {
        if (f.crazegrip.shotCopy == TesseractGear::WornCrazegripCopy()) {
            f.crazegrip.pendingCopy = f.crazegrip.shotCopy;
        }
        f.crazegrip.shotCopy = 0;
    }
    if (BiggoronField(f)) {
        if (!f.recentBlock || (f.action == TESS_ACTION_L55 && !f.windup)) f.setFeetContact = false;
        if (f.forge.target) {
            const u32 age = play->gameplayFrames - f.forge.frame;
            if (!Tesseract_FieldCanTarget(play, f.forge.target) ||
                age > (f.forge.phase == ForgePhase::Seam ? ArmorSeamWindow : ForgeFollowupWindow) ||
                f.forge.phase == ForgePhase::Swing ||
                (f.forge.phase == ForgePhase::Seam && f.action == TESS_ACTION_L70 && !f.windup)) {
                f.forge = {};
            } else if (f.forge.phase == ForgePhase::Contact && age >= 2) {
                // The enemy consumes the hit on its own update and exposes its own armor.
                if (ExposedIronKnuckle(f.forge.target)) {
                    f.forge.phase = ForgePhase::Seam;
                    Spark(play, f.forge.target->focus.pos, f.kit->color);
                } else {
                    f.forge = {};
                }
            }
        }
    }
    if (actionStagger) {
        ClearActionPose(f);
        // Preserve the native damage and prior-hit reactions before canceling uncommitted actions.
        f.actionStagger = actionStagger;
        if (f.windup && !f.flight && f.burst) f.burst = f.signature = false;
        f.windup = f.follow = 0;
        if (IsCounterpartTechnique(f)) f.evade = 0;
    }
    if (f.actionStagger) {
        f.moving = false;
        if (f.flight || f.cuccoRush.ticks) Fight(play, f); // Released attacks still move and resolve normally.
        --f.actionStagger;
    } else if (!windstep) {
        Fight(play, f);
    }
    if (recoveringPass && f.oathweight.ticks && !--f.oathweight.ticks) f.oathweight = {};
    const Vec3f& finalPos = actor->world.pos;
    if (lift && (finalPos.x != liftCheckPos.x || finalPos.y != liftCheckPos.y || finalPos.z != liftCheckPos.z)) {
        updateLift(finalPos);
        // The collision list holds this cylinder by reference until the next collision pass.
        if (bodyRegistered) Collider_UpdateCylinder(actor, &f.body);
    }
    Animate(f, play);
    Actor_SetFocus(actor, f.kit->bodyHeight ? f.kit->bodyHeight + f.body.dim.yShift : 42.0f);
}

const Kit* ZeldaKit(const Kit* kit) {
    return kit->id == TESS_RECRUIT_SHEIK && LINK_IS_CHILD ? &childZeldaKit : kit;
}

const Kit* MalonKit(const Kit* kit) {
    if (kit->id != TESS_RECRUIT_MALON || !LINK_IS_CHILD) return kit;
    static constexpr Kit child = [] {
        Kit result = *FindKit(TESS_RECRUIT_MALON);
        result.skeleton = gMalonChildSkel;
        result.idle = result.walk = result.strike = gMalonChildIdleAnim;
        result.eye = gMalonChildEyeOpenTex;
        result.face = gMalonChildNeutralMouthTex;
        return result;
    }();
    return &child;
}

const Kit* RutoKit(const Kit* kit) {
    if (kit->id != TESS_RECRUIT_RUTO || !LINK_IS_CHILD) return kit;
    static constexpr Kit child = [] {
        Kit form = *FindKit(TESS_RECRUIT_RUTO);
        form.skeleton = gRutoChildSkel;
        form.idle = gRutoChildWait2Anim;
        form.walk = gRutoChildWalkAnim;
        form.strike = gRutoChildBringArmsUpAnim;
        form.eye = gRutoChildEyeOpenTex;
        form.face = gRutoChildMouthClosedTex;
        return form;
    }();
    return &child;
}

const Kit* EponaKit(const Kit* kit) {
    if (!kit || kit->id != TESS_RECRUIT_EPONA || !LINK_IS_ADULT) return kit;
    static constexpr Kit adult = [] {
        Kit base = *FindKit(TESS_RECRUIT_EPONA);
        base.skeleton = gEponaSkel;
        base.idle = gEponaIdleAnim;
        base.walk = gEponaTrottingAnim;
        base.strike = gEponaWhinnyAnim;
        base.eye = gEponaEyeOpenTex;
        base.scale = AdultEponaScale;
        return base;
    }();
    return &adult;
}

void InitSeatedLegs(Fighter& f, PlayState* play) {
    const u8 id = f.kit->id;
    if (!UsesBorrowedLegs(id)) return;

    const auto skeleton = std::dynamic_pointer_cast<SOH::Skeleton>(
        ResourceMgr_GetResourceByNameHandlingMQ(object_daiku_Skel_007958));
    if (!skeleton || skeleton->type != SOH::SkeletonType::Flex || skeleton->limbType != SOH::LimbType::Standard ||
        skeleton->limbCount != SeatedLegLimbCount || skeleton->dListCount != SeatedLegLimbCount ||
        skeleton->limbTable.size() != SeatedLegLimbCount || skeleton->skeletonHeaderSegments.size() != SeatedLegLimbCount) {
        return;
    }

    // DrawFlex traverses the full hierarchy, even for limbs whose display lists are hidden.
    constexpr u8 children[] = { 1, 2, 3, LIMB_DONE, 5, 6, LIMB_DONE, 8, 9, 10, LIMB_DONE, 12, 13, LIMB_DONE, 15, LIMB_DONE };
    constexpr u8 siblings[] = { LIMB_DONE, 4, LIMB_DONE, LIMB_DONE, 7, LIMB_DONE, LIMB_DONE, LIMB_DONE,
                                11, LIMB_DONE, LIMB_DONE, 14, LIMB_DONE, LIMB_DONE, LIMB_DONE, LIMB_DONE };
    // The sole offsets were measured on these leg chains in model space.
    constexpr Vec3s legOffsets[] = { { 350, 50, 600 }, { 1600, 0, 0 }, { 1050, 0, 0 },
                                     { 350, 50, -600 }, { 1600, 0, 0 }, { 1050, 0, 0 } };
    for (int i = 0; i < SeatedLegLimbCount; ++i) {
        const auto limb = std::dynamic_pointer_cast<SOH::SkeletonLimb>(
            ResourceMgr_GetResourceByNameHandlingMQ(skeleton->limbTable[i].c_str()));
        if (!limb || limb->limbType != SOH::LimbType::Standard ||
            limb->GetRawPointer() != skeleton->skeletonHeaderSegments[i]) return;
        const auto& data = limb->limbData.standardLimb;
        if (!data.dList || data.child != children[i] || data.sibling != siblings[i]) return;
        if (i >= 1 && i <= 6) {
            const auto& offset = legOffsets[i - 1];
            if (data.jointPos.x != offset.x || data.jointPos.y != offset.y || data.jointPos.z != offset.z) return;
        }
    }

    const auto* header = ResourceMgr_LoadSkeletonByName(object_daiku_Skel_007958, nullptr);
    if (header != skeleton->GetRawPointer() || !ResourceMgr_LoadAnimByName(object_daiku_Anim_000600) ||
        !ResourceMgr_LoadAnimByName(object_daiku_Anim_000C44)) return;
    SkelAnime_InitFlex(play, &f.auxiliarySkel, (FlexSkeletonHeader*)object_daiku_Skel_007958,
                       (AnimationHeader*)object_daiku_Anim_000600, nullptr, nullptr, 0);
    f.seatedLegsHeader = header;
}

void Init(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    f.kit = actor->params > TESS_RECRUIT_NONE && actor->params < TESS_RECRUIT_COUNT
                ? FindKit(static_cast<u8>(actor->params)) : nullptr;
    if (!f.kit) {
        Actor_Kill(actor);
        return;
    }
    switch (f.kit->id) {
        case TESS_RECRUIT_EPONA: f.kit = EponaKit(f.kit); break;
        case TESS_RECRUIT_MALON: f.kit = MalonKit(f.kit); break;
        case TESS_RECRUIT_RUTO: f.kit = RutoKit(f.kit); break;
        case TESS_RECRUIT_SHEIK: f.kit = ZeldaKit(f.kit); break;
    }
    const bool alternate = f.kit != FindKit(f.kit->id);
    if ((alternate || ExpansionRecruit(f.kit->id)) &&
        (!ResourceMgr_LoadSkeletonByName(f.kit->skeleton, nullptr) ||
         !ResourceMgr_LoadAnimByName(f.kit->idle) || !ResourceMgr_LoadAnimByName(f.kit->walk) ||
         !ResourceMgr_LoadAnimByName(f.kit->strike) ||
         (ChildRuto(f) && (!ResourceMgr_LoadAnimByName(gRutoChildHoldArmsUpAnim) ||
                           !ResourceMgr_LoadAnimByName(gRutoChildBringHandsDownAnim))))) {
        f.kit = nullptr;
        Actor_Kill(actor);
        return;
    }
    active[f.kit->id] = &f;
    f.down = Tesseract_InitPartyHealth(*actor, f.kit->id);
    if (f.down) actor->draw = nullptr;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    Actor_SetScale(actor, f.kit->scale);
    if (f.kit->id != TESS_RECRUIT_NAVI) {
        ActorShape_Init(&actor->shape, 0, ActorShadow_DrawCircle, 14.0f);
    }
    if (f.kit->rig == RecruitRig::Horse) {
        Skin_Init(play, &f.skin, (SkeletonHeader*)f.kit->skeleton, (AnimationHeader*)f.kit->idle);
    } else if (f.kit->rig == RecruitRig::Rigid) {
        SkelAnime_Init(play, &f.skel, (SkeletonHeader*)f.kit->skeleton, (AnimationHeader*)f.kit->idle,
                       nullptr, nullptr, 0);
    } else if (f.kit->skeleton) {
        SkelAnime_InitFlex(play, &f.skel, (FlexSkeletonHeader*)f.kit->skeleton, (AnimationHeader*)f.kit->idle,
                           nullptr, nullptr, 0);
    }
    if (f.kit->id == TESS_RECRUIT_CUCCO_LADY && ResourceMgr_LoadSkeletonByName(gCuccoSkel, nullptr) &&
        ResourceMgr_LoadAnimByName(gCuccoAnim)) {
        SkelAnime_InitFlex(play, &f.auxiliarySkel, (FlexSkeletonHeader*)gCuccoSkel, (AnimationHeader*)gCuccoAnim,
                           nullptr, nullptr, 0);
    }
    InitSeatedLegs(f, play);
    Collider_InitCylinder(play, &f.attack);
    Collider_SetCylinder(play, &f.attack, actor, &attackInit);
    Collider_InitCylinder(play, &f.body);
    Collider_SetCylinder(play, &f.body, actor, &bodyInit);
    if (f.kit->bodyRadius) f.body.dim.radius = f.kit->bodyRadius;
    if (f.kit->bodyHeight) f.body.dim.height = f.kit->bodyHeight;
    if (f.kit->id == TESS_RECRUIT_NAVI) {
        f.body.dim.radius = 8;
        f.body.dim.height = 16;
        f.body.dim.yShift = -8;
    }
    // These three recruits share the same body and can wear the same gear.
    const char* role = nullptr;
    switch (f.kit->id) {
        case TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR: role = "Diving instructor"; break;
        case TESS_RECRUIT_ZORA_SHOPKEEPER: role = "Shopkeeper"; break;
        case TESS_RECRUIT_ZORA_COURIER: role = "Courier"; break;
    }
    if (role) {
        NameTag_RegisterForActorWithOptions(actor, role, { "TesseractZoraRole", 4, f.kit->color, false, true });
    }
    Animate(f, play);
}

void Destroy(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    if (!f.kit) return;
    if (active[f.kit->id] == &f) {
        if (f.kit->id == TESS_RECRUIT_BIGGORON) TesseractGear::ClearFirstThrough();
        if (f.kit->id == TESS_RECRUIT_NABOORU) Tesseract_InvalidateRedoubt();
        if (f.kit->id == TESS_RECRUIT_NABOORU) TesseractGear::ClearRuneplated();
        active[f.kit->id] = nullptr;
    }
    if (f.kit->id == TESS_RECRUIT_NAVI) {
        marks.clear();
        warnedWindups.clear();
    }
    if (f.auxiliarySkel.skeleton) SkelAnime_Free(&f.auxiliarySkel, play);
    if (f.kit->rig == RecruitRig::Horse) {
        Skin_Free(play, &f.skin);
    } else if (f.kit->skeleton) {
        SkelAnime_Free(&f.skel, play);
    }
    Collider_DestroyCylinder(play, &f.attack);
    Collider_DestroyCylinder(play, &f.body);
}

struct EquipmentMounts {
    int mainHand, offHand, forearm;
    float mainGrip, offGrip, shieldOffset;
};

EquipmentMounts HandMounts(const Fighter& f) {
    switch (f.kit->id) {
        case TESS_RECRUIT_RAURU: return { 5, 8, 7, 520.0f, 520.0f, 0.0f };
        case TESS_RECRUIT_GRANNY:
            if (f.skel.limbCount != 6 || f.skel.dListCount != 4) return {};
            return { 4, 0, 0, 960.0f, 0.0f, 0.0f };
        case TESS_RECRUIT_LAKESIDE_SCIENTIST:
            if (f.skel.limbCount != 13 || f.skel.dListCount != 12) return {};
            return { 8, 0, 0, 545.0f, 0.0f, 0.0f };
        case TESS_RECRUIT_POE_COLLECTOR:
            if (f.skel.limbCount != 12 || f.skel.dListCount != 10) return {};
            return { 10, 0, 0, 425.0f, 0.0f, 0.0f };
        case TESS_RECRUIT_RUTO:
            if (ChildRuto(f)) return { ChildRutoRightHand, ChildRutoLeftHand, ChildRutoLeftFin, 225.0f, 225.0f, 275.0f };
            return { 20, 15, 14, 310.0f, 310.0f, 340.0f };
        case TESS_RECRUIT_IMPA: return { 15, 12, 11, 350.0f, 350.0f, 410.0f };
        case TESS_RECRUIT_NABOORU: return { 14, 11, 10, 400.0f, 400.0f, 470.0f };
        case TESS_RECRUIT_SHEIK:
            if (f.kit == &childZeldaKit) {
                return { ZeldaRightHand, ZeldaLeftHand, ZeldaLeftForearm, 185.0f, 185.0f, 240.0f };
            }
            return { 15, 12, 11, 300.0f, 300.0f, 0.0f };
        case TESS_RECRUIT_MIDO: return { 15, 12, 11, 230.0f, 230.0f, 330.0f };
        case TESS_RECRUIT_TALON: return { 14, 11, 10, 340.0f, 340.0f, 430.0f };
        case TESS_RECRUIT_CARPENTER_BOSS:
        case TESS_RECRUIT_RESCUED_CARPENTER: return { 14, 11, 10, 360.0f, 360.0f, 430.0f };
        case TESS_RECRUIT_ZORA_DIVING_INSTRUCTOR:
        case TESS_RECRUIT_ZORA_SHOPKEEPER:
        case TESS_RECRUIT_ZORA_COURIER: return { 14, 11, 10, 360.0f, 360.0f, 430.0f };
        // King Zora's arm and fist share a limb. The palm is near local X 3400.
        case TESS_RECRUIT_KING_ZORA: return { 10, 9, 9, 3400.0f, 520.0f, 590.0f };
        case TESS_RECRUIT_BIGGORON:
        case TESS_RECRUIT_DARUNIAS_SON:
        case TESS_RECRUIT_ROLLING_GORON:
        case TESS_RECRUIT_MEDIGORON: return { 13, 16, 15, 590.0f, 590.0f, 850.0f };
        default: return {};
    }
}

u8 WornBase(u8 fighter, u8 slot) {
    const auto* worn = TesseractGear::Worn(fighter, slot);
    return worn ? worn->base : static_cast<u8>(TESS_ITEM_NONE);
}

void SelectEquipment(Fighter& f) {
    const u8 id = f.kit->id;
    auto& visual = f.animation;
    const auto* main = TesseractGear::Worn(id, TESS_MAIN_HAND);
    const auto* off = TesseractGear::Worn(id, TESS_OFF_HAND);
    visual.mainModel = main ? main->base : static_cast<u8>(TESS_ITEM_NONE);
    visual.offModel = off && (!main || main->id != off->id) ? off->base : static_cast<u8>(TESS_ITEM_NONE);

    const bool released = visual.releaseClip != nullptr;
    const u8 action = released ? visual.releaseAction : f.action;
    const bool burst = released ? visual.releaseBurst : f.burst;
    if (action != TESS_ACTION_RED_POTION && action != TESS_ACTION_REVIVE &&
        (f.windup || released || f.guarding || IsShadowPass(f))) {
        switch (id) {
            case TESS_RECRUIT_RAURU:
                visual.mainModel = TESS_CHANNELING_ROD;
                break;
            case TESS_RECRUIT_CARPENTER_BOSS:
            case TESS_RECRUIT_RESCUED_CARPENTER:
                if (visual.mainModel == TESS_ITEM_NONE) visual.mainModel = TESS_GUARD_HAMMER;
                break;
            case TESS_RECRUIT_RUTO:
                visual.mainModel = (released ? visual.releaseSpear : !burst && BasicScoutSpear(id, action))
                                       ? TESS_SCOUT_SPEAR : TESS_WATER_TETHER;
                break;
            case TESS_RECRUIT_IMPA:
                if ((!burst && (action == TESS_ACTION_L25 || action == TESS_ACTION_L55)) ||
                    (released && visual.releaseSmoke)) {
                    visual.mainModel = TESS_ITEM_NONE;
                } else if (visual.mainModel == TESS_ITEM_NONE) {
                    visual.mainModel = TESS_SCOUT_BLADE;
                }
                break;
            case TESS_RECRUIT_NABOORU:
                if (f.guarding || burst || IsMirrorReturn(action) || action == TESS_ACTION_L70) {
                    visual.offModel = TESS_SPIRIT_MIRROR;
                }
                if (visual.mainModel == TESS_ITEM_NONE) visual.mainModel = TESS_DUNE_SCIMITAR;
                break;
            case TESS_RECRUIT_SHEIK:
                if ((released && visual.releaseSmoke) || (!burst && action == TESS_ACTION_L70) ||
                    (f.kit->skeleton == gSheikSkel && f.windup && f.signature && !IsSheikFieldTechnique(f))) {
                    visual.mainModel = TESS_ITEM_NONE;
                } else if (!burst && !Tesseract_TrialRunning() && action == TESS_ACTION_L40) {
                    visual.mainModel = TESS_SCOUT_BLADE;
                } else {
                    visual.mainModel = released ? TESS_ITEM_NONE : TESS_NEEDLE_SET;
                }
                break;
            case TESS_RECRUIT_BIGGORON:
                if (burst || ForgeCleave(action) || action == TESS_ACTION_L100 || visual.mainModel == TESS_ITEM_NONE) {
                    visual.mainModel = TESS_FORGE_GREATBLADE;
                }
                break;
        }
    }
    if (visual.mainModel == TESS_FORGE_GREATBLADE) visual.offModel = TESS_ITEM_NONE;
}

bool ShieldModel(u8 item) {
    return item == TESS_TRAILKEEPER_SHIELD || item == TESS_KITE_SHIELD ||
           item == TESS_REED_BUCKLER || item == TESS_SPIRIT_MIRROR;
}

void EquipmentMesh(PlayState* play, Gfx** gfx, const char* mesh, float scale) {
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
    gSPDisplayList((*gfx)++, (Gfx*)mesh);
}

void DiagonalProp(PlayState* play, Gfx** gfx, const char* mesh, float scale, Vec3f grip) {
    // These get-item meshes run from (-X, -Y, +Z) to (+X, +Y, -Z).
    // Rotate the long axis onto the same -Y line as the native Gerudo sword.
    Matrix_Push();
    Matrix_RotateZ(-2.1863f, MTXMODE_APPLY);
    Matrix_RotateY(-M_PI / 4, MTXMODE_APPLY);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    Matrix_Translate(-grip.x, -grip.y, -grip.z, MTXMODE_APPLY);
    EquipmentMesh(play, gfx, mesh, 1.0f);
    Matrix_Pop();
}

// The two eye segments on some faces share one texture. Keep mouths, colors and material ramps intact.
const char* PartyEye(const PlayState* play, const Fighter& f) {
    const char* open = f.kit->eye;
    const u32 tick = (play->gameplayFrames + 31u * f.kit->id) % 107;
    if (!open || f.windup || f.animation.releaseClip || tick >= 3) return open;
    struct Blink {
        const char* open;
        const char* half;
        const char* closed;
    };
    static const Blink eyes[] = {
        { gAdultRutoEyeOpenTex, gAdultRutoEyeHalfTex, gAdultRutoEyeClosedTex },
        { gImpaEyeOpenTex, gImpaEyeHalfTex, gImpaEyeClosedTex },
        { gNabooruEyeOpenTex, gNabooruEyeHalfTex, gNabooruEyeClosedTex },
        { gGoronCsEyeOpenTex, gGoronCsEyeHalfTex, gGoronCsEyeClosedTex },
        { gMidoEyeOpenTex, gMidoEyeHalfTex, gMidoEyeClosedTex },
        { gMalonAdultEyeOpenTex, gMalonAdultEyeHalfTex, gMalonAdultEyeClosedTex },
        { gMalonChildEyeOpenTex, gMalonChildEyeHalfTex, gMalonChildEyeClosedTex },
        { gTalonEyeOpenTex, gTalonEyeHalfTex, gTalonEyeClosedTex },
        { gIngoEyeOpenTex, gIngoEyeHalfTex, gIngoEyeClosedTex },
        { gEponaEyeOpenTex, gEponaEyeHalfTex, gEponaEyeClosedTex },
        { gChildEponaEyeOpenTex, gChildEponaEyeHalfTex, gChildEponaEyeCloseTex },
        { gZoraEyeOpenTex, gZoraEyeHalfTex, gZoraEyeClosedTex },
        { gKzEyeOpenTex, gKzEyeHalfTex, gKzEyeClosedTex },
        { gDampeEyeOpenTex, gDampeEyeHalfTex, gDampeEyeClosedTex },
        { gCuccoLadyEyeOpenTex, gCuccoLadyEyeHalfTex, gCuccoLadyEyeClosedTex },
        { gFishingOwnerEyeOpenTex, gFishingOwnerEyeHalfTex, gFishingOwnerEyeClosedTex },
        { gGerudoPurpleEyeOpenTex, gGerudoPurpleEyeHalfTex, gGerudoPurpleEyeClosedTex },
        { gGerudoWhiteEyeOpenTex, gGerudoWhiteEyeHalfTex, gGerudoWhiteEyeClosedTex },
        { gObjOwlEyeOpenTex, gObjOwlEyeHalfTex, gObjOwlEyeClosedTex },
        { gSheikEyeOpenTex, gSheikEyeHalfClosedTex, gSheikEyeShutTex },
    };
    for (const auto& blink : eyes) {
        if (blink.open == open) return tick == 1 ? blink.closed : blink.half;
    }
    return open;
}

const char* PartyMouth(PlayState* play, const Fighter& f) {
    if (play->msgCtx.talkActor == &f.actor && play->msgCtx.msgMode == MSGMODE_TEXT_DISPLAYING &&
        (play->gameplayFrames & 4) && Tesseract_ShowAgeGreetingParty(play)) {
        if (f.kit == &childZeldaKit) return gChildZelda1MouthOpenTex;
        if (ChildRuto(f)) return gRutoChildMouthOpenTex;
    }
    return f.kit->face;
}

void Equipment(PlayState* play, s32 limb, Gfx**, Vec3s*, void* ref, Gfx** gfx) {
    const auto& f = *static_cast<Fighter*>(ref);
    if (f.animation.curl >= 0.5f) return;
    const auto grip = f.animation.grip;
    if (f.kit == &childZeldaKit && (grip == TESS_HERO_COMBAT_BOW || grip == TESS_HERO_COMBAT_BOW_DRAW)) {
        if (limb == ZeldaLeftHand) {
            constexpr float bowScale = 22.0f;
            Matrix_Push();
            Matrix_Translate(185.0f, 0.0f, 0.0f, MTXMODE_APPLY);
            // Stand the diagonal get-item bow upright and seat the grip in the palm.
            Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
            Matrix_RotateY(M_PI / 4, MTXMODE_APPLY);
            Matrix_Translate(0.0f, -13.0f * bowScale, 0.0f, MTXMODE_APPLY);
            EquipmentMesh(play, gfx, gGiBowDL, bowScale);
            gSPSetGeometryMode((*gfx)++, G_FOG);
            Matrix_Pop();
        } else if (limb == ZeldaRightHand && grip == TESS_HERO_COMBAT_BOW_DRAW) {
            Matrix_Push();
            Matrix_Translate(165.0f, 0.0f, 0.0f, MTXMODE_APPLY);
            Matrix_RotateZ(M_PI / 2, MTXMODE_APPLY);
            DiagonalProp(play, gfx, gGiArrowSmallDL, 19.0f, { -22.0f, -22.0f, 22.0f });
            gSPSetGeometryMode((*gfx)++, G_FOG);
            Matrix_Pop();
        }
        return;
    }
    const auto mount = HandMounts(f);
    const bool main = limb == mount.mainHand;
    const bool shield = ShieldModel(f.animation.offModel);
    if (!main && limb != (shield ? mount.forearm : mount.offHand)) return;
    const u8 item = main ? f.animation.mainModel : f.animation.offModel;
    if (item == TESS_ITEM_NONE) return;

    const bool childRuto = ChildRuto(f);
    GraphicsContext* gfxCtx = play->state.gfxCtx;
    const u32 frame = play->state.frames;
    Matrix_Push();
    if (shield && !main) {
        // The rim follows the forearm and the shield face sits outside the wrist.
        Matrix_Translate(mount.shieldOffset, 0.0f, childRuto ? 160.0f : 210.0f, MTXMODE_APPLY);
        Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
    } else if (item == TESS_SCOUT_SPEAR) {
        // The shared spear already has a 405-unit grip offset in its own mesh.
        if (childRuto) {
            Matrix_Translate(mount.mainGrip, 0.0f, 35.0f, MTXMODE_APPLY);
            Matrix_Scale(0.74f, 0.74f, 0.74f, MTXMODE_APPLY);
            Matrix_Translate(-405.0f, 0.0f, 0.0f, MTXMODE_APPLY);
        } else {
            Matrix_Translate(mount.mainGrip - 405.0f, 0.0f, 45.0f, MTXMODE_APPLY);
        }
    } else if (item != TESS_DUNE_SCIMITAR) {
        Matrix_Translate(main ? mount.mainGrip : mount.offGrip, 0.0f, 0.0f, MTXMODE_APPLY);
    }
    switch (item) {
        case TESS_SCOUT_BLADE:
        case TESS_FIELD_SWORD:
        case TESS_PARRY_KNIFE:
            Matrix_RotateZ(main ? -M_PI / 2 : M_PI / 2, MTXMODE_APPLY);
            Tesseract_DrawScoutBlade(play, gfx, item == TESS_FIELD_SWORD ? 45.0f :
                                                item == TESS_PARRY_KNIFE ? 18.0f : 31.0f);
            break;
        case TESS_DUNE_SCIMITAR:
            // The stock Gerudo sword is a zero-offset child of the same hand fit.
            EquipmentMesh(play, gfx, gGerudoRedSkelLimbsLimb_00A360DL_0097D0, 1.0f);
            break;
        case TESS_SCOUT_SPEAR:
            if (Gfx* spear = Tesseract_ScoutSpear(play)) {
                gSPMatrix((*gfx)++, MATRIX_NEWMTX(gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
                gSPDisplayList((*gfx)++, spear);
            }
            break;
        case TESS_WATER_TETHER:
            DiagonalProp(play, gfx, gGiHookshotDL, childRuto ? 20.0f : 26.0f, { -13.0f, -12.0f, 13.0f });
            break;
        case TESS_CHANNELING_ROD:
            if (f.kit->id == TESS_RECRUIT_POE_COLLECTOR) {
                // The hand mesh already includes the shaft. Seat the crystal on its end cap.
                Matrix_Translate(0.0f, -4634.0f, -65.0f, MTXMODE_APPLY);
            } else {
                if (f.kit->id == TESS_RECRUIT_GRANNY) {
                    // Across the curled fingers of the original arm, clear of the mirrored sleeve.
                    Matrix_Translate(0.0f, 84.0f, -45.0f, MTXMODE_APPLY);
                    Matrix_RotateY(172.0f * M_PI / 180.0f, MTXMODE_APPLY);
                    Matrix_RotateX(M_PI / 2, MTXMODE_APPLY);
                    Matrix_Scale(0.5f, 0.5f, 0.5f, MTXMODE_APPLY);
                } else if (f.kit->id == TESS_RECRUIT_LAKESIDE_SCIENTIST) {
                    Matrix_Translate(0.0f, -80.0f, 75.0f, MTXMODE_APPLY);
                    Matrix_Scale(0.75f, 0.75f, 0.75f, MTXMODE_APPLY);
                }
                DiagonalProp(play, gfx, gGiStickDL, 34.0f, { -15.0f, -14.0f, 16.0f });
                Matrix_Translate(0.0f, -2000.0f, 0.0f, MTXMODE_APPLY);
            }
            Matrix_Scale(14.0f, 14.0f, 14.0f, MTXMODE_APPLY);
            GetItem_Draw(play, GID_NAYRUS_LOVE);
            break;
        case TESS_NEEDLE_SET:
            DiagonalProp(play, gfx, gGiArrowSmallDL, 8.0f, { -17.0f, -17.0f, 17.0f });
            break;
        case TESS_GUARD_HAMMER:
            DiagonalProp(play, gfx, gGiHammerDL, 52.0f, { -17.0f, -17.0f, 17.0f });
            break;
        case TESS_FORGE_GREATBLADE: {
            Gfx* scroll = Gfx_TwoTexScrollEx(gfxCtx, 0, frame, 0, 32, 32, 1, 0, 0, 32, 32, 1, 0, 0, 0);
            gSPSegment((*gfx)++, 0x08, (uintptr_t)scroll);
            DiagonalProp(play, gfx, gGiBiggoronSwordDL, 60.0f, { -22.0f, -22.0f, 22.0f });
            gSPSegment((*gfx)++, 0x08, (uintptr_t)PartyEye(play, f));
            break;
        }
        case TESS_SPIRIT_MIRROR: {
            Gfx* scroll = Gfx_TwoTexScrollEx(gfxCtx, 0, 0, (frame * 2) % 256, 64, 64, 1,
                                             0, frame % 128, 32, 32, 0, 2, 0, 1);
            gSPSegment((*gfx)++, 0x08, (uintptr_t)scroll);
            EquipmentMesh(play, gfx, gGiMirrorShieldDL, 32.0f);
            gSPSegment((*gfx)++, 0x08, (uintptr_t)PartyEye(play, f));
            break;
        }
        case TESS_TRAILKEEPER_SHIELD:
        case TESS_REED_BUCKLER:
            EquipmentMesh(play, gfx, gGiDekuShieldDL, item == TESS_REED_BUCKLER ? (childRuto ? 14.0f : 18.0f) : 30.0f);
            break;
        case TESS_KITE_SHIELD:
            EquipmentMesh(play, gfx, gGiHylianShieldDL, f.kit->id == TESS_RECRUIT_BIGGORON ? 39.0f : 30.0f);
            break;
        case TESS_PRISM_FOCUS:
            Matrix_Scale(17.0f, 17.0f, 17.0f, MTXMODE_APPLY);
            GetItem_Draw(play, GID_NAYRUS_LOVE);
            break;
        case TESS_STAR_LENS: {
            EquipmentMesh(play, gfx, gGiLensDL, 17.0f);
            Gfx_SetupDL_25Xlu(gfxCtx);
            Gfx*& xlu = gfxCtx->polyXlu.p;
            gSPMatrix(xlu++, MATRIX_NEWMTX(gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
            gSPDisplayList(xlu++, (Gfx*)gGiLensGlassDL);
            break;
        }
        case TESS_SMOKE_KIT:
            EquipmentMesh(play, gfx, gGiBombDL, 13.0f);
            break;
    }
    // Get-item meshes clear fog. Later limbs, including adult Ruto's opposite fin, need it for vertex alpha.
    if (f.kit->id == TESS_RECRUIT_SHEIK || f.kit->id == TESS_RECRUIT_CARPENTER_BOSS ||
        f.kit->id == TESS_RECRUIT_RESCUED_CARPENTER ||
        (item == TESS_CHANNELING_ROD &&
         (f.kit->id == TESS_RECRUIT_GRANNY || f.kit->id == TESS_RECRUIT_LAKESIDE_SCIENTIST)) ||
        (f.kit->id == TESS_RECRUIT_RUTO && !childRuto && item == TESS_REED_BUCKLER)) {
        gSPSetGeometryMode((*gfx)++, G_FOG);
    }
    Matrix_Pop();
}

void ZeldaLimbPose(const Fighter& f, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot) {
    // Stock Zelda hides the leg geometry beneath the dress.
    if (limb >= ZeldaLeftLeg && limb <= ZeldaRightFoot) *list = nullptr;
    const auto& visual = f.animation;
    if (visual.grip != TESS_HERO_COMBAT_BOW && visual.grip != TESS_HERO_COMBAT_BOW_DRAW) {
        const float stride = visual.strideAmount * std::sin(visual.stridePhase * (2.0f * static_cast<float>(M_PI)));
        if (limb == ZeldaRoot) pos->y += 115.0f * std::fabs(stride);
        if (limb == ZeldaUpperDress) rot->z += static_cast<s16>(600.0f * stride);
        return;
    }
    if (limb < ZeldaTorso || limb > ZeldaHead) return;

    // The fitted pose keeps the bow hand and nocking hand on the same line.
    constexpr Vec3s aim[] = {
        { 6300, 0, 16384 },         // Torso
        { 28962, -10059, 20923 },   // Left upper arm
        { 0, 0, 5259 },             // Left forearm
        { 0, -442, -2728 },         // Left hand
        { 32122, -9703, 17189 },    // Right upper arm
        { 31497, 13696, 31934 },    // Right forearm
        { -32768, -14085, 32434 },  // Right hand
        { 10084, 0, 0 },            // Head
    };
    Vec3s target = aim[limb - ZeldaTorso];
    float weight;
    if (f.windup && f.poseWindup) {
        weight = 1.0f - static_cast<float>(f.windup - 1) / f.poseWindup;
    } else {
        const int age = std::max(0, visual.releaseAge - 1);
        weight = 1.0f - static_cast<float>(std::max(0, age - 1)) / (ZeldaBowRecoveryTicks - 1);
        if (limb == ZeldaRightForearm) target.y -= 2200 * std::max(0, 2 - age);
    }
    const auto blend = [weight](s16 start, s16 end) {
        const int delta = static_cast<int>(static_cast<s16>(end - start) * weight);
        return static_cast<s16>(start + delta);
    };
    *rot = { blend(rot->x, target.x), blend(rot->y, target.y), blend(rot->z, target.z) };
}

s32 TravelLimb(PlayState*, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot, void* ref, Gfx**) {
    const auto& f = *static_cast<Fighter*>(ref);
    if (f.kit == &childZeldaKit) {
        ZeldaLimbPose(f, limb, list, pos, rot);
        return false;
    }
    const bool ruto = f.kit->id == TESS_RECRUIT_RUTO;
    const bool childRuto = ChildRuto(f);
    if (ruto && f.animation.mainModel == TESS_SCOUT_SPEAR) {
        const float thrust = f.animation.releaseClip && f.animation.releaseSpear
                                 ? std::max(0.0f, (7.0f - f.animation.releaseAge) / 6.0f)
                                 : f.windup && f.poseWindup
                                       ? -0.35f * (1.0f - static_cast<float>(f.windup - 1) / f.poseWindup) : 0.0f;
        // Ruto's idle hand points the shaft forward. Extend the upper arm at contact and level the wrist.
        if (limb == (childRuto ? ChildRutoRightUpperArm : 16)) {
            rot->z -= static_cast<s16>(0x1000 * thrust);
            rot->y -= static_cast<s16>(0x0A00 * std::max(0.0f, thrust));
        } else if (limb == (childRuto ? ChildRutoRightHand : 20)) {
            rot->z += static_cast<s16>(0x1500 * thrust);
        }
    }
    // Child Ruto already walks on her own rig's authored leg joints.
    if (childRuto) return false;
    if (f.kit->id == TESS_RECRUIT_IMPA) {
        if (limb == 1 && f.evade) pos->y += 180.0f * f.evade / 7.0f;
        return false;
    }
    if (!ruto) return false;
    const float stride = f.animation.strideAmount;
    const float phase = f.animation.stridePhase * (2.0f * static_cast<float>(M_PI));
    if (limb == 1) pos->y += 80.0f * stride * std::fabs(std::sin(phase));
    if (stride <= 0.0f || !ResourceMgr_OTRSigCheck(reinterpret_cast<char*>(*list))) return false;
    const char* mesh = reinterpret_cast<const char*>(*list);
    const float swing = stride * std::sin(phase);
    if (!std::strcmp(mesh, gAdultRutoLeftThighDL)) {
        rot->z += static_cast<s16>(2400.0f * swing);
    } else if (!std::strcmp(mesh, gAdultRutoRightThighDL)) {
        rot->z -= static_cast<s16>(2400.0f * swing);
    } else if (!std::strcmp(mesh, gAdultRutoLeftLegDL)) {
        rot->z -= static_cast<s16>(1700.0f * std::max(0.0f, swing));
    } else if (!std::strcmp(mesh, gAdultRutoRightLegDL)) {
        rot->z -= static_cast<s16>(1700.0f * std::max(0.0f, -swing));
    }
    return false;
}

const char* RecruitHead(u8 id) {
    switch (id) {
        case TESS_RECRUIT_FADO: return gFaDL;
        case TESS_RECRUIT_KNOW_IT_ALL_BROTHER: return gKm1DL;
        case TESS_RECRUIT_SKULLTULA_FAMILY: return D_80B0A050;
        default: return nullptr;
    }
}

struct RecruitDraw {
    Fighter& fighter;
    s32 wardrobeLimb;
    MtxF wardrobeMatrix{};
    bool wardrobeMatrixReady = false;
    bool seatedLegs = false;
};

constexpr s32 MalonChildLeftThigh = 2;
constexpr s32 MalonChildRightThigh = 5;
constexpr s32 MalonChildChest = 8;
constexpr s32 MalonChildLeftShoulder = 9;
constexpr s32 MalonChildLeftForearm = 10;
constexpr s32 MalonChildRightShoulder = 12;
constexpr s32 MalonChildRightForearm = 13;
constexpr s32 MalonChildRightHand = 14;
constexpr s32 MalonChildSkirt = 16;

// Neither age has a walk clip. The adult has an extra lower-body control before the thighs,
// but both controls point local X down and both boots can use the same distance-driven step.
void PoseMalonStride(Fighter& f, float distance) {
    if (f.kit->id != TESS_RECRUIT_MALON || f.skel.limbCount != MALON_ADULT_LIMB_MAX) return;
    auto& animation = f.animation;
    if (f.windup || animation.releaseClip || f.guarding) {
        animation.groundStepWeight = 0.0f;
        return;
    }
    const bool child = f.kit->skeleton == gMalonChildSkel;
    constexpr GroundedRecruitRig Child{ 700, 700, 250, 203, 24, 20 };
    constexpr GroundedRecruitRig Adult{ 1400, 1204, 500, 356, 32, 35 };
    const auto& rig = child ? Child : Adult;
    animation.groundStepPhase = std::fmod(animation.groundStepPhase + distance / rig.stepDistance, 1.0f);
    float& weight = animation.groundStepWeight;
    weight += std::clamp(std::min(distance / 2.5f, 1.0f) - weight, -0.40f, 0.50f);
    if (weight <= 0.0f) return;

    auto* joints = f.skel.jointTable;
    const float turn = animation.groundStepPhase * (2.0f * static_cast<float>(M_PI));
    const float rise = std::sin(turn);
    const float span = rig.stepDistance / (4.0f * f.kit->scale);
    const float reach = rig.thigh + rig.shin - rig.kneeRoom;
    const float down = std::sqrt(reach * reach - span * span) + (child ? 55.0f : 82.0f) * rise * rise;
    float lowest = 0.0f;
    for (int leg = 0; leg < 2; ++leg) {
        const float cycle = std::fmod(animation.groundStepPhase + 0.5f * leg, 1.0f);
        const float swing = std::max(0.0f, 2.0f * cycle - 1.0f);
        const float travel = cycle < 0.5f ? 1.0f - 4.0f * cycle : 2.0f * GroundedEase(swing) - 1.0f;
        auto* hip = &joints[(child ? MalonChildLeftThigh : MALON_ADULT_LEFT_THIGH_LIMB) + 3 * leg];
        Vec3s step[3]{};
        step[2].y = leg ? 1150 : -1150;
        PoseGroundedRecruitLeg(step, rig.thigh, rig.shin, down - span * swing * (1.0f - swing), span * travel);
        SkelAnime_InterpFrameTable(3, hip, hip, step, weight);

        // Measure the sole after blending. The adult heel belongs to the shin display list.
        MtxF thigh, shin, boot, local;
        SkinMatrix_SetRotateZYX(&thigh, hip[0].x, hip[0].y, hip[0].z);
        SkinMatrix_SetTranslateRotateZYX(&local, hip[1].x, hip[1].y, hip[1].z, rig.thigh, 0, 0);
        SkinMatrix_MtxFMtxFMult(&thigh, &local, &shin);
        SkinMatrix_SetTranslateRotateZYX(&local, hip[2].x, hip[2].y, hip[2].z, rig.shin, 0, 0);
        SkinMatrix_MtxFMtxFMult(&shin, &local, &boot);
        const auto sole = [](const MtxF& m, float x, float y, float halfWidth) {
            return m.xw + m.xx * x + m.xy * y + std::fabs(m.xz) * halfWidth;
        };
        const float heel = child ? sole(boot, -337, rig.ankle, 143) : sole(shin, 1584, 353, 271);
        const float toe = child ? sole(boot, 623, 191, 268) : sole(boot, 805, rig.ankle, 225);
        lowest = std::max(lowest, std::max(heel, toe));
    }
    joints[0].x = static_cast<s16>(joints[0].x * (1.0f - weight));
    joints[0].y = static_cast<s16>(std::lround(rig.hip + lowest));
    const float swing = std::cos(turn);
    // Untwist the standing skirt while the knees pass underneath, then ease back to its idle tilt.
    auto& dress = joints[child ? MalonChildSkirt : MALON_ADULT_DRESS_LIMB];
    Vec3s hem{ 0, 0, static_cast<s16>((child ? -325.0f : -570.0f) + 155.0f * swing) };
    SkelAnime_InterpFrameTable(1, &dress, &dress, &hem, weight);
    const int left = child ? MalonChildLeftShoulder : MALON_ADULT_LEFT_SHOULDER_LIMB;
    const int right = child ? MalonChildRightShoulder : MALON_ADULT_RIGHT_SHOULDER_LIMB;
    joints[left].z += static_cast<s16>(2600.0f * weight * swing);
    joints[right].z -= static_cast<s16>(1700.0f * weight * swing);
}

void PoseMalonLimb(const Fighter& f, s32 limb, Gfx** list, Vec3f& position, Vec3s& rotation) {
    const bool child = f.kit->skeleton == gMalonChildSkel;
    if (child && (limb == MalonChildLeftThigh || limb == MalonChildRightThigh)) {
        // Like the stock child actor, keep the thigh meshes covered by the skirt.
        *list = nullptr;
        // Center the hidden knees under the wider part of the skirt during the passing step.
        position.y += 196.0f * f.animation.groundStepWeight;
    }
    const auto& animation = f.animation;
    const u8 action = animation.releaseClip ? animation.releaseAction : f.action;
    if (action != TESS_ACTION_RED_POTION && action != TESS_ACTION_REVIVE &&
        (f.windup || animation.releaseClip)) {
        float stroke;
        if (animation.releaseClip) {
            const float recovery = std::clamp((animation.releaseAge - 1) / 6.0f, 0.0f, 1.0f);
            stroke = 1.0f - recovery * recovery * (3.0f - 2.0f * recovery);
        } else {
            const float progress = 1.0f - static_cast<float>(f.windup) / std::max(f.poseWindup, f.windup);
            // Draw the hand back, then drive it forward as the contact tick approaches.
            constexpr float PullbackEnd = 0.55f;
            stroke = progress < PullbackEnd ? -progress / PullbackEnd
                                            : 2.0f * (progress - PullbackEnd) / (1.0f - PullbackEnd) - 1.0f;
        }
        const float extension = std::max(0.0f, stroke);
        if (limb == (child ? MalonChildChest : MALON_ADULT_CHEST_AND_NECK_LIMB)) {
            rotation.x += static_cast<s16>(2600.0f * stroke);
            rotation.z += static_cast<s16>(600.0f * extension);
        } else if (limb == (child ? MalonChildRightShoulder : MALON_ADULT_RIGHT_SHOULDER_LIMB)) {
            rotation.z -= static_cast<s16>(9000.0f * stroke);
        } else if (limb == (child ? MalonChildRightForearm : MALON_ADULT_RIGHT_ARM_LIMB)) {
            rotation.z -= static_cast<s16>(1900.0f * std::fabs(stroke));
        } else if (limb == (child ? MalonChildRightHand : MALON_ADULT_RIGHT_HAND_LIMB)) {
            rotation.z += static_cast<s16>((child ? 13900.0f : 11300.0f) * stroke);
        } else if (limb == (child ? MalonChildLeftForearm : MALON_ADULT_LEFT_ARM_LIMB)) {
            rotation.z += static_cast<s16>(2700.0f * extension);
        }
    }
}

void PoseHyruleGuardLimb(const Fighter& f, s32 limb, Vec3s& rotation) {
    if (limb < 9 || f.pose != f.kit->strike || f.actionStagger) return;
    const auto& animation = f.animation;
    const u8 action = animation.releaseClip ? animation.releaseAction : f.action;
    if (action == TESS_ACTION_RED_POTION || action == TESS_ACTION_REVIVE) return;

    // Keep the gatekeeper's footwork. Set the shaft diagonally for cover, then
    // drive the right shoulder forward only for attacks that actually thrust.
    const auto ease = [](float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    };
    float weight;
    float reach = 0.0f;
    if (f.windup) {
        const float remaining = static_cast<float>(f.windup) / std::max(f.poseWindup, f.windup);
        weight = ease(2.0f * (1.0f - remaining));
        if (!IsGuardTechnique(f)) reach = ease(1.0f - 3.0f * remaining);
    } else if (animation.releaseClip) {
        // SamplePose draws ages 1 through 6. Hold through the next collision update.
        weight = ease((6 - animation.releaseAge) / 4.0f);
        reach = 1.0f;
    } else {
        weight = ease(f.guarding / 4.0f);
    }

    // gEnHeishiSpearDL includes the hand. Its tip is (405, -4479, -21)
    // on limb 15. These local angles put it 67 units forward at release.
    const auto pose = [&](Vec3s brace, Vec3s thrust) {
        const auto aim = [&](s16 base, s16 ready, s16 point) {
            const s16 target = static_cast<s16>(BINANG_LERPIMP(ready, point, reach));
            return static_cast<s16>(BINANG_LERPIMP(base, target, weight));
        };
        rotation.x = aim(rotation.x, brace.x, thrust.x);
        rotation.y = aim(rotation.y, brace.y, thrust.y);
        rotation.z = aim(rotation.z, brace.z, thrust.z);
    };
    switch (limb) {
        case 9: pose({ 15300, 100, 16500 }, { 21200, -2600, 16300 }); break; // Chest
        case 10: pose({ 1100, -4900, 28800 }, { 700, -5900, -29500 }); break; // Free arm
        case 11: pose({ 0, 4600, -22000 }, { 0, 5800, -14300 }); break;
        case 13: pose({ -2300, 6100, 30600 }, { -5300, 7400, 21700 }); break; // Spear arm
        case 14: pose({ 600, -1900, -18800 }, { 200, -4800, -1600 }); break;
        case 15: pose({ 2800, -3800, 10900 }, { 3700, -200, 9200 }); break;
        case 16: pose({ 1000, 0, 1200 }, { -4600, -1100, -1100 }); break; // Head
    }
}

struct RecruitArmPose {
    s32 limb;
    Vec3s ready;
    Vec3s contact;
};

// Joint-local keys fitted to each stock rig. The archer keeps her bow hand fixed at release.
constexpr RecruitArmPose ArcheryArmPose[] = {
    { GE1_LIMB_L_UPPER_ARM, { 1513, -1980, 18485 }, { 1513, -1980, 18485 } },
    { GE1_LIMB_L_FOREARM, { 0, 0, -6557 }, { 0, 0, -6557 } },
    { GE1_LIMB_L_HAND, { -1639, -1877, -11925 }, { -1639, -1877, -11925 } },
    { GE1_LIMB_R_UPPER_ARM, { 10730, -8685, 2276 }, { 15594, -4400, -5998 } },
    { GE1_LIMB_R_FOREARM, { 0, 0, 14313 }, { 0, 0, 21091 } },
    { GE1_LIMB_R_HAND, { -12409, 8082, -6299 }, { 4939, 14132, -2174 } },
};

constexpr RecruitArmPose TrainingArmPose[] = {
    { GE1_LIMB_L_UPPER_ARM, { 7990, -6968, 29693 }, { 8070, -5418, 26444 } },
    { GE1_LIMB_L_FOREARM, { 0, 0, -16200 }, { 0, 0, -14974 } },
    { GE1_LIMB_L_HAND, { 25409, -2058, 8509 }, { 23486, -1717, 6445 } },
    { GE1_LIMB_R_UPPER_ARM, { -7013, 12829, 32250 }, { -14685, 3689, 21014 } },
    { GE1_LIMB_R_FOREARM, { 0, 0, -20044 }, { 0, 0, -7527 } },
    { GE1_LIMB_R_HAND, { 19996, -2431, 13011 }, { 1862, -13175, 13729 } },
};

constexpr RecruitArmPose GerudoGuardArmPose[] = {
    { 7, { 552, 9234, -20352 }, { -5393, 3830, 24273 } }, // Right upper arm
    { 8, { 0, 0, -19669 }, { 0, 0, -7108 } },
    { 9, { 6435, 1026, -934 }, { -1584, -6251, 15386 } }, // Wrist parent of the hand and glaive
    { 12, { 6313, -7395, 32164 }, { 6977, -4666, 24073 } }, // Left upper arm
    { 13, { 0, 0, -15517 }, { 0, 0, -8842 } },
    { 14, { 28187, -5150, 6666 }, { 31440, -2299, 2643 } },
};

constexpr RecruitArmPose IngoArmPose[] = {
    { INGO_RIGHT_SHOULDER_LIMB, { -423, 6892, -20525 }, { -9742, 1922, 23472 } },
    { INGO_RIGHT_ARM_LIMB, { 0, 0, -18975 }, { 0, 0, -1516 } },
    { INGO_RIGHT_HAND_LIMB, { 4415, 1268, -1526 }, { 4895, -8245, 7791 } },
    { INGO_LEFT_SHOULDER_LIMB, { 8122, -7771, 32152 }, { 8389, -4498, 26885 } },
    { INGO_LEFT_ARM_LIMB, { 0, 0, -17516 }, { 0, 0, -13584 } },
    { INGO_LEFT_HAND_LIMB, { 23652, -3382, 7068 }, { 26399, -2434, 7570 } },
};

constexpr RecruitArmPose TalonArmPose[] = {
    { 9, { 3967, -7492, 30211 }, { 8449, -1275, 22207 } }, // Left shoulder
    { 10, { 0, 0, -16606 }, { 0, 0, -1458 } },
    { 11, { -8198, -8593, -2870 }, { -3827, -7801, -11315 } },
    { 12, { -3967, 7492, 30211 }, { -8449, 1275, 22207 } }, // Right shoulder
    { 13, { 0, 0, -16606 }, { 0, 0, -1458 } },
    { 14, { 8198, 8593, -2870 }, { 3827, 7801, -11315 } },
};

template <size_t N>
void BlendRecruitArm(const RecruitArmPose (&poses)[N], s32 limb, float weight, float reach, Vec3s& rotation) {
    for (const auto& pose : poses) {
        if (pose.limb != limb) continue;
        const auto blend = [&](s16 base, s16 ready, s16 contact) {
            const auto target = static_cast<s16>(BINANG_LERPIMP(ready, contact, reach));
            return static_cast<s16>(BINANG_LERPIMP(base, target, weight));
        };
        rotation.x = blend(rotation.x, pose.ready.x, pose.contact.x);
        rotation.y = blend(rotation.y, pose.ready.y, pose.contact.y);
        rotation.z = blend(rotation.z, pose.ready.z, pose.contact.z);
        return;
    }
}

void PoseRanchAndGerudoLimb(const Fighter& f, s32 limb, Vec3f& position, Vec3s& rotation) {
    const u8 id = f.kit->id;
    const bool archer = id == TESS_RECRUIT_ARCHERY_ATTENDANT;
    const bool trainer = id == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT;
    const bool ingo = id == TESS_RECRUIT_INGO;
    if (!archer && !trainer && !ingo && id != TESS_RECRUIT_GERUDO_GUARD && id != TESS_RECRUIT_TALON) return;

    const auto& animation = f.animation;
    const u8 action = animation.releaseClip ? animation.releaseAction : f.action;
    const bool armAction = action != TESS_ACTION_RED_POTION && action != TESS_ACTION_REVIVE;
    if ((archer || trainer || ingo) && animation.strideAmount > 0.0f &&
        !(armAction && (f.windup || animation.releaseClip)) && !f.guarding) {
        // Ingo and the white Gerudo have a standing pose without a usable walk cycle.
        // Both stock rigs use the same callback order for the hips, thighs, and shins.
        const float step = animation.strideAmount *
                           std::sin(animation.stridePhase * (2.0f * static_cast<float>(M_PI)));
        if (limb == 1) position.y += 95.0f * std::fabs(step);
        // Ingo's thigh joints turn fore-aft around Y. The white Gerudo thighs use Z.
        s16& swingAxis = ingo ? rotation.y : rotation.z;
        if (limb == GE1_LIMB_L_THIGH || limb == GE1_LIMB_R_THIGH) {
            swingAxis += static_cast<s16>((limb == GE1_LIMB_L_THIGH ? 3900.0f : -3900.0f) * step);
        } else if (limb == GE1_LIMB_L_LOWER_LEG || limb == GE1_LIMB_R_LOWER_LEG) {
            const float swing = limb == GE1_LIMB_L_LOWER_LEG ? -step : step;
            swingAxis += static_cast<s16>((ingo ? 1400.0f : -2100.0f) * std::max(0.0f, swing));
        }
        const s32 freeShoulder = ingo ? static_cast<s32>(INGO_LEFT_SHOULDER_LIMB)
                                     : archer ? GE1_LIMB_R_UPPER_ARM : GE1_LIMB_L_UPPER_ARM;
        if (limb == freeShoulder) rotation.z += static_cast<s16>(1200.0f * step);
    }

    const float carry = archer ? 0.38f : trainer ? 0.4f : 0.0f;
    float weight = carry;
    float reach = 0.0f;
    if (armAction && animation.releaseClip) {
        const float recovery = std::clamp((animation.releaseAge - 1) / 6.0f, 0.0f, 1.0f);
        const float fade = recovery * recovery * (3.0f - 2.0f * recovery);
        weight = std::lerp(1.0f, f.guarding ? 1.0f : carry, fade);
        reach = 1.0f - fade;
    } else if (armAction && f.windup) {
        const float prep = 1.0f - static_cast<float>(f.windup) / std::max(f.poseWindup, f.windup);
        weight = std::lerp(carry, 1.0f, std::min(1.0f, prep * 1.65f));
        if (!archer) reach = std::max(0.0f, (prep - 0.65f) / 0.35f);
    } else if (f.guarding && !f.actionStagger) {
        weight = 1.0f;
    }
    if (weight <= 0.0f) return;

    switch (id) {
        case TESS_RECRUIT_ARCHERY_ATTENDANT: BlendRecruitArm(ArcheryArmPose, limb, weight, reach, rotation); break;
        case TESS_RECRUIT_TRAINING_GROUND_ATTENDANT:
            BlendRecruitArm(TrainingArmPose, limb, weight, reach, rotation);
            break;
        case TESS_RECRUIT_GERUDO_GUARD: BlendRecruitArm(GerudoGuardArmPose, limb, weight, reach, rotation); break;
        case TESS_RECRUIT_INGO: BlendRecruitArm(IngoArmPose, limb, weight, reach, rotation); break;
        case TESS_RECRUIT_TALON: BlendRecruitArm(TalonArmPose, limb, weight, reach, rotation); break;
    }
}

s32 RecruitLimb(PlayState* play, s32 limb, Gfx** list, Vec3f* position, Vec3s* rotation, void* ref, Gfx** gfx) {
    const auto& draw = *static_cast<RecruitDraw*>(ref);
    const auto& f = draw.fighter;
    const u8 id = f.kit->id;
    if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST && limb == 1 && draw.seatedLegs) *list = nullptr;
    if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST && limb >= 6 && limb <= 8 &&
        f.animation.mainModel == TESS_CHANNELING_ROD && HandMounts(f).mainHand == 8) {
        // Keep the rod outside the coat during the transition from hands behind the back to a ward.
        const auto pose = SeatedReleasePose(f);
        if (limb == 6) {
            *rotation = { 728, 6900, static_cast<s16>(26000 - 4500 * pose.prepare - 6900 * pose.reach) };
        } else if (limb == 7) {
            *rotation = { 11463, -4900, static_cast<s16>(-12329 - 3400 * pose.prepare + 6200 * pose.reach) };
        } else {
            *rotation = { -3000, 8000, 2000 };
        }
    }
    if (id == TESS_RECRUIT_HYRULE_GUARD) PoseHyruleGuardLimb(f, limb, *rotation);
    if (id == TESS_RECRUIT_KING_ZORA) PoseKingZoraBrace(f, limb, *position, *rotation);
    if (id == TESS_RECRUIT_MALON) PoseMalonLimb(f, limb, list, *position, *rotation);
    PoseRanchAndGerudoLimb(f, limb, *position, *rotation);
    if (id == TESS_RECRUIT_POE_COLLECTOR && limb == 1) {
        // Preserve the matrix slot for the figure's children after removing the shop.
        *list = nullptr;
    }
    if (id == TESS_RECRUIT_GRANNY && limb == 2) {
        // The cat belongs to the shop pose.
        *list = nullptr;
    }
    if (id == TESS_RECRUIT_GRANNY && limb == 4 && f.skel.limbCount == 6 && *list) {
        // The counter model has just one arm. Reflect it across the torso before the normal arm draw.
        const bool mirrored = R_PAUSE_MENU_MODE <= 1 && CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0);
        const float step = f.animation.strideAmount * std::sin(f.animation.stridePhase * 2.0f * static_cast<float>(M_PI));
        Vec3s support{ 0, 0, static_cast<s16>(8800 + 1700 * step) };
        FitSeatedArm(support, { 800, -3600, 4300 }, { 800, -5000, 2200 }, SeatedReleasePose(f));
        Matrix_Push();
        Matrix_Scale(1.0f, 1.0f, -1.0f, MTXMODE_APPLY);
        Matrix_TranslateRotateZYX(position, &support);
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPExtraGeometryMode((*gfx)++, G_EX_INVERT_CULLING, mirrored ? 0 : G_EX_INVERT_CULLING);
        gSPDisplayList((*gfx)++, *list);
        gSPExtraGeometryMode((*gfx)++, G_EX_INVERT_CULLING, mirrored ? G_EX_INVERT_CULLING : 0);
        Matrix_Pop();
    }
    if ((id == TESS_RECRUIT_WANDERING_POE && limb == 18) || (limb == 15 && RecruitHead(id)) ||
        (id == TESS_RECRUIT_GERUDO_GUARD && limb == 11 && f.animation.mainModel == TESS_SCOUT_SPEAR)) {
        *list = nullptr;
    }
    return false;
}

void RecruitEquipment(PlayState* play, s32 limb, Gfx** list, Vec3s* rotation, void* ref, Gfx** gfx) {
    auto& draw = *static_cast<RecruitDraw*>(ref);
    const auto& f = draw.fighter;
    if (limb == draw.wardrobeLimb) {
        Matrix_Get(&draw.wardrobeMatrix);
        draw.wardrobeMatrixReady = true;
    }
    const u8 id = f.kit->id;
    if (const char* head = limb == 15 ? RecruitHead(id) : nullptr) {
        if (id == TESS_RECRUIT_FADO) gSPSegment((*gfx)++, 0x0A, (uintptr_t)gFaEyeOpenTex);
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, (Gfx*)head);
        if (id == TESS_RECRUIT_SKULLTULA_FAMILY) gSPDisplayList((*gfx)++, (Gfx*)D_80B0A3C0);
    }
    // These props are aligned to their stock rigs by their original actor draw callbacks.
    if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST && limb == 1 && draw.seatedLegs) {
        // Local +X runs down the coat. Keep the original hem above the borrowed boots.
        Matrix_Push();
        Matrix_Scale(0.53f, 1.0f, 1.0f, MTXMODE_APPLY);
        EquipmentMesh(play, gfx, object_mk_DL_004DB0, 1.0f);
        Matrix_Pop();
    } else if (id == TESS_RECRUIT_DAMPE && limb == 14) {
        const bool lantern = (f.animation.releaseClip && f.animation.releaseLantern) ||
                             (!f.windup && !f.animation.releaseClip && f.animation.offModel == TESS_GRAVE_LANTERN) ||
                             (f.windup && DampeLanternWindup(f));
        if (lantern) {
            gDPPipeSync((*gfx)++);
            gDPSetEnvColor((*gfx)++, 255, 210, 125, 128);
            gSPDisplayList((*gfx)++, (Gfx*)gDampeLanternDL);
        } else {
            gSPDisplayList((*gfx)++, (Gfx*)gDampeShovelDL);
        }
    } else if (id == TESS_RECRUIT_RESCUED_CARPENTER && limb == 15 && f.skel.limbCount == 17 && *list) {
        // EnDaiku draws the crown separately after the head. Use the blue carpenter's hair.
        gSPDisplayList((*gfx)++, (Gfx*)object_daiku_DL_005AC0);
    } else if (id == TESS_RECRUIT_FISHING_POND_OWNER && limb == 8) {
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, (Gfx*)gFishingOwnerHatDL);
    } else if (id == TESS_RECRUIT_INGO && limb == 15) {
        auto* spear = f.animation.mainModel == TESS_SCOUT_SPEAR ? Tesseract_ScoutSpear(play) : nullptr;
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, spear ? spear : (Gfx*)gIngoChildEraPitchForkDL);
    } else if (id == TESS_RECRUIT_WANDERING_POE && limb == 18) {
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, (Gfx*)gPoeLanternDL);
    }
    if (limb == GE1_LIMB_HEAD &&
        (id == TESS_RECRUIT_ARCHERY_ATTENDANT || id == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT)) {
        const char* hair = id == TESS_RECRUIT_ARCHERY_ATTENDANT ? gGerudoWhiteHairstyleBobDL :
                                                                gGerudoWhiteHairstyleStraightFringeDL;
        gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
        gSPDisplayList((*gfx)++, (Gfx*)hair);
    }
    Matrix_Push();
    const bool childMalon = f.kit->skeleton == gMalonChildSkel;
    if (id == TESS_RECRUIT_MALON && limb == (childMalon ? MalonChildRightHand : MALON_ADULT_RIGHT_HAND_LIMB)) {
        if (f.animation.mainModel == TESS_SCOUT_SPEAR) {
            if (Gfx* spear = Tesseract_ScoutSpear(play)) {
                if (childMalon) {
                    // Bring the shaft (local X=405) into the smaller palm.
                    Matrix_Translate(-36.0f, -70.0f, -20.0f, MTXMODE_APPLY);
                    Matrix_Scale(0.74f, 0.74f, 0.74f, MTXMODE_APPLY);
                }
                gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
                gSPDisplayList((*gfx)++, spear);
            }
        } else {
            const float scale = f.animation.mainModel == TESS_RANCH_CROOK ? 39.0f : 33.0f;
            if (childMalon) Matrix_Translate(264.0f, -70.0f, -20.0f, MTXMODE_APPLY);
            DiagonalProp(play, gfx, gGiStickDL, scale * (childMalon ? 0.78f : 1.0f), { -15.0f, -14.0f, 16.0f });
        }
    } else if (id == TESS_RECRUIT_MALON && f.animation.offModel == TESS_REED_BUCKLER &&
               limb == (childMalon ? MalonChildLeftForearm : MALON_ADULT_LEFT_ARM_LIMB)) {
        Matrix_Translate(childMalon ? 145.0f : 180.0f, 0.0f, childMalon ? 105.0f : 140.0f, MTXMODE_APPLY);
        Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
        EquipmentMesh(play, gfx, gGiDekuShieldDL, childMalon ? 10.5f : 14.0f);
        // The buckler clears fog. Both Malon rigs need it for the hand and opposite sleeve.
        gSPSetGeometryMode((*gfx)++, G_FOG);
    } else if (id == TESS_RECRUIT_ARCHERY_ATTENDANT && limb == GE1_LIMB_L_HAND) {
        // Cant the bow 20 degrees around the arrow axis so the limbs separate in the rear view.
        Matrix_Translate(230.0f, -95.0f, 0.0f, MTXMODE_APPLY);
        Matrix_Push();
        Matrix_RotateY(-M_PI / 4 + M_PI / 9, MTXMODE_APPLY);
        EquipmentMesh(play, gfx, gGiBowDL, 14.0f);
        Matrix_Pop();
        if (f.windup && f.action != TESS_ACTION_RED_POTION && f.action != TESS_ACTION_REVIVE) {
            const float pull = 1.0f - static_cast<float>(f.windup) / std::max(f.poseWindup, f.windup);
            Matrix_Translate(0.0f, -260.0f - 1020.0f * pull, 0.0f, MTXMODE_APPLY);
            Matrix_RotateX(M_PI, MTXMODE_APPLY);
            DiagonalProp(play, gfx, gGiArrowSmallDL, 19.0f, { -22.0f, -22.0f, 22.0f });
        }
        // Get-item props clear fog. The remaining Gerudo limbs expect it for vertex alpha.
        gSPSetGeometryMode((*gfx)++, G_FOG);
    } else if (id == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT && limb == GE1_LIMB_R_HAND) {
        Matrix_RotateZ(-M_PI / 2, MTXMODE_APPLY);
        Tesseract_DrawScoutBlade(play, gfx, f.animation.mainModel == TESS_SCOUT_BLADE ? 39.0f : 31.0f);
        gSPSetGeometryMode((*gfx)++, G_FOG);
    } else if (id == TESS_RECRUIT_GERUDO_GUARD && limb == 11 && f.animation.mainModel == TESS_SCOUT_SPEAR) {
        if (Gfx* spear = Tesseract_ScoutSpear(play)) {
            gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
            gSPDisplayList((*gfx)++, spear);
        } else {
            gSPMatrix((*gfx)++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
            gSPDisplayList((*gfx)++, (Gfx*)gGerudoPurpleGlaiveDL);
        }
    }
    Matrix_Pop();
    if (f.animation.mainModel == TESS_CHANNELING_ROD && !*list) return;
    Equipment(play, limb, list, rotation, &draw.fighter, gfx);
}

s32 SeatedLegLimb(PlayState*, s32 limb, Gfx** list, Vec3f*, Vec3s*, void*, Gfx**) {
    if (limb == 8) {
        // The carpenter's chest is welded to the pelvis through its display-list matrices.
        // Compress its upper part into a waist while keeping the pelvis vertices at the original seam.
        Matrix_Scale(0.29f, 0.73f, 0.74f, MTXMODE_APPLY);
    } else if (limb > 8) {
        *list = nullptr;
    }
    return false;
}

void DrawSeatedLegs(PlayState* play, const Fighter& f) {
    const u8 id = f.kit->id;
    const auto& legs = f.auxiliarySkel;
    const auto scale = SeatedLegScale(id);
    Gfx*& opa = play->state.gfxCtx->polyOpa.p;
    Matrix_Push();
    Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
    if (id == TESS_RECRUIT_GRANNY) {
        gDPSetEnvColor(opa++, 118, 73, 106, 255);
    } else if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST) {
        gDPSetEnvColor(opa++, 103, 94, 121, 255);
    } else if (id == TESS_RECRUIT_HAPPY_MASK_SALESMAN) {
        gDPSetEnvColor(opa++, 119, 74, 137, 255);
    } else {
        gDPSetEnvColor(opa++, 86, 128, 110, 255);
    }
    opa = SkelAnime_DrawFlex(play, legs.skeleton, legs.jointTable, legs.dListCount, SeatedLegLimb, nullptr, nullptr,
                            opa);
    Matrix_Pop();
    if (id == TESS_RECRUIT_FISHING_POND_OWNER || id == TESS_RECRUIT_HAPPY_MASK_SALESMAN) {
        Gfx_SetupDL_25Opa(play->state.gfxCtx);
    } else {
        Gfx_SetupDL_37Opa(play->state.gfxCtx);
    }
}

s32 DrawEponaEye(Actor* actor, PlayState* play, s32 limb, Skin*) {
    if (limb == 13) {
        const auto& f = *reinterpret_cast<const Fighter*>(actor);
        Gfx*& opa = play->state.gfxCtx->polyOpa.p;
        // Skinned limbs reuse segment 8 before the stock horse head is drawn.
        gSPSegment(opa++, 0x08, (uintptr_t)PartyEye(play, f));
    }
    return true;
}

void DrawRecruit(Actor* actor, PlayState* play, Fighter& f) {
    GraphicsContext* gfx = play->state.gfxCtx;
    const u8 id = f.kit->id;
    const bool king = id == TESS_RECRUIT_KING_ZORA;
    if (king) {
        Matrix_Push();
        Matrix_Scale(0.84f, 0.84f, 0.84f, MTXMODE_APPLY);
    }
    switch (id) {
        case TESS_RECRUIT_TALON:
        case TESS_RECRUIT_KING_ZORA:
        case TESS_RECRUIT_GRANNY:
        case TESS_RECRUIT_LAKESIDE_SCIENTIST:
        case TESS_RECRUIT_GURU_GURU:
        case TESS_RECRUIT_GERUDO_GUARD:
        case TESS_RECRUIT_ARCHERY_ATTENDANT:
        case TESS_RECRUIT_TRAINING_GROUND_ATTENDANT:
        case TESS_RECRUIT_SKULLTULA_FAMILY:
        case TESS_RECRUIT_KAEPORA_GAEBORA:
            Gfx_SetupDL_37Opa(gfx);
            break;
        default: Gfx_SetupDL_25Opa(gfx);
    }
    Gfx*& opa = gfx->polyOpa.p;
    const bool drawLegs = UsesBorrowedLegs(id) && HasSeatedLegs(f);
    if (drawLegs) DrawSeatedLegs(play, f);
    if (f.kit->eye) gSPSegment(opa++, 0x08, (uintptr_t)PartyEye(play, f));
    if (f.kit->face) gSPSegment(opa++, 0x09, (uintptr_t)f.kit->face);
    gSPSegment(opa++, 0x0C, (uintptr_t)gEmptyDL);
    if (id == TESS_RECRUIT_FADO || id == TESS_RECRUIT_KNOW_IT_ALL_BROTHER) {
        const bool fado = id == TESS_RECRUIT_FADO;
        gSPSegment(opa++, 0x08, (uintptr_t)Gfx_EnvColor(gfx, fado ? 70 : 0, fado ? 190 : 130, fado ? 60 : 70, 255));
        gSPSegment(opa++, 0x09, (uintptr_t)Gfx_EnvColor(gfx, fado ? 100 : 110, fado ? 30 : 170, fado ? 0 : 20, 255));
    } else if (id == TESS_RECRUIT_SKULLTULA_FAMILY) {
        gSPSegment(opa++, 0x08, (uintptr_t)Gfx_EnvColor(gfx, 0, 180, 110, 255));
        gSPSegment(opa++, 0x09, (uintptr_t)Gfx_EnvColor(gfx, 90, 110, 130, 255));
    } else if (id == TESS_RECRUIT_SKULL_KID) {
        gSPSegment(opa++, 0x0C, (uintptr_t)Gfx_EnvColor(gfx, 0, 0, 0, 255));
    }
    if (id == TESS_RECRUIT_RICHARD) {
        gDPSetEnvColor(opa++, 255, 255, 255, 0);
    } else if (id == TESS_RECRUIT_RESCUED_CARPENTER) {
        gDPSetEnvColor(opa++, 170, 200, 255, 255);
    }
    if (id == TESS_RECRUIT_WANDERING_POE) {
        gDPSetEnvColor(opa++, 141, 174, 250, 255);
        gSPSegment(opa++, 0x08, (uintptr_t)(D_80116280 + 2));
    }
    SelectEquipment(f);
    const s32 fittedLimb = Tesseract_FittedWardrobeLimb(id);
    const u8 fittedParts = fittedLimb ? Tesseract_WardrobeVisible(id) : 0;
    RecruitDraw draw{ f, fittedParts ? fittedLimb : 0 };
    draw.seatedLegs = drawLegs;
    if (f.kit->rig == RecruitRig::Horse) {
        func_800A6360(actor, play, &f.skin, nullptr, id == TESS_RECRUIT_EPONA ? DrawEponaEye : nullptr, true);
    } else if (f.kit->rig == RecruitRig::Rigid) {
        opa = SkelAnime_Draw(play, f.skel.skeleton, f.skel.jointTable, RecruitLimb, RecruitEquipment, &draw, opa);
    } else {
        opa = SkelAnime_DrawFlex(play, f.skel.skeleton, f.skel.jointTable, f.skel.dListCount,
                                RecruitLimb, RecruitEquipment, &draw, opa);
    }
    if (draw.wardrobeMatrixReady) {
        Matrix_Push();
        Matrix_Put(&draw.wardrobeMatrix);
        Tesseract_DrawFittedWardrobe(play, actor, id, fittedParts);
        Matrix_Pop();
    } else if (f.kit->skeleton == gMalonChildSkel) {
        Tesseract_DrawWardrobe(play, actor, id, 31.0f, 10.0f);
    } else if (!fittedLimb && !Tesseract_GoronShellWardrobe(f.animation.curl)) {
        Tesseract_DrawWardrobe(play, actor, id, f.body.dim.height, f.body.dim.radius);
    }
    if (king) Matrix_Pop();
}

s32 CuccoWing(PlayState* play, s32 limb, Gfx**, Vec3f*, Vec3s* rotation, void*) {
    const s16 flap = static_cast<s16>(Math_SinS(static_cast<s16>(play->gameplayFrames * 0x2200u)) * 5500.0f);
    if (limb == 7) rotation->z += flap;
    if (limb == 11) rotation->z -= flap;
    return false;
}

// Draw on confirmed marks only. The projectile sparks can also appear on a miss.
void DrawNaviMarks(PlayState* play) {
    if (marks.empty() || !Tesseract_IsInParty(TESS_RECRUIT_NAVI)) return;
    static Vtx arrows[] = {
        {{{ -22,  9, 0 }, 0, { 0, 0 }, {  18, 138, 211, 255 }}},
        {{{ -10,  0, 0 }, 0, { 0, 0 }, { 220, 255, 255, 255 }}},
        {{{ -22, -9, 0 }, 0, { 0, 0 }, {  18, 138, 211, 255 }}},
        {{{ -17,  0, 0 }, 0, { 0, 0 }, {  45, 235, 255, 255 }}},
        {{{  22,  9, 0 }, 0, { 0, 0 }, {  18, 138, 211, 255 }}},
        {{{  10,  0, 0 }, 0, { 0, 0 }, { 220, 255, 255, 255 }}},
        {{{  22, -9, 0 }, 0, { 0, 0 }, {  18, 138, 211, 255 }}},
        {{{  17,  0, 0 }, 0, { 0, 0 }, {  45, 235, 255, 255 }}},
    };
    auto* gfx = play->state.gfxCtx;
    Gfx*& xlu = gfx->polyXlu.p;
    for (const auto& mark : marks) {
        const Actor* target = mark.enemy;
        if (mark.ticks <= 0 || !VisibleInRoom(play, target) || !Tesseract_FieldCanTarget(play, target) ||
            ConcealedPoe(target)) continue;
        const auto& pos = target->focus.pos;
        FrameInterpolation_RecordOpenChild(target, 0x4D4B);
        Matrix_Push();
        // Bracket the head above a raised shield without floating far above small enemies.
        const float lift = std::clamp((pos.y - target->world.pos.y) * 0.8f, 10.0f, 36.0f);
        Matrix_Translate(pos.x, pos.y + lift, pos.z, MTXMODE_NEW);
        Matrix_ReplaceRotation(&play->billboardMtxF);
        Gfx_SetupDL_27Xlu(gfx);
        gSPMatrix(xlu++, MATRIX_NEWMTX(gfx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPClearGeometryMode(xlu++, G_LIGHTING | G_CULL_BOTH);
        gDPSetCombineMode(xlu++, G_CC_SHADE, G_CC_SHADE);
        gSPVertex(xlu++, reinterpret_cast<uintptr_t>(arrows), 8, 0);
        gSP2Triangles(xlu++, 0, 1, 3, 0, 3, 1, 2, 0);
        gSP2Triangles(xlu++, 4, 7, 5, 0, 7, 6, 5, 0);
        Gfx_SetupDL_25Xlu(gfx);
        Matrix_Pop();
        FrameInterpolation_RecordCloseChild();
    }
}

// The underwater particle expires on land. Draw the shield on its recipient for the life of the ward.
void DrawPartyWards() {
    PlayState* play = gPlayState;
    if (!FieldActive(play)) return;
    DrawNaviMarks(play);
    static Vtx quad[] = {
        {{{ -1,  1, 0 }, 0, {   0,   0 }, { 255, 255, 255, 255 }}},
        {{{ -1, -1, 0 }, 0, {   0, 512 }, { 255, 255, 255, 255 }}},
        {{{  1, -1, 0 }, 0, { 512, 512 }, { 255, 255, 255, 255 }}},
        {{{  1,  1, 0 }, 0, { 512,   0 }, { 255, 255, 255, 255 }}},
    };
    auto draw = [play](const void* key, const Actor& ally, u8 id, Color_RGBA8 color) {
        const auto& pos = ally.world.pos;
        const float height = id == TESS_RECRUIT_NONE ? Player_GetHeight(GET_PLAYER(play))
                             : id == TESS_RECRUIT_NAVI ? 0.0f
                             : std::clamp(ally.focus.pos.y - pos.y, 24.0f, 86.0f);
        // Clear both sets of wings so the moving ward is distinct from Navi's glow.
        const float radius = id == TESS_RECRUIT_NAVI ? 22.0f : 12.0f + height * 0.55f;
        GraphicsContext* gfx = play->state.gfxCtx;
        Gfx*& xlu = gfx->polyXlu.p;
        FrameInterpolation_RecordOpenChild(key, id);
        Matrix_Push();
        Matrix_Translate(pos.x, pos.y + height * 0.5f, pos.z, MTXMODE_NEW);
        Matrix_ReplaceRotation(&play->billboardMtxF);
        Matrix_Scale(radius, radius, 1.0f, MTXMODE_APPLY);
        // Use the bubble's intensity as opacity. Setup 25 writes an opaque rectangle even on polyXlu.
        Gfx_SetupDL_27Xlu(gfx);
        gSPMatrix(xlu++, MATRIX_NEWMTX(gfx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPClearGeometryMode(xlu++, G_CULL_BOTH);
        gDPSetCombineLERP(xlu++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0,
                         0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0);
        gDPSetPrimColor(xlu++, 0, 0, color.r, color.g, color.b, color.a);
        gDPLoadTextureBlock(xlu++, gEffBubble1Tex, G_IM_FMT_I, G_IM_SIZ_8b, 16, 16, 0,
                            G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        gSPVertex(xlu++, reinterpret_cast<uintptr_t>(quad), 4, 0);
        gSP2Triangles(xlu++, 0, 1, 2, 0, 0, 2, 3, 0);
        Gfx_SetupDL_25Xlu(gfx);
        Matrix_Pop();
        FrameInterpolation_RecordCloseChild();
    };
    if (const auto* shopkeeper = active[TESS_RECRUIT_ZORA_SHOPKEEPER]) {
        for (const auto& ward : shopkeeper->recruitProtection) {
            if (ward.contact || !AidProtectionLive(play, *shopkeeper, ward)) continue;
            draw(&ward, *ward.ally, ward.id, { 108, 229, 255, 190 });
        }
    }
    for (u8 id : { TESS_RECRUIT_NAVI, TESS_RECRUIT_RAURU }) {
        auto* caster = active[id];
        if (!caster || caster->down || !Tesseract_IsInParty(id)) continue;
        const bool navi = id == TESS_RECRUIT_NAVI;
        if (navi && !VisibleInRoom(play, GET_PLAYER(play)->naviActor)) continue;
        auto color = caster->kit->color;
        color.a = 184;
        // Great Fairy Ward moves with Navi and shares one block across nearby allies.
        if (navi && caster->ward) {
            draw(&caster->ward, *GET_PLAYER(play)->naviActor, id, { 55, 225, 255, 235 });
        }
        const auto& ward = navi ? caster->naviWard : caster->spellWard;
        if (!ward.ticks) continue;
        for (const auto& charge : ward.charges) {
            if (!WardChargeActive(ward, charge) || charge.pending || charge.contact) continue;
            TesseractFighterSheet sheet{};
            if (NearbyWardAlly(play, *caster, charge.id, sheet) == charge.ally) {
                draw(&charge, *charge.ally, charge.id, color);
            }
        }
    }
}

// A short arc links a successful cast to each recipient. Draw it without spawning extra effects
// so it consumes neither gameplay random numbers nor slots in the particle pool.
void DrawSupportCast(PlayState* play, Fighter& f) {
    const auto& aid = f.animation.aid;
    const u32 age = play->gameplayFrames - aid.frame;
    const u32 duration = aid.burstBlock ? 16 : 12;
    if (!aid.recipients || age >= duration || aid.room != play->roomCtx.curRoom.num) return;

    Color_RGBA8 color = f.kit->color;
    switch (aid.kind) {
        case RecruitAidKind::Tempo: color = { 255, 185, 42, 255 }; break;
        case RecruitAidKind::Rally:
        case RecruitAidKind::Dispatch: color = { 38, 205, 255, 255 }; break;
        case RecruitAidKind::Remedy:
        case RecruitAidKind::Cleanse: color = { 65, 245, 131, 255 }; break;
        case RecruitAidKind::Potion:
        case RecruitAidKind::TrialHeal: color = { 255, 96, 137, 255 }; break;
        default: break;
    }

    auto* gfx = play->state.gfxCtx;
    Gfx*& xlu = gfx->polyXlu.p;
    const Vec3f from = Origin(f);
    const float fade = std::min(1.0f, (duration - age) / 5.0f);
    if (aid.burstBlock) color = { 32, 204, 255, 255 };
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        if (!(aid.recipients & (1ULL << id))) continue;
        Actor* ally = LivingAlly(play, id);
        if (!ally) continue;
        const Vec3f to = ally->focus.pos;
        FrameInterpolation_RecordOpenChild(&aid, id);
        Matrix_Push();
        Gfx_SetupDL_25Xlu2(gfx);
        gDPSetPrimColor(xlu++, 0, 0, (255 + color.r) / 2, (255 + color.g) / 2, (255 + color.b) / 2, 240);
        gDPSetEnvColor(xlu++, color.r, color.g, color.b, 255);
        // A Burst block opens into a blue V around the protected fighter.
        // Keep ordinary casts on their original five-star arc.
        const int count = aid.burstBlock ? 7 : 5;
        for (int i = 0; i < count; ++i) {
            const int offset = i - count / 2;
            const int delay = aid.burstBlock ? std::abs(offset) : i;
            const float t = std::clamp((age + 3.0f - delay) / 7.0f, 0.0f, 1.0f);
            const float lift = 64.0f * t * (1.0f - t) + t * (aid.burstBlock ? 4.0f : age);
            const float size = (aid.burstBlock ? 0.82f : 0.64f - 0.065f * i) * fade;
            Matrix_Translate(from.x + t * (to.x - from.x), from.y + t * (to.y - from.y) + lift,
                             from.z + t * (to.z - from.z), MTXMODE_NEW);
            Matrix_ReplaceRotation(&play->billboardMtxF);
            Matrix_Translate(offset * 8.0f * t * t, aid.burstBlock ? std::abs(offset) * 5.0f * t : 0.0f, 0.0f,
                             MTXMODE_APPLY);
            Matrix_RotateZ(0.27f * age + i, MTXMODE_APPLY);
            Matrix_Scale(size, size, 1.0f, MTXMODE_APPLY);
            gSPMatrix(xlu++, MATRIX_NEWMTX(gfx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            gSPDisplayList(xlu++, (Gfx*)gEffSparklesDL);
        }
        Matrix_Pop();
        FrameInterpolation_RecordCloseChild();
    }
    Gfx_SetupDL_25Xlu(gfx);
}

void DrawCuccoRush(PlayState* play, Fighter& f) {
    if (!f.cuccoRush.ticks || !f.auxiliarySkel.skeleton) return;
    const auto& rush = f.cuccoRush;
    const s16 yaw = Math_Atan2S(rush.step.z, rush.step.x);
    const int step = 15 - rush.ticks;
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Matrix_Push();
    for (int bird = -1; bird <= 1; ++bird) {
        Vec3f center = CuccoRushPoint(f, std::max(0, step - std::abs(bird) * 2));
        Vec3f point = center;
        const float offset = bird * std::min(step * 4.0f, 18.0f);
        point.x += Math_CosS(yaw) * offset;
        point.z -= Math_SinS(yaw) * offset;
        point.y += 3.0f + 10.0f * std::fabs(Math_SinS(static_cast<s16>((step + bird) * 0x1800)));
        if (!Clear(play, center, point)) continue;
        Matrix_Translate(point.x, point.y, point.z, MTXMODE_NEW);
        Matrix_RotateY(BINANG_TO_RAD(yaw), MTXMODE_APPLY);
        Matrix_Scale(0.01f, 0.01f, 0.01f, MTXMODE_APPLY);
        SkelAnime_DrawSkeletonOpa(play, &f.auxiliarySkel, CuccoWing, nullptr, nullptr);
    }
    Matrix_Pop();
}

void DrawChildRuto(Actor* actor, PlayState* play, Fighter& f) {
    GraphicsContext* gfx = play->state.gfxCtx;
    Gfx_SetupDL_25Opa(gfx);
    Gfx*& opa = gfx->polyOpa.p;
    constexpr const char* blink[] = { gRutoChildEyeHalfTex, gRutoChildEyeClosedTex, gRutoChildEyeHalfTex };
    const u32 blinkFrame = (play->gameplayFrames + 23) % 97;
    gSPSegment(opa++, 0x08, (uintptr_t)(blinkFrame < ARRAY_COUNT(blink) ? blink[blinkFrame] : f.kit->eye));
    gSPSegment(opa++, 0x09, (uintptr_t)PartyMouth(play, f));
    gSPSegment(opa++, 0x0C, (uintptr_t)&D_80116280[2]);
    gDPSetEnvColor(opa++, 0, 0, 0, 255);
    SelectEquipment(f);
    RecruitDraw draw{ f, Tesseract_WardrobeVisible(TESS_RECRUIT_RUTO) ? ChildRutoChest : 0 };
    opa = SkelAnime_DrawFlex(
        play, f.skel.skeleton, f.skel.jointTable, f.skel.dListCount,
        [](PlayState* play, s32 limb, Gfx** list, Vec3f* pos, Vec3s* rot, void* ref, Gfx** gfx) {
            return TravelLimb(play, limb, list, pos, rot, &static_cast<RecruitDraw*>(ref)->fighter, gfx);
        },
        RecruitEquipment, &draw, opa);
    if (draw.wardrobeMatrixReady) {
        Matrix_Push();
        Matrix_Put(&draw.wardrobeMatrix);
        // The chest's local +X points up and +Y points forward.
        Matrix_Translate(-1810.0f, 0.0f, 0.0f, MTXMODE_APPLY);
        Matrix_RotateY(-M_PI / 2, MTXMODE_APPLY);
        Matrix_RotateX(-M_PI / 2, MTXMODE_APPLY);
        Tesseract_DrawWardrobe(play, actor, TESS_RECRUIT_RUTO, 30.0f, 7.0f);
        Matrix_Pop();
    }
}

void Draw(Actor* actor, PlayState* play) {
    auto& f = *reinterpret_cast<Fighter*>(actor);
    if (f.down || !Tesseract_IsInParty(f.kit->id) ||
        (!FieldActive(play) && !Tesseract_ShowAgeGreetingParty(play))) {
        return;
    }
    const bool rejoining = f.animation.rejoinTicks != 0;
    if (rejoining) {
        // Reappear by the grounded lead without drawing a route across walls or missing floor.
        Matrix_Push();
        const float remaining = static_cast<float>(f.animation.rejoinTicks) / RejoinPoseTicks;
        const float scale = 1.0f - remaining * remaining * 0.88f;
        Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    }
    const bool goron = HasGoronJoints(f);
    if (goron && !Tesseract_BeginGoronRollDraw(play, &f.animation.rollAngle, f.kit->id, f.animation.curl,
                                               f.animation.rollAngle, 0.0f)) {
        if (rejoining) Matrix_Pop();
        return;
    }
    if (f.kit->id == TESS_RECRUIT_COUNTERPART) {
        Tesseract_DrawOppositeHeroCombat(play, f.heroJoints, f.animation.grip);
    } else if (ChildRuto(f)) {
        DrawChildRuto(actor, play, f);
    } else if (ExpansionRecruit(f.kit->id)) {
        // Formation may turn the actor back toward Link on the hit frame. Let the
        // Guard finish pointing at the attacker before the model follows that turn.
        const auto& pose = f.animation;
        s16 turn = pose.aidTurn;
        if (pose.guardReply && pose.releaseClip && !f.windup && !f.actionStagger) {
            const s16 delta = pose.guardReplyYaw - actor->shape.rot.y;
            const float hold = GroundedEase(std::clamp((8 - pose.releaseAge) / 4.0f, 0.0f, 1.0f));
            turn = static_cast<s16>(delta * hold);
        }
        if (turn) {
            Matrix_Push();
            Matrix_RotateY(BINANG_TO_RAD(turn), MTXMODE_APPLY);
        }
        DrawRecruit(actor, play, f);
        if (turn) Matrix_Pop();
    } else if (f.kit->skeleton) {
        SelectEquipment(f);
        Gfx*& opa = play->state.gfxCtx->polyOpa.p;
        if (f.kit == &childZeldaKit) {
            constexpr const char* blink[] = { gChildZelda1EyeHalf2Tex, gChildZelda1EyeClosedTex, gChildZelda1EyeHalf2Tex };
            const u32 blinkFrame = (play->gameplayFrames + 51) % 103;
            const char* eye = blinkFrame < ARRAY_COUNT(blink) ? blink[blinkFrame] : f.kit->eye;
            gSPSegment(opa++, 0x08, (uintptr_t)eye);
            gSPSegment(opa++, 0x09, (uintptr_t)eye);
            gSPSegment(opa++, 0x0A, (uintptr_t)PartyMouth(play, f));
        } else {
            const char* eye = PartyEye(play, f);
            gSPSegment(opa++, 0x08, (uintptr_t)eye);
            gSPSegment(opa++, 0x09, (uintptr_t)(f.kit->face == f.kit->eye ? eye : f.kit->face));
        }
        func_80034BA0(play, &f.skel, TravelLimb, Equipment, actor, 255);
    }
    if (f.kit->id != TESS_RECRUIT_NAVI && !ExpansionRecruit(f.kit->id) && !ChildRuto(f) &&
        !Tesseract_GoronShellWardrobe(f.animation.curl)) {
        Tesseract_DrawWardrobe(play, actor, f.kit->id, f.body.dim.height, f.body.dim.radius);
    }
    if (goron) Tesseract_EndGoronRollDraw();
    if (rejoining) Matrix_Pop();
    DrawSupportCast(play, f);
    if (f.kit->id == TESS_RECRUIT_CUCCO_LADY) DrawCuccoRush(play, f);
}

void SpawnParty() {
    PlayState* play = gPlayState;
    if (!FieldActive(play)) {
        return;
    }
    for (size_t i = 0; i < ARRAY_COUNT(kits); ++i) {
        if (active[kits[i].id] || !Tesseract_IsInParty(kits[i].id)) {
            continue;
        }
        if (actorId < 0) {
            ActorDBInit entry = { "Tesseract_Companion", "Campaign companion", -1, ACTORCAT_NPC,
                                  ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP, sizeof(Fighter),
                                  Init, Destroy, Update, Draw, nullptr };
            actorId = ActorDB::Instance->AddEntry(entry).entry.id;
        }
        Player& player = *GET_PLAYER(play);
        Actor& link = player.actor;
        // Farore's Wind raises Link after the ground check. Wait for his feet to reach the floor.
        if (kits[i].id != TESS_RECRUIT_NAVI &&
            (std::fabs(link.world.pos.y - link.floorHeight) > 1.0f || !Tesseract_SafePartyAnchor(play, player) ||
             HazardousFloor(play, link.floorPoly, link.floorBgId))) {
            continue;
        }
        Actor_Spawn(&play->actorCtx, play, actorId, link.world.pos.x, link.world.pos.y, link.world.pos.z,
                    0, link.shape.rot.y, 0, kits[i].id);
    }
}

void FinishNabooruRiposte(Actor* target) {
    Fighter* nabooru = active[TESS_RECRUIT_NABOORU];
    if (!nabooru || nabooru->riposteStagger.target != target) return;
    const auto pending = nabooru->riposteStagger;
    nabooru->riposteStagger = {};
    PlayState* play = gPlayState;
    if (!FieldActive(play) || pending.frame != play->gameplayFrames || nabooru->recovery ||
        !IsNabooruRiposte(*nabooru) || LivingAlly(play, TESS_RECRUIT_NABOORU) != &nabooru->actor ||
        nabooru->blockedThreat != target ||
        target->colChkInfo.health >= pending.health) return;
    FinishCircleGuard(play, target, true);
    Tesseract_RecordContribution(TESS_RECRUIT_NABOORU, TESS_OUTCOME_HIT);
    if (target->colChkInfo.health && Tesseract_FieldCanTarget(play, target)) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, 10);
        if (guardbrandCounter.target == target && guardbrandCounter.frame == play->gameplayFrames &&
            guardbrandCounter.health == pending.health && guardbrandCounter.landed &&
            guardbrandCounter.copy == TesseractGear::WornGuardbrandCopy()) {
            guardbrand = { &nabooru->actor, target, play->gameplayFrames, guardbrandCounter.copy,
                           play->sceneNum, play->roomCtx.curRoom.num, {}, {} };
        }
    }
    if (guardbrandCounter.target == target) guardbrandCounter = {};
}

void ConfirmForgedHorizon(Actor* target) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || biggoron->horizonHit.target != target || biggoron->horizonHit.confirmed) return;
    auto& hit = biggoron->horizonHit;
    if (!gPlayState || hit.frame != gPlayState->gameplayFrames || target->colChkInfo.health >= hit.health) {
        hit = {};
        return;
    }
    hit.confirmed = true;
}

void FinishForgedHorizon(PlayState* play) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || !biggoron->horizonHit.health) return;
    auto hit = biggoron->horizonHit;
    biggoron->horizonHit = {};

    if (!hit.confirmed || hit.frame != play->gameplayFrames || !FieldActive(play) ||
        Tesseract_TrialRunning() || LivingAlly(play, TESS_RECRUIT_BIGGORON) != &biggoron->actor ||
        !EquippedArtifact(TESS_RECRUIT_BIGGORON, ArtifactEffect::ForgedHorizon)) return;

    // Finish after all native enemy updates so later peers still process this pass's damage.
    for (Actor* foe = play->actorCtx.actorLists[ACTORCAT_ENEMY].head; foe; foe = foe->next) {
        if (foe == hit.target || foe == hit.sweepPeer || (foe->id != ACTOR_EN_TEST && foe->id != ACTOR_EN_WF) ||
            !Tesseract_FieldCanTarget(play, foe) || !VisibleInRoom(play, foe) ||
            std::fabs(foe->world.pos.y - hit.impactY) > 24.0f) continue;
        const s16 angle = static_cast<s16>(Math_Vec3f_Yaw(&hit.origin, &foe->world.pos) - hit.yaw);
        const float distance = Math_Vec3f_DistXZ(&hit.origin, &foe->world.pos);
        if (std::abs(static_cast<int>(angle)) > 0x1500 || distance < hit.reach || distance > hit.reach + 72.0f ||
            !Clear(play, hit.origin, foe->focus.pos) || !Clear(play, hit.contact, foe->focus.pos)) continue;
        const u16 previousFreeze = foe->freezeTimer;
        foe->freezeTimer = std::max<u16>(foe->freezeTimer, 13);
        Tesseract_CrossedWardCompanionStagger(play, foe, previousFreeze);
        Spark(play, foe->focus.pos, biggoron->kit->color);
    }
}

bool LiveRipplingLine(PlayState* play, const Fighter& ruto) {
    return ruto.ripplingCopy && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->gameplayFrames - ruto.tetherFrame <= ruto.tetherWindow &&
           LivingAlly(play, TESS_RECRUIT_RUTO) == &ruto.actor &&
           TesseractGear::WornRipplingLineCopy() == ruto.ripplingCopy;
}

void OpenRipplingLine(PlayState* play, Actor* target) {
    auto* ruto = active[TESS_RECRUIT_RUTO];
    if (!ruto || !LiveRipplingLine(play, *ruto) || !CanTakeRutoWater(play, target)) return;
    const u32 age = play->gameplayFrames - ruto->tetherFrame;
    if (!age || age == ruto->tetherWindow) return;
    for (size_t i = 0; i < ruto->tethered.size(); ++i) {
        if (ruto->tethered[i] == target) ruto->rippleFrom[i] = static_cast<u16>(age + 1);
    }
}

void FinishGuardSweep(Actor* target) {
    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    if (!biggoron || !biggoron->guardSweep.ally) return;
    auto& sweep = biggoron->guardSweep;
    auto hit = std::find_if(sweep.hits.begin(), sweep.hits.end(),
                            [target](const GuardSweep::Hit& hit) { return hit.foe == target; });
    if (hit == sweep.hits.end() || !hit->health) return;
    const u8 health = hit->health;
    hit->health = 0;
    PlayState* play = gPlayState;
    if (FieldActive(play) && play->gameplayFrames - sweep.releaseFrame == 1 &&
        IsGuardSweep(*biggoron) && !biggoron->recovery &&
        LivingAlly(play, TESS_RECRUIT_BIGGORON) == &biggoron->actor && target->colChkInfo.health < health) {
        // The native reaction can cancel movement or scale the queued impulse. Check each body after its update.
        const auto& move = target->colChkInfo.displacement;
        const auto& end = target->world.pos;
        if (hit->pushX * move.x + hit->pushZ * move.z > 0.0f &&
            hit->pushX * (end.x - hit->pushStart.x) + hit->pushZ * (end.z - hit->pushStart.z) > 0.0f) {
            OpenRipplingLine(play, target);
        }
        CreditHit(*biggoron);
    }
}

void FinishTwinIntercept(Actor* target) {
    Fighter* impa = active[TESS_RECRUIT_IMPA];
    if (!impa || impa->target != target || !impa->interceptHit.body) return;
    auto& hit = impa->interceptHit;
    PlayState* play = gPlayState;
    if (!FieldActive(play)) {
        hit = {};
        return;
    }
    if (!hit.landed) {
        if (play->gameplayFrames != hit.frame || target->colChkInfo.health >= hit.health) {
            hit = {};
            return;
        }
        hit.landed = true;
    }
    if (!CanContinueTwinIntercept(play, *impa)) {
        hit = {};
        return;
    }
    if (play->gameplayFrames - hit.frame < TwinInterceptDelay || target->freezeTimer ||
        (target->colorFilterTimer && (target->colorFilterParams & 0x4000))) return;

    // The enemy updates after Impa and registers the same soft body for the next collision pass.
    const auto& collision = play->colChkCtx;
    const auto end = collision.colAC + collision.colACCount;
    if (std::find(collision.colAC, end, hit.body) == end ||
        !(hit.body->acFlags & AC_ON) || (hit.body->acFlags & (AC_HARD | AC_NO_DAMAGE)) ||
        !(hit.element->bumperFlags & BUMP_ON) || (hit.element->bumperFlags & BUMP_NO_DAMAGE) ||
        !(hit.element->bumper.dmgFlags & DMG_SLASH_MASTER)) return;

    Vec3f destination{ target->world.pos.x + impa->interceptEnd.x, target->world.pos.y,
                       target->world.pos.z + impa->interceptEnd.z };
    if (!CanReach(play, *impa, target, impa->kit->range) ||
        !ImpaGroundRoute(play, impa->actor.world.pos, destination) ||
        !ImpaInterceptPosition(play, *target, destination)) return;

    impa->interceptSecond = true;
    impa->credited = false;
    ImpaIntercept(play, *impa, destination);
}

void ForgetSharedTorchActor(void* ref) {
    std::erase_if(sharedTorchReveals, [ref](const SharedTorchReveal& entry) {
        return entry.enemy == ref || entry.navi == ref;
    });
    for (auto& reveal : sharedTorchReveals) {
        if (reveal.fighter == ref) reveal.fighter = nullptr;
    }
    for (auto& ward : sharedTorchWards) {
        if (ward.grant.recipient == ref || ward.navi == ref || ward.threat == ref) ward = {};
    }
}

void Forget(void* ref) {
    std::erase_if(leadFlankSequences, [ref](const LeadFlankSequence& sequence) {
        return sequence.target == ref || sequence.lead == ref || sequence.impa == ref;
    });
    if (guardbrand.wearer == ref || guardbrand.target == ref) guardbrand = {};
    if (guardbrandCounter.target == ref) guardbrandCounter = {};
    for (auto& cast : guardbrand.casts) {
        if (cast.source == ref) cast = {};
    }
    for (u8 id : CityWallRecipients) {
        auto& grant = cityWallGrants[id];
        if (grant.wearer == ref || grant.recipient == ref) grant = {};
    }
    if (relayCleave.owner == ref || relayCleave.selected == ref) relayCleave = {};
    else std::erase_if(relayCleave.hits, [ref](const RelayCleave::Hit& hit) { return hit.target == ref; });
    if (watchfulFriend.wearer == ref) watchfulFriend = {};
    auto* shieldRelayTarget = static_cast<Actor*>(ref);
    if (!shieldRelayTarget->colChkInfo.health) FinishShieldRelayHit(gPlayState, shieldRelayTarget);
    for (auto& grant : shieldRelayGrants) {
        if (grant.wearer == ref || grant.recipient == ref) grant = {};
    }
    std::erase_if(shieldRelayHits, [ref](const ShieldRelayHit& hit) { return hit.target == ref; });
    for (auto& ally : watchfulFriend.allies) {
        if (ally.pending == ref || ally.ward.recipient == ref) ally = {};
    }
    if (ref == circleGuard.protection.recipient) circleGuard = {};
    if (ref == hammersong.darunia || ref == hammersong.protection.recipient) hammersong = {};
    if (ref == wardensAnswer.wearer || ref == wardensAnswer.protection.recipient) wardensAnswer = {};
    if (ref == lightReturns.caster || ref == lightReturns.protection.recipient) lightReturns = {};
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && ref == rauru->lightReturnsBubble) {
        rauru->lightReturnsCastCopy = 0;
        rauru->lightReturnsBubble = nullptr;
    }
    std::erase_if(dawnRelayMarks, [ref](const DawnRelayMark& mark) {
        return mark.target == ref || mark.marker == ref;
    });
    std::erase_if(markedFocusReveals, [ref](const MarkedFocusReveal& mark) {
        return mark.target == ref || mark.provider == ref;
    });
    std::erase_if(markedFocusHits, [ref](const MarkedFocusHit& hit) {
        return hit.target == ref || hit.source == ref;
    });
    for (auto& cast : markedFocusCasts) if (cast.source == ref) cast = {};
    if (std::erase_if(faintlightReveals, [ref](const FaintlightReveal& reveal) {
            return reveal.target == ref || reveal.caster == ref;
        })) RefreshFaintlightTags();
    ConfirmForgedHorizon(static_cast<Actor*>(ref));
    FinishGuardSweep(static_cast<Actor*>(ref));
    FinishNabooruRiposte(static_cast<Actor*>(ref));
    for (auto& hit : elementalHits) {
        if (hit.foe == ref) hit = {};
    }
    if (steadyAlly.source == ref || steadyAlly.recipient == ref) steadyAlly = {};
    for (auto& grant : breakwater) {
        if (grant.caster == ref || grant.protection.recipient == ref) grant = {};
    }
    if (carefulReviveWard.grant.recipient == ref || carefulReviveWard.threat == ref) carefulReviveWard = {};
    std::erase_if(counterspellWards, [ref](const CounterspellWard& ward) {
        return ward.caster == ref || ward.fireball == ref || ward.wearer == ref;
    });
    for (auto* grants : { &borrowedCourage, &woundKnot }) {
        for (auto& grant : *grants) {
            if (grant.recipient == ref) grant = {};
        }
    }
    for (auto& grant : wardingBell) {
        if (grant.recipient == ref) grant = {};
    }
    for (auto& grant : safePassage) {
        if (grant.recipient == ref) grant = {};
    }
    for (Fighter* f : active) {
        if (!f) {
            continue;
        }
        auto& sweep = f->guardSweep;
        if (sweep.ally == ref) sweep = {};
        for (auto& hit : sweep.hits) {
            if (hit.foe == ref) hit = {};
        }
        if (f->horizonHit.target == ref) f->horizonHit.target = nullptr;
        if (f->horizonHit.sweepPeer == ref) f->horizonHit.sweepPeer = nullptr;
        if (f->forgeDoorHit.threat == ref) f->forgeDoorHit = {};
        if (f->counterpartStagger.target == ref) f->counterpartStagger = {};
        if (f->pivotHit.target == ref) f->pivotHit = {};
        if (f->quietLens.threat == ref) f->quietLens.threat = nullptr;
        if (f->feintAlly && (f->feintAlly == ref || f->baited == ref)) ClearWoundedFeint(*f);
        if (f->lastInspected == ref) f->lastInspected = nullptr;
        if (f->brightchannelTarget == ref) f->brightchannelTarget = nullptr;
        if (f->shadowPass.second == ref) f->shadowPass.second = nullptr;
        if (f->target == ref || f->lastTarget == ref) {
            if ((IsShadowPass(*f) && f->shadowPass.phase == ShadowPassPhase::FirstCut && f->credited) ||
                (IsGuardSweep(*f) && sweep.ally)) {
                f->target = f->lastTarget = nullptr;
            } else {
                // A target can retire on impact. The admitted swing or shot still has a follow-through.
                Cancel(*f, true, true);
            }
        }
        if (f->body.base.ac == ref) {
            f->body.base.ac = nullptr;
        }
        if (f->blockedThreat == ref) {
            f->recruitGuardContact = {};
            f->circleReply = {};
            f->riposteSwing = {};
            f->blockedThreat = nullptr;
            f->setFeetContact = false;
        }
        if (f->recruitGuardContact.recipient == ref) f->recruitGuardContact = {};
        if (f->baited == ref) f->baited = nullptr;
        if (f->windstep.threat == ref) f->windstep = {};
        if (f->feintTarget == ref) {
            f->feintTarget = nullptr;
            f->sureFeint = false;
        }
        if (f->opening == ref) f->opening = nullptr;
        if (f->lanternTarget == ref) f->lanternTarget = nullptr;
        if (f->flanked == ref) f->flanked = nullptr;
        if (f->duskThread.target == ref) f->duskThread = {};
        if (f->mirrorProjectile == ref) {
            f->mirrorProjectile = nullptr;
            f->mirrorPending = false;
            f->guarding = 0;
        }
        if (f->shieldStance.forgeRingPeer == ref) f->shieldStance.forgeRingPeer = nullptr;
        if (f->shieldStance.forgeRingLead == ref) f->shieldStance.forgeRingLead = nullptr;
        if (f->heavyBlock == ref) f->heavyBlock = nullptr;
        if (f->forge.target == ref) f->forge = {};
        for (auto& charge : f->shieldStance.charges) {
            if (charge.ally == ref) charge = {};
            if (charge.threat == ref) charge.threat = nullptr;
        }
        if (f->weakenedGuard == ref) f->weakenedGuard = nullptr;
        if (f->dispelled == ref) f->dispelled = nullptr;
        if (f->deepAnchor.threat == ref) f->deepAnchor.threat = nullptr;
        if (f->suppressedGuard == ref) f->suppressedGuard = nullptr;
        for (Actor*& enemy : f->tethered) {
            if (enemy == ref) enemy = nullptr;
        }
        if (f->attack.base.at == ref) {
            f->attack.base.at = nullptr;
        }
        for (auto& charge : f->naviWard.charges) {
            if (charge.ally == ref) charge = {};
            if (charge.threat == ref) charge.threat = nullptr;
        }
        auto& spellCharge = f->spellWard.charges[0];
        if (spellCharge.ally == ref) f->spellWard = {};
        else if (spellCharge.threat == ref) spellCharge.threat = nullptr;
        auto& solarCharge = f->solarWard.charges[0];
        if (solarCharge.ally == ref) f->solarWard = {};
        else if (solarCharge.threat == ref) solarCharge.threat = nullptr;
    }
    marks.erase(std::remove_if(marks.begin(), marks.end(), [ref](const Mark& m) { return m.enemy == ref; }), marks.end());
    std::erase(warnedWindups, static_cast<Actor*>(ref));
}

bool LiveLeadFlank(PlayState* play, const LeadFlankSequence& sequence, u32 copy) {
    return copy && copy == sequence.copy && FieldActive(play) && !Tesseract_TrialRunning() &&
           play->sceneNum == sequence.scene && play->roomCtx.curRoom.num == sequence.room &&
           LivingAlly(play, TESS_RECRUIT_NONE) == sequence.lead &&
           LivingAlly(play, TESS_RECRUIT_IMPA) == sequence.impa &&
           Tesseract_FieldCanTarget(play, sequence.target);
}

void FinishLeadFlank(Actor* target) {
    const auto sequence = std::find_if(leadFlankSequences.begin(), leadFlankSequences.end(),
                                       [target](const LeadFlankSequence& entry) { return entry.target == target; });
    if (sequence == leadFlankSequences.end() || !sequence->pending) return;

    const auto* source = sequence->pending;
    sequence->pending = nullptr;
    PlayState* play = gPlayState;
    if (!LiveLeadFlank(play, *sequence, TesseractGear::WornLeadFromFlankCopy()) ||
        play->gameplayFrames != sequence->hitFrame || !target->colChkInfo.health ||
        target->colChkInfo.health >= sequence->health) return;

    const u32 age = play->gameplayFrames - sequence->firstFrame;
    if (!sequence->first || age > TesseractGear::LeadFromFlankWindow) {
        sequence->first = source;
        sequence->firstFrame = play->gameplayFrames;
    } else if (age && sequence->first != source) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, TesseractGear::LeadFromFlankStaggerTicks);
        leadFlankSequences.erase(sequence);
    }
}

void FinishImpaFlank(Actor* target) {
    Fighter* impa = active[TESS_RECRUIT_IMPA];
    if (!impa || impa->pivotHit.target != target) return;
    const auto pending = impa->pivotHit;
    impa->pivotHit = {};
    PlayState* play = gPlayState;
    if (FieldActive(play) && pending.frame == play->gameplayFrames && !Tesseract_TrialRunning() &&
        LivingAlly(play, TESS_RECRUIT_IMPA) == &impa->actor && !impa->burst && !impa->recovery &&
        Tesseract_FieldCanTarget(play, target) && target->colChkInfo.health && target->colChkInfo.health < pending.health) {
        impa->flanked = target;
        impa->flankFrame = pending.frame;
    }
}

void FinishCounterpartStagger(Actor* target) {
    Fighter* counterpart = active[TESS_RECRUIT_COUNTERPART];
    if (!counterpart || counterpart->counterpartStagger.target != target) return;
    const auto pending = counterpart->counterpartStagger;
    counterpart->counterpartStagger = {};
    PlayState* play = gPlayState;
    if (FieldActive(play) && pending.frame == play->gameplayFrames && !Tesseract_TrialRunning() &&
        LivingAlly(play, TESS_RECRUIT_COUNTERPART) == &counterpart->actor && !counterpart->recovery && !counterpart->burst &&
        counterpart->blockedThreat == target && Tesseract_FieldCanTarget(play, target) &&
        target->colChkInfo.health && target->colChkInfo.health < pending.health) {
        target->freezeTimer = std::max<u16>(target->freezeTimer, 5);
    }
}

void Register() {
    auto* gi = GameInteractor::Instance;
    gi->RegisterGameHook<GameInteractor::OnPlayerUpdate>(SpawnParty);
    gi->RegisterGameHook<GameInteractor::OnPlayDrawEnd>(DrawPartyWards);
    gi->RegisterGameHook<GameInteractor::OnActorKill>(Forget);
    gi->RegisterGameHook<GameInteractor::OnActorDestroy>([](void* ref) {
        ForgetSharedTorchActor(ref);
        Forget(ref);
    });
    gi->RegisterGameHook<GameInteractor::OnActorUpdate>([](void* ref) {
        FinishLightReturnsBubble(gPlayState, static_cast<Actor*>(ref));
        auto* foe = static_cast<Actor*>(ref);
        FinishSharedTorchHit(gPlayState, foe);
        FinishGuardbrandSpell(gPlayState, foe);
        FinishShieldRelayHit(gPlayState, foe);
        FinishNabooruRiposte(foe);
        FinishCounterpartStagger(foe);
        FinishRelayCleave(foe);
        FinishGuardSweep(foe);
        ConfirmForgedHorizon(foe);
        FinishImpaFlank(foe);
        FinishLeadFlank(foe);
        FinishTwinIntercept(foe);
        if (foe->id == ACTOR_EN_TEST) {
            for (u8 id : { TESS_RECRUIT_IMPA, TESS_RECRUIT_SHEIK }) {
                if (active[id]) CheckWoundedFeint(gPlayState, *active[id], foe);
            }
        }
        if (foe->id != ACTOR_EN_TEST && foe->id != ACTOR_EN_ANUBICE) return;
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            auto& hit = elementalHits[id];
            if (hit.foe != foe) continue;
            const u32 age = gPlayState->gameplayFrames - hit.frame;
            hit = {};
            if (age > 2 || !FieldActive(gPlayState) || Tesseract_TrialRunning()) continue;
            const bool attackContinued = foe->id == ACTOR_EN_TEST ?
                reinterpret_cast<EnTest*>(foe)->actionFunc == EnTest_SlashDown :
                reinterpret_cast<EnAnubice*>(foe)->actionFunc == EnAnubice_ShootFireball;
            if (!attackContinued) {
                Tesseract_OpenQuickCast(gPlayState, id);
                Spark(gPlayState, foe->focus.pos, { 224, 209, 255, 255 });
            }
        }
    });
    gi->RegisterGameHook<GameInteractor::OnGameFrameUpdate>([] {
        if (!gPlayState) return;
        FinishForgedHorizon(gPlayState);
        if (guardbrand.target && !LiveGuardbrand(gPlayState)) guardbrand = {};
        if (guardbrandCounter.target && guardbrandCounter.frame != gPlayState->gameplayFrames) guardbrandCounter = {};
        // The stock shield-burn textbox can temporarily suspend ordinary guards.
        for (u8 id : CityWallRecipients) {
            auto& grant = cityWallGrants[id];
            if (grant.copy && !LiveCityWall(gPlayState, id, grant)) grant = {};
        }
        if (relayCleave.owner && (!LiveRelayCleave(gPlayState) ||
            (relayCleave.resolving && gPlayState->gameplayFrames != relayCleave.frame))) {
            relayCleave = {};
        }
        std::erase_if(dawnRelayMarks, [](const DawnRelayMark& mark) {
            return !LiveDawnRelay(gPlayState, mark, TesseractGear::WornDawnRelayCopy());
        });
        std::erase_if(markedFocusReveals, [](const MarkedFocusReveal& mark) {
            return !LiveMarkedFocusReveal(gPlayState, mark);
        });
        std::erase_if(markedFocusHits, [](const MarkedFocusHit& hit) {
            return gPlayState->gameplayFrames - hit.frame > 1;
        });
        for (u8 id : { TESS_RECRUIT_NONE, TESS_RECRUIT_RAURU }) {
            auto& cast = markedFocusCasts[id];
            if (cast.source && !LiveMarkedFocusCast(gPlayState, id, cast)) cast = {};
        }
        const bool fieldActive = FieldActive(gPlayState);
        if (firstThroughWindow.scope.owner && !LiveFirstThroughWindow(gPlayState)) {
            firstThroughWindow = {};
            firstThroughDebits.clear();
        }
        if (firstThroughCleave.scope.owner &&
            (!LiveFirstThroughScope(gPlayState, firstThroughCleave.scope) ||
             gPlayState->gameplayFrames - (firstThroughCleave.scope.frame - 1) > 1)) {
            firstThroughCleave = {};
        }
        if (!leadFlankSequences.empty()) {
            const u32 copy = TesseractGear::WornLeadFromFlankCopy();
            const u32 frame = gPlayState->gameplayFrames;
            std::erase_if(leadFlankSequences, [copy, frame](const LeadFlankSequence& sequence) {
                return !LiveLeadFlank(gPlayState, sequence, copy) ||
                       ((!sequence.first || frame - sequence.firstFrame > TesseractGear::LeadFromFlankWindow) &&
                        (!sequence.pending || sequence.hitFrame != frame));
            });
        }
        if (Tesseract_TrialRunning() || gPlayState->roomCtx.status || gPlayState->transitionTrigger ||
            gPlayState->transitionMode) Tesseract_ClearBorrowedShield(TESS_RECRUIT_NONE);
        if (auto* ruto = active[TESS_RECRUIT_RUTO]; ruto && ruto->answeredCall.ticks && !LiveAnsweredCall(gPlayState, *ruto)) {
            ruto->answeredCall = {};
        }
        if (!faintlightReveals.empty()) {
            const auto* rauru = LivingAlly(gPlayState, TESS_RECRUIT_RAURU);
            const u32 copy = TesseractGear::WornFaintlightCopy();
            if (std::erase_if(faintlightReveals, [rauru, copy](const FaintlightReveal& reveal) {
                    return Tesseract_TrialRunning() || !copy || reveal.copy != copy || reveal.caster != rauru ||
                           gPlayState->roomCtx.curRoom.num != reveal.room ||
                           gPlayState->gameplayFrames - reveal.frame >= TesseractGear::FaintlightFrames ||
                           !Tesseract_FieldCanTarget(gPlayState, reveal.target);
                })) RefreshFaintlightTags();
        }
        if (steadyAlly.source && (!fieldActive || !LiveSteadyAlly(gPlayState))) steadyAlly = {};
        const bool defenseEnabled = gSaveContext.ship.tesseractEnabled && !Tesseract_TrialRunning();
        if (!LiveCarefulReviveWard(gPlayState)) carefulReviveWard = {};
        const u32 sharedTorchCopy = TesseractGear::WornSharedTorchCopy();
        std::erase_if(sharedTorchReveals, [sharedTorchCopy](const SharedTorchReveal& entry) {
            return !entry.enemy->update || !LiveSharedTorchReveal(gPlayState, entry, sharedTorchCopy);
        });
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            auto& ward = sharedTorchWards[id];
            if (!ward.grant.recipient) continue;
            if (!LiveSharedTorchWard(gPlayState, id, ward, sharedTorchCopy)) ward = {};
        }
        if (!counterspellWards.empty()) {
            const u32 copy = TesseractGear::WornCounterspellBellCopy();
            std::erase_if(counterspellWards, [copy](const CounterspellWard& ward) {
                return !LiveCounterspellWard(gPlayState, ward, copy);
            });
        }
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            auto& courage = borrowedCourage[id];
            auto& armor = woundKnot[id];
            if (courage.recipient &&
                (!defenseEnabled || !LiveGearDefense(gPlayState, id, courage, TesseractGear::BorrowedCourageTicks) ||
                 TesseractGear::WornBorrowedCourageCopy(courage.wearer) != courage.copy)) courage = {};
            if (armor.recipient &&
                (!defenseEnabled || !LiveGearDefense(gPlayState, id, armor, TesseractGear::WoundKnotTicks) ||
                 TesseractGear::WornWoundKnotCopy(id) != armor.copy)) armor = {};
        }
        const u32 frame = gPlayState->gameplayFrames;
        const bool resistanceTick = fieldActive && frame != fieldResistanceTick;
        fieldResistanceTick = frame;
        if (auto* f = active[TESS_RECRUIT_NABOORU]; f && f->circleReply.copy &&
            (f->blockedThreat != f->circleReply.attacker || !f->recentBlock ||
             (f->circleReply.released && frame + 1 != f->circleReply.impactFrame))) f->circleReply = {};
        if (watchfulFriend.copy) {
            if (!LiveWatchfulFriend(gPlayState)) {
                watchfulFriend = {};
            } else {
                for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
                    auto& ally = watchfulFriend.allies[id];
                    if (ally.frame != frame) ally.pending = nullptr;
                    auto& ward = ally.ward;
                    if (ward.recipient && (!LiveFieldResistance(gPlayState, id, ward) ||
                        (resistanceTick && frame != ward.frame && --ward.ticks == 0))) ward = {};
                }
            }
        }
        if (runeHit.copy && runeHit.frame != frame) runeHit = {};
        if (runeplated.copy &&
            (!LiveRuneplated(gPlayState) || (resistanceTick && frame != runeplated.protection.frame &&
                                             --runeplated.protection.ticks == 0))) runeplated = {};
        if (wardensAnswer.copy) {
            auto& ward = wardensAnswer.protection;
            if (!LiveWardensAnswer(gPlayState)) wardensAnswer = {};
            else if (resistanceTick && frame != ward.frame && ward.ticks && --ward.ticks == 0) {
                // Other party bodies may still resolve their hit after the player update.
                wardensAnswer.lastTick = frame;
            }
        }
        if (circleGuard.protection.recipient &&
            (!LiveCircleGuard(gPlayState) || (resistanceTick && frame != circleGuard.protection.frame &&
                                             --circleGuard.protection.ticks == 0))) circleGuard = {};
        if (hammersong.copy) {
            auto& grant = hammersong.protection;
            if (!LiveHammersong(gPlayState)) hammersong = {};
            else if (resistanceTick && frame != grant.frame && grant.ticks && !--grant.ticks) hammersong.lastTick = frame;
        }
        if (lightReturns.protection.recipient &&
            (!LiveLightReturns(gPlayState) || (resistanceTick && frame != lightReturns.protection.frame &&
                                             --lightReturns.protection.ticks == 0))) lightReturns = {};
        if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->lightReturnsBubble &&
            (frame - rauru->lightReturnsBubbleFrame > 1 || gPlayState->roomCtx.status ||
             gPlayState->transitionTrigger || gPlayState->transitionMode)) {
            rauru->lightReturnsCastCopy = 0;
            rauru->lightReturnsBubble = nullptr;
        }
        const bool resistanceField = gSaveContext.ship.tesseractEnabled && !Tesseract_TrialRunning();
        for (auto* grants : { &wardingBell, &safePassage }) {
            for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
                auto& grant = (*grants)[id];
                if (grant.recipient && (!resistanceField || !LiveFieldResistance(gPlayState, id, grant) ||
                    (resistanceTick && frame != grant.frame && --grant.ticks == 0))) grant = {};
            }
        }
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            auto& grant = breakwater[id];
            if (grant.protection.recipient &&
                (!resistanceField || gPlayState->roomCtx.status || gPlayState->transitionTrigger ||
                 gPlayState->transitionMode || !LiveBreakwater(gPlayState, id, grant) ||
                 (resistanceTick && frame != grant.protection.frame && --grant.protection.ticks == 0))) grant = {};
        }
        if (gSaveContext.ship.tesseractEnabled && !fieldActive) {
            for (Fighter* f : active) {
                if (f) {
                    Cancel(*f);
                    ClearMastery(*f);
                }
            }
        }
    });
    gi->RegisterGameHook<GameInteractor::OnPlayDestroy>([] {
        TesseractGear::ClearFirstThrough();
        TesseractGear::ClearRuneplated();
        watchfulFriend = {};
        shieldRelayGrants.fill({});
        shieldRelayHits.clear();
        cityWallGrants.fill({});
        hammersong = {};
        lightReturns = {};
        relayCleave = {};
        circleGuard = {};
        wardensAnswer = {};
        markedFocusReveals.clear();
        dawnRelayMarks.clear();
        markedFocusHits.clear();
        markedFocusCasts.fill({});
        guardbrand = {};
        guardbrandCounter = {};
        if (!faintlightReveals.empty()) {
            faintlightReveals.clear();
            NameTag_RemoveAllByTag(FaintlightTag);
        }
        steadyAlly = {};
        borrowedCourage.fill({});
        carefulReviveWard = {};
        leadFlankSequences.clear();
        sharedTorchReveals.clear();
        sharedTorchWards.fill({});
        counterspellWards.clear();
        woundKnot.fill({});
        wardingBell.fill({});
        safePassage.fill({});
        fieldResistanceTick = 0;
        breakwater.fill({});
        elementalHits.fill({});
        std::fill_n(active, TESS_RECRUIT_COUNT, nullptr);
        marks.clear();
        warnedWindups.clear();
    });
}
static RegisterShipInitFunc registerFieldCompanions(Register);
} // namespace

void Tesseract_PoseZoraEscort(SkelAnime& skeleton, float scale, float distance, float& phase, float& step) {
    if (skeleton.limbCount == 20) {
        PoseZoraKokiriStride(skeleton.jointTable, ZoraRig, scale, distance, phase, step);
    }
}

bool Tesseract_NativeGuardProjectile(PlayState* play, const Collider* attack) {
    return attack && attack->actor && NativeGuardProjectile(play, attack);
}

extern "C" bool Tesseract_LeadShieldBurnReceipt(PlayState* play, const Player* player) {
    if (!FieldActive(play) || player != GET_PLAYER(play) || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_NONE) != &player->actor || player->currentShield != PLAYER_SHIELD_NONE) return false;
    const auto& shield = player->shieldQuad;
    const Collider* attack = shield.info.acHit;
    const ColliderInfo* element = shield.info.acHitInfo;
    const Actor* threat = attack ? attack->actor : nullptr;
    if (!threat || threat->init || !threat->update ||
        (threat->room >= 0 && threat->room != play->roomCtx.curRoom.num) ||
        shield.base.actor != &player->actor || shield.base.ac != threat ||
        (shield.base.acFlags & (AC_HARD | AC_HIT | AC_BOUNCED)) != (AC_HARD | AC_HIT | AC_BOUNCED) ||
        (shield.info.bumperFlags & BUMP_HIT) == 0 ||
        (attack->atFlags & (AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED)) != (AT_TYPE_ENEMY | AT_HIT | AT_BOUNCED) ||
        attack->at != &player->actor || !element || element->toucher.effect != HIT_SPECIAL_EFFECT_FIRE ||
        element->atHit != &shield.base || element->atHitInfo != &shield.info) return false;
    return true;
}

extern "C" void Tesseract_CityWallShieldBroken(PlayState* play, Player* player) {
    if (!Tesseract_LeadShieldBurnReceipt(play, player)) return;
    Tesseract_HeroArmPriceOfArmor(play, player);
    Tesseract_HeroArmBreachworn(play, player);

    const u32 copy = TesseractGear::WornCityWallCopy();
    if (!copy) return;

    for (u8 id : CityWallRecipients) {
        Actor* ally = LivingAlly(play, id);
        if (!ally || !CityWallAdjacent(play, player->actor, *ally)) continue;
        cityWallGrants[id] = { &player->actor, ally, copy, play->gameplayFrames, gSaveContext.ship.tesseract.cycle,
                               gSaveContext.fileNum, play->sceneNum, play->roomCtx.curRoom.num };
    }
}

int Tesseract_TakeCityWallGuard(PlayState* play, u8 fighter, Actor& recipient) {
    if (fighter >= TESS_RECRUIT_COUNT || !FieldActive(play)) return 0;
    auto& grant = cityWallGrants[fighter];
    if (grant.recipient != &recipient || !LiveCityWall(play, fighter, grant) ||
        !CityWallAdjacent(play, *grant.wearer, recipient)) return 0;
    grant = {};
    return TesseractGear::CityWallGuardTicks;
}

void Tesseract_InvalidateCityWall(u32 copy) {
    for (u8 id : CityWallRecipients) {
        auto& grant = cityWallGrants[id];
        if (grant.copy == copy) grant = {};
    }
}

// Resolve only after all receivers have run. A native shield bounce owns the projectile.
void Tesseract_StopGuardProjectile(const Collider* attack) {
    if (!(attack->atFlags & AT_BOUNCED)) {
        const_cast<Collider*>(attack)->atFlags &= ~(AT_ON | AT_TYPE_ENEMY);
        Actor* threat = const_cast<Actor*>(attack->actor);
        if (threat->id == ACTOR_EN_ANUBICE_FIRE) {
            auto& fire = *reinterpret_cast<EnAnubiceFire*>(threat);
            fire.unk_15A = 0;
            threat->velocity = {};
        } else {
            Actor_Kill(threat);
        }
    }
}

extern "C" void Tesseract_BeginRelayCollision(PlayState* play) {
    shieldRelayHits.clear();
    for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
        auto& grant = shieldRelayGrants[id];
        if (grant.copy && !LiveShieldRelay(play, id, grant)) grant = {};
    }
    auto& relay = relayCleave;
    if (relay.phase != RelayPhase::Cleave && relay.phase != RelayPhase::Single) return;
    // Freeze flash can advance gameplayFrames while preserving the AT list. Bind to
    // the first real damage pass, then accept only its matching native HP updates.
    const auto* owner = active[TESS_RECRUIT_BIGGORON];
    const auto& ctx = play->colChkCtx;
    if (relay.resolving || !owner || &owner->actor != relay.owner || relay.slot >= ctx.colATCount ||
        ctx.colAT[relay.slot] != &owner->attack.base || !LiveRelayCleave(play)) {
        relay = {};
        return;
    }
    relay.resolving = true;
    relay.frame = play->gameplayFrames;
}

extern "C" void Tesseract_ObserveFirstThroughCleave(PlayState* play, const Collider* attack) {
    auto& cleave = firstThroughCleave;
    const auto* f = active[TESS_RECRUIT_BIGGORON];
    if (!cleave.scope.owner || cleave.observed || !f || attack != &f->attack.base ||
        attack->actor != cleave.scope.owner || !(attack->atFlags & AT_BOUNCED) ||
        cleave.scope.frame != play->gameplayFrames || !LiveFirstThroughScope(play, cleave.scope) ||
        !FirstThroughEligibleCleave(*f)) return;
    cleave.observed = true;
    const auto& ctx = play->colChkCtx;
    if (cleave.slot >= ctx.colATCount || ctx.colAT[cleave.slot] != attack ||
        std::count(ctx.colAT, ctx.colAT + ctx.colATCount, attack) != 1) return;
    size_t count = 0;
    for (s32 i = 0; i < ctx.colACCount; ++i) {
        const auto* receiver = ctx.colAC[i];
        Actor* actor = receiver ? receiver->actor : nullptr;
        if (!actor || actor->id != ACTOR_EN_TEST ||
            receiver != &reinterpret_cast<const EnTest*>(actor)->shieldCollider.base ||
            !FirstThroughShield(play, *f, actor) ||
            std::find(cleave.shields.begin(), cleave.shields.end(), actor) != cleave.shields.end()) continue;
        if (count == cleave.shields.size()) {
            cleave.shields = {};
            return;
        }
        cleave.shields[count++] = actor;
    }
}

void TesseractGear::ClearFirstThrough() {
    firstThroughCleave = {};
    firstThroughWindow = {};
    firstThroughDebits.clear();
}

void TesseractGear::ClearRelayCleave() {
    relayCleave = {};
}

void TesseractGear::ClearDeepAnchor() {
    if (auto* ruto = active[TESS_RECRUIT_RUTO]) ruto->deepAnchor = {};
}

void TesseractGear::ClearRipplingLine() {
    if (auto* ruto = active[TESS_RECRUIT_RUTO]) ruto->ripplingCopy = 0;
}

extern "C" void Tesseract_ProjectileMovedTether(PlayState* play, const Actor* source, Actor* foe, const Vec3f* from) {
    const auto* ruto = active[TESS_RECRUIT_RUTO];
    if (!ruto || !ruto->ripplingCopy || !source || !source->update || !foe || !from ||
        (from->x == foe->world.pos.x && from->y == foe->world.pos.y && from->z == foe->world.pos.z)) return;
    if (source->id == ACTOR_ARMS_HOOK) {
        if (source->parent != &GET_PLAYER(play)->actor || source->child) return;
    } else if (source->id == ACTOR_EN_ARROW) {
        const auto& arrow = *reinterpret_cast<const EnArrow*>(source);
        if (source->parent || !(arrow.collider.base.atFlags & AT_TYPE_PLAYER)) return;
        if (arrow.isSariaArrow) {
            const Actor* owner = Tesseract_SariaArrowOwner(source);
            if (!owner || owner != LivingAlly(play, TESS_RECRUIT_SARIA)) return;
        } else if (!Tesseract_HeroOwnsArrowHit(&arrow.collider.base, &arrow.collider.info)) {
            return;
        }
    } else {
        return;
    }
    OpenRipplingLine(play, foe);
}

void Tesseract_HeavyCheckMoved(PlayState* play, Actor& darunia, Actor& foe) {
    if (LivingAlly(play, TESS_RECRUIT_DARUNIA) == &darunia) OpenRipplingLine(play, &foe);
}

bool Tesseract_CancelRutoTether(PlayState* play, const Actor* target) {
    auto* ruto = active[TESS_RECRUIT_RUTO];
    if (!ruto || !target || !FieldActive(play) || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_RUTO) != &ruto->actor) return false;

    // Only an earlier tether can snap. Double Tether's other mark keeps its own opening and shared deadline.
    const u32 age = play->gameplayFrames - ruto->tetherFrame;
    if (!age || age > ruto->tetherWindow) return false;
    for (size_t i = 0; i < ruto->tethered.size(); ++i) {
        if (ruto->tethered[i] != target) continue;
        ruto->tethered[i] = nullptr;
        ruto->rippleFrom[i] = 0;
        return true;
    }
    return false;
}

void TesseractGear::ClearStolenTime() {
    if (auto* ruto = active[TESS_RECRUIT_RUTO]) ruto->stolenTime = {};
}

void TesseractGear::ClearGuardDrawbacks() {
    if (auto* nabooru = active[TESS_RECRUIT_NABOORU]) nabooru->guardDrawback = {};
}

void TesseractGear::ClearKeptVow() {
    if (auto* nabooru = active[TESS_RECRUIT_NABOORU]) nabooru->keptVow = {};
}

void TesseractGear::ClearDuskThread() {
    if (auto* impa = active[TESS_RECRUIT_IMPA]) impa->duskThread = {};
}

s16 Tesseract_UseDuskThread(PlayState* play, const Actor* target) {
    auto* impa = active[TESS_RECRUIT_IMPA];
    if (!impa || !target || impa->duskThread.target != target || impa->down || !FieldActive(play) ||
        Tesseract_TrialRunning() || play->gameplayFrames - impa->duskThread.frame > 45u ||
        LivingAlly(play, TESS_RECRUIT_IMPA) != &impa->actor || !ShadowPassTarget(play, target) ||
        impa->duskThread.copy != TesseractGear::WornDuskThreadCopy()) return 0;
    impa->duskThread = {};
    return 192;
}

void TesseractGear::ClearOathweight() {
    if (auto* wearer = active[TESS_RECRUIT_IMPA]) wearer->oathweight = {};
}

void TesseractGear::ClearWardNeedle() {
    if (auto* sheik = active[TESS_RECRUIT_SHEIK]) sheik->wardNeedleShotCopy = 0;
    ClearWardNeedleTarget();
}

void TesseractGear::ClearCrazegrip() {
    if (auto* wearer = active[TESS_RECRUIT_SHEIK]) wearer->crazegrip = {};
}

void TesseractGear::InvalidateAnsweredCallCopy(u32 copy) {
    if (auto* ruto = active[TESS_RECRUIT_RUTO]; ruto && ruto->answeredCall.copy == copy) {
        ruto->answeredCall = {};
    }
}

int Tesseract_BreakwaterResistance(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity) {
    if (fighter >= TESS_RECRUIT_COUNT || affinity == TESS_AFFINITY_PHYSICAL || !FieldActive(play) ||
        Tesseract_TrialRunning()) return 0;
    auto& grant = breakwater[fighter];
    return grant.protection.recipient == recipient && grant.affinity == affinity &&
                   grant.protection.frame != play->gameplayFrames && LiveBreakwater(play, fighter, grant)
               ? TesseractGear::BreakwaterResistancePercent : 0;
}

static RecruitProtection* FindMixture(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity) {
    if (fighter >= TESS_RECRUIT_COUNT || affinity == TESS_AFFINITY_PHYSICAL) return nullptr;
    if (Fighter* scientist = active[TESS_RECRUIT_LAKESIDE_SCIENTIST]) {
        for (auto& mixture : scientist->recruitProtection) {
            if (mixture.id == fighter && mixture.ally == recipient && mixture.affinity == affinity &&
                AidProtectionLive(play, *scientist, mixture)) return &mixture;
        }
    }
    return nullptr;
}

int Tesseract_MixtureResistance(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity) {
    const auto* mixture = FindMixture(play, fighter, recipient, affinity);
    return mixture ? mixture->resistance : 0;
}

static void CreditMixture(RecruitProtection& mixture) {
    Tesseract_RecordContribution(TESS_RECRUIT_LAKESIDE_SCIENTIST, TESS_OUTCOME_SUPPORT);
    mixture.credited = true;
}

void Tesseract_NoteMixtureProtection(PlayState* play, u8 fighter, const Actor* recipient, u8 affinity,
                                    const Collider* attack) {
    auto* mixture = FindMixture(play, fighter, recipient, affinity);
    if (!mixture || mixture->credited || mixture->paid) return;
    if (!attack) {
        CreditMixture(*mixture);
        return;
    }
    // A Mixture lasts its full duration. Its contact only identifies a pending credit.
    mixture->contact = attack;
    mixture->contactFrame = play->gameplayFrames;
}

void Tesseract_ConfirmMixtureProtection(PlayState* play, u8 fighter, const Collider& receiver,
                                       const ColliderInfo& hit) {
    const Collider* attack = hit.acHit;
    if (!attack || !attack->actor || !hit.acHitInfo || receiver.ac != attack->actor ||
        (attack->atFlags & (AT_TYPE_ENEMY | AT_BOUNCED)) != AT_TYPE_ENEMY ||
        (receiver.acFlags & (AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) ||
        (hit.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;
    if (Fighter* scientist = active[TESS_RECRUIT_LAKESIDE_SCIENTIST]) {
        for (auto& mixture : scientist->recruitProtection) {
            if (mixture.id == fighter && mixture.ally == receiver.actor && mixture.contact == attack &&
                mixture.contactFrame == play->gameplayFrames && !mixture.credited && !mixture.paid &&
                AidProtectionLive(play, *scientist, mixture)) {
                CreditMixture(mixture);
                return;
            }
        }
    }
}

void TesseractGear::InvalidateShelteredFlameCopy(u32 copy) {
    if (!copy) return;
    for (auto& grant : breakwater) {
        if (grant.shelteredCopy == copy) RemoveShelteredFlame(grant);
    }
}

void Tesseract_InvalidateBreakwater(u32 copy) {
    for (auto& grant : breakwater) {
        if (grant.copy == copy) grant = {};
    }
    for (u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_RUTO }) {
        if (active[id] && active[id]->spellWard.breakwaterCopy == copy) active[id]->spellWard.breakwaterCopy = 0;
    }
}

void Tesseract_ClearBreakwater(u8 fighter) {
    if (fighter >= TESS_RECRUIT_COUNT) return;
    breakwater[fighter] = {};
    for (auto& grant : breakwater) {
        if (grant.casterId == fighter) grant = {};
    }
    if (active[fighter]) active[fighter]->spellWard.breakwaterCopy = 0;
}

void TesseractGear::ClearRuneplated() {
    runeplated = {};
    runeHit = {};
}

int Tesseract_RuneplatedResistance(PlayState* play, u8 fighter, const Actor* recipient,
                                 const ColliderInfo* body) {
    return fighter == TESS_RECRUIT_NABOORU && runeplated.copy &&
           FieldResistanceActive(play, fighter, recipient, runeplated.protection) && LiveRuneplated(play) &&
           (!body || RuneplatedBody(play, *recipient, *body))
               ? TesseractGear::RuneplatedResistancePercent : 0;
}

// These encounter elements are already resisted before the native body damage is accumulated.
void Tesseract_RuneplatedElement(PlayState* play, Actor* target, const Collider* attack, u8 physical) {
    const auto copy = TesseractGear::WornRuneplatedCopy();
    if (copy && target && target == LivingAlly(play, TESS_RECRUIT_NABOORU)) {
        runeHit = { attack, nullptr, play->gameplayFrames, copy, 0, physical };
    }
}

void Tesseract_RuneplatedSpellLoss(PlayState* play, Actor* target) {
    const auto copy = TesseractGear::WornRuneplatedCopy();
    if (!copy || !FieldActive(play) || Tesseract_TrialRunning() || !target ||
        target != LivingAlly(play, TESS_RECRUIT_NABOORU)) return;
    runeplated = { { target, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::RuneplatedTicks },
                   copy, play->sceneNum };
}

// The caller has verified a fresh timed guard and reciprocal native shield bounce.
// At most one unspent, individually assigned ward wins, in the order below.
void Tesseract_BorrowedShieldGuard(PlayState* play) {
    const u32 copy = TesseractGear::WornBorrowedShieldCopy();
    if (!copy || !FieldActive(play) || Tesseract_TrialRunning()) return;
    Actor* lead = LivingAlly(play, TESS_RECRUIT_NONE);
    if (!lead) return;
    const auto extend = [&](BorrowedShieldGrant& grant) {
        if (grant.copy != copy || grant.extended || grant.frame == play->gameplayFrames ||
            grant.room != play->roomCtx.curRoom.num) return false;
        grant.extended = true;
        return true;
    };
    const auto protect = [&](Fighter& caster, AllyWard& ward) {
        const auto& charge = ward.charges[0];
        const u8 id = caster.kit->id;
        if (ward.aegis || !WardChargeActive(ward, charge) || charge.id != TESS_RECRUIT_NONE ||
            charge.ally != lead || charge.pending || charge.contact || LivingAlly(play, id) != &caster.actor ||
            caster.actor.room != play->roomCtx.curRoom.num) return false;
        if (id == TESS_RECRUIT_NABOORU) {
            if (!EquippedArtifact(id, ArtifactEffect::SolarAegis)) return false;
        } else {
            TesseractFighterSheet sheet{};
            if ((id == TESS_RECRUIT_NAVI && !VisibleInRoom(play, GET_PLAYER(play)->naviActor)) ||
                NearbyWardAlly(play, caster, TESS_RECRUIT_NONE, sheet) != lead) return false;
        }
        if (!extend(ward.borrowed)) return false;
        ward.ticks += TesseractGear::BorrowedShieldTicks;
        return true;
    };
    if (auto* f = active[TESS_RECRUIT_RAURU]; f && protect(*f, f->spellWard)) return;
    if (auto* f = active[TESS_RECRUIT_NAVI]; f && protect(*f, f->naviWard)) return;
    if (auto* f = active[TESS_RECRUIT_NABOORU]; f && protect(*f, f->solarWard)) return;

    auto& answer = wardensAnswer;
    if (answer.protection.recipient == lead && answer.recipient == TESS_RECRUIT_NONE &&
        answer.protection.ticks && answer.hitFrame != play->gameplayFrames && LiveWardensAnswer(play) &&
        extend(answer.borrowed)) {
        answer.protection.ticks = static_cast<u8>(answer.protection.ticks + TesseractGear::BorrowedShieldTicks);
        return;
    }
    auto& torch = sharedTorchWards[TESS_RECRUIT_NONE];
    if (torch.grant.recipient == lead && !torch.contact &&
        LiveSharedTorchWard(play, TESS_RECRUIT_NONE, torch, TesseractGear::WornSharedTorchCopy())) {
        extend(torch.borrowed);
    }
}

void Tesseract_ClearBorrowedShield(u8 fighter, bool gearOnly) {
    // Removing the copy also cancels unspent eligibility. Preserve any base time left.
    constexpr int bonus = TesseractGear::BorrowedShieldTicks;
    const auto clear = [](AllyWard& ward) {
        if (ward.borrowed.extended) {
            if (ward.ticks <= bonus) ward = {};
            else ward.ticks -= bonus;
        }
        ward.borrowed = {};
    };
    const bool all = fighter == TESS_RECRUIT_NONE;
    if (all || fighter == TESS_RECRUIT_NAVI) {
        auto& torch = sharedTorchWards[TESS_RECRUIT_NONE];
        torch.borrowed = {};
        if (auto* f = active[TESS_RECRUIT_NAVI]; f && !gearOnly) clear(f->naviWard);
    }
    if (all || fighter == TESS_RECRUIT_RAURU) {
        if (auto* f = active[TESS_RECRUIT_RAURU]) clear(f->spellWard);
    }
    if (all || fighter == TESS_RECRUIT_NABOORU) {
        if (auto* f = active[TESS_RECRUIT_NABOORU]) clear(f->solarWard);
        if (gearOnly) return;
        if (wardensAnswer.borrowed.extended) {
            auto& ticks = wardensAnswer.protection.ticks;
            if (ticks <= bonus) wardensAnswer = {};
            else ticks = static_cast<u8>(ticks - bonus);
        }
        wardensAnswer.borrowed = {};
    }
}

void TesseractGear::ClearWardensAnswer() {
    if (auto* f = active[TESS_RECRUIT_NABOORU]) {
        f->answerGuardCopy = 0;
        if (f->circleReply.spell) f->circleReply = {};
    }
    wardensAnswer = {};
}

void Tesseract_ClearWardensAnswer(u8 fighter) {
    if (fighter == TESS_RECRUIT_NABOORU) TesseractGear::ClearWardensAnswer();
    else if (wardensAnswer.recipient == fighter) wardensAnswer = {};
}

// Called only for the native magic component. A null attack denotes Last Cinder's direct Fire tick.
int Tesseract_WardensAnswerResistance(PlayState* play, u8 fighter, const Actor* target, const Collider* attack) {
    auto& grant = wardensAnswer;
    if (!grant.copy || fighter != grant.recipient || target != grant.protection.recipient ||
        !FieldActive(play) || play->gameplayFrames == grant.protection.frame || !LiveWardensAnswer(play) ||
        (attack && (!attack->actor || !(attack->atFlags & AT_TYPE_ENEMY) ||
                    (!fighter && (GET_PLAYER(play)->shieldQuad.base.acFlags & AC_BOUNCED))))) return 0;
    if (grant.attack && grant.hitFrame == play->gameplayFrames) return 0; // One body contact, including split damage.
    grant.attack = attack;
    grant.hitFrame = play->gameplayFrames;
    return TesseractGear::WardensAnswerResistancePercent;
}

void Tesseract_SpendWardensAnswer(PlayState* play, const Actor* target, const Collider* attack) {
    const auto& grant = wardensAnswer;
    if (grant.copy && target == grant.protection.recipient && grant.attack == attack &&
        grant.hitFrame == play->gameplayFrames) wardensAnswer = {};
}

void TesseractGear::ClearCircleGuard() {
    if (auto* f = active[TESS_RECRUIT_NABOORU]) f->circleReply = {};
    circleGuard = {};
}

int Tesseract_WatchfulFriendResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    return watchfulFriend.copy && fighter < TESS_RECRUIT_COUNT &&
           FieldResistanceActive(play, fighter, recipient, watchfulFriend.allies[fighter].ward) &&
           LiveWatchfulFriend(play) ? TesseractGear::WatchfulFriendResistancePercent : 0;
}

void Tesseract_ClearShieldRelay(u8 fighter) {
    if (fighter == TESS_RECRUIT_NABOORU) {
        if (auto* nabooru = active[fighter]) nabooru->shieldStance.shieldRelayCopy = 0;
        shieldRelayGrants.fill({});
    } else if (fighter < TESS_RECRUIT_COUNT) {
        shieldRelayGrants[fighter] = {};
    }
}

void TesseractGear::InvalidateForgeRingCopy(u32 copy) {
    if (auto* f = active[TESS_RECRUIT_NABOORU]) {
        if (f->forgeRing.guardCopy == copy || f->forgeRing.earnedCopy == copy) f->forgeRing = {};
        if (f->shieldStance.forgeRingCopy == copy) f->shieldStance.forgeRingCopy = 0;
    }
}

s32 Tesseract_ForgeRingArmor(PlayState* play, u8 fighter, const Actor* target) {
    auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || !target || !f->shieldStance.forgeRingCopy || !f->shieldStance.ticks ||
        f->action != TESS_ACTION_L70 || !f->guarding || !ForgeRingLive(play, *f)) return 0;
    const auto& stance = f->shieldStance;
    const auto* ally = fighter == TESS_RECRUIT_NONE ? stance.forgeRingLead :
                       fighter == stance.forgeRingPeerId ? stance.forgeRingPeer : nullptr;
    if (ally != target || stance.forgeRingCopy != TesseractGear::WornForgeRingCopy()) return 0;
    TesseractFighterSheet sheet{};
    return NearbyWardAlly(play, *f, fighter, sheet) == target ? TesseractGear::ForgeRingBonus : 0;
}

void TesseractGear::InvalidateShieldRelayCopy(u32 copy) {
    if (auto* nabooru = active[TESS_RECRUIT_NABOORU];
        nabooru && nabooru->shieldStance.shieldRelayCopy == copy) {
        nabooru->shieldStance.shieldRelayCopy = 0;
    }
    for (auto& grant : shieldRelayGrants) {
        if (grant.copy == copy) grant = {};
    }
}

void Tesseract_ClearWatchfulFriend(u8 fighter) {
    if (fighter == TESS_RECRUIT_NABOORU) watchfulFriend = {};
    else if (fighter < TESS_RECRUIT_COUNT) watchfulFriend.allies[fighter] = {};
}

int Tesseract_CircleGuardResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    return fighter == TESS_RECRUIT_NABOORU && play &&
           FieldResistanceActive(play, fighter, recipient, circleGuard.protection) && LiveCircleGuard(play)
               ? TesseractGear::CircleGuardResistancePercent : 0;
}

int Tesseract_LightReturnsResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    return recipient && fighter == lightReturns.recipient && lightReturns.protection.recipient == recipient &&
           play && FieldActive(play) && play->gameplayFrames != lightReturns.protection.frame && LiveLightReturns(play)
               ? TesseractGear::LightReturnsResistancePercent : 0;
}

int Tesseract_GuardedThoughtResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    if (fighter != TESS_RECRUIT_NABOORU || !recipient) return 0;
    const auto* f = active[TESS_RECRUIT_NABOORU];
    if (!f || &f->actor != recipient || f->windup <= 0 || !f->signature || !f->target ||
        !FieldActive(play) || Tesseract_TrialRunning() || LivingAlly(play, fighter) != recipient) return 0;
    // Fire installs Sun Mirror after its own windup, even if an older guard is still up.
    if (f->burst) {
        if (f->action != TESS_ACTION_SIGNATURE) return 0;
    } else if (f->action != TESS_ACTION_SIGNATURE && f->action != TESS_ACTION_L10 &&
               f->action != TESS_ACTION_L25 && f->action != TESS_ACTION_PERSONAL &&
               f->action != TESS_ACTION_MASTERY) {
        return 0;
    }
    return IsGuardTechnique(*f) ? TesseractGear::GuardedThoughtBonus() : 0;
}

void Tesseract_InvalidateLightReturns(u32 copy) {
    if (lightReturns.copy == copy) lightReturns = {};
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->lightReturnsCastCopy == copy) {
        rauru->lightReturnsCastCopy = 0;
        rauru->lightReturnsBubble = nullptr;
    }
}

void Tesseract_InvalidateMarkedFocusCopy(u32 copy) {
    if (guardbrand.copy == copy) guardbrand = {};
    if (guardbrandCounter.copy == copy) guardbrandCounter = {};
    std::erase_if(dawnRelayMarks, [copy](const DawnRelayMark& mark) { return mark.copy == copy; });
    if (!copy) return;
    for (auto& cast : markedFocusCasts) if (cast.copy == copy) cast = {};
    std::erase_if(markedFocusReveals, [copy](const MarkedFocusReveal& mark) { return mark.copy == copy; });
}

int Tesseract_WardingBellResistance(PlayState* play, u8 fighter, const Actor* target) {
    return fighter < TESS_RECRUIT_COUNT && FieldResistanceActive(play, fighter, target, wardingBell[fighter])
               ? TesseractGear::WardingBellResistance : 0;
}

int Tesseract_SafePassageResistance(PlayState* play, u8 fighter, const Actor* target) {
    return fighter < TESS_RECRUIT_COUNT && FieldResistanceActive(play, fighter, target, safePassage[fighter])
               ? TesseractGear::SafePassageResistance : 0;
}

int Tesseract_HeldLineResistance(PlayState* play, u8 fighter, const Actor* target) {
    if (fighter != TESS_RECRUIT_NABOORU || !TesseractGear::WornHeldLine() || !FieldActive(play) ||
        Tesseract_TrialRunning()) return 0;
    auto* nabooru = active[TESS_RECRUIT_NABOORU];
    if (!nabooru || &nabooru->actor != target || LivingAlly(play, fighter) != target || nabooru->burst ||
        nabooru->action != TESS_ACTION_L70 || !nabooru->guarding ||
        !Tesseract_CanUseTechnique(fighter, TESS_ACTION_L70)) return 0;

    const auto& stance = nabooru->shieldStance;
    for (const auto& charge : stance.charges) {
        if (!WardChargeActive(stance, charge) || charge.ally == target || charge.pending || charge.contact) continue;
        TesseractFighterSheet sheet{};
        if (NearbyWardAlly(play, *nabooru, charge.id, sheet) == charge.ally) {
            return TesseractGear::HeldLineReduction;
        }
    }
    return 0;
}

extern "C" void Tesseract_RecordWoundKnot(PlayState* play, u8 fighter, const Collider* body,
                                         const ColliderInfo* hit, s32 loss) {
    if (loss <= 0 || fighter >= TESS_RECRUIT_COUNT || !FieldActive(play) || Tesseract_TrialRunning() ||
        !body || !hit || !AcceptedGearBodyHit(*body, *hit)) return;
    const bool sundering = Tesseract_IsSunderingDive(play, hit->acHit, hit->acHitInfo);
    if (loss < TesseractGear::WoundKnotThreshold && !sundering) return;
    if (const u32 copy = TesseractGear::WornWoundKnotCopy(fighter)) {
        auto& grant = woundKnot[fighter];
        if (sundering && grant.copy == copy &&
            GearDefenseActive(play, fighter, body->actor, grant, TesseractGear::WoundKnotTicks)) {
            if (!grant.sundered) {
                grant.sundered = true;
                Tesseract_CreatureTell(play, hit->acHit->actor);
                Spark(play, body->actor->focus.pos, { 215, 144, 93, 255 });
            }
            // Keep the original deadline even when this hit meets the normal renewal threshold.
            return;
        }
        if (loss < TesseractGear::WoundKnotThreshold) return;
        grant = { body->actor, play->gameplayFrames, copy, play->roomCtx.curRoom.num, fighter };
        if (!LiveGearDefense(play, fighter, grant, TesseractGear::WoundKnotTicks)) grant = {};
    }
}

s32 Tesseract_WoundKnotArmor(PlayState* play, u8 fighter, const Actor* target) {
    if (fighter >= TESS_RECRUIT_COUNT) return 0;
    const auto& grant = woundKnot[fighter];
    if (!GearDefenseActive(play, fighter, target, grant, TesseractGear::WoundKnotTicks) ||
        TesseractGear::WornWoundKnotCopy(fighter) != grant.copy) return 0;
    return grant.sundered ? 10 : TesseractGear::WoundKnotResistance;
}

s16 Tesseract_PartyHitGearRecovery(PlayState* play, u8 fighter, const Collider& body, const ColliderInfo& hit, s32 loss) {
    Tesseract_RecordWoundKnot(play, fighter, &body, &hit, loss);
    if (!CanReceiveBorrowedCourage(fighter)) return 16;
    const auto& courage = borrowedCourage[fighter];
    return GearDefenseActive(play, fighter, body.actor, courage, TesseractGear::BorrowedCourageTicks) &&
                   TesseractGear::WornBorrowedCourageCopy(courage.wearer) == courage.copy &&
                   AcceptedGearBodyHit(body, hit) ? 8 : 16;
}

void TesseractGear::InvalidateQuietLensCopy(u32 copy) {
    for (const u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_NAVI }) {
        if (auto* fighter = active[id]; fighter && fighter->quietLens.copy == copy) {
            fighter->quietLens = {};
        }
    }
}

void TesseractGear::InvalidateSharedBreathCopy(u32 copy) {
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->sharedBreath.copy == copy) {
        rauru->sharedBreath = {};
    }
}

void TesseractGear::InvalidateCinderBankCopy(u32 copy) {
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru &&
        (rauru->cinderBank.bankedCopy == copy || rauru->cinderBank.shotCopy == copy)) {
        rauru->cinderBank = {};
    }
}

void TesseractGear::InvalidateMeasuredStormCopy(u32 copy) {
    if (auto* navi = active[TESS_RECRUIT_NAVI]; navi && navi->naviWard.measuredStorm.copy == copy) {
        navi->naviWard.measuredStorm = {};
    }
}

void TesseractGear::InvalidateSharedWellCopy(u32 copy) {
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->sharedWell.copy == copy) {
        rauru->sharedWell = {};
    }
}

void Tesseract_ClearSharedWell(u8 fighter) {
    if (auto* rauru = active[TESS_RECRUIT_RAURU]; rauru && rauru->sharedWell.ticks &&
        (fighter == TESS_RECRUIT_RAURU || rauru->sharedWell.recipientId == fighter)) {
        rauru->sharedWell = {};
    }
}

void Tesseract_ClearGearDefense(u8 fighter) {
    if (auto* f = active[TESS_RECRUIT_NABOORU]) {
        if (fighter == TESS_RECRUIT_NABOORU) {
            f->forgeRing = {};
            f->shieldStance.forgeRingCopy = 0;
        } else if (fighter == TESS_RECRUIT_NONE) {
            f->shieldStance.forgeRingLead = nullptr;
        } else if (fighter == f->shieldStance.forgeRingPeerId) {
            f->shieldStance.forgeRingPeer = nullptr;
        }
    }
    if (fighter < TESS_RECRUIT_COUNT) cityWallGrants[fighter] = {};
    Tesseract_ForgetRookVictim(fighter);
    if (fighter == TESS_RECRUIT_DARUNIA) TesseractGear::ClearHeldSpark();
    if (fighter == TESS_RECRUIT_DARUNIA) TesseractGear::ClearMendedShield();
    Tesseract_ClearBorrowedShield(fighter);
    Tesseract_ClearWatchfulFriend(fighter);
    Tesseract_ClearShieldRelay(fighter);
    Tesseract_ClearHammersong(fighter);
    Tesseract_ClearWardensAnswer(fighter);
    if (fighter == TESS_RECRUIT_SARIA) TesseractGear::ClearOverwatcher();
    if (fighter == TESS_RECRUIT_NABOORU) TesseractGear::ClearCircleGuard();
    if (fighter == TESS_RECRUIT_NABOORU) TesseractGear::ClearRuneplated();
    if (fighter == TESS_RECRUIT_RAURU || fighter == lightReturns.recipient) lightReturns = {};
    if (fighter == TESS_RECRUIT_RAURU && active[fighter]) {
        active[fighter]->lightReturnsCastCopy = 0;
        active[fighter]->lightReturnsBubble = nullptr;
    }
    if (fighter == TESS_RECRUIT_NAVI) dawnRelayMarks.clear();
    if (fighter == TESS_RECRUIT_NABOORU) TesseractGear::ClearGuardDrawbacks();
    if (fighter == TESS_RECRUIT_NABOORU) TesseractGear::ClearKeptVow();
    if (fighter == TESS_RECRUIT_IMPA) TesseractGear::ClearOathweight();
    if (fighter == TESS_RECRUIT_IMPA) TesseractGear::ClearDuskThread();
    if (fighter == TESS_RECRUIT_SHEIK) TesseractGear::ClearWardNeedle();
    if (fighter == TESS_RECRUIT_SHEIK) TesseractGear::ClearCrazegrip();
    Tesseract_ClearSharedWell(fighter);
    if (fighter == TESS_RECRUIT_BIGGORON) {
        TesseractGear::ClearRelayCleave();
        TesseractGear::ClearFirstThrough();
    }
    if (fighter == TESS_RECRUIT_RUTO && active[fighter]) {
        active[fighter]->answeredCall = {};
        TesseractGear::ClearRipplingLine();
        TesseractGear::ClearStolenTime();
    }
    Tesseract_ClearBreakwater(fighter);
    Tesseract_ClearRescueLineGrip(fighter);
    if (fighter == TESS_RECRUIT_NABOORU) Tesseract_InvalidateRedoubt();
    if (carefulReviveWard.recipient == fighter) carefulReviveWard = {};
    sharedTorchWards[fighter] = {};
    if (fighter == TESS_RECRUIT_NAVI) {
        sharedTorchReveals.clear();
        sharedTorchWards.fill({});
    }
    if (fighter == TESS_RECRUIT_SHEIK) counterspellWards.clear();
    borrowedCourage[fighter] = {};
    woundKnot[fighter] = {};
}

bool Tesseract_FieldLightHit(const Collider* attack, const ColliderInfo* element) {
    // Area Light also registers through SubmitHit. Use the actual AC contact even after a freeze flash.
    if (!element || (element->toucher.dmgFlags != DMG_MAGIC_LIGHT && element->toucher.dmgFlags != DMG_ARROW_LIGHT)) {
        return false;
    }
    for (const u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_NAVI }) {
        const Fighter* caster = active[id];
        if (caster && attack == &caster->attack.base && element == &caster->attack.info &&
            attack->actor == &caster->actor) return true;
    }
    return false;
}

bool Tesseract_FieldLightShotYaw(PlayState* play, const Collider* attack, const ColliderInfo* element, s16* yaw) {
    // This is read during native AC damage, before ResolveHit or another cast updates the shot.
    for (const u8 id : { TESS_RECRUIT_RAURU, TESS_RECRUIT_NAVI }) {
        const Fighter* caster = active[id];
        if (!caster || attack != &caster->attack.base || element != &caster->attack.info) continue;

        const Vec3f& velocity = caster->velocity;
        if (!caster->lightShotContactFrame || caster->lightShotContactFrame != play->gameplayFrames ||
            std::hypot(velocity.x, velocity.z) <= 0.01f) return false;
        *yaw = Math_Atan2S(velocity.z, velocity.x);
        return true;
    }
    return false;
}

static bool LiveSheikNeedle(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    const auto* sheik = active[TESS_RECRUIT_SHEIK];
    return sheik && LivingAlly(play, TESS_RECRUIT_SHEIK) == &sheik->actor &&
           attack == &sheik->attack.base && element == &sheik->attack.info && attack->actor == &sheik->actor &&
           element->toucher.dmgFlags == sheik->kit->damage && sheik->strikeBearing == StrikeBearing::Projectile;
}

u32 TesseractGear::WardNeedleContact(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    const auto* sheik = active[TESS_RECRUIT_SHEIK];
    if (!sheik || !sheik->wardNeedleShotCopy || !LiveSheikNeedle(play, attack, element) ||
        sheik->wardNeedleShotCopy != WornWardNeedleCopy()) return 0;
    const auto& ctx = play->colChkCtx;
    for (s32 i = 0; i < ctx.colATCount; ++i) {
        if (ctx.colAT[i] == attack) return sheik->wardNeedleShotCopy;
    }
    return 0;
}

bool Tesseract_FieldStingturnNeedle(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    return LiveSheikNeedle(play, attack, element);
}

void Tesseract_CrazegripNeedleContact(PlayState* play, const Collider* attack, const ColliderInfo* element) {
    auto* sheik = active[TESS_RECRUIT_SHEIK];
    if (sheik && sheik->crazegrip.shotCopy && LiveSheikNeedle(play, attack, element)) {
        sheik->crazegrip.shotCopy = 0;
    }
}

bool Tesseract_FieldAttackBearing(PlayState* play, const Collider* attack, const ColliderInfo* element,
                                  const Actor* receiver, s16* bearing) {
    for (const Fighter* fighter : active) {
        if (!fighter || attack != &fighter->attack.base || element != &fighter->attack.info ||
            fighter->strikeBearingFrame != play->gameplayFrames) continue;
        Vec3f vector = fighter->strikeBearingVector;
        switch (fighter->strikeBearing) {
            case StrikeBearing::Melee: {
                Vec3f target = receiver->world.pos;
                if (Math_Vec3f_DistXZ(&target, &vector) <= 1.0f) return false;
                *bearing = Math_Vec3f_Yaw(&target, &vector);
                return true;
            }
            case StrikeBearing::Projectile:
                if (std::hypot(vector.x, vector.z) <= 0.01f) return false;
                *bearing = static_cast<s16>(Math_Atan2S(vector.z, vector.x) + 0x8000);
                return true;
            default:
                return false;
        }
    }
    return false;
}

u8 Tesseract_ExpansionTrialEvent(u8 fighter) {
    const Kit* kit = FindKit(fighter);
    if (!kit || !ExpansionRecruit(fighter)) return TESS_TRIAL_COMPANION_HIT;
    switch (kit->role) {
        case RecruitRole::Support: return TESS_TRIAL_COMPANION_SUPPORT;
        case RecruitRole::Guard: return TESS_TRIAL_BLOCK;
        default: return TESS_TRIAL_COMPANION_HIT;
    }
}

Actor* Tesseract_ActiveCompanion(u8 fighter, bool includeDowned) {
    if (fighter >= ARRAY_COUNT(active) || !Tesseract_IsInParty(fighter)) return nullptr;
    if (active[fighter] && active[fighter]->actor.update && (includeDowned || !active[fighter]->down)) {
        return &active[fighter]->actor;
    }
    return Tesseract_PilotAlly(fighter, includeDowned);
}

void Tesseract_EndTrialTechniques(u8 fighter) {
    TesseractGear::ClearFirstThrough();
    if (auto* navi = active[TESS_RECRUIT_NAVI]) navi->naviWard.measuredStorm = {};
    relayCleave = {};
    hammersong = {};
    TesseractGear::ClearWardensAnswer();
    leadFlankSequences.clear();
    sharedTorchReveals.clear();
    sharedTorchWards.fill({});
    steadyAlly = {};
    carefulReviveWard = {};
    counterspellWards.clear();
    borrowedCourage.fill({});
    woundKnot.fill({});
    wardingBell.fill({});
    breakwater.fill({});
    safePassage.fill({});
    if (fighter < ARRAY_COUNT(active) && active[fighter]) {
        auto& f = *active[fighter];
        Cancel(f);
        ClearMastery(f);
        f.recentBlock = f.recoverGuard = 0;
    }
}

static Actor* AdjacentDaruniaAlly(PlayState* play, Actor& darunia, u8& recipientId) {
    const auto& party = gSaveContext.ship.tesseract.activeParty;
    const u8 ids[] = { TESS_RECRUIT_NONE, party[0], party[1] };
    Vec3f from = darunia.world.pos;
    from.y += 36.0f;
    float closest = 70.0f;
    Actor* recipient = nullptr;
    for (u8 id : ids) {
        if (id == TESS_RECRUIT_DARUNIA || id == TESS_RECRUIT_NAVI) continue;
        Actor* ally = LivingAlly(play, id);
        if (!ally) continue;
        Vec3f to = ally->world.pos;
        to.y += 28.0f;
        const float distance = Math_Vec3f_DistXYZ(&from, &to);
        if (distance < closest && Clear(play, from, to)) {
            closest = distance;
            recipient = ally;
            recipientId = id;
        }
    }
    return recipient;
}

void Tesseract_SteadyDaruniaAlly(PlayState* play, Actor& darunia) {
    if (!FieldActive(play) || !Mastered(TESS_RECRUIT_DARUNIA) ||
        LivingAlly(play, TESS_RECRUIT_DARUNIA) != &darunia) {
        return;
    }
    u8 recipientId = TESS_RECRUIT_NONE;
    Actor* recipient = AdjacentDaruniaAlly(play, darunia, recipientId);
    if (recipient) {
        steadyAlly = { &darunia, recipient, play->gameplayFrames, recipientId };
        Spark(play, recipient->focus.pos, { 255, 165, 70, 255 });
    }
}

void Tesseract_HammersongBreak(PlayState* play, Actor& darunia) {
    if (!FieldActive(play) || Tesseract_TrialRunning() || LivingAlly(play, TESS_RECRUIT_DARUNIA) != &darunia) return;
    const u32 copy = TesseractGear::WornHammersongCopy();
    if (!copy) return;
    u8 id = TESS_RECRUIT_NONE;
    if (Actor* ally = AdjacentDaruniaAlly(play, darunia, id)) {
        hammersong = { { ally, play->gameplayFrames, play->roomCtx.curRoom.num, TesseractGear::HammersongTicks },
                       &darunia, copy, play->sceneNum, id, 0 };
        Spark(play, ally->focus.pos, { 255, 210, 94, 255 });
    }
}

void Tesseract_ClearHammersong(u8 fighter) {
    if (fighter == TESS_RECRUIT_DARUNIA || fighter == hammersong.recipient) hammersong = {};
}

int Tesseract_HammersongResistance(PlayState* play, u8 fighter, const Actor* recipient) {
    return recipient && hammersong.protection.recipient == recipient && hammersong.recipient == fighter &&
           FieldActive(play) && play->gameplayFrames != hammersong.protection.frame && LiveHammersong(play)
               ? TesseractGear::HammersongPercent : 0;
}

extern "C" const Actor* Tesseract_PeekLeadSteady(PlayState* play, u32* grantFrame) {
    if (!steadyAlly.source || !FieldActive(play) || !HasSteadyAlly(play, &GET_PLAYER(play)->actor)) return nullptr;
    if (grantFrame) *grantFrame = steadyAlly.frame;
    return steadyAlly.source;
}

extern "C" void Tesseract_ConsumeLeadSteady(PlayState* play, const Actor* source, u32 grantFrame) {
    if (play && play == gPlayState && source && steadyAlly.source == source && steadyAlly.frame == grantFrame &&
        steadyAlly.recipient == &GET_PLAYER(play)->actor) {
        steadyAlly = {};
    }
}

bool Tesseract_FieldCleaveBodyTakesDamage(const Collider* receiver) {
    const Actor* target = receiver->actor;
    return (receiver->acFlags & AC_HIT) && !(receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) &&
           target->freezeTimer <= 1 && !LeadOpeningBlocked(target) &&
           (target->id != ACTOR_EN_TITE || Tesseract_TektiteBodyTakesDamage(receiver));
}

u8 Tesseract_FieldFighterId(const Actor* actor) {
    for (u8 id = 1; id < TESS_RECRUIT_COUNT; ++id) {
        if (active[id] && &active[id]->actor == actor) return id;
    }
    return TESS_RECRUIT_COUNT;
}

f32 Tesseract_FieldGuardDamage(PlayState* play, const Collider* attack, const Actor* target, f32 damage) {
    if (Fighter* ruto = active[TESS_RECRUIT_RUTO];
        ruto && !ruto->down && ruto->actor.room == play->roomCtx.curRoom.num && damage > 0.0f &&
        attack && attack->actor && target && (attack->atFlags & AT_TYPE_ENEMY) && FieldActive(play) &&
        ResolveWaterGuardPeerHit(play, *ruto, attack, target)) {
        return 0.0f;
    }
    if (!attack || !attack->actor || !target || damage <= 1.0f ||
        !(attack->atFlags & AT_TYPE_ENEMY) || (attack->atFlags & AT_BOUNCED) ||
        !FieldActive(play) || Tesseract_TrialRunning() || target == &GET_PLAYER(play)->actor) return damage;
    const Actor* threat = attack->actor;
    if (!threat->update || (threat->room >= 0 && threat->room != play->roomCtx.curRoom.num)) return damage;

    const u8 id = target->id == actorId ? Tesseract_FieldFighterId(target) : TESS_RECRUIT_COUNT;
    const Fighter* caster = id < TESS_RECRUIT_COUNT ? active[id] : nullptr;
    if (caster && caster->windup && !caster->burst && !caster->down &&
        caster->action != TESS_ACTION_RED_POTION && ManaCost(id, caster->action)) {
        const int guard = std::min(75, SuffixBonus(id, UncommonSuffix::AmberThread));
        if (guard) damage = std::max(1.0f, std::floor(damage * (100 - guard) / 100.0f));
    }

    Fighter* biggoron = active[TESS_RECRUIT_BIGGORON];
    const bool steadyCleave = biggoron && &biggoron->actor == target && biggoron->steadyCleave > 0 &&
                             biggoron->steadyCleave < SteadyCleaveTicks && !biggoron->down &&
                             LivingAlly(play, TESS_RECRUIT_BIGGORON) == target && Mastered(TESS_RECRUIT_BIGGORON);
    const bool steadiedAlly = HasSteadyAlly(play, target);
    if (steadyCleave) biggoron->steadyCleave = 0;
    if (steadiedAlly) steadyAlly = {};
    return steadyCleave || steadiedAlly ? std::max(1.0f, std::floor(damage * (2.0f / 3.0f))) : damage;
}

f32 Tesseract_FieldOpeningBonus(PlayState* play, const Actor* target) {
    if (std::none_of(OpeningFighters.begin(), OpeningFighters.end(), [](u8 id) { return active[id] != nullptr; })) {
        return 0.0f;
    }
    if (!FieldActive(play) || Tesseract_TrialRunning() || !Tesseract_FieldCanTarget(play, target) ||
        LeadOpeningBlocked(target)) return 0.0f;
    float bonus = 0.0f;
    for (u8 id : OpeningFighters) {
        Fighter* f = active[id];
        if (f && f->opening == target && play->gameplayFrames - f->openingFrame <= 36 &&
            LivingAlly(play, id) == &f->actor && (ExpansionRecruit(id) || Mastered(id))) {
            f->opening = nullptr;
            bonus = std::max(bonus, !ExpansionRecruit(id) || Mastered(id) ? 2.0f : 1.0f);
        }
    }
    return bonus;
}

bool Tesseract_FieldDimWard(PlayState* play, u8 id, const Actor* target, const Collider* attack, bool absorbed) {
    if (!FieldActive(play) || Tesseract_TrialRunning() || LivingAlly(play, id) != target) return false;
    constexpr int DimmingWardTicks = 16;
    // Keep protection for the rest of the very slash this charge already absorbed.
    constexpr int CommittedSlashGraceTicks = 12;
    const auto dim = [&](AllyWard& ward) {
        for (auto& charge : ward.charges) {
            if (!WardChargeActive(ward, charge) || charge.ally != target || charge.id != id) continue;
            if (absorbed ? charge.contact != attack || charge.contactFrame != play->gameplayFrames :
                           charge.pending || charge.contact) continue;
            const int floor = absorbed ? CommittedSlashGraceTicks : 1;
            const int remaining = ward.ticks - charge.dimmedTicks;
            const int loss = std::clamp(remaining - floor, 0, DimmingWardTicks);
            if (!loss) return false;
            charge.dimmedTicks += loss;
            return true;
        }
        return false;
    };

    TesseractFighterSheet sheet{};
    const auto nearby = [&](u8 caster, Fighter* owner) {
        return owner && LivingAlly(play, caster) == &owner->actor && NearbyWardAlly(play, *owner, id, sheet) == target;
    };
    auto* nabooru = active[TESS_RECRUIT_NABOORU];
    if (nearby(TESS_RECRUIT_NABOORU, nabooru) && nabooru->action == TESS_ACTION_L70 && nabooru->guarding &&
        !nabooru->burst && Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70) &&
        dim(nabooru->shieldStance)) return true;

    auto* navi = active[TESS_RECRUIT_NAVI];
    return nearby(TESS_RECRUIT_NAVI, navi) && navi->naviWard.aegis &&
           VisibleInRoom(play, GET_PLAYER(play)->naviActor) && dim(navi->naviWard);
}

extern "C" bool Tesseract_FieldHasWard(PlayState* play, u8 id) {
    if (!FieldActive(play) || Tesseract_TrialRunning()) return false;
    auto* target = LivingAlly(play, id);
    if (!target) return false;
    if (id == TESS_RECRUIT_NONE && gSaveContext.nayrusLoveTimer > 0 && gSaveContext.nayrusLoveTimer < 1200) {
        for (const Actor* spell = play->actorCtx.actorLists[ACTORCAT_ITEMACTION].head; spell; spell = spell->next) {
            if (spell->id == ACTOR_MAGIC_DARK && !spell->init && spell->update) return true;
        }
    }

    auto hasCharge = [target, id](const AllyWard& ward) {
        return ward.ticks && std::any_of(ward.charges.begin(), ward.charges.end(), [&](const auto& charge) {
            return WardChargeActive(ward, charge) && charge.ally == target && charge.id == id && !charge.pending &&
                   !charge.contact;
        });
    };
    for (u8 caster : { TESS_RECRUIT_NAVI, TESS_RECRUIT_RAURU, TESS_RECRUIT_RUTO, TESS_RECRUIT_NABOORU }) {
        auto* owner = active[caster];
        if (!owner || LivingAlly(play, caster) != &owner->actor) continue;
        if (caster == TESS_RECRUIT_NABOORU) {
            if (EquippedArtifact(caster, ArtifactEffect::SolarAegis) && hasCharge(owner->solarWard)) return true;
            TesseractFighterSheet sheet{};
            if (owner->action == TESS_ACTION_L70 && owner->guarding && !owner->burst &&
                Tesseract_CanUseTechnique(caster, TESS_ACTION_L70) && hasCharge(owner->shieldStance) &&
                NearbyWardAlly(play, *owner, id, sheet) == target) return true;
            continue;
        }
        if (owner->ward && Actor_WorldDistXZToActor(&owner->actor, target) <= 83.0f &&
            std::fabs(owner->actor.world.pos.y - target->world.pos.y) <= 60.0f) return true;

        const bool navi = caster == TESS_RECRUIT_NAVI;
        const bool water = caster == TESS_RECRUIT_RUTO;
        if (navi && !VisibleInRoom(play, GET_PLAYER(play)->naviActor)) continue;
        if (water && (id == caster || id == TESS_RECRUIT_NAVI || owner->burst ||
                      !Tesseract_CanUseTechnique(caster, TESS_ACTION_L55))) continue;
        const auto& ward = navi ? owner->naviWard : owner->spellWard;
        if (!ward.ticks || (water ? ward.charges[0].pending : !hasCharge(ward))) continue;
        TesseractFighterSheet sheet{};
        if (NearbyWardAlly(play, *owner, id, sheet) == target) return true;
    }
    return false;
}

extern "C" bool Tesseract_FieldIsGuarding(PlayState* play, u8 fighter) {
    if (fighter >= TESS_RECRUIT_COUNT || !FieldActive(play)) return false;
    const auto* ally = active[fighter];
    return ally && !ally->down && !ally->recovery && ally->guarding;
}

extern "C" bool Tesseract_FieldCanTarget(PlayState* play, const Actor* target) {
    if (!play || !gSaveContext.ship.tesseractEnabled || !target || target->init || !target->update ||
        (target->room >= 0 && target->room != play->roomCtx.curRoom.num)) {
        return false;
    }
    if (Tesseract_IsEventTarget(target)) return true;
    if (!(target->flags & ACTOR_FLAG_HOSTILE) || !(target->flags & ACTOR_FLAG_ATTENTION_ENABLED)) return false;
    if (target->category == ACTORCAT_BOSS) return Tesseract_IsBossBody(play, target);
    if (target->category != ACTORCAT_ENEMY) {
        return false;
    }
    if (target->id == ACTOR_EN_ANUBICE) {
        return !reinterpret_cast<const EnAnubice*>(target)->isFallingOver;
    }
    // The iron knuckle in Nabooru's story has its own cutscene-controlled defeat.
    return target->colChkInfo.health && !(target->id == ACTOR_EN_IK && (target->params & 0xFF) == 0);
}

extern "C" bool Tesseract_FieldActive(PlayState* play) {
    return FieldActive(play);
}

extern "C" bool Tesseract_FieldWindingUp(Actor* target) {
    return target && WindingUp(target);
}

void Tesseract_ObserveElementalHit(PlayState* play, u8 fighter, const Collider* receiver, u32 damageFlags) {
    constexpr u32 elemental = DMG_ARROW_FIRE | DMG_ARROW_ICE | DMG_ARROW_LIGHT |
                              DMG_MAGIC_FIRE | DMG_MAGIC_ICE | DMG_MAGIC_LIGHT;
    if (!(damageFlags & elemental) || !EquippedArtifact(fighter, ArtifactEffect::FifthNote) ||
        !receiver || (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || !FieldActive(play) ||
        Tesseract_TrialRunning()) return;
    Actor* foe = receiver->actor;
    if (!Tesseract_FieldCanTarget(play, foe) || foe->freezeTimer || !WindingUp(foe)) return;
    if (foe->id == ACTOR_EN_ANUBICE) {
        if (receiver != &reinterpret_cast<EnAnubice*>(foe)->collider.base) return;
    } else if (foe->id == ACTOR_EN_TEST) {
        if (receiver != &reinterpret_cast<EnTest*>(foe)->bodyCollider.base) return;
    } else {
        return;
    }
    // Observe the native hit response before granting the shorter cast.
    elementalHits[fighter] = { foe, play->gameplayFrames };
}

void TesseractGear::ClearLeadFromFlank() {
    leadFlankSequences.clear();
}

extern "C" void Tesseract_ObserveLeadFromFlank(PlayState* play, const Collider* receiver, const ColliderInfo* hit,
                                               u8 accumulated) {
    auto* target = receiver->actor;
    auto sequence = std::find_if(leadFlankSequences.begin(), leadFlankSequences.end(),
                                 [target](const LeadFlankSequence& entry) { return entry.target == target; });
    // An enemy update can apply several contributors' damage at once.
    if (sequence != leadFlankSequences.end()) sequence->pending = nullptr;
    const u32 copy = TesseractGear::WornLeadFromFlankCopy();
    if (!copy || accumulated || !FieldActive(play) || Tesseract_TrialRunning() ||
        target->category != ACTORCAT_ENEMY || !Tesseract_FieldCanTarget(play, target) ||
        !Tesseract_FieldCleaveBodyTakesDamage(receiver) || (receiver->acFlags & AC_BOUNCED) ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT) return;

    auto* impa = active[TESS_RECRUIT_IMPA];
    auto* player = GET_PLAYER(play);
    const auto* lead = LivingAlly(play, TESS_RECRUIT_NONE);
    const auto* attack = hit->acHit;
    const auto* touch = hit->acHitInfo;
    const auto* source = attack->actor;
    if (!impa || !lead || LivingAlly(play, TESS_RECRUIT_IMPA) != &impa->actor ||
        !source || receiver->ac != source || attack->at != target ||
        (attack->atFlags & (AT_HIT | AT_TYPE_PLAYER | AT_BOUNCED)) != (AT_HIT | AT_TYPE_PLAYER) ||
        touch->atHit != receiver || touch->atHitInfo != hit || !(touch->toucherFlags & TOUCH_HIT) ||
        !(touch->toucher.dmgFlags & DMG_SWORD) || !IsImpaFlank(*target, source->world.pos)) return;

    if (source == lead) {
        if (std::none_of(std::begin(player->meleeWeaponQuads), std::end(player->meleeWeaponQuads),
                         [attack, touch](const ColliderQuad& sword) {
                             return attack == &sword.base && touch == &sword.info;
                         })) return;
    } else if (source != &impa->actor || attack != &impa->attack.base || touch != &impa->attack.info) {
        return;
    }

    const LeadFlankSequence pending{ .target = target, .lead = lead, .impa = &impa->actor, .pending = source,
                                     .copy = copy, .hitFrame = play->gameplayFrames, .scene = play->sceneNum,
                                     .room = play->roomCtx.curRoom.num, .health = target->colChkInfo.health };
    if (sequence == leadFlankSequences.end()) {
        leadFlankSequences.push_back(pending);
        return;
    }
    if (!LiveLeadFlank(play, *sequence, copy)) {
        *sequence = pending;
        return;
    }
    sequence->pending = source;
    sequence->hitFrame = play->gameplayFrames;
    sequence->health = target->colChkInfo.health;
}

extern "C" void Tesseract_ObserveSharedTorchDamage(PlayState* play, const Collider* receiver,
                                                  const ColliderInfo* info, u8 accumulated) {
    if (sharedTorchReveals.empty()) return;
    Actor* enemy = receiver->actor;
    const auto reveal = std::find_if(sharedTorchReveals.begin(), sharedTorchReveals.end(),
                                     [enemy](const SharedTorchReveal& entry) { return entry.enemy == enemy; });
    if (reveal == sharedTorchReveals.end()) return;
    // The native receiver combines separate contacts before its update. An ambiguous total earns no ward.
    reveal->fighter = nullptr;
    if (accumulated || (receiver->acFlags & (AC_BOUNCED | AC_NO_DAMAGE)) || !FieldActive(play) ||
        !LiveSharedTorchReveal(play, *reveal, TesseractGear::WornSharedTorchCopy()) ||
        !Tesseract_FieldCanTarget(play, enemy) || !enemy->colChkInfo.health ||
        !(info->acHit->atFlags & AT_TYPE_PLAYER) || receiver->ac != info->acHit->actor) return;
    const u32 damageFlags = info->acHitInfo->toucher.dmgFlags;
    if (!(reveal->weaknesses & damageFlags) || !WeakToElement(enemy, damageFlags)) return;

    const Actor* source = info->acHit->actor;
    if (!source || !source->update) return;
    u8 id = Tesseract_FieldFighterId(source);
    if (Tesseract_HeroOwnsElementalHit(info->acHit, info->acHitInfo)) {
        id = TESS_RECRUIT_NONE;
    } else if (id < TESS_RECRUIT_COUNT &&
               (info->acHit != &active[id]->attack.base || info->acHitInfo != &active[id]->attack.info)) {
        return;
    }
    if (id >= TESS_RECRUIT_COUNT || id == TESS_RECRUIT_NAVI) return;
    const Actor* fighter = LivingAlly(play, id);
    if (!fighter || (id != TESS_RECRUIT_NONE && fighter != source)) return;
    reveal->fighter = fighter;
    reveal->hitFrame = play->gameplayFrames;
    reveal->health = enemy->colChkInfo.health;
    reveal->fighterId = id;
}

extern "C" void Tesseract_ObserveFirstThroughDamage(PlayState* play, const Collider* receiver,
                                                  const ColliderInfo* info, u8 accumulated) {
    if (!LiveFirstThroughWindow(play) || play->gameplayFrames == firstThroughWindow.scope.frame) return;
    if (firstThroughDebitFrame != play->gameplayFrames) {
        firstThroughDebits.clear();
        firstThroughDebitFrame = play->gameplayFrames;
    }
    const Actor* target = receiver->actor;
    if (accumulated) {
        // Another contributing element makes the debit ambiguous, even from the same attacker.
        std::erase_if(firstThroughDebits, [target](const auto& hit) { return hit.receiver == target; });
        return;
    }
    const auto* attack = info->acHit;
    const auto* element = info->acHitInfo;
    const auto* source = attack ? attack->actor : nullptr;
    if (!source || !element || receiver->ac != source ||
        (attack->atFlags & (AT_ON | AT_TYPE_PLAYER | AT_HIT | AT_BOUNCED)) != (AT_ON | AT_TYPE_PLAYER | AT_HIT) ||
        !(element->toucherFlags & TOUCH_HIT) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_BOUNCED | AC_NO_DAMAGE)) != AC_HIT ||
        (info->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !Tesseract_FieldCanTarget(play, target) || Tesseract_IsEventTarget(target) ||
        Tesseract_IsTrialTarget(target) || target->category != ACTORCAT_ENEMY ||
        Tesseract_CreatureAffix(target) == TESS_CREATURE_LINKED_GUARD ||
        !(element->toucher.dmgFlags & (DMG_SWORD | DMG_HAMMER | DMG_DEKU_STICK))) return;

    u8 fighter = TESS_RECRUIT_COUNT;
    const Player* lead = GET_PLAYER(play);
    if (source == &lead->actor) {
        for (const auto& weapon : lead->meleeWeaponQuads) {
            if (attack == &weapon.base && element == &weapon.info) fighter = TESS_RECRUIT_NONE;
        }
    } else if (source == Tesseract_DaruniaActor() && Tesseract_DaruniaMeleeContact(attack, element)) {
        fighter = TESS_RECRUIT_DARUNIA;
    } else {
        for (u8 id = 0; id < TESS_RECRUIT_COUNT; ++id) {
            const auto* member = active[id];
            if (member && source == &member->actor && attack == &member->attack.base &&
                element == &member->attack.info && member->strikeBearing == StrikeBearing::Melee &&
                member->strikeBearingFrame == play->gameplayFrames) {
                fighter = id;
                break;
            }
        }
    }
    if (fighter >= TESS_RECRUIT_COUNT || LivingAlly(play, fighter) != source) return;
    firstThroughDebits.push_back({ target, source, receiver, info, attack, element, fighter,
                                    target->colChkInfo.health, target->colChkInfo.damage });
}

extern "C" u8 Tesseract_FirstThroughDamageBonus(Actor* target) {
    PlayState* play = gPlayState;
    if (!LiveFirstThroughWindow(play) || firstThroughDebitFrame != play->gameplayFrames) return 0;
    const auto observed = std::find_if(firstThroughDebits.begin(), firstThroughDebits.end(),
                                       [target](const auto& hit) { return hit.receiver == target; });
    if (observed == firstThroughDebits.end()) return 0;
    const auto hit = *observed;
    firstThroughDebits.erase(observed);
    if (!Tesseract_FieldCanTarget(play, target) || target->colChkInfo.health != hit.health ||
        target->colChkInfo.damage != hit.damage || !hit.damage || hit.damage >= hit.health ||
        hit.body->actor != target || hit.body->ac != hit.source || hit.bumper->acHit != hit.attack ||
        hit.bumper->acHitInfo != hit.toucher || LivingAlly(play, hit.fighter) != hit.source) return 0;
    --firstThroughWindow.remaining;
    return std::min<int>(TesseractGear::FirstThroughBonus, hit.health - hit.damage);
}

extern "C" void Tesseract_MarkedFocusDamageLanded(Actor* target, u8 healthBefore) {
    for (auto* contact : { &guardbrandCounter, &guardbrand.spell }) {
        if (contact->target == target && gPlayState && contact->frame == gPlayState->gameplayFrames &&
            contact->health == healthBefore) {
            contact->landed = true;
        }
    }
    FinishCircleGuard(gPlayState, target, false);
    RelayCleaveLanded(target, healthBefore, target->colChkInfo.health);
    if (!dawnRelayMarks.empty()) FinishDawnRelayDamage(gPlayState, target, healthBefore);
    if (markedFocusHits.empty()) return;
    const auto hit = std::find_if(markedFocusHits.begin(), markedFocusHits.end(),
                                  [target](const MarkedFocusHit& entry) { return entry.target == target; });
    if (hit == markedFocusHits.end()) return;
    const auto receipt = *hit;
    markedFocusHits.erase(hit);
    auto* play = gPlayState;
    auto& cast = markedFocusCasts[receipt.fighter];
    if (!MarkedFocusField(play) || play->gameplayFrames != receipt.frame || healthBefore != receipt.health ||
        target->colChkInfo.health >= healthBefore || cast.source != receipt.source || cast.frame != receipt.castFrame ||
        !LiveMarkedFocusCast(play, receipt.fighter, cast) ||
        (receipt.fighter == TESS_RECRUIT_NONE && !MarkedFocusMagicPaid(cast))) return;
    cast = {}; // One refund even if the same native spell damages several enemies.
    Tesseract_RestoreMana(receipt.fighter, TesseractGear::MarkedFocusRefund);
}

extern "C" void Tesseract_RecordPaidDinsFire(PlayState* play, const Actor* spell, u16 cost) {
    if (cost && gSaveContext.magic - gSaveContext.magicTarget == cost && LiveGuardbrand(play)) {
        guardbrand.casts[TESS_RECRUIT_NONE] = { spell, 0, gSaveContext.magicTarget };
    }
    const u32 copy = TesseractGear::WornMarkedFocusCopy(TESS_RECRUIT_NONE);
    if (!copy || !MarkedFocusField(play) || cost < TesseractGear::MarkedFocusRefund ||
        gSaveContext.magic - gSaveContext.magicTarget != cost) return;
    markedFocusCasts[TESS_RECRUIT_NONE] = { spell, play->gameplayFrames, copy, play->roomCtx.curRoom.num,
                                          gSaveContext.magicTarget };
}

extern "C" void Tesseract_ObserveMarkedFocusDamage(PlayState* play, const Collider* receiver,
                                                  const ColliderInfo* hit, u8 accumulated) {
    ObserveGuardbrand(play, *receiver, *hit, accumulated);
    if (std::any_of(shieldRelayGrants.begin(), shieldRelayGrants.end(),
                    [](const ShieldRelayGrant& grant) { return grant.copy != 0; })) {
        ObserveShieldRelayHit(play, *receiver, *hit, accumulated);
    }
    Tesseract_ObserveOverwatcherDamage(play, receiver, hit, accumulated);
    ObserveCircleGuardDamage(play, receiver, hit, accumulated);
    ObserveRelayCleave(play, receiver, hit, accumulated);
    ObserveRuneplatedHit(play, receiver, hit, accumulated);
    if (!dawnRelayMarks.empty()) ObserveDawnRelayDamage(play, receiver, hit, accumulated);
    if (!MarkedFocusField(play)) return;
    Actor* target = receiver->actor;
    const auto* attack = hit->acHit;
    const auto* source = attack ? attack->actor : nullptr;
    const auto prior = std::find_if(markedFocusHits.begin(), markedFocusHits.end(),
                                    [target](const MarkedFocusHit& entry) { return entry.target == target; });
    if (prior != markedFocusHits.end()) {
        if (prior->frame == play->gameplayFrames && prior->source == source) return;
        markedFocusHits.erase(prior);
    }
    // A different positive contributor makes the native damage total ambiguous.
    if (!source || accumulated || !hit->acHitInfo || receiver->ac != attack->actor ||
        !(attack->atFlags & AT_TYPE_PLAYER) ||
        (receiver->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) != AC_HIT ||
        (hit->bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) != BUMP_HIT ||
        !Tesseract_FieldCanTarget(play, target) || !target->colChkInfo.health) return;
    const bool dinsFire = source->id == ACTOR_MAGIC_FIRE;
    const u8 fighter = dinsFire ? TESS_RECRUIT_NONE : TESS_RECRUIT_RAURU;
    const auto& cast = markedFocusCasts[fighter];
    if (cast.source != source || !LiveMarkedFocusCast(play, fighter, cast)) return;
    if (dinsFire) {
        const auto& fire = *reinterpret_cast<const MagicFire*>(source);
        if (attack != &fire.collider.base || hit->acHitInfo != &fire.collider.info || !MarkedFocusMagicPaid(cast)) return;
    } else {
        const auto* rauru = active[TESS_RECRUIT_RAURU];
        if (!rauru || source != &rauru->actor || attack != &rauru->attack.base || hit->acHitInfo != &rauru->attack.info ||
            !FieldActive(play)) return;
    }
    const u32 flags = hit->acHitInfo->toucher.dmgFlags;
    if (flags != (dinsFire ? DMG_MAGIC_FIRE : DMG_ARROW_LIGHT) || !MarkedFocusFindsWeakness(play, target, flags)) return;
    markedFocusHits.push_back({ target, source, play->gameplayFrames, cast.frame, fighter, target->colChkInfo.health });
}

void TesseractGear::ClearWindstep() {
    if (auto* sheik = active[TESS_RECRUIT_SHEIK]) {
        sheik->windstep = {};
        sheik->windstepCopy = 0;
    }
}

extern "C" ColliderCylinder* Tesseract_WindstepBody(PlayState* play, const Collider* attack, Cylinder16* start) {
    auto* sheik = active[TESS_RECRUIT_SHEIK];
    if (!sheik || !sheik->windstep.stepped || sheik->windstep.witnessed ||
        !attack->actor || sheik->windstep.threat != attack->actor) return nullptr;
    const auto& attempt = sheik->windstep;
    const auto& foe = *reinterpret_cast<const EnTest*>(attack->actor);
    const auto& ctx = play->colChkCtx;
    const auto& body = sheik->body;
    if (!WindstepAvailable(play, *sheik) || attempt.copy != TesseractGear::WornWindstepCopy() ||
        foe.actionFunc != EnTest_SlashDown || foe.meleeWeaponState <= 0 || foe.swordTellFrame != attempt.tellFrame ||
        attack != &foe.swordCollider.base || play->gameplayFrames - foe.swordATFrame != 1u ||
        attempt.bodyFrame != foe.swordATFrame || attempt.bodySlot < 0 || attempt.bodySlot >= ctx.colACCount ||
        ctx.colAC[attempt.bodySlot] != &body.base ||
        (body.base.acFlags & (AC_ON | AC_TYPE_ENEMY | AC_HARD | AC_NO_DAMAGE | AC_HIT | AC_BOUNCED)) !=
            (AC_ON | AC_TYPE_ENEMY) ||
        (body.info.bumperFlags & (BUMP_ON | BUMP_NO_DAMAGE)) != BUMP_ON ||
        (attack->atFlags & (AT_ON | AT_TYPE_ENEMY | AT_BOUNCED)) != (AT_ON | AT_TYPE_ENEMY) ||
        foe.swordCollider.info.toucher.damage < 16 ||
        sheik->actor.colChkInfo.damageTable || play->gameplayFrames - attempt.stepFrame > 8u) return nullptr;

    *start = attempt.start;
    return &sheik->body;
}

extern "C" void Tesseract_WitnessWindstep() {
    active[TESS_RECRUIT_SHEIK]->windstep.witnessed = true;
}

bool Tesseract_CanRevealWithTechnique(u8 fighter, u8 action) {
    return RecruitReveal(fighter, action);
}

const char* Tesseract_TacticActionConflict(u8 fighter, u8 tactic, u8 action) {
    if (Tesseract_IsBurstAction(action) &&
        (tactic == TESS_TACTIC_ELEMENTAL_WEAKNESS || tactic == TESS_TACTIC_ALLY_SLOWED ||
         tactic == TESS_TACTIC_CONCEALED)) {
        return "Choose a matching technique.";
    }
    if (tactic == TESS_TACTIC_CONCEALED && RecruitReveal(fighter, TESS_ACTION_SIGNATURE) &&
        !RecruitReveal(fighter, action)) {
        return "Choose a reveal technique.";
    }
    const bool mirrorReturn = fighter == TESS_RECRUIT_NABOORU && IsMirrorReturn(action);
    if (tactic == TESS_TACTIC_GUARD_UP && mirrorReturn) return "Reflection requires a caster.";

    if (tactic == TESS_TACTIC_ELEMENTAL_WEAKNESS) {
        // Match the action filtering before mastery is mapped to a signature.
        const bool naviWarningOrWard = fighter == TESS_RECRUIT_NAVI &&
            (action == TESS_ACTION_L10 || action == TESS_ACTION_L55 || action == TESS_ACTION_MASTERY ||
             action == TESS_ACTION_PERSONAL);
        const bool shieldStance = fighter == TESS_RECRUIT_NABOORU && action == TESS_ACTION_L70;
        const bool smoke = fighter == TESS_RECRUIT_SHEIK && action == TESS_ACTION_L70;
        const bool waterWard = fighter == TESS_RECRUIT_RUTO && IsWardTechnique(fighter, action, false);
        if (naviWarningOrWard || IsNaviAllyWard(fighter, action) || IsRauruWard(fighter, action) ||
            mirrorReturn || shieldStance || smoke || waterWard) {
            return "Choose a move that tests weakness.";
        }
    }

    if (action != TESS_ACTION_L25 || !ExpansionRecruit(fighter) || fighter == TESS_RECRUIT_DAMPE ||
        Tesseract_ExpansionTrialEvent(fighter) == TESS_TRIAL_COMPANION_SUPPORT) {
        return nullptr;
    }
    if (tactic == TESS_TACTIC_GUARD_UP) return "Needs a target with guard down.";
    if (tactic == TESS_TACTIC_INTERRUPT || tactic == TESS_TACTIC_CASTING) {
        return "Needs a target outside windup.";
    }
    return nullptr;
}

// Only call after FieldTacticMatches has validated the actual target, including boss body identity.
extern "C" bool Tesseract_BurstGambitMatches(const Actor* target, u8 action) {
    switch (action) {
        case TESS_ACTION_BURST_ANY: return true;
        case TESS_ACTION_BURST_NAMED:
            return target->category == ACTORCAT_BOSS || Tesseract_CreatureAffix(target) != TESS_CREATURE_ORDINARY;
        case TESS_ACTION_BURST_BOSS: return target->category == ACTORCAT_BOSS;
        default: return false;
    }
}

extern "C" bool Tesseract_FieldTacticMatches(PlayState* play, Actor* target, u8 tactic, u32 attackDamageFlags) {
    if (!Tesseract_FieldCanTarget(play, target)) return false;
    switch (tactic) {
        case TESS_TACTIC_INTERRUPT: return WindingUp(target);
        case TESS_TACTIC_CASTING: return Casting(target);
        case TESS_TACTIC_GROUP: return Grouped(play, target);
        case TESS_TACTIC_FOCUS: return GET_PLAYER(play)->focusActor == target;
        case TESS_TACTIC_ATTACK: return true;
        case TESS_TACTIC_GUARD_UP: return GuardUp(target);
        case TESS_TACTIC_ELEMENTAL_WEAKNESS: return WeakToElement(target, attackDamageFlags);
        default: return false;
    }
}

extern "C" bool Tesseract_FieldAllowsReceiver(const Actor* receiver) {
    if (receiver->id == actorId) {
        const auto* kit = reinterpret_cast<const Fighter*>(receiver)->kit;
        return kit && Tesseract_IsInParty(kit->id);
    }
    for (const u8 id : { TESS_RECRUIT_SARIA, TESS_RECRUIT_DARUNIA }) {
        if (receiver == Tesseract_PilotAlly(id, true)) return Tesseract_IsInParty(id);
    }
    return true;
}

extern "C" bool Tesseract_FieldAllowsHit(PlayState* play, const Collider* attacker, const Collider* receiver) {
    Actor* source = attacker->actor;
    if (!source || source->id != actorId) {
        return true;
    }
    auto& f = *reinterpret_cast<Fighter*>(source);
    if (!Tesseract_IsInParty(f.kit->id) || !FieldActive(play) || f.down) return false;
    if (f.action == TESS_ACTION_L70 && IsImpaFieldTechnique(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) && CanParrySpear(play, f, f.target, f.kit->range) &&
               receiver == &reinterpret_cast<const EnMb*>(f.target)->frontShielding.base;
    }
    if (!Tesseract_FieldCanTarget(play, receiver->actor)) return false;
    if (ExpansionRecruit(f.kit->id)) {
        if (attacker != &f.attack.base || ConcealedPoe(receiver->actor)) return false;
        if (f.cuccoRush.target) {
            return receiver->actor == f.cuccoRush.target && CuccoSwarmTarget(play, receiver->actor) &&
                   CuccoRushBody(*receiver) && Clear(play, f.shot, receiver->actor->focus.pos);
        }
        if (f.strikeBearing == StrikeBearing::Projectile) {
            return receiver->actor == f.target && Clear(play, f.shot, receiver->actor->focus.pos);
        }
        return (f.burst || receiver->actor == f.target) && Clear(play, Origin(f), receiver->actor->focus.pos);
    }
    if (IsCounterpartTechnique(f)) {
        Actor* foe = f.target;
        if (attacker != &f.attack.base || receiver->actor != foe || !VisibleInRoom(play, foe) ||
            !Tesseract_CanUseTechnique(f.kit->id, f.action)) return false;
        if (f.action == TESS_ACTION_L70) return Clear(play, f.shot, foe->focus.pos);
        if (!CounterpartOrderTarget(play, f, foe, f.action, true)) return false;
        if (f.action == TESS_ACTION_L100) {
            return receiver == &reinterpret_cast<const EnTest*>(foe)->shieldCollider.base;
        }
        return true;
    }
    if (IsFocusedMark(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               Clear(play, f.shot, f.target->focus.pos);
    }
    if (IsNabooruRiposte(f) || IsGauntletCounter(f)) {
        return attacker == &f.attack.base && receiver->actor == f.target &&
               receiver->actor == f.blockedThreat && VisibleInRoom(play, f.target) &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) &&
               CanReach(play, f, f.target, f.kit->range);
    }
    if (f.quickCounter && !f.follow) {
        // The native counter may hit the blocked foe's body or guard, never a nearby foe.
        return attacker == &f.attack.base && receiver->actor == f.blockedThreat &&
               receiver->actor == f.target && CanReach(play, f, f.target, f.kit->range);
    }
    if (IsShadowPass(f)) {
        const auto phase = f.shadowPass.phase;
        return attacker == &f.attack.base && receiver->actor == f.target &&
               (phase == ShadowPassPhase::FirstCut || phase == ShadowPassPhase::SecondCut) &&
               ShadowPassInReach(play, f.target, f.actor.world.pos) &&
               (phase != ShadowPassPhase::FirstCut || IsImpaFlank(*f.target, f.actor.world.pos));
    }
    if (!f.burst && BasicScoutSpear(f.kit->id, f.action)) {
        return attacker == &f.attack.base && receiver->actor == f.target;
    }
    if (IsSheikFieldTechnique(f)) {
        return f.action != TESS_ACTION_L70 && attacker == &f.attack.base && receiver->actor == f.target &&
               Tesseract_CanUseTechnique(f.kit->id, f.action) && SheikTechniqueTarget(play, f, f.target, f.action);
    }
    if (IsSureFeintShot(f)) {
        return receiver->actor == f.target && HasFeintOpening(play, f, f.target) &&
               VisibleInRoom(play, f.target) && CanReach(play, f, f.target, f.kit->range);
    }
    if (f.kit->id == TESS_RECRUIT_RAURU && !f.burst && !Tesseract_TrialRunning() &&
        (IsDispelShot(f.action) || f.action == TESS_ACTION_L55)) {
        const Actor* target = receiver->actor;
        if (attacker != &f.attack.base || target != f.target || target->id != ACTOR_EN_BB ||
            receiver != &reinterpret_cast<const EnBb*>(target)->collider.base ||
            !Tesseract_CanUseTechnique(f.kit->id, f.action)) return false;
        return IsDispelShot(f.action) ? FreshMagicGuard(target) : MagicGuardDown(target);
    }
    if (f.kit->id == TESS_RECRUIT_RUTO && f.action == TESS_ACTION_L40 && !f.burst && !Tesseract_TrialRunning()) {
        return attacker == &f.attack.base && f.attack.info.toucher.dmgFlags == DMG_HOOKSHOT &&
               receiver->actor == f.target && CanTakeRutoWater(play, f.target);
    }
    if (f.kit->id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning() && IsRutoWaterAttack(f.action)) {
        if (attacker != &f.attack.base || f.attack.info.toucher.dmgFlags != DMG_ARROW_NORMAL) return false;
        if (f.action == TESS_ACTION_L70) return receiver->actor == f.target && RutoWaterTarget(play, f, receiver->actor);
        return RutoSweepTarget(play, f, receiver->actor);
    }
    if (f.kit->id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() &&
        f.action == TESS_ACTION_L100) {
        if (attacker != &f.attack.base || receiver->actor != f.target || !VisibleInRoom(play, f.target) ||
            !Tesseract_CanUseTechnique(f.kit->id, f.action)) return false;
        return Clear(play, f.shot, f.target->focus.pos);
    }
    if (IsImpaFieldTechnique(f)) {
        if (attacker != &f.attack.base || receiver->actor != f.target || !VisibleInRoom(play, f.target) ||
            !Tesseract_CanUseTechnique(f.kit->id, f.action)) return false;
        if (f.action == TESS_ACTION_L100) {
            return (!f.interceptLocked || GET_PLAYER(play)->focusActor == f.target) &&
                   ImpaInterceptPosition(play, *f.target, f.actor.world.pos);
        }
        return false;
    }
    if (f.kit->id == TESS_RECRUIT_BIGGORON) {
        if (BiggoronField(f)) {
            Actor* foe = receiver->actor;
            if (IsGuardSweep(f)) {
                const auto& sweep = f.guardSweep;
                Actor* primary = sweep.hits[0].foe;
                Actor* peer = sweep.hits[1].foe;
                return attacker == &f.attack.base && (foe == primary || foe == peer) &&
                       play->gameplayFrames - sweep.releaseFrame == 1 && !f.recovery &&
                       Tesseract_CanUseTechnique(f.kit->id, f.action) && sweep.ally &&
                       LivingAlly(play, sweep.allyId) == sweep.ally && GuardSweepVulnerable(play, f, primary) &&
                       GuardSweepThreat(play, primary, sweep.ally, true) && GuardSweepPeer(play, f, primary, peer);
            }
            if (f.forge.phase == ForgePhase::Swing) {
                return attacker == &f.attack.base && ForgeFollowupTarget(play, f, foe) &&
                       Tesseract_CanUseTechnique(f.kit->id, TESS_ACTION_PERSONAL);
            }
            if (BiggoronReaction(f.action) || f.action == TESS_ACTION_L100) {
                if (attacker != &f.attack.base || foe != f.target || !Tesseract_CanUseTechnique(f.kit->id, f.action) ||
                    !BiggoronOrderTarget(play, f, foe, f.action)) return false;
                return f.action == TESS_ACTION_L55 || receiver == &reinterpret_cast<const EnIk*>(foe)->bodyCollider.base;
            }
            // Only the selected foe can supply Cleave Recovery's native guard contact.
            if (f.action == TESS_ACTION_L40 &&
                (attacker != &f.attack.base || foe != f.target || !Tesseract_CanUseTechnique(f.kit->id, f.action) ||
                 !CanReach(play, f, foe, f.kit->range))) return false;
        }
        s16 angle = Actor_WorldYawTowardPoint(source, &receiver->actor->world.pos) - source->shape.rot.y;
        return std::abs(static_cast<int>(angle)) < 0x4000 && Clear(play, Origin(f), receiver->actor->focus.pos);
    }
    if (f.burst || f.action == TESS_ACTION_L100) return Clear(play, Origin(f), receiver->actor->focus.pos);
    return true;
}

extern "C" bool Tesseract_NaviMarked(const Actor* target) {
    return target && !marks.empty() && Tesseract_IsInParty(TESS_RECRUIT_NAVI) &&
           std::any_of(marks.begin(), marks.end(), [target](const Mark& m) { return m.enemy == target; });
}

namespace {

bool CanStartFieldBurst(PlayState* play, Fighter& f, Actor* foe, ShadowPassRoute& route) {
    const u8 id = f.kit->id;
    if (f.down || f.actionStagger || f.flight || f.windup || f.cooldown || f.recovery ||
        (f.attack.base.atFlags & AT_HIT) || f.actor.room != play->roomCtx.curRoom.num) return false;
    const float range = ExpansionRecruit(id) ? WindstepNeedleRange(play, f, foe, TESS_ACTION_SIGNATURE) : f.kit->range;
    if (!CanReachRecruitAction(play, f, foe, range, TESS_ACTION_SIGNATURE)) return false;
    if (FieldAid(id, TESS_ACTION_SIGNATURE, true) != RecruitAidKind::None &&
        !ReadyRecruitAid(play, f, TESS_ACTION_SIGNATURE, foe, true)) return false;
    return id != TESS_RECRUIT_IMPA || (!IsShadowPass(f) && FindShadowPass(play, f, foe, route));
}

void StartFieldBurst(PlayState* play, Fighter& f, Actor* foe) {
    const u8 id = f.kit->id;
    ShadowPassRoute route{};
    TesseractFighterSheet sheet{};
    if (!FieldActive(play) || active[id] != &f || !Tesseract_IsInParty(id) ||
        !Tesseract_GetFighterSheet(id, &sheet) || !sheet.currentHp ||
        !CanStartFieldBurst(play, f, foe, route) || !Tesseract_TrySpendPower(id)) return;
    if (ExpansionRecruit(id)) {
        f.guarding = f.follow = 0;
        f.recruitGuardUsed = false;
        f.recruitSlowOrder = f.recruitRevealOrder = false;
    }
    if (id == TESS_RECRUIT_IMPA && !Tesseract_TrialRunning()) {
        f.oathweight = {};
        f.duskThread = { nullptr, TesseractGear::WornDuskThreadCopy(), 0 };
        if (const u32 copy = TesseractGear::WornOathweightCopy()) {
            f.oathweight = { copy, TesseractGear::OathweightRecoveryTicks };
        }
    }
    if (id == TESS_RECRUIT_RUTO) {
        f.stolenTime.burstCopy = Tesseract_TrialRunning() ? 0 : TesseractGear::WornStolenTimeCopy();
        f.stolenTime.submitted = false;
    }
    if (id == TESS_RECRUIT_NABOORU) {
        f.keptVow = {};
        // The paid order replaces the old cooldown, but a consumed stop still needs to settle.
        if (f.guarding) f.guardDrawback = {};
        f.answerGuardCopy = 0;
        if (!Tesseract_TrialRunning()) f.keptVow.copy = TesseractGear::WornKeptVowCopy();
    }
    if (id == TESS_RECRUIT_NABOORU && f.solarWard.ticks) f.solarWard = {};
    f.guardSweep = {};
    f.riposteSwing = {};
    if (id == TESS_RECRUIT_RUTO) f.spellWard = {};
    f.counterpartStagger = {};
    f.riposteStagger = {};
    f.pivotHit = {};
    f.flanked = nullptr;
    if (f.feintAlly) ClearWoundedFeint(f);
    if (f.quickCounter) {
        if (!f.follow) f.attack.base.atFlags &= ~AT_ON;
        f.quickCounter = false;
        f.follow = 0;
    }
    if (id == TESS_RECRUIT_RUTO || id == TESS_RECRUIT_SHEIK) f.opening = nullptr;
    if (id == TESS_RECRUIT_COUNTERPART && IsCounterpartTechnique(f)) {
        f.follow = f.evade = 0;
        f.counterpartComboSecond = false;
    }
    if (id == TESS_RECRUIT_IMPA) {
        if (f.interceptSecond && f.interceptHit.body) f.attack.base.atFlags &= ~AT_ON;
        f.interceptHit = {};
        f.interceptSecond = f.interceptLocked = false;
        f.shadowPass = route;
        f.follow = 0;
        f.evade = 0;
        f.credited = false;
        f.attack.base.atFlags &= ~(AT_HIT | AT_BOUNCED);
        f.attack.base.at = nullptr;
    }
    if (id == TESS_RECRUIT_SHEIK) {
        f.recentFeint = 0;
        f.baited = f.feintTarget = nullptr;
        if (!f.burst && f.action == TESS_ACTION_L100) f.follow = 0;
        f.sureFeint = f.twinSecond = false;
    }
    if (id == TESS_RECRUIT_NABOORU && (f.mirrorProjectile || f.shieldStance.ticks || f.heavyBlock)) {
        f.guarding = f.follow = 0;
        f.mirrorProjectile = f.heavyBlock = nullptr;
        f.mirrorPending = false;
        f.shieldStance = {};
    }
    if (id == TESS_RECRUIT_BIGGORON) {
        f.guarding = 0;
        f.setFeetContact = false;
        if (f.forge.phase != ForgePhase::Seam) f.forge = {};
    }
    if (id == TESS_RECRUIT_SHEIK && !Tesseract_TrialRunning()) {
        const u32 copy = TesseractGear::WornCrazegripCopy();
        f.crazegrip.intentCopy = copy && InterruptibleCast(foe) ? copy : 0;
    }
    f.target = f.lastTarget = foe;
    f.burst = f.signature = true;
    f.cleanLanding = false;
    f.action = TESS_ACTION_SIGNATURE;
    f.windup = id == TESS_RECRUIT_GURU_GURU ? 1 : f.kit->windup;
    f.cooldown = id == TESS_RECRUIT_IMPA ? f.kit->cooldown : 0;
    f.actor.shape.rot.y = Actor_WorldYawTowardPoint(&f.actor, &foe->world.pos);
    Tesseract_CreatureBurstCommitted(play, id);
}

} // namespace

extern "C" void Tesseract_FieldLightWardDispelled(PlayState* play, const Collider* attack, Actor* target) {
    auto* rauru = active[TESS_RECRUIT_RAURU];
    if (!rauru || !rauru->burst || attack != &rauru->attack.base || attack->actor != &rauru->actor ||
        !(rauru->attack.info.toucher.dmgFlags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT))) return;

    GrantLightReturns(play, *rauru);
    RevealDispelWeakness(play, *rauru, target);
}

extern "C" bool Tesseract_FieldBreaksGuard(PlayState* play, const Collider* attack, Actor* receiver) {
    if (!attack->actor || attack->actor->id != actorId || !receiver || receiver->id != ACTOR_EN_BB ||
        !Tesseract_FieldCanTarget(play, receiver)) {
        return false;
    }
    auto& f = *reinterpret_cast<Fighter*>(attack->actor);
    if (f.kit->id != TESS_RECRUIT_RAURU) return false;
    if (IsRadiantShot(f)) {
        auto* bubble = reinterpret_cast<EnBb*>(receiver);
        const bool admitted = FreshMagicGuard(receiver) && attack == &f.attack.base &&
                              (attack->atFlags & (AT_HIT | AT_BOUNCED)) == AT_HIT && attack->at == receiver &&
                              f.attack.info.atHit == &bubble->collider.base;
        const bool weaken = !f.credited && IsMasterySignature(f) && admitted &&
                            CanReach(play, f, receiver, f.kit->range);
        if (!EnBb_TryBreakGreenGuard(bubble)) return false;
        if (admitted) {
            ObserveLightReturnsBubble(play, f, receiver);
            RevealDispelWeakness(play, f, receiver);
        }
        if (weaken) {
            f.weakenedGuard = receiver;
            f.guardFrame = play->gameplayFrames;
        }
    } else {
        if (f.burst || Tesseract_TrialRunning() || !IsDispelShot(f.action) ||
            attack != &f.attack.base || !(attack->atFlags & AT_HIT) || (attack->atFlags & AT_BOUNCED) ||
            attack->at != receiver || f.target != receiver ||
            f.attack.info.atHit != &reinterpret_cast<EnBb*>(receiver)->collider.base) {
            return false;
        }
        const int flameTicks = reinterpret_cast<EnBb*>(receiver)->actionVar2;
        if (!BreakMagicGuard(receiver)) return false;
        ObserveLightReturnsBubble(play, f, receiver);
        RevealDispelWeakness(play, f, receiver);
        if (f.action == TESS_ACTION_L70) {
            f.suppressedGuard = receiver;
            f.suppressionFrame = play->gameplayFrames;
            f.suppressedFlameTicks = flameTicks;
            f.shortenedSuppression = false;
        } else {
            OpenDispelFollowup(play, f, receiver);
        }
    }
    Spark(play, receiver->focus.pos, f.kit->color);
    CreditHit(f);
    return true;
}

bool GuardSweepContact(const Fighter& f, const Collider& body, const ColliderInfo& info) {
    return info.acHit == &f.attack.base && info.acHitInfo == &f.attack.info && (info.bumperFlags & BUMP_HIT) &&
           !(info.bumperFlags & BUMP_NO_DAMAGE) && Tesseract_FieldCleaveBodyTakesDamage(&body);
}

bool GuardSweepBody(const Fighter& f, const Actor* foe, const Collider* receiver) {
    const auto hit = [&](const Collider& body, const ColliderInfo& info) {
        return (!receiver || receiver == &body) && GuardSweepContact(f, body, info);
    };
    switch (foe->id) {
        case ACTOR_EN_TEST: {
            const auto& stalfos = *reinterpret_cast<const EnTest*>(foe);
            return hit(stalfos.bodyCollider.base, stalfos.bodyCollider.info);
        }
        case ACTOR_EN_WF: {
            const auto& wolfos = *reinterpret_cast<const EnWf*>(foe);
            return hit(wolfos.colliderCylinderTail.base, wolfos.colliderCylinderTail.info) ||
                   hit(wolfos.colliderCylinderBody.base, wolfos.colliderCylinderBody.info);
        }
        case ACTOR_EN_TITE: {
            const auto& tektite = *reinterpret_cast<const EnTite*>(foe);
            return hit(tektite.collider.base, tektite.colliderItem.info);
        }
        default:
            return false;
    }
}

void ApplyGuardSweepPush(PlayState* play, const GuardSweep& sweep, GuardSweep::Hit& hit) {
    Actor* foe = hit.foe;
    hit.health = foe->colChkInfo.health;
    const s16 yaw = Actor_WorldYawTowardActor(sweep.ally, foe);
    const Vec3f start = foe->world.pos;
    Vec3f end{ start.x + Math_SinS(yaw) * GuardSweepPush, start.y, start.z + Math_CosS(yaw) * GuardSweepPush };
    if (!ImpaGroundRoute(play, start, end, true)) return;
    // Native movement consumes this push and preserves the enemy's regular damage response.
    foe->colChkInfo.displacement.x += end.x - start.x;
    foe->colChkInfo.displacement.z += end.z - start.z;
    hit.pushStart = start;
    hit.pushX = end.x - start.x;
    hit.pushZ = end.z - start.z;
}

extern "C" bool Tesseract_FieldWaterSpell(const Collider* attack, const ColliderInfo* element) {
    const auto* ruto = active[TESS_RECRUIT_RUTO];
    if (!ruto || ruto->down || !ruto->actor.colChkInfo.health || attack != &ruto->attack.base ||
        attack->actor != &ruto->actor || element != &ruto->attack.info || Tesseract_TrialRunning()) return false;

    const u32 flags = element->toucher.dmgFlags;
    return ruto->burst ? flags == DMG_HOOKSHOT : IsRutoWaterAttack(ruto->action) && flags == DMG_ARROW_NORMAL;
}

extern "C" f32 Tesseract_FieldHitDamage(PlayState* play, const Collider* attack, const Collider* target, f32 damage) {
    const Actor* receiver = target ? target->actor : nullptr;
    if (!attack || !attack->actor || attack->actor->id != actorId || !Tesseract_FieldCanTarget(play, receiver) || damage <= 0) {
        return damage;
    }
    auto& f = *reinterpret_cast<Fighter*>(attack->actor);
    const u8 id = f.kit->id;
    if (f.quickCounter && !f.follow &&
        (f.credited || receiver != f.blockedThreat || (attack->atFlags & AT_BOUNCED))) return 0.0f;
    // A cut admits just one actor, so a bounce here is from that actor's own guard.
    if (IsShadowPass(f) && (f.credited || receiver != f.target || (attack->atFlags & AT_BOUNCED))) return 0.0f;
    GuardSweep::Hit* sweepHit = nullptr;
    if (IsGuardSweep(f)) {
        auto& sweep = f.guardSweep;
        auto hit = std::find_if(sweep.hits.begin(), sweep.hits.end(),
                                [receiver](const GuardSweep::Hit& hit) { return hit.foe == receiver; });
        if (attack != &f.attack.base || play->gameplayFrames - sweep.releaseFrame != 1 || !sweep.ally ||
            hit == sweep.hits.end() || hit->health || !GuardSweepBody(f, receiver, target)) return 0.0f;
        sweepHit = &*hit;
    }
    const bool spearThrust = !f.burst && BasicScoutSpear(id, f.action);
    const Collider* hurtbox = f.attack.info.atHit;
    const bool cleanHit = sweepHit || (!(attack->atFlags & AT_BOUNCED) && hurtbox && hurtbox->actor == receiver &&
        !(hurtbox->acFlags & (AC_HARD | AC_NO_DAMAGE)) && f.attack.info.atHitInfo &&
        !(f.attack.info.atHitInfo->bumperFlags & BUMP_NO_DAMAGE));
    if (IsCounterpartTechnique(f)) {
        const auto* contact = f.attack.info.atHitInfo;
        if (f.credited || attack != &f.attack.base || receiver != f.target || hurtbox != target ||
            !cleanHit || contact->acHit != attack || contact->acHitInfo != &f.attack.info ||
            !Tesseract_FieldCleaveBodyTakesDamage(target)) return 0.0f;
        if (f.action == TESS_ACTION_L40 || f.action == TESS_ACTION_L25) damage += 1.0f;
        if (f.action == TESS_ACTION_L55) damage += 2.0f;
    }
    if (f.brightchannelTarget == receiver && !f.burst && !Tesseract_TrialRunning() && attack == &f.attack.base &&
        LightHitDealsDamage(play, receiver)) {
        f.brightchannelTarget = nullptr;
        damage += TesseractGear::MagicChannelDamage;
    }
    const bool riposte = IsNabooruRiposte(f);
    if (riposte) {
        const auto* contact = f.attack.info.atHitInfo;
        if (attack != &f.attack.base || f.credited || receiver != f.target || receiver != f.blockedThreat ||
            !cleanHit || contact->acHit != attack || contact->acHitInfo != &f.attack.info ||
            !Tesseract_FieldCleaveBodyTakesDamage(hurtbox)) return 0.0f;
        damage += 2.0f;
    }
    if (cleanHit && !f.burst && (f.attack.info.toucher.dmgFlags & DMG_SLASH)) {
        const auto prefix = spearThrust ? BasicPrefix::Truepoint : BasicPrefix::Keen;
        if (EquippedBasicPrefix(id, prefix)) damage += 1.0f;
        if (spearThrust && EquippedUncommonPrefix(id, UncommonPrefix::Longbite)) {
            const f32 distance = Math_Vec3f_DistXZ(&f.actor.world.pos, &target->actor->world.pos);
            if (distance >= ScoutSpearTipRange && distance <= ScoutSpearRange) damage += 2.0f;
        }
    }
    if (BiggoronField(f)) {
        const bool bounced = (attack->atFlags & AT_BOUNCED) != 0;
        const bool forgeFollowup = f.forge.phase == ForgePhase::Swing;
        if (f.forge.phase == ForgePhase::Contact && f.forge.frame == play->gameplayFrames) return 0.0f;
        if (forgeFollowup || BiggoronReaction(f.action) || f.action == TESS_ACTION_L100) {
            if (f.credited || bounced || receiver != f.target) return 0.0f;
            if (forgeFollowup) {
                f.forge.phase = ForgePhase::Contact;
                f.forge.frame = play->gameplayFrames;
            }
            if (forgeFollowup || BiggoronReaction(f.action)) damage += 2.0f;
        } else if (!bounced && receiver == f.target && ForgeCleave(f.action) &&
                   receiver->category == ACTORCAT_ENEMY && !Tesseract_IsEventTarget(receiver) &&
                   Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL) &&
                   VisibleInRoom(play, receiver) && CanReach(play, f, f.target, f.kit->range)) {
            // A separate follow-through is earned only by a damaging cleave on the selected foe.
            f.forge = { f.target, play->gameplayFrames, ForgePhase::Ready };
        }
    }
    if (id == TESS_RECRUIT_SHEIK && !f.burst && !Tesseract_TrialRunning()) {
        const bool bounced = (attack->atFlags & AT_BOUNCED) != 0;
        // Count one damage result when a needle overlaps several native hurtboxes.
        if ((IsSheikTechnique(f.action) || IsSureFeintShot(f)) && (f.credited || bounced)) return 0.0f;
        if (!bounced && !f.credited && (f.sureFeint || IsSheikFeintFollowup(f.action)) &&
            HasFeintOpening(play, f, receiver)) {
            if (f.sureFeint) damage += 2.0f;
            f.feintTarget = nullptr;
            f.sureFeint = false;
        }
        if (f.action == TESS_ACTION_L40) damage += 2.0f;
    }
    if (id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() && f.action == TESS_ACTION_L100) {
        if (f.credited || (attack->atFlags & AT_BOUNCED)) return 0.0f;
        CreditHit(f);
        return std::max(damage, static_cast<f32>(f.mirrorDamage));
    }
    if (IsTwinIntercept(f)) {
        const auto* contact = f.attack.info.atHitInfo;
        if (attack != &f.attack.base || receiver != f.target || f.credited || !cleanHit || hurtbox != target ||
            (f.interceptSecond && target != f.interceptHit.body) ||
            contact->acHit != attack || contact->acHitInfo != &f.attack.info ||
            !(contact->bumperFlags & BUMP_HIT) || !Tesseract_FieldCleaveBodyTakesDamage(target)) return 0.0f;
        if (!f.interceptSecond) f.interceptHit = { target, contact, play->gameplayFrames, receiver->colChkInfo.health };
    }
    const bool waterAttack = id == TESS_RECRUIT_RUTO && !f.burst && !Tesseract_TrialRunning() && IsRutoWaterAttack(f.action);
    if (waterAttack) {
        // Native damage has reached this receiver's hurtbox. Spend only its own tether on an unblocked hit.
        auto tether = std::find(f.tethered.begin(), f.tethered.end(), receiver);
        if (tether == f.tethered.end() || RutoWaterBlocked(play, receiver)) return 0.0f;
        const u16 first = f.rippleFrom[static_cast<size_t>(tether - f.tethered.begin())];
        const u32 age = play->gameplayFrames - f.tetherFrame;
        if (first && age >= first && age - first < RipplingLineTicks && LiveRipplingLine(play, f) &&
            Tesseract_FieldWaterSpell(attack, &f.attack.info) && !(target->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
            // Modify only this positive native Water contribution. The receiver still owns the HP decision.
            damage += 1.0f;
        }
        *tether = nullptr;
        // Only a Water hit that spent this receiver's tether can break it or exploit an earlier break.
        if (age && age <= f.tetherWindow && LivingAlly(play, id) == &f.actor) {
            damage += Tesseract_RivenTetherBonus(play, attack, target);
        }
        if (f.action == TESS_ACTION_L100 && attack == &f.attack.base &&
            TesseractGear::EquippedMagicPrefix(id, TesseractGear::MagicPrefix::Riverchannel)) {
            damage += TesseractGear::MagicChannelDamage;
        }
        Tesseract_CreatureWaterHit(play, const_cast<Actor*>(receiver));
        if (attack == &f.attack.base && cleanHit && hurtbox == target && target->ac == attack->actor &&
            (attack->atFlags & (AT_HIT | AT_BOUNCED)) == AT_HIT && attack->at == target->actor &&
            (target->acFlags & (AC_HIT | AC_BOUNCED)) == AC_HIT &&
            f.attack.info.atHitInfo->acHit == attack && f.attack.info.atHitInfo->acHitInfo == &f.attack.info &&
            (f.attack.info.atHitInfo->bumperFlags & BUMP_HIT) && Tesseract_FieldWaterSpell(attack, &f.attack.info)) {
            Tesseract_ObserveWolfosWaterHit(play, target->actor);
        }
    }
    if (!(target->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
        const u32 flags = f.attack.info.toucher.dmgFlags;
        const bool lightAttack = (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI) &&
                                 (flags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT));
        const bool shadowPass = id == TESS_RECRUIT_IMPA && f.burst && f.action == TESS_ACTION_SIGNATURE &&
                                (flags & DMG_SLASH);
        if ((waterAttack && EquippedCommonPrefix(id, CommonPrefix::Flowing)) ||
            (lightAttack && EquippedCommonPrefix(id, CommonPrefix::Dawncut)) ||
            (shadowPass && EquippedCommonPrefix(id, CommonPrefix::Nightcut))) {
            damage += CommonPrefixDamage;
        }
    }
    if (id == TESS_RECRUIT_RAURU && f.signature && Tesseract_IsTrialTarget(receiver)) {
        Tesseract_TrialEvent(id, TESS_TRIAL_LIGHT_OPENING, receiver);
    }
    if (id == TESS_RECRUIT_RAURU && receiver->id == ACTOR_EN_BB &&
        (receiver->params == ENBB_GREEN || receiver->params == ENBB_GREEN_BIG)) {
        auto* bubble = reinterpret_cast<EnBb*>(const_cast<Actor*>(receiver));
        if (bubble->flameScaleY < 15.0f) {
            if (f.action == TESS_ACTION_L55) damage += 1;
        } else if (f.burst) {
            const auto& contact = bubble->collider.elements[0].info;
            // Daybreak can hit other receivers. Only this Bubble's own contact identifies its dispel.
            const bool admitted = f.lightReturnsCastCopy && active[TESS_RECRUIT_RAURU] == &f &&
                attack == &f.attack.base && (attack->atFlags & AT_TYPE_PLAYER) &&
                target == &bubble->collider.base && target->ac == &f.actor &&
                (target->acFlags & (AC_HIT | AC_HARD | AC_NO_DAMAGE | AC_BOUNCED)) == AC_HIT &&
                contact.acHit == attack && contact.acHitInfo == &f.attack.info &&
                (contact.bumperFlags & (BUMP_HIT | BUMP_NO_DAMAGE)) == BUMP_HIT &&
                f.attack.info.toucher.dmgFlags == DMG_ARROW_LIGHT && FreshMagicGuard(receiver);
            // A green Bubble's own flame timer changes its defense and renders the extinguished aura.
            bubble->actionVar2 = 1;
            if (admitted) ObserveLightReturnsBubble(play, f, &bubble->actor);
            Spark(play, bubble->actor.focus.pos, f.kit->color);
        }
    }
    TesseractFighterSheet sheet{};
    if (Tesseract_GetFighterSheet(id, &sheet)) {
        const bool recruitMagic = ExpansionRecruit(id) && (f.attack.info.toucher.dmgFlags &
            (DMG_FIRE | DMG_ARROW_ICE | DMG_MAGIC_ICE | DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT));
        damage += std::min(8, ((IsCaster(id) && !spearThrust) || recruitMagic ? sheet.spell : sheet.melee) / 15);
    }
    if (f.burst || (f.action == TESS_ACTION_L100 && !(id == TESS_RECRUIT_IMPA && f.interceptSecond))) {
        // Twin Needles carries its existing two-point technique bonus as contact Poison.
        const bool twinNeedle = id == TESS_RECRUIT_SHEIK && IsSheikFieldTechnique(f) &&
                                f.action == TESS_ACTION_L100 && attack == &f.attack.base && cleanHit &&
                                target == hurtbox && receiver == f.target && !f.credited &&
                                f.attack.info.toucher.dmgFlags == DMG_ARROW_NORMAL;
        damage += twinNeedle ? Tesseract_TwinNeedlePoison(play, target->actor, 2.0f) : 2.0f;
    } else if (!f.signature && Tesseract_FullPower(id)) {
        damage += 1;
    }
    if (id == TESS_RECRUIT_NAVI && f.burst) {
        MarkTarget(const_cast<Actor*>(receiver), 75);
    }
    if (!f.burst && !f.credited && !(attack->atFlags & AT_BOUNCED)) {
        if (cleanHit) Tesseract_ObserveElementalHit(play, id, hurtbox, f.attack.info.toucher.dmgFlags);
        const bool ranged = (id == TESS_RECRUIT_RAURU && f.action != TESS_ACTION_L100) ||
                            (id == TESS_RECRUIT_SHEIK && f.action != TESS_ACTION_L40);
        if (ranged && damage > 0 && cleanHit && hurtbox == target && attack == &f.attack.base &&
            Tesseract_UseCanopyPath(play, target, f.shotOrigin, f.attack.info.toucher.dmgFlags)) damage += 2.0f;
    }
    if (BiggoronField(f) && f.steadyCleave != SteadyCleaveTicks && ForgeCleave(f.action) &&
        f.forge.phase != ForgePhase::Contact && !f.down && f.actor.colChkInfo.health && Mastered(id) &&
        attack == &f.attack.base && receiver->category == ACTORCAT_ENEMY && !Tesseract_IsEventTarget(receiver) &&
        Tesseract_FieldCleaveBodyTakesDamage(target) && CanReach(play, f, target->actor, f.kit->range)) {
        f.steadyCleave = SteadyCleaveTicks;
        Spark(play, f.actor.focus.pos, f.kit->color);
    }
    if (BiggoronField(f) && !f.forgedHorizonContact && damage > 0.0f && attack == &f.attack.base &&
        receiver == f.target && f.forge.phase != ForgePhase::Swing && f.forge.phase != ForgePhase::Contact &&
        (ForgeCleave(f.action) || sweepHit) && !Tesseract_IsEventTarget(receiver) &&
        EquippedArtifact(id, ArtifactEffect::ForgedHorizon) && Tesseract_FieldCleaveBodyTakesDamage(target)) {
        // Preserve the lane of the selected body contact across native actor updates.
        f.forgedHorizonContact = true;
        f.horizonHit = { f.target, sweepHit ? f.guardSweep.hits[1].foe : nullptr, Origin(f), f.target->focus.pos,
                         Actor_WorldDistXZToActor(&f.actor, f.target), f.target->world.pos.y,
                         play->gameplayFrames, f.actor.shape.rot.y, f.target->colChkInfo.health, false };
    }

    const bool lightCast = (id == TESS_RECRUIT_RAURU || id == TESS_RECRUIT_NAVI) &&
                           (f.attack.info.toucher.dmgFlags & (DMG_ARROW_LIGHT | DMG_MAGIC_LIGHT));
    if (lightCast && attack == &f.attack.base && damage > 1.0f &&
        !(target->acFlags & (AC_HARD | AC_NO_DAMAGE)) && !Tesseract_IsTrialTarget(receiver)) {
        const s32 penalty = TesseractGear::SpellDamagePenalty(id);
        if (penalty && LightHitDealsDamage(play, receiver)) damage = std::max(1.0f, damage - penalty);
    }

    if (waterAttack && attack == &f.attack.base && !(target->acFlags & (AC_HARD | AC_NO_DAMAGE))) {
        const s32 penalty = TesseractGear::WaterTechniquePenalty();
        if (penalty && damage > 1.0f) damage = std::max(1.0f, damage - penalty);
    }

    damage += CinderShotDamage(play, f, attack, target, cleanHit);
    if (ExpansionRecruit(id) && cleanHit && attack == &f.attack.base && hurtbox == target &&
        receiver == f.target && !f.credited) {
        Tesseract_TrialEvent(id, TESS_TRIAL_COMPANION_HIT, receiver);
        if (f.action == TESS_ACTION_L10 && !f.burst && GraveStrikeLanternBonus(play, f, receiver)) damage += 1.0f;
        if (!Tesseract_TrialRunning() && RecruitFinisher(f)) {
            if (std::find(OpeningFighters.begin(), OpeningFighters.end(), id) != OpeningFighters.end() &&
                (id != TESS_RECRUIT_POE_COLLECTOR || receiver->id == ACTOR_EN_POH))
                OpenForLead(play, f, f.target);
            if (id == TESS_RECRUIT_INGO && RecruitFlank(play, f, *f.target)) {
                damage += Tesseract_FullPower(id) || f.burst ? 3.0f : 2.0f;
                Spark(play, receiver->focus.pos, f.kit->color);
            }
            if (id == TESS_RECRUIT_ARCHERY_ATTENDANT && RangedThreat(f.target)) damage += 1.0f;
            if (id == TESS_RECRUIT_POE_COLLECTOR && receiver->id == ACTOR_EN_POH) damage += 2.0f;
            if (id == TESS_RECRUIT_TRAINING_GROUND_ATTENDANT &&
                (Tesseract_HeroBrokeGuard(play, receiver) || Tesseract_DaruniaOpenedGuard(f.target))) damage += 2.0f;
        }
        if (!f.burst && !Tesseract_TrialRunning() && f.action == TESS_ACTION_L25) damage += 1.0f;
        if (!f.burst && !Tesseract_TrialRunning() && f.action == TESS_ACTION_L40 &&
            GET_PLAYER(play)->focusActor == receiver) damage += 1.0f;
        if (!f.burst && !Tesseract_TrialRunning() &&
            (f.action == TESS_ACTION_PERSONAL || f.action == TESS_ACTION_MASTERY)) damage += 2.0f;
    }
    // Stalfos discard sling damage after this hook. Check the projectile actually released, since
    // the same technique can also fire a nut or an arrow. Keep contact effects without hit Power.
    const bool ignoredSling = receiver->id == ACTOR_EN_TEST && attack == &f.attack.base &&
        f.attack.info.toucher.dmgFlags == DMG_SLINGSHOT && !f.burst && !Tesseract_TrialRunning() &&
        target == &reinterpret_cast<const EnTest*>(receiver)->bodyCollider.base;
    if (sweepHit) ApplyGuardSweepPush(play, f.guardSweep, *sweepHit);
    else if (riposte || ignoredSling) f.credited = true;
    else if (!ExpansionRecruit(id) || cleanHit) CreditHit(f);
    return damage;
}

bool GuardBodyContact(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                      const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit, bool peerShield = false) {
    if ((!peerShield && (attack->atFlags & AT_BOUNCED)) || !attack->actor->update || attack->actor->init ||
        (attack->actor->room >= 0 && attack->actor->room != play->roomCtx.curRoom.num) ||
        receiver->shape != COLSHAPE_CYLINDER || receiverInfo != &reinterpret_cast<const ColliderCylinder*>(receiver)->info ||
        !Clear(play, Origin(f), hit)) return false;
    if (attack->actor->id == ACTOR_EN_ANUBICE_FIRE) {
        const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(attack->actor);
        if (attack != &fire.cylinder.base || attackInfo != &fire.cylinder.info ||
            fire.actor.params != 0 || !fire.unk_15A || (!peerShield && (attack->atFlags & AT_HIT))) return false;
    }
    const Player* player = GET_PLAYER(play);
    if (receiver->actor == &player->actor) {
        return receiver == &player->cylinder.base && !player->invincibilityTimer &&
               LivingAlly(play, TESS_RECRUIT_NONE) == receiver->actor;
    }
    for (u8 id : gSaveContext.ship.tesseract.activeParty) {
        if (id && id < TESS_RECRUIT_COUNT && LivingAlly(play, id) == receiver->actor) {
            return active[id] ? receiver == &active[id]->body.base : Tesseract_IsPilotAlly(receiver->actor);
        }
    }
    return false;
}

bool NarrowGuardApproach(PlayState* play, Actor* ally, Actor* threat) {
    const s16 yaw = Actor_WorldYawTowardActor(ally, threat);
    const Vec3f center{ ally->world.pos.x, ally->world.pos.y + 22.0f, ally->world.pos.z };
    const float x = Math_CosS(yaw) * 62.0f;
    const float z = -Math_SinS(yaw) * 62.0f;
    return !Clear(play, center, { center.x + x, center.y, center.z + z }) &&
           !Clear(play, center, { center.x - x, center.y, center.z - z }) &&
           Clear(play, ally->focus.pos, threat->focus.pos);
}

bool RecruitGuardCovers(PlayState* play, Fighter& f, Actor* ally, Actor* threat, bool projectile, bool heavy) {
    if (ally == &f.actor) return true;
    const float distance = Actor_WorldDistXZToActor(&f.actor, ally);
    const float reach = f.burst ? 68.0f : f.action == TESS_ACTION_PERSONAL || f.action == TESS_ACTION_MASTERY
                                           ? 50.0f : 35.0f;
    switch (f.kit->id) {
        case TESS_RECRUIT_MIDO:
            return !projectile && distance <= reach + 24.0f;
        case TESS_RECRUIT_TALON:
            return !projectile && distance <= reach;
        case TESS_RECRUIT_MEDIGORON:
            return !projectile && heavy && distance <= reach;
        case TESS_RECRUIT_CARPENTER_BOSS:
            return !projectile && distance <= reach + 16.0f;
        case TESS_RECRUIT_RESCUED_CARPENTER:
            // Cover the body hit from the side of an open lane. The recruit body has no OC collision.
            return !projectile && distance <= reach + 18.0f && NarrowGuardApproach(play, ally, threat);
        case TESS_RECRUIT_HYRULE_GUARD: {
            const u8 recipient = Tesseract_FieldFighterId(ally);
            if (distance > 76.0f || recipient >= TESS_RECRUIT_COUNT) return false;
            const Fighter* caster = active[recipient];
            return caster && (IsCaster(recipient) || (caster->windup && caster->kit->role == RecruitRole::Support));
        }
        default:
            return false;
    }
}

bool SameRecruitGuardContact(const Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                            const Collider* receiver, const ColliderInfo* receiverInfo) {
    const auto& contact = f.recruitGuardContact;
    return contact.attack == attack && contact.attackInfo == attackInfo && contact.receiver == receiver &&
           contact.receiverInfo == receiverInfo && contact.recipient == receiver->actor;
}

bool DefendWithRecruitGuard(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                           const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit, bool projectile) {
    if (f.recruitGuardContact.attack && f.blockFrame == play->gameplayFrames) {
        return !(attack->atFlags & AT_BOUNCED) && SameRecruitGuardContact(f, attack, attackInfo, receiver, receiverInfo);
    }
    Actor* threat = attack->actor;
    Actor* ally = receiver->actor;
    const u8 id = f.kit->id;
    const bool heavy = attackInfo->toucher.damage >= 0x10;
    const bool stopProjectile = projectile && id == TESS_RECRUIT_HYRULE_GUARD;
    if (!RecruitGuardReady(play, f) || (receiver->acFlags & AC_NO_DAMAGE) ||
        (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) || attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        std::fabs(ally->world.pos.y - f.actor.world.pos.y) > 60.0f ||
        (stopProjectile && ((attack->atFlags & AT_HIT) || !NativeGuardProjectile(play, attack))) ||
        !GuardBodyContact(play, f, attack, attackInfo, receiver, receiverInfo, hit)) return false;

    const s16 angle = Actor_WorldYawTowardActor(&f.actor, threat) - f.actor.shape.rot.y;
    if (std::abs(static_cast<int>(angle)) > 0x4800 || !RecruitGuardCovers(play, f, ally, threat, projectile, heavy)) {
        return false;
    }

    const bool post = id == TESS_RECRUIT_CARPENTER_BOSS;
    if (post && f.recruitGuardUsed && f.blockedThreat == threat) return false;
    if (post && !f.recruitGuardUsed) {
        // Hold the position for a second attacker within the original stance window.
        f.recruitGuardUsed = true;
    } else {
        f.guarding = f.cityWallGuardBonus = 0;
        if (!projectile && Tesseract_FieldCanTarget(play, threat)) {
            f.target = threat;
            f.follow = 2;
            if (id == TESS_RECRUIT_HYRULE_GUARD) f.recruitGuardUsed = ally != &f.actor;
            if (id == TESS_RECRUIT_MEDIGORON && heavy) OpenForLead(play, f, threat);
        }
    }

    f.recentBlock = 18;
    f.blockedThreat = threat;
    f.blockFrame = play->gameplayFrames;
    f.recruitGuardContact = { attack, attackInfo, receiver, receiverInfo, ally, stopProjectile };
    if (ally != &f.actor) ProtectedAlly(f);
    if (ally != &f.actor || f.burst) {
        // Signal the actual recipient only after the hit has been intercepted.
        const auto& party = gSaveContext.ship.tesseract.activeParty;
        const u8 recipients[] = { TESS_RECRUIT_NONE, party[0], party[1] };
        for (u8 recipient : recipients) {
            if (recipient >= TESS_RECRUIT_COUNT || LivingAlly(play, recipient) != ally) continue;
            f.animation.aid = { 1ULL << recipient, play->gameplayFrames, play->roomCtx.curRoom.num,
                                RecruitAidKind::None, recipient, f.burst };
            break;
        }
    }
    if (!f.burst) Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
    Spark(play, hit, f.kit->color);
    return true;
}

bool GuardedSpell(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                  const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    // A native shield also stamps AT_HIT. Only the actual stance peer can still be protected.
    const auto& stance = f.shieldStance;
    const bool peerShield = stance.ticks && receiver->actor != &GET_PLAYER(play)->actor &&
                            stance.shieldFrame == play->gameplayFrames && stance.shieldContact == attack;
    if (!GuardBodyContact(play, f, attack, attackInfo, receiver, receiverInfo, hit, peerShield) ||
        Tesseract_CreatureMixedSlash(play, attack, receiver->actor)) return false;
    const u8 affinity = TesseractGear::IncomingAffinity(*attack->actor, attackInfo->toucher.effect);
    return affinity == TESS_AFFINITY_FIRE || affinity == TESS_AFFINITY_ICE || affinity == TESS_AFFINITY_MAGIC ||
           Tesseract_CreatureLightRing(attack) ||
           Tesseract_CreatureShadowSpot(attack) || Tesseract_CreatureIceBolt(attack) ||
           Tesseract_CreatureHoardedFire(attack);
}

bool HollowGuardSpell(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                      const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    return f.guardDrawback.hollow && GuardedSpell(play, f, attack, attackInfo, receiver, receiverInfo, hit);
}

bool AbsorbShieldStance(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                       const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& stance = f.shieldStance;
    if (!stance.ticks || f.action != TESS_ACTION_L70 || !f.guarding || f.burst || Tesseract_TrialRunning() ||
        (receiver->acFlags & AC_NO_DAMAGE) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !Tesseract_CanUseTechnique(TESS_RECRUIT_NABOORU, TESS_ACTION_L70) ||
        LivingAlly(play, TESS_RECRUIT_NABOORU) != &f.actor || !VisibleInRoom(play, attack->actor) ||
        !Clear(play, Origin(f), hit)) return false;

    Actor* threat = attack->actor;
    const s16 angle = Actor_WorldYawTowardActor(&f.actor, threat) - f.actor.shape.rot.y;
    if (std::abs(static_cast<int>(angle)) > 0x4800) return false;
    Player* player = GET_PLAYER(play);
    Actor* target = receiver->actor;
    const u32 frame = play->gameplayFrames;
    const bool lead = target == &player->actor;
    const bool leadShieldContact = stance.shieldContact && stance.shieldFrame == frame;
    if (lead && (receiver != &player->cylinder.base || player->invincibilityTimer || leadShieldContact)) return false;
    if ((attack->atFlags & AT_BOUNCED) && (lead || !leadShieldContact || stance.shieldContact != attack)) return false;

    auto charge = std::find_if(stance.charges.begin(), stance.charges.end(),
                               [target](const AllyWard::Charge& c) { return c.ally == target; });
    TesseractFighterSheet sheet{};
    if (charge == stance.charges.end() || !WardChargeActive(stance, *charge) ||
        NearbyWardAlly(play, f, charge->id, sheet) != target) return false;
    if (charge->contact) {
        if (charge->contact != attack || charge->threat != threat || frame - charge->contactFrame > 1) return false;
        charge->contactFrame = frame;
        return true;
    }

    charge->contact = attack;
    charge->threat = threat;
    charge->contactFrame = frame;
    charge->hit = hit;
    charge->pending = true;
    charge->spell = HollowGuardSpell(play, f, attack, attackInfo, receiver, receiverInfo, hit);
    const u32 age = frame - stance.shieldRelayFrame;
    const bool peerShield = !lead && leadShieldContact && stance.shieldContact == attack;
    charge->shieldRelay = stance.shieldRelayCopy && age > 0 && age <= TesseractGear::ShieldRelayBlockTicks &&
                          GuardBodyContact(play, f, attack, attackInfo, receiver, receiverInfo, hit, peerShield);
    NoteWatchfulBlock(play, f, attack, attackInfo, receiver, receiverInfo, true);
    return true;
}

extern "C" void Tesseract_AnubisFireballSpawned(PlayState* play, const Actor* caster, const Actor* fireball) {
    if (!fireball || counterspellWards.empty()) return;
    const auto found = std::find_if(counterspellWards.begin(), counterspellWards.end(),
                                    [caster](const CounterspellWard& ward) { return ward.caster == caster; });
    if (found != counterspellWards.end() && !found->fireball && found->frame != play->gameplayFrames &&
        LiveCounterspellWard(play, *found, TesseractGear::WornCounterspellBellCopy())) {
        found->fireball = fireball;
    }
}

bool KeptVowContact(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                    const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    return f.keptVow.installed && f.guarding && LiveKeptVow(play, f) &&
           GuardBodyContact(play, f, attack, attackInfo, receiver, receiverInfo, hit);
}

bool AbsorbDeepAnchor(PlayState* play, Fighter& ruto, const Collider* attack, const ColliderInfo* attackInfo,
                      const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    auto& shield = ruto.deepAnchor;
    const Actor* threat = attack->actor;
    if (receiver != &ruto.body.base || receiverInfo != &ruto.body.info || receiver->actor != &ruto.actor ||
        !shield.copy || TesseractGear::WornDeepAnchorCopy() != shield.copy || Tesseract_TrialRunning() ||
        LivingAlly(play, TESS_RECRUIT_RUTO) != &ruto.actor || ruto.down || ruto.recovery || ruto.hitProtection ||
        !(attack->atFlags & AT_ON) || (attack->atFlags & AT_BOUNCED) ||
        (receiver->acFlags & (AC_HARD | AC_NO_DAMAGE)) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        attackInfo->toucher.effect != HIT_SPECIAL_EFFECT_KNOCKBACK || !VisibleInRoom(play, threat) ||
        threat->id != ACTOR_EN_WF || !Clear(play, Origin(ruto), hit)) return false;

    const auto& wolf = *reinterpret_cast<const EnWf*>(threat);
    if (attack != &wolf.colliderSpheres.base ||
        (attackInfo != &wolf.colliderSpheresElements[0].info && attackInfo != &wolf.colliderSpheresElements[1].info) ||
        wolf.action != WOLFOS_ACTION_SLASH || wolf.slashStatus <= 0) return false;

    // Both active claw windows belong to this one committed slash. Other bodies still get their own contacts.
    if (shield.spent) return shield.threat == threat && shield.swing == wolf.slashSequence;
    if (std::none_of(ruto.tethered.begin(), ruto.tethered.end(),
                     [&](Actor* anchor) { return RutoWaterTarget(play, ruto, anchor); })) return false;
    shield.threat = threat;
    shield.swing = wolf.slashSequence;
    shield.spent = true;
    Spark(play, hit, ruto.kit->color);
    return true;
}

bool TryCounterpartDodge(PlayState* play, Fighter& f, const Collider* attack, const ColliderInfo* attackInfo,
                         const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f hit) {
    if (receiver != &f.body.base || receiverInfo != &f.body.info || attack->actor != f.target ||
        !CounterpartOrderTarget(play, f, f.target, TESS_ACTION_L40, true) ||
        (receiver->acFlags & (AC_NO_DAMAGE | AC_BOUNCED)) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
        attackInfo->toucher.damage <= receiverInfo->bumper.defense ||
        !GuardBodyContact(play, f, attack, attackInfo, receiver, receiverInfo, hit)) return false;
    const auto& foe = *reinterpret_cast<const EnTest*>(f.target);
    if (attack != &foe.swordCollider.base || attackInfo != &foe.swordCollider.info ||
        foe.swordTellFrame != f.counterpartDodgeTell || play->gameplayFrames - foe.swordATFrame != 1u ||
        foe.actionFunc != EnTest_SlashDown || foe.meleeWeaponState <= 0) return false;
    if (f.follow) return true;

    // Move only after the selected sword actually reaches this fighter's body.
    Vec3f goal = f.actor.world.pos;
    const s16 side = static_cast<s16>(Actor_WorldYawTowardActor(f.target, &f.actor) + 0x4000);
    goal.x += Math_SinS(side) * CounterpartDodgeDistance;
    goal.z += Math_CosS(side) * CounterpartDodgeDistance;
    if (!Step(play, f.actor, goal, CounterpartDodgeDistance)) return false;
    f.moving = true;
    ClearActionPose(f);
    f.animation.dodgeTicks = 3;
    Collider_UpdateCylinder(&f.actor, &f.body);
    f.evade = 0;
    f.follow = 2;
    Tesseract_RecordContribution(f.kit->id, TESS_OUTCOME_GUARD);
    Spark(play, hit, f.kit->color);
    return true;
}

bool ResolveRecruitProtection(PlayState* play, const Collider& attack, const ColliderInfo& strike,
                              const Collider& receiver, const ColliderInfo& body, Vec3f hit, bool projectile) {
    if ((attack.atFlags & AT_BOUNCED) || (receiver.acFlags & AC_NO_DAMAGE) || (body.bumperFlags & BUMP_NO_DAMAGE) ||
        strike.toucher.damage <= body.bumper.defense || !attack.actor->update ||
        (attack.actor->room >= 0 && attack.actor->room != play->roomCtx.curRoom.num)) return false;
    auto* link = GET_PLAYER(play);
    u8 recipient = TESS_RECRUIT_NONE;
    if (receiver.actor == &link->actor) {
        if (&receiver != &link->cylinder.base || &body != &link->cylinder.info || link->invincibilityTimer ||
            (link->stateFlags1 & PLAYER_STATE1_SHIELDING)) return false;
    } else {
        recipient = Tesseract_FieldFighterId(receiver.actor);
        if (recipient < TESS_RECRUIT_COUNT) {
            if (&receiver != &active[recipient]->body.base || &body != &active[recipient]->body.info) return false;
        } else {
            // Pilot allies register a native damage cylinder outside the field fighter array.
            if (receiver.shape != COLSHAPE_CYLINDER ||
                &body != &reinterpret_cast<const ColliderCylinder&>(receiver).info) return false;
            for (u8 pilot : { TESS_RECRUIT_SARIA, TESS_RECRUIT_DARUNIA }) {
                if (Tesseract_PilotAlly(pilot) == receiver.actor && LivingAlly(play, pilot) == receiver.actor) {
                    recipient = pilot;
                    break;
                }
            }
            if (recipient >= TESS_RECRUIT_COUNT) return false;
        }
    }
    for (const u8 id : { TESS_RECRUIT_ZORA_SHOPKEEPER, TESS_RECRUIT_KING_ZORA, TESS_RECRUIT_LAKESIDE_SCIENTIST }) {
        Fighter* source = active[id];
        if (!source) continue;
        if (id == TESS_RECRUIT_KING_ZORA) {
            const s16 angle = Actor_WorldYawTowardActor(&source->actor, attack.actor) - source->actor.shape.rot.y;
            if (!source->guarding || source->recovery || projectile || std::abs(static_cast<int>(angle)) > 0x4800 ||
                Actor_WorldDistXZToActor(&source->actor, receiver.actor) > 95.0f ||
                std::fabs(source->actor.world.pos.y - receiver.actor->world.pos.y) > 45.0f ||
                !Clear(play, Origin(*source), hit)) continue;
        }
        for (auto& ward : source->recruitProtection) {
            if (ward.ally != receiver.actor || ward.id != recipient || !AidProtectionLive(play, *source, ward)) continue;
            if (id == TESS_RECRUIT_LAKESIDE_SCIENTIST) {
                if (ward.affinity != TESS_AFFINITY_COUNT) continue;
                u8 affinity = TesseractGear::IncomingAffinity(*attack.actor, strike.toucher.effect);
                if (Tesseract_CreatureLightRing(&attack)) affinity = TESS_AFFINITY_LIGHT;
                if (Tesseract_CreatureShadowSpot(&attack)) affinity = TESS_AFFINITY_SHADOW;
                if (Tesseract_CreatureHoardedFire(&attack)) affinity = TESS_AFFINITY_FIRE;
                if (Tesseract_CreatureIceBolt(&attack)) continue; // The bolt uses its own resistance calculation.
                if (affinity == TESS_AFFINITY_PHYSICAL || affinity == TESS_AFFINITY_POISON) continue;
                ward.affinity = affinity;
                Spark(play, hit, source->kit->color);
                continue;
            }
            if (ward.contact) {
                if (ward.contact == &attack) return true;
                continue;
            }
            ward.contact = &attack;
            ward.contactFrame = play->gameplayFrames;
            if (!ward.paid) Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            Spark(play, hit, source->kit->color);
            return true;
        }
    }
    return false;
}

extern "C" bool Tesseract_FieldDefends(PlayState* play, const Collider* attack, const ColliderInfo* attackInfo,
                                      const Collider* receiver, const ColliderInfo* receiverInfo, Vec3f* hit) {
    if (!Tesseract_TrialAllowsReceiver(attack, receiver)) return true;
    if (!attack->actor || !receiver->actor || !(attack->atFlags & AT_TYPE_ENEMY) || !FieldActive(play)) {
        return false;
    }
    const auto partyFighter = [](u8 id) { return Tesseract_IsInParty(id) ? active[id] : nullptr; };
    Fighter* navi = partyFighter(TESS_RECRUIT_NAVI);
    Fighter* rauru = partyFighter(TESS_RECRUIT_RAURU);
    Fighter* nabooru = partyFighter(TESS_RECRUIT_NABOORU);
    if (receiver->acFlags & AC_HARD) {
        if (nabooru && nabooru->guardDrawback.hollow) {
            auto& guard = nabooru->guardDrawback;
            if (receiver == &GET_PLAYER(play)->shieldQuad.base) guard.shieldFrame = play->gameplayFrames;
            if (guard.contact == attack && guard.frame == play->gameplayFrames) guard.contact = nullptr;
            // NoteWardShieldContact below vetoes the lead alone. Other hard surfaces veto both.
            if (receiver != &GET_PLAYER(play)->shieldQuad.base) {
                for (auto& charge : nabooru->shieldStance.charges) {
                    if (charge.contact == attack && charge.contactFrame == play->gameplayFrames) charge.spell = false;
                }
            }
        }
        if (nabooru && nabooru->circleReply.spell && nabooru->blockFrame == play->gameplayFrames) {
            auto& reply = nabooru->circleReply;
            // A hard stop on this attack wins. Any shield bounce also takes priority over Link's body.
            if (reply.spell == attack || (reply.blockedLead && receiver == &GET_PLAYER(play)->shieldQuad.base)) {
                reply = {};
            }
        }
        if (nabooru && nabooru->shieldStance.shieldRelayCopy) {
            for (auto& charge : nabooru->shieldStance.charges) {
                if (charge.contact == attack && charge.contactFrame == play->gameplayFrames &&
                    (receiver != &GET_PLAYER(play)->shieldQuad.base || charge.id == TESS_RECRUIT_NONE)) {
                    charge.shieldRelay = false;
                }
            }
        }
        // A later hard receiver on this very attack supersedes a provisional soft stop.
        if (nabooru && nabooru->keptVow.contact == attack && nabooru->keptVow.frame == play->gameplayFrames) {
            nabooru->keptVow = {};
        }
        if (receiver == &GET_PLAYER(play)->shieldQuad.base) {
            NoteSharedTorchShield(play);
            if (auto* biggoron = partyFighter(TESS_RECRUIT_BIGGORON)) {
                auto& pending = biggoron->forgeDoorHit;
                // Only this missile's shield contact refunds its provisional Lead interception.
                if (pending.attack == attack && pending.threat == attack->actor && !pending.peer &&
                    pending.frame == play->gameplayFrames) pending = {};
            }
            if (navi) NoteWardShieldContact(play, navi->naviWard, attack);
            if (rauru) NoteWardShieldContact(play, rauru->spellWard, attack);
            if (auto* ruto = partyFighter(TESS_RECRUIT_RUTO)) {
                auto& ward = ruto->spellWard;
                NoteWardShieldContact(play, ward, attack);
                auto& lead = ward.charges[0];
                // Any bounce on Link's shield wins over his body for this pass.
                if (lead.pending && lead.id == TESS_RECRUIT_NONE && lead.contactFrame == ward.shieldFrame) {
                    lead = {};
                }
            }
            if (nabooru) {
                NoteWardShieldContact(play, nabooru->shieldStance, attack);
                if (watchfulFriend.copy) watchfulFriend.shieldFrame = play->gameplayFrames;
                auto& solar = nabooru->solarWard;
                if (solar.ticks) {
                    NoteWardShieldContact(play, solar, attack);
                    auto& lead = solar.charges[0];
                    // A native shield bounce takes priority over Link's body for the whole pass.
                    if (lead.id == TESS_RECRUIT_NONE && lead.pending && lead.contactFrame == solar.shieldFrame) {
                        lead.contact = nullptr;
                        lead.threat = nullptr;
                        lead.pending = false;
                    }
                }
                if (nabooru->mirrorProjectile == attack->actor && attack->actor->id == ACTOR_EN_ANUBICE_FIRE &&
                    attack == &reinterpret_cast<const EnAnubiceFire*>(attack->actor)->cylinder.base) {
                    if (IsMirrorReturn(nabooru->action)) nabooru->guarding = 0;
                    nabooru->mirrorProjectile = nullptr;
                    nabooru->mirrorPending = false;
                }
            }
        }
        return false;
    }
    Actor* target = receiver->actor;
    if (target != &GET_PLAYER(play)->actor && target->id != actorId && !Tesseract_IsPilotAlly(target)) {
        return false;
    }
    Actor* threat = attack->actor;
    const bool projectile = threat->id == ACTOR_EN_ANUBICE_FIRE || threat->id == ACTOR_EN_NUTSBALL ||
                            (threat->id == ACTOR_EN_OKUTA && threat->params == 0x10) || Tesseract_TrialProjectile(attack);
    const bool magic = threat->id == ACTOR_EN_ANUBICE_FIRE;
    for (Fighter* defender : active) {
        if (!defender || defender->down || defender->actor.room != play->roomCtx.curRoom.num ||
            !Tesseract_IsInParty(defender->kit->id)) continue;
        Fighter& f = *defender;
        const u8 id = f.kit->id;
        if (id == TESS_RECRUIT_KING_ZORA && f.guarding && !Tesseract_TrialRunning()) continue;
        if (id == TESS_RECRUIT_BIGGORON &&
            AbsorbForgeDoor(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) return true;
        if (Tesseract_IsTrialTarget(threat) && !Tesseract_TrialNeeds(id, TESS_TRIAL_WARD) &&
            !Tesseract_TrialNeeds(id, TESS_TRIAL_BLOCK) && !Tesseract_TrialNeeds(id, TESS_TRIAL_PROJECTILE_GUARD) &&
            !Tesseract_TrialNeeds(id, TESS_TRIAL_EVADE)) continue;
        if (id == TESS_RECRUIT_NABOORU && f.shieldStance.ticks) {
            if (AbsorbShieldStance(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) return true;
            continue;
        }
        if (id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() && f.guarding &&
            IsMirrorReturn(f.action)) {
            const bool damaging = !(receiver->acFlags & AC_NO_DAMAGE) && !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE) &&
                                  attackInfo->toucher.damage > receiverInfo->bumper.defense;
            const s16 angle = Actor_WorldYawTowardPoint(&f.actor, &threat->world.pos) - f.actor.shape.rot.y;
            if (!damaging || (attack->atFlags & AT_BOUNCED) || std::abs(static_cast<int>(angle)) > 0x4800 ||
                !Tesseract_CanUseTechnique(id, f.action) || LivingAlly(play, id) != &f.actor ||
                !VisibleInRoom(play, threat) || !Clear(play, Origin(f), *hit) ||
                (target == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer)) continue;

            TesseractFighterSheet sheet{};
            if (!magic || threat != f.mirrorProjectile || threat->params != 0 || (attack->atFlags & AT_HIT) ||
                (target != &f.actor && NearbyWardAlly(play, f, TESS_RECRUIT_NONE, sheet) != target)) continue;

            const auto& fire = *reinterpret_cast<const EnAnubiceFire*>(threat);
            if (attack != &fire.cylinder.base || !fire.unk_15A) continue;
            Vec3f at = fire.actor.world.pos;
            Actor* destination = MirrorReturnTarget(play, f, at);
            if (!destination || Math_Vec3f_DistXYZ(&at, &destination->focus.pos) < 1.0f) continue;

            // Keep the ball enemy-aligned until the native shield-quad check finishes.
            if (!f.mirrorPending) {
                f.mirrorHit = *hit;
                f.mirrorDamage = attackInfo->toucher.damage;
                f.mirrorPending = true;
            }
            NoteWatchfulBlock(play, f, attack, attackInfo, receiver, receiverInfo, true);
            return true;
        }
        if (id == TESS_RECRUIT_NABOORU && f.mirrorPending && threat != f.mirrorProjectile) continue;
        const u32 blockAge = play->gameplayFrames - f.blockFrame;
        if (f.riposteSwing.action && f.blockedThreat == threat && blockAge <= 2) {
            const auto& stalfos = *reinterpret_cast<const EnTest*>(threat);
            const bool ownSword = receiver == &f.body.base && receiverInfo == &f.body.info &&
                                  attack == &stalfos.swordCollider.base && attackInfo == &stalfos.swordCollider.info &&
                                  stalfos.meleeWeaponState > 0 && stalfos.actionFunc == f.riposteSwing.action &&
                                  stalfos.skelAnime.animation == f.riposteSwing.animation &&
                                  stalfos.skelAnime.curFrame >= f.riposteSwing.frame;
            const bool gauntlet = IsGauntletCounter(f);
            const bool replying = ownSword && f.follow && f.heavyBlock == threat &&
                                  (gauntlet || ChoosesNabooruRiposte(play, f));
            const bool released = !f.heavyBlock && (IsNabooruRiposte(f) || (gauntlet && !f.signature));
            if (ownSword && !f.recovery && !f.burst && !Tesseract_TrialRunning() &&
                (gauntlet || Tesseract_CanUseTechnique(id, TESS_ACTION_L55)) &&
                (blockAge == 0 || replying || released)) return true;
            // The selected counter protects only this sword's contact with Nabooru's own body.
            if (!blockAge) continue;
        }
        if (IsRecruitGuard(f)) {
            if (!Tesseract_TrialRunning()) {
                if (DefendWithRecruitGuard(play, f, attack, attackInfo, receiver, receiverInfo, *hit, projectile)) {
                    return true;
                }
                continue;
            }
            if (f.blockedThreat == threat && !blockAge) {
                if (SameRecruitGuardContact(f, attack, attackInfo, receiver, receiverInfo)) return true;
                continue;
            }
        } else if (f.blockedThreat == threat && !blockAge) {
            if (BiggoronField(f) && f.action == TESS_ACTION_L10 && target != &f.actor) continue;
            return true;
        }
        if (IsCounterpartTechnique(f) && f.action == TESS_ACTION_L40 && (f.evade || f.follow)) {
            if (TryCounterpartDodge(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) return true;
            continue;
        }
        if (f.evade && target == &f.actor) {
            f.evade = 0;
            f.recovery = 7;
            if (!IsImpaFieldTechnique(f) && Tesseract_CanUseTechnique(id, TESS_ACTION_PERSONAL)) f.follow = 2;
            Tesseract_TrialEvent(id, TESS_TRIAL_EVADE, threat);
            Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
            Spark(play, *hit, f.kit->color);
            return true;
        }
        if (id == TESS_RECRUIT_RUTO && projectile &&
            AbsorbRutoWaterGuard(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) return true;
        if (!f.guarding && !f.ward) continue;
        if (f.ward && (id == TESS_RECRUIT_DARUNIAS_SON || id == TESS_RECRUIT_SKULLTULA_FAMILY)) {
            Actor* ally = id == TESS_RECRUIT_DARUNIAS_SON ? &f.actor : LivingAlly(play, f.freedAlly);
            if (target != ally || (attack->atFlags & AT_BOUNCED) || !Clear(play, Origin(f), *hit) ||
                (receiver->acFlags & AC_NO_DAMAGE) || (receiverInfo->bumperFlags & BUMP_NO_DAMAGE) ||
                attackInfo->toucher.damage <= receiverInfo->bumper.defense) continue;
        }
        const bool recruitGuard = ExpansionRecruit(id) && f.kit->role == RecruitRole::Guard && f.guarding;
        const float guardReach = f.burst ? 68.0f : f.action == TESS_ACTION_PERSONAL ? 50.0f : 35.0f;
        const bool guardingAlly = recruitGuard && !projectile && !f.recovery && !f.hitProtection &&
                                  Actor_WorldDistXZToActor(&f.actor, target) <= guardReach &&
                                  Clear(play, Origin(f), *hit) && !(attack->atFlags & AT_BOUNCED);
        if (&f.actor != target && (Actor_WorldDistXZToActor(&f.actor, target) > 83 ||
            (!f.ward && id != TESS_RECRUIT_NABOORU && !guardingAlly))) continue;
        if (std::fabs(target->world.pos.y - f.actor.world.pos.y) > 60) continue;
        if (f.ward) {
            if (id == TESS_RECRUIT_RUTO && !projectile) continue;
            f.ward = 0;
            Tesseract_TrialEvent(id, TESS_TRIAL_WARD, threat);
            Tesseract_RecordContribution(id, TESS_OUTCOME_SUPPORT);
            if (IsWardTechnique(id, f.action, f.burst)) ProtectedAlly(f);
        } else {
            s16 angle = Actor_WorldYawTowardPoint(&f.actor, &threat->world.pos) - f.actor.shape.rot.y;
            if (std::abs(static_cast<int>(angle)) > 0x4800) continue;
            const bool realContact = !(receiver->acFlags & AC_NO_DAMAGE) && !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE) &&
                attackInfo->toucher.damage > receiverInfo->bumper.defense;
            if (recruitGuard && (!realContact || f.recovery || f.hitProtection ||
                (!guardingAlly && !Clear(play, Origin(f), *hit)) || (attack->atFlags & AT_BOUNCED) ||
                (target == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer))) continue;
            if (f.cityWallGuardBonus && f.guarding <= f.cityWallGuardBonus &&
                (projectile || !realContact || !PlainCityWallGuard(f))) continue;
            const bool setFeet = BiggoronField(f) && f.action == TESS_ACTION_L10;
            if (setFeet) {
                if (!realContact || !Tesseract_CanUseTechnique(id, TESS_ACTION_L10)) continue;
                f.setFeetContact = !projectile && attackInfo->toucher.damage >= 0x10 &&
                    !(attack->atFlags & AT_BOUNCED) && target == LivingAlly(play, id) &&
                    VisibleInRoom(play, threat) && CanReach(play, f, threat, f.kit->range) && Clear(play, Origin(f), *hit);
            }
            f.circleReply = {};
            if (id == TESS_RECRUIT_NABOORU) f.riposteSwing = {};
            if (id == TESS_RECRUIT_NABOORU && !f.burst && !Tesseract_TrialRunning() && !projectile && realContact &&
                receiver == &f.body.base && receiverInfo == &f.body.info && target == LivingAlly(play, id) &&
                attackInfo->toucher.damage >= 0x10 && !(attack->atFlags & AT_BOUNCED) &&
                (IsGauntletCounter(f) || Tesseract_CanUseTechnique(id, TESS_ACTION_L55)) &&
                VisibleInRoom(play, threat) && CanReach(play, f, threat, f.kit->range) &&
                Clear(play, Origin(f), *hit)) {
                if (!(receiver->acFlags & (AC_HARD | AC_BOUNCED)) &&
                    (attackInfo->toucher.effect == HIT_SPECIAL_EFFECT_NONE ||
                     attackInfo->toucher.effect == HIT_SPECIAL_EFFECT_KNOCKBACK)) {
                    ForgeRingHeavyBlock(play, f);
                }
                f.heavyBlock = threat;
                if (threat->id == ACTOR_EN_TEST) {
                    const auto& stalfos = *reinterpret_cast<const EnTest*>(threat);
                    if (attack == &stalfos.swordCollider.base && attackInfo == &stalfos.swordCollider.info &&
                        stalfos.meleeWeaponState > 0 && (IsGauntletCounter(f) || ChoosesNabooruRiposte(play, f))) {
                        f.riposteSwing = { stalfos.actionFunc, stalfos.skelAnime.animation, stalfos.skelAnime.curFrame };
                    }
                }
            }
            const bool vowed = realContact && KeptVowContact(play, f, attack, attackInfo, receiver, receiverInfo, *hit);
            if (magic && id == TESS_RECRUIT_NABOORU && (f.burst || f.action == TESS_ACTION_L10 ||
                f.action == TESS_ACTION_L40 || f.action == TESS_ACTION_L100 || Tesseract_CanUseTechnique(id,TESS_ACTION_PERSONAL))) {
                auto& fire = *reinterpret_cast<EnAnubiceFire*>(threat);
                const bool eligibleReflection = attack == &fire.cylinder.base && threat->params == 0 &&
                    fire.unk_15A && realContact && !(attack->atFlags & AT_BOUNCED) && Clear(play, Origin(f), *hit);
                if (!f.burst && !Tesseract_TrialRunning()) {
                    if (!eligibleReflection || (attack->atFlags & AT_HIT) || !VisibleInRoom(play, threat) ||
                        (target == &GET_PLAYER(play)->actor && GET_PLAYER(play)->invincibilityTimer)) continue;
                    if (f.mirrorPending) {
                        if (f.mirrorProjectile == threat) {
                            NoteWatchfulBlock(play, f, attack, attackInfo, receiver, receiverInfo, true);
                            return true;
                        }
                        continue;
                    }
                    // Keep the projectile enemy-aligned until Link's shield has also been checked.
                    f.mirrorProjectile = threat;
                    f.mirrorHit = *hit;
                    f.mirrorPending = true;
                    NoteWatchfulBlock(play, f, attack, attackInfo, receiver, receiverInfo, true);
                    if (vowed) {
                        f.keptVow.contact = attack;
                        f.keptVow.frame = play->gameplayFrames;
                    }
                    return true;
                }
                const auto velocity = fire.actor.velocity;
                ReflectAnubisFireball(fire, { -velocity.x, -velocity.y, -velocity.z });
                if (eligibleReflection) {
                    GiveSolarWard(play, f);
                    NoteWatchfulBlock(play, f, attack, attackInfo, receiver, receiverInfo, false);
                }
            } else if (id == TESS_RECRUIT_NABOORU) {
                NoteWatchfulBlock(play, f, attack, attackInfo, receiver, receiverInfo, false);
                if (realContact && HollowGuardSpell(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) {
                    f.guardDrawback.contact = attack;
                    f.guardDrawback.frame = play->gameplayFrames;
                    f.guardDrawback.lead = target == &GET_PLAYER(play)->actor;
                }
            }
            if (vowed) {
                f.keptVow.contact = attack;
                f.keptVow.frame = play->gameplayFrames;
            }
            const bool earlyGuard = id == TESS_RECRUIT_COUNTERPART && f.guarding >= 16 + f.cityWallGuardBonus;
            f.guarding = 0;
            f.cityWallGuardBonus = 0;
            f.recentBlock = 18;
            if (!setFeet && Tesseract_FieldCanTarget(play, threat)) {
                const bool cleanBlock = earlyGuard && realContact && !f.recovery && !projectile &&
                    !(attack->atFlags & AT_BOUNCED) && IsMasterySignature(f) &&
                    receiver == &f.body.base && receiverInfo == &f.body.info &&
                    target == LivingAlly(play, id) && CanReach(play, f, threat, f.kit->range) &&
                    Clear(play, Origin(f), *hit);
                const bool stalwart = (id == TESS_RECRUIT_NABOORU || id == TESS_RECRUIT_COUNTERPART) &&
                    realContact && !magic && !(attack->atFlags & AT_BOUNCED) &&
                    (attackInfo->toucher.effect == HIT_SPECIAL_EFFECT_NONE ||
                     attackInfo->toucher.effect == HIT_SPECIAL_EFFECT_KNOCKBACK) &&
                    EquippedBasicPrefix(id, BasicPrefix::Stalwart);
                f.target = threat;
                f.follow = cleanBlock || stalwart ? 1 : 2;
                if (id == TESS_RECRUIT_NABOORU && realContact && !projectile && !(attack->atFlags & AT_BOUNCED) &&
                    !(receiver->acFlags & AC_HARD) && !Tesseract_TrialRunning() && FieldActive(play) &&
                    LivingAlly(play, id) == &f.actor) {
                    if (const u32 copy = TesseractGear::WornCircleGuardCopy()) {
                        f.circleReply = { threat, copy };
                    } else if (f.answerGuardCopy && f.answerGuardCopy == TesseractGear::WornWardensAnswerCopy() &&
                               (target != &GET_PLAYER(play)->actor ||
                                !(GET_PLAYER(play)->shieldQuad.base.acFlags & AC_BOUNCED)) &&
                               GuardedSpell(play, f, attack, attackInfo, receiver, receiverInfo, *hit)) {
                        f.circleReply = { threat, f.answerGuardCopy };
                        f.circleReply.spell = attack;
                        f.circleReply.blockedLead = target == &GET_PLAYER(play)->actor;
                    }
                }
                f.quickCounter = cleanBlock;
                if (cleanBlock) {
                    Tesseract_CreaturePackmateParried(play, attack, attackInfo);
                    f.cooldown = std::min(f.cooldown, 14);
                    f.signatureCooldown = std::min(f.signatureCooldown, 32);
                }
            }
            f.answerGuardCopy = 0;
            Tesseract_TrialEvent(id, projectile ? TESS_TRIAL_PROJECTILE_GUARD : TESS_TRIAL_BLOCK, threat);
            if (!recruitGuard || !f.burst) Tesseract_RecordContribution(id, TESS_OUTCOME_GUARD);
        }
        Spark(play, *hit, f.kit->color);
        f.blockedThreat = threat;
        f.blockFrame = play->gameplayFrames;
        if (recruitGuard) f.recruitGuardContact = { attack, attackInfo, receiver, receiverInfo, target, false };
        return true;
    }
    auto* ruto = partyFighter(TESS_RECRUIT_RUTO);
    return (rauru && AbsorbRauruWard(play, *rauru, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           (navi && AbsorbNaviWard(play, *navi, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           (nabooru && AbsorbSolarWard(play, *nabooru, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           AbsorbCarefulReviveWard(play, attack, attackInfo, receiver, receiverInfo, *hit) ||
           AbsorbSharedTorchWard(play, attack, attackInfo, receiver, receiverInfo) ||
           AbsorbCounterspellWard(play, attack, attackInfo, receiver, receiverInfo, *hit) ||
           (projectile && target == Tesseract_DaruniaActor() && NativeGuardProjectile(play, attack) &&
            !(receiver->acFlags & AC_NO_DAMAGE) && !(receiverInfo->bumperFlags & BUMP_NO_DAMAGE) &&
            attackInfo == &reinterpret_cast<const ColliderCylinder*>(attack)->info &&
            attackInfo->toucher.damage > receiverInfo->bumper.defense &&
            Tesseract_HeldSparkBlocks(play, attack, receiver)) ||
           Tesseract_TrialAttackMissed(attack, receiver) ||
           (ruto && AbsorbDeepAnchor(play, *ruto, attack, attackInfo, receiver, receiverInfo, *hit)) ||
           ResolveRecruitProtection(play, *attack, *attackInfo, *receiver, *receiverInfo, *hit, projectile);
}

// Six vertices form a tapered piece with baked directional light. Each limb has its own
// proportions and palette, so a body, a flared mantle and thin wings share the same topology.
static Vtx fairyPiece[] = {
    {{{0, 1, 0},0,{0,0},{255,255,255,255}}}, {{{-1, 0, 0},0,{0,0},{181,181,205,255}}},
    {{{0, 0, 1},0,{0,0},{230,230,246,255}}}, {{{1, 0, 0},0,{0,0},{214,214,236,255}}},
    {{{0, 0,-1},0,{0,0},{162,162,191,255}}}, {{{0,-1, 0},0,{0,0},{144,144,177,255}}},
};

static void FairyPiece(PlayState* play, Gfx*& gfx, Vec3f pos, Vec3f scale, float tilt, Color_RGBA8 color) {
    Matrix_Push();
    Matrix_Translate(pos.x,pos.y,pos.z,MTXMODE_APPLY);
    Matrix_RotateZ(tilt,MTXMODE_APPLY);
    Matrix_Scale(scale.x,scale.y,scale.z,MTXMODE_APPLY);
    gSPMatrix(gfx++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_MODELVIEW | G_MTX_NOPUSH | G_MTX_LOAD);
    gDPSetPrimColor(gfx++, 0, 0, color.r, color.g, color.b, color.a);
    gSPVertex(gfx++, reinterpret_cast<uintptr_t>(fairyPiece), 6, 0);
    gSP2Triangles(gfx++, 0,1,2,0, 0,2,3,0);
    gSP2Triangles(gfx++, 0,3,4,0, 0,4,1,0);
    gSP2Triangles(gfx++, 5,2,1,0, 5,3,2,0);
    gSP2Triangles(gfx++, 5,4,3,0, 5,1,4,0);
    Matrix_Pop();
}

extern "C" bool Tesseract_DrawNaviForm(PlayState* play, Actor* fairy) {
    if (!active[TESS_RECRUIT_NAVI] || active[TESS_RECRUIT_NAVI]->down || GET_PLAYER(play)->naviActor != fairy ||
        !FieldActive(play) || !Tesseract_IsInParty(TESS_RECRUIT_NAVI)) return false;
    if (!Tesseract_CanUseTechnique(TESS_RECRUIT_NAVI, TESS_ACTION_PERSONAL)) {
        Tesseract_DrawWardrobe(play, fairy, TESS_RECRUIT_NAVI, 11.0f, 6.0f);
        return false;
    }
    const bool tall = gSaveContext.ship.tesseract.naviLook != 0;
    const auto& navi = *active[TESS_RECRUIT_NAVI];
    const bool focus = WornBase(TESS_RECRUIT_NAVI, TESS_MAIN_HAND) == TESS_FAIRY_FOCUS;
    const bool lens = WornBase(TESS_RECRUIT_NAVI, TESS_OFF_HAND) == TESS_STAR_LENS;
    // Navi has no skeleton to sample. Follow the existing cast clocks, including shortened windups.
    const float gather = navi.windup ? std::clamp(1.0f - (navi.windup - 1.0f) / navi.kit->windup, 0.0f, 1.0f) : 0.0f;
    const float cast = std::min(1.0f, navi.animation.naviCastTicks / static_cast<float>(NaviCastPoseTicks));
    const float release = cast * cast * (3.0f - 2.0f * cast);
    Color_RGBA8 skin{ 208, 233, 252, 255 }, hair{ 211, 226, 255, 255 }, ink{ 22, 57, 94, 255 };
    Color_RGBA8 mantle{ 37, 111, 181, 255 }, hem{ 127, 224, 255, 255 }, wings{ 171, 240, 255, 200 };
    const u8 wardrobe = Tesseract_WardrobeVisible(TESS_RECRUIT_NAVI);
    Color_RGB8 cloth{}, trim{};
    if ((wardrobe & TESS_WARDROBE_LOOK) && Tesseract_WardrobeColors(TESS_RECRUIT_NAVI, &cloth, &trim)) {
        mantle = { cloth.r, cloth.g, cloth.b, 255 };
        hem = { trim.r, trim.g, trim.b, 255 };
        wings = { trim.r, trim.g, trim.b, 200 };
    }
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Gfx*& gfx = play->state.gfxCtx->polyOpa.p;
    gDPPipeSync(gfx++);
    gSPClearGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK | G_CULL_FRONT);
    gDPSetCombineLERP(gfx++, SHADE,0,PRIMITIVE,0, 0,0,0,PRIMITIVE, SHADE,0,PRIMITIVE,0, 0,0,0,PRIMITIVE);
    Matrix_Push();
    // Retain Navi's native fade/shrink scale and hover path. Local units below are game units at full size.
    Matrix_Scale(125,125,125,MTXMODE_APPLY);
    const float h = tall ? 1.0f : 0.55f;
    const s16 beat = static_cast<s16>(play->gameplayFrames * (tall ? 0x1C00 : 0x2E00));
    const float lift = Math_SinS(beat);
    const float sweep = 0.35f + 0.28f * Math_CosS(beat);
    const float drift = Math_SinS(static_cast<s16>(play->gameplayFrames * 0x0800));
    Matrix_RotateX(0.05f * drift - 0.12f * gather + 0.20f * release, MTXMODE_APPLY);

    // The compact form beats broad wings quickly. The taller form has a narrower, slower stroke.
    // Each tapered piece starts at the same point on the back through the entire stroke.
    const float upper = (tall ? 0.82f : 1.10f) - 0.16f * lift;
    const float lower = (tall ? 0.84f : 1.01f) + 0.12f * lift;
    const float span = tall ? 6.4f : 4.6f;
    const float fan = tall ? 3.5f : 2.75f;
    for (int side : { -1, 1 }) {
        const float d = static_cast<float>(side);
        Matrix_Push();
        Matrix_Translate(d * 0.7f, h, -1.0f, MTXMODE_APPLY);
        Matrix_RotateY(d * sweep, MTXMODE_APPLY);
        FairyPiece(play, gfx, { d * span * std::sin(upper), span * std::cos(upper), 0 },
                   { tall ? 1.85f : 2.20f, span, 0.65f }, -d * upper, wings);
        FairyPiece(play, gfx, { d * fan * std::sin(lower), -fan * std::cos(lower), 0 },
                   { 1.45f, fan, 0.5f }, d * lower, hem);
        Matrix_Pop();

        // Trail the feet from the hips as the body leans into a cast.
        Matrix_Push();
        Matrix_Translate(d * 1.25f, -2.0f * h, 0, MTXMODE_APPLY);
        Matrix_RotateX(0.12f + d * 0.14f * drift + 0.14f * release, MTXMODE_APPLY);
        FairyPiece(play, gfx, { d * 0.38f, -4.1f * h, 0 }, { 1.1f, 4.4f * h, 1.05f }, d * 0.10f, ink);
        Matrix_Pop();

        // Lift the casting hand first, then drive it forward. Both tools move in the wrist frame.
        const float raise = side == 1 ? 0.68f * gather + 1.10f * release : 0.38f * gather + 0.60f * release;
        Matrix_Push();
        Matrix_Translate(d * 1.85f, 1.4f * h, 0.25f, MTXMODE_APPLY);
        Matrix_RotateY(-d * (0.12f + 0.45f * release), MTXMODE_APPLY);
        Matrix_RotateZ(d * ((tall ? 0.52f : 0.74f) + raise), MTXMODE_APPLY);
        FairyPiece(play, gfx, { 0, -2.1f * h, 0 }, { 0.95f, 2.9f * h, 0.9f }, 0, skin);
        const Vec3f hand{ 0, -4.3f * h, 0 };
        if (side == 1 && focus) {
            FairyPiece(play, gfx, hand, { 0.36f, 1.45f * h, 0.36f }, 0, { 90, 148, 202, 255 });
            FairyPiece(play, gfx, { 0, hand.y - 1.25f * h, 0 },
                       { 0.72f + 0.38f * cast, 0.92f + 0.48f * cast, 0.72f + 0.38f * cast }, 0,
                       { 155, 238, 255, 255 });
        } else if (side == -1 && lens) {
            FairyPiece(play, gfx, hand, { 1.15f, 1.30f, 0.42f }, 0, { 211, 176, 104, 255 });
            FairyPiece(play, gfx, { 0, hand.y, 0.38f }, { 0.79f, 0.90f, 0.24f }, 0, { 165, 226, 255, 255 });
        }
        Matrix_Pop();
    }
    FairyPiece(play, gfx, { 0, h, 0 }, { 3, 4 * h, 1.8f }, 0, mantle);
    FairyPiece(play, gfx, { 0, -2 * h, 0 }, { tall ? 3.65f : 4.8f, 2.9f * h, 2.7f }, 0, hem);
    if (wardrobe & TESS_WARDROBE_ACCESSORY) {
        FairyPiece(play, gfx, { 0, h, 1.88f }, { 0.52f, 0.92f, 0.25f }, 0, { 251, 222, 155, 255 });
    }
    FairyPiece(play, gfx, { 0, 6 * h, 0.15f }, { 2.5f, 3, 2.2f }, 0, skin);
    FairyPiece(play, gfx, { 0, 7.6f * h, -0.8f }, { 2.9f, 2.6f, 2.45f }, 0, hair);
    FairyPiece(play, gfx, { 0, 6 * h, -2 }, { 1.6f, tall ? 5.3f : 2.2f, 1.4f }, -0.15f, hair);
    const bool blink = !navi.windup && !navi.animation.naviCastTicks && play->gameplayFrames % 83 < 2;
    for (float side : { -1.0f, 1.0f }) {
        FairyPiece(play, gfx, { side, 6 * h, 1.64f }, { 0.42f, blink ? 0.10f : 0.52f, 0.31f }, 0, ink);
    }
    Matrix_Pop();
    gSPSetGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK);
    return true;
}
