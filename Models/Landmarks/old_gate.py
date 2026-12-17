"""Former Nanjing Institute of Meteorology gate, south end of Shangxian's allée.
Local X follows the east–west road. The front looks south. No overhead element
contributes a blocker. Both lateral passages and the central drive stay open.
"""

from facades import *

CENTER = (-1885.576, 393.448)
AZ = 7.47
travertine = mat("CeramicSurround", "e5d6bf")
shade = mat("ShellReveal", "c9baa4")
grout = mat("ShellJoints", "c5b5a0")
umber = mat("UmberCeramic", "8f563c")
sun = mat("ChocolateClay", "985d43")
glaze = mat("ClayTile", "905941")
groove = mat("FineMortar", "81503d")
lintel = mat("SilverGranite", "999891")
block = mat("MarbleGrey", "a7a49a")
panel = mat("VeinedMarble", "9e9b90")
soffit = mat("WarmIvory", "e0d6c9")
aged = mat("Patina", "746e62")
mould = mat("PierHead", "756e63")
plinth = mat("Sandstone", "b4a18c")
stone = mat("PearlGranite", "c0b5a3")
gold = mat("AgedGold", "dfb865", "metal")
goldside = mat("CastSides", "957344", "metal")
black = mat("BlackLacquer", "17191a")
shadow = mat("ReliefShadow", "543325")
brickdark = mat("Quarry", "83503c")
ink = mat("PatinatedBrass", "92846c", "metal")
trim = mat("AluminiumScreen", "384146", "metal")
lawn = mat("PalePaving", "c7beb1")


def raised(s, text, centers, w, h, front, edge, face="STXINGKA.TTF", depth=0.075):
    """Solid outlines with extruded sides; inner counters are left open."""
    for c, (cx, cz) in zip(text, centers):
        boundaries = {}
        for tri in glyph(c, face, 0.0045):
            pts = [(cx + x * w, -depth, cz + z * h) for x, z in tri]
            a, b, d = pts
            if cross(sub(b, a), sub(d, a))[1] > 0:
                pts.reverse()
            s.face(front, *pts)
            for a, b in zip(pts, pts[1:] + pts[:1]):
                if (b, a) in boundaries:
                    del boundaries[(b, a)]
                else:
                    boundaries[(a, b)] = 1
        for a, b in boundaries:
            aa = add(a, (0, depth + 0.022, 0))
            bb = add(b, (0, depth + 0.022, 0))
            s.face(edge, a, aa, bb, b)


def ceramic(q, w, h, rng):
    # Horizontal runs of different firing batches and a fine running-bond relief.
    for n in range(21):
        z = 0.508 + n * 0.347
        x = -w / 2
        while x < w / 2 - 0.001:
            dx = min(rng.uniform(0.68, 2.11), w / 2 - x)
            q.panel(
                rng.choice((sun, glaze, glaze, umber, glaze)),
                x + dx * 0.5,
                -0.013,
                z,
                dx - 0.008,
                0.345,
            )
            x += dx
    for x in span(54, (w - 0.08) / 54):
        q.panel(groove, x, -0.018, 0.498, 0.006, h - 0.543)
    for z in span(94, (h - 0.54) / 94, 0.498 + (h - 0.54) / 2):
        q.panel(groove, 0, -0.02, z, w - 0.04, 0.007)
    for i in range(126):
        x = rng.uniform(0.19 - w / 2, w / 2 - 0.19)
        z = rng.uniform(0.66, h - 0.07)
        q.panel(rng.choice((sun, groove, glaze)), x, -0.022, z, 0.086, 0.047)


def piers(m):
    for x in (-3.216, 3.216):
        for y in (-2.396, 2.585):
            p = m.place(x, y)
            p.box(mould, 0, 0, -0.099, 0.674, 0.67, 0.297)
            p.box(stone, 0, 0, 0.199, 0.808, 0.88, 0.181, bottom=True)
            for j in range(8):
                p.box(
                    (stone, block, stone, stone, block, stone, stone, stone)[j],
                    0,
                    0,
                    0.383 + j * 0.643,
                    0.784,
                    0.849,
                    0.64,
                )
                p.box(aged, 0, 0, 0.366 + j * 0.643, 0.776, 0.842, 0.026)
            p.box(mould, 0, 0, 5.524, 0.783, 0.858, 0.398)
            p.box(panel, 0, 0, 5.922, 0.902, 0.923, 0.092, bottom=True)
            p.rect_blocker(0, 0, 0.804, 0.877)
    for x in (-6.081, 6.081):
        b = m.place(x, -3.323)
        b.cyl(mould, 0, 0, 0.059, 0.391, 0.125, 16, 0.318)
        b.ball(stone, (0, 0, 0.456), 0.355, n=16, h=9)
        b.panel(red, 0, -0.361, 0.449, 0.237, 0.066)
        m.extras.setdefault("columns", []).append([*b.uv(0, 0), 0.361])


def lintels(m, rng):
    for j in (0, 1):
        s = m.place(0, 2.58 if j else -2.487, 0, pi * j)
        s.box(umber, 0, 0.09, 6.005, 13.62, 0.941, 1.884, bottom=True)
        s.box(soffit, 0, 0.05, 5.94, 13.35, 0.788, 0.068, bottom=True)
        if j == 1:
            s.box(brickdark, 0, -0.389, 6.054, 13.47, 0.069, 0.082)
            continue
        # Pale granite signboard with subtle veining and a black brush inscription.
        k = s.place(0, -0.419)
        k.box(lintel, 0, 0.025, 6.13, 13.41, 0.129, 1.78, bottom=True)
        for n, x in enumerate(span(9, 1.481)):
            k.panel(
                (panel, block, lintel, panel, panel, block, panel, lintel, block)[n],
                x,
                -0.053,
                6.152,
                1.468,
                1.729,
            )
            for _ in range(7):
                dx = rng.uniform(-0.6, 0.6)
                z = rng.uniform(6.173, 7.25)
                k.panel(
                    rng.choice((panel, lintel, block)),
                    x + dx,
                    -0.056,
                    z,
                    rng.uniform(0.018, 0.083),
                    rng.uniform(0.21, 7.824 - z),
                )
        raised(
            k.place(0, -0.069),
            "南京气象学院",
            [(x, 7.003) for x in span(6, 1.429)],
            0.817,
            0.936,
            black,
            dark,
            depth=0.088,
        )


def booth(m):
    q = m.place(6.689, -0.075, 0, -pi / 2)
    q.box(aged, 0, 0.082, 0.08, 5.63, 0.258, 5.84)
    q.box(frame, 0, -0.032, 0.078, 5.176, 0.089, 2.569)
    storefront(q.place(0.856, -0.089), 2.246, 0.113, 2.424, 2)
    windows(q, -1.419, 0.881, 1.674, 1.436, y=-0.076, cols=2, palette=(sea,))
    stripes(q, 0, 4.243, 1.914, 1.292, y=-0.075, count=7)
    q.box(ink, -2.401, -0.111, 0.81, 0.445, 0.058, 1.093)
    q.box(silver, -2.401, -0.121, 1.457, 0.372, 0.051, 0.242)


def make():
    rng = random.Random(905)
    m = Model("old_gate", CENTER, AZ)
    m.box(lawn, 0, 0, 0.011, 25.96, 9.485, 0.066)
    for x in span(27, 0.918):
        m.floor(grout, x, 0, 0.078, 0.018, 9.46)
    for y in span(9, 0.997):
        m.floor(plinth, 0, y, 0.079, 25.78, 0.015)
    for x in (-5.20, 0, 5.20):
        m.ring(stone, x, -3.54, 0.081, 0.971, 0.056, 0.009, 28)
    for sign in (-1, 1):
        # Recessed masonry on the flanks of the opening with porcelain end returns.
        s = m.place(9.58 * sign, 0)
        s.box(plinth, 0, 0, 0.018, 5.792, 5.822, 0.491)
        s.box(umber, 0, 0, 0.501, 5.792, 5.802, 7.327)
        front = s.place(0, -2.901)
        ceramic(front, 5.78, 7.808, rng)
        for z in [0.501, 7.781]:
            front.box(brickdark, 0, -0.014, z, 5.772, 0.047, 0.051)
        back = s.place(0, 2.901, 0, pi)
        for j in range(20):
            back.panel(glaze, 0, -0.009, 0.531 + 0.358 * j, 5.78, 0.344)
        side = m.place(12.613 * sign, 0)
        side.box(travertine, 0, 0, 0.003, 0.876, 7.909, 7.819)
        side.box(plinth, 0, 0, 0, 0.907, 7.941, 0.372)
        outside = side.place(0.438 * sign, 0, 0, sign * pi / 2)
        for z in np.arange(0.386, 7.801, 0.113):
            outside.panel(grout, 0, -0.006, z, 7.896, 0.008)
        s.rect_blocker(0, 0, 5.79, 5.83)
        side.rect_blocker(0, 0, 0.906, 7.933)
        motto = ("好学", "勤奋") if sign < 0 else ("朴素", "艰苦")
        for x, t in zip((-1.041, 1.041), motto):
            raised(
                front.place(x + sign * 0.136, -0.059),
                t,
                [(0, 6.094), (0, 4.342)],
                0.895,
                0.902,
                gold,
                goldside,
                face="simkai.ttf",
                depth=0.106,
            )
    # The frame is a single clear span. Its underside is visible from a walking camera.
    m.box(travertine, 0, 0, 7.804, 26.102, 7.915, 0.773, bottom=True)
    m.box(shade, 0, 0, 7.783, 24.368, 7.928, 0.026, bottom=True)
    m.box(aged, 0, 0, 8.576, 26.138, 7.986, 0.057, bottom=True)
    m.floor(rubber, 0, 0, 8.636, 25.797, 7.613)
    for side in (-1, 1):
        f = m.place(0, side * 3.962, 0, pi if side > 0 else 0)
        for x in span(104, 0.249):
            f.panel(grout, x, -0.004, 7.821, 0.008, 0.741)
        for z in span(7, 0.106, 8.188):
            f.panel(grout, 0, -0.005, z, 26.073, 0.006)
        for n in range(28):
            x = rng.uniform(-12.82, 12.82)
            height = rng.uniform(0.069, 0.286)
            f.panel(shade, x, -0.007, 8.576 - height, rng.uniform(0.016, 0.082), height)
    for x in (-3.216, 3.216):
        m.box(umber, x, 0.057, 6.004, 0.438, 5.183, 1.919, bottom=True)
    for x in (-4.845, 0, 4.845):
        m.box(shade, x, 0, 7.674, 2.436, 4.02, 0.137, bottom=True)
        m.box(peach, x, 0.025, 7.633, 0.359, 1.258, 0.045, bottom=True)
    piers(m)
    lintels(m, rng)
    booth(m)
    m.export()


if __name__ == "__main__":
    make()
