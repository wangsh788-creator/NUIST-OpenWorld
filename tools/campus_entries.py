"""Entrance studies from the school's exterior photographs.

The original door centres are also teleport targets. Build the additional
landings around them. Put the new solids last to preserve breakable IDs.
"""

from math import ceil, cos, pi, sin

from survey_frame import Frame, contour

STONE = 0xC2C0B5
SLATE = 0x49545A
GLAZING = 0x304A5C
ALUMINIUM = 0xBCC4C6
PALE = 0xEAE7DA


def _ramp_surface(f, x0, x1, v, w, y0, y1, depth, colour):
    """A sloping, closed stringer or awning, with normals on all six sides."""
    if x1 < x0:
        x0, x1, y0, y1 = x1, x0, y1, y0
    top = [(x0, v - w / 2, y0), (x0, v + w / 2, y0), (x1, v + w / 2, y1), (x1, v - w / 2, y1)]
    bottom = [(x, z, y - depth) for x, z, y in top]
    f.quad(*top, colour)
    f.quad(*bottom[::-1], colour)
    for i in range(4):
        f.quad(top[i - 1], bottom[i - 1], bottom[i], top[i], colour)


def _step(f, l, r, a, b, y):
    f.box((l + r) / 2, (a + b) / 2, r - l, b - a, y - 0.232, y - 0.012, STONE)
    f.box((l + r) / 2, (a + b) / 2, r - l, b - a, y - 0.018, y, 0xD3D2CB)
    p = f.rect((l + r) / 2, (a + b) / 2, r - l + 0.003, b - a + 0.003)
    f.data["steps"].append([contour(p), round(y, 5)])


def _flight(f, x0, x1, a, b, y0, y1, count):
    dx = (x1 - x0) / count
    _ramp_surface(f, x0, x1, (a + b) / 2, b - a, y0, y1, 0.34, 0xAAAFAE)
    for j in range(count):
        x = x0 + dx * j
        y = y0 + (y1 - y0) * (j + 1) / count
        _step(f, min(x, x + dx), max(x, x + dx), a, b, y)
        f.box(x + dx * 0.13, (a + b) / 2, 0.047, b - a - 0.04, y, y + 0.005, 0x757C7C)


def _rail(f, x0, x1, v, h0, h1, screen=False):
    n = ceil(abs(x1 - x0) / 1.03)
    if screen:
        _ramp_surface(f, x0, x1, v, 0.081, h0 + 1.43, h1 + 1.43, 1.38, GLAZING)
    for y, r in ((0.26, 0.025), (1.06, 0.046), (1.44 if screen else 0.65, 0.025)):
        f.line((x0, v, h0 + y), (x1, v, h1 + y), r, 0x293842 if screen else SLATE)
    for i in range(n + 1):
        u = x0 + (x1 - x0) * i / n
        y = h0 + (h1 - h0) * i / n
        f.box(u, v, 0.047, 0.137, y - 0.18, y + (1.49 if screen else 1.07), SLATE, "metal")
    f.barrier((x0 + x1) / 2, v, abs(x1 - x0) + 0.02, 0.09, -0.07, max(h0, h1) + (1.48 if screen else 1.08))


def _end(f, u, a, b, h):
    f.box(u, (a + b) / 2, 0.107, b - a, h - 0.31, h + 1.43, GLAZING)
    f.barrier(u, (a + b) / 2, 0.12, b - a, -0.05, h + 1.43)
    for v in (a, (a + b) / 2, b):
        f.box(u, v, 0.137, 0.073, 0.08, h + 1.5, SLATE, "metal")
    f.line((u, a, h + 1.45), (u, b, h + 1.45), 0.044, SLATE)


def student_dining(f):
    # The first flight goes west. Turn on the outer landing, then climb
    # behind the smoked wind screen towards the third storey.
    mid, upper = 4.235, 8.415
    f.slab(0, 3, 15.62, 6.16)
    _flight(f, 4.2, -4.2, 2.69, 4.97, 0.055, mid, 24)
    _step(f, -6.62, -4.20, 0.41, 4.97, mid)
    _flight(f, -4.2, 4.2, 0.41, 2.69, mid, upper, 24)
    _step(f, 4.2, 6.62, 0.41, 2.69, upper)
    _rail(f, 4.2, -4.2, 4.95, 0.12, mid, True)
    _rail(f, -4.2, -6.62, 4.95, mid, mid, True)
    _rail(f, -4.2, 4.2, 2.69, mid, upper, True)
    _rail(f, 4.2, 6.62, 2.69, upper, upper, True)
    _rail(f, -4.2, 4.2, 0.42, mid, upper)
    _end(f, -6.62, 0.41, 4.97, mid)
    _end(f, 6.62, 0.41, 2.69, upper)
    f.barrier(4.24, 1.55, 0.103, 2.27, -0.02, upper - 0.27)
    for u, h, v in [
        (-6.61, mid, 4.82),
        (-4.56, mid, 4.82),
        (-6.61, mid, 0.58),
        (6.62, upper, 0.55),
        (6.62, upper, 2.62),
    ]:
        f.box(u, v, 0.207, 0.21, 0, h, SLATE, "metal", block=True)
        f.box(u, v, 0.292, 0.295, 0.03, 0.39, STONE)
    for u, v, h in [(-5.36, 1.46, mid), (5.36, 1.49, upper)]:
        f.box(u, 0.30, 2.03, 0.32, h, h + 2.97, 0x1D3447)
        f.pane(u, 0.47, 1.91, h + 0.01, h + 2.86, GLAZING, bars=1, metal=0x9DA6AC)
        f.box(u, v, 2.56, 2.32, h + 2.95, h + 3.22, 0x707A82, block=True)
        f.box(u, 0.29, 2.65, 0.28, h - 0.71, h, 0x6B777E)
    f.box(-3.1, 0.35, 8.1, 0.2, 10.43, 12.05, 0x79323A)
    f.sign("厚学园", -3.1, 0.477, 11.24, 7.97, 1.521, sub="STUDENT DINING")
    for u in (-6.92, -5.02, -3.1, -1.17, 0.74):
        f.box(u, 0.16, 0.11, 0.21, 12.0, 12.56, SLATE, "metal")


def west_dining(f):
    # The side stair is independent of the two internal return stairs in
    # wenyuan_gate. The last landing stops at the upper exterior doors.
    last = 7.86
    _flight(f, 7.82, -7.82, 0.49, 3.45, 0.055, last, 46)
    _step(f, -10.49, -7.82, 0.49, 3.45, last)
    _rail(f, 7.82, -7.82, 3.45, 0.055, last)
    _rail(f, 7.82, -7.82, 0.49, 0.055, last)
    _rail(f, -10.49, -7.82, 3.45, last, last)
    _end(f, -10.49, 0.49, 3.45, last)
    f.box(-9.16, 0.302, 2.29, 0.35, last - 0.05, last + 2.61, 0x222D33)
    f.pane(-9.16, 0.49, 2.13, last + 0.04, last + 2.52, 0x273F4B)
    f.slab(0.15, 2.35, 23.47, 4.28)
    # Vines climb a sloping shade frame. Leave open panels at eye level.
    _ramp_surface(f, 7.97, -7.82, 1.93, 3.38, 3.02, last + 2.95, 0.18, 0x4E7441)
    f.box(-9.2, 1.93, 2.79, 3.42, last + 2.75, last + 2.96, 0x43683D, block=True)
    for k in range(12):
        u = 7.82 - 1.422 * k
        y = 0.055 + (last - 0.055) * k / 11
        f.box(u, 3.49, 0.16, 0.13, 0.02, y + 2.92, SLATE, "metal")
        f.box(u, 1.94, 0.093, 3.24, y + 2.68, y + 2.82, SLATE, "metal")
        f.box(u, 3.55, 0.14, 0.11, y + 0.13, y + 0.66, ALUMINIUM, "metal")
        for j in range(3):
            f.line(
                (u - 0.42 + 0.34 * j, 3.55, y + 0.59), (u - 0.08 + j * 0.33, 3.55, y + 2.97), 0.027, 0x517147
            )
        for j in range(8):
            x, z = f.xy(u + 0.107 * sin(j * 6.2 + k), 0.4 + 0.44 * j)
            f.pack.place(
                "shrub",
                x,
                y + 2.873,
                z,
                j * 0.73 + k,
                0.93,
                0.56 + 0.14 * cos(j + k),
                0.93,
                (0x9AAB75, 0xBAC58D, 0x82A471)[(k + j) % 3],
            )
        # Segmented overhead collisions follow the climbing line.
        f.barrier(u, 1.93, 1.44, 3.4, y + 2.53, y + 3.06)
    for i in range(40):
        u = -7.68 + i * 0.393
        y = 0.055 + (last - 0.055) * (7.82 - u) / 15.64
        x, z = f.xy(u, 3.51)
        f.pack.place(
            "shrub",
            x,
            y + 1.21 + 0.327 * sin(i * 4.3),
            z,
            0.29 * i,
            0.644,
            1.68 + 0.31 * cos(i),
            0.79,
            0x87A171,
        )
        f.pack.place("shrub", x, y + 2.12, z, 0.41 * i, 0.81, 1.04, 0.71, 0xB3C494)
    f.box(8.65, 0.46, 4.02, 0.33, 2.44, 3.59, 0x374647)
    f.sign("厚贤园", 8.65, 0.64, 3.01, 3.92, 1.03)


def faculty_dining(g):
    f = g.wing(15.97, 0)
    # A freestanding pierced wall, tied back to the faculty restaurant.
    f.slab(0, 2.12, 11.7, 4.49, 0.083)
    f.box(0, 3.25, 10.35, 0.51, 0.01, 1.71, 0xE1DDCC, block=True)
    f.box(0, 3.25, 10.35, 0.49, 5.51, 6.46, 0xE6E1D3, block=True)
    for u in (-4.73, -2.04, 0.65, 3.29):
        f.box(u, 3.25, 0.89, 0.53, 1.69, 5.53, PALE, block=True)
    f.box(4.21, 3.24, 1.98, 0.58, 0.14, 6.49, 0xEAE8DF, block=True)
    for side in (-1.0, 1.0):
        f.box(side * 4.74, 1.72, 0.83, 3.11, 0.02, 1.79, PALE, block=True)
        f.box(side * 4.74, 1.72, 0.83, 3.11, 5.57, 6.41, PALE)
        f.box(side * 5.56, 0.57, 0.35, 1.34, 0.04, 10.26, 0xE2DDCF, block=True)
    for i in range(18):
        f.box(-4.20 + 0.52 * i, 2.34, 0.66, 0.52, 0.27, 2.41 + 0.18 * sin(i), 0x386133 if i % 3 else 0x47793F)
        f.box(-4.20 + 0.52 * i, 0.68, 0.66, 0.65, 5.27, 6.92 + 0.11 * cos(i), 0x557343 if i % 3 else 0x6D8B4B)
    f.box(0.24, 0.56, 11.21, 0.87, 6.75, 10.22, 0xDED9CB, block=True)
    f.box(0.03, 1.02, 9.19, 0.103, 7.77, 9.15, 0x464843)
    f.sign("教工餐厅", 0.03, 1.081, 8.47, 9.01, 1.27)
    # Milled figures on the end post. Seven segments in vertical order.
    lines = [
        (-0.31, 0.45, 0.31, 0.45),
        (0.31, 0.45, 0.31, 0.0),
        (0.31, 0.0, 0.31, -0.45),
        (-0.31, -0.45, 0.31, -0.45),
        (-0.31, 0.0, -0.31, -0.45),
        (-0.31, 0.45, -0.31, 0.0),
        (-0.31, 0, 0.31, 0),
    ]
    for row, digit in enumerate(((1, 2), (0, 1, 2, 3, 5, 6), (0, 2, 3, 4, 5, 6), (0, 1, 2, 3, 4, 5))):
        for j in digit:
            u, h, x, y = lines[j]
            f.line(
                (4.35 + u, 3.583, 5.59 - 1.37 * row + h),
                (4.35 + x, 3.583, 5.59 - 1.37 * row + y),
                0.085,
                0x284679,
            )


def pool_portal(g):
    # Ochre side vestibule in front of the glass curtain. Keep the navigation
    # target and the central opening fully clear beneath the projecting roof.
    f = g.wing(0, -2.316)
    f.slab(0, 3.26, 19.76, 6.61, 0.087, 0xCCC9BB)
    f.box(0, 2.06, 10.39, 4.58, 4.97, 5.48, 0xC87821, block=True)
    f.box(0, 4.369, 10.46, 0.28, 4.47, 5.59, 0xDE922E, "metal")
    f.box(0, 3.26, 10.31, 2.27, 4.36, 4.56, 0xA86320)
    f.box(0, 2.79, 10.11, 1.16, 4.37, 5.15, 0x965525)
    f.box(0, 0.22, 9.68, 0.46, 4.02, 5.29, 0xCE7428)
    for j in range(-4, 5):
        f.box(j * 1.12, 4.522, 0.022, 0.034, 4.45, 5.55, 0x8A551F)
    for s in [-1.0, 1.0]:
        f.box(s * 4.71, 2.14, 0.947, 4.38, 0.04, 4.95, 0xC78120, block=True)
        f.box(s * 4.71, 4.367, 0.941, 0.119, 0.045, 4.55, 0xD68B2B)
        for j in range(1, 5):
            f.box(s * 4.71, 4.438, 0.95, 0.037, j * 0.92, j * 0.92 + 0.027, 0x925517, "metal")
        f.box(s * 7.3, 0.9, 4.26, 2.14, 0.02, 5.76, 0x988269, block=True)
        f.pane(s * 7.37, 1.99, 2.66, 1.1, 3.66, 0x2B475B, bars=2)
        for k in range(5):
            f.box(s * (5.38 + k * 0.991), 1.989, 0.036, 0.048, 0.06, 5.75, 0x5E5244)
        for k in range(5):
            f.box(s * 7.3, 1.987, 4.26, 0.06, 0.78 + k * 1.08, 0.812 + k * 1.08, 0x5E5244)
        f.box(s * 7.3, 0.97, 4.46, 2.33, 5.64, 5.87, 0x555652)
    f.box(0, 3.98, 5.48, 1.56, 0.084, 0.104, 0x943C37)
    for x in (-2.56, 2.56):
        f.box(x, 3.37, 0.67, 0.16, 4.28, 4.37, 0xFFF0BB)
    # The old sign was on the short canopy. Keep its pin; move the plaque
    # into the new fascia so it is visible from the stadium.
    target = next(s for s in f.data["signs"] if s[0] == "游泳馆")
    x, z = f.xy(0, 4.531)
    target[1:6] = [round(x, 3), 5.034, round(z, 3), 5.71, 0.837]


def hall_end(f):
    # The gable of Lizheng has two pale planes and narrow stairwell windows.
    for sign in [-1, 1]:
        g = f.wing(sign * 23.69, 0, -sign * pi * 0.5)
        for s in (-1, 1):
            u = s * 4.121
            g.box(u, 0.286, 6.49, 0.97, 0.08, 18.46, 0xD9D4C6, block=True)
            g.box(u, 0.82, 6.51, 0.23, 18.18, 18.55, 0xDDD7C8)
            for k in range(1, 6):
                g.box(u, 0.785, 6.49, 0.063, k * 3.34, k * 3.34 + 0.044, 0x958E81)
        g.box(0.0, 0.71, 7.1, 1.69, 0.08, 4.39, 0xC9BEA8, block=True)
        g.pane(0, 1.56, 5.65, 0.19, 3.31, 0x2B4150, bars=3, metal=0x596B73)
        g.box(0, 1.51, 7.87, 2.31, 3.46, 4.56, 0xE3DFD7, block=True)
        for j in range(-2, 3):
            g.box(j * 1.22, 2.39, 0.73, 0.26, 4.61, 4.95, 0x536D43)
        g.box(3.67, 0.821, 5.71, 0.17, 10.91, 12.15, 0x545751)
        g.sign("理政楼", 3.67, 0.913, 11.54, 5.55, 1.14)


def _paving(f, key, line, width):
    # Keep joints and stone borders separate from the asphalt.
    p = f.path("access-" + key, line, width, height=0.093, color=0xD4CEC2)
    f.batch("slabs").floor(p.buffer(0.147).difference(p), 0.089, 0x8F9899, 3.7)


def door_paths(root, door):
    h = door("中苑新食堂")
    h.slab(-0.5, 3.633, 76.88, 7.36, 0.084, 0xC8CABD)
    _paving(h, "houxue-west", [(0, 2.65), (0, 6.64), (-39.8, 6.64), (-44, 5.12), (-48, 1), (-49, -11)], 3.56)
    _paving(h, "houxue-flight", [(-12.57, 3.86), (-12.57, 6.65)], 1.83)
    # Keep both spaces at the south gate clear, including the landing by the road.
    _paving(
        root,
        "houxue-residence",
        [
            h.xy(0, 6.64),
            h.xy(38.8, 6.64),
            (-2277, 676),
            (-2264, 688),
            (-2223.15, 674.86),
            (-2198, 669),
            (-2185, 666.58),
            (-2176.14, 661.29),
        ],
        2.66,
    )
    _paving(door("沁园41栋"), "residence-41", [(0, 2.64), (0, 9.61)], 2.77)
    # The southern road is on the other side of the campus fence. Both
    # accessible entrances lead back to Houxue on the campus side.
    clinic = door("综合门诊部", 2.316)
    clinic.pin("综合门诊部", 0, 1.95)
    clinic.pin("医务室", 9.24, 1.95)
    _paving(
        clinic,
        "clinic-west",
        [(0, 1.95), (-17, 1.95), (-21, -4), (-21, -10), (-24, -14), (-26, -22), (-26.1335, -27.8144)],
        2.38,
    )
    _paving(clinic, "clinic-east", [(0, 1.95), (20, 1.95), (22, -12), (22, -25), (20.049, -28.875)], 2.38)
    for u in (-32.41, -27.42, -9.36, -6.95, 7.25, 10.25, 13.25, 16.25):
        h.box(u, 4.35, 0.37, 0.37, 0.07, 0.73, 0x838C92, block=True)
        h.box(u, 4.35, 0.384, 0.384, 0.52, 0.578, 0xE2CC91)
    for u in [-32, 21, 28]:
        h.box(u, 1.47, 5.3, 1.69, 0.09, 0.47, 0xA39D89, block=True)
        for j in range(9):
            x, z = h.xy(u + (j - 4) * 0.575, 1.44 + 0.19 * sin(j))
            h.pack.place("shrub", x, 0.39, z, j * 0.71, 1.16, 1.26, 1.11, 0xACBE83)
    w = door("西苑老食堂")
    w.slab(-33.86, -16.1, 5.07, 44.9, 0.075)
    _paving(w, "houxian-south", [(-34.1, -11.9), (-34.1, 3.5), (-29, 7.5), (0, 7.5), (0, 22.6)], 3.12)
    _paving(w, "houxian-lane", [(0, 2.65), (0, 7.5), (28, 7.5), (32, 10), (39.72, 10)], 3.24)
    w.slab(0.43, 4.02, 63.17, 8.06, 0.076)
    r = root.wing(-1961.0, 348.9, -0.154)
    _paving(r, "lizheng-grounds", [(-27, 0), (-27, 13), (25, 13), (27, 11), (27, 0)], 2.73)
    _paving(r, "lizheng-west", [(-27, 13), (-36, 13)], 2.64)
    _paving(r, "lizheng-east", [(27, 0), (27, -14), (26, -17)], 2.61)
    _paving(r, "lizheng-front", [(-5, 12), (-5, 37)], 2.49)
    a = door("教职工食堂")
    _paving(a, "faculty", [(0, 2.65), (0, 8.31)], 3.04)
    _paving(a, "faculty-wall", [(0, 5.1), (19, 5.1), (26, 5.1)], 2.43)
    for g, x, v, w, d, n in [(h, -0.5, 3.63, 76.88, 7.36, "厚学园"), (w, 0.43, 4.02, 63.17, 8.06, "厚贤园")]:
        g.data["plazas"].append([n, contour(g.rect(x, v, w, d))])


def laboratory_details(door):
    # Eaves of the laboratory front, low porch and sun shades.
    f = door("海洋科学实验楼", 2.316)
    for s in (-1.0, 1.0):
        f.box(s * 5.17, 0.86, 0.71, 2, 0.08, 5.49, 0xD4C6AD, block=True)
        f.box(s * 5.17, 1.79, 0.74, 0.68, 0.09, 0.81, 0xB1AC9C)
    for j in range(40):
        u = -5.49 + j * 0.281
        f.line((u, 0.06, 5.65), (u, 2.77, 5.13), 0.129, 0x424A50)
    f.box(0.0, 1.2, 10.88, 2.63, 4.92, 5.18, 0xBCB9A9)
    f.box(0, 2.60, 10.9, 0.21, 4.88, 5.13, 0x9C988C)
    for j in range(15):
        f.box((j - 7) * 0.748, 2.79, 0.713, 0.15, 5.065, 5.19, 0x535858)
    for n, k in [("微波楼", 2), ("电磁楼", 3)]:
        g = door(n, 2.316)
        for side in (-1, 1):
            for i in (2, 3, 4):
                x = side * i * (30.6 if k == 2 else 32.74) / 9
                for j in range(k):
                    h = 0.98 + 3.74 * j
                    for m in range(8):
                        g.box(x + (m - 3.5) * 0.28, -0.78, 0.023, 0.05, h + 0.05, h + 1.94, 0x767D81, "metal")
                    for offset in (0.32, 1.49):
                        g.box(x, -0.769, 2.31, 0.066, h + offset, h + offset + 0.046, 0x858B92, "metal")
        g.box(0, 1.32, 6.25, 2.84, 4.96, 5.12, 0x878B8C)
        if k == 3:
            for s in (-1, 1):
                g.box(3.11 * s, 2.12, 0.45, 0.45, 0.02, 4.9, 0xE7E4D9, block=True)
                g.box(3.11 * s, 2.12, 0.63, 0.63, 0, 0.47, 0x8B8B87)
            for h in (5.12, 8.8):
                for j in range(25):
                    u = -3.43 + j * 0.286
                    g.line((u, 0.115, h + 0.42), (u, 1.04 if h > 6 else 2.85, h), 0.12, 0x3A4249)
    # Shallow recesses and miniature hipped roofs on the two central bays.
    g = door("高端人才工作站", 2.316)
    for s in (-1.0, 1.0):
        for j in range(4):
            u = 2.021 * s
            h = 3.24 * (j + 1) + 0.17
            g.box(u, 0.13, 3.12, 0.41, h + 0.07, h + 0.71, 0xE4DEC6)
            g.box(u, 0.32, 0.51, 0.11, h + 0.16, h + 0.57, 0x4B5654, a=0.0)
            _ramp_surface(g, u - 1.61, u, 0.36, 0.78, h + 0.84, h + 1.13, 0.126, 0xB4AB8B)
            _ramp_surface(g, u, u + 1.61, 0.36, 0.78, h + 1.13, h + 0.84, 0.126, 0xB4AB8B)
        for j in range(1, 5):
            h = 3.24 * j + 0.32
            g.box(s * 4.53, -0.87, 1.07, 0.57, h + 0.19, h + 0.91, 0xCDCAC0)
            for k in range(6):
                g.box(s * 4.53, -0.56, 0.92, 0.07, h + 0.28 + k * 0.091, h + 0.315 + k * 0.091, 0x818B8C)
    for i in range(28):
        u = (i - 13.5) * 0.289
        g.line((u, 0.11, 5.24), (u, 2.76, 4.45), 0.141, 0x594345)
    g.box(0, 2.7, 8.32, 0.21, 4.28, 4.48, PALE)


def bake(pack, data):
    root = Frame(pack, data, 0.0, 0.0, 0.0)

    # Read the original entrance line, including the preserved saved-game yaw.
    def door(label, offset=0.67):
        name, x, y, z, w, h, a, *_ = next(s for s in data["signs"] if s[0] == label)
        return root.wing(x + offset * sin(a), z - offset * cos(a), a)

    student_dining(door("中苑新食堂").wing(-19.0, 0.0))
    west_dining(door("西苑老食堂").wing(-31.77, -22, pi / 2))
    faculty_dining(door("教职工食堂"))
    pool_portal(door("游泳馆", 0.0))
    hall_end(root.wing(-1961.0, 348.9, -0.154))
    door_paths(root, door)
    laboratory_details(door)
    data["siteSolids"].extend(root.physical)
