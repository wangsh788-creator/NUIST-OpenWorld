"""Sculpted contoured bench shells, fittings and passenger-information displays."""

from studio import *


def bench(a, s, cy):
    # Cantilevered support pan, kick vent and radiused seat back.
    a.box(STEEL, s * 1129, cy, 232, 272, 2816, 235)
    a.box(PLASTIC, s * 1030, cy, 346, 489, 2828, 87)
    a.box(PLASTIC, s * 1220, cy, 646, 90, 2828, 533)
    a.box(SILVER, s * 1217, cy, 911, 96, 2832, 26)
    a.face(STEEL, (s * 789, cy, 361), -s * Y, Z, (2818, 19))
    for i in range(5):
        a.face(BLACK, (s * 992, cy, 170 + i * 27), -s * Y, Z, (2460, 11))
    # The shallow dish rolls into a single curved lumbar support and waterfall lip.
    contour = [
        (839, 321),
        (776, 323),
        (744, 348),
        (736, 381),
        (746, 412),
        (780, 432),
        (842, 438),
        (989, 427),
        (1061, 421),
        (1104, 438),
        (1120, 474),
        (1125, 557),
        (1139, 666),
        (1155, 762),
        (1158, 849),
        (1171, 879),
        (1205, 892),
        (1240, 880),
        (1242, 851),
    ]
    for i in range(6):
        cy0 = cy + (i - 2.5) * 469
        priority = i == (0 if s > 0 else 5)
        a.color("#ffd477" if priority else ORANGE)
        strips = []
        for t in [-1, -0.89, -0.55, 0, 0.55, 0.89, 1]:
            rim = smooth(abs(t), 0.35, 1)
            row = []
            for j, (x, z) in enumerate(contour):
                lift = 19 * rim * smooth(j, 4, 7) * smooth(j, 12, 8)
                flex = 21 * rim * smooth(j, 7, 12) * smooth(j, 16, 14)
                taper = (abs(t) ** 4) * smooth(j, 6, 2)
                row.append(
                    (s * (x - flex + taper * 21), cy0 + t * 233, z + lift - 8 * rim * smooth(j, 14, 16))
                )
            strips.append(row)
        a.patch(strips, flip=s > 0)
        # Close the sides in the colour of the seat. Important near the glass divider.
        for k, idx in [(-1, 0), (1, -1)]:
            top = strips[idx]
            pan = [(s * (x + 16), cy0 + k * 233, z - 18) for x, z in contour]
            a.patch([top, pan], flip=k * s < 0)
    # Low dividers and stainless stanchions at each bench end.
    for k in SIDES:
        y = cy + k * 1445
        a.box(ALU, s * 1030, y, 484, 432, 36, 485)
        a.face(IVORY, (s * 1030, y + k * 19, 493), k * -X, Z, (400, 450), 32)
        a.face(ORANGE, (s * 1030, y + k * 20, 661), k * -X, Z, (360, 16))
        for d in SIDES:
            a.face(GLASS, (s * 1042, y + 3 * d, 1064), -d * X, Z, (374, 684), 46, "glass")
        # Slender polished handrail following the glass edge.
        a.bar(
            SILVER,
            [
                (s * x, y, z)
                for x, z in [
                    (1244, 1432),
                    (906, 1432),
                    (867, 1422),
                    (842, 1395),
                    (833, 1358),
                    (833, 782),
                    (839, 756),
                    (876, 735),
                    (1257, 735),
                ]
            ],
            17,
            8,
        )
        for x, z in [(1205, 735), (1205, 1432)]:
            a.bar(STEEL, [(s * x, y, z), (s * 1262, y, z)], 26, 8)
        a.bar(
            SILVER,
            [
                (s * x, y, z)
                for x, z in [
                    (829, 284),
                    (831, 659),
                    (817, 710),
                    (724, 785),
                    (701, 824),
                    (701, 1790),
                    (686, 1823),
                    (623, 1857),
                ]
            ],
            19,
            8,
        )
        a.bar(STEEL, [(s * 702, y, 891), (s * 702, y, 938)], 25, 8)
        a.bar(ORANGE, [(s * 702, y, 936), (s * 702, y, 988)], 22, 8)
    # A sliding-bar hand support in the middle divides the bank into two groups of three.
    a.bar(
        SILVER,
        [
            (s * x, cy, z)
            for x, z in [
                (1126, 555),
                (875, 555),
                (838, 568),
                (820, 592),
                (812, 650),
                (812, 768),
                (790, 813),
                (695, 899),
                (672, 947),
                (672, 1734),
                (650, 1795),
                (613, 1857),
            ]
        ],
        17,
        8,
    )
    a.bar(STEEL, [(s * 672, cy, 1130), (s * 672, cy, 1183)], 21, 8)
    a.bar(ORANGE, [(s * 672, cy, 1178), (s * 672, cy, 1214)], 20, 8)
    # Individual priority seat pictogram on the adjacent pillar.
    yy = cy - 1169 * s
    a.face(ORANGE, (s * 1259, yy, 1267), -s * Y, Z, (228, 221), 18)
    a.face(IVORY, (s * 1257, yy, 1321), -s * Y, Z, (46, 46), 22)
    a.bar(
        IVORY,
        [(s * 1254, yy + s * w, z) for w, z in [(20, 1289), (9, 1229), (-32, 1229), (-48, 1181)]],
        12,
        5,
    )
    a.bar(IVORY, [(s * 1254, yy + s * w, z) for w, z in [(51, 1262), (45, 1204), (0, 1204)]], 8, 5)


def rails(a, s):
    # Light and vent strips, with service seams.
    a.box(STEEL, s * 543, -90, 2313, 257, 18150, 67)
    a.box(SILVER, s * 543, -90, 2281, 243, 18152, 15)
    for n in range(9):
        y = -90 + (n - 4) * 2016
        a.face(BRIGHT, (s * 543, y, 2272), X, -Y, (208, 1996), 13, "glow")
        a.face(ALU, (s * 815, y, 2282), X, -Y, (193, 2001))
        for j in range(5):
            a.face(STEEL, (s * (742 + 37 * j), y, 2280), X, -Y, (14, 1963))
        # Dark hairline seams framing the overhead service panels.
        a.face(ALU, (s * 208, y + 1008, 2326), X, -Y, (407, 7))
    a.bar(SILVER, [(s * 612, -8560, 1859), (s * 612, 8560, 1859)], 17, 10)
    for b in BAYS:
        for j in (-1, 1):
            yy = b + j * 1460
            a.bar(
                SILVER,
                [
                    (s * 612, yy, 1858),
                    (s * 609, yy, 1920),
                    (s * 525, yy, 1975),
                    (s * 501, yy, 2016),
                    (s * 501, yy, 2275),
                ],
                16,
                7,
            )
            a.bar(STEEL, [(s * 611, yy - 49, 1859), (s * 611, yy + 49, 1859)], 25, 8)
        for j in [-3, -2, -1, 1, 2, 3]:
            y = b + j * 379
            x = s * 612
            a.bar(STEEL, [(x, y - 25, 1859), (x, y + 25, 1859)], 25, 7)
            a.box(DARK, x, y, 1800, 16, 39, 114)
            a.box(ORANGE, x, y, 1736, 24, 55, 60)
            # Open triangular handles, soft radii at the corners.
            loop = [
                (x, y + h, z)
                for h, z in [
                    (-17, 1721),
                    (-74, 1648),
                    (-76, 1631),
                    (-66, 1616),
                    (-47, 1612),
                    (47, 1612),
                    (66, 1616),
                    (76, 1631),
                    (74, 1648),
                    (17, 1721),
                ]
            ]
            a.bar(ORANGE, loop, 11, 6, closed=True, major=X)
            a.bar(LIGHT, [(x, y - 45, 1612), (x, y + 45, 1612)], 12, 6)
    for y in DOORS:
        a.bar(
            SILVER,
            [(s * 612, y, 1859), (s * 612, y, 1993), (s * 560, y, 2050), (s * 560, y, 2275)],
            17,
            7,
        )
        a.bar(STEEL, [(s * 612, y - 42, 1859), (s * 612, y + 42, 1859)], 25, 8)
    for d in SIDES:
        yy = d * 8420
        a.bar(SILVER, [(s * 612, yy, 1859), (s * 613, yy, 2126), (s * 617, yy, 2281)], 17, 8)
        a.bar(STEEL, [(s * 610, yy - 41, 1858), (s * 610, yy + 41, 1858)], 26, 8)


def board(a, s, yd):
    # Lettering and LED nodes are actual mesh, stable at distant LOD without a font runtime.
    u = -s * Y
    v = -s * 0.72 * X + 0.694 * Z
    out = unit(cross(u, v))
    centre = vert(s * 1112, yd, 2084)

    def p(u0=0, v0=0, k=0):
        return centre + u0 * u + v0 * v + k * out

    a.face(STEEL, p(), u, v, (1760, 240), 29)
    a.face(IVORY, p(k=2), u, v, (1738, 219), 25)
    a.face(ORANGE, p(-744, 0, 4), u, v, (180, 154), 16)
    a.label(IVORY, "S8", p(-744, 0, 5), u, v, h=92, w=0.86)
    a.face(ORANGE, p(103, -22, 4), u, v, (1402, 14))
    for j in range(19):
        pos = -599 + j * 78
        a.face(DARK, p(pos, -22, 6), u, v, (36, 36), 17, n=2)
        tint = GREEN if j < 5 else (ORANGE if j == 5 else IVORY)
        a.face(tint, p(pos, -22, 7), u, v, (24, 24), 11, "glow" if j <= 5 else "", n=2)
    # Show the campus stop at the sixth node.
    a.label(DARK, "信息工程大学", p(-209, 43, 6), u, v, h=56, w=0.92)
    a.label(DARK, "金牛湖", p(728, 43, 6), u, v, h=49, w=0.95)
    a.label(DARK, "01", p(-590, 43, 6), u, v, h=40, w=0.88)
    a.face(CAP, p(300, 39, 5), u, v, (257, 10))
    a.color(CAP)
    a.add([p(414, 14, 6), p(489, 39, 6), p(414, 64, 6)], [(0, 1, 2)])
    a.face(GREEN, p(0, -92, 6), u, v, (134, 11), 4, "glow")


def saloon(a):
    a.group("body")
    for s in SIDES:
        for y in BAYS:
            bench(a, s, y)
        rails(a, s)
        for y in DOORS:
            board(a, s, y)
    for y in DOORS:
        a.box(PLASTIC, 0, y, 2320, 606, 474, 38)
        a.face(IVORY, (0, y, 2300), X, -Y, (574, 449), 32)
        for j in range(5):
            a.face(STEEL, (0, y + (j - 2) * 49, 2299), X, -Y, (378, 21))
    # End information console.
    a.face(DARK, (0, -9386, 2179), -X, Z, (1360, 192), 22)
    a.label(LIGHT, "S8   信息工程大学", (0, -9384, 2180), -X, Z, h=114, w=0.92, paint="glow")
