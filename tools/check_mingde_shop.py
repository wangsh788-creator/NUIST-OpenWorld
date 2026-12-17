"""Audit the red-star shop against the bundled real street and building outlines.

The panorama identifies the storefront and the side of the road. OSM does
not survey this shop. The clearance tests below protect the reconstructed
walk, not a claimed centimetre-accurate real-world coordinate.
"""

import json
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))
from shapely.geometry import LineString, Point, Polygon


def campus_ways(data):
    doc = ET.parse(ROOT / "data/osm/campus.osm")
    lon, lat, dx, dz = data["projection"]
    nodes = {
        n.get("id"): ((float(n.get("lon")) - lon) * dx, (lat - float(n.get("lat"))) * dz)
        for n in doc.iter("node")
    }
    requested = {"862952692", "862952687", "404874360", "586029344"}
    return {
        w.get("id"): [nodes[n.get("ref")] for n in w.iter("nd")]
        for w in doc.iter("way")
        if w.get("id") in requested
    }


def audit(data):
    ways = campus_ways(data)
    real = {}
    for name, key in [("明德楼", "862952692"), ("尚贤楼", "862952687")]:
        (outline,) = [p for label, _, p, k, _ in data["buildings"] if label == name and k == key]
        real[name] = Polygon(ways[key])
        assert Polygon(outline).hausdorff_distance(real[name]) < 0.02, name
    street = LineString(ways["404874360"])
    junction = Point(ways["586029344"][-1])
    assert street.distance(junction) < 0.02
    shop = Polygon(data["wangxiShop"])
    body = shop.centroid
    (pin,) = [Point(x, z) for name, x, z, *_ in data["pois"] if name == "德克士"]
    court, crossing = [LineString(row[3]) for row in data["shopPaths"]]
    # North is decreasing Z. Check the whole footprint, not just its label.
    assert shop.is_valid and shop.bounds[0] > real["明德楼"].bounds[2]
    assert shop.bounds[0] > real["尚贤楼"].bounds[2] and shop.bounds[3] < real["尚贤楼"].bounds[1]
    assert 0.0 < body.x - junction.x < 12.0 and body.y < pin.y < junction.y
    assert 1.9 < pin.distance(shop) < 3.4 and court.distance(pin) < 0.015
    assert crossing.distance(court) < 0.015 and crossing.crosses(street)
    width, road = [(w, LineString(p)) for w, _, _, p, k in data["roads"] if k == "mingde-east"][0]
    assert max(street.distance(Point(p)) for p in list(road.coords)[1:]) < 0.02
    curb = road.buffer(width / 2)
    assert 4.5 < curb.distance(shop) < 8.0 and curb.distance(pin) > 2.0
    assert any(Polygon(g).contains(pin.buffer(1.7)) for g in data["gardenPaving"])
    old = Point(-1860.68, 229.71)
    assert old.y > junction.y and any(Polygon(g).contains(old) for g in data["gardenPaving"])
    obstacles = [Polygon(r) for r, h, y in data["siteSolids"] if h > 0.28 and y < 1.78]
    assert sum(g.equals(shop) for g in obstacles) == 1
    assert min(g.distance(old) for g in obstacles) > 0.5
    for walk in (court, crossing):
        assert min(g.distance(walk) for g in obstacles) > 0.8
        for k in ("trees", "lamps"):
            assert min(Point(row[:2]).distance(walk) for row in data[k]) > 1.0
    signs = [
        (name, Point(x, z)) for name, x, _, z, _, _, _, kind, _ in data["signs"] if kind == "coffee"
    ]
    assert [name for name, _ in sorted(signs, key=lambda pair: pair[1].x)] == [
        "luckin coffee",
        "德克士",
        "元气森林",
    ]
    assert all(body.y < p.y < pin.y and p.distance(shop) < 0.4 for _, p in signs)
    print("Mingde east / Shangxian northeast: building footprints and T junction agree with OSM.")
    print(
        f"Shop to curb {curb.distance(shop):.2f} m, marker to shop {pin.distance(shop):.2f} m, "
        f"old to new centre {body.distance(old):.2f} m. Both walks clear."
    )


if __name__ == "__main__":
    audit(json.loads((ROOT / "Play/assets/campus.json").read_text("utf8")))
