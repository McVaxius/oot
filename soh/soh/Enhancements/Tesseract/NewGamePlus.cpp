#include "NewGamePlus.h"
#include "Campaign.h"
#include "Wallet.h"
#include "soh/SaveManager.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/Enhancements/randomizer/randomizer.h"
#include <atomic>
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
};
FilePreview previews[SaveManager::MaxFiles] = {};
std::atomic<bool> presetAccepted = false;
std::atomic<bool> generatingPreset = false;
bool setupActive;
}

bool SaveManager::ReadClearedCampaign(int slot, TesseractCampaign& campaign) {
    if (slot < 0 || slot >= MaxFiles) return false;
    std::ifstream input(GetFileName(slot));
    if (!input) return false;
    try {
        auto document = nlohmann::json::parse(input);
        if (document.at("version") != 1 || !document.at("sections").contains("base")) return false;
        return DecodeCampaign(document.at("sections").at("tesseract"), campaign) && campaign.completed &&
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
    setupActive = false;
    saves->ThreadPoolWait();
    for (int slot = 0; slot < saves->MaxFiles; ++slot) {
        TesseractCampaign source{};
        if (slot != destination && saves->ReadClearedCampaign(slot, source)) {
            setupActive = true;
            previews[slot] = { true, source.rupees, source.cycle, source.lead, source.outfit };
        } else {
            previews[slot] = {};
        }
    }
}
extern "C" bool Tesseract_InSeedSetup() {
    return setupActive;
}
extern "C" void Tesseract_LeaveSeedSetup() {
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

extern "C" void Tesseract_PresetGenerationStarted() {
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
extern "C" bool Tesseract_SeedReady() {
    if (IsRandoGenerating() || !presetAccepted) return false;
    auto ctx = Rando::Context::GetInstance();
    return ctx->IsSeedGenerated() && !ctx->IsSpoilerLoaded();
}
extern "C" const char* Tesseract_GeneratedSeed() {
    return Tesseract_SeedReady() ? Rando::Context::GetInstance()->GetSeedString().c_str() : "";
}
extern "C" const char* Tesseract_CurrentSeedText() {
    return gSaveContext.ship.tesseractEnabled && gSaveContext.ship.quest.id == QUEST_RANDOMIZER ?
        Rando::Context::GetInstance()->GetSeedString().c_str() : "";
}
extern "C" u32 Tesseract_CampaignSeed() {
    return Rando::Context::GetInstance()->GetSeed();
}

extern "C" bool Tesseract_PrepareNewCycle(int source, int destination, u8 lead, u8 outfit) {
    auto* saves = SaveManager::Instance;
    TesseractCampaign cleared{};
    if (source == destination || !Tesseract_IsClearSource(source) || !Tesseract_SeedReady() ||
        !saves->CanCreateCampaign(destination) || !saves->ReadClearedCampaign(source, cleared)) return false;
    if (cleared.rupees != previews[source].rupees || cleared.cycle != previews[source].cycle) return false;

    // Run the normal randomizer initializer with an empty campaign so its world setup cannot award XP or recruits.
    gSaveContext.ship.quest.id = QUEST_RANDOMIZER;
    Randomizer_InitSaveFile();
    Tesseract_InitCampaign(lead, outfit);
    Tesseract_InheritCampaign(&cleared);
    auto& next = gSaveContext.ship.tesseract;
    next.seed = Tesseract_CampaignSeed();
    next.rulesVersion = 1;
    Tesseract_SyncWallet();
    return true;
}

extern "C" bool Tesseract_NewCycleSaved(int slot) {
    return slot >= 0 && slot < SaveManager::MaxFiles && SaveManager::Instance->fileMetaInfo[slot].valid &&
           SaveManager::Instance->fileMetaInfo[slot].tesseractEnabled && SaveManager::Instance->fileMetaInfo[slot].quest == QUEST_RANDOMIZER;
}

extern "C" void Tesseract_MarkFinale(PlayState* play) {
    if (!gSaveContext.ship.tesseractEnabled || gSaveContext.ship.tesseract.completed ||
        gSaveContext.gameMode != GAMEMODE_NORMAL || play->sceneNum != SCENE_GANON_BOSS ||
        gSaveContext.fileNum >= SaveManager::MaxFiles) return;
    gSaveContext.ship.tesseract.completed = true;
    // Ganon's ending transitions to the Chamber of Sages after the final blow and sealing sequence.
    auto* saves = SaveManager::Instance;
    saves->ThreadPoolWait();
    saves->SaveFile(gSaveContext.fileNum);
    saves->ThreadPoolWait();
}
