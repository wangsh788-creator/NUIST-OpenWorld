"""Original classroom projections, displays and door plates for Changwang.

The four projections use the same seven simulated samples as the in-game
exercise. All artwork is constructed in pixel coordinates with system fonts.
Running this file writes Play/art/changwang_rooms.png and nothing else.
"""

from math import cos, exp, sin
import numpy as np
from PIL import Image, ImageDraw

from study_atlas import ROOT, label

TEMP = (8, 10, 14, 17, 14, 13, 11)
HOUR = tuple(range(8, 15))
DELTA = tuple(b - a for a, b in zip(TEMP, TEMP[1:]))
MEAN = tuple(sum(TEMP[i : i + 3]) / 3.0 for i in range(len(TEMP) - 2))
TITLES = ("逐时气温曲线", "逐小时温差", "三点滑动平均", "比较两条曲线")
TOPICS = (
    "天气数据机房",
    "计算机基础机房",
    "网络实验室",
    "报告厅",
    "可视化机房",
    "研讨室",
    "技术阅览室",
    "数字媒体教室",
)
PAPER, DEEP, INK = "#f8f6ed", "#103448", "#153f51"
TEAL, RED, GOLD = "#007a79", "#c24c27", "#ffc464"
ICE, MINT, GRID = "#bfdde1", "#77e3c0", "#bed3ce"


class Canvas:
    """Draw at double resolution so slender strokes survive texture filtering."""

    def __init__(self, w, h, bg):
        self.size = w, h
        self.im = Image.new("RGB", (2 * w, 2 * h), bg)
        self.pen = ImageDraw.Draw(self.im)

    def line(self, pts, col=INK, width=2):
        self.pen.line(
            [(round(x * 2), round(y * 2)) for x, y in pts],
            fill=col,
            width=round(2 * width),
            joint="curve",
        )

    def rect(self, a, b, c, d, col):
        self.pen.rectangle((2 * a, 2 * b, 2 * c, 2 * d), fill=col)

    def poly(self, pts, col):
        self.pen.polygon([(2 * x, 2 * y) for x, y in pts], fill=col)

    def text(self, x, y, s, height, col=INK, face=1, align="lm", width=980):
        label(self.pen, round(2 * x), round(2 * y), str(s), height * 2, col, face, align, width * 2)

    def circle(self, x, y, r, col, stroke=None, width=2):
        self.pen.ellipse(
            ((x - r) * 2, (y - r) * 2, (x + r) * 2, (y + r) * 2),
            fill=col,
            outline=stroke,
            width=round(2 * width),
        )

    def finish(self):
        return self.im.resize(self.size, Image.Resampling.LANCZOS)


def slide(page):
    c = Canvas(1024, 512, PAPER)
    c.rect(0, 0, 1024, 91, DEEP)
    c.rect(23, 22, 29, 70, GOLD)
    c.text(56, 43, TITLES[page], 43, PAPER)
    c.text(868, 44, "长望楼  /  天气数据机房", 23, ICE, 4, "rm")
    c.text(987, 45, f"0{page + 1}", 45, GOLD, 3, "rm")
    c.line([(737, 127), (737, 462)], GRID, 2)
    c.text(45, 123, "温差 / °C" if page == 1 else "气温 / °C", 20, INK, 4)
    c.text(708, 466, "时段" if page == 1 else "时刻", 19, INK, 4, "rm")
    c.text(963, 464, "模拟观测", 20, "#527376", 4, "rm")
    c.rect(770, 166, 812, 171, TEAL)

    def note(first, value, bottom, more):
        c.text(769, 135, first, 27, INK, width=225)
        c.text(764, 232, value, 62, RED, 1, width=226)
        c.text(770, 318, bottom, 25, INK, width=224)
        c.text(770, 368, more, 23, INK, 4, width=230)

    if page == 1:

        def y(val):
            return 276 - 28 * val

        for val in range(-4, 5, 2):
            c.line([(81, y(val)), (705, y(val))], INK if not val else GRID, 2 if not val else 1)
            c.text(65, y(val), f"{val:+d}" if val else "0", 25, INK, 3, "rm")
        for j, v in enumerate(DELTA):
            x = 137 + 102 * j
            col = RED if v > 0 else TEAL
            c.rect(x - 29, y(max(0, v)) + 1, x + 29, y(min(0, v)) - 1, col)
            c.text(x, y(v) + (-19 if v > 0 else 20), f"{v:+d}", 26, col, 3, "mm")
            c.text(x, 428, f"{8 + j:02d}–{9 + j:02d}", 21, INK, 1, "mm")
        note("最大升温", "+4 °C", "09 时到 10 时", "14 − 10 = 4")
        return c

    def x(i):
        return 95 + i * 97

    def y(v):
        return 410 - (v - 6) * 19

    if page == 2:
        c.rect(x(2) - 29, 139, x(4) + 29, 412, "#dbece2")
    for v in range(6, 21, 2):
        c.line([(80, y(v)), (698, y(v))], GRID, 1.2)
        c.text(62, y(v), v, 23, INK, 3, "rm")
    for i, hour in enumerate(HOUR):
        c.text(x(i), 434, f"{hour:02d}", 25, INK, 3, "mm")
    if page == 3:
        for i, (word, col) in enumerate((("原始序列", TEAL), ("滑动平均", RED))):
            u = 321 + 202 * i
            c.line([(u, 117), (u + 34, 117)], col, 4)
            c.circle(u + 17, 117, 5, col)
            c.text(u + 44, 117, word, 20, col)
    series = [(x(i), y(q)) for i, q in enumerate(TEMP)]
    if page == 0:
        c.poly([*series, (x(6), 410), (x(0), 410)], "#d8ebe5")
    c.line(series, TEAL, 5)
    for i, v in enumerate(TEMP):
        u, t = series[i]
        c.circle(u, t, 7, PAPER, TEAL, 3)
        if page != 3 or i in (0, 3, 6):
            c.text(u, t - 23, v, 26, RED if i == 3 else INK, 3, "mm")
    if page == 0:
        c.circle(x(3), y(17), 10, RED, PAPER, 2)
        note("最高气温", "17 °C", "11 时达到峰值", "08 时至 14 时")
    elif page == 2:
        c.line([(x(2), y(15)), (x(4), y(15))], RED, 3)
        c.circle(x(3), y(15), 9, RED, PAPER, 2)
        c.text(x(3), y(15) + 31, "15 °C", 25, RED, 1, "mm")
        note("11 时的均值", "15 °C", "(14 + 17 + 14) ÷ 3", "取 10、11、12 时")
    else:
        smooth = [(x(i + 1), y(q)) for i, q in enumerate(MEAN)]
        c.line(smooth, RED, 4)
        for u, v in smooth:
            c.rect(u - 6, v - 6, u + 6, v + 6, RED)
        c.text(x(3), y(15) + 31, "15", 22, RED, 3, "mm")
        note("峰值之差", "2 °C", "17 °C 与 15 °C", "两者均在 11 时")
    return c


def tower(c, x, y, size, col):
    """A line drawing of the stepped observation cabin and its spherical cover."""

    def v(a, b):
        return x + a * size, y - b * size

    def rect(a, b, w, h, fill):
        c.rect(*v(a, b + h), *v(a + w, b), fill)

    c.circle(*v(0, 41), 5.51 * size, col)
    c.line([v(-5.3, 41), v(5.3, 41)], TEAL, 1)
    for a, b, w, h in (
        (-6, 0, 12, 2.5),
        (-4.7, 2.5, 9.4, 2.1),
        (-3.24, 4.6, 6.48, 25),
        (-4.12, 29.6, 8.24, 3.4),
        (-5.1, 33, 10.2, 0.72),
        (-4.89, 36, 9.78, 0.7),
    ):
        rect(a, b, w, h, col)
    rect(-0.66, 7, 1.32, 20, DEEP)
    for j in range(6):
        rect(-4.09 + j * 1.63, 33.6, 0.23, 2.6, col)


def exhibit(page):
    c = Canvas(512, 256, DEEP)
    if page == 4:
        for j in range(13):
            wave = [(x, 168 + 24 * sin((x + j * 3) * 0.023) + 6 * j) for x in range(0, 515, 3)]
            c.line(wave, "#205269" if j % 4 else TEAL, 1.25)
        tower(c, 427, 231, 4.22, ICE)
        c.text(31, 52, "CHANGWANG", 24, GOLD, 3)
        c.text(28, 108, "信息中心", 53, PAPER)
        c.text(31, 164, "长望楼  /  校园计算与网络", 21, MINT)
    elif page == 5:
        c.text(24, 33, "逐时记录", 30, PAPER)
        c.text(481, 35, "08—14 时   °C", 18, GOLD, 1, "rm")
        for j in range(3):
            c.line([(32, 91 + j * 52), (476, 91 + j * 52)], "#326577", 1)
        points = [(43 + 70 * j, 289 - 12 * v) for j, v in enumerate(TEMP)]
        c.line(points, MINT, 3.3)
        for i, (u, v) in enumerate(points):
            c.circle(u, v, 5, GOLD)
            c.text(u, v - 20, TEMP[i], 21, PAPER, 3, "mm")
            c.text(u, 221, f"{8 + i:02d}", 19, ICE, 3, "mm")
    elif page == 6:
        c.text(26, 35, "一条观测记录的旅程", 28, PAPER)
        c.line([(46, 124), (467, 124)], GOLD, 2)
        for j, name in enumerate(("采集", "传输", "质控", "绘图")):
            u = 70 + j * 124
            c.circle(u, 124, 36, DEEP, MINT, 3)
            c.text(u, 123, f"0{j + 1}", 29, PAPER, 3, "mm")
            c.text(u, 201, name, 22, PAPER, 1, "mm")
            if j < 3:
                c.poly([(u + 55, 116), (u + 69, 124), (u + 55, 132)], GOLD)
    else:
        for j in range(10):
            c.line(
                [(x, 144 + 29 * cos(0.032 * x + 0.13 * j) + 7 * j) for x in range(182, 519, 4)], TEAL, 2
            )
        for i in range(4):
            c.circle(410, 90, 26 + 19 * i, None, "#296479", 2)
        c.circle(410, 90, 12, GOLD)
        c.text(27, 54, "CHANGWANG   /   FORUM", 20, ICE, 3)
        c.text(24, 111, "长望讲堂", 47, PAPER)
        c.text(27, 190, "从观测到预报", 25, GOLD)
    return c


def monitor(page):
    if page == 9:
        return exhibit(5)
    c = Canvas(512, 256, "#081c2e")
    c.rect(4, 4, 508, 41, "#1a3b50")
    c.circle(23, 23, 6, MINT)
    c.text(
        43, 21, ("temperature.py", "", "weather_08_14.csv", "TEMP   /   XY GRID")[page - 8], 22, ICE, 3
    )
    if page == 8:
        code = (
            "import matplotlib.pyplot as plt",
            "h = range(8, 15)",
            "t = [8,10,14,17,14,13,11]",
            'plt.plot(h, t, marker="o")',
            'plt.xlabel("Hour")',
            'plt.ylabel("Temp / C")',
            "plt.show()",
        )
        for n, row in enumerate(code):
            c.text(26, 63 + 27 * n, n + 1, 18, "#6297b3", 2)
            c.text(66, 63 + 27 * n, row, 22, (GOLD, ICE, ICE, MINT, PAPER, PAPER, MINT)[n], 2)
    elif page == 10:
        for j, label_ in enumerate(("TIME", "TEMP", "DELTA", "MEAN")):
            c.text(84 + j * 113, 62, label_, 19, MINT, 3, "mm")
            for n, (h, q) in enumerate(zip(HOUR, TEMP)):
                row = (
                    f"{h:02d}:00",
                    f"{q:.1f}",
                    f"{DELTA[n - 1]:+d}" if n else "--",
                    f"{MEAN[n - 1]:.1f}" if 0 < n < 6 else "--",
                )
                c.text(84 + j * 113, 86 + n * 23, row[j], 20, GOLD if n == 3 else PAPER, 2, "mm")
    else:
        colours = (
            "#173552",
            "#16597a",
            "#237d85",
            "#2da381",
            "#57c990",
            "#c4db86",
            "#eec967",
            "#e89848",
            "#d15731",
        )
        for j in range(53):
            for k in range(22):
                v = exp(-0.006 * (j - 35) ** 2 - 0.019 * (k - 9) ** 2) + 0.23 * cos(0.22 * j + 0.39 * k)
                x, y = 19 + 7 * j, 59 + 8 * k
                c.rect(x, y, x + 7, y + 8, colours[max(0, min(8, round(1.3 + 5.9 * v)))])
        for i, col in enumerate(colours):
            c.rect(416, 221 - 19 * i, 437, 240 - 19 * i, col)
            c.text(448, 230 - i * 19, 4 + i * 2, 15, PAPER, 2)
    return c


def chalk(index):
    c = Canvas(1024, 256, "#173f37")
    if index == 12:
        c.text(40, 48, "逐小时温差", 37, PAPER, 0)
        c.text(325, 46, "ΔT = T(t) − T(t − 1)", 34, GOLD, 4)
        c.line([(32, 85), (976, 85)], "#92b4a6")
        for j, col in enumerate(("时刻", "气温 / °C", "温差 / °C")):
            c.text(42, 113 + 51 * j, col, 25, ICE, 4)
            for k in range(7):
                value = (f"{8 + k:02d}", TEMP[k], f"{DELTA[k - 1]:+d}" if k else "--")[j]
                c.text(
                    257 + 111 * k,
                    111 + 51 * j,
                    value,
                    31,
                    GOLD if j == 2 and k == 2 else PAPER,
                    3,
                    "mm",
                )
    else:
        c.text(40, 45, "三点滑动平均", 36, PAPER, 0)
        c.text(40, 111, "取前一时刻、当前时刻与后一时刻", 27, ICE, 0)
        c.text(41, 181, "(14 + 17 + 14) ÷ 3 = 15 °C", 32, GOLD, 4)
        for pts, col in (
            ([(590 + 61 * i, 318 - 13 * q) for i, q in enumerate(TEMP)], MINT),
            ([(651 + 61 * i, 318 - 13 * q) for i, q in enumerate(MEAN)], GOLD),
        ):
            c.line(pts, col, 4)
            for x, y in pts:
                c.circle(x, y, 6, col)
        c.text(587, 49, "原始", 24, MINT)
        c.text(706, 49, "平均", 24, GOLD)
    return c


def placard(index):
    big = index < 18
    w, h = (512, 128) if big else (256, 64)
    c = Canvas(w, h, DEEP if index < 18 else "#0f5964")
    if index == 31:
        for j in range(4):
            for i in range(26):
                x, y = 11 + i * 9, 11 + j * 13
                c.rect(x, y, x + 5, y + 8, "#142427")
                if j == 0:
                    c.rect(x, y, x + 5, y + 2, GOLD if i % 4 == 0 else MINT)
        return c
    if index == 32:
        c.rect(0, 0, 256, 64, "#182632")
        for j in range(6):
            c.line([(13, 9 + 9 * j), (242, 9 + 9 * j)], "#56626a", 4)
        return c
    if index == 33:
        c.rect(0, 0, 256, 64, "#14232e")
        for j in range(4):
            for i in range(15):
                x, y = 9 + i * 16, 7 + j * 13
                c.rect(x, y, x + (45 if (i == 6 and j == 3) else 12), y + 10, "#56626a")
        return c
    words = (
        "长望楼  ·  信息中心",
        "202  天气数据机房",
        "长望讲堂",
        "数据之窗",
        *TOPICS,
        "楼梯   /   电梯",
        "二层出口",
        "数据采集",
        "校园网络",
        "信息中心",
    )
    c.rect(7, 7, 12, h - 7, GOLD)
    c.text(5 + w // 2, h // 2 - 1, words[index - 14], 49 if big else 27, PAPER, 1, "mm", w - 34)
    return c


def atlas():
    out = Image.new("RGB", (2048, 2048))
    for i in range(34):
        canvas = (
            slide(i)
            if i < 4
            else exhibit(i)
            if i < 8
            else monitor(i)
            if i < 12
            else chalk(i)
            if i < 14
            else placard(i)
        )
        w, h = canvas.size
        base = 0 if i < 4 else 1024 if i < 12 else 1536 if i < 14 else 1792 if i < 18 else 1920
        start = 0 if i < 4 else 4 if i < 12 else 12 if i < 14 else 14 if i < 18 else 18
        row, col = divmod(i - start, 2048 // w)
        # Extend the last visible row and column into three-pixel gutters.
        cell = canvas.finish().resize((w - 6, h - 6), Image.Resampling.LANCZOS)
        pixels = np.pad(np.asarray(cell), ((3, 3), (3, 3), (0, 0)), mode="edge")
        out.paste(Image.fromarray(pixels), (w * col, base + h * row))
    return out


if __name__ == "__main__":
    target = ROOT / "Play/art/changwang_rooms.png"
    atlas().save(target, optimize=True)
    print("Changwang interior atlas, 34 panels", target)
