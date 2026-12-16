from kit import *
def wheel(V,cen,s,kind='sedan',r=.333,width=.221):
    p=ar(cen)
    u=Y;v=Z;axis=s*X
    def out(a,dy=0,dz=0):return p+a*axis+dy*u+dz*v
    def cyl(mat,a,b,r,m=16,y=0,z=0):
        V.cylinder(mat,out(a,y,z),out(b,y,z),r,m)
    # tyre profile, angled shoulder, rolled sidewall and deep longitudinal rain channels
    h=width*.5;car=kind=='sedan';n=36 if car else 32
    d=r*(.716 if car else .598)
    profile=[(-h*.79,.9*d),(-h*1.00,d),(-h*1.03,.872*r),(-h*.935,.973*r),(-h*.754,r)]
    for i in (-.425,0,.425):
        a=h*i
        profile.extend([(a-.004,r),(a-.0025,r-.0055),(a+.0025,r-.0055),(a+.004,r)])
    profile.extend([(h*.754,r),(h*.935,.973*r),(h*1.03,.872*r),(h*1.00,d),(h*.79,.90*d)])
    V.lathe('tire',p,axis,profile,n,True)
    cyl('black',-.84*h,.58*h,d*.953,24)
    V.lathe('rubber',p,axis,[(h*1.01,d*1.04),(h*1.044,d*1.066),(h*1.044,d*1.093),(h*1.01,d*1.115)],n)
    # rim has painted and machined lip, contrasting spoke infill
    V.lathe('gun',p,axis,[(.42*h,.86*d),(.98*h,.972*d),(1.018*h,d),(.84*h,1.003*d),(.38*h,.95*d)],n,True)
    V.lathe('silver',p,axis,[(h*.991,d),(h*1.037,.997*d),(h*1.022,.948*d),(.98*h,.946*d)],n,True)
    cyl('steel',h*.60,h*.64,.8*d,26)
    cyl('gun',h*.64,h*.67,.42*d,16)
    V.lathe('gun',p,axis,[(h*.64,d*.735),(h*.655,d*.75),(h*.64,d*.78)],n)
    V.box('red',out(h*.69,-.68*d,.0),(.04,.064,.15),r=.013,k=1)
    if car:
        for i in range(5):
            a=TAU*i/5+.09
            radial=Y*cos(a)+Z*sin(a)
            trans=-Y*sin(a)+Z*cos(a)
            for wing in (-1,1):
                # Sweep the tips in opposite directions around the axle.
                # tapered dual spokes with independent milled accents
                sp=[(.17,-.085),(.31,-.099),(.74,.018),(.969,.015),(.952,.133),(.68,.151),(.37,.060),(.185,.09)]
                shape=[out(h*.723)+d*(radial*x+wing*trans*(y+.155*x)) for x,y in sp]
                V.prism('gun',shape,axis*(h*.259))
                top=[(.198,-.035),(.35,-.067),(.757,.079),(.96,.083),(.941,.134),(.701,.132),(.354,.036),(.19,.075)]
                skin=[out(h*.988)+d*(radial*x+wing*trans*(y+.155*x)) for x,y in top]
                V.poly('silver',skin,axis)
            cyl('black',.66*h,.675*h,.009,6,.61*d*cos(a),.61*d*sin(a))
    else:
        cyl('silver',.71*h,.94*h,.931*d,24)
        for i in range(8):
            a=TAU*(i+.5)/8
            cyl('black',.94*h,.949*h,.15*d,10,.695*d*cos(a),.695*d*sin(a))
    cyl('gun',.9*h,h*1.04,.289*d,16)
    cyl('silver',1.04*h,1.063*h,.159*d,16)
    cyl('black',1.063*h,1.071*h,.105*d,12)
    for i in range(5 if car else 6):
        a=TAU*(i+.5)/(5 if car else 6)
        cyl('silver',1.036*h,1.068*h,.01,6,.21*d*cos(a),.21*d*sin(a))
    if car:
        l=out(h*1.072);tri=[l-0.012*Y-.009*Z,l+.015*Z,l+.012*Y-.009*Z,l-.006*Z]
        V.poly('silver',tri,axis)
def car_wheels(V,front=1.371,rear=-1.371,track=.798,r=.333,width=.221,kind='sedan'):
    for s in (-1,1):
        for y in (front,rear):
            group='wheel'+('F' if y>0 else 'R')+('R' if s==1 else 'L')
            p=[s*track,y,r]
            V.select(group,p)
            wheel(V,p,s,kind,r,width)
    V.select('body')
