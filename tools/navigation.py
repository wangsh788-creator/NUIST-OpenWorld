"""Prepare the compact runtime collision and circulation data shared by UE and tests."""

from pathlib import Path
import struct, math, json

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


def bake(directory=root / "Play/assets"):
    d = json.loads((directory / "campus.json").read_text(encoding="utf8"))
    t = (
        json.loads((directory / "transit.json").read_text(encoding="utf8"))
        if (directory / "transit.json").exists()
        else {}
    )
    out = bytearray(b"NL13")

    def num(x):
        out.extend(struct.pack("<I", int(x)))

    def fl(*v):
        out.extend(struct.pack("<%df" % len(v), *v))

    def pts(p):
        num(len(p))
        for v in p:
            fl(v[0], v[1])

    def text(s):
        a = s.encode("utf8")
        num(len(a))
        out.extend(a)

    polys = []
    skip = d.get("noCollision", [])
    for name, h, p, i, inside in d["buildings"]:
        if i not in skip:
            polys.append([p, h, -0.1])
    polys += d["obstacles"] + t.get("obstacles", [])
    polys += d.get("facadeSolids", [])
    # Keep surveyed building, doorway and station block indices intact.
    # Waterfront rails reuse existing solid outlines and NL13 contact queries.
    for x, z, X, Z, kind in d.get("waterRails", []):
        size = math.hypot(X - x, Z - z)
        if size < 0.005:
            continue
        u, v = (X - x) / size, (Z - z) / size
        outer = 0.112 if kind else 0.093
        ring = [
            [x + u * s - v * t, z + v * s + u * t]
            for s, t in (
                (-0.052, -outer),
                (size + 0.052, -outer),
                (size + 0.052, outer),
                (-0.052, outer),
            )
        ]
        polys.append([ring, 1.22 if kind else 1.14, -0.17 if kind else -0.49])
    # New photo-survey geometry follows every old wall and rail. This keeps
    # v1.0 restore keys stable when a saved journey has damaged scenery.
    polys += d.get("siteSolids", [])
    num(len(polys))
    for p, h, b in polys:
        pts(p)
        fl(h, b)
    circles = d["circles"] + t.get("circles", [])
    # Preserve the exact order of saved tree and lamp IDs, including the
    # existing lamps that stand beyond the original end of Wenda's cut.
    bases = d.get("fixtureBases", {})
    for key in ("trees", "lamps"):
        for idx, row in enumerate(d[key]):
            h = bases.get(key, {}).get(str(idx), 0.0)
            x, z = row[:2]
            r, tall = (row[2], 3.65) if key == "trees" else (0.105, 7.54 * row[3])
            circles.append([x, z, r, h + tall, h])
    circles += d.get("lotusTrees", [])
    num(len(circles))
    for it in circles:
        fl(*it)
    num(len(d["water"]))
    for p in d["water"]:
        pts(p)
    num(len(d["fields"]))
    for k, p in d["fields"]:
        pts(p)
    num(len(d["tunnels"]))
    for v in d["tunnels"]:
        fl(*v)
    num(len(d["steps"]))
    for p, h in d["steps"]:
        pts(p)
        fl(h)
    floors = t.get("floors", []) + d.get("siteFloors", [])
    num(len(floors))
    for v in floors:
        fl(*v)
    roads = (
        d["roads"]
        + oufang_walks(d)
        + d.get("lotusPaths", [])
        + changwang_walks(d)
        + d.get("shopPaths", [])
    )
    num(len(roads))
    for w, n, typ, p, i in roads:
        pts(p)
        fl(w)
        text(n)
        text(typ)
        text(i)
    num(len(d["pois"]))
    for n, x, z, k, yaw in d["pois"]:
        text(n)
        fl(x, z, yaw)
        text(k)
    pts(t.get("route", []))
    num(len(t.get("stations", [])))
    for s in t.get("stations", []):
        text(s["name"])
        fl(s["x"], s["z"], s["yaw"], s["distance"])
    for key in ["walk", "returnWalk", "xieWalk", "xieReturnWalk"]:
        p = t.get(key, [])
        num(len(p))
        for v in p:
            fl(*v)
    # NL13 retains the NL12 prefix and appends the shared survey profiles.
    num(len(d.get("profiles", [])))
    for pr in d.get("profiles", []):
        num(pr["index"])
        num({"stairs": 1, "drive": 2, "avenue": 3}[pr["type"]])
        num(len(pr["samples"]))
        for sample in pr["samples"]:
            fl(*sample)
        if pr["type"] == "avenue":
            num(len(pr["aprons"]))
            for pad in pr["aprons"]:
                fl(*pad)
    (directory / "routes.dat").write_bytes(out)
    print(
        "Runtime map",
        len(out),
        "bytes.",
        len(polys),
        "solid outlines,",
        len(circles),
        "cylinders,",
        len(floors),
        "station floors.",
    )


if __name__ == "__main__":
    bake()
