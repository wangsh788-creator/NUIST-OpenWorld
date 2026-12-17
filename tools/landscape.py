"""Landscape, street furniture, courts and campus markings, in metre units."""

from campus import *


def arc(x, z, r, theta=0, n=48, t0=0, t1=2 * pi, sx=1, sz=1):
    return [
        xz(x, z, theta, r * sx * cos(t0 + i * (t1 - t0) / n), r * sz * sin(t0 + i * (t1 - t0) / n))
        for i in range(n + 1)
    ]


def sports(replaced=()):
    fields = []
    for i, (t, ns) in W.items():
        if t.get("leisure") not in ["pitch", "track"]:
            continue
        g = shape(i)
        # The row of hoops on the north touchline shared an OSM drawing
        # with the kerb. Move the complete court grid, including all posts.
        if i == "478389350":
            g = translate(g, 0.655, 4.2)
        if not g.intersects(core) or g.area < 80 or g.is_empty:
            continue
        # Preserve the original planting mask and random sequence when a
        # detailed venue replaces these surfaces after furniture generation.
        if i in replaced:
            fields.append(g)
            continue
        x, z = centre(g)
        c = m.at(x, z, "paint")
        s = m.at(x, z)
        r = m.at(x, z, "rubber")
        corners = list(g.minimum_rotated_rectangle.exterior.coords)
        a, b = min(zip(corners, corners[1:]), key=lambda k: math.dist(*k))
        w = math.dist(a, b)
        d = g.minimum_rotated_rectangle.area / w
        yaw = atan2(b[1] - a[1], b[0] - a[0])
        if cos(yaw) < 0:
            yaw += pi

        def p(u, v):
            return xz(x, z, yaw, u, v)

        def line(vs, width=0.10, col=0xFFF5E5):
            c.stroke([p(u, v) for u, v in vs], 0.121, width, col)

        def lot(u, v, w, d, h, col):
            r.floor(rectangle(*p(u, v), w, d, yaw), h, col, 8)

        def cir(u, v, radius):
            c.stroke(arc(*p(u, v), radius, yaw, n=36), 0.123, 0.088, 0xF2F3EF)

        def hoop(u, v, sgn):
            k = pair(p(u, v), 0.1)
            hi = pair(p(u, v), 3.38)
            go = pair(p(u, v - sgn * 1.67), 3.38)
            s.rod(k, hi, 0.095, 0x17545E, sides=6)
            s.rod(hi, go, 0.075, 0x33777A, sides=6)
            s.cube(go[0], 3.45, go[2], 1.81, 1.09, 0.07, 0xCCDBDA, yaw, True)
            u0, v0 = p(u, v - sgn * 2.03)
            for a, b in zip(arc(u0, v0, 0.23, n=12), arc(u0, v0, 0.23, n=12)[1:]):
                s.rod(pair(a, 3.09), pair(b, 3.09), 0.022, 0xE85A30, sides=4, cap=False)
            circle(*p(u, v), 0.105, 3.8)

        typ = t.get("sport", "")
        if typ == "athletics" and g.area < 450:
            continue
        if typ == "soccer":
            old = w < 60
            if not old:
                # 400-m oval, painted lane edges and staggered starts
                pitch = LineString([p(0, -42.2), p(0, 42.2)])
                outer = pitch.buffer(47, quad_segs=32)
                r.floor(outer, 0.082, 0xC26F58, 7)
                r.floor(pitch.buffer(36.5, quad_segs=32), 0.092, 0x6E995E, 10)
                fields.append(outer)
                D["fields"].append(["track", outline(outer)])
                for t0 in range(9):
                    c.stroke(
                        list(pitch.buffer(36.61 + 1.22 * t0, quad_segs=32).exterior.coords),
                        0.12,
                        0.087,
                        0xF0E7D9,
                    )
                for k in range(1, 9):
                    line([(36.5 + 1.22 * (k - 1), -42 + 3 * k), (36.5 + 1.22 * k, -42 + 3 * k)])
                for k in (-1, 1):
                    line([(k * 36.5, -42), (k * 46.42, -42)])
            fw, fl = min(68, w - 1), min(105, d - 1)
            for j in range(14):
                lot(
                    0,
                    -fl / 2 + (j + 0.5) * fl / 14,
                    fw,
                    fl / 14 + 0.001,
                    0.105,
                    0x669955 if j % 2 == 0 else 0x709F5C,
                )
            line(
                [
                    (-fw / 2, -fl / 2),
                    (fw / 2, -fl / 2),
                    (fw / 2, fl / 2),
                    (-fw / 2, fl / 2),
                    (-fw / 2, -fl / 2),
                ]
            )
            line([(-fw / 2, 0), (fw / 2, 0)])
            cir(0, 0, 9)
            for side in [-1, 1]:
                y = side * fl / 2
                for dx, dy in [(9, 5.4), (20, 16.5)]:
                    line([(-dx, y), (-dx, y - side * dy), (dx, y - side * dy), (dx, y)])
                for t0 in [-3.68, 3.68]:
                    s.rod(pair(p(t0, y), 0.11), pair(p(t0, y), 2.55), 0.067, 0xFFFFFF, sides=6)
                    s.rod(
                        pair(p(t0, y + 1.8 * side), 0.11),
                        pair(p(t0, y), 2.55),
                        0.048,
                        0xDFDFDF,
                        sides=6,
                    )
                s.rod(pair(p(-3.68, y), 2.55), pair(p(3.68, y), 2.55), 0.065, 0xF7F7EE, sides=6)
            if not old:
                for u in (-46, 46):
                    for v in (-67, 67):
                        ux, vx = p(u, v)
                        s.rod((ux, 0, vx), (ux, 24, vx), 0.32, 0x98A3AD, 0.14, 9)
                        s.cube(ux, 24, vx, 5, 2.6, 0.31, 0x8B969A, yaw, True)
                        for j in range(4):
                            q = p(u - 1.8 + 1.19 * j, v - math.copysign(0.25, v))
                            m.at(x, z, "glow").cube(q[0], 24, q[1], 0.92, 2, 0.21, 0xD5DFDC, yaw)
                        circle(ux, vx, 0.29, 25)
        elif typ in ["basketball", "volleyball", "tennis"]:
            hoops = typ == "basketball"
            rw, rh = (15, 28) if hoops else (10.97, 23.77) if typ == "tennis" else (9, 18)
            if w < rw * 0.86 or d < rh * 0.86:
                w, d = d, w
                yaw += pi / 2
            nx = max(1, int((w + 0.31) / (rw + 1.15)))
            nz = max(1, int((d + 0.2) / (rh + 3.48)))
            r.floor(g, 0.085, 0xBB625F if hoops else 0x718E86, 8)
            for ix in range(nx):
                for iz in range(nz):
                    u = (ix + 0.5) * w / nx - w / 2
                    v = (iz + 0.5) * d / nz - d / 2
                    lot(
                        u,
                        v,
                        rw,
                        rh,
                        0.10,
                        0x567E89 if hoops else 0x4B859B if typ == "tennis" else 0xC08569,
                    )
                    line(
                        [
                            (u - rw / 2, v - rh / 2),
                            (u + rw / 2, v - rh / 2),
                            (u + rw / 2, v + rh / 2),
                            (u - rw / 2, v + rh / 2),
                            (u - rw / 2, v - rh / 2),
                        ],
                        0.081,
                    )
                    line([(u - rw / 2, v), (u + rw / 2, v)], 0.073)
                    if hoops:
                        cir(u, v, 1.8)
                        for t1 in [-1, 1]:
                            hoop(u, v + t1 * (rh / 2 + 0.8), t1)
                            lot(u, v + t1 * (rh / 2 - 2.9), 4.9, 5.8, 0.11, 0xC16C5C)
                            cir(u, v + t1 * (rh / 2 - 5.8), 1.8)
                            for side in (-1, 1):
                                line(
                                    [
                                        (u + 2.45 * side, v + t1 * rh / 2),
                                        (u + 2.45 * side, v + t1 * (rh / 2 - 5.8)),
                                    ],
                                    0.072,
                                )
                            c.stroke(
                                arc(*p(u, v + t1 * (rh / 2 - 1.25)), 6.45, yaw, 24, 0, pi, 1, -t1),
                                0.123,
                                0.075,
                                0xFFF5E9,
                            )
                    else:
                        for t1 in [-1, 1]:
                            k = p(u + t1 * (rw / 2 + 0.52), v)
                            s.rod(
                                pair(k, 0.1),
                                pair(k, 2.48 if typ == "volleyball" else 1.21),
                                0.063,
                                0xF2ECDF,
                                sides=5,
                            )
                            line(
                                [(u + t1 * rw * 0.365, v - rh / 2), (u + t1 * rw * 0.365, v + rh / 2)],
                                0.075,
                            )
                        y = 2.43 if typ == "volleyball" else 1.15
                        s.rod(
                            pair(p(u - rw * 0.5 - 0.52, v), y),
                            pair(p(u + rw * 0.5 + 0.52, v), y),
                            0.03,
                            0xF4F1DD,
                            sides=5,
                        )
        else:
            r.floor(g, 0.062, 0xAD7965, 8)
        fields.append(g)
        D["fields"].append([typ or "stadium", outline(g)])
    return unary_union(fields)


def prototypes():
    # A warm white curved lamp as seen on the user's photos near the library.
    b = m.prefab("lamp")
    metal = 0xC3CCD0
    b.rod((0, 0, 0), (0, 0.72, 0), 0.18, 0x475965, 0.126, 8)
    b.rod((0, 0.62, 0), (0, 6.5, 0), 0.109, metal, 0.068, 8)
    p = (0, 6.45, 0)
    for k in range(1, 6):
        t = k / 5 * pi * 0.5
        q = (1.63 * (1 - cos(t)), 6.4 + 1.21 * sin(t), 0)
        b.rod(p, q, 0.069, metal, 0.055, 6)
        p = q
    b.cube(1.93, 7.6, 0, 1.09, 0.145, 0.36, 0x687781, base=True)
    m.prefab("lamp", "glow").cube(1.93, 7.515, 0, 0.94, 0.046, 0.313, 0xFFECC2, base=True)
    b = m.prefab("bench")
    for u in (-0.82, 0.82):
        for v in (-0.245, 0.245):
            b.cube(u, 0.23, v, 0.075, 0.45, 0.084, 0x384647)
        b.cube(u, 0.68, -0.24, 0.073, 0.54, 0.068, 0x424B49)
    for i in range(-2, 3):
        b.cube(0, 0.495, i * 0.123, 2.02, 0.075, 0.108, 0x965E3A, base=True)
    for i in range(3):
        b.cube(0, 0.64 + i * 0.138, -0.244, 2.02, 0.113, 0.07, 0xB17747, base=True)
    b = m.prefab("bin")
    for s, c in [(-1, 0x345E70), (1, 0x4D766B)]:
        b.cube(0.253 * s, 0.49, 0, 0.47, 0.94, 0.45, c)
        b.cube(0.253 * s, 0.965, 0, 0.48, 0.06, 0.47, 0x445353)
        b.cube(0.253 * s, 0.82, 0.235, 0.37, 0.125, 0.023, 0x20282B)
        b.cube(0.253 * s, 0.61, 0.235, 0.18, 0.095, 0.019, 0xE6EDE9)
    b = m.prefab("roadcar")
    # Lightweight parked and moving traffic, with several distinct paint tones.
    b.cube(0, 0.65, 0, 1.79, 0.73, 4.43, 0xDBDEE2, base=True)
    b.cube(0, 1.198, 0.17, 1.61, 0.48, 2.56, 0x4E6370, base=True)
    b.cube(0, 1.44, 0.2, 1.59, 0.115, 2.46, 0xE7E7E6)
    for dx in (-1, 1):
        b.cube(dx * 0.64, 0.78, -2.232, 0.37, 0.15, 0.05, 0xF4ECE0)
        b.cube(dx * 0.64, 0.83, 2.232, 0.37, 0.14, 0.05, 0xB03739)
        for dz in (-1, 1):
            b.rod((dx * 0.72, 0.33, dz * 1.4), (dx * 0.945, 0.33, dz * 1.4), 0.33, 0x1B2022, sides=10)
    for kind, density, ht, where in [
        ("plane0", 6, 1, "branch"),
        ("plane1", 8, 1.16, "branch"),
        ("osmanthus", 6, 0.58, "branch"),
    ]:
        bark = m.prefab(kind, "bark")
        leaves = m.prefab(kind, where)
        f = m.prefab(kind, "plane", 1)
        top = 4.6 * ht
        bark.rod((0, -0.1, 0), (0.1, top, 0), 0.245 * ht, 0xD8C8AE, 0.132 * ht, 8)
        bark.rod((0, -0.04, 0), (0.01 * ht, 1.3 * ht, 0), 0.265 * ht, 0xF0F2ED, 0.229 * ht, 9)
        for k in range(density):
            th = 2 * pi * k / density
            u, v = cos(th), sin(th)
            q = ht * rng.uniform(0.84, 1.28)
            p1 = (0.02, top * 0.69 + q * k * 0.13, 0)
            p2 = (u * q * 1.33, top + q * 0.75, v * q * 1.33)
            p3 = (u * q * 1.89, top + q * 1.87, v * q * 1.89)
            bark.rod(p1, p2, 0.13 * q, 0xBBA98F, 0.074 * q, 6, False)
            bark.rod(p2, p3, 0.075 * q, 0xBCAE97, 0.041 * q, 4, False)
            for j in range(2):
                center = (p3[0] * 0.9, p3[1] + j * 1.22 * ht, p3[2] * 0.9)
                a = th + j * pi * 0.5 + rng.uniform(-0.16, 0.16)
                u1 = mul((cos(a), 0, sin(a)), 2.76 * q)
                v1 = mul((-sin(a) * 0.38, 1, cos(a) * 0.38), 1.85 * q)
                vv = [
                    plus(plus(center, mul(u1, dx)), mul(v1, dy))
                    for dx, dy in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
                ]
                leaves.quad(
                    *vv,
                    0xFFFFFF,
                    n=norm((u * 0.42, 0.99, v * 0.42)),
                    shade=(0x8AA381, 0x9EAC86, 0xE9FFDE, 0xF7FFEB),
                )
        for k in range(3):
            a = k * pi / 3
            vvs = [
                pair(xz(0, 0, a, dx * 4.9 * ht, 0), -0.48 * ht + dy * 10.34 * ht)
                for dx, dy in [(-1, 0), (1, 0), (1, 1), (-1, 1)]
            ]
            f.quad(*vvs, 0xF5FFDF, n=(0, 1, 0))
    b = m.prefab("shrub", "branch")
    for k in range(3):
        r = k * pi / 3
        v = [
            pair(xz(0, 0, r, x * 1.28, 0), y)
            for x, y in [(-1, -0.17), (1, -0.17), (1, 1.09), (-1, 1.09)]
        ]
        b.quad(*v, 0xC4F190, n=(0, 1, 0))


def plant(hard, water, blocks, fields):
    # Use prepared geometry for high volume native point queries.
    # Keep the actual open bays, old gate passages and e-bike recovery route unobstructed.
    # Calibrated bay centres from City::buildPerimeter. Keep trees out even
    # when an unrelated mesh change alters the vegetation random sequence.
    pads = [
        (-1372.25, 397.67),
        (-1135.33, 146.73),
        (-1360.85, 396.19),
        (-1124.94, 101.65),
        (-1245.51, 396.44),
        (-1181.76, 389.26),
        (-1381.63, -99.49),
        (-1745.90, -16.91),
        (-1707.09, 365.53),
        (-1767.8, 357.50),
        (-2744.76, 961.67),
        (-2186.35, 657.71),
        (-1897.29, 18.65),
        (-1910.59, 20.38),
        (-2313.61, 56.33),
        (-2344.81, 55.96),
        (-2890.76, 99.19),
        (-1889.58, 431.23),
    ]
    forecourts = unary_union(
        [
            *(Point(x, z).buffer(3.48) for x, z in pads),
            rectangle(-1879.63, 437.0, 19.0, 61.0, -0.149),
            rectangle(-1319, 80, 67, 67, -0.149),
            rectangle(-1343.0, -80.51, 18.5, 11.0, -0.149),
            rectangle(-1742.0, 378.0, 63.0, 58.0, -0.146),
            rectangle(-1711.0, 420.0, 41.0, 43.0, -0.146),
            rectangle(-1867, 454, 49, 23, -0.149),
            rectangle(-1811.0, 476.3, 18.9, 48, -0.392),
            rectangle(-1898.8, 511.7, 19.0, 42.0, -0.391),
            rectangle(-2035.0, 522.0, 30.0, 32.0, -0.149),
            Polygon([(-1940, 326), (-1927, 326), (-1899, 272), (-1934, 270)]),
            box(-1901, 383, -1871, 402),
            rectangle(-1379, 266, 93, 53, -0.1654),
            box(-1398, 284, -1367, 303),
            box(-1374, 385, -1359, 397),
            box(-1355, 406, -1344, 434),
        ]
    )
    forbidden = unary_union(
        [
            forecourts,
            blocks.buffer(0.98),
            water.buffer(1.15),
            fields.buffer(1.08),
            hard.buffer(0.37),
            rectangle(-1142, 130, 153, 84, 0.21),
            rectangle(-1241, 456, 190, 35, 0.15),
            rectangle(-1366, 407, 60, 41),
            rectangle(-1530, 248, 98, 67, -0.139),
            rectangle(-2385, 439, 90, 80, -0.122),
            rectangle(-2387, 337, 92, 88, -0.122),
            rectangle(-1115, 430, 64, 125, 0.25),
            rectangle(-1165, 440, 30, 72, 0.25),
        ]
    )
    for g in [forbidden, hard, water, core, corebuf, blocks, fields]:
        prepare(g)
    buckets = defaultdict(list)

    def rail_zone(x, z):
        if x < -1580 or x > -460:
            return False
        for x0, z0, a in [(-1116.02, 437.85, 0.247), (-772.98, -913.79, 0.253)]:
            u = (x - x0) * cos(a) + (z - z0) * sin(a)
            v = -(x - x0) * sin(a) + (z - z0) * cos(a)
            if (
                abs(v) < 54
                and abs(u + 2.775) < 16.5
                or abs(v) < 10
                and abs(u + 2.775) < 54
                or -45 < u < -33
                and -35 < v < 5
            ):
                return True
        return abs((x + 1116.02) * 0.9693 + (z - 437.85) * 0.246 + 2.775) < 9.3

    def plantable(x, z, mind=4.3):
        if contains_xy(forbidden, x, z) or rail_zone(x, z):
            return False
        for i in range(int(x // 7) - 1, int(x // 7) + 2):
            for j in range(int(z // 7) - 1, int(z // 7) + 2):
                for a, b in buckets[(i, j)]:
                    if (x - a) ** 2 + (z - b) ** 2 < mind**2:
                        return False
        return True

    def tree(x, z, t=None, sz=1, mind=4.5):
        if not plantable(x, z, mind):
            return False
        t = t or rng.choice(["plane0", "plane1", "plane1", "osmanthus"])
        h = sz * rng.uniform(0.90, 1.19)
        kw = rng.uniform(0.82, 1.16)
        col = rng.choice(
            [0xC6E79C, 0xC1EBCC, 0xB5D289, 0xDAF5BF, 0xE3E79A, 0x9FC593, 0xE1CC8C, 0xC2E7B2, 0xE9EDBD]
        )
        m.place(t, x, 0, z, rng.random() * pi * 2, h * kw, h, h * kw, col)
        r = (0.15 if t == "osmanthus" else 0.237) * h
        D["trees"].append([round(x, 2), round(z, 2), round(r, 2)])
        buckets[(int(x // 7), int(z // 7))].append((x, z))
        return True

    def lamp(x, z, ang, size=1):
        if contains_xy(traffic_forbid, x, z) or rail_zone(x, z):
            return
        m.place("lamp", x, 0.014, z, ang, size)
        D["lamps"].append([round(x, 2), round(z, 2), round(ang, 3), size])

    traffic_forbid = unary_union(
        [
            forecourts,
            blocks,
            fields,
            water,
            unary_union(tunholes),
            rectangle(-1120, 127, 55, 67),
            rectangle(-1363, 403, 53, 28),
        ]
    )
    prepare(traffic_forbid)
    for i, line, w, paved, inside, typ in roads:
        if (
            not paved
            or line.length < 13
            or i
            in [
                "1498513299",
                "1498513298",
                "1498513300",
                "1057158537",
                "eastin",
                "eastout",
                "590302086",
            ]
        ):
            continue
        if not inside and typ in ["service", "unclassified", "residential"]:
            continue
        for t in np.arange(6, line.length - 4, 8.88 if inside else 16):
            a = line.interpolate(t - 1.1).coords[0]
            b = line.interpolate(t + 1.1).coords[0]
            ang = atan2(b[1] - a[1], b[0] - a[0])
            c = line.interpolate(t).coords[0]
            for s in [-1, 1]:
                x, z = xz(*c, ang, 0, (w / 2 + rng.uniform(3.1, 4.7)) * s)
                t1 = (
                    "plane1"
                    if i in ("586028697", "586028701", "971606038", "404874360")
                    else rng.choice(["plane0", "plane1"])
                )
                tree(x, z, t1, 1.02 if inside else 0.94, 5.3)
                if i in ("586028697", "586028701", "971606038", "682188372") or rng.random() < 0.18:
                    x, z = xz(*c, ang, 3.3, (w / 2 + 3.44) * s)
                    tree(x, z, "osmanthus", 0.68, 2.7)
        for j, t in enumerate(np.arange(8, line.length - 4, 27.5 if inside else 39)):
            a = line.interpolate(t - 1.1).coords[0]
            b = line.interpolate(t + 1.1).coords[0]
            ang = atan2(b[1] - a[1], b[0] - a[0])
            c = line.interpolate(t).coords[0]
            for s in [-1, 1] if w > 8.7 else [-1 if j % 2 else 1]:
                x, z = xz(*c, ang, 0, (w / 2 + 0.94) * s)
                if not contains_xy(drive_for_lamps, x, z):
                    lamp(x, z, ang - s * pi / 2, 1 if inside else 1.17)
                if j % 4 == 2 and inside:
                    x, z = xz(*c, ang, 2.1, (w / 2 + 1.66) * s)
                    if not contains_xy(traffic_forbid, x, z) and not contains_xy(drive_for_lamps, x, z):
                        m.place("bench", x, 0.04, z, ang + (pi if s == 1 else 0))
                        x, z = xz(x, z, ang, 1.81, 0)
                        m.place("bin", x, 0.045, z, ang + (pi if s == 1 else 0))
    for _ in range(12900):
        x = rng.uniform(-3290, -1010)
        z = rng.uniform(-163, 1130)
        if not contains_xy(corebuf, x, z):
            continue
        if contains_xy(core, x, z) and rng.random() < 0.49:
            continue
        if tree(x, z, sz=rng.uniform(0.72, 1.35), mind=6.05) and rng.random() < 0.34:
            for j in range(rng.randrange(2, 6)):
                u = x + rng.uniform(-4.5, 4.5)
                v = z + rng.uniform(-4.5, 4.5)
                if not contains_xy(forbidden, u, v):
                    m.place("shrub", u, 0, v, rng.random() * pi, rng.uniform(0.68, 1.87))
    for _ in range(5500):
        x = rng.uniform(-3800, -220)
        z = rng.uniform(-1360, 1880)
        if not contains_xy(corebuf, x, z) and ((x + 1116) * 0.970 + (z - 438) * 0.242) ** 2 > 22**2:
            tree(x, z, sz=rng.uniform(0.83, 1.42), mind=8.7)


def furniture(drive, hard, water, blocks, fields):
    global drive_for_lamps
    drive_for_lamps = drive.buffer(0.28)
    prepare(drive_for_lamps)
    prototypes()
    plant(hard, water, blocks, fields)
    road_signs = [
        (-1185, 463.8, 0.163, "龙山北路", "LONGSHAN BEILU"),
        (-1333, 440.5, 0.16, "东苑南门  ↑", "SOUTH GATE"),
        (-1587, 389.5, -0.145, "气象楼  ↑", "METEOROLOGY"),
        (-1310, 140.4, -0.116, "←  东苑体育馆", "GYMNASIUM"),
        (-1615, 175, -0.12, "中苑  ←", "CENTRAL CAMPUS"),
        (-1885, 227, -0.12, "→  东苑", "EAST CAMPUS"),
        (-2373, 494.8, pi - 0.22, "图书馆  ↑", "LIBRARY"),
        (-2564, 307, -0.12, "←  西苑", "WEST CAMPUS"),
        (-1903, 241, -0.15, "明德楼", "MINGDE"),
        (-1434, 152, -0.11, "行政楼  →", "ADMINISTRATION"),
    ]
    for x, z, yaw, label, caption in road_signs:
        b = m.at(x, z)
        b.rod((x, 0, z), (x, 3, z), 0.057, 0xB9C5CF, sides=6)
        b.cube(x, 2.72, z, 3.06, 1.03, 0.12, 0x1B4E63, yaw, True)
        px, pz = xz(x, z, yaw, 0, 0.066)
        sign(label, px, 2.72, pz, 3.02, 1.013, yaw, "road", caption)
        px, pz = xz(x, z, yaw, 0, -0.066)
        sign(
            label.replace("←", "a").replace("→", "←").replace("a", "→"),
            px,
            2.72,
            pz,
            3.02,
            1.013,
            yaw + pi,
            "road",
            caption,
        )
    # Gateway off Longshan Road; two exits remain in line with the survey.
    x, z = -1364.92, 407.56
    yaw = -0.129
    b = m.at(x, z)
    window = m.at(x, z, "window")
    for off in [-20.7, -7.5, 7.5, 20.7]:
        u, v = xz(x, z, yaw, off, 0)
        b.cube(u, 2.44, v, 1.45, 4.88, 1.8, 0xBCBDBB, yaw)
        b.cube(u, 4.92, v, 1.7, 0.19, 2.18, 0xDFDBD5, yaw)
        b.cube(u, 0.5, v, 1.61, 0.96, 1.98, 0x626974, yaw)
        block(outline(rectangle(u, v, 1.61, 1.98, yaw)), 5)
    b.cube(x, 2.12, z, 12.8, 4.19, 4.4, 0x838E90, yaw)
    window.cube(x, 2.45, z, 12.99, 1.91, 4.52, 0x335364, yaw)
    b.cube(x, 4.29, z, 15.65, 0.36, 5.2, 0xE9E8DC, yaw, True)
    block(outline(rectangle(x, z, 12.8, 4.4, yaw)), 4.49)
    for s in [-1, 1]:
        k = xz(x, z, yaw, 0, 2.68 * s)
        sign(
            "南京信息工程大学 · 东苑南门",
            k[0],
            4.02,
            k[1],
            12.34,
            1.23,
            yaw + (pi if s == -1 else 0),
            "gate",
            "NANJING UNIVERSITY OF INFORMATION SCIENCE & TECHNOLOGY",
        )
    # Landscaped roundabout on the weather building's axis.
    x, z = -1529.29, 292.03
    b = m.at(x, z)
    for r, h, c in [
        (16.43, 0.22, 0xA0A3A1),
        (15.98, 0.246, 0x628047),
        (10, 0.4, 0xB3B5B0),
        (9.61, 0.43, 0x658D92),
        (3.16, 0.66, 0x9F9D98),
    ]:
        b.rod((x, -0.04, z), (x, h, z), r, c, sides=64)
        # Keep the solid ledge, shallow basin and column plinth under walkers and wheels.
        D.setdefault("steps", []).append(
            [[[round(u, 3), round(v, 3)] for u, v in arc(x, z, r, n=64)[:-1]], h]
        )
    for t in np.arange(0, 2 * pi, 0.109):
        u, v = xz(x, z, t, 13.45, 0)
        m.place(
            "shrub", u, 0.22, v, t, 1.43, 1.24, 1.43, 0xEECC9C if int(t * 10) % 3 == 1 else 0xDAFFBD
        )
    for a in [0, pi / 3, 2 * pi / 3]:

        def tip(t):
            dx = 4.1 * cos(t)
            dy = 5.1 * sin(t)
            return (
                x + cos(a) * dx + sin(a) * dy * 0.49,
                5.82 + dy * 0.86,
                z + sin(a) * dx - cos(a) * dy * 0.49,
            )

        for t in range(40):
            b.rod(tip(t * 2 * pi / 40), tip((t + 1) * 2 * pi / 40), 0.139, 0xD2A059, sides=7, cap=False)
    b.rod((x, 0.63, z), (x, 6.82, z), 0.57, 0x997557, 0.14, 16)
    circle(x, z, 2.34, 6)
    # Background silhouette, outside the survey. Never create an invisible boundary.
    ridge = m.batch("distant")
    for ring in range(2):
        p = []
        q = []
        for k in range(181):
            a = k * 2 * pi / 180
            d = 3050 + ring * 850 + 175 * cos(5 * a) - 200 * sin(3 * a)
            h = (
                95
                + 90 * cos(a - 0.61)
                + 24 * sin(8 * a)
                + 19 * sin(15 * a)
                + rng.uniform(0, 27)
                + ring * 67
            )
            p.append((-1730 + d * cos(a), -4, 313 + d * sin(a)))
            q.append((-1730 + (d + 410) * cos(a), h, 313 + (d + 410) * sin(a)))
        for k in range(180):
            ridge.quad(p[k], q[k], q[k + 1], p[k + 1], 0x879A86)
