"""Architectural details shared by the campus structures."""

from geometry import *
import random

fog = mat("Pearl", "dddeda")
warm = mat("Stone", "c5c0b5")
light = mat("LightCement", "d2d0c9")
putty = mat("Clay", "aaa79f")
slate = mat("Basalt", "737d81")
rim = mat("Aluminium", "899699", "metal")
silver = mat("BrushedAluminium", "c6d0d2", "metal")
frame = mat("Frame", "44525a", "metal")
dark = mat("Reveal", "25313a")
deep = mat("InkGlass", "1e3c4d", "glass")
sea = mat("TurquoiseGlass", "386375", "glass")
sky = mat("HazeGlass", "648697", "glass")
soft = mat("PaleGlass", "90a3af", "glass")
peach = mat("WarmLight", "ffe3b0", "glow")
luminous = mat("MilkGlass", "ecfafa", "glow")
basalt = mat("IvoryTile", "e6e4db")
rail = mat("Galvanized", "96a1a5", "metal")
bronze = mat("Brass", "bd9361", "metal")
red = mat("Maroon", "a73d32")
rubber = mat("RoofSeal", "474e57")
green = mat("Copper", "427474", "metal")
iron = mat("DarkIron", "3c4750", "metal")
tile = mat("Tile", "918d84")


def windows(
    s,
    x,
    z,
    w,
    h,
    rng=None,
    y=0,
    cols=3,
    lightChance=0.085,
    framed=True,
    sill=False,
    palette=(sea, sea, deep, sky),
    blinds=True,
):
    """An inexpensive recessed glazed bay with anodised crossbars and an inset blind."""
    glass = rng.choice(palette) if rng else sea
    if rng and rng.random() < lightChance:
        glass = peach
    if framed:
        s.panel(dark, x, y - 0.019, z - 0.055, w + 0.115, h + 0.10)
    s.panel(glass, x, y - 0.039, z, w, h)
    if blinds and glass != peach and rng and rng.random() < 0.21:
        hh = h * rng.uniform(0.18, 0.86)
        s.panel(soft, x, y - 0.044, z + h - hh, w, hh)
    for i in range(1, cols):
        s.panel(rim, x - w * 0.5 + w * i / cols, y - 0.061, z, 0.046, h)
    s.panel(frame, x, y - 0.058, z + h * 0.72, w, 0.05)
    if sill:
        s.box(light, x, y - 0.077, z - 0.134, w + 0.19, 0.16, 0.093)


def stripes(s, x, z, w, h=1.36, y=0, count=6):
    s.panel(frame, x, y - 0.03, z, w, h)
    for i in span(count, h / count, h / 2 + z):
        s.panel(rail, x, y - 0.048, i, w, h / count * 0.56)


def stairs(m, w, d, h, steps, sides=True):
    # Local north side at y=0 is the top of the stair.
    for j in range(steps):
        m.step(0, -(steps - j - 0.5) * d / steps, w, d / steps + 0.004, h * (j + 1) / steps)
        m.box(
            light if j % 2 else warm,
            0,
            -(steps - j - 0.5) * d / steps,
            -0.07,
            w,
            d / steps + 0.005,
            h * (j + 1) / steps + 0.07,
        )
        m.box(putty, 0, -(steps - j) * d / steps - 0.014, h * (j + 1) / steps - 0.05, w, 0.04, 0.046)
    if sides:
        for s in [-1, 1]:
            x = s * (w / 2 - 0.36)
            for i in range(4):
                z = h * (i + 0.33) / 4
                y = -(1 - (i + 0.33) / 4) * d
                m.tube(rail, (x, y, z), (x, y, z + 0.884), 0.042, 6)
            m.tube(silver, (x, -d, 0.88), (x, 0, 0.88 + h), 0.068, 6)


def roof(s, w, d, h, edge=0.63):
    s.floor(rubber, 0, 0, h + 0.015, w - 0.14, d - 0.14)
    for m, len0 in (
        (s.place(0, -d / 2), w),
        (s.place(0, d / 2), w),
        (s.place(-w / 2, 0, 0, pi / 2), d),
        (s.place(w / 2, 0, 0, pi / 2), d),
    ):
        m.box(putty, 0, 0, h, 0.99 * len0, 0.24, edge)
        m.box(light, 0, 0, h + edge, len0 + 0.13, 0.37, 0.09)


def fanunit(s, x, y, z, n, scale=1):
    for i in range(n):
        a = x + i * 1.35 * scale
        s.box(putty, a, y, z, 1.14 * scale, 0.8 * scale, 0.16 * scale)
        s.box(silver, a, y, z + 0.14 * scale, 1.24 * scale, 0.82 * scale, 0.86 * scale)
        s.cyl(frame, a, y, z + scale + 0.014, 0.29 * scale, 0.03, 9)
        s.panel(slate, a, y - 0.423 * scale, z + 0.22 * scale, 1.05 * scale, 0.61 * scale)
        for j in range(3):
            s.panel(
                dark, a, y - 0.431 * scale, z + (0.33 + j * 0.174) * scale, 1.0 * scale, 0.046 * scale
            )


def storefront(s, len0, z=0, h=3.8, cols=6, ground=True):
    s.panel(deep, 0, -0.026, z, len0, h)
    s.panel(sea, 0, -0.038, z + h * 0.76, len0, h * 0.236)
    if ground:
        s.panel(frame, 0, -0.051, z, len0, 0.21)
    for k in range(cols + 1):
        s.box(rim, k * len0 / cols - len0 / 2, -0.071, z, 0.082, 0.093, h)
    s.box(silver, 0, -0.095, z + h * 0.75, len0, 0.083, 0.068)
    for i in (-1, 1):
        s.box(silver, i * 0.175, -0.16, z + 0.87, 0.042, 0.11, 0.72)


def ac_dish(m, x, y, z, r, angle):
    u = m.place(x, y, z, angle)
    u.cyl(rim, 0, 0, 0, 0.12, 0.88, 8)
    u.tube(putty, (0, 0, 0.65), (0, -0.25, r * 0.91 + 0.56), 0.135, 9)
    u.tube(fog, (0, 0.16, r * 0.91 + 0.35), (0, -0.09, r * 0.91 + 0.64), r * 0.60, 16, r, True)
    u.tube(silver, (0, -0.09, r * 0.91 + 0.64), (0, -0.75 * r, r * 1.5 + 0.64), 0.047, 6)


def taper_end(s, x, y, z, r, r2, h, n=16, m=slate):
    s.cyl(m, x, y, z, r, h, n, r2, True)
