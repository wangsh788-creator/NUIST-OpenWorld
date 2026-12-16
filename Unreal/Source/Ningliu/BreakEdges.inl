// A damaged facade has a thin finish, aggregate behind it and a broken
// reveal. Build the three from the material sampled on each side of the cut.
static void BrokenEdge(FFragments& m,const FFrame& f,const FCut& e,int side){
    const auto& b=f.Box;
    const bool top=side==2;
    const double r0=b.lo[top?0:1],length=b.hi[top?0:1]-r0;
    const double border=top?b.hi[1]:(side?b.hi[0]:b.lo[0]);
    FRandomStream rng(e.Key.index*13+side*971+11);
    auto r=[&](double a,double end){return a+(end-a)*rng.FRand();};
    auto point=[&](double t,double inset,double depth){
        return top?f.Map(t,border-inset,depth):f.Map(border+(side?-inset:inset),t,depth);
    };
    auto shaded=[](const FColor& tint,float light){
        auto c=tint.ReinterpretAsLinear()*light;c.A=1.f;return c.ToFColor(false);
    };
    const FVector along=top?f.Right:FVector::UpVector;
    const FVector intoGap=top?FVector::DownVector:(side?-f.Right:f.Right);
    const int n=FRim::Cells;
    double rip[n+1],wear[n+1];
    const double phase=r(0,nl::tau);
    for(int j=0;j<=n;++j){
        const double t=double(j)/n;
        const double corner=top?FMath::Pow(FMath::Abs(2.*t-1.),7.):FMath::Pow(t,8.);
        rip[j]=r(.033,.155)+.053*std::sin(24.*t+phase)+.085*(.5+.5*std::cos(8.*t+phase))+.274*corner;
        rip[j]=FMath::Clamp(rip[j],.025,.48);
        wear[j]=FMath::Max(0.,rip[j]-r(.027,.106));
    }
    for(int i=0;i<n;++i){
        const auto& sample=e.Rim.Tips[side][i];
        const bool through=e.Key.through;
        if(sample.front>100.)continue;
        const double a=r0+length*i/n,z=a+length/n;
        const double front=sample.front-.007;
        const double back=through?FMath::Max(front+.067,sample.back+.008):FMath::Max(front+.19,.23);
        const bool glass=sample.nearGlass;
        const double gap=glass?.67:1.;
        const double left=rip[i]*gap,right=rip[i+1]*gap;
        const auto A=point(a,left,front+.056),B=point(z,right,front+.056);
        const auto C=point(z,right*.71,back-.038),D=point(a,left*.71,back-.038);
        auto quad=[&](FProcMeshSection& g,const FVector& p,const FVector& q,const FVector& u,const FVector& v,FVector out,FColor color){
            FFragments::Tri(g,p,q,u,out,color);FFragments::Tri(g,p,u,v,out,color);
        };
        const FColor core=m.Paint(i%6==0?0x755348:i%3?0x948f87:0xb7a994,float(r(.48,.86)));
        const FColor torn=m.Paint(i%4?0xc0b6a7:0x956958,float(r(.62,1.07)));
        quad(m.Stone,A,B,C,D,intoGap,core);
        for(int pass=0;pass<=(through?1:0);++pass){
            const bool pane=pass?sample.farGlass:glass;
            const double depth=pass?back:front,sign=pass?1.:-1.;
            const FVector outside=f.Into*sign;
            const FColor tint=pass?sample.dark:sample.light;
            auto& skin=pane?m.Glint:m.Stone;
            const auto P=point(a,-.006,depth),Q=point(z,-.006,depth);
            const auto U=point(a,wear[i]*(pass?.62:1.)*gap,depth);
            const auto V=point(z,wear[i+1]*(pass?.62:1.)*gap,depth);
            const auto H=pass?D:A,I=pass?C:B;
            quad(skin,P,Q,V,U,outside,shaded(tint,float(r(.89,1.02))));
            if(pane){
                const FVector shard=point(r(a,z),r(.072,.294),depth+sign*r(.024,.151));
                FFragments::Tri(m.Glint,U,V,shard,outside,m.Paint(i%3?0x6495a9:0x48758b));
                FFragments::Tri(m.Glint,V,V-along*1.06,shard,outside,m.Paint(0xdbffff));
                quad(m.Stone,U,V,I,H,outside,m.Paint(0x3a4f55));
            }else{
                quad(m.Stone,U,V,I,H,outside,torn);
                if(r(0.,1.)<.20){
                    const auto p=(H+I)*.5;
                    m.Chip(p,FQuat(FRotator(r(-15,23),r(-75,81),r(-58,65))),
                           r(.044,.091),r(.034,.085),r(.028,.079),i%4?0x958a7e:0x8d6251);
                }
            }
            if(r(0.,1.)>(pane?.38:.14))continue;
            // Tapered cracks spreading away from the opening along the face.
            const int count=pane?6:5;
            FVector prev=point(r(a,z),.018,depth+sign*.008);
            const double slope=r(-.69,.69),step=pane?r(4.,8.):r(6.,12.);
            for(int j=0;j<count;++j){
                const FVector next=prev+(along*(slope+r(-.53,.53))-intoGap)*step;
                const double width=(pane?.48:.83)*(count-j)/count;
                const FVector end=next+along*(width*.7);
                quad(skin,prev,next,end,prev+along*width,outside,
                    pane?m.Paint(0xc3edf6):shaded(tint,.17f));
                if(j==2){
                    const FVector tip=next+along*(slope<0.?-10.:10.)-intoGap*7.;
                    FFragments::Tri(skin,next,end,tip,outside,pane?m.Paint(0xe5ffff):shaded(tint,.3f));
                }
                prev=next;
            }
        }
    }
}
