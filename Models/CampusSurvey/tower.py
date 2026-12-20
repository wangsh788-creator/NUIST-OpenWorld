"""Old water tower. Proportions from the public campus photograph, not a survey."""

from math import pi
from random import Random
from mesh import Wall, circle, polar


def old_tower(m):
    n = 48
    step = 2 * pi / n
    brick = (0xAA684D, 0xAC6B50, 0xAE6C51, 0xA9684F, 0xAC6B4E, 0xAE6A4D)
    cement, cap = 0xB8A38C, 0xCCC6B7

    def point(k, r):
        return polar(r, (k - 0.5) * step)

    def radius(y):
        return 3.39 - 0.0205 * y

    def course(lo, hi, palette, opening=False):
        r, R = radius(lo), radius(hi)
        for k in range(n):
            if opening and 39 <= k <= 41:
                continue
            c = palette[(k * 7 + k // 3 + int(lo * 2)) % len(palette)]
            m.face(
                c,
                (*point(k, r), lo),
                (*point(k + 1, r), lo),
                (*point(k + 1, R), hi),
                (*point(k, R), hi),
            )

    m.part = "基座与环路"
    m.prism(circle(3.68, n), -0.11, 0.174, 0x928879, 0xC7BDA9)
    m.prism(circle(3.49, n), 0.174, 0.31, 0xA89989, 0xC8B99B)
    m.solid(circle(3.56, 24), -0.1, 0.31)
    m.ringwall(4.66, 5.674, -0.05, 0.046, 0xA49781, n=48, cap=0xC3B7A3)
    m.ringwall(4.62, 4.684, -0.05, 0.052, 0xB0A794, n=48, cap=0xE3D8BD)
    m.ringwall(5.672, 5.75, -0.05, 0.052, 0xB0A794, n=48, cap=0xE3D8BD)
    # Each vertical interval is separately unwrapped. Lighter belts are visible
    # between the darker brick lifts in the university's 2019 park photograph.
    bands = [
        0.31,
        1.55,
        2.92,
        4.24,
        4.69,
        5.99,
        7.99,
        8.96,
        9.39,
        10.47,
        11.90,
        13.34,
        13.79,
        14.79,
        16.11,
        17.72,
        18.06,
    ]
    windows = {5, 9, 13}
    for i, (lo, hi) in enumerate(zip(bands, bands[1:])):
        if i in (3, 7, 11, 15):
            m.part = "灰色圈梁"
            course(lo, hi, (0xC4AA8B, 0xC4AD90, 0xBEA688))
        else:
            m.part = "砖筒与收分"
            course(lo, hi, brick, i in windows)
        if i not in windows:
            continue
        m.part = "凹窗"
        r, R = radius(lo), radius(hi)
        outer = [(*point(k, v), h) for k, h, v in ((39, lo, r), (42, lo, r), (42, hi, R), (39, hi, R))]
        back = [(x * 0.91, y * 0.91, z) for x, y, z in outer]
        m.face(0x1D2020, *back)
        for j in range(4):
            m.face(0x684636 if j != 1 else cement, outer[j - 1], outer[j], back[j], back[j - 1])
        f = Wall(m, point(39, r), point(42, r))
        f.band(-0.078, f.w + 0.078, lo - 0.103, lo + 0.003, 0x855B43, 0.147, cement, base=-0.31)
        f.band(-0.056, f.w + 0.056, hi - 0.004, hi + 0.107, 0x915D46, 0.063, 0xA07E60, base=-0.12)
        f.plane(0.082, f.w - 0.082, lo + 0.044, hi - 0.041, 0x303235, -0.217)
        f.plane(0.117, f.w - 0.103, lo + 0.09, hi - 0.086, 0x252429, -0.206)
        if i == 5:
            f.plane(0.065, f.w - 0.065, lo + 1.01, lo + 1.104, 0x82664C, -0.122)
            f.plane(0.54, 0.60, lo + 0.05, hi - 0.05, 0x624533, -0.123)
    for lo, hi in [(0.31, 5.4), (5.4, 11.8), (11.8, 18.06)]:
        m.solid(circle(radius((lo + hi) * 0.5), 24), lo, hi)

    m.part = "素灰蓄水段"
    m.prism(circle(3.038, n), 18.06, 21.29, 0xD2D0C7, 0xACAFA6)
    m.prism(circle(3.074, n), 18.085, 18.381, 0xC3BFB2, 0xCAC6B9)
    m.ringwall(2.908, 3.198, 21.215, 21.458, 0x99968A, n=48, cap=cap)
    m.top(circle(2.922, n), 21.31, 0xB2AEA1)
    m.solid(circle(3.093, 24), 18.06, 21.458)

    m.part = "冬季攀藤"
    rng = Random(219)

    def vine(start, z, angle, top, w, depth):
        while z < top:
            h = min(top, z + rng.uniform(0.31, 0.67))
            angle = 0.72 * angle + rng.uniform(-0.091, 0.091)
            end = start + angle

            def edge(a, y):
                return (*polar(radius(y) + 0.016, a), y)

            m.face(
                0x624935,
                edge(start - w, z),
                edge(start + w, z),
                edge(end + w * 0.957, h),
                edge(end - w * 0.957, h),
            )
            if depth and rng.random() < 0.2:
                vine(
                    end,
                    h,
                    angle + rng.choice((0.157, -0.157)),
                    h + rng.uniform(0.38, 1.86),
                    w * 0.64,
                    depth - 1,
                )
            start, z, w = end, h, w * 0.957

    for k in range(11):
        vine(-1.32 + 0.18 * k, 0.21, 0.022, rng.uniform(2.83, 5.65), 0.0095, 1)

    # The illustrated map shows two short curved walls; the blue walk
    # stays open on the southeast, facing the long lawn.
    m.part = "弧形矮墙"
    for a0, a1 in [(15, 120), (199, 286)]:
        for k in range(8):
            a, b = [(a0 + (a1 - a0) * j / 8) * pi / 180 for j in (k, k + 1)]
            top = 0.645 + 0.103 * (k if a0 == 15 else 7 - k)
            m.ringwall(6.24, 6.57, 0.012, top, 0x944E3C, a, b, n=3)
            m.ringwall(6.2, 6.61, top, top + 0.104, cement, a, b, n=3, cap=cap)
            m.solid([polar(6.20, a), polar(6.61, a), polar(6.61, b), polar(6.2, b)], 0.012, top + 0.104)
