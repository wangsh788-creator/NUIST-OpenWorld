"""The administration forecourt planting island, matched to the local reference.

All leaves, canes, creepers and grey core are geometry. No photos are embedded.
The side facing the reference camera has a break in the canopy and a glossy
broadleaf shrub pressed into a low bank of fine yellow-green bamboo.
"""
from facades import *

def shades(title,*hexes):
    return [mat(title+str(i),c) for i,c in enumerate(hexes)]
stone=shades('StoneCore','817e6e','969082','777665','a59d89')
bed=shades('MossBed','49532b','5b6332','626e31','777d3b','8b933c')
vine=shades('Creeper','203120','324226','3c4c24','47522c','666c36','828349')
bamboo=shades('DwarfBamboo','64712f','829438','92a841','a5b940','b7c34c')
camellia=shades('GlossyLeaf','163122','254427','36592a','52712e','678030')
twig=mat('VineStem','614727')
stem=mat('BambooStem','93934a')
granite=mat('CurbGranite','bcb6a7')
skirt=mat('CurbToe','68675e')
soil=mat('Mulch','423b2a')
friable=mat('LimeFleck','aaa597')
center=(-10.57,-29.18)
front=-.298

def oval(a,rx,ry,z):
    return rx*cos(a),ry*sin(a),z

def leaf(g,c,root,tip,right,broad=False):
    # Two creased facets with darker undersides. Single-sided materials are
    # supported, including on the outer edge of a hanging spray seen from below.
    mid=add(root,mul(sub(tip,root),.54))
    a,b=add(mid,right),sub(mid,right)
    if broad:
        mid=add(mid,(0,0,.019))
        a0=add(add(root,mul(sub(tip,root),.24)),mul(right,.66))
        b0=add(add(root,mul(sub(tip,root),.24)),mul(right,-.66))
        for p,q,u in [(a0,a,mid),(a,tip,mid),(tip,b,mid),(b,b0,mid),(b0,root,mid),(root,a0,mid)]:
            g.face(c,p,u,q)
        g.face(c,root,a,tip);g.face(c,root,tip,b)
    else:
        # Slightly folded, with the tip below the shoulders of the blade.
        b=add(b,(0,0,-.009))
        g.face(c,root,a,tip);g.face(c,root,tip,b)
        g.face(c,root,tip,a);g.face(c,root,b,tip)

def kerb(g):
    def p(i,dr,z):
        return oval(TAU*i/48,3.12+dr,2.57+dr,z)
    for i in range(48):
        u=i+.028;v=i+.972
        g.face(skirt,p(i,0,.071),p(i+1,0,.071),p(i+1,0,.155),p(i,0,.155))
        g.face(warm,p(i,0,.155),p(i+1,0,.155),p(i+1,-.025,.21),p(i,-.025,.21))
        g.face(granite,p(u,-.025,.212),p(v,-.025,.212),p(v,-.205,.212),p(u,-.205,.212))
        g.face(skirt,p(i,-.025,.211),p(i+1,-.025,.211),p(i+1,-.23,.211),p(i,-.23,.211))
    g.polygon_blocker([p(i,0,0)[:2] for i in range(48)])
    g.prism(soil,[p(i,-.2,0)[:2] for i in range(48)],.08,.115)
    # Raised ground with an uneven shoulder. Lush plants later cover the upper half.
    def rise(a,t):
        k=1-.15*sin(3*a)-.066*cos(7*a)
        return oval(a,2.89*t,2.33*t,.18+k*(.71*(1-t*t)**.54+.264*(1-t)))
    for i in range(44):
        a=TAU*i/44;b=TAU*(i+1)/44
        for u,v in ((1,.94),(.94,.72),(.72,.48),(.48,.25),(.25,.0)):
            g.face(bed[(i//4+int(2*v))%3],rise(a,u),rise(b,u),rise(b,v),rise(a,v))

def monolith(g,r):
    # Subtly weathered, off-centre core with a broad, grey face showing through the vines.
    levels=[(.27,.796),(.96,.787),(1.38,.744),(2.08,.717),(2.67,.692),(3.19,.654),(3.83,.611),(4.22,.53)]
    def point(k,i):
        a=TAU*i/18;z,rad=levels[k]
        return (.066*sin(1.21*z)+(rad+.038*cos(5*a))*cos(a),
                .045*z+(.933*rad+.045*sin(4*a))*sin(a),z+.025*cos(3.9*a+k*.86))
    for k in range(len(levels)-1):
        for j in range(18):
            j1=(j+1)%18
            p,q,e,f=point(k,j),point(k,j1),point(k+1,j1),point(k+1,j)
            g.face(r.choice([stone[0],stone[1],stone[1],stone[2]]),p,q,e)
            g.face(r.choice(stone[:3]),p,e,f)
    for a in (-.63,-.467,-.38,-.21,-.139,.09):
        z0=r.uniform(.89,1.69);z1=r.uniform(2.4,3.9)
        x=.726*cos(a);y=.681*sin(a)+.081
        g.tube(twig,(x,y,z0),(x-.08,y+.072,z1),r.uniform(.009,.018),3,.005)

def topiary(g,r):
    # A bank of vines hangs from the crown. Shorter growth on the front face
    # exposes the vertical stone spine seen in the reference.
    def surface(a,t,extra=0):
        shift=a-front
        low=1.09+.147*sin(a*5)+.116*sin(9*a)+.11*cos(14*a)+1.73*max(0.,cos(shift+.03))**9
        f=.95+.057*sin(7*a+3*t)+.043*cos(12*a-7*t)
        rad=(.092+1.037*max(0,1-t**3.32)**.511+.174*(1-t))*f+extra
        return (.176*t+rad*cos(a),.105+t*.044+.968*rad*sin(a),low+(4.563-low)*t+.102*cos(3*a+.8)*t*(1.1-t))
    seg=48
    levels=(.0,.19,.34,.48,.61,.73,.84,.92,.971,.995,1.)
    for i in range(seg):
        a=TAU*i/seg;b=TAU*(i+1)/seg
        for t,u in zip(levels,levels[1:]):
            p,q,e,f=surface(a,t),surface(b,t),surface(b,u),surface(a,u)
            k=r.choice([0,1,1,2,2,2,3])
            g.face(vine[k],p,q,e)
            g.face(vine[max(0,k-r.choice((0,1)))],p,e,f)
        p,q=surface(a,0),surface(b,0)
        g.face(vine[1],p,oval(a,.63,.61,p[2]-.044),oval(b,.63,.61,q[2]-.044),q)
        g.face(vine[2],surface(a,1),surface(b,1),(.172,.154,4.62))
    # Curved shoots and individual lanceolate leaves produce an open silhouette.
    for i in range(71):
        a=TAU*i/71+r.uniform(-.021,.021)
        offset=r.uniform(-.46,.46)
        if abs(math.remainder(a-front,TAU))<.45:offset*=.43
        length=r.uniform(.23,.86)
        last=None
        for j in range(13):
            t=j/12;u=1-t/.77
            a0=a+t*offset+.052*sin(t*8.7+1.7*i)
            point=surface(a0,max(.0,u*.91),.024+.149*sin(t*4.39)+.092*sin(t*14+i))
            if u<0:
                point=add(point,(.133*cos(a0),.133*sin(a0),u*length*3.45))
                if point[2]<.84:break
            if last is not None:
                g.tube(twig,last,point,.012-.008*t,3,.011-.008*t)
                if j<=10 or r.random()<.58:
                    for s in (-1,1):
                        ang=a0+s*r.uniform(.27,1.36)
                        tip=add(point,(.11*cos(ang),.11*sin(ang),r.uniform(-.111,.024)))
                        leaf(g,r.choice(vine[1:]),point,tip,(-.041*sin(ang),.041*cos(ang),.009))
            last=point
    for _ in range(1680):
        a=r.uniform(0,TAU);t=r.random()**.85
        p=surface(a,t,r.uniform(.018,.089))
        ang=a+r.uniform(-1.309,1.309);size=r.uniform(.071,.166)
        tip=add(p,(size*cos(ang),size*sin(ang),r.uniform(-.142,.081)))
        leaf(g,r.choice(vine[1:5] if r.random()<.74 else vine[2:]),p,tip,
             (-size*.29*sin(ang),size*.29*cos(ang),r.uniform(-.022,.028)))
    # Discontinuous leafy strands across the exposed face. Their top ends cling
    # to the main leaf canopy while the tips hang freely against the stone.
    for k in range(29):
        a=front+r.uniform(-.54,.62)
        p=surface(a,.24,.071);length=r.uniform(.94,1.86)
        tip=add(oval(a+r.uniform(-.13,.13),.766,.697,0),(0,.084,max(1.03,p[2]-length)))
        root=p
        for j in range(1,9):
            t=j/8
            end=add(add(mul(root,1-t),mul(tip,t)),(.036*sin(17*t+k),.095*cos(6*t+k),0))
            g.tube(twig,p,end,.008,3,.006)
            for s in (-1,1):
                ang=a+s*r.uniform(.6,1.42)
                u=add(end,(.078*cos(ang),.084*sin(ang),r.uniform(-.119,.006)))
                leaf(g,r.choice(vine[1:5]),end,u,(-.03*sin(ang),.03*cos(ang),.019))
            p=end
    for k in range(33):
        a=TAU*k/33;t=r.uniform(.33,.99)
        p=surface(a,t,.064)
        last=p
        for j in range(1,7):
            t=j/6
            nextp=add(p,(t*.39*cos(a)+.05*sin(8*t),t*.39*sin(a)+.042*cos(t*11),
                         .39*t+.078*sin(9*t+k)-.565*t*t))
            g.tube(twig,last,nextp,.008,3,.005);last=nextp

def bamboo_bank(g,r):
    # A low ring of yellow-green bamboo, with tall clumps flanking the grey face.
    def canopy(a,t):
        bx=2.12+.68*t
        by=1.72+.51*t
        height=1.17+.21*cos(a*4.0-.23)+.08*cos(a*9.0)+.037*sin(25*a)
        return oval(a,bx,by,.29+(height-.29)*(1.-max(0,t)**1.65))
    count=53
    for i in range(count):
        a=TAU*i/count;b=TAU*(i+1)/count
        for t,u in zip([-1.42,-.72,.0,.58,.86],[ -.72,.0,.58,.86,1.]):
            material=bed[r.choice([1,2,2,3,4])]
            g.face(material,canopy(a,u),canopy(b,u),canopy(b,t),canopy(a,t))
    for j in range(224):
        a=j*TAU/224+r.uniform(-.039,.039);t=r.uniform(-.74,.873)
        top=add(canopy(a,t),(r.uniform(-.116,.116),r.uniform(-.112,.112),r.uniform(.046,.274)))
        base=(top[0]*.923,top[1]*.932,max(.32,top[2]-.633))
        mid=add(mul(add(base,top),.5),(.052*cos(a),.052*sin(a),-.037))
        g.tube(stem,base,mid,.009,3,.007)
        g.tube(stem,mid,top,.007,3,.004)
        for i in range(8):
            ang=a+i*2.39
            s=r.uniform(.107,.251)
            p=add(top,(.044*cos(ang),.044*sin(ang),-.043*(i%4)))
            tip=add(p,(s*cos(ang),s*sin(ang),r.uniform(-.09,.104)))
            leaf(g,r.choice(bamboo if i<4 else bamboo[:3]),p,tip,(-.021*sin(ang),.021*cos(ang),.006))
    # Slender outer shoots follow the rounded shoulder down to the curb.
    for j in range(668):
        a=j*TAU/668+r.uniform(-.018,.018)
        t=r.uniform(.55,.99)
        p=add(canopy(a,t),(.064*cos(a),.064*sin(a),.024))
        b=a+r.uniform(-.38,.38)
        for s in (-1,1):
            tip=add(p,(.098*cos(b+s*.71),.153*sin(b+s*.71),r.uniform(.087,.302)))
            leaf(g,r.choice(bamboo),p,tip,(-.017*sin(b),.017*cos(b),.016))
    for j in range(261):
        a=r.random()*TAU
        t=r.uniform(.45,.96)
        p=add(canopy(a,t),(.02*cos(a),.02*sin(a),.018))
        delta=r.uniform(-.68,.68)
        tip=add(p,(.107*cos(a+delta),.107*sin(a+delta),r.uniform(.07,.281)))
        leaf(g,r.choice(bamboo),p,tip,(-.016*sin(a+delta),.016*cos(a+delta),.008))

def glossy_bush(g,r,a,size):
    cx,cy,_=oval(a,2.18,1.82,0)
    for dx,dy,h,k in ((.0,.0,.857,.379),(.163,-.063,.791,.26),(-.143,.19,.964,.264)):
        g.ball(camellia[1],(cx+dx,cy+dy,h),k*.91*size,k*size,k*1.028*size,n=9,h=5)
    for i in range(round(254*size)):
        root=r.uniform(.10,1.94)
        t=r.uniform(0,TAU)
        horizontal=r.uniform(.419,.577)*sin(root)*size
        loc=(cx+horizontal*cos(t),cy+horizontal*sin(t),.885+.644*cos(root)*size+r.uniform(-.087,.071))
        angle=t+r.uniform(-.45,.45)
        tip=add(loc,(.167*cos(angle),.167*sin(angle),r.uniform(-.132,.071)))
        leaf(g,r.choice(camellia),loc,tip,(-.058*sin(angle),.058*cos(angle),.018),True)

def climber(m):
    g=m.place(*center)
    random_source=random.Random(152011)
    kerb(g)
    monolith(g,random_source)
    topiary(g,random_source)
    bamboo_bank(g,random_source)
    for a,v in [(front-.099,1.02),(front+1.69,.848),(front+3.59,.851)]:
        glossy_bush(g,random_source,a,v)
