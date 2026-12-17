"""Oufang Garden over the existing mapped pond. Local axes follow the west
facade of Oufang Building. The three reference views constrain the straight bridge,
the zigzag boardwalk and the west and east shorelines. Decorative
details and distances between turns are estimated from the reference photographs.
"""
from math import atan2, ceil, cos, dist, pi, sin, tau
from random import Random
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
from geometry import Batch, pair, rings, tint
from oufang_facade import YAW, local, plan, rect, outline

# The straight northern crossing is separate from the pier to the pavilion.
# Keep the original swim access at (-11.4, 47.0) open on the north bank.
NORTH = -6.65
BRIDGE = [(NORTH, 69.04), (NORTH, 25.65)]
PAV = (4.7, 45.8)
PIER = [(28.,55.6), (22.6,55.6), (22.6,61.52), (15.4,61.52),
        (15.4,58.12), (10.68,58.12), (10.68,54.8), (7.34,54.8),
        (7.34,51.56), (PAV[0],51.56), PAV]
HEIGHT = .202
RED, LACQUER, WALNUT = 0x843a2d, 0x5f332a, 0x543631
TILE, COPING = 0xc6704b, 0xe19363


def point(u,d,h):
    return pair(plan(u,d),h)


def _world(g):
    return Polygon([plan(*p) for p in g.exterior.coords],
                   [[plan(*p) for p in r.coords] for r in g.interiors])


def _rim(row):
    a=local(*row[:2]);b=local(*row[2:4])
    return all(-12.<u<28. and 25.8<d<69. for u,d in (a,b))


def openings(rails):
    """Shorten three bank spans in place, preserving every original rail ID.
    The remaining short sections are appended with the new pier colliders.
    """
    cut=[]
    for row in rails:
        if not _rim(row):continue
        a,b=local(*row[:2]),local(*row[2:4])
        if min(a[0],b[0])<NORTH-1.26 and max(a[0],b[0])>NORTH+1.26:
            axis,v,r=0,NORTH,1.26
        elif min(a[0],b[0])>26. and min(a[1],b[1])<54.<57.<max(a[1],b[1]):
            axis,v,r=1,PIER[0][1],1.11
        else:continue
        lo,hi=sorted((a,b),key=lambda q:q[axis])
        def edge(at):
            t=(at-lo[axis])/(hi[axis]-lo[axis])
            return [round(q,3) for q in plan(*(x+(y-x)*t for x,y in zip(lo,hi)))]
        parts=[[*edge(lo[axis]),*edge(v-r),row[-1]],
               [*edge(v+r),*edge(hi[axis]),row[-1]]]
        parts.sort(key=lambda p:dist(p[:2],p[2:4]))
        cut.append(parts[0])
        row[:]=parts[1]
    if len(cut)!=3:raise ValueError('Oufang pond banks changed. Check all three landings.')
    return cut


def _block(data,shape,top,bottom=-.51):
    data['siteSolids'].append([outline(shape),round(top,4),round(bottom,4)])


def _fences(m):
    """Two metre bays. Negative spaces in the stone fret are open on both faces."""
    b=m.prefab('gardenStone')
    for h,w,t,d,col in ((.095,2.,.14,.205,0xada89e),(.195,2.,.058,.212,0xcbc3b6),
                        (.688,2.,.094,.164,0xbbb4a9),(.936,2.,.115,.153,0xc1bbae)):
        b.cube(0.,h,0.,w,t,d,col,base=True)
    for x in (-.475,.475):
        # The central stone tablet is suspended within a stepped cloud fret.
        for s in (-1,1):
            b.cube(x+s*.414,.435,0.,.131,.434,.127,0xbbb6ac,base=True)
            for t in (-1,1):
                b.cube(x+s*.306,.435+t*.157,0.,.11,.122,.127,0xbbb6ad,base=True)
                b.cube(x+s*.149,.435+t*.189,0.,.211,.056,.127,0xbcb7af,base=True)
            b.cube(x+s*.224,.435,0.,.1,.097,.124,0xb6b1a7,base=True)
        b.cube(x,.435,0.,.35,.18,.129,0xbab4a9,base=True)
        b.cube(x,.435,0.,.107,.438,.117,0xbeb9ad,base=True)
        b.cube(x,.802,0.,.099,.16,.115,0xa29d93,base=True)
        b.cube(x,.798,0.,.082,.124,.082,0xcec9bb,pi*.25,True)
    b=m.prefab('gardenStonePost')
    for y,r,h,col in ((.544,.217,1.09,0xb4aea4),(.112,.272,.222,0xa7a198),
                      (1.011,.258,.074,0x9e988e),(1.096,.226,.1,0xb7ad9d),(1.184,.266,.124,0xc2baac),
                      (1.257,.216,.037,0xd2cabd)):
        b.cube(0.,y,0.,r,h,r,col,base=True)
    b=m.prefab('gardenWood')
    for y,h,w,col in ((.093,.093,.082,WALNUT),(.795,.076,.086,0x68423a),
                      (.946,.077,.104,0x6c483c),(.987,.017,.109,0x966252)):
        b.cube(0.,y,0.,2.,h,w,col,base=True)
    for i in range(11):
        b.cube((i-5)*.176,.442,0.,.061,.658,.067,0x624039 if i%3 else WALNUT)
    b=m.prefab('gardenWoodPost')
    b.cube(0.,.517,0.,.136,1.12,.136,LACQUER,base=True)
    b.cube(0.,.077,0.,.172,.183,.172,0x462f29)
    b.cube(0.,1.084,0.,.15,.046,.15,0x815047)
    b.cube(0.,1.115,0.,.121,.019,.121,0x9e6d57)
    life=m.prefab('gardenRing')
    for i in range(32):
        def q(k):return (.231*cos(tau*k/32),.84+.231*sin(tau*k/32),.16)
        life.rod(q(i),q(i+1),.051,0xffecd2 if i%8 in (0,1) else 0xfe723b,sides=8,cap=False)
    for x in (-.155,.155):life.cube(x,.934,.105,.019,.171,.043,0xa99277)


def _rail(m,a,b,posts,wood=False,h=0.):
    length=dist(a,b)
    if length<.04:return
    yaw=atan2(b[1]-a[1],b[0]-a[0])
    n=max(1,round(length/(1.85 if wood else 2.18)))
    name='gardenWood' if wood else 'gardenStone'
    for j in range(n+1):
        def at(t):return tuple(x+(y-x)*t/n for x,y in zip(a,b))
        x,z=at(j)
        key=(round(x,2),round(z,2))
        if key not in posts:
            m.place(name+'Post',x,h,z,yaw)
            posts.add(key)
        if j<n:
            x,z=at(j+.5)
            m.place(name,x,h,z,yaw,length/n*.5,1.,1.)


def _banks(m,data):
    for key in ('riverBank','riverBankPost','riverBridge','riverBridgePost','riverPier'):
        def keep(row):
            u,d=local(row[0],row[2])
            return not (-12.<u<28. and 25.8<d<69.)
        rows=m.instances[key]
        rows[:]=[r for r in rows if keep(r)]
    pieces=openings(data['waterRails'])
    for r in pieces:
        _block(data,LineString([r[:2],r[2:4]]).buffer(.087,cap_style=3),1.14)
    posts=set()
    for r in data['waterRails']+pieces:
        if not _rim(r):continue
        a,b=r[:2],r[2:4]
        u,d=local((a[0]+b[0])*.5,(a[1]+b[1])*.5)
        _rail(m,a,b,posts,wood=32.<d<64. and (u< -10 or u>24.))
    for u,d,angle in ((9.44,26.73,0.),(1.12,67.47,pi)):
        m.place('gardenRing',*point(u,d,0.),YAW+angle)


def _deck(m,data,path,r,pavilion=False):
    # One union yields a continuous deck and true inside corners. Rail spans
    # on the two short end faces are omitted so the landing stays open.
    bounds=LineString(path).buffer(r,cap_style=2,join_style=2)
    ends=[Point(path[0])]
    if pavilion:
        u,d=PAV
        bounds=bounds.union(box(u-2.91,d-2.91,u+2.91,d+2.91))
    else:ends.append(Point(path[-1]))
    solid=m.at(*plan(*path[0]))
    world=_world(bounds)
    solid.floor(world,HEIGHT-.049,0x3d2a28)
    solid.walls(world,HEIGHT-.159,HEIGHT-.048,0x48322b)
    # Group boards by the run of the timber. A dark recessed backing remains
    # visible between them. The support piles extend below the waterline.
    rng=Random(19311)
    sections=[]
    for i,(a,b) in enumerate(zip(path,path[1:])):
        ext0=0 if i==0 else r
        ext1=0 if i==len(path)-2 else r
        x,y=a;u,v=b
        L=dist(a,b);dx,dy=(u-x)/L,(v-y)/L
        start=(x-dx*ext0,y-dy*ext0);end=(u+dx*ext1,v+dy*ext1)
        sections.append((start,end,r))
        n=ceil(L/2.84)
        for j in range(n):
            t=(j+.25)/n
            for sign in (-1,1):
                p=(x+dx*L*t+sign*dy*(r-.26),y+dy*L*t-sign*dx*(r-.26))
                solid.rod(point(*p,-1.62),point(*p,HEIGHT-.145),.137,0x93897c,.13,8,False)
    if pavilion:
        u,d=PAV
        sections.append(((u-2.91,d),(u+2.91,d),2.91))
        for x in (-2.57,0.,2.57):
            for y in (-2.57,0.,2.57):
                solid.rod(point(u+x,d+y,-1.52),point(u+x,d+y,HEIGHT-.135),.148,0x81776b,.14,9,False)
    covered=Polygon()
    for a,b,half in reversed(sections):
        # City::ground expands the end caps by .15 m and the width by .03 m.
        # Trim those margins to avoid creating an invisible dry ledge.
        dx,dy=((y-x)/dist(a,b) for x,y in zip(a,b))
        start=plan(a[0]+dx*.15,a[1]+dy*.15)
        end=plan(b[0]-dx*.15,b[1]-dy*.15)
        data['siteFloors'].append([*start,HEIGHT,*end,HEIGHT,2*half-.06])
        panel=LineString([a,b]).buffer(half,cap_style=2)
        fresh=panel.difference(covered)
        covered=covered.union(panel)
        for shape in rings(fresh):
            l,t,e,q=shape.bounds
            n=max(1,round((e-l if dx else q-t)/.154))
            for j in range(n):
                x1,x2=(l+(e-l)*k/n for k in (j,j+1)) if dx else (l,e)
                y1,y2=(t+(q-t)*k/n for k in (j,j+1)) if dy else (t,q)
                if min(x2-x1,y2-y1)<.016:continue
                col=tint(0x8d594b,rng.uniform(.84,1.12))
                solid.cube(*point((x1+x2)/2,(y1+y2)/2,HEIGHT-.031),
                           x2-x1-(.007 if dx else 0),.046,y2-y1-(.007 if dy else 0),col,YAW)
    posts=set()
    coords=list(bounds.exterior.coords)
    for a,b in zip(coords,coords[1:]):
        if any(e.distance(LineString([a,b]))<.01 for e in ends):continue
        start,end=plan(*a),plan(*b)
        _rail(m,start,end,posts,True,HEIGHT-.013)
        _block(data,LineString([start,end]).buffer(.067,cap_style=3),HEIGHT+1.027)



def _pavilion(m,data):
    u,d=PAV
    b=m.at(*plan(u,d))
    def here(x,z,h):return point(u+x,d+z,h)
    for x in (-1.72,1.72):
        for z in (-1.72,1.72):
            _block(data,Point(plan(u+x,d+z)).buffer(.186,quad_segs=3),3.18,HEIGHT-.03)
            for low,top,r,r2,col in ((.19,.287,.223,.223,0xa49d94),
                                     (.287,.405,.208,.15,0xc2b5a1),
                                     (.405,.498,.171,.168,0x73503c),
                                     (.498,2.89,.145,.133,RED),
                                     (2.89,3.03,.173,.193,0x934435)):
                b.rod(here(x,z,low),here(x,z,top),r,col,r2,14)
    rng=Random(3719)
    for j,(nx,nz) in enumerate(((1,0),(0,1),(-1,0),(0,-1))):
        def xy(x,z):return nx*z-nz*x,nz*z+nx*x
        def at(x,z,h):return here(*xy(x,z),h)
        def beam(x,z,h,length,width,thick,col):
            b.cube(*at(x,z,h),length,thick,width,col,YAW+(j+1)*pi*.5,True)
        if nz!=1:
            # Rail-backed timber seats on three sides. The west side opens
            # onto the last turn of the boardwalk.
            for i in range(4):beam(0.,1.363+.111*i,.641,3.25,.102,.059,0x935942)
            for x in (-1.31,0.,1.31):
                beam(x,1.53,.405,.121,.332,.414,LACQUER)
                beam(x,1.748,.916,.076,.088,.542,LACQUER)
            beam(0.,1.74,1.17,3.23,.113,.092,RED)
            for i in range(15):beam(.195*(i-7),1.74,.889,.044,.045,.482,WALNUT)
            p,q=(plan(u+x,d+z) for x,z in (xy(-1.625,1.55),xy(1.625,1.55)))
            _block(data,LineString((p,q)).buffer(.257,cap_style=2),1.215,.192)
        beam(0.,1.72,2.56,3.24,.092,.083,0x734731)
        beam(0.,1.72,2.906,4.26,.226,.18,LACQUER)
        beam(0.,1.72,3.058,4.75,.161,.124,0x914234)
        for i in range(11):
            x=(i-5)*.292
            beam(x,1.72,2.701,.035,.066,.232,RED)
            for sign in (-1,1):
                beam(x+sign*.069,1.72,2.693+sign*.035,.116,.064,.035,0x975835)
                beam(x+sign*.11,1.72,2.693+sign*.078,.034,.065,.094,0x744132)
        for s in (-1,1):
            beam(s*1.72,1.84,2.92,.306,.569,.175,RED)
            beam(s*1.72,1.91,3.047,.491,.923,.122,0xa25032)
            b.rod(at(s*1.72,1.75,2.59),at(s*1.72,2.27,3.031),.083,RED,
                  .119,6,False)
        # A concave roof with a second sweep up to each hip. The clay
        # rolls, end discs and rounded ridge follow the same surface.
        def roof(k,r,lift=0.):
            h=3.214+1.59*(1-r)**2.05+.306*abs(k)**5*r*r
            return at(2.83*r*k,2.83*r,h+lift)
        rows,tiles=8,32
        for t in range(tiles):
            k,l=(2*i/tiles-1 for i in (t,t+1))
            tile=tint(TILE,rng.uniform(.87,1.09))
            for i in range(rows):
                a,beta=(.035+.965*q/rows for q in (i,i+1))
                b.quad(roof(k,a),roof(l,a),roof(l,beta),roof(k,beta),tile)
                b.quad(roof(k,beta,-.136),roof(l,beta,-.136),roof(l,a,-.136),
                       roof(k,a,-.136),WALNUT)
                if t:
                    b.rod(roof(k,a,.014),roof(k,beta,.014),
                          .009+a*.039,COPING,.009+beta*.039,6,False)
            b.quad(roof(k,1.),roof(l,1.),roof(l,1.,-.136),roof(k,1.,-.136),0x97543b)
            b.rod(roof(k,.979,-.022),at(2.865*k,2.865,3.195+.306*abs(k)**5),
                  .058,0xbc6946,.071,9)
            if t%2:
                b.rod(roof(k,.51,-.122),roof(k,1.,-.135),.036,0x7b342b,.053,6)
        tips=[roof(-1,.97,.108),at(-2.933,2.933,3.704),at(-3.022,3.022,3.876)]
        for i in range(rows):
            a,beta=(q/rows for q in (i,i+1))
            b.rod(roof(-1,a,.096),roof(-1,beta,.096),.095,0xd38157,.099,9,False)
            b.rod(roof(-1,a,-.03),roof(-1,beta,-.03),.108,0xa85a3b,.109,8,False)
        for a,end in zip(tips,tips[1:]):b.rod(a,end,.086,0xdc8451,.065,9)
        b.rod(roof(-1,.915,.117),at(-2.62,2.62,3.747),.092,0xcf7955,.018,8)
    crown=((4.697,.204),(4.806,.226),(4.883,.122),(4.963,.067),
           (5.061,.118),(5.268,.109),(5.349,.064),(5.387,.017))
    for (h,r),(top,r2) in zip(crown,crown[1:]):
        b.rod(here(0,0,h),here(0,0,top),r,0xd78557,r2,14,False)
    _block(data,rect(u-2.78,u+2.78,d-2.78,d+2.78),3.93,3.056)
    _block(data,rect(u-1.74,u+1.74,d-1.74,d+1.74),4.691,3.91)



def _garden_walls(m,data):
    # A single reusable whitewashed bay. The window is a true opening in
    # the plaster, with a recessed fret, an octagonal reveal and a stone rim.
    w=4.055
    h=1.817
    b=m.prefab('gardenWall')
    def ring(size):return [(size*cos((i+.5)*pi/4),h+size*sin((i+.5)*pi/4)) for i in range(8)]
    cut=ring(.558)
    plane=Batch()
    plane.floor(box(-w*.5,.67,w*.5,2.415).difference(Polygon(cut)))
    for s in (-1,1):
        for i in range(0,len(plane.i),3):
            q=[(s*.161,plane.p[3*k+2],plane.p[3*k]) for k in plane.i[i:i+3]]
            b.tri(*(q if s>0 else q[::-1]),0xe9e1ce)
    def span(loop,a,bx,tone):
        for (z,y),(zz,yy) in zip(loop,loop[1:]+loop[:1]):
            b.quad((a,y,z),(bx,y,z),(bx,yy,zz),(a,yy,zz),tone)
    span(cut,.193,-.193,0x706b61)
    span(ring(.617),-.189,.189,0x877f73)
    for s in (-1,1):
        outer=ring(.617)
        for i in range(8):
            z,y=cut[i]
            zz,yy=outer[i]
            end=(i+1)%8
            q=[(s*.189,y,z),(s*.189,yy,zz),
               (s*.189,outer[end][1],outer[end][0]),(s*.189,cut[end][1],cut[end][0])]
            b.quad(*(q if s<0 else q[::-1]),0x786f65)
        b.quad((-.161,.67,s*w*.5),(.161,.67,s*w*.5),
               (.161,2.415,s*w*.5),(-.161,2.415,s*w*.5),0xdfd5c1,
               n=(0.,0.,float(s)))
    # Rotating a single angular motif by quarter turns gives a continuous
    # central knot. The voids on both sides reveal the foliage beyond.
    for k in range(4):
        x,y=round(cos(k*pi*.5)),round(sin(k*pi*.5))
        def bar(z1,h1,z2,h2):
            z=.5*(z1+z2);q=.5*(h1+h2)
            dz=abs(z1-z2)+.023;dh=abs(h1-h2)+.023
            b.cube(0.,h+z*y+q*x,z*x-q*y,.072,dh if x else dz,dz if x else dh,
                   0x776e61,base=True)
        for row in ((-.081,.081,.081,.081),(.081,.081,.081,.265),
                    (.081,.176,.247,.176),(.247,.176,.247,.401),
                    (.247,.401,-.236,.401),(.0,.401,.0,.516),
                    (.123,.401,.123,.519),(-.123,.401,-.123,.519),
                    (.161,.296,.247,.296),(-.081,.257,.079,.257),
                    (-.081,.257,-.081,.167),(-.182,.274,-.182,.404),
                    (-.232,.401,-.232,.299),(-.308,.289,-.308,.436),
                    (-.308,.297,-.18,.297),(-.179,.26,-.074,.26),
                    (.159,.296,.159,.402),(.079,.257,.196,.257),
                    (.196,.256,.196,.177)):
            bar(*row)
    for y,r,tone,thick in ((.325,.391,0x796c5e,.684),(.654,.446,0x574f47,.103),
                            (.735,.395,0x83776a,.057),(2.394,.397,0x72685a,.071),
                            (2.451,.482,0x615b50,.062),(2.518,.664,0x46423e,.081),
                            (2.737,.161,0x554e47,.123),(2.834,.131,0x8e8375,.081)):
        b.cube(0.,y,0.,r,thick,w,tone,base=True)
    for i in range(8):
        y=.037+.077*i
        b.cube(0.,y,0.,.399,.008,w,0x998d7d)
        for j in range(13):
            z=w*((j+.23+(i%2)*.5)/13-.5)
            b.cube(0.,y-.037,z,.397,.069,.01,0x928776)
    for i in range(20):
        z=w*((i+.5)/20-.5)
        for s in (-1,1):
            b.rod((0.,2.712,z),(s*.345,2.558,z),.061,0x59534c,.072,8)
            b.rod((s*.32,2.569,z),(s*.37,2.553,z),.076,0x46423e,.076,9)
            b.rod((s*.36,2.559,z),(s*.38,2.547,z),.047,0x645e55,.051,8)
            b.cube(s*.156,2.569,z,.297,.054,.204,0x4a4640)
    for u,start,count in ((-23.75,39.,4),(29.31,34.2,4)):
        for j in range(count):
            m.place('gardenWall',*point(u,start+w*(j+.5),0.),YAW)
        _block(data,rect(u-.202,u+.202,start,start+count*w),2.868,-.035)



def _rockery(m,data):
    # Eroded garden stones on a pale rectangular plinth in the pond, plus
    # the outcrop at the far abutment of the straight crossing.
    rng=Random(839)
    b=m.at(*plan(*PAV))
    def rock(u,d,w,tall,y):
        last=[]
        n=10
        vec=[rng.uniform(.74,1.2) for _ in range(n)]
        lean=rng.uniform(-.21,.21)
        for k,r in enumerate((.83,1.,.79,.9,.68,.36,.08)):
            v=k/6
            ring=[]
            for j in range(n):
                theta=(j+rng.uniform(-.23,.23))*tau/n
                size=w*r*vec[j]*rng.uniform(.77,1.17)
                ring.append(point(u+lean*v+size*cos(theta),d+.78*size*sin(theta),
                                  y+tall*(v+rng.uniform(-.041,.036))))
            if last:
                for j in range(n):
                    tone=tint(0x857c72,rng.uniform(.61,1.14))
                    b.tri(last[j-1],ring[j-1],ring[j],tone)
                    b.tri(last[j-1],ring[j],last[j],tint(tone,rng.uniform(.87,1.15)))
            last=ring
        for j in range(2,n):b.tri(last[0],last[j],last[j-1],0xa2998d)
    for u,d in ((9.9,43.43),(-9.,29.12)):
        if u>0:
            b.cube(*point(u,d,-.325),2.18,.553,1.72,0x8b8478,YAW)
            for s in (-1,1):
                b.cube(*point(u+s*1.02,d,-.025),.128,.17,1.74,0xaea593,YAW)
                b.cube(*point(u,d+s*.81,-.025),2.12,.176,.103,0xb9af9f,YAW)
        for x,z,r,t in ((0.,0.,.43,1.31),(-.54,.173,.24,.57),(.47,-.062,.27,.73),
                        (.35,.293,.22,.411),(-.151,-.37,.286,.328)):
            rock(u+x,d+z,r,t*(1.32 if u<0 else 1.),-.058 if u>0 else -.624)
        _block(data,rect(u-1.09,u+1.09,d-.86,d+.86),1.18,-1.4)
    for k in range(17):
        x=rng.uniform(-10.11,-8.62);z=rng.uniform(27.28,30.12)
        r=rng.uniform(.31,.58)
        rock(x,z,r,rng.uniform(.76,1.72),-.61)
    _block(data,rect(-10.56,-8.21,26.87,30.31),1.09,-1.4)
    # Small, low float in the clear water to the north of the pier.
    b.rod(point(-2.58,56.32,-.53),point(-2.58,56.32,-.306),.191,0x334657,.185,12)
    b.rod(point(-2.58,56.32,-.317),point(-2.58,56.32,-.273),.187,0x65787c,.161,12)


def _garden(m,data,drive,pond):
    rng=Random(20261217)
    def path(points,r):
        return LineString([plan(u,d) for u,d in points]).buffer(r,quad_segs=5)
    # Connect both ends of the northern bridge to existing paving. Leave
    # the gaps between the garden paths grassed, as in the view from the north.
    ways=unary_union([rect(-10.91,26.54,16.97,28.4),
                      rect(-11.65,27.73,66.,71.55),
                      path([(-27.3,35.68),(-19.,35.28),(-16.63,34.52),
                            (-15.34,31.2),(-15.63,27.71),(-12.,23.11),(-9.6,22.48)],.911),
                      path([(-15.81,32.56),(-16.82,39.7),(-16.01,45.12),
                            (-14.39,47.05),(-11.89,47.04)],.91),
                      path([(-14.39,47.05),(-15.,53.36),(-18.,61.28),
                            (-15.24,64.9),(-12.04,66.13),(-10.6,69.25)],.856),
                      path([(30.1,71.2),(30.1,55.6),(26.3,55.6)],1.18)])
    patch=ways.difference(pond).difference(drive.intersection(rect(-31.,37.,13.,78.)).buffer(.03))
    beds=unary_union([rect(a,b,21.7,23.33) for a,b in
                      ((-10.84,-8.66),(-4.57,1.63),(3.64,6.7),(10.83,17.91),(19.14,25.7))])
    pavers=m.at(*plan(*PAV),'paving')
    pavers.floor(patch.difference(beds),.041,0xe4d5be,4.8)
    pavers.floor(patch.difference(beds).difference(patch.buffer(-.126)),.045,
                 0xbcb097,3.5)
    turf=m.at(*plan(*PAV),'grass')
    turf.floor(beds,.037,0x82946c,2.74)
    b=m.at(*plan(*PAV))
    for shape in rings(beds):
        l,t,r,q=shape.bounds
        for j in range(round(shape.area*4.1)):
            u=rng.uniform(l,r);v=rng.uniform(t,q)
            if not shape.contains(Point(u,v)):continue
            m.place('shrub',u,.043,v,rng.random()*tau,.439,.32,.43,0x7f925e)
    # Irregular rows of mature pollarded planes. A limewash sleeve follows
    # the trunk's original bends instead of a floating vertical cylinder.
    data['lotusTrees']=[]
    def tree(u,d,r):
        x,z=plan(u,d)
        # Appended after the existing tree and lamp IDs in navigation.py.
        data['lotusTrees'].append([round(x,3),round(z,3),round(r,3),3.65,0.])
    wash=m.prefab('planeGarden')
    wash.rod((0.,-.109,0.),(.035,.446,.02),.531,0xd8d3c6,.417,11,False)
    wash.rod((.032,.386,.02),(.068,1.235,-.027),.412,0xdedbcc,.359,11,False)
    # The seasonal leaf clusters sit on the plane model's seed-bearing twigs.
    sprigs=m.batches.get(('planeOufang','solid','','',0))
    if sprigs:
        buds=Random(1518)
        for i in range(len(sprigs.c)//4):
            if bytes(sprigs.c[i*4:i*4+3])!=b'\xa1\x5f\x29':continue
            x,y,z=sprigs.p[3*i:3*i+3]
            for j in range(3):
                yaw=buds.random()*tau
                dx,dz=cos(yaw),sin(yaw)
                span=buds.uniform(.089,.18)
                wash.tri((x,y,z),(x+dx*span+.051*dz,y-.086,z+dz*span-.051*dx),
                         (x+dx*span-.052*dz,y-.053,z+dz*span+.052*dx),
                         buds.choice((0x885533,0xaf6438,0xc3833d,0xb78540)))
    for j,(u,d,size) in enumerate(((-9.45,22.3,1.05),(-3.25,22.5,1.08),
                   (5.23,22.53,1.15),(11.27,22.47,1.22),(16.84,22.61,1.14),
                   (21.48,22.53,1.16),(25.2,22.63,1.07),(-10.34,69.38,.96),
                   (-2.5,69.72,1.13),(2.81,69.53,1.13),(12.64,69.36,1.18),
                   (18.6,69.55,1.05),(23.82,69.5,1.06),(-20.25,36.99,.88),
                   (-15.01,58.13,.87),(29.71,30.81,.89))):
        yaw=YAW+rng.uniform(-pi,pi)
        high=size*rng.uniform(1.,1.18)
        for key in ('planeOufang','planeGarden'):
            m.place(key,*point(u,d,.012),yaw,size,high,size)
        tree(u,d,.367*size)
    for u,d,s in ((28.16,32.49,.83),(28.14,36.88,1.),(28.43,41.1,1.17),
                  (28.32,46.13,1.),(28.25,50.62,.96),(28.2,60.02,.93),
                  (-19.42,42.,.93),(-19.03,50.37,1.28),(-17.91,56.81,1.12),
                  (-18.15,29.56,.86),(-15.08,22.57,.88)):
        m.place('osmanthus',*point(u,d,0.),rng.random()*tau,s)
        tree(u,d,.152*s)
    for u,a,z,sy in ((27.91,31.,51.5,1.7),(-13.39,33.2,44.11,.73),
                     (-19.74,39.51,52.46,1.28),(28.02,59.19,64.43,.69)):
        for i in range(round(2.4*(z-a))):
            m.place('shrub',*point(u+rng.uniform(-.36,.36),rng.uniform(a,z),.032),
                    rng.random()*tau,.81,sy*rng.uniform(.67,1.08),.94,
                    rng.choice((0x869353,0xa0a367,0x88a275)))
    turf.floor(rect(-25.1,-23.87,38.88,55.32),.046,0x789856,2.84)
    for d in (40.88,44.77,49.02,53.18):
        b.rod(point(-24.46,d,.04),point(-24.21,d,.16),.098,0x4c4540,.088,9)
        b.rod(point(-24.25,d,.15),point(-24.19,d,.18),.079,0xc7b596,.078,9)
    # Small black garden lantern in the north lawn and a bed of broad
    # banana leaves at the end of the screen.
    u,d=-20.43,31.98
    b.cube(*point(u,d,1.41),.131,2.85,.132,0x32363c,YAW)
    b.cube(*point(u,d,3.376),.316,1.131,.316,0x353943,YAW)
    for i in range(4):
        x,z=cos(i*pi/2),sin(i*pi/2)
        for j in range(-2,3):
            b.cube(*point(u+x*.162+z*.047*j,d+z*.162-x*.047*j,3.39),
                   .017,1.019,.025,0xb8b1a2,YAW+i*pi/2)
    _block(data,rect(u-.107,u+.107,d-.11,d+.11),3.94,-.02)
    for i in range(17):
        angle=tau*i/17
        dx,dz=cos(angle),sin(angle)
        length=rng.uniform(1.26,2.35)
        height=rng.uniform(1.62,3.74)
        tone=rng.choice((0x435838,0x6a784e,0x4c6945))
        def blade(t,w=0):
            side=w*sin(t*pi)*.29
            return point(-24.21-abs(dx)*length*t-dz*side,45.24+dz*length*t+dx*side,
                         height*(1.-(1.-t*1.36)**2)-.05*abs(w))
        for j in range(6):
            a,c=j/6,(j+1)/6
            b.rod(blade(a),blade(c),.022,0x7c8750,.017,5,False)
            if j:
                for side in (-1,1):
                    b.quad(blade(a),blade(c),blade(c,side),blade(a,side),
                           tint(tone,1.+.09*side))



def bake(m,data,drive):
    pond,=(Polygon(p) for p in data['water'] if Polygon(p).contains(Point(-2000.5,143.06)))
    if not 1510.<pond.area<1550.:
        raise ValueError('Recheck the Oufang Garden shoreline before rebuilding the boardwalk')
    _fences(m)
    _banks(m,data)
    _deck(m,data,BRIDGE,1.21)
    _deck(m,data,PIER,1.06,True)
    _pavilion(m,data)
    _garden_walls(m,data)
    _rockery(m,data)
    _garden(m,data,drive,pond)
    # Keep the extra footways out of waterside.layout's original landings
    # and the surface-road generator. They join the graph in navigation.bake.
    def walk(width,name,points):
        return [width,'','footway',[list(plan(*v)) for v in points],name]
    # Keep navigation vertices clear of the step edge, including when
    # the road graph and deck caps round to opposite sides in float32.
    data['lotusPaths']=[
        walk(1.97,'lotus-north',[(NORTH,75.04),(NORTH,BRIDGE[0][1]-.28),
                                 (NORTH,BRIDGE[1][1]+.28),(NORTH,13.2)]),
        walk(1.72,'lotus-pier',[(30.1,73.8),(30.1,55.6),(PIER[0][0]-.28,55.6),*PIER[1:]])]
    print('Oufang Garden: two timber paths on',round(pond.area,1),'m2 of mapped water')
