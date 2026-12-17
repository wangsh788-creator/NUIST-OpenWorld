"""Cross-check Hou Shan Yuan's door, ramp-free steps and pedestrian plaza."""

from math import sin, cos, dist
from pathlib import Path
import json
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))
from shapely.geometry import Point, LineString, Polygon
from shapely.ops import unary_union
from PIL import Image
import east_hall as s


def check(data):
    name, height, ring, _, active = next(b for b in data["buildings"] if b[3] == s.SITE)
    facade = Polygon(ring)
    assert active and abs(height - s.HEIGHT) < 0.001 and name == "东苑食堂"
    assert len(ring) == s.PANES + 5 and facade.is_valid and 2762.0 < facade.area < 2764.0
    for n in range(-s.PANES // 2, s.PANES // 2 + 1):
        q = s.xy(*s.arc(n))
        assert facade.exterior.distance(Point(q)) < 0.0001
    loc = s.xy(0, s.DEPTH + 2.65)
    (poi,) = [a for a in data["pois"] if a[0] == name]
    assert dist(loc, poi[1:3]) < 0.001 and abs(poi[4] - s.ANGLE) < 0.00001
    (sign,) = [a for a in data["signs"] if a[0] == name]
    assert dist(s.xy(0, s.DEPTH + 0.67), sign[1:4:2]) < 0.001 and abs(sign[6] + s.ANGLE) < 0.00001
    scene = (ROOT / "Unreal/Source/Ningliu/CommonsSites.inl").read_text("utf-8")
    (line,) = [v for v in scene.splitlines() if s.SITE in v]
    coords = [float(x) for x in re.findall(r"-?\d+\.\d+", line)]
    assert len(coords) == 4 and dist(loc, coords[:2]) < 0.00001
    assert dist((sin(s.ANGLE), cos(s.ANGLE)), coords[2:]) < 1e-7
    path = s.style.LINKS[s.SITE]
    assert path["name"] == name and dist(loc, path["line"][0]) < 0.00011
    route = LineString(path["line"])
    nearby = route.buffer(24.0).union(facade)
    walls = []
    for key in ("facadeSolids", "siteSolids", "obstacles", "buildings", "trees", "lamps", "circles"):
        for a in data[key]:
            if key in ("trees", "lamps", "circles"):
                if dist(a[:2], loc) > 73.0:
                    continue
                body = Point(a[:2]).buffer(0.11 if key == "lamps" else a[2])
            elif key == "buildings":
                body = Polygon(a[2])
            else:
                if a[2] > 2.27 or a[1] < 0.10:
                    continue
                body = Polygon(a[0])
            if nearby.intersects(body):
                walls.append(body)
    solid = unary_union(walls)
    clearance = route.distance(solid)
    assert clearance >= path["radius"], ("door approach", clearance)
    plinth = next(
        i
        for i, a in enumerate(data["facadeSolids"])
        if a[1] == 0.55
        and Polygon(a[0]).contains(facade.centroid)
        and Polygon(a[0]).intersection(facade).area > 2762.0
    )
    parts = data["facadeSolids"][plinth : plinth + 9]
    assert len(parts) == 9 and parts[-1][1:] == [3.858, 3.54]
    assert all(Polygon(a[0]).is_valid and a[1] > a[2] for a in parts)
    treads = [(Polygon(a), h) for a, h in data["steps"] if Polygon(a).distance(Point(loc)) < 1.0]
    assert len(treads) == 1 and treads[0][1] == 0.182
    steps = [(Polygon(a), h) for a, h in data["steps"] if Polygon(a).distance(Point(loc)) < 1.6]
    assert sorted(h for _, h in steps) == [0.182, 0.306, 0.43]
    for x in (-4.23, -2.05, -1.02, 1.02, 2.05, 4.23):
        lane = LineString((s.xy(x, 5.81), s.xy(x, 8.78), loc))
        assert solid.distance(lane) > 0.36
        for j in range(3):
            q = Point(s.xy(x, 6.13 + j * 0.43))
            assert abs(max(h for p, h in steps if p.contains(q)) - (s.BASE - 0.124 * j)) < 0.00001
    assert solid.contains(Point(s.xy(0, 5.31)))
    tree = s.xy(14.92, 7.29)
    assert sum(dist(a[:2], tree) < 0.012 for a in data["trees"]) == 1
    assert solid.contains(Point(tree))
    assert len(data["eastPaving"]) >= 1
    with Image.open(ROOT / "Play/art/streetscape.jpg") as art:
        assert art.width >= 2048 and art.height >= 1536
        art.verify()
    print(
        "Hou Shan Yuan: 24 glass bays, 3 steps, 6 approaches, %.2f m minimum path clearance" % clearance
    )


if __name__ == "__main__":
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets"
    check(json.loads((folder / "campus.json").read_text("utf-8")))
