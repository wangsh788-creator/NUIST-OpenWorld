// Inside ANingliuHUD::DrawHUD, immediately after PassHUD.inl. Mode holds
// nl::TrackTrial Track and ticks it off the same clock used for movement.
if(!M->bRide&&!M->Flight.flying&&driving<0&&!M->School.active()&&!M->Bikes.toss.active()){
    const auto& trial=M->Track;
    using TrackEvent=nl::TrackTrial::Event;
    const bool onLane=nl::TrackTrial::onTrack(pose);
    const bool done=!trial.active()&&trial.displayLeft>0.;
    const bool result=done&&trial.last==TrackEvent::Finish;
    if(trial.active()&&M->PC()&&trial.progress>.80){
        FVector2D a,b;
        const auto p=trial.startLine(nl::TrackTrial::inner),q=trial.startLine(nl::TrackTrial::outer);
        if(M->PC()->ProjectWorldLocationToScreen(FNLScene::World(p.p,p.h+.061),a,true)&&
           M->PC()->ProjectWorldLocationToScreen(FNLScene::World(q.p,q.h+.061),b,true)){
            const double mid=(a.X+b.X)*.5/s,posY=(a.Y+b.Y)*.5/s;
            if(mid>0&&mid<W&&posY>0&&posY<H){
                line(a.X/s,a.Y/s,b.X/s,b.Y/s,Sun,3.,.89);
                badge(TEXT("终点"),mid-32.,posY-36.,64.,29.,Sun,BlueBlack);
            }
        }
    }
    if(trial.active()||done||onLane){
        const auto trackTime=[](double seconds){
            const int32 t=int32(std::round(nl::clamp(seconds,0.,999999.)*100.));
            return FString::Printf(TEXT("%02d:%02d.%02d"),t/6000,t/100%60,t%100);
        };
        const auto bestTime=trial.best>0.?trackTime(trial.best):FString(TEXT("--:--.--"));
        const double tx=W-margin-326.,ty=margin+66.;
        const bool detail=trial.active()||result;
        const double tall=detail?164.:80.;
        const uint32 accent=result&&trial.record?Sun:done&&!result?0xffab83:0x72e4cf;
        rect(tx,ty,326.,tall,BlueBlack,.92);rect(tx,ty,4.,tall,accent);
        word(TEXT("中苑主田径场"),tx+17,ty+19,15,Ice,true);
        word(FString(TEXT("最佳  "))+bestTime,tx+309,ty+19,14,Pale,false,1.);
        if(detail){
            const TCHAR* heading=trial.direction>0?TEXT("顺时针"):trial.direction<0?TEXT("逆时针"):TEXT("任选方向");
            word(trackTime(trial.elapsed),tx+17,ty+55,30,Ivory,true);
            word(result?trial.record?TEXT("新纪录"):TEXT("完赛"):heading,tx+310,ty+55,18,accent,true,1.);
            for(int segment=0;segment<4;++segment){
                const double lx=tx+18.+74.*segment;
                const double fraction=nl::clamp(4.*trial.progress-segment,0.,1.);
                rect(lx,ty+82,69.,5.,0x365360);
                if(fraction>0.)rect(lx,ty+82,69.*fraction,5.,accent);
                const auto stamp=segment<trial.completed?
                    FString::Printf(TEXT("%.2f"),trial.splits[segment]):FString::Printf(TEXT("%d/4"),segment+1);
                word(stamp,lx+34.,ty+105,14,segment<trial.completed?Ivory:Pale,false,.5,1.,false,66.);
            }
            line(tx+18,ty+122,tx+309,ty+122,White,1.,.19);
            word(result?TEXT("H  再跑一圈"):TEXT("H  结束计时"),tx+18,ty+143,15,Ice,true);
            const auto percent=FString::Printf(TEXT("%d%%"),int(trial.progress*100.+1.e-7));
            word(result?TEXT("四段用时 · 秒"):*percent,tx+309,ty+143,14,Pale,false,1.);
        }else{
            const TCHAR* hint=TEXT("H   开始一圈  ·  可任选方向");
            if(done)switch(trial.last){
                case TrackEvent::LeftTrack:hint=TEXT("离开跑道，本圈未计入");break;
                case TrackEvent::Teleport:hint=TEXT("位置发生跳变，本圈未计入");break;
                case TrackEvent::Reverse:hint=TEXT("中途折返，本圈未计入");break;
                case TrackEvent::Interrupted:hint=TEXT("跑步已中断，本圈未计入");break;
                default:hint=TEXT("计时已结束");break;
            }
            word(hint,tx+17,ty+53,18,done?accent:Ivory,true,0.,1.,false,295.);
        }
    }
}
