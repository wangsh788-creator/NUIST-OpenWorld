// Active challenge takes over only the play HUD. Menus and the camera use
// the original canvas. All positions use the enclosing canvas scale s.
if(page==ENLPage::Play&&M->Sports.active()){
    using SportMode=nl::sports::Mode;
    using SportPhase=nl::sports::Phase;
    using SportCall=nl::sports::Call;
    const auto& play=M->Sports;
    const auto& venue=play.field;
    const bool dash=play.mode==SportMode::Sprint,pen=play.mode==SportMode::Penalty;
    const bool weave=play.mode==SportMode::Weave,timed=dash||weave;
    const bool small=W*s<1190.||W<1.48*H;
    const double pad=small?25.:margin;
    const double unit=small?1.165:1.;
    const double leftW=358.*unit,rightW=291.*unit;
    const double side=W-pad-rightW,panH=113.*unit;
    const double footer=H-pad-95.*unit;
    constexpr uint32 mint=0x70e5c1,coral=0xff9767,navy=0x113b4b;
    const auto stamp=[](double sec){
        if(sec<=0.)return FString(TEXT("—"));
        return FString::Printf(TEXT("%.2f 秒"),sec);
    };
    const auto project=[&](nl::V world,double h,FVector2D& screen){
        if(!M->PC()||!M->PC()->ProjectWorldLocationToScreen(FNLScene::World(world,h),screen,true))return false;
        screen/=s;
        if(screen.X<pad||screen.X>W-pad||screen.Y<pad||screen.Y>footer-10.)return false;
        return screen.Y>pad+panH+16.||(screen.X>pad+leftW+8.&&screen.X<side-8.);
    };
    const auto projectedRing=[&](FVector2D q,double radius,uint32 colour){
        for(int k=0;k<24;++k){
            const double a=k*nl::tau/24.,b=(k+1)*nl::tau/24.;
            line(q.X+radius*std::cos(a),q.Y+radius*std::sin(a),
                 q.X+radius*std::cos(b),q.Y+radius*std::sin(b),colour,2.55,.93);
        }
    };
    // These marks share the actual sports simulation and field transform.
    if(dash&&!play.finished()){
        const auto p=venue.world(play.paceX(),play.startLine+play.paceDistance());
        FVector2D q;
        if(project(p,venue.base+2.23,q)&&q.Y>pad+panH+33.&&q.X>pad+56.&&q.X<W-pad-56.)
            badge(play.prior>0.?TEXT("最佳配速"):TEXT("领跑同学"),q.X-52.,q.Y-16.,104.,32.,Sun,BlueBlack);
    }
    if(weave&&!play.finished()&&play.passed<play.gates){
        const auto g=play.gate(play.passed);
        FVector2D a,b,t;
        if(project(venue.world(g.x-play.gateHalf,g.z),venue.base+.16,a)&&
           project(venue.world(g.x+play.gateHalf,g.z),venue.base+.16,b))
            line(a.X,a.Y,b.X,b.Y,mint,4.1,.91);
        if(project(venue.world(g.x,g.z),venue.base+1.16,t)&&t.X>pad+58.&&t.X<W-pad-58.){
            const FString id=FString::Printf(TEXT("%d  /  5"),play.passed+1);
            badge(id,t.X-39.,t.Y-14.,78.,28.,mint,BlueBlack);
        }
    }
    if(pen&&play.aiming()){
        const auto bonus=play.target();
        FVector2D t,e;
        if(project(venue.world(bonus.x,play.end*venue.length),venue.base+bonus.z,t)&&
           project(venue.world(bonus.x+play.bonusRadius,play.end*venue.length),venue.base+bonus.z,e)){
            const double rad=nl::clamp((t-e).Size(),14.,82.);
            projectedRing(t,rad,Sun);
            word(TEXT("+2"),t.X,t.Y,17.,Sun,true,.5,.98,true);
        }
    }
    if(play.holding()){
        const auto path=play.preview();
        const bool goal=path.outcome==SportCall::Goal||path.outcome==SportCall::Target;
        const uint32 colour=goal?mint:Sun;
        for(int j=1;j<path.count;++j){
            const auto& ball=path.samples[j];
            FVector2D q;
            if(!project(venue.world(ball.p.x,ball.p.z),venue.base+ball.height,q))continue;
            const double r=3.45-j*.046;
            rect(q.X-r-1.,q.Y-r-1.,2*r+2.,2*r+2.,BlueBlack,.57);
            rect(q.X-r,q.Y-r,2*r,2*r,colour,.93);
        }
    }
    const TCHAR* gameTitle=dash?TEXT("百米计时"):weave?TEXT("绕桩射门"):pen?TEXT("五球点球赛"):TEXT("自由射门");
    const TCHAR* location=venue.site==nl::sports::Site::Main?TEXT("中苑主田径场"):TEXT("风云赛场");
    rect(pad,pad,leftW,panH,BlueBlack,.93);rect(pad,pad,5.,panH,mint);
    rect(side,pad,rightW,panH,BlueBlack,.93);rect(side,pad,rightW,4.,Sun);
    word(gameTitle,pad+19.*unit,pad+21.*unit,17.*unit,mint,true);
    word(location,pad+leftW-18.*unit,pad+21.*unit,15.*unit,Ice,false,1.);
    const FString stat=timed?FString::Printf(TEXT("%.2f"),play.total()):
        pen?FString::Printf(TEXT("%d / 10"),play.score):FString::Printf(TEXT("%d / %d"),play.goals,play.taken);
    word(stat,pad+18.*unit,pad+57.*unit,34.*unit,Ivory,true,0.,1.,false,137.*unit);
    word(timed?TEXT("秒"):pen?TEXT("积分"):TEXT("进球 / 射门"),pad+leftW-19.*unit,
         pad+58.*unit,16.*unit,Pale,false,1.);
    const double meterX=pad+19.*unit,meterY=pad+89.*unit,meterW=leftW-38.*unit;
    if(dash){
        rect(meterX,meterY,meterW,7.*unit,0x385968);
        rect(meterX,meterY,meterW*play.distance/100.,7.*unit,mint);
        for(int j=1;j<4;++j)rect(meterX+meterW*j/4.,meterY-1.,2.,7.*unit+2,Ivory,.8);
    }else if(pen||weave){
        for(int j=0;j<5;++j){
            const auto result=play.shots[j];
            const uint32 col=weave?(j<play.passed?mint:0x415f6f):
               result==SportCall::Target?Sun:result==SportCall::Goal?mint:result==SportCall::Open?0x415f6f:coral;
            const double x=meterX+j*meterW/5.;
            rect(x,meterY,meterW/5.-4.,7.*unit,col);
            if(j==(weave?play.passed:play.taken)&&!play.finished())rect(x,meterY+9.*unit,meterW/5.-4.,2.,Ivory);
        }
    }else{
        word(FString::Printf(TEXT("连进 %d 球     最长 %d 球"),play.combo,play.maxCombo),meterX,
             meterY+4.*unit,15.*unit,Pale);
    }
    const double xR=side+17.*unit,endR=W-pad-17.*unit;
    const auto row=[&](double y,const FString& label,const FString& value,uint32 colour){
        word(label,xR,pad+y*unit,15.*unit,Pale,false,0.,1.,false,113.*unit);
        word(value,endR,pad+y*unit,17.*unit,colour,true,1.,1.,false,140.*unit);
    };
    if(dash){
        row(25.,TEXT("剩余距离"),FString::Printf(TEXT("%.1f 米"),100.-play.distance),Ivory);
        row(56.,TEXT("当前速度"),FString::Printf(TEXT("%.1f 米/秒"),M->Sim->motion),Ice);
        row(87.,TEXT("最佳成绩"),stamp(play.bestTime()),Sun);
    }else if(weave){
        row(25.,TEXT("通过标志门"),FString::Printf(TEXT("%d / 5"),play.passed),Ivory);
        row(56.,TEXT("失球罚时"),FString::Printf(TEXT("+ %.0f 秒"),play.penalty),Ice);
        row(87.,TEXT("最佳成绩"),stamp(play.bestTime()),Sun);
    }else if(pen){
        row(25.,TEXT("射门次数"),FString::Printf(TEXT("%d / 5"),play.taken),Ivory);
        row(56.,TEXT("进球"),FString::Printf(TEXT("%d 球"),play.goals),Ice);
        row(87.,TEXT("场地最佳"),FString::Printf(TEXT("%d 分"),play.records.penalty[play.venue()]),Sun);
    }else{
        const auto goal=nl::V{0.,play.end*venue.length};
        row(25.,TEXT("目标"),play.end>0?TEXT("北侧球门"):TEXT("南侧球门"),Ivory);
        row(56.,TEXT("球门距离"),FString::Printf(TEXT("%.1f 米"),(goal-play.feet).len()),Ice);
        row(87.,TEXT("命中率"),play.taken?FString::Printf(TEXT("%.0f%%"),100.*play.goals/play.taken):FString(TEXT("—")),Sun);
    }
    if(weave&&!play.finished()&&play.passed<play.gates){
        // A small oriented route diagram remains useful after walking past a gate.
        const double sx=pad+67.*unit,sy=pad+panH+21.*unit;
        rect(pad,sy,134.*unit,203.*unit,BlueBlack,.83);
        for(int j=0;j<play.gates;++j){
            const auto g=play.gate(j);
            const double xx=sx+9.*unit*g.x*play.end,y=sy+(152.-j*28.)*unit;
            const auto colour=j<play.passed?0x658d96u:j==play.passed?mint:Ice;
            line(xx-15.*unit,y,xx+15.*unit,y,colour,2.1,.93);
            for(int edge:{-1,1})rect(xx+edge*15.*unit-2.5,y-4.,5.,8.,colour);
        }
        const double px=sx+nl::clamp(play.feet.x*play.end*9.,-59.,59.)*unit;
        const double py=sy+nl::clamp(152.-(play.feet.z*play.end-venue.length+33.)*5.6,12.,193.)*unit;
        rect(px-4.,py-4.,8.,8.,Sun);
        word(TEXT("球门"),sx,sy+14.*unit,14.*unit,Ice,true,.5);
    }
    if(dash&&play.passed>0&&!play.finished()){
        for(int j=0;j<play.passed;++j){
            const double y=pad+panH+(10.+35.*j)*unit;
            rect(pad,y,188.*unit,34.*unit,BlueBlack,.87);
            word(FString::Printf(TEXT("%d 米"),25*(j+1)),pad+15.*unit,y+17.*unit,15.*unit,Ice);
            word(stamp(play.splits[j]),pad+175.*unit,y+17.*unit,16.*unit,Ivory,true,1.);
        }
    }
    const auto resultName=[&]()->const TCHAR*{
        switch(play.call){
        case SportCall::Goal:return TEXT("进球");
        case SportCall::Target:return TEXT("命中奖励区    +2");
        case SportCall::Save:return TEXT("守门员扑出");
        case SportCall::Post:return TEXT("击中门框");
        case SportCall::High:return TEXT("高出横梁");
        case SportCall::Wide:return TEXT("偏出球门");
        case SportCall::Short:return TEXT("力度不足");
        default:return TEXT("");
        }
    };
    if(play.pending()){
        const auto value=int(std::ceil(play.wait-.00001));
        rect(C-90.*unit,H*.317-49.*unit,180.*unit,98.*unit,BlueBlack,.85);
        word(FString::Printf(TEXT("%d"),std::max(1,value)),C,H*.317,58.*unit,Sun,true,.5);
    }else if(play.phase==SportPhase::Settled||(play.phase==SportPhase::Flight&&play.call==SportCall::Post)){
        const bool got=play.call==SportCall::Goal||play.call==SportCall::Target;
        const double y=pad+panH+40.*unit;
        rect(C-131.*unit,y-23.*unit,262.*unit,46.*unit,BlueBlack,.93);
        word(resultName(),C,y,21.*unit,got?mint:coral,true,.5);
    }else if(timed&&play.flash>0.&&play.passed==0&&!play.finished()){
        word(TEXT("出发"),C,H*.29,38.*unit,mint,true,.5,1.,true);
    }
    if(play.finished()){
        const double y=H*.57,hw=263.*unit;
        rect(C-hw,y-98.*unit,2*hw,196.*unit,BlueBlack,.947);
        rect(C-hw,y-98.*unit,2*hw,4.*unit,play.personal?Sun:mint);
        word(play.personal?TEXT("刷新最佳成绩"):TEXT("挑战完成"),C,y-61.*unit,24.*unit,play.personal?Sun:mint,true,.5);
        word(pen?FString::Printf(TEXT("%d 分    ·    进球 %d 个"),play.score,play.goals):stamp(play.total()),C,
             y-10.*unit,35.*unit,Ivory,true,.5);
        if(dash){
            for(int j=0;j<4;++j){
                const double x=C+(j-1.5)*113.*unit;
                word(FString::Printf(TEXT("%d 米"),(j+1)*25),x,y+35.*unit,14.*unit,Ice,true,.5);
                word(stamp(play.splits[j]),x,y+61.*unit,17.*unit,Ivory,true,.5);
            }
        }else{
            const auto detail=pen?FString::Printf(TEXT("命中奖励区 %d 次     最佳 %d 分"),play.score-play.goals,play.records.penalty[play.venue()]):
                FString::Printf(TEXT("绕桩和射门 %.2f 秒     罚时 %.0f 秒"),play.elapsed,play.penalty);
            word(detail,C,y+52.*unit,18.*unit,Ice,false,.5);
        }
    }
    const double bottomW=std::min(W-2.*pad,(small?815.:840.)*unit);
    const double bx=C-bottomW*.5;
    rect(bx,footer,bottomW,95.*unit,BlueBlack,.941);
    FString primary,secondary;
    if(play.finished()){
        primary=dash?TEXT("R  再跑一次          H  离开跑道"):TEXT("R  再来一次         E  切换项目         H  结束练习");
        secondary=M->bSandbox?TEXT("自由漫游的成绩只保留到本次漫游结束"):TEXT("本场最佳成绩会随旅程保存");
    }else if(dash){
        primary=play.pending()?TEXT("准备起跑     按住 Shift 和 W，倒数结束后出发"):TEXT("Shift + W  冲刺     A / D  调整方向     留在白线内");
        secondary=FString::Printf(TEXT("第 %d 道       黄衣同学作配速参考       R  重新起跑       V  视角       H  结束"),8-play.lane);
    }else{
        if(play.pending())primary=TEXT("通过五道锥桶门，再向前方球门射门");
        else if(weave&&play.passed<play.gates){
            primary=play.missedGate?TEXT("漏过标志门，向后退几步再穿过高亮区域"):
                TEXT("WASD  带球穿过高亮标志门     Shift  加速     每次射偏加 3 秒");
        }else if(play.holding()){
            primary=FString::Printf(TEXT("松开左键射门     %s     力度 %d%%     A / D 调弧线 %+.0f%%"),
                play.loft?TEXT("挑射"):TEXT("正脚背"),int(play.power*100.+.5),play.curve*100.);
            const double w=bottomW-54.*unit,y=footer+44.*unit;
            rect(bx+27.*unit,y,w,7.*unit,navy);
            rect(bx+27.*unit,y,w*play.power,7.*unit,mint);
        }else if(!play.aiming())primary=TEXT("观察球路    落球后自动回到脚下");
        else if(!play.canKick())primary=TEXT("球在边线外，往场内走几步再射门");
        else primary=FString::Printf(TEXT("鼠标瞄准     左键蓄力，松开射门     右键切换%s     %s"),
            play.loft?TEXT("正脚背"):TEXT("挑射"),pen?TEXT("进球 1 分，金圈 2 分"):TEXT("WASD 带球"));
        secondary=FString::Printf(TEXT("E  切换到%s        R  %s        V  视角        H  结束练习"),
            pen?TEXT("绕桩射门"):weave?TEXT("自由射门"):TEXT("五球点球赛"),
            pen||weave?TEXT("重新挑战"):TEXT("取回足球"));
    }
    word(primary,C,footer+24.*unit,19.*unit,Ivory,true,.5,1.,false,bottomW-36.);
    word(secondary,C,footer+70.*unit,16.*unit,Ice,false,.5,1.,false,bottomW-36.);
    if(M->ToastTime>0.)word(M->Toast,C,footer-27.,17.*unit,Sun,true,.5,1.,true,bottomW-38.);
    return;
}
