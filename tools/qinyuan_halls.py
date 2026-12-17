"""Qinyuan courts. Model coordinates are metres, x east and z south.

Campus photographs show pale curved window bands, paired condenser stacks and
a single-storey, round-front common entrance at 36/37. The same type at 33/34
is based on the resident's description. The roof profiles, setbacks, door
widths and landscaping are estimates fitted to the original street geometry.
No image, identifying detail or new material is loaded at runtime.
"""
from math import atan2, cos, hypot, pi, sin
from shapely.geometry import LineString, Point, Polygon
from shapely.geometry.polygon import orient
from geometry import tint
import facade_design as style
from street_detail import Face

# 31, 32, 33, 35, 40 already have enclosed north windows in aerials 37/39.
# 40 uses central air. Do not add condensers or infer the shape of the rest
# of the residence area from a single view of two adjacent buildings.
NORTH={'1316148867','1316148866','1316148865','862959356','1316148868'}
PAIRED={'1316148865','862959355','862959357','862959358'}
# [first building, distance west along its approach, offset toward second,
#  half width of the glazed vestibule, half width of the open front doors].
COURTS=((33,14.80,2.36,4.08,1.73),(36,14.60,1.78,3.46,1.56))
SHELL=0xe1e7e5
BRUSHED=0xa3adaf
INK=0x252f38
STONE=0x52616b
TRIM=0x7d8789
# Coordinates of stock dorm atlas sunroom mullions. Join facets exactly at
# window posts so the glass in each individual sash stays planar.
POSTS=(0,134,252,370,504)


def walls(i,f,width,front):
    return ((i in NORTH and f.c<-.76 and not front) or
            (i in PAIRED and abs(f.c)>.76)) and width>12.


def layout(width,front):
    """Long elevation segments. Plain wall on either side of the door tower."""
    half=width/2
    zones=[]
    if front and width>=32:
        zones.extend(((-half,-4.69),(4.69,half)))
    else:
        zones.append((-half,half))
    for a,b in zones:
        count=max(1,round((b-a)/7.36))
        pitch=(b-a)/count
        gap=min(2.10,pitch*.29)
        for j in range(count):
            yield a+(j+.5)*pitch, pitch-gap, pitch


def arc(width):
    depth=min(.75,width*.14)
    for k in range(9):
        f=(k//4+POSTS[k%4]/504)*.5
        yield (f-.5)*width,depth*(1-(2*f-1)**2)


def _door_stack(f,n,h):
    """Leave both the original 8 m portal and its 5.3 m sign clear."""
    for level in range(n):
        y=h*level-.12
        f.mesh('office').quad(f.p(-4.69,0,y),f.p(4.69,0,y),
                              f.p(4.69,0,y+h),f.p(-4.69,0,y+h),
                              0xeaf4f7,style.uv(style.tile(style.TILE)))
        if level>=2:
            for sign in (-1,1):
                f.panel(1.0*sign,.018,y+.74,1.85,1.96,0x33444d,upper=0x7e9397)
                f.panel(1.0*sign,.033,y+2.25,1.86,.062,0xd6dfdd)
                f.panel(.78*sign,.037,y+.72,.056,1.99,0xd6dfdd)
            f.box(0,.033,y+.64,4.09,.21,.105,0xc3cac9)
    for sign in (-1,1):
        f.box(2.04*sign,.025,2*h-.085,.156,.21,(n-2)*h-.31,SHELL)


def _pane(f,x,d,dx,dd,y,h,k,seed,lamps):
    """Seat a real sash between the two uprights on a facet of the bow."""
    width=hypot(dx,dd)
    u0,u1=POSTS[k%4:k%4+2]
    left=width*(16+118*(k%4)+11-u0)/(u1-u0)
    w=96*width/(u1-u0)
    g=f.at(x,d,-atan2(dd,dx))
    mid=left+w/2
    sill=y+h*(1-305/504)
    high=h*(305-111)/504
    if seed%17==0:
        # A few vent windows hinge outward. In elevation this only changes
        # the reflection. At the courtyard entrance the open return is visible.
        a=mid-w/2;b=mid+w/2
        p=((a,.222,sill),(b,.222,sill),(b,.024,sill+high),(a,.024,sill+high))
        g.quad(*p,0x49616c,'glass')
        g.box(mid,.22,sill-.035,w+.07,.041,.074,BRUSHED)
        for u in (a,b):
            g.mesh('metal').rod(g.p(u,.22,sill),g.p(u,.028,sill+high),
                                .024,0xb4bcb8,sides=4,cap=False)
    elif seed%11<7:
        # InstallWindows in the game selects only some of these quads.
        # No permanent yellow rectangles painted onto the daytime facade.
        lamps.append((g,mid,sill,w,high,seed))


def curved(f,width,n,h,seed,front,split_units,lamps,appliance):
    """Six-storey closed bay assemblies, steel skirting and paired machines."""
    dorm=f.mesh('dorm')
    solid=f.mesh('solid')
    ul,vb,ur,_,_,vt,_,_=style.uv(style.tile(7))
    soffit=h-.12
    height=n*h-.12
    groups=units=0
    if front:_door_stack(f,n,h)
    for j,(cx,w,pitch) in enumerate(layout(width,front)):
        groups+=1
        top=height-.027
        gap=(pitch-w)*.5
        # A shaded service recess links the ends of two curved bands.
        for s in (-1,1):
            sx=cx+s*(pitch+w)*.25
            l,r=sx-gap/2,sx+gap/2
            for level in range(n):
                y=h*level-.12
                lower=0x9facad if level==0 else 0xe6eff0
                f.mesh('office').quad(f.p(l,0,y),f.p(r,0,y),f.p(r,0,y+h),f.p(l,0,y+h),
                                      0xe6f1f3,style.uv(style.tile(style.TILE)),
                                      shade=(lower,lower,0xf8fdff,0xf8fdff))
            if s==-1:
                f.box(l+.043,.032,1.04,.087,.124,top-1.18,0xb6bfbb)
            if split_units:
                scale=min(1.,(gap-.144)/.88)
                for level in range(1,n):
                    # Maintain a gap for the vertical pipe between the units.
                    appliance(f,sx-s*.047,level*h+.292,scale)
                    units+=1
            else:
                for level in range(1,n):
                    f.panel(sx,.023,level*h+.98,gap*.58,1.43,0x49616a,upper=0x899a9d)
                    f.panel(sx,.035,level*h+2.06,gap*.6,.058,SHELL)
        # Straight ground floor behind vertical grilles. All geometry here
        # stays inside the 110 mm stone skirt. The upper floor bows above it.
        for s in (-1,1):
            x=cx+s*w*.25
            dorm.quad(f.p(x-w*.25,0,-.12),f.p(x+w*.25,0,-.12),
                      f.p(x+w*.25,0,soffit),f.p(x-w*.25,0,soffit),
                      0xabbabe,style.uv(style.tile(7)))
        for k in range(25):
            f.panel(cx-w*.5+(k+.5)*w/25,.062,1.060,.033,soffit-1.15,0x555f61,upper=0x8d9590)
        f.panel(cx,.075,2.18,w,.065,0x707c7b)
        profile=list(arc(w))
        for k,((x,a),(x1,b)) in enumerate(zip(profile,profile[1:])):
            l,r=cx+x,cx+x1
            u0,u1=POSTS[k%4:k%4+2]
            u=ul+(ur-ul)*u0/504.
            t=ul+(ur-ul)*u1/504.
            for level in range(1,n):
                y=level*h-.12
                code=seed+j*43+level*29+k*101
                col=(0xf6ffff,0xeaf5fc,0xf2fcff,0xeefbfc)[(seed+level+j)%4]
                low=tint(col,.946)
                dorm.quad(f.p(l,a,y),f.p(r,b,y),f.p(r,b,y+h),f.p(l,a,y+h),
                          col,(u,vb,t,vb,t,vt,u,vt),shade=(low,low,col,col))
                _pane(f,l,a,r-l,b-a,y,h,k,code,lamps)
                # Thin projected sill and its shadow above the pale spandrel.
                y+=h*.331
                f.quad((l,a+.052,y),(r,b+.052,y),(r,b+.052,y+.085),(l,a+.052,y+.085),
                       0x838f92,shade=(0x77868a,0x77868a,0xd4dddc,0xd4dddc))
            for y,down,col in ((soffit,True,0x7c898d),(height,False,0xc4cece)):
                points=[f.p(l,a,y),f.p(r,b,y)]
                if b>.0001:points.append(f.p(r,0,y))
                if a>.0001:points.append(f.p(l,0,y))
                if down:points.reverse()
                if len(points)==3:solid.tri(*points,col)
                else:solid.quad(*points,col)
            f.quad((l,a+.042,height-.15),(r,b+.042,height-.15),
                   (r,b+.042,height+.055),(l,a+.042,height+.055),SHELL)
            f.quad((l,a+.034,soffit),(r,b+.034,soffit),
                   (r,b+.034,soffit+.18),(l,a+.034,soffit+.18),0xa9b6b7)
    return groups*2,units


def gable(f,w,h,n):
    """Pale solid end with one reveal per floor and a folded double eave."""
    mat=f.mesh('office')
    for level in range(n):
        y=h*level-.12
        m=max(2,round(w/5.2))
        for j in range(m):
            a=(j/m-.5)*w;b=((j+1)/m-.5)*w
            col=0xe7f1f0 if level else 0xa8b2b1
            mat.quad(f.p(a,0,y),f.p(b,0,y),f.p(b,0,y+h),f.p(a,0,y+h),col,style.uv(style.tile(style.TILE)))
        if level:
            f.panel(0,.011,y,w,.042,0x839191)
            f.panel(0,.012,y+.042,w,.033,0xf0f1ea)
    for side in (-1,1):
        f.panel(side*(w*.5-.14),.016,1.05,.11,h*n-1.48,0xb4c1c3)
    top=h*n-.12
    f.box(0,.113,top-.33,w+.14,.44,.161,0xaab8b8)
    f.box(0,.124,top+.01,w+.29,.58,.125,0xe6eae4)


def dormer(f,w,top,front):
    """Small gabled roof light and thin rails along the dark tiled roof."""
    if w<43:return
    h=top+.64
    co=f.at(-.04*w if front else .04*w,-1.14)
    for s in (-1,1):
        side=co.at(s*1.94,0,s*pi/2)
        side.panel(2.58*s,0,h-.04,5.16,1.70,0x60666b)
        co.panel(.682*s,.013,h+.38,.96,1.025,0x3e515a,upper=0x708894)
        for j in range(6):
            co.panel(.682*s,.051,h+.405+j*.162,.93,.065,0x617176)
        co.box(1.78*s,.033,h,.217,.146,1.646,0xe0e6e2)
    co.panel(0,0,h-.02,3.88,1.72,0xe0e4de)
    co.mesh('solid').tri(co.p(-1.94,0,h+1.7),co.p(1.94,0,h+1.7),co.p(0,0,h+2.58),SHELL)
    for left,right,a,b in ((-2.2,0,1.705,2.679),(0,2.2,2.679,1.705)):
        co.quad((left,.209,h+a),(right,.209,h+b),(right,-5.17,h+b),(left,-5.17,h+a),0x404753)
        co.quad((left,.209,h+a-.174),(right,.209,h+b-.174),
                (right,.209,h+b),(left,.209,h+a),0xcdd4d1)
        co.quad((right,.209,h+b-.174),(left,.209,h+a-.174),
                (left,0,h+a-.174),(right,0,h+b-.174),0x818888)
    for s in (-1,1):
        lo,hi=sorted((s*(w*.5-.54),2.51*s))
        f.box((lo+hi)/2,-.28,h+.292,hi-lo,.019,.022,0x6a7274)
        count=max(1,round((hi-lo)/3.3))
        for j in range(count+1):
            f.panel(lo+j*(hi-lo)/count,-.28,h-.035,.024,.35,0x5c6363)


def _vertices(f,points):
    return [[round(x,5),round(z,5)] for x,_,z in (f.p(a,d,0) for a,d in points)]


def _collide(data,f,points,top,bottom):
    data.setdefault('siteSolids',[]).append([_vertices(f,points),round(top,4),round(bottom,4)])


def _block(data,f,l,r,back,front,top,bottom=-.07):
    _collide(data,f,[(l,back),(r,back),(r,front),(l,front)],top,bottom)


def _upper_solids(data):
    # Use the final facade footprint, after street clearance. Avoid expanding
    # the collision skirt at foot level or renumbering legacy breakable walls.
    for name,top,p,i,_ in data['buildings']:
        if i not in PAIRED|NORTH:continue
        poly=orient(Polygon(p),sign=1)
        points=list(poly.exterior.coords)
        for a,b in zip(points,points[1:]):
            w=hypot(b[0]-a[0],b[1]-a[1])
            f=Face(None,(a[0]+b[0])*.5,(a[1]+b[1])*.5,pi-atan2(b[1]-a[1],b[0]-a[0]))
            front=f.c>.76
            if not walls(i,f,w,front):continue
            bottom=(top+.12)/round(top/3.26)-.12
            for cx,width,pitch in layout(w,front):
                outline=[(cx+x,d+.04) for x,d in arc(width)]
                outline+=[(cx+.5*width,-.02),(cx-.5*width,-.02)]
                _collide(data,f,outline,top+.055,bottom)

# The passage runs east to west. All x/d below are relative to the centre
# of the curved lintel: x positive towards the second hall, d toward the road.
REAR=-5.54
SAG=1.30
FLOOR=.049
HEIGHT=3.10
HEAD=2.40


def _outline(f,l,r,radius):
    coords=[(l,REAR),(r,REAR),(r,-SAG),(radius,-SAG)]
    coords.extend((radius*t/8.,-SAG*(t/8.)**2) for t in range(7,-9,-1))
    coords.append((l,-SAG))
    return _vertices(f,coords)


def _stone(f,l,r,d,y,h,colour=STONE):
    # Each stainless-steel reveal falls at a 600 mm stone panel joint.
    n=max(1,round((r-l)/.61))
    if r-l<.015:return
    for k in range(n):
        a=l+(r-l)*k/n
        b=l+(r-l)*(k+1)/n
        c=tint(colour,(.99,1.06,.94,1.03)[k%4])
        f.mesh('office').quad(f.p(a,d,y),f.p(b,d,y),f.p(b,d,y+h),f.p(a,d,y+h),
                              c,style.uv(style.tile(style.GRANITE)))
        if k:f.panel(a,d+.009,y,.012,h,INK)
    for k in range(1,round(h/.33)):
        f.panel((l+r)/2,d+.010,y+k*.33,r-l,.010,INK)


def _wing_face(f,d,l,r,data):
    # The inside of each wing has its own darker returns. Translucent panels
    # on both sides of the hall enclose the desk while keeping clear sightlines.
    n=max(1,round((r-l)/2.94))
    for j in range(n):
        left=l+(r-l)*j/n;right=l+(r-l)*(j+1)/n
        w=right-left
        x=.5*(left+right)
        f.box(x,d,.021,w,.22,.83,STONE)
        f.box(x,d,2.57,w,.22,.67,STONE)
        f.box(left+.114,d,.047,.228,.26,2.58,STONE)
        f.box(right-.103,d,.047,.206,.26,2.58,STONE)
        _stone(f,left,right,d+.121,.061,.73)
        _stone(f,left,right,d+.121,2.61,.59)
        f.box(x,d+.025,.805,w-.34,.264,.072,TRIM)
        f.box(x,d+.025,2.516,w-.34,.254,.081,TRIM)
        f.panel(x,d, .871,w-.42,1.65,0x708586,'glass')
        f.box(x,d+.038,2.12,w-.32,.098,.060,BRUSHED)
        f.box(x,d+.013,.866,.061,.076,1.70,BRUSHED)
        # A shallow grille return on the outer face of the high windows.
        count=max(3,round((w-.47)/.132))
        for k in range(count):
            f.panel(x+(w-.47)*((k+.5)/count-.5),d+.092,.853,.029,1.72,0x909e9f)
    _block(data,f,l,r,d-.133,d+.133,HEIGHT)


def _roof(f,l,r,radius,data):
    points=_outline(f,l,r,radius)
    data.setdefault('siteSolids',[]).append([points,4.08,HEIGHT])
    base=Polygon(points)
    f.mesh('solid').floor(base,4.06,0x707a80)
    f.tiletop((l+r)/2,(REAR-SAG)/2,HEIGHT,r-l,-REAR-SAG,0x9faaa9,down=True)
    # Keep the same central roof line over the front doors. Twenty-four
    # shallow stone panels pick up individual highlights along the curve.
    for j in range(24):
        a=radius*(j/12.-1.)
        b=radius*((j+1)/12.-1.)
        p=-SAG*(a/radius)**2
        q=-SAG*(b/radius)**2
        angle=-atan2(q-p,b-a)
        w=hypot(b-a,q-p)
        side=f.at((a+b)/2,(p+q)/2,angle)
        _stone(side,-w/2,w/2,0,HEIGHT,.964,tint(STONE,(1.,.915,1.07)[j%3]))
        side.panel(-w/2,.013,HEIGHT,.013,.966,INK)
        side.box(0,.005,HEIGHT-.042,w+.019,.156,.081,0x93a0a2)
        side.box(0,.007,4.036,w+.018,.167,.085,INK)
        points=[f.p(a,-SAG,HEIGHT),f.p(b,-SAG,HEIGHT)]
        if q>-SAG+.0001:points.append(f.p(b,q,HEIGHT))
        if p>-SAG+.0001:points.append(f.p(a,p,HEIGHT))
        if len(points)==3:f.mesh('solid').tri(*points,0xb8c2c0)
        else:f.mesh('solid').quad(*points,0xb8c2c0)
    for a,b in ((l,-radius),(radius,r)):
        _stone(f,a,b,-SAG+.14,HEIGHT,.964)
        f.box((a+b)/2,-SAG+.041,4.023,b-a+.04,.245,.091,INK)
        f.box((a+b)/2,-SAG+.041,HEIGHT-.033,b-a+.04,.23,.09,TRIM)
    for s in (-1,1):
        # Close the return between the recessed curve and the wing's stone.
        f.box(s*radius,-SAG+.035,HEIGHT-.043,.082,.235,1.024,0x495863)
    reverse=f.at(0,REAR,pi)
    _stone(reverse,-r,-l,.149,HEIGHT,.964)
    reverse.box(-(l+r)/2,.062,4.03,r-l+.04,.26,.105,INK)
    # Actual soffit seams, recessed perimeter trim, evenly spaced lamps.
    for j in range(1,4):
        f.tiletop((l+r)/2,REAR+1.054*j,HEIGHT-.009,r-l,.018,0x6b7375,down=True)
    for s in (-1,1):
        f.tiletop(s*radius*.91,-2.723,HEIGHT-.009,.022,3.99,0x62696b,down=True)
    for x in (-radius*.63,0,radius*.63):
        for d in (-1.08,-3.02,-4.79):
            f.box(x,d,HEIGHT-.057,.689,.269,.054,BRUSHED)
            f.box(x,d,HEIGHT-.073,.571,.208,.028,0xffedb6,'glow')
    for a,b in ((l,-radius),(radius,r)):
        for k in range(max(1,round((b-a)/2.2))):
            x=a+(k+.5)*(b-a)/max(1,round((b-a)/2.2))
            f.box(x,-3.332,HEIGHT-.042,.44,.202,.037,0xffefd1,'glow')


def _threshold(f,radius,gap,data,first):
    face=-.562
    for s in (-1,1):
        x=s*(radius-.226)
        f.box(x,face-.232,.018,.481,.65,HEIGHT,INK)
        _stone(f,x-.242,x+.242,face+.117,.053,HEIGHT-.08,0x45515b)
        f.box(x,face+.081,.046,.512,.109,.154,TRIM)
        f.box(x,face+.077,2.946,.501,.103,.091,TRIM)
        # Infill between the curved edge and the recessed sliding door.
        x=s*(radius-.19)
        f.box(x,(-SAG+face)/2-.061,.039,.40,SAG+face+.137,HEIGHT-.035,STONE)
        _block(data,f,x-.198,x+.198,-SAG-.06,face+.11,HEIGHT)
        x=s*(radius-.486+gap)*.5
        w=radius-.486-gap
        f.panel(x,face,.09,w,HEAD-.09,0x517489,'glass')
        f.box(x,face,.062,w,.13,.087,TRIM)
        f.box(x,face+.012,1.117,w,.052,.158,0x9aced6)
        f.box(x,face+.029,1.064,w,.063,.032,0xe5ecea)
        f.box(x,face+.029,1.293,w,.063,.023,0xe5ecea)
        # Polished vertical reveals and brushed handles on parked leaves.
        for u in (s*gap,s*(radius-.495)):
            f.box(u,face,.049,.068,.111,HEAD-.014,BRUSHED,'metal')
        f.box(s*(gap+.113),face+.117,.867,.039,.041,.698,BRUSHED,'metal')
        for h in (.908,1.511):
            f.box(s*(gap+.113),face+.060,h,.037,.129,.045,BRUSHED,'metal')
        _block(data,f,x-w/2-.034,x+w/2+.034,face-.065,face+.142,HEAD)
    f.box(0,face,HEAD,radius*2-.63,.186,.107,0xa8b5b8,'metal')
    f.box(0,face,HEIGHT-.103,radius*2-.63,.197,.10,TRIM)
    f.panel(0,face-.01,HEAD+.10,radius*2-.72,HEIGHT-HEAD-.19,0x668897,'glass')
    f.box(0,face,2.683,2.52,.167,.418,0x83979d)
    for s in (-1,1):
        f.box(1.236*s,face,2.47,.039,.092,.572,BRUSHED,'metal')
    _block(data,f,-radius,radius,face-.102,face+.099,HEIGHT,HEAD)
    x,y,z=f.p(0,face+.101,2.683)
    data['signs'].append([f'沁园{first}、{first+1}栋',round(x,4),y,round(z,4),
                          2.44,.383,round(-f.angle,7),'qinyuan',''])
    f.box(0,face,.048,2.*gap,.167,.006,BRUSHED)
    f.tiletop(0,face-.41,.053,2.*gap-.15,.571,0x655555)
    for s in (-1,1):
        x=s*(radius-.146)
        f.box(x,REAR+.111,.041,.34,.34,HEIGHT,STONE)
        _block(data,f,x-.17,x+.17,REAR-.059,REAR+.281,HEIGHT)
    f.box(0,REAR+.032,2.81,radius*2-.27,.278,.325,STONE)
    _block(data,f,-radius,radius,REAR-.043,REAR+.235,HEIGHT,2.81)


def _inside(f,limit,radius,data,first):
    # The cabinet and bench face each other from the sides of the passage,
    # well clear of the two original dorm approach lines. Numbered plates use
    # the same readable address atlas as the matching exterior doors.
    x=limit-.371
    f.box(x,-3.38,.065,.434,2.46,2.34,0x596570)
    _block(data,f,x-.226,x+.226,-4.61,-2.15,2.415)
    g=f.at(x-.219,-3.38,-pi/2)
    for row in range(4):
        for col in range(5):
            x0=(col-2)*.476
            y=.205+row*.537
            c=(0x9caeac,0xcabca4,0xbac9c0,0xb1bbbf)[(row*3+col*5)%4]
            g.panel(x0,.005,y,.454,.521,c)
            g.panel(x0+.129,.019,y+.319,.062,.081,0x384951)
            g.panel(x0-.091,.019,y+.354,.153,.046,0xf1ecdd)
    for side,number in ((-1,first),(1,first+1)):
        code=next(i for i,row in style.LINKS.items() if row['name']==f'沁园{number}栋')
        # Address labels are on the inside face of the pierced wall. They
        # identify the flanking wings without creating a false door prompt.
        plaque=f.at(side*(radius-.88),REAR+.172,0)
        plaque.box(0,0,2.786,1.296,.056,.314,0x566063)
        plaque.mesh('college').quad(plaque.p(-.628,.037,2.80),plaque.p(.628,.037,2.80),
                                    plaque.p(.628,.037,3.086),plaque.p(-.628,.037,3.086),
                                    0xffffff,style.uv(style.plate(code)))
    if limit-radius>4.:
        centres=(radius+1.61,limit-2.49)
    else:
        centres=(radius-.96,)
    for x in centres:
        d=REAR+.61
        for j,c in enumerate((0xb78758,0xc39264,0xae7c50,0xc38c5c)):
            f.box(x,d-.18+.12*j,.439,1.93,.108,.081,c)
        for j,c in enumerate((0xa5724c,0xb6845b,0xc39264)):
            f.box(x,d-.216,.583+j*.12,1.92,.052,.111,c)
        for s in (-1,1):
            f.box(x+s*.73,d,.051,.105,.459,.41,0x344249)
            f.box(x+s*.73,d-.202,.39,.072,.038,.512,0x3b4a50)
        _block(data,f,x-.965,x+.965,d-.243,d+.243,.936,.047)


def _tile(f,l,r,back,front,mat,slot,col,y,scale=3.2):
    """A non-repeating border and whole courses inside a single atlas cell."""
    nx=max(1,round((r-l)/scale))
    nz=max(1,round((front-back)/scale))
    for j in range(nx):
        for k in range(nz):
            a=l+(r-l)*j/nx
            b=l+(r-l)*(j+1)/nx
            p=back+(front-back)*k/nz
            q=back+(front-back)*(k+1)/nz
            f.mesh(mat).quad(f.p(a,q,y),f.p(b,q,y),f.p(b,p,y),f.p(a,p,y),
                             col,style.uv(style.tile(slot)))


def _garden(f,l,r,radius):
    # The red/grey court stops before the first row of existing street trees.
    # A central pale panel and two narrow edging courses sit flush at grade.
    left=max(l+.41,-4.29)
    right=min(r-.41,5.07)
    _tile(f,l+.094,r-.094,REAR,-.571,'college',style.PAVERS,0xe2e3d9,FLOOR)
    for back,front,c in ((-.571,2.53,0xc493a1),(2.53,5.46,0xe3f3ff),(5.46,12.31,0xbc909f)):
        # Ten brick lengths per repeat, aligned with the door threshold.
        u=(right-left)/2.29; v=(front-back)/2.29
        f.mesh('slabs').quad(f.p(left,front,.046),f.p(right,front,.046),
                             f.p(right,back,.046),f.p(left,back,.046),
                             c,(0,0,u,0,u,v,0,v))
    for d in (2.46,5.46):
        f.tiletop((left+right)/2,d,.049,right-left,.085,0xa49187)
    for s,x in ((-1,left),(1,right)):
        f.tiletop(x,6.,.05,.132,12.71,0xb4b3aa)
        for k in range(13):
            f.tiletop(x-s*.154,k*.94,.049,.089,.731,0xa78879)
    # A planted strip with inset concrete stepping stones along the south wing.
    for k in range(10):
        x=right+(r-right)*.47
        f.tiletop(x,.71+k*1.167,.041,min(.64,(r-right)*.57),.682,0xb4b5a9)
    for s,wall,edge in ((-1,l,left),(1,r,right)):
        for j in range(max(1,round(abs(edge-wall)/1.49))):
            x=edge+s*(.612+j*1.49)
            if abs(wall-x)<.39:continue
            for k in range(7):
                if (j+k)%4==0 or (j>1 and k in (3,4)):continue
                d=.111+k*1.60
                px,_,pz=f.p(x,d,.08)
                sc=.76+.214*((k+j*3)%3)
                f.pack.place('shrub',px,.018,pz,.441*k,sc,sc*1.47,sc,0xd9eba6)
    # Two pruned shrubs framing the low return and the glass lobby.
    for s in (-1,1):
        for j in range(2):
            x=s*(radius-.19+j*.295)
            d=.158-j*.313
            px,_,pz=f.p(x,d,0)
            f.pack.place('shrub',px,.061,pz,1.71*j,.74,1.32-j*.27,.76,0xc0dfac)


def frame(pack,data,first,distance,offset):
    """West-facing entrance aligned with the original walk, not map north."""
    names=(f'沁园{first}栋',f'沁园{first+1}栋')
    az=[q[6] for q in data['signs'] if q[0] in names and q[7]=='campus']
    assert len(az)==2,names
    angle=-atan2(sum(sin(a) for a in az),sum(cos(a) for a in az))-pi/2
    start=next(row['line'][0] for row in style.LINKS.values() if row['name']==names[0])
    f=Face(pack,*start,angle).at(offset,distance)
    walls=[]
    for name in names:
        ring=next(p for n,h,p,i,c in data['buildings'] if n==name)
        local=Polygon([((x-f.x)*f.c-(z-f.z)*f.s,(x-f.x)*f.s+(z-f.z)*f.c) for x,z in ring])
        cut=local.intersection(LineString([(-35.,-3.41),(35.,-3.41)]))
        assert not cut.is_empty,name
        walls.append((cut.bounds[2] if name==names[0] else cut.bounds[0]))
    return f,walls[0]-.031,walls[1]+.031


def bake(pack,data,drive):
    """Append after facade_skin.paths, once the final placements are known."""
    data['pairedHalls']=[]
    _upper_solids(data)
    for first,distance,offset,radius,gap in COURTS:
        f,l,r=frame(pack,data,first,distance,offset)
        points=_outline(f,l,r,radius)
        footprint=Polygon(points)
        assert l<-radius-.62 and r>radius+.62 and footprint.is_valid
        assert footprint.distance(drive)>.45
        assert not any(footprint.distance(Point(x,z))<size+.35 for x,z,size in data['trees'])
        assert not any(footprint.distance(Point(x,z))<.37 for x,z,*_ in data['lamps'])
        px,_,pz=f.p(0,2.1,0)
        yaw=round(-f.angle,6)
        name=f'沁园{first}、{first+1}栋连廊'
        data['pairedHalls'].append([name,points,[round(px,4),round(pz,4)],yaw])
        _roof(f,l,r,radius,data)
        for a,b in ((l,-radius),(radius,r)):
            _wing_face(f,-SAG,a,b,data)
            _wing_face(f.at(0,REAR,pi),0,-b,-a,data)
        _threshold(f,radius,gap,data,first)
        _inside(f,r,radius,data,first)
        _garden(f,l,r,radius)
        print(name,round(footprint.area,1),'m2',round(2*gap-.068,2),'m clear')
    import qinyuan_avenue
    qinyuan_avenue.bake(pack,data,drive,_block,_collide)
