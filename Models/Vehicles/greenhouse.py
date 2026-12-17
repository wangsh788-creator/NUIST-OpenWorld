from saloon import *

roof = interp(
    [
        (-1.936, 0.954),
        (-1.813, 1.020),
        (-1.578, 1.124),
        (-1.136, 1.313),
        (-0.820, 1.405),
        (-0.503, 1.438),
        (-0.229, 1.437),
        (0.020, 1.403),
        (0.137, 1.361),
        (0.445, 1.209),
        (0.807, 1.002),
        (1.050, 0.869),
    ]
)
roofw = interp(
    [
        (-1.936, 0.674),
        (-1.730, 0.690),
        (-1.39, 0.670),
        (-0.654, 0.646),
        (-0.154, 0.646),
        (0.22, 0.651),
        (0.85, 0.706),
        (1.05, 0.725),
    ]
)
basew = interp(
    [(-1.936, 0.777), (-1.6, 0.805), (-0.850, 0.820), (-0.20, 0.821), (0.60, 0.808), (1.05, 0.767)]
)


def az(y):
    # upper corner of cabin where the curved header turns into the side glass
    topy = roof(y)
    base = top(basew(y), y)[2] - 0.006
    return topy - min(0.047, max(0.002, (topy - base) * 0.185))


def sidepos(y, u, s, d=0.0):
    xbase = basew(y)
    zbase = top(xbase, y)[2] - 0.026
    t = 1 - (1 - u) ** 0.82 if u <= 1.0 else 1
    x = mix(xbase, roofw(y), t) + 0.009 * sin(u * pi)
    return ar([s * (x + d), y, mix(zbase, az(y), u)])


def over(y, t, s, d=0.0):
    return ar([s * roofw(y) * t, y, roof(y) + (az(y) - roof(y)) * (0.56 * t**2 + 0.44 * t**6) + d])


def roofline():
    yy = lin(-1.936, 1.05, 58)
    for s in (-1, 1):
        B.grid(
            "coat",
            [[sidepos(y, u, s) for u in (0.0, 0.15, 0.35, 0.65, 0.82, 0.91, 0.96, 1.0)] for y in yy],
            ref=X * s,
        )
        B.grid(
            "coat",
            [
                [over(y, u, s) for u in (0.0, 0.18, 0.36, 0.52, 0.68, 0.78, 0.87, 0.94, 0.98, 1.0)]
                for y in yy
            ],
            ref=Z,
        )
        # Front/rear wrap-around windscreen with black enamel frit and a perimeter seal
        for front in (True, False):
            for inset, off, material in [(0, 0.007, "seam"), (0.028, 0.012, "glass")]:

                def wind(k, t):
                    y0 = 0.058 - 0.068 * t * t if front else -1.841 + 0.149 * t * t
                    y1 = 0.962 - 0.13 * t * t if front else -0.835 - 0.035 * t * t
                    y = mix(y0, y1, k)
                    return over(y, t, s, off)

                B.grid(
                    material,
                    [
                        [wind(k, t) for t in lin(0, 0.957 - inset, 13)]
                        for k in lin(inset, 1 - inset, 16)
                    ],
                    ref=Z,
                )
            for u in (0, 1):
                B.tube("trim", [wind(u, t) for t in lin(0, 0.96, 13)], 0.008, 5)
            # seal at the pillar
            B.tube("trim", [wind(k, 0.954) for k in lin(0, 1, 12)], 0.008, 6)
        # Panorama glass
        B.grid(
            "seam",
            [[over(y, t, s, 0.004) for t in lin(0, 0.80, 9)] for y in lin(-0.76, -0.083, 12)],
            ref=Z,
        )
        B.grid(
            "glass",
            [[over(y, t, s, 0.007) for t in lin(0, 0.76, 9)] for y in lin(-0.735, -0.106, 12)],
            ref=Z,
        )

        # arcing window surround. Glazing follows the roof rake and falls toward the mirror.
        def low(u):
            return 0.12 + 0.37 * smooth((-u - 0.948) / 0.626) + 0.17 * smooth((u - 0.615) / 0.31)

        def high(u):
            return 0.893 - 0.279 * smooth((-u - 1.188) / 0.40) - 0.34 * smooth((u - 0.457) / 0.46)

        def sill(y, s, r, d):
            return sidepos(y, mix(low(y), high(y), r), s, d)

        def pane(l, r, mat, n=24, offs=0.008, b=0.0, t=1.0):
            B.grid(mat, [[sill(y, s, k, offs) for k in lin(b, t, 6)] for y in lin(l, r, n)], ref=X * s)

        pane(-1.565, 0.837, "trim", 45, 0.009)
        pane(-1.49, -1.132, "glass", 9, 0.015, 0.10, 0.817)
        pane(-1.097, -0.400, "glass", 17, 0.014, 0.045, 0.94)
        pane(-0.309, 0.776, "glass", 21, 0.014, 0.045, 0.94)
        for t in (0.0, 1.0):
            B.tube(
                "steel" if not t else "gun",
                [sill(y, s, t, 0.017) for y in lin(-1.559, 0.83, 42)],
                0.008 if not t else 0.006,
                5,
            )
        for y in (-0.402, -0.31, -1.102):
            B.tube("seam", [sill(y, s, t, 0.020) for t in lin(0, 1, 8)], 0.006, 5)
        # flush door handles and panel cut lines
        for y in (-0.955, -0.222):
            z = zs(y) - 0.093
            B.tube("seam", [fpoint(s, l, z, 0.002) for l in lin(y - 0.076, y + 0.085, 7)], 0.017, 7)
            B.tube(
                "gun", [fpoint(s, l, z + 0.003, 0.013) for l in lin(y - 0.054, y + 0.071, 6)], 0.009, 6
            )
        # seams from sill to belt, then shoulder to side glass
        for ya, ye, drop in ((0.831, 0.767, 0.182), (-0.335, -0.367, 0.181), (-1.127, -0.871, 0.183)):
            h = zs(ya)
            line = []
            for k in lin(0, 1, 18):
                y = mix(ye, ya, k) + (0.041 if ya < -0.98 else 0.014) * sin(pi * k)
                z = mix(drop, h, k)
                line.append(fpoint(s, y, z, 0.002))
            line.extend([top(s * t, ya, 0.002) for t in lin(w(ya) * 0.944, basew(ya), 7)])
            B.tube("seam", line, 0.0039, 5)
        # wing mirrors with turn lamps
        base = sidepos(0.700, 0.245, s, 0.001)
        B.tube(
            "trim",
            [base, base + ar([s * 0.064, -0.029, 0.021]), base + ar([s * 0.123, -0.068, 0.084])],
            0.021,
            8,
        )
        mp = base + ar([s * 0.155, -0.087, 0.092])
        B.ellipsoid("trim", mp, [0.127, 0.081, 0.061], 16, 8)
        B.ellipsoid("coat", mp + ar([0, 0.003, 0.019]), [0.128, 0.081, 0.048], 16, 7)
        B.ellipsoid("steel", mp + ar([0, -0.065, 0.004]), [0.093, 0.019, 0.041], 12, 6)
        B.tube(
            "headlight",
            [mp + ar([s * 0.128 * cos(a), 0.082 * sin(a), 0.001]) for a in lin(0.34, 1.78, 8)],
            0.004,
            5,
        )
        # wipers
        ls = []
        for x in lin(0.03, 0.576, 10):
            y = 0.933 - 0.19 * x**2 - 0.039 * x
            ls.append(over(y, x / 0.714, s, 0.025))
        B.tube("seam", ls, 0.006, 5)
    # shark fin, floating deck lid spoiler
    # Swept telematics aerial seated on the roof, away from the rear light.
    B.ellipsoid("trim", [0, -0.689, 1.417], [0.044, 0.109, 0.021], 12, 6)
    B.prism(
        "coat",
        [
            [-0.019, -0.770, 1.41],
            [-0.019, -0.739, 1.492],
            [-0.019, -0.707, 1.49],
            [-0.019, -0.588, 1.424],
        ],
        [0.038, 0, 0],
    )
    B.tube("brake", [over(-0.902, t, sign(t), 0.022) for t in lin(-0.33, 0.33, 12)], 0.009, 6)
    B.grid(
        "trim",
        [
            [top(x, t, 0.011 + 0.012 * (abs(x) / 0.708) ** 2) for x in lin(-0.708, 0.708, 30)]
            for t in (-2.278, -2.204)
        ],
        ref=Z,
    )


def cabin():
    for s in (-1, 1):
        for y in (-0.74, 0.28):
            p = ar([s * 0.374, y, 0.77])
            m = rot(X, 0.177)
            B.box("trim", p, [0.483, 0.18, 0.592], 0.068, k=2, bevel=0.022, basis=m)
            B.box("trim", p + Z * 0.330, [0.264, 0.17, 0.167], 0.053, k=2, bevel=0.025, basis=m)
            B.box("trim", p + Y * 0.209 - Z * 0.231, [0.472, 0.498, 0.125], 0.057, k=2, bevel=0.017)
    B.tube(
        "seam",
        arc([-0.405, 0.537, 0.898], 0.158, 0, TAU, -Y * 0.351 + Z * 0.937, X, 22),
        0.019,
        6,
        loop=True,
    )
    B.cylinder("seam", [-0.405, 0.751, 0.796], [-0.405, 0.537, 0.898], 0.063, 12)
    B.tube("trim", [[-0.556, 0.534, 0.889], [-0.405, 0.537, 0.898], [-0.254, 0.534, 0.889]], 0.032, 8)
    B.box("trim", [0, 0.766, 0.704], [1.34, 0.316, 0.223], 0.1, k=2, bevel=0.04)


if __name__ == "__main__":
    basebody()
    bumper()
    roofline()
    cabin()
    car_wheels(B)
    B.out()
