// Indoor envelope in the south building's local frame. The model origin
// never changes as a student walks between the two wings of Mingde.
namespace mingdeMesh {
UVRect uv(int i){
    const int w=i<16?512:1024,h=w/4;
    const int u=i<16?(i%4)*512:((i-16)%2)*1024;
    const int v=i<16?(i/4)*128:512+((i-16)/2)*256;
    return {(u+3.)/2048.,(v+3.)/1024.,(u+w-3.)/2048.,(v+h-3.)/1024.};
}
void sign(Geometry& g,double x,double y,double h,int front,int back,double width,bool east=false){
    const double z=h-.69,quarter=width*.242;
    g.box(x,y,z-quarter*.5-.025,east?.117:width+.049,east?width+.049:.117,quarter+.05,Charcoal,Steel);
    for(int side:{-1,1}){
        const double k=side*width*.38;
        g.box(x+(east?0.:k),y+(east?k:0.),z+.057,.022,.022,h-z-.044,Aluminium,Steel);
        const int direction=east?(side>0?1:3):(side>0?0:2);
        g.art(uv(side>0?front:back),x+(east?side*.062:0.),y+(east?0.:side*.062),z,width,quarter,direction,MingdeArt);
    }
}
void bench(Geometry& g,nl::V q){
    const auto x=q.x,y=q.z;
    shadow(g,x,y,.009,4.02,1.531);
    for(int side:{-1,1}){
        const double u=x+side*1.329;
        g.box(u,y,.009,.094,.633,.396,SteelBlue,Steel);
        g.box(u,y,.007,.142,.698,.057,Charcoal,Steel);
        g.box(u,y+.289,.371,.072,.071,.605,Charcoal,Steel);
    }
    for(int j=0;j<5;++j){
        g.box(x,y-.283+j*.126,.389,3.443,.11,.077,j%2?0xb48858:0xad7c50);
        if(j<3)g.box(x,y+.31,.613+j*.142,3.443,.087,.122,j%2?0x96633e:0xb48858);
    }
}
void panel(Geometry& g,nl::V q,double width,int art,bool east){
    const double x=q.x,y=q.z;
    for(int s:{-1,1}){
        const double u=x+(east?0.:width*.39*s),v=y+(east?width*.39*s:0.);
        g.box(u,v,.008,east?.347:.204,east?.204:.603,.064,Charcoal,Steel);
        g.box(u,v,.067,.069,.069,1.019,SteelBlue,Steel);
        const double k=s*.104;
        g.art(uv(art),x+(east?k:0.),y+(east?0.:k),1.487,width,width*.246,
              east?(s>0?1:3):(s>0?0:2),MingdeArt);
    }
    const double height=width*.246+.266;
    g.box(x,y,1.487-height*.5,east?.191:width+.102,east?width+.102:.191,height,0xc5a975);
    g.box(x,y,1.487-height*.5+.053,east?.197:width+.044,east?width+.044:.197,height-.106,SteelBlue);
    g.box(x,y,1.487+height*.5,east?.247:width+.165,east?width+.165:.247,.045,Charcoal,Steel);
}
void glassBay(Geometry& g,FVector a,FVector b,double h){
    const auto& t=g.theme;
    auto strip=[&](double lo,double hi,uint32 c,Finish style=Matte){
        const FVector l(0.,0.,lo),u(0.,0.,hi);
        g.face(a+u,b+u,b+l,a+l,c,style);
    };
    strip(0.,.122,t.base);strip(.122,.481,t.trim);
    strip(.481,.611,t.base);strip(.611,h-.508,0xb4d6dd,Window);
    strip(h-.508,h-.429,t.base);strip(h-.429,h+.029,t.trim);
    const auto mid=(a+b)*.5;
    g.rod(a,a+FVector(0.,0.,h),.071,Charcoal,Steel,7);
    g.rod(mid+FVector(0.,0.,.61),mid+FVector(0.,0.,h-.39),.027,SteelBlue,Steel,6);
    for(double z:{.614,1.069,2.512,h-.499}){
        const FVector p(0.,0.,z);
        g.rod(a+p,b+p,z<.62?.077:.037,Charcoal,Steel,7);
    }
}
void wing(Geometry& g,const nl::TeachingPlan& p){
    using namespace nl::mingde;
    const auto& t=g.theme;
    const double h=p.building().rise-.176;
    const double angle=std::asin((farWall-curveY)/curveR);
    const double end=curveX+curveR*std::cos(angle);
    auto slab=[&](double l,double r,double n,double s){
        const double x=(l+r)*.5,y=(n+s)*.5;
        g.box(x,y,-.173,r-l,s-n,.173,t.floor,Flooring);
        g.box(x,y,h,r-l,s-n,.176,0xf4f2e7);
        for(double u=std::ceil(l/1.4)*1.4;u<r;u+=1.4)
            g.box(u,y,.001,.011,s-n,.002,t.tile,Flooring,false);
        for(double u=std::ceil(n/1.4)*1.4;u<s;u+=1.4)
            g.box(x,u,.001,r-l,.011,.0027,t.tile,Flooring,false);
    };
    slab(west,east,court,southLimit);
    slab(left,end,farWall,court);
    slab(end,right,curveY,court);
    // The south partition above the link is solid. No false view through
    // a classroom into the gallery, and a real aperture at the west end.
    facade(g,p,-1,-p.innerW(),west);
    facade(g,p,-1,east,p.innerW());
    g.box((throat+east)*.5,southLimit,0.,east-throat,.115,h,t.wall);
    g.box((throat+east)*.5,southLimit,.044,east-throat,.143,.952,t.trim);
    for(double x:{-14.51,-10.31}){
        g.box(x,southLimit-.109,1.066,3.855,.117,1.21,t.base);
        g.art(uv(x< -12.?17:18),x,southLimit-.175,1.671,3.703,.914,2,MingdeArt);
    }
    g.box((west+throat)*.5,southLimit,h-.946,throat-west,.186,.949,t.trim);
    for(double x:{west,throat})g.box(x,southLimit,.007,.113,.239,h,t.base);
    for(int side:{-1,1}){
        const double x=side>0?p.stairEnd():throat;
        g.box(x+.103*side,-4.08,1.146,.094,3.286,.921,t.base);
        g.art(uv(16+(p.level+side+3)%4),x+.157*side,-4.08,1.609,3.151,.792,side>0?1:3,MingdeArt);
    }
    // A continuous coloured edge leads to the 08-11 cross corridor.
    for(double k:{-.65,.65}){
        g.box(nl::mingde::passage+k,-15.917,.004,.087,29.006,.004,t.accent2,Flooring,false);
        g.box(nl::mingde::passage+k,-15.917,.008,.066,29.006,.003,0x33877e,Flooring,false);
    }
    for(double y:{hallLine+.517,hallLine+2.771}){
        g.box(-1.57,y,.007,47.851,.062,.006,t.accent,Flooring,false);
        g.box(-1.57,y+.082,.008,47.851,.024,.006,t.accent2,Flooring,false);
        g.box(-1.57,y,h-.144,47.851,.277,.146,t.trim);
    }
    for(int j=0;j<5;++j){
        const double a=nl::mix(court,southLimit,j/5.),b=nl::mix(court,southLimit,(j+1)/5.);
        glassBay(g,{west,b,0.},{west,a,0.},h);
        glassBay(g,{east,a,0.},{east,b,0.},h);
        g.box((west+east)*.5,a,h-.162,east-west,.288,.169,t.trim);
    }
    g.box(left-.089,(court+farWall)*.5,0.,.178,court-farWall,h,t.wall);
    facade(g,p,-1,left,end,false,farWall);
    facade(g,p,1,left,west,false,court);
    if(p.level)facade(g,p,1,east,right,false,court);
    else{
        facade(g,p,1,east,doorX-2.955,false,court);
        facade(g,p,1,doorX+2.955,right,false,court);
        entrance(g,p,false,true);
    }
    // Follow the northeast glass curtain as a fan. Both the silhouette
    // and the camera bounds come from the rounded shell in mingde.py.
    const FVector pivot(end,curveY,0.),cap(0.,0.,h);
    for(int j=0;j<14;++j){
        auto arc=[&](int k,double r){
            const double a=angle*(1.-k/14.);
            return FVector(curveX+std::cos(a)*r,curveY+std::sin(a)*r,0.);
        };
        const auto a=arc(j,curveR),b=arc(j+1,curveR);
        g.face(pivot,a,b,b,t.floor,Flooring);
        g.face(pivot+cap,b+cap,a+cap,a+cap,0xf4f2e7);
        glassBay(g,a,b,h);
        const FVector z(0.,0.,.009);
        g.face(arc(j,curveR-.877)+z,arc(j,curveR-.739)+z,arc(j+1,curveR-.739)+z,
               arc(j+1,curveR-.877)+z,t.accent,Flooring);
    }
    for(int j=0;j<3;++j){
        const double a=nl::mix(curveY,court,j/3.),b=nl::mix(curveY,court,(j+1)/3.);
        glassBay(g,{right,a,0.},{right,b,0.},h);
    }
    for(auto q:supports){
        g.box(q.x,q.z,0.,.427,.427,h,t.wall);
        g.box(q.x,q.z,.003,.475,.475,1.029,t.trim);
        for(double z:{.024,1.032,h-.188})g.box(q.x,q.z,z,.49,.49,.084,t.base);
        g.art(52+p.level,q.x,q.z+.219,1.719,.287,.432,0);
        g.art(52+p.level,q.x,q.z-.219,1.719,.287,.432,2);
    }
    for(auto q:seats)bench(g,q);
    for(auto q:plants)planter(g,q.x,q.z,0.,.959);
    for(int i=0;i<3;++i)panel(g,{-8.91,-10.271-i*3.775},2.706,16+(p.level+i)%4,true);
    for(int i=0;i<2;++i)panel(g,{26.74,-34.44-i*2.8},4.671,16+(p.level+i+2)%4,false);
    sign(g,nl::mingde::passage,-4.71,h,2,12,1.71);
    sign(g,nl::mingde::passage+.38,-17.09,h,4,3,2.164);
    sign(g,-14.23,-21.242,h,5,4,3.088);
    sign(g,-14.39,-28.412,h,8,9,2.618,true);
    sign(g,doorX,-24.444,h,0,p.level?15:7,2.686);
    sign(g,26.666,-30.788,h,13,13,2.483);
    sign(g,nl::mingde::passage,-25.882,h,5,3,2.697);
}
template<class Lamp>void lighting(const nl::TeachingPlan& p,Lamp& lamp){
    const double z=p.building().rise-.323;
    for(double y:{-8.759,-12.304,-15.751,-19.496}){
        for(double x:{-18.545,-14.311,-9.633})lamp(x,y,z,1.62,-1,true);
    }
    for(double y:{-23.053,-27.754,-31.117}){
        for(double x=-23.35;x<35.;x+=4.18)lamp(x,y,z,1.67,-1,true);
    }
    for(double x:{24.41,28.482})for(double y:{-35.666,-39.161})lamp(x,y,z,1.481,-1,true);
}
}
