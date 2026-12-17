"""Pillar-supported parking level of the administration building.

Coordinates below are in the building frame, +Y north through the front portal.
Outer roads were measured against the local campus export. Their centres have
intentionally not been moved. The deck continuously meets the roadside paving.
"""

from facades import *
from shapely.ops import unary_union

concrete = mat("ParkingConcrete", "979997")
terrazzo = mat("WalkStrip", "b8b6ae")
stripe = mat("MarkingWhite", "f7f5de")
amber = mat("MarkingAmber", "f6b934")
asphalt = mat("AisleEpoxy", "727d80")
bay = mat("ParkingEpoxy", "59756f")
tile_blue = mat("ZoneBlue", "18668a")
sign_blue = mat("ParkingBlue", "145990")
ink = mat("CornerProtector", "2a3132")
curb = mat("ConcreteSkirt", "6d7374")
lined = mat("DeckJoint", "6e7779")
green_led = mat("EmeraldArrow", "70eeb4", "glow")
beam = mat("CeilingConcrete", "cfcec5")
pipe = mat("SprinklerPipe", "b64b3a", "metal")
plenum = mat("GalvanisedDuct", "909a9e", "metal")
wall = mat("PillarFinish", "e1e3dc")
panel = mat("GaragePanel", "ebfaff", "glow")
grass = mat("CourtLawn", "637b4c")
hedge = mat("CourtBox", "386138")
moss = mat("CourtHighlights", "648e49")
pitch = 69.54 / 16
outer = 4 * pitch
ground = 0.072


def parking_floor(m):
    # The flared forecourt follows the local road angle. Each spur overlaps the
    # pavement by a few centimetres, stopping short of the painted traffic lanes.
    def rect(x, y, w, d):
        return Polygon(
            [
                (x - w / 2, y - d / 2),
                (x + w / 2, y - d / 2),
                (x + w / 2, y + d / 2),
                (x - w / 2, y + d / 2),
            ]
        )

    pieces = [
        rect(0, 0.70, 71.62, 45.0),
        Polygon([(-35.81, -21.71), (-35.46, -29.03), (-5.0, -32.43), (35.74, -32.43), (35.81, -21.71)]),
    ]
    for x, south, north in [(-outer, -31.65, 25.62), (0, -33.26, 24.66), (outer, -33.91, 24.38)]:
        w = 7.91 if x == 0 else 6.86
        pieces.extend(
            [rect(x, (south - 25) * 0.5, w, -25 - south), rect(x, (north + 20) * 0.5, w, north - 20)]
        )
    for y, x0, x1, w in [
        (0, -40.78, 39.31, 8.63),
        (-17.68, -38.96, 37.92, 6.49),
        (17.68, -42.28, 43.62, 6.53),
    ]:
        pieces.append(rect((x0 + x1) * 0.5, y, x1 - x0, w))
    deck = unary_union(pieces).simplify(0.02)
    ring = list(deck.exterior.coords)[:-1]
    m.prism(concrete, ring, 0.026, ground - 0.026)
    m.extras.setdefault("steps", []).append([[m.uv(*pt) for pt in ring], ground])

    # Expansion joints and trench grates on either side of the open court.
    for i in range(-8, 9):
        m.floor(lined, i * pitch, -0.91, 0.078, 0.026, 44.62)
    for y in span(9, 5.15):
        m.floor(lined, 0, y, 0.0787, 71.14, 0.024)
    for side in (-1, 1):
        for x in (-outer, 0, outer):
            g = m.place(x, side * 21.8)
            g.floor(curb, 0, 0, 0.086, 6.61, 0.236)
            for u in span(44, 0.15):
                g.floor(ink, u, 0, 0.089, 0.061, 0.184)
    for sign in (-1, 1):
        g = m.place(sign * 22, 0, 0, pi / 2)
        g.floor(curb, 0, 0, 0.086, 7.96, 0.18)
        for x in span(42, 0.184):
            g.floor(ink, x, 0, 0.089, 0.067, 0.129)
    # Continuous pedestrian margins lead to both rounded stair enclosures.
    for side in (-1, 1):
        for y in (-6.79, 6.79):
            g = m.place(side * 3.31, y)
            g.floor(terrazzo, 0, 0, 0.081, 0.94, 13.58)
            for j in span(14, 0.95):
                g.floor(lined, 0, j, 0.084, 0.94, 0.019)
        g = m.place(side * 8.72, 5.41)
        g.floor(terrazzo, 0, 0, 0.082, 10.04, 1.35)
        for u in span(11, 0.91):
            g.floor(lined, u, 0, 0.084, 0.019, 1.35)
    for sign in (-1, 1):
        g = m.place(0, sign * 17.68)
        g.floor(asphalt, 0, 0, 0.080, 71.43, 5.29)
        for x in span(18, 3.82):
            g.floor(amber, x, 0, 0.09, 1.54, 0.089)
    # Flat central crossing. No stairs or curbs in the vehicle envelope.
    m.floor(asphalt, 0, 0, 0.081, 5.88, 43.39)
    m.floor(asphalt, 0, 0, 0.082, 71.5, 6.25)
    for y in (-23.64, 23.64):
        for x in span(10, 0.644):
            m.floor(stripe, x, y, 0.095, 0.312, 1.59)
    for s in (-1, 1):
        for y in (-11.0, 11.0):
            m.floor(stripe, 2.88 * s, y, 0.091, 0.081, 14.47)
        for x in (-20.18, 20.18):
            m.floor(stripe, x, s * 3.08, 0.092, 29.24, 0.084)
        for x in span(7, 4.13, 19.55 * s):
            m.floor(amber, x, 0, 0.092, 2.01, 0.091)
        for y in (5.8, 10.27, 14.74, 20.54, 26.71):
            m.floor(amber, 0, s * y, 0.093, 0.097, 2.03)
        # Keep the inner corners of the turning box clear.
        for a in (-1, 1):
            q = m.place(3.19 * s, 3.17 * a)
            q.floor(amber, 0.56 * s, 0, 0.093, 1.17, 0.079)
            q.floor(amber, 0, 0.56 * a, 0.093, 0.079, 1.17)


def arrow(q, length=1.0, paint=stripe):
    # Road arrows point along the local positive Y direction.
    p = [
        (-0.117, -1.50),
        (0.117, -1.50),
        (0.117, 0.27),
        (0.59, 0.09),
        (0.59, 0.395),
        (0, 1.34),
        (-0.59, 0.395),
        (-0.59, 0.09),
        (-0.117, 0.27),
    ]
    q.prism(paint, [(x * length, y * length) for x, y in p], 0.093, 0.005, sides=False)


def park_sign(q, z=2.42, w=0.534):
    # Sign faces toward local -Y.
    q.box(frame, 0, 0.012, z - w * 0.53, w * 1.055, 0.074, w * 1.06, bottom=True)
    q.panel(stripe, 0, -0.030, z - w * 0.50, w, w)
    q.panel(sign_blue, 0, -0.035, z - w * 0.456, w * 0.914, w * 0.911)
    q.text(luminous, "P", 0, -0.043, z, w * 0.52, w * 0.672, fname="msyhbd.ttc", tol=0.012)


def post(g, facedir, gate=False):
    w = 0.77 if gate else 0.63
    g.building_blocker(0, 0, w + 0.086, w + 0.086)
    g.box(wall, 0, 0, 0.035, w, w, 4.092)
    g.box(curb, 0, 0, 0.062, w + 0.092, w + 0.092, 0.142)
    g.box(ink, 0, 0, 0.19, w + 0.042, w + 0.042, 0.694)
    g.box(amber, 0, 0, 0.886, w + 0.047, w + 0.047, 0.081)
    g.box(tile_blue, 0, 0, 1.786, w + 0.032, w + 0.032, 0.80)
    g.box(silver, 0, 0, 1.727, w + 0.04, w + 0.04, 0.062)
    g.box(light, 0, 0, 3.606, w + 0.241, w + 0.241, 0.318, bottom=True)
    for i in range(4):
        s = g.place(angle=i * pi / 2).place(0, -w / 2 - 0.027)
        for z in (0.234, 0.557):
            u = w * 0.52
            s.face(amber, (-u, 0, z), (u, 0, z + 0.139), (u, 0, z + 0.276), (-u, 0, z + 0.137))
        if gate and i % 2 == 0:
            s.box(panel, 0, -0.032, 2.82, 0.235, 0.084, 0.541, bottom=True)
        if gate and i % 2 == 1:
            s.box(rail, 0, -0.046, 0.093, 0.067, 0.072, 1.388)
    for view in (facedir, facedir + pi):
        a = g.place(angle=view).place(0, -w / 2 - 0.052)
        if gate:
            park_sign(a, 2.187, 0.61)
        else:
            a.text(stripe, "1F", 0, -0.021, 2.177, 0.205, 0.305, 0.215, fname="msyhbd.ttc", tol=0.008)
    for view in (facedir - pi / 2, facedir + pi / 2):
        a = g.place(angle=view).place(0, -w / 2 - 0.033)
        for t in (-0.114, 0.114):
            a.panel(luminous, t, 0.0, 2.14, 0.136, 0.069)


def ceiling(m):
    m.extras.update(collisionHeight=26.54, overheads=[])
    oh = m.extras["overheads"]
    for s in (-1, 1):
        # Four wings, not one big box: daylight and the open sky remain over the court.
        oh.append([m.rect_world(0, s * 15.43, 72.01, 12.57), 26.54, 3.70])
        oh.append([m.rect_world(s * 29.67, 0, 12.66, 18.35), 26.54, 3.70])
        for y in (10.366, 20.678):
            m.box(beam, 0, s * y, 3.70, 71.7, 0.57, 0.48, bottom=True)
        for x in (24.87, 34.77):
            m.box(beam, s * x, 0, 3.71, 0.51, 20.22, 0.45, bottom=True)
        for y in (-4.89, 4.89):
            m.box(beam, 29.92 * s, y, 3.70, 10.91, 0.43, 0.467, bottom=True)
        m.box(beam, s * 35.47, 0, 3.72, 0.34, 42.31, 0.57, bottom=True)
        m.box(beam, 0, s * 20.98, 3.72, 71.34, 0.46, 0.56, bottom=True)
        m.box(slate, 0, s * 21.248, 3.735, 71.17, 0.123, 0.101, bottom=True)
        for side in (-1, 1):
            for j in (1, 3, 5, 7, 8):
                x = pitch * j * side
                m.box(beam, x, s * 15.52, 3.725, 0.51, 10.37, 0.44, bottom=True)
                post(m.place(x, s * (21.187 if j == 1 else 20.663)), pi if s > 0 else 0, j == 1)
                if not (j == 3 and s > 0):
                    post(m.place(x, s * 10.36), pi if s < 0 else 0)
            for x in (24.87, 34.77):
                post(m.place(x * s, 4.89 * side), s * pi / 2, x > 30)
        # Recessed perimeter lamps and hanging fluorescent battens between beams.
        for y in (14.14, 18.38):
            for x in span(15, pitch):
                if abs(x) > 1.0 and (abs(x) / pitch) % 2 > 0.5 and (abs(x) / pitch) % 2 < 1.5:
                    continue
                strip(m.place(x, y * s))
        for y in (-7.68, -2.01, 2.01, 7.68):
            strip(m.place(29.89 * s, y, 0, pi / 2))
        # Ceiling services stay above the declared driving clearance.
        m.box(plenum, 0, s * 19.73, 3.873, 68.82, 0.67, 0.225, bottom=True)
        for x in span(24, 2.85):
            m.box(silver, x, s * 19.73, 3.845, 0.047, 0.719, 0.256, bottom=True)
        for y, d in ((12.18, 0.053), (12.43, 0.035), (16.61, 0.042)):
            m.tube(pipe, (-34.85, y * s, 3.86), (34.82, y * s, 3.86), d, 7)
        for x in span(16, pitch):
            m.cyl(pipe, x, s * 16.61, 3.739, 0.029, 0.16, n=5)
            m.cyl(rail, x, s * 16.61, 3.723, 0.065, 0.04, n=6)
        m.tube(pipe, (32.68 * s, -16.66, 3.861), (32.68 * s, 16.66, 3.861), 0.062, 7)
        for a in [-1, 1]:
            g = m.place(s * 32.68, a * 19.72, 0)
            for dx in (-0.118, 0.118):
                g.cyl(rail, dx, 0, 3.846, 0.013, 0.295, 4)
        # Slim parking and direction signs at the ends face the drive.
        guide(m.place(35.79 * s, 0, 0, s * pi / 2))
        guide(m.place(0, s * 10.1, 0, pi if s < 0 else 0))


def strip(g):
    g.box(plenum, 0, 0, 3.984, 2.16, 0.317, 0.104, bottom=True)
    for x in (-0.84, 0.84):
        g.cyl(rail, x, 0, 4.069, 0.024, 0.096, 4)
    for y in (-0.075, 0.075):
        g.box(panel, 0, y, 3.945, 2.022, 0.083, 0.051, bottom=True)


def guide(q):
    q.box(ink, 0, 0, 3.709, 3.62, 0.113, 0.53, bottom=True)
    q.panel(sign_blue, -1.29, -0.061, 3.746, 0.841, 0.455)
    q.text(luminous, "P", -1.29, -0.082, 3.968, 0.262, 0.336, fname="msyhbd.ttc")
    q.text(panel, "1F", -0.314, -0.082, 3.971, 0.217, 0.288, 0.234, fname="msyhbd.ttc")
    for s in (-0.028, 0.692):
        q.panel(green_led, 0.83 + s, -0.075, 3.865, 0.063, 0.199)
        q.tri2(green_led, [(0.675 + s, 4.02), (0.99 + s, 4.02), (0.83 + s, 4.149)], -0.08)


def bays(q, count=3, width=2.603, exterior=False):
    # Near edge opens at local -Y, wheel stops sit at the far end of each stall.
    depth = 4.82 if not exterior else 4.98
    q.floor(bay if not exterior else putty, 0, 0, 0.084, count * width, depth)
    for x in span(count + 1, width):
        q.floor(stripe, x, 0, 0.090, 0.096, depth + 0.06)
        q.floor(stripe, x, -depth / 2, 0.091, 0.528, 0.122)
    q.floor(stripe, 0, depth / 2, 0.092, count * width, 0.092)
    for x in span(count, width):
        for side in (-1, 1):
            t = q.place(x + side * 0.52, depth / 2 - 0.648)
            t.box(ink, 0, 0, 0.084, 0.755, 0.162, 0.114)
            for u in (-0.157, 0.157):
                t.box(amber, u, 0, 0.087, 0.149, 0.177, 0.121)
        q.floor(stripe, x, -depth / 2 + 0.22, 0.092, 0.467, 0.053)
        for a in (-1, 1):
            q.floor(stripe, x + a * 0.245, -depth / 2 + 0.344, 0.092, 0.048, 0.258)


def landscape(g):
    # Shallow courts remain on the corners, beyond both unobstructed through-lanes.
    rng = random.Random(746)
    for s in (-1, 1):
        for x, y, w, d in [
            (9.2, -6.87, 7.83, 3.42),
            (22.16, -6.96, 3.42, 3.29),
            (22.16, 6.96, 3.42, 3.29),
        ]:
            b = g.place(s * x, y)
            b.box(warm, 0, 0, 0.055, w, d, 0.169)
            b.box(grass, 0, 0, 0.224, w - 0.31, d - 0.29, 0.042)
            b.rect_blocker(0, 0, w, d)
            for u in span(int(w / 0.85), 0.809):
                for v in (-0.68, 0.62):
                    b.ball(
                        hedge if rng.random() < 0.6 else moss,
                        (u, v, 0.536),
                        0.595,
                        0.697,
                        rng.uniform(0.328, 0.431),
                        n=7,
                        h=5,
                    )
        for y in (-8.14, 8.14):
            q = g.place(s * 14.07, y)
            q.cyl(frame, 0, 0, 0.07, 0.119, 0.69, 8)
            q.cyl(panel, 0, 0, 0.76, 0.124, 0.115, 8)
            q.cyl(rail, 0, 0, 0.875, 0.134, 0.045, 8)
            q.rect_blocker(0, 0, 0.256, 0.256)


def garage(m):
    parking_floor(m)
    ceiling(m)
    landscape(m)
    for sign in (-1, 1):
        bays(m.place(2 * pitch * sign, -12.52, 0, pi))
        bays(m.place(6 * pitch * sign, -12.52, 0, pi))
        bays(m.place(6 * pitch * sign, 12.52))
        bays(m.place(6 * pitch * sign, -23.98))
        for y in (-27.48, -11.1, 11.1):
            arrow(m.place(1.46 * sign, y, 0, pi if sign < 0 else 0))
        for x in (-30.04, -12.01, 12.01, 30.04):
            arrow(m.place(x, -1.55 * sign, 0, -sign * pi / 2), 0.887)
        for y in (-17.64, 17.64):
            for x in (-8.2, 8.2):
                arrow(m.place(x, -1.14 * sign + y, 0, -sign * pi / 2), 0.792)
        for y in (-7.21, 7.21):
            arrow(m.place(outer * sign, y, 0, pi if sign < 0 else 0), 0.942)
    bays(m.place(2 * pitch, -23.98))
