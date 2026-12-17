"""Native print atlas for Ou Fang. Layout matches StudyDisplay.inl.

All light paths and plots below are calculated in the project's print
coordinates. Only the resulting RGB texture enters a game distribution.
"""

from math import asin, cos, degrees, radians, sin, pi
from PIL import Image, ImageDraw
import numpy as np

from study_atlas import label, arrow, stroke, ring, ROOT

CREAM, INK, PAPER = "#f7f4e7", "#102c43", "#e4eff1"
SKY, BLUE, TEAL = "#bbe4f2", "#135c92", "#087570"
GOLD, RED, SEA = "#ffc055", "#c84d22", "#68dcca"
GLASS = 1.50
SAMPLES = (
    (0.130, 0.192),
    (0.198, 0.306),
    (0.287, 0.427),
    (0.376, 0.574),
    (0.463, 0.689),
    (0.571, 0.854),
)
SLOPE = sum(x * y for x, y in SAMPLES) / sum(x * x for x, _ in SAMPLES)


def text(d, x, y, s, pt=30, col=INK, font=1, width=975, align="lm"):
    label(d, x, y, s, pt, col, font, align, width)


def diagram(d, cx, cy, kind, scale=1.0, dark=False):
    """Angles measured from the normal. Ray endpoints follow Snell's law."""
    reflect = kind in (0, 2)
    inc = 45 if kind == 0 else 30 if kind == 1 else 52
    out = inc if reflect else degrees(asin(sin(radians(inc)) / GLASS))
    count = round(250 * scale)
    height = round(141 * scale)
    light, mid = (CREAM, SEA) if dark else (INK, TEAL)
    ray = GOLD if dark else RED
    size = round(22 * scale)
    if not dark:
        air, glass = "#eef8fa", "#c2dfe4"
        d.rectangle(
            (cx - count, cy - height, cx + count, cy + height), fill=glass if kind == 2 else air
        )
        d.rectangle((cx - count, cy, cx + count, cy + height), fill=air if kind == 2 else glass)
    text(d, cx - count + 14, cy - 24, "玻璃" if kind == 2 else "空气", size, light, 4)
    text(d, cx - count + 14, cy + 26, ["镜面", "玻璃", "空气"][kind], size, light, 4)
    for i in range(-height + 1, height - 4, 14):
        stroke(d, [(cx, cy + i), (cx, cy + i + 7)], light, 2)
    stroke(d, [(cx - count, cy), (cx + count, cy)], light, 3)
    if kind == 0:
        for x in range(cx - count + 10, cx + count, 17):
            stroke(d, [(x, cy + 1), (x - 8, cy + 10)], light, 2)

    def path(dir_, up, deg, c, incoming):
        dx, dy = dir_ * sin(radians(deg)), up * cos(radians(deg))
        l = min((count - 18) / abs(dx), (height - 9) / abs(dy))
        pt = lambda f: (cx + f * l * dx, cy + f * l * dy)
        stroke(d, [pt(0), pt(1)], c, 5)
        arrow(d, pt(0.81 if incoming else 0.3), pt(0.57), c, 5, 17)
        r = round(52 * scale)
        a0 = 270 if up < 0 else 90
        a1 = a0 - up * dir_ * deg
        d.arc((cx - r, cy - r, cx + r, cy + r), min(a0, a1), max(a0, a1), fill=c, width=3)
        val = f"{deg:.0f}°" if int(deg) == deg else f"{deg:.1f}°"
        shift = (102 if incoming else 94) if kind == 1 else (30 + int(deg * 0.28))
        text(d, cx + dir_ * shift * scale, cy + up * 92 * scale, val, size, c, 3, 99, "mm")

    path(-1, -1, inc, ray, True)
    path(1, -1 if reflect else 1, out, mid, False)
    ring(d, cx, cy, 5, light, 1, light)
    text(
        d,
        cx + 12,
        cy + (height - 19 if reflect else -height + 19),
        "法线",
        size - 2,
        light,
        4,
        83,
        "lm",
    )


def fit_plot(d, left, top, width, height, dark=False):
    fg, line, point = (CREAM, SEA, GOLD) if dark else (INK, TEAL, RED)
    grid = "#305867" if dark else "#bad3da"
    p = lambda x, y: (left + round(width * x / 0.65), top + height - round(height * y))
    for x in (0.2, 0.4, 0.6):
        stroke(d, [p(x, 0), p(x, 1)], grid, 1)
        text(d, *p(x, -0.092), f"{x:.1f}", 17, fg, 2, 65, "mm")
    for y in (0.25, 0.50, 0.75, 1.0):
        stroke(d, [p(0, y), p(0.65, y)], grid, 1)
        text(d, left - 8, p(0, y)[1], f"{y:.2f}", 15, fg, 2, 60, "rm")
    stroke(d, [p(0, 1), p(0, 0), p(0.65, 0)], fg, 3)
    stroke(d, [p(0, 0), p(0.65, 0.65 * SLOPE)], line, 4)
    for x, y in SAMPLES:
        ring(d, *p(x, y), 6, fg, 1, point)
    text(d, left + 12, top + 18, "sin i", 23, fg, 3)
    text(d, left + width - 4, top + height - 21, "sin r", 22, fg, 3, 99, "rm")


def slide(i):
    im = Image.new("RGB", (1024, 512), "#fcfbf7")
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 1023, 79), fill=INK)
    d.rectangle((0, 0, 12, 79), fill=GOLD)
    text(d, 35, 40, ["光的反射", "光的折射", "临界角与全反射", "用数据拟合折射率"][i], 40, CREAM)
    text(d, 981, 40, f"OPTICS   /   0{i + 1}", 26, SKY, 3, 343, "rm")
    if i < 3:
        diagram(d, 290, 255, i)
    else:
        fit_plot(d, 91, 125, 418, 250)
    d.rectangle((564, 111, 566, 397), fill="#b8d4d9")
    top, eq, mid, val, note = [
        ("镜面反射", "i = i′", "入射角与反射角相等。", "45° = 45°", "角度从垂直于镜面的法线量起。"),
        (
            "空气进入玻璃",
            "sin i = n sin r",
            "玻璃折射率取 1.50。",
            "r ≈ 19.5°",
            "由空气斜射入玻璃，光线向法线偏折。",
        ),
        (
            "玻璃进入空气",
            "sin C = 1 / n",
            "玻璃折射率取 1.50。",
            "52° > 41.8°",
            "入射角大于临界角，光在界面发生全反射。",
        ),
        (
            "演示数据  /  六组读数",
            "y = k x",
            "横轴为折射角的正弦值。",
            f"k ≈ {SLOPE:.2f}",
            "空气折射率取 1，过原点拟合的斜率给出玻璃折射率。",
        ),
    ][i]
    text(d, 603, 147, top, 29, BLUE)
    text(d, 603, 219, eq, 42, INK, 3, 385)
    text(d, 603, 286, mid, 25, INK, 4, 388)
    text(d, 603, 353, val, 42, RED, 3, 386)
    d.rectangle((0, 425, 1023, 511), fill=PAPER)
    text(d, 37, 466, note, 29, INK, 1, 948)
    return im


def board(i):
    im = Image.new("RGB", (1024, 256), "#173e3a")
    d = ImageDraw.Draw(im)
    functions = (
        (
            "几何光学    /    折射定律",
            "n sin r = sin i",
            "从空气进入玻璃，入射角增大时，折射角怎样变化？",
        ),
        (
            "数学建模    /    最小二乘",
            "k = Σ(xy) / Σ(x²)",
            "令 x = sin r，y = sin i。让残差平方和最小。",
        ),
    )
    headline, eq, note = functions[i]
    text(d, 36, 44, headline, 38, CREAM, 0)
    stroke(d, [(37, 76), (533, 75), (552, 77)], SEA, 2)
    text(d, 43, 131, eq, 47, GOLD, 0, 494)
    text(d, 33, 206, note, 28, CREAM, 0, 549)
    if i == 0:
        diagram(d, 795, 128, 1, 0.755, True)
    else:
        fit_plot(d, 657, 30, 319, 193, True)
    a = np.asarray(im).astype(float)
    rng = np.random.default_rng(219 + i)
    a += rng.uniform(-3.0, 3.0, (256, 1024, 1)) + rng.normal(0.0, 1.6, (256, 1, 1))
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))


def wall_title(i):
    im = Image.new("RGB", (1024, 256), INK if not i else "#ede8dc")
    d = ImageDraw.Draw(im)
    if i == 0:
        # Mark drawn with the same incident / reflected ray geometry.
        for n in range(4):
            stroke(
                d,
                [(55, 55 + n * 18), (126, 121 + n * 18), (197, 55 + n * 18)],
                SEA if n % 2 else GOLD,
                6,
            )
        text(d, 261, 85, "藕  舫  楼", 77, CREAM)
        text(d, 268, 181, "OU FANG  BUILDING", 37, SKY, 3, 583)
        stroke(d, [(821, 42), (821, 213)], "#6e8e9e", 3)
        text(d, 918, 107, "2F", 66, CREAM, 3, 120, "mm")
        text(d, 918, 178, "西门厅", 26, SKY, 1, 144, "mm")
    else:
        d.rectangle((17, 21, 27, 235), fill=BLUE)
        for j, (zh, en) in enumerate(
            (
                ("数学与统计学院", "SCHOOL OF MATHEMATICS AND STATISTICS"),
                ("物理与光电工程学院", "SCHOOL OF PHYSICS AND OPTOELECTRONIC ENGINEERING"),
            )
        ):
            text(d, 58, 48 + j * 115, zh, 44, BLUE)
            text(d, 60, 97 + j * 115, en, 25, INK, 2, 919)
    return im


def monitor(i):
    im = Image.new("RGB", (512, 256), "#0b2233")
    d = ImageDraw.Draw(im)
    if i:
        text(d, 24, 27, "LINEAR FIT", 22, SKY, 3)
        text(d, 482, 27, f"SLOPE  {SLOPE:.3f}", 23, GOLD, 3, 240, "rm")
        fit_plot(d, 71, 56, 401, 164, True)
    else:
        text(d, 23, 26, "CH1   2 V", 22, GOLD, 3)
        text(d, 173, 26, "CH2   2 V", 22, SEA, 3)
        text(d, 488, 26, "5 ms/div", 20, CREAM, 2, 130, "rm")
        for n in range(21):
            x = 26 + n * 23
            stroke(d, [(x, 50), (x, 234)], "#275263" if n != 10 else "#629298", 1)
        for n in range(9):
            y = 50 + 23 * n
            stroke(d, [(26, y), (486, y)], "#275263" if n != 4 else "#629298", 1)
        for a, v, c in ((0.0, 63.0, GOLD), (0.93, 42.0, SEA)):
            stroke(d, [(x + 26, 142 + v * sin(x * pi / 69 + a)) for x in range(461)], c, 3)
    return im


def poster(i):
    im = Image.new("RGB", (512, 256), "#fcfbf6")
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 511, 58), fill=TEAL if i else BLUE)
    text(d, 20, 31, "数学建模  /  观察残差" if i else "光电实验  /  寻找光路", 28, CREAM)
    if i:
        fit_plot(d, 62, 84, 216, 125)
    else:
        diagram(d, 153, 157, 0, 0.555, False)
    for j, line in enumerate(
        [["找到法线", "量出夹角", "比较两侧"], ["摆好坐标", "标出测量点", "比较斜率"]][i]
    ):
        text(d, 323, 103 + j * 53, line, 24, INK)
    return im


SIGNS = (
    "物理演示室",
    "光学实验室",
    "数模研讨室",
    "计算实验室",
    "自习阅览室",
    "研讨教室",
    "报告厅",
    "休息区",
    "西门出口",
    "电梯与楼梯",
    "藕舫楼",
    "实验须知",
    "反射与折射",
    "光学平台",
    "测量记录",
    "计算与拟合",
)


def room(i):
    title = SIGNS[i]
    col = "#0a5154" if i in (8, 9) else INK
    im = Image.new("RGB", (256, 128), col)
    d = ImageDraw.Draw(im)
    d.rectangle((18, 19, 59, 24), fill=SEA if i in (8, 9) else GOLD)
    text(d, 128, 71, title, 47, CREAM, 1, 226, "mm")
    return im


def main():
    atlas = Image.new("RGB", (2048, 2048))
    count = 0
    for fn, n, top in (
        (slide, 4, 0),
        (board, 2, 1024),
        (wall_title, 2, 1280),
        (monitor, 2, 1536),
        (poster, 2, 1536),
        (room, 16, 1792),
    ):
        for i in range(n):
            src = fn(i)
            w, h = src.size
            x = (i * w) % 2048 + (1024 if fn is poster else 0)
            y = top + (i * w) // 2048 * h
            # Duplicate the four border pixels for bilinear filtering.
            inner = np.asarray(src)[4:-4, 4:-4]
            cell = Image.fromarray(np.pad(inner, ((4, 4), (4, 4), (0, 0)), mode="edge"))
            assert x + w <= 2048 and y + h <= 2048
            atlas.paste(cell, (x, y))
            count += 1
    assert count == 28 and 1.49 < SLOPE < 1.51
    target = ROOT / "Play/art/oufang.png"
    atlas.save(target, compress_level=9)
    print(target.name, atlas.size, target.stat().st_size, "bytes,", count, "print panels")


if __name__ == "__main__":
    main()
