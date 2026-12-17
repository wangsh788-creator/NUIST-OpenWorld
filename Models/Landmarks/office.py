"""East campus administration building.
Courtyard, cylindrical interior stair, skylights and silver sunshades from survey 43.
Footprint from OSM 478391048. Ground level is an open parking garage.
The openings, post grid and parking stalls are fitted estimates.
"""

from facades import *
from office_garage import garage
from office_garden import climber

chalk = mat("SilverTile", "dee1df")
enamel = mat("Sunbreak", "edece6")
schist = mat("Schist", "505963")
mica = mat("Mica", "b5bbba")
fern = mat("CourtyardGreen", "667e54")
cedar = mat("CourtHedge", "506747")
ivory = mat("FairGranite", "c4c2b9")
glass = mat("Sapphire", "364956", "glass")
blind = mat("SeaMist", "809999", "glass")
coral = mat("PortalLamp", "f6bb79", "glow")
H = 26.14
r = random.Random(43)


def slab(m, x, y, w, d):
    m.box(chalk, x, y, 4.16, w, d, H - 4.16, bottom=True)
    m.box(mica, x, y, H, w + 0.31, d + 0.31, 0.29)
    m.box(stucco, x, y, H + 0.29, w + 0.34, d + 0.34, 0.109)
    m.floor(rubber, x, y, H + 0.422, w - 0.32, d - 0.32)


def facade(g, cols, wide, width, kind):
    isfront = kind == "main"
    pitch = wide / cols
    if isfront:
        for sign in (-1, 1):
            g.panel(schist, sign * (wide / 4 + 2.035), -0.043, 4.13, wide / 2 - 4.16, H - 5.24)
        g.box(light, 0, -0.24, H - 1.2, wide + 0.24, 0.65, 0.47)
    else:
        g.box(slate, 0, -0.063, 3.78, wide, 0.18, 0.48, bottom=True)
        g.panel(mica, 0, -0.028, H - 1.17, wide - 0.32, 0.64)
    for j in range(1, 7):
        z = 3.663 * j + 0.26
        if not isfront:
            g.panel(putty, 0, -0.018, z + 0.14, wide - 0.11, 0.118)
        if kind == "court":
            if j:
                g.box(light, 0, -0.34, z - 0.12, wide, 0.76, 0.24, bottom=True)
            if j:
                g.box(warm, 0, -0.79, z + 0.02, wide, 0.139, 0.59)
                g.box(rail, 0, -0.786, z + 0.99, wide, 0.091, 0.073)
                for x in span(cols * 2, wide / (2 * cols)):
                    g.box(frame, x, -0.777, z + 0.59, 0.051, 0.05, 0.4)
        for k, x in enumerate(span(cols, pitch)):
            if abs(x) < 4.46 and kind in ["main", "court", "north"]:
                continue
            if kind == "side" and abs(x) > wide * 0.4:
                windows(
                    g,
                    x,
                    1.22 + z,
                    1.08,
                    0.58,
                    r,
                    cols=1,
                    lightChance=0.03,
                    palette=(deep, sky),
                    framed=False,
                )
                continue
            if isfront:
                g.panel(mica, x, -0.061, z + 0.36, pitch - 0.86, 0.42)
                windows(
                    g,
                    x,
                    z + 0.907,
                    width,
                    2.01,
                    r,
                    y=-0.064,
                    cols=3,
                    framed=True,
                    lightChance=0.052,
                    palette=(deep, glass, glass, sea, sky),
                )
                g.panel(iron, x, -0.084, z + 3.04, width + 0.25, 0.39)
                if j % 2 == 1 and not k % 2:
                    g.panel(soft, x, -0.135, z + 2.35, width - 0.12, 0.5)
            elif kind == "court":
                windows(
                    g,
                    x,
                    z + 0.81,
                    width,
                    2.13,
                    r,
                    cols=2,
                    framed=False,
                    lightChance=0.085,
                    palette=(deep, glass, blind),
                )
            else:
                windows(
                    g,
                    x,
                    z + 0.8,
                    width,
                    1.93,
                    r,
                    cols=3,
                    framed=True,
                    lightChance=0.094,
                    palette=(tint, glass, sea, deep),
                    sill=True,
                )
                if kind == "north":
                    g.box(light, x, -0.31, z + 2.89, pitch - 0.36, 0.77, 0.12, bottom=True)
    for i, x in enumerate(span(cols + 1, pitch)):
        if abs(x) < 3.37 and kind != "side":
            continue
        if isfront:
            g.box(enamel, x, -0.231, 3.76, 0.736, 0.623, H - 4.31, bottom=True)
            g.box(chalk, x, -0.55, H - 1.1, 0.81, 0.075, 1.54)
        elif kind == "court":
            g.box(chalk, x, -0.402, 3.76, 0.286, 1.18, H - 3.76, bottom=True)
        elif kind == "side":
            g.box(light, x, -0.208, 3.76, 0.37, 0.52, H - 4.18, bottom=True)
        else:
            g.box(light, x, -0.101, 3.76, 0.364, 0.29, H - 4.25, bottom=True)
    if kind == "main" or kind == "north":
        for sign in [-1, 1]:
            for x0 in (11.3, 24.35):
                g.box(chalk, x0 * sign, -0.81, H + 0.13, 5.47, 1.43, 0.27, bottom=True)
                for d in span(6, 0.85, x0 * sign):
                    g.box(enamel, d, -0.91, H + 0.389, 0.188, 1.26, 0.21)
                for d in span(5, 0.85, x0 * sign):
                    g.floor(iron, d, -0.91, H + 0.405, 0.53, 0.81)


def portal(q, front):
    # The pedestrian and vehicle lanes share a flush, covered threshold.
    q.box(slate, 0, -0.31, 4.42, 8.67, 0.66, H - 4.42, bottom=True)
    for lev in range(6):
        z = 4.68 + lev * 3.445
        q.panel(glass, 0, -0.651, z, 7.93, 3.04)
        for x in span(7, 1.24):
            q.panel(rail, x, -0.697, z, 0.07, 3.05)
        q.panel(mica, 0, -0.706, z + 2.37, 7.84, 0.078)
        q.panel(rim, 0, -0.731, z + 3.021, 8.23, 0.135)
    for side in [-1, 1]:
        q.box(chalk, side * 4.3, -0.29, 3.71, 0.87, 0.93, H - 4.02, bottom=True)
    q.box(stucco, 0, -1.55, 4.1, 10.24, 3.33, 0.51, bottom=True)
    q.box(rail, 0, -3.255, 4.22, 10.31, 0.16, 0.286)
    q.box(schist, 0, -3.185, 4.6, 10.12, 0.41, 1.23, bottom=True)
    q.panel(iron, 0, -3.421, 4.746, 9.85, 0.97)
    q.text(bronze, "行政楼", 0, -3.484, 5.205, 1.09, 0.85, 1.55, tol=0.006)
    q.extras["overheads"].append([q.rect_world(0, -1.67, 10.38, 3.49), 5.86, 3.70])
    for x in (-3.59, -1.19, 1.19, 3.59):
        q.cyl(rail, x, -2.73, 4.06, 0.13, 0.04, 12)
        q.cyl(luminous, x, -2.73, 4.05, 0.099, 0.017, 12)
    for x in (-4.58, 4.58):
        q.box(ash, x, -1.49, 3.73, 0.29, 3.16, 0.37, bottom=True)
    if front:
        for x in (-1.57, 1.57):
            q.box(luminous, x, -1.33, 4.044, 1.43, 0.123, 0.061, bottom=True)


def cylinder(g):
    # Half-round core protruding into the courtyard on the north wing
    def arcpt(a, r, z):
        return r * math.cos(a), r * math.sin(a), z

    for j in range(7):
        z = j * 3.663 + 0.21
        for k in range(12):
            a = pi + k * pi / 12
            b = a + pi / 12
            for h, h2, ra, material in [
                (0, 0.81, 3.36, chalk),
                (0.81, 3.21, 3.21, glass),
                (3.21, 3.64, 3.36, light),
            ]:
                g.face(
                    material,
                    arcpt(a, ra, z + h),
                    arcpt(b, ra, z + h),
                    arcpt(b, ra, z + h2),
                    arcpt(a, ra, z + h2),
                )
            if k % 2 == 0:
                g.tube(silver, arcpt(a, 3.245, z + 0.7), arcpt(a, 3.245, z + 3.29), 0.047, 5)
    g.cyl(ash, 0, 0, 0.047, 3.35, 0.193, n=24)
    g.cyl(chalk, 0, 0, H - 0.31, 3.35, 3.9, n=22)
    g.cyl(rubber, 0, 0, H + 3.59, 3.24, 0.049, n=22)
    g.box(chalk, 0, 1.58, H, 6.67, 4.58, 3.49)
    g.floor(rubber, 0, 1.58, H + 3.591, 6.51, 4.35)
    # The half-round glass stairwell reaches the garage floor. Its back half
    # occupies one parking bay. Its curved outside is walkable right up to the wall.
    arc = [g.uv(3.36 * cos(pi + k * pi / 12), 3.36 * sin(pi + k * pi / 12)) for k in range(13)]
    g.extras["buildingBlockers"].append(arc)
    g.building_blocker(0, 1.41, 6.72, 2.82)
    g.box(chalk, 0, 1.41, 0.02, 6.72, 2.82, 4.14)
    g.box(ash, 0, 1.41, 0.055, 6.81, 2.91, 0.21)
    s = g.place(0, 2.82, 0, pi)
    s.panel(schist, 0, -0.032, 0.068, 3.41, 3.49)
    for sign in (-1, 1):
        s.panel(blind, sign * 0.716, -0.086, 0.156, 1.38, 2.406)
        s.box(frame, sign * 1.455, -0.129, 0.053, 0.073, 0.13, 2.58)
        s.box(rail, sign * 0.087, -0.147, 0.951, 0.048, 0.18, 0.635)
        s.panel(mica, sign * 0.716, -0.137, 0.95, 1.34, 0.114)
    s.box(frame, 0, -0.121, 2.54, 2.97, 0.155, 0.115)
    s.text(luminous, "楼梯", 0, -0.093, 3.038, 0.471, 0.412, 0.652, fname="msyhbd.ttc")
    s.box(luminous, 0, -0.32, 3.564, 1.62, 0.141, 0.077, bottom=True)
    g.extras["overheads"].append([g.rect_world(0, 1.58, 6.67, 4.58), H + 3.6, H - 0.1])


def build():
    r.seed(43)
    m = Model("office", [-1379, 266], 9.5, ["478391048"])
    # Ground-floor posts, parking, soffits, markings and courtyard.
    garage(m)
    for side in [-1, 1]:
        slab(m, 0, side * 15.52, 71, 10.88)
        slab(m, side * 29.94, 0, 11.12, 20.16)
        f = m.place(0, side * 20.96, 0, pi if side > 0 else 0)
        facade(f, 16, 69.54, 3.22, "main" if side == -1 else "north")
        portal(f, side == -1)
        f = m.place(0, side * 10.08, 0, pi if side < 0 else 0)
        facade(f, 12, 47.9, 2.71, "court")
        if side > 0:
            cylinder(f.place(9.64, 0.19))
            cylinder(f.place(-9.64, 0.19))
        g = m.place(side * 35.51, 0, 0, side * pi / 2)
        facade(g, 8, 40.38, 3.62, "side")
        for dx in [-1, 1]:
            s = g.place(15.22 * dx, 3.19)
            s.box(chalk, 0, 0, H + 0.33, 7.03, 6.4, 3.51)
            s.floor(rubber, 0, 0, H + 3.859, 6.73, 6.23)
            s.extras["overheads"].append([s.rect_world(0, 0, 7.03, 6.4), H + 3.86, H])
            windows(s, 0, H + 1.19, 2.92, 1.21, r, y=-3.21, framed=False)
        for x in [-5.2, 2.34]:
            fanunit(g, x, 6.43, H + 0.47, 4)
        k = m.place(24.38 * side, 0, 0, -side * pi / 2)
        for j in range(1, 7):
            windows(k, 0, 0.94 + j * 3.663, 12.73, 1.97, r, cols=8, palette=(glass, deep))
        for dx in [-5.73, 1.76]:
            for j in range(1, 7):
                k.box(chalk, dx, -0.32, 0.43 + j * 3.663, 0.33, 1.31, 3.64)
                k.box(putty, dx, -0.42, 0.45 + j * 3.663, 6.96, 0.99, 0.31, bottom=True)
    # Remaining HVAC assemblies stay on the south roof.
    fanunit(m, -18.2, -17.93, H + 0.47, 7, 0.94)
    fanunit(m, 18.01, -17.93, H + 0.47, 6, 0.94)
    climber(m)
    m.export()


stucco = mat("Stucco", "e7e5dd")
tint = mat("Navy", "566476", "glass")
ash = mat("BasaltBase", "6b7071")
if __name__ == "__main__":
    build()
