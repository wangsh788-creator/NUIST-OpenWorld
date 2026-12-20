"""阅江楼 · six stone-clad storeys enclosing one open, walkable quadrangle."""

from math import pi, sin, cos
from mesh import rect, circle
from venue import STONE, ALU, INK, GOLD, COPING, GREY, balustrade, cycad, planter_ring, spans, tint

WALL, JOINT, CAP = 0xB8B6AF, 0x636664, 0xCACBC6
PITCH = 3.75
BASE = 0.94
HIGH = BASE + PITCH * 2
TOP = 23.52
DEPTH = 0.408


def shell(m):
    with m.section("口字形楼体与两处贯通门洞"):
        # Leave both passages open all the way to the court. The inner north
        # wall continues behind the eastern pillars rather than closing the corner.
        def block(l, b, r, t, h=TOP, z=-0.09):
            m.volume(l, b, r, t, h, WALL, z, cap=0xBCBDB7)

        block(12.47, -41.13, 25.66, 7.50)
        block(-25.66, -41.13, -15.21, 11.5)
        block(-25.66, 21.68, -15.21, 41.13)
        block(-15.21, 21.68, 12.47, 41.13)
        block(-15.21, -41.13, 12.47, -21.68)
        block(12.47, 35, 25.66, 41.13)
        block(12.47, 7.50, 25.66, 35, TOP, HIGH)
        block(-25.66, 11.50, -15.21, 21.68, TOP, BASE + 3.42)
        # A small continuation of the second floor crosses the recessed bay.
        block(12.47, 21.68, 16.24, 35, HIGH, BASE + 3.42)
        for x, y, u, v in [
            (-26.04, -41.53, -25.66, 11.5),
            (-26.04, 21.68, -25.66, 41.53),
            (25.66, -41.53, 26.04, 7.50),
            (25.66, 35, 26.04, 41.53),
            (-26.04, -41.53, 26.04, -41.13),
            (-26.04, 41.13, 26.04, 41.53),
        ]:
            m.body(x, y, u, v, TOP)
        for x, y, u, v in [
            (-15.21, -21.68, -14.85, 11.50),
            (12.07, -21.68, 12.47, 7.5),
            (-15.21, -21.68, 12.47, -21.28),
            (-15.21, 21.28, 12.47, 21.68),
        ]:
            m.body(x, y, u, v, TOP)


def joint_grid(f, l, r, lo, hi, n, d):
    for a, b in spans(l, r, n):
        f.plane(a, a + 0.018, lo, hi, JOINT, d)
    for j in range(37):
        h = BASE + j * 0.625
        if lo < h < hi - 0.021:
            f.plane(l, r, h, h + 0.016, JOINT, d + 0.004)


def stone_sash(f, l, r, lo, hi, sample):
    m = f.m
    # Four independent reveals, dark bronze window and staggered vent.
    for x in (l, r):
        m.face(0x9FA6A8, f.p(x, lo, 0.018), f.p(x, hi, 0.018), f.p(x, hi, DEPTH), f.p(x, lo, DEPTH))
    m.top(f.poly(l, r, 0.018, DEPTH), lo, CAP)
    m.top(f.poly(l, r, 0.018, DEPTH)[::-1], hi, 0x989A95)
    f.plane(l, r, lo, hi, 0x232F3F, 0.017)
    blue = (0x536679, 0x566E83, 0x40586C, 0x415868, 0x495D72, 0x475865)[sample % 6]
    a, b = l + 0.061, r - 0.061
    f.pane(a, b, lo + 0.51, hi - 0.603, 0.033, blue, True)
    f.plane(a, b, lo + 0.059, lo + 0.454, tint(blue, 0.79), 0.029)
    f.plane(a, b, hi - 0.55, hi - 0.052, 0x6A746F if sample % 4 else 0x435767, 0.029)
    f.plane(a, b, hi - 0.61, hi - 0.55, 0x26343C, 0.068)
    f.plane(a, b, lo + 0.474, lo + 0.514, 0x182F44, 0.07)
    if sample % 9 == 2:
        m.face(
            0x303F4E,
            f.p(a, hi - 0.56, 0.29),
            f.p(b, hi - 0.56, 0.29),
            f.p(b, hi, 0.038),
            f.p(a, hi, 0.038),
        )
        m.face(
            0x4F6679,
            f.p(a + 0.045, hi - 0.51, 0.272),
            f.p(b - 0.045, hi - 0.51, 0.272),
            f.p(b - 0.045, hi - 0.049, 0.064),
            f.p(a + 0.045, hi - 0.049, 0.064),
        )
    if sample % 3 == 1:
        for i in range(1, 8):
            x = l + (r - l) * i / 8
            f.plane(x, x + 0.018, lo + 0.024, lo + 0.55, 0x657582, 0.047)
        f.plane(a, b, lo + 0.545, lo + 0.58, 0x6D7D85, 0.048)


def facade(f, l, r, n, *, first=0, skip=(), edge=True):
    """Modular stone panels. The clerestory has its own continuous bronze fins."""
    bays = list(spans(l, r, n))
    for floor in range(first, 5):
        h = BASE + PITCH * floor
        for i, (a, b) in enumerate(bays):
            if (i, floor) in skip:
                continue
            j = (i * 7 + floor * 13 + int(abs(l) * 9)) % 37
            color = tint(WALL, 1 + 0.009 * (j % 5 - 2))
            lo = h + 0.56
            hi = h + 3.09
            u, v = a + (b - a) * 0.25, b - (b - a) * 0.25
            f.facing(a, b, h, lo, DEPTH, "stone", color, (0, 0.02, 1, 0.23))
            f.facing(a, b, hi, h + PITCH, DEPTH, "stone", color, (0, 0.75, 1, 1))
            f.facing(a, u, lo, hi, DEPTH, "stone", color, (0, 0, 0.26, 1))
            f.facing(v, b, lo, hi, DEPTH, "stone", color, (0.68, 0, 0.95, 1))
            f.plane(u - 0.009, u + 0.009, h, h + PITCH, JOINT, DEPTH + 0.006)
            f.plane(v - 0.009, v + 0.009, h, h + PITCH, JOINT, DEPTH + 0.006)
            if floor == 0:
                f.plane(a, b, 0.05, h, WALL, DEPTH)
            for line in range(6):
                z = lo + 0.506 * line
                if line in (0, 5):
                    f.plane(a, b, z, z + 0.016, JOINT, DEPTH + 0.012)
                else:
                    f.plane(a, u, z, z + 0.013, JOINT, DEPTH + 0.012)
                    f.plane(v, b, z, z + 0.013, JOINT, DEPTH + 0.012)
            stone_sash(f, u, v, lo, hi, j)
    base = BASE + 5 * PITCH
    # Dark uprights extend past the glass through the top stone fascia.
    k = max(1, round(n / 4.4))
    f.plane(l, r, base, TOP, WALL, DEPTH)
    for j, (a, b) in enumerate(spans(l, r, k)):
        u, v = a + 0.50, b - 0.50
        z = base + 0.27
        p = round((v - u) / 1.19)
        f.window(
            u,
            v,
            z,
            TOP - 1.04,
            DEPTH + 0.025,
            p,
            frame=INK,
            splits=(0.22, 0.81),
            color=0x394F6C,
            shadow=False,
        )
        for i in range(1, p):
            x = u + (v - u) * i / p
            f.slab(x - 0.072, x + 0.072, z, TOP + 0.02, DEPTH + 0.026, DEPTH + 0.266, 0x344250)
    f.plane(l, r, base + 0.248, base + 0.27, JOINT, DEPTH + 0.018)
    if edge:
        f.slab(l, r, TOP - 0.065, TOP + 0.041, 0.02, DEPTH + 0.264, 0x404D58, 0x939CA1)


def blank(f, l, r, lo, hi, n):
    for s, t in spans(lo, hi, max(1, round((hi - lo) / 5.4))):
        f.facing(l, r, s, t, DEPTH, "stone", WALL)
    joint_grid(f, l, r, lo, hi, n, DEPTH + 0.015)


def strip(f, l, r, lo, hi, n):
    f.plane(l, r, lo, hi, 0x2B3946, 0.036)
    f.window(l, r, lo + 0.084, hi - 0.095, 0.055, n, frame=INK, color=0x334B5C, splits=(0.19, 0.87))
    for x in list(spans(l, r, n))[1:]:
        u = x[0]
        f.slab(u - 0.069, u + 0.069, lo, hi, 0.073, DEPTH + 0.074, 0x35404B)
    f.slab(l, r, lo - 0.075, lo, 0.01, DEPTH, CAP)
    f.slab(l, r, hi, hi + 0.128, 0.01, DEPTH, WALL)


def elevations(m):
    with m.section("临街立面 · 石缝和深窗洞"):
        f = m.side("E", 25.66)
        facade(f, -40, 7.50, 19)
        facade(f, 7.50, 35, 11, first=2)
        blank(f, -41.54, -40, 0.05, TOP, 1)
        blank(f, 35, 41.54, 0.05, TOP, 5)
        f.slab(35, 41.54, TOP - 0.068, TOP + 0.047, 0.01, 0.62, INK, GREY)
        f = m.side("W", -25.66)
        facade(f, -40, -21.68, 7)
        facade(f, -21.68, -11.50, 4, first=2)
        blank(f, -21.68, -11.50, BASE + 3.42, BASE + 4.46, 7)
        strip(f, -21.68, -11.50, BASE + 4.46, BASE + 7.38, 11)
        facade(f, -11.50, 40, 20)
        for a, b in [(-41.54, -40), (40, 41.54)]:
            blank(f, a, b, 0.05, TOP, 1)
        for side, y in (("S", -41.13), ("N", 41.13)):
            f = m.side(side, y)
            facade(
                f,
                -24.99,
                24.99,
                20,
                skip={(i, k) for i in range(9, 13) for k in range(2)} if side == "S" else (),
            )
            for a, b in [(-26.07, -24.99), (24.99, 26.07)]:
                blank(f, a, b, 0.05, TOP, 1)
            if side == "S":
                f.plane(-2.5, 7.50, 0.04, BASE + 7.5, 0xB8BAB9, 0.062)
                f.window(-2.40, 7.39, BASE + 0.15, BASE + 3.42, 0.128, 8, frame=INK, color=0x203B4F)
                strip(f, -2.40, 7.39, BASE + 4.46, BASE + 7.38, 10)
                for x in (-2.49, 7.48):
                    f.slab(x - 0.15, x + 0.15, 0.04, BASE + 4.08, 0.054, 0.941, STONE, solid=True)
                f.slab(-2.64, 7.65, BASE + 3.86, BASE + 4.11, 0.05, 1.04, STONE, COPING, solid=True)
    with m.section("内庭立面 · 顶层连续窗楣"):
        facade(m.side("W", 12.47), -7.5, 21.68, 12)
        facade(m.side("W", 12.47), -21.68, -7.50, 6, first=2)
        facade(m.side("E", -15.21), -21.68, 11.50, 13)
        f = m.side("E", -15.21)
        facade(f, 11.50, 21.68, 4, first=2)
        blank(f, 11.50, 21.68, BASE + 3.42, BASE + 4.46, 6)
        strip(f, 11.50, 21.68, BASE + 4.46, BASE + 7.38, 10)
        facade(m.side("S", 21.68), -15.21, 12.47, 11)
        facade(m.side("N", -21.68), -12.47, 15.21, 11, first=2)


def plaque(f):
    with f.m.section("东北角题名和校徽圆章"):
        f.inscription("阅江楼", 38.09, 13.99, DEPTH + 0.069, 1.666, 0x565E62, 0.094)
        # Model the two-tone relief at the scale visible from the street.
        for rad, col, d in [
            (1.106, 0x98A2A9, 0.448),
            (1.065, 0xE0E6EA, 0.498),
            (0.984, 0x255990, 0.523),
            (0.822, 0xE9F3F9, 0.534),
            (0.784, 0x1C5181, 0.539),
        ]:
            f.m.face(col, *[f.p(38.09 + x, 18.15 + y, d) for x, y in circle(rad, 32)])
        for i in range(24):
            t = i * 2 * pi / 24
            x = 38.09 + cos(t) * 0.903
            z = 18.15 + 0.903 * sin(t)
            f.plane(x - 0.033, x + 0.033, z - 0.033, z + 0.033, 0xE0ECF3, 0.55)
        for y in [-0.17, -0.02]:
            path = [
                f.p(38.09 + t * 0.62, 18.15 + y - 0.087 * sin(4.7 * t), 0.566)
                for t in [(j - 8) / 8 for j in range(17)]
            ]
            for a, b in zip(path, path[1:]):
                f.m.rail(a, b, 0.045, 0xE4EFF5)
        path = [
            f.p(37.95 + 0.331 * cos(i * 0.19), 18.346 + 0.253 * sin(i * 0.19), 0.566) for i in range(18)
        ]
        for a, b in zip(path, path[1:]):
            f.m.rail(a, b, 0.05, 0xF4F6F0)


def portals(m):
    with m.section("东侧挑空主入口"):
        f = m.side("E", 25.66)
        for y, front in ((7.5, "N"), (35.0, "S")):
            end = m.side(front, y)
            a, b = (-26.07, -12.47) if y < 10 else (12.47, 26.07)
            end.plane(a, b, BASE, HIGH, WALL, 0.005)
            joint_grid(end, a, b, BASE, HIGH, 11, 0.009)
        m.landing(rect(12.47, 7.50, 27.39, 35.0), BASE, 0xC0BFB8)
        m.paving(12.47, 7.5, 27.39, 35.0, BASE, 0xDAD8D1)
        for y in (7.68, 8.04, 34.36, 34.72):
            m.top(rect(12.49, y, 27.35, y + 0.064), BASE + 0.008, 0x878987)
        f.stairs(7.67, 34.77, 1.73, 4.39, BASE, 6, color=0xB9B6B1)
        m.top(f.poly(7.15, 35.29, 4.39, 6.65), 0.074, 0xC3BFB8)
        m.paving(30.06, 7.15, 32.31, 35.29, 0.074, 0xD9D5CA, bay=0.68)
        for l in (7.33, 34.79):
            f.slab(l, l + 0.324, 0.055, 1.015, 0.444, 4.45, STONE, CAP, solid=True)
        # Recessed circular lights and square soffit tiles.
        f.slab(7.50, 35.0, HIGH - 0.19, HIGH, -13.17, 0.429, 0x696D6A, STONE)
        for i, (a, b) in enumerate(spans(7.5, 35, 21)):
            for j, (s, t) in enumerate(spans(-13.18, 0.43, 11)):
                m.top(
                    f.poly(a + 0.015, b - 0.015, s + 0.015, t - 0.015)[::-1],
                    HIGH - 0.20,
                    tint(STONE, 0.858 + (i + j) % 3 * 0.017),
                )
                if i % 2 == 0 and j % 2 == 0:
                    x, y = f.xy((a + b) / 2, (s + t) / 2)
                    m.top([(x + u, y + v) for u, v in circle(0.098, 10)][::-1], HIGH - 0.212, 0xFAF3D9)
        for x, ys in [(23.91, (9.1, 15.77, 23.84, 31.66)), (16.15, (9.1, 21.79, 28.28, 34.57))]:
            for y in ys:
                r = 0.586 if x > 20 else 0.5
                m.volume(x - r, y - r, x + r, y + r, HIGH, WALL, BASE)
                m.box(
                    x - r - 0.024,
                    y - r - 0.024,
                    BASE,
                    x + r + 0.024,
                    y + r + 0.024,
                    BASE + 0.245,
                    0x92999B,
                )
                for z in range(1, 12):
                    t = BASE + z * 0.625
                    m.box(x - r - 0.011, y - r - 0.011, t, x + r + 0.011, y + r + 0.011, t + 0.021, JOINT)
                if x > 20 and y > 30:
                    q = m.side("E", x + r, y)
                    q.slab(-0.28, 0.28, BASE + 1.51, BASE + 1.96, 0, 0.059, 0xB7A162, ALU)
                    q.plane(-0.205, 0.205, BASE + 1.69, BASE + 1.78, 0x90372D, 0.07)
                    cycad(m, x + 0.53, y + 1.05, BASE)
        s = m.side("E", 16.24)
        blank(s, 21.68, 35, BASE + 3.42, BASE + 4.41, 10)
        for u, v in spans(21.68, 35, 2):
            strip(s, u + 0.32, v - 0.31, BASE + 4.41, HIGH - 0.10, 6)
        s = m.side("E", 12.47)
        s.doors(23.05, 27.52, BASE, 0.074, 4, 3.22)
        s.slab(28.07, 33.61, 1.54, 3.51, 0.015, 0.117, 0x382B30)
        s.plane(28.14, 33.54, 1.62, 3.41, 0x9D2630, 0.124)
        for i in range(4):
            s.plane(28.52, 33.13 - (i % 2) * 0.74, 2.84 - i * 0.24, 2.89 - i * 0.24, 0xE3C89A, 0.143)
        m.layout["clear"].append(rect(10.67, 7.12, 32.47, 35.21))
        m.layout["trees"] += [
            [[29.67, 31.11], [-21.83, -45.76]],
            [[29.02, 22.23], [29.76, 39.48]],
            [[29.32, 13.35], [30.07, 6.21]],
        ]
        f.planter(35.28, 38.5, 0.62, 3.82, 0.67, hedge=1.39)
        f.door_anchor(19.47, 0.77, BASE + 1.88)
        m.path(
            "yuejiang-east",
            [
                (36.51, 19.47),
                (30.47, 19.47),
                (27.36, 19.47),
                (19.60, 19.47),
                (10.77, 17.6),
                (-0.63, 16.63),
            ],
            2.9,
        )
        plaque(f)
    with m.section("西侧穿廊和栏杆"):
        f = m.side("W", -25.66)
        m.landing(rect(-27.04, 11.5, -15.21, 21.68), BASE, 0xBABCB7)
        f.stairs(-21.54, -11.59, 1.38, 4.27, BASE, 6)
        m.top(f.poly(-21.54, -11.59, 4.27, 7.06), 0.081, 0xACA9A4)
        for y in (11.52, 21.66):
            balustrade(m, (-30.0, y), (-27.12, y), 0.17, BASE, glass=True)
        for y, v in ((-19.0, 9.83), (23.5, 34.45)):
            balustrade(m, (-28.01, y), (-28.01, v), 0.17, 0.17, pitch=2.06, glass=True)
            m.volume(-28.134, y, -27.89, v, 0.20, 0xB3B4AF, cap=COPING)
            m.body(-28.08, y, -27.95, v, 1.18)
        m.layout["trees"] += [[[-29.57, 11.72], [-30.35, 9.55]], [[-28.37, 17.29], [-29.21, 23.36]]]
        m.layout["clear"].append(rect(-32.33, 11.22, -14.0, 21.71))
        m.path(
            "yuejiang-west",
            [(-36.79, 16.63), (-30.29, 16.63), (-27.03, 16.63), (-15.0, 16.63), (-0.63, 16.63)],
            2.55,
        )
        for y, k in ((11.50, "N"), (21.68, "S")):
            f = m.side(k, y)
            a, b = (15.21, 26.07) if y < 15 else (-26.07, -15.21)
            f.plane(a, b, BASE, 4.41, WALL, 0.006)
            joint_grid(f, a, b, BASE, 4.41, 9, 0.012)
        for x in (-24.3, -21.45, -18.5, -16):
            for y in (13.91, 19.05):
                m.top([(x + u, y + v) for u, v in circle(0.17, 10)][::-1], 4.349, 0xFFF0CA)


def court(m):
    with m.section("水院庭园 · 曲线铺装与种植池"):
        m.court(rect(-15.21, -21.68, 12.47, 21.68), BASE, 0xD6D2C9, 1.31)
        rim = []
        for i in range(100):
            t = i * pi / 50
            r = 1 + 0.135 * sin(4 * t + 0.94) + 0.062 * sin(7 * t)
            rim.append((1.38 + 7.42 * r * cos(t), -0.43 + 10.81 * r * sin(t)))
        # A fan avoids Blender using a diagonal outside a concave boundary.
        for a, b in zip(rim, rim[1:] + rim[:1]):
            m.top([(1.38, -0.43), a, b], BASE + 0.014, 0xAD6658)
            m.top(
                [a, (a[0] * 1.023, a[1] * 1.023), (b[0] * 1.023, b[1] * 1.023), b], BASE + 0.017, COPING
            )
        for x, y, rad in [(1.08, -1.23, 3.43), (4.62, 2.21, 1.83), (-2.52, 4.97, 1.54)]:
            for r, h, col in [
                (rad, 0.023, 0xF2EEE0),
                (rad - 0.18, 0.026, 0xC89C85 if rad < 2 else 0xC9BEB0),
            ]:
                m.top([(x + a, y + b) for a, b in circle(r, 44)], BASE + h, col)
        planter_ring(m, 1.08, -1.23, BASE + 0.024, 1.37)
        planter_ring(m, -5.93, -6.51, BASE + 0.022, 1.64, tree=True)
        planter_ring(m, 7.92, -9.92, BASE, 1.29)
        f = m.side("E", -14.75)
        f.planter(-3.8, 8.87, 0.18, 1.92, BASE + 0.51, BASE, hedge=0.41)
        f = m.side("S", 21.22)
        f.planter(-10.42, 3.68, 0.06, 1.72, BASE + 0.4, BASE, hedge=0.48)
        m.path("waterford", [(-0.63, 16.63), (-7.31, 10.24), (-10.12, 1.17), (-10.12, -6.36)], 2.22)
    with m.section("内院架空廊台与外楼梯"):
        m.deck(-14.99, -21.68, 12.45, -14.64, BASE + PITCH, 0.49, WALL)
        m.volume(-15.17, -21.74, 12.47, -14.29, HIGH, WALL, HIGH - 0.47, cap=0xC4C6BF)
        f = m.side("N", -21.68)
        for l, r in [(-10.96, -3.70), (-2.50, 3.67), (4.52, 12.78)]:
            for z in (BASE, BASE + PITCH):
                f.doors(l, r, z, 0.113, 6, 3.15, frame=INK)
        for x in [-13.72, -8.29, -2.38, 4.68, 10.95]:
            m.volume(x - 0.46, -16.16, x + 0.46, -15.24, HIGH, WALL, BASE)
            for h in range(1, 10):
                z = BASE + 0.76 * h
                m.box(x - 0.47, -16.17, z, x + 0.47, -15.23, z + 0.02, JOINT)
        f = m.side("N", -14.64)
        f.stairs(8.92, 11.93, 0, 7.68, BASE + PITCH, 22, BASE, color=0xB5B2AB)
        for x in (-8.94, -11.92):
            balustrade(m, (x, -14.67), (x, -6.94), BASE + PITCH + 0.089, BASE + 0.13, glass=True)
            m.body(x - 0.055, -14.62, x + 0.055, -7.02, BASE + PITCH + 0.99, BASE)
        for l, r in [(-14.92, -11.92), (-8.93, 12.37)]:
            balustrade(m, (l, -14.74), (r, -14.74), BASE + PITCH, BASE + PITCH, glass=True)
            m.body(l, -14.83, r, -14.63, BASE + PITCH + 1.02, BASE + PITCH)
        balustrade(m, (-14.86, -14.4), (12.23, -14.4), HIGH, HIGH, glass=True)
        f = m.side("E", -8.86, -10.98)
        f.slab(-3.87, 3.87, BASE, BASE + 2.96, -0.18, 0.18, WALL, STONE, solid=True)
        f.plane(-3.64, 3.64, BASE + 0.46, BASE + 2.78, 0x25391F, 0.201)
        f.inscription("南京信息工程大学", 0.29, BASE + 2.12, 0.222, 0.52, 0x7FA6B4, 0.023)
        f.inscription("沃特福德学院", 0.26, BASE + 1.48, 0.223, 0.49, GOLD, 0.035)
        f.inscription("NUIST Waterford Institute", 0.26, BASE + 0.94, 0.22, 0.171, 0xDFDECC, 0)
        f.planter(-3.73, 3.61, 0.24, 0.89, BASE + 0.46, BASE, hedge=0.26)
        f = m.side("N", -15.49)
        f.slab(-4.15, 2.01, BASE + PITCH + 0.15, HIGH - 0.52, 0.08, 0.31, 0xBBBFB8, solid=True)
        f.plane(-4.04, 1.92, BASE + PITCH + 0.22, HIGH - 0.61, 0xCCCCC5, 0.329)
        for a, b in spans(-4.02, 1.9, 2):
            f.facing(a, b, BASE + PITCH + 0.22, HIGH - 0.61, 0.341, "grille", 0xD6D9D2)
        f.inscription("南京信息工程大学", -1.03, BASE + PITCH + 2, 0.361, 0.509, 0x2E5371, 0.041)
        f.inscription("沃特福德学院", -1.03, BASE + PITCH + 1.15, 0.348, 0.56, 0xBE8736, 0.047)
        f.inscription("NUIST Waterford Institute", -1.03, BASE + PITCH + 0.64, 0.368, 0.162, 0xF1F1D7, 0)


def roof(m):
    with m.section("浅灰屋面与出屋面楼梯间"):
        # Continuous outer parapet with a second ring around the light well.
        z = TOP + 0.061
        for x, y, u, v in [
            (-26.06, -41.54, -15.13, 41.54),
            (12.31, -41.54, 26.06, 41.54),
            (-15.13, -41.54, 12.31, -21.42),
            (-15.13, 21.42, 12.31, 41.54),
        ]:
            m.roof(x, y, u, v, z, 0xBDBCB7, STONE, 0, grid=5.12)
        for x, y, u, v in [(-26.08, -41.54, 26.08, 41.54), (-15.12, -21.39, 12.46, 21.39)]:
            for l, b, r, t in [
                (x, y, u, y + 0.21),
                (x, v - 0.21, u, v),
                (x, y + 0.21, x + 0.21, v - 0.21),
                (u - 0.21, y + 0.21, u, v - 0.21),
            ]:
                m.volume(l, b, r, t, z + 0.30, 0xA8ACA9, z - 0.04, cap=0x677174)
        for x, y, u, v in [
            (-23.79, -29.84, -16.24, -26.34),
            (-2.83, 32.06, 4.1, 35.73),
            (12.78, -11.36, 17.2, 3.02),
        ]:
            m.volume(x, y, u, v, z + 2.78, COPING, z, cap=0xB7B7B1)
            m.roof(x, y, u, v, z + 2.79, 0xBDBCB9, STONE, 0.22)
            m.side("S", y).doors(x + 0.7, x + 2.35, z, 0.041, 2, 2.52)
        for y in (26.16, 27.42, 28.69):
            m.condenser(-24.22, y, z, 4)
        for y in (-28.46, 30.37):
            m.rail((-24.92, y, z + 0.145), (20.12, y, z + 0.145), 0.064, GREY)
        m.rail((20.12, -28.46, z + 0.145), (20.12, 30.37, z + 0.145), 0.064, GREY)


def yuejiang(m):
    shell(m)
    elevations(m)
    portals(m)
    court(m)
    roof(m)
