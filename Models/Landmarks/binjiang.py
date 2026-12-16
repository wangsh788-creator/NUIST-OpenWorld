"""Binjiang North/South wings and open square. Field references 22 and 44,
OpenStreetMap outline 862959375. Dimensions are fitted to the available views."""
from facades import *
wall=mat('WhiteTile','dededa')
mist=mat('Frosted','e4edf0','glass')
parapet=mat('Weathering','a3a39f')
grille=mat('SteelGrille','586362','metal')
glass=mat('Sage','66818a','glass')
cool=mat('Florescent','d5e9ff','glow')
stucco=mat('Ceramic','e6e3dc')
ac=mat('Compressor','bcbdba')
greenfield=mat('Court','376d59')
back=mat('Shoreline','ced4ce')
charcoal=mat('SlateJoint','888581')
ash=mat('BasaltEdge','686e70')
slab=mat('StoneCurb','bcbab1')
r=random.Random(613)
height=23.58
def air(s,x,z):
    s.box(ac,x,-.31,z,.96,.52,.66,bottom=True)
    s.panel(slate,x-.13,-.58,z+.073,.58,.50)
    for j in range(3):s.panel(rail,x-.13,-.591,z+.16+j*.143,.59,.038)
def run(s,length,rows=6,bays=9,back=False,low=False,sound=False):
    pitch=(length-.94)/bays
    for j in range(rows):
        h=.92+3.83*j
        s.panel(parapet,0,-.015,h+2.73,length-.3,.066)
        if j in (0,2,5):s.box(wall,0,-.105,h+2.89,length-.14,.316,.14,bottom=True)
        for k,mid in enumerate(span(bays,pitch)):
            if j==0 and low and k in [bays//2,bays//2-1]:continue
            wnd=pitch*(.72 if low else .84);z=h+(1.11 if low else .15)
            windows(s,mid,z,wnd,1.17 if low else 2.01,r,cols=4 if pitch>3.9 else 3,lightChance=.075,framed=False,palette=(deep,glass,sky,glass,sea),blinds=not low)
            if not back:
                if low and k%3==2 and j%2==0:air(s,mid-.91,h+.03)
                if not low and k%3==0 and j%3==1:air(s,mid-.89,h-.66)
            if k%2==1 and not low and j==0:
                s.box(light,mid+pitch*.49,-.08,0,.3,.24,height)
    if low:
        storefront(s.place(-pitch*.51,0),6.5,.12,3.38,4)
        s.box(silver,-pitch*.51,-1.25,3.51,7.28,2.79,.25,bottom=True)
        s.box(sky,-pitch*.51,-1.27,3.76,6.95,2.32,.1)
    s.box(parapet,0,-.126,height-.71,length+.02,.44,.66)
    s.box(light,0,-.16,height-.06,length+.18,.53,.14)
def beams(s,w,d,z,n,ny,h=1.11):
    for a in [-1,1]:
        s.box(wall,a*(w/2-.11),0,z,.23,d,h)
        s.box(wall,0,a*(d/2-.11),z,w,.23,h)
    for x in span(n,w/(n+1)):s.box(wall,x,0,z+h-.54,.236,d-.43,.54,bottom=True)
    for y in span(ny,d/(ny+1)):s.box(light,0,y,z+h-.66,w-.46,.26,.44,bottom=True)
def parapets(s,w,d,z):
    s.floor(light,0,0,z+.015,w-.18,d-.18)
    for side in [-1,1]:
        s.box(parapet,side*(w/2-.12),0,z,.28,d,.66)
        s.box(parapet,0,side*(d/2-.12),z,w,.28,.66)
    for dx in span(3,w/3):s.floor(putty,dx,0,z+.024,.092,d-.32)
def stairsign(m,side):
    # The north crown has two projecting staircase towers and a gap of five decks.
    x=.47+side*10.76;u=m.place(x,29.99,0,pi)
    m.box(wall,x,27.09,0,4.25,9.3,height+1.93)
    m.box(light,x,27.09,height+1.93,4.43,9.42,.19)
    m.box(dark,x,26.94,height+2.12,3.94,8.93,.08)
    m.building_blocker(x,27.09,4.25,9.3)
    u.box(slate,0,-1.8,height-2.35,4.04,.23,3.65)
    u.panel(glass,0,-1.943,height-2.17,3.71,3.29)
    for dx in span(3,.97):u.panel(frame,dx,-1.97,height-2.23,.051,3.41)
    for z in (height-1.64,height+.37):u.panel(rim,0,-1.981,z,3.79,.075)
    if side==1:
        for j,c in enumerate('滨江楼'):u.text(iron,c,0,-1.823,height-4.29-2.34*j,1.03,1.12,1.7,'msyhbd.ttc',tol=.006)
    # Two-panel slit windows visible from the bridge.
    e=m.place(x-side*2.125,27.09,0,-side*pi/2)
    for y in range(6):windows(e,-side*2.13,1.03+y*3.8,.61,1.16,r,cols=1,framed=False)
def central(m):
    # Open north and south bridges. At grade a continuous passage goes through the courtyard.
    for x in [-10.08,11.18]:
        m.box(stucco,x,7.65,-.07,5.49,23.97,height+.07)
        m.building_blocker(x,7.65,5.49,23.97)
        s=m.place(x,7.65)
        for side in [-1,1]:
            g=s.place(side*2.745,0,0,side*pi/2)
            for k in range(6):
                z=3.83*k
                g.panel(dark,0,-.02,z+.79,23.04,2.44)
                g.panel(glass,0,-.044,z+.87,22.97,2.12)
                g.box(light,0,-.139,z+.16,23.38,.37,.73)
                for j in span(6,3.78):g.panel(rail,j,-.067,z+.89,.09,2.25)
            for j in [-11.6,-3.88,3.88,11.6]:g.box(wall,j,-.22,0,.53,.49,height)
        parapets(s,5.5,23.93,height)
    for mid in [20.64,-5.41]:
        g=m.place(.51,mid)
        for j in range(1,7):
            z=j*3.83
            g.box(light,0,0,z-.49,16.3,5.73,.5,bottom=True)
            g.box(slate,0,0,z+.005,16.13,5.61,.039)
            if j==6:continue
            for side in [-1,1]:
                r0=g.place(0,2.77*side)
                r0.box(warm,0,0,z+.065,16.15,.126,.49)
                for k in span(13,1.226):r0.box(grille,k,0,z+.54,.042,.056,.58)
                r0.box(rail,0,0,z+1.12,16.24,.101,.072,bottom=True)
                r0.box(cool,0,-.66*side,z+3.24,1.81,.16,.062,bottom=True)
        for x in [-7.6,7.6]:g.box(wall,x,0,0,1.28,5.82,height);g.building_blocker(x,0,1.28,5.82)
        g.box(back,0,0,23.0,16.42,5.83,.67,bottom=True)
        g.floor(putty,0,0,23.7,15.8,5.28)
    m.floor(greenfield,.51,7.4,.101,14.64,20.47)
    m.floor(tile,.51,21.64,.109,13.66,9.51)
    for side in [-1,1]:
        stairsign(m,side)
        # Inset volume beside the stairwell
        m.box(wall,.54+side*6.51,-13.3,0,5.13,10.1,height)
        m.building_blocker(.54+side*6.51,-13.3,5.13,10.1)
    # Small upper landing backs the covered south entrance
    s=m.place(.54,-15.03)
    s.box(light,0,0,3.43,13.88,13.44,height-3.43,bottom=True)
    for side in [-1,1]:
        q=s.place(0,6.72*side,0,pi if side>0 else 0)
        run(q.place(0,0,3.83),13.79,5,4,True)
    beams(s,13.8,13.37,height,6,3,1.83)
    m.floor(putty,.55,-11.85,.11,7.84,24.16)
    m.box(wall,.52,-21.88,3.21,17.22,3.71,.41,bottom=True)
    for x in (-6.4,7.48):
        m.cyl(putty,x,-23.33,.03,.24,3.26,n=10)
        m.rect_blocker(x,-23.33,.5,.5)
def north(m,side):
    x=22.01*side+side*11.66+.51
    y=24.32-side*.56
    g=m.place(x,y)
    g.box(wall,0,0,-.08,42.18,12.22,height+.08)
    g.building_blocker(0,0,42.18,12.22)
    parapets(g,42.16,12.24,height)
    g.box(stucco,9.07*side,7.04,0,19.17,1.95,height)
    g.building_blocker(9.07*side,7.04,19.17,1.95)
    for x1,wid,n,y1 in [(-10.67*side,19.9,4,6.11),(9.07*side,19.17,4,8.015)]:
        run(g.place(x1,y1,0,pi),wid,6,n,False,True)
    run(g.place(0,-6.11),42.18,6,10,True)
    e=g.place(21.09*side,0,0,pi/2*side)
    for j in range(6):
        windows(e,1.73*side,1.14+j*3.79,1.63,1.13,r,cols=2)
        if j<4:windows(e,-2.65*side,1.03+j*3.82,1.03,1.48,r,cols=1)
    g.box(putty,9.08*side,7.04,height,19.19,1.97,.84)
    for dx in [-10,4]:fanunit(g,dx,1,height+.015,2,.85)
def south(m,side):
    # The south arms are splayed by roughly ten degrees, forming a shallow fan.
    s=m.place(.51+side*33.05,-16.82,0,-side*math.radians(10.8))
    s.box(stucco,0,0,-.08,44.5,20.68,height+.08)
    s.building_blocker(0,0,44.5,20.68)
    s.floor(putty,0,0,height+.02,44.5,20.68)
    for k in [-1,1]:
        g=s.place(0,k*10.34,0,pi if k>0 else 0)
        run(g,44.31,6,10,True,False)
        for u in span(6,8.59):g.box(wall,u,-.16,0,.37,.51,height)
    g=s.place(22.25*side,0,0,pi/2*side)
    run(g,20.64,6,5,True,False)
    g.box(putty,0,-.19,height,20.61,.4,.64)
    beams(s,44.5,20.62,height,24,4,1.93)
    s.box(parapet,side*16.19,4.06,height,9.36,7.39,3.18)
    s.box(light,side*16.19,4.06,height+3.18,9.51,7.54,.24)
    fanunit(s,side*16.19-3.4,4.06,height+3.43,5,1.03)
    # Recess between the splayed wing and the passage
    m.box(stucco,side*10.34+.51,-12.91,0,6.31,16.32,height)
    m.building_blocker(side*10.34+.51,-12.91,6.31,16.32)
def plaza(m):
    # Local walking surface, within the road boundaries.
    m.floor(back,.52,-32.5,.079,23,22)
    m.floor(slab,.52,-48.36,.08,65,9.93)
    m.floor(slab,.52,30,.087,17,13.36)
    for dx in [-1,1]:
        p=m.place(.52+dx*14.1,-33.72)
        p.floor(slab,0,0,.094,5.23,19.84)
        for y in [-3.5,6.37]:p.floor(ash,0,y,.107,4.95,.17)
    for x in span(7,3.27,.52):m.floor(charcoal,x,-32.4,.084,.033,21.89)
    for y in span(7,3,-32.47):m.floor(charcoal,.52,y,.085,22.92,.035)
    for x in [-9.37,10.41]:
        for y in [-41.77,-34.03]:m.floor(red,x,y,.094,.57,.57)
    for x in [-27.64,28.33]:
        m.floor(slab,x,5.31,.093,25.3,25)
        m.floor(slab,x,27.88,.075,10.3,24.2)
    m.floor(tile,.47,23.69,.081,21.27,17.91)
def build():
    m=Model('binjiang',[-2848,774],30,['862959375'])
    for k in [-1,1]:
        north(m,k)
        south(m,k)
    central(m)
    plaza(m)
    m.export()
if __name__=='__main__':build()
