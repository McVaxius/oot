"""Inventory stock and Tesseract character appearance candidates.

Run with python -B scripts/tesseract_appearances.py OOT_O2R [--records].
Input is the local NTSC 1.2 O2R. Output is JSON Lines. Import catalog() for
the same data without printing. A placement or spawn site is catalog evidence
only. Runtime access, actor initialization, pose and rendering require review.
Ordinary ages describe the entrance layer. Cutscene placements leave age
unresolved, and entrance-trigger records report any authored age restriction.
Direct spawn calls and named campaign tables are indexed without executing
actor logic.
"""

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass, field
import json
from pathlib import Path
import re
from struct import calcsize, unpack_from
from zipfile import BadZipFile, ZipFile


ROOT = Path(__file__).resolve().parents[1]
TABLES = Path("soh/include/tables")
NATIVE = Path("soh/src")
TESSERACT = Path("soh/soh/Enhancements/Tesseract")
LAYERS = ("child-day", "child-night", "adult-day", "adult-night")
SCENE_HEADER = 64
DEBUG_SCENES = {
    "SCENE_TEST01", "SCENE_BESITU", "SCENE_DEPTH_TEST", "SCENE_SYOTES",
    "SCENE_SYOTES2", "SCENE_SUTARU", "SCENE_SASATEST", "SCENE_TESTROOM",
}
# This second courtyard is a broken Map Select entry. The retail archive has
# neither the scene nor its room. The two regular courtyard scenes are separate.
RETAIL_DEBUG_ONLY = {"SCENE_HAIRAL_NIWA2"}
SHOPKEEPERS = {
    "ACTOR_EN_OSSAN", "ACTOR_EN_DS", "ACTOR_EN_GB", "ACTOR_EN_JS",
    "ACTOR_EN_MS", "ACTOR_EN_DNS", "ACTOR_EN_TAKARA_MAN",
}
STORY_CONTROLLERS = {
    "ACTOR_FISHING", "ACTOR_EN_BOM_BOWL_MAN", "ACTOR_EN_ELF", "ACTOR_EN_HORSE", "ACTOR_EN_HORSE_NORMAL",
    "ACTOR_EN_HORSE_GANON", "ACTOR_EN_HORSE_ZELDA", "ACTOR_EN_HORSE_LINK_CHILD",
    "ACTOR_EN_KAKASI", "ACTOR_EN_KAKASI2", "ACTOR_EN_KAKASI3", "ACTOR_EN_SKJ",
}
FIXED_COMMAND_BYTES = {
    0x05: 4, 0x07: 3, 0x08: 5, 0x10: 3, 0x11: 4, 0x12: 2,
    0x14: 0, 0x15: 3, 0x16: 1, 0x19: 5,
}
ARRAY_COMMAND_BYTES = {0x0B: 2, 0x0C: 13, 0x0F: 22}


class ArchiveFormatError(ValueError):
    """A resource cannot be interpreted using the checked-in room format."""


class Reader:
    def __init__(self, data):
        self.data = data
        self.offset = SCENE_HEADER

    def take(self, count):
        start = self.offset
        end = start + count
        if end > len(self.data):
            raise ArchiveFormatError(f"truncated command at byte {start}")
        self.offset = end
        return self.data[start:end]

    def unpack(self, layout):
        return unpack_from(layout, self.take(calcsize(layout)))

    def u32(self):
        return self.unpack("<I")[0]

    def count(self):
        count = self.u32()
        if count > len(self.data) - self.offset:
            raise ArchiveFormatError(f"invalid array count at byte {self.offset - 4}")
        return count

    def string(self):
        return self.take(self.u32()).decode("ascii")


@dataclass
class Header:
    key: str
    actors: list = field(default_factory=list)
    transitions: list = field(default_factory=list)
    starts: list = field(default_factory=list)
    entrances: list = field(default_factory=list)
    exits: list = field(default_factory=list)
    rooms: list = field(default_factory=list)
    alternates: list = field(default_factory=list)
    cutscene: str = ""
    collision: str = ""


def skip_mesh(reader):
    _, kind = reader.unpack("<BB")
    if kind == 1:
        reader.take(1)
        reader.string()
        reader.string()
        for _ in range(reader.count()):
            reader.take(3)
            reader.string()
            reader.take(18)
        count = 1
    elif kind in (0, 2):
        count = reader.unpack("<B")[0]
    else:
        raise ArchiveFormatError(f"unknown mesh type {kind}")
    for _ in range(count):
        reader.take(9 if kind == 2 else 1)
        reader.string()
        reader.string()


def read_header(key, data):
    if len(data) < SCENE_HEADER + 4 or data[:12] != b"\0\0\0\0MORO\0\0\0\0":
        raise ArchiveFormatError("expected a little-endian OROM v0 resource")
    reader = Reader(data)
    result = Header(key)
    for _ in range(reader.count()):
        position = reader.offset
        cmd = reader.u32()
        if cmd in (0x00, 0x01):
            entries = result.starts if cmd == 0 else result.actors
            entries.extend(reader.unpack("<H6hH") for _ in range(reader.count()))
        elif cmd == 0x0E:
            result.transitions.extend(reader.unpack("<bBbBH4hH") for _ in range(reader.count()))
        elif cmd == 0x04:
            for _ in range(reader.count()):
                result.rooms.append(reader.string())
                reader.take(8)
        elif cmd == 0x06:
            result.entrances.extend(reader.unpack("<BB") for _ in range(reader.count()))
        elif cmd == 0x13:
            result.exits.extend(reader.unpack("<H")[0] for _ in range(reader.count()))
        elif cmd in (0x0D, 0x18):
            names = [reader.string() for _ in range(reader.count())]
            if cmd == 0x18:
                result.alternates = names
        elif cmd in (0x03, 0x17):
            name = reader.string()
            if cmd == 0x17:
                result.cutscene = name
            else:
                result.collision = name
        elif cmd == 0x0A:
            skip_mesh(reader)
        elif cmd == 0x02:
            reader.take(5)
        elif cmd in FIXED_COMMAND_BYTES:
            reader.take(FIXED_COMMAND_BYTES[cmd])
        elif cmd in ARRAY_COMMAND_BYTES:
            reader.take(reader.count() * ARRAY_COMMAND_BYTES[cmd])
        else:
            raise ArchiveFormatError(f"unknown scene command {cmd:#x} at byte {position}")
    if reader.offset != len(data):
        raise ArchiveFormatError(f"{len(data) - reader.offset} bytes after scene commands")
    return result


def source_text(root, path):
    return (root / path).read_text(encoding="utf-8", errors="replace")


def scene_entries(root):
    pattern = r"/\*\s*(0x[\da-fA-F]+)\s*\*/\s*DEFINE_SCENE\((\w+),\s*\w+,\s*(SCENE_\w+),"
    return [(int(index, 16), key, name) for index, key, name in
            re.findall(pattern, source_text(root, TABLES / "scene_table.h"))]


def entrances_by_layer(root):
    # Blank lines delimit base entrances and their additive scene-layer slots.
    pattern = re.compile(r"/\*\s*(0x[\da-fA-F]+)\s*\*/\s*DEFINE_ENTRANCE\((ENTR_\w+),\s*(SCENE_\w+),\s*(\d+),")
    lines = source_text(root, TABLES / "entrance_table.h")
    entries = defaultdict(list)
    for group in re.split(r"\n\s*\n", lines):
        rows = pattern.findall(group)
        if not rows:
            continue
        base = int(rows[0][0], 16)
        for index, _, scene, spawn in rows:
            layer = int(index, 16) - base
            entries[scene, layer].append((base, int(spawn)))
    return entries


def actor_entries(root):
    pattern = r"/\*\s*(0x[\da-fA-F]+)\s*\*/\s*DEFINE_ACTOR\w*\((?:\w+,\s*)?(ACTOR_\w+)[,)]"
    return {int(index, 16): name for index, name in
            re.findall(pattern, source_text(root, TABLES / "actor_table.h"))}


def load_scene_assets(archive):
    headers = {}
    cutscenes = []
    for key in archive.namelist():
        if not key.startswith(("scenes/shared/", "scenes/nonmq/")):
            continue
        with archive.open(key) as resource:
            prefix = resource.read(12)
            if prefix[4:8] == b"TVCO":
                cutscenes.append(key)
            if prefix[4:8] == b"MORO":
                if key in headers:
                    raise ArchiveFormatError(f"duplicate room resource {key}")
                try:
                    headers[key] = read_header(key, prefix + resource.read())
                except (ArchiveFormatError, UnicodeError) as error:
                    raise ArchiveFormatError(f"{key}: {error}") from error
    if not headers:
        raise ArchiveFormatError("no stock scene or room resources found")
    return headers, cutscenes


def select_header(headers, key, layer, missing):
    base = headers.get(key)
    if base is None:
        missing.add(("missing-header", key, layer))
        return None
    if not layer or not base.alternates:
        return base
    index = layer - 1
    alternate = base.alternates[index] if index < len(base.alternates) else ""
    # OTRScene falls back to the adult-day header when adult night is null.
    if not alternate and layer == 3 and len(base.alternates) >= 2:
        alternate = base.alternates[1]
    if not alternate:
        return base
    selected = headers.get(alternate)
    if selected is None:
        missing.add(("missing-header", alternate, layer))
    return selected


def layer_context(scene, layer, entrance_rows):
    if layer >= 4:
        return f"cutscene-{layer - 4:02x}", "unknown", "cutscene-age-and-trigger"
    if scene == "SCENE_HYRULE_FIELD" and layer < 2:
        return ("child-three-stones" if layer else "child-before-three-stones",
                "child", "three-spiritual-stones")
    if scene == "SCENE_KOKIRI_FOREST" and layer >= 2:
        return ("adult-after-forest-warp" if layer == 3 else "adult-before-forest-warp",
                "adult", "forest-temple-blue-warp")
    if not entrance_rows:
        return LAYERS[layer], "unknown", "no-matching-entrance-row"
    return LAYERS[layer], LAYERS[layer].split("-")[0], "ordinary-layer"


def appearance_kind(actor, category, layer):
    if actor is None or actor.startswith("ACTOR_UNSET"):
        return "unresolved"
    if actor == "ACTOR_PLAYER":
        return "cutscene-player" if layer >= 4 else "player-start"
    if actor in SHOPKEEPERS:
        return "shop"
    if actor == "ACTOR_EN_GIRLA":
        return "shop-stock"
    if category == "NPC":
        return "npc"
    if actor in STORY_CONTROLLERS or actor.startswith("ACTOR_DEMO_"):
        return "story-controller"
    if category is None:
        return "unresolved"
    if category == "BOSS":
        return "boss"
    return "other-placement"


def placement(base, entry, actors, categories, source, index, *, sides=None):
    actor_id, x, y, z, rx, ry, rz, params = entry
    actor = actors.get(actor_id)
    category, implementation, label = categories.get(actor, (None, None, None))
    kind = appearance_kind(actor, category, base["layer"])
    record = dict(base, source=source, index=index, actor=actor, actor_id=actor_id,
                  params=params, position=(x, y, z), rotation=(rx, ry, rz), kind=kind)
    if sides is not None:
        record["rooms"] = sides
    if category:
        record["category"] = category
    if implementation:
        record["implementation"] = implementation
    if label:
        record["label"] = label
    return record


def stock_cases(root, headers, actors, categories):
    entrances = entrances_by_layer(root)
    missing = set()
    cases = []
    layers_seen = set()
    rooms_seen = set()
    used_headers = set()
    present_scenes = set()
    scene_roots = {key.rsplit("/", 1)[-1]: key for key in headers
                   if key.split("/")[-1] == key.split("/")[-2]}
    for scene_id, symbol, scene in scene_entries(root):
        if scene in DEBUG_SCENES:
            continue
        if symbol not in scene_roots:
            kind = "retail-debug-scene" if scene in RETAIL_DEBUG_ONLY else "missing-scene"
            missing.add((kind, scene, None))
            continue
        present_scenes.add(scene)
        scene_key = scene_roots[symbol]
        base = headers[scene_key]
        room_alternates = (len(headers[key].alternates) for key in base.rooms if key in headers)
        layer_count = max(4, len(base.alternates) + 1, max(room_alternates, default=0) + 1,
                          max((layer + 1 for name, layer in entrances if name == scene), default=0))
        for layer in range(layer_count):
            entrance_rows = entrances.get((scene, layer), [])
            scene_header = select_header(headers, scene_key, layer, missing)
            if scene_header is None:
                continue
            used_headers.add(scene_header.key)
            layers_seen.add((scene, layer))
            setup, age, gate = layer_context(scene, layer, entrance_rows)
            context = {"scene": scene, "scene_id": scene_id, "layer": layer,
                       "setup": setup, "age": age, "gate": gate, "status": "placed"}
            if scene_header.cutscene:
                context["cutscene"] = scene_header.cutscene.rsplit("/", 1)[-1]
            for room, room_key in enumerate(scene_header.rooms):
                room_header = select_header(headers, room_key, layer, missing)
                if room_header is None:
                    continue
                used_headers.add(room_header.key)
                rooms_seen.add((scene, room))
                room_context = dict(context, room=room, header=room_header.key.rsplit("/", 1)[-1])
                for index, spawn in enumerate(room_header.actors):
                    cases.append(placement(room_context, spawn, actors, categories, "room-actor", index))
            scene_context = dict(context, room=None, header=scene_header.key.rsplit("/", 1)[-1])
            for index, spawn in enumerate(scene_header.actors):
                cases.append(placement(scene_context, spawn, actors, categories, "scene-actor", index))
            for index, (front, _, back, _, actor, x, y, z, ry, params) in enumerate(scene_header.transitions):
                spawn = (actor & 0x1FFF, x, y, z, 0, ry, 0, params)
                cases.append(placement(scene_context, spawn, actors, categories, "transition-actor", index,
                                       sides=(front, back)))
            for entrance, spawn_id in sorted(set(entrance_rows)):
                if spawn_id >= len(scene_header.entrances):
                    missing.add(("unmapped-entrance-spawn", scene, layer, entrance, spawn_id))
                    continue
                start, room = scene_header.entrances[spawn_id]
                if start >= len(scene_header.starts) or room >= len(scene_header.rooms):
                    missing.add(("unmapped-entrance-start", scene, layer, entrance, spawn_id))
                    continue
                start_context = dict(scene_context, room=room, entrance=entrance, entrance_spawn=spawn_id)
                source = "cutscene-start" if layer >= 4 else "entrance-start"
                cases.append(placement(start_context, scene_header.starts[start], actors, categories, source, start))
    return cases, {"scenes": len(present_scenes), "rooms": len(rooms_seen),
                   "scene_layers": len(layers_seen), "used_headers": len(used_headers)}, missing


C_TOKENS = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
ACTOR_PROFILE = re.compile(r"\bActorInit\s+\w+\s*=\s*\{\s*(ACTOR_\w+)\s*,\s*ACTORCAT_(\w+)")
SPAWN_CALL = re.compile(r"\b(Actor_Spawn(?:AsChild)?)\s*\(")
ARG_TOKEN = re.compile(r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[()[\]{},;]''')
TESSERACT_ACTOR = re.compile(r'\bActorDBInit\s+\w+\s*=\s*\{\s*"(Tesseract_\w+)"\s*,\s*"([^"]+)"')
ACTOR_SYMBOL = re.compile(r"\bACTOR_\w+\b")
STORY_KINDS = {"npc", "shop", "shop-stock", "story-controller", "cutscene-player", "boss", "unresolved"}


def remove_comments(text):
    def replace(match):
        token = match[0]
        if not token.startswith("/"):
            return token
        return "".join("\n" if char == "\n" else " " for char in token)

    return C_TOKENS.sub(replace, text)


def code_arguments(text, start):
    """Split an actor spawn call through nested parentheses and literals."""
    arguments = []
    offset = start
    depth = 0
    for token in ARG_TOKEN.finditer(text, start):
        char = token[0]
        if char in ("(", "[", "{"):
            depth += 1
        elif char in (")", "]", "}") and depth:
            depth -= 1
        elif depth == 0:
            if char in (",", ")"):
                arguments.append(text[offset:token.start()].strip())
                offset = token.end()
            if char in (")", ";"):
                break
    return arguments


def initializer_actors(code, array):
    start = re.search(rf"\b{array}\[\]\s*=\s*\{{", code)
    if not start:
        return []
    end = code.index("};", start.end())
    return sorted(set(ACTOR_SYMBOL.findall(code, start.end(), end)))


def registration_targets(code):
    registrations = {}
    for match in TESSERACT_ACTOR.finditer(code):
        end = code.index("};", match.end())
        registration = re.search(r"\b(\w+)\s*=\s*ActorDB::Instance->AddEntry\(", code[end:])
        if registration:
            registrations[registration[1]] = match[1]
    return registrations


def spawn_target(path, target, code, registrations):
    """Resolve a symbol, bounded alternatives, or an engine forwarding path."""
    if ACTOR_SYMBOL.fullmatch(target):
        return {"actor": target}
    if target in registrations:
        return {"actor": registrations[target], "target_resolution": "campaign-registration"}
    if path == "z_actor.c":
        routing = {
            "actorId": "forwarded-child-actor-id",
            "(s16)(transitionActor->id & 0x1FFF)": "catalog-transition-actor-entry",
            "actorEntry->id": "catalog-room-or-start-entry",
        }
        if target in routing:
            return {"actor": None, "target_resolution": routing[target]}
    table = re.fullmatch(r"(\w+)\[.+\]", target, re.S)
    if table:
        candidates = initializer_actors(code, table[1])
    elif target in {"warpId", "spawnId"} and path in {"z_boss_va.c", "z_en_encount1.c"}:
        candidates = sorted(set(re.findall(rf"\b{target}\s*=\s*(ACTOR_\w+)\s*;", code)))
    elif (path, target) in {
        ("z_player.c", "explosiveInfo->actorId"), ("z_player.c", "dropInfo->actorId"),
        ("Encounters.cpp", "room.species"),
    }:
        names = {"explosiveInfo->actorId": "sExplosiveInfos", "dropInfo->actorId": "D_80854A28",
                 "room.species": "Rooms"}
        candidates = initializer_actors(code, names[target])
    elif path == "RecruitVillage.cpp" and target == "stop.hostile":
        candidates = sorted(set(re.findall(r"Task::(?:Lantern|Fight)\s*,\s*(ACTOR_\w+)", code)))
    else:
        candidates = []
    if len(candidates) == 1:
        return {"actor": candidates[0], "target_resolution": "source-candidates"}
    if candidates:
        return {"actor": None, "actor_candidates": candidates, "target_resolution": "source-candidates"}
    return {"actor": None, "target_expression": target}


def source_index(root):
    categories = {}
    spawn_sites = []
    registered = []
    for directory in (NATIVE, TESSERACT):
        for path in sorted((root / directory).rglob("*")):
            if path.suffix not in (".c", ".cpp"):
                continue
            name = path.relative_to(root).as_posix()
            source = source_text(root, path)
            code = remove_comments(source)
            registrations = registration_targets(code) if directory == TESSERACT else {}
            description = re.search(r"^ \* Description:\s*(.+)$", source[:600], re.M)
            for match in ACTOR_PROFILE.finditer(code):
                actor, category = match.groups()
                categories[actor] = (category, name, description[1].strip() if description else None)
            if directory == TESSERACT:
                for match in TESSERACT_ACTOR.finditer(code):
                    actor, label = match.groups()
                    registered.append({
                        "source": "campaign-registration", "kind": "campaign-actor", "actor": actor,
                        "label": label, "implementation": name, "line": code.count("\n", 0, match.start()) + 1,
                        "status": "dynamic", "age": "unknown",
                    })
            for match in SPAWN_CALL.finditer(code):
                args = code_arguments(code, match.end())
                child = match[1] == "Actor_SpawnAsChild"
                if len(args) != (11 if child else 10):
                    continue
                target = args[3 if child else 2]
                if target == "s16 actorId":
                    continue  # Function definition.
                target_fields = spawn_target(path.name, target, code, registrations)
                params = args[-1]
                value = int(params, 16 if params.lstrip("-").startswith("0x") else 10) if re.fullmatch(
                    r"-?(?:0x[0-9a-fA-F]+|\d+)", params
                ) else None
                record = {
                    "source": "campaign-spawn" if directory == TESSERACT else "native-spawn",
                    **target_fields, "params": value, "implementation": name,
                    "line": code.count("\n", 0, match.start()) + 1, "age": "unknown",
                    "status": "unresolved" if "target_expression" in target_fields else "dynamic",
                }
                if re.fullmatch(r"[A-Z][A-Z_0-9]+", params):
                    record["params_symbol"] = params
                spawn_sites.append(record)
    return categories, spawn_sites, registered


def source_table(text, table):
    start = re.search(rf"\b{table}\[\]\s*=\s*\{{\n", text)
    if start is None:
        raise ValueError(f"source table not found: {table}")
    return text[start.end():text.index("\n};", start.end())]


def campaign_case(file, actor, role, label, *, age="unknown", **fields):
    return dict(source="campaign-case", status="dynamic", kind="campaign-npc", age=age,
                actor=actor, role=role, label=label, implementation=(TESSERACT / file).as_posix(), **fields)


def campaign_cases(root):
    def campaign_source(file):
        return source_text(root, TESSERACT / file)

    records = []
    file = "Adventurers.cpp"
    region_pattern = (r"\{\s*(SCENE_\w+),\s*(SCENE_\w+),\s*(TESS_EVENT_\w+),\s*TESS_RECRUIT_\w+,"
                      r'\s*\{[^}]+\},\s*"([^"]+)",\s*"[^"]+",\s*"([^"]+)"')
    regions = source_table(campaign_source(file), "regions")
    for region, match in enumerate(re.finditer(region_pattern, regions)):
        home, branch, event, market, contact = match.groups()
        actor = "Tesseract_RegionalContact"
        records.append(campaign_case(file, actor, "merchant", market, scene=home, region=region))
        records.append(campaign_case(file, actor, "adventurer", contact, scene=home, region=region))
        if event == "TESS_EVENT_FORGE_CACHE":
            records.append(campaign_case(file, actor, "branch-contact", contact, scene=branch, region=region,
                                         event=event))

    file = "Branches.cpp"
    branches = source_table(campaign_source(file), "Branches")
    guides = re.compile(r'\{\s*\{\s*(-?\d+),\s*\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}\s*\}'
                        r',\s*-?(?:0x[\da-fA-F]+|\d+),\s*"([^".&]+)')
    scenes = []
    for entry in re.split(r"(?=\{ SCENE_)", branches):
        scene = re.match(r"\{ (SCENE_\w+),", entry)
        if scene is None:
            continue
        scenes.append(scene[1])
        for index, (room, x, y, z, label) in enumerate(guides.findall(entry)):
            records.append(campaign_case(file, "Tesseract_RouteSign", "sign", label, scene=scene[1],
                                         room=int(room), position=(int(x), int(y), int(z)),
                                         params=(len(scenes) - 1) * 2 + index))
    if len(scenes) * 2 != sum(record["role"] == "sign" for record in records):
        raise ValueError("each optional branch should have two route signs")

    file = "DungeonEvents.cpp"
    events_code = campaign_source(file)
    room_pattern = r"\{\s*(\w+),\s*(-?\d+),\s*\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}"
    event_rooms = [
        (scene, int(room), (int(x), int(y), int(z)), None)
        for scene, room, x, y, z in re.findall(room_pattern, source_table(events_code, "Rooms"))
    ]
    sites = source_table(campaign_source("Branches.cpp"), "Sites")
    site_pattern = (r"\{\s*(\d+),\s*\{\s*(\d+),\s*\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}\s*\}"
                    r"(?:,\s*\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\})?")
    for branch, room, x, y, z, dx, dy, dz in re.findall(site_pattern, sites):
        destination = (int(dx), int(dy), int(dz)) if dx else None
        event_rooms.append((scenes[int(branch)], int(room), (int(x), int(y), int(z)), destination))
    placements = re.findall(r'\{\s*(\w+),\s*"([^"]+)"', source_table(events_code, "Placements"))
    if len(placements) != len(event_rooms):
        raise ValueError("dungeon event names and locations have different lengths")
    event_roles = {
        "Goblin": ("goblin",), "Rescue": ("friend", "first-foe", "second-foe"),
        "Underway": ("friend", "first-foe", "second-foe"), "Delver": ("friend",),
        "Cache": ("cache", "first-foe", "second-foe"), "Campsite": ("clue", "stash"),
    }
    for slot, ((kind, label), (scene, room, center, destination)) in enumerate(zip(placements, event_rooms)):
        for role in event_roles[kind]:
            fields = {}
            if role == "friend" and destination is not None:
                fields["escort_destination"] = destination
            records.append(campaign_case(file, "Tesseract_DungeonEvent", role, label,
                                         scene=scene, room=room, event_slot=slot,
                                         anchor=destination if role == "stash" else center, **fields))
    legacy = re.search(r"LegacyUnderwayRoom\s*=\s*" + room_pattern, events_code)
    gate = re.search(r"JabuUnderwayRules\s*=\s*(\d+)", events_code)
    if legacy and gate:
        scene, room, x, y, z = legacy.groups()
        for role in event_roles["Underway"]:
            records.append(campaign_case(file, "Tesseract_DungeonEvent", role, "Guard",
                                         scene=scene, room=int(room), event_slot=2,
                                         anchor=(int(x), int(y), int(z)), rules_below=int(gate[1])))

    file = "RecruitDesert.cpp"
    stages = source_table(campaign_source(file), "Stages")
    stage_pattern = (r'\{\s*(TESS_RECRUIT_\w+),\s*(\d+),\s*(SCENE_\w+),\s*(\w+),\s*\w+,'
                     r'\s*Task::(\w+),\s*Model::(\w+),\s*"([^"]+)"')
    stage_roles = {"Duel": ("foe",), "TimedDuel": ("foe",), "Trail": ("guide",),
                   "Escort": ("guide",), "Protect": ("guide", "foe")}
    for recruit, step, scene, room, task, model, label in re.findall(stage_pattern, stages):
        if task == "Song":
            continue  # This stage listens for an event without a bespoke actor.
        site = dict(scene=scene, room=int(room) if room.isdigit() else None,
                    recruit=recruit, step=int(step), task=task)
        sign_only = task in {"Report", "Notice", "Archery", "Scarecrow"}
        if sign_only or step == "1":
            records.append(campaign_case(file, "Tesseract_RecruitQuest", "quest-sign", label, **site))
        if sign_only:
            continue
        for role in ("contact",) + stage_roles.get(task, ()):
            effective_model = model
            if role == "foe" and task == "Protect":
                effective_model = "Stalfos"
            if role == "contact" and model in {"Gerudo", "Stalfos", "Owl"}:
                effective_model = "Guard"
            records.append(campaign_case(file, "Tesseract_DesertRecruit", role, label,
                                         variant=effective_model, **site))

    file = "RecruitForest.cpp"
    horse_pattern = r"constexpr Vec3f (FirstHorse|SecondHorse)\s*=\s*\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)"
    for horse, x, y, z in re.findall(horse_pattern, campaign_source(file)):
        number = 1 if horse == "FirstHorse" else 2
        records.append(campaign_case(file, "Tesseract_RanchStray", "lost-horse", f"Ranch stray {number}",
                                     scene="SCENE_LON_LON_RANCH", anchor=(int(x), int(y), int(z)), params=number))

    file = "Story.cpp"
    records.extend((
        campaign_case(file, "Tesseract_Visitor", "counterpart-meeting", "Opposite hero",
                      scene="SCENE_TEMPLE_OF_TIME", room=1),
        campaign_case(file, "Tesseract_Visitor", "sheik-meeting", "Sheik",
                      scene="SCENE_SACRED_FOREST_MEADOW", room=0, age="adult"),
    ))
    for recruit in re.findall(r"\{\s*(TESS_RECRUIT_\w+),",
                              source_table(campaign_source(file), "RecruitQuests")):
        records.append(campaign_case(file, "Tesseract_RecruitQuest", "quest-sign", recruit, recruit=recruit))

    file = "Companions.cpp"
    for recruit in re.findall(r"\{\s*(TESS_RECRUIT_\w+),",
                              source_table(remove_comments(campaign_source(file)), "kits")):
        if recruit == "TESS_RECRUIT_NAVI":
            for variant in ("compact", "humanoid"):
                records.append(campaign_case(file, "Tesseract_Companion", "party", recruit,
                                             recruit=recruit, variant=variant))
        elif recruit in {"TESS_RECRUIT_COUNTERPART", "TESS_RECRUIT_RUTO", "TESS_RECRUIT_EPONA",
                         "TESS_RECRUIT_MALON"}:
            variants = ("Link", "Linkle") if recruit.endswith("COUNTERPART") else (recruit.split("_")[-1].title(),)
            for age in ("child", "adult"):
                for variant in variants:
                    records.append(campaign_case(file, "Tesseract_Companion", "party", recruit,
                                                 recruit=recruit, variant=variant, age=age))
        else:
            records.append(campaign_case(file, "Tesseract_Companion", "party", recruit, recruit=recruit))
    return records


def annotate_variants(root, placements):
    overlay = NATIVE / "overlays" / "actors"
    types = {}
    for actor, directory, header, token in (
        ("ACTOR_EN_OSSAN", "ovl_En_Ossan", "z_en_ossan.h", "OSSAN_TYPE_"),
        ("ACTOR_EN_HY", "ovl_En_Hy", "z_en_hy.h", "ENHY_TYPE_"),
    ):
        pattern = rf"/\*\s*(\d+)\s*\*/\s*({token}\w+)"
        types[actor] = {int(index): label for index, label in
                        re.findall(pattern, source_text(root, overlay / directory / header))}
    ko_path = overlay / "ovl_En_Ko" / "z_en_ko.h"
    types["ACTOR_EN_KO"] = dict(enumerate(re.findall(r"\bENKO_TYPE_CHILD_(?!MAX\b)\w+",
                                                    source_text(root, ko_path))))
    elf_path = overlay / "ovl_En_Elf" / "z_en_elf.h"
    types["ACTOR_EN_ELF"] = {int(index, 16): label for index, label in re.findall(
        r"/\*\s*(0x[\da-fA-F]+)\s*\*/\s*(FAIRY_\w+)", source_text(root, elf_path)
    )}
    for record in placements:
        actor = record["actor"]
        if actor in types:
            params = record["params"]
            if actor == "ACTOR_EN_HY":
                params &= 0x7F
            if actor == "ACTOR_EN_KO":
                params &= 0xFF
            record["variant"] = types[actor].get(params)
        age = record["age"]
        if actor == "ACTOR_EN_OSSAN":
            variant = record["variant"]
            if variant == "OSSAN_TYPE_TALON" and age == "adult":
                record["variant"] = "OSSAN_TYPE_INGO"
            elif variant == "OSSAN_TYPE_KAKARIKO_POTION" and age == "child":
                record["actor_gate"] = "killed-by-actor-age-check"
            elif variant == "OSSAN_TYPE_MASK":
                record["actor_gate"] = "Zelda-letter-shown-to-guard"
            elif variant == "OSSAN_TYPE_BOMBCHUS":
                record["actor_gate"] = "Dodongos-Cavern-blue-warp-or-randomizer"
        if actor == "ACTOR_EN_MA1":
            record["actor_gate"] = "child-Malon-scene-time-story-or-layer-5-exception"
            if age == "adult" and record["layer"] != 5:
                record["actor_gate"] = "killed-by-actor-age-check"
        if actor in {"ACTOR_EN_MA2", "ACTOR_EN_MA3"}:
            record["actor_gate"] = "killed-by-actor-age-check" if age == "child" else "adult-Malon-story"


def archive_dispositions(root, gaps, headers):
    scene_keys = {scene: key for _, key, scene in scene_entries(root)}
    name_by_base = {int(index, 16): name for index, name in re.findall(
        r"/\*\s*(0x[\da-fA-F]+)\s*\*/\s*DEFINE_ENTRANCE\((ENTR_\w+),",
        source_text(root, TABLES / "entrance_table.h")
    )}
    headers_by_symbol = {key.rsplit("/", 1)[-1]: key for key in headers}
    exit_headers = defaultdict(list)
    for key, header in headers.items():
        for entrance in set(header.exits):
            exit_headers[entrance].append(key.rsplit("/", 1)[-1])
    adult_routes = {
        "ENTR_DESERT_COLOSSUS_SPIRIT_TEMPLE_BLUE_WARP": "adult-repeat-Twinrova-blue-warp",
        "ENTR_GRAVEYARD_SHADOW_TEMPLE_BLUE_WARP": "adult-repeat-Bongo-Bongo-blue-warp",
        "ENTR_GERUDOS_FORTRESS_18": "adult-Fortress-guard-or-archery-return",
        "ENTR_KOKIRI_FOREST_12": "adult-Deku-Sprout-return",
    }
    records = []
    for kind, key, layer, *entrance in sorted(gaps):
        record = {"source": "archive-gap", "kind": kind, "label": key, "layer": layer,
                  "status": "unresolved", "age": "unknown"}
        if key.startswith("SCENE_"):
            record["scene"] = key
        if kind == "retail-debug-scene":
            record.update(status="outside-retail-scope", gate="broken-debug-map-select-entry")
        if entrance:
            base, spawn = entrance
            route = name_by_base[base]
            record.update(entrance=base, entrance_spawn=spawn, entrance_symbol=route,
                          authored_exit_headers=sorted(exit_headers[base]))
            record["gate"] = "spawn-slot-absent-in-selected-header"
            if route == "ENTR_HYRULE_CASTLE_4" and key == "SCENE_OUTSIDE_GANONS_CASTLE":
                castle = "SCENE_HYRULE_CASTLE"
                child = headers_by_symbol[scene_keys[castle]]
                day = select_header(headers, child, 0, set())
                night = select_header(headers, child, 1, set())
                if all(header and spawn < len(header.entrances) for header in (day, night)):
                    start, room = day.entrances[spawn]
                    if (night.entrances[spawn] == (start, room)
                            and start < min(len(day.starts), len(night.starts))
                            and room < min(len(day.rooms), len(night.rooms))
                            and day.starts[start] == night.starts[start]):
                        record.update(status="alternate-layer-resolved",
                                      gate="guard-capture-uses-child-castle-layers",
                                      available_scene=castle, available_age="child",
                                      available_layers=[0, 1], room=room, position=day.starts[start][1:4])
            if kind == "unmapped-entrance-spawn" and layer < 2 and route in adult_routes:
                for adult_layer in (2, 3):
                    header = select_header(headers, headers_by_symbol[scene_keys[key]], adult_layer, set())
                    if header is None or spawn >= len(header.entrances):
                        continue
                    start, room = header.entrances[spawn]
                    if start < len(header.starts) and room < len(header.rooms):
                        break
                else:
                    records.append(record)
                    continue
                record.update(status="alternate-layer-resolved", gate=adult_routes[route],
                              available_age="adult", available_layer=adult_layer,
                              room=room, position=header.starts[start][1:4])
        records.append(record)
    return records


def link_gap_exit_surfaces(archive, gaps, headers):
    """Check which authored exit slots are actually selected by collision."""
    remaining = defaultdict(list)
    for gap in gaps:
        if gap["status"] == "unresolved" and gap.get("authored_exit_headers"):
            remaining[gap["entrance"]].append(gap)
    for header in headers.values():
        if not header.collision or not remaining.keys() & set(header.exits):
            continue
        data = archive.read(header.collision)
        if data[:12] != b"\0\0\0\0LOCO\0\0\0\0":
            raise ArchiveFormatError("expected a little-endian OCOL v0 resource")
        reader = Reader(data)
        reader.take(12)  # Collision bounds.
        reader.take(reader.count() * 6)  # Vertex positions.
        polygon_types = Counter(reader.unpack("<H14x")[0] for _ in range(reader.count()))
        exits = Counter()
        for index in range(reader.count()):
            _, surface = reader.unpack("<II")
            exit_index = (surface >> 8) & 0x1F
            if exit_index and polygon_types[index]:
                exits[exit_index] += polygon_types[index]
        for index, entrance in enumerate(header.exits, 1):
            if entrance not in remaining or not exits[index]:
                continue
            evidence = {"header": header.key.rsplit("/", 1)[-1],
                        "collision": header.collision.rsplit("/", 1)[-1],
                        "exit_index": index, "polygon_count": exits[index]}
            for gap in remaining[entrance]:
                gap["gate"] = "collision-exit-without-authored-landing"
                gap.setdefault("authored_exit_surfaces", []).append(evidence)


def cutscene_cases(root, keys, headers):
    scenes = {key: scene for _, key, scene in scene_entries(root)}
    header_links = defaultdict(list)
    for scene_key, header in headers.items():
        if not header.cutscene:
            continue
        symbol = scene_key.rsplit("/", 1)[-1]
        header_links[header.cutscene].append(symbol)
    cases = []
    for key in sorted(keys):
        _, _, folder, name = key.split("/", 3)
        record = {"source": "cutscene-script", "kind": "cutscene-cues", "label": name,
                  "scene": scenes.get(folder), "status": "unresolved", "age": "unknown",
                  "gate": "cue-to-actor-and-trigger-review"}
        if key in header_links:
            record["scene_headers"] = sorted(header_links[key])
        cases.append(record)
    return cases


def cutscene_triggers(root, cutscenes):
    native = NATIVE / "code" / "z_demo.c"
    triggers = re.search(r"sEntranceCutsceneTable\[\]\s*=\s*\{(.*?)\n\};", source_text(root, native), re.S)
    if triggers is None:
        raise ValueError("native cutscene entrance table is missing")
    entrances = {name: (int(index, 16), scene) for index, name, scene in re.findall(
        r"/\*\s*(0x[\da-fA-F]+)\s*\*/\s*DEFINE_ENTRANCE\((ENTR_\w+),\s*(SCENE_\w+),",
        source_text(root, TABLES / "entrance_table.h")
    )}
    archive_by_name = defaultdict(list)
    for record in cutscenes:
        archive_by_name[record["label"]].append(record)
    cases = []
    for name, age, flag, cue in re.findall(
        r"\{\s*(ENTR_\w+),\s*([012]),\s*(0x[\da-fA-F]+),\s*(\w+)\s*\}", triggers[1]
    ):
        entrance, scene = entrances[name]
        record = {"source": "cutscene-entrance-trigger", "kind": "cutscene-cues", "label": cue,
                  "scene": scene, "entrance": entrance, "status": "unresolved",
                  "age": ("adult", "child", "either")[int(age)], "event_flag": int(flag, 16),
                  "implementation": native.as_posix(), "archive_symbol_present": cue in archive_by_name,
                  "gate": "entrance-cutscene-event-flag-and-actor-cues"}
        for archive_case in archive_by_name[cue]:
            archive_case.setdefault("entrance_triggers", []).append({
                "entrance": entrance, "scene": scene, "age": record["age"], "event_flag": record["event_flag"],
            })
        cases.append(record)
    return cases


def link_cutscene_source(root, cases):
    """Link named scene scripts to the source that selects their segment."""
    by_symbol = defaultdict(list)
    for case in cases:
        if "scene_headers" not in case and "entrance_triggers" not in case:
            by_symbol[case["label"]].append(case)
    direct = re.compile(r"\b(?:Cutscene_SetSegment\(\s*play\s*,|SEGMENTED_TO_VIRTUAL\()\s*&?(\w+)\s*\)")
    table_call = re.compile(r"\bSEGMENTED_TO_VIRTUAL\(sSageCutscenes\[this->actor.params\]\)")
    for path in sorted((root / NATIVE).rglob("*.c")):
        content = source_text(root, path)
        if not any(symbol in content for symbol in by_symbol):
            continue
        code = remove_comments(content)
        implementation = path.relative_to(root).as_posix()
        profile = ACTOR_PROFILE.search(code)
        references = [(match[1], match.start(), None) for match in direct.finditer(code)]
        trial = table_call.search(code)
        if trial:
            contents = source_table(code, "sSageCutscenes")
            references.extend((name, trial.start(), params)
                              for params, name in enumerate(re.findall(r"\b\w+\b", contents)))
        for symbol, offset, params in references:
            if symbol not in by_symbol:
                continue
            link = {"implementation": implementation, "line": code.count("\n", 0, offset) + 1}
            if profile:
                link["trigger_actor"] = profile[1]
            if params is not None:
                link["trigger_params"] = params
            for case in by_symbol[symbol]:
                case.setdefault("source_triggers", []).append(link)


def catalog(o2r, root=ROOT):
    """Return (summary, cases) from a local archive and the current source tree."""
    root = Path(root)
    with ZipFile(o2r) as archive:
        headers, cutscenes = load_scene_assets(archive)
        categories, spawn_sites, registered = source_index(root)
        placements, coverage, missing = stock_cases(root, headers, actor_entries(root), categories)
        gaps = archive_dispositions(root, missing, headers)
        link_gap_exit_surfaces(archive, gaps, headers)
    annotate_variants(root, placements)
    for record in spawn_sites:
        actor = record["actor"]
        category, _, label = categories.get(actor, (None, None, None))
        record["kind"] = appearance_kind(actor, category, 0)
        if "target_resolution" in record and record["kind"] == "unresolved":
            record["kind"] = "campaign-actor" if actor else "spawn-dispatch"
        if category:
            record["category"] = category
        if label:
            record["label"] = label
    stock_story = [r for r in placements if r["kind"] in STORY_KINDS]
    campaign = campaign_cases(root)
    cutscene = cutscene_cases(root, cutscenes, headers)
    triggers = cutscene_triggers(root, cutscene)
    link_cutscene_source(root, cutscene)
    authored_story = {(r["scene"], r["room"], r["header"], r["source"], r["index"]) for r in stock_story}
    setup_counts = Counter("cutscene" if r["layer"] >= 4 else r["age"] for r in stock_story)
    summary = {
        "type": "summary", **coverage, "archive_headers": len(headers),
        "stock_placement_cases": len(placements), "stock_story_cases": len(stock_story),
        "stock_story_authored_entries": len(authored_story),
        "stock_story_by_kind": dict(sorted(Counter(r["kind"] for r in stock_story).items())),
        "stock_story_by_setup": dict(sorted(setup_counts.items())),
        "stock_story_actor_types": len({r["actor"] for r in stock_story if r["actor"]}),
        "stock_cutscene_placement_cases": sum(r["layer"] >= 4 for r in placements),
        "campaign_cases": len(campaign), "campaign_registrations": len(registered),
        "dynamic_spawn_sites": dict(sorted(Counter(r["source"] for r in spawn_sites).items())),
        "dynamic_target_unknown": sum(r["status"] == "unresolved" for r in spawn_sites),
        "dynamic_target_resolutions": dict(sorted(Counter(
            r["target_resolution"] for r in spawn_sites if "target_resolution" in r
        ).items())),
        "cutscene_scripts_for_review": len(cutscene),
        "cutscene_script_links": sum(any(field in r for field in ("scene_headers", "entrance_triggers",
                                                                  "source_triggers")) for r in cutscene),
        "archive_gaps": sum(r["status"] == "unresolved" for r in gaps),
        "archive_reference_dispositions": dict(sorted(Counter(r["status"] for r in gaps).items())),
        "cutscene_entrance_triggers": len(triggers), "debug_scene_entries_excluded": len(DEBUG_SCENES),
        "visual_coverage": "unverified",
    }
    return summary, placements + campaign + registered + spawn_sites + cutscene + triggers + gaps


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("o2r", type=Path, help="path to the local NTSC 1.2 oot.o2r")
    parser.add_argument("--records", action="store_true", help="emit story cases and follow-up records")
    parser.add_argument("--all-placements", action="store_true", help="also emit non-story actor placements")
    parser.add_argument("--scene", help="filter records by scene symbol, e.g. SCENE_MARKET_DAY")
    parser.add_argument("--actor", help="filter records by actor symbol, e.g. ACTOR_EN_MA1")
    args = parser.parse_args(argv)
    try:
        summary, records = catalog(args.o2r)
    except (BadZipFile, OSError, ValueError) as error:
        parser.exit(2, f"Appearance catalog error ({type(error).__name__}): "
                       f"{error.strerror if isinstance(error, OSError) else error}\n")
    print(json.dumps(summary, separators=(",", ":")))
    if args.records or args.all_placements or args.scene or args.actor:
        for record in records:
            if not args.all_placements and record["kind"] in {"other-placement", "player-start"}:
                continue
            if args.scene and record.get("scene") != args.scene.upper():
                continue
            if args.actor:
                actors = record.get("actor_candidates", []) + [record.get("actor") or ""]
                if not any(actor.casefold() == args.actor.casefold() for actor in actors):
                    continue
            print(json.dumps(dict(type="case", **record), separators=(",", ":")))


if __name__ == "__main__":
    main()
