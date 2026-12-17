"""Qinyuan 25 / 26. Flat tiled wings facing the avenue by Fengyun Theatre.

The two mapped footprints include both returns of each stair court. Derive
the glazing from those returns, retaining the interactive doors on the rear
walk. Room spacing, setback of the rail and planting are estimates from the
resident's street view. No individual condensers on this central-air row.
"""
from math import atan2, cos, floor, hypot, pi, sin
from shapely.geometry import Point, Polygon, LineString
from shapely.geometry.polygon import orient
from geometry import tint
from street_detail import Face
import facade_design as style

ROW={'1114843835','1114843836'}
STREET='586028697'
NOTICE='超速和违停车辆限制入校'
CLEAR='道路狭窄'
FRAME=0x242e35
BISCUIT=0xf6cb94
HEADER=0xddd2bb
SHADOW=0x3b4547
RIM=0xd7d2bf

# The regular roadside planting pattern put three trunks in front of the
# stair court and the flower bed. Keep each mesh and collision ID paired.
REPLANT={(-2068.43,441.35):(-2049.25,442.90),
         (-2062.15,421.64):(-2063.00,413.82),
         (-2062.89,440.71):(-2046.77,440.30)}
LAMP_MOVES={(-2060.24,423.91):(-2056.16,423.36),
            (-2058.40,437.46):(-2053.60,436.80)}


def _street_edge(pack,data,drive):
    """Move both arrays in place, preserving plant type, size and azimuth."""
    for name,groups,plan in (('trees',('plane1','osmanthus'),REPLANT),
                             ('lamps',('lamp',),LAMP_MOVES)):
        source={tuple(p[:2]):p for p in data[name] if tuple(p[:2]) in plan}
        for group in groups:
            for item in pack.instances.get(group,()):
                key=round(item[0],2),round(item[2],2)
                if key not in source:continue
                target=plan[key]
                if drive.distance(Point(target))<.64:
                    raise ValueError('Qinyuan verge moved into traffic at '+str(target))
                item[0],item[2]=target
                source.pop(key)[:2]=target
        if source:
            raise ValueError('Unpaired Qinyuan street fixtures: '+str(list(source)))


def _tile(f,left,right,low,high,h,colour):
    """Continuous ivory ceramic courses across the deep window reveals."""
    if right-left<.001 or high-low<.001:return
    l,b,r,_,_,t,_,_=style.uv(style.tile(style.TILE))
    # Divide on a fixed storey grid so that even the narrowest jambs
    # retain their scale. No bleed from neighbouring cells on the atlas.
    pitch=4.34
    storey=floor((low+.12)/h+.0001)
    origin=storey*h-.12
    ya=b+(t-b)*max(0,(low-origin)/h)
    yb=b+(t-b)*min(1,(high-origin)/h)
    if yb<=ya:raise ValueError('tile crosses a floor')
    v0=tint(colour,.885+.117*min(1.,(low+.12)/(2*h)))
    v1=tint(colour,.885+.117*min(1.,(high+.12)/(2*h)))
    x=left
    while x<right-.0001:
        k=(x+24.0+1.e-5)//pitch
        u=k*pitch-24.
        end=min(u+pitch,right)
        a=l+(r-l)*max(0,(x-u)/pitch)
        e=l+(r-l)*min(1,(end-u)/pitch)
        f.mesh('office').quad(f.p(x,0,low),f.p(end,0,low),f.p(end,0,high),f.p(x,0,high),
                             colour,(a,ya,e,ya,e,yb,a,yb),shade=(v0,v0,v1,v1))
        x=end


def _courses(f,w,y,h,windows,base):
    """Fine horizontal grout, interrupted by each recessed opening."""
    cut=sorted((x-width*.5,x+width*.5,b,b+hh) for x,width,b,hh,_ in windows)
    for j in range(1,15):
        sill=h*j/15
        colour=tint(base,.74 if j%5 else .67)
        left=-w*.5
        for a,b,lo,hi in cut:
            if lo-.02<sill<hi+.02:
                if a-left>.01:f.panel((a+left)*.5,.003,y+sill,a-left,.014,colour)
                left=b
        right=w*.5
        if right-left>.01:f.panel((left+right)*.5,.003,y+sill,right-left,.014,colour)


def _curtain(f,x,b,w,h,seed):
    """Silhouettes of a drawn curtain or a few pieces on the drying rail."""
    dim=(0x34333a,0x16242c,0x454743,0x564943,0x39444a)
    if seed%4 in (1,2):
        side=(-1 if seed&1 else 1)
        width=w*(.18+.065*(seed%5))
        x+=side*(w*.5-width*.5-.007)
        fabric=dim[(seed//5)%len(dim)]
        for j in range(3):
            a=x+width*(-.5+j/3)
            y=b+.025+((seed+j)%3)*.036
            f.panel(a+width/6,-.056,y,width/3,b+h-y-.026,
                    tint(fabric,.64 if j%2 else .92),upper=fabric)
        return
    f.panel(x,-.063,b+h-.092,w,.019,0x404547)
    for j in range(2+seed%3):
        cx=x+((seed//4+j*3)%11-5)*w*.072
        width=min(w*.185,.335)
        top=b+h-.156
        hem=top-h*(.29+.084*((seed+j)%5))
        col=dim[(seed+j)%len(dim)]
        f.panel(cx,-.061,top,.015,.082,col)
        # Folded fabric with sloping shoulders and hems at different levels.
        depth=-.059+j*.003
        f.quad((cx-width*.46,depth,hem),(cx+width*.52,depth,hem+.033),
               (cx+width*.408,depth,top),(cx-width*.39,depth,top),col)
        for sign in (-1,1):
            a=cx+sign*width*.39
            f.quad((a-width*.08,depth,top-.14),(a+width*.08,depth,top-.14),
                   (a+width*.1-sign*.042,depth,top),(a-width*.1-sign*.042,depth,top),col)


def _window(f,x,b,w,h,mode,seed,lamps):
    """Opaque recessed panes. The two light systems share no coplanar faces."""
    l,r,t=x-w*.5,x+w*.5,b+h
    # The inset returns at the top and bottom read from the footpath.
    out=.014
    back=-.095
    f.quad((l,out,b),(l,back,b),(l,back,t),(l,out,t),0x827966)
    f.quad((r,back,b),(r,out,b),(r,out,t),(r,back,t),0x817763)
    f.tiletop(x,(back+out)/2,b,w,out-back,RIM)
    f.tiletop(x,(back+out)/2,t,w,out-back,0x615c55,down=True)
    f.panel(x,.016,b-.023,w+.055,.038,0x9c917f)
    f.panel(x,-.093,b,w,h,FRAME)
    w-=.105
    h-=.109
    b+=.052
    landing=mode in ('stair','landing')
    cols=2 if w<1.64 else (4 if mode=='landing' else 3)
    cut=.0 if mode in ('landing','slot') else .238*h
    if landing:
        # Cool-white circulation lights on the existing day/night glow
        # material. A brighter short fluorescent tube sits over each flight.
        ice=(0xbecfd1,0xbac8c4,0xb0cdd6,0xd4d7ce)[seed%4]
        f.panel(x,-.086,b,w,h,tint(ice,.47),'glow',tint(ice,.78))
        f.panel(x,-.074,b+h*.699,w*.796,.044,0xe9f8ff,'glow')
        if cut:
            f.panel(x,-.072,b+h-cut,w,cut,0x42535a,upper=0x66747a)
            f.panel(x,-.065,b+h-cut+.042,w*.918,.042,0xc6dad6,'glow')
        if mode=='landing' and seed%3==1:
            f.quad((x-w*.5,-.066,b),(x+w*.13,-.066,b),(x-w*.43,-.066,b+h*.57),
                   (x-w*.5,-.066,b+h*.57),0x666c6d)
    else:
        col=(0x495c65,0x425667,0x617078,0x374958,0x717f84,0x536575)[seed%6]
        f.panel(x,-.084,b,w,h,tint(col,.59),upper=tint(col,1.18))
        if mode=='room':
            if seed%8!=1:
                j=(seed//11)%cols
                lamps.append((f.at(0,-.096),x+(j+.5-cols/2)*w/cols,b,w/cols-.026,h-cut,seed))
            if seed%7 in (1,3,4,6):
                room=(0x829997,0x7892b0,0xb1997b,0x69789b)[seed%4]
                f.panel(x,-.081,b,w,h,tint(room,.58),'glow',tint(room,.31))
                j=((seed//7)%cols+.5-cols/2)*w/cols
                f.panel(x+j,-.071,b+.026,w/cols-.065,.104,0x829dab,'glow')
            if seed%5:
                f.panel(x,-.068,b+h-cut+.031,w,cut-.031,0x29353a,upper=0x45515b)
            if seed%9!=2:_curtain(f,x,b,w,h-cut,seed)
    # Aluminium frames sit above all light layers, including the runtime
    # window glow (normal offset 13.2 mm).
    if cut:
        f.panel(x,-.039,b+h-cut-.026,w,.052,FRAME)
        f.panel(x,-.038,b+h-cut-.026,w,.011,0x96a09c)
    for j in range(1,cols):
        a=x+w*(j/cols-.5)
        f.panel(a,-.034,b,.046,h-cut,FRAME)
        f.panel(a+.017,-.031,b,.009,h-cut,0x7f8a8e)
    if mode=='room' and seed%8==0:
        # Inward sliding leaf drawn half open.
        a=x+w*(.5-.57/cols)
        f.panel(a,-.043,b,w*.98/cols,h-cut-.021,0x253139,upper=0x445058)
        f.panel(a-w*.49/cols,-.033,b,.048,h-cut,FRAME)


def _modules(w,front,stair,apron,inner,side,level,h):
    # x centre, width, lower sill and height within the storey, pane type
    if stair:
        for s in (-1,1):
            yield s*w*.233,1.397,1.221 if not level else .77,1.706,'stair'
    elif inner:
        for s in (-1,1):
            yield s*(w*.5-1.47),2.525,1.29 if not level else .48,1.153,'landing'
        step=(w-6.71)/6
        for j in range(6):
            yield (j-2.5)*step,step*.548,1.18 if not level else .987,1.66,'room'
    elif apron:
        # Blank warm tiled end with its small street-side number plate.
        yield side*(w*.5-.668),.963,1.164,1.594,'slot'
    elif front:
        for j in range(12):
            x=(j-5.5)*w/12
            if level<2 and abs(x)<4.625:continue
            yield x,2.29,1.169 if not level else .93,1.702,'room'
    else:
        for j in range(5):
            x=(j-2)*w/5
            mode='stair' if j==2 else 'room'
            yield x,1.497 if mode=='stair' else 1.78,1.17 if not level else .965,1.64,mode


def elevation(f,i,w,front,n,h,seed,lamps,plate):
    """Flat-window row. All offsets fit behind the original stone skirt."""
    height=h*n-.12
    stair=abs(f.s)>.83 and w<10
    inner=f.c<-.83 and w>22.
    apron=f.c<-.83 and w<12.
    side=1 if f.x<(-2055. if i=='1114843835' else -2001.) else -1
    base=HEADER if stair else BISCUIT
    count=0
    for k in range(n):
        y=k*h-.12
        entries=list(_modules(w,front,stair,apron,inner,side,k,h))
        # Clip only the window openings. Room-to-room tile courses stay
        # aligned even where the gallery windows are half a level lower.
        left=-w*.5
        for j,(x,width,b,hh,mode) in enumerate(sorted(entries)):
            l,r=x-width*.5,x+width*.5
            assert l>=left and r<w*.5 and b+hh<h,(i,w,l,r)
            _tile(f,left,l,y,y+h,h,base)
            _tile(f,l,r,y,y+b,h,base)
            _tile(f,l,r,y+b+hh,y+h,h,base)
            _window(f,x,y+b,width,hh,mode,seed*19+k*53+j*97,lamps)
            left=r
        _tile(f,left,w*.5,y,y+h,h,base)
        if inner or apron:_courses(f,w,y,h,entries,base)
        count=max(count,len(entries))
    if stair or inner or apron:
        # Complete both outside corners of the broad eaves, leaving the
        # concave court soffits tucked into the adjacent stair walls.
        extra=.491 if apron else 0.
        f.box(0,.129,height-.284,w+extra*2,.718,.143,0xe0d6c0)
        f.box(0,.176,height-.141,w+extra*2+.046,.678,.12,0x574237)
        f.box(0,.191,height+.081,w+extra*2,.538,.067,0x6d5044)
        if stair:
            side=1 if f.s>0 else -1
            x=-side*(w*.5-.334)
            f.mesh('solid').rod(f.p(x,.048,.96),f.p(x,.048,height-.20),.061,0xc7c2ad,sides=7)
            for j in range(n):
                f.box(x,.056,1.35+j*h,.147,.097,.057,0x757470)
        elif apron:
            x=-side*.36
            f.box(x,.034,3.86,1.293,.065,.431,0x474441)
            plate(f,x,.073,3.899,1.231,.354,'college',style.plate(i))
            # A shallow cornice and thin shadow lines on the end walls.
            for k in range(1,n):
                f.panel(0,.007,k*h-.172,w,.035,0xc3ab8e)
            f.box(0,.077,height+.148,w+.033,.316,.109,0xc1a383)
        else:
            # Dark narrow strip above the two top landings, then the
            # small tiled rain hoods over the ground-level grille.
            for s in (-1,1):
                x=s*(w*.5-1.47)
                f.panel(x,.011,height-1.183,2.51,.565,FRAME,upper=0x526064)
                f.quad((x-1.424,.692,2.913),(x+1.424,.692,2.913),
                       (x+1.424,0,3.23),(x-1.424,0,3.23),0x70493d)
                f.box(x,.358,2.827,2.851,.718,.09,0xcbbca5)
                for j in range(11):
                    f.panel(x+(j-5)*.222,.029,1.153,.022,1.198,SHADOW)
    else:
        f.box(0,.096,height-.026,w+.109,.388,.097,0x675342)
    return count


def _sign(f,data,text,x,d,y,width,height,sub=''):
    px,_,pz=f.p(x,d,y)
    data['signs'].append([text,round(px,4),y,round(pz,4),width,height,
                          round(-f.angle,7),'road',sub])


def _notice(f,data,x):
    """Blue traffic notice with three raised, enamelled roundels."""
    f.box(x,.046,.212,4.506,.056,.591,0x1b4059)
    for y in (.226,.784):f.panel(x,.079,y,4.476,.018,0xd8dad3)
    _sign(f,data,NOTICE,x+.562,.077,.506,3.274,.521)
    for index in range(3):
        a=x-2.018+index*.367
        # The discs sit clear of the text atlas and the separator grille.
        def disc(radius,d,colour):
            c=f.p(a,d,.532)
            rim=[f.p(a+radius*cos(j*pi/10),d,.532+radius*sin(j*pi/10)) for j in range(20)]
            for l,r in zip(rim[-1:]+rim[:-1],rim):f.mesh('solid').tri(c,l,r,colour)
        disc(.159,.079,0xe0e1cd)
        disc(.139,.083,0xbd3828 if index else 0x283a43)
        if index==2:
            f.panel(a,.087,.501,.218,.062,0xfdf1d5)
        elif index==1:
            disc(.105,.087,0xebe9dc)
            f.quad((a-.101,.091,.598),(a+.078,.091,.429),
                   (a+.103,.091,.457),(a-.079,.091,.628),0xaf2a21)
        else:
            f.box(a,.091,.489,.189,.013,.053,0xe4e1cf)
            f.box(a,.091,.542,.113,.013,.044,0xe4e1cf)
            for q in (-.057,.057):f.box(a+q,.09,.46,.036,.015,.031,0xe4e1cf)
        f.panel(a,.079,.298,.148,.023,0xe8e3cb)


def _rail(f,data,length,label,back,block):
    """White separators and a second, open stainless fence at the planting."""
    left,right=-length/2,length/2
    steps=round(length/2.44)
    step=length/steps
    colour=0x9c9f98 if back else 0xe2e5df
    high=1.052 if back else .837
    for j in range(steps+1):
        a=left+j*step
        f.box(a,0,.023,.068,.068,high-.014,colour)
        if not back:
            f.box(a,0,.018,.244,.284,.115,0x3c4244)
            f.box(a,0,.42,.072,.073,.173,0xbc4630)
            f.box(a,0,high+.015,.079,.081,.042,0xb95d47)
    if back:
        for k in range(1,6):
            f.box(0,0,high*k/5,length,.028,.048 if k==5 else .016,colour)
    else:
        for y in (.204,.563,high-.022):
            f.box(0,0,y,length,.054,.048,colour)
        for j in range(steps*8):
            x=(j+.5)*step/8+left
            f.box(x,0,.232,.032,.029,.604,colour)
        if label:_notice(f,data,left+2.46)
    block(data,f,left-.117,right+.117,-.131,.131,high+.035)


def _flowerbed(f,data,collide):
    """Retain a mature street tree inside two stepped cast-stone rings."""
    batch=f.mesh('solid')
    for rad,y,t,col in ((1.634,.012,.37,0xa29b8f),(1.676,.37,.45,0xd2c8b2),
                        (.962,.45,.834,0x9b9384),(1.003,.834,.903,0xc9bfa9)):
        p=Point(f.x,f.z).buffer(rad,quad_segs=8)
        # A single UV-free prism per course. Tile seams are the reveals
        # immediately under each light cap.
        batch.walls(p,y,t,col)
        batch.floor(p,t,col)
    collide(data,f,[(1.68*cos(i*pi/9),1.68*sin(i*pi/9)) for i in range(18)],.456,-.07)
    collide(data,f,[(cos(i*pi/8),sin(i*pi/8)) for i in range(16)],.905,.45)
    for j in range(17):
        a=j*pi*2/17
        px,_,pz=f.p(1.297*cos(a),1.297*sin(a),0)
        f.pack.place('shrub',px,.433,pz,a,.398,.426,.358,0xd1d291)
        px,_,pz=f.p(.708*cos(a),.708*sin(a),0)
        f.pack.place('shrub',px,.892,pz,-a,.327,.454,.311,0x8db781)
        for k in range(3):
            r=1.253+.093*k
            angle=a+(k-1)*.086
            sprig=f.at(r*cos(angle),r*sin(angle),pi/2-angle)
            h=.721+.061*((j+k)%4)
            sprig.panel(0,0,h,.123,.072,0x9c314a,upper=0xd77b85)
            sprig.tiletop(0,0,h+.062,.123,.098,0xc65369)
    p=f.at(1.246,-.241,pi/2+.39)
    p.box(0,0,.374,.057,.064,.973,0x626d71)
    p.box(0,.033,1.026,.926,.079,.652,0x315178)
    _sign(p,data,CLEAR,0,.084,1.51,.899,.308)
    _sign(p,data,'严禁停放',0,.084,1.192,.899,.307)
    # Low garden lamp with a tapered frosted head just inside the coping.
    lamp=f.at(-.694,-.313)
    for a,b,r,t,col,mat in ((.812,1.064,.138,.091,0x43494b,'metal'),
                            (1.064,3.327,.065,.041,0x404343,'metal'),
                            (3.327,3.433,.057,.158,0x555b5b,'metal'),
                            (3.433,3.807,.163,.344,0xe3e9d5,'glow'),
                            (3.807,3.876,.379,.394,0x3e4948,'metal'),
                            (3.876,3.956,.394,.093,0x67706e,'metal')):
        lamp.mesh(mat).rod(lamp.p(0,0,a),lamp.p(0,0,b),r,col,rb=t,sides=9)
    for h in range(4):
        s=lamp.at(0,0,h*pi/2)
        s.mesh('metal').rod(s.p(.159,0,3.415),s.p(.34,0,3.819),.018,0x363e3c,sides=5)


def bake(pack,data,drive,block,collide):
    """Keep both original routes, through traffic and the crosswalk clear."""
    _street_edge(pack,data,drive)
    start=len(data.setdefault('siteSolids',[]))
    road=next(q for w,n,t,q,i in data['roads'] if i==STREET)
    def run(near):
        a,b=min(zip(road,road[1:]),key=lambda pair:abs((pair[0][0]+pair[1][0])*.5-near))
        return Face(pack,(a[0]+b[0])*.5,(a[1]+b[1])*.5,
                    -atan2(b[1]-a[1],b[0]-a[0]))
    west=run(-2072.)
    east=run(-1998.)
    for base,a,b,label in ((west,-10.97,8.014,True),(west,14.16,21.47,False),
                           (run(-2039.),-10.21,5.07,False),
                           (run(-2019.),-6.62,9.416,True),
                           (east,-10.54,.04,False),(east,5.52,11.08,False)):
        mid=(a+b)/2
        _rail(base.at(mid,6.245,pi),data,b-a,label,False,block)
        _rail(base.at(mid,8.343,pi),data,b-a,False,True,block)
    # Reuse the existing tree line. No reroll of any foliage or street lamps.
    trees=data['trees']
    for base,px,pz in ((west,-2065.48,421.62),(run(-1973.),-1975.09,406.97)):
        x,z,r=min(trees,key=lambda q:hypot(q[0]-px,q[1]-pz))
        if hypot(x-px,z-pz)>.61:x,z=px,pz
        ring=Face(pack,x,z,base.angle)
        _flowerbed(ring,data,collide)
        if base is west:
            # Continue the grey approach from the stripes round the planter
            # into the side walk, without painting over the asphalt.
            apron=Polygon([ring.p(u,d,0)[::2] for u,d in
                           ((.6,-6.4),(9.27,-6.4),(9.27,4.78),(.6,4.78))])
            apron=apron.difference(drive.buffer(.043)).difference(Point(x,z).buffer(1.65))
            ring.mesh('slabs').floor(apron,.049,0x98948f,4.3)
    # The two pedestrian crossings have matching breaks in both rails.
    for base,at in ((west,10.88),(east,2.63)):
        for j in range(-6,7):
            base.tiletop(at,j*.815,.084,3.105,.377,0xe1e1d4,'paint')
    for f in (west.at(4.4,10.17),east.at(-.67,10.62)):
        for j in range(9):
            x,_,z=f.p((j-4)*.833,.22*(j%2),0)
            f.pack.place('shrub',x,.016,z,j*.729,.797,.892,.826,0xbcc98e)
    walks=[LineString(style.LINKS[i]['line']) for i in ROW]
    for pts,top,bottom in data['siteSolids'][start:]:
        p=Polygon(pts)
        if not p.is_valid or p.distance(drive)<.086 or min(p.distance(w) for w in walks)<1.32:
            raise ValueError('Check Qinyuan rail placement at '+str(p.centroid))
    print('Qinyuan 25/26: two tile courts,',len(data['siteSolids'])-start,'roadside solids')
