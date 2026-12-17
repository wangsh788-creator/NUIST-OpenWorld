"""Streamlined control cab. Hidden as one group for through cars."""

from studio import *
import numpy as np


def cockpit(a):
    py = 8380
    a.box(FROST, 0, py, 1121, 2534, 109, 2242)
    a.box(IVORY, 0, py, 2257, 1970, 109, 148)
    a.face(STEEL, (0, 8324, 1004), X, Z, (940, 2005), 52)
    a.face(IVORY, (0, 8322, 1003), X, Z, (896, 1968), 43)
    a.face(ALU, (0, 8320, 1305), X, Z, (544, 650), 66)
    a.face(CAP, (0, 8318, 1305), X, Z, (497, 608), 49)
    a.face(TINT, (0, 8317, 1305), X, Z, (467, 578), 37, "glass")
    a.face(STEEL, (0, 8319, 180), X, Z, (852, 252), 11)
    a.bar(STEEL, [(367, 8316, 860), (367, 8275, 880), (367, 8275, 1000), (367, 8316, 1020)], 15, 7)
    a.face(ORANGE, (0, 8318, 791), X, Z, (478, 104), 14)
    a.label(IVORY, "驾驶室", (0, 8316, 791), X, Z, h=68, w=1.05)
    a.face(DARK, (0, 8323, 2125), X, Z, (1557, 202), 26)
    a.label(LIGHT, "S8   信息工程大学", (0, 8321, 2125), X, Z, h=124, w=1, paint="glow")
    for s in SIDES:
        a.face(PLASTIC, (s * 841, 8323, 1012), X, Z, (657, 1989), 21)
        a.face(IVORY, (s * 841, 8321, 1012), X, Z, (635, 1968), 16)
        a.box(STEEL, s * 841, 8281, 1210, 421, 88, 570)
        a.face(FROST, (s * 841, 8235, 1210), X, Z, (394, 541), 18)
        a.face(ORANGE, (s * 841, 8233, 1421), X, Z, (373, 94))
        a.label(IVORY, "S8", (s * 841, 8231, 1421), X, Z, h=61)
        for i in range(9):
            a.face(ALU, (s * 841, 8234, 1320 - i * 36), X, Z, (298 - 32 * (i % 3), 9))
        a.face(DARK, (s * 841, 8319, 543), X, Z, (487, 135))
        for i in range(6):
            a.face(ALU, (s * 841, 8318, 498 + i * 18), X, Z, (457, 9))
    # Driver's chair, pedestal and forward display behind the centre windshield.
    a.bar(DARK, [(0, 8690, 0), (0, 8690, 452)], 115, 11)
    a.color(CAP)
    a.ell((0, 8720, 470), (265, 234, 77), 14, 6, 0.51)
    a.ell((0, 8532, 824), (272, 68, 392), 14, 6, 0.55)
    a.ell((0, 8545, 1290), (174, 69, 128), 14, 5, 0.58)
    a.box(DARK, 0, 9450, 454, 1220, 338, 897)
    a.box(STEEL, 0, 9323, 877, 1255, 446, 96)
    a.box(CAP, 0, 9356, 998, 678, 173, 188)
    a.face(TINT, (0, 9267, 1004), X, Z, (544, 145), 17, "glow")
    for s in SIDES:
        a.box(STEEL, s * 474, 9325, 960, 97, 99, 84)
        a.bar(BLACK, [(s * 474, 9325, 976), (s * 474, 9256, 1104)], 17, 8)
        a.bar(DARK, [(s * 399, 9256, 1104), (s * 528, 9256, 1104)], 26, 9)


# Parameterised nose profiles. The bonnet meets the body at the shoulder, not a flat end cap.
HULL = [
    (-605, 1035, 9480),
    (-488, 1122, 9580),
    (-275, 1268, 9688),
    (-63, 1365, 9742),
    (160, 1393, 9746),
    (440, 1400, 9746),
    (665, 1400, 9730),
    (820, 1400, 9720),
    (1010, 1400, 9698),
    (1380, 1400, 9656),
    (1770, 1400, 9618),
    (1999, 1400, 9592),
    (2140, 1384, 9565),
    (2260, 1336, 9522),
    (2360, 1267, 9410),
    (2430, 1162, 9280),
    (2470, 1050, 9210),
    (2494, 865, 9170),
]


def nose(u, z, d=0):
    zs, widths, depths = zip(*HULL)
    w = np.interp(z, zs, widths)
    y = np.interp(z, zs, depths)
    off = 0.28 * u**2 + 0.72 * abs(u) ** 6
    return vert(w * u, y - (y - 9170) * off + d, z)


def strip(a, col, u0, u1, zs, d=0, paint="", count=12):
    a.color(col, paint)
    a.patch([[nose(u, z, d) for u in np.linspace(u0, u1, count + 1)] for z in zs])


def mask(a, col, cx, z, w, h, r, d=0, paint="", n=4):
    # rounded rectangle projected onto the bow surface
    pts = rounded((cx, 0, z), -X, Z, w, h, r, n)
    proj = lambda p: nose(p[0] / 1400, p[2], d)
    a.color(col, paint)
    ring = list(map(proj, pts))
    a.add([nose(cx / 1400, z, d)] + ring, [(0, 1 + i, 1 + (i + 1) % len(pts)) for i in range(len(pts))])


def cab(a):
    a.group("cab")
    cockpit(a)
    strip(a, DARK, -1, 1, [-605, -488, -275, -180], count=22)
    strip(a, SHELL, -1, 1, [-180, -63, 160, 380], count=22)
    strip(
        a, ORANGE, -1, 1, [380, 440, 665, 820, 1010, 1380, 1770, 1999, 2140, 2260, 2360, 2430], count=22
    )
    strip(a, ALU, -1, 1, [2430, 2470, 2494], count=22)
    # Outer rubber border, frit, optical blue windscreens.
    mask(a, RUBBER, 0, 1509, 2460, 1492, 317, 15)
    mask(a, BLACK, 0, 1520, 2396, 1437, 300, 22)
    for s in SIDES:
        mask(a, TINT, s * 580, 1430, 956, 984, 141, 39)
        mask(a, GLASS, s * 580, 1430, 923, 960, 122, 49, "glass")
        path = [nose(s * u, z, 67) for u, z in [(0.18, 975), (0.30, 1050), (0.65, 1316)]]
        a.bar(RUBBER, path, 17, 7)
        a.bar(BLACK, [nose(s * 0.58, z, 73) for z in [1060, 1603]], 12, 6)
    # Center pillar and destination sign.
    mask(a, BLACK, 0, 2077, 1156, 244, 72, 45)
    a.face(RUBBER, (0, 9639, 2077), -X, Z, (1070, 195), 50)
    a.label(LIGHT, "S8   金牛湖", (0, 9641, 2077), -X, Z, h=136, w=0.96, paint="glow")
    # Convex lamp pockets, emitters and a detachable bumper.
    for s in SIDES:
        mask(a, BLACK, s * 872, 603, 671, 215, 99, 37)
        mask(a, STEEL, s * 877, 603, 593, 158, 77, 51)
        mask(a, BRIGHT, s * 793, 602, 305, 107, 50, 66, "glow")
        mask(a, RED, s * 1070, 603, 91, 94, 43, 70, "glow")
        a.bar(DARK, [(s * 572, 9364, -326), (s * 572, 9666, -331)], 117, 10)
        a.bar(RUBBER, [(s * 572, 9644, -331), (s * 572, 9721, -331)], 152, 12)
        a.box(ALU, s * 987, 9421, -246, 98, 238, 132)
    a.face(IVORY, (0, 9748, 605), -X, Z, (496, 207), 93)
    a.label(TANGERINE, "S8", (0, 9750, 605), -X, Z, h=136, w=1.16)
    a.label(DARK, "08219", (0, 9749, 239), -X, Z, h=120, w=0.94)
    a.box(BLACK, 0, 9611, -498, 441, 276, 259)
    a.box(STEEL, 0, 9724, -494, 515, 50, 287)
    a.group("body")
