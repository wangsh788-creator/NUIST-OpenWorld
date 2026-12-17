"""Two west-campus teaching facades along service way 682188164.

The view looking NW beside Binjiang Plaza shows Lanjiang's projecting glass
screen and open top loggia in front of Yuejiang's tiled return. The unseen
sides and all bay measurements are inferred. Keep the two original outlines,
roof heights, granite skirts, signed west portals and street clearances.
"""
from math import atan2, dist, pi
from shapely.geometry.polygon import orient

import facade_design as style
from geometry import tint
from street_detail import Face

LANJIANG = '685183294'
YUEJIANG = '1114843833'

IVORY = 0xf1e6d5
BONE = 0xd8cebf
STONE = 0xd9d9d5
FRAME = 0xb6bdbe
DARK = 0x3e4b51


def _face(f, left, right, d, bottom, top, finish, tint_low, tint_high=None):
    """An uninterrupted swatch from the existing office atlas."""
    u0, v0, u1, _, _, v1, _, _ = style.uv(style.tile(finish))
    u1 = u0 + (u1-u0)*min(1., (right-left)/4.)
    v1 = v0 + (v1-v0)*min(1., (top-bottom)/4.)
    hi = tint_low if tint_high is None else tint_high
    f.mesh('office').quad(f.p(left, d, bottom), f.p(right, d, bottom),
                          f.p(right, d, top), f.p(left, d, top), tint_low,
                          (u0, v0, u1, v0, u1, v1, u0, v1),
                          shade=(tint_low, tint_low, hi, hi))


def _pane(f, x, d, y, w, h, colour, contrast=.79):
    # Only complete quads enter this batch. InstallWindows uses each bottom
    # corner to seed a light after dusk and lifts the light by 13.2 mm.
    f.panel(x, d, y, w, h, tint(colour, contrast), 'window', tint(colour, 1.12))


def _blade(f, x, w, back, out, y, top, col):
    """A pier or standing seam. Its ends meet the soffit and the sill."""
    l, r = x-w/2, x+w/2
    f.panel(x, out, y, w, top-y, tint(col, .92), upper=col)
    for a, b, c in ((l, back, out), (r, out, back)):
        f.quad((a, b, y), (a, c, y), (a, c, top), (a, b, top), tint(col, .82))


def _slab(f, l, r, back, out, y, h, col):
    x = (l+r)/2
    d = (back+out)/2
    f.panel(x, out, y, r-l, h, tint(col, .85), upper=col)
    f.tiletop(x, d, y, r-l, out-back, tint(col, .58), down=True)
    f.tiletop(x, d, y+h, r-l, out-back, col)
    for a, b, c in ((l, back, out), (r, out, back)):
        f.quad((a, b, y), (a, c, y), (a, c, y+h), (a, b, y+h), tint(col, .86))


def _rail(f, l, r, y):
    """Fine horizontals and square uprights behind a solid gallery apron."""
    x = (l+r)/2
    for rise in (.11, .285, .46, .64):
        f.panel(x, -.16, y+rise, r-l, .045 if rise < .60 else .072,
                0x646564, 'metal', 0xbabbb7)
    count = round((r-l)/1.46)
    for j in range(1, count):
        f.panel(l+j*(r-l)/count, -.145, y-.025, .053, .75, 0x8f938e, 'metal')


def _gallery(f, l, r, count, y, high, *, under_roof=False, has_rail=True):
    """Loggia with a real, shaded, 1.8 m recess behind the full-height piers."""
    bay = (r-l)/count
    for j in range(count):
        a = l+j*bay
        b = a+bay
        for k in (0, 1):
            # The rear wall uses the existing divided-window artwork. A
            # narrow sill on the room side catches light through each bay.
            p = a+bay*.5*k
            q = p+bay*.5
            slot = (j + k + int(y)) % 2
            f.mesh('office').quad(f.p(p, -1.83, y), f.p(q, -1.83, y),
                                  f.p(q, -1.83, high), f.p(p, -1.83, high),
                                  0x8c887f, style.uv(style.tile(slot)),
                                  shade=(0xa19d93, 0xa19d93, 0x686660, 0x686660))
        if has_rail:
            _rail(f, a, b, y+.64)
    _slab(f, l, r, -1.83, .015, y, .62, BONE)
    f.panel((l+r)*.5, .024, y+.605, r-l, .048, 0xe3dbcd)
    # On lower levels the underside of the next slab is already the ceiling.
    if under_roof:
        f.tiletop((l+r)*.5, -.915, high, r-l, 1.83, 0x817d78, down=True)
    for j in range(1, count):
        _blade(f, l+j*bay, .62, -1.83, .085, y, high, IVORY)
    # Reveals close both ends of a gallery where it meets a deeper pier.
    for a, b, c in ((l, 0., -1.83), (r, -1.83, 0.)):
        f.quad((a, b, y), (a, c, y), (a, c, high), (a, b, high), 0xada59a)


def _curtain(f, l, r, floor, top, levels):
    """A gridded glass box with visible dark returns and an oversailing sill."""
    centre = (l+r)/2
    width = r-l
    cols = max(5, round(width/1.85))
    span = width/cols
    front = 1.38
    y0, y1 = floor+.29, top-.16
    # Vary the transom heights; each floor has a knee, view and fanlight.
    breaks = (0., .225, .76, 1.)
    _slab(f, l-.14, r+.14, 0., front+.19, floor-.12, .41, 0xcac7bd)
    _slab(f, l-.14, r+.14, 0., front+.12, top-.16, .16, 0xcfcfc9)
    for level in range(levels):
        for section, (a, b) in enumerate(zip(breaks, breaks[1:])):
            y = y0 + (level+a)*(y1-y0)/levels
            up = y0 + (level+b)*(y1-y0)/levels
            # The continuous sky gradient is softer than the reflected
            # foliage at street height. The returns look away from the sky.
            shade = (0x526465, 0x718487, 0x899ea5, 0x9eafb7)[min(3, level)]
            for j in range(cols):
                k = (j*13+level*17)%11
                factor = (.68 if section == 0 else .96) + (k-5)*.014
                if j in (0, cols-1):
                    factor *= .84
                _pane(f, l+(j+.5)*span, front, y, span, up-y,
                      tint(shade, factor), .89)
            # End glass turns 90 degrees at each corner.
            for x, start, end in ((l, 0., front), (r, front, 0.)):
                col = tint(shade, .49 if section == 0 else .64)
                f.quad((x, start, y), (x, end, y), (x, end, up), (x, start, up),
                       col, 'window', (col, col, tint(col, 1.19), tint(col, 1.19)))
            thick = .078 if section == 0 else .056
            f.panel(centre, front+.042, y, width, thick, 0x9fa6a3, 'metal', 0xdfe0da)
            for x, start, end in ((l-.018, 0., front), (r+.018, front, 0.)):
                f.quad((x, start, y), (x, end, y), (x, end, y+thick),
                       (x, start, y+thick), FRAME, 'metal')
    for j in range(cols+1):
        _blade(f, l+j*span, .081 if j%3 == 0 else .062, front, front+.079,
               y0, y1, 0xc9ccc7)
    # A deep ledge and inset lights make the projection read from below.
    f.panel(centre, front+.201, floor-.061, width+.24, .044, 0x8d8f8c)
    for x in (l+.7, centre, r-.7):
        f.tiletop(x, .79, floor-.128, .62, .21, 0xf3e6cc, down=True)


def _lobby(f, l, r, floor):
    parts = max(4, round((r-l)/1.26))
    bay = (r-l)/parts
    _face(f, l, r, 0., -.12, floor, style.GRANITE, 0x96968c, 0xb6b6ad)
    for k in range(parts):
        x = l+(k+.5)*bay
        _pane(f, x, .025, 1.04, bay-.074, floor-1.44,
              (0x384e56, 0x415762, 0x455655, 0x43595b)[k%4])
        f.panel(x, .055, 1.48, bay-.078, .093, 0x779db3)
    f.panel((l+r)/2, .055, floor-.94, r-l, .083, 0x8c9597, 'metal')


def _lanjiang(f, width, height, n):
    """Lanjiang, NE side. Glazed end bays flank open galleries."""
    half = width*.5
    centre = width*.248
    floor = height/n
    edge = half-2.15
    pier = 2.58
    # A solid entrance level sits inside the old granite skirt. Above, the
    # walking galleries recess into the block instead of projecting into trees.
    # The glazed stair halls meet a more solid, shadowed lower corridor.
    bay = centre/4
    for k in range(8):
        a = -centre+k*bay
        b = a+bay
        _face(f, a, b, 0., -.12, floor, style.PLASTER, 0x998f83, 0xc2b6a4)
        if k in (0, 3, 4, 7):
            x = (a+b)/2.
            f.panel(x, .027, 1.36, 3.22, 1.95, DARK)
            for j in range(3):
                _pane(f, x+1.057*(j-1), .045, 1.412, .98, 1.86, 0x42535c)
            f.panel(x, .078, 2.71, 3.22, .061, FRAME)
        if k:
            _blade(f, a, .62, -.038, .086, -.12, floor, BONE)
    for j in range(1, n-1):
        _gallery(f, -centre, centre, 8, j*floor, (j+1)*floor)
    for s in (-1, 1):
        l, r = sorted((s*(centre+pier), s*edge))
        _lobby(f, l, r, floor)
        for k in range(1, 4):
            _blade(f, l+(r-l)*k*.25, .48, -.035, .088, -.12, floor, STONE)
        _curtain(f, l, r, floor, (n-1)*floor, n-2)
        # The front columns reach the eaves between the open wings.
        x = s*(centre+pier*.5)
        _blade(f, x, pier, -.012, .105, -.12, height, IVORY)
        for j in range(1, n):
            f.panel(x, .112, j*floor, pier, .024, 0xb7aea1)
        a, b = sorted((s*edge, s*half))
        _face(f, a, b, 0., -.12, height, style.PLASTER, 0xe4d9c7, 0xfff8e9)
        _gallery(f, l, r, 4, (n-1)*floor, height, under_roof=True, has_rail=False)
    _gallery(f, -centre, centre, 8, (n-1)*floor, height, under_roof=True)
    _slab(f, -half-.19, half+.19, -.11, 1.97, height-.21, .455, 0xd7d3ca)
    f.panel(0., 1.982, height+.143, width+.38, .061, 0x6c7479)
    return 8+2*4


def _yuejiang(f, width, height, n, short, portal):
    """Yuejiang. Tall punched openings below a continuous dark clerestory."""
    half, floor = width*.5, height/n
    edge = 7.62 if short else 2.41
    bays = max(5, round((width-2*edge)/(3.65 if short else 2.38)))
    bay = (width-2*edge)/bays
    step = width/round(width/5.)
    for j in range(n):
        y = j*floor
        for k in range(round(width/step)):
            x = k*step-half
            # Keep tile courses continuous across the blind return and corner.
            _face(f, x, x+step, 0., -.12 if j == 0 else y, y+floor,
                  style.PLASTER if short else style.TILE,
                  0xe5e2d9 if j == 0 else 0xf2f4f6, 0xfafafa)
        # Quarter-storey joints run across the entire return, stopping at
        # the reveals of each window, with vertical vents one bay in.
        if short:
            for level in range(4):
                f.panel(0., .008, y+level*floor*.25, width, .023, 0xc4c2bd)
            for s in (-1, 1):
                for line in range(1, 5):
                    f.panel(s*(half-edge*.2*line), .013, y, .022, floor, 0xc1c2be)
                x = s*(half-edge+.11)
                f.panel(x, .025, y, 1.06, floor, 0x83969d)
                _pane(f, x, .044, y+.068, .91, floor-.142, 0x59707a)
                f.panel(x, .071, y+.58*floor, 1.06, .135, 0xaeb9c1)
        if j == n-1:
            # A continuous dark fascia behind the top row of narrow lights.
            cap = edge+(.65 if short else 0.)
            start, stop = -half+cap, half-cap
            f.panel(0., .024, y+.18, stop-start, floor-.33, DARK)
            light = (stop-start)/(2*bays)
            for k in range(2*bays):
                x = start+(k+.5)*light
                _pane(f, x, .045, y+.31, light-.088, floor-.59, 0x405566)
                f.panel(x, .076, height-1., light-.04, .068, 0x7a8589)
            _slab(f, start, stop, .026, .165, y+.11, .162, STONE)
            continue
        if not short:
            f.panel(0., .01, y+.053, width, .043, 0xc0c1bd)
        for k in range(bays):
            x = -half+edge+(k+.5)*bay
            if portal and abs(x) < 4.44+bay*.5 and j < 2:
                continue
            w = bay*(.57 if not short else .61)
            h = floor*.657
            low = y+(.99 if j else 1.146)
            col = (0x596973, 0x71818b, 0x505b64, 0x5f7078, 0x687778)[(j*7+k*3)%5]
            # Folded white reveals at grazing angles, grey aluminium on
            # the window edge and a fanlight near the top of each light.
            f.panel(x, .021, low-.062, w+.166, h+.142, DARK)
            _pane(f, x, .035, low, w, h, col)
            f.panel(x, .069, low+h*.71, w, .066, FRAME, 'metal')
            for s in (-1, 1):
                a = x+s*w*.5
                b = a+s*.108
                p = (a, .043, low)
                q = (b, .091, low-.082)
                t = (b, .091, low+h+.086)
                u = (a, .043, low+h)
                rim = (p, q, t, u) if s > 0 else (q, p, u, t)
                f.quad(*rim, 0xbbbdbb)
            f.panel(x, .093, low-.08, w+.23, .078, 0xc0c5c5, upper=0xe6e5e2)
            f.panel(x, .083, low+h+.027, w+.23, .055, 0xc8cbc7)
    _slab(f, -half, half, .027, .24, height-.18, .18, 0x73777a)
    return bays


def _lanjiang_rooms(f, width, height, n, portal):
    """The remaining faces repeat the warmer stone and grouped classrooms."""
    count = round(width/4.45)
    step, floor = width/count, height/n
    for j in range(n):
        bottom, top = j*floor, (j+1)*floor
        for k in range(count):
            x = (k+.5)*step-width*.5
            _face(f, x-step*.5, x+step*.5, 0., bottom if j else -.12, top,
                  style.PLASTER, 0xece3d5 if j else 0xc3bcab, 0xfcf6e8)
            if (portal and abs(x) < 4.41+step*.5 and j < 2) or k in (0, count-1):
                continue
            w = step*.762
            y = bottom+1.087
            h = floor-1.51
            f.panel(x, .016, y-.056, w+.11, h+.12, 0x798183)
            for leaf in (-1, 0, 1):
                _pane(f, x+leaf*w/3, .042, y, w/3-.074, h,
                      (0x667980, 0x616d73, 0x819399, 0x505e65)[(k+j+leaf)%4])
            f.panel(x, .078, y+.67*h, w, .065, FRAME, 'metal')
            f.panel(x, .089, y-.104, w+.29, .108, BONE, upper=IVORY)
        if j:
            if portal and j == 1:
                for s in (-1, 1):
                    f.panel(s*(width*.25+2.23), .088, bottom, width*.5-4.46, .147, BONE)
            else:
                f.panel(0., .088, bottom, width, .147, BONE)
    return count


def elevation(pack, g, x, z, i, name, kind, height, n):
    """Return whether this module drew the wall surfaces below the roof."""
    if i not in (LANJIANG, YUEJIANG):
        return False
    from facade_skin import _STATS, porch

    corners = list(orient(g, sign=1.).exterior.coords)
    edges = list(zip(corners, corners[1:]))
    if len(edges) != 4 or g.interiors or n < 4:
        # These floor plans describe the two bundled OSM quadrilaterals only.
        return False
    portal = max(edges, key=lambda p: dist(*p)*(1.10 if p[1][0] < p[0][0] else 1.))
    mat, row, ink = style.style(i, name, kind)
    bays = 0
    for a, b in edges:
        width = dist(a, b)
        angle = pi-atan2(b[1]-a[1], b[0]-a[0])
        f = Face(pack, (a[0]+b[0])*.5, (a[1]+b[1])*.5, angle, (x, z))
        front = (a, b) == portal
        if front:
            porch(f, i, name, width, mat, row, ink)
        if i == YUEJIANG:
            bays += _yuejiang(f, width, height, n, width < 60., front)
        elif f.s > .8 and f.c < 0.:
            bays += _lanjiang(f, width, height, n)
        else:
            bays += _lanjiang_rooms(f, width, height, n, front)
    _STATS[i] = dict(name=name, kind=mat, row=row, level=n, bays=bays,
                     ac=0, porch=True, elevation='lanjiang' if i == LANJIANG else 'yuejiang')
    return True


def _street_plane(pack, group, seed):
    """Small, pruned plane with a sparse winter crown, biased away from glass."""
    from math import cos, sin, tau
    from random import Random

    rng = Random(seed)
    near = pack.prefab(group, 'bark')
    far = pack.prefab(group, 'bark', 1)
    bark = 0xacaba7
    stem = [(0., -.075, 0.), (.013, .34, .009), (-.045, 1.3, .013),
            (.017, 2.52, -.048), (.085, 3.66, -.074), (.037, 4.75, -.20)]
    radii = [.237, .165, .126, .102, .076, .044]
    for j, (a, b) in enumerate(zip(stem, stem[1:])):
        # Overlap adjacent tapered cylinders at each change of bearing.
        extra = radii[j]*.52/dist(a, b) if j else 0.
        root = tuple(x+extra*(x-y) for x, y in zip(a, b))
        near.rod(root, b, radii[j], bark, radii[j+1], 7, False)
    far.rod(stem[0], stem[-1], .142, bark, .035, 5, False)

    def turn(p, direction, spread, rise):
        x, h, z = p
        # Local X is parallel to the street. +Z looks into the building.
        depth = z+spread*sin(direction)
        if depth > .55:
            depth = .55+(depth-.55)*.34
        return x+spread*cos(direction), h+rise, depth

    def twig(start, angle, length, r, depth):
        # Three bent, tapering lengths with finer forks at two heights.
        end = start
        for j in range(3):
            a = angle+rng.uniform(-.35, .35)
            tip = turn(end, a, length*rng.uniform(.10, .23),
                       length*rng.uniform(.23, .43))
            near.rod(end, tip, r*(1.-.28*j), 0x827c70,
                     r*(.72-.28*j), 3 if depth == 0 else 4, False)
            if depth and j != 1:
                twist = rng.uniform(.45, 1.7)*(1. if j == 0 else -1.)
                twig(tip, angle+twist, length*rng.uniform(.43, .71), r*.52, depth-1)
            end = tip
        return end

    for j in range(7):
        base = stem[3+j//3]
        angle = j*tau/7.+rng.uniform(-.29, .29)
        fork = turn(base, angle, rng.uniform(.32, .69), rng.uniform(.62, 1.34))
        near.rod(base, fork, .059, bark, .039, 5, False)
        end = twig(fork, angle, rng.uniform(1.33, 2.28), .042, 2)
        twig(fork, angle+rng.uniform(.7, 1.7), rng.uniform(1.10, 1.85), .029, 1)
        far.rod(base, end, .055, 0x8e8577, .017, 3, False)


def place_winter_trees(m, data):
    """Keep the tree registry and transforms' origins, replace only local crowns.

    A 'plane' prefix and LOD 0/1 put both meshes in the runtime's NearTrees
    and FarTrees lists. BreakVisual matches the two origins to the unchanged
    collision centre from data['trees'] when a trunk falls or is repaired.
    """
    # Lanjiang's long NE wall runs from the northwest corner toward the
    # southeast. Use its surveyed frame to exclude the opposite evergreen row.
    outline = next(p for _, _, p, key, _ in data['buildings'] if key == LANJIANG)
    a = min(outline, key=lambda p: p[1])
    b = max(outline, key=lambda p: p[0])
    span = dist(a, b)
    dx, dz = (b[0]-a[0])/span, (b[1]-a[1])/span
    heading = atan2(dz, dx)
    centres = {(round(x, 2), round(z, 2)) for x, z, r in data['trees']}
    for variant, old in enumerate(('plane0', 'plane1')):
        group = 'planeLanjiang'+str(variant)
        entries = m.instances.get(old, [])
        keep = []
        winter = []
        for row in entries:
            u, v = row[0]-a[0], row[2]-a[1]
            along, out = dx*u+dz*v, dz*u-dx*v
            if not (-36. < along < 77. and 0. < out < 7.):
                keep.append(row)
                continue
            # Source instances keep millimetres and collision points keep cm.
            x, z = row[0], row[2]
            if (round(x, 2), round(z, 2)) not in centres:
                assert any(dist((x, z), p) < .011 for p in centres)
            replacement = row[:]
            replacement[3] = round(heading+.14*(row[3]/pi-1.), 4)
            winter.append(replacement)
        if winter:
            _street_plane(m, group, 219+variant)
            entries[:] = keep
            m.instances[group].extend(winter)
