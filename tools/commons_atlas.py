"""Original lettering and graphics for dining rooms, the study halls and dorm.
Run after changing any names in CommonsSites.inl. All graphic marks are built
from primitives, so no downloaded logos or fonts are placed in the game data.
"""

from pathlib import Path
from functools import lru_cache
import re
from random import Random
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
source = (root / "Unreal/Source/Ningliu/CommonsSites.inl").read_text(encoding="utf-8")
names = re.findall(r'\{"([^"]+)"', source)[::2]
assert len(names) == 55 and names[0] == "中苑老食堂"
atlas = Image.new("RGB", (3072, 4096), "#184440")
cream = "#fff1cc"
mint = "#9adfcd"
rust = "#ac4026"
deep = "#143d3b"
honey = "#ffc36b"
navy = "#16334c"
sage = "#a2c9b4"
r = Random(2119)


@lru_cache(None)
def font(size, heavy):
    return ImageFont.truetype("C:/Windows/Fonts/" + ("msyhbd.ttc" if heavy else "msyh.ttc"), size)


def tile(n, fill):
    global d, l, t
    l = n % 6 * 512
    t = n // 6 * 256
    d = ImageDraw.Draw(atlas)
    d.rectangle((l, t, l + 511, t + 255), fill=fill)
    return d


def word(x, y, s, size, color, b=True, anchor="mm"):
    f = font(size, b)
    a, c, x1, y1 = d.textbbox((0, 0), s, font=f)
    xoff = (a + x1) // 2 if anchor == "mm" else a
    d.text((l + x - xoff, t + y - (c + y1) // 2), s, font=f, fill=color)


def box(x, y, w, h, fill, edge=None, stroke=1, radius=0):
    d.rounded_rectangle(
        (l + x, t + y, l + x + w, t + y + h), radius=radius, fill=fill, outline=edge, width=stroke
    )


def circle(x, y, rx, ry, color, edge=None, stroke=1):
    d.ellipse((l + x - rx, t + y - ry, l + x + rx, t + y + ry), fill=color, outline=edge, width=stroke)


def poly(v, color):
    d.polygon([(l + x, t + y) for x, y in v], fill=color)


def line(v, color, width):
    d.line([(l + x, t + y) for x, y in v], fill=color, width=width, joint="curve")


def stars(x, y, color):
    for k in range(3):
        h = 8 if k == 0 else 4
        a = x + k * 15
        b = y + h * k
        poly(
            [
                (a - h, b),
                (a - h * 0.2, b - h * 0.2),
                (a, b - h),
                (a + h * 0.25, b - h * 0.2),
                (a + h, b),
                (a, b + h * 0.3),
                (a, b + h),
            ],
            color,
        )


def skyline(dx, dy, a):
    box(dx - 33, dy - 69, 66, 69, cream)
    for j in range(4):
        for u in range(5):
            box(dx - 26 + 11 * u, dy - 61 + j * 15, 7, 9, a)
    box(dx - 8, dy - 92, 16, 23, deep)
    poly([(dx - 9, dy - 79), (dx + 9, dy - 79), (dx + 18, dy - 94), (dx - 18, dy - 94)], navy)
    circle(dx, dy - 111, 17, 17, cream, navy, 2)
    for q in (-8, 0, 8):
        line([(dx + q, dy - 126), (dx + q // 2, dy - 111), (dx + q, dy - 97)], sage, 1)
    line([(dx - 16, dy - 109), (dx + 16, dy - 109)], sage, 1)


# Plates 0-9. Yellow eggs, scallions and vegetables, not station logos.
for j, (label, sub, bg) in enumerate(
    [
        ("番茄鸡蛋面", "NOODLES", rust),
        ("青菜盖浇饭", "RICE", deep),
        ("金汤小馄饨", "WONTONS", "#275274"),
    ]
):
    tile(j, bg)
    box(11, 11, 489, 233, None, cream, 2, 7)
    circle(111, 140, 81, 79, cream)
    circle(111, 140, 69, 66, "#e29844" if j != 1 else "#edce93", bg, 2)
    if j == 0:
        for k in range(9):
            line(
                [(62 + k * 8, 114), (63 + k * 10, 139), (77 + 7 * k, 156), (72 + 7 * k, 182)], cream, 5
            )
        circle(127, 117, 31, 25, "#fff7df")
        circle(129, 117, 18, 15, "#ffba35")
        for x, y in [(70, 132), (97, 97), (113, 176)]:
            circle(x, y, 16, 13, "#db492c", "#983527", 3)
    elif j == 1:
        for k in range(22):
            circle(100 + r.randrange(-42, 42), 146 + r.randrange(-44, 39), 8, 4, "#fff8d8")
        for x, y in [(135, 149), (92, 98), (152, 118), (77, 143)]:
            circle(x, y, 21, 15, "#447b43", "#214930", 3)
    else:
        for x, y in [(111, 143), (87, 168), (144, 126), (121, 103), (79, 121), (142, 166)]:
            poly(
                [(x - 15, y - 8), (x - 2, y - 12), (x + 18, y - 1), (x + 2, y + 14), (x - 14, y + 9)],
                cream,
            )
            circle(x, y, 7, 6, "#bc7641")
    for k in range(17):
        circle(r.randrange(77, 145), r.randrange(105, 178), 3, 3, "#509450")
    line([(39, 107), (174, 41)], "#733c24", 6)
    line([(48, 117), (178, 48)], "#733c24", 6)
    word(229, 56, "0" + str(j + 1), 30, honey)
    line([(265, 56), (466, 56)], honey, 2)
    word(344, 125, label, 53, cream)
    word(344, 193, sub, 25, cream)
tile(3, deep)
word(256, 82, "取 餐 口", 64, cream)
word(256, 177, "PICK UP   /   请依次排队", 29, mint)
tile(4, navy)
word(256, 92, "餐 具 回 收", 55, cream)
word(256, 177, "TRAY RETURN", 24, mint)
tile(5, "#b4472d")
word(256, 91, "好好吃饭", 67, cream)
word(256, 180, "每一粒米，都等到你。", 26, cream)
tile(6, "#d78e42")
word(256, 109, "22", 136, navy)
word(256, 213, "Q I N   Y U A N", 24, cream)
tile(7, deep)
word(256, 84, "四 人 宿 舍", 54, cream)
word(256, 175, "OUR FIRST TERM", 24, mint)
tile(8, "#f8e9c6")
word(256, 91, "共享自习区", 55, deep)
word(256, 174, "QUIET PLEASE", 27, rust)
tile(9, navy)
word(256, 85, "出   口", 66, cream)
word(256, 181, "E X I T", 28, mint)
# Group print, poster, message board and four distinctive laptop screens.
tile(10, "#f5db89")
for k in range(130):
    col = "#b7dbde" if k < 94 else "#68b2ce"
    line([(0, k), (511, k)], col, 1)
circle(102, 69, 34, 34, cream)
skyline(255, 158, "#697e9b")
box(0, 157, 511, 98, "#5a8f68")
for a, col in enumerate([deep, rust, navy, "#d69942"]):
    x = 148 + a * 72
    circle(x, 151, 22, 24, "#412f33")
    circle(x, 158, 18, 21, "#eeb079")
    box(x - 28, 177, 56, 52, col, radius=14)
    line([(x - 15, 157), (x - 9, 157)], navy, 2)
    line([(x + 9, 157), (x + 15, 157)], navy, 2)
    line([(x - 5, 166), (x, 169), (x + 6, 166)], rust, 2)
box(10, 10, 490, 234, None, cream, 12)
tile(11, navy)
skyline(403, 212, "#6788a5")
circle(344, 73, 32, 32, honey)
word(158, 83, "给明天的风", 45, cream)
word(158, 144, "四人气象小报", 26, mint)
word(158, 196, "ISSUE   /   01", 21, honey)
tile(12, "#b97b4b")
for j in range(9):
    x = 22 + j % 5 * 92
    y = 19 + j // 5 * 124
    bg = [cream, "#e6edbb", "#e3b5a0", "#d2eadf"][j % 4]
    box(x, y, 84, 99, bg)
    circle(x + 42, y + 6, 3, 3, rust)
    word(
        x + 42,
        y + 25,
        ["巡测", "课程", "来信", "活动", "招新", "社团", "书单", "校车", "报到"][j],
        18,
        deep,
    )
    for k in range(4):
        box(x + 9, y + 46 + k * 10, 50 + (k * j) % 14, 2, "#9c9581")
for j in range(4):
    tile(13 + j, [navy, deep, "#414267", "#3e4765"][j])
    word(
        28,
        40,
        ["R A D A R", "L I B R A R Y", "R U N   /   100", "S K Y   N O T E S"][j],
        26,
        mint,
        True,
        "lm",
    )
    for k in range(8):
        box(34, 86 + k * 15, r.randrange(70, 238), 4, sage)
    circle(369, 139, 71, 71, None, mint, 3)
    stars(338, 98, honey)
    for k in (-1, 0, 1):
        line([(360 + k * 7, 163), (409, 102 + k * 7)], honey, 3)
for j in range(4):
    tile(17 + j, [deep, rust, navy, "#655132"][j])
    word(127, 126, "0" + str(j + 1), 116, cream)
    word(347, 96, ["窗边", "窗边", "门边", "门边"][j], 45, cream)
    word(347, 162, "左床" if not j % 2 else "右床", 31, mint)
tile(21, cream)
word(256, 74, "热水供应", 44, deep)
word(256, 149, "WATER", 26, rust)
tile(22, navy)
word(256, 99, "失物招领", 48, honey)
word(256, 177, "LOST & FOUND", 23, cream)
tile(23, cream)
word(256, 86, "小报社  /  招新", 46, deep)
word(256, 163, "我们在图书馆等你", 27, rust)
# Soft skyline beyond the panes. A planted sill hides the bottom join.
for j, (sky, trees, back) in enumerate(
    [
        ("#c2e1f3", "#386445", "#7ca286"),
        ("#c69179", "#293b49", "#655660"),
        ("#243451", "#152333", "#26354a"),
    ]
):
    tile(24 + j, sky)
    for k in range(7):
        x = k * 82
        y = r.randrange(89, 174)
        box(x, y, 70, 248 - y, ["#dacbbb", "#c7a587", "#394464"][j])
        for q in range(4):
            for m in range(3):
                box(
                    x + 4 + m * 22,
                    y + 6 + 15 * q,
                    17,
                    10,
                    honey if j == 2 and r.random() < 0.5 else "#586f7e",
                )
    for colour, level in [(back, 191), (trees, 226)]:
        for k in range(18):
            circle(25 + k * 27, level + r.randrange(-32, 11), 23, 29, colour)
        box(2, level, 508, 253 - level, colour)
tile(27, cream)
for k in range(135):
    line([(r.randrange(12, 511), k * 2 % 256), (r.randrange(12, 511), k * 2 % 256)], "#ebc983", 1)
tile(28, "#457a7b")
for k in range(20):
    line([(0, k * 14), (511, k * 14)], "#73a49a", 2)
for k in range(25):
    line([(k * 21, 0), (k * 21, 255)], "#335e70", 2)
tile(29, cream)
word(256, 100, "沁园生活", 61, rust)
word(256, 180, "QINYUAN    /    22", 27, deep)
for j, name in enumerate(names):
    cafe = "食堂" in name
    tile(30 + j, deep if cafe else navy)
    box(15, 15, 481, 226, None, honey, 2, 4)
    word(256, 103, name, min(72, 436 // len(name)), cream)
    word(256, 184, "CAMPUS DINING" if cafe else "RESIDENCE   /   219", 23, mint)
target = root / "Play/art/commons.png"
atlas.save(target, optimize=True)
print(target.name, len(names), atlas.size, target.stat().st_size)
