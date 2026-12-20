"""Verify the Blender layer against the playable N219 map and optional pre-edit data."""

import argparse
from hashlib import sha256
import json
from math import cos, sin, dist
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))
sys.path.append(str(ROOT / "Models/CampusSurvey"))
import numpy as np
import shapely as sh
from survey_sites import EAST, SITES, TOWER, VENUES, STUDENT, FACADES, park_paths, projector, contacts
from alignment import solve

CURRENT = ROOT / "Play/assets"


def read(path):
    return json.loads(path.read_bytes())


def compare(game, old):
    allowed = {
        "siteSolids",
        "buildings",
        "buildingCores",
        "landmarkPaths",
        "steps",
        "siteFloors",
        "facadeSolids",
        "signs",
        "trees",
        "lamps",
    }
    assert game.keys() - old.keys() == {"buildingCores", "landmarkPaths"} and not old.keys() - game.keys()
    for key in game.keys() - allowed:
        assert game[key] == old[key], key
    n = len(old["siteSolids"])
    assert set(game["buildingCores"]) == VENUES
    expected_site = old["siteSolids"][:]
    expected_trim = old["facadeSolids"][:]
    additions = []
    moved = {kind: [row[:] for row in old[kind]] for kind in ("trees", "lamps")}
    count = {k: 0 for k in moved}
    sign_check = old["signs"][:]
    for code, start in [("685183294", 9), (STUDENT, 153), ("862952697", 206), ("1114843833", 566)]:
        parts = list(contacts(code))
        assert game["buildingCores"][code] == parts[0]
        expected_trim[start : start + 9] = parts[1:10]
        if code == STUDENT:
            expected_site[1150:1155] = parts[10:15]
        e = SITES[code]
        plan = projector(e)
        u, v, h, yaw = e["layout"]["door"]
        x, z = plan(u, v)
        idx = next(i for i, s in enumerate(sign_check) if s[0] == e["name"] and s[7] == "campus")
        sign_check[idx] = [
            e["name"],
            round(x, 3),
            round(h, 3),
            round(z, 3),
            8,
            1.03,
            round(e["yaw"] + yaw, 5),
            "campus",
            "",
        ]
        for kind, rows in moved.items():
            for a, b in e["layout"][kind]:
                (row,) = [v for v in rows if dist(v[:2], plan(*a)) < 0.034]
                row[:2] = [round(coord, 2) for coord in plan(*b)]
                count[kind] += 1
    for code in SITES:
        if code in VENUES:
            additions.extend(list(contacts(code))[15 if code == STUDENT else 10 :])
    assert game["facadeSolids"] == expected_trim
    assert game["siteSolids"] == expected_site + additions
    assert game["signs"] == sign_check
    for kind in moved:
        assert moved[kind] == game[kind], kind
    for k in ("steps", "siteFloors"):
        assert game[k][: len(old[k])] == old[k]
    for k, field in [("steps", "stairs"), ("siteFloors", "decks"), ("landmarkPaths", "paths")]:
        assert len(game[k]) - len(old.get(k, [])) == sum(
            len(SITES[code]["layout"][field]) for code in VENUES
        )
    changes = {}
    assert len(game["buildings"]) == len(old["buildings"])
    for after, before in zip(game["buildings"], old["buildings"]):
        if after != before:
            name, h, _, key, _ = after
            assert name == before[0] and after[2:] == before[2:] and key in FACADES
            changes[name] = [before[1], h]
    assert changes.keys() == {SITES[i]["name"] for i in VENUES if i != "685183294"}
    return dict(
        height_changes_m=changes,
        retained_site_slots=n,
        extra_site_solids=len(additions),
        relocated=count,
        unchanged_roads=len(game["roads"]),
        walks=len(game["landmarkPaths"]),
    )


def compare_instances(game, after, before):
    assert after.keys() == before.keys()
    different = []
    for group, rows in after.items():
        prior = before[group]
        assert len(rows) == len(prior)
        for row, old in zip(rows, prior):
            if row == old:
                continue
            assert old[1] == row[1] and old[3:] == row[3:]
            kind = "lamps" if group == "lamp" else "trees"
            different.append((kind, (old[0], old[2]), (row[0], row[2])))
    expected = []
    for code in VENUES:
        e = SITES[code]
        plan = projector(e)
        for kind in ("trees", "lamps"):
            expected.extend((kind, plan(*a), plan(*b)) for a, b in e["layout"][kind])
    assert len(different) == len(expected)
    for kind, p, q in expected:
        assert sum(k == kind and dist(a, p) < 0.034 and dist(b, q) < 0.003 for k, a, b in different) == 1
        assert sum(dist(row[:2], q) < 0.014 for row in game[kind]) == 1


def terrain(folder):
    path = folder / "terrain.bin"
    index = read(folder / "terrain.source.json")
    with path.open("rb") as f:
        magic, n = struct.unpack("<4sI", f.read(8))
        assert magic == b"N219"
        h = json.loads(f.read(n))
        f.seek(0)
        digest = sha256()
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
        assert index["sha256"] == digest.hexdigest() and path.stat().st_size == index["size"]
    batches = h["batches"]
    summary = dict(
        sha256=index["sha256"],
        bytes=index["size"],
        triangles=sum(g["numIdx"] // 3 for g in batches),
        vertices=sum(g["count"] for g in batches),
        batches=len(batches),
        instances=sum(len(g) for g in h["instances"].values()),
    )
    return summary, h, 8 + n


def confirm_mesh(game, h, start, folder=CURRENT):
    # Match each exported vertex to its exact float32 counterpart in the correct material and tile.
    actual = {i: (name, height, ring) for name, height, ring, i, _ in game["buildings"]}
    file = np.memmap(folder / "terrain.bin", mode="r", dtype="u1")
    cache = {}

    def tile(x, z, kind):
        where = (f"{int(x // 220)},{int(z // 220)}", kind, "")
        if where not in cache:
            (part,) = [
                g
                for g in h["batches"]
                if g["group"] == "world" and not g["lod"] and (g["tile"], g["mat"], g["paint"]) == where
            ]
            n, b = part["count"], start + part["offset"]
            v = np.frombuffer(file, "V12", n, b)
            idx = np.frombuffer(file, "<u4", part["numIdx"], b + 36 * n)
            assert idx.max() < n and len(idx) % 3 == 0
            cache[where] = set(v[np.unique(idx)].tolist())
        return cache[where]

    assert len(SITES) == 32 and len(VENUES) == 4 and EAST.issubset(SITES)
    count = panes = checked = 0
    for key, e in SITES.items():
        if key != TOWER:
            assert actual[key] == (e["name"], e["h"], e["ring"])
        x, z = e["anchor"]
        c, s = cos(e["yaw"]), sin(e["yaw"])

        def verify(coords, mat):
            points = np.array(
                [(x + c * u + s * v, y, z + s * u - c * v) for u, v, y in coords], dtype="<f4"
            )
            assert np.isfinite(points).all()
            expected = set(points.view("V12").ravel().tolist())
            assert not expected - tile(x, z, mat), (key, mat, len(expected - tile(x, z, mat)))

        for part in e["parts"]:
            verify(part["v"], part.get("mat", "zhongyuan" if "uv" in part else "solid"))
            idx = np.asarray(part["t"])[:, :3]
            assert idx.min() >= 0 and idx.max() < len(part["v"])
            a, b, d = np.asarray(part["v"])[idx].transpose(1, 0, 2)
            cross = np.cross(b - a, d - a)
            assert np.all(np.linalg.norm(cross, axis=1) > 1e-7), (key, part["name"])
            count += len(idx)
            checked += len(part["v"])
        if e["panes"]:
            verify([p for q in e["panes"] for p in q[:4]], "landmarkglass" if key in VENUES else "window")
            panes += len(e["panes"])
    return dict(sites=len(SITES), source_vertices=checked, layer_triangles=count, dynamic_panes=panes)


def garden(game):
    base = sh.Point(*SITES[TOWER]["anchor"])
    paths = sh.union_all([g for g, _, _ in park_paths(game)])
    apron = base.buffer(5.75).difference(base.buffer(4.62))
    # Test walking links with an 80 cm diameter disc, including the circular walk.
    walk = paths.union(apron).buffer(-0.40)
    assert walk.geom_type == "Polygon" and walk.is_valid, walk.geom_type
    trunks = [(sh.Point(x, z), r) for x, z, r in game["trees"] if dist((base.x, base.y), (x, z)) < 128]
    to_tree = min(base.distance(t) - r for t, r in trunks)
    edge_tree = min(paths.distance(t) - r for t, r in trunks)
    roads = [sh.LineString(p).buffer(w / 2) for w, _, _, p, _ in game["roads"]]
    road = min(base.distance(g) for g in roads)
    assert road > 6.95 and to_tree > 6.95 and edge_tree > 0.28
    assert len(sh.get_parts(paths.intersection(sh.union_all(roads)))) == 2
    assert min(paths.distance(sh.Polygon(p)) for p, h in game["steps"] if h < 0.30) < 0.001
    assert all(paths.intersection(sh.Polygon(p)).area < 0.001 for p, h in game["steps"])
    barriers = [
        sh.Polygon(p)
        for k in ("siteSolids", "facadeSolids", "obstacles")
        for p, hi, lo in game[k]
        if hi > 0.35 and lo < 2
    ]
    barrier = min(paths.distance(b) for b in barriers)
    assert barrier > 0.10, barrier
    return dict(
        tower_xz=SITES[TOWER]["anchor"],
        tower_to_road_m=round(road, 3),
        tower_to_trunk_m=round(to_tree, 3),
        walk_to_trunk_m=round(edge_tree, 3),
        walk_to_wall_m=round(barrier, 3),
        path_connections_to_roads=2,
        walk_test_diameter_m=0.8,
    )


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--before", type=Path)
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()
    game = read(CURRENT / "campus.json")
    fit = solve()
    assert json.loads(json.dumps(fit)) == read(ROOT / "Models/CampusSurvey/alignment.json")
    stats, h, offset = terrain(CURRENT)
    report = dict(
        after=stats,
        geometry=confirm_mesh(game, h, offset),
        garden=garden(game),
        controls=len(fit["controls"]),
        rms_m=fit["rms_m"],
        loo_rms_m=fit["loo_rms_m"],
        counts={
            k: len(game[k])
            for k in ["buildings", "roads", "trees", "signs", "pois", "facadeSolids", "siteSolids"]
        },
    )
    if args.before:
        report["before"], old, _ = terrain(args.before)
        report["comparison"] = compare(game, read(args.before / "campus.json"))
        compare_instances(game, h["instances"], old["instances"])
    text = json.dumps(report, ensure_ascii=False, indent=2)
    print(text)
    if args.out:
        args.out.write_text(text + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
