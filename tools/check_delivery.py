"""Check game-audio sync in the scored, AAC-encoded 90 s trailer.

Run inside the project with Python, NumPy, SciPy, FFmpeg and check_trailer.py:
    python tools/check_delivery.py .work/trailer-final10 export.mp4
    python tools/check_delivery.py .work/trailer-final10 export.mp4 --music score.wav --strict --require-captions

The first video/audio streams must be 1920x1080 H.264 and stereo 48 kHz AAC.
--require-captions also looks for a zho mov_text track with subtitle data.
This does not check the text, its timing or any burned-in lettering.
The optional music input is the same unshifted 90 s score before level automation.
The script reads presentation timestamps, decodes audio in memory and never
writes a reference track. It does not validate shot content or speech timing.
"""

import argparse
from fractions import Fraction
from pathlib import Path
import re
import shutil
import subprocess
import sys

import numpy as np
from scipy.fft import irfft, next_fast_len, rfft
from scipy.ndimage import gaussian_filter1d, uniform_filter1d
from scipy.signal.windows import tukey


def project():
    here = Path(__file__).resolve()
    for root in here.parents:
        if (root / "tools/check_trailer.py").is_file():
            return root
    raise FileNotFoundError("Place this script in the project with tools/check_trailer.py")


ROOT = project()
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "tools"))
import check_trailer as native

RATE, FRAME = native.RATE, native.FRAME
SAMPLES = RATE * native.SECONDS
MAX_SHIFT = round(0.004 * RATE)  # 4 ms headroom around the unencoded event.
MIN_PEAK, MIN_SCORE = 7.0, 0.025


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def executable(name=None):
    if name:
        return name
    found = shutil.which("ffmpeg")
    if not found:
        local = ROOT / ".work/py/imageio_ffmpeg/binaries"
        found = next(iter(sorted(local.glob("ffmpeg*.exe"))), None)
    require(found, "FFmpeg not found. Use --ffmpeg PATH.")
    return str(found)


def ffmpeg(ff, args, data=None):
    proc = subprocess.run(
        [ff, "-nostdin", "-v", "error", "-xerror", *args],
        input=data,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if proc.returncode:
        raise ValueError(proc.stderr.decode("utf8", errors="replace").strip())
    return proc.stdout


def stream_headers(report):
    """Use FFmpeg's framecrc headers for copied streams, before any conversion."""
    return {
        (int(i), key): value.strip()
        for key, i, value in re.findall(r"^#([a-z_]+)\s+(\d+):[ \t]*(.*)$", report, re.MULTILINE)
    }


def check_caption_packets(report):
    """Input must be restricted to streams selected by FFmpeg's zho language tag."""
    headers = stream_headers(report)
    tracks = {
        i
        for (i, key), value in headers.items()
        if key == "codec_id" and value == "mov_text" and headers.get((i, "media_type")) == "subtitle"
    }
    require(tracks, "Expected a zho mov_text subtitle stream")
    # Empty MP4 timed-text samples contain only a two-byte zero length.
    for line in report.splitlines():
        if line and not line.startswith("#"):
            fields = line.split(",")
            if len(fields) >= 5 and int(fields[0]) in tracks and int(fields[4]) > 2:
                print("Captions: zho mov_text stream with subtitle data")
                return
    raise ValueError("No subtitle payload in zho mov_text stream")


def check_captions(ff, path):
    # FFmpeg applies both predicates to the same input stream. A Chinese
    # audio track or a different language's mov_text track cannot satisfy it.
    try:
        raw = ffmpeg(
            ff,
            ["-i", str(path), "-map", "0:s:m:language:zho", "-c", "copy", "-f", "framecrc", "pipe:1"],
        )
    except ValueError as exc:
        raise ValueError(f"Cannot read zho subtitle stream: {exc}") from exc
    check_caption_packets(raw.decode("utf-8", errors="replace"))


def check_packets(report, seconds=native.SECONDS):
    """framecrc reports packets in decode order. Compare sorted PTS, never DTS."""
    time_bases = {}
    packets = [[], []]
    for line in report.splitlines():
        tb = re.match(r"#tb (\d+):\s*(\d+/\d+)", line)
        if tb:
            time_bases[int(tb[1])] = Fraction(tb[2])
        if line and not line.startswith("#"):
            stream, _, pts, duration = (int(v) for v in line.split(",")[:4])
            packets[stream].append((pts, duration))
    headers = stream_headers(report)
    for stream, key, expected in (
        (0, "media_type", "video"),
        (0, "codec_id", "h264"),
        (0, "dimensions", "1920x1080"),
        (1, "media_type", "audio"),
        (1, "codec_id", "aac"),
        (1, "sample_rate", str(RATE)),
        (1, "channel_layout_name", "stereo"),
    ):
        actual = headers.get((stream, key))
        require(
            actual == expected, f"Stream {stream} {key}: expected {expected}, got {actual or 'unknown'}"
        )
    print(f"Streams: H.264 1920x1080, AAC {RATE} Hz stereo")
    require(len(packets[0]) == native.FPS * seconds and packets[1], "Wrong packet counts")
    require(0 in time_bases and 1 in time_bases, "Missing stream time base")
    video = sorted(packets[0])
    step = float(time_bases[0])
    max_error = max(abs(pts * step - i / native.FPS) for i, (pts, _) in enumerate(video))
    require(max_error <= 0.001, f"Nonuniform or offset video PTS ({max_error * 1000:.2f} ms)")
    require(abs(sum(video[-1]) * step - seconds) <= 0.001, "Unexpected final frame duration")
    # AAC can have an initial negative priming packet and trailing padding.
    audio = sorted(packets[1])
    step = float(time_bases[1]) * RATE
    start = audio[0][0] * step
    require(-1024.01 <= start <= 1.01, f"Unexpected AAC start ({start:+.1f} samples)")
    require(
        all(abs((p + d - q) * step) <= 1.01 for (p, d), (q, _) in zip(audio, audio[1:])),
        "AAC timestamp gap or overlap",
    )
    tail = sum(audio[-1]) * step - seconds * RATE
    require(-1.01 <= tail <= 1024.01, f"Unexpected AAC end ({tail:+.1f} samples)")
    print(
        f"PTS: {len(video)} frames, max video error {max_error * 1000:.3f} ms, "
        f"{len(audio)} AAC packets, trailing padding {tail:.0f} samples"
    )


def decode(ff, path):
    # Keep absolute timestamps. FFmpeg handles MP4's edit list and AAC pre-skip.
    # first_pts=0 preserves a genuinely late track by inserting leading silence.
    buf = ffmpeg(
        ff,
        [
            "-copyts",
            "-i",
            str(path),
            "-map",
            "0:a:0",
            "-af",
            f"aresample={RATE}:async=1:first_pts=0",
            "-ac",
            "1",
            "-ar",
            str(RATE),
            "-f",
            "f32le",
            "pipe:1",
        ],
    )
    result = np.frombuffer(buf, "<f4")
    require(SAMPLES <= len(result) <= SAMPLES + 1024, f"{path}: wrong decoded duration")
    require(np.isfinite(result).all(), f"{path}: invalid audio samples")
    return result[:SAMPLES].astype(float)


def anchors(folder):
    rate, raw = native.read_pcm(folder / "mix.wav")
    require(rate == RATE and len(raw) == SAMPLES, "Expected 90 s of 48 kHz game audio")
    peak = max(-float(raw.min()), float(raw.max())) / 32768.0
    require(0.0 < peak < 0.995, f"Silent or clipped recording (peak {peak:.4f})")
    game = native.mono(raw)
    log = folder.parent / "ue-logs" / (folder.name + ".log")
    if log.is_file():
        native.audit_log(log)
    cues = []
    for target, key, clip in native.references(native.sounds(), False):
        shift, r = native.match(game, target, clip)
        require(
            abs(shift) * 1000 <= native.LIMIT * RATE and r >= native.MIN_R,
            f"Game reference fails for {key}. Run check_trailer.py first.",
        )
        cues.append((target, key, clip, shift))
    require(len(cues) == 12, "Expected all twelve native sound events")
    return game, sorted(cues, key=lambda row: row[0])


def whitened_peak(mix, reference, start):
    """Band-limited, locally whitened correlation around a fixed game event.

    Return the lag in samples, peak height above the median in robust units
    and a normalized correlation. No shift is applied to the decoded audio.
    """
    pad = RATE // 10
    part = mix[start - pad : start + len(reference) + pad]
    n = next_fast_len(len(part) + len(reference) - 1)
    hz = np.arange(n // 2 + 1) * RATE / n
    band = (hz >= 125.0) & (hz <= 13800.0)

    def spectrum(x):
        bins = rfft(x * tukey(len(x), 0.03), n)
        power = gaussian_filter1d(abs(bins) ** 2, 38.0 * n / RATE)
        return bins[band] / np.sqrt(power[band] + max(1.0e-15, power.max() * 1.0e-6))

    a, b = spectrum(reference), spectrum(part)
    cross = np.zeros(len(hz), dtype=complex)
    cross[band] = a.conj() * b
    scores = irfft(cross, n)[: 2 * pad + 1]
    k = int(np.argmax(scores))
    med = np.median(scores)
    noise = 1.4826 * np.median(abs(scores - med))
    scale = 2.0 / n * np.sqrt(np.sum(abs(a) ** 2) * np.sum(abs(b) ** 2))
    return k - pad, (scores[k] - med) / max(noise, 1.0e-15), scores[k] / max(scale, 1.0e-15)


def music_residual(mix, music):
    # A short least-squares fit models ducking, never delay. The original
    # decode is always used for the timing check of the game track.
    gain = uniform_filter1d(mix * music, 4001) / np.maximum(uniform_filter1d(music**2, 4001), 1.0e-8)
    return mix - music * np.clip(gain, 0.0, 8.0)


def audit(game, cues, delivered, music=None, strict=False):
    residual = music_residual(delivered, music) if music is not None else delivered
    print("Frame     Cue        Native ms  Window ms   Total ms     Peak    Corr  Cue shift ms")
    failed, masked, shifts = [], [], []
    for target, key, clip, original in cues:
        center = target + original
        # First match the recorded game mix around this event. Adjacent
        # footsteps and ambience help resolve tonal cues under loud music.
        begin = center - 2048
        lag, strength, score = whitened_peak(delivered, game[begin : center + 14400], begin)
        total = original + lag
        shifts.append(lag)
        ok = (
            strength >= MIN_PEAK
            and score >= MIN_SCORE
            and abs(lag) <= MAX_SHIFT
            and abs(total) * 1000 <= native.LIMIT * RATE
        )
        # Also look for the isolated cue. A coherent event at a different
        # time must fail even if its surrounding ambience lines up.
        effect, z, r = whitened_peak(residual, clip, center)
        matched = True
        if z < 6.0 or r < 0.03:
            effect, r = native.match(residual, center, clip)
            if r < native.MIN_R:
                matched = False
                masked.append(key)
                ok &= not strict
        if matched:
            ok &= (
                abs(effect) <= MAX_SHIFT
                and abs(effect - lag) <= MAX_SHIFT
                and abs(effect + original) * 1000 <= native.LIMIT * RATE
            )
        evidence = f"{effect * 1000 / RATE:+8.3f}" if matched else "window only"
        if not ok:
            failed.append(key)
        print(
            f"{target / FRAME:6.1f}    {key:9}  {original * 1000 / RATE:+8.3f}   "
            f"{lag * 1000 / RATE:+8.3f}   {total * 1000 / RATE:+8.3f}   {strength:6.1f}  "
            f"{score:.3f}  {evidence}{'' if ok else ' FAIL'}"
        )
    if masked:
        print("No individual cue confirmation: " + ", ".join(masked))
    require(not failed, "Misaligned or insufficient evidence: " + ", ".join(failed))
    print(
        f"PASS {len(cues)}/12 game windows, {len(cues) - len(masked)}/12 individual cues, "
        f"max encoding shift {max(map(abs, shifts))} samples."
    )
    return shifts


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("work", type=Path, help="Original UE trailer directory containing mix.wav")
    parser.add_argument("mp4", type=Path, help="Finished MP4")
    parser.add_argument("--music", type=Path, help="Optional unshifted score WAV to model ducking")
    parser.add_argument("--strict", action="store_true", help="Require isolated cue matches as well")
    parser.add_argument(
        "--require-captions",
        action="store_true",
        help="Require a zho mov_text subtitle track with data",
    )
    parser.add_argument("--ffmpeg", help="FFmpeg executable")
    opts = parser.parse_args()
    try:
        ff = executable(opts.ffmpeg)
        game, cues = anchors(opts.work)
        report = ffmpeg(
            ff,
            [
                "-copyts",
                "-i",
                str(opts.mp4),
                "-map",
                "0:v:0",
                "-map",
                "0:a:0",
                "-c",
                "copy",
                "-f",
                "framecrc",
                "pipe:1",
            ],
        )
        check_packets(report.decode("utf-8", errors="replace"))
        if opts.require_captions:
            check_captions(ff, opts.mp4)
        track = decode(ff, opts.mp4)
        music = decode(ff, opts.music) if opts.music else None
        audit(game, cues, track, music, opts.strict)
    except (OSError, ValueError, EOFError) as exc:
        parser.exit(1, f"FAIL: {exc}\n")


if __name__ == "__main__":
    main()
