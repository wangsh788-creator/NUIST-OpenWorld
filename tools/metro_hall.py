"""Furniture and bespoke graphics for the two elevated stations.

All surfaces are in metres and use the same station-local frame as metro.py.
Keep the lane centres clear in the static asset. The UE runtime adds readers,
moving leaves and fare checks to all three lanes at each end of the hall.
"""
from math import pi,ceil
from itertools import pairwise
from metro_surfaces import AREAS,WIDTH,HEIGHT
from metro import PLATFORM as P,HALL as H,CENTRE as C,STAIR_MID as ST,WALKING,OUTER

STEEL=0x92a6b0
CHROME=0xc4cfd0
INK=0x1a303f
BLUE=0x264c62
DARK=0x354e5d
BLACK=0x11222b
WHITE=0xf6f4e8
LED=0xfff6df
JADE=0x52ffbe
ORANGE=0xef7627
GOLD=0xffc550
GLASS=0x77b5c2
SIDES=(-1,1)

def art(f,key,x,z,y,w,h,plane='wall',col=0xffffff):
    """Local +z faces the reader. On the floor, forward is -z."""
    a,b,c,d=AREAS[key]
    edge=3
    u,U=(a+edge)/WIDTH,(a+c-edge)/WIDTH
    v,V=1-(b+edge)/HEIGHT,1-(b+d-edge)/HEIGHT
    corners=((-1,-1),(1,-1),(1,1),(-1,1))
    if plane=='wall':
        verts=[f.pos(x+i*w*.5,z,y+j*h*.5) for i,j in corners]
    else:
        k=1 if plane=='roof' else -1
        verts=[f.pos(x+i*w*.5,z+k*j*h*.5,y) for i,j in corners]
    mat='metrotiles' if key in ('stone','ceiling') else 'metrohall'
    f.batch(mat).quad(*verts,col,(u,V,U,V,U,v,u,v))

def poster(f,key,x,z,y,w,h,lit=True):
    f.box(x,z,y,w+.108,.119,h+.108,INK)
    f.box(x,z+.051,y,w+.045,.043,h+.045,CHROME)
    art(f,key,x,z+.081,y,w,h)
    if lit:f.box(x,z+.058,y+h/2+.035,w+.007,.069,.016,LED,'glow')

def tiles(f,x0,x1,z0,z1,y,roof=False):
    x0,x1=sorted((x0,x1))
    z0,z1=sorted((z0,z1))
    n=max(1,round((x1-x0)/(3.33 if roof else 2.42)))
    m=max(1,round((z1-z0)/(3.32 if roof else 2.42)))
    w,d=(x1-x0)/n,(z1-z0)/m
    for i in range(n):
        for j in range(m):
            x,z=x0+(i+.5)*w,z0+(j+.5)*d
            art(f,'ceiling' if roof else 'stone',x,z,y,w,d,'roof' if roof else 'floor')

def gate_bank(f,s):
    # Local z > 0 is the paid side.  The central clear width is 3.33 m.
    g=f.relative(f.lateral(11.68,s),f.bridge,s*pi/2)
    for side in SIDES:
        for u in (1.815,2.957):
            x=side*u
            for h,w,d,t,c in [(.087,.269,1.91,.17,DARK),(.525,.26,1.889,.751,STEEL),
                              (.923,.29,1.957,.154,INK),(1.034,.283,1.956,.083,CHROME),
                              (1.079,.261,1.845,.029,BLACK)]:
                g.box(x,0,H+h,w,d,t,c)
            g.block(x,0,.302,1.971,H,1.12)
            for k in SIDES:
                g.box(x+k*.132,0,H+.715,.012,1.91,.048,ORANGE)
                g.box(x+k*.132,0,H+.298,.014,1.482,.185,DARK)
                g.box(x+k*.138,0,H+.598,.029,.114,.797,INK)
                g.box(x+k*.139,.042,H+.585,.023,.54,.647,GLASS,'glass')
                g.box(x+k*.144,.042,H+.89,.025,.55,.034,0x6dd9db)
                # A reader sits above the direction indicator at both ends.
                end=g.relative(x,.951*k,0 if k==1 else pi)
                ok=(k==side)
                end.box(0,.009,H+.729,.216,.063,.274,INK)
                art(end,'arrows' if ok else 'stop',0,.048,H+.729,.194,.194)
                end.box(0,.019,H+.93,.256,.038,.047,JADE if ok else 0xff685a,'glow')
                end.box(0,-.283,H+1.105,.238,.331,.048,DARK)
                art(end,'tap',0,-.283,H+1.134,.218,.235,'floor')
                end.box(0,-.062,H+1.106,.192,.04,.018,JADE if ok else 0xfda173,'glow')
                for j in range(3):
                    end.box(0,.002,H+.239+j*.056,.15,.02,.025,BLACK)
        # Paid-side signs read exit on the right, entry on the left.
        p=g.relative(side*2.383,0,0 if side>0 else pi)
        for j in (-1,1):
            a=p.relative(0,j*2.03)
            art(a,'floor_out' if side>0 else 'floor_in',0,0,H+.04,.589,.71,'floor')
        for j in SIDES:
            g.box(side*2.383,1.16*j,H+.022,.802,.049,.033,0xf2c051 if side>0 else 0x3eaaa8)
        g.box(side*2.379,0,H+3.21,1.025,.165,.668,INK)
        for k in SIDES:
            r=g.relative(side*2.379,0,0 if k>0 else pi)
            art(r,'way_out' if side>0 else 'way_in',0,.094,H+3.21,.968,.58)
        g.box(side*2.964,0,H+3.279,.133,.191,.83,DARK)
        g.box(side*2.916,0,H+2.907,.067,.227,.097,JADE,'glow')
        # Glass panels return to the bridge wall, leaving the whole lane clear.
        g.tube_rail((side*3.054,-2.31,H),(side*3.054,2.31,H),1.185,1.61,True)
        g.block(side*3.054,0,.108,4.62,H,1.19)
    key=('exit_nuist' if f.nuist else 'exit_west') if s<0 else 'exit_east'
    g.box(0,0,H+3.204,3.677,.178,.751,INK)
    g.box(0,0,H+2.831,3.49,.073,.022,LED,'glow')
    art(g,key,0,.099,H+3.205,3.55,.71)
    art(g.relative(0,0,pi),'entrance',0,.099,H+3.205,3.55,.71)
    for k in SIDES:
        g.box(k*1.774,0,H+3.643,.059,.118,.219,STEEL)
        art(g.relative(k*.855,k*1.761,0 if k>0 else pi),'bag',0,0,H+.041,.612,.695,'floor')

def ticket_machine(t,x):
    # Ticket collection slot, card reader and a recessed touch display.
    t.box(x,0,H+1.008,.958,.737,2.012,CHROME)
    t.box(x,0,H+.089,.966,.779,.17,DARK)
    t.box(x,.372,H+1.457,.882,.044,.921,INK)
    t.box(x,.39,H+1.909,.876,.081,.067,ORANGE)
    t.box(x,.396,H+1.771,.65,.031,.04,JADE,'glow')
    art(t,'ticket',x-.091,.407,H+1.391,.563,.559)
    t.box(x+.31,.399,H+1.438,.144,.052,.234,DARK)
    art(t,'tap',x+.31,.441,H+1.441,.137,.157)
    t.box(x,.431,H+1.006,.922,.203,.064,DARK)
    t.box(x,.478,H+1.04,.87,.07,.021,STEEL)
    t.box(x,.381,H+.688,.777,.039,.49,STEEL)
    t.box(x-.089,.401,H+.68,.489,.041,.148,INK)
    t.box(x-.089,.423,H+.748,.425,.035,.026,JADE,'glow')
    t.box(x-.089,.45,H+.596,.487,.136,.049,DARK)
    t.box(x+.252,.403,H+.681,.133,.048,.173,DARK)
    for j in range(4):t.box(x,.375,H+.251+j*.029,.664,.027,.012,DARK)

def ticket_office(f,s):
    # Unpaid side along the south bridge wall; no machine on the stair landing.
    t=f.relative(f.lateral(19.41,s),f.bridge+2.71,pi)
    t.box(0,-.344,H+1.342,3.367,.092,2.702,BLUE)
    t.block(0,.079,3.38,.965,H,2.8)
    for i in (-1,0,1):ticket_machine(t,i*1.042)
    for j in SIDES:t.box(j*1.641,.045,H+1.067,.095,.899,2.141,INK)
    t.box(0,.081,H+2.073,3.366,.988,.123,BLUE)
    t.box(0,.485,H+2.003,3.15,.082,.036,LED,'glow')
    poster(t,'sales',0,.42,H+2.485,3.179,.683)
    t.tactile(0,1.031,3.239,.264,H+.012,True)
    # The opposite window carries an illuminated exhibition board.
    a=f.relative(f.lateral(19.41,s),f.bridge-3.004)
    poster(a,'welcome' if s<0 and f.nuist else 'travel',0,0,H+1.583,3.301,1.652)
    a.block(0,0,3.451,.175,H,2.442)
    for x in SIDES:
        a.box(x*1.47,0,H+.425,.149,.175,.85,STEEL)
        a.box(x*1.47,0,H+.086,.289,.271,.17,DARK)

def service(f):
    # Freestanding service island with counters and wrap-around clerestory.
    b=f.bridge
    k=f.relative(C,b+6.37,pi)
    k.block(0,0,4.506,2.751,H,2.902)
    for y,w,d,h,c in [(.09,4.229,2.489,.18,DARK),(.58,4.25,2.484,.84,BLUE),
                      (.956,4.273,2.503,.093,ORANGE),(1.05,4.505,2.759,.132,CHROME),
                      (2.491,4.36,2.61,.224,DARK),(2.66,4.549,2.816,.199,BLUE),
                      (2.802,4.476,2.701,.114,STEEL)]:
        k.box(0,0,H+y,w,d,h,c)
    k.box(0,-1.167,H+1.756,4.055,.06,1.327,GLASS,'glass')
    for j in SIDES:
        k.box(j*2.028,0,H+1.756,.045,2.379,1.327,GLASS,'glass')
        for sign in SIDES:k.box(j*2.048,sign*1.192,H+1.79,.071,.078,1.4,STEEL)
        k.box(j*1.491,1.155,H+1.739,1.069,.048,1.28,GLASS,'glass')
        k.box(j*.949,1.16,H+1.737,.069,.058,1.275,STEEL)
        k.box(j*.614,.422,H+1.239,.09,.146,.294,DARK)
        k.box(j*.614,.422,H+1.514,.672,.097,.417,INK)
        k.box(j*.614,.479,H+1.573,.21,.026,.045,STEEL)
        k.box(j*1.982,0,H+2.357,.112,2.36,.056,LED,'glow')
        side=k.relative(j*2.156,0,-j*pi/2)
        art(side,'information',0,.044,H+2.552,.97,.372)
        art(side,'alert',0,.023,H+.623,.453,.453)
    k.box(0,1.166,H+2.304,1.899,.049,.159,GLASS,'glass')
    k.box(0,1.34,H+2.475,4.486,.149,.603,INK)
    art(k,'information',0,1.424,H+2.46,1.238,.55)
    for j in SIDES:k.box(j*1.474,1.418,H+2.494,1.114,.033,.06,JADE,'glow')
    k.box(0,1.28,H+1.932,3.967,.05,.027,0x809fa8)
    # Ticket assistance button on the counter. Bulletins beyond the island.
    k.rod((.795,.957,H+1.127),(.795,.957,H+1.178),.07,0xffb14a,sides=10,cap=True)
    for s in SIDES:
        a=f.relative(f.lateral(ST,s),b+6.54,pi)
        poster(a,'welcome' if s==1 and f.nuist else 'cloud' if s<0 else 'radar',0,0,H+1.58,3.486,1.741)
        art(a.relative(0,0,pi),'travel',0,.083,H+1.58,3.479,1.738)
        for j in SIDES:
            a.box(1.509*j,0,H+.381,.113,.139,.759,STEEL)
            a.box(1.509*j,0,H+.08,.411,.504,.144,DARK)
        a.block(0,0,3.636,.536,H,2.534)
        # Both sides of the original route holders have readable station maps.
        for j in SIDES:
            m=f.relative(f.lateral(1.832,s),b-s*6.19,-j*pi/2)
            art(m,'nuist_map' if f.nuist else 'xie_map',0,.082,H+1.33,2.936,1.149)
            m.box(0,.076,H+.735,2.963,.043,.034,ORANGE)

def ceiling(f):
    # Cut the reflected ceiling plan around the actual holes of both stairs.
    a,b=f.half,f.bridge
    tiles(f,-14,8.46,-a+.175,a-.175,H+.021)
    tiles(f,-9.767,4.217,-a+.218,a-.218,10.197,True)
    for s in SIDES:
        i,j=f.lateral(WALKING,s),f.lateral(8.438,s)
        for v,w in ((-a+.198,b-16.82),(b-3.19,a-.198)):
            tiles(f,i,j,v,w,10.197,True)
        dest=f.left if s<0 else f.right
        tiles(f,f.lateral(8.51,s),dest+s*2.96,b-3.108,b+3.108,H+.008)
        tiles(f,f.lateral(8.51,s),dest+s*2.96,b-3.106,b+3.106,H+3.664,True)
        z=b+s*2.31
        f.box(C,z,10.062,13.652,.394,.204,DARK)
        f.box(C,z,9.95,13.652,.118,.034,CHROME)
        for j in range(-2,3):
            f.box(C+2.345*j,z,9.918,2.004,.204,.042,LED,'glow')
            f.box(C+2.345*j,z+.177*s,9.923,2.217,.039,.045,0x9cbbcc)
        # Recessed light clusters and return grilles over the concourse.
        for z in (b+3.969,b+9.421,b-7.875,b-13.28):
            x=C+s*2.674
            for j in (-1,1):
                f.box(x+j*.485,z,10.133,.716,1.176,.088,DARK)
                f.box(x+j*.485,z,10.083,.629,1.09,.036,LED,'glow')
            v=x+1.345*s
            f.box(v,z,10.156,.81,1.254,.064,BLUE)
            for i in range(6):f.box(v+.117*(i-2.5),z,10.109,.048,1.175,.047,STEEL)
    # Longitudinal conduits, hanging bars and lit piers below the tracks.
    for k in SIDES:
        x=C+k*4.12
        for za,zb in ((-a+17.029,b-3.516),(b+3.316,a-17.029)):
            f.box(x,(za+zb)*.5,10.056,.291,zb-za,.266,STEEL)
            f.box(x,(za+zb)*.5,9.916,.199,zb-za,.035,DARK)
            for i in range(int((zb-za)/3.018)):
                f.box(x,za+(i+.5)*3.018,9.878,.121,2.62,.058,LED,'glow')
        for z in (-a+21.45,a-21.45):
            u=C+3.84*k
            f.block(u,z,.836,.811,H,3.845)
            f.box(u,z,H+1.883,.743,.722,3.766,WHITE)
            for h,w,ht,col in [(.196,.817,.39,DARK),(1.62,.777,.157,ORANGE),(1.778,.774,.112,DARK),
                               (3.45,.898,.358,CHROME),(3.692,1.297,.149,DARK)]:
                f.box(u,z,H+h,w,w,ht,col)
            for j in SIDES:
                f.box(u+.378*j,z,H+2.47,.036,.176,1.064,LED,'glow')
                m=f.relative(u,z,pi if j==-1 else 0)
                art(m,'alert' if j==1 else 'emergency',0,.379,H+1.089,.423,.423)
    for k in SIDES:
        z=k*(a-17.063)
        g=f.relative(C,z,pi if k>0 else 0)
        poster(g,'xie_line' if not f.nuist else 'nuist_line',0,.06,H+2.968,8.284,.754)
        for j in SIDES:
            poster(g,'radar' if j>0 else 'cloud',j*3.246,.075,H+1.516,3.269,1.654)

def stair_lighting(f,s):
    b=f.bridge
    x=f.lateral(ST,s)
    g=f.relative(x,b-16.8)
    # Descending passengers can see the split between the two exits.
    g.box(0,13.481,9.896,4.216,.187,.794,DARK)
    art(g.relative(0,13.376,pi),'both',0,0,9.896,3.828,.665)
    g.box(0,13.381,9.486,3.953,.115,.043,LED,'glow')
    for side in SIDES:
        u=2.003*side
        for (v,y),(w,k) in pairwise(((0,P),(5.97,9.39),(7.62,9.39),(13.59,H))):
            g.beam((u,v,y+.148),(u,w,k+.148),.041,.054,LED,'glow')
            g.beam((u,v,y+.968),(u,w,k+.968),.036,.036,ORANGE)
        m=g.relative(1.946*side,-.36,pi)
        m.box(0,0,P+.65,.316,.167,1.287,STEEL)
        m.box(0,0,P+1.28,.319,.181,.054,ORANGE)
        art(m,'down',0,.091,P+1,.29,.192)
        g.block(1.946*side,-.36,.326,.185,P,1.31)
        for v in (-.762,6.771):
            art(g.relative(1.338*side,v,pi),'caution',0,0,(P if v<0 else 9.39)+.038,.94,.437,'floor')
        art(g,'up',1.222*side,14.731,H+.039,.971,.535,'floor')
    # Silver lining and orange light band on the outside of the second flight.
    q=f.relative(f.lateral(8.265,s),b-9.93,s*pi/2)
    q.box(0,0,10.711,12.806,.093,.677,STEEL)
    q.box(0,.052,10.633,12.666,.019,.145,ORANGE)
    q.box(0,.053,11.023,12.739,.038,.053,LED,'glow')
    poster(q,'nuist_line' if f.nuist else 'xie_line',-s*2.105,.09,11.624,6.472,.876)

def platform(f,s):
    # Keep every one of the sixteen door gaps centred on the real car layout.
    b=f.bridge
    L=lambda u:f.lateral(u,s)
    doors=sorted(s*(k*19.84+off) for k in [-2,-1,0,1] for off in [-7.2,-2.4,2.4,7.2])
    limits=[-49.308]+[v+d for v in doors for d in (-1.134,1.134)]+[49.308]
    for a,c in zip(limits[::2],limits[1::2]):
        n=ceil((c-a)/3.724)
        for j in range(n):
            w=(c-a)/n
            u=L(1.642)
            v=a+(j+.5)*w
            m=f.relative(u,v,-s*pi/2)
            m.block(0,0,w,.161,P,1.243)
            m.box(0,0,P+.118,w,.15,.223,DARK)
            m.box(0,0,P+.658,w,.028,.913,GLASS,'glass')
            m.box(0,0,P+1.157,w,.105,.123,INK)
            m.box(0,0,P+1.219,w,.143,.056,CHROME)
            m.box(0,0,P+.872,w,.035,.061,ORANGE)
            for j2 in SIDES:
                m.box((w/2-.058)*j2,0,P+.656,.11,.155,1.18,STEEL)
                m.box((w/2-.125)*j2,0,P+1.155,.121,.129,.039,JADE,'glow')
            m.box(0,0,P+.638,.339,.058,.835,INK)
            art(m,'alert',0,.038,P+.717,.271,.271)
            m.box(0,.039,P+.443,.072,.042,.073,0xff5847)
    tiles(f,L(2.167),L(WALKING),-49.512,49.512,P+.0065)
    for a,c in ((-49.512,b-16.809),(b-3.207,49.512)):
        tiles(f,L(WALKING),L(8.413),a,c,P+.0065)
    for v in (-24.91,13.134,30.773):
        key='nuist_line' if f.nuist else 'xie_line'
        g=f.relative(L(8.045),v,s*pi/2)
        if v>25:
            poster(g,'cloud' if s<0 else 'radar',0,.003,P+2.023,3.994,1.861)
        elif v<0:
            poster(g,key,0,.006,P+1.891,5.816,.785)
        else:
            poster(g,'welcome' if f.nuist else 'travel',0,.003,P+2.028,3.828,1.869)
    for v in (-35,-24.65,14,31):
        g=f.relative(L(7.637),v-1.293,s*pi/2)
        art(g,'seat',0,.142,P+.739,.279,.246)
        for k in SIDES:
            g.box(1.288*s+k*1.599,.228,P+.564,.06,.084,.238,CHROME)
            g.box(1.288*s+k*1.599,.227,P+.688,.082,.474,.055,INK)
    # Next-stop and exit signs across the unobstructed lane approaching the stair.
    z=b-13.428
    m=f.relative(L(3.092),z)
    m.box(0,0,P+3.259,2.29,.147,.823,INK)
    art(m,'down',0,.081,P+3.263,2.166,.738)
    art(m.relative(0,0,pi),'north' if s==1 else 'south',0,.081,P+3.263,2.166,.738)
    for j in SIDES:
        m.box(j*.849,0,P+4.186,.052,.055,1.115,STEEL)
    m.box(0,0,P+2.856,2.035,.169,.039,LED,'glow')
    # Suspended light strips with black louvres along the outer edge.
    for j in range(14):
        z=(j-6.5)*6
        u=L(6.508)
        f.box(u,z,16.962,.47,5.756,.141,DARK)
        f.box(u,z,16.887,.224,5.471,.038,LED,'glow')
        for k in SIDES:
            f.box(u+.176*k,z,16.874,.047,5.634,.048,CHROME)
            f.box(u,z+k*2.288,17.451,.045,.057,1.003,STEEL)

def furnish(f):
    ceiling(f)
    service(f)
    for s in SIDES:
        gate_bank(f,s)
        ticket_office(f,s)
        stair_lighting(f,s)
        platform(f,s)
