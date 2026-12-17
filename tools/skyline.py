"""Finish the station and the three campus landmarks at terrain export.

All dimensions are metres in each original model's local frame. The source
JSON, collision records, boards and light emitters stay independent. Reuse
the existing material sections and their vertex colours throughout.
"""

from math import cos, sin, radians, tau
from random import Random

import numpy as np

from geometry import rgb, tint
from street_detail import Face, centres


def _coordinates(g, xyz):
    x, h, z = xyz.T
    x, z = x - g.x, z - g.z
    return x * g.c - z * g.s, x * g.s + z * g.c, h


def _read(batch):
    # Use scoped views. Release them before extending any array in the batch.
    p = np.frombuffer(batch.p, np.float32).reshape(-1, 3)
    n = np.frombuffer(batch.n, np.float32).reshape(-1, 3)
    c = np.frombuffer(batch.c, np.uint8).reshape(-1, 4)
    return p, n, c


def _rgb(c):
    return c[:, 0].astype(int) * 65536 + c[:, 1].astype(int) * 256 + c[:, 2]


def _split_shell(batch, centre):
    """Round the existing shell and its gaskets, preserving all 122 panels.

    Every original edge gets one shared midpoint. The shell and gasket carry
    distinct vertices along their boundary, but share positions there. Round
    both with the same formula so no cracks or T-junctions open in the dome.
    """
    p, n, c = _read(batch)
    idx = np.frombuffer(batch.i, np.uint32).reshape(-1, 3)
    code = _rgb(c)
    within = np.linalg.norm(p - centre, axis=1)
    surface = (
        (within > 5.86) & (within < 5.94) & np.isin(code, [0xFAFBF8, 0xEDF0EB, 0x555E62, 0x333B41])
    )
    faces = surface[idx].all(axis=1)
    if not faces.any():
        return
    tri = idx[faces]
    # Vertices in the surface are never shared with other structures.
    if surface[idx[~faces]].any():
        raise ValueError("Weather dome lost its separate panels")
    edges = np.stack((tri, np.roll(tri, -1, axis=1)), axis=-1).reshape(-1, 2)
    unique, inverse = np.unique(np.sort(edges, axis=1), axis=0, return_inverse=True)
    new = inverse.reshape(-1, 3).astype(np.uint32) + np.uint32(len(p))
    a, b, d = tri.T
    u, v, w = new.T
    idx[faces] = np.column_stack((a, u, w))
    extra = np.vstack([np.column_stack(f) for f in ((u, b, v), (w, v, d), (u, v, w))])

    ids = np.where(surface)[0]
    link = np.zeros(len(p), dtype=np.int32)
    link[ids] = np.arange(len(ids))
    original = (p[ids] - centre) / within[ids, None]
    # A 14 mm recessed weather seal. Its darker equatorial band and the
    # original staggered bolt pattern remain legible against the ivory skin.
    radius = np.where(abs(within[ids] - 5.91) < 0.002, 5.899, 5.913)
    direction = np.vstack((original, original[link[unique]].mean(axis=1)))
    direction /= np.linalg.norm(direction, axis=1, keepdims=True)
    radius = np.r_[radius, radius[link[unique]].mean(axis=1)]
    q = centre + radius[:, None] * direction
    kind = code[np.r_[ids, unique[:, 0]]]
    y = direction[:, 1]
    age = np.clip(0.76 - 1.5 * y, 0, 1)
    # Dark lower reflection, mild dust at the protected seam lip and a
    # deliberately small warm variation between neighbouring panels.
    panel = np.where((kind == 0xEDF0EB)[:, None], [242, 241, 233], [249, 249, 243])
    colour = panel - np.clip(-y - 0.019, 0, 1)[:, None] * [46.0, 47.0, 50.0]
    dark = np.where((kind == 0x333B41)[:, None], [57, 53, 48], [105, 104, 100])
    rubber = (kind == 0x555E62) | (kind == 0x333B41)
    colour[rubber] = (dark - age[:, None] * [14.0, 19.0, 22.0])[rubber]

    j = len(ids)
    p[ids], n[ids] = q[:j], direction[:j]
    c[ids, :3] = np.rint(colour[:j])
    rgba = np.ones((len(unique), 4), dtype=np.uint8) * 255
    rgba[:, :3] = np.rint(colour[j:])
    del p, n, c, idx
    batch.p.frombytes(q[j:].astype(np.float32).tobytes())
    batch.n.frombytes(direction[j:].astype(np.float32).tobytes())
    batch.u.frombytes(bytes(8 * len(unique)))
    batch.c.extend(rgba.tobytes())
    batch.i.frombytes(extra.astype(np.uint32).tobytes())


def radome(g):
    centre = np.array(g.p(0, -0.68, 69.15))
    _split_shell(g.mesh("solid"), centre)
    # Keep the little clips clear of the smoother skin.
    p, n, c = _read(g.mesh("metal"))
    r = np.linalg.norm(p - centre, axis=1)
    clip = (_rgb(c) == 0x454E51) & (r > 5.9) & (r < 5.94)
    normal = (p[clip] - centre) / r[clip, None]
    p[clip] = centre + normal * 5.924
    n[clip] = normal


def _glass(g, palette, contains):
    """Grade existing recesses and keep their mullions, blinds and lit panes."""
    p, n, c = _read(g.mesh("window"))
    x, d, h = _coordinates(g, p.astype("f8"))
    code = _rgb(c)
    visible = contains(x, d, h)
    # Each existing glass vertex gets a subtle spatially continuous daylight
    # reflection. This also works on the curved north wall and fanlights.
    ripple = 6 * np.cos(0.52 * x + 0.158 * h) + 4 * np.sin(1.81 * x - 0.47 * h)
    brightness = np.clip(0.84 + 0.019 * (h - 5), 0.81, 1.16)
    for old, new in palette.items():
        ok = (code == old) & visible
        base = np.array(rgb(new)[:3])
        colour = brightness[ok, None] * base + ripple[ok, None]
        c[ok, :3] = np.clip(np.rint(colour), 0, 255)


def _surface(g, palette, contains):
    p, n, c = _read(g.mesh("solid"))
    x, d, h = _coordinates(g, p.astype("f8"))
    code = _rgb(c)
    visible = contains(x, d, h)
    for old, new in palette.items():
        c[(code == old) & visible, :3] = rgb(new)[:3]


def _runoff(g, rng, x, d, top, width, height, base, stain, count):
    """Subtle runoff with a dark centre fading to the undisturbed render."""
    pitch = width / count
    for i in range(count):
        half = min(0.062, pitch * rng.uniform(0.08, 0.22))
        u = x + (i + rng.uniform(0.26, 0.74)) * pitch - width / 2
        y = top - height * rng.uniform(0.25, 1)
        warm = tint(stain, rng.uniform(0.98, 1.04))
        for a, b, ca, cb in ((u - half, u, base, warm), (u, u + half, warm, base)):
            g.quad((a, d, y), (b, d, y), (b, d, top), (a, d, top), base, shade=(base, base, cb, ca))


def _weather_fins(g, x, index, side):
    # Each office bay is split into two narrower paired lights. The small
    # relief on the west jamb must step around the open transoms from the
    # street pass. Retain their original swing, text and sill geometry.
    start = 8.57
    for i in range(2, 10):
        if i % 2 or (index * 3 + i * 5 + side) % 7 != 3:
            continue
        lo = 4.47 + 3.73 * (i - 1) + 0.92 + 2.05 * 0.72 + 0.057
        if lo > start:
            g.box(x, 0.142, start, 0.229, 0.256, lo - start, 0xD6D4CB)
        g.box(x + 0.039, 0.142, lo, 0.145, 0.256, 0.516, 0xD6D4CB)
        start = lo + 0.516
    g.box(x, 0.142, start, 0.229, 0.256, 40.957 - start, 0xD6D4CB)
    for i in range(2, 11):
        sill = 4.47 + 3.73 * (i - 1) + 0.92
        g.panel(x, 0.274, sill - 0.087, 0.221, 0.022, 0xB1AEA6)
        for k in (-1, 1):
            # The opening sill sits on the old frame, not the window glass.
            g.panel(x + k * 0.824, 0.125, sill - 0.056, 1.338, 0.055, 0xE0DDD2, upper=0xB2ABA0)
    # A deep, three-blade louvre with dark returns below each top-floor bay.
    g.panel(x, 0.399, 40.974, 3.341, 1.421, 0x4B4943, upper=0x333537)
    for j in range(3):
        h = 41.12 + j * 0.413
        r = 1.666
        g.quad(
            (-r + x, 0.581, h),
            (r + x, 0.581, h),
            (r + x, 0.407, h + 0.102),
            (-r + x, 0.407, h + 0.102),
            0xD9D6CD,
            shade=(0xE0DCD3, 0xE0DCD3, 0xACA89F, 0xACA89F),
        )
        g.panel(x, 0.581, h - 0.085, r * 2, 0.085, 0xBEBAB0, upper=0xDAD8D0)
        g.quad(
            (x - r, 0.405, h + 0.013),
            (x + r, 0.405, h + 0.013),
            (x + r, 0.581, h - 0.085),
            (x - r, 0.581, h - 0.085),
            0x7A756C,
        )


def weather(g):
    radome(g)
    _glass(
        g,
        {0x648394: 0x455158, 0x80A8BA: 0x718083, 0x789BAE: 0x606D72, 0x9EB3BB: 0x8F999A},
        lambda x, d, h: (abs(x) < 6) & (abs(d) < 7) & (h > 62.33) & (h < 64.54),
    )
    _glass(
        g,
        {0x386375: 0x465056, 0x1E3C4D: 0x313C42, 0x648697: 0x6A7378, 0x90A3AF: 0x939B9A},
        lambda x, d, h: (abs(x) < 29.43) & (abs(d) > 12.6) & (h > 8.1) & (h < 46.16),
    )
    # Long pearl-coloured fins between the runs of four narrow lights.
    # The projecting top louvre and the dark spine remain unobstructed.
    rng = Random(719)
    f = g.at(0, 14.774)
    for side in (-1, 1):
        for j in range(6):
            x = side * (3.78 + j * 3.86)
            edge = 0.337
            for k in range(2, 11):
                h = 4.47 + 3.73 * (k - 1)
                f.panel(x, edge, h + 0.33, 0.434, 0.019, 0xB8BAB2)
            _runoff(f, rng, x, edge, 40.91, 0.39, 0.97, 0xDDDEDA, 0xA6A298, 4)
            u = side * (5.69 + j * 3.86)
            _weather_fins(f, u, j, side)
            f.box(x, 0.304, 40.937, 0.533, 0.423, 1.491, 0xD2D0C9)
            f.panel(x, 0.52, 41.0, 0.433, 1.416, 0xDDDEDA)
            _runoff(f, rng, u, 0.008, 45.38, 2.98, 0.78, 0xD2D0C9, 0x77746A, 9)
            # Distinct darker concrete lintel and narrow linking drip edge.
            f.panel(u, 0.009, 45.26, 3.096, 0.134, 0xB3B1AA, upper=0x85877E)
        f.box(side * 26.87, 0.3, 40.949, 0.548, 0.456, 1.471, 0xD2D0C9)
        top = side * 15.33
        for i in centres(10, 2.264):
            f.panel(top + i, 0.395, 45.424, 0.012, 0.839, 0xADADA7)
            _runoff(f, rng, top + i, 0.392, 46.255, 1.85, 0.602, 0xD2D0C9, 0x918C80, 4)
    # The north-facing curved spandrels have dressed stone joints. Follow
    # each actual chord, not a cylinder that would cut through the windows.
    north = g.at(0, -12.606, tau / 2)
    ring = [(x, 0.621 + 2.571 * (1 - (x / 8.43) ** 2)) for x in centres(15, 16.86 / 14)]
    for (x, d), (u, e) in zip(ring, ring[1:]):
        for k in range(3, 12):
            h = 4.47 + 3.73 * (k - 1)
            mid = (x + u) * 0.5
            depth = (d + e) * 0.5 + 0.011
            north.panel(mid, depth, h - 0.219, 0.016, 0.863, 0xBAB6AB)


def _marble(g, columns):
    # Reuse the flutes, joint cylinders and the seven soffit lights. Shade the
    # existing stone by angle and height instead of adding decals over grooves.
    p, n, c = _read(g.mesh("solid"))
    x, d, h = _coordinates(g, p.astype("f8"))
    code = _rgb(c)
    around = (abs(x) < 15.0) & (abs(d - 21.23) < 1.14) & (h >= 1.432) & (h < 15.816)
    idx = np.where(around)[0]
    x, d, h = x[idx], d[idx] - 21.23, h[idx]
    x -= np.array(columns)[np.argmin(abs(x[:, None] - np.array(columns)[None, :]), axis=1)]
    r = np.hypot(x, d)
    codes = code[idx]
    joints = (codes == 0xAEAEAD) & (abs(r - 0.845) < 0.0006) & (h < 14.83)
    c[idx[joints], :3] = [125, 124, 121]
    stone = np.isin(codes, [0xD7D7D5, 0xBFBFBF, 0xB7B6B6, 0xE1E0DF, 0xE6E4DF, 0xAEAEAD]) & ~joints
    # Mild differences in cut and polishing, warmer reflected light on
    # the lower shaft, soft contact shadow at the underside of the cornice.
    tone = np.cos(np.arctan2(x, d) * 13) * 0.024 + np.sin(x * 8 + d * 5) * 0.017
    tone += 0.967 - 0.174 * np.clip((h - 11.45) / 4, 0, 1)
    channel = c[idx[stone], :3] * tone[stone, None]
    c[idx[stone], :3] = np.clip(np.rint(channel), 0, 255)


def _cap_shadow(g, x):
    for i in range(24):
        a = tau * i / 24
        b = tau * (i + 1) / 24

        def p(t, r):
            return x + r * cos(t), 21.23 + r * sin(t), 15.809

        # Below the soffit, above its narrow grooves and downlights.
        g.quad(
            p(a, 1.119),
            p(a, 1.441),
            p(b, 1.441),
            p(b, 1.119),
            0x8F8B87,
            shade=(0x8F8B87, 0xD7D7D5, 0xD7D7D5, 0x8F8B87),
        )


def _arch(g, x, step):
    z = 0.831 + 4.054 * 6 - 0.132
    radius = step * 0.573 * 0.5
    top = z + 2.911 - radius
    for k in range(1, 12):
        t = k * tau / 24

        def edge(a, r, d):
            return x + r * cos(a), d, top + r * sin(a)

        # The joint sits on the bevel of each original voussoir.
        g.quad(
            edge(t + 0.007, radius + 0.108, 0.422),
            edge(t - 0.007, radius + 0.108, 0.422),
            edge(t - 0.007, radius + 0.234, 0.448),
            edge(t + 0.007, radius + 0.234, 0.448),
            0x8B8883,
        )
        g.quad(
            edge(t + 0.007, radius + 0.003, 0.423),
            edge(t - 0.007, radius + 0.003, 0.423),
            edge(t - 0.007, radius + 0.106, 0.423),
            edge(t + 0.007, radius + 0.106, 0.423),
            0x716E6A,
        )
    for k in range(12):
        a = k * tau / 24
        b = (k + 1) * tau / 24

        def lip(t, r, d):
            return x + r * cos(t), d, top + r * sin(t)

        g.quad(
            lip(a, radius - 0.018, 0.081),
            lip(b, radius - 0.018, 0.081),
            lip(b, radius - 0.016, 0.387),
            lip(a, radius - 0.016, 0.387),
            0x514F4C,
            shade=(0x464747, 0x464747, 0x8C8A85, 0x8C8A85),
        )
    for sign in (-1, 1):
        g.panel(x + sign * (radius - 0.042), 0.083, z, 0.046, top - z - 0.021, 0x6A6864, "metal")
        for y in (z + 0.57, z + 1.39):
            g.panel(x + sign * (radius + 0.097), 0.429, y, 0.176, 0.016, 0x93908D)


def library(g):
    columns = (-12.25, -8.16, -4.08, 4.08, 8.16, 12.25)
    _marble(g, columns)
    _glass(
        g,
        {0x405369: 0x72808C, 0x293A4D: 0x3D4E5C, 0x647483: 0x8C989F},
        lambda x, d, h: (abs(x) < 15.35) & (d > 17.66) & (d < 23.0) & (h >= 5) & (h < 28.12),
    )
    for x in columns:
        _cap_shadow(g, x)
    # Deep transom recesses behind the six freestanding columns.
    back = g.at(0, 17.62)
    for k in range(3):
        z = 5.064 + 3.874 * k
        for j, x in enumerate(centres(16, 1.895)):
            back.panel(x, 0.064, z + 2.778, 1.842, 0.255, 0x4B5158, "window", 0x2D3336)
            back.panel(x, 0.074, z + 0.017, 1.818, 0.032, 0x929899, "metal")
            back.panel(x - 0.868, 0.07, z + 0.088, 0.033, 1.828, 0xB2B5B1, "metal")
            if (j + 5 * k) % 9 in (2, 5, 6):
                back.panel(x + 0.568, 0.062, z + 0.061, 0.609, 1.825, 0x53606C, "window", 0x889298)
        back.panel(0, 0.391, z + 3.066, 30.417, 0.034, 0xA09F9D)
        back.panel(0, 0.392, z + 3.692, 30.421, 0.044, 0xE3E2DB)
    step = (31.54 - 0.85) / 8
    top = g.at(0, 22.825)
    for x in centres(8, step):
        _arch(top, x, step)
        for k in range(2):
            z = 17.047 + 4.054 * k
            # Dressed stone returns at the jambs, a darker inner jamb and
            # pronounced line of shade under the circular stone medallion.
            for sign in (-1, 1):
                edge = x + sign * step * 0.573 * 0.5
                top.panel(edge + 0.075 * sign, 0.352, z + 0.068, 0.133, 2.439, 0xB5B3B0, upper=0x8C8A88)
                top.panel(edge - 0.042 * sign, 0.057, z + 0.063, 0.035, 2.465, 0x474D50, "metal")
                top.panel(edge + 0.075 * sign, 0.359, z + 1.522, 0.136, 0.018, 0x787571)
                top.panel(x + sign * 0.843, 0.063, z + 0.037, 0.017, 1.79, 0xACAFAB, "metal")
            top.panel(x, 0.364, z + 2.563, step - 0.303, 0.042, 0x807F7C, upper=0xABAAA7)
            top.panel(x, 0.364, z + 3.709, step - 0.303, 0.064, 0xCFCDC7, upper=0xE3E1DA)
            top.panel(x, 0.1, z + 1.865, 2.144, 0.027, 0xB2B2AA, "metal")


def _curtain(g, x, d, h, w, height, hue, folds, seed):
    """A drawn curtain behind a dark mullion. Small relief suggests folds."""
    rng = Random(seed)
    edge = x - w / 2
    for j in range(folds):
        end = x + w / 2 if j + 1 == folds else edge + w / folds * rng.uniform(0.87, 1.06)
        mid = edge + (end - edge) * rng.uniform(0.36, 0.59)
        drop = height - rng.uniform(0.003, 0.023)
        bright, dark = tint(hue, rng.uniform(0.97, 1.11)), tint(hue, rng.uniform(0.74, 0.93))
        for u, e, v, f, col0, col1 in (
            (edge, d, mid, d + 0.007, dark, bright),
            (mid, d + 0.007, end, d, bright, dark),
        ):
            g.quad(
                (u, e, h),
                (v, f, h),
                (v, f, h + drop),
                (u, e, h + drop),
                col0,
                "window",
                (tint(col0, 0.81), tint(col1, 0.78), col1, col0),
            )
        edge = end


def shangxian(g):
    front = g.at(0, 8.855)
    lobby = front.at(9.948, 0.43)
    # The warm render is slightly less saturated than the canopy. Existing
    # entry stone, brass lettering and glazing at player height stay intact.
    _surface(
        g,
        {0xDFBEA0: 0xD6BA9E, 0xD7CABB: 0xD5CABF},
        lambda x, d, h: (abs(x) < 36.1) & (d >= 8.84) & (d <= 10.88),
    )
    _glass(
        g,
        {
            0x52595D: 0x50595C,
            0x747E80: 0x80868A,
            0x4A5352: 0x4F5051,
            0x363C42: 0x3D4346,
            0x96A09D: 0xA9A8A2,
        },
        lambda x, d, h: (abs(x) < 35.0) & (d > 8.875) & (d < 10.45) & (h > 5.29) & (h < 28.64),
    )
    rng = Random(921)
    # Empty or partially drawn curtains in the three-bay glazed stair hall.
    # Leave both of the lit bays and the railing above the name unobscured.
    drawn = {
        (1, 0, 0): 0.75,
        (1, 0, 2): 0.39,
        (1, 2, 0): 0.82,
        (1, 2, 1): 0.86,
        (1, 2, 2): 0.56,
        (2, 1, 0): 0.48,
        (2, 1, 1): 0.78,
        (2, 1, 2): 0.71,
        (2, 2, 2): 0.61,
        (3, 0, 1): 0.39,
        (3, 2, 0): 0.73,
        (3, 2, 1): 0.55,
        (4, 1, 2): 0.66,
        (5, 0, 0): 0.66,
        (5, 2, 2): 0.81,
        (6, 0, 1): 0.86,
        (6, 0, 2): 0.72,
        (6, 1, 0): 0.41,
    }
    for k in range(7):
        h = 5.376 + 3.479 * k
        for j, x in enumerate(centres(3, 3.197)):
            for i, dx in enumerate((-0.978, 0, 0.978)):
                u = x + dx
                width = drawn.get((k, j, i))
                if width:
                    tint0 = (0xBCBBB4, 0xCDCBC7, 0xB7B5AC)[(j + 2 * k) % 3]
                    _curtain(
                        lobby,
                        u + (0.857 - width) * 0.5 * (1 if i else -1),
                        1.158,
                        h + 0.15,
                        width,
                        1.954,
                        tint0,
                        round(width / 0.093),
                        19 * j + 37 * k + 17 * i,
                    )
                lobby.panel(u, 1.167, h + 2.052, 0.874, 0.094, 0x636258, "window", 0x363630)
                lobby.panel(u - 0.411, 1.17, h + 0.138, 0.022, 1.906, 0x9D9F9B, "metal")
            lobby.panel(x, 1.192, h + 1.036, 2.866, 0.012, 0xDEDECB, "metal")
            lobby.panel(x, 1.173, h + 0.138, 2.885, 0.04, 0x858780, "metal")
        if k < 6:
            _runoff(lobby, rng, 0, 1.089, h + 3.083, 9.3, 0.547, 0xD6BA9E, 0xB69A80, 19)
    for i in range(21):
        if 12 <= i <= 14:
            continue
        u = (i - 10) * 3.316
        for j in range(1, 8):
            h = 5.348 + 3.536 * (j - 1)
            # On the wall below a sill, clear of all projecting louvres and
            # the transom of the floor below.
            _runoff(front, rng, u, 0.004, h - 0.122, 2.773, 0.827, 0xD6BA9E, 0xB29A83, 4)
            if (i * 7 + j * 3) % 13 in (0, 4):
                _curtain(
                    front,
                    u - 0.287,
                    0.061,
                    h + 0.111,
                    0.493,
                    0.982,
                    0xC4C0B6 if (i + j) % 3 else 0xA6A49C,
                    5,
                    i * 31 + j,
                )
    # Dirt concentrates just below the outer canopy return and fades before
    # the eight stone panels added in street_detail.
    _runoff(lobby, rng, 0, 3.401, 5.312, 10.82, 0.137, 0xD2B295, 0x9B775C, 53)
    _runoff(lobby, rng, 0, 3.535, 5.59, 11.09, 0.138, 0xDFBEA0, 0xB1937A, 53)


def bake(pack):
    weather(Face(pack, -1537.68, 210.79, radians(7.956)))
    library(Face(pack, -2386.63, 381.03, radians(6.953)))
    shangxian(Face(pack, -1914.84, 261.076, radians(9.87)))


def station(frame, span, count, nameplate):
    """Outer aluminium skin of the NUIST station only, in its existing frame.

    The local datum is the silver wall of the platform. Leave the continuous
    hall windows, bridge opening and clear platform glazing in place. The
    metal end return begins one module in, above the blue overhanging sill.
    """
    g = Face(frame.m, frame.x, frame.z, -frame.yaw)
    step = span / count
    rng = Random(318)
    for j, x in enumerate(centres(count, step)):
        edge = min(j, count - 1 - j)
        # Faint discolouration at the folded aluminium sill. Restrict texture
        # to the end panels so the long band still reads as a single element.
        neutral = (0xD6DBE1, 0xD1D6DF, 0xD4D9DF, 0xD3D9E3)[j % 4]
        g.panel(x, 0.095, 10.866, step - 0.022, 0.193, 0xA7A7A5, upper=neutral)
        g.panel(x, 0.095, 12.429, step - 0.022, 0.174, neutral, upper=0xAAAEB7)
        if edge >= 15:
            continue
        for y, col, hi in ((10.172, 0x616CA0, 0x535779), (12.672, 0x52577B, 0x44455F)):
            g.panel(x, 0.204, y, step - 0.023, 0.639, col, upper=hi)
            _runoff(g, rng, x, 0.209, y + 0.629, step - 0.071, 0.546, col, 0x393948, 6)
            g.panel(x + step * 0.5 - 0.018, 0.211, y, 0.015, 0.639, 0x57525A)
        if 1 <= edge < 5:
            g.panel(x, -0.034, 13.42, step - 0.028, 0.253, 0xC5C6C7, upper=neutral)
            _runoff(g, rng, x, -0.032, 16.353, step - 0.057, 0.562, neutral, 0xA8ABB0, 4)
    # Seat each inner truss post on the continuous sill below the glazing.
    for j in range(1, 12):
        x = (j / 12 - 0.5) * (span + 2.219)
        frame.rod((x, -0.158, 13.379), (x, -0.158, 14.171), 0.121, 0xC7CACB)
        g.box(x, -0.158, 13.393, 0.296, 0.283, 0.103, 0x989C9D)
    offset = span / 2 - 4.23 * step - 3.219
    for side in (-1, 1):
        # Triangulate both overhanging ends of the paired roof chords. The
        # first post is present in the original 48-bay truss, the last is not.
        end_post = side * (span + 2.219) * 0.5
        jamb = side * (span * 0.5 - 0.132)
        if side > 0:
            frame.rod((end_post, -0.158, 16.622), (end_post, 1.168, 17.254), 0.104, 0x949C9F)
            frame.rod((end_post, -0.158, 14.15), (end_post, -0.158, 17.902), 0.121, 0xC7CACB)
        frame.rod((end_post, -0.158, 14.201), (jamb, -0.158, 13.235), 0.11, 0xA7AAA6)
        frame.rod((end_post, -0.158, 14.204), (jamb, -0.158, 14.204), 0.073, 0x929791)
        g.box(jamb, -0.154, 13.281, 0.132, 0.294, 3.764, 0xBBC0C3)
        g.box(end_post, -0.158, 14.112, 0.241, 0.239, 0.183, 0x868B88)
        # Narrow return at the exposed corner of the upper cladding.
        u = side * (span / 2 - step - 0.047)
        g.box(u, -0.137, 13.359, 0.081, 0.312, 3.734, 0xC3C6C8)
        g.box(u + 0.043 * side, -0.069, 13.397, 0.042, 0.219, 3.647, 0x848688)
        g.box(u - side * 3.951 * step, -0.046, 13.406, 0.079, 0.151, 3.274, 0xB2B5B4)
        # Under the end bays: shadowed drip edge, concrete face, a small
        # surface rain drain with collars. Stay below the hall's window sill.
        w = 14 * step
        end = span / 2 - w / 2
        g.box(side * end, -0.082, 9.916, w, 0.259, 0.177, 0xC3C2BE)
        g.panel(side * end, 0.056, 9.937, w - 0.021, 0.142, 0xA7A6A2, upper=0x919089)
        for i in range(14):
            x = side * (span / 2 - (i + 0.5) * step)
            g.panel(x, 0.062, 9.941, 0.013, 0.141, 0x878680)
        beam = g.at(side * end, 0)
        beam.panel(0, -0.078, 6.404, w - 0.023, 1.229, 0xA4A29D, upper=0x838581)
        for k in centres(7, 2 * step):
            beam.panel(k, -0.071, 6.431, 0.019, 1.193, 0x737975)
        beam.panel(0, -0.067, 7.553, w - 0.023, 0.074, 0x969693, upper=0xC4C4BF)
        for x in (end - 4 * step, end + 2 * step):
            a = side * x
            b = a + side * 0.119
            c = a + side * 1.84
            frame.rod((a, -0.019, 7.597), (a, -0.019, 6.766), 0.044, 0x948D80)
            frame.rod((a, -0.019, 6.766), (b, -0.019, 6.648), 0.046, 0xA09686)
            frame.rod((b, -0.019, 6.648), (c, -0.019, 6.58), 0.044, 0x847D70, cap=True)
            for h in (6.871, 7.441):
                g.box(a, -0.024, h, 0.15, 0.143, 0.047, 0x726E67)
        # Stand-off letters project from two short channels. Set the flower
        # beside the glass return with the text opening towards the clear bays.
        x = side * offset
        place = frame.relative(x, 0)
        nameplate(place)
        for y in (11.534, 12.168):
            g.box(x + 0.883, 0.177, y, 6.068, 0.062, 0.037, 0x9A9C96)
            for i in range(7):
                u = x + 0.883 + (i - 3) * 1.007
                g.box(u, 0.155, y - 0.043, 0.066, 0.118, 0.112, 0x585B59)
        g.box(x + 0.886, 0.147, 10.963, 1.182, 0.097, 0.038, 0x747A77)
        g.box(x - 3.219, 0.115, 11.394, 0.602, 0.066, 0.638, 0x66555A)
