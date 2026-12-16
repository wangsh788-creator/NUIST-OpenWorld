"""Public approach details for the east gym, main track, library and old gate.

Dimensions follow the existing generated meshes. These are visual finish only:
no new collision, routes, barriers, ground heights, labels or roof outlines.
Local x points right, d towards the viewer, h up, in metres.
"""
from math import atan2, cos, sin, pi, radians, tau, hypot
from random import Random
from street_detail import Face, centres, treads

NAVY = 0x214962
CYAN = 0x4599A7
PEARL = 0xD2D4CF
STAINLESS = 0x94A8AD
SLATE = 0x56656B
BRONZE = 0xB79B69


def stroke(g, d, a, b, width, col):
    """A flat tapered ribbon on a vertical plane."""
    x,z = a
    u,v = b
    size = hypot(u-x,v-z)
    nx,nz = (z-v)/size*.5,(u-x)/size*.5
    w,t = width if isinstance(width,tuple) else (width,width)
    g.quad((x-nx*w,d,z-nz*w),(u-nx*t,d,v-nz*t),
           (u+nx*t,d,v+nz*t),(x+nx*w,d,z+nz*w),col)


def disc(g, d, x, z, r, col, rim=0, aspect=1., angle=0., n=20):
    def p(i,rad):
        a = i*tau/n
        u,v = rad*cos(a),rad*sin(a)*aspect
        return x+u*cos(angle)-v*sin(angle),d,z+u*sin(angle)+v*cos(angle)
    for i in range(n):
        a,b = p(i,r),p(i+1,r)
        if rim:
            g.quad(a,b,p(i+1,r-rim),p(i,r-rim),col)
        else:
            g.mesh('solid').tri(g.p(x,d,z),g.p(*a),g.p(*b),col)


def sport_relief(g, badminton):
    """Two original sports pictograms on the blank stone piers between doors."""
    h = 6.342
    g.box(0,.417,h-1.187,2.408,.089,2.374,0x8CA2A6,'metal')
    g.panel(0,.467,h-1.148,2.337,2.296,0xCED3D0,upper=0xE3E4DB)
    g.panel(0,.474,h-1.102,2.324,.051,CYAN)
    disc(g,.476,0,h+.014,1.01,0x92B1B6,.021,n=40)
    def line(a,b,w,col=NAVY,layer=.492):
        stroke(g,layer,(a[0],h+a[1]),(b[0],h+b[1]),w,col)
    if badminton:
        # A forehand in extension and a small, inclined oval racket.
        disc(g,.492,.127,h+.442,.127,NAVY,n=14)
        line((.014,.28),(-.247,-.146),(.228,.159))
        line((-.039,.227),(-.382,.123),(.103,.072))
        line((-.38,.122),(-.625,.235),(.083,.041))
        line((.038,.226),(.396,.177),(.117,.081))
        line((.37,.177),(.556,.32),(.081,.057))
        line((.523,.291),(.708,.481),.035)
        disc(g,.495,.751,h+.521,.104,NAVY,.024,1.41,-.78,18)
        for j in (-1,0,1):
            k = .029*j
            line((.688+k,.458-k),(.814+k,.584-k),.009,NAVY,.496)
            line((.711+k,.561+k),(.791+k,.481+k),.009,NAVY,.496)
        for x,z,r in ((.371,.181,.047),(-.379,.131,.044),(.191,-.201,.058),
                      (-.471,-.476,.046),(.239,-.582,.039),(-.202,-.131,.084)):
            disc(g,.494,x,h+z,r,NAVY,n=10)
        line((-.193,-.125),(.216,-.207),(.155,.123))
        line((.172,-.182),(.252,-.599),(.117,.063))
        line((.236,-.585),(.437,-.597),(.069,.029))
        line((-.199,-.127),(-.49,-.497),(.151,.077))
        line((-.466,-.482),(-.727,-.389),(.089,.043))
        line((.373,.642),(.525,.572),(.151,.031),CYAN)
        disc(g,.495,.532,h+.565,.039,NAVY,n=9)
    else:
        # Basketball lay-up. The gold ball and the adjacent seam are drawn here.
        disc(g,.492,-.063,h+.35,.128,NAVY,n=14)
        line((-.089,.203),(.108,-.233),(.231,.16))
        line((-.046,.178),(.231,.365),(.134,.077))
        line((.212,.341),(.274,.645),(.09,.052))
        line((-.112,.141),(-.445,.333),(.13,.082))
        line((-.412,.313),(-.422,.62),(.082,.054))
        line((.106,-.2),(.476,-.099),(.168,.134))
        line((.448,-.081),(.663,-.4),(.132,.065))
        line((.077,-.199),(-.069,-.582),(.159,.111))
        line((-.024,-.549),(-.436,-.537),(.105,.052))
        disc(g,.497,.262,h+.792,.157,0xD1893F)
        for x,z,r in ((-.423,.325,.044),(.222,.352,.048),(.459,-.094,.067),
                      (-.052,-.557,.061),(.094,-.196,.092)):
            disc(g,.494,x,h+z,r,NAVY,n=10)
        for i in range(4):
            for sign in (-1,1):
                def arc(j):
                    a = (j-2)*.5
                    return .262+sign*(.101-.063*(1-a*a)),.792+.112*a
                line(arc(i),arc(i+1),.012,0x8B592F,.503)
        line((.113,.792),(.411,.792),.013,0x8B592F,.502)
        line((.262,.639),(.262,.945),.012,0x8B592F,.502)
    for i in range(2):
        line((-.774+i*.047,-.047-i*.131),(-.453,-.024-i*.131),(.014,.059),CYAN)


def doormat(g, w, d, h, trim):
    """Level, flush threshold. It never increases a step's physical height."""
    g.tiletop(0,d,h,w,.68,SLATE)
    for x in centres(round(w/.121),.117):
        g.tiletop(x,d,h+.003,.04,.631,0x7B898A)
    for side in (-1,1):
        g.tiletop(0,d+side*.349,h+.002,w+.042,.025,trim,'metal')


def gym_portal(g, w, floor):
    side = min(w*.235,2.54)
    edge = w*.5-side
    for s in (-1,1):
        mid = s*(edge+side*.5)
        for dx in (-side*.25,side*.25):
            x = mid+dx
            g.panel(x,.152,floor+.202,side*.5-.094,.904,0x2A485B,'window',0x436073)
            g.panel(x,.152,floor+1.213,side*.5-.094,1.5,0x32566A,'window',0x6391A0)
            g.panel(x,.162,floor+1.258,side*.5-.141,.033,0xBBD2CE,'window')
        g.panel(mid,.195,floor+.073,side-.092,.057,SLATE,'metal')
        g.box(s*(edge+.093),.221,floor+.044,.064,.091,2.622,0xC3CDD1,'metal')
        g.panel(s*(edge+.092),.273,floor+.254,.052,1.907,CYAN,'metal')
        for h in (.862,1.421):
            g.box(mid-s*side*.312,.226,floor+h,.044,.113,.053,STAINLESS,'metal')
        g.panel(mid,.213,floor+2.576,side-.117,.075,CYAN,'metal')
    g.box(0,.207,floor+2.847,w-.033,.114,.081,SLATE,'metal')
    g.box(0,.23,floor+2.866,.292,.122,.071,NAVY,'metal')
    doormat(g,edge*2-.261,1.061,floor+.001,STAINLESS)


def bed(g, width, depth, ground, height, phase):
    top = ground+height
    for face,w,d in ((g,width,depth),(g.at(0,0,pi/2),depth,width),
                     (g.at(0,0,-pi/2),depth,width)):
        face.panel(0,d*.5+.007,top-.26,w-.037,.058,0x929690)
        face.panel(0,d*.5+.082,top-.127,w+.089,.024,0xA4A9A5)
        if d>2. or w>2.:
            for dx in centres(max(1,round(w/1.14)-1),1.083):
                face.panel(dx,d*.5+.01,ground+.075,.014,height-.35,0x9B9F9A)
    count = max(1,round(depth/.892))
    for i,v in enumerate(centres(count,(depth-.994)/max(1,count-1))):
        angle = phase+13.713*i
        pos = g.p(0,v,top+.018)
        g.pack.place('shrub',*pos, -g.angle + (pi if i%2 else 0),
                     width*.34,.422+.039*cos(angle),.391)


def gym_planting(g):
    # Repeat the landing offsets of sports.entry(). Original planters have
    # collision. Masked foliage remains entirely inside their granite rims.
    for s in (-1,1):
        for k in range(3):
            bed(g.at(28.33*s,104.-8.43*k),2.89,6.49,.055,.68,k)
            y = 80.82-6.24*k
            z = .055+1.44*k
            bed(g.at(s*7.18,y-2.67),1.96,2.84,z,1.76,k)
            if k<2:
                bed(g.at(s*7.18,y-5.31),1.96,1.71,z+.81,1.25,k+1)
            for i in range(3):
                bed(g.at(s*22.84,y-.87-i*1.68),1.79,1.64,z+.48*i,1.04,i)
            if k<2:
                bed(g.at(s*22.84,y-5.61),1.79,1.11,z+1.44,.91,k)


def gym(g):
    south = g.at(0,60)
    for s in (-1,1):
        sport_relief(south.at(7.245*s,0),s>0)
        for x in (s*7.245,s*20.644):
            width = 4.257 if abs(x)<10 else 2.084
            for h in (4.921,5.732,6.543,7.354,8.165):
                south.panel(x,.391,h,width,.023,0x89979C)
            south.panel(x,.394,4.775,width,.036,STAINLESS,'metal')
        for i in range(4):
            south.panel(s*(26.13+i*1.392),.795,.078,.026,16.31,0x9DA7AD)
        for x in (25.78,27.46,29.14,30.82):
            south.panel(s*x,.804,1.12,1.591,.461,SLATE,'metal')
            for j in range(4):
                south.panel(s*x,.816,1.147+.113*j,1.559,.043,STAINLESS,'metal')
    # Keep the side leaf details and all threshold strips out of the clear span.
    for centre in (-14.49,0,14.49):
        gym_portal(south.at(centre,0),10.2,4.375)
        for d,h in ((74.974,1.495),(68.734,2.935)):
            for k in range(3):
                g.tiletop(centre,d-.126*k,h+.001,10.11,.044,0xA39D8A)
        for x in centres(9,1.083):
            g.tiletop(centre+x,81.195,.055,1.063,.21,0x747B7C,'metal')
            for u in centres(8,.133):
                g.tiletop(centre+x+u,81.195,.058,.066,.139,0x394854,'metal')
    for x in centres(8,5.29):
        south.tiletop(x,1.786,8.304,5.094,2.61,0xA2ACAC,down=True)
        south.tiletop(x,4.517,8.302,5.094,.887,0x86959E,down=True)
        south.panel(x,5.411,8.374,5.248,.118,NAVY,'metal')
        south.panel(x,5.414,8.492,5.248,.031,CYAN,'metal')
    for s in (-1,1):
        for d in (23.,-45.):
            p = g.at(s*36.6,d,s*pi/2)
            gym_portal(p,7.2,.055)
            for x in (-4.25,4.25):
                p.panel(x,.704,.113,.407,.382,SLATE,'metal')
                p.panel(x,.707,.515,.411,.057,CYAN,'metal')
                p.panel(x,.704,3.491,.419,.243,0x718B95,'metal')
            # The access road passes closest to the training hall's east
            # apron. Stop short of the existing paint at all four side doors.
            for k in range(1,5):
                p.tiletop(0,1.357*k,.052,9.659,.022,0x908F8D)
            for x in (-3.49,-2.075,2.075,3.49):
                p.tiletop(x,2.828,.051,.032,5.51,0x8B8D87)
            p.tiletop(0,5.619,.051,9.647,.061,0x89908E)
    gym_portal(g.at(0,-63,pi),7.6,.055)
    gym_planting(g)


def track_gate(g):
    # Face the gate from the dormitory path. Leave its existing atlas sign
    # visible at d=.32 and the full ground-level passage open.
    for x in (-4.9,4.9):
        for face in (g,g.at(0,0,pi)):
            face.panel(x,.266,.105,.521,.537,SLATE,'metal')
            face.panel(x,.268,.653,.521,.054,STAINLESS,'metal')
            face.panel(x,.266,.742,.404,2.131,0xADBDBD)
            face.panel(x,.271,.768,.123,2.037,NAVY,'metal')
            for h in (1.928,2.116,2.304):
                stroke(face,.276,(x-.118,h),(x+.118,h+.098),.081,CYAN)
            face.panel(x,.267,2.915,.519,.416,NAVY,'metal')
            face.panel(x,.269,3.341,.518,.076,0xE2B067,'metal')
        for s in (-1,1):
            q = g.at(x+s*.265,0,s*pi*.5)
            q.panel(0,.004,.114,.506,.536,SLATE,'metal')
            q.panel(0,.004,2.912,.501,.431,NAVY,'metal')
        g.tiletop(x,0,.016,.842,1.03,0x9C9992)
    for x in centres(8,1.119):
        g.tiletop(x,0,3.455,1.089,.539,0x5C727D,'metal',True)
        g.tiletop(x,0,3.451,.649,.088,0xF0DFBA,'glow',True)
    # A strip of sports colours and brass timing marks flush with the paving.
    for sign in (-1,1):
        for x,w,col in ((3.817,.154,NAVY),(3.551,.058,0xB3946A)):
            g.tiletop(sign*x,2.685,.065,w,12.27,col)
        for k in range(13):
            w = .435 if k%4==0 else .244
            g.tiletop(sign*(3.488-w/2),8.366-k*.98,.068,w,.061,0xA38F6B)
        for k in range(3):
            d = 1.156+.423*k
            x = sign*2.622
            w = .414
            for s in (-1,1):
                a,b = sorted((x,x+s*w))
                da,db = (d,d+.213) if s>0 else (d+.213,d)
                g.quad((a,da+.094,.067),(b,db+.094,.067),
                       (b,db,.067),(a,da,.067),NAVY if k==0 else CYAN)


def track_stand(g):
    # Finish the real front of each riser. The marked access stairs retain
    # the full 1.48 m nosing width and the original height of every step.
    for i in range(7):
        u,h = -49.22-.911*i,.356+.303*i
        riser = g.at(u+.456,0,pi/2)
        for row in range(-7,8):
            x = row*9.8
            riser.panel(x,.002,h-.227,1.48,.074,0x747F7F)
            if i in (0,3,6):
                riser.panel(x,.004,h-.215,.415,.046,0xF0CF8A,'glow')
            for d in (-.114,-.314):
                riser.tiletop(x,d,h+.006,1.473,.032,0x858784)
        for bank in range(-7,7):
            x = (bank+.5)*9.8
            riser.panel(x,.003,h-.116,8.126,.049,
                        0x7B94A3 if bank not in (-1,0) else 0xBC925D)
    rear = g.at(-56.5,0,pi/2)
    for s in (-1,1):
        p = rear if s>0 else rear.at(0,0,pi)
        for i,x in enumerate(centres(42,3.31)):
            p.panel(x,.121,2.378,3.275,.778,0x8FA5AC if i%3 else 0x9FB1B4)
            p.panel(x,.128,3.167,3.268,.095,0x3E6379,'metal')
            if s<0:
                p.panel(x,.122,.201,3.281,.401,0x728892)
                p.panel(x,.124,1.449,3.294,.028,0x829499)
                p.panel(x,.123,2.301,3.294,.043,0x829499)
    # Stay inside the covered zone and below the existing corrugated roof.
    fascia = g.at(-48.82,0,pi/2)
    for x in centres(6,7.59):
        for d in (-5.962,-2.551):
            z = 6.659 if d < -4 else 6.817
            fascia.box(x,d,z,6.83,.331,.139,SLATE,'metal')
            fascia.tiletop(x,d,z-.004,6.227,.182,0xF1E4BE,'glow',True)
        if abs(x)>7.2:
            fascia.panel(x,.103,6.724,7.455,.247,0xCFD9D7,'metal')
            fascia.panel(x,.109,6.749,7.441,.041,NAVY,'metal')
    # Fill the underside of the existing cantilever with a light triangular
    # steel web. Every member remains in the covered part above the walk.
    for v in centres(7,7.59):
        steel = g.mesh('metal')
        for k in range(4):
            def node(j):
                distance = 2.615+.626*j
                z = 4.81+distance*2.04/5.16 if j%2==0 else 6.58+distance*.28/7.53
                return g.p(-56.+distance,v,z)
            steel.rod(node(k),node(k+1),.047,STAINLESS,sides=5,cap=False)
    for sign in (-1,1):
        for k in range(4):
            x = sign*(8.64+3.822*k)
            fascia.panel(x,.117,6.799,2.353,.135,0x3B5960,'metal')
            for j in range(3):
                fascia.panel(x,.123,6.807+.044*j,2.328,.022,STAINLESS,'metal')
    # Painted bands on each mast, plus an aluminium service panel.
    for s in (-1,1):
        for v in (-54.5,54.5):
            p = g.at(s*47.35,v,-s*pi/2)
            for k in range(12):
                a,b = k*tau/12,(k+1)*tau/12
                for z,h,col in ((.147,.347,SLATE),(.551,.126,0xE9C978),
                                (.732,.126,0x313F47)):
                    r = .2035
                    x,y = r*cos(a),-r*sin(a)
                    u,w = r*cos(b),-r*sin(b)
                    p.quad((x,y,z),(u,w,z),(u,w,z+h),(x,y,z+h),col,'metal')
            p.panel(0,.193,1.283,.181,.357,SLATE,'metal')
            p.panel(0,.198,1.311,.134,.294,STAINLESS,'metal')


def field_fence(g):
    # Existing rail end posts and two small coloured panels on the sections
    # flanking the entrance. Preserve the entire gap between v=16.75 and 30.5.
    for a,b in ((-61.,16.75),(30.5,60.)):
        n = round((b-a)/3)
        for k in range(n+1):
            post = g.at(55.2,a+(b-a)*k/n,pi/2)
            post.box(0,0,.079,.102,.118,.156,SLATE,'metal')
            if k in (0,n):
                post.panel(0,.059,.921,.092,.219,0xDBA150,'metal')
                post.panel(0,.059,1.168,.092,.047,0xE9DCC2,'metal')
            for z in (.24,.79,1.28):
                post.panel(0,.059,z-.046,.091,.089,STAINLESS,'metal')
        x = b-.5*(b-a)/n if a<0 else a+.5*(b-a)/n
        for side in (-1,1):
            p = g.at(55.2,x,side*pi/2)
            p.panel(0,.048,.287,2.63,.91,NAVY,upper=0x316681)
            for sign in (-1,1):
                p.panel(sign*1.276,.051,.296,.031,.884,PEARL)
            for k in range(4):
                stroke(p,.052,(-1.128,.431+.129*k),(-.089,.519+.129*k),
                       (.008,.052),0x64AFAF)
            disc(p,.055,.495,1.029,.061,PEARL,n=12)
            for h,j,w in [((.466,.937),(.246,.72),.106),
                          ((.394,.905),(.681,.802),.046),
                          ((.679,.807),(.823,.906),.038),
                          ((.453,.918),(.238,.974),.052),
                          ((.261,.978),(.057,.847),.036),
                          ((.264,.739),(.59,.679),.072),
                          ((.58,.699),(.671,.392),.057),
                          ((.267,.731),(.069,.496),.061),
                          ((.084,.501),(-.194,.567),.048)]:
                stroke(p,.056,h,j,w,0xEADFC0)
            p.panel(0,.049,.298,2.591,.039,0xDBA150)


def stand_backdrop(pack):
    """Shallow relief on the existing eastern face of Jianshanyuan by the stand.

    Its shipped dorm UV interval is .5..6.5 by 0..2 on the 4 x 3 bay atlas.
    Keep all finishes above the ground-floor circulation and below the coping.
    """
    x0,z0,x1,z1 = -2588.19,615.,-2576.14,700.92
    width = hypot(x1-x0,z1-z0)
    pitch = width/24
    g = Face(pack,(x0+x1)*.5,(z0+z1)*.5,pi*.5+atan2(x1-x0,z1-z0),(x1,z1))
    for j in range(5):
        h = 3.16+j*3.28
        g.box(0,.084,h-.098,width-.116,.197,.146,0xCCC9C1)
        g.panel(0,.188,h-.039,width-.142,.058,0xE1DED3)
        g.panel(0,.015,h-.169,width-.217,.063,0x888782)
        g.box(0,.074,h+1.246,width-.299,.102,.063,0x4B5659)
    for x in centres(23,pitch):
        g.box(x,.051,3.119,.175,.118,15.969,0xD6D4C9)
        g.panel(x,.118,3.126,.103,15.942,0xE3E2D8)
    for i,x in enumerate(centres(24,pitch)):
        for k in range(1,6):
            h = 3.28*k-.12
            g.panel(x,.039,h+.382,pitch-.354,.067,0xA6A49E)
            if (i+2*k)%5==0:
                # Aluminium air conditioner grille at the atlas compressor.
                u = x-pitch*.242
                g.box(u,.074,h+.514,.722,.166,.573,0xC7CBC9)
                for l in range(5):
                    g.panel(u,.162,h+.568+.101*l,.606,.041,0x74848B)


def library_door(g, width, h0, height):
    # The game mounts a dynamic door label between h=2.855 and 3.50 over the
    # central pair. Keep this rectangle completely free, even at the north door.
    span = width/6
    for k,x in enumerate(centres(6,span)):
        w = span-.118
        floor = h0+.223
        g.panel(x,.047,floor,w,1.851,0x214351,'window',0x456773)
        if k not in (2,3):
            g.panel(x,.052,h0+2.137,w,height*.719-2.137,0x456773,'window',0x304F59)
        # Two thin etched lines and a repeating hooked border recall the
        # geometric bronze fret on the ding in the south court.
        g.panel(x,.064,h0+1.107,w-.023,.135,0x91A4A2,'window')
        g.panel(x,.067,h0+1.283,w-.048,.028,BRONZE,'metal')
        for dx in centres(4,.263):
            mid = x+dx
            for s in (-1,1):
                g.panel(mid+.042*s,.073,h0+1.163,.063,.021,0xC5C5AF,'metal')
                g.panel(mid+.076*s,.073,h0+1.143,.017,.065,0xC5C5AF,'metal')
        g.panel(x,.056,h0+.082,w,.064,BRONZE,'metal')
        g.panel(x,.058,h0+.154,w,.029,STAINLESS,'metal')
    for sign in (-1,1):
        for h in (h0+.91,h0+1.499):
            g.box(.175*sign,.114,h,.083,.107,.074,BRONZE,'metal')
        g.panel(sign*.175,.221,h0+.947,.023,.556,0xCCB47F,'metal')
        g.box(sign*1.352,.096,h0+.087,.069,.079,height-.173,0xA79875,'metal')
    # The short north flight has no landing for a grille.
    if height>3.7:
        doormat(g,4.938,.902,.688,BRONZE)


def library(g):
    library_door(g.at(0,18.049),8.12,.697,3.84)
    library_door(g.at(0,-22.61,pi),8.15,.679,3.4)
    # Ashlar joints in the granite on the existing 68.3 cm high forecourt.
    for x in centres(19,1.934):
        g.tiletop(x,25.95,.687,.016,16.637,0xACA99F)
    for d in centres(11,1.44):
        g.tiletop(0,25.94+d,.688,39.048,.023,0xAFAFA8)
    for s in (-1,1):
        for x in (2.642,4.724):
            g.tiletop(s*x,27.438,.692,.098,13.228,0x8A8981)
            g.tiletop(s*(x+.092),27.438,.693,.037,13.219,0xB89A63,'metal')
        # An original key-fret design in the corner of each floor band.
        for d in (23.421,32.415):
            for i in range(3):
                x = s*(2.827+i*.543)
                g.tiletop(x+s*.186,d,.694,.426,.052,0x887756)
                g.tiletop(x+s*.372,d-.176,.694,.053,.343,0x887756)
                g.tiletop(x+s*.256,d-.354,.694,.282,.049,0x887756)
                g.tiletop(x+s*.142,d-.235,.694,.053,.233,0x887756)
        # Shallow shadow lines on the existing lower spandrels of the portico.
        for x in (6.145,10.21,14.274):
            for h in (4.84,8.248,12.125):
                g.panel(s*x,18.013,h,2.715,.042,0x878880)
    treads(g.at(0,34.29),38.944,2.89,.683,5,32)
    treads(g.at(0,-22.27,pi),16.403,2.61,.681,5,12)


def gate(g):
    """Warm ceramic variations, joints and rain marks on the former south gate."""
    for s in (-1,1):
        block = g.at(s*9.58,0)
        front,back = block.at(0,2.901),block.at(0,-2.901,pi)
        for face in (front,back):
            face.panel(0,.018,.105,5.719,.321,0xA89580,upper=0xBFAE95)
            for x in centres(7,.791):
                face.panel(x,.025,.109,.015,.313,0x8F806F)
        # Pick individual ceramic tiles between the actual 54 x 94 mortar
        # lines on the south face. Keep the mottling small and close in value.
        rand = Random(219+s)
        dx,dz = 5.70/54,7.268/94
        for row in range(1,94):
            z = .498+dz*row
            for k in rand.sample(range(1,54),3):
                x = (k-27)*dx
                c = rand.choice((0x996049,0x89523B,0x935941,0x9D6348,0x804E3C))
                front.panel(x,.026,z-.031,.094,.062,c)
        for row in range(1,94):
            back.panel(0,.015,.498+row*dz,5.684,.008,0x804D39)
        for x in centres(54,dx):
            back.panel(x,.016,.511,.007,7.233,0x83503D)
        # Keep the existing black lettering and the full gold motto in front.
        for i in range(11):
            x = -2.458+i*.483
            drop = .179+.269*(1+sin(i*12.91+s*2.29))
            front.panel(x,.037,7.741-drop,.073+.044*sin(i*2.53),drop,
                        0x935B43,upper=0x72422F)
        for face in (g,g.at(0,0,pi)):
            x = s*12.613
            for h in (.483,1.335,2.187,3.039,3.891,4.743,5.595,6.447,7.299):
                face.panel(x,3.961,h,.859,.016,0xBBAC97)
            face.panel(x+s*.299,3.962,.387,.041,7.342,0xD7C7AE)
            face.panel(x,3.978,.122,.888,.133,0xA18E76)
    # Slender water streaks in the stone lintel. They end inside the original
    # letter depth and cannot replace any faces of the inscription.
    for i,x in enumerate(centres(27,.468)):
        h = .263+.471*(1+cos(i*7.78))
        g.panel(x,2.969,7.833-h,.044+.019*sin(i*3.91),h,0xA5A299,upper=0x888982)
    for s in (-1,1):
        face = g if s==1 else g.at(0,0,pi)
        for x in centres(20,1.268):
            face.panel(x,3.975,7.834,.014,.702,0xBEAE95)
        face.panel(0,3.976,8.497,25.985,.034,0xC7BAA5)
    for x in (-3.216,3.216):
        for d in (-2.585,2.396):
            for i in range(4):
                pier = g.at(x,d,pi*.5*i)
                depth = .429 if i%2==0 else .396
                for j in range(1,8):
                    pier.panel(0,depth,.376+.643*j,.748,.018,0x938975)
                pier.panel(0,depth,5.618,.754,.052,0x928773)
    booth = g.at(6.689,.075,-pi/2)
    for x in (.297,1.415):
        booth.panel(x,.141,.355,1.013,1.547,0x284556,'window',0x50696C)
        booth.panel(x,.149,1.189,.993,.064,0x9FB7B5,'window')
        booth.panel(x,.149,1.285,.993,.013,0xB6C7BB,'window')
    for k in range(6):
        booth.panel(-2.401,.149,.913+.073*k,.334,.032,0x514F4B,'metal')
    booth.panel(-2.401,.157,1.498,.274,.132,0x326060,'window')
    for x in (-4.845,0,4.845):
        for dx in (-.71,-.448,.448,.71):
            g.tiletop(x+dx,0,7.668,.021,3.954,0xA49A85,down=True)
        g.tiletop(x,-.025,7.663,.449,1.394,0x756D5D,'metal',True)


def bake(pack):
    gym(Face(pack,-1331.74,-5.35,radians(8.53)))
    track = Face(pack,-2514.71,644.74,.133)
    track_gate(track.at(58,23.5,pi/2))
    track_stand(track)
    field_fence(track)
    stand_backdrop(pack)
    library(Face(pack,-2386.63,381.03,radians(6.953)))
    gate(Face(pack,-1885.576,393.448,radians(7.47)))
