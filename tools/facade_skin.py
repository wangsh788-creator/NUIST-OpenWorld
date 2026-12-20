"""Surface pass for mapped campus buildings. This module never writes to D.
Doors, rooflines, collision widths and the existing transparent layers stay put.
"""

from math import atan2, cos, sin, pi, hypot
import numpy as np
from shapely.geometry import Point, LineString, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union
from shapely import STRtree, set_precision
from geometry import rgb, tint, rings
from street_detail import Face
import facade_design as style
import qinyuan_halls as qinyuan
import qinyuan_avenue

# Only named wall finishes from the original authoring meshes. Never infer a
# material from a colour shared with letters, railings, glazing or the radome.
_WALL = {
    "WhiteTile": style.TILE,
    "ChalkTile": style.TILE,
    "IvoryTile": style.TILE,
    "SilverTile": style.FACADE,
    "PaleApricot": style.PLASTER,
    "LightCement": style.PLASTER,
    "PaleStucco": style.PLASTER,
    "Plaster": style.PLASTER,
    "Stucco": style.PLASTER,
    "Granite": style.GRANITE,
    "FawnGranite": style.GRANITE,
    "DarkGranite": style.GRANITE,
    "BeigeGranite": style.GRANITE,
    "GreyGranite": style.GRANITE,
    "EntranceGranite": style.GRANITE,
    "WeatheredStone": style.GRANITE,
    "WarmLimestone": style.FACADE,
    "Ashlar": style.FACADE,
    "PaleLimestone": style.PLASTER,
    "Sandstone": style.GRANITE,
    "Jura": style.FACADE,
    "PaleSandstone": style.FACADE,
    "PodiumStone": style.GRANITE,
    "LightGranite": style.GRANITE,
}
_PLACES = {
    "academy_ne",
    "academy_nw",
    "academy_se",
    "binjiang",
    "library",
    "mingde",
    "office",
    "shangxian",
    "technology",
    "valley",
    "weather",
    "wende",
    "yifu",
}
# The facilities office's 2026-04-17 schedule lists central air for
# these residences. For unlabelled buildings and Shuo 6 the exterior unit
# arrangement is also unconfirmed, so omit individual units on those walls.
CENTRAL_AIR = {"沁园25栋", "沁园26栋", "沁园40栋", "沁园41栋", "文园20幢", "文园21幢"}
_SLOTS = {}
_LAMPS = []
_STATS = {}


def landmark(pack, src, key, x, z):
    if key not in _PLACES:
        pack.addmodel(src, dx=x, dz=z)
        return
    # Work from actual appended coordinates so the game sees the exact same
    # triangle positions and winding, including float32 rounding at kilometre scale.
    original = pack.at(x, z)
    base = len(original.i)
    vertex_base = len(original.p) // 3
    pack.addmodel(src, dx=x, dz=z)
    indices = np.frombuffer(original.i, np.uint32).copy()
    xyz = np.frombuffer(original.p, np.float32).reshape(-1, 3)
    normal = np.frombuffer(original.n, np.float32).reshape(-1, 3)
    keep = np.ones(len(indices), bool)
    cursor = base
    summary = {}
    for part in src["parts"]:
        if not part["v"] or part.get("paint", "") in (
            "glass",
            "metal",
            "glow",
            "light",
            "headlight",
            "brake",
        ):
            continue
        n = len(part["i"])
        a = cursor
        cursor += n
        name = part["name"]
        if name not in _WALL or n < 6:
            continue
        # Part authors sometimes mix true triangles with quads. Transfer only
        # complete, upright, independent rectangles. Small trim keeps its finish.
        raw = indices[a : a + 6 * (n // 6)].reshape(-1, 6)
        quads = raw[:, [0, 1, 2, 5]]
        ok = (raw == raw[:, :1] + np.array((0, 1, 2, 0, 2, 3), np.uint32)).all(1)
        ok &= (abs(normal[quads, 1]) < 0.125).all(1)
        p = xyz[quads]
        nx = normal[quads[:, 0], 0:1]
        nz = normal[quads[:, 0], 2:3]
        u = (p[:, :, 0] - p[:, 0:1, 0]) * nz - (p[:, :, 2] - p[:, 0:1, 2]) * nx
        v = p[:, :, 1]
        w = np.ptp(u, axis=1)
        h = np.ptp(v, axis=1)
        ok &= (w > 0.235) & (h > 0.20) & (w * h > 0.27)
        if not ok.any():
            continue
        dest = pack.at(x, z, "office")
        first = len(dest.p) // 3
        picked = quads[ok]
        count = len(picked)
        keep[a : a + 6 * (n // 6)].reshape(-1, 6)[ok] = False
        dest.p.frombytes(xyz[picked].tobytes())
        dest.n.frombytes(normal[picked].tobytes())
        s = _WALL[name]
        # One full repeat for large panels, proportional detail for jambs and
        # panels up to the width of a bay. Grout lines remain straight.
        l, b, r, _, _, t, _, _ = style.uv(style.tile(s))

        def param(q, span, scale):
            vals = q[ok]
            den = np.maximum(span[ok, None], scale)
            return (vals - vals.min(axis=1, keepdims=True)) / den

        uv = np.stack((l + param(u, w, 3.8) * (r - l), b + param(v, h, 3.8) * (t - b)), axis=-1)
        dest.u.frombytes(uv.astype(np.float32).tobytes())
        strength = {style.PLASTER: 1.072, style.TILE: 1.055, style.GRANITE: 1.104, style.FACADE: 1.117}[
            s
        ]
        dest.c.extend(bytes(rgb(tint(part["color"], strength))) * count * 4)
        ii = (
            np.arange(count, dtype=np.uint32)[:, None] * 4
            + np.uint32(first)
            + np.array([0, 1, 2, 0, 2, 3], np.uint32)
        )
        dest.i.frombytes(ii.tobytes())
        summary[name] = count
    if cursor != len(indices):
        raise ValueError("New solid part layout for " + key)
    if summary:
        # Do not leave a second copy of unused positions in the original
        # section. Limit compaction to this part set, leaving older parts in place.
        vertices, remap = np.unique(indices[base:][keep[base:]], return_inverse=True)
        del xyz, normal
        for buf, dtype, size in (
            (original.p, np.float32, 3),
            (original.n, np.float32, 3),
            (original.u, np.float32, 2),
            (original.c, np.uint8, 4),
        ):
            retained = np.frombuffer(buf, dtype).reshape(-1, size)[vertices].tobytes()
            del buf[vertex_base * size :]
            if dtype == np.uint8:
                buf.extend(retained)
            else:
                buf.frombytes(retained)
        del original.i[base:]
        original.i.frombytes((remap.astype(np.uint32) + np.uint32(vertex_base)).tobytes())
    _SLOTS[key] = summary


def textured(f, x, d, y, w, h, mat, region, c=0xFFFFFF, shade=None):
    l = x - w / 2
    r = x + w / 2
    f.mesh(mat).quad(
        f.p(l, d, y), f.p(r, d, y), f.p(r, d, y + h), f.p(l, d, y + h), c, style.uv(region), shade=shade
    )


def ledge(f, l, r, y, depth, thickness, col):
    if r - l < 0.05:
        return
    # Projected lip with a darker soffit. Close the two ends as seen along
    # a facade, but skip the invisible rear face against the building.
    f.panel((l + r) * 0.5, depth, y, r - l, thickness, tint(col, 0.83), upper=col)
    f.tiletop((l + r) * 0.5, depth / 2, y, r - l, depth, tint(col, 0.62), down=True)
    f.tiletop((l + r) * 0.5, depth / 2, y + thickness, r - l, depth, tint(col, 1.03))
    for x, t in ((l, -1), (r, 1)):
        a, b = (0, depth) if t < 0 else (depth, 0)
        f.quad((x, a, y), (x, b, y), (x, b, y + thickness), (x, a, y + thickness), tint(col, 0.88))


def appliance(f, x, y, scale):
    w = 0.88 * scale
    h = 0.595 * scale
    d = 0.34
    l = x - w / 2
    r = x + w / 2
    for a, b in ((l, r), (r, l)):
        k, j = (0, d) if a < b else (d, 0)
        f.quad((a, k, y), (a, j, y), (a, j, y + h), (a, k, y + h), 0x959C94)
    f.tiletop(x, d / 2, y + h, w, d, 0xCED1C6)
    f.tiletop(x, d / 2, y, w, d, 0x777D79, down=True)
    textured(f, x, d, y, w, h, "college", style.tile(style.CONDENSER), 0xF1F1EC)


def screen(f, l, r, y, h, d, c):
    # Slim weather caps, supports and an inset joint. The horizontal sill
    # belongs to the whole run; no stack of coincident end faces between bays.
    w = r - l
    f.panel((l + r) / 2, d, y, w, h, tint(c, 0.87), upper=c)
    f.tiletop((l + r) / 2, d / 2, y, w, d, tint(c, 0.59), down=True)
    f.tiletop((l + r) / 2, d / 2, y + h, w, d, tint(c, 1.09))


def porch(f, i, name, width, mat, row, ink):
    ww = min(8.0, width * 0.62)
    identity = i in style.PLATES
    # Original door face d=.42, central post d=.645, soffit 3.795 m.
    # Front flush surfaces leave both handles and every raised fitting intact.
    for side in (-1, 1):
        textured(
            f,
            side * ww * 0.216,
            0.431,
            0.087,
            ww * 0.402,
            3.575,
            "college",
            style.tile(style.DOOR),
            0xF7FAF9,
        )
    f.panel(0, 0.438, 3.657, ww * 0.836, 0.105, 0x384C52, upper=0x647578)
    f.panel(0, 0.438, 0.022, ww * 0.838, 0.063, 0x6E756D, upper=0xB0B2A8)
    # Clip the canopy colour to the existing .33 m fascia and .4 m door frame.
    f.panel(0, 2.253, 3.831, ww + 0.765, 0.242, tint(ink, 0.79), upper=tint(ink, 1.35))
    f.panel(0, 2.257, 3.842, ww + 0.765, 0.027, 0xE1D4AE)
    for side in (-1, 1):
        # Sheet-metal returns sit inside the existing canopy silhouette.
        y = 3.83
        x = side * (ww / 2 + 0.421)
        k, j = (0, 2.225) if side < 0 else (2.225, 0)
        f.quad((x, k, y), (x, j, y), (x, j, y + 0.246), (x, k, y + 0.246), tint(ink, 0.9))
    # A front carrier, four bracket returns and a top drip edge. The signs
    # baked by stage.py now sit at d=2.175 m, ahead of the d=2.162 m carrier.
    if name:
        f.box(0, 2.097, 4.125, ww + 0.205, 0.13, 1.162, 0x203F53)
        f.panel(0, 2.165, 4.129, ww + 0.2, 0.038, 0xB89E73)
        f.tiletop(0, 2.091, 5.297, ww + 0.231, 0.207, 0xC4C7BD)
        for j in (-0.48, -0.16, 0.16, 0.48):
            f.box(j * ww, 1.332, 5.109, 0.102, 1.408, 0.087, 0x4A5658)
    # Keep the secondary address plaque inside a 70-degree first-person view.
    if identity:
        assert style.LINKS[i]["name"] == name
        w = min(1.14, ww * 0.197)
        side = -1 if i == "862959358" else 1
        textured(f, side * (0.194 + w * 0.5), 0.455, 2.175, w, w * 58 / 250, "college", style.plate(i))
        for side in (-1, 1):
            f.panel(side * 0.45 * ww, 0.655, 1.30, 0.283, 1.26, ink, upper=tint(ink, 1.45))
            f.panel(side * 0.45 * ww, 0.657, 1.31, 0.283, 0.045, 0xD7BA83)
    if mat == "college":
        # An original bowl pictogram, without a brand or invented vendor names.
        textured(f, -0.105 * ww, 0.456, 2.067, 0.531, 0.531, "college", style.tile(style.DINING))
        for j in (-3, -2, -1, 1, 2, 3):
            f.tiletop(j * 0.132 * ww, 1.38, 3.782, 0.58, 0.112, 0xFFEBC2, down=True)
    elif mat == "dorm":
        for side in (-1, 1):
            f.tiletop(side * ww * 0.24, 1.412, 3.782, 1.38, 0.083, 0xF7ECD1, down=True)


def choose(mat, row, front, side, entrance, primary, south, level, bays, j, key):
    if entrance:
        return row * 4 + 3 if mat != "college" else 7
    if mat == "dorm":
        # The warm orientation receives the balcony run. A smaller glazed
        # passage faces the other way. Narrow end walls remain solid.
        if side:
            return row * 4 + 3
        if level == 0 or not south:
            return row * 4 + 2
        return row * 4 + int((key + j * 5 + level * 13) % 9 < 4)
    if mat == "college":
        return 7 if side else row if primary or front else 6
    if side or bays == 1:
        return row * 4 + 3
    if bays == 2:
        return row * 4 + 2
    if j % 7 == key % 7 and bays >= 7:
        return row * 4 + 2
    return row * 4 + int((j + level * 5 + key) % 4 < 2)


def lit_pane(f, x, width, y, h, mat, slot, seed):
    # Keep the gloss on one existing pane. InstallWindows expects independent
    # four-vertex quads, with the first corner at the bottom of each pane.
    l, t, r, b = style.PANE[mat]
    if mat == "office":
        row = slot // 4
        w = (398, 356, 444)[row] if slot % 4 != 2 else 232
        n = 4 if slot % 4 != 2 else 2
        l = (504 - w) // 2 + round(w / n) + 11
        r = (504 - w) // 2 + round(w * 2 / n) - 11
    elif mat == "college":
        w = (430, 440, 406, 388, 444, 400, 311)[slot]
        n = 4 if slot in (2, 3, 5) else 3
        l = (504 - w) // 2 + round(w / n) + 13
        r = (504 - w) // 2 + round(w * 2 / n) - 13
    x0 = x + ((l + r) * 0.5 / 504.0 - 0.5) * width
    w0 = width * (r - l) / 504
    y0 = y + h * (1 - b / 504.0)
    h0 = h * (b - t) / 504.0
    if w0 > 0.33 and h0 > 0.53:
        _LAMPS.append((f, x0, y0, w0, h0, seed))


def roof(pack, g, x, z, i, height, points, rc, *, hipped=False):
    """Carry the same pitched ridge over the actual footprint.

    Most plan shapes are rectangular. An oriented bounding box alone leaves
    long overhangs above several irregular dorms. Clip both slope and soffit
    to the surveyed polygon. The north-facing library row has hipped ends.
    """
    outline = g.buffer(0.105, join_style="mitre", mitre_limit=1.44)
    batch = pack.at(x, z, "dorm")
    back = pack.at(x, z, "solid")
    shape = np.array(points, dtype=float)[:, [0, 2]]
    short = np.linalg.norm(shape[3] - shape[0])
    rise = 1.92
    half = short * 0.5 + 0.105
    slope = rise / half
    margin = 0.105
    lip = height + 0.64
    track_end = i in {"862959359", "862959360"}  # Qinyuan 38 and 39
    hip = hipped or i in qinyuan.NORTH or track_end
    # Match the roof family chosen by the original deterministic map seed.
    colour = {0x7C4A44: 0xE6D1CC, 0x85574C: 0xFFECE1, 0x754C46: 0xDAC9C6, 0x57565C: 0xAFDAE6}[rc]
    if i in qinyuan.NORTH:
        colour = 0xF7E0D8
    if i in qinyuan.PAIRED:
        colour = 0x7596B6
    if track_end:
        colour = 0xCFDAC0
    if i in {"862959352", "862959353", "862959354"}:
        colour = 0xFFF4D4
    ul, vb, ur, _, _, vt, _, _ = style.uv(style.tile(11))
    ridge = None
    for edge in range(4):
        if edge % 2 and not hip:
            continue
        a = shape[edge]
        u = shape[(edge + 1) % 4] - a
        v = shape[(edge - 1) % 4] - a
        length = np.linalg.norm(u) + 2 * margin
        u = u / np.linalg.norm(u)
        v = v / np.linalg.norm(v)
        origin = a - (u + v) * margin

        def point(along, depth):
            return tuple(origin + u * along + v * depth)

        taper = half if hip else 0.0
        slope_clip = Polygon(
            [point(0, 0), point(length, 0), point(length - taper, half), point(taper, half)]
        )
        if edge == 0:
            ridge = point(taper, half), point(length - taper, half)
        clipped = outline.intersection(slope_clip)
        if clipped.is_empty:
            continue
        for island in rings(clipped):
            poly = orient(island, sign=1.0)
            for boundary in (poly.exterior, *poly.interiors):
                pts = list(boundary.coords)
                for p, q in zip(pts, pts[1:]):
                    if hypot(q[0] - p[0], q[1] - p[1]) < 0.015:
                        continue
                    if (
                        outline.boundary.distance(Point((p[0] + q[0]) * 0.5, (p[1] + q[1]) * 0.5))
                        > 0.0005
                    ):
                        continue
                    h1 = lip + float(np.dot(np.array(p) - origin, v) * slope)
                    h2 = lip + float(np.dot(np.array(q) - origin, v) * slope)

                    def at(a, h):
                        return (a[0], h, a[1])

                    back.quad(
                        at(p, height + 0.515),
                        at(p, h1 - 0.074),
                        at(q, h2 - 0.074),
                        at(q, height + 0.515),
                        0xDADBD2,
                    )
                    back.quad(at(p, h1 - 0.074), at(p, h1), at(q, h2), at(q, h2 - 0.074), 0x77605A)
        nx = max(1, round(length / 8.4))
        ny = max(1, round(half / 8.4))
        du = length / nx
        dv = half / ny
        normal = np.array([-v[0] * slope, 1.0, -v[1] * slope])
        normal /= np.linalg.norm(normal)
        for col in range(nx):
            for row in range(ny):
                l = col * du
                b = row * dv
                cell = Polygon([point(l, b), point(l + du, b), point(l + du, b + dv), point(l, b + dv)])
                # Snap to exactly representable float32 millimetres before
                # triangulation. Collinear clip remnants would otherwise flip.
                sub = set_precision(clipped.intersection(cell).simplify(0.001), 1 / 1024)
                if sub.area < 0.004:
                    continue
                start = len(batch.p) // 3
                batch.floor(sub, lip, colour, 1.0)
                if len(batch.p) // 3 == start:
                    continue
                # Scope views before the next append resizes the batch.
                p = np.frombuffer(batch.p, np.float32).reshape(-1, 3)[start:]
                n = np.frombuffer(batch.n, np.float32).reshape(-1, 3)[start:]
                uv = np.frombuffer(batch.u, np.float32).reshape(-1, 2)[start:]
                delta = p[:, [0, 2]] - origin
                p[:, 1] = lip + (delta @ v) * slope
                n[:] = normal
                uv[:, 0] = ul + (ur - ul) * np.clip(((delta @ u) - l) / du, 0, 1)
                uv[:, 1] = vb + (vt - vb) * np.clip(((delta @ v) - b) / dv, 0, 1)
                del p, n, uv
    if ridge:
        crest = LineString(ridge).intersection(outline)
        for seg in getattr(crest, "geoms", (crest,)):
            if seg.geom_type != "LineString" or seg.length < 0.28:
                continue
            a, b = seg.coords[0], seg.coords[-1]
            back.cube(
                (a[0] + b[0]) * 0.5,
                lip + rise - 0.009,
                (a[1] + b[1]) * 0.5,
                seg.length,
                0.115,
                0.21,
                0x424958 if i in qinyuan.PAIRED else 0x774D43,
                atan2(b[1] - a[1], b[0] - a[0]),
                True,
            )


def plinth(pack, g, x, z):
    # Preserve the exact existing 11 cm stone skirt and its collision outline.
    # Each module spans eight granite tiles. No new ground-level obstructions.
    mat = pack.at(x, z, "office")
    l, b, r, _, _, t, _, _ = style.uv(style.tile(style.GRANITE))
    for poly in rings(g):
        poly = orient(poly, sign=1)
        for ring in (poly.exterior, *poly.interiors):
            pts = list(ring.coords)
            for a, e in zip(pts, pts[1:]):
                w = hypot(e[0] - a[0], e[1] - a[1])
                if w < 0.02:
                    continue
                slices = max(1, round(w / 6.4))

                def p(q, y):
                    s = q / slices
                    return a[0] + s * (e[0] - a[0]), y, a[1] + s * (e[1] - a[1])

                for j in range(slices):
                    sub = min(1.0, w / (slices * 6.4))
                    u = r - (r - l) * sub
                    mat.quad(
                        p(j, 0),
                        p(j, 1.03),
                        p(j + 1, 1.03),
                        p(j + 1, 0),
                        0x8C918E,
                        (r, b, r, b + (t - b) * 0.266, u, b + (t - b) * 0.266, u, b),
                        shade=(0x818687, 0xB7B8B1, 0xB7B8B1, 0x818687),
                    )


def elevation(pack, g, x, z, i, name, kind, height, n):
    import east_street, river_facades, wenyuan_gate
    import survey_sites

    if wenyuan_gate.elevation(pack, g, x, z, i, name, kind, height, n, _STATS):
        return
    if east_street.elevation(pack, g, x, z, i, name, kind, height, n, _STATS):
        return
    if river_facades.elevation(pack, g, x, z, i, name, kind, height, n):
        return
    g = orient(g, sign=1.0)
    c = list(g.exterior.coords)

    def span(a, b):
        return hypot(b[0] - a[0], b[1] - a[1])

    portal = max(zip(c, c[1:]), key=lambda p: span(*p) * (1.1 if p[1][0] < p[0][0] else 1.0))
    longest = span(*portal)
    mat, row, ink = style.style(i, name, kind)
    split_units = mat == "dorm" and bool(name) and name not in CENTRAL_AIR and name != "硕园6栋"
    key = int(i) * 941 + int(abs(x * 7 + z * 13))
    floor_h = (height + 0.12) / n
    cool = (0xFBFEFC, 0xFBFAFA, 0xFFFDF6, 0xF9FCFF, 0xFBF8ED)[key % 5]
    s = dict(name=name, kind=mat, row=row, level=n, bays=0, ac=0, porch=False)
    for loop in (g.exterior, *g.interiors):
        c = list(loop.coords)
        for e, (a, b) in enumerate(zip(c, c[1:])):
            width = span(a, b)
            if width < 0.02:
                continue
            angle = atan2(b[1] - a[1], b[0] - a[0])
            f = Face(pack, (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, pi - angle, (x, z))
            front = (a, b) == portal and width >= 7
            if front:
                porch(f, i, name, width, mat, row, ink)
                s["porch"] = True
            if i in survey_sites.FACADES:
                continue
            primary = width >= min(longest * 0.58, 21)
            side = (
                width < 2.9
                or (mat == "dorm" and abs(f.c) < 0.55)
                or (mat == "college" and width < 6.65 and not front)
            )
            south = f.c > 0.55 and width > 8
            phase = key + e * 7
            if i in qinyuan_avenue.ROW:
                s["bays"] += qinyuan_avenue.elevation(
                    f, i, width, front, n, floor_h, phase, _LAMPS, textured
                )
                continue
            if qinyuan.walls(i, f, width, front):
                count, units = qinyuan.curved(
                    f, width, n, floor_h, phase, front, split_units, _LAMPS, appliance
                )
                if i in qinyuan.PAIRED:
                    qinyuan.dormer(f, width, height, front)
                s["bays"] += count
                s["curved"] = s.get("curved", 0) + count
                s["ac"] += units
                continue
            if i in qinyuan.PAIRED and side:
                qinyuan.gable(f, width, floor_h, n)
                continue
            step = 3.61 if mat == "dorm" else 4.49 if mat == "college" else 3.97
            step *= 1 + ((key % 9) - 4) * 0.012
            bays = max(1, round(width / step))
            bay = width / bays
            s["bays"] += bays
            for level in range(n):
                y = -0.12 + level * floor_h
                for j in range(bays):
                    cx = bay * (j + 0.5) - width * 0.5
                    entrance = (
                        front and abs(cx) - bay * 0.5 < min(4.3, width * 0.31 + 0.28) and y < 5.28
                    )
                    slot = choose(
                        mat, row, front, side, entrance, primary, south, level, bays, j, phase
                    )
                    if mat == "dorm" and not split_units and slot % 4 == 1:
                        slot -= 1
                    if mat == "dorm" and slot in (7, 11):
                        slot = 15
                    seed = (phase + j * 43 + level * 143) % 97
                    base = tint(cool, 0.958 + (seed % 6) * 0.008)
                    # Ambient soil and a restrained vertical brightness gradient.
                    low = tint(base, 0.74 if not level else 0.99)
                    high = tint(base, 0.97 if level == n - 1 else 1)
                    textured(
                        f, cx, 0, y, bay, floor_h, mat, style.tile(slot), base, (low, low, high, high)
                    )
                    if entrance or side:
                        continue
                    is_glazing = slot % 4 != 3 if mat != "college" else slot != 7
                    if is_glazing and (
                        (level > 0 and (seed % 4 == 0 or (mat == "dorm" and south and seed % 7 == 0)))
                        or (not level and mat == "college" and seed % 3 == 1)
                    ):
                        lit_pane(f, cx, bay, y, floor_h, mat, slot, seed)
                    if split_units and level > 0 and (not south or slot % 4 == 0):
                        if seed % 4 == 1 and 2.72 <= bay <= 5.3:
                            # Balcony side units tuck under the small side light.
                            scale = min(1.0, bay / 3.52)
                            ux = cx + (0.24 * bay if south else 0.23 * bay)
                            appliance(f, ux, y + (0.92 if south else 0.48), scale)
                            s["ac"] += 1
                if width < 5.8 or not level:
                    continue
                skip = front and y < 5.42
                cut = min(4.50, width * 0.31 + 0.5)
                parts = (
                    [(-width / 2 + 0.045, -cut), (cut, width / 2 - 0.045)]
                    if skip
                    else [(-width / 2 + 0.045, width / 2 - 0.045)]
                )
                if mat == "dorm" and south and not side:
                    for l, r in parts:
                        if r - l < 0.18:
                            continue
                        ledge(f, l, r, y + 0.04, 0.462, 0.13, 0xE8E5D9)
                        screen(f, l, r, y + 0.17, 0.245, 0.435, 0xB8B6AB if row != 3 else 0xAD8771)
                        f.panel((r + l) / 2, 0.444, y + 0.408, r - l, 0.052, 0xD4D4C8)
                elif not side and primary and mat != "dorm":
                    for l, r in parts:
                        if r - l < 0.18:
                            continue
                        screen(
                            f,
                            l,
                            r,
                            y + 0.049,
                            0.142,
                            0.251 if mat == "college" else 0.177,
                            0xF3EFE3 if mat == "office" else tint(ink, 1.42),
                        )
            # One vertical fin per bay break, spanning whole floors. These
            # profiles terminate under the roof and above the entrance.
            if mat == "dorm" and south and not side and n >= 2:
                for j in range(bays + 1):
                    px = (j - bays * 0.5) * bay
                    if j in (0, bays):
                        px += 0.082 if j == 0 else -0.082
                    low = 5.405 if front and abs(px) < 4.55 else floor_h + 0.035
                    top = height - 0.34
                    if top <= low + 0.32:
                        continue
                    f.panel(px, 0.357, low, 0.149, top - low, 0xBABBB4, upper=0xE5E1D7)
                    for side_ix in (-1, 1):
                        edge = px + side_ix * 0.0745
                        q, r = (0, 0.357) if side_ix < 0 else (0.357, 0)
                        f.quad((edge, q, low), (edge, r, low), (edge, r, top), (edge, q, top), 0xA7A99F)
                    f.tiletop(px, 0.1785, low, 0.149, 0.357, 0x777C79, down=True)
                    f.tiletop(px, 0.1785, top, 0.149, 0.357, 0xB8BBB1)
    _STATS[i] = s


def lighting():
    skipped = 0
    for f, x, y, w, h, seed in _LAMPS:
        # Group sparse panes in 440 m sectors. Keep the existing per-building
        # glass as the leading vertices so its light pattern is unchanged.
        cx, cz = f.tile
        tile = (int(cx // 440) * 440 + 110, int(cz // 440) * 440 + 110)
        f = Face(f.pack, f.x, f.z, f.angle, tile)
        if len(f.mesh("window").p) % 12:
            skipped += 1
            continue
        base = (0x657B84, 0x75878B, 0x60727A, 0x6B808A, 0x898D87, 0x546B75)[seed % 6]
        f.panel(x, 0.017, y, w, h, tint(base, 0.77), "window", tint(base, 1.14))
    print("Campus glass panels", len(_LAMPS) - skipped, "unaligned skipped", skipped)
    _LAMPS.clear()


def terrace_tiles(batch, poly, y, frame):
    k = len(batch.p) // 3
    batch.floor(poly, y, 0xFDFCF9, 1)
    if len(batch.p) // 3 == k:
        return
    # The reserved paver cell spans a landing. Orient joints to each door.
    p = np.frombuffer(batch.p, np.float32).reshape(-1, 3)[k:]
    uv = np.frombuffer(batch.u, np.float32).reshape(-1, 2)[k:]
    nx, nz, mx, mz = frame
    x = p[:, 0] - mx
    z = p[:, 2] - mz
    l, b, r, _, _, t, _, _ = style.uv(style.tile(style.PAVERS))
    uv[:, 0] = l + (r - l) * np.clip(0.5 + (x * nz - z * nx) / 10.4, 0, 1)
    uv[:, 1] = b + (t - b) * np.clip(1.0 - (x * nx + z * nz) / 4.35, 0, 1)


def paths(pack, data, drive):
    lighting()
    signs = {q[0]: q for q in data["signs"] if q[7] == "campus"}
    islands = []
    # Preserve the lanes, water, court markings, trees and retaining walls.
    islands.extend(Point(x, z).buffer(r + 0.21, quad_segs=4) for x, z, r in data["trees"])
    islands.extend(Point(x, z).buffer(0.21, quad_segs=4) for x, z, *_ in data["lamps"])
    islands.extend(Polygon(p).buffer(0.065) for _, _, p, _, inside in data["buildings"] if inside)
    islands.extend(Polygon(p).buffer(0.07) for p, h, b in data["obstacles"] if b < 0.24 and h > 0.23)
    islands.extend(Polygon(p).buffer(0.03) for _, p in data["fields"])
    islands.extend(Polygon(p).buffer(0.23) for p in data["water"])
    islands.extend(Polygon(p).boundary.buffer(0.07) for p in data["campus"])
    idx = STRtree(islands)
    walks = []
    landings = []
    for i, link in style.LINKS.items():
        name = link["name"]
        route = LineString(link["line"])
        body = route.buffer(link["radius"], cap_style="square", join_style="mitre", mitre_limit=1.8)
        walks.append(body)
        if not name:
            continue
        if name not in signs:
            raise ValueError("Missing mapped entrance " + name)
        _, x, _, z, w, _, yaw, *_ = signs[name]
        nx, nz = -sin(yaw), cos(yaw)
        mx = x - 0.67 * nx
        mz = z - 0.67 * nz
        left = link["line"][0][0] - mx
        south = link["line"][0][1] - mz
        if abs(left * nx + south * nz - 2.65) > 0.7:
            raise ValueError("Check the path at " + name)

        def pt(u, v):
            return mx + u * nz + v * nx, mz - u * nx + v * nz

        half = min(5.06, w * 0.5 + 0.84)
        apron = Polygon(
            [
                pt(u, v)
                for u, v in [
                    (-half, 0),
                    (half, 0),
                    (half, 3.77),
                    (half - 0.37, 4.14),
                    (-half + 0.37, 4.14),
                    (-half, 3.77),
                ]
            ]
        )
        landings.append((apron, (nx, nz, mx, mz)))
        walks.append(apron)
    mask = drive.buffer(0.02)

    def clip(g):
        pts = idx.query(g, predicate="intersects")
        if len(pts):
            g = g.difference(unary_union([islands[j] for j in pts]))
        return set_precision(g.difference(mask).buffer(0).simplify(0.002), 1 / 1024)

    area = unary_union(walks).simplify(0.012)
    # The original road lies at .046, sidewalk at .023, and the actual
    # walking surface at .055. No physical level boundary is introduced.
    for part in rings(area):
        cleaned = clip(part)
        if cleaned.is_empty:
            continue
        pack.batch("paving").floor(cleaned, 0.034, 0xDFDDD2, 4.45)
        border = cleaned.difference(cleaned.buffer(-0.11, quad_segs=2, join_style="mitre"))
        pack.batch("solid").floor(set_precision(border.simplify(0.002), 1 / 1024), 0.037, 0xADAEA5)
    for apron, frame in landings:
        _, _, x, z = frame
        terrace_tiles(pack.at(x, z, "college"), clip(apron.buffer(-0.154)), 0.039, frame)
    print("Campus elevations", len(_STATS), "walks", len(style.LINKS), "address plates", len(landings))
