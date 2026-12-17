"""Look for unplanned in-shot jumps in UE frame_NNNNN.png recordings.

    python -B jumps.py TAKE --start 240 --end 299 --verbose
    python -B jumps.py TAKE --json
    python -B jumps.py TAKE --full --strict

Read-only. Requires Python 3.10+, Pillow and NumPy. Frame indices are zero-based
and both range endpoints are inclusive. A normal run reads one snapshot of a
live folder. Gaps split the analysis and a still-open tail can be skipped.
--full requires every requested frame. --strict fails on suspicious edges.
Exit codes: 0 completed, 1 failed checks, 2 setup error or no adjacent frames.
Run check_frames.py separately for blank frames, holds and cut carryover.

dY averages absolute changes of co-located 8-bit luma samples. A single mean
brightness can hide a jump, so mean_shift is reported separately. An event
with borders 286 and 294 marks frames 286..293 for inspection. Inspect both
borders even in a moving shot. Paired spikes alone cannot prove the camera
returned to its intended path. Rapid turns, broad flashes and menu transitions
can produce false positives. Small changes, chroma-only jumps, a gap or a
shot with no stable neighborhood can hide a real discontinuity.
"""

from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import io
import json
from pathlib import Path
import re
from statistics import median

import numpy as np
from PIL import Image

FPS = 30
SIZE = (1920, 1080)
PNG_END = b"\0\0\0\0IEND\xaeB\x60\x82"
# Exclusive shot boundaries from the v1.0 reel, used only outside the source tree.
DEFAULT = """
120 Dawn 240 Train 300 Glass 360 Fare 450 Name 540 Gate 600 Petals 720 Picture
810 Room 900 Meal 960 Night 1020 School 1080 Hall 1140 Lesson 1230 Library
1290 Shelf 1350 Letter 1440 Survey 1500 Sprint 1590 Football 1710 Hoops
1800 Lean 1860 Stairs 1950 Driving 2010 Climb 2085 Tree 2160 Window
2250 Valley 2310 Rain 2460 Friends 2580 Paper 2700 Final
"""


def timeline(source=None):
    if source is None:
        for base in Path(__file__).resolve().parents:
            p = base / "Unreal/Source/Ningliu/Film/TrailerFilm.inl"
            if p.is_file():
                source = p
                break
    if source:
        cpp = source.read_text(encoding="utf-8-sig")
        cpp = re.sub(r"//[^\n]*|/\*.*?\*/", "", cpp, flags=re.S)
        rows = re.findall(r"\{\s*(\d+)\s*,\s*Take::(\w+)\s*,", cpp)
    else:
        rows = re.findall(r"(\d+)\s+(\w+)", DEFAULT)
    if not rows:
        raise ValueError("Cannot read shot table in TrailerFilm.inl")
    shots = []
    start = 0
    for end, name in rows:
        if int(end) <= start:
            raise ValueError("Shot ends must increase")
        shots.append((start, int(end), name))
        start = int(end)
    return shots, str(source or "built-in v1.0 reel")


def decode(path):
    """Check complete file and decode a 160x90 Rec.601 luma proxy."""
    try:
        payload = path.read_bytes()
        if not payload.endswith(PNG_END):
            return "incomplete PNG"
        with Image.open(io.BytesIO(payload)) as im:
            if im.format != "PNG" or im.size != SIZE or getattr(im, "n_frames", 1) != 1:
                return "expected a single 1920x1080 PNG"
            im.verify()
        with Image.open(io.BytesIO(payload)) as im:
            # Drop alpha, box average 12x12, retain signed differences.
            return np.asarray(im.convert("RGB").reduce(12).convert("L"), dtype=np.int16)
    except OSError as exc:
        # Windows may refuse reads until the writer closes its newest frame.
        if getattr(exc, "winerror", None) in (32, 33):
            return "locked PNG"
        return f"{type(exc).__name__}: {exc}"
    except (ValueError, SyntaxError, EOFError, Image.DecompressionBombError) as exc:
        return f"{type(exc).__name__}: {exc}"


@dataclass(frozen=True)
class Edge:
    index: int  # The transition is from index-1 to index.
    mad: float  # Spatial mean of absolute pixel differences, not mean Y shift.
    coverage: float
    shift: float


def edge(i, previous, now):
    signed = np.subtract(now, previous, dtype=np.int16)
    delta = np.abs(signed)
    return Edge(i, float(delta.mean()), float((delta >= 18).mean()), float(signed.mean()))


def detect(edges, shot, max_span=30):
    """One contiguous run in one shot. Never compare across gaps or cuts."""
    spikes = []
    for i, e in enumerate(edges):
        # Require a broad change, then adapt to the local rate of motion.
        # The event itself never contributes to its own baseline.
        if e.mad < 14 or e.coverage < 0.13:
            continue
        neighbors = [x.mad for x in edges[max(0, i - 10) : i] + edges[i + 1 : i + 11]]
        if len(neighbors) < 3:
            # Without a reliable local baseline, surface only extreme changes.
            baseline, bound = None, 38.0
        else:
            baseline = median(neighbors)
            spread = median(abs(x - baseline) for x in neighbors)
            bound = max(14.0, baseline * 1.75, baseline + max(9.0, 6.0 * spread))
        if e.mad < bound:
            continue
        spikes.append(
            (
                i,
                dict(
                    frame=e.index,
                    delta=round(e.mad, 2),
                    changed_pct=round(e.coverage * 100, 1),
                    mean_shift=round(e.shift, 2),
                    baseline=round(baseline, 2) if baseline is not None else None,
                    threshold=round(bound, 2),
                ),
            )
        )

    events = []
    k = 0
    while k < len(spikes):
        i, first = spikes[k]
        event = dict(shot=shot, kind="edge", start=first["frame"], edges=[first])
        if k + 1 < len(spikes):
            j, second = spikes[k + 1]
            # A jump in and out has two unusually strong borders separated by
            # ordinary motion. The shot itself can be panning throughout.
            inside = [x.mad for x in edges[i + 1 : j]]
            level = median(inside) if inside else 0.0
            if j - i <= max_span and level <= 0.65 * min(edges[i].mad, edges[j].mad):
                event.update(
                    kind="paired" if j - i > 1 else "single-frame",
                    end=second["frame"] - 1,
                    frames=j - i,
                    seconds=round((j - i) / FPS, 3),
                    inside=round(level, 2) if inside else None,
                )
                event["edges"].append(second)
                k += 1
        event["exposure_like"] = all(abs(x["mean_shift"]) >= x["delta"] * 0.85 for x in event["edges"])
        events.append(event)
        k += 1
    return events


def ranges(ids):
    spans = []
    for i in sorted(ids):
        if spans and i == spans[-1][1] + 1:
            spans[-1][1] = i
        else:
            spans.append([i, i])
    return ", ".join(f"{a:05}" if a == b else f"{a:05}-{b:05}" for a, b in spans)


def audit(args):
    shots, source = timeline(args.source)
    last = shots[-1][1] - 1
    lo, hi = args.start, last if args.end is None else args.end
    if not 0 <= lo <= hi <= last:
        raise ValueError(f"Requested range must be in 0..{last}")
    paths = {}
    for p in args.folder.iterdir():
        m = re.fullmatch(r"frame_([0-9]{5})\.png", p.name)
        if m and lo <= int(m[1]) <= hi and p.is_file():
            paths[int(m[1])] = p
    if not paths:
        raise ValueError("No matching frame_NNNNN.png in range")

    out = dict(
        source=source,
        requested=[lo, hi],
        snapshot=[min(paths), max(paths)],
        observed=len(paths),
        decoded=0,
        comparisons=0,
        events=[],
        skipped=[],
        shot_peaks=[],
        errors=[],
        fps=FPS,
    )
    valid = set()
    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        for start, end, name in shots:
            indices = [i for i in range(max(lo, start), min(hi + 1, end)) if i in paths]
            if not indices:
                continue
            previous, prev_id = None, None
            run, all_edges = [], []
            for i, now in zip(indices, pool.map(decode, (paths[k] for k in indices))):
                if isinstance(now, str):
                    out["skipped"].append(dict(frame=i, reason=now))
                    if args.full or i != max(paths) or now not in ("incomplete PNG", "locked PNG"):
                        out["errors"].append(f"{i:05}: {now}")
                    continue
                valid.add(i)
                if prev_id is not None and i == prev_id + 1:
                    e = edge(i, previous, now)
                    run.append(e)
                    all_edges.append(e)
                else:
                    out["events"].extend(detect(run, name, args.max_span))
                    run = []
                previous, prev_id = now, i
            out["events"].extend(detect(run, name, args.max_span))
            out["comparisons"] += len(all_edges)
            if all_edges:
                peak = max(all_edges, key=lambda x: x.mad)
                out["shot_peaks"].append(
                    dict(shot=name, to=peak.index, delta=round(peak.mad, 2), comparisons=len(all_edges))
                )
                if args.edges:
                    out.setdefault("adjacent", []).extend(
                        dict(
                            shot=name,
                            frame=e.index,
                            delta=round(e.mad, 3),
                            changed_pct=round(e.coverage * 100, 1),
                            mean_shift=round(e.shift, 3),
                        )
                        for e in all_edges
                    )
    out["decoded"] = len(valid)
    out["unchecked"] = ranges(set(range(lo, hi + 1)) - valid)
    if args.full and out["unchecked"]:
        out["errors"].append("Incomplete requested sequence")
    if not out["comparisons"]:
        out["status"], code = "INCONCLUSIVE", 2
    elif out["errors"] or (args.strict and out["events"]):
        out["status"], code = "FAIL", 1
    elif out["events"]:
        out["status"], code = "REVIEW", 0
    elif out["unchecked"]:
        out["status"], code = "PARTIAL", 0
    else:
        out["status"], code = "PASS", 0
    return out, code


def report(out, verbose):
    print(f"timeline={out['source']}")
    print(
        f"decoded={out['decoded']}/{out['observed']} snapshot={out['snapshot']} "
        f"same-shot adjacent pairs={out['comparisons']}"
    )
    if out["unchecked"]:
        print("NOT CHECKED (missing or unfinished):", out["unchecked"])
    for reason in out["errors"]:
        print("ERROR", reason)
    if verbose:
        for s in out["shot_peaks"]:
            print(
                f"PEAK {s['shot']:<10} {s['to'] - 1:05}->{s['to']:05}  "
                f"dY={s['delta']:5.2f}  pairs={s['comparisons']}"
            )
    for e in out.get("adjacent", []):
        print(
            f"EDGE {e['shot']} {e['frame'] - 1:05}->{e['frame']:05}  "
            f"dY={e['delta']:.3f}  changed={e['changed_pct']:.1f}%  mean Y shift={e['mean_shift']:+.2f}"
        )
    for event in out["events"]:
        text = f"REVIEW {event['shot']} {event['kind']} {event['start']:05}"
        if "end" in event:
            text += f"-{event['end']:05} ({event['frames']} frames, {event['seconds']:.3f}s)"
        if event["exposure_like"]:
            text += "  [exposure-like]"
        print(text)
        for e in event["edges"]:
            print(
                f"  {e['frame'] - 1:05}->{e['frame']:05} dY={e['delta']:.2f}  "
                f"baseline={e['baseline']} threshold={e['threshold']}  "
                f"changed={e['changed_pct']:.1f}%  mean Y shift={e['mean_shift']:+.2f}"
            )
    print(f"{out['status']}  candidates={len(out['events'])}")
    if not out["comparisons"]:
        print("No adjacent frames within a shot. Proof samples cannot establish continuity.")


def main():
    p = argparse.ArgumentParser(description="Detect unexpected jumps inside UE trailer shots.")
    p.add_argument("folder", type=Path)
    p.add_argument("--source", type=Path, help="TrailerFilm.inl (defaults to nearest source tree)")
    p.add_argument("--start", type=int, default=0, help="inclusive first frame")
    p.add_argument("--end", type=int, help="inclusive last frame")
    p.add_argument("--max-span", type=int, default=30, help="maximum interval between two spikes")
    p.add_argument("--workers", type=int, choices=range(1, 9), default=2)
    p.add_argument("--full", action="store_true", help="require every frame in the requested interval")
    p.add_argument("--strict", action="store_true", help="return exit code 1 for suspected jumps")
    p.add_argument("--edges", action="store_true", help="report every in-shot adjacent difference")
    p.add_argument("--verbose", action="store_true", help="show each shot's strongest change")
    p.add_argument("--json", action="store_true", help="one machine-readable JSON object")
    args = p.parse_args()
    if args.max_span < 1:
        p.error("--max-span must be positive")
    try:
        out, code = audit(args)
    except (OSError, ValueError) as exc:
        p.error(str(exc))
    if args.json:
        print(json.dumps(out, ensure_ascii=True))
    else:
        report(out, args.verbose)
    return code


if __name__ == "__main__":
    raise SystemExit(main())
