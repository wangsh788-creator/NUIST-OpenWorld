"""Ou Fang Building, west entrance and three wings (OpenStreetMap 1114839562).

The two ground-level views look east from Oufang Garden. Relative positions
of the five terraced roofs and the court follow the university's overhead
views (jjc.nuist.edu.cn/2023/0726/c1604a226880/pagem.psp and
wdy.nuist.edu.cn/2024/0509/c3400a243691/page.htm). Dimensions, inaccessible
elevations and the vestibule beyond the glass are visual estimates. All
artwork here is generated locally. No photographs are used as textures.
"""
from itertools import pairwise
from math import atan2, ceil, cos, dist, pi, sin, tau
from pathlib import Path
from random import Random

import numpy as np
from shapely import set_precision
from shapely.affinity import rotate, scale
from shapely.geometry import Point, Polygon
from shapely.ops import unary_union

import facade_design as style
from geometry import cross, mul, norm, pair, plus, sub, tint, xz
from street_detail import Face

SITE = '1114839562'
NAME = '藕舫楼'
HEIGHT = 32.40
# Southwest corner of the north wing. +u runs to the right in the
# photographs (towards Mingde). +d looks out, towards the pond.
X, Z = -1953.93, 127.13
YAW = atan2(18.94, 3.29)
NORTH, SOUTH, COURT = -19.20, 28.64, 17.20
BACK, RETURN = -56.04, -35.90
DOOR = 8.52
BASE, SILL, COPING = 5.73, 4.97, 6.36
PITCH = (HEIGHT-.84-BASE)/7.
GROUND, LANDING = .052, 1.412
STAIR_L, STAIR_R, EDGE = 4.30, 12.74, 2.34
COUNT, RUN = 8, .355
RAMP_L, RAMP_R, RAMP_OUT = 14.68, 28.31, 4.25
BRONZE, STEEL, INK = 0xab5c2b, 0x9da7a5, 0x29343b
SAND, SNOW = 0xc7aa88, 0xeeeae1
LAMP = (11.18, 7.51)
ATLAS = (0, 512, 2048, 512)
# Rectangles in this module's 512-pixel band, including the internal gutters.
SIGN = (4, 4, 1792, 164)
BANNER = (4, 176, 1136, 86)
FROST = (1148, 176, 648, 86)
DIRECTORY = (1804, 4, 240, 258)
PANES = [(4+136*i, 270, 128, 238) for i in range(6)]
NOTICE = [(820+136*i, 270, 128, 238) for i in range(3)]
BULLETIN = (1228, 270, 432, 238)
TILE = (1668, 270, 376, 238)


def paint(image, x, y, width, height):
    """Draw signs, sashes, notice stands and a reusable stone swatch."""
    from PIL import Image, ImageDraw, ImageFont
    from facade_textures import glass

    if (x, y, width, height) != ATLAS:
        raise ValueError('Ou Fang UV band moved')
    fonts = Path('C:/Windows/Fonts')
    kai = next((p for p in ('simkai.ttf', 'STKAITI.TTF') if (fonts/p).exists()), 'msyhbd.ttc')
    rnd = np.random.default_rng(1391)
    small, bold = 'msyh.ttc', 'msyhbd.ttc'

    def put(cell, artwork):
        a, b, w, h = cell
        assert artwork.size == (w, h)
        # Extrude edge texels into each gutter for trilinear filtering.
        pixels = np.pad(np.asarray(artwork), ((4, 4), (4, 4), (0, 0)), mode='edge')
        image.paste(Image.fromarray(pixels), (x+a-4, y+b-4))

    def stone(cell, pitch, rows, colour):
        w, h = cell[2:]
        yy, xx = np.indices((h, w))
        dx, dy = xx % pitch, yy % rows
        v = rnd.normal(0., 4.9, (h, w))
        # Fine aggregate, darker pores and the hairline shadow under each slab.
        v += rnd.normal(0., 2.8, (h//rows+1, w//pitch+1))[yy//rows, xx//pitch]
        v += rnd.normal(0., 3., (h//3+1, w//3+1))[yy//3, xx//3]
        v -= 24*(rnd.random((h, w)) < .019)
        v -= 66*((dx == 0) | (dy == 0))
        v += 14*((dx == 1) | (dy == 1))
        v -= 14*np.exp(-yy/13.)
        return Image.fromarray(np.clip(np.array(colour)+v[:, :, None], 0, 255).astype('uint8'))

    def word(im, rect, text, font, col, spacing=0, raised=False):
        l, t, r, b = rect
        # Rasterise letterforms at double size. The bounding box includes
        # upright Latin descenders and the left bearing of the italic brush.
        face = ImageFont.truetype(str(fonts/font), 164)
        letters = list(text) if spacing else [text]
        advance = [int(face.getlength(ch)) + spacing for ch in letters]
        mask = Image.new('L', (sum(advance)+130, 270))
        pen = ImageDraw.Draw(mask)
        at = 54
        for ch, step in zip(letters, advance):
            pen.text((at, 8), ch, font=face, fill=255, stroke_width=2 if raised else 0)
            at += step
        mask = mask.crop(mask.getbbox()).resize((r-l, b-t), Image.Resampling.LANCZOS)
        if raised:
            for du, dv, colour in ((5, 6, '#8f8778'), (3, 4, '#27313a'),
                                   (1, 2, '#20364b'), (0, -1, '#adbecb')):
                im.paste(colour, (l+du, t+dv, r+du, b+dv), mask)
        im.paste(col, rect, mask)

    sign = stone(SIGN, 128, 82, (220, 211, 196))
    for left, right, school, english in (
            (26, 732, '数学与统计学院', 'School of Mathematics and Statistics'),
            (816, 1763, '物理与光电工程学院', 'School of Physics and Optoelectronic Engineering')):
        word(sign, (left+3, 11, right-3, 104), school, kai, '#244f78', 24, True)
        word(sign, (left, 115, right, 149), english, 'arialbd.ttf', '#234e75', raised=True)
    put(SIGN, sign)
    led = Image.new('RGB', BANNER[2:], '#51171d')
    word(led, (27, 16, 1109, 68), '南京信息工程大学2026年藕舫楼实验室应急消防演练', bold, '#ffd5b1')
    draw = ImageDraw.Draw(led)
    for i in range(0, led.width, 4):
        draw.line((i, 0, i, led.height), fill='#7e302c')
    for j in range(0, led.height, 4):
        draw.line((0, j, led.width, j), fill='#6d2728')
    put(BANNER, led)
    band = Image.new('RGB', FROST[2:], '#126a97')
    word(band, (79, 20, 568, 64), '南京信息工程大学', bold, '#d5e4e9', 58)
    put(FROST, band)
    plaque = Image.new('RGB', DIRECTORY[2:], '#173c74')
    for k, ch in enumerate(NAME):
        word(plaque, (52, 20+75*k, 116, 77+75*k), ch, bold, '#ffdf99')
    for k, text in enumerate(('数学与统计学院', '物理与光电工程学院')):
        for j, ch in enumerate(text):
            word(plaque, (154+k*27, 20+24*j, 172+k*27, 38+24*j), ch, small, '#f4eee4')
    put(DIRECTORY, plaque)
    for i, cell in enumerate(PANES):
        pane = Image.new('RGB', cell[2:], '#2c343b')
        glass(pane, 4, 4, 120, 230, 417+i*7, curtain=i not in (0, 3, 4))
        draw = ImageDraw.Draw(pane)
        for j in (59, 180):
            draw.rectangle((3, j, 124, j+4), '#24333e')
            draw.line((4, j, 122, j), '#6f8187')
        if i % 2:
            draw.rectangle((113, 147, 116, 159), '#b0aca0')
        put(cell, pane)
    # Small boards convey the layout and subject of the lobby display,
    # without reproducing personal names, telephone numbers or QR codes.
    for k, cell in enumerate(NOTICE):
        card = Image.new('RGB', cell[2:], '#ad2330')
        draw = ImageDraw.Draw(card)
        draw.rectangle((4, 27, 123, 220), '#fff1d7')
        word(card, (12, 5, 116, 22), ('消防安全', '实验室安全', '应急演练')[k], bold, '#ffecd7')
        for j in range(3):
            t = j*60+37
            draw.ellipse((11, t+3, 40, t+32), '#c4483c')
            draw.polygon([(17,t+24), (20,t+11), (25,t+16), (28,t+5),
                          (34,t+23), (24,t+29)], '#ffd072')
            draw.rectangle((48,t+2,94,t+6), '#a0231e')
            for i in range(6):
                draw.line((48,t+11+i*5,112-((i+j+k)*7)%18,t+11+i*5), '#876f62', 2)
            draw.line((12, t+48, 114, t+48), '#d3986c')
        put(cell, card)
    board = Image.new('RGB', BULLETIN[2:], '#185581')
    draw = ImageDraw.Draw(board)
    word(board, (120, 10, 314, 33), '学院公告栏', bold, '#eaf8f8', 60)
    for j in range(3):
        for i in range(4):
            l, t = 8+105*i, 42+65*j
            draw.rectangle((l, t, l+98, t+57), '#e0e5da')
            draw.rectangle((l+3, t+3, l+95, t+17), '#4c95af')
            for q in range(5):
                draw.line((l+6, t+24+6*q, l+90-(i+j+q)*2, t+24+6*q), '#708c97', 2)
    put(BULLETIN, board)
    put(TILE, stone(TILE, 94, 59, (226, 222, 214)))


def plan(u, d):
    return xz(X, Z, YAW, u, d)


def local(x, z):
    return xz(0., 0., -YAW, x-X, z-Z)


def rect(l, r, a, b):
    return Polygon([plan(u, d) for u, d in ((l,a), (r,a), (r,b), (l,b))])


def outline(poly):
    return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]


def print_panel(f, left, right, d, low, top, cell, colour=0xffffff, uv=None):
    x, y, w, h = cell
    coords = uv or style.uv((x+ATLAS[0], y+ATLAS[1], w, h))
    f.mesh('streetscape').quad(f.p(left, d, low), f.p(right, d, low),
                                f.p(right, d, top), f.p(left, d, top), colour, coords)


def cladding(f, l, r, d, y, top, col=0xf5f1e8):
    """Aligned honed granite without stretching a tile across the whole facade."""
    x, b, w, h = TILE
    u, v, end, _, _, high, _, _ = style.uv((x, ATLAS[1]+b, w, h))
    count = max(1, round((r-l)/4.8))
    rows = max(1, round((top-y)/2.8))
    for j in range(rows):
        base, cap = y+(top-y)*j/rows, y+(top-y)*(j+1)/rows
        for k in range(count):
            a, c = l+(r-l)*k/count, l+(r-l)*(k+1)/count
            s = u+(end-u)*min(1., (c-a)/4.5)
            t = v+(high-v)*min(1., (cap-base)/2.7)
            print_panel(f, a, c, d, base, cap, TILE, col, (u,v,s,v,s,t,u,t))


def stone_deck(f, l, r, back, front, height, colour):
    """Use the pale cut-stone swatch on the stair treads and flat roofs."""
    x, b, w, h = TILE
    u, v, end, _, _, high, _, _ = style.uv((x, ATLAS[1]+b, w, h))
    nx, nz = max(1, round((r-l)/4.8)), max(1, round((front-back)/3.0))
    dx, dz = (r-l)/nx, (front-back)/nz
    s, t = u+(end-u)*min(1.,dx/4.6), v+(high-v)*min(1.,dz/2.9)
    uv = (u,v,s,v,s,t,u,t)
    batch = f.mesh('streetscape')
    for j in range(nz):
        d = front-j*dz
        for k in range(nx):
            a = l+k*dx
            batch.quad(f.p(a,d,height), f.p(a+dx,d,height),
                       f.p(a+dx,d-dz,height), f.p(a,d-dz,height), colour, uv)


def sides(f, l, r, back, front, low, top, col):
    for x, a, b in ((l,back,front), (r,front,back)):
        f.quad((x,a,low), (x,b,low), (x,b,top), (x,a,top), col)


def ledge(f, l, r, back, front, low, top, col):
    mid, depth = (l+r)/2, front-back
    f.panel(mid, front, low, r-l, top-low, tint(col,.89), upper=col)
    f.tiletop(mid, (front+back)/2, low, r-l, depth, tint(col,.54), down=True)
    f.tiletop(mid, (front+back)/2, top, r-l, depth, tint(col,1.11))


def glass(f, l, r, d, y, top, col):
    """Independent bottom-first panes for the native night-light pass."""
    f.panel((l+r)/2, d, y, r-l, top-y, tint(col,.80), 'window', tint(col,1.16))


def sash(f, l, r, d, y, top, key, opening=False):
    """Tinted classroom sash. A few top-hung vents lean out of the reveal."""
    ix = key % 6
    pane = PANES[ix]
    c = (0x597181, 0x587183, 0x81949b, 0x617a85, 0x546775, 0x72848c)[ix]
    off = d+.015
    if key % 3 == 0:
        glass(f, l, r, off, y, top, c)
        for pct in (.237, .748):
            f.panel((l+r)/2, off+.032, y+pct*(top-y), r-l, .054, INK, 'metal', 0x526065)
    else:
        print_panel(f, l, r, off, y, top, pane, tint(0xf3f5f9,.88+(key%5)*.026))
    if opening:
        start, end = y+(top-y)*.256, y+(top-y)*.732
        a, b = off+.241, off+.052
        l, r = l+.054, r-.054
        f.quad((l,a,start), (r,a,start), (r,b,end), (l,b,end), 0x4e6573,
               'window', (0x314454,0x314454,0x788e9b,0x788e9b))
        f.panel((l+r)/2, a+.006, start-.027, r-l+.043, .061, INK, 'metal', 0x92a2a2)
        for x in (l, r):
            f.mesh('metal').tri(f.p(x, a, start), f.p(x, b, end), f.p(x,b,start), 0x20282f)


def grid(f, width, bays, levels, *, light_top=False, seed=0, detail=True):
    """Deep square-cut sandstone lattice, narrow shadow slots and white attic."""
    step = width/bays
    thick = min(.44, .242*step)
    back = -.545 if detail else -.255
    for j in range(levels):
        white = light_top and j == levels-1
        stone = SNOW if white else SAND
        y = BASE+j*PITCH
        top = y+PITCH
        low = y+(.51 if white else 1.075)
        ledge(f, 0., width, back, 0., y, y+.29, stone)
        if white:
            ledge(f, 0., width, back, 0., y+.29, low, stone)
        else:
            # The pierced spandrel is a real recess, not another row of windows.
            f.panel(width/2, back, y+.29, width, .535, 0x846d58, upper=0x453f3c)
            ledge(f, 0., width, back, -.017, y+.825, low, stone)
        for k in range(bays):
            a = k*step + (thick if k == 0 else thick/2)
            b = (k+1)*step - (thick if k == bays-1 else thick/2)
            key = seed+31*k+17*j
            sash(f, a, b, back, low, top, key, opening=detail and key % 19 == 4)
    for start, finish, stone in ((0, levels-int(light_top), SAND),
                                 (levels-1, levels, SNOW) if light_top else (0, 0, SNOW)):
        if finish <= start:
            continue
        low, top = BASE+start*PITCH, BASE+finish*PITCH
        for k in range(bays+1):
            mid = min(width-thick/2,max(thick/2,k*step))
            out = .047 if k % 5 == 0 else .019
            shade = tint(stone, .954+.012*((k*7+seed)%6))
            sides(f, mid-thick/2, mid+thick/2, back, out, low, top, tint(shade,.75))
            for j in range(start, finish):
                y = BASE+j*PITCH
                cladding(f, mid-thick/2, mid+thick/2, out, y, y+PITCH, tint(shade,1.12))
            f.tiletop(mid, (out+back)/2, top, thick, out-back, shade)
    y = BASE+levels*PITCH
    ledge(f, 0., width, back, .017, y, y+.84, SNOW if light_top else SAND)


def punched(f, width, bays, levels, *, first=0, pale=True, margin=.68, seed=0):
    """Quieter light limestone return with deeply punched vertical slots."""
    span = (width-2*margin)/bays
    w = min(1.18, span*.56)
    material = 0xfffefd if pale else 0xe7cda8
    for j in range(first, levels):
        y, top = BASE+j*PITCH, BASE+(j+1)*PITCH
        low, head = y+.76, top-.375
        cladding(f, 0., width, 0., y, low, material)
        cladding(f, 0., width, 0., head, top, material)
        last = 0.
        for k in range(bays):
            x = margin+(k+.5)*span
            l, r = x-w/2, x+w/2
            cladding(f, last, l, 0., low, head, material)
            # Reveal normals point into each opening.
            sides(f, l, r, .0, -.224, low, head, 0xa09d91)
            f.tiletop(x, -.112, low, w, .224, 0xc8c5bc)
            f.tiletop(x, -.112, head, w, .224, 0x786f65, down=True)
            key = j*19+k*41+seed
            sash(f, l, r, -.224, low, head, key, key % 29 == 8)
            last = r
        cladding(f, last, width, 0., low, head, material)
    cladding(f, 0., width, 0., BASE+levels*PITCH, BASE+levels*PITCH+.84, material)


def arcade(f, width, bays, skip=0):
    """Low glazed base on the less visible perimeter, behind paired columns."""
    step = width/bays
    for k in range(skip, bays):
        a, b = k*step, (k+1)*step
        cladding(f, a, b, -.11, -.08, 1.12, 0xa7a398)
        if k%6 == 2:
            cladding(f, a, b, -.11, 1.12, BASE, 0xe0d7c8)
        else:
            for n in range(3):
                l = a+n*step/3.
                glass(f, l, l+step/3, -.108, 1.12, 4.74, 0x46535a)
                f.panel(l, -.062, 1.12, .063, 3.62, INK)
            f.panel((a+b)/2, -.065, 3.62, step, .089, 0x495256)
            cladding(f, a, b, -.11, 4.74, BASE, 0xe7dfd3)
        f.box(a+.205, -.115, -.08, .41, .235, BASE+.08, 0xcac2b4)
    f.box(width-.21, -.115, -.08, .42, .235, BASE+.08, 0xcac2b4)


def balustrade(f, width, y, count, height=1.01):
    """Toughened glass roof balustrade, with narrow metal posts."""
    bay = width/count
    for j in range(count):
        x = (j+.5)*bay
        f.panel(x, 0., y+.11, bay-.046, height-.13, 0x7fa2ae, 'glass', 0xc1dae1)
    for j in range(count+1):
        f.box(j*bay, 0., y, .035, .042, height, STEEL, 'metal')
    f.box(width/2, 0., y+height, width+.055, .054, .044, 0xb5c3c5, 'metal')


def terrace(f, start, end, levels, deck, rng):
    """A planted reading terrace and its recessed glazed access bay."""
    span, width = start-end, SOUTH-COURT
    outer = f.at(SOUTH, start, pi/2)
    inner = f.at(COURT, end, -pi/2)
    grid(outer, span, max(4, round(span/1.66)), levels, seed=levels+22)
    punched(inner, span, max(3, round(span/2.12)), levels, seed=levels+31)
    f.tiletop((SOUTH+COURT)/2, (start+end)/2, deck, width, span, 0xb6a896)
    bed = f.mesh('grass')
    bed.floor(rect(COURT+.18, SOUTH-.18, end+.20, start-.20), deck+.014, 0xb5bc78, 4.)
    apron = Polygon([plan(COURT+u, start-v) for u,v in
                      ((.67,1.17), (3.,.64), (8.55,.93), (width-.74,3.34),
                       (width-1.,span-2.35), (6.67,span-.38),
                       (2.24,span-.39), (.73,4.35))])
    f.mesh('slabs').floor(apron, deck+.028, 0xe7d0b3, 3.22)
    f.box(COURT+2.04, start-3.81, deck+.02, 2.13, .46, .37, 0x977754)
    f.box(COURT+2.04, start-3.81, deck+.37, 2.23, .52, .078, 0xc09566)
    for j in range(8):
        x, z = plan(COURT+.78+1.35*j, start-.58 if j%3 else end+1.52)
        f.pack.place('shrub', x, deck+.047, z, rng.random()*tau, .59, .53, .59)
    lip = SNOW if levels == 5 else 0xd7b689
    f.box((SOUTH+COURT)/2, start-.14, deck, width, .29, .17, lip)
    f.box(COURT+.14, (start+end)/2, deck, .29, span, .17, lip)
    f.box(SOUTH-.14, (start+end)/2, deck, .29, span, .17, lip)
    for edge, length in ((f.at(COURT,start-.21),width),
                         (outer.at(0.,-.17),span), (inner.at(0.,-.17),span)):
        balustrade(edge, length, deck+.16, ceil(length/1.65))
    # Each stair-step in the skyline has a shadowed glass wall with a
    # white surround. At the last deck the wall closes the eastern end.
    if levels >= 5:
        return
    g = f.at(COURT, end)
    for j in range(8):
        l, r = j*width/8, (j+1)*width/8
        glass(g, l, r, .039, deck, deck+PITCH, 0x485f68)
        g.panel(l, .099, deck, .063, PITCH, 0x323f46)
    g.panel(width/2, .081, deck+2.36, width, .076, 0x354144)
    g.box(width/2, .52, deck+PITCH-.42, width+.02, 1.24, .42, SNOW)
    for k in (.225, width-.225):
        g.box(k, .52, deck, .45, 1.24, PITCH-.39, SNOW)


def rooftop(f):
    """The L-shaped upper roof, plant rooms, shared pipeway and fan bank."""
    roof = unary_union([rect(NORTH,0.,BACK,0.), rect(0.,COURT,BACK,RETURN)])
    stone_deck(f, NORTH, 0., BACK, 0., HEIGHT-.22, 0xded4ca)
    stone_deck(f, 0., COURT, BACK, RETURN, HEIGHT-.22, 0xded4ca)
    curb = roof.difference(roof.buffer(-.245, join_style='mitre'))
    f.mesh('solid').walls(curb, HEIGHT-.245, HEIGHT, SNOW)
    f.mesh('solid').floor(curb, HEIGHT, 0xe7e4d9)
    for u, d, w, depth in ((-14.16,-22.61,8.0,14.6), (10.35,-50.74,9.28,7.35)):
        f.box(u, d, HEIGHT-.24, w, depth, 2.55, 0xdfd7ca)
        f.box(u, d, HEIGHT+2.30, w+.34, depth+.33, .145, 0xece8de)
        f.box(u, d, HEIGHT+2.44, w-.32, depth-.32, .081, 0x9e9c98)
        for j in range(6):
            f.panel(u, d+depth/2+.018, HEIGHT+.33+.182*j, w*.59, .116, 0x606469)
    for j in range(12):
        u, d = -5.86, -5.1-j*1.77
        f.box(u, d, HEIGHT-.23, 2.06, 1.49, 1.24, 0x9caaa8)
        f.box(u, d, HEIGHT+.97, 2.13, 1.56, .098, 0xe1e0d8)
        for du in (-.49, .49):
            p = plan(u+du, d)
            f.mesh('metal').rod(pair(p,HEIGHT+1.058), pair(p,HEIGHT+1.117), .405, INK, sides=9)
    for k in range(3):
        u, d = -3.27-.36*k, -44.8-.36*k
        f.box(u, (d-4.1)/2, HEIGHT+.053, .27, -d-4.1, .28, STEEL, 'metal')
        f.box((u+10.4)/2, d, HEIGHT+.042, 10.4-u, .271, .27, STEEL, 'metal')


def wings(f):
    """Orient all returns and corners using the same west-facing frame."""
    west = f.at(NORTH, 0.)
    arcade(west, -NORTH-5.2, 4)
    cladding(west, 0., 1.36, 0., BASE, HEIGHT, 0xfdfdfa)
    for j in range(7):
        y = BASE+j*PITCH
        glass(west, 1.36, 4.06, -.015, y, y+PITCH, 0x426276)
        west.panel(2.71, .014, y, 2.69, .17, INK, 'metal')
        west.panel(2.71, .014, y, .068, PITCH, 0x454c4e, 'metal')
    cladding(west, 1.36, 4.06, 0., HEIGHT-.84, HEIGHT)
    grid(west.at(4.06,0.), -NORTH-4.06, 10, 7, light_top=True, seed=2)
    grid(f.at(0., 0., pi/2), -RETURN, 23, 7, light_top=True, seed=5)
    punched(f.at(0.,RETURN), COURT, 7, 7, first=1, margin=1.64, seed=11)
    north = f.at(NORTH, BACK, -pi/2)
    east = f.at(COURT, BACK, pi)
    for face, width, columns in ((north,-BACK,26), (east,COURT-NORTH,17)):
        arcade(face, width, round(width/4.3))
        punched(face, width, columns, 7, seed=13)
    # The stepped wing rises eastward in five independent roof gardens.
    stops = (-6.84, -15.24, -23.64, -32.04, -40.44, BACK)
    rng = Random(1114839562)
    arcade(f.at(SOUTH,stops[0],pi/2), stops[0]-BACK, 12)
    arcade(f.at(SOUTH,BACK,pi), SOUTH-COURT, 3)
    for levels, (start, end) in enumerate(pairwise(stops), 1):
        terrace(f, start, end, levels, BASE+levels*PITCH+.84, rng)
        if levels == 1:
            face = f.at(COURT, start)
            for j in range(8):
                span = (SOUTH-COURT)/8
                glass(face, j*span, (j+1)*span, 0., BASE, BASE+PITCH, 0x657f8a)
                face.box(j*span, .045, BASE, .087, .127, PITCH, STEEL, 'metal')
            face.box((SOUTH-COURT)/2, .056, BASE+PITCH, SOUTH-COURT, .16, .84, SNOW)
    punched(f.at(SOUTH, BACK, pi), SOUTH-COURT, 5, 5, pale=False, seed=15)
    # Only the two upper floors of the eastern block rise completely
    # above the southern terraces. The lower step exposes one extra bay.
    for start, end, first in ((RETURN, stops[-2], 4), (stops[-2], BACK, 5)):
        depth = start-end
        punched(f.at(COURT, start, pi/2), depth, round(depth/2.13), 7, first=first)
    rooftop(f)


def garden_roof(f):
    """A second garden sits one floor above the low skylit entrance hall."""
    end = -13.35
    y = BASE+PITCH+.84
    g = f.at(0., end)
    f.mesh('slabs').floor(rect(0.,COURT,RETURN,end), y, 0xe2cdb1, 4.26)
    f.mesh('grass').floor(rect(.21,COURT-.21,RETURN+.15,end-.18), y+.017, 0x9ca065, 3.2)
    paved = Point(plan(8.53,-24.56)).buffer(8.04, quad_segs=2)
    f.mesh('slabs').floor(paved, y+.035, 0xdac1a6, 3.6)
    for j in range(6):
        u, d = 8.53+4.87*cos(j*pi/3), -24.56+4.87*sin(j*pi/3)
        f.at(u, d, pi/2-j*pi/3).box(0.,0.,y+.024,2.12,.53,.45,0xa9794e)
    for j in range(23):
        u = .86 if j%2 else COURT-.86
        x, z = plan(u, RETURN+1.43+(j//2)*1.87)
        f.pack.place('shrub', x, y+.011, z, j*1.63, .94, .82, .91)
    for j in range(10):
        glass(g, j*1.72, (j+1)*1.72, 0., COPING, y-.35, 0x546975)
        g.panel(j*1.72, .04, COPING, .08, y-COPING-.35, INK)
    g.box(COURT/2, .63, y-.36, COURT, 1.32, .36, 0xdbd7c9)
    balustrade(g.at(0.,.87), COURT, y, 11)
    # Two rows of four pyramidal rooflights at the west end of the court.
    for a in (0, 1):
        for j in range(4):
            u, d = 5.31+1.84*j, -6.97-1.84*a
            f.box(u, d, COPING, 1.84, 1.84, .27, 0x56656b)
            top = f.p(u,d,COPING+.85)
            corners = [f.p(u+dx,d+dz,COPING+.27) for dx,dz in
                       ((-.91,.91),(.91,.91),(.91,-.91),(-.91,-.91),(-.91,.91))]
            for p, q in pairwise(corners):
                f.mesh('metal').tri(p,q,top,0x89a9b6)
                f.mesh('metal').rod(p,top,.026,0xc0c5c3,sides=4,cap=False)


def building_name(f):
    """Shallow steel letters on the stone pier, visibly raised at close range."""
    from fontTools.ttLib import TTFont
    from east_arch import glyph, relief

    fonts = Path('C:/Windows/Fonts')
    face = next(p for name in ('simkai.ttf', 'STKAITI.TTF', 'msyhbd.ttc')
                if (p := fonts/name).exists())
    with TTFont(face, fontNumber=0, lazy=True) as font:
        for k, ch in enumerate(NAME):
            def at(x, y, depth):
                return f.p(-2.95+1.12*k+x, 2.188+depth, 3.52+y)
            shape = glyph(font, ch, .77, .68, .004)
            relief(f.mesh('metal'), shape, at, -.018, .066, 0xe2dfd0, 0x51565a, False)


def entrance(f):
    """Glass vestibule with visible ceiling, jambs, door tracks and display."""
    l, r, d = 1.11, 23.61, -.46
    # The doors are closed. Behind them the lighting and second glazing line
    # give depth when approaching the landing, without adding a playable room.
    rear = d-4.17
    f.tiletop((l+r)/2, (d+rear)/2, LANDING, r-l, d-rear, 0x90877e)
    f.tiletop((l+r)/2, (d+rear)/2, SILL, r-l, d-rear, 0x666460, down=True)
    sides(f, l, r, d, rear, LANDING, SILL, 0x827963)
    for h in (0., 1.07, 2.14):
        for u in (5.38,8.52,11.64,17.82,20.91):
            f.tiletop(u, d-.79-h, SILL-.024, 1.51, .082, 0xffefcd, 'glow', down=True)
    for u in (3.46, 12.88, 17.55, 22.1):
        f.box(u, d-2.53, LANDING, .61, .51, SILL-LANDING, 0xab9478)
    for i in range(20):
        x = l+(r-l)*(i+.5)/20.
        f.panel(x, rear, LANDING, (r-l)/20., SILL-LANDING, 0x223038, upper=0x5a6b70)
        f.panel(x-.53, rear+.032, LANDING, .071, SILL-LANDING, 0x1d272b)
        f.panel(x, rear+.04, LANDING+2.44, (r-l)/20., .09, 0x857f73)
        if i in (3, 9, 14, 17):
            f.panel(x, rear+.054, LANDING+.82, .77, 1.63, 0xad9472)
    for a, b, count in ((l,6.41,5), (6.41,10.63,4), (10.63,r,12)):
        door = a == 6.41
        bay = (b-a)/count
        for j in range(count):
            u = a+bay*j
            centre = u+bay/2
            f.panel(centre, d, LANDING, bay-.039, 2.51,
                    0x577281 if door else 0x658692, 'glass', 0x99afb9)
            glass(f, u+.017, u+bay-.017, d, LANDING+2.49, SILL, 0x394a56)
            f.box(u, d+.031, LANDING, .047 if door else .078, .105, SILL-LANDING,
                  0x8d9393 if door else 0x303839, 'metal')
            if u < 18.7:
                print_panel(f, u+.034, u+bay-.034, d+.067, LANDING+1.01, LANDING+1.147, FROST)
            else:
                for k in range(6):
                    f.panel(u+(k+.5)*bay/6, d-.93, LANDING, bay/6, 2.42,
                            0xaaa591 if (k+j)%2 else 0x706d61, upper=0x9b967d)
        f.box((a+b)/2, d+.027, LANDING, b-a, .115, .101, 0x667277, 'metal')
        f.box((a+b)/2, d+.027, LANDING+2.427, b-a, .121, .105, 0x464c4f, 'metal')
    f.box(DOOR, d+.102, LANDING+2.425, 4.51, .227, .142, 0x9b9992, 'metal')
    f.box(DOOR, d+.241, LANDING+2.428, .26, .088, .085, 0x283638)
    f.box(DOOR, d+.295, LANDING+2.46, .055, .018, .019, 0x67c0a3, 'glow')
    for x in (DOOR-2.12, DOOR+2.12):
        f.box(x, d+.118, LANDING, .12, .15, 2.487, 0x868984, 'metal')
        f.box(x, d+.24, LANDING+1.12, .211, .102, .36, 0x172a31)
        f.panel(x, d+.297, LANDING+1.17, .16, .21, 0x405967, upper=0x6e9cab)
    f.box(DOOR, d+.131, 4.118, 7.88, .169, .759, 0x241d1b)
    print_panel(f, DOOR-3.86, DOOR+3.86, d+.225, 4.175, 4.82, BANNER)
    for side in (-1,1):
        centre = DOOR+side*4.47
        for j in range(5):
            u = centre+(j-2)*.678
            for dx in (-.201,.201):
                f.box(u+dx, .29, LANDING, .029, .036, .84, INK, 'metal')
                f.box(u+dx, .29, LANDING, .064, .384, .042, INK, 'metal')
            f.box(u, .29, LANDING+.47, .662, .067, 1.185, 0x792421)
            print_panel(f, u-.312, u+.312, .332, LANDING+.494, LANDING+1.633,
                        NOTICE[(j+(side+1))%3])
    # Two cheeks close the otherwise open joint under the glazing.
    f.box(-2.05, .79, -.05, 6.32, 2.756, SILL+.05, 0xc7baa6)
    cladding(f, -5.21, 1.11, 2.177, -.01, SILL)
    print_panel(f.at(1.119,2.12,pi/2), .035, 2.538, 0., 2.34, 4.59, BULLETIN)
    building_name(f)
    f.box(24.195, .79, -.05, 1.17, 2.749, SILL+.05, 0xc6bcac)
    cladding(f, 23.61, 24.78, 2.177, -.01, SILL)
    # Continue the smaller wing to the north face of the stepped block.
    f.box(24.691, -3.66, -.07, .16, 6.45, SILL+.07, 0xc8baa5)
    cladding(f.at(24.785, -.4, pi/2), 0., 6.47, 0., -.03, SILL)
    g = f.at(24.78, -6.84)
    cladding(g, 0., SOUTH-24.78, 0., -.09, BASE)
    # Full soffit, recessed downlights, horizontal joints and a drip edge.
    f.box(9.785, .865, SILL, 30., 2.653, COPING-SILL, 0xc4b8a6)
    stone_deck(f, 0., COURT, -13.35, -.453, COPING, 0xdbd6c9)
    stone_deck(f, COURT, 24.78, -6.84, -.453, COPING, 0xdbd6c9)
    f.box(24.68, -3.62, SILL, .202, 6.42, COPING-SILL, 0xcec1ab)
    for k in range(22):
        u = 1.14+k*1.063
        f.tiletop(u,.864,SILL-.005,.012,2.63,0x706961,down=True)
        if k % 2 == 1:
            f.tiletop(u, 1.17, SILL-.011, .148, .147, 0x463e37, down=True)
            f.tiletop(u, 1.17, SILL-.017, .098, .097, 0xffedce, 'glow', down=True)
    for v in (.31,1.36):
        f.tiletop(12.37,v,SILL-.006,22.5,.013,0x6d655c,down=True)
    cladding(f, -5.21, 3.12, 2.205, SILL, COPING, 0xf9f3eb)
    cladding(f, 15.64, 24.78, 2.205, SILL, COPING, 0xf9f3eb)
    print_panel(f, 3.12, 15.64, 2.205, SILL+.03, COPING-.036, SIGN)
    f.box(9.785, 2.203, COPING-.035, 30.02, .067, .048, 0xe8dfcb)
    f.box(9.785, 2.212, SILL-.013, 30.02, .051, .046, 0x7f7363)
    f.box(19.3, -1.48, COPING+.93, 7.92, 2.88, .154, 0xddd5c5)
    for u in (15.6, 23.0):
        f.box(u, -1.43, COPING, .16, .16, .95, 0x8b9090, 'metal')
    balustrade(f.at(15.36,-.12),7.89,COPING+1.077,6,.73)


def handrail(f, a, b):
    """Uprights with square shoes, two rails and glass held in small clips."""
    x, d, y = a
    du, dv, dh = (q-p for p,q in zip(a,b))
    n = max(1, ceil(dist(a[:2],b[:2])/1.427))
    steel = f.mesh('metal')
    def at(t,h):
        return f.p(x+t*du,d+t*dv,y+t*dh+h)
    for j in range(n+1):
        u,v,h = x+j*du/n,d+j*dv/n,y+j*dh/n
        f.box(u,v,h-.04,.053,.056,1.082,BRONZE,'metal')
        f.box(u,v,h-.013,.1,.10,.091,0x73462f,'metal')
        if j == n:
            continue
        p, q = (j+.031)/n, (j+.969)/n
        f.mesh('glass').quad(at(p,.14),at(q,.14),at(q,.98),at(p,.98),0xb7c7bf)
        for high in (.26,.835):
            f.box(u,v,h+high,.112,.092,.037,0x705841,'metal')
    for h, rad, col in ((.122,.016,0x86482e),(1.027,.037,BRONZE),(1.05,.018,0xe4a05b)):
        steel.rod(at(0.,h),at(1.,h),rad,col,sides=6,cap=False)


def approach(f, data, add):
    """Eight walkable risers and a straight ramp from the Mingde end."""
    steps = data.setdefault('steps', [])
    centre, width = (STAIR_L+STAIR_R)/2., STAIR_R-STAIR_L
    rise = (LANDING-GROUND)/COUNT
    foot = EDGE+COUNT*RUN
    # Individual nosings and a cap on the final landing share one level.
    for j in range(COUNT):
        back, front = foot-(j+1)*RUN, foot-j*RUN
        top = GROUND+(j+1)*rise
        cladding(f, STAIR_L, STAIR_R, front, top-rise, top, 0xb7b4b0)
        f.panel(centre, front+.003, top-.027, width, .027, 0x928a82, upper=0xd0c9be)
        stone_deck(f,STAIR_L,STAIR_R,back,front,top,0xd9d3ce)
        for v in (.047,.092):
            f.tiletop(centre, front-v, top+.003, width-.134, .018, 0x746e64)
        for k in range(5+j%2):
            u = STAIR_L+width*(k+1-.5*(j%2))/6.
            f.tiletop(u, front-.22, top+.003, .012, .21, 0x8e8377)
            f.panel(u, front+.004, top-rise, .012, rise, 0x7e756a)
        sides(f, STAIR_L, STAIR_R, back, front, -.005, top, 0xa89a87)
        steps.append([outline(rect(STAIR_L,STAIR_R,back-.003,front+.003)),round(top+.005,4)])
    for u in (STAIR_L, STAIR_R):
        handrail(f, (u,foot,GROUND+.115),(u,EDGE,LANDING))
        add(rect(u-.062,u+.062,EDGE-.06,foot+.063), LANDING+1.06)
    deck = unary_union([rect(1.10,23.63,-.46,EDGE),
                        rect(STAIR_R,RAMP_L,EDGE,RAMP_OUT)])
    stone_deck(f, 1.10, 23.63, -.46, EDGE, LANDING, 0xe5ded1)
    stone_deck(f, STAIR_R, RAMP_L, EDGE, RAMP_OUT, LANDING, 0xe5ded1)
    f.quad((STAIR_R,EDGE,0.),(STAIR_R,RAMP_OUT,0.),
           (STAIR_R,RAMP_OUT,LANDING),(STAIR_R,EDGE,LANDING),0xa99f91)
    steps.append([outline(deck.buffer(.004, join_style='mitre')),LANDING+.005])
    for l, r in ((1.09, STAIR_L), (RAMP_L, 23.67)):
        cladding(f, l, r, EDGE, 0., LANDING, 0xe0d9c8)
        handrail(f, (l,EDGE,LANDING),(r,EDGE,LANDING))
    handrail(f, (23.61,EDGE,LANDING), (23.61,-.34,LANDING))
    add(rect(RAMP_L-.063,23.71,EDGE-.063,EDGE+.063),LANDING+1.06)
    add(rect(23.55,23.68,-.46,EDGE+.063),LANDING+1.06)
    f.box(24.19, 1.92, -.05, 1.175, .842, LANDING+.05, 0xc3b9a6)
    cladding(f, STAIR_R, RAMP_L, RAMP_OUT, 0., LANDING)
    handrail(f, (STAIR_R,RAMP_OUT,LANDING), (RAMP_L,RAMP_OUT,LANDING))
    add(rect(STAIR_R-.05,RAMP_L+.06,RAMP_OUT-.065,RAMP_OUT+.065),LANDING+1.06)
    # The slope meets a square turning platform at the top. Use the same
    # plan and rise for its side cheeks, tread surface and NL13 profile.
    mid = (EDGE+RAMP_OUT)/2.
    length = RAMP_R-RAMP_L
    def h(u):
        return LANDING+(GROUND-LANDING)*(u-RAMP_L)/length
    q = rect(RAMP_L,RAMP_R,EDGE,RAMP_OUT)
    mesh = f.mesh('slabs')
    low = len(mesh.p)//3
    mesh.floor(q,0.,0xe7e4d8,3.65,fn=lambda x,z: h(local(x,z)[0]))
    slope = (LANDING-GROUND)/length
    normal = np.array([slope*cos(YAW),1.,slope*sin(YAW)])
    np.frombuffer(mesh.n,np.float32).reshape(-1,3)[low:] = normal/np.linalg.norm(normal)
    data.setdefault('siteFloors',[]).append(
        [round(v,5) for v in (*plan(RAMP_L,mid),LANDING+.005,
                              *plan(RAMP_R,mid),GROUND+.005,RAMP_OUT-EDGE)])
    for d in (EDGE,RAMP_OUT):
        a, b = (RAMP_L,RAMP_R) if d == RAMP_OUT else (RAMP_R,RAMP_L)
        f.quad((a,d,0.),(b,d,0.),(b,d,h(b)),(a,d,h(a)),0xbcb19a)
        first = RAMP_L if d == RAMP_OUT else 23.61
        handrail(f, (first,d,h(first)), (RAMP_R,d,GROUND))
        for i in range(ceil(RAMP_R-first)):
            l, r = first+i, min(first+i+1,RAMP_R)
            add(rect(l,r,d-.06,d+.06), h(l)+1.07)


def winter_plane(m):
    """A mature plane tree with pollarded forks and dry seed clusters."""
    rng = Random(121902)
    name = 'planeOufang'
    bark, far = m.prefab(name,'bark'), m.prefab(name,'bark',1)
    bud = m.prefab(name,'solid')
    points = [(0.,-.11,0.),(.032,.42,.02),(.086,1.65,-.04),(.235,3.28,.018),
              (.39,4.12,-.067), (.60,4.96,-.087)]
    radii = (.497,.383,.321,.305,.352,.227)
    def branch(path, sizes, n, colour):
        # Shared, tilted rings avoid daylight cracks at each crook of the trunk.
        u = (1.,0.,0.)
        height = 0.
        for k,(p,radius) in enumerate(zip(path,sizes)):
            axis = norm(sub(path[min(k+1,len(path)-1)],path[max(0,k-1)]))
            v = norm(cross(axis,u))
            u = cross(v,axis)
            if k:
                height += dist(path[k-1],p)
            base = len(bark.p)//3
            for j in range(n+1):
                angle = tau*j/n
                normal = plus(mul(u,cos(angle)),mul(v,sin(angle)))
                bark.vert(plus(p,mul(normal,radius)),normal,(j/n,height/1.94),colour)
                if k and j < n:
                    i = base+j-n-1
                    bark.i.extend((i,i+1,i+n+2,i,i+n+2,i+n+1))
    branch(points,radii,11,0xefe0c2)
    far.rod(points[0],points[-1],.384,0xc4bba7,.223,6,False)

    def grow(p, direction, span, up):
        return p[0]+span*cos(direction),p[1]+up,p[2]+span*sin(direction)

    def twig(p, angle, length, r, level):
        top = p
        for j in range(3):
            a = angle+rng.uniform(-.4,.4)
            tip = grow(top,a,length*rng.uniform(.22,.34),length*rng.uniform(.13,.39))
            root = plus(top,mul(norm(sub(top,tip)),r*.50))
            bark.rod(root,tip,r*(1.-.26*j),0xbbac91,
                     r*(.74-.26*j),3 if not level else 5,False)
            if level and j:
                fork = a+rng.uniform(.59,1.39)*(1 if j==2 else -1)
                twig(tip,fork,length*rng.uniform(.46,.77),r*.48,level-1)
            elif not level:
                for side in (1,-1):
                    start = tip
                    t = a + side*rng.uniform(.45,1.25)
                    for n in range(2):
                        tip2 = grow(start,t+rng.uniform(-.46,.46),
                                    rng.uniform(.17,.49),rng.uniform(-.19,.33))
                        bark.rod(start,tip2,.010-.003*n,0xa39985,.007-.004*n,3,False)
                        start = tip2
                if rng.random()>.37:
                    top = tip
                    continue
                drop = grow(tip,a,.027,-.14)
                bud.rod(tip,drop,.005,0x896441,.004,3,False)
                seed = grow(drop,a,.005,-.048)
                bud.rod(drop,seed,.026,0x8a5a32,.024,4,False)
                for k in range(3):
                    c = a+k*tau/3
                    u = grow(tip,c,.156,-.069)
                    v = grow(tip,c+.72,.09,-.02)
                    bud.tri(tip,u,v,(0xa15f29,0xb38439,0x776d39)[k])
            top = tip
        return top
    for k in range(6):
        a = tau*k/6+rng.uniform(-.27,.27)
        base = points[3+k//2]
        fork = grow(base,a,rng.uniform(.85,1.3),rng.uniform(1.28,2.11))
        elbow = grow(fork,a+.26,rng.uniform(.74,1.15),rng.uniform(1.11,2.29))
        branch((base,fork,elbow),(.192,.143,.092),8,0xe5cfa9)
        tip = twig(elbow,a,3.53,.085,2)
        twig(elbow,a-.69,2.73,.054,2)
        twig(fork,a+.84,2.95,.058,2)
        far.rod(base,elbow,.199,0xc5b699,.091,4,False)
        far.rod(elbow,tip,.091,0xada092,.026,3,False)
    return name


def trees(m,data):
    """Reseat only the five local stems, retaining all old tree table IDs."""
    transplants = [
        ((-1962.76,121.90), (-6.66,7.80), .96),
        ((-1958.87,113.52), (-13.88,7.54), .86),
        ((-1939.21,134.96), (19.57,8.77), 1.13),
        ((-1948.32,131.97), (1.42,8.07), 1.16),
        ((-1948.11,141.06), (24.39,7.36), .87)]
    species = winter_plane(m)
    for j,(old,new,scale) in enumerate(transplants):
        tree, = (item for item in data['trees'] if dist(old,item[:2]) < .018)
        group, item = next((key,entry) for key in ('plane0','plane1','osmanthus')
                           for entry in m.instances[key] if dist(old,(entry[0],entry[2])) < .018)
        m.instances[group].remove(item)
        x,z = plan(*new)
        m.place(species,x,0.,z,(YAW+(.1 if j==3 else pi if j==2 else j*1.63)),
                scale,scale*1.08,scale)
        tree[:] = [round(x,2),round(z,2),round(.35*scale,2)]
    shrubs = m.instances['shrub']
    def keep(p):
        u,d = local(p[0],p[2])
        return p[1] > .5 or not (0. < u < COURT and RETURN < d < 0.)
    shrubs[:] = [p for p in shrubs if keep(p)]


def forecourt(f,data,drive,add):
    rng = Random(7134)
    beds = [rect(-16.25,3.76,5.18,10.23), rect(12.91,26.65,5.19,10.23)]
    walk = unary_union([rect(-24.94,31.,.0,17.2),rect(-25.29,-18.03,-3.91,.1),
                        rect(-18.,-5.13,-.04,.15),rect(24.76,31.,-6.85,4.31)])
    road = drive.intersection(rect(-34.,35.,-10.,22.)).buffer(.016)
    forecourt = walk.difference(unary_union([*beds,road]))
    pavers = set_precision(forecourt,1/1024)
    f.mesh('paving').floor(pavers,GROUND,0xcedff8,4.8)
    for d in (10.51,16.92):
        f.tiletop(3.2,d,GROUND+.004,53.53,.11,0xa4967f)
    for u in (4.,12.61):
        f.tiletop(u,7.88,GROUND+.004,.093,5.51,0x897c68)
    for i, (bed, l, r) in enumerate(zip(beds,(-16.25,12.91),(3.76,26.65))):
        inner = bed.buffer(-.172,join_style='mitre')
        f.mesh('solid').walls(bed,0.,.237,0xb7ac9d)
        f.mesh('solid').floor(bed.difference(inner),.237,0xddd6c9)
        f.mesh('grass').floor(inner,.222,0x8b965e,3.05)
        add(bed,.235)
        for k in range(round((r-l)*3.5)):
            u = rng.uniform(l+.50,r-.50)
            d = rng.choice((5.84,9.54))+rng.uniform(-.34,.34)
            x,z = plan(u,d)
            f.pack.place('shrub',x,.214,z,rng.random()*tau,
                         .65,.27+rng.random()*.18,.51)
        for j in range(90):
            u, d = rng.uniform(l+.28,r-.28),rng.uniform(5.39,10.54)
            y = .236 if d < 10.23 else .061
            f.at(u,d,rng.uniform(-pi,pi)).tiletop(0.,0.,y,.093,.048,
                                                   rng.choice((0x997240,0xab6b3c,0xdba85d)))
    # Layered garden boulder and the staked sapling beside the right ramp.
    stone = Point(plan(14.96,8.31)).buffer(.64,quad_segs=2)
    stone = rotate(scale(stone,1.97,.95),YAW,use_radians=True)
    for k in range(5):
        g = stone.buffer(.065*k-.022*k*k, join_style='mitre')
        f.mesh('cement').walls(g,.223+.106*k,.329+.106*k,0xd8b58c)
        f.mesh('cement').floor(g,.329+.106*k,0xd7b68c)
    add(stone,.76)
    for u in (14.85,22.38):
        root = f.p(u,6.13,.217)
        tree = f.mesh('bark')
        tree.rod(root,f.p(u+.08,6.13,4.29),.065,0xb4a486,.027,6,False)
        for k in range(6):
            a = k*pi/3
            p = f.p(u+.04,6.13,2.43+k*.257)
            q = f.p(u+.67*cos(a),6.13+.67*sin(a),4.68+k*.162)
            tree.rod(p,q,.028,0xad9774,.009,4,False)
            if k%2:
                t = f.p(u+.68*cos(a),6.13+.68*sin(a),.22)
                tree.rod(t,f.p(u,6.13,1.67),.035,0x986e4e,sides=5,cap=False)
        add(rect(u-.12,u+.12,6.01,6.25),3.75,.22)
    # Dark square lantern with warm, fluted faces. The two crossing strips
    # match the pedestrian way without an extra point light or lamp ID.
    u, d = LAMP
    f.box(u,d,.044,.36,.36,.247,0x414344,'metal')
    f.box(u,d,.24,.246,.246,3.18,0x363739,'metal')
    f.box(u,d,3.36,.392,.392,1.84,0x28272a,'metal')
    f.box(u,d,5.19,.33,.33,.24,0x222328,'metal')
    for j in range(4):
        face = f.at(u,d,j*pi/2)
        for k in range(-2,3):
            face.panel(k*.057,.198,3.47,.027,1.63,0xd4c3a6,'glow')
        for k in (-1,1):
            face.panel(k*.077,.125,.38,.023,2.97,0x9f9e95,'metal')
    # Sloping blue wayfinding marker, separate from the metal wall letters.
    g = f.at(-2.85,4.43,-.16)
    g.box(0.,0.,GROUND,.98,.19,1.94,0x213951)
    g.box(0.,0.,GROUND,.997,.225,.126,0x64778b)
    print_panel(g,-.478,.478,.101,.247,1.97,DIRECTORY)
    add(rect(-3.388,-2.32,4.21,4.65),2.01)
    trees(f.pack,data)


def bake(m, data, drive, slots):
    """Replace the existing nine trim entries and append new surveyed details."""
    site, = (b for b in data['buildings'] if b[3] == SITE)
    assert site[0] == NAME and abs(site[1]-HEIGHT)<.01
    assert len(slots) == len(set(slots)) == 9
    assert max(abs(e-q) for p, target in zip(site[2], (
        (NORTH,0.), (0.,0.), (0.,RETURN), (COURT,RETURN),
        (COURT,-6.84), (SOUTH,-6.84), (SOUTH,BACK), (NORTH,BACK)))
               for e,q in zip(local(*p),target)) < .135
    f = Face(m,X,Z,-YAW)
    trim = data['facadeSolids']
    walls = data.setdefault('siteSolids',[])
    drive_near = drive.intersection(rect(-29.,38.,-65.,30.))
    def add(g, top, bottom=-.08, index=None):
        assert g.is_valid and g.area > .002 and top>bottom
        assert drive_near.distance(g)>.018, ('Ou Fang driveway',g.bounds)
        entry = [outline(g),round(top,4),round(bottom,4)]
        if index is None:
            walls.append(entry)
        else:
            trim[slots[index]] = entry

    # The original U-shaped OSM perimeter remains the main collider. The
    # low glass hall fills its missing central podium. Leave the landing open.
    add(rect(-.017,COURT+.025,RETURN-.025,-.434), COPING,index=0)
    add(rect(COURT-.043,24.78,-6.93,-.434),COPING,index=1)
    add(rect(-5.21,1.11,-.58,2.177),COPING,index=2)
    add(rect(-5.21,24.78,-.46,2.205),COPING,SILL,index=3)
    add(rect(23.61,24.78,-.56,2.34),COPING,index=4)
    add(rect(1.1,STAIR_L,EDGE-.065,EDGE+.065),LANDING+1.06,index=5)
    for j, side in enumerate((-1,1)):
        u = DOOR+side*4.47
        add(rect(u-1.68,u+1.68,.123,.419), LANDING+1.659,LANDING-.02,index=6+j)
    u, d = LAMP
    add(rect(u-.18,u+.18,d-.18,d+.18),5.43,index=8)
    add(rect(0.,COURT,RETURN,-13.35),BASE+PITCH+.84,COPING-.016)
    wings(f)
    garden_roof(f)
    entrance(f)
    approach(f,data,add)
    forecourt(f,data,drive,add)
    print('Ou Fang west entrance, 8 storeys, 5 stepped roof gardens and a skylit court')
