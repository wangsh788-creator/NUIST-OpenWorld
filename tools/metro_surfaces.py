"""Original, locally typeset S8 station graphics. No downloaded artwork."""

from pathlib import Path
from functools import lru_cache
import math, random, io
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 4096, 2048
NAVY = "#10314a"
BLUE = "#15577c"
PALE = "#e7f4f3"
WHITE = "#fbfdf6"
ORANGE = "#f38031"
INK = "#133b4a"
AQUA = "#42ddca"
GOLD = "#f9cf50"
TEAL = "#067d83"
GREEN = "#158363"
AREAS = {
    "welcome": (0, 0, 1024, 512),
    "cloud": (1024, 0, 1024, 512),
    "radar": (2048, 0, 1024, 512),
    "travel": (3072, 0, 1024, 512),
    "ticket": (0, 512, 512, 512),
    "tap": (512, 512, 256, 256),
    "arrows": (768, 512, 128, 128),
    "stop": (896, 512, 128, 128),
    "toilet": (768, 640, 256, 128),
    "emergency": (512, 768, 256, 256),
    "alert": (768, 768, 256, 256),
    "stone": (1024, 512, 512, 512),
    "ceiling": (1536, 512, 512, 512),
    "nuist_map": (2048, 512, 1024, 512),
    "xie_map": (3072, 512, 1024, 512),
    "nuist_line": (0, 1024, 2048, 256),
    "xie_line": (2048, 1024, 2048, 256),
    "exit_nuist": (0, 1280, 1024, 256),
    "exit_west": (1024, 1280, 1024, 256),
    "exit_east": (2048, 1280, 1024, 256),
    "entrance": (3072, 1280, 1024, 256),
    "way_in": (0, 1536, 512, 256),
    "way_out": (512, 1536, 512, 256),
    "down": (1024, 1536, 512, 256),
    "up": (1536, 1536, 512, 256),
    "floor_out": (2048, 1536, 256, 256),
    "floor_in": (2304, 1536, 256, 256),
    "seat": (2560, 1536, 256, 256),
    "bag": (2816, 1536, 256, 256),
    "caution": (3072, 1536, 512, 256),
    "information": (3584, 1536, 512, 256),
    "both": (0, 1792, 2048, 256),
    "sales": (2048, 1792, 1024, 256),
    "north": (3072, 1792, 512, 256),
    "south": (3584, 1792, 512, 256),
}


@lru_cache(None)
def face(size, en=False):
    return ImageFont.truetype("C:/Windows/Fonts/" + ("arialbd.ttf" if en else "msyhbd.ttc"), size)


class Panel:
    def __init__(self, name, bg):
        self.x, self.y, self.w, self.h = AREAS[name]
        self.im = Image.new("RGB", (self.w, self.h), bg)
        self.d = ImageDraw.Draw(self.im)
        self.rect = self.d.rectangle
        self.line = self.d.line

    def text(self, x, y, txt, size, col=INK, en=False, limit=0, anchor="mm"):
        while size > 8:
            f = face(size, en)
            if not limit or self.d.textlength(txt, font=f) < limit:
                break
            size -= 1
        self.d.text((x, y), txt, font=f, fill=col, anchor=anchor)

    def dot(self, x, y, r, c):
        self.d.ellipse((x - r, y - r, x + r, y + r), fill=c)

    def capsule(self, x, y, w, h, c, r=12):
        self.d.rounded_rectangle((x, y, x + w, y + h), radius=r, fill=c)

    def badge(self, x, y, scale=1):
        self.capsule(x, y, 113 * scale, 80 * scale, ORANGE, 14 * scale)
        self.text(x + 57 * scale, y + 42 * scale, "S8", round(59 * scale), WHITE, True)

    def arrow(self, x, y, r, angle=0, color=WHITE):
        c, s = math.cos(angle), math.sin(angle)
        pts = [
            (-1, -0.19),
            (0.28, -0.19),
            (-0.16, -0.69),
            (0.13, -0.96),
            (1, 0),
            (0.13, 0.96),
            (-0.16, 0.69),
            (0.28, 0.19),
            (-1, 0.19),
        ]
        self.d.polygon([(x + r * (a * c - b * s), y + r * (a * s + b * c)) for a, b in pts], fill=color)

    def finish(self, atlas):
        atlas.paste(self.im, (self.x, self.y))

    def gradient(self, top, bottom):
        a, b = bytes.fromhex(top), bytes.fromhex(bottom)
        for y in range(self.h):
            t = y / (self.h - 1)
            self.line((0, y, self.w, y), tuple(round(x + (z - x) * t) for x, z in zip(a, b)))


def tile_art(out):
    rng = np.random.default_rng(219)
    a = Panel("stone", WHITE)
    y, x = np.mgrid[0:512, 0:512]
    wave = np.sin(x * 0.029 + np.cos(y * 0.066) + y * 0.042) + 0.8 * np.cos(y * 0.075)
    vals = rng.normal(0, 3.8, (512, 512)) + wave * 1.42
    for j in range(2):
        for i in range(2):
            vals[256 * i : 256 * (i + 1), 256 * j : 256 * (j + 1)] += rng.uniform(-5, 4)
    for v in (128, 384):
        vals[v : v + 2, :] -= 41
        vals[:, v : v + 2] -= 41
        vals[v + 2, :] += 17
        vals[:, v + 2] += 17
    a.im = Image.fromarray(
        np.clip(vals[:, :, None] + np.array([199, 201, 196]), 0, 255).astype("uint8")
    )
    a.finish(out)
    a = Panel("ceiling", "#627781")
    for x in range(0, 512, 32):
        a.rect((x, 0, x + 26, 511), "#e5e8e4")
        a.line((x + 26, 0, x + 26, 511), "#9aa4a9", 3)
    for y in (140, 396):
        a.line((0, y, 511, y), "#96a4a9", 2)
    a.finish(out)


def campus_mural(out):
    a = Panel("welcome", WHITE)
    a.gradient("075792", "87d4e1")
    a.dot(789, 175, 112, "#ffe692")
    for x, y, k in [(725, 154, 1), (886, 106, 0.55), (453, 289, 0.5), (104, 352, 1)]:
        for j, r in enumerate((20, 30, 41, 25, 18)):
            a.dot(x + 35 * j * k, y - r * 0.2, r * k, "#deeff1")
    for i in range(15):
        x = i * 77
        y = 386 - (i * 173) % 68
        a.rect((x, y, x + 65, 520), "#5aabc8")
        for j in range(5):
            a.line((x + 7, y + 8 + j * 13, x + 57, y + 8 + j * 13), "#98cede", 5)
    for x, w, top in [(398, 178, 343), (851, 173, 343), (566, 294, 247)]:
        a.rect((x, top, x + w, 500), "#fff9e4")
        a.rect((x - 7, top - 9, x + w + 7, top + 3), "#285e7a")
        for y in range(top + 14, 474, 28):
            for j in range(x + 11, x + w - 15, 27):
                a.rect((j, y, j + 17, y + 14), "#246f9c")
    a.rect((696, 199, 732, 242), "#135175")
    a.rect((657, 193, 766, 205), WHITE)
    a.dot(713, 160, 48, WHITE)
    for x in [679, 693, 713, 733, 747]:
        a.line((x, 141, x, 185), "#a4cdd1", 2)
    for y in [139, 156, 173, 190]:
        a.line((684, y, 742, y), "#99c0c7", 2)
    a.rect((684, 351, 745, 499), "#215774")
    for x in (387, 484, 529, 872, 938, 1002):
        a.dot(x, 437, 43, TEAL)
        a.dot(x - 21, 444, 34, "#188d86")
    a.rect((0, 473, 1024, 512), NAVY)
    a.text(50, 68, "NUIST     /     NANJING", 31, WHITE, True, anchor="lm")
    a.text(43, 175, "你好，新同学", 87, WHITE, False, 526, "lm")
    a.text(49, 266, "从这里，走进南信大", 40, "#fff2b5", False, 437, "lm")
    a.text(47, 492, "南 京 信 息 工 程 大 学", 21, WHITE, anchor="lm")
    a.finish(out)


def science(out):
    a = Panel("cloud", "#e7eff0")
    a.text(42, 54, "抬头看云", 64, NAVY, anchor="lm")
    a.text(975, 55, "气象小课堂  /  01", 29, TEAL, anchor="rm")
    for j, (name, sub, desc) in enumerate(
        [
            ("卷云", "CIRRUS", "细丝轻盈，常在高空"),
            ("积云", "CUMULUS", "顶部隆起，像棉花团"),
            ("层云", "STRATUS", "低而平展，铺成一片"),
        ]
    ):
        x = 35 + j * 322
        a.capsule(x, 124, 307, 335, WHITE, 16)
        a.capsule(x, 124, 307, 160, ["#3c80b3", "#529ad0", "#769bad"][j], 16)
        if j == 0:
            for i in range(7):
                a.d.arc((x + 36, 149 + i * 5, x + 346, 266 + i * 5), 188, 268, fill=PALE, width=4)
        if j == 1:
            for dx, dy, r in [
                (70, 220, 22),
                (109, 201, 39),
                (160, 186, 42),
                (222, 211, 32),
                (250, 222, 20),
            ]:
                a.dot(x + dx, dy, r, WHITE)
            a.capsule(x + 51, 211, 213, 33, WHITE)
        if j == 2:
            for i in range(6):
                a.capsule(x + 21 + (i * 13) % 45, 156 + i * 17, 217 + (i * 9) % 25, 19, "#d8e6eb", 8)
        a.text(x + 152, 329, name, 44)
        a.text(x + 152, 371, sub, 19, TEAL, True)
        a.text(x + 152, 419, desc, 24, INK, False, 287)
    a.finish(out)
    a = Panel("radar", NAVY)
    a.gradient("0b304b", "16556b")
    a.text(41, 64, "气象雷达如何看雨？", 52, WHITE, anchor="lm")
    a.text(975, 55, "气象小课堂  /  02", 29, AQUA, anchor="rm")
    for r in range(40, 181, 40):
        a.d.ellipse((249 - r, 293 - r, 249 + r, 293 + r), outline="#50849c", width=2)
    for i in range(12):
        angle = math.pi * i / 6
        a.line((249, 293, 249 + 160 * math.cos(angle), 293 + 160 * math.sin(angle)), "#538997", 2)
    for i in range(65):
        k = math.sin(i * 0.16)
        a.dot(124 + i * 3.8, 324 + k * 37 - i * 1.29, 22 + 7 * math.sin(i * 0.3), "#49d5b8")
    for i in range(22, 39):
        a.dot(124 + i * 3.8, 324 + math.sin(i * 0.16) * 37 - i * 1.29, 16, "#f5ce4c")
    a.dot(242, 245, 12, "#ff7660")
    a.line((249, 293, 372, 190), "#b1edc3", 5)
    a.text(493, 165, "回波里的秘密", 42, WHITE, anchor="lm")
    for j, line in enumerate(
        [
            "雷达向空中发射电磁波，",
            "雨滴会把部分能量散射回来。",
            "测量回波的时间和强弱，",
            "就能判断降水的位置与强度。",
        ]
    ):
        a.text(493, 236 + 46 * j, line, 30, PALE, limit=497, anchor="lm")
    a.text(493, 459, "S8   •   南京信息工程大学", 26, AQUA, anchor="lm")
    a.finish(out)
    a = Panel("travel", WHITE)
    a.rect((0, 0, 1023, 108), NAVY)
    a.text(46, 54, "乘车指南", 53, WHITE, anchor="lm")
    a.text(974, 59, "TRAVEL GUIDE", 28, AQUA, True, anchor="rm")
    for i, (name, caption) in enumerate(
        [
            ("购票进站", "扫码过闸或使用车票"),
            ("按线候车", "黄线后等候，先下后上"),
            ("有序出站", "沿指示牌前往出口"),
        ]
    ):
        x = 186 + i * 328
        a.dot(x, 208, 61, [TEAL, ORANGE, BLUE][i])
        a.text(x, 211, str(i + 1), 67, WHITE, True)
        a.text(x, 333, name, 40)
        a.text(x, 395, caption, 24, BLUE, limit=298)
        if i < 2:
            a.arrow(x + 159, 205, 25, 0, "#8ab2bc")
    a.finish(out)


def equipment(out):
    a = Panel("ticket", WHITE)
    a.rect((0, 0, 511, 101), BLUE)
    a.text(28, 49, "请选择目的地", 43, WHITE, anchor="lm")
    a.badge(392, 21, 0.79)
    a.text(32, 149, "宁天线    单程票", 28, TEAL, anchor="lm")
    a.line((33, 217, 480, 217), ORANGE, 12)
    for i in range(7):
        x = 51 + 67 * i
        a.dot(x, 217, 17, INK)
        a.dot(x, 217, 10, AQUA if i == 3 else WHITE)
    for i, name in enumerate(["信息工程大学", "卸甲甸", "金牛湖", "长江大桥北"]):
        x = 22 + i % 2 * 236
        y = 266 + i // 2 * 78
        a.capsule(x, y, 227, 65, "#d5eaee")
        a.text(x + 113, y + 30, name, 30)
    a.rect((0, 440, 511, 511), TEAL)
    a.text(256, 475, "中文      /      English", 31, WHITE)
    a.finish(out)
    a = Panel("tap", "#0d242f")
    a.capsule(34, 36, 131, 83, AQUA, 14)
    a.rect((36, 53, 163, 68), INK)
    for j in range(3):
        a.d.arc((129, 42 - 14 * j, 178 + 18 * j, 108 + 14 * j), -64, 64, AQUA, 7)
    a.text(128, 165, "请刷卡", 36, WHITE)
    a.text(128, 213, "TAP HERE", 25, AQUA, True)
    a.finish(out)
    a = Panel("arrows", "#0c262b")
    a.arrow(64, 64, 46, -math.pi / 2, "#61ffab")
    a.finish(out)
    a = Panel("stop", "#11232a")
    a.dot(64, 64, 46, "#ed5231")
    a.rect((26, 53, 102, 74), WHITE)
    a.finish(out)
    for name, text, col in [("emergency", "消火栓", "#bc3c31"), ("alert", "紧急呼叫", "#dd5a37")]:
        a = Panel(name, col)
        a.text(128, 80, text, 47, WHITE, limit=221)
        a.text(128, 154, "FIRE" if name == "emergency" else "HELP", 38, WHITE, True)
        a.rect((33, 208, 223, 216), WHITE)
        a.finish(out)
    a = Panel("toilet", NAVY)
    a.text(128, 65, "卫生间", 45, WHITE)
    a.finish(out)


def station_boards(out):
    for tag, cn, en, west in [
        ("nuist", "信息工程大学", "NUIST", "南京信息工程大学"),
        ("xie", "卸甲甸", "XIEJIADIAN", "2 号口"),
    ]:
        a = Panel(tag + "_map", WHITE)
        a.rect((0, 0, 1024, 106), NAVY)
        a.badge(19, 14, 0.95)
        a.text(164, 51, cn, 54, WHITE, anchor="lm")
        a.text(977, 55, "站区导向图", 36, GOLD, anchor="rm")
        a.text(520, 148, "本站区间  /  LINE S8", 24, TEAL)
        a.line((64, 219, 957, 219), ORANGE, 13)
        for i, n in enumerate(["长江大桥北方向", "信息工程大学", "卸甲甸", "金牛湖方向"]):
            x = [149, 402, 655, 882][i]
            if i in (1, 2):
                a.dot(x, 219, 29, NAVY)
                a.dot(x, 219, 20, ORANGE if n == cn else WHITE)
            else:
                a.arrow(x + (-64 if i == 0 else 49), 219, 22, math.pi if i == 0 else 0, ORANGE)
            a.text(x, 275, n, 32, INK if n != cn else TEAL, limit=218)
        a.capsule(31, 335, 470, 130, TEAL)
        a.capsule(521, 335, 470, 130, BLUE)
        a.text(272, 380, "2   " + west if tag == "nuist" else "2    出口", 36, WHITE)
        a.text(266, 431, "EXIT  2", 25, PALE, True)
        a.text(757, 380, "1    出口", 37, WHITE)
        a.text(757, 431, "EXIT  1", 25, PALE, True)
        a.finish(out)
        a = Panel(tag + "_line", WHITE)
        a.rect((0, 198, 2047, 255), ORANGE)
        a.badge(28, 48, 1.38)
        a.text(1024, 76, cn, 107, NAVY)
        a.text(1024, 158, en, 44, TEAL, True)
        a.line((55, 224, 1993, 224), WHITE, 6)
        for k in range(11):
            x = 244 + 156 * k
            a.dot(x, 224, 16 if k == 5 else 11, NAVY)
            a.dot(x, 224, 10 if k == 5 else 7, GOLD if k == 5 else WHITE)
        a.text(400, 87, "宁天线", 49)
        a.text(1640, 87, "南京地铁", 49)
        a.text(400, 152, "LINE  S8", 31, TEAL, True)
        a.text(1640, 152, "NANJING METRO", 31, TEAL, True)
        a.finish(out)
    for key, num, name, sub in [
        ("exit_nuist", "2", "南京信息工程大学", "EXIT   /   NUIST"),
        ("exit_east", "1", "出站", "EXIT"),
        ("exit_west", "2", "出站", "EXIT"),
        ("entrance", "S8", "进站乘车", "ENTRANCE"),
    ]:
        a = Panel(key, "#0d303a")
        a.capsule(32, 32, 188, 192, GOLD if num != "S8" else ORANGE, 26)
        a.text(125, 135, num, 130, INK if num != "S8" else WHITE, True, 145)
        a.text(545, 90, name, 78, WHITE, limit=561)
        a.text(545, 187, sub, 42, GOLD, True)
        a.arrow(913, 129, 65, -math.pi * 0.5, GOLD)
        a.finish(out)
    for key, label, en, clr in [
        ("way_in", "进站", "ENTRY", AQUA),
        ("way_out", "出站", "EXIT", GOLD),
        ("down", "出站下楼", "EXIT", GOLD),
        ("up", "上楼乘车", "PLATFORM", AQUA),
        ("caution", "小心台阶", "WATCH YOUR STEP", GOLD),
        ("information", "服务中心", "INFORMATION", AQUA),
        ("north", "往金牛湖", "JINNIUHU", WHITE),
        ("south", "往长江大桥北", "CHANGJIANGDAQIAOBEI", WHITE),
    ]:
        a = Panel(key, NAVY)
        a.rect((0, 0, 511, 15), ORANGE if clr == WHITE else clr)
        a.text(256, 102, label, 85, clr, limit=455)
        a.text(256, 193, en, 37, WHITE, True, 450)
        a.finish(out)
    for key, col, txt in [("floor_out", GOLD, "出站"), ("floor_in", AQUA, "进站")]:
        a = Panel(key, NAVY)
        a.arrow(128, 82, 59, -math.pi / 2, col)
        a.text(128, 187, txt, 50, WHITE)
        a.finish(out)
    for key, cn, en in [("seat", "爱心座", "PRIORITY"), ("bag", "宽通道", "WIDE AISLE")]:
        a = Panel(key, TEAL)
        a.text(128, 98, cn, 58, WHITE)
        a.text(128, 178, en, 31, WHITE, True, 227)
        a.finish(out)
    a = Panel("both", NAVY)
    a.rect((0, 0, 2047, 10), ORANGE)
    for x, num in [(214, "1"), (1702, "2")]:
        a.capsule(x, 34, 162, 179, GOLD, 18)
        a.text(x + 81, 128, num, 132, INK, True)
    a.arrow(102, 124, 65, math.pi, GOLD)
    a.arrow(1952, 124, 65, 0, GOLD)
    a.text(565, 124, "出口", 86, WHITE)
    a.text(1516, 124, "出口", 86, WHITE)
    a.text(1024, 91, "站   厅", 76, AQUA)
    a.text(1024, 179, "CONCOURSE", 41, WHITE, True)
    a.finish(out)
    a = Panel("sales", BLUE)
    a.badge(29, 47, 1.95)
    a.text(646, 85, "自助售票", 100, WHITE)
    a.text(647, 189, "TICKET  MACHINES", 48, PALE, True)
    a.finish(out)


def generate():
    out = Image.new("RGB", (WIDTH, HEIGHT), NAVY)
    for f in [tile_art, campus_mural, science, equipment, station_boards]:
        f(out)
    sink = io.BytesIO()
    out.save(sink, format="PNG", compress_level=7)
    for folder in ("Play/art", "Unreal/Content/Campus/art"):
        path = ROOT / folder / "metrohall.png"
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_bytes(sink.getvalue())
    print("Station artwork", len(AREAS), "panels", sink.tell(), "bytes")


if __name__ == "__main__":
    generate()
