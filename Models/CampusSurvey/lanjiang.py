"""揽江楼 · two north-south courts, three high bars and low connecting galleries."""

from mesh import rect, circle
from venue import ALU, STONE, COPING, GREY, INK, balustrade, spans, tint, scrub

BASE = 2.17
WALL = 0xC4C0B3
PANEL = 0xBDB9AE
ROOF = 0x454852
PITCH = 3.91
SILL = 3.82
LOFT = SILL + PITCH * 4
TOP = 23.52

# Recess the walls behind the frames, including the rear of both glass boxes.
E = 24.47
W = -24.87
Y = 58.51
LIGHT = 13.55
INNER = 10.91
OUTER = 32.63
PORT = 7.82


def shell(m):
    with m.section("三条横楼与双天井"):
        for a, b in [(-Y, -OUTER), (OUTER, Y)]:
            m.volume(W, a, E, b, LOFT, WALL)
        for a, b in [(-OUTER, -INNER), (INNER, OUTER)]:
            for x, u in [(W, -LIGHT), (LIGHT, E)]:
                m.volume(x, a, u, b, LOFT, WALL)
        # The east entrance has open central doors. A glazed cross-lobby links
        # both courts, with daylight at the ends and column-free centre lines.
        for a, b in [(-INNER, -PORT), (PORT, INNER)]:
            for x, u in [(W, -3.42), (3.42, E)]:
                m.volume(x, a, u, b, BASE + 3.95, WALL)
        m.volume(W, -INNER, E, INNER, LOFT, WALL, BASE + 3.95)
        for l, r in ((-PORT, -1.22), (1.22, PORT)):
            m.body(E - 0.064, l, E + 0.29, r, BASE + 3.96, BASE)
        m.body(W - 0.19, -PORT, W + 0.04, PORT, BASE + 3.95, BASE)
        for sign in (-1, 1):
            for x, u in ((-3.42, -1.6), (1.6, 3.42)):
                y = sign * INNER
                m.body(x, y - 0.095, u, y + 0.095, BASE + 3.95, BASE)
    with m.section("门厅和天井连廊"):
        m.landing(rect(W, -PORT, E, PORT), BASE, 0xD1D1CB)
        m.landing(rect(-3.42, -INNER, 3.42, -PORT), BASE, 0xCECEC9)
        m.landing(rect(-3.42, PORT, 3.42, INNER), BASE, 0xCECEC9)
        m.paving(W, -PORT, E, PORT, BASE, 0xE8E5DD, bay=1.07)
        for i in range(-12, 13):
            x = i * 2
            m.top(rect(x, -PORT, x + 0.022, PORT), BASE + 0.007, 0xA7A79E)
        for y in (-5.15, -2.1, 2.1, 5.15):
            m.top(rect(W, y, E, y + 0.042), BASE + 0.006, 0xA09477)
        # A recessed ceiling strip follows each side of the two crossing aisles.
        ceiling = BASE + 3.95
        for a, b in spans(W, E, 12):
            for y in (-6.85, 6.85):
                m.box(a, y - 0.27, ceiling - 0.16, b - 0.023, y + 0.27, ceiling, 0xB7B5AF, STONE, True)
                for d in (-0.16, 0, 0.16):
                    m.top(
                        rect(a + 0.03, y + d - 0.026, b - 0.04, y + d + 0.026)[::-1],
                        ceiling - 0.167,
                        0x606365,
                    )
        for y in (-2.33, 2.33):
            m.box(W, y - 0.16, ceiling - 0.177, E, y + 0.16, ceiling, 0xCEC7AF, STONE, True)
            m.top(rect(W, y - 0.094, E, y + 0.094)[::-1], ceiling - 0.182, 0xFFF8D7)
        for x in range(-24, 25, 2):
            m.top(rect(x, -6.58, x + 0.017, 6.58)[::-1], ceiling - 0.019, 0x938E87)
        for y in range(-6, 7, 2):
            m.top(rect(W, y, E, y + 0.018)[::-1], ceiling - 0.018, 0xA8A196)
        for y, k in [(-PORT, "N"), (PORT, "S")]:
            f = m.side(k, y)
            for l, r in [(-24.33, -3.44), (3.44, 24.33)]:
                f.plane(l, r, BASE, BASE + 0.27, 0x78766E, 0.016)
                for a, b in spans(l, r, 3):
                    f.doors(a + 1.03, b - 0.96, BASE, 0.031, 4, 3.41, frame=0x5B6E74)
                    f.slab(b - 0.62, b - 0.074, BASE, BASE + 3.87, 0, 0.54, 0xD8D4C8, solid=True)
                    f.slab(b - 0.64, b - 0.054, BASE, BASE + 0.22, 0.002, 0.56, 0x747772, 0xA1A09A)
                    f.slab(b - 0.64, b - 0.054, BASE + 3.65, BASE + 3.91, 0.002, 0.56, 0xB7B6AB)
                    f.plane(b - 0.56, b - 0.14, BASE + 1.49, BASE + 1.75, 0x373F44, 0.554)
                    f.plane(b - 0.523, b - 0.179, BASE + 1.57, BASE + 1.68, 0xD7C484, 0.567)
                f.plane(l, r, BASE + 3.41, BASE + 3.56, 0xA39E8F, 0.026)
        west = m.side("E", W)
        for a, b in spans(-PORT, PORT, 4):
            west.doors(a + 0.07, b - 0.07, BASE, 0.043, 4, 3.38)
            west.slab(a - 0.064, a + 0.064, BASE, BASE + 3.93, 0.002, 0.17, WALL)
        west.slab(-PORT, PORT, BASE + 3.53, BASE + 3.88, 0.01, 0.23, PANEL, STONE)
        for x in range(-23, 25, 4):
            for y in (-5.04, 5.04):
                m.box(x - 0.06, y - 0.05, BASE + 3.71, x + 0.06, y + 0.05, BASE + 3.95, GREY)
                m.box(
                    x - 0.96, y - 0.146, BASE + 3.61, x + 0.96, y + 0.146, BASE + 3.74, ALU, STONE, True
                )
                m.top(rect(x - 0.94, y - 0.125, x + 0.94, y + 0.125)[::-1], BASE + 3.596, 0xFFFADE)
        for y, k in [(-INNER, "S"), (INNER, "N")]:
            f = m.side(k, y)
            f.doors(-3.42, -1.60, BASE, 0.035, 2, 3.49, clear=True)
            f.doors(1.60, 3.42, BASE, 0.035, 2, 3.49, clear=True)
            f.slab(-1.62, 1.62, BASE + 3.11, BASE + 3.38, 0, 0.13, ALU)
        m.layout["clear"].append(rect(W, -PORT, E, PORT))


def panel(f, l, r, n, *, base=SILL, start=0, depth=1.086, inner=False):
    # A white three-light sash behind a deep projecting concrete sun screen.
    # Vertical and horizontal fins intersect, with no double box per window.
    m = f.m
    bays = list(spans(l, r, n))
    high = base + 4 * PITCH
    bottom = base + start * PITCH
    frame = 0xEBEAE1
    for i, (a, b) in enumerate(bays):
        q = (b - a) * 0.092
        for k in range(start, 4):
            z = base + k * PITCH
            u, v = a + q, b - q
            seed = 7 * i + k * 5 + int(l)
            col = tint(PANEL, 1 + 0.02 * (seed % 5 - 2))
            f.facing(a, b, z, z + PITCH, 0.026, "stone", col)
            f.plane(a, b, z + 0.893, z + 0.92, 0x95988F, 0.032)
            f.plane(a, b, z + 3.18, z + 3.204, 0x93958D, 0.032)
            lo, hi = z + 1.03, z + 3.035
            f.plane(u - 0.067, v + 0.067, lo - 0.072, hi + 0.062, 0xE4E6E2, 0.039)
            hue = (
                (0x607B91, 0x728A9C, 0x58778F, 0x597589, 0x516875)[seed % 5]
                if not inner
                else (0x6C8793, 0x708590, 0x687E8D)[seed % 3]
            )
            f.pane(u, v, lo, hi - 0.64, 0.051, hue, True)
            f.plane(u, v, hi - 0.63, hi, tint(hue, 0.76), 0.046)
            for x in (u + (v - u) * 0.64, u + (v - u) * 0.696):
                f.plane(x - 0.022, x + 0.022, lo, hi, frame, 0.063)
            f.plane(u, v, hi - 0.669, hi - 0.569, frame, 0.071)
            if seed % 11 == 0:
                m.face(
                    0x3E566D,
                    f.p(u, hi - 0.69, 0.31),
                    f.p(v, hi - 0.69, 0.31),
                    f.p(v, hi, 0.082),
                    f.p(u, hi, 0.082),
                )
                m.face(
                    ALU,
                    f.p(u, hi - 0.69, 0.31),
                    f.p(v, hi - 0.69, 0.31),
                    f.p(v, hi - 0.64, 0.292),
                    f.p(u, hi - 0.64, 0.292),
                )
        if i:
            f.slab(a - 0.067, a + 0.067, bottom, high, 0.008, depth, COPING, STONE)
    for z in (base + PITCH * k for k in range(start, 5)):
        f.slab(l, r, z - 0.11, z + 0.09, 0.017, depth - 0.016, 0xD0CDC7, COPING)
    for u in (l, r):
        f.slab(u - 0.083, u + 0.083, bottom, high, 0.014, depth, WALL, COPING)
    f.slab(l, r, bottom - 0.45, bottom - 0.102, 0.012, depth, WALL, solid=True)
    f.slab(l, r, high + 0.07, high + 0.641, 0.016, depth + 0.036, WALL, COPING)
    f.wall(l, r, bottom - 0.28, high + 0.62, 0.0, depth - 0.064)


def service(f, l, r, n):
    for i, (a, b) in enumerate(spans(l, r, n)):
        if i % 6 == 1:
            f.doors(a + 0.55, b - 0.55, 0.127, 0.034, 4, 3.04, frame=GREY)
        else:
            f.window(a + 0.54, b - 0.5, 0.94, 2.89, 0.053, 3, frame=ALU, color=0x4F666F)
        f.plane(a, b, 0.059, 0.54, 0x999A95, 0.021)


def curtain(f, l, r, z, t, d, n, *, entry=False):
    # Matte spandrels alternate with double-height bands of reflective glass.
    frame = 0x9AAAB3 if not entry else 0xA4A9A8
    rows = (
        [0, 0.184, 0.332, 0.50, 0.682, 0.828, 0.936, 1.0]
        if entry
        else [0, 0.121, 0.183, 0.25, 0.354, 0.423, 0.5, 0.604, 0.683, 0.75, 0.866, 0.938, 1]
    )
    lines = [z + (t - z) * q for q in rows]
    for j, (lo, hi) in enumerate(zip(lines, lines[1:])):
        for i, (a, b) in enumerate(spans(l, r, n)):
            # The corner glazing continues through each spandrel. Keep the
            # tree line and reflection in register across pane boundaries.
            tinting = (0.52 if j == 6 else 1.0) if entry else (0.89 if j % 3 == 2 else 1.0)
            color = tint(0xFBFAF2, tinting * (0.94 + 0.019 * ((i * 3 + j // 3) % 5)))
            f.facing(
                a,
                b,
                lo,
                hi,
                d,
                "blue" if entry else "mirror",
                color,
                (i / n, rows[j], (i + 1) / n, rows[j + 1]),
                lit=True,
            )
    for i in range(n + 1):
        x = l + i * (r - l) / n
        f.plane(x - 0.023, x + 0.023, z, t, INK if entry else frame, d + 0.013)
    for j, u in enumerate(lines):
        if entry and j in (1, 5):
            for a, b in spans(l, r, 5):
                f.plane(a + 0.163, b - 0.146, u - 0.015, u + 0.015, 0x2E4862, d + 0.021)
        else:
            w = 0.054 if j % 3 == 0 or entry else 0.031
            f.plane(l, r, u - w, u + w, frame, d + 0.022)
    for x in (l, r):
        f.slab(x - 0.063, x + 0.063, z, t, d - 0.054, d + 0.068, INK)


def wings(m):
    with m.section("东西窗格 · 深挑遮阳板与白窗扇"):
        f = m.side("E", E)
        for a, b in [(-32.36, -11.62), (11.62, 32.36)]:
            panel(f, a, b, 8)
            service(f, a, b, 5)
        f = m.side("W", W)
        for a, b in [(-51.82, -10.14), (10.14, 51.82)]:
            panel(f, a, b, 17, depth=1.19)
            service(f, a, b, 10)
        for a, b in [(-58.56, -51.82), (51.82, 58.56)]:
            f.slab(a, b, 0.05, LOFT + 0.68, -0.036, 1.26, WALL, solid=True)
            for z in (3.61, 8.81, 12.27, 16.91):
                f.plane(a, b, z, z + 0.036, 0xA19F99, 1.27)
        f.slab(-10.13, 10.13, BASE + 3.72, LOFT + 0.73, 0, 0.21, 0xAEB1AC)
        for l, r in [(-10.24, -6.74), (6.74, 10.24)]:
            f.slab(l, r, 0.06, LOFT + 0.65, 0.0, 1.19, WALL, solid=True)
        curtain(f, -6.72, 6.72, SILL + 1.41, LOFT - 0.31, 0.244, 8, entry=True)
        f.doors(-6.66, 6.66, 0.31, 0.069, 10, 3.58)
        f.slab(-6.74, 6.74, 4.0, 5.21, 0.03, 1.09, PANEL, solid=True)
        f.stairs(-6.67, 6.67, 0.25, 1.07, 0.31, 2)
        for l, r in ((-17.0, -7.03), (7.03, 17.0)):
            f.planter(l, r, 1.43, 3.066, 0.47, hedge=0.58)
        m.top(f.poly(-55.0, 55.0, 0.01, 4.26), 0.076, 0xC1C0B9)
        m.layout["clear"].append(f.poly(-55, 55, 0.11, 4.31))
        m.layout["trees"] += [[[-29.85, -7.5], [-30.17, -8.54]], [[-28.81, 1.36], [-30.18, 6.79]]]
    with m.section("东侧玻璃端翼 · 转角暗缝和下沉门厅"):
        f = m.side("E", E)
        for sign in (-1, 1):
            l, r = sorted((sign * 32.93, sign * 56.90))
            f.slab(l, r, SILL - 0.29, LOFT - 0.12, -0.06, 2.611, 0x273F4E, solid=True)
            curtain(f, l, r, SILL, LOFT - 0.22, 2.638, 14)
            f.slab(l - 0.07, r + 0.07, SILL - 0.56, SILL, -0.03, 2.716, WALL, COPING, solid=True)
            f.slab(l, r, LOFT - 0.20, LOFT + 0.654, -0.03, 2.716, WALL, COPING, solid=True)
            for a, b in [(l, l + 1.91), (r - 1.91, r)]:
                f.slab(a, b, 0.03, SILL, -0.11, 2.56, WALL, solid=True)
            f.doors(l + 1.91, r - 1.91, 0.18, 0.092, 16, 3.11, frame=0x758B92)
            f.slab(l + 1.86, r - 1.86, 0.07, 0.18, 0.0, 1.44, GREY, STONE)
            for u in (l + 6.92, r - 6.92):
                f.slab(u - 0.21, u + 0.21, 0.04, SILL - 0.32, 0.03, 0.49, WALL, solid=True)
            for y, k in ((l, "S"), (r, "N")):
                g = m.side(k, y)
                a, b = (E, 27.14) if k == "S" else (-27.14, -E)
                curtain(g, a, b, SILL, LOFT - 0.21, 0.023, 2)
            # Dark glazed return between the corner pier and the window grid.
            u, v = sorted([56.95 * sign, 58.52 * sign])
            f.slab(u, v, 0.07, LOFT + 0.44, -0.08, 1.07, WALL, solid=True)
            m.rail((25.68, 58.04 * sign, 0.06), (25.68, 58.04 * sign, TOP - 0.25), 0.101, ALU)
            for z in (4.43, 8.13, 12.03, 15.93):
                f.plane(u, v, z, z + 0.032, 0xA5A5A1, 1.08)


def portal(f, *, east):
    m = f.m
    half, outer = (7.81, 11.64) if east else (4.47, 6.65)
    # The stone surround projects past the night-lit curtain wall.
    f.slab(-half, half, BASE + 3.58, LOFT + 0.65, 0.01, 0.273, 0x747B7E)
    curtain(f, -half, half, BASE + 5.11, LOFT - 0.43, 0.307, 9, entry=True)
    f.slab(-outer, outer, LOFT - 0.44, LOFT + 0.69, 0, 1.166, WALL, COPING, solid=True)
    for a, b in [(-outer, -half), (half, outer)]:
        f.slab(a, b, 0.049, LOFT + 0.65, -0.014, 1.19, WALL, COPING, solid=True)
        for lo, hi in spans(0.055, LOFT + 0.65, 5):
            f.facing(a, b, lo, hi, 1.195, "stone", 0xE2DFD5)
            f.plane(a, b, lo, lo + 0.025, 0x94958C, 1.209)
    f.inscription("揽江楼", -(outer + half) / 2, 14.38, 1.24, 2.055 if east else 1.44, 0xDCC486, 0.109)
    f.slab(-half, half, BASE + 3.3, BASE + 5.21, 0.004, 0.785, PANEL, STONE, solid=True)
    for a, b in spans(-half, half, 8):
        f.plane(a + 0.013, b - 0.014, BASE + 3.329, BASE + 5.201, 0xC5C1B6, 0.798)
    if east:
        f.inscription("教师教育学院", 0, BASE + 3.914, 0.817, 0.616, 0xDEBA65, 0.053)
        f.inscription("东门", 8.31, BASE + 3.78, 1.217, 0.241, 0x57594F, 0.021)
    f.awning(-half - 0.22, half + 0.22, BASE + 4.67, 0.77, 2.41, 8 if east else 6)
    for z in (BASE + 4.12, BASE + 4.88):
        for i in (-1, 1):
            m.rail(f.p((half + 0.18) * i, z, 0.87), f.p((half + 0.18) * i, BASE + 4.79, 2.78), 0.022, ALU)
    for u in (-half * 0.29, half * 0.29):
        f.slab(u - 0.244, u + 0.244, BASE, BASE + 3.46, 0, 0.42, WALL, solid=True)
    for a, b in [(-half, -half * 0.29 - 0.244), (half * 0.29 + 0.244, half)]:
        f.doors(a, b, BASE, 0.083, 4, 3.29, frame=0x8C9595)
    if east:
        f.doors(-half * 0.29 + 0.245, -1.216, BASE, 0.142, 1, 3.29)
        f.doors(1.216, half * 0.29 - 0.245, BASE, 0.142, 1, 3.29)
        f.slab(-1.23, 1.23, BASE + 2.67, BASE + 2.76, 0.068, 0.24, ALU)
        f.plane(-1.22, 1.22, BASE + 2.77, BASE + 3.31, 0x516267, 0.094)
        # The two open leaves turn back into the lobby.
        for y, k in [(-1.219, "N"), (1.219, "S")]:
            side = m.side(k, y)
            a, b = (-E, -E + 1.11) if y < 0 else (E - 1.11, E)
            side.doors(a, b, BASE, 0.0, 1, 2.64, clear=True)
            side.wall(a, b, BASE, BASE + 2.66, -0.022, 0.024)
        f.door_anchor(0, 0.47, BASE + 1.86)
    else:
        f.doors(-half * 0.29 + 0.245, half * 0.29 - 0.245, BASE, 0.083, 2, 3.29)
    width = 6.93 if east else 3.758
    back = 2.574 if east else 1.973
    end = 7.612 if east else 6.276
    m.landing(f.poly(-half, half, 0.0, back), BASE, 0x9E9C95)
    f.stairs(-width, width, back, end, BASE, 13, color=0xA29F99)
    for sign in (-1, 1):
        off = width + 1.92 if east else width + 1.37
        a, b = sorted((width * sign, off * sign))
        for z, (p, q) in enumerate(spans(back, end, 3)):
            f.planter(a, b, p, q, BASE + 0.10 - 0.704 * z, hedge=0.435)
        a, b = sorted((off * sign, (off + 0.351) * sign))
        f.rake(a, b, back, end, BASE + 1, 0.876, color=WALL)
        f.slab(a, b, 0.06, BASE + 1, 0.63, back, WALL, STONE, solid=True)
        a, b = sorted((half * sign, off * sign))
        f.slab(a, b, 0.07, BASE, 0.74, back, WALL, COPING, solid=True)
        a, b = sorted((width * sign, half * sign))
        f.planter(a, b, back - 0.99, back, BASE + 0.12, hedge=0.36)
    m.layout["clear"].append(f.poly(-outer, outer, 0.01, end + 0.178))


def entrances(m):
    with m.section("东门大台阶与教师教育学院门厅"):
        f = m.side("E", E)
        portal(f, east=True)
        for a, b in [(-16.01, -9.32), (9.32, 16.01)]:
            x, y = f.xy(a, 3.43)
            u, v = f.xy(b, 3.43)
            balustrade(m, (x, y), (u, v), 0.24, 0.24, glass=True)
            f.wall(a, b, 0.051, 1.26, 3.38, 3.49)
        m.top(f.poly(-9.34, 9.34, 7.61, 8.13), 0.078, 0xC8C8BD)
        m.layout["trees"] += [[[28.75, 5.55], [29.34, 11.87]], [[28.90, -3.33], [29.60, -10.37]]]
        m.path(
            "lanjiang-east", [(36.77, 0), (32.31, 0), (26.91, 0), (23.16, 0), (0.0, 0.0)], 2.34, "steps"
        )
        for sign in (-1, 1):
            m.path(
                "lanjiang-court-" + ("n" if sign == 1 else "s"),
                [(0.0, 0.0), (0.0, sign * INNER), (0.0, sign * 22.21)],
                2.14,
            )
    with m.section("南北广场立面与转角侧窗"):
        for k, y in (("N", Y), ("S", -Y)):
            f = m.side(k, y)
            portal(f, east=False)
            for a, b in [(-22.43, -6.70), (6.7, 22.43)]:
                panel(f, a, b, 8, depth=1.174)
                service(f, a, b, 4)
            for l, r in ((-24.43, -22.61), (22.61, 24.43)):
                f.slab(l, r, 0.05, LOFT + 0.16, 0.002, 0.078, INK)
                curtain(f, l, r, 3.65, LOFT, 0.096, 1)
                f.window(l, r, 0.17, 3.65, 0.111, 2, frame=ALU)
            end = 6.77 if k == "N" else 8.91
            for l, r in ((-26.24, -5.53), (5.53, 26.24)):
                m.top(f.poly(l, r, 0.01, end), 0.072, 0xD0CFC7)
                for a, b in spans(l, r, 3):
                    m.finish([(*pt, 0.081) for pt in f.poly(a, b, 0.04, end)], "steps", 0xD3CFC5)
            m.top(f.poly(-5.56, 5.56, 6.276, end), 0.076, 0xC6C3BD)
            m.layout["clear"].append(f.poly(-26.41, 26.41, 0.01, end))
            if k == "N":
                for u, pit in [
                    (-20.62, 4.45),
                    (-15.66, 4.45),
                    (-10.63, 4.45),
                    (-20.62, 10.96),
                    (-15.66, 10.96),
                    (-10.63, 10.96),
                ]:
                    x, z = f.xy(u, pit)
                    with m.section("北广场香樟树池"):
                        f.slab(u - 0.78, u + 0.78, 0.07, 0.19, pit - 0.74, pit + 0.74, 0xA09B90, STONE)
                        m.top(f.poly(u - 0.65, u + 0.65, pit - 0.61, pit + 0.61), 0.197, 0x675142)
                        m.pillar(x, z, 0.191, 2.89, 0.119, 0x59412D, 9)
                        for j in range(5):
                            p, q = circle(0.79, 5)[j]
                            m.rail((x, z, 1.28), (x + p, z + q, 2.71), 0.068, 0x735A43, 6)
                            scrub(m, x + p, z + q, 2.08, 0.99, 0.89, 1.52, 0xE1EBA5, angle=j * 2.64)
                        scrub(m, x, z, 2.83, 1.41, 1.51, 1.62, 0xDBF3B5)
                m.path("lanjiang-north", [(0, 66.60), (0, 64.96), (0, 60.43), (0, 59.53)], 2.25, "steps")
            else:
                m.top(f.poly(-5.56, 5.56, end, 11.68), 0.076, 0xC6C3BD)
                m.path(
                    "lanjiang-south", [(0, -75.38), (0, -65.12), (0, -60.48), (0, -59.54)], 2.25, "steps"
                )


def attic(f, l, r, n, *, gallery=False, offset=0):
    b, t = LOFT + 0.38, TOP - 0.18
    depth = 1.073 + offset
    for i, (a, u) in enumerate(spans(l, r, n)):
        f.slab(a - 0.143, a + 0.143, b, t, 0.02 if not gallery else -1.65, depth, WALL, COPING)
        if not gallery:
            f.window(
                a + 0.21,
                u - 0.21,
                b + 0.52,
                t - 0.34,
                0.037,
                3,
                frame=COPING,
                color=0x465B64,
                splits=(0.264, 0.78),
            )
            for j in range(12):
                z = b + 0.57 + j * 0.184
                p = (a + u) / 2
                f.plane(p - 0.483, p + 0.483, z, z + 0.12, STONE, 0.172)
    f.slab(r - 0.138, r + 0.138, b, t, 0, depth, WALL)
    if gallery:
        balustrade(f.m, f.xy(l, depth - 0.22), f.xy(r, depth - 0.22), b + 0.078, b + 0.078, pitch=2.31)
    else:
        f.wall(l, r, b, t, 0, 0.24)


def rooftop(m):
    with m.section("顶层退台与檐廊"):
        # The low courtyard wings have a separate roof. The three higher
        # transverse bars project over each setback at the ends.
        for a, b in [(-Y, -OUTER), (OUTER, Y), (-INNER, INNER)]:
            left = W + 0.37
            right = E - 2.12 if abs(a) > 20 or abs(b) > 20 else E
            lower = a + 1.38 if a == -Y else a
            upper = b - 1.38 if b == Y else b
            m.volume(left, lower, right, upper, TOP - 0.26, 0xB4B4AE, LOFT, cap=ROOF)
            m.roof(-27.07, a - 1.54, 28.10, b + 1.54, TOP, ROOF, 0x595C60, 0.195, 0.135, grid=7.46)
            m.body(-27.07, a - 1.54, 28.10, b + 1.54, TOP, TOP - 0.285)
            for side, y in [("S", a - 1.54), ("N", b + 1.54)]:
                f = m.side(side, y)
                f.slab(-27.05, 27.06, TOP - 0.335, TOP - 0.149, -2.32, 0.02, COPING, GREY)
                f.plane(-27.05, 27.06, TOP - 0.096, TOP - 0.043, INK, 0.03)
            for pos, k in [(28.10, "E"), (-27.07, "W")]:
                f = m.side(k, pos)
                l, r = (a - 1.54, b + 1.54) if k == "E" else (-b - 1.54, -a + 1.54)
                f.slab(l, r, TOP - 0.33, TOP - 0.147, -2.02, 0.02, STONE)
                f.plane(l, r, TOP - 0.096, TOP - 0.043, INK, 0.03)
            f = m.side("W", left)
            attic(f, -b + 0.64, -a - 0.64, 6)
            f = m.side("E", right)
            if right == E:
                attic(f, a, b, 6)
            else:
                m.volume(right, a, 27.174, b, LOFT + 0.573, WALL, LOFT - 0.11, cap=0xB0B1A9)
                attic(m.side("E", 25.62), a + 0.143, b - 0.19, 4, gallery=True)
                f.window(
                    a + 1.32, b - 1.34, LOFT + 0.87, TOP - 0.75, 0.062, 16, frame=GREY, color=0x4C5E66
                )
                s, y = ("N", Y) if a > 0 else ("S", -Y)
                sf = m.side(s, y - 1.38 if a > 0 else y + 1.38)
                attic(sf, -22.63, 22.63, 11, offset=1.28)
                for x in (-21.2, 0, 21.2):
                    m.rail(
                        (x, y + 0.17 * (1 if y > 0 else -1), LOFT + 0.45),
                        (x, y + 0.17 * (1 if y > 0 else -1), TOP - 0.26),
                        0.087,
                        ALU,
                    )
        for a, b in [(-OUTER, -INNER), (INNER, OUTER)]:
            for x, u in ((W - 0.01, -LIGHT), (LIGHT, E + 0.01)):
                m.roof(x, a, u, b, LOFT + 0.10, ROOF, 0xAFAFA6, 0.53)
                m.volume(
                    x + 0.03, a + 0.91, x + 1.24, b - 1.13, LOFT + 0.847, STONE, LOFT + 0.11, cap=GREY
                )
        # The white repair strip and service housing distinguish the two ends.
        for a, b, y, t in [
            (-21.4, -13.18, 45.57, 49.36),
            (-13.18, 8.5, 45.57, 50.44),
            (8.5, 15.31, 46.42, 50.03),
            (15.31, 24.83, 46.42, 50.86),
            (-18.12, -13.18, 44.87, 45.57),
        ]:
            m.top(rect(a, y, b, t), TOP + 0.019, 0xDAD9D2)
        m.volume(-6.74, -46.49, 4.36, -36.14, TOP + 2.896, STONE, TOP, cap=0x575960)
        m.roof(-6.74, -46.49, 4.36, -36.14, TOP + 2.966, ROOF, STONE, 0.21)
        m.side("E", 4.36).doors(-44.5, -42, TOP, 0.049, 2, 2.65)
        for y in (-49.47, -48.09):
            m.condenser(8.01, y, TOP, 11)
        for x, y in [(-21.48, -54.54), (-22.03, -55.09)]:
            m.rail((x, y, TOP + 0.16), (20.54, y, TOP + 0.16), 0.10, ALU)
            m.rail((x, y, TOP + 0.16), (x, -35.03, TOP + 0.16), 0.105, ALU)
        for x in (-18.08, -17.49, 12.38, 13.02):
            m.rail((x, -7.95, TOP + 0.121), (x, 7.88, TOP + 0.121), 0.063, ALU)


def courts(m):
    with m.section("双院采光与庭院入口"):
        for sign in (-1, 1):
            a, b = sorted((INNER * sign, OUTER * sign))
            m.court(rect(-LIGHT, a, LIGHT, b), BASE, 0xBFBDB4, 1.59)
            for i, x in enumerate((-8.94, -4.49, 0, 4.49, 8.94)):
                for y in (a + 5.66, b - 5.66):
                    m.top(rect(x - 1.01, y - 1.01, x + 1.01, y + 1.01), BASE + 0.013, 0xE1DED2)
                    m.top(rect(x - 0.89, y - 0.89, x + 0.89, y + 0.89), BASE + 0.02, 0xCFCCC3)
            for x, k in ((-LIGHT, "E"), (LIGHT, "W")):
                f = m.side(k, x)
                l, r = (a, b) if x < 0 else (-b, -a)
                panel(f, l + 0.22, r - 0.22, 8, start=1, depth=0.716, inner=True)
                for u, v in ((l + 0.69, l + 7.38), (r - 7.38, r - 0.69)):
                    f.window(u, v, BASE + 0.78, BASE + 3.12, 0.08, 6, frame=ALU)
                for u, v in [(l + 2.16, l + 6.18), (r - 6.18, r - 2.16)]:
                    f.planter(u, v, 0.86, 1.97, BASE + 0.51, BASE, hedge=0.64)
            for y, side in ((a, "N"), (b, "S")):
                f = m.side(side, y)
                if abs(y) == INNER:
                    panel(f, -13.21, 13.21, 10, start=1, depth=0.661, inner=True)
                    for l, r in [(-12.44, -3.76), (3.76, 12.44)]:
                        f.window(l, r, BASE + 0.69, BASE + 3.17, 0.058, 6, frame=ALU)
                    f.slab(-3.77, 3.77, BASE + 3.42, BASE + 3.65, 0, 2.29, STONE, ALU, solid=True)
                else:
                    panel(f, -13.24, 13.24, 10, start=1, depth=0.717, inner=True)
                    f.window(-12.42, 12.42, BASE + 0.76, BASE + 3.24, 0.071, 18, frame=STONE)
                f.window(-12.51, 12.51, LOFT + 0.71, TOP - 0.57, 0.061, 16, frame=ALU, color=0x53697B)
            # Tall glazed doors underneath the lower connector at each end.
            for x, k in ((-LIGHT, "E"), (LIGHT, "W")):
                f = m.side(k, x)
                mid = (a + b) / 2 * (1 if x < 0 else -1)
                f.doors(mid - 2.57, mid + 2.57, BASE, 0.17, 4, 3.12)
                f.slab(mid - 2.96, mid + 2.96, BASE + 3.22, BASE + 3.46, 0.06, 1.83, WALL, solid=True)


def north_square(m):
    """Striped apron between the two buildings, following aerial 45.

    The street network has a common base level. Keep the west curb low,
    and allow the existing footway to run through the middle of the trees.
    """
    with m.section("阅江与揽江之间的条纹广场"):
        h = 0.123
        m.landing(rect(-26.35, 65.25, 27.71, 74.49), h, 0xC6C1B5)
        m.landing(rect(-26.35, 58.94, -5.55, 65.25), h, 0xC6C1B5)
        m.landing(rect(5.55, 58.94, 27.71, 65.25), h, 0xC6C1B5)
        # Bands terminate at the sides of the main entrance stair.
        for i, (a, b) in enumerate(spans(-26.35, 27.71, 23)):
            edge = 65.25 if b > -5.55 and a < 5.55 else 58.94
            for x, u, col in [(a, a + 0.62, 0xAAA8A6), (a + 0.62, b, 0xF1EDE4)]:
                for y, t in spans(edge, 74.49, 3 if edge > 60 else 5):
                    m.finish(
                        [(*p, h + 0.006) for p in rect(x, y, u, t)],
                        "steps",
                        tint(col, 0.969 + 0.014 * (i % 3)),
                        (0, 0, (u - x) / 6.52, 0.59),
                    )
        for i, (a, b) in enumerate(spans(-30.94, -26.35, 9)):
            height = 0.069 + i * 0.0068
            m.landing(rect(a, 61.93, b, 73.52), height, 0xB4B3AF)
            m.top(rect(a + 0.028, 61.93, a + 0.376, 73.52), height + 0.004, 0xE4E2D4)
            m.top(rect(a, 61.93, a + 0.045, 73.52), height + 0.006, 0x868584)
        for y in (62.0, 73.25):
            m.volume(-31.0, y, -26.37, y + 0.235, 0.45, 0xA6A39B, cap=STONE)
        f = m.side("N", 0)
        f.planter(5.03, 23.21, 72.04, 74.59, 0.44, hedge=0.74)
        m.layout["clear"].append(rect(-26.35, 65.24, 27.71, 74.55))


def lanjiang(m):
    shell(m)
    wings(m)
    entrances(m)
    north_square(m)
    rooftop(m)
    courts(m)
