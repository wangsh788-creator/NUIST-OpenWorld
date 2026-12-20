"""风云剧场. The east-facing proscenium bears the older name 大礼堂."""

from venue import ALU, COPING, GREY, STONE, INK, spans, tint

CORN = 0xCE8C3E
LIP = 0xEDB457
DARK = 0x77502A
BASE = 2.38
CENTRE = -5.18
CLAD = 0xDBD7CD
ROOF = 0x62696D
FACE = 19.38


def auditorium(m):
    # The ridge runs toward the plaza. Pink side wing is north of the auditorium.
    y0, y1 = -19.38, 9.02
    with m.section("六跨礼堂和后台"):
        m.volume(-26.49, y0, 9.08, y1, 13.57, CLAD)
        m.volume(9.08, -18.47, FACE, 8.11, 12.36, 0xC5C4BC)
        m.volume(8.31, -23.14, 18.07, -18.47, 11.20, CLAD)
        m.volume(8.31, 8.11, 18.07, 12.65, 11.20, CLAD)
        for y, side in [(-23.14, "S"), (12.65, "N")]:
            f = m.side(side, y)
            k = 1 if side == "S" else -1
            for j in (3.26, 7.69):
                for x in (12.35, 16.6):
                    f.window(x * k - 0.39, x * k + 0.39, j, j + 1.96, 0.035, 1, frame=GREY)
            for z in (1.22, 4.01, 8.18):
                f.plane(min(8.31 * k, 18.07 * k), max(8.31 * k, 18.07 * k), z, z + 0.044, 0xAAA8A0, 0.014)
        for a, b in ((-23.14, -18.47), (8.11, 12.65)):
            f = m.side("E", 18.07)
            for lo, hi in spans(0.15, 11.17, 3):
                f.facing(a, b, lo, hi, 0.011, "stone", 0xD2CDC3)
            f.plane(a, b, 0, 1.01, 0xB3AEA5, 0.02)
            for z in (3.93, 8.19):
                f.plane(a, b, z, z + 0.047, 0xA7A298, 0.019)
            u = a if a < 0 else b - 0.24
            f.slab(u, u + 0.24, 0.09, 11.5, -0.01, 0.16, 0xC9C7BD, COPING)
            m.roof(8.31, a, 18.07, b, 11.22, 0x87867D, STONE, 0.28)
        f = m.side("S", y0)
        for i, (a, b) in enumerate(spans(-25.70, 8.12, 6)):
            # Tall stone fields interrupted by paired shadow gaps.
            f.slab(a + 0.56, b - 0.56, 0.59, 12.56, 0, 0.093, 0xC3A689)
            f.plane(a + 0.76, b - 0.76, 0.70, 12.43, 0xD6B899, 0.104)
            for j in range(1, 12):
                f.plane(a + 0.76, b - 0.76, 0.7 + j * 0.966, 0.728 + j * 0.966, 0xB79D85, 0.114)
            f.slab(a + 0.09, a + 0.32, 0.04, 12.87, 0.01, 0.287, 0xD4D1C9, COPING)
            if i in (1, 2, 5):
                f.window(a + 0.54, b - 0.53, 10.42, 12.51, 0.12, 3, frame=GREY, color=0x475D66)
            if i in (0, 4):
                f.doors(a + 0.99, b - 0.86, 0.16, 0.135, 2, frame=GREY)
                f.slab(a + 0.66, b - 0.61, 3.34, 3.5, 0.04, 1.17, COPING, ALU, solid=True)
            f.plane(a, b, 0.075, 0.58, 0x9F9A90, 0.015)
        f = m.side("W", -26.49)
        f.plane(-22.74, 19.38, 0.08, 0.98, 0xAEA89E, 0.02)
        for i, (a, b) in enumerate(spans(-8.92, 19.24, 5)):
            f.slab(a + 0.02, a + 0.35, 0.1, 13.32, 0, 0.197, 0xC7C3BD)
            f.window(a + 0.78, b - 0.43, 9.69, 11.67, 0.032, 3, frame=GREY)
            if i in (0, 2, 4):
                f.doors(a + 0.96, b - 0.6, 0.08, 0.026, 4)
                f.slab(a + 0.74, b - 0.32, 3.20, 3.43, 0.016, 1.01, COPING, ALU, solid=True)
        for x, y in [(-24.9, y0), (-14.48, y0), (7.58, y0)]:
            m.rail((x, y - 0.21, 0.24), (x, y - 0.21, 13.63), 0.095, GREY)
    with m.section("灰色双坡屋面"):
        for y in (y0, y1):
            for i, (a, b) in enumerate(spans(-26.76, 9.29, 24)):
                pts = [(a, y, 13.69), (b, y, 13.69), (b, CENTRE, 16.82), (a, CENTRE, 16.82)]
                m.finish(
                    pts if y < 0 else pts[::-1],
                    "membrane",
                    (0x8A8D89, 0x868682, 0x848581)[i % 3] if y < 0 else ROOF,
                    (i / 24, 0, (i + 1) / 24, 1),
                )
                m.face(
                    0x9D9C97,
                    (a, y, 13.714),
                    (a + 0.037, y, 13.714),
                    (a + 0.037, CENTRE, 16.86),
                    (a, CENTRE, 16.86),
                )
            m.box(-26.74, y - 0.12, 13.43, 9.3, y + 0.12, 13.75, GREY, ALU, True)
            for a, b in spans(min(y, CENTRE), max(y, CENTRE), 11):
                m.body(-26.49, a, 9.08, b, 16.82 - 3.13 * abs(CENTRE - (a + b) / 2) / 14.20, 13.56)
        m.box(-26.77, CENTRE - 0.189, 16.767, 9.33, CENTRE + 0.189, 16.92, GREY, ALU)
        for x in (-26.55, 9.11):
            m.face(
                COPING, (x, y0, 13.55), (x, y1, 13.55), (x, y1, 13.69), (x, CENTRE, 16.82), (x, y0, 13.69)
            )
        m.roof(9.15, -18.47, FACE, 8.11, 12.46, 0x858684, 0xBDAD8A, 0.34)
        m.volume(9.15, -13.46, 12.97, 3.35, 13.74, 0x979998, 12.46, cap=0x74797C)


def shades(f):
    m = f.m
    with m.section("悬挑金属盒"):
        f.slab(-13.31, 13.31, 5.57, 12.69, -0.06, 2.13, DARK, 0xB78F4C, solid=True)
        f.plane(-11.95, 11.95, 6.948, 11.23, 0x242E37, 2.145)
        # The corner reveals splay outwards. The painted joints are distinct
        # from the 28 white folded blades and continue around the returns.
        for y, h in [(5.58, 7.02), (11.16, 12.75)]:
            for i, (a, b) in enumerate(spans(-13.36, 13.36, 32)):
                for j, (s, t) in enumerate(spans(y, h, 2)):
                    color = tint(CORN, 0.96 + ((i * 5 + 3 * j) % 7) * 0.014)
                    f.facing(
                        a + 0.018,
                        b - 0.018,
                        s + 0.019,
                        t - 0.018,
                        3.13,
                        "stone",
                        tint(color, 1.06),
                        (0.13, 0.14, 0.81, 0.83),
                    )
            f.slab(-13.36, 13.36, y - 0.026, h + 0.01, 2.10, 3.098, 0x956431, LIP)
            for i, (a, b) in enumerate(spans(-13.36, 13.36, 32)):
                m.top(f.poly(a + 0.011, b - 0.011, 0.15, 3.09), y - 0.039, 0xAD742A)
        for s in (-1, 1):
            l, r = sorted((s * 11.98, s * 13.36))
            f.slab(l, r, 7, 11.19, 2.11, 3.098, 0x774A22, 0xC8913E)
            for a, b in spans(l, r, 2):
                for i, (u, v) in enumerate(spans(7, 11.18, 5)):
                    f.plane(
                        a + 0.012, b - 0.012, u + 0.014, v - 0.015, tint(CORN, 1 + 0.024 * (i % 2)), 3.131
                    )
            # Folded return joints, visible from along the road.
            for a, b in spans(0, 3.09, 4):
                for u, v in spans(5.58, 12.75, 9):
                    x = 13.379 * s
                    m.face(
                        0xC58A38,
                        f.p(x, u + 0.016, a + 0.015),
                        f.p(x, v - 0.016, a + 0.015),
                        f.p(x, v - 0.016, b - 0.015),
                        f.p(x, u + 0.016, b - 0.015),
                    )
            for x in (-11.955, 11.955):
                if x * s < 0:
                    continue
                m.face(
                    0xCC9142,
                    f.p(x, 6.96, 2.15),
                    f.p(x, 11.22, 2.15),
                    f.p(x, 11.17, 3.127),
                    f.p(x, 7, 3.127),
                )
        f.inscription("大礼堂", 0, 11.974, 3.15, 1.018, 0xF6D894, 0.085)
        for u in (-12.13, 12.13):
            f.slab(u - 0.09, u + 0.09, 5.16, 5.59, 1.49, 1.65, GREY)
            f.slab(u - 0.14, u + 0.14, 5.02, 5.28, 1.51, 1.84, COPING)
            f.plane(u - 0.096, u + 0.096, 5.05, 5.21, INK, 1.854)
    with m.section("通长窗带和二十八片遮阳板"):
        for j, (a, b) in enumerate(spans(-11.92, 11.92, 29)):
            cuts = [0, 0.226, 0.767, 1]
            for s, t in zip(cuts, cuts[1:]):
                f.facing(
                    a,
                    b,
                    7.06 + s * 4.04,
                    7.06 + t * 4.04,
                    2.184,
                    "mirror",
                    0xADC8EE if 11 <= j <= 17 else 0x7593B4,
                    (j / 29, s, (j + 1) / 29, t),
                    lit=True,
                )
        f.lattice(-11.92, 11.92, 7.05, 11.1, 2.194, 29, (7.972, 10.156), frame=0x293238, line=0.082)
        for j in range(1, 29):
            x = -11.92 + 23.84 * j / 29
            # A folded blade is deeper in the middle than at the fixings.
            for z, d, t, e in [(6.99, 2.63, 8.38, 3.174), (8.38, 3.174, 11.15, 2.88)]:
                for a in (-0.082, 0.082):
                    m.face(
                        0xA4ACAD,
                        f.p(x + a, z, 2.25),
                        f.p(x + a, z, d),
                        f.p(x + a, t, e),
                        f.p(x + a, t, 2.25),
                    )
                m.face(
                    0xF7F5EA,
                    f.p(x - 0.089, z, d),
                    f.p(x + 0.089, z, d),
                    f.p(x + 0.089, t, e),
                    f.p(x - 0.089, t, e),
                )
                m.face(
                    0xD9DEDD,
                    f.p(x - 0.10, z, d - 0.08),
                    f.p(x - 0.10, z, d),
                    f.p(x - 0.10, t, e),
                    f.p(x - 0.10, t, e - 0.08),
                )


def entrance(m):
    f = m.side("E", FACE, CENTRE)
    with m.section("五组落地门和黑石门柱"):
        m.landing(f.poly(-13.27, 13.27, -0.007, 2.42), BASE, 0xA6A39F)
        for a, b in spans(-12.73, 12.73, 5):
            f.doors(a + 0.354, b - 0.354, BASE, 0.068, 4, 3.09, frame=0x494F4C)
        for i in range(6):
            u = -12.73 + i * 5.092
            f.slab(u - 0.361, u + 0.361, BASE, 5.64, 0.01, 0.97, 0x383734, solid=True)
            f.plane(u - 0.24, u + 0.24, BASE + 1.73, BASE + 1.985, 0xBABBB4, 0.981)
            f.plane(u - 0.21, u + 0.21, BASE + 1.753, BASE + 1.91, 0x858783, 0.993)
        f.door_anchor(0, 0.31, BASE + 1.85)
        f.stairs(-9.20, 9.2, 2.42, 7.014, BASE, 13, color=0xABA59C)
        for x in (-9.43, 9.43):
            f.rake(x - 0.215, x + 0.215, 2.42, 7.012, 3.34, 0.867)
            f.slab(x - 0.215, x + 0.215, BASE, 3.34, 1.54, 2.42, CLAD, COPING, solid=True)
        for sign in (-1, 1):
            a, b = sorted((9.63 * sign, 16.81 * sign))
            f.planter(a, b, 2.04, 6.74, 0.42, hedge=0.243, flowers=sign > 0)
            # A broad cheek on the outer side of each landing slopes sideways.
            cheek = m.side("N" if sign == 1 else "S", CENTRE, FACE + 1.94)
            cheek.rake(-0.183, 0.183, 9.61, 16.86, 3.34, 0.793)
            # Blue and white freestanding characters among low azaleas.
            label = "风云剧场" if sign > 0 else "大学生活动中心"
            size = 0.745 if sign > 0 else 0.516
            stretch = 1.0 if sign > 0 else 0.923
            f.inscription(label, (a + b) / 2, 1.134, 5.51, size, 0x4598D4, 0.197, stretch=stretch)
            f.inscription(label, (a + b) / 2, 1.134, 5.721, size, 0xE5F4F6, 0, stretch=stretch)
            spacing = size * stretch * (1.24 if sign > 0 else 1.63)
            for i in range(len(label)):
                x = (i - (len(label) - 1) * 0.5) * spacing
                f.slab((a + b) / 2 + x - 0.022, (a + b) / 2 + x + 0.022, 0.39, 0.90, 5.58, 5.7, GREY)
        for l, r, d in [(-17.97, -9.655, 6.79), (9.655, 17.82, 7.29)]:
            m.top(f.poly(l, r, -1.31, d), 0.082, 0xB8B3AC)
        m.top(f.poly(-9.655, 9.655, 7.014, 7.38), 0.077, 0xCBC7BE)
        m.layout["clear"].append(f.poly(-17.97, 17.82, -1.34, 7.31))
        # Keep the existing light out of the running line in front of the stair.
        m.layout["lamps"].append([[27.03, -12.79], [24.37, -22.96]])
        m.path(
            "theatre-steps",
            [(32.42, CENTRE), (26.79, CENTRE), (21.89, CENTRE), (20.65, CENTRE)],
            2.8,
            "steps",
        )
    shades(f)


def annex(m):
    pink, red = 0xD6B5AB, 0xA7827B
    with m.section("北侧副厅和石材凹口"):
        m.volume(-26.49, 9.02, 8.30, 23.74, 10.82, pink, cap=0xA79F98)
        m.volume(8.30, 12.65, 10.09, 23.74, 10.82, pink, cap=0xA79F98)
        f = m.side("E", 10.09, 18.22)
        f.slab(-5.57, 5.52, 9.92, 11.34, -0.21, 1.10, pink, 0xE9CCC1, solid=True)
        for sign in (-1, 1):
            l, r = sorted([4.75 * sign, 5.51 * sign])
            f.slab(l, r, 0.049, 10.0, -0.12, 1.1, pink, solid=True)
            for z in range(1, 10):
                f.plane(l, r, z, z + 0.024, red, 1.106)
        f.doors(-4.67, 4.66, BASE, 0.065, 8, 3.08, frame=INK)
        for k, (a, b) in enumerate(spans(-4.72, 4.72, 8)):
            for j, (s, t) in enumerate(spans(5.51, 9.95, 4)):
                f.facing(
                    a,
                    b,
                    s,
                    t,
                    0.068,
                    "mirror",
                    0xA5B6C4,
                    (k / 8, j / 4, (k + 1) / 8, (j + 1) / 4),
                    lit=True,
                )
        f.lattice(-4.72, 4.72, 5.52, 9.96, 0.079, 8, [6.62, 7.73, 8.84], frame=INK, line=0.099)
        for a, b in spans(-5.53, 5.52, 11):
            f.plane(a + 0.011, b - 0.011, 10.04, 11.30, tint(pink, 1.05), 1.11)
        for x in (-4.58, 4.58):
            f.slab(x - 0.138, x + 0.138, BASE, 5.71, 0.107, 0.79, 0x4F4140)
        f.slab(-4.79, 4.79, 5.48, 5.73, 0.03, 1.09, red, pink, solid=True)
        f = m.side("N", 23.74)
        for i, (a, b) in enumerate(spans(-10.09, 26.49, 10)):
            f.plane(a, b, 0.07, 1.03, 0xA79D95, 0.01)
            if i in (0, 1, 4, 7, 9):
                continue
            for z in (2.24, 6.61):
                f.window(a + 0.54, b - 0.51, z, z + 2.63, 0.039, 3, frame=0x4D5455, color=0x485960)
            if i == 5:
                f.slab(b - 0.54, b - 0.41, 0.11, 10.77, 0.02, 0.21, 0xE0C1B7)
        for z in (4.93, 5.27, 9.53, 9.95, 10.73):
            f.plane(-10.09, 26.49, z, z + 0.048, red, 0.014)
        f = m.side("W", -26.49)
        for a, b in spans(-23.23, -9.18, 4):
            for z in (2.31, 6.55):
                f.window(a + 0.64, b - 0.73, z, z + 2.65, 0.03, 3, frame=GREY)
        m.roof(-26.49, 9.04, 10.09, 23.74, 10.85, 0xA7A19C, pink, 0.45)
        for x in (-23.8, -9.3):
            for y in (18.07, 19.72):
                m.condenser(x, y, 10.85, 3)
            m.box(x + 1.01, 14.26, 10.85, x + 2.27, 17.92, 11.44, 0x826858, 0xB08064)
            m.box(x + 1.01, 13.31, 10.85, x + 6.17, 14.26, 11.44, 0x916756, 0xB78263)
            m.box(x + 5.14, 9.22, 10.85, x + 6.17, 13.31, 11.44, 0x926758, 0xB48262)
            m.condenser(x + 6.43, 10.89, 10.85, 3)
        for x, y in [(8.65, 20.79), (8.97, 21.11)]:
            m.rail((-24, y, 11.02), (x, y, 11.02), 0.089, GREY)
            m.rail((x, y, 11.02), (x, 14.5, 11.02), 0.089, GREY)
    with m.section("北入口两段台阶"):
        f = m.side("E", 10.09, 18.22)
        m.landing(f.poly(-5.57, 5.53, -0.01, 4.19), BASE, 0x8B8787)
        f.stairs(-5.28, 5.19, 4.19, 8.08, BASE, 10, base=0.59, color=0xA09FA0)
        for x in (-5.43, 5.35):
            f.rake(x - 0.146, x + 0.146, 4.19, 8.08, 3.24, 1.34, color=pink)
            f.slab(x - 0.146, x + 0.146, BASE, 3.24, 0.094, 4.19, pink, STONE, solid=True)
        f.slab(-5.57, -5.09, 0.09, BASE, 1.14, 4.17, CLAD)
        m.landing(f.poly(-5.57, 6.39, 8.08, 16.67), 0.59, 0xCBC6BC)
        for a, b in spans(-5.55, 6.37, 2):
            for s, t in spans(8.1, 16.67, 2):
                m.finish([(*p, 0.597) for p in f.poly(a, b, s, t)], "steps", 0xDBCFC1)
        f.slab(5.18, 5.95, 0.59, 3.51, 8.37, 8.84, 0x2E5296, ALU, solid=True)
        f.plane(5.24, 5.94, 1.17, 3.42, 0xEFEDE3, 8.852)
        f.inscription("学生活动中心", 5.61, 2.22, 8.867, 0.228, 0x34547E, 0)
        f.plane(5.49, 5.73, 3.102, 3.29, 0x3E70AA, 8.87)
        f.stairs(-5.57, 6.39, 16.67, 17.74, 0.59, 3, color=0xBDB9AF)
        m.layout["clear"].append(f.poly(-5.58, 6.39, -0.4, 18.07))
        m.path(
            "theatre-north",
            [(33.4, 18.22), (27.95, 18.22), (18.48, 18.22), (14.13, 18.22), (11.56, 18.22)],
            2.45,
            "steps",
        )


def theatre(m):
    auditorium(m)
    entrance(m)
    annex(m)
