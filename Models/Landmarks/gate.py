"""East gate. Scale from the two mapped lane axes; nine-column front elevation
and colour are interpreted from two NUIST publications listed in README.md."""

from geometry import *

stone = mat("Granite", "c9beb1")
hi = mat("CarvedPale", "e2d9ce")
md = mat("CarvedWarm", "b6aa9b")
dark = mat("ShadowLine", "8f8375")
sand = mat("InscriptionRock", "d6af91")
sand2 = mat("RockVein", "ba937b")
sand3 = mat("RockCap", "e7c4a1")
sign = mat("Bronze", "c09340", "metal")
gold = mat("GoldName", "f7c65b", "glow")
glass = mat("GateGlass", "466277", "glass")
cool = mat("MetalFrame", "748994", "metal")
paint = mat("StoneRim", "e1dbcd")
char = mat("Linings", "4c5656")
black = mat("GateShade", "2c383e")
grass = mat("HedgeTrim", "5b7738")
planter = mat("Hedge", "688345")


def sculpture(m, x, y, z, sgn):
    # A pair of squat bixie guardians with hooked tail, flared wings and swept horn.
    mm = m.place(x, y, z, sgn * 0.12)
    mm.box(md, 0, 0, 0, 1.58, 1.7, 0.12)
    mm.box(hi, 0, 0, 0.12, 1.52, 1.65, 0.12)
    for i in [-1, 1]:
        for j in [-1, 1]:
            mm.box(md, 0.25 * i, 0.38 * j, 0.24, 0.25, 0.32, 0.26)
            mm.ball(stone, (0.25 * i, 0.38 * j - 0.08, 0.30), 0.15, 0.22, 0.08, n=7, h=4)
        mm.ball(md, (0.31 * i, 0.25, 0.59), 0.28, 0.39, 0.36, n=7, h=5)
        mm.tube(hi, (0.22 * i, -0.22, 0.56), (0.54 * i, 0.41, 1.04), 0.20, n=7, r2=0.025)
        for w in range(2):
            mm.tube(
                stone,
                (0.33 * i, -0.25, 0.59 - w * 0.08),
                (0.52 * i, 0.44, 0.94 - w * 0.13),
                0.11,
                n=6,
                r2=0.03,
            )
        mm.tube(stone, (0.22 * i, -0.31, 1.08), (0.33 * i, -0.17, 1.27), 0.12, n=6, r2=0.02)
    mm.ball(stone, (0, 0, 0.67), 0.40, 0.64, 0.38, n=8, h=4)
    mm.ball(md, (0, -0.31, 0.94), 0.44, 0.39, 0.37, n=9, h=5)
    mm.ball(hi, (0, -0.55, 1.01), 0.36, 0.31, 0.30, n=10, h=5)
    mm.ball(stone, (0, -0.8, 0.94), 0.25, 0.18, 0.13, n=8, h=4)
    for s in [-1, 1]:
        mm.ball(dark, (s * 0.15, -0.78, 1.105), 0.045, 0.035, 0.04, n=6, h=3)
    mm.tube(stone, (0, -0.33, 1.2), (0, 0.10, 1.46), 0.12, 7, 0.015)
    mm.loop(
        stone,
        [(0, 0.51, 0.59), (0, 0.8, 0.76), (0.04, 0.70, 1.05), (0.12, 0.50, 1.15), (0.2, 0.42, 1.07)],
        0.08,
        6,
        False,
    )


def globe(m, x, y, z, tilt=0):
    m.cyl(dark, x, y, z, 0.32, 0.14, 14)
    m.cyl(stone, x, y, z + 0.14, 0.26, 0.16, 14, r2=0.38)
    r = 0.825
    z += 1.05
    m.ball(md, (x, y, z), r * 0.98, n=14, h=8)

    def loc(a, b, c):
        co = cos(tilt)
        si = sin(tilt)
        return (x + r * (a * co - c * si), y + r * b, z + r * (a * si + c * co))

    for i in range(4):
        a = pi * i / 4 + 0.4
        m.loop(
            hi,
            [
                loc(cos(t) * cos(a), cos(t) * sin(a), sin(t))
                for t in np.linspace(0, TAU, 18, endpoint=False)
            ],
            0.04,
            4,
        )
    for i in [-1, 0, 1]:
        a = i * 0.59
        m.loop(
            stone,
            [
                loc(cos(a) * cos(t), cos(a) * sin(t), sin(a))
                for t in np.linspace(0, TAU, 20, endpoint=False)
            ],
            0.057 if not i else 0.031,
            4,
        )
    m.loop(
        hi,
        [
            loc(cos(t) * 1.06, sin(t) * 0.64, sin(t) * 0.85)
            for t in np.linspace(0, TAU, 20, endpoint=False)
        ],
        0.05,
        5,
    )


def column(m, x, y, h, r, kind):
    m.extras.setdefault("columns", []).append(m.uv(x, y) + [round(r * 1.09, 3)])
    # The cylindrical shaft is framed by profiled, layered bases and capitals.
    m.cyl(stone, x, y, -0.15, r, h + 0.15, 24, cap=False)
    for z0, height, b, t, M in [
        (0, 0.21, 1.13, 1.13, md),
        (0.21, 0.07, 1.14, 1.14, hi),
        (0.28, 0.15, 1.07, 1, stone),
        (0.44, 0.035, 1.04, 1.04, dark),
        (0.475, 0.10, 1.05, 1.05, hi),
        (h - 2.31, 0.08, 1.02, 1.02, dark),
        (h - 2.22, 0.12, 1.045, 1.045, hi),
        (h - 2.1, 0.05, 1.02, 1.02, md),
        (h - 1.8, 0.13, 1.06, 1.06, hi),
        (h - 0.52, 0.10, 1.03, 1.03, md),
        (h - 0.40, 0.17, 1.07, 1.15, hi),
        (h - 0.22, 0.13, 1.15, 1.15, stone),
        (h - 0.085, 0.085, 1.13, 1.13, hi),
    ]:
        m.cyl(M, x, y, z0, r * b, height, 18, r2=r * t, cap=False)
    m.cyl(md, x, y, h - 0.005, 1.13 * r, 0.025, 18, cap=True)
    for i in range(6):
        a = i * pi / 3
        bn = m.place(x, y, h - 1.03, a)
        bn.ball(md, (0, -0.993 * r, 0), 0.32, 0.073, 0.21, n=7, h=4)
        bn.ball(hi, (0, -1.044 * r, 0.015), 0.24, 0.057, 0.16, n=6, h=4)
    # Low-profile cloud curls follow geodesic bands on the surface, rather than decals.
    for k in range(8):
        start = (x * 0.3) + k * 1.28
        cz = 0.97 + k * (h - 3.75) / 7
        for l in (0, pi):
            a = start + l

            def clk(u, v):
                return arc(x, y, cz + v, r + 0.009, a + u / r)

            pts = []
            for j in range(13):
                t = j / 12
                f = t * TAU * 1.13
                pts.append(clk((0.018 + 0.37 * t) * cos(f), (0.018 + 0.31 * t) * sin(f)))
            pts.extend(
                [clk(0.49, 0.14), clk(0.73, -0.08), clk(0.93, -0.18), clk(1.16, -0.13), clk(1.47, 0.01)]
            )
            m.loop(hi if (k % 2) == 0 else md, pts, 0.040, 4, False)
            m.loop(
                md,
                [clk(0.45, 0.08), clk(0.63, -0.13), clk(0.84, -0.225), clk(1.08, -0.20)],
                0.025,
                3,
                False,
            )
    if kind == "bixie":
        sculpture(m, x, y, h, 1 if x > 0 else -1)
    elif kind == "globe":
        globe(m, x, y, h, (-0.28 if x < 0 else 0.28) if x else 0.63)


def rock(m):
    outline = [
        (-7.85, 0.24),
        (-8.16, 0.43),
        (-8.20, 1.46),
        (-8.12, 2.1),
        (-7.78, 2.21),
        (-7.36, 2.79),
        (-6.3, 2.87),
        (-5.79, 2.77),
        (-4.85, 2.89),
        (-2.36, 2.91),
        (-1.95, 3.10),
        (-0.93, 3.075),
        (-0.23, 3.00),
        (0.82, 3.20),
        (2.23, 3.17),
        (3.03, 3.37),
        (3.92, 3.34),
        (4.69, 3.08),
        (5.82, 2.89),
        (6.98, 2.91),
        (7.44, 2.74),
        (7.86, 2.24),
        (7.99, 2.14),
        (8.10, 1.56),
        (8.25, 1.03),
        (8.11, 0.52),
        (7.6, 0.28),
        (6.5, 0.20),
        (-5.66, 0.22),
    ]
    for tri in triangulate(Polygon(outline)):
        m.tri2(sand, tri, -4.13)
        m.tri2(sand2, tri, -2.15, False)
    for j, ((x, z), (u, w)) in enumerate(zip(outline, outline[1:] + outline[:1])):
        y = -3.78 + 0.13 * sin(j * 1.46)
        ny = -3.78 + 0.13 * sin((j + 1) % len(outline) * 1.46)

        def edge(a, b):
            return a * (1.024 + 0.014 * cos(3.52 * a)), b * 1.06 - 0.08

        a, b = edge(x, z)
        c, d = edge(u, w)
        M = (sand2, sand, sand3, sand)[j % 4]
        m.face(M, (x, -4.13, z), (u, -4.13, w), (c, ny, d))
        m.face(sand3, (x, -4.13, z), (c, ny, d), (a, y, b))
        m.face(sand2, (a, y, b), (c, ny, d), (u, -2.15, w))
        m.face(M, (a, y, b), (u, -2.15, w), (x, -2.15, z))
    m.text(sign, "南京信息工程大学", 0.03, -4.144, 1.50, 1.675, 1.47, 1.827, tol=0.005)
    m.text(gold, "南京信息工程大学", 0, -4.164, 1.534, 1.65, 1.46, 1.827, tol=0.005)
    m.rect_blocker(0, -3.11, 16.45, 2.13)
    for side in (-1, 1):
        m.box(rockbed, side * 9.71, -2.59, 0.15, 2.45, 2, 0.19)
        for d in range(8):
            x = side * (8.68 + d * 0.30)
            m.ball(
                grass if d % 2 else planter,
                (x, -2.64 + 0.15 * sin(d), 0.45),
                0.52,
                0.73,
                0.23 + 0.07 * cos(2 * d),
                n=7,
                h=4,
            )


rockbed = mat("Cladding", "947663")


def gatehouse(m):
    m.box(md, 0, 0.2, -0.18, 6.4, 5.4, 6.33)
    for side in (
        m.place(0, -2.5),
        m.place(0, 2.9, 0, pi),
        m.place(-3.2, 0.2, 0, -pi / 2),
        m.place(3.2, 0.2, 0, pi / 2),
    ):
        d = 6.4 if abs(side.rot[3]) > 0.1 else 5.4
        side.panel(glass, 0, -0.025, 0.52, d - 0.45, 4.75)
        for x in span(6, (d - 0.45) / 5):
            side.box(paint, x, -0.087, 0.4, 0.10, 0.125, 4.94)
        for z in [0.51, 2.49, 2.8, 3.5, 5.25]:
            side.box(paint, 0, -0.11, z, d - 0.35, 0.13, 0.11)
    m.box(dark, 0, 0.2, 5.4, 6.8, 5.95, 0.13, bottom=True)
    m.box(stone, 0, 0.2, 5.53, 7.0, 6.0, 0.63, bottom=True)
    m.box(hi, 0, 0.2, 6.13, 7.11, 6.12, 0.11, bottom=True)
    m.box(md, 0, 0.2, 6.25, 5.4, 4.7, 0.35)
    m.rect_blocker(0, 0.2, 6.4, 5.4)


def make():
    m = Model("east_gate", [-1119.435, 125.625], math.degrees(atan2(28.51, 6.57)))
    m.box(dark, 0, 0.02, -0.18, 25.06, 10.15, 0.25)
    m.box(stone, 0, 0.12, 0.066, 24.85, 9.05, 0.18)
    m.step(0, 0.12, 24.85, 9.05, 0.246)
    for i in range(-4, 5):
        k = abs(i)
        x = (1 if i >= 0 else -1) * [0, 6.46, 11.50, 17.95, 24.42][k]
        y = [2.05, 1.48, 0.00, -0.15, -0.48][k]
        column(
            m,
            x,
            y,
            [10.16, 10.61, 11.04, 8.9, 9.10][k],
            [0.93, 0.93, 0.94, 0.81, 0.81][k],
            ["globe", "globe", "bixie", "", ""][k],
        )
    rock(m)
    for side in (-1, 1):
        node = m.place(side * 29.38, 0)
        gatehouse(node)
    m.export()


if __name__ == "__main__":
    make()
