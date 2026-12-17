"""S8 cladding and stand-off lettering, modelled from the owner's street view.

The facade uses fresh meshes only. No camera image enters a build. Text is
tessellated from the same system typefaces as the interior artwork.
"""

from functools import lru_cache
from itertools import pairwise
from math import pi, sin, cos
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
import shapely as sh
from shapely.affinity import scale, translate
from shapely.geometry import Polygon, Point, box


class Outlines(BasePen):
    """Convert quadratic TrueType outlines to closed paths at sign scale."""

    def __init__(self, glyphs):
        super().__init__(glyphs)
        self.paths = []

    def _moveTo(self, p):
        self.pts = [p]

    def _lineTo(self, p):
        self.pts.append(p)

    def _qCurveToOne(self, p1, p2):
        p0 = self.pts[-1]
        for j in range(1, 6):
            t = j / 5
            a = 1 - t
            self.pts.append(tuple(a * a * u + 2 * t * a * v + t * t * w for u, v, w in zip(p0, p1, p2)))

    def _closePath(self):
        if len(self.pts) > 2:
            self.paths.append(Polygon(self.pts).buffer(0))

    _endPath = _closePath


@lru_cache(maxsize=2)
def letters(en):
    text = "NUIST" if en else "信息工程大学"
    font = TTFont(
        "C:/Windows/Fonts/" + ("arialbd.ttf" if en else "msyhbd.ttc"), fontNumber=0, lazy=True
    )
    glyphs = font.getGlyphSet()
    cm = font.getBestCmap()
    parts = []
    x = 0
    for char in text:
        key = cm[ord(char)]
        glyph = glyphs[key]
        pen = Outlines(glyphs)
        glyph.draw(pen)
        part = Polygon()
        for path in pen.paths:
            part = part.symmetric_difference(path)
        parts.append(translate(part, x, 0))
        x += glyph.width + (53 if en else 61)
    font.close()
    word = sh.union_all(parts).simplify(5, preserve_topology=True)
    a, b, c, d = word.bounds
    w, h = (1.122, 0.296) if en else (5.932, 1.103)
    return scale(translate(word, -(a + c) / 2, -(b + d) / 2), w / (c - a), h / (d - b), origin=(0, 0))


def relief(frame, shape, x, y, base, depth, face, edge, rim):
    """Front cap with holes preserved, recessed return and a slender bright rim."""
    shape = sh.orient_polygons(sh.set_precision(shape, 0.001))
    origin = base
    join = base + depth - 0.012
    end = base + depth

    def p(a, d):
        return frame.pos(x + a[0], d, y + a[1])

    mask = frame.batch("glow")
    shell = frame.batch()
    for tri in sh.constrained_delaunay_triangles(shape).geoms:
        if tri.area < 1e-6:
            continue
        points = list(sh.orient_polygons(tri).exterior.coords)[:-1]
        mask.tri(*(p(a, end) for a in points), face)
        shell.tri(*(p(a, origin) for a in reversed(points)), edge)
    for piece in sh.get_parts(shape):
        if not isinstance(piece, Polygon):
            continue
        for ring in (piece.exterior, *piece.interiors):
            for a, b in pairwise(ring.coords):
                shell.quad(p(a, origin), p(b, origin), p(b, join), p(a, join), edge)
                shell.quad(p(a, join), p(b, join), p(b, end), p(a, end), rim)


@lru_cache(maxsize=1)
def petals():
    # Five leaves and an open arch, reconstructed in local metre coordinates.
    emblem = sh.union_all(
        [
            Point(0.448 * sin(i * 2 * pi / 5), 0.459 * cos(i * 2 * pi / 5)).buffer(0.44, quad_segs=11)
            for i in range(5)
        ]
    )
    arch = (
        Point(0, 0.036)
        .buffer(0.553, quad_segs=16)
        .difference(Point(0, 0.036).buffer(0.433, quad_segs=16))
    )
    arch = arch.difference(Polygon([(0, 0.036), (-0.432, -0.681), (0.432, -0.681)]))
    return tuple(
        scale(part, 0.92, 0.914, origin=(0, 0))
        for part in (emblem, arch.union(box(-0.059, -0.435, 0.059, 0.714)))
    )


def nameplate(g):
    # Individual rail brackets behind the channel letters, not a painted board.
    for h in (11.543, 12.191):
        g.box(0.889, 0.176, h, 5.95, 0.042, 0.048, 0x55585A)
    for k in range(6):
        x = 0.889 + (k - 2.5) * 1.009
        g.box(x, 0.157, 11.884, 0.059, 0.144, 0.712, 0x7F8287)
    relief(g, letters(False), 0.889, 11.922, 0.221, 0.142, 0xD9425E, 0x771D35, 0xFF859B)
    relief(g, letters(True), 0.889, 11.115, 0.177, 0.121, 0xCF3752, 0x7D1D30, 0xEF7389)
    flower, mark = petals()
    relief(g, flower, -3.219, 11.707, 0.151, 0.219, 0xD54060, 0x8E243B, 0xF88196)
    relief(g, mark, -3.219, 11.707, 0.372, 0.038, 0xFFFBEF, 0xD7CFCE, 0xFFEEEE)


def cladding(f, s):
    # The upper transparent bays are retained to see out from the platform.
    g = f.relative(f.lateral(8.876, s), 0, -s * pi / 2)
    span = 2 * f.half + 0.055
    n = 74
    step = span / n
    g.box(0, -0.093, 11.74, span, 0.191, 3.117, 0x78808D)
    g.box(0, 0.033, 10.143, span, 0.174, 0.071, 0x687281)
    g.box(0, 0.062, 13.365, span, 0.282, 0.075, 0x8D99A8)
    for h in (10.829, 12.649):
        g.box(0, 0.108, h, span, 0.131, 0.058, 0x202633)
    for j in range(n):
        x = (j - (n - 1) / 2) * step
        panel = (0xD6DBE1, 0xD1D6DF, 0xD4D9DF, 0xD3D9E3)[j % 4]
        g.box(x, 0.047, 11.753, step - 0.014, 0.082, 1.875, panel)
        for h, col in ((10.491, 0x505988), (12.991, 0x464869)):
            g.box(x, 0.103, h, step - 0.015, 0.188, 0.656, col)
        # Pale end return, metal/glass jambs, and a rail behind the glazing.
        if 1 <= min(j, n - 1 - j) < 5:
            g.box(x, -0.131, 14.864, step - 0.017, 0.181, 3.034, panel)
            g.box(x, -0.131, 16.748, step - 0.017, 0.18, 0.696, panel)
    for a in (-1, 1):
        x = a * (f.half - 5 * step)
        g.box(x, -0.158, 15.22, 0.146, 0.283, 3.823, 0xCED3D8)
        g.box(a * (f.half - 0.066), -0.226, 11.753, 0.177, 0.641, 3.119, 0xBAC0CC)
        g.box(a * (f.half - 5 * step), -0.123, 12.984, 0.039, 0.315, 0.624, 0x353952)
    clear = span - 10 * step
    g.box(0, -0.165, 16.742, clear, 0.158, 0.122, 0xE6E4DD)
    g.box(0, -0.227, 13.555, clear, 0.091, 0.075, 0xDCDFE3)
    g.box(0, -0.155, 14.075, clear, 0.053, 0.044, 0xADB7BB)
    for i in range(1, 56):
        g.box((i / 56 - 0.5) * clear, -0.224, 15.024, 0.064, 0.145, 3.424, 0xE5E5E2)
    # Paired horizontal chords and continuous triangulation below the outer eave.
    length = span + 2.219
    g.rod((-length / 2, 1.168, 17.254), (length / 2, 1.168, 17.254), 0.108, 0xA5A8A8, sides=9)
    g.rod((-length / 2, 1.169, 17.782), (length / 2, 1.169, 17.782), 0.116, 0xBABCD1, sides=9)
    for i in range(48):
        x = (i / 48 - 0.5) * length
        g.rod((x, 1.168, 17.254), (x + length / 96, 1.168, 17.782), 0.059, 0x9D9E9B)
        g.rod((x + length / 96, 1.168, 17.782), (x + length / 48, 1.168, 17.254), 0.059, 0x909595)
        if i % 4 == 0:
            g.rod((x, -0.158, 16.622), (x, 1.168, 17.254), 0.104, 0x949C9F)
            g.rod((x, -0.158, 14.15), (x, -0.158, 17.902), 0.121, 0xC7CACB)
    # Both ends of the elevated station are visible from the arterial road.
    from skyline import station

    station(g, span, n, nameplate)
