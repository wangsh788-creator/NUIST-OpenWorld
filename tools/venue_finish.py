"""Public approach details for the east gym, main track, library and old gate.

Dimensions follow the existing generated meshes. These are visual finish only:
no new collision, routes, barriers, ground heights, labels or roof outlines.
Local x points right, d towards the viewer, h up, in metres.
"""

from math import atan2, cos, sin, pi, radians, tau, hypot
from random import Random
from street_detail import Face, centres, treads

NAVY = 0x214962
CYAN = 0x4599A7
PEARL = 0xD2D4CF
STAINLESS = 0x94A8AD
SLATE = 0x56656B
BRONZE = 0xB79B69


def stroke(g, d, a, b, width, col):
    """A flat tapered ribbon on a vertical plane."""
    x, z = a
    u, v = b
    size = hypot(u - x, v - z)
    nx, nz = (z - v) / size * 0.5, (u - x) / size * 0.5
    w, t = width if isinstance(width, tuple) else (width, width)
    g.quad(
        (x - nx * w, d, z - nz * w),
        (u - nx * t, d, v - nz * t),
        (u + nx * t, d, v + nz * t),
        (x + nx * w, d, z + nz * w),
        col,
    )


def disc(g, d, x, z, r, col, rim=0, aspect=1.0, angle=0.0, n=20):
    def p(i, rad):
        a = i * tau / n
        u, v = rad * cos(a), rad * sin(a) * aspect
        return x + u * cos(angle) - v * sin(angle), d, z + u * sin(angle) + v * cos(angle)

    for i in range(n):
        a, b = p(i, r), p(i + 1, r)
        if rim:
            g.quad(a, b, p(i + 1, r - rim), p(i, r - rim), col)
        else:
            g.mesh("solid").tri(g.p(x, d, z), g.p(*a), g.p(*b), col)


def sport_relief(g, badminton):
    """Two original sports pictograms on the blank stone piers between doors."""
    h = 6.342
    g.box(0, 0.417, h - 1.187, 2.408, 0.089, 2.374, 0x8CA2A6, "metal")
    g.panel(0, 0.467, h - 1.148, 2.337, 2.296, 0xCED3D0, upper=0xE3E4DB)
    g.panel(0, 0.474, h - 1.102, 2.324, 0.051, CYAN)
    disc(g, 0.476, 0, h + 0.014, 1.01, 0x92B1B6, 0.021, n=40)

    def line(a, b, w, col=NAVY, layer=0.492):
        stroke(g, layer, (a[0], h + a[1]), (b[0], h + b[1]), w, col)

    if badminton:
        # A forehand in extension and a small, inclined oval racket.
        disc(g, 0.492, 0.127, h + 0.442, 0.127, NAVY, n=14)
        line((0.014, 0.28), (-0.247, -0.146), (0.228, 0.159))
        line((-0.039, 0.227), (-0.382, 0.123), (0.103, 0.072))
        line((-0.38, 0.122), (-0.625, 0.235), (0.083, 0.041))
        line((0.038, 0.226), (0.396, 0.177), (0.117, 0.081))
        line((0.37, 0.177), (0.556, 0.32), (0.081, 0.057))
        line((0.523, 0.291), (0.708, 0.481), 0.035)
        disc(g, 0.495, 0.751, h + 0.521, 0.104, NAVY, 0.024, 1.41, -0.78, 18)
        for j in (-1, 0, 1):
            k = 0.029 * j
            line((0.688 + k, 0.458 - k), (0.814 + k, 0.584 - k), 0.009, NAVY, 0.496)
            line((0.711 + k, 0.561 + k), (0.791 + k, 0.481 + k), 0.009, NAVY, 0.496)
        for x, z, r in (
            (0.371, 0.181, 0.047),
            (-0.379, 0.131, 0.044),
            (0.191, -0.201, 0.058),
            (-0.471, -0.476, 0.046),
            (0.239, -0.582, 0.039),
            (-0.202, -0.131, 0.084),
        ):
            disc(g, 0.494, x, h + z, r, NAVY, n=10)
        line((-0.193, -0.125), (0.216, -0.207), (0.155, 0.123))
        line((0.172, -0.182), (0.252, -0.599), (0.117, 0.063))
        line((0.236, -0.585), (0.437, -0.597), (0.069, 0.029))
        line((-0.199, -0.127), (-0.49, -0.497), (0.151, 0.077))
        line((-0.466, -0.482), (-0.727, -0.389), (0.089, 0.043))
        line((0.373, 0.642), (0.525, 0.572), (0.151, 0.031), CYAN)
        disc(g, 0.495, 0.532, h + 0.565, 0.039, NAVY, n=9)
    else:
        # Basketball lay-up. The gold ball and the adjacent seam are drawn here.
        disc(g, 0.492, -0.063, h + 0.35, 0.128, NAVY, n=14)
        line((-0.089, 0.203), (0.108, -0.233), (0.231, 0.16))
        line((-0.046, 0.178), (0.231, 0.365), (0.134, 0.077))
        line((0.212, 0.341), (0.274, 0.645), (0.09, 0.052))
        line((-0.112, 0.141), (-0.445, 0.333), (0.13, 0.082))
        line((-0.412, 0.313), (-0.422, 0.62), (0.082, 0.054))
        line((0.106, -0.2), (0.476, -0.099), (0.168, 0.134))
        line((0.448, -0.081), (0.663, -0.4), (0.132, 0.065))
        line((0.077, -0.199), (-0.069, -0.582), (0.159, 0.111))
        line((-0.024, -0.549), (-0.436, -0.537), (0.105, 0.052))
        disc(g, 0.497, 0.262, h + 0.792, 0.157, 0xD1893F)
        for x, z, r in (
            (-0.423, 0.325, 0.044),
            (0.222, 0.352, 0.048),
            (0.459, -0.094, 0.067),
            (-0.052, -0.557, 0.061),
            (0.094, -0.196, 0.092),
        ):
            disc(g, 0.494, x, h + z, r, NAVY, n=10)
        for i in range(4):
            for sign in (-1, 1):

                def arc(j):
                    a = (j - 2) * 0.5
                    return 0.262 + sign * (0.101 - 0.063 * (1 - a * a)), 0.792 + 0.112 * a

                line(arc(i), arc(i + 1), 0.012, 0x8B592F, 0.503)
        line((0.113, 0.792), (0.411, 0.792), 0.013, 0x8B592F, 0.502)
        line((0.262, 0.639), (0.262, 0.945), 0.012, 0x8B592F, 0.502)
    for i in range(2):
        line(
            (-0.774 + i * 0.047, -0.047 - i * 0.131), (-0.453, -0.024 - i * 0.131), (0.014, 0.059), CYAN
        )


def doormat(g, w, d, h, trim):
    """Level, flush threshold. It never increases a step's physical height."""
    g.tiletop(0, d, h, w, 0.68, SLATE)
    for x in centres(round(w / 0.121), 0.117):
        g.tiletop(x, d, h + 0.003, 0.04, 0.631, 0x7B898A)
    for side in (-1, 1):
        g.tiletop(0, d + side * 0.349, h + 0.002, w + 0.042, 0.025, trim, "metal")


def gym_portal(g, w, floor):
    side = min(w * 0.235, 2.54)
    edge = w * 0.5 - side
    for s in (-1, 1):
        mid = s * (edge + side * 0.5)
        for dx in (-side * 0.25, side * 0.25):
            x = mid + dx
            g.panel(x, 0.152, floor + 0.202, side * 0.5 - 0.094, 0.904, 0x2A485B, "window", 0x436073)
            g.panel(x, 0.152, floor + 1.213, side * 0.5 - 0.094, 1.5, 0x32566A, "window", 0x6391A0)
            g.panel(x, 0.162, floor + 1.258, side * 0.5 - 0.141, 0.033, 0xBBD2CE, "window")
        g.panel(mid, 0.195, floor + 0.073, side - 0.092, 0.057, SLATE, "metal")
        g.box(s * (edge + 0.093), 0.221, floor + 0.044, 0.064, 0.091, 2.622, 0xC3CDD1, "metal")
        g.panel(s * (edge + 0.092), 0.273, floor + 0.254, 0.052, 1.907, CYAN, "metal")
        for h in (0.862, 1.421):
            g.box(mid - s * side * 0.312, 0.226, floor + h, 0.044, 0.113, 0.053, STAINLESS, "metal")
        g.panel(mid, 0.213, floor + 2.576, side - 0.117, 0.075, CYAN, "metal")
    g.box(0, 0.207, floor + 2.847, w - 0.033, 0.114, 0.081, SLATE, "metal")
    g.box(0, 0.23, floor + 2.866, 0.292, 0.122, 0.071, NAVY, "metal")
    doormat(g, edge * 2 - 0.261, 1.061, floor + 0.001, STAINLESS)


def bed(g, width, depth, ground, height, phase):
    top = ground + height
    for face, w, d in (
        (g, width, depth),
        (g.at(0, 0, pi / 2), depth, width),
        (g.at(0, 0, -pi / 2), depth, width),
    ):
        face.panel(0, d * 0.5 + 0.007, top - 0.26, w - 0.037, 0.058, 0x929690)
        face.panel(0, d * 0.5 + 0.082, top - 0.127, w + 0.089, 0.024, 0xA4A9A5)
        if d > 2.0 or w > 2.0:
            for dx in centres(max(1, round(w / 1.14) - 1), 1.083):
                face.panel(dx, d * 0.5 + 0.01, ground + 0.075, 0.014, height - 0.35, 0x9B9F9A)
    count = max(1, round(depth / 0.892))
    for i, v in enumerate(centres(count, (depth - 0.994) / max(1, count - 1))):
        angle = phase + 13.713 * i
        pos = g.p(0, v, top + 0.018)
        g.pack.place(
            "shrub",
            *pos,
            -g.angle + (pi if i % 2 else 0),
            width * 0.34,
            0.422 + 0.039 * cos(angle),
            0.391,
        )


def gym_planting(g):
    # Repeat the landing offsets of sports.entry(). Original planters have
    # collision. Masked foliage remains entirely inside their granite rims.
    for s in (-1, 1):
        for k in range(3):
            bed(g.at(28.33 * s, 104.0 - 8.43 * k), 2.89, 6.49, 0.055, 0.68, k)
            y = 80.82 - 6.24 * k
            z = 0.055 + 1.44 * k
            bed(g.at(s * 7.18, y - 2.67), 1.96, 2.84, z, 1.76, k)
            if k < 2:
                bed(g.at(s * 7.18, y - 5.31), 1.96, 1.71, z + 0.81, 1.25, k + 1)
            for i in range(3):
                bed(g.at(s * 22.84, y - 0.87 - i * 1.68), 1.79, 1.64, z + 0.48 * i, 1.04, i)
            if k < 2:
                bed(g.at(s * 22.84, y - 5.61), 1.79, 1.11, z + 1.44, 0.91, k)


def gym(g):
    south = g.at(0, 60)
    for s in (-1, 1):
        sport_relief(south.at(7.245 * s, 0), s > 0)
        for x in (s * 7.245, s * 20.644):
            width = 4.257 if abs(x) < 10 else 2.084
            for h in (4.921, 5.732, 6.543, 7.354, 8.165):
                south.panel(x, 0.391, h, width, 0.023, 0x89979C)
            south.panel(x, 0.394, 4.775, width, 0.036, STAINLESS, "metal")
        for i in range(4):
            south.panel(s * (26.13 + i * 1.392), 0.795, 0.078, 0.026, 16.31, 0x9DA7AD)
        for x in (25.78, 27.46, 29.14, 30.82):
            south.panel(s * x, 0.804, 1.12, 1.591, 0.461, SLATE, "metal")
            for j in range(4):
                south.panel(s * x, 0.816, 1.147 + 0.113 * j, 1.559, 0.043, STAINLESS, "metal")
    # Keep the side leaf details and all threshold strips out of the clear span.
    for centre in (-14.49, 0, 14.49):
        gym_portal(south.at(centre, 0), 10.2, 4.375)
        for d, h in ((74.974, 1.495), (68.734, 2.935)):
            for k in range(3):
                g.tiletop(centre, d - 0.126 * k, h + 0.001, 10.11, 0.044, 0xA39D8A)
        for x in centres(9, 1.083):
            g.tiletop(centre + x, 81.195, 0.055, 1.063, 0.21, 0x747B7C, "metal")
            for u in centres(8, 0.133):
                g.tiletop(centre + x + u, 81.195, 0.058, 0.066, 0.139, 0x394854, "metal")
    for x in centres(8, 5.29):
        south.tiletop(x, 1.786, 8.304, 5.094, 2.61, 0xA2ACAC, down=True)
        south.tiletop(x, 4.517, 8.302, 5.094, 0.887, 0x86959E, down=True)
        south.panel(x, 5.411, 8.374, 5.248, 0.118, NAVY, "metal")
        south.panel(x, 5.414, 8.492, 5.248, 0.031, CYAN, "metal")
    for s in (-1, 1):
        for d in (23.0, -45.0):
            p = g.at(s * 36.6, d, s * pi / 2)
            gym_portal(p, 7.2, 0.055)
            for x in (-4.25, 4.25):
                p.panel(x, 0.704, 0.113, 0.407, 0.382, SLATE, "metal")
                p.panel(x, 0.707, 0.515, 0.411, 0.057, CYAN, "metal")
                p.panel(x, 0.704, 3.491, 0.419, 0.243, 0x718B95, "metal")
            # The access road passes closest to the training hall's east
            # apron. Stop short of the existing paint at all four side doors.
            for k in range(1, 5):
                p.tiletop(0, 1.357 * k, 0.052, 9.659, 0.022, 0x908F8D)
            for x in (-3.49, -2.075, 2.075, 3.49):
                p.tiletop(x, 2.828, 0.051, 0.032, 5.51, 0x8B8D87)
            p.tiletop(0, 5.619, 0.051, 9.647, 0.061, 0x89908E)
    gym_portal(g.at(0, -63, pi), 7.6, 0.055)
    gym_planting(g)


def track_gate(g):
    # Face the gate from the dormitory path. Leave its existing atlas sign
    # visible at d=.32 and the full ground-level passage open.
    for x in (-4.9, 4.9):
        for face in (g, g.at(0, 0, pi)):
            face.panel(x, 0.266, 0.105, 0.521, 0.537, SLATE, "metal")
            face.panel(x, 0.268, 0.653, 0.521, 0.054, STAINLESS, "metal")
            face.panel(x, 0.266, 0.742, 0.404, 2.131, 0xADBDBD)
            face.panel(x, 0.271, 0.768, 0.123, 2.037, NAVY, "metal")
            for h in (1.928, 2.116, 2.304):
                stroke(face, 0.276, (x - 0.118, h), (x + 0.118, h + 0.098), 0.081, CYAN)
            face.panel(x, 0.267, 2.915, 0.519, 0.416, NAVY, "metal")
            face.panel(x, 0.269, 3.341, 0.518, 0.076, 0xE2B067, "metal")
        for s in (-1, 1):
            q = g.at(x + s * 0.265, 0, s * pi * 0.5)
            q.panel(0, 0.004, 0.114, 0.506, 0.536, SLATE, "metal")
            q.panel(0, 0.004, 2.912, 0.501, 0.431, NAVY, "metal")
        g.tiletop(x, 0, 0.016, 0.842, 1.03, 0x9C9992)
    for x in centres(8, 1.119):
        g.tiletop(x, 0, 3.455, 1.089, 0.539, 0x5C727D, "metal", True)
        g.tiletop(x, 0, 3.451, 0.649, 0.088, 0xF0DFBA, "glow", True)
    # A strip of sports colours and brass timing marks flush with the paving.
    for sign in (-1, 1):
        for x, w, col in ((3.817, 0.154, NAVY), (3.551, 0.058, 0xB3946A)):
            g.tiletop(sign * x, 2.685, 0.065, w, 12.27, col)
        for k in range(13):
            w = 0.435 if k % 4 == 0 else 0.244
            g.tiletop(sign * (3.488 - w / 2), 8.366 - k * 0.98, 0.068, w, 0.061, 0xA38F6B)
        for k in range(3):
            d = 1.156 + 0.423 * k
            x = sign * 2.622
            w = 0.414
            for s in (-1, 1):
                a, b = sorted((x, x + s * w))
                da, db = (d, d + 0.213) if s > 0 else (d + 0.213, d)
                g.quad(
                    (a, da + 0.094, 0.067),
                    (b, db + 0.094, 0.067),
                    (b, db, 0.067),
                    (a, da, 0.067),
                    NAVY if k == 0 else CYAN,
                )


def track_stand(g):
    # Finish the real front of each riser. The marked access stairs retain
    # the full 1.48 m nosing width and the original height of every step.
    for i in range(7):
        u, h = -49.22 - 0.911 * i, 0.356 + 0.303 * i
        riser = g.at(u + 0.456, 0, pi / 2)
        for row in range(-7, 8):
            x = row * 9.8
            riser.panel(x, 0.002, h - 0.227, 1.48, 0.074, 0x747F7F)
            if i in (0, 3, 6):
                riser.panel(x, 0.004, h - 0.215, 0.415, 0.046, 0xF0CF8A, "glow")
            for d in (-0.114, -0.314):
                riser.tiletop(x, d, h + 0.006, 1.473, 0.032, 0x858784)
        for bank in range(-7, 7):
            x = (bank + 0.5) * 9.8
            riser.panel(
                x, 0.003, h - 0.116, 8.126, 0.049, 0x7B94A3 if bank not in (-1, 0) else 0xBC925D
            )
    rear = g.at(-56.5, 0, pi / 2)
    for s in (-1, 1):
        p = rear if s > 0 else rear.at(0, 0, pi)
        for i, x in enumerate(centres(42, 3.31)):
            p.panel(x, 0.121, 2.378, 3.275, 0.778, 0x8FA5AC if i % 3 else 0x9FB1B4)
            p.panel(x, 0.128, 3.167, 3.268, 0.095, 0x3E6379, "metal")
            if s < 0:
                p.panel(x, 0.122, 0.201, 3.281, 0.401, 0x728892)
                p.panel(x, 0.124, 1.449, 3.294, 0.028, 0x829499)
                p.panel(x, 0.123, 2.301, 3.294, 0.043, 0x829499)
    # Stay inside the covered zone and below the existing corrugated roof.
    fascia = g.at(-48.82, 0, pi / 2)
    for x in centres(6, 7.59):
        for d in (-5.962, -2.551):
            z = 6.659 if d < -4 else 6.817
            fascia.box(x, d, z, 6.83, 0.331, 0.139, SLATE, "metal")
            fascia.tiletop(x, d, z - 0.004, 6.227, 0.182, 0xF1E4BE, "glow", True)
        if abs(x) > 7.2:
            fascia.panel(x, 0.103, 6.724, 7.455, 0.247, 0xCFD9D7, "metal")
            fascia.panel(x, 0.109, 6.749, 7.441, 0.041, NAVY, "metal")
    # Fill the underside of the existing cantilever with a light triangular
    # steel web. Every member remains in the covered part above the walk.
    for v in centres(7, 7.59):
        steel = g.mesh("metal")
        for k in range(4):

            def node(j):
                distance = 2.615 + 0.626 * j
                z = 4.81 + distance * 2.04 / 5.16 if j % 2 == 0 else 6.58 + distance * 0.28 / 7.53
                return g.p(-56.0 + distance, v, z)

            steel.rod(node(k), node(k + 1), 0.047, STAINLESS, sides=5, cap=False)
    for sign in (-1, 1):
        for k in range(4):
            x = sign * (8.64 + 3.822 * k)
            fascia.panel(x, 0.117, 6.799, 2.353, 0.135, 0x3B5960, "metal")
            for j in range(3):
                fascia.panel(x, 0.123, 6.807 + 0.044 * j, 2.328, 0.022, STAINLESS, "metal")
    # Painted bands on each mast, plus an aluminium service panel.
    for s in (-1, 1):
        for v in (-54.5, 54.5):
            p = g.at(s * 47.35, v, -s * pi / 2)
            for k in range(12):
                a, b = k * tau / 12, (k + 1) * tau / 12
                for z, h, col in (
                    (0.147, 0.347, SLATE),
                    (0.551, 0.126, 0xE9C978),
                    (0.732, 0.126, 0x313F47),
                ):
                    r = 0.2035
                    x, y = r * cos(a), -r * sin(a)
                    u, w = r * cos(b), -r * sin(b)
                    p.quad((x, y, z), (u, w, z), (u, w, z + h), (x, y, z + h), col, "metal")
            p.panel(0, 0.193, 1.283, 0.181, 0.357, SLATE, "metal")
            p.panel(0, 0.198, 1.311, 0.134, 0.294, STAINLESS, "metal")


def field_fence(g):
    # Existing rail end posts and two small coloured panels on the sections
    # flanking the entrance. Preserve the entire gap between v=16.75 and 30.5.
    for a, b in ((-61.0, 16.75), (30.5, 60.0)):
        n = round((b - a) / 3)
        for k in range(n + 1):
            post = g.at(55.2, a + (b - a) * k / n, pi / 2)
            post.box(0, 0, 0.079, 0.102, 0.118, 0.156, SLATE, "metal")
            if k in (0, n):
                post.panel(0, 0.059, 0.921, 0.092, 0.219, 0xDBA150, "metal")
                post.panel(0, 0.059, 1.168, 0.092, 0.047, 0xE9DCC2, "metal")
            for z in (0.24, 0.79, 1.28):
                post.panel(0, 0.059, z - 0.046, 0.091, 0.089, STAINLESS, "metal")
        x = b - 0.5 * (b - a) / n if a < 0 else a + 0.5 * (b - a) / n
        for side in (-1, 1):
            p = g.at(55.2, x, side * pi / 2)
            p.panel(0, 0.048, 0.287, 2.63, 0.91, NAVY, upper=0x316681)
            for sign in (-1, 1):
                p.panel(sign * 1.276, 0.051, 0.296, 0.031, 0.884, PEARL)
            for k in range(4):
                stroke(
                    p,
                    0.052,
                    (-1.128, 0.431 + 0.129 * k),
                    (-0.089, 0.519 + 0.129 * k),
                    (0.008, 0.052),
                    0x64AFAF,
                )
            disc(p, 0.055, 0.495, 1.029, 0.061, PEARL, n=12)
            for h, j, w in [
                ((0.466, 0.937), (0.246, 0.72), 0.106),
                ((0.394, 0.905), (0.681, 0.802), 0.046),
                ((0.679, 0.807), (0.823, 0.906), 0.038),
                ((0.453, 0.918), (0.238, 0.974), 0.052),
                ((0.261, 0.978), (0.057, 0.847), 0.036),
                ((0.264, 0.739), (0.59, 0.679), 0.072),
                ((0.58, 0.699), (0.671, 0.392), 0.057),
                ((0.267, 0.731), (0.069, 0.496), 0.061),
                ((0.084, 0.501), (-0.194, 0.567), 0.048),
            ]:
                stroke(p, 0.056, h, j, w, 0xEADFC0)
            p.panel(0, 0.049, 0.298, 2.591, 0.039, 0xDBA150)


def stand_backdrop(pack):
    """Shallow relief on the existing eastern face of Jianshanyuan by the stand.

    Its shipped dorm UV interval is .5..6.5 by 0..2 on the 4 x 3 bay atlas.
    Keep all finishes above the ground-floor circulation and below the coping.
    """
    x0, z0, x1, z1 = -2588.19, 615.0, -2576.14, 700.92
    width = hypot(x1 - x0, z1 - z0)
    pitch = width / 24
    g = Face(pack, (x0 + x1) * 0.5, (z0 + z1) * 0.5, pi * 0.5 + atan2(x1 - x0, z1 - z0), (x1, z1))
    for j in range(5):
        h = 3.16 + j * 3.28
        g.box(0, 0.084, h - 0.098, width - 0.116, 0.197, 0.146, 0xCCC9C1)
        g.panel(0, 0.188, h - 0.039, width - 0.142, 0.058, 0xE1DED3)
        g.panel(0, 0.015, h - 0.169, width - 0.217, 0.063, 0x888782)
        g.box(0, 0.074, h + 1.246, width - 0.299, 0.102, 0.063, 0x4B5659)
    for x in centres(23, pitch):
        g.box(x, 0.051, 3.119, 0.175, 0.118, 15.969, 0xD6D4C9)
        g.panel(x, 0.118, 3.126, 0.103, 15.942, 0xE3E2D8)
    for i, x in enumerate(centres(24, pitch)):
        for k in range(1, 6):
            h = 3.28 * k - 0.12
            g.panel(x, 0.039, h + 0.382, pitch - 0.354, 0.067, 0xA6A49E)
            if (i + 2 * k) % 5 == 0:
                # Aluminium air conditioner grille at the atlas compressor.
                u = x - pitch * 0.242
                g.box(u, 0.074, h + 0.514, 0.722, 0.166, 0.573, 0xC7CBC9)
                for l in range(5):
                    g.panel(u, 0.162, h + 0.568 + 0.101 * l, 0.606, 0.041, 0x74848B)


def library_door(g, width, h0, height):
    # The game mounts a dynamic door label between h=2.855 and 3.50 over the
    # central pair. Keep this rectangle completely free, even at the north door.
    span = width / 6
    for k, x in enumerate(centres(6, span)):
        w = span - 0.118
        floor = h0 + 0.223
        g.panel(x, 0.047, floor, w, 1.851, 0x214351, "window", 0x456773)
        if k not in (2, 3):
            g.panel(x, 0.052, h0 + 2.137, w, height * 0.719 - 2.137, 0x456773, "window", 0x304F59)
        # Two thin etched lines and a repeating hooked border recall the
        # geometric bronze fret on the ding in the south court.
        g.panel(x, 0.064, h0 + 1.107, w - 0.023, 0.135, 0x91A4A2, "window")
        g.panel(x, 0.067, h0 + 1.283, w - 0.048, 0.028, BRONZE, "metal")
        for dx in centres(4, 0.263):
            mid = x + dx
            for s in (-1, 1):
                g.panel(mid + 0.042 * s, 0.073, h0 + 1.163, 0.063, 0.021, 0xC5C5AF, "metal")
                g.panel(mid + 0.076 * s, 0.073, h0 + 1.143, 0.017, 0.065, 0xC5C5AF, "metal")
        g.panel(x, 0.056, h0 + 0.082, w, 0.064, BRONZE, "metal")
        g.panel(x, 0.058, h0 + 0.154, w, 0.029, STAINLESS, "metal")
    for sign in (-1, 1):
        for h in (h0 + 0.91, h0 + 1.499):
            g.box(0.175 * sign, 0.114, h, 0.083, 0.107, 0.074, BRONZE, "metal")
        g.panel(sign * 0.175, 0.221, h0 + 0.947, 0.023, 0.556, 0xCCB47F, "metal")
        g.box(sign * 1.352, 0.096, h0 + 0.087, 0.069, 0.079, height - 0.173, 0xA79875, "metal")
    # The short north flight has no landing for a grille.
    if height > 3.7:
        doormat(g, 4.938, 0.902, 0.688, BRONZE)


def library(g):
    library_door(g.at(0, 18.049), 8.12, 0.697, 3.84)
    library_door(g.at(0, -22.61, pi), 8.15, 0.679, 3.4)
    # Ashlar joints in the granite on the existing 68.3 cm high forecourt.
    for x in centres(19, 1.934):
        g.tiletop(x, 25.95, 0.687, 0.016, 16.637, 0xACA99F)
    for d in centres(11, 1.44):
        g.tiletop(0, 25.94 + d, 0.688, 39.048, 0.023, 0xAFAFA8)
    for s in (-1, 1):
        for x in (2.642, 4.724):
            g.tiletop(s * x, 27.438, 0.692, 0.098, 13.228, 0x8A8981)
            g.tiletop(s * (x + 0.092), 27.438, 0.693, 0.037, 13.219, 0xB89A63, "metal")
        # An original key-fret design in the corner of each floor band.
        for d in (23.421, 32.415):
            for i in range(3):
                x = s * (2.827 + i * 0.543)
                g.tiletop(x + s * 0.186, d, 0.694, 0.426, 0.052, 0x887756)
                g.tiletop(x + s * 0.372, d - 0.176, 0.694, 0.053, 0.343, 0x887756)
                g.tiletop(x + s * 0.256, d - 0.354, 0.694, 0.282, 0.049, 0x887756)
                g.tiletop(x + s * 0.142, d - 0.235, 0.694, 0.053, 0.233, 0x887756)
        # Shallow shadow lines on the existing lower spandrels of the portico.
        for x in (6.145, 10.21, 14.274):
            for h in (4.84, 8.248, 12.125):
                g.panel(s * x, 18.013, h, 2.715, 0.042, 0x878880)
    treads(g.at(0, 34.29), 38.944, 2.89, 0.683, 5, 32)
    treads(g.at(0, -22.27, pi), 16.403, 2.61, 0.681, 5, 12)


def gate(g):
    """Warm ceramic variations, joints and rain marks on the former south gate."""
    for s in (-1, 1):
        block = g.at(s * 9.58, 0)
        front, back = block.at(0, 2.901), block.at(0, -2.901, pi)
        for face in (front, back):
            face.panel(0, 0.018, 0.105, 5.719, 0.321, 0xA89580, upper=0xBFAE95)
            for x in centres(7, 0.791):
                face.panel(x, 0.025, 0.109, 0.015, 0.313, 0x8F806F)
        # Pick individual ceramic tiles between the actual 54 x 94 mortar
        # lines on the south face. Keep the mottling small and close in value.
        rand = Random(219 + s)
        dx, dz = 5.70 / 54, 7.268 / 94
        for row in range(1, 94):
            z = 0.498 + dz * row
            for k in rand.sample(range(1, 54), 3):
                x = (k - 27) * dx
                c = rand.choice((0x996049, 0x89523B, 0x935941, 0x9D6348, 0x804E3C))
                front.panel(x, 0.026, z - 0.031, 0.094, 0.062, c)
        for row in range(1, 94):
            back.panel(0, 0.015, 0.498 + row * dz, 5.684, 0.008, 0x804D39)
        for x in centres(54, dx):
            back.panel(x, 0.016, 0.511, 0.007, 7.233, 0x83503D)
        # Keep the existing black lettering and the full gold motto in front.
        for i in range(11):
            x = -2.458 + i * 0.483
            drop = 0.179 + 0.269 * (1 + sin(i * 12.91 + s * 2.29))
            front.panel(
                x, 0.037, 7.741 - drop, 0.073 + 0.044 * sin(i * 2.53), drop, 0x935B43, upper=0x72422F
            )
        for face in (g, g.at(0, 0, pi)):
            x = s * 12.613
            for h in (0.483, 1.335, 2.187, 3.039, 3.891, 4.743, 5.595, 6.447, 7.299):
                face.panel(x, 3.961, h, 0.859, 0.016, 0xBBAC97)
            face.panel(x + s * 0.299, 3.962, 0.387, 0.041, 7.342, 0xD7C7AE)
            face.panel(x, 3.978, 0.122, 0.888, 0.133, 0xA18E76)
    # Slender water streaks in the stone lintel. They end inside the original
    # letter depth and cannot replace any faces of the inscription.
    for i, x in enumerate(centres(27, 0.468)):
        h = 0.263 + 0.471 * (1 + cos(i * 7.78))
        g.panel(x, 2.969, 7.833 - h, 0.044 + 0.019 * sin(i * 3.91), h, 0xA5A299, upper=0x888982)
    for s in (-1, 1):
        face = g if s == 1 else g.at(0, 0, pi)
        for x in centres(20, 1.268):
            face.panel(x, 3.975, 7.834, 0.014, 0.702, 0xBEAE95)
        face.panel(0, 3.976, 8.497, 25.985, 0.034, 0xC7BAA5)
    for x in (-3.216, 3.216):
        for d in (-2.585, 2.396):
            for i in range(4):
                pier = g.at(x, d, pi * 0.5 * i)
                depth = 0.429 if i % 2 == 0 else 0.396
                for j in range(1, 8):
                    pier.panel(0, depth, 0.376 + 0.643 * j, 0.748, 0.018, 0x938975)
                pier.panel(0, depth, 5.618, 0.754, 0.052, 0x928773)
    booth = g.at(6.689, 0.075, -pi / 2)
    for x in (0.297, 1.415):
        booth.panel(x, 0.141, 0.355, 1.013, 1.547, 0x284556, "window", 0x50696C)
        booth.panel(x, 0.149, 1.189, 0.993, 0.064, 0x9FB7B5, "window")
        booth.panel(x, 0.149, 1.285, 0.993, 0.013, 0xB6C7BB, "window")
    for k in range(6):
        booth.panel(-2.401, 0.149, 0.913 + 0.073 * k, 0.334, 0.032, 0x514F4B, "metal")
    booth.panel(-2.401, 0.157, 1.498, 0.274, 0.132, 0x326060, "window")
    for x in (-4.845, 0, 4.845):
        for dx in (-0.71, -0.448, 0.448, 0.71):
            g.tiletop(x + dx, 0, 7.668, 0.021, 3.954, 0xA49A85, down=True)
        g.tiletop(x, -0.025, 7.663, 0.449, 1.394, 0x756D5D, "metal", True)


def bake(pack):
    gym(Face(pack, -1331.74, -5.35, radians(8.53)))
    track = Face(pack, -2514.71, 644.74, 0.133)
    track_gate(track.at(58, 23.5, pi / 2))
    track_stand(track)
    field_fence(track)
    stand_backdrop(pack)
    library(Face(pack, -2386.63, 381.03, radians(6.953)))
    gate(Face(pack, -1885.576, 393.448, radians(7.47)))
