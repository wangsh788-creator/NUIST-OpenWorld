"""Build the east gym's display faces and LED glyphs. No external artwork."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
S = 3
im = Image.new("RGB", (1024 * S, 512 * S), "#000000")
d = ImageDraw.Draw(im)


def xy(values):
    return tuple(round(x * S) for x in values)


def box(coords, colour):
    d.rectangle(xy(coords), fill=colour)


def poly(points, colour):
    d.polygon([xy(p) for p in points], fill=colour)


def line(points, colour, width):
    d.line([xy(p) for p in points], fill=colour, width=round(width * S), joint="curve")


def circle(cx, cy, r, colour):
    d.ellipse(xy((cx - r, cy - r, cx + r, cy + r)), fill=colour)


def arc(coords, start, end, colour, width):
    d.arc(xy(coords), start, end, fill=colour, width=round(width * S))


def label(text, x, y, sz, colour):
    font = ImageFont.truetype("C:/Windows/Fonts/msyhbd.ttc", sz * S)
    x0, y0, x1, y1 = d.textbbox((0, 0), text, font=font)
    d.text((round(x * S - (x0 + x1) / 2), round(y * S - (y0 + y1) / 2)), text, colour, font)


ink = "#081521"
navy = "#10283c"
ivory = "#f7f6df"
aqua = "#a9e9e6"
amber = "#ffb458"
off = "#000000"
# CourtScore.h addresses two 768 x 256 faces and 16 cells of 64 x 128.
for y in (0, 256):
    box((0, y, 767, y + 255), ink)
    box((6, y + 6, 761, y + 249), navy)
    box((9, y + 9, 758, y + 246), ink)
    for x in (14, 706):
        for i in range(3):
            u = x + i * 18
            poly([(u, y + 236), (u + 6, y + 225), (u + 15, y + 225), (u + 9, y + 236)], "#36728b")
# Active. Keep black wells behind the illuminated numerals.
for x, heading, colour in [(131, "得  分", "#165782"), (637, "命中 / 出手", "#923c29")]:
    box((x - 115, 16, x + 115, 70), colour)
    label(heading, x, 43, 39 if x == 131 else 34, ivory)
    box((x - 115, 76, x + 115, 217), off)
for x in (255, 513):
    box((x - 1, 20, x + 1, 221), "#2d5367")
label("校园时间", 384, 32, 27, aqua)
box((265, 56, 503, 145), off)
box((265, 156, 503, 219), "#0d3244")
label("连中", 320, 188, 36, ivory)
box((378, 159, 500, 216), off)


# Standby. A ball and a hoop frame the session name and university clock.
def ball(cx, cy, r):
    circle(cx, cy, r, "#f8853a")
    arc((cx - r + 6, cy - r + 6, cx + r - 6, cy + r - 6), 173, 274, "#ffbe72", r * 0.05)
    line([(cx - 0.94 * r, cy + 0.342 * r), (cx + 0.94 * r, cy - 0.342 * r)], ink, r * 0.086)
    line([(cx - 0.342 * r, cy - 0.94 * r), (cx + 0.342 * r, cy + 0.94 * r)], ink, r * 0.086)
    arc((cx - 1.46 * r, cy - 0.70 * r, cx - 0.39 * r, cy + 1.13 * r), -62, 53, ink, r * 0.09)
    arc((cx + 0.39 * r, cy - 1.13 * r, cx + 1.46 * r, cy + 0.70 * r), 116, 238, ink, r * 0.09)


for j in range(5):
    y = 449 + j * 7
    line([(27, y), (121 + j * 6, y), (223 + j * 3, y - 82)], "#194866", 3)
    line([(531 - j * 3, y - 82), (624 - j * 6, y), (741, y)], "#194866", 3)
ball(134, 371, 72)
for x in (571, 635, 699):
    line([(x, 305), (x, 332)], "#246383", 5)
line([(546, 360), (546, 292), (724, 292), (724, 360)], "#5286a0", 5)
line([(606, 352), (606, 321), (664, 321), (664, 352)], ivory, 4)
for i in range(7):
    x = i - 3
    line([(635 + x * 16, 359), (635 + x * 11, 429)], aqua, 3)
for i in range(5):
    n = 47 - 3 * i
    line([(635 - n, 362 + i * 14), (635 + n, 362 + i * 14)], aqua, 3)
box((576, 351, 694, 361), "#f88236")
label("投篮练习", 384, 331, 69, ivory)
label("校园时间", 384, 396, 23, aqua)
box((265, 416, 503, 486), off)
for x in (258, 452):
    box((x, 395, x + 57, 397), "#5aa8ae")


# Seven-segment cells. Faceted ends leave a narrow black gap at each join.
def horizontal(y):
    return [(9, y), (14, y - 5), (50, y - 5), (55, y), (50, y + 5), (14, y + 5)]


def vertical(x, y):
    return [(x, y), (x + 5, y + 5), (x + 5, y + 37), (x, y + 42), (x - 5, y + 37), (x - 5, y + 5)]


segments = [
    horizontal(15),
    vertical(54, 19),
    vertical(54, 67),
    horizontal(113),
    vertical(10, 67),
    vertical(10, 19),
    horizontal(64),
]
masks = ("abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "acdefg", "abc", "abcdefg", "abcdfg")
for i in range(16):
    ox = 768 + 64 * (i % 4)
    oy = 128 * (i // 4)

    def mark(points, colour="#ffffff"):
        poly([(x + ox, y + oy) for x, y in points], colour)

    if i < 10:
        for letter, vertices in zip("abcdefg", segments):
            mark(vertices, "#ffffff" if letter in masks[i] else "#221f1c")
    elif i == 10:
        for y in (39, 89):
            circle(ox + 32, oy + y, 9, "#ffffff")
    elif i == 11:
        mark([(3, 113), (47, 12), (61, 12), (17, 113)])
    elif i == 12 or i == 13:
        mark(horizontal(64))
        if i == 12:
            mark([(26, 38), (38, 38), (38, 90), (26, 90)])
    elif i == 14:
        box((ox, oy, ox + 63, oy + 127), "#ffffff")
    # Cell 15 is solid black.
out = ROOT / "Play/art/court_led.png"
im.resize((1024, 512), Image.Resampling.LANCZOS).save(out, compress_level=9)
print(out, out.stat().st_size)
