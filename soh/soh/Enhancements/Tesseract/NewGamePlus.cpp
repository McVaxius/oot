#include "NewGamePlus.h"
#include "Campaign.h"
#include "Gear.hpp"
#include "GearSave.h"
#include "Wallet.h"
#include "soh/SaveManager.h"
#include "soh/ShipUtils.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/Enhancements/randomizer/randomizer.h"
#include <atomic>
#include <cstring>
#include <fstream>
#include <limits>

extern "C" {
#include "global.h"
#include "soh/Enhancements/randomizer/savefile.h"
}

namespace {
struct FilePreview {
    bool complete;
    u32 rupees;
    u32 cycle;
    u8 lead;
    u8 outfit;
    u8 ownedOutfits;
    u8 mode;
    TesseractDifficulty difficulty;
};
FilePreview previews[SaveManager::MaxFiles] = {};
std::atomic<bool> presetAccepted = false;
std::atomic<bool> generatingPreset = false;
bool presetAttempted;
bool setupActive;
constexpr u8 StarterOutfits = (1u << TESS_STARTING_OUTFIT_COUNT) - 1;
}

bool SaveManager::ReadClearedCampaign(int slot, TesseractCampaign& campaign, TesseractRepeatablePending* repeatable) {
    if (slot < 0 || slot >= MaxFiles) return false;
    const auto& meta = fileMetaInfo[slot];
    if (!meta.valid || !meta.tesseractEnabled || !meta.tesseractCompleted) return false;
    std::ifstream input(GetFileName(slot));
    if (!input) return false;
    try {
        auto document = nlohmann::json::parse(input);
        if (document.at("version") != 1 || !document.at("sections").contains("base")) return false;
        return DecodeCampaign(document.at("sections").at("tesseract"), campaign, repeatable) && campaign.completed &&
               campaign.cycle < std::numeric_limits<u32>::max();
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

bool SaveManager::CanCreateCampaign(int slot) {
    if (slot < 0 || slot >= MaxFiles || fileMetaInfo[slot].valid) return false;
    std::error_code error;
    const bool exists = std::filesystem::exists(GetFileName(slot), error);
    return !error && !exists;
}

extern "C" void Tesseract_RefreshClearFiles(int destination) {
    auto* saves = SaveManager::Instance;
    setupActive = true;
    saves->ThreadPoolWait();
    for (int slot = 0; slot < saves->MaxFiles; ++slot) {
        TesseractCampaign source{};
        if (slot != destination && saves->ReadClearedCampaign(slot, source)) {
            previews[slot] = { true, source.rupees, source.cycle, source.lead, source.outfit, source.ownedOutfits,
                               source.mode, source.difficulty };
        } else {
            previews[slot] = {};
        }
    }
}
extern "C" bool Tesseract_InSeedSetup() {
    return setupActive;
}
extern "C" void Tesseract_LeaveSeedSetup() {
    Tesseract_DiscardPreset();
    setupActive = false;
}

extern "C" bool Tesseract_IsClearSource(int slot) {
    return slot >= 0 && slot < SaveManager::MaxFiles && previews[slot].complete;
}
extern "C" u32 Tesseract_ClearPurse(int slot) {
    return Tesseract_IsClearSource(slot) ? previews[slot].rupees : 0;
}
extern "C" u32 Tesseract_ClearCycle(int slot) {
    return Tesseract_IsClearSource(slot) ? previews[slot].cycle : 0;
}
extern "C" void Tesseract_ClearAppearance(int slot, u8* lead, u8* outfit) {
    const bool hasSource = Tesseract_IsClearSource(slot);
    *lead = hasSource ? previews[slot].lead : TESS_LEAD_LINK;
    *outfit = hasSource ? previews[slot].outfit : TESS_OUTFIT_FOREST;
}

extern "C" u8 Tesseract_ClearOwnedOutfits(int slot) {
    return Tesseract_IsClearSource(slot) ? previews[slot].ownedOutfits : StarterOutfits;
}

extern "C" u8 Tesseract_ClearMode(int slot) {
    return Tesseract_IsClearSource(slot) ? previews[slot].mode : TESS_MODE_OBSERVED;
}

extern "C" const char* Tesseract_ModeLabel(u8 mode) {
    return mode == TESS_MODE_UNOBSERVED ? "UTESS" : "OTESS";
}

extern "C" bool Tesseract_ValidSeed(const char* seed) {
    const size_t length = std::strlen(seed);
    return length > 0 && length < TESS_SEED_TEXT_SIZE &&
           std::strspn(seed, "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_") == length;
}

extern "C" void Tesseract_GenerateSeedText(char* seed) {
    for (size_t i = 0; i < 10; ++i) {
        seed[i] = '0' + ShipUtils::Random(0, 10);
    }
    seed[10] = '\0';
}

extern "C" void Tesseract_PresetGenerationStarted() {
    presetAttempted = true;
    presetAccepted = false;
    generatingPreset = true;
}
extern "C" void Tesseract_PresetGenerationFinished(bool succeeded) {
    presetAccepted = succeeded;
    generatingPreset = false;
}
extern "C" bool Tesseract_GeneratingPreset() {
    return generatingPreset;
}
extern "C" bool Tesseract_SeedReady(const char* seed) {
    if (IsRandoGenerating() || !presetAccepted) return false;
    auto ctx = Rando::Context::GetInstance();
    return ctx->IsSeedGenerated() && !ctx->IsSpoilerLoaded() && ctx->GetSeedString() == seed;
}

extern "C" void Tesseract_DiscardPreset() {
    if (!presetAttempted || IsRandoGenerating()) return;
    Rando::Context::GetInstance()->SetSeedGenerated(false);
    presetAccepted = false;
    presetAttempted = false;
}

extern "C" const char* Tesseract_CurrentSeedText() {
    if (!gSaveContext.ship.tesseractEnabled) return "";
    const auto& campaign = gSaveContext.ship.tesseract;
    if (*campaign.seedText) return campaign.seedText;
    if (gSaveContext.ship.quest.id == QUEST_RANDOMIZER) return Rando::Context::GetInstance()->GetSeedString().c_str();
    static char legacySeed[11];
    snprintf(legacySeed, sizeof(legacySeed), "%u", campaign.seed);
    return legacySeed;
}

extern "C" bool Tesseract_PrepareFirstCampaign(int destination, u8 lead, u8 outfit, u8 mode, const char* seed,
                                               const TesseractDifficulty* difficulty) {
    if (outfit >= TESS_STARTING_OUTFIT_COUNT || mode >= TESS_MODE_COUNT || !Tesseract_ValidSeed(seed) ||
        !SaveManager::Instance->CanCreateCampaign(destination)) {
        return false;
    }
    if (!difficulty || difficulty->version != 1) return false;
    for (u8 choice : difficulty->choices) {
        if (choice > 2) return false;
    }
    Tesseract_InitRun(lead, outfit, mode, seed);
    gSaveContext.ship.tesseract.difficulty = *difficulty;
    gSaveContext.ship.quest.id = QUEST_NORMAL;
    return true;
}

extern "C" bool Tesseract_PrepareNewCycle(int source, int destination, u8 lead, u8 outfit, const char* seed) {
    auto* saves = SaveManager::Instance;
    TesseractCampaign cleared{};
    TesseractRepeatablePending sourceData;
    if (source == destination || !Tesseract_IsClearSource(source) || !Tesseract_SeedReady(seed) ||
        !saves->CanCreateCampaign(destination) || !saves->ReadClearedCampaign(source, cleared, &sourceData)) return false;
    if (outfit >= TESS_OUTFIT_COUNT || !(cleared.ownedOutfits & (1u << outfit))) return false;
    if (cleared.rupees != previews[source].rupees || cleared.cycle != previews[source].cycle ||
        cleared.mode != previews[source].mode || cleared.lead != previews[source].lead ||
        cleared.outfit != previews[source].outfit || cleared.ownedOutfits != previews[source].ownedOutfits ||
        memcmp(&cleared.difficulty, &previews[source].difficulty, sizeof(cleared.difficulty)) != 0) return false;

    // Run the normal randomizer initializer with an empty campaign so its world setup cannot award XP or recruits.
    gSaveContext.ship.quest.id = QUEST_RANDOMIZER;
    Randomizer_InitSaveFile();
    Tesseract_InitRun(lead, outfit, cleared.mode, seed);
    Tesseract_InheritCampaign(&cleared);
    Tesseract_SetOutfit(outfit);
    TesseractGear::EquipInheritedKits();
    Tesseract_SyncWallet();
    return true;
}

extern "C" bool Tesseract_CampaignSaved(int slot) {
    return slot >= 0 && slot < SaveManager::MaxFiles && SaveManager::Instance->fileMetaInfo[slot].valid &&
           SaveManager::Instance->fileMetaInfo[slot].tesseractEnabled;
}

extern "C" void Tesseract_MarkFinale(PlayState* play) {
    if (!gSaveContext.ship.tesseractEnabled || !play ||
        gSaveContext.gameMode != GAMEMODE_NORMAL || play->sceneNum != SCENE_GANON_BOSS ||
        gSaveContext.fileNum >= SaveManager::MaxFiles) return;
    auto& campaign = gSaveContext.ship.tesseract;
    auto* saves = SaveManager::Instance;
    saves->ThreadPoolWait();
    const bool awarded = TesseractGear::AwardFinale();
    // Metadata is committed only after a successful write. An unsaved clear can still be saved at the finale.
    const auto& previous = saves->fileMetaInfo[gSaveContext.fileNum];
    if (campaign.completed && !awarded && previous.tesseractCompleted && previous.tesseractCycle == campaign.cycle) return;
    if (!campaign.completed && campaign.gear.repeatable) {
        TesseractClearRecord record{};
        record.cycle = campaign.cycle;
        record.lead = campaign.lead;
        record.mode = campaign.mode;
        record.difficulty = campaign.difficulty;
        snprintf(record.seedText, sizeof(record.seedText), "%s", Tesseract_CurrentSeedText());
        campaign.gear.repeatable->clears.push_back(record);
    }
    campaign.completed = true;
    // Record the clear and its reward together before the Chamber of Sages transition.
    saves->SaveFile(gSaveContext.fileNum);
    saves->ThreadPoolWait();
}
