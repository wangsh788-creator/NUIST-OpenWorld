"""Check the campus roster, entrance paths and playable court geometry offline."""

from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))

from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

import ballgrounds
import campus_atlas as atlas
import feng_layout as feng
import navigation


def require(ok, field, detail=""):
    if not ok:
        raise ValueError(f"{field}: {detail}")


def roster(data):
    entries, directory, linked = atlas.catalog(data)
    cameras = atlas.read_table("atlas_cameras.csv", "code")
    views = atlas.read_table("atlas_views.csv", "shot")
    require(len({r["label"] for r in views.values()}) == len(views), "duplicate comparison image")
    require({v[-1] for v in atlas.PLAY} <= {v["label"] for v in views.values()}, "missing sports camera")
    ids = {r["code"] for r in entries}
    require(
        len(entries) == 148 and len(linked) == 130 and len(directory) == 224,
        "roster totals",
        (len(entries), len(linked), len(directory)),
    )
    require(ids == cameras.keys(), "review cameras", ids ^ cameras.keys())
    require(len({r["shot"] for r in cameras.values()}) == len(ids), "duplicate shot")
    for cid, r in cameras.items():
        require(re.fullmatch(r"atlas[a-zA-Z0-9]+(?:_-?\d+){6}", r["shot"]), "camera arguments", cid)
    works = Counter(r["work"] for r in entries)
    require(works["新增楼体"] == 35 and works["重做楼体"] == 29, "work counts", works)
    plans = {r["code"] for r in entries if r["work"] in ("新增楼体", "重做楼体", "保留塔楼并补楼号", "补录独立楼体")}
    require(data["surveyPlans"].keys() == plans, "survey meshes", data["surveyPlans"].keys() ^ plans)
    names = {r["label"]: unary_union([Polygon(p).buffer(0) for p in r["rings"]]) for r in entries}
    require(len(names) == len(entries), "duplicate display name")
    # Field-side order is intentional. The garden doors face the stand across a plaza.
    garden = names["见山园"]
    stand = Polygon(data["westStand"])
    track = min((Polygon(p) for k, p in data["fields"] if k == "track"), key=lambda p: p.distance(stand))
    pins = {r[0]: Point(r[1:3]) for r in data["pois"]}
    require(linked["10085"]["label"] == "见山园", "official venue")
    require(
        garden.centroid.x < pins["见山园"].x < pins["见山园雕塑群"].x < stand.centroid.x < track.centroid.x,
        "west grandstand and gallery",
    )
    require(
        garden.distance(stand) < 55
        and abs(garden.centroid.y - stand.centroid.y) < 35
        and pins["中苑主田径场"].distance(track.centroid) < 1,
        "stadium alignment",
    )
    require(
        names["游泳馆"].centroid.y > names["海洋科学实验楼"].centroid.y > garden.centroid.y, "south group"
    )
    water = unary_union([Polygon(p).buffer(0) for p in data["water"]])
    roads = STRtree([LineString(pts).buffer(w * 0.5) for w, _, _, pts, _ in data["roads"]])
    for row in entries:
        if row["code"] not in plans:
            continue
        name = row["label"]
        shape = names[name]
        require(shape.is_valid and shape.area > 10, "empty parcel", name)
        require(not shape.intersects(water), "building over water", name)
        require(not len(roads.query(shape, predicate="intersects")), "building intersects a road", name)
        for neighbour, other in names.items():
            if name != neighbour and shape.intersects(other):
                require(shape.intersection(other).area < 0.001, "buildings overlap", (name, neighbour))
    print(
        f"{len(entries)} buildings, {len(linked)} official entries, {len(plans)} detailed plans; no overlaps on revised parcels"
    )


def obstacles(data, transit):
    solids = [(Polygon(p).buffer(0), h, b) for p, h, b in navigation.solid_outlines(data, transit)]
    solids.extend(
        (Point(x, z).buffer(radius), h, b) for x, z, radius, h, b in navigation.fixture_circles(data, transit)
    )
    return solids


def passages(data, solids):
    obstacles = STRtree([shape for shape, h, b in solids if h > 0.32 and b < 1.78])
    ids = set()
    for _, _, _, points, pid in data["landmarkPaths"]:
        require(pid not in ids, "duplicate path ID", pid)
        ids.add(pid)
        path = LineString(points)
        hits = obstacles.query(path, predicate="dwithin", distance=0.34)
        require(not len(hits), "blocked path", (pid, list(hits)))
    require(len(ids) >= 131, "missing landmark paths", len(ids))
    print(f"{len(ids)} distinct access paths with 0.34 m clearance on both sides of each centreline")


def sports(data, solids):
    ballgrounds.check_layout()
    feng.verify_header()
    venues = atlas.ground_rows(data)
    require(sum(r["count"] for r in venues) == 45, "sports venues")
    targets = {"basketball": [], "soccer": []}
    for g in ballgrounds.GRIDS.values():
        targets["basketball"].extend((Point(c.x, c.z), g.base) for c in g.courts())
    targets["basketball"].extend((Point(c.x, c.z), feng.DECK) for c in feng.COURTS)
    targets["soccer"].extend((Point(x, z), base) for x, z, *_, base in ballgrounds.PITCHES.values())
    targets["soccer"].extend(
        [(Point(-2514.71, 644.74), 0.126), (Point(*feng.SITE.xy(-0.45, 0.33)), feng.DECK)]
    )
    # Space below Fengyun is solid. Check in the player's own height band on each deck.
    grids = {
        base: STRtree([shape for shape, h, b in solids if h > base + 0.23 and b < base + 1.9])
        for base in (0.126, feng.DECK)
    }
    matched = Counter()
    shapes = []
    for kind, p in data["fields"]:
        if kind not in targets:
            continue
        shape = Polygon(p)
        near = [r for r in targets[kind] if r[0].distance(shape.centroid) < 0.02]
        require(len(near) == 1, "unplayable or duplicate court", (kind, shape.centroid))
        pos, base = near[0]
        targets[kind].remove(near[0])
        require(not any(shape.intersection(s).area > 0.01 for s in shapes), "court overlap", pos)
        shapes.append(shape)
        # Omit goal posts on the line and the pads behind the backboards.
        playable = shape.buffer(-0.62)
        require(
            not playable.is_empty and not len(grids[base].query(playable, predicate="intersects")),
            "obstacle on playing surface",
            (kind, pos),
        )
        matched[kind] += 1
    require(not any(targets.values()), "missing markings", targets)
    print(
        f"{matched['basketball']} outdoor courts, {matched['soccer']} pitches, 1 gym entrance; all mapped to gameplay"
    )


def review(dest, src):
    html = (dest / "逐栋核对.html").read_text("utf8")
    payload = html.split('id="payload">', 1)[1].split("</script>", 1)[0]
    spec = json.loads(payload)
    require(spec["sha"] == hashlib.sha256(src).hexdigest(), "stale atlas")
    views = list(atlas.read_table("atlas_views.csv", "shot").values())
    require(len(spec["blocks"]) == 148 and len(spec["grounds"]) == len(atlas.PLAY), "incomplete atlas")
    for folder, rows, key in (("楼宇实机", spec["blocks"], "code"), ("实机核对", views, "label")):
        for row in rows:
            name = dest / folder / (row[key] + ".png")
            with name.open("rb") as image:
                head = image.read(24)
            require(
                head[:8] == b"\x89PNG\r\n\x1a\n" and int.from_bytes(head[16:20], "big") >= 1024,
                "missing or low resolution image",
                name,
            )
    print(
        f"Atlas, {len(spec['blocks'])} building views and {len(spec['grounds'])} playable destinations verified"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("assets", type=Path, nargs="?", default=atlas.ASSETS)
    parser.add_argument("--atlas", type=Path, help="Also check the local HTML and captures")
    args = parser.parse_args()
    src = (args.assets / "campus.json").read_bytes()
    data = json.loads(src)
    transit = json.loads((args.assets / "transit.json").read_bytes())
    roster(data)
    solids = obstacles(data, transit)
    passages(data, solids)
    sports(data, solids)
    if args.atlas:
        review(args.atlas, src)


if __name__ == "__main__":
    main()
