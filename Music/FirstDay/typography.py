"""Title plate, three original chat notifications and the photograph-to-print transition."""

import os
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

IVORY = "#fffaf0"
GOLD = "#ffdc99"
S = 2


@lru_cache(None)
def font(face, size):
    return ImageFont.truetype(str(Path(os.environ["WINDIR"]) / "Fonts" / face), size)


def smooth(x):
    u = min(1, max(0, x))
    return u * u * (3.0 - 2 * u)


def place(im, layer, x, y, alpha=1.0):
    if alpha <= 0.002:
        return
    m = layer.getchannel("A")
    if alpha < 0.998:
        m = m.point(lambda z: z * alpha)
    im.paste(layer, (round(x), round(y)), m)


def spaced(d, x, y, message, face, size, gap, color):
    f = font(face, size * S)
    for c in message:
        d.text((round(x * S), round(y * S)), c, font=f, anchor="lm", fill=color)
        x += f.getlength(c) / S + gap
    return x


def shadow(layer, r=5, weight=0.84, offset=0):
    s = Image.new("RGBA", layer.size, "#041727")
    s.putalpha(layer.getchannel("A").filter(ImageFilter.GaussianBlur(r)).point(lambda v: v * weight))
    s.alpha_composite(layer, (0, -offset))
    return s


@lru_cache(None)
def endplate():
    w, h = 1010, 418
    layer = Image.new("RGBA", (w * S, h * S))
    d = ImageDraw.Draw(layer)
    spaced(d, 19, 52, "南京信息工程大学", "msyh.ttc", 31, 10, IVORY)
    x = spaced(d, 13, 191, "宁六路", "STZHONGS.TTF", 133, 7, IVORY)
    x = spaced(d, x + 3, 198, "219", "GARA.TTF", 185, 1, GOLD)
    spaced(d, x + 12, 191, "号", "STZHONGS.TTF", 133, 0, IVORY)
    spaced(d, 15, 355, "明天，还在这儿碰头？", "STXINGKA.TTF", 58, 3, GOLD)
    return shadow(layer.resize((w, h), Image.Resampling.LANCZOS), 6)


@lru_cache(None)
def attribution():
    layer = Image.new("RGBA", (410, 76))
    d = ImageDraw.Draw(layer)
    for k, line in enumerate(("© OpenStreetMap contributors", "openstreetmap.org/copyright")):
        d.text(
            (7, 18 + k * 26), line, font=font("segoeui.ttf", 19), anchor="lm", fill=(233, 236, 238, 212)
        )
    return shadow(layer, 3)


@lru_cache(None)
def pa():
    plate = Image.new("RGBA", (1060, 140))
    d = ImageDraw.Draw(plate)
    d.text(
        (535, 70),
        "下一站，信息工程大学。",
        font=font("msyhbd.ttc", 48),
        fill=IVORY,
        anchor="mm",
        stroke_width=2,
        stroke_fill=(9, 27, 45, 106),
    )
    return shadow(plate, 6)


@lru_cache(None)
def shade(last):
    if last:
        alpha = np.broadcast_to(110 * np.cos(np.linspace(0, np.pi / 2, 1350)) ** 2, (1080, 1350))
    else:
        alpha = np.broadcast_to(135 * np.sin(np.linspace(0, np.pi / 2, 340))[:, None] ** 2, (340, 1920))
    tile = Image.new("RGBA", (alpha.shape[1], alpha.shape[0]), "#091b2e")
    tile.putalpha(Image.fromarray(alpha.astype("uint8")))
    return tile


# Distinct avatars are drawn from simple shapes. Their palette follows the game newspaper.
MESSAGES = [
    (165, 274, "阿沐", "07:42", "傍晚气象楼前见！咱们拍张合照。"),
    (427, 533, "小岑", "08:10", "咱们办份小报吧，首期就印四张。"),
    (1230, 1330, "阿沐", "17:20", "我们仨都到了，就差你啦！"),
]


@lru_cache(None)
def alert(index):
    _, _, name, hour, body = MESSAGES[index]
    w, h = (848 if index != 2 else 746), 224
    pic = Image.new("RGBA", (w * S, h * S))
    d = ImageDraw.Draw(pic)

    def box(a):
        return tuple(round(z * S) for z in a)

    def oval(x, y, r, fill):
        d.ellipse(box((x - r, y - r, x + r, y + r)), fill=fill)

    def label(x, y, txt, sz, color, bold=False, anchor="lm"):
        d.text(
            (x * S, y * S),
            txt,
            fill=color,
            font=font("msyhbd.ttc" if bold else "msyh.ttc", sz * S),
            anchor=anchor,
        )

    d.rounded_rectangle(
        box((29, 26, w - 29, h - 35)),
        radius=32 * S,
        fill=(255, 252, 242, 246),
        outline=(255, 255, 255, 238),
        width=S,
    )
    if name == "阿沐":
        oval(104, 107, 47, "#2a666a")
        oval(116, 92, 17, "#ffc468")
        for x, y, r in [(88, 111, 11), (102, 105, 15), (117, 111, 11)]:
            oval(x, y, r, "#fff4db")
        d.rectangle(box((88, 112, 117, 122)), fill="#fff4db")
    else:
        oval(104, 107, 47, "#ac5034")
        d.polygon([box(pt) for pt in [(68, 107), (136, 79), (115, 135), (100, 114)]], fill="#fff2d3")
        d.polygon([box(pt) for pt in [(90, 114), (136, 79), (101, 115), (92, 129)]], fill="#f3ba66")
    label(175, 76, name, 33, "#103b43", True)
    label(265, 77, "室友群（4）", 26, "#446361")
    label(w - 67, 76, hour, 25, "#647876", anchor="rm")
    label(174, 137, body, 39, "#182e36")
    layer = pic.resize((w, h), Image.Resampling.LANCZOS)
    return shadow(layer, 13, 0.45, 4)


def decorate(im, i):
    if 12 <= i < 106:
        a = smooth((i - 12) / 8) * smooth((106 - i) / 7)
        place(im, shade(False), 0, 740, a)
        place(im, pa(), 430, 850, a)
    for j, (start, stop, *_) in enumerate(MESSAGES):
        if start <= i < stop:
            enter = smooth((i - start) / 10)
            leave = smooth((stop - i) / 9)
            p = alert(j)
            # Keep the student's backpack, facade names, faces and the classroom board clear.
            x, y = [(50, 49), (67, 800), (56, 51)][j]
            place(im, p, x, y + (21 if j == 1 else -31) * (1 - enter) + 7 * (1 - leave), enter * leave)
    if 1435 <= i <= 1523:
        a = smooth((i - 1435) / 16) * smooth((1524 - i) / 5)
        if a > 0.01:
            d = ImageDraw.Draw(im, "RGBA")
            for x, sx in [(292, 1), (1628, -1)]:
                for y, sy in [(137, 1), (951, -1)]:
                    d.line(
                        [(x + sx * 52, y), (x, y), (x, y + sy * 52)],
                        (255, 251, 235, round(185 * a)),
                        width=3,
                    )
    if i >= 1695:
        t = i - 1695
        a = smooth((t - 1) / 15)
        place(im, shade(True), 0, 0, a)
        place(im, endplate(), 115, 288 + 16 * (1 - a), a)
        place(im, attribution(), 126, 942, 0.93 * smooth((t - 6) / 16))
    return im


def reveal(photo, issue, j):
    """Printed in-game crop is 767 x 385. Use the actual high-resolution shutter frame until it seats."""
    # Native StoryHUD.inl takes a 55% vertical offset in the excess height.
    motion = smooth((j - 11) / 75)
    width = 767 + (1655 - 767) * motion - 28 * smooth((j - 86) / 115)
    height = width * 9 / 16
    cx = 953.5 + 6.5 * motion
    base = 356 - 0.55 * (767 * 9 / 16 - 385)
    cy = (base + 767 * 9 / 32) * (1 - motion) + 469.0 * motion
    left, top = cx - width / 2, cy - height / 2
    # Expose the two adjacent columns together only after their complete lines fit in the frame.
    # All rules, the heading and the photograph remain on the same continuous zoom.
    ink = smooth((j - 72) / 15)
    if ink < 1:
        issue = issue.copy()
        paper = ImageDraw.Draw(issue, "RGBA")
        for x0, x1 in ((192, 533), (1371, 1730)):
            paper.rectangle(
                (x0, 350, x1, 830), fill=(*issue.getpixel((388, 365)), round((1 - ink) * 255))
            )
    background = issue.resize(
        (1920, 1080), Image.Resampling.BICUBIC, box=(left, top, left + width, top + height)
    )
    # Animate the mask separately so the photo opens at native 16:9 without letterboxing.
    scale = 1920 / width
    x = round((570 - left) * scale)
    y = round((base - top) * scale)
    w = round(767 * scale)
    h = round(w * 9 / 16)
    crop = smooth((j - 12) / 25)
    cut_top = round((356 - base) * scale * crop)
    cut_bottom = round((base + 767 * 9 / 16 - 741) * scale * crop)
    if j <= 87:
        crisp = photo.resize((w, h), Image.Resampling.LANCZOS)
        region = crisp.crop((0, cut_top, w, h - cut_bottom))
        factor = 1 - smooth((j - 61) / 24)
        if factor < 1:
            old = background.crop((x, y + cut_top, x + w, y + h - cut_bottom))
            region = Image.blend(old, region, factor)
        background.paste(region, (x, y + cut_top))
    if j < 8:
        background = Image.blend(
            background, Image.new("RGB", background.size, "#fff9e8"), 0.74 * (1 - j / 8) ** 2
        )
    return background
