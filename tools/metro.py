"""Build the S8 viaduct, NUIST and Xiejiadian stations and their walkable approaches.

Map data © OpenStreetMap contributors (ODbL 1.0). The rail alignment follows way
689950571; station platforms are made tangent to it and are modelled by hand.
Architecture deliberately abstracts measurements, exterior / interior fittings,
and a few access ramps. This scene is for a game, not for travel or surveying.

World x east, z south, y up. Local station axes: u to the right of northbound
passengers, v towards the rear of their train. Passenger-floor arrays are in
[x,z,y] order. Their widths are full widths, longitudinal ends are square.
"""
import math
import json
from dataclasses import dataclass
from bisect import bisect_right
from itertools import pairwise
from math import sin, cos, pi, hypot, atan2, dist
import source_map
from geometry import MapPack, ROOT, xz, pair, tint, sub, mul, cross, norm, plus, Polygon

PLATFORM=12.4
TRACK=11.30
BEDS=10.98
HALL=6.38
GAP=5.55
CENTRE=-GAP/2
EDGE=1.51
OUTER=8.50
WALKING=4.22
STAIR_WIDTH=OUTER-WALKING
STAIR_MID=(WALKING+OUTER)*.5
PAVE=0xd5d2c9
TILE=0xe4e2d8
CONCRETE=0xbab8b1
WARM=0xf5f2ea
FRAME=0xa5afb6
IRON=0x435667
DARK=0x273945
DEEP=0x16262e
PANEL=0x25718b
RIBBON=0xf3762e
YELLOW=0xf7ce57
SIGNAL=0xe8fbff
GLASS=0x76adbe
BLUETRIM=0x6c99c4
ASSETS=ROOT/'Play/assets'
STOP_INFO=[
    ('信息工程大学','NUIST','7998496375',.247,47.2,7.0,-50.16,47.35,1,-1),
    ('卸甲甸','XIEJIADIAN','7998501058',.253,43.5,0,-39.54,37.03,-1,-1)
]
def rounded(p):
    return [round(float(v),4) for v in p]
def lengths(p):
    t=[0.]
    for a,b in pairwise(p):
        t.append(t[-1]+dist(a,b))
    return t
def between(a,b,t):return tuple(x+(y-x)*t for x,y in zip(a,b))
def units(a,b):
    return tuple((v-u)/dist(a,b) for u,v in zip(a,b))
def route_geometry(stations):
    raw=source_map.points('689950571')
    # A straight central zone at each station prevents carriages clipping
    # the edge. Hermite arcs between checkpoints retain smooth tangents.
    checkpoints=[];tangents=[]
    def cp(p,yaw=None):
        checkpoints.append(tuple(p))
        tangents.append(None if yaw is None else (sin(yaw),-cos(yaw)))
    def stop(s):
        for v in (80,0,-80):cp(s.plan(0,v),s.yaw)
    for p in raw[7:11]:cp(p)
    stop(stations[0])
    for p in raw[14:17]:cp(p)
    stop(stations[1])
    for p in raw[18:22]:cp(p)
    for i,p in enumerate(checkpoints):
        if tangents[i] is None:tangents[i]=units(checkpoints[max(0,i-1)],checkpoints[min(i+1,len(checkpoints)-1)])
    out=[]
    for j,(a,b) in enumerate(pairwise(checkpoints)):
        l=dist(a,b)
        n=math.ceil(l/27)
        for k in range(n):
            t=k/n;t2=t*t;t3=t*t2
            out.append(rounded([a[q]*(2*t3-3*t2+1)+l*tangents[j][q]*(t3-2*t2+t)+b[q]*(3*t2-2*t3)+l*tangents[j+1][q]*(t3-t2) for q in range(2)]))
    out.append(rounded(checkpoints[-1]))
    d=lengths(out)
    for s in stations:s.distance=d[out.index([s.x,s.z])]
    return out,d

@dataclass
class Frame:
    """A reusable local frame for both longitudinal and cross-station features."""
    m: MapPack
    D: dict
    x: float
    z: float
    yaw: float
    def plan(self,u,v):
        return xz(self.x,self.z,self.yaw,u,v)
    def pos(self,u,v,h):
        return pair(self.plan(u,v),h)
    def waypoint(self,u,v,h):
        return rounded((*self.plan(u,v),h))
    def batch(self,mat='solid'):
        return self.m.at(self.x,self.z,mat)
    def box(self,u,v,y,w,d,h,col,mat='solid',bottom=True):
        self.batch(mat).cube(*self.pos(u,v,y),w,h,d,col,self.yaw,base=bottom)
    def deck(self,u0,u1,v0,v1,h,thick=.42,col=PAVE):
        self.box((u0+u1)/2,(v0+v1)/2,h-thick*.5,u1-u0,v1-v0,thick,col)
        # End the thin soffit blockers before each ramp nose. The collision
        # solver probes the front axle at the chassis centre height.
        if v1-v0>6:self.block((u0+u1)/2,(v0+v1)/2,u1-u0,v1-v0-5.96,h-thick,.087)
        self.floor((u0+u1)/2,v0,h,(u0+u1)/2,v1,h,u1-u0)
    def floor(self,u0,v0,h0,u1,v1,h1,w):
        self.D['floors'].append(rounded((*self.plan(u0,v0),h0,*self.plan(u1,v1),h1,w)))
    def block(self,u,v,w,d,base,h):
        ps=[self.plan(u+du*w/2,v+dv*d/2) for du,dv in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        self.D['obstacles'].append([[rounded(p) for p in ps],round(base+h,4),round(base,4)])
    def circle(self,u,v,r,base,h):
        self.D['circles'].append(rounded((*self.plan(u,v),r,base+h,base)))
    def rod(self,a,b,r,col,rb=None,sides=6,cap=False,mat='solid'):
        # Flat-shaded caps need dedicated normals independent of the cylinder.
        mesh=self.batch(mat)
        k=len(mesh.p)
        mesh.rod(self.pos(*a),self.pos(*b),r,col,rb=rb,sides=sides,cap=False)
        if cap:
            def end(j,i):return tuple(mesh.p[k+6*j+3*i:k+6*j+3*i+3])
            for i in range(1,sides-1):
                mesh.tri(end(0,0),end(i+1,0),end(i,0),col)
                mesh.tri(end(0,1),end(i,1),end(i+1,1),col)
    def beam(self,a,b,w,h,col,mat='solid'):
        """Extrusion along arbitrary points whose local U or V is constant."""
        p=self.pos(*a);q=self.pos(*b)
        axis=norm(sub(q,p))
        ux=mul(norm(cross(axis,(0,1,0))),w/2)
        uy=mul(norm(cross(ux,axis)),h/2)
        cross_section=[plus(ux,uy),sub(uy,ux),mul(plus(ux,uy),-1),sub(ux,uy)]
        vs=[[plus(v,t) for v in (p,q)] for t in cross_section]
        mesh=self.batch(mat)
        for i in range(4):
            a0,a1=vs[i];b0,b1=vs[(i+1)%4]
            mesh.quad(a0,a1,b1,b0,col)
        mesh.quad(*(a0 for a0,a1 in vs),col)
        mesh.quad(*(a1 for a0,a1 in reversed(vs)),col)
    def board(self,name,caption,u,v,y,w,h,angle,style='metro',col=DARK):
        # Sign sprites are supplied by the game renderer. Their front faces local +Z.
        x,z=self.plan(u,v)
        face=self.yaw+angle
        self.batch().cube(x,y,z,w+.072,h+.076,.082,col,face,True)
        # Leave enough depth between text and sign for long-distance viewing.
        offset=.126 if w>8 else .074 if w>3 else .062
        x,z=xz(x,z,face,0,offset)
        self.D['signs'].append([name,*rounded([x,y,z,w,h,face]),style,caption])
    def relative(self,u,v,angle=0):
        return Frame(self.m,self.D,*self.plan(u,v),self.yaw+angle)
    def tactile(self,u,v,w,d,y,vertical=False):
        self.box(u,v,y+.008,w,d,.016,0xd9ac50)
        for j in [-1,0,1]:
            self.box(u+(0 if vertical else .077*j),v+(.077*j if vertical else 0),y+.018,w if vertical else .032,.032 if vertical else d,.01,0xf3c966)
    def tube_rail(self,a,b,height=1.16,spacing=2,fill=False):
        u,v,h=a;u2,v2,h2=b
        count=max(1,math.ceil(hypot(u2-u,v2-v)/spacing))
        if fill:self.beam((u,v,h+.53),(u2,v2,h2+.53),.04,.80,GLASS,'glass')
        for dy,r,c in [(height,.049,FRAME),(.21,.031,IRON),(.77,.025,FRAME)]:
            self.rod((u,v,h+dy),(u2,v2,h2+dy),r,c,cap=True)
        for j in range(count+1):
            a,b,c=between((u,v,h),(u2,v2,h2),j/count)
            self.rod((a,b,c),(a,b,c+height),.047,IRON)
    def clip_v(self,u,v0,v1,h0,h1,w=.17,height=1.17):
        n=max(1,math.ceil(abs(h0-h1)/.52))
        for i in range(n):
            a,b=between((v0,h0),(v1,h1),i/n)
            c,d=between((v0,h0),(v1,h1),(i+1)/n)
            self.block(u,(a+c)*.5,w,abs(c-a)+.018,min(b,d)-.14,height+abs(b-d)+.14)
    def barrier(self,u,v,width,length,h,col=IRON):
        self.block(u,v,width,length,h,1.17)
        if width>length:
            self.tube_rail((u-width*.5,v,h),(u+width*.5,v,h),fill=True)
        else:
            self.tube_rail((u,v-length*.5,h),(u,v+length*.5,h),fill=True)


def viaduct(m,D,d):
    # Static concrete girders & rail. Repeated fittings stay instanced.
    route=D['route']
    stop_d=[s['distance'] for s in D['stations']]
    def station_delta(t):return min(abs(t-q) for q in stop_d)
    def frame(t):
        idx=max(0,min(len(route)-2,bisect_right(d,t)-1))
        p=route[idx];q=route[idx+1]
        x,z=between(p,q,(t-d[idx])/(d[idx+1]-d[idx]))
        return Frame(m,D,x,z,atan2(q[0]-p[0],p[1]-q[1]))
    concrete=m.prefab('s8Pier')
    concrete.cube(0,.31,0,2.46,.62,2.10,0xa4a69e)
    concrete.cube(0,3.84,0,1.92,6.78,1.74,CONCRETE)
    concrete.cube(0,8.73,0,8.42,.67,2.25,0xa0a29e,base=True)
    concrete.cube(0,8.26,0,6.46,.50,2.15,CONCRETE,base=True)
    for j in [-1,1]:
        concrete.rod((j*.47,5.47,0),(j*2.28,8.28,0),.609,CONCRETE,1.08,8,False)
        concrete.cube(j*2.67,9.13,0,1.04,.24,1.26,IRON)
        concrete.cube(j*.55,3.89,-.876,.10,6.12,.021,0x95958d)
        concrete.cube(j*.55,3.89,.876,.10,6.12,.021,0x999a91)
    m.prefab('s8Pier','glow').cube(0,.648,.89,.89,.079,.12,0xffd796)
    b=m.prefab('s8Sleeper')
    for t in [0,-GAP]:
        b.cube(t,.06,0,2.38,.12,.25,0x888481)
        for s in (-1,1):b.cube(t+s*.718,.135,0,.31,.11,.23,0x42494d)
    b=m.prefab('s8Shield')
    for s in [-1,1]:
        b.cube(s*5.26,0,0,.118,2.43,.123,0x7e98a9)
        b.cube(s*5.29,-1.63,0,.062,.91,.075,IRON)
        b.rod((s*5.26,1.2,0),(s*5.02,1.68,0),.061,BLUETRIM,sides=5,cap=False)
    mast=m.prefab('s8Catenary')
    mast.cube(0,3.65,0,.19,7.3,.26,IRON,base=True)
    mast.cube(0,.27,0,.45,.54,.54,0x909ca4,base=True)
    for s in (-1,1):
        mast.rod((0,6.68,0),(s*3.42,6.68,0),.07,FRAME)
        mast.rod((0,5.38,0),(s*1.98,6.68,0),.078,IRON)
        mast.rod((s*2.775,6.68,0),(s*2.775,5.36,0),.039,FRAME)
        for h in (6.21,6.29,6.37,6.45):
            mast.rod((s*2.775,h,0),(s*2.775,h+.038,0),.106,0x735e4d,sides=6)
    for j,(a,b) in enumerate(pairwise(route)):
        t=(d[j]+d[j+1])/2;f=frame(t);l=dist(a,b)
        inside=station_delta(t)<46
        # Cantilever edges are only on the open track.
        f.box(CENTRE,0,10.74,10.7 if not inside else 8.51,l+.033,.48,0xa9a9a3)
        if not inside:
            f.box(CENTRE,0,9.86,7.62,l+.036,1.32,0xb9bbb5)
            f.box(CENTRE,0,9.21,6.89,l+.035,.24,0x9b9e99)
            for s in [-1,1]:
                u=CENTRE+5.24*s
                f.box(u,0,11.12,.19,l+.04,2.18,0xc9c4b9)
                f.box(u,0,12.23,.28,l+.02,.22,BLUETRIM)
                f.box(u,0,12.77,.065,l+.02,1.08,0x8bb7cb,'glass')
                f.box(u,0,13.30,.16,l+.02,.14,BLUETRIM)
                f.box(u-s*.23,0,13.77,.14,l+.03,.11,BLUETRIM)
        for t0 in [0,-GAP]:
            for s in (-1,1):
                u=t0+s*.718
                f.box(u,0,11.157,.10,l+.024,.210,0x725746)
                f.box(u,0,11.272,.139,l+.028,.056,0xa9b3b9,'metal')
            f.box(t0,0,16.34,.033,l+.027,.039,0x393c40)
            f.box(t0,0,17.08,.026,l+.026,.024,IRON)
    for spacing,name,origin,h,avoid in [
            (29.5,'s8Pier',CENTRE,0,52),
            (.834,'s8Sleeper',0,BEDS,0),
            (2.32,'s8Shield',CENTRE,12.08,49),
            (35.4,'s8Catenary',CENTRE,BEDS,55)]:
        count=math.floor(d[-1]/spacing)
        for j in range(count):
            t=(j+.5)*spacing
            if station_delta(t)<avoid:continue
            f=frame(t)
            m.place(name,*f.pos(origin,0,h),f.yaw)
            if name=='s8Pier':
                f.block(origin,0,2.46,2.1,0,8.5)
            if name=='s8Catenary':
                f.block(origin,0,.34,.34,BEDS,7.2)
    # The rail top is also a walkable surface should someone jump down.
    for t0 in (0,-GAP):
        for j,(a,b) in enumerate(pairwise(route)):
            t=(d[j]+d[j+1])/2;f=frame(t);v=dist(a,b)*.5
            f.floor(t0,-v-.05,11.12,t0,v+.05,11.12,GAP)
            if station_delta(t)>46:
                u=2.44 if t0==0 else -GAP-2.44
                f.block(u,0,.20,2*v+.06,BEDS,2.83)

def stair(f,length,width,h0,h1,num=36,rest=1.65,flights=2,canopy=False):
    """Run along local +v with small physical treads and continuous walk surfaces."""
    assert h0>h1 and num%flights==0 and length>(flights-1)*rest
    count=num//flights
    run=(length-rest*(flights-1))/num
    rise=(h0-h1)/num
    levels=[(0,h0)]
    def finish(v0,h0,v1,h1):
        # A sloped soffit, stringers, handrails and matched collision at their sides.
        f.floor(0,v0,h0,0,v1,h1,width)
        f.beam((0,v0,h0-.288),(0,v1,h1-.288),width,.399,0xa4a59f)
        for s in (-1,1):
            u=(width/2-.058)*s
            f.beam((u,v0,h0+.015),(u,v1,h1+.015),.13,.34,0x76838a)
            f.tube_rail((u,v0,h0),(u,v1,h1),height=1.062,spacing=1.94,fill=True)
            f.clip_v(u,v0,v1,h0,h1,.15)
            if canopy:
                f.beam((u,v0,h0+3.83),(u,v1,h1+3.83),.22,.33,0x94a0ab)
                f.beam((u,v0,h0+3.66),(u,v1,h1+3.66),.227,.058,RIBBON)
                n=math.ceil((v1-v0)/4.25)
                for j in range(n):
                    v,h=between((v0,h0),(v1,h1),j/n)
                    f.box(u,v,h+1.87,.125,.18,3.88,FRAME)
                    if s==1 and j%2==0:
                        f.box(0,v,h+3.75,width,.138,.16,WARM)
                        f.box(0,v,h+3.64,width*.41,.13,.08,SIGNAL,'glow')
        if canopy:
            f.beam((0,v0,h0+3.97),(0,v1,h1+3.97),width+.25,.154,0x90acb8)
            f.beam((0,v0,h0+3.878),(0,v1,h1+3.878),.13,.109,IRON)
        levels.append((v1,h1))
    for flight in range(flights):
        v0=flight*(run*count+rest)
        h=h0-count*flight*rise
        v1=v0+run*count
        for j in range(count):
            t=v0+run*(j+.5);k=h-(j+.5)*rise
            col=0xcac9c0 if j%2 else 0xd0d0c8
            f.box(0,t,k-.1275,width,run+.001,.255,col,bottom=False)
            f.box(0,t+run/2-.054,k+.006,width-.29,.06,.012,YELLOW if j in [0,count-1] else 0x687782)
            f.box(0,t+run/2-.105,k+.006,width-.29,.021,.012,0x8b8d8b)
        finish(v0,h,v1,h-rise*count)
        if flight+1<flights:
            k=h-rise*count
            f.box(0,v1+rest*.5,k-.128,width,rest,.256,PAVE,bottom=True)
            finish(v1,k,v1+rest,k)
            if canopy:
                f.box(0,v1+rest*.5,k-.498,width+.13,.54,.274,CONCRETE)
                for side in (-1,1):
                    t=side*(width/2-.407)
                    f.box(t,v1+rest*.5,k*.5-.24,.428,.615,k-.48,CONCRETE)
                    f.block(t,v1+rest*.5,.451,.651,0,k-.28)
    return levels

class Station(Frame):
    def __init__(self,m,D,name,code,node,yaw,half,bridge,left,right,westdir,eastdir):
        super().__init__(m,D,*source_map.N[node],yaw)
        self.name=name;self.code=code;self.half=half;self.bridge=bridge
        self.left=left;self.right=right;self.westdir=westdir;self.eastdir=eastdir
        self.distance=0.;self.nuist=code=='NUIST'
        self.walks={};self.exits={}
    def meta(self):
        return dict(name=self.name,x=self.x,z=self.z,yaw=self.yaw,distance=round(self.distance,6))
    def lateral(self,u,sign):return u if sign>0 else -GAP-u
    def side(self,s):
        b=self.bridge;cover=self.half;size=49.71
        def L(u):return self.lateral(u,s)
        def floor(u0,u1,v0,v1):
            a,b=sorted((L(u0),L(u1)))
            self.deck(a,b,v0,v1,PLATFORM,.59,TILE)
        # The landing under the stairs leads directly to the cross-concourse.
        begin=b-16.8;end=b-3.21
        floor(EDGE,WALKING,-size,size)
        floor(WALKING,OUTER,-size,begin)
        floor(WALKING,OUTER,end,size)
        y=PLATFORM
        strip=L(EDGE+.40)
        self.tactile(strip,0,.30,size*2-.4,y)
        self.box(L(EDGE+.095),0,y+.009,.19,size*2,.018,0xffcc46)
        self.box(L(EDGE+.635),0,y+.008,.036,size*2,.016,0x3f555b)
        self.box(L(EDGE+.09),0,y-.33,.21,size*2,.16,IRON)
        self.box(L(EDGE-.004),0,y-.139,.048,size*2,.122,0x252730)
        # Dappled tile joint rhythm, invitation arrows and floor strips.
        for v in range(-int(size),int(size)+1,2):
            u1=WALKING if begin<v<end else OUTER
            self.box(L((u1+EDGE)*.5),v,y+.003,u1-EDGE,.017,.006,0xa0a5a1)
        for u in (3.55,5.61,7.64):
            for a,e in ([(-size,size)] if u<WALKING else [(-size,begin),(end,size)]):
                self.box(L(u),(a+e)/2,y+.003,.018,e-a,.006,0xa8aaa9)
        # Individual boarding marks match all sixteen doors in a four-car train.
        for v in sorted(s*(k*19.84+off) for k in [-2,-1,0,1] for off in [-7.2,-2.4,2.4,7.2]):
            for t in [-1,1]:
                self.box(L(2.65),v+.77*t,y+.016,.74,.083,.018,0x247796)
                self.box(L(2.989),v+.93*t,y+.016,.081,.392,.018,0x247796)
            mesh=self.batch()
            pts=[self.pos(L(u),v+dv,y+.024) for u,dv in [(2.39,.186),(2.39,-.186),(2.77,0)]]
            if s>0:pts.reverse()
            mesh.tri(*pts,0x537759)
        # Railings face the open stairwell. Neither end of the staircase is blocked.
        u=L(STAIR_MID)
        f=self.relative(u,begin)
        landings=stair(f,end-begin,STAIR_WIDTH,PLATFORM,HALL)
        wall=L(WALKING-.035)
        self.barrier(wall,(begin+end)*.5,.126,end-begin,y)
        self.barrier(u,end+.058,STAIR_WIDTH,.144,y)
        # A light screen at the end of each platform and suspended guidance.
        for v in [-size+.15,size-.15]:
            self.barrier(L((EDGE+OUTER)*.5),v,OUTER-EDGE,.135,y)
        self.board('出站  ↓','EXIT    •    1   2',u,begin-.17,y+3.36,3.47,.74,pi,'exit')
        self.board('出站  ↓','EXIT    •    1   2',u,begin-.085,y+3.36,3.47,.74,0,'exit')
        for sign in (-1,1):
            self.rod((u+1.17*sign,begin-.12,y+3.63),(u+1.17*sign,begin-.12,18.35),.031,IRON)
        for v in (-27,24):
            direction='开往金牛湖' if s==1 else '开往长江大桥北'
            en='JINNIUHU' if s==1 else 'CHANGJIANGDAQIAOBEI'
            self.board(direction,'S8   /   '+en,L(4.88),v,y+3.21,4.2,.87,pi if v>0 else 0)
            self.board('出站  ↑','EXIT    •    1   2',L(4.88),v+(.09 if v>0 else -.09),y+3.21,4.2,.87,0 if v>0 else pi,'exit')
            for u1 in (3.45,6.29):self.rod((L(u1),v,y+3.53),(L(u1),v,18.04),.028,IRON)
        for v in [-37,-19,-2.4,18,37]:
            # Station name plates are above the guard on the outside wall.
            self.board(self.name,self.code,L(8.09),v,y+1.87,5.63,1.15,s*pi/2)
            self.box(L(8.1),v,y+1.22,.14,5.78,.115,RIBBON)
        for v in (-35,-24.65,14,31):
            # A row of five separate armchairs with cantilevered steel backs.
            self.box(L(7.37),v,y+.345,.12,3.43,.136,IRON)
            for off in (-1.28,1.28):
                self.box(L(7.37),v+off,y+.18,.127,.124,.38,IRON)
                self.box(L(7.37),v+off,y+.038,.58,.19,.06,IRON)
            for k in range(5):
                off=v+(k-2)*.645
                col=0xe6a34a if k==0 else 0x609499
                self.box(L(7.32),off,y+.473,.535,.595,.113,col)
                self.beam((L(7.533),off,y+.461),(L(7.66),off,y+.926),.585,.088,col)
                self.rod((L(7.62),off-.302,y+.675),(L(7.18),off-.302,y+.675),.031,IRON,cap=True)
            self.block(L(7.376),v,.74,3.29,y,.966)
        # Short open-air end extensions accommodate the outlying doors.
        for k in [-1,1]:
            self.barrier(L(OUTER-.15),(cover+size)*.5*k,.21,size-cover,y)
            self.box(L((OUTER+EDGE)*.5),(cover+size)*.5*k,11.153,OUTER-EDGE,size-cover,1.316,FRAME)
        # Close the underside of the tracks exactly at platform level.
        self.box(L(EDGE+.513),0,11.322,1.02,size*2,1.099,0x818586)
        self.box(L((WALKING+EDGE)*.5),0,10.42,WALKING-EDGE,size*2,.251,0xadb9bc)
        self.block(L(EDGE+.29),0,.58,size*2,10.38,2.02)
        for v0,v1 in [(-size,begin),(end,size)]:
            self.box(L(STAIR_MID),(v0+v1)*.5,10.425,STAIR_WIDTH,v1-v0,.246,0xbdc9c9)
        self.block(L((WALKING+EDGE)*.5),0,WALKING-EDGE,size*2,10.29,.33)
        size=cover
        # Translucent wall bays, deep navy sill, orange S8 line and tall mullions.
        self.box(L(OUTER+.071),0,y-1.08,.46,size*2,1.62,0x91a1a9)
        self.box(L(OUTER+.071),0,y+.353,.415,size*2,.915,0x97abae)
        self.box(L(OUTER+.034),0,y+2.705,.068,size*2,3.86,0x96becb,'glass')
        self.box(L(OUTER+.067),0,y+4.71,.39,size*2,.536,FRAME)
        self.box(L(OUTER+.061),0,y+.914,.439,size*2,.206,RIBBON)
        self.box(L(OUTER+.06),0,y+1.027,.451,size*2,.053,PAVE)
        self.box(L(OUTER+.06),0,y+3.493,.177,size*2,.12,IRON)
        self.block(L(OUTER+.09),0,.325,size*2,y-.4,5.21)
        n=math.floor(size/1.52)
        for i in range(n+1):
            v=size*(i*2/n-1)
            self.box(L(OUTER+.052),v,y+2.643,.228,.135,3.74,0x647988)
            self.box(L(OUTER+.265),v,y-.48,.061,.087,2.39,IRON)
        if self.nuist:
            from metro_front import cladding
            cladding(self,s)
        else:
            self.board(self.name,self.code,L(9.03),0,16.37,18.64,2.34,-s*pi/2,'metro',0xc13a31)
            self.box(L(8.72),0,16.37,.508,19.21,2.49,0x962e2a)
            for end0 in (-1,1):
                self.box(L(8.84),end0*10.16,16.37,.177,.27,2.3,0xf1d8a7)
        walk=[self.waypoint(L(2.95),-2.4,y),self.waypoint(L(2.95),begin-2.12,y),
              self.waypoint(u,begin-2.12,y)]
        walk.extend(f.waypoint(0,v,h) for v,h in landings)
        walk.append(self.waypoint(u,b,HALL))
        self.walks[s]=walk

    def roof(self):
        # Parallel arched steel trusses and geometric roof sheets with skylights.
        # Bow the canopy slightly more over NUIST, matching its long curved end caps.
        size=self.half
        a=13.19
        rise=2.33 if self.nuist else 1.87
        def height(t):return 17.72+rise*(1-(t/a)**2)
        def overhang(t):return size+1.26+(2.45 if self.nuist else .50)*(1-(t/a)**2)
        def span(t,v,h=0):return (CENTRE+t,v,height(t)+h)
        sections=14
        edges=[-a+2*a*i/sections for i in range(sections+1)]
        for j,(l,r) in enumerate(pairwise(edges)):
            col=0x9eb6c1 if j in (5,8) else 0xabb9bf if j%2 else 0xcbd1d1
            sr=[span(l,-overhang(l)),span(l,overhang(l)),span(r,overhang(r)),span(r,-overhang(r))]
            verts=[self.pos(*q) for q in sr]
            sky=j in (5,8)
            sheet=self.batch('glass' if sky else 'solid')
            sheet.quad(*verts,col)
            sheet.quad(*(plus(v,(0,-.19,0)) for v in reversed(verts)),0x9ec6d1 if sky else 0xe7e1d5)
            for s in (-1,1):
                self.beam(span(l,s*overhang(l),-.145),span(r,s*overhang(r),-.145),.25,.44,0xe1e5e4)
                self.beam(span(l,s*overhang(l)+s*.14,-.31),span(r,s*overhang(r)+s*.14,-.31),.066,.105,RIBBON)
            if not sky:
                mid=(l+r)*.5
                self.box(CENTRE+mid,0,height(mid)+.022,.047,2*overhang(mid),.067,0x93a2a6)
        for t in edges:
            self.box(CENTRE+t,0,height(t)-.10,.126,2*overhang(t),.34,0x687b88)
        bays=10 if self.nuist else 9
        for k in range(bays+1):
            v=-size+.45+(2*size-.9)*k/bays
            for j in range(0,sections,2):
                l,r=edges[j],edges[j+2]
                mid=(r+l)*.5
                self.beam(span(l,v,-.375),span(r,v,-.375),.196,.225,0x748d96)
                self.rod(span(l,v,-.953),span(r,v,-.953),.086,FRAME)
                self.rod(span(l,v,-.942),span(mid,v,-.36),.046,0x728793)
                self.rod(span(mid,v,-.36),span(r,v,-.942),.046,0x728793)
            for s in (-1,1):
                u=self.lateral(8.382,s)
                self.box(u,v,14.75,.374,.38,5.16,WARM)
                self.box(u,v,12.75,.464,.475,.71,IRON)
                self.rod((u,v,16.25),(u-s*2.88,v,18.08),.117,0xbccbd0)
                self.rod((u,v,16.72),(u+s*1.83,v,17.39),.145,0xacbaba)
                self.block(u,v,.475,.475,PLATFORM,4.78)
                if k<bays:
                    ctr=v+((size-.45)/bays)
                    u=self.lateral(3.36,s)
                    self.box(u,ctr,17.13,.34,6.91,.18,IRON)
                    self.box(u,ctr,17.012,.263,6.63,.078,0xfff3d8,'glow')
                    for ds in [-2.54,2.54]:
                        self.rod((u,ctr+ds,17.11),(u,ctr+ds,19.18),.03,IRON)
        for s in [-1,1]:
            self.box(CENTRE+a*s,0,17.54,.26,2*overhang(a),.42,WARM)
            self.box(CENTRE+(a+.12)*s,0,17.43,.11,2*overhang(a),.095,0xe88852)
            self.board(self.name,'S8   •   '+self.code,CENTRE,s*(overhang(0)+.127),18.865 if self.nuist else 18.526,11.8,1.34,0 if s>0 else pi,'metro',0xa13231)
            for u0 in (-4,4):
                self.box(CENTRE+u0,s*overhang(0),19.22,.127,.14,1.12,0x909fa7)
    def foundations(self):
        size=self.half
        # Central T piers keep the trunk roads beneath both sides passable.
        for v in [-size+2.1,-size*.50,0,size*.50,size-2.1]:
            self.box(CENTRE,v,3.1,2.35,1.94,6.21,CONCRETE)
            self.box(CENTRE,v,.49,2.66,2.26,.98,0x95978e)
            self.block(CENTRE,v,2.64,2.24,0,5.82)
            self.box(CENTRE,v,5.695,21.83,1.57,.786,0xb0aea8)
            self.box(CENTRE,v,5.243,15.2,1.25,.316,0x978f87)
            for s in [-1,1]:
                self.beam((CENTRE+s*.71,v,3.51),(CENTRE+s*5.06,v,5.40),1.44,.84,CONCRETE)
        for s in (-1,1):
            u=self.lateral(7.43,s)
            self.box(u,0,6.16,2.18,2*size,.48,0xa5a4a2)
        # Concourse covers the full station envelope below the platforms.
        self.box(CENTRE,0,HALL-.22,22.55,2*size,.44,0xc1c2ba)
        self.block(CENTRE,0,22.55,2*size,HALL-.44,.44)
        self.block(CENTRE,0,GAP+2*EDGE,2*size,10.46,.32)
        self.floor(CENTRE,-size,HALL,CENTRE,size,HALL,22.55)
        self.box(CENTRE,0,HALL+.006,22.42,2*size-.05,.012,0xc4c3bc)
        for v in range(-int(size),int(size)+1,2):
            self.box(CENTRE,v,HALL+.015,22.42,.019,.01,0x919794)
        for u in range(-14,9,2):
            self.box(u,0,HALL+.015,.02,size*2,.01,0x939895)
        for s in (-1,1):
            u=self.lateral(OUTER+.12,s)
            for v0,v1 in [(-size,self.bridge-3.3),(self.bridge+3.3,size)]:
                v=(v0+v1)*.5;dz=v1-v0
                self.box(u,v,7.021,.342,dz,1.31,0x9dabb3)
                self.box(u,v,8.824,.13,dz,2.34,0x6995a1,'glass')
                self.box(u,v,10.41,.43,dz,1.01,0x879da5)
                self.box(u,v,9.902,.54,dz,.145,FRAME)
                self.block(u,v,.371,dz,HALL,4.56)
                n=math.ceil(dz/3.24)
                for i in range(n+1):
                    self.box(u,v0+dz*i/n,8.82,.22,.17,2.34,0x566e7c)
            for v in (-size+2.1,-size*.5,0,size*.5,size-2.1):
                if self.bridge-19.2<v<self.bridge+4.5:continue
                wall=self.lateral(6.943,s)
                self.box(wall,v,9.069,.647,.674,5.42,0xb6c2c2)
                self.block(wall,v,.66,.69,HALL,5.42)
        for v in (-size+.21,size-.21):
            self.box(CENTRE,v,8.702,22.68,.439,4.76,0x526b74)
            self.box(CENTRE,v,9.842,22.71,.466,.214,0xdadfd6)
            self.box(CENTRE,v,7.262,22.71,.469,.138,RIBBON)
            self.block(CENTRE,v,22.7,.45,HALL,4.71)
            self.board(self.name,'S8   •   '+self.code,CENTRE,v+math.copysign(.275,v),8.653,11.53,1.414,0 if v>0 else pi,'metro',0xa13e35)
        # Service pods below the platform ends. Central open area deliberately
        # leaves a wide line from either stair landing to the west bridge.
        for v in [-size+9.2,size-9.2]:
            self.box(CENTRE,v,8.38,12.11,15.26,4,0x708a90)
            self.block(CENTRE,v,12.2,15.33,HALL,4.08)
            s=1 if v<0 else -1
            self.box(CENTRE,v+s*7.666,8.063,11.3,.089,2.95,0x5d8191,'window')
            self.box(CENTRE,v+s*7.732,8.949,11.44,.159,.18,RIBBON)
            for i in range(-3,4):
                self.box(CENTRE+i*1.613,v+s*7.769,7.686,.114,.136,2.35,FRAME)
        # A small wash of integrated concourse light.
        for u in (-9.58,-6.47,-1.91,2.45,4.04):
            self.box(u,self.bridge,10.108,.219,4.767,.119,0x435563)
            self.box(u,self.bridge,10.029,.152,4.73,.069,SIGNAL,'glow')
        for s in (-1,1):
            us=self.lateral(STAIR_MID,s)
            self.board('2  出口  →' if self.nuist else '出口  →','EXIT 2   /   NUIST' if self.nuist else 'EXIT',us,self.bridge+2.88,9.82,3.802,.691,pi,'exit')
            self.board('往金牛湖' if s>0 else '往长江大桥北','S8',us,self.bridge-3.05,9.883,3.25,.72,0)

    def fitout(self):
        """Repeatable detail at passenger eye level. The centre lane stays open."""
        y=HALL;b=self.bridge
        m=self.batch()
        # Directional lane chevrons on each platform lead back to the open stair.
        for s in [-1,1]:
            l=lambda u:self.lateral(u,s)
            t=b-18.94
            for v in [t+2.21,t+4.55,t+9.123,t+13.75,t+18.24,t-5.5,t-9.54]:
                if abs(v)>self.half-2:continue
                arrow=1 if v<t else -1
                for k in [-1,1]:
                    m.stroke([self.plan(l(3.527+k*.202),v-arrow*.11),self.plan(l(3.527),v+arrow*.124)],PLATFORM+.029,.066,0x218885)
            for k in [-1,1]:
                m.stroke([self.plan(l(4.518),t+k*.257),self.plan(l(4.862),t)],PLATFORM+.029,.096,0x188483)
            self.tactile(l(5.927),t+.88,3.866,.288,PLATFORM+.013,True)
            # Small waste bins grouped away from the stair throat.
            for v in (-30.48,26):
                for k in [-1,1]:
                    self.box(l(7.57),v+k*.212,PLATFORM+.437,.432,.392,.85,0x668779 if k<0 else 0x4f839b)
                    self.box(l(7.57),v+k*.212,PLATFORM+.865,.442,.406,.055,0x72868b)
                    self.box(l(7.345),v+k*.212,PLATFORM+.662,.019,.277,.123,0x26353d)
                    self.box(l(7.345),v+k*.212,PLATFORM+.439,.021,.172,.084,WARM)
                self.block(l(7.57),v,.483,.864,PLATFORM,.91)
        # A bronze guide line and two pairs of open gates on each bridge.
        self.tactile(CENTRE,b,2*OUTER+GAP,.314,HALL+.016,True)
        for dv in [-1.195,1.195]:
            self.box(CENTRE,b+dv,y+.035,2*OUTER+GAP,.054,.017,0xb89c6d)
        for s in [-1,1]:
            # A pair of free-standing, side-view route diagrams facing both directions.
            for off in [-1,1]:
                u=self.lateral(1.832,s);v=b+off*6.19
                if s==1 and off==1:continue
                if s==-1 and off==-1:continue
                self.box(u,v,y+.086,.654,3.414,.161,0x354d57)
                for k in [-1,1]:
                    self.box(u,v+k*1.487,y+1.2,.185,.12,2.4,IRON)
                self.box(u,v,y+1.491,.14,3.12,1.842,0x345468)
                for k in [-1,1]:
                    self.board(self.name,'S8   '+self.code,u+.14*k,v,y+2.173,2.957,.538,-k*pi/2)
                self.block(u,v,.673,3.431,y,2.44)
        # Highlight the westward exit with slim floor inlays.
        for u in [-1.5,-5.27,-8.96]:
            for k in [-1,1]:
                m.stroke([self.plan(u+.21,b-1.61+k*.20),self.plan(u-.06,b-1.61)],y+.043,.079,0x218783)
        for variable in [-12,-6.76,-2.55,1.83,6.12]:
            for v0,v1 in [(-self.half+3,b-4.15),(b+4.15,self.half-3)]:
                if (variable>4 or variable<-10) and v0<0:v1=min(v1,b-18.3)
                if v1<v0+3:continue
                self.box(variable,(v0+v1)/2,10.133,.151,v1-v0,.084,0x536975)
                for j in range(math.floor((v1-v0)/4.48)):
                    self.box(variable,v0+2.24+j*4.48,10.066,.119,3.68,.057,0xf9f2e0,'glow')
        # Slender mullions cover the corners above the cross passage.
        for v in [b-4.876,b+4.876]:
            for u in (-8.672,-1.416,3.965):
                self.box(u,v,10.096,.34,.328,.286,0x748994)
                self.rod((u,v,9.902),(u,v,9.981),.103,0x53697b,sides=10,cap=True)
        # Orange-green line emblem at the floor of each westbound stair.
        for s in [-1,1]:
            u=self.lateral(STAIR_MID,s)
            self.tactile(u,b-2.688,3.869,.241,HALL+.015,True)
            for ds in (-1,1):
                self.rod((u+ds*1.39,b+2.88,10.14),(u+ds*1.39,b+2.88,10.32),.030,IRON)
    def bridge_arm(self,s):
        """Enclosed cross-street gallery and open-air descent to the pavement."""
        dest=self.left if s<0 else self.right
        direction=self.westdir if s<0 else self.eastdir
        start=self.lateral(OUTER+.02,s)
        end=dest+s*3.14
        b=self.bridge
        mid=(start+end)/2
        span=abs(end-start)
        w=6.46
        self.floor(start,b,HALL,end,b,HALL,w)
        self.box(mid,b,HALL-.26,span,w,.52,0xc6c5bd)
        self.block(mid-3.28*s,b,span-6.56,w,HALL-.52,.08)
        self.block(mid,b,span,w,HALL+3.68,.21)
        for v in [-2.57,2.57]:
            self.box(mid,b+v,HALL-.59,span,.48,.38,0x797f81)
        self.box(mid,b,HALL+3.786,span+.31,w+.28,.17,0x9aaeb9)
        self.box(mid,b,HALL+3.609,span+.13,.247,.199,IRON)
        self.tactile((start+dest)*.5,b,abs(dest-start),.314,HALL+.014,True)
        for k in (-1,1):
            v=b+k*w*.50
            partEnd=(dest-s*2.67) if k==direction else end
            cen=(start+partEnd)*.5;leng=abs(start-partEnd)
            self.box(cen,v,HALL+.401,leng,.215,.829,FRAME)
            self.box(cen,v,HALL+1.975,leng,.045,2.341,0x7baab9,'glass')
            self.box(cen,v,HALL+3.345,leng,.204,.412,0xbdc5c6)
            self.box(mid,v,HALL+3.584,span+.174,.30,.163,RIBBON)
            self.box(cen,v,HALL+1.137,leng,.19,.12,IRON)
            self.box(cen,v,HALL+.796,leng,.24,.104,0xffffff)
            self.block(cen,v,leng,.224,HALL,3.643)
            n=math.ceil(leng/3.064)
            for j in range(n+1):
                u=start+(partEnd-start)*j/n
                self.box(u,v,HALL+1.817,.141,.212,3.636,0x69818b)
        self.box(end,b,HALL+.464,.24,w,.936,0xa3b4be)
        self.box(end,b,HALL+2.187,.11,w,2.54,GLASS,'glass')
        for k in [-1,0,1]:self.box(end,b+k*w*.5,HALL+1.794,.204,.21,3.64,IRON)
        self.block(end,b,.208,w,HALL,3.46)
        for i in range(1,math.ceil(span/5.1)):
            u=start+(end-start)*i/math.ceil(span/5.1)
            self.box(u,b,HALL+3.518,.13,w,.197,0x5c737d)
            self.box(u,b,HALL+3.397,.23,2.292,.082,0xfff3d6,'glow')
            self.box(u,b,HALL+.002,.022,w,.004,0x8e9491)
        # Columns stand away from natural walking lines.
        for j in range(2):
            u=dest+s*2.16 if j==1 else (s*33.19 if self.nuist else s*32.1)
            if not self.nuist and s>0 and not j:continue
            if abs(u)>abs(end)-.28:continue
            self.box(u,b,2.98,1.01,1.61,5.97,CONCRETE)
            self.box(u,b,5.305,1.56,5.69,.644,0x969d9c)
            self.box(u,b,.42,1.269,1.87,.849,0x979791)
            self.block(u,b,1.276,1.92,0,5.771)
        # Floor and ceiling markers at the west campus connection.
        label=('2  出口   南京信息工程大学' if self.nuist else '2  出口') if s<0 else '1  出口'
        english=('EXIT 2   /   NUIST' if self.nuist else 'EXIT 2') if s<0 else 'EXIT 1'
        for t in [0.17,.732]:
            u=start+(dest-start)*t
            self.board(label,english,u,b,HALL+3.218,4.7,.681,s*pi/2,'exit')
            self.board(self.name,'S8  /  '+self.code,u+.103*s,b,HALL+3.218,4.7,.681,-s*pi/2)
            for off in (-1.72,1.72):
                self.rod((u,b+off,HALL+3.53),(u,b+off,HALL+3.78),.029,IRON)
        bend='←' if s*direction==-1 else '→'
        self.board(('2  出口  ' if s<0 else '1  出口  ')+bend,english,end-.188*s,b,HALL+2.152,3.342,.838,s*pi/2,'exit')
        if self.nuist:
            footU,footV=(-47.46,37.37) if s<0 else (47.28,-15.15)
        else:
            footU,footV=(-40.47,-29.18) if s<0 else (36.957,-25.72)
        topV=b+direction*(w*.5-.10)
        r=hypot(footU-dest,footV-topV)
        delta=atan2(dest-footU,footV-topV)
        f=self.relative(dest,topV,delta)
        levels=stair(f,r,4.871,HALL,.046,num=39,rest=1.88,flights=3,canopy=True)
        # Public face of the entrance and a slim wayfinding pylon.
        f.box(0,r-.1,3.518,5.36,.451,.93,0xb43531)
        f.box(0,r-.1,3.04,5.37,.466,.071,RIBBON)
        f.board(self.name,'S8   /   '+self.code,0,r+.14,3.527,5.195,.819,0,'metro',0xa53231)
        if self.nuist and s<0:
            f.board('东苑南门   →','LONGSHAN NORTH RD.    •    NUIST',0,r-.375,3.523,5.185,.822,pi,'exit')
        else:
            f.board('1  出口' if s>0 else '2  出口','EXIT 1' if s>0 else 'EXIT 2',0,r-.375,3.523,5.185,.822,pi,'exit')
        for t in [-1,1]:
            u=t*2.452
            f.box(u,r-.1,1.88,.268,.458,3.762,FRAME)
            f.block(u,r-.1,.29,.48,0,3.75)
        if s<0:
            left=3.56 if direction<0 else -3.56
            f.box(left,r+.38,.255,1.063,.582,.51,0xa8a7a0)
            f.box(left,r+.38,2.181,.934,.349,4.44,0x274258)
            f.box(left,r+.38,3.97,.969,.37,.914,0xc83331)
            f.box(left,r+.38,2.978,.97,.377,.928,0xe28d3c)
            f.block(left,r+.38,1.125,.59,0,4.44)
            f.board('S8','',left,r+.601,3.976,.892,.823,0)
            f.board('2','EXIT',left,r+.601,2.961,.894,.847,0,'exit')
            f.board('南信大' if self.nuist else self.name,self.code,left,r+.583,1.82,.878,.967,0)
            f.board('S8','',left,r+.148,3.976,.892,.823,pi)
            f.board('2','EXIT',left,r+.148,2.961,.894,.847,pi,'exit')
            f.board('南信大' if self.nuist else self.name,self.code,left,r+.18,1.82,.878,.967,pi)
        route=[self.waypoint(start+s*.82,b,HALL),self.waypoint(dest,b,HALL)]
        route.extend(f.waypoint(0,v,y) for v,y in levels)
        route.append(f.waypoint(0,r+1.54,.046))
        self.exits[s]=route
    def street(self):
        """The walk west turns right at Exit 2, towards the university."""
        # Mapped D10 platforms. Offset the shelters slightly along the pavement
        # so the existing trees are preserved. Destination poles remain at OSM positions.
        for node,u,v,s in [('11811662062',-33.79,-45.12,-1),('3781657797',29.08,-88.28,1)]:
            x,z=source_map.N[node]
            label=source_map.POI[node]
            p=Frame(self.m,self.D,x,z,self.yaw+s*pi*.5)
            p.rod((0,0,.04),(0,0,3.46),.068,IRON,cap=True)
            p.circle(0,0,.087,0,3.54)
            p.box(0,0,3.113,1.093,.183,.92,PANEL)
            p.box(0,0,2.173,.85,.153,.95,WARM)
            for a in [-1,1]:
                p.board(label['description'],'',0,a*.106,3.185,1.04,.685,0 if a>0 else pi,'road')
                p.board('公交站','BUS',0,a*.102,2.217,.798,.651,0 if a>0 else pi,'road')
            f=self.relative(u,v,s*pi/2)
            f.box(0,0,.092,7.86,2.066,.119,PAVE)
            f.box(0,0,3.165,8.43,2.279,.181,IRON)
            f.box(0,.04,3.321,8.61,2.421,.136,0x64899b)
            f.box(0,.882,3.05,7.88,.132,.064,SIGNAL,'glow')
            f.box(0,-.6,1.639,7.749,.066,2.938,GLASS,'glass')
            f.box(0,-.61,.349,7.689,.105,.419,FRAME)
            f.block(0,-.611,7.811,.184,.078,3.048)
            for i in [-3.82,-1.49,.844,3.82]:
                f.box(i,-.6,1.576,.164,.173,3.151,0x435b68)
            f.box(0,-.508,2.701,7.723,.226,.674,0x375873)
            f.board(label['name'],'NUIST    /    D10',0,-.372,2.684,6.861,.613,0,'road')
            f.box(2.32,-.494,1.433,2.699,.136,1.66,0xe5dfd6)
            f.box(2.32,-.403,1.915,2.604,.054,.212,0x407488)
            for k in range(10):
                f.box(1.178+.251*k,-.403,1.439,.093,.054,.595,0x5d717b)
            for dx in (-3.27,.396):f.box(dx,-.139,.327,.163,.471,.539,FRAME)
            for i in range(3):f.box(-1.437,-.299+i*.171,.61,4.224,.137,.081,0xa98763)
            f.block(-1.437,-.133,4.24,.478,.104,.56)
        # The two sides of the arterial crossing use separate stop lines.
        for u,v0,v1 in [(-34.81,51.732,71.72),(40.02,30.41,57.74)]:
            end=v1 if u<0 else v0
            for i in range(math.floor((v1-v0)/.817)):
                v=v0+.408+i*.817
                if u>0 and 41.42<v<46.979:continue
                self.box(u,v,.078,3.84,.392,.014,0xeae8de,'paint')
            for v,side in [(v0+2.411,1),(v1-2.411,-1)]:
                self.box(u+side*3.287,v,.079,.245,4.356,.015,0xf6f0e3,'paint')
            for side in [-1,1]:
                z0=v0-1.267 if side<0 else v1+1.267
                p=self.relative(u+(2.432 if u<0 else -2.32),z0)
                p.rod((0,0,0),(0,0,3.058),.066,IRON,cap=True)
                p.box(0,0,2.754,.393,.371,.806,0x27333b)
                p.rod((0,0,2.754),(0,0,3.21),.057,IRON)
                for n in [-1,1]:
                    p.rod((0,.184*n,2.931),(0,.213*n,2.931),.117,0x612a22,sides=12,cap=True)
                    p.rod((0,.184*n,2.59),(0,.213*n,2.59),.117,0x56ffbd,sides=12,cap=True,mat='glow')
                p.circle(0,0,.089,0,3.2)
        # Paving for the pedestrian neck connecting the existing streets.
        fore=Polygon([self.plan(u,v) for u,v in [(-56.4,10.17),(-34.8,10.17),(-34.8,43.263),(-56.4,44.67)]])
        self.batch('slabs').floor(fore,.053,0xe2e4e2,5.2)
        for v in [39.11,43.25]:
            self.box(-45.36,v,.064,20.91,.103,.013,0x6a777b,'paint')
        # Volunteer awning faces the arriving students. All four posts, desk
        # and luggage stay in a bounded recess, clear of the vehicle spawns.
        f=self.relative(-39.19,34.75,pi*.5)
        cols=[0x1e6992,0x317faa,0x235f89,0x396f9a]
        outline=[(-3.18,-1.946),(-3.18,1.946),(3.18,1.946),(3.18,-1.946)]
        for j,((u,v),(u2,v2)) in enumerate(pairwise(outline+[outline[0]])):
            a=f.pos(u,v,2.874);b=f.pos(u2,v2,2.874)
            c=f.pos(math.copysign(1.211,u2),0,3.847)
            d=f.pos(math.copysign(1.211,u),0,3.847)
            if dist(c,d)<.001:
                f.batch().tri(a,b,c,cols[j]);f.batch().tri(c,b,a,0x497f9c)
            else:
                f.batch().quad(a,b,c,d,cols[j]);f.batch().quad(d,c,b,a,0x3a7591)
            f.beam((u,v,2.729),(u2,v2,2.729),.055,.32,0x134a73)
            f.rod((u*.956,v*.953,.075),(u*.956,v*.953,2.83),.056,FRAME,sides=6)
            f.rod((u*.956,v*.953,2.809),(math.copysign(1.211,u),0,3.79),.041,IRON,sides=6)
            f.box(u*.956,v*.953,.171,.334,.334,.22,0x8d9192)
            f.circle(u*.956,v*.953,.156,0,2.84)
        f.board('新生报到  ·  志愿服务','NUIST    /    WELCOME 2026',0,1.994,2.664,5.733,.572,0,'campus')
        f.board('新生报到','WELCOME 2026',3.209,0,2.661,3.467,.543,-pi/2,'campus')
        f.box(0,-1.849,1.48,5.979,.087,2.203,0x29678b)
        f.block(0,-1.85,6.063,.148,.15,2.516)
        f.board('你好，新同学','NANJING  •  2026',0,-1.753,1.753,4.613,1.041,0,'campus')
        for u in (-1.507,.644):
            f.box(u,.425,.453,2.056,.796,.802,0x266790)
            f.box(u,.425,.881,2.109,.844,.07,0xeadfc7)
            f.block(u,.425,2.102,.89,.076,.846)
            for j,col in enumerate((0xf3ecd9,0xe7bb7f,0xf0f3f8)):
                f.box(u-.647+j*.368,.489,.971,.25,.324,.113,col)
            for j in [-.79,.79]:
                f.rod((u+j,-.493,.083),(u+j,-.493,.523),.036,IRON)
                f.box(u+j,-.493,.524,.454,.447,.074,0xc9d5d8)
                f.box(u+j,-.696,.816,.441,.063,.514,0x64859a)
        for j,(x,z,col) in enumerate([(2.386,.497,0xe89e4a),(2.08,.981,0x3d6a7c),(2.713,1.206,0x9a5d4f)]):
            h=.677+j*.078
            f.box(x,z,.138+h*.5,.469,.324,h,col)
            for k in [-1,1]:
                f.rod((x+.139*k,z,.137+h),(x+.139*k,z,.478+h),.018,FRAME,sides=5)
                for t in [-1,1]:
                    f.rod((x+k*.174,z+t*.116,.12),(x+k*.174,z+t*.116,.064),.036,IRON,sides=6)
            f.rod((x-.156,z,.47+h),(x+.156,z,.47+h),.032,IRON,sides=6)
            for t in [-1,0,1]:f.box(x+.128*t,z+.17,.119+h*.5,.05,.028,.785*h,tint(col,.876))
            f.block(x,z,.488,.365,.073,h+.476)
        # A recessed planted strip marks the pedestrian approach without an invisible wall.
        leaves=self.m.prefab('s8Hedge','branch')
        for j in range(3):
            q=[pair(xz(0,0,j*pi/3,u,0),h) for u,h in [(-1.047,-.15),(1.047,-.15),(1.047,1.018),(-1.047,1.018)]]
            leaves.quad(*q,0xc7e4a7,n=(0,1,0))
        for u,v,l in [(-55.443,23.927,21.84),(-38.138,18.452,12.013)]:
            self.box(u,v,.187,1.682,l,.372,0x878f8f)
            self.box(u,v,.431,1.759,l+.092,.158,0xd8d1bf)
            self.box(u,v,.528,1.461,l-.32,.043,0x6e8455)
            self.block(u,v,1.766,l+.083,0,.659)
            n=int(l/.713)
            for i in range(n):
                point=self.pos(u,v+l*((i+.5)/n-.5),.492)
                self.m.place('s8Hedge',*point,i*.823,.979,.784+.123*sin(i*5.84),.841,0xf8d5ba if i%5==4 else 0xe6ffdd)
        self.board('东苑大门  ↑','EAST GATE',-54.077,17.293,2.314,3.05,.905,0,'road')
        self.rod((-54.077,17.293,.054),(-54.077,17.293,2.482),.059,IRON)
        self.circle(-54.077,17.293,.081,0,2.794)
    def build(self):
        self.foundations()
        self.roof()
        self.fitout()
        if self.nuist:self.street()
        for s in [-1,1]:
            self.side(s)
            self.bridge_arm(s)
        from metro_hall import furnish
        furnish(self)
        fkey='walk' if self.nuist else 'xieWalk'
        rkey='returnWalk' if self.nuist else 'xieReturnWalk'
        self.D[fkey]=self.walks[1]+self.exits[-1]
        self.D[rkey]=self.walks[-1]+self.exits[-1]
        self.D['access'].append(dict(
            station=self.name,north=self.walks[1],south=self.walks[-1],west=self.exits[-1],east=self.exits[1]))

def scene():
    world=MapPack()
    D=dict(copyright='© OpenStreetMap contributors | ODbL 1.0 | https://www.openstreetmap.org/copyright',
           platformY=PLATFORM,railY=TRACK,trackGap=GAP,route=[],stations=[],floors=[],
           obstacles=[],circles=[],signs=[],access=[])
    stations=[Station(world,D,*item) for item in STOP_INFO]
    D['route'],d=route_geometry(stations)
    D['stations']=[s.meta() for s in stations]
    viaduct(world,D,d)
    for s in stations:s.build()
    world.meta=dict(copyright=D['copyright'],stations=D['stations'],platformY=PLATFORM,trackGap=GAP)
    return world,D

def bake():
    from metro_surfaces import generate
    generate()
    world,D=scene()
    ASSETS.mkdir(parents=True,exist_ok=True)
    binpath=ASSETS/'transit.bin'
    jsonpath=ASSETS/'transit.json'
    world.save(binpath)
    jsonpath.write_text(json.dumps(D,separators=(',',':'),ensure_ascii=False,allow_nan=False),encoding='utf8')
    print('S8 stations:',D['stations'])
    print('Exit 2:',D['walk'][-1],', floors:',len(D['floors']),', boards:',len(D['signs']))
    return D

if __name__=='__main__':bake()
