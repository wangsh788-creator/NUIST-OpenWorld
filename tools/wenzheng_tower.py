"""Residential skyline west of the Wenzheng lawn, seen past the staff dining hall.

Dimensions are estimates from the eastern gable and a parallax-corrected roof
outline. The rear elevation is inferred. Keep this unlabelled background
building out of the numbered map, interaction and saved building arrays.
"""
from math import atan2, pi
from shapely.geometry import Point

from street_detail import Face
from geometry import tint
import central_detail as detail

EAST = (-2141.,233.)
ANGLE = atan2(10.,71.)
HALF, DEPTH = 35.85, 7.39
GAP = 6.18
BANK = (2*HALF-3*GAP)/4
STOREYS, PITCH, START = 18, 3., .60
ROOF = START+PITCH*STOREYS
BASE, DADO, CROWN = START+2*PITCH, START+16*PITCH, ROOF+.68
STONE, LIGHT, RIM = 0xbcb19e, 0xd1c6b5, 0x9d9486
SHALE, IRON, TRIM = 0x736f6c, 0x303c44, 0x4c565b
# Use a single existing central campus material and the original window batch.
TONES = (detail.DARK, detail.BLUED, detail.TAUPE, detail.FOREST, detail.BLUED)


def frame(pack):
    ref = Face(pack,*EAST,ANGLE)
    return ref.at(-HALF,0)


def _window(f,u,d,y,w,h,seed,n=2):
    """Grouped apartment casements. Whole quads are required for evening lights."""
    colour = (0x48565e,0x45575d,0x526469,0x8b8c87)[seed%4]
    f.panel(u,d+.009,y-.04,w+.116,h+.088,0x564f4c,upper=0x2c302f)
    f.panel(u,d+.022,y,w,h,IRON)
    detail.part(f,u,d+.032,y+.035,w-.079,h-.068,TONES[seed%len(TONES)],0xd6d5d3)
    # The curtains behind a few sashes stay shut. Neighbours are lit separately.
    if seed%5!=2:
        width = (w-.094)/n
        x = u+(seed%n-(n-1)/2)*width
        f.panel(x,d+.04,y+.057,width-.054,h-.114,tint(colour,.72),'window',colour)
    for i in range(1,n):
        f.panel(u+(i/n-.5)*w,d+.052,y,.05,h,IRON)
    if n==1 or seed%4==0:
        f.panel(u,d+.056,y+.297*h,w,.049,TRIM)
    f.box(u,d+.079,y-.101,w+.198,.205,.088,STONE)
    f.panel(u,d+.027,y-.192,w+.133,.092,0x716d68,upper=0x605c58)


def _courses(f,l,r,d=0.):
    """Grey stone at the first two levels, warm render on the main wall."""
    for low,top,slot,col in [(.012,BASE-.15,detail.CONCRETE,0x999593),
                             (BASE-.15,DADO,detail.LIME,0xe0dcd5),
                             (DADO,CROWN,detail.CREAM,0xf1eee6)]:
        detail.render_wall(f,l,r,d+.007,low,top,slot,col,span=7.1,split=5.86)


def _edge(f,l,r,d,depth,y,h,col):
    f.box((l+r)/2,d+depth/2-.034,y,r-l,depth+.068,h,col)


def _cornice(f,l,r,d=0.):
    """Alternating drip ledges, shadow grooves and a projecting parapet cap."""
    for y,h,depth,col in [(BASE-.477,.142,.237,RIM),(BASE-.335,.295,.327,SHALE),
                          (BASE-.048,.115,.432,STONE),(DADO-.245,.18,.186,LIGHT),
                          (DADO-.074,.111,.299,RIM),(DADO+.039,.106,.346,LIGHT),
                          (ROOF-.448,.115,.261,RIM),(ROOF-.318,.121,.328,LIGHT),
                          (ROOF-.147,.258,.394,STONE),(ROOF+.106,.095,.493,LIGHT),
                          (CROWN-.13,.154,.315,RIM)]:
        _edge(f,l-depth*.28,r+depth*.28,d,depth,y,h,col)


def _gable(f):
    # The two uneven stacks facing the statue are visible even from 120 m.
    w = DEPTH
    _courses(f,-w,w)
    centre = 1.405
    for x in (-w+.59,w-.59):
        f.box(x,.044,.024,1.181,.223,CROWN-.081,STONE)
        f.box(x,.102,.039,1.237,.304,BASE-.091,SHALE)
        f.box(x,.155,CROWN-.043,2.142,.437,.107,LIGHT)
    for x in (centre-1.932,centre+1.932):
        f.box(x,.219,.021,1.083,.49,CROWN-.026,STONE)
        f.box(x,.264,.027,1.123,.583,BASE-.112,SHALE)
        f.panel(x,.473,BASE,.965,CROWN-BASE,0xc2b9ae,upper=0xd6cbba)
    f.box(centre,.208,.039,2.871,.417,CROWN-.05,LIGHT)
    for y,h in [(.037,1.17),(START+2.476,PITCH-1.923)]:
        f.panel(centre,.427,y,2.836,h,SHALE)
    for row in range(STOREYS):
        y = START+row*PITCH
        _window(f,centre,.419,y+.714,2.702,1.711,19*row+7,3)
        _window(f,-1.977,.014,y+.614,.72,1.432,13*row+6,1)
        f.box(-1.977,.068,y+2.101,.931,.174,.09,RIM)
        f.box(centre,.493,y+2.476,2.887,.159,.088,RIM)
        if row and row<16:
            for x in (centre-1.918,centre+1.918):
                f.panel(x,.484,y,1.052,.034,0x847f76)
        for k in range(5):
            b = y+k*.597
            if BASE-.5<b<DADO or DADO+.16<b<ROOF-.31:
                f.panel(-4.509,.027,b,3.341,.028,0x948d83)
                f.panel(5.061,.027,b,2.223,.028,0x948d83)
    _cornice(f,-w,w,.087)
    _cornice(f,centre-2.541,centre+2.541,.478)
    for side in (-1,1):
        x = side*(w-1.03)
        f.box(x,.073,CROWN-.073,2.266,.464,.288,RIM)
        f.box(x,.12,CROWN+.209,2.381,.533,.096,LIGHT)


def _south(f):
    # Four bright projecting banks separated by three narrower shaded bays.
    gap, width = GAP,BANK
    for j in range(4):
        a = -HALF+j*(width+gap)
        b = a+width
        _courses(f,a,b)
        _cornice(f,a,b)
        for x in (a+.331,b-.331):
            f.box(x,.029,.021,.663,.285,CROWN-.041,STONE)
            f.box(x,.052,.024,.697,.303,BASE-.081,SHALE)
        for k in range(4):
            u = a+.259+(k+.5)*(width-.518)/4
            for row in range(STOREYS):
                y = START+row*PITCH
                _window(f,u,.014,y+.709,2.28 if k in (0,3) else 2.057,1.763,
                        j*19+k*37+row*13,3 if k in (0,3) else 2)
                if row>=2:
                    f.panel(u,.036,y+.141,2.062,.413,0xcac0af,upper=0xd4cbba)
        f.box((a+b)/2,-.615,ROOF-.046,width,1.242,.145,RIM)
        f.box((a+b)/2,.027,CROWN-.16,width+.16,.452,.303,STONE)
        f.box((a+b)/2,.094,CROWN+.128,width+.287,.561,.086,LIGHT)
        if j==3:continue
        g = f.at(b+gap/2,-1.233)
        _courses(g,-gap/2,gap/2)
        for side in (-1,1):
            _courses(g.at(side*gap/2,.617,-side*pi/2),-.618,.618)
        for row in range(STOREYS):
            y = START+row*PITCH
            _window(g,0,.029,y+.486,4.743,2.062,11*j+row+1,4)
            g.box(0,.537,y+.034,gap,.988,.147,RIM)
            g.panel(0,1.034,y+.097,gap,.072,LIGHT)
            if row>0:
                g.panel(0,.833,y+.178,5.252,.847,0x405461,'glass')
                g.panel(0,.847,y+1.021,5.364,.059,TRIM)
                for x in (-2.593,-1.312,0,1.312,2.593):
                    g.panel(x,.845,y+.158,.047,.908,IRON)
        for y in (BASE,DADO,ROOF):
            g.box(0,.481,y-.221,gap,.983,.247,RIM)
        g.box(0,.505,ROOF-.027,gap,1.045,.742,STONE)
        _cornice(g,-gap/2,gap/2,.933)


def _rear(f):
    # The north/service side is inferred from the paired roof cores.
    _courses(f,-HALF,HALF)
    _cornice(f,-HALF,HALF)
    for j in range(4):
        x = (j-1.5)*HALF/2
        f.box(x,.485,.022,4.377,1.038,CROWN-.069,STONE)
        f.box(x,.482,.031,4.412,1.109,BASE-.083,SHALE)
        _cornice(f,x-2.188,x+2.188,1.029)
        for k in (-2,-1,1,2):
            u = x+k*3.427
            for row in range(STOREYS):
                _window(f,u,.014,START+row*PITCH+.867,1.692,1.46,
                        73*j+13*k+7*row)
        for row in range(1,STOREYS):
            y = START+row*PITCH
            _window(f,x,1.055,y+.473,1.806,2.051,17*j+row,2)
            detail.part(f,x-1.545,1.057,y+.583,.763,1.711,detail.SHADE)
        detail.part(f,x,1.051,.127,3.16,2.977,detail.DARK)
        for s in (-1,1):
            f.box(x+s*1.369,1.142,.053,.253,.312,3.135,TRIM)
            f.box(x+s*.105,1.081,1.09,.046,.092,1.,LIGHT)
        f.box(x,1.146,.068,.082,.112,3.073,IRON)
        f.box(x,1.725,3.198,3.927,1.573,.259,RIM)
        f.tiletop(x,1.917,3.192,.86,.195,0xffe2b3,'glow',down=True)


def _roof(f):
    f.tiletop(0,-.62,ROOF+.016,HALF*2,DEPTH*2-1.235,0x9b9a91)
    for sign in (-1,1):
        f.box(sign*(HALF-.127),-.615,ROOF,.255,DEPTH*2-1.228,.709,STONE)
        f.box(0,sign*(DEPTH-.747)-.616,ROOF,2*HALF,.26,.652,STONE)
    for j in range(4):
        x = (j-1.5)*HALF/2
        f.box(x,-3.973,ROOF,4.021,4.154,.941,RIM)
        f.box(x,-3.973,ROOF+.935,4.237,4.399,.147,LIGHT)
        for side in (-1,1):
            detail.part(f,x+side*.917,-1.887,ROOF+.174,1.296,.55,detail.SHADE)
        for k in (-1,1):
            f.mesh('metal').rod(f.p(x+k*3.089,-4.769,ROOF),f.p(x+k*3.089,-4.769,ROOF+.733),
                                .134,0x78746c,sides=7)


def _contacts(f,data):
    # Keep genuine full-height recesses under each balcony. The service
    # entrance canopies are passable underneath, with their own upper contacts.
    detail.block(data,detail.shape(f,-HALF-.217,HALF+.217,-DEPTH-.237,DEPTH-1.164),CROWN)
    for side in (-1,1):
        g = f.at(side*HALF,0,side*pi/2)
        detail.block(data,detail.shape(g,-1.13,3.936,.014,.588),CROWN)
    for j in range(4):
        a = -HALF+j*(BANK+GAP)
        detail.block(data,detail.shape(f,a,a+BANK,DEPTH-1.217,DEPTH+.199),CROWN+.217)
        x = (j-1.5)*HALF/2
        detail.block(data,detail.shape(f,x-2.222,x+2.222,-DEPTH-1.293,-DEPTH+.051),CROWN)
        detail.block(data,detail.shape(f,x-1.97,x+1.97,-DEPTH-2.539,-DEPTH-1.),3.462,3.174)
        if j!=3:
            left = a+BANK
            detail.block(data,detail.shape(f,left,left+GAP,DEPTH-1.212,DEPTH-.19),CROWN,.61)


def bake(pack,data,drive):
    f = frame(pack)
    body = detail.shape(f,-HALF-.917,HALF+.917,-DEPTH-2.566,DEPTH+.591)
    if body.distance(drive)<.877:
        raise ValueError('Check the residential tower setback')
    # Preserve the old contact IDs and move their LOD meshes in the same step.
    for source,dest in [((-2138.46,239.6),(-39.07,-5.28)),
                        ((-2145.28,242.11),(-39.07,4.25))]:
        detail.transplant(pack,data,source,detail.xy(f,*dest))
    planting = body.buffer(.703)
    for row in pack.instances.get('shrub',()):
        if planting.contains(Point(row[0],row[2])):
            row[0],row[2] = [round(v,3) for v in detail.xy(f,-23.+(row[0]%13),12.145+(row[2]%.947))]
    pavement = body.buffer(.82,join_style=2)
    f.mesh('paving').floor(pavement,.038,0xdad4c9,4.3)
    for sign in (-1,1):_gable(f.at(sign*HALF,0,sign*pi/2))
    _south(f.at(0,DEPTH))
    _rear(f.at(0,-DEPTH,pi))
    _roof(f)
    _contacts(f,data)
