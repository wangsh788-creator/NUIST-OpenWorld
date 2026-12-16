#pragma once
#include "CampusSim.h"

// The north facade of the weather tower, aligned with Models/Landmarks/weather.py.
// Local u points towards the right-hand wing as seen from the south, d points south.
namespace nl::tower {
inline constexpr V origin{-1537.68,210.79};
inline constexpr double angle=-7.956*tau/360.;
inline V world(V p){const V u=right(angle);return origin+u*p.x+u.cw()*p.z;}
inline double level(double solar){return ease((.83-solar)/.70);}

// Only remove the seven original lamp finishes when all fixtures are present
// in one terrain batch. Unknown model revisions keep the old glow intact.
inline constexpr std::array<unsigned,7> finishes{
    0x7d6141,0x966a34,0xc48c38,0xffe7ae,0x204a96,0x0956f9,0x739ff8};
inline constexpr std::array<int,7> triangles{30,46,30,90,12,116,32};
inline int fixture(const float* xyz,const uint8_t* rgb){
    if(std::abs(xyz[0]-origin.x)>35.||std::abs(xyz[2]-origin.z)>24.||
       xyz[1]<12.f||xyz[1]>48.f)return -1;
    const unsigned color=(unsigned(rgb[0])<<16)|(unsigned(rgb[1])<<8)|rgb[2];
    for(int i=0;i<int(finishes.size());++i)if(finishes[i]==color)return i;
    return -1;
}
inline bool separate(const float* xyz,const uint8_t* rgba,std::span<const uint32_t> source,
                     std::vector<uint32_t>& retained){
    retained.clear();
    if(source.size()<356*3||source.size()%3!=0)return false;
    std::array<int,7> counts{};
    auto kind=[&](uint32_t i){return fixture(xyz+3*i,rgba+4*i);};
    size_t first=0;
    for(size_t i=0;i<source.size();i+=3){
        const int type=kind(source[i]);
        if(type<0||kind(source[i+1])!=type||kind(source[i+2])!=type)continue;
        if(++counts[type]>triangles[type])return false;
        retained.insert(retained.end(),source.data()+first,source.data()+i);
        first=i+3;
    }
    if(counts!=triangles)return false;
    retained.insert(retained.end(),source.data()+first,source.data()+source.size());
    return true;
}

enum class Pattern {Tube,Roof,Flat,Bow,Jamb,Column,Soffit,Trim};
constexpr int cell=128,width=4*cell,height=2*cell;
struct Pixel {double r,g,b,a;};
struct Panel {
    Pattern style;
    std::array<Pose,4> corners;
    V uv(int k)const{
        const double u=(k==1||k==2)?cell-.5:.5,v=k>=2?cell-.5:.5;
        return {(int(style)%4*cell+u)/width,(int(style)/4*cell+v)/height};
    }
};

// Linear RGB. The lamp and its falloff share one translucent surface, so
// opaque window mullions and the original metal clips still occlude the light.
inline Pixel sample(int i,int j){
    const auto style=Pattern(i/cell+4*(j/cell));
    const double u=double(i%cell)/(cell-1),v=double(j%cell)/(cell-1);
    const double x=std::abs(2*u-1),y=std::abs(2*v-1);
    auto bell=[](double t){return std::exp(-t*t);};
    if(style==Pattern::Tube||style==Pattern::Roof){
        const bool roof=style==Pattern::Roof;
        const double t=roof?y:x;
        const double core=bell(t/.205);
        const double halo=.33*bell(t/.5)+.086*bell(t/.83);
        const double a=(.69*core+halo)*ease((1-t)*5)*ease((1-(roof?x:y))*80);
        return {.002+.014*core,.029+.085*core,.83+.17*core,clamp(a*(roof?.80:1.),0.,1.)};
    }
    if(style==Pattern::Flat||style==Pattern::Bow){
        const bool bow=style==Pattern::Bow;
        const double rim=bell((v-.07)/.066);
        const double wash=std::exp(-(bow?1.55:2.10)*v);
        const double edge=bow?1.:ease((1-x)*12);
        const double fall=bow?.99:1.-.27*x*x;
        const double side=bow?0.:.21*bell((x-.96)/.036);
        const double flux=.31+.29*wash+.40*rim;
        const double a=(.66*rim+.75*wash*fall+side)*edge*ease((1-v)*5.)*ease(v*55.);
        return {flux,(.57+.13*rim)*flux,(.094+.069*rim)*flux,clamp(a,0.,1.)};
    }
    if(style==Pattern::Jamb)return {.67,.39,.087,.51*bell(x/.49)*ease(1.-v)};
    if(style==Pattern::Column)return {.53,.305,.094,.54*bell(x/.71)*ease(1.-v)*ease((1.-x)*6.)};
    if(style==Pattern::Soffit){
        const double r=std::hypot(x,y),core=bell(r/.113);
        return {.47+.53*core,.26+.44*core,.081+.24*core,(.37*bell(r/.64)+.6*core)*ease((1.-r)*4.)};
    }
    return {.83,.52,.19,.47*bell(y/.39)*ease((1-x)*9.)};
}

inline std::vector<Panel> panels(){
    std::vector<Panel> out;
    auto face=[&](Pattern style,V center,V normal,double w,double lo,double hi){
        const V t={normal.z*w*.5,-normal.x*w*.5};
        out.push_back({style,{Pose{center-t,hi},Pose{center+t,hi},Pose{center+t,lo},Pose{center-t,lo}}});
    };
    for(double s:{-1.,1.}){
        face(Pattern::Tube,{s*8.479,-13.557},{0,-1},.47,12.32,46.048);
        face(Pattern::Tube,{s*29.054,-13.225},{0,-1},.53,12.32,46.048);
        face(Pattern::Tube,{s*30.195,-2.451},{s,0},.51,12.361,41.951);
        face(Pattern::Tube,{s*29.882,-12.55},{s,0},.43,12.391,46.132);
        face(Pattern::Roof,{s*29.838,-2.147},{s,0},20.879,45.875,46.221);
        for(int j=0;j<5;++j)if(s<0||j>1){
            const double a=-s*(10.528+j*4.115);
            face(Pattern::Flat,{a,-12.689},{0,-1},3.609,44.941,46.174);
            face(Pattern::Jamb,{a+1.79,-12.714},{0,-1},.087,42.87,44.941);
        }
    }
    auto ring=[](int i){
        const double x=-8.43+i*16.86/14.;
        return V{-x,-12.606-.621-2.571*(1.-x*x/(8.43*8.43))};
    };
    for(int i=6;i<=12;++i){
        const V a=ring(i),b=ring(i+1),n=(b-a).cw().unit();
        // Extend to the intersection of the adjacent offset panels.
        face(Pattern::Bow,(a+b)*.5+n*.101,n,(b-a).len()+.009,46.892,47.606);
    }
    // South: only the under-canopy recesses and the existing six posts.
    for(int i=0;i<6;++i)
        face(Pattern::Column,{(i-2.5)*4.62,21.354},{0,1},.67,3.68,4.784);
    for(int i=-2;i<=2;++i){
        const double a=i*4.62;
        face(Pattern::Trim,{a,24.069},{0,1},3.76,4.807,4.992);
        out.push_back({Pattern::Soffit,{Pose{{a-.98,23.56},4.775},Pose{{a+.98,23.56},4.775},
                                        Pose{{a+.98,21.88},4.775},Pose{{a-.98,21.88},4.775}}});
    }
    return out;
}
} // namespace nl::tower
