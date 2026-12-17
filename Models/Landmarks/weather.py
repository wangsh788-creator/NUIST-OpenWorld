"""Meteorological Building. The tower, roof letters, casing, radome and antennas are
built as real geometry. The main radome uses a class-II (2,2) Goldberg mesh."""

from facades import *

shell = mat("RadomeShell", "fafbf8")
shell2 = mat("RadomeLining", "edf0eb")
panel = mat("RadarWindow", "152b40", "glass")
panel_b = mat("RadarReflection", "213749", "glass")
joint = mat("GraphiteGasket", "555e62")
rubber_seal = mat("EquatorialSeal", "333b41")
tie = mat("RadomeFastener", "454e51", "metal")
frame_dark = mat("SignSteel", "44525b", "metal")
frame_light = mat("RoofStanchion", "b8c1c5", "metal")
letter = mat("EnamelLetter", "f8fbf7")
line = mat("CobaltTube", "0956f9", "glow")
line_edge = mat("CobaltSpill", "204a96", "glow")
strip = mat("TubeHighlight", "739ff8", "glow")
downlight = mat("FloodLine", "ffe7ae", "glow")
interior = mat("OfficeLamp", "a7a777", "glow")
slip = mat("AmberDownlight", "c48c38", "glow")
spill = mat("AmberSpill", "966a34", "glow")
haze = mat("AmberEdge", "7d6141", "glow")
stain = mat("WeatheredStone", "aca597")
sand = mat("PaleStucco", "dedbd0")
stairshadow = mat("StairCore", "27303a")
bronze_mast = mat("CopperAntenna", "733c2a", "metal")
crimson = mat("Beacon", "ff5540", "glow")


def geodesic(freq=4):
    # Neighbours of 20 regular triangular facets are welded before taking the dual.
    from itertools import combinations

    phi = (sqrt(5) + 1) / 2
    v = []
    for a in (-1, 1):
        for b in (-phi, phi):
            for p in ((a, b, 0), (b, 0, a), (0, a, b)):
                v.append(p)
    vertices = {}
    centers = []

    def small(a, b, c):
        c0 = norm(mean([a, b, c]))
        centers.append(c0)
        for vtx in (a, b, c):
            key = tuple(round(x, 6) for x in vtx)
            if key not in vertices:
                vertices[key] = []
            vertices[key].append(c0)

    for a, b, c in combinations(v, 3):
        if max(dot(sub(x, y), sub(x, y)) for x, y in ((a, b), (b, c), (c, a))) > 4.00001:
            continue

        def q(i, j):
            return norm(add(add(mul(a, freq - i - j), mul(b, i)), mul(c, j)))

        for i in range(freq):
            for j in range(freq - i):
                small(q(i, j), q(i + 1, j), q(i, j + 1))
                if i + j < freq - 1:
                    small(q(i + 1, j + 1), q(i, j + 1), q(i + 1, j))
    assert len(vertices) == 10 * freq**2 + 2 and len(centers) == 20 * freq**2
    for v, pts in vertices.items():
        centre = norm(v)
        east = norm(cross((0, 1, 0) if abs(centre[1]) < 0.9 else (1, 0, 0), centre))
        north = cross(centre, east)
        pts.sort(key=lambda p: atan2(dot(p, north), dot(p, east)))
        yield centre, pts


def panels():
    """Dual of a rotated frequency-2 icosahedron, 12 pentagons + 110 hexagons.
    Retriangulating across edges turns the primary seam direction by 30 degrees.
    A twofold axis sets the belt of hexagons around the equator."""
    nodes = defaultdict(list)
    up = (1, 0, 0)
    east = (0, 1, 0)
    north = cross(up, east)

    def rotate(p):
        return (dot(east, p), dot(north, p), dot(up, p))

    for v, ring in geodesic(2):
        for a, b in zip(ring, ring[1:] + ring[:1]):
            p = norm(rotate(mean((a, b, v))))
            for key in (a, b, v):
                nodes[tuple(round(k, 6) for k in rotate(key))].append(p)
    assert len(nodes) == 122 and sum(len(p) == 5 for p in nodes.values()) == 12
    for v, pts in nodes.items():
        centre = norm(v)
        east0 = norm(cross((0, 1, 0) if abs(centre[1]) < 0.9 else (1, 0, 0), centre))
        north0 = cross(centre, east0)
        pts.sort(key=lambda p: atan2(dot(p, north0), dot(p, east0)))
        assert len(pts) in (5, 6)
        yield centre, pts


def radome(m, x, y, z, r):
    base = (x, y, z)
    for k, (centre, ring) in enumerate(panels()):
        # Each surface has its own dark recessed gasket and bolted junctions.
        mid = add(base, mul(centre, r * 0.994))
        belt = abs(centre[2]) < 0.128
        w = 0.045 if belt else 0.032
        for a, b in zip(ring, ring[1:] + ring[:1]):
            p = add(base, mul(a, r))
            q = add(base, mul(b, r))
            p1 = add(add(p, mul(sub(mid, p), w)), mul(centre, 0.019))
            q1 = add(add(q, mul(sub(mid, q), w)), mul(centre, 0.019))
            m.face(rubber_seal if belt else joint, p, q, q1, p1)
            m.face(shell2 if k % 13 == 2 or centre[2] < -0.65 else shell, mid, p1, q1)
            m.face(
                tie,
                p1,
                add(p1, mul(sub(q1, p1), 0.062)),
                add(add(p1, mul(sub(mid, p1), 0.087)), mul(centre, 0.008)),
            )
    m.cyl(frame, 0, 0, z + r * 0.981, 0.103, 0.177, 7, 0.051)
    m.cyl(rail, 0, 0, z + r + 0.043, 0.03, 0.177, 6, 0.012)


def signframe(m):
    a, b = 18.36, 10.54

    def p(t, z):
        return (sin(t) * a, -cos(t) * b, z)

    for i in range(40):
        t = TAU * i / 40
        m.tube(frame_light, p(t, 0.13), p(t, 7.21), 0.107, 4, rot=pi / 4)
        if i % 2 == 0:
            m.tube(rail, p(t, 3.52), p(t + pi / 10, 0.24), 0.069, 4)
    for z in (1.24, 2.62, 4.11, 5.61, 7.18):
        m.loop(
            frame_light if z > 2 else rail,
            [p(TAU * i / 80, z) for i in range(80)],
            0.107 if z < 7 else 0.122,
            4,
        )
    # Two separate, legible signs, suspended on open steel cages. Text on the
    # north side follows the same forward direction as on the south side.
    for side in [0, pi]:
        s = m.place(angle=side)
        for position, c in zip(span(8, 3.95), "南京信息工程大学"):
            t = math.asin(position / a)
            px, py, z = p(t, 4.78)
            node = s.place(px, py, z, atan2(sin(t) * b, cos(t) * a))
            half = 1.914 / max(0.79, cos(atan2(sin(t) * b, cos(t) * a)))
            for dx in (-half, half):
                for h in (-1.523, 1.603):
                    node.tube(frame_dark, (dx, 0.157, h), (dx, -1.085, h), 0.038, 4)
                node.tube(frame_dark, (dx, -1.085, -1.523), (dx, -1.085, 1.603), 0.035, 4)
                node.tube(frame_dark, (dx, 0.08, -1.47), (dx, -1.085, 0.318), 0.032, 4)
            for h in (-1.523, 0.02, 1.603):
                node.tube(frame_dark, (-half, -1.085, h), (half, -1.085, h), 0.047, 4)
            node.box(frame_dark, 0, -1.071, -1.53, 0.071, 0.064, 3.136)
            node.text(frame_dark, c, 0.062, -1.122, -0.056, 3.638, 2.993, tol=0.005)
            node.text(letter, c, 0, -1.203, 0, 3.59, 2.93, tol=0.005)


def radartower(m):
    m.cyl(slate, 0, 0, 0, 3.25, 0.41, 10)
    m.cyl(silver, 0, 0, 0.41, 1.5, 1.6, 16)
    levels = [(0.25, 3.54), (5.23, 2.42), (8.4, 2.46), (11.4, 3.89)]
    for z, r in levels:
        m.ring(silver, 0, 0, z, r + 0.11, 0.2, 0.15, 16)
    for n, ((za, ra), (zb, rb)) in enumerate(zip(levels, levels[1:])):
        for i in range(8):
            u = pi / 4 * i
            a = arc(0, 0, za, ra, u)
            m.tube(silver, a, arc(0, 0, zb, rb, u), 0.142, 7)
            for sign in (-1, 1):
                m.tube(rail, a, arc(0, 0, zb, rb, u + sign * pi / 4), 0.071, 5)
    # Narrow stairs behind the triangulated frame and ring-shaped landing.
    m.cyl(rim, 0, 0, 3.59, 0.123, 7.59, 9)
    for i in range(36):
        q = m.place(0, 0, 3.85 + i * 0.197, TAU * i / 22)
        q.box(rail, 0.572, 0, 0, 1.097, 0.268, 0.056, bottom=True)
        if i % 3 == 1:
            q.cyl(iron, 1.117, 0, 0, 0.035, 0.924, 5, cap=False)
    m.loop(iron, [arc(0, 0, 4.77 + i * 0.197, 1.117, i * TAU / 22) for i in range(36)], 0.042, 5, False)
    m.cyl(iron, 0, 0, 10.95, 3.86, 0.68, 24, 4.03)
    m.cyl(frame, 0, 0, 11.62, 4.05, 0.22, 24, 4.21)
    m.cyl(panel, 0, 0, 11.84, 4.21, 3.91, 24, 7.23, True)
    for i in range(24):
        a = i * TAU / 24
        m.tube(frame, arc(0, 0, 11.83, 4.23, a), arc(0, 0, 15.79, 7.28, a), 0.067, 5)
        if i % 5 in (1, 3):
            b = a + TAU / 24
            m.face(
                panel_b,
                arc(0, 0, 11.84, 4.227, a),
                arc(0, 0, 11.84, 4.227, b),
                arc(0, 0, 15.75, 7.247, b),
                arc(0, 0, 15.75, 7.247, a),
            )
    for r, z in [(4.23, 11.82), (5.65, 13.65), (7.33, 15.74)]:
        m.ring(iron, 0, 0, z, r, 0.16, 0.098, 24)
    m.cyl(slate, 0, 0, 15.78, 7.41, 0.227, 32)
    m.cyl(sky, 0, 0, 16.05, 5.64, 2.41, 24, 3.84)
    for i in range(24):
        a = i * TAU / 24
        m.tube(rim, arc(0, 0, 16.05, 5.66, a), arc(0, 0, 18.46, 3.91, a), 0.064, 5)
    m.ring(frame, 0, 0, 17.05, 4.96, 0.10, 0.095, 24)
    m.cyl(silver, 0, 0, 18.31, 4.02, 0.22, 24)
    radome(m, 0, 0, 22.96, 5.91)
    for i in range(4):
        a = i * pi / 2 - 0.08
        m.tube(iron, arc(0, 0, 15.9, 6.25, a), arc(0, 0, 16.0, 9.12, a), 0.149, 6)
        px, py, _ = arc(0, 0, 16.01, 8.76, a)
        m.cyl(iron, px, py, 15.78, 0.207, 0.264, 8, 0.153)
        m.cyl(iron, px, py, 16.032, 0.114, 1.48, 8, 0.082)
        m.tube(bronze_mast, arc(0, 0, 17.49, 8.76, a), arc(0, 0, 31.74, 8.76, a), 0.069, 6, 0.024)
        m.ball(crimson, arc(0, 0, 31.76, 8.76, a), 0.071, n=6, h=3)
    # Three-sided service penthouse below the steel structure.
    m.box(light, 0, 1.48, 0.07, 15.7, 7.49, 3.62)
    m.box(frame, 0, 1.48, 3.69, 16.1, 7.82, 0.21)
    for i in [-1, 1]:
        m.panel(red, 5.72 * i, -2.33, 0.21, 1.05, 2.5)
        stripes(m, 3.61 * i, 0.78, 1.65, 1.21, -2.33, 4)
    signframe(m)


def facade(m, rng):
    # Six structural bays on either side of a dark curtain-wall spine.
    m.panel(deep, 0, -0.14, 0.18, 7.2, 45.74)
    for i in range(12):
        z = 4.47 + 3.73 * (i - 1) if i else 0.05
        m.panel(sea if rng.random() > 0.16 else sky, 0, -0.186, z + 0.21, 6.87, 2.8)
        for q in [0, 1.79, 2.69, 3.46]:
            m.panel(iron, 0, -0.213, z + q, 7.1, 0.112)
        if i > 1:
            for h in [-1, 1]:
                for j in range(6):
                    windows(m, h * (5.69 + j * 3.86), z + 0.92, 3.1, 2.05, rng, cols=4, sill=False)
        else:
            for h in [-1, 1]:
                for j in range(6):
                    windows(m, h * (5.69 + j * 3.86), z + 0.91, 3.03, 2.54, rng, cols=4, sill=True)
    for x in span(7, 1.16):
        m.box(iron, x, -0.229, 0.10, 0.081, 0.115, 46.05)
    for j in (-1, 1):
        m.box(slate, 3.64 * j, -0.23, 0.0, 0.19, 0.38, 46.26)
        for i in range(6):
            x = j * (3.78 + i * 3.86)
            m.box(light, x, -0.15, 0.06, 0.61, 0.34, 41.9)
            m.panel(fog, x, -0.331, 0.06, 0.44, 41.6)
        m.box(light, j * 27.02, -0.24, 0.08, 0.86, 0.48, 41.91)
        m.box(slate, j * 28.39, -0.112, 0.08, 1.25, 0.22, 40.11)
        for i in range(10):
            z = 0.32 + i * 3.92
            m.panel(soft, 28.37 * j, -0.244, z + 0.2, 0.92, 3.21)
            m.panel(dark, 28.37 * j, -0.25, z + 2.22, 0.91, 0.068)
        m.box(fog, 28.22 * j, -0.17, 40.14, 2.55, 0.33, 1.43, bottom=True)
        m.box(light, 27.84 * j, -0.04, 41.57, 2.62, 0.10, 4.52)
        stripes(m, 15.2 * j, 40.96, 22.24, 1.45, -0.335, 6)
        m.box(light, j * 15.33, -0.253, 45.41, 23.06, 0.27, 0.94)
        m.box(fog, 15.31 * j, -0.35, 46.27, 23.37, 0.53, 0.19, bottom=True)
    m.box(slate, 0, -0.26, 45.83, 7.69, 0.32, 0.51)


def led(m, x, y, z, h):
    m.box(iron, x, y, z, 0.224, 0.135, h, bottom=True)
    m.panel(line_edge, x, y - 0.072, z, 0.234, h)
    m.box(line, x, y - 0.092, z, 0.118, 0.062, h, bottom=True)
    m.panel(strip, x, y - 0.128, z, 0.026, h)
    for t in np.arange(z + 0.083, z + h - 0.07, 2.004):
        m.panel(frame, x, y - 0.135, t, 0.145, 0.048)


def flood(m, x, y, z, w, h=1.67):
    """A warm LED under the coping with a compact four-tone falloff."""
    for shade, a, b in [
        (haze, 0.0, 0.32),
        (spill, 0.32, 0.67),
        (slip, 0.67, 0.94),
        (downlight, 0.94, 1.0),
    ]:
        m.panel(shade, x, y, z + h * a, w, h * (b - a) + 0.001)
    for sign in (-1, 1):
        m.panel(downlight, x + sign * (w * 0.5 - 0.019), y - 0.012, z + 0.023, 0.047, h - 0.012)


def back(m, rng):
    # The north face has five window bays either side of a curved central
    # ribbon. Its near-west corner consists of three illuminated bays.
    for s in (-1, 1):
        for j in range(5):
            x = s * (10.528 + j * 4.115)
            for i in range(3, 12):
                z = 4.47 + 3.73 * (i - 1)
                windows(
                    m,
                    x,
                    z + 0.865,
                    3.32,
                    2.091,
                    rng,
                    cols=4,
                    lightChance=0.039,
                    sill=True,
                    palette=(sea, deep, sea, sky),
                )
                if i == 10:
                    stripes(m, x, z + 3.006, 3.511, 1.07, -0.178, 4)
            if s < 0 or j > 1:
                flood(m, x, -0.083, 44.941, 3.609, 1.233)
                m.panel(spill, x - 1.79, -0.108, 42.87, 0.039, 2.24)
                m.box(light, x, -0.096, 46.202, 4.069, 0.418, 0.139, bottom=True)
            for seamz in (16.0, 19.63, 23.32, 27.06, 30.8, 34.52, 38.24):
                m.panel(stain, x, -0.018, seamz, 3.658, 0.025)
        for j in range(6):
            x = s * (8.479 + 4.115 * j)
            end = 46.36 if j in (0, 5) else 45.925
            m.box(sand, x, -0.202, 12.095, 0.516, 0.49, end - 12.095)
            m.panel(stain, x, -0.454, 12.155, 0.066, 27.28)
            m.box(light, x, -0.148, 40.963, 0.618, 0.585, 0.227, bottom=True)
            if j == 0:
                m.box(light, x, -0.521, 12.24, 0.395, 0.463, 33.807)
                led(m, x, -0.823, 12.32, 33.728)
            elif j == 5:
                led(m, x, -0.491, 12.32, 33.728)
    # Cylindrical bay in front of the main mass, its ribbon windows and coping.
    ring = [(x, -0.621 - 2.571 * (1 - (x / 8.43) ** 2)) for x in span(15, 16.86 / 14)]
    contour = [(-8.43, 0.131), *ring, (8.43, 0.131)]
    m.prism(sand, contour, 12.104, 35.622, bottom=True)
    for j, ((x, y), (u, v)) in enumerate(zip(ring, ring[1:])):
        a = m.place((x + u) / 2, (y + v) / 2, 0, atan2(v - y, u - x))
        w = hypot(v - y, u - x)
        for i in range(3, 12):
            base = 4.47 + 3.73 * (i - 1) + 0.876
            h = 2.04 if i < 11 else 2.174
            col = sea if rng.random() > 0.121 else deep
            if (i, j) in [(5, 6), (7, 8), (8, 9), (9, 6), (10, 4), (10, 5)]:
                col = interior
            a.panel(col, 0, -0.041, base, w + 0.015, h)
            a.panel(frame, w / 2 - 0.053, -0.095, base, 0.103, h)
            a.panel(iron, 0, -0.099, base + 1.512, w, 0.081)
            a.panel(rim, 0, -0.094, base, 0.038, h)
            a.panel(putty, 0, -0.102, base - 0.069, w, 0.071)
        if 6 <= j <= 12:
            flood(a, 0, -0.101, 46.892, w, 0.714)
        a.box(light, 0, -0.031, 47.681, w + 0.023, 0.308, 0.132, bottom=True)


def rearwing(m, rng):
    # Lower bar visible below the curved spine, facing the north campus.
    for sign in (-1, 1):
        for x in [6.13, 10.18, 14.23, 18.28, 22.33, 26.38]:
            for z in (0.983, 4.817, 8.61):
                windows(m, x * sign, z, 3.32, 2.115, rng, cols=3, lightChance=0.046)
            m.box(sand, sign * (x + 2.02), -0.129, 0.77, 0.485, 0.317, 10.484)
    for z in (0.911, 4.767, 8.578):
        windows(m, 0, z, 7.53, 2.776, rng, cols=7, palette=(deep, sea))
    for x in (-3.988, 3.988):
        m.box(sand, x, -0.108, 0.761, 0.568, 0.403, 10.524)


def stairface(m, sign, rng):
    # Recessed fire escape and railing instead of a second bank of classrooms.
    c = sign * 1.079
    for z in np.arange(12.162, 46, 7.46):
        m.panel(stain, 0, -0.013, z, 27.331, 0.049)
    for x in span(4, 6.532):
        m.panel(stain, x, -0.019, 12.371, 0.029, 33.407)
    m.box(sand, c, -0.264, 12.182, 5.216, 0.568, 29.879)
    for i in range(3, 11):
        z = 4.47 + 3.73 * (i - 1) + 0.37
        m.panel(stairshadow, c, -0.566, z, 3.69, 3.034)
        m.panel(deep, c, -0.578, z + 0.25, 2.861, 1.941)
        m.panel(frame, c, -0.595, z + 0.84, 2.899, 0.149)
        for j in range(4):
            m.box(iron, c, -0.649, z + 0.177 + j * 0.254, 3.91, 0.096, 0.056)
        for x in (-1.72, 0, 1.72):
            m.box(iron, c + x, -0.632, z + 0.075, 0.069, 0.095, 1.009)
        m.box(light, c, -0.341, z - 0.362, 4.951, 0.711, 0.398, bottom=True)
    m.panel(dark, c, -0.059, 42.944, 3.64, 1.593)
    m.panel(deep, c, -0.079, 42.997, 3.41, 1.481)
    for j in range(3):
        m.panel(rail, c, -0.111, 43.048 + 0.366 * j, 3.69, 0.052)
    led(m, c + 2.456 * sign, -0.652, 12.361, 29.59)
    m.box(fog, 0, -0.157, 45.739, 27.695, 0.37, 0.625, bottom=True)
    m.box(line, sign * 3.231, -0.374, 46.013, 20.859, 0.059, 0.102, bottom=True)
    m.box(strip, sign * 3.231, -0.409, 46.036, 20.879, 0.027, 0.027)
    m.box(line, sign * 13.634, -0.24, 12.391, 0.11, 0.454, 33.741)


def make():
    rng = random.Random(219)
    m = Model("weather", [-1537.68, 210.79], 7.956, ["478390591"])
    # Low wing and forward entrance risalit.
    m.box(warm, 0, 0.95, -0.28, 100.46, 30.78, 12.54)
    m.box(slate, 0, 0.95, -0.1, 100.79, 31, 0.88)
    # The surveyed shell extends across the upper treads of the real staircase.
    # Only the opaque plinth and the actual projecting door surround block a character.
    m.building_blocker(0, 0.95, 100.79, 31.0)
    m.building_blocker(0, -14.69, 58.87, 0.83)
    m.building_blocker(0, -17.695, 27.11, 6.33)
    m.box(putty, 0, 0.95, 11.39, 100.88, 31.22, 0.41)
    m.box(fog, 0, 0.95, 11.81, 100.99, 31.25, 0.38, bottom=True)
    roof(m.place(0, 0.95), 100.41, 30.76, 12.27)
    for sign in [-1, 1]:
        for s in (m.place(sign * 39.97, -14.44), m.place(-sign * 39.97, 16.34, 0, pi)):
            for j, z in enumerate([0.88, 4.65, 8.45]):
                for u in span(5, 3.79):
                    windows(s, u, z, 3.17, 2.46, rng, sill=True)
            for u in span(6, 3.79):
                s.box(light, u, -0.19, 0.24, 0.48, 0.46, 11.11)
        side = m.place(sign * 50.23, 0.95, 0, sign * pi / 2)
        for z in [0.98, 4.72, 8.5]:
            for u in span(7, 3.92):
                windows(side, u, z, 3.11, 2.35, rng, sill=True)
        for u in span(8, 3.92):
            side.box(light, u, -0.148, 0.38, 0.56, 0.31, 11)
        fanunit(m, sign * 41.85, -12.18, 12.3, 5)
        fanunit(m.place(sign * 47, 2.5, 12.32, pi / 2), -6.7, 0.32, 0, 9)
        for u in (35.2, 42.2):
            m.box(slate, u * sign, 7.4, 12.35, 4.6, 7.84, 2.5)
            m.box(putty, u * sign, 7.4, 14.85, 4.86, 8.04, 0.24)
    rearwing(m.place(0, 16.34, 0, pi), rng)
    tower = m.place(0, -1.084, 0)
    tower.box(light, 0, 0, -0.09, 58.83, 27.38, 46.25)
    facade(tower.place(0, -13.69), rng)
    back(tower.place(0, 13.69, 0, pi), rng)
    for side in (-1, 1):
        stairface(tower.place(side * 29.415, 0, 0, side * pi / 2), side, rng)
    roof(tower, 58.81, 27.35, 46.16, 0.4)
    for i in (-1, 1):
        fanunit(m, 21.12 * i - 5, -6.91, 46.2, 7)
        fanunit(m, 21.12 * i - 5, 9.2, 46.2, 6)
        ac_dish(m, 20.16 * i, -11.78, 46.18, 1.17, -i * 0.52)
        ac_dish(m, 25.41 * i, -8.41, 46.18, 0.89, i * 0.68)
    m.box(warm, 0, -17.73, -0.15, 26.96, 6.14, 8.08)
    m.box(slate, 0, -17.73, 0, 27.11, 6.16, 0.83)
    m.box(putty, 0, -17.78, 7.92, 27.37, 6.35, 0.45, bottom=True)
    m.box(fog, 0, -17.78, 8.37, 27.49, 6.49, 0.18)
    front = m.place(0, -20.8)
    storefront(front, 22.5, 0.55, 4.50, 10)
    front.panel(iron, 0, -0.12, 5.02, 23.96, 2.31)
    front.panel(sea, 0, -0.14, 5.18, 23.64, 1.96)
    for i in span(16, 1.535):
        front.panel(silver, i, -0.156, 5.18, 0.064, 1.97)
    for i in span(6, 4.62):
        front.box(light, i, -0.28, 0.28, 0.72, 0.52, 4.78)
        front.box(slate, i, -0.28, 0.22, 0.86, 0.72, 0.49)
        front.rect_blocker(i, -0.283, 0.866, 0.686)
    front.box(slate, 0, -1.63, 4.79, 24.16, 3.25, 0.29, bottom=True)
    front.box(silver, 0, -1.65, 5.08, 24.41, 3.54, 0.12, bottom=True)
    front.box(rubber, 0, -0.25, 7.53, 15.72, 0.3, 1.46, bottom=True)
    front.text(luminous, "气象楼", 0, -0.444, 8.27, 1.69, 1.18, 2.03, fname="simkai.ttf")
    stairs(front, 24.9, 2.35, 0.61, 5)
    for i in (-1, 1):
        front.box(warm, i * 13.03, -1.07, 0.06, 1.08, 2.1, 0.91)
        front.rect_blocker(i * 13.03, -1.07, 1.08, 2.1)
    radartower(m.place(0, 0.68, 46.19))
    m.export()


if __name__ == "__main__":
    make()
