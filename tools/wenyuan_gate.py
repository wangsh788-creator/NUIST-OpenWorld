"""West refectories and the student services building south of Wenyuan 11.

The two mapped footprints supply the door frames and the street alignment.
The L-shaped service building follows the campus plan. Its depth and courtyard
are inferred. A through arcade preserves the existing path to Wenyuan 11.
The elevation studies and the atlas are original drawings. No photo input.
"""
from math import cos, sin, pi, tau
from pathlib import Path
from random import Random

from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union
from geometry import tint
from street_detail import Face
import facade_design as style
import east_street as street

NEW, OLD = '862959377', '1114843839'
IVORY, SAND, STONE = 0xebe7db, 0xd7cdbd, 0xafa99f
SILVER, DARK, FRAME = 0xbac1c0, 0x2b3438, 0x49545b
BLUE, GREEN, ORANGE = 0x408fbc, 0x51a478, 0xe09c3b
COPPER, INK = 0xb08e5e, 0x193b55
WING = (-3035.42, 305.61, -.08105)
LEFT, RIGHT, LENGTH = 23.63, 29.04, 46.54
RISE = .575

# Label sheets. Draw the lettering over a contrasting edge to maintain depth
# at the low angles from the entrances. Every swatch has its own bleed.
SIGNS = {
    'talent': (0,0,336,96,'人才驿站'),
    'mentor': (336,0,336,96,'导师客厅'),
    'community': (672,0,352,96,'文园社区'),
    'party': (0,96,352,96,'党建工作站'),
    'red': (352,96,336,96,'红色驿站'),
    'tutor': (688,96,336,96,'辅导室'),
    'firstaid': (0,192,512,96,'红十字急救培训站'),
    'council': (512,192,512,96,'文园社区工作委员会'),
    'study': (0,288,432,96,'融智共享空间'),
    'pass': (432,288,320,96,'文园 11 栋'),
    'pointer': (752,288,272,96,'西苑食堂'),
    'food': (0,384,288,96,'一楼餐厅'),
    'houxian': (288,384,336,96,'厚 贤 园'),
    'houzhen': (624,384,400,96,'厚 真 园'),
}
CELLS = {key:v[:4] for key,v in SIGNS.items()}
CELLS.update({
    'mark': (0,480,168,168), 'mark2': (168,480,168,168),
    'plum': (336,480,352,168), 'plate': (688,480,336,88),
    'plaque': (688,568,336,80), 'banner': (0,648,640,112),
    'menu': (640,648,384,112),
    'drape': (0,760,208,264), 'office': (208,760,408,264),
    'lounge': (616,760,408,264),
})


def paint(image):
    """Paint signs, curtain folds and the spaces behind the glass at 2x."""
    from PIL import Image, ImageDraw, ImageFont
    if image.size != (1024,1024):
        raise ValueError('Wenyuan signs require a 1024 by 1024 atlas')
    rng = Random(1960)
    white, blue, navy = '#fffced', '#398ec1', '#203f58'
    for key,(u,v,w,h) in CELLS.items():
        patch = Image.new('RGB',(w*2,h*2))
        pen = ImageDraw.Draw(patch)
        def rect(x,y,x1,y1,fill,r=0):
            pen.rounded_rectangle((2*x,2*y,2*x1,2*y1),r*2,fill)
        def oval(x,y,rx,ry,fill):
            pen.ellipse((2*(x-rx),2*(y-ry),2*(x+rx),2*(y+ry)),fill)
        def line(points,fill,size=2):
            pen.line([(x*2,y*2) for x,y in points],fill,size*2,joint='curve')
        def title(s,x,y,size,col=white,family='msyhbd.ttc',stroke=0):
            font = ImageFont.truetype('C:/Windows/Fonts/'+family,2*size)
            l,b,r,t = pen.textbbox((0,0),s,font)
            pen.text((x*2-(l+r)*.5,y*2-(b+t)*.5),s,col,font,stroke_width=stroke)
        def dish(x,y,r,meat):
            oval(x,y+4,r,r*.61,'#253837')
            oval(x,y,r,r*.61,'#e8decb')
            oval(x,y,r*.87,r*.51,'#b6ad95')
            oval(x,y,r*.78,r*.46,'#fff3c6')
            for j in range(48):
                a,b = rng.random()*tau,rng.random()*.55*r
                colour = rng.choice((meat,meat,'#648937','#cd612c','#dbc048'))
                oval(x+b*cos(a),y+.55*b*sin(a),r*.122,r*.083,colour)
        if key in SIGNS:
            colour = {'red':'#d8765e', 'party':'#c52636','pass':navy,'pointer':navy,
                      'food':'#416458','houxian':'#763933','houzhen':'#98372d'}.get(key,blue)
            rect(0,0,w,h,colour)
            s = SIGNS[key][4]
            brush = key in ('houxian','houzhen')
            size = 57 if brush else min(48,round((w-68)/len(s)))
            face = 'simkai.ttf' if brush else 'msyhbd.ttc'
            for x,y,c in [(2,4,'#303b41'), (1,2,'#66737a'), (0,0,white)]:
                title(s,w/2+x,h/2-2+y,size,c,face,2 if brush else 0)
        elif key in ('mark','mark2'):
            base = '#299469' if key=='mark' else '#df9336'
            rect(0,0,w,h,base)
            oval(84,66,44,41,white)
            oval(84,66,40,37,base)
            oval(84,66,35,32,white)
            line([(45,71),(64,65),(76,67),(91,55),(113,54),(126,61)],base,6)
            line([(55,101),(74,92),(86,79),(95,67),(109,55)],base,6)
            title('文园社区',84,131,23)
        elif key=='plum':
            rect(0,0,w,h,'#f6f3ec')
            title('梅 花 餐 饮',176,60,52,'#a72529','simkai.ttf',3)
            title('二    楼',176,123,49,'#a72529','simkai.ttf',3)
            for x,y in [(27,28),(319,28)]:
                for j in range(5):
                    oval(x+9*cos(j*tau/5),y+9*sin(j*tau/5),6,6,'#ae3f48')
                oval(x,y,5,5,'#ffcc75')
        elif key in ('plate','plaque'):
            rect(0,0,w,h,'#dab888')
            rect(8,8,w-8,h-8,'#9d7b4d')
            rect(10,10,w-10,h-10,'#e6c691')
            name = '文园社区工作委员会' if key=='plate' else '文 园 社 区'
            title(name,w/2,h/2,30,'#483c30','simhei.ttf')
        elif key=='banner':
            rect(0,0,w,h,'#52a5cc')
            title('二 楼',96,53,56,'#173651','simhei.ttf',1)
            rect(199,19,201,94,'#c5ecfd')
            oval(275,89,55,8,'#275b72')
            rect(227,64,323,88,'#e99e38',13)
            rect(223,60,327,72,'#763d24',6)
            rect(224,53,326,62,'#c94927',4)
            for j in range(5):
                oval(232+j*21,52,15,9,'#9bb43b')
            oval(275,41,50,25,'#f6ae37')
            for j in range(18):
                oval(275+rng.randint(-33,33),37+rng.randint(-12,10),2,1,white)
            title('现做汉堡',394,56,28,'#fff6d0')
            dish(541,56,69,'#783433')
        elif key=='menu':
            rect(0,0,w,h,'#27473e')
            dish(76,54,60,'#914323')
            title('盖浇饭',188,39,32)
            title('热汤面',190,77,26,'#eed29b')
            dish(308,54,57,'#cc5d2b')
        elif key=='drape':
            for x in range(w):
                a = round(155+32*sin(.233*x)+12*sin(.15*x)+5*sin(.81*x))
                rect(x,0,x+1,h,(a+4,a+3,a-7))
            rect(0,243,w,246,'#a39c8d')
        else:
            # A deep view with an interior, desks and a reflected tree line.
            rect(0,0,w,h,'#4a5350')
            for j in range(7):
                line([(j*79-30,0),(j*29+115,74)],'#364646',3)
            for y in (24,51):
                for x in (61,192,323):
                    rect(x,y,x+74,y+4,'#d6d2b8')
            rect(0,68,w,207,'#69675d')
            rect(0,208,w,h,'#383f3c')
            for x in (27,76,125):
                rect(x,84,x+44,164,'#2e4246')
                rect(x+4,88,x+40,156,'#728687')
                rect(x+4,108,x+40,111,'#39474b')
            rect(202,85,366,162,'#373936')
            if key=='office':
                for j in range(2):
                    for k in range(19):
                        x = 210+8*k
                        y = 120+j*35
                        c = rng.choice(('#74868d','#895c40','#4f6a66','#afb5a6'))
                        rect(x,y-rng.randint(15,26),x+6,y,c)
                    rect(203,y+1,365,y+4,'#8c745f')
                rect(69,149,158,194,'#19292d',2)
                rect(104,188,119,204,'#292a29')
                rect(43,192,306,231,'#976947')
                rect(38,192,309,197,'#c4996f')
                for x in (180,276):
                    rect(x,185,x+53,239,'#202f35',9)
                    rect(x+20,233,x+33,261,'#2f3939')
            else:
                rect(209,91,359,154,'#b0a289')
                for j in range(2):
                    line([(211,139+j*7),(236,135),(260,114+j*11),
                          (282,130),(313,105+j*21),(357,143)],'#557273',5)
                for x in (21,222):
                    rect(x,162,x+164,229,'#604b3d',9)
                    for k in range(2):
                        rect(x+11+72*k,157,x+81+72*k,196,'#946040',9)
                    rect(x+11,196,x+153,214,'#ae805e',7)
                rect(137,201,258,212,'#b59266',3)
                for x in (142,246):
                    rect(x,210,x+4,244,'#202d2d')
            pen = ImageDraw.Draw(patch,'RGBA')
            rect(0,0,w,h,(17,39,48,62))
            for x,y in [(-47,112),(68,89),(279,98),(394,124)]:
                oval(x,y,91,56,(26,48,49,51))
                line([(x-9,253),(x-3,y+47),(x-24,y-13)],(17,30,32,66),8)
            line([(356,0),(261,263)],(171,204,218,21),46)
        image.paste(patch.resize((w,h),Image.Resampling.LANCZOS),(u,v))


def _sign(f,x,d,y,w,h,key):
    a,b,r,t = CELLS[key]
    uv = style.uv((a*2+8,b*2+8,r*2-16,t*2-16))
    l,r = x-w/2,x+w/2
    f.mesh('wenyuan').quad(f.p(l,d,y),f.p(r,d,y),f.p(r,d,y+h),f.p(l,d,y+h),0xffffff,uv)


def _wall(f,l,r,d,b,t,col=IVORY,step=4.5):
    from east_hall import ALLOY, wall
    wall(f,l,r,d,b,t,ALLOY,col,step)


def _reveal(f,x,w,y,h,d,split,metal=DARK,slit=False):
    """Mullioned dining-room glazing with an inset upper transom."""
    pitch = w/split
    f.panel(x,d,y,w,h,metal)
    for j in range(split):
        u = x+(j+.5-split/2)*pitch
        shade = (.91,1.07,.98,1.03,.89)[int(abs(u*31+y*19))%5]
        f.panel(u,d+.013,y+.047,pitch-.065,h-.092,tint(0x293d45,shade),
                'window',tint(0x70808a,shade))
        if slit or j==0:
            f.box(u-pitch/2,d+.045,y,.058,.096,h,metal)
        if not slit and (j+int(x))%3==0:
            f.panel(u,d+.018,y+.12,pitch-.11,.055,0x707e80)
    f.box(x,d+.044,y+h*.72,w,.092,.063,metal)
    f.box(x,d+.06,y-.074,w+.082,.155,.083,SILVER)


def _doors(f,x,d,y,w,h):
    g = f.at(x,d)
    g.box(0,-.026,y,w,.084,h,FRAME)
    street._surface(g,0,.027,y+.044,w-.11,h-.102,style.DOOR,0xe3e7e4,'college')
    for s in (-1,1):
        g.box(s*.127,.084,y+.85,.034,.079,.96,SILVER,'metal')
    g.panel(0,.043,y+1.19,w-.093,.09,0xc7c9ab)


def _door_sign(f,name):
    street._entry(f)
    # The existing campus plate at d=2.175 remains the wayfinding label.
    f.box(0,1.06,5.342,5.32,.202,1.146,0x683d37)
    _sign(f,0,1.172,5.385,5.216,1.055,name)
    for x in (-2.34,2.34):
        f.box(x,.567,5.415,.083,1.05,.092,FRAME,'metal')


def _new_elevation(f,w,h):
    front, east = f.c>.9, f.s>.9
    count = 11 if front or f.c<-.9 else 7
    pitch = (w-1.42)/count
    _wall(f,-w/2,w/2,.128,.041,h+.52,0xf4ede1)
    f.box(0,.168,h-.39,w+.29,.218,.21,0xbab5aa)
    f.box(0,.174,h+.477,w+.29,.208,.147,0xd7d3c8)
    for j in range(count):
        x = (j+.5-count/2)*pitch
        under = (front and j>=4) or (east and j<4)
        if front and j==3:
            # The deep, tall return just west of the open colonnade.
            continue
        for k in range(3):
            if front and abs(x)<4.4 and k==0:continue
            if east and j in (1,2) and k==0:continue
            y = k*3.92
            if k==2 and front and j in (4,5,6,7):
                for s in (-1,1):
                    _reveal(f,x+s*1.045,1.45,y+.866,2.045,.143,2,FRAME)
            elif k==0 and not under:
                _reveal(f,x,pitch*.786,y+1.045,2.179,.143,4,FRAME)
            elif k==0 and j%3==1:
                _doors(f,x,.173,.055,pitch-.726,3.349)
            else:
                _reveal(f,x,pitch-(.38 if under else 1.022),y+.539,2.691,.15,5 if under else 4)
        if j>0:
            u = x-pitch/2
            if not front or abs(u)>4.51:
                f.box(u,.183,.052,.366,.254,h-.297,0xddd5c6)
                _wall(f,u-.19,u+.19,.318,.512,h-.36,0xf6ede0)
        if not under and j%2==0:
            for k in range(2):
                y = 3.50+k*3.92
                f.box(x,.288,y,pitch-.795,.376,.193,0xb7b4a6)
                f.panel(x,.486,y+.11,pitch-.812,.037,IVORY)
    if front:_door_sign(f,'houzhen')
    if east:
        x = -1.5*pitch
        for for_x in (x-pitch/2,x+pitch/2):
            _doors(f,for_x,.199,.057,pitch-.47,3.441)
        f.box(x,1.195,3.533,pitch*2+.49,2.597,.273,FRAME)
        for u in (-pitch+.21,-pitch/2,.0,pitch/2,pitch-.21):
            f.box(x+u,1.232,3.461,.15,2.403,.133,DARK)
            f.tiletop(x+u,1.96,3.455,.328,.113,0xffeed2,'glow',down=True)
        f.box(x,2.339,3.717,4.67,.237,1.112,0x5d4334)
        _sign(f,x,2.468,3.746,4.58,1.048,'houzhen')
        for u in (-pitch+.44,0,pitch-.44):
            f.box(x+u,1.17,.04,.528,.596,3.486,STONE)
            f.panel(x+u,1.481,.747,.428,1.409,0x9a392e)
            f.panel(x+u,1.492,2.212,.428,.122,0xeaac61)
    return count


def _old_elevation(f,w,h):
    north,front = f.c<-.9,f.c>.9
    # Wide openings at the north front expose two stair galleries. The
    # heavily framed piers continue through the long runs of ribbon windows.
    _wall(f,-w/2,w/2,.13,.035,h+.52,0xd8d9d7,6.8)
    f.box(0,.214,h-.52,w+.5,.406,1.038,0xc7c9c6)
    f.box(0,.188,h+.481,w+.63,.542,.152,0xe1e2de)
    for u in (-w/2+.241,w/2-.241):
        f.box(u,.165,.04,.716,.51,h+.462,0xdededa)
    groups = [(-w/2+.57,w/2-.57,9 if front else 7)]
    if north:
        groups = [(-16.966,6.234,4),(15.514,w/2-.54,3)]
        f.box(-29.025,.87,.036,5.343,1.702,8.161,0xbfc2be)
        f.box(-29.025,.854,8.188,5.429,1.823,.17,0xe2e0d5)
        f.box(-29.123,1.746,4.525,3.489,.122,1.758,FRAME)
        _sign(f,-29.123,1.817,4.563,3.425,1.674,'plum')
        _reveal(f,-29.19,3.34,8.664,2.18,.158,3)
        for y in (.52,3.605,6.837):
            f.panel(-29.181,1.733,y,5.01,.024,0x939891)
        for x in (-26.786,16.315):
            d = 1.83 if x<0 else .813
            f.mesh('metal').rod(f.p(x,d,.058),f.p(x,d,10.666),.069,0xaeb2aa,sides=8)
            for k in range(4):
                f.box(x,d-.07,.89+k*2.401,.27,.232,.055,0x89908e)
    for l,r,m in groups:
        step = (r-l)/m
        for j in range(m):
            x = l+(j+.5)*step
            for k in range(3):
                y = k*3.92
                if front and abs(x)<3.64 and k==0:continue
                if north and k==0 and j in (0,m-1):
                    _doors(f,x,.235,.057,step-.943,3.181)
                elif k==1:
                    # Thin second-storey slit windows in a field of white fins.
                    for z in range(4):
                        u = x+(z-1.5)*(step-.95)/4
                        _reveal(f,u,(step-.95)*.191,y+.675,2.443,.147,1,0x7f8b8e,True)
                else:
                    _reveal(f,x,step-1.24,y+(.807 if k else .98),2.231,.146,4,0x69777b)
            if not front or abs(x)>4.71:
                f.box(x,.264,3.596,step-.495,.285,.274,0xadb2ac)
                f.box(x,.372,3.831,step-.493,.284,.088,0xd4d7d4)
            if j==0:continue
            u = x-step/2
            if front and abs(u)<4.48:continue
            f.box(u,.274,.028,.483,.555,h+.41,0xdbdcd6)
            f.panel(u,.563,.123,.333,h+.205,0xc7cac5,upper=IVORY)
            f.box(u,.30,.038,.564,.584,.433,0xa2a7a3)
    if front:_door_sign(f,'houxian')
    return sum(n for _,_,n in groups)+(3 if north else 0)


def elevation(pack,g,x,z,i,name,kind,height,n,stats):
    if i not in (NEW,OLD):return False
    if n!=3:
        raise ValueError('Check storey count at '+name)
    model = _new_elevation if i==NEW else _old_elevation
    bays = sum(model(f,w,height) for f,w in street._faces(pack,g))
    stats[i] = dict(name=name,kind='college',row=style.style(i,name,kind)[1],
                    level=n,bays=bays,ac=0,porch=True)
    return True


def _screen(f,x,d,w,depth,y,top,tone=IVORY):
    """Panelled stone return with real depth at the outer corners."""
    f.box(x,d,y,w,depth,top-y,tint(tone,.92))
    for u,v,ang,span in ((x,d+depth/2,0,w),(x+w/2,d,pi/2,depth),
                         (x,d-depth/2,pi,w),(x-w/2,d,-pi/2,depth)):
        face = f.at(u,v,ang)
        _wall(face,-span/2,span/2,.008,y,top,tone,5.31)


def _pillar(f,data):
    """Vertical relief on a folded corner pillar. The flutes turn the corner."""
    from fontTools.ttLib import TTFont
    from east_arch import glyph,relief
    centre,depth = 38.39,4.062
    top = 15.71
    _screen(f,centre,depth,3.83,4.05,.038,top,0xe0d2b6)
    for face,n in ((f.at(centre,depth+2.025),8),(f.at(centre+1.915,depth,pi/2),9)):
        pitch = (3.83 if n==8 else 4.05)/n
        for j in range(n):
            x = (j+.5-n/2)*pitch
            face.box(x,.085,.043,pitch-.107,.197,top-.043,0xdfd7c6)
            face.panel(x,.19,.09,pitch-.147,top-.176,0xdfd1b8,upper=0xf7efdc)
            for k in range(1,17):
                face.panel(x,.197,k*top/17,pitch-.098,.019,0x8e8478)
        face.box(0,.111,.049,pitch*n,.234,.415,0x8a8075)
    face = f.at(centre,depth+2.025)
    family = Path('C:/Windows/Fonts/STXINWEI.TTF')
    with TTFont(family if family.exists() else 'C:/Windows/Fonts/simkai.ttf',lazy=True) as font:
        for j,ch in enumerate('厚真园'):
            def plane(x,y,d):
                return face.p(x,d,13.518-j*1.689+y)
            relief(f.mesh('solid'),glyph(font,ch,1.213,1.301,.013),plane,
                   .189,.333,0xf5cb76,0x704925,False)
    street._solid(data,f,centre-1.915,centre+2.136,depth-2.025,depth+2.221,top)


def _oculus(f):
    """Oval clear opening through both sides of the corner soffit."""
    n = 48
    def point(j,outside):
        a = tau*j/n
        x,z = cos(a),sin(a)
        if outside:
            scale = max(abs(x),abs(z))
            return 34.5+5.5*x/scale,.3+5.6*z/scale
        return 34.5+3.46*x,.3+3.987*z
    for j in range(n):
        a,b = point(j,True),point(j+1,True)
        c,d = point(j+1,False),point(j,False)
        f.quad((*a,14.91),(*b,14.91),(*c,14.91),(*d,14.91),0xb8ad96)
        f.quad((*d,15.55),(*c,15.55),(*b,15.55),(*a,15.55),0xdad4c4)
        f.quad((*d,14.91),(*c,14.91),(*c,15.55),(*d,15.55),0xd9cdb6)
        f.mesh('metal').rod(f.p(*d,14.935),f.p(*c,14.935),.052,SILVER,sides=6,cap=False)


def _shade(f,data,l,r,columns):
    """A pair of heavy edge beams enclosing an open row of roof rafters."""
    mid = (l+r)*.5
    for d in (-1.313,5.229):
        f.box(mid,d,14.899,r-l,1.41,.65,0xcdc4b4)
        f.box(mid,d,15.553,r-l,.91,.106,0xd5cfbd)
        f.tiletop(mid,d,14.892,r-l,.95,0xb7ae9b,down=True)
    _wall(f,l,r,5.948,14.897,15.557,0xebe1cf,3.61)
    n = round((r-l)/1.611)
    for j in range(n):
        x = l+(j+.5)*(r-l)/n
        f.box(x,1.936,14.996,.568,5.542,.494,0xd6cdbd)
        f.panel(x,5.957,14.92,.016,.606,0xa79c8a)
        if j%3==0:
            f.tiletop(x,4.03,14.99,.265,.595,0xffedbd,'glow',down=True)
    for x in columns:
        d = 4.976
        f.mesh('solid').rod(f.p(x,d,.054),f.p(x,d,14.969),.449,0xddd6c8,sides=22)
        for k in range(1,12):
            y = k*1.228
            f.mesh('solid').rod(f.p(x,d,y),f.p(x,d,y+.033),.457,0x938b7e,sides=18,cap=False)
        f.mesh('solid').rod(f.p(x,d,.058),f.p(x,d,.578),.473,0x9a948a,sides=16)
        poly = Point(*f.p(x,d,0)[::2]).buffer(.474,quad_segs=4)
        data['siteSolids'].append([[list(v) for v in list(poly.exterior.coords)[:-1]],14.91,.035])
    for d in (-1.313,5.229):
        street._solid(data,f,l,r,d-.706,d+.706,15.66,14.89)


def _plaza(f,l,r,a,b):
    from qinyuan_halls import _tile
    _tile(f,l,r,a,b,'college',style.PAVERS,0xf5f3eb,.047,5.79)
    n = max(1,round((r-l)/3.936))
    for j in range(n):
        u = l+j*(r-l)/n
        _tile(f,u,u+.571,a,b,'college',style.PAVERS,0xa09e9b,.052,4.32)


def _new_court(f,data):
    side = f.at(34.846,0,pi/2)
    _pillar(f,data)
    _oculus(f)
    _shade(f,data,-11.53,29.,[-6.316,5.517,16.767,27.604])
    _shade(side,data,5.3,27.67,[6.917,16.583])
    # Return pieces join the corner soffit to the east and south eaves.
    f.box(40.329,-1.637,14.904,.72,7.382,.644,SAND)
    f.box(30.894,-3.517,14.904,3.838,3.641,.644,SAND)
    f.box(37.041,-27.529,14.893,7.299,.635,.668,SAND)
    _screen(f,-13.071,2.561,3.395,5.965,.036,15.59,0xd4c7b5)
    street._solid(data,f,-14.812,-11.37,-.02,5.594,15.59)
    for y in (.56,4.41,8.26,12.11):
        g = f.at(-13.11,5.569)
        g.panel(0,.032,y,2.122,2.803,0x303d43)
        for j in range(12):
            g.box(0,.077,y+.097+.232*j,2.155,.115,.047,0x7b7f7f)
    _sign(f,-13.087,5.738,2.718,2.995,.736,'food')
    _screen(f,39.32,-26.417,2.03,2.434,.042,14.969,0xd0c5b1)
    street._solid(data,f,38.278,40.436,-27.657,-25.166,14.979)
    # The covered east entrance is aligned with the original surveyed wall.
    pitch = (46.03-1.42)/7
    midpoint = 23.015-1.5*pitch
    street._solid(data,side,midpoint-pitch-.17,midpoint+pitch+.17,0,2.534,3.826,3.444)
    for u in (-pitch+.44,0,pitch-.44):
        street._solid(data,side,midpoint+u-.275,midpoint+u+.275,.864,1.472,3.558)
    _plaza(f,-34.8,45.99,.013,24.25)
    _plaza(f,34.85,45.99,-45.94,.013)
    for x,marks in [(-30.1,'2012-110'),(-16.04,'110-22011020'),
                    (6.91,'201-2100102'),(20.5,'21102-211021002')]:
        street.park_cycles(f,data,x,6.773,marks)
    street.park_cycles(f,data,19.29,9.221,'20110012-0101202')
    street.park_cycles(side,data,16.495,6.691,'201-210021-20')
    street.park_cycles(side,data,3.69,6.691,'2010')


def _stair_gallery(f,data,adverts):
    """Two flights, a return landing and a closed door on the upper floor."""
    for s in (-1,1):
        x = 4.367*s
        f.box(x,3.964,.033,.489,.627,12.228,0xd4d6cf)
        f.box(x,1.881,.034,.289,3.861,8.324,0xbfc3c1)
        f.panel(x,4.292,.22,.362,11.902,0xbfc2c0,upper=IVORY)
        street._solid(data,f,x-.24,x+.24,.005,4.274,12.28)
    f.box(0,2.132,7.599,8.914,4.081,.503,0xb1b5b2)
    f.box(0,4.037,7.683,8.94,.393,1.01,0xc8c9c2)
    f.box(0,2.097,11.12,9.02,4.177,1.216,0xb8bebb)
    f.box(0,2.119,12.308,9.21,4.306,.183,0xd9dcd8)
    for y in (7.58,11.108):
        for x in (-2.712,0,2.712):
            f.tiletop(x,2.827,y,.527,.167,0xffe3b7,'glow',down=True)
    _reveal(f,0,7.622,8.382,2.498,.186,7,FRAME)
    street._solid(data,f,-4.426,4.426,.016,4.232,8.688,7.572)
    _doors(f,-2.931,.216,3.995,2.198,2.91)
    _reveal(f,.984,5.365,4.742,2.185,.225,5,FRAME)
    _sign(f,-2.96,.287,6.977,2.111,.504,'houxian')
    # These clearances and the guard rails are shared by the native tests.
    def tread(l,r,a,b,top):
        f.box((l+r)/2,(a+b)/2,.029,r-l,b-a,top-.034,0xa6a69f)
        f.tiletop((l+r)/2,(a+b)/2,top-.002,r-l,b-a,0xc1bfb5)
        data['steps'].append([street._rect(f,l,r,a,b),round(top,5)])
    def rail(x,d,y,x1,d1,y1):
        n = round(((x1-x)**2+(d1-d)**2)**.5/.261)
        batch = f.mesh('metal')
        for j in range(n+1):
            a = j/n
            u,v,h = x+(x1-x)*a,d+(d1-d)*a,y+(y1-y)*a
            batch.rod(f.p(u,v,h-.05),f.p(u,v,h+.994),.018,SILVER,sides=5,cap=False)
        for q,r in ((.996,.038),(.222,.019)):
            batch.rod(f.p(x,d,y+q),f.p(x1,d1,y1+q),r,SILVER,sides=7,cap=False)
        street._solid(data,f,min(x,x1)-.039,max(x,x1)+.039,min(d,d1)-.039,max(d,d1)+.039,
                      max(y,y1)+1.018,-.051)
    tread(1.92,4.187,.155,4.015,2.025)
    tread(-4.187,-1.92,.155,2.11,3.995)
    for j in range(12):
        l,r = -1.92+.32*j,-1.60+.32*j
        for a,b,d,v,top in [(l,r,2.11,4.015,.055+1.97*(j+1)/12),
                            (-r,-l,.155,2.11,2.025+1.97*(j+1)/12)]:
            tread(a,b,d,v,top)
            x = a+.04 if d>1 else b-.04
            f.tiletop(x,(d+v)/2,top+.001,.071,v-d-.018,0xe1d9b6)
    rail(-1.921,4.013,.141,1.92,4.013,2.025)
    rail(1.92,4.013,2.025,4.149,4.013,2.025)
    rail(-4.15,2.11,3.995,-1.92,2.11,3.995)
    rail(-1.92,2.11,3.995,1.92,2.11,2.113)
    if adverts:
        f.box(.66,4.012,4.208,6.356,.279,1.772,DARK)
        _sign(f,.66,4.166,4.864,6.218,1.056,'banner')
        _sign(f,-.913,4.168,4.257,3.077,.577,'menu')
        _sign(f,2.233,4.168,4.257,3.077,.577,'food')
        f.box(2.907,4.036,.337,1.803,.044,1.209,FRAME)
        _sign(f,2.907,4.071,.406,1.742,1.063,'plum')
        for x in (-2.363,3.642):
            f.box(x,4.058,5.977,.077,.123,1.682,FRAME,'metal')
        street._solid(data,f,-2.519,3.849,3.873,4.171,5.984,4.205)


def _old_court(f,data):
    street._flags(f,-31.66,31.66,.004,6.997,.047)
    street._solid(data,f,-31.704,-26.347,.008,1.833,8.359)
    for x in (-21.602,10.874):
        _stair_gallery(f.at(x,0),data,x<0)
    for i in range(10):
        u = -16.97+i*2.578
        f.tiletop(u,4.606,.052,.091,4.621,0xb7ae9f)
    street.park_cycles(f,data,-30.459,3.131,'012')
    street.park_cycles(f,data,-12.722,1.418,'210')
    street.park_cycles(f,data,16.79,1.577,'2-0110')
    # Two glazed vertical shafts and short rooftop vents.
    for x in (-6.122,21.346):
        f.box(x,.291,.046,.868,.724,12.721,0x686e70)
        for y in (.885,4.247,7.503,10.763):
            f.panel(x,.667,y,.625,2.071,0x445963,'window',0x728592)
        street._solid(data,f,x-.448,x+.448,.025,.681,12.779)
    for x,z in [(-11.74,-4.59),(17.433,-2.143)]:
        for base,top,r in [(11.79,14.77,.14),(14.77,15.179,.233),(15.179,15.567,.036)]:
            f.mesh('metal').rod(f.p(x,z,base),f.p(x,z,top),r,FRAME,sides=8)


def _ribbon(f,l,r,items):
    """Independent enamel nameplates and channel strips on a projecting fascia."""
    width = r-l
    mid = (r+l)/2
    f.box(mid,.568,3.689,width,1.249,1.544,0x5e5d5a)
    for y in (3.712,5.155):
        f.box(mid,1.139,y,width+.044,.22,.085,0x45494b)
    for y in (3.824,5.103):
        f.box(mid,1.217,y,width,.054,.027,0xe4dfd6,'metal')
    cursor = l
    span = sum(q for _,q in items)
    for j,(key,weight) in enumerate(items):
        w = width*weight/span
        u = cursor+w*.5
        if key in ('mark','mark2'):
            _sign(f,u,1.207,3.844,w,1.244,key)
        elif key in ('orange','green'):
            f.panel(u,1.207,3.844,w,1.244,ORANGE if key=='orange' else GREEN)
        else:
            a = min(w*.84,CELLS[key][2]*.00927)
            f.box(u,1.223,4.142,a,.065,.653,0xe5ded0)
            _sign(f,u,1.267,4.162,a-.028,.614,key)
            for q in (-1,1):
                f.box(u+q*a/2,1.226,3.825,.027,.054,1.278,0xe7e1d9,'metal')
            for y in (4.135,4.795):
                f.box(u,1.223,y,w,.058,.023,IVORY)
            if j%2==1:
                f.panel(cursor+.141,1.209,4.807,.256,.287,BLUE if j%4==1 else GREEN)
            f.tiletop(u,.848,3.681,.194,.152,0xffebce,'glow',down=True)
        f.box(cursor,1.217,3.825,.031,.052,1.278,IVORY)
        cursor += w
    f.box(r,1.217,3.825,.031,.052,1.278,IVORY)


def _shopfront(f,l,r,count):
    """Tall black door frames over the shared stair, alternating with drapes."""
    step = (r-l)/count
    for j in range(count):
        x = l+(j+.5)*step
        w = step-.401
        f.panel(x,.106,RISE,w,3.117,DARK)
        _sign(f,x,.117,RISE+.051,w-.086,3.026,'office' if j%3==0 else 'lounge')
        for u in (-.49,-.259,0,.259,.49):
            f.box(x+u*w,.155,RISE,.066,.091,3.105,DARK)
        if j%2==0 or j==count-1:
            for s in (-1,1):
                _sign(f,x+s*.372*w,.131,RISE+.06,w*.217,2.951,'drape')
        for s in (-1,1):
            f.box(x+s*.111,.232,1.327,.031,.049,.957,SILVER,'metal')
            for y in (1.397,2.205):
                f.box(x+s*.111,.189,y,.038,.114,.035,SILVER,'metal')
        f.box(x,.16,3.491,w,.087,.056,DARK)
        f.box(x,.15,RISE+.009,w,.081,.043,SILVER)
        if j%2==0:
            f.tiletop(x,.565,RISE+.005,1.48,.53,0x454647)
    for j in range(count+1):
        u = l+.002+(r-l)*j/count
        f.box(u,.076,RISE,.429,.307,3.111,0x656668)
        f.box(u,.099,RISE,.452,.317,1.112,BLUE)
        f.panel(u,.267,RISE+.889,.446,.029,IVORY)
        f.panel(u,.269,RISE,.022,1.112,IVORY)


def _community_steps(f,data,l,r):
    for j in range(4):
        a = 0 if j==0 else .739+j*.333
        b = .739+(j+1)*.333
        y = RISE-j*.13
        f.box((l+r)/2,(a+b)/2,.032,r-l,b-a,y-.039,0xaaa091)
        f.tiletop((l+r)/2,(a+b)/2,y-.003,r-l,b-a,0xc8b8a2)
        f.tiletop((l+r)/2,b-.049,y+.001,r-l,.069,0xdfceb7)
        data['steps'].append([street._rect(f,l,r,a,b),round(y,4)])
        m = round((r-l)/1.143)
        for k in range(1,m):
            f.panel(l+(r-l)*k/m,b+.003,y-.133,.015,.123,0x897f72)


def _fins(f,l,r,count):
    """Clusters of four projecting pilasters over the community's glass front."""
    spacing = (r-l)/count
    for j in range(count):
        x = l+spacing*j
        for k in range(4):
            u = x+(k+.5)*spacing*.115
            f.box(u,.389,4.939,.287,.739,3.917,0xd5caba)
            f.panel(u,.769,5.155,.268,3.681,0xddcfbc,upper=0xf1e7d6)
            f.box(u,.423,8.82,.317,.767,.103,0xbeb8af)
            for q in range(1,6):
                y = 5.032+q*.641
                f.panel(u,.775,y,.285,.024,0x8c867f)
                for s in (-1,1):
                    edge = f.at(u+s*.15,.404,s*pi/2)
                    edge.panel(0,0,y,.708,.019,0x948b80)
        _reveal(f,x+spacing*.729,spacing*.484,5.184,2.688,.105,3,DARK)


def _service_front(f,data,l,r,count,items):
    _shopfront(f,l+.249,r-.249,count)
    _ribbon(f,l,r,items)
    _community_steps(f,data,l+.033,r-.033)
    street._solid(data,f,l,r,-.031,.271,3.697)
    street._solid(data,f,l,r,.001,1.263,5.248,3.668)


def _wayfinding(f,data):
    f.mesh('metal').rod(f.p(0,0,.054),f.p(0,0,3.621),.077,INK,sides=10)
    for y,r in ((.057,.191),(.333,.127),(3.466,.119)):
        f.mesh('metal').rod(f.p(0,0,y),f.p(0,0,y+.174),r,INK,sides=9)
    f.box(-.701,0,2.761,1.372,.106,.392,INK)
    _sign(f,-.71,.065,2.782,1.307,.352,'pointer')
    f.mesh('solid').tri(f.p(-1.61,0,2.957),f.p(-1.386,0,2.761),f.p(-1.386,0,3.153),INK)
    f.box(0,0,3.24,.46,.122,.454,IVORY)
    _sign(f,0,.067,3.259,.415,.416,'mark')
    street._solid(data,f,-.167,.167,-.171,.171,3.656)


def _passage(f,data):
    x = (LEFT+RIGHT)*.5
    f.box(x,-5.134,3.297,RIGHT-LEFT,10.28,.592,0x746f66)
    street._solid(data,f,LEFT,RIGHT,-10.285,.017,3.96,3.26)
    for k in range(6):
        d = -.958-k*1.711
        f.tiletop(x,d,3.279,1.547,.179,0xffe8bb,'glow',down=True)
        for s in (-1,1):
            u = x+s*(RIGHT-LEFT)/2
            g = f.at(u,d,-s*pi/2)
            g.panel(0,.022,.212,1.693,2.907,0xc0bfba,upper=0xede8dc)
            g.panel(0,.027,1.149,1.695,.171,BLUE)
            g.panel(0,.027,1.368,1.695,.053,BLUE)
            g.box(0,.05,2.93,1.553,.064,.093,FRAME)
        f.tiletop(x,d,.053,.159,.684,0xe4dfce)
    _ribbon(f,LEFT,RIGHT,[('green',.39),('pass',4.72),('orange',.39)])
    street._solid(data,f,LEFT,RIGHT,0,1.261,5.29,3.669)
    _plaza(f,LEFT,RIGHT,-10.255,-.035)


def _palm_bed(f,data):
    from changwang import fan_palm
    bed = f.at(-.127,1.384)
    bed.box(0,0,.047,2.796,2.116,.811,0xb7ada1)
    bed.box(0,0,.822,2.878,2.202,.092,0xd2c8b8)
    bed.tiletop(0,0,.924,2.664,2.019,0x606c39)
    for side in (bed,bed.at(0,0,-pi/2)):
        w,d = (2.796,1.063) if side is bed else (2.116,1.403)
        side.panel(0,d,.073,w,.294,0xb1a698)
        side.panel(0,d,.388,w,.435,0xd5c7ba)
        side.panel(0,d+.007,.065,.024,.756,0x978f86)
    street._solid(data,bed,-1.434,1.434,-1.101,1.101,.921)
    rng = Random(15761)
    for x,d,h in [(-.78,-.142,3.723),(.66,-.24,4.386),(.019,.542,3.177)]:
        fan_palm(bed,x,d,h,rng)
        street._solid(data,bed,x-.174,x+.174,d-.179,d+.179,h,.91)


def _monument(f,data):
    """Four stacked boxes facing both roads on the corner across from the foyer."""
    from fontTools.ttLib import TTFont
    from east_arch import glyph,relief
    f.box(0,0,-.028,1.377,1.377,.251,0x41749b)
    f.box(0,0,.217,1.078,1.078,.098,0xced0bd)
    street._solid(data,f,-.691,.691,-.691,.691,.315)
    street._solid(data,f,-.457,.457,-.457,.457,3.304,.304)
    family = Path('C:/Windows/Fonts/simkai.ttf')
    with TTFont(family,lazy=True) as font:
        for j,ch in enumerate('区社园文'):
            y = .319+j*.741
            col = (0x236486,0x298db6,0xc57f26,0xeeb738)[j]
            f.box(0,0,y,.751,.751,.732,col)
            shape = glyph(font,ch,.484,.502,.0031).simplify(.003)
            for yaw in (0,pi/2,pi,-pi/2):
                side = f.at(0,0,yaw)
                if j==3:
                    side.mesh('solid').rod(side.p(0,.371,y+.362),side.p(0,.394,y+.362),
                                           .326,0x67472d,sides=26)
                else:
                    rim = IVORY if j<2 else 0xeca049
                    for s in (-1,1):
                        side.box(.368*s,.373,y,.018,.019,.735,rim)
                        side.box(0,.374,y+.365+s*.352,.745,.017,.019,rim)
                def face(a,b,d):
                    return side.p(a,d,y+.361+b)
                relief(f.mesh('solid'),shape,face,.382,.437,0xfff8e7,0x624b30,False)


def _boulder(f,data):
    """A ridged stone at the junction, with a lower rock and a tuft of ivy."""
    rng = Random(512)
    stone = f.mesh('solid')
    for u,d,w,height in [(-.091,.145,.663,2.119),(.533,-.071,.426,1.43),
                         (-.496,-.186,.368,1.006)]:
        last = None
        for i,scale in enumerate((.883,1.,.938,.972,.748,.442,.139)):
            ring = []
            for j in range(13):
                a = (j+rng.uniform(-.112,.112))*tau/13
                r = w*scale*(1+sin(j*91)*.159+rng.uniform(-.061,.072))
                ring.append(f.p(u+cos(a)*r+.192*i/6,d+sin(a)*r*.672,
                                .036+height*(i/6+rng.uniform(-.029,.022))))
            if last:
                for j in range(13):
                    col = tint(0x827b70,.81+.159*sin(j*31)+rng.random()*.195)
                    stone.tri(last[j-1],ring[j-1],ring[j],col)
                    stone.tri(last[j-1],ring[j],last[j],tint(col,1.082))
            last = ring
        for j in range(2,13):
            stone.tri(last[0],last[j],last[j-1],0xb4a998)
    for j in range(6):
        x,y = -.59+.053*j,.436+.251*j
        f.pack.place('shrub',*f.p(x,.342,y),.734*j,.276,.418,.282,0xa9b170)
    street._solid(data,f,-.922,.982,-.512,.659,2.189)


def _notice(f,data):
    # Two glazed panels beneath a pitched aluminium cap. Use geometric notices
    # and a schematic plan of the three connected wings, free of names.
    for x in (-1.725,1.725):
        f.box(x,0,.022,.119,.168,2.668,FRAME,'metal')
    f.box(0,0,.809,3.407,.14,1.696,FRAME)
    f.panel(0,.089,.872,3.278,1.517,0xd5cfb6)
    f.box(0,-.022,2.681,3.855,1.008,.123,FRAME)
    f.box(0,.418,2.652,3.949,.182,.182,SILVER)
    f.box(0,-.315,2.814,3.925,.521,.063,SILVER)
    _sign(f,-.732,.105,1.982,1.447,.348,'community')
    for x,d,w,h in [(-1.077,1.658,.713,.259),(-.177,1.36,.192,.525),
                    (-.532,1.388,.558,.137),(-1.136,1.094,.731,.209)]:
        f.panel(x,.108,d,w,h,BLUE)
    for col in range(3):
        for row in range(2):
            x,y = .317+.502*col,.936+row*.724
            f.panel(x,.105,y,.439,.648,IVORY)
            f.panel(x,.109,y+.514,.431,.113,(0x799abd,0x9e5452,GREEN)[col])
            for j in range(5):
                f.panel(x,.112,y+.089+.077*j,.311-.021*(j%3),.023,0x85847d)
    f.panel(0,.145,.861,3.262,1.52,0x81a9af,'glass')
    street._solid(data,f,-1.784,1.784,-.09,.143,2.739)


def _corner(f,data):
    """Small forecourt on the southwest quadrant of the T junction."""
    _palm_bed(f,data)
    _monument(f.at(33.24,20.63,pi),data)
    _boulder(f.at(39.241,17.09,pi-.286),data)
    for x in (20.251,24.563):
        _notice(f.at(x,20.723,pi),data)
    # Join the two paths to the shaded bulletin boards. The elbow clears
    # the old plane tree at (38.3,22.67) in the local frame.
    paths = []
    for path,w in [([(35.66,16.111),(35.63,22.93),(32.109,26.935),
                     (31.641,32.937),(32.771,40.55)],1.152),
                   ([(42.26,20.255),(35.621,20.819)],1.084),
                   ([(35.601,17.535),(18.133,17.109)],.813)]:
        paths.append(LineString([f.p(u,d,0)[::2] for u,d in path]).buffer(w,quad_segs=4))
    f.mesh('paving').floor(unary_union(paths),.036,0xe1d6c5,3.77)
    # A white mast supports a forked luminaire at the crossing.
    mast = f.at(37.367,16.697)
    batch = mast.mesh('metal')
    batch.rod(mast.p(0,0,.036),mast.p(0,0,7.026),.116,IVORY,.061,10)
    for u,d in ((0,-1.923),(1.477,0)):
        batch.rod(mast.p(0,0,6.447),mast.p(u*.711,d*.711,7.274),.041,IVORY,sides=7)
        batch.rod(mast.p(0,0,7.011),mast.p(u,d,7.395),.054,IVORY,sides=7)
        mast.box(u,d,7.336,.441,.388,.107,FRAME)
        mast.tiletop(u,d,7.318,.341,.274,0xffefa8,'glow',down=True)
    street._solid(data,mast,-.123,.123,-.127,.127,7.084)
    for d in (18.927,21.937):
        street._ball(f.at(40.028,d),data)


def _community(f,data):
    west = f.at(0,-29.,-pi/2)
    # The upper floor bridges the documented original path. Construct a
    # single non-overlapping L plan with separate ground-floor volumes.
    segments = [(0,8.42,-29.,-10.27),(0,LEFT,-10.27,0),(RIGHT,LENGTH,-10.27,0)]
    for l,r,a,b in segments:
        f.box((l+r)/2,(a+b)/2,.019,r-l,b-a,3.584,0xb5afa5)
        street._solid(data,f,l,r,a,b,3.617)
    for l,r,a,b in [(0,LENGTH,-10.27,0),(0,8.42,-29.,-10.27)]:
        f.box((l+r)/2,(a+b)/2,3.594,r-l,b-a,4.948,0xdacebc)
        street._solid(data,f,l,r,a,b,8.584,3.591)
        f.box((l+r)/2,(a+b)/2,8.522,r-l+.102,b-a+.113,.124,0xded4c6)
        f.tiletop((l+r)/2,(a+b)/2,8.658,r-l-.265,b-a-.253,0xa49d94)
    _wall(f,0,LENGTH,.04,3.6,8.61,0xf0e5d4)
    _wall(west,0,29.,.04,3.61,8.611,0xf1e5d3)
    _fins(f,2.936,43.66,8)
    _fins(west,4.915,27.98,5)
    for x in (.769,LENGTH-.769):
        _screen(f,x,.176,.989,.518,.046,8.997)
    _screen(west,2.75,.177,1.27,.525,.044,8.78)
    _service_front(west,data,3.68,28.77,6,[
        ('green',.483),('tutor',4.056),('orange',.412),('community',3.905),
        ('green',.392),('party',4.086),('orange',.431),('council',5.165),
        ('green',.37),('orange',.37),('talent',4.55),('mark',1.38)])
    for y,key in [(2.116,'plaque'),(2.486,'plate')]:
        west.box(28.453,.314,y,.792,.094,.268,COPPER)
        _sign(west,28.453,.371,y+.015,.738,.228,key)
    _service_front(f,data,1.825,LEFT,5,[
        ('mark2',1.36),('firstaid',8.04),('green',.574),
        ('study',5.91),('orange',.519),('red',5.26)])
    _service_front(f,data,RIGHT,44.757,4,[
        ('community',6.2),('green',.599),('mentor',7.292),('orange',.743)])
    _passage(f,data)
    # More restrained rear service openings, looking towards Wenyuan 11.
    for x,d,w,angle,n in [(LEFT,-10.27,LEFT-8.42,pi,4),(LENGTH,-10.27,LENGTH-RIGHT,pi,4),
                          (8.42,-29.,8.42,pi,2),(8.42,-10.27,18.73,pi/2,5),
                          (LENGTH,0,10.27,pi/2,3)]:
        g = f.at(x,d,angle)
        _wall(g,0,w,.027,.072,8.519,0xede6d6)
        for j in range(n):
            u = (j+.5)*w/n
            _reveal(g,u,w/n*.594,5.142,2.32,.05,2,FRAME)
            if j==0:_doors(g,u,.069,.058,2.197,2.997)
            else:_reveal(g,u,w/n*.608,1.287,2.084,.05,2,FRAME)
    _wayfinding(f.at(45.282,1.171),data)
    # The two paving grids meet at a shallow angle. Close the slim, varying
    # joint with a stone course below both surfaces.
    street._flags(f,-6.641,-4.591,-29.081,7.211,.042)
    _plaza(f,-4.641,LENGTH+.412,-.029,7.211)
    _plaza(f,-4.641,0,-29.081,-.029)
    street._flags(f,8.431,LENGTH,-13.137,-10.286,.047)
    street.park_cycles(west,data,5.11,4.474,'20-101')
    street.park_cycles(west,data,13.03,4.474,'-201')
    street.park_cycles(f,data,41.153,3.317,'1')
    _corner(f,data)


# Move existing tree instances and their original save slots together. The
# front of the community building was formerly classified as plantable lawn.
_TREES = {
    (-3046.07,276.86):(-3038.41,245.5), (-3061.32,285.9):(-3113.19,291.08),
    (-3050.22,299.32):(-3113.,297.34), (-3033.47,299.24):(-2996.01,289.75),
    (-3017.7,301.35):(-3016.1,290.12), (-3033.13,285.15):(-2998.67,285.52),
    (-3002.65,311.09):(-2991.27,293.14), (-3011.74,310.56):(-2988.79,287.33),
    (-3020.62,310.22):(-3021.17,290.72), (-3023.95,310.51):(-3021.52,282.66),
    (-3029.51,309.99):(-3012.55,283.39), (-3032.8,309.79):(-3002.9,288.19),
    (-3038.31,308.64):(-3016.63,284.21),
    (-3075.15,319.88):(-3082.98,316.71), (-3083.96,318.81):(-3089.52,316.24),
    (-3110.47,316.12):(-3105.07,314.78), (-3113.67,315.09):(-3116.64,313.25),
}


def _garden(pack,data,drive):
    old = {tuple(p[:2]):p for p in data['trees'] if tuple(p[:2]) in _TREES}
    for name in ('plane0','plane1','osmanthus'):
        for row in pack.instances.get(name,()):
            key = round(row[0],2),round(row[2],2)
            if key not in old:continue
            target = _TREES[key]
            if drive.distance(Point(target))<.77:
                raise ValueError('Check the Wenyuan planting at '+str(target))
            row[0],row[2] = target
            old.pop(key)[:2] = target
    if old:raise ValueError('Missing tree at Wenyuan '+str(old))
    shrubs = {(-3032.53,281.8):(-3022.2,282.37),(-3034.34,283.98):(-3020.34,290.13)}
    for row in pack.instances.get('shrub',()):
        key = round(row[0],2),round(row[2],2)
        if key in shrubs:row[0],row[2] = shrubs[key]


def bake(pack,data,drive):
    _garden(pack,data,drive)
    for _,_,pts,i,_ in data['buildings']:
        if i not in (NEW,OLD):continue
        for f,w in street._faces(pack,Polygon(pts)):
            if i==NEW and f.c>.9:_new_court(f,data)
            if i==OLD and f.c<-.9:_old_court(f,data)
            if f.s>.9 or f.s<-.9 or f.c<-.9:
                street._solid(data,f,-w/2,w/2,-.012,.271,11.784)
            else:
                for a,b in [(-w/2,-4.39),(4.39,w/2)]:
                    street._solid(data,f,a,b,-.012,.271,11.784)
    _community(Face(pack,*WING),data)


if __name__=='__main__':
    from PIL import Image
    atlas = Image.new('RGB',(1024,1024))
    paint(atlas)
    atlas.save(style.ROOT/'Play/art/wenyuan.jpg',quality=95,subsampling=0)
