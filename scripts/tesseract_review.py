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

from tesseract_actions import build_action_map, iter_field_cases
from tesseract_forms import build_map
from tesseract_loadouts import LoadoutAudit

MEDIA = Path(__file__).resolve().parents[1] / "docs" / "tesseract-milestone3"
VERDICTS = {"observed", "partial", "issue"}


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
    seen = set()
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
                if key in seen:
                    raise ValueError(f"{where}: duplicate review interval")
                seen.add(key)
                yield category, row


def reconcile(folder=MEDIA):
    inventory = build_map()
    forms = {f["id"]: f for f in inventory["forms"]}
    catalog = build_action_map()
    profiles = catalog["field_coverage"]["profiles"]
    cases = list(iter_field_cases(catalog, "endgame"))
    actions = {(c["form_id"], c["action_key"]): c for c in cases}
    if len(cases) != len(actions) or len(actions) != profiles["endgame"]["action_cases"]:
        raise ValueError("Action inventory contains an ambiguous or missing key")
    audit = LoadoutAudit.from_source()
    gear = audit.summary()
    expected = {k: v["recruit_id"] for k, v in forms.items()}
    if ({f["id"]: f["fighter_id"] for f in catalog["forms"]} != expected or
            {f["id"]: f["recruit_id"] for f in gear["forms"]} != expected):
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
            slots = audit.slot_options(expected[form])
            if (len(bases) != len(slots)
                    or any(item not in allowed for item, allowed in zip(bases, slots))
                    or (bases[1] and audit.bases[bases[0]].two_handed)):
                raise ValueError(f"Invalid base loadout for {form} in {row['clip']}")
            loadouts.add((form, bases))
        counts[category][row["verdict"]] += 1
        if category == "combat":
            combat[row["form"], row["action"]].append(row)
        else:
            motion[row["form"]].append(row)

    def readable_count(groups):
        return sum(any(row["verdict"] == "observed" for row in views) for views in groups.values())

    summary = {
        "forms": inventory["counts"],
        "equipment": {
            "ordered_base_by_fighter": gear["total_by_fighter"],
            "ordered_base_by_form": gear["total_by_form"],
            "distinct_form_loadouts_in_footage": len(loadouts),
            "forms_with_known_loadout": len({form for form, _ in loadouts}),
            "scope": "Known inputs only. A recorded loadout does not verify fit or equivalent variants.",
            "idle_prop_classes_by_form": sum(len(f["idle_prop_classes"]) for f in gear["forms"]),
        },
        "field_profiles": profiles,
        "observations": counts,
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
    records = []
    for g in gear["forms"]:
        form = g["id"]
        records.append({"category": "movement", "form": form, "fighter_id": expected[form],
                        "states_to_check": forms[form]["movement"]["states"],
                        "base_loadouts": g["loadout_count"], "reviews": motion.get(form, [])})
    for (form, action), case in actions.items():
        records.append({"category": "combat", "form": form, "fighter_id": case["fighter_id"],
                        "action": action, "name": case["name_override"] or case["name"],
                        "kind": case["execution"]["kind"], "reviews": combat.get((form, action), [])})
    return summary, records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", action="store_true", help="also emit individual records as JSON lines")
    parser.add_argument("--form", help="show a single form after the global summary")
    parser.add_argument("--o2r", type=Path, help="also inventory story contexts from a local NTSC 1.2 archive")
    args = parser.parse_args()
    try:
        result, records = reconcile()
        if args.form and not any(r["form"] == args.form for r in records):
            parser.error(f"Unknown form {args.form}")
        if args.o2r:
            from tesseract_appearances import catalog
            result["appearances"], _ = catalog(args.o2r)
        print(json.dumps(result, ensure_ascii=True))
        if args.cases or args.form:
            for record in records:
                if not args.form or record["form"] == args.form:
                    print(json.dumps(record, ensure_ascii=True))
    except (KeyError, OSError, ValueError, struct.error) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
