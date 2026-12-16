// Local canvas vocabulary for the eight cosmetic illustrations. Coordinates
// are on a 100 x 100 sheet; the large card and the small tiles share the art.
auto art=[&](int item,double cx,double cy,double size,uint32 background){
    const double k=size*.01;
    constexpr uint32 gold=0xffcc69,cream=0xffefd0,cyan=0x7af4ee,red=0xff706a,
        brass=0xe7a445,navy=0x19436a,indigo=0x584b9b,lavender=0xb8a6ff;
    auto mark=[&](double a,double b,double d,double e,uint32 color,double pen=2.,double alpha=1.){
        stroke(cx+k*a,cy+k*b,cx+k*d,cy+k*e,color,k*pen,alpha);
    };
    auto block=[&](double x,double y,double w,double h,uint32 color,double alpha=1.){
        slab(cx+x*k,cy+y*k,w*k,h*k,color,alpha);
    };
    auto oval=[&](double x,double y,double rx,double ry,uint32 color,double alpha=1.){
        const int parts=int(nl::clamp(ry*k*1.33,5.,64.));
        const double h=ry*2./parts;
        for(int i=0;i<parts;++i){
            const double t=(i+.5)*2./parts-1.;
            const double w=rx*std::sqrt(std::max(0.,1.-t*t));
            block(x-w,y-ry+i*h-.55/k,2.*w,h+1.1/k,color,alpha);
        }
    };
    auto arc=[&](double x,double y,double rx,double ry,uint32 color,double pen=2.,
                 double start=0.,double end=1.,double alpha=1.){
        const int n=3+int(nl::clamp(rx*k*.83,16.,54.)*(end-start));
        double u=x+rx*std::sin(start*nl::tau),v=y-ry*std::cos(start*nl::tau);
        for(int j=1;j<=n;++j){
            const double a=nl::tau*(start+(end-start)*j/n);
            const double p=x+std::sin(a)*rx,q=y-std::cos(a)*ry;
            mark(u-(p-u)*.09,v-(q-v)*.09,p+(p-u)*.09,q+(q-v)*.09,color,pen,alpha);
            u=p;v=q;
        }
    };
    // A soft four-point star and a smaller opposing sparkle.
    auto star=[&](double x,double y,double r,uint32 col){
        if(r>=9.){
            for(int j=0;j<5;++j){
                const double a=j*nl::tau/5.;
                const double dx=std::sin(a),dy=-std::cos(a);
                const int rows=int(nl::clamp(r*k*.9,8.,22.));
                for(int i=0;i<rows;++i){
                    const double t=(i+.5)/rows;
                    const double d=r*(.31+.69*t),w=r*.29*(1.-t);
                    mark(x+dx*d-dy*w,y+dy*d+dx*w,x+dx*d+dy*w,y+dy*d-dx*w,col,r*.79/rows+.8/k);
                }
            }
            oval(x,y,.39*r,.39*r,col);
            mark(x,y-r*.25,x,y+r*.25,cream,1.7);
            return;
        }
        mark(x-r,y,x+r,y,col,r*.19);
        mark(x,y-r,x,y+r,col,r*.23);
        mark(x-r*.55,y-r*.55,x+r*.55,y+r*.55,col,r*.21);
        mark(x+r*.55,y-r*.55,x-r*.55,y+r*.55,col,r*.21);
        oval(x,y,.42*r,.42*r,col);
        if(r>7.)oval(x,y,r*.19,r*.19,0xfff8e5);
    };
    auto tassel=[&](double x,double y,uint32 color){
        mark(x,y,x,y+8.,gold,1.7);
        for(int j=-1;j<=1;++j)mark(x+j,y+8.,x+j*3.,y+20.,color,2.5);
        mark(x-2.6,y+9.,x+2.6,y+9.,gold,2.);
    };
    switch(item){
    case 1: // A constellation carried on a curl of light.
        mark(-30,31,26,-25,cyan,19,.09);
        mark(-29,30,25,-24,cyan,12,.23);
        mark(-27,28,22,-21,cyan,7.);
        mark(-26,27,23,-22,0xf1ffff,3.8);
        mark(-34,35,-22,23,gold,5.);
        mark(-32,33,-23,24,navy,2.2);
        star(-34,35,6.,gold);
        arc(-12,-7,14,12,cyan,2.6,.5,1.26);
        arc(-12,-7,7,6,cyan,2.6,.06,.61);
        mark(-12,5,13,5,cyan,2.8);
        mark(13,5,20,0,cyan,2.8);
        arc(12,15,9,8,0x52c5de,2.6,.05,.76);
        mark(-14,14,4,14,0x52c5de,2.8);
        star(25,-26,15.,gold);star(-28,-26,5.3,cream);star(31,16,5.,Ivory);
        break;
    case 2:
        mark(1,12,1,39,brass,5.8);mark(0,13,0,38,gold,2.);
        oval(0,-10,31,31,navy);
        arc(0,-10,31,31,gold,2.2);arc(0,-10,27,27,0x5a859c,1.);
        oval(4,-11,17,17,gold);
        oval(-3,-12,16,16,navy);
        star(-12,-12,6.,cream);star(-3,-6,4.2,cream);star(-12,3,2.7,gold);
        mark(-4,25,9,25,brass,1.8);tassel(10,25,red);
        break;
    case 3:
        arc(30,-30,6,8,red,2.1);
        mark(29,-31,37,-40,red,2.);
        mark(-14,13,26,-28,0x985128,12.);
        mark(-12,15,27,-26,0xe6a361,8.);
        mark(-7,11,25,-22,cream,1.4,.84);
        mark(18,-27,27,-18,gold,4.4);
        mark(-13,4,-4,13,gold,4.5);
        mark(-16,11,-24,19,cream,14.);
        mark(-20,15,-27,26,cream,12.);
        mark(-25,21,-30,31,cream,9.);
        mark(-26,24,-32,33,0x5395b4,7.);
        mark(-30,29,-38,36,0x68b1c7,4.);
        mark(-37,36,-42,36,0x68b1c7,2.6);
        star(26,17,6.,gold);
        break;
    case 4:{
        mark(0,-28,0,31,0xdf9c5e,4.2);
        arc(7,31,7,8,gold,3.5,.25,.75);
        const int rows=int(nl::clamp(18.*k,12.,36.));
        const double band=37./rows;
        for(int j=0;j<rows;++j){
            const double t=(j+.5)/rows;
            const double w=42.*std::sqrt(1.-(1.-t)*(1.-t));
            block(-w,-32.+j*band,2*w,band+1./k,j<rows/2?0xff8375:0xeb635f);
        }
        for(int j=0;j<4;++j){
            const double a=-42.+21.*j;
            mark(a,5,a+10.5,2.3,cream,2.7);
            mark(a+10.5,2.3,a+21.,5,cream,2.7);
        }
        arc(0,5,42,37,cream,2.3,-.25,.25);
        arc(0,5,21,37,0xffc6a2,1.6,-.25,.25);
        mark(0,-32,0,4,0xffc6a2,1.7);mark(0,-37,0,-32,gold,3.);
        for(int j=0;j<5;++j){
            const double a=nl::tau*j/5.;
            oval(14.+std::sin(a)*4.4,-11.-std::cos(a)*4.4,2.7,2.7,cream);
        }
        oval(14,-11,1.9,1.9,gold);
        break;
    }
    case 5:{
        mark(0,-9,0,42,0xc9905b,4.8);mark(-1,-9,-1,42,cream,1.2);
        const uint32 colors[]={0x69dab7,0xffd25b,0xff756a,0x49c4e0};
        // The four folded sheets share one center. A few graduated strokes
        // fill each leaf without separate textures or a custom material.
        const int steps=int(nl::clamp(14.*k,9.,26.));
        for(int j=0;j<4;++j){
            const double a=j*nl::tau*.25;
            const double dx=std::sin(a),dy=-std::cos(a);
            for(int i=0;i<steps;++i){
                const double d=(i+.5)/steps;
                const double width=d*19.;
                const double tx=dx*d*32.,ty=dy*d*32.-8.;
                mark(tx+dy*width*.7,ty-dx*width*.7,tx-dy*width,ty+dx*width,colors[j],36./steps+1.1/k);
            }
            mark(0,-8.,dx*32.-dy*19.,-8.+dy*32.+dx*19.,Ivory,1.45,.68);
            star(dx*24.,dy*24.-8.,4.,cream);
        }
        oval(0,-8,6.7,6.7,gold);oval(-1,-9,2.8,2.8,cream);
        break;
    }
    case 6:
        block(-30,-36,60,73,0x176677);
        block(-27,26,54,9,cream);
        mark(-27,30,26,30,0xeec890,1.1);
        block(-30,-36,57,62,0x227d87);
        block(-30,-36,8,62,0x155565);
        block(-18,-30,39,49,0x1c6874);
        mark(-15,-8,1,-19,gold,2.2);mark(1,-19,17,-8,gold,2.2);
        mark(-14,-6,16,-6,gold,1.7);
        for(int j=-1;j<=1;++j)mark(1+j*10.,-3,1+j*10.,8,gold,2.9);
        mark(-15,10,17,10,gold,2.2);
        block(8,27,8,14,red);
        mark(8,41,12,37,background,1.3);mark(12,37,16,41,background,1.3);
        break;
    case 7:
        mark(0,15,-3,24,cream,1.7);mark(-3,24,2,33,cream,1.7);mark(2,33,-2,43,cream,1.7);
        oval(0,-13,25,28,0x57a7df);
        oval(-3,-15,21,24,0x7bc9f5);
        arc(0,-13,25,28,0xbfe5ff,1.6);
        arc(-4,-16,15,17,Ivory,2.5,.79,.95,.87);
        oval(-8,-10,5,4,Ivory);oval(-1,-13,6.8,7,Ivory);oval(7,-10,5,4,Ivory);
        block(-8,-12,15,6,Ivory);
        mark(0,15,-4,21,0x8dd7fe,3.);
        mark(0,15,4,21,0x8dd7fe,3.);
        arc(-6,20,6,4,gold,2.6);arc(6,20,6,4,gold,2.6);
        star(29,-26,5.,gold);
        break;
    case 8:
        arc(0,-7,27,25,gold,1.8);
        for(double side:{-1.,1.})for(int layer=0;layer<3;++layer){
            const uint32 tone=layer==0?indigo:layer==1?lavender:Ivory;
            const double radius=30.-layer*2.;
            const double offset=-7.+side*3.;
            const int steps=int(nl::clamp(25.*k,17.,40.));
            for(int i=0;i<steps;++i){
                const double a=nl::halfTurn*i/steps,b=nl::halfTurn*(i+1)/steps;
                const double thickness=1.+(17.-layer*3.)*std::sin((a+b)*.5);
                const double ax=side*radius*std::sin(a),ay=offset-28.*std::cos(a);
                const double bx=side*radius*std::sin(b),by=offset-28.*std::cos(b);
                mark(ax-.16*(bx-ax),ay-.16*(by-ay),bx+.16*(bx-ax),by+.16*(by-ay),tone,thickness);
            }
        }
        arc(2,20,6,6,gold,2.);
        tassel(2,24,lavender);
        star(0,-7,15.,gold);star(28,-7,4.3,gold);star(-28,-7,4.3,gold);
        break;
    default:break;
    }
};
