"""Wende classroom complex. Roof and stair plan from aerials 40 and 43.
The open north/south light wells are not represented in the OSM 478391045 shell;
ground collision is supplied separately to preserve the walkable gardens.
"""

from facades import *

wall = mat("ChalkTile", "e4e5df")
mist = mat("WeatheredRoof", "bbb9b2")
split = mat("ExpansionJoint", "9d9e9c")
bright = mat("RoofEdge", "f8f7ea")
porch = mat("EntranceGranite", "878e93")
walk = mat("Pavers", "b7b3ab")
shadow = mat("ShadyPortal", "344653")
aqua = mat("IceRoof", "acbfca", "metal")
clad = mat("CoolSlate", "465056", "metal")
glaze = mat("BlueGreen", "40606d", "glass")
marble = mat("Plaque", "52565b")
beds = mat("Grass", "72865d")
hedge = mat("Foliage", "536d44")
r = random.Random(410)
H = 26.61


def volume(m, x, y, w, d, h=H, base=-0.09, block=True, c=wall):
    m.box(c, x, y, base, w, d, h - base, bottom=base > 0)
    if block:
        m.building_blocker(x, y, w, d)
    m.floor(mist, x, y, h + 0.026, w - 0.21, d - 0.21)
    m0 = m.place(x, y)
    for k in (-1, 1):
        m0.box(putty, 0, k * (d / 2 - 0.09), h, w, 0.18, 0.529)
        m0.box(light, 0, k * (d / 2 - 0.09), h + 0.53, w + 0.061, 0.214, 0.059)
        m0.box(putty, k * (w / 2 - 0.09), 0, h, 0.18, d, 0.529)
        m0.box(light, k * (w / 2 - 0.09), 0, h + 0.53, 0.214, d, 0.059)
    if w > 5.7:
        for dx in span(max(1, int(w / 4.85)), 4.85):
            m0.floor(split, dx, 0, h + 0.036, 0.034, d - 0.3)
    if d > 5.7:
        for dy in span(max(1, int(d / 5.14)), 5.14):
            m0.floor(split, 0, dy, h + 0.037, w - 0.3, 0.039)


def elevation(g, w, n, kind="flat", lo=0, hi=7, entry=False):
    # One glazed bay per structural span. The central arcade uses continuous ribbons.
    pitch = (w - 0.47) / n
    for j in range(lo, hi):
        z = j * 3.75
        if kind == "ribbon":
            g.panel(shadow, 0, -0.026, z + 0.44, w - 0.36, 2.94)
            g.box(wall, 0, -0.11, z + 0.12, w - 0.24, 0.33, 0.59, bottom=True)
        elif kind == "tiles":
            g.panel(mist, 0, -0.012, z + 0.035, w - 0.21, 0.118)
        if lo == 0 and j == 0 and entry:
            storefront(g, min(8.0, w - 1), 0.12, 3.31, 5)
        for k, mid in enumerate(span(n, pitch)):
            if entry and j == 0 and abs(mid) < 5.06:
                continue
            if kind == "tiles":
                windows(
                    g,
                    mid,
                    z + 0.87,
                    pitch * 0.657,
                    1.83,
                    r,
                    cols=3,
                    lightChance=0.082,
                    palette=(deep, glass, glaze, sea),
                    framed=False,
                    blinds=True,
                )
            elif kind == "ribbon":
                windows(
                    g,
                    mid,
                    z + 0.86,
                    pitch * 0.906,
                    2.12,
                    r,
                    y=-0.063,
                    cols=4 if pitch > 5.4 else 3,
                    lightChance=0.081,
                    palette=(deep, glaze, glass, sky),
                    framed=False,
                )
            elif kind == "slit":
                windows(
                    g,
                    mid,
                    z + 1.17,
                    pitch * 0.326,
                    0.88,
                    r,
                    cols=2,
                    lightChance=0.018,
                    palette=(deep, glass),
                    framed=False,
                    blinds=False,
                )
            else:
                windows(
                    g,
                    mid,
                    z + 0.88,
                    pitch * 0.762,
                    1.94,
                    r,
                    cols=3,
                    lightChance=0.07,
                    framed=False,
                    palette=(glass, glass, glaze, sea),
                )
    if kind == "ribbon":
        for mid in span(n + 1, pitch):
            g.box(wall, mid, -0.182, lo * 3.75, 0.34, 0.372, (hi - lo) * 3.75)
        g.box(light, 0, -0.15, hi * 3.75 - 0.08, w + 0.039, 0.43, 0.369, bottom=True)
    elif kind != "slit":
        g.box(light, 0, -0.102, hi * 3.75 - 0.11, w + 0.032, 0.29, 0.37, bottom=True)


def clerestory(q, w, d, h):
    # Light blue standing-seam roofs, with paired raised ridge lines.
    q.box(shadow, 0, 0, h - 0.25, w - 0.66, d - 0.51, 1.15)
    for k in (-1, 1):
        panel = q.place(0, 0, 0, 0 if k == 1 else pi)
        panel.face(
            aqua,
            (-w / 2, -d / 2, h + 0.81),
            (w / 2, -d / 2, h + 0.81),
            (w / 2, 0, h + 1.34),
            (-w / 2, 0, h + 1.34),
        )
        panel.box(slate, 0, -d / 2, h + 0.47, w, 0.13, 0.35)
        panel.face(aqua, (w / 2, -d / 2, h + 0.81), (w / 2, d / 2, h + 0.81), (w / 2, 0, h + 1.34))
        for x in span(8, w / 8):
            panel.tube(silver, (x, -d / 2, h + 0.847), (x, 0, h + 1.393), 0.026, 4)
    q.box(bright, 0, 0, h + 1.334, w, 0.27, 0.147)


def landing(m, xhi, mid, width, depth, top, steps):
    # North/south landings have matching walkable risers and handrails.
    t = m.place(xhi, mid, 0, pi / 2)
    t.box(porch, 0, 0, -0.057, width, 2.26, top + 0.057)
    t.step(0, 0, width, 2.26, top)
    f = t.place(0, -1.13)
    stairs(f, width, depth, top, steps, True)
    for c in [-1, 1]:
        x = (width / 2 - 0.088) * c
        f.face(porch, (x, -depth, 0.17), (x, 0, 0.17), (x, 0, top + 0.18), (x, -depth, 0.38))
        f.face(porch, (x, -depth, 0.38), (x, 0, top + 0.18), (x, 0, 0.17), (x, -depth, 0.17))
        f.tube(light, (x, -depth, 0.32), (x, 0, top + 0.16), 0.133, 5)
    if width >= 12:
        for x in (-width * 0.224, width * 0.224):
            for k in range(8):
                v = (k + 0.35) / 8
                f.box(silver, x, -depth * (1 - v), top * v, 0.093, 0.086, 0.965)
            f.tube(rail, (x, -depth, 0.967), (x, 0, top + 0.967), 0.063, 6)
    t.floor(walk, 0, -depth - 3.03, 0.082, width + 1.06, 3.89)


def connector(m, y):
    # Exposed white bracing on the two tall stair lanterns flanking the main hall.
    s = m.place(16.38, y)
    s.box(glaze, 0, 0, -0.04, 4.12, 4.22, 22.45)
    s.building_blocker(0, 0, 4.21, 4.62)
    for side in (-1, 1):
        for q in (-1, 1):
            s.box(wall, side * 2.227, q * 2.445, 0, 0.395, 0.37, 30.71)
    for j in range(9):
        z = min(j * 3.75 + 0.27, 30.37)
        s.box(light, 0, 0, z, 5.17, 5.41, 0.32, bottom=True)
        if j < 6:
            t = 1 if j % 2 == 0 else -1
            s.tube(enamel, (2.38, -2.25 * t, z + 0.26), (2.38, 2.25 * t, z + 3.81), 0.194, 5)
    s.box(mist, 0, 0, 30.72, 2.23, 1.95, 0.58)


def sidewing(m, s):
    # y is north; reflected shafts use the actual two stair locations from the plan.
    def y(yy):
        return yy * s - 1.03

    # East and west outer bars, narrow rear connector and sidewalls around the garden.
    volume(m, -5.33, y(88.38), 47.92, 11.14)
    volume(m, 21.61, y(84.88), 28.15, 18.17)
    volume(m, -6.77, y(42.86), 44.96, 10.92)
    volume(m, 21.01, y(45.18), 13.38, 16.32)
    volume(m, -24.48, y(65.30), 9.46, 34.32)
    volume(m, 20.73, y(64.55), 12.57, 24.6)
    volume(m, 9.36, y(34.55), 12.16, 6.37)
    # Courtyard filled by an at-grade pathway; entries at rear and classroom sides.
    g = m.place(-2.64, y(65.51))
    g.floor(beds, 0, 0, 0.049, 34.31, 34.75)
    g.floor(walk, 0, 0, 0.081, 4.85, 34.65)
    g.floor(walk, 0, -4.54, 0.084, 34.66, 3.15)
    for k in [-1, 1]:
        g.box(hedge, k * 12.7, -9.5, 0.06, 6.93, 1.37, 0.75)
        g.box(hedge, k * 11.85, 10.48, 0.06, 1.23, 9.23, 0.64)
    # External teaching facades.
    side = m.place(3.18, y(93.95), 0, pi if s > 0 else 0)
    elevation(side, 64.85, 16, "tiles", entry=True)
    side.text(iron, "文德楼", 0, -0.14, 4.95, 1.18, 1.03, 1.49, tol=0.009)
    side.box(putty, 0, -1.09, 3.55, 10.29, 2.33, 0.352, bottom=True)
    elevation(m.place(-6.77, y(37.4), 0, 0 if s > 0 else pi), 44.72, 11, "flat", entry=True)
    elevation(m.place(-2.6, y(82.8), 0, 0 if s > 0 else pi), 33.72, 8, "tiles")
    elevation(m.place(-2.6, y(48.32), 0, pi if s > 0 else 0), 33.63, 8, "tiles")
    elevation(m.place(-19.74, y(65.44), 0, pi / 2), 33.88, 4, "slit")
    elevation(m.place(14.445, y(65), 0, -pi / 2), 32.66, 8, "ribbon")
    # Projecting western rear volume.
    v = m.place(-37.31, y(65.24))
    volume(v, 0, 0, 16.11, 22.72)
    elevation(v.place(-8.055, 0, 0, -pi / 2), 22.4, 5, "tiles")
    for a in [-1, 1]:
        elevation(v.place(0, a * 11.36, 0, pi if a > 0 else 0), 15.83, 4, "flat")
    for a in [-1, 1]:
        elevation(m.place(-29.29, y(65.7 + 22.34 * a), 0, -pi / 2), 10.67, 3, "flat")
    v.box(light, -5.51, s * 6.63, H + 0.02, 4.75, 8.38, 2.45)
    v.floor(rubber, -5.51, s * 6.63, H + 2.49, 4.69, 8.29)
    # Large white box housing, cantilever above the classroom entrance.
    vol = m.place(35.81, y(46.82))
    volume(vol, 0, 0, 17.61, 18.62, h=26.66, base=4.13, block=False)
    vol.box(slate, -1.14, 0, -0.07, 14.57, 16.82, 4.19)
    vol.building_blocker(-1.14, 0, 14.57, 16.82)
    clerestory(vol, 18.8, 19.87, 26.66)
    for a in [-1, 1]:
        elevation(vol.place(0, 9.31 * a, 0, pi if a > 0 else 0), 17.51, 4, "flat", lo=1)
    e = vol.place(8.805, 0, 0, pi / 2)
    windows(e, -s * 0.77, 22.64, 13.13, 2.82, r, cols=11, palette=(deep,), framed=True, blinds=False)
    for j in [1, 3, 5]:
        windows(e, 7.22 * s, j * 3.82 + 0.85, 2.28, 2.4, r, cols=2, palette=(deep, glass))
    storefront(vol.place(6.145, 0, 0, pi / 2), 13.19, 0.21, 3.56, 9)
    f = m.place(27.015, y(65.8), 0, pi / 2)
    f.panel(shadow, 0, -0.054, 0, 18.86, 25.77)
    for j in range(2, 7):
        windows(
            f, 0, 1.43 + j * 3.71, 17.62, 2.01, r, y=-0.14, cols=13, palette=(glass, deep), framed=False
        )
    for lev in [2, 3, 4, 5, 6]:
        f.box(light, 0, -0.36, lev * 3.74, 18.89, 0.77, 0.25, bottom=True)
    storefront(f.place(0, -0.43), 11.14, 3.92, 3.82, 8)
    landing(m, 28.34, y(66.7), 9.19, 12.94, 3.9, 24)
    m.floor(walk, 49.55, y(66.7), 0.078, 13.83, 9.21)
    cap = m.place(35.685, y(84.86), 0, pi / 2)
    cap.panel(mist, -4.49 * s, -0.026, 0, 5.03, 26.25)
    elevation(cap.place(5.21 * s, 0), 7.12, 2, "ribbon")
    # Cross-wing walkways and parapets.
    dy = y(23.75)
    bridge = m.place(-20.42, dy)
    bridge.box(light, 0, 0, 7.18, 4.36, 29.95, 0.49, bottom=True)
    bridge.floor(mist, 0, 0, 7.69, 4.23, 29.89)
    for side0 in [-1, 1]:
        bridge.box(wall, side0 * 2.09, 0, 7.68, 0.16, 29.3, 0.93)
        bridge.box(rim, side0 * 2.09, 0, 8.59, 0.2, 29.3, 0.1)
    fanunit(m, 15.2, y(45.21), H + 0.1, 4, 0.91)
    fanunit(m, -20.44, y(88.57), H + 0.1, 6, 0.83)


def spine(m):
    v = m.place(-21.28, -1.01)
    volume(v, 0, 0, 39.43, 18.68)
    volume(m, -45.05, -1.03, 8.69, 18.55, h=22.8)
    elevation(m.place(-49.395, -1.03, 0, -pi / 2), 18.51, 4, "tiles", hi=6, entry=True)
    for s in [-1, 1]:
        elevation(v.place(0, 9.34 * s, 0, pi if s > 0 else 0), 39.2, 10, "tiles")
        elevation(m.place(-45.05, -1.03 + 9.275 * s, 0, pi if s > 0 else 0), 8.51, 2, "flat", hi=6)
    v.box(light, -17.8, -4.37, 26.62, 3.46, 6.16, 1.59)
    v.floor(rubber, -17.8, -4.37, 28.23, 3.4, 6.12)
    # Antenna terrace just behind the sawtooth link.
    q = m.place(-5.51, -0.95)
    q.floor(rubber, 0, 0, H + 0.057, 12.47, 17.75)
    for xj in [-9.82, -8.34, -6.86]:
        fanunit(v, xj, -5.23, H + 0.05, 1)
    q.cyl(silver, 0, 0, H + 0.1, 0.1, 6.39, 8)
    for a in range(3):
        q.tube(
            slate,
            (0, 0, H + 4.3),
            (4.96 * cos(a * TAU / 3), 4.96 * sin(a * TAU / 3), H + 0.1),
            0.042,
            4,
        )
    # Flanking ribbons and zigzag emergency shafts.
    for side in [-1, 1]:
        y = side * 20.56 - 0.96
        v = m.place(9.15, y)
        volume(v, 0, 0, 11.91, 22.46, h=22.68)
        elevation(v.place(5.955, 0, 0, pi / 2), 21.91, 4, "ribbon", hi=6)
        elevation(v.place(-5.955, 0, 0, -pi / 2), 22.15, 5, "ribbon", hi=6)
        connector(m, side * 27.18 - 0.96)
        for dy in span(4, 4.97):
            v.box(light, 0, dy, 22.68, 11.21, 0.29, 0.52)
    # Open-air lobby below the central classrooms.
    c = m.place(6.53, -1.016)
    volume(c, 0, 0, 16.36, 18.83, h=24.91, base=11.18, block=False)
    clerestory(c, 16.76, 19.32, 24.94)
    c.box(glaze, -4.4, 0, -0.06, 7.76, 18.68, 11.31)
    c.building_blocker(-4.4, 0, 7.76, 18.68)
    a = c.place(8.18, 0, 0, pi / 2)
    elevation(a, 18.69, 3, "ribbon", lo=3, hi=6)
    windows(a, 0, 22.94, 17.8, 1.46, r, cols=13, palette=(glass,), blinds=False)
    for s in [-1, 1]:
        for y in [2.82, 8.76]:
            a.box(slate, s * y, 0.59, 3.98, 0.62, 0.69, 7.48)
            a.rect_blocker(s * y, 0.59, 0.62, 0.69)
    a.box(porch, 0, 2.92, -0.03, 18.81, 12.52, 4.29)
    a.step(0, 2.92, 18.81, 12.52, 4.26)
    a.box(steel, 0, -3.26, 4.12, 18.9, 0.47, 0.22)
    a.box(shadow, 0, 7.93, 4.12, 17.76, 1.38, 7.52)
    storefront(a.place(0, 7.19), 15.82, 4.26, 4.73, 11)
    a.box(marble, 0, 0.13, 10.01, 12.22, 0.74, 1.28, bottom=True)
    a.text(bronze, "文德楼", 0, -0.27, 10.65, 1.48, 1.12, 1.93, tol=0.006)
    a.box(cool, 0, 2.47, 10.99, 10.34, 0.21, 0.12, bottom=True)
    landing(m, 18.93, -1.012, 18.73, 12.94, 4.26, 26)
    m.floor(walk, 44.61, -1.02, 0.084, 22.98, 13.71)
    for dx in [35.85, 39.71, 43.57, 47.43, 51.29]:
        m.floor(putty, dx, -1.02, 0.089, 0.061, 13.64)


def gardens(m):
    # Inner bicycle paths and pavers are limited to the immediate footprint.
    for sign in [-1, 1]:
        for x, y, w, d in [
            (-10.24, 24.18, 26.6, 2.54),
            (-23.58, 22.09, 2.66, 29.4),
            (-36.39, 32.68, 23.46, 2.39),
            (-32, 18.5, 19.78, 2.6),
        ]:
            m.floor(walk, x, sign * y - 1.03, 0.073, w, d)
        m.floor(walk, 3.16, sign * 98.05 - 1.03, 0.078, 13.47, 8.14)


def build():
    model = Model("wende", [-1672, 312], 9.56, ["478391045"])
    for key in [-1, 1]:
        sidewing(model, key)
    spine(model)
    gardens(model)
    model.export()


enamel = mat("ExposedConcrete", "e2e1d9")
glass = mat("DarkTeal", "34505a", "glass")
steel = mat("Steel", "9da7ad", "metal")
cool = mat("Lamp", "d5e6dc", "glow")
if __name__ == "__main__":
    build()
