"""Original late summer campus outfit. All units millimetres."""

from meshlib import *
from math import pi, cos, sin

INK = "#233041"
WARM = "#f3ead8"
ZINC = "#d9d7c7"
SLATE = "#566372"
JET = "#1e2433"
PATCH = "#e8aa49"


def stripe_jacket(a, profile, n, e, warp, offset, base, labels):
    """One continuous shell. Trim is cut into the same surface.
    Each run shares boundary positions, so close-ups never show intersecting stripes.
    """
    rows = []
    labels = list(labels)
    start, acc = 0, 0
    for i, (z, x, y, rx, ry) in enumerate(profile):
        ring = []
        for j in range(n):
            angle = TAU * j / n
            x1, y1, z1 = warp(x + rx * sa(angle, e), y + ry * ca(angle, e), z, angle, i)
            if i in (base, base + 1, base + 2, base + 3):
                z1 = z + offset(angle)
            ring.append((x1, y1, z1))
        rows.append(ring)
    for label, end in zip(labels, [base, base + 1, base + 2, base + 3, len(rows) - 1]):
        a.mat(*label)
        a.loft(rows[start : end + 1], caps=(start == 0, end == len(rows) - 1))
        start = end


def student(a):
    f = a.f
    body(a)
    for k in (-1, 1):
        arm(a, k)
        leg(a, k)
        trainer(a, k)
    backpack(a)


def body(a):
    f = a.f
    a.group("torso")
    a.mat("waist", a.pants, "pants")
    a.rings(
        [
            (823, 0, -14, 93, 44),
            (850, 0, -14, 145, 80),
            (879, 0, -11, 155, 93),
            (905, 0, -9, 152, 93),
            (954, 0, -8, 138, 84),
        ],
        n=18,
        e=0.78,
    )
    # Main windbreaker, with relaxed lower hem and tailored shoulder line.
    widths = [
        172,
        179,
        183,
        178,
        177,
        154 if f else 159,
        150 if f else 157,
        157 if f else 164,
        164 if f else 173,
        169 if f else 176,
        174 if f else 182,
        175 if f else 182,
        175 if f else 183,
        179 if f else 189,
        188 if f else 195,
        184 if f else 192,
        132,
        82,
    ]
    depths = [
        112,
        115,
        114,
        110,
        114,
        100,
        100,
        108,
        115 if f else 111,
        117 if f else 114,
        112,
        111,
        110,
        107,
        98,
        86,
        71,
        64,
    ]
    zs = [
        916,
        928,
        944,
        958,
        981,
        1051,
        1095,
        1166,
        1215,
        1250,
        1292,
        1298,
        1306,
        1334,
        1378,
        1404,
        1437,
        1450,
    ]
    ys = [-9, -9, -10, -12, -6, -7, -7, -7, -4, -4, -6, -6, -6, -7, -8, -9, -7, -5]

    def tweak(x, y, z, theta, r):
        cen = max(0.12, abs(sin(theta)))
        w = (3 * sin(theta * 7 + 0.2 + r * 0.24) + 2 * sin(theta * 11 + 0.5 + r * 0.44)) * cen
        detail = 1 if r in [2, 3, 4, 5] else 0.40
        return (
            x + w * sin(theta) * detail,
            y + w * cos(theta) * detail,
            z + (6 * sin(theta * 3 + r * 0.12) + 4 * cos(theta * 6 + r * 0.1)) * detail,
        )

    shell = list(zip(zs, [0] * len(zs), ys, widths, depths))
    main = ("anorak", a.jacket, "jacket")
    stripe_jacket(
        a,
        shell,
        28,
        0.83,
        tweak,
        lambda t: 8 * cos(t) ** 2 - 6 * sin(t) ** 2,
        10,
        [main, ("accent", PATCH), main, ("edge", WARM), main],
    )

    def front(x, z):
        rx = np.interp(z, zs, widths)
        ry = np.interp(z, zs, depths)
        cy = np.interp(z, zs, ys)
        return cy + ry * max(0.0001, 1 - (abs(x) / rx) ** (2 / 0.83)) ** (0.83 / 2)

    def fp(x, z, off=3):
        return (x, front(x, z) + off, z)

    rib = "#435757" if f else "#20384e"
    a.mat("knit", rib)
    a.rings(
        [
            (887, 0, -10, 168, 104),
            (893, 0, -10, 175, 111),
            (918, 0, -9, 178, 114),
            (921, 0, -9, 178, 114),
            (927, 0, -9, 179, 115),
        ],
        n=28,
        e=0.68,
    )
    a.mat("edge", WARM)
    a.rings([(903, 0, -9, 179, 115), (908, 0, -9, 180, 115)], 28, 0.68, caps=False)
    # Rib collar with inset cotton layer.
    a.mat("inner", WARM)
    a.rings(
        [(1410, 0, -1, 84, 80), (1445, 0, -1, 78, 75), (1463, 0, -1, 64, 65), (1468, 0, -1, 59, 62)], 20
    )
    a.mat("collar", rib)
    a.rings(
        [
            (1412, 0, -11, 108, 90),
            (1434, 0, -13, 109, 84),
            (1465, 0, -13, 94, 76),
            (1469, 0, -13, 85, 70),
            (1455, 0, -13, 75, 65),
        ],
        24,
        caps=(False, False),
        warp=lambda x, y, z, t, r: (x, y, z - 45 * bell(x, 51) * max(0, cos(t))),
    )
    a.mat("zipper", INK)
    frontpath = [
        fp(0, z, 4)
        for z in [890, 917, 937, 960, 983, 1050, 1095, 1166, 1215, 1250, 1294, 1328, 1348, 1382]
    ]
    a.tube(frontpath, [(5, 2)] * len(frontpath), 6, major=[1, 0, 0])
    a.mat("tooth", ZINC)
    a.tube([(x, y + 2, z) for x, y, z in frontpath], 1.55, 4)
    a.cuboid([0, front(0, 1370) + 10, 1366], [9, 4, 28])
    a.mat("tee", WARM)
    rows = []
    for z, w in [(1379, 3), (1390, 15), (1410, 37), (1433, 49), (1447, 54)]:
        rows.append([fp(w * k, z, 9) for k in (-1, -0.5, 0, 0.5, 1)])
    a.patch(rows)
    for k in (-1, 1):
        a.mat("collar", rib)
        a.tube([row[0 if k < 0 else -1] for row in rows], [(5, 3)] * len(rows), 6, major=[1, 0, 0])
        a.mat("pocket", rib)
        path = [fp(k * x, z, 5) for x, z in [(135, 966), (126, 1002), (113, 1045), (94, 1094)]]
        a.tube(path, [(6, 3)] * 4, 6, major=[1, 0, 0])
        a.mat("seam", ZINC)
        a.tube([(x, y + 3, z) for x, y, z in path], 1.4, 4)
        a.cuboid((k * 95, front(95, 1090) + 8, 1085), (6, 4, 13))
    # Tiny woven compass patch, set on left chest, and pull-tab.
    a.mat("woven", INK)
    a.ell(fp(-68, 1254, 4), (25, 3, 26), 12, 4)
    a.mat("wovenEdge", WARM)
    a.tube(
        [
            (-68 + 20 * sin(t), front(-68, 1254) + 8, 1254 + 20 * cos(t))
            for t in np.arange(14) * TAU / 14
        ],
        1.65,
        4,
        closed=True,
    )
    a.mat("needle", PATCH)
    a.add(
        [fp(-83, 1248, 12), fp(-70, 1269, 12), fp(-58, 1240, 12), fp(-70, 1249, 12)],
        [(0, 1, 3), (1, 2, 3)],
    )
    # Neck tapers into lower jaw.
    a.group("torso")
    a.mat("neck", a.skin, "skin")
    a.rings(
        [
            (1430, 0, -2, 58, 55),
            (1464, 0, -1, 51, 50),
            (1498, 0, -7, 49, 49),
            (1543, 0, -12, 54, 57),
            (1582, 0, -13, 53, 60),
        ],
        16,
        e=1,
    )


def arm(a, k):
    side = "R" if k > 0 else "L"
    s, e, w = a.shoulder, a.elbow, a.wrist
    f = a.f
    rib = "#435757" if f else "#20384e"
    a.group("upperArm" + side)
    a.mat("sleeve", a.jacket, "jacket")

    def S(z, x, y, rx, ry):
        return z, k * x, y, rx, ry

    def fold(x, y, z, t, r):
        twist = 4 * sin(t * 2 + 0.6 * r) + 2.5 * cos(t * 4 + 0.34 * r)
        return x + sin(t) * twist * 0.55, y + cos(t) * twist * 0.6, z + twist

    upper = [
        S(1034, e, -17, 24, 24),
        S(1048, e, -15, 40, 44),
        S(1063, e, -15, 51, 54),
        S(1092, e - 2, -16, 53, 54),
        S(1110, e - 3, -18, 50, 55),
        S(1124, e - 7, -15, 55, 55),
        S(1162, e - 13, -13, 52, 59),
        S(1218, e - 18, -10, 56, 62),
        S(1265, e - 22, -6, 58, 66),
        S(1291, s + 18, -5, 61, 70),
        S(1297, s + 17, -5, 61, 70),
        S(1305, s + 16, -4, 62, 70),
        S(1333, s + 13, -3, 64, 73),
        S(1360, s + 8, -1, 64, 74),
        S(1386, s - 2, 0, 57, 66),
        S(1401, s - 11, 0, 47, 56),
        S(1414, s - 21, -2, 31, 40),
        S(1421, s - 31, -5, 15, 21),
    ]
    main = ("sleeve", a.jacket, "jacket")
    stripe_jacket(
        a,
        upper,
        16,
        0.94,
        fold,
        lambda t: -6 - 6 * k * sin(t),
        9,
        [main, ("thinTrim", PATCH), main, ("sleeveTrim", WARM), main],
    )
    a.group("foreArm" + side)
    a.mat("sleeve", a.jacket, "jacket")
    lower = [
        S(830, w, 38, 34, 40),
        S(840, w + 1, 36, 43, 43),
        S(853, w + 1, 34, 50, 49),
        S(867, w, 31, 46, 46),
        S(880, w + 1, 29, 49, 52),
        S(954, e + 7, 7, 51, 55),
        S(982, e + 7, 1, 57, 58),
        S(993, e + 6, -4, 53, 52),
        S(1012, e + 6, -10, 57, 56),
        S(1032, e + 4, -14, 55, 53),
        S(1055, e + 2, -16, 54, 55),
        S(1072, e, -16, 54, 53),
        S(1092, e, -16, 49, 48),
        S(1110, e, -17, 36, 36),
        S(1121, e, -15, 21, 21),
    ]
    a.rings(lower, 14, e=0.95, warp=fold)
    a.mat("cuff", rib)
    a.rings(
        [S(798, w, 45, 34, 35), S(801, w, 44, 39, 39), S(832, w, 38, 40, 42), S(838, w, 36, 43, 43)], 14
    )
    a.mat("cuffEdge", WARM)
    a.rings([S(808, w, 43, 41, 42), S(813, w, 42, 42, 42)], 14, caps=False)
    # Relaxed hands, fingers with two phalange bends.
    a.mat("hand", a.skin, "skin")
    a.rings(
        [
            S(695, w + 5, 59, 13, 28),
            S(705, w + 8, 58, 20, 38),
            S(732, w + 6, 56, 23, 41),
            S(763, w + 1, 50, 23, 34),
            S(786, w, 47, 19, 28),
            S(824, w, 41, 23, 32),
        ],
        12,
        e=0.85,
    )
    for i, (depth, ln, thick) in enumerate(
        [(87, 60, 10.1), (68, 68, 10.5), (49, 64, 9.9), (31, 50, 8.9)]
    ):
        pts = [
            (k * (w + 9), depth, 720),
            (k * (w + 10), depth + 1, 691),
            (k * (w + 3), depth - 2, 718 - ln * 0.79),
            (k * (w - 7), depth - 4, 718 - ln + 4),
            (k * (w - 11), depth - 5, 718 - ln),
        ]
        a.tube(pts, [thick, thick * 0.93, thick * 0.83, thick * 0.72, thick * 0.43], 7)
    a.tube(
        [
            (k * (w - 7), 72, 766),
            (k * (w - 13), 86, 752),
            (k * (w - 17), 98, 732),
            (k * (w - 19), 100, 711),
            (k * (w - 14), 100, 701),
        ],
        [13, 14, 12, 10, 7],
        8,
    )
    if k < 0:
        a.mat("watchBand", JET)
        a.rings([S(776, w + 1, 48, 25, 31), S(794, w, 45, 24, 31)], 12)
        a.ell((k * (w + 24), 46, 785), (5, 20, 17), 8, 4, 0.55)
        a.mat("watchFace", "#81bbb7")
        a.ell((k * (w + 29), 46, 785), (1.2, 13, 11), 8, 4, 0.56)


def leg(a, k):
    side = "R" if k > 0 else "L"
    f = a.f
    a.group("thigh" + side)
    a.mat("trousers", a.pants, "pants")

    def S(z, x, y, rx, ry):
        return z, k * x, y, rx, ry

    def fold(x, y, z, t, r):
        w = (3.6 if r < 6 else 2.0) * sin(3 * t + r * 0.77) + 1.4 * cos(5 * t + r * 0.26)
        return x + w * sin(t), y + w * cos(t), z + 4 * cos(t * 3 + r * 0.72)

    a.rings(
        [
            S(452, 105, 13, 33, 42),
            S(467, 106, 13, 49, 54),
            S(486, 106, 12, 59, 63),
            S(501, 106, 11, 65, 70),
            S(519, 107, 8, 66, 64),
            S(535, 106, 8, 61, 65),
            S(560, 105, 7, 65, 71),
            S(625, 103, 6, 70, 78),
            S(702, 97, 3, 74, 86),
            S(774, 92, -3, 82, 94),
            S(835, 87, -10, 90, 105),
            S(866, 83, -10, 90, 95),
            S(897, 79, -9, 83, 84),
            S(927, 76, -8, 75, 69),
            S(947, 75, -6, 62, 52),
        ],
        16,
        0.88,
        fold,
    )
    a.mat("sideSeam", "#536273")
    a.tube(
        [
            (k * x, y, z)
            for z, x, y in [
                (507, 171, 9),
                (625, 172, 6),
                (705, 172, 3),
                (786, 175, -1),
                (846, 177, -11),
                (872, 173, -10),
                (891, 160, -8),
            ]
        ],
        1.8,
        4,
    )
    # Soft side pocket.
    a.mat("cargo", "#424f60")
    a.rings(
        [S(630, 166, 6, 6, 26), S(639, 167, 6, 10, 48), S(729, 168, 6, 12, 52), S(743, 167, 6, 9, 42)],
        12,
        0.54,
    )
    a.mat("flap", INK)
    a.rings([S(712, 173, 4, 8, 38), S(719, 173, 5, 12, 54), S(745, 172, 6, 12, 53)], 12, 0.48)
    a.mat("snap", SLATE)
    a.ell((k * 185, -1, 727), (3, 4, 4), 6, 3)
    a.group("shin" + side)
    a.mat("trousers", a.pants, "pants")
    a.rings(
        [
            S(115, 109, -6, 47, 52),
            S(121, 109, -5, 53, 57),
            S(137, 108, -4, 59, 61),
            S(152, 108, -5, 55, 56),
            S(166, 111, -6, 58, 56),
            S(184, 110, -7, 51, 56),
            S(218, 110, -7, 51, 56),
            S(286, 110, -8, 54, 61),
            S(348, 108, -8, 60, 68),
            S(405, 108, -3, 63, 68),
            S(449, 106, 2, 61, 65),
            S(466, 106, 9, 59, 61),
            S(489, 106, 13, 63, 65),
            S(505, 105, 13, 62, 66),
            S(520, 105, 13, 52, 55),
            S(539, 105, 12, 31, 40),
        ],
        15,
        0.91,
        fold,
    )
    a.mat("ankle", INK)
    a.rings([S(98, 109, -4, 44, 52), S(103, 109, -5, 50, 53), S(122, 109, -6, 53, 56)], 14, 0.90)
    a.mat("sock", ZINC)
    a.rings([S(62, 109, -6, 39, 42), S(120, 109, -2, 41, 43)], 12, e=0.98)


def trainer(a, k):
    a.group("foot" + ("R" if k > 0 else "L"))
    center = vert(k * 109, 0, 0)
    twist = rot(-k * 0.075)
    length = 0.94 if a.f else 1.0

    def at(x, y, z):
        return center + twist @ vert(k * x, y * length, z)

    def ring(z, x, y, rx, ry, e=0.65, n=18):
        rr = []
        for j in range(n):
            t = TAU * j / n
            c = ca(t, e)
            w = sa(t, e)
            a0 = x + rx * w * (1 + 0.13 * c)
            rr.append(center + twist @ vert(a0, (y + ry * c) * length, z + max(0, c - 0.78) * 27))
        return rr

    a.mat("sole", "#4b505a")
    a.loft([ring(1, 0, 57, 51, 129), ring(3, 0, 57, 56, 133), ring(10, 0, 57, 58, 135)])
    a.mat("rubber", WARM)
    a.loft(
        [
            ring(8, 0, 57, 58, 134),
            ring(13, 0, 57, 60, 136),
            ring(27, 0, 57, 60, 136),
            ring(33, 0, 57, 58, 134),
        ]
    )
    a.mat("trainers", a.shoes, "shoes")
    a.loft(
        [
            ring(30, 0, 57, 58, 133),
            ring(43, 0, 57, 57, 132),
            ring(56, 0, 55, 56, 124),
            ring(64, 0, 49, 53, 113),
            ring(72, 0, 31, 51, 98),
            ring(86, 0, 10, 47, 78),
            ring(101, 0, -5, 46, 64),
            ring(108, 0, -5, 46, 58),
            ring(109, 0, -5, 38, 47),
        ]
    )
    a.mat("heel", "#4c6982")
    a.tube(
        [
            at(*p)
            for p in [
                (53, 47, 42),
                (51, 15, 49),
                (47, -25, 65),
                (37, -55, 70),
                (0, -73, 70),
                (-36, -55, 70),
                (-47, -25, 65),
            ]
        ],
        [(9, 3)] * 7,
        6,
        major=(0, 0, 1),
    )
    a.mat("tongue", SLATE)
    a.tube(
        [at(*p) for p in [(0, 44, 112), (0, 62, 103), (0, 83, 94), (0, 106, 83), (0, 134, 73)]],
        [(28, 3.5)] * 5,
        8,
        major=(1, 0, 0),
    )
    a.mat("laces", "#faf9ed")
    for j in range(4):
        y = 59 + 20 * j
        z = 109 - 9.7 * j
        a.tube(
            [
                at(x, y + yy, z + dz)
                for x, yy, dz in [(-34, 0, -13), (-21, 1, -1), (0, 2, 1), (21, 3, -1), (34, 5, -15)]
            ],
            2.25,
            5,
        )
    a.mat("eyestay", "#617381")
    for sign in (-1, 1):
        a.tube(
            [at(sign * 32, y, z) for y, z in [(43, 99), (63, 93), (89, 83), (120, 69), (135, 59)]],
            [(5, 3)] * 5,
            6,
            major=[1, 0, 0],
        )
    a.mat("soleTick", PATCH)
    a.tube(
        [at(x, y, z) for x, y, z in [(54, 32, 57), (56, 51, 47), (56, 92, 59)]],
        [(5, 3)] * 3,
        5,
        major=(0, 0, 1),
    )


def backpack(a):
    a.group("bag")
    a.mat("backpack", a.bag, "bag")
    # Sixteen-sided softened squared profile, shown prominently during walking.
    a.rings(
        [
            (981, 0, -133, 88, 44),
            (991, 0, -142, 129, 59),
            (1009, 0, -147, 148, 72),
            (1045, 0, -150, 153, 80),
            (1193, 0, -153, 148, 83),
            (1281, 0, -144, 145, 79),
            (1332, 0, -133, 134, 71),
            (1357, 0, -128, 117, 62),
            (1371, 0, -119, 80, 50),
            (1379, 0, -115, 41, 33),
        ],
        22,
        e=0.6,
    )
    a.mat("backpackBase", INK)
    a.rings(
        [
            (974, 0, -136, 109, 63),
            (981, 0, -141, 140, 75),
            (999, 0, -146, 155, 81),
            (1038, 0, -150, 158, 84),
        ],
        20,
        e=0.57,
    )
    a.mat("backpackWelt", "#764b38")
    a.rings([(1038, 0, -151, 159, 85), (1045, 0, -151, 157, 84)], 20, e=0.55, caps=False)
    a.mat("lid", a.bag, "bag")
    a.rings(
        [
            (1232, 0, -182, 123, 53),
            (1244, 0, -180, 143, 63),
            (1291, 0, -170, 142, 61),
            (1328, 0, -154, 133, 57),
            (1350, 0, -141, 111, 57),
        ],
        20,
        e=0.55,
    )
    a.mat("lidEdge", INK)
    a.rings([(1227, 0, -181, 123, 55), (1234, 0, -183, 133, 58), (1240, 0, -181, 142, 61)], 20, e=0.57)
    a.mat("frontPocket", a.bag, "bag")
    a.rings(
        [
            (1049, 0, -198, 100, 42),
            (1056, 0, -205, 116, 46),
            (1160, 0, -208, 122, 50),
            (1183, 0, -201, 112, 45),
            (1190, 0, -190, 99, 37),
        ],
        16,
        e=0.5,
    )
    a.mat("zip", JET)
    a.tube(
        [
            (-115, -245, 1157),
            (-105, -254, 1157),
            (-65, -259, 1158),
            (0, -260, 1158),
            (65, -259, 1158),
            (105, -254, 1157),
            (115, -245, 1157),
        ],
        3.8,
        n=6,
    )
    a.mat("zipPull", ZINC)
    a.tube([(85, -260, 1157), (83, -260, 1140), (81, -262, 1132)], 2.3, 5)
    a.mat("maker", WARM)
    a.cuboid((0, -241, 1281), (78, 5, 34))
    a.mat("makerInk", INK)
    # On the pack, the little route number "219" refers to Ningliu Road.
    for path in [
        [(-27, 1288), (-24, 1291), (-17, 1291), (-14, 1287), (-15, 1283), (-28, 1273), (-14, 1273)],
        [(-4, 1287), (1, 1291), (1, 1273)],
        [(-4, 1273), (6, 1273)],
        [
            (25, 1281),
            (17, 1281),
            (14, 1284),
            (14, 1289),
            (17, 1291),
            (23, 1291),
            (26, 1288),
            (26, 1281),
            (20, 1273),
            (16, 1273),
        ],
    ]:
        a.tube([(x, -244, z) for x, z in path], 1.8, 5, major=[0, 1, 0])
    a.mat("handle", INK)
    a.line([(-64, -115, 1355), (-61, -137, 1435), (61, -137, 1435), (64, -115, 1355)], 8, 6, 8)
    for k in (-1, 1):

        def path(pts):
            return [(k * x, y, z) for x, y, z in pts]

        # padded shoulder straps and exposed tail end.
        a.mat("straps", INK)
        strap = path(
            [
                (83, -136, 1295),
                (83, -116, 1380),
                (89, -68, 1438),
                (91, -24, 1460),
                (94, 20, 1452),
                (101, 61, 1424),
                (116, 82, 1377),
                (122, 90, 1322),
                (131, 90, 1271),
                (139, 81, 1216),
                (147, 63, 1165),
                (157, 31, 1138),
                (165, -6, 1118),
                (160, -66, 1094),
                (142, -141, 1083),
            ]
        )
        a.tube(
            strap,
            [
                (18, 8),
                (23, 9),
                (23, 10),
                (23, 10),
                (24, 10),
                (25, 11),
                (26, 10),
                (25, 11),
                (24, 11),
                (23, 10),
                (19, 9),
                (17, 8),
                (14, 6),
                (13, 5),
                (12, 5),
            ],
            8,
            major=[1, 0, 0],
        )
        a.mat("strapsInner", SLATE)
        a.tube(
            path(
                [(100, 71, 1423), (115, 94, 1377), (122, 101, 1321), (130, 101, 1272), (139, 92, 1218)]
            ),
            [(10, 2)] * 5,
            5,
            major=[1, 0, 0],
        )
        a.mat("hardware", JET)
        a.cuboid((k * 138, 91, 1220), (48, 12, 31), yaw=-k * 0.22)
        a.mat("strapBand", PATCH)
        a.cuboid((k * 138, 99, 1223), (33, 7, 8), yaw=-k * 0.22)
        a.mat("lidWebbing", INK)
        a.tube(
            path(
                [
                    (77, -184, 1345),
                    (78, -216, 1318),
                    (80, -232, 1294),
                    (81, -241, 1259),
                    (82, -241, 1228),
                    (80, -229, 1204),
                    (78, -247, 1185),
                ]
            ),
            [(12, 4)] * 7,
            6,
            major=[1, 0, 0],
        )
        a.mat("fastener", SLATE)
        a.cuboid((k * 81, -246, 1230), (33, 11, 43))
        a.mat("fastenerInset", JET)
        a.cuboid((k * 81, -253, 1230), (20, 4, 20))
        a.mat("fastenerEdge", ZINC)
        a.cuboid((k * 81, -255, 1235), (22, 4, 4))
        # Side elastic sleeve and drinking flask.
        a.mat("sidePocket", INK)
        a.rings(
            [
                (999, 132 * k, -142, 23, 51),
                (1025, 138 * k, -146, 29, 58),
                (1144, 138 * k, -146, 33, 64),
                (1150, 138 * k, -146, 30, 61),
            ],
            12,
            e=0.67,
        )
        if k > 0:
            a.mat("flask", "#7ea7a0")
            a.rings(
                [(1125, 140, -155, 27, 30), (1181, 140, -155, 27, 30), (1195, 140, -155, 19, 21)], 12, 1
            )
            a.mat("flaskCap", JET)
            a.rings([(1194, 140, -155, 21, 22), (1209, 140, -155, 21, 22)], 12, 1)
