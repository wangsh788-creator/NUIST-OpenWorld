"""Assemble one playable chaptered MP4 from seven packaged gameplay takes.

Use --part 1 etc. to prep clips while later reels render. By default the
entire cut is made at once. Reusing work requires the same take and sources.
"""

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import wave
from array import array
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Music" / "CampusTour"))
from score import score

FPS = 30
SAMPLES = 1600
CHAPTERS = (
    "新生报到与电动车",
    "三种进校方式",
    "宿舍、课堂和校园小报",
    "通勤与自由探索",
    "球场与跑道",
    "冲突与追捕",
    "装备、破坏与飞行",
)
# Use the film's own cut definitions. Do not guess timings from frame files.
SCRIPT = (ROOT / "Unreal/Source/Ningliu/Film/Tour.h").read_text("utf8")
CUTS = [{} for _ in range(8)]
LENGTH = [0] * 8
for n, name, count, scene in re.findall(r'\{(\d), (\w+), (\d+), TEXT\("(.*?)"\)', SCRIPT):
    i = int(n)
    if i >= len(CUTS):  # Later update reels have their own edit.
        continue
    CUTS[i][name] = (LENGTH[i], LENGTH[i] + int(count), scene)
    LENGTH[i] += int(count)
lengths = LENGTH[1:]
third = lengths[1] // 3
lengths[1] = third
if any(end - start != third for start, end, _ in CUTS[2].values()) or len(CUTS[2]) != 3:
    raise ValueError("The gate views must have equal duration")
TOTAL = sum(lengths)
# Scene labels occupy space away from controls, timers and feedback.
# Menus with legible page titles and the three live timing bars stand alone.
TITLES = {
    1: [
        ("Welcome", "Welcome", "v1.3.1  ·  实机演示", 74),
        ("Train", "Doors", "乘坐 S8 到校", 85),
        ("Unlock", "Lean", "扫码开锁，骑车出发", 78),
        ("Park", "Lost", "停车与找车", 78),
    ],
    2: [],
    3: [
        ("Home", "Dinner", "住进 219，约室友吃饭", 86),
        ("Hall", "Chalk", "从连廊走进教室", 86),
        ("Portrait", "Portrait", "气象楼前合影", 126),
    ],
    4: [
        ("Queue", "Passenger", "乘坐 E1 东苑环线", 82),
        ("Street", "Street", "驾驶校园小公交", 80),
        ("Drive", "Drive", "开车穿过文畅通道", 78),
        ("Impact", "Impact", "撞击与回弹", 80),
        ("Vault", "Swim", "翻越围栏，入水游泳", 80),
        ("Air", "Rain", "自由飞行与天气切换", 79),
    ],
    5: [
        ("Dash", "Lap", "百米起跑与跑道计时", 82),
        ("Dribble", "Slalom", "自由带球与绕桩", 81),
        ("Penalty", "Penalty", "点球挑战", 80),
        ("Basket", "Basket", "投一记三分", 80),
    ],
    6: [
        ("Brawl", "Brawl", "徒手冲突", 852),
        ("Escape", "Escape", "骑车脱身  ·  拉开超过 100 米", 850),
    ],
    7: [
        ("Pistol", "Pistol", "手枪命中", 834),
        ("Range", "Range", "步枪与浮靶挑战", 79),
        ("Trunk", "Facade", "集中命中树干和外墙", 79),
        ("Rocket", "Rocket", "RPG 破坏与建筑修复", 80),
        ("Armor", "Armor", "驾驶坦克与炮塔瞄准", 845),
        ("Fly", "Fly", "直升机起飞", 84),
    ],
}


def require(condition, reason):
    if not condition:
        raise RuntimeError(reason)


def invoke(command, log):
    with log.open("wb") as stream:
        result = subprocess.run(command, check=False, stdout=stream, stderr=stream)
    if result.returncode:
        raise RuntimeError(log.read_text("utf8", errors="replace")[-1900:])


def timestamp(frame):
    units = round(100 * frame / FPS)
    return f"0:{units // 6000:02d}:{units // 100 % 60:02d}.{units % 100:02d}"


def subtitles(i, path):
    lines = [
        """[Script Info]
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 1080
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Label,Microsoft YaHei,37,&H00E8F8FF,&H00FFFFFF,&H001C1608,&H87000000,-1,0,0,0,100,100,1,0,1,0,0,5,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"""
    ]
    for first, last, copy, y in TITLES[i]:
        t0, t1 = CUTS[i][first][0], CUTS[i][last][1]
        if first == "Fly":
            t1 = t0 + 89
        if first == "Escape":
            t0 += 94
            t1 -= 49
        caption = f"0{i}  /  {copy}"
        width = int(sum(20 if ord(c) < 128 else 39 for c in caption)) + 44
        left = int(960 - width / 2)

        def event(layer, text, start=t0, end=t1):
            lines.append(f"Dialogue: {layer},{timestamp(start)},{timestamp(end)},Label,,0,0,0,,{text}")

        event(
            0,
            r"{\an7\pos(LEFT,TOP)\fad(120,120)\p1\1c&H261806&\alpha&H19&}".replace(
                "LEFT", str(left)
            ).replace("TOP", str(y - 36))
            + f"m 0 0 l {width} 0 {width} 72 0 72",
        )
        event(
            1,
            r"{\pos(960,"
            + str(y)
            + r")\fad(120,120)\1c&H53ACFF&}0"
            + str(i)
            + r"{\1c&HBCB097&}  /  {\1c&HE8F8FF&}"
            + copy,
        )
    path.write_text("\n".join(lines) + "\n", "utf8")


def validate_raw(folder, log, part):
    text = log.read_text("utf8", errors="replace")
    require(
        f"N219 TOUR COMPLETE {part} frames={LENGTH[part]}" in text, f"Missing finish marker in {log}"
    )
    require(not re.search("Fatal error|: Error:|Ensure condition failed", text), f"Game error in {log}")
    for a, b, scene in CUTS[part].values():
        require(f" {scene} frames {a}-{b - 1} " in text, f"Missing scene {scene}")
    if part == 6:
        require("已甩开民警" in text and "here=1" in text, "Chase or escape missing")
    frames = sorted(folder.glob("frame_*.png"))
    require(len(frames) == LENGTH[part], f"Unexpected frame count in {folder}")
    for index, path in enumerate(frames):
        require(
            path.name == f"frame_{index:05d}.png" and path.stat().st_size > 4000, f"Bad frame {index}"
        )
    with wave.open(str(folder / "mix.wav")) as source:
        require(source.getparams()[:3] == (2, 2, 48000), "Stereo 48 kHz PCM expected")
        require(abs(source.getnframes() - SAMPLES * LENGTH[part]) <= SAMPLES, "Mixer length mismatch")
        pcm = array("h", source.readframes(source.getnframes()))
        if sys.byteorder != "little":
            pcm.byteswap()
        require(1000 < max(max(pcm), -min(pcm)) < 32767, "Silent or clipped take")
    return text


def make_part(ff, tag, work, part):
    src = Path(".work") / f"tour-{tag}-{part}"
    log = Path(".work/ue-logs") / (src.name + ".log")
    session = validate_raw(src, log, part)
    name = f"chapter-{part}"
    video, audio = work / (name + ".mp4"), work / (name + ".wav")
    labels = work / (name + ".ass")
    subtitles(part, labels)
    identity = (
        SCRIPT
        + session
        + labels.read_text("utf8")
        + Path(__file__).read_text("utf8")
        + str((src / "mix.wav").stat().st_mtime_ns)
    )
    token = hashlib.sha256(identity.encode()).hexdigest()
    proof = work / (name + ".fingerprint")
    if proof.exists() and video.exists() and audio.exists() and proof.read_text("utf8") == token:
        print("Using verified", video, flush=True)
        return
    print("Preparing", video, flush=True)
    frames = lengths[part - 1]
    samples = frames * SAMPLES
    picture = ["-framerate", str(FPS), "-i", str(src / "frame_%05d.png")]
    cmd = [ff, "-nostdin", "-hide_banner", "-xerror", "-y"]
    if part == 2:
        inputs = []
        chain = []
        for window in range(3):
            inputs.extend(["-start_number", str(window * third), "-t", str(third / FPS), *picture])
            chain.append(f"[{window}:v]crop=640:1080:640:0,setpts=PTS-STARTPTS[v{window}]")
            chain.append(
                f"[3:a]atrim=start_sample={window * samples}:end_sample={(window + 1) * samples},"
                f"asetpts=PTS-STARTPTS[a{window}]"
            )
        chain.append(
            "[v0][v1][v2]hstack=inputs=3:shortest=1,"
            "drawbox=x=637:y=0:w=6:h=ih:c=0x061826:t=fill,"
            "drawbox=x=1277:y=0:w=6:h=ih:c=0x061826:t=fill[cut]"
        )
        chain.append("[a0][a1][a2]amix=inputs=3:weights='1.0 1.0 0.85':normalize=1[mix]")
    else:
        inputs = picture
        end = f",fade=out:st={(frames - 17) / FPS}:d={17 / FPS}" if part == 7 else ""
        chain = [f"[0:v]ass={labels.as_posix()}{end}[cut]", "[1:a]anull[mix]"]
    chain.append("[cut]scale=out_color_matrix=bt709:out_range=tv,format=yuv420p[colour]")
    chain.append(
        f"[mix]apad=whole_len={samples},atrim=end_sample={samples},"
        f"afade=t=in:ns=320,afade=t=out:ss={samples - 800}:ns=800[clean]"
    )
    invoke(
        [
            *cmd,
            *inputs,
            "-i",
            str(src / "mix.wav"),
            "-filter_complex",
            ";".join(chain),
            "-map",
            "[colour]",
            "-frames:v",
            str(frames),
            "-c:v",
            "libx264",
            "-threads",
            "8",
            "-preset",
            "fast",
            "-crf",
            "16.5",
            "-g",
            "60",
            "-profile:v",
            "high",
            "-colorspace",
            "bt709",
            "-color_primaries",
            "bt709",
            "-color_trc",
            "bt709",
            "-video_track_timescale",
            "30000",
            "-an",
            str(video),
            "-map",
            "[clean]",
            "-c:a",
            "pcm_s16le",
            str(audio),
        ],
        work / (name + ".log"),
    )
    with wave.open(str(audio)) as src:
        require(src.getnframes() == samples, f"Audio length incorrect in {audio}: {src.getnframes()}")
    proof.write_text(token, "utf8")


def describe(work):
    lines = [
        ";FFMETADATA1",
        "title=宁六路 219 号  ·  全玩法实机演示  ·  v1.3.1",
        "comment=Windows 实机画面，游戏内回放预设操作后剪辑，镜头与原声来自游戏。",
    ]
    start = 0
    for index, length in enumerate(lengths):
        finish = start + length
        lines.extend(
            (
                "[CHAPTER]",
                "TIMEBASE=1/30",
                f"START={start}",
                f"END={finish}",
                f"title={CHAPTERS[index]}",
            )
        )
        print(f"{start / FPS:6.2f}  {CHAPTERS[index]}", flush=True)
        start = finish
    (work / "tour.ffmeta").write_text("\n".join(lines) + "\n", "utf8")
    (work / "chapters.txt").write_text(
        "".join(f"file 'chapter-{i}.mp4'\n" for i in range(1, 8)), "utf8"
    )


def finish(ff, work, output):
    describe(work)
    score(lengths, work / "theme.wav")
    # Preserve the stereo effects, with one concerted cut for the three
    # gate feeds. The instrumental sits below foreground movement and cues.
    inputs, chain = [], []
    for i in range(1, 8):
        inputs.extend(["-i", str(work / f"chapter-{i}.wav")])
        gain = (8.5, 11, 6, 9.5, 9, 9, 6)[i - 1]
        chain.append(f"[{i}:a]volume={gain}dB[scene{i}]")
    chain.append("".join(f"[scene{i}]" for i in range(1, 8)) + "concat=n=7:v=0:a=1[game]")
    chain.append("[8:a]volume=-6dB[theme]")
    chain.append(
        "[game][theme]amix=inputs=2:duration=first:normalize=0,"
        "alimiter=limit=0.76:attack=4:release=90:latency=1:level=0,"
        f"afade=t=out:st={TOTAL / FPS - 0.68}:d=0.68,atrim=end_sample={TOTAL * SAMPLES}[sound]"
    )
    invoke(
        [
            ff,
            "-nostdin",
            "-hide_banner",
            "-xerror",
            "-n",
            "-f",
            "concat",
            "-safe",
            "0",
            "-i",
            str(work / "chapters.txt"),
            *inputs,
            "-i",
            str(work / "theme.wav"),
            "-i",
            str(work / "tour.ffmeta"),
            "-filter_complex",
            ";".join(chain),
            "-map",
            "0:v:0",
            "-map",
            "[sound]",
            "-map_metadata",
            "9",
            "-map_chapters",
            "9",
            "-c:v",
            "copy",
            "-c:a",
            "aac",
            "-b:a",
            "224k",
            "-ar",
            "48000",
            "-movflags",
            "+faststart",
            str(output),
        ],
        work / "assemble.log",
    )
    verify(ff, work, output)


def verify(ff, work, output):
    report = work / "decode.log"
    checks = work / "frames.md5"
    invoke(
        [
            ff,
            "-nostdin",
            "-hide_banner",
            "-xerror",
            "-y",
            "-i",
            str(output),
            "-map",
            "0:v:0",
            "-f",
            "framemd5",
            str(checks),
            "-map",
            "0:a:0",
            "-af",
            "ebur128=peak=true:framelog=verbose",
            "-f",
            "null",
            "-",
        ],
        report,
    )
    text = report.read_text("utf8", errors="replace")
    require("1920x1080" in text and "30 fps" in text and "48000 Hz, stereo" in text, "Format mismatch")
    require(text.split("Stream mapping:")[0].count("Chapter #") == 7, "Missing chapters")
    duration = re.search(r"Duration: (\d+):(\d+):([\d.]+)", text)
    require(
        duration
        and abs(sum(float(n) * k for n, k in zip(duration.groups(), (3600, 60, 1))) - TOTAL / FPS)
        < 0.05,
        "Length mismatch",
    )
    hashes = [
        row.split(",")[-1].strip() for row in checks.read_text().splitlines() if row.startswith("0,")
    ]
    require(len(hashes) == TOTAL and len(set(hashes)) > TOTAL * 0.78, "Frame count or motion failed")
    level = float(re.findall(r"I:\s+([-\d.]+) LUFS", text)[-1])
    peak = float(re.findall(r"Peak:\s+([-\d.]+) dBFS", text)[-1])
    require(-25 < level < -12 and peak < -0.7, f"Audio outside target {level} LUFS / {peak} dBTP")
    print(
        f"{len(hashes)} frames, {len(set(hashes))} unique. {TOTAL / FPS}s. {level} LUFS, {peak} dBTP."
    )
    print(output, hashlib.sha256(output.read_bytes()).hexdigest(), flush=True)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("tag", help="Same tag as tour-record.ps1")
    p.add_argument("--ffmpeg", default=shutil.which("ffmpeg"))
    p.add_argument("--part", nargs="+", type=int, choices=range(1, 8))
    p.add_argument("--out", type=Path)
    p.add_argument("--verify", action="store_true")
    args = p.parse_args()
    require(re.fullmatch(r"[A-Za-z0-9_-]+", args.tag), "Invalid take")
    require(args.ffmpeg, "Supply --ffmpeg or install it on PATH")
    os.chdir(ROOT)
    work = Path(".work") / ("tour-edit-" + args.tag)
    work.mkdir(exist_ok=True, parents=True)
    output = args.out or (work / "Ningliu219-v1.3.1-Gameplay.mp4")
    if args.verify:
        verify(args.ffmpeg, work, output)
        return
    for part in args.part or range(1, 8):
        make_part(args.ffmpeg, args.tag, work, part)
    if not args.part:
        require(not output.exists(), "Choose a new --out to keep the previous master")
        finish(args.ffmpeg, work, output)


if __name__ == "__main__":
    main()
