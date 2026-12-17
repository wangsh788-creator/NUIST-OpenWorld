"""West stand at the Zhongyuan track, from the owner's stand detail, the
track-level panorama (album 03) and plans seen from above (02, 45).

All dimensions are estimates to fit the strip between lane 8 and the road.
d is depth from the track-facing edge, v is distance south along the stand.
The upper passages use decks: the same map location is walkable at grade.
"""
from math import cos, sin, pi, hypot, ceil
from itertools import pairwise
from shapely.geometry import Polygon, Point, LineString
import shapely as sh

from campus import D, m, rectangle, pair, block, circle, sign

FRONT = -47.94
BACK = 8.66
END = 69.84
PODIUM = 9.62
SIDE = 11.89
PORTAL = 39.25
OPEN = 2.27
LOW, MID, HIGH = 1.245, 2.765, 4.285
CONCOURSE, RISE, ROWS, TREAD = 2.64, .382, 11, .435
TOP = LOW + ROWS*RISE
WHITE, CAP, STONE = 0xedece6, 0xf5f1e8, 0xbfc1c2
DARK, ALLOY, SHINE = 0x445053, 0x939e9e, 0xd5dcda


class Stand:
    def __init__(self, xy, yaw):
        self.xy, self.yaw = xy, yaw
        x, z = xy(FRONT, 0.)
        self.solid, self.metal, self.cement, self.window, self.glow = (
            m.at(x, z, kind) for kind in ('solid', 'metal', 'cement', 'window', 'glow'))

    def p(self, d, v, y):
        return pair(self.xy(FRONT-d, v), y)

    def rect(self, a, b, l, r):
        return rectangle(*self.xy(FRONT-(a+b)/2, (l+r)/2), abs(b-a), abs(r-l), self.yaw)

    def box(self, d, v, y, depth, length, height, colour, mat=None):
        (mat or self.solid).cube(*self.p(d, v, y), depth, height, length,
                                 colour, self.yaw, True)

    def line(self, a, b, width, colour=ALLOY, n=5):
        self.metal.rod(self.p(*a), self.p(*b), width, colour, sides=n, cap=False)

    def wall(self, a, b, l, r, top, base=.14, original=False):
        shape = self.rect(a, b, l, r)
        pts = [[round(x, 3), round(z, 3)] for x, z in list(shape.exterior.coords)[:-1]]
        if original:
            block(pts, top, base)
        else:
            D.setdefault('siteSolids', []).append([pts, round(top, 4), round(base, 4)])

    def slab(self, a, b, l, r, h, colour, bottom=.015):
        """A visible riser plus its walking surface. Millimetre overlap
        prevents slipping through a shared edge after float conversion."""
        self.box((a+b)*.5, (l+r)*.5, (h+bottom)*.5, abs(b-a), abs(r-l), h-bottom, colour)
        pts = list(self.rect(a, b, l, r).buffer(.0025, join_style='mitre').exterior.coords)
        D.setdefault('steps', []).append([[[round(x, 3), round(z, 3)] for x, z in pts[:-1]],
                                          round(h+.008, 4)])

    def slope_barrier(self, a, b, v, h, k):
        # Cap the collision profile to the visible rail, not to a full-height
        # invisible wall at the low end of the flight.
        n = max(1, ceil(abs(k-h)/.56))
        for i in range(n):
            self.wall(a+(b-a)*i/n, a+(b-a)*(i+1)/n, v-.076, v+.076,
                      h+(k-h)*(i+1)/n+1.072)

    def rail(self, start, finish, pattern=False):
        """Sloped and horizontal stainless balustrades share post spacing.
        Uprights meet the top pipe even on the stair flights."""
        x, v, h = start
        dx, dv, dh = (b-a for a, b in zip(start, finish))
        length = hypot(dx, dv)
        def at(t, offset):
            return x+dx*t, v+dv*t, h+dh*t+offset

        spans = max(1, ceil(length/2.13))
        for y, radius, col in ((.157, .019, ALLOY), (.865, .018, ALLOY), (1.04, .039, SHINE)):
            self.line(at(0, y), at(1, y), radius, col, 7 if y > 1 else 4)
        for i in range(spans+1):
            t = i/spans
            self.line(at(t, -.30 if dh and 0<i<spans else -.043), at(t, 1.047), .033, ALLOY, 6)
            self.line(at(t, -.016), at(t, .104), .054, DARK, 6)
            if i == spans:
                break
            count = max(3, round(length/spans/(.125 if pattern else .158)))
            for j in range(1, count):
                f = (i+j/count)/spans
                self.line(at(f, .157), at(f, .865), .012, 0x87918f, 4)
            if pattern and i:
                delta = .068/length
                for k in (-1, 1):
                    self.line(at(t-k*delta, .17), at(t+k*delta, .86), .016, DARK, 4)

    def front(self, s, a, b):
        """Toe wall and flat apron under the outer seats."""
        self.slab(0, 1.425, s*a, s*b, LOW, WHITE)
        v = s*(a+b)/2
        self.box(.023, v, LOW-.038, .106, b-a, .072, CAP)
        self.box(.012, v, .112, .052, b-a, .159, 0xb7b1a7)
        for j in range(1, ceil((b-a)/4.)):
            self.box(-.002, s*(a+4*j), .665, .009, .018, .935, 0xc2bfb7)
        self.rail((.06, s*a, LOW), (.06, s*b, LOW))
        self.wall(-.035, .125, s*a, s*b, LOW+1.075)

    def access(self, s, foot, direction):
        """Seven steps parallel to the track up to the first concourse."""
        dv = direction*.27
        end = foot+6*dv
        for i in range(6):
            a = foot+i*dv
            h = .055+(i+1)*.17
            self.slab(0, 1.425, s*a, s*(a+dv), h, 0xbbaca0 if i%2 else 0xb4aaa0)
            self.box(.708, s*(a+dv*.10), h+.003, 1.335, .030, .008, 0xe8e5d9)
        self.rail((.06, s*foot, .225), (.06, s*end, LOW))
        self.wall(-.017, .129, s*foot, s*end, LOW+1.075)
        self.box(1.436, s*(foot+end)/2, LOW/2, .099, abs(foot-end), LOW, WHITE)
        self.rail((1.465, s*foot, LOW), (1.465, s*end, LOW))
        self.wall(1.395, 1.522, s*foot, s*end, LOW+1.07)

    def wing(self, s, start, end, aisles):
        # A continuous upper aisle connects the two banks above each opening.
        left, right = s*start, s*end
        self.slab(1.425, CONCOURSE, left, right, LOW, 0xd9d6ce)
        self.wall(1.432, 1.53, left, right, LOW-.045)
        d = CONCOURSE
        for i in range(ROWS):
            h = LOW+(i+1)*RISE
            finish = d+TREAD if i < ROWS-1 else BACK
            self.slab(d, finish, left, right, h, STONE if i%2 else 0xbcbfc0)
            self.box(d+.008, (left+right)/2, h-.021, .036, end-start, .041, 0xdcdad3)
            self.box(d+.004, (left+right)/2, h-.069, .018, end-start, .025, 0xaaaaa6)
            self.cement.floor(self.rect(d+.027, finish, left, right), h+.003, 0xe0e0db, 4.55)
            # Half treads on the gangways keep the actual rise below 20 cm.
            for v in aisles:
                self.slab(d-TREAD*.5, d, s*v-.83, s*v+.83, h-.5*RISE, 0xb2b2ad, h-RISE)
                self.box(d-TREAD*.5+.035, s*v, h-.5*RISE+.003, .035, 1.6, .007, 0xece9dc)
            d = finish
        self.rail((BACK-.07, left, TOP), (BACK-.07, right, TOP))
        # Formwork joints and projecting coping on the road side.
        self.box(BACK+.003, (left+right)/2, TOP-.06, .105, end-start, .12, CAP)
        self.box(BACK+.009, (left+right)/2, .38, .055, end-start, .62, 0xaeaca4)
        for j in range(1, ceil((end-start)/3.4)):
            self.box(BACK, s*(start+3.4*j), TOP/2, .026, .025, TOP-.14, 0xaaa9a6)

    def passage(self, s):
        """A through passage at grade AND a separately traversable upper
        gallery. The slab is an overhead obstacle, never a ground step."""
        l, r = s*(PORTAL-OPEN), s*(PORTAL+OPEN)
        f = 4.865
        self.box((BACK+f)/2, s*PORTAL, (3.09+TOP)/2, BACK-f, OPEN*2, TOP-3.09, WHITE)
        self.wall(f, BACK, l, r, TOP, 3.09)
        d = (f+BACK)/2
        a, b = (self.xy(FRONT-d, v) for v in (l, r))
        D.setdefault('siteFloors', []).append([round(x, 4) for x in
                                               (*a, TOP+.008, *b, TOP+.008, BACK-f)])
        self.rail((BACK-.07, l, TOP), (BACK-.07, r, TOP))
        self.wall(BACK-.137, BACK, l, r, TOP+1.07, TOP-.015)
        self.rail((f+.058, l, TOP), (f+.058, r, TOP))
        self.wall(f-.028, f+.133, l, r, TOP+1.07, TOP-.015)
        self.box(f, s*PORTAL, TOP-.036, .11, OPEN*2, .09, CAP)
        for v in (l, r):
            # Extend from the landing wall to the upper crossover. Leave a
            # full-width gap at the top, so both runways remain accessible.
            self.slope_barrier(1.40, CONCOURSE-.12, v, LOW, LOW)
            self.slope_barrier(CONCOURSE-.12, f+.06, v, LOW, TOP)
            self.slope_barrier(f+.06, 6.96, v, TOP, TOP)
            self.wall(6.96, BACK, v-.076, v+.076, TOP-.04)
            self.rail((1.441, v, LOW), (CONCOURSE-.12, v, LOW))
            self.rail((CONCOURSE-.12, v, LOW), (f+.06, v, TOP))
            self.rail((f+.06, v, TOP), (6.92, v, TOP))
            self.box((BACK+1.41)/2, v, .36, BACK-1.41, .223, .61, 0x8f938e)
            self.box((BACK+f)/2, v, 1.553, BACK-f, .155, 3.106, 0xdfded3)
            # White reveals rise to meet the high front parapet.
            strips = [(CONCOURSE-.12, LOW), (f+.06, TOP), (6.935, TOP)]
            for (a0,h0),(b0,h1) in pairwise(strips):
                for side in (-1,1):
                    q = [self.p(a0, v+side*.075, .12), self.p(a0, v+side*.075, h0),
                         self.p(b0, v+side*.075, h1), self.p(b0, v+side*.075, .12)]
                    self.solid.quad(*(q if side>0 else reversed(q)), WHITE)
                self.line((a0,v,h0), (b0,v,h1), .087, SHINE, 5)
        for d in (f+.78, BACK-.73):
            self.box(d, s*PORTAL, 3.043, .241, 2.67, .091, DARK)
            self.box(d, s*PORTAL, 2.992, .159, 2.5, .022, 0xfff5cf, self.glow)
        self.box((BACK+f)/2, s*PORTAL, .057, BACK-f+.04, OPEN*2, .03, 0xaaa9a4)


    def side_entrance(self, s):
        """One straight pair of flights with a middle landing beside the dais."""
        l, r = s*PODIUM, s*SIDE
        self.slab(0., 1.40, l, r, LOW, WHITE)
        self.rail((.058, l, LOW), (.058, r, LOW), True)
        self.wall(0., .125, l, r, LOW+1.07)
        for start, base, finish in ((1.40, LOW, 4.24), (4.24, MID, 7.05)):
            for i in range(8):
                a = start+i*.22
                b = a+.22 if i<7 else finish
                h = base+(i+1)*.190
                self.slab(a, b, l, r, h, 0xbab1a7 if i%2==0 else 0xb4ada5)
                self.box(a+.026, (l+r)/2, h+.003, .024, SIDE-PODIUM-.105, .009, 0xece4d7)
            for edge in (l, r):
                # Both ends of each flight turn onto the central terrace.
                self.rail((start, edge, base+.166), (start+1.54, edge, base+1.532), True)
                self.slope_barrier(start-.042, start+1.59, edge, base+.166, base+1.532)
                if edge == r and base == MID:
                    self.line((start,edge,base+1.02), (start,edge,base+1.23), .039, SHINE)
                self.box(start-.018, edge, base+.086, .088, .097, .185, DARK, self.metal)
        self.rail((2.94, r, MID), (4.24, r, MID), True)
        self.rail((5.78, r, HIGH), (7.05, r, HIGH), True)
        self.wall(2.94, 4.24, r-.064, r+.064, MID+1.085)
        self.wall(5.78, 7.05, r-.064, r+.064, HIGH+1.085)
        self.wall(7.05, BACK, r-.064, r+.064, TOP+1.12)
        # Retaining cheek and its brushed coping next to the first flight.
        self.box(2.311, r, .665, 1.84, .144, 1.315, WHITE)
        self.rail((7.05, r, TOP), (BACK-.07, r, TOP))

    def podium(self):
        for d, b, h, col in ((0., 2.47, LOW, 0xece9e1),
                             (2.47, 4.86, MID, 0xe9e7de), (4.86, 7.05, HIGH, WHITE)):
            self.slab(d, b, -PODIUM, PODIUM, h, col)
            self.box(d+.012, 0, h-.041, .104, 2*PODIUM, .074, CAP)
            self.box(d+.006, 0, h-.113, .035, 2*PODIUM, .019, 0xbcb9ae)
            self.wall(d, d+.119, -PODIUM, PODIUM, h-.057)
            self.cement.floor(self.rect(d+.065, b-.003, -PODIUM, PODIUM), h+.004, 0xe4e1d9, 3.57)
            for j in range(-4, 5):
                self.box(d, j*2.26, h-.607, .013, .013, .94, 0xd9d6cd)
        self.box(.004, 0, .168, .052, PODIUM*2, .162, 0xcac7bf)
        for d, h in ((2.47, MID), (4.86, HIGH)):
            self.rail((d+.063, -PODIUM, h), (d+.063, PODIUM, h), True)
            self.wall(d, d+.13, -PODIUM, PODIUM, h+1.081, h-.1)
        # Small ventilation grilles in the whitewashed retaining walls.
        for s in (-1,1):
            for d, v, h in ((0., 8.44, .595), (0., .87, .595), (2.47, 8.29, LOW+.675)):
                self.box(d-.031, s*v, h, .077, 1.08, .529, CAP)
                self.box(d-.071, s*v, h, .031, .953, .412, 0x576263)
                for k in range(6):
                    self.box(d-.096, s*v, h+(k-2.5)*.065, .024, .928, .034, 0xa4a9a6, self.metal)
            self.side_entrance(s)

    def booth(self):
        # The flat-roofed room is closed. Its two recessed doors and long
        # ribbon window are separate from the outer vertical security grille.
        a, b = 7.05, BACK
        mid = (a+b)/2
        width = SIDE*2
        self.box(mid, 0, (HIGH+7.81)/2, b-a, width, 7.81-HIGH, WHITE)
        self.box(mid, 0, HIGH/2, b-a, width, HIGH, 0xd0d1c8)
        self.box(mid, 0, 7.849, b-a+.75, width+.58, .145, 0xc5c4bb)
        self.box(mid, 0, 7.961, b-a+.81, width+.62, .085, CAP)
        self.box(mid, 0, 8.05, b-a+.34, width+.25, .084, 0x959b98)
        self.box(mid, 0, 8.115, b-a+.38, width+.29, .067, 0xe7e6df)
        # Frames and sills. Dark reveal behind the bars prevents light leaks.
        for side in (-1,1):
            back = side==1
            face = b if back else a
            level, tall = (6.91, .91) if back else (6.135, 1.954)
            self.box(face, 0, level, .081, 11.83, tall+.175, 0x9b9c93)
            cols = 12
            for k in range(cols):
                v = (k-(cols-1)/2)*.971
                shade = (0x41575f, 0x36474f, 0x293d44, 0x404e56)[k%4]
                self.box(face+side*.043, v, level, .034, .948, tall, shade, self.window)
                self.box(face+side*.067, v+.473, level, .065, .044, tall+.025, ALLOY, self.metal)
            for dy in (-tall*.5, tall*.5, tall*.15):
                self.box(face+side*.077, 0, level+dy, .07, 11.71, .061, ALLOY, self.metal)
            self.box(face+side*.069, 0, level-tall/2-.082, .188, 11.95, .098, CAP)
            self.box(face+side*.092, 0, level+tall/2+.037, .193, 11.94, .058, DARK)
        for k in range(92):
            v = (k-45.5)*.128
            self.line((a-.141, v, 5.14), (a-.141, v, 7.142), .012, SHINE, 4)
        for y in (5.43, 6.42, 7.023):
            self.line((a-.137, -5.9, y), (a-.137, 5.9, y), .016, ALLOY, 4)
        for s in (-1,1):
            v = s*6.972
            self.box(a-.008, v, HIGH+1.425, .083, 1.884, 2.85, 0x676e6a)
            self.box(a-.056, v, HIGH+1.403, .052, 1.712, 2.786, 0x223036)
            self.box(a-.075, v, HIGH+2.304, .114, 1.863, .065, ALLOY, self.metal)
            self.box(a-.117, v, HIGH+.037, .249, 1.923, .075, 0xa29d94)
            self.box(a-.092, v, HIGH+1.155, .085, .047, 2.263, 0x8a8e88)
            for k in range(13):
                x = v+(k-6)*.133
                self.line((a-.133,x, HIGH+.083), (a-.133,x,7.096), .014, ALLOY, 4)
                if k==12:
                    continue
                for j in (0, 1):
                    self.line((a-.144,x,6.62+j*.461), (a-.144,x+.133,7.081-j*.461), .01, ALLOY, 4)
            for k in (-1,1):
                self.line((a-.177,v+k*.11,HIGH+.940), (a-.177,v+k*.11,HIGH+1.26), .016, SHINE)
            for y in (5.164, 6.288, 7.418):
                self.box(a-.003, s*9.923, y, .015, 3.891, .018, 0xd4d2c9)
        # The road gets the existing POI sign. The field has the round crest.
        self.box(b+.04, 0, 3.815, .193, 10.185, 1.303, 0x1a3b52)
        self.box(b+.056, 0, 4.512, .246, 10.314, .082, SHINE)
        sign('中苑主田径场', *self.p(b+.157, 0, 3.815), 10.11, 1.203,
             self.yaw+pi/2, 'campus', 'ZHONGYUAN  /  ATHLETICS')

    def build(self):
        # Keep four legacy barrier IDs and seven pole IDs in place, so later
        # transit, tree and facade indices in old damage records stay valid.
        gap = PORTAL-OPEN
        self.wall(BACK-.117, BACK, -gap, gap, TOP+1.062, original=True)
        for s in (-1, 1):
            self.wall(6.98, BACK, s*END-.07, s*END+.07, TOP+1.063, original=True)
        self.wall(7.015, BACK+.022, -SIDE, SIDE, 8.15, original=True)
        # Keep rainwater pipes off the rear sign, high windows and doors.
        for v in (-61.12, -28.47, -16.28, -9.23, 9.23, 28.47, 61.12):
            h = 7.79 if abs(v)<SIDE else TOP
            d = BACK+.091
            self.line((d, v, .075), (d, v, h), .071, ALLOY, 7)
            self.line((d, v, h-.038), (BACK-.05, v, h-.038), .071, ALLOY, 7)
            for y in (.55, 2.15, h-.26):
                self.line((d, v, y), (d, v, y+.08), .084, DARK, 7)
            circle(*self.xy(FRONT-d, v), .076, h)
        # Link the covered passages to the road without painting across it.
        outside = self.rect(BACK-.02, BACK+.67, -END, END)
        for s in (-1,1):
            apron = self.rect(BACK-.02, BACK+2.5, s*(PORTAL-OPEN), s*(PORTAL+OPEN))
            outside = outside.union(apron)
        for w, _, kind, pts, _ in D['roads']:
            if kind not in ('footway','path','cycleway','steps'):
                road = LineString(pts)
                if road.distance(outside)<w/2+.02:
                    outside = outside.difference(road.buffer(w/2+.015))
        m.at(*self.xy(FRONT, 0.), 'slabs').floor(outside, .059, 0xbab9b4, 4.3)
        self.podium()
        self.booth()
        crest(self)
        for s in (-1,1):
            self.wing(s, SIDE, gap, (18.8, 30.5))
            self.wing(s, PORTAL+OPEN, END, (47.75, 57.69, 67.15))
            self.wall(BACK-.12, BACK, s*(PORTAL+OPEN), s*END, TOP+1.062)
            # New arrivals can turn up the short stairs on either side of
            # either opening, or follow the walk straight under the gallery.
            self.passage(s)
            self.access(s, gap, -1)
            self.access(s, PORTAL+OPEN, 1)
            self.front(s, PORTAL+OPEN+1.62, END)
            # Side path at the dais. Leave a level entrance between flights.
            self.front(s, SIDE, 13.34)
            self.access(s, 14.96, -1)
            self.front(s, 16.79, gap-1.62)
            self.rail((1.46,s*14.96,LOW), (1.46,s*16.79,LOW))
            self.wall(1.392, 1.534, s*14.96, s*16.79, LOW+1.079)
            self.rail((.059,s*16.79,LOW), (1.46,s*16.79,LOW))
            self.wall(.015, 1.45, s*16.72, s*16.862, LOW+1.079)
            # End posts and sloping handrails follow the concrete profile.
            for (a,h),(b,k) in pairwise(((.048,LOW), (2.405,LOW), (6.98,TOP), (BACK-.07,TOP))):
                self.rail((a,s*END,h), (b,s*END,k))
                if a<6.98:
                    self.slope_barrier(a, b, s*END, h, k)


def crest(stand):
    """Raised blue-and-white roundel, including curved lettering and year.
    Sketch the clouds in the plane of the plate, then tessellate each face."""
    from fontTools.ttLib import TTFont
    from metro_front import Outlines
    navy, ivory = 0x25477d, 0xf9f7ed
    d, h, radius = 4.748, HIGH+.714, .843

    def point(x, y, z):
        # From the infield looking west, north (-v) is the viewer's right.
        return stand.p(d-z, -x, h+y)

    def paint(shape, z, colour):
        for tri in sh.constrained_delaunay_triangles(shape).geoms:
            if tri.area < 1.e-8:
                continue
            pts = list(sh.orient_polygons(tri).exterior.coords)[:-1]
            stand.solid.tri(*(point(x,y,z) for x,y in pts), colour)

    def legend(word, face, size, tracking, z, colour, arc=0., y=0.):
        cmap = face.getBestCmap()
        chars = face.getGlyphSet()
        advance = face['head'].unitsPerEm
        scale = size/advance
        outlines = []
        width = 0.
        for char in word:
            glyph = chars[cmap[ord(char)]]
            pen = Outlines(chars)
            glyph.draw(pen)
            poly = Polygon()
            for part in pen.paths:
                poly = poly.symmetric_difference(part)
            outlines.append((poly.simplify(advance*.009), width))
            width += glyph.width*scale+tracking
        width -= tracking
        for poly, start in outlines:
            def project(p):
                x = p[0]*scale+start-width/2
                yy = (p[1]-.375*advance)*scale
                if not arc:
                    return x, yy+y
                return (arc+yy)*sin(x/arc), (arc+yy)*cos(x/arc)
            for part in sh.get_parts(poly):
                if isinstance(part, Polygon) and not part.is_empty:
                    paths = [[project(p) for p in ring.coords] for ring in (part.exterior,*part.interiors)]
                    paint(Polygon(paths[0], paths[1:]).buffer(0.), z, colour)

    disk = Point(0,0).buffer(radius, quad_segs=20)
    stand.metal.rod(stand.p(d+.159, 0, h), stand.p(d, 0, h), radius, DARK, sides=80, cap=False)
    # The back of the rim is seen from the balcony. Give its cap planar
    # normals, independent of the metallic side wall.
    for a, b in pairwise(disk.exterior.coords):
        stand.solid.tri(point(0,0,-.159), point(*a,-.159), point(*b,-.159), DARK)
    paint(disk, .004, navy)
    paint(disk.buffer(-.018), .009, ivory)
    shape = sh.union_all([Point(x,y).buffer(r,quad_segs=14) for x,y,r in
                          [(0,-.08,.522), (-.297,.057,.293), (.32,.092,.276),
                           (-.167,.313,.261), (.089,.303,.279), (.305,.256,.209)]])
    paint(shape, .013, navy)
    # Twin wind ribbons, with tapered tips.
    for idx, pts in enumerate((
        [(-.50,.287),(-.435,.255),(-.385,.18),(-.398,.083),(-.502,.00),
         (-.513,-.074),(-.452,-.138),(-.309,-.184),(-.189,-.155),
         (-.024,-.037),(.064,-.018),(.164,-.043),(.276,-.124),(.374,-.134),(.444,-.082)],
        [(-.544,-.137),(-.505,-.223),(-.43,-.255),(-.309,-.265),
         (-.179,-.218),(-.008,-.091),(.110,-.092),(.243,-.159),(.334,-.16)],
        [(-.211,.077),(-.113,.163),(.015,.202),(.144,.19),(.227,.14),(.281,.066)]
    )):
        pts = list(pts)
        for _ in range(3):
            pts = [pts[0]]+[(x*(1-t)+a*t, y*(1-t)+b*t)
                             for (x,y),(a,b) in pairwise(pts) for t in (.25,.75)]+[pts[-1]]
        path = LineString(pts)
        left, right = [], []
        for j in range(85):
            p = path.interpolate(j/84, normalized=True)
            before = path.interpolate(max(0,j-1)/84, normalized=True)
            after = path.interpolate(min(84,j+1)/84, normalized=True)
            scale = (.002+(.037,.013,.019)[idx]*sin(pi*j/84)**.64)/before.distance(after)
            dx, dy = scale*(after.y-before.y), scale*(before.x-after.x)
            left.append((p.x+dx,p.y+dy))
            right.append((p.x-dx,p.y-dy))
        paint(Polygon(left+right[::-1]).buffer(0).simplify(.0015), .019, ivory)
    with TTFont('C:/Windows/Fonts/msyhbd.ttc', fontNumber=0, lazy=True) as zh:
        legend('南京信息工程大学', zh, .129, .036, .014, navy, arc=.698)
    with TTFont('C:/Windows/Fonts/arialbd.ttf', lazy=True) as en:
        legend('1960', en, .113, .002, .021, ivory, y=-.297)
        legend('NANJING UNIVERSITY OF INFORMATION SCIENCE & TECHNOLOGY',
               en, .049, .0026, .014, navy, arc=-.699)
