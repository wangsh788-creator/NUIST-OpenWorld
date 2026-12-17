"""Campus electric shuttle. Inspired by the September 2026 NUIST welcome-day bus."""

from kit import *
from wheels import car_wheels
from fontlines import text

m = PALETTE.copy()
m.update(
    coat=("#64B9ED", "coat"),
    white="#EFF6FC",
    glass=("#273B45", "glass"),
    glasslight=("#364C58", "glass"),
    cyan="#89EEFF",
    blue="#1875B2",
    green="#247058",
    contour="#40556A",
    ivory="#C7E4EC",
)
S = Vehicle("bus", m)
a = 0.976
b = 2.818
edge = 0.177
flat = b - edge
zf = 0.262
za = 1.203
wr = 0.341
wf = 1.782
wb = -1.705


def shrink(z):
    return (
        0.011 * smooth((z - 1.25) / 0.54)
        + 0.014 * smooth((z - 1.79) / 0.597)
        + 0.025 * smooth((0.54 - z) / 0.35)
    )


def tip(z, side):
    return b - (0.091 if side > 0 else 0.044) * max(0, z - 1.22) - 0.026 * smooth((0.49 - z) / 0.285)


def rr(z, side):
    return edge + 0.043 * smooth((z - 1.05) / 1.1)


def cr(z, side):
    return 0.044 + 0.027 * smooth((z - 0.75) / 0.51) if side > 0 else 0.017


def face(x, y, z, offset=0.0):
    r = rr(z, y)
    h = a - shrink(z) - r
    d = (
        tip(z, y)
        + cr(z, y) * (1 - min(1.0, (x / h) ** 2))
        - (r - sqrt(max(0, r * r - (abs(x) - h) ** 2)) if abs(x) > h else 0)
    )
    return ar([x, y * (d + offset), z])


def side(s, y, z, offset=0.0):
    return ar([s * (a - shrink(z) + offset), y, z])


def capline(s, z, sgn, t, rise=0):
    return face(s * t * (a - shrink(z)), sgn, z, rise)


def sidecap(s, z, e):
    return ar([s * (a - shrink(z)), e * (tip(z, e) - rr(z, e)), z])


def shield(z0, z1, front, mat, cuts=5):
    for s in (-1, 1):
        rows = []
        for z in lin(z0, z1, cuts):
            h = a - shrink(z) - rr(z, front)
            r = rr(z, front)
            p = [face(s * w, front, z) for w in lin(0, h, 9)[:-1]]
            c = ar([s * h, front * (tip(z, front) - r), z])
            p += [c + ar([s * r * sin(t), front * r * cos(t), 0]) for t in lin(0, pi / 2, 7)]
            rows.append(p)
        S.grid(mat, rows, ref=(front * Y + 0.3 * X * s))


def flanks(z0, z1, mat, cuts=3):
    for s in (-1, 1):
        S.grid(mat, [[sidecap(s, z, -1), sidecap(s, z, 1)] for z in lin(z0, z1, cuts)], ref=s * X)


def lip(z, mat, thickness=0.012):
    for e in (-1, 1):
        h = a - shrink(z) - rr(z, e)
        r = rr(z, e)
        for s in (-1, 1):
            c = ar([s * h, e * (tip(z, e) - r), z])
            p = [face(s * w, e, z) for w in lin(0, h, 6)[:-1]]
            p += [c + ar([s * r * sin(t), e * r * cos(t), 0]) for t in lin(0, pi / 2, 8)]
            p.append(side(s, 0, z))
            S.tube(mat, p, thickness, 5, cap=False)


def low(y):
    d = min(abs(y - wf), abs(y - wb))
    r = 0.388
    if d < r:
        return 0.351 + sqrt(max(0, r * r - d * d))
    return zf


def sides():
    for s in (-1, 1):
        ys = np.unique(
            np.r_[
                lin(-flat, flat, 42),
                *[a0 + 0.387999 * np.cos(lin(0, pi, 18)) for a0 in (wf, wb)],
                *[a0 + np.array([-0.397, 0.397]) for a0 in (wf, wb)],
            ]
        )
        for i in range(3):
            rows = []
            for y in ys:
                z = low(y)
                zl, zh = ((z, 0.75), (0.75, 1.15), (1.15, za))[i]
                if i == 0:
                    rows.append(
                        [
                            side(s, y, l)
                            for l in [
                                zl,
                                zl + min(0.017, (zh - zl) * 0.12),
                                mix(zl, zh, 0.315),
                                mix(zl, zh, 0.665),
                                zh,
                            ]
                        ]
                    )
                else:
                    rows.append([side(s, y, l) for l in [zl, zh]])
            S.grid("coat", rows, ref=X * s)
        inner = []
        for y in ys:
            q = side(s, y, low(y))
            inner.append([q, q - ar([s * 0.285, 0, 0.011])])
        S.grid("trim", inner, ref=-Z)
        # rolled wheel arches, dust shields, rub rails
        for y in (wf, wb):
            shape = (
                [(y - 0.398, 0.263), (y - 0.395, 0.345)]
                + [(y - 0.39 * cos(t), 0.35 + 0.389 * sin(t)) for t in lin(0.01, pi - 0.01, 23)]
                + [(y + 0.395, 0.345), (y + 0.398, 0.263)]
            )
            S.tube("white", [side(s, u, z, 0.006) for u, z in shape], 0.021, 7)
            S.tube("trim", [side(s, u, z - 0.012, 0.005) for u, z in shape], 0.009, 6)
            S.box("trim", [s * 0.858, y - 0.408, 0.25], [0.18, 0.022, 0.233])
            S.ellipsoid("amber", side(s, y, 0.839, 0.008), [0.015, 0.051, 0.032], 10, 6)
        for start, end in ((-flat, wb - 0.398), (wb + 0.398, wf - 0.398), (wf + 0.398, flat)):
            S.tube("white", [side(s, y, zf + 0.014, 0.009) for y in (start, end)], 0.017, 6)
            S.tube("blue", [side(s, y, zf + 0.051, 0.009) for y in (start, end)], 0.013, 5)

        # sweeping routes of the livery. Split near wheel arcs for open silhouette.
        def stroke(material, x0, x1, fn, off):
            runs = []
            cur = []
            for y in lin(x0, x1, 66):
                z1, z2 = fn(y)
                z1 = max(z1, low(y) + 0.012)
                if z2 < z1 + 0.001:
                    if len(cur) > 1:
                        runs.append(cur)
                    cur = []
                    continue
                cur.append([side(s, y, mix(z1, z2, t), off) for t in (0, 0.4, 1)])
            if len(cur) > 1:
                runs.append(cur)
            for run in runs:
                S.grid(material, run, ref=s * X)

        stroke(
            "white",
            -flat,
            flat,
            lambda y: (0.268, 0.424 + 0.195 * sin(y * 0.91) - 0.103 * cos(y * 1.4)),
            0.004,
        )
        stroke(
            "white",
            -flat,
            flat,
            lambda y: (0.605 - 0.181 * cos((y + 0.75) * 0.89), 0.682 - 0.136 * cos((y + 0.78) * 0.89)),
            0.006,
        )
        stroke(
            "blue",
            -flat,
            flat,
            lambda y: (0.515 - 0.179 * cos((y + 0.75) * 0.89), 0.542 - 0.157 * cos((y + 0.78) * 0.89)),
            0.0075,
        )
        stroke(
            "white",
            -flat,
            flat,
            lambda y: (0.381 - 0.132 * cos((y + 0.85) * 1.06), 0.421 - 0.131 * cos((y + 0.86) * 1.06)),
            0.008,
        )
        for l, r in (
            ((wb + 0.442, 0.114), (1.151, wf - 0.442)) if s == 1 else ((wb + 0.442, wf - 0.442),)
        ):
            S.tube("steel", [side(s, y, 0.693, 0.019) for y in (l, r)], 0.018, 7)
        for y in (-2.438, 2.42):
            S.ellipsoid("amber", side(s, y, 0.486, 0.012), [0.018, 0.048, 0.026], 10, 5)
        # simplified campus service markings on both sides (custom line set)
        if s == -1:
            text(S, "white", "争先号", side(s, 0.685, 0.981, 0.012), s * Y, Z, 0.167, 0.782, 0.082)
            text(S, "white", "NUIST", side(s, 0.693, 0.834, 0.012), s * Y, Z, 0.051, 0.67, 0.091)
        else:
            text(S, "white", "争先号", side(s, 1.768, 1.028, 0.012), s * Y, Z, 0.15, 0.712, 0.096)
        text(S, "white", "校园公交", side(s, -0.607, 0.976, 0.012), s * Y, Z, 0.113, 0.739, 0.099)
        text(S, "white", "CAMPUS BUS", side(s, -0.604, 0.858, 0.012), s * Y, Z, 0.045, 0.703, 0.086)
        if s == -1:
            text(S, "white", "02", side(s, -2.316, 0.936, 0.013), s * Y, Z, 0.137, 0.192)
        # window band, rub strips and A pillar
        for z, mat, r in ((1.208, "white", 0.016), (1.23, "seam", 0.015), (2.388, "trim", 0.013)):
            S.tube(mat, [side(s, y, z, 0.014) for y in (-2.475, 2.454)], r, 6)
        for y0, y1 in zip(
            (-2.53, -1.685, -0.753, 0.17, 1.101, 1.923), (-1.685, -0.753, 0.17, 1.101, 1.923, 2.43)
        ):
            if s == 1 and abs(y0 - 0.17) < 0.01:
                continue
            vals = [1.254, 1.284, 1.34, 1.57, 1.85, 2.08, 2.254, 2.31, 2.343]
            rows = []
            for z in vals:
                inset = 0.021 + max(0, 0.053 - min(z - 1.254, 2.343 - z)) * 0.72
                rows.append([side(s, y0 + inset, z, 0.009), side(s, y1 - inset, z, 0.009)])
            S.grid("glass", rows, ref=X * s)
            S.tube("trim", [side(s, y0, z, 0.017) for z in vals], 0.012, 5)
            S.tube("gun", [side(s, y, z := 2.023, 0.018) for y in (y0 + 0.021, y1 - 0.021)], 0.015, 5)
            S.tube("seam", [side(s, (y0 + y1) / 2, z, 0.019) for z in (2.024, 2.34)], 0.013, 5)
        # roof edge cowl and rear corner service vent
        S.tube("white", [side(s, y, 2.384, 0.009) for y in (-2.447, 2.447)], 0.019, 5)
        for y in (-1.92, 0.01, 1.883):
            S.ellipsoid("amber", side(s, y, 2.412, 0.017), [0.016, 0.048, 0.016], 10, 5)
        if s == 1:
            # double glazed folding door and lit stepwell
            door_y = 0.636
            S.grid(
                "seam",
                [
                    [side(s, y, z, 0.022) for y in (0.137, 1.133)]
                    for z in (0.255, 0.477, 0.97, 1.284, 1.652, 2.061, 2.359)
                ],
                ref=X * s,
            )
            for y0 in (0.174, 0.651):
                for z0, z1, mat in ((0.411, 0.969, "glasslight"), (1.045, 2.311, "glass")):
                    yy = [y0, y0 + 0.422]
                    S.grid(mat, [[side(s, y, z, 0.028) for y in yy] for z in lin(z0, z1, 5)], ref=X * s)
                S.tube(
                    "gun", [side(s, y0 + 0.450, z, 0.034) for z in (0.288, 0.944, 1.4, 2.3)], 0.008, 5
                )
                S.tube(
                    "warm", [side(s, y, z := 1.003, 0.032) for y in (y0 + 0.024, y0 + 0.393)], 0.01, 6
                )
                S.tube(
                    "silver",
                    [side(s, y, z := 0.338, 0.034) for y in (y0 + 0.024, y0 + 0.393)],
                    0.019,
                    5,
                )
            S.box("gun", [0.971, door_y, 0.261], [0.128, 1.01, 0.06], 0.027, 2, bevel=0.007)
            S.box("warm", [1.037, door_y, 0.279], [0.014, 0.921, 0.01])
        else:
            for y in (2.412, 1.222):
                S.tube("blue", [side(s, y, z, 0.009) for z in (0.382, 0.476, 0.84, 1.2)], 0.006, 5)
            S.box("trim", [-0.984, 1.308, 1.089], [0.02, 0.152, 0.039], 0.006, 1)
    S.box("trim", [0, 0, 0.255], [1.415, 5.514, 0.095], 0.154, k=3)
    S.box("black", [0, 0, 0.525], [1.392, 5.415, 0.491], 0.15, k=3)
    for y in (wf, wb):
        S.cylinder("gun", [-0.789, y, wr], [0.789, y, wr], 0.062, 10)
        S.box("trim", [0, y, 0.216], [1.434, 0.379, 0.081], 0.075, 2, 0.027)
    for side_sign in (-1, 1):
        S.box("gun", [side_sign * 0.607, 0, 0.199], [0.088, 4.37, 0.045], 0.024, 2, 0.01)


def grille():
    for s in (-1, 1):
        # dip underneath windshield
        f = []
        for x in lin(0, 0.931, 23):
            z = 0.982 + 0.045 * (x / 0.86) ** 2 + 0.09 * (x / 0.946) ** 13
            f.append([face(s * x, 1, h, 0.006) for h in lin(z, 1.206, 4)])
        S.grid("seam", f, ref=Y)
        frontpos = [1.226, 1.269, 1.33, 1.576, 1.859, 2.112, 2.288, 2.329, 2.365]
        xv = [0, 0.174, 0.442, 0.649, 0.717, 0.768, 0.825, 0.854, 0.878, 0.898, 0.911, 0.925]
        S.grid(
            "glass",
            [
                [face(s * x * (1 - 0.034 * smooth((z - 1.20) / 1.2)), 1, z, 0.009) for x in xv]
                for z in frontpos
            ],
            ref=Y,
        )
        # windshield wipers at the lower cowl
        pp = [face(s * x, 1, 1.211 + 0.023 * x, 0.048) for x in lin(0.055, 0.753, 9)]
        S.tube("trim", pp, 0.016, 6)
        S.tube("gun", [face(s * 0.745, 1, 1.153, 0.036), face(s * 0.478, 1, 1.206, 0.052)], 0.012, 5)
        # triangular upper headlight housing and square lower fog lamp
        for zc, housing in ((0.743, True), (0.406, False)):
            cols = (
                [
                    (0.587, -0.032, 0.023),
                    (0.615, -0.093, 0.073),
                    (0.688, -0.129, 0.11),
                    (0.791, -0.124, 0.16),
                    (0.849, -0.083, 0.165),
                    (0.879, 0.039, 0.139),
                ]
                if housing
                else [
                    (0.621, -0.059, 0.036),
                    (0.646, -0.088, 0.064),
                    (0.766, -0.099, 0.098),
                    (0.824, -0.087, 0.092),
                    (0.858, -0.049, 0.062),
                ]
            )
            S.grid(
                "seam",
                [[face(s * x, 1, zc + z, 0.015) for z in lin(lo, hi, 3)] for x, lo, hi in cols],
                ref=Y,
            )
            lens = face(s * (0.754 if housing else 0.732), 1, zc, 0.032)
            r = 0.09 if housing else 0.068
            S.cylinder("gun", lens - 0.02 * Y, lens + 0.021 * Y, r, 18)
            S.cylinder("silver", lens + 0.021 * Y, lens + 0.035 * Y, r * 0.83, 18)
            S.cylinder("glasslight", lens + 0.035 * Y, lens + 0.041 * Y, r * 0.651, 18)
            S.lathe(
                "headlight",
                lens,
                Y,
                [(0.049, r * 0.744), (0.049, r * 0.592), (0.046, r * 0.57)],
                18,
                False,
            )
            S.ellipsoid("headlight", lens + 0.038 * Y, [r * 0.43, r * 0.14, r * 0.43], 14, 6)
        S.tube(
            "trim",
            [face(s * 0.728, 1, 1.201, 0.072), [s * 1.202, 2.814, 1.24], [s * 1.21, 2.8, 1.477]],
            0.026,
            7,
        )
        S.box("trim", [s * 1.24, 2.79, 1.507], [0.161, 0.103, 0.351], 0.042, k=3, bevel=0.031)
        S.box("steel", [s * 1.24, 2.737, 1.51], [0.124, 0.013, 0.294], 0.005, 1)
        S.ellipsoid("amber", [s * 1.242, 2.84, 1.404], [0.047, 0.01, 0.014], 8, 4)
    S.box("seam", [0, 2.873, 0.697], [0.246, 0.052, 0.109], 0.021, 3, bevel=0.02)
    S.box("gun", [0, 2.902, 0.707], [0.18, 0.014, 0.023])
    text(S, "blue", "南京信息工程大学", face(0, 1, 0.886, 0.011), -X, Z, 0.061, 0.703, 0.118)

    # emissive route number and destination, plus removable welcome placard
    def board(mat, x1, x2, z1, z2, t):
        S.grid(mat, [[face(x, 1, z, t) for x in lin(x1, x2, 13)] for z in lin(z1, z2, 4)], ref=Y)

    board("black", -0.582, 0.58, 2.114, 2.329, 0.022)
    text(S, "cyan", "争先号", face(0, 1, 2.22, 0.033), -X, Z + ar([0, -0.1, 0]), 0.126, 0.59, 0.085)
    p = face(0.714, 1, 2.197, 0.061)
    S.cylinder("white", p - Y * 0.011, p, 0.103, 20)
    S.cylinder("green", p, p + Y * 0.005, 0.087, 20)
    text(S, "white", "2", p + 0.008 * Y, -X, Z, 0.119, 0.075, 0.113)
    board("blue", -0.71, -0.149, 1.318, 1.61, 0.026)
    text(S, "white", "新生专车", face(-0.427, 1, 1.445, 0.076), -X, Z - Y * 0.086, 0.087, 0.445, 0.113)
    text(S, "white", "NUIST", face(-0.427, 1, 1.556, 0.076), -X, Z - Y * 0.086, 0.027, 0.149, 0.116)
    S.tube("silver", [face(x, 1, 0.307, 0.023) for x in lin(-0.561, 0.558, 19)], 0.011, 5)
    for e in (1, -1):
        p = face(0.0, e, 0.423, 0.021)
        S.box("seam", p, [0.499, 0.026, 0.171], 0.009, k=2, bevel=0.004)
        S.box("plate", p + Y * e * 0.017, [0.477, 0.01, 0.152])
        text(S, "green", "校园公交·02", p + Y * e * 0.027, -e * X, Z, 0.073, 0.416, 0.119)


def tail():
    S.grid(
        "glass",
        [[face(x, -1, z, 0.007) for x in lin(-0.804, 0.804, 19)] for z in lin(1.258, 2.335, 10)],
        ref=-Y,
    )
    for s in (-1, 1):
        S.tube("brake", [face(s * x, -1, 2.323, 0.033) for x in lin(0.0, 0.354, 7)], 0.018, 7)
        S.tube("trim", [face(s * 0.675, -1, h, 0.017) for h in lin(0.326, 1.128, 8)], 0.0065, 5)
        for z, mat in ((0.963, "brake"), (0.806, "amber"), (0.654, "silver"), (0.477, "brake")):
            p = face(s * 0.769, -1, z, 0.024)
            S.cylinder("trim", p + Y * 0.026, p - Y * 0.004, 0.086, 16)
            S.cylinder(mat, p - Y * 0.004, p - Y * 0.012, 0.065, 16)
        S.tube("brake", [face(s * x, -1, 0.315, 0.023) for x in lin(0.413, 0.684, 6)], 0.011, 6)
        S.tube("white", [face(s * x, -1, 0.621, 0.022) for x in lin(0, 0.665, 9)], 0.023, 5)
    for i in range(4):
        p = face(0, -1, 0.687 + 0.035 * i, 0.02)
        S.box("contour", p, [0.874, 0.016, 0.018])
    text(S, "white", "南京信息工程大学", face(0, -1, 1.056, 0.028), X, Z, 0.088, 1.016, 0.095)
    text(S, "white", "CAMPUS BUS", face(0, -1, 0.914, 0.026), X, Z, 0.047, 0.697, 0.096)
    S.tube(
        "trim",
        [face(x, -1, z, 0.054) for x, z in ((-0.582, 1.284), (-0.222, 1.314), (0.464, 1.337))],
        0.014,
        6,
    )
    p = face(0, -1, 2.126, 0.036)
    text(S, "cyan", "争先号·02", p, X, Z + Y * 0.044, 0.118, 0.982, 0.102)


def top():
    S.box("white", [0, 0, 2.423], [1.913, 5.323, 0.182], r=0.17, k=4, bevel=0.083)
    for e in (-1, 1):
        # Front and rear sky-blue rounded visor
        pm = []
        for z, fac in [(2.35, 1.0), (2.418, 0.992), (2.483, 0.947), (2.517, 0.908)]:
            ring = []
            for t in lin(-1, 1, 39):
                x = t * (a - shrink(z)) * fac
                ring.append(
                    face(x, e, z + 0.025 * (1.0 - t * t), 0.016 - 0.055 * smooth((z - 2.429) / 0.10))
                )
            pm.append(ring)
        S.grid("coat", pm, ref=e * Y)
        S.grid("coat", [pm[-1], [p - e * Y * 0.285 - Z * 0.064 for p in pm[-1]]], ref=Z)
        for k in (0, -1):
            S.grid(
                "white",
                [[p[k], p[k] - e * Y * 0.289 - 0.034 * Z] for p in pm],
                ref=(-1 if k == 0 else 1) * X,
            )
    for v in (1.777, -0.801):
        S.box("white", [0, v, 2.561], [0.98, 1.12, 0.254], 0.172, 3, 0.106)
        S.cylinder("gun", [0, v, 2.681], [0, v, 2.713], 0.365, 26)
        S.cylinder("trim", [0, v, 2.713], [0, v, 2.724], 0.327, 26)
        for j in range(8):
            k = TAU * j / 8
            u = ar([cos(k), sin(k), 0])
            S.cylinder("gun", ar([0, v, 2.726]) + 0.096 * u, ar([0, v, 2.726]) + 0.314 * u, 0.012, 5)
        S.cylinder("white", [0, v, 2.725], [0, v, 2.742], 0.124, 16)
    for y in (-2.037, 0.564):
        S.box("gun", [0, y, 2.514], [0.644, 0.463, 0.033], 0.044, k=2)
        S.box("white", [0, y, 2.533], [0.601, 0.423, 0.033], 0.044, k=2)
    for s in (-1, 1):
        S.tube("silver", [[s * 0.79, y, 2.512] for y in (-2.395, 2.392)], 0.014, 6)


if __name__ == "__main__":
    sides()
    for e in (1, -1):
        shield(zf, za, e, "white" if e == 1 else "coat")
        shield(za, 2.385, e, "seam")
    flanks(za, 2.39, "seam")
    grille()
    tail()
    top()
    car_wheels(S, front=wf, rear=wb, track=0.843, r=wr, width=0.213, kind="bus")
    S.out()
