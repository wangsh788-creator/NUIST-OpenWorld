from saloon import *
roof=interp([(-1.936,.954),(-1.813,1.020),(-1.578,1.124),(-1.136,1.313),(-.820,1.405),(-.503,1.438),(-.229,1.437),(.020,1.403),(.137,1.361),(.445,1.209),(.807,1.002),(1.050,.869)])
roofw=interp([(-1.936,.674),(-1.730,.690),(-1.39,.670),(-.654,.646),(-.154,.646),(.22,.651),(.85,.706),(1.05,.725)])
basew=interp([(-1.936,.777),(-1.6,.805),(-.850,.820),(-.20,.821),(.60,.808),(1.05,.767)])
def az(y):
    # upper corner of cabin where the curved header turns into the side glass
    topy=roof(y);base=top(basew(y),y)[2]-.006
    return topy-min(.047,max(.002,(topy-base)*.185))
def sidepos(y,u,s,d=.0):
    xbase=basew(y);zbase=top(xbase,y)[2]-.026
    t=1-(1-u)**.82 if u<=1. else 1
    x=mix(xbase,roofw(y),t)+.009*sin(u*pi)
    return ar([s*(x+d),y,mix(zbase,az(y),u)])
def over(y,t,s,d=.0):
    return ar([s*roofw(y)*t,y,roof(y)+(az(y)-roof(y))*(.56*t**2+.44*t**6)+d])
def roofline():
    yy=lin(-1.936,1.05,58)
    for s in (-1,1):
        B.grid('coat',[[sidepos(y,u,s)for u in (.0,.15,.35,.65,.82,.91,.96,1.)]for y in yy],ref=X*s)
        B.grid('coat',[[over(y,u,s)for u in (.0,.18,.36,.52,.68,.78,.87,.94,.98,1.)]for y in yy],ref=Z)
        # Front/rear wrap-around windscreen with black enamel frit and a perimeter seal
        for front in (True,False):
            for inset,off,material in [(0,.007,'seam'),(.028,.012,'glass')]:
                def wind(k,t):
                    y0=.058-.068*t*t if front else -1.841+.149*t*t
                    y1=.962-.13*t*t if front else -.835-.035*t*t
                    y=mix(y0,y1,k)
                    return over(y,t,s,off)
                B.grid(material,[[wind(k,t) for t in lin(0,.957-inset,13)] for k in lin(inset,1-inset,16)],ref=Z)
            for u in (0,1):
                B.tube('trim',[wind(u,t) for t in lin(0,.96,13)],.008,5)
            # seal at the pillar
            B.tube('trim',[wind(k,.954) for k in lin(0,1,12)],.008,6)
        # Panorama glass
        B.grid('seam',[[over(y,t,s,.004)for t in lin(0,.80,9)]for y in lin(-.76,-.083,12)],ref=Z)
        B.grid('glass',[[over(y,t,s,.007)for t in lin(0,.76,9)]for y in lin(-.735,-.106,12)],ref=Z)
        # arcing window surround. Glazing follows the roof rake and falls toward the mirror.
        def low(u):
            return .12+.37*smooth((-u-.948)/.626)+.17*smooth((u-.615)/.31)
        def high(u):
            return .893-.279*smooth((-u-1.188)/.40)-.34*smooth((u-.457)/.46)
        def sill(y,s,r,d):
            return sidepos(y,mix(low(y),high(y),r),s,d)
        def pane(l,r,mat,n=24,offs=.008,b=.0,t=1.):
            B.grid(mat,[[sill(y,s,k,offs) for k in lin(b,t,6)] for y in lin(l,r,n)],ref=X*s)
        pane(-1.565,.837,'trim',45,.009)
        pane(-1.49,-1.132,'glass',9,.015,.10,.817)
        pane(-1.097,-.400,'glass',17,.014,.045,.94)
        pane(-.309,.776,'glass',21,.014,.045,.94)
        for t in (0.,1.):
            B.tube('steel' if not t else 'gun',[sill(y,s,t,.017) for y in lin(-1.559,.83,42)],.008 if not t else .006,5)
        for y in (-.402,-.31,-1.102):
            B.tube('seam',[sill(y,s,t,.020) for t in lin(0,1,8)],.006,5)
        # flush door handles and panel cut lines
        for y in (-.955,-.222):
            z=zs(y)-.093
            B.tube('seam',[fpoint(s,l,z,.002) for l in lin(y-.076,y+.085,7)],.017,7)
            B.tube('gun',[fpoint(s,l,z+.003,.013) for l in lin(y-.054,y+.071,6)],.009,6)
        # seams from sill to belt, then shoulder to side glass
        for ya,ye,drop in ((.831,.767,.182),(-.335,-.367,.181),(-1.127,-.871,.183)):
            h=zs(ya)
            line=[]
            for k in lin(0,1,18):
                y=mix(ye,ya,k)+(.041 if ya<-.98 else .014)*sin(pi*k)
                z=mix(drop,h,k)
                line.append(fpoint(s,y,z,.002))
            line.extend([top(s*t,ya,.002) for t in lin(w(ya)*.944,basew(ya),7)])
            B.tube('seam',line,.0039,5)
        # wing mirrors with turn lamps
        base=sidepos(.700,.245,s,.001)
        B.tube('trim',[base,base+ar([s*.064,-.029,.021]),base+ar([s*.123,-.068,.084])],.021,8)
        mp=base+ar([s*.155,-.087,.092])
        B.ellipsoid('trim',mp,[.127,.081,.061],16,8)
        B.ellipsoid('coat',mp+ar([0,.003,.019]),[.128,.081,.048],16,7)
        B.ellipsoid('steel',mp+ar([0,-.065,.004]),[.093,.019,.041],12,6)
        B.tube('headlight',[mp+ar([s*.128*cos(a),.082*sin(a),.001])for a in lin(.34,1.78,8)],.004,5)
        # wipers
        ls=[]
        for x in lin(.03,.576,10):
            y=.933-.19*x**2-.039*x
            ls.append(over(y,x/.714,s,.025))
        B.tube('seam',ls,.006,5)
    # shark fin, floating deck lid spoiler
    # Swept telematics aerial seated on the roof, away from the rear light.
    B.ellipsoid('trim',[0,-.689,1.417],[.044,.109,.021],12,6)
    B.prism('coat',[[-.019,-.770,1.41],[-.019,-.739,1.492],[-.019,-.707,1.49],[-.019,-.588,1.424]], [.038,0,0])
    B.tube('brake',[over(-.902,t,sign(t),.022)for t in lin(-.33,.33,12)],.009,6)
    B.grid('trim',[[top(x,t,.011+.012*(abs(x)/.708)**2)for x in lin(-.708,.708,30)] for t in (-2.278,-2.204)],ref=Z)
def cabin():
    for s in (-1,1):
        for y in (-.74,.28):
            p=ar([s*.374,y,.77]);m=rot(X,.177)
            B.box('trim',p, [.483,.18,.592],.068,k=2,bevel=.022,basis=m)
            B.box('trim',p+Z*.330, [.264,.17,.167],.053,k=2,bevel=.025,basis=m)
            B.box('trim',p+Y*.209-Z*.231,[.472,.498,.125],.057,k=2,bevel=.017)
    B.tube('seam',arc([-.405,.537,.898],.158,0,TAU,-Y*.351+Z*.937,X,22),.019,6,loop=True)
    B.cylinder('seam',[-.405,.751,.796],[-.405,.537,.898],.063,12)
    B.tube('trim',[[-.556,.534,.889],[-.405,.537,.898],[-.254,.534,.889]],.032,8)
    B.box('trim',[0,.766,.704],[1.34,.316,.223],.1,k=2,bevel=.04)
if __name__=='__main__':
    basebody();bumper();roofline();cabin();car_wheels(B)
    B.out()
