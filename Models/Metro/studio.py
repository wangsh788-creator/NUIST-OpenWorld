"""S8. Units are millimetres in this authoring space, metres in the exported mesh."""

import os, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.extend([str(ROOT.parent / "Avatar"), str(ROOT.parent.parent / ".work" / "py")])
from meshlib import *
from station_text import inscribe

ORANGE = "#f68927"
TANGERINE = "#ee6720"
LIGHT = "#ffb845"
SHELL = "#eeefec"
IVORY = "#f4f3eb"
FROST = "#dfe6e4"
PLASTIC = "#cad6d9"
ALU = "#b3c1c8"
STEEL = "#83939e"
SILVER = "#dce3e6"
DARK = "#364554"
BLACK = "#1b2934"
RUBBER = "#1c2129"
GLASS = "#51819b"
TINT = "#3f6176"
FLOOR = "#8497a5"
MAT = "#9babb4"
ICE = "#e1eff0"
BRIGHT = "#fff9e6"
CAP = "#253644"
RED = "#bd4031"
YELLOW = "#ffbc45"
GREEN = "#62e3a1"
X = vert(1, 0, 0)
Y = vert(0, 1, 0)
Z = vert(0, 0, 1)
DOORS = (-7200, -2400, 2400, 7200)
BAYS = (-4800, 0, 4800)
SIDES = (-1, 1)


class Studio(Artist):
    def __init__(self):
        super().__init__()
        self.pivot = {n: (0, 0, 0) for n in ("body", "cab", "doorLF", "doorLB", "doorRF", "doorRB")}
        self.group("body")

    def color(self, shade, paint=""):
        self.mat((paint or "surface") + "_" + shade[1:], shade, paint)

    def box(self, col, x, y, z, w, l, h, paint="", yaw=0):
        self.color(col, paint)
        self.cuboid((x, y, z), (w, l, h), yaw)

    def bar(self, col, pts, r=16, n=8, paint="", closed=False, **kw):
        self.color(col, paint)
        self.tube(pts, r, n=n, closed=closed, **kw)

    def label(self, col, txt, c, u=Y, v=Z, h=84, w=1, paint=""):
        self.color(col, paint)
        inscribe(self, txt, c, u, v, h, w)

    def face(self, col, c, u, v, wh, r=0, paint="", n=3):
        self.color(col, paint)
        if r == 0:
            a, b = V(u) * wh[0] / 2, V(v) * wh[1] / 2
            self.add([c - a - b, c + a - b, c + a + b, c - a + b], [(0, 1, 2), (2, 3, 0)])
        else:
            loop = rounded(c, u, v, *wh, r, n)
            self.add([V(c)] + loop, [(0, 1 + i, 1 + (i + 1) % len(loop)) for i in range(len(loop))])

    def band(self, col, outer, inner):
        assert len(outer) == len(inner)
        self.color(col)
        n = len(outer)
        f = []
        for i in range(n):
            j = (i + 1) % n
            f.extend([(i, j, j + n), (j + n, i + n, i)])
        self.add(outer + inner, f)

    def frame(self, col, c, u, v, wh, r, t, n=3):
        self.band(
            col,
            rounded(c, u, v, *wh, r, n),
            rounded(c, u, v, wh[0] - 2 * t, wh[1] - 2 * t, max(0, r - t), n),
        )

    def wrap_section(self, col, pts, y1, y2, sign=1, paint=""):
        """Join consecutive XZ profile stations in the car's longitudinal direction."""
        self.color(col, paint)
        self.patch([[(sign * x, y, z) for x, z in pts] for y in [y1, y2]], flip=sign < 0)


def rounded(c, u, v, w, h, r, n=3):
    a = max(w / 2 - r, 0)
    b = max(h / 2 - r, 0)
    return [
        V(c) + (a * s + r * cos(t)) * V(u) + (b * d + r * sin(t)) * V(v)
        for j, (s, d) in enumerate([(1, 1), (-1, 1), (-1, -1), (1, -1)])
        for t in np.linspace(j * pi / 2, (j + 1) * pi / 2, n + 1)
    ]


def pane(a, s, xi, xo, y, z, outer, inner, r, outercol, innercol, n=4):
    """Two opaque skins, a rounded aperture, inner reveal and a single two-sided pane."""
    w, h = inner
    tw, th = outer
    for x, col, k in [(xi, innercol, -1), (xo, outercol, 1)]:
        c = (s * x, y, z)
        u = k * s * Y
        a.band(col, rounded(c, u, Z, tw, th, 0, n), rounded(c, u, Z, w, h, r, n))
        a.frame(RUBBER, c, u, Z, (w, h), r, 18, n)
        a.frame(STEEL, V(c) + s * k * X, u, Z, (w + 6, h + 6), r + 3, 4, n)

    def ring(x):
        return rounded((s * x, y, z), s * Y, Z, w - 36, h - 36, r - 18, n)

    a.band(DARK, ring(xo), ring(xi))
    # Same surface on both sides for front-face culling. Slightly separate for double-sided renderers.
    for k in SIDES:
        a.face(
            GLASS,
            (s * ((xi + xo) / 2 + k * 0.8), y, z),
            s * k * Y,
            Z,
            (w - 35, h - 35),
            r - 17,
            "glass",
            n=n,
        )
