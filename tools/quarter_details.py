"""Roof silhouettes from the campus atlas and two freestanding shops.

Keep these contacts at the end of the bake. Earlier contacts have persistent
indices in saved games. Both shop shells already have their own collisions,
including a passage under the second floor of the Wenyuan service building.
"""
from math import cos, dist, pi, sin
from random import Random

from shapely import STRtree
from shapely.geometry import Polygon, LineString, Point

import qinyuan_lane as lane
import survey_sites
import wenyuan_gate as west
from geometry import pair, cross, sub
from street_detail import Face
from survey_frame import contact


def lerp(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def pitched(pack, data, body, h, red):
    # The first hall is a trapezium. Interpolate between real eaves instead
    # of projecting a rectangle beyond its west wall.
    outline = body.buffer(0.575 if red else 0.141, join_style="mitre")
    a, b, _, width = next(e for e in lane._faces(outline) if cos(e[2]) > 0.9)
    c, d = sorted((p for p in list(outline.exterior.coords)[:-1] if p not in (a, b)), key=lambda p: dist(a, p))
    foot = h + 0.048
    rise = 2.18 if red else 0.76
    ridge = [pair(lerp(p, q, 0.5), foot + rise) for p, q in [(a, c), (b, d)]]
    main = pack.at(*body.centroid.coords[0], "solid")
    steel = pack.at(*body.centroid.coords[0], "metal")
    edge = 0xB65342 if red else 0xA0C2D2
    for side, (l, r) in enumerate(((a, b), (c, d))):
        eave = [pair(l, foot), pair(r, foot)]
        surf = [*eave, ridge[1], ridge[0]]
        if cross(sub(surf[1], surf[0]), sub(surf[2], surf[0]))[1] < 0:
            surf.reverse()
        main.quad(*surf, (0xB64D3E, 0xBF5643)[side] if red else (0x77A7C3, 0x7EB5D1)[side])
        steel.rod(*eave, 0.089, 0x8C443C if red else 0xD2D5D1, sides=6)
        count = round(width / (1.11 if red else 1.31))
        for j in range(count + 1):
            t = j / count
            steel.rod(lerp(*eave, t), lerp(*ridge, t), 0.029, edge, sides=5)
        # Approximate the slope in six strips for the walk/land/raycast queries.
        section = (l, r)
        for j in range(1, 7):
            inner = [lerp(p, (q[0], q[2]), j / 6) for p, q in zip((l, r), ridge)]
            strip = Polygon([*section, *reversed(inner)])
            data["siteSolids"].append(contact(strip, foot - 0.12, foot + rise * j / 6))
            section = inner
    for i, (p, q) in enumerate(((a, c), (d, b))):
        main.tri(pair(p, foot), pair(q, foot), ridge[i], 0xE9E2D5)
        for end in (p, q):
            steel.rod(pair(end, foot), ridge[i], 0.086, 0xECEAE2, sides=6)
    steel.rod(*ridge, 0.135, 0xD18A6A if red else 0xD5E1E4, sides=7)


def landings(pack, data, body, h):
    a, b, angle, width = next(e for e in lane._faces(body) if cos(e[2]) > 0.9)
    f = Face(pack, *lerp(a, b, 0.5), pi - angle)
    # One of the two red stair heads continues the existing ground-floor riser.
    # Its companion sits within the roof, without closing any existing windows.
    top = h + 1.835
    for index, x in enumerate((width * 0.5 - 9.08, 9.08 - width * 0.5)):
        d = -1.128 if not index else -2.36
        if index:
            f.box(x, d, h - 0.12, 5.88, 4.42, 1.99, lane.OXIDE)
            for offset in (-1.3, 0, 1.3):
                f.box(x + offset, d + 2.215, h + 0.55, 0.98, 0.04, 0.78, 0x476176, "window")
        f.box(x, d, top, 6.16, 4.68, 0.145, 0xEEEAE3)
        f.tiletop(x, d, top + 0.15, 5.78, 4.33, 0xC9C9BF)
        data["siteSolids"].append(contact(lane._box(f, x, d, 6.16, 4.68), h - 0.06, top + 0.15))


def west_caps(pack):
    # Wenyuan's taller stair heads have open white frames. The low red
    # canopies fit inside the existing frames and their collision boxes.
    for code, obj in survey_sites.SITES.items():
        if not obj["name"].startswith(("文园", "文苑")):
            continue
        caps = [(Polygon(p), high) for p, high, low in survey_sites.contacts(code)
                if low == obj["h"] and high > obj["h"] + 4.0]
        if len(caps) != 2:
            raise ValueError("Check both stair heads on " + obj["name"])
        for frame, top in caps:
            roof = frame.buffer(-0.213, join_style="mitre")
            mesh = pack.at(*frame.centroid.coords[0], "solid")
            mesh.walls(roof, top - 0.34, top - 0.235, 0x803B36)
            mesh.floor(roof, top - 0.235, 0xB44737)
            for j in range(1, 6):
                a, b, c, d = list(roof.exterior.coords)[:-1]
                p = pair(lerp(a, b, j / 6), top - 0.233)
                q = pair(lerp(d, c, j / 6), top - 0.233)
                mesh.rod(p, q, 0.018, 0xC5664C, sides=4)


def register_shops(pack, data):
    f = Face(pack, *west.WING)

    def plan(*points):
        return [[round(x, 4), round(z, 4)] for u, v in points for x, _, z in [f.p(u, v, 0)]]

    def record(label, height, ring, key, pieces):
        data["buildings"].append([label, height, ring, key, 1])
        data["noCollision"].append(key)
        data["surveyPlans"][key] = pieces

    parts = [plan((l, a), (r, a), (r, b), (l, b)) for l, r, a, b in west.GROUND_WINGS]
    outline = plan((0, -29), (8.42, -29), (8.42, -10.27), (west.LENGTH, -10.27), (west.LENGTH, 0), (0, 0))
    record("滨江服务楼", 8.66, outline, "wenyuan-service", parts)
    passage = (west.LEFT + west.RIGHT) / 2
    x, _, z = f.p(passage, 4.5, 0.0)
    data["pois"].append(["滨江服务楼", round(x, 2), round(z, 2), "building", west.WING[-1]])
    f.box(passage, 0.822, 7.76, 6.16, 0.171, 0.998, 0x395869)
    x, y, z = f.p(passage, 0.93, 8.26)
    data["signs"].append(["滨江服务楼", round(x, 3), y, round(z, 3), 6.07, 0.94, west.WING[-1], "campus", ""])
    shop = data["wangxiShop"]
    record("德克士小屋", 5.2, shop, "wangxi-shop", [shop])


def residential_gardens(pack, data, roads):
    """Small groups by the ends of the Wenyuan lawns, clear of doors and paths."""
    avoid = [roads]
    avoid.extend(Polygon(p) for _, _, p, *_ in data["buildings"])
    avoid.extend(Polygon(p) for _, p in data["fields"])
    avoid.extend(Polygon(p) for p in data["water"])
    avoid.extend(Polygon(p) for p, _ in data["steps"])
    for group in ("facadeSolids", "siteSolids", "obstacles"):
        avoid.extend(Polygon(p) for p, h, b in data[group] if b < 3.65)
    for group in ("landmarkPaths", "shopPaths"):
        avoid.extend(LineString(p).buffer(w / 2) for w, _, _, p, _ in data[group])
    avoid.extend(Point(x, z).buffer(2.1) for _, x, z, *_ in data["pois"])
    avoid.extend(Point(x, z).buffer(2.0) for _, x, y, z, *_ in data["signs"] if y < 6.0)
    for group in ("trees", "lamps", "circles", "surveyTrees"):
        avoid.extend(Point(x, z).buffer(1.3) for x, z, *_ in data[group] if -3210 < x < -2750 and z < 620)
    mask = STRtree(avoid)
    planted = []
    rng = Random(9421)
    for entry in survey_sites.SITES.values():
        if not entry["name"].startswith(("文园", "文苑")):
            continue
        local = survey_sites.projector(entry)
        x, z = entry["anchor"]
        c, s = cos(entry["yaw"]), sin(entry["yaw"])
        half = max(abs((u-x)*c + (v-z)*s) for u, v in entry["ring"])
        depth = max(abs((u-x)*s - (v-z)*c) for u, v in entry["ring"])
        for side in (-1, 1):
            for hand in (-1, 1):
                for j in range(min(4, round((half - 6) / 6.0))):
                    u = hand * (half - 1.74 - j * 6.05)
                    v = side * (depth + rng.uniform(4.9, 7.82))
                    pos = local(u, v)
                    if len(mask.query(Point(pos), predicate="dwithin", distance=2.71)):
                        continue
                    if any(dist(pos, other) < 5.1 for other in planted):
                        continue
                    planted.append(pos)
                    x, z = pos
                    small = j % 2
                    tree = "osmanthus" if small else rng.choice(["plane0", "plane1"])
                    size = rng.uniform(0.69, 0.92)
                    tint = rng.choice([0xE4ECBA, 0xC5DE97, 0xFCDC87, 0xB8DFA1, 0xE6E8B9])
                    pack.place(tree, x, 0.04, z, rng.random()*6.28, size*.91, size, size*.91, tint)
                    data["surveyTrees"].append([round(x, 3), round(z, 3), round((.15 if small else .237)*size, 3), 3.65, 0.0])
                    for t in (-1.1, 0.13, 1.3):
                        a, b = local(u+t, v-0.96*side)
                        pack.place("shrub", a, 0.044, b, t, 0.81, 0.56, 0.75)
    print(f"Wenyuan residential gardens: {len(planted)} trees")


def bake(pack, data, roads):
    for name, height, outline, code, _ in data["buildings"]:
        if code not in lane.SITE:
            continue
        body = Polygon(outline)
        pitched(pack, data, body, height, code == lane.NEAR)
        if code != lane.NEAR:
            landings(pack, data, body, height)
    west_caps(pack)
    register_shops(pack, data)
    residential_gardens(pack, data, roads)
