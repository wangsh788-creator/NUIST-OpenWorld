from kit import *


def wheel(V, cen, s, kind="sedan", r=0.333, width=0.221):
    p = ar(cen)
    u = Y
    v = Z
    axis = s * X

    def out(a, dy=0, dz=0):
        return p + a * axis + dy * u + dz * v

    def cyl(mat, a, b, r, m=16, y=0, z=0):
        V.cylinder(mat, out(a, y, z), out(b, y, z), r, m)

    # tyre profile, angled shoulder, rolled sidewall and deep longitudinal rain channels
    h = width * 0.5
    car = kind == "sedan"
    n = 36 if car else 32
    d = r * (0.716 if car else 0.598)
    profile = [
        (-h * 0.79, 0.9 * d),
        (-h * 1.00, d),
        (-h * 1.03, 0.872 * r),
        (-h * 0.935, 0.973 * r),
        (-h * 0.754, r),
    ]
    for i in (-0.425, 0, 0.425):
        a = h * i
        profile.extend(
            [(a - 0.004, r), (a - 0.0025, r - 0.0055), (a + 0.0025, r - 0.0055), (a + 0.004, r)]
        )
    profile.extend(
        [
            (h * 0.754, r),
            (h * 0.935, 0.973 * r),
            (h * 1.03, 0.872 * r),
            (h * 1.00, d),
            (h * 0.79, 0.90 * d),
        ]
    )
    V.lathe("tire", p, axis, profile, n, True)
    cyl("black", -0.84 * h, 0.58 * h, d * 0.953, 24)
    V.lathe(
        "rubber",
        p,
        axis,
        [(h * 1.01, d * 1.04), (h * 1.044, d * 1.066), (h * 1.044, d * 1.093), (h * 1.01, d * 1.115)],
        n,
    )
    # rim has painted and machined lip, contrasting spoke infill
    V.lathe(
        "gun",
        p,
        axis,
        [
            (0.42 * h, 0.86 * d),
            (0.98 * h, 0.972 * d),
            (1.018 * h, d),
            (0.84 * h, 1.003 * d),
            (0.38 * h, 0.95 * d),
        ],
        n,
        True,
    )
    V.lathe(
        "silver",
        p,
        axis,
        [(h * 0.991, d), (h * 1.037, 0.997 * d), (h * 1.022, 0.948 * d), (0.98 * h, 0.946 * d)],
        n,
        True,
    )
    cyl("steel", h * 0.60, h * 0.64, 0.8 * d, 26)
    cyl("gun", h * 0.64, h * 0.67, 0.42 * d, 16)
    V.lathe("gun", p, axis, [(h * 0.64, d * 0.735), (h * 0.655, d * 0.75), (h * 0.64, d * 0.78)], n)
    V.box("red", out(h * 0.69, -0.68 * d, 0.0), (0.04, 0.064, 0.15), r=0.013, k=1)
    if car:
        for i in range(5):
            a = TAU * i / 5 + 0.09
            radial = Y * cos(a) + Z * sin(a)
            trans = -Y * sin(a) + Z * cos(a)
            for wing in (-1, 1):
                # Sweep the tips in opposite directions around the axle.
                # tapered dual spokes with independent milled accents
                sp = [
                    (0.17, -0.085),
                    (0.31, -0.099),
                    (0.74, 0.018),
                    (0.969, 0.015),
                    (0.952, 0.133),
                    (0.68, 0.151),
                    (0.37, 0.060),
                    (0.185, 0.09),
                ]
                shape = [
                    out(h * 0.723) + d * (radial * x + wing * trans * (y + 0.155 * x)) for x, y in sp
                ]
                V.prism("gun", shape, axis * (h * 0.259))
                top = [
                    (0.198, -0.035),
                    (0.35, -0.067),
                    (0.757, 0.079),
                    (0.96, 0.083),
                    (0.941, 0.134),
                    (0.701, 0.132),
                    (0.354, 0.036),
                    (0.19, 0.075),
                ]
                skin = [
                    out(h * 0.988) + d * (radial * x + wing * trans * (y + 0.155 * x)) for x, y in top
                ]
                V.poly("silver", skin, axis)
            cyl("black", 0.66 * h, 0.675 * h, 0.009, 6, 0.61 * d * cos(a), 0.61 * d * sin(a))
    else:
        cyl("silver", 0.71 * h, 0.94 * h, 0.931 * d, 24)
        for i in range(8):
            a = TAU * (i + 0.5) / 8
            cyl("black", 0.94 * h, 0.949 * h, 0.15 * d, 10, 0.695 * d * cos(a), 0.695 * d * sin(a))
    cyl("gun", 0.9 * h, h * 1.04, 0.289 * d, 16)
    cyl("silver", 1.04 * h, 1.063 * h, 0.159 * d, 16)
    cyl("black", 1.063 * h, 1.071 * h, 0.105 * d, 12)
    for i in range(5 if car else 6):
        a = TAU * (i + 0.5) / (5 if car else 6)
        cyl("silver", 1.036 * h, 1.068 * h, 0.01, 6, 0.21 * d * cos(a), 0.21 * d * sin(a))
    if car:
        l = out(h * 1.072)
        tri = [l - 0.012 * Y - 0.009 * Z, l + 0.015 * Z, l + 0.012 * Y - 0.009 * Z, l - 0.006 * Z]
        V.poly("silver", tri, axis)


def car_wheels(V, front=1.371, rear=-1.371, track=0.798, r=0.333, width=0.221, kind="sedan"):
    for s in (-1, 1):
        for y in (front, rear):
            group = "wheel" + ("F" if y > 0 else "R") + ("R" if s == 1 else "L")
            p = [s * track, y, r]
            V.select(group, p)
            wheel(V, p, s, kind, r, width)
    V.select("body")
