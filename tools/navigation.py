"""Prepare the compact runtime collision and circulation data shared by UE and tests."""

from pathlib import Path
import json
import math
import struct

root = Path(__file__).resolve().parents[1]


def oufang_walks(data):
    """Link the paved forecourt to the two streets and the raised west door."""
    ring = next((p for _, _, p, key, _ in data["buildings"] if key == "1114839562"), None)
    if not ring:
        return []
    # The west facade in oufang_facade.py starts at the second OSM vertex.
    # Along this wall +u points towards Mingde and +d towards the pond.
    x, z = ring[1]
    dx, dz = x - ring[0][0], z - ring[0][1]
    length = math.hypot(dx, dz)
    c, s = dx / length, dz / length

    def point(u, d):
        return [x + c * u - s * d, z + s * u + c * d]

    top = point(14.68, 3.295)
    if not any(math.dist(top, row[:2]) < 0.01 for row in data.get("siteFloors", [])):
        return []  # Earlier maps have no surveyed stair and ramp.

    def path(key, width, *points, kind="footway"):
        return [width, "", kind, [point(*q) for q in points], key]

    # The crosswalk lies between the two planters and the pond. Use the
    # square landing to turn onto the ramp, keeping both rails clear.
    return [
        path("oufang-court", 2.6, (-28.65, 13.2), (8.52, 13.2), (28.8, 13.2), (28.8, 3.295)),
        path(
            "oufang-steps", 3.2, (8.52, 13.2), (8.52, 5.51), (8.52, 1.36), (8.52, 0.545), kind="steps"
        ),
        path(
            "oufang-ramp",
            1.6,
            (8.52, 1.36),
            (13.66, 1.36),
            (13.66, 3.295),
            (24.78, 3.295),
            (28.8, 3.295),
            (30.0, 3.295),
        ),
        path("oufang-south", 2.0, (30.0, 3.295), (32.0, 8.64), (103.2, 8.64)),
    ]


def changwang_walks(data):
    """Join both flights of the east court to the road beside the garden."""
    ring = next((p for _, _, p, key, _ in data["buildings"] if key == "1114839561"), None)
    if not ring or len(ring) < 5:
        return []
    # changwang.py inserts the four corners of the open court. Earlier
    # footprints have a solid wall here and must not gain indoor routes.
    south, north = ring[1], ring[4]
    span = math.dist(south, north)
    if abs(span - 19.10) > 0.02 or abs(math.dist(south, ring[2]) - 18.90) > 0.02:
        return []
    x, z = (south[0] + north[0]) / 2, (south[1] + north[1]) / 2
    c, s = (north[0] - south[0]) / span, (north[1] - south[1]) / span

    def point(u, d):
        return [x + c * u - s * d, z + s * u + c * d]

    def steps(key, width, *points):
        return [width, "", "steps", [point(*q) for q in points], key]

    paths = [
        steps("changwang-court", 3.2, (0, 14.82), (0, 2.0), (0, -5.2), (0, -6.835)),
        steps("changwang-landing", 2.4, (0, -14.545), (0, -17.94)),
    ]
    # Centre the turn in the narrow passage between each rail and wall.
    for side, key in ((-1, "south"), (1, "north")):
        turn = side * 8.989
        paths.append(
            steps("changwang-" + key, 1.0, (0, -6.835), (turn, -6.835), (turn, -14.545), (0, -14.545))
        )
    # Street-to-destination shortcuts can approach the three front risers
    # from either side of the central aisle. Tag their entire width.
    paths.append(steps("changwang-entrance", 1.26, (-8.75, 0.94), (0, 0.94), (8.75, 0.94)))
    return paths


def solid_outlines(campus, transit):
    # 旧存档按下标记录损坏的物件。新立面和小屋要接在堤岸护栏后，不能插到原有建筑之间。
    skip = set(campus.get("noCollision", []))
    cores = campus.get("buildingCores", {})
    solids = [
        cores.get(key, [ring, height, -0.1])
        for _, height, ring, key, _ in campus["buildings"]
        if key not in skip
    ]
    solids.extend(campus["obstacles"])
    solids.extend(transit.get("obstacles", []))
    solids.extend(campus.get("facadeSolids", []))
    solids.extend(rail_outlines(campus.get("waterRails", [])))
    solids.extend(campus.get("siteSolids", []))
    return solids


def rail_outlines(rails):
    for x, z, end_x, end_z, raised in rails:
        size = math.hypot(end_x - x, end_z - z)
        if size < 0.005:
            continue
        u, v = (end_x - x) / size, (end_z - z) / size
        outer = 0.112 if raised else 0.093
        ring = [
            [x + u * along - v * side, z + v * along + u * side]
            for along, side in (
                (-0.052, -outer),
                (size + 0.052, -outer),
                (size + 0.052, outer),
                (-0.052, outer),
            )
        ]
        yield [ring, 1.22 if raised else 1.14, -0.17 if raised else -0.49]


def fixture_circles(campus, transit):
    # 底座按原始树木、路灯编号对齐。藕舫园补栽的树在最后追加。
    circles = campus["circles"] + transit.get("circles", [])
    bases = campus.get("fixtureBases", {})
    for key in ("trees", "lamps"):
        heights = bases.get(key, {})
        for index, row in enumerate(campus[key]):
            base = heights.get(str(index), 0.0)
            x, z = row[:2]
            radius, height = (row[2], 3.65) if key == "trees" else (0.105, 7.54 * row[3])
            circles.append([x, z, radius, base + height, base])
    circles.extend(campus.get("lotusTrees", []))
    circles.extend(campus.get("surveyTrees", []))
    return circles


def walk_network(campus):
    return (
        campus["roads"]
        + oufang_walks(campus)
        + campus.get("lotusPaths", [])
        + changwang_walks(campus)
        + campus.get("shopPaths", [])
        + campus.get("landmarkPaths", [])
    )


class RouteWriter:
    """按 City::load 的顺序写 routes.dat。长度用小端 uint32，坐标单位为米。"""

    def __init__(self):
        self.data = bytearray(b"NL13")

    def integer(self, value):
        self.data.extend(struct.pack("<I", int(value)))

    def floats(self, *values):
        self.data.extend(struct.pack(f"<{len(values)}f", *values))

    def points(self, points):
        self.integer(len(points))
        for x, z, *_ in points:
            self.floats(x, z)

    def rows(self, rows):
        self.integer(len(rows))
        for row in rows:
            self.floats(*row)

    def text(self, value):
        encoded = value.encode("utf8")
        self.integer(len(encoded))
        self.data.extend(encoded)

    def ground(self, campus, outlines, circles, floors):
        self.integer(len(outlines))
        for boundary, top, base in outlines:
            self.points(boundary)
            self.floats(top, base)
        self.rows(circles)
        self.integer(len(campus["water"]))
        for shore in campus["water"]:
            self.points(shore)
        self.integer(len(campus["fields"]))
        for _, boundary in campus["fields"]:
            self.points(boundary)
        self.rows(campus["tunnels"])
        self.integer(len(campus["steps"]))
        for boundary, height in campus["steps"]:
            self.points(boundary)
            self.floats(height)
        self.rows(floors)

    def streets(self, roads, labels):
        self.integer(len(roads))
        for width, name, kind, path, identifier in roads:
            self.points(path)
            self.floats(width)
            self.text(name)
            self.text(kind)
            self.text(identifier)
        self.integer(len(labels))
        for name, x, z, kind, yaw in labels:
            self.text(name)
            self.floats(x, z, yaw)
            self.text(kind)

    def metro(self, transit):
        self.points(transit.get("route", []))
        stations = transit.get("stations", [])
        self.integer(len(stations))
        for stop in stations:
            self.text(stop["name"])
            self.floats(stop["x"], stop["z"], stop["yaw"], stop["distance"])
        for key in ("walk", "returnWalk", "xieWalk", "xieReturnWalk"):
            self.rows(transit.get(key, []))

    def profiles(self, profiles):
        # NL13 在 NL12 末尾追加实测坡度，只有主路带两侧衔接面。
        types = {"stairs": 1, "drive": 2, "avenue": 3}
        self.integer(len(profiles))
        for profile in profiles:
            self.integer(profile["index"])
            self.integer(types[profile["type"]])
            self.rows(profile["samples"])
            if profile["type"] == "avenue":
                self.rows(profile["aprons"])


def bake(directory=root / "Play/assets"):
    campus = json.loads((directory / "campus.json").read_text(encoding="utf8"))
    optional = directory / "transit.json"
    transit = json.loads(optional.read_text(encoding="utf8")) if optional.exists() else {}
    outlines = solid_outlines(campus, transit)
    circles = fixture_circles(campus, transit)
    floors = transit.get("floors", []) + campus.get("siteFloors", [])

    writer = RouteWriter()
    writer.ground(campus, outlines, circles, floors)
    writer.streets(walk_network(campus), campus["pois"])
    writer.metro(transit)
    writer.profiles(campus.get("profiles", []))
    (directory / "routes.dat").write_bytes(writer.data)
    print(
        f"Runtime map {len(writer.data)} bytes. {len(outlines)} solid outlines, "
        f"{len(circles)} cylinders, {len(floors)} station floors."
    )


if __name__ == "__main__":
    bake()
