"""Local metre layout for Zhongyuan Fengyun Sports Ground.

Read the same local map extract as the rest of the campus. Six courts across
the canteen side, then two along the Qinyuan side. Coordinates refer to court
centres. Adapt the 26.95 m mapped rectangles to 28 m regulation linework.
"""

import re
from math import atan2, degrees, radians, cos, sin
from pathlib import Path
from source_map import points

DECK, GRADE, DEGREES = 3.060, 0.055, 8.67
STAIR_X, STAIR_W, SOUTH = -6.80, 12.0, -102.19
RUN, TREADS, TREAD = 7.24, 18, 0.34
BOTTOM = SOUTH - RUN
ORIGIN = (-2146.0, 322.0)
EDGES = (
    (-47.74, 50.36),
    (51.92, 47.96),
    (61.12, 12.51),
    (65.96, -8.01),
    (66.25, SOUTH),
    (-47.62, SOUTH),
    (-50.16, -55.1),
    (-50.44, -0.06),
)
WAYS = (1499631783, 1499631782, 1499631781, 1499631780, 1499631779, 1499631778, 1499631776, 1499631777)
REPLACED = frozenset(str(i) for i in (1057168413, *range(1499631772, 1499631784)))
GOAL_Y, GOAL_H, RING, POST = 12.425, DECK + 3.0395, 0.2325, 14.63


class Frame:
    def __init__(self, x, z, angle):
        self.x, self.z, self.yaw = x, z, -radians(angle)
        self.c, self.s = cos(self.yaw), sin(self.yaw)

    def xy(self, u, v):
        return (self.x + u * self.c + v * self.s, self.z + u * self.s - v * self.c)

    def local(self, x, z):
        return (
            (x - self.x) * self.c + (z - self.z) * self.s,
            (x - self.x) * self.s - (z - self.z) * self.c,
        )


def mapped(way):
    a, b, c, d, _ = points(str(way))
    x, z = (round((a[i] + b[i] + c[i] + d[i]) / 4, 4) for i in range(2))
    turn = degrees(atan2(c[0] + d[0] - a[0] - b[0], c[1] + d[1] - a[1] - b[1]))
    return Frame(x, z, round(turn, 6))


SITE = Frame(*ORIGIN, DEGREES)
COURTS = tuple(mapped(i) for i in WAYS)


def verify_header(path=None):
    # Keep source-map updates deliberate. Do not rewrite UE sources while baking.
    if path is None:
        path = Path(__file__).resolve().parents[1] / "Unreal/Source/Ningliu/FengCourt.h"

    # 检查坐标、顺序和公式，允许 C++ 换行、缩进和补齐小数点两边的零。
    def compact(text):
        text = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
        text = re.sub(r"\s+", "", text)
        text = re.sub(r"(?<![\w.])\.(?=\d)", "0.", text)
        return re.sub(r"(?<=\d)\.(?!\d)", ".0", text)

    src = compact(path.read_text(encoding="utf8"))
    table = ",\n".join("    {{%0.4f,%0.4f},%0.6f}" % (c.x, c.z, -degrees(c.yaw)) for c in COURTS)
    assert compact(table) in src, "FengCourt.h needs the new rows:\n" + table
    for item in (
        f"deck={DECK:g}",
        f"siteAngle={DEGREES:g}*tau/360.",
        f"stairsX={STAIR_X:g}",
        "origin{%d.,%d.}" % ORIGIN,
        f"goalY={GOAL_Y:g}",
        "goalH=deck+3.0395",
        "ringR=.2325",
        f"postY={POST:g}",
        "world(stairsX,-110.)",
        "world(stairsX,-100.36)",
        "court(i,0.,-6.)",
    ):
        assert compact(item) in src, f"FengCourt.h layout differs at {item}"


if __name__ == "__main__":
    verify_header()
    for index, court in enumerate(COURTS):
        print(index, WAYS[index], court.xy(0, -GOAL_Y), court.xy(0, GOAL_Y), GOAL_H)
