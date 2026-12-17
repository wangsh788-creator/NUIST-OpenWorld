"""Solid-color train signage. Font outlines are sampled once per distinct local label."""

from functools import lru_cache
import os
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
import numpy as np
import shapely as geom
from shapely.geometry import Polygon

FONT = os.getenv("S8_FONT", r"C:\Windows\Fonts\msyhbd.ttc")
font = TTFont(FONT, fontNumber=0, lazy=True)
glyphs = font.getGlyphSet()
indices = font.getBestCmap()
em = font["head"].unitsPerEm


class Outline(BasePen):
    def __init__(self):
        super().__init__(glyphs)
        self.contours = []

    def _moveTo(self, p):
        self.contours.append([p])

    def _lineTo(self, p):
        self.contours[-1].append(p)

    def _qCurveToOne(self, c, b):
        a = np.array(self.contours[-1][-1])
        c = np.array(c)
        b = np.array(b)
        for t in (0.5, 1.0):
            self._lineTo((1 - t) ** 2 * a + 2 * (1 - t) * t * c + t * t * b)

    def _curveToOne(self, c, d, b):
        a = np.array(self.contours[-1][-1])
        c = np.array(c)
        d = np.array(d)
        b = np.array(b)
        for t in (0.33, 0.67, 1.0):
            self._lineTo(
                (1 - t) ** 3 * a + 3 * t * (1 - t) ** 2 * c + 3 * t * t * (1 - t) * d + t**3 * b
            )


@lru_cache(None)
def line(s):
    pts = []
    faces = []
    x = 0
    for c in s:
        glyph = glyphs[indices[ord(c)]]
        pen = Outline()
        glyph.draw(pen)
        region = Polygon()
        for contour in pen.contours:
            if len(contour) < 3:
                continue
            region = region.symmetric_difference(Polygon(contour).buffer(0))
        local = {}
        region = region.simplify(em * 0.008, preserve_topology=True)
        for tri in geom.constrained_delaunay_triangles(region).geoms:
            ids = []
            for a, b in list(tri.exterior.coords)[:3]:
                if (a, b) not in local:
                    local[(a, b)] = len(pts)
                    pts.append([x + a, b])
                ids.append(local[(a, b)])
            faces.append(ids if tri.exterior.is_ccw else ids[::-1])
        x += glyph.width + em * 0.04
    pts = np.array(pts, float)
    pts -= 0.5 * (pts.max(0) + pts.min(0))
    pts /= 2 * pts[:, 1].max()
    return pts, faces


def inscribe(artist, s, p, right, up, h, w=1):
    xy, fs = line(s)
    artist.add(
        np.array(p) + h * (xy[:, 0, None] * w * np.array(right) + xy[:, 1, None] * np.array(up)), fs
    )
