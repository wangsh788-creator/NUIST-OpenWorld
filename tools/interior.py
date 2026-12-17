"""Typeset the single in-game dashboard and passenger display atlas."""

from pathlib import Path
from functools import lru_cache
from PIL import Image, ImageFont, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Unreal/Content/Campus/art/interior.png"
W, H = 1024, 2048
S = 2
INK = "#193344"
OLED = "#081622"
PAPER = "#f2f3e9"
ACCENT = "#ea7922"
GREEN = "#42b399"
MINT = "#81e1d8"
WHITE = "#edf7fc"
atlas = Image.new("RGB", (S * W, S * H), OLED)
g = ImageDraw.Draw(atlas)


@lru_cache(None)
def font(family, size):
    names = {"zh": "msyhbd.ttc", "latin": "arialbd.ttf", "plain": "arial.ttf"}
    return ImageFont.truetype(str(Path("C:/Windows/Fonts") / names[family]), round(size * S))


def rect(x, y, w, h, c):
    g.rectangle((x * S, y * S, (x + w) * S - 1, (y + h) * S - 1), fill=c)


def dot(x, y, r, c):
    g.ellipse(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S), fill=c)


def write(x, y, t, sz, color, face="zh", limit=0):
    while True:
        f = font(face, sz)
        a, b, c, d = g.textbbox((0, 0), t, font=f)
        if not limit or c - a <= S * limit:
            break
        sz -= 0.5
    g.text((round(x * S - (a + c) * 0.5), round(y * S - (b + d) * 0.5)), t, font=f, fill=color)


def passenger(row, south, stop, phase):
    y = row * 128
    rect(0, y, 1024, 128, PAPER)
    rect(10, y + 10, 108, 108, ACCENT)
    write(64, y + 58, "S8", 60, "white", "latin", 96)
    write(177, y + 38, ("下一站", "本站", "关门")[phase], 29, "#356873", limit=83)
    write(359, y + 37, ("信息工程大学", "卸甲甸")[stop], 45, INK, limit=241)
    write(813, y + 38, "开往  " + ("金牛湖", "长江大桥北")[south], 34, INK, limit=344)
    rect(157, y + 91, 826, 8, ACCENT)
    current = (13 - stop) if south else (5 + stop)
    for i in range(19):
        x = 157 + 826 * i / 18
        dot(x, y + 95, 14 if i == current else 9, INK)
        dot(
            x,
            y + 95,
            10 if i == current else 6,
            ACCENT if i == current else GREEN if i < current else PAPER,
        )


def instruments(bus):
    x = 512 * bus
    y = 1536
    rect(x, y, 512, 192, OLED)
    rect(x + 20, y + 20, 472, 2, "#386072")
    write(x + 256, y + 147, "km/h", 24, "#a1c4d4", "latin")
    write(x + 411, y + 90, "BUS" if bus else "N219", 23, MINT, "latin")
    for a, off in [(100, 140), (411, -40)]:
        r = 62
        box = ((x + a - r) * S, (y + 96 - r) * S, (x + a + r) * S, (y + 96 + r) * S)
        g.arc(box, off, off + 80, fill="#345064", width=7 * S)
        g.arc(box, off, off + 51, fill=MINT, width=7 * S)
    for n in range(11):
        rect(x + 146 + 20 * n, y + 165, 17, 4, "#254a55")


def main():
    for south in range(2):
        for stop in range(2):
            for phase in range(3):
                passenger(south * 6 + stop * 3 + phase, south, stop, phase)
    for bus in range(2):
        instruments(bus)
    for index, digit in enumerate("0123456789DRNP"):
        write(32 + 64 * index, 1800, digit, 94, WHITE if index < 10 else MINT, "latin", 57)
    rect(4, 1880, 244, 64, MINT)
    rect(264, 1880, 244, 64, ACCENT)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    atlas.resize((W, H), Image.Resampling.LANCZOS).save(OUT, optimize=True)
    with Image.open(OUT) as ready:
        assert ready.size == (W, H) and ready.mode == "RGB"
    # stage.py copies this from Play into the native package as well.
    staged = ROOT / "Play/art/interior.png"
    staged.parent.mkdir(parents=True, exist_ok=True)
    staged.write_bytes(OUT.read_bytes())
    print("UE interior atlas", OUT, OUT.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
