"""Campus cladding atlas layout. Coordinates in source texels, top left origin."""

from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]
MATERIALS = ROOT / "Models/Surfaces"
LINKS = json.loads((MATERIALS / "approaches.json").read_text(encoding="utf8"))
PLATES = sorted(i for i, row in LINKS.items() if row["name"])
if len(PLATES) > 64:
    raise RuntimeError("Expand the label page before adding more names")


# The source map retains historical spelling. The rendered name agrees with
# the facilities office list. Do not infer numbers for unlabelled residences.
def display_name(name):
    return "文园13栋" if name == "文苑13栋" else name


# All swatches describe art direction and in-game navigation, not a survey.
# Six halls, with separate rear and end bays. Additional commercial blocks use
# the corresponding public dining finish but never get a dorm or dining plate.
HALLS = ("东苑食堂", "中苑新食堂", "中苑老食堂", "教职工食堂", "西苑新食堂", "西苑老食堂")
FOOD = {"东苑集装箱美食街": 0, "中苑美食城": 2, "1960街区": 4}
FOOD_COLOURS = (0x446462, 0x5C7260, 0x844A35, 0x516477, 0x4B6B77, 0x78563E)
HOUSE_COLOURS = (0x335B68, 0x455674, 0x365F59, 0x794C40)
STUDY_COLOURS = (0x58656B, 0x756759, 0x506976)
STUDY = {
    0: ("北辰楼", "启明楼", "基嘉楼", "长望楼", "南阶教室", "藕舫楼", "理政楼", "涉外楼", "医务室"),
    1: ("阅江楼", "揽江楼", "见山园", "国际教育学院", "南气宾馆", "风云剧场"),
    2: (
        "雷丁学院",
        "水云方",
        "大学生活动中心",
        "教职工活动中心",
        "科创1号楼",
        "科创2号楼",
        "科创3号楼",
        "科创4号楼",
        "明远楼",
    ),
}
STUDY_ROWS = {name: r for r, names in STUDY.items() for name in names}


def style(i, name, kind):
    if kind == "dormitory":
        row = {"沁": 0, "文": 1, "晖": 2, "硕": 3}.get(name[:1], 0)
        return "dorm", row, HOUSE_COLOURS[row]
    if name in HALLS or name in FOOD:
        row = HALLS.index(name) if name in HALLS else FOOD[name]
        return "college", row, FOOD_COLOURS[row]
    row = STUDY_ROWS.get(name, int(i) % 3)
    return "office", row, STUDY_COLOURS[row]


# A four-pixel gutter around each 512px module and a three-pixel gutter
# around each numbered plate protect trim, recess and lettering under mipmaps.
def tile(slot):
    return slot % 4 * 512 + 4, slot // 4 * 512 + 4, 504, 504


def plate(i):
    slot = PLATES.index(i)
    return slot % 8 * 256 + 3, 1536 + slot // 8 * 64 + 3, 250, 58


def uv(rect):
    x, y, w, h = rect
    l, r, b, t = (x + 0.5) / 2048, (x + w - 0.5) / 2048, 1 - (y + h - 0.5) / 2048, 1 - (y + 0.5) / 2048
    return l, b, r, b, r, t, l, t


# These pane rectangles coincide with the visible glass in the texture.
# Other panes preserve curtains and the small reflected highlights.
PANE = {"dorm": (83, 156, 145, 259), "office": (159, 130, 220, 238), "college": (166, 139, 239, 273)}

# Extra subcells of the office and food atlases.
PLASTER, TILE, GRANITE, FACADE = 12, 13, 14, 15
DOOR, CONDENSER, DINING, PAVERS = 8, 9, 10, 11
