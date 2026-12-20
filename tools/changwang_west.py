"""The two flat-roofed runs of shops around Wenyuan 17.

The university map names the street, and shows its corner and the two end
pavilions. The shop units here are generic. Tenancies on the map can change.
"""

from math import pi
from shapely.geometry import box, Polygon
from shapely.ops import unary_union
from survey_frame import Frame, move_fixtures


def arcade(f, n, pitch, depth, two, offset=0):
    w = n * pitch
    h = 7.24 if two else 4.68
    f.mass(0, 0, w, depth, -0.11, h, 0xDDDBD3)
    f.box(0, 0, w + 0.39, depth + 0.37, h - 0.21, h + 0.14, 0x9D5C45, block=True)
    f.box(0, 0, w + 0.21, depth + 0.17, h + 0.14, h + 0.25, 0xE9E8E0)
    f.box(0, 0, w - 0.47, depth - 0.57, h + 0.25, h + 0.28, 0xC8C6C3)
    z = depth / 2
    for j in range(n):
        x = (j + 0.5 - n / 2) * pitch
        c = [0x355372, 0x985043, 0x465B54, 0x866349][(j + offset) % 4]
        f.pane(x, z, pitch - 0.49, 0.18, 3.1, 0x305168, deep=True, bars=3)
        f.box(x, z + 0.153, 0.052, 0.068, 0.15, 2.52, 0xB4B3AF)
        for side in (-1, 1):
            f.box(x + side * 0.15, z + 0.219, 0.043, 0.082, 0.89, 1.78, 0xE6D8AC, "metal")
        f.box(x - pitch * 0.5 + 0.13, z + 0.17, 0.31, 0.43, -0.04, 3.99, 0x8F6653, block=True)
        f.box(x, z + 0.31, pitch - 0.23, 0.57, 3.12, 3.92, c)
        f.box(x, z + 0.43, pitch - 0.17, 0.93, 3.91, 4.04, 0xD9CABC)
        for side in (-1, 1):
            f.box(x + side * pitch * 0.41, z + 0.61, 0.083, 0.06, 3.19, 3.84, 0xF1CA89)
        if two:
            f.pane(x, z, pitch - 0.65, 4.46, 6.48, 0x527CA0, deep=True, bars=3)
            f.box(x, z + 0.11, pitch - 0.26, 0.38, 4.21, 4.44, 0xB9BBB8)
        if j % 3 == 1:
            f.box(x, -0.24, 1.43, 1.02, h + 0.26, h + 0.83, 0x979C9A)
            for k in range(5):
                f.box(x, -0.24 + (k - 2) * 0.15, 1.27, 0.065, h + 0.83, h + 0.86, 0x506675)
    f.box(w * 0.5 - 0.12, z + 0.17, 0.3, 0.43, -0.04, 3.99, 0x8F6653, block=True)


def bake(pack, data, roads):
    north = Frame(pack, data, -3034.0, 91.57, 0.069)
    name = "长望西街"
    arcade(north.wing(-44.5, 0), 3, 5.0, 10.0, True)
    arcade(north.wing(-20.5, -0.4), 8, 4.125, 8.15, False, 2)
    arcade(north.wing(4.0, 0), 4, 4.0, 9.5, True)
    arcade(north.wing(26.0, -0.44), 7, 4.0, 8.0, False)
    arcade(north.wing(46.0, 0.0), 2, 6.0, 10.0, True)
    north.box(4.0, 5.63, 12.0, 2.03, 4.04, 4.23, 0x5B666D, "metal", block=True)
    north.box(4.0, 6.43, 9.23, 0.31, 4.16, 5.72, 0x223E53)
    north.sign(name, 4.0, 6.605, 4.94, 8.88, 1.46)
    north.pin(name, 4.0, 7.09)
    footprint = north.register("lane-west-north", name, 7.52)
    west = Frame(pack, data, -3094.45, 123.33, 0.117 - pi / 2)
    arcade(west, 5, 4.08, 7.5, True, 3)
    west.box(0, 4.22, 7.61, 0.24, 3.05, 4.23, 0x1D425F)
    west.sign(name, 0, 4.35, 3.65, 7.4, 1.10)
    return_run = west.register("lane-west-side", name + "侧楼", 7.52)
    for u in (-21.0, 26.0):
        north.slab(u, 5.02, 30.0, 3.21, 0.078)
    # The footway follows the inside of the service road rather than cutting
    # through Wenyuan. Both ends have a walk back to the existing road graph.
    corner = north.xy(-53.4, 7.09)
    top = [corner, north.xy(4.0, 7.09), north.xy(52.6, 7.09), (-2982.0, 111.23)]
    side = [corner, (-3087.16, 105.0), west.xy(0.0, 6.42), west.xy(-11.0, 6.42), (-3084.0, 141.52)]
    root = Frame(pack, data, 0.0, 0.0, 0.0)
    root.path("access-changwang-north", top, 2.5, height=0.088)
    root.path("access-changwang-turn", side, 2.58, height=0.088)
    edge = unary_union([footprint, return_run, *root.paths]).buffer(0.77)
    limit = box(-3113, 78, -2955, 149)
    spare = unary_union(
        [
            edge.buffer(1.17),
            roads.intersection(limit).buffer(1.16),
            *(Polygon(p).buffer(1.33) for _, _, p, *_ in data["buildings"] if Polygon(p).intersects(limit)),
        ]
    )
    verges = [north.xy(x, -7.16) for x in range(-48, 52, 3)]
    verges.extend(west.xy(u, -5.35) for u in range(-9, 7, 3))
    move_fixtures(pack, data, edge, spare, verges, "Changwang West")
