"""Cut the v1.4 gameplay film from two original, 30 fps Windows takes."""

import argparse
import hashlib
import os
import re
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Music/Semester"))
from score import RATE, synth

FPS = 30
SPF = RATE // FPS
# Every range is [in, out), in original frames. Preserve synchronous sound.
# The score is in 2-second bars. Finish the flight on the last downbeat.
EDIT = (
    (8, 0, 382),  # Leave the plaza before the steps
    (8, 405, 1020),
    (7, 0, 102),  # Free roam menu and sidearm
    (7, 103, 181),  # Both targets
    (7, 187, 262),  # Trunk
    (7, 263, 331),  # Wall
    (7, 337, 502),  # Two RPG hits, collapse, repair
    (7, 514, 619),  # Fire, recoil, response
    (7, 636, 786),  # Lift, fire three rockets and bank
    (8, 1020, 1080),  # Class photo
)
CHAPTERS = {
    0: "我的学期 · 社团招新",
    195: "午餐、配送和咖啡",
    547: "图书馆勤工",
    637: "课表、签到与期末考",
    997: "自由漫游 · 手枪和自动步枪",
    1320: "RPG 和修复",
    1485: "坦克与直升机",
    1740: "合影",
}
TOTAL = sum(end - start for _, start, end in EDIT)
if TOTAL != 60 * FPS:
    raise ValueError("The edit and music must end on the same bar.")


def audio(source, count):
    with wave.open(str(source / "mix.wav")) as stream:
        if stream.getparams()[:3] != (2, 2, RATE) or abs(stream.getnframes() - count * SPF) > SPF:
            raise ValueError(f"Audio length or sample format changed in {source}")
        data = np.frombuffer(stream.readframes(stream.getnframes()), "<i2").reshape((-1, 2))
        short = max(0, count * SPF - len(data))
        return np.pad(data, ((0, short), (0, 0))).astype(np.float64) / 32768


def assemble(tag, work):
    folder = work / "cut"
    folder.mkdir(exist_ok=True)
    mixes, inputs = {}, {}
    for reel, count in ((7, 787), (8, 1080)):
        stem = f"tour-{tag}-{reel}"
        inputs[reel] = ROOT / ".work" / stem
        log = (ROOT / ".work/ue-logs" / f"{stem}.log").read_text("utf8", errors="replace")
        if f"N219 TOUR COMPLETE {reel} frames={count}" not in log or "N219 TOUR BAD" in log:
            raise ValueError("Missing gameplay verification for " + stem)
        if len(list(inputs[reel].glob("frame_*.png"))) != count:
            raise ValueError("Unexpected frame count for " + stem)
        mixes[reel] = audio(inputs[reel], count)

    mix = np.zeros((TOTAL * SPF, 2))
    fade = np.linspace(0, 1, 144)[:, None]
    head = 0
    for reel, start, end in EDIT:
        for frame in range(start, end):
            src = inputs[reel] / f"frame_{frame:05}.png"
            dest = folder / f"frame_{head + frame - start:05}.png"
            if not dest.exists():
                os.link(src, dest)
            elif not dest.samefile(src):
                raise ValueError("Choose a clean edit folder. Different take at " + str(dest))
        clip = mixes[reel][start * SPF : end * SPF].copy()
        clip[: len(fade)] *= fade
        clip[-len(fade) :] *= fade[::-1]
        mix[head * SPF : (head + end - start) * SPF] = clip * (2.12 if reel == 8 else 1.83)
        head += end - start
    # Make room for action sound and keep 32-bit precision up to the limiter.
    theme = synth()
    level = np.interp(
        np.arange(len(mix)) / RATE, (0, 33.9, 34.3, 57.8, 58.1), (1.23, 1.23, 0.94, 0.94, 1.28)
    )
    mix += theme * level[:, None]
    mix[-RATE // 2 :] *= np.linspace(1, 0, RATE // 2)[:, None]
    wavfile.write(work / "sound.wav", RATE, mix.astype("float32"))
    lines = [";FFMETADATA1", "title=宁六路 219 号 · 我的学期 v1.4.0", "artist=宁六路 219 号"]
    for i, (first, title) in enumerate(CHAPTERS.items()):
        last = [*CHAPTERS, TOTAL][i + 1]
        lines += ["[CHAPTER]", f"TIMEBASE=1/{FPS}", f"START={first}", f"END={last}", "title=" + title]
    (work / "chapters.ffmeta").write_text("\n".join(lines) + "\n", "utf8")


def timecode(frame):
    t = round(frame * 100 / FPS)
    return f"0:{t // 6000:02}:{t // 100 % 60:02}.{t % 100:02}"


def labels(work):
    # Only exterior and gameplay shots have room for titles. Keep the
    # actual timetable, grades, phone and repair panels fully readable.
    lines = [
        """[Script Info]
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 1080
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Tour,Microsoft YaHei,45,&H00EDFAFE,&H00FFFFFF,&H00241809,&H76000000,-1,0,0,0,100,100,1,0,1,0,0,7,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"""
    ]
    ink, paper, mint, yellow = "291A09", "EFF9FC", "C7F796", "56ACFF"

    def add(a, b, x, y, value, color, style, depth=2):
        pos = rf"{x - 18},{y},{x},{y},0,155"
        tag = rf"{{\an7\move({pos})\fad(96,80)\1c&H{color}&{style}}}"
        lines.append(f"Dialogue: {depth},{timecode(a)},{timecode(b)},Tour,,0,0,0,,{tag}{value}")

    def box(a, b, x, y, width, height, color, depth=0):
        shape = f"m 0 0 l {width} 0 {width} {height} 0 {height}"
        add(a, b, x, y, shape, color, r"\p1\alpha&H0C&", depth)

    def caption(a, b, label, copy, width, y=837, accent=mint):
        box(a, b, 68, y, width, 82, ink)
        box(a, b, 68, y, 82, 82, accent, 1)
        add(a, b, 92, y + 11, label, ink, r"\fs51")
        add(a, b, 175, y + 16, copy, paper, r"\fs43")

    box(0, 60, 75, 86, 552, 193, ink)
    box(0, 60, 75, 86, 9, 193, mint, 1)
    add(0, 60, 115, 110, "宁六路 219 号    /    v1.4.0", mint, r"\fs34\fsp2")
    add(0, 60, 111, 146, "我的学期", paper, r"\fs94\fsp5")
    caption(150, 195, "4", "跑团招新，操场见", 506)
    caption(195, 240, "2", "红星小屋点个餐", 465)
    caption(360, 382, "3", "去送餐", 292)
    caption(457, 502, "2", "顺路带一杯拿铁", 465)
    caption(637, 682, "1", "进教室，赶晚课", 465)
    # The in-game menu lists all five keys in a single row.
    for x, y, w, h in ((183, 579, 731, 4), (183, 638, 731, 4), (183, 582, 4, 58), (910, 582, 4, 58)):
        box(997, 1041, x, y, w, h, yellow)
    add(997, 1041, 616, 108, "F5   ›   Q    选装备", yellow, r"\fs32")
    caption(1041, 1099, "6", "云雀手枪", 332, 209, yellow)
    caption(1099, 1177, "7", "阵风自动步枪", 421, 209, yellow)
    caption(1177, 1252, "7", "打断树干", 332, 209, yellow)
    caption(1252, 1320, "7", "击穿外墙", 332, 209, yellow)
    caption(1320, 1456, "8", "雷鸣 RPG", 358, 209, yellow)
    caption(1485, 1590, "9", "岩隼坦克", 332, 209, yellow)
    caption(1590, 1685, "−", "海燕直升机", 382, 209, yellow)
    box(1740, 1800, 635, 914, 650, 101, ink)
    box(1740, 1800, 635, 914, 9, 101, mint, 1)
    add(1740, 1800, 670, 934, "宁六路 219 号", paper, r"\fs51\fsp1")
    add(1740, 1800, 1001, 943, "我的学期    v1.4.0", mint, r"\fs34")
    (work / "titles.ass").write_text("\n".join(lines) + "\n", "utf8")


def verify(ffmpeg, output):
    cmd = [
        ffmpeg,
        "-v",
        "info",
        "-hide_banner",
        "-nostdin",
        "-xerror",
        "-i",
        str(output),
        "-af",
        "ebur128=peak=true:framelog=verbose",
        "-f",
        "null",
        "-",
    ]
    result = subprocess.run(cmd, check=False, stderr=subprocess.PIPE)
    log = result.stderr.decode("utf8", "replace")
    for token in ("1920x1080", "30 fps", "48000 Hz, stereo", "00:01:00.00", "Video: h264", "Audio: aac"):
        if token not in log:
            raise RuntimeError(f"Unexpected stream format. Missing {token}")
    frames = re.findall(r"frame=\s*(\d+)", log)
    if (
        result.returncode
        or not frames
        or int(frames[-1]) != TOTAL
        or len(re.findall(r"Chapter #0:\d+:", log.split("Output #", 1)[0])) != len(CHAPTERS)
    ):
        raise RuntimeError(log[-1200:])
    volume = float(re.findall(r"I:\s+(-?[\d.]+) LUFS", log)[-1])
    peak = float(re.findall(r"Peak:\s+(-?[\d.]+) dBFS", log)[-1])
    print(f"Checked {TOTAL} frames, {len(CHAPTERS)} chapters. {volume} LUFS. Peak {peak} dBTP.")
    if not (-24 < volume < -13 and -6 < peak < -1):
        raise RuntimeError("Review the mix before sharing.")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("tag")
    p.add_argument("--ffmpeg", default="ffmpeg")
    p.add_argument("--out", type=Path)
    p.add_argument("--verify", action="store_true")
    args = p.parse_args()
    if not re.fullmatch(r"[\w-]+", args.tag):
        p.error("Use the capture tag only.")
    key = hashlib.sha256(str(EDIT).encode("ascii")).hexdigest()[:10]
    work = ROOT / ".work" / f"semester-edit-{args.tag}-{key}"
    output = (args.out or work / "Ningliu219-v1.4.0-Gameplay.mp4").resolve()
    if not args.verify:
        if output.exists():
            p.error("The output file already exists. Choose another --out.")
        work.mkdir(exist_ok=True)
        labels(work)
        assemble(args.tag, work)
        cmd = [
            args.ffmpeg,
            "-hide_banner",
            "-nostdin",
            "-xerror",
            "-n",
            "-framerate",
            "30",
            "-i",
            "cut/frame_%05d.png",
            "-i",
            "sound.wav",
            "-i",
            "chapters.ffmeta",
            "-map",
            "0:v",
            "-map",
            "1:a",
            "-map_metadata",
            "2",
            "-map_chapters",
            "2",
            "-vf",
            "ass=titles.ass,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p",
            "-af",
            "alimiter=limit=0.76:attack=4:release=90:latency=1:level=0,atrim=end_sample=2880000",
            "-c:v",
            "libx264",
            "-crf",
            "15",
            "-preset",
            "medium",
            "-threads:v",
            "8",
            "-g",
            "60",
            "-colorspace",
            "bt709",
            "-color_primaries",
            "bt709",
            "-color_trc",
            "bt709",
            "-c:a",
            "aac",
            "-b:a",
            "256k",
            "-movflags",
            "+faststart",
            str(output),
        ]
        with (work / "encode.log").open("wb") as log:
            subprocess.run(cmd, cwd=work, check=True, stdout=log, stderr=log)
    verify(args.ffmpeg, output)
    print(output)


if __name__ == "__main__":
    main()
