"""Prepare the compact runtime collision and circulation data shared by UE and tests."""
from pathlib import Path
import struct, math, json
root=Path(__file__).resolve().parents[1]
def bake(directory=root/'Play/assets'):
    d=json.loads((directory/'campus.json').read_text(encoding='utf8'))
    t=json.loads((directory/'transit.json').read_text(encoding='utf8')) if (directory/'transit.json').exists() else {}
    out=bytearray(b'NL13')
    def num(x):out.extend(struct.pack('<I',int(x)))
    def fl(*v):out.extend(struct.pack('<%df'%len(v),*v))
    def pts(p):
        num(len(p))
        for v in p:fl(v[0],v[1])
    def text(s):
        a=s.encode('utf8');num(len(a));out.extend(a)
    polys=[]
    skip=d.get('noCollision',[])
    for name,h,p,i,inside in d['buildings']:
        if i not in skip:polys.append([p,h,-.1])
    polys+=d['obstacles']+t.get('obstacles',[])
    polys+=d.get('facadeSolids',[])
    # Keep surveyed building, doorway and station block indices intact.
    # Waterfront rails reuse existing solid outlines and NL13 contact queries.
    for x,z,X,Z,kind in d.get('waterRails',[]):
        size=math.hypot(X-x,Z-z)
        if size<.005:continue
        u,v=(X-x)/size,(Z-z)/size
        outer=.112 if kind else .093
        ring=[[x+u*s-v*t,z+v*s+u*t] for s,t in
              ((-.052,-outer),(size+.052,-outer),(size+.052,outer),(-.052,outer))]
        polys.append([ring,1.22 if kind else 1.14,-.17 if kind else -.49])
    # New photo-survey geometry follows every old wall and rail. This keeps
    # v1.0 restore keys stable when a saved journey has damaged scenery.
    polys+=d.get('siteSolids',[])
    num(len(polys))
    for p,h,b in polys:pts(p);fl(h,b)
    circles=d['circles']+t.get('circles',[])
    circles.extend([x,z,r,3.65,0] for x,z,r in d['trees'])
    circles.extend([x,z,.105,7.54*sc,0] for x,z,a,sc in d['lamps'])
    num(len(circles))
    for it in circles:fl(*it)
    num(len(d['water']))
    for p in d['water']:pts(p)
    num(len(d['fields']))
    for k,p in d['fields']:pts(p)
    num(len(d['tunnels']))
    for v in d['tunnels']:fl(*v)
    num(len(d['steps']))
    for p,h in d['steps']:pts(p);fl(h)
    floors=t.get('floors',[])+d.get('siteFloors',[]);num(len(floors))
    for v in floors:fl(*v)
    num(len(d['roads']))
    for w,n,typ,p,i in d['roads']:
        pts(p);fl(w);text(n);text(typ);text(i)
    num(len(d['pois']))
    for n,x,z,k,yaw in d['pois']:text(n);fl(x,z,yaw);text(k)
    pts(t.get('route',[]))
    num(len(t.get('stations',[])))
    for s in t.get('stations',[]):
        text(s['name']);fl(s['x'],s['z'],s['yaw'],s['distance'])
    for key in ['walk','returnWalk','xieWalk','xieReturnWalk']:
        p=t.get(key,[]);num(len(p))
        for v in p:fl(*v)
    # NL13 retains the NL12 prefix and appends the shared survey profiles.
    num(len(d.get('profiles',[])))
    for pr in d.get('profiles',[]):
        num(pr['index']);num({'stairs':1,'drive':2}[pr['type']]);num(len(pr['samples']))
        for sample in pr['samples']:fl(*sample)
    (directory/'routes.dat').write_bytes(out)
    print('Runtime map',len(out),'bytes.',len(polys),'solid outlines,',len(circles),'cylinders,',len(floors),'station floors.')
if __name__=='__main__':bake()
