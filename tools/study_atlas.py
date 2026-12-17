"""Original lesson diagrams, chalk drawings and lectern inlays.

Run with Python, Pillow, NumPy and Windows system fonts. The game needs only
the generated RGB atlas. No photographs, external diagrams or font binaries.
"""

import argparse
from functools import lru_cache
from math import atan2, cos, pi, sin
import os
from pathlib import Path
import shutil
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONTS = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"


@lru_cache(maxsize=120)
def face(size, font):
    return ImageFont.truetype(
        str(FONTS / ("simkai.ttf", "msyhbd.ttc", "consola.ttf", "consolab.ttf", "msyh.ttc")[font]), size
    )


def label(d, x, y, s, size, color, font=0, anchor="lm", limit=999):
    s = s.replace("−", "-")
    while size > 9 and d.textlength(s, font=face(size, font)) > limit:
        size -= 1
    # The Kaiti font omits superscripts. Typeset them on the same baseline.
    if anchor == "lm" and any(c in "²⁸₁₃" for c in s):
        for c in s:
            sub = c in "₁₃"
            n = round(0.66 * size) if sub or c in "²⁸" else size
            y0 = y + (size * 0.21 if sub else -size * 0.39 if c in "²⁸" else 0)
            digit = c.translate(str.maketrans("²⁸₁₃", "2813"))
            d.text((x, y0), digit, font=face(n, font), fill=color, anchor="lm")
            x += d.textlength(digit, font=face(n, font))
        return
    d.text((x, y), s, font=face(size, font), fill=color, anchor=anchor)


def stroke(d, pts, color, w=3):
    d.line([(round(x), round(y)) for x, y in pts], fill=color, width=w, joint="curve")


def arrow(d, p, q, ink, w=3, tip=12):
    stroke(d, [p, q], ink, w)
    a = atan2(q[1] - p[1], q[0] - p[0])
    stroke(
        d,
        [
            q if i == 0 else (q[0] - tip * cos(a + i * 0.45), q[1] - tip * sin(a + i * 0.45))
            for i in (-1, 0, 1)
        ],
        ink,
        w,
    )


def ring(d, x, y, r, ink, w=2, fill=None):
    d.ellipse((x - r, y - r, x + r, y + r), fill=fill, outline=ink, width=w)


LESSONS = [
    (
        "天气学",
        "等压线与气压梯度",
        "Δp = 4 hPa",
        "Δs = 80 km",
        "两条等压线越密，气压梯度越大。",
        "读图时先找低压中心",
        "SYNOPTIC METEOROLOGY",
    ),
    (
        "数据结构",
        "二叉搜索树",
        "42 > 26 > 12",
        "find(31)   42 → 26 → 31",
        "中序遍历的结果是什么？",
        "从根结点开始查找",
        "BINARY SEARCH TREE",
    ),
    (
        "高等数学",
        "切线与导数",
        "f(x) = x²",
        "f ′(1) = 2",
        "过点 (1, 1) 的切线为 y = 2x − 1",
        "曲线上一点的变化率",
        "DIFFERENTIAL CALCULUS",
    ),
    (
        "信号分析",
        "时域里的正弦波",
        "u(t) = A sin(2πft)",
        "T = 1 / f",
        "频率增加一倍，周期如何变化？",
        "周期、频率与振幅",
        "SIGNAL ANALYSIS",
    ),
    (
        "雷达气象",
        "脉冲与回波",
        "R = c Δt / 2",
        "Δt = 200 μs",
        "取 c ≈ 3 × 10⁸ m/s，目标有多远？",
        "回波定位与距离圈",
        "RADAR METEOROLOGY",
    ),
    (
        "程序设计",
        "入栈与出栈",
        "push(8)   push(3)",
        "pop()  →  3",
        "执行一次出栈后，哪个元素在栈顶？",
        "后进先出的数据结构",
        "STACK OPERATIONS",
    ),
    (
        "高等数学",
        "曲线下的面积",
        "y = x²   (0 ≤ x ≤ 2)",
        "S = 8 / 3",
        "增加等分数，比较上和与下和。",
        "从分割到定积分",
        "INTEGRAL CALCULUS",
    ),
    (
        "傅里叶分析",
        "奇次谐波叠加",
        "s₁ = sin x",
        "s₃ = sin(3x) / 3",
        "叠加更多奇次谐波会得到什么波形？",
        "从正弦波到方波",
        "FOURIER SERIES",
    ),
]
CRESTS = ["尚贤楼", "明德楼", "文德楼", "南阶教室", "逸夫楼", "滨江楼"]
COLORS = ["#1c5753", "#214465", "#7a3e2d", "#772e32", "#24543e", "#194e63", "#326273", "#303f60"]


def plot(d, i, bg, ink, blue, gold):
    # Diagrams share a 440 x 262 design space.
    def mark(x, y, s, color=ink, size=22):
        label(d, x, y, s, size, color, 3, "mm")

    if i == 0:
        for k in range(4):
            pts = []
            for j in range(161):
                t = j * pi / 80
                r = (0.315 + 0.23 * k) * (1 + 0.056 * sin(t * 3) - 0.028 * sin(t * 5))
                pts.append((194 + 169 * r * cos(t) + 23 * r * sin(t), 133 + 110 * r * sin(t)))
            stroke(d, pts, blue, 3)
            x, y = pts[(72, 45, 100, 147)[k]]
            d.rectangle((x - 24, y - 11, x + 24, y + 11), bg)
            mark(x, y, str(988 + 4 * k), ink, 18)
        mark(194, 133, "L", gold, 37)
        arrow(d, (404, 165), (285, 144), gold, 4, 17)
        mark(352, 192, "-grad p", gold, 19)
    elif i == 1:
        dots = [(220, 32), (115, 119), (329, 119), (56, 216), (169, 216), (271, 216), (389, 216)]
        for n in range(1, 7):
            stroke(d, [dots[(n - 1) // 2], dots[n]], gold if n in (1, 4) else blue, 4)
        for n, (x, y) in enumerate(dots):
            col = gold if n in (0, 1, 4) else ink
            ring(d, x, y, 28, col, 3, bg)
            mark(x, y, str([42, 26, 67, 12, 31, 53, 81][n]), col, 26)
    elif i in (2, 6):
        zero = 203 if i == 2 else 231
        ox = 137 if i == 2 else 50

        def at(x, y):
            return ox + 143 * x, zero - 46 * y

        if i == 6:
            for n in range(12):
                a = (n + 1) / 6
                d.rectangle((*at(a - 1 / 6, a * a), *at(a, 0)), outline=blue, width=2)
        arrow(d, (18, zero), (412, zero), ink)
        arrow(d, (ox, 248), (ox, 9), ink)
        mark(420, zero + 16, "x")
        mark(ox - 19, 17, "y")
        mark(ox - 14, zero + 15, "0")
        stroke(
            d,
            [at(n / 100, (n / 100) ** 2) for n in range(-80 if i == 2 else 0, 197 if i == 2 else 213)],
            gold,
            4,
        )
        if i == 2:
            stroke(d, [at(0.17, -0.66), at(1.89, 2.78)], blue, 3)
            ring(d, *at(1, 1), 6, ink, 2, ink)
            mark(225, 127, "(1,1)", ink)
        else:
            mark(336, 246, "2")
            mark(258, 84, "S", gold, 30)
    elif i == 4:
        for r in (37, 73, 109):
            ring(d, 184, 131, r, blue, 2)
        stroke(d, [(41, 131), (328, 131)], blue, 2)
        stroke(d, [(184, 10), (184, 253)], blue, 2)
        for t in range(0, 360, 10):
            stroke(
                d,
                [
                    (184 + r * cos(t * pi / 180), 131 + r * sin(t * pi / 180))
                    for r in (109, 115 if t % 30 else 120)
                ],
                blue,
                2,
            )
        ring(d, 184, 131, 5, ink, 2, ink)
        arrow(d, (184, 131), (245, 48), gold, 4)
        ring(d, 245, 48, 8, gold, 3, bg)
        stroke(d, [(254, 48), (295, 35), (416, 35)], ink, 2)
        mark(355, 19, "ECHO", ink)
        mark(362, 155, "30 km", gold)
        mark(184, 197, "R", ink)
    elif i == 5:
        for n, x in enumerate((65, 218, 371)):
            stroke(d, [(x - 46, 74), (x - 46, 222), (x + 46, 222), (x + 46, 74)], blue, 4)
            for j in range(2 if n == 1 else 1):
                d.rectangle(
                    (x - 39, 164 - 63 * j, x + 39, 215 - 63 * j), outline=gold if j else ink, width=3
                )
                mark(x, 190 - 63 * j, "3" if j else "8", gold if j else ink, 31)
            if n < 2:
                arrow(d, (x + 55, 165), (x + 96, 165), ink)
            arrow(d, (x, 38 if n < 2 else 84), (x, 84 if n < 2 else 38), gold)
            mark(x, 17, ["push 8", "push 3", "pop"][n], gold, 20)
    else:
        for y, h, col in (
            [(131, 79, gold)] if i == 3 else [(54, 30, blue), (122, 13, ink), (201, 48, gold)]
        ):
            arrow(d, (23, y), (422, y), ink, 2)
            stroke(d, [(27, y - h - 8), (27, y + h + 8)], ink, 2)
            pts = []
            for j in range(391):
                a = j * pi / 93
                v = sin(a * 3) if y == 122 else sin(a) + sin(3 * a) / 3 if y == 201 else sin(a)
                pts.append((27 + j, y - h * v))
            stroke(d, pts, col, 4)
        if i == 3:
            for x in (73, 259):
                stroke(d, [(x, 34), (x, 64)], blue, 2)
            arrow(d, (168, 32), (74, 32), blue)
            arrow(d, (168, 32), (258, 32), blue)
            mark(167, 16, "T", blue, 23)
            mark(16, 48, "A", gold)
            mark(418, 149, "t")
            mark(18, 146, "0")


def board(i, rng):
    bg = ["#203f38", "#1f4141", "#24423b", "#193c36"][i % 4]
    ink, blue, gold = "#f7f3dc", "#a3e2ef", "#ffda83"
    b = Image.new("RGB", (1024, 320), bg)
    d = ImageDraw.Draw(b)
    topic, title, one, two, note, _, _ = LESSONS[i]
    label(d, 28, 41, topic, 32, gold)
    label(d, 205 if len(topic) > 4 else 191, 41, title, 36, ink)
    stroke(d, [(27, 71), (131, 69), (267, 72), (517, 68)], "#b7c4ae", 2)
    label(d, 65, 121, one, 37, ink, 0, "lm", 450)
    label(d, 65, 191, two, 37, blue, 0, "lm", 448)
    label(d, 31, 269, note, 27, gold, 0, "lm", 500)
    for y in (121, 191):
        ring(d, 40, y, 5, ink, 2)
    for j in range(22):
        stroke(d, [(551, 24 + j * 12), (552, 29 + j * 12)], "#91ab99", 2)
    panel = Image.new("RGB", (440, 262), bg)
    plot(ImageDraw.Draw(panel), i, bg, ink, blue, gold)
    b.paste(panel, (566, 27))
    # Fine chalk dust, broad traces of the eraser and worn handwriting.
    data = np.asarray(b, dtype=np.float32)
    grain = rng.normal(0, 3.25, (320, 1024, 1))
    smudge = np.asarray(
        Image.fromarray(rng.integers(0, 12, (36, 7), dtype=np.uint8)).resize(
            b.size, Image.Resampling.BICUBIC
        ),
        dtype=np.float32,
    )
    chalk = rng.uniform(0.78, 1.06, (320, 1024, 1)).astype(np.float32)
    data = np.where(data[:, :, :1] > 93, data * chalk, data + smudge[:, :, None] - 5) + grain
    return Image.fromarray(np.clip(data, 0, 255).astype(np.uint8))


def exhibit(i):
    accent = COLORS[i]
    bg, ivory = "#eae5d4", "#fff9e6"
    b = Image.new("RGB", (1024, 512), bg)
    d = ImageDraw.Draw(b)
    d.rectangle((0, 0, 474, 512), accent)
    topic, title, _, _, _, desc, english = LESSONS[i]
    for x in range(504, 1014, 32):
        for y in range(22, 494, 32):
            ring(d, x, y, 2, "#bcc2b4")
    label(d, 46, 67, "0" + str(i + 1) + "  /  " + topic, 30, ivory, 1)
    stroke(d, [(48, 110), (422, 110)], "#ebb06b", 4)
    label(d, 43, 215, title, 59, ivory, 1, "lm", 390)
    label(d, 45, 300, desc, 33, ivory, 4, "lm", 390)
    label(d, 45, 440, english, 28, "#ffce8e", 3, "lm", 394)
    diagram = Image.new("RGB", (440, 262), bg)
    plot(ImageDraw.Draw(diagram), i, bg, "#263c42", "#376d7f", "#b34b2e")
    b.paste(diagram, (529, 122))
    return b.resize((512, 256), Image.Resampling.LANCZOS)


def lectern(i):
    bg = COLORS[i]
    b = Image.new("RGB", (1024, 256), bg)
    d = ImageDraw.Draw(b)
    gold, cream = "#e5bd75", "#ffefd4"
    d.rectangle((13, 12, 1011, 243), outline=gold, width=4)
    if i < 6:
        ring(d, 145, 128, 88, gold, 4)
        for k in (-1, 1):
            stroke(
                d,
                [(145, 186), (145 + k * 64, 163), (145 + k * 64, 125), (145, 146), (145, 186)],
                gold,
                6,
            )
        for k in range(0, 360, 45):
            stroke(
                d,
                [(144 + r * cos(k * pi / 180), 92 + r * sin(k * pi / 180)) for r in (29, 40)],
                gold,
                5,
            )
        ring(d, 144, 92, 21, gold, 4, gold)
        stroke(d, [(272, 49), (272, 207)], gold, 3)
        label(d, 317, 125, CRESTS[i], 103, cream, 1)
        label(d, 940, 130, "教学区" if i != 3 else "报告厅", 57, gold, 4, "rm")
    else:
        d.rectangle((37, 31, 988, 226), "#142e35")
        for j in range(65, 975, 32):
            stroke(d, [(j, 32), (j, 224)], "#31565a", 2)
        for j in range(64, 220, 32):
            stroke(d, [(39, j), (984, j)], "#31565a", 2)
        val = "CH 1" if i == 6 else "CH 2"
        label(d, 65, 72, val, 46, "#7ff3c9", 3)
        label(d, 67, 161, "1 kHz" if i == 6 else "5 V", 52, gold, 3)
        stroke(
            d,
            [
                (265 + j, 128 - 72 * (sin(j * pi / 92) if i == 6 else (-1 if (j // 88) % 2 else 1)))
                for j in range(693)
            ],
            "#84f9bc",
            8,
        )
    return b.resize((512, 128), Image.Resampling.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path)
    parser.add_argument("--preview", type=Path)
    args = parser.parse_args()
    seed = np.random.default_rng(105219)
    atlas = Image.new("RGB", (2048, 2048))
    for i in range(8):
        atlas.paste(board(i, seed), ((i % 2) * 1024, (i // 2) * 320))
        atlas.paste(exhibit(i), ((i % 4) * 512, 1280 + (i // 4) * 256))
        atlas.paste(lectern(i), ((i % 4) * 512, 1792 + (i // 4) * 128))
    out = args.out or ROOT / "Play/art/study_print.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(out, compress_level=9)
    if not args.out:
        dest = ROOT / "Unreal/Content/Campus/art"
        dest.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(out, dest / out.name)
    if args.preview:
        args.preview.mkdir(parents=True, exist_ok=True)
        atlas.resize((1280, 1280), Image.Resampling.LANCZOS).save(args.preview / "study.png")
    print(out.name, atlas.size, out.stat().st_size)


if __name__ == "__main__":
    main()
