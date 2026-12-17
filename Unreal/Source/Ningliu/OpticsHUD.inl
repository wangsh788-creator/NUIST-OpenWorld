// A cross section of a mirror or two transparent media. The upper half
// contains the source. Fluorescent blue marks the selected outgoing ray.
const int angle=M->BeamAngle;
const auto ray=nl::optics::trace(questionId,angle);
const bool reversed=questionId==2,mirror=questionId==0;
slab(40,194,1180,202,board);
const double cx=349.,cy=295.;
slab(46,reversed?200:cy,610,95,0x205371,mirror?.36:.58);
stroke(46,cy,656,cy,Ice,2.);
if(mirror)for(int n=0;n<49;++n)stroke(55+n*12.4,cy,48+n*12.4,cy+7,Pale,1.,.76);
for(int j=-8;j<8;++j)stroke(cx,cy+11.*j,cx,cy+11.*j+5.,Ivory,1.6,.83);
label(reversed?TEXT("玻璃"):TEXT("空气"),60,222,18,Pale,true);
label(mirror?TEXT("镜面"):reversed?TEXT("空气"):TEXT("玻璃"),60,366,18,Pale,true);
label(TEXT("法线"),cx+9,mirror?368.:219.,16,Pale);
auto lightPath=[&](double degrees,double side,double up,uint32 tint,bool incoming){
    const double rad=degrees*nl::optics::rad;
    const double dx=side*std::sin(rad),dy=up*std::cos(rad);
    const double length=std::min(245./std::max(.01,std::abs(dx)),86./std::max(.01,std::abs(dy)));
    const double offset=degrees<1.&&ray.reflected?(incoming?-3.:3.):0.;
    const double u=cx+dx*length+offset,v=cy+dy*length;
    stroke(cx+offset,cy,u,v,tint,3.7);
    const double q=incoming?.68:.62;
    const double tipX=cx+dx*length*q+offset,tipY=cy+dy*length*q;
    for(double s:{-1.,1.}){
        const double dir=incoming?1.:-1.;
        stroke(tipX,tipY,tipX+dir*dx*13.+s*dy*7.,tipY+dir*dy*13.-s*dx*7.,tint,3.);
    }
    for(int j=0;j<18;++j){
        const double a=rad*j/18.,b=rad*(j+1)/18.;
        stroke(cx+side*std::sin(a)*35.,cy+up*std::cos(a)*35.,
               cx+side*std::sin(b)*35.,cy+up*std::cos(b)*35.,tint,1.7,.9);
    }
};
lightPath(angle,-1.,-1.,Sun,true);
if(!asking)lightPath(ray.theta,1.,ray.reflected?-1.:1.,teal,false);
else label(TEXT("?"),cx+111,cy-37,30,Ice,true,.5);
slab(cx-3,cy-3,6,6,White);
stroke(664,208,664,382,Ice,1.,.22);
if(asking){
    for(int j=0;j<3;++j){
        const auto& item=question.cards[j];
        label(textOf(item.label),694,234+60.*j,18,Pale,false,0.,137.);
        label(textOf(item.value),833,234+60.*j,22,Ivory,true,0.,141.);
        label(textOf(item.detail),1193,234+60.*j,17,Ice,false,1.,219.);
    }
}else{
    label(TEXT("入射角"),700,226,19,Sun,true);
    label(FString::Printf(TEXT("%d°"),angle),700,275,37,Ivory,true);
    label(ray.total?TEXT("全反射"):ray.reflected?TEXT("反射角"):TEXT("折射角"),906,226,19,teal,true);
    label(FString::Printf(TEXT("%.1f°"),ray.theta),906,275,37,Ivory,true);
    for(int j=0;j<3;++j){
        const int code=711+j;
        const double dx=700+j*164.;
        const bool hot=hit(code,dx,325.,150.,49.);
        slab(dx,325.,150.,49.,hot?Ice:slate);
        label(j==0?TEXT("−  1°"):j==1?TEXT("+  1°"):TEXT("还原"),dx+75.,349.,20,hot?Ink:paper,true,.5);
    }
}
