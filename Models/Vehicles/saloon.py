"""Jiangpu 219: original long-roof compact four door sport saloon. X right, Y front, Z up."""

from kit import *
from wheels import car_wheels
from fontlines import text

MAT = PALETTE.copy()
MAT.update(
    coat=("#247E8D", "coat"),
    glass=("#243748", "glass"),
    glasslight=("#345269", "glass"),
    contour="#14282F",
)
B = Vehicle("car", MAT)
w = interp(
    [
        (-2.285, 0.840),
        (-2.10, 0.893),
        (-1.78, 0.918),
        (-1.45, 0.938),
        (-1.20, 0.935),
        (-0.68, 0.919),
        (0.05, 0.908),
        (0.8, 0.92),
        (1.33, 0.935),
        (1.65, 0.929),
        (2.03, 0.896),
        (2.30, 0.823),
    ]
)
zc = interp(
    [
        (-2.285, 0.943),
        (-2.095, 0.965),
        (-1.95, 0.970),
        (-1.655, 0.970),
        (-0.6, 0.934),
        (0.40, 0.903),
        (1.05, 0.899),
        (1.53, 0.855),
        (1.96, 0.790),
        (2.225, 0.722),
        (2.30, 0.698),
    ]
)
zs = interp(
    [
        (-2.285, 0.829),
        (-2.12, 0.862),
        (-1.87, 0.912),
        (-1.47, 0.939),
        (-1.15, 0.926),
        (-0.84, 0.882),
        (-0.23, 0.844),
        (0.56, 0.827),
        (1.1, 0.845),
        (1.445, 0.846),
        (1.71, 0.808),
        (2.08, 0.734),
        (2.30, 0.648),
    ]
)
zlow = interp(
    [
        (-2.285, 0.231),
        (-2.06, 0.206),
        (-1.80, 0.159),
        (-0.85, 0.153),
        (0.45, 0.15),
        (1.61, 0.153),
        (2.08, 0.152),
        (2.30, 0.155),
    ]
)


def bend(x, y):
    return y - sign(y) * smooth((abs(y) - 1.81) / 0.49) * (
        0.049 * (x / 0.91) ** 2 + 0.126 * (x / 0.91) ** 5
    )


def fold(y):
    dy = abs(abs(y) - 1.371)
    return sat((0.423 - dy) / 0.059)


def arch(y, low):
    dy = abs(abs(y) - 1.371)
    if dy <= 0.374:
        return 0.302 + 0.413 * sqrt(max(0, 1 - (dy / 0.374) ** 2))
    if dy < 0.39:
        return 0.302 + (0.159 - 0.302) * (dy - 0.374) / 0.016
    return low


def flank(y, s=1):
    a = w(y)
    l = zlow(y)
    b = zs(y)
    base = arch(y, l)
    e = fold(y)
    # fold deforms from inset sill to rolled wheel arch to shoulder
    ap = 1 - smooth((base - 0.22) / 0.41)

    def node(scale, h):
        x = a * scale
        return ar((s * x, bend(x, y), h))

    return ar(
        [
            node(0.905 + 0.086 * e, base),
            node(0.944 + 0.052 * e, base + 0.041 * (b - base)),
            node(0.975 + 0.026 * e, base + 0.126 * (b - base)),
            node(0.976 + 0.028 * e, base + 0.235 * (b - base)),
            node(0.967 + 0.038 * e, base + 0.39 * (b - base)),
            node(0.995 + 0.010 * e, base + 0.657 * (b - base)),
            node(1.0, base + 0.763 * (b - base)),
            node(0.995, base + 0.792 * (b - base)),
            node(0.997, base + 0.824 * (b - base)),
            node(0.982, base + 0.921 * (b - base)),
            node(0.946, b),
        ]
    )


def fpoint(s, y, z, add=0.0):
    flankpts = flank(y, s)
    zz = flankpts[:, 2]
    x = float(np.interp(z, zz, flankpts[:, 0]))
    return ar([x + s * add, bend(abs(x), y), z])


def bonnet(s, y):
    a = w(y)
    h = zc(y)
    b = zs(y)
    hump = -0.024 * smooth((y - 0.95) / 0.57) + 0.009 * smooth((-y - 1.52) / 0.41)

    def node(t, drop, off=0):
        x = a * t
        return ar((x * s, bend(x, y), mix(h, b, drop) + off))

    return ar(
        [
            node(0, 0),
            node(0.34, 0.049),
            node(0.49, 0.15, hump * 0.39),
            node(0.583, 0.24, hump),
            node(0.61, 0.23, hump * 0.63),
            node(0.68, 0.19, 0.006),
            node(0.785, 0.30, 0.004),
            node(0.863, 0.6),
            node(0.924, 0.866),
            node(0.946, 1),
        ]
    )


def top(x, y, dz=0):
    sides = bonnet(sign(x), y)
    return ar([x, bend(abs(x), y), float(np.interp(abs(x), abs(sides[:, 0]), sides[:, 2])) + dz])


def basebody():
    ys = np.unique(
        np.round(
            np.r_[
                lin(-2.285, 2.30, 48),
                -2.245,
                -2.225,
                2.24,
                2.27,
                -2.025,
                2.02,
                *[v + 0.374 * np.cos(lin(0, pi, 20)) for v in (-1.371, 1.371)],
                *[
                    [v + t * k for k in (-1, 1) for t in (0.389, 0.383, 0.412, 0.46)]
                    for v in (-1.371, 1.371)
                ],
            ],
            5,
        )
    )
    ys = [
        float(y)
        for y in ys
        if not (0.3739 < abs(abs(y) - 1.371) < 0.3741 and abs(abs(abs(y) - 1.371) - 0.374) > 0.0000001)
    ]
    B.box("black", [0, 0, 0.171], [1.347, 4.18, 0.053], 0.13, 3)
    B.box("trim", [0, 0, 0.180], [1.645, 1.88, 0.07], 0.106, 3)
    for s in [-1, 1]:
        B.grid("coat", [flank(y, s) for y in ys], ref=X * s)
        B.grid("coat", [bonnet(s, y) for y in ys], ref=Z)
        inner = []
        for y in ys:
            v = flank(y, s)[0]
            q = ar([s * 0.657, v[1] * 0.999, v[2] - 0.014])
            inner.append([v, q])
        B.grid("trim", inner, ref=-Z)
        # Shield the wheelhouse from through-light, including when viewed from road level.
        B.grid("black", [[q, ar([q[0], q[1], 0.154])] for _, q in inner], ref=s * X)
        B.grid("trim", [[q, ar([0.0, q[1], 0.154])] for _, q in inner], ref=-Z)
        for axle in (-1.371, 1.371):
            yy = np.round(
                axle + np.r_[-0.389, -0.383, -0.374 * np.cos(lin(0, pi, 20)), 0.383, 0.389], 5
            )
            B.tube("trim", [flank(y, s)[0] for y in yy], 0.008, 5, cap=False)
        # Rocker blade with inset gloss strip.
        lo = []
        hi = []
        for y in lin(-0.98, 0.98, 19):
            l = zlow(y)
            xt = 0.890 + 0.029 * (abs(y) / 0.98) ** 2
            lo.append(
                [
                    [s * (xt - 0.044), y, l + 0.037],
                    [s * xt, y, l + 0.02],
                    [s * (xt + 0.004), y, l - 0.024],
                    [s * (xt - 0.065), y, l - 0.029],
                ]
            )
            hi.append([s * (xt + 0.005), y, l + 0.014])
        B.profile("seam", lo, flip=s < 0)
        B.tube("steel", hi, 0.0042, 5)
        # paired bonnet creases
        for yy in (lin(0.984, 2.22, 32), lin(-2.19, -1.899, 10)):
            a = []
            for y in yy:
                v = bonnet(s, y)[5].copy()
                v += Z * 0.002
                a.append(v)
            B.tube("seam", a, 0.0039, 5)
    for e in [-1, 1]:
        y = 2.30 if e == 1 else -2.285
        for s in [-1, 1]:
            shell = []
            for j, (x0, h0) in enumerate(zip(np.linspace(0, 0.946, 14), np.linspace(0, 1, 14))):
                h = top(s * x0 * w(y), y)[2]
                shell.append(
                    [
                        ar(
                            [
                                s * x0 * abs(f[0]) / 0.946,
                                bend(x0 * abs(f[0]) / 0.946, y),
                                mix(zlow(y), h, (f[2] - zlow(y)) / (zs(y) - zlow(y))),
                            ]
                        )
                        for f in flank(y, s)
                    ]
                )
            B.grid("coat", shell, ref=Y * e)
            B.grid("trim", [[row[0], row[0] - e * Y * 0.263 - Z * 0.009] for row in shell], ref=-Z)
        B.cylinder("trim", [-0.718, e * 1.371, 0.333], [0.718, e * 1.371, 0.333], 0.041, 10)
        B.box("trim", [0, e * 1.371, 0.157], [1.293, 0.315, 0.062], 0.056, 2, 0.017)
        B.box(
            "black", [0, e * 1.963, 0.205 if e < 0 else 0.176], [1.578, 0.385, 0.047], 0.039, 2, 0.018
        )
        for s in (-1, 1):
            B.cylinder("gun", [s * 0.485, e * 1.312, 0.177], [s * 0.690, e * 1.371, 0.287], 0.032, 8)
    for s in (-1, 1):
        B.box("gun", [s * 0.629, 0, 0.145], [0.073, 1.86, 0.024], 0.017, 2, 0.006)
    for j in range(7):
        B.box("trim", [0, (j - 3) * 0.229, 0.140], [1.142, 0.055, 0.03], 0.014, 1, 0.007)


def face(direction, x, z, d=0):
    y = 2.30 if direction == 1 else -2.285
    return ar([x, bend(abs(x), y) + direction * d, z])


def fpanel(mat, e, pts, d=0.015):
    # subdivided rounded intake panel
    for (x0, lo0, hi0), (x1, lo1, hi1) in zip(pts[:-1], pts[1:]):
        B.grid(
            mat,
            [[face(e, x0, lo0, d), face(e, x0, hi0, d)], [face(e, x1, lo1, d), face(e, x1, hi1, d)]],
            ref=e * Y,
        )
        for h0, h1, normal in ((lo0, lo1, -Z), (hi0, hi1, Z)):
            B.grid(mat, [[face(e, x0, h0, i), face(e, x1, h1, i)] for i in (-0.012, d)], ref=normal)
    for (x, lo, hi), dx in ((pts[0], -1), (pts[-1], 1)):
        if x:
            B.grid(
                mat, [[face(e, x, lo, i), face(e, x, hi, i)] for i in (-0.012, d)], ref=X * dx * sign(x)
            )


def lightstrip(mat, e, a, r, d=0.025, n=6):
    B.tube(mat, [face(e, x, z, d) for x, z in a], r, n)


def bumper():
    # sculpted lower intake, mesh, air curtains, shoulder-height lights
    for s in (-1, 1):
        fpanel(
            "trim",
            1,
            [
                (0, 0.181, 0.453),
                (s * 0.167, 0.186, 0.456),
                (s * 0.402, 0.192, 0.465),
                (s * 0.448, 0.209, 0.479),
                (s * 0.520, 0.232, 0.440),
                (s * 0.527, 0.235, 0.379),
                (s * 0.575, 0.284, 0.310),
            ],
            0.017,
        )
        fpanel(
            "black",
            1,
            [
                (0, 0.227, 0.415),
                (s * 0.198, 0.227, 0.418),
                (s * 0.385, 0.232, 0.423),
                (s * 0.434, 0.238, 0.423),
                (s * 0.527, 0.290, 0.303),
            ],
            0.023,
        )
        for y in (0.254, 0.292, 0.334, 0.372, 0.399):
            a = 0.494 - (y - 0.28) * 0.5
            lightstrip(
                "gun" if y == 0.254 else "trim",
                1,
                [(0, y), (s * a * 0.5, y + 0.0015), (s * a, y + 0.005)],
                0.0065,
                0.030,
                5,
            )
        for x in (0.043, 0.097, 0.151, 0.205, 0.259, 0.313, 0.367):
            lightstrip("trim", 1, [(s * x, 0.246), (s * (x + 0.039), 0.404)], 0.0042, 0.03, 4)
        fpanel(
            "seam",
            1,
            [
                (s * 0.544, 0.369, 0.430),
                (s * 0.592, 0.255, 0.513),
                (s * 0.665, 0.237, 0.535),
                (s * 0.750, 0.25, 0.524),
                (s * 0.757, 0.327, 0.5),
            ],
            0.020,
        )
        fpanel(
            "black",
            1,
            [
                (s * 0.621, 0.28, 0.45),
                (s * 0.653, 0.257, 0.49),
                (s * 0.710, 0.276, 0.493),
                (s * 0.720, 0.343, 0.483),
            ],
            0.029,
        )
        lightstrip(
            "gun",
            1,
            [(s * x, z) for x, z in [(0.602, 0.478), (0.621, 0.259), (0.745, 0.269)]],
            0.008,
            0.036,
        )
        for k in (0.311, 0.363, 0.418):
            lightstrip("trim", 1, [(s * 0.63, k), (s * 0.737, k + 0.012)], 0.009, 0.037, 4)
        # eyebrow and pair of projector units
        fpanel(
            "seam",
            1,
            [
                (s * x, a, b)
                for x, a, b in [
                    (0.185, 0.601, 0.606),
                    (0.318, 0.567, 0.632),
                    (0.512, 0.533, 0.661),
                    (0.693, 0.543, 0.679),
                    (0.766, 0.578, 0.664),
                    (0.78, 0.633, 0.652),
                ]
            ],
            0.024,
        )
        fpanel(
            "glasslight",
            1,
            [
                (s * x, a, b)
                for x, a, b in [
                    (0.30, 0.599, 0.615),
                    (0.483, 0.552, 0.645),
                    (0.572, 0.543, 0.642),
                    (0.702, 0.565, 0.658),
                    (0.75, 0.585, 0.650),
                ]
            ],
            0.030,
        )
        for x in (0.497, 0.624):
            p = face(1, x * s, 0.600, 0.041)
            B.cylinder("steel", p, p + 0.014 * Y, 0.046, 12)
            B.cylinder("glass", p + 0.014 * Y, p + 0.020 * Y, 0.036, 12)
            B.cylinder("headlight", p + 0.021 * Y, p + 0.023 * Y, 0.021, 12)
        lightstrip(
            "headlight",
            1,
            [
                (s * x, z)
                for x, z in [
                    (0.234, 0.602),
                    (0.365, 0.624),
                    (0.517, 0.648),
                    (0.691, 0.667),
                    (0.756, 0.655),
                ]
            ],
            0.0108,
            0.043,
        )
        lightstrip(
            "headlight",
            1,
            [(s * x, z) for x, z in [(0.41, 0.566), (0.533, 0.544), (0.645, 0.552), (0.679, 0.566)]],
            0.006,
            0.047,
        )
        lightstrip("amber", 1, [(s * 0.746, 0.595), (s * 0.745, 0.639)], 0.009, 0.048)
        # rear fascia glass and long blade lamps
        fpanel(
            "trim",
            -1,
            [
                (s * x, a, b)
                for x, a, b in [
                    (0, 0.711, 0.803),
                    (0.38, 0.707, 0.804),
                    (0.529, 0.683, 0.823),
                    (0.683, 0.659, 0.846),
                    (0.765, 0.70, 0.836),
                    (0.79, 0.784, 0.815),
                ]
            ],
            0.022,
        )
        fpanel(
            "red",
            -1,
            [
                (s * x, a, b)
                for x, a, b in [
                    (0.282, 0.757, 0.77),
                    (0.521, 0.701, 0.790),
                    (0.664, 0.679, 0.812),
                    (0.766, 0.739, 0.8),
                    (0.779, 0.785, 0.8),
                ]
            ],
            0.032,
        )
        lightstrip(
            "brake",
            -1,
            [
                (s * x, z)
                for x, z in [
                    (0, 0.76),
                    (0.27, 0.76),
                    (0.413, 0.764),
                    (0.512, 0.784),
                    (0.592, 0.792),
                    (0.691, 0.809),
                    (0.788, 0.800),
                ]
            ],
            0.011,
            0.044,
        )
        lightstrip(
            "brake",
            -1,
            [
                (s * x, z)
                for x, z in [
                    (0.466, 0.75),
                    (0.548, 0.72),
                    (0.668, 0.692),
                    (0.736, 0.740),
                    (0.759, 0.776),
                ]
            ],
            0.012,
            0.046,
        )
        for x in (0.534, 0.573, 0.612, 0.651, 0.690, 0.729):
            lightstrip("brake", -1, [(s * x, 0.726), (s * (x + 0.025), 0.770)], 0.006, 0.045, 5)
        lightstrip("white", -1, [(s * 0.385, 0.727), (s * 0.505, 0.721)], 0.005, 0.04)
        fpanel(
            "seam",
            -1,
            [
                (s * x, a, b)
                for x, a, b in [
                    (0, 0.204, 0.379),
                    (0.406, 0.193, 0.398),
                    (0.564, 0.209, 0.422),
                    (0.672, 0.238, 0.438),
                    (0.738, 0.258, 0.426),
                    (0.782, 0.311, 0.414),
                ]
            ],
            0.019,
        )
        lightstrip(
            "brake", -1, [(s * 0.562, 0.407), (s * 0.680, 0.424), (s * 0.731, 0.411)], 0.011, 0.033
        )
        for x in (0.189, 0.353, 0.507):
            p = face(-1, s * x, 0.283, 0.022)
            B.box("black", p, [0.022, 0.06, 0.149])
        for e in (-1, 1):
            zz = 0.907 if e == -1 else 0.685
            lightstrip(
                "seam",
                e,
                [(s * x, zz - 0.038 * (x / 0.687) ** 1.6) for x in lin(0, 0.595, 13)],
                0.004,
                0.008,
            )
            z0 = 0.226 if e == -1 else 0.150
            lip = []
            for x in lin(0.0, 0.781, 15):
                rise = (0.041 if e < 0 else 0.015) * (x / 0.78) ** 3
                z = z0 + rise
                lip.append(
                    [
                        face(e, s * x, z + 0.017, -0.104),
                        face(e, s * x, z + 0.016, 0.034),
                        face(e, s * x, z - 0.016, 0.039),
                        face(e, s * x, z - 0.023, -0.106),
                    ]
                )
            B.grid("trim", lip, wrap_u=True, flat=True, flip=e * s == 1)
            B.poly("trim", lip[-1], ref=X * s)
    # custom registration, lightning bird badge
    for e in (-1, 1):
        z = 0.563 if e == -1 else 0.424
        p = face(e, 0.0, z, 0.05)
        B.box("seam", p, [0.48, 0.03, 0.164], 0.007, k=1)
        B.box("trim", p - e * 0.026 * Y, [0.439, 0.031, 0.137], 0.007, k=1)
        p += e * 0.018 * Y
        B.box("plate", p, [0.458, 0.006, 0.142])
        B.box("blackplate", p + [0.194 * e, 0.005 * e, 0], [0.041, 0.008, 0.105])
        text(
            B,
            "blackplate",
            "N·21906",
            p + Y * 0.007 * e - X * 0.024 * e,
            -e * X,
            Z,
            0.082,
            0.335,
            0.159,
        )
        z = 0.838 if e == -1 else 0.602
        for s in (-1, 1):
            B.poly(
                "silver",
                [
                    face(e, s * x, z + v, 0.023)
                    for x, v in [(0.001, 0.008), (0.056, 0.032), (0.009, -0.022), (0.000, -0.022)]
                ],
                e * Y,
            )
