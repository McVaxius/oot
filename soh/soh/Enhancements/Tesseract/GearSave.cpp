#include "GearSave.h"
#include "Gear.hpp"
#include <algorithm>
#include <set>
#include <nlohmann/json.hpp>

using Json = nlohmann::json;
namespace {
static Json Encode(const TesseractGearCopy& c) {
    Json roll = Json::array();
    for (int i = 0; i < 3 && c.affix[i]; ++i) roll.push_back({c.affix[i], c.tier[i]});
    return {{"id",c.id},{"base",c.base},{"affixes",roll},{"wearer",c.wearer},{"slot",c.slot},{"locked",bool(c.locked)}};
}

// Treat absent/malformed optional data as an empty entry. Read using a wide type before narrowing.
static u32 Number(const Json& obj, const char* key, u32 max) {
    auto it = obj.find(key);
    if (it == obj.end() || !it->is_number_integer()) return 0;
    if (it->is_number_unsigned()) { auto n = it->get<u64>(); return n <= max ? u32(n) : 0; }
    auto n = it->get<s64>();
    return n >= 0 && u64(n) <= max ? u32(n) : 0;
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
    c.wearer = Number(obj,"wearer",TESS_RECRUIT_COUNT);
    c.slot = Number(obj,"slot",TESS_GEAR_SLOT_COUNT-1);
    c.locked = Flag(obj,"locked");
    const auto slot = TesseractGear::Catalog[c.base].slot;
    if (c.wearer && (!TesseractGear::Eligible(c.wearer-1,c.base) ||
        (c.slot != slot && !(slot==TESS_ACCESSORY_ONE && c.slot==TESS_ACCESSORY_TWO)))) c.wearer = 0;
    if (!obj.contains("affixes") || !obj["affixes"].is_array()) return c;
    int i=0;
    for (const auto& a : obj["affixes"]) {
        if (i==3 || !a.is_array() || a.size()!=2 || !a[0].is_number_integer() || !a[1].is_number_integer()) break;
        auto k=a[0].get<s64>(), t=a[1].get<s64>();
        if (k<=-TesseractGear::EffectCount || !k || k>=TesseractGear::EffectCount || t<0 || t>6) break;
        c.affix[i]=s8(k); c.tier[i++]=u8(t);
    }
    return c;
}
} // namespace

void Tesseract_SaveGear(Json& data,const TesseractGearState& state) {
    data = {{"lastId", state.lastId}, {"owned",Json::array()}, {"pending",Json::array()}, {"offers",Json::array()},
            {"claims",Json::array()}, {"questBases",Json::array()}};
    for (int b=1;b<TESS_GEAR_BASE_COUNT;++b) {
        if (state.questBase[b]) data["questBases"].push_back(b);
        for (const auto& c : state.owned[b]) if (c.id) data["owned"].push_back(Encode(c));
    }
    for (int j=0;j<TESS_GEAR_CLAIMS;++j) {
        if (state.claims[j]) data["claims"].push_back(j);
        for (int i=0;i<2;++i) if (state.pending[j][i].id)
            data["pending"].push_back({{"claim",j},{"roll",i},{"copy",Encode(state.pending[j][i])}});
    }
    for (int j=0;j<TESS_GEAR_OFFERS;++j) {
        const auto& o=state.offers[j];
        if (o.copy.id) data["offers"].push_back({{"listing",j},{"copy",Encode(o.copy)},{"price",o.price},{"sold",bool(o.sold)}});
    }
}
void Tesseract_LoadGear(const Json& data,TesseractGearState& state) {
    state = {};
    if (!data.is_object()) return;
    state.lastId=Number(data,"lastId",UINT32_MAX);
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
        *at=c;
    }
    if (data.contains("pending") && data["pending"].is_array()) for (const auto& a:data["pending"]) {
        if (!a.is_object() || !a.contains("copy") || !a.contains("claim") || !a.contains("roll")) continue;
        const auto claim=Number(a,"claim",UINT32_MAX), index=Number(a,"roll",UINT32_MAX);
        if (claim>=TESS_GEAR_CLAIMS || index>=2 || state.pending[claim][index].id) continue;
        auto c=Decode(a["copy"]);
        if (!accept(c)) continue;
        c.wearer=0; c.locked=0;
        state.pending[claim][index]=c;
        state.claims[claim]=1;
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
