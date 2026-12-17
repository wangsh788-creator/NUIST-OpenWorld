"""Wenda, NW of Wende. In this frame +u points to the east campus.
Dimensions are a photo-based reconstruction. Geometry and locomotion share
each station and each approach plane. Pancheng Xinjie stays on its own deck.
"""
from math import cos, sin, pi, ceil, hypot, atan2
from random import Random

from shapely.geometry import Polygon, LineString, Point, box
from shapely.ops import unary_union
from shapely.affinity import affine_transform

from geometry import pair, xz, lines
from source_map import points
import cedar_island

WEST, EAST = points('1498513299')
X, Z = ((a+b)*.5 for a,b in zip(WEST, EAST))
A = atan2(EAST[1]-WEST[1], EAST[0]-WEST[0])
HALF = hypot(EAST[1]-WEST[1], EAST[0]-WEST[0])*.5
END, WIDTH = HALF+33., 12.5
# End the cut on the same contact surface (.055) as the adjoining roadway.
HIGH, LOW = .029, -4.94
# The lowest point is the Wende approach. The old ramp dipped twice.
PROFILE = [(-END,HIGH),(-52.,.009),(-50.,-.085),(-48.,-.266),(-46.,-.514),
           (-44.,-.797),(-30.,-2.925),(-27.,-3.359),(-25.,-3.62),(-23.,-3.827),
           (-HALF,-3.994),(-18.,-4.105),(-13.,-4.207),(0.,-4.416),
           (HALF,-4.685),(35.,-4.923),(48.,-4.936),(END,LOW)]


def world(u,v):
    return xz(X,Z,A,u,v)


def local(x,z):
    x-=X
    z-=Z
    return x*cos(A)+z*sin(A), z*cos(A)-x*sin(A)


def transform(shape):
    return affine_transform(shape,[cos(A),-sin(A),sin(A),cos(A),X,Z])


def level(u):
    for (a,h),(b,k) in zip(PROFILE,PROFILE[1:]):
        if u<=b:
            return h+(k-h)*max(0.,(u-a)/(b-a))
    return LOW


# Graded arms of the Wende junction. (west, north, east, south, h00, du, dv)
# Each piece is a plane, not an axis-aligned step or a separate upper deck.
PADS=[]
def along(u0,u1,v0,v1,h0,h1):
    PADS.append((u0,v0,u1,v1,h0,(h1-h0)/(u1-u0),0.))
def across(u0,u1,v0,v1,h0,h1):
    PADS.append((u0,v0,u1,v1,h0,0.,(h1-h0)/(v1-v0)))

# Northern lane by Huiyuan 11 and the narrower path between two rows of trees.
SPUR_GRADE=[(21.5,HIGH),(23.5,-.196),(45.,-4.548),(48.,level(48)),(END,LOW)]
for (u,h),(s,k) in zip(SPUR_GRADE,SPUR_GRADE[1:]):
    along(u,s,-24.75,-12.5,h,k)
along(END,69.,-24.75,12.5,LOW,LOW)
# East avenue, including the northbound junction with 682188155.
for u,s,h,k in [(69.,72.,LOW,-4.791),(72.,83.,-4.791,-3.88),
                (83.,88.,-3.88,-3.702),(88.,104.,-3.702,-3.702),
                (104.,109.,-3.702,-3.442),(109.,143.,-3.442,-.209),(143.,148.,-.209,HIGH)]:
    along(u,s,-14.9,8.4,h,k)
across(88.,104.,-66.,-62.,HIGH,-.156)
across(88.,104.,-62.,-19.,-.156,-3.524)
across(88.,104.,-19.,-14.9,-3.524,-3.702)
# The road that leads south to Wenchang merges beside the crossing.
for u,s in [(35.,48.),(48.,END),(END,69.)]:
    along(u,s,12.5,23.,level(u),level(s))
# Less than 2 cm crossfall at the foot of the southern approach.
across(35.,60.,23.,26.,LOW,LOW)
across(35.,60.,26.,31.,LOW,-4.701)
across(35.,60.,31.,83.,-4.701,-.206)
across(35.,60.,83.,88.,-.206,HIGH)


def elevation(u,v):
    if abs(u)<=END+.0001 and abs(v)<=WIDTH+.0001:
        return level(u)
    for l,n,r,s,h,du,dv in PADS:
        if l-.0001<=u<=r+.0001 and n-.0001<=v<=s+.0001:
            return h+du*(u-l)+dv*(v-n)
    return None


for j in range(29):
    step=69.+.336*j
    h=LOW+(HIGH-LOW)*(j+1)/29
    along(step,69.+.336*(j+1),-24.75,-22.14,h,h)
APRON=unary_union([box(*pad[:4]) for pad in PADS])
EXCAVATION=transform(APRON)
# Keep the old planted buffer. A global change to the vegetation generator
# would reassign tree IDs and corrupt the meaning of saved damage elsewhere.
PAINT_CUT=EXCAVATION.buffer(.094,join_style=2)
SIDE_ROUTE=[(59.8,-6.75),(56.6,-10.42),(53.8,-12.84),(50.4,-14.43),(45.6,-14.85),
            (37.,-14.85),(27.,-14.85),(23.6,-15.53),(20.5,-17.31),(18.95,-21.4)]


def strike(batch,path,height,width,colour):
    """Clip only the stock markings that were painted on the old flat ground."""
    line=LineString(path)
    if colour==0xe8b35d and line.intersects(cedar_island.PAINT_CUT):
        line=line.difference(cedar_island.PAINT_CUT)
        for part in lines(line):
            batch.stroke(list(part.coords),height,width,colour)
        return
    if not line.intersects(PAINT_CUT):
        batch.stroke(path,height,width,colour)
        return
    for part in lines(line.difference(PAINT_CUT)):
        batch.stroke(list(part.coords),height,width,colour)


def outline(shape):
    return [[round(x,4),round(z,4)] for x,z in list(shape.exterior.coords)[:-1]]


def p(u,v,h):
    return pair(world(u,v),h)


def mapped(batch,shape,h,du,dv,colour,scale):
    if shape.is_empty:
        return
    batch.floor(transform(shape),h,colour,scale,lambda x,z: sum(a*b for a,b in zip(local(x,z),(du,dv))))


def bake(city):
    m=city.m
    data=city.D
    index=len(data['tunnels'])
    data['tunnels'].append([round(X,4),round(Z,4),round(A,7),round(HALF,4),33.,WIDTH,-LOW])
    data.setdefault('profiles',[]).append(dict(index=index,type='avenue',
        samples=[[round(a,6) for a in (u,*world(u,0),A,h)] for u,h in PROFILE],
        aprons=[[round(a,7) for a in pad] for pad in PADS]))
    city.tunholes.append(city.rectangle(X,Z,2*END,2*WIDTH,A))
    city.tunTop.append(city.rectangle(X,Z,2*HALF,2*WIDTH+.5,A))
    _bridge(city)
    _surface(m)



def _bridge(city):
    m=city.m
    solid=m.at(X,Z)
    metal=m.at(X,Z,'metal')
    glow=m.at(X,Z,'glow')
    # The roof soffit slopes only at the drip lip, with a recessed light on
    # each side. Keep over 3.2 m clear at the high end for the campus shuttle.
    solid.cube(X,-.26,Z,2*HALF,.58,2*WIDTH+.28,0x9b9f9e,A,True)
    for u in range(-18,19,4):
        x,z=world(u,0.)
        solid.cube(x,-.58,z,.23,.122,2*WIDTH,0x808687,A,True)
        for v in (-7.78,7.78):
            x,z=world(u+.29,v)
            solid.cube(x,-.61,z,1.98,.12,.54,0x555c60,A,True)
            glow.cube(x,-.68,z,1.82,.045,.382,0xffefd0,A,True)
    for side in (-1,1):
        u=side*HALF
        x,z=world(u,0.)
        solid.cube(x,-.31,z,.55,.752,2*WIDTH+.62,0xa6acab,A,True)
        solid.cube(*p(u+.284*side,0.,-.573),.064,.096,2*WIDTH+.66,0x676e70,A,True)
        # Vertical bars and parallel tubes behind the long navy inscription.
        for v in range(-61,62):
            metal.cube(*p(u,.206*v,.647),.096,1.32,.053,0x6b8090,A,True)
        for y in (.122,1.25,1.38):
            metal.cube(*p(u,0.,y),.16,.084,25.61,0x627988,A,True)
        for h in (.23,.53,.83):
            metal.rod(p(u-side*.21,-13.9,h),p(u-side*.21,13.9,h),.112,0x72818a,sides=8)
        text='全面推进一流特色研究型大学建设' if side>0 else '南京信息工程大学'
        w=15.32 if side>0 else 8.45
        solid.cube(*p(u+.192*side,0.,.46),.129,1.116,w+.13,0x2f465c,A,True)
        city.sign(text,*p(u+.263*side,0.,.46),w,1.06,A-side*pi/2,'road')
        for v in (-11.62,11.62):
            solid.cube(*p(u,v,-2.304),.86,4.81,.84,0x9ca3a1,A,True)
            for h in (-2.14,-1.89):
                solid.cube(*p(u+.44*side,v,h),.033,.139,.836,0xe8d8a3,A,True)
            for y in (-.8,-.45,-.10):
                solid.cube(*p(u,v,y),1.01,.098,1.08,0x838b8a,A,True)


def _surface(m):
    asphalt=m.at(X,Z,'asphalt')
    pavement=m.at(X,Z,'paving')
    paint=m.at(X,Z,'paint')
    stone=m.at(X,Z)
    for (a,h),(b,k) in zip(PROFILE,PROFILE[1:]):
        covered=abs((a+b)*.5)<HALF
        def ribbon(dest,r0,r1,r2,r3,y,colour,tile):
            dest.quad(p(a,r0,h+y),p(a,r1,h+y),p(b,r3,k+y),p(b,r2,k+y),
                      colour,(a/tile,r0/tile,a/tile,r1/tile,b/tile,r3/tile,b/tile,r2/tile))
        # Match the slightly skew approach centre at both shoulders.
        def center(u):
            return -.062*max(0.,u-HALF)+.00427*max(0.,-u-HALF)
        l,r=center(a),center(b)
        ribbon(asphalt,-WIDTH,WIDTH,-WIDTH,WIDTH,0.,0x999ea2 if covered else 0xe8e8e6,7.8)
        ribbon(paint,l-.061,l+.061,r-.061,r+.061,.016,0xe4b357,1.)
        for side in (-1,1):
            offset=side*4.19
            ribbon(paint,l+offset-.055,l+offset+.055,r+offset-.055,r+offset+.055,.017,0xe8e8d9,1.)
            v,w=l+side*6.09,r+side*6.09
            # The footpath flares into the side streets. Keep the crossing
            # flush there, including the opening for the smaller right fork.
            exposed=a>= (48. if side<0 else 35.)
            if exposed:
                if a==(48. if side<0 else 35.):
                    lo,hi=sorted((v,side*WIDTH))
                    pavement.quad(p(a,lo,h+.084),p(a,hi,h+.084),p(a+1.07,hi,level(a+1.07)+.006),
                                  p(a+1.07,lo,level(a+1.07)+.006),0xd5d2c8,
                                  (a/4.5,lo/4.5,a/4.5,hi/4.5,(a+1.07)/4.5,hi/4.5,(a+1.07)/4.5,lo/4.5))
                    for q in (lo,hi):
                        face=[p(a,q,h-.002),p(a,q,h+.084),p(a+1.07,q,level(a+1.07)+.006)]
                        stone.tri(*face,0x939389)
                        stone.tri(*face[::-1],0x939389)
                continue
            ribbon(pavement,*sorted((v,side*WIDTH)),*sorted((w,side*WIDTH)),.084,
                   0x999fa3 if covered else 0xe0dcd2,4.5)
            stone.quad(p(a,v,h-.02),p(a,v,h+.085),p(b,w,k+.085),p(b,w,k-.02),0x91918c)
            ribbon(stone,*sorted((v,v+side*.185)),*sorted((w,w+side*.185)),.087,0xc1bfb3,1.)
    # Westbound zebra immediately beyond the Wende junction.
    for j in range(-7,8):
        v=j*.803
        a,b=48.55,52.59
        paint.quad(p(a,v-1.98-.216,level(a)+.019),p(a,v-1.98+.216,level(a)+.019),
                   p(b,v-1.98+.216,level(b)+.019),p(b,v-1.98-.216,level(b)+.019),0xf0efdf)
    # Walks, verge and curb paint for the three open approaches.
    spur=LineString(SIDE_ROUTE).buffer(1.164,quad_segs=6)
    lane=LineString([(14.,-27.4),(15.08,-24.76),(18.95,-21.4),(24.41,-20.1),
                     (48.83,-20.63),(54.65,-19.77),(58.5,-16.36),(60.37,-11.38),(61.12,-2.38)])
    main=LineString([(END,-2.05),(61.12,-2.38),(95.81,-4.55),(115.48,-3.93),(149.,-3.86)])
    south=LineString([(48.,89.),(44.88,59.03),(44.76,33.26),(46.67,23.45),(50.05,18.89),
                      (57.1,14.88),(60.16,9.38),(61.12,-2.38)])
    north=LineString([(92.95,-68.),(93.12,-58.88),(94.33,-34.26),(95.81,-4.55)])
    paved=unary_union([centre.buffer(w,quad_segs=4) for centre,w in
                       [(main,6.08),(lane,3.105),(south,3.31),(north,3.75)]])
    boundary=paved.buffer(-.44).boundary.buffer(.055)
    median=main.buffer(.062,cap_style=2)
    for l,n,r,s,h,du,dv in PADS:
        tile=box(l,n,r,s)
        h-=du*l+dv*n
        for dest,shape,y,colour,size in [
            (pavement,tile,-.012,0xd2d2c9,4.9),(asphalt,tile.intersection(paved),0.,0xe8e8e6,7.8),
            (paint,tile.intersection(boundary),.015,0xe9e7da,1.),
            (paint,tile.intersection(median),.018,0xe4b357,1.),
            (pavement,tile.intersection(spur),.024,0xeae2cf,3.2)]:
            mapped(dest,shape,h+y,du,dv,colour,size)

def _edges(m,data):
    """Cap only exposed changes of level. The northern and southern openings
    are real gaps in the retaining walls as well as in the collision outline.
    """
    stone=m.at(X,Z,'cement')
    metal=m.at(X,Z,'metal')
    solid=m.at(X,Z)
    blocks=data.setdefault('siteSolids',[])

    def edge(a,b,h,k,cap,railing=True):
        length=hypot(b[0]-a[0],b[1]-a[1])
        if length<.03:
            return
        bottom=min(h,k)-.14
        tip=cap+.925 if railing else cap
        if railing:
            blocks.append([outline(LineString([world(*a),world(*b)]).buffer(.115,cap_style=3)),round(tip,3),round(bottom,3)])
        f=[p(*a,h-.125),p(*a,cap),p(*b,cap),p(*b,k-.125)]
        for face in (f,f[::-1]):
            stone.quad(*face,0x9ba19d,(0,0,0,(cap-h)/3,length/3,(cap-k)/3,length/3,0))
        if not railing:
            return
        mid=((a[0]+b[0])*.5,(a[1]+b[1])*.5)
        angle=A+atan2(b[1]-a[1],b[0]-a[0])
        solid.cube(*p(*mid,cap),length+.016,.104,.239,0xb4b4aa,angle,True)
        for y,r in ((.31,.023),(.82,.035)):
            metal.rod(p(*a,cap+y),p(*b,cap+y),r,0x6a7c83,sides=6)
        count=ceil(length/1.83)
        for j in range(count):
            u,v=(q+(r-q)*j/count for q,r in zip(a,b))
            metal.rod(p(u,v,cap),p(u,v,cap+.858),.038,0x5d7077,sides=5)

    # Follow the outer boundary, including the grade breaks of each arm.
    cut=box(-END,-WIDTH,END,WIDTH)
    ring=list(APRON.union(cut).exterior.coords)
    for a,b in zip(ring,ring[1:]):
        u,v=(.5*(k+l) for k,l in zip(a,b))
        if abs(u)<=END+.0001 and abs(v)<=WIDTH+.0001:
            continue
        if abs(u-SPUR_GRADE[0][0])<.001 or (69.01<u<78.76 and -24.751<v<-22.139):
            continue
        if abs(u-69.)<.001 and -24.75<v<-14.9:
            # Exclude only the first tread of the side access flight.
            edge((69.,-22.14),(69.,-14.9),LOW,LOW,.108)
            continue
        h,k=elevation(*a),elevation(*b)
        if min(h,k)<-.001:
            edge(a,b,h,k,.108)
    for side in (-1,1):
        v=WIDTH*side
        for (a,h),(b,k) in zip(PROFILE,PROFILE[1:]):
            if a>=(48. if side<0 else 35.):
                continue
            covered=abs(.5*(a+b))<HALF
            if side<0 and a>=HALF:
                continue
            edge((a,v),(b,v),h,k,-.34 if covered else .108,not covered)
    # The planted divider rises with the side path. Start with a low rounded
    # nosing at the crossing and expose progressively more stone at the bridge.
    knots=[(HALF,HIGH),*SPUR_GRADE[:-1]]
    rng=Random(167)
    for (a,h),(b,k) in zip(knots,knots[1:]):
        steps=ceil((b-a)/.87)
        for j in range(steps):
            u=a+(b-a)*j/steps
            v=a+(b-a)*(j+1)/steps
            left=h+(k-h)*j/steps+.205
            right=h+(k-h)*(j+1)/steps+.205
            low=min(level(u),level(v))-.112
            blocks.append([outline(transform(box(u,-12.745,v,-12.241))),max(left,right)+.51,low])
            for lateral in (-12.711,-12.289):
                face=[p(u,lateral,low),p(u,lateral,left),p(v,lateral,right),p(v,lateral,low)]
                if lateral> -12.5:
                    face.reverse()
                stone.quad(*face,0xa7a89d,(0.,0.,0.,(left-low)/3.,(v-u)/3.,(right-low)/3.,(v-u)/3.,0.))
            solid.quad(p(u,-12.716,left),p(u,-12.284,left),p(v,-12.284,right),
                       p(v,-12.716,right),0xbebdae)
            for lateral in (-12.719,-12.281):
                metal.rod(p(u,lateral,left),p(v,lateral,right),.054,0x737467,sides=6)
            if u<42.:
                for dy,radius in ((.24,.018),(.72,.038)):
                    metal.rod(p(u,-12.5,left+dy),p(v,-12.5,right+dy),radius,0x6e7d78,sides=6)
                if j%2==0:
                    metal.rod(p(u,-12.5,left),p(u,-12.5,left+.73),.038,0x6e7d78,sides=5)
            for lateral,base in [(-12.5,(left+right)*.5),(-11.91,level(u)+.063)]:
                scale=rng.uniform(.71,1.02)
                m.place('shrub',*p((u+v)*.5,lateral,base),A+rng.uniform(-.22,.22),
                        scale*.75,scale*.92,.455,rng.choice((0xb3c581,0x98ba78,0xbcda9b)))
        solid.cube(*p(b,-12.5,k+.022),.047,.369,.46,0x959988,A,True)
    # Preserve the existing entrance and upper landing at Huiyuan 11.
    # A 2.6 m wide flight along the wall reaches the lowered service lane.
    paving=m.at(X,Z,'slabs')
    paving.floor(transform(box(20.,-27.32,80.8,-24.75)),.036,0xd1cfc4,3.2)
    for j in range(29):
        a=69.+j*.336
        b=a+.336
        h=LOW+(HIGH-LOW)*(j+1)/29
        solid.cube(*p((a+b)*.5,-23.445,h-.122),.336,.244,2.61,0xb3b3a8,A,True)
        solid.cube(*p(a+.036,-23.445,h+.009),.072,.017,2.56,0xdcd5b8,A,True)
        for v in (-24.69,-22.2):
            if j%4==0:
                metal.rod(p(a,v,h),p(a,v,h+.962),.037,0x5c7379,sides=6)
    for v in (-24.69,-22.2):
        metal.rod(p(69.,v,LOW+1.115),p(78.744,v,HIGH+.953),.05,0x5c7379)
        edge((69.,v),(78.744,v),LOW,LOW,.082,False)
        blocks.append([outline(transform(box(69.,v-.073,78.744,v+.073))),1.04,LOW-.1])
    # Graded side walls at the mouths, below the camera envelope.
    for u in (-HALF,HALF):
        for v in (-11.62,11.62):
            blocks.append([outline(transform(box(u-.44,v-.43,u+.44,v+.43))),-.04,-4.997])


def _fixtures(m,data):
    """Keep the existing transform/collider indices. Local plants and poles
    have their actual base heights on the lowered streets.
    """
    rng=Random(2290)
    trees,lamps=data['trees'],data['lamps']
    # Move specimens out of the footway strip and away from the zebra mouth.
    changes=[((26.02,-13.58),(25.45,-16.55)),((29.33,-13.66),(29.87,-16.55)),
             ((34.92,-12.99),(35.64,-16.55)),((43.79,-13.54),(43.23,-16.55)),
             ((51.57,-13.89),(50.4,-16.68)),((53.39,-26.27),(47.84,-27.19)),
             ((43.5,-26.96),(41.47,-27.17)),((55.82,-8.91),(53.94,-9.08)),
             ((56.68,4.75),(56.68,5.92))]
    changes=[(world(*a),world(*b)) for a,b in changes]
    def move(x,z):
        for a,b in changes:
            if hypot(x-a[0],z-a[1])<.045:
                return b
        return x,z
    def seat(x,z):
        u,v=local(x,z)
        if abs(u)<HALF and abs(v)<=WIDTH:
            return 0.
        h=elevation(u,v)
        if h is None:
            return 0.
        if abs(u)<=END and abs(v)<=WIDTH:
            c=-.062*max(0.,u-HALF)
            if abs(v-c)>6.15 and u<(48. if v<0 else 35.):
                h+=.084
        return round(h,4)
    for name,rows in m.instances.items():
        if name not in ('plane0','plane1','osmanthus','lamp','bin','shrub','bench'):
            continue
        for row in rows:
            x,z=row[0],row[2]
            if not (-1857.<x<-1625. and 115.<z<300.):
                continue
            row[0],row[2]=move(x,z)
            row[1]=round(row[1]+seat(row[0],row[2]),4)
    for rows in (trees,lamps):
        for row in rows:
            if -1857.<row[0]<-1625. and 115.<row[1]<300.:
                row[:2]=[round(t,3) for t in move(*row[:2])]
    # New trees are appended so all existing cylinder indices remain stable.
    # They grow from individual soil wells level with the stone pavements.
    for u,side in [(24.,-1),(31.4,-1),(39.2,-1),(46.,-1),
                   (24.,1),(31.,1),(38.8,1),(45.2,1)]:
        v=side*8.18-.062*(u-HALF)
        h=seat(*world(u,v))
        x,z=world(u,v)
        size=rng.uniform(1.16,1.41)
        m.place('plane1' if side<0 else 'plane0',x,h,z,rng.uniform(-pi,pi),
                size*1.1,size,size*1.1,0xc0dda5 if side<0 else 0xcddb9f)
        trees.append([round(x,3),round(z,3),round(.25*size,3)])
        wall=m.at(x,z)
        wall.cube(x,h+.015,z,1.56,.067,1.52,0x605846,A,True)
        for z1 in (-.78,.78):
            wall.cube(*p(u,v+z1,h+.079),1.72,.104,.103,0xb0aea0,A,True)
            wall.cube(*p(u+z1,v,h+.079),.103,.104,1.51,0xb0aea0,A,True)
    for u in range(26,48,2):
        v=-16.56
        h=elevation(u,v)
        m.place('shrub',*p(u,v,h),rng.random()*pi,.74,.46,.33,0x8eae64)
    for key,rows in [('trees',trees),('lamps',lamps)]:
        bases={}
        for idx,(x,z,*_) in enumerate(rows):
            if -1857.<x<-1625. and 115.<z<300.:
                h=seat(x,z)
                if abs(h)>.002:
                    bases[str(idx)]=h
        data.setdefault('fixtureBases',{})[key]=bases


def _banners(m,data):
    solid=m.at(X,Z)
    metal=m.at(X,Z,'metal')
    for u,v in [(46.9,-8.76),(33.89,7.11)]:
        h=level(u)+.095
        x,z=world(u,v)
        metal.rod(p(u,v,h),p(u,v,h+6.17),.079,0x364047,.044,8)
        data['siteSolids'].append([outline(Point(x,z).buffer(.093,quad_segs=3)),h+6.17,h-.03])
        for y in (2.785,5.21):
            metal.rod(p(u,v-.923,h+y),p(u,v+.923,h+y),.025,0x5d6b79,sides=5)
        for s in (-1,1):
            middle=v+s*.456
            solid.cube(*p(u,middle,h+4.),.045,2.39,.798,0x193251,A,True)
            for row,y in enumerate((3.08,3.12,3.159,4.66,4.7)):
                solid.cube(*p(u+.029,middle,h+y),.008,.018,.68-.083*row,0x7799aa,A,True)
            metal.rod(p(u+.024,middle,h+4.94),p(u+.036,middle,h+4.94),.113,0xbed0d0,sides=16)
            metal.rod(p(u+.037,middle,h+4.94),p(u+.041,middle,h+4.94),.085,0x234665,sides=16)
            for i in range(8):
                angle=i*pi/4
                metal.rod(p(u+.045,middle,h+4.94),
                          p(u+.045,middle+.069*cos(angle),h+4.94+.069*sin(angle)),
                          .007,0xc8d3cd,sides=4)
            columns='加快高水平|科技自立自强|引领发展新质生产力' if s>0 else '踔厉奋发创一流|助力中国式现代化建设'
            x,z=world(u+.025,middle)
            data['signs'].append([columns,round(x,4),round(h+3.914,4),round(z,4),.724,1.42,
                                  round(A-pi/2,6),'wenda',''])


def finish(m,data,drive):
    _fixtures(m,data)
    _edges(m,data)
    _banners(m,data)
    data['roads'].append([2.3,'','footway',[[round(k,3) for k in world(*q)] for q in SIDE_ROUTE],
                          'wenda-north-walk'])
    cedar_island.bake(m,data,drive)
