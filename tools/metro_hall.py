"""Furniture and bespoke graphics for the two elevated stations.

All surfaces are in metres and use the same station-local frame as metro.py.
Keep the lane centres clear in the static asset. The UE runtime adds readers,
moving leaves and fare checks to all three lanes at each end of the hall.
"""

from math import pi, ceil
from itertools import pairwise
from metro_surfaces import AREAS, WIDTH, HEIGHT
from metro import PLATFORM as P, HALL as H, CENTRE as C, STAIR_MID as ST, WALKING, OUTER

STEEL = 0x92A6B0
CHROME = 0xC4CFD0
INK = 0x1A303F
BLUE = 0x264C62
DARK = 0x354E5D
BLACK = 0x11222B
WHITE = 0xF6F4E8
LED = 0xFFF6DF
JADE = 0x52FFBE
ORANGE = 0xEF7627
GOLD = 0xFFC550
GLASS = 0x77B5C2
SIDES = (-1, 1)


def art(f, key, x, z, y, w, h, plane="wall", col=0xFFFFFF):
    """Local +z faces the reader. On the floor, forward is -z."""
    a, b, c, d = AREAS[key]
    edge = 3
    u, U = (a + edge) / WIDTH, (a + c - edge) / WIDTH
    v, V = 1 - (b + edge) / HEIGHT, 1 - (b + d - edge) / HEIGHT
    corners = ((-1, -1), (1, -1), (1, 1), (-1, 1))
    if plane == "wall":
        verts = [f.pos(x + i * w * 0.5, z, y + j * h * 0.5) for i, j in corners]
    else:
        k = 1 if plane == "roof" else -1
        verts = [f.pos(x + i * w * 0.5, z + k * j * h * 0.5, y) for i, j in corners]
    mat = "metrotiles" if key in ("stone", "ceiling") else "metrohall"
    f.batch(mat).quad(*verts, col, (u, V, U, V, U, v, u, v))


def poster(f, key, x, z, y, w, h, lit=True):
    f.box(x, z, y, w + 0.108, 0.119, h + 0.108, INK)
    f.box(x, z + 0.051, y, w + 0.045, 0.043, h + 0.045, CHROME)
    art(f, key, x, z + 0.081, y, w, h)
    if lit:
        f.box(x, z + 0.058, y + h / 2 + 0.035, w + 0.007, 0.069, 0.016, LED, "glow")


def tiles(f, x0, x1, z0, z1, y, roof=False):
    x0, x1 = sorted((x0, x1))
    z0, z1 = sorted((z0, z1))
    n = max(1, round((x1 - x0) / (3.33 if roof else 2.42)))
    m = max(1, round((z1 - z0) / (3.32 if roof else 2.42)))
    w, d = (x1 - x0) / n, (z1 - z0) / m
    for i in range(n):
        for j in range(m):
            x, z = x0 + (i + 0.5) * w, z0 + (j + 0.5) * d
            art(f, "ceiling" if roof else "stone", x, z, y, w, d, "roof" if roof else "floor")


def gate_bank(f, s):
    # Local z > 0 is the paid side.  The central clear width is 3.33 m.
    g = f.relative(f.lateral(11.68, s), f.bridge, s * pi / 2)
    for side in SIDES:
        for u in (1.815, 2.957):
            x = side * u
            for h, w, d, t, c in [
                (0.087, 0.269, 1.91, 0.17, DARK),
                (0.525, 0.26, 1.889, 0.751, STEEL),
                (0.923, 0.29, 1.957, 0.154, INK),
                (1.034, 0.283, 1.956, 0.083, CHROME),
                (1.079, 0.261, 1.845, 0.029, BLACK),
            ]:
                g.box(x, 0, H + h, w, d, t, c)
            g.block(x, 0, 0.302, 1.971, H, 1.12)
            for k in SIDES:
                g.box(x + k * 0.132, 0, H + 0.715, 0.012, 1.91, 0.048, ORANGE)
                g.box(x + k * 0.132, 0, H + 0.298, 0.014, 1.482, 0.185, DARK)
                g.box(x + k * 0.138, 0, H + 0.598, 0.029, 0.114, 0.797, INK)
                g.box(x + k * 0.139, 0.042, H + 0.585, 0.023, 0.54, 0.647, GLASS, "glass")
                g.box(x + k * 0.144, 0.042, H + 0.89, 0.025, 0.55, 0.034, 0x6DD9DB)
                # A reader sits above the direction indicator at both ends.
                end = g.relative(x, 0.951 * k, 0 if k == 1 else pi)
                ok = k == side
                end.box(0, 0.009, H + 0.729, 0.216, 0.063, 0.274, INK)
                art(end, "arrows" if ok else "stop", 0, 0.048, H + 0.729, 0.194, 0.194)
                end.box(0, 0.019, H + 0.93, 0.256, 0.038, 0.047, JADE if ok else 0xFF685A, "glow")
                end.box(0, -0.283, H + 1.105, 0.238, 0.331, 0.048, DARK)
                art(end, "tap", 0, -0.283, H + 1.134, 0.218, 0.235, "floor")
                end.box(0, -0.062, H + 1.106, 0.192, 0.04, 0.018, JADE if ok else 0xFDA173, "glow")
                for j in range(3):
                    end.box(0, 0.002, H + 0.239 + j * 0.056, 0.15, 0.02, 0.025, BLACK)
        # Paid-side signs read exit on the right, entry on the left.
        p = g.relative(side * 2.383, 0, 0 if side > 0 else pi)
        for j in (-1, 1):
            a = p.relative(0, j * 2.03)
            art(a, "floor_out" if side > 0 else "floor_in", 0, 0, H + 0.04, 0.589, 0.71, "floor")
        for j in SIDES:
            g.box(
                side * 2.383,
                1.16 * j,
                H + 0.022,
                0.802,
                0.049,
                0.033,
                0xF2C051 if side > 0 else 0x3EAAA8,
            )
        g.box(side * 2.379, 0, H + 3.21, 1.025, 0.165, 0.668, INK)
        for k in SIDES:
            r = g.relative(side * 2.379, 0, 0 if k > 0 else pi)
            art(r, "way_out" if side > 0 else "way_in", 0, 0.094, H + 3.21, 0.968, 0.58)
        g.box(side * 2.964, 0, H + 3.279, 0.133, 0.191, 0.83, DARK)
        g.box(side * 2.916, 0, H + 2.907, 0.067, 0.227, 0.097, JADE, "glow")
        # Glass panels return to the bridge wall, leaving the whole lane clear.
        g.tube_rail((side * 3.054, -2.31, H), (side * 3.054, 2.31, H), 1.185, 1.61, True)
        g.block(side * 3.054, 0, 0.108, 4.62, H, 1.19)
    key = ("exit_nuist" if f.nuist else "exit_west") if s < 0 else "exit_east"
    g.box(0, 0, H + 3.204, 3.677, 0.178, 0.751, INK)
    g.box(0, 0, H + 2.831, 3.49, 0.073, 0.022, LED, "glow")
    art(g, key, 0, 0.099, H + 3.205, 3.55, 0.71)
    art(g.relative(0, 0, pi), "entrance", 0, 0.099, H + 3.205, 3.55, 0.71)
    for k in SIDES:
        g.box(k * 1.774, 0, H + 3.643, 0.059, 0.118, 0.219, STEEL)
        art(
            g.relative(k * 0.855, k * 1.761, 0 if k > 0 else pi),
            "bag",
            0,
            0,
            H + 0.041,
            0.612,
            0.695,
            "floor",
        )


def ticket_machine(t, x):
    # Ticket collection slot, card reader and a recessed touch display.
    t.box(x, 0, H + 1.008, 0.958, 0.737, 2.012, CHROME)
    t.box(x, 0, H + 0.089, 0.966, 0.779, 0.17, DARK)
    t.box(x, 0.372, H + 1.457, 0.882, 0.044, 0.921, INK)
    t.box(x, 0.39, H + 1.909, 0.876, 0.081, 0.067, ORANGE)
    t.box(x, 0.396, H + 1.771, 0.65, 0.031, 0.04, JADE, "glow")
    art(t, "ticket", x - 0.091, 0.407, H + 1.391, 0.563, 0.559)
    t.box(x + 0.31, 0.399, H + 1.438, 0.144, 0.052, 0.234, DARK)
    art(t, "tap", x + 0.31, 0.441, H + 1.441, 0.137, 0.157)
    t.box(x, 0.431, H + 1.006, 0.922, 0.203, 0.064, DARK)
    t.box(x, 0.478, H + 1.04, 0.87, 0.07, 0.021, STEEL)
    t.box(x, 0.381, H + 0.688, 0.777, 0.039, 0.49, STEEL)
    t.box(x - 0.089, 0.401, H + 0.68, 0.489, 0.041, 0.148, INK)
    t.box(x - 0.089, 0.423, H + 0.748, 0.425, 0.035, 0.026, JADE, "glow")
    t.box(x - 0.089, 0.45, H + 0.596, 0.487, 0.136, 0.049, DARK)
    t.box(x + 0.252, 0.403, H + 0.681, 0.133, 0.048, 0.173, DARK)
    for j in range(4):
        t.box(x, 0.375, H + 0.251 + j * 0.029, 0.664, 0.027, 0.012, DARK)


def ticket_office(f, s):
    # Unpaid side along the south bridge wall; no machine on the stair landing.
    t = f.relative(f.lateral(19.41, s), f.bridge + 2.71, pi)
    t.box(0, -0.344, H + 1.342, 3.367, 0.092, 2.702, BLUE)
    t.block(0, 0.079, 3.38, 0.965, H, 2.8)
    for i in (-1, 0, 1):
        ticket_machine(t, i * 1.042)
    for j in SIDES:
        t.box(j * 1.641, 0.045, H + 1.067, 0.095, 0.899, 2.141, INK)
    t.box(0, 0.081, H + 2.073, 3.366, 0.988, 0.123, BLUE)
    t.box(0, 0.485, H + 2.003, 3.15, 0.082, 0.036, LED, "glow")
    poster(t, "sales", 0, 0.42, H + 2.485, 3.179, 0.683)
    t.tactile(0, 1.031, 3.239, 0.264, H + 0.012, True)
    # The opposite window carries an illuminated exhibition board.
    a = f.relative(f.lateral(19.41, s), f.bridge - 3.004)
    poster(a, "welcome" if s < 0 and f.nuist else "travel", 0, 0, H + 1.583, 3.301, 1.652)
    a.block(0, 0, 3.451, 0.175, H, 2.442)
    for x in SIDES:
        a.box(x * 1.47, 0, H + 0.425, 0.149, 0.175, 0.85, STEEL)
        a.box(x * 1.47, 0, H + 0.086, 0.289, 0.271, 0.17, DARK)


def service(f):
    # Freestanding service island with counters and wrap-around clerestory.
    b = f.bridge
    k = f.relative(C, b + 6.37, pi)
    k.block(0, 0, 4.506, 2.751, H, 2.902)
    for y, w, d, h, c in [
        (0.09, 4.229, 2.489, 0.18, DARK),
        (0.58, 4.25, 2.484, 0.84, BLUE),
        (0.956, 4.273, 2.503, 0.093, ORANGE),
        (1.05, 4.505, 2.759, 0.132, CHROME),
        (2.491, 4.36, 2.61, 0.224, DARK),
        (2.66, 4.549, 2.816, 0.199, BLUE),
        (2.802, 4.476, 2.701, 0.114, STEEL),
    ]:
        k.box(0, 0, H + y, w, d, h, c)
    k.box(0, -1.167, H + 1.756, 4.055, 0.06, 1.327, GLASS, "glass")
    for j in SIDES:
        k.box(j * 2.028, 0, H + 1.756, 0.045, 2.379, 1.327, GLASS, "glass")
        for sign in SIDES:
            k.box(j * 2.048, sign * 1.192, H + 1.79, 0.071, 0.078, 1.4, STEEL)
        k.box(j * 1.491, 1.155, H + 1.739, 1.069, 0.048, 1.28, GLASS, "glass")
        k.box(j * 0.949, 1.16, H + 1.737, 0.069, 0.058, 1.275, STEEL)
        k.box(j * 0.614, 0.422, H + 1.239, 0.09, 0.146, 0.294, DARK)
        k.box(j * 0.614, 0.422, H + 1.514, 0.672, 0.097, 0.417, INK)
        k.box(j * 0.614, 0.479, H + 1.573, 0.21, 0.026, 0.045, STEEL)
        k.box(j * 1.982, 0, H + 2.357, 0.112, 2.36, 0.056, LED, "glow")
        side = k.relative(j * 2.156, 0, -j * pi / 2)
        art(side, "information", 0, 0.044, H + 2.552, 0.97, 0.372)
        art(side, "alert", 0, 0.023, H + 0.623, 0.453, 0.453)
    k.box(0, 1.166, H + 2.304, 1.899, 0.049, 0.159, GLASS, "glass")
    k.box(0, 1.34, H + 2.475, 4.486, 0.149, 0.603, INK)
    art(k, "information", 0, 1.424, H + 2.46, 1.238, 0.55)
    for j in SIDES:
        k.box(j * 1.474, 1.418, H + 2.494, 1.114, 0.033, 0.06, JADE, "glow")
    k.box(0, 1.28, H + 1.932, 3.967, 0.05, 0.027, 0x809FA8)
    # Ticket assistance button on the counter. Bulletins beyond the island.
    k.rod((0.795, 0.957, H + 1.127), (0.795, 0.957, H + 1.178), 0.07, 0xFFB14A, sides=10, cap=True)
    for s in SIDES:
        a = f.relative(f.lateral(ST, s), b + 6.54, pi)
        poster(
            a,
            "welcome" if s == 1 and f.nuist else "cloud" if s < 0 else "radar",
            0,
            0,
            H + 1.58,
            3.486,
            1.741,
        )
        art(a.relative(0, 0, pi), "travel", 0, 0.083, H + 1.58, 3.479, 1.738)
        for j in SIDES:
            a.box(1.509 * j, 0, H + 0.381, 0.113, 0.139, 0.759, STEEL)
            a.box(1.509 * j, 0, H + 0.08, 0.411, 0.504, 0.144, DARK)
        a.block(0, 0, 3.636, 0.536, H, 2.534)
        # Both sides of the original route holders have readable station maps.
        for j in SIDES:
            m = f.relative(f.lateral(1.832, s), b - s * 6.19, -j * pi / 2)
            art(m, "nuist_map" if f.nuist else "xie_map", 0, 0.082, H + 1.33, 2.936, 1.149)
            m.box(0, 0.076, H + 0.735, 2.963, 0.043, 0.034, ORANGE)


def ceiling(f):
    # Cut the reflected ceiling plan around the actual holes of both stairs.
    a, b = f.half, f.bridge
    tiles(f, -14, 8.46, -a + 0.175, a - 0.175, H + 0.021)
    tiles(f, -9.767, 4.217, -a + 0.218, a - 0.218, 10.197, True)
    for s in SIDES:
        i, j = f.lateral(WALKING, s), f.lateral(8.438, s)
        for v, w in ((-a + 0.198, b - 16.82), (b - 3.19, a - 0.198)):
            tiles(f, i, j, v, w, 10.197, True)
        dest = f.left if s < 0 else f.right
        tiles(f, f.lateral(8.51, s), dest + s * 2.96, b - 3.108, b + 3.108, H + 0.008)
        tiles(f, f.lateral(8.51, s), dest + s * 2.96, b - 3.106, b + 3.106, H + 3.664, True)
        z = b + s * 2.31
        f.box(C, z, 10.062, 13.652, 0.394, 0.204, DARK)
        f.box(C, z, 9.95, 13.652, 0.118, 0.034, CHROME)
        for j in range(-2, 3):
            f.box(C + 2.345 * j, z, 9.918, 2.004, 0.204, 0.042, LED, "glow")
            f.box(C + 2.345 * j, z + 0.177 * s, 9.923, 2.217, 0.039, 0.045, 0x9CBBCC)
        # Recessed light clusters and return grilles over the concourse.
        for z in (b + 3.969, b + 9.421, b - 7.875, b - 13.28):
            x = C + s * 2.674
            for j in (-1, 1):
                f.box(x + j * 0.485, z, 10.133, 0.716, 1.176, 0.088, DARK)
                f.box(x + j * 0.485, z, 10.083, 0.629, 1.09, 0.036, LED, "glow")
            v = x + 1.345 * s
            f.box(v, z, 10.156, 0.81, 1.254, 0.064, BLUE)
            for i in range(6):
                f.box(v + 0.117 * (i - 2.5), z, 10.109, 0.048, 1.175, 0.047, STEEL)
    # Longitudinal conduits, hanging bars and lit piers below the tracks.
    for k in SIDES:
        x = C + k * 4.12
        for za, zb in ((-a + 17.029, b - 3.516), (b + 3.316, a - 17.029)):
            f.box(x, (za + zb) * 0.5, 10.056, 0.291, zb - za, 0.266, STEEL)
            f.box(x, (za + zb) * 0.5, 9.916, 0.199, zb - za, 0.035, DARK)
            for i in range(int((zb - za) / 3.018)):
                f.box(x, za + (i + 0.5) * 3.018, 9.878, 0.121, 2.62, 0.058, LED, "glow")
        for z in (-a + 21.45, a - 21.45):
            u = C + 3.84 * k
            f.block(u, z, 0.836, 0.811, H, 3.845)
            f.box(u, z, H + 1.883, 0.743, 0.722, 3.766, WHITE)
            for h, w, ht, col in [
                (0.196, 0.817, 0.39, DARK),
                (1.62, 0.777, 0.157, ORANGE),
                (1.778, 0.774, 0.112, DARK),
                (3.45, 0.898, 0.358, CHROME),
                (3.692, 1.297, 0.149, DARK),
            ]:
                f.box(u, z, H + h, w, w, ht, col)
            for j in SIDES:
                f.box(u + 0.378 * j, z, H + 2.47, 0.036, 0.176, 1.064, LED, "glow")
                m = f.relative(u, z, pi if j == -1 else 0)
                art(m, "alert" if j == 1 else "emergency", 0, 0.379, H + 1.089, 0.423, 0.423)
    for k in SIDES:
        z = k * (a - 17.063)
        g = f.relative(C, z, pi if k > 0 else 0)
        poster(g, "xie_line" if not f.nuist else "nuist_line", 0, 0.06, H + 2.968, 8.284, 0.754)
        for j in SIDES:
            poster(g, "radar" if j > 0 else "cloud", j * 3.246, 0.075, H + 1.516, 3.269, 1.654)


def stair_lighting(f, s):
    b = f.bridge
    x = f.lateral(ST, s)
    g = f.relative(x, b - 16.8)
    # Descending passengers can see the split between the two exits.
    g.box(0, 13.481, 9.896, 4.216, 0.187, 0.794, DARK)
    art(g.relative(0, 13.376, pi), "both", 0, 0, 9.896, 3.828, 0.665)
    g.box(0, 13.381, 9.486, 3.953, 0.115, 0.043, LED, "glow")
    for side in SIDES:
        u = 2.003 * side
        for (v, y), (w, k) in pairwise(((0, P), (5.97, 9.39), (7.62, 9.39), (13.59, H))):
            g.beam((u, v, y + 0.148), (u, w, k + 0.148), 0.041, 0.054, LED, "glow")
            g.beam((u, v, y + 0.968), (u, w, k + 0.968), 0.036, 0.036, ORANGE)
        m = g.relative(1.946 * side, -0.36, pi)
        m.box(0, 0, P + 0.65, 0.316, 0.167, 1.287, STEEL)
        m.box(0, 0, P + 1.28, 0.319, 0.181, 0.054, ORANGE)
        art(m, "down", 0, 0.091, P + 1, 0.29, 0.192)
        g.block(1.946 * side, -0.36, 0.326, 0.185, P, 1.31)
        for v in (-0.762, 6.771):
            art(
                g.relative(1.338 * side, v, pi),
                "caution",
                0,
                0,
                (P if v < 0 else 9.39) + 0.038,
                0.94,
                0.437,
                "floor",
            )
        art(g, "up", 1.222 * side, 14.731, H + 0.039, 0.971, 0.535, "floor")
    # Silver lining and orange light band on the outside of the second flight.
    q = f.relative(f.lateral(8.265, s), b - 9.93, s * pi / 2)
    q.box(0, 0, 10.711, 12.806, 0.093, 0.677, STEEL)
    q.box(0, 0.052, 10.633, 12.666, 0.019, 0.145, ORANGE)
    q.box(0, 0.053, 11.023, 12.739, 0.038, 0.053, LED, "glow")
    poster(q, "nuist_line" if f.nuist else "xie_line", -s * 2.105, 0.09, 11.624, 6.472, 0.876)


def platform(f, s):
    # Keep every one of the sixteen door gaps centred on the real car layout.
    b = f.bridge
    L = lambda u: f.lateral(u, s)
    doors = sorted(s * (k * 19.84 + off) for k in [-2, -1, 0, 1] for off in [-7.2, -2.4, 2.4, 7.2])
    limits = [-49.308] + [v + d for v in doors for d in (-1.134, 1.134)] + [49.308]
    for a, c in zip(limits[::2], limits[1::2]):
        n = ceil((c - a) / 3.724)
        for j in range(n):
            w = (c - a) / n
            u = L(1.642)
            v = a + (j + 0.5) * w
            m = f.relative(u, v, -s * pi / 2)
            m.block(0, 0, w, 0.161, P, 1.243)
            m.box(0, 0, P + 0.118, w, 0.15, 0.223, DARK)
            m.box(0, 0, P + 0.658, w, 0.028, 0.913, GLASS, "glass")
            m.box(0, 0, P + 1.157, w, 0.105, 0.123, INK)
            m.box(0, 0, P + 1.219, w, 0.143, 0.056, CHROME)
            m.box(0, 0, P + 0.872, w, 0.035, 0.061, ORANGE)
            for j2 in SIDES:
                m.box((w / 2 - 0.058) * j2, 0, P + 0.656, 0.11, 0.155, 1.18, STEEL)
                m.box((w / 2 - 0.125) * j2, 0, P + 1.155, 0.121, 0.129, 0.039, JADE, "glow")
            m.box(0, 0, P + 0.638, 0.339, 0.058, 0.835, INK)
            art(m, "alert", 0, 0.038, P + 0.717, 0.271, 0.271)
            m.box(0, 0.039, P + 0.443, 0.072, 0.042, 0.073, 0xFF5847)
    tiles(f, L(2.167), L(WALKING), -49.512, 49.512, P + 0.0065)
    for a, c in ((-49.512, b - 16.809), (b - 3.207, 49.512)):
        tiles(f, L(WALKING), L(8.413), a, c, P + 0.0065)
    for v in (-24.91, 13.134, 30.773):
        key = "nuist_line" if f.nuist else "xie_line"
        g = f.relative(L(8.045), v, s * pi / 2)
        if v > 25:
            poster(g, "cloud" if s < 0 else "radar", 0, 0.003, P + 2.023, 3.994, 1.861)
        elif v < 0:
            poster(g, key, 0, 0.006, P + 1.891, 5.816, 0.785)
        else:
            poster(g, "welcome" if f.nuist else "travel", 0, 0.003, P + 2.028, 3.828, 1.869)
    for v in (-35, -24.65, 14, 31):
        g = f.relative(L(7.637), v - 1.293, s * pi / 2)
        art(g, "seat", 0, 0.142, P + 0.739, 0.279, 0.246)
        for k in SIDES:
            g.box(1.288 * s + k * 1.599, 0.228, P + 0.564, 0.06, 0.084, 0.238, CHROME)
            g.box(1.288 * s + k * 1.599, 0.227, P + 0.688, 0.082, 0.474, 0.055, INK)
    # Next-stop and exit signs across the unobstructed lane approaching the stair.
    z = b - 13.428
    m = f.relative(L(3.092), z)
    m.box(0, 0, P + 3.259, 2.29, 0.147, 0.823, INK)
    art(m, "down", 0, 0.081, P + 3.263, 2.166, 0.738)
    art(m.relative(0, 0, pi), "north" if s == 1 else "south", 0, 0.081, P + 3.263, 2.166, 0.738)
    for j in SIDES:
        m.box(j * 0.849, 0, P + 4.186, 0.052, 0.055, 1.115, STEEL)
    m.box(0, 0, P + 2.856, 2.035, 0.169, 0.039, LED, "glow")
    # Suspended light strips with black louvres along the outer edge.
    for j in range(14):
        z = (j - 6.5) * 6
        u = L(6.508)
        f.box(u, z, 16.962, 0.47, 5.756, 0.141, DARK)
        f.box(u, z, 16.887, 0.224, 5.471, 0.038, LED, "glow")
        for k in SIDES:
            f.box(u + 0.176 * k, z, 16.874, 0.047, 5.634, 0.048, CHROME)
            f.box(u, z + k * 2.288, 17.451, 0.045, 0.057, 1.003, STEEL)


def furnish(f):
    ceiling(f)
    service(f)
    for s in SIDES:
        gate_bank(f, s)
        ticket_office(f, s)
        stair_lighting(f, s)
        platform(f, s)
