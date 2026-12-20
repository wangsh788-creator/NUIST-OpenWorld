"""Generate the campus comparison atlas from the same buffers the game uses.

The official site uses a perspective view. Its pixel addresses identify entries,
not ground coordinates. Do not snap buildings to a roof pin or measure from it.
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from collections import Counter
from pathlib import Path

from shapely.geometry import Polygon, LineString, box
from shapely.ops import unary_union


ROOT = Path(__file__).resolve().parents[1]
MODEL = ROOT / "Models/CampusSurvey"
ASSETS = ROOT / "Play/assets"
DEST = ROOT / "artifacts/CampusAtlas"
VALLEY = {"气象谷美食城", *("气象谷%d号楼" % i for i in (1, 2, 3, 4, 6))}
MAP = "https://map.nuist.edu.cn/"
PLAY = [
    ("东苑篮球场", "10020", "篮球", 16, "东苑投篮"),
    ("西苑篮球场", "10143", "篮球", 10, "西苑投篮"),
    ("文园篮球场", "", "篮球", 6, "文园投篮"),
    ("风云赛场篮球场", "10346", "篮球", 8, "风云投篮"),
    ("东苑体育馆", "10002", "室内篮球", 1, "体育馆投篮"),
    ("东苑田径场", "10152", "足球", 1, "东苑射门"),
    ("中苑主田径场", "10081", "足球", 1, "中苑射门"),
    ("西苑操场", "10256", "足球", 1, "西苑射门"),
    ("风云足球场", "10346", "足球", 1, "风云射门"),
]
VENUES = {pid: name for name, pid, *_ in PLAY if pid}
VENUES.update({"10346": "风云赛场", "10242": "西苑网球场", "10243": "西苑排球场"})
SIGHTS = {
    "10331": "气象观测基地",
    "10259": "范仲淹像",
    "10264": "见山园雕塑群",
    "10263": "天鹅湖音乐台",
    "10265": "院士林",
    "10323": "李白雕像",
    "10260": "藕舫园",
    "10214": "长望塔",
    "10257": "南气园",
    "10254": "往昔园",
    "10321": "文畅人行通道",
}


def read_table(name, key):
    with (MODEL / name).open(encoding="utf-8-sig", newline="") as file:
        rows = list(csv.DictReader(file))
    lookup = {r[key]: r for r in rows}
    if len(lookup) != len(rows) or "" in lookup:
        raise ValueError(f"Missing or duplicate {key} in {name}")
    return lookup


def write_table(dest, header, rows):
    with dest.open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f)
        w.writerow(header)
        w.writerows(rows)


def scope(d):
    campus = unary_union([Polygon(p).buffer(0) for p in d["campus"]])
    return {
        code: (name, h, p)
        for name, h, p, code, *_ in d["buildings"]
        if name in VALLEY or campus.intersects(Polygon(p).buffer(0))
    }


def catalog(d):
    official = read_table("atlas_points.csv", "pid")
    links = read_table("atlas_links.csv", "code")
    records = scope(d)
    if links.keys() != records.keys():
        raise ValueError(("Review new or orphaned footprint IDs", links.keys() ^ records.keys()))
    keyed = {}
    blocks = []
    for code, row in links.items():
        name, h, ring = records[code]
        pid, ref = row["official_id"], row["ref_id"]
        title = official[pid]["label"].strip() if pid else ""
        if pid and pid in keyed:
            raise ValueError(f"Do not assign {pid} to two game buildings")
        if pid:
            keyed[pid] = row
        if ref and ref not in official:
            raise KeyError(ref)
        if name and row["label"] != name.replace("文苑", "文园").replace(
            "幢", "栋" if name.startswith("文") else "幢"
        ):
            raise ValueError(f"Check {name} vs {row['label']}")
        if row["photo"] and not row["photo"].startswith(MAP + "photos/large/"):
            raise ValueError(f"Not an official photo for {code}")
        if row["source"] and (
            not row["source"].startswith("https://") or ".nuist.edu.cn/" not in row["source"]
        ):
            raise ValueError(code)
        parts = d["surveyPlans"].get(code, [ring])
        centroid = unary_union([Polygon(p).buffer(0) for p in parts]).centroid
        blocks.append(
            dict(
                **row,
                title=title,
                ref_title=official[ref]["label"].strip() if ref else "",
                raw=name,
                x=round(centroid.x, 2),
                z=round(centroid.y, 2),
                h=h,
                rings=parts,
            )
        )
    return blocks, official, keyed


def index_row(o, keyed):
    pid = o["pid"]
    if pid in keyed:
        r = keyed[pid]
        return r["relation"], r["label"], r["code"], r["note"]
    if pid in VENUES:
        n = VENUES[pid]
        if pid == "10346":
            note = "同一条目对应8片篮球场和1片足球场。"
        elif pid in ("10242", "10243"):
            note = "保留相应的网球或排球边线与球网。"
        elif "篮球" in n:
            note = "一处校图条目对应游戏中的多片独立篮球场。"
        else:
            note = "含一片可以踢球的足球场。"
        return "室外场地", n, "", note
    if pid == "10268" or "毓园" in o["label"]:
        return "主图范围外", "", "", "未纳入本次主校区游戏地图。"
    if pid in SIGHTS:
        return "场景标记", SIGHTS[pid], "", "按景观或设施登记，不独立计楼。"
    if o["category"] == "文化风景":
        return "景观条目", "", "", "保留校图目录，未作为独立楼体认定。"
    if o["category"] in ("校内医疗", "食堂餐厅"):
        lane = "长望西街" if int(o["map_u"]) < 19000 else "中苑餐饮街区"
        note = "店名用于校图检索。铺位分隔与现有租户未逐店复刻。"
        if o["label"] == "德克士":
            note += "游戏往昔园旁另有玩家指定的小屋。"
        return "商户条目", lane, "", note
    raise ValueError(o)


def ground_rows(d):
    pois = {r[0]: r[1:3] for r in d["pois"]}
    rows = [
        dict(label=n, pid=pid, kind=k, count=count, x=pois[n][0], z=pois[n][1], centers=[], image=image)
        for n, pid, k, count, image in PLAY
    ]
    for kind, ring, *_ in d["fields"]:
        if kind not in ("soccer", "basketball"):
            continue
        pt = Polygon(ring).centroid
        sport = "足球" if kind == "soccer" else "篮球"
        row = min(
            (r for r in rows if r["kind"] == sport), key=lambda r: (r["x"] - pt.x) ** 2 + (r["z"] - pt.y) ** 2
        )
        row["centers"].append([round(pt.x, 2), round(pt.y, 2)])
    for row in rows:
        if row["kind"] == "室内篮球":
            continue
        if len(row["centers"]) != row["count"]:
            raise ValueError(row)
    return rows


def build(assets=ASSETS, dest=DEST, strict=True):
    dest.mkdir(parents=True, exist_ok=True)
    src = (assets / "campus.json").read_bytes()
    d = json.loads(src)
    blocks, official, keyed = catalog(d)
    grounds = ground_rows(d)
    if strict:
        photos = [dest / "楼宇实机" / (r["code"] + ".png") for r in blocks]
        photos.extend(dest / "实机核对" / (r["image"] + ".png") for r in grounds)
        for pic in photos:
            if not pic.exists() or pic.stat().st_size < 5000:
                raise FileNotFoundError(pic)
    write_table(
        dest / "逐栋对照.csv",
        [
            "游戏索引",
            "核对名",
            "游戏原名",
            "别名",
            "区域",
            "分类",
            "校图编号",
            "校图原名",
            "对应关系",
            "参照编号",
            "参照项",
            "修改",
            "说明",
            "游戏中心X",
            "游戏中心Z",
            "模型标注高（米）",
            "UE实机",
            "校方照片",
            "校方补充",
        ],
        [
            [
                r[k]
                for k in (
                    "code",
                    "label",
                    "raw",
                    "alias",
                    "region",
                    "category",
                    "official_id",
                    "title",
                    "relation",
                    "ref_id",
                    "ref_title",
                    "work",
                    "note",
                    "x",
                    "z",
                    "h",
                )
            ]
            + ["楼宇实机/" + r["code"] + ".png", r["photo"], r["source"]]
            for r in blocks
        ],
    )
    points = [
        [pid, o["category"], o["label"], *index_row(o, keyed), o["map_u"], o["map_v"], MAP]
        for pid, o in official.items()
    ]
    write_table(
        dest / "校图点位.csv",
        [
            "校图编号",
            "原分类",
            "校图原名",
            "核对分类",
            "游戏对应",
            "索引",
            "说明",
            "校图U",
            "校图V",
            "地图入口",
        ],
        points,
    )
    write_table(
        dest / "球场坐标.csv",
        ["游戏场地", "校图编号", "项目", "组内序号", "X", "Z", "坐标含义"],
        [
            [r["label"], r["pid"], r["kind"], i + 1, *p, "室外中心" if r["centers"] else "体育馆外入口"]
            for r in grounds
            for i, p in enumerate(r["centers"] or [[r["x"], r["z"]]])
        ],
    )
    bounds = box(-3200, -174, -978, 1075)
    roads = [
        [round(w, 2), [[round(x, 1), round(z, 1)] for x, z in q]]
        for w, _, _, p, _ in d["roads"] + d["landmarkPaths"] + d["shopPaths"] + d["lotusPaths"]
        if len(p) > 1
        and (q := list(LineString(p).simplify(0.34).coords))
        and bounds.intersects(LineString(q))
    ]
    digest = hashlib.sha256(src).hexdigest()
    data = dict(
        blocks=blocks,
        grounds=grounds,
        campus=d["campus"],
        water=d["water"],
        stand=d["westStand"],
        roads=roads,
        fields=d["fields"],
        sha=digest,
        points=len(points),
        plazas=[r[1] for r in d["plazas"]],
        sights=[r[:3] for r in d["pois"] if r[0] in SIGHTS.values()],
    )
    template = (MODEL / "atlas.html").read_text("utf8")
    body = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c")
    assert template.count("__CAMPUS_ATLAS__") == 1
    (dest / "逐栋核对.html").write_text(template.replace("__CAMPUS_ATLAS__", body), encoding="utf-8")
    print("Footprints", len(blocks), "bound", len(keyed), "photos", sum(bool(r["photo"]) for r in blocks))
    print("Map directory", len(points), dict(Counter(p[3] for p in points)))
    print("Gameplay", [(r["label"], r["count"]) for r in grounds], digest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--assets", type=Path, default=ASSETS)
    parser.add_argument("--out", type=Path, default=DEST)
    parser.add_argument(
        "--preview", action="store_true", help="Allow missing screenshot files while laying out the page"
    )
    args = parser.parse_args()
    build(args.assets, args.out, not args.preview)
