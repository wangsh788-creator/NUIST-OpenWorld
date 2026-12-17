"""The walk from the monumental bird in 往昔园 to the first gate in 南气园.

The square is laid out against the crossing, separately from the two sculptures.
Coordinates are in metres, X east and Z south. The shop is an exterior only.
"""
import math
import random

from shapely.geometry import Point, Polygon, LineString
from shapely.ops import unary_union
from geometry import xz, pair, tint, rings

YAW = -.125
SHOP = (-1860.68, 229.71)
POOL = (-1850., 245.)
STEEL = 0xb6bec1
STONE = 0xded6c6
DARK = 0x302e2b


def outline(g):
    return [[round(x, 3), round(z, 3)] for x, z in list(g.exterior.coords)[:-1]]


def patch(x, z, w, d, yaw=YAW):
    return Polygon([xz(x,z,yaw,s*w*.5,t*d*.5) for s,t in ((-1,-1),(1,-1),(1,1),(-1,1))])


def bake(m, data, drive):
    rng = random.Random(172840)
    walls = data.setdefault('siteSolids', [])
    solid, metal, windows, light, cement, paving = [
        m.at(*POOL, key) for key in ('solid','metal','window','glow','cement','slabs')]
    x,z,a,half,ramp,side,_ = data['tunnels'][0]
    trench=patch(x,z,2*(half+ramp)+.42,2*side+.46,a)
    road=drive.intersection(patch(-1850.,234.,80.,106.)).buffer(.018).union(trench)
    def block(p, top, base=0.):
        assert p.is_valid and not p.intersects(road), ('Wangxi / road overlap',p.bounds)
        walls.append([outline(p),top,base])
    def rail(a, b):
        length = math.dist(a,b)
        line = LineString([a,b])
        block(line.buffer(.047,cap_style=2),1.126)
        spans = math.ceil(length/1.47)
        for j in range(5*spans+1):
            q=line.interpolate(j/(5*spans),normalized=True)
            end,rad=(1.09,.031) if j%5==0 else (.963,.013)
            metal.rod((q.x,.102,q.y),(q.x,end,q.y),rad,STEEL,sides=6)
        for h,r in ((.21,.019),(.958,.019),(1.092,.039)):
            metal.rod(pair(a,h),pair(b,h),r,STEEL)
    def shop_point(u,v):
        return xz(*SHOP,YAW,u,v)
    def shop_cube(u,v,y,w,d,h,col,batch=solid):
        batch.cube(*pair(shop_point(u,v),y),w,h,d,col,YAW,base=True)
    def panel(text,u,v,y,w,h):
        x,z=shop_point(u,v)
        data['signs'].append([text,round(x,3),y,round(z,3),w,h,YAW,'coffee',''])
    # Shift five misplaced procedural specimens without changing their indices.
    # Old saves and the two foliage LODs share the same tree table.
    targets = [((-1861.23,226.93),(-1834.,231.7)),
               ((-1853.08,239.34),(-1836.6,241.7)),
               ((-1852.42,225.8),(-1840.4,253.8)),
               ((-1862.74,240.22),(-1864.38,246.2)),
               ((-1865.08,231.56),(-1864.64,236.45))]
    data['wangxiTransplants']=[]
    for src,dst in targets:
        match, = [t for t in data['trees'] if math.dist(t[:2],src)<.015]
        inst, = [p for key in ('plane0','plane1','osmanthus') for p in m.instances.get(key,[])
                 if math.hypot(p[0]-src[0],p[2]-src[1])<.012]
        assert road.distance(Point(dst))>1.75
        inst[0],inst[2]=dst
        match[:2]=dst
        data['wangxiTransplants'].append([*src,*dst])
    for key in ('bench','bin','shrub'):
        seq=m.instances.get(key,[])
        seq[:]=[p for p in seq if not (-1866.7<p[0]<-1840.2 and 221.<p[2]<254.)]

    # Pale walkway heading into the replanted campus garden. Stripes continue
    # across the carriageway without raising the driveable surface.
    pool = Point(POOL)
    lane = LineString([(-1854.8,221.7),(-1854.4,224.2),(-1851.8,227.2),
                       (-1849.,235.5),(-1849.5,241.5)])
    route = lane.buffer(2.4,quad_segs=5)
    path = unary_union([route,pool.buffer(6.,quad_segs=18),
        patch(-1857.14,235.58,19.4,12.8), patch(-1860.1,230.,12.5,9.7),
        LineString([(-1852.8,241.),(-1856.,241.9),(-1864.5,243.1),(-1868.,243.6)]).buffer(2.25),
        LineString([(-1849.7,249.),(-1849.8,253.),(-1847.7,262.),(-1840.1,268.5)]).buffer(2.53),
        LineString([(-1846.,245.),(-1840.,246.9),(-1833.3,252.8),(-1830.9,265.)]).buffer(1.9)])
    path=path.buffer(.76,quad_segs=4).buffer(-.76,quad_segs=4).difference(road)
    data['gardenPaving']=[outline(g) for g in rings(path)]
    paving.floor(path,.078,0xddd5c5,3.35)
    solid.floor(path.difference(path.buffer(-.157,quad_segs=3)),.082,0xa5a095,3.)
    for n in (3.025,3.258,4.87,5.04):
        solid.floor(pool.buffer(n+.058,quad_segs=21).difference(pool.buffer(n,quad_segs=21)),.086,0x94857a)
    for t in range(12):
        yaw=t*math.pi/6
        solid.floor(patch(*xz(*POOL,yaw,4.09,0),1.54,.044,yaw),.084,0xab9a8d)
    for j in range(2,15,2):
        p=lane.interpolate(j)
        n=lane.interpolate(j+.15)
        yaw=math.atan2(n.y-p.y,n.x-p.x)
        solid.floor(patch(p.x,p.y,.3,4.48,yaw).intersection(path),.083,0xa29a8d)
    for j in range(-6,7):
        x,z=xz(-1855.7,216.1,YAW,0,j*.75)
        solid.floor(patch(x,z,3.8,.385).intersection(road),.073,0xe8e5d9)
    # Full-width approach to the sculpture and two independent handrail runs.
    for a,b in [((-1854.85,239.11),(-1851.6,238.65)),
                ((-1844.13,235.65),(-1838.6,229.61)),
                ((-1855.55,241.9),(-1858.73,242.37)),
                ((-1846.79,232.91),(-1848.39,228.91))]:
        rail(a,b)
    for k in range(9):
        x,z=xz(-1854.08,238.29,YAW,.285*k,0.)
        m.place('shrub',x,.07,z,rng.random()*math.tau,.65,.59,.76,0xf3d59a)
    for k in range(17):
        a=-.85+k*.078
        x,z=xz(*POOL,a,6.52+rng.uniform(-.16,.19),0)
        m.place('shrub',x,.01,z,rng.random()*math.tau,.75,.76,.81,rng.choice((0xe5e7b4,0xf0c387,0xe1f4bc)))
    # A broad-carved boulder and the low stone verge to the left of the pool.
    verge=Polygon([(-1860.25,245.83),(-1857.39,244.74),(-1855.15,246.15),
                   (-1854.92,248.93),(-1856.49,250.02),(-1859.94,248.76)])
    verge=verge.buffer(-.81,quad_segs=4).buffer(.96,quad_segs=6)
    cement.walls(verge,.015,.388,0xa79f94)
    solid.floor(verge,.391,0xc2beb9)
    solid.floor(verge.buffer(-.16),.404,0x79a04d)
    block(verge,.39)
    rock=(-1857.65,246.5)
    cement.rod(pair(rock,.37),pair((-1857.8,246.63),1.09),.78,0x898173,.52,7)
    cement.rod(pair((-1857.8,246.63),1.09),pair((-1857.99,246.73),1.42),.53,0x90897f,.22,7)
    block(Point(rock).buffer(.72,quad_segs=3),1.40)
    for n in range(21):
        x,z=rng.uniform(-1860.,-1855.),rng.uniform(245.,250.)
        if verge.buffer(-.27).contains(Point(x,z)) and math.dist(rock,(x,z))>1.:
            m.place('shrub',x,.388,z,rng.random()*math.tau,.57,.33,.57,
                    rng.choice((0xf3a6a3,0xf3d18b,0xafe6bd)))


    # A single-storey shop at the back of the square with a raised ridge,
    # illuminated fascia, twin doors, and small outdoor tables beside it.
    shop=patch(*SHOP,9.46,6.04)
    block(shop,4.08)
    data['wangxiShop']=outline(shop)
    def vertex(u,v,y):
        return pair(shop_point(u,v),y)
    shop_cube(0,0,1.922,9.44,6.,3.81,0xeadfcd,cement)
    shop_cube(0,.07,.146,9.49,6.11,.172,0x7f7770)
    for direction in (1,-1):
        v=direction*3.
        face=[vertex(-4.72,v,3.81),vertex(4.72,v,3.81),vertex(0,v,5.13)]
        solid.tri(*(face if direction>0 else face[::-1]),0xe9e4d9)
        u=direction*4.94
        roof=[vertex(0,3.24,5.17),vertex(u,3.24,3.82),vertex(u,-3.16,3.82),vertex(0,-3.16,5.17)]
        metal.quad(*(roof if direction>0 else roof[::-1]),0x696b69)
        metal.rod(roof[0],roof[1],.072,0x4f534f)
        shop_cube(direction*4.87,0.,3.774,.15,6.33,.15,STEEL,metal)
        shop_cube(direction*4.43,3.023,1.562,.18,.19,3.03,0x514641)
    shop_cube(0,3.048,3.29,8.93,.32,1.,0x302a2a)
    panel('德克士',-2.05,3.224,3.282,3.48,.826)
    panel('元气森林',2.08,3.224,3.282,3.42,.81)
    for j in range(10):
        def tip(i):
            a=i*math.pi/5
            r=.416 if i%2==0 else .185
            return vertex(math.sin(a)*r,3.028,4.399+math.cos(a)*r)
        solid.tri(vertex(0,3.028,4.399),tip(j+1),tip(j),0xe3332f)
    for i in range(8):
        u=(i-3.5)*1.08
        shop_cube(u,3.003,1.48,1.066,.048,2.556,rng.choice((0x324450,0x475963,0x45525d)),windows)
        shop_cube(u-.524,3.045,1.48,.051,.094,2.597,DARK,metal)
        shop_cube(u,3.053,2.25,1.092,.081,.077,DARK)
        shop_cube(u,3.055,2.669,.91,.025,.032,0xffe1b9,light)
        if i in (3,4):
            shop_cube((i-3.5)*.305,3.128,1.27,.031,.07,.66,STEEL,metal)
        elif i in (0,1,6,7):
            shop_cube(u,3.045,1.398,.77,.036,.926,0xfdf1d6)
            shop_cube(u,3.066,1.717,.693,.019,.218,0xbe3632 if i%2 else 0x418858)
            for k in range(3):
                shop_cube(u,3.07,1.143+k*.145,.565-k*.05,.009,.057,0x634533)
    for u,v in [(5.82,2.93),(5.87,.31)]:
        pos=shop_point(u,v)
        block(Point(pos).buffer(.51,quad_segs=3),.78)
        metal.rod(pair(pos,.095),pair(pos,2.77),.039,0xd0c9bb)
        metal.rod(pair(pos,.12),pair(pos,.17),.28,DARK)
        solid.rod(pair(pos,.689),pair(pos,.766),.493,0xb99c75,sides=12)
        solid.rod(pair(pos,2.21),pair(pos,2.286),1.21,0x203c63,sides=10)
        solid.rod(pair(pos,2.286),pair(pos,2.766),1.21,0x326aa3,.059,10)
        for k in (-1,1):
            q=shop_point(u+.15,v+k*.802)
            block(Point(q).buffer(.212,quad_segs=2),.473)
            solid.rod(pair(q,.085),pair(q,.435),.171,0x534538,.136)
            solid.rod(pair(q,.429),pair(q,.475),.226,0x925f46,sides=10)
