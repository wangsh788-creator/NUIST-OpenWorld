"""Zhongyuan main athletics ground. Layout from the pin and aerials 02/45.

The southern part of the campus is +z. Local u points toward the dormitories,
v follows the parallel service streets. Keep the old multi-court site separately.
Dimensions, colours and the grandstand details are game-scale approximations.
"""
from math import sin, cos, pi, hypot, atan2
from shapely.geometry import Polygon, LineString
from shapely.ops import unary_union
from shapely import contains_xy, prepare
from campus import D, m, xz, pair, outline, po, sign, circle, block, rectangle

X, Z, YAW = -2514.71, 644.74, -.133
HALF, RADIUS, LANE = 42.195, 36.5, 1.22


def xy(u, v):
    return xz(X, Z, YAW, u, v)


def pos(u, v, h):
    return pair(xy(u, v), h)


def oblong(u, v, width, depth):
    return rectangle(*xy(u, v), width, depth, YAW)


def bake():
    axis = LineString([xy(0, -HALF), xy(0, HALF)])
    track = axis.buffer(47, quad_segs=48)
    deck = oblong(-52.73, 0., 7.86, 140.)
    alley = oblong(51., 0., 6.8, 113.)
    entry = oblong(60, 23.5, 20.6, 9.)
    pace = oblong(-46.24, 0., 3.95, 127.6)
    paved = unary_union([track.buffer(4), deck, alley, pace, entry, oblong(-52, 0, 8, 143.6),
                         oblong(0, -94., 6., 13.), oblong(0, 94., 6., 15.)])
    clear = unary_union([paved.buffer(1.72), oblong(-51.5, 0., 12, 147), oblong(51., 0., 13, 126),
                         oblong(61., 23., 25., 12.)])
    prepare(clear)
    # Remove only the vegetation in this survey footprint, after generating
    # the city. Changing the RNG stream would move trees elsewhere in old saves.
    def keep(x, z):
        return not contains_xy(clear, round(x, 2), round(z, 2))

    for group, items in m.instances.items():
        if group in ('plane0', 'plane1', 'osmanthus', 'shrub', 'lamp', 'bench'):
            items[:] = [a for a in items if keep(a[0], a[2])]
    for kind in ('trees', 'lamps'):
        D[kind][:] = [a for a in D[kind] if keep(*a[:2])]
    po('中苑主田径场', X, Z, 'sport', -.133)
    D['fields'].append(['track', outline(track)])
    pitch = oblong(0, 0, 68., 105.)
    D['fields'].append(['soccer', outline(pitch)])
    D['westStand'] = outline(deck)
    solid, paint, rubber, steel, gold, glow = [
        m.at(X, Z, kind) for kind in ('solid', 'paint', 'rubber', 'metal', 'slabs', 'glow')]
    chalk = 0xf4f2df
    zinc, dark = 0xb8c7c9, 0x25475a

    def box(u, v, h, w, d, height, colour, surface=solid):
        surface.cube(*pos(u, v, h), w, height, d, colour, YAW, True)

    def bar(a, b, r=.04, colour=zinc, surface=solid, sides=6):
        surface.rod(pos(*a), pos(*b), r, colour, sides=sides, cap=False)

    def stripe(points, width=.08, colour=chalk, h=.119):
        paint.stroke([xy(*p) for p in points], h, width, colour)

    def arc(u, v, r, start=0., end=2*pi, n=48):
        return [(u+r*cos(start+(end-start)*j/n), v+r*sin(start+(end-start)*j/n)) for j in range(n+1)]

    def barrier(u, v, w, d, top, bottom=0.):
        block(outline(oblong(u, v, w, d)), top, bottom)

    # Keep slightly separated Z layers for track, turf, field lines and timing marks.
    gold.floor(paved, .059, 0xd1cbbd, 6.9)
    rubber.floor(track, .079, 0xb75246, 6)
    rubber.floor(unary_union([oblong(-41.7, 0, 10.6, 122.), oblong(-41., 0, 11.8, 100.)]),
                 .083, 0xb84d41, 6.)
    for i in range(8):
        inner = RADIUS+i*LANE
        if i%2 == 0:
            band = axis.buffer(inner+LANE, quad_segs=48).difference(axis.buffer(inner, quad_segs=48))
            rubber.floor(band, .089, 0xc45d4e, 7.)
    for i in range(9):
        radius = RADIUS+LANE*i
        paint.stroke(list(axis.buffer(radius, quad_segs=48).exterior.coords), .108, .068, chalk)
        stripe([(-radius, -60.7), (-radius, HALF)], .062, chalk, .111)
        stripe([(-radius, HALF), (-radius, 60.7)], .062, chalk, .111)
    # Common finish and individually staggered eight-lane starts.
    stripe([(-46.3, HALF), (-36.5, HALF)], .142)
    stripe([(-46.3, -57.805), (-36.5, -57.805)], .114)
    digit_segments = ['abcedf', 'bc', 'abged', 'abgcd', 'fgbc', 'afgcd', 'afgecd', 'abc', 'abcdefg']
    parts = dict(a=(-1,-2,1,-2), b=(1,-2,1,0), c=(1,0,1,2), d=(-1,2,1,2),
                 e=(-1,0,-1,2), f=(-1,-2,-1,0), g=(-1,0,1,0))
    for i in range(8):
        r = RADIUS+LANE*i
        t = 2*pi*(LANE*i-(.1 if i else 0.))/(r+(.2 if i else .3))
        stripe([(-(r+k)*cos(t), HALF+(r+k)*sin(t)) for k in (0., LANE)], .126)
        for y in (-59.32, HALF-1.45):
            for key in digit_segments[i+1]:
                a, b, c, d = parts[key]
                stripe([(-r-.61-a*.268, y-b*.356), (-r-.61-c*.268, y-d*.356)], .098)
        for v in (-33., -22., -11., 0., 11., 22., 33.):
            stripe([(r+.08, v), (r+.31, v)], .144, 0xffdf67)
        stripe([(-r-.86, -37.), (-r-.61, -36.3), (-r-.36, -37.)], .103, 0xffdf67)
    # The infield has a red D on one end and two triangular turf islands on
    # the other, visible in the owner's two overhead views of this ground.
    for side in (-1,1):
        patch=Polygon([xy(side*u,v) for u,v in ((1.,57.), (1.,74.), (4.,76.), (12.,74.), (21.,70.), (27.,63.))])
        rubber.floor(patch, .094, 0x3a7656, 6.)
    for j in range(16):
        rubber.floor(oblong(0, -52.5+(j+.5)*105./16.,68.,105./16.+.001),
                     .096, 0x347455 if j%2 else 0x3f815d, 11.)
    stripe([(-34.,-52.5), (34.,-52.5), (34.,52.5), (-34.,52.5), (-34.,-52.5)], .115)
    stripe([(-34,0),(34,0)], .11)
    stripe(arc(0,0,9.15), .112)
    stripe(arc(0,0,.145,n=14), .22)
    for side in (-1,1):
        end = side*52.5
        for du, dv in ((20.16,16.5),(9.16,5.5)):
            stripe([(-du,end),(-du,end-side*dv),(du,end-side*dv),(du,end)],.11)
        stripe(arc(0,side*41.5,.15,n=14),.23)
        stripe([(u,side*v) for u,v in arc(0,41.5,9.15,pi+.65,2*pi-.65)],.11)
        for u in (-34,34):
            bar((u,end,.09),(u,end,1.64),.023,0xf2ead6)
            box(u-.23,end,1.45,.48,.035,.31,0xf7ba50)
            circle(*xy(u,end),.06,1.65)
        # Goals, recessed support frame and knotted net.
        for u in (-3.66,3.66):
            bar((u,end,.09),(u,end,2.55),.064,chalk)
            bar((u,end,2.55),(u,end+side*.89,2.47),.049,zinc)
            bar((u,end+side*.89,2.47),(u,end+side*2.,.11),.049,zinc)
            circle(*xy(u,end),.08,2.55)
            for v in range(7):
                bar((u,end+side*2.*v/6,.12),(u,end+side*.89*v/6,2.47),.012,0xc8d7c3,sides=3)
        for j in range(33):
            u=-3.66+j*7.32/32.
            bar((u,end+side*2.,.12),(u,end+side*.89,2.47),.012,0xcbd7c6,sides=3)
            bar((u,end+side*.89,2.47),(u,end,2.55),.012,0xcbd7c6,sides=3)
        for j in range(11):
            v=end+side*(2.-1.11*j/10.);h=.12+2.35*j/10.
            bar((-3.66,v,h),(3.66,v,h),.012,0xcbd7c6,sides=3)
        bar((-3.66,end,2.55),(3.66,end,2.55),.067,chalk)
        barrier(0,end+side*1.48,7.32,.27,2.48)
        barrier(0,end,7.4,.12,2.59,2.452)
    # A walking aisle runs along the back of the long stand. The seat blocks
    # leave regular 1.55 m wide clear stairs. The service road is farther west.
    D.setdefault('steps',[])
    for i in range(7):
        u=-49.22-i*.911
        h=.356+i*.303
        box(u,0.,h*.5,.911,139.72,h,0xb4b8b9 if i%2 else 0xc9c7c1)
        box(u+.447,0.,h-.031,.035,139.7,.058,0xe1dac9)
        D['steps'].append([outline(oblong(u,0.,.915,139.71)),round(h+.012,4)])
        for gap in range(-7,8):
            box(u+.25,gap*9.8,h+.009,.06,1.48,.011,0xf7d78c)
        for bank in range(-7,7):
            centre=(bank+.5)*9.8
            col=0x327094 if (bank%4 in (0,1)) else 0x508caa
            if bank in (-1,0):col=0xffad4f
            # Folded seat shells are a single shallow instep which can be
            # walked across. Keep the aisle broad enough for easy ascent.
            for seat in range(14):
                v=centre+(seat-6.5)*.555
                tint=0xdce6e2 if (seat//3+i+bank)%12==0 else col
                box(u-.16,v,h+.075,.398,.493,.141,tint)
                box(u-.36,v,h+.183,.038,.48,.177,tint)
    box(-55.87,0.,1.124,1.45,139.72,2.245,0xcfcfcb)
    D['steps'].append([outline(oblong(-55.87,0.,1.46,139.7)),2.257])
    barrier(-56.5,0.,.23,139.72,3.35)
    box(-56.5,0.,1.672,.23,139.72,3.34,0xacc2c9)
    for s in (-1,1):
        barrier(-52.69,s*69.83,7.77,.15,3.33)
        box(-52.69,s*69.83,1.1,7.77,.15,2.19,0x9caab1)
        bar((-56.4,s*69.83,3.29),(-48.73,s*69.83,1.39),.06,zinc)
    # Central covered section, braces and an aisle under the roof edge.
    roof=0x306083
    for i in range(-3,4):
        v=i*7.59
        bar((-56.0,v,2.2),(-56.0,v,6.75),.154,zinc)
        bar((-56.0,v,4.81),(-50.84,v,6.85),.081,zinc)
        bar((-56.39,v,6.58),(-48.86,v,6.86),.115,dark)
        circle(*xy(-56.,v),.155,6.8)
    for i in range(10):
        box(-56.29+i*.79,0,6.77+i*.033,.8,46.14,.163,roof if i%2 else 0x417c9f)
    box(-48.82,0.,6.87,.19,46.2,.5,0xd8e5e1)
    box(-48.54,0.,6.56,.24,14.42,1.69,0x1a3b52)
    sign("中苑主田径场",*pos(-48.40,0.,6.56),14.32,1.627,YAW-pi/2,'campus','ZHONGYUAN  /  ATHLETICS')
    barrier(-52.52,0.,8.,46.2,7.22,5.69)
    # Warm-up and long-jump strip on the east side.
    rubber.floor(oblong(51.6,-.3,5.3,105.4),.085,0x528e83,6.1)
    for u in (50.89,52.32):
        stripe([(u,-44.),(u,42.)],.068)
    for s in (-1,1):
        gold.floor(oblong(51.61,47.2*s,3.56,8.62),.094,0xecce8d,2.8)
        stripe([(50.89,41.2*s),(52.32,41.2*s)],.27)
    # The two access gaps point to the paths in the drone images.
    for s in (-1,1):
        for v in (-54.5,54.5):
            u=47.35*s
            bar((u,v,.06),(u,v,21.1),.19,0x8198a4,steel,9)
            circle(*xy(u,v),.204,21.24)
            box(u,v,20.8,.2,4.6,2.18,dark)
            for i in range(5):
                for j in range(2):
                    box(u-.145*s,v-1.77+i*.885,20.27+j*.965,.085,.784,.795,0xfffae5,glow)
    for a,b in ((-61.,16.75),(30.5,60.)):
        n=round((b-a)/3)
        for k in range(n+1):
            v=a+(b-a)*k/n
            bar((55.2,v,.05),(55.2,v,1.32),.052,dark)
        for h in (.24,.79,1.28):
            bar((55.2,a,h),(55.2,b,h),.045,dark)
        barrier(55.2,(a+b)*.5,.138,b-a,1.32)
    for i in (-1,1):
        x=23.5+4.9*i
        box(58.,x,1.83,.52,.53,3.61,0xbbcacc)
        barrier(58.,x,.55,.55,3.68)
    box(58.,23.5,3.96,.61,10.38,1.,0x1b3f51)
    sign("中苑主田径场",*pos(58.32,23.5,3.96),10.31,.97,YAW-pi/2,'campus','ZHONGYUAN  /  ATHLETICS')
    barrier(58.,23.5,.61,10.38,4.45,3.46)
    # Path lights leave a clear passage between the two entry posts.
    for v in (-64., -30., 9., 38., 60.):
        x,z=xy(58.,v)
        m.place('lamp',x,.014,z,YAW+pi,.96)
        D['lamps'].append([round(x,2),round(z,2),round(YAW+pi,3),.96])
    # Ensure the full footprint, goals and towers keep a road-free buffer.
    roads=[LineString(pts).buffer(w*.5) for w,_,k,pts,i in D['roads']
           if k!='footway' and LineString(pts).distance(axis)<140.]
    assert all(road.distance(track)>.3 and road.distance(deck)>.25 for road in roads)
    assert all(not track.intersects(Polygon(poly)) for name,h,poly,ident,k in D['buildings'])
    print('Zhongyuan athletics:',len(D['trees']),'trees retained; 8 clear lanes')
