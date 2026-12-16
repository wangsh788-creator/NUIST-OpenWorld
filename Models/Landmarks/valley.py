"""China Meteorological Valley. ENU in metres, numbered clockwise from Gaoxin Road.
Heights, storeys, roof setbacks, terraces and the two connectors follow the
Jiangbei New Area 2024 public amendment sheets 5–10. At game scale the atrium,
shop signage, paving, landscape planting and window subdivisions are suggestions.
Existing entrance streets and six OSM ground rings are preserved in campus.py.
"""
from geometry import *
from shapely.geometry import box as rectangle,LineString,Point
from shapely.geometry.polygon import orient
from shapely.affinity import rotate, translate
from shapely.ops import unary_union
import random
sys.path.insert(1,str(base.parents[1]/'tools'))
from source_map import shape
# The built envelopes are linked by reference to the original OSM data so
# there is only one alignment for map, facade, ground route and collision.
SITES=[('1424945038',9,3,21.40),('1424945036',22,8,34.95),('1424945037',22,8,34.95),
       ('1424945039',8.7,8,34.95),('1424945040',8.7,5,22.35),('1316305740',8.7,5,22.35)]
center=(-1921.,492.)
limestone=mat('PaleSandstone','e6e3db')
side=mat('SandstoneReveal','a6a69e')
zinc=mat('AnodisedSilver','cccfd0','metal')
light=mat('SilverScreen','edf1ea','metal')
cool=mat('SlateBand','64737b','metal')
wall=mat('PodiumStone','373f45')
deep=mat('Recess','162631')
ash=mat('ShadowGap','354652')
bronze=mat('AluminiumChampagne','b58c64','metal')
ochre=mat('OchreShutter','8e694d')
glass=[mat('ValleyGlass'+str(i),c,'glass') for i,c in enumerate(['355363','405f72','5d7887','8da4ab','9aafb2','233f4d','45687a','6f8e98'])]
turf=mat('Pistacia','5f7d48')
hedge=mat('TeaTree','40623c')
chartreuse=mat('Privet','839549')
tree=mat('TreeBark','69513c')
umbr=mat('BlackFrame','2a353f','metal')
white=mat('EnamelLetter','f7f7ea')
led=mat('WindowLight','ffe4ad','glow')
cyan=mat('BrandBlue','14749b')
sky=mat('WeatherLine','78d0e4','glow')
slate=mat('Bluestone','808787')
navy=mat('CobaltPanels','19405b')
mist=mat('BrushedPearl','cdd0ce')
stone=mat('LightGranite','d8d6d1')
roof=mat('PaleMembrane','969b9b')
path=mat('Boardwalk','b8a58b')
amber=mat('GuideLight','ffcf8c','glow')
walnut=mat('Iroko','9b6640')
char=mat('TerracePost','576771')
bold='msyhbd.ttc'
rng=random.Random(320111)
def unit(x,y):
    return x/hypot(x,y),y/hypot(x,y)
def corners(pg):
    return list(orient(pg,sign=1).exterior.coords)[:-1]
def sweep(m,pg):
    pts=corners(pg)
    for (x,y),(a,b) in zip(pts,pts[1:]+pts[:1]):
        if hypot(a-x,b-y)<.015:continue
        yield m.place((x+a)*.5,(y+b)*.5,0,atan2(b-y,a-x)),hypot(a-x,b-y)
def slab(m,g,h,thick,colour,soffit=False):
    m.prism(colour,corners(g),h,thick,True,soffit)
def skydeck(m,base,top,h,story):
    # Clipped gardens only on the newly exposed faces of a receding floor.
    for frame,w in sweep(m,base):
        if w<5:continue
        p=frame.xyz((0,1.36,0)); tx,ty,tz=m.rot[:3];c,s=m.rot[3:]
        x,y=p[0]-tx,p[1]-ty
        if top.distance(Point(c*x+s*y,c*y-s*x))<.4:continue
        frame.box(char,0,.145,h+.16,w,.088,.076)
        frame.box(light,0,.145,h+1.02,w,.063,.062)
        for x in span(max(2,round(w/1.8)),w/max(2,round(w/1.8))):
            frame.box(zinc,x,.15,h,.054,.065,1.07)
        for j in range(int((w-2.)/5.2)):
            x=4.+5.2*j-w*.5
            frame.box(side,x,.61,h,3.84,.71,.43)
            frame.box(hedge if j%3 else turf,x,.61,h+.42,3.67,.601,.29+rng.random()*.22)
def floorplan(pg,no,k):
    if not k:return pg
    a,b,c,d=pg.bounds
    if no==1:
        # A low, faceted exchange hall with a deep top-storey overhang.
        return pg.buffer((-.72 if k==1 else -.15),join_style='mitre')
    if no<=4:
        # 8F buildings along Longshan have a smooth street face. The ends
        # and garden facades recede by an extra bay on the upper floors.
        l=(1.43*max(0,k-1) if no in (2,4) else .12*k)
        r=(1.57*max(0,k-1) if no==3 else .08*k)
        hi=1.35*max(0,k-1)+.38*k
        return pg.intersection(rectangle(a+l,b-.02,c-r,d-hi)).simplify(.09)
    lo=(2.55*k if no==6 else .63*k)
    return pg.intersection(rectangle(a+lo,b+.47*k,c-1.04*k,d-(3.42*k if no==5 else .87*k))).simplify(.09)
def windows(frame,w,h,t,k,no,portal):
    if w<.48:
        frame.panel(side,0,0,h,w,t);return
    # Continuous spandrels, shadow gaps, clear glass, fins and operable vents.
    ground=k==0
    count=max(1,round(w/(1.92 if no==1 else 1.76 if ground else 1.63)))
    cell=w/count
    sill=.24 if ground else .93 if no in (2,3,4) else .64
    ha=t-sill-.27
    frame.panel(ash,0,-.005,h,w,t)
    frame.box(wall if ground else cool,0,-.016,h,w,.043,sill)
    frame.box(zinc if ground else limestone,0,-.089,h+t-.245,w+.013,.197,.245,True,True)
    if not ground:
        frame.panel(light if no!=1 else bronze,0,-.083,h+.05,w,sill-.09)
        frame.panel(ash,0,-.086,h+sill*.31,w,.042)
    for j in range(count):
        u=(j+.5)*cell-w*.5
        if portal and abs(u)<3.25 and ground:continue
        grade=min(7,max(0,(3 if k>4 else 2 if k else 1)+rng.choice([-1,0,0,0,1])))
        gl=glass[grade] if not ground else glass[rng.choice([0,1,5,5,6])]
        if j%11==1 and k and (k+no*5+j)%7==1:gl=led
        frame.panel(gl,u,-.055,h+sill,cell-.051,ha)
        frame.panel(ash,u,-.062,h+t-.98,cell-.028,.054)
        if not ground and (j+k)%7==1:
            frame.panel(umbr,u,-.076,h+sill,cell-.055,.45)
            for n in range(3):frame.panel(cool,u,-.083,h+sill+.116*n+.063,cell-.06,.026)
        if ground:
            if j%3==0:frame.box(stone,u-cell*.5,-.101,h,.33,.397,t-.27)
            else:frame.panel(zinc,u-cell*.5,-.064,h,.061,t-.261)
            frame.panel(mist,u,-.088,h+1.04,cell-.032,.056)
        elif no in (2,3,4):
            # Alternating vertical ventilation fins, paired like the 3# elevation.
            if j%2==k%2:
                wide=.21 if j%4<2 else .117
                frame.box(light,u-cell*.5,-.126,h+.078,wide,.325,t-.158,True,True)
                frame.panel(ash,u-cell*.5+.162,-.092,h+.22,.077,t-.57)
            else:frame.panel(zinc,u-cell*.5,-.07,h+.15,.063,t-.35)
        elif no==1:
            frame.box(bronze if j%3 else limestone,u-cell*.5,-.16,h,.19,.32,t,True,True)
            frame.panel(ash,u,-.085,h+sill+.29,cell-.015,.073)
        else:
            frame.panel(zinc,u-cell*.5,-.092,h,.072,t)
            if j%3==0:frame.box(white,u-cell*.5,-.136,h,.136,.296,t)
    if portal and ground:
        frame.box(deep,0,-.091,h,7.72,.18,t-.37)
        for u in span(6,1.164):
            frame.panel(glass[1],u,-.193,h+.08,1.095,2.85)
            frame.box(zinc,u-.556,-.216,h+.055,.062,.047,2.93)
            frame.box(zinc,u+(.422 if u<0 else -.422),-.274,h+.773,.048,.063,.853)
            frame.panel(white,u,-.205,h+1.24,1.11,.061)
        frame.box(umbr,0,-1.,h+3.525,9.61,2.46,.164,True,True)
        frame.box(led,0,-2.241,h+3.578,9.54,.03,.045)
        frame.text(white,'0'+str(no),0,-.222,h+3.207,.354,.371,.297,bold)
        if t>4.5:
            frame.text(zinc,'气象谷美食城' if no==6 else '中国气象谷',0,-.217,h+4.14,.566,.538,.769,bold)
        for u in (-4.23,4.23):
            frame.tube(zinc,(u,-.19,h+4.34),(u,-1.91,h+3.61),.04,5)
def build(m,no):
    oid,rot,floors,H=SITES[no-1]
    pg=shape(oid);x,z=round(pg.centroid.x),round(pg.centroid.y)
    pg=rotate(translate(pg,-x,-z),rot,origin=(0,0))
    pg=Polygon([(a,-b) for a,b in pg.exterior.coords])
    local=m.place(x-center[0],center[1]-z,0,rot*pi/180)
    levels=[floorplan(pg,no,k) for k in range(floors)]
    gnd=6.21 if no==1 else 4.95
    hd=(H-gnd-.98)/(floors-1)
    for k,p in enumerate(levels):
        bh=.034 if not k else gnd+(k-1)*hd
        t=(gnd-.034 if not k else hd)
        slab(local,p.buffer(.138,join_style='mitre'),bh,.122,side,True)
        for frame,w in sweep(local,p):
            windows(frame,w,bh,t,k,no,w>26.1 if no!=1 else w>23.4)
        if k+1<floors:skydeck(local,p,levels[k+1],bh+t,k)
    p=levels[-1];top=H-.98
    slab(local,p.buffer(.22,join_style='mitre'),top,.33,limestone,True)
    slab(local,p.buffer(.06,join_style='mitre'),top+.33,.20,roof)
    for edge,w in sweep(local,p):
        edge.box(zinc,0,.01,top+.32,w,.229,.655)
        edge.box(light,0,.01,H-.044,w+.04,.289,.072)
    # The mechanical roof is pulled back behind the parapet.
    c=p.centroid;size=min(25.5,(p.bounds[2]-p.bounds[0])*.57)
    local.box(cool,c.x,c.y,H-.57,size,6.85,.56)
    local.box(ash,c.x,c.y,H-.01,size,6.76,.21)
    for u in span(max(2,int(size/2.41)),2.35,c.x):
        local.box(zinc,u,c.y,H+.21,1.912,5.9,.169)
        for j in (-1,1):local.cyl(ash,u,c.y+1.48*j,H+.379,.732,.067,n=9)
    # A large readable tower number, positioned halfway up a public wall.
    sidewalls=[f for f,w in sweep(local,pg) if w>16.]
    for f in sidewalls[:2]:
        f.box(navy,-5.14,-.318,.54,1.93,.144,3.84)
        f.text(white,'0'+str(no),-5.14,-.399,3.19,.761,.954,.734,bold)
        f.text(white,'气象谷',-5.14,-.398,2.07,.401,.385,.48,bold)
        f.box(amber,-5.14,-.401,1.708,1.186,.038,.045)
    return pg


def frame(m,x,z,a=0):
    return m.place(x-center[0],center[1]-z,0,a)
def bridge(m,a,b,d):
    x,z=a;u,v=b
    f=frame(m,(x+u)*.5,(z+v)*.5,atan2(z-v,u-x))
    w=math.dist(a,b)
    f.extras.setdefault('canopies',[]).append([f.rect_world(0,0,w,d),5.05,4.48])
    f.box(zinc,0,0,4.74,w,d,.31,True,True)
    f.box(cool,0,0,4.48,w,d-.72,.264,True,True)
    for side in (-1,1):
        f.box(white,0,side*d*.5,4.64,w,.16,.435,True,True)
        f.box(led,0,side*(d*.5-.51),4.444,w,.163,.051,True,True)
    for x in span(round(w/.62),w/round(w/.62)):
        f.box(ochre,x,0,4.38,.106,d-.44,.224,True,True)
        f.box(roof,x,0,5.05,.17,d-.284,.036)
    for x in (-w*.5+3.87,w*.5-3.87):
        for y in (-d*.5+.48,d*.5-.48):
            f.cyl(white,x,y,.06,.225,4.54,9)
            f.cyl(cool,x,y,0,.24,.42,10)
            f.rect_blocker(x,y,.414,.414)
def planting(f,x,y,w,d,sit=False):
    f.box(slate,x,y,.04,w,d,.35)
    f.box(mist,x,y,.39,w+.11,d+.08,.11)
    f.box(hedge,x,y,.5,w-.19,d-.17,.24)
    for j,u in enumerate(span(max(1,int(w//1.1)),1.064,x)):
        f.ball(turf if j%3 else chartreuse,(u,y,.692),.61,d*.46,.32+rng.random()*.12,7,3)
    if sit:
        f.box(umbr,x,y-d*.5-.214,.08,w-.31,.42,.32)
        for j in range(5):f.box(walnut,x,y-d*.5-.08-.098*j,.4,w-.3,.082,.057)
    f.extras.setdefault('canopies',[]).append([f.rect_world(x,y-(.24 if sit else 0),w,d+(.48 if sit else 0)),.79,.038])
def garden_light(f,x,y):
    f.cyl(cool,x,y,.047,.082,3.62,8)
    f.cyl(zinc,x,y,.05,.125,.41,8)
    f.cyl(led,x,y,3.65,.12,.56,8,.145)
    f.cyl(wall,x,y,4.21,.235,.066,9)
    f.extras.setdefault('columns',[]).append([*f.uv(x,y),.124])
def monument(f):
    # Low, two-sided monument in a planted granite bench. Its approach is a
    # clear line from the gate to the central walk, even at scooter speed.
    f.box(slate,0,0,.031,15.67,2.95,.213)
    f.box(wall,0,0,.243,14.87,1.08,2.43)
    f.box(white,0,0,2.67,14.93,1.13,.06)
    for face in (f,f.place(angle=pi)):
        face.panel(navy,0,-.55,.32,14.74,2.299)
        face.panel(cyan,0,-.551,.464,14.72,.08)
        face.panel(sky,0,-.552,2.441,14.72,.044)
        # Original circular motif, three traces above a segmented horizon.
        for j in range(3):
            a=[(-5.34+.73*cos(i*pi/18),-.621,1.54+.73*sin(i*pi/18)+.133*j) for i in range(-9,8)]
            face.loop(white if j==0 else sky,a,.041,6,False)
        for j in range(2):face.box(white,-5.49,-.605,1.22+j*.188,1.06,.108,.071)
        face.text(white,'中国气象谷',.82,-.606,1.695,1.164,1.142,2.065,bold)
        face.text(white,'CHINA   METEOROLOGICAL   VALLEY',.87,-.609,.861,.149,.196,.265,'arial.ttf')
        for x in (-5.,-2.1,.8,3.7,6.4):
            face.box(umbr,x,-.857,.243,.624,.328,.144)
            face.box(led,x,-.857,.389,.567,.301,.016)
    f.extras.setdefault('canopies',[]).append([f.rect_world(0,0,15.48,2.87),2.71,.03])
    for side in (-1,1):
        planting(f,side*9.84,0,3.69,2.74,True)
        garden_light(f,side*12.35,0)
def outdoor(m):
    bridge(m,(-1913.84,508.9),(-1890.62,499.16),6.92)
    bridge(m,(-2032.04,538.91),(-2037.38,497.1),8.36)
    monument(frame(m,-1860.68,451.13,pi+.149))
    monument(frame(m,-1817.4,513.57,.391))
    # Public garden fronts on the two streets. Angular bands pick up the
    # surface of the visitor hall and make the path legible from above.
    p=frame(m,-1880.45,430.8,.149)
    for x in (-4.23,4.23):
        p.floor(slate,x,0,.045,.264,35.)
        p.floor(mist,x+.288,0,.046,.117,35.)
    for k in range(12):p.floor(stone,0,15.92-2.92*k,.044,7.493,.086)
    for x in (-5.36,5.36):garden_light(p,x,12.68)
    court=frame(m,-1876.5,457.7,.149)
    for i in range(3):court.ring(slate if i!=1 else mist,0,0,.052,3.26-.33*i,.138,.007,36,False)
    for i in range(16):
        f=court.place(angle=i*pi/8)
        f.floor(navy if i%4==0 else slate,0,2.15,.055,.112,.72 if i%4==0 else .38)
    for j in (-1,1):
        for k in range(4):
            f=frame(m,-1894.15,533,.391)
            f.floor(mist,4.17*j,-4.95*k,.054,.27,4.84)
            if k%2==0:garden_light(f,5.24*j,-4.95*k)
    for x,z,a in [(-1843.9,450.83,.149),(-1836.81,452.03,.149),(-1866.83,467.54,pi+.39),
                  (-1998.,524.,.297),(-2044.,515.,.149),(-2021.,514.,.149),
                  (-1924.,490.63,.081),(-1953.,489.64,.149),(-1803.,474.64,pi*.5+.39)]:
        f=frame(m,x,z,a)
        planting(f,0,0,5.12,1.39,True)
        garden_light(f,3.27,0)
    # Project name as read from across the old gate. On the north wall of
    # building 6, a sign for the food concourse is retained at street level.
    f=frame(m,-1926.,453.45,pi+.136)
    for x in span(6,5.8):
        for h in (16.81,19.79):f.box(cool,x,3.,h,.21,6.,.23,True,True)
    f.box(umbr,0,0,16.29,34.22,.47,4.08,True,True)
    f.panel(navy,0,-.242,16.51,33.95,3.68)
    f.text(white,'中国气象谷',0,-.317,18.27,2.36,2.31,5.49,bold)
    f.panel(sky,0,-.312,16.53,33.84,.06)
if __name__=='__main__':
    m=Model('valley',center,0,[i for i,*_ in SITES])
    for no in range(1,7):build(m,no)
    outdoor(m)
    m.export()
