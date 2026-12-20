"""大学生活动中心. West lobby, exercise court, north hall, south classrooms."""

from math import cos, sin
from random import Random

from mesh import circle, rect
from venue import ALU, COPING, GREY, INK, STONE, spans, scrub, leaf

TILE, JOINT = 0xDDDBD3, 0xAAA69B
OCHRE, SUN = 0xBF841D, 0xE8B548
DARK = 0x52545A
BASE = 0.338


def teaching(f, l, r, n, levels=3, *, base=0, floor=3.945, outer=True):
    """Paired sliding sashes, darker opening lights and a projecting tile pilaster."""
    m = f.m
    for i, (a, b) in enumerate(spans(l, r, n)):
        left, right = a + 0.53, b - 0.53
        # The off-white tiled pilasters continue through the brown plinth.
        f.slab(a + 0.018, a + 0.31, base + 0.15, base + levels * floor, -0.01, 0.20, TILE)
        f.facing(
            a + 0.018,
            a + 0.31,
            base + 0.151,
            base + levels * floor,
            0.207,
            "tiles",
            TILE,
            (0.02, 0, 0.092, 1),
        )
        f.plane(a + 0.31, b, base + 0.06, base + 0.50, 0x9A9589, 0.011)
        for j in range(levels):
            z = base + floor * j
            low, top = z + 0.92, z + floor - 0.64
            f.facing(a + 0.314, b, z + 0.114, z + floor - 0.014, 0.009, "tiles", 0xEBE8DD)
            color = (0x526975, 0x637982, 0x536671, 0x728797)[(i * 7 + j * 3) % 4]
            f.window(
                left,
                right,
                low,
                top,
                0.037,
                6 if b - a > 5.3 else 4,
                splits=(0.29,),
                frame=0xD3D5CE,
                color=color,
            )
            f.slab(left - 0.104, right + 0.104, low - 0.097, low + 0.01, 0.02, 0.22, JOINT, COPING)
            f.slab(left - 0.10, right + 0.10, top, top + 0.114, 0.02, 0.155, JOINT, TILE)
            f.facing(
                left - 0.086, right + 0.086, low - 0.098, low, 0.229, "tiles", TILE, (0, 0.11, 1, 0.145)
            )
            if outer and (i * 4 + j) % 7 == 2:
                f.slab(left + 0.08, left + 1.04, z + 0.21, z + 0.844, 0.012, 0.48, 0xC0BFBA, 0xF5F3E6)
                f.plane(left + 0.15, left + 0.75, z + 0.25, z + 0.79, 0x818887, 0.492)
                for k in range(6):
                    y = z + 0.28 + k * 0.085
                    f.plane(left + 0.15, left + 0.75, y, y + 0.022, ALU, 0.50)
        if i and i % 3 == 0:
            m.rail(
                f.p(a + 0.37, base + 0.17, 0.185),
                f.p(a + 0.37, base + levels * floor, 0.185),
                0.067,
                0xA7AAA6,
            )


def wings(m):
    with m.section("北厅和后勤用房"):
        m.volume(-12.72, -1.94, 27.83, 22.87, 13.08, TILE)
        m.volume(-12.72, 22.87, 26, 29.83, 9.08, TILE)
        m.volume(-20.94, 10.89, -12.72, 29.83, 8.98, TILE)
        m.volume(-20.94, -1.94, -12.72, 10.89, 8.98, TILE)
        m.volume(-20.94, -10.93, -8.15, -1.94, 8.98, TILE, 4.66)
        m.volume(-20.94, -5.67, -8.15, -1.94, 4.66, 0xBCB9AE)
        m.volume(-20.94, -10.93, -8.15, -9.09, 4.66, 0xC8C6BA)
        for f, l, r in [(m.side("N", 29.83), -26, 20.94), (m.side("W", -20.94), -29.83, -11.01)]:
            teaching(f, l, r, round((r - l) / 5.75), 2, floor=4.35)
        f = m.side("E", 27.83)
        for a, b in spans(-1.94, 22.87, 5):
            f.slab(a + 0.06, a + 0.50, 0.16, 12.87, 0, 0.23, 0xD3CFC5)
            f.window(a + 0.81, b - 0.39, 9.33, 11.93, 0.03, 3, color=0x617889)
        f.plane(-1.94, 22.84, 0.1, 0.84, 0x96938B, 0.015)
        f.doors(4.22, 7.63, 0.09, 0.02, 4, frame=GREY)
        teaching(m.side("E", 26), 22.87, 29.83, 1, 2, floor=4.34)

    with m.section("北厅屋架与分缝"):
        m.roof(-12.87, -2.08, -0.98, 23, 13.25, 0x69696A, 0x9A9B98, 0.28)
        m.roof(-12.7, 23, 26, 29.83, 9.15, 0x646668, STONE, 0.39)
        # Very shallow double pitch above the hall. Thin alternating seams catch raking light.
        for j, (a, b) in enumerate(spans(-1.08, 27.95, 48)):
            for eave in (-2.08, 23):
                h = 13.28
                pts = [(a, eave, h), (b, eave, h), (b, 10.465, h + 0.96), (a, 10.465, h + 0.96)]
                m.finish(
                    pts if eave < 0 else pts[::-1],
                    "membrane",
                    (0x5E6063, 0x66646A, 0x595C60)[j % 3],
                    (j / 48, 0, (j + 1) / 48, 1),
                )
                m.face(
                    0x999B9D,
                    (a, eave, h + 0.02),
                    (a + 0.036, eave, h + 0.02),
                    (a + 0.036, 10.465, h + 0.98),
                    (a, 10.465, h + 0.98),
                )
        for x in (-1.08, 27.95):
            m.face(
                0xBFBFB8,
                (x, -2.08, 13.08),
                (x, 23, 13.08),
                (x, 23, 13.28),
                (x, 10.465, 14.24),
                (x, -2.08, 13.28),
            )
        for y, t in ((-2.08, -1.94), (22.87, 23)):
            m.box(-1.08, y, 13.02, 27.95, t, 13.33, ALU)
        m.box(-1.08, 10.28, 14.19, 27.95, 10.65, 14.31, 0x9DA0A0)
        for y, t in spans(-1.94, 22.87, 14):
            m.body(-1.08, y, 27.95, t, 14.28 - 0.96 * abs((y + t) / 2 - 10.465) / 12.405, 13.07)
        for y in (25.25, 27.07):
            m.condenser(7.34, y, 9.16, 8, pitch=1.0)
            m.rail((6.61, y - 0.27, 9.36), (19.28, y - 0.27, 9.36), 0.087, ALU)
        for x in (-12.18, 2.52):
            m.box(x, 23.42, 9.14, x + 1.67, 26.87, 10.05, 0xA25D42, 0xBE836B)
        m.roof(-20.94, -10.94, -13, 29.83, 9.08, 0x717878, 0xE2DED4, 0.18)
        m.roof(-13, -10.94, -8.15, -2.11, 9.08, 0x717878, 0xE2DED4, 0.18)
        for y in (-6.22, 0.12, 6.52, 13, 19.47, 24.58, 29.36):
            for x in (-20.48, -13.36):
                m.box(x - 0.075, y - 0.065, 9.09, x + 0.075, y + 0.065, 10.4, OCHRE)
            m.box(-20.59, y - 0.084, 10.32, -13.28, y + 0.084, 10.47, SUN)
        for x in (-20.48, -13.36):
            m.box(x - 0.076, -6.32, 10.26, x + 0.076, 29.46, 10.4, OCHRE)

    with m.section("教学南翼和东翼"):
        m.volume(-32, -29.85, -7.05, -10.93, 12.04, TILE)
        m.volume(-7.05, -29.85, 31.97, -17.1, 11.84, TILE)
        m.volume(22.13, -17.1, 31.97, -1.94, 8.66, TILE)
        m.roof(-32, -29.85, -7.05, -10.93, 12.08, DARK, 0xC9C9C4, 0.46, grid=5.8)
        m.roof(-7.05, -29.85, 31.97, -17.1, 11.92, DARK, 0xC9C9C4, 0.46, grid=5.8)
        m.roof(22.13, -17.1, 31.97, -1.94, 8.72, 0x838280, TILE, 0.42)
        teaching(m.side("S", -29.85), -32, 31.97, 11)
        teaching(m.side("W", -32), 10.93, 29.85, 3)
        teaching(m.side("E", 31.97), -29.85, -17.1, 2)
        teaching(m.side("E", 31.97), -17.1, -1.94, 3, 2, floor=4.16)
        teaching(m.side("N", -10.93), 20.96, 32, 2, outer=False)
        teaching(m.side("N", -17.1), -22.13, 7.05, 5, outer=False)
        teaching(m.side("W", 22.13), 1.94, 17.1, 3, 2, floor=4.22, outer=False)
        teaching(m.side("E", -7.05), -17.1, -10.93, 1, outer=False)
        teaching(m.side("E", -8.15), -10.93, -1.94, 2, 1, base=4.67, floor=4.13, outer=False)
        for x in (-25.22, -14.91, -3.67, 2.45, 9.86, 16.67, 24.1):
            m.condenser(x, -29.24, 12.09 if x < -7 else 11.93, 1)


def courtyard(m):
    with m.section("拼色活动内院"):
        m.court(rect(-8.15, -17.1, 22.13, -1.94), BASE, 0xC1BEC0, 2.03)
        # Polygons follow the staggered boundaries in the aerial, including
        # the small green inset and the narrower yellow square.
        panels = [
            (0, 0, 0.143, 0.235, 0x70345D),
            (0.143, 0, 0.477, 0.43, 0x099380),
            (0.16, 0.057, 0.312, 0.433, 0x046562),
            (0.477, 0, 0.627, 0.307, 0xF7CB44),
            (0.627, 0, 1, 0.546, 0x14ABDE),
            (0.477, 0.307, 0.713, 0.546, 0x3A7ADD),
            (0, 0.235, 0.143, 1, 0x194EA0),
            (0.143, 0.43, 0.202, 1, 0x194EA0),
            (0.202, 0.43, 0.427, 1, 0xAC3443),
            (0.332, 0.43, 0.427, 0.62, 0xEB5665),
            (0.427, 0.43, 0.477, 0.548, 0x397AD8),
            (0.427, 0.546, 0.713, 1, 0x19499B),
            (0.713, 0.546, 1, 1, 0xE4A532),
        ]
        for i, (x, y, u, v, tone) in enumerate(panels):
            corners = rect(-7.92 + 29.67 * x, -3.32 - 12.99 * v, -7.92 + 29.67 * u, -3.32 - 12.99 * y)
            m.finish([(*p, BASE + 0.014 + 0.0008 * i) for p in corners], "mineral", tone)
        # Low courtyard clerestory plus recessed practice hall doors.
        f = m.side("S", -1.94)
        f.plane(-8.15, 22.1, BASE, 1.03, 0x737475, 0.017)
        for a, b in spans(-8.14, 22.12, 6):
            f.slab(a, a + 0.28, BASE, 12.98, 0, 0.19, 0xD2D0CC)
            f.window(a + 0.61, b - 0.32, 8.13, 10.18, 0.035, 3, color=0x6C828F)
            if a < 0 or a > 16:
                f.doors(a + 0.57, b - 0.29, BASE, 0.028)
            else:
                f.window(a + 0.61, b - 0.32, 1.04, 3.57, 0.035, 4, splits=(0.25,), light=False)
            for z in (4.54, 8.94, 12.16):
                f.plane(a + 0.28, b, z, z + 0.085, JOINT, 0.06)
        for x in (-7.82, -0.24, 7.34, 14.92, 21.74):
            m.pillar(x, -2.63, BASE, 4.35, 0.109, ALU, 8)
        with m.section("北厅廊顶玻璃", "glass"):
            m.top(rect(-8.15, -3.22, 22.13, -1.94), 4.36, 0x84A1A5)
        m.box(-8.15, -3.29, 4.23, 22.13, -3.18, 4.41, ALU)
        m.body(-8.15, -3.29, 22.13, -1.94, 4.41, 4.23)
        for x in range(-8, 23, 2):
            m.box(x, -3.22, 4.27, x + 0.064, -1.94, 4.40, ALU)
        m.landing(rect(-20.94, -9.09, -8.15, -5.67), BASE, 0xC6BFB2)
        passage = m.side("S", -5.67)
        passage.plane(-20.94, -8.15, BASE, 1.1, 0x837C68, 0.024)
        for x in (-19.2, -15.5, -11.8):
            m.box(x, -8.1, 4.57, x + 1.33, -7.99, 4.664, 0xFFF0BB)
            passage.plane(x, x + 1.16, 1.43, 2.55, 0xF7F2E2, 0.03)
            for i, color in enumerate((0xCB5B43, 0xC59034, 0x4D8097)):
                passage.plane(x + 0.09 + 0.33 * i, x + 0.36 + 0.33 * i, 1.6, 2.33 - 0.12 * i, color, 0.04)


def split_stair(m):
    # The visible return stair is on the visitor's left, behind the glass.
    with m.section("门内转角梯"):
        f = m.side("S", 0)
        f.stairs(-26.61, -24.94, -8.35, -4.5, 2.44, 13, BASE)
        m.landing(rect(-26.61, 8.35, -22.68, 10.88), 2.44)
        m.side("N", 0).stairs(22.68, 24.55, 4.50, 8.35, 4.54, 13, 2.44)
        m.deck(-24.55, 0.06, -20.94, 4.50, 4.54, 0.35, 0xBAB5AB)
        m.body(-24.91, 4.48, -24.56, 8.33, 5.48, BASE)
        for x, a, b in [
            (-26.65, BASE, 2.44),
            (-24.91, BASE, 2.44),
            (-24.58, 4.54, 2.44),
            (-22.66, 4.54, 2.44),
        ]:
            m.rail((x, 4.5, a + 0.99), (x, 8.35, b + 0.99), 0.038, GREY)
            for j in range(8):
                y = 4.5 + 3.85 * j / 7
                z = a + (b - a) * j / 7
                m.rail((x, y, z - 0.08), (x, y, z + 1.01), 0.025, ALU)
        for x, y, u, v in [
            (-26.67, 8.35, -26.6, 10.86),
            (-26.59, 10.74, -22.68, 10.87),
            (-22.68, 8.33, -22.57, 10.86),
        ]:
            m.volume(x, y, u, v, 3.42, COPING, 2.44, cap=ALU)
        for x, y, u, v in [(-24.64, 0.06, -24.55, 4.50), (-24.55, 0.06, -20.94, 0.15)]:
            m.volume(x, y, u, v, 5.57, ALU, 4.54, cap=GREY)
        m.box(-26.74, 8.33, 2.13, -26.55, 10.9, 2.65, STONE)
        m.body(-22.68, 4.5, -22.56, 8.33, 5.49, BASE)
        m.body(-26.73, 4.5, -26.62, 8.34, 3.42, BASE)


def lobby(m):
    f = m.side("W", -28.46)
    with m.section("内廊与入口平台"):
        m.landing(rect(-30.06, -10.93, -20.94, 10.89), BASE, 0xD4D1C9)
        for x in range(-30, -20):
            m.top(rect(x, -10.9, x + 0.019, 10.86), BASE + 0.005, 0xADA89F)
        for y in range(-10, 11):
            m.top(rect(-30, y, -20.97, y + 0.019), BASE + 0.006, 0xB5B2AA)
        for u in (-0.36, 7.88):
            m.pillar(-23.91, -u, BASE, 8.98, 0.24, 0xF1EDE0)
            m.pillar(-23.91, -u, BASE, BASE + 0.32, 0.254, 0x888787)
        for u in (-10.84, -4.14, 1.06, 8.05, 10.82):
            m.box(-28.44, -u - 0.077, 8.35, -20.94, -u + 0.077, 8.60, COPING, ALU, True)
        back = m.side("W", -20.94)
        for a, b in [(-10.87, 1.94), (1.94, 5.67), (9.09, 10.93)]:
            back.plane(a, b, 0.338, 1.14, 0x7A7266, 0.013)
        back.window(-9.48, -5.6, 5.86, 7.18, 0.038, 4, color=0x4D687C)
        back.doors(-2.07, 1.73, BASE, 0.013)
        back.doors(2.36, 5.24, BASE, 0.013, 2)
        back.window(-4.5, 4.26, 5.25, 7.66, 0.036, 7, color=0x687E89)
        m.volume(-28.46, 10.89, -20.94, 11.1, 8.97, TILE)
        f.stairs(0.55, 7.67, 1.6, 2.50, BASE, 2)
        f.planter(-11.29, 0.51, 0.26, 2.34, 0.59, hedge=0.46)
        f.planter(7.73, 10.93, 0.26, 2.34, 0.59, hedge=0.51)
        # The convex blue and white monolith is framed between the two middle uprights.
        f.slab(-1.30, -0.52, 0.58, 3.22, 0.67, 1.11, 0x1C427B, 0x476998, solid=True)
        f.plane(-1.26, -0.606, 0.86, 3.18, 0xF0F1EC, 1.12)
        f.inscription("共青团南京信息工程大学委员会竖", -0.932, 1.974, 1.134, 0.124, 0x1A396E, 0)
        m.face(0x345BA2, *[f.p(-0.932 + u, 3.004 + v, 1.14) for u, v in circle(0.108, 16)])
        m.face(0xE8EAE8, *[f.p(-0.932 + u, 3.004 + v, 1.144) for u, v in circle(0.061, 16)])
        m.face(0x234D98, f.p(-1.264, 0.86, 1.128), f.p(-0.602, 0.86, 1.128), f.p(-0.602, 1.235, 1.128))
        m.top(rect(-35.38, -10.81, -29.88, 11.47), 0.073, 0xC5BFB2)
        for a, b in spans(-10.8, 11.47, 4):
            m.finish([(*pt, 0.079) for pt in rect(-35.38, a, -30.10, b)], "steps", 0xDECEC0)
        m.layout["clear"].append(rect(-35.38, -10.8, -20.94, 11.2))

    with m.section("门厅通透玻璃", "glass"):
        f.plane(-10.89, 10.93, 4.1, 8.91, 0x84AAB8, 0)
        f.plane(-10.89, 0.59, BASE, 4.11, 0x70A0AD, 0)
        f.plane(7.62, 10.93, BASE, 4.11, 0x70A0AD, 0)
        m.side("N", 10.83).plane(21.1, 28.42, 3.4, 8.93, 0x8AACC2, 0.0)
    with m.section("通高玻璃与团委门斗"):
        f.wall(-10.89, 2.96, 0, 8.96, -0.056, 0.074)
        f.wall(5.26, 10.93, 0, 8.96, -0.056, 0.074)
        f.wall(2.96, 5.26, 3.03, 8.96, -0.056, 0.074)
        f.door_anchor(4.11, 0.22)
        for i in range(18):
            x = -10.89 + 21.82 * i / 17
            f.slab(x - 0.017, x + 0.017, 4.31 if 0.45 < x < 7.73 else BASE, 8.99, 0.0, 0.042, 0x8E9D9F)
        f.slab(-10.88, 10.92, 3.81, 4.77, -0.15, 0.16, 0xC0C5C6, COPING)
        for x in range(-10, 11):
            f.plane(x, x + 0.021, 3.83, 4.76, GREY, 0.171)
        f.slab(-10.88, 10.92, 8.35, 9.02, -0.14, 0.15, ALU, COPING)
        for a, b in [(0.59, 2.96), (5.26, 7.62)]:
            f.doors(a, b, BASE, 0.114, 2, clear=True)
        # Two open leaves leave a genuine route to the multicolour court.
        for a in (2.96, 5.26):
            with m.section("门厅通透玻璃", "glass"):
                m.face(
                    0x77AAB7, f.p(a, BASE, 0), f.p(a, BASE, -1.04), f.p(a, 3.02, -1.04), f.p(a, 3.02, 0)
                )
            f.slab(a - 0.038, a + 0.038, BASE, 3.05, -1.05, -1, ALU)
            f.slab(a - 0.036, a + 0.036, BASE, 3.08, -0.01, 0.12, ALU)
            f.wall(a - 0.035, a + 0.035, BASE, 3.05, -1.05, 0.04)
            f.slab(a - 0.033, a + 0.033, 2.975, 3.045, -1.04, 0.0, ALU)
        f.slab(0.57, 7.66, 3.058, 3.882, 0.015, 0.23, 0xD1D5D2, COPING)
        f.inscription("共青团南京信息工程大学委员会", 4.11, 3.47, 0.24, 0.221, 0xAC3431, 0)
        f.awning(0.33, 7.93, 4.76, 0.136, 2.29, 5)
        for u in (-6.77, 0.34, 7.88):
            f.slab(u - 0.141, u + 0.141, BASE, 9.96, 0.19, 0.51, OCHRE, SUN, solid=True)
            f.plane(u - 0.14, u - 0.089, BASE, 9.05, SUN, 0.52)
        f.slab(7.26, 7.76, 2.85, 3.16, 0.122, 0.186, 0xAE9570, ALU)
        for j in range(3):
            f.plane(7.285, 7.724, 2.91 + 0.081 * j, 2.937 + 0.081 * j, 0x424135, 0.193)
        for u in (-10.88, 10.91):
            f.slab(u - 0.19, u + 0.19, 0.012, 9.76, -0.13, 0.42, TILE, solid=True)

    with m.section("正门金属格栅檐"):
        for j in range(15):
            u = -11.31 + j * 1.584
            f.slab(u - 0.047, u + 0.047, 9.69, 9.85, -0.4, 3.77, OCHRE, SUN)
            f.slab(u - 0.044, u + 0.044, 7.56, 9.84, 0.28, 0.47, OCHRE, SUN)
        for j in range(8):
            d = 0.52 + j * 0.462
            f.slab(-11.32, 10.96, 9.742, 9.81, d, d + 0.066, OCHRE, SUN)
        for j in range(7):
            z = 7.57 + j * 0.352
            f.slab(-11.33, 10.97, z, z + 0.058, 0.416, 0.514, OCHRE, SUN)
        f.slab(-11.33, 10.97, 7.49, 7.61, 0.17, 0.53, OCHRE, SUN)
        f.wall(-11.33, 10.97, 7.47, 9.85, 0.22, 0.53)
        f.wall(-11.33, 10.97, 9.68, 9.85, 0.53, 3.78)
        f.inscription("大学生活动中心", -0.12, 8.643, 0.536, 1.050, 0xFFF1C8, 0.132, stretch=1.04)
        # Lattice turns the north corner into a shallow return.
        for j in range(6):
            y = 10.917
            m.box(-28.98, y, 7.59 + j * 0.35, -20.92, y + 0.07, 7.66 + j * 0.35, OCHRE, SUN)
        for x in (-28.79, -26.61, -24.51, -22.41, -21.01):
            m.box(x, 10.84, 7.52, x + 0.088, 11, 9.82, OCHRE)
        m.box(-31.23, -10.99, 9.43, -30.7, -10.84, 11.84, STONE)
    with m.section("采光厅五列九跨"):
        # Five by nine glass pyramids with crossed steel webs.
        for x, u in spans(-28.46, -20.94, 5):
            for y, v in spans(-10.93, 5.71, 9):
                poly = rect(x, y, u, v)
                for k, b in enumerate(poly):
                    m.face(
                        (0x748D9A, 0x9AAFB3, 0x627987, 0x8A9FA9)[k],
                        (*poly[k - 1], 9.03),
                        (*b, 9.03),
                        ((x + u) / 2, (v + y) / 2, 9.38),
                    )
                m.box(x - 0.046, y, 8.83, x + 0.046, v, 9.08, ALU, INK, True)
                m.box(x, y - 0.036, 8.85, u, y + 0.036, 9.07, ALU, INK, True)
                for a, b in ((0, 2), (1, 3)):
                    m.rail((*poly[a], 8.84), (*poly[b], 8.84), 0.026, 0xDFE5DF, 4)
        m.box(-28.46, 5.71, 8.87, -20.94, 10.93, 9.06, COPING, 0xA1AEAC, True)
        m.body(-28.46, -10.93, -20.94, 10.93, 9.38, 8.79)
        m.box(-28.46, 10.71, 9.08, -20.94, 10.93, 9.84, TILE)
    split_stair(m)


def wisteria(m):
    # The south walk steps around the existing trees at the southeast end.
    with m.section("南窗紫藤廊"):
        rng = Random(617)
        m.top(rect(-31.65, -33.0, 28.05, -30.02), 0.081, 0xADAA9F)
        for y in (-32.78, -30.38):
            for j in range(14):
                x = -31.04 + j * 4.48
                if y < -32 and j == 9:
                    x -= 0.7
                m.volume(x - 0.105, y - 0.1, x + 0.105, y + 0.1, 2.98, 0xA29A84, cap=STONE)
                m.volume(x - 0.17, y - 0.17, x + 0.17, y + 0.17, 0.35, 0x96917E, cap=0xC5BFAA, wall=False)
                if (j + int(-y)) % 2:
                    prev = (x + 0.2, y, 0.09)
                    for k in range(1, 7):
                        q = (x + 0.22 * cos(k * 1.51), y + 0.18 * sin(k * 1.51), 0.08 + k * 0.51)
                        m.rail(prev, q, 0.067, 0x705237, 5)
                        prev = q
            m.box(-31.43, y - 0.091, 2.85, 27.99, y + 0.091, 3.08, 0x918061, 0xC2AE8A, True)
        for a, b in spans(-31.46, 27.98, 94):
            m.box(a, -33.03, 3.034, a + 0.11, -30.15, 3.19, 0xAC9B7D, 0xCEBF9E, True)
        m.body(-31.43, -33.03, 27.98, -30.15, 3.23, 2.85)
        for i in range(142):
            x, y = rng.uniform(-31, 27.66), rng.uniform(-32.9, -30.24)
            u, v = rng.uniform(0.33, 0.94), rng.uniform(0.18, 0.50)
            scrub(
                m,
                x,
                y,
                3.095,
                u,
                v,
                rng.uniform(0.24, 0.53),
                rng.choice((0xE4FABF, 0xEFFFBF, 0xCEE7AE)),
                angle=rng.random() * 0.67,
            )
            if i % 3:
                continue
            for j in range(3):
                a = x + rng.uniform(-0.23, 0.23)
                b = y + rng.uniform(-0.15, 0.15)
                length = rng.uniform(0.23, 0.62)
                for k in range(12):
                    t = 2.4 * k
                    reach = (1 - k / 14) * 0.127
                    p = (a, b, 3.17 - length * k / 12)
                    tone = rng.choice((0xD6ABEB, 0xC49EE0, 0x8862A6, 0xE4C9EE))
                    leaf(m, p, t, reach, 0.054 - k * 0.0026, -0.061, tone)


def student(m):
    wings(m)
    courtyard(m)
    lobby(m)
    wisteria(m)
    m.path("student-west", [(-39.14, -4.11), (-30.96, -4.11), (-27.56, -4.11)], 1.86, "steps")
    m.path(
        "student-court",
        [(-27.56, -4.11), (-26.01, -4.11), (-23.15, -7.35), (-7.6, -7.35), (5.8, -8.7)],
        1.55,
    )
    m.layout["trees"] += [[[-31.72, -4.19], [-33.81, -13.96]], [[-31.84, 4.69], [-33.89, 13.25]]]
    m.layout["lamps"].append([[-34.42, -8.79], [-34.02, -11.83]])
    m.path(
        "student-stair",
        [
            (-27.56, -4.11),
            (-26.62, -4.11),
            (-26.62, 2.15),
            (-25.78, 3.42),
            (-25.78, 9.42),
            (-23.59, 9.42),
            (-23.59, 2.33),
        ],
        1.11,
        "steps",
    )
