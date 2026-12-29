"""Read Tesseract's form and pose inventory from a Ship of Harkinian checkout.

Run with `python -B scripts/tesseract_forms.py`. `build_map()` returns the same
inventory as a Python dictionary. The map describes code paths and capture
candidates. Only an independent in-game observation can establish visual proof.
"""

import argparse
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
TESS = "soh/soh/Enhancements/Tesseract"
FILES = {
    "save": "soh/include/z64save.h",
    "companions": f"{TESS}/Companions.cpp",
    "names": f"{TESS}/Gear.cpp",
    "progression": f"{TESS}/Progression.cpp",
    "wardrobe": f"{TESS}/Wardrobe.cpp",
    "appearance": f"{TESS}/Appearance.c",
    "story": f"{TESS}/Story.cpp",
    "campaign": f"{TESS}/Campaign.cpp",
    "darunia": f"{TESS}/Darunia.cpp",
    "saria": f"{TESS}/Saria.cpp",
    "player_draw": "soh/src/code/z_player_lib.c",
    "player": "soh/src/overlays/actors/ovl_player_actor/z_player.c",
}
RECRUIT = "TESS_RECRUIT_"
AGES = ("child", "adult")
MODEL_FIELDS = ("skeleton", "idle", "walk", "strike", "eye", "face")
CORE_TRAVEL = ("turn", "stop", "follow", "regroup", "catch-up")


def block(text, anchor, end="};"):
    start = text.index(anchor) + len(anchor)
    return text[start:text.index(end, start)]


def strings(text):
    return [json.loads(value) for value in re.findall(r'"(?:[^"\\]|\\.)*"', text)]


def slug(name):
    return name.lower().replace("_", "-")


def require(text, *tokens):
    for token in tokens:
        if token not in text:
            raise ValueError(f"Missing expected source path or symbol: {token}")


def read_kit_table(source):
    body = block(source, "constexpr Kit kits[] = {", "\n};")
    rows = re.finditer(r"\{\s*TESS_RECRUIT_(\w+)\s*,([^{}]+)\{[^{}]+\}([^{}]*)\}", body)
    kits = {}
    for row in rows:
        key, fields, tail = row.groups()
        data = [value.strip() for value in fields.rstrip().rstrip(",").split(",")]
        if len(data) != 10 or key in kits:
            raise ValueError(f"Unrecognized or duplicate kit: {key}")
        kit = dict(zip(MODEL_FIELDS, (None if value == "nullptr" else value for value in data)))
        for field, prefix, default in (("role", "RecruitRole", "Attack"), ("rig", "RecruitRig", "Flex")):
            match = re.search(rf"{prefix}::(\w+)", tail)
            kit[field] = match[1] if match else default
        kits[key] = kit
    return kits


def age_kit(source, key, base, start, end):
    body = block(source, start, end)
    data = base.copy()
    for line in body.splitlines():
        assignment = re.search(r"((?:\w+\.\w+\s*=\s*)+)(\w+);", line)
        if assignment:
            for field in re.findall(r"\.(\w+)\s*=", assignment[1]):
                if field in MODEL_FIELDS:
                    data[field] = assignment[2]
    if data["skeleton"] == base["skeleton"]:
        raise ValueError(f"Could not resolve age-specific kit for {key}")
    return data


def wardrobe_data(source, save):
    family_order = re.findall(r"\w+", block(source, "enum Family : u8 {"))
    families = re.findall(r"\w+", block(source, "constexpr Family families[] = {"))
    style_rows = re.finditer(r'\{\s*("[^"]+"),\s*("[^"]+").*?\},\s*(\d+)\s*\}',
                             block(source, "constexpr OutfitFamily styles[] = {"))
    styles = {family: {"look": json.loads(row[1]), "accessory": json.loads(row[2]), "cost": int(row[3])}
              for family, row in zip(family_order, style_rows)}
    if len(styles) != len(family_order):
        raise ValueError("The wardrobe style table changed")
    fitted = {key: int(limb) for key, limb in re.findall(
        r"\{\s*TESS_RECRUIT_(\w+),\s*(\d+)\s*,", block(source, "constexpr FittedWardrobe fittedWardrobes[] = {"))}
    outfit_tokens = re.findall(r"TESS_OUTFIT_\w+", block(save, "TESS_LEAD_COUNT } TesseractLead;", "} TesseractOutfit;"))
    outfit_tokens.remove("TESS_OUTFIT_COUNT")
    outfit_rows = list(re.finditer(r'\{\s*("[^"]+"),\s*("[^"]*"),\s*(\d+)\s*\}',
                                  block(source, "constexpr LeadOutfit leadOutfits[] = {")))
    if len(outfit_rows) != len(outfit_tokens):
        raise ValueError("The lead outfit table changed")
    outfits = [{"token": token, "name": json.loads(row[1]), "requirement": json.loads(row[2]), "cost": int(row[3])}
               for token, row in zip(outfit_tokens, outfit_rows)]
    return families, styles, fitted, outfits


def action_data(source, count, first_expansion):
    moves = [strings(row) for row in re.findall(r"\{([^{}]+)\}", block(source, "constexpr const char* moves[][TESS_ACTION_COUNT] = {"))]
    bursts = strings(block(source, "constexpr const char* bursts[] = {"))
    expansion_bursts = strings(block(source, "constexpr const char* expansionBursts[] = {"))
    expansion_moves = strings(block(source, "constexpr const char* expansionSignatures[] = {"))
    if (len(moves) != first_expansion or len(bursts) != first_expansion or
            len(expansion_bursts) != count - first_expansion or len(expansion_moves) != len(expansion_bursts)):
        raise ValueError("The technique tables no longer match the roster")
    return moves, bursts + expansion_bursts, expansion_moves


# Overrides describe paths where the declared clip alone does not describe travel.
# Each group is checked against the implementing source before the map is emitted.
TRAVEL = {
    "RAURU": ("robe weight shift", "PoseSageAndBladeTravel"),
    "IMPA": ("grounded stride and evade lift", "PoseSageAndBladeTravel / TravelLimb"),
    "NABOORU": ("grounded stride over native walk", "PoseSageAndBladeTravel"),
    "SHEIK": ("grounded stride over native walk", "PoseSageAndBladeTravel"),
    "FADO": ("grounded Kokiri stride", "PoseZoraKokiriFamily"),
    "KNOW_IT_ALL_BROTHER": ("grounded Kokiri stride", "PoseZoraKokiriFamily"),
    "SKULLTULA_FAMILY": ("grounded Kokiri stride over child rig", "PoseZoraKokiriFamily"),
    "MALON": ("age-specific skirt and grounded stride", "PoseMalonStride / PoseMalonLimb"),
    "INGO": ("procedural leg stride over stock stance", "PoseRanchAndGerudoLimb"),
    "ZORA_DIVING_INSTRUCTOR": ("grounded Zora stride", "PoseZoraKokiriFamily"),
    "ZORA_SHOPKEEPER": ("grounded Zora stride", "PoseZoraKokiriFamily"),
    "ZORA_COURIER": ("grounded Zora stride", "PoseZoraKokiriFamily"),
    "KING_ZORA": ("planted long steps and cloak motion", "PoseKingZora"),
    "CUCCO_LADY": ("grounded stride over native stance", "PoseTownRecruits"),
    "GURU_GURU": ("grounded stride with instrument", "PoseTownRecruits"),
    "CARPENTER_BOSS": ("planted step fit over carpenter clips", "PoseCarpenter"),
    "RESCUED_CARPENTER": ("planted step fit over carpenter clips", "PoseCarpenter"),
    "POE_COLLECTOR": ("procedural steps under the stock robe", "PosePoeCollector"),
    "ARCHERY_ATTENDANT": ("procedural stride carrying the bow", "PoseRanchAndGerudoLimb"),
    "TRAINING_GROUND_ATTENDANT": ("procedural stride carrying the blade", "PoseRanchAndGerudoLimb"),
    "BUSINESS_SCRUB": ("grounded hop using burrow exit frames", "PoseTownRecruits"),
    "PIERRE": ("hopping on planted stake", "PoseTownRecruits"),
    "KAEPORA_GAEBORA": ("glide, flapping flight and exit to glide", "SamplePose / PoseRecruitStrikeGesture"),
    "WANDERING_POE": ("floating idle kept through travel and stop", "Animate / Formation"),
}
BORROWED_LEGS = {"GRANNY", "FISHING_POND_OWNER", "LAKESIDE_SCIENTIST", "HAPPY_MASK_SALESMAN"}
GORONS = {"BIGGORON", "DARUNIAS_SON", "ROLLING_GORON", "MEDIGORON"}
GESTURES = {
    "RAURU": ("light cast", "ward", "dispel"),
    "RUTO": ("native arms-up water cast", "hold and lower arms", "Scout Spear thrust", "water guard"),
    "IMPA": ("throw", "fitted short-blade thrust", "hover evade and flank"),
    "NABOORU": ("fitted scimitar strike", "mirror guard", "reflection", "riposte"),
    "SHEIK": ("needle aim and throw", "smoke feint", "fitted L40 blade strike"),
    "BIGGORON": ("fitted greatblade sweep", "planted brace", "forge cleave"),
    "MIDO": ("raise hand", "halt and intercept", "slam and recovery"),
    "MALON": ("crook or spear reach", "rally", "remedy"),
    "INGO": ("pitchfork or spear windup", "forward thrust"),
    "TALON": ("fitted swing", "brace"),
    "EPONA": ("whinny", "turn hindquarters, coil, spring and settle"),
    "KING_ZORA": ("stand and step", "extend arm", "royal guard"),
    "DAMPE": ("lantern raise and lower", "shovel windup, ground hit and lift"),
    "CUCCO_LADY": ("remedy release", "cucco swarm"),
    "GRANNY": ("seated-rig recovery arm fit", "herbal remedy"),
    "FISHING_POND_OWNER": ("pose-fitted arm windup and hook release",),
    "LAKESIDE_SCIENTIST": ("ward and mixture reach",),
    "GURU_GURU": ("instrument turn", "tempo release"),
    "POE_COLLECTOR": ("native stick swing", "spectral shot"),
    "HAPPY_MASK_SALESMAN": ("open hands and mask-feint release",),
    "RICHARD": ("sit", "run", "native bark and recovery"),
    "GERUDO_GUARD": ("glaive or spear thrust", "fitted guard stance"),
    "ARCHERY_ATTENDANT": ("nock", "draw", "arrow release and settle"),
    "TRAINING_GROUND_ATTENDANT": ("blade carry", "blade strike", "guard"),
    "SKULL_KID": ("flute idle", "needle windup, last-frame shot and reverse"),
    "BUSINESS_SCRUB": ("exposed nut spit",),
    "PIERRE": ("plant stake", "straw body windup and sweep"),
    "KAEPORA_GAEBORA": ("pitch forward and extend talons",),
    "WANDERING_POE": ("float with lantern", "lantern attack"),
    "STALFOS_CHALLENGER": ("middle guard", "down slash and native recovery"),
    "HYRULE_GUARD": ("diagonal spear brace", "forward spear thrust"),
}
LEAD_STATES = (
    "unarmed walk and run", "armed walk and run", "turn", "stop", "target strafe",
    "backstep", "side hop", "backflip", "roll", "jump and landing", "climb",
    "surface swim and dive", "carry and throw", "crouch and crawl",
)


def source_location(source, file, symbol):
    position = source.index(symbol)
    return {"file": file, "line": source.count("\n", 0, position) + 1, "symbol": symbol}


def routed_lod(mode, detail):
    return {"mode": mode, "detail": detail}


def companion_form(key, name, number, kit, wardrobe, actions, sources, *, expansion, variant=None, ages=AGES):
    c = sources["companions"]
    route = "DrawRecruit" if expansion else "Draw"
    states = []
    overlays = []
    if key in GORONS:
        motion = "grounded stance, full-tuck follow roll and uncurl"
        detail = "PoseGoron"
        condition = "Fast formation travel while outside attack, guard, recovery and rejoin."
        if key in {"DARUNIAS_SON", "ROLLING_GORON"}:
            condition += " Their signature and Burst can also roll."
        overlays.append({"id": "rolling-ball", "resource": "gGoronDL_00C140", "condition": condition,
                         "wardrobe": "rolled-shell attachment"})
        states.extend(("stride", "curl", "roll", "uncurl"))
    elif key in BORROWED_LEGS:
        motion, detail = "planted borrowed carpenter legs", "SampleSeatedLegs / DrawSeatedLegs"
        states.append("stride")
        overlays.append({"id": "carpenter-lower-body", "resource": "object_daiku_Skel_007958",
                         "condition": "Validated donor rig and animations; native upper-body identity is retained."})
    elif key == "RUTO":
        motion, detail = ("native child gait", "DrawChildRuto") if variant == "child" else (
            "procedural adult thighs and shins over idle", "TravelLimb")
        states.append("walk")
        if variant == "child":
            route = "DrawChildRuto"
            wardrobe["render"] = "child chest-relative attachment"
    elif key == "SHEIK" and variant == "zelda-child":
        motion, detail = "child skirt gait over standing clip", "ZeldaLimbPose"
        states.append("walk")
    elif key in TRAVEL:
        motion, detail = TRAVEL[key]
        if key == "KAEPORA_GAEBORA":
            states.extend(("glide", "flap", "flight", "talon approach"))
        elif key == "WANDERING_POE":
            states.append("hover")
        elif key in {"BUSINESS_SCRUB", "PIERRE"}:
            states.append("hop")
        else:
            states.append("stride")
    elif key == "EPONA":
        motion, detail = "age-specific horse trot", "EponaKit / SamplePose"
        states.append("trot")
    else:
        motion, detail = "authored travel clip with speed scaled by accepted floor movement", "SamplePose"
        states.append("run" if key in {"TALON", "RICHARD"} else "walk")

    for symbol in detail.split(" / "):
        require(c, symbol)
    poses = list(GESTURES.get(key, ("authored strike windup", "release", "recovery")))
    if key == "SHEIK" and variant == "zelda-child":
        poses = ["Light Arrow nock, draw and release", "Twin Arrows", "separate native child Zelda cast"]
        actions = {**actions, "identity_overrides": {"basic": "Light Arrow", "level_10": "Follow-up Arrow",
                                                     "level_25": "Prepared Light Arrow", "level_100": "Twin Arrows"}}
    if key == "RUTO" and variant == "child":
        poses = [*poses, "gRutoChildHoldArmsUpAnim", "gRutoChildBringHandsDownAnim"]
    if key == "EPONA":
        overlays.append({"id": "recruit-hind-kick", "resource": kit["strike"],
                         "condition": "Uses age-specific hind-leg joints. Player-mounted Epona is a separate stock route."})
    if key in {"FADO", "KNOW_IT_ALL_BROTHER", "SKULLTULA_FAMILY"}:
        heads = {"FADO": "gFaDL", "KNOW_IT_ALL_BROTHER": "gKm1DL", "SKULLTULA_FAMILY": "D_80B0A050"}
        overlays.append({"id": "native-identity-head", "resource": heads[key], "condition": "RecruitHead substitution."})
    if key == "CUCCO_LADY":
        overlays.append({"id": "cucco-swarm", "resource": "gCuccoSkel",
                         "condition": "Auxiliary birds on a Swarm release; the Cucco Lady retains her rig."})
    if key in {"ARCHERY_ATTENDANT", "TRAINING_GROUND_ATTENDANT"}:
        overlays.append({"id": "white-gerudo-hair", "resource": "gGerudoWhiteHairstyleBobDL" if key == "ARCHERY_ATTENDANT"
                         else "gGerudoWhiteHairstyleStraightFringeDL", "condition": "Draw equipment callback."})
    return {
        "id": slug(key) if variant is None else f"{slug(key)}/{variant}",
        "name": name, "kind": "recruit", "recruit_id": number, "recruit_token": RECRUIT + key,
        "campaign_ages": list(ages), "kit": kit, "draw": route,
        "movement": {"description": motion, "states": states + list(CORE_TRAVEL), "source": detail},
        "stances": {"idle": kit["idle"], "attack_clip": kit["strike"], "attack_and_recovery": poses},
        "actions": actions, "conditional_draws": overlays, "wardrobe": wardrobe,
        "lod": routed_lod("single_route", "Capture close and distant views of the same companion draw route."),
    }


def special_actor(key, number, wardrobe, actions, sources):
    if key == "SARIA":
        file, rig, idle, move = "saria", "gSariaSkel", "gSariaWaitArmsToSideAnim", "gSariaRunAnim"
        poses = ["bow ready", "aim while stopped or moving as the technique allows", "shoot", "release recovery"]
        motion, states, overlays = "native run clip and fitted upper-body bow pose", ["run", "turn", "stop", "follow", "regroup"], []
        wardrobe["render"] = "bow-facing companion wardrobe attachment"
    else:
        file, rig, idle, move = "darunia", "gDaruniaSkel", "gDaruniaIdleAnim", None
        poses = ["one-handed hammer ready", "Forge two-handed grip", "Kite Shield carry", "brace", "normal and quick swings",
                 "impact and heel settle"]
        motion = "floor-step driven stride, curl, native rolling mesh and uncurl"
        states = ["stride", "curl", "roll", "uncurl", "turn", "stop", "follow", "regroup", "catch-up"]
        overlays = [{"id": "rolling-ball", "resource": "gGoronDL_00C140", "wardrobe": "rolled-shell attachment",
                     "condition": "Sustained fast travel without target, swing, brace, stagger or trial."}]
    require(sources[file], rig, idle, "Tesseract_DrawWardrobe", *([move] if move else []))
    return {
        "id": slug(key), "name": key.title(), "kind": "recruit", "recruit_id": number, "recruit_token": RECRUIT + key,
        "campaign_ages": list(AGES), "kit": {"rig": "Flex", "skeleton": rig, "idle": idle, "walk": move,
                                             "strike": "gDaruniaHitLinkAnim" if key == "DARUNIA" else None},
        "draw": f"{file.title()}::Draw", "actions": actions,
        "movement": {"description": motion, "states": states, "source": FILES[file]},
        "stances": {"idle": idle, "attack_and_recovery": poses,
                    "pose_sources": ["SwingPose", "DrawPose"] if key == "DARUNIA" else ["SampleBowPose", "DrawBowPose"]},
        "lod": routed_lod("single_route", "Capture close and distant views of the same companion draw route."),
        "conditional_draws": overlays, "wardrobe": wardrobe,
    }


def navi_forms(number, wardrobe, actions, source):
    require(source, "Tesseract_DrawNaviForm", "TESS_ACTION_PERSONAL", "naviLook", "FairyPiece", "naviCastTicks")
    forms = []
    for name, label, condition in (
        ("native", "Navi", "Assigned native fairy; custom role draw requires active Navi and Personal technique."),
        ("compact", "Navi (Compact fairy)", "Active Navi with Personal unlocked and naviLook == 0."),
        ("humanoid", "Navi (Humanoid fairy)", "Active Navi with Personal unlocked and naviLook == 1."),
    ):
        native = name == "native"
        forms.append({
            "id": f"navi/{name}", "name": label, "kind": "recruit", "recruit_id": number, "recruit_token": RECRUIT + "NAVI",
            "campaign_ages": list(AGES), "condition": condition, "draw": "stock fairy" if native else "Tesseract_DrawNaviForm",
            "kit": {"rig": "native fairy path" if native else "procedural fairy mesh", "skeleton": None},
            "movement": {"description": "native fairy hover, orbit and flight", "states": ["hover", "follow", "orbit", "fade"],
                         "source": "The source fairy still supplies movement, light and targeting."},
            "stances": {"idle": "native hover" if native else "hover with wingbeat",
                        "attack_and_recovery": ["native fairy effects"] if native else ["cast gather", "cast release", "settle"]},
            "actions": actions, "wardrobe": {**wardrobe, "render": "native fairy attachment" if native else "wings and charm"},
            "lod": routed_lod("single_route", "Capture close and distant hover from the same route."),
        })
    return forms


def hero_forms(kind, number, outfit_rows, actions):
    lead = kind == "lead"
    forms = []
    for identity in ("Link", "Linkle"):
        for age in AGES:
            adult = age == "adult"
            movement = list(LEAD_STATES) if lead else ["walk", "run", "combat dodge", *CORE_TRAVEL]
            if adult and lead:
                movement.extend(("ride adult Epona", "Hover Boots glide", "Iron Boots underwater walk"))
            routes = routed_lod("native_near_far", "Near if projected Z < 160 or in a cutscene. Far otherwise when DisableLOD is off.") if lead else routed_lod(
                "forced_near", "SkelAnime_DrawFlexLod receives 0 and the held gear path explicitly uses Near assets. Distant camera is still a near-rig view.")
            alternate_draws = []
            if lead and identity == "Link":
                alternate_draws.append({"id": "classic", "condition": "Campaign disabled uses ordinary Link's stock actor path."})
            if identity == "Linkle":
                alternate_draws.append({"id": "forest-fitted-hands", "condition": "Forest identity selects open/closed and compatible held-grip resources through Tesseract_OverrideLinkleForestLimb."})
            if not lead:
                alternate_draws.append({"id": "story-visitor", "condition": "Tesseract_DrawOppositeHero invokes the same near renderer in the rest pose."})
            forms.append({
                "id": f"{kind}/{identity.lower()}/{age}", "name": identity, "kind": kind, "identity": identity,
                "recruit_id": number, "recruit_token": RECRUIT + ("NONE" if lead else "COUNTERPART"),
                "campaign_ages": [age], "lead_identity": identity if lead else ("Linkle" if identity == "Link" else "Link"),
                "kit": {"rig": "player LOD skeleton", "skeleton": "gLinkAdultSkel" if adult else "gLinkChildSkel"},
                "draw": "Player_Draw" if lead else "Tesseract_DrawOppositeHeroCombat",
                "movement": {"description": "stock player motion inherited by both lead identities" if lead else "formation walk and run with native player clips",
                             "states": movement,
                             "source": FILES["player"] if lead else "SamplePose / Formation"},
                "stances": {"idle": "gPlayerAnim_link_normal_wait", "age_sword": "Master Sword" if adult else "Kokiri Sword",
                            "age_shield": "Hylian Shield" if adult else "Deku Shield",
                            "ranged_pose": ("bow" if adult else "slingshot") if lead else "Focus Shot bow draw",
                            "attack_and_recovery": (["closed fists", "sword draw and stow", "sword slashes and thrust", "guard and shield counter",
                                                     "age-eligible ranged or held items"] if lead else
                                                    ["open-handed rest with sheathed sword", "held sword and guard", "Scout Spear thrust",
                                                     "Focus Shot draw and release", "Shield-break Combo follow-through", "potion or revive"])},
                "actions": actions, "lod": routes,
                "wardrobe": {"render": "player outfit" if lead else "Forest starter identity only", "outfits": outfit_rows if lead else outfit_rows[:1]},
                "conditional_draws": alternate_draws,
            })
    return forms


def build_map(repo=ROOT):
    """Return the source-derived inventory for the repository at `repo`."""
    sources = {key: (Path(repo) / name).read_text(encoding="utf-8-sig") for key, name in FILES.items()}
    save = sources["save"]
    tokens = re.findall(r"TESS_RECRUIT_([A-Z0-9_]+)", block(save, "TESS_STARTING_OUTFIT_COUNT =", "} TesseractRecruit;"))
    if tokens[0] != "NONE" or tokens.pop() != "COUNT" or len(tokens) != len(set(tokens)):
        raise ValueError("Unrecognized recruit IDs")
    names = strings(block(sources["names"], "const char* FighterName(u8 fighter) {\n    static constexpr const char* names[] = {"))
    families, styles, fitted, outfits = wardrobe_data(sources["wardrobe"], save)
    kits = read_kit_table(sources["companions"])
    if len(names) != len(tokens) or len(families) != len(tokens) or set(kits) != set(tokens) - {"NONE", "SARIA", "DARUNIA"}:
        raise ValueError("The roster, names, kits and wardrobe differ")
    first_expansion = tokens.index("MIDO")
    moves, bursts, signatures = action_data(sources["progression"], len(tokens), first_expansion)
    action_tokens = re.findall(r"TESS_ACTION_[A-Z0-9_]+", block(save, "TesseractTarget;", "TESS_ACTION_COUNT,"))
    if any(len(row) != len(action_tokens) for row in moves):
        raise ValueError("The technique names no longer match the action IDs")
    require(sources["player"], "projectedPos.z < 160.0f", "DisableLOD")
    require(sources["player_draw"], "Player_OverrideLimbDrawGameplayDefault", "Tesseract_OverrideLinkleForestLimb")
    require(sources["story"], "&draw, 0);", "TESS_OUTFIT_FOREST", "Tesseract_DrawOppositeHeroCombat")
    require(sources["appearance"], "TESS_OUTFIT_CRIMSON_MANTLE", "TESS_OUTFIT_MOONWEAVE", "Tesseract_OverrideLinkleForestLimb")
    require(sources["campaign"], "Tesseract_ShowZeldaIdentity", "TESS_ZELDA_SEEN", "TESS_ZELDA_GREETING")

    c = sources["companions"]
    variants = {
        "RUTO": (("child", "child", "Ruto", age_kit(c, "Ruto", kits["RUTO"], "const Kit* RutoKit(", "return &child;")),
                 ("adult", "adult", "Ruto", kits["RUTO"])),
        "MALON": (("child", "child", "Malon", age_kit(c, "Malon", kits["MALON"], "const Kit* MalonKit(", "return &child;")),
                  ("adult", "adult", "Malon", kits["MALON"])),
        "SHEIK": (("zelda-child", "child", "Zelda", age_kit(c, "Zelda", kits["SHEIK"], "constexpr Kit childZeldaKit", "}();")),
                  ("sheik-adult", "adult", "Sheik", kits["SHEIK"])),
        "EPONA": (("foal", "child", "Epona (foal)", kits["EPONA"]),
                  ("adult", "adult", "Epona", age_kit(c, "Epona", kits["EPONA"], "const Kit* EponaKit(", "return &adult;"))),
    }
    entries = []
    forms = []
    for number, key in enumerate(tokens):
        actions = {"burst": bursts[number]}
        if number < first_expansion:
            actions["source_names"] = dict(zip(action_tokens, moves[number]))
        else:
            actions["signature"] = signatures[number - first_expansion]
        wardrobe = {"family": slug(families[number]), **styles[families[number]], "render": "companion wardrobe attachment"}
        if key in fitted:
            wardrobe.update(render="fitted attachment", limb=fitted[key])
        if key == "NONE":
            group = hero_forms("lead", number, outfits, actions)
        elif key == "COUNTERPART":
            group = hero_forms("counterpart", number, outfits, actions)
        elif key in ("SARIA", "DARUNIA"):
            group = [special_actor(key, number, wardrobe, actions, sources)]
        elif key == "NAVI":
            group = navi_forms(number, wardrobe, actions, c)
        elif key in variants:
            group = [companion_form(key, name, number, kit, wardrobe.copy(), actions, sources,
                                    expansion=number >= first_expansion, variant=form, ages=(age,))
                     for form, age, name, kit in variants[key]]
        else:
            group = [companion_form(key, names[number], number, kits[key], wardrobe, actions, sources,
                                    expansion=number >= first_expansion)]
        if key == "SHEIK":
            group[0]["condition"] = "Uses Zelda model at child age. Roster name changes only after seen or greeted discovery."
        entries.append({"id": number, "token": RECRUIT + key, "name": names[number] or ("Lead" if not number else "Opposite hero"),
                        "form_ids": [form["id"] for form in group]})
        forms.extend(group)
    form_ids = {form["id"] for form in forms}
    if len(form_ids) != len(forms):
        raise ValueError("Duplicate form ID")
    anchors = {"save": "TESS_RECRUIT_NONE,", "names": "const char* FighterName(u8 fighter)",
               "progression": "constexpr const char* moves", "companions": "constexpr Kit kits[]",
               "wardrobe": "constexpr Family families[]", "appearance": "bool Tesseract_OverrideAppearanceLimb(",
               "story": 'extern "C" void Tesseract_DrawOppositeHeroCombat(', "campaign": "bool Tesseract_ShowZeldaIdentity(",
               "saria": "void SampleBowPose(", "darunia": "HammerPose SwingPose(", "player": "projectedPos.z < 160.0f",
               "player_draw": "s32 Player_OverrideLimbDrawGameplayDefault("}
    return {
        "schema_version": 1, "evidence": "source_map_only", "visual_credits": [],
        "counts": {"recruit_slots": len(tokens) - 1, "named_recruits": len(tokens) - 2,
                   "opposite_recruit_slots": 1, "lead_identities": 2,
                   "save_slots_including_lead_and_opposite": len(tokens), "forms": len(forms),
                   "conditions_nested_under_forms": sum(len(form.get("conditional_draws", [])) for form in forms)},
        "sources": {key: source_location(sources[key], FILES[key], symbol) for key, symbol in anchors.items()},
        "roster": entries, "forms": forms,
        "unresolved": [
            {"scope": "all forms", "item": "Visual pose, grip, shadow, foot contact, clipping, view coverage and timing require native observation."},
            {"scope": "lead gear and item states", "item": "Exact eligibility depends on age, stock item access, equipment, terrain and scene. The movement list is not a cross-product."},
            {"scope": "opposite hero", "item": "No independent far path or alternate outfit transition is exposed by this draw route."},
            {"scope": "Ruto", "item": "Water techniques and visuals are distinct from swim locomotion. A distinct recruit swim model or gait was not resolved."},
            {"scope": "Navi", "item": "Assigned fairy, native behavior, Personal unlock, rig toggle and technique effects can coexist. No distinct Great Fairy Ward mesh was resolved."},
            {"scope": "all recruits", "item": "Technique table names label gameplay actions. Some actions share an animation or produce effects only. Full technique/gear-to-pose eligibility requires its own audit."},
            {"scope": "recruit rigs", "item": "The map targets the stock assets and this port's own substitutions. Arbitrary alternate asset packs are outside the resolved hierarchy."},
        ],
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=ROOT, help="Ship of Harkinian checkout to read")
    parser.add_argument("--compact", action="store_true", help="Write compact JSON")
    args = parser.parse_args(argv)
    try:
        result = build_map(args.repo)
    except (OSError, ValueError, IndexError, KeyError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")
    print(json.dumps(result, indent=None if args.compact else 2, ensure_ascii=True))


if __name__ == "__main__":
    main()
