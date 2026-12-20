"""Prepare only the fixed inscriptions on the four facades, outside Blender.

Run with fontTools & Shapely 2.1+. The stored artwork contains no font,
character table or font metrics. Each line is laid out in facade units.
"""

import gzip
import json
from pathlib import Path

from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
import shapely as sh

HERE = Path(__file__).resolve().parent
FONTS = Path("C:/Windows/Fonts")


class Outline(BasePen):
    def __init__(self, glyphs):
        super().__init__(glyphs)
        self.loops = []

    def _moveTo(self, p):
        self.loop = [p]

    def _lineTo(self, p):
        self.loop.append(p)

    def _curveToOne(self, a, b, c):
        start = self.loop[-1]
        for i in range(1, 6):
            t = i / 5
            k = 1 - t
            self.loop.append(
                tuple(
                    k**3 * p + 3 * t * k * k * q + 3 * t * t * k * r + t**3 * s
                    for p, q, r, s in zip(start, a, b, c)
                )
            )

    def _qCurveToOne(self, a, b):
        start = self.loop[-1]
        for i in range(1, 5):
            t = i / 4
            self.loop.append(
                tuple((1 - t) ** 2 * p + 2 * t * (1 - t) * q + t * t * r for p, q, r in zip(start, a, b))
            )

    def _closePath(self):
        if len(self.loop) >= 3:
            self.loops.append(sh.LineString(self.loop + [self.loop[0]]))

    def filled(self):
        # Variable fonts may retain overlapping strokes. Use the font's nonzero
        # winding rule at every atomic region, including counters and islands.
        cells = sh.get_parts(sh.polygonize([sh.unary_union(self.loops)]))
        edges = [(a, b) for loop in self.loops for a, b in zip(loop.coords, list(loop.coords)[1:])]

        def inside(cell):
            p = cell.representative_point()
            x, y = p.x, p.y
            turns = 0
            for (ax, ay), (bx, by) in edges:
                if min(ay, by) <= y < max(ay, by) and ax + (y - ay) * (bx - ax) / (by - ay) > x:
                    turns += 1 if by > ay else -1
            return turns != 0

        return sh.union_all([c for c in cells if inside(c)])


def sign(font, text, tracking, vertical=False, stroke=0):
    glyphs = font.getGlyphSet()
    chars = font.getBestCmap()
    outlines = []
    cursor = 0
    for n, char in enumerate(text):
        pen = Outline(glyphs)
        glyph = glyphs[chars[ord(char)]]
        glyph.draw(pen)
        shape = pen.filled()
        if text.isascii():
            if not shape.is_empty:
                outlines.append(sh.transform(shape, lambda p: p + (cursor, 0)))
            cursor += glyph.width + tracking * font["head"].unitsPerEm
            continue
        if char == "中" and not vertical and not stroke and font["head"].unitsPerEm == 1000:
            # Both intersections of the centre stroke must remain filled.
            assert sh.contains_xy(shape, 500, 270) and sh.contains_xy(shape, 500, 620)
        x, y, u, v = shape.bounds
        scale = 1 / max(u - x, v - y)
        d = tracking * (n - (len(text) - 1) * 0.5)
        shape = sh.transform(
            shape, lambda p: (p - ((x + u) / 2, (y + v) / 2)) * scale + ((0, -d) if vertical else (d, 0))
        )
        if stroke:
            shape = shape.buffer(stroke, quad_segs=2, join_style="mitre")
        outlines.append(shape)
    shape = sh.union_all(outlines)
    if text.isascii():
        x, y, u, v = shape.bounds
        shape = sh.transform(shape, lambda p: (p - ((x + u) / 2, (y + v) / 2)) / (v - y))
    shape = shape.simplify(0.005, preserve_topology=True)
    shape = sh.set_precision(shape, 0.002)
    shape = sh.orient_polygons(shape)

    def seq(path):
        return [[round(x, 4), round(y, 4)] for x, y in list(path.coords)[:-1]]

    rims, triangles = [], []
    for poly in sh.get_parts(shape):
        if poly.area < 0.00013:
            continue
        rims.append(seq(poly.exterior))
        rims.extend(seq(h) for h in poly.interiors)
        for tri in sh.get_parts(sh.constrained_delaunay_triangles(poly)):
            if tri.area > 0.000005:
                triangles.append(seq(sh.orient_polygons(tri).exterior))
    return dict(edges=rims, faces=triangles)


def main():
    kai = TTFont(FONTS / "STXINGKA.TTF")
    square = instantiateVariableFont(TTFont(FONTS / "NotoSansSC-VF.ttf"), {"wght": 660})
    result = {
        "大学生活动中心": sign(square, "大学生活动中心", 1.63),
        "共青团南京信息工程大学委员会": sign(square, "共青团南京信息工程大学委员会", 1.10),
        "大礼堂": sign(kai, "大礼堂", 5.24, stroke=0.005),
        "风云剧场": sign(square, "风云剧场", 1.24),
        "阅江楼": sign(kai, "阅江楼", 1.43, True, 0.005),
        "揽江楼": sign(kai, "揽江楼", 1.43, True, 0.005),
        "教师教育学院": sign(kai, "教师教育学院", 1.78, stroke=0.005),
        "东门": sign(square, "东门", 1.27),
        "学生活动中心": sign(square, "学生活动中心", 1.16, True),
        "共青团南京信息工程大学委员会竖": sign(square, "共青团南京信息工程大学委员会", 1.12, True),
        "沃特福德学院": sign(square, "沃特福德学院", 1.08),
        "南京信息工程大学": sign(kai, "南京信息工程大学", 1.12),
        "NUIST Waterford Institute": sign(square, "NUIST Waterford Institute", 0.075),
    }
    for k, row in result.items():
        print(k, len(row["faces"]))
    blob = json.dumps(result, ensure_ascii=False, separators=(",", ":")).encode()
    (HERE / "inscriptions.json.gz").write_bytes(gzip.compress(blob, mtime=0))


if __name__ == "__main__":
    main()
