"""Set out campus streets in local metres. Footprint changes are applied before
rendering, labels, vegetation, map tiles and the collision bake all diverge.
The OSM extract in .work/refs is never changed.
"""

from math import sin, cos
from shapely.geometry import box, Polygon, LineString
from shapely.ops import unary_union
from shapely.affinity import translate
from shapely import prepare

CENTRAL = box(-2340, -260, -1700, 685)
SPORTS = box(-1490, -100, -1260, 120)
COURTS = box(-1720, -5, -1619, 169)
GATE_LANE = "594682485"
SIDEWALK = 2.18
# Allow for the widest entry awning (2.24 m), its drip edge and the player.
SETBACK = 3.14
REALIGN = {
    "1057168414": (0.73, 5.15),  # 理政楼, toward the interior of the block
    "862952697": (3.63, -4.8),  # theatre
    "862952694": (4.44, -0.59),
    "862952695": (2.04, -0.27),
    "862952696": (3.86, -0.69),
    "862952698": (-3.31, 0.32),
    "1114843835": (0.44, 3.26),
    "1114843836": (0.45, 3.62),
    "1114843837": (0.19, 1.21),
    "1308936469": (0.26, 3.5),
    "862952682": (0.11, 3.77),
    "862952686": (0.43, 3.68),  # clear both sides of the pedestrian food street
    "1316175152": (-0.55, -2.87),
}


def lane(i, line, width):
    seq = list(line.coords)
    if i == "971602099":
        # The northern pedestrian tunnel starts below the pavement. Leave a
        # turnaround before the descent, with a footpath to the portal.
        return LineString(seq[:-1] + [(-1883.9, 79.61), (-1879.58, 79.12)]), 6.4
    if i == "1316175156":
        return LineString(
            [
                seq[0],
                (-1820.57, 96.32),
                (-1821.34, 82.42),
                (-1821.81, 72.65),
                (-1826.28, 66.72),
                (-1834.7, 64.56),
                (-1839.6, 55.1),
                *seq[2:],
            ]
        ), 6.12
    if i == "1316175155":
        # Arc around the NE corner of the large open trench. A straight
        # extension to the old OSM junction ends halfway down a retaining wall.
        return LineString(
            seq[:2]
            + [
                (-1787.1, 178.34),
                (-1784.8, 182.4),
                (-1780.55, 185.27),
                (-1774.98, 185.9),
                (-1750.8, 182.43),
                (-1744.92, 182.58),
                (-1740.69, 185.5),
                (-1738.23, 190.22),
                (-1736.4, 199.06),
            ]
        ), 6.21
    if i == "1057168422":
        # Join the east end of the central underpass at grade and keep the
        # Wenchang stair canopy in the pedestrian apron.
        return LineString(
            seq[:5]
            + [
                (-1712.94, 394.74),
                (-1714.36, 384.26),
                (-1714.29, 376.2),
                (-1715.85, 370.84),
                (-1722.78, 359.25),
                *seq[7:9],
                (-1748.34, 236.42),
                (-1747.63, 226.45),
                (-1744.82, 221.51),
                (-1738.31, 216.68),
                (-1735.93, 210.85),
                (-1736.4, 199.06),
            ]
        ), 6.62
    if i == "971606038":
        return LineString([*seq[:3], (-1736.4, 199.06), *seq[3:]]), width
    if str(i) != GATE_LANE:
        return line, width
    # Thread the centre opening. Both side passages are pedestrian aprons.
    pg = list(line.coords)
    x, z = -1885.576, 393.448
    a = -0.1304
    pg = pg[:-1] + [(x - sin(a) * v, z + cos(a) * v) for v in (-9.0, 9.0)] + pg[-1:]
    return LineString(pg), 4.6


class Streets:
    def __init__(self, carriageway):
        self.zone = CENTRAL.union(SPORTS).union(COURTS)
        self.drive = carriageway.intersection(self.zone.buffer(135))
        self.limit = self.drive.buffer(
            SETBACK + 0.045, quad_segs=3, join_style="mitre", mitre_limit=1.3
        )
        prepare(self.limit)
        self.revised = {}

    def building(self, i, g):
        if not self.zone.intersects(g):
            return g
        before = g
        if i == "1316305739":
            # Keep the 1960 storefront parallel to the actual shopping street.
            g = Polygon(
                [(-2087.13, 470.44), (-2087.76, 608.37), (-2074.12, 607.78), (-2073.81, 469.49)]
            )
        elif i in REALIGN:
            g = translate(g, *REALIGN[i])
        if self.limit.intersects(g):
            # Where a row is bounded by two streets, adjust just the affected
            # back or gable wall. Keep concave wings and courtyard shapes.
            g = g.difference(self.limit)
            if g.geom_type == "MultiPolygon":
                g = max(g.geoms, key=lambda p: p.area)
            for tolerance in (0.48, 0.22, 0.095, 0.025):
                clean = g.simplify(tolerance, preserve_topology=True)
                if self.drive.distance(clean) >= SETBACK + 0.01:
                    g = clean
                    break
        if g is not before:
            assert g.is_valid and g.geom_type == "Polygon" and g.area > 0.64 * before.area, (
                i,
                g.area,
                before.area,
            )
            self.revised[i] = round(self.drive.distance(g), 3)
        return g


def qinyuan_footprint(i, g):
    """Fit the five west residences to the paved widths, preserving their doors.

    Both ends move in by the same distance along each long edge. This leaves
    the southern midpoint and its approach normal exactly where the playable
    interior was anchored. At 35 the north road runs slightly oblique to the
    wing; retain the full southern facade but also trim the two north corners.
    """
    from math import dist

    trim = {
        "862959356": 0.92,
        "862959357": 3.02,
        "862959358": 2.17,
        "862959359": 1.92,
        "862959360": 2.30,
    }
    if i not in trim:
        return g
    points = list(g.exterior.coords)[:-1]
    if len(points) != 4 or g.interiors:
        raise ValueError("Recheck the Qinyuan outline " + i)
    order = sorted(range(4), key=lambda j: points[j][1])
    north = sorted(order[:2], key=lambda j: points[j][0])
    south = sorted(order[2:], key=lambda j: points[j][0])

    def along(a, b, length):
        fraction = length / dist(a, b)
        return tuple(x + (y - x) * fraction for x, y in zip(a, b))

    if i == "862959356":
        for j, k, amount in zip(north, south, (0.90, 2.82)):
            points[j] = along(points[j], points[k], amount)
    for j, k in (north, south):
        a, b = points[j], points[k]
        points[j], points[k] = along(a, b, trim[i]), along(b, a, trim[i])
    result = Polygon(points)
    assert result.is_valid and result.area > 0.84 * g.area and g.buffer(0.001).covers(result)
    return result


def map_edge(ring):
    """Keep the cartography and the two precision fence outlines in sync."""
    import re
    from pathlib import Path

    if [-2083.96, 626.1] in ring:
        a, b, key, count = [-2083.96, 626.1], [-1767.63, 306.81], "Valley", 11
    elif [-1751.16, 276.54] in ring:
        a, b, key, count = [-1751.16, 276.54], [-1709.42, 475.61], "Wenchang", 7
    else:
        return ring
    path = Path(__file__).resolve().parents[1] / "Unreal/Source/Ningliu" / f"{key}Edge.inl"
    extra = [
        [float(x), float(z)]
        for x, z in re.findall(
            r"\{\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*\}", path.read_text(encoding="utf8")
        )
    ]
    assert len(extra) == count
    new = ring[: 1 + ring.index(a)] + extra + ring[ring.index(b) :]
    assert Polygon(new).is_valid
    return new
