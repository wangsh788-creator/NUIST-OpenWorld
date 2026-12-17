"""Waterfront furniture for the existing campus survey. Coordinates in metres.

The rail follows the exposed edge after cutting the actual bridge and path
footprints out of each water polygon. A branch therefore gets a junction
instead of two unrelated barriers projecting across each other's entrances.
"""
import math
from shapely import line_merge
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union
from geometry import lines, rings, xz

PATHS={'footway','path','steps','cycleway','pedestrian'}

def gate_apron(data):
    # Fan the riverside walk out into the existing inspection and turning
    # space. Use the surveyed route itself as the centre of each section.
    axis=next((LineString(p) for w,n,k,p,i in data['roads'] if i=='1057158539'),None)
    if axis is None:return Polygon()
    anchor=axis.project(Point(-1174.4,407.9))
    left=[];right=[]
    for delta,r in ((-4.88,3.21),(-1.28,3.21),(3.44,3.22),(11.65,1.35)):
        s=anchor+delta
        q=axis.interpolate(s);a=axis.interpolate(s-.5);b=axis.interpolate(s+.5)
        angle=math.atan2(b.y-a.y,b.x-a.x)
        left.append(xz(q.x,q.y,angle,0.,r))
        right.append(xz(q.x,q.y,angle,0.,-r))
    return Polygon(left+right[::-1])

def deck_geometry(data,wet):
    drive=[];walk=[gate_apron(data).buffer(-.071)];edges=[];crossings=[]
    for width,_,kind,points,ident in data['roads']:
        axis=LineString(points)
        if axis.distance(wet)>width*.5+9.:continue
        walking=kind in PATHS
        radius=width*.5
        road=axis.buffer(radius,quad_segs=4)
        if walking:walk.append(road.buffer(-.071,quad_segs=3))
        else:drive.append(road.buffer(2.018,quad_segs=3))
        edges.append(axis.buffer(radius-.257 if walking else radius+.49,quad_segs=4))
        if axis.intersection(wet).length>.5:crossings.append(road.buffer(13.,quad_segs=4))
    return tuple(unary_union(v) for v in (drive,walk,edges,crossings))

def narrow_medians(wet,drive):
    # Two carriageways on the same crossing leave a slit just half a metre
    # wide. Give them a shared median instead of trapping a swimmer between
    # two long, opposing railings.
    return [part.buffer(.46,join_style=2) for part in rings(wet.difference(drive))
            if .5<part.area<28. and part.buffer(-.68).is_empty and part.boundary.intersection(drive).length>12.]

def reserves(data):
    # Keep the canal checkpoint, its officer and the existing gate 4 landing
    # open. The bay is 72 m upstream, aligned with the riverside walk.
    pads=[Point(-1174.4,407.9).buffer(5.52),Point(-1171.375,410.999).buffer(3.21),
          Point(-1169.8,383.9).buffer(5.15),Point(-1244.932,393.391).buffer(2.76),
          Point(-1245.51,396.437).buffer(2.38)]
    for x,z,angle,half,ramp,width,_ in data['tunnels']:
        pads.append(Polygon([xz(x,z,angle,u*(half+ramp+3.),v*(width+2.5))
                             for u,v in ((1,1),(-1,1),(-1,-1),(1,-1))]))
    for name,x,z,kind,_ in data['pois']:
        if kind in ('gate','tunnel'):pads.append(Point(x,z).buffer(8.))
    return unary_union(pads)

def landings(pond,region,deck,nogo):
    """Accessible breaks in each reach. Keep the long-established swim route."""
    dryedge=pond.boundary.intersection(region).difference(deck.buffer(4.4)).difference(nogo.buffer(4.1))
    possible=[]
    bank=pond.exterior
    for segment in lines(dryedge):
        if segment.length<5.:continue
        for j in range(1+int(segment.length/4.)):
            t=2.25+(segment.length-4.5)*j/max(1,int(segment.length/4.))
            q=segment.interpolate(t)
            p=bank.project(q)
            a=bank.interpolate((p-1.71)%bank.length)
            b=bank.interpolate((p+1.71)%bank.length)
            if a.distance(b)<3.41:continue
            angle=math.atan2(b.y-a.y,b.x-a.x)
            if not pond.contains(Point(xz(q.x,q.y,angle,0.,-1.))):angle+=math.pi
            sample=lambda r:Point(xz(q.x,q.y,angle,0.,r))
            if not pond.contains(sample(-4.)) or pond.contains(sample(3.)):continue
            possible.append((q,angle,2.12))
    result=[]
    if pond.contains(Point(-2393.,223.)):
        p=Point(-2393.,175.86)
        result.append((p,math.pi,3.95))
    for reach in sorted(rings(pond.difference(deck)),key=lambda p:-p.area):
        if reach.area<18. or not reach.intersects(region):continue
        available=[c for c in possible if reach.distance(c[0])<.01]
        chosen=[c for c in result if reach.distance(c[0])<.01]
        target=max(1,math.ceil(dryedge.intersection(reach.buffer(.03)).length/163.))
        if not chosen and available:
            start=min(available,key=lambda c:c[0].distance(reach.centroid))
            result.append(start);chosen.append(start)
        while len(chosen)<target and available and chosen:
            def separation(item):return min(item[0].distance(site[0]) for site in chosen)
            next_one=max(available,key=separation)
            if separation(next_one)<31.:break
            result.append(next_one);chosen.append(next_one)
    return result

def layout(data):
    ponds=[Polygon(p).buffer(0) for p in data['water']]
    wet=unary_union(ponds)
    core=unary_union([Polygon(p).buffer(0) for p in data['campus']])
    drive,walk,travel,cross=deck_geometry(data,wet)
    medians=narrow_medians(wet,drive)
    drive=unary_union([drive,*medians])
    deck=drive.union(walk)
    region=core.buffer(76.).union(cross)
    nogo=reserves(data)
    # This surveyed footbridge sits on a short strip of solid ground between
    # the two mapped ends of the west canal. Return the rails to both banks.
    link=next((LineString(p) for w,n,k,p,i in data['roads'] if i=='971606031'),None)
    rails=[];ports=[]
    for pond in ponds:
        if not pond.intersects(region):continue
        margin=pond.buffer(.181,join_style=2,mitre_limit=1.43)
        if link and pond.distance(link)<6.:
            lobby=link.buffer(7.,cap_style=2)
            for side in (-1,1):
                part=link.buffer(side*7.,single_sided=True).intersection(lobby)
                if part.intersection(pond).area>2.:margin=margin.union(part.intersection(pond.buffer(5.85)))
        wetedge=margin.difference(deck)
        # Suppress sub-foot slivers between an embankment and parallel path.
        wetedge=wetedge.buffer(-.27,join_style=2).buffer(.27,join_style=2)
        gaps=landings(pond,region,deck,nogo)
        ports.extend(gaps)
        exclusion=unary_union([nogo,travel,*[q.buffer(r) for q,a,r in gaps]])
        shore=wetedge.boundary.intersection(region).difference(exclusion)
        for run in lines(line_merge(shore)):
            if run.length<.93:continue
            pts=list(run.simplify(.051,preserve_topology=True).coords)
            for a,b in zip(pts,pts[1:]):
                length=math.dist(a,b)
                if length<.032:continue
                mid=Point((a[0]+b[0])*.5,(a[1]+b[1])*.5)
                kind=2 if walk.distance(mid)<.114 else 1 if drive.distance(mid)<.114 else 0
                # Limit the area of each rectangle's spatial-index bounds.
                parts=max(1,math.ceil(length/31.))
                def at(t):return [round(x+(y-x)*t/parts,3) for x,y in zip(a,b)]
                for j in range(parts):rails.append([*at(j),*at(j+1),kind])
    if data.get('lotusPaths'):
        import lotus_walk
        lotus_walk.openings(rails)
    return rails,ports,medians

NAMES=('riverBank','riverBridge','riverWalk')
IRON=0x264749
TEAL=0x39615e
BRASS=0xc49c61
STONE=0xc2c4ba
DARK=0x506263

def prototypes(m):
    # Each bay spans two metres in local +X. Only the length scales.
    # Posts are separate so every corner uses one full-width, plumb column.
    for role,name in enumerate(NAMES):
        b=m.prefab(name)
        if role==0:
            b.cube(0,.062,0,2.,.132,.173,0xabae9e,base=True)
            b.cube(0,.134,0,2.,.027,.185,STONE)
            b.rod((-1.,1.098,0),(1.,1.098,0),.042,IRON,sides=8,cap=False)
            for h in (.297,.565,.85):b.cube(0,h,0,2.,.034,.036,TEAL,base=True)
            for x in (-.49,.49):b.cube(x,.676,0,.032,.80,.042,IRON,base=True)
            b.cube(0,.939,0,2.,.023,.029,0x54736c,base=True)
        else:
            # A shallow fascia, never a solid wall across the channel.
            b.cube(0,-.049,0,2.,.229,.191,0x969f9f,base=True)
            b.cube(0,.086,0,2.,.064,.221,0xdbd9ca,base=True)
            b.cube(0,.218,0,2.,.058,.062,DARK,base=True)
            b.cube(0,.981,0,2.,.049,.062,IRON,base=True)
            if role==1:
                # Stone bridge caps and an inset double diamond in the ironwork.
                b.cube(0,1.142,0,2.,.091,.152,0xadb7b5,base=True)
                b.cube(0,1.196,0,2.,.023,.144,0xd4d8cc)
                for x in (-.802,-.612,.612,.802):b.cube(x,.59,0,.036,.755,.038,IRON,base=True)
                for r,col in ((.528,TEAL),(.304,BRASS)):
                    for sign in (-1,1):
                        for y in (-1,1):
                            b.rod((sign*r,.595,0),(0,.595+y*.73*r,0),.026,col,sides=4,cap=False)
                b.rod((0,.595,-.047),(0,.595,.047),.064,BRASS,sides=8)
            else:
                # Timber-capped pedestrian span with a lighter lattice.
                b.cube(0,1.122,0,2.,.048,.098,IRON,base=True)
                b.cube(0,1.169,0,2.,.056,.132,0x986342,base=True)
                b.cube(0,1.202,0,2.,.014,.118,0xb78457)
                for x in (-.745,-.25,.25,.745):
                    s=math.copysign(.137,x)
                    b.rod((x-s,.212,0),(x+s,.986,0),.023,TEAL,sides=5,cap=False)
                b.cube(0,.619,0,2.,.025,.054,0x527d78,base=True)
        post=m.prefab(name+'Post')
        if role==1:
            post.cube(0,.56,0,.156,1.208,.162,STONE,base=True)
            post.cube(0,.124,0,.203,.243,.205,0x98a5a2,base=True)
            post.cube(0,1.09,0,.183,.056,.185,0x7b9092,base=True)
            post.cube(0,1.181,0,.218,.078,.22,0xdad9ca,base=True)
            post.cube(0,.632,0,.084,.557,.166,0x879396,base=True)
        else:
            top=1.108 if role==0 else 1.18
            post.cube(0,top*.5,0,.073,top,.083,IRON,base=True)
            post.cube(0,.171,0,.136,.109,.138,DARK,base=True)
            post.cube(0,.244,0,.092,.046,.098,BRASS,base=True)
            post.cube(0,top-.162,0,.095,.047,.098,0x68938b,base=True)
            post.cube(0,top-.045,0,.094,.079,.105,IRON,base=True)
    pier=m.prefab('riverPier')
    pier.cube(0,.55,0,.173,1.12,.183,0xb1b3a8,base=True)
    pier.cube(0,.105,0,.213,.228,.222,0x758682,base=True)
    pier.cube(0,1.074,0,.202,.049,.207,IRON,base=True)
    pier.cube(0,1.119,0,.224,.044,.221,0xd1d0ba,base=True)
    pier.cube(0,.833,0,.179,.058,.19,BRASS,base=True)
    shore=m.prefab('riverLanding')
    shore.cube(0,.012,.628,2.96,.068,1.32,0xa1aaa3,base=True)
    for j in range(8):shore.cube(0,.051,.075+.155*j,2.93,.016,.142,0xceb798 if j%2 else 0xd3c2a4)
    for x in (-1.27,1.27):
        shore.cube(x,.062,.634,.048,.01,1.257,0xe3b65e)
        for t in (-.183,.183):
            shore.rod((x+t,-.814,-.068),(x+t,.027,-.068),.023,DARK,sides=6)
        for y in (-.193,-.433,-.673):shore.rod((x-.19,y,-.08),(x+.19,y,-.08),.023,0xdac496,sides=6)
    ring=m.prefab('riverBuoy')
    ring.cube(0,.82,.058,.104,.099,.125,DARK,base=True)
    def pt(j):return (.186*math.cos(math.tau*j/24),.77+.186*math.sin(math.tau*j/24),.127)
    for i in range(24):ring.rod(pt(i),pt(i+1),.038,0xf3ede0 if i%6<2 else 0xe97834,sides=6,cap=False)

def bake(m,data):
    rails,ports,medians=layout(data)
    data['waterRails']=rails
    prototypes(m)
    for platform in [gate_apron(data),*medians]:
        if platform.is_empty:continue
        base=m.at(platform.centroid.x,platform.centroid.y,'paving')
        base.floor(platform,.058,0xd2d2cc,4.9)
        base.walls(platform,-.16,.058,0xa6ada6)
        data['steps'].append([[[round(x,3),round(z,3)] for x,z in platform.exterior.coords[:-1]],.086])
    joints={}
    total=0.
    for x,z,X,Z,role in rails:
        angle=math.atan2(Z-z,X-x)
        length=math.hypot(X-x,Z-z)
        total+=length
        n=max(1,round(length/(2.41 if role else 2.67)))
        name=NAMES[role]
        for j in range(n):
            def point(t):return (x+(X-x)*t/n,z+(Z-z)*t/n)
            a,b=point(j+.5)
            m.place(name,a,0,b,angle,length/(2*n),1.,1.)
            if j:
                a,b=point(j)
                m.place(name+'Post',a,0,b,angle)
        for pt in ((x,z),(X,Z)):joints.setdefault(pt,[]).append((role,angle))
    for (x,z),ends in joints.items():
        role,angle=ends[0]
        terminal=len(ends)!=2 or role!=ends[-1][0]
        m.place('riverPier' if terminal else NAMES[role]+'Post',x,0,z,angle)
    for q,angle,r in ports:
        m.place('riverLanding',q.x,0,q.y,angle)
        x,z=min(joints,key=lambda p:math.dist(p,xz(q.x,q.y,angle,r,.18)))
        if math.dist((x,z),(q.x,q.y))<r+.25:m.place('riverBuoy',x,0,z,angle)
    print('Waterfront',len(rails),'colliders,',round(total,1),'m,',len(ports),'access points')
