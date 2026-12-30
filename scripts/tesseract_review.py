"""Reconcile the Milestone 3 review CSVs with the game and retained media.

Run python -B scripts/tesseract_review.py [--cases] [--form FORM] [--o2r FILE].
Only direct observations are counted. A review of one attack, costume or
camera angle never marks another case as passing.
"""

import argparse
from collections import Counter, defaultdict
import csv
import json
import math
from pathlib import Path
import struct
from zipfile import BadZipFile

from tesseract_actions import build_action_map, iter_field_cases
from tesseract_forms import build_map
from tesseract_loadouts import LoadoutAudit

MEDIA = Path(__file__).resolve().parents[1] / "docs" / "tesseract-milestone3"
VERDICTS = {"observed", "partial", "issue"}
STORY_FIELDS = ("build", "scene", "layer", "room", "source", "index", "actor", "subject",
                "first_view", "second_view", "observed", "occluded", "verdict")
STORY_CONTEXT = ("scene", "layer", "room", "source", "index", "actor")
STORY_AUTHORED = ("scene", "room", "header", "source", "index")
STORY_SOURCES = {"room-actor", "scene-actor", "transition-actor", "entrance-start", "cutscene-start"}


def mp4_seconds(path):
    """Read the duration of the movie, not an individual track."""
    with path.open("rb") as stream:
        end = path.stat().st_size
        while stream.tell() + 8 <= end:
            start = stream.tell()
            size, kind = struct.unpack(">I4s", stream.read(8))
            if size == 1:
                size, = struct.unpack(">Q", stream.read(8))
            if not size:
                size = end - start
            if not stream.tell() <= start + size <= end:
                break
            if kind == b"moov":
                end = start + size
                continue
            if kind == b"mvhd":
                version = stream.read(1)
                if version not in (b"\0", b"\1"):
                    break
                stream.seek(19 if version == b"\1" else 11, 1)
                rate, = struct.unpack(">I", stream.read(4))
                ticks = int.from_bytes(stream.read(8 if version == b"\1" else 4), "big")
                if rate and ticks:
                    return ticks / rate
                break
            stream.seek(start + size)
    raise ValueError(f"No valid movie duration in {path.name}")


def duration(path):
    if path.suffix.lower() == ".mp4":
        return mp4_seconds(path)
    if path.suffix.lower() != ".webp":
        raise ValueError(f"Unsupported recording {path.name}")
    from PIL import Image
    from tesseract_capture import verify

    with Image.open(path.with_suffix(".png")) as still:
        if still.format != "PNG":
            raise ValueError(f"Missing PNG for {path.name}")
        still.load()
        _, elapsed = verify(path, still.size)
    return elapsed / 1000


def read_evidence(folder, forms, actions):
    durations = {}
    seen = defaultdict(dict)
    for category in ("movement", "combat"):
        with (folder / f"{category}.csv").open(encoding="utf-8-sig", newline="") as source:
            for line, row in enumerate(csv.DictReader(source), 2):
                where = f"{category}.csv line {line}"
                if None in row or not all(row.get(k, "").strip() for k in
                                           ("build", "subject", "form", "clip", "observed", "verdict")):
                    raise ValueError(f"{where}: incomplete observation")
                form = row["form"]
                if form not in forms or row["verdict"] not in VERDICTS:
                    raise ValueError(f"{where}: unknown form or verdict")
                if row["verdict"] != "observed" and not row["occluded"].strip():
                    raise ValueError(f"{where}: state the limitation or issue")
                if category == "combat":
                    if int(row["fighter_id"]) != forms[form]["recruit_id"]:
                        raise ValueError(f"{where}: check fighter ID")
                    if (form, row["action"]) not in actions:
                        raise ValueError(f"{where}: action unavailable to this form")
                path = (folder / row["clip"]).resolve()
                if not path.is_relative_to(folder.resolve()) or not path.is_file():
                    raise ValueError(f"{where}: invalid clip")
                if path not in durations:
                    durations[path] = duration(path)
                start, end = float(row["start_s"]), float(row["end_s"])
                if not (math.isfinite(end) and 0 <= start < end <= durations[path] + .001):
                    raise ValueError(f"{where}: time outside recording ({durations[path]:.3f} s)")
                key = (category, form, row.get("action"), path, start, end)
                # Independent runs in a four-panel movement clip can share a time
                # interval. Require both a distinct panel and distinct saved gear.
                panel, separator, _ = row["observed"].partition(" · ")
                gear = tuple(map(int, row.get("base_loadout", "").split()))
                if (category != "movement" or not separator or len(gear) != 8 or
                        panel not in {"Upper left", "Upper right", "Lower left", "Lower right"}):
                    panel = None
                views = seen[key]
                if views and (panel is None or None in views or panel in views or gear in views.values()):
                    raise ValueError(f"{where}: duplicate review interval")
                views[panel] = gear
                yield category, row


def story_key(record, fields):
    return tuple(record[field] for field in fields)


def read_story_evidence(folder):
    path = folder / "story.csv"
    if not path.exists():
        return
    from PIL import Image

    stills = (folder / "Stills").resolve()
    gallery = folder.resolve()
    verified = set()
    with path.open(encoding="utf-8-sig", newline="") as source:
        rows = csv.DictReader(source)
        if tuple(rows.fieldnames or ()) != STORY_FIELDS:
            raise ValueError("story.csv: unexpected header")
        for line, row in enumerate(rows, 2):
            where = f"story.csv line {line}"
            if None in row or None in row.values():
                raise ValueError(f"{where}: incomplete observation")
            row = {key: value.strip() for key, value in row.items()}
            if not all(row[field] for field in ("build", "scene", "layer", "source", "index",
                                                "actor", "subject", "first_view", "observed", "verdict")):
                raise ValueError(f"{where}: incomplete observation")
            if row["source"] not in STORY_SOURCES or row["verdict"] not in VERDICTS:
                raise ValueError(f"{where}: unknown placement source or verdict")
            if row["verdict"] != "observed" and not row["occluded"]:
                raise ValueError(f"{where}: state the limitation or issue")
            try:
                for field in ("layer", "index", "room"):
                    row[field] = None if field == "room" and not row[field] else int(row[field])
                    if row[field] is not None and row[field] < 0:
                        raise ValueError
            except ValueError:
                raise ValueError(f"{where}: layer, index and any room must be nonnegative integers") from None
            if (row["room"] is None) != (row["source"] in {"scene-actor", "transition-actor"}):
                raise ValueError(f"{where}: room does not match placement source")
            for field in ("first_view", "second_view"):
                if not row[field]:
                    continue
                relative = Path(row[field])
                view = (folder / relative).resolve()
                if (relative.anchor or not view.is_relative_to(stills)
                        or not view.is_relative_to(gallery) or not view.is_file()):
                    raise ValueError(f"{where}: {field} must refer to a file under Stills/")
                if view not in verified:
                    try:
                        with Image.open(view) as image:
                            if image.format not in {"JPEG", "PNG"}:
                                raise ValueError(f"{where}: {field} must be a JPEG or PNG")
                            image.load()
                    except OSError as error:
                        raise ValueError(f"{where}: cannot read {field} as an image") from error
                    verified.add(view)
            yield line, row


def reconcile_story(folder, o2r):
    appearances = None
    placements = {}
    if o2r is not None:
        from tesseract_appearances import STORY_KINDS, catalog

        appearances, cases = catalog(o2r)
        for case in cases:
            if case["status"] != "placed" or case["kind"] not in STORY_KINDS:
                continue
            # Several entrance IDs can lead to the same indexed placement.
            context = story_key(case, STORY_CONTEXT)
            authored = story_key(case, STORY_AUTHORED)
            if placements.setdefault(context, authored) != authored:
                raise ValueError(f"Ambiguous story placement for {context}")

    reviews = defaultdict(list)
    counts = Counter()
    for line, row in read_story_evidence(folder):
        context = story_key(row, STORY_CONTEXT)
        if appearances is not None and context not in placements:
            raise ValueError(f"story.csv line {line}: no exact archive story placement for {context}")
        counts[row["verdict"]] += 1
        reviews[context].append(row)
    readable = {context for context, rows in reviews.items()
                if any(row["verdict"] == "observed" for row in rows)}
    summary = {
        "contexts_with_review": len(reviews),
        "contexts_with_readable_view": len(readable),
        "archive_validated": appearances is not None,
        "contexts_total": None,
        "authored_placements_total": None,
        "authored_placements_with_review": None,
        "authored_placements_with_readable_view": None,
    }
    if appearances is not None:
        summary.update(
            contexts_total=len(placements),
            authored_placements_total=len(set(placements.values())),
            authored_placements_with_review=len({placements[key] for key in reviews}),
            authored_placements_with_readable_view=len({placements[key] for key in readable}),
        )
    records = [{"category": "story", **dict(zip(STORY_CONTEXT, context)), "reviews": rows}
               for context, rows in reviews.items()]
    if appearances is not None:
        for record in records:
            record["header"] = placements[story_key(record, STORY_CONTEXT)][2]
    return summary, counts, records, appearances


def reconcile(folder=MEDIA, *, o2r=None):
    inventory = build_map()
    forms = {f["id"]: f for f in inventory["forms"]}
    catalog = build_action_map()
    profiles = catalog["field_coverage"]["profiles"]
    cases = list(iter_field_cases(catalog, "endgame"))
    actions = {(c["form_id"], c["action_key"]): c for c in cases}
    if len(cases) != len(actions) or len(actions) != profiles["endgame"]["action_cases"]:
        raise ValueError("Action inventory contains an ambiguous or missing key")
    audit = LoadoutAudit.from_source()
    expected = {k: v["recruit_id"] for k, v in forms.items()}
    if ({f["id"]: f["fighter_id"] for f in catalog["forms"]} != expected or
            {f.id: f.recruit_id for f in audit.forms} != expected):
        raise ValueError("Fighter IDs disagree between inventories")
    motion = defaultdict(list)
    combat = defaultdict(list)
    loadouts = set()

    counts = {key: Counter() for key in ("combat", "movement")}
    for category, row in read_evidence(folder, forms, actions):
        # Blank means unknown. An explicitly empty slot can still show an
        # action prop, a default weapon or the lead's native sword or shield.
        if row.get("base_loadout", "").strip():
            form = row["form"]
            bases = tuple(map(int, row["base_loadout"].split()))
            loadouts.add((form, bases))
        counts[category][row["verdict"]] += 1
        if category == "combat":
            combat[row["form"], row["action"]].append(row)
        else:
            motion[row["form"]].append(row)

    def readable_count(groups):
        return sum(any(row["verdict"] == "observed" for row in views) for views in groups.values())

    props = audit.idle_prop_coverage(loadouts)
    story, counts["story"], story_records, appearances = reconcile_story(folder, o2r)
    summary = {
        "forms": inventory["counts"],
        "equipment": {
            "ordered_base_by_fighter": props["ordered_base_loadouts_by_fighter"],
            "ordered_base_by_form": props["ordered_base_loadouts_by_form"],
            "distinct_form_loadouts_in_footage": props["recorded_form_loadouts"],
            "forms_with_known_loadout": props["forms_with_recorded_loadout"],
            "scope": "Known inputs only. A recorded loadout does not verify fit or equivalent variants.",
            "idle_prop_classes_by_form": props["predicted_idle_prop_classes_by_form"],
            "predicted_classes_with_recorded_input": props["predicted_classes_with_recorded_input"],
            "predicted_classes_without_recorded_input": props["predicted_classes_without_recorded_input"],
        },
        "field_profiles": profiles,
        "observations": counts,
        "story": story,
        "movement_forms_with_footage_reviewed": len(motion),
        "movement_forms_with_readable_view": readable_count(motion),
        "movement_forms_without_review": sorted(forms.keys() - motion.keys()),
        "action_keys_with_footage_reviewed": len(combat),
        "action_keys_with_readable_view": readable_count(combat),
        "action_keys_without_review": len(actions) - len(combat),
        "scope": "Reviewed counts include partial and issue rows. A readable view means at least "
                 "one observed interval for the key. Other angles and older issues stay in the record. "
                 "No extrapolation across actions, forms, wardrobe, loadouts or story scenes.",
    }
    if appearances is not None:
        summary["appearances"] = appearances
    records = []
    for g in props["forms"]:
        form = g["form_id"]
        records.append({"category": "movement", "form": form, "fighter_id": expected[form],
                        "states_to_check": forms[form]["movement"]["states"],
                        "predicted_idle_prop_classes": g["idle_prop_classes"],
                        "base_loadouts": g["loadout_count"], "reviews": motion.get(form, [])})
    for (form, action), case in actions.items():
        records.append({"category": "combat", "form": form, "fighter_id": case["fighter_id"],
                        "action": action, "name": case["name_override"] or case["name"],
                        "kind": case["execution"]["kind"], "reviews": combat.get((form, action), [])})
    return summary, records + story_records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", action="store_true", help="also emit individual records as JSON lines")
    parser.add_argument("--form", help="show a single form after the global summary")
    parser.add_argument("--o2r", type=Path, help="also inventory story contexts from a local NTSC 1.2 archive")
    args = parser.parse_args()
    try:
        result, records = reconcile(o2r=args.o2r)
        if args.form and not any(r.get("form") == args.form for r in records):
            parser.error(f"Unknown form {args.form}")
        print(json.dumps(result, ensure_ascii=True))
        if args.cases or args.form:
            for record in records:
                if not args.form or record.get("form") == args.form:
                    print(json.dumps(record, ensure_ascii=True))
    except (BadZipFile, KeyError, OSError, ValueError, struct.error) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
