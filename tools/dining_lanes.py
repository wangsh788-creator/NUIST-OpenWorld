"""Brick dining lanes between Qinyuan and Meteorology Valley.
A and B open on the inner walk. The gallery through D lines up with the
existing gate facing the valley. All occupied volumes keep separate contacts.
"""

from math import atan2, dist, pi
from north_campus import light, cap, MIST, INK
from survey_frame import contact


def shopfront(f, w, d, h, num=2, brick=0x995042, offset=None):
    f.mass(0, 0, w, d, -0.08, h, brick)
    f.box(0, 0, w + 0.36, d + 0.36, 0.04, 0.47, 0x6D6D6A, block=True)
    f.box(0, 0, w + 0.19, d + 0.19, h - 0.28, h + 0.18, 0xD2CFCA, block=True)
    f.box(0, 0, w - 0.61, d - 0.61, h + 0.18, h + 0.27, 0xA7A9A7)
    for side in (-1, 1):
        g = f.wing(0, 0, pi if side == -1 else 0.0)
        bays = max(3, round(w / 4.57))
        pitch = w / bays
        z = d / 2
        for i in range(bays):
            x = (i + 0.5 - bays / 2) * pitch
            door = offset is not None and side == 1 and abs(x - offset) < pitch * 0.75
            if not door:
                g.pane(x, z, pitch * 0.778, 0.46, 3.45, glass=0x365268, deep=True, bars=2)
            for level in range(1, num):
                y = 4.63 + (level - 1) * 3.38
                light(g, x, z, pitch * 0.58, y, 2.14, (i + level) * 3)
                g.box(x, z + 0.113, pitch * 0.68, 0.28, y - 0.21, y - 0.06, 0xD1BDA4)
            if side == 1:
                g.box(x - 0.459 * pitch, z + 0.10, 0.37, 0.29, 0.07, h + 0.05, 0xA65640, block=True)
                if not door:
                    g.box(
                        x,
                        z + 0.25,
                        pitch * 0.878,
                        0.5,
                        3.39,
                        3.92,
                        [0x435766, 0x8C4A39, 0x30555C, 0x65554E][i % 4],
                    )
                    g.box(x, z + 0.34, pitch * 0.878, 0.71, 3.91, 4.03, 0xC5B8A3)
                    for s in (-1, 1):
                        g.box(x + s * pitch * 0.375, z + 0.53, 0.095, 0.11, 3.49, 3.83, 0xF6D183)
        g.box(0, z + 0.122, w + 0.41, 0.32, 4.03, 4.19, 0xDCC6AF, block=True)
        tip = f.wing(w * side / 2, 0, -side * pi / 2)
        tip.box(0, 0.052, d * 0.61, 0.14, 0.52, h - 0.37, 0x593B36)
        for i in range(num):
            for k in (-1, 1):
                tip.pane(k * d * 0.133, 0.138, d * 0.226, i * 3.41 + 1.02, i * 3.41 + 3.27, deep=True, bars=1)
    if w > 22:
        cap(f, w * 0.332, 0, 4.74, d * 0.574, h + 0.24, 1.67, 0xA35E48)
        for j in range(4):
            f.box(-w * 0.289 + j * 1.66, 0, 1.57, d * 0.475, h + 0.25, h + 0.53, 0x4C6682)
            for n in range(1, 5):
                f.box(-w * 0.289 + j * 1.66, (n - 2.5) * d * 0.111, 1.58, 0.064, h + 0.51, h + 0.59, 0xAAC0C8)


def glass_bridge(f, u, v, w, d, y):
    f.box(u, v, w, d, y, y + 0.27, INK, block=True)
    f.box(u, v, w - 0.13, d - 0.13, y + 0.27, y + 2.64, 0x4682A6, "window", block=True)
    f.box(u, v, w + 0.5, d + 0.5, y + 2.58, y + 2.75, 0x87AFC3, block=True)
    n = round(w / 1.67)
    for i in range(n + 1):
        x = u - w * 0.5 + i * w / n
        f.box(x, v, 0.084, d + 0.22, y + 0.17, y + 2.68, INK)
        f.box(x, v, 0.089, d + 0.52, y + 2.71, y + 2.79, MIST)


def street_a(f):
    shopfront(f, 66.4, 13.93, 11.54, 3, offset=-12.0)
    f.door(-12.0, 7, "1960街区A栋", tall=2.77, width=5.24)
    f.pin("中苑美食城", 14.0, 10.41)
    # Two blue glazed landings cantilevered over the arcade.
    for u in (-22.0, 12.0):
        glass_bridge(f, u, 8.37, 7.43, 3.05, 4.02)
    for i in range(14):
        u = 22.0 - i * 0.705
        y = 4.46 + 0.204 * i
        f.box(u, 8.24, 0.88, 2.37, y, y + 0.32, 0x7098B1, block=True)
        f.box(u, 9.43, 0.76, 0.135, y + 0.24, y + 1.34, 0x467896, "window")
        f.box(u, 9.43, 0.79, 0.17, y + 1.32, y + 1.41, INK)
    glass_bridge(f, 9.35, 8.38, 6.2, 3.17, 7.16)


def street_d(f):
    # Gross length 133 m. The full-width opening sits at z=527.7, where
    # the valley footpath ends. Its stepped upper storey is an overhead span.
    for edge, end, level in [
        (-66.5, -48.0, 2),
        (-48.0, -15.4, 2),
        (-7.8, 26.9, 2),
        (26.9, 51.2, 2),
        (51.2, 66.5, 1),
    ]:
        g = f.wing((edge + end) * 0.5, 0)
        h = 9.45 if edge in (-48.0, 26.9) else 8.13 if level == 2 else 5.03
        shopfront(g, end - edge, 11.21, h, level, 0x994A3A, 0.0 if edge == -7.8 else None)
        if edge == -7.8:
            g.door(0, 5.64, "1960街区D栋", tall=2.66, width=5.55)
        if h > 9:
            for j in (-1, 1):
                x = j * (end - edge) * 0.286
                g.box(x, 5.74, 3.8, 0.84, 0.51, h + 0.16, INK, block=True)
                for k in (-1, 1):
                    g.pane(x + k * 0.86, 6.21, 1.6, 0.76, h - 0.36, 0x2F5479, deep=False, split=False, bars=0)
                    g.box(x + k * 1.89, 6.29, 0.22, 0.41, 0, h + 0.42, 0x7F3B29, block=True)
                g.box(x, 5.82, 4.15, 1.38, h + 0.23, h + 0.53, MIST, block=True)
    glass_bridge(f, -11.6, 0.24, 7.73, 8.41, 4.56)
    f.pin("1960街区", -11.6, 8.21)
    f.box(-11.6, 4.62, 7.8, 0.17, 5.05, 6.55, 0x1C3A50)
    f.sign("1960街区", -11.6, 4.74, 5.86, 7.71, 1.43)


def kiosk(f):
    """A triangular pavilion to the south of the two-storey B block."""
    a, b, c = (-15.5, 3.48), (14.72, 7.44), (12.75, -6.46)
    plan = f.polygon([a, b, c])
    f.footprints.append(plan)
    f.physical.append(contact(plan, -0.09, 5.63))
    f.batch().walls(plan, -0.09, 5.14, 0x584942)
    f.batch().walls(plan.buffer(0.41, join_style=2, mitre_limit=1.57), 5.1, 5.67, MIST)
    f.batch().floor(plan.buffer(0.41, join_style=2, mitre_limit=1.57), 5.67, 0xBFC4C5)
    for p, q, n in [(a, b, 7), (b, c, 4), (c, a, 7)]:
        g = f.wing((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, atan2(q[1] - p[1], q[0] - p[0]))
        w = dist(p, q) / n
        for i in range(n):
            u = (i + 0.5 - n / 2) * w
            if p == a and abs(u) < 2.57:
                continue
            g.pane(u, 0, w * 0.79, 0.46, 4.25, 0x335472, bars=2, deep=True)
        if p == a:
            g.door(0, 0, "1960街区C栋", tall=2.73, width=4.15)


def lane(root, slots):
    footprints = []

    def done(f, key, name, h, plan=None):
        footprints.append(f.register(key, name, h, slots.get(key, ()), plan=plan))

    a = root.site(-2176.13, 492.07, -pi / 2 - 0.046)
    street_a(a)
    done(a, "1316305741", "1960街区A栋", 11.54)
    b = root.site(-2149.71, 504.24, -0.045)
    shopfront(b, 17.6, 30.84, 8.55, offset=0.0)
    b.door(0, 15.44, "1960街区B栋", width=5.3, tall=2.65)
    # Side-facing high windows along the narrow court.
    b.box(0, 3.45, 16, 17.86, 8.86, 9.25, 0x659CBA, block=True)
    for i in range(-3, 4):
        b.box(i * 2.54, 3.45, 0.095, 17.92, 9.24, 9.32, MIST)
    done(b, "lane-1960-b", "1960街区B栋", 8.55)
    c = root.site(-2116.48, 548.35, -0.093)
    kiosk(c)
    done(c, "lane-1960-c", "1960街区C栋", 5.67)
    d = root.site(-2080.22, 539.3, pi / 2 + 0.004)
    street_d(d)
    done(d, "1316305739", "1960街区D栋", 9.45)
    for i, x, z, w, depth, angle in [
        (1, -2121.98, 615.83, 29.12, 12.37, -0.276),
        (2, -2163.31, 625.11, 27.76, 18.45, -0.215),
    ]:
        g = root.site(x, z, angle)
        name = f"长望街区{i}号楼"
        shopfront(g, w, depth, 9.02, 2, 0x934638, 0.0)
        g.door(0, depth / 2 + 0.05, name, tall=2.64, width=4.41)
        if i == 2:
            g.mass(-8.23, -12.58, 9.5, 7.46, -0.05, 7.77, 0x965243)
            g.box(-8.23, -12.58, 9.82, 7.67, 7.71, 7.97, MIST, block=True)
        done(g, f"lane-changwang-{i}", name, 9.02)
    # The campus fence stands between this arcade and the valley. Follow
    # its inside edge to the north end of D without crossing the boundary.
    root.path("valley-gate", [(-2093.8, 527.39), (-2080.11, 527.68), (-2073.18, 527.68)], 3.07, height=0.082)
    root.path("lane-d", [(-2073.18, 527.68), (-2073.16, 470.84), (-2094.2, 471.0)], 2.36, height=0.084)
    root.path("lane-a", [(-2163.15, 444.0), (-2163.57, 484.0), (-2161.51, 521.9), (-2156.24, 540.8)], 3.12)
    root.path(
        "lane-b",
        [(-2189.31, 528.31), (-2160.38, 527.12), (-2146.04, 526.08), (-2093.8, 527.36)],
        3.32,
        height=0.087,
    )
    root.path(
        "lane-c",
        [(-2148.96, 520.51), (-2147.02, 539.94), (-2146.31, 558.16), (-2116.52, 558.96), (-2094.1, 556.44)],
        2.77,
        height=0.088,
    )
    root.path(
        "lane-north",
        [
            (-2164.1, 484.57),
            (-2151.02, 480.2),
            (-2139.12, 481.93),
            (-2138.83, 489.15),
            (-2137.26, 523.81),
            (-2137.01, 539.03),
        ],
        2.74,
        height=0.088,
    )
    return footprints
