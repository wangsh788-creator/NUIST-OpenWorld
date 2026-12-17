"""Street-level fittings for the two radar buildings.

Local dimensions match Models/Landmarks/{weather,shangxian}.py. x points right
on the south elevation, d out from its face, h up. All distances are metres.
The input is the terrain pack only. Never add a blocker, a point of interest, a
font, a separate component or a new material here.
"""

from math import cos, sin, pi, radians, tau

STEEL = 0x929FA4
GRAPHITE = 0x39464D
SILL = 0xBEBDB6
BONE = 0xDAD9D2
GOLD = 0xB49A71


class Face:
    """Local frame retaining the existing landmark's material batches."""

    def __init__(self, pack, x, z, angle, tile=None):
        self.pack, self.x, self.z = pack, x, z
        self.tile = tile or (x, z)
        self.angle = angle
        self.c, self.s = cos(angle), sin(angle)

    def p(self, x, d, h):
        return self.x + x * self.c + d * self.s, h, self.z - x * self.s + d * self.c

    def at(self, x, d, angle=0):
        X, _, Z = self.p(x, d, 0)
        return Face(self.pack, X, Z, self.angle + angle, self.tile)

    def mesh(self, mat):
        return self.pack.at(*self.tile, mat)

    def quad(self, a, b, c, d, col, mat="solid", shade=None):
        self.mesh(mat).quad(self.p(*a), self.p(*b), self.p(*c), self.p(*d), col, shade=shade)

    def panel(self, x, d, h, w, height, col, mat="solid", upper=None):
        l, r, t = x - w / 2, x + w / 2, h + height
        shade = (col, col, upper, upper) if upper is not None else None
        self.quad((l, d, h), (r, d, h), (r, d, t), (l, d, t), col, mat, shade)

    def tiletop(self, x, d, h, w, depth, col, mat="solid", down=False):
        l, r = x - w / 2, x + w / 2
        a, b = d - depth / 2, d + depth / 2
        if down:
            a, b = b, a
        self.quad((l, b, h), (r, b, h), (r, a, h), (l, a, h), col, mat)

    def box(self, x, d, h, w, depth, height, col, mat="solid"):
        self.mesh(mat).cube(
            *self.p(x, d, h + height / 2), w, height, depth, col, yaw=-self.angle, base=True
        )


def centres(count, step):
    return ((i - (count - 1) * 0.5) * step for i in range(count))


def surround(g, x, h, w, height, warm=False):
    """A shallow folded reveal. Four faces slope back towards the glass."""
    l, r, t = x - w / 2, x + w / 2, h + height
    edge = 0.139 if warm else 0.113
    inset = 0.055 if warm else 0.043
    finish = 0x99877A if warm else 0xA6ACAC

    # The frame ends at the original glass. Keep all lit panes and blind colours.
    def rim(extra, depth):
        return [
            (l - extra, depth, h - extra),
            (r + extra, depth, h - extra),
            (r + extra, depth, t + extra),
            (l - extra, depth, t + extra),
        ]

    outer, lip, inner = rim(0.058, 0.008), rim(0.034, edge), rim(0, inset)
    outer_col = (SILL, finish, 0xDDD3C4 if warm else BONE, finish)
    for i, col in enumerate(outer_col):
        j = (i + 1) % 4
        g.quad(outer[i], outer[j], lip[j], lip[i], col)
        g.quad(lip[i], lip[j], inner[j], inner[i], 0x8B7D71 if warm else 0x69777D, "metal")


def open_light(g, x, h, w, height, out):
    """Tilted top-hung vent, black gasket below, aluminium drip edge."""
    l, r, t = x - w / 2, x + w / 2, h + height
    a, b = (l, out, h), (r, out, h)
    c, d = (r, 0.097, t), (l, 0.097, t)
    g.quad(a, b, c, d, 0x305068, "window", (0x304759, 0x304759, 0x7293A3, 0x7293A3))
    for p, q in [(a, d), (c, b)]:
        third = p if p[1] == out else q
        g.mesh("metal").tri(g.p(*p), g.p(*q), g.p(third[0], 0.055, h), GRAPHITE)
    g.quad((l, 0.055, h), (r, 0.055, h), b, a, GRAPHITE, "metal")
    g.panel(x, out + 0.006, h - 0.016, w + 0.017, 0.038, STEEL, "metal")


def footing(g, width, offset, outside, count):
    """Slightly sloped concrete apron, seated on the grass next to the wall."""
    for i, x in enumerate(centres(count, width / count)):
        r = 0.5 * width / count
        l, t = x - r, x + r
        g.quad(
            (l, outside, 0.018),
            (t, outside, 0.018),
            (t, offset, 0.044),
            (l, offset, 0.044),
            (0xA9A79F, 0xAEACA4, 0xAAABA5, 0xA9A9A2)[i % 4],
        )
        g.panel(x, outside, -0.026, 2 * r, 0.044, 0x7E8179)
        if i:
            g.quad(
                (l - 0.008, outside, 0.022),
                (l + 0.008, outside, 0.022),
                (l + 0.008, offset, 0.048),
                (l - 0.008, offset, 0.048),
                0x767770,
            )
    for s in (-1, 1):
        a, b = (outside, offset) if s > 0 else (offset, outside)
        x = s * width / 2
        g.quad(
            (x, a, -0.026),
            (x, b, -0.026),
            (x, b, 0.018 if b == outside else 0.044),
            (x, a, 0.018 if a == outside else 0.044),
            0x84847B,
        )


def base_tiles(g, x, d, w, vent):
    g.panel(x, d, 0.159, w, 0.512, 0x777F7F, upper=0x898E8A)
    g.panel(x, d + 0.003, 0.674, w, 0.048, 0x9DA19E)
    for side in (-1, 1):
        g.panel(x + side * w / 6, d + 0.005, 0.171, 0.019, 0.489, 0x676E6F)
    if vent:
        g.panel(x, d + 0.011, 0.285, 0.686, 0.268, GRAPHITE, "metal")
        for k in range(4):
            g.panel(x, d + 0.017, 0.305 + 0.063 * k, 0.623, 0.024, STEEL, "metal")


def weather_windows(g):
    south = g.at(0, 14.774)
    footing(g.at(0, -16.34, pi), 102.348, 0.109, 0.944, 80)
    for sign in (-1, 1):
        footing(south.at(sign * 21.478, 0), 15.87, -0.005, 1.003, 14)
        footing(g.at(sign * 40.295, 14.44), 21.758, 0.109, 0.944, 17)
        footing(g.at(sign * 50.23, -0.95, sign * pi / 2), 31.0, 0.162, 0.944, 24)
        for k in range(6):
            x = sign * (5.69 + k * 3.86)
            if k >= 3:
                base_tiles(south, x, 0.012, 3.174, k == 4)
            for i in range(12):
                if i < 2 and k < 3:
                    continue
                h = (4.47 + 3.73 * (i - 1) if i else 0.05) + (0.92 if i > 1 else 0.91)
                w, height = (3.1, 2.05) if i > 1 else (3.03, 2.54)
                surround(south, x, h, w, height)
                if (k * 3 + i * 5 + sign) % 7 == 3 and i < 10:
                    open_light(
                        south,
                        x + (0.375 if i % 2 else -0.125) * w,
                        h + height * 0.72 + 0.08,
                        w * 0.25 - 0.091,
                        height * 0.28 - 0.121,
                        0.233,
                    )
                if i < 10:
                    # Thin joints between precast spandrel panels.
                    south.panel(x, 0.01, h + height + 0.371, 3.21, 0.024, 0xAFAEA7)
        for wing, n, pitch, w, base, height in [
            (g.at(sign * 39.97, 14.44), 5, 3.79, 3.17, (0.88, 4.65, 8.45), 2.46),
            (g.at(sign * 50.23, -0.95, sign * pi / 2), 7, 3.92, 3.11, (0.98, 4.72, 8.5), 2.35),
            (g.at(-sign * 39.97, -16.34, pi), 5, 3.79, 3.17, (0.88, 4.65, 8.45), 2.46),
        ]:
            for k, x in enumerate(centres(n, pitch)):
                base_tiles(wing, x, 0.123 if n == 5 else 0.173, 3.248, k % 3 == 1)
                for i, h in enumerate(base):
                    surround(wing, x, h, w, height)
                    if (k * 2 + i + sign) % 5 == 0:
                        open_light(
                            wing,
                            x + (sign if i else 0) * w / 3,
                            h + height * 0.72 + 0.08,
                            w / 3 - 0.094,
                            height * 0.28 - 0.12,
                            0.217,
                        )
                wing.panel(x, 0.011, 4.034, w + 0.102, 0.036, 0x9D9D98)
                wing.panel(x, 0.011, 7.863, w + 0.102, 0.036, 0x9D9D98)


def treads(g, width, depth, rise, count, blocks):
    """Inlaid non-slip pairs and staggered stone joints on existing treads."""
    step, spacing = depth / count, width / blocks
    for k in range(count):
        d, h = (count - k) * step, (k + 1) * rise / count
        for offset, clr in ((0.057, 0x706E68), (0.104, 0x918E84)):
            g.tiletop(0, d - offset, h + 0.004, width - 0.082, 0.022, clr)
        for i in range(blocks - 1 + k % 2):
            x = -width / 2 + spacing * (i + 1 - 0.5 * (k % 2))
            g.tiletop(x, d - step * 0.5 - 0.058, h + 0.004, 0.012, step - 0.131, 0x99958D)
            g.panel(x, d + 0.005, h - rise / count + 0.004, 0.012, rise / count - 0.058, 0x97928B)


def downlight(g, x, d, height):
    """Recessed shade and lens. Emissive surface only, no local light."""
    for i in range(10):

        def pt(j, r, dz):
            a = (i + j) * tau / 10
            return x + r * cos(a), d - r * sin(a), height + dz

        a, b = pt(0, 0.153, -0.023), pt(1, 0.153, -0.023)
        c, e = pt(1, 0.109, -0.025), pt(0, 0.109, -0.025)
        g.quad(a, b, pt(1, 0.153, 0.02), pt(0, 0.153, 0.02), GRAPHITE, "metal")
        g.quad(b, a, e, c, GRAPHITE, "metal")
        g.mesh("glow").tri(g.p(x, d, height - 0.025), g.p(*c), g.p(*e), 0xF5DBAB)


def portal(g, x):
    # Two leaves with narrow flanking sidelights behind the structural piers.
    # The central pair already has handles in the landmark.
    for s in (-1, 1):
        for u, w, base, sky in [(0.534, 1.027, 0x294553, 0x456676), (1.516, 0.833, 0x233A49, 0x395769)]:
            mid = x + s * u
            g.panel(mid, 0.127, 0.749, w, 2.321, base, "window", sky)
            g.panel(mid, 0.134, 0.864, w, 0.033, 0x516D79, "window")
            g.panel(mid, 0.139, 1.615, w - 0.051, 0.092, 0xA5BCC1, "window")
            g.panel(mid, 0.139, 1.743, w - 0.051, 0.023, 0xB4C7C7, "window")
            g.panel(mid, 0.137, 2.985, w, 0.067, 0x283F4B, "window")
        g.box(x + s * 1.076, 0.119, 0.666, 0.066, 0.105, 2.436, STEEL, "metal")
        if x:
            g.box(x + s * 0.175, 0.175, 1.42, 0.042, 0.082, 0.72, 0xC6D0D2, "metal")
        for h in (1.448, 2.075):
            g.box(x + s * 0.175, 0.156, h, 0.049, 0.068, 0.044, STEEL, "metal")
        g.panel(x + s * 0.957, 0.124, 3.198, 1.826, 0.738, 0x314F5F, "window", 0x4F7385)
    g.box(x, 0.125, 0.666, 0.046, 0.098, 2.416, 0x899CA3, "metal")
    g.box(x, 0.135, 0.616, 3.876, 0.09, 0.15, 0x78868A, "metal")
    g.box(x, 0.132, 3.061, 3.892, 0.16, 0.153, 0x46545B, "metal")
    g.panel(x, 0.218, 3.17, 3.853, 0.034, STEEL, "metal")
    g.box(x, 0.23, 3.135, 0.252, 0.089, 0.062, 0x25363F, "metal")


def weather_entry(g):
    for x in centres(5, 4.62):
        portal(g, x)
        g.tiletop(x, 1.839, 4.784, 4.547, 2.665, 0xB8B6AE, down=True)
        for dx in (-1.128, 1.128):
            downlight(g, x + dx, 2.413, 4.779)
        for dx in (-1.13, 0, 1.13):
            g.tiletop(x + dx, 1.841, 4.779, 0.021, 2.642, 0x858990, down=True)
        g.panel(x, 3.264, 4.863, 4.598, 0.132, 0x536067, "metal")
        g.panel(x, 3.271, 4.984, 4.595, 0.028, GOLD, "metal")
    for x in centres(6, 4.62):
        g.panel(x, 0.548, 0.731, 0.611, 3.911, 0xCAC8C1)
        for dx in (-0.32, 0.32):
            g.panel(x + dx, 0.549, 0.73, 0.028, 3.924, 0xA6A7A3)
        for h in (1.462, 2.307, 3.152, 3.997):
            g.panel(x, 0.554, h, 0.697, 0.017, 0x9B9B97)
        g.box(x, 0.342, 0.71, 0.748, 0.448, 0.074, 0x959A98, "metal")
        g.box(x, 0.348, 4.659, 0.752, 0.47, 0.126, 0x778485, "metal")
    # Upper ribbon and stone cheek walls stay below the existing signboard.
    g.box(0, 0.147, 5.202, 23.678, 0.089, 0.062, STEEL, "metal")
    g.panel(0, 0.166, 6.724, 23.58, 0.057, 0x738C96, "metal")
    g.panel(0, 0.162, 7.072, 23.604, 0.069, 0x445D65, "metal")
    for sign in (-1, 1):
        x = sign * 13.03
        g.tiletop(x, 1.07, 0.974, 1.054, 2.073, 0xB1ABA1)
        g.panel(x, 2.125, 0.837, 1.053, 0.059, 0x908E87)
        for k in range(3):
            g.tiletop(x, 0.519 + 0.555 * k, 0.978, 1.053, 0.018, 0x918B82)
        for k in range(6):
            g.panel(sign * 12.755, 0.006, 1.444 + k * 1.007, 1.36, 0.019, 0xA8A59C)
    treads(g, 24.9, 2.35, 0.61, 5, 20)


def deck(g):
    """Weather station. Preserve the 122-panel shell, masts and open sign cage."""

    def at(i, n, r, h):
        a = i * tau / n
        return r * cos(a), -r * sin(a), 46.19 + h

    # Spun metal drip edge with radial seams in the 32-sided deck.
    for i in range(32):

        def p(j, r, h):
            return at(i + j, 32, r, h)

        g.quad(
            p(0, 7.274, 15.717),
            p(1, 7.274, 15.717),
            p(1, 7.439, 15.832),
            p(0, 7.439, 15.832),
            GRAPHITE,
            "metal",
        )
        g.quad(
            p(0, 7.439, 15.832),
            p(1, 7.439, 15.832),
            p(1, 7.439, 16.026),
            p(0, 7.439, 16.026),
            0x84827D,
            "metal",
        )
        g.quad(
            p(0, 7.439, 16.026),
            p(1, 7.439, 16.026),
            p(1, 5.55, 16.026),
            p(0, 5.55, 16.026),
            (0xA09D98, 0x9B9D9B, 0x969A99)[i % 3],
            "metal",
        )
        g.quad(
            p(-0.017, 7.426, 16.034),
            p(0.017, 7.426, 16.034),
            p(0.017, 5.68, 16.034),
            p(-0.017, 5.68, 16.034),
            0x656563,
            "metal",
        )
    for i in range(24):

        def q(j, r, h):
            return at(i + j, 24, r, h)

        def band(r0, h0, r1, h1, a, b, col, upper=None, mat="metal"):
            shade = (col, col, upper, upper) if upper else None
            g.quad(q(a, r0, h0), q(b, r0, h0), q(b, r1, h1), q(a, r1, h1), col, mat, shade)

        band(5.758, 16.005, 5.732, 16.124, 0, 1, 0x687275)
        band(5.732, 16.124, 5.589, 16.182, 0, 1, 0x8E9B9F)
        band(5.587, 16.18, 4.982, 16.99, 0.043, 0.957, 0x648394, 0x80A8BA, "window")
        band(4.873, 17.136, 4.003, 18.301, 0.046, 0.954, 0x789BAE, 0x9EB3BB, "window")
        band(4.006, 18.271, 4.054, 18.447, 0, 1, 0x818A8C)
        band(4.054, 18.447, 3.954, 18.543, 0, 1, 0xC0C5C5)
        # Subtle variation in the dark lower viewing cone, below the deck.
        band(
            4.34, 11.97, 5.61, 13.587, 0.094, 0.906, 0x2E3C42, 0x293940 if i % 4 else 0x39535E, "window"
        )
        if i % 3 == 1:
            for k in range(3):
                h = 12.381 + k * 0.155
                r = 4.21 + (h - 11.84) * 3.02 / 3.91 + 0.071
                band(r, h, r + 0.063, h + 0.075, 0.242, 0.758, 0x222C30)


def forecourt(g):
    # Existing steps finish at d=23.15. Paving is at .023 until the first slab
    # at d=24.19. Keep the drain and its recessed slots within this strip.
    for x in centres(20, 1.216):
        g.tiletop(x, 23.679, 0.028, 1.204, 0.97, 0xABA69D)
        g.tiletop(x, 23.56, 0.032, 1.196, 0.189, 0x565C5D, "metal")
        for dx in centres(10, 0.115):
            g.tiletop(x + dx, 23.56, 0.036, 0.047, 0.131, 0x2E3638, "metal")
    # Five-degree marks in the gap between the two original rings. Accent the
    # eight headings of the compass rose without touching its long points.
    scale = Face(g.pack, -1531.7, 252.8, 0.0)
    for i in range(72):
        radial = scale.at(0, 0, i * tau / 72)
        if i % 9:
            radial.tiletop(0, 8.907, 0.061, 0.052, 0.28 if i % 3 else 0.443, 0x716F67)
            continue
        radial.tiletop(0, 8.894, 0.061, 0.103, 0.492, 0x595E60)
        radial.tiletop(0, 8.898, 0.065, 0.042, 0.413, 0xCEAB72)
        for side in (-1, 1):
            radial.tiletop(side * 0.167, 8.894, 0.061, 0.049, 0.261, 0xAA8A60)
        # Two flush triangles form a stone compass point just outside the brass.
        a = radial.p(0, 10.248, 0.059)
        b = radial.p(0, 9.612, 0.059)
        radial.mesh("solid").tri(a, b, radial.p(-0.243, 9.691, 0.059), 0x716C63)
        radial.mesh("solid").tri(a, radial.p(0.243, 9.691, 0.059), b, 0xBE9C6D)
    for side in (-1, 1):
        for r in (11.2, 15.2, 19.2):
            x = side * r
            for d in (25.72, 28.06):
                g.tiletop(x, d, 0.053, 0.031, 1.492, 0x74736D)
                g.tiletop(x, d, 0.057, 0.211, 0.097, 0xAA8D61)


def hedges(g):
    """Trimmed hedge foliage contained within the existing planter curbs."""
    for x, width in [(-21.21, 25.5), (-3.15, 10.8), (26.88, 15.42)]:
        bed = g.at(x, 10.62)
        bed.tiletop(0, 0, 0.207, width - 0.103, 1.855, 0x53463B)
        n = round((width - 0.21) / 0.765)
        rows = []
        for i in range(n + 1):
            u = (width - 0.21) * (i / n - 0.5)
            var = 0.028 * sin(i * 17.67 + x) + 0.025 * cos(i * 4.86)
            h = 1.073 + var
            d = 0.853 + 0.012 * (1 + cos(i * 3.85))
            rows.append(
                [
                    (u, d, 0.214),
                    (u, d + 0.012, 0.72 + var),
                    (u, d, 0.962),
                    (u, 0.723, h - 0.036),
                    (u, 0.254, h + 0.022 * sin(i * 15)),
                    (u, -0.326, h - 0.024 * cos(i * 4)),
                    (u, -0.771, h - 0.039),
                    (u, -0.845, 0.94),
                ]
            )
        leaf = (0x486140, 0x547045, 0x435F37, 0x586F43, 0x516942, 0x495E3B, 0x526D44)

        def shades(i):
            return (
                0x2D412C,
                0x3B5535,
                leaf[i % 7],
                leaf[(i * 3) % 7],
                0x567245,
                leaf[(i * 2 + 1) % 7],
                0x49603A,
                0x385236,
            )

        for i, (a, b) in enumerate(zip(rows, rows[1:])):
            left, right = shades(i), shades(i + 1)
            for k in range(7):
                bed.quad(
                    a[k],
                    b[k],
                    b[k + 1],
                    a[k + 1],
                    left[k],
                    shade=(left[k], right[k], right[k + 1], left[k + 1]),
                )
        # The same masked shrub already used by the campus. The three crossed
        # leaf cards stay inside the curb and share the existing 240 m cull.
        count = round((width - 1.38) / 0.568) + 1
        for i, u in enumerate(centres(count, (width - 1.38) / (count - 1))):
            phase = 17.619 * i + width
            sx = 0.42 if i in (0, count - 1) else 0.74 + 0.143 * cos(phase)
            pt = bed.p(u, 0.881 + 0.017 * sin(phase), 0.356 + 0.114 * sin(phase * 3.734))
            yaw = -g.angle + 0.024 * cos(phase) + (pi if i % 3 == 1 else 0)
            bed.pack.place("shrub", *pt, yaw, sx, 0.816 + 0.065 * sin(phase * 1.61), 0.068)
        # Discontinuous clusters following the top of the same clipped hedge.
        count = round((width - 2.47) / 1.03) + 1
        for i, u in enumerate(centres(count, (width - 2.47) / (count - 1))):
            phase = 13.23 * i + width
            pt = bed.p(u, 0.419 + 0.109 * sin(phase * 7.1), 0.772 + 0.039 * sin(phase * 5.33))
            yaw = -g.angle + 0.174 * cos(phase)
            bed.pack.place(
                "shrub",
                *pt,
                yaw,
                0.827 + 0.091 * sin(phase * 9.61),
                0.531 + 0.068 * sin(phase * 1.73),
                0.237,
            )
        for row, flip in [(rows[0], True), (rows[-1], False)]:
            for k in range(2, 6):
                a, b = row[k], row[k + 1]
                if flip:
                    a, b = b, a
                bed.quad((a[0], a[1], 0.901), (b[0], b[1], 0.901), b, a, 0x425B38)
        for dx in centres(round(width / 1.2), 1.165):
            bed.panel(dx, 1.001, 0.044, 0.017, 0.148, 0x858277)
            bed.tiletop(dx, 0.938, 0.204, 0.017, 0.104, 0x858277)


def shangxian_windows(g):
    for i in range(21):
        if 12 <= i <= 14:
            continue
        x = (i - 10) * 3.316
        g.panel(x, 0.011, 0.099, 3.032, 0.286, 0xAC9789)
        for j in range(8):
            z = 0.911 if not j else 5.348 + 3.536 * (j - 1)
            h = 1.955 if not j else 1.113
            if j < 3:
                surround(g, x, z + 0.041, 2.557, h + 0.042, True)
                g.box(x, 0.115, z - 0.051, 2.805, 0.231, 0.075, 0xC2B5A4)
            # Undercut the existing projecting baffles with a shadow line.
            g.panel(x, 0.355, z + h + 0.282, 3.007, 0.026, 0x8D7C6E, "metal")
            if (i + 2 * j) % 6 == 4:
                open_light(g, x + 0.332, z + h + 0.426, 0.554, 0.364, 0.215)
    for k in range(22):
        if k in (13, 14):
            continue
        x = (k - 10.5) * 3.316
        for h in (0.487, 2.941, 4.678, 8.204):
            g.panel(x, 0.544, h, 0.272, 0.022, 0xAF9D8D)


def shangxian_entry(q):
    for x in (-2.852, 0, 2.852):
        for j, dx in enumerate(centres(4, 0.578)):
            base = 0x675041 if x == 0 and j in (1, 2) else 0x2C3538
            q.panel(x + dx, 1.077, 1.154, 0.531, 2.1, base, "window", 0x45565B)
            q.panel(x + dx, 1.082, 2.046, 0.491, 0.024, 0xAAA496, "window")
            q.panel(x + dx, 1.087, 3.54, 0.526, 0.195, 0x475054, "window")
        q.box(x, 1.112, 1.046, 2.377, 0.112, 0.111, 0x837266, "metal")
        q.box(x, 1.114, 3.821, 2.512, 0.161, 0.075, 0x766358, "metal")
        for side in (-1, 1):
            q.box(x + side * 1.204, 1.074, 1.036, 0.055, 0.126, 2.786, 0x7E7269, "metal")
        # A shallow coarse-grate threshold, on the existing top landing.
        q.tiletop(x, 1.871, 0.935, 2.11, 0.662, 0x534D46)
        for dx in centres(23, 0.088):
            q.tiletop(x + dx, 1.871, 0.938, 0.026, 0.621, 0x726B61)
        q.tiletop(x, 2.252, 0.935, 2.192, 0.049, 0x998B78, "metal")
        q.tiletop(x, 2.217, 4.33, 2.716, 1.322, 0xC3B6A5, down=True)
        q.tiletop(x, 2.276, 4.323, 1.326, 0.098, 0xECD3AC, "glow", True)
    for x in (-4.32, -1.42, 1.42, 4.32):
        for h in (1.283, 2.106, 2.929, 3.752):
            q.panel(x, 1.531, h, 0.363, 0.017, 0x7E7063)
    for dx in centres(8, 1.346):
        q.panel(dx, 3.407, 4.744, 1.323, 0.43, 0xCBAE91)
        q.panel(dx, 3.411, 4.693, 1.313, 0.037, 0x846D59, "metal")
    q.panel(0, 3.41, 5.271, 11.021, 0.033, 0xAE8659, "metal")
    treads(q.at(0, 2.456), 12.43, 2.192, 0.93, 6, 10)


def bake(pack):
    weather = Face(pack, -1537.68, 210.79, radians(7.956))
    weather_windows(weather)
    weather_entry(weather.at(0, 20.8))
    deck(weather.at(0, -0.68))
    forecourt(weather)
    shang = Face(pack, -1914.84, 261.076, radians(9.87))
    shangxian_windows(shang.at(0, 8.855))
    shangxian_entry(shang.at(9.948, 9.285))
    hedges(shang)
