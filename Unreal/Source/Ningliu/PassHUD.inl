// A single contextual panel under the clock. Fade when leaving a reader.
if(!M->bRide){
    using Pass=nl::MetroPass;
    const auto& sim=*M->Sim;
    const auto& pass=sim.metro;
    const int reader=driving<0?M->City.gateAt(pose,3.85):-1;
    const int post=M->GuardHere();
    if(reader>=0){
        const auto& bank=M->City.gates[reader];
        const auto depth=bank.depth(pose.p);
        const double u=bank.across(pose.p);
        const int lane=bank.nearest(u);
        const bool correct=bank.allowed(lane,pass.inside()?1:-1);
        const bool centered=std::abs(u-bank.laneCenter(lane))<=bank.halfWidth(lane)+.035;
        const bool active=pass.live()&&pass.bank==reader;
        const bool opened=active&&pass.phase==Pass::Open;
        const bool close=std::abs(depth)<=nl::TicketBank::readerRange;
        const double x=W-margin-325.,y=margin+67.;
        const uint32 hue=active?pass.crossed||opened?0x70f5be:Sun:!correct?0xff9376:pass.inside()?Amber:Ice;
        rect(x,y,325,148,BlueBlack,.941);rect(x,y,4,148,hue);
        badge(TEXT("S8"),x+19,y+16,39,24,hue,Ink);
        word(TEXT("乘车码"),x+69,y+28,16,Ivory,true);
        word(M->TripStation(bank.station)+TEXT("站"),x+307,y+28,15,Pale,false,1);
        FString status,hint;
        if(active){
            if(pass.crossed){status=pass.dir>0?TEXT("已出站"):TEXT("已进站");hint=TEXT("请继续前行");}
            else if(pass.phase==Pass::Checking){status=TEXT("正在验码");hint=TEXT("请稍候");}
            else if(pass.phase==Pass::Opening){status=TEXT("正在开闸");hint=TEXT("绿灯亮起后通行");}
            else if(opened){status=TEXT("请通过");hint=M->bAutoExit?TEXT("自动出站已继续"):TEXT("按 W 向前走");}
            else {status=TEXT("闸门关闭中");hint=TEXT("请重新刷码");}
        }else if(!correct){status=TEXT("此通道反向");hint=TEXT("请改走中间通道");}
        else if(!pass.funded()){status=TEXT("余额不足");hint=TEXT("C  打开交通卡");}
        else if(!centered){status=TEXT("请对准通道");hint=TEXT("靠近中间的宽闸机");}
        else {
            status=close?pass.inside()?TEXT("刷码出站"):TEXT("刷码进站"):TEXT("请靠近闸机");
            hint=lane?lane>0?TEXT("出站通道"):TEXT("进站通道"):TEXT("双向通道");
        }
        if(!active&&pass.funded()&&correct&&centered&&close)badge(TEXT("F"),x+20,y+59,39,36,hue,Ink);
        word(status,x+(!active&&pass.funded()&&correct&&centered&&close?73.:20.),y+76,24,hue,true,0,1,false,169.);
        word(hint,x+306,y+77,15,Pale,false,1,1.,false,121.);
        const bool last=active&&pass.crossed&&pass.dir>0;
        const FString detail=last?M->TripStation(pass.lastOrigin)+TEXT("  →  ")+M->TripStation(pass.lastExit):
            pass.inside()?TEXT("进站记录   /   ")+M->TripStation(pass.origin):TEXT("刷码后可前往站台乘车");
        word(detail,x+20,y+120,15,Ivory,false,0,1,false,206.);
        word(FString::Printf(TEXT("余额 %d 元"),pass.balance),x+306,y+120,14,Pale,false,1);
        if(active){
            double progress=pass.phase==Pass::Checking?.45*pass.time/.39:pass.phase==Pass::Opening?.45+.55*pass.slide:
                pass.phase==Pass::Closing?pass.slide:pass.crossed?1.:1.-pass.time/5.5;
            rect(x+4,y+144,321*nl::clamp(progress,0.,1.),4,hue);
        }
    }else if(post>=0){
        const bool mounted=M->Bikes.valid(driving);
        const bool permit=M->Bikes.hasPermit(driving);
        const bool rush=M->Bikes.canRush(sim,post,roam);
        const bool local=M->City.guards[post].internal();
        const bool approved=sim.escort>=0&&!sim.forcing;
        const uint32 hue=sim.forcing?0xff8b6a:approved||permit||!mounted?Ice:Sun;
        const double x=W-margin-306.,y=margin+66.;
        rect(x,y,306,112,BlueBlack,.92);rect(x,y,4,112,hue);
        word(M->GateName(post),x+20,y+23,17,Ivory,true);
        word(TEXT("保安执勤"),x+286,y+23,15,Pale,false,1);
        word(sim.forcing?TEXT("强行通过中"):approved?TEXT("单次推行已登记"):!mounted?TEXT("步行可通过"):
             permit?TEXT("共享车   /   限校内"):TEXT("自有车   /   无通行证"),x+20,y+56,21,hue,true);
        word(!mounted?TEXT("E   咨询保安"):sim.forcing?TEXT("A / D   控制方向"):approved?TEXT("W   推行通过"):
            rush?TEXT("E   正常查验         X   闯卡"):local&&permit?TEXT("车辆已核验，请通行"):
            TEXT("E   查验通行证       F   下车"),x+20,y+91,16,Ivory);
    }
}
