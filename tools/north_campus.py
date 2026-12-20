"""The streets north of the library. Dimensions are estimates in game metres.

The school guide is an oblique illustration. Use its block order, roof
silhouettes and address labels, with the river and road data for scale.
Do not interpolate missing door numbers between the labelled buildings.
"""

import csv
from pathlib import Path
from math import cos, sin, pi

from shapely import prepare
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
from geometry import tint
from survey_frame import Frame, move_fixtures

with (Path(__file__).resolve().parents[1] / "Models/CampusSurvey/atlas_points.csv").open(
    encoding="utf8", newline=""
) as table:
    LABELS = {int(r["pid"]): r["label"] for r in csv.DictReader(table)}

rows = [
    # kind, pid, old, x, z, width, depth, storeys, yaw
    ("tall", 10169, "1424986310", -2549, 80, 64, 17, 18, -0.127),
    ("tall", 10168, "", -2444, 64, 68, 17, 18, -0.052),
    ("tall", 10167, "", -2377, 61, 51, 17, 18, -0.05),
    ("tall", 10166, "", -2282, 61, 48, 17, 18, -0.05),
    ("tall", 10165, "", -2184, 63, 56, 17, 18, 0.025),
    ("tall", 10170, "", -2451, 145, 65, 17, 18, -0.12),
    ("tall", 10171, "", -2359, 149, 52, 17, 18, -0.13),
    ("tall", 10172, "", -2284, 141, 46, 17, 18, -0.096),
    ("court", 10179, "", -2476, 186, 42, 17, 10, -0.128),
    ("court", 10176, "", -2540, 232, 45, 17, 10, -0.128),
    ("court", 10178, "", -2476, 226, 44, 17, 10, -0.128),
    ("court", 10104, "", -2538, 274, 47, 17, 10, -0.128),
    ("court", 10177, "", -2471, 268, 45, 17, 10, -0.128),
    ("cream", 10100, "", -2305, 202, 52, 17, 11, -0.135),
    ("cream", 10175, "", -2218, 202, 56, 17, 11, -0.13),
    ("cream", 10173, "", -2195, 153, 64, 17, 17, -0.083),
    ("house", 10182, "1424986309", -2539, 133, 60, 12, 5, -0.131),
    ("house", 10181, "1424986308", -2559, 171, 25, 12, 4, -0.131),
    ("house", 10180, "1424986307", -2559, 202, 25, 12, 4, -0.131),
    ("house", 10183, "", -2254, 103, 48, 10, 5, 0.056),
    ("nursery", 10184, "", -2644, 118, 70, 34, 3, -0.131),
    ("dorm", 10092, "", -2300, 307, 54, 14, 4, -0.107),
    ("dorm", 10091, "", -2297, 334, 52, 14, 4, -0.107),
    ("dorm", 10090, "", -2292, 362, 49, 14, 4, -0.107),
    ("dorm", 10051, "", -2226, 360, 52, 14, 4, -0.11),
]


def eaves(levels):
    return 4.75 + (levels - 1) * 3.08


REPLACES = {old: eaves(levels) for _, _, old, _, _, _, _, levels, _ in rows if old}
MIST = 0xEAEDEB
INK = 0x324C62
BLUE = 0x476681
CONCRETE = 0xA4ABB0
WINDOWS = (0x446D8A, 0x4C7591, 0x567D95, 0x376182, 0x3D688C, 0x3B6279)


def sheet(f, x, z, w, y, h, color, kind="solid"):
    a, b = x - w / 2, x + w / 2
    f.quad((a, z, y), (b, z, y), (b, z, y + h), (a, z, y + h), color, kind)


def light(f, x, z, w, y, h, seed, split=True):
    sheet(f, x, z + 0.022, w + 0.18, y - 0.087, h + 0.168, 0x344956)
    sheet(f, x, z + 0.043, w, y, h, WINDOWS[seed % len(WINDOWS)], "window")
    sheet(f, x, z + 0.057, 0.064, y, h, 0xB3C5CC)
    if split:
        sheet(f, x, z + 0.062, w, y + h - 0.46, 0.055, 0xBBCACE)


def cap(f, x, z, w, d, y, h, wall):
    f.box(x, z, w, d, y, y + h, wall, block=True)
    f.box(x, z, w + 0.39, d + 0.38, y + h, y + h + 0.21, MIST)
    f.box(x, z, w + 0.46, d + 0.46, y + h - 0.33, y + h - 0.12, INK)
    for sign in (-1, 1):
        sheet(f, x + sign * w * 0.25, z + d / 2 + 0.02, min(1.78, w / 4), y + 0.55, 0.77, 0x44535C)


def tower(f, pid, kind, w, d, levels):
    """Three related facades, each with a plinth, setback and roof crowns."""
    top = eaves(levels)
    cream = kind == "cream"
    court = kind == "court"
    wall = 0xE9E3CD if cream else 0xE6E8E8 if court else 0xD3DEE2
    spine = 0x51647B if cream else 0x78625A if court else 0x60575A
    units = 2 if w < 53 else 3
    bays = 2 * round(w / 8) + 1
    pitch = w / bays
    z = d / 2 - 1.12
    f.mass(0, 0, w, d - 2.24, -0.12, top, wall)
    f.box(0, 0, w + 0.11, d - 2.14, 0.09, 1.02, 0x7B8386)
    f.box(0, 0, w + 0.36, d - 1.93, top - 0.08, top + 0.16, 0xB7C0C4)
    for side in [-1, 1]:
        face = f.wing(0, 0, 0 if side == 1 else pi)
        face.box(0, z + 0.032, w, 0.084, 0.16, 4.16, spine)
        if cream:
            face.box(0, z + 0.014, w, 0.083, 4.16, 10.42, INK)
            for k in range(1, 3):
                face.box(0, z + 0.178, w + 0.34, 0.462, 4.4 + k * 3.08 - 0.11, 4.4 + k * 3.08 + 0.09, INK)
        face.box(0, z + 0.17, w + 0.48, 0.46, 4.13, 4.41, 0xD7D9D7)
        face.box(0, z + 0.21, w + 0.48, 0.48, top - 0.84, top - 0.12, BLUE)
        face.box(0, z + 0.16, w + 0.74, 0.72, top - 0.14, top + 0.16, MIST)
        for b in range(bays):
            i = b - bays // 2
            x = i * pitch
            balcony = (i % 3 == 0 or (court and abs(i) == bays // 2)) and side == 1
            setback = 1.02 if balcony else 0.26 if i % 3 == 1 else 0.094
            shade = spine if i % 3 == 0 else wall if i % 3 == 1 else MIST
            if cream and not balcony:
                shade = 0xE9D6B2
            face.box(x, z + setback / 2, pitch * 0.915, setback, 10.46 if cream else 4.38, top - 0.8, shade)
            if cream:
                face.box(x, z + setback / 2, pitch * 0.915, setback, 4.38, 10.46, 0x334F71)
            if balcony:
                face.barrier(x, z + setback / 2, pitch * 0.915, setback, 4.38, top - 0.80)
                for edge in (-1, 1):
                    face.box(x + edge * pitch * 0.426, z + setback, 0.18, 0.18, 4.15, top - 0.4, MIST)
            depth = z + setback
            if i != 0:
                light(face, x, z + 0.088, pitch * 0.61, 1.23, 2.12, pid + i, True)
            for level in range(1, levels):
                y = 4.44 + (level - 1) * 3.08
                width = pitch * (0.78 if balcony else 0.56 if i % 3 == 1 else 0.648)
                light(
                    face,
                    x,
                    depth,
                    width,
                    y + 0.54,
                    2.076 if balcony else 1.80,
                    pid + level // 3 + 3 * b + level % 2,
                    level <= 4 or balcony,
                )
                if balcony:
                    face.box(x, depth + 0.168, pitch * 0.942, 0.62, y - 0.136, y + 0.068, 0xEFF1F1)
                    sheet(face, x, depth + 0.416, pitch * 0.825, y + 0.124, 0.69, 0x7894A8, "window")
                    sheet(face, x, depth + 0.44, pitch * 0.856, y + 0.815, 0.089, 0xD4DADB)
                    if level < 4:
                        for j in (-1, 0, 1):
                            face.box(x + j * 0.94, depth + 0.448, 0.048, 0.06, y + 0.058, y + 0.824, INK)
                elif level < 4:
                    face.box(x, depth + 0.096, width + 0.32, 0.24, y + 0.38, y + 0.543, MIST)
            if balcony:
                face.box(x, depth - 0.22, pitch + 0.14, 1.68, top - 0.89, top + 0.15, MIST)
                face.box(x, depth - 0.21, pitch + 0.39, 1.72, top + 0.15, top + 0.35, BLUE)
        # The end panels are mostly solid, punctuated by stairwell lights.
        end = f.wing(side * w * 0.5, 0, -side * pi / 2)
        end.box(0, 0.072, d - 3.2, 0.16, 0.2, top - 0.62, wall if cream else CONCRETE)
        end.box(0.2, 0.18, 2.09, 0.17, 3.48, top - 0.52, spine)
        for level in range(levels):
            light(end, 0.2, 0.27, 1.36, 1.3 + level * 3.08, 1.56, level + pid, False)
        end.box(0, 0.19, d - 1.16, 0.52, top - 0.81, top - 0.08, BLUE)
        end.box(0, 0.19, d - 1.16, 0.57, top - 0.08, top + 0.21, MIST)
    for j in range(units):
        x = w * ((j + 0.5) / units - 0.5)
        cap(f, x, -1.35, 8.82, 6.1, top + 0.13, 2.92, MIST)
        f.box(x, -1.35, 6.58, 3.87, top + 3.25, top + 3.48, BLUE)
        if not court:
            cap(f, x + 4.9, 1.73, 3.15, 4.4, top + 0.13, 1.94, CONCRETE)
    f.door(0, z + 0.12, LABELS[pid], width=4.85, tall=2.84)
    return top, z + 0.12


def house(f, pid, kind, w, d, levels):
    top = eaves(levels)
    dorm = kind == "dorm"
    dark = dorm and pid != 10051
    wall = 0xA3A2A0 if dark else 0xE4E7E5
    z = d / 2
    f.mass(0, 0, w, d, -0.08, top, wall)
    f.box(0, 0, w + 0.27, d + 0.27, 0.01, 0.99, 0x939995, block=True)
    flat = pid in (10051, 10183)
    f.box(0, 0, w + 0.68, d + 0.67, top - 0.32, top + 0.03, MIST, block=True)
    if flat:
        for s in [-1, 1]:
            cap(f, s * w * 0.27, 0, 5.4, 4.48, top + 0.027, 2.16, MIST)
    else:
        slope = 0x716A65 if dark else 0xA15045
        a = w / 2 + 0.24
        rise = top + 2.14
        for s in [-1, 1]:
            l, r = -s * a, s * a
            f.quad(
                (l, s * (z + 0.24), top + 0.04),
                (r, s * (z + 0.24), top + 0.04),
                (r, 0, rise),
                (l, 0, rise),
                slope,
            )
            f.batch().tri(f.pos(r, -s * z, top), f.pos(r, s * z, top), f.pos(r, 0, rise), wall)
            f.box(s * (a - 1.2), 0, 1.46, 1.21, top, top + 2.64, MIST, block=True)
            f.box(s * (a - 1.2), 0, 1.66, 1.44, top + 2.54, top + 2.72, 0x686F71)
        f.box(0, 0, w + 0.63, 0.36, rise - 0.06, rise + 0.16, tint(slope, 0.86))
        f.barrier(0, 0, w, d * 0.57, top, top + 1.64)
    bays = 2 * round(w / 7.66) + 1
    for side in [-1, 1]:
        wallface = f.wing(0, 0, 0 if side == 1 else pi)
        for level in range(levels):
            y = 4.55 + (level - 1) * 3.08 if level else 0.44
            wallface.box(0, z + 0.096, w + 0.18, 0.24, y - 0.26, y - 0.046, 0xBBC7CF)
            for col in range(bays):
                k = col - bays // 2
                if k == 0 and not level:
                    continue
                x = w * k / bays
                light(wallface, x, z, min(2.39, w * 0.676 / bays), y + 0.69, 1.92, k + level * 3 + pid)
                wallface.box(x, z + 0.144, w * 0.73 / bays, 0.38, y + 0.54, y + 0.703, MIST)
        for s in (-1, 1):
            x = s * (w / 2 - 0.23)
            wallface.box(x, z + 0.172, 0.23, 0.36, 0.28, top - 0.31, 0xD4DADA)
            wallface.line((x - 0.286, z + 0.157, 0.35), (x - 0.286, z + 0.157, top - 0.23), 0.066, 0x666F77)
        sidewall = f.wing(side * w / 2, 0, -side * pi / 2)
        for level in range(levels):
            for x in (-2.54, 2.54):
                light(sidewall, x, 0, 1.46, 1.35 + level * 3.08, 1.75, level)
    f.door(0, z, LABELS[pid], width=5.0, tall=2.58)
    for s in [-1, 1]:
        f.box(s * 3.21, z + 1.81, 0.27, 0.3, 0.05, 3.21, wall, block=True)
    return top, z


def nursery(f, pid, kind, w, d, levels):
    top = 11.46
    f.mass(0, -7.7, w, 11, -0.08, top, MIST)
    f.mass(0, 2.5, w, 9.6, -0.08, top, 0xE5E7E4)
    colors = (0x52A585, 0xEACC59, 0xE29C45, 0xD57951)
    for i, color in enumerate(colors):
        x = (i - 1.5) * 17.5
        f.mass(x, 11.2, 12.6, 7.88, -0.1, top, color)
        f.box(x, 11.2, 12.84, 8, top, top + 0.35, MIST)
        f.box(x, 15.08, 12.94, 0.47, top + 0.26, top + 0.5, INK)
        for level in range(3):
            for j in (-1, 0, 1):
                light(f, x + j * 3.43, 15.14, 3.14, 1.01 + level * 3.67, 1.93, i + j + level, True)
            f.box(x, 15.24, 11.83, 0.48, 0.83 + level * 3.67, 1.03 + level * 3.67, MIST)
    for side in (-1, 1):
        g = f.wing(side * 35, 0, -side * pi / 2)
        g.box(-1, 0.043, 5, 0.15, 0.25, top - 0.51, 0x35485D)
        for y in range(3):
            for z in (-7.51, -1, 4.31):
                light(g, z, 0.128, 3.61, 1.37 + y * 3.6, 2.02, y)
    rear = f.wing(0, -13.2, pi)
    for i in range(-8, 9):
        for y in range(3):
            light(rear, i * 3.9, 0, 2.84, 1.04 + y * 3.67, 1.92, i + y)
    f.door(0, 7.3, LABELS[pid], width=3.39, tall=2.71)
    f.pin(LABELS[pid], 0, 17.1)
    # Connect the centre entrance through the notch between the classroom wings.
    f.slab(0, 14.82, 4.26, 7.7, 0.093)
    f.box(0, -3, w + 0.5, 20.94, top, top + 0.29, MIST)
    f.box(0, -3, w - 1.13, 19.45, top + 0.29, top + 0.31, 0xE8AF5B)
    for i in range(4):
        f.box(-21 + i * 14, -2.42, 11.72, 13.2, top + 0.31, top + 0.4, colors[(i + 2) % 4])
    for u in [-26.26, -8.78, 8.78, 26.26]:
        f.slab(u, 19.86, 15.68, 6.29, 0.079, 0x477797, "solid")
        for r in (2.78, 2.18, 1.58):
            ring = Point(*f.xy(u, 19.86)).buffer(r, quad_segs=8)
            f.batch().floor(ring.difference(ring.buffer(-0.18)), 0.093, 0xF7D06F)
    return top, 13.4


def research(pack, data):
    """The trial plots run up to the footpath. Leave the pond edge clear."""
    f = Frame(pack, data, -2803, 142, -0.065)
    f.mass(0, 0, 19.92, 17.1, -0.12, 8.17, 0xE1C4A1)
    for i in range(4):
        g = f.wing(0, 0, i * pi / 2)
        z = 8.55 if i % 2 == 0 else 9.96
        for j in range(-2, 3):
            if i or abs(j) > 0:
                light(g, j * 3.1, z, 2.21, 1.17, 2.25, 1 + j)
            light(g, j * 3.1, z, 2.21, 5.08, 2.26, 3 + j)
        g.box(0, z + 0.14, 17.28 if i % 2 else 20.4, 0.49, 4.0, 4.21, MIST)
    f.door(0, 8.55, LABELS[10216], width=4.5)
    # Hipped terracotta roof above the two-storey observation office.
    for s in [-1, 1]:
        a, b = (-10.42 * s, 9.11 * s, 8.18), (10.42 * s, 9.11 * s, 8.18)
        f.quad(a, b, (2.5 * s, 0, 10.86), (-2.5 * s, 0, 10.86), 0x914E43)
        f.batch().tri(f.pos(*b), f.pos(b[0], -b[1], b[2]), f.pos(2.5 * s, 0, 10.86), 0x995649)
    f.barrier(0, 0, 13.8, 11.2, 8.17, 10.21)
    f.register("school-10216", LABELS[10216], 8.17)

    # Experimental plots, access tracks and the crop monitoring domes.
    g = Frame(pack, data, -2722, 167, -0.072)
    g.path("farm-cross", [(-63, 3), (59, 3), (91, 3)], 3.35, height=0.091)
    g.path("farm-spine", [(-0.5, -70), (-0.5, 67)], 2.75)
    for a in range(4):
        for b in range(4):
            u = (a - 1.5) * 27.65
            v = (b - 1.5) * 29.15 + 2.0
            patch = g.rect(u, v, 25.96, 26.85)
            col = (0x90AA44, 0x7E9F4E, 0xADBA52, 0x699144, 0x769C54)[(a * 3 + b * 2 + a * b) % 5]
            g.batch().floor(patch, 0.072, col)
            for j in range(12):
                g.slab(u + j * 2.1 - 11.65, v, 0.26, 26.84, 0.079, tint(col, 0.78), "solid")
            g.slab(u, v, 25.96, 0.43, 0.084, 0xB0B477, "solid")
    for a in range(2):
        for b in range(6):
            x, z = 44.7 + a * 6.66, 14.4 + b * 7.84
            for m in range(12):
                alpha, beta = pi * m / 6, pi * (m + 1) / 6

                def point(angle, r, y):
                    return (x + r * cos(angle), z + r * sin(angle), y)

                g.quad(
                    point(alpha, 2.31, 0.13),
                    point(alpha, 2.24, 2.59),
                    point(beta, 2.24, 2.59),
                    point(beta, 2.31, 0.13),
                    0x6995AC,
                    "window",
                )
                g.quad(
                    point(alpha, 2.24, 2.59),
                    point(alpha, 0.91, 3.64),
                    point(beta, 0.91, 3.64),
                    point(beta, 2.24, 2.59),
                    0xA4C7CF,
                )
                g.batch().tri(
                    g.pos(*point(alpha, 0.91, 3.64)),
                    g.pos(x, z, 3.75),
                    g.pos(*point(beta, 0.91, 3.64)),
                    0xCAEBE8,
                )
                if m % 2 == 0:
                    g.line(point(alpha, 2.31, 0.08), point(alpha, 2.27, 2.65), 0.059, MIST)
            g.barrier(x, z, 4.15, 4.15, -0.1, 3.18)

    base = Frame(pack, data, -2716, 277, -0.05)
    base.pin(LABELS[10331], 11.98, 31.8, kind="spot")
    base.slab(0, 0, 105, 56, 0.067, 0x668D45, "solid")
    base.path("station-south", [(12, 51.4), (12, 29), (-54, 29), (-54, -34), (-54, -42)], 2.3)
    base.path("station-sheds", [(-54, -34), (68, -34), (68, -63)], 3.25)
    base.box(19, 29.25, 10, 0.32, 0.77, 2.5, INK, block=True)
    base.sign(LABELS[10331], 19, 29.431, 1.67, 9.96, 1.71)
    for x in (14.7, 23.3):
        base.box(x, 29.25, 0.21, 0.27, 0.016, 1.25, INK, block=True)
    for s in (-1, 1):
        base.box(s * 26, -39, 45, 6.5, 0.06, 2.61, 0xCCB890, block=True)
        base.box(s * 26, -39, 45.53, 7.1, 2.61, 2.89, 0xEBD4A9)
        for j in range(12):
            light(base, s * 26 + (j - 5.5) * 3.6, -35.75, 3.19, 0.71, 1.34, j, False)
        base.box(s * 26, 0, 2.42, 54, 0.068, 0.088, 0xD1D2C9)
    for n in range(5):
        base.box(0, (n - 2) * 10, 101.5, 0.95, 0.068, 0.091, 0xCDCECA)
        for col in range(7):
            x = (col - 3) * 15.48
            v = (n - 2) * 10 + 2.42
            if (col + n) % 3 != 0:
                for dx in (-0.38, 0.38):
                    base.box(x + dx, v, 0.086, 0.12, 0.06, 1.55, MIST)
                base.box(x, v, 1.258, 0.81, 1.31, 2.24, 0xCEDAD9)
                base.box(x, v, 1.45, 0.98, 2.21, 2.38, MIST)
                for j in range(5):
                    base.box(x, v + 0.412, 1.19, 0.07, 1.36 + j * 0.165, 1.43 + j * 0.165, MIST)
                base.barrier(x, v, 1.27, 0.86, -0.04, 2.36)
            else:
                h = 4.75 if col % 2 else 7.85
                base.line((x, v, 0.09), (x, v, h), 0.084, MIST)
                base.line((x - 1.16, v, h - 0.26), (x + 1.16, v, h - 0.26), 0.084, MIST)
                for dx in (-1.11, 0.99):
                    base.box(x + dx, v, 0.18, 0.25, h - 0.31, h + 0.31, 0x333F43)
                base.barrier(x, v, 0.19, 0.19, -0.1, h + 0.1)
    for k in (g, base):
        data["siteSolids"].extend(k.physical)
    return f, g, base


def north_walks(f):
    # Hand trace the lake edge instead of drawing a route across the water.
    shore = [
        (-2449, 169),
        (-2421, 166),
        (-2371, 170),
        (-2344, 178),
        (-2340, 213),
        (-2333, 241),
        (-2339, 266),
        (-2413, 281),
        (-2434, 278),
        (-2445, 217),
        (-2449, 169),
    ]
    f.path("lake-loop", shore, 2.72)
    f.path("lake-library", [(-2380, 274.4), (-2382, 293)], 3.33)
    f.path("lake-east", [(-2333, 241), (-2313, 245), (-2263, 241)], 2.64)
    f.path("lake-west", [(-2449, 169), (-2498, 160)], 2.7)
    f.path("lake-north", [(-2315, 156), (-2330, 165), (-2344, 178)], 2.7)
    f.path("north-nursery", [(-2590, 154), (-2643, 147), (-2663, 150), (-2663, 166)], 3.7)
    f.path("north-teachers", [(-2591, 109), (-2557, 105), (-2480, 103)], 3.0)
    f.path("north-entrance", [(-2401, 91), (-2398, 75), (-2333, 77)], 2.82)
    f.path("north-homes", [(-2319, 80), (-2275, 78), (-2160, 84), (-2156, 96)], 2.72)
    f.path(
        "north-crest",
        [(-2261, 181), (-2181, 179), (-2140, 202), (-2140, 216), (-2135, 228), (-2135, 248), (-2147, 261)],
        3.06,
    )
    f.path("north-dorms", [(-2255, 332), (-2257, 376), (-2308, 382), (-2321, 373)], 3.74)
    f.path("office-to-plots", [(-2802, 154), (-2801, 169), (-2777, 169)], 2.72)


def approaches(f, entrances, solid):
    # Join each lobby to the local network on foot, stopping at the first
    # intersecting path. Line of sight matters more than the closest road.
    links = [
        LineString(p)
        for w, n, t, p, k in f.data["roads"] + f.data["landmarkPaths"]
        if LineString(p).intersects(box(-2830, 60, -2030, 408)) and t not in ("motorway", "trunk")
    ]
    prepare(solid)
    for i, (door, v) in enumerate(entrances):
        point = Point(*door.xy(0, v + 3.35))
        shortlist = []
        for route in links:
            if route.distance(point) > 108:
                continue
            for step in (0, -16, 16):
                center = route.interpolate(max(0, route.project(point) + step))
                if center.distance(point) < 1.37:
                    shortlist.append((0.0, [point.coords[0], center.coords[0]]))
                    continue
                for mid in (None, door.xy(0, v + 8.4), door.xy(0, v + 12)):
                    coords = [point.coords[0]] + ([] if not mid else [mid]) + [center.coords[0]]
                    line = LineString(coords)
                    if not solid.intersects(line):
                        shortlist.append((line.length + 0.32 * (mid is not None), coords))
        if not shortlist:
            raise ValueError(f"no clear approach at {point}")
        d, coords = min(shortlist)
        if d > 1.37:
            f.path("residence-" + str(i), coords, 2.46, height=0.089 if i % 2 == 0 else 0.088)
            links.append(LineString(coords))


def bake(pack, data, slots, roads):
    root = Frame(pack, data, 0, 0, 0)
    footprints = []
    entrances = []
    for kind, pid, old, x, z, width, depth, levels, yaw in rows:
        f = root.site(x, z, yaw)
        build = house if kind in ("house", "dorm") else nursery if kind == "nursery" else tower
        top, front = build(f, pid, kind, width, depth, levels)
        footprints.append(f.register(old or f"school-{pid}", LABELS[pid], top, slots.get(old, ())))
        entrances.append((f, front))
    # This 18-storey tower already has a surveyed frame and saved contacts.
    # Give it its school map identity without a second facade or collider.
    import wenzheng_tower as west_tower
    import central_detail

    ref = west_tower.frame(pack)
    extent = central_detail.shape(ref, -38, 38, -10, 9)
    t = root.site(ref.x, ref.z, -west_tower.ANGLE)
    t.footprints = [
        Polygon(p)
        for p, hi, lo in data["siteSolids"]
        if hi >= west_tower.ROOF and lo < 1 and extent.covers(Polygon(p))
    ]
    envelope = unary_union(t.footprints).buffer(0.0002, join_style=2).simplify(0.001)
    if envelope.geom_type != "Polygon" or len(t.footprints) != 14:
        raise ValueError("The existing tower west of Wenzheng lawn no longer fits block 22")
    footprints.append(t.register("school-10174", LABELS[10174], west_tower.CROWN, plan=envelope))
    porch = t.wing(-west_tower.HALF / 4, -west_tower.DEPTH, pi)
    porch.box(0, 2.452, 4.93, 0.17, 3.405, 4.28, INK)
    porch.sign(LABELS[10174], 0, 2.56, 3.844, 4.86, 0.847)
    porch.pin(LABELS[10174], 0, 4.2)
    entrances.append((porch, 1.0))
    office, crops, base = research(pack, data)
    footprints.extend(office.footprints)
    landscaping = [crops.rect(0, 0, 111, 121), base.rect(0, -6, 109, 74)]
    water = unary_union(
        [Polygon(p).buffer(0) for p in data["water"] if Polygon(p).intersects(box(-2860, 0, -2010, 422))]
    )
    buildings = unary_union(
        [
            Polygon(p).buffer(0)
            for _, _, p, *_ in data["buildings"]
            if Polygon(p).intersects(box(-2860, 0, -2010, 422))
        ]
    )
    north_walks(root)
    approaches(root, entrances, unary_union([buildings.buffer(1.88), water.buffer(2.42)]))
    paths = unary_union(root.paths + crops.paths + base.paths)
    gardens = unary_union([f.rect(0, v + 2, 10, 7) for f, v in entrances])
    # Save ids are positional. Existing lamp and plane-tree instances move together
    # with their contact shape, never delete an earlier fixture.
    clear = unary_union(
        [
            unary_union(footprints).buffer(1.55),
            *landscaping,
            gardens,
            paths.buffer(0.47),
            root.site(-2644, 118, -0.131).rect(0, 9, 71, 29),
        ]
    )
    verge = unary_union(
        [
            clear.buffer(1.04),
            roads.intersection(box(-2850, 0, -2020, 416)).buffer(0.81),
            water.buffer(2.44),
            buildings.buffer(2.42),
        ]
    )
    candidates = [(x, z) for x in range(-2771, -2183, 5) for z in range(98, 302, 5)]
    move_fixtures(pack, data, clear, verge, candidates, "Library north")
    print(
        "Library north: 17 numbered talent blocks, 4 teacher buildings, kindergarten, 4 dorms and weather plots"
    )
