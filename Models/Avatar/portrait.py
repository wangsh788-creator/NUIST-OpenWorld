"""Sculpted face topology and swept locks for the two player looks."""

from meshlib import *
from math import acos


def sculpt(a):
    f = a.f
    a.group("head")
    a.mat("face", a.skin, "skin")
    # Rounded jaw, cheekbones and cranium. Rows concentrate at the lips, bridge and orbits.
    sections = [
        (1510, 9, 47, 28),
        (1514, 21, 62, 7),
        (1521, 35, 70, -16),
        (1534, 49, 72, -38),
        (1545, 56, 73.3, -51),
        (1552, 59, 76, -57),
        (1559, 62, 77, -61),
        (1566, 64, 75, -69),
        (1574, 67, 74, -77),
        (1580, 69, 73, -84),
        (1584, 69.7, 73, -86),
        (1587, 70.6, 73, -88),
        (1590, 71.45, 73, -90),
        (1594, 72.4, 73.8, -93),
        (1597, 73, 74, -94),
        (1608, 75, 76, -99),
        (1619, 77, 76, -103),
        (1627, 78, 75, -105),
        (1634, 79, 76, -108),
        (1642, 80, 78, -110),
        (1654, 81, 78, -110),
        (1669, 81, 76, -109),
        (1687, 79, 69, -104),
        (1706, 72, 58, -98),
        (1723, 59, 43, -83),
        (1738, 38, 22, -65),
        (1744, 20, 1, -40),
        (1746, 6, -12, -27),
    ]
    if f:
        sections = [
            (
                z,
                rx - (min(rx * 0.08, 4.5) * smooth(z, 1592, 1535)),
                yf - 1.4 * smooth(z, 1609, 1563),
                yb,
            )
            for z, rx, yf, yb in sections
        ]
    tt = np.array(sections).T

    def params(z):
        return tuple(np.interp(z, tt[0], v) for v in tt[1:])

    def deform(x, z):
        u = abs(x)
        bridge = (8.5 if f else 10.7) * bell(x, 9.5) * bell(z - 1607, 28)
        nose = (14.35 if f else 16.55) * bell(x, 11.8) * bell(z - 1586, 10.8)
        wings = 6.3 * bell(u - 11.8, 6.6) * bell(z - 1582, 5.4)
        orbit = -5 * bell(u - 32, 20) * bell(z - 1622, 12.8)
        brow = 3.5 * bell(u - 32, 23) * bell(z - 1642, 7.5)
        cheek = 4.4 * bell(u - 48, 18) * bell(z - 1600, 19)
        mouth = 3.1 * bell(x, 26) * bell(z - 1558, 10)
        chin = 2.5 * bell(x, 18) * bell(z - 1521, 12)
        return bridge + nose + wings + orbit + brow + cheek + mouth + chin

    def face_y(x, z):
        rx, yf, yb = params(z)
        cy = (yf + yb) * 0.5
        return cy + (yf - cy) * max(0.00001, 1 - (abs(x) / rx) ** 2.31) ** (1 / 2.31) + deform(x, z)

    def face(x, z, d=0):
        return (x, face_y(x, z) + d, z)

    angles = np.r_[
        np.linspace(-pi, -1.3, 10, endpoint=False),
        np.linspace(-1.3, -0.28, 12, endpoint=False),
        np.linspace(-0.28, 0.28, 8, endpoint=False),
        np.linspace(0.28, 1.3, 12, endpoint=False),
        np.linspace(1.30, pi, 10, endpoint=False),
    ]
    # Slightly stronger shaping at the nose with a dense front grid and a coarser rear.
    rings = []
    for z, rx, yf, yb in sections:
        q = []
        for t in angles:
            c = cos(t)
            x = rx * sin(t)
            if c >= 0:
                y = face_y(x, z)
            else:
                y = (yf + yb) * 0.5 + (yf - yb) * 0.5 * c
            q.append((x, y, z))
        rings.append(q)
    a.loft(rings)
    a.mat("skin", a.skin, "skin")
    for k in (-1, 1):
        a.ell((k * 76, -6, 1600), (12.1, 16, 31), 12, 6, 0.97)
        a.mat("pinna", "#ce8b76" if f else "#c68268")
        a.ell((k * 84, -3, 1600), (5.25, 10.2, 20.2), 9, 5, 0.98)
        a.mat("skin", a.skin, "skin")
        a.tube(
            [(k * 87, 2, 1589), (k * 88, -6, 1597), (k * 88, -4, 1608), (k * 86, 3, 1605)],
            [2.8, 3.5, 3.7, 3],
            5,
        )
        if f:
            a.mat("stud", "#f0dfb4")
            a.ell((k * 85, 3, 1580), (3, 3, 3.7), 7, 4)
            a.mat("skin", a.skin, "skin")
    # Almond profile eyelids and slightly curved irises, with eye glints modelled in geometry.
    for k in (-1, 1):
        cx = 32.1
        w = 16.3 if f else 15.85
        zmid = 1620.5

        def eyes(t):
            x = cx + w * t
            curved = max(0.001, 1 - t * t) ** 0.8
            z = zmid + (2.8 if f else 2.0) * t
            up = z + (7.3 if f else 5.85) * curved
            low = z - (5.7 if f else 4.88) * curved
            return x, low, up

        def eyeP(t, v, off):
            x, lo, hi = eyes(t)
            z = lo + (hi - lo) * v
            return face(k * x, z, off + 1.35 + 2.7 * (1 - t * t) * sin(pi * v))

        a.mat("sclera", "#efe8da")
        tvals = np.linspace(-0.995, 0.995, 13)
        a.patch([[eyeP(t, v, 0) for t in tvals] for v in (0, 0.26, 0.5, 0.74, 1)], flip=k < 0)
        irisR = 6.45 if f else 5.96

        def iris(r, ofs, material, col):
            a.mat(material, col)
            rows = []
            for v in (0, 0.25, 0.5, 0.75, 1):
                row = []
                for x in np.linspace(-0.985, 0.985, 10):
                    u = cx - 0.85 + r * x
                    t = (u - cx) / w
                    _, lo, hi = eyes(t)
                    dy = r * sqrt(max(0.005, 1 - x * x))
                    offset = zmid + (1.2 if f else 1)
                    z1 = max(lo, offset - dy)
                    z2 = min(hi, offset + dy)
                    row.append(eyeP(t, (z1 + (z2 - z1) * v - lo) / (hi - lo), ofs))
                rows.append(row)
            a.patch(rows, flip=k < 0)

        iris(irisR, 1.14, "iris", "#4a302d")
        iris(irisR * 0.64, 1.6, "pupil", "#201e24")
        a.mat("glint", "#fff7e4")
        a.ell(face(k * (cx - 0.7) - 1.9, zmid + 2.95, 6.0), (1.33, 1.0, 1.28), 6, 3)
        a.mat("lash", "#35232a")
        edge = [eyeP(t, 1, 1.17) for t in tvals]
        a.tube(edge, [0.33, 0.75, 1, 1.14, 1.36, 1.48, 1.51, 1.56, 1.61, 1.63, 1.48, 1.19, 0.33], 5)
        if f:
            a.tube([edge[-4], edge[-2], face(k * 51.3, 1625.5, 1.7)], [1.1, 1.05, 0.12], 5)
        a.mat("fold", "#b8775e" if not f else "#c78773")
        a.tube([eyeP(t, 0, 0.35) for t in tvals], [0.17] + [0.52] * 11 + [0.13], 4)
        a.tube(
            [face(k * eyes(t)[0], eyes(t)[2] + 3.3, 1.48) for t in np.linspace(-0.81, 0.96, 8)],
            [0.18, 0.32, 0.53, 0.59, 0.69, 0.76, 0.56, 0.24],
            4,
        )
        a.mat("brows", "#402e2c" if f else "#352728")
        brow = []
        for x, z in [
            (11.8, 1635.7),
            (16, 1636.5),
            (26, 1638.7),
            (36, 1640),
            (46, 1639),
            (54, 1636.5),
            (57, 1635.2),
        ]:
            brow.append(face(k * x, z + (1.5 if f else 0), 2))
        width = 2.55 if f else 3.15
        a.tube(
            brow,
            [
                (h, 1.2)
                for h in [width * 0.38, width, width * 1.04, width, width * 0.88, width * 0.54, 0.32]
            ],
            6,
            major=(0, 0, 1),
        )
        # Nostrils.
        a.mat("nostril", "#965c4a")
        a.tube(
            [
                face(k * x, z, 1.63)
                for x, z in [(5.7, 1579.9), (8.5, 1580.7), (11.3, 1580.4), (13.5, 1579.3)]
            ],
            [0.39, 1.2, 1.1, 0.35],
            5,
        )
    # Two nested lip arcs, tiny upturn at the corners.
    upper = []
    lower = []
    line = []
    for x in np.linspace(-21.7, 21.7, 15):
        u = x / 22
        w = max(0.018, 1 - u * u)
        z = 1554.4 + 2.55 * u * u
        base = face(x, z, 1.55 + 1.4 * w)
        line.append(base)
        upper.append(face(x, z + w * (2.5 + 1.42 * bell(abs(x) - 6, 4)), 1.3))
        lower.append(face(x, z - 4.55 * w, 1.25))
    a.mat("lowerLip", "#cc7f74" if f else "#c38571")
    a.patch([lower, line])
    a.mat("upperLip", "#b66962" if f else "#af6b5b")
    a.patch([line, upper])
    a.mat("lips", "#884c46")
    a.tube([(x, y + 0.57, z) for x, y, z in line], [0.29] + [0.73] * 13 + [0.29], 5)
    # Thin metal browline optical frames with open lenses.
    a.group("glasses")
    a.mat("frames", "#69483c" if f else "#302e34")
    for k in (-1, 1):
        points = []
        for t in np.arange(22) * TAU / 22:
            x = 33.5 + 27.1 * sa(t, 0.83 if f else 0.69)
            z = 1618.6 + (19.8 if f else 18.1) * ca(t, 0.83 if f else 0.69)
            y = 89.5 - 0.0045 * x * x
            points.append((k * x, y, z))
        a.tube(
            points,
            [(1.28 if f else 1.55) * (1 + 0.17 * cos(t)) for t in np.arange(22) * TAU / 22],
            6,
            closed=True,
        )
        a.tube(
            [
                (k * 60, 73.8, 1624),
                (k * 65, 73.4, 1624.2),
                (k * 78, 37, 1627),
                (k * 82, -6, 1629),
                (k * 83, -15, 1626),
                (k * 84, -19, 1612),
            ],
            [1.8, 2.15, 1.7, 1.85, 1.65, 1],
            6,
        )
        a.mat("hinge", "#c8ad7d")
        a.cuboid((k * 62, 74.5, 1624), (5.5, 3, 3.5))
        a.mat("frames", "#69483c" if f else "#302e34")
    a.line([(-6.5, 89.6, 1621), (0, 94.5, 1631), (6.5, 89.6, 1621)], 1.34, 6, 6)
    hairstyle(a)


def hairstyle(a):
    """Shell and broad swept strands, swept over the head toward the temples."""
    f = a.f
    a.group("hair")
    a.mat("hair", a.hair, "hair")

    def boundary(t):
        t = abs((t + pi) % TAU - pi)
        return np.interp(
            t,
            [0, 0.22, 0.5, 0.85, 1.05, 1.2, 1.31, 1.40, 1.52, 1.74, 1.84, 2.12, 2.44, pi],
            [1683, 1686, 1681, 1662, 1655, 1641, 1596, 1602, 1630, 1623, 1589, 1568, 1551, 1544],
        ) + (0 if f else -5)

    def shell(t, u):
        base = boundary(t)
        peak = 1760 if f else 1765
        fr = cos(t)
        side = sin(t)
        z = base + (peak - base) * sin(u * pi / 2)
        q = (z - 1651) / (peak - 1651)
        s = sqrt(max(0.0008, 1 - max(q, 0) ** 2))
        s *= 1 - 0.33 * max(-q, 0) ** 1.4
        s *= 1 + 0.014 * cos(7 * t + 0.6 * u)
        rx = (89 if f else 91) * s
        ry = (109 if f else 112) * s
        x = side * rx
        y = -14 - 7 * u + ry * fr
        if z < 1641 and abs(t) > 1.1 and cos(t) > -0.34:
            x *= 0.97
            y += max(0, 1641 - z) * 0.19
        return x, y, z

    n = 46
    cap = [shell(t, 0) for t in np.arange(n) * TAU / n]
    rings = [[(x * 0.82, y * 0.84, z + 13) for x, y, z in cap]]
    rings.extend(
        [
            [shell(t, u) for t in np.arange(n) * TAU / n]
            for u in [0, 0.08, 0.17, 0.31, 0.46, 0.61, 0.77, 0.90, 0.979]
        ]
    )
    a.loft(rings, caps=(False, True))

    def lock(pts, width, depth, major=(1, 0, 0), steps=8, n=7, shade=0):
        if shade == 0:
            a.mat("hair", a.hair, "hair")
        else:
            a.mat("root", a.basehair)
        path = bez(pts, steps)
        scale = [
            np.interp(t, [0, 0.2, 0.48, 0.68, 0.9, 1], [0.30, 0.84, 1, 0.83, 0.46, 0.025])
            for t in np.linspace(0, 1, steps)
        ]
        a.tube(path, [(u * width, u * depth) for u in scale], n, major=major)

    if not f:
        # Asymmetric, layered, swept front with a slight off-centre part.
        lock([(-26, 14, 1751), (20, 74, 1765), (75, 91, 1709), (75, 32, 1642)], 27, 17)
        lock([(-23, 18, 1753), (-3, 85, 1750), (4, 111, 1698), (39, 90, 1651)], 23, 13)
        lock([(-25, 42, 1741), (-5, 85, 1742), (-22, 101, 1682), (7, 97, 1652)], 16, 10)
        lock([(-18, 48, 1736), (-53, 74, 1738), (-55, 96, 1683), (-62, 63, 1640)], 21, 15)
        lock([(-9, 45, 1735), (-25, 85, 1733), (-33, 104, 1677), (-42, 82, 1648)], 13, 11)
        lock([(-20, 52, 1737), (-60, 76, 1738), (-93, 42, 1687), (-83, 7, 1640)], 17, 15)
        lock([(10, 55, 1735), (38, 91, 1731), (49, 105, 1680), (68, 62, 1645)], 18, 11)
        lock([(0, 49, 1734), (42, 52, 1743), (91, 36, 1711), (86, -13, 1642)], 26, 14)
        lock([(-28, 52, 1734), (-35, 99, 1704), (-6, 110, 1670), (-4, 98, 1648)], 6, 5)
        lock([(8, 53, 1738), (29, 121, 1715), (53, 99, 1670), (62, 78, 1652)], 7, 6)
        lock([(-9, 77, 1711), (10, 118, 1694), (23, 104, 1660), (38, 79, 1648)], 5, 4)
        for k in (-1, 1):
            lock(
                [(k * 19, -49, 1742), (k * 83, -40, 1735), (k * 99, -25, 1698), (k * 83, -40, 1600)],
                21,
                12,
                (0, 1, 0),
            )
            lock(
                [(k * 54, 28, 1723), (k * 95, 45, 1693), (k * 93, 33, 1655), (k * 78, 23, 1607)],
                14,
                9,
                (0, 1, 0),
            )
            lock(
                [(k * 30, -60, 1738), (k * 53, -116, 1696), (k * 76, -91, 1641), (k * 62, -82, 1574)],
                24,
                12,
            )
        lock([(-56, 2, 1723), (-53, -13, 1762), (-16, -59, 1765), (32, -76, 1734)], 19, 11, (0, 1, 0))
        lock([(-53, -27, 1726), (-49, -9, 1763), (-18, 8, 1769), (29, -17, 1750)], 18, 12, (0, 1, 0))
    else:
        # Centre parted bob tied behind, with two soft framing locks.
        for k in (-1, 1):
            lock(
                [(k * 7, 6, 1751), (k * 25, 87, 1751), (k * 65, 104, 1692), (k * 82, 30, 1625)], 23, 12
            )
            lock(
                [(k * 4, 59, 1733), (k * 9, 110, 1705), (k * 37, 103, 1674), (k * 65, 71, 1633)], 13, 8
            )
            lock(
                [(k * 44, 75, 1695), (k * 80, 70, 1672), (k * 81, 45, 1603), (k * 66, 37, 1532)],
                11,
                6,
                (0, 1, 0),
                10,
            )
            lock(
                [(k * 62, 63, 1677), (k * 85, 43, 1611), (k * 69, 43, 1554), (k * 86, 35, 1520)],
                6,
                3,
                (0, 1, 0),
                9,
            )
            lock(
                [(k * 9, 33, 1742), (k * 91, 2, 1743), (k * 111, -71, 1678), (k * 8, -120, 1662)],
                21,
                12,
                (0, 0, 1),
                10,
            )
            lock(
                [(k * 60, 24, 1686), (k * 116, -52, 1613), (k * 48, -112, 1607), (k * 10, -120, 1661)],
                19,
                10,
                (0, 0, 1),
                9,
            )
        a.mat("ribbon", "#a34933")
        a.ell((0, -119, 1654), (38, 30, 36), 12, 6)
        lock(
            [(0, -126, 1659), (-4, -206, 1719), (39, -228, 1584), (-9, -191, 1485), (38, -210, 1392)],
            43,
            33,
            (1, 0, 0),
            14,
            10,
        )
        lock(
            [
                (-5, -133, 1660),
                (-39, -176, 1667),
                (-36, -235, 1553),
                (-31, -173, 1510),
                (-8, -203, 1435),
            ],
            26,
            23,
            (1, 0, 0),
            12,
            8,
        )
        lock(
            [(6, -129, 1662), (27, -141, 1676), (67, -200, 1568), (45, -177, 1520), (61, -202, 1450)],
            20,
            18,
            (1, 0, 0),
            12,
            8,
        )
    if not f:
        for off in (-0.14, 0.50, 1.11):
            x1 = 10 + off * 32
            lock(
                [(x1 - 37, 55, 1740), (x1 - 15, 86, 1731), (x1 + 5, 107, 1695), (x1 + 18, 87, 1662)],
                2,
                2,
                steps=9,
                n=5,
                shade=1,
            )
        for k in (-1, 1):
            lock(
                [(k * 13, 45, 1741), (k * 40, 69, 1744), (k * 81, 72, 1700), (k * 76, 38, 1644)],
                2.2,
                1.5,
                steps=9,
                n=5,
                shade=1,
            )
            lock(
                [(k * 62, -48, 1704), (k * 80, -75, 1669), (k * 73, -92, 1611), (k * 51, -89, 1574)],
                2.1,
                1.7,
                steps=8,
                n=5,
                shade=1,
            )
    else:
        for k in (-1, 1):
            lock(
                [(k * 3, 33, 1751), (k * 66, 86, 1753), (k * 76, 77, 1685), (k * 81, 38, 1622)],
                2.6,
                2.1,
                steps=10,
                n=5,
                shade=1,
            )
            lock(
                [(k * 14, 32, 1754), (k * 97, 16, 1755), (k * 115, -68, 1694), (k * 14, -122, 1667)],
                1.6,
                2,
                steps=11,
                n=5,
                shade=1,
            )
            lock(
                [
                    (k * 4, -127, 1665),
                    (k * 26, -220, 1708),
                    (k * 12, -250, 1579),
                    (k * 15, -211, 1460),
                    (35, -213, 1399),
                ],
                2.2,
                2.4,
                steps=13,
                n=5,
                shade=1,
            )
    # A few larger locks at the nape softly interrupt the round outline.
    for k in (-1, 1):
        lock(
            [(k * 17, -95, 1691), (k * 51, -112, 1650), (k * 43, -110, 1617), (k * 23, -90, 1551)],
            18,
            10,
        )
