"""Shaw academic quadrangle. Locally +x points E 7.5° N, +Y is just west of north."""

from facades import *

ash = mat("Ashlar", "cdc8bf")
wash = mat("Plaster", "d9d8d3")
band = mat("BuffMoulding", "b3aaa0")
lip = mat("Stringcourse", "ece7dd")
ledge = mat("Granite", "928a82")
joint = mat("BedJoint", "9a968f")
seam = mat("StandingSeam", "485873", "metal")
blue = mat("BlueSlate", "34455f", "metal")
bright = mat("SkyReflection", "79a2b9", "glass")
cream = mat("Dial", "fff8e7", "glow")
dial = mat("DialCentre", "becada")
clock = mat("ClockHand", "30353c", "metal")
white = mat("DialTicks", "f9faf4")
copper = mat("HandInlay", "c79c67", "metal")


def gable(s, col, base, w, height, y):
    s.face(col, (-w / 2, y, base), (w / 2, y, base), (0, y, base + height))


def pane_quad(s, col, lo, hi, wb, wt, y):
    s.face(col, (-wb / 2, y, lo), (wb / 2, y, lo), (wt / 2, y, hi), (-wt / 2, y, hi))


def disc(s, m, z, y, r, n=40):
    for i in range(n):
        a = i * TAU / n
        b = (i + 1) * TAU / n
        s.face(m, (0, y, z), (r * cos(a), y, z + r * sin(a)), (r * cos(b), y, z + r * sin(b)))


def clock_face(s, alt=34.68):
    # The fixed hands match the western face in the source photograph.
    s.tube(clock, (0, -0.08, alt), (0, -0.24, alt), 1.94, 48, 1.89)
    disc(s, cream, alt, -0.245, 1.89, 48)
    disc(s, dial, alt, -0.252, 1.10)
    for i in range(60):
        a = TAU * i / 60
        r = 1.51 if i % 5 == 0 else 1.80
        q = 0.38 if i % 5 == 0 else 0.055
        s.tube(
            clock,
            (r * cos(a), -0.286, alt + r * sin(a)),
            ((r + q) * cos(a), -0.286, alt + (r + q) * sin(a)),
            0.11 if i % 5 == 0 else 0.029,
            4,
            rot=pi / 4,
        )
    for angle, l, thick, m, y in [
        (pi * 0.22, 0.98, 0.103, clock, -0.33),
        (pi * 1.09, 1.32, 0.075, clock, -0.36),
        (pi * 0.685, 1.49, 0.036, red, -0.39),
    ]:
        dx, dz = cos(angle), sin(angle)
        s.tube(
            m, (-dx * 0.26, y, alt - dz * 0.26), (dx * l, y, alt + dz * l), thick, 6, thick * 0.59, True
        )
        if m == clock:
            s.tube(
                copper,
                (dx * 0.04, y - 0.083, alt + dz * 0.04),
                (dx * l, y - 0.071, alt + dz * l),
                0.032,
                5,
            )
    s.tube(bronze, (0, -0.243, alt), (0, -0.45, alt), 0.17, 12, 0.125, True)


def ashlar(s, w, a, b, spacing=0.88):
    cols = round(w / spacing)
    rows = round((b - a) / spacing)
    for x in span(cols - 1, w / cols):
        s.panel(joint, x, -0.007, a, 0.023, b - a)
    for j in range(1, rows):
        s.panel(joint, 0, -0.011, a + j * (b - a) / rows, w, 0.022)


def clocktower(t):
    # Photographic fit to the stepped east end of the south range.
    t.box(ash, 0, 0, -0.29, 8.26, 8.26, 30.91)
    t.box(ledge, 0, 0, -0.21, 8.52, 8.52, 0.91)
    t.building_blocker(0, 0, 8.54, 8.54)
    for mid, w, z, h in (
        (ledge, 8.68, 30.33, 0.18),
        (band, 8.93, 30.51, 1.45),
        (ledge, 9.03, 31.96, 0.14),
        (lip, 9.06, 32.10, 0.07),
    ):
        t.box(mid, 0, 0, z, w, w, h, bottom=True)
    t.box(dark, 0, 0, 32.07, 7.88, 7.88, 4.75)
    for j in range(4):
        s = t.place(angle=j * pi / 2)
        a = s.place(0, -4.13)
        ashlar(a, 8.26, 0.68, 30.33)
        a.panel(iron, 0, -0.021, 1.89, 1.01, 25.84)
        a.panel(deep, 0, -0.044, 1.99, 0.81, 25.63)
        for z in np.arange(2.91, 27.42, 0.92):
            a.panel(frame, 0, -0.06, z, 0.83, 0.042)
        for x in [-3.68, 3.68]:
            a.box(wash, x, 0.05, 27.77, 0.94, 0.38, 2.63, bottom=True)
        cap = s.place(0, -4.465, 30.52)
        ashlar(cap, 8.92, 0.04, 1.40, 1.08)
        # A Gothic glazed gable under the four-sided slate roof.
        k = s.place(0, -4.025)
        k.panel(sea, 0, -0.04, 32.13, 7.13, 4.4)
        gable(k, bright, 36.52, 7.19, 6.73, -0.04)
        for x in span(7, 1.16):
            high = 43.19 - abs(x) * 1.835
            k.panel(frame, x, -0.066, 32.16, 0.066, high - 32.16)
        for h in (33.32, 34.66, 35.94, 38.07, 40.46):
            k.panel(frame, 0, -0.069, h, min(7.12, 7.11 * (43.14 - h) / 6.63), 0.066)
        for sign in [-1, 1]:
            k.box(band, sign * 3.859, -0.074, 32.04, 0.79, 0.52, 5.25, bottom=True)
            k.box(ledge, sign * 3.859, -0.11, 37.24, 0.961, 0.66, 0.18)
            p = (sign * 3.808, -0.126, 36.91)
            q = (0, -0.126, 43.92)
            k.tube(ash, p, q, 0.424, 4, rot=pi / 4)
            k.tube(ledge, add(p, (0, -0.32, 0)), add(q, (0, -0.32, 0)), 0.058, 5)
            for i in range(1, 6):
                a = add(p, mul(sub(q, p), i / 6))
                k.tube(
                    band,
                    add(a, (-0.24, -0.313, -0.153 * sign)),
                    add(a, (0.24, -0.313, 0.153 * sign)),
                    0.021,
                    4,
                )
        # Front-facing triangular planes split at roof seams.
        L = (-4.198, -4.198, 37.32)
        R = (4.198, -4.198, 37.32)
        P = (0, -4.208, 43.97)
        A = (-3.11, -3.11, 44.06)
        B = (3.11, -3.11, 44.06)
        apex = (0, 0, 50.31)
        s.face(blue, L, P, A)
        s.face(blue, P, R, B)
        s.face(blue, A, P, B)
        s.face(blue, A, B, apex)
        s.tube(seam, L, A, 0.077, 5)
        s.tube(seam, A, apex, 0.073, 5)
        for i in range(1, 21):
            t0 = i / 21
            h = 44.06 + 6.25 * t0
            w = 3.11 * (1 - t0)
            s.panel(seam, 0, -w - 0.029, h, w * 2, 0.049)
        for i in range(1, 15):
            t0 = i / 15
            w = 4.198 * (1 - t0) + 3.11 * t0
            h = 37.32 + 6.74 * t0
            for sign in (-1, 1):
                s.tube(seam, (sign * w, -w, h), (sign * (1 - t0) * 4.16, -4.222, h), 0.021, 3)
        clock_face(k)
    t.cyl(iron, 0, 0, 50.04, 0.184, 0.52, 10, 0.09)
    t.cyl(rim, 0, 0, 50.51, 0.074, 5.73, 6, 0.023)
    t.ball(peach, (0, 0, 56.25), 0.075, n=6, h=3)


def dormer(s, z, w=4.58):
    # A trapezoid of vertical glazing set out of a pitched roof.
    a = s.place(0, 0, z)
    a.panel(ledge, 0, -0.58, -0.14, w + 0.41, 0.24)
    pane_quad(a, deep, 0, 2.48, w, w - 1.99, -0.565)
    for x in span(3, w * 0.207):
        a.panel(rim, x, -0.589, 0.032, 0.055, 2.38)
    a.panel(rim, 0, -0.59, 1.19, w - 0.86, 0.063)
    for sign in (-1, 1):
        A = sign * w / 2
        B = sign * (w / 2 - 0.98)
        a.face(
            ash,
            (A, -0.64, 0),
            (A + sign * 0.54, -0.64, 0),
            (B + sign * 0.54, -0.64, 2.86),
            (B, -0.64, 2.39),
        ) if sign > 0 else a.face(
            ash,
            (B, -0.64, 2.39),
            (B + sign * 0.54, -0.64, 2.86),
            (A + sign * 0.54, -0.64, 0),
            (A, -0.64, 0),
        )
        a.tube(
            band,
            (A + sign * 0.153, -0.48, 0.065),
            (B + sign * 0.136, -0.48, 2.64),
            0.291,
            4,
            rot=pi / 4,
        )
        A += sign * 0.53
        B += sign * 0.53
        wall = [(A, -0.627, 0), (A, -0.43, 0), (B, 0.66, 2.85), (B, -0.627, 2.85)]
        a.face(band, *(wall if sign > 0 else wall[::-1]))
    a.box(ash, 0, -0.141, 2.39, w - 1.106, 1.041, 0.47, bottom=True)
    a.box(band, 0, -0.102, 2.855, w - 0.94, 1.24, 0.102)


def mansard(m, w, d, z, h, offset=1.67):
    a = w / 2 + 0.34
    b = d / 2 + 0.34
    m.box(lip, 0, 0, z - 0.34, w + 0.88, d + 0.88, 0.34, bottom=True)
    for j in range(4):
        s = m.place(angle=j * pi / 2)
        u, v = (a, b) if j % 2 == 0 else (b, a)
        s.face(
            blue,
            (-u, -v, z),
            (u, -v, z),
            (u - offset, -v + offset, z + h),
            (-u + offset, -v + offset, z + h),
        )
        s.tube(seam, (-u, -v, z), (-u + offset, -v + offset, z + h), 0.077, 4)
        for k in range(1, 10):
            t = k * 0.1
            s.panel(seam, 0, -v + offset * t - 0.03, z + h * t, 2 * (u - offset * t), 0.047)
        s.box(band, 0, -v + offset, z + h, 2 * (u - offset) + 0.14, 0.18, 0.32)
        s.box(lip, 0, -v + offset, z + h + 0.311, 2 * (u - offset) + 0.28, 0.24, 0.091)
    m.floor(rubber, 0, 0, z + h - 0.025, 2 * (a - offset), 2 * (b - offset))


def facade(s, w, h, n, rng, mode=0):
    gap = (w - 1.12) / n
    for a in span(n + 1, gap):
        s.box(wash, a, -0.121, 0.68, 1.10, 0.34, h - 1.13)
        for v in (-0.432, 0.432):
            s.panel(ash, a + v, -0.315, 0.79, 0.043, h - 1.42)
    for j, x in enumerate(span(n, gap)):
        if mode == 0:
            s.panel(ledge, x, -0.019, 4.68, gap - 1.04, h - 5.25)
            s.panel(sea, x, -0.037, 4.75, gap - 1.29, h - 5.46)
        for k in range(5):
            z = 0.895 if k == 0 else 5.22 + 3.76 * (k - 1)
            hwin = 2.95 if k == 0 else 2.63 if mode == 0 else 1.55
            windows(
                s,
                x,
                z,
                gap - (1.54 if mode == 0 else 1.84),
                hwin,
                rng,
                y=-0.034,
                cols=4,
                lightChance=0.06,
                blinds=False,
            )
            if mode == 0 and k > 0:
                s.panel(frame, x, -0.097, z - 0.43, gap - 1.23, 0.18)
        dormer(s.place(x, -0.019), h, min(gap - 1.32, 4.72))
    if mode == 0:
        s.box(ledge, 0, -0.168, 4.26, w + 0.26, 0.49, 0.13, bottom=True)
        s.box(lip, 0, -0.183, 4.405, w + 0.36, 0.53, 0.135, bottom=True)


def wing(m, w, d, n, rng, mode=0, sign=False, end=True):
    h = 20.22
    m.box(ash, 0, 0, -0.25, w, d, h + 0.25)
    m.box(ledge, 0, 0, -0.08, w + 0.14, d + 0.14, 0.79)
    m.building_blocker(0, 0, w + 0.14, d + 0.14)
    for z, dy, high, color in [
        (4.26, 0.22, 0.43, band),
        (4.68, 0.34, 0.16, lip),
        (18.87, 0.25, 0.18, ledge),
        (19.05, 0.36, 0.51, band),
        (19.56, 0.43, 0.28, wash),
    ]:
        m.box(color, 0, 0, z, w + dy * 2, d + dy * 2, high, bottom=True)
    mansard(m, w, d, h, 4.31)
    for j in (0, 1):
        s = m.place(0, (2 * j - 1) * d / 2, 0, pi * j)
        facade(s, w, h, n, rng, (mode + j) % 2)
        if end:
            q = m.place((2 * j - 1) * w / 2, 0, 0, (2 * j - 1) * pi / 2)
            ashlar(q, d, 0.71, 18.83, 1.50)
            q.panel(band, 0, -0.046, 4.73, 3.22, 14.23)
            for k in range(4):
                windows(q, 0, 5.75 + k * 3.69, 2.64, 1.68, rng, y=-0.05, cols=2)
            for x in span(2, 3.12):
                q.box(wash, x, -0.08, 4.77, 0.22, 0.15, 14.07)
            stripes(q, 0, 20.57, 3.05, 1.38, y=0.034, count=5)
            for x in [-d / 2 + 0.68, d / 2 - 0.68]:
                q.box(wash, x, -0.083, 0.77, 0.69, 0.22, 18.13)
    if sign:
        s = m.place(0, -d / 2)
        s.box(ledge, 0, -0.86, 4.32, 9.56, 2.28, 0.42, bottom=True)
        s.box(lip, 0, -0.89, 4.74, 9.80, 2.47, 0.127, bottom=True)
        for i in (-1, 1):
            s.box(ash, i * 4.23, -1.61, 0.21, 0.69, 0.69, 4.11)
            s.rect_blocker(i * 4.23, -1.61, 0.69, 0.69)
        storefront(s.place(0, -0.43), 7.67, 0.32, 3.99)
        stairs(s.place(0, -0.41), 8.13, 1.65, 0.38, 3, False)
        s.box(ledge, 0, -0.67, 4.88, 8.18, 0.31, 1.52, bottom=True)
        s.text(cream, "逸夫楼", 0, -0.865, 5.63, 1.52, 1.06, 1.81, fname="simkai.ttf")
    for x in (w * 0.265, -w * 0.289):
        m.box(ledge, x, rng.uniform(-0.4, 0.4), 24.543, 2.28, 1.87, 0.33)
        m.box(band, x, 0, 24.88, 1.54, 1.33, 1.03)
        m.box(lip, x, 0, 25.91, 1.72, 1.47, 0.14)


def pavilion(t, w=10.54, h=25.86):
    t.box(ash, 0, 0, -0.21, w, w, h + 0.21)
    t.box(ledge, 0, 0, 0, w + 0.18, w + 0.18, 0.81)
    t.building_blocker(0, 0, w + 0.18, w + 0.18)
    for j in range(4):
        s = t.place(angle=j * pi / 2).place(0, -w / 2)
        ashlar(s, w, 0.81, h - 0.49, 1.41)
        s.panel(band, 0, -0.029, 0.82, 3.43, 16.65)
        for k in range(5):
            windows(s, 0, 1.10 + 3.61 * k, 2.33, 2.63, y=-0.042, cols=2)
        s.panel(ledge, 0, -0.051, h - 3.36, 2.58, 1.15)
        stripes(s, 0, h - 3.19, 2.44, 0.95, y=-0.064, count=4)
    for z, ofs, depth, color in [
        (17.55, 0.48, 0.22, ledge),
        (17.75, 0.64, 0.81, band),
        (18.56, 0.69, 0.32, lip),
        (h - 0.85, 0.58, 0.58, band),
    ]:
        t.box(color, 0, 0, z, w + ofs, w + ofs, depth, bottom=True)
    mansard(t, w, w, h, 4.64, 2.11)


def link(t, w, d, h, levels, rng, piers=True):
    t.box(wash, 0, 0, -0.13, w, d, h + 0.13)
    t.box(ledge, 0, 0, -0.11, w + 0.18, d + 0.18, 0.64)
    t.building_blocker(0, 0, w + 0.18, d + 0.18)
    for j in range(2):
        s = t.place((2 * j - 1) * w / 2, 0, 0, (2 * j - 1) * pi / 2)
        for k in range(levels):
            z = 0.76 + h * k / levels
            for x in span(4, d * 0.238):
                windows(s, x, z, d * 0.204, h / levels - 0.96, rng, cols=2)
        if piers:
            for x in span(5, d * 0.238):
                s.box(ash, x, -0.17, 0.65, 0.55, 0.45, h - 0.68)
        for k in range(1, levels + 1):
            s.box(band, 0, -0.073, k * h / levels - 0.26, d, 0.41, 0.313, bottom=True)
    roof(t, w, d, h)


def atrium(s, w, d, z):
    s.box(frame, 0, 0, z, w + 0.11, d + 0.11, 0.32)
    for x in span(9, w / 9):
        for y in span(4, d / 4):
            A = (x - w / 18 + 0.035, y - d / 8 + 0.031, z + 0.32)
            B = (x + w / 18 - 0.035, y - d / 8 + 0.031, z + 0.32)
            C = (x + w / 18 - 0.035, y + d / 8 - 0.031, z + 0.32)
            D = (x - w / 18 + 0.035, y + d / 8 - 0.031, z + 0.32)
            hit = (x, y, z + 0.89)
            s.face(sea, A, B, hit)
            s.face(bright, B, C, hit)
            s.face(sky, C, D, hit)
            s.face(deep, D, A, hit)


def make_yifu():
    rng = random.Random(4419)
    m = Model("yifu", [-2595.32, 508.67], 7.5, ["862959368"])
    # The south range is staggered. An elevated glazed bridge links the two bars.
    wing(m.place(-40.11, -25.13), 39.83, 17.62, 6, rng, 0)
    wing(m.place(-13.49, -14.88, 0, 0.177), 27.54, 18.74, 4, rng, 1, True, False)
    wing(m.place(15.81, -6.19), 39.89, 17.54, 6, rng, 0)
    wing(m.place(18.58, 32.54), 47.11, 19.04, 7, rng, 1)
    link(m.place(30.62, 13.05), 8.78, 21.67, 20.05, 5, rng)
    atrium(m.place(-13.42, -14.86, 0, 0.177), 15.19, 6.24, 24.55)
    fanunit(m, -9.15, -9.67, 24.59, 3)
    fanunit(m, 5.41, -1.63, 24.58, 5)
    fanunit(m, 29.77, 30.92, 24.58, 4)
    fanunit(m, 19.52, -10.71, 24.58, 6)
    ac_dish(m, 20.67, 34.14, 24.57, 0.98, -1.45)
    clocktower(m.place(37.50, -4.80, 0, math.radians(23.9)))
    m.export()


def make_academies():
    rng = random.Random(3419)
    for name, osm, origin, a, b, link0, towers in (
        (
            "academy_nw",
            "862959367",
            [-2595.82, 411.76],
            (-3, -19.69, 59.12, 18.82),
            (-3.23, 20.70, 61.37, 17.64),
            (20.92, 0.51, 12.17, 23.24),
            [(23, -24), (23, 25.3)],
        ),
        (
            "academy_ne",
            "1114843831",
            [-2522.18, 358.17],
            (-6.14, -22.21, 54.09, 17.27),
            (-2.60, 18.58, 62.29, 18.34),
            (23.54, -0.54, 11.53, 28.02),
            [(24.6, 21.98)],
        ),
        (
            "academy_se",
            "1114843832",
            [-2502.53, 443.68],
            (-4.02, -18.90, 65.23, 20.29),
            (-4.43, 21.57, 68.43, 17.21),
            (21.80, 2.83, 15.39, 25.69),
            [(25.05, 25.36)],
        ),
    ):
        m = Model(name, origin, 7.5, [osm])
        for j, (x, y, w, d) in enumerate([a, b]):
            c = m.place(x, y)
            wing(c, w, d, round(w / 6.62), rng, (j + 1) % 2)
            fanunit(c, -w / 2 + 4.22, -d * 0.27, 24.57, 5)
            if j == 1:
                fanunit(c, 7.21, 3.89, 24.57, 6)
            if (j == 1) == (name == "academy_ne"):
                ac_dish(c, 9.61, -4.53, 24.55, 1.08, 0.7)
                ac_dish(c, 13.92, -4.53, 24.55, 0.64, 0.57)
        for x, y in towers:
            pavilion(m.place(x, y))
        x, y, w, d = link0
        link(m.place(x, y), w, d, 19.38, 5, rng)
        for j in range(5):
            m.box(ash, x - 4.94, -8.24 + j * 4.35, 19.86, 10.63, 0.54, 0.61, bottom=True)
        m.export()


if __name__ == "__main__":
    make_yifu()
    make_academies()
