"""Shangxian and its roof weather station, central campus. Field photos 07, 39, 42.
The upper spherical cover is smaller than the radome above the east campus.
"""

from facades import *
from weather import geodesic, crimson

husk = mat("PaleApricot", "dfbea0")
cap = mat("Coping", "99948c")
sleeve = mat("ConcretePier", "d7cabb")
chalk = mat("WhiteTile", "e1dbd0")
shade = mat("ApricotShadow", "b49883")
column = mat("FawnGranite", "a49a90")
door = mat("ReflectiveDoor", "22272b", "glass")
pearl = mat("ReflectedCloud", "96a09d", "glass")
neutral = mat("ReflectedSky", "747e80", "glass")
grey = mat("GraphiteGlass", "52595d", "glass")
mirror = mat("SlateWindow", "363c42", "glass")
casement = mat("WindowFrame", "393535", "metal")
gold = mat("GoldCharacters", "f5c662", "metal")
golden = mat("GoldEdge", "aa7536", "metal")
brass = mat("WeatheredDoorLintel", "806457", "metal")
beam = mat("Canopy", "d2b295")
railcap = mat("SandCoping", "dac7af")
stonebase = mat("BeigeGranite", "baaea0")
lamp = mat("LampPost", "32383a", "metal")
diffuser = mat("HoneyGlass", "facd78", "glow")
patina = mat("BronzeStatue", "534f43", "metal")
aged = mat("AgedBronze", "4f4f45", "metal")
coat = mat("SculptedCoat", "635b4d", "metal")
dry = mat("Highlight", "756d5c", "metal")
black = mat("PolishedBlackGranite", "28282a")
curb = mat("SculptureBase", "c4bfb6")
trunk = mat("HotRolledSteel", "5e554e", "metal")
rough = mat("DarkGranite", "575150")
warmwind = mat("LowSun", "f7e8c9")
algae = mat("TintedGlass", "4a8e91", "glass")
cool = mat("RadarLight", "79d3c9", "glow")
smoke = mat("BrownGlass", "4a5352", "glass")
r = random.Random(739)
W, D, H = 71.48, 17.71, 30.36


def radome(m, radius):
    for i, (n, verts) in enumerate(geodesic(2)):
        mid = mul(n, radius)
        for a, b in zip(verts, verts[1:] + verts[:1]):
            p = mul(a, radius)
            q = mul(b, radius)
            u = add(p, mul(sub(mid, p), 0.024))
            v = add(q, mul(sub(mid, q), 0.024))
            m.face(putty, p, q, v, u)
            m.face(shell if n[2] > 0.17 else warmwind, mid, u, v)


def radar(q):
    # Service penthouse, weatherproof shaft and observation head.
    q.box(sleeve, 0, -1.83, 0, 11.46, 12.79, 3.79)
    q.box(light, 0, -1.83, 3.79, 11.77, 13.15, 0.21)
    q.box(cap, 0, -1.83, 4.0, 11.55, 13.01, 0.11)
    q.box(cap, 0, -8.23, 1.98, 11.82, 0.63, 1.898)
    q.box(column, 0, -8.312, -0.76, 11.98, 0.738, 1.21, bottom=True)
    q.box(sleeve, 0, -8.39, -0.68, 12.07, 0.801, 1.113, bottom=True)
    q.box(rough, 0, -8.347, 1.89, 11.98, 0.698, 0.173, bottom=True)
    windows(
        q,
        0,
        0.441,
        11.343,
        1.44,
        r,
        y=-8.287,
        cols=12,
        lightChance=0.0,
        palette=(neutral,),
        framed=False,
        blinds=False,
    )
    for side in (-1, 1):
        a = q.place(side * 5.73, -1.83, 0, side * pi / 2)
        windows(
            a,
            0,
            0.45,
            12.61,
            1.43,
            r,
            cols=12,
            lightChance=0,
            palette=(pearl,),
            framed=False,
            blinds=False,
        )
        a.box(cap, 0, -0.073, 1.934, 12.94, 0.221, 1.936)
        a.box(chalk, 0, -0.184, 0.098, 13.05, 0.379, 0.343, bottom=True)
    q.box(chalk, 0, -9.974, -1.082, 11.922, 4.958, 1.374, bottom=True)
    q.box(rough, 0, -9.975, 0.282, 12.04, 5.008, 0.141, bottom=True)
    q.box(neutral, 0, -10.068, 0.419, 11.635, 4.741, 1.453, bottom=True)
    for x in span(12, 0.996):
        q.box(casement, x, -12.469, 0.42, 0.072, 0.085, 1.459)
    for side in (-1, 1):
        for y in span(5, 0.845, -10.29):
            q.box(casement, side * 5.845, y, 0.42, 0.073, 0.075, 1.431)
    q.box(sleeve, 0, -10.112, 1.867, 11.943, 4.853, 1.927, bottom=True)
    q.box(cap, 0, -9.99, 3.796, 12.046, 5.219, 0.178)
    q.box(slate, 0, 0, 4.12, 3.99, 5.93, 1.61)
    q.box(silver, 0, 0, 5.73, 4.13, 6.21, 0.19)
    windows(q, 0, 4.31, 3.23, 1.21, r, y=-2.97, cols=4, palette=(smoke,), blinds=False)
    q.box(column, 0, 0, 5.86, 2.64, 2.96, 8.03)
    for k in range(6):
        q.box(cap, 0, 0, 6.42 + 1.33 * k, 2.655, 2.975, 0.036)
    for side in (-1, 1):
        x = q.place(side * 1.321, 0, 0, side * pi / 2)
        for k in range(6):
            x.panel(casement, 0, -0.019, 6.043 + k * 1.257, 1.125, 1.204)
            x.panel(neutral, 0, -0.04, 6.096 + k * 1.257, 0.946, 1.068)
    q.box(frame, 0, 0, 13.9, 4.32, 4.41, 0.77, bottom=True)
    q.box(column, 0, 0, 14.68, 4.87, 4.91, 1.16, bottom=True)
    q.box(neutral, 0, 0, 15.84, 4.63, 4.67, 1.47)
    for i in range(4):
        g = q.place(angle=i * pi / 2)
        for x in span(6, 0.896):
            g.panel(casement, x, -2.369, 15.84, 0.085, 1.48)
        g.panel(iron, 0, -2.354, 16.94, 4.62, 0.063)
        g.box(light, 0, -2.15, 17.31, 4.93, 0.58, 1.19)
        g.box(slate, 0, -2.45, 18.41, 5.26, 0.28, 0.09)
    q.box(light, 0, 0, 18.37, 4.93, 4.91, 0.09)
    q.cyl(putty, 0, 0, 18.42, 1.45, 1.32, n=12)
    q.cyl(cool, 0, 0, 18.61, 1.83, 0.15, n=14)
    q.cyl(algae, 0, 0, 18.76, 1.78, 0.95, n=18, r2=3.46)
    q.cyl(silver, 0, 0, 19.71, 3.48, 0.189, n=24)
    q.cyl(rail, 0, 0, 19.9, 1.2, 0.52, n=12)
    radome(q.place(0, 0, 21.315), 1.63)
    for i in range(16):
        a = TAU * i / 16
        q.tube(rail, arc(0, 0, 19.85, 2.31, a), arc(0, 0, 20.82, 2.31, a), 0.034, 5)
        if i % 4 == 0:
            q.tube(
                iron,
                arc(0, 0, 19.78, 3.11, a + 0.12),
                arc(0, 0, 26.14, 3.11, a + 0.12),
                0.068,
                6,
                0.019,
            )
            q.ball(crimson, arc(0, 0, 26.17, 3.11, a + 0.12), 0.071, n=5, h=3)
    for h in (20.43, 20.79):
        q.ring(rail, 0, 0, h, 2.36, 0.051, 0.048, 16)


def bay(g, x, z, ground):
    # Warm rendered spandrels, steel transom windows and projecting sun baffles.
    w = 2.557
    h = 1.955 if ground else 1.113
    y = 0.0
    pane = grey if r.random() < 0.75 else mirror
    if r.random() < 0.036:
        pane = peach
    g.panel(casement, x, -0.028, z - 0.029, w + 0.124, h + 0.183)
    g.panel(pane, x, -0.052, z + 0.041, w, h + 0.042)
    for side in (-1, 1):
        g.panel(casement, x + side * 0.635, -0.091, z + 0.033, 0.077, h + 0.061)
        if r.random() < 0.294:
            g.panel(
                r.choice([neutral, pearl, smoke]), x + side * 0.956, -0.079, z + 0.061, 0.547, h - 0.017
            )
    if ground:
        g.panel(trunk, x, -0.096, z + 1.392, w, 0.09)
        g.panel(casement, x, -0.101, z, 0.106, h + 0.073)
    elif r.random() < 0.52:
        g.panel(casement, x, -0.092, z + 0.049, 0.059, h + 0.065)
    u = z + h + 0.387
    g.panel(casement, x, -0.033, u - 0.04, w + 0.116, 0.567)
    g.panel(r.choice([grey, smoke, neutral]), x, -0.074, u + 0.015, w, 0.45)
    for dx in (-0.664, 0, 0.664):
        g.panel(casement, x + dx, -0.092, u, 0.065, 0.486)
    for dz in (-0.131, 0.535):
        g.box(shade, x, -0.151, u + dz, 3.08, 0.377, 0.119, bottom=True)
        g.panel(railcap, x, -0.349, u + dz + 0.023, 3.044, 0.088)


def lobby(q):
    q.box(husk, 0, -0.17, 0, 9.516, 1.53, H + 0.17)
    q.panel(rough, 0, -0.976, 4.13, 9.62, 24.99)
    q.box(sleeve, 0, -1.121, H - 1.413, 10.49, 0.629, 1.504, bottom=True)
    q.box(rough, 0, -1.133, H - 1.508, 10.64, 0.703, 0.139, bottom=True)
    for j in range(7):
        z = 5.376 + 3.479 * j
        q.box(husk, 0, -0.816, z - 0.154, 9.814, 0.538, 3.49)
        for k, x in enumerate(span(3, 3.197)):
            q.panel(casement, x, -1.116, z + 0.077, 2.995, 2.21)
            for dx in (-0.978, 0, 0.978):
                col = r.choice((neutral, neutral, grey, smoke, pearl))
                if j == 0:
                    col = mirror
                elif (j, k) in [(1, 1), (4, 0)]:
                    col = peach
                q.panel(col, x + dx, -1.151, z + 0.129, 0.895, 2.021)
            q.panel(rail, x, -1.18, z + 1.017, 2.911, 0.036)
            q.panel(rough, x, -1.181, z + 2.169, 2.915, 0.065)
        q.box(shade, 0, -1.139, z + 2.267, 9.617, 0.412, 0.119, bottom=True)
        q.box(railcap, 0, -1.147, z + 2.331, 9.707, 0.485, 0.083)
        q.box(railcap, 0, -1.116, z + 3.108, 9.698, 0.394, 0.173, bottom=True)
    for sign in (-1, 1):
        q.box(sleeve, sign * 4.906, -0.636, 4.332, 0.386, 1.818, 24.453)
        q.box(shade, sign * 4.702, -0.981, 4.331, 0.063, 1.116, 24.21)
    # Three recessed sliding entrances under a deep banded canopy.
    q.panel(door, 0, -0.973, 0.885, 9.585, 3.692)
    for x in (-2.852, 0, 2.852):
        q.panel(casement, x, -1.013, 0.963, 2.531, 2.912)
        q.panel(door, x, -1.061, 1.048, 2.469, 2.768)
        for dx in (-1.156, -0.582, 0, 0.582, 1.156):
            q.panel(trunk, x + dx, -1.12, 1.051, 0.042, 2.737)
        q.panel(brass, x, -1.162, 3.284, 2.436, 0.179)
        q.panel(golden, x, -1.169, 3.485, 2.393, 0.034)
        q.panel(putty, x, -1.159, 1.912, 2.286, 0.041)
        for sign in (-1, 1):
            q.box(rim, x + sign * 0.094, -1.176, 1.84, 0.035, 0.116, 0.571)
    for dx in (-4.32, -1.42, 1.42, 4.32):
        q.box(column, dx, -1.25, 0.922, 0.37, 0.547, 3.547)
        q.box(rough, dx, -1.323, 0.926, 0.409, 0.61, 0.22)
        q.rect_blocker(dx, -1.302, 0.432, 0.636)
    for dx in (-4.779, 4.779):
        q.box(column, dx, -1.862, 0.93, 0.717, 0.648, 3.446)
        q.box(stonebase, dx, -1.888, 0.952, 0.75, 0.693, 0.204)
        q.rect_blocker(dx, -1.862, 0.726, 0.681)
    q.box(stonebase, 0, -1.647, 0.012, 12.45, 1.622, 0.918)
    q.step(0, -1.647, 12.45, 1.622, 0.93)
    stairs(q.place(0, -2.456), 12.43, 2.192, 0.93, 6, False)
    q.box(chalk, 0, -1.954, 4.337, 10.674, 2.765, 0.112, bottom=True)
    q.box(shade, 0, -1.958, 4.449, 10.83, 2.81, 0.158, bottom=True)
    q.box(beam, 0, -1.968, 4.607, 11.068, 2.857, 0.733, bottom=True)
    q.box(shade, 0, -1.952, 5.332, 11.172, 2.927, 0.093, bottom=True)
    q.box(husk, 0, -1.975, 5.415, 11.231, 3.113, 0.187, bottom=True)
    q.box(railcap, 0, -1.973, 5.599, 11.281, 3.132, 0.071, bottom=True)
    for dx in span(6, 1.854):
        q.cyl(luminous, dx, -2.934, 4.316, 0.084, 0.029, 8)
    for dx in span(3, 1.984):
        q.box(trunk, dx, -3.278, 5.666, 0.033, 0.076, 0.893)
        q.box(golden, dx, -3.273, 5.671, 0.72, 0.201, 0.078)
    q.text(golden, "尚贤楼", 0.051, -3.337, 6.143, 0.784, 0.833, 1.984, fname="simkai.ttf", tol=0.003)
    q.text(gold, "尚贤楼", 0, -3.405, 6.183, 0.776, 0.832, 1.984, fname="simkai.ttf", tol=0.003)


def south(g):
    pitch = 3.316
    for k in range(22):
        if k in (13, 14):
            continue
        x = (k - 10.5) * pitch
        g.box(sleeve, x, -0.191, 0, 0.277, 0.662, H - 0.591)
        g.panel(chalk, x, -0.532, 0.27, 0.183, H - 0.82)
        g.panel(shade, x + 0.113, -0.537, 0.241, 0.044, H - 0.811)
    for i in range(21):
        if 12 <= i <= 14:
            continue
        x = (i - 10) * pitch
        for j in range(8):
            z = 0.911 if not j else 5.348 + 3.536 * (j - 1)
            bay(g, x, z, j == 0)
    g.box(sleeve, 0, -0.27, H - 1.424, W + 0.311, 0.879, 1.411, bottom=True)
    g.box(rough, 0, -0.28, H - 0.019, W + 0.572, 1.021, 0.123, bottom=True)
    g.box(column, 0, -0.283, H + 0.104, W + 0.613, 1.061, 0.157, bottom=True)
    lobby(g.place(9.948, -0.43))


def garden_lamp(m):
    # Low black columns and the flared honey-coloured diffuser along the lawn.
    for z, h, r1, r2 in [
        (0.01, 0.12, 0.154, 0.146),
        (0.131, 0.3, 0.128, 0.112),
        (0.431, 0.06, 0.138, 0.124),
        (0.49, 2.025, 0.079, 0.057),
        (2.512, 0.191, 0.082, 0.094),
        (2.701, 0.073, 0.124, 0.123),
    ]:
        m.cyl(lamp, 0, 0, z, r1, h, 10, r2)
    for z in (2.571, 2.623, 2.675):
        m.cyl(trunk, 0, 0, z, 0.111, 0.03, 10)
    m.cyl(diffuser, 0, 0, 2.775, 0.103, 0.278, 12, 0.193)
    m.cyl(diffuser, 0, 0, 3.051, 0.193, 0.097, 12, 0.255)
    m.cyl(lamp, 0, 0, 3.148, 0.277, 0.05, 14, 0.27)
    m.cyl(rail, 0, 0, 3.197, 0.27, 0.074, 14, 0.106)
    m.cyl(trunk, 0, 0, 3.271, 0.107, 0.026, 12, 0.087)
    for i in range(4):
        t = TAU * i / 4 + 0.25
        m.tube(lamp, arc(0, 0, 2.752, 0.094, t), arc(0, 0, 3.065, 0.205, t), 0.023, 5)
        m.tube(lamp, arc(0, 0, 3.065, 0.205, t), arc(0, 0, 3.148, 0.261, t), 0.023, 5)
    m.rect_blocker(0, 0, 0.257, 0.257)


def loft(m, col, levels, n=10):
    # Off-centre oval cross-sections for the draped bronze silhouette.
    rings = [
        [(x + rx * cos(i * TAU / n), y + ry * sin(i * TAU / n), z) for i in range(n)]
        for z, x, y, rx, ry in levels
    ]
    for low, high in zip(rings, rings[1:]):
        for j in range(n):
            m.face(col, low[j - 1], low[j], high[j])
            m.face(col, low[j - 1], high[j], high[j - 1])
    m.face(col, *rings[-1])
    m.face(col, *rings[0][::-1])


def memorial(m):
    # The distant figure is intentionally a small, anonymous campus sculpture.
    # The approach and tiled dais are at walking grade.
    m.box(curb, 0, 0, 0.013, 8.53, 5.311, 0.078)
    for x in span(9, 0.908):
        m.floor(stonebase, x, 0, 0.095, 0.022, 5.297)
    for y in span(5, 0.911):
        m.floor(stonebase, 0, y, 0.094, 8.49, 0.023)
    m.box(black, 0, 0, 0.092, 4.242, 2.979, 0.072)
    m.box(black, 0, 0, 0.163, 1.468, 1.442, 1.345)
    m.box(rough, 0, 0, 1.506, 1.142, 1.055, 0.158)
    m.box(patina, 0, 0, 1.666, 1.069, 1.047, 0.063)
    m.panel(golden, 0, -0.724, 0.998, 0.933, 0.016)
    m.panel(golden, 0, -0.724, 0.792, 0.933, 0.013)
    m.rect_blocker(0, 0, 1.475, 1.447)
    s = m.place(0, 0, 1.729)
    for sign in (-1, 1):
        x = sign * 0.185
        d = 0.122 * sign
        q = s.place(x, d, 0, sign * 0.094)
        q.ball(patina, (0, -0.084, 0.089), 0.115, 0.253, 0.089, 10, 5)
        q.box(aged, 0, 0.008, 0.017, 0.183, 0.204, 0.045)
        loft(
            q,
            patina,
            [
                (0.112, 0, 0, 0.118, 0.128),
                (0.203, 0, -0.016, 0.135, 0.142),
                (0.271, -0.012 * sign, 0, 0.119, 0.118),
                (0.417, 0, 0.019, 0.135, 0.137),
                (0.662, -0.015 * sign, -0.031, 0.133, 0.157),
                (0.767, -0.019 * sign, -0.069, 0.123, 0.147),
                (0.863, -0.013 * sign, -0.052, 0.141, 0.142),
                (1.18, -0.041 * sign, -d * 0.52, 0.169, 0.181),
                (1.487, -0.051 * sign, -d * 0.73, 0.182, 0.171),
            ],
        )
        q.tube(coat, (0, -0.104, 0.201), (-0.016, -0.19, 0.631), 0.021, 5, 0.029)
    loft(
        s,
        aged,
        [
            (1.309, 0, 0.037, 0.374, 0.249),
            (1.471, 0, 0.021, 0.35, 0.227),
            (1.729, 0, 0.014, 0.286, 0.187),
            (1.967, 0, 0.002, 0.344, 0.193),
            (2.196, 0, 0.024, 0.397, 0.209),
            (2.328, 0, 0.032, 0.277, 0.182),
            (2.372, 0, 0.021, 0.147, 0.125),
        ],
        12,
    )
    q = s.place(0, 0.006, 0, -0.133)
    q.cyl(patina, 0, 0, 2.265, 0.122, 0.222, 11, 0.106)
    loft(
        q,
        coat,
        [
            (2.396, 0, -0.087, 0.084, 0.078),
            (2.442, 0, -0.053, 0.119, 0.139),
            (2.572, 0, -0.063, 0.151, 0.169),
            (2.684, 0, -0.045, 0.143, 0.168),
            (2.752, 0, -0.039, 0.121, 0.131),
            (2.784, 0, -0.029, 0.083, 0.106),
        ],
        12,
    )
    q.ball(aged, (0, -0.021, 2.72), 0.154, 0.173, 0.116, 12, 5)
    q.ball(patina, (0, -0.224, 2.537), 0.024, 0.041, 0.051, 7, 4)
    for j in (-1, 1):
        q.ball(patina, (j * 0.143, -0.039, 2.565), 0.027, 0.038, 0.057, 6, 4)
        s.tube(dry, (j * 0.151, -0.148, 2.328), (j * 0.018, -0.192, 1.82), 0.026, 5, 0.014)
        s.tube(coat, (j * 0.105, -0.154, 2.318), (j * 0.205, -0.178, 2.173), 0.043, 5, 0.029)
    for z in (1.481, 1.683, 1.885):
        s.ball(dry, (0, -0.204, z), 0.019, n=6, h=3)
    left = (-0.441, -0.005, 1.815)
    right = (0.446, 0.048, 1.853)
    s.tube(aged, (-0.27, 0.041, 2.196), left, 0.154, 10, 0.101, True)
    s.tube(aged, left, (-0.148, -0.253, 1.69), 0.119, 10, 0.098, True)
    s.ball(coat, (-0.088, -0.283, 1.709), 0.127, 0.086, 0.067, 9, 4)
    s.tube(patina, (0.272, 0.039, 2.19), right, 0.143, 10, 0.103, True)
    s.tube(patina, right, (0.295, 0.054, 1.497), 0.107, 10, 0.084, True)
    loft(
        s,
        coat,
        [
            (1.009, -0.325, -0.281, 0.166, 0.107),
            (1.202, -0.365, -0.21, 0.194, 0.107),
            (1.464, -0.332, -0.23, 0.214, 0.111),
            (1.738, -0.308, -0.226, 0.191, 0.111),
            (1.816, -0.303, -0.227, 0.142, 0.067),
        ],
    )
    for x in (-0.43, -0.347, -0.271):
        s.tube(dry, (x, -0.349, 1.711), (x + 0.023, -0.358, 1.062), 0.019, 5, 0.013)


def build():
    m = Model("shangxian", [-1914.84, 261.076], 9.87, ["862952687"])
    m.box(husk, 0, 0, -0.174, W, D, H + 0.174)
    m.building_blocker(0, 0, W, D)
    m.building_blocker(9.95, -9.56, 9.41, 1.41)
    roof(m, W, D, H, edge=0.39)
    south(m.place(0, -D / 2))
    radar(m.place(9.926, 0.645, H + 0.019))
    rear = m.place(0, D / 2, 0, pi)
    for j in range(8):
        z = 0.23 + 3.64 * j
        for x in span(20, 3.39):
            if abs(x + 10) < 4.1:
                continue
            windows(rear, x, z + 0.98, 2.66, 1.92, r, cols=3, palette=(smoke, sea, sky), framed=False)
        rear.box(sleeve, 0, -0.094, z, 71.42, 0.31, 0.23)
    rear.box(slate, -10.25, -0.11, 0, 7.86, 0.82, H + 0.16)
    for j in range(8):
        windows(rear, -10.26, 0.58 + j * 3.64, 5.46, 2.78, r, y=-0.551, cols=5)
    for dx in [-1, 1]:
        g = m.place(dx * W / 2, 0, 0, dx * pi / 2)
        for j in range(8):
            z = 0.32 + j * 3.64
            g.panel(slate, 0, -0.03, z - 0.07, D, 0.07)
            windows(g, dx * 1.26, z + 0.69, 2.59, 1.64, r, cols=2, palette=(smoke, deep))
        g.panel(putty, 4.76 * dx, -0.019, 0, 0.069, H)
        g.box(cap, 0, -0.086, H - 1.12, D, 0.29, 1.42)
    m.box(putty, -19.1, 4.92, H, 7.4, 4.1, 2.36)
    m.box(silver, -19.11, 4.93, H + 2.36, 7.69, 4.33, 0.161)
    m.box(putty, 1.02, 3.95, H, 6.77, 6.63, 2.13)
    m.box(silver, 1.02, 3.95, H + 2.13, 7.04, 6.89, 0.184)
    fanunit(m, -33, 4.83, H + 0.17, 4, 1.13)
    ac_dish(m, 22.26, -5.9, H + 0.03, 1.42, 0.58)
    ac_dish(m, 24.61, -5.9, H + 0.03, 1.15, -0.29)
    m.cyl(rail, 31.55, 4.09, H, 0.083, 3.24)
    # Garden planting strips and a compact side porch.
    for x, w in [(-21.21, 25.5), (-3.15, 10.8), (26.88, 15.42)]:
        m.box(putty, x, -10.52, 0.03, w, 2.19, 0.17)
        m.box(hedge, x, -10.62, 0.22, w - 0.21, 1.69, 0.74)
    m.floor(light, 10.04, -12.714, 0.082, 15.02, 2.59)
    for x, y in [
        (-15.102, -24.16),
        (-15.808, -39.171),
        (-16.577, -55.773),
        (37.929, -23.963),
        (36.86, -39.646),
        (36.114, -55.28),
    ]:
        garden_lamp(m.place(x, y))
    memorial(m.place(11.49, -51.57))
    m.export()


hedge = mat("BoxHedge", "4c6447")
shell = mat("SensorIvory", "e8e8e8")
if __name__ == "__main__":
    build()
