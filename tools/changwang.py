"""Changwang Building, the covered court and Changwang Tower.

The survey photographs face west from the road and Oufang Garden. Retain
the OSM block and street layout, opening a notch only at the east court.
The two different roof levels, tower offset and glazed link are estimates
from these views and the overhead footprint, not construction dimensions.
The tower belongs to Water Tower Park (see the NUIST history museum, 1995).
No photos or captured pixels are embedded in either the mesh or the atlas.
"""
from itertools import pairwise
from math import atan2, ceil, cos, dist, pi, sin, tau
from pathlib import Path
from random import Random

import numpy as np
from shapely.geometry import Polygon

from facade_design import uv
from geometry import ROOT, norm, tint, xz
from street_detail import Face

SITE = '1114839561'
NAME = '长望楼'
X, Z = -2030.68, 202.80
YAW = atan2(-82.07, -14.18)
# +u runs to the north wing. +d looks out across the pond.
ENTRY, SPAN = 25.70, 19.10
LEFT, RIGHT = ENTRY-SPAN/2, ENTRY+SPAN/2
REAR, ARCADE = -18.90, -8.42
BASE, PITCH = .56, 3.74
UPPER = BASE+PITCH
HEIGHT = 19.89
STAIRS, RUN, HALF = 22, .245, 3.04
FRONT, BACK = -13.15, -15.94
TOWER, AXIS = 92.40, -61.0
# All atlas rectangles have four pixels of extruded colour on each side.
WALL, BAND, RIM = (4, 4, 1016, 504), (1028, 4, 504, 120), (1028, 132, 504, 120)
PLINTH, MARBLE = (1028, 260, 504, 248), (1540, 4, 504, 504)
PANES = [(4+i*256, 516, 248, 504) for i in range(8)]
INSCRIPTION, TABLET = (4, 1028, 1272, 888), (4, 1924, 1272, 120)
COLUMN, VENT = (1284, 1028, 376, 504), (1668, 1028, 376, 504)
DIRECTORY = [(1284+i*192, 1540, 184, 248) for i in range(4)]
TOWER_SIGN, SKY = (1284, 1796, 376, 248), (1668, 1796, 376, 248)
FONTS = Path('C:/Windows/Fonts')
ALLOY, STEEL = 0xa7a8a0, 0x4b5256


def brush():
    return next(font for font in ('simkai.ttf', 'STKAITI.TTF', 'msyhbd.ttc')
                if (FONTS/font).exists())


def paint():
    """Procedural lime render, weathered concrete, panes and site lettering."""
    from PIL import Image, ImageDraw, ImageFont
    from facade_textures import glass

    atlas = Image.new('RGB', (2048, 2048))
    rng = np.random.default_rng(1217352)

    def put(cell, artwork):
        x, y, w, h = cell
        assert artwork.size == (w, h)
        out = np.pad(np.asarray(artwork), ((4, 4), (4, 4), (0, 0)), mode='edge')
        atlas.paste(Image.fromarray(out), (x-4, y-4))

    def word(im, text, area, colour, font='msyhbd.ttc'):
        l, t, w, h = area
        face = ImageFont.truetype(str(FONTS/font), 94)
        mask = Image.new('L', (int(face.getlength(text))+48, 174))
        ImageDraw.Draw(mask).text((10, 0), text, 255, face)
        mask = mask.crop(mask.getbbox()).resize((w, h), Image.Resampling.LANCZOS)
        im.paste(colour, (l, t, l+w, t+h), mask)

    def stone(cell, colour, sx, sy, grime=1., stagger=False):
        w, h = cell[2:]
        y, x = np.indices((h, w))
        a = x+(sx//2)*(y//sy % 2)*int(stagger)
        dx, dy = a % sx, y % sy
        grain = rng.normal(0., 3.6, (h, w))
        grain += rng.normal(0., 3.2, (h//sy+1, w//sx+2))[y//sy, a//sx]
        grain += rng.normal(0., 2.7, (h//4+1, w//4+1))[y//4, x//4]
        grain -= (46+grime*4)*((dx == 0) | (dy == 0))
        grain += 16*((dx == 1) | (dy == 1))
        grain -= 21*(rng.random((h, w)) < .023)
        spots = rng.random((max(2, h//34), max(2, w//6)))
        damp = np.array(Image.fromarray(spots.astype('f4')).resize((w, h), Image.Resampling.BICUBIC))
        grain -= grime*(damp**2*18+12)*(np.exp(-y/55.)+.7*np.exp((y-h)/27.))
        if cell == MARBLE:
            a = .051*x+.13*y+3.2*np.sin(.021*x+.008*y)+damp
            grain -= 17*(np.abs(np.sin(a))**24)
        return Image.fromarray(np.clip(np.array(colour)+grain[:, :, None], 0, 255).astype('uint8'))

    for spec in ((WALL, (236, 234, 234), 1016, 504, .47),
                 (BAND, (152, 154, 166), 9, 40, .55),
                 (RIM, (192, 190, 185), 504, 120, 2.17),
                 (PLINTH, (165, 162, 154), 126, 62, 1.72, True),
                 (MARBLE, (225, 221, 214), 252, 126, .32, True),
                 (COLUMN, (209, 192, 162), 376, 84, .61),
                 (SKY, (236, 227, 210), 376, 248, 1.62)):
        put(spec[0], stone(*spec))

    for j, cell in enumerate(PANES):
        im = Image.new('RGB', cell[2:])
        glass(im, 0, 0, *im.size, 312+j*92, curtain=j in (1, 2, 4))
        a = np.asarray(im, dtype=float)
        if j in (0, 5, 6):
            a *= np.array((.62, .91, .74))
        if j in (3, 7):
            a *= .62
        a += rng.normal(0., 1.7, (*a.shape[:2], 1))
        im = Image.fromarray(np.clip(a, 0, 255).astype('uint8'))
        pen = ImageDraw.Draw(im)
        if j in (3, 4, 7):
            for k in range(4, 248, 19):
                pen.rectangle((k, 0, k+5, 504), fill='#373733')
                pen.line((k+1, 0, k+1, 504), '#948e80', 2)
            for k in range(20, 504, 96):
                pen.line((0, k, 248, k), '#868277', 4)
        put(cell, im)

    # The visible commemorative stone carries the opening of Han Yu's
    # Shi Shuo. Read columns from the right. Keep the period school name.
    im = stone(INSCRIPTION, (34, 36, 36), 212, 148, .42)
    pen = ImageDraw.Draw(im)
    for edge in (12, 20):
        pen.rectangle((edge, edge, 1271-edge, 887-edge), outline='#665943', width=2)
    ink, kai = '#d4b779', brush()
    passage = ('古之学者必有师师者以传道受业解惑也人非生而知之者孰能无惑'
               '惑而不从师其为惑也终不解矣生乎吾前其闻道也固先乎吾吾从而师之'
               '生乎吾后其闻道也亦先乎吾吾从而师之吾师道也夫庸知其年之先后生于吾乎'
               '是故无贵无贱无长无少道之所存师之所存也')
    for j, ch in enumerate(passage):
        k = j+3
        word(im, ch, (1028-93*(k//12), 51+67*(k % 12), 58, 48), ink, kai)
    for x, y, text in ((1160, 45, '贺南京气象学院成立四十周年'),
                       (128, 145, '甘肃省气象局敬贺'), (81, 464, '二〇〇〇年五月')):
        for j, ch in enumerate(text):
            word(im, ch, (x, y+42*j, 27, 38), '#b89e71', kai)
    put(INSCRIPTION, im)

    im = stone(TABLET, (172, 144, 98), 1272, 120, .23)
    word(im, '南京信息工程大学', (86, 16, 423, 85), '#201f1f', kai)
    word(im, '信息中心', (705, 17, 406, 85), '#1c1b19')
    put(TABLET, im)
    for j, text in enumerate(('现代教育技术中心', '网络信息中心', '计算机基础实验教学中心', '高性能计算平台')):
        im = stone(DIRECTORY[j], (196, 171, 129), 184, 248, .56)
        pen = ImageDraw.Draw(im)
        pen.rectangle((0, 86, 184, 188), fill='#132d4e')
        word(im, '南京信息工程大学', (24, 32, 139, 28), '#292826', kai)
        word(im, text, (8, 122, 168, 31), '#fff2d5')
        put(DIRECTORY[j], im)
    im = stone(TOWER_SIGN, (35, 39, 37), 376, 248, .43)
    word(im, '长望塔', (26, 63, 324, 111), '#dbb96f', kai)
    put(TOWER_SIGN, im)
    im = stone(VENT, (211, 211, 202), 376, 504, .9)
    pen = ImageDraw.Draw(im)
    for cy in (130, 374):
        for r in range(113, 0, -5):
            pen.ellipse((136-r, cy-r, 136+r, cy+r), '#32383a', '#8a8d8a', 1)
        for t in range(8):
            pen.line((136, cy, 136+110*cos(t*pi/4), cy+110*sin(t*pi/4)), '#727676', 3)
        pen.ellipse((119, cy-17, 153, cy+17), '#5e676b')
    for y in range(114, 462, 9):
        pen.line((281, y, 355, y), '#626661', 4)
    pen.rectangle((282, 33, 356, 71), fill='#3274aa')
    put(VENT, im)
    return atlas


def plan(u, d):
    return xz(X, Z, YAW, u, d)


def local(x, z):
    return xz(0., 0., -YAW, x-X, z-Z)


def polygon(*corners):
    return Polygon([plan(*q) for q in corners])


def rect(l, r, a, b):
    return polygon((l, a), (r, a), (r, b), (l, b))


def outline(poly):
    return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]


def panel(f, l, r, d, lo, hi, cell, colour=0xffffff):
    f.mesh('changwang').quad(f.p(l, d, lo), f.p(r, d, lo), f.p(r, d, hi), f.p(l, d, hi),
                             colour, uv(cell))


def repeat(f, l, r, d, lo, hi, cell, width, colour=0xffffff):
    count = max(1, round((r-l)/width))
    for j in range(count):
        panel(f, l+(r-l)*j/count, l+(r-l)*(j+1)/count, d, lo, hi, cell, colour)


def rod(f, a, b, radius=.03, col=ALLOY, sides=6):
    f.mesh('metal').rod(f.p(*a), f.p(*b), radius, col, sides=sides, cap=False)


def railing(f, x1, x2, d, low, high, height=1.02):
    """Tubular guard with sloping handrail, midrails and close-spaced pickets."""
    n = max(1, ceil(abs(x1-x2)/1.11))
    for dh, r in ((.17, .019), (height-.18, .018), (height, .042)):
        rod(f, (x1, d, low+dh), (x2, d, high+dh), r, 0xc0c3c4)
    for j in range(5*n+1):
        t = j/(5*n)
        u, y = x1+t*(x2-x1), low+t*(high-low)
        major = j % 5 == 0
        rod(f, (u, d, y+(-.085 if major else .16)), (u, d, y+height-(0 if major else .18)),
            .028 if major else .013, 0x929ba0, 5 if major else 4)


def sash(f, u, y, w, h, key, barred=False, depth=.016, opening=False):
    """Folding frames, ventilator and sill cast real shadows on the lower bays."""
    l, r, top = u-w/2, u+w/2, y+h
    f.panel(u, depth, y-.05, w+.11, h+.10, 0x353736)
    if not barred and key % 5 == 0:
        f.panel(u, depth+.012, y, w, h, 0x45505a, 'window', upper=0x98a7ad)
    else:
        k = (3, 4, 7)[key % 3] if barred else (1, 2, 2, 1)[key % 4]
        panel(f, l, r, depth+.012, y, top, PANES[k], tint(0xf0f3ff, .78+.055*(key % 5)))
    for x in (l-.036, r+.036):
        f.box(x, depth+.073, y-.06, .085, .16, h+.12, 0xe0dfda)
    f.box(u, depth+.104, y-.079, w+.24, .29, .073, 0xa3a39f)
    if not barred:
        f.panel(u, depth+.021, y, .046, h, STEEL, 'metal')
        f.panel(u, depth+.023, top-h*.248, w, .056, STEEL, 'metal')
        if opening:
            f.quad((l, depth+.258, top-h*.248), (r, depth+.258, top-h*.248),
                   (r, depth+.042, top), (l, depth+.042, top), 0x899ba2, 'window')
            f.box(u, depth+.258, top-h*.248, w, .054, .042, STEEL, 'metal')
        return
    for dy in (.13, h*.56, h-.08):
        f.box(u, depth+.13, y+dy, w+.05, .042, .033, STEEL, 'metal')


def condenser(f, x, h, w=.98, tall=False):
    height = w*(1.36 if tall else .72)
    f.box(x, .34, h, w, .44, height, 0xb4b3af)
    cell = VENT if tall else (*VENT[:3], 249)
    panel(f, x-w/2, x+w/2, .568, h, h+height, cell)
    for side in (-1, 1):
        u = x+side*w*.36
        rod(f, (u, 0., h-.05), (u, .61, h-.05), .03, STEEL, 4)
        rod(f, (u, 0., h-.39), (u, .53, h-.05), .028, STEEL, 4)
    hose = [(x+w*.42, .36, h+.06), (x+w*.58, .28, h-.12),
            (x+w*.59, .15, h-.31), (x+w*.39, .01, h-.52)]
    for a, b in pairwise(hose):
        rod(f, a, b, .039, 0x898984)


def belt(f, l, r, d, lo, hi, trim=False):
    repeat(f, l, r, d, lo, hi, WALL, 6.6)
    if trim:
        repeat(f, l, r, d+.011, hi-.39, hi-.015, BAND, 3.91)
        f.panel((l+r)/2, d+.013, hi-.424, r-l, .029, 0x969293)


def elevation(f, width, storeys, seed, *, show=True, doors=False):
    """Use the same bays on the ends and the chamfered rear of the two wings."""
    repeat(f, 0., width, .016, 0., 1.19, PLINTH, 3.46)
    for j in range(storeys):
        y = BASE+j*PITCH
        belt(f, 0., width, 0., (y if j else 1.176), y+PITCH, j+1 < storeys)
    if not show:
        return
    n = max(1, round(width/3.49))
    pitch = width/n
    for k in range(n):
        x = (k+.5)*pitch
        for j in range(storeys):
            key = 31*seed+13*k+41*j
            if j == 0 and doors and k == n-1:
                f.box(x, .046, .04, 2.44, .26, 3.09, 0x424344)
                for side in (-1, 1):
                    f.panel(x+side*.57, .186, .21, 1.06, 2.79, 0x496469, 'window', 0x889a98)
                    f.box(x+side*.12, .228, 1.08, .035, .053, .79, ALLOY, 'metal')
                f.box(x, .55, 3.13, 3.07, 1.36, .21, 0x83847d)
                continue
            w = min(pitch-.94, 1.48 if j < storeys-1 else 2.12)
            y = BASE+PITCH*j
            sash(f, x, y+.84, w, 2.03 if j < storeys-1 else 2.27, key,
                 barred=(j == 0 or (j == 1 and seed % 2 == 1)),
                 opening=(key % 9 == 0 and j > 1))
            if j > 0 and key % 7 == 1 and k > 0:
                condenser(f, x-pitch*.5, y+.12, min(.89, pitch-.87-w/2))
        if k % 4 == 0 and width > 6.5:
            u = (k+1)*pitch-.26
            rod(f, (u, .13, .17), (u, .13, BASE+PITCH*storeys-.038), .086, 0xdcd7cc)
            for j in range(storeys):
                y = BASE+PITCH*j+.33
                rod(f, (u, .13, y), (u, .13, y+.077), .102, 0x98958d)


def coping(f, width, levels):
    """Rounded cast concrete eaves, undercut to expose the underside."""
    lo = BASE+PITCH*levels
    pts = [(.58+.56*sin(t*pi/12), lo+.58-.58*cos(t*pi/12)) for t in range(7)]
    f.tiletop(width*.5, .274, lo, width, .691, 0xa5a39c, down=True)
    for (d, h), (b, t) in pairwise(pts):
        f.quad((0., d, h), (width, d, h), (width, b, t), (0., b, t), 0xc4c2bc)
    repeat(f, -.024, width+.024, 1.145, lo+.31, lo+.74, RIM, 5.5)
    f.tiletop(width*.5, .548, lo+.74, width, 1.198, 0xc7c3bb)
    for x in (0., width):
        for (d, h), (b, t) in pairwise(pts):
            f.mesh('solid').tri(f.p(x, 0., lo+.74), f.p(x, d, h), f.p(x, b, t), 0xa7a69f)


def wings(f, add):
    # Main hall, blue-roofed two-storey link, then the smaller north wing.
    main = [(0., 0.), (LEFT, 0.), (LEFT, REAR), (RIGHT, REAR), (RIGHT, 0.),
            (51.38, 0.), (51.38, -38.55), (46.13, -42.76), (.07, -42.76)]
    link = [(51.38, 0.), (62.83, 0.), (62.83, -20.27), (51.38, -20.27)]
    north = [(62.83, 0.), (83.30, 0.), (83.34, -24.02), (82.47, -27.90),
             (79.07, -30.55), (62.83, -30.55)]
    for pts, levels, skip, key in ((main, 5, (1, 2, 3), 0),
                                   (link, 2, (1, 3), 10), (north, 4, (), 20)):
        hi = BASE+PITCH*levels
        f.mesh('cement').floor(polygon(*pts), hi+.092, 0xb5aea7, 8.21)
        for j, (a, b) in enumerate(pairwise(pts+[pts[0]])):
            if j in skip:
                continue
            if levels == 5 and j == 5:
                # Shared wall of the link. It is visible only above the blue roof.
                belt(f.at(*a, pi/2), 0., 20.27, .0, BASE+PITCH*2, hi)
                a = 51.38, -20.27
            if levels == 4 and j == 5:
                belt(f.at(62.83, -20.27, -pi/2), 0., 20.27, 0., BASE+PITCH*2, hi)
                b = 62.83, -20.27
            g = f.at(*a, -atan2(b[1]-a[1], b[0]-a[0]))
            w = dist(a, b)
            blank = levels == 5 and j in (0, 4)
            elevation(g, w, levels, key+j, show=not blank, doors=(levels == 4 and j == 1))
            coping(g, w, levels)
            if blank:
                off = .93 if j == 0 else 8.56
                for k in range(2):
                    x = off+1.49+k*3.19
                    for n in range(5):
                        y = BASE+PITCH*n
                        sash(g, x, y+.77, 1.28 if n < 4 else 2.63, 2.17, k+7*n, n < 2)
    f.box(57.11, -8.5, 8.08, 11.41, 13.14, .71, 0x376689, 'metal')
    f.box(57.11, -8.5, 8.77, 11.46, 13.22, .102, 0x5689a9, 'metal')
    for j in range(32):
        f.box(51.62+j*.35, -8.5, 8.86, .066, 13.15, .081, 0x8da7b2, 'metal')
    for side, edge in ((-1, LEFT), (1, RIGHT)):
        centre = edge+side*3.98
        f.box(centre, -3.64, .012, 7.96, 8.49, 21.74, 0xe6e4e3)
        add(rect(centre-3.98, centre+3.98, -.18, .618), 21.76)
        # Thin mullioned curtain wall on the outer corner of each stair tower.
        edge_glass = edge+side*7.04
        for j in range(5):
            lo = BASE+j*PITCH
            belt(f, centre-3.98, centre+3.98, .611, lo if j else 1.19,
                 lo+PITCH if j < 4 else 21.72, j < 4)
            for k in range(5):
                h = lo+PITCH*k/5
                panel(f, edge_glass-.811, edge_glass+.811, .659, h, h+PITCH/5, PANES[(0, 5, 6)[(k+j) % 3]])
                f.box(edge_glass, .665, h, 1.73, .13, .045, 0x63716e, 'metal')
        repeat(f, centre-3.98, centre+3.98, .617, 0., 1.19, PLINTH, 3.61)
        for x in (edge_glass-.858, edge_glass+.858):
            f.box(x, .672, .57, .089, .113, PITCH*5, ALLOY, 'metal')
        f.box(edge_glass-side*.26, 1.27, 19.29, 4.11, 1.54, .124, 0xb1ada6)
        f.box(edge_glass-side*.26, 2.05, 19.29, 4.13, .053, .139, 0x7b746a)
        f.box(centre, -3.63, 21.71, 8.12, 8.61, .166, 0xccc6be)
        f.box(edge+side*1.84, -.21, 21.85, .52, .59, .98, 0xd2ccc0)
        f.box(edge+side*1.84, -.21, 22.8, .59, .66, .11, 0x9b9184)
        rod(f, (edge+side*1.84, .69, 18.51), (edge+side*1.84, .69, 21.64), .044, 0x857a68)
        f.box(edge+side*1.84, .83, 18.47, .35, .37, .49, STEEL, 'metal')
    for x, d, w, length, h in ((16., -32., 11., 8., 4.72), (37., -32., 5., 6., 2.14),
                                (72.31, -19., 8., 5., 2.44)):
        y = BASE+PITCH*(5 if x < 51 else 4)
        f.box(x, d, y, w, length, h, 0xd9d6cb)
        f.box(x, d, y+h, w+.78, length+.72, .193, 0xc4bfb3)
        for k in range(4):
            f.panel(x+(k-1.5)*w*.229, d+length/2+.021, y+h*.35, w*.17, .78, 0x657374, 'window')
    for u in (69.73, 75.8, 81.01):
        condenser(f, u, .48)
    condenser(f.at(RIGHT+5.9, .62), 0., .189, 1.13, True)
    add(rect(RIGHT+5.24, RIGHT+6.58, .52, 1.27), 1.79)
    for j, cell in enumerate(DIRECTORY):
        x, h = LEFT-2.11+.84*(j % 2), 2.418-.736*(j//2)
        f.box(x, .67, h, .837, .126, .726, 0x34312e)
        panel(f, x-.394, x+.394, .741, h+.011, h+.709, cell)


def skylight(f):
    """Curved glass shell on a double-chord steel bowstring roof."""
    steel, start = 0x474441, -.22
    panels = Random(172041)

    def arc(k, d, drop=0.):
        t = k/9.-1.
        return ENTRY+t*SPAN*.5, d, 20.41-2.08*t*t-drop

    for j in range(13):
        d = start+(REAR-start)*j/12.
        for k in range(18):
            if j < 12:
                back = start+(REAR-start)*(j+1)/12.
                corners = (arc(k, d), arc(k+1, d), arc(k+1, back), arc(k, back))
                # Aged translucent roofing diffuses sunlight across the arch.
                # Give the seams a slightly darker edge at the spring line.
                base = tint(0xffe7bf, panels.uniform(.957, 1.))
                def frost(index):
                    return tint(base, (1.-.135*abs(index/9.-1.)**3) * panels.uniform(.958, 1.))
                f.quad(*corners, base, 'skylight', tuple(frost(i) for i in (k, k+1, k+1, k)))
                rod(f, arc(k, d, .091), arc(k, back, .091), .043, steel)
                if k % 3 == 0:
                    rod(f, arc(k, d, .12), arc(k+1, back, .12), .017, STEEL, 4)
            rod(f, arc(k, d, .078), arc(k+1, d, .078), .074, steel)
            rod(f, arc(k, d, .676), arc(k+1, d, .676), .047, steel)
            for step in (0, 1):
                rod(f, arc(k+step, d, .676), arc(k+.5, d, .078), .026, STEEL, 5)
        if j < 12:
            rod(f, arc(18, d, .091), arc(18, back, .091), .043, steel)
        for k in (0, 18):
            u, _, y = arc(k, d, .71)
            f.box(u, d, y-.04, .28, .35, .139, STEEL, 'metal')


def court(f, add):
    """Five-storey inner galleries return behind the two tall white piers."""
    g = f.at(ENTRY, REAR)
    for j in range(5):
        y = BASE+PITCH*j
        belt(g, -SPAN/2, SPAN/2, 0., y-.03, y+PITCH, j < 4)
        for side in (-1, 1):
            if j:
                sash(g, side*7.39, y+.778, 1.57, 2.03, j, j == 4)
        if j < 2:
            continue
        for k in (-1, 0, 1):
            x = k*2.031
            panel(g, x-.481, x+.481, .016, y+.11, y+PITCH-.46, PANES[(0, 5, 6)[j-2]], 0x9d9d92)
            for i in range(6):
                g.panel(x, .045, y+.13+i*.53, .96, .037, 0x8c908d, 'metal')
    # Framed doors at the actual top landing. The two through views are
    # dark glass, with full physical closure at the back wall.
    g.box(0., .072, UPPER, 3.48, .23, 2.866, 0x363433)
    for k in range(4):
        x = (k-1.5)*.809
        g.panel(x, .198, UPPER+.131, .774, 2.556, 0x303b3f, 'window', 0x67777b)
        g.box(x-.397, .214, UPPER+.052, .045, .077, 2.752, ALLOY, 'metal')
        g.box(x, .223, UPPER+2.189, .805, .058, .046, ALLOY, 'metal')
        if k in (1, 2):
            g.box((k-1.5)*.33, .284, UPPER+.77, .038, .076, .74, 0xbfb8a5, 'metal')
    panel(g, -1.73, 1.73, .19, UPPER+2.89, UPPER+3.2, TABLET)
    add(rect(ENTRY-1.75, ENTRY+1.75, REAR-.08, REAR+.27), UPPER+2.91, UPPER-.076)

    for side, edge in ((1, LEFT), (-1, RIGHT)):
        wall = f.at(edge, 0., side*pi/2)
        a, b = sorted((side*-.612, -side*ARCADE))
        l, r = sorted((-side*ARCADE, -side*REAR))
        for j in range(5):
            y = BASE+PITCH*j
            belt(wall, a, b, .019, y-.02 if j else .095,
                 y+PITCH if j < 4 else 21.748, j < 4)
            belt(wall, l, r, .018, y-.025, y+PITCH, j < 4)
            for k in range(4):
                x = l+(r-l)*(k+.5)/4
                sash(wall, x, y+.372, 1.25, 2.327, 2*k+j, j < 2, depth=.037)
            # Leave full standing clearance at the outboard end of the
            # stairs. No ground-level balusters intrude into the turns.
            if j < 1:
                continue
            lo, hi = (l, r) if j > 1 else sorted((-side*ARCADE, side*12.06))
            wall.box((lo+hi)*.5, .891, y-.267, hi-lo, 1.96, .315, 0xb1aca2)
            wall.box((lo+hi)*.5, 1.77, y-.292, hi-lo, .26, .564, 0xd7d4ca)
            count = 1 if j == 1 else 3
            for k in range(count+1):
                x = lo+(hi-lo)*k/count
                clear = PITCH-.038 if j < 4 else 17.68-y
                wall.box(x, 1.63, y+.017, .45, .52, clear, 0xd2cfc7)
                if k < count:
                    railing(wall, x+.204, x+(hi-lo)/count-.204, 1.807, y+.185, y+.185)
        wall.box((l+r)*.5, .971, 17.649, r-l+.463, 2.11, .409, 0xd6d2c9)
        for d in (ARCADE, -12.06):
            wall.box(-side*d, 1.63, BASE-.061, .45, .51, PITCH, 0xd6d0c7)
            u = edge+1.63*side
            add(rect(u-.264, u+.264, d-.225, d+.225), HEIGHT)
        for d0, d1, y in ((ARCADE, REAR, UPPER+PITCH-.281), (ARCADE, -12.27, UPPER-.281)):
            u = edge+side*.984
            add(rect(u-.982, u+.982, d1, d0+.22), HEIGHT, y)
    skylight(f)
    add(rect(LEFT, RIGHT, REAR, -.186), 20.47, 17.64, 0)


def entrance(f, add):
    """A semi-cylindrical stainless soffit, four stone columns and raised signs."""
    from east_arch import glyph, relief
    from fontTools.ttLib import TTFont

    a, b = LEFT-.04, RIGHT+.04
    steel = f.mesh('metal')
    for j in range(33):
        t = j*pi/32
        d, y = -2.98+2.016*cos(t), 6.13-2.13*sin(t)
        normal = norm((2.13*f.s*cos(t), -2.016*sin(t), 2.13*f.c*cos(t)))
        c = int(139+37*cos(t)-12*sin(t))
        for k, x in enumerate((a, b)):
            steel.vert(f.p(x, d, y), normal, (k, j/32), (c, c+1, c+6))
        if j:
            n = len(steel.p)//3-4
            steel.i.extend((n+2, n+3, n+1, n+2, n+1, n))
    f.tiletop(ENTRY, -2.98, 6.13, b-a, 4.03, 0x9c9c9e, 'metal')
    add(rect(a, b, -4.97, -.95), 6.135, 4., 1)
    for j, (u, d) in enumerate(((ENTRY-6.28, -.77), (ENTRY+6.28, -.77),
                                 (ENTRY-6.28, -5.07), (ENTRY+6.28, -5.07))):
        f.box(u, d, BASE-.038, .581, .59, 6.14, 0xb9a889)
        for angle in (0., pi/2, pi, -pi/2):
            panel(f.at(u, d, angle), -.294, .294, .302, BASE, 6.65, COLUMN)
        f.box(u, d, 6.651, .597, .612, .047, 0xa4937a)
        add(rect(u-.30, u+.30, d-.303, d+.303), 6.71, -.018, j+2)

    with TTFont(FONTS/brush(), fontNumber=0, lazy=True) as font:
        def letter(ch, u, d, y, width, height, stand=False):
            shape = glyph(font, ch, width, height, .006)
            def point(x, h, off):
                return f.p(u+x, d+off, y+h)
            relief(f.mesh('metal'), shape, point, -.021, .104, 0xf6cc72, 0x755124, stand)

        for j, ch in enumerate(NAME):
            letter(ch, LEFT-2.508, .659, 12.37-j*2.65, 1.29, 1.55)
        for k, ch in enumerate('信息中心'):
            x = ENTRY+(k-1.5)*2.287
            for side in (-1, 1):
                rod(f, (x+side*.722, -1.66, 6.106), (x+side*.722, -1.66, 7.816), .021, 0x373638, 4)
            for y in (6.26, 7.807):
                rod(f, (x-.725, -1.66, y), (x+.725, -1.66, y), .022, 0x343437, 4)
            letter(ch, x, -1.60, 7.024, 1.303, 1.446 if k < 3 else 1.151, True)


def lathe(f, rows, colour, sides=12, flutes=0):
    """Loft offset elliptic sections. Allow a centre point only at a cap."""
    mesh = f.mesh('solid')
    def point(row, j):
        x, d, y, w, depth = row
        angle = tau*j/sides
        radius = 1.+.048*cos(angle*flutes) if flutes else 1.
        return f.p(x+sin(angle)*w*radius, d+cos(angle)*depth*radius, y)
    for a, b in pairwise(rows):
        for k in range(sides):
            p, q, r, s = point(a, k), point(a, k+1), point(b, k+1), point(b, k)
            if a[3] < .0001:
                mesh.tri(p, r, s, colour)
            elif b[3] < .0001:
                mesh.tri(p, q, s, colour)
            else:
                mesh.quad(p, q, r, s, colour)


def oval(f, u, d, y, w, depth, h, colour, sides=9):
    levels = max(4, sides//2)
    rows = []
    for j in range(levels+1):
        t = j*pi/levels
        rows.append((u, d, y-h*cos(t), w*sin(t), depth*sin(t)))
    lathe(f, rows, colour, sides)


def keeper(f, side):
    """A paired stone lion. Each front paw rests on a carved ball or plinth."""
    stone, edge, dark = 0x514d48, 0x625b50, 0x363635
    for base, w, h, col in ((0., 1.04, .093, dark), (.092, .915, .479, stone),
                            (.57, 1.02, .097, edge), (.666, 1.09, .092, stone)):
        f.box(0., 0., BASE+base, w, w+.129, h, col)
    oval(f, 0., -.076, BASE+1.112, .426, .458, .421, stone)
    oval(f, 0., .046, BASE+1.393, .327, .322, .527, edge)
    for k in (-1, 1):
        oval(f, k*.23, -.051, BASE+1.01, .188, .291, .344, edge)
        paw = .126 if side == k else 0.
        rod(f, (k*.205, .231, BASE+1.39), (k*.211, .432, BASE+.826+paw), .124, stone)
        oval(f, k*.208, .406, BASE+.852+paw, .159, .185, .101, edge)
        if paw:
            oval(f, k*.211, .425, BASE+.831, .135, .134, .129, dark)
        for n in (-1, 0, 1):
            oval(f, k*.211+n*.081, .535, BASE+.826+paw, .049, .078, .055, stone, 6)
        oval(f, k*.30, .05, BASE+1.932, .106, .068, .141, edge)
    oval(f, 0., .143, BASE+1.779, .389, .342, .369, stone)
    for n in range(13):
        t = tau*n/13
        oval(f, .334*sin(t), .282, BASE+1.799+.335*cos(t), .092, .118, .099, edge, 7)
    for k in (-1, 1):
        oval(f, k*.146, .439, BASE+1.853, .113, .051, .089, edge)
        oval(f, k*.146, .486, BASE+1.852, .043, .027, .045, dark, 7)
        oval(f, k*.082, .454, BASE+1.711, .123, .081, .082, edge)
    oval(f, 0., .504, BASE+1.767, .089, .053, .062, dark)
    oval(f, 0., .447, BASE+1.614, .162, .059, .059, dark)
    oval(f, 0., .456, BASE+1.565, .162, .078, .049, edge)


def monument(f, add):
    """A dark marble inscription within a striped stone frame and a robed bronze."""
    g = f.at(ENTRY, FRONT)
    g.box(0., -.096, BASE-.036, HALF*2., .285, PITCH, 0xb6aba3)
    panel(g, -HALF, HALF, .058, BASE, UPPER, MARBLE, 0xe5e1dc)
    g.box(0., .082, BASE+.348, 4.813, .103, 3.01, 0x443e36)
    panel(g, -2.336, 2.336, .141, BASE+.422, BASE+3.28, INSCRIPTION)
    for side in (-1, 1):
        panel(g, side*2.629-.32, side*2.629+.32, .106, BASE, UPPER-.06, MARBLE)
    add(rect(ENTRY-HALF, ENTRY+HALF, FRONT-.13, FRONT+.142), UPPER-.078, -.08, 8)
    g = g.at(-1.017, .823)
    g.box(0., 0., BASE, .983, .897, .14, 0x494642)
    g.box(0., 0., BASE+.138, .827, .741, .411, 0x5b5751)
    g.box(0., 0., BASE+.548, .944, .82, .091, 0x4f4944)
    g.box(0., .39, BASE+.241, .294, .041, .204, 0xaa8b4c, 'metal')
    add(rect(ENTRY-1.51, ENTRY-.52, FRONT+.37, FRONT+1.28), BASE+2.886)
    dark, brass, gold = 0x463c32, 0x6b5948, 0x85715a
    y = BASE+.628
    lathe(g, [(0., 0., y, .362, .286), (0., -.014, y+.156, .345, .267),
              (0., -.008, y+.914, .272, .193), (0., .013, y+1.27, .268, .206),
              (0., .024, y+1.514, .33, .225), (0., .026, y+1.64, .155, .145)],
          brass, 32, 13)
    for side in (-1, 1):
        oval(g, side*.154, .198, y+.069, .114, .131, .069, dark)
        lathe(g, [(side*.224, .126, y+.808, .162, .125),
                  (side*.282, .152, y+1.127, .159, .161),
                  (side*.312, .089, y+1.46, .151, .182),
                  (side*.226, .044, y+1.58, .085, .096)], brass, 16, 6)
        g.mesh('solid').rod(g.p(side*.334, .168, y+1.24), g.p(side*.059, .308, y+1.45),
                            .146, gold, .098, 10)
        oval(g, side*.057, .324, y+1.455, .082, .1, .069, brass)
    oval(g, 0., .078, y+1.728, .155, .144, .191, gold, 14)
    oval(g, 0., .036, y+1.846, .166, .147, .091, dark)
    oval(g, 0., -.013, y+1.946, .076, .064, .053, brass)
    for side in (-1, 1):
        oval(g, side*.079, .223, y+1.763, .05, .017, .011, dark, 7)
    oval(g, 0., .212, y+1.699, .032, .041, .057, brass)
    lathe(g, [(0., .234, y+1.28, .014, .018), (0., .259, y+1.49, .092, .041),
              (0., .191, y+1.659, .135, .058)], dark, 16, 6)
    for k, side in enumerate((-1, 1)):
        u = ENTRY+side*7.585
        keeper(f.at(u, -.568, -side*.123), side)
        add(rect(u-.554, u+.554, -1.202, .064), BASE+2.14, -.08, 6+k)


def tread(f, u, d, width, depth, y, rise, base, light=False):
    """Granite tread, two recessed anti-slip strips and a darker riser."""
    f.box(u, d, base, width, depth, y-base-.012, 0x998c80)
    f.box(u, d, y-.028, width+.022, depth+.017, .028, 0xe0dacf if light else 0xc7bfaf)
    f.panel(u, d+depth/2+.011, y-rise, width, rise-.018, 0x9b948b, upper=0xcac2b7)
    for off in (.037, .073):
        f.tiletop(u, d+depth/2-off, y+.002, width-.054, .012, 0x716d66)


def approach(f, step, add):
    for j in range(3):
        front = 1.57-j*.42
        top = .05+.17*(j+1)
        tread(f, ENTRY, front-.21, SPAN, .42, top, .17, .029, True)
        step(rect(LEFT, RIGHT, front-.42, front), top)
    f.mesh('slabs').floor(rect(LEFT, RIGHT, REAR, .307), BASE, 0xe1dbd0, 4.23)
    step(rect(LEFT, RIGHT, REAR, .31), BASE)
    for u in (LEFT, RIGHT):
        f.box(u, .91, .012, .19, 1.37, .59, 0xada398)
        add(rect(u-.101, u+.101, .21, 1.612), .61)
    for v in (.004, -.261, -6.42, -6.68):
        f.tiletop(ENTRY, v, BASE+.004, SPAN-.086, .107, 0x7b6e63)
    for s in (-1, 1):
        f.tiletop(ENTRY+s*4.11, -7.13, BASE+.003, .143, 13.48, 0xa49685)

    f.box(ENTRY, (FRONT+REAR)*.5, BASE-.014, HALF*2, FRONT-REAR, PITCH, 0xc2b8a9)
    f.mesh('slabs').floor(rect(ENTRY-HALF, ENTRY+HALF, REAR, FRONT), UPPER, 0xe6dacf, 3.28)
    step(rect(ENTRY-HALF, ENTRY+HALF, REAR, FRONT), UPPER)
    railing(f, ENTRY-HALF, ENTRY+HALF, FRONT, UPPER, UPPER)
    add(rect(ENTRY-HALF, ENTRY+HALF, FRONT-.057, FRONT+.057), UPPER+1.04)
    # Mirrored flights, both from the outer walls towards the common landing.
    # Each step and nosing share the same local transform as the contact map.
    for side in (-1, 1):
        top = ENTRY+side*HALF
        foot = top+side*STAIRS*RUN
        g = f.at(top, (FRONT+BACK)/2, side*pi/2)
        for j in range(STAIRS):
            u = foot-side*RUN*(j+.5)
            h = BASE+PITCH*(j+1)/STAIRS
            tread(g, 0., RUN*(STAIRS-j-.5), FRONT-BACK, RUN, h, PITCH/STAIRS, h-.245, True)
            step(rect(u-RUN/2, u+RUN/2, BACK, FRONT), h)
        for d in (BACK, FRONT):
            railing(f, foot, top, d, BASE+.123, UPPER+.046)
            add(rect(min(foot, top)-.05, max(foot, top)+.05, d-.057, d+.057), UPPER+1.12)
            for delta in (-.047, .047):
                f.quad((foot, d+delta, BASE-.112), (top, d+delta, UPPER-.38),
                       (top, d+delta, UPPER-.08), (foot, d+delta, BASE+.109), 0xcfc6b9)
        f.quad((foot, FRONT, BASE-.082), (top, FRONT, UPPER-.358), (top, BACK, UPPER-.358),
               (foot, BACK, BASE-.082), 0xb8aea2)
        # Rail continues around the rear edge of the upper landing.
        railing(f.at(top, 0., pi/2), -BACK, -REAR, 0., UPPER, UPPER)
        add(rect(top-.062, top+.062, REAR, BACK+.052), UPPER+1.08)
    monument(f, add)


def sphere(f, h, r):
    """Smooth geodesic silhouette, narrow recessed joint bands, top lightning pin."""
    body = f.mesh('solid')
    texture = f.mesh('metal')
    crown = (0., 0., h+r)
    def p(i, j):
        t, a = pi*(i/28.-.5), tau*j/56.
        return (r*cos(t)*sin(a), r*cos(t)*cos(a), h+r*sin(t))
    for i in range(29):
        for j in range(57):
            u, d, y = p(i, j)
            body.vert(f.p(u, d, y), norm((u*f.c+d*f.s, y-h, -u*f.s+d*f.c)),
                      (j/56, i/28), tint(0xf5f5f3, .925+.068*i/28.))
            idx = len(body.p)//3-1
            if i and j:
                if i != 1:
                    body.i.extend((idx-58, idx-57, idx))
                if i != 28:
                    body.i.extend((idx-58, idx, idx-1))
            if j % 4 == 0 and 2 < i < 27:
                texture.rod(f.p(*p(i-1, j)), f.p(*p(i, j)), .013, 0xa5a4a0, sides=4, cap=False)
            if i in (6, 10, 14, 18, 22) and j:
                texture.rod(f.p(*p(i, j-1)), f.p(*p(i, j)), .012, 0xa5a4a0, sides=4, cap=False)
    rod(f, crown, (0., 0., h+r+.64), .036, STEEL)


def tower(f, step, add):
    """The freestanding mast behind the bend, not an additional roof radar."""
    g = f.at(TOWER, AXIS)
    def block(l, r, back, front, top, low=-.08):
        add(rect(TOWER+l, TOWER+r, AXIS+back, AXIS+front), top, low)

    # The front flight reaches a lower terrace. A short flight on its right
    # returns to the railed upper plinth. Keep both landings wide enough to turn.
    first, upper = 2.61, 4.05
    for k in range(16):
        front = 11.-k*.263
        y = .05+.16*(k+1)
        tread(g, 0., front-.1315, 6.89, .263, y, .16, .012)
        step(rect(TOWER-3.445, TOWER+3.445, AXIS+front-.263, AXIS+front), y)
    g.box(1.2575, 5.957, .02, 9.405, 1.668, first-.02, 0x988f80)
    g.box(5.299, 4.046, .02, 1.322, 2.154, first-.02, 0x988f80)
    step(rect(TOWER-3.445, TOWER+5.96, AXIS+5.123, AXIS+6.792), first)
    step(rect(TOWER+4.638, TOWER+5.96, AXIS+2.969, AXIS+5.123), first)
    railing(g, 3.43, 5.923, 6.778, first, first)
    railing(g, 4.638, 5.923, 2.985, first, first)
    railing(g.at(5.923, 0., pi/2), -6.778, -2.985, 0., first, first)
    block(3.433, 5.968, 6.729, 6.832, first+1.045)
    block(4.594, 5.968, 2.929, 3.035, first+1.045)
    block(5.873, 5.972, 2.94, 6.823, first+1.045)
    for side in (-1, 1):
        u = side*3.565
        rod(g, (u, 11., .185), (u, 6.792, first+.13), .164, 0xcac3b3, 4)
        block(u-.17, u+.17, 6.834, 11.09, first+.26)
        for k in range(16):
            g.box(u, 10.8685-k*.263, 0., .264, .264, .174+.16*k, 0xb5ab99)
    turn = g.at(4.638, 4.046, pi/2)
    for j in range(9):
        u = 4.638-j*.268
        y = first+.16*(j+1)
        tread(turn, 0., u-4.638-.134, 2.154, .268, y, .16, .019)
        step(rect(TOWER+u-.268, TOWER+u, AXIS+2.969, AXIS+5.123), y)
    # A square foundation and open terrace wrap the reinforced concrete pier.
    platform = polygon(*[(TOWER+u, AXIS+d) for u, d in
                         ((-4.72, 5.123), (2.226, 5.123), (2.226, 2.969),
                          (4.72, 2.969), (4.72, -4.82), (-4.72, -4.82))])
    g.mesh('solid').walls(platform, 0., upper, 0xaaa393)
    g.mesh('paving').floor(platform, upper, 0xbab3a2, 3.6)
    step(platform, upper)
    repeat(g, -4.72, 2.23, 5.131, first, upper, PLINTH, 3.41)
    railing(g, -4.684, 2.226, 5.115, upper, upper, .797)
    block(-4.769, 2.252, 5.048, 5.165, upper+.84)
    railing(g, 2.226, 4.638, 2.993, upper, first, .87)
    block(2.19, 4.69, 2.891, 3.034, upper+.91)
    railing(g, 2.226, 4.638, 5.111, upper, first, .847)
    block(2.19, 4.691, 5.054, 5.167, upper+.91)
    railing(g.at(-3.42, 0., pi/2), -6.794, -5.117, 0., first, first)
    block(-3.49, -3.37, 5.084, 6.828, first+1.037)
    for x, d, w, ang in ((-4.68, .15, 9.90, -pi/2), (0., -4.77, 9.33, pi),
                          (4.68, -.902, 7.68, pi/2)):
        railing(g.at(x, d, ang), -w/2, w/2, 0., upper, upper, .806)
        if d < -4.:
            block(-4.75, 4.75, d-.05, d+.05, upper+.86)
        else:
            block(x-.055, x+.055, d-w/2, d+w/2, upper+.86)

    block(-3.19, 3.19, -2.79, 2.79, 36.71)
    g.box(0., 0., upper, 6.37, 5.56, 25.7, 0xe5e1d8)
    for j in range(4):
        wall = g.at(0., 0., j*pi/2)
        d, width = (3.19, 5.55) if j % 2 else (2.79, 6.37)
        for k in range(7):
            y = upper+3.67*k
            repeat(wall, -width/2, width/2, d, y, y+3.67, WALL, 6.4, 0xedeade)
            if k > 0:
                panel(wall, -.463, .463, d+.032, y, y+3.67, PANES[1 if k % 3 else 0], 0x747475)
                for n in range(4):
                    wall.panel(0., d+.054, y+.9175*n, .984, .06, ALLOY)
                for side in (-1, 1):
                    wall.box(side*.521, d+.085, y, .12, .166, 3.67, 0xb5ac94)
        wall.box(0., d+.015, upper+3.6, width+.126, .16, .094, 0xa89f90)
    for x in (-1.995, 1.995):
        panel(g, x-.405, x+.405, 2.881, upper+.59, upper+3.103, MARBLE)
    g.box(0., 2.82, upper-.014, 1.52, .268, 2.69, 0x343331, 'metal')
    for side in (-1, 1):
        g.box(side*.36, 2.957, upper+.109, .661, .034, 2.4, 0x4b4a43)
        g.box(side*.159, 3.019, upper+.972, .047, .068, .441, 0x908569)
    panel(g, -1.019, 1.019, 3.029, upper+2.692, upper+3.554, TOWER_SIGN)
    g.box(0., 3.038, upper+3.568, 2.375, .786, .133, 0x8e8778)
    block(-.809, .809, 2.77, 3.052, upper+2.71)
    # Two projecting observation decks with an inset dark ribbon window.
    for y, width, h, col in ((29.635, 8.23, .311, 0x9d9992), (29.943, 8.01, 2.782, 0xdfdfd7),
                             (32.704, 10.18, .375, 0xb1ac9e), (33.061, 8.41, 2.798, 0x454c4f),
                             (35.812, 9.21, .312, 0xa79f92), (36.119, 6.83, .43, 0xc0bcb1)):
        g.box(0., 0., y, width, width, h, col)
    for j in range(4):
        wall = g.at(0., 0., j*pi/2)
        for k in range(7):
            x = (k-3)*1.182
            wall.panel(x, 4.23, 33.161, 1.135, 2.442, 0x39474b, 'window', 0x75808a)
            wall.panel(x-.589, 4.26, 33.11, .052, 2.511, 0x787c78, 'metal')
        railing(wall, -5.038, 5.038, 5.046, 33.034, 33.034)
    sphere(g, 40.61, 5.39)
    block(-5.15, 5.15, -5.15, 5.15, 46.52, 29.634)


def fan_palm(f, u, d, h, rng):
    """Folded fan leaves and the dried skirt of a windmill palm."""
    if h > 1.8:
        trunk = f.mesh('bark')
        trunk.rod(f.p(u, d, .051), f.p(u, d, h), .149, 0x775638, .201, 9)
        trunk.rod(f.p(u, d, h*.501), f.p(u, d, h-.096), .152, 0x5a402c, .34, 9)
    leaves = f.mesh('solid')
    for k in range(27):
        a = k*2.39996
        g = f.at(u, d, a)
        droop = k < 5
        level = (.72 if droop else rng.uniform(-.27, .65))
        size = rng.uniform(.81, 1.26)*min(1., h*.316)
        col = rng.choice((0x51462e, 0x3e3a26)) if droop else rng.choice((0x264c33, 0x345035, 0x384924))
        p = g.p(0., .1, h)
        b = g.p(0., size*.49, h-size*.281 if droop else h+size*level)
        top = h-size*.52 if droop else h+size*(level+.14)
        leaves.tri(p, g.p(-.049, size*.53, top), g.p(.049, size*.53, top), col)
        for j in range(11):
            v = (j-5)*.122
            end = size*(.65 if droop else 1.34-v*v)
            tip = top-size*((.86+.08*cos(5*k)) if droop else .35+v*v)+.175*rng.random()
            left, right = g.p(size*(v-.059), end, tip), g.p(size*(v+.059), end, tip)
            mid = g.p(size*v, end-.076, tip+.087)
            leaves.tri(b, left, mid, col)
            leaves.tri(b, mid, right, tint(col, 1.38))


def frontage(f, data, drive, add):
    from oufang_facade import winter_plane

    # Replace the existing row with the winter prefab. Keep every tree ID.
    # Move the original centreline tree, bench and bin away from the stairs.
    species = 'planeOufang'
    if species not in f.pack.defs:
        species = winter_plane(f.pack)
    row = [(6.25, 6.25), (15.14, 10.92), (24.0, 45.62), (32.69, 37.229),
           (41.54, 41.54), (50.43, 50.43), (59.30, 59.30), (68.36, 68.36),
           (77.23, 77.23), (86.11, 86.11)]
    for j, (old, new) in enumerate(row):
        tree, = (p for p in data['trees'] if abs(local(*p[:2])[0]-old) < .069 and 5. < local(*p[:2])[1] < 8.)
        group, item = next((key, r) for key in ('plane0', 'plane1') for r in f.pack.instances[key]
                           if dist(tree[:2], (r[0], r[2])) < .017)
        f.pack.instances[group].remove(item)
        _, d = local(*tree[:2])
        x, z = plan(new, d)
        s = .77+(j*19 % 13)*.021
        f.pack.place(species, x, .021, z, .126+j*1.13, s, s*1.168, s)
        tree[:] = [round(x, 2), round(z, 2), round(.356*s, 2)]
    for key in ('bench', 'bin'):
        for item in f.pack.instances[key]:
            u, d = local(item[0], item[2])
            if LEFT < u < RIGHT and 8.36 < d < 11.:
                x, z = plan(u+19., d-.54)
                item[0], item[2] = round(x, 3), round(z, 3)

    pavement = polygon((LEFT, 0.), (RIGHT, 0.), (RIGHT, 5.93), (RIGHT+2.56, 11.8),
                       (LEFT-2.58, 11.8), (LEFT, 5.93))
    tower_walk = rect(TOWER-4.39, TOWER+4.73, AXIS+10.94, -21.33)
    f.mesh('tarmac').floor(pavement.union(tower_walk).difference(drive.buffer(.012)), .046, 0xe2dfd7, 6.28)
    rng = Random(153352)
    for x in (5.33, 11.18, 39.68, 44.18, 49.68, 56.36, 62.38, 68.59, 76.15, 81.14):
        d = 4.07+rng.uniform(-.31, .25)
        fan_palm(f, x, d, rng.uniform(4.06, 5.93), rng)
        add(rect(x-.17, x+.17, d-.17, d+.17), 4.01)
    for lo, hi in ((1.02, LEFT-.16), (RIGHT+.28, 82.89)):
        f.mesh('grass').floor(rect(lo, hi, .17, 5.76), .044, 0x648243, 2.78)
        for j in range(round((hi-lo)*2.16)):
            x, z = plan(rng.uniform(lo, hi), rng.uniform(4.18, 5.29))
            f.pack.place('shrub', x, .032, z, rng.random()*tau, .684, .51, .496)
    for s in (-1, 1):
        u = ENTRY+s*10.68
        g = f.at(u, 2.259)
        lathe(g, [(0., 0., .046, .532, .532), (0., 0., .19, .498, .498),
                  (0., 0., .602, .281, .281), (0., 0., .789, .36, .36),
                  (0., 0., .927, .78, .78), (0., 0., 1.312, .94, .94),
                  (0., 0., 1.34, .876, .876), (0., 0., 1.225, 0., 0.)], 0xc5b793, 24)
        add(rect(u-.752, u+.752, 1.54, 3.004), 1.377)
        for k in range(9):
            angle = tau*k/9
            x, z = plan(u+.61*cos(angle), 2.259+.61*sin(angle))
            f.pack.place('shrub', x, 1.288, z, angle, .316, .216, .299)
        fan_palm(f, ENTRY+2.661*s, FRONT+.713, BASE+.84, rng)
        fan_palm(f, TOWER+5.473*s, AXIS+8.547, 3.93, rng)
        add(rect(TOWER+5.473*s-.162, TOWER+5.473*s+.162, AXIS+8.39, AXIS+8.71), 3.92)


def bake(m, data, drive, slots):
    """Preserve footprint, point-of-interest, facade and fixture indices."""
    site, = (b for b in data['buildings'] if b[3] == SITE)
    assert site[0] == NAME and abs(site[1]-HEIGHT) < .01
    assert len(slots) == len(set(slots)) == 9
    ring = site[2]
    assert len(ring) == 11 and dist(local(*ring[0]), (0., 0.)) < .04
    assert dist(local(*ring[1]), (83.29, 0.)) < .04
    courtyard = [(LEFT, 0.), (LEFT, REAR), (RIGHT, REAR), (RIGHT, 0.)]
    ring[1:1] = [[round(q, 5) for q in plan(*uv)] for uv in courtyard]
    assert Polygon(ring).is_valid
    poi, = (p for p in data['pois'] if p[0] == NAME)
    x, z = plan(ENTRY, -5.2)
    sx, sz = plan(ENTRY, FRONT)
    poi[1:3] = [round(x, 2), round(z, 2)]
    poi[4] = round(atan2(sx-x, z-sz), 4)
    f = Face(m, X, Z, -YAW)
    solids = data.setdefault('siteSolids', [])
    steps = data.setdefault('steps', [])
    road = drive.intersection(rect(-6., 106., -76., 29.))
    used = set()

    def add(poly, top, bottom=-.08, index=None):
        assert poly.is_valid and poly.area > .002 and top > bottom
        assert road.distance(poly) > .014, ('Changwang street', poly.bounds)
        entry = [outline(poly), round(top, 4), round(bottom, 4)]
        if index is None:
            solids.append(entry)
        else:
            assert index not in used
            data['facadeSolids'][slots[index]] = entry
            used.add(index)

    def step(poly, height):
        assert poly.is_valid and road.distance(poly) > .014
        steps.append([outline(poly.buffer(.003, join_style='mitre')), round(height+.005, 4)])

    wings(f, add)
    court(f, add)
    entrance(f, add)
    approach(f, step, add)
    tower(f, step, add)
    frontage(f, data, road, add)
    assert used == set(range(9))
    print('Changwang Building, twin stairs, covered courtyard and observation tower')


if __name__ == '__main__':
    target = ROOT/'Play/art/changwang.jpg'
    paint().save(target, quality=96, optimize=True, subsampling=0)
    print('Changwang, 2048 x 2048', target)
