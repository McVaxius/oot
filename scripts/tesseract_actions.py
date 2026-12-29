"""Inventory Tesseract's production actions with Python's standard library.

Run python -B scripts/tesseract_actions.py or import build_action_map().
Form records inherit their fighter's actions and replace names by action key.
Keys in SOURCES resolve the prefixes used in source references.
Use iter_field_cases(map, profile) for baseline or endgame action/form joins.
"""

import argparse
import json
from pathlib import Path
import re


REPO_ROOT = Path(__file__).resolve().parents[1]
TESSERACT = "soh/soh/Enhancements/Tesseract"
SOURCES = {
    "enums": "soh/include/z64save.h",
    "progression": f"{TESSERACT}/Progression.cpp",
    "gear": f"{TESSERACT}/Gear.cpp",
    "companions": f"{TESSERACT}/Companions.cpp",
    "campaign": f"{TESSERACT}/Campaign.cpp",
    "menu": f"{TESSERACT}/PartyMenu.cpp",
    "hero": f"{TESSERACT}/HeroCombat.cpp",
    "story": f"{TESSERACT}/Story.cpp",
    "saria": f"{TESSERACT}/Saria.cpp",
    "darunia": f"{TESSERACT}/Darunia.cpp",
    "player": "soh/src/overlays/actors/ovl_player_actor/z_player.c",
    "arrow": "soh/src/overlays/actors/ovl_En_Arrow/z_en_arrow.c",
    "anubis": "soh/src/overlays/actors/ovl_En_Anubice/z_en_anubice.c",
    "collision": "soh/src/code/z_collision_check.c",
}
TECHNIQUES = ("BASIC", "SIGNATURE", "L10", "L25", "L40", "L55", "L70", "PERSONAL", "MASTERY", "L100")
ORDERS = ("RED_POTION", "REVIVE", "BURST_ANY", "BURST_NAMED", "BURST_BOSS")


def _match(pattern, source, label):
    match = re.search(pattern, source, re.S)
    if match is None:
        raise ValueError(f"Missing production definition for {label}")
    return match.group(1)


def _enum(source, name, prefix):
    pattern = r"typedef enum\s*\{([^{}]*)\}\s*" + name + r"\s*;"
    values = {}
    index = 0
    for entry in _match(pattern, source, name).split(","):
        symbol, _, alias = entry.strip().partition(" = ")
        if not re.fullmatch(r"TESS_\w+", symbol):
            raise ValueError(f"Unexpected {name} entry {entry.strip()!r}")
        if alias:
            index = values[alias]
        values[symbol] = index
        index += 1
    return {symbol.removeprefix(prefix): value for symbol, value in values.items()}


def _initializer(source, name):
    pattern = rf"\b{re.escape(name)}\s*(?:\[[^\]]*\])+\s*=\s*\{{(.*?)\}}\s*;"
    return _match(pattern, source, name)


def _strings(source):
    return [json.loads(literal) for literal in re.findall(r'"(?:[^"\\]|\\.)*"', source)]


def _function(source, name):
    signature = rf'(?m)^(?:extern "C" )?(?:[\w:*&]+[ \t]+)+{name}\([^;{{}}]*\)'
    return _match(signature + r"\s*\{(.*?)\n\}", source, name)


def _returns(source, predicate):
    pattern = rf'if\s*\(\s*{predicate}\s*\)\s*return\s+"((?:[^"\\]|\\.)*)"\s*;'
    return {key: json.loads(f'"{value}"') for key, value in re.findall(pattern, source)}


def _require(condition, label):
    if not condition:
        raise ValueError(f"Unexpected production layout for {label}")


def _technique_tables(progression, roles, recruits):
    move_table = _initializer(progression, "moves")
    core = [_strings(row) for row in re.findall(r"\{([^{}]*)\}", move_table)]
    core_bursts = _strings(_initializer(progression, "bursts"))
    expansion_bursts = _strings(_initializer(progression, "expansionBursts"))
    signatures = _strings(_initializer(progression, "expansionSignatures"))
    boundary = recruits["MIDO"]
    _require(len(core) == len(core_bursts) == boundary, "core techniques and Bursts")
    _require(len(signatures) == len(expansion_bursts) == recruits["COUNT"] - boundary,
             "expansion signatures and Bursts")

    naming = _function(progression, "Tesseract_TechniqueName")
    expansion = _strings(_initializer(naming, "expansionMoves"))
    _require(all(len(row) == len(TECHNIQUES) for row in [*core, expansion]), "technique slot count")
    techniques = {name: dict(zip(TECHNIQUES, core[index] if index < boundary else expansion))
                  for name, index in recruits.items() if name != "COUNT"}
    action_predicate = r"action == TESS_ACTION_(\w+)"
    zelda = _returns(_match(r"Tesseract_ShowZeldaIdentity\(\)\)\s*\{([^{}]*)\}", naming, "Zelda names"),
                     action_predicate)
    _require(set(zelda) == {"BASIC", "L10", "L25", "L100"}, "Zelda name overrides")

    support = dict(re.findall(r"case TESS_RECRUIT_(\w+): return (\w+)\[slot\];", naming))
    _require(set(support) == {name for name, role in roles.items() if role == "Support"} - {"MALON"},
             "expansion support name overrides")
    for name, table in support.items():
        names = _strings(_initializer(naming, table))
        _require(len(names) == len(TECHNIQUES[2:]), f"{name} support techniques")
        techniques[name].update(zip(TECHNIQUES[2:], names))

    for name, index in recruits.items():
        if boundary <= index < recruits["COUNT"]:
            techniques[name]["SIGNATURE"] = signatures[index - boundary]
    guard = _returns(_match(r"role == TESS_TRIAL_BLOCK\)\s*\{([^{}]*)\}", naming, "guard names"), action_predicate)
    _require(set(guard) == {"PERSONAL", "MASTERY"}, "expansion guard name overrides")
    for name, role in roles.items():
        if role == "Guard":
            techniques[name].update(guard)
    for name, slots in (("MALON", {"L10", "L25", "L55", "PERSONAL", "MASTERY", "L100"}),
                        ("DAMPE", {"L10", "L25"})):
        body = _match(rf"id == TESS_RECRUIT_{name}\)\s*\{{([^{{}}]*)\}}", naming, f"{name} names")
        overrides = _returns(body, action_predicate)
        _require(set(overrides) == slots, f"{name} name overrides")
        techniques[name].update(overrides)
    reveal = _match(r'if\s*\(action == TESS_ACTION_L40 &&\s*([^\n]+)\)\s*return "Reveal";', naming, "Reveal names")
    for name in re.findall(r"TESS_RECRUIT_(\w+)", reveal):
        techniques[name]["L40"] = "Reveal"
    return techniques, core_bursts + expansion_bursts, zelda


def _regular_action(name, slot, label, level):
    unlock = {"kind": "level", "level": level}
    if not label:
        return {"name": None, "availability": "unavailable", "unlock": None, "route": None}
    if slot in {"PERSONAL", "MASTERY"}:
        unlock = {"kind": "earned_trial", "flag": "upgrade" if slot == "PERSONAL" else "mastery",
                  "trial_level": level, "prior_personal_required": slot == "MASTERY" and name != "NONE"}
    return {"name": label, "availability": "conditional", "unlock": unlock,
            "route": "lead_native_combat" if name == "NONE" else "companion_technique"}


def _support_effects(companions, roles):
    field_aid = _function(companions, "FieldAid")
    effects = dict(re.findall(r"case TESS_RECRUIT_(\w+): return RecruitAidKind::(\w+);", field_aid))
    cucco = re.search(r"case TESS_RECRUIT_CUCCO_LADY: return burst \? RecruitAidKind::(\w+) : RecruitAidKind::(\w+);",
                      field_aid)
    _require(cucco is not None, "Cucco Lady aid routes")
    effects["CUCCO_LADY"] = cucco[2]
    _require(set(effects) == {name for name, role in roles.items() if role == "Support"}, "field support routes")
    return {name: effect.lower() for name, effect in effects.items()}, cucco[1]


# Each row names an observed code branch. Slots on the same row retain their own
# eligibility, parameters, effects and display names even when the dispatcher is shared.
CORE_FIELD_ROUTES = {
    "NONE": (
        ("BASIC", "attack", "native_sword", "player:func_80837948"),
        ("SIGNATURE", "label", "native_sword_and_guard", "progression:Tesseract_TechniqueName", "hero:Tesseract_HeroGuarded"),
        ("L10 L40", "modifier", "native_timed_sword", "hero:Tesseract_HeroShieldCounterReady", "hero:Tesseract_HeroEvaded"),
        ("L25 L55", "modifier", "native_opening_sword", "hero:Tesseract_HeroCollisionDamage"),
        ("L70", "modifier", "native_aim_correction", "hero:Tesseract_HeroAimArrow", "arrow:EnArrow_Shoot"),
        ("MASTERY", "modifier", "native_guard_recovery", "hero:Tesseract_HeroGuarded", "player:Tesseract_HeroGuarded call site"),
        ("L100", "modifier", "native_second_shield_contact", "hero:Tesseract_HeroShieldHit"),
        ("BURST", "attack", "native_powered_spin", "menu:Tesseract_CommitHeroSweep", "player:func_80837948"),
        ("native_red_potion", "support", "native_bottle", "player:PLAYER_IA_BOTTLE_POTION_RED"),
    ),
    "RAURU": (
        ("BASIC SIGNATURE PERSONAL MASTERY", "attack", "companion_projectile", "companions:Fire", "companions:IsRadiantShot"),
        ("L10 L40", "defense", "rauru_spell_ward", "companions:SelectRauruWard", "companions:Fire"),
        ("L25 L70", "control", "rauru_dispel_projectile", "companions:IsDispelShot", "companions:Tesseract_FieldBreaksGuard", "collision:Tesseract_FieldBreaksGuard call site"),
        ("L55", "attack", "rauru_dispel_followup", "companions:CanFollowDispel", "companions:Fire"),
        ("L100", "control", "rauru_dispel_circle", "companions:Fire"),
        ("BURST", "attack", "rauru_daybreak_area", "companions:StartFieldBurst", "companions:Fire"),
    ),
    "SARIA": (
        ("BASIC SIGNATURE L10 L25 L40 L55 L70 PERSONAL MASTERY L100 BURST", "attack", "saria_arrow_volley",
         "saria:Tesseract_SelectPartyTarget", "saria:FireVolley", "saria:Shoot", "saria:Tesseract_PilotHitDamage"),
    ),
    "DARUNIA": (
        ("BASIC L40 L55 L70", "attack", "darunia_hammer_contact", "darunia:StartSwing", "darunia:Tesseract_DaruniaHitDamage"),
        ("SIGNATURE PERSONAL MASTERY L100 BURST", "attack", "darunia_hammer_wave", "darunia:Swing", "darunia:StepWave"),
        ("L10", "attack", "darunia_ground_arc", "darunia:Swing"),
        ("L25", "defense", "darunia_brace", "darunia:Update", "darunia:Tesseract_DaruniaTechniqueMatches"),
    ),
    "RUTO": (
        ("BASIC SIGNATURE L25 L40 PERSONAL MASTERY", "attack", "ruto_tether_projectile", "companions:Fire", "companions:ResolveHit"),
        ("L10", "support", "ruto_rescue_pull", "companions:Fire"),
        ("BURST", "attack", "ruto_tether_area", "companions:Fire", "companions:ResolveHit"),
        ("L55", "defense", "ruto_water_ward", "companions:IsWardTechnique", "companions:Fire"),
        ("L70", "attack", "ruto_water_projectile", "companions:RutoWaterTarget", "companions:Fire"),
        ("L100", "attack", "ruto_current_sweep", "companions:RutoWaterTarget", "companions:Fire"),
    ),
    "IMPA": (
        ("BASIC SIGNATURE L10 L25 PERSONAL MASTERY", "attack", "impa_flank_or_melee", "companions:Fight", "companions:Fire"),
        ("L40", "utility", "impa_hover_pivot", "companions:ImpaTechniqueReady", "companions:Fire"),
        ("L55", "support", "impa_wounded_feint", "companions:WoundedFeintAlly", "companions:Smoke"),
        ("L70", "attack", "impa_thrust_counter", "companions:ImpaTechniqueReady", "companions:Fire"),
        ("L100", "attack", "impa_twin_intercept", "companions:ImpaIntercept", "companions:Fire"),
        ("BURST", "attack", "impa_shadow_pass", "companions:FindShadowPass", "companions:TickShadowPass"),
    ),
    "NABOORU": (
        ("BASIC", "attack", "nabooru_melee", "companions:Fire", "companions:ResolveHit"),
        ("SIGNATURE L10 L25 PERSONAL MASTERY", "attack_or_support", "nabooru_guard_or_sword", "companions:IsGuardTechnique", "companions:Fire", "companions:ResolveMirrorReturn"),
        ("BURST", "attack_or_support", "nabooru_mirror_burst", "companions:IsGuardTechnique", "companions:Fire"),
        ("L40", "attack_or_support", "nabooru_aimed_reflection", "companions:IncomingMirrorFire", "companions:ResolveMirrorReturn"),
        ("L100", "attack_or_support", "nabooru_converted_fire_strike", "companions:IncomingMirrorFire", "companions:ResolveMirrorReturn"),
        ("L55", "attack", "nabooru_riposte", "companions:ChoosesNabooruRiposte", "companions:Fire"),
        ("L70", "defense", "nabooru_shield_stance", "companions:SelectShieldStance", "companions:Fire"),
    ),
    "SHEIK": (
        ("BASIC", "attack", "sheik_base_projectile", "companions:Fire"),
        ("SIGNATURE PERSONAL MASTERY BURST", "attack_or_support", "sheik_smoke_or_projectile", "companions:Smoke", "companions:Fire"),
        ("L10", "attack", "sheik_feint_projectile", "companions:SheikTechniqueTarget", "companions:Fire"),
        ("L25 L55", "control", "sheik_caster_needle", "companions:SheikTechniqueTarget", "companions:ResolveHit", "anubis:sDamageTable"),
        ("L40", "attack", "sheik_feint_melee", "companions:SheikTechniqueTarget", "companions:Fire"),
        ("L70", "support", "sheik_smoke_screen", "companions:WoundedFeintAlly", "companions:Smoke"),
        ("L100", "attack", "sheik_two_projectiles", "companions:SecondNeedleTarget", "companions:Fight"),
    ),
    "BIGGORON": (
        ("BASIC SIGNATURE L40 PERSONAL MASTERY BURST", "attack", "biggoron_cleave", "companions:ForgeCleave", "companions:Fire"),
        ("L10", "defense", "biggoron_set_feet", "companions:IsGuardTechnique", "companions:Fire"),
        ("L25", "attack", "biggoron_guard_sweep", "companions:SelectGuardSweep", "companions:Fire"),
        ("L55 L70", "attack", "biggoron_reaction_cleave", "companions:BiggoronOrderTarget", "companions:Fire"),
        ("L100", "attack", "biggoron_quarry_overhead", "companions:BiggoronOrderTarget", "companions:Fire"),
    ),
    "NAVI": (
        ("BASIC SIGNATURE L25", "attack", "navi_mark_projectile", "companions:Fire", "companions:ResolveHit"),
        ("L10 L55 MASTERY", "utility", "navi_windup_warning", "companions:Choose", "companions:Fight", "story:Tesseract_NaviWarn"),
        ("L40", "utility", "navi_inspection", "companions:NaviInspection", "companions:Fight", "story:Tesseract_NaviWarn"),
        ("L70 L100", "defense", "navi_ally_ward", "companions:SelectNaviWard", "companions:Fire"),
        ("PERSONAL", "defense", "navi_personal_ward", "companions:IsWardTechnique", "companions:Fire"),
        ("BURST", "attack", "navi_area_flare", "companions:StartFieldBurst", "companions:Fire"),
    ),
    "COUNTERPART": (
        ("BASIC BURST", "attack", "counterpart_sword_contact", "companions:Fire", "companions:ResolveHit"),
        ("SIGNATURE L10 PERSONAL MASTERY", "attack_or_support", "counterpart_guard_or_sword", "companions:IsGuardTechnique", "companions:Fire"),
        ("L25 L55", "attack", "counterpart_guard_followup", "companions:CounterpartOpening", "companions:Fire"),
        ("L40", "attack", "counterpart_dodge_reply", "companions:Fight", "companions:Fire"),
        ("L70", "attack", "counterpart_focus_projectile", "companions:CounterpartOrderTarget", "companions:Fire"),
        ("L100", "control", "counterpart_two_shield_contacts", "companions:CounterpartOrderTarget", "companions:ResolveHit"),
    ),
}


FIELD_ACTION_NOTES = {
    "NONE": {
        "SIGNATURE": "A displayed technique label for native sword and guard. No Signature command or independent release.",
        "L10": "Ordinary sword hit on the recently guarded attacker adds the timing bonus.",
        "L25": "Ordinary sword hit uses Darunia's guard opening for one bonus damage.",
        "L40": "Ordinary sword hit on the recent dodge target adds the timing bonus.",
        "L55": "Adds a second opening bonus on the same ordinary sword hit as L25.",
        "L70": "Adds aim correction to the same native projectile release with a valid hostile lock.",
        "MASTERY": "Successful early guard changes native knockback and recoil playback.",
        "L100": "Two qualifying separate sword swings into the same Stalfos shield within 45 frames trigger native stun.",
    },
    "SARIA": {
        "BASIC": "Full Power can add pin. Personal can add a second arrow to a different eligible target.",
        "SIGNATURE": "Cover Shot shares the native arrow release. Personal can add a second eligible target outside trials.",
        "L25": "Same native arrow release and ordinary winding-up-target interrupt path.",
        "PERSONAL": "Up to two arrows against separate eligible targets.",
        "L100": "Up to three arrows against separate eligible targets.",
        "BURST": "Up to three arrows. Power is spent after a successful primary launch and the contact pin is distinct.",
    },
    "RAURU": {
        "L25": "The projectile needs a fresh Green Bubble magic guard. The guard consumes the accepted contact and opens a follow-up window.",
        "L70": "Uses the same guard-consuming contact as L25 and starts suppression instead of opening the follow-up window.",
    },
    "RUTO": {
        "L25": "Uses the tether projectile lane. A separate area submission belongs to Undertow.",
        "L70": "Requires a live prior tether on the accepted native body.",
        "L100": "Sweeps from an eligible tethered target and can hit the second tethered target.",
    },
    "BIGGORON": {"PERSONAL": "Cleave can arm a separately committed Forge follow-through after an eligible native opening."},
    "NAVI": {
        "BASIC": "A real projectile can mark on contact. Stock Navi uses the native fairy presentation.",
        "SIGNATURE": "Shares the marking projectile with Basic. Signature timing and recovery still apply.",
        "L25": "Projectile is restricted to an eligible active threat and revalidates before release and contact.",
        "L10": "Warning speech for qualifying Stalfos and Anubis windups. Requires the speech channel and Mana.",
        "L40": "Hostile weakness inspection uses speech and an inspection effect. It can fall through to a different order if speech is unavailable.",
        "L55": "Heavy warning speech is the Stalfos-specific variant.",
        "PERSONAL": "Installs the timed ward and enables the chosen procedural fairy look. It also lengthens later contact marks.",
        "MASTERY": "Uses the normal warning branch and advances the warning cue when Mastery is earned. No separate projectile is released.",
        "L100": "Uses the ally Aegis ward in the field. Fairy Flare owns the separate area attack.",
    },
    "COUNTERPART": {
        "L25": "One sword contact after a qualifying Stalfos guard break. Shares its eligibility and release mechanism with L55.",
        "L55": "Same post-guard-break sword lane as L25, with a different damage bonus.",
        "L70": "Requires the lead's actual hostile lock. This projectile branch has no child-only or adult-only check.",
        "L100": "Pursues a guarded Stalfos. Requires two real contacts with its native shield to stun it.",
    },
}


def _route(kind, branch, *sources):
    return {"kind": kind, "release_branch": branch, "sources": list(sources)}


def _expansion_routes(role, reach, actions):
    default = "recruit_melee" if reach < 100 else "recruit_projectile"
    routes = {slot: _route("attack", default, "companions:Choose", "companions:Fire") for slot in actions}
    shared = {"L10": "Usually needs a winding-up target and shortens the kit windup.",
              "L25": "Needs a target outside windup with guard down and adds damage on clean contact.",
              "L40": "Needs the lead's lock or an applicable concealed target and adds damage on clean locked contact.",
              "L55": "Extends the ordinary action reach.", "L70": "Shortens standard action recovery.",
              "PERSONAL": "Uses the recruit's signature timings with a damage bonus on clean contact.",
              "MASTERY": "Uses the recruit's signature timings with a damage bonus on clean contact.",
              "L100": "Uses the recruit's ordinary release family with finisher contact handling."}
    for slot, action in actions.items():
        effect = action.get("field_effect")
        if effect == "reveal_concealed_poe":
            routes[slot] = _route("attack_or_support", "recruit_reveal_or_attack", "companions:RecruitReveal", "companions:Fire")
        elif effect:
            if effect in {"lantern_diversion", "regroup_retreat"}:
                kind = "control" if effect == "lantern_diversion" else "support"
                routes[slot] = _route(kind, effect, "companions:Fire")
            elif effect == "cucco_swarm":
                routes[slot] = _route("control", "recruit_cucco_swarm", "companions:ReleaseFieldSupport", "companions:CuccoSwarmTarget")
            else:
                routes[slot] = _route("support", f"recruit_{effect}", "companions:FieldAid", "companions:ReleaseFieldSupport")
        elif role == "Guard" and slot in {"SIGNATURE", "PERSONAL", "MASTERY", "BURST"}:
            routes[slot] = _route("defense", "recruit_guard", "companions:IsGuardTechnique", "companions:Fire")
        elif slot in shared:
            routes[slot]["condition"] = shared[slot]
    return routes


def _attach_field_execution(fighter, recruit, kit_reach):
    actions = {**fighter["actions"], "BURST": fighter["burst"]}
    active = {key: value for key, value in actions.items() if value["availability"] != "unavailable"}
    if fighter["expansion_trial_role"]:
        routes = _expansion_routes(fighter["expansion_trial_role"], kit_reach[recruit], active)
    else:
        routes = {slot: _route(kind, branch, *sources)
                  for slots, kind, branch, *sources in CORE_FIELD_ROUTES[recruit] for slot in slots.split()}

    def replace(slots, kind, branch, *sources):
        for slot in slots.split():
            routes[slot] = _route(kind, branch, *sources)

    if recruit == "EPONA":
        replace("SIGNATURE PERSONAL MASTERY", "attack", "epona_hoof_contact", "companions:EponaHindKick", "companions:EponaKickContact")
    if recruit in {"DARUNIAS_SON", "ROLLING_GORON"}:
        replace("SIGNATURE PERSONAL MASTERY BURST", "attack", "goron_roll_then_contact", "companions:RecruitRoll", "companions:Fire")
    if recruit in {"DAMPE", "FADO", "POE_COLLECTOR"}:
        replace("SIGNATURE PERSONAL MASTERY L100 BURST", "attack_or_support", "recruit_reveal_or_attack",
                "companions:RecruitReveal", "companions:Fire")
    for slot, branch in (("RED_POTION", "ordered_red_potion"), ("REVIVE", "ordered_revive")):
        if slot in active:
            replace(slot, "support", branch, "companions:Choose", "companions:Fight")
    _require(routes.keys() == active.keys(), f"{recruit} field action coverage")
    for slot, action in actions.items():
        action["field_execution"] = routes.get(slot)
        if "field_gambit_action" in action:
            routes[slot]["dispatches_as"] = action["field_gambit_action"]
        if slot in FIELD_ACTION_NOTES.get(recruit, {}):
            routes[slot]["condition"] = FIELD_ACTION_NOTES[recruit][slot]
    if recruit in {"RUTO", "COUNTERPART"} or fighter["expansion_trial_role"]:
        routes["BASIC"]["alternates"] = [
            {**_route("attack", "scout_spear_thrust", "companions:BasicScoutSpear", "companions:Fire"),
             "when": "Eligible fighter with Scout Spear equipped under BasicPrefixRules or later, outside trials."},
        ]
    if recruit == "HYRULE_GUARD":
        routes["BASIC"]["alternates"].append(
            {**_route("attack", "guard_reply_spear_thrust", "companions:ResolveHit", "companions:Fire"),
             "when": "Recent recruit guard used against the same recorded threat."})


def _forms(fighters, zelda, hero_names, navi_looks):
    forms = []
    for fighter in fighters:
        key = fighter["key"]
        label = fighter["name"]
        states = [(key, label, None, {}, ["gear:FighterName"])]
        if key in {"lead", "counterpart"}:
            render = "player:Player_Draw" if key == "lead" else "story:Tesseract_DrawOppositeHeroCombat"
            leads = hero_names if key == "lead" else reversed(hero_names)
            states = [(f"{key}/{hero.lower()}/{age}", hero, age, {"campaign_lead": lead}, ["gear:FighterName", render])
                      for hero, lead in zip(hero_names, leads) for age in ("child", "adult")]
        elif key in {"ruto", "malon", "epona"}:
            child = "foal" if key == "epona" else "child"
            states = [(f"{key}/{child}", label, "child", {}, [f"companions:{label}Kit"]),
                      (f"{key}/adult", label, "adult", {}, [f"companions:{label}Kit"])]
        elif key == "sheik":
            states = [("sheik/sheik-adult", label, "adult", {}, ["companions:ZeldaKit"]),
                      ("sheik/zelda-child", "Zelda", "child", {}, ["companions:ZeldaKit"])]
        elif key == "navi":
            navi_source = ["companions:Tesseract_DrawNaviForm"]
            states = [("navi/native", label, None, {"personal_upgrade": False}, navi_source),
                      ("navi/compact", label, None, {"personal_upgrade": True, "navi_look": 0}, navi_source),
                      ("navi/humanoid", label, None, {"personal_upgrade": True, "navi_look": 1}, navi_source)]
        for form_id, display, age, when, source in states:
            form = {"id": form_id, "fighter_id": fighter["id"], "name": display, "age": age,
                    "when": when, "action_name_overrides": {}, "sources": source}
            if form_id == "sheik/zelda-child":
                form.update({"name_before_reveal": label, "action_name_overrides": zelda,
                             "action_name_override_when": "show_zelda_identity"})
                form["sources"] = [*source, "campaign:Tesseract_ShowZeldaIdentity", "progression:Tesseract_TechniqueName"]
            if key == "navi":
                form["look_name"] = navi_looks.get(form_id)
                if form_id == "navi/native":
                    form["unavailable_actions"] = ["PERSONAL", "MASTERY", "REVIVE"]
                    form["field_presentation"] = "native_fairy"
                else:
                    form["field_presentation"] = "procedural_cast_pose"
            if key == "lead":
                projectile = "slingshot_seed" if age == "child" else "bow_arrow"
                form["field_action_context"] = {"L70": {"native_projectile": projectile,
                    "sources": ["player:func_80834380", "player:func_8083442C", "arrow:EnArrow_Shoot"]}}
            if key == "counterpart":
                sword = "DMG_SLASH_KOKIRI" if age == "child" else "DMG_SLASH_MASTER"
                form["field_action_context"] = {"sword": {"damage_type": sword,
                                                            "sources": ["companions:Fire"]}}
            if form_id == "sheik/zelda-child":
                form["field_action_context"] = {"projectile": {"kit_damage_type": "DMG_ARROW_LIGHT",
                    "when": "Base kit projectile. Individual technique branches can override its damage type.",
                    "sources": ["companions:childZeldaKit", "companions:Fire"]}}
            forms.append(form)
    return forms


def _field_profile(form, actions, level, earned_trials):
    profile = {"form_available": True, "action_keys": [], "attack_keys": [], "conditional_attack_keys": [],
               "control_keys": [], "modifier_keys": [], "label_only_keys": [], "unknown_keys": [], "release_branches": []}
    if form["when"].get("personal_upgrade") and not earned_trials:
        profile["form_available"] = False
        return profile
    excluded = set(form.get("unavailable_actions", ()))
    branches = []
    for key, action in actions.items():
        if key in excluded or action["availability"] == "unavailable":
            continue
        unlock = action.get("unlock")
        if unlock and (unlock.get("level", 1) > level or (unlock["kind"] == "earned_trial" and not earned_trials)):
            continue
        route = action.get("field_execution")
        if not route:
            profile["unknown_keys"].append(key)
            continue
        kind = route["kind"]
        if kind == "label":
            profile["label_only_keys"].append(key)
            continue
        profile["action_keys"].append(key)
        if kind == "modifier":
            profile["modifier_keys"].append(key)
        elif kind == "attack":
            profile["attack_keys"].append(key)
        elif kind == "attack_or_support":
            profile["conditional_attack_keys"].append(key)
        elif kind == "control":
            profile["control_keys"].append(key)
        if kind != "modifier":
            branches.append(route["release_branch"])
    profile["release_branches"] = list(dict.fromkeys(branches))
    return profile


def _field_coverage(fighters, forms):
    by_id = {fighter["id"]: fighter for fighter in fighters}
    profiles = {"baseline": {"level": 1, "earned_trials": False}, "endgame": {"level": 100, "earned_trials": True}}
    for form in forms:
        fighter = by_id[form["fighter_id"]]
        actions = {**fighter["actions"], "BURST": fighter["burst"]}
        form["field_profiles"] = {key: _field_profile(form, actions, config["level"], config["earned_trials"])
                                  for key, config in profiles.items()}
        form["applicable_action_keys"] = form["field_profiles"]["endgame"]["action_keys"]
    return {"unit": "form and action key", "profiles": {
        key: {**config,
              "forms": sum(form["field_profiles"][key]["form_available"] for form in forms),
              "action_cases": sum(len(form["field_profiles"][key]["action_keys"]) for form in forms),
              "attack_cases": sum(len(form["field_profiles"][key]["attack_keys"]) for form in forms),
              "conditional_attack_cases": sum(len(form["field_profiles"][key]["conditional_attack_keys"]) for form in forms),
              "control_cases": sum(len(form["field_profiles"][key]["control_keys"]) for form in forms),
              "modifier_cases": sum(len(form["field_profiles"][key]["modifier_keys"]) for form in forms),
              "release_branch_cases": sum(len(form["field_profiles"][key]["release_branches"]) for form in forms),
              "label_only_cases": sum(len(form["field_profiles"][key]["label_only_keys"]) for form in forms),
              "unknown_cases": sum(len(form["field_profiles"][key]["unknown_keys"]) for form in forms)}
        for key, config in profiles.items()},
        "sources": ["campaign:Tesseract_DefaultCampaign", "progression:Tesseract_CanUseTechnique", "progression:Tesseract_StartTrial"],
        "scope": "Standard field dispatch for a recruited active fighter, with the applicable order or native input, gear, Power, target and context. Endgame grants the highest progression that preserves each form. Stock Navi can reach level 100 without Personal or Mastery. Procedural Navi looks require Personal and have no pre-trial baseline.",
        "counting": "Attack cases have a damage-capable primary route. Conditional attack cases share an action key with guard or support behavior. Control cases primarily change a hostile state. Modifiers are observable outcomes on existing releases or contacts. Label-only cases are excluded. Each named Burst counts once per form. These counts describe field dispatch. Exact visual motions, weapon and target variants, equipment procs, and trial-only dispatch remain open."}


def iter_field_cases(action_map, profile="endgame"):
    """Yield source-mapped action/form cases ready to join by form ID and action key."""
    if profile not in action_map["field_coverage"]["profiles"]:
        raise ValueError(f"Unknown field profile {profile!r}")
    fighters = {fighter["id"]: fighter for fighter in action_map["fighters"]}
    for form in action_map["forms"]:
        fighter = fighters[form["fighter_id"]]
        for key in form["field_profiles"][profile]["action_keys"]:
            action = fighter["burst"] if key == "BURST" else fighter["actions"][key]
            name_override = form["action_name_overrides"].get(key)
            yield {"form_id": form["id"], "fighter_id": fighter["id"], "action_key": key,
                   "name": action["name"], "name_override": name_override,
                   "name_override_when": form.get("action_name_override_when") if name_override else None,
                   "execution": action["field_execution"], "unlock": action.get("unlock")}


def build_action_map(repo_root=REPO_ROOT):
    """Read production source and return the action map as JSON-compatible data."""
    root = Path(repo_root)
    sources = {key: (root / SOURCES[key]).read_text(encoding="utf-8-sig")
               for key in ("enums", "progression", "gear", "companions", "campaign", "menu")}
    enums, progression, gear = (sources[key] for key in ("enums", "progression", "gear"))
    companions, campaign, menu = (sources[key] for key in ("companions", "campaign", "menu"))
    enums = re.sub(r"//[^\n]*", "", enums)
    recruits = _enum(enums, "TesseractRecruit", "TESS_RECRUIT_")
    action_ids = _enum(enums, "TesseractAction", "TESS_ACTION_")
    _require([action_ids[key] for key in TECHNIQUES + ORDERS] == list(range(len(TECHNIQUES + ORDERS)))
             and action_ids["COUNT"] == len(TECHNIQUES)
             and action_ids["TESS_ORDER_ACTION_COUNT"] == len(TECHNIQUES + ORDERS), "action enum")

    levels = {name: int(level) for name, level in re.findall(r"constexpr u8 (\w+TrialLevel) = (\d+);", progression)}
    level_tokens = _initializer(progression, "requiredLevels").split(",")
    _require(len(level_tokens) == len(TECHNIQUES), "technique level table")
    level_by_slot = {slot: int(token) if token.isdigit() else levels[token]
                     for slot, token in zip(TECHNIQUES, map(str.strip, level_tokens))}
    kit_entries = re.findall(r"\{\s*TESS_RECRUIT_(\w+),([^{}]+\{[^{}]*\}[^{}]*)\}", _initializer(companions, "kits"))
    roles = {}
    kit_reach = {}
    for name, entry in kit_entries:
        fields = entry.split("{", 1)[0].strip().removesuffix(",").split(",")
        _require(len(fields) == 10, f"{name} kit layout")
        kit_reach[name] = float(fields[6].strip().removesuffix("f"))
        if recruits[name] >= recruits["MIDO"]:
            role = re.search(r"RecruitRole::(\w+)", entry)
            roles[name] = role.group(1) if role else "Attack"
    _require(set(roles) == {name for name, index in recruits.items() if recruits["MIDO"] <= index < recruits["COUNT"]}
             and set(roles.values()) <= {"Attack", "Guard", "Support"}, "expansion trial roles")
    support_effects, cucco_burst = _support_effects(companions, roles)
    _require(all(token in _function(companions, "Fire") for token in
                 ("f.kit->range < 100", "LaunchShot", "ReleaseFieldSupport", "IsGuardTechnique(f)"))
             and "action = TESS_ACTION_SIGNATURE" in _function(companions, "Choose"), "shared field routes")

    techniques, bursts, zelda = _technique_tables(progression, roles, recruits)
    fighter_name = _function(gear, "FighterName")
    names = _strings(_initializer(fighter_name, "names"))
    _require(len(names) == recruits["COUNT"], "roster display names")
    hero_names = re.findall(r'\? "(Linkle)" : "(Link)"', fighter_name)
    _require(len(hero_names) == 1 and not names[0] and not names[recruits["COUNTERPART"]], "hero display names")
    hero_names = hero_names[0][::-1]

    labels = _returns(_function(menu, "ActionName"), r"action == TESS_ACTION_(\w+)")
    statuses = _strings(_function(menu, "ActionStatus"))
    _require(set(labels) == {"RED_POTION", "REVIVE"} and len(statuses) >= 3, "order labels")
    labels.update(zip(("BURST_BOSS", "BURST_NAMED", "BURST_ANY"), statuses[:3]))
    look_names = re.findall(r'"Look: ((?:Humanoid|Compact) fairy)"', menu)
    _require(len(look_names) == 2, "Navi form labels")

    providers = {key: set(re.findall(r"TESS_RECRUIT_(\w+)", _function(campaign, function)))
                 for key, function in (("RED_POTION", "CanUsePartyPotion"), ("REVIVE", "CanLearnRevive"))}
    _require(all(names and names <= recruits.keys() for names in providers.values()), "recovery order providers")
    revive_gate = _function(progression, "Tesseract_CanUseTechnique")
    _require(providers["REVIVE"] == {"RAURU", "NAVI"} and "f.level >= requiredLevels[TESS_ACTION_L10]" in revive_gate
             and "TESS_RECRUIT_NAVI && f.upgrade" in revive_gate, "revival unlocks")

    fighters = []
    for name, index in recruits.items():
        if name == "COUNT":
            continue
        actions = {slot: _regular_action(name, slot, techniques[name][slot], level_by_slot[slot]) for slot in TECHNIQUES}
        for slot in ORDERS[:2]:
            applies = name in providers[slot]
            actions[slot] = {"name": labels[slot], "availability": "conditional" if applies else "unavailable",
                             "unlock": None, "route": "companion_order" if applies else None}
        if name == "NONE":
            actions["native_red_potion"] = {"name": "Red Potion", "availability": "conditional", "unlock": None,
                                            "route": "lead_native_bottle"}
        if name in support_effects:
            support_slots = ("SIGNATURE", "PERSONAL", "MASTERY", "L100") if name == "MALON" else TECHNIQUES[1:]
            for slot in support_slots:
                actions[slot]["field_effect"] = support_effects[name]
        if name in {"MALON", "ZORA_SHOPKEEPER"}:
            for slot in ("L10", "L55"):
                actions[slot]["field_effect"] = "assigned_red_potion"
        if name == "MALON":
            actions["L25"]["field_effect"] = "regroup_retreat"
        if name == "DAMPE":
            actions["L25"]["field_effect"] = "lantern_diversion"
        if name in {"DAMPE", "FADO", "POE_COLLECTOR"}:
            actions["L40"]["field_effect"] = "reveal_concealed_poe"
        if 0 < index < recruits["MIDO"] and name not in {"SARIA", "DARUNIA", "NAVI"}:
            actions["MASTERY"]["field_gambit_action"] = "SIGNATURE"
        if name in providers["REVIVE"]:
            actions["REVIVE"]["unlock"] = ({"kind": "level", "level": level_by_slot["L10"]} if name == "RAURU"
                                            else actions["PERSONAL"]["unlock"].copy())

        burst = {"name": bursts[index], "availability": "conditional", "power": 100,
                 "route": "lead_native_spin" if name == "NONE" else "companion_burst",
                 "selector_slots": list(ORDERS[2:]) if index else []}
        if name in support_effects:
            burst["field_effect"] = f"cucco_{cucco_burst.lower()}" if name == "CUCCO_LADY" else support_effects[name]
        fighter = {"id": index, "symbol": f"TESS_RECRUIT_{name}",
                   "key": "lead" if not index else name.lower().replace("_", "-"),
                   "name": names[index] or ("Lead" if not index else "Opposite hero"),
                   "kind": "companion" if index else "lead", "expansion_trial_role": roles.get(name),
                   "actions": actions, "burst": burst}
        _attach_field_execution(fighter, name, kit_reach)
        fighters.append(fighter)

    slots = [{"id": action_ids[key], "key": key, "kind": "technique", "level": level_by_slot[key]} for key in TECHNIQUES]
    slots.extend({"id": action_ids[key], "key": key, "kind": "burst_selector" if key.startswith("BURST_") else "order",
                  "label": labels[key]} for key in ORDERS)
    forms = _forms(fighters, zelda, hero_names, dict(zip(("navi/humanoid", "navi/compact"), look_names)))
    coverage = _field_coverage(fighters, forms)
    return {"schema_version": 2, "basis": "production_source", "sources": dict(SOURCES), "action_slots": slots,
            "fighters": fighters, "forms": forms, "field_coverage": coverage,
            "conditional": _conditions(), "unknown": _unknowns()}


def _conditions():
    # These gates span multiple function bodies. The inventory preserves their distinction from name tables.
    return [
        {"id": "technique_runtime", "applies_to": "techniques",
         "condition": "Ownership and the listed progression gate are required. Field execution depends on the action's active fighter, equipment, target, readiness and combat state.",
         "sources": ["progression:Tesseract_CanUseTechnique", "companions:Choose", "hero:Tesseract_CanUseTechnique call sites"]},
        {"id": "earned_trials", "applies_to": ["PERSONAL", "MASTERY"],
         "condition": "Trial levels are entry prerequisites. Personal and Mastery unlock through their earned flags. The active, recovered fighter starts on clear Temple of Time nave ground. Lead trials require sword and shield. Saria Personal and Ruto or Sheik Mastery require the lead's sword. Expansion support trials require a wounded standing ally and Mana.",
         "sources": ["progression:Tesseract_CanUseTechnique", "progression:Tesseract_StartTrial"]},
        {"id": "show_zelda_identity", "applies_to": "sheik/zelda-child",
         "condition": "The child kit is age-selected. Zelda's displayed identity and four name overrides also require recruitment and the seen or greeting flag.",
         "sources": ["companions:ZeldaKit", "campaign:Tesseract_ShowZeldaIdentity", "gear:FighterName"]},
        {"id": "assigned_red_potion", "applies_to": ["RED_POTION", "field_effect:assigned_red_potion"],
         "condition": "Requires permission to use a carried red potion and a reachable injured standing ally. The explicit order uses the wounded condition and target while combat is nearby. Malon and Zora shopkeeper L10/L55 use the bottle through field support outside trials.",
         "sources": ["campaign:Tesseract_IsRedPotionOrder", "campaign:Tesseract_UseRedPotion", "companions:FieldAid", "companions:Choose"]},
        {"id": "native_bottle", "applies_to": "native_red_potion",
         "condition": "Both lead identities use the native equipped red potion bottle action.",
         "sources": ["player:PLAYER_IA_BOTTLE_POTION_RED"]},
        {"id": "expansion_support", "applies_to": "expansion support field effects",
         "condition": "Support requires its applicable ally or enemy state, reach and line of sight. Paid support can require Mana. Expansion support signatures in trials use the TrialHeal route. Cucco Swarm needs an eligible native stun target.",
         "sources": ["companions:FieldAid", "companions:PlanSupport", "companions:CuccoSwarmTarget"]},
        {"id": "revive", "applies_to": "REVIVE",
         "condition": "With combat nearby outside trials, the standing provider needs 3 Mana, a valid downed order and another active downed companion. Navi needs Personal and Rauru needs L10.",
         "sources": ["campaign:Tesseract_IsReviveOrder", "progression:Tesseract_ReviveAlly", "companions:Choose"]},
        {"id": "companion_burst", "applies_to": "companion_burst",
         "condition": "An active standing companion with 100 Power outside trials needs a valid target and usable execution context. Support Bursts can also require an eligible ally or a fighter-specific target. Selectors belong to the same named Burst.",
         "selector_conditions": {"BURST_ANY": "Eligible hostile", "BURST_NAMED": "Boss or non-ordinary creature affix", "BURST_BOSS": "Eligible boss"},
         "sources": ["progression:Tesseract_FullPower", "companions:Tesseract_BurstGambitMatches", "companions:CanStartFieldBurst", "saria:Tesseract_BurstGambitMatches call site", "darunia:Tesseract_CanDaruniaBurst", "menu:ActionStatus"]},
        {"id": "hero_sweep", "applies_to": "lead_native_spin",
         "condition": "Native sword spin with 100 Power and a valid, nearby locked hostile. The lead must be grounded and have clear line of sight.",
         "sources": ["menu:Tesseract_CommitHeroSweep", "player:Tesseract_CommitHeroSweep call site"]},
    ]


def _unknowns():
    return [
        {"id": "per_action_context", "applies_to": "all actions",
         "open": "Exact legal loadout, geometry, target state, status, age-specific execution and ordered versus automatic behavior for each runtime case."},
        {"id": "visual_execution", "applies_to": "all forms and actions",
         "open": "Windup, contact or effect, target reaction, recovery, grip and visual equivalence between cases. Names, selectors and inherited slots provide no visual evidence."},
        {"id": "motion_denominator", "applies_to": "field coverage counts",
         "open": "Shared source release families can diverge in windup, held prop, collider, contact, effect, recovery and rendering. Stock player item actions, gear-driven variants and trial-only branches need separate enumeration before declaring a distinct-motion denominator."},
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo-root", type=Path, default=REPO_ROOT, help="checkout containing the production Tesseract source")
    args = parser.parse_args()
    print(json.dumps(build_action_map(args.repo_root), indent=2))


if __name__ == "__main__":
    main()
