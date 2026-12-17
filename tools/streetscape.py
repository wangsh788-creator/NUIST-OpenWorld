"""One opaque material atlas for the new streets and canteen.
No reference photographs, fonts or images of people are packaged here.
"""

from pathlib import Path
import hashlib
import random

import numpy as np
from PIL import Image, ImageDraw
import facade_textures as ft


def brick():
    """Running bond with slightly irregular fired faces and recessed mortar."""
    wall = ft.mat("white_plaster_02", 0xCDA88A, 0.84, w=1008, h=504)
    d = ImageDraw.Draw(wall)
    rng = random.Random(1426)
    for row in range(24):
        y = row * 21
        for x in range(-21 * (row % 2), 1008, 42):
            tone = rng.choice((0xB25F3F, 0xC5784C, 0xC67C53, 0xD28C59, 0xB96A49, 0xC87750))
            d.rectangle((x, y + 1, x + 39, y + 19), fill=ft.tint(tone, rng.uniform(0.94, 1.04)))
            d.line((x, y + 1, x + 39, y + 1), fill=ft.tint(tone, 1.19))
            d.line((x + 39, y + 3, x + 39, y + 19), fill=ft.tint(tone, 0.8))
            d.line((x + 1, y + 19, x + 39, y + 19), fill=ft.tint(tone, 0.73))
    return ft.grain(wall, 59, 4.7)


def rainscreen(stone):
    col = 0xE3DED2 if stone else 0xCEC9BB
    tile = ft.mat(
        "white_plaster_02" if stone else "concrete_wall_007", col, 0.76 if stone else 0.35, repeats=1
    )
    a = np.asarray(tile, np.float32)
    y, x = np.mgrid[:504, :504]
    rng = np.random.default_rng(7264 if stone else 7259)
    for _ in range(48):
        center = rng.integers(504)
        spread = rng.uniform(0.75, 8.0)
        shape = np.exp(-(((x - center) / spread) ** 2)) * np.exp(-y / rng.uniform(28.0, 124.0))
        a -= (rng.uniform(4, 15) * shape)[..., None]
    if not stone:
        a += (7.4 * np.cos(x / 145 + y / 480) - 5 * np.cos(x / 52))[..., None]
    tile = ft.pic(a)
    ft.rect(tile, 0, 0, 504, 2, 0x938C7D)
    ft.rect(tile, 0, 2, 504, 3, 0xF5EFDE)
    if not stone:
        ft.rect(tile, 0, 0, 3, 504, 0x82796E)
        ft.rect(tile, 3, 0, 5, 504, 0xEFECE1)
    return tile


def daylight(variant):
    """Interior glimpses behind the glass. Draw each level at the same horizon."""
    w, h = 504, 504
    image = Image.new("RGB", (w, h))
    ft.glass(image, 0, 0, w, h, variant * 13 + 565, False, True)
    v, u = np.mgrid[:h, :w] / 504.0
    rng = random.Random(20262 + variant)
    a = np.asarray(image, np.float32) * (0.64 if variant != 3 else 0.53)
    d = ImageDraw.Draw(image)
    # Dining-room ceiling, suspended pendants and strips.
    d.polygon([(0, 0), (503, 0), (503, 132), (0, 161)], (54, 64, 66))
    for k in range(4):
        cx = 54 + 118 * k
        d.line((cx, 12, cx + 57, 139), fill=(92, 99, 96), width=3)
    for k in range(2):
        cx = 83 + k * 261 + rng.randrange(55)
        cy = 100 + rng.randrange(65)
        d.line((cx, 1, cx, cy), fill=(126, 127, 116), width=2)
        d.ellipse((cx - 13, cy - 8, cx + 13, cy + 9), fill=(209, 207, 181))
    for cy in (40, 87):
        d.line((89, cy, 260, cy - 5), fill=(170, 181, 170), width=4)
    # Counter, distant windowline and chair backs visible in parallax.
    for x in range(6, 475, 79):
        top = 215 + rng.randrange(26)
        d.rectangle((x, top, x + 69, 309), fill=(94, 112, 117))
        d.rectangle((x + 2, top + 2, x + 32, 302), fill=(47, 65, 73))
    d.rectangle((0, 294, 503, 303), fill=(74, 72, 61))
    for x in range(rng.randrange(-70, 0), 504, 89):
        bottom = 423 + rng.randrange(28)
        d.rounded_rectangle((x, bottom - 68, x + 67, bottom), radius=7, outline=(37, 46, 49), width=8)
        d.rectangle(
            (x + 3, bottom - 65, x + 64, bottom - 33),
            fill=rng.choice(((105, 93, 71), (80, 109, 111), (114, 101, 77))),
        )
        d.line((x + 8, bottom - 27, x + 3, 503), fill=(43, 54, 60), width=4)
        d.line((x + 59, bottom - 27, x + 63, 503), fill=(47, 57, 62), width=4)
    if variant in (1, 2):
        # Soft gathered linen curtains behind alternating upper panes.
        p = u if variant == 1 else 1 - u
        edge = (0.78 if variant == 1 else 0.48) + 0.055 * np.cos(v * 6.3)
        folds = p * 62 + (1.0 - v) * np.sin(20 * p)
        value = 39 * np.sin(folds) + 15 * np.sin(2 * folds) + 5 * np.sin(3.86 * folds)
        cloth = np.array([206, 205, 188]) + (value - 29 * v)[..., None]
        mask = (p < edge) & (v < 0.94 + 0.012 * np.cos(folds))
        image = ft.pic(np.where(mask[..., None], cloth, np.asarray(image)))
    result = a * 0.4 + np.asarray(image) * 0.81
    # Highlights coming from the high sky and trees opposite.
    ridge = 0.32 + 0.066 * np.sin(5 * u + variant) + 0.032 * np.sin(19 * u)
    result += (np.clip((ridge - v) * 3.0, 0.0, 1.0) * 16.0)[..., None]
    result += (np.exp(-(((u + 0.29 * v - 0.61) / 0.052) ** 2)) * 8.0)[..., None]
    return ft.grain(ft.pic(result), 925 + variant, 1.65)


def main():
    import east_street
    import oufang_facade

    ft.check_materials()
    atlas = Image.new("RGB", (2048, 2048), 0x304752)
    east_street.paint(atlas, 0, 0, 2048, 512)
    oufang_facade.paint(atlas, 0, 512, 2048, 512)
    ft.put(atlas, brick(), (4, 1028, 1008, 504))
    for k in range(2):
        ft.put(atlas, rainscreen(k == 0), (1028 + k * 512, 1028, 504, 504))
    for k in range(4):
        ft.put(atlas, daylight(k), (4 + k * 512, 1540, 504, 504))
    out = Path(__file__).resolve().parents[1] / "Play/art/streetscape.jpg"
    atlas.save(out, quality=96, subsampling=0, optimize=True)
    print(out.name, out.stat().st_size, hashlib.sha256(out.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
