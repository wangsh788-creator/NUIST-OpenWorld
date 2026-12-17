"""Longitudinal shell, platform openings, sliding leaves and underbody assemblies."""

from studio import *

REAR, NOSE = -9430, 9170


def panel(a, s, y0, y1, window):
    y = (y1 + y0) / 2
    l = y1 - y0
    # Fixed double skin with a clear sliding channel between 1290 and 1360.
    for col, z0, z1 in [
        (SHELL, 0, 493),
        (TANGERINE, 493, 534),
        (SHELL, 534, 578),
        (ORANGE, 578, 838),
        (SHELL, 838, 850),
        (SHELL, 1800, 2000),
    ]:
        a.face(col, (s * 1400, y, (z0 + z1) / 2), s * Y, Z, (l, z1 - z0))
    for col, z0, z1 in [(STEEL, 0, 108), (FROST, 108, 835), (IVORY, 835, 850), (IVORY, 1800, 2000)]:
        a.face(col, (s * 1260, y, (z0 + z1) / 2), -s * Y, Z, (l, z1 - z0))
    if window:
        pane(a, s, 1260, 1400, y, 1325, (l, 950), (1930, 854), 98, SHELL, IVORY)
        a.face(BLACK, (s * 1400.8, y, 1325), Y * s, Z, (l, 4)) if False else None
        # External ribbon and an original line monogram.
        a.face(SHELL, (s * 1401, y, 698), s * Y, Z, (555, 137), 26)
        a.label(TANGERINE, "S8", (s * 1403, y - s * 190, 698), s * Y, Z, h=94, w=0.78)
        a.label(DARK, "宁天线", (s * 1403, y + s * 78, 698), s * Y, Z, h=79, w=0.9)
        # Divided window vents.
        for x, col in [(1263, ALU), (1396, DARK)]:
            a.box(col, s * x, y, 1585, 14, 1886, 22)
            a.box(col, s * x, y, 1670, 14, 19, 159)
    else:
        a.face(SHELL, (s * 1400, y, 1325), Y * s, Z, (l, 950))
        a.face(IVORY, (s * 1260, y, 1325), -Y * s, Z, (l, 950))
        a.label(DARK, "08219", (s * 1402, y, 287), s * Y, Z, h=100, w=0.84)
        a.box(PLASTIC, s * 1253, y, 1020, 14, 52, 1956)
    for sign in SIDES:
        yp = y + sign * (l / 2 - 15)
        a.box(STEEL, s * 1271, yp, 997, 37, 30, 1990)
        a.box(ALU, s * 1381, yp, 997, 38, 30, 1990)
        a.box(DARK, s * 1331, yp, 1993, 88, 30, 14)


def leaf(a, s, y0, k):
    a.group("door" + ("L" if s < 0 else "R") + ("F" if k > 0 else "B"))
    y = y0 + k * 351
    # Leaf envelope X=1296..1356, Y=2..700 mirrored, Z=12..1988.
    pane(a, s, 1298, 1355, y, 1325, (698, 950), (466, 838), 79, SHELL, PLASTIC, n=3)
    for col, z0, z1 in [
        (SHELL, 12, 493),
        (TANGERINE, 493, 534),
        (SHELL, 534, 578),
        (ORANGE, 578, 838),
        (SHELL, 838, 850),
        (SHELL, 1800, 1988),
    ]:
        a.face(col, (s * 1355, y, 0.5 * (z0 + z1)), s * Y, Z, (698, z1 - z0))
    for z0, z1, col in [(12, 140, STEEL), (140, 850, PLASTIC), (1800, 1988, PLASTIC)]:
        a.face(col, (s * 1298, y, 0.5 * (z0 + z1)), -s * Y, Z, (698, z1 - z0))
    a.box(RUBBER, s * 1327, y0 + k * 12, 1000, 62, 23, 1976)
    a.box(STEEL, s * 1327, y0 + k * 688, 1000, 61, 24, 1976)
    a.box(STEEL, s * 1327, y, 22, 61, 668, 21)
    # Direction stripe, traction warning chevrons and flush lower rail.
    a.face(YELLOW, (s * 1296, y0 + k * 48, 1000), -s * Y, Z, (48, 1946))
    for z in (420, 525, 630, 1400, 1505, 1610):
        a.face(DARK, (s * 1294, y0 + k * 48, z), -s * Y + k * 0.43 * Z, Z, (48, 39))
    a.face(STEEL, (s * 1296, y, 680), -s * Y, Z, (483, 28))
    a.face(IVORY, (s * 1296, y, 1885), -s * Y, Z, (410, 94), 18)
    # Symmetrical door movement arrows. Build in local +Y, reverse the inward-facing side.
    tri = [
        (s * 1294, y + k * u, 1885 + v)
        for u, v in [(-127, -8), (25, -8), (25, -30), (98, 0), (25, 30), (25, 8), (-127, 8)]
    ]
    a.color(TANGERINE)
    a.add(tri, [(0, 1, 5), (0, 5, 6), (2, 3, 4)], flip=s * k > 0)
    a.face(DARK, (s * 1356, y, 318), s * Y, Z, (294, 12))
    a.group("body")


def shell(a):
    y = (REAR + NOSE) / 2
    l = NOSE - REAR
    a.box(DARK, 0, y, -167, 2680, l, 244)
    a.box(FLOOR, 0, y, -25, 2740, l, 50)
    for s in SIDES:
        a.wrap_section(
            ALU, [(1255, -345), (1320, -324), (1380, -146), (1400, -40), (1400, 0)], REAR, NOSE, s
        )
        a.wrap_section(SHELL, [(1400, 2000), (1386, 2130), (1352, 2231), (1318, 2299)], REAR, NOSE, s)
        a.wrap_section(ORANGE, [(1318, 2299), (1260, 2370), (1195, 2414)], REAR, NOSE, s)
        a.wrap_section(ALU, [(1195, 2414), (1050, 2472), (865, 2494), (0, 2520)], REAR, NOSE, s)
        # Curved interior ceiling return.
        a.wrap_section(
            IVORY,
            [
                (0, 2342),
                (725, 2320),
                (867, 2294),
                (1005, 2250),
                (1100, 2200),
                (1190, 2110),
                (1260, 2000),
            ],
            REAR,
            NOSE,
            s,
        )
        a.face(DARK, (s * 1265, y, 2000), s * Y, s * X, (l, 100))
        a.face(MAT, (s * 699, y, 1), X, Y, (270, l))
        a.face(PLASTIC, (s * 548, y, 2), X, Y, (15, l))
        a.face(DARK, (s * 850, y, 1.5), X, Y, (7, l))
        for y0, y1 in [(REAR, -7900), (-6500, -3100), (-1700, 1700), (3100, 6500), (7900, NOSE)]:
            panel(a, s, y0, y1, y1 - y0 > 2000)
        for yd in DOORS:
            a.box(STEEL, s * 1328, yd, -4, 144, 1400, 12)
            a.face(YELLOW, (s * 1200, yd, 2), X, Y, (74, 1400))
            for i in range(3):
                a.face(DARK, (s * (1289 + 32 * i), yd, 3), X, Y, (8, 1390))
            a.box(DARK, s * 1322, yd, 2000, 155, 1400, 19)
            for k in SIDES:
                leaf(a, s, yd, k)
    # End walls and accordion gangway. Cab covers the forward gangway.
    for d, end in [(-1, REAR), (1, NOSE)]:
        a.box(IVORY, 0, end, 2209, 2580, 85, 375)
        a.box(ALU, 0, end, 2400, 2250, 90, 129)
        for s in SIDES:
            a.box(IVORY, s * 1030, end, 1010, 677, 88, 2024)
            a.box(STEEL, s * 691, end, 1020, 41, 140, 2040)
            a.box(DARK, s * 1351, end, 1060, 80, 96, 2130)
        depth = 9750 - abs(end)
        a.box(STEEL, 0, end + d * (depth / 2), -48, 1430, depth, 96)
        for p in range(7):
            a.face(ALU, (0, end + d * depth * (p + 0.5) / 7, 1), X, Y, (1320, depth / 7 - 8))
        height = 2010
        # Narrow extension on the forward end to keep the cab windshield clear.
        length = depth if d < 0 else depth - 300
        for s in SIDES:
            a.box(DARK, s * 730, end + d * length / 2, height / 2, 105, length, height)
        a.box(DARK, 0, end + d * length / 2, height + 76, 1550, length, 152)
        for p in range(5):
            yy = end + d * length * (p + 0.5) / 5
            a.box(RUBBER, 0, yy, 2115, 1740, length / 13, 221)
            for s in SIDES:
                a.box(RUBBER, s * 775, yy, 1000, 210, length / 13, 2000)


def equipment(a):
    # Wheel contact plane at Z=-1.1 m. Two articulated-looking bogies with inset wheel faces.
    for d in SIDES:
        b = d * 6070
        a.box(DARK, 0, b, -430, 2080, 2700, 348)
        for k in SIDES:
            yy = b + k * 1000
            a.bar(BLACK, [(-990, yy, -694), (990, yy, -694)], 107, 10)
            for s in SIDES:

                def wheel(col, x1, x2, r, n=20):
                    a.bar(col, [(x1 * s, yy, -694), (x2 * s, yy, -694)], r, n)

                wheel(STEEL, 646, 790, 406)
                wheel(RUBBER, 779, 814, 374)
                wheel(DARK, 808, 844, 295)
                wheel(ALU, 839, 919, 185, 14)
                wheel(BLACK, 917, 973, 112, 10)
        for s in SIDES:
            a.box(DARK, s * 949, b, -541, 188, 2630, 177)
            a.bar(BLACK, [(s * 948, b, -632), (s * 948, b, -319)], 261, 12)
            for k in SIDES:
                yy = b + k * 1000
                a.box(BLACK, s * 959, yy, -665, 131, 302, 213)
                a.bar(STEEL, [(s * 1010, yy, -696), (s * 1046, yy, -696)], 93, 10)
                a.bar(ALU, [(s * 1040, yy, -697), (s * 1059, yy, -697)], 35, 8)
                for j in range(4):
                    a.bar(
                        STEEL,
                        [
                            (s * 950, yy - k * 362, -642 + j * 65),
                            (s * 950, yy - k * 362, -609 + j * 65),
                        ],
                        109,
                        8,
                    )
        # HVAC housings and side louvres.
        a.box(STEEL, 0, d * 5200, 2556, 1946, 3190, 153)
        a.box(PLASTIC, 0, d * 5200, 2636, 1856, 3040, 65)
        for k in SIDES:
            yy = d * 5200 + k * 670
            a.bar(STEEL, [(0, yy, 2658), (0, yy, 2686)], 487, 24)
            for i in range(9):
                off = (i - 4) * 98
                a.face(BLACK, (0, yy + off, 2688), X, Y, (sqrt(428**2 - off**2) * 2, 44))
            for i in range(7):
                a.face(DARK, (k * 974, d * 5200 + i * 114 - 333, 2564), k * Y, Z, (74, 95))
        for s in SIDES:
            a.box(DARK, s * 681, d * 8650, -460, 843, 1230, 408)
    for yy, w in [(-3270, 1150), (-1260, 2520), (1160, 1870), (3160, 1840)]:
        a.box(DARK, 0, yy, -478, 2250, w, 388)
        for s in SIDES:
            a.box(STEEL, s * 1149, yy, -493, 50, w - 60, 324)
            for j in range(5):
                a.face(DARK, (s * 1176, yy, -573 + j * 43), s * Y, Z, (w - 211, 19))
    a.box(BLACK, 0, -9550, -495, 420, 393, 291)
    a.box(STEEL, 0, -9685, -495, 510, 121, 319)
