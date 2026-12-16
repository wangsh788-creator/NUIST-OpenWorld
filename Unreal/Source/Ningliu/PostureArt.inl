// Local drawing helpers for PostureHUD.inl. Coordinates are in the preview's
// virtual character plane, with y up and 100 units per standing student.
    auto poseDisc=[&](double px,double py,double radius,uint32 tint,double opacity=1.){
        const int rows=std::max(3,int(std::ceil(radius*1.48)));
        const double band=2.*radius/rows;
        for(int row=0;row<rows;++row){
            const double dy=(row+.5)*band-radius;
            const double dx=std::sqrt(std::max(0.,radius*radius-dy*dy));
            rect(px-dx,py+row*band-radius,dx*2.,band+(opacity>.99?.96:.08),tint,opacity);
        }
    };
    auto poseFigure=[&](int id,double px,double py,double unit,bool tiny,uint32 icon){
        struct Dot{double x,y;};
        struct Stance{Dot head,neck,waist,knee1,foot1,knee2,foot2,elbow1,hand1,elbow2,hand2;};
        const double wave=tiny?0.:std::sin(M->Seconds*6.1);
        Stance f={{2,91},{0,76},{-2,48},{7,25},{11,3},{-9,26},{-13,3},{13,61},{17,44},{-14,60},{-18,44}};
        switch(id){
        case 1:f={{10,62},{3,49},{-14,25},{9,24},{-3,3},{-2,23},{-17,3},{18,39},{31,35},{7,32},{18,25}};break;
        case 2:f={{45,20},{30,13},{-3,10},{-28,8},{-55,4},{-21,5},{-48,3},{34,4},{53,4},{19,3},{39,3}};break;
        case 3:f.elbow1={23,80};f.hand1={29+wave*8.,101};f.elbow2={-15,57};f.hand2={-20,42};break;
        case 4:f={{-15,48},{-18,34},{-16,8},{5,26},{21,3},{10,6},{34,3},{-3,25},{15,19},{-29,19},{-31,3}};break;
        case 5:f.head={0,91};f.neck={0,76};f.elbow1={21,91};f.hand1={10,109};
               f.elbow2={-20,91};f.hand2={-8,109};break;
        case 6:f.head={-3,90};f.elbow1={24,65};f.hand1={20,85};f.elbow2={-20,59};f.hand2={-8,50};
               f.knee1={12,22};f.foot1={20,3};break;
        case 7:f.head={-5,91};f.neck={-4,76};f.waist={1,48};f.elbow1={18,81};f.hand1={9,100};
               f.elbow2={-13,62};f.hand2={-10,48};break;
        default:break;
        }
        auto stroke=[&](Dot a,Dot b,double width,uint32 tint){
            line(px+a.x*unit,py-a.y*unit,px+b.x*unit,py-b.y*unit,tint,std::max(1.,width*unit));
        };
        auto dot=[&](Dot at,double r,uint32 c){poseDisc(px+at.x*unit,py-at.y*unit,r*unit,c);};
        const uint32 pants=tiny?icon:0x173047,shoe=tiny?icon:0xf9eed8,skin=tiny?icon:0xffc693;
        const uint32 coat=tiny?icon:0xf78e3f,cuff=tiny?icon:0xd76737,hair=tiny?icon:0x142638;
        auto leg=[&](Dot knee,Dot foot,uint32 color){
            stroke(f.waist,knee,9.,color);dot(knee,4.5,color);stroke(knee,foot,8.,color);
            const double sign=id==2?-1.:1.;
            stroke(foot,{foot.x+sign*8.,foot.y-.6},4.7,shoe);
            if(!tiny)stroke({foot.x,foot.y-2.},{foot.x+sign*9.,foot.y-2.},1.5,0x152d42);
        };
        auto arm=[&](Dot elbow,Dot hand,uint32 color){
            stroke(f.neck,elbow,8.6,color);dot(elbow,4.3,color);
            stroke(elbow,hand,6.6,color);dot(hand,3.7,skin);
        };
        leg(f.knee2,f.foot2,tiny?icon:0x254764);
        leg(f.knee1,f.foot1,pants);
        arm(f.elbow2,f.hand2,cuff);
        dot(f.waist,6.,pants);
        stroke(f.neck,f.waist,16.,coat);dot(f.neck,8.,coat);
        if(!tiny){
            stroke(f.neck,f.waist,2.1,0xffbe67);
            dot({f.neck.x-5.,f.neck.y-2.},5.,cuff);
        }
        arm(f.elbow1,f.hand1,coat);
        stroke(f.neck,f.head,6.,skin);dot(f.head,9.,skin);
        if(!tiny){
            const double turnEye=id==7?3.5:id==2?-1.6:0.;
            dot({f.head.x-2.1,f.head.y+3.6},8.6,hair);
            dot({f.head.x+2.7,f.head.y-.8},6.9,skin);
            stroke({f.head.x-6.,f.head.y+3.},{f.head.x+8.,f.head.y+turnEye*.67+6.3},4.,hair);
            stroke({f.head.x-4.,f.head.y+4.},{f.head.x-2.7,f.head.y-.1},3.7,hair);
            dot({f.head.x+5.8,f.head.y+turnEye+.3},1.05,Ink);
            dot({f.head.x+3.4,f.head.y+turnEye-2.3},1.3,0xef976f);
            stroke({f.head.x+5.,f.head.y+turnEye-4.5},{f.head.x+7.,f.head.y+turnEye-3.6},.95,0x9f5039);
            dot({f.head.x-4.3,f.head.y-1.6},2.,skin);
            if(id==6){
                stroke(f.hand1,{f.hand1.x-5.,f.hand1.y+9.},2.3,skin);
                stroke(f.hand1,{f.hand1.x+4.,f.hand1.y+10.},2.3,skin);
            }
        }
        if(id==3||id==6){
            const double u=id==3?46.:36.,v=id==3?103.:94.;
            stroke({u,v},{u+6.,v+4.},2.6,tiny?icon:White);
            stroke({u-3.,v+6.},{u,v+12.},2.6,tiny?icon:White);
            stroke({u+2.,v-6.},{u+9.,v-6.},2.6,tiny?icon:White);
        }
    };
    auto poseLandscape=[&](double px,double py,int id){
        constexpr double wide=488.,high=325.,base=277.;
        constexpr uint32 skyBands[]={0x72bcd2,0x7abfd3,0x84c4d5,0x90cad6,0x9dcfd5,0xadd5d4,
            0xbfdbd4,0xd2dfcf,0xe3e2c8,0xf0e3c2,0xf8e2b8,0xffddb0,0xffd5a5,0xffcb95};
        for(int i=0;i<14;++i)rect(px,py+16.*i,wide,16.5,skyBands[i]);
        poseDisc(px+371.,py+101.,57.,0xffecd2,.32);
        poseDisc(px+371.,py+101.,45.,0xfff1c5);
        for(int i=0;i<3;++i){
            const double u=px+119.+i*25.,v=py+68.-(i%2)*14.;
            line(u-7.,v-3.,u,v,Deep,1.6);line(u,v,u+7.,v-5.,Deep,1.6);
        }
        for(int i=0;i<4;++i){
            const double shift=std::sin(M->Seconds*.22+i)*3.;
            rect(px+20.+i*115.+shift,py+36.+(i%3)*33.,76.,2.,Ivory,.55);
            rect(px+40.+i*115.+shift,py+31.+(i%3)*33.,26.,2.,Ivory,.66);
        }
        for(int i=0;i<14;++i){
            const double h=33.+(i*13)%45;
            rect(px+i*34.,py+226.-h,35.,h,0x628994,.74);
        }
        auto wing=[&](double x,double top,int columns){
            rect(px+x,py+top,16.*columns+10.,225.-top,0xf0d6b0);
            rect(px+x-2.,py+top,16.*columns+14.,4.,0x446376);
            for(int j=0;j<3;++j)for(int i=0;i<columns;++i){
                rect(px+x+7.+16.*i,py+top+10.+15.*j,11.,9.,0x467587);
                rect(px+x+7.+16.*i,py+top+10.+15.*j,3.,9.,0x87abae);
            }
        };
        wing(8.,161.,8);wing(307.,164.,10);
        rect(px+69.,py+109.,40.,115.,0xf8ddad);
        rect(px+66.,py+106.,46.,6.,0x375469);
        rect(px+74.,py+100.,30.,6.,0x45677a);
        line(px+89.,py+100.,px+89.,py+75.,Deep,1.8);
        poseDisc(px+89.,py+134.,15.,0x325565);
        poseDisc(px+89.,py+134.,12.,Ivory);
        line(px+89.,py+134.,px+89.,py+125.,Ink,2.);
        line(px+89.,py+134.,px+95.,py+137.,Ink,2.);
        for(int i=0;i<23;++i){
            const double ht=19.+(i*29)%24;
            rect(px+8.+i*21.,py+224.-ht,11.,ht,0x2a665c);
            rect(px+3.+i*21.,py+231.-ht,19.,ht-11.,i%3?0x32736a:0x46836c);
        }
        rect(px,py+223.,wide,high-223.,0x538e75);
        rect(px,py+233.,wide,54.,0x81b28a);
        rect(px,py+242.,wide,2.,0xc4d79e);
        rect(px,py+293.,wide,32.,0x386d64);
        for(int i=0;i<26;++i){
            const double x=px+8.+i*18.,v=py+310.-(i*11)%22;
            line(x,v,x-3.,v-7.,0xa4cc94,1.7,.65);
            line(x+2.,v,x+6.,v-5.,Ice,1.5,.7);
        }
        const double shade=id==2?128.:id==4?75.:50.;
        rect(px+244.-shade,py+base-3.,shade*2.,6.,Deep,.28);
        poseFigure(id,px+244.,py+base,1.94,false,Ivory);
    };
