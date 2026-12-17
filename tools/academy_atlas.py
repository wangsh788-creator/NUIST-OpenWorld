"""Typeset the original in-game school signage, blackboards and teaching diagrams.
The square layout is shared with TeachingScene.cpp. No outside images or fonts
are copied into the release. Run with Python 3, numpy, Pillow and Windows fonts.
"""

from pathlib import Path
from functools import lru_cache
from math import sin, cos, pi, exp
import shutil
import sys
import random
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
font_dir = Path("C:/Windows/Fonts")


@lru_cache(200)
def face(size, kind):
    return ImageFont.truetype(
        str(
            font_dir
            / ["msyh.ttc", "msyhbd.ttc", "simkai.ttf", "consola.ttf", "consolab.ttf", "simsun.ttc"][
                kind
            ]
        ),
        size,
    )


rng = random.Random(1406)
seed = np.random.default_rng(219)
paper = Image.new("RGB", (4096, 4096), "#e7e5da")
draw = ImageDraw.Draw(paper)


def ink(d, pos, words, size, color="#ffffff", font=0, anchor="lm", width=None):
    while width and d.textlength(words, font=face(size, font)) > width and size > 9:
        size -= 1
    d.text(pos, words, fill=color, font=face(size, font), anchor=anchor)


def cell(tile, bg):
    if tile < 12:
        w, h, n, i, y = 1024, 512, 4, tile, 0
    elif tile < 36:
        w, h, n, i, y = 512, 256, 8, tile - 12, 1536
    elif tile < 68:
        w, h, n, i, y = 256, 384, 16, tile - 36, 2304
    elif tile < 260:
        w, h, n, i, y = 256, 64, 16, tile - 68, 3072
    else:
        w, h, n, i, y = 256, 256, 16, tile - 260, 3840
    im = Image.new("RGB", (w, h), bg)
    return im, ImageDraw.Draw(im), (w * (i % n), y + h * (i // n))


def stamp(im, place, noise=0):
    if noise:
        spec = seed.normal(0, noise, (im.height, im.width, 1))
        im = Image.fromarray(np.clip(np.asarray(im, dtype=float) + spec, 0, 255).astype(np.uint8))
    paper.paste(im, place)


teal = "#175d60"
night = "#132d41"
turq = "#6ce4d2"
amber = "#f7b762"
cream = "#f8f1df"


def polyline(d, points, c, width=3):
    d.line([(round(a), round(b)) for a, b in points], c, width, joint="curve")


def wave(d, x, y, w, h, mode, c="#d6f2f1", thick=4):
    for n in range(mode):
        polyline(
            d,
            [
                (x + t * w / 240, y + (-1) ** n * h * sin(t * (n + 1) * pi / 60) / (n + 1))
                for t in range(241)
            ],
            c,
            thick,
        )


def pressure(d, x, y, w, h, c="#69cfe1", weight=2, labels=False):
    tags = []
    for n in range(9):
        points = []
        for i in range(161):
            a = i * 2 * pi / 160
            r = (0.043 + 0.045 * n) * (1.0 + 0.13 * cos(3 * a + n * 0.08) + 0.11 * sin(a * 5 - 0.6))
            points.append(
                (x + w * (0.47 + 0.063 * sin(n * 0.37) + cos(a) * r), y + h * (0.52 + sin(a) * r))
            )
        polyline(d, points, c, weight)
        if labels and n in (2, 4, 6, 8):
            tags.append((points[{2: 36, 4: 76, 6: 121, 8: 3}[n]], str(990 + n * 2)))
    if labels:
        size = 18 if w > 300 else 12
        background = d._image.getpixel((int(x), int(y)))
        for (tx, ty), label in tags:
            d.rounded_rectangle(
                (tx - size * 1.22, ty - size * 0.52, tx + size * 1.22, ty + size * 0.52), 3, background
            )
            ink(d, (tx, ty), label, size, c, 4, "mm")
        ink(d, (x + w * 0.466, y + h * 0.52), "L", min(36, int(w * 0.083)), "#ed835e", 1, "mm")


def graph(d, x, y, w, h, c, accent):
    for index in range(7):
        level = 0 if index == 0 else 1 if index < 3 else 2
        k = index + 1 - 2**level
        px = x + (k + 0.5) * w / (2**level)
        py = y + level * h * 0.45
        if level:
            d.line((x + (k // 2 + 0.5) * w / (2 ** (level - 1)), py - h * 0.45, px, py), c, 4)
    for i in range(7):
        f = 0 if i == 0 else 1 if i < 3 else 2
        k = i + 1 - 2**f
        a = x + (k + 0.5) * w / (2**f)
        b = y + f * h * 0.45
        d.ellipse((a - 27, b - 27, a + 27, b + 27), accent, outline=c, width=3)
        ink(d, (a, b), str([8, 4, 12, 2, 6, 10, 14][i]), 24, c, 4, "mm")


def radar(d, cx, cy, r, night_mode=False):
    for j in range(1, 6):
        a = r * j / 5
        d.ellipse((cx - a, cy - a, cx + a, cy + a), None, "#64969a" if night_mode else "#c1d9df", 2)
    for n in range(8):
        d.line(
            (cx, cy, cx + r * cos(pi * n / 4), cy + r * sin(pi * n / 4)),
            "#6a929a" if night_mode else "#adc6d9",
            2,
        )
    for a, b, k in [
        (-0.42, -0.13, 0),
        (-0.28, -0.27, 1),
        (-0.09, -0.4, 0),
        (0.21, 0.31, 1),
        (0.5, 0.16, 0),
        (0.11, 0.53, 0),
    ]:
        for n, color in enumerate(["#58b4bd", "#82d77a", "#f4c039", "#ff7a4f", "#d94d6d"][: 4 + k]):
            verts = []
            for j in range(30):
                theta = j * pi / 15
                size = r * (0.196 - n * 0.035) * (1.0 + 0.25 * sin(theta * 4) + 0.12 * cos(theta * 7.0))
                verts.append((cx + r * a + cos(theta) * size, cy + r * b + sin(theta) * size * 0.76))
            d.polygon(verts, color)


chalk = [
    (
        "天气学原理",
        "01   地转风与水平气压梯度力",
        [
            "水平气压梯度力 = − (1/ρ) grad p",
            "f = 2 Ω sin φ",
            "北半球    低压在风向左侧",
            "思考    等压线越密集，风速如何变化？",
        ],
    ),
    (
        "数据结构",
        "04   二叉搜索树",
        [
            "左子树 < 根结点 < 右子树",
            "中序遍历    左 → 根 → 右",
            "2   4   6   8   10   12   14",
            "画出插入 5 后的新树。",
        ],
    ),
    (
        "高等数学",
        "06   三角函数的正交性",
        [
            "sin x sin 2x = (cos x − cos 3x) / 2",
            "∫  cos (nx) dx  =  sin (nx) / n + C",
            "区间    [ −π , π ]     n = 1, 2, 3, …",
            "计算    ∫  sin x sin 2x dx    (−π 到 π)",
        ],
    ),
    (
        "信号与系统",
        "03   连续时间正弦信号",
        [
            "x(t) = A sin (ωt + φ)",
            "幅度 A      角频率 ω      初相 φ",
            "T = 2π / |ω|        f = 1 / T",
            "比较各分量的周期和幅值。",
        ],
    ),
]
for i, (name, topic, lines) in enumerate(chalk):
    im, d, p = cell(i, ["#21463d", "#253f3c", "#133f38", "#1f3e36"][i])
    for n in range(375):
        x = rng.randrange(1024)
        y = rng.randrange(512)
        d.line((x, y, x + rng.randrange(-45, 46), y + rng.randrange(-3, 4)), "#35524c", 1)
    ink(d, (43, 64), name, 45, "#ecf5ee", 2)
    ink(d, (50, 136), topic, 32, "#ffe99d", 2)
    d.line((40, 98, 390, 95), "#e4edda", 3)
    for k, s in enumerate(lines):
        ink(
            d,
            (49, 209 + k * 74),
            s,
            28 if k != 3 else 26,
            "#c1e6fc" if k == 3 else "#f4ede5",
            2,
            width=502,
        )
    d.line((555, 41, 553, 462), "#718d80", 2)
    if i == 0:
        pressure(d, 566, 32, 412, 423, "#d4e6d3", 3, True)
    elif i == 1:
        graph(d, 590, 107, 378, 315, "#e2edc9", "#205645")
    else:
        d.line((574, 249, 996, 249), "#b8c8c6", 2)
        d.line((785, 79, 785, 411), "#b8c8c6", 2)
        wave(d, 587, 249, 394, 125, 2, "#ffe29d", 4)
        ink(d, (600, 461), "sin x             ½ sin 2x", 27, "#faf2e4", 2)
    stamp(im, p, 8)
for i, (title, subtitle, explain) in enumerate(
    [
        (
            "气压场的判读",
            "SYNOPTIC METEOROLOGY",
            "闭合等压线围绕低压中心，等压线的疏密反映气压梯度的大小。",
        ),
        (
            "二叉树与查找",
            "DATA STRUCTURES",
            "从根结点开始比较。目标值较小就转向左子树，较大就转向右子树。",
        ),
        ("谐波与波形", "SIGNALS & SYSTEMS", "不同频率和振幅的正弦信号相加，可以产生更丰富的波形。"),
        (
            "雷达回波图",
            "RADAR OBSERVATION",
            "同心圆表示与雷达的距离。颜色用于区分回波强弱，图中数据为示意。",
        ),
    ]
):
    im, d, p = cell(4 + i, "#edf4f5")
    d.rectangle((0, 0, 1024, 17), teal)
    ink(d, (51, 77), subtitle, 23, teal, 4)
    ink(d, (50, 163), title, 54, night, 1)
    for j in range(3):
        ink(d, (53, 260 + 42 * j), explain[13 * j : 13 * (j + 1)], 26, "#284558", 0)
    ink(d, (52, 454), f"NUIST     /     0{i + 1}     +     04", 21, teal, 4)
    if i == 0:
        pressure(d, 511, 48, 455, 390, teal, 3, True)
    elif i == 1:
        graph(d, 520, 93, 452, 317, "#f0ffff", teal)
    elif i == 2:
        for j in range(9):
            d.line((518, 86 + j * 41, 973, 86 + j * 41), "#bddcdf", 1)
        wave(d, 530, 250, 425, 129, 2, teal, 3)
        polyline(
            d,
            [
                (530 + 425 * t / 240, 250 + 129 * (sin(t * pi / 60) - 0.5 * sin(t * pi / 30)))
                for t in range(241)
            ],
            "#ee785a",
            5,
        )
    else:
        radar(d, 755, 252, 204)
    stamp(im, p)
for i in range(2):
    im, d, p = cell(8 + i, "#142939")
    d.rectangle((0, 0, 1024, 56), "#254359")
    ink(
        d,
        (42, 28),
        "NUIST    /    " + "FORECAST     16:30"
        if not i
        else "CAMPUS   LAB    +    PYTHON    /    demo.py",
        24,
        turq,
        4,
    )
    if not i:
        radar(d, 323, 282, 196, True)
        ink(d, (608, 159), "回波强度", 39, cream, 1)
        for k, c in enumerate(["#58b4bd", "#82d77a", "#f4c039", "#ff7a4f", "#d94d6d"]):
            d.rectangle((610, 212 + k * 43, 659, 239 + k * 43), c)
            ink(d, (696, 226 + k * 43), f"{k * 10 + 10}  dBZ", 24, cream, 3)
    else:
        for n, line in enumerate(
            [
                "import math",
                "",
                "def sample(t, frequency):",
                "    angle = math.tau * frequency * t",
                "    return math.sin(angle)",
                "",
                "signal = [sample(i / 128, 4) for i in range(128)]",
                "print(signal[:8])",
            ]
        ):
            ink(d, (39, 103 + 46 * n), f"{n + 1:02d}", 23, "#64899e", 3)
            ink(
                d,
                (101, 103 + 46 * n),
                line,
                28,
                amber if n in (0, 2) else turq if n in (4, 7) else cream,
                3,
            )
    stamp(im, p)
for i in range(2):
    im, d, p = cell(10 + i, "#372c21")
    for row in range(3):
        x = 0
        while x < 1024:
            w = rng.randrange(14, 39)
            h = rng.randrange(114, 158)
            y = 169 * (row + 1) - 11
            col = rng.choice(
                [
                    "#dcc6ac",
                    "#a34432",
                    "#35435b",
                    "#a0855d",
                    "#86845e",
                    "#dfa65a",
                    "#4d635b",
                    "#b5c6c6",
                    "#c98763",
                ]
            )
            d.rectangle((x, y - h, x + w - 2, y), col)
            d.line((x, y - h + 10, x + w - 3, y - h + 10), cream, 2)
            d.rectangle((x + 2, y - 26, x + w - 4, y - 10), "#efddbc")
            for zz in range(4):
                if rng.random() < 0.69:
                    d.rectangle(
                        (x + 5, y - h + 21 + zz * 11, x + w - 8, y - h + 25 + zz * 11), "#b9b4a1"
                    )
            x += w
        d.rectangle((0, y + 1, 1024, y + 10), "#997449")
    stamp(im, p, 4)

names = ["尚贤楼", "明德楼", "文德楼", "南阶教室", "逸夫楼", "滨江楼"]
english = ["SHANGXIAN", "MINGDE", "WENDE", "SOUTH AUDITORIUM", "YIFU", "BINJIANG"]
colors = ["#21565b", "#204366", "#763e32", "#7d382f", "#385648", "#17516c"]


def entrance_sign(d, site):
    # Tiles 18–23. One transom above two independent decals on the door leaves.
    # The east landing of Wende is one storey above the lower approach.
    level = "2F" if site == 2 else "1F"
    hue = colors[site]

    def centre(x, y, text, size, colour, slot=1):
        f = face(size, slot)
        l, t, r, b = d.textbbox((0, 0), text, font=f)
        d.text((round(x - (l + r) * 0.5), round(y - (t + b) * 0.5)), text, font=f, fill=colour)

    d.rectangle((384, 0, 511, 127), "#f3d69b")
    name = names[site]
    centre(192, 64, " ".join(name) if len(name) == 3 else name, 83, cream)
    centre(448, 64, level, 90, "#192e39", 4)
    d.rectangle((0, 128, 511, 255), "#e9eee5")
    centre(128, 192, name, 65 if len(name) == 3 else 53, hue)
    centre(384, 192, level + " 入口", 57, hue)


for i in range(24):
    hue = colors[i % 6]
    im, d, p = cell(12 + i, cream if i < 6 or 12 <= i < 18 else hue)
    if i < 6:
        d.rectangle((13, 12, 499, 244), None, hue, 3)
        ink(d, (256, 58), "N U I S T      /      2 1 9", 21, hue, 4, "mm")
        ink(d, (256, 126), "  ".join(names[i]), 72, hue, 2, "mm", 441)
        ink(d, (256, 209), english[i], 24, hue, 4, "mm")
    elif i < 12:
        entrance_sign(d, i - 6)
    elif i < 18:
        d.rectangle((0, 0, 512, 44), hue)
        ink(
            d,
            (17, 20),
            [
                "一周课表",
                "天气记录   /   观测园",
                "自习室开放时间",
                "实验室使用须知",
                "课程安排",
                "新生报到周",
            ][i - 12],
            23,
            cream,
            1,
        )
        for row in range(5):
            y = 65 + row * 37
            if row % 2 == 0:
                d.rectangle((12, y - 17, 500, y + 17), "#e7e2d0")
            ink(d, (24, y), ["08:00", "10:10", "13:45", "15:40", "18:30"][row], 18, hue, 4)
            for k in range(4):
                ink(
                    d,
                    (130 + k * 99, y),
                    ["高数", "数据结构", "英语", "自习", "气象学", "实验", "研讨"][(row + k + i) % 7],
                    17,
                    night,
                    0,
                )
    else:
        key = i - 18
        ink(d, (32, 42), "NUIST    /    " + english[key], 20, cream, 4)
        ink(
            d,
            (30, 111),
            ["知行合一", "明德格物", "文以载道", "仰望星空", "读书明理", "江海相望"][key],
            42,
            amber,
            2,
        )
        for a in range(7):
            polyline(
                d, [(v, 190 + a * 9 + 22 * sin(v / 101 + a * 0.23)) for v in range(0, 515, 4)], turq, 2
            )
    stamp(im, p, 1.2)
posters = [
    ("看云识天", "CLOUD ATLAS"),
    ("编程之夜", "NIGHT OF CODE"),
    ("迎新音乐会", "FIRST CHORD"),
    ("微光读书会", "READING CLUB"),
    ("气象观测", "WEATHER LAB"),
    ("摄影展", "CAMPUS LIFE"),
    ("外语角", "LANGUAGE CAFE"),
    ("科技开放日", "OPEN DAY"),
    ("校园跑", "RUN  5K"),
    ("秋日市集", "AUTUMN FAIR"),
    ("社团招新", "FIND US"),
    ("水文讲堂", "HYDROLOGY"),
    ("观星之夜", "ASTRONOMY"),
    ("自习约定", "STUDY HOURS"),
    ("创新工坊", "MAKE TOGETHER"),
    ("信号与系统", "SIGNALS"),
]
for i in range(32):
    b = i % 16
    bg = ["#24616c", "#173653", "#a64432", "#ebc887", "#23556c", "#32533a", "#7e4545", "#123047"][i % 8]
    fg = "#1a4052" if bg == "#ebc887" else "#f6efd9"
    im, d, p = cell(36 + i, bg)
    if 16 <= i < 24:
        ink(d, (128, 48), "F L O O R", 25, fg, 4, "mm")
        ink(d, (128, 180), f"{i - 15:02}", 177, fg, 4, "mm")
        d.line((26, 268, 230, 268), fg, 2)
        ink(d, (128, 317), "教 学 区", 28, fg, 1, "mm")
    else:
        ink(d, (20, 36), posters[b][1], 20, fg, 4, width=221)
        ink(d, (19, 85), posters[b][0], 31, fg, 1, width=218)
        if i % 4 == 0:
            for j in range(24):
                polyline(
                    d,
                    [(x, 153 + j * 6 + (j + 11) * sin(x / 39 + j * 0.13)) for x in range(12, 245, 3)],
                    "#ffe695" if j % 6 == 0 else "#70b5c3",
                    2,
                )
        if i % 4 == 1:
            radar(d, 128, 210, 87, True)
        if i % 4 == 2:
            for j in range(16):
                r = 8 + 5 * j
                d.ellipse((121 - r + j, 206 - r, 121 + r + j, 206 + r), None, "#ffd884", 3)
            d.ellipse((54, 152, 117, 215), fg)
            d.polygon([(32, 274), (195, 176), (192, 281)], "#295968")
        if i % 4 == 3:
            for j in range(6):
                d.polygon(
                    [
                        (0, 190 + j * 18),
                        (79, 137 + j * 25),
                        (152, 192 + j * 11),
                        (256, 141 + j * 24),
                        (256, 308),
                        (0, 308),
                    ],
                    ["#fcf0ce", "#f1a968", "#d26c47", "#468d98", "#326e79", "#123450"][j],
                )
        d.line((19, 326, 235, 326), fg, 1)
        ink(d, (19, 353), f"09 . {5 + i % 22:02d}     /    NUIST", 18, fg, 4)
    stamp(im, p, 2.2)
labels = [
    "多媒体教室",
    "计算机房",
    "气象实验室",
    "研讨教室",
    "自习阅览室",
    "阶梯教室",
    "休息区",
    "教师工作台",
    "安全出口  →",
    "←  安全出口",
    "楼梯   STAIRS",
    "电梯   LIFT",
    "门厅   LOBBY",
    "请保持安静",
    "前门   ENTRY",
    "后门   EXIT",
]
labels += names + [
    "向上    ↑",
    "向下    ↓",
    "投影控制",
    "饮水处",
    "教务公告栏",
    "教学楼导览",
    "安全出口",
    "南京信息工程大学",
    "公共教学区",
    "专心致志",
]
labels += [
    "从天气到气候",
    "代码与逻辑",
    "身边的数学",
    "云图与雷达",
    "信息与算法",
    "信号与系统",
    "专注时光",
    "请随手关灯",
    "NUIST",
    "请爱护设备",
    "教学楼",
    "阶梯教室",
    "阅览区",
    "讲台",
    "请勿喧哗",
    "机房",
]
labels += [
    "日出之前",
    "雨后长廊",
    "气象楼",
    "滨江日落",
    "候车时光",
    "自习室",
    "南京气象学院",
    "谢谢配合",
    "课堂讨论",
    "演示实验",
    "校园生活",
    "请带好随身物品",
    "学习交流区",
    "资料柜",
    "教师机",
    "下课铃",
]
for i in range(192):
    numbered = i < 128
    txt = str(100 * (i // 16 + 1) + i % 16 + 1) if numbered else labels[i - 128]
    bg = "#136545" if i in (136, 137, 156) else "#16394a" if i < 144 or i > 149 else "#633729"
    im, d, p = cell(68 + i, bg)
    if numbered:
        d.rectangle((0, 0, 22, 63), "#e9ae58")
        ink(d, (39, 32), txt, 45, "#fbf8ee", 4)
        ink(d, (230, 32), "NUIST", 20, "#95dcd1", 4, "rm")
    else:
        ink(
            d,
            (128, 30),
            txt,
            35 if i < 144 or i > 149 else 45,
            "#fff7d3",
            1 if i < 144 or i > 149 else 2,
            "mm",
            232,
        )
    stamp(im, p)
for k in range(8):
    im, d, p = cell(260 + k, "#eee9d9")
    if k == 0:
        for n in range(60):
            a = n * pi / 30
            r = 94 if n % 5 == 0 else 105
            d.line(
                (128 + sin(a) * r, 128 - cos(a) * r, 128 + sin(a) * 112, 128 - cos(a) * 112),
                night,
                5 if n % 5 == 0 else 2,
            )
        for n in range(1, 13):
            a = n * pi / 6
            ink(d, (128 + sin(a) * 78, 128 - cos(a) * 78), str(n), 24, night, 4, "mm")
    elif k == 1:
        d.rectangle((0, 0, 256, 256), "#243444")
        for j in range(6):
            for v in range(14):
                d.rounded_rectangle((6 + v * 17, 7 + j * 41, 20 + v * 17, 42 + j * 41), 3, "#4b5961")
                d.line((10 + v * 17, 21 + j * 41, 13 + v * 17, 21 + j * 41), cream, 2)
    elif k in [2, 3]:
        for i in range(15):
            y = i * 15 + 22
            d.line((12, y, 243, y), "#9abad2", 1)
            if i % 4 != 3:
                n = rng.randrange(26, 125)
                polyline(d, [(19 + j * 1.66, y - 2 - rng.random() * 7) for j in range(n)], night, 1)
        d.line((30, 0, 30, 256), "#dd9286", 1)
        if k == 3:
            pressure(d, 121, 114, 122, 114, teal, 2)
    elif k == 4:
        d.rectangle((0, 0, 255, 255), "#c9c6bc")
        for x in range(7, 255, 12):
            for z in range(7, 255, 12):
                d.ellipse((x, z, x + 2, z + 2), "#797a79")
    elif k == 5:
        for n in range(49):
            d.line((0, n * 5 + 2, 256, n * 5 + 2), "#c9cecf", 1)
    elif k == 6:
        pressure(d, 0, 0, 250, 250, teal, 2, True)
    elif k == 7:
        d.rectangle((0, 0, 255, 255), "#102430")
        radar(d, 128, 128, 112, True)
    stamp(im, p, 2.0)

# The last eight cells belong to the two interview rooms. The two wall
# signs share a 512-pixel run so there is no texture seam between glyphs.
blue = "#153e71"
pine = "#1a504c"
ivory = "#fff1d0"
gold = "#efbe73"
signs = Image.new("RGB", (512, 256), blue)
d = ImageDraw.Draw(signs)
d.rectangle((0, 128, 511, 255), pine)
d.line((16, 112, 496, 112), "#5589bc", 2)
for j in range(3):
    x = 25 + 15 * j
    d.polygon([(x, 74), (x, 31), (x + 10, 38), (x + 10, 81)], ["#76c5f1", "#e8f9ff", "#76c5f1"][j])
ink(d, (164, 50), "派出所", 48, "white", 1, "mm")
d.line((254, 24, 254, 79), "#93d4ff", 2)
ink(d, (377, 50), "接待大厅", 49, "white", 1, "mm")
ink(d, (164, 94), "POLICE STATION", 17, "#bde3ff", 4, "mm")
ink(d, (377, 94), "RECEPTION HALL", 17, "#bde3ff", 4, "mm")
d.rectangle((11, 139, 500, 244), None, "#a9985e", 2)
for s in [-1, 1]:
    d.polygon([(66, 180), (66 + 28 * s, 171), (66 + 28 * s, 204), (66, 214)], gold)
    d.line((66 + 4 * s, 180, 66 + 4 * s, 212), pine, 2)
ink(d, (292, 180), "辅 导 员 办 公 室", 49, ivory, 1, "mm", 352)
ink(d, (292, 222), "S T U D E N T   A F F A I R S", 16, gold, 4, "mm")
stamp(signs, cell(268, blue)[2])
im, d, p = cell(270, blue)
for i, text in enumerate(["接待登记", "咨询服务", "值班民警", "辅导员"]):
    y = 64 * i
    if i < 2:
        d.rectangle((0, y, 69, y + 63), "#112a42")
        ink(d, (35, y + 32), f"0{i + 1}", 42, gold if not i else "#b7c4cd", 4, "mm")
        ink(d, (161, y + 30), text, 36, "white", 1, "mm")
    else:
        d.rectangle((0, y, 255, y + 63), pine if i == 3 else blue)
        for x in [15, 239]:
            d.line((x, y + 14, x, y + 49), gold, 3)
        ink(d, (128, y + 30), " ".join(text), 38, ivory if i == 3 else "white", 1, "mm", 207)
stamp(im, p)
im, d, p = cell(271, "#eff6fa")
d.rectangle((0, 0, 255, 59), blue)
ink(d, (22, 29), "接待流程", 30, "white", 1)
for i, (topic, detail) in enumerate(
    [
        ("说明情况", "向值班民警说明来意"),
        ("核对记录", "核对时间、地点和经过"),
        ("签字确认", "确认记录后签名"),
    ]
):
    y = 90 + 61 * i
    d.ellipse((19, y - 17, 53, y + 17), blue)
    ink(d, (36, y), str(i + 1), 24, "white", 4, "mm")
    ink(d, (68, y - 10), topic, 21, blue, 1)
    ink(d, (68, y + 14), detail, 14, "#3d5c72", 0)
    d.line((18, y + 31, 237, y + 31), "#afc5d6")
stamp(im, p)
im, d, p = cell(272, "#fff9e7")
d.rectangle((0, 0, 255, 55), pine)
ink(d, (18, 28), "本周安排", 29, ivory, 1)
ink(d, (235, 29), "09 月", 17, gold, 1, "rm")
for i, topic in enumerate(["学业答疑", "宿舍走访", "班委例会", "新生交流", "谈心预约"]):
    y = 77 + 35 * i
    if not i % 2:
        d.rectangle((10, y - 14, 245, y + 16), "#e8ecda")
    ink(d, (21, y), "周" + "一二三四五"[i], 17, pine, 1)
    ink(d, (77, y), ["14:00", "18:30", "13:00", "15:30", "16:00"][i], 17, "#99592e", 4)
    ink(d, (152, y), topic, 17, pine, 0)
stamp(im, p)
for i, topic in enumerate(["情况笔录", "警告处分签收单"]):
    im, d, p = cell(273 + i, "#fffcf3")
    hue = pine if i else blue
    ink(d, (128, 33), topic, 24, hue, 1, "mm")
    d.line((16, 53, 240, 53), hue, 2)
    d.rectangle((16, 62, 239, 191), None, "#829498")
    for j, text in enumerate(["事项", "地点", "处理意见" if i else "情况记录"]):
        y = 76 + j * 26
        ink(d, (23, y), text, 12, hue, 1)
        if j < 2:
            d.line((16, y + 12, 239, y + 12), "#829498")
            d.line((59, y - 13, 59, y + 12), "#829498")
    ink(d, (75, 76), "学生违纪" if i else "冲突登记", 13, night)
    ink(d, (75, 102), "辅导员办公室" if i else "接待大厅", 13, night)
    lines = (
        ["因与他人发生肢体冲突，", "学院决定给予警告处分。", "本人已阅读并收到本通知。"]
        if i
        else ["已向值班民警说明冲突经过。", "双方现已分开。", "以上记录经本人核对无误。"]
    )
    for j, line in enumerate(lines):
        y = 146 + 16 * j
        d.line((24, y + 4, 230, y + 4), "#b6c6c3")
        ink(d, (27, y - 3), line, 12, night)
    ink(d, (31, 222), "本人签名", 14, hue, 1)
    d.line((103, 230, 229, 230), "#cb6257", 2)
    stamp(im, p, 1.5)

# A small campus landscape for the office, printed on cream stock.
im, d, p = cell(275, "#f9e4bc")
for y in range(165):
    d.line(
        (0, y, 255, y),
        tuple(round(a + (b - a) * y / 165) for a, b in zip((125, 182, 185), (253, 227, 178))),
    )
d.ellipse((168, 32, 220, 84), "#ffebbc")
for j, color in enumerate(["#93b4ac", "#6d968d", "#477772"]):
    d.polygon(
        [(0, 177)]
        + [(x, 109 + 21 * j + 13 * sin(x / 38 + j) + 7 * sin(x / 19 + j)) for x in range(-3, 266, 3)]
        + [(256, 177)],
        color,
    )
for x, y, w, h in [(51, 129, 98, 45), (79, 64, 37, 103), (84, 52, 27, 12)]:
    d.rectangle((x, y, x + w, y + h), "#fce6b9")
    d.rectangle((x + w * 0.75, y, x + w, y + h), "#bb7352")
    d.rectangle((x - 3, y - 3, x + w + 3, y + 1), "#8e513c")
    for yy in range(y + 8, y + h - 5, 9):
        for xx in range(x + 4, x + int(w * 0.74) - 4, 7):
            d.rectangle((xx, yy, xx + 3, yy + 4), pine)
for x in range(-8, 267, 12):
    y = rng.randrange(125, 161)
    d.ellipse((x - 13, y, x + 12, 187), rng.choice(["#375e51", "#28534c", "#bd6938", "#d49848"]))
d.rectangle((0, 176, 255, 255), "#5b8e8d")
for j in range(97):
    x = rng.randrange(246)
    y = rng.randrange(179, 255)
    d.line((x, y, x + rng.randrange(3, 27), y), rng.choice(["#799c8c", "#a7bdaa", "#e6bb7c"]), 2)
for x, y in [(128, 48), (156, 65), (145, 59)]:
    polyline(d, [(x - 5, y - 2), (x, y), (x + 4, y - 3)], pine, 2)
stamp(im, p, 2.0)

out = ROOT / "Play/art/academy.png"
paper.save(out, compress_level=8)
if "--play-only" not in sys.argv[1:]:
    shutil.copyfile(out, ROOT / "Unreal/Content/Campus/art/academy.png")
print(out, out.stat().st_size)
