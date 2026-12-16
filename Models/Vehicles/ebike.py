"""Ningliu 219 step-through commuter e-bike, original model, no external textures."""
from kit import *
from fontlines import text
M=PALETTE.copy()
M.update(coat=('#158CCC','coat'),sky='#72CCEE',shell='#e6f1f7',orange='#ff861c',outline='#114a6d')
V=Vehicle('bike',M)
F=.579;R=-.579;rad=.245
def addwheel(k):
    p=ar([0,k,rad]);front=k==F
    V.select('wheelF' if front else 'wheelR',p)
    n=40
    V.lathe('tire',p,X,[(-.029,.192),(-.034,.198),(-.038,.215),(-.033,.231),(-.02,.243),(-.012,.245),(.012,.245),(.02,.243),(.033,.231),(.038,.215),(.034,.198),(.029,.192),(.023,.191),(-.023,.191)],n,True)
    V.lathe('steel',p,X,[(-.029,.179),(-.029,.191),(-.026,.198),(.026,.198),(.029,.191),(.029,.179),(.026,.173),(-.026,.173)],n,True)
    # brake drum, pedal spindle and hub motor
    V.cylinder('gun',p-.063*X,p+.063*X,.057 if front else .093,24)
    V.cylinder('trim',p-.072*X,p+.072*X,.035 if front else .082,20)
    for s in (-1,1):
        V.lathe('rubber',p,s*X,[(.037,.206),(.038,.209),(.0375,.215)],n)
        V.lathe('silver',p,s*X,[(.028,.179),(.031,.185),(.028,.188)],n)
        V.cylinder('silver',p+s*X*.068,p+s*X*.079,.018,14)
        V.cylinder('gun',p+s*X*.078,p+s*X*.088,.011,6)
        if not front:
            V.lathe('steel',p,s*X,[(.072,.059),(.075,.063),(.072,.071)],20)
    if front:
        for j in range(16):
            angle=j*TAU/16
            side=1 if j%2 else -1
            for t in (1,-1):
                v=angle+.29*t
                a=p+ar([.035*side,.050*cos(angle),.050*sin(angle)])
                b=p+ar([.011*side,.177*cos(v),.177*sin(v)])
                V.cylinder('silver',a,b,.0026,5,cap=False)
        V.cylinder('silver',p-X*.05,p-X*.044,.077,24)
        for j in range(7):
            q=p+Y*.061*cos(j*TAU/7)+Z*.061*sin(j*TAU/7)
            V.cylinder('gun',q-X*.051,q-X*.044,.008,8)
    else:
        for j in range(12):
            angle=j*TAU/12
            u=Y*cos(angle)+Z*sin(angle);v=Z*cos(angle)-Y*sin(angle)
            rim=[p+.086*u+.011*v-.018*X,p+.18*u+.022*v-.018*X,p+.18*u-.003*v-.018*X,p+.086*u-.018*v-.018*X]
            V.prism('steel',rim,.036*X)
    # circular side reflectors
    for j in (0,pi):
        a=p+Y*.14*cos(j)+Z*.14*sin(j)
        V.box('amber',a,[.036,.021,.06],.009,2,bevel=.004)
    V.select('body')
def guards(k):
    p=ar([0,k,rad]);front=k==F
    a0,a1=(.695,3.307) if front else (.067,3.265)
    rows=[]
    for t in lin(a0,a1,32):
        q=Y*cos(t)+Z*sin(t)
        rows.append([p+X*x+q*r for x,r in [(-.048,.245),(-.048,.258),(-.034,.268),(0,.272),(.034,.268),(.048,.258),(.048,.245)]])
    V.grid('coat' if front else 'shell',rows,flip=True)
    V.grid('trim',[[a[0],a[-1]]for a in rows],ref=-Z)
    for s in (-1,1):
        V.tube('trim',[a[0 if s==-1 else -1]for a in rows],.005,5)
        if front:
            j=p+s*.075*X
            b=ar([.075*s,.440,.675])
            V.cylinder('gun',j,b,.018,12)
            V.cylinder('silver',j,j+(b-j)*.69,.025,12)
            V.cylinder('black',j+(b-j)*.609,j+(b-j)*.666,.03,12)
            V.cylinder('trim',j+(b-j)*.877,j+(b-j),.024,12)
            V.tube('gun',[j,j+ar([0,-.04,.078]),rows[-1][3]+s*X*.05],.007,6)
        else:
            V.tube('gun',[p+s*.08*X,ar([s*.075,-.673,.367]),ar([s*.065,-.765,.379]),ar([s*.042,-.799,.387])],.011,6)
    if not front:
        V.box('trim',[0,-.829,.253],[.112,.027,.149],.012,2,bevel=.007,basis=rot(X,.144))
        V.box('trim',[0,-.845,.253],[.098,.018,.133],.006,k=1,bevel=.003,basis=rot(X,.144))
        V.box('red',[0,-.854,.296],[.089,.012,.046],.005,1,bevel=.003)
        V.box('white',[0,-.854,.215],[.123,.013,.073],.005,1,basis=rot(X,.144))
        text(V,'outline','219',[0,-.864,.216],X,Z-Y*.143,.04,.087,.15)
def framebody():
    # Step-through front spine, rack hoop, shock arms
    V.tube('coat',path([[0,.416,.742],[0,.357,.451],[0,.261,.253],[0,.185,.22],[0,-.195,.218],[0,-.266,.272],[0,-.3,.512]],22),.048,10)
    V.cylinder('coat',[0,.464,.609],[0,.384,.879],.045,14)
    V.cylinder('silver',[0,.435,.698],[0,.37,.935],.026,14)
    V.select('steering',[0,.44,.673])
    V.cylinder('trim',[-.095,.44,.673],[.095,.44,.673],.031,10)
    V.select('body')
    for s in [-1,1]:
        h=ar([s*.095,R,rad])
        t=ar([s*.095,-.179,.210])
        V.cylinder('gun',h,t,.028,10)
        V.cylinder('trim',h+s*X*.031,t+s*X*.031,.021,10)
        u=ar([s*.094,-.339,.631])
        v=h+.06*Y
        V.cylinder('steel',v,u,.016,10)
        V.cylinder('trim',v,.65*v+.35*u,.031,12)
        V.cylinder('gun',.66*u+.34*v,u,.029,12)
        vec=unit(u-v);a,b=frame(vec)
        V.tube('orange',[u*t+v*(1-t)+.026*(cos(j)*a+sin(j)*b) for j,t in zip(lin(0,TAU*7,72),lin(.196,.723,72))],.0065,5)
        V.tube('coat',[u,u+.135*Y-.023*Z,ar([s*.074,-.125,.221])],.024,10)
    # ride deck with moulded foot wells and ribbed traction strips
    V.box('coat',[0,.023,.234],[.31,.478,.076],.058,k=3,bevel=.021)
    V.box('trim',[0,.023,.273],[.285,.447,.032],.046,k=3,bevel=.01)
    for s in [-1,1]:
        for j in range(10):
            V.box('rubber',[s*.073,-.146+j*.035,.29],[.101,.010,.006],.004,k=1)
    # swing-out safety stand in the retracted position
    V.tube('trim',[[-.1,-.2,.207],[-.149,-.211,.152],[-.144,-.428,.155]],.011,7)
    V.cylinder('black',[-.144,-.39,.157],[-.144,-.457,.16],.018,9)
    # shell enclosing battery pack
    m=rot(X,.148)
    V.box('shell',[0,-.246,.445],[.222,.193,.383],.052,3,bevel=.037,basis=m)
    V.box('coat',[0,-.255,.476],[.228,.195,.208],.051,k=3,bevel=.021,basis=m)
    V.box('trim',[0,-.28,.62],[.212,.197,.058],.048,k=3,bevel=.014,basis=m)
    for s in [-1,1]:
        text(V,'white','219',[s*.116,-.257,.495],s*Y,Z,.051,.095,.123)
        for i in range(3):
            V.box('sky',[s*.115,-.245,.408+i*.012],[.006,.071-.011*i,.006])
    # saddle and loop handle
    V.cylinder('steel',[0,-.281,.601],[0,-.301,.777],.025,12)
    V.cylinder('trim',[0,-.281,.634],[0,-.299,.689],.044,13)
    S=[]
    for z,w,d,y in [(.727,.151,.221,-.268),(.754,.221,.261,-.289),(.773,.235,.298,-.277),(.798,.229,.292,-.278),(.816,.194,.241,-.287),(.819,.13,.191,-.3)]:
        S.append([[w*.5*cos(t)*(1-.391*sin(t)), y+.5*d*sin(t),z-.009*sin(t)] for t in np.arange(22)*TAU/22])
    V.profile('trim',S)
    V.tube('sky',S[2],.004,5,True)
    V.tube('gun',[[-.09,-.315,.664],[-.13,-.416,.689],[-.123,-.489,.696],[-.096,-.507,.69],[.096,-.507,.69],[.123,-.489,.696],[.13,-.416,.689],[.09,-.315,.664]],.014,8)
    # rear cowling, battery controller and rear lighting
    V.box('shell',[0,-.608,.565],[.207,.392,.102],.062,3,bevel=.03)
    V.box('coat',[0,-.609,.604],[.213,.403,.078],.066,3,bevel=.03)
    V.box('rubber',[0,-.604,.641],[.19,.346,.027],.049,k=2,bevel=.012)
    for j in range(6):
        V.box('trim',[0,-.716+j*.047,.66],[.146,.009,.013],.004,k=1)
    V.box('trim',[0,-.8,.579],[.138,.044,.071],.019,3,bevel=.009)
    V.box('brake',[0,-.819,.578],[.115,.032,.04],.014,3,.01)
    for s in (-1,1):
        V.cylinder('gun',[s*.069,-.637,.524],[s*.087,-.384,.682],.013,8)
        V.ellipsoid('amber',[s*.09,-.76,.552],[.019,.032,.019],10,5)
        V.cylinder('gun',[s*.062,-.523,.576],[s*.064,-.311,.643],.018,9)
def cockpit():
    # multi-gauge steering column, dashboard, grips and brakes
    V.cylinder('trim',[0,.395,.845],[0,.323,1.035],.034,12)
    V.ellipsoid('coat',[0,.337,.998],[.111,.089,.061],20,10)
    V.box('trim',[0,.309,1.043],[.136,.123,.043],.027,k=3,bevel=.016,basis=rot(X,.35))
    V.box('glass',[0,.299,1.068],[.101,.069,.007],.009,k=2,basis=rot(X,.35))
    for i in range(3):
        V.box('sky',[-.024+i*.019,.292,1.07],[.013,.018,.005],.002,k=1,basis=rot(X,.35))
    for s in (-1,1):
        V.tube('gun',path([[0,.339,1.013],[s*.158,.359,1.04],[s*.198,.329,1.076],[s*.238,.298,1.088],[s*.338,.271,1.097]],14),.015,10)
        u=ar([s*.21,.308,1.082]);v=ar([s*.348,.269,1.098])
        V.cylinder('trim',u,v,.023,14)
        for i in range(7):
            j=i*.118+.165
            V.cylinder('rubber',mix(u,v,j),mix(u,v,j+.024),.024,10)
        V.cylinder('steel',mix(u,v,.97),mix(u,v,1.02),.024,12)
        V.cylinder('trim',mix(u,v,-.22),mix(u,v,.049),.036,10)
        V.ellipsoid('orange',u+ar([-s*.02,-.009,.026]),[.012,.016,.009],10,5)
        V.tube('gun',path([u-Y*(-.014),u+s*X*.017+Y*.057,u+s*X*.067+Y*.056,v+Y*.058-Z*.016],8),.008,6)
        V.tube('trim',path([[s*.184,.33,1.062],[s*.179,.45,.971],[s*.114,.436,.846],[s*.05,.346,.766],[s*.057,.441,.544],[s*.051,.561,.282]],22),.006,6)
    # lock beacon and inactive ride meter
    V.ellipsoid('trim',[.127,.359,1.087],[.034,.034,.024],12,7)
    V.ellipsoid('silver',[.127,.359,1.102],[.031,.031,.016],12,6)
    # front basket gently tapered, perforated mesh
    v0=rect(.310,.211,.043,k=4);v1=rect(.383,.287,.059,k=4)
    def corners(r,z):return ar([[x,y+.589,z]for x,y in r])
    base=corners(v0,.701);top=corners(v1,.927)
    V.profile('trim',[base-.028*Z,base])
    for r in (0,.21,.43,.65,.84,1):
        vertices=mix(base,top,r)
        V.tube('trim',vertices,.009 if r in (0,1) else .0045,6,True)
    for s in (-1,1):
        for j in range(8):
            q=(j/7-.5)
            for u,v in [([q*.238,.589+s*.103,.701],[q*.288,.589+s*.141,.927]),([s*.155,.589+q*.132,.701],[s*.191,.589+q*.183,.927])]:
                V.cylinder('trim',u,v,.0055,5)
        V.tube('trim',[[s*.142,.519,.696],[s*.035,.448,.676],[s*.038,.445,.786],[s*.13,.462,.891]],.009,7)
    badge=[0,.741,.82]
    V.box('coat',badge,[.251,.021,.131],.01,k=2,bevel=.007,basis=rot(X,-.119))
    text(V,'white','NUIST',[0,.756,.839],-X,Z+.119*Y,.039,.207,.118)
    text(V,'white','219',[0,.749,.784],-X,Z+.119*Y,.029,.119,.131)
    for s in (-1,1):
        V.box('gun',[s*.083,.717,.82],[.012,.051,.042])
    # headlamp and turn signals
    p=ar([0,.663,.644])
    V.cylinder('trim',p-Y*.063,p+Y*.043,.061,20,.067)
    V.cylinder('silver',p+Y*.043,p+Y*.057,.06,20)
    V.cylinder('headlight',p+Y*.056,p+Y*.064,.051,20)
    V.ellipsoid('white',p+Y*.063,[.031,.014,.031],12,6)
    V.tube('gun',[[0,.448,.68],[0,.611,.681],[0,.642,.651]],.014,8)
    for s in (-1,1):
        V.ellipsoid('amber',[s*.128,.691,.676],[.025,.021,.017],10,5)
if __name__=='__main__':
    for k in (F,R):
        addwheel(k)
        if k==F:V.select('steering',[0,.44,.673])
        guards(k)
        V.select('body')
    framebody()
    V.select('steering',[0,.44,.673])
    cockpit()
    V.out()
