"""Typeset the library plaques and the original in-game collection."""

from pathlib import Path
from functools import lru_cache
from math import sin, cos, pi
from random import Random
import re
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
text = (ROOT / "Unreal/Source/Ningliu/LibraryPages.h").read_text(encoding="utf-8")


# 书架标牌和书封共用游戏里的目录，改排版不会改变书名及顺序。
def table(name):
    entries = re.search(rf"\b{name}\s*\[\s*\]\s*=\s*\{{(.*?)\}}\s*;", text, re.S)
    if not entries:
        raise ValueError(f"LibraryPages.h 缺少 {name} 数组")
    return entries.group(1)


books = re.findall(r'\{\s*"([^"]+)"\s*,\s*\{', table("catalogue"))
floors = re.findall(r'"([^"]+)"', table("collections"))
assert len(books) == 14 and len(floors) == 7
sheet = Image.new("RGB", (2048, 1024), "#203337")
cream = "#f8f0d9"
gold = "#efc988"
dark = "#153036"
colours = ["#19514f", "#6c3546", "#25567c", "#2a5769", "#553c76", "#654634", "#185058"]


@lru_cache(64)
def face(n, bold):
    return ImageFont.truetype("C:/Windows/Fonts/" + ("msyhbd.ttc" if bold else "msyh.ttc"), n)


def word(draw, x, y, value, n, ink, bold=True):
    f = face(n, bold)
    l, t, r, b = draw.textbbox((0, 0), value, font=f)
    draw.text((round(x - (l + r) / 2), round(y - (t + b) / 2)), value, font=f, fill=ink)


def plaque(i, title, caption):
    img = Image.new("RGB", (512, 128), colours[i - 8] if 8 <= i < 15 else dark)
    d = ImageDraw.Draw(img)
    d.rectangle((6, 6, 505, 121), outline="#ae996e", width=2)
    if i < 2 or i >= 8:
        code = ["南门", "北门"][i] if i < 2 else str(i - 7) + "F" if i < 15 else "出口"
        d.rectangle((9, 9, 132, 118), fill=gold)
        word(d, 71, 65, code, 50 if i < 2 or i == 15 else 65, dark)
        x = 318
    else:
        x = 256
        for xx in [48, 464]:
            d.polygon([(xx, 53), (xx + 10, 64), (xx, 75), (xx - 10, 64)], gold)
    word(d, x, 50, title, 52 if len(title) < 6 else 48, cream)
    word(d, x, 99, caption, 19, gold)
    sheet.paste(img, (512 * (i % 4), 128 * (i // 4)))


labels = [
    ("图书馆", "SOUTH ENTRANCE"),
    ("图书馆", "NORTH ENTRANCE"),
    ("读者服务台", "READER SERVICES"),
    ("图书馆", "NUIST   LIBRARY"),
    ("西区书架", "WEST STACKS"),
    ("东区书架", "EAST STACKS"),
    ("阅览区", "READING ROOM"),
    ("北窗静读区", "QUIET READING"),
]
labels += list(
    zip(
        floors,
        [
            "CAMPUS STORIES",
            "LITERATURE & ART",
            "GEOGRAPHY",
            "ATMOSPHERIC SCIENCE",
            "MATHEMATICS & COMPUTING",
            "ENGINEERING",
            "LOCAL HISTORY",
        ],
    )
)
labels.append(("一楼门厅", "EXIT  /  LOBBY"))
for i, pair in enumerate(labels):
    plaque(i, *pair)

# Bound volumes with a debossed spine, staggered title, and seven original
# families of artwork, shared by the reader and the physical display shelf.
for i, title in enumerate(books):
    col = colours[i // 2]
    base = col if i % 2 == 0 else cream
    ink = cream if not i % 2 else col
    warm = gold if not i % 2 else "#bc7448"
    img = Image.new("RGB", (128, 256), base)
    d = ImageDraw.Draw(img)
    d.rectangle((7, 7, 120, 248), outline=warm)
    d.line((14, 0, 14, 255), warm, 2)
    word(d, 68, 25, "N U I S T", 12, ink)
    d.line((26, 40, 109, 40), warm, 1)
    per_column = 4 if len(title) <= 4 else (len(title) + 1) // 2
    for n, ch in enumerate(title):
        x = 68 if len(title) <= 4 else 85 - n // per_column * 36
        word(
            d,
            x,
            66 + (4 - per_column) * 11 + (n % per_column) * 28,
            ch,
            23 if len(title) > 6 else 25,
            ink,
        )
    kind = i // 2
    if kind == 0:
        for j in range(6):
            x = 29 + j * 13
            d.rectangle((x, 192, x + 5, 216), fill=ink)
        d.rectangle((22, 186, 109, 191), fill=warm)
        d.rectangle((23, 217, 108, 220), fill=ink)
        d.polygon([(19, 185), (64, 168), (113, 185)], ink)
    elif kind == 1:
        for k in range(4):
            d.arc(
                (29 + k * 5, 172 + k * 2, 113 - k * 3, 225 - k * 2), 185, 348, ink if k % 2 else warm, 2
            )
        d.line((31, 209, 61, 202, 102, 211), ink, 2)
    elif kind == 2:
        for k in range(7):
            d.line(
                [(21 + x, 190 + k * 5 + 8 * sin((x + k * 7) * 0.085)) for x in range(90)],
                ink if k % 3 else warm,
                1,
            )
    elif kind == 3:
        for r in range(4, 30, 6):
            d.ellipse((64 - r, 196 - r, 64 + r, 196 + r), outline=ink)
        d.line((64, 196, 90, 182), warm, 3)
        d.ellipse((49, 201, 56, 208), fill=warm)
    elif kind == 4:
        for k in range(16):
            a = k * pi / 8
            d.line(
                (66 + 31 * cos(a), 196 + 25 * sin(a), 66 + 29 * cos(a * 3), 196 + 23 * sin(a * 3)),
                ink if k % 2 else warm,
                1,
            )
    elif kind == 5:
        for n in range(3):
            d.line(
                [(21 + x, 198 + 20 * sin(x * 0.16 + n * 2)) for x in range(90)],
                ink if n % 2 else warm,
                2,
            )
    else:
        d.ellipse((74, 171, 98, 195), fill=warm)
        for k in range(3):
            d.line([(20 + x, 194 + 10 * k + 6 * sin(x * 0.073 + k)) for x in range(94)], ink, 2)
    word(d, 68, 235, f"{i + 1:02d}   /   14", 12, ink)
    sheet.paste(img, (i * 128, 512))
# The lift buttons and dual-flight stair plaques use the same floor labels.
for i in range(8):
    img = Image.new("RGB", (160, 240) if i < 7 else (324, 180), colours[i] if i < 7 else dark)
    d = ImageDraw.Draw(img)
    if i < 7:
        d.rectangle((8, 8, 151, 231), outline=gold, width=3)
        word(d, 80, 42, "F L O O R", 17, cream)
        word(d, 80, 116, f"{i + 1:02d}", 89, cream)
        word(d, 80, 200, "图书馆", 28, gold)
    else:
        word(d, 162, 26, "图书馆   /   目录检索", 22, cream)
        for j, name in enumerate(floors):
            d.rectangle((13, 48 + j * 17, 69, 58 + j * 17), fill=gold)
            word(d, 139, 53 + j * 17, name, 13, cream, False)
            d.rectangle((222, 49 + j * 17, 278 + j % 3 * 8, 58 + j * 17), fill="#558986")
    sheet.paste(
        img.resize((84, 84), Image.Resampling.LANCZOS), (1792 + 84 * (i % 3), 512 + 84 * (i // 3))
    )
# Lamps and spines stand slightly proud of these low-cost background runs.
rng = Random(21905)
spines = [
    "#925641",
    "#b28555",
    "#2f5e5c",
    "#25405b",
    "#998974",
    "#dbbf8e",
    "#6a393e",
    "#3e536c",
    "#bc9c6d",
    "#bd7458",
    "#3d464d",
    "#7d916c",
    "#d6ccb1",
    "#677978",
    "#3c6b81",
]
for i in range(8):
    img = Image.new("RGB", (512, 128), "#39322e")
    d = ImageDraw.Draw(img)
    x = 2
    while x < 510:
        width = rng.randrange(9, 25)
        y = rng.randrange(5, 32)
        col = rng.choice(spines)
        d.rectangle((x, y, x + width - 2, 124), fill=col)
        d.line((x + 1, y, x + 1, 124), "#baa38b")
        d.rectangle((x + 2, 106, x + width - 4, 119), fill="#e0d8bf")
        if width > 12:
            for j in range(rng.randrange(3, 7)):
                yy = y + 8 + j * 9
                d.rectangle(
                    (x + 4, yy, x + width - 6, yy + 5),
                    fill=rng.choice(["#bdaa8b", "#e6cea5", "#725842"]),
                )
        if x % 3 == 0:
            d.line((x + 1, y + 3, x + width - 3, y + 3), gold, 2)
        x += width
    sheet.paste(img, ((i % 4) * 512, 768 + (i // 4) * 128))
out = ROOT / "Play/art/library_print.png"
sheet.save(out, compress_level=9)
print(out, out.stat().st_size)
