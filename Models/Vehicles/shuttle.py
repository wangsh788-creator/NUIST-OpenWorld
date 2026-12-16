"""Campus electric shuttle. Inspired by the September 2026 NUIST welcome-day bus."""
from kit import *
from wheels import car_wheels
from fontlines import text
m=PALETTE.copy()
m.update(coat=('#64B9ED','coat'),white='#EFF6FC',glass=('#273B45','glass'),glasslight=('#364C58','glass'),cyan='#89EEFF',blue='#1875B2',green='#247058',contour='#40556A',ivory='#C7E4EC')
S=Vehicle('bus',m)
a=.976
b=2.818
edge=.177
flat=b-edge
zf=.262
za=1.203
wr=.341
wf=1.782;wb=-1.705
def shrink(z):
    return .011*smooth((z-1.25)/.54)+.014*smooth((z-1.79)/.597)+.025*smooth((.54-z)/.35)
def tip(z,side):
    return b-(.091 if side>0 else .044)*max(0,z-1.22)-.026*smooth((.49-z)/.285)
def rr(z,side):
    return edge+.043*smooth((z-1.05)/1.1)
def cr(z,side):
    return .044+.027*smooth((z-.75)/.51) if side>0 else .017
def face(x,y,z,offset=.0):
    r=rr(z,y);h=a-shrink(z)-r
    d=tip(z,y)+cr(z,y)*(1-min(1.,(x/h)**2)) - (r-sqrt(max(0,r*r-(abs(x)-h)**2)) if abs(x)>h else 0)
    return ar([x,y*(d+offset),z])
def side(s,y,z,offset=.0):
    return ar([s*(a-shrink(z)+offset),y,z])
def capline(s,z,sgn,t,rise=0):
    return face(s*t*(a-shrink(z)),sgn,z,rise)
def sidecap(s,z,e):
    return ar([s*(a-shrink(z)),e*(tip(z,e)-rr(z,e)),z])
def shield(z0,z1,front,mat,cuts=5):
    for s in (-1,1):
        rows=[]
        for z in lin(z0,z1,cuts):
            h=a-shrink(z)-rr(z,front);r=rr(z,front)
            p=[face(s*w,front,z) for w in lin(0,h,9)[:-1]]
            c=ar([s*h,front*(tip(z,front)-r),z])
            p+=[c+ar([s*r*sin(t),front*r*cos(t),0]) for t in lin(0,pi/2,7)]
            rows.append(p)
        S.grid(mat,rows,ref=(front*Y+.3*X*s))
def flanks(z0,z1,mat,cuts=3):
    for s in (-1,1):
        S.grid(mat,[[sidecap(s,z,-1),sidecap(s,z,1)] for z in lin(z0,z1,cuts)],ref=s*X)
def lip(z,mat,thickness=.012):
    for e in (-1,1):
        h=a-shrink(z)-rr(z,e);r=rr(z,e)
        for s in (-1,1):
            c=ar([s*h,e*(tip(z,e)-r),z])
            p=[face(s*w,e,z) for w in lin(0,h,6)[:-1]]
            p+=[c+ar([s*r*sin(t),e*r*cos(t),0]) for t in lin(0,pi/2,8)]
            p.append(side(s,0,z))
            S.tube(mat,p,thickness,5,cap=False)
def low(y):
    d=min(abs(y-wf),abs(y-wb));r=.388
    if d<r:return .351+sqrt(max(0,r*r-d*d))
    return zf
def sides():
    for s in (-1,1):
        ys=np.unique(np.r_[lin(-flat,flat,42),*[a0+.387999*np.cos(lin(0,pi,18)) for a0 in (wf,wb)],*[a0+np.array([-.397,.397])for a0 in (wf,wb)]])
        for i in range(3):
            rows=[]
            for y in ys:
                z=low(y)
                zl,zh=((z,.75),(.75,1.15),(1.15,za))[i]
                if i==0:
                    rows.append([side(s,y,l)for l in [zl,zl+min(.017,(zh-zl)*.12),mix(zl,zh,.315),mix(zl,zh,.665),zh]])
                else:rows.append([side(s,y,l)for l in [zl,zh]])
            S.grid('coat',rows,ref=X*s)
        inner=[]
        for y in ys:
            q=side(s,y,low(y));inner.append([q,q-ar([s*.285,0,.011])])
        S.grid('trim',inner,ref=-Z)
        # rolled wheel arches, dust shields, rub rails
        for y in (wf,wb):
            shape=[(y-.398,.263),(y-.395,.345)]+[(y-.39*cos(t),.35+.389*sin(t)) for t in lin(.01,pi-.01,23)]+[(y+.395,.345),(y+.398,.263)]
            S.tube('white',[side(s,u,z,.006)for u,z in shape],.021,7)
            S.tube('trim',[side(s,u,z-.012,.005)for u,z in shape],.009,6)
            S.box('trim',[s*.858,y-.408,.25],[.18,.022,.233])
            S.ellipsoid('amber',side(s,y,.839,.008),[.015,.051,.032],10,6)
        for start,end in ((-flat,wb-.398),(wb+.398,wf-.398),(wf+.398,flat)):
            S.tube('white',[side(s,y,zf+.014,.009)for y in (start,end)],.017,6)
            S.tube('blue',[side(s,y,zf+.051,.009)for y in (start,end)],.013,5)
        # sweeping routes of the livery. Split near wheel arcs for open silhouette.
        def stroke(material,x0,x1,fn,off):
            runs=[];cur=[]
            for y in lin(x0,x1,66):
                z1,z2=fn(y);z1=max(z1,low(y)+.012)
                if z2<z1+.001:
                    if len(cur)>1:runs.append(cur)
                    cur=[];continue
                cur.append([side(s,y,mix(z1,z2,t),off)for t in (0,.4,1)])
            if len(cur)>1:runs.append(cur)
            for run in runs:S.grid(material,run,ref=s*X)
        stroke('white',-flat,flat,lambda y:(.268,.424+.195*sin(y*.91)-.103*cos(y*1.4)),.004)
        stroke('white',-flat,flat,lambda y:(.605-.181*cos((y+.75)*.89),.682-.136*cos((y+.78)*.89)),.006)
        stroke('blue',-flat,flat,lambda y:(.515-.179*cos((y+.75)*.89),.542-.157*cos((y+.78)*.89)),.0075)
        stroke('white',-flat,flat,lambda y:(.381-.132*cos((y+.85)*1.06),.421-.131*cos((y+.86)*1.06)),.008)
        for l,r in (((wb+.442,.114),(1.151,wf-.442)) if s==1 else ((wb+.442,wf-.442),)):
            S.tube('steel',[side(s,y,.693,.019)for y in (l,r)],.018,7)
        for y in (-2.438,2.42):
            S.ellipsoid('amber',side(s,y,.486,.012),[.018,.048,.026],10,5)
        # simplified campus service markings on both sides (custom line set)
        if s==-1:
            text(S,'white','争先号',side(s,.685,.981,.012),s*Y,Z,.167,.782,.082)
            text(S,'white','NUIST',side(s,.693,.834,.012),s*Y,Z,.051,.67,.091)
        else:
            text(S,'white','争先号',side(s,1.768,1.028,.012),s*Y,Z,.15,.712,.096)
        text(S,'white','校园公交',side(s,-.607,.976,.012),s*Y,Z,.113,.739,.099)
        text(S,'white','CAMPUS BUS',side(s,-.604,.858,.012),s*Y,Z,.045,.703,.086)
        if s==-1:
            text(S,'white','02',side(s,-2.316,.936,.013),s*Y,Z,.137,.192)
        # window band, rub strips and A pillar
        for z,mat,r in ((1.208,'white',.016),(1.23,'seam',.015),(2.388,'trim',.013)):
            S.tube(mat,[side(s,y,z,.014)for y in (-2.475,2.454)],r,6)
        for y0,y1 in zip((-2.53,-1.685,-.753,.17,1.101,1.923),(-1.685,-.753,.17,1.101,1.923,2.43)):
            if s==1 and abs(y0-.17)<.01:continue
            vals=[1.254,1.284,1.34,1.57,1.85,2.08,2.254,2.31,2.343]
            rows=[]
            for z in vals:
                inset=.021+max(0,.053-min(z-1.254,2.343-z))*.72
                rows.append([side(s,y0+inset,z,.009),side(s,y1-inset,z,.009)])
            S.grid('glass',rows,ref=X*s)
            S.tube('trim',[side(s,y0,z,.017)for z in vals],.012,5)
            S.tube('gun',[side(s,y,z:=2.023,.018)for y in (y0+.021,y1-.021)],.015,5)
            S.tube('seam',[side(s,(y0+y1)/2,z,.019)for z in (2.024,2.34)],.013,5)
        # roof edge cowl and rear corner service vent
        S.tube('white',[side(s,y,2.384,.009)for y in (-2.447,2.447)],.019,5)
        for y in (-1.92,.01,1.883):
            S.ellipsoid('amber',side(s,y,2.412,.017),[.016,.048,.016],10,5)
        if s==1:
            # double glazed folding door and lit stepwell
            door_y=.636
            S.grid('seam',[[side(s,y,z,.022) for y in (.137,1.133)]for z in (.255,.477,.97,1.284,1.652,2.061,2.359)],ref=X*s)
            for y0 in (.174,.651):
                for z0,z1,mat in ((.411,.969,'glasslight'),(1.045,2.311,'glass')):
                    yy=[y0,y0+.422]
                    S.grid(mat,[[side(s,y,z,.028) for y in yy]for z in lin(z0,z1,5)],ref=X*s)
                S.tube('gun',[side(s,y0+.450,z,.034)for z in (.288,.944,1.4,2.3)],.008,5)
                S.tube('warm',[side(s,y,z:=1.003,.032)for y in (y0+.024,y0+.393)],.01,6)
                S.tube('silver',[side(s,y,z:=.338,.034)for y in (y0+.024,y0+.393)],.019,5)
            S.box('gun',[.971,door_y,.261],[.128,1.01,.06],.027,2,bevel=.007)
            S.box('warm',[1.037,door_y,.279],[.014,.921,.01])
        else:
            for y in (2.412,1.222):
                S.tube('blue',[side(s,y,z,.009)for z in (.382,.476,.84,1.2)],.006,5)
            S.box('trim',[-.984,1.308,1.089],[.02,.152,.039],.006,1)
    S.box('trim',[0,0,.255],[1.415,5.514,.095],.154,k=3)
    S.box('black',[0,0,.525],[1.392,5.415,.491],.15,k=3)
    for y in (wf,wb):
        S.cylinder('gun',[-.789,y,wr],[.789,y,wr],.062,10)
        S.box('trim',[0,y,.216],[1.434,.379,.081],.075,2,.027)
    for side_sign in (-1,1):
        S.box('gun',[side_sign*.607,0,.199],[.088,4.37,.045],.024,2,.01)
def grille():
    for s in (-1,1):
        # dip underneath windshield
        f=[]
        for x in lin(0,.931,23):
            z=.982+.045*(x/.86)**2+.09*(x/.946)**13
            f.append([face(s*x,1,h,.006) for h in lin(z,1.206,4)])
        S.grid('seam',f,ref=Y)
        frontpos=[1.226,1.269,1.33,1.576,1.859,2.112,2.288,2.329,2.365]
        xv=[0,.174,.442,.649,.717,.768,.825,.854,.878,.898,.911,.925]
        S.grid('glass',[[face(s*x*(1-.034*smooth((z-1.20)/1.2)),1,z,.009) for x in xv]for z in frontpos],ref=Y)
        # windshield wipers at the lower cowl
        pp=[face(s*x,1,1.211+.023*x,.048)for x in lin(.055,.753,9)]
        S.tube('trim',pp,.016,6)
        S.tube('gun',[face(s*.745,1,1.153,.036),face(s*.478,1,1.206,.052)],.012,5)
        # triangular upper headlight housing and square lower fog lamp
        for zc,housing in ((.743,True),(.406,False)):
            cols=[(.587,-.032,.023),(.615,-.093,.073),(.688,-.129,.11),(.791,-.124,.16),(.849,-.083,.165),(.879,.039,.139)] if housing else [(.621,-.059,.036),(.646,-.088,.064),(.766,-.099,.098),(.824,-.087,.092),(.858,-.049,.062)]
            S.grid('seam',[[face(s*x,1,zc+z,.015)for z in lin(lo,hi,3)]for x,lo,hi in cols],ref=Y)
            lens=face(s*(.754 if housing else .732),1,zc,.032)
            r=.09 if housing else .068
            S.cylinder('gun',lens-.02*Y,lens+.021*Y,r,18)
            S.cylinder('silver',lens+.021*Y,lens+.035*Y,r*.83,18)
            S.cylinder('glasslight',lens+.035*Y,lens+.041*Y,r*.651,18)
            S.lathe('headlight',lens,Y,[(.049,r*.744),(.049,r*.592),(.046,r*.57)],18,False)
            S.ellipsoid('headlight',lens+.038*Y,[r*.43,r*.14,r*.43],14,6)
        S.tube('trim',[face(s*.728,1,1.201,.072),[s*1.202,2.814,1.24],[s*1.21,2.8,1.477]],.026,7)
        S.box('trim',[s*1.24,2.79,1.507],[.161,.103,.351],.042,k=3,bevel=.031)
        S.box('steel',[s*1.24,2.737,1.51],[.124,.013,.294],.005,1)
        S.ellipsoid('amber',[s*1.242,2.84,1.404],[.047,.01,.014],8,4)
    S.box('seam',[0,2.873,.697],[.246,.052,.109],.021,3,bevel=.02)
    S.box('gun',[0,2.902,.707],[.18,.014,.023])
    text(S,'blue','南京信息工程大学',face(0,1,.886,.011),-X,Z,.061,.703,.118)
    # emissive route number and destination, plus removable welcome placard
    def board(mat,x1,x2,z1,z2,t):
        S.grid(mat,[[face(x,1,z,t)for x in lin(x1,x2,13)]for z in lin(z1,z2,4)],ref=Y)
    board('black',-.582,.58,2.114,2.329,.022)
    text(S,'cyan','争先号',face(0,1,2.22,.033),-X,Z+ar([0,-.1,0]),.126,.59,.085)
    p=face(.714,1,2.197,.061)
    S.cylinder('white',p-Y*.011,p,.103,20)
    S.cylinder('green',p,p+Y*.005,.087,20)
    text(S,'white','2',p+.008*Y,-X,Z,.119,.075,.113)
    board('blue',-.71,-.149,1.318,1.61,.026)
    text(S,'white','新生专车',face(-.427,1,1.445,.076),-X,Z-Y*.086,.087,.445,.113)
    text(S,'white','NUIST',face(-.427,1,1.556,.076),-X,Z-Y*.086,.027,.149,.116)
    S.tube('silver',[face(x,1,.307,.023)for x in lin(-.561,.558,19)],.011,5)
    for e in (1,-1):
        p=face(.0,e,.423,.021)
        S.box('seam',p,[.499,.026,.171],.009,k=2,bevel=.004)
        S.box('plate',p+Y*e*.017,[.477,.01,.152])
        text(S,'green','校园公交·02',p+Y*e*.027,-e*X,Z,.073,.416,.119)
def tail():
    S.grid('glass',[[face(x,-1,z,.007) for x in lin(-.804,.804,19)]for z in lin(1.258,2.335,10)],ref=-Y)
    for s in (-1,1):
        S.tube('brake',[face(s*x,-1,2.323,.033)for x in lin(.0,.354,7)],.018,7)
        S.tube('trim',[face(s*.675,-1,h,.017)for h in lin(.326,1.128,8)],.0065,5)
        for z,mat in ((.963,'brake'),(.806,'amber'),(.654,'silver'),(.477,'brake')):
            p=face(s*.769,-1,z,.024)
            S.cylinder('trim',p+Y*.026,p-Y*.004,.086,16)
            S.cylinder(mat,p-Y*.004,p-Y*.012,.065,16)
        S.tube('brake',[face(s*x,-1,.315,.023)for x in lin(.413,.684,6)],.011,6)
        S.tube('white',[face(s*x,-1,.621,.022)for x in lin(0,.665,9)],.023,5)
    for i in range(4):
        p=face(0,-1,.687+.035*i,.02)
        S.box('contour',p,[.874,.016,.018])
    text(S,'white','南京信息工程大学',face(0,-1,1.056,.028),X,Z,.088,1.016,.095)
    text(S,'white','CAMPUS BUS',face(0,-1,.914,.026),X,Z,.047,.697,.096)
    S.tube('trim',[face(x,-1,z,.054)for x,z in ((-.582,1.284),(-.222,1.314),(.464,1.337))],.014,6)
    p=face(0,-1,2.126,.036)
    text(S,'cyan','争先号·02',p,X,Z+Y*.044,.118,.982,.102)
def top():
    S.box('white',[0,0,2.423],[1.913,5.323,.182],r=.17,k=4,bevel=.083)
    for e in (-1,1):
        # Front and rear sky-blue rounded visor
        pm=[]
        for z,fac in [(2.35,1.),(2.418,.992),(2.483,.947),(2.517,.908)]:
            ring=[]
            for t in lin(-1,1,39):
                x=t*(a-shrink(z))*fac
                ring.append(face(x,e,z+.025*(1.-t*t),.016-.055*smooth((z-2.429)/.10)))
            pm.append(ring)
        S.grid('coat',pm,ref=e*Y)
        S.grid('coat',[pm[-1],[p-e*Y*.285-Z*.064 for p in pm[-1]]],ref=Z)
        for k in (0,-1):
            S.grid('white',[[p[k],p[k]-e*Y*.289-.034*Z] for p in pm],ref=(-1 if k==0 else 1)*X)
    for v in (1.777,-.801):
        S.box('white',[0,v,2.561],[.98,1.12,.254],.172,3,.106)
        S.cylinder('gun',[0,v,2.681],[0,v,2.713],.365,26)
        S.cylinder('trim',[0,v,2.713],[0,v,2.724],.327,26)
        for j in range(8):
            k=TAU*j/8;u=ar([cos(k),sin(k),0])
            S.cylinder('gun',ar([0,v,2.726])+.096*u,ar([0,v,2.726])+.314*u,.012,5)
        S.cylinder('white',[0,v,2.725],[0,v,2.742],.124,16)
    for y in (-2.037,.564):
        S.box('gun',[0,y,2.514],[.644,.463,.033],.044,k=2)
        S.box('white',[0,y,2.533],[.601,.423,.033],.044,k=2)
    for s in (-1,1):
        S.tube('silver',[[s*.79,y,2.512] for y in (-2.395,2.392)],.014,6)
if __name__=='__main__':
    sides()
    for e in (1,-1):
        shield(zf,za,e,'white' if e==1 else 'coat')
        shield(za,2.385,e,'seam')
    flanks(za,2.39,'seam')
    grille();tail();top()
    car_wheels(S,front=wf,rear=wb,track=.843,r=wr,width=.213,kind='bus')
    S.out()
