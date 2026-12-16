"""Build all three campus albedo atlases offline from verified CC0 diffuse maps.
Run: python -B tools/facade_textures.py. No browser, runtime URL or private input.
"""
from pathlib import Path
import hashlib, json, math, os, random, sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'.work/py'))
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import facade_design as f

N=504
RAW={}
def check_materials():
    for row in json.loads((f.MATERIALS/'sources.json').read_text('utf8')):
        k=row['id']
        p=f.MATERIALS/(k+'.jpg')
        if row['license']!='CC0-1.0' or hashlib.sha256(p.read_bytes()).hexdigest()!=row['sha256']:
            raise ValueError('Unexpected surface '+k)
        RAW[k]=Image.open(p).convert('RGB')

def colour(c):
    if isinstance(c,int):return c>>16&255,c>>8&255,c&255
    return tuple(int(max(0,min(255,round(a)))) for a in c)
def tint(c,k):return colour([q*k for q in colour(c)])
def pic(a):return Image.fromarray(np.clip(a+.5,0,255).astype(np.uint8))
def rect(im,x,y,r,b,c):
    if r>x and b>y:
        ImageDraw.Draw(im).rectangle((int(x),int(y),int(r)-1,int(b)-1),fill=colour(c))
def line(im,pts,c,w=1):
    ImageDraw.Draw(im).line(pts,fill=colour(c),width=w,joint='curve')
def grad(im,x,y,r,b,c,d,axis=0):
    w,h=int(r-x),int(b-y)
    if w<=0 or h<=0:return
    fac=np.linspace(0,1,(h,w)[axis],dtype=np.float32)
    fac=fac[:,None,None] if not axis else fac[None,:,None]
    a=pic(np.array(colour(c))*(1-fac)+np.array(colour(d))*fac)
    im.paste(a.resize((w,h)),(int(x),int(y)))
def occlude(im,x,y,r,b,opacity,axis=0,reverse=False):
    w,h=r-x,b-y
    if w<=0 or h<=0:return
    a=np.asarray(im.crop((x,y,r,b)),dtype=np.float32)
    fade=np.linspace(1,0,(h,w)[axis],dtype=np.float32)**1.55
    if reverse:fade=fade[::-1]
    fade=fade[:,None,None] if not axis else fade[None,:,None]
    im.paste(pic(a*(1-opacity*fade)),(x,y))
def mat(k,c,contrast,repeats=2,w=N,h=N,phase=0):
    # Real diffuse microstructure, neutralized around the game's base colour.
    # Repeat whole periods to keep horizontal/vertical grout at module edges.
    s=RAW[k]
    if k=='long_white_tiles':s=s.transpose(Image.Transpose.ROTATE_90)
    z=max(1,round(N/repeats))
    sample=np.array(s.resize((z,z),Image.Resampling.LANCZOS),dtype=np.float32)
    a=sample[(np.arange(h)[:,None]+phase)%z, (np.arange(w)[None,:]+phase*3)%z]
    rgb=a-a.mean(axis=(0,1))
    lum=rgb @ np.array([.22,.71,.07],dtype=np.float32)
    return pic(np.array(colour(c))+(lum[...,None]*.78+rgb*.22)*contrast)
def grain(im,seed,sigma=1.3):
    rng=np.random.default_rng(seed)
    return pic(np.asarray(im,dtype=np.float32)+rng.normal(0,sigma,(im.height,im.width,1)))
def frame(im,x,y,w,h,c):
    rect(im,x,y,x+w,y+h,tint(c,.52))
    rect(im,x+1,y+1,x+w-1,y+h-1,c)
    line(im,[(x+1,y+h-2),(x+1,y+1),(x+w-2,y+1)],tint(c,1.25),2)
    line(im,[(x+w-2,y+2),(x+w-2,y+h-2),(x+1,y+h-2)],tint(c,.73),2)
def bar(im,x,y,w,h,col):
    grad(im,x,y,x+w,y+h,tint(col,1.29),tint(col,.74),1 if h>w else 0)
    if h>w:rect(im,x+w-2,y,x+w,y+h,tint(col,.46))
    else:rect(im,x,y+h-2,x+w,y+h,tint(col,.43))
def glass(im,x,y,w,h,seed,curtain=True,canteen=False):
    # Daytime reflection is deliberately low-frequency. A narrow operating
    # pane stays clear for the existing glossy / evening glass mesh.
    r=random.Random(seed)
    v=np.linspace(0,1,h,dtype=np.float32)[:,None]
    u=np.linspace(0,1,w,dtype=np.float32)[None,:]
    a=np.array(r.choice([(111,143,156),(138,162,171),(97,124,139),(134,153,157)]),dtype=np.float32)
    b=np.array(r.choice([(49,68,77),(40,57,63),(68,86,94)]),dtype=np.float32)
    t=(.12+.88*v)**.82
    light=np.exp(-((v-.28-u*.07)/.085)**2)
    horizon=.54+.055*np.sin(5*u+seed)+.014*np.sin(22*u+seed*.1)
    q=(1-t[...,None])*a+t[...,None]*b+light[...,None]*10
    q-=np.clip((v-horizon)*22,0,1)[...,None]*np.array((13,11,12))
    q+=(np.cos(12*u+seed)*3+np.cos(8*v+seed)*6)[...,None]
    if canteen:
        fall=np.exp(-((v-.66)**2)/.03)
        q=q*.92+fall[...,None]*np.array((10.,5.,0.))
    if curtain:
        side=r.choice((-1,1))
        e=(u if side==-1 else 1-u)
        width=r.uniform(.2,.96)
        edge=width+np.cos(4.9*v)*.04+r.uniform(-.14,.14)*v
        folds=(np.sin(31*e+v*.55)*12+np.sin(71*e-v*.4)*4+np.sin(107*e)*1.8)[...,None]
        shade=np.array(r.choice([(179,174,155),(145,153,148),(100,123,138),(183,187,176),(116,116,110)]))
        q=np.where((e<edge)[...,None],q*.48+(shade+folds)*.52,q)
    if seed%9==2 and not canteen:
        slats=(np.arange(h)%7<2)[:,None]&((v<.51)&(v>.085))
        q=np.where(slats[...,None],q*.6+np.array((59,63,62)),q)
    # Dark gasket, upper reveal and thin streaks of reflected daylight.
    q*=(.69+.31*np.minimum(1,v*7))[...,None]
    q*=(.82+.18*np.minimum(1,np.minimum(u,1-u)*10))[...,None]
    im.paste(pic(q),(x,y))
    rect(im,x,y,x+2,y+h,0x2c3b40);rect(im,x+w-2,y,x+w,y+h,0x26373b)
    rect(im,x,y,x+w,y+3,0x293b40);rect(im,x,y+h-2,x+w,y+h,0x2c393f)
    rect(im,x+2,y+4,x+3,y+h-6,0x95a7aa)
    if canteen and h<255:
        line(im,[(x+int(w*.1),y+int(h*.33)),(x+int(w*.71),y+int(h*.28))],0xb9c5bc,2)

def panes(im,x,y,w,h,n,seed,cut,frame_col=0xc1c9c7,low=False,food=False):
    frame(im,x-6,y-6,w+12,h+12,0x686f70)
    frame(im,x-2,y-2,w+4,h+4,frame_col)
    r=random.Random(seed)
    for j in range(n):
        l=x+round(j*w/n)+4; right=x+round((j+1)*w/n)-4
        for a,b in ((y+4,y+cut-4),(y+cut+4,y+h-4)):
            glass(im,l,a,right-l,b-a,seed+j*31+a,r.random()>.47 and a>y+6 and not food,food)
    for j in range(1,n):
        u=x+round(j*w/n)
        bar(im,u-3,y,6,h,frame_col)
        if not low and j%2:
            rect(im,u-9,y+cut+35,u-6,y+cut+49,0x263b40)
            rect(im,u-9,y+cut+40,u+1,y+cut+43,0x929d99)
    bar(im,x,y+cut-3,w,6,frame_col)
    bar(im,x-3,y+h-2,w+6,6,frame_col)
    occlude(im,x-6,y+h+6,x+w+6,min(y+h+28,N),.22)
def rail(im,x,y,w,h,c,kind):
    n=(22,19,16,20)[kind]
    if kind==2:
        for j in range(1,4):bar(im,x,y+j*24,w,3,c)
    for j in range(n+1):
        x0=x+round(w*j/n)
        bar(im,x0-2,y+5,6 if j%5==0 else 4,h-4,c)
    bar(im,x,y+h-7,w,7,c)
    bar(im,x-3,y-1,w+8,9,tint(c,1.16))
    if kind!=2:bar(im,x,y+20,w,4,c)
def service(im,x,y,w,h,colour):
    frame(im,x,y,w,h,colour)
    for k in range(y+8,y+h-6,8):
        bar(im,x+6,k,w-12,5,colour)
        rect(im,x+6,k+5,x+w-6,k+7,0x394749)
def condenser():
    im=Image.new('RGB',(N,N),(215,218,213))
    grad(im,0,0,N,N,0xe3e4d7,0xa5ada7)
    frame(im,4,6,496,490,0xcccfc5)
    frame(im,12,14,362,474,0xb1b7b3)
    # The source is square. Stretching its narrow side on a 0.86 x 0.59 m
    # casing restores a round condenser fan when viewed straight on.
    disk=Image.new('RGB',(464,464),colour(0xb2b6b2))
    d=ImageDraw.Draw(disk)
    d.ellipse((13,13,451,451),fill=colour(0x455051),outline=colour(0x727e78),width=6)
    for j in range(7):
        a=2*math.pi*j/7
        pts=[(232+rr*math.cos(a+aa),232+rr*math.sin(a+aa)) for aa,rr in ((0,35),(.32,102),(.20,196),(.48,204),(.79,180),(.75,122),(.53,57))]
        d.polygon(pts,fill=colour(0x6a7673))
    for r in range(36,217,10):
        d.ellipse((232-r,232-r,232+r,232+r),outline=colour(0xbcc4bf),width=3)
    for k in range(12):
        a=math.pi*k/6
        line(disk,[(232,232),(232+212*math.sin(a),232+212*math.cos(a))],0xbcc5c2,5)
    d.ellipse((192,192,272,272),fill=colour(0xb3bab3),outline=colour(0x73817f),width=5)
    im.paste(disk.resize((327,464),Image.Resampling.LANCZOS),(27,20))
    bar(im,378,15,9,470,0xbac2bc)
    for k in range(26,460,26):bar(im,398,k,80,12,0x909d99)
    rect(im,395,128,485,182,0xd9d8ca)
    rect(im,401,133,478,145,0x628091)
    for j in range(149,179,6):rect(im,403,j,473,j+2,0x8c9390)
    return grain(im,333)

def residence(row,var,ac):
    key,base,strength,period,band,iron=(
        ('long_white_tiles',0xe7e4d8,.82,2,0xa9b3af,0x556367),
        ('white_plaster_02',0xe9e1cd,1.12,3,0xbbaf98,0x525c65),
        ('rectangular_facade_tiles_02',0xd5d7d2,.53,2,0x82999e,0x455867),
        ('concrete_wall_007',0xe7e2d4,1.24,2,0xab8070,0x636360))[row]
    im=mat(key,base,strength,period)
    seed=6041+row*29+var*17
    if var<2:
        # Balcony: a deep shaded reveal, separate door and side light.
        rect(im,21,34,483,465,0x646c69)
        im.paste(mat(key,tint(base,.77),strength*.8,period,436,405),(34,42))
        occlude(im,34,42,470,196,.46)
        occlude(im,34,42,113,455,.38,1)
        occlude(im,415,42,471,455,.25,1,True)
        grad(im,23,37,39,458,0x656867,0x888e83,1)
        grad(im,461,37,483,458,0xabb0a9,0x606a67,1)
        grad(im,23,34,483,47,0x5f6662,0x838980)
        panes(im,71,84,175,336,2,seed,56,0x9aa9a8 if row%2==0 else 0xc8cfc6)
        panes(im,271,84,164,181,2,seed+2,56,0xbec6bf)
        bar(im,67,321,181,5,0xa4aaa5)
        bar(im,251,68,5,373,0xd2cebb)
        line(im,[(431,270),(431,308),(449,328),(449,442)],0x7d847d,6)
        if var==1:
            occlude(im,290,280,448,404,.53,1)
            im.paste(ac.resize((133,85),Image.Resampling.LANCZOS),(291,286))
        if row==2:bar(im,17,20,470,9,0x9eaeb1)
        if row==3:im.paste(mat('red_brick',0xa17d6e,.83,3,504,38),(0,0))
        rail(im,28,327,448,105,iron,row)
        im.paste(mat('concrete_wall_007',band,1.13,2,466,41),(19,428))
        bar(im,18,426,468,7,tint(base,.86))
        occlude(im,19,434,485,461,.22)
        rect(im,13,468,491,477,tint(base,.93))
        rect(im,14,477,490,481,tint(band,.51))
        occlude(im,12,481,492,504,.35)
    elif var==2:
        # The passage side has a high sill and smaller openings.
        panes(im,62,94,379,205,4,seed,51,0xb9c2bf)
        bar(im,49,304,409,9,0xbbbdb5)
        occlude(im,50,313,458,350,.32)
        if row in (1,3):service(im,66,365,144,58,0x89918f)
        im.paste(mat('concrete_wall_007',band,1,3,504,23),(0,440))
    else:
        im.paste(mat('concrete_wall_007',tint(band,1.12),.95,3,504,19),(0,444))
    bar(im,0,477,N,7,tint(base,.91))
    occlude(im,0,484,N,N,.24)
    occlude(im,0,0,N,47 if var==2 else 19,.20)
    return grain(im,seed)
def sunroom():
    # North-facing stacked enclosed bays across the avenue from the library.
    im=mat('long_white_tiles',0xeae9e0,.75,2)
    panes(im,16,46,472,269,4,404,56,0xc4d0d4)
    bar(im,0,322,N,11,0xdedfd6)
    occlude(im,0,333,N,387,.27)
    for y in (425,472):
        rect(im,0,y,N,y+2,0x969f9c)
        rect(im,0,y+2,N,y+4,0xf5f3e9)
    occlude(im,0,0,N,24,.18)
    return grain(im,215)

def school(row,var):
    key,base,strength,period,band,metal=(
        ('long_white_tiles',0xe8e6d9,.88,2,0xaaa9a0,0xb6bebf),
        ('beige_wall_001',0xe6d8bb,2.7,1,0xb8aa92,0x6d7777),
        ('rectangular_facade_tiles',0xc7cdcd,1.14,2,0x78919a,0x445b65))[row]
    seed=359+row*100+var*33
    im=mat(key,base,strength,period)
    if row==1:
        im=Image.blend(im,mat('white_plaster_02',base,1.6,2),.51)
        for y in range(0,N,63):
            rect(im,0,y,N,y+2,0xac9e8b)
            rect(im,0,y+2,N,y+4,0xf0e8d8)
            for x in range((y//63%2)*84,N,168):rect(im,x,y,x+2,y+63,0xc4b89d)
    if var<3:
        w=(398,356,444)[row] if var!=2 else 232
        h=(247,267,270)[row]
        x=(N-w)//2;y=55 if row==2 else 67
        occlude(im,x-12,y-7,x+w+14,y+h+25,.31,1)
        frame(im,x-12,y-9,w+24,h+22,tint(base,.78))
        panes(im,x,y,w,h,4 if var!=2 else 2,seed,52,metal)
        r=y+h+10
        bar(im,x-17,r,w+34,11,tint(base,.95))
        occlude(im,x-17,r+11,x+w+17,r+63,.28)
        if row==0 and var==1:service(im,x+24,r+30,138,56,0x89918c)
        if row==1:
            bar(im,x-20,y-15,w+40,11,0xd8d1c1)
            bar(im,x-10,y-4,w+20,7,0x957e68)
        if row==2:im.paste(mat('concrete_tile_facade',0x829397,1.5,2,w+22,94),(x-11,r+14))
    im.paste(mat('concrete_wall_007',band,1.12,2,504,23),(0,440))
    bar(im,0,465,504,12,tint(base,.97))
    occlude(im,0,477,N,N,.25)
    if var!=3:
        rect(im,0,0,3,443,tint(base,.61))
        rect(im,3,0,9,443,tint(base,.91))
        occlude(im,9,0,43,440,.2,1)
    occlude(im,0,0,N,42,.19)
    return grain(im,seed)
def hall(slot):
    seed=181+slot*19
    key,base,strength,period=(
        ('rectangular_facade_tiles_02',0xd2c8b8,.41,2),
        ('concrete_tile_facade',0xdadbd4,1.26,2),
        ('long_white_tiles',0xe7e2d1,.74,2),
        ('white_plaster_02',0xe4decb,.89,2),
        ('rectangular_facade_tiles',0xd3d9d8,1.35,2),
        ('beige_wall_001',0xe3d5bd,2.9,2),
        ('white_plaster_02',0xe2ddcf,1.12,2),
        ('concrete_wall_007',0xd2cfc4,1.12,2))[slot]
    im=mat(key,base,strength,period)
    accent=f.FOOD_COLOURS[slot%6]
    if slot==5:im=Image.blend(im,mat('concrete_wall_007',base,1.6),.62)
    if slot<7:
        w=(430,440,406,388,444,400,311)[slot]
        h=(279,300,256,256,312,272,239)[slot]
        x=(N-w)//2;y=72 if slot not in (2,5) else 66
        frame(im,x-12,y-10,w+24,h+22,tint(base,.71))
        panes(im,x,y,w,h,4 if slot in (2,3,5) else 3,seed,55,0x5d6b6e if slot%2==0 else 0xafbcb9,food=True)
        bar(im,x-17,y+h+11,w+34,14,tint(base,.94))
        occlude(im,x-17,y+h+25,x+w+17,y+h+60,.31)
        if slot in (0,1,4):
            bar(im,x-12,y-26,w+24,12,accent)
            bar(im,x-12,y-13,w+24,7,tint(accent,1.21))
        if slot in (2,3,5):
            for dx in (17,461):
                im.paste(mat('granite_tile_03',tint(base,.87),1.07,2,26,455),(dx,0))
                occlude(im,dx+18,0,dx+42,454,.32,1)
        if slot==6:service(im,98,351,308,60,0x899592)
        im.paste(mat('concrete_wall_007',tint(accent,1.27),1.14,3,504,25),(0,435))
    bar(im,0,461,504,16,tint(base,.98))
    occlude(im,0,478,N,N,.26)
    occlude(im,0,0,N,48,.25)
    return grain(im,seed)

def door():
    im=Image.new('RGB',(N,N),colour(0x41535a))
    panes(im,8,12,488,478,2,432,108,0x8e9d9e,food=True)
    for x in (17,261):
        shade=Image.new('RGB',(225,24),colour(0xb4c7c8))
        im.paste(Image.blend(im.crop((x,310,x+225,334)),shade,.76),(x,310))
        for j in range(10,215,18):
            rect(im,x+j,317,x+j+12,326,0xd5ddd8)
        bar(im,x,454,224,32,0x839190)
        bar(im,x,443,224,10,0x4b5a5d)
    grad(im,0,491,N,504,0x82918f,0x2a363a)
    return grain(im,938)
def dining():
    im=mat('concrete_wall_007',0x374d51,.72)
    d=ImageDraw.Draw(im)
    for k in (18,30):d.rounded_rectangle((k,k,503-k,503-k),radius=54,outline=colour(0xf4efe1),width=6 if k==18 else 2)
    d.pieslice((88,143,416,402),0,180,fill=colour(0xf5f2e5))
    d.polygon(((198,379),(305,379),(319,410),(184,410)),fill=colour(0xf5f2e5))
    d.rounded_rectangle((66,243,438,261),radius=9,fill=colour(0xf5f2e5))
    for j in (-1,0,1):
        pts=[(252+70*j+math.sin(2*math.pi*t/100)*11,80+20*abs(j)+t*(1.24-.16*abs(j))) for t in range(101)]
        line(im,pts,0xf5f2e5,12)
    return grain(im,322)

def badge(i):
    name=f.display_name(f.LINKS[i]['name'])
    mat,row,ink=f.style(i,name,'yes' if '食堂' in name else 'dormitory')
    im=Image.new('RGB',(1000,232),colour(ink))
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((13,12,986,219),radius=19,width=4,outline=colour(0xe7d3a8))
    d.rectangle((44,42,63,190),fill=colour(0xd8b274))
    d.rectangle((74,42,80,190),fill=colour(0xd8b274))
    path=Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts/msyhbd.ttc'
    font=ImageFont.truetype(os.environ.get('NINGLIU_SIGN_FONT',str(path)),139)
    b=d.textbbox((0,0),name,font=font)
    d.text((524-(b[0]+b[2])/2,114-(b[1]+b[3])/2),name,fill=colour(0xfffff3),font=font)
    return im.resize((250,58),Image.Resampling.LANCZOS)

def put(page,src,region,pad=4):
    x,y,w,h=region
    assert src.size==(w,h), (region,src.size)
    ext=np.pad(np.asarray(src),((pad,pad),(pad,pad),(0,0)),mode='edge')
    page.paste(Image.fromarray(ext),(x-pad,y-pad))

def main():
    check_materials()
    out=f.ROOT/'Play/art'
    out.mkdir(exist_ok=True,parents=True)
    ac=condenser()
    for kind in ('dorm','office','college'):
        page=Image.new('RGB',(2048,2048),colour(0x435b65))
        if kind=='dorm':
            cells=[residence(r,c,ac) for r in range(4) for c in range(4)]
            cells[7]=sunroom()
            cells[11]=mat('clay_roof_tiles_02',0x95645a,.90,3)
        elif kind=='office':
            cells=[school(r,c) for r in range(3) for c in range(4)]
            cells.extend([mat('white_plaster_02',0xededeb,1.22,2),
                          mat('long_white_tiles',0xf0efea,.83,2),
                          mat('granite_tile_03',0xe6e4e0,1.35,2),
                          mat('rectangular_facade_tiles_02',0xe4e0dc,.49,2)])
        else:
            cells=[hall(i) for i in range(8)]+[door(),ac,dining(),mat('square_concrete_pavers',0xbfbdb1,1.34,2)]
            for i in f.PLATES:put(page,badge(i),f.plate(i),3)
        for i,current in enumerate(cells):put(page,current,f.tile(i))
        path=out/(kind+'.jpg')
        page.save(path,quality=94,subsampling=0,optimize=True)
        print(path.name,path.stat().st_size,hashlib.sha256(path.read_bytes()).hexdigest())
if __name__=='__main__':main()
