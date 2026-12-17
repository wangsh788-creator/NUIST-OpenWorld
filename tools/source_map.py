"""Read a local OSM extract. Local coordinates in metres are east, south."""

from pathlib import Path
import math, sys, xml.etree.ElementTree as ET
from collections import Counter

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / ".work/py"))
from shapely.geometry import Polygon, LineString, Point, box
from shapely.ops import unary_union
from shapely.validation import make_valid
from shapely.affinity import rotate
import numpy as np


def tags(e):
    return {t.get("k"): t.get("v") for t in e.findall("tag")}


# WGS84 tangent plane at S8 information engineering university.
C = (118.7336, 32.2086)


def uv(lon, lat):
    return [round((lon - C[0]) * 94285, 2), round((C[1] - lat) * 110891, 2)]


sources = [ROOT / ".work/refs/campus.osm", ROOT / ".work/refs/outline.osm"]
if (ROOT / ".work/refs/metro.osm").exists():
    sources.insert(0, ROOT / ".work/refs/metro.osm")
N = {}
W = {}
R = {}
POI = {}
for file in sources:
    src = ET.parse(file).getroot()
    for e in src.findall("node"):
        i = e.get("id")
        N[i] = uv(float(e.get("lon")), float(e.get("lat")))
        if tags(e):
            POI[i] = tags(e)
    for e in src.findall("way"):
        i = e.get("id")
        W[i] = (tags(e), [n.get("ref") for n in e.findall("nd")])
    for e in src.findall("relation"):
        R[e.get("id")] = (
            tags(e),
            [(m.get("ref"), m.get("role")) for m in e.findall("member") if m.get("type") == "way"],
        )


def points(i):
    return [N[n] for n in W[i][1] if n in N]


def shape(i, pg=False):
    p = points(i)
    if len(p) < 2:
        return Point(*(p[0] if p else [0, 0]))
    return Polygon(p).buffer(0) if (pg or p[0] == p[-1]) and len(p) >= 3 else LineString(p)


def short(t):
    return {
        k: v
        for k, v in t.items()
        if k
        in [
            "building",
            "height",
            "building:levels",
            "layer",
            "bridge",
            "railway",
            "barrier",
            "entrance",
            "public_transport",
            "highway",
            "landuse",
            "natural",
            "name",
            "sport",
            "amenity",
            "width",
            "surface",
            "leisure",
            "tunnel",
            "ref",
            "route",
            "service",
            "water",
            "lanes",
            "addr:street",
            "direction",
            "man_made",
            "foot",
            "building:part",
            "aeroway",
            "level",
        ]
    }


def centre(g):
    return tuple(round(v) for v in g.centroid.coords[0])


if __name__ == "__main__":
    for i, (t, ns) in W.items():
        if (
            "name" in t
            and ("building" in t or "amenity" in t or "tourism" in t)
            or "railway" in t
            or "leisure" in t
            or "natural" in t
            and t["natural"] == "water"
            or "highway" in t
            and ("name" in t or "tunnel" in t or "bridge" in t)
        ):
            g = shape(i)
            if not g.is_empty:
                print(i, *centre(g), [round(a) for a in g.bounds], short(t))
    for i, t in POI.items():
        if (
            "railway" in t
            or "name" in t
            and (
                "大学" in t["name"]
                or "门" in t["name"]
                or "苑" in t["name"]
                or "楼" in t["name"]
                or "馆" in t["name"]
            )
        ):
            print("node", i, *N[i], short(t))
    print("REL")
    for i, (t, ws) in R.items():
        if "building" in t or t.get("amenity") == "university" or "water" in t:
            print(i, short(t), len(ws), ws[:30])
