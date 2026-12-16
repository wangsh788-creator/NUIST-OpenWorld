"""Jiangpu 219: original long-roof compact four door sport saloon. X right, Y front, Z up."""
from kit import *
from wheels import car_wheels
from fontlines import text
MAT=PALETTE.copy()
MAT.update(coat=('#247E8D','coat'),glass=('#243748','glass'),glasslight=('#345269','glass'),contour='#14282F')
B=Vehicle('car',MAT)
w=interp([(-2.285,.840),(-2.10,.893),(-1.78,.918),(-1.45,.938),(-1.20,.935),(-.68,.919),(.05,.908),(.8,.92),(1.33,.935),(1.65,.929),(2.03,.896),(2.30,.823)])
zc=interp([(-2.285,.943),(-2.095,.965),(-1.95,.970),(-1.655,.970),(-.6,.934),(.40,.903),(1.05,.899),(1.53,.855),(1.96,.790),(2.225,.722),(2.30,.698)])
zs=interp([(-2.285,.829),(-2.12,.862),(-1.87,.912),(-1.47,.939),(-1.15,.926),(-.84,.882),(-.23,.844),(.56,.827),(1.1,.845),(1.445,.846),(1.71,.808),(2.08,.734),(2.30,.648)])
zlow=interp([(-2.285,.231),(-2.06,.206),(-1.80,.159),(-.85,.153),(.45,.15),(1.61,.153),(2.08,.152),(2.30,.155)])
def bend(x,y):
    return y - sign(y)*smooth((abs(y)-1.81)/.49)*(.049*(x/.91)**2+.126*(x/.91)**5)
def fold(y):
    dy=abs(abs(y)-1.371)
    return sat((.423-dy)/.059)
def arch(y,low):
    dy=abs(abs(y)-1.371)
    if dy<=.374:return .302+.413*sqrt(max(0,1-(dy/.374)**2))
    if dy<.39:return .302+(.159-.302)*(dy-.374)/.016
    return low
def flank(y,s=1):
    a=w(y);l=zlow(y);b=zs(y)
    base=arch(y,l);e=fold(y)
    # fold deforms from inset sill to rolled wheel arch to shoulder
    ap=1-smooth((base-.22)/.41)
    def node(scale,h):
        x=a*scale
        return ar((s*x,bend(x,y),h))
    return ar([
        node(.905+.086*e,base),
        node(.944+.052*e,base+.041*(b-base)),
        node(.975+.026*e,base+.126*(b-base)),
        node(.976+.028*e,base+.235*(b-base)),
        node(.967+.038*e,base+.39*(b-base)),
        node(.995+.010*e,base+.657*(b-base)),
        node(1.,base+.763*(b-base)),
        node(.995,base+.792*(b-base)),
        node(.997,base+.824*(b-base)),
        node(.982,base+.921*(b-base)),
        node(.946,b)])
def fpoint(s,y,z,add=.0):
    flankpts=flank(y,s);zz=flankpts[:,2];x=float(np.interp(z,zz,flankpts[:,0]))
    return ar([x+s*add,bend(abs(x),y),z])
def bonnet(s,y):
    a=w(y);h=zc(y);b=zs(y)
    hump=-.024*smooth((y-.95)/.57)+.009*smooth((-y-1.52)/.41)
    def node(t,drop,off=0):
        x=a*t
        return ar((x*s,bend(x,y),mix(h,b,drop)+off))
    return ar([node(0,0),node(.34,.049),node(.49,.15,hump*.39),node(.583,.24,hump),node(.61,.23,hump*.63),node(.68,.19,.006),node(.785,.30,.004),node(.863,.6),node(.924,.866),node(.946,1)])
def top(x,y,dz=0):
    sides=bonnet(sign(x),y)
    return ar([x,bend(abs(x),y),float(np.interp(abs(x),abs(sides[:,0]),sides[:,2]))+dz])
def basebody():
    ys=np.unique(np.round(np.r_[lin(-2.285,2.30,48),-2.245,-2.225,2.24,2.27,-2.025,2.02,
        *[v+.374*np.cos(lin(0,pi,20)) for v in (-1.371,1.371)],
        *[[v+t*k for k in (-1,1) for t in (.389,.383,.412,.46)] for v in (-1.371,1.371)]],5))
    ys=[float(y) for y in ys if not(.3739<abs(abs(y)-1.371)<.3741 and abs(abs(abs(y)-1.371)-.374)>.0000001)]
    B.box('black',[0,0,.171],[1.347,4.18,.053],.13,3)
    B.box('trim',[0,0,.180],[1.645,1.88,.07],.106,3)
    for s in [-1,1]:
        B.grid('coat',[flank(y,s) for y in ys],ref=X*s)
        B.grid('coat',[bonnet(s,y) for y in ys],ref=Z)
        inner=[]
        for y in ys:
            v=flank(y,s)[0];q=ar([s*.657,v[1]*.999,v[2]-.014]);inner.append([v,q])
        B.grid('trim',inner,ref=-Z)
        # Shield the wheelhouse from through-light, including when viewed from road level.
        B.grid('black',[[q,ar([q[0],q[1],.154])]for _,q in inner],ref=s*X)
        B.grid('trim',[[q,ar([0.,q[1],.154])]for _,q in inner],ref=-Z)
        for axle in (-1.371,1.371):
            yy=np.round(axle+np.r_[-.389,-.383,-.374*np.cos(lin(0,pi,20)),.383,.389],5)
            B.tube('trim',[flank(y,s)[0] for y in yy],.008,5,cap=False)
        # Rocker blade with inset gloss strip.
        lo=[];hi=[]
        for y in lin(-.98,.98,19):
            l=zlow(y)
            xt=.890+.029*(abs(y)/.98)**2
            lo.append([[s*(xt-.044),y,l+.037],[s*xt,y,l+.02],[s*(xt+.004),y,l-.024],[s*(xt-.065),y,l-.029]])
            hi.append([s*(xt+.005),y,l+.014])
        B.profile('seam',lo,flip=s<0)
        B.tube('steel',hi,.0042,5)
        # paired bonnet creases
        for yy in (lin(.984,2.22,32),lin(-2.19,-1.899,10)):
            a=[]
            for y in yy:
                v=bonnet(s,y)[5].copy()
                v+=Z*.002;a.append(v)
            B.tube('seam',a,.0039,5)
    for e in [-1,1]:
        y=2.30 if e==1 else -2.285
        for s in [-1,1]:
            shell=[]
            for j,(x0,h0) in enumerate(zip(np.linspace(0,.946,14),np.linspace(0,1,14))):
                h=top(s*x0*w(y),y)[2]
                shell.append([ar([s*x0*abs(f[0])/.946,bend(x0*abs(f[0])/.946,y),mix(zlow(y),h,(f[2]-zlow(y))/(zs(y)-zlow(y)))]) for f in flank(y,s)])
            B.grid('coat',shell,ref=Y*e)
            B.grid('trim',[[row[0],row[0]-e*Y*.263-Z*.009] for row in shell],ref=-Z)
        B.cylinder('trim',[-.718,e*1.371,.333],[.718,e*1.371,.333],.041,10)
        B.box('trim',[0,e*1.371,.157],[1.293,.315,.062],.056,2,.017)
        B.box('black',[0,e*1.963,.205 if e<0 else .176],[1.578,.385,.047],.039,2,.018)
        for s in (-1,1):
            B.cylinder('gun',[s*.485,e*1.312,.177],[s*.690,e*1.371,.287],.032,8)
    for s in (-1,1):
        B.box('gun',[s*.629,0,.145],[.073,1.86,.024],.017,2,.006)
    for j in range(7):
        B.box('trim',[0,(j-3)*.229,.140],[1.142,.055,.03],.014,1,.007)
def face(direction,x,z,d=0):
    y=2.30 if direction==1 else -2.285
    return ar([x,bend(abs(x),y)+direction*d,z])
def fpanel(mat,e,pts,d=.015):
    # subdivided rounded intake panel
    for (x0,lo0,hi0),(x1,lo1,hi1) in zip(pts[:-1],pts[1:]):
        B.grid(mat,[[face(e,x0,lo0,d),face(e,x0,hi0,d)],[face(e,x1,lo1,d),face(e,x1,hi1,d)]],ref=e*Y)
        for h0,h1,normal in ((lo0,lo1,-Z),(hi0,hi1,Z)):
            B.grid(mat,[[face(e,x0,h0,i),face(e,x1,h1,i)] for i in (-.012,d)],ref=normal)
    for (x,lo,hi),dx in ((pts[0],-1),(pts[-1],1)):
        if x:
            B.grid(mat,[[face(e,x,lo,i),face(e,x,hi,i)] for i in (-.012,d)],ref=X*dx*sign(x))
def lightstrip(mat,e,a,r,d=.025,n=6):
    B.tube(mat,[face(e,x,z,d) for x,z in a],r,n)
def bumper():
    # sculpted lower intake, mesh, air curtains, shoulder-height lights
    for s in (-1,1):
        fpanel('trim',1,[(0,.181,.453),(s*.167,.186,.456),(s*.402,.192,.465),(s*.448,.209,.479),(s*.520,.232,.440),(s*.527,.235,.379),(s*.575,.284,.310)],.017)
        fpanel('black',1,[(0,.227,.415),(s*.198,.227,.418),(s*.385,.232,.423),(s*.434,.238,.423),(s*.527,.290,.303)],.023)
        for y in (.254,.292,.334,.372,.399):
            a=.494-(y-.28)*.5
            lightstrip('gun' if y==.254 else 'trim',1,[(0,y),(s*a*.5,y+.0015),(s*a,y+.005)],.0065,.030,5)
        for x in (.043,.097,.151,.205,.259,.313,.367):
            lightstrip('trim',1,[(s*x,.246),(s*(x+.039),.404)],.0042,.03,4)
        fpanel('seam',1,[(s*.544,.369,.430),(s*.592,.255,.513),(s*.665,.237,.535),(s*.750,.25,.524),(s*.757,.327,.5)],.020)
        fpanel('black',1,[(s*.621,.28,.45),(s*.653,.257,.49),(s*.710,.276,.493),(s*.720,.343,.483)],.029)
        lightstrip('gun',1,[(s*x,z) for x,z in [(.602,.478),(.621,.259),(.745,.269)]],.008,.036)
        for k in (.311,.363,.418):
            lightstrip('trim',1,[(s*.63,k),(s*.737,k+.012)],.009,.037,4)
        # eyebrow and pair of projector units
        fpanel('seam',1,[(s*x,a,b)for x,a,b in [(.185,.601,.606),(.318,.567,.632),(.512,.533,.661),(.693,.543,.679),(.766,.578,.664),(.78,.633,.652)]],.024)
        fpanel('glasslight',1,[(s*x,a,b) for x,a,b in [(.30,.599,.615),(.483,.552,.645),(.572,.543,.642),(.702,.565,.658),(.75,.585,.650)]],.030)
        for x in (.497,.624):
            p=face(1,x*s,.600,.041)
            B.cylinder('steel',p,p+.014*Y,.046,12)
            B.cylinder('glass',p+.014*Y,p+.020*Y,.036,12)
            B.cylinder('headlight',p+.021*Y,p+.023*Y,.021,12)
        lightstrip('headlight',1,[(s*x,z) for x,z in [(.234,.602),(.365,.624),(.517,.648),(.691,.667),(.756,.655)]],.0108,.043)
        lightstrip('headlight',1,[(s*x,z) for x,z in [(.41,.566),(.533,.544),(.645,.552),(.679,.566)]],.006,.047)
        lightstrip('amber',1,[(s*.746,.595),(s*.745,.639)],.009,.048)
        # rear fascia glass and long blade lamps
        fpanel('trim',-1,[(s*x,a,b)for x,a,b in [(0,.711,.803),(.38,.707,.804),(.529,.683,.823),(.683,.659,.846),(.765,.70,.836),(.79,.784,.815)]],.022)
        fpanel('red',-1,[(s*x,a,b)for x,a,b in [(.282,.757,.77),(.521,.701,.790),(.664,.679,.812),(.766,.739,.8),(.779,.785,.8)]],.032)
        lightstrip('brake',-1,[(s*x,z) for x,z in [(0,.76),(.27,.76),(.413,.764),(.512,.784),(.592,.792),(.691,.809),(.788,.800)]],.011,.044)
        lightstrip('brake',-1,[(s*x,z) for x,z in [(.466,.75),(.548,.72),(.668,.692),(.736,.740),(.759,.776)]],.012,.046)
        for x in (.534,.573,.612,.651,.690,.729):
            lightstrip('brake',-1,[(s*x,.726),(s*(x+.025),.770)],.006,.045,5)
        lightstrip('white',-1,[(s*.385,.727),(s*.505,.721)],.005,.04)
        fpanel('seam',-1,[(s*x,a,b) for x,a,b in [(0,.204,.379),(.406,.193,.398),(.564,.209,.422),(.672,.238,.438),(.738,.258,.426),(.782,.311,.414)]],.019)
        lightstrip('brake',-1,[(s*.562,.407),(s*.680,.424),(s*.731,.411)],.011,.033)
        for x in (.189,.353,.507):
            p=face(-1,s*x,.283,.022)
            B.box('black',p,[.022,.06,.149])
        for e in (-1,1):
            zz=.907 if e==-1 else .685
            lightstrip('seam',e,[(s*x,zz-.038*(x/.687)**1.6) for x in lin(0,.595,13)],.004,.008)
            z0=.226 if e==-1 else .150
            lip=[]
            for x in lin(.0,.781,15):
                rise=(.041 if e<0 else .015)*(x/.78)**3
                z=z0+rise
                lip.append([face(e,s*x,z+.017,-.104),face(e,s*x,z+.016,.034),face(e,s*x,z-.016,.039),face(e,s*x,z-.023,-.106)])
            B.grid('trim',lip,wrap_u=True,flat=True,flip=e*s==1)
            B.poly('trim',lip[-1],ref=X*s)
    # custom registration, lightning bird badge
    for e in (-1,1):
        z=.563 if e==-1 else .424
        p=face(e,.0,z,.05)
        B.box('seam',p,[.48,.03,.164],.007,k=1)
        B.box('trim',p-e*.026*Y,[.439,.031,.137],.007,k=1)
        p+=e*.018*Y
        B.box('plate',p,[.458,.006,.142])
        B.box('blackplate',p+[.194*e,.005*e,0],[.041,.008,.105])
        text(B,'blackplate','N·21906',p+Y*.007*e-X*.024*e,-e*X,Z,.082,.335,.159)
        z=.838 if e==-1 else .602
        for s in (-1,1):
            B.poly('silver',[face(e,s*x,z+v,.023)for x,v in [(.001,.008),(.056,.032),(.009,-.022),(.000,-.022)]],e*Y)
