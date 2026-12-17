"""Beichen Building. Two distinct south entrances and rolled concrete eaves.

Use the angled OSM rear wall and both projecting gables. Rebuild the central
five-storey section, the two four-storey wings and the south approach from
the owner's photographs. Mechanical details and the north side are inferred.
"""
from itertools import pairwise
from math import sin,cos,atan2,pi,dist
from random import Random

from shapely.geometry import Polygon, LineString, Point
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

from street_detail import Face
from central_detail import (ART,OLD,LIME,CREAM,CONCRETE,render_wall,part,block,bounds,
                            shape,xy,glass,appliance,stairs,letters,keep_open,clear_items)
from geometry import pair, tint, rings, xz
from east_street import park_cycles

SITE='862959350'
HEIGHT=19.60
A=atan2(8.27,51.18)
X,Z=xz(-2036.97,86.17,-A,31.174,0.)
DOOR=1.15
LAND=.835
SIDE=29.65
SAND=0xc6bcab
EAVE=0xb8aea1
COPPER=0x806647
BASE=0xa49985
DUSK=0x4e4c48


def plan(u,d):return xz(X,Z,-A,u,d)


def local(x,z):
    return ((x-X)*cos(A)-(z-Z)*sin(A),(x-X)*sin(A)+(z-Z)*cos(A))


def cornice(f,l,r,depth,h):
    """Soffit transitions from a shallow reveal to the upturned outer lip."""
    m=f.mesh('solid')
    w=r-l+.82
    back=depth-.87
    f.box((l+r)/2,back-8.05,h-.63,w,16.34,.76,EAVE)
    for i in range(10):
        a=i*pi/20
        b=(i+1)*pi/20
        def pt(x,t):
            return f.p(x,depth-.7+2.08*sin(t),h+.018-1.478*cos(t))
        c=tint(EAVE,.82+i*.024)
        m.quad(pt(l-.41,a),pt(r+.41,a),pt(r+.41,b),pt(l-.41,b),c)
        for side in (l-.41,r+.41):
            m.tri(pt(side,a),pt(side,b),f.p(side,depth-.7,h+.018),SAND)
    f.box((l+r)/2,depth+.258,h+.018,w+.04,2.288,.142,0xb2a999)
    f.box((l+r)/2,depth+1.389,h+.12,w+.05,.085,.072,0xa1988c)


def elevation(f,w,top,levels,seed,*,start=0.):
    render_wall(f,-w/2,w/2,0.,-.06,top,CREAM)
    render_wall(f,-w/2,w/2,.019,-.06,1.32,CONCRETE)
    if w<3.41:return
    count=max(1,round(w/3.72));gap=w/count
    for j in range(count):
        u=-w/2+gap*(j+.5)
        for k in range(levels):
            y=1.474+k*3.61
            if y+2.>top-.16:continue
            if k<start:continue
            glass(f,u,.029,y,min(2.25,gap*.595),1.91,j+k*7+seed,
                  bars=(k==0 and w<34.),light=(j+2*k+seed)%4==0)
            if (j*5+k+seed)%6==0 and gap>=3.6:appliance(f,u+gap*.379,y-.046,.77)


def wall_bay(f,l,r,d,levels,bays,seed,*,main=False,end=False):
    top=18.71 if main else (14.98 if end else 14.40)
    render_wall(f,l,r,d,-.08,top,CREAM)
    render_wall(f,l,r,d+.017,-.08,1.27,CONCRETE,0xbcb9b4)
    f.box((l+r)/2,d+.065,1.24,r-l,.15,.096,SAND)
    if end:
        f.box((l+r)/2,d+.069,4.23,r-l,.168,.113,0xb9ada1)
        f.box((l+r)/2,d+.125,4.18,r-l,.048,.045,0x85786c)
    if main:
        for side in (-1,1):f.box(side*2.14,d+.047,4.39,.048,.065,13.29,0xada599)
    for k in range(levels):
        for j,u in enumerate(bays):
            m=(l+r)*.5
            if not k and ((main and abs(u)<3.8) or (end and abs(u-SIDE)<2.72)):continue
            y=1.48+k*3.53
            if main and k==1 and abs(u)<5.72:y+=.48
            width=(1.32 if main or end else 1.89)
            if main and abs(u)<2.19:width=1.28
            if end and abs(u-m)<.99:width=1.73
            high=1.95 if k!=1 or not main else (1.56 if abs(u)<5.72 else 1.92)
            glass(f,u,d+.027,y,width,high,seed+19*k+j*5+k,
                  bars=k==levels-1 or (k<=1 and not(main and abs(u)<4.8)),
                  light=bool(k and k<levels-1 and (j+k+seed)%3==0))
            if k>0 and (not main or abs(u)>2.25) and (k*5+j*3+seed)%7<4:
                dx=.51 if k%2 else -.33
                f.box(u+dx,d+.237,y-.45,.954,.48,.061,0x75736f,'metal')
                appliance(f.at(0,d+.063),u+dx,y-.393,.96)
                v=u+.5*width+.19
                for a,b in (((u+dx,d+.307,y-.32),(v,d+.236,y-.41)),((v,d+.236,y-.41),(v,d+.114,y+.19))):
                    f.mesh('metal').rod(f.p(*a),f.p(*b),.022,0x827764,sides=5,cap=False)
    for edge in (l+.121,r-.121):
        f.mesh('metal').rod(f.p(edge,d+.095,.25),f.p(edge,d+.095,top-.16),.056,0xd6cabb,sides=6)


def door(f,u,d,y,w):
    f.panel(u,d+.048,y,w+.24,2.99,0x42372d)
    f.panel(u,d+.081,y+.04,w,2.88,0x293b40,'window',0x45545b)
    f.box(u,d+.2,y+2.91,w+.37,.521,.121,COPPER)
    for j in range(5):
        x=u+w*(j-2)/4
        f.box(x,d+.126,y,.084,.095,2.88,0x986849)
    for h in (.12,2.24,2.89):f.box(u,d+.132,y+h,w,.086,.124,0x946245)
    for s in (-1,1):f.box(u+s*.113,d+.247,y+.835,.045,.085,.58,0xdbb779,'metal')
    f.panel(u-w*.317,d+.151,y+1.28,.252,.334,0xece4cd)


def porch(f,data,slots):
    # Four stone piers and a three-bay frieze, independently bowed over each bay.
    first,post=DOOR,4.27
    stairs(f,data,0.,16.83,.91,6.61,.369,6,LAND)
    door(f,0.,first+.054,LAND,3.72)
    for side in (-1,1):
        x=side*2.80
        f.box(x,first+.253,LAND+.919,.667,.129,.963,0x584a35)
        f.panel(x,first+.329,LAND+.944,.63,.917,0xc49a61,'metal')
        for i in range(5):f.panel(x,first+.334,LAND+1.09+.128*i,.42,.017,0x775b38)
    columns=(-6.42,-3.45,3.45,6.42)
    for i,x in enumerate(columns):
        f.box(x,post,LAND,.692,.672,5.382,SAND)
        render_wall(f,x-.346,x+.346,post+.345,LAND,6.19,CONCRETE,0xeee3d5,split=2.4)
        for j in range(5):
            f.panel(x,post+.352,LAND+1.109*j,.696,.014,0x8e8075)
        block(data,shape(f,x-.347,x+.347,post-.352,post+.352),6.2,.12,slots)
    f.box(0,(first+post)/2,4.263,13.55,post-first+.1,.401,0x675a51)
    block(data,shape(f,-6.77,6.77,first,post+1.08),6.23,4.236,slots)
    for k,(l,r) in enumerate(pairwise(columns)):
        span=r-l-.642
        bow=.796 if k==1 else .316
        def depth(t):return post+.36+bow*(1.-(2*t-1.)**2)
        m=f.mesh(ART)
        for j in range(24):
            a,b=j/24.,(j+1)/24.
            p,q=l+.321+a*span,l+.321+b*span
            da,db=depth(a),depth(b)
            f.quad((p,da,4.48),(q,db,4.48),(q,db,6.142),(p,da,6.142),
                   0xa2998b,'solid',(0xa79e93,0xa79e93,0xc8bcac,0xc8bcac))
            f.quad((p,da,4.48),(p,post,4.48),(q,post,4.48),(q,db,4.48),0x645c56)
            f.quad((p,da,6.142),(q,db,6.142),(q,post,6.142),(p,post,6.142),SAND)
            if not j%3:f.panel(p,da+.008,4.48,.014,1.65,0x8d8278)
            for h in (4.493,6.126):
                f.mesh('metal').rod(f.p(p,da,h),f.p(q,db,h),.027,0x837766,sides=5,cap=False)
        pat=max(4,round(span/.452))
        for j in range(pat):
            a=l+.324+span*j/pat
            w=span/pat
            f.box(a,post,4.086,.053,.112,.372,0x6b3e2d)
            f.box(a+.26*w,post+.015,4.22,.48*w,.109,.052,0x673e31)
            f.box(a+.5*w,post+.015,4.22,.052,.116,.162,0x673e31)
        for y in (4.078,4.411):f.box((l+r)/2,post,y,span,.16,.058,0x65382c)
    letters(f,'北辰楼',0.,post+.385,5.369,.781,.847,1.739,0xeece83,0x886337,.102,
            name='simkai',weight=.008,fn=lambda x:.796*(1.-(x/3.129)**2),mat='metal')
    f.box(0,2.82,4.215,5.27,1.869,.052,0xc9b596)
    for x in (-1.62,0,1.62):f.box(x,2.93,4.201,.784,.219,.054,0xf6e1ba,'glow')

    # Low independent door in the eastern four-storey return.
    stairs(f,data,SIDE,3.85,4.71,7.34,.329,5,.785)
    door(f,SIDE,4.952,.785,2.65)
    f.box(SIDE,5.621,3.771,4.384,1.497,.197,0x928575)
    block(data,shape(f,SIDE-2.2,SIDE+2.2,4.88,6.38),3.99,3.764,slots)
    for x in (SIDE-1.886,SIDE+1.886):
        f.panel(x,4.976,3.076,.524,.259,0x564430)
        f.panel(x,4.984,3.091,.487,.213,0xcfa257)
    for x in (-8.13,8.13):
        f.box(x,2.96,LAND,.165,3.343,.38,0xbcaf98)
        block(data,shape(f,x-.116,x+.116,1.205,4.632),LAND+.38,.14,slots)


def mass(f,data,slots):
    original,=[row for row in data['buildings'] if row[3]==SITE]
    ring=original[2]
    assert len(ring)==19 and max(abs(local(*ring[i])[1]) for i in (4,5))<.052
    whole=Polygon(ring).union(shape(f,-9.38,9.38,-1.,DOOR))
    original[2]=bounds(whole)
    block(data,whole.buffer(.068,join_style='mitre'),.52,slots=slots)
    # Four-storey ribbons under five-storey central bay.
    f.mesh('cement').floor(whole,14.46,0xa9a292,7.2)
    f.mesh('solid').walls(whole,14.10,14.88,0xc2b9a8)
    f.mesh('cement').floor(whole.difference(whole.buffer(-.23)),14.89,0xe4dcca)
    for j,(a,b) in enumerate(pairwise(ring+[ring[0]])):
        # South-facing sections are fitted individually below.
        if j in (2,4,6):continue
        w=dist(a,b)
        if w<.067:continue
        g=Face(f.pack,(a[0]+b[0])*.5,(a[1]+b[1])*.5,-atan2(b[1]-a[1],b[0]-a[0]),f.tile)
        elevation(g,w,14.4,4,j)
    f.box(0.,-8.1,14.2,18.74,18.32,4.218,0xd8d1c4)
    f.box(0.,-.035,.09,18.75,1.998,14.32,0xd2cabb)
    for side in (-1,1):
        g=f.at(side*9.38,-7.96,side*pi/2)
        render_wall(g,-9.11,9.11,.013,14.17,18.72,CREAM)
        render_wall(g,-9.11,-7.956,.01,0.,14.17,CREAM) if side>0 else render_wall(g,7.956,9.11,.01,0.,14.17,CREAM)
    wing=f.at(0,-17.32,pi)
    render_wall(wing,-9.39,9.39,.02,14.39,18.79,CREAM)
    for j in range(-3,4):glass(wing,j*2.56,.031,15.69,1.42,1.89,j,bars=True)
    wall_bay(f,-48.227,-31.163,5.203,4,[-46.,-42.97,-39.83,-36.65,-33.49],2,end=True)
    wall_bay(f,-31.17,-9.37,.005,4,[-29.36,-25.62,-22.17,-18.52,-14.9,-11.38],5)
    wall_bay(f,-9.38,9.38,DOOR,5,[-7.755,-5.20,-1.67,0.,1.67,5.2,7.755],4,main=True)
    wall_bay(f,9.37,20.71,.005,4,[11.43,15.32,18.87],7)
    wall_bay(f,20.676,38.628,4.923,4,[22.95,25.94,SIDE,33.36,36.37],3,end=True)
    for q in ((-48.26,-31.128,5.202,15.34),(-9.42,9.42,DOOR,19.36),(20.65,38.69,4.92,15.34)):
        cornice(f,*q)
    for u,d in ((-20.12,-6.),(-10.32,-8.),(15.,-3.),(-42.1,-15.)):
        f.box(u,d,14.46,1.75,1.,.987,0xc0beb4)
        f.box(u,d,15.447,1.84,1.09,.133,0xd5cfc3)
    for u in (-51.5,-2.,2.1):
        f.mesh('metal').rod(f.p(u,-14.,14.5),f.p(u,-14.,20.39 if u>-8 else 16.78),.072,0x6c6660,sides=6)


def yard(f,data,drive):
    cleared=shape(f,-10.,10.,.1,20.).union(shape(f,25.,34.,5.,21.))
    clear_items(f.pack,cleared.buffer(.22))
    keep_open(f.pack,data,cleared,f,[(-13.6,9.4),(-10.431,14.57),(13.297,9.16),(36.441,10.4),
                                    (24.14,12.73),(-30.,15.47)],key='Beichen')
    wide=shape(f,-8.65,8.65,1.25,25.37).union(shape(f,SIDE-3.855,SIDE+3.855,4.94,25.52))
    asphalt=wide.union(shape(f,-9.,SIDE+4.3,13.169,24.69)).difference(drive.buffer(.032))
    paving=asphalt.difference(shape(f,-53.,53.,-30.,1.16))
    pavement=unary_union([Polygon(r) for r in data['water']]).buffer(.05)
    paving=paving.difference(pavement)
    f.mesh('tarmac').floor(paving,.048,0xd7d3ca,7.9)
    rim=paving.difference(paving.buffer(-.142)).difference(drive.buffer(.416))
    f.mesh('cement').floor(rim,.052,0xd3d1ce,2.)
    park_cycles(f,data,13.17,15.25,'02-11-20')
    for x in (-13.,-16.6,-23.5,11.25,14.,17.5,20.,23.6,34.58):
        f.pack.place('shrub',*f.p(x,6.7,.02),.1*x,1.32,.79,1.27)
    for x in (-10.04,10.04,25.16,34.03):
        f.mesh('metal').rod(f.p(x,12.3,.055),f.p(x,12.3,.564),.043,0x373d3b,sides=8)
        f.box(x,12.3,.548,.141,.148,.089,0xf5cea3,'glow')
        f.box(x,12.3,.634,.17,.187,.058,0x484343)
        block(data,shape(f,x-.08,x+.08,12.21,12.39),.69)
    place,=[q for q in data['pois'] if q[0]=='北辰楼']
    place[1:3]=[round(v,3) for v in plan(0,9.01)]
    place[4]=round(-A,5)


def bake(pack,data,drive,slots):
    f=Face(pack,X,Z,A)
    contacts=iter(slots)
    mass(f,data,contacts)
    porch(f,data,contacts)
    assert not list(contacts)
    yard(f,data,drive)
    print('Beichen: south portico, six stone treads and a second five-step entry')
