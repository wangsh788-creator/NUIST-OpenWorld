"""West campus in the frame of Binjiang's south portico.

Local u grows towards the technology tower, v towards West Campus South Gate.
The street edges come from the surveyed OSM drives, the hedge from aerial 44
and the building view. The original photographs do not go into this mesh.
"""
import json
import math
import random

import numpy as np
from shapely import affinity
from shapely.geometry import Point, Polygon, LineString
from shapely.ops import unary_union

from geometry import ROOT, xz, pair, tint, rgb, norm, cross, sub


ANGLE = -math.pi / 6
X, Z = -2848., 774.
IVORY, SLATE, STEEL = 0xe7e4d7, 0x465668, 0xbcc9ca
TREE_GROUPS = ('plane0', 'plane1', 'osmanthus')


def xy(u, v):
    return xz(X, Z, ANGLE, u, v)


def local(x, z):
    return xz(0., 0., -ANGLE, x-X, z-Z)


def shape(u, v, w, d, angle=0.):
    return Polygon([xy(*xz(u, v, angle, a*w*.5, b*d*.5))
                    for a, b in ((-1,-1),(1,-1),(1,1),(-1,1))])


def outline(g):
    return [[round(x,3),round(z,3)] for x,z in list(g.exterior.coords)[:-1]]


def pos(u, v, h):
    return pair(xy(u, v), h)


class Square:
    def __init__(self, pack, data, drive):
        self.m, self.data = pack, data
        self.drive = drive.intersection(shape(0, 115, 183, 290)).buffer(.032)
        self.walls = data.setdefault('siteSolids', [])
        self.rng = random.Random(610219)
        self.paving = data['westPaving'] = []
        self.footprints = []
        self.mats = {key:pack.at(*xy(1,82),key)
                     for key in ('solid','metal','slabs','cement','grass','paint','glow','window')}

    def box(self, u, v, h, w, d, height, color, mat='solid', angle=0.):
        self.mats[mat].cube(*pos(u,v,h),w,height,d,color,ANGLE+angle,base=True)

    def rod(self, start, end, radius=.035, color=STEEL, mat='metal', sides=8, end_r=None):
        self.mats[mat].rod(pos(*start),pos(*end),radius,color,end_r,sides)

    def block(self, polygon, top, base=0.):
        assert polygon.is_valid and polygon.area>.0002
        self.walls.append([outline(polygon),top,base])
        self.footprints.append(polygon)

    def curb(self, g, height, color, thickness=.16):
        b = self.mats['solid']
        b.walls(g,.012,height,color)
        b.floor(g.difference(g.buffer(-thickness)),height,tint(color,1.08))

    def paving_grid(self):
        # The main open passage meets a broad red-and-grey apron. Keep each
        # floor above the old portico and outside the curve of the crossing.
        paving = Polygon([xy(*q) for q in [
            (-30,34),(-13,27),(-7.1,25),(8.1,25),(15,27),(31,34),
            (31,53),(29,55.7),(-29,56.1),(-30,54)]])
        paving = paving.buffer(-.62).buffer(.62,quad_segs=4).difference(self.drive)
        self.paving.append(outline(paving))
        self.mats['slabs'].floor(paving,.111,0xe1d9ce,4.0)
        self.curb(paving,.113,0xc4bfb1,.26)
        # Bands and inset tiles follow the hall, not the global texture axes.
        for k in range(-8,9):
            self.mats['solid'].floor(shape(.52+k*3.36,40,.235,36).intersection(paving),.122,0x818789)
        for k in range(-3,6):
            self.mats['solid'].floor(shape(.52,36.7+k*3.36,61,.235).intersection(paving),.122,0x818789)
        for k in range(-6,7):
            for j in range(-2,6):
                a,b = .52+k*3.36,36.7+j*3.36
                if k in (-3,3) and j in (-1,3):
                    self.box(a,b,.127,1.55,1.55,.012,0xb36c61)
                else:
                    g = shape(a,b,.228,.228)
                    if paving.contains(g):
                        self.mats['solid'].floor(g,.127,0x9e6556)
        for i in range(-15,16):
            for j in range(-7,8):
                a,b = .52+i*1.12,45.1+j*1.12
                if i%3 and (j+1)%3 and abs(i)!=9:
                    self.box(a,b,.121,.095,.095,.009,0xf7f3df)
        # Flush drain and interrupted tactile path along the public walk.
        for side in (-1,1):
            self.box(side*10.96+.52,40.1,.13,.25,25.,.01,0xaf956d)
            for x in (-.067,.067):
                self.box(side*10.96+.52+x,40.1,.14,.027,25.,.012,0xc6ab7e)
        self.box(.52,55.76,.123,52.,.20,.021,0x637172)
        for i in range(157):
            self.box(.52+.322*(i-78),55.76,.14,.031,.172,.008,0xadb2a9)


    def island(self):
        # Four individual street centre lines frame the lawn. Radiused
        # corners leave the entire through lane free at every intersection.
        g = Polygon([xy(*q) for q in [
            (-17.83,65.07),(24.71,64.66),(26.43,71.83),(24.22,109.47),(-19.93,110.47)]])
        g = g.buffer(-2.77).buffer(2.77,quad_segs=10).difference(self.drive)
        self.data['westLawn'] = outline(g)
        self.curb(g,.155,0xd0cdc4,.21)
        turf = g.buffer(-.19)
        grass = self.mats['grass']
        grass.floor(turf,.129,0xb7cf75,10.8)
        # Alternating mowing bands and a warm margin along the kerb.
        for i in range(9):
            stripe = shape(2.34,66.8+5.08*i,51,2.54,.012)
            grass.floor(stripe.intersection(turf),.138,0xb2c66e,10.8)
        grass.floor(turf.difference(turf.buffer(-.56)),.148,0xbcbc6b,10.8)
        # Gate-facing path and two lines of low landscape lights.
        self.mats['slabs'].floor(shape(1.36,68,3.24,5.95),.156,0xd4ab92,2.88)
        for side in (-1,1):
            for j in range(4):
                u,v = 2.55+side*(16.54+j*.32),74.1+j*8.62
                self.box(u,v,.246,.52,.29,.212,0x505656)
                self.box(u,v-.1,.339,.45,.12,.057,0xf0eac3,'glow')
        self.hedges()
        self.flagstaff()

    def hedges(self):
        # A shallow double curve across the far end. Leave grass inside the
        # bend, with a thinner lime-green border to the dark outer foliage.
        def hedge(points, width, h, color):
            ribbon = LineString([xy(*q) for q in points]).buffer(width*.5,quad_segs=5)
            b=self.mats['solid']
            b.walls(ribbon,.132,h-.19,tint(color,.71))
            b.floor(ribbon,h-.19,color)
            # Very small colour shifts on the crowns avoid a plastic tube.
            for x,z in list(ribbon.exterior.coords)[::2]:
                self.m.place('shrub',x,h-.85,z,self.rng.uniform(0,math.tau),.36,.69,.36)
            for a, end in zip(points,points[1:]):
                mid=((a[0]+end[0])*.5,(a[1]+end[1])*.5)
                self.block(shape(*mid,math.dist(a,end)+.15,width*.95,
                                 math.atan2(end[1]-a[1],end[0]-a[0])),h-.04)
            inner = ribbon.buffer(-.23)
            for a,bnd in zip(list(ribbon.exterior.coords), list(ribbon.exterior.coords)[1:]):
                midpoint=Point((a[0]+bnd[0])/2,(a[1]+bnd[1])/2)
                c=inner.exterior.interpolate(inner.exterior.project(midpoint))
                # Central mound of leaves, brighter than the shaded base.
                b.rod((c.x,h-.29,c.y),(c.x,h+self.rng.random()*.09,c.y),.44,
                      tint(color,self.rng.uniform(.88,1.15)),.3,6)
            b.floor(inner,h-.018,tint(color,1.05))
        hedge([(-13.5,99.1),(-11.8,102.1),(-9.6,103.6),(-6.9,103.65),(-3.,102.6),
               (1.8,101.2),(6.8,102.27),(11.,103.6),(13.47,103.71),(16.45,102.4),(18.1,99.28)],
              2.63,1.32,0x654835)
        hedge([(-10.7,98.62),(-7.3,98.9),(-3.5,98.42),(2,97.43),(7.5,98.39),
               (11.,98.9),(14.6,98.62)],1.44,.79,0x85923b)


    def flagstaff(self):
        # Terrace with two walkable risers, a central staff and open front.
        u,v = 1.36,70.27
        for w,d,h,y,c in ((3.02,2.96,.285,0.,0xa47e69),(2.84,2.76,.435,.055,0xc09e87),
                          (2.62,2.46,.595,.122,0xc5a48f)):
            self.box(u,v+y,.13+(h-.13)/2,w,d,h-.13,c)
            self.data['steps'].append([outline(shape(u,v+y,w,d)),h])
        for side in (-1,1):
            a=u+side*1.242
            self.block(shape(a,v+.19,.07,2.31),1.27,.47)
            for k in range(6):
                s=v-.927+k*.456
                self.rod((a,s,.58),(a,s,1.29),.031)
            for y in (.84,1.28):self.rod((a,v-.927,y),(a,v+1.35,y),.035)
        self.rod((u-1.24,v+1.35,1.28),(u+1.24,v+1.35,1.28),.04)
        self.block(shape(u,v+1.35,2.53,.078),1.29,.58)
        self.box(u,v,.737,.56,.56,.28,0x95877d)
        self.rod((u,v,.84),(u,v,1.05),.19,0xa39c8f,end_r=.124)
        self.rod((u,v,.985),(u,v,15.91),.094,0xb9b6af,sides=12,end_r=.055)
        self.rod((u,v,15.88),(u,v,16.07),.094,0xd5af62,sides=10,end_r=.037)
        self.block(shape(u,v,.27,.27),16.06,.57)
        self.rod((u+.112,v,1.41),(u+.085,v,15.82),.009,0x838170,sides=5)
        # An unfurled flag with slack on the free edge. Coordinates on the
        # cloth use a 30-by-20 grid so both sides share the same folds.
        def cloth(a,b,offset=0.):
            t=a/30
            wave=.20*math.sin(11*t+b*.05-.25)*t+.041*math.sin(19*t-b*.025)
            return pos(u+.074+a*.0816 + .022*math.sin(b*.24+t)*t,
                       v+t*.72+wave+offset,15.67-.083*b-.45*t*t+.125*math.sin(6*t+b*.063)*t)
        b=self.mats['solid']
        for i in range(30):
            for j in range(5):
                q=(cloth(i,j*4),cloth(i+1,j*4),cloth(i+1,j*4+4),cloth(i,j*4+4))
                b.quad(*q,0xdb1d19)
                b.quad(*reversed(q),0xcb191e)
        for x,y,r in ((5,5,3),(10,2,1),(12,4,1),(12,7,1),(10,9,1)):
            angle=math.atan2(5-y,5-x) if r<2 else -math.pi/2
            for side in (-1,1):
                def star(i):
                    a=angle+i*math.pi/5
                    size=r*(.382 if i%2 else 1.)
                    return cloth(x+size*math.cos(a),y+size*math.sin(a),side*.013)
                for i in range(10):
                    b.tri(cloth(x,y,side*.013),star(i),star(i-side),0xffde47)

    def park(self):
        # The original vehicle source meshes are instanced, never exported
        # once per parking space. Their groups are merged per paint finish.
        def prototype(source, group, color):
            model = json.loads((ROOT/'Models'/'Vehicles'/source).read_text(encoding='utf8'))
            for part in model['parts']:
                finish=part.get('paint','')
                mat={'glass':'window','metal':'metal'}.get(finish,'solid')
                batch=self.m.prefab(group,mat)
                first=len(batch.p)//3
                for key,buffer in (('v',batch.p),('n',batch.n)):
                    values=np.asarray(part[key],np.float32).reshape((-1,3))[:,[0,2,1]].copy()
                    values[:,2]*=-1.
                    buffer.frombytes(values.tobytes())
                idx = np.asarray(part['i'],np.uint32)+np.uint32(first)
                batch.i.frombytes(idx.tobytes())
                count=len(part['v'])//3
                batch.u.frombytes(bytes(8*count))
                batch.c.extend(bytes(rgb(color if finish=='coat' else part.get('color','#ffffff')))*count)
        for k,color in enumerate((0xeff2f1,0x263946)):
            prototype('car.json',f'parkSaloon{k}',color)
        for k,color in enumerate((0x293a47,0xede6d8,0x994547)):
            prototype('bike.json',f'parkCycle{k}',color)
        # Small motorcycle bays on both sides of the portico. Their central
        # gap stays unobstructed, as do both wings' existing teaching doors.
        for side in (-1,1):
            for row,v in enumerate((37.34,41.8,46.26,50.72)):
                bay=side*(13.16+.72*row)+.52
                for k in range(11):
                    u=bay+side*1.06*k
                    self.box(u,v,.131,.029,2.12,.014,0xdedacb)
                    if k==10 or self.rng.random()<.19:continue
                    loc=u+.53*side
                    a=(row%2)*math.pi+self.rng.uniform(-.096,.096)
                    j=self.rng.uniform(-.13,.13)
                    self.m.place('parkCycle'+str(self.rng.choice((0,0,0,1,1,2))),*pos(loc,v+j,.129),
                                 ANGLE+a)
                    self.block(shape(loc,v+j,.67,1.65,a),1.11,.103)
                self.box(bay+side*5.3,v+(1.06 if row%2 else -1.06),.132,10.62,.048,.009,IVORY)
        # Cars stand beyond the road edge, keeping the loop's full width.
        for side in (-1,1):
            for j in range(6):
                v=71.95+j*6.33
                u=-28.74-j*.233 if side<0 else 36.37-j*.33
                a=.039 if side<0 else .056
                g=shape(u,v,2.45,5.77,a)
                if g.intersects(self.drive):continue
                self.mats['cement'].floor(g,.063,0x97938c,5.)
                self.mats['solid'].floor(g.difference(g.buffer(-.054)),.069,0xefe9d7)
                if (side,j) in ((-1,1),(1,4)):continue
                self.m.place('parkSaloon'+str((j+side)%3==0 and 1 or 0),*pos(u,v,.069),
                             ANGLE+a+(math.pi if side>0 else 0.))
                self.block(shape(u,v,1.87,4.64,a),1.5,.05)


    def relocate(self):
        # Move only the trees formerly scattered over the paving, island
        # and parking bays. Keep their slot in both arrays for old saves.
        touched={}
        preserve=[]
        for tree in self.data['trees']:
            u,v=local(*tree[:2])
            if ((abs(u-.5)<31 and 25<v<56) or (-21.6<u<27.6 and 63<v<111)
                or (-31.5<u<-26.2 or 33.<u<38.4) and 68<v<108):
                touched[tuple(tree[:2])]=tree
            elif -63<u<69 and 15<v<202:
                preserve.append((u,v))
        candidates=[(x,y) for y in (70,78,86,94,102) for x in (-33.3,39.95)]
        candidates.extend((x,y) for y in (124,130.5,137,143.5,150,156.5)
                          for x in (-51,-42,-34,-16,-9,11,18,39,47,56))
        candidates.extend((x,y) for y in (70,78,86,94,102,42,50)
                          for x in (-52,-45,-38,45,51,57))
        self.data['westTransplants']=[]
        for kind in TREE_GROUPS:
            for inst in self.m.instances.get(kind,[]):
                a,b=inst[0],inst[2]
                if not (-2970<a<-2660 and 720<b<989):continue
                key=round(a,2),round(b,2)
                if key not in touched:
                    # The instance file stores millimetres; the pole file cm.
                    match=next((p for p in touched if abs(p[0]-a)<.006 and abs(p[1]-b)<.006),None)
                    if match is None:continue
                    key=match
                tree=touched.pop(key)
                while candidates:
                    u,v=candidates.pop(0)
                    if any((u-s)**2+(v-t)**2<4.72**2 for s,t in preserve):continue
                    if self.drive.distance(Point(xy(u,v)))<3.3:continue
                    break
                else:raise RuntimeError('The west planting plan needs more spaces')
                preserve.append((u,v))
                x,z=xy(u,v)
                inst[0],inst[2]=round(x,3),round(z,3)
                tree[:2]=[round(x,2),round(z,2)]
                self.data['westTransplants'].append([*key,*tree[:2]])
        assert not touched, touched
        for kind in ('bench','bin','shrub'):
            def keep(inst):
                u,v=local(inst[0],inst[2])
                return not (abs(u)<31.3 and 24<v<111)
            seq=self.m.instances.get(kind,[])
            seq[:]=[r for r in seq if keep(r)]
        # A lamp directly in the line of the flag moves to the shoulder.
        for inst in self.m.instances.get('lamp',[]):
            u,v=local(inst[0],inst[2])
            if abs(u+1.21)>.05 or abs(v-65.3)>.05:continue
            old=inst[0],inst[2]
            q=next(r for r in self.data['lamps'] if math.dist(r[:2],old)<.01)
            x,z=xy(14.87,65.6)
            inst[0],inst[2]=round(x,3),round(z,3)
            q[:2]=[round(x,2),round(z,2)]

    def wayfinding(self):
        # The original campus gate is at the joint with Longshan North Road.
        # No artificial arch across the guard's path. A low, two-sided stone
        # nameplate sits inside the east verge. The road remains bidirectional.
        def board(txt,caption,u,v,h,w,d,angle,kind):
            x,z=xy(u,v)
            self.data['signs'].append([txt,round(x,3),h,round(z,3),w,d,
                                       round(ANGLE+angle,5),kind,caption])
        self.box(13.52,214.5,.186,5.68,1.31,.36,0x727871)
        self.box(13.52,214.5,.939,5.13,.85,1.39,0xb1aca5)
        self.box(13.52,214.5,1.655,5.29,.94,.096,0xe2ddd4)
        self.block(shape(13.52,214.5,5.68,1.31),1.72)
        for side in (-1,1):
            board('西苑南门','WEST CAMPUS   /   SOUTH GATE',13.52,214.5+side*.425,
                  .99,4.50,1.08,0 if side>0 else math.pi,'gate')
        # Approaches are on either side of the lawn, not through the flag.
        for side in (-1,1):
            u = -31.42 if side<0 else 35.97
            v = 64.32
            self.rod((u,v,.02),(u,v,3.25),.068,0x829397)
            self.box(u,v,2.93,3.66,.115,.87,0x354553,'metal')
            self.block(shape(u,v,.124,.124),3.28)
            self.block(shape(u,v,3.65,.122),3.37,2.48)
            board('西苑南门  ↑','SOUTH GATE',u,v-.061,2.93,3.62,.83,math.pi,'road')
            board('滨江楼','BINJIANG BUILDING',u,v+.061,2.93,3.62,.83,0.,'road')
        for name,u,v,k in [('滨江楼南广场',.52,48.1,'spot'),('西苑南门',3.52,219.5,'gate')]:
            a,b=xy(u,v)
            self.data['pois'].append([name,round(a,2),round(b,2),k,round(ANGLE+math.pi,4)])


def bake(m, data, drive):
    plaza=Square(m,data,drive)
    plaza.relocate()
    plaza.paving_grid()
    plaza.island()
    plaza.park()
    plaza.wayfinding()
    for g in plaza.footprints:
        assert not g.intersects(plaza.drive), ('Street overlap',g.bounds)
