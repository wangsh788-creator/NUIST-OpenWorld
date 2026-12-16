"""Mingde North and South. The curved corner and exposed south stair are derived
from frame 42. Footprint follows OSM 862952692; hidden entrance bays are inferred.
"""
from facades import *
wall=mat('WarmLimestone','cec9c0')
concrete=mat('PaleSlate','a39f96')
cap=mat('Parapet','b2afa7')
roofing=mat('Asphalt','626976')
steel=mat('DeepBlue','304251','metal')
glass=mat('Nightblue','2c4b59','glass')
glint=mat('Skygray','386177','glass')
darkglass=mat('Dusky','284352','glass')
gold=mat('DoorMarker','c5a16b','metal')
paver=mat('Paver','acb0ad')
r=random.Random(602)
H=27.19
def sweep(m,pts,z,h,color):
    for (x1,y1),(x2,y2) in zip(pts,pts[1:]+pts[:1]):
        m.face(color,(x1,y1,z),(x2,y2,z),(x2,y2,z+h),(x1,y1,z+h))
def building(m,pts,h,topmat=roofing):
    if not Polygon(pts).exterior.is_ccw:pts=pts[::-1]
    m.prism(wall,pts,-.097,h+.097,False)
    m.extras.setdefault('buildingBlockers',[]).append([m.uv(x,y) for x,y in pts])
    m.prism(topmat,pts,h-.01,.035,True)
    for (x,y),(u,v) in zip(pts,pts[1:]+pts[:1]):
        v0=m.place((x+u)/2,(y+v)/2,h,atan2(v-y,u-x));ln=hypot(v-y,u-x)
        v0.box(cap,0,0,.006,ln+.056,.24,.59)
        v0.box(light,0,0,.596,ln+.235,.31,.074)
def ribbon(g,length,n,h,door=False,continuous=False):
    pitch=(length-.75)/n
    for j in range(7):
        z=3.788*j+.12
        g.panel(concrete,0,-.019,z+.14,length-.31,.079)
        if continuous:
            g.box(light,0,-.22,z+.087,length-.08,.52,.46,bottom=True)
            g.panel(shadow,0,-.04,z+.56,length-.58,2.69)
        for x in span(n,pitch):
            if j==0 and door and abs(x)<4.66:continue
            windows(g,x,z+(.96 if not continuous else .84),pitch*(.73 if not continuous else .94),1.94 if not continuous else 2.23,r,y=-.065 if continuous else 0,cols=3 if pitch>3.1 else 2,lightChance=.062,framed=False,palette=(deep,glass,glass,sky))
    g.box(mica,0,-.11,h-.41,length,.32,.47)
    if continuous:
        for x in span(n+1,pitch):g.box(wall,x,-.119,.3,.239,.294,h-.77)
    if door:
        storefront(g,8.07,.51,3.28,6)
        g.box(light,0,-1.18,3.83,10.37,2.56,.31,bottom=True)
        g.box(steel,0,-2.45,3.83,10.71,.26,.47,bottom=True)
        g.box(paver,0,-.79,-.021,10.24,1.66,.53)
        g.step(0,-.79,10.24,1.66,.51)
        stairs(g.place(0,-1.61),10.24,1.217,.51,3,False)
def north(m):
    def circle(a,z=0,dr=0):
        t=a*pi/28
        return (20.42+(15.2+dr)*cos(t),8.735+(15.2+dr)*sin(t),z)
    pts=[(-28.11,1.35),(35.62,1.35)]+[circle(k)[:2] for k in range(15)]+[(16.79,23.935),(16.79,22.46),(-28.11,22.46)]
    building(m,pts,H,topmat=concrete)
    # Rounded northeast weather screen.
    for k in range(14):
        for j in range(7):
            a=3.773*j+.255;b=a+3.77
            glassmat=darkglass if k%5==4 else glint if j>4 and k<6 else glass
            if r.random()<.044:glassmat=peach
            m.face(glassmat,circle(k,a,.031),circle(k+1,a,.031),circle(k+1,b,.031),circle(k,b,.031))
            m.face(steel,circle(k,a,.073),circle(k+1,a,.073),circle(k+1,a+.236,.073),circle(k,a+.236,.073))
            m.face(rim,circle(k,a+2.76,.09),circle(k+1,a+2.76,.09),circle(k+1,a+2.841,.09),circle(k,a+2.841,.09))
        m.tube(steel,circle(k,.19,.113),circle(k,26.68,.113),.092,5)
        m.tube(light,circle(k,26.74,.109),circle(k+1,26.74,.109),.11,5)
    m.tube(steel,circle(14,.16,.092),circle(14,26.71,.092),.091,6)
    ribbon(m.place(3.755,1.35),63.59,16,H,door=True)
    ribbon(m.place(-5.66,22.46,0,pi),44.51,11,H)
    ribbon(m.place(-28.11,11.905,0,-pi/2),21,5,H)
    # East tower has a narrow slit stair under the curtain wall.
    e=m.place(35.62,5.04,0,pi/2)
    for j in range(7):
        e.panel(mica,0,-.022,j*3.77+.22,7.27,.066)
        e.panel(slate,-1.65,-.042,j*3.77+1.02,1.03,1.35)
    e.box(wall,3.06,-.28,0,.96,.63,26.79)
    m.box(stone,0,9.4,H+.02,19.61,7.6,1.74)
    m.box(light,0,9.4,H+1.77,20.01,7.84,.19)
    m.box(cap,-9.14,14.89,H+.02,8.18,9.07,2.56)
    m.box(light,-9.14,14.89,H+2.59,8.46,9.37,.23)
    fanunit(m,-7.6,9.1,H+1.99,5)
    m.box(iron,1.82,13.66,H+.03,16.91,2.43,.48)
    for x in span(8,2,1.77):m.box(glint,x,13.66,H+.51,1.88,2.33,.09)
    m.box(concrete,-20.05,8.19,H+.02,6.72,7.89,1.97)
    ac_dish(m,-20.63,7.8,H+2.02,1.35,-.58)
def south(m):
    # Southern block carrying the stepped roof wing.
    q=m.place(-1.66,-19.86)
    h=26.68
    building(q,[(-25.92,-7.04),(25.92,-7.04),(25.92,7.04),(-25.92,7.04)],h)
    ribbon(q.place(0,-7.04),51.79,12,h,door=True)
    ribbon(q.place(0,7.04,0,pi),51.75,13,h,continuous=True)
    ribbon(q.place(-25.92,0,0,-pi/2),13.9,4,h)
    s=q.place(25.92,0,0,pi/2)
    # Two folded flights, a landing and a sloping rail in each storey.
    for j in range(7):
        z=.34+j*3.743
        s.panel(mica,0,-.035,z+.02,13.89,.199)
        s.panel(shadow,1.89,-.08,z+.29,7.15,3.33)
        s.box(putty,1.89,-.85,z+.03,7.21,1.79,.31,bottom=True)
        if j==6:continue
        s.box(light,-.848,-.88,z+.18,1.73,1.63,.16,bottom=True)
        s.box(light,4.67,-.88,z+2.0515,1.73,1.63,.16,bottom=True)
        for k in range(2):
            v=1 if k==0 else -1
            t=z+.34+k*1.8715
            mid=-1.278 if k==0 else -.524
            for step0 in range(11):
                x=1.91+v*(step0-5)*.352
                s.box(light,x,mid,t+step0*.17014,.36,.76,.17,bottom=True)
                if step0%3==1:s.box(rail,x,mid-.34,t+step0*.17014,.046,.052,1.076)
            for dy in [-.14,.92]:
                s.tube(rail if dy>0 else concrete,(1.91-1.9*v,mid-.34,t+dy),(1.91+1.9*v,mid-.34,t+1.8715+dy),.047 if dy>0 else .117,5)
        for y0 in [-1.65,-.14]:
            s.box(rail,4.69,y0,z+3.13,1.66,.071,.073)
            s.box(rail,5.34,y0,z+2.21,.071,.072,1.0)
    s.rect_blocker(1.89,-.86,7.23,1.74)
    for x in [-1.76,5.56]:
        s.box(wall,x,-.78,.0,.35,1.64,26.57)
        s.rect_blocker(x,-.78,.35,1.64)
    q.box(cap,-4.16,-2.11,h+.03,11.39,5.66,3.22)
    q.box(light,-4.16,-2.11,h+3.24,11.73,6.03,.20)
    q.box(wall,10.17,1.69,h+.03,11.31,10.45,2.76)
    q.floor(mica,10.17,1.69,h+2.82,11.09,10.37)
    q.box(stone,19.86,.55,21.82,12.34,14.97,1.12)
    fanunit(q,5.61,3.34,h+2.83,4,.96)
    # West connector behind classrooms.
    a=m.place(-14.67,-5.74)
    building(a,[(-7.02,-7.13),(7.02,-7.13),(7.02,7.14),(-7.02,7.14)],26.71)
    ribbon(a.place(-7.02,0,0,-pi/2),14.11,3,26.71)
    ribbon(a.place(7.02,0,0,pi/2),14.11,3,26.71,continuous=True)
    m.floor(paver,6.77,-5.72,.085,28.65,14.01)
    m.floor(paver,-1.71,-29.09,.087,13.61,4.42)
    g=m.place(-1.66,-26.9)
    g.text(gold,'明德楼',0,-2.64,4.062,.51,.371,.891,tol=.007)
    for k in [-1,1]:
        g.box(wall,k*4.7,-1.55,0,.423,.38,3.98)
        g.rect_blocker(k*4.7,-1.55,.43,.41)
def build():
    m=Model('mingde',[-1917,189],8.9,['862952692'])
    north(m);south(m)
    m.export()
stone=mat('CinderBlock','b0b2ac')
mica=mat('Cement','bdbab2')
shadow=mat('RevealDeep','39424b')
if __name__=='__main__':build()
