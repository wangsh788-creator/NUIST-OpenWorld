"""West campus information science tower and Linjiang podium.
19 floors to tower / 6 to plinth, per https://news.nuist.edu.cn/info/1002/121088.htm.
Oblique views 05, 22 and 27; layout from OSM 1245445293 and survey 44.
The blue-and-white roundels are geometry approximations for the distant signage.
"""

from facades import *

stone = mat("Granite", "c0bfbd")
steel = mat("DoveMetal", "a9adaf", "metal")
shade = mat("Pier", "9c9ea1")
frit = mat("CeramicFrit", "7c8a91", "glass")
pane = mat("Graphite", "39424d", "glass")
tint = mat("MutedBlue", "536778", "glass")
neon = mat("IndigoLED", "5749ff", "glow")
neoncore = mat("BlueLED", "a1a4ff", "glow")
blue = mat("Ultramarine", "194f91")
grass = mat("RoofGarden", "678051")
hedge = mat("Privet", "455c3b")
label = mat("Sign", "f4f6f0", "glow")
glaze = (deep, tint, pane, sea, sky)


def emblem(s, x, z, r, y):
    def dot(a, b, R, c):
        s.tube(c, (x, y + a, z), (x, y + b, z), r * R, 28, cap=True)

    dot(0.19, 0.084, 1.06, slate)
    dot(0.089, 0.012, 1.02, fog)
    dot(0.012, -0.012, 0.81, blue)
    # Asymmetrical gales and wave marks, modelled as folded strips.
    for k, theta in [(0.05, 0), (0.27, 0.7), (-0.17, -0.55)]:
        for i in range(9):
            u = (i / 9 - 0.5) * 1.25
            v = ((i + 1) / 9 - 0.5) * 1.25

            def f(a, h):
                return x + a * r, y - 0.045, z + (k + h + 0.145 * sin(a * 5 + theta)) * r

            s.face(label, f(u, -0.035), f(v, -0.035), f(v, 0.04), f(u, 0.04))


def panes(s, rng, x, w, n, floor, top, bay, fr=True, lightChance=0.11):
    pitch = w / n
    for j in range(floor, top):
        z = 4.42 + (j - 1) * 3.965
        for mid in span(n, pitch, x):
            windows(
                s,
                mid,
                z + 0.74,
                bay,
                2.24,
                rng,
                cols=2 if bay >= 1.7 else 1,
                lightChance=lightChance,
                palette=glaze,
                framed=fr,
            )
            if fr:
                s.panel(shade, mid, -0.033, z + 0.12, bay + 0.085, 0.534)


def grid(s, x, y, z, w, h, n, nz, glass=tint):
    s.panel(glass, x, y, z, w, h)
    for q in span(n + 1, w / n, x):
        s.panel(frame, q, y - 0.028, z, 0.071, h)
    for q in span(nz + 1, h / nz, z + h * 0.5):
        s.panel(frame, x, y - 0.031, q, w, 0.075)


def tilejoints(s, x, w, z, h, pitch=1.43):
    count = round(w / pitch)
    for q in span(count, w / count, x):
        s.panel(putty, q, -0.012, z, 0.019, h)
    for q in np.arange(0.95, h, 0.985):
        s.panel(putty, x, -0.01, z + q, w, 0.016)


def tech(m):
    r = random.Random(522)
    # All dimensions below are relative to the NW corner of the footprint.
    p = m.place(-27.5, 80)
    h = 24.26
    H = 78.4
    # Long six-storey teaching bar. The northern end is also the tower base.
    p.box(stone, 5.48, -79.96, -0.19, 10.96, 159.92, h + 0.19)
    p.box(stone, 14.97, -126.76, -0.19, 8.04, 66.36, h + 0.19)
    p.box(stone, 11.68, -81.2, -0.19, 1.5, 24.8, h + 0.19)
    p.building_blocker(5.5, -80, 11, 160)
    p.building_blocker(15, -126.78, 8, 66.43)
    p.building_blocker(11.64, -81.25, 1.46, 24.93)
    # Roof over long bar, perimeter planters, sunken central well
    for x, y, w, d in [(5.48, -57.7, 10.96, 73.4), (9.51, -126.67, 19, 66.48)]:
        pp = p.place(x, y)
        pp.floor(light, 0, 0, h + 0.014, w, d)
        for u in [-1, 1]:
            pp.box(putty, u * (w / 2 - 0.23), 0, h, 0.43, d, 0.78)
            pp.box(grass, u * (w / 2 - 0.89), 0, h, 0.97, d, 0.37)
            pp.box(hedge, u * (w / 2 - 0.92), 0, h + 0.34, 0.59, d, 0.44)
    west = p.place(0, -80, 0, -pi / 2)
    # Long front with rows of paired windows and ventilation bands.
    for k, (x, w, n) in enumerate([(-66, 24, 7), (-22, 61.8, 18), (29.4, 40.2, 12), (64, 27.85, 8)]):
        panes(west.place(x, 0), r, 0, w, n, 1, 5, 2.36, False, 0.062)
        for mid in span(n, w / n, x):
            if abs(mid + 12) < 6 or abs(mid - 53) < 5:
                continue
            windows(
                west, mid, 0.84, 2.43, 2.54, r, cols=3, lightChance=0.115, palette=glaze, framed=False
            )
        grid(west, x, -0.072, 20.48, w, 2.6, n * 2, 2, pane)
    for z1 in [4.04, 8.12, 15.84, 19.83, 23.64]:
        west.box(light, 0, -0.08, z1, 159.9, 0.34, 0.21)
        west.panel(putty, 0, -0.061, z1 - 0.22, 159.9, 0.20)
    for pos in [-12, 53]:
        g = west.place(pos, 0)
        storefront(g, 8.4, 0.19, 3.65, 6)
        g.box(steel, 0, -1.2, 3.87, 9.4, 2.68, 0.24, bottom=True)
        for dx in [-3.94, 3.94]:
            g.box(slate, dx, -2.23, 0, 0.2, 0.2, 3.93)
        stairs(g, 8.4, 0.58, 0.19, 2, False)
    for y1, y2, x in [(-21.32, -46.8, 10.96), (-68.9, -93.6, 12.42), (-117.8, -159.9, 19)]:
        g = p.place(x, (y1 + y2) * 0.5, 0, pi / 2)
        w = y1 - y2
        for j in range(6):
            z = j * 4.02
            grid(
                g, 0, -0.045, z + 0.8, w - 1.15, 2.78, round(w / 1.48), 2, pane if j in [2, 5] else sea
            )
            g.box(light, 0, -0.11, z + 3.54, w - 0.12, 0.28, 0.22)
        for x1 in [-w * 0.5 + 1, 0, w * 0.5 - 1]:
            g.box(light, x1, -0.072, 0.043, 0.43, 0.32, 24)
    end = p.place(9.5, -159.94)
    panes(end, r, 0, 15, 4, 1, 6, 2.52, False)
    storefront(end, 12, 0.04, 3.8)
    # Low terrace and two east-projecting teaching wings with a high recessed base.
    for j, (x0, y0, w, d) in enumerate([(10.91, -57.82, 31.92, 22.31), (10.91, -105.68, 31.63, 24.11)]):
        q = p.place(x0 + w * 0.5, y0)
        q.box(stone, 0, 0, 3.98, w, d, h - 3.98, bottom=True)
        q.box(shade, -1.32, 0, 0, w - 5.34, d - 1.62, 3.99)
        q.building_blocker(-1.32, 0, w - 5.34, d - 1.62)
        for dy in (-d / 2 + 1.15, d / 2 - 1.15):
            q.box(stone, w / 2 - 1.1, dy, 0, 1.18, 1.18, 4.12)
            q.rect_blocker(w / 2 - 1.1, dy, 1.18, 1.18)
        for side in (-1, 1):
            g = q.place(0, side * d / 2, 0, pi if side == 1 else 0)
            panes(g, r, 0, w - 1.68, 10, 2, 5, 1.9)
            grid(g, 0, -0.045, 4.37, w - 0.66, 3.2, 17, 2, pane)
            grid(g, 0, -0.045, 20.31, w - 0.62, 2.86, 18, 2, pane)
            g.box(light, 0, -0.18, 19.87, w, 0.42, 0.37)
            g.box(light, 0, -0.18, 23.89, w, 0.42, 0.37)
        east = q.place(w / 2, 0, 0, pi / 2)
        panes(east, r, 0, d - 4.85, 7, 2, 5, 1.34)
        grid(east, 0, -0.032, 20.26, d - 0.31, 2.74, 12, 2, pane)
        grid(east, 0, -0.042, 4.63, d - 0.48, 2.57, 12, 2, pane)
        east.box(stone, 0, -0.15, 14.88, d - 0.48, 0.33, 1.93)
        if j == 0:
            east.text(iron, "临江楼", 0, -0.333, 15.84, 1.31, 1.17, 2.02, tol=0.009)
        q.floor(light, 0, 0, h + 0.043, w, d)
        for dx, dy, dxw, dyd in [
            (0, -d / 2 + 0.7, w, 1.1),
            (0, d / 2 - 0.7, w, 1.1),
            (w / 2 - 0.7, 0, 1.12, d),
        ]:
            q.box(putty, dx, dy, h + 0.031, dxw, dyd, 0.46)
            q.box(hedge, dx, dy, h + 0.47, dxw - 0.24, dyd - 0.25, 0.4)
        q.box(putty, -w / 2 + 4.8, 3.1, h, 8.3, 5.1, 2.78)
        q.box(light, -w / 2 + 4.8, 3.1, h + 2.76, 8.53, 5.37, 0.16)
        fanunit(q, -6, -d / 2 + 4, h + 0.05, 4)

    # South and central garden terraces, linked by the elevated waterside walk.
    def handrail(q, w, h=4.069):
        n = max(2, round(w / 1.76))
        for x0 in span(n + 1, w / n):
            q.box(iron, x0, 0, h, 0.067, 0.073, 1.012)
        q.box(rail, 0, 0, h + 0.986, w, 0.071, 0.082, bottom=True)
        q.box(rail, 0, 0, h + 0.338, w, 0.053, 0.055, bottom=True)
        q.panel(sky, 0, -0.031, h + 0.41, w - 0.10, 0.517)

    for x, y, w, d in [
        (30.20, -34, 38.6, 25.42),
        (30.94, -81.21, 37.16, 24.72),
        (34.19, -131.16, 30.62, 27.04),
    ]:
        p.box(shade, x, y, 0, w, d, 4.05)
        p.floor(basalt, x, y, 4.069, w, d)
        # A raised terrace is a solid step, never a vertical wall through the player's head.
        p.step(x, y, w + 0.012, d + 0.012, 4.069)
        e = p.place(x + w / 2, y, 0, pi / 2)
        storefront(e, d * 0.79, 0.13, 3.37, 8)
        e.box(stone, 0, -0.27, 3.55, d, 0.59, 0.55, bottom=True)
        p.box(light, 51.48, y, 3.56, 4.04, d, 0.47, bottom=True)
        p.floor(basalt, 51.48, y, 4.069, 4.06, d)
        p.step(51.48, y, 4.09, d + 0.018, 4.069)
        gap = 5.16
        for sign in [-1, 1]:
            pos = y + sign * (d + gap) * 0.25
            handrail(p.place(53.43, pos, 0, pi / 2), (d - gap) * 0.5)
        s = p.place(53.44, y, 0, pi / 2)
        stairs(s, gap, 9.37, 4.069, 24)
        s.floor(light, 0, -10.43, 0.078, 8.32, 2.18)
    for y, d in [(-57.78, 22.21), (-105.7, 24.27)]:
        p.box(putty, 48.13, y, 3.56, 10.74, d, 0.49, bottom=True)
        p.floor(basalt, 48.13, y, 4.069, 10.74, d)
        p.step(48.13, y, 10.76, d + 0.04, 4.069)
        handrail(p.place(53.43, y, 0, pi / 2), d)
        for dy in [-8.74, 0, 8.74]:
            p.box(stone, 52.41, y + dy, 0, 0.78, 0.78, 3.58)
    # Flight up to the southeast door in frame 05, supported on the raised terrace.
    seat = p.place(46.36, -23.11, 4.069)
    seat.box(stone, 0, 0, 3.87, 4.11, 3.71, 0.38, bottom=True)
    seat.step(0, 0, 4.11, 3.71, 4.25)
    stairs(seat.place(0, -1.84), 4.11, 8.74, 4.25, 25)
    for a in [-1, 1]:
        seat.box(light, 1.76 * a, -1.42, 0, 0.24, 0.28, 4.02)
    # Northern tower: base, tall central shaft and piloti along its eastern water front.
    p.box(stone, 28.48, -10.67, 8.3, 56.93, 21.34, H - 8.3, bottom=True)
    p.box(stone, 21.88, -10.67, -0.135, 43.76, 21.34, 8.45)
    p.building_blocker(27.37, -10.67, 32.9, 21.34)
    p.box(putty, 49.75, -10.67, 3.75, 12, 21.34, 0.45, bottom=True)
    for u in [45.23, 55.81]:
        for v in [-1.74, -10.71, -19.83]:
            p.box(stone, u, v, 0, 1.21, 1.25, 8.36)
            p.rect_blocker(u, v, 1.21, 1.25)
    # Long north elevation. Deep double rows of brise-soleil in photo 22.
    n = p.place(28.475, 0, 0, pi)
    n.box(stone, 0, -0.05, 0, 56.91, 0.15, 24.24)
    for z in [3.91, 7.95, 12.06, 16.08, 19.99]:
        n.panel(shade, 0, -0.16, z, 56.9, 0.15)
    for j in range(1, 6):
        for mid in span(22, 2.43):
            windows(
                n,
                mid,
                4.38 + (j - 1) * 3.96 + 0.5,
                1.46,
                2.31,
                r,
                y=-0.16,
                cols=2,
                lightChance=0.083,
                framed=False,
                palette=glaze,
            )
    for mid in span(20, 2.64):
        if abs(mid - 4.8) < 5.13:
            continue
        windows(n, mid, 0.76, 1.55, 2.52, r, y=-0.13, cols=2, palette=glaze)
    gate = n.place(4.9, -0.16)
    storefront(gate, 10, 0.52, 3.56, 7)
    gate.box(light, 0, -1.2, 4.12, 11.32, 2.65, 0.45, bottom=True)
    gate.text(iron, "临江楼", 0, -0.18, 4.72, 0.92, 0.86, 1.22)
    gate.box(putty, 0, -0.68, 0, 12.5, 1.4, 0.52)
    gate.step(0, -0.68, 12.5, 1.4, 0.52)
    stairs(gate.place(0, -1.36), 12.52, 1.37, 0.52, 4)
    grid(n, -4.5, -0.16, 24.3, 47.23, 3.03, 30, 2, pane)
    # Vertical fins and floor bands are actual geometry for alternating highlights.
    grid(n, -8.51, -0.09, 27.47, 39.47, 40.67, 27, 11, tint)
    for col in range(27):
        x = -28.21 + col * 1.509
        n.box(light, x, -0.324, 27.24, 0.51, 0.59, 40.73)
        n.panel(shade, x + 0.29, -0.60, 27.38, 0.095, 40.45)
    for j in range(10):
        n.panel(frit, -8.52, -0.171, 30.08 + j * 3.82, 39.38, 0.85)
    panes(n, r, 17.3, 11.67, 5, 6, 17, 1.4)
    for mid in span(6, 11.67 / 5, 17.3):
        n.box(light, mid, -0.086, 24.25, 0.21, 0.275, 43.83)
    panes(n, r, 1, 44.38, 10, 17, 19, 2.68)
    n.box(putty, 0.05, -0.015, 77.2, 56.9, 0.21, 0.23)
    grid(n, -25.38, -0.146, 68.02, 6.1, 10.37, 5, 4, pane)
    n.text(label, "南京信息工程大学", 2.9, -0.64, 70.02, 3.29, 3.26, 4.72, tol=0.0065)
    emblem(n, -18.21, 69.99, 1.61, -0.64)
    # Southern elevation as seen across the water.
    south = p.place(28.475, -21.34)
    south.panel(shade, -0.82, -0.051, 8.34, 50.23, 59.53)
    panes(south.place(0, -0.085), r, 1.05, 42.8, 19, 2, 17, 1.28)
    for mid in span(20, 42.8 / 19, 1.05):
        south.box(stone, mid, -0.216, 8.43, 0.51, 0.48, 59.69)
    grid(south, -23.72, -0.171, 24.33, 4.51, 43.54, 2, 21, pane)
    grid(south, 17.89, -0.633, 8.13, 4.58, 7.04, 4, 4, pane)
    south.box(light, 17.89, -1.15, 15.53, 5.23, 2.49, 0.59, bottom=True)
    grid(south, -2.71, -0.159, 68.11, 45.3, 6.77, 20, 4, frit)
    south.box(putty, -1.4, -0.123, 77.16, 54.04, 0.33, 0.22)
    south.text(label, "南京信息工程大学", 0.61, -0.61, 70.75, 3.59, 3.34, 4.89, tol=0.006)
    emblem(south, -21.12, 70.74, 1.65, -0.68)
    # Actual luminous blue reveal and deliberately narrower pale LED core.
    for x, w, y0, a in [
        (26.39, 1.83, -0.27, neon),
        (26.39, 0.45, -0.304, neoncore),
        (27.63, 0.18, -0.308, neoncore),
    ]:
        south.panel(a, x, y0, 5.1, w, 62.93)
    for dx in [25.31, 27.8]:
        south.box(rim, dx, -0.21, 4.38, 0.19, 0.5, 63.57)
    # West short elevation, vertical Chinese sign and roundel.
    w = p.place(0.014, -10.67, 0, -pi / 2)
    panes(w.place(0, -0.117), r, -3.53, 11.21, 5, 6, 19, 1.37)
    grid(w, -3.57, -0.112, 21.99, 12.25, 2.42, 8, 2, pane)
    tilejoints(w, 4.84, 9.64, 24.19, 54.1)
    emblem(w, 6.52, 73.15, 1.54, -0.356)
    for j, c in enumerate("南京信息工程大学"):
        w.text(label, c, 6.52, -0.36, 68.93 - j * 3.83, 2.59, 2.7, tol=0.007)
    e = p.place(56.94, -10.67, 0, pi / 2)
    panes(e, r, 0.39, 16.33, 8, 2, 17, 1.19)
    grid(e, 0.11, -0.106, 68.06, 20.66, 10.28, 13, 6, tint)
    for j in [-9.97, -9.1]:
        e.box(rim, j, -0.11, 4.47, 0.13, 0.44, 63.54)
    e.panel(neon, -9.54, -0.236, 4.59, 0.68, 63.43)
    e.panel(neoncore, -9.36, -0.264, 4.59, 0.19, 63.43)
    # Main roofing and service room
    t = p.place(28.475, -10.67)
    roof(t, 56.91, 21.31, H)
    t.box(stone, 0.31, 0, H, 33.38, 15.51, 1.15)
    t.box(fog, 0.31, 0, H + 1.15, 33.44, 15.68, 0.12)
    t.box(light, -8, 0, H + 1.27, 14.12, 7.07, 1.41)
    fanunit(t, 10, 3, H + 1.27, 4, 0.91)
    for x0 in [-27.6, 27.6]:
        for y0 in [-10, 10]:
            t.cyl(iron, x0, y0, H + 0.52, 0.051, 0.91, n=6)
            t.cyl(peach, x0, y0, H + 1.4, 0.09, 0.142, n=6)


def build():
    x, z = -2808.85, 687.26
    a = math.radians(29.87)
    origin = (round(x + 27.5 * cos(a) + 80 * sin(a), 3), round(z - 27.5 * sin(a) + 80 * cos(a), 3))
    m = Model("technology", origin, 29.87, ["1245445293"])
    tech(m)
    m.export()


if __name__ == "__main__":
    build()
