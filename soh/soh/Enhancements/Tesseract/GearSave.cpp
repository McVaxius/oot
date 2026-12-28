#include "GearSave.h"
#include "Gear.hpp"
#include <algorithm>
#include <set>
#include <nlohmann/json.hpp>

using Json = nlohmann::json;
namespace {
static_assert(TESS_RECRUIT_COUNT <= UINT8_MAX);

static Json Encode(const TesseractGearCopy& c, bool owned = false) {
    Json roll = Json::array();
    for (int i = 0; i < 3 && c.affix[i]; ++i) roll.push_back({c.affix[i], c.tier[i]});
    Json data = {{"id",c.id},{"base",c.base},{"affixes",roll},{"wearer",c.wearer},{"slot",c.slot},{"locked",bool(c.locked)}};
    if (c.artifact) data["artifact"] = c.artifact;
    if (c.prefix) data["prefix"] = c.prefix;
    if (c.suffix) data["suffix"] = c.suffix;
    if (owned && c.thirdCupSuccesses && c.thirdCupSuccesses < TesseractGear::ThirdCupCastCount &&
        TesseractGear::SuffixStat(c) == TesseractGear::SupportManaCost && TesseractGear::ValidSuffix(c, c.suffix)) {
        data["thirdCupSuccesses"] = c.thirdCupSuccesses;
    }
    return data;
}

// Treat absent/malformed optional data as an empty entry. Read using a wide type before narrowing.
static u32 Number(const Json& value, u32 max) {
    if (!value.is_number_integer()) return 0;
    if (value.is_number_unsigned()) { auto n = value.get<u64>(); return n <= max ? u32(n) : 0; }
    auto n = value.get<s64>();
    return n >= 0 && u64(n) <= max ? u32(n) : 0;
}
static u32 Number(const Json& obj, const char* key, u32 max) {
    const auto it = obj.find(key);
    return it != obj.end() ? Number(*it, max) : 0;
}
static bool Flag(const Json& obj,const char* key) {
    auto it = obj.find(key);
    return it != obj.end() && it->is_boolean() && it->get<bool>();
}
static TesseractGearCopy Decode(const Json& obj) {
    TesseractGearCopy c{};
    if (!obj.is_object()) return c;
    c.id = Number(obj,"id",UINT32_MAX);
    c.base = Number(obj,"base",TESS_GEAR_BASE_COUNT-1);
    if (!c.id || !c.base) return {};
    // The wearer is a saved fighter identity, including fighters assigned to reserve.
    c.wearer = Number(obj,"wearer",TESS_RECRUIT_COUNT);
    c.slot = Number(obj,"slot",TESS_GEAR_SLOT_COUNT-1);
    c.locked = Flag(obj,"locked");
    const auto affixes = obj.find("affixes");
    const bool hasAffixes = affixes != obj.end() && affixes->is_array();
    int i = 0;
    if (hasAffixes) {
        for (const auto& a : *affixes) {
            if (i == 3 || !a.is_array() || a.size() != 2 || !a[0].is_number_integer() || !a[1].is_number_integer()) break;
            if (a[0].is_number_unsigned() && a[0].get<u64>() >= TesseractGear::EffectCount) break;
            const auto effect = a[0].get<s64>(), tier = a[1].get<s64>();
            if (!TesseractGear::ValidSignedAffix(effect) || tier < 0 || tier > 6) break;
            c.affix[i] = s8(effect);
            c.tier[i++] = u8(tier);
        }
    }
    const u8 artifact = Number(obj, "artifact", UINT8_MAX);
    if (TesseractGear::ValidArtifact(c.base, artifact) && i && c.affix[i - 1] > 0 && c.tier[i - 1] == 6) {
        c.artifact = artifact;
    }
    c.prefix = Number(obj, "prefix", UINT8_MAX);
    c.suffix = Number(obj, "suffix", UINT8_MAX);
    if (!TesseractGear::ValidNamedDrawbackRoll(c, hasAffixes && size_t(i) == affixes->size())) return {};
    if (!TesseractGear::ValidPrefix(c, c.prefix)) c.prefix = 0;
    if (!TesseractGear::ValidSuffix(c, c.suffix)) c.suffix = 0;
    const auto slot = TesseractGear::Catalog[c.base].slot;
    if (c.wearer && (!TesseractGear::Eligible(c.wearer - 1, c) ||
        (c.slot != slot && !(slot == TESS_ACCESSORY_ONE && c.slot == TESS_ACCESSORY_TWO)))) c.wearer = 0;
    return c;
}
} // namespace

TesseractRepeatablePending& Tesseract_ActivePending() {
    static TesseractRepeatablePending pending;
    return pending;
}

void Tesseract_SaveGear(Json& data,const TesseractGearState& state) {
    data = {{"lastId", state.lastId}, {"ordinaryDefeats", state.ordinaryDefeats},
            {"namedDefeats", Json::array()}, {"namedLeadDefeated", state.namedLeadDefeated},
            {"owned",Json::array()}, {"pending",Json::array()}, {"offers",Json::array()},
            {"claims",Json::array()}, {"questBases",Json::array()}};
    for (const auto sequence : state.namedDefeats) data["namedDefeats"].push_back(sequence);
    for (int b=1;b<TESS_GEAR_BASE_COUNT;++b) {
        if (state.questBase[b]) data["questBases"].push_back(b);
        for (const auto& c : state.owned[b]) if (c.id) data["owned"].push_back(Encode(c, true));
    }
    for (int j=0;j<TESS_GEAR_CLAIMS;++j) {
        if (state.claims[j]) data["claims"].push_back(j);
        for (int i=0;i<2;++i) if (state.pending[j][i].id)
            data["pending"].push_back({{"claim",j},{"roll",i},{"copy",Encode(state.pending[j][i])}});
    }
    if (state.repeatable) {
        size_t index = TESS_GEAR_CLAIMS * 2;
        for (const auto& copy : state.repeatable->copies) {
            data["pending"].push_back({{"claim", index / 2}, {"roll", index % 2}, {"copy", Encode(copy)}});
            ++index;
        }
    }
    for (int j=0;j<TESS_GEAR_OFFERS;++j) {
        const auto& o=state.offers[j];
        if (o.copy.id) data["offers"].push_back({{"listing",j},{"copy",Encode(o.copy)},{"price",o.price},{"sold",bool(o.sold)}});
    }
}
void Tesseract_LoadGear(const Json& data, TesseractGearState& state, TesseractRepeatablePending* repeatable) {
    state = {};
    state.repeatable = repeatable;
    if (repeatable) repeatable->copies.clear();
    if (!data.is_object()) return;
    state.lastId=Number(data,"lastId",UINT32_MAX);
    state.ordinaryDefeats=Number(data,"ordinaryDefeats",UINT32_MAX);
    auto named = data.find("namedDefeats");
    if (named != data.end() && named->is_array()) {
        for (size_t i = 0; i < std::min(named->size(), std::size(state.namedDefeats)); ++i) {
            state.namedDefeats[i] = Number((*named)[i], UINT32_MAX);
        }
    }
    state.namedLeadDefeated = Number(data, "namedLeadDefeated", (1u << TESS_GEAR_NAMED_ROOMS) - 1);
    auto flags=[&](const char* tag, auto& target) {
        auto it=data.find(tag);
        if (it==data.end() || !it->is_array()) return;
        for (const auto& a : *it) if (a.is_number_integer()) {
            s64 index=a.get<s64>();
            if (index>=0 && index<s64(std::size(target))) target[index]=1;
        }
    };
    flags("claims",state.claims);
    flags("questBases",state.questBase);
    std::set<u32> ids;
    auto accept=[&](const TesseractGearCopy& c){return c.id && ids.insert(c.id).second;};
    bool occupied[TESS_RECRUIT_COUNT][TESS_GEAR_SLOT_COUNT]{};
    if (data.contains("owned") && data["owned"].is_array()) for (const auto& a:data["owned"]) {
        auto c=Decode(a);
        if (!accept(c)) continue;
        auto& group=state.owned[c.base];
        auto end=std::end(group);
        auto at=std::find_if(std::begin(group),end,[](const auto& entry){return !entry.id;});
        if (at==end) continue;
        if (c.wearer) {
            auto& seats=occupied[c.wearer-1];
            bool both=TesseractGear::Catalog[c.base].twoHanded;
            if (seats[c.slot] || (both && seats[TESS_OFF_HAND])) c.wearer=0;
            else {seats[c.slot]=true; if (both) seats[TESS_OFF_HAND]=true;}
        }
        if (TesseractGear::SuffixStat(c) == TesseractGear::SupportManaCost) {
            c.thirdCupSuccesses = Number(a, "thirdCupSuccesses", TesseractGear::ThirdCupCastCount - 1);
        }
        *at=c;
    }
    if (data.contains("pending") && data["pending"].is_array()) for (const auto& a:data["pending"]) {
        if (!a.is_object() || !a.contains("copy") || !a.contains("claim") || !a.contains("roll")) continue;
        const auto claim=Number(a,"claim",UINT32_MAX), index=Number(a,"roll",UINT32_MAX);
        if (index >= 2 || (claim < TESS_GEAR_CLAIMS ? state.pending[claim][index].id != 0 : !repeatable)) continue;
        auto c=Decode(a["copy"]);
        if (!accept(c)) continue;
        c.wearer=0; c.locked=0;
        if (claim < TESS_GEAR_CLAIMS) {
            state.pending[claim][index] = c;
            state.claims[claim] = 1;
        } else {
            repeatable->copies.push_back(c);
        }
    }
    if (data.contains("offers") && data["offers"].is_array()) for (const auto& a:data["offers"]) {
        if (!a.is_object() || !a.contains("listing") || !a.contains("copy")) continue;
        auto j=Number(a,"listing",UINT32_MAX);
        if (j>=TESS_GEAR_OFFERS || state.offers[j].copy.id) continue;
        auto c=Decode(a["copy"]);
        auto price=Number(a,"price",999999999);
        bool sold=Flag(a,"sold");
        if (!c.id || !price || (!sold && !accept(c))) continue;
        c.wearer=0; c.locked=0;
        state.offers[j]={c,price,u8(sold)};
        ids.insert(c.id);
    }
    if (!ids.empty()) state.lastId=std::max(state.lastId,*ids.rbegin());
}
