"""East-campus sports hall. ENU local frame in metres.

The stepped approach, three-character sign, overhanging long-section barrel
and lower training hall follow the supplied oblique photograph. The court,
spectator layout and service circulation are playable design interpretations.
Run with the same environment as tools/build.py. No photo textures are baked.
"""
from geometry import *

m=Model('sports',(-1331.74,-5.35),8.53,['478388467'])
m.extras['collisionHeight']=12.9
G=.055
Z=4.375
CY=-11.4
W=36.60
A=-60.0
B=17.6
C=27.0
D=63.0
SOUTH=-63.30
TERRACE=-45.60
# Shell and soffit
alum=mat('Aluminium','BBC7CC','metal')
cable=mat('Tension strut','667984','metal')
white=mat('Powder coat','E8EAEB')
ink=mat('Dark edge','233846')
charcoal=mat('Roof edge','536070')
pearl=mat('Pearl aluminium','CDD3D5','metal')
shade=mat('Soffit liner','949EA6')
stone=mat('Cool grey cladding','B7BFC4')
granite=mat('Granite','B6B1AA')
darkStone=mat('Granite blend','99928F')
floor=mat('Upper slabs','D4D1C9')
shadow=mat('Joint','6C7175')
timber=mat('Slatted ash','C59162')
glass=[mat('Sky %i'%k,col,'glass') for k,col in enumerate(('386682','325775','41748C','325E78','406D84'))]
glint=mat('Glass line','81ACBB','glass')
tint=mat('Inside windows','4A6776')
roof=[mat('Seam set %i'%k,c,'metal') for k,c in enumerate(('AE9888','B6A191','A08E83','AA978D','B29B8C','A59286'))]
seam=mat('Folded seam','CEBBAC','metal')
lamp=mat('Linear light','F6EED7','glow')
gold=mat('South letters','FFD05E','glow')
blue=mat('Sports blue','0F4671')
accent=mat('Light blue','117C9D')
teal=mat('Team cyan','43B3CE')
navy=mat('Team navy','123754')
maroon=mat('Varsity','9E3B24')
lime=mat('Wayfinding','44C59D','glow')
warm=mat('LED amber','FF8F36','glow')
greens=[mat('Foliage %d'%k,c) for k,c in enumerate(('45623C','739744','51743D'))]
soil=mat('Soil','58473A')
planks=[mat('Flex court %i'%k,col) for k,col in enumerate(('DBA764','EBB974','E2B275','DFAF70','E9BE89','DAA972'))]
court=mat('Painted key','1F6F97')
line=mat('Court lines','FCF8ED')
net=mat('Twine','D3D8DE')
orange=mat('Rim','EE5429')
seats=[mat('Seat %d'%k,c) for k,c in enumerate(('166BA7','1B4076','2592C3','EAF0EC','269CB0','DD6934'))]
bold='msyhbd.ttc'

def overhead(p,x,y,w,d,z1,z2):
    p.extras.setdefault('overheads',[]).append([p.rect_world(x,y,w,d),round(z2+p.rot[2],4),round(z1+p.rot[2],4)])

def wall(p,material,x,y,w,d,z=0.,h=6.5):
    p.box(material,x,y,z,w,d,h-z)
    overhead(p,x,y,w,d,z,h)

def sign(p,s,x,y,z,w,h,base=blue,fg=white):
    p.box(base,x,y,z-h*.5,w,.112,h,bottom=True)
    p.box(accent,x,y-.06,z-h*.48,w,.013,.062*h)
    p.text(fg,s,x,y-.067,z+.02*h,min(w/(len(s)+.65),h*.675),.63*h,None,bold)

def rail(p,a,b,k=1.05,w=.039):
    d=sub(b,a)
    for j in (1.,.46):
        p.tube(alum,add(a,(0,0,k*j)),add(b,(0,0,k*j)),w if j==1 else .023,6)
    n=math.ceil(math.hypot(*d[:2])/1.64)
    for i in range(n+1):
        x,y,z=add(a,mul(d,i/n))
        p.cyl(cable,x,y,z-.12,.033,k+.11,6,cap=False)

def guard(p,a,b,k=1.03):
    rail(p,a,b,k)
    x,y,z=a;u,v,t=b
    if abs(v-y)<.001:overhead(p,(x+u)*.5,y,abs(x-u),.095,z-.15,z+k)
    else:overhead(p,x,(y+v)*.5,.095,abs(y-v),z-.15,z+k)

def barrel(a,b,eave,rise,wing,main=True):
    # Extrude across the frontage. The visible arc runs from south to north.
    centre=(a+b)*.5
    r=(b-a)*.5
    def top(t):return eave+rise*(1.-((t-centre)/r)**2)
    n=48 if main else 26
    for i in range(n):
        y=a+i*(b-a)/n
        v=a+(i+1)*(b-a)/n
        h,j=top(y),top(v)
        for jx in range(6):
            x=-wing+2*wing*jx/6
            u=x+2*wing/6
            m.face(roof[((jx+1)*3+(i//32 if main else 0))%6],(x,y,h),(u,y,h),(u,v,j),(x,v,j))
        m.face(shade,(-wing,v,j-.39),(wing,v,j-.39),(wing,y,h-.39),(-wing,y,h-.39))
        for s in (-1,1):
            x=wing*s;pts=[(x,y,h-.39),(x,v,j-.39),(x,v,j),(x,y,h)]
            m.face(pearl,*(pts if s>0 else pts[::-1]))
            m.tube(white,(x,y,h-.11),(x,v,j-.11),.086,5)
            m.tube(charcoal,(x,y,h-.39),(x,v,j-.39),.069,5)
    # Raised standing seams and a cross ridge; muted panels read at altitude.
    for j in range(-77,78):
        x=j*wing/78.
        for k in range(n//2):
            y=a+k*2*(b-a)/n;v=a+(k+1)*2*(b-a)/n
            m.face(seam,(x-.024,y,top(y)+.021),(x+.024,y,top(y)+.021),
                   (x+.024,v,top(v)+.021),(x-.024,v,top(v)+.021))
    for y in (a,b,centre+.23*r,a+.062*r):
        m.tube(alum,(-wing,y,top(y)+.006),(wing,y,top(y)+.006),.092 if y in (a,b) else .059,6)
        if y in (a,b):
            m.box(pearl,0,y,top(y)-.42,wing*2,.26,.41,bottom=True)
            m.box(charcoal,0,y,top(y)-.40,wing*2,.308,.084,bottom=True)
    # Articulated soffit, paired space trusses following the parabolic roof.
    for x in span(11,7.18):
        pts=[(x,a+(b-a)*k/18,top(a+(b-a)*k/18)-.42) for k in range(19)]
        m.loop(white,pts,.11,6,False)
        m.loop(pearl,[add(p,(0,0,-1.38)) for p in pts[1:-1]],.104,6,False)
        for k in range(1,17):
            m.tube(white,add(pts[k],(0,0,-1.38 if k%2 else 0)),add(pts[k+1],(0,0,0 if k%2 else -1.38)),.074,5)
    for y in span(9 if main else 5,8.33 if main else 6.87,centre):
        z=top(y)-1.96
        m.tube(white,(-W,y,z),(W,y,z),.11,6)
        for x in span(8,8.17):
            m.box(charcoal,x,y,z-.29,4.76,.67,.26,bottom=True)
            m.box(lamp,x,y,z-.313,4.62,.597,.04,bottom=True)
    for i in range(8):
        y=a+(i+.5)*r*.25
        overhead(m,0,y,wing*2,r*.25,min(top(y-r*.125),top(y+r*.125))-1.94,top(max(a,min(b,centre if abs(y-centre)<r*.125 else y+math.copysign(r*.125,centre-y)))))
    return top

roof1=barrel(-68.35,20.2,15.45,7.91,40.55)
roof2=barrel(24.4,66.5,11.92,2.38,38.74,False)


def window(p,x0,x1,y,z1,z2,n,rows=3,braces=True):
    w=(x1-x0)/n;h=(z2-z1)/rows
    p.panel(tint,(x0+x1)/2,y+.15,z1,x1-x0,z2-z1)
    p.place(y=y+.145,angle=pi).panel(tint,-(x0+x1)*.5,0,z1,x1-x0,z2-z1)
    for i in range(n):
        x=x0+(i+.5)*w
        for k in range(rows):
            p.panel(glass[(i//3+k+i%2)%len(glass)],x,y,z1+k*h,w,h)
        p.panel(glint,x-w*.459,y-.011,z1,w*.017,z2-z1)
    for i in range(n+1):
        x=x0+i*w
        p.box(alum,x,y,z1,.079,.41,z2-z1)
        if braces and i%5==0:
            p.box(pearl,x,y-.09,z1,.21,.85,z2-z1)
            p.box(shade,x,y-.14,z1+.27,.24,1.09,.22)
            if i not in (0,n):p.tube(alum,(x,y-.59,z1+.12),(x,y-.16,z2-.11),.064,6)
    for j in range(rows+1):
        z=z1+h*j
        p.box(ink,(x0+x1)/2,y,z-.064,x1-x0,.368,.116,False)
        p.box(alum,(x0+x1)/2,y-.081,z-.032,x1-x0,.258,.058,False)

def portal(p,width,z,height,label,slide=False):
    # Side leaves and upper transom have real depth. Central interval is unobstructed.
    side=min(width*.235,2.54)
    for s in (-1,1):
        x=s*(width-side)*.5
        wall(p,glass[1],x,0,side,.29,z,z+2.84)
        for t in (0,side/2,-side/2):p.box(alum,x+t,0,z,.091,.384,2.84)
        for h in (.15,1.16,2.78):p.box(pearl,x,0,z+h-.044,side,.348,.088)
        p.box(lime,x-s*side*.42,-.202,z+1.37,.096,.032,.25)
        p.cyl(alum,x-s*side*.312,-.281,z+.81,.034,.69,6,cap=False)
    overhead(p,0,0,width,.355,z+2.84,height)
    window(p,-width/2,width/2,0,z+2.84,height,max(3,int(width/1.85)),1,False)
    if slide:
        for s in (-1,1):
            p.box(ink,s*width*.25,0,z+2.73,width*.5,.473,.155,bottom=True)
    sign(p,label,0,-.276,z+3.34,min(width-.18,max(2.4,len(label)*.595)),.79)
    q=p.place(angle=pi)
    sign(q,'出 口',0,-.286,z+3.34,2.33,.623,navy,lime)
    p.floor(shadow,0,0,z+.012,width-2*side,1.25)
    for y in (-.55,.55):p.floor(pearl,0,y,z+.018,width-2*side,.073)

def south():
    p=m.place(0,A)
    wall(p,stone,0,0,W*2,.45,0,Z)
    for s in (-1,1):
        u=s*29.86
        wall(p,stone,u,0,13.48,.88,Z,roof1(A)-.39)
        p.box(stone,u,-.57,0,9.33,.43,roof1(A)-.39)
        for z in (1.,4.38,7.22,10.25,13.28,16.31):
            p.box(shade,u,-.79,z,9.34,.044,.063)
        for t in (-1,1):
            p.box(pearl,u+4.76*t,-.52,0,.25,.82,roof1(A)-.41)
        x=33.81*s
        wall(p,ink,x,-.94,4.82,1.34,0,roof1(A)-.42)
        for j in range(39):
            p.box(pearl,x,-1.71,.62+.422*j,4.88,.35,.19,bottom=True)
        sign(p,'东苑',s*27.26,-.843,6.28,2.08,.83,navy)
    for j in (-1,0,1):
        x=j*14.49
        portal(p.place(x),10.2,Z,8.32,'主馆  '+str(j+2)+'号门',True)
    for x,w in [(-20.64,2.1),(-7.245,4.29),(7.245,4.29),(20.64,2.1),(-22.39,1.4),(22.39,1.4)]:
        wall(p,stone,x,-.044,w,.68,Z,8.32)
        p.box(shade,x,-.392,4.44,w*.983,.02,.32)
    window(p,-23.16,23.16,0,8.32,roof1(A)-.37,20,5)
    overhead(p,0,0,46.32,.33,8.32,roof1(A))
    # The raised golden characters stand forward of the curtain wall.
    for x in (-8.38,0,8.38):
        for t in (-1,1):
            p.tube(alum,(x+t*.76,-.12,10.8),(x+t*.76,-1.026,11.35),.052,6)
    for y in (-.82,-.94,-1.06):
        p.text(ink,'体育馆',0,y,11.96,3.08,2.86,8.38,'simkai.ttf',.004)
    p.text(gold,'体育馆',0,-1.104,12.01,3.08,2.86,8.38,'simkai.ttf',.004)
    # Thin suspended canopy, steel stays and recessed light strips.
    p.box(shade,0,-2.60,8.31,44.3,5.38,.29,bottom=True)
    p.box(glint,0,-2.60,8.60,44.26,5.39,.068)
    p.box(alum,0,-5.27,8.28,44.48,.27,.42,bottom=True)
    for x in span(9,5.29):
        p.tube(alum,(x,-5.07,8.65),(x,-.23,10.77),.059,6)
        p.box(pearl,x,-2.65,8.23,.163,5.31,.17,bottom=True)
    for x in span(8,5.29):
        p.box(lamp,x,-3.71,8.247,3.29,.23,.085,bottom=True)
    overhead(p,0,-2.69,44.5,5.55,8.23,8.7)

def sides(y0,y1,door,fn,main):
    # East and west elevations have ground-level access independent of the stairs.
    for s in (-1,1):
        p=m.place(x=W*s,angle=s*pi*.5)
        a,b=sorted((s*y0,s*y1))
        x=door*s
        h=5.82 if main else 4.38
        w=7.2
        portal(p.place(x),w,G,h,('7号门' if s>0 else '5号门') if main else '训练馆')
        p.box(charcoal,x,-1.35,4.03,9.7,3.49,.28,bottom=True)
        p.box(alum,x,-3.128,4.02,9.86,.15,.33,bottom=True)
        p.box(lamp,x,-2.18,3.986,7.8,.23,.059,bottom=True)
        overhead(p,x,-1.34,9.88,3.62,3.98,4.35)
        p.floor(granite,x,-3.61,.047,9.72,7.2)
        for q in (-1,1):
            p.box(pearl,x+q*4.25,-.352,.05,.44,.69,4.04)
            p.tube(alum,(x+q*4.25,-.32,5.47),(x+q*4.25,-2.99,4.29),.061,6)
        for u,v in ((a,x-w*.5),(x+w*.5,b)):
            wall(p,stone,(u+v)/2,0,v-u,.42,0,h)
            p.box(shade,(u+v)/2,-.21,.044,v-u,.17,.863)
            n=max(1,int((v-u)/3.7))
            for j in range(n):
                xx=u+(j+.5)*(v-u)/n
                p.box(shade,xx,-.23,.84,.048,.12,h-.85)
                ww=(v-u)/n-.71
                p.box(glass[j%3],xx,-.22,1.19,ww,.12,1.89)
                p.box(alum,xx,-.22,1.142,ww+.32,.296,.125)
                p.box(pearl,xx,-.22,2.59,ww,.183,.059)
                p.box(alum,xx,-.22,1.21,.072,.23,1.89)
        overhead(p,(a+b)/2,0,b-a,.35,h,max(fn((a+b)*s*.5),fn(a*s),fn(b*s)))
        n=36 if main else 18
        for j in range(n):
            u=a+j*(b-a)/n;v=a+(j+1)*(b-a)/n
            h0=fn(u*s)-.39;h1=fn(v*s)-.39
            p.face(glass[(j+j//3)%5],(u,0,h),(v,0,h),(v,0,h1),(u,0,h0))
            p.face(tint,(v,.156,h),(u,.156,h),(u,.156,h0),(v,.156,h1))
            p.box(alum,u,.003,h,.097,.408,h0-h)
            for k in range(1,5):
                p.tube(pearl,(u,0,h+(h0-h)*k/5),(v,0,h+(h1-h)*k/5),.049,4)
            if j%4==0:
                p.tube(white,(u,-.36,h-.07),(u,-1.18,h0-.16),.226,6)
                p.tube(alum,(u,-.35,h),(u+1.89,-.77,h0-.73),.064,5)
                p.box(pearl,u,-.034,h-.38,.613,1.40,.51,bottom=True)
        p.box(pearl,(a+b)*.5,0,h-.21,b-a,.80,.26,bottom=True)
south()
sides(A,B,-23.,roof1,True)
sides(C,D,45.,roof2,False)


def end_wall(y,angle,fn,public,label):
    p=m.place(0,y,angle=angle)
    top=fn(y)-.38
    width=7.6 if public else 10.4
    portal(p,width,G,4.28,label)
    for s in (-1,1):
        x=(W+width*.5)*s/2
        w=W-width*.5
        wall(p,stone,x,0,w,.54,0,4.26)
        p.box(shade,x,0,.06,w,.72,.53)
        for v in span(6,w/6,x):
            p.box(shade,v,-.27,.557,.065,.11,3.72)
            p.box(ink,v,-.29,1.09,w/6-.57,.12,1.73)
            p.box(glass[1],v,-.344,1.17,w/6-.78,.078,1.59)
    window(p,-W,W,0,4.26,top,32,4)
    overhead(p,0,0,W*2,.36,4.24,top)
    if public:
        p.box(pearl,0,-1.97,4.31,17.4,4.17,.31,bottom=True)
        p.box(lamp,0,-3.88,4.24,16.1,.13,.086,bottom=True)
        p.box(navy,0,-.68,5.53,17.55,.36,2.45,bottom=True)
        p.text(white,'训练馆',0,-.91,6.83,1.28,1.23,2.45,bold)
        p.text(teal,'TRAINING HALL',0,-.91,5.989,.286,.344,.407,'arialbd.ttf')
        overhead(p,0,-1.97,17.4,4.17,4.24,4.63)
        p.floor(granite,0,-8.31,.047,18.46,16.62)
end_wall(B,pi,roof1,False,'训练馆')
end_wall(C,0,roof2,False,'主 馆')
end_wall(D,pi,roof2,True,'北 门')

def link():
    # Low connector between the two roofs. Plant is set in two recessed wells.
    mid=(C+B)*.5;length=C-B
    m.floor(floor,0,mid,.048,10.39,length+.1)
    m.box(shade,0,mid,4.15,10.98,length,.42,bottom=True)
    m.box(white,0,mid,4.57,11.1,length,.19)
    overhead(m,0,mid,11.1,length,4.15,4.76)
    for y in span(3,2.32,mid):m.box(lamp,0,y,4.1,5.32,.16,.079,bottom=True)
    for s in (-1,1):
        wall(m,glass[2],s*5.18,mid,.26,length,0.,4.16)
        for y in span(6,length/5.,mid):m.box(alum,s*5.18,y,0,.44,.108,4.16)
        wall(m,stone,20.92*s,mid,20.93,length,0.,4.47)
        for j,x in enumerate(span(4,4.74,s*20.92)):
            m.box(shade,x,mid,4.47,4.15,6.21,.64)
            for y in span(3,1.98,mid):
                m.cyl(ink,x,y,5.11,.891,.167,12)
                m.ring(alum,x,y,5.27,.862,.057,.088,16)
                for k in range(4):
                    t=k*pi*.5;q=m.place(x,y,5.29,t)
                    q.box(shadow,0,.38,0,.33,.65,.057)
                m.cyl(stone,x,y,5.34,.191,.078,8)
        for y in span(2,6.62,mid):
            m.tube(white,(s*10.5,y,4.96),(s*31.3,y,4.96),.157,8)
link()

def stair_run(p,x,y,w,t,start,dh,n,gap=0,sections=1,edges=(),outdoor=True):
    # The tread and its walkable volume share exact extents. Small overlaps in
    # XY absorb millimetre rounding in the binary nav mesh, never a whole tread.
    L=n*t+gap*(sections-1)
    z=start
    for j in range(n):
        z+=dh
        d=t+(gap if (j+1)%(n//sections)==0 and j+1<n else 0.)
        p.box(granite if j%3 else floor,x,y+d/2,start-.07,w,d,z-start+.064)
        p.step(x,y+d/2,w,d+.017,z)
        p.box(darkStone if outdoor else ink,x,y+.048,z-.046,w,.096,.044)
        p.box(pearl if outdoor else teal,x,y+.125,z-.024,w,.044,.022)
        if outdoor:
            for a in span(19,w/19,x):p.floor(darkStone,a,y+d/2,z-.003,.014,d*.978)
        for a in edges:
            if j%3==0 or j==n-1:
                p.cyl(cable,a,y+.11,z-.07,.042,1.097,6,cap=False)
            for h in (1.014,.64):
                p.tube(alum,(a,y,z+h-dh*.5),(a,y+t,z+h+dh*.5),.045 if h>1 else .025,6)
                if d>t:p.tube(alum,(a,y+t,z+h+dh*.5),(a,y+d,z+h+dh*.5),.045 if h>1 else .025,6)
            overhead(p,a,y+d/2,.095,d+.012,z-.16,z+1.02)
        y+=d
    return y

def planter(p,x,y,z,w,d,h=1.22,j=0):
    # The original stair planters have square granite caps and a recessed centre.
    p.box(shadow,x,y,z-.33,w-.15,d-.15,h+.28)
    p.box(stone,x,y,z-.055,w,d,h-.13)
    p.box(floor,x,y,z+h-.197,w+.15,d+.15,.19)
    p.floor(soil,x,y,z+h,w-.32,d-.32)
    for k in range(max(2,int(d/.75))):
        v=y+(.5-(k+.5)/max(2,int(d/.75)))*(d-.4)
        p.ball(greens[(k+j)%3],(x,v,z+h+.065),w*.37,.52,.27+.065*(k%2),7,3)
    overhead(p,x,y,w+.1,d+.1,z-.44,z+h+.27)

def entry():
    # Line the front plaza with inlaid joints and raised beds at the sides.
    m.floor(floor,0,-95.55,.042,62.,29.47)
    for x in span(31,2.0):m.floor(granite,x,-95.56,.046,.041,29.41)
    for y in span(15,2.,-95.55):m.floor(granite,0,y,.047,61.92,.043)
    for x in (-23.95,-21.98,-8.,8.,21.98,23.95):m.floor(darkStone,x,-95.55,.048,.213,29.36)
    for y in (-83.55,-95.55,-107.55):m.floor(darkStone,0,y,.049,61.98,.23)
    for s in (-1,1):
        for k in range(3):planter(m,28.33*s,-104.+8.43*k,G,2.89,6.49,.68,k)
    # South flight split into thirds by two landings, flanked by granite beds.
    end=stair_run(m,0,-80.82,44.86,.56,G,.16,27,1.2,3,(-21.61,-8.64,8.64,21.61))
    assert abs(end-SOUTH)<.0001
    for s in (-1,1):
        for k in range(3):
            y=-80.82+6.24*k
            planter(m,s*7.18,y+2.67,G+1.44*k,1.96,2.84,1.76,k)
            if k<2:planter(m,s*7.18,y+5.31,G+1.44*k+.81,1.96,1.71,1.25,k+1)
            for i in range(3):
                planter(m,s*22.84,y+.87+i*1.68,G+.48*i+1.44*k,1.79,1.64,1.04,i)
            if k<2:planter(m,s*22.84,y+5.61,G+1.44*(k+1),1.79,1.11,.91,k)
        # Closed returns prevent approaching the top deck from beneath.
        wall(m,stone,s*22.93,(A+SOUTH)*.5,1.36,A-SOUTH,0.,Z+.74)
        for k in range(3):m.box(shade,s*22.93,(A+SOUTH)/2,1.2+k*1.42,1.39,A-SOUTH,.073)
        for t in (-1,1):
            x=s*(28.+t*1.77)
            m.cyl(charcoal,x,-77.41,0.,.09,5.69,8)
            m.cyl(pearl,x,-77.41,.03,.175,.49,8)
            m.tube(alum,(x,-77.41,5.44),(x,-78.59,5.63),.041,5)
            m.box(lamp,x,-78.61,5.58,.49,.28,.076,bottom=True)
            m.box(blue if t==-1 else accent,x,-77.41,1.82,.19,1.36,3.29,bottom=True)
            overhead(m,x,-77.41,.21,1.41,0.,5.75)
    # Deck, lobby and a continuous descent into the lower concourse.
    def slab(x,w,a,b):
        m.box(floor,x,(a+b)/2,0,w,b-a,Z-.009)
        m.step(x,(a+b)/2,w,b-a+.016,Z)
        for xx in span(max(1,int(w/2)),2.,x):m.floor(granite,xx,(a+b)/2,Z-.007,.026,b-a)
        for y in np.arange(a+.59,b,1.6):m.floor(granite,x,y,Z-.006,w,.023)
    slab(0,44.81,SOUTH,A)
    slab(0,72.81,A,TERRACE)
    for s in (-1,1):
        wall(m,stone,s*36.46,(A+TERRACE)*.5,.31,TERRACE-A,0.,Z+.41)
        for x,w in ((s*13.,6.),(s*29.,14.77)):
            slab(x,w,TERRACE,-33.71)
            guard(m,(x-w*.5,-33.77,Z),(x+w*.5,-33.77,Z))
            for side in (-1,1):
                if abs(x+side*w*.5)>35:continue
                guard(m,(x+side*w*.5,TERRACE,Z),(x+side*w*.5,-33.77,Z))
            for k in range(9):
                m.box(blue if k%2==0 else accent,x-w*.5+(k+.5)*w/9,-33.697,.05,w/9-.025,.05,4.29)
        # Side galleries open onto the hall and side stairs.
        sign(m.place(x=s*29.31,y=-33.59,angle=pi),'东苑体育馆',0,0,2.27,8.49,1.14)
        sign(m.place(x=s*13.,y=-33.59,angle=pi),'看 台',0,0,2.27,4.8,.94)
        for y in (-55.,-50.69,-46.38):
            u=s*26.02
            m.box(timber,u,y,Z+.436,5.77,.61,.095,bottom=True)
            m.box(timber,u,y+.24,Z+.64,5.77,.13,.31,bottom=True)
            for x in span(3,2.56,u):m.box(ink,x,y,Z,.157,.53,.48)
            overhead(m,u,y,5.82,.65,Z,Z+.91)
    for x,w in ((0,20.),(-18.81,5.62),(18.81,5.62)):
        p=m.place(x,-33.71,angle=pi)
        y=stair_run(p,0,0,w,.39,G,.16,27,.68,3,(-9.17,-4.6,4.6,9.17) if not x else (-2.47,2.47),False)
        assert abs(y-11.89)<1.e-4
    # Inside-facing wayfinding and a row of slatted display panels.
    q=m.place(0,A+.57,angle=pi)
    for s in (-1,1):
        x=s*29.72
        for v in span(35,.32,x):q.box(timber,v,-.051,Z,.149,.172,6.26)
        sign(q,'南京信息工程大学',x,-.27,7.29,9.86,1.39,navy)
        q.text(gold,'N U I S T',x,-.16,9.13,.52,.689,.681,'arialbd.ttf')
    m.box(navy,0,-46.28,8.37,19.78,.29,1.28,bottom=True)
    m.text(white,'主馆   ↓    看台   ↘',0,-46.431,9.,.768,.741,1.09,bold)
    for x in span(3,9.46):
        m.tube(cable,(x,-46.28,9.6),(x,-46.28,roof1(-46.28)-.65),.03,5)
    overhead(m,0,-46.28,19.78,.29,8.36,9.66)

entry()

def concourse():
    # Continuous non-slip flooring; no lawn should be visible through a door.
    for a,b in ((TERRACE,B),(C,D)):
        m.floor(floor,0,(a+b)*.5,.038,2*W,b-a+.13)
        for x in span(29,2.49):
            m.floor(granite,x,(a+b)/2,.04,.019,b-a)
        for y in np.arange(a+1.47,b,2.49):m.floor(granite,0,y,.04,2*W,.019)
        for s in (-1,1):
            m.floor(shade,32.33*s,(a+b)/2,.041,.532,b-a)
            m.floor(blue,32.74*s,(a+b)/2,.042,.131,b-a)
            for x in (28.1,34.67):
                for y in span(3,14.04,(a+b)*.5):
                    for k in range(3):
                        for j in (-1.,1.):
                            stripe(m,x*s,y+k*.58,x*s+.344*j,y+k*.58-.31,.067,.045,accent)
    for s in (-1,1):
        p=m.place(x=s*36.28,angle=-s*pi*.5)
        for c in (-30.1,-13.8,1.,10.,32.8,57.7):
            q=p.place(x=-s*c)
            sign(q,'训练馆' if c>25. else '主 馆',0,-.03,2.35,3.66,.74,blue)
            q.box(shade,0,-.183,.11,4.02,.41,1.46)
            for i in range(12):
                q.box(white,(i-5.5)*.31,-.36,.18,.121,.17,1.28)
            overhead(q,0,-.183,4.02,.43,0.,1.56)


def stripe(p,x1,y1,x2,y2,w=.05,z=.079,col=line):
    dx,dy=x2-x1,y2-y1
    k=w*.5/max(hypot(dx,dy),.000001)
    u,v=-dy*k,dx*k
    p.face(col,(x1-u,y1-v,z),(x2-u,y2-v,z),(x2+u,y2+v,z),(x1+u,y1+v,z))

def curve(p,x,y,r,a=0.,b=TAU,w=.052,z=.079,col=line,n=60):
    for j in range(n):
        t=a+(b-a)*j/n;u=a+(b-a)*(j+1)/n
        p.face(col,arc(x,y,z,r-.5*w,t),arc(x,y,z,r+.5*w,t),arc(x,y,z,r+.5*w,u),arc(x,y,z,r-.5*w,u))

def boundary(p,x,y,w,d,t=.052,z=.079,col=line):
    for s in (-1,1):
        p.floor(col,x,y+s*d*.5,z,w+t,t)
        p.floor(col,x+s*w*.5,y,z,t,d)

def hoop(p):
    # Local +Y to the far baseline. 3.05 m rim; XY shared with game physics.
    y=12.425
    p.box(navy,0,16.85,G,1.83,2.39,.51)
    p.box(blue,0,16.83,.55,1.72,2.25,.62)
    p.box(court,0,15.86,.46,1.78,.42,1.85)
    p.box(white,0,15.637,1.92,1.73,.034,.088)
    p.text(white,'NUIST',0,15.618,1.31,.211,.31,.268,'arialbd.ttf')
    overhead(p,0,16.81,1.83,2.46,G,2.35)
    for s in (-1,1):
        for v in (16.34,17.668):
            p.cyl(ink,.874*s,v,.098,.095,.249,7,cap=False)
        p.tube(alum,(s*.638,17.79,1.07),(s*.431,15.34,3.49),.091,6)
        p.tube(alum,(s*.47,16.24,1.91),(s*.233,13.02,3.47),.075,6)
        p.tube(white,(s*.281,15.34,3.49),(s*.632,12.89,3.84),.063,5)
    p.box(pearl,0,14.27,3.28,.74,2.76,.317,bottom=True)
    p.box(tint,0,12.867,2.95,1.80,.076,1.05,bottom=True)
    for z in (2.96,3.981):p.box(white,0,12.831,z-.028,1.84,.112,.056,bottom=True)
    for x in (-.887,.887):p.box(white,x,12.831,2.947,.055,.112,1.054)
    for z in (3.17,3.62):p.panel(white,0,12.819,z-.024,.628,.048)
    for x in (-.291,.291):p.panel(white,x,12.818,3.17,.047,.45)
    p.box(orange,0,12.758,G+3.007,.173,.29,.062,bottom=True)
    p.ring(orange,0,y,G+3.035,.243,.021,.023,28)
    for j in range(12):
        t=TAU*j/12
        for s in (-1,1):
            a=arc(0,y,G+3.041,.226,t)
            b=arc(0,y,G+2.77,.14,t+s*pi/4)
            d=arc(0,y,G+2.61,.139,t+s*pi/3)
            p.tube(net,a,b,.006,3)
            p.tube(net,b,d,.006,3)
    p.box(ink,0,12.88,4.06,.68,.18,.474,bottom=True)
    p.text(warm,'24',0,12.781,4.29,.21,.329,.274,'arialbd.ttf')

concourse()

def basketball():
    p=m.place(y=CY)
    p.floor(blue,0,0,.049,28.04,38.22)
    p.floor(ink,0,0,.054,23.91,35.81)
    # Staggered individual maple planks, not an image on the floor.
    for j in range(144):
        y=(j-71.5)*.24
        x=-11.28;k=0
        while x<11.279:
            length=min(11.28-x,1.17+(j*5+k*11)%19*.128)
            p.floor(planks[(j*7+k*13+(j*k)%7)%6],x+length*.5,y,.057,length-.007,.237)
            x+=length;k+=1
    p.step(0,0,22.58,34.58,.062)
    boundary(p,0,0,15.,28.)
    p.floor(court,0,0,.071,15.,.051)
    p.floor(line,0,0,.078,15.,.051)
    curve(p,0,0,1.80)
    p.cyl(navy,0,0,.081,1.66,.008,36)
    p.ring(teal,0,0,.088,1.59,.054,.006,36,False)
    # Two-tone wave motif, drawn flat in the centre circle.
    for j in (-1,0,1):
        for k in range(18):
            x=(k-9)*.121
            def wave(t):return j*.382+.21*sin(3.15*t)
            stripe(p,x,wave(x),x+.121,wave(x+.121),.166,.097,white if j==0 else teal)
    for s in (1,-1):
        q=p.place(angle=pi if s<0 else 0.)
        q.floor(court,0,11.10,.067,4.9,5.80)
        boundary(q,0,11.1,4.90,5.8)
        curve(q,0,8.2,1.8)
        curve(q,0,12.425,1.30,pi,TAU,n=34)
        t=math.acos(6.60/6.75)
        curve(q,0,12.425,6.75,pi+t,TAU-t,n=76)
        for side in (-1,1):
            for v in (9.68,10.53,11.38,12.23):
                q.floor(line,2.522*side,v,.079,.146,.053)
            stripe(q,side*6.60,12.425-math.sin(t)*6.75,side*6.60,14.)
            stripe(q,side*1.30,12.425,side*1.30,12.80)
        hoop(q)
    for s in (-1,1):
        q=p.place(x=s*12.69,angle=-s*pi/2)
        boundary(q,0,0,28.,1.63,.07,.07,accent)
        for j in range(9):q.floor(teal,j*1.42-5.68,0,.067,.89,.178)
        for g in (-1,1):
            bench=q.place(x=g*9.93,y=.214)
            bench.box(pearl,0,0,.479,4.68,.481,.089,bottom=True)
            for x in span(7,.64):
                bench.box(accent,x,.23,.51,.537,.116,.43,bottom=True)
                bench.box(blue,x,0,.55,.537,.498,.07,bottom=True)
            for x in span(3,2.12):bench.box(ink,x,0,.047,.129,.47,.44)
            overhead(bench,0,.041,4.69,.57,.03,1.)
        if s<0:
            q.box(navy,0,-.07,.062,6.69,.99,.931)
            q.box(alum,0,-.07,.991,6.82,1.04,.056,bottom=True)
            q.text(white,'南京信息工程大学',0,-.591,.561,.471,.448,.678,bold)
            for u in span(3,1.82):
                q.box(ink,u,.245,1.046,.17,.14,.24)
                q.box(charcoal,u,.13,1.19,.55,.052,.359,bottom=True)
                q.panel(glass[1],u,.094,1.22,.502,.314)
            overhead(q,0,-.07,6.82,1.05,0,1.16)
basketball()

def gallery():
    # Five seating blocks spell NUIST. A flight beside every block connects
    # the playing floor to the rear spectator walkway without teleporting.
    stencil=[
        ['10001','11001','11001','10101','10011','10011','10001'],
        ['10001','10001','10001','10001','10001','10001','01110'],
        ['11111','00100','00100','00100','00100','00100','11111'],
        ['01111','10000','10000','01110','00001','00001','11110'],
        ['11111','00100','00100','00100','00100','00100','00100']]
    for s in (-1,1):
        p=m.place(x=s*14.8,y=CY,angle=-s*pi*.5)
        for j,x in enumerate(span(5,8.1)):
            for k in range(12):
                a=G+(k+1)*.48;y=.45+.9*k
                p.box(stone,x,y,G-.033,6.28,.902,a-G+.031)
                p.box(ink,x,y-.281,a+.28,6.07,.231,.111,bottom=True)
                p.box(blue,x,y-.464,a-.332,6.28,.041,.25)
                for t,v in enumerate(span(11,.544,x)):
                    # Folded seat pan and a tilted, chamfered back shell.
                    c=seats[3] if 2<=k<=8 and t<10 and stencil[j][8-k][t//2]=='1' else seats[1 if k<=1 else 0 if k<9 else 2]
                    u,w=v-.233,v+.233;h=a+.407
                    p.face(c,(u,y-.322,h),(w,y-.322,h),(w,y+.121,h+.024),(u,y+.121,h+.024))
                    p.face(c,(u,y-.32,h-.084),(w,y-.32,h-.084),(w,y-.322,h),(u,y-.322,h))
                    pts=[(u,y+.109,h+.012),(w,y+.109,h+.012),(w,y+.183,h+.431),(w-.05,y+.19,h+.49),(u+.05,y+.19,h+.49),(u,y+.183,h+.431)]
                    p.face(c,*pts)
                    p.face(c,*reversed(pts))
                    p.face(ink,(v-.064,y-.164,a),(v+.064,y-.164,a),(v+.064,y-.164,h),(v-.064,y-.164,h))
            overhead(p,x,5.4,6.28,10.8,0.,.055+12*.48+.91)
            p.box(navy,x,-.14,.044,6.29,.25,.929)
            p.box(accent,x,-.14,.96,6.29,.29,.05)
            p.text(white,'N U I S T',x,-.275,.554,.311,.384,.494,'arialbd.ttf')
        for x in span(6,8.1):
            stair_run(p,x,0,1.82,.30,G,.16,36,outdoor=False)
        top=G+12*.48
        p.box(floor,0,12.28,0.,42.31,2.96,top-.006)
        p.step(0,12.28,42.31,2.974,top)
        guard(p,(-21.11,13.71,top),(21.11,13.71,top))
        for t in (-1,1):
            guard(p,(21.087*t,10.8,top),(21.087*t,13.74,top))
            for k in range(12):
                v=k*.90+.45
                p.box(blue,21.126*t,v,G-.016,.184,.904,(k+1)*.48+.21)
                overhead(p,21.126*t,v,.182,.90,0.,(k+1)*.48+.37)
            rail(p,(21.12*t,0,G+.073),(21.12*t,10.8,top+.087))
        for x in span(5,8.1):
            p.box(navy,x,12.42,9.09,6.97,.18,1.43,bottom=True)
            p.text(white,('A' if s>0 else 'B')+'0'+str(span(5,8.1).index(x)+1),x,12.314,9.8,.564,.791,.773,'arialbd.ttf')
            for v in (x-2.96,x+2.96):
                p.tube(cable,(v,12.42,10.51),(v,12.42,roof1(CY-s*v)-.52),.043,5)
gallery()


def scoreboard():
    q=m.place(y=16.51)
    q.box(ink,0,0,5.91,15.36,.73,7.52,bottom=True)
    q.panel(navy,0,-.383,6.12,14.93,7.06)
    q.panel(blue,0,-.395,11.53,14.78,1.53)
    q.text(white,'南京信息工程大学',0,-.424,12.31,.852,.82,1.038,bold)
    q.panel(ink,0,-.399,6.31,14.52,4.97)
    q.text(lamp,'10:00',0,-.428,9.69,.69,1.25,.89,'consolab.ttf')
    q.text(white,'第 1 节',0,-.427,7.65,.51,.56,.714,bold)
    for s in (-1,1):
        x=s*4.91
        q.panel(court if s<0 else maroon,x,-.426,9.69,4.21,1.41)
        q.text(white,'主 队' if s<0 else '客 队',x,-.439,10.37,.718,.87,.884,bold)
        q.text(warm,'00',x,-.437,8.09,1.21,1.94,1.44,'consolab.ttf')
        for i in range(5):q.panel(shade,x-1.48+.74*i,-.439,6.55,.52,.127)
        q.box(charcoal,s*6.81,.16,4.26,.28,.47,11.85)
        for k in range(3):
            u=s*(12.72+6.37*k)
            q.box([blue,accent,maroon][k],u,.09,5.14,4.67,.15,8.38,bottom=True)
            q.text(white,['团','拼','超'][k] if s<0 else ['求','奋','笃'][k],u,-.01,11.38,1.61,1.67,None,bold)
            q.text(white,['结','搏','越'][k] if s<0 else ['是','进','行'][k],u,-.01,8.87,1.61,1.67,None,bold)
            q.text(white,'NUIST',u,-.01,6.11,.38,.465,.537,'arialbd.ttf')
    overhead(q,0,0,15.36,.73,5.91,13.46)
    for y in (-32.95,10.16):
        for x in (-32.,-18.,-6.,6.,18.,32.):
            m.box(shade,x,y,12.91,.58,.66,1.23,bottom=True)
            m.tube(cable,(x,y,14.16),(x,y,roof1(y)-.37),.041,6)
            m.cyl(lamp,x,y,12.76,.35,.164,8,.52)
scoreboard()

def badminton():
    a=mat('Practice green','318576')
    b=mat('Training perimeter','186258')
    for j,x in enumerate(span(6,9.44)):
        q=m.place(x,45.)
        q.floor(b,0,0,.049,9.39,20.22)
        q.floor(a,0,0,.053,7.83,16.37)
        boundary(q,0,0,6.1,13.4,.041,.057)
        boundary(q,0,0,5.18,13.4,.041,.057)
        for s in (-1,1):
            for y in (1.98,5.94):q.floor(line,0,y*s,.06,6.1,.04)
            q.floor(line,0,s*4.34,.059,.04,4.72)
            u=s*3.134
            q.box(navy,u,0,G,.23,.45,.111)
            q.cyl(warm,u,0,G,.033,1.55,7,cap=False)
            overhead(q,u,0,.2,.412,0,1.63)
        # String mesh leaves real gaps between the individual strands.
        for k in range(12):
            h=.801+k*.071
            q.tube(ink,(-3.134,0,h),(3.134,0,h),.008,3)
        for k in range(77):
            u=-3.11+6.22*k/76.
            q.cyl(ink,u,0,.811,.006,.784,3,cap=False)
        q.box(white,0,0,1.541,6.29,.045,.075,bottom=True)
        overhead(q,0,0,6.23,.042,.801,1.61)
        q.box(navy,0,10.4,4.37,2.12,.154,1.38,bottom=True)
        q.text(white,'0'+str(j+1),0,10.303,5.05,.506,.721,.64,'arialbd.ttf')
        for u in (-.83,.83):q.tube(cable,(u,10.4,5.75),(u,10.4,roof2(55.4)-.61),.029,5)
        for y in (-11.34,11.34):
            q.box(timber,0,y,.478,4.37,.46,.105,bottom=True)
            q.box(ink,0,y,.402,4.29,.41,.08,bottom=True)
            for v in (-1.8,1.8):q.box(ink,v,y,0,.15,.41,.41)
            overhead(q,0,y,4.37,.46,0,.59)
    # Leave the entire middle aisle open from north door to link.
    for s in (-1,1):
        p=m.place(x=s*32.,y=32.1,angle=pi)
        for k,x in enumerate(span(8,.75)):
            p.box(blue if k%2==0 else accent,x,0,.099,.733,.57,2.12)
            p.panel(white,x-.19,-.293,1.74,.19,.09)
            p.box(alum,x+.21,-.301,.93,.035,.052,.23)
            for y in (.29,.41,.53):p.panel(ink,x,-.293,y,.53,.043)
        overhead(p,0,0,6.,.58,0,2.26)
badminton()

if __name__=='__main__':
    m.export()
