"""往昔园 · 相风鸟 — bronze, carved base and low bubbling fountain.

Proportions are estimated from the south photograph, without a survey.
No photograph, decal, cutout or external model is used. The cast is modelled
in millimetres about the centre of the wheel, with +X to the viewer's right,
+Y up and +Z towards the viewer. The base and pool are drawn from grade.
All normals, colours and indices are baked into the existing terrain batches.
"""

from math import cos, sin, pi, tau
import numpy as np
from shapely.geometry import Point, Polygon
from geometry import rgb, tint

X, Z = -1850.0, 245.0
YAW = -0.131
HUB = 3025.0
RIM = 2300.0
LEVEL = 482.0
BRONZE = 0x78503D
WORN = 0x986950
UMBRA = 0x462F2A
DEEP = 0x382A27
BURNISH = 0xB18360


def _unit(v):
    l = np.linalg.norm(v, axis=-1, keepdims=True)
    return v / np.maximum(l, 1.0e-10)


def _spline(points, n):
    """Hermite centreline, limited tangents at the tips and tight scrolls."""
    a = np.array(points, dtype=float)
    d = np.diff(a, axis=0)
    seg = np.linalg.norm(d[:, :3], axis=1)
    t = np.vstack([d[0], (d[1:] + d[:-1]) * 0.5, d[-1]])
    t[1:-1, :3] = _unit(t[1:-1, :3]) * np.minimum(seg[1:], seg[:-1])[:, None]
    # A monotone change of cross section prevents pinched or inverted ends.
    if t.shape[1] > 3:
        t[1:-1, 3:] = np.where(
            d[:-1, 3:] * d[1:, 3:] > 0,
            np.sign(d[1:, 3:]) * np.minimum(abs(d[:-1, 3:]), abs(d[1:, 3:])),
            0,
        )
    f = np.arange(n)[None, :, None] / n
    p = (
        a[:-1, None]
        + f * f * (3 - 2 * f) * d[:, None]
        + f * (1 - f) * ((1 - f) * t[:-1, None] - f * t[1:, None])
    )
    return np.vstack([p.reshape(-1, a.shape[1]), a[-1]])


class Cast:
    """Mesh writer. Shared vertices keep the curved metal highlights smooth."""

    def __init__(self, pack):
        self.pack = pack
        c, s = cos(YAW), sin(YAW)
        self.rot = np.array([[c, 0, -s], [0, 1, 0], [s, 0, c]])
        self.offset = np.array([X, 0, Z])
        self.triangles = 0

    def world(self, x, y, z):
        return tuple(self.offset + np.array([x, y, z]) @ self.rot * 0.001)

    def mesh(self, kind):
        return self.pack.at(X, Z, kind)

    def grid(
        self, p, col, kind="metal", wrap=True, loop=False, cap=False, flip=False, wear=0.0, shade=None
    ):
        """A patch with optional closed rows, closed spine or end caps."""
        p = np.asarray(p, dtype=float)
        rows, cols, three = p.shape
        assert rows >= 2 and cols >= 2 and three == 3
        idx = np.arange(rows * cols).reshape(rows, cols)
        i = idx if loop else idx[:-1]
        j = np.roll(idx, -1, axis=0) if loop else idx[1:]
        a = i if wrap else i[:, :-1]
        b = np.roll(i, -1, axis=1) if wrap else i[:, 1:]
        c = np.roll(j, -1, axis=1) if wrap else j[:, 1:]
        d = j if wrap else j[:, :-1]
        tris = np.stack((a, b, c, a, c, d), axis=2).reshape(-1, 3)
        pos = p.reshape(-1, 3)
        # Finite differences at every ring, including the closure, avoid
        # striped lighting on the wings, torus, fountain arcs and rolled tail.
        u = np.roll(p, -1, axis=0) - np.roll(p, 1, axis=0)
        v = np.roll(p, -1, axis=1) - np.roll(p, 1, axis=1)
        if not loop:
            u[0] = p[1] - p[0]
            u[-1] = p[-1] - p[-2]
        if not wrap:
            v[:, 0] = p[:, 1] - p[:, 0]
            v[:, -1] = p[:, -1] - p[:, -2]
        normals = _unit(np.cross(v, u)).reshape(-1, 3)
        if cap:
            k = len(pos)
            pos = np.vstack((pos, p[0].mean(0), p[-1].mean(0)))
            normals = np.vstack((normals, _unit(-u[0].mean(0)), _unit(u[-1].mean(0))))
            for ids, offset in ((idx[0, ::-1], k), (idx[-1], k + 1)):
                tris = np.vstack(
                    (tris, np.stack((np.full_like(ids, offset), ids, np.roll(ids, -1)), axis=1))
                )
        if flip:
            normals *= -1
            tris = tris[:, ::-1]
        # Mild scale-dependent colour variation suggests the copper oxide
        # settled into the recesses. No per-run randomness or baked key light.
        x, y, z = pos.T
        value = np.ones(len(x))
        if wear:
            value += wear * (
                0.42 * np.sin(x * 0.041 + y * 0.035 - z * 0.028)
                + 0.28 * np.sin(x * 0.105 + y * 0.172 + z * 0.223)
                + 0.34 * np.cos(z * 0.38 - x * 0.273 + y * 0.057)
            )
        if shade is not None:
            value[: rows * cols] *= np.broadcast_to(shade, (rows, cols)).ravel()
        colors = np.broadcast_to(np.asarray(rgb(col)), (len(pos), 4)).astype(float)
        colors[:, :3] *= value[:, None]
        batch = self.mesh(kind)
        first = len(batch.p) // 3
        world = pos @ self.rot * 0.001 + self.offset
        batch.p.frombytes(world.astype(np.float32).tobytes())
        batch.n.frombytes((normals @ self.rot).astype(np.float32).tobytes())
        batch.c.extend(np.clip(colors + 0.5, 0, 255).astype(np.uint8).tobytes())
        batch.u.frombytes((pos[:, [0, 2]] * 0.0015).astype(np.float32).tobytes())
        batch.i.frombytes((tris + first).astype(np.uint32).tobytes())
        self.triangles += len(tris)

    def loft(self, knots, col=BRONZE, *, steps=3, sides=10, shape=1.0, kind="metal", wear=0.13):
        """Sweep a full oval, flattened feather or rounded-square casting.

        Section radii correspond to breadth in the ring plane and thickness
        along its normal. The centreline itself can move in all three axes.
        """
        sample = _spline(knots, steps)
        axis = sample[:, :3]
        tangent = _unit(np.gradient(axis, axis=0))
        left = _unit(np.cross((0.0, 0.0, 1.0), tangent))
        out = np.cross(tangent, left)
        a = np.arange(sides) * (tau / sides)

        def profile(v):
            return np.sign(v) * abs(v) ** shape

        width = sample[:, 3, None, None]
        depth = sample[:, -1, None, None]
        section = (
            left[:, None] * profile(np.cos(a))[None, :, None] * width
            + out[:, None] * profile(np.sin(a))[None, :, None] * depth
        )
        # At a tight bend the inside of a wide cast can fold over itself.
        # Bound consecutive cross sections by their advance along the
        # centreline, propagating a turn's taper into its neighbouring rings.
        delta = np.diff(axis, axis=0)
        advance = np.linalg.norm(delta, axis=1)
        axis_along = delta / advance[:, None]
        shrink = np.ones(len(axis))
        for _ in range(3):
            spread = np.diff(section * shrink[:, None, None], axis=0)
            loss = -np.min(np.sum(spread * axis_along[:, None], axis=2), axis=1)
            ratio = np.clip(0.85 * advance / np.maximum(loss, 0.01), 0.3, 1.0)
            if np.all(ratio >= 1.0):
                break
            shrink *= np.minimum(np.r_[ratio, 1], np.r_[1, ratio])
            shrink[1:] = np.minimum(shrink[1:], shrink[:-1] + 0.26)
            shrink[:-1] = np.minimum(shrink[:-1], shrink[1:] + 0.26)
        p = axis[:, None] + section * shrink[:, None, None]
        p[:, :, 1] += HUB
        self.grid(
            p, col, kind, cap=True, wear=wear, shade=0.9 + 0.11 * abs(np.cos(a)) + 0.035 * np.cos(4 * a)
        )

    def oval(self, center, radii, col, kind="metal", sides=9, steps=4, wear=0.12):
        """Ellipsoid for the beaded eye, submerged gravel and spray droplets."""
        a = np.arange(sides)[None, :] * tau / sides
        b = np.linspace(-1.37, 1.37, steps)[:, None]
        q = np.stack(
            np.broadcast_arrays(np.cos(b) * np.cos(a), np.sin(b), -np.cos(b) * np.sin(a)), axis=-1
        )
        self.grid(q * radii + center, col, kind, cap=True, wear=wear)

    def box(self, x, y, z, w, h, d, col, kind="metal", yaw=0):
        self.mesh(kind).cube(
            *self.world(x, y, z), w * 0.001, h * 0.001, d * 0.001, col, yaw - YAW, base=True
        )
        self.triangles += 12

    def profile(
        self,
        section,
        col,
        kind="metal",
        *,
        sides=96,
        horizontal=False,
        loop=False,
        shade=None,
        wear=0.06,
        offset=(0.0, 0.0, 0.0),
    ):
        """Turn a section around +Y at grade or +Z about the wheel centre."""
        s = np.asarray(section, dtype=float)
        r, t = s[:, 0:1], s[:, 1:2]
        a = np.arange(sides)[None, :] * tau / sides
        if horizontal:
            parts = (r * np.cos(a), t, -r * np.sin(a))
        else:
            parts = (r * np.cos(a), HUB + r * np.sin(a), t)
        p = np.stack(np.broadcast_arrays(*parts), axis=-1) + offset
        self.grid(
            p,
            col,
            kind,
            loop=loop,
            wear=wear,
            shade=None if shade is None else np.asarray(shade)[:, None],
        )


def _bird(g):
    # A single asymmetric span from brow to rump. Each station defines
    # both edges of the section and its fore-aft radius. The underside of
    # the cheek, folded throat and full breast all share one continuous skin.
    stations = np.array(
        [
            (-514, 235, -512, 257, 20),
            (-504, 215, -480, 318, 48),
            (-470, 204, -439, 345, 65),
            (-430, 206, -383, 337, 68),
            (-393, 210, -331, 302, 56),
            (-368, 196, -289, 234, 48),
            (-372, 152, -279, 159, 46),
            (-404, 102, -291, 88, 58),
            (-463, 31, -316, 23, 75),
            (-511, -42, -324, -46, 105),
            (-541, -126, -309, -97, 131),
            (-542, -224, -271, -130, 150),
            (-501, -309, -218, -148, 166),
            (-410, -381, -140, -143, 167),
            (-283, -429, -61, -144, 153),
            (-158, -453, 30, -149, 131),
            (-32, -454, 119, -176, 111),
            (73, -430, 171, -212, 92),
            (182, -383, 231, -264, 61),
            (239, -318, 246, -294, 14),
        ],
        float,
    )

    def contour(indices):
        path = np.column_stack((stations[:, indices], np.zeros(len(stations)), stations[:, 4]))
        return _spline(path, 3)

    lower, upper = contour([0, 1]), contour([2, 3])
    angle = np.arange(24)[None, :] * tau / 24
    span = (1.0 + np.cos(angle)) * 0.5
    body = lower[:, None, :3] * (1 - span[:, :, None]) + upper[:, None, :3] * span[:, :, None]
    body[:, :, 2] = lower[:, 3:] * np.sin(angle)
    body[:, :, 1] += HUB
    g.grid(body, BRONZE, cap=True, wear=0.17, shade=0.973 + 0.084 * np.sin(4 * angle))
    # Hooked bill and the narrow bronze lip beneath it.
    g.loft(
        [
            (-473, 242, 2, 36, 44),
            (-521, 230, 1, 33, 37),
            (-561, 214, 0, 23, 24),
            (-595, 191, -2, 13, 12),
            (-617, 161, -4, 3, 3),
        ],
        0x6B4937,
        sides=12,
        steps=4,
    )
    g.loft(
        [
            (-463, 219, 1, 15, 34),
            (-518, 211, 1, 13, 26),
            (-563, 198, 0, 8, 17),
            (-606, 174, -3, 2.8, 4),
        ],
        0x50382D,
        sides=9,
    )
    for side in (-1, 1):
        g.loft(
            [
                (-504, 261, side * 37, 5),
                (-467, 301, side * 49, 8),
                (-426, 312, side * 57, 10),
                (-375, 304, side * 45, 5),
                (-350, 290, side * 39, 2.7),
            ],
            WORN,
            sides=7,
        )
        g.oval((-450, HUB + 288, side * 62), (22, 15, 9), UMBRA, sides=12)
        g.oval((-453, HUB + 290, side * 68), (12, 9, 7), BURNISH, sides=10)
        g.oval((-456, HUB + 290, side * 74), (6, 6, 3.9), DEEP, sides=8)
        g.loft(
            [
                (-350, 138, side * 12, 7),
                (-390, 79, side * 20, 15),
                (-446, 56, side * 27, 17),
                (-478, 65, side * 28, 11),
                (-486, 97, side * 32, 2.3),
            ],
            0x604032,
            sides=8,
        )
    # The crest splits into two fine recurved strokes.
    g.loft(
        [
            (-476, 250, 3, 17, 12),
            (-485, 295, 3, 14, 14),
            (-473, 352, 2, 19, 15),
            (-433, 404, 0, 21, 16),
            (-408, 437, -4, 18, 16),
            (-413, 466, -5, 12, 11),
            (-456, 481, -6, 3, 3),
        ],
        0x624433,
        sides=10,
        steps=4,
    )
    g.loft(
        [(-411, 474, 3, 9), (-423, 500, 3, 13), (-414, 521, 2, 8), (-391, 531, 0, 2.5)],
        0x694935,
        sides=8,
    )
    g.loft([(-414, 477, 2, 8), (-389, 474, 2, 12), (-357, 462, 3, 2.5)], WORN, sides=8)
    # Pin to the lower rim. The far leg extends to the left while the near
    # foot trails to the right. Raised haunches blend into the lower body.
    g.loft([(31, -849, -32, 24), (28, -565, -32, 24), (23, -380, -32, 25)], UMBRA, steps=1, sides=10)
    g.loft(
        [
            (-236, -277, 74, 42, 42),
            (-178, -269, 118, 78, 84),
            (-71, -296, 115, 69, 73),
            (55, -339, 92, 47, 50),
            (75, -365, 86, 22, 21),
        ],
        0x825842,
        sides=16,
    )
    g.loft(
        [
            (52, -319, 94, 29),
            (82, -397, 94, 24),
            (161, -563, 99, 22),
            (189, -623, 100, 21),
            (207, -648, 98, 19),
        ],
        0x704A38,
        sides=10,
    )
    g.loft(
        [
            (278, -611, 91, 3),
            (260, -600, 96, 9),
            (238, -608, 97, 14),
            (202, -635, 98, 19),
            (144, -664, 99, 20),
            (87, -674, 101, 18),
            (56, -684, 101, 12),
            (43, -712, 98, 3),
        ],
        0x744F3B,
        sides=9,
    )
    g.loft(
        [
            (19, -346, -89, 33),
            (12, -432, -89, 27),
            (-26, -495, -92, 19),
            (-210, -588, -102, 23),
            (-273, -621, -101, 22),
        ],
        0x624332,
        sides=9,
    )
    g.loft(
        [(-265, -611, -108, 24), (-300, -649, -108, 26), (-312, -688, -107, 17), (-301, -730, -106, 4)],
        0x73503B,
        sides=9,
    )
    g.loft(
        [
            (-258, -613, -108, 21),
            (-192, -610, -101, 17),
            (-155, -631, -100, 14),
            (-165, -651, -98, 10),
            (-191, -657, -99, 3),
        ],
        0x6F4B37,
        sides=9,
    )


def _plumage(g):
    # Seven overlapping bronze flight feathers per wing. Vary both the span
    # and the camber so that the tips separate in silhouette from the side.
    for side in (-1, 1):
        for k in range(7):
            t = k / 6.0
            root = -220.0 + 212 * t
            top = 655.0 - 478 * t
            rear = -32 if side < 0 else 0
            z = side * (88 + 24 * t)
            path = [
                (root + 22, -246, z * 0.62, 57, 43),
                (root, -136 - t * 16, z + side * 25, 68 - 19 * t, 43 - 11 * t),
                (root - 10 + 58 * t, -3 - t * 76, z + side * 54, 86 - 36 * t, 49 - 13 * t),
                (root + 69 + 36 * t, 106 - 124 * t, z + side * 86, 65 - 31 * t, 38 - 13 * t),
                (110 + 85 * t, 294 - 237 * t, z + side * 129, 58 - 26 * t, 35 - 13 * t),
                (231 + 73 * t, 468 - 364 * t, z + side * 170, 42 - 18 * t, 27 - 10 * t),
                (266 + 46 * t, top - 61, z + side * 187, 22 - 8 * t, 17 - 6 * t),
                (249 + 80 * t + rear, top + rear, z + side * 199, 3, 3),
            ]
            # Shift the far wing slightly behind the leading edge.
            if side < 0:
                path = [(x + 24, y - 12, z, w, d) for x, y, z, w, d in path]
            g.loft(path, (0x7C5140, 0x704936, 0x79513C)[k % 3], sides=10, shape=0.79)
            # A raised central rib catches a narrow highlight as the player
            # walks past. The rib tapers along the cast vane.
            ridge = [
                (x, y, z + side * d * 0.943, (1 - j / 10.0) * 6.33)
                for j, (x, y, z, w, d) in enumerate(path[1:-1])
            ]
            g.loft(ridge, WORN, sides=5, steps=2)
    # Curled, tapered tail feathers behind the wing. Each is a solid
    # continuous sweep bridged into the rump. The gaps are true openings.
    for k in (0, 2):
        t = k / 2
        g.loft(
            [
                (67, -316, -34 + t * 54, 56, 53),
                (184, -242, -73 + t * 124, 44, 35),
                (301, -128 - t * 82, -112 + t * 185, 39, 31),
                (351 + 89 * t, 32 - t * 56, -109 + t * 188, 43, 29),
                (342 + 136 * t, 232 - t * 119, -99 + t * 186, 38, 28),
                (235 + 295 * t, 373 - t * 53, -78 + t * 171, 35, 23),
                (3 + 560 * t, 487 - t * 139, -48 + t * 153, 32, 23),
                (-85 + 675 * t, 561 - t * 232, -34 + t * 144, 29, 21),
                (-90 + 693 * t, 621 - t * 319, -28 + t * 137, 27, 21),
                (-50 + 642 * t, 660 - t * 389, -22 + t * 129, 26, 19),
                (13 + 550 * t, 647 - t * 396, -20 + t * 118, 24, 17),
                (23 + 503 * t, 596 - t * 340, -9 + t * 103, 23, 17),
                (2 + 525 * t, 566 - t * 303, -2 + t * 92, 14, 12),
                (-17 + 557 * t, 576 - t * 293, 4 + t * 85, 4, 4),
            ],
            (0x654330, 0x855840, 0x95684D)[k],
            sides=10,
            shape=0.72,
        )
    g.loft(
        [
            (90, -259, -75, 39, 36),
            (177, -166, -86, 57, 36),
            (319, -11, -95, 41, 33),
            (319, 183, -110, 38, 32),
            (255, 362, -117, 38, 31),
            (182, 435, -117, 34, 32),
            (112, 481, -106, 33, 28),
            (116, 533, -94, 31, 25),
            (164, 560, -91, 26, 22),
            (202, 550, -85, 22, 21),
            (211, 509, -81, 18, 15),
            (189, 489, -76, 12, 12),
            (177, 504, -73, 3, 3),
        ],
        0x7E523C,
        sides=10,
        shape=0.72,
    )
    for k in range(3):
        t = k * 0.5
        g.loft(
            [
                (87, -313, 16 + t * 32, 33, 31),
                (234, -271 - 47 * t, 58 + t * 35, 31, 29),
                (401, -190 - 118 * t, 83 + t * 26, 28, 21),
                (525, -80 - 131 * t, 96 + t * 21, 23, 17),
                (579, -53 - 136 * t, 100 + t * 20, 22, 14),
                (615, -63 - 135 * t, 106 + t * 18, 19, 14),
                (619, -100 - 121 * t, 106 + t * 18, 18, 13),
                (601, -114 - 97 * t, 109 + t * 12, 12, 11),
                (583, -103 - 99 * t, 109 + t * 12, 3, 3),
            ],
            0x835B46,
            sides=8,
            shape=0.67,
        )
    for k in range(3):
        t = k / 2
        g.loft(
            [
                (105, -303, -46 + 43 * k, 49, 32),
                (219, -307 - t * 42, -56 + 44 * k, 39, 31),
                (380 - t * 126, -298 - 91 * t, -64 + 45 * k, 33, 22),
                (470 - 165 * t, -346 - 114 * t, -70 + 46 * k, 25, 19),
                (495 - 174 * t, -410 - 84 * t, -74 + 46 * k, 18, 12),
                (476 - 173 * t, -472 - 55 * t, -74 + 46 * k, 3.2, 3.2),
            ],
            0x654537 if k == 1 else BRONZE,
            sides=9,
        )


def _ring(g):
    # Rolled box section, bevelled on both faces. Raised trim and a dark
    # inner land keep the wheel distinct in silhouette against the feathers.
    g.profile(
        [(869, -64), (875, -58), (875, 58), (869, 64), (812, 64), (806, 58), (806, -58), (812, -64)],
        BRONZE,
        loop=True,
        sides=112,
        shade=[1.0, 1.1, 1.13, 1.23, 0.93, 0.72, 0.69, 0.88],
    )
    for s in (-1, 1):
        g.profile(
            [(865, s * 62), (867, s * 65), (865, s * 68), (859, s * 68), (857, s * 62)], WORN, sides=96
        )
    # Four casts of rising fire. Lower tongues taper into the wheel. The
    # largest crown is asymmetric and has two fully open teardrop voids.
    fires = [
        [
            (0, 817, 0, 107),
            (6, 918, 4, 61),
            (52, 1001, 2, 48),
            (30, 1066, 2, 48),
            (-63, 1138, 1, 49),
            (-99, 1212, 2, 41),
            (-50, 1305, 3, 29),
            (-47, 1351, 4, 24),
            (-74, 1390, 3, 4),
        ],
        [
            (19, 985, 1, 39),
            (48, 1077, 0, 37),
            (61, 1144, -2, 32),
            (36, 1162, -4, 17),
            (27, 1111, -10, 3),
        ],
        [
            (113, 854, 1, 59),
            (201, 876, 1, 37),
            (250, 938, 1, 42),
            (274, 998, 0, 47),
            (319, 1043, 2, 49),
            (344, 1099, 0, 49),
            (323, 1170, -1, 56),
            (236, 1252, -4, 51),
            (181, 1336, -4, 31),
            (183, 1412, -1, 4),
        ],
        [(261, 955, 14, 33), (212, 1047, 14, 35), (215, 1118, 12, 26), (241, 1157, 14, 3)],
        [
            (-91, 845, 1, 88),
            (-116, 921, 3, 69),
            (-111, 997, 4, 53),
            (-178, 1062, 6, 41),
            (-202, 1126, 2, 30),
            (-172, 1185, 2, 4),
        ],
        [(61, 867, 19, 33), (139, 911, 17, 27), (152, 966, 14, 19), (126, 997, 8, 4)],
        [
            (-526, 648, 1, 71),
            (-581, 707, 0, 58),
            (-592, 773, -1, 50),
            (-560, 820, -1, 46),
            (-499, 853, 0, 46),
            (-461, 913, 1, 32),
            (-471, 975, 2, 27),
            (-518, 1030, 3, 33),
            (-536, 1089, 1, 3),
        ],
        [
            (-474, 951, 3, 27),
            (-452, 1023, 3, 38),
            (-450, 1076, 1, 29),
            (-487, 1130, 1, 21),
            (-532, 1156, 0, 4),
        ],
        [
            (-565, 801, 2, 31),
            (-546, 904, 1, 29),
            (-509, 930, 1, 23),
            (-519, 970, 1, 18),
            (-558, 981, 0, 3),
        ],
        [(-514, 829, 8, 29), (-442, 806, 11, 25), (-416, 845, 9, 4)],
        [
            (-761, 318, 1, 48),
            (-761, 396, 2, 41),
            (-803, 457, 3, 33),
            (-883, 509, 2, 32),
            (-912, 574, 1, 28),
            (-895, 635, 2, 14),
            (-871, 658, 3, 4),
        ],
        [
            (-765, 314, 1, 37),
            (-849, 329, -2, 35),
            (-871, 396, -2, 26),
            (-862, 457, 0, 23),
            (-900, 500, 0, 4),
        ],
        [
            (728, 415, 2, 53),
            (806, 463, 0, 49),
            (849, 528, 0, 41),
            (845, 602, 1, 43),
            (805, 671, -2, 48),
            (845, 754, -4, 59),
            (814, 822, -2, 57),
            (715, 867, -1, 49),
            (646, 910, 1, 39),
            (615, 992, 3, 4),
        ],
        [(806, 632, 18, 29), (750, 658, 14, 35), (725, 716, 10, 22), (737, 768, 0, 3)],
        [(749, 441, 9, 37), (759, 539, 11, 29), (789, 584, 8, 4)],
        [(775, 349, 12, 25), (852, 340, 17, 23), (886, 380, 18, 4)],
    ]
    for j, control in enumerate(fires):
        flame = [(x, y, z, r, min(49.0, r * 0.71 + 4)) for x, y, z, r in control]
        g.loft(flame, BRONZE if j % 3 == 0 else 0x704A37, sides=11, steps=3, shape=0.85, wear=0.16)
        if len(control) < 6:
            continue
        g.loft(
            [(x, y, z + d * 0.94, max(2.8, w * 0.119)) for x, y, z, w, d in flame],
            WORN,
            steps=2,
            sides=6,
        )


def _clouds(g):
    # Flattened bronze ribbons with square scrolls and rounded returns.
    # Both faces have a raised fillet. Continuous space remains below each
    # horizontal line and within the two characteristic meanders.
    paths = [
        [(-766, 304), (-885, 302), (-1208, 302), (-1432, 302)],
        [
            (-724, -64),
            (-1040, -64),
            (-1218, -63),
            (-1277, -49),
            (-1268, -12),
            (-1189, 29),
            (-1176, 61),
            (-1201, 86),
            (-1310, 87),
            (-1364, 87),
        ],
        [
            (-781, -64),
            (-707, -65),
            (-671, -83),
            (-669, -138),
            (-695, -166),
            (-753, -168),
            (-966, -168),
            (-1084, -172),
            (-1122, -211),
            (-1121, -268),
            (-1073, -294),
            (-935, -299),
            (-900, -327),
            (-925, -378),
            (-1075, -386),
            (-1118, -407),
            (-1120, -461),
            (-1075, -485),
            (-644, -485),
        ],
        [(-784, -172), (-897, -181), (-961, -194), (-978, -264), (-934, -292), (-764, -298)],
        [(-763, -378), (-712, -381), (-665, -415), (-617, -445)],
        [
            (784, 268),
            (881, 289),
            (1026, 293),
            (1152, 291),
            (1197, 277),
            (1206, 250),
            (1187, 228),
            (1146, 221),
            (1085, 225),
            (1032, 254),
        ],
        [
            (838, 158),
            (953, 158),
            (995, 139),
            (968, 96),
            (930, 35),
            (946, -16),
            (999, -15),
            (1067, 54),
            (1065, 242),
            (1057, 324),
        ],
        [(1007, -2), (1103, -21), (1268, -52)],
        [
            (764, -160),
            (953, -155),
            (1044, -159),
            (1072, -200),
            (1032, -244),
            (897, -260),
            (837, -298),
            (838, -382),
            (905, -421),
            (1175, -415),
            (1257, -441),
            (1294, -493),
            (1257, -556),
            (1144, -586),
            (810, -589),
            (593, -591),
        ],
        [
            (1007, -254),
            (1124, -255),
            (1197, -275),
            (1226, -327),
            (1191, -359),
            (1071, -368),
            (937, -374),
        ],
    ]
    for j, line in enumerate(paths):
        broad = j in (2, 8)
        # Map the centreline to a shallower depth than the ring so the
        # outside cloud bars intersect its back, never its front bevel.
        knots = [
            (x, y, -46, (18 if j == 5 and x > 1180 else 38 if broad else 32), 43 if broad else 36)
            for x, y in line
        ]
        g.loft(knots, 0x734F40 if broad else 0x714A36, steps=3, sides=10, shape=0.43, wear=0.142)
        if broad:
            for s in (-1, 1):
                g.loft(
                    [(x, y, -46 + s * 42, 6, 6) for x, y in line],
                    WORN if s > 0 else 0x5A4135,
                    steps=3,
                    sides=6,
                )


def _base(g):
    # Rectangular foot, dark water line and a bullnose cap.
    g.box(0, 522, 0, 1466, 201, 1116, UMBRA)
    g.box(0, 592, 0, 1532, 88, 1162, BRONZE)
    g.box(0, 645, 0, 1540, 29, 1169, WORN)
    for x in (-666, 666):
        for z in (-457, 457):
            g.oval((x, 659, z), (17, 10, 17), 0x9B8261, sides=7, steps=3)

    # Deeply cast frets. A dark recessed plane and a bevel across each
    # return are visible from the sides and from directly above.
    def relief(x, y, z, w, h, depth, side=1, col=BRONZE):
        a, b = w * 0.5, h * 0.5
        bevel = min(11.0, a * 0.34, b * 0.34, depth * 0.63)

        def loop(d, e):
            return [
                (x + u * (a - e), y + v * (b - e), z + d * side)
                for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))
            ]

        inner = loop(0, 0)
        lip = loop(depth - bevel, 0)
        flat = loop(depth, bevel)

        def quad(p, c):
            v = p if side == 1 else p[::-1]
            g.mesh("metal").quad(*(g.world(*q) for q in v), c)
            g.triangles += 2

        for j in range(4):
            k = (j + 1) % 4
            quad((inner[j], inner[k], lip[k], lip[j]), tint(col, 0.644))
            quad((lip[j], lip[k], flat[k], flat[j]), tint(col, [0.92, 1.10, 1.29, 1.05][j]))
        quad(flat, col)
        quad(inner[::-1], tint(col, 0.71))

    def fret(x, y, z, w, h, side, flip, standing=False):
        # An angular spiral with a chamfer along both lips.
        direction = -1 if flip else 1
        segments = [
            (-0.5, -0.5),
            (0.5, -0.5),
            (0.5, 0.5),
            (-0.5, 0.5),
            (-0.5, -0.17),
            (0.17, -0.17),
            (0.17, 0.17),
            (-0.173, 0.17),
        ]
        if standing:
            segments = [(b, -a) for a, b in segments]
        thickness = min(w, h) * 0.238
        half = thickness / 2
        for (a, b), (c, d) in zip(segments, segments[1:]):
            u = x + direction * (a + c) * w / 2
            v = y + (b + d) * h / 2
            # Keep inside and outside bevels visible around each corner.
            relief(
                u,
                v,
                z,
                abs(a - c) * w + thickness,
                abs(b - d) * h + thickness,
                min(40, half * 1.5),
                side,
                0x83563F,
            )

    g.box(0, 1354, -118, 769, 1397, 435, 0x603F32)
    g.box(-166, 1310, -118, 329, 1314, 447, 0x6C4634)
    g.box(174, 1310, -118, 316, 1313, 439, 0x58392D)
    g.box(0, 1841, -118, 874, 359, 449, 0x583D32)
    g.box(218, 1182, -118, 392, 1018, 450, 0x613F32)
    for s in (-1, 1):
        face = -118 + s * 213
        # Large bordered casting on the left and two opposing spirals on
        # the right. Their outside edges are deliberately asymmetric.
        relief(-153, 1224, face, 318, 1118, 24, s, 0x714D3B)
        for x in (-294, -12):
            relief(x, 1226, face + s * 23, 38, 1102, 28, s)
        for y in (691, 1766):
            relief(-153, y, face + s * 23, 318, 44, 28, s)
        for j in range(2):
            y = 942 + 482 * j
            relief(225, y, face, 384, 486, 36, s, 0x623F31)
            fret(227, y, face + s * 34, 305, 405, s, j == 1, True)
        for x in (-355, -93, 126, 352):
            y = 1886 if x != -355 else 1836
            w = 140 if x == -355 else 193
            relief(x, y, face, 1.21 * w, 247, 43, s, 0x5E3E30)
            fret(x, y, face + s * 42, w, 189, s, x > 0)
        # Wrap the two vertical meanders around the returns of the shaft.
        for d in (-306, 71):
            g.box(s * 402, 1193, d, 51, 1061, 49, BRONZE)
        for j in (0, 1):
            y = 933 + j * 493
            g.box(s * 409, y, -118, 68, 474, 359, 0x54382C)
            for k in (-1, 1):
                g.box(s * 441, y + k * 204, -118, 41, 50, 339, 0x7B523C)
                g.box(s * 442, y, -118 + k * 146, 38, 377, 52, 0x734B39)
            g.box(s * 444, y, -173, 44, 242, 48, 0x825940)
            g.box(s * 444, y - 98, -111, 44, 49, 146, 0x825940)
            g.box(s * 444, y - 57, -59, 44, 97, 48, 0x825940)
        g.box(s * 432, 1843, -118, 87, 297, 382, 0x714733)
        for d in (-252, 16):
            g.box(s * 471, 1843, d, 59, 247, 61, 0x895D42)
        for py in (1746, 1940):
            g.box(s * 471, py, -118, 59, 52, 231, 0x895D42)
    g.box(0, 2041, -111, 927, 73, 537, 0x694734)
    g.box(0, 2110, -165, 1093, 144, 352, 0x684638)
    g.box(0, 2185, -165, 1046, 32, 376, 0x875C46)
    for s in (-1, 1):
        for j in range(5):
            x = (j - 2) * 217
            h = 138 + 21 * (j - 2) ** 2
            y = 2094 + h * 0.225
            relief(x, y, -165 + s * 174, 222, h, 31, s, 0x5D3D30)
            fret(x, y, -165 + s * 204, 158, h * 0.68, s, bool(j % 2))
    # Shallow trim along all four sides of the waterline step.
    for s in (-1, 1):
        relief(0, 543, s * 558, 1368, 18, 14, s, WORN)
        g.box(s * 739, 543, 0, 16, 17, 998, WORN)


def _pool(g):
    # Polished dark granite with a rounded wet edge and two undercuts. The
    # shallow basin has a visible bottom below the translucent water surface.
    g.profile(
        [
            (2223, 0),
            (2248, 53),
            (2295, 66),
            (RIM, 93),
            (RIM, 420),
            (2296, 444),
            (2299, 456),
            (2299, 475),
            (2291, 490),
            (2278, 495),
            (2249, 495),
            (2238, 483),
            (2236, 302),
            (2, 302),
        ],
        0x514E46,
        "solid",
        sides=112,
        horizontal=True,
        shade=[0.56, 0.67, 0.5, 0.76, 0.84, 0.63, 0.66, 0.96, 1.37, 1.56, 1.22, 0.84, 0.54, 0.73],
    )
    g.profile([(2298, 431), (2301, 438), (2298, 448)], 0x453E36, "metal", sides=112, horizontal=True)
    # Low gravel bed. Small individually rounded stones occupy a narrow
    # band, leaving the rest of the square free for the landscape paving.
    rng = np.random.default_rng(219)
    g.profile([(2510, 18), (2486, 67), (2260, 74)], 0x84796A, "cement", sides=80, horizontal=True)
    stone = (0x645F55, 0x89796C, 0x9E9787, 0x4B4A41, 0x68625C)
    for j in range(169):
        a = tau * (j + 0.49 * rng.random()) / 169
        r = 2386 + rng.uniform(-40, 34)
        g.oval(
            (cos(a) * r, 73, sin(a) * r),
            rng.uniform((45, 26, 46), (86, 61, 79)),
            stone[j % len(stone)],
            "solid",
            sides=6,
            steps=3,
            wear=0.22,
        )
    # Real basin lining, matched stone tops and water ripple normals.
    g.profile([(2227, 299), (2227, 340), (12, 340)], 0xA1A573, "cement", sides=64, horizontal=True)
    count = 8
    jets = [
        (1510 * cos(j * tau / count + 0.227), 1510 * sin(j * tau / count + 0.227)) for j in range(count)
    ]
    a = np.arange(108)[None, :] * (tau / 108)
    r = np.linspace(175.0, 2240.0, 22)[:, None]
    x, z = r * np.cos(a), -r * np.sin(a)
    wave = 1.8 * np.sin(0.024 * x + 0.008 * z) + 1.73 * np.cos(0.036 * z - 0.013 * x)
    shade = 1.0 + 0.16 * np.sin(0.027 * x + 0.034 * z) + 0.09 * np.sin(0.043 * x - 0.018 * z)
    for cx, cz in jets:
        dist = np.hypot(cx - x, cz - z)
        ring = np.sin(0.059 * dist) * np.exp(-dist / 414.0)
        wave += ring * 11.9
        shade += ring * 0.39
    g.grid(np.stack([x, LEVEL + wave, z], axis=-1), 0x96B5AC, "water", flip=True, shade=shade)
    for j, (x, z) in enumerate(jets):
        # Eight low aerators. An irregular three-dimensional plume grows
        # from a recessed brass nozzle. White foam breaks the expanding arcs.
        offset = (x, 0.0, z)
        g.profile(
            [(46, 307), (48, 422), (63, 444), (61, 460), (39, 461), (32, 444)],
            0x91734B,
            sides=15,
            horizontal=True,
            offset=offset,
        )
        h = 129 + sin(j * 2.08) * 24
        angles = np.arange(14)[None, :] * tau / 14
        rise = np.array([-34, -4, 15, 37, 54, 76, 91, 100])[:, None] * h * 0.01
        radii = np.array([39, 76, 72, 54, 42, 31, 22, 5])[:, None] * rng.uniform(0.79, 1.16, (8, 14))
        plume = np.stack(
            (
                x + radii * np.cos(angles) + rise * 0.089,
                LEVEL + rise + rng.uniform(-4.0, 4.0, (8, 14)),
                z - radii * np.sin(angles),
            ),
            axis=-1,
        )
        g.grid(plume, 0xD0E3E9, "water", cap=True, wear=0.17)
        # Pale aerated core with an irregular, tapering crest. It remains
        # visible where the shallow water shader fades near the metal nozzle.
        foam = plume.copy()
        foam[:, :, 0] = x + (plume[:, :, 0] - x) * 0.85
        foam[:, :, 2] = z + (plume[:, :, 2] - z) * 0.85
        foam[:, :, 1] -= 7.0
        g.grid(
            foam,
            0xD3E3E8,
            "solid",
            cap=True,
            wear=0.26,
            shade=np.array([0.53, 0.72, 0.73, 0.85, 0.89, 0.94, 1.03, 1.14])[:, None],
        )
        for k in range(12):
            theta = tau * k / 12 + j * 0.965
            radius = rng.uniform(29, 78)
            up = h * (1.001 - radius / 94) + rng.uniform(-12, 18)
            g.oval(
                (x + cos(theta) * radius, LEVEL + up, z + sin(theta) * radius),
                rng.uniform((8, 13, 11), (20, 28, 21)),
                0xC3D8D8 if k % 3 else 0xECF6F3,
                "solid",
                sides=5,
                steps=3,
                wear=0.22,
            )
        # Broken translucent ripples taper into the water at their ends.
        for k in range(3):
            a = np.linspace(0.0, pi * (1.0 + 0.33 * (k % 3)), 25)[None, :] + j * 1.13 + k * 1.94
            r = np.array([-16.0, 0, 13.0])[:, None] + 129.0 + 87 * k + 7 * np.cos(5 * a + 0.4 * j)
            strength = np.sin(np.linspace(0.0, pi, 25))[None, :]
            h = np.array([-6.0, 16.0 - 2.0 * k, -7.0])[:, None] * strength
            g.grid(
                np.stack((x + r * np.cos(a), LEVEL + h, z - r * np.sin(a)), axis=-1),
                0xC4D9DE,
                "water",
                wrap=False,
                flip=True,
                wear=0.17,
            )


def _collision(g, data):
    def part(outline, low, high):
        pts = [[round(x, 5), round(z, 5)] for x, _, z in (g.world(a, 0, b) for a, b in outline)]
        assert Polygon(pts).is_valid
        data.setdefault("siteSolids", []).append([pts, high, low])

    def rect(w, d, a, b, offset=0.0):
        part([(-w, -d + offset), (w, -d + offset), (w, d + offset), (-w, d + offset)], a, b)

    # Low enough to vault the rim, with the bronze post kept impassable
    # even on top of the basin. Retain the open air below the cloud arms.
    part([(RIM * cos(i * tau / 32), RIM * sin(i * tau / 32)) for i in range(32)], -0.08, 0.495)
    rect(772, 586, 0.48, 0.661)
    rect(466, 277, 0.641, 2.086, -115)
    rect(548, 211, 2.03, 2.274, -155)
    rect(866, 288, 2.17, 3.91)
    rect(1424, 97, 2.422, 3.377, -46)
    rect(342, 84, 3.78, 4.443)


def bake(m, D, dr):
    """Attach this local sculpture after street furniture, before mesh export."""
    if Point(X, Z).distance(dr) < 2.61:
        raise ValueError("Recheck traffic clearance at the wind bird")
    g = Cast(m)
    _pool(g)
    _base(g)
    _ring(g)
    _clouds(g)
    _bird(g)
    _plumage(g)
    _collision(g, D)
    print("往昔园 · 相风鸟:", g.triangles, "triangles")
