"""Compile the local playable map and all original meshes."""

import json
import sys

from shapely.geometry import Polygon
from shapely.ops import unary_union

from campus import (
    D as campus_data,
    m as terrain,
    assets,
    prep_lands,
    bake_tunnels,
    waters,
    collect_roads,
    facades,
    bake_roads,
    po,
)
from geometry import ROOT, MapPack
import landscape, central_track, feng_field
import media
import street_detail
import venue_finish
import skyline
import waterside
import facade_skin
import qinyuan_halls, west_square, river_facades
import east_arch, wangxi, windbird
import east_hall, east_street, oufang_facade, wenda, terrain_source


def models():
    for group in ("Vehicles", "Avatar", "Metro"):
        for path in sorted((ROOT / "Models" / group).glob("*.json")):
            model = json.loads(path.read_text(encoding="utf8"))
            if not model.get("parts"):
                continue
            dest = assets / (("metro" if group == "Metro" else path.stem) + ".bin")
            pack = MapPack()
            pack.addmodel(model, "dynamic")
            pack.save(dest)


def campus():
    replacements = prep_lands()
    bake_tunnels()
    water = waters()
    drive, walk = collect_roads()
    blocks, detail_slots = facades(replacements, drive)
    field = landscape.sports(feng_field.REPLACED)
    hard, roads = bake_roads(drive, walk, field)
    paths = [Polygon(p).buffer(0) for p, h in campus_data["steps"] if len(p) > 2]
    paths.extend(Polygon(p).buffer(0) for p, h, b in campus_data["obstacles"] if len(p) > 2)
    landscape.furniture(roads, hard, water, unary_union([blocks, *paths]), field)
    _sports_and_landmarks()
    _finish_streets(roads, detail_slots)
    _write_campus()


def _sports_and_landmarks():
    po("东苑南门", -1351, 406, "gate", -0.136)
    po("东苑大门", -1123, 139.8, "gate", -1.3)
    po("信息工程大学站", -1119, 437, "metro", 0.248)
    po("2 号口", -1170, 463, "metro", -1.38)
    po("卸甲甸站", -775, -915, "metro", 0.246)
    po("气象楼广场", -1530, 252, "story", -0.137)
    po("东中苑通道", -1797, 208, "tunnel", -1.69)
    po("中国气象谷", -1876.5, 457.7, "spot", 1.47)
    po("体育馆南广场", -1316.9, 93.48, "sport", -0.149)
    po("东苑田径场", -1230, -4, "sport")
    feng_field.bake()
    po("西苑操场", -2864, 560, "sport")
    po("樱花大道", -2326, 473, "spot", 1.38)
    po("西苑观测场", -2704, 277, "spot")
    po("龙山北路", -1256, 469, "road", -1.4)
    po("中苑老校门", -1885.576, 393.448, "gate", -0.1304)
    po("行政楼车库", -1376.082, 283.438, "parking", -0.1654)
    po("行政楼花坛", -1381, 297, "spot", -1.48)
    po("南门电动车位", -1365, 390, "parking", -0.13)
    po("校外取车点", -1348.1, 430.2, "parking", -0.1695)
    central_track.bake()


def _finish_streets(roads, detail_slots):
    # 烘焙次序也是存档里的物件顺序。新场景追加到最后，替换已有建筑时用预留的槽位。
    street_detail.bake(terrain)
    venue_finish.bake(terrain)
    skyline.bake(terrain)
    waterside.bake(terrain, campus_data)
    facade_skin.paths(terrain, campus_data, roads.union(wenda.EXCAVATION))
    qinyuan_halls.bake(terrain, campus_data, roads)
    west_square.bake(terrain, campus_data, roads)
    river_facades.place_winter_trees(terrain, campus_data)
    east_arch.bake(terrain, campus_data, roads)
    wangxi.bake(terrain, campus_data, roads)
    windbird.bake(terrain, campus_data, roads)
    east_hall.bake(terrain, campus_data, roads, detail_slots["862952691"])
    east_street.bake(terrain, campus_data, roads)
    oufang_facade.bake(terrain, campus_data, roads, detail_slots["1114839562"])
    wenda.finish(terrain, campus_data, roads)
    import lotus_walk, beichen, wenyuan_gate, changwang

    wenyuan_gate.bake(terrain, campus_data, roads)
    lotus_walk.bake(terrain, campus_data, roads)
    beichen.bake(terrain, campus_data, roads, detail_slots[beichen.SITE])
    changwang.bake(terrain, campus_data, roads, detail_slots[changwang.SITE])
    import qinyuan_lane, wenzheng_lawn, wenzheng_tower

    qinyuan_lane.bake(terrain, campus_data, roads, detail_slots)
    wenzheng_lawn.bake(terrain, campus_data, roads)
    wenzheng_tower.bake(terrain, campus_data, roads)
    wangxi.shop_planters(terrain, campus_data, roads)
    po("南气园", -1840.815, 199.948, "spot", -0.125)
    po("往昔园", -1850.02, 252.15, "spot", -0.045)
    for name, plan, approach, yaw in campus_data.get("pairedHalls", []):
        po(name, *approach, "commons", yaw)
    po("长望塔", -2094.598, 120.075, "spot", -1.742)
    po("藕舫园", -1979.09826, 124.75231, "spot", -1.74279)
    po("文园社区", -3045.08, 301.04, "spot", 1.04666)
    po("范仲淹像", *wenzheng_lawn.plan(0, wenzheng_lawn.PEDESTAL + 3.25), "spot", -wenzheng_lawn.A)
    # Keep the label on the pavement facing the doors, not inside the shop.
    po("德克士", *wangxi.shop_entry(), "spot", wangxi.YAW)
    import survey_sites

    survey_sites.place(terrain, campus_data, roads)
    import jianshan, north_campus, east_renewal, campus_rows

    jianshan.bake(terrain, campus_data, detail_slots, roads)
    north_campus.bake(terrain, campus_data, detail_slots, roads)
    east_renewal.bake(terrain, campus_data, detail_slots, roads)
    campus_rows.bake(terrain, campus_data, detail_slots)
    if any(slot is None for slot in campus_data["facadeSolids"]):
        raise ValueError("A replacement facade is missing a contact surface")
    import ballgrounds

    ballgrounds.check_layout()
    ballgrounds.contacts(campus_data)
    import survey_planting

    survey_planting.plant(terrain, campus_data, roads)
    import atlas_labels

    atlas_labels.bake(terrain, campus_data, roads)
    import west_courts

    west_courts.bake(terrain, campus_data, roads)
    import swan_lake

    swan_lake.bake(terrain, campus_data, roads)
    import campus_entries

    campus_entries.bake(terrain, campus_data)
    import changwang_west

    changwang_west.bake(terrain, campus_data, roads)
    import quarter_details

    quarter_details.bake(terrain, campus_data, roads)


def _write_campus():
    terrain.save(assets / "terrain.bin", share_static_vertices=True)
    terrain_source.export(assets / "terrain.bin")
    assets.joinpath("campus.json").write_text(
        json.dumps(campus_data, ensure_ascii=False, separators=(",", ":")), encoding="utf8"
    )
    print({k: len(v) for k, v in campus_data.items() if isinstance(v, list)})


def transit():
    import metro

    metro.bake()


if __name__ == "__main__":
    jobs = {"media": media.main, "models": models, "campus": campus, "transit": transit}
    opt = sys.argv[1:] or list(jobs)
    for name in opt:
        if name not in jobs:
            raise ValueError(name)
        jobs[name]()
    if "campus" in opt:
        # Refresh the M panel and minimap after baking, while the OSM extract
        # is loaded. Packaged builds can use the result without source data.
        import cartography

        cartography.bake()
