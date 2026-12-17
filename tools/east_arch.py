"""First-generation Nanjing Institute of Meteorology gate in Nanqi Garden.

Measured proportions from the owner's south-facing elevation photo. Distances
and the path beyond the frame are estimates. The campus gateway on the
Meteorology Valley side is a separate structure. No textures from the photo.
"""
from itertools import pairwise
from math import sin, cos, pi, ceil, hypot
from pathlib import Path
from random import Random

import shapely as sh
from shapely.affinity import translate, scale
from shapely.geometry import Polygon, LineString, Point
from fontTools.ttLib import TTFont

from geometry import pair, xz, tint
from metro_front import Outlines


X, Z, YAW = -1840., 194., -.125
STONE, CREAM, INSET = 0xe5ddce, 0xeee6d9, 0xd5cabd
STEEL, BRIGHT, SHADE = 0xb5bcc3, 0xdee3e4, 0x7e8488
WINE, RED, GOLD = 0x770d22, 0xba0f2c, 0xd9c498
PATH, DECK = .049, .537
POST, BASE = 1.84, 3.167
INNER, OUTER, HALF = 2.96, 3.52, .58
CENTRE = BASE-INNER*cos(HALF)
FRAME = .204


def xy(u, v):
    """u is the viewer's right, v points south towards the tunnel."""
    return xz(X, Z, YAW, u, v)


def pos(u, v, h):
    return pair(xy(u, v), h)


def rect(l, r, a, b):
    return Polygon([xy(u,v) for u,v in ((l,a),(r,a),(r,b),(l,b))])


def outline(poly):
    return [[round(x, 4), round(z, 4)] for x,z in list(poly.exterior.coords)[:-1]]


def glyph(face, char, w, h, weight=0.):
    """Create one raised character, preserving its counters before extrusion."""
    chars = face.getGlyphSet()
    pen = Outlines(chars)
    chars[face.getBestCmap()[ord(char)]].draw(pen)
    shape = Polygon()
    for path in pen.paths:
        shape = shape.symmetric_difference(path)
    l, b, r, t = shape.bounds
    shape = scale(translate(shape, -(l+r)/2, -(t+b)/2), w/(r-l), h/(t-b), origin=(0,0))
    if weight:
        shape = shape.buffer(weight, quad_segs=2, join_style='mitre')
    return sh.orient_polygons(sh.set_precision(shape.simplify(.00125), .0005))


def relief(batch, shape, p, back, front, color, side, underside=True):
    for tri in sh.constrained_delaunay_triangles(shape).geoms:
        if tri.area < 1.e-8:
            continue
        nodes = list(sh.orient_polygons(tri).exterior.coords)[:-1]
        batch.tri(*(p(x,y,front) for x,y in nodes), color)
        if underside:
            batch.tri(*(p(x,y,back) for x,y in reversed(nodes)), side)
    for piece in sh.get_parts(shape):
        if isinstance(piece, Polygon):
            for ring in (piece.exterior,*piece.interiors):
                for a,b in pairwise(ring.coords):
                    batch.quad(p(*a,back),p(*b,back),p(*b,front),p(*a,front),side)


class Garden:
    def __init__(self, m, data, drive):
        self.m = m
        self.data = data
        self.solids = data.setdefault('siteSolids', [])
        self.rng = Random(172911)
        self.road = drive.intersection(rect(-26,22,-28,17)).buffer(.03)
        self.batch = {mat:m.at(X,Z,mat) for mat in
                      ('solid','metal','slabs','cement','grass','glow')}
        self.stone, self.steel = self.batch['solid'], self.batch['metal']

    def box(self,u,v,y,w,d,h,col,mat='solid'):
        self.batch[mat].cube(*pos(u,v,y),w,h,d,col,YAW,True)

    def pipe(self,a,b,r=.021,col=STEEL,n=7):
        self.steel.rod(pos(*a),pos(*b),r,col,sides=n,cap=False)

    def obstacle(self, poly, h, base=.14):
        self.solids.append([outline(poly),round(h,4),round(base,4)])

    def weathering(self, u, w, depth, h, fade):
        # Subtle runoff and chips along the exposed front and side edges.
        for (x,v),(xx,vv) in pairwise([(-w,-depth),(w,-depth),(w,depth),
                                       (-w,depth),(-w,-depth)]):
            def edge(t, dy):
                return pos(u+(x+(xx-x)*t)*1.005, (v+(vv-v)*t)*1.005, h+dy)
            n = 19
            prev = fade*.23
            for j in range(n):
                tip = fade*self.rng.uniform(.09,1.)**1.8
                a,b = j/n,(j+1)/n
                f = self.rng.uniform(.9,1.045)
                corners = [edge(a,0.),edge(a,prev),edge(b,tip),edge(b,0.)]
                tones = [tint(c,f) for c in (0xa89f97,0xcdc4bb,0xd1c9c1,0xafa59c)]
                if fade < 0:
                    corners.reverse()
                    tones.reverse()
                self.stone.quad(*corners,tones[0],shade=tones)
                prev = tip

    def piers(self):
        texts = ('伟大的毛泽东思想万岁','伟大的中国共产党万岁')
        with TTFont('C:/Windows/Fonts/msyhbd.ttc', fontNumber=0, lazy=True) as face:
            for u,word in zip((-POST, POST), texts):
                self.box(u,-.022,1.499,.748,.692,2.942,STONE)
                # A projecting frame leaves a genuine shallow recess.
                self.box(u,.33,1.563,.589,.021,2.394,INSET)
                for sign in (-1,1):
                    self.box(u+sign*.332,.353,1.498,.084,.064,2.946,CREAM)
                self.box(u,.353,.21,.58,.064,.33,CREAM)
                self.box(u,.353,2.86,.58,.064,.218,CREAM)
                self.box(u,0,2.969,.774,.792,.04,0xbfb6a9)
                self.box(u,0,3.033,.985,.985,.119,STONE)
                self.box(u,0,3.118,.742,.738,.084,0xe0d8ce)
                self.weathering(u,.374,.385,.055,.075)
                self.weathering(u,.4925,.4925,3.091,-.072)
                self.obstacle(rect(u-.374,u+.374,-.368,.385),2.97)
                self.obstacle(rect(u-.493,u+.493,-.493,.493),3.156,2.95)
                for i,char in enumerate(word):
                    def project(x,y,d):
                        return pos(u+x,d,2.573-i*.222+y)
                    relief(self.stone,glyph(face,char,.303,.184,.0025),
                           project,.339,.376,RED,WINE,False)

    def crown(self):
        """Six radial bays, two sets of chords, openwork end boxes."""
        def node(t,r,d):
            return r*sin(t), d, CENTRE+r*cos(t)
        angles = [HALF*(i/3-1) for i in range(7)]
        for d in (-FRAME,FRAME):
            for radius in (INNER,OUTER):
                for i in range(36):
                    a,b = HALF*(i/18-1), HALF*((i+1)/18-1)
                    self.pipe(node(a,radius,d),node(b,radius,d),.024,BRIGHT,9)
            for t in angles:
                self.pipe(node(t,INNER,d),node(t,OUTER,d),.022,STEEL,8)
        for t in angles:
            for radius in (INNER,OUTER):
                self.pipe(node(t,radius,-FRAME),node(t,radius,FRAME),.019)
        for a,b in pairwise(angles):
            for r,s in ((INNER,OUTER),(OUTER,INNER)):
                self.pipe(node(a,r,-FRAME),node(b,s,-FRAME),.0125,SHADE)
                self.pipe(node(a,r,FRAME),node(b,s,FRAME),.0115,STEEL)
                self.pipe(node(a,r,-FRAME),node(b,r,FRAME),.012,STEEL)
            l,r = INNER*sin(a), INNER*sin(b)
            self.obstacle(rect(l,r,-FRAME-.04,FRAME+.085),
                          CENTRE+OUTER*cos(min(abs(a),abs(b)))+.029,
                          CENTRE+INNER*cos(max(abs(a),abs(b)))-.025)
        for s in (-1,1):
            u = OUTER*sin(HALF)
            h = CENTRE+OUTER*cos(HALF)
            for d in (-FRAME,FRAME):
                self.pipe((s*INNER*sin(HALF),d,BASE),(s*u,d,BASE),.022,BRIGHT)
                self.pipe((s*u,d,BASE),(s*u,d,h),.018)
                for j,(a,b,c,e) in enumerate(((u,2.706,BASE,h),
                                               (u+.151,2.555,BASE+.145,h-.145))):
                    vertices = [(s*x,d,y) for x,y in ((a,c),(b,c),(b,e),(a,e),(a,c))]
                    for start,end in pairwise(vertices):
                        self.pipe(start,end,.021 if not j else .019,BRIGHT)
                    if j:
                        for start,end in zip(last[:-1],vertices[:-1]):
                            self.pipe(start,end,.012)
                    last = vertices
            for x in (u,2.706):
                for y in (BASE,h):
                    self.pipe((s*x,-FRAME,y),(s*x,FRAME,y),.02)
            for x in (1.704,2.106):
                self.box(s*x,0,3.157,.124,.482,.025,SHADE,'metal')
            self.obstacle(rect(s*INNER*sin(HALF),s*2.706,-.226,.226),h+.023,BASE-.023)
        # Thin gold supports and deep red raised letters rotate independently
        # with each truss bay. A full back plate reads from the garden too.
        family = Path('C:/Windows/Fonts/STXINWEI.TTF')
        with TTFont(family if family.exists() else 'C:/Windows/Fonts/simkai.ttf',
                    lazy=True) as face:
            for i,char in enumerate('南京气象学院'):
                t = (angles[i]+angles[i+1])/2
                def project(x,y,d):
                    u,v,h = node(t,(INNER+OUTER)/2-.016+y,d)
                    return pos(u+x*cos(t),v,h-x*sin(t))
                plate = Polygon([(-.21,-.209),(.21,-.209),(.21,.209),(-.21,.209)])
                relief(self.steel,plate,project,.212,.225,GOLD,0xb4a276)
                relief(self.stone,glyph(face,char,.393,.393,.0045),
                       project,.224,.269,0xbe1735,WINE,False)

    def rail(self, a, b):
        u,v,h = a
        du,dv,dh = (q-p for p,q in zip(a,b))
        def at(t,dy):
            return u+t*du,v+t*dv,h+t*dh+dy
        length = hypot(du,dv)
        n = ceil(length/1.76)
        for dy,r,col in ((.127,.015,STEEL),(.754,.016,STEEL),(.961,.033,BRIGHT)):
            self.pipe(at(0,dy),at(1,dy),r,col,8)
        for j in range(n+1):
            self.pipe(at(j/n,-.037),at(j/n,.962),.027,STEEL,7)
            self.pipe(at(j/n,-.023),at(j/n,.059),.047,SHADE)
            if j == n:
                break
            count = ceil(length/n/.162)
            for k in range(1,count):
                t = (j+k/count)/n
                self.pipe(at(t,.127),at(t,.754),.011,STEEL,4)
            x,z,y = at(j/n,0.)
            self.obstacle(rect(min(x,x+du/n)-.052, max(x,x+du/n)+.052,
                               min(z,z+dv/n)-.052, max(z,z+dv/n)+.052),
                          y+max(0,dh/n)+.99)

    def approach(self):
        # The north retaining wall of the existing underpass runs along
        # v=7.35. The walk bends WEST and reaches grade before the boulevard.
        for s in (-1,1):
            self.rail((s*3.24,3.01,PATH),(s*3.24,4.25,DECK))
        for i in range(3):
            v = 3.06+.38*i
            h = PATH+(i+1)*(DECK-PATH)/4
            self.box(0,v+.19,h/2,6.6,.38,h,0xc8c1b5)
            self.box(0,v+.037,h,6.53,.041,.007,0xeee9df)
            self.data.setdefault('steps',[]).append([outline(rect(-3.3,3.3,v-.003,v+.383)),h+.008])
        self.box(-4.6,5.49,DECK/2,15.8,2.58,DECK,0xbeafa2)
        self.batch['slabs'].floor(rect(-12.5,3.3,4.20,6.78),DECK+.003,0xe2dcd5,4.3)
        self.data['steps'].append([outline(rect(-12.505,3.3,4.197,6.78)),DECK+.008])
        self.rail((3.24,4.25,DECK),(3.24,6.71,DECK))
        self.rail((-12.50,6.71,DECK),(3.24,6.71,DECK))
        self.rail((-12.50,4.25,DECK),(-3.24,4.25,DECK))
        for k in range(34):
            for j in (0,1):
                self.box(-3.075+k*.186,4.44+j*.14,DECK+.009,.048,.048,.013,0x938778)

        # A gentle alternative to the steps. Ground and geometry are derived
        # from the very same endpoints, to avoid a ledge on either landing.
        a,b = -17.45,-12.50
        ramp = rect(a,b,4.20,6.78)
        def slope(x,z):
            u,_ = xz(0,0,-YAW,x-X,z-Z)
            return PATH+(u-a)*(DECK-PATH)/(b-a)
        self.batch['slabs'].floor(ramp,.003,0xe2dcd5,4.3,fn=slope)
        self.data.setdefault('siteFloors',[]).append(
            [*xy(a+.12,5.49),PATH+.008,*xy(b-.12,5.49),DECK+.008,2.53])
        for v in (4.20,6.78):
            p = [pos(a,v,.012),pos(a,v,PATH),pos(b,v,DECK),pos(b,v,.012)]
            self.stone.quad(*(p if v<5 else p[::-1]),0xb3ada1)
            w = 4.25 if v < 5 else 6.71
            self.rail((a,w,PATH),(b,w,DECK))
        landing = rect(-20.79,a,4.20,12.54).difference(self.road)
        self.batch['slabs'].floor(landing,PATH,0xe1d8cc,4.3)
        # North walk also meets the ground-level garden path on this side.
        self.batch['slabs'].floor(rect(-20.79,a,-2.61,4.20),PATH-.006,0xe1d8cc,4.3)

    def court(self):
        # Travertine bands change direction where the court meets the garden.
        apron = rect(-4.26,4.26,-1.74,3.06)
        self.batch['slabs'].floor(apron,PATH,0xede2d5,4.4)
        for i in range(-3,4):
            self.stone.floor(rect(i*1.355-.103,i*1.355+.103,-1.74,3.06),
                             PATH+.005,0xa3897b)
        for v in (-1.68,3.01):
            self.stone.floor(rect(-4.26,4.26,v-.04,v+.04),PATH+.009,0xa28f84)
        controls = [(0,-1.74), (0,-3.24), (3.82,-6.94), (2.66,-10.9),
                    (-1.6,-12.6),(-8.56,-12.29),(-12.86,-10.16),(-14.7,-3.67),
                    (-17.54,-1.1),(-19.14,-1.1)]
        for _ in range(3):
            controls = [controls[0]]+[(u+(x-u)*k,v+(z-v)*k)
                                     for (u,v),(x,z) in pairwise(controls)
                                     for k in (.25,.75)]+[controls[-1]]
        path = LineString([xy(u,v) for u,v in controls]).simplify(.005)
        border = path.buffer(1.53, cap_style='flat')
        walk = path.buffer(1.425, cap_style='flat')
        self.batch['cement'].floor(border,PATH-.005,0x756a5f,2.51)
        self.batch['slabs'].floor(walk,PATH,0xe8dece,4.4)
        self.stone.floor(walk.difference(path.buffer(1.309)),PATH+.006,0x9c867a)
        for j in range(int(path.length/1.38)):
            s = j*1.38+.28
            p = path.interpolate(s)
            q = path.interpolate(s+.08)
            dx,dz = (q.x-p.x)/.08,(q.y-p.y)/.08
            stripe = Polygon([(p.x+dx*a-dz*b,p.y+dz*a+dx*b)
                              for a,b in ((0,-1.43),(0,1.43),(.179,1.43),(.179,-1.43))])
            self.stone.floor(stripe.intersection(walk),PATH+.008,0xa38d82)
        # Short concentric runs of two-tier stone seating follow the bend.
        for offset,n0,n1 in ((1,13,33),(-1,11,38)):
            for k in range(2):
                nodes = []
                for i in range(n0,n1+1):
                    s = i*.33
                    p,q = path.interpolate(s),path.interpolate(s+.06)
                    nx,nz = (p.y-q.y)/.06,(q.x-p.x)/.06
                    distance = offset*(1.65+k*.406)
                    nodes.append((p.x+nx*distance,p.y+nz*distance))
                bed = LineString(nodes).buffer(.194,cap_style='flat',join_style='mitre')
                h = PATH+(k+1)*.176
                self.stone.walls(bed,.016,h,0xc2bfb5)
                self.stone.walls(bed.buffer(.004),h-.06,h-.041,0x9e9b92)
                self.batch['cement'].floor(bed,h,0xe9e5dd,3.7)
                self.data['steps'].append([outline(bed.buffer(.012)),h+.008])
        lawn = rect(-18.03,12.14,-18.28,4.2).difference(sh.union_all([
            apron,border,rect(-3.31,3.31,3.06,4.22),rect(-20.79,-17.45,-2.61,4.20)
        ]))
        self.batch['grass'].floor(lawn,.014,0xd6e5ba,5.65)

    def screen(self):
        # Small lattice openings in the white return wall visible through
        # the arch. This is the inner garden wall, not a security perimeter.
        v = -17.4
        for i in range(-2,3):
            u = i*4
            def project(x,y,d):
                return pos(u+x,v+d,1.205+y)
            panel = Polygon([(-2,-1.0),(2,-1.0),(2,1.0),(-2,1.0)])
            window = Point(0,.06).buffer(.572,quad_segs=2)
            relief(self.stone,sh.orient_polygons(panel.difference(window)),project,
                   -.13,.13,0xeeebe2,0xe0e0d6)
            for angle in (-.67,.67):
                for j in range(-3,4):
                    strand = LineString([xz(0,.06,angle,k,.146*j) for k in (-1,1)])
                    cut = strand.intersection(window.buffer(.035))
                    self.pipe(*[(u+x,v+angle*.019,1.205+y) for x,y in cut.coords],
                              .013,0x575956,4)
            for side in (-1,1):
                self.box(u+1.975*side,v,1.22,.06,.327,2.15,STONE)
        self.box(0,v,.129,20,.365,.263,0x827a6e)
        self.box(0,v,.284,20,.379,.051,0x57585a)
        self.box(0,v,2.201,20.15,.373,.102,0x4d5152)
        self.box(0,v,2.276,20.23,.649,.094,0x656765)
        self.box(0,v,2.327,20.24,.182,.088,0x4c4f50)
        for i in range(-57,58):
            x = i*.176
            for s in (-1,1):
                self.pipe((x,v,2.352),(x,v+s*.35,2.272),.046,0x57595a,5)
        self.obstacle(rect(-10,10,v-.164,v+.164),2.373)

    def planted_edges(self):
        # Low shrubs have no solid trunks. Preserve every numbered tree and
        # lamp from the surrounding street; keep both foreground approaches clear.
        for start,end,n,sy in [
            ((-12.4,-15.1),(10.,-15.5),23,1.3),((-7.7,-8.53),(-3.44,-8.45),7,1.0),
            ((-10.8,-6.37),(-10.65,.65),9,.832),((7.1,-12.45),(6.3,1.93),16,1.2),
            ((-17.2,-5.35),(-15.9,-10.5),7,1.22),((-15.94,2.9),(-5.2,2.8),13,.64)
        ]:
            for j in range(n):
                t = j/(n-1)
                u,v = (p+(q-p)*t+self.rng.uniform(-.243,.243) for p,q in zip(start,end))
                size = self.rng.uniform(.69,1.08)
                col = self.rng.choice((0xb2d391,0x88af78,0x6a925b,0xafd3a9))
                self.m.place('shrub',*pos(u,v,.011),self.rng.random()*pi,
                             size,sy*self.rng.uniform(.7,1.3),size,col)
        for u,v in ((-2.01,-3.48),(3.047,-2.85),(-5.52,-10.45),(-12.02,-4.09)):
            self.box(u,v,.175,.091,.091,.337,0x505e66,'metal')
            self.box(u,v,.355,.086,.086,.068,0xf1dcac,'glow')
            self.box(u,v,.397,.129,.129,.03,STEEL,'metal')
            self.obstacle(rect(u-.054,u+.054,v-.054,v+.054),.412)
        u,v = 4.9,-10.71
        self.box(u,v,1.498,.19,.213,2.986,0x51585d,'metal')
        self.box(u-.385,v,2.976,.947,.212,.109,0x646c71,'metal')
        self.box(u-.454,v,2.914,.684,.135,.018,0xffe4aa,'glow')
        self.box(u,v+.11,1.662,.112,.014,.886,0xe1c377,'glow')
        self.obstacle(rect(u-.101,u+.101,v-.107,v+.107),3.028)
        self.obstacle(rect(u-.864,u+.101,v-.107,v+.107),3.028,2.906)


def bake(m,D,dr):
    garden = Garden(m,D,dr)
    garden.piers()
    garden.crown()
    garden.approach()
    garden.court()
    garden.screen()
    garden.planted_edges()
