#pragma once
#include "FieldSports.h"

namespace nl::sports::geometry {
// The stitched shell follows a truncated icosahedron. Both panel types use
// identical sample points along a shared edge so there are no hairline holes.
struct Point {
    double x=0.,y=0.,z=0.;
    Point operator+(Point v)const{return {x+v.x,y+v.y,z+v.z};}
    Point operator-(Point v)const{return {x-v.x,y-v.y,z-v.z};}
    Point operator*(double w)const{return {x*w,y*w,z*w};}
    double dot(Point b)const{return x*b.x+y*b.y+z*b.z;}
    double norm2()const{return dot(*this);}
    Point cross(Point b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    Point normalized()const{return *this*(1./std::sqrt(std::max(1.e-15,norm2())));}
};
template<class Emit>
void football(Emit emit){
    constexpr double phi=1.6180339887498948;
    Point vertices[12]{};
    int n=0;
    for(double a:{-1.,1.})for(double b:{-phi,phi}){
        vertices[n++]={0.,a,b};vertices[n++]={a,b,0.};vertices[n++]={b,0.,a};
    }
    auto adjacent=[&](int i,int j){return std::abs((vertices[i]-vertices[j]).norm2()-4.)<.00001;};
    auto corner=[](Point a,Point b){return (a*2.+b).normalized();};
    auto panel=[&](const Point* edge,int count){
        Point mid{};
        for(int i=0;i<count;++i)mid=mid+edge[i];
        mid=mid.normalized();
        auto facet=[&](Point a,Point b,Point c,uint32_t colour){
            if((b-a).cross(c-a).dot(a)<0.)std::swap(b,c);
            emit(a,b,c,colour);
        };
        constexpr int segments=3;
        constexpr double radii[]={.32,.655,.925,.971,1.};
        constexpr uint32_t navy=0x133343,mint=0x3ba498,seam=0x1d333f;
        for(int i=0;i<count;++i){
            const Point p=edge[i],q=edge[(i+1)%count];
            for(int j=0;j<segments;++j){
                const Point a=(p*(segments-j)+q*j).normalized();
                const Point b=(p*(segments-j-1)+q*(j+1)).normalized();
                Point lastA=mid,lastB=mid;
                for(double t:radii){
                    const double scale=t==1.?.982:1.;
                    const Point A=(mid*(1.-t)+a*t).normalized()*scale;
                    const Point B=(mid*(1.-t)+b*t).normalized()*scale;
                    const uint32_t colour=t==1.?seam:count==5?(t>.95?mint:navy):0xf6f5ec;
                    facet(lastA,A,B,colour);
                    if(t>radii[0])facet(lastA,B,lastB,colour);
                    lastA=A;lastB=B;
                }
            }
        }
    };
    for(int i=0;i<12;++i){
        Point ring[5]{};
        int k=0;
        for(int j=0;j<12;++j)if(adjacent(i,j))ring[k++]=corner(vertices[i],vertices[j]);
        const auto axis=vertices[i].normalized(),u=axis.cross(ring[0]).normalized(),v=axis.cross(u);
        auto angle=[&](Point p){return std::atan2(p.dot(v),p.dot(u));};
        std::sort(ring,ring+5,[&](Point a,Point b){return angle(a)<angle(b);});
        panel(ring,5);
        for(int j=i+1;j<12;++j)if(adjacent(i,j)){
            for(int l=j+1;l<12;++l)if(adjacent(i,l)&&adjacent(j,l)){
                const auto a=vertices[i],b=vertices[j],c=vertices[l];
                const Point hex[]={corner(a,b),corner(b,a),corner(b,c),corner(c,b),corner(c,a),corner(a,c)};
                panel(hex,6);
            }
        }
    }
}

template<class Emit>
void cone(Emit emit){
    // Dimensions are metres. The low rubber base and reflective bands use
    // separate triangles to keep them distinct even at grazing angles.
    constexpr double widths[]={.175,.175,.138,.106,.091,.063,.049,.034,.022};
    constexpr double heights[]={.005,.038,.046,.171,.22,.315,.367,.42,.427};
    constexpr int steps=16;
    for(int i=0;i<steps;++i){
        auto at=[&](int j,int k){
            const double a=j*tau/steps;
            return Point{std::cos(a)*widths[k],std::sin(a)*widths[k],heights[k]};
        };
        for(int k=0;k<8;++k){
            const uint32_t colour=k<2?0x204c57:k==3||k==5?0xfff9db:0xf57e30;
            emit(at(i,k),at(i+1,k),at(i+1,k+1),colour);
            emit(at(i,k),at(i+1,k+1),at(i,k+1),colour);
        }
        emit(at(i,8),at(i+1,8),Point{0.,0.,.427},0x4a3931);
    }
}
} // namespace nl::sports::geometry
