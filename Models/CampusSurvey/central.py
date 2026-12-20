"""Rebuild three elevations in their surveyed OSM footprints. +Y is north."""

from math import dist, sqrt
from mesh import Wall, rect

PLASTER = 0xEBE6D8
MILK = 0xFAF7EA
STONE = 0xAFA99C
FLASH = 0xBDC4C3
SLATE = 0x5A6067
DARK = 0x35414A
GLASS = (0x56707F, 0x5C7687, 0x426278, 0x738790, 0x445B6B, 0x668593, 0x526471)
BUILDINGS = {"862952700": (3, 12.18), "1114839563": (4, 15.68), "862952690": (2, 10.86)}


def barrel(m, a, b, south, north, z, rise, palette, strips=16, ribs=12, skylight=False, end=STONE):
    """Circular segment with narrow extruded hoop ribs and closed end fans."""
    mid, half = (south + north) / 2, (north - south) / 2
    radius = (half * half + rise * rise) / (2 * rise)

    def curve(i):
        dy = half * (i * 2 / strips - 1)
        return (mid + dy, z + sqrt(max(0, radius * radius - dy * dy)) - radius + rise)

    for j in range(strips):
        y, t = curve(j)
        Y, T = curve(j + 1)
        m.face(palette[j % len(palette)], (a, y, t), (b, y, t), (b, Y, T), (a, Y, T))
        m.face(end, (b, mid, z - 0.05), (b, Y, T), (b, y, t))
        m.face(end, (a, mid, z - 0.05), (a, y, t), (a, Y, T))
        for i in range(ribs + 1):
            x = a + 0.08 + (b - a - 0.16) * i / ribs
            tone = FLASH if i in (0, ribs) else (0x727D84 if skylight else 0xD4E1E4)
            m.face(
                tone,
                (x - 0.069, y, t + 0.059),
                (x + 0.069, y, t + 0.059),
                (x + 0.069, Y, T + 0.059),
                (x - 0.069, Y, T + 0.059),
            )
            for k in (-1, 1):
                u = x + k * 0.069
                pts = [(u, y, t), (u, Y, T), (u, Y, T + 0.059), (u, y, t + 0.059)]
                m.face(SLATE, *(pts if k == 1 else pts[::-1]))
    for y in (south, north):
        m.box(a, y - 0.077, z - 0.24, b, y + 0.077, z + 0.096, FLASH, MILK, True)
    for j in range(4):
        y, t = curve(j * strips / 4)
        Y, T = curve((j + 1) * strips / 4)
        m.solid(rect(a, y, b, Y), z - 0.58, max(t, T) + 0.065)


def windows(f, u, v, z, t, seed, *, slim=False, d=0.012, frame=0xD4D3C9):
    edge = 0.106 if not slim else 0.069
    f.plane(u, v, z, t, DARK, d)
    f.plane(u + edge, v - edge, z + edge, t - edge, GLASS[seed % 7], d + 0.018, glowing=(seed % 5 == 0))
    f.plane(u + edge, v - edge, t - 0.597, t - 0.541, frame, d + 0.035)
    count = max(2, round((v - u) / 1.23))
    for j in range(1, count):
        c = u + (v - u) * j / count
        f.plane(c - 0.033, c + 0.033, z + 0.045, t - 0.058, frame, d + 0.041)
    if not slim:
        f.band(u - 0.08, v + 0.08, z - 0.088, z + 0.025, STONE, d + 0.177, MILK, base=d - 0.015)
        f.plane(u - 0.028, v + 0.028, t, t + 0.097, frame, d + 0.022)


def curtain(f, u, v, z, t, d=0.06):
    f.band(u, v, z, t, 0x354651, d, SLATE, base=-0.026)
    nx, ny = max(2, round((v - u) / 1.23)), max(1, round((t - z) / 1.58))
    for i in range(nx):
        for j in range(ny):
            x = u + i * (v - u) / nx
            y = z + j * (t - z) / ny
            tint = (0x42697A, 0x4D7581, 0x587F8B, 0x5C7A8B, 0x426476)[(2 * i + j // 2) % 5]
            f.plane(
                x + 0.058,
                x + (v - u) / nx - 0.034,
                y + 0.044,
                y + (t - z) / ny - 0.046,
                tint,
                d + 0.014,
            )
    for x in (u, v):
        f.band(x - 0.118, x + 0.118, z, t + 0.094, PLASTER, d + 0.18, MILK)
    f.band(u - 0.24, v + 0.24, t, t + 0.185, FLASH, d + 0.528, MILK)


def elevations(m):
    levels, h = BUILDINGS[m.code]
    jijia, hall = m.code == "862952700", m.code == "862952690"
    front = max(range(len(m.p)), key=lambda i: dist(m.p[i - 1], m.p[i]))
    m.part = "外墙与层间线脚"
    for i, b in enumerate(m.p):
        a = m.p[i - 1]
        f = Wall(m, a, b)
        w = f.w
        m.part = "外墙与层间线脚"
        f.plane(0, w, -0.12, h, 0xE8E1CF if jijia else 0xE2D6BE if hall else 0xEDE6CF)
        if w < 0.65:
            continue
        if hall and abs(f.s) > 0.99 and w > 22:
            # The end visible from the eastern road is blind above a recessed opening.
            m.part = "木色山墙"
            f.plane(0, w, 0.99, h + 0.745, 0x96674D, 0.024)
            for j in range(1, 24):
                u = w * j / 24
                f.plane(u - 0.018, u + 0.018, 1.026, h + 0.739, 0x76543F, 0.034)
            f.band(0, 0.39, 1.03, h + 0.7, 0xC3A585, 0.19, PLASTER)
            f.band(w - 0.39, w, 1.03, h + 0.7, 0xC3A585, 0.19, PLASTER)
            f.band(w / 2 - 3.47, w / 2 + 3.47, 1.025, 4.03, 0x714633, 0.086)
            f.plane(w / 2 - 3.12, w / 2 + 3.12, 1.06, 3.73, 0x36434B, 0.104)
            for j in range(5):
                u = w / 2 - 3.06 + j * 1.23
                f.plane(u, u + 1.177, 1.18, 3.6, 0x4D5E63, 0.122)
            f.band(w / 2 - 3.72, w / 2 + 3.72, 3.94, 4.17, 0x6A4B39, 0.599, STONE)
            continue
        if hall:
            f.plane(0, w, 0.98, 3.53, 0x9A624A, 0.009)
            f.band(0, w, 3.52, 3.81, 0xB49072, 0.24, MILK)
            f.band(0, w, h - 0.87, h - 0.63, 0x956748, 0.27, PLASTER)
        else:
            if not jijia:
                f.plane(0, w, 0.98, h / levels, 0x954F3F, 0.009)
            for j in range(1, levels):
                y = j * h / levels
                f.band(0, w, y - 0.18, y + 0.096, 0xCCB79C if jijia else 0xCCC095, 0.137, MILK)
                f.plane(0, w, y + 0.1, y + 0.183, 0x8E8374 if jijia else 0xA48C6A, 0.025)
        m.part = "窗带与立柱"
        stair = not jijia and not hall and i == front
        if w < 2.66:
            continue
        count = max(1, round(w / (3.52 if hall else 4.06 if jijia else 3.66)))
        pitch = w / count
        if stair:
            curtain(f, w / 2 - 4.47, w / 2 + 4.47, 5.39, h + 0.96, 0.24)
        for j in range(count):
            mid = (j + 0.5) * pitch
            u, v = mid - 0.357 * pitch, mid + 0.357 * pitch
            if hall:
                f.band(j * pitch, j * pitch + 0.28, 1.03, h - 0.33, 0xAC7859, 0.254, 0xEAD9C4)
                f.band(j * pitch + 0.025, j * pitch + 0.211, 1.042, h - 0.39, 0xD7AC8C, 0.267, base=0.242)
                windows(f, u, v, 5.91, h - 1.285, j * 7 + i, slim=True, d=0.038, frame=0xACACA3)
                if (i != front or abs(mid - w / 2) > 5.9) and w > 9:
                    windows(f, u + 0.218, v - 0.218, 1.38, 3.06, j * 3 + i, slim=True, d=0.03)
                continue
            for floor in range(levels):
                floor_h = h / levels
                bottom = floor * floor_h
                if i == front and abs(mid - w / 2) - pitch * 0.36 < 4.64 and (stair or bottom < 5.31):
                    continue
                if w < 3.3 and floor == 0:
                    continue
                seed = i * 19 + j * 3 + floor * 11
                z = bottom + (1.245 if floor == 0 else 1.02)
                windows(f, u, v, z, bottom + floor_h - 0.674, seed, d=0.024)
                if jijia and w > 12 and floor > 0:
                    f.band(
                        v + 0.141,
                        v + 0.302,
                        bottom + 0.226,
                        bottom + floor_h - 0.245,
                        PLASTER,
                        0.166,
                        MILK,
                    )
            if jijia and j not in (0, count - 1) and (j % 3 == 0):
                f.band(j * pitch - 0.11, j * pitch + 0.11, 1.03, h - 0.288, 0xD6CBB6, 0.23, MILK)
        if hall:
            f.band(w - 0.27, w, 1.03, h - 0.33, 0xAC7859, 0.254, 0xEAD9C4)
    m.part = "屋面收边"
    # Roof slabs, coping, footings and portal furniture are shared with game doors.
    for i, b in enumerate(m.p):
        a = m.p[i - 1]
        if dist(a, b) > 0.65:
            f = Wall(m, a, b)
            f.band(0, f.w, h - 0.563, h - 0.324, SLATE, 0.224, FLASH)
            f.band(0, f.w, h + 0.21, h + 0.61, 0xC7C1AF, 0.095, PLASTER, base=-0.186)


def jijia(m):
    elevations(m)
    h = m.h
    m.part = "南翼蓝灰拱顶"
    m.box(-8.56, -16.85, h, 25.23, -4.03, h + 0.729, 0xADBAC5, 0x869BAF)
    barrel(
        m,
        -8.74,
        25.43,
        -17.03,
        -3.82,
        h + 0.758,
        2.47,
        (0x8BAAC0, 0x98B6C8, 0x98B3C6, 0x9DBDCC),
        strips=16,
        ribs=12,
    )
    m.part = "北翼退台"
    p = rect(-13.05, 4.205, 9.97, 16.75)
    m.prism(p, h, h + 3.46, PLASTER, 0x878886)
    m.solid(p, h, h + 3.62)
    for j, b in enumerate(p):
        f = Wall(m, p[j - 1], b)
        n = round(f.w / 3.4)
        for k in range(n):
            u = (k + 0.5) * f.w / n
            windows(f, u - 1.083, u + 1.083, h + 0.986, h + 2.81, j * 8 + k, slim=True)
        f.band(0, f.w, h + 3.29, h + 3.63, 0xB0AB9E, 0.206, PLASTER, base=-0.21)
    m.part = "西侧楼梯间"
    m.box(-23.9, 5.57, h, -18.95, 11.85, h + 2.57, PLASTER, STONE)
    m.solid(rect(-23.9, 5.57, -18.95, 11.85), h, h + 2.57)
    m.box(-24.05, 5.47, h + 2.57, -18.8, 11.96, h + 2.73, STONE, PLASTER)
    windows(Wall(m, (-23.9, 5.57), (-18.95, 5.57)), 0.91, 3.93, h + 0.849, h + 2.17, 3, slim=True)


def qiming(m):
    elevations(m)
    h = m.h
    m.part = "灰顶与高窗梯间"
    m.top(m.p, h + 0.027, SLATE)
    for x, y, w, d, t in [(-1.18, -8.76, 11.83, 6.47, 2.61), (1.38, 3.15, 11.04, 5.52, 2.05)]:
        m.box(x, y, h, x + w, y + d, h + t, 0xDAD3BC, 0x6C7071)
        m.solid(rect(x, y, x + w, y + d), h, h + t + 0.204)
        m.box(x - 0.18, y - 0.18, h + t, x + w + 0.18, y + d + 0.18, h + t + 0.204, STONE, MILK)
        f = Wall(m, (x, y), (x + w, y))
        for j in range(4):
            f.plane(0.45 + 2.63 * j, 2.68 + 2.63 * j, h + 1.313, h + t - 0.24, 0x516C78, 0.03)
    for j in range(6):
        x = -27 + 4.07 * j
        m.box(x, 4.89, h + 0.028, x + 2.24, 5.49, h + 0.417, 0x9D9B91, FLASH)
    for j in range(3):
        x = 17.32 + 2.88 * j
        m.box(x, -0.15, h + 0.026, x + 1.61, 1.14, h + 0.923, 0xB3B7B2, MILK)
        m.box(x + 0.12, -0.033, h + 0.923, x + 1.49, 1.02, h + 0.98, SLATE, DARK)


def staff(m):
    elevations(m)
    h = m.h
    m.part = "深灰大跨屋盖"
    m.box(-26.29, -5.337, h, 26.29, 18.714, h + 0.694, 0x997862, SLATE)
    barrel(
        m,
        -26.56,
        26.56,
        -5.606,
        18.94,
        h + 0.731,
        1.964,
        (0x423F48, 0x424049, 0x46434A, 0x44424A),
        strips=16,
        ribs=2,
        skylight=True,
        end=0x96674D,
    )
    m.part = "纵向采光带"
    m.box(-20.99, 5.225, h + 2.585, 20.99, 8.07, h + 2.873, FLASH, MILK)
    barrel(
        m,
        -20.95,
        20.95,
        5.257,
        8.04,
        h + 2.893,
        0.414,
        (0xE7F2F5, 0xD4E5EB),
        strips=6,
        ribs=26,
        skylight=True,
    )
    m.solid(rect(-20.99, 5.225, 20.99, 8.07), h + 2.58, h + 3.34)
    m.part = "南侧附属翼"
    m.box(-16.04, -18.59, h, 3.51, -8.04, h + 0.731, 0xC7B89C, SLATE)
    for j in range(5):
        x = -15.14 + j * 4.31
        m.box(x, -18.47, h + 0.731, x + 0.067, -8.16, h + 0.811, 0x888680)
