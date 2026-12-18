"""Verify the deterministic free-roam take against its own Win64 log and mixer."""
import argparse
from array import array
from pathlib import Path
import math
import re
import sys
import wave

FPS, SECONDS, RATE = 30, 72, 48000
SAMPLES = 2 * RATE // FPS


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def check_audio(path):
    with wave.open(str(path), "rb") as sound:
        require((sound.getframerate(), sound.getnchannels(), sound.getsampwidth()) == (RATE, 2, 2),
                "Expected the stereo 48 kHz PCM take")
        require(sound.getnframes() == RATE * SECONDS, "Audio and video lengths differ")
        pcm = array("h", sound.readframes(sound.getnframes()))
        if sys.byteorder != "little":
            pcm.byteswap()
    peak = max(abs(min(pcm)), max(pcm))
    require(2400 < peak < 32767, "Invalid or clipped signal")
    power = [sum(x * x for x in pcm[n:n + SAMPLES]) / SAMPLES for n in range(0, len(pcm), SAMPLES)]
    for n in range(0, len(power), FPS):
        require(sum(power[n:n + FPS]) > 500 * FPS, f"Silent second at {n // FPS}")
    # In-game sound is queued on the same tick as each press. Verify all
    # eleven onsets to within one video frame, including the last salvo.
    cues = (201, 244, 287, 335, 594, 675, 755, 836, 1276, 1358, 1742)
    for n in cues:
        earlier = sum(power[n - 5:n - 1]) / 4
        require(max(power[n - 1:n + 2]) > earlier * 3.0, f"Check audio onset at frame {n}")
    print(f"{len(power)} audio frames, {len(cues)} onsets, peak {20 * math.log10(peak / 32768):.1f} dBFS")


def check_game(log):
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    require(not re.search(r"Fatal error|: Error:|Ensure condition failed|N219 KIT BAD", text), "See game errors")
    for i in range(6):
        require(re.search(rf"N219 REEL \d+ gear={i} ", text), f"Missing equipment {i}")
    require(re.search(r"N219 REEL 9[01]0 gear=3 .* cuts=4 ", text), "Missing collapse")
    require(re.search(r"N219 REEL 1020 gear=3 .* cuts=0 ", text), "Missing repair")
    final = re.search(r"N219 KIT FILM COMPLETE (\d+) shots=(\d+) strikes=(\d+) booms=(\d+) reloads=(\d+) height=([\d.]+)", text)
    require(final and int(final[1]) == FPS * SECONDS, "Take was not completed")
    require(int(final[2]) >= 30 and int(final[3]) >= 8 and int(final[4]) >= 10 and
            int(final[5]) >= 6 and float(final[6]) >= 45, "Incomplete actions")
    print(final[0])


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("--log", required=True, type=Path)
    args = parser.parse_args()
    check_game(args.log)
    check_audio(args.folder / "mix.wav")
