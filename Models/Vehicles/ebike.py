"""Ningliu 219 step-through commuter e-bike, original model, no external textures."""

from kit import *
from fontlines import text

M = PALETTE.copy()
M.update(coat=("#158CCC", "coat"), sky="#72CCEE", shell="#e6f1f7", orange="#ff861c", outline="#114a6d")
V = Vehicle("bike", M)
F = 0.579
R = -0.579
rad = 0.245


def addwheel(k):
    p = ar([0, k, rad])
    front = k == F
    V.select("wheelF" if front else "wheelR", p)
    n = 40
    V.lathe(
        "tire",
        p,
        X,
        [
            (-0.029, 0.192),
            (-0.034, 0.198),
            (-0.038, 0.215),
            (-0.033, 0.231),
            (-0.02, 0.243),
            (-0.012, 0.245),
            (0.012, 0.245),
            (0.02, 0.243),
            (0.033, 0.231),
            (0.038, 0.215),
            (0.034, 0.198),
            (0.029, 0.192),
            (0.023, 0.191),
            (-0.023, 0.191),
        ],
        n,
        True,
    )
    V.lathe(
        "steel",
        p,
        X,
        [
            (-0.029, 0.179),
            (-0.029, 0.191),
            (-0.026, 0.198),
            (0.026, 0.198),
            (0.029, 0.191),
            (0.029, 0.179),
            (0.026, 0.173),
            (-0.026, 0.173),
        ],
        n,
        True,
    )
    # brake drum, pedal spindle and hub motor
    V.cylinder("gun", p - 0.063 * X, p + 0.063 * X, 0.057 if front else 0.093, 24)
    V.cylinder("trim", p - 0.072 * X, p + 0.072 * X, 0.035 if front else 0.082, 20)
    for s in (-1, 1):
        V.lathe("rubber", p, s * X, [(0.037, 0.206), (0.038, 0.209), (0.0375, 0.215)], n)
        V.lathe("silver", p, s * X, [(0.028, 0.179), (0.031, 0.185), (0.028, 0.188)], n)
        V.cylinder("silver", p + s * X * 0.068, p + s * X * 0.079, 0.018, 14)
        V.cylinder("gun", p + s * X * 0.078, p + s * X * 0.088, 0.011, 6)
        if not front:
            V.lathe("steel", p, s * X, [(0.072, 0.059), (0.075, 0.063), (0.072, 0.071)], 20)
    if front:
        for j in range(16):
            angle = j * TAU / 16
            side = 1 if j % 2 else -1
            for t in (1, -1):
                v = angle + 0.29 * t
                a = p + ar([0.035 * side, 0.050 * cos(angle), 0.050 * sin(angle)])
                b = p + ar([0.011 * side, 0.177 * cos(v), 0.177 * sin(v)])
                V.cylinder("silver", a, b, 0.0026, 5, cap=False)
        V.cylinder("silver", p - X * 0.05, p - X * 0.044, 0.077, 24)
        for j in range(7):
            q = p + Y * 0.061 * cos(j * TAU / 7) + Z * 0.061 * sin(j * TAU / 7)
            V.cylinder("gun", q - X * 0.051, q - X * 0.044, 0.008, 8)
    else:
        for j in range(12):
            angle = j * TAU / 12
            u = Y * cos(angle) + Z * sin(angle)
            v = Z * cos(angle) - Y * sin(angle)
            rim = [
                p + 0.086 * u + 0.011 * v - 0.018 * X,
                p + 0.18 * u + 0.022 * v - 0.018 * X,
                p + 0.18 * u - 0.003 * v - 0.018 * X,
                p + 0.086 * u - 0.018 * v - 0.018 * X,
            ]
            V.prism("steel", rim, 0.036 * X)
    # circular side reflectors
    for j in (0, pi):
        a = p + Y * 0.14 * cos(j) + Z * 0.14 * sin(j)
        V.box("amber", a, [0.036, 0.021, 0.06], 0.009, 2, bevel=0.004)
    V.select("body")


def guards(k):
    p = ar([0, k, rad])
    front = k == F
    a0, a1 = (0.695, 3.307) if front else (0.067, 3.265)
    rows = []
    for t in lin(a0, a1, 32):
        q = Y * cos(t) + Z * sin(t)
        rows.append(
            [
                p + X * x + q * r
                for x, r in [
                    (-0.048, 0.245),
                    (-0.048, 0.258),
                    (-0.034, 0.268),
                    (0, 0.272),
                    (0.034, 0.268),
                    (0.048, 0.258),
                    (0.048, 0.245),
                ]
            ]
        )
    V.grid("coat" if front else "shell", rows, flip=True)
    V.grid("trim", [[a[0], a[-1]] for a in rows], ref=-Z)
    for s in (-1, 1):
        V.tube("trim", [a[0 if s == -1 else -1] for a in rows], 0.005, 5)
        if front:
            j = p + s * 0.075 * X
            b = ar([0.075 * s, 0.440, 0.675])
            V.cylinder("gun", j, b, 0.018, 12)
            V.cylinder("silver", j, j + (b - j) * 0.69, 0.025, 12)
            V.cylinder("black", j + (b - j) * 0.609, j + (b - j) * 0.666, 0.03, 12)
            V.cylinder("trim", j + (b - j) * 0.877, j + (b - j), 0.024, 12)
            V.tube("gun", [j, j + ar([0, -0.04, 0.078]), rows[-1][3] + s * X * 0.05], 0.007, 6)
        else:
            V.tube(
                "gun",
                [
                    p + s * 0.08 * X,
                    ar([s * 0.075, -0.673, 0.367]),
                    ar([s * 0.065, -0.765, 0.379]),
                    ar([s * 0.042, -0.799, 0.387]),
                ],
                0.011,
                6,
            )
    if not front:
        V.box(
            "trim",
            [0, -0.829, 0.253],
            [0.112, 0.027, 0.149],
            0.012,
            2,
            bevel=0.007,
            basis=rot(X, 0.144),
        )
        V.box(
            "trim",
            [0, -0.845, 0.253],
            [0.098, 0.018, 0.133],
            0.006,
            k=1,
            bevel=0.003,
            basis=rot(X, 0.144),
        )
        V.box("red", [0, -0.854, 0.296], [0.089, 0.012, 0.046], 0.005, 1, bevel=0.003)
        V.box("white", [0, -0.854, 0.215], [0.123, 0.013, 0.073], 0.005, 1, basis=rot(X, 0.144))
        text(V, "outline", "219", [0, -0.864, 0.216], X, Z - Y * 0.143, 0.04, 0.087, 0.15)


def framebody():
    # Step-through front spine, rack hoop, shock arms
    V.tube(
        "coat",
        path(
            [
                [0, 0.416, 0.742],
                [0, 0.357, 0.451],
                [0, 0.261, 0.253],
                [0, 0.185, 0.22],
                [0, -0.195, 0.218],
                [0, -0.266, 0.272],
                [0, -0.3, 0.512],
            ],
            22,
        ),
        0.048,
        10,
    )
    V.cylinder("coat", [0, 0.464, 0.609], [0, 0.384, 0.879], 0.045, 14)
    V.cylinder("silver", [0, 0.435, 0.698], [0, 0.37, 0.935], 0.026, 14)
    V.select("steering", [0, 0.44, 0.673])
    V.cylinder("trim", [-0.095, 0.44, 0.673], [0.095, 0.44, 0.673], 0.031, 10)
    V.select("body")
    for s in [-1, 1]:
        h = ar([s * 0.095, R, rad])
        t = ar([s * 0.095, -0.179, 0.210])
        V.cylinder("gun", h, t, 0.028, 10)
        V.cylinder("trim", h + s * X * 0.031, t + s * X * 0.031, 0.021, 10)
        u = ar([s * 0.094, -0.339, 0.631])
        v = h + 0.06 * Y
        V.cylinder("steel", v, u, 0.016, 10)
        V.cylinder("trim", v, 0.65 * v + 0.35 * u, 0.031, 12)
        V.cylinder("gun", 0.66 * u + 0.34 * v, u, 0.029, 12)
        vec = unit(u - v)
        a, b = frame(vec)
        V.tube(
            "orange",
            [
                u * t + v * (1 - t) + 0.026 * (cos(j) * a + sin(j) * b)
                for j, t in zip(lin(0, TAU * 7, 72), lin(0.196, 0.723, 72))
            ],
            0.0065,
            5,
        )
        V.tube("coat", [u, u + 0.135 * Y - 0.023 * Z, ar([s * 0.074, -0.125, 0.221])], 0.024, 10)
    # ride deck with moulded foot wells and ribbed traction strips
    V.box("coat", [0, 0.023, 0.234], [0.31, 0.478, 0.076], 0.058, k=3, bevel=0.021)
    V.box("trim", [0, 0.023, 0.273], [0.285, 0.447, 0.032], 0.046, k=3, bevel=0.01)
    for s in [-1, 1]:
        for j in range(10):
            V.box("rubber", [s * 0.073, -0.146 + j * 0.035, 0.29], [0.101, 0.010, 0.006], 0.004, k=1)
    # swing-out safety stand in the retracted position
    V.tube("trim", [[-0.1, -0.2, 0.207], [-0.149, -0.211, 0.152], [-0.144, -0.428, 0.155]], 0.011, 7)
    V.cylinder("black", [-0.144, -0.39, 0.157], [-0.144, -0.457, 0.16], 0.018, 9)
    # shell enclosing battery pack
    m = rot(X, 0.148)
    V.box("shell", [0, -0.246, 0.445], [0.222, 0.193, 0.383], 0.052, 3, bevel=0.037, basis=m)
    V.box("coat", [0, -0.255, 0.476], [0.228, 0.195, 0.208], 0.051, k=3, bevel=0.021, basis=m)
    V.box("trim", [0, -0.28, 0.62], [0.212, 0.197, 0.058], 0.048, k=3, bevel=0.014, basis=m)
    for s in [-1, 1]:
        text(V, "white", "219", [s * 0.116, -0.257, 0.495], s * Y, Z, 0.051, 0.095, 0.123)
        for i in range(3):
            V.box("sky", [s * 0.115, -0.245, 0.408 + i * 0.012], [0.006, 0.071 - 0.011 * i, 0.006])
    # saddle and loop handle
    V.cylinder("steel", [0, -0.281, 0.601], [0, -0.301, 0.777], 0.025, 12)
    V.cylinder("trim", [0, -0.281, 0.634], [0, -0.299, 0.689], 0.044, 13)
    S = []
    for z, w, d, y in [
        (0.727, 0.151, 0.221, -0.268),
        (0.754, 0.221, 0.261, -0.289),
        (0.773, 0.235, 0.298, -0.277),
        (0.798, 0.229, 0.292, -0.278),
        (0.816, 0.194, 0.241, -0.287),
        (0.819, 0.13, 0.191, -0.3),
    ]:
        S.append(
            [
                [w * 0.5 * cos(t) * (1 - 0.391 * sin(t)), y + 0.5 * d * sin(t), z - 0.009 * sin(t)]
                for t in np.arange(22) * TAU / 22
            ]
        )
    V.profile("trim", S)
    V.tube("sky", S[2], 0.004, 5, True)
    V.tube(
        "gun",
        [
            [-0.09, -0.315, 0.664],
            [-0.13, -0.416, 0.689],
            [-0.123, -0.489, 0.696],
            [-0.096, -0.507, 0.69],
            [0.096, -0.507, 0.69],
            [0.123, -0.489, 0.696],
            [0.13, -0.416, 0.689],
            [0.09, -0.315, 0.664],
        ],
        0.014,
        8,
    )
    # rear cowling, battery controller and rear lighting
    V.box("shell", [0, -0.608, 0.565], [0.207, 0.392, 0.102], 0.062, 3, bevel=0.03)
    V.box("coat", [0, -0.609, 0.604], [0.213, 0.403, 0.078], 0.066, 3, bevel=0.03)
    V.box("rubber", [0, -0.604, 0.641], [0.19, 0.346, 0.027], 0.049, k=2, bevel=0.012)
    for j in range(6):
        V.box("trim", [0, -0.716 + j * 0.047, 0.66], [0.146, 0.009, 0.013], 0.004, k=1)
    V.box("trim", [0, -0.8, 0.579], [0.138, 0.044, 0.071], 0.019, 3, bevel=0.009)
    V.box("brake", [0, -0.819, 0.578], [0.115, 0.032, 0.04], 0.014, 3, 0.01)
    for s in (-1, 1):
        V.cylinder("gun", [s * 0.069, -0.637, 0.524], [s * 0.087, -0.384, 0.682], 0.013, 8)
        V.ellipsoid("amber", [s * 0.09, -0.76, 0.552], [0.019, 0.032, 0.019], 10, 5)
        V.cylinder("gun", [s * 0.062, -0.523, 0.576], [s * 0.064, -0.311, 0.643], 0.018, 9)


def cockpit():
    # multi-gauge steering column, dashboard, grips and brakes
    V.cylinder("trim", [0, 0.395, 0.845], [0, 0.323, 1.035], 0.034, 12)
    V.ellipsoid("coat", [0, 0.337, 0.998], [0.111, 0.089, 0.061], 20, 10)
    V.box("trim", [0, 0.309, 1.043], [0.136, 0.123, 0.043], 0.027, k=3, bevel=0.016, basis=rot(X, 0.35))
    V.box("glass", [0, 0.299, 1.068], [0.101, 0.069, 0.007], 0.009, k=2, basis=rot(X, 0.35))
    for i in range(3):
        V.box(
            "sky",
            [-0.024 + i * 0.019, 0.292, 1.07],
            [0.013, 0.018, 0.005],
            0.002,
            k=1,
            basis=rot(X, 0.35),
        )
    for s in (-1, 1):
        V.tube(
            "gun",
            path(
                [
                    [0, 0.339, 1.013],
                    [s * 0.158, 0.359, 1.04],
                    [s * 0.198, 0.329, 1.076],
                    [s * 0.238, 0.298, 1.088],
                    [s * 0.338, 0.271, 1.097],
                ],
                14,
            ),
            0.015,
            10,
        )
        u = ar([s * 0.21, 0.308, 1.082])
        v = ar([s * 0.348, 0.269, 1.098])
        V.cylinder("trim", u, v, 0.023, 14)
        for i in range(7):
            j = i * 0.118 + 0.165
            V.cylinder("rubber", mix(u, v, j), mix(u, v, j + 0.024), 0.024, 10)
        V.cylinder("steel", mix(u, v, 0.97), mix(u, v, 1.02), 0.024, 12)
        V.cylinder("trim", mix(u, v, -0.22), mix(u, v, 0.049), 0.036, 10)
        V.ellipsoid("orange", u + ar([-s * 0.02, -0.009, 0.026]), [0.012, 0.016, 0.009], 10, 5)
        V.tube(
            "gun",
            path(
                [
                    u - Y * (-0.014),
                    u + s * X * 0.017 + Y * 0.057,
                    u + s * X * 0.067 + Y * 0.056,
                    v + Y * 0.058 - Z * 0.016,
                ],
                8,
            ),
            0.008,
            6,
        )
        V.tube(
            "trim",
            path(
                [
                    [s * 0.184, 0.33, 1.062],
                    [s * 0.179, 0.45, 0.971],
                    [s * 0.114, 0.436, 0.846],
                    [s * 0.05, 0.346, 0.766],
                    [s * 0.057, 0.441, 0.544],
                    [s * 0.051, 0.561, 0.282],
                ],
                22,
            ),
            0.006,
            6,
        )
    # lock beacon and inactive ride meter
    V.ellipsoid("trim", [0.127, 0.359, 1.087], [0.034, 0.034, 0.024], 12, 7)
    V.ellipsoid("silver", [0.127, 0.359, 1.102], [0.031, 0.031, 0.016], 12, 6)
    # front basket gently tapered, perforated mesh
    v0 = rect(0.310, 0.211, 0.043, k=4)
    v1 = rect(0.383, 0.287, 0.059, k=4)

    def corners(r, z):
        return ar([[x, y + 0.589, z] for x, y in r])

    base = corners(v0, 0.701)
    top = corners(v1, 0.927)
    V.profile("trim", [base - 0.028 * Z, base])
    for r in (0, 0.21, 0.43, 0.65, 0.84, 1):
        vertices = mix(base, top, r)
        V.tube("trim", vertices, 0.009 if r in (0, 1) else 0.0045, 6, True)
    for s in (-1, 1):
        for j in range(8):
            q = j / 7 - 0.5
            for u, v in [
                ([q * 0.238, 0.589 + s * 0.103, 0.701], [q * 0.288, 0.589 + s * 0.141, 0.927]),
                ([s * 0.155, 0.589 + q * 0.132, 0.701], [s * 0.191, 0.589 + q * 0.183, 0.927]),
            ]:
                V.cylinder("trim", u, v, 0.0055, 5)
        V.tube(
            "trim",
            [
                [s * 0.142, 0.519, 0.696],
                [s * 0.035, 0.448, 0.676],
                [s * 0.038, 0.445, 0.786],
                [s * 0.13, 0.462, 0.891],
            ],
            0.009,
            7,
        )
    badge = [0, 0.741, 0.82]
    V.box("coat", badge, [0.251, 0.021, 0.131], 0.01, k=2, bevel=0.007, basis=rot(X, -0.119))
    text(V, "white", "NUIST", [0, 0.756, 0.839], -X, Z + 0.119 * Y, 0.039, 0.207, 0.118)
    text(V, "white", "219", [0, 0.749, 0.784], -X, Z + 0.119 * Y, 0.029, 0.119, 0.131)
    for s in (-1, 1):
        V.box("gun", [s * 0.083, 0.717, 0.82], [0.012, 0.051, 0.042])
    # headlamp and turn signals
    p = ar([0, 0.663, 0.644])
    V.cylinder("trim", p - Y * 0.063, p + Y * 0.043, 0.061, 20, 0.067)
    V.cylinder("silver", p + Y * 0.043, p + Y * 0.057, 0.06, 20)
    V.cylinder("headlight", p + Y * 0.056, p + Y * 0.064, 0.051, 20)
    V.ellipsoid("white", p + Y * 0.063, [0.031, 0.014, 0.031], 12, 6)
    V.tube("gun", [[0, 0.448, 0.68], [0, 0.611, 0.681], [0, 0.642, 0.651]], 0.014, 8)
    for s in (-1, 1):
        V.ellipsoid("amber", [s * 0.128, 0.691, 0.676], [0.025, 0.021, 0.017], 10, 5)


if __name__ == "__main__":
    for k in (F, R):
        addwheel(k)
        if k == F:
            V.select("steering", [0, 0.44, 0.673])
        guards(k)
        V.select("body")
    framebody()
    V.select("steering", [0, 0.44, 0.673])
    cockpit()
    V.out()
