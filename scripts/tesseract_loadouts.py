"""Read Tesseract's equipment rules and enumerate legal base loadouts.

Run with python -B. The summary is JSON and enumeration is JSON Lines. The
module reads the checkout and never writes results or starts the game.
"""

import argparse
from collections import Counter
from dataclasses import asdict, dataclass, replace
from functools import lru_cache
from itertools import product
import json
from math import lcm, prod
from pathlib import Path
import re
from typing import Iterable, Iterator


DEFAULT_ROOT = Path(__file__).resolve().parents[1]
TESSERACT = Path("soh/soh/Enhancements/Tesseract")
SLOT_TOKENS = (
    "TESS_MAIN_HAND", "TESS_OFF_HAND", "TESS_HEAD", "TESS_BODY",
    "TESS_HANDS", "TESS_FEET", "TESS_ACCESSORY_ONE", "TESS_ACCESSORY_TWO",
)
MAIN, OFF = 0, 1
ACCESSORY_ONE, ACCESSORY_TWO = 6, 7
BASIC, COMMON, UNCOMMON, MAGIC, RARE, LEGENDARY, ARTIFACT = range(7)
TIER_NAMES = ("Basic", "Common", "Uncommon", "Magic", "Rare", "Legendary", "Artifact")


@dataclass(frozen=True)
class GearBase:
    id: int
    token: str
    name: str
    slot: int
    wearer_mask: int
    effect: str
    two_handed: bool


@dataclass(frozen=True)
class Form:
    id: str
    recruit_id: int
    recruit_token: str
    name: str
    lead_age: str | None = None
    campaign_lead: str | None = None
    condition: str | None = None


@dataclass(frozen=True)
class WearerRestriction:
    kind: str
    id: int
    symbol: str
    allowed_recruit_ids: tuple[int, ...]


@dataclass(frozen=True, order=True)
class GearCopy:
    """Immutable roll payload, independent of inventory identity and wearer."""

    base: int
    affixes: tuple[tuple[int, int], ...] = ()
    prefix: int = 0
    suffix: int = 0
    artifact: int = 0

    @property
    def first_tier(self):
        return self.affixes[0][1] if self.affixes else BASIC

    def stat(self, index):
        return self.affixes[index][0] if len(self.affixes) > index else 0

    def tier(self, index):
        return self.affixes[index][1] if len(self.affixes) > index else BASIC


@dataclass(frozen=True)
class NameEntry:
    id: int
    name: str
    effect: int
    bases: int
    tier: int
    drawbacks: int = 0
    rules: int = 0


def _source_text(path: Path) -> str:
    source = path.read_text(encoding="utf-8-sig")
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", source, flags=re.S)


def _matched(pattern, source, label):
    match = re.search(pattern, source, flags=re.S)
    if match is None:
        raise ValueError(f"Unrecognized production source for {label}")
    return match


def _enum(source, name):
    body = _matched(r"typedef enum\s*\{([^{}]*)\}\s*" + name + r"\s*;", source, name)[1]
    tokens = tuple(piece.strip() for piece in body.split(",") if piece.strip())
    if any(re.fullmatch(r"TESS_[A-Z_0-9]+", token) is None for token in tokens):
        raise ValueError(f"{name} no longer uses implicit, contiguous IDs")
    return tokens


def _body(source, declaration):
    return _matched(declaration + r"\s*\{(.*?)\n\}", source, declaration)[1]


def _compact(source):
    return re.sub(r"\s+", "", source)


def _require_literal(source, fragment, label):
    if _compact(fragment) not in _compact(source):
        raise ValueError(f"Production rule changed for {label}")


def _integer_enums(header, names):
    values = {}
    for name in names:
        body = _matched(r"enum (?:class )?" + name + r"(?:\s*:\s*\w+)?\s*\{([^{}]*)\}", header, name)[1]
        value = -1
        for entry in body.split(","):
            if not entry.strip():
                continue
            member = _matched(r"^\s*(\w+)\s*(?:=\s*(\w+))?\s*$", entry, name)
            if member[2] is None:
                value += 1
            else:
                value = int(member[2]) if member[2].isdigit() else values[member[2]]
            key = f"{name}::{member[1]}" if name.endswith(("Prefix", "Suffix")) else member[1]
            values[key] = value
    return values


def _numeric_constants(source, header):
    names = ["Effect", "BasicPrefix", "CommonPrefix", "UncommonPrefix", "MagicPrefix",
             "CommonSuffix", "UncommonSuffix", "PouchSuffix"]
    values = _integer_enums(header, names)
    values.update(zip(TIER_NAMES, range(len(TIER_NAMES))))
    values.update((name, int(value)) for name, value in
                  re.findall(r"constexpr (?:int|u\d+) (\w+)\s*=\s*(\d+)\s*;", source + header))
    for name, target in re.findall(r"constexpr u8 (\w+)\s*=\s*static_cast<u8>\(([\w:]+)\)\s*;", source + header):
        if target in values:
            values[name] = values[target]
    return values


def _rows(source, declaration):
    body = _matched(declaration + r"\s*\{(.*?)\};", source, declaration)[1]
    return [tuple(field.strip() for field in re.split(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', row))
            for row in re.findall(r"\{([^{}]+)\}", body)]


def _read_names(gear, constants, bases):
    masks = {"0": 0}
    base_by_token = {base.token: base.id for base in bases}

    def base_mask(expression):
        result = 0
        for term in expression.split("|"):
            term = term.strip()
            bit = re.fullmatch(r"BaseBit\((TESS_\w+)\)", term)
            result |= 1 << base_by_token[bit[1]] if bit else masks[term]
        return result

    for name, expression in re.findall(r"constexpr u64 (\w+)\s*=([^;]+);", gear):
        if "BaseBit(" in expression:
            masks[name] = base_mask(expression)

    def number(value):
        return int(value) if value.isdecimal() else constants[value.removeprefix("static_cast<u8>(").removesuffix(")")]

    def penalty_mask(expression):
        result = 0
        for term in expression.split("|"):
            term = term.strip(" ()")
            if term != "0":
                effect = _matched(r"^1u\s*<<\s*(\w+)$", term, f"drawback mask {term!r}")[1]
                result |= 1 << number(effect)
        return result

    def prefix_entry(id_, fields):
        name, _, effect, allowed, *tail = fields
        tier = (tail[0] if tail else "") or "Basic"
        penalty = (tail[1] if len(tail) > 1 else "") or "0"
        return NameEntry(id_, name.strip('"'), number(effect), base_mask(allowed), number(tier), penalty_mask(penalty))

    def suffix_entry(id_, fields):
        name, effect, _, penalty, allowed, *tail = fields
        tier = tail[0] if tail and tail[0] else "Basic"
        return NameEntry(id_, name.strip('"'), number(effect), base_mask(allowed), number(tier), penalty_mask(penalty))

    names = {}
    for kind, type_name, read in (("prefix", "PrefixEntry", prefix_entry), ("suffix", "SuffixEntry", suffix_entry)):
        entries = _rows(gear, rf"constexpr {type_name} {kind.capitalize()}es\[\]\s*=")
        catalog = {i: read(i, fields) for i, fields in enumerate(entries, 1)}
        extras = re.findall(rf"(?:static )?constexpr {type_name} (\w+)\s*\{{?\s*=?\s*\{{?([^{{}};]+)\}};",
                            gear, re.S)
        initializers = {
            name: tuple(field.strip() for field in re.split(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', row))
            for name, row in extras
        }
        lookup = _body(gear, rf"static const {type_name}\* {kind.capitalize()}For\(u8 {kind}\)")
        for value, name in re.findall(rf"if \({kind} == (.*?)\) return &(\w+);", lookup):
            id_ = number(value)
            catalog[id_] = read(id_, initializers[name])
        names[kind] = catalog

    drawbacks = {}
    for value, name, _, effect, tier, _, allowed, *tail in _rows(gear, r"constexpr NamedDrawback NamedDrawbacks\[\]\s*="):
        kind = "prefix" if tail and tail[-1] == "true" else "suffix"
        entry = NameEntry(number(value), name.strip('"'), number(effect), base_mask(allowed), number(tier),
                          rules=number(tail[0]) if tail else constants["NamedDrawbackRules"])
        drawbacks[kind, entry.id] = entry
    return names, drawbacks


class CopyRules:
    """Production roll and save-decode rules for immutable equipment copies."""

    def __init__(self, audit, source, constants):
        self.audit = audit
        self.c = constants
        self.names, self.drawbacks = _read_names(source, constants, audit.bases)
        self.exact_tier = {}
        for kind in ("prefix", "suffix"):
            body = _compact(_body(source, rf"bool Valid{kind.capitalize()}\(const TesseractGearCopy& copy, u8 {kind}\)"))
            tier_checks = re.findall(rf"if\((\([^()]+\)|{kind}==\w+)&&copy\.tier\[0\]!=(\w+)\)returnfalse;", body)
            for select, tier in tier_checks:
                for name in re.findall(rf"{kind}==(\w+)", select):
                    self.exact_tier[kind, constants[name]] = constants[tier]
        signed_rule = _body(source, r"bool ValidSignedAffix\(s64 effect\)")
        old = range(1, constants["EffectCount"])
        self.signed_effects = frozenset(
            [*old, *(-i for i in old), *(-constants[name] for name in re.findall(r"effect == -(\w+)", signed_rule)),
             *range(-constants["PoisonResistance"], -constants["FireResistance"] + 1)]
        )
        self.artifact_ids = {
            base.id: tuple(a["artifact_id"] for a in audit.artifacts if a["base_id"] == base.id)
            for base in audit.bases[1:]
        }
        _require_literal(source, "return { Catalog[base].effect, Stamina, Armor, FireWard, SpellWard };",
                         "Roll compensation pool")
        _require_literal(source, "if (i < 2 && tier < ceiling && rng() % (i ? 4 : 5) == 0)",
                         "Roll drawback progression")
        _require_literal(source, "bad = bad == Stamina ? Armor : Stamina;", "Roll repeated drawback stats")

    def pool(self, base):
        return tuple(self.c[stat] for stat in
                     (self.audit.bases[base].effect, "Stamina", "Armor", "FireWard", "SpellWard"))

    def core_rolls(self, base, starting_tier):
        """All stat sequences possible from Roll for these two arguments."""
        if not 0 < base < len(self.audit.bases) or not BASIC <= starting_tier <= ARTIFACT:
            raise ValueError("Unknown base or starting tier")
        artifacts = self.artifact_ids[base]
        ceiling = ARTIFACT if artifacts else LEGENDARY
        if starting_tier > ceiling:
            return
        drawbacks = []
        penalty = self.pool(base)[0]
        for tier in range(starting_tier, min(ceiling + 1, starting_tier + 3)):
            benefit = sorted(set(self.pool(base)) - {-effect for effect, _ in drawbacks})
            for stat, artifact in product(benefit, artifacts if tier == ARTIFACT else (0,)):
                yield GearCopy(base, (*drawbacks, (stat, tier)), artifact=artifact)
            drawbacks.append((-penalty, tier))
            penalty = self.next_penalty(penalty)

    def next_penalty(self, penalty):
        return self.c["Armor" if penalty == self.c["Stamina"] else "Stamina"]

    def compensates(self, penalty, benefit):
        stats = self.c
        same = {
            "MaxHealth": ("Stamina",), "MaxMana": ("Wisdom",), "PhysicalArmor": ("Armor", "ImpactArmor"),
            "FireResistance": ("FireWard", "HazardFire", "SpellWard", "SpellMitigation"),
            "IceResistance": ("SpellWard", "SpellMitigation"), "LightResistance": ("SpellWard", "SpellMitigation"),
            "SpellMitigation": ("SpellWard",), "SlowResistance": ("Strength",),
            "TargetedAim": ("StillAim", "StepAim"), "SpellDamage": ("LightDamage",),
            "WaterTechniqueDamage": ("WaterDamage",), "OwnPotionHealing": ("RemedyReceived",),
            "PoisonResistance": ("Stamina", "PoisonTickReduction", "FullPowerPoisonTickReduction"),
        }
        return penalty == benefit or any(
            penalty == stats[key] and benefit in {stats[val] for val in choices}
            for key, choices in same.items()
        )

    def valid_drawback(self, copy, kind, entry):
        c = self.c
        p = entry.effect
        other = copy.suffix if kind == "prefix" else copy.prefix
        if p in {c[s] for s in ("PriceOfArmorRecovery", "BreachwornSpellDamage", "StolenTimeWindup",
                                "BurstStride", "MissedInterruptWindup")}:
            if copy.first_tier != RARE or len(copy.affixes) > 2:
                return False
        if p in {c["HollowGuardRecovery"], c["BrokenRhythmRecovery"]}:
            if copy.first_tier != MAGIC or len(copy.affixes) > 2 or other or copy.stat(1) not in {c["Stamina"], c["Armor"]}:
                return False
        if p == c["GroundShockStagger"]:
            if copy.first_tier != UNCOMMON or copy.tier(1) != MAGIC or copy.stat(1) <= 0 or len(copy.affixes) > 2:
                return False
        if (not 0 < copy.base < len(self.audit.bases) or copy.artifact or not entry.bases & (1 << copy.base)
                or copy.first_tier > entry.tier or len(copy.affixes) > 2 and other):
            return False
        innate = self.pool(copy.base)[0]
        if self.compensates(p, innate) and (p, innate) != (c["PhysicalArmor"], c["Armor"]):
            return False
        for name, id_ in (("prefix", copy.prefix), ("suffix", copy.suffix)):
            positive = self.names[name].get(id_)
            if positive and self.compensates(p, positive.effect):
                return False
        if len(copy.affixes) < 2:
            return False
        compensation = copy.affixes[-1][0]
        if compensation not in self.pool(copy.base) or self.compensates(p, compensation):
            return False
        found = False
        for i, (effect, tier) in enumerate(copy.affixes[:-1]):
            if copy.tier(i + 1) != tier + 1 or compensation == innate:
                return False
            if tier == entry.tier and effect == -p:
                found = True
            elif effect != -innate:
                return False
            innate = self.next_penalty(innate)
        return found

    def valid_drawback_roll(self, copy):
        prefix = self.drawbacks.get(("prefix", copy.prefix))
        suffix = self.drawbacks.get(("suffix", copy.suffix))
        if prefix and suffix:
            return False
        if prefix:
            return self.valid_drawback(copy, "prefix", prefix)
        if suffix:
            return self.valid_drawback(copy, "suffix", suffix)
        return all(effect > -self.c["EffectCount"] for effect, _ in copy.affixes)

    @staticmethod
    def has_band(copy, tier):
        first = copy.first_tier
        if tier == BASIC:
            return first == BASIC
        if tier == COMMON:
            return first == COMMON or (first == BASIC and copy.tier(1) == COMMON and copy.stat(1) > 0)
        if tier == UNCOMMON and any(level == ARTIFACT for _, level in copy.affixes):
            return False
        return first >= tier or any(effect > 0 and level >= tier for effect, level in copy.affixes[1:])

    def valid_name(self, copy, kind, id_):
        c = self.c
        if (kind, id_) in self.exact_tier and copy.first_tier != self.exact_tier[kind, id_]:
            return False
        if kind == "prefix":
            if id_ in (c["RuneplatedId"], c["WardensAnswerId"]) and (
                len(copy.affixes) != 1 or copy.stat(0) not in {c[n] for n in ("Stamina", "Armor", "FireWard", "SpellWard")}
            ):
                return False
            if id_ == c["TremorMailId"] and (copy.affixes != ((c["Armor"], RARE),)):
                return False
            if id_ == c["VeilsunderId"] and copy.suffix and len(copy.affixes) > 2:
                return False
        drawback = self.drawbacks.get((kind, id_))
        if drawback:
            return self.valid_drawback(copy, kind, drawback)
        name = self.names[kind].get(id_)
        if name is None or not copy.affixes or copy.artifact or not name.bases & (1 << copy.base):
            return False
        if len(copy.affixes) > 2:
            if kind == "suffix" and copy.prefix or kind == "prefix" and name.tier >= RARE and copy.suffix:
                return False
        if kind == "prefix" and name.tier == MAGIC:
            return copy.first_tier == MAGIC and self._allows_penalties(copy, name)
        if not self.has_band(copy, name.tier):
            return False
        if kind == "prefix" and name.tier == BASIC:
            return not name.effect or all(effect != -name.effect for effect, _ in copy.affixes)
        return self._allows_penalties(copy, name)

    @staticmethod
    def _allows_penalties(copy, name):
        return not any(-16 < effect < 0 and name.drawbacks & (1 << -effect) for effect, _ in copy.affixes)

    def decode(self, copy):
        """Model GearSave's normalization of a typed payload with a valid inventory ID."""
        if not 0 < copy.base < len(self.audit.bases):
            return None
        affixes = []
        for effect, tier in copy.affixes[:3]:
            if effect not in self.signed_effects or not BASIC <= tier <= ARTIFACT:
                break
            affixes.append((effect, tier))
        artifact = copy.artifact if (copy.artifact in self.artifact_ids[copy.base] and affixes
                                     and affixes[-1][0] > 0 and affixes[-1][1] == ARTIFACT) else 0
        decoded = replace(copy, affixes=tuple(affixes), artifact=artifact)
        named = any((kind, id_) in self.drawbacks for kind, id_ in (("prefix", copy.prefix), ("suffix", copy.suffix)))
        if named and len(affixes) != len(copy.affixes) or not self.valid_drawback_roll(decoded):
            return None
        if not self.valid_name(decoded, "prefix", decoded.prefix):
            decoded = replace(decoded, prefix=0)
        if not self.valid_name(decoded, "suffix", decoded.suffix):
            decoded = replace(decoded, suffix=0)
        return decoded

    def display_tier(self, copy):
        """Tier shown by Gear.cpp Tier, independently of the source tier."""
        def named_tier(kind, id_):
            entry = self.drawbacks.get((kind, id_)) or self.names[kind].get(id_)
            return entry.tier if entry else BASIC

        prefix = LEGENDARY if copy.prefix == self.c["BreachwornPrefix"] else named_tier("prefix", copy.prefix)
        suffix = LEGENDARY if copy.suffix == self.c["PriceOfArmorSuffix"] else named_tier("suffix", copy.suffix)
        return max([prefix, suffix, *(tier for _, tier in copy.affixes)])

    def display_fields(self, copy):
        def name(kind, id_):
            entry = self.drawbacks.get((kind, id_)) or self.names[kind].get(id_)
            return entry.name if entry else None

        return {
            "base_name": self.audit.bases[copy.base].name,
            "tier": TIER_NAMES[self.display_tier(copy)],
            "prefix_name": name("prefix", copy.prefix),
            "suffix_name": name("suffix", copy.suffix),
            "artifact_name": next((a["name"] for a in self.audit.artifacts
                                   if (a["base_id"], a["artifact_id"]) == (copy.base, copy.artifact)), None),
        }


@dataclass(frozen=True, order=True)
class Acquisition:
    source: str
    base: int
    starting_tier: int
    region: str = ""
    identity: int = -1
    criterion: str = ""
    roll_index: int = 0


def _acquisition_routes(gear, encounters, events, constants, bases, regions):
    tokens = {base.token: base.id for base in bases}
    routes = []
    region_pools = _rows(gear, r"static const std::vector<u8> Regions\[TESS_GEAR_REGION_COUNT\]\s*=")
    if len(region_pools) != len(regions):
        raise ValueError("Regional gear pools no longer match their enum")
    pools = dict(zip(regions, region_pools))

    def add_pool(source, starting_tiers, region, identity=-1, criterion=""):
        if region not in pools:
            raise ValueError(f"Unknown gear region {region}")
        for token, tier in product(pools[region], starting_tiers):
            routes.append(Acquisition(source, tokens[token], tier, region, identity, criterion))

    for region in set(re.findall(r"return (TESS_GEAR_\w+);", _body(encounters, r"u8 LootRegion\(s16 scene\)"))):
        add_pool("ordinary", (BASIC,), region, criterion="Eligible ordinary enemy defeat")
    rooms = _body(encounters, r"const PackRoom Rooms\[\]\s*=")
    for region, name, reward in re.findall(r'(TESS_GEAR_\w+),\s*"([^"]+)",\s*\w+,\s*(\d+)', rooms):
        add_pool("named", (COMMON,), region, constants["FirstNamedClaim"] + int(reward), name)
    for source, name, tiers in (("miniboss", "MinibossGear", (UNCOMMON,)),
                                ("boss", "BossGear", (MAGIC, RARE, LEGENDARY))):
        for scene, actor, region, claim in _rows(encounters, rf"constexpr NativeGearFight {name}\[\]\s*="):
            add_pool(source, tiers, region, int(claim), f"{scene} / {actor}")
    for kind, name, _, *tail in _rows(events, r"constexpr Placement Placements\[\]\s*="):
        if kind == "Cache":
            region, claim = tail
            add_pool("miniboss", (UNCOMMON,), region, int(claim), name.strip('"'))
    offers = _matched(r"static const u8 Listings\[TESS_GEAR_OFFERS\]\s*=\s*\{([^{}]+)\};",
                      gear, "vendor listings")[1]
    for listing, token in enumerate(re.findall(r"TESS_\w+", offers)):
        merchant = ("Forest outfitter", "Goron smith", "Zora scholar")[listing // 2]
        routes.append(Acquisition("vendor", tokens[token], BASIC, identity=listing, criterion=merchant))
    quest_rows = _rows(gear, r"static const QuestBase rewards\[\]\s*=")
    for index, (item, token, *scene) in enumerate(quest_rows):
        claim = constants["FirstQuestClaim"] + index
        condition = item if not scene else f"{item} outside {scene[0]}"
        routes.append(Acquisition("quest", tokens[token], BASIC, identity=claim, criterion=condition))
        if scene:
            routes.append(Acquisition("quest", tokens[token], UNCOMMON, identity=claim,
                                      criterion=f"{item} in {scene[0]}"))
    recruits = _body(gear, r"constexpr RecruitKit RecruitKits\[\]\s*=")
    for fighter, claim, items in re.findall(r"\{ (TESS_RECRUIT_\w+), (\w+), \{ ([^{}]+) \} \}", recruits):
        for roll_index, token in enumerate(items.split(", ")):
            routes.append(Acquisition("recruit", tokens[token], COMMON, identity=constants[claim],
                                      criterion=fighter, roll_index=roll_index))
            routes.append(Acquisition("inherited", tokens[token], BASIC, criterion=fighter))
    for token, *_ in _rows(gear, r"constexpr ArtifactPair Artifacts\[\]\s*="):
        routes.append(Acquisition("finale", tokens[token], ARTIFACT,
                                  identity=constants["TESS_GEAR_FINALE_CLAIM"], criterion="Ganon clear"))
    return tuple(sorted(set(routes)))


def _award_condition(source, constants):
    """Compile the small boolean subset used by AwardFight's decorations."""
    source = source.replace("gSaveContext.ship.tesseract.rulesVersion", "rules")
    source = source.replace("source == FightReward::Boss", "boss").replace("source == FightReward::Miniboss", "!boss")
    source = re.sub(r"static_cast<u8>\(([\w:]+)\)", r"\1", source)
    source, gates = re.subn(r"Dice\(Stream::\w+, claim\)\(\) % 3 == 0", "gate", source)
    if gates > 1:
        raise ValueError("Award branch now contains more than one random gate")
    source = re.sub(r"\b(copy|named)\.(tier|affix)\[(\d+)\]",
                    lambda m: f"{m[1]}.{('tier' if m[2] == 'tier' else 'stat')}({m[3]})", source)
    ops = {"&&": "and", "||": "or", "!": "not"}
    tokens = re.findall(r"&&|\|\||[!<>=]=|[().,<>!\-]|\w+(?:::\w+)*|\S", source)
    allowed = {"copy", "named", "rules", "boss", "gate", "base", "artifact", "prefix", "suffix", "tier", "stat",
               "ValidPrefix", "ValidSuffix", "Eligible", "ValidNamedDrawbackRoll", "LeadRevealHood"}
    parts = []
    for token in tokens:
        if token in constants:
            parts.append(str(constants[token]))
        elif token == "true":
            parts.append("True")
        elif token in ops:
            parts.append(ops[token])
        elif token.isdecimal() or token in allowed or re.fullmatch(r"[().,<>\-]|[!<>=]=", token):
            parts.append(token)
        else:
            raise ValueError(f"Unknown token {token!r} in award condition")
    return compile(" ".join(parts), "<Gear.cpp award condition>", "eval"), bool(gates)


def _award_program(gear, constants):
    """Read the sequential and nested decorations following RollPoisonSuffix."""
    body = _body(gear, r"bool AwardFight\(PlayState\* play, FightReward source, u16 claim, u8 region\)")
    code = _matched(r"RollPoisonSuffix\(copy,.*?claim\);(.*?)Grant\(copy, claim\);", body, "AwardFight decoration")[1]
    constants = {**constants, "firstAid": constants["PouchSuffix::FirstAid"]}
    code = re.sub(r"constexpr u8 firstAid = static_cast<u8>\(PouchSuffix::FirstAid\);", "", code)
    tokens = re.findall(r"[^\s(){};]+|[(){};]", code)

    def group(start, end):
        token = next(tokens)
        if token != start:
            raise ValueError(f"Expected {start} in award source, got {token}")
        depth = 1
        parts = []
        while depth:
            token = next(tokens)
            depth += (token == start) - (token == end)
            if depth:
                parts.append(token)
        return parts

    def statement():
        if tokens.peek == "{":
            code = group("{", "}")
            return tuple(parse(code))
        if tokens.peek == "if":
            next(tokens)
            condition = " ".join(group("(", ")"))
            # Restore compound tokens separated around nested invocation parentheses.
            condition = re.sub(r"\s*([(),\[\]])\s*", r"\1", condition)
            condition = re.sub(r"\s*\.\s*", ".", condition)
            condition = re.sub(r"(Dice\(Stream::\w+,claim\)\(\))\s*%\s*3\s*==\s*0", r"\1 % 3 == 0", condition)
            condition = condition.replace(",claim)", ", claim)")
            test = _award_condition(condition, constants)
            yes = statement()
            if tokens.peek == "else":
                next(tokens)
                no = statement()
            else:
                no = ()
            return (("if", test, yes, no),)
        words = []
        while tokens.peek not in (";", None):
            words.append(next(tokens))
        if next(tokens, None) != ";":
            raise ValueError("Unterminated statement in AwardFight")
        flat = "".join(words)
        if flat in ("RollBossPouchSuffix(copy,claim)", "NameRolledDrawback(copy,rng,source==FightReward::Boss)"):
            return (("pouch" if flat.startswith("RollBoss") else "drawback",),)
        if flat in ("autonamed=copy", "copy=named"):
            return (("declare" if flat.startswith("auto") else "commit",),)
        assign = _matched(r"^(copy|named)\.(prefix|suffix|affix\[0\])=(-?)(\w+)$", flat, "award assignment")
        value = constants[assign[4]] * (-1 if assign[3] else 1)
        return (("assign", assign[1], assign[2], value),)

    class Cursor:
        def __init__(self, code):
            self.remaining = iter(code)
            self.peek = next(self.remaining, None)

        def __next__(self):
            token = self.peek
            if token is None:
                raise StopIteration
            self.peek = next(self.remaining, None)
            return token

    def parse(code):
        nonlocal tokens
        caller = tokens
        tokens = Cursor(code)
        try:
            while tokens.peek is not None:
                yield from statement()
        finally:
            tokens = caller

    return tuple(parse(tokens))


def _check_producers(gear):
    # These helpers are transcribed below. Check their order at each production
    # call site so a new stage cannot silently disappear from the audit.
    prefixes = ("RollBasicPrefix", "RollCommonPrefix", "RollUncommonPrefix")
    suffixes = ("RollBasicSuffix", "RollCommonSuffix", "RollUncommonSuffix")
    normal = ("Roll", *prefixes, *suffixes)
    producers = (
        (r"static void QuestGear\(GetItemEntry item\)", (*normal, "RollPoisonSuffix", "NameRolledDrawback")),
        (r"void PrepareOffers\(PlayState\* play, int merchant\)", (*normal, "NameRolledDrawback")),
        (r"void OrdinaryDefeat\(PlayState\* play, u32 identity, u8 region\)", (*normal, "NameRolledDrawback")),
        (r"void NamedDefeat\(PlayState\* play, u8 encounter, u8 region\)",
         ("Roll", *prefixes[1:], *suffixes[1:], "RollPoisonSuffix", "NameRolledDrawback")),
        (r"bool AwardFight\(PlayState\* play, FightReward source, u16 claim, u8 region\)",
         ("Roll", "RollUncommonPrefix", "RollMagicBossPrefix", "RollUncommonSuffix",
          "RollPoisonSuffix", "RollBossPouchSuffix", "NameRolledDrawback")),
        (r"void AwardRecruitGear\(u8 fighter\)", ("Roll",)),
        (r"bool AwardFinale\(\)", ("Roll",)),
    )
    for declaration, stages in producers:
        body = _body(gear, declaration)
        if tuple(re.findall(r"\b(Roll\w*|NameRolledDrawback)\(", body)) != stages:
            raise ValueError(f"Production equipment stage order changed at {declaration}")
    _require_literal(gear, "Drops(Stream::OrdinaryChance, identity, 1000, sequence)", "ordinary reward chance")
    _require_literal(gear, "Drops(Stream::NamedChance, identity, 100, defeat)", "named reward chance")
    _require_literal(gear, "tier = die < 75 ? Magic : die < 97 ? Rare : Legendary;", "boss starting tiers")
    _require_literal(gear, "gPlayState->sceneNum == reward.challengeScene ? Uncommon : Basic", "quest starting tier")
    _require_literal(gear, "offer.copy = Roll(Listings[i], rng, Basic);", "vendor starting tier")
    _require_literal(gear, "const auto copy = Roll(kit->bases[roll], rng, Common);", "recruit starting tier")
    _require_literal(gear, "Grant(Roll(pair.base, rng, Artifact), claim);", "finale starting tier")


class AcquisitionRules:
    """Enumerate finite reward branch outcomes independent of campaign PRNG seeds."""

    def __init__(self, audit, gear, encounters, events, constants, regions, current_rules):
        _check_producers(gear)
        self.audit = audit
        self.c = {**constants, **{base.token: base.id for base in audit.bases}, **audit.recruits}
        self.copy = audit.copy_rules
        self.current_rules = current_rules
        self.routes = _acquisition_routes(gear, encounters, events, constants, audit.bases, regions)
        self.award = _award_program(gear, self.c)

    def tier_pool(self, copy, kind, first, last):
        return tuple(replace(copy, **{kind: id_}) for id_ in range(first, last + 1)
                     if self.copy.valid_name(copy, kind, id_))

    def _normal_prefixes(self, copy, rules, low):
        c = self.c
        states = (copy,)
        for enabled, first, last in (
            (low and rules >= c["BasicPrefixRules"], 1, 10),
            (low and rules >= c["CommonPrefixRules"], 11, 20),
            (rules >= c["UncommonPrefixRules"], 21, 30),
        ):
            if enabled:
                states = tuple(result for state in states for result in
                               (self.tier_pool(state, "prefix", first, last) or (state,)))
        return states

    def _magic_boss(self, copy, rules):
        c = self.c
        if copy.prefix or copy.first_tier != MAGIC or rules < c["MagicPrefixRules"]:
            return (copy,)
        channel = self.tier_pool(copy, "prefix", c["MagicPrefix::Brightchannel"], c["MagicPrefix::Riverchannel"])
        if channel:
            return channel
        roots = self.tier_pool(copy, "prefix", c["MagicPrefix::Ironroot"], c["MagicPrefix::Ironroot"])
        if rules < c["IronrootRules"]:
            roots = ()
        if rules >= c["WarmetalRules"] and self.copy.valid_name(copy, "prefix", c["MagicPrefix::Warmetal"]):
            return (*roots, replace(copy, prefix=c["MagicPrefix::Warmetal"]))
        attacks = self.tier_pool(copy, "prefix", c["MagicPrefix::Guardbreakers"], c["MagicPrefix::Braidbound"])
        attacks = tuple(entry for entry in attacks if entry.prefix != c["SkysplitId"])
        return (*roots, *(attacks if rules >= c["CombatMagicPrefixRules"] and attacks else (copy,)))

    def _ordinary_suffixes(self, copy, rules, low, poison):
        c = self.c
        states = {copy}
        for enabled, first, last in (
            (low and rules >= c["BasicSuffixRules"], 1, 10),
            (low and rules >= c["CommonSuffixRules"], 11, 20),
            (rules >= c["UncommonSuffixRules"], 24, 30),
        ):
            if enabled:
                states.update(self.tier_pool(copy, "suffix", first, last))
        if rules >= max(c["UncommonSuffixRules"], c["RemedySuffixRules"]) and self.copy.has_band(copy, UNCOMMON):
            for key in ("UncommonSuffix::PackedSatchel", "UncommonSuffix::FreshBandage"):
                if self.copy.valid_name(copy, "suffix", c[key]):
                    states.add(replace(copy, suffix=c[key]))
                    break
        if poison and rules >= c["PoisonSuffixRules"]:
            value = c["LongVigilId"] if self.copy.valid_name(copy, "suffix", c["LongVigilId"]) else c["ClearBloodId"]
            if self.copy.valid_name(copy, "suffix", value):
                states.add(replace(copy, suffix=value))
        return states

    def _named_drawback(self, copy, rules, boss):
        c = self.c
        minimum = c["RemedyTechniqueDrawbackRules" if boss else "NamedDrawbackRules"]
        if rules < minimum or copy.stat(0) >= 0 or copy.artifact:
            return {copy}
        competes = {c[id_] for id_ in ("WarpedPrefix", "DullcorePrefix", "BluntPrefix", "FlimsyPrefix",
                                       "UnbracedPrefix", "OverhungPrefix")}
        excluded = {("prefix", c[id_]) for id_ in ("OathweightPrefix", "CrazegripPrefix", "BreachwornPrefix")}
        excluded |= {("suffix", c[id_]) for id_ in ("NarrowLedgeSuffix", "StolenTimeSuffix", "PriceOfArmorSuffix")}
        special = {c[id_] for id_ in ("GroundShockStagger", "HollowGuardRecovery", "BrokenRhythmRecovery")}
        legal = []
        first_rules = None
        for (kind, id_), entry in self.copy.drawbacks.items():
            if entry.effect == c["GroundShockStagger"]:
                continue
            if rules < entry.rules or first_rules is not None and first_rules != entry.rules:
                break
            if (kind, id_) in excluded or entry.effect in special or boss != (entry.rules == c["RemedyTechniqueDrawbackRules"]):
                continue
            if (kind == "prefix" and copy.prefix and id_ not in competes) or (kind == "suffix" and copy.suffix):
                continue
            for index, (effect, tier) in enumerate(copy.affixes[:-1]):
                if effect >= 0:
                    break
                if tier == entry.tier:
                    affixes = (*copy.affixes[:index], (-entry.effect, tier), *copy.affixes[index + 1:])
                    candidate = replace(copy, affixes=affixes, **{kind: id_})
                    if self.copy.valid_drawback_roll(candidate):
                        legal.append(candidate)
                        first_rules = entry.rules
        if not legal:
            return {copy}
        if legal[0].prefix in competes and copy.prefix:
            # Production uses the same random word for both modulo tests.
            return {copy, *(legal[i % len(legal)] for i in range(0, lcm(3, len(legal)), 3))}
        return set(legal)

    def _pouch(self, copy, rules):
        c = self.c
        if copy.suffix or rules < c["PouchSuffixRules"]:
            return {copy}
        return {copy, *(replace(copy, suffix=c[key]) for key in ("PouchSuffix::RescueBow", "PouchSuffix::LastRemedy")
                        if self.copy.valid_name(copy, "suffix", c[key]))}

    def _valid_hood(self, copy):
        return (copy.base == self.c["TESS_TRAVELER_HOOD"] and copy.first_tier == MAGIC
                and self.audit.eligible(0, copy.base, prefix=copy.prefix, suffix=copy.suffix)
                and (not copy.prefix or self.copy.valid_name(copy, "prefix", copy.prefix))
                and (not copy.suffix or self.copy.valid_name(copy, "suffix", copy.suffix))
                and self.copy.valid_drawback_roll(copy))

    def _apply(self, statements, states, rules, boss):
        functions = {
            "ValidPrefix": lambda copy, id_: self.copy.valid_name(copy, "prefix", id_),
            "ValidSuffix": lambda copy, id_: self.copy.valid_name(copy, "suffix", id_),
            "ValidNamedDrawbackRoll": lambda copy, complete: complete and self.copy.valid_drawback_roll(copy),
            "Eligible": lambda fighter, copy: self.audit.eligible(fighter, copy.base, prefix=copy.prefix, suffix=copy.suffix),
            "LeadRevealHood": self._valid_hood,
        }
        for operation, *args in statements:
            output = set()
            for copy, named in states:
                if operation == "if":
                    (condition, may_vary), yes, no = args
                    local = {**functions, "copy": copy, "named": named, "rules": rules, "boss": boss}
                    choices = {bool(eval(condition, {"__builtins__": {}}, {**local, "gate": gate}))
                               for gate in ((False, True) if may_vary else (False,))}
                    for choice in choices:
                        branch = yes if choice else no
                        taken = self._apply(branch, {(copy, named)}, rules, boss)
                        if any(statement[0] == "declare" for statement in branch):
                            output.update((result, named) for result, _ in taken)
                        else:
                            output.update(taken)
                elif operation == "pouch":
                    output.update((entry, named) for entry in self._pouch(copy, rules))
                elif operation == "drawback":
                    output.update((entry, named) for entry in self._named_drawback(copy, rules, boss))
                elif operation == "declare":
                    output.add((copy, copy))
                elif operation == "commit":
                    output.add((named, named))
                elif operation == "assign":
                    target, field, value = args
                    old = copy if target == "copy" else named
                    if field == "affix[0]":
                        new = replace(old, affixes=((value, old.first_tier), *old.affixes[1:]))
                    else:
                        new = replace(old, **{field: value})
                    output.add((new, named) if target == "copy" else (copy, new))
            states = output
        return states

    @lru_cache(maxsize=256)
    def outcomes(self, source, base, starting_tier, rules):
        """Distinct acquisition candidates for one supported source/base/start tier."""
        if not any((r.source, r.base, r.starting_tier) == (source, base, starting_tier) for r in self.routes):
            return ()
        if source == "inherited":
            return (GearCopy(base),)
        core = tuple(self.copy.core_rolls(base, starting_tier))
        if source in {"recruit", "finale"}:
            return core
        combat = source in {"boss", "miniboss"}
        states = set()
        for raw in core:
            named = self._normal_prefixes(raw, rules, not combat)
            for first in named:
                for second in self._magic_boss(first, rules) if source == "boss" else (first,):
                    states.update(self._ordinary_suffixes(second, rules, not combat,
                                                          combat or source in {"quest", "named"}))
        if combat:
            return tuple(sorted({copy for copy, _ in self._apply(
                self.award, {(copy, None) for copy in states}, rules, source == "boss"
            )}))
        return tuple(sorted({result for copy in states for result in self._named_drawback(copy, rules, False)}))

    def variant_routes(self, *, base=None, source=None, rules=None, fighter=None, cold=False):
        """Map each distinct payload to its compatible native acquisition routes.

        Routes are draw-branch support, without a deterministic seed witness.
        With cold=True, merge the payloads that normalize to the same saved copy.
        """
        if rules is None:
            rules = self.current_rules
        if not 0 <= rules <= self.current_rules:
            raise ValueError(f"Rules must be between 0 and {self.current_rules}")
        variants = {}
        for route in self.routes:
            if (base is not None and base != route.base) or (source is not None and source != route.source):
                continue
            for awarded in self.outcomes(route.source, route.base, route.starting_tier, rules):
                copy = self.copy.decode(awarded) if cold else awarded
                if copy is None:
                    continue
                if fighter is not None and not self.audit.eligible(fighter, copy.base,
                                                                   prefix=copy.prefix, suffix=copy.suffix):
                    continue
                variants.setdefault(copy, set()).add(route)
        return {copy: tuple(sorted(routes)) for copy, routes in sorted(variants.items())}

    def factorized_loadouts(self, fighter, variants):
        """Count per-slot type products, conditional on copies jointly available."""
        id_ = self.audit.recruit_id(fighter)
        weights = Counter(
            copy.base for copy in variants
            if self.audit.eligible(id_, copy.base, prefix=copy.prefix, suffix=copy.suffix)
        )
        slots = tuple(tuple((base, weights[base] if base else 1) for base in options)
                      for options in self.audit.slot_options(id_))
        off_weight = sum(weight for _, weight in slots[OFF])
        hands = sum(weight * (1 if self.audit.bases[base].two_handed else off_weight)
                    for base, weight in slots[MAIN])
        independent_slots = [sum(weight for _, weight in options) for options in slots[2:]]
        total = hands * prod(independent_slots)
        return {"recruit_id": id_, "slot_base_weights": slots, "hand_factor": hands,
                "independent_slot_factors": independent_slots, "conditional_product": total,
                "conditional_product_decimal": str(total)}

    def summary(self, *, base=None, source=None, rules=None, fighter=None):
        filters = {"base": base, "source": source, "rules": rules, "fighter": fighter}
        live = self.variant_routes(**filters)
        cold = self.variant_routes(**filters, cold=True)
        route_counts = Counter(source for routes in live.values() for source in {r.source for r in routes})
        cases = [self.audit.recruit_id(fighter)] if fighter is not None else range(len(self.audit.recruits))
        return {
            "schema_version": 1,
            "rules": self.current_rules if rules is None else rules,
            "filters": {k: v for k, v in filters.items() if v is not None},
            "candidate_payloads": len(live),
            "cold_payloads": len(cold),
            "candidate_payloads_changed_on_decode": sum(self.copy.decode(copy) != copy for copy in live),
            "candidate_payloads_by_source": dict(sorted(route_counts.items())),
            "candidate_payloads_by_display_tier": dict(sorted(Counter(
                TIER_NAMES[self.copy.display_tier(copy)] for copy in live
            ).items())),
            "source_conditions": {
                "ordinary": "1 in 1,000 per eligible defeat, starting Basic",
                "named": "1 in 100 per eligible named defeat, starting Common",
                "miniboss": "One reward per claim, starting Uncommon",
                "boss": "One reward per claim, starting Magic 75%, Rare 22%, Legendary 3%",
                "quest": "One reward per item claim, starting Basic or Uncommon in the specified challenge scene",
                "vendor": "One rolled Basic-start offer per listing and cycle, purchase requires rupees and a bag cell",
                "recruit": "One Common-start joining reward per listed item",
                "inherited": "Unrolled joining kit on a new cycle for inherited recruits",
                "finale": "One guaranteed Artifact-start reward per finale claim",
            },
            "candidate_loadout_factors": [self.factorized_loadouts(id_, live) for id_ in cases],
            "cold_loadout_factors": [self.factorized_loadouts(id_, cold) for id_ in cases],
            "limits": [
                "Acquisition candidates follow the current source, named and ordinary drop branches, rule gates, "
                "decoration priority, and call sites. Independent random branches are explored symbolically. "
                "No campaign-seed reachability or probability is asserted.",
                "The same payload from multiple routes counts once in a slot. Source totals overlap.",
                "Products assume the bag contains needed copies simultaneously. Two identical accessories need two copies. "
                "Quest and boss claims, offer stock, currency, copy caps and campaign progression constrain co-acquisition.",
                "Prefix, suffix, artifact, and signed affix sequence define the copy type. Inventory IDs, locked state, "
                "and mutable use counters are outside this type space.",
                "Display tier is derived from the item payload. A display difference or matching idle prop key "
                "does not establish any visual result.",
            ],
        }


def _read_catalog(source, recruits, base_tokens, slots):
    masks = {"0": 0}

    def mask_for(expression):
        if _compact(expression) == "(WearerBit(TESS_RECRUIT_COUNT)-1)&~WearerBit(TESS_RECRUIT_COUNTERPART)":
            return (1 << len(recruits)) - 1 - (1 << recruits["TESS_RECRUIT_COUNTERPART"])
        mask = 0
        for term in expression.split("|"):
            term = term.strip()
            bit = re.fullmatch(r"WearerBit\((TESS_RECRUIT_\w+)\)", term)
            if bit:
                mask |= 1 << recruits[bit[1]]
            else:
                mask |= masks[term]
        return mask

    definitions = _body(source, r"enum WearerMask\s*:\s*u64")
    for entry in definitions.split(","):
        name, expression = entry.split("=", 1)
        masks[name.strip()] = mask_for(expression)
    for name, expression in re.findall(r"constexpr u64 (New\w+Wearers)\s*=([^;]+);", source):
        masks[name] = mask_for(expression)

    body = _body(source, r"const Item Catalog\[TESS_GEAR_BASE_COUNT\]\s*=")
    row_pattern = r'\{\s*"([^"]+)",\s*(TESS_\w+),([^,]+),\s*(\w+),\s*(false|true)\s*\}'
    rows = re.findall(row_pattern, body)
    if len(rows) != len(base_tokens) or re.sub(row_pattern + r"\s*,?", "", body).strip():
        raise ValueError("Catalog rows no longer match the saved base IDs")
    return tuple(
        GearBase(id_, token, name, slots.index(slot), mask_for(wearers), effect, handed == "true")
        for id_, (token, (name, slot, wearers, effect, handed)) in enumerate(zip(base_tokens, rows))
    )


def _read_restrictions(source, numeric, recruits):
    body = _compact(_body(source, r"bool Eligible\(u8 fighter, const TesseractGearCopy& copy\)"))
    reject = re.compile(r"if\((.*?)\)(?:\{returnfalse;\}|returnfalse;)")
    restrictions = []

    def add(options, allowed, comparison):
        for option in options:
            match = re.fullmatch(r"copy\.(prefix|suffix)" + comparison + r"(\w+)", option)
            if match is None or match[2] not in numeric:
                raise ValueError(f"Unrecognized affix wearer condition {option}")
            restrictions.append(WearerRestriction(match[1], numeric[match[2]], match[2], allowed))

    for match in reject.finditer(body):
        select, *fighters = match[1].split("&&")
        allowed = []
        for fighter in fighters:
            comparison = re.fullmatch(r"fighter!=(TESS_RECRUIT_\w+)", fighter)
            if comparison is None:
                raise ValueError(f"Unrecognized fighter condition {fighter}")
            allowed.append(recruits[comparison[1]])
        if not allowed:
            raise ValueError("Affix rejection without a wearer condition")
        add(select.strip("()").split("||"), tuple(sorted(allowed)), "==")

    tail = reject.sub("", body)
    final = re.fullmatch(
        r"returnEligible\(fighter,copy\.base\)&&\(((?:fighter==TESS_RECRUIT_\w+\|\|)+)\((.*?)\)\);",
        tail,
    )
    if final is None:
        raise ValueError("Unrecognized final affix wearer condition")
    allowed = tuple(sorted(recruits[token] for token in re.findall(r"fighter==(TESS_RECRUIT_\w+)", final[1])))
    add(final[2].split("&&"), allowed, "!=")
    return tuple(restrictions)


def _check_slot_rules(gear, gear_save, gear_menu):
    base = _body(gear, r"bool Eligible\(u8 fighter, u8 base\)")
    expected = """
        if (fighter >= TESS_RECRUIT_COUNT || base == 0 || base >= TESS_GEAR_BASE_COUNT) return false;
        if (fighter == TESS_RECRUIT_COUNTERPART) fighter = TESS_RECRUIT_NONE;
        return Catalog[base].wearers & WearerBit(fighter);
    """
    if _compact(base) != _compact(expected):
        raise ValueError("Production base-wearer predicate changed")
    equip = _body(gear, r"bool Equip\(u32 id, u8 fighter, u8 slot\)")
    _require_literal(equip, "if (!c || !Recruited(fighter) || !Eligible(fighter, *c) "
                     "|| slot >= TESS_GEAR_SLOT_COUNT) return false;", "equip entry")
    _require_literal(equip, "if (base.slot != slot && !(base.slot == TESS_ACCESSORY_ONE "
                     "&& slot == TESS_ACCESSORY_TWO)) return false;", "accessory slots")
    _require_literal(equip, "if (auto* prior = Worn(fighter, slot))", "slot replacement")
    _require_literal(equip, "prior->wearer = 0;", "slot occupant removal")
    _require_literal(equip, "if (base.twoHanded) { if (auto* off = Worn(fighter, TESS_OFF_HAND))",
                     "two-handed replacement")
    _require_literal(equip, "off->wearer = 0;", "off-hand occupant removal")
    _require_literal(equip, "c->wearer = fighter + 1; c->slot = slot;", "equip assignment")
    worn = _body(gear, r"TesseractGearCopy\* Worn\(u8 fighter, u8 slot\)")
    _require_literal(worn, "c.slot == slot || (slot == TESS_OFF_HAND && Catalog[c.base].twoHanded)",
                     "off-hand lookup")
    _require_literal(gear_save, "if (seats[c.slot] || (both && seats[TESS_OFF_HAND])) c.wearer=0;",
                     "duplicate occupancy on load")
    _require_literal(gear_menu, 's==TESS_MAIN_HAND ? "Joining weapon":"Empty"', "empty slot labels")
    unequip = _body(gear, r"bool Unequip\(u32 id\)")
    _require_literal(unequip, "if (!c || !c->wearer) return false;", "unequip entry")
    _require_literal(unequip, "c->wearer = 0; return true;", "empty previously equipped slot")


def _read_forms(recruit_tokens, names, companion_source, lead_tokens):
    expected_ages = {
        "EPONA": ("EponaKit", "adult"), "MALON": ("MalonKit", "child"),
        "RUTO": ("RutoKit", "child"), "SHEIK": ("ZeldaKit", "child"),
    }
    init = _body(companion_source, r"void Init\(Actor\* actor, PlayState\* play\)")
    mapped = dict(re.findall(r"case TESS_RECRUIT_(\w+):\s*f\.kit = (\w+Kit)\(f\.kit\);", init))
    if mapped != {id_: fn for id_, (fn, _) in expected_ages.items()}:
        raise ValueError("Production age-dependent kit dispatch changed")
    for fn, age in expected_ages.values():
        _require_literal(_body(companion_source, rf"const Kit\* {fn}\(const Kit\* kit\)"),
                         f"LINK_IS_{age.upper()}", f"{fn} age")
    _require_literal(companion_source, "const bool tall = gSaveContext.ship.tesseract.naviLook != 0;",
                     "Navi appearance forms")
    variants = {
        "RUTO": ("child", "adult"), "MALON": ("child", "adult"), "EPONA": ("foal", "adult"),
        "SHEIK": ("zelda-child", "sheik-adult"), "NAVI": ("native", "compact", "humanoid"),
    }
    ages = {"child": "child", "adult": "adult", "foal": "child",
            "zelda-child": "child", "sheik-adult": "adult"}
    navi_conditions = {
        "native": "Before Navi's Personal technique is usable",
        "compact": "Navi's Personal technique is usable and naviLook is 0",
        "humanoid": "Navi's Personal technique is usable and naviLook is 1",
    }
    forms = []
    for recruit_id, token in enumerate(recruit_tokens):
        suffix = token.removeprefix("TESS_RECRUIT_")
        key = suffix.lower().replace("_", "-")
        if suffix in {"NONE", "COUNTERPART"}:
            role = "lead" if suffix == "NONE" else "counterpart"
            for lead in lead_tokens:
                hero = lead.removeprefix("TESS_LEAD_").lower()
                opposite = "TESS_LEAD_LINKLE" if lead == "TESS_LEAD_LINK" else "TESS_LEAD_LINK"
                campaign_lead = lead if role == "lead" else opposite
                for age in ("child", "adult"):
                    forms.append(Form(f"{role}/{hero}/{age}", recruit_id, token, hero.capitalize(), age, campaign_lead))
        elif suffix in variants:
            for variant in variants[suffix]:
                name = "Zelda" if variant == "zelda-child" else names[recruit_id]
                forms.append(Form(f"{key}/{variant}", recruit_id, token, name,
                                  ages.get(variant), condition=navi_conditions.get(variant)))
        else:
            forms.append(Form(key, recruit_id, token, names[recruit_id]))
    return tuple(forms)


class LoadoutAudit:
    """Base loadouts for one recruited fighter at a time, with the bag assumed sufficient.

    The zero in a slot means no independent gear copy. A two-handed main still
    occupies the off hand. The two accessory positions are independently ordered.
    """

    @classmethod
    def from_source(cls, root=DEFAULT_ROOT):
        root = Path(root)
        gear = _source_text(root / TESSERACT / "Gear.cpp")
        header = _source_text(root / TESSERACT / "Gear.hpp")
        subclasses = _source_text(root / TESSERACT / "Companions.cpp")
        save_header = _source_text(root / "soh/include/z64save.h")
        gear_header = _source_text(root / "soh/include/tesseract_gear.h")
        regions = _enum(_source_text(root / TESSERACT / "Gear.h"), "TesseractGearRegion")[:-1]
        campaign = _source_text(root / TESSERACT / "Campaign.h")
        current_rules = int(_matched(r"#define TESSERACT_NEW_RUN_RULES_VERSION (\d+)", campaign, "campaign rules")[1])
        constants = _numeric_constants(gear, header)
        limits = re.findall(r"\b(TESS_GEAR_CAP|TESS_GEAR_FINALE_CLAIM) = (\d+)", gear_header)
        constants.update((name, int(value)) for name, value in limits)
        recruit_tokens = _enum(save_header, "TesseractRecruit")[:-1]
        base_tokens = _enum(gear_header, "TesseractGearBase")[:-1]
        slots = _enum(gear_header, "TesseractGearSlot")[:-1]
        if slots != SLOT_TOKENS:
            raise ValueError("Production slot order changed")
        recruits = {token: id_ for id_, token in enumerate(recruit_tokens)}
        names_body = _matched(r"static constexpr const char\* names\[\]\s*=\s*\{(.*?)\};", gear, "fighter names")[1]
        names = re.findall(r'"([^"]*)"', names_body)
        if len(names) != len(recruits):
            raise ValueError("Production names no longer match the roster")
        names[recruits["TESS_RECRUIT_NONE"]] = "Lead (Link or Linkle)"
        names[recruits["TESS_RECRUIT_COUNTERPART"]] = "Counterpart (Link or Linkle)"
        _check_slot_rules(gear, _source_text(root / TESSERACT / "GearSave.cpp"),
                          _source_text(root / TESSERACT / "GearMenu.cpp"))
        forms = _read_forms(recruit_tokens, names, subclasses, _enum(save_header, "TesseractLead")[:-1])
        audit = cls(recruits, names, forms, _read_catalog(gear, recruits, base_tokens, slots),
                    _read_restrictions(gear, constants, recruits), _enum(save_header, "TesseractOutfit")[:-1],
                    gear, subclasses, constants)
        audit.acquisition = AcquisitionRules(audit, gear, _source_text(root / TESSERACT / "Encounters.cpp"),
                                             _source_text(root / TESSERACT / "DungeonEvents.cpp"),
                                             constants, regions, current_rules)
        return audit

    def __init__(self, recruits, names, forms, bases, restrictions, outfits, gear, companions, constants):
        self.recruits = recruits
        self.names = tuple(names)
        self.forms = forms
        self.bases = bases
        self.wearer_restrictions = restrictions
        self.outfit_tokens = outfits
        self.form_by_id = {form.id: form for form in forms}
        base_by_token = {base.token: base.id for base in bases}
        self.counterpart = recruits["TESS_RECRUIT_COUNTERPART"]
        self.joining_kits = {
            recruits[token]: tuple(base_by_token[item] for item in items.split(", "))
            for token, items in re.findall(r"\{ (TESS_RECRUIT_\w+), \w+, \{ ([^{}]+) \} \}",
                                            _body(gear, r"constexpr RecruitKit RecruitKits\[\]\s*="))
        }
        self.artifacts = [
            {"base_id": base_by_token[token], "artifact_id": int(id_) + offset, "name": name}
            for token, id_, prefix, suffix in re.findall(
                r'\{ (TESS_\w+), (\d+), "([^"]+)", "([^"]+)" \}',
                _body(gear, r"constexpr ArtifactPair Artifacts\[\]\s*="))
            for offset, name in ((0, prefix), (100, suffix))
        ]
        self.copy_rules = CopyRules(self, gear, constants)
        mounts = _body(companions, r"EquipmentMounts HandMounts\(const Fighter& f\)")
        self.generic_mounts = {
            recruits[token] for token in re.findall(r"case (TESS_RECRUIT_\w+):", mounts)
        }
        draw = _body(companions, r"void Equipment\(PlayState\* play, s32 limb, Gfx\*\*, Vec3s\*, void\* ref, Gfx\*\* gfx\)")
        self.generic_models = {
            base_by_token[token] for token in re.findall(r"case (TESS_\w+):", draw)
        }

    def recruit_id(self, selector: int | str) -> int:
        """Resolve a numeric recruit ID, native token or audit form ID."""
        if isinstance(selector, str):
            if selector in self.form_by_id:
                return self.form_by_id[selector].recruit_id
            if selector in self.recruits:
                return self.recruits[selector]
            if not selector.isdecimal():
                raise ValueError(f"Unknown fighter or form {selector!r}")
            selector = int(selector)
        if not isinstance(selector, int) or not 0 <= selector < len(self.recruits):
            raise ValueError(f"Unknown fighter {selector!r}")
        return selector

    def base_id(self, selector: int | str) -> int:
        """Resolve an equipment base ID, native token or displayed base name."""
        if isinstance(selector, str):
            if selector.isdecimal():
                selector = int(selector)
            else:
                matches = [base.id for base in self.bases if selector in (base.token, base.name)]
                if matches:
                    selector = matches[0]
        if not isinstance(selector, int) or not 0 < selector < len(self.bases):
            raise ValueError(f"Unknown equipment base {selector!r}")
        return selector

    def eligible(self, fighter: int | str, base: int, *, prefix: int = 0, suffix: int = 0) -> bool:
        """Match Gear.cpp's wearer predicates for a base or a decoded copy.

        This does not decide if that prefix, suffix or roll can exist on the base.
        """
        id_ = self.recruit_id(fighter)
        base_wearer = 0 if id_ == self.counterpart else id_
        if not 0 < base < len(self.bases) or not self.bases[base].wearer_mask & (1 << base_wearer):
            return False
        affixes = {"prefix": prefix, "suffix": suffix}
        return all(affixes[rule.kind] != rule.id or id_ in rule.allowed_recruit_ids
                   for rule in self.wearer_restrictions)

    def slot_options(self, fighter: int | str) -> tuple[tuple[int, ...], ...]:
        """Return per-slot base options before applying the two-hand exclusion."""
        id_ = self.recruit_id(fighter)
        choices = [[0] for _ in SLOT_TOKENS]
        for base in self.bases[1:]:
            if self.eligible(id_, base.id):
                choices[base.slot].append(base.id)
                if base.slot == ACCESSORY_ONE:
                    choices[ACCESSORY_TWO].append(base.id)
        return tuple(tuple(items) for items in choices)

    def _axes(self, fighter):
        slots = self.slot_options(fighter)
        hands = tuple((main, off) for main in slots[MAIN]
                      for off in ((0,) if self.bases[main].two_handed else slots[OFF]))
        return hands, *slots[2:]

    def loadout_count(self, fighter: int | str) -> int:
        return prod(map(len, self._axes(fighter)))

    def iter_loadouts(self, fighter: int | str, start: int = 0,
                      limit: int | None = None) -> Iterator[tuple[int, ...]]:
        """Yield ordered eight-slot tuples at stable zero-based indices.

        Sort order is ascending base ID per slot, with the last changing fastest.
        Seeking to an index does not iterate the preceding loadouts.
        """
        axes = self._axes(fighter)
        sizes = tuple(map(len, axes))
        count = prod(sizes)
        if not 0 <= start <= count or (limit is not None and limit < 0):
            raise ValueError("Invalid loadout start or limit")
        end = count if limit is None else min(count, start + limit)
        for index in range(start, end):
            offsets = [0] * len(axes)
            for i in range(len(axes) - 1, -1, -1):
                index, offsets[i] = divmod(index, sizes[i])
            main, off = axes[0][offsets[0]]
            yield main, off, *(axis[offset] for axis, offset in zip(axes[1:], offsets[1:]))

    def iter_form_loadouts(self) -> Iterator[tuple[str, tuple[int, ...], tuple[str, ...]]]:
        """Stream (form ID, ordered base slots, predicted idle prop key) in form order."""
        for form in self.forms:
            hands = self._axes(form.recruit_id)[0]
            keys = {(main, off): self.idle_prop_key(form.id, main, off) for main, off in hands}
            for slots in self.iter_loadouts(form.recruit_id):
                yield form.id, slots, keys[slots[:2]]

    def idle_prop_key(self, form_id: str, main: int, off: int) -> tuple[str, ...]:
        """Source projection of directly rendered held props in ordinary idle.

        Compare within one form, with the same outfit, native equipment and game
        state. This key does not establish visual equivalence in gameplay.
        """
        form = self.form_by_id[form_id]
        token = form.recruit_token.removeprefix("TESS_RECRUIT_")
        main_token, off_token = self.bases[main].token, self.bases[off].token
        if token == "NONE":
            return ("native-player-equipment",)
        if token == "COUNTERPART":
            return ("rest-sheathed-sword",)
        if token == "SARIA":
            blade = main_token == "TESS_SCOUT_BLADE"
            knife = off_token == "TESS_PARRY_KNIFE" and (not main or blade)
            return ("scout-blade" if blade else "carried-bow",
                    "parry-knife" if knife else "off-hand-empty")
        if token == "DARUNIA":
            if main_token == "TESS_FORGE_HAMMER":
                return ("two-handed-forge-hammer",)
            return ("one-handed-hammer", "kite-shield" if off_token == "TESS_KITE_SHIELD" else "off-hand-empty")
        if token == "NAVI":
            if form_id == "navi/native":
                return ("native-fairy",)
            return tuple(self.bases[base].token for base in (main, off) if base)
        if token == "MALON":
            prop = {
                "TESS_SCOUT_SPEAR": "scout-spear", "TESS_RANCH_CROOK": "ranch-crook-large-stick",
            }.get(main_token, "default-stick")
            return (prop, "reed-buckler" if off_token == "TESS_REED_BUCKLER" else "off-hand-empty")
        if token == "DAMPE":
            return ("grave-lantern" if off_token == "TESS_GRAVE_LANTERN" else "shovel",)
        if token == "INGO":
            return ("scout-spear" if main_token == "TESS_SCOUT_SPEAR" else "pitchfork",)
        if token == "GERUDO_GUARD":
            return ("scout-spear" if main_token == "TESS_SCOUT_SPEAR" else "glaive",)
        if token == "ARCHERY_ATTENDANT":
            return ("bow",)
        if token == "TRAINING_GROUND_ATTENDANT":
            return ("scout-blade-large" if main_token == "TESS_SCOUT_BLADE" else "scout-blade-default",)
        if token == "HYRULE_GUARD":
            return ("stock-spear",)
        if form.recruit_id in self.generic_mounts:
            return tuple(self.bases[base].token for base in (main, off) if base in self.generic_models)
        return ()

    def idle_prop_coverage(self, recorded_loadouts: Iterable[tuple[str, tuple[int, ...]]]) -> dict:
        """Count predicted classes with at least one distinct exact recorded input.

        Pass (form ID, ordered base slots) pairs from rows with known loadouts.
        A recorded input carries no visual verdict or credit for other loadouts.
        """
        known = set(recorded_loadouts)
        recorded_by_class = Counter()
        for form_id, bases in known:
            if form_id not in self.form_by_id:
                raise ValueError(f"Unknown loadout form {form_id!r}")
            hands, *other_slots = self._axes(form_id)
            if (len(bases) != len(SLOT_TOKENS) or bases[:2] not in hands
                    or any(base not in allowed for base, allowed in zip(bases[2:], other_slots))):
                raise ValueError(f"Invalid base loadout for {form_id}: {bases}")
            recorded_by_class[form_id, self.idle_prop_key(form_id, bases[MAIN], bases[OFF])] += 1

        summary = self.summary()
        forms = [
            {"form_id": form["id"], "loadout_count": form["loadout_count"], "idle_prop_classes": [
                {**group, "recorded_loadout_count": recorded_by_class[form["id"], group["key"]]}
                for group in form["idle_prop_classes"]
            ]}
            for form in summary["forms"]
        ]
        class_count = sum(len(form["idle_prop_classes"]) for form in forms)
        return {
            "ordered_base_loadouts_by_fighter": summary["total_by_fighter"],
            "ordered_base_loadouts_by_form": summary["total_by_form"],
            "recorded_form_loadouts": len(known),
            "forms_with_recorded_loadout": len({form_id for form_id, _ in known}),
            "predicted_idle_prop_classes_by_form": class_count,
            "predicted_classes_with_recorded_input": len(recorded_by_class),
            "predicted_classes_without_recorded_input": class_count - len(recorded_by_class),
            "forms": forms,
        }

    def summary(self):
        fighters = [
            {"recruit_id": id_, "recruit_token": token, "name": self.names[id_],
             "loadout_count": self.loadout_count(id_), "slot_options": self.slot_options(id_),
             "joining_kit_base_ids": self.joining_kits.get(id_, ())}
            for token, id_ in self.recruits.items()
        ]
        forms = []
        for form in self.forms:
            hands, *others = self._axes(form.recruit_id)
            remainder = prod(map(len, others))
            counts = Counter(self.idle_prop_key(form.id, main, off) for main, off in hands)
            forms.append({
                **asdict(form), "loadout_count": len(hands) * remainder,
                "idle_prop_classes": [
                    {"key": key, "loadout_count": count * remainder}
                    for key, count in sorted(counts.items())
                ],
            })
        return {
            "schema_version": 1,
            "slot_tokens": SLOT_TOKENS,
            "fighter_count": len(fighters),
            "form_count": len(forms),
            "total_by_fighter": sum(fighter["loadout_count"] for fighter in fighters),
            "total_by_form": sum(form["loadout_count"] for form in forms),
            "bases": [asdict(base) for base in self.bases],
            "fighters": fighters,
            "forms": forms,
            "affix_wearer_restrictions": [asdict(rule) for rule in self.wearer_restrictions],
            "artifact_base_pairs": self.artifacts,
            "limits": [
                "Counts cover one recruited fighter and assume enough compatible owned copies.",
                "Two accessories of the same base require distinct copies. Both accessory positions count.",
                "An empty main hand shows Joining weapon. Joining kits may auto-equip, and can be removed.",
                "A two-handed main occupies Off hand. Slot tuples record it only once.",
                "These base counts exclude roll variants. Use copy-summary and copy-variants for the separate "
                "per-copy acquisition model. Wearer rules apply to a decoded copy.",
                "Idle keys describe directly selected held props with fixed native equipment and wardrobe. "
                "Actions, guard, casts, rolls, training overrides, close and distant views and in-motion fit remain open.",
                "The lead draws native gameplay equipment independently of Tesseract Gear. "
                "The counterpart selects Gear models on sword and spear poses. Idle shows the sheathed sword.",
                "Look and Accessory are separate wardrobe toggles. Their unlock and rendering coverage is separate "
                "from either Gear accessory position.",
                "Lead ages and names, counterpart ages and names, age-switched recruits and Navi looks repeat the "
                "same mechanical space under distinct forms. Transient motion states and story/shop versions are separate.",
                "No visual or gameplay passes are implied.",
            ],
            "lead_outfit_tokens": self.outfit_tokens,
        }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=DEFAULT_ROOT, help="checkout to read")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("summary", help="emit catalog, form counts, and wearer restrictions as JSON")
    enumeration = commands.add_parser("enumerate", help="emit one fighter or form as JSON Lines")
    enumeration.add_argument("selector", help="native recruit token, numeric recruit ID or form ID")
    enumeration.add_argument("--start", type=int, default=0, help="zero-based loadout index")
    size = enumeration.add_mutually_exclusive_group()
    size.add_argument("--limit", type=int, default=20, help="maximum number of rows (default 20)")
    size.add_argument("--all", action="store_true", help="stream all remaining rows")
    copy_summary = commands.add_parser("copy-summary", help="count acquisition candidates and factorized loadouts")
    copy_variants = commands.add_parser("copy-variants", help="emit distinct acquired copy candidates as JSON Lines")
    for command in (copy_summary, copy_variants):
        command.add_argument("--base", help="native base token, numeric ID or displayed base name")
        command.add_argument("--fighter", help="only payloads this fighter or form can equip")
        command.add_argument("--rules", type=int, help="campaign rules version (default current new run)")
        command.add_argument("--source", choices=("ordinary", "named", "miniboss", "boss", "quest", "vendor",
                                                  "recruit", "inherited", "finale"))
    copy_variants.add_argument("--cold", action="store_true", help="group by copies after save decode")
    copy_variants.add_argument("--limit", type=int, help="emit at most this many rows")
    args = parser.parse_args()
    try:
        audit = LoadoutAudit.from_source(args.root)
        if args.command == "summary":
            print(json.dumps(audit.summary(), indent=2))
            return
        if args.command in {"copy-summary", "copy-variants"}:
            filters = {"base": audit.base_id(args.base) if args.base else None, "source": args.source,
                       "rules": args.rules, "fighter": audit.recruit_id(args.fighter) if args.fighter else None}
            if args.command == "copy-summary":
                print(json.dumps(audit.acquisition.summary(**filters), indent=2))
                return
            if args.limit is not None and args.limit < 0:
                raise ValueError("Copy limit must be nonnegative")
            versions = audit.acquisition.variant_routes(**filters, cold=args.cold)
            for index, (copy, routes) in enumerate(versions.items()):
                if args.limit is not None and index >= args.limit:
                    break
                row = {"rules": audit.acquisition.current_rules if args.rules is None else args.rules,
                       "copy": asdict(copy), "display": audit.copy_rules.display_fields(copy),
                       "routes": [asdict(route) for route in routes]}
                if not args.cold:
                    cold = audit.copy_rules.decode(copy)
                    row["decode_status"] = "same" if cold == copy else "normalized" if cold else "discarded"
                    if cold is not None and cold != copy:
                        row["decoded_copy"] = asdict(cold)
                print(json.dumps(row, separators=(",", ":")))
            return
        id_ = audit.recruit_id(args.selector)
        form_id = args.selector if args.selector in audit.form_by_id else None
        rows = audit.iter_loadouts(id_, args.start, None if args.all else args.limit)
        for index, slots in enumerate(rows, args.start):
            row = {"index": index, "recruit_id": id_, "slots": slots,
                   "off_hand_occupied_by_main": audit.bases[slots[MAIN]].two_handed}
            if form_id is not None:
                row["form_id"] = form_id
                row["idle_prop_key"] = audit.idle_prop_key(form_id, slots[MAIN], slots[OFF])
            print(json.dumps(row, separators=(",", ":")))
    except BrokenPipeError:
        return
    except (ValueError, KeyError, OSError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
