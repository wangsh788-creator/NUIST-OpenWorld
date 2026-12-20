"""Doorways and map labels that depend on the finished campus geometry."""

from math import atan2, dist, pi, radians
from shapely.geometry import Polygon, Point, LineString, box
from shapely.ops import unary_union
from shapely.geometry.polygon import orient

from survey_frame import Frame, move_fixtures

# The coordinate pairs are the midpoints of the south ranges in yifu.py.
ACADEMIES = (
    ("1114843831", "学科1号楼", -2524.241, 389.553),
    ("1114843832", "学科2号楼", -2502.724, 473.001),
    ("862959367", "学科3号楼", -2594.996, 441.003),
)
# Public numbering runs east across the south row, then across the north.
VALLEY = ("1424945039", "1424945037", "1424945036", "1424945040", "1316305740", "1424945038")
SIGN_ENTRIES = ("教职工活动中心", "风云剧场", "基嘉楼", "明远楼", "启明楼", "阅江楼", "东苑集装箱美食街")


def _university(root, blocks):
    for key, name, x, z in ACADEMIES:
        blocks[key][0] = name
        g = root.site(x, z, -radians(7.5))
        g.door(0, 0.05, name, width=5.3, tall=3.44)
        for side in (-1, 1):
            u = side * 3.38
            g.box(u, 0.32, 0.48, 0.68, 0, 3.99, 0xC5AA87, block=True)
            g.box(u, 0.35, 0.62, 0.73, 0.06, 0.58, 0x897B71)
            g.box(u, 0.35, 0.66, 0.73, 3.61, 3.95, 0xEBDBC2)
            g.box(u, 0.73, 0.181, 0.16, 1.95, 2.72, 0x364654, "metal")
            g.box(u, 0.832, 0.112, 0.064, 2.05, 2.63, 0xF6DCA2)
        g.box(0, 2.3, 7.79, 0.16, 3.84, 4.12, 0xE1CFB8)
        g.box(0, 2.25, 6.12, 0.36, 5.08, 5.24, 0xD1C1AB)
        root.data["siteSolids"].extend(g.physical)

    # The playable entrance on the fourth wing remains named 逸夫楼.
    root.site(-2595.32, 508.67, -radians(7.5)).pin("学科4号楼", 18.58, -46.28, pi)
    root.site(-2808.85, 687.26, -radians(29.87)).pin("临江楼", 23.575, -4.7, pi)
    root.site(-1537.68, 210.79, -radians(7.956)).pin("气象楼", 0, 27.0)

    name = "沁园24栋"
    blocks["862952696"][0] = name
    g = root.site(-2030.625, 359.23, -0.1774401)
    g.box(0, 2.159, 7.89, 0.207, 4.07, 5.22, 0x203F53, block=True)
    g.sign(name, 0, 2.27, 4.65, 7.76, 1.11)
    g.pin(name, 0, 3.6)
    root.data["siteSolids"].extend(g.physical)


def _valley(root, blocks):
    for i, key in enumerate(VALLEY, 1):
        row = blocks[key]
        name = f"气象谷{i}号楼"
        if i != 5:
            row[0] = name
        loop = list(orient(Polygon(row[2]), sign=1.0).exterior.coords)
        left, right = max(zip(loop, loop[1:]), key=lambda segment: dist(*segment))
        yaw = atan2(right[1] - left[1], right[0] - left[0]) + pi
        door = root.site((left[0] + right[0]) / 2, (left[1] + right[1]) / 2, yaw)
        door.pin(name, 0, 2.35 if i in (4, 5) else 4.3)
        if i == 5:
            door.pin("气象谷美食城", 6, 2.35)


# Short lateral walks connect each front door to the adjacent north-south
# roads. The six valley branches stay outside the staffed campus fence.
PATHS = {
    "number-one": [(-2554.36, 401.18), (-2523.04, 396.75), (-2473.4, 390.47)],
    "first-door": [(-2523.76, 393.22), (-2523.04, 396.75)],
    "number-two": [(-2541.0, 492.41), (-2500.84, 487.27), (-2461.96, 482.08)],
    "second-door": [(-2502.24, 476.67), (-2500.84, 487.27)],
    "number-three": [(-2655.16, 463.88), (-2593.24, 454.1), (-2547.78, 448.22)],
    "third-door": [(-2594.51, 444.67), (-2593.24, 454.1)],
    "fourth-door": [(-2582.94, 460.36), (-2584.07, 452.91)],
    "by-theatre": [(-2063.4, 370.11), (-2029.31, 364.01), (-1994.51, 358.33)],
    "theatre-dorm": [(-2029.99, 362.77), (-2029.31, 364.01)],
    "valley-one": [(-2027.54, 573.41), (-1985.31, 567.03), (-1990.55, 514.38)],
    "valley-two": [(-1934.05, 545.07), (-1892.73, 531.64)],
    "valley-three": [(-1851.26, 509.67), (-1813.91, 494.36), (-1803.5, 491.8)],
    "valley-four": [(-2015.63, 463.34), (-1983.02, 459.8), (-1973.2, 504.91)],
    "valley-five": [(-1932.26, 452.07), (-1926.32, 451.25), (-1878.41, 444.62)],
    "valley-six": [(-1809.74, 410.73), (-1837.34, 416.18), (-1831.1, 459.67)],
}


def _walks(root, roads):
    paving = []
    for key, coords in PATHS.items():
        width = 3.63 if key.startswith("number-") or key == "by-theatre" else 2.77
        g = root.site(*coords[0])
        if key.startswith("valley-"):
            origin = coords[0]
            yaw = next(r[-1] for r in root.data["pois"] if dist(r[1:3], origin) < 0.1)
            if key == "valley-five":
                origin = coords[1]
            g = root.site(*origin, yaw)
            depth = 3.88 if key in ("valley-four", "valley-five") else 6.2
            g.slab(0, 1.48 - depth * 0.5, 12.7, depth, 0.085, 0xBEBCB6)
            paving.append(g.rect(0, 1.48 - depth * 0.5, 12.7, depth))
        tile = root.path("access-" + key, coords, width, height=0.087 if key.endswith("door") else 0.086)
        paving.append(tile)
        g.batch("slabs").floor(tile.buffer(0.23).difference(tile), 0.081, 0x90938C, 3.0)
    for _, _, x, z in ACADEMIES:
        g = root.site(x, z, -radians(7.5))
        g.slab(0, 3.77, 12.33, 7.3, 0.083, 0xC6C4BB)
        paving.append(g.rect(0, 3.77, 12.33, 7.3))
        for side in (-1, 1):
            g.slab(5.74 * side, 3.73, 0.29, 7.21, 0.092, 0x858991)
            g.slab(4.62 * side, 3.73, 0.096, 7.21, 0.092, 0xA5998B)
    clear = unary_union(paving).buffer(0.61)
    area = box(-2680, 303, -1760, 611)
    blocks = [
        Polygon(points).buffer(2.0)
        for _, _, points, *_ in root.data["buildings"]
        if area.intersects(Polygon(points))
    ]
    mask = unary_union(
        [
            clear.buffer(0.89),
            *blocks,
            roads.intersection(area).buffer(0.68),
            *(LineString(p).buffer(w / 2 + 1.0) for w, _, _, p, _ in root.data["landmarkPaths"]),
            *(Point(x, z).buffer(3.1) for n, x, z, *_ in root.data["pois"] if area.contains(Point(x, z))),
            *(Polygon(q).buffer(1.0) for q in root.data["water"]),
        ]
    )
    verges = [
        (x, z)
        for x0, z0, x1, z1 in [(-2649, 375, -2467, 497), (-2060, 352, -1997, 371), (-2063, 414, -1805, 554)]
        for x in range(x0, x1, 3)
        for z in range(z0, z1, 3)
    ]
    move_fixtures(root.pack, root.data, clear, mask, verges, "Academic doors and valley courts")


def bake(pack, data, roads):
    root = Frame(pack, data, 0, 0, 0)
    blocks = {r[3]: r for r in data["buildings"]}
    _university(root, blocks)
    _valley(root, blocks)
    for name, x, _, z, _, _, yaw, *_ in data["signs"]:
        if name in SIGN_ENTRIES:
            root.site(x, z, yaw).pin(name, 0, 2.91)
    from feng_layout import SITE

    root.pin("风云足球场", *SITE.xy(-0.45, 0.33), SITE.yaw, "sport")
    _walks(root, roads)
