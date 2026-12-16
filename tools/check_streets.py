"""Audit the packaged street/building interface. Local inputs, metres.

The walkable vehicle tunnel is measured separately by test_venues: its roof
is below grade. This audit clips the actual elevated triangles to the height
swept by above-ground street traffic, without mistaking the old gate lintel
and its pedestrian approaches for roadway obstructions.
"""
from pathlib import Path
import json,sys,collections,itertools
import numpy as np
import shapely as sh
from shapely.geometry import box,Point,LineString,Polygon
from shapely.ops import unary_union
from site_layout import CENTRAL,SPORTS,COURTS
from wenchang import XING

ROOT=Path(__file__).resolve().parents[1]
AREA=CENTRAL.union(SPORTS).union(COURTS)
LOW,HIGH=.143,4.32

def slices(path):
    with path.open('rb') as stream:
        assert stream.read(4)==b'N219'
        manifest=json.loads(stream.read(int.from_bytes(stream.read(4),'little')))
        base=stream.tell()
        for b in manifest['batches']:
            x,h,z,X,H,Z=b['bounds']
            if b['group']!='world' or not AREA.intersects(box(x,z,X,Z)) or h>HIGH or H<LOW:continue
            offset=base+b['offset']
            # N219 is xyz (y up), then normals, UV, four sRGB bytes and indices.
            p=np.memmap(path,dtype='<f4',mode='r',offset=offset,shape=(b['count'],3))
            ids=np.memmap(path,dtype='<u4',mode='r',offset=offset+36*b['count'],shape=(b['numIdx']//3,3))
            tri=p[ids]
            possible=(tri[:,:,1].max(1)>=LOW)&(tri[:,:,1].min(1)<=HIGH)
            tri=tri[possible]
            if len(tri):yield b['mat'],tri

def clipped(t):
    points=list(t)
    for height,sign in [(LOW,1.),(HIGH,-1.)]:
        out=[]
        for a,b in zip(points,points[1:]+points[:1]):
            if (a[1]-height)*sign>=0:out.append(a)
            if (a[1]-height)*(b[1]-height)<0:out.append(a+(b-a)*((height-a[1])/(b[1]-a[1])))
        points=out
    return sh.MultiPoint([(a[0],a[2]) for a in points]).convex_hull

def audit(src):
    data=json.loads((src/'campus.json').read_text(encoding='utf8'))
    roads=[(i,LineString(p).buffer(w/2,quad_segs=4)) for w,_,kind,p,i in data['roads']
           if kind not in {'footway','path','cycleway','pedestrian','steps'} and i!=XING and AREA.intersects(LineString(p).buffer(w/2))]
    drive=unary_union([r for i,r in roads]).intersection(AREA)
    # tolerance for centimetre rounding in campus.json and mesh packing
    volume=drive.buffer(-.024)
    sh.prepare(volume)
    blocks={i:Polygon(p).buffer(0) for _,_,p,i,_ in data['buildings'] if i not in data['noCollision'] and AREA.intersects(Polygon(p))}
    issues=collections.Counter()
    def flag(kind,ident,g):
        label=kind+' '+str(ident)
        if issues[label]==0:
            q=g.representative_point()
            print(f'  {label}: ({q.x:.2f}, {q.y:.2f})')
        issues[label]+=1
    def check(kind,ident,g):
        if not volume.intersects(g):return
        for i,r in roads:
            q=g.intersection(r).intersection(volume)
            if not q.is_empty:flag(kind,f'{ident} / {i}',q)
    for key,g in blocks.items():check('building',key,g)
    for (a,g),(b,r) in itertools.combinations(blocks.items(),2):
        if g.intersects(r) and g.intersection(r).area>.04:flag('blocks',f'{a} / {b}',g.intersection(r))
    for j,(q,top,bottom) in enumerate(data['obstacles']):
        if top>=LOW and bottom<=HIGH:check('obstacle',j,Polygon(q).buffer(0))
    for j,(q,top,bottom) in enumerate(data.get('facadeSolids',[])):
        if top>=LOW and bottom<=HIGH:check('facade',j,Polygon(q).buffer(0))
    for j,(label,q) in enumerate(data['fields']):
        if label=='basketball':check('court',j,Polygon(q).buffer(0))
    for j,(q,h) in enumerate(data['steps']):
        if h>=LOW:check('step',j,Polygon(q).buffer(0))
    for j,(x,z,r,top,bottom) in enumerate(data['circles']):
        if top>=LOW and bottom<=HIGH:check('pole',j,Point(x,z).buffer(r))
    for key in ['trees','lamps']:
        for j,(x,z,*dims) in enumerate(data[key]):
            if not AREA.intersects(Point(x,z)):continue
            check(key,j,Point(x,z).buffer(dims[0] if key=='trees' else .13*dims[-1]))
    examined=0
    for material,tri in slices(src/'terrain.bin'):
        xy=tri[:,:,[0,2]]
        low,high=xy.min(1),xy.max(1)
        # Vectorised broad phase then exact clipping for tall sloping walls.
        possible=sh.intersects(volume,sh.box(low[:,0],low[:,1],high[:,0],high[:,1]))
        examined+=len(tri)
        for t in tri[possible]:
            geom=clipped(t.astype(float))
            check('mesh',material,geom)
    gaps=[drive.distance(g) for g in blocks.values()]
    print(f'{len(roads)} surface road sections, {len(gaps)} building footprints, {examined:,} triangles in height band')
    print(f'Minimum exterior footprint clearance {min(gaps):.2f} m, {sum(issues.values())} contacts in {len(issues)} groups')
    if issues:print(dict(issues))
    return not issues

if __name__=='__main__':
    if not audit(Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'Play/assets'):raise SystemExit(1)
