"""The administration forecourt planting island, matched to the local reference.

All leaves, canes, creepers and grey core are geometry. No photos are embedded.
The side facing the reference camera has a break in the canopy and a glossy
broadleaf shrub pressed into a low bank of fine yellow-green bamboo.
"""

from facades import *


def shades(title, *hexes):
    return [mat(title + str(i), c) for i, c in enumerate(hexes)]


stone = shades("StoneCore", "817e6e", "969082", "777665", "a59d89")
bed = shades("MossBed", "49532b", "5b6332", "626e31", "777d3b", "8b933c")
vine = shades("Creeper", "203120", "324226", "3c4c24", "47522c", "666c36", "828349")
bamboo = shades("DwarfBamboo", "64712f", "829438", "92a841", "a5b940", "b7c34c")
camellia = shades("GlossyLeaf", "163122", "254427", "36592a", "52712e", "678030")
twig = mat("VineStem", "614727")
stem = mat("BambooStem", "93934a")
granite = mat("CurbGranite", "bcb6a7")
skirt = mat("CurbToe", "68675e")
soil = mat("Mulch", "423b2a")
friable = mat("LimeFleck", "aaa597")
center = (-10.57, -29.18)
front = -0.298


def oval(a, rx, ry, z):
    return rx * cos(a), ry * sin(a), z


def leaf(g, c, root, tip, right, broad=False):
    # Two creased facets with darker undersides. Single-sided materials are
    # supported, including on the outer edge of a hanging spray seen from below.
    mid = add(root, mul(sub(tip, root), 0.54))
    a, b = add(mid, right), sub(mid, right)
    if broad:
        mid = add(mid, (0, 0, 0.019))
        a0 = add(add(root, mul(sub(tip, root), 0.24)), mul(right, 0.66))
        b0 = add(add(root, mul(sub(tip, root), 0.24)), mul(right, -0.66))
        for p, q, u in [
            (a0, a, mid),
            (a, tip, mid),
            (tip, b, mid),
            (b, b0, mid),
            (b0, root, mid),
            (root, a0, mid),
        ]:
            g.face(c, p, u, q)
        g.face(c, root, a, tip)
        g.face(c, root, tip, b)
    else:
        # Slightly folded, with the tip below the shoulders of the blade.
        b = add(b, (0, 0, -0.009))
        g.face(c, root, a, tip)
        g.face(c, root, tip, b)
        g.face(c, root, tip, a)
        g.face(c, root, b, tip)


def kerb(g):
    def p(i, dr, z):
        return oval(TAU * i / 48, 3.12 + dr, 2.57 + dr, z)

    for i in range(48):
        u = i + 0.028
        v = i + 0.972
        g.face(skirt, p(i, 0, 0.071), p(i + 1, 0, 0.071), p(i + 1, 0, 0.155), p(i, 0, 0.155))
        g.face(warm, p(i, 0, 0.155), p(i + 1, 0, 0.155), p(i + 1, -0.025, 0.21), p(i, -0.025, 0.21))
        g.face(
            granite, p(u, -0.025, 0.212), p(v, -0.025, 0.212), p(v, -0.205, 0.212), p(u, -0.205, 0.212)
        )
        g.face(
            skirt,
            p(i, -0.025, 0.211),
            p(i + 1, -0.025, 0.211),
            p(i + 1, -0.23, 0.211),
            p(i, -0.23, 0.211),
        )
    g.polygon_blocker([p(i, 0, 0)[:2] for i in range(48)])
    g.prism(soil, [p(i, -0.2, 0)[:2] for i in range(48)], 0.08, 0.115)

    # Raised ground with an uneven shoulder. Lush plants later cover the upper half.
    def rise(a, t):
        k = 1 - 0.15 * sin(3 * a) - 0.066 * cos(7 * a)
        return oval(a, 2.89 * t, 2.33 * t, 0.18 + k * (0.71 * (1 - t * t) ** 0.54 + 0.264 * (1 - t)))

    for i in range(44):
        a = TAU * i / 44
        b = TAU * (i + 1) / 44
        for u, v in ((1, 0.94), (0.94, 0.72), (0.72, 0.48), (0.48, 0.25), (0.25, 0.0)):
            g.face(bed[(i // 4 + int(2 * v)) % 3], rise(a, u), rise(b, u), rise(b, v), rise(a, v))


def monolith(g, r):
    # Subtly weathered, off-centre core with a broad, grey face showing through the vines.
    levels = [
        (0.27, 0.796),
        (0.96, 0.787),
        (1.38, 0.744),
        (2.08, 0.717),
        (2.67, 0.692),
        (3.19, 0.654),
        (3.83, 0.611),
        (4.22, 0.53),
    ]

    def point(k, i):
        a = TAU * i / 18
        z, rad = levels[k]
        return (
            0.066 * sin(1.21 * z) + (rad + 0.038 * cos(5 * a)) * cos(a),
            0.045 * z + (0.933 * rad + 0.045 * sin(4 * a)) * sin(a),
            z + 0.025 * cos(3.9 * a + k * 0.86),
        )

    for k in range(len(levels) - 1):
        for j in range(18):
            j1 = (j + 1) % 18
            p, q, e, f = point(k, j), point(k, j1), point(k + 1, j1), point(k + 1, j)
            g.face(r.choice([stone[0], stone[1], stone[1], stone[2]]), p, q, e)
            g.face(r.choice(stone[:3]), p, e, f)
    for a in (-0.63, -0.467, -0.38, -0.21, -0.139, 0.09):
        z0 = r.uniform(0.89, 1.69)
        z1 = r.uniform(2.4, 3.9)
        x = 0.726 * cos(a)
        y = 0.681 * sin(a) + 0.081
        g.tube(twig, (x, y, z0), (x - 0.08, y + 0.072, z1), r.uniform(0.009, 0.018), 3, 0.005)


def topiary(g, r):
    # A bank of vines hangs from the crown. Shorter growth on the front face
    # exposes the vertical stone spine seen in the reference.
    def surface(a, t, extra=0):
        shift = a - front
        low = (
            1.09
            + 0.147 * sin(a * 5)
            + 0.116 * sin(9 * a)
            + 0.11 * cos(14 * a)
            + 1.73 * max(0.0, cos(shift + 0.03)) ** 9
        )
        f = 0.95 + 0.057 * sin(7 * a + 3 * t) + 0.043 * cos(12 * a - 7 * t)
        rad = (0.092 + 1.037 * max(0, 1 - t**3.32) ** 0.511 + 0.174 * (1 - t)) * f + extra
        return (
            0.176 * t + rad * cos(a),
            0.105 + t * 0.044 + 0.968 * rad * sin(a),
            low + (4.563 - low) * t + 0.102 * cos(3 * a + 0.8) * t * (1.1 - t),
        )

    seg = 48
    levels = (0.0, 0.19, 0.34, 0.48, 0.61, 0.73, 0.84, 0.92, 0.971, 0.995, 1.0)
    for i in range(seg):
        a = TAU * i / seg
        b = TAU * (i + 1) / seg
        for t, u in zip(levels, levels[1:]):
            p, q, e, f = surface(a, t), surface(b, t), surface(b, u), surface(a, u)
            k = r.choice([0, 1, 1, 2, 2, 2, 3])
            g.face(vine[k], p, q, e)
            g.face(vine[max(0, k - r.choice((0, 1)))], p, e, f)
        p, q = surface(a, 0), surface(b, 0)
        g.face(vine[1], p, oval(a, 0.63, 0.61, p[2] - 0.044), oval(b, 0.63, 0.61, q[2] - 0.044), q)
        g.face(vine[2], surface(a, 1), surface(b, 1), (0.172, 0.154, 4.62))
    # Curved shoots and individual lanceolate leaves produce an open silhouette.
    for i in range(71):
        a = TAU * i / 71 + r.uniform(-0.021, 0.021)
        offset = r.uniform(-0.46, 0.46)
        if abs(math.remainder(a - front, TAU)) < 0.45:
            offset *= 0.43
        length = r.uniform(0.23, 0.86)
        last = None
        for j in range(13):
            t = j / 12
            u = 1 - t / 0.77
            a0 = a + t * offset + 0.052 * sin(t * 8.7 + 1.7 * i)
            point = surface(
                a0, max(0.0, u * 0.91), 0.024 + 0.149 * sin(t * 4.39) + 0.092 * sin(t * 14 + i)
            )
            if u < 0:
                point = add(point, (0.133 * cos(a0), 0.133 * sin(a0), u * length * 3.45))
                if point[2] < 0.84:
                    break
            if last is not None:
                g.tube(twig, last, point, 0.012 - 0.008 * t, 3, 0.011 - 0.008 * t)
                if j <= 10 or r.random() < 0.58:
                    for s in (-1, 1):
                        ang = a0 + s * r.uniform(0.27, 1.36)
                        tip = add(point, (0.11 * cos(ang), 0.11 * sin(ang), r.uniform(-0.111, 0.024)))
                        leaf(
                            g,
                            r.choice(vine[1:]),
                            point,
                            tip,
                            (-0.041 * sin(ang), 0.041 * cos(ang), 0.009),
                        )
            last = point
    for _ in range(1680):
        a = r.uniform(0, TAU)
        t = r.random() ** 0.85
        p = surface(a, t, r.uniform(0.018, 0.089))
        ang = a + r.uniform(-1.309, 1.309)
        size = r.uniform(0.071, 0.166)
        tip = add(p, (size * cos(ang), size * sin(ang), r.uniform(-0.142, 0.081)))
        leaf(
            g,
            r.choice(vine[1:5] if r.random() < 0.74 else vine[2:]),
            p,
            tip,
            (-size * 0.29 * sin(ang), size * 0.29 * cos(ang), r.uniform(-0.022, 0.028)),
        )
    # Discontinuous leafy strands across the exposed face. Their top ends cling
    # to the main leaf canopy while the tips hang freely against the stone.
    for k in range(29):
        a = front + r.uniform(-0.54, 0.62)
        p = surface(a, 0.24, 0.071)
        length = r.uniform(0.94, 1.86)
        tip = add(
            oval(a + r.uniform(-0.13, 0.13), 0.766, 0.697, 0), (0, 0.084, max(1.03, p[2] - length))
        )
        root = p
        for j in range(1, 9):
            t = j / 8
            end = add(
                add(mul(root, 1 - t), mul(tip, t)), (0.036 * sin(17 * t + k), 0.095 * cos(6 * t + k), 0)
            )
            g.tube(twig, p, end, 0.008, 3, 0.006)
            for s in (-1, 1):
                ang = a + s * r.uniform(0.6, 1.42)
                u = add(end, (0.078 * cos(ang), 0.084 * sin(ang), r.uniform(-0.119, 0.006)))
                leaf(g, r.choice(vine[1:5]), end, u, (-0.03 * sin(ang), 0.03 * cos(ang), 0.019))
            p = end
    for k in range(33):
        a = TAU * k / 33
        t = r.uniform(0.33, 0.99)
        p = surface(a, t, 0.064)
        last = p
        for j in range(1, 7):
            t = j / 6
            nextp = add(
                p,
                (
                    t * 0.39 * cos(a) + 0.05 * sin(8 * t),
                    t * 0.39 * sin(a) + 0.042 * cos(t * 11),
                    0.39 * t + 0.078 * sin(9 * t + k) - 0.565 * t * t,
                ),
            )
            g.tube(twig, last, nextp, 0.008, 3, 0.005)
            last = nextp


def bamboo_bank(g, r):
    # A low ring of yellow-green bamboo, with tall clumps flanking the grey face.
    def canopy(a, t):
        bx = 2.12 + 0.68 * t
        by = 1.72 + 0.51 * t
        height = 1.17 + 0.21 * cos(a * 4.0 - 0.23) + 0.08 * cos(a * 9.0) + 0.037 * sin(25 * a)
        return oval(a, bx, by, 0.29 + (height - 0.29) * (1.0 - max(0, t) ** 1.65))

    count = 53
    for i in range(count):
        a = TAU * i / count
        b = TAU * (i + 1) / count
        for t, u in zip([-1.42, -0.72, 0.0, 0.58, 0.86], [-0.72, 0.0, 0.58, 0.86, 1.0]):
            material = bed[r.choice([1, 2, 2, 3, 4])]
            g.face(material, canopy(a, u), canopy(b, u), canopy(b, t), canopy(a, t))
    for j in range(224):
        a = j * TAU / 224 + r.uniform(-0.039, 0.039)
        t = r.uniform(-0.74, 0.873)
        top = add(
            canopy(a, t), (r.uniform(-0.116, 0.116), r.uniform(-0.112, 0.112), r.uniform(0.046, 0.274))
        )
        base = (top[0] * 0.923, top[1] * 0.932, max(0.32, top[2] - 0.633))
        mid = add(mul(add(base, top), 0.5), (0.052 * cos(a), 0.052 * sin(a), -0.037))
        g.tube(stem, base, mid, 0.009, 3, 0.007)
        g.tube(stem, mid, top, 0.007, 3, 0.004)
        for i in range(8):
            ang = a + i * 2.39
            s = r.uniform(0.107, 0.251)
            p = add(top, (0.044 * cos(ang), 0.044 * sin(ang), -0.043 * (i % 4)))
            tip = add(p, (s * cos(ang), s * sin(ang), r.uniform(-0.09, 0.104)))
            leaf(
                g,
                r.choice(bamboo if i < 4 else bamboo[:3]),
                p,
                tip,
                (-0.021 * sin(ang), 0.021 * cos(ang), 0.006),
            )
    # Slender outer shoots follow the rounded shoulder down to the curb.
    for j in range(668):
        a = j * TAU / 668 + r.uniform(-0.018, 0.018)
        t = r.uniform(0.55, 0.99)
        p = add(canopy(a, t), (0.064 * cos(a), 0.064 * sin(a), 0.024))
        b = a + r.uniform(-0.38, 0.38)
        for s in (-1, 1):
            tip = add(
                p, (0.098 * cos(b + s * 0.71), 0.153 * sin(b + s * 0.71), r.uniform(0.087, 0.302))
            )
            leaf(g, r.choice(bamboo), p, tip, (-0.017 * sin(b), 0.017 * cos(b), 0.016))
    for j in range(261):
        a = r.random() * TAU
        t = r.uniform(0.45, 0.96)
        p = add(canopy(a, t), (0.02 * cos(a), 0.02 * sin(a), 0.018))
        delta = r.uniform(-0.68, 0.68)
        tip = add(p, (0.107 * cos(a + delta), 0.107 * sin(a + delta), r.uniform(0.07, 0.281)))
        leaf(g, r.choice(bamboo), p, tip, (-0.016 * sin(a + delta), 0.016 * cos(a + delta), 0.008))


def glossy_bush(g, r, a, size):
    cx, cy, _ = oval(a, 2.18, 1.82, 0)
    for dx, dy, h, k in (
        (0.0, 0.0, 0.857, 0.379),
        (0.163, -0.063, 0.791, 0.26),
        (-0.143, 0.19, 0.964, 0.264),
    ):
        g.ball(
            camellia[1], (cx + dx, cy + dy, h), k * 0.91 * size, k * size, k * 1.028 * size, n=9, h=5
        )
    for i in range(round(254 * size)):
        root = r.uniform(0.10, 1.94)
        t = r.uniform(0, TAU)
        horizontal = r.uniform(0.419, 0.577) * sin(root) * size
        loc = (
            cx + horizontal * cos(t),
            cy + horizontal * sin(t),
            0.885 + 0.644 * cos(root) * size + r.uniform(-0.087, 0.071),
        )
        angle = t + r.uniform(-0.45, 0.45)
        tip = add(loc, (0.167 * cos(angle), 0.167 * sin(angle), r.uniform(-0.132, 0.071)))
        leaf(g, r.choice(camellia), loc, tip, (-0.058 * sin(angle), 0.058 * cos(angle), 0.018), True)


def climber(m):
    g = m.place(*center)
    random_source = random.Random(152011)
    kerb(g)
    monolith(g, random_source)
    topiary(g, random_source)
    bamboo_bank(g, random_source)
    for a, v in [(front - 0.099, 1.02), (front + 1.69, 0.848), (front + 3.59, 0.851)]:
        glossy_bush(g, random_source, a, v)
