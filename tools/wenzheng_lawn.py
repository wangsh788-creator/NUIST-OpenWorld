"""The east end of the lawn south of Changwang.

Local u points towards the north side of the lawn, d towards the viewer.
The sign, low winter border and the bronze are independent, walk-around
surfaces. Positions and the obscured back of the robe are approximations.
"""
from math import sin, cos, atan, pi, tau, hypot, sqrt, dist
from itertools import pairwise
from random import Random

from shapely.geometry import Polygon, Point, LineString, box
from shapely.ops import unary_union
from shapely.affinity import scale

from geometry import tint
from central_detail import (Face, ART, MEDAL, SCROLL, xy, shape, block, part,
                            letters, clear_items, keep_open, transplant)
from east_arch import relief
from facade_design import tile, uv

X, Z, A = -2031.30, 229.30, pi/2+atan(.165)
PEDESTAL = -27.1
CLOUD, PALE, DEEP, NAVY = 0xfffdf0, 0xc6cfd4, 0x172b51, 0x284a77
BRONZE, EDGE, DEEPEN = 0x504c3d, 0x76694d, 0x28322f


def plan(u,d):
    return xy(Face(None,X,Z,A),u,d)


def badge(f,x,d,y,r):
    """A round, double-skinned medallion with an annular ceramic lip."""
    b=f.mesh(ART)
    u,v,l,_,_,t,_,_=uv(tile(MEDAL))
    def tex(a):
        return ((u+l)*.5+(l-u)*.494*cos(a),(v+t)*.5+(t-v)*.494*sin(a))
    def p(a,z=0.):
        return f.p(x+r*cos(a),d+z,y+r*sin(a))
    for i in range(64):
        a=i*tau/64
        n=(i+1)*tau/64
        b.tri(f.p(x,d,y),p(a),p(n),0xffffff,((u+l)*.5,(v+t)*.5,*tex(a),*tex(n)))
        f.mesh('solid').quad(p(a,-.18),p(n,-.18),p(n),p(a),PALE)
        f.mesh('solid').tri(f.p(x,d-.18,y),p(n,-.18),p(a,-.18),0xb5bccc)
        f.mesh('solid').rod(p(a,-.007),p(n,-.007),.012,CLOUD,sides=5,cap=False)


def skyline(f):
    """Blue-and-white silhouette on the right. Each layer has a real edge."""
    m=f.mesh('solid')
    def cut(q,z,col,thick=.028):
        g=q if hasattr(q,'exterior') or hasattr(q,'geoms') else Polygon(q)
        assert g.is_valid
        relief(m,g,lambda x,y,z:f.p(x,z,y),z-thick,z,col,tint(col,.79),True)

    def loop(x,y,r,n=40):
        return Point(x,y).buffer(r,quad_segs=n//4)

    def line(a,b,z,col,size=.016):
        cut(LineString([a,b]).buffer(size*.5,cap_style='square'),z,col,.008)

    def arch(a,b,h0,h1,bulge):
        return [(a+(b-a)*i/32,h0+(h1-h0)*i/32+bulge*sin(pi*i/32)) for i in range(33)]

    def volume(g,z,col=DEEP,edge=.037):
        if isinstance(g,list):g=Polygon(g)
        cut(g.buffer(edge,join_style='mitre'),0.,CLOUD,.159)
        cut(g,z,col)

    # Façade of the modern hall, the radar dome and two gabled wings.
    volume([(1.93,0),(1.93,.27),(2.31,.27),(2.31,.63),(2.79,1.08),
            (3.15,.81),(3.43,.83),(3.43,1.89),(3.33,1.9),(3.33,2.14),
            (3.87,2.14),(3.87,1.89),(3.74,1.89),(3.74,.68),
            (4.29,1.08),(4.62,1.54),(4.89,1.05),(5.39,.99),(5.81,.72),
            (5.91,.33),(5.98,.04),(5.98,0)],.034)
    cut(box(3.47,.67,3.70,1.86),.059,PALE)
    cut(box(3.30,1.77,3.88,2.13),.068,NAVY)
    for i in range(11):
        cut(box(3.35+.047*i,1.86,3.37+.047*i,2.09),.089,PALE)
    cut(box(3.275,1.81,3.907,1.858),.105,DEEP)
    cut(box(3.24,2.087,3.96,2.165),.112,CLOUD)
    cut(loop(3.60,2.33,.34),.04,PALE,.184)
    cut(loop(3.60,2.345,.318),.062,CLOUD)
    for k in range(5):
        a=1.78+.071*k
        cut(box(a,0,a+.080,.045*(k+1)),.06,PALE)
        cut(box(a,.045*(k+1),a+.096,.045*(k+1)+.020),.074,CLOUD)
    for j in range(6):
        p=4.90+.137*j
        t=.823-.062*j
        cut(box(p,.015,p+.114,t),.057,NAVY)
        line((p,.029),(p,t+.065),.069,CLOUD,.021)
        line((p,.26),(p+.125,.26),.068,PALE,.017)
    cut([(4.55,.785),(5.34,.943),(5.61,.827),(5.91,.51),(5.63,.928),(5.38,1.06),(4.44,.87)],.084,CLOUD)
    cut([(4.03,.03),(4.03,1.02),(4.47,1.61),(4.82,1.11),(4.92,.03)],.119,CLOUD)
    cut([(4.12,.03),(4.12,1.01),(4.47,1.51),(4.73,1.08),(4.81,.03)],.145,NAVY)
    cut([(4.47,.02),(4.47,1.51),(4.73,1.08),(4.81,.03)],.155,DEEP)
    for x in (4.306,4.603):
        cut(loop(x,1.007,.064,20),.174,CLOUD)
        cut(loop(x,1.007,.038,20),.194,DEEP)
    for x in (4.153,4.723):
        line((4.47,1.017),(x,.838),.183,PALE,.018)
    line((4.47,.03),(4.47,1.4),.19,CLOUD,.032)
    for j in range(3):
        line((4.21+j*.057,.07),(4.21+j*.057,.61),.177,PALE,.025)
    arc=arch(2.042,4.087,1.01,.40,.122)
    cut(arc+[(4.087,.0),(2.042,0.)],.121,NAVY)
    cut(arc+[(x,y-.12) for x,y in reversed(arc)],.153,CLOUD)
    cut([(x,y-.065) for x,y in arc]+[(x,y-.105) for x,y in reversed(arc)],.175,DEEP)
    for k in range(1,14):
        x=2.042+k*.146
        tall=1.01-.61*k/14+.122*sin(pi*k/14)-.12
        line((x,.019),(x,tall),.158,PALE,.019 if k!=3 else .064)
    for k in range(1,6):
        a=arch(2.06,4.045,.143*k,.048*k,.08*k/5)
        cut(a+[(x,y-.012) for x,y in reversed(a)],.162,PALE,.007)
    for k in range(6):
        line((2.074,.50+.042*k),(2.32,.484+.042*k),.175,DEEP,.02)
    cut(box(2.007,.003,5.983,.052),.194,CLOUD)
    for x,t in [(3.81,.437),(3.957,.291),(4.84,.27)]:
        cut(scale(loop(x,t,.107),xfact=.79,yfact=1.54),.215,0x567091)
        line((x,.039),(x,t),.222,NAVY,.022)


def sign(f,data):
    f.box(0.,0.,.019,12.28,.56,.203,0xefede3)
    f.box(0.,.011,.219,12.27,.59,.042,CLOUD)
    f.panel(0.,.285,.078,12.28,.018,0xc0b9a4)
    for k in range(8):f.panel(k*1.53-5.36,.284,.026,.009,.193,0x9a9d96)
    badge(f,-5.54,.158,.761,.494)
    letters(f,'从南信大走向世界',-1.668,-.073,.649,.712,.766,.835,
            CLOUD,0xcdc9bc,.214,weight=.009)
    # The cut-out is built standing directly on the coping.
    class CutFrame(Face):
        def p(self,u,d,h):return f.p(u,d,h+.265)
    skyline(CutFrame(f.pack,f.x,f.z,f.angle))
    block(data,shape(f,-6.14,1.75,-.294,.294),1.21)
    for a,b,h in [(1.75,3.29,1.31),(3.29,3.91,2.95),(3.91,5.01,1.86),(5.01,6.14,1.3)]:
        block(data,shape(f,a,b,-.294,.294),h)



def flowers(f,data):
    rng=Random(153452)
    def petal(batch,x,y,z,rise,r,angle,col):
        s,c=sin(angle),cos(angle)
        mid=(x+.64*r*s,y+rise*.76,z+.64*r*c)
        dx,dz=r*c*.317,-r*s*.317
        batch.quad((x,y,z),(mid[0]-dx,mid[1],mid[2]-dz),
                   (x+s*r,y+rise,z+c*r),(mid[0]+dx,mid[1]+.006,mid[2]+dz),
                   col,shade=(tint(col,.61),col,tint(col,1.14),col))

    # Closely spaced individual nursery pots form the yellow rim of the bed.
    for name,gold in (('winterBorderA',0xe7a40d),('winterBorderB',0xffc51a),('winterBorderC',0xe7810b)):
        bowl=f.pack.prefab(name)
        bowl.rod((0,0,0),(0,.144,0),.068,0x773717,.096,9,False)
        bowl.rod((0,.132,0),(0,.160,0),.103,0x9e5429,.103,9)
        bowl.rod((0,.157,0),(0,.164,0),.093,0x472f24,.094,9)
        for j in range(13):
            a=tau*j/13
            petal(bowl,0,.152,0,rng.uniform(.017,.104),rng.uniform(.085,.139),a,
                  rng.choice((0x677729,0x3f6127,0x355422,0x758337)))
        for j in range(3):
            x,z=.054*cos(tau*j/3),.054*sin(tau*j/3)
            y=rng.uniform(.225,.274)
            bowl.rod((0,.154,0),(x,y,z),.006,0x596726,.003,4,False)
            for i in range(7):petal(bowl,x,y,z,rng.uniform(.012,.027),.048,tau*i/7,gold)
            bowl.rod((x,y-.012,z),(x,y+.031,z),.028,tint(gold,.85),.021,6)
    for k in range(3):
        plant=f.pack.prefab('winterCentre'+str(k))
        for j in range(6):
            a=tau*j/6
            x,z=.047*sin(a),.047*cos(a)
            h=rng.uniform(.139,.292)
            plant.rod((0,-.009,0),(x,h,z),.008,0x664633,.004,4,False)
            for n in range(2):
                a+=pi*.69
                petal(plant,x*.67,h*(.51+.19*n),z*.67,.019,.067,a,
                      rng.choice((0x773c39,0x612c2a,0x7c5030,0x734130,0x4d5323)))
            plant.rod((x,h-.015,z),(x,h+.018,z),.018,(0x90382f,0x7a422b,0x814125)[k],.011,4)
    # Rounded rectangle in plan. The long edge sits behind the bronze in the
    # reverse view. Physical border follows the curved ends instead of an AABB.
    l,r,a,b=-5.92,5.92,.457,4.008
    g=shape(f,l+1.53,r-1.53,a+1.53,b-1.53).buffer(1.53,quad_segs=10)
    rim=g.exterior
    m=f.mesh('cement')
    m.walls(g,.024,.127,0x744d37,step=1.12,rows=.5)
    m.floor(g,.13,0x725040,.86)
    block(data,g.buffer(.068,quad_segs=2).simplify(.047),.278)
    count=round(rim.length/.216)
    for j in range(count):
        p=rim.interpolate(j/count,normalized=True)
        size=rng.uniform(.938,1.052)
        f.pack.place('winterBorder'+rng.choice('AABBC'),p.x,.026,p.y,rng.uniform(0,tau),size)
    # Leave gaps between the rows and slight differences in height, as in
    # the December photographs. Avoid a solid hedge in front of the letters.
    interior=g.buffer(-.204)
    for i in range(49):
        for j in range(14):
            u=-5.53+.23*i+rng.uniform(-.044,.044)
            d=.746+.229*j+rng.uniform(-.049,.049)
            p=xy(f,u,d)
            if interior.covers(Point(p)) and rng.random()>.042:
                f.pack.place('winterCentre'+str(rng.randrange(3)),p[0],.126,p[1],rng.random()*tau,
                             rng.uniform(.89,1.22),rng.uniform(.72,1.04),rng.uniform(.91,1.23))
    for j in range(139):
        u,d=rng.uniform(-7.93,7.03),rng.uniform(-35.97,12.34)
        if (abs(u)<6.07 and -.32<d<4.13) or (abs(u)<3.23 and abs(d-PEDESTAL)<3.32):continue
        leaf=f.mesh('solid')
        x,z=xy(f,u,d)
        petal(leaf,x,.047,z,.019,rng.uniform(.071,.177),tau*rng.random(),
              rng.choice((0x925d28,0xbb8937,0x83632d,0x875234)))



def bronze(f,base):
    """Horizontal sections include a twisting hem, windward sleeve and cap.

    Relief ridges, nose, collar, ribs of the sash and beard cast their own
    shadows. One bronze, no photo planes or camera-facing pieces.
    """
    batch=f.mesh('solid')
    def at(x,z,h):
        return f.p(x-.082,z,base+h)

    def cast(sections,col=BRONZE,ripples=0,depth=0.,twist=0.,sides=32):
        rings=[]
        for h,x,z,rx,rz in sections:
            ring=[]
            for j in range(sides):
                a=j*tau/sides
                w=a*ripples+h*twist
                k=1+depth*(sin(w)+.49*sin(1.5*w+.3)+.17*cos(w*3.5))
                ring.append(at(x+rx*k*sin(a),z+rz*k*cos(a),h))
            rings.append(ring)
        for i,(lower,upper) in enumerate(pairwise(rings)):
            for j in range(sides):
                g=(j+1)%sides
                hue=1+.033*sin(7*j+i*.7)+.041*cos(11*j-i*.88)
                if ripples:hue+=.043*sin(ripples*tau*j/sides)
                batch.quad(lower[j],lower[g],upper[g],upper[j],tint(col,hue))
        for ring,cap,top in [(rings[-1],sections[-1],1),(rings[0],sections[0],0)]:
            pt=at(cap[1],cap[2],cap[0])
            for j in range(sides):
                other=(j+1)%sides
                batch.tri(pt,ring[j if top else other],ring[other if top else j],col)

    def cord(points,r,col=EDGE):
        radii=[r]*len(points) if isinstance(r,(float,int)) else r
        for i,(p,q) in enumerate(pairwise(points)):
            batch.rod(at(*p),at(*q),radii[i],col,radii[i+1],7,False)

    # Low cast base, two shoes and the inner and outer garments.
    cast([(.0,.06,0,.715,.504),(.062,.06,0,.75,.523),(.094,.054,0,.73,.50)],DEEPEN)
    for s in (-1,1):
        x=s*.295
        cast([(.079,x,.07,.176,.308),(.105,x,.148,.198,.358),
              (.186,x,.181,.172,.333),(.279,x,.036,.139,.222)],0x343933,sides=20)
    cast([(.162,.057,0,.633,.351),(.225,.041,.005,.622,.353),
          (.51,.008,.009,.553,.331),(.916,-.022,.012,.473,.303),
          (1.332,-.035,0,.437,.293),(1.83,-.045,0,.399,.282),
          (2.127,-.033,.014,.418,.269),(2.33,-.014,.018,.405,.263)],
         0x404339,16,.085,1.037,64)
    cast([(.243,.032,-.087,.658,.375),(.298,.011,-.077,.632,.389),
          (.58,-.01,-.069,.578,.374),(1.14,-.05,-.03,.493,.381),
          (1.625,-.071,-.01,.44,.344),(2.009,-.034,.015,.45,.347),
          (2.238,-.028,.017,.43,.302),(2.425,-.02,.016,.445,.286)],
         BRONZE,12,.068,-1.533,72)
    cast([(2.15,-.018,.013,.429,.295),(2.26,-.005,.027,.45,.314),
          (2.44,-.023,.031,.508,.342),(2.66,-.014,.024,.504,.314),
          (2.824,-.006,0,.477,.28),(2.878,-.009,0,.402,.235),
          (2.992,-.004,-.01,.153,.160),(3.104,.003,.022,.124,.133)],
         BRONZE,8,.031,1.11,48)
    # The left sleeve hangs lower. The opposite corner of the robe lifts
    # away from the plinth and narrows to a rounded, folded tip.
    cast([(.167,-.503,-.038,.066,.109),(.248,-.527,-.01,.157,.208),
          (.466,-.573,.018,.22,.301),(.914,-.571,.026,.208,.338),
          (1.329,-.506,.042,.241,.315),(1.827,-.461,.063,.255,.342),
          (2.027,-.414,.046,.27,.308),(2.293,-.413,.014,.192,.27),
          (2.674,-.385,.001,.142,.23),(2.817,-.374,.005,.106,.151)],
         0x4c4b3e,8,.085,.935,40)
    cast([(.302,1.226,-.211,.076,.066),(.332,1.159,-.184,.154,.119),
          (.384,1.089,-.168,.208,.157),(.434,.925,-.148,.314,.202),
          (.513,.783,-.101,.396,.227),(.681,.683,-.058,.414,.259),
          (1.129,.593,-.027,.377,.276),(1.62,.486,.01,.318,.302),
          (2.128,.409,.044,.263,.314),(2.336,.411,.024,.197,.271),
          (2.601,.392,.009,.154,.246),(2.806,.358,-.022,.132,.16)],
         0x4b493a,8,.074,1.183,48)
    cord([(.382,.244,2.309),(.556,.296,1.904),(.625,.269,1.453),
          (.73,.217,1.063),(.894,.174,.728),(1.014,.076,.503),
          (1.25,-.144,.379)],[.018,.041,.043,.039,.038,.03,.019],0x635b45)
    # Overlapping cuffs and loose sleeves across the front. Distinct folds
    # continue downwards from either side of the tucked hands.
    cast([(1.636,-.088,.323,.062,.09),(1.769,-.11,.31,.223,.132),
          (1.845,-.068,.33,.345,.164),(1.923,-.082,.322,.428,.188),
          (2.043,-.041,.318,.453,.193),(2.158,.004,.332,.42,.147),
          (2.219,.116,.308,.213,.122),(2.254,.214,.281,.108,.081)],
         0x525040,8,.044,-1.7,48)
    for j,off in enumerate((-.106,-.037,.026)):
        cord([(-.344+off,.385,1.821),(-.095+off,.514,1.928),
              (.042+off,.531,2.093),(.127+off,.442,2.196)],
             [.012,.027,.025,.009],0x796949 if j!=1 else 0x353c31)
    cast([(2.234,-.014,.023,.458,.337),(2.254,-.014,.021,.471,.351),
          (2.34,-.014,.015,.464,.34),(2.361,-.014,.015,.446,.324)],0x706043)
    for i in range(13):
        a=tau*i/13
        cord([(-.014+.466*sin(a),.025+.351*cos(a),2.263),
              (-.014+.466*sin(a),.025+.351*cos(a),2.332)],.024,0x3a4135)
    # Broad cross collar with two layers of piping.
    for s in (-1,1):
        q=[(.144*s,.066,2.968),(.2*s,.204,2.869),(.135*s,.29,2.741),
           (.021*s,.363,2.603),(-.212*s,.327,2.43)]
        cord(q,[.031,.039,.047,.037,.009],0x675f49)
        cord([(x+.036*s,z+.006,h+.004) for x,z,h in q],.012,0x373d34)
    for j,u in enumerate((-.479,-.366,-.258,-.113,.058,.172,.266,.387)):
        arc=[]
        for k in range(11):
            t=k/10
            h=.287+1.531*t
            w=.64-.17*t
            x=u*(1.134-.356*t)+.042*sin(3.9*t+j*.74)-.035
            z=.36*sqrt(max(.011,1-(x/w)**2))-.039+.036*t
            arc.append((x,z,h))
        cord(arc,[.01,.023,.027,.034,.026,.03,.027,.024,.019,.012,.008],
             0x5c5844 if j%2 else 0x484739)
    head=[(2.956,.014,.153,.067,.107),(3.012,.012,.11,.108,.145),
          (3.092,.002,.08,.133,.163),(3.187,-.003,.061,.145,.171),
          (3.236,-.01,.032,.157,.177),(3.319,-.004,.019,.158,.183),
          (3.388,.008,.013,.154,.159),(3.451,.012,0,.111,.092)]
    cast(head,0x695f46,sides=32)
    for s in (-1,1):
        cast([(3.089,s*.141,.03,.013,.023),(3.153,s*.148,.035,.035,.049),
              (3.212,s*.142,.04,.028,.035),(3.238,s*.136,.05,.018,.027)],BRONZE,sides=12)
        cord([(.02*s,.226,3.221),(.057*s,.223,3.235),(.109*s,.179,3.223),
              (.137*s,.145,3.208)],[.013,.022,.018,.006],DEEPEN)
        cord([(.025*s,.237,3.187),(.058*s,.226,3.183),(.102*s,.204,3.192)],.011,0x26342e)
        cord([(.003,.272,3.084),(.05*s,.253,3.074),(.094*s,.217,3.054),
              (.12*s,.175,2.999)],[.015,.02,.016,.008],0x363e36)
    cast([(3.108,-.008,.239,.035,.037),(3.135,-.006,.252,.032,.048),
          (3.184,-.006,.226,.021,.033),(3.254,-.004,.195,.014,.023)],
         0x74664a,sides=15)
    cast([(2.589,.028,.395,.016,.015),(2.676,.014,.364,.047,.033),
          (2.81,-.004,.309,.077,.057),(2.915,.014,.241,.096,.084),
          (3.021,.012,.195,.114,.067),(3.094,.007,.156,.118,.043)],
         0x3e4033,10,.103,1.55,32)
    # Soft folded cap with a central peak, kept close to the head silhouette.
    cast([(3.291,0,.011,.161,.181),(3.327,0,.012,.169,.194),
          (3.394,.002,.003,.152,.189),(3.476,-.005,-.021,.167,.187),
          (3.516,-.005,-.04,.152,.143),(3.618,-.008,-.06,.021,.023)],0x333a31)
    cast([(3.312,0,.012,.169,.19),(3.349,0,.013,.174,.196),
          (3.363,0,.013,.17,.192)],0x64593f)



def statue(f,data):
    g=f.at(0.,PEDESTAL)
    plinth=shape(g,-1.197,1.197,-.934,.934)
    plaza=shape(g,-3.04,3.04,-2.96,3.04)
    b=g.mesh('slabs')
    b.floor(plaza,.049,0xefece1,4.4)
    b.floor(plaza.difference(plaza.buffer(-.126)),.054,0x8b9186,3.6)
    b.floor(shape(g,-1.31,1.31,-1.06,1.06),.065,0x6f7772,2.4)
    g.box(0,0,.049,2.394,1.868,.091,0x393d3b)
    g.box(0,0,.136,2.347,1.832,1.369,0x252c2b)
    part(g,0,.917,.153,2.301,1.33,SCROLL)
    g.box(0,0,1.503,2.38,1.855,.048,0x414342)
    g.box(0,0,1.55,2.397,1.87,.022,0x1b2527)
    block(data,plinth,1.572)
    block(data,shape(g,-.86,.993,-.514,.549),3.87,1.565)
    block(data,shape(g,-.716,.533,-.36,.472),4.439,3.862)
    block(data,shape(g,-.277,.141,-.271,.312),5.192,4.431)
    bronze(g,1.572)


def bake(m,data,drive):
    f=Face(m,X,Z,A)
    survey=shape(f,-6.65,6.65,-31.3,13.22)
    assert drive.distance(survey)>.79
    assert not any(survey.contains(Point(*p[:2])) for p in data['lamps'])
    clear_items(m,survey.buffer(.21))
    keep_open(m,data,shape(f,-6.38,6.38,-51.5,13.18),f,
              [(-8.36,9.41),(8.78,6.23),(8.54,-40.03),(-8.51,-46.56),
               (-8.62,-20.4),(8.03,-21.44)],key='Fan Zhongyan')
    lawn=shape(f,-9.34,8.95,-47.21,13.97).difference(drive.buffer(.018))
    f.mesh('grass').floor(lawn,.032,0xa0cc7a,9.41)
    for lo,hi in [(-11.81,-9.34),(8.95,11.01)]:
        paving=shape(f,lo,hi,-47.11,14.721).difference(drive)
        f.mesh('slabs').floor(paving,.044,0xe3dfcf,5.7)
        f.mesh('cement').floor(paving.difference(paving.buffer(-.132)),.047,0xb4b8b3,3.3)
    seasonal_canopies(m,data)
    sign(f,data)
    flowers(f,data)
    statue(f,data)
    print('Changwang lawn: eight raised letters, skyline, winter border, bronze and tablet')



def seasonal_canopies(m,data):
    """Vary the clipped crowns around the lawn and the tower sightline.

    The limewash, bark, leaf clumps and far branches are four batches of
    one prefab. Keep the original centres, radii and order in the save.
    """
    from geometry import plus,mul,norm
    rng=Random(12171534)
    def transfer(index,group,scale):
        x,z,r=data['trees'][index]
        rows=[(k,v) for k in ('plane0','plane1','osmanthus')
              for v in m.instances.get(k,[]) if dist((v[0],v[2]),(x,z))<.014]
        if len(rows)!=1:return False
        key,v=rows[0]
        m.instances[key].remove(v)
        m.place(group,v[0],0.,v[2],v[3],scale[0],scale[1],scale[0])
        return True
    for seed in (0,1):
        key='planeWenzheng'+str(seed)
        main=m.prefab(key,'bark')
        far=m.prefab(key,'bark',1)
        sleeve=m.prefab(key,'solid')
        leaf=m.prefab(key,'branch')
        limed=0xdfddd2
        main.rod((0,-.12,0),(.083,1.68,.026),.302,0xb3a087,.207,10,False)
        sleeve.rod((0,-.129,0),(.045,.918,.014),.331,limed,.268,10,False)
        root=(-.098 if seed else .263,3.016,.073)
        main.rod((.079,1.55,.024),root,.227,0x928473,.249,10,False)
        far.rod((0,-.13,0),root,.258,0x938879,.204,6,False)
        def tuft(tip,a,length,bias):
            c,s=cos(a),sin(a)
            u=mul((c,rng.uniform(-.41,.41),s),length)
            v=mul((-s*bias,1.,c*bias),length*rng.uniform(.57,.97))
            corners=[plus(plus(tip,mul(u,i)),mul(v,j)) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
            shade=rng.choice([(0x889766,0x96ab6b,0xcad596,0xe4e59b),
                              (0x96a56a,0x98ac70,0xd6ecbc,0xdfeda7),
                              (0xbc8c48,0xafa04a,0xffca7e,0xfddd82)]) if seed else (
                                  0x96a283,0x9eaf8a,0xe8fdd6,0xefffd9)
            leaf.quad(*corners,shade[-1],n=norm((c*.45,.95,s*.45)),shade=shade)
        def around(p,a,d,h):
            return (p[0]+cos(a)*d,p[1]+h,p[2]+sin(a)*d)
        for j in range(5+seed):
            a=j*tau/(5+seed)+rng.uniform(-.19,.26)
            fork=around(root,a,rng.uniform(.28,.86),rng.uniform(.71,1.76))
            elbow=around(fork,a+.41,rng.uniform(.43,1.36),rng.uniform(.58,1.74))
            top=around(elbow,a-.15,rng.uniform(.29,.58),rng.uniform(1.06,2.29))
            main.rod(root,fork,.136,0xac9580,.104,7,False)
            main.rod(fork,elbow,.107,0xa79c8a,.088,6,False)
            main.rod(elbow,top,.089,0x9e8d77,.044,6,False)
            far.rod(root,elbow,.12,0x9b896e,.052,4,False)
            far.rod(elbow,top,.059,0xa39680,.027,4,False)
            for k in range(4):
                base=elbow if k>1 else top
                ang=a+(-1 if k%2 else 1)*rng.uniform(.57,1.43)
                node=around(base,ang,rng.uniform(.51,1.24),rng.uniform(.51,1.1))
                peak=around(node,ang+.61,rng.uniform(.26,1.11),rng.uniform(.51,1.46))
                main.rod(base,node,.042,0xb7a586,.029,5,False)
                main.rod(node,peak,.031,0xa89376,.017,4,False)
                far.rod(base,peak,.037,0x9e8a74,.014,3,False)
                tuft(peak,ang,rng.uniform(.87,1.77),.58)
                if (k+seed)%2==0:tuft(node,ang+pi*.42,rng.uniform(.84,1.49),-.47)
                for sign in (-1,1):
                    tip=around(node,ang+sign*.67,rng.uniform(.38,.81),rng.uniform(.45,1.22))
                    main.rod(node,tip,.024,0xac9e87,.009,4,False)
    f=Face(m,X,Z,A)
    moved=0
    for index,(x,z,r) in enumerate(data['trees']):
        u,d=(x-X)*f.c-(z-Z)*f.s,(x-X)*f.s+(z-Z)*f.c
        edge=6.42<abs(u)<11.9 and -54.<d<15.
        tower=-2101.<x<-2025. and 94.<z<116.
        if not (edge or tower):continue
        thin=(edge and u>0. and d<1.4) or (tower and -2050.<x<-2025. and z<106.)
        if thin and ((edge and d< -12.) or tower):
            tree='planeLanjiang'+str(index%2)
            w,h=rng.uniform(.91,1.35),rng.uniform(.99,1.59)
        else:
            tree='planeWenzheng'+str(index%2)
            w=max(.68,min(r/.227,1.13))*(.84 if thin else 1.)
            h=rng.uniform(.96,1.38) if r>.176 else rng.uniform(.71,.88)
        moved+=transfer(index,tree,(w,h))
    assert moved>15,moved
    print('Long lawn and tower: varied crown and trunk geometry for',moved,'existing trees')
