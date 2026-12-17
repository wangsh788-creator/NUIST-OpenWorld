"""The planted traffic island between Mingde and Shangxian, looking west.
Keep the whitewashed cedar as an individual branching tree, not three
crossed planes. Scale and planting positions are photo-based estimates.
"""
from math import sin,cos,atan2,pi,hypot
from random import Random

from shapely.geometry import LineString,Point
from geometry import xz,pair,norm,tint

# Middle of the same straight OSM leg as 404874360, west of the T junction.
WEST=(-1946.14,230.48)
EAST=(-1873.81,218.4)
A=atan2(EAST[1]-WEST[1],EAST[0]-WEST[0])
X,Z=xz(*EAST,A,-27.43,0.)
LENGTH=16.7
PAINT_CUT=LineString([xz(X,Z,A,s,0.) for s in (-LENGTH,LENGTH)]).buffer(.34,cap_style=2)


def at(u,v=0.):
    return xz(X,Z,A,u,v)


def pt(u,v,h):
    return pair(at(u,v),h)


def _divide(data,m):
    road,=[row for row in data['roads'] if row[4]=='404874360']
    assert tuple(road[3][-3])==WEST and tuple(road[3][-2])==EAST
    def mark(s):
        return [round(k,4) for k in s]
    # Keep the full width on the original avenue. Each branch carries traffic
    # between the two shared junctions with a full bus-width lane to spare.
    end=road[3][-2:]
    road[3]=road[3][:-2]+[mark(at(-LENGTH))]
    paint=m.at(X,Z,'paint')
    for side,name in ((-1,'north'),(1,'south')):
        points=[]
        stripes=[]
        for j in range(-22,23):
            x=LENGTH*j/22.
            t=max(0.,min(1.,(LENGTH-abs(x))/(LENGTH-4.05)))
            q=t*t*(3.-2.*t)
            points.append(mark(at(x,side*3.88*q)))
            stripes.append(at(x,side*2.06*q))
        data['roads'].append([3.9,'','service',points,'mingde-cedar-'+name])
        paint.stroke(stripes,.076,.114,0xe7b65c)
        for j in range(-4,5):
            x=1.84*j
            t=min(1.,(LENGTH-abs(x))/(LENGTH-4.05))
            v=side*2.06*t*t*(3.-2.*t)
            paint.stroke([at(x-.34,v+side*.24),at(x+.33,v+side*.24)],.077,.092,0xe8e3d2)
    data['roads'].append([road[0],'','service',[mark(at(LENGTH)),*end],'mingde-east'])


def _cedar(m):
    rng=Random(90403)
    trunk=m.at(X,Z,'bark')
    solid=m.at(X,Z)
    needles=m.at(X,Z,'branch')
    def axis(h):
        return (.12*sin(h*.37)+.02*h,.117*sin(h*.56)-.01*h)
    levels=[(.36,.464),(.85,.382),(1.93,.317),(5.6,.278),(8.5,.237),
            (10.75,.197),(14.46,.14),(17.5,.101),(19.72,.064),(21.18,.019)]
    for (h,r),(y,q) in zip(levels,levels[1:]):
        trunk.rod(pt(*axis(h),h-.066),pt(*axis(y),y),r,0x756d5d,q,13,False)
    solid.rod(pt(*axis(.38),.38),pt(*axis(.85),.872),.479,0xc8c9b9,.397,16,False)
    solid.rod(pt(*axis(.85),.815),pt(*axis(1.93),1.879),.401,0xe2e1cf,.345,16,False)
    for i in range(11):
        a=i*2*pi/11
        trunk.rod(pt(.11,.014,.909),pt(.752*cos(a),.734*sin(a),.518),
                  .138,0x645947,.065,6,False)
    def spray(x,z,h,a,width,depth):
        # A flattened fan follows the twig; a second, tilted fringe hangs
        # below the outer tips. Different densities preserve the open tiers.
        tone=tint(rng.choice((0x8caea0,0x8ab09c,0x95b595,0xa1bda5,0x92b191)),rng.uniform(.83,1.23))
        for j in (0,1):
            ang=a+j*.93+rng.uniform(-.31,.31)
            def leaf(u,v):
                k,l=xz(x,z,ang,u*.58*width,v*depth*.536)
                y=h+v*depth*(.125 if not j else .382)-u*.142*width
                return pt(k,l,y)
            needles.quad(leaf(-1,-1),leaf(-1,1),leaf(1,1),leaf(1,-1),tone,
                         n=norm((.17*cos(ang),1,.17*sin(ang))),
                         shade=(tint(tone,.73),tone,tint(tone,1.26),tint(tone,.83)))
    for t,(height,span,arms) in enumerate(((7.78,5.87,4),(9.89,5.73,5),(11.68,4.14,4),
                (13.42,4.84,5),(14.77,3.31,4),(15.84,4.43,6),(17.26,3.04,5),
                (18.07,3.48,5),(19.58,2.42,4),(20.43,1.57,4))):
        for j in range(arms):
            a=t*2.39996+(j+rng.uniform(-.16,.16))*2*pi/arms
            h=height+rng.uniform(-.47,.44)
            length=span*rng.uniform(.69,1.09)
            x,z=axis(h)
            def limb(f):
                u,v=xz(x,z,a,f*length,sin(f*pi)*length*.059)
                return u,v,h+length*(.172*sin(f*pi)-.127*f*f)
            radius=.027+.013*length
            for k in range(6):
                q=(k+1)/6
                trunk.rod(pt(*limb(k/6)),pt(*limb(q)),radius*(1-.143*k),0x716e62,
                          radius*(1-.145*(k+1)),5,False)
                if k<2:
                    continue
                u,v,y=limb(q)
                for side in (-1,1):
                    turn=a+side*rng.uniform(.48,1.43)
                    d=(1.32-q*.71)*rng.uniform(.61,1.07)*min(1.4,length*.41)
                    l,n=xz(u,v,turn,d,0.)
                    b=y+rng.uniform(-.16,.31)
                    trunk.rod(pt(u,v,y),pt(l,n,b),radius*.268,0x646051,.007,4,False)
                    spray((u+l)*.5,(v+n)*.5,.5*(y+b),turn,d*1.22+.34,.84)
                    for direction in ((-.52,.41) if k>3 else (.41,)):
                        xx,zz=xz(l,n,turn+direction,d*.32,0.)
                        drop=rng.uniform(.13,.58)
                        spray(xx,zz,b-drop,turn+direction,d*.62+.271,.652)
    for j in range(5):
        spray(*axis(20.88),20.88+j*.135,j*1.26,1.49-j*.163,.813)


def _bed(m,data):
    tree=m.at(X,Z)
    metal=m.at(X,Z,'metal')
    stone=m.at(X,Z,'cement')
    circular=LineString([at(-1.36),at(1.36)])
    def ring(radius):
        return circular.buffer(radius,quad_segs=14)
    for y,h,r,col in [(.012,.196,1.746,0x777470),(.185,.514,1.659,0x73564e),
                      (.503,.652,1.714,0x9a8579),(.642,.681,1.543,0x635949)]:
        patch=ring(r)
        stone.walls(patch,y,h,col)
        stone.floor(patch,h,col)
    rim=ring(1.669).exterior
    slots=64
    for j in range(slots):
        def pos(i):
            q=rim.interpolate(i/slots,normalized=True)
            return q.x,q.y
        a,b=pos(j),pos(j+1)
        x,z=(.5*(x+y) for x,y in zip(a,b))
        yaw=atan2(b[1]-a[1],b[0]-a[0])
        if j%2==0:
            for h in (.271,.471):
                tree.cube(x,h,z,.18,.053,.026,0xe3d3ac,yaw,True)
        tree.cube(x,.654,z,.235,.021,.134,0xc8b3a2 if j%2 else 0x9d8679,yaw,True)
        x,z=.75*x+.25*X,.75*z+.25*Z
        if j%2==0:
            m.place('shrub',x,.617,z,yaw,.326,.481,.398,0x9fbe63 if j%6 else 0xc5c16b)
    data.setdefault('siteSolids',[]).append([
        [[round(x,4),round(z,4)] for x,z in list(ring(1.742).exterior.coords)[:-1]],.687,-.08])
    # Collision follows the trunk even when jumping over the stone curb.
    data['siteSolids'].append([[[round(x,4),round(z,4)] for x,z in
                            list(Point(at(.12,0.)).buffer(.334,quad_segs=5).exterior.coords)[:-1]],7.5,.58])
    for side in (-1,1):
        u=2.832*side
        metal.rod(pt(u,0.,.538),pt(u,0.,1.49),.047,0x727c7d,sides=8)
        tree.rod(pt(u,0.,1.428),pt(u+.06*side,0.,1.428),.372,0xd6dbcf,sides=32)
        tree.rod(pt(u+.058*side,0.,1.428),pt(u+.076*side,0.,1.428),.339,0x20528c,sides=32)
        def mark(a,r):
            return pt(u+.088*side,r*cos(a),1.428+r*sin(a))
        for j in range(3):
            a=2*pi*j/3
            for k in range(6):
                tree.rod(mark(a+k*.222,.202),mark(a+(k+1)*.222,.202),.021,0xe6e6df,sides=5)
            tree.tri(mark(a+1.72,.188),mark(a+1.206,.128),mark(a+1.284,.284),0xeef0e4)
            tree.tri(mark(a+1.72,.188),mark(a+1.284,.284),mark(a+1.206,.128),0xeef0e4)


def _verges(m,data):
    """Whitewashed pollards above low planting, with open views to the doors."""
    from river_facades import _street_plane
    rng=Random(21917)
    for j,group in enumerate(('planeMingde0','planeMingde1')):
        _street_plane(m,group,4019+j)
        b=m.prefab(group,'solid')
        b.rod((0.,-.029,0.),(.013,.34,.009),.256,0xdbdacb,.176,8,False)
        b.rod((.013,.321,.009),(-.026,.848,.011),.178,0xe6e4d5,.152,8,False)
    for key in ('plane0','plane1'):
        rows=m.instances.get(key,[])
        keep=[]
        for row in rows:
            x,z=row[0]-X,row[2]-Z
            u,v=x*cos(A)+z*sin(A),-x*sin(A)+z*cos(A)
            if not (-49.<u<16. and 7.25<v<12.):
                keep.append(row)
                continue
            group='planeMingde'+str(rng.randrange(2))
            row[3]=round(A+rng.uniform(-.27,.27),4)
            row[4:7]=[1.29,round(rng.uniform(1.65,2.12),3),1.33]
            m.instances[group].append(row)
        rows[:]=keep
    for u in (-42.5,-34.6,-23.2,-5.58,3.48,12.63):
        # The north side is the entrance of Mingde. Leave its stair and
        # canopy pad open; the rest of this strip is a narrow sidewalk.
        if -21.<u<7.:
            continue
        x,z=at(u,-6.74)
        if any(hypot(x-a,z-b)<2.2 for a,b,*_ in data['trees']+data['lamps']):
            continue
        m.place('planeMingde1',x,0.,z,A+pi,1.33,1.83,1.26)
        data['trees'].append([round(x,3),round(z,3),.24])
    for j in range(88):
        u=-48.+j*.763
        if -23.<u<-17. or -5.<u<1.25 or 8.<u<11.3:
            continue
        v=8.62+rng.uniform(-.32,.29)
        m.place('shrub',*pt(u,v,.008),rng.random()*pi,.55,rng.uniform(.41,.71),.61,
                rng.choice((0xbbc085,0xc9d187,0xa4c878,0x9fbb76)))


def bake(m,data,drive):
    _divide(data,m)
    _bed(m,data)
    _cedar(m)
    _verges(m,data)
