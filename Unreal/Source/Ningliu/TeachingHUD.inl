// Public building directory and a scaled live plan for the current storey.
if(page==ENLPage::Directory||(page==ENLPage::Play&&M->bHUD&&M->School.active())){
    const auto& plan=M->School;
    const uint32 Accent=roam?Ice:Sun;
    const auto clockText=M->Clock();
#include "LibraryHUD.inl"
    if(page==ENLPage::Directory){
        rect(0,0,W,H,BlueBlack,.88);
        const double L=C-593,T=Y-358;
        line(L,T+72,L+1186,T+72,Pale,1,.36);
        button(4,L+1035,T,151,53,TEXT("返回"),TEXT("Esc"));
        if(!plan.active()){
            word(TEXT("室内导览"),L,T+24,38,Ivory,true);
            button(roam?506:566,L+705,T,312,53,roam?TEXT("直接进入图书馆"):TEXT("标记图书馆入口"),TEXT("7"),true);
            word(TEXT("南京信息工程大学      /      六处教学楼和图书馆"),L+249,T+29,17,Pale);
            const TCHAR* features[]={TEXT("多媒体教室"),TEXT("计算机房"),TEXT("气象实验室"),TEXT("阶梯教室"),TEXT("自习阅览室"),TEXT("研讨教室")};
            for(int j=0;j<nl::teachingCount;++j){
                const auto& a=nl::teachingSite(j);
                const double x=L+(j%3)*400,y=T+103+(j/3)*268;
                const double metres=(a.outside().p-pose.p).len();
                const int code=(roam?500:560)+j;
                const bool sel=zone(code,x,y,383,roam?161:244);
                rect(x,y,383,244,sel?0x204657:Ink,.96);
                rect(x,y,383,3,sel?Sun:Ice);
                // Each illustration is a deliberate detail from the teaching atlas.
                const int photo=36+(j*5)%16;
                pic(M->Scene.Texture(TEXT("academy.png")),x+247,y+21,111,166,(photo-36)*.0625+.0007,2306./4096.,.061,379./4096.);
                word(FString::Printf(TEXT("0%d      /      %s"),j+1,*Range(metres)),x+22,y+34,16,Ice,true);
                word(M->SchoolName(j),x+22,y+81,31,Ivory,true);
                word(features[j],x+22,y+124,18,Ivory);
                auto floors=a.auditorium()?FString(TEXT("单层  ·  阶梯座席")):
                    FString::Printf(TEXT("%d – %d 楼    /    %s"),int(a.displayLevel(0)),int(a.displayLevel(a.levels-1)),a.east?TEXT("东门"):j==nl::mingde::index?TEXT("南北楼 · 西连廊"):TEXT("南门"));
                word(floors,x+22,y+156,16,Pale);
                if(roam){
                    button(500+j,x+18,y+194,174,39,TEXT("直接进入"),FString::FromInt(j+1),sel);
                    button(560+j,x+200,y+194,164,39,TEXT("标记入口"));
                }else button(code,x+16,y+194,350,39,TEXT("标记入口"),FString::FromInt(j+1),sel);
            }
            line(L,T+650,L+1186,T+650,Pale,1,.31);
            word(roam?TEXT("数字 1 – 7   直接进楼      /      也可标记入口，步行至门前按 F"):TEXT("数字 1 – 7   在校园地图标记入口      /      到门前按 F 进入"),L,T+687,19,Ivory);
            word(TEXT("室内布局为游戏设计"),L+1186,T+687,16,Pale,false,1.);
            toast();return;
        }
    }
    if(!plan.active())return;
    const auto& b=plan.building();
    const int current=plan.here(),floor=plan.shownLevel();
    auto drawPlan=[&](double x,double y,double w,double h,bool large){
#include "MingdeHUD.inl"
        const double sx=w/b.width,sy=h/b.depth;
        auto U=[&](double a){return x+w*.5+a*sx;};
        auto Vp=[&](double q){return y+h*.5+q*sy;};
        auto box=[&](double x0,double y0,double x1,double y1,uint32 col,double alpha=1.){
            rect(U(x0),Vp(y0),sx*(x1-x0),sy*(y1-y0),col,alpha);
        };
        rect(x,y,w,h,large?0x264552:0x355261,.96);
        if(!b.auditorium()){
            const double left=-plan.innerW(),cut=plan.stairEnd();
            box(left,-plan.innerD(),cut,-plan.hall,0x325e6a);
            box(left,plan.start,cut,plan.innerD(),0x325e6a);
            for(int i=0;i<8;++i){
                const double v=Vp(plan.start+.39+i*(plan.innerD()-plan.start-1.08)/7.);
                line(U(left+.4),v,U(cut-.4),v,Ice,large?2.:1.,.4);
            }
            if(large){
                word(TEXT("电梯"),U(plan.divider()),Vp((-plan.innerD()-plan.hall)*.5),18,Ivory,true,.5,1,false,sx*4.31);
                badge(TEXT("楼梯"),U(plan.divider())-27,Vp((plan.innerD()+plan.start)*.5)-14,54,28,Ink,Ivory);
                word(b.east?TEXT("中廊"):TEXT("公共走廊"),U(0),Vp(0.),14,Pale,false,.5);
            }
        }
        for(int i=0;i<int(plan.rooms.size());++i){
            const auto& r=plan.rooms[i];
            bool isHere=current==i,target=M->GuidedRoom==i;
            const double l=U(r.a),top=Vp(r.n),width=sx*r.width(),height=sy*r.depth();
            const bool over=large&&zone(530+i,l,top,width,height);
            const uint32 fill=over?Amber:target?Sun:isHere?Ice:r.laboratory()?0x275465:r.kind==nl::RoomUse::Reading?0x415568:Ink;
            const uint32 fg=over||isHere||target?BlueBlack:Ivory;
            const double pad=large?2.:.82;
            rect(l+pad,top+pad,width-2*pad,height-2*pad,fill);
            if(!b.auditorium()&&r.kind!=nl::RoomUse::Lounge){
                const double v=Vp(r.side()*plan.hall);
                line(U(r.door-.80),v,U(r.door+.80),v,over||target?Ivory:0x7accb6,large?5.:1.6);
                if(r.width()>13.55)line(U(r.b-2.15),v,U(r.b-.686),v,Ice,large?4.:1.6);
            }
            if(large){
                const double cx=l+width*.5,cy=top+height*.5;
                if(b.auditorium()){
                    for(const auto& desk:plan.desks)box(desk.middle.x-.29,desk.middle.z-desk.width*.5,desk.middle.x+.29,desk.middle.z+desk.width*.5,Deep,.231);
                    box(r.a+.145,-4.54,r.a+.433,4.54,Deep);
                }
                int openSeats=0;
                for(int k=0;k<int(plan.chairs.size());++k)if(plan.chairs[k].room==i&&plan.chairs[k].person<0&&plan.seat!=k)++openSeats;
                bool rest=r.kind==nl::RoomUse::Lounge;
                if(!rest)word(FString::Printf(TEXT("%d%02d"),floor,r.id),cx,cy-26,24,fg,true,.5,1,false,width-11);
                word(M->RoomLabel(i,true),cx,cy+4,18,fg,true,.5,1,false,width-9);
                if(!rest)word(FString::Printf(TEXT("%d 空座"),openSeats),cx,cy+31,14,fg,false,.5,.84,false,width-11);
            }
        }
        if(plan.level==0){
            const auto e=b.threshold();
            if(b.east)line(U(e.x)-2,Vp(e.z-1.57),U(e.x)-2,Vp(e.z+1.57),Sun,large?6.:3.);
            else line(U(e.x-1.22),Vp(e.z)-1.,U(e.x+1.22),Vp(e.z)-1.,Sun,large?6.:3.);
        }
        const double xx=U(plan.pos.x),yy=Vp(plan.pos.z);
        const auto dir=nl::front(M->ViewYaw-b.yaw)*(large?19.:10.);
        line(xx,yy,xx+dir.x,yy+dir.z,BlueBlack,large?6.:4.);
        line(xx,yy,xx+dir.x,yy+dir.z,Ivory,large?3.:2.);
        diamond(xx,yy,large?9.:5.,Sun);
    };
    if(page==ENLPage::Directory){
        const double L=C-593,T=Y-358;
        const bool canLift=plan.byLift()||roam;
        word(M->SchoolName(),L,T+25,38,Ivory,true);
        word(FString::Printf(TEXT("%02d F     /     %s"),floor,M->bElevator?TEXT("电梯选层"):TEXT("楼层导览")),L+232,T+29,20,Ice,true);
        word(clockText,L+987,T+29,21,Ivory,true,1.);
        const auto tag=b.auditorium()?TEXT("阶梯教室"):canLift?TEXT("选择楼层"):TEXT("所在楼层");
        word(tag,L,T+125,21,Ivory,true);
        if(!b.auditorium())for(int i=0;i<b.levels;++i){
            const double x=L+153+i*98;
            const FString label=FString::Printf(TEXT("%d F"),int(b.displayLevel(i)));
            if(canLift)button(520+i,x,T+100,87,50,label,FString(),i==plan.level);
            else badge(label,x,T+100,86,46,i==plan.level?Sun:Deep,i==plan.level?Ink:Pale);
        }
        button(511,L+1012,T+100,174,50,TEXT("离开教学楼"),TEXT("R"));
        drawPlan(L,T+188,1186,353,true);
        diamond(L+9,T+588,8,Sun);word(TEXT("你在这里"),L+31,T+588,16,Ivory);
        rect(L+169,T+581,23,13,Ice);word(TEXT("所在教室"),L+203,T+588,16,Ivory);
        rect(L+346,T+581,23,13,Sun);word(TEXT("标记 / 出口"),L+382,T+588,16,Ivory);
        word(M->RoomLabel(current),L+1186,T+587,21,Ivory,true,1.);
        line(L,T+625,L+1186,T+625,Pale,1,.33);
        word(roam?TEXT("点击房间可直达。靠近空座按 F，按 G 切换投影，按 L 控制灯光。"):
             b.auditorium()?TEXT("靠近空座按 F，按 G 切换投影，按 L 控制灯光。"):
             canLift?TEXT("按对应数字键选楼层，也可以点击教室标记位置。"):
             plan.mingde()?TEXT("点击教室标记位置，沿标出的西连廊可到另一幢楼。"):TEXT("点击房间可标记位置。楼梯和电梯位于走廊西端，走近电梯按 F 选层。"),L,T+666,19,Ivory);
        word(TEXT("Y   关闭导览"),L+1186,T+666,17,Ice,true,1.);
        toast();return;
    }
    const double x=36.,y=36.;
    rect(x,y,309,87,BlueBlack,.87);rect(x,y,4,87,Accent);
    word(FString::Printf(TEXT("%s    /    %02d F"),*M->SchoolName(),floor),x+20,y+22,16,Accent,true);
    word(plan.between>=0?TEXT("楼梯间"):M->RoomLabel(current),x+20,y+57,21,Ivory,true,0,1,false,274.);
    rect(W-x-156,y,156,46,BlueBlack,.84);
    word(clockText,W-x-136,y+23,20,Ivory,true);
    word(weather(),W-x-16,y+23,15,Ice,false,1.);
    if(M->bGuide){
        const double my=H-198;
        rect(x,my,306,160,BlueBlack,.876);
        word(TEXT("楼层导览"),x+15,my+22,16,Ivory,true);
        word(TEXT("Y"),x+288,my+22,16,Accent,true,1.);
        drawPlan(x+15,my+44,276,77,false);
        FString detail=M->GuidedRoom>=0?FString(TEXT("前往   "))+M->RoomLabel(M->GuidedRoom):
            plan.seat>=0?TEXT("A / D   换座     空格   起身"):roam?TEXT("Q   漫游面板       R   出楼"):TEXT("R   直接出楼");
        word(detail,x+15,my+139,15,Ice,true,0,1.,false,278.);
        const auto hint=M->SchoolHint();
        const double ww=nl::clamp(hint.Len()*13.+49.,306.,594.);
        rect(C-ww*.5,H-91,ww,50,BlueBlack,.85);
        word(hint,C,H-67,18,Ivory,true,.5,1.,false,ww-29.);
    }
    toast();return;
}
