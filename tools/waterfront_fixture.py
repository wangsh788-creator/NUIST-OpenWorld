"""Extract the centreline and landing probes from the shipped survey."""

from pathlib import Path
import json, math, sys
from shapely.geometry import LineString, Polygon
from shapely.ops import unary_union
import waterside


def save(folder, filename):
    d = json.loads((folder / "campus.json").read_text(encoding="utf8"))
    rails, ports, _ = waterside.layout(d)
    assert rails == d["waterRails"]
    wet = unary_union([Polygon(p).buffer(0) for p in d["water"]])
    ids = sorted(
        {
            i
            for w, n, t, p, i in d["roads"]
            if LineString(p).intersection(wet).length > 0.5 or i == "971606031"
        }
    )
    with filename.open("w", encoding="ascii") as out:
        # The photo survey appends solids after the original rail IDs.
        transit = json.loads((folder / "transit.json").read_text(encoding="utf8"))
        first = sum(b[3] not in d["noCollision"] for b in d["buildings"])
        first += len(d["obstacles"]) + len(transit.get("obstacles", [])) + len(d["facadeSolids"])
        print(len(rails), len(ids), first, len(d.get("siteSolids", [])), file=out)
        for r in rails:
            print(*r, file=out)
        for i in ids:
            print(i, file=out)
        for p, a, r in ports:
            print(p.x, p.y, math.sin(a), -math.cos(a), r, file=out)


if __name__ == "__main__":
    save(Path(sys.argv[1]), Path(sys.argv[2]))
