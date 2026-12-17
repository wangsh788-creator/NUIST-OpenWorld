"""Read-only 90 s UE trailer picture checks. No game start, encoding or output files.

    python -B check_frames.py PATH_TO_TAKE [--mode auto|full|proof] [--verbose]
    python -B check_frames.py PATH_TO_TAKE --mode full --strict --json

Requires Python 3.10+, NumPy, Pillow. Cut ends are exclusive, frame numbers are
zero-based, luminance is displayed on the 8-bit Rec.601 luma scale. The proof
sampling pattern follows TrailerFilm.inl. Missing unsampled frames are unknown,
not a pass for a full movie. Use --mode full for the final render. Returns 0 on
success, 1 on a failed check or strict warning, 2 on setup/argument errors.
"""

from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import io
import json
from pathlib import Path
import re
import sys
import zlib

try:
    import numpy as np
    from PIL import Image
except ImportError as exc:
    raise SystemExit("Pillow and NumPy needed. Use the project's .work/py on PYTHONPATH.") from exc

SIZE = (1920, 1080)
FPS, TOTAL = 30, 2700
UI = {"Letter", "Survey", "Paper"}
PNG_END = b"\0\0\0\0IEND\xaeB\x60\x82"
DEFAULT = """
120 Dawn 240 Train 300 Glass 360 Fare 450 Name 540 Gate 600 Petals 720 Picture
810 Room 900 Meal 960 Night 1020 School 1080 Hall 1140 Lesson 1230 Library
1290 Shelf 1350 Letter 1440 Survey 1500 Sprint 1590 Football 1710 Hoops
1800 Lean 1860 Stairs 1950 Driving 2010 Climb 2085 Tree 2160 Window
2250 Valley 2310 Rain 2460 Friends 2580 Paper 2700 Final
"""


@dataclass(frozen=True)
class Cut:
    start: int
    end: int
    name: str


@dataclass
class Frame:
    index: int
    small: np.ndarray
    y: float
    sky: float
    black: float
    white: float
    sigma: float
    crc: int


def timeline(source):
    if not source:
        for base in Path(__file__).resolve().parents:
            p = base / "Unreal/Source/Ningliu/Film/TrailerFilm.inl"
            if p.is_file():
                source = p
                break
    if source:
        text = source.read_text(encoding="utf-8-sig")
        text = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
        rows = re.findall(r"\{\s*(\d+)\s*,\s*Take::(\w+)\s*,", text)
        rule = re.search(r"if\s*\(\s*!bFilmProof\s*\|\|([^{}]+?)\)\s*\{", text)
        stride = re.search(r"local\s*%\s*(\d+)\s*==\s*0", rule[1]) if rule else None
        if not stride or not re.search(r"FilmFrame\s*==\s*cut\.end\s*-\s*1", rule[1]):
            raise ValueError("Unrecognized proof rule in TrailerFilm.inl")
        step = int(stride[1])
        dense = set(re.findall(r"is\(Take::(\w+)\)", rule[1]))
        extra = set(map(int, re.findall(r"FilmFrame\s*==\s*(\d+)", rule[1])))
    else:
        rows = re.findall(r"(\d+)\s+(\w+)", DEFAULT)
        step, extra, dense = 15, {713}, {"Glass", "Climb"}
    cuts, start, proof = [], 0, set(extra)
    if not step or any(i >= TOTAL for i in extra):
        raise ValueError("Invalid proof rule")
    for end, name in rows:
        end = int(end)
        if end <= start or end > TOTAL:
            raise ValueError(f"Invalid cut at {end}")
        cuts.append(Cut(start, end, name))
        proof.update(range(start, end, 1 if name in dense else step))
        proof.add(end - 1)
        start = end
    if start != TOTAL:
        raise ValueError("Cut table must end at 2700")
    return cuts, proof, str(source or "built-in v1.0 table")


def ranges(ids):
    runs = []
    for i in sorted(set(ids)):
        if runs and i == runs[-1][1] + 1:
            runs[-1][1] = i
        else:
            runs.append([i, i])
    return ", ".join(f"{a:05}" if a == b else f"{a:05}-{b:05}" for a, b in runs)


def decode(item):
    index, path = item
    try:
        payload = path.read_bytes()
        if not payload.endswith(PNG_END):
            raise ValueError("truncated or missing final IEND")
        with Image.open(io.BytesIO(payload)) as im:
            if im.format != "PNG" or im.size != SIZE or getattr(im, "n_frames", 1) != 1:
                raise ValueError(f"{im.format} {im.size}, expected single PNG {SIZE}")
            im.verify()  # PNG chunk CRCs including IDAT. Reopen for full decoding.
        with Image.open(io.BytesIO(payload)) as im:
            im.load()
            # UE records straight RGB. Ignore alpha, including transparent viewport captures.
            hist = np.asarray(im.convert("L").histogram(), dtype=np.float64)
            small = np.asarray(im.convert("RGB").reduce(20), dtype=np.uint8)
        hist /= hist.sum()
        bins = np.arange(256, dtype=np.float64)
        y = float(hist @ bins)
        sigma = float(np.sqrt(hist @ ((bins - y) ** 2)))
        sky = float(small[:11].mean(axis=(0, 1)) @ [0.299, 0.587, 0.114])
        return Frame(
            index,
            small,
            y,
            sky,
            float(hist[:9].sum()),
            float(hist[247:].sum()),
            sigma,
            zlib.crc32(payload),
        )
    except Exception as exc:
        return f"{path.name}: {type(exc).__name__}: {exc}"


def delta(a, b):
    return float(np.abs(np.subtract(a, b, dtype=np.int16)).mean())


def diff(a, b):
    return delta(a.small, b.small)


def add(result, level, tag, lo, hi, detail):
    result["events"].append(dict(level=level, tag=tag, start=lo, end=hi, detail=detail))


def check_freeze(result, cut, seq, proof):
    # Validate both drift from anchor and motion from the previous frame.
    # A genuine slow dolly should not fail because successive deltas are small.
    if cut.name in UI:
        if cut.name == "Survey" and len(seq) > 1:
            left = [f for f in seq if f.index < cut.start + 58]
            right = [f for f in seq if f.index >= cut.start + 58]
            if left and right:
                score = diff(left[-1], right[-1])
                if score < 0.55:
                    add(
                        result,
                        "WARN",
                        "survey-no-change",
                        left[-1].index,
                        right[-1].index,
                        f"expected response near local frame 58; screen delta={score:.2f}",
                    )
                result["survey_response_delta"] = round(score, 2)
        return
    begin = 0
    for i in range(1, len(seq) + 1):
        if i < len(seq):
            now, prev = seq[i], seq[i - 1]
            if (
                now.index - prev.index <= (15 if proof else 1)
                and diff(prev, now) <= 0.26
                and diff(seq[begin], now) <= 0.62
            ):
                continue
        a, b = seq[begin], seq[i - 1]
        span = b.index - a.index + 1
        if span >= (31 if proof else 18) and i - begin >= 3:
            exact = len({f.crc for f in seq[begin:i]}) == 1
            add(
                result,
                "WARN" if proof or not exact else "ERROR",
                "static-samples" if proof else "freeze",
                a.index,
                b.index,
                f"{cut.name}, {i - begin} observations over {span / FPS:.2f}s; "
                + ("matching PNG CRC32" if exact else "nearly unchanged"),
            )
        begin = i


def check_flashes(result, cut, seq, proof):
    # A pulse returns to approximately the same exposure and scene. Never
    # compare across an edit, never classify a proof interval as a single frame.
    if proof:
        for a, b, c in zip(seq, seq[1:], seq[2:]):
            shift = b.y - 0.5 * (a.y + c.y)
            if (
                abs(shift) > 40.0
                and abs(c.y - a.y) < 18.0
                and diff(a, c) < 22.0
                and b.index - a.index <= 15
                and c.index - b.index <= 15
            ):
                add(
                    result,
                    "WARN",
                    "isolated-sample",
                    b.index,
                    b.index,
                    f"{cut.name}, Y {a.y:.1f} -> {b.y:.1f} -> {c.y:.1f}; duration unknown",
                )
        return
    i = 1
    while i < len(seq) - 1:
        prev = seq[i - 1]
        jump = seq[i].y - prev.y
        if abs(jump) >= 28:
            for j in range(i + 1, min(i + 7, len(seq))):
                after = seq[j]
                if after.index - prev.index != j - i + 1:
                    break
                pulse = [f.y - prev.y for f in seq[i:j]]
                if (
                    abs(after.y - prev.y) < min(16, abs(jump) * 0.45)
                    and all(p * jump > 0 and abs(p) >= 0.5 * abs(jump) for p in pulse)
                    and diff(prev, after) < max(22.0, abs(jump) * 0.64)
                ):
                    add(
                        result,
                        "WARN",
                        "bright-pulse" if jump > 0 else "dark-pulse",
                        seq[i].index,
                        seq[j - 1].index,
                        f"{cut.name}, Y {prev.y:.1f} -> {seq[i].y:.1f} -> {after.y:.1f}",
                    )
                    i = j
                    break
        i += 1


def check_cut(result, cut, frames, proof):
    start = cut.start
    prev, first = frames.get(start - 1), frames.get(start)
    ref, later = frames.get(start + 15), frames.get(start + 30)
    if not prev or not first:
        return
    change = diff(prev, first)
    result["cut_checks"] += 1
    if change < 0.45:
        add(
            result,
            "WARN" if proof or prev.crc != first.crc else "ERROR",
            "unchanged-cut",
            start - 1,
            start,
            f"{cut.name}, last/first delta={change:.2f}; old image or missed cut",
        )
    if not ref or not later:
        return
    # First few frames can retain most or part of an outgoing scene.
    # Compare informative pixels only (ignore similarly dark static margins).
    disparity = np.abs(prev.small.astype(np.int16) - ref.small).mean(axis=2)
    changed = disparity > 27.0
    suspects = []
    for j in range(1 if proof else 8):
        f = frames.get(start + j)
        if not f:
            continue
        old = diff(f, prev)
        new = diff(f, ref)
        if old < 0.45 and j == 0:
            continue
        matches = np.abs(f.small.astype(np.int16) - prev.small).mean(axis=2) < 5.0
        share = float((changed & matches).sum() / max(1, changed.sum()))
        if (old < 12 and old < new * 0.5 and new > 18) or (share > 0.29 and changed.mean() > 0.2):
            suspects.append((start + j, share))
    if suspects:
        add(
            result,
            "WARN",
            "possible-carry",
            suspects[0][0],
            suspects[-1][0],
            f"{cut.name}, peak old-scene match {max(s for _, s in suspects):.0%} of changed pixels",
        )
    # An old sky can survive even if all geometry is already correct.
    # The bright-to-night handoff in the original proof had *no* duplicate frame.
    sky_delta = abs(first.sky - ref.sky)
    release = abs(ref.sky - later.sky)
    head_mae = delta(first.small[:11], ref.small[:11])
    stable_mae = delta(ref.small[:11], later.small[:11])
    if (
        cut.name not in UI
        and sky_delta > 42.0
        and sky_delta > 2.3 * release
        and head_mae > 1.65 * stable_mae
        and abs(first.y - ref.y) > 12
    ):
        stop = start
        if not proof:
            while stop < start + 14 and stop + 1 in frames:
                f = frames[stop + 1]
                if abs(f.sky - ref.sky) < max(15.0, sky_delta * 0.20):
                    break
                stop += 1
        add(
            result,
            "WARN",
            "cut-exposure",
            start,
            stop,
            f"{cut.name}, upper fifth Y {first.sky:.1f}/{ref.sky:.1f}/{later.sky:.1f} at +0/15/30, "
            f"full Y {first.y:.1f}->{ref.y:.1f}; check sky/exposure at entry"
            + ("; transition duration unknown" if proof else ""),
        )
    if result.get("verbose"):
        result["cut_metrics"].append(
            dict(
                frame=start,
                name=cut.name,
                cut_delta=round(change, 2),
                upper_Y=[round(k.sky, 1) for k in (first, ref, later)],
                full_Y=[round(k.y, 1) for k in (first, ref, later)],
            )
        )


def audit(folder, cuts, proof_set, source, mode, workers, verbose):
    if not folder.is_dir():
        raise ValueError(f"Not a folder: {folder}")
    files, bad_names = {}, []
    for p in folder.iterdir():
        if not p.is_file() or not p.name.lower().startswith("frame_") or p.suffix.lower() != ".png":
            continue
        m = re.fullmatch(r"frame_(\d{5})\.png", p.name, flags=re.ASCII)
        if m:
            files[int(m[1])] = p
        else:
            bad_names.append(p.name)
    supplied = set(files)
    if mode == "auto":
        mode = (
            "proof"
            if supplied
            and len(supplied - proof_set) <= 3
            and len(supplied & proof_set) > len(supplied) / 2
            else "full"
        )
    proof = mode == "proof"
    expected = proof_set if proof else set(range(TOTAL))
    result = dict(
        folder=str(folder),
        mode=mode,
        source=source,
        total=TOTAL,
        expected=len(expected),
        found=len(files),
        decoded=0,
        resolution=list(SIZE),
        cuts=len(cuts),
        cut_checks=0,
        static_ui=[c.name for c in cuts if c.name in UI],
        events=[],
        notes=[],
        verbose=verbose,
        cut_metrics=[],
    )
    if bad_names:
        add(
            result,
            "ERROR",
            "naming",
            None,
            None,
            f"{len(bad_names)} noncanonical frame name(s): {', '.join(sorted(bad_names)[:8])}",
        )
    for label, ids in (("missing", expected - supplied), ("extra", supplied - expected)):
        if ids:
            add(result, "ERROR", label, min(ids), max(ids), f"{len(ids)} frame(s): {ranges(ids)}")
    frames = {}
    # Do not read arbitrary ancillary files in the recording folder.
    indices = sorted(supplied & set(range(TOTAL)))
    with ThreadPoolExecutor(max_workers=workers) as pool:
        for k, f in zip(indices, pool.map(decode, ((i, files[i]) for i in indices))):
            if isinstance(f, str):
                add(result, "ERROR", "corrupt", k, k, f)
                continue
            frames[k] = f
    result["decoded"] = len(frames)
    if frames:
        low = min(frames.values(), key=lambda a: a.y)
        high = max(frames.values(), key=lambda a: a.y)
        result["luma_extremes"] = [dict(frame=f.index, Y=round(f.y, 2)) for f in (low, high)]
    for kind, predicate in [
        ("black", lambda f: f.black >= 0.982 or f.y <= 4),
        ("white", lambda f: f.white >= 0.982 or f.y >= 251),
        ("flat", lambda f: 8 < f.y < 247 and f.sigma <= 0.85),
    ]:
        ids = [i for i, f in frames.items() if predicate(f)]
        if ids:
            add(result, "ERROR", kind, min(ids), max(ids), f"{len(ids)} frame(s): {ranges(ids)}")
    for cut in cuts:
        seq = [frames[k] for k in range(cut.start, cut.end) if k in frames]
        check_freeze(result, cut, seq, proof)
        check_flashes(result, cut, seq, proof)
        if cut.start:
            check_cut(result, cut, frames, proof)
    if proof:
        result["notes"].append(
            "Proof only: every 15 frames plus cut tails and the group still. "
            "No verdict on unrecorded frames or exact duration of a transient."
        )
    result["notes"].extend(
        [
            "Letter/Paper are static by design; Survey should visibly change at local 58. "
            "No UI exemption for blank frames, CRC failures or wrong dimensions.",
            "Shutter at 00712 is an audio cue; 00713 supplies the newspaper. "
            "There is no automatic exemption for a white frame at the shutter.",
            "Local sparks/dust at Window, rain and the moving ball against bright sky can change brightness. "
            "Review warnings in context. Cut-exposure measures the upper fifth, not a sky segmentation.",
            "Checks concern PNG pictures only, not lip sync, subject identity, pose quality, audio or encoding.",
        ]
    )
    return result


def report(result):
    print(f"{result['mode'].upper()}  {result['folder']}")
    print(f"timeline={result['source']}")
    print(
        f"1920x1080 @30 fps, expected={result['expected']} found={result['found']} "
        f"decoded={result['decoded']}  boundaries={result['cut_checks']}/{result['cuts'] - 1}"
    )
    if "luma_extremes" in result:
        print(
            "Scene mean Y min/max: "
            + ", ".join(f"{d['Y']:.2f} at {d['frame']:05}" for d in result["luma_extremes"])
        )
    if "survey_response_delta" in result:
        print(f"Survey response image delta: {result['survey_response_delta']:.2f}")
    for m in result["cut_metrics"]:
        print(
            f"  {m['frame']:05} {m['name']:<10} cut={m['cut_delta']:5.1f} "
            f"Y={m['full_Y']} upper={m['upper_Y']}"
        )
    for e in result["events"]:
        pos = "" if e["start"] is None else f"{e['start']:05}"
        if e["start"] != e["end"]:
            pos += f"-{e['end']:05}"
        print(f"{e['level']} {e['tag']} {pos} {e['detail']}")
    for s in result["notes"]:
        print("NOTE", s)
    print(f"{result['status']}  errors={result['errors']}  warnings={result['warnings']}")


def main():
    parser = argparse.ArgumentParser(
        description="Check 90-second UE trailer PNGs without modifying them."
    )
    parser.add_argument("folder", type=Path)
    parser.add_argument("--mode", choices=["auto", "proof", "full"], default="auto")
    parser.add_argument("--source", type=Path, help="TrailerFilm.inl; defaults to nearest project")
    parser.add_argument("--workers", type=int, choices=range(1, 9), default=4)
    parser.add_argument("--verbose", action="store_true", help="include every cut delta")
    parser.add_argument("--strict", action="store_true", help="make review warnings return code 1")
    parser.add_argument("--json", action="store_true", help="emit one JSON object on stdout")
    args = parser.parse_args()
    try:
        result = audit(args.folder, *timeline(args.source), args.mode, args.workers, args.verbose)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    result["errors"] = sum(e["level"] == "ERROR" for e in result["events"])
    result["warnings"] = len(result["events"]) - result["errors"]
    failed = bool(result["errors"] or (args.strict and result["warnings"]))
    result["status"] = "FAIL" if failed else "REVIEW" if result["warnings"] else "PASS"
    if args.json:
        print(json.dumps(result, ensure_ascii=True))
    else:
        report(result)
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
