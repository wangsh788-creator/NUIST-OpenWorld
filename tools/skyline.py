"""Finish the station and the three campus landmarks at terrain export.

All dimensions are metres in each original model's local frame. The source
JSON, collision records, boards and light emitters stay independent. Reuse
the existing material sections and their vertex colours throughout.
"""
from math import cos, sin, radians, tau
from random import Random

import numpy as np

from geometry import rgb, tint
from street_detail import Face, centres


def _coordinates(g, xyz):
    x, h, z = xyz.T
    x, z = x-g.x, z-g.z
    return x*g.c-z*g.s, x*g.s+z*g.c, h


def _read(batch):
    # Use scoped views. Release them before extending any array in the batch.
    p = np.frombuffer(batch.p, np.float32).reshape(-1,3)
    n = np.frombuffer(batch.n, np.float32).reshape(-1,3)
    c = np.frombuffer(batch.c, np.uint8).reshape(-1,4)
    return p, n, c


def _rgb(c):
    return c[:,0].astype(int)*65536+c[:,1].astype(int)*256+c[:,2]


def _split_shell(batch, centre):
    """Round the existing shell and its gaskets, preserving all 122 panels.

    Every original edge gets one shared midpoint. The shell and gasket carry
    distinct vertices along their boundary, but share positions there. Round
    both with the same formula so no cracks or T-junctions open in the dome.
    """
    p, n, c = _read(batch)
    idx = np.frombuffer(batch.i, np.uint32).reshape(-1,3)
    code = _rgb(c)
    within = np.linalg.norm(p-centre,axis=1)
    surface = (within>5.86)&(within<5.94)&np.isin(code,[0xFAFBF8,0xEDF0EB,0x555E62,0x333B41])
    faces = surface[idx].all(axis=1)
    if not faces.any():
        return
    tri = idx[faces]
    # Vertices in the surface are never shared with other structures.
    if surface[idx[~faces]].any():
        raise ValueError('Weather dome lost its separate panels')
    edges = np.stack((tri, np.roll(tri,-1,axis=1)),axis=-1).reshape(-1,2)
    unique, inverse = np.unique(np.sort(edges,axis=1),axis=0,return_inverse=True)
    new = inverse.reshape(-1,3).astype(np.uint32)+np.uint32(len(p))
    a,b,d = tri.T
    u,v,w = new.T
    idx[faces] = np.column_stack((a,u,w))
    extra = np.vstack([np.column_stack(f) for f in ((u,b,v),(w,v,d),(u,v,w))])

    ids = np.where(surface)[0]
    link = np.zeros(len(p),dtype=np.int32)
    link[ids] = np.arange(len(ids))
    original = (p[ids]-centre)/within[ids,None]
    # A 14 mm recessed weather seal. Its darker equatorial band and the
    # original staggered bolt pattern remain legible against the ivory skin.
    radius = np.where(abs(within[ids]-5.91)<.002,5.899,5.913)
    direction = np.vstack((original,original[link[unique]].mean(axis=1)))
    direction /= np.linalg.norm(direction,axis=1,keepdims=True)
    radius = np.r_[radius, radius[link[unique]].mean(axis=1)]
    q = centre + radius[:,None]*direction
    kind = code[np.r_[ids,unique[:,0]]]
    y = direction[:,1]
    age = np.clip(.76-1.5*y,0,1)
    # Dark lower reflection, mild dust at the protected seam lip and a
    # deliberately small warm variation between neighbouring panels.
    panel = np.where((kind==0xEDF0EB)[:,None],[242,241,233],[249,249,243])
    colour = panel - np.clip(-y-.019,0,1)[:,None]*[46.,47.,50.]
    dark = np.where((kind==0x333B41)[:,None],[57,53,48],[105,104,100])
    rubber = (kind==0x555E62)|(kind==0x333B41)
    colour[rubber] = (dark-age[:,None]*[14.,19.,22.])[rubber]

    j = len(ids)
    p[ids], n[ids] = q[:j], direction[:j]
    c[ids,:3] = np.rint(colour[:j])
    rgba = np.ones((len(unique),4),dtype=np.uint8)*255
    rgba[:,:3] = np.rint(colour[j:])
    del p,n,c,idx
    batch.p.frombytes(q[j:].astype(np.float32).tobytes())
    batch.n.frombytes(direction[j:].astype(np.float32).tobytes())
    batch.u.frombytes(bytes(8*len(unique)))
    batch.c.extend(rgba.tobytes())
    batch.i.frombytes(extra.astype(np.uint32).tobytes())


def radome(g):
    centre = np.array(g.p(0,-.68,69.15))
    _split_shell(g.mesh('solid'), centre)
    # Keep the little clips clear of the smoother skin.
    p, n, c = _read(g.mesh('metal'))
    r = np.linalg.norm(p-centre,axis=1)
    clip = (_rgb(c)==0x454E51)&(r>5.9)&(r<5.94)
    normal = (p[clip]-centre)/r[clip,None]
    p[clip] = centre+normal*5.924
    n[clip] = normal


def _glass(g, palette, contains):
    """Grade existing recesses and keep their mullions, blinds and lit panes."""
    p, n, c = _read(g.mesh('window'))
    x,d,h = _coordinates(g,p.astype('f8'))
    code = _rgb(c)
    visible = contains(x,d,h)
    # Each existing glass vertex gets a subtle spatially continuous daylight
    # reflection. This also works on the curved north wall and fanlights.
    ripple = 6*np.cos(.52*x+.158*h)+4*np.sin(1.81*x-.47*h)
    brightness = np.clip(.84+.019*(h-5),.81,1.16)
    for old, new in palette.items():
        ok = (code==old)&visible
        base = np.array(rgb(new)[:3])
        colour = brightness[ok,None]*base+ripple[ok,None]
        c[ok,:3] = np.clip(np.rint(colour),0,255)


def _surface(g, palette, contains):
    p, n, c = _read(g.mesh('solid'))
    x,d,h = _coordinates(g,p.astype('f8'))
    code = _rgb(c)
    visible = contains(x,d,h)
    for old,new in palette.items():
        c[(code==old)&visible,:3] = rgb(new)[:3]


def _runoff(g, rng, x, d, top, width, height, base, stain, count):
    """Subtle runoff with a dark centre fading to the undisturbed render."""
    pitch = width/count
    for i in range(count):
        half = min(.062,pitch*rng.uniform(.08,.22))
        u = x+(i+rng.uniform(.26,.74))*pitch-width/2
        y = top-height*rng.uniform(.25,1)
        warm = tint(stain,rng.uniform(.98,1.04))
        for a,b,ca,cb in ((u-half,u,base,warm),(u,u+half,warm,base)):
            g.quad((a,d,y),(b,d,y),(b,d,top),(a,d,top),
                   base,shade=(base,base,cb,ca))


def _weather_fins(g, x, index, side):
    # Each office bay is split into two narrower paired lights. The small
    # relief on the west jamb must step around the open transoms from the
    # street pass. Retain their original swing, text and sill geometry.
    start = 8.57
    for i in range(2,10):
        if i%2 or (index*3+i*5+side)%7!=3:
            continue
        lo = 4.47+3.73*(i-1)+.92+2.05*.72+.057
        if lo>start:
            g.box(x,.142,start,.229,.256,lo-start,0xD6D4CB)
        g.box(x+.039,.142,lo,.145,.256,.516,0xD6D4CB)
        start = lo+.516
    g.box(x,.142,start,.229,.256,40.957-start,0xD6D4CB)
    for i in range(2,11):
        sill = 4.47+3.73*(i-1)+.92
        g.panel(x,.274,sill-.087,.221,.022,0xB1AEA6)
        for k in (-1,1):
            # The opening sill sits on the old frame, not the window glass.
            g.panel(x+k*.824,.125,sill-.056,1.338,.055,0xE0DDD2,upper=0xB2ABA0)
    # A deep, three-blade louvre with dark returns below each top-floor bay.
    g.panel(x,.399,40.974,3.341,1.421,0x4B4943,upper=0x333537)
    for j in range(3):
        h = 41.12+j*.413
        r = 1.666
        g.quad((-r+x,.581,h),(r+x,.581,h),(r+x,.407,h+.102),(-r+x,.407,h+.102),
               0xD9D6CD,shade=(0xE0DCD3,0xE0DCD3,0xACA89F,0xACA89F))
        g.panel(x,.581,h-.085,r*2,.085,0xBEBAB0,upper=0xDAD8D0)
        g.quad((x-r,.405,h+.013),(x+r,.405,h+.013),(x+r,.581,h-.085),(x-r,.581,h-.085),
               0x7A756C)


def weather(g):
    radome(g)
    _glass(g, {0x648394:0x455158,0x80A8BA:0x718083,0x789BAE:0x606D72,0x9EB3BB:0x8F999A},
           lambda x,d,h:(abs(x)<6)&(abs(d)<7)&(h>62.33)&(h<64.54))
    _glass(g, {0x386375:0x465056,0x1E3C4D:0x313C42,0x648697:0x6A7378,0x90A3AF:0x939B9A},
           lambda x,d,h:(abs(x)<29.43)&(abs(d)>12.6)&(h>8.1)&(h<46.16))
    # Long pearl-coloured fins between the runs of four narrow lights.
    # The projecting top louvre and the dark spine remain unobstructed.
    rng = Random(719)
    f = g.at(0,14.774)
    for side in (-1,1):
        for j in range(6):
            x = side*(3.78+j*3.86)
            edge = .337
            for k in range(2,11):
                h = 4.47+3.73*(k-1)
                f.panel(x,edge,h+.33,.434,.019,0xB8BAB2)
            _runoff(f,rng,x,edge,40.91,.39,.97,0xDDDEDA,0xA6A298,4)
            u = side*(5.69+j*3.86)
            _weather_fins(f,u,j,side)
            f.box(x,.304,40.937,.533,.423,1.491,0xD2D0C9)
            f.panel(x,.52,41.0,.433,1.416,0xDDDEDA)
            _runoff(f,rng,u,.008,45.38,2.98,.78,0xD2D0C9,0x77746A,9)
            # Distinct darker concrete lintel and narrow linking drip edge.
            f.panel(u,.009,45.26,3.096,.134,0xB3B1AA,upper=0x85877E)
        f.box(side*26.87,.3,40.949,.548,.456,1.471,0xD2D0C9)
        top = side*15.33
        for i in centres(10,2.264):
            f.panel(top+i,.395,45.424,.012,.839,0xADADA7)
            _runoff(f,rng,top+i,.392,46.255,1.85,.602,0xD2D0C9,0x918C80,4)
    # The north-facing curved spandrels have dressed stone joints. Follow
    # each actual chord, not a cylinder that would cut through the windows.
    north = g.at(0,-12.606,tau/2)
    ring = [(x,.621+2.571*(1-(x/8.43)**2)) for x in centres(15,16.86/14)]
    for (x,d),(u,e) in zip(ring,ring[1:]):
        for k in range(3,12):
            h = 4.47+3.73*(k-1)
            mid = (x+u)*.5
            depth = (d+e)*.5+.011
            north.panel(mid,depth,h-.219,.016,.863,0xBAB6AB)


def _marble(g, columns):
    # Reuse the flutes, joint cylinders and the seven soffit lights. Shade the
    # existing stone by angle and height instead of adding decals over grooves.
    p,n,c = _read(g.mesh('solid'))
    x,d,h = _coordinates(g,p.astype('f8'))
    code = _rgb(c)
    around = (abs(x)<15.)&(abs(d-21.23)<1.14)&(h>=1.432)&(h<15.816)
    idx = np.where(around)[0]
    x,d,h = x[idx],d[idx]-21.23,h[idx]
    x -= np.array(columns)[np.argmin(abs(x[:,None]-np.array(columns)[None,:]),axis=1)]
    r = np.hypot(x,d)
    codes = code[idx]
    joints = (codes==0xAEAEAD)&(abs(r-.845)<.0006)&(h<14.83)
    c[idx[joints],:3] = [125,124,121]
    stone = np.isin(codes,[0xD7D7D5,0xBFBFBF,0xB7B6B6,0xE1E0DF,0xE6E4DF,0xAEAEAD])&~joints
    # Mild differences in cut and polishing, warmer reflected light on
    # the lower shaft, soft contact shadow at the underside of the cornice.
    tone = np.cos(np.arctan2(x,d)*13)*.024+np.sin(x*8+d*5)*.017
    tone += .967-.174*np.clip((h-11.45)/4,0,1)
    channel = c[idx[stone],:3]*tone[stone,None]
    c[idx[stone],:3] = np.clip(np.rint(channel),0,255)


def _cap_shadow(g, x):
    for i in range(24):
        a = tau*i/24
        b = tau*(i+1)/24
        def p(t,r):
            return x+r*cos(t),21.23+r*sin(t),15.809
        # Below the soffit, above its narrow grooves and downlights.
        g.quad(p(a,1.119),p(a,1.441),p(b,1.441),p(b,1.119),0x8F8B87,
               shade=(0x8F8B87,0xD7D7D5,0xD7D7D5,0x8F8B87))


def _arch(g, x, step):
    z = .831+4.054*6-.132
    radius = step*.573*.5
    top = z+2.911-radius
    for k in range(1,12):
        t = k*tau/24
        def edge(a,r,d):
            return x+r*cos(a),d,top+r*sin(a)
        # The joint sits on the bevel of each original voussoir.
        g.quad(edge(t+.007,radius+.108,.422),edge(t-.007,radius+.108,.422),
               edge(t-.007,radius+.234,.448),edge(t+.007,radius+.234,.448),
               0x8B8883)
        g.quad(edge(t+.007,radius+.003,.423),edge(t-.007,radius+.003,.423),
               edge(t-.007,radius+.106,.423),edge(t+.007,radius+.106,.423),
               0x716E6A)
    for k in range(12):
        a = k*tau/24
        b = (k+1)*tau/24
        def lip(t,r,d):
            return x+r*cos(t),d,top+r*sin(t)
        g.quad(lip(a,radius-.018,.081),lip(b,radius-.018,.081),
               lip(b,radius-.016,.387),lip(a,radius-.016,.387),
               0x514F4C,shade=(0x464747,0x464747,0x8C8A85,0x8C8A85))
    for sign in (-1,1):
        g.panel(x+sign*(radius-.042),.083,z,.046,top-z-.021,0x6A6864,'metal')
        for y in (z+.57,z+1.39):
            g.panel(x+sign*(radius+.097),.429,y,.176,.016,0x93908D)


def library(g):
    columns = (-12.25,-8.16,-4.08,4.08,8.16,12.25)
    _marble(g,columns)
    _glass(g,{0x405369:0x72808C,0x293A4D:0x3D4E5C,0x647483:0x8C989F},
           lambda x,d,h:(abs(x)<15.35)&(d>17.66)&(d<23.)&(h>=5)&(h<28.12))
    for x in columns:
        _cap_shadow(g,x)
    # Deep transom recesses behind the six freestanding columns.
    back = g.at(0,17.62)
    for k in range(3):
        z = 5.064+3.874*k
        for j,x in enumerate(centres(16,1.895)):
            back.panel(x,.064,z+2.778,1.842,.255,0x4B5158,'window',0x2D3336)
            back.panel(x,.074,z+.017,1.818,.032,0x929899,'metal')
            back.panel(x-.868,.07,z+.088,.033,1.828,0xB2B5B1,'metal')
            if (j+5*k)%9 in (2,5,6):
                back.panel(x+.568,.062,z+.061,.609,1.825,0x53606C,'window',0x889298)
        back.panel(0,.391,z+3.066,30.417,.034,0xA09F9D)
        back.panel(0,.392,z+3.692,30.421,.044,0xE3E2DB)
    step = (31.54-.85)/8
    top = g.at(0,22.825)
    for x in centres(8,step):
        _arch(top,x,step)
        for k in range(2):
            z = 17.047+4.054*k
            # Dressed stone returns at the jambs, a darker inner jamb and
            # pronounced line of shade under the circular stone medallion.
            for sign in (-1,1):
                edge = x+sign*step*.573*.5
                top.panel(edge+.075*sign,.352,z+.068,.133,2.439,0xB5B3B0,upper=0x8C8A88)
                top.panel(edge-.042*sign,.057,z+.063,.035,2.465,0x474D50,'metal')
                top.panel(edge+.075*sign,.359,z+1.522,.136,.018,0x787571)
                top.panel(x+sign*.843,.063,z+.037,.017,1.79,0xACAFAB,'metal')
            top.panel(x,.364,z+2.563,step-.303,.042,0x807F7C,upper=0xABAAA7)
            top.panel(x,.364,z+3.709,step-.303,.064,0xCFCDC7,upper=0xE3E1DA)
            top.panel(x,.1,z+1.865,2.144,.027,0xB2B2AA,'metal')


def _curtain(g, x, d, h, w, height, hue, folds, seed):
    """A drawn curtain behind a dark mullion. Small relief suggests folds."""
    rng = Random(seed)
    edge = x-w/2
    for j in range(folds):
        end = x+w/2 if j+1==folds else edge+w/folds*rng.uniform(.87,1.06)
        mid = edge+(end-edge)*rng.uniform(.36,.59)
        drop = height-rng.uniform(.003,.023)
        bright,dark = tint(hue,rng.uniform(.97,1.11)),tint(hue,rng.uniform(.74,.93))
        for u,e,v,f,col0,col1 in ((edge,d,mid,d+.007,dark,bright),
                                   (mid,d+.007,end,d,bright,dark)):
            g.quad((u,e,h),(v,f,h),(v,f,h+drop),(u,e,h+drop),col0,'window',
                   (tint(col0,.81),tint(col1,.78),col1,col0))
        edge = end


def shangxian(g):
    front = g.at(0,8.855)
    lobby = front.at(9.948,.43)
    # The warm render is slightly less saturated than the canopy. Existing
    # entry stone, brass lettering and glazing at player height stay intact.
    _surface(g,{0xDFBEA0:0xD6BA9E,0xD7CABB:0xD5CABF},
             lambda x,d,h:(abs(x)<36.1)&(d>=8.84)&(d<=10.88))
    _glass(g,{0x52595D:0x50595C,0x747E80:0x80868A,0x4A5352:0x4F5051,
              0x363C42:0x3D4346,0x96A09D:0xA9A8A2},
           lambda x,d,h:(abs(x)<35.)&(d>8.875)&(d<10.45)&(h>5.29)&(h<28.64))
    rng = Random(921)
    # Empty or partially drawn curtains in the three-bay glazed stair hall.
    # Leave both of the lit bays and the railing above the name unobscured.
    drawn = {
        (1,0,0):.75,(1,0,2):.39,(1,2,0):.82,(1,2,1):.86,(1,2,2):.56,
        (2,1,0):.48,(2,1,1):.78,(2,1,2):.71,(2,2,2):.61,(3,0,1):.39,
        (3,2,0):.73,(3,2,1):.55,(4,1,2):.66,(5,0,0):.66,(5,2,2):.81,
        (6,0,1):.86,(6,0,2):.72,(6,1,0):.41}
    for k in range(7):
        h = 5.376+3.479*k
        for j,x in enumerate(centres(3,3.197)):
            for i,dx in enumerate((-.978,0,.978)):
                u = x+dx
                width = drawn.get((k,j,i))
                if width:
                    tint0 = (0xBCBBB4,0xCDCBC7,0xB7B5AC)[(j+2*k)%3]
                    _curtain(lobby,u+(.857-width)*.5*(1 if i else -1),1.158,h+.15,
                             width,1.954,tint0,round(width/.093),19*j+37*k+17*i)
                lobby.panel(u,1.167,h+2.052,.874,.094,0x636258,'window',0x363630)
                lobby.panel(u-.411,1.17,h+.138,.022,1.906,0x9D9F9B,'metal')
            lobby.panel(x,1.192,h+1.036,2.866,.012,0xDEDECB,'metal')
            lobby.panel(x,1.173,h+.138,2.885,.04,0x858780,'metal')
        if k<6:
            _runoff(lobby,rng,0,1.089,h+3.083,9.3,.547,0xD6BA9E,0xB69A80,19)
    for i in range(21):
        if 12<=i<=14:
            continue
        u = (i-10)*3.316
        for j in range(1,8):
            h = 5.348+3.536*(j-1)
            # On the wall below a sill, clear of all projecting louvres and
            # the transom of the floor below.
            _runoff(front,rng,u,.004,h-.122,2.773,.827,0xD6BA9E,0xB29A83,4)
            if (i*7+j*3)%13 in (0,4):
                _curtain(front,u-.287,.061,h+.111,.493,.982,
                         0xC4C0B6 if (i+j)%3 else 0xA6A49C,5,i*31+j)
    # Dirt concentrates just below the outer canopy return and fades before
    # the eight stone panels added in street_detail.
    _runoff(lobby,rng,0,3.401,5.312,10.82,.137,0xD2B295,0x9B775C,53)
    _runoff(lobby,rng,0,3.535,5.59,11.09,.138,0xDFBEA0,0xB1937A,53)


def bake(pack):
    weather(Face(pack,-1537.68,210.79,radians(7.956)))
    library(Face(pack,-2386.63,381.03,radians(6.953)))
    shangxian(Face(pack,-1914.84,261.076,radians(9.87)))


def station(frame,span,count,nameplate):
    """Outer aluminium skin of the NUIST station only, in its existing frame.

    The local datum is the silver wall of the platform. Leave the continuous
    hall windows, bridge opening and clear platform glazing in place. The
    metal end return begins one module in, above the blue overhanging sill.
    """
    g = Face(frame.m,frame.x,frame.z,-frame.yaw)
    step = span/count
    rng = Random(318)
    for j,x in enumerate(centres(count,step)):
        edge = min(j,count-1-j)
        # Faint discolouration at the folded aluminium sill. Restrict texture
        # to the end panels so the long band still reads as a single element.
        neutral = (0xD6DBE1,0xD1D6DF,0xD4D9DF,0xD3D9E3)[j%4]
        g.panel(x,.095,10.866,step-.022,.193,0xA7A7A5,upper=neutral)
        g.panel(x,.095,12.429,step-.022,.174,neutral,upper=0xAAAEB7)
        if edge>=15:
            continue
        for y,col,hi in ((10.172,0x616CA0,0x535779),(12.672,0x52577B,0x44455F)):
            g.panel(x,.204,y,step-.023,.639,col,upper=hi)
            _runoff(g,rng,x,.209,y+.629,step-.071,.546,col,0x393948,6)
            g.panel(x+step*.5-.018,.211,y,.015,.639,0x57525A)
        if 1<=edge<5:
            g.panel(x,-.034,13.42,step-.028,.253,0xC5C6C7,upper=neutral)
            _runoff(g,rng,x,-.032,16.353,step-.057,.562,neutral,0xA8ABB0,4)
    # Seat each inner truss post on the continuous sill below the glazing.
    for j in range(1,12):
        x = (j/12-.5)*(span+2.219)
        frame.rod((x,-.158,13.379),(x,-.158,14.171),.121,0xC7CACB)
        g.box(x,-.158,13.393,.296,.283,.103,0x989C9D)
    offset = span/2-4.23*step-3.219
    for side in (-1,1):
        # Triangulate both overhanging ends of the paired roof chords. The
        # first post is present in the original 48-bay truss, the last is not.
        end_post = side*(span+2.219)*.5
        jamb = side*(span*.5-.132)
        if side>0:
            frame.rod((end_post,-.158,16.622),(end_post,1.168,17.254),.104,0x949C9F)
            frame.rod((end_post,-.158,14.15),(end_post,-.158,17.902),.121,0xC7CACB)
        frame.rod((end_post,-.158,14.201),(jamb,-.158,13.235),.11,0xA7AAA6)
        frame.rod((end_post,-.158,14.204),(jamb,-.158,14.204),.073,0x929791)
        g.box(jamb,-.154,13.281,.132,.294,3.764,0xBBC0C3)
        g.box(end_post,-.158,14.112,.241,.239,.183,0x868B88)
        # Narrow return at the exposed corner of the upper cladding.
        u = side*(span/2-step-.047)
        g.box(u,-.137,13.359,.081,.312,3.734,0xC3C6C8)
        g.box(u+.043*side,-.069,13.397,.042,.219,3.647,0x848688)
        g.box(u-side*3.951*step,-.046,13.406,.079,.151,3.274,0xB2B5B4)
        # Under the end bays: shadowed drip edge, concrete face, a small
        # surface rain drain with collars. Stay below the hall's window sill.
        w = 14*step
        end = span/2-w/2
        g.box(side*end,-.082,9.916,w,.259,.177,0xC3C2BE)
        g.panel(side*end,.056,9.937,w-.021,.142,0xA7A6A2,upper=0x919089)
        for i in range(14):
            x = side*(span/2-(i+.5)*step)
            g.panel(x,.062,9.941,.013,.141,0x878680)
        beam = g.at(side*end,0)
        beam.panel(0,-.078,6.404,w-.023,1.229,0xA4A29D,upper=0x838581)
        for k in centres(7,2*step):
            beam.panel(k,-.071,6.431,.019,1.193,0x737975)
        beam.panel(0,-.067,7.553,w-.023,.074,0x969693,upper=0xC4C4BF)
        for x in (end-4*step,end+2*step):
            a = side*x
            b = a+side*.119
            c = a+side*1.84
            frame.rod((a,-.019,7.597),(a,-.019,6.766),.044,0x948D80)
            frame.rod((a,-.019,6.766),(b,-.019,6.648),.046,0xA09686)
            frame.rod((b,-.019,6.648),(c,-.019,6.58),.044,0x847D70,cap=True)
            for h in (6.871,7.441):
                g.box(a,-.024,h,.15,.143,.047,0x726E67)
        # Stand-off letters project from two short channels. Set the flower
        # beside the glass return with the text opening towards the clear bays.
        x = side*offset
        place = frame.relative(x,0)
        nameplate(place)
        for y in (11.534,12.168):
            g.box(x+.883,.177,y,6.068,.062,.037,0x9A9C96)
            for i in range(7):
                u = x+.883+(i-3)*1.007
                g.box(u,.155,y-.043,.066,.118,.112,0x585B59)
        g.box(x+.886,.147,10.963,1.182,.097,.038,0x747A77)
        g.box(x-3.219,.115,11.394,.602,.066,.638,0x66555A)
