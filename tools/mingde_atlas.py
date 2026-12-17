"""Mingde wayfinding signs and four original corridor illustrations."""

from pathlib import Path
from functools import lru_cache
from math import pi, sin, cos
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
atlas = Image.new("RGB", (2048, 1024), "#162f43")
navy = "#133753"
teal = "#1d514e"
cream = "#fff4de"
gold = "#f4c17c"


@lru_cache(32)
def font(size, bold):
    return ImageFont.truetype("C:/Windows/Fonts/" + ("msyhbd.ttc" if bold else "msyh.ttc"), size)


def write(draw, x, y, t, size, colour=cream, bold=True):
    f = font(size, bold)
    l, u, r, b = draw.textbbox((0, 0), t, font=f)
    draw.text((round(x - (r + l) / 2), round(y - (u + b) / 2)), t, fill=colour, font=f)


labels = [
    ("明德楼 · 北楼", "MINGDE  /  NORTH", 0),
    ("明德楼 · 南楼", "MINGDE  /  SOUTH", 0),
    ("北楼   08–11", "NORTH WING", 2),
    ("南楼   01–07", "SOUTH WING", 2),
    ("西连廊", "WEST LINK", 0),
    ("北楼教室", "ROOMS   08 – 11", 0),
    ("南楼教室", "ROOMS   01 – 07", 0),
    ("北楼出口", "COURTYARD EXIT", 0),
    ("南楼", "WEST LINK", -1),
    ("南楼", "WEST LINK", 1),
    ("北楼", "WEST LINK", -1),
    ("北楼", "WEST LINK", 1),
    ("楼梯 · 电梯", "SOUTH WING", 1),
    ("气象长廊", "WEATHER GALLERY", 0),
    ("西连廊", "TO NORTH WING", -1),
    ("西连廊", "TO SOUTH WING", 1),
]
for k, (title, en, direction) in enumerate(labels):
    base = teal if k in (0, 2, 5, 10, 11, 14) else navy
    tile = Image.new("RGB", (512, 128), base)
    pen = ImageDraw.Draw(tile)
    pen.rounded_rectangle((5, 5, 506, 122), radius=8, outline="#dfbd86", width=3)
    x = 256
    if direction:
        cx = 447 if direction == 1 else 65
        x = 203 if direction == 1 else 309
        points = [(-31, -8), (3, -8), (3, -26), (33, 0), (3, 26), (3, 8), (-31, 8)]
        coords = [
            (cx + direction * a, 64 + b) if direction != 2 else (cx + b, 64 - a) for a, b in points
        ]
        pen.polygon(coords, fill=gold)
        pen.line(
            (cx + (-51 if direction == 1 else 51), 20, cx + (-51 if direction == 1 else 51), 108),
            fill="#738a86",
            width=2,
        )
    write(pen, x, 48, title, 49 if len(title) > 6 else 54)
    write(pen, x, 99, en, 20, gold)
    atlas.paste(tile, (k % 4 * 512, k // 4 * 128))
# Weather and campus studies for the linked gallery. The three shelf rails
# and the two freestanding boards all show works from this same series.
for k, (label, ink) in enumerate(
    zip(["湖面回声", "云层之间", "季风来信", "回廊日照"], ["#215f6d", "#315376", "#7d483c", "#3f5754"])
):
    tile = Image.new("RGB", (1024, 256), ink)
    p = ImageDraw.Draw(tile)
    p.rectangle((10, 10, 1013, 245), outline="#d7b582", width=2)
    write(p, 167, 54, f"明德楼     /     0{k + 1}", 21, gold)
    write(p, 167, 131, label, 49)
    p.line((61, 191, 271, 191), fill=gold, width=2)
    p.line((325, 34, 325, 220), fill=gold, width=2)
    if k == 0:
        p.ellipse((745, 49, 845, 149), fill=gold)
        for j in range(7):
            p.line(
                [
                    (363 + x, 127 + j * 13 + 11 * sin(x * 0.026 + j * 0.511) + 5 * cos(x * 0.047))
                    for x in range(603)
                ],
                fill=cream,
                width=3,
            )
    if k == 1:
        for j in range(8):
            x = 410 + j * 54
            p.arc(
                (x, 88 - 45 * sin(j * 0.52), x + 174, 207 - 46 * sin(j * 0.52)),
                182,
                358,
                fill=cream,
                width=5,
            )
        for j in range(11):
            p.line((472 + j * 38, 142 + 13 * (j % 3), 444 + j * 38, 189 + 13 * (j % 3)), gold, width=4)
    if k == 2:
        for i in range(1, 11):
            r = 11 * i
            p.line(
                [
                    (
                        665 + 1.96 * r * cos(j * pi / 96) + 0.366 * r * sin(j * pi / 24),
                        128 + 0.79 * r * sin(j * pi / 96),
                    )
                    for j in range(193)
                ],
                fill=cream,
                width=2,
            )
        for j in range(5):
            p.line((408 + j * 94, 191, 465 + j * 94, 63), gold, width=3)
    if k == 3:
        for i in range(7):
            x = 394 + i * 78
            p.rectangle((x, 105, x + 19, 190), fill=cream)
            p.line((x + 5, 188, x + 114, 211), gold, width=4)
        p.polygon([(367, 96), (635, 31), (901, 96)], fill=gold)
        p.rectangle((364, 188, 913, 195), fill=cream)
    atlas.paste(tile, ((k % 2) * 1024, 512 + (k // 2) * 256))
out = root / "Play/art/mingde_link.png"
atlas.save(out, compress_level=9)
print(out.name, out.stat().st_size)
