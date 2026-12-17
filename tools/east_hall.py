"""East commons, viewed across the square from the market street.

Use the two ends of the chamfer on footprint 862952691 as the chord.
The return to the north and the back-of-house bays are inferred. The
door, the reachable landing and the street sign share one local frame.
"""
from itertools import pairwise
from math import atan2, asin, cos, sin, hypot, pi, tau
from pathlib import Path
import random

from fontTools.ttLib import TTFont
from shapely.geometry import Point, Polygon, LineString
from shapely.ops import unary_union

from geometry import pair, xz, rings, tint
from street_detail import Face
from east_arch import glyph, relief
import facade_design as style

SITE = '862952691'
X, Z = -1771.87, 14.06
ANGLE = atan2(25.88, 14.7)
HALF = hypot(25.88, 14.7)/2
DEPTH = 5.22
R = (HALF**2 + DEPTH**2) / (2*DEPTH)
SWEEP = asin(HALF/R)
HEIGHT = 14.08
PANES = 24
JAMB = 4
BASE = .43
BRICK = (4,1028,1008,504)
WALL = (1028,1028,504,504)
ALLOY = (1540,1028,504,504)
SILVER = 0xa5a8a7
FRAME = 0x404c50
GRAPHITE = 0x263438
CREAM = 0xe3dfd2
STONE = 0xadaba5
TILE = 'streetscape'


def xy(x, d):
    return xz(X,Z,-ANGLE,x,d)


def local(x,z):
    return (x-X)*cos(ANGLE)-(z-Z)*sin(ANGLE), (x-X)*sin(ANGLE)+(z-Z)*cos(ANGLE)


def outline(poly):
    return [[round(x,5),round(z,5)] for x,z in list(poly.exterior.coords)[:-1]]


def register(sign):
    x,z = xy(0,DEPTH+.67)
    sign('东苑食堂',x,4.71,z,8.,1.03,-ANGLE,'campus')


def arc(i, y=0., project=0.):
    """Each mullion leans outwards towards the upper, wider ring."""
    a = i*SWEEP/(PANES/2)
    rad = R + .099*min(y,11.82) + project
    return rad*sin(a), DEPTH + rad*cos(a)-R


def p(i, y, d=0.):
    return pair(xy(*arc(i,y,d)),y)


def wall(f, l, r, d, b, t, tile, tint_base=0xffffff, step=3.6, mat=TILE):
    nx, ny = max(1,round((r-l)/step)), max(1,round((t-b)/(step*(.5 if tile==BRICK else 1.))))
    uv = style.uv(tile)
    for i in range(nx):
        left,right = l+(r-l)*i/nx,l+(r-l)*(i+1)/nx
        for j in range(ny):
            bottom,top = b+(t-b)*j/ny,b+(t-b)*(j+1)/ny
            f.mesh(mat).quad(f.p(left,d,bottom),f.p(right,d,bottom),
                             f.p(right,d,top),f.p(left,d,top),tint_base,uv)


def from_edge(f, a, b):
    return f.at(*a,-atan2(b[1]-a[1],b[0]-a[0])), hypot(b[0]-a[0],b[1]-a[1])


def skin(f, x, d, w, depth, h, tile, step):
    """Box with wrapped brick or plaster, including returns exposed at an angle."""
    shape = [(x-w*.5,d+depth*.5),(x+w*.5,d+depth*.5),
             (x+w*.5,d-depth*.5),(x-w*.5,d-depth*.5)]
    for a,b in pairwise(shape+[shape[0]]):
        g,span = from_edge(f,a,b)
        wall(g,0,span,0,-.055,h,tile,step=step)
    f.tiletop(x,d,h,w,depth,STONE)
    f.box(x,d,h,w+.075,depth+.075,.101,0xc8c5bb)


class Canteen:
    def __init__(self,pack,data,drive,slots):
        self.m = pack
        self.data = data
        self.main = Face(pack,X,Z,ANGLE)
        self.stone,self.metal,self.light = [self.main.mesh(key) for key in ('solid','metal','glow')]
        self.slots = iter(slots)
        self.drive = drive.intersection(Point(X,Z).buffer(98.)).buffer(.03)
        self.rng = random.Random(219691)
        self.shape, = [b for b in data['buildings'] if b[3]==SITE]

    def solid(self, poly, top, low=-.1, *, reuse=True):
        assert poly.is_valid and not poly.intersects(self.drive), ('East hall road overlap', poly.bounds)
        contact = [outline(poly),round(top,4),round(low,4)]
        if reuse:
            self.data['facadeSolids'][next(self.slots)] = contact
        else:
            self.data.setdefault('siteSolids',[]).append(contact)

    def block(self, l, r, back, front, top, low=-.1, reuse=True):
        self.solid(Polygon([xy(u,v) for u,v in ((l,back),(r,back),(r,front),(l,front))]),top,low,reuse=reuse)

    def envelope(self):
        f = self.main
        # The old map approximated the bow with just two diagonal lines.
        # Give navigation and collisions the same arc as the new glazing.
        side = [local(*q) for q in self.shape[2]]
        a,b,_,e,k,j,i = side
        bow = [arc(n) for n in range(-PANES//2,PANES//2+1)]
        def boundary(curve):
            return Polygon([xy(*q) for q in [a,*curve,k,j,i]])
        footprint = boundary(bow)
        assert footprint.is_valid
        self.shape[2] = outline(footprint)
        self.solid(footprint.buffer(.077,join_style='mitre'),.55)
        roof = boundary([arc(n,HEIGHT,.115) for n in range(-PANES//2,PANES//2+1)])
        f.mesh('cement').floor(roof,HEIGHT,0xaaa9a2,6.7)
        # Service wings, photographed end wall and high vent banks.
        for n,(l,r) in enumerate(((e,k),(k,j),(j,i),(i,a),(a,b))):
            g,w = from_edge(f,l,r)
            wall(g,0,w,0.,-.14,1.54,style.tile(style.GRANITE),0xc4c0ba,2.8,'office')
            wall(g,0,w,0.,1.54,HEIGHT,WALL,step=3.25)
            g.box(w*.5,.01,HEIGHT-.15,w+.12,.22,.20,0xc5c1b3)
            if n==0:
                continue
            if n in (1,2):
                for u in ([w*.68] if n==1 else [5.7,10.4]):
                    for level in range(3):
                        for dx in (-.56,.56):
                            for row in range(3):
                                low = 2.09 + level*3.92 + row*.79
                                g.panel(u+dx,.015,low,.53,.5,0xb6b4a8,upper=CREAM)
                                g.panel(u+dx,.023,low+.069,.406,.378,GRAPHITE,upper=0x596265)
                                g.box(u+dx,.068,low-.017,.54,.192,.065,0xa7a49b)
                                if row==1:
                                    g.box(u+dx,.135,low+.177,.404,.225,.235,0x9f9f95)
                                    g.panel(u+dx,.249,low+.207,.341,.162,0x313c3f)
                                else:
                                    for vent in range(4):
                                        g.panel(u+dx,.033,low+.119+.082*vent,.395,.02,0x707574)
            if n==1:continue
            start = 14. if n==2 else 1.5
            count = max(1,round((w-start-1.4)/4.7))
            gap = (w-start-1.4)/count
            for col in range(count):
                u = start+(col+.5)*gap
                for level in range(3):
                    y = 1.74+level*3.92
                    if col%6==4 or (not level and col%5==2):continue
                    g.panel(u,.014,y-.1,gap*.76,2.1,0x616969)
                    for dx in (-1,0,1):
                        center = u+dx*gap*.238
                        g.panel(center,.028,y,gap*.238-.047,1.885,0x35434d,
                                'window',0x728389 if (col+level)%3 else 0x98a5a3)
                    g.box(u,.091,y-.1,gap*.79,.202,.107,0xbbb8b0)
                    g.panel(u,.036,y+1.45,gap*.742,.057,0x9ea29f)
            for q in range(2 if n!=3 else 1):
                u = start+(.24+q*.50)*(w-start)
                if not q and n==2:
                    # The service access on the old north wall has no street sign.
                    g.panel(u,.049,.018,3.88,3.12,0x45585a)
                    for kx in (-1.,1.):
                        g.panel(u+kx*.938,.069,.084,1.82,2.92,0x778485)
                        g.panel(u+kx*.938,.079,1.67,1.39,.76,0x314245)
                self.metal.rod(g.p(u+.16,.10,.08),g.p(u+.16,.10,HEIGHT),.063,0xa19f94,sides=7)
        for u,d in ((-21.,-29.),(-19.,-40.),(-12.,-32.),(-22.,-20.)):
            v = f.at(u,d,.745)
            v.box(0,0,HEIGHT,4.82,2.8,.98,0xb7b7ae)
            v.box(0,0,HEIGHT+.98,5.,2.98,.14,0x969996)
            for side in (-1.,1.):
                self.metal.rod(v.p(side,0,HEIGHT+1.115),v.p(side,0,HEIGHT+1.23),.84,0x444c4d,sides=12)
                for bar in range(-3,4):
                    v.box(side,bar*.175,HEIGHT+1.235,1.58-abs(bar)*.124,.043,.025,0x817e75)

    def panel(self,i,left,right,bottom,top,col,mat='solid',distance=0.,uv=None,light=None):
        """Quad on one facet of the frustum. Keep trim coplanar with the facet."""
        def q(t,y):
            a,b=p(i,y,distance),p(i+1,y,distance)
            return tuple((1-t)*x+t*z for x,z in zip(a,b))
        self.main.mesh(mat).quad(q(left,bottom),q(right,bottom),q(right,top),q(left,top),
                                 col,uv,shade=(col,col,light,light) if light else None)

    def curtain(self):
        # The cap follows the same sweep as the two dining galleries.
        for n in range(-PANES//2,PANES//2):
            for y in (11.82,12.95):
                self.panel(n,0,1,y,y+1.13,0xfffdf5,TILE,.205,style.uv(ALLOY))
                self.panel(n,0,1,y,y+.025,0x716f65,'metal',.21)
            self.panel(n,0,1,14.035,14.13,SILVER,'metal',.222)
            self.panel(n,0,1,11.72,11.82,0x393f3e,'metal',.195)
            self.stone.quad(p(n,11.82,.21),p(n+1,11.82,.21),p(n+1,11.82,-.055),p(n,11.82,-.055),0x706f67)
            for low, high, c, upper in ((0.,.43,0xa5a098,0xc2beb3),
                                        (3.58,4.24,0x535759,0x969a94),
                                        (7.32,8.01,0x646b6f,0x888d8b),
                                        (8.01,8.73,0x5a707a,0xa0acb0)):
                if low==0 and -JAMB<=n<JAMB:continue
                self.panel(n,0,1,low,high,c,'solid',.01,light=upper)
            for level,(lo,hi) in enumerate(((.43,3.58),(4.24,7.32),(8.73,11.82))):
                if level==0 and -JAMB<=n<JAMB:continue
                var = (1,2,0,0,2,1,0,3,0,1,0,2)[n%12] if level==2 else (0 if n%3 else 3)
                cell = (4+512*var,1540,504,504)
                if (level*17+n*7)%8 in (2,4,5) and var not in (1,2):
                    self.panel(n,0,1,lo,hi,0x28383d,'window',.0,light=0x5f717a)
                else:
                    self.panel(n,0,1,lo,hi,0xf6f8f8,TILE,0.,style.uv(cell))
                if level!=0:
                    # One rail across the gallery and five narrow balusters per bay.
                    for y in (.18, .91):
                        self.panel(n,0,1,lo+y,lo+y+.043,0x899191,'metal',.117,light=0xc0c0b8)
                    for j in range(5):
                        x = (j+.5)/5
                        self.panel(n,x-.009,x+.009,lo+.04,lo+.93,0x858e8e,'metal',.109)
                # Operable transoms and a raised catch at their bottom corner.
                self.panel(n,0,1,hi-.71,hi-.656,FRAME,'metal',.078)
                if (level+n)%9==1:
                    self.panel(n,.028,.97,hi-1.36,hi-.736,0x243639,'window',.092,light=0x58686b)
                    self.panel(n,.028,.97,hi-1.374,hi-1.327,0x9eaaa9,'metal',.098)
            for y in (.408,3.54,4.20,7.28,7.975,8.70,11.735):
                self.panel(n,0,1,y,y+.068,FRAME,'metal',.064,light=0x767b79)
            low = 3.57 if -JAMB<n<JAMB else .046
            u = n*SWEEP/(PANES/2)
            normal = (sin(u),cos(u))
            primary = n%4==0
            width = .278 if primary else .066
            projection = .205 if primary else .075
            # Each structural leg is tapered in section and runs on the tilt.
            def pt(t, y, off):
                x,d = arc(n,y,off)
                return pair(xy(x+t*normal[1],d-t*normal[0]),y)
            corners = [(-width*.5,projection),(width*.5,projection),(width*.5,-.052),(-width*.5,-.052)]
            for j,((l,a),(r,b)) in enumerate(pairwise(corners)):
                c = (0xb4b4ac if not j else 0x898c88) if primary else (0x656b6d if not j else FRAME)
                self.metal.quad(pt(l,low,a),pt(r,low,b),pt(r,11.82,b),pt(l,11.82,a),c)
        # End returns meet the two masonry wings without an open roof seam.
        for side in (-1,1):
            j=side*PANES//2
            a,b=p(j,.03,.145),p(j,11.82,.145)
            x,d=arc(j)
            c,e=pair(xy(x,d-1.7),11.82),pair(xy(x,d-1.7),.03)
            self.stone.quad(*((a,b,c,e) if side>0 else (e,c,b,a)),0x535c5e)

    def fins(self):
        f = self.main
        # Brick stair tower, splayed name wall and projecting return.
        skin(f,-15.80,-1.27,3.85,6.10,14.54,BRICK,5.3)
        self.block(-17.725,-13.875,-4.32,1.78,14.64)
        for j in range(3):
            f.panel(-16.79,1.8,1.45+j*3.92,.73,2.95,0x34464b,'window',0x839494)
            f.box(-16.79,1.84,2.71+j*3.92,.73,.105,.058,SILVER,'metal')
        a,b=(10.4,-.29),(21.53,4.86)
        wing,w = from_edge(f,a,b)
        skin(wing,w/2,-.178,w,.38,17.7,BRICK,5.94)
        self.solid(Polygon([(x,z) for x,_,z in [wing.p(u,d,0) for u,d in
                              ((0,-.37),(w,-.37),(w,.012),(0,.012))]]),17.8)
        # The white wall is offset from the fin, with light slots on its return.
        skin(f,15.21,2.68,3.75,5.29,15.71,WALL,3.26)
        self.block(13.335,17.085,.035,5.325,15.81)
        skin(f,17.86,3.11,1.62,3.63,13.45,WALL,3.26)
        self.block(17.05,18.67,1.295,4.925,13.55)
        for u,back,span in ((15.21,5.325,3.75),(17.86,4.925,1.62)):
            wall(f,u-span/2,u+span/2,back+.012,0,1.66,style.tile(style.GRANITE),0xb9b6aa,2.5,'office')
        for i in range(3):
            b = i*3.92+.49
            f.panel(12.96,2.25,b,.69,3.33,0x394748,'window',0x72898b)
            f.box(12.99,2.29,b+2.64,.75,.086,.055,0x7b8583,'metal')
        family = Path('C:/Windows/Fonts/STXINWEI.TTF')
        with TTFont(family if family.exists() else 'C:/Windows/Fonts/simkai.ttf',lazy=True) as font:
            for j,ch in enumerate('东校区食堂'):
                def face(x,y,d):
                    return wing.p(w-1.13+x,d,14.37-1.76*j+y)
                relief(self.stone,glyph(font,ch,.827,.92,.011),face,.041,.148,0xe8c47e,0x65401f)
            # Free-standing lettering on the stainless-steel hoop at the roof.
            for j,ch in enumerate('厚善园'):
                i = (j-1)*1.985
                u,d = arc(i,HEIGHT,-.21)
                stand = f.at(u,d,i*SWEEP/(PANES/2))
                for x in (-.26,.26):
                    stand.box(x,0,HEIGHT-.02,.044,.044,1.17,FRAME,'metal')
                    self.metal.rod(stand.p(x,-.97,HEIGHT),stand.p(x,0,HEIGHT+.91),.023,FRAME,sides=5)
                def face(x,y,z):
                    return stand.p(x,z,HEIGHT+.89+y)
                relief(self.stone,glyph(font,ch,.798,.83,.012),face,.042,.123,0xffcf69,0x926833)

    def portal(self):
        f = self.main
        # Two banks of glass doors flank the round central column. The
        # shallow flight terminates before the floor used by the F prompt.
        f.box(0,5.10,BASE,11.2,.24,3.16,GRAPHITE)
        self.block(-5.60,5.60,4.98,5.22,3.59)
        for side in (-1,1):
            x = side*5.52
            f.box(x,4.86,BASE,.21,1.04,3.23,0x6c7779,'metal')
            self.block(x-.105,x+.105,4.34,5.38,3.66)
            for j in range(5):
                u = side*(.62+j*1.06)
                f.panel(u,5.241,BASE+.081,1.018,2.385,0x1e323b,'window',0x445e67)
                f.panel(u,5.256,BASE+1.145,1.025,.13,0x327997)
                f.panel(u,5.263,BASE+1.182,.136,.049,0x98c8cd)
                f.panel(u,5.247,2.979,1.016,.586,0x26373b,'window',0x54676d)
                f.box(side*(.095+j*1.06),5.258,BASE,.056,.072,3.12,0x7b8081,'metal')
                f.box(u,5.275,BASE+.061,1.032,.047,.099,0x868c8c,'metal')
                if j in (1,2):
                    grip=side*2.213+side*(j-1.5)*.207
                    self.metal.rod(f.p(grip,5.382,1.16),f.p(grip,5.382,2.18),.023,0xd5c7a5,sides=7)
                    for h in (1.24,2.1):
                        self.metal.rod(f.p(grip,5.26,h),f.p(grip,5.393,h),.022,0x929288,sides=6)
        for j in range(12):
            self.light.rod(f.p(j*.96-5.28,5.812,3.506),f.p(j*.96-5.28,5.812,3.548),
                           .046,0xffeccd,sides=8)
        f.box(0,5.24,2.907,11.,.124,.076,0x8a9091,'metal')
        f.box(0,5.41,3.54,12.05,1.56,.318,0xb4b5b0)
        self.block(-6.025,6.025,4.63,6.19,3.858,3.54)
        for j in range(10):
            f.panel(-5.416+j*1.204,6.205,3.56,1.194,.269,0x868a89,'metal',0xd0d0c9)
        self.metal.rod(f.p(0,5.306,BASE),f.p(0,5.306,3.552),.272,0xc7c6b9,sides=12)
        self.solid(Point(xy(0,5.306)).buffer(.272,quad_segs=4),3.55,reuse=False)
        for j in range(3):
            top = BASE-j*.124
            front = 6.343+j*.43
            poly = Polygon([xy(u,v) for u,v in ((-6.75,4.13),(6.75,4.13),(6.75,front),(-6.75,front))])
            self.data['steps'].append([outline(poly),round(top,3)])
            f.mesh('slabs').floor(poly,top,0xd1c5b4,3.8)
            f.mesh('cement').walls(poly,top-.126,top,0xb4aa9c,step=3.,rows=.05)
            f.box(0,front+.006,top-.032,13.52,.019,.032,0xede1ca)
        # Exposed sides of the landing are not tall enough to impede walking.
        for j in (-1.,1.):
            for k in range(6):
                f.box(j*(4.08+k*.43),6.104,BASE+.001,.26,.198,.009,0xd4ba85)
        # Clamp the notice case to the eighth inclined rib. Its wings follow
        # the tangent so the inner corner stays in front of the glass.
        case = f.at(*arc(8,2.68,.372),8*SWEEP/(PANES/2))
        for y in (2.24,3.12):
            case.box(0,-.129,y,.146,.23,.07,FRAME,'metal')
        case.box(0,0,2.16,1.44,.086,1.062,0xd4d3c9,'metal')
        case.panel(0,.048,2.19,1.385,.986,0xe8e6dd)
        case.panel(0,.055,2.743,1.385,.433,0xae302c)
        with TTFont('C:/Windows/Fonts/simhei.ttf',lazy=True) as font:
            for j,ch in enumerate('光盘行动'):
                def notice(x,y,z):
                    return case.p((j-1.5)*.302+x,z,2.96+y)
                relief(self.stone,glyph(font,ch,.222,.223),notice,.056,.065,0xfff3d9,0xc3b296,False)
        for n in range(3):
            case.panel(0,.054,2.29+n*.128,1.22-.14*(n%2),.032,0x797c73)

    def planter(self,u,d,w,l,tree=False):
        f = self.main
        foot = Polygon([xy(x,z) for x,z in ((u-w/2,d-l/2),(u+w/2,d-l/2),
                        (u+w/2,d+l/2),(u-w/2,d+l/2))])
        bed = foot.buffer(-.254).buffer(.254,quad_segs=4)
        self.solid(bed,.462,reuse=False)
        f.mesh('cement').walls(bed,.048,.414,0xb8b7b0,step=2.3,rows=.24)
        lip = bed.buffer(.025)
        self.stone.walls(lip,.414,.46,0xd1cdc4)
        self.stone.floor(lip.difference(bed.buffer(-.18)),.46,0xd5d0c5)
        f.mesh('grass').floor(bed.buffer(-.178),.414,0xc2af92 if tree else 0xa4ae88,1.7)
        for j in range(max(2,round(w/.55))):
            col = self.rng.choice((0xb79368,0xd47d70,0x9faa7b,0x83955b))
            x = u+(j-(round(w/.55)-1)*.5)*.48
            self.m.place('shrub',*f.p(x,d+.12,.36),self.rng.random()*pi,.51,.56,.49,col)

    def bollard(self,u,d):
        f=self.main
        radius=.307
        for j in range(7):
            low = -.5*pi+j*pi/7
            high = low+pi/7
            self.stone.rod(f.p(u,d,.376+radius*sin(low)),f.p(u,d,.376+radius*sin(high)),
                           max(.014,radius*cos(low)),0xb0aba1 if j!=3 else 0x99877b,
                           max(.014,radius*cos(high)),sides=12,cap=False)
        self.stone.rod(f.p(u,d,.055),f.p(u,d,.158),.244,0x8c897f,sides=10)
        self.solid(Point(xy(u,d)).buffer(.302,quad_segs=3),.683,reuse=False)

    def forecourt(self):
        f = self.main
        # The through-walk faces the intersection at the west end of the
        # market. Keep the right edge below the service lane, left of the dorm.
        cut = unary_union([Polygon(poly).buffer(.08) for _,_,poly,_,on in self.data['buildings'] if on])
        court = Polygon([xy(u,v) for u,v in ((-20.3,-2.),(20.8,-1.27),(31.,5.61),
                         (28.,20.3),(23.6,25.03),(2.36,40.),(-2.37,29.),(-14.20,13.88),(-20.3,10.))])
        court = court.difference(self.drive).difference(cut)
        court = court.buffer(-.6,quad_segs=4).buffer(.6,quad_segs=4)
        # Draw continuous rectangular stone strips rather than a line decal
        # projected over the drivable lane. The intersections are unioned once.
        self.data.setdefault('eastPaving',[]).extend(outline(g) for g in rings(court))
        f.mesh('slabs').floor(court,.049,0xe2ddd2,4.8)
        bands=[]
        for u in range(-18,32,6):
            bands.append(LineString((xy(u,-3),xy(u,42))).buffer(.141,cap_style=2))
        for d in range(9,30,6):
            bands.append(LineString((xy(-22,d),xy(34,d))).buffer(.139,cap_style=2))
        for q in (.43,.98):
            bands.append(court.buffer(-q).difference(court.buffer(-q-.118)))
        f.mesh('cement').floor(court.intersection(unary_union(bands)),.054,0x908882,3.8)
        # Retain the same destructible-tree slot and update both draw levels.
        src = (-1761.95,20.68)
        dst = xy(14.92,7.29)
        row, = [t for t in self.data['trees'] if hypot(t[0]-src[0],t[1]-src[1])<.012]
        (group,instance), = [(k,a) for k in ('plane0','plane1','osmanthus')
                             for a in self.m.instances.get(k,[])
                             if hypot(a[0]-src[0],a[2]-src[1])<.012]
        # Reuse the sparse deciduous street-tree LOD pair at a sapling scale.
        sapling = 'planeLanjiang0'
        assert sapling in self.m.defs
        self.m.instances[group].remove(instance)
        self.m.place(sapling,dst[0],0.,dst[1],-ANGLE+.13,.59,.691,.576)
        row[:3] = [round(dst[0],2),round(dst[1],2),.108]
        for k in ('bench','bin','shrub'):
            items=self.m.instances.get(k,[])
            items[:]=[a for a in items if not court.contains(Point(a[0],a[2]))]
        from east_street import park_cycles
        park_cycles(f,self.data,-10.9,13.6,'02-1010')
        self.planter(14.92,7.29,4.32,3.52,True)
        for u,d in ((-10.21,10.45),(-6.9,16.04),(7.2,15.91),(14.91,19.76)):
            self.planter(u,d,1.49,1.01)
        for u in (-5.4,-2.77,7.58,10.15,12.72,15.29,17.86):
            self.bollard(u,18.48)
        for u,d in ((-13.85,7.3), (18.8,10.82)):
            self.m.place('bench',*f.p(u,d,.05),-ANGLE,1.)
            self.block(u-1.01,u+1.01,d-.29,d+.29,1.,reuse=False)
        # Put a clear destination at the foot of the stairs on both maps.
        place, = [q for q in self.data['pois'] if q[0]=='东苑食堂']
        place[1],place[2] = [round(v,3) for v in xy(0,DEPTH+2.65)]
        place[4] = round(ANGLE,5)


def bake(pack,data,drive,slots):
    h = Canteen(pack,data,drive,slots)
    h.envelope()
    h.curtain()
    h.fins()
    h.portal()
    h.forecourt()
    assert not list(h.slots)
