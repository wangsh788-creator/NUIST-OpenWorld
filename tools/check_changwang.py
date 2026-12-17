"""Read-only checks of the two Changwang landmarks in the exported map."""

from math import atan2, cos, dist, sin
from pathlib import Path
import json
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))
import numpy as np
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

import changwang as site
from facade_design import uv


def footprint(data):
    _, height, ring, key, inside = next(row for row in data["buildings"] if row[3] == site.SITE)
    body = Polygon(ring)
    assert body.is_valid and len(ring) == 15 and 2672.9 < body.area < 2673.2
    assert height == site.HEIGHT and inside and key not in data.get("noCollision", [])
    assert not any(row[0] == site.NAME for row in data["signs"])
    _, x, z, _, yaw = next(row for row in data["pois"] if row[0] == site.NAME)
    assert dist((x, z), site.plan(site.ENTRY, -5.2)) < 0.01
    sx, sz = site.plan(site.ENTRY, site.FRONT)
    assert abs(yaw - atan2(sx - x, z - sz)) < 0.001
    assert not body.contains(Point(x, z))
    drive = unary_union(
        [
            LineString(line).buffer(w / 2)
            for w, _, kind, line, _ in data["roads"]
            if kind not in ("footway", "steps", "pedestrian", "cycleway", "path")
            and LineString(line).distance(body) < 50.0
        ]
    )
    court = site.rect(13.0, 43.0, -26.0, 4.0)
    tower = site.rect(80.0, 105.0, -78.0, -46.0)
    slots = [
        i
        for i, (coords, top, bottom) in enumerate(data["facadeSolids"])
        if court.intersects(Polygon(coords))
    ]
    assert len(slots) == 9 and slots[-1] == slots[0] + 8
    for shape, count, expected in ((court, 49, 4.305), (tower, 28, 4.055)):
        stairs = [(Polygon(p), h) for p, h in data["steps"] if shape.intersects(Polygon(p))]
        assert len(stairs) == count and abs(max(h for _, h in stairs) - expected) < 0.001
        assert all(p.is_valid and drive.distance(p) > 0.01 for p, h in stairs)
    print("Changwang: 9 facade slots, 77 walkable surfaces, clear driveways and POI direction.")


def geometry(path, data):
    tile = f"{int(site.X // 220)},{int(site.Z // 220)}"
    with path.open("rb") as stream:
        assert stream.read(4) == b"N219"
        index = json.loads(stream.read(int.from_bytes(stream.read(4), "little")))
        offset = stream.tell()
        parts = {
            r["mat"]: r
            for r in index["batches"]
            if r["group"] == "world" and r["tile"] == tile and not r["lod"]
        }

        def points(mat):
            row = parts[mat]
            stream.seek(offset + row["offset"])
            return np.frombuffer(stream.read(12 * row["count"]), "<f4").reshape(-1, 3)

        xyz = points("changwang")
        stream.seek(offset + parts["changwang"]["offset"] + 24 * len(xyz))
        tex = np.frombuffer(stream.read(8 * len(xyz)), "<f4").reshape(-1, 8)
        assert np.isfinite(xyz).all() and (tex > 0.0).all() and (tex < 1.0).all()
        for cell in (site.TOWER_SIGN, site.INSCRIPTION, site.TABLET, *site.DIRECTORY):
            match = (tex == np.asarray(uv(cell), np.float32)).all(axis=1)
            (quad,) = xyz.reshape(-1, 4, 3)[match]
            a, b, c, d = quad
            assert a[1] == b[1] and a[1] < d[1] == c[1]
            assert site.local(*a[::2])[0] < site.local(*b[::2])[0]
        coords = points("metal")
        x, y, z = coords.T
        u = (x - site.X) * cos(site.YAW) + (z - site.Z) * sin(site.YAW)
        d = (z - site.Z) * cos(site.YAW) - (x - site.X) * sin(site.YAW)
        for j, ch in enumerate(site.NAME):
            sample = (abs(u - site.LEFT + 2.508) < 0.71) & (abs(y - 12.37 + 2.65 * j) < 0.83)
            assert np.count_nonzero(sample & (abs(d - 0.763) < 0.007)) > 90, ch
        for j, ch in enumerate("信息中心"):
            sample = (abs(u - site.ENTRY - (j - 1.5) * 2.287) < 0.72) & (abs(y - 7.024) < 0.79)
            assert np.count_nonzero(sample & (abs(d + 1.496) < 0.007)) > 90, ch
        # Check the shape of the curved glass cap and the freestanding dome
        # in the final vertex buffer, independently of the rendering preview.
        x, y, z = points("skylight").T
        u = (x - site.X) * cos(site.YAW) + (z - site.Z) * sin(site.YAW)
        d = (z - site.Z) * cos(site.YAW) - (x - site.X) * sin(site.YAW)
        roof = (abs(u - site.ENTRY) < 9.57) & (d > -18.92) & (d < -0.2) & (y > 18.0)
        assert np.count_nonzero(roof) >= 18 * 12 * 4
        assert np.max(np.abs(y[roof] - 20.41 + 2.08 * ((u[roof] - site.ENTRY) / 9.55) ** 2)) < 0.003
        x, y, z = points("solid").T
        tx, tz = site.plan(site.TOWER, site.AXIS)
        radius = np.sqrt((x - tx) ** 2 + (z - tz) ** 2 + (y - 40.61) ** 2)
        assert np.count_nonzero(abs(radius - 5.39) < 0.001) > 1350
    row = site.rect(5.0, 87.0, 5.0, 8.0)
    stems = [p for p in index["instances"]["planeOufang"] if row.contains(Point(p[0], p[2]))]
    assert len(stems) == 10
    for x, y, z, *_ in stems:
        assert abs(y - 0.021) < 0.001
        assert sum(dist((x, z), t[:2]) < 0.018 for t in data["trees"]) == 1
        assert not site.LEFT < site.local(x, z)[0] < site.RIGHT
    print(
        "Changwang: matched plaques, both raised names, glass roof, tower sphere and 10 winter trees."
    )


def audit(directory):
    data = json.loads((directory / "campus.json").read_text(encoding="utf8"))
    footprint(data)
    geometry(directory / "terrain.bin", data)


if __name__ == "__main__":
    audit(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets")
