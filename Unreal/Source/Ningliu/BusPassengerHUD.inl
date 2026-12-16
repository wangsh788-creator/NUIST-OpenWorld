// DrawHUD, after CourtHUD.inl and before the S8 branch. Only the passenger
// view replaces the normal navigation layer. At a curb the rest is unchanged.
if(hasLine&&(linePassenger||nl::busui::valid(loopContext.stop)||campusLine.state.waiting>=0)){
    const nl::busui::RideLayout seatHUD(W,H,margin);
    const auto& lineState=campusLine.state;
    if(linePassenger){
        const auto& info=seatHUD.info;
        const auto runLeg=nl::busui::leg(campusLine);
        const bool docked=campusLine.currentStop()>=0;
        const int current=docked?campusLine.currentStop():runLeg.to;
        const int booked=lineState.exitStop;
        const bool delayed=campusLine.yielding();
        const uint32 lineTone=docked?lineGold:lineTeal;
        rect(info.x,info.y,info.w,info.h,lineDark,.93);
        rect(info.x,info.y,5.,info.h,lineTone);
        badge(TEXT("E1"),info.x+19.,info.y+14.,47.,29.,lineTone,Ink);
        word(TEXT("东苑环线"),info.x+78.,info.y+28.,17,Ivory,true);
        word(delayed?TEXT("临时让行"):loopEta(current),info.right()-19.,info.y+28.,17,lineTone,true,1.);
        word(docked?TEXT("本站"):TEXT("下一站"),info.x+19.,info.y+72.,17,Ice,true);
        word(loopName(current),info.x+92.,info.y+70.,27,Ivory,true,0,1.,false,306.);
        const FString destination=M->BusRelief.offered(campusLine)?
            FString::Printf(TEXT("R  回站台    ·    %d 秒后调度"),M->BusRelief.secondsLeft()):lineState.requested?
            FString(TEXT("预约下车   "))+loopName(booked):FString(TEXT("按 M 打开地图，选择下车站"));
        word(destination,info.x+19.,info.y+108.,15,lineState.requested?lineGold:Pale,true,0,1.,false,298.);
        if(lineState.requested&&!delayed&&booked!=current)
            word(loopEta(booked),info.right()-18.,info.y+108.,15,lineGold,true,1.);
        rect(W-margin-239.,margin,239.,51.,BlueBlack,.88);
        word(M->Clock(),W-margin-219.,margin+25.,21,Ivory,true);
        word(weather(),W-margin-115.,margin+25.,16,Pale,true,.5);
        word(TEXT("Tab"),W-margin-17.,margin+25.,15,Ice,true,1.);
        const auto& mini=seatHUD.map;
        rect(mini.x-3.,mini.y-41.,mini.w+6.,mini.h+44.,BlueBlack,.91);
        word(TEXT("东苑环线"),mini.x+11.,mini.y-21.,16,Ivory,true);
        word(TEXT("M  选站"),mini.right()-12.,mini.y-21.,15,lineGold,true,1.);
        localMap(mini.x,mini.y,mini.w,mini.h,campusLine.pose().p,540.,false);
        const auto& route=seatHUD.strip;
        rect(route.x,route.y,route.w,route.h,lineDark,.94);
        const auto& marks=seatHUD.stations;
        const double railY=marks[0].z;
        line(marks[0].x,railY,marks[5].x,railY,0x416073,4.);
        line(marks[0].x,railY,marks[1].x,railY,lineTeal,4.,.55);
        const double vehicleX=nl::mix(marks[0].x,marks[1].x,runLeg.fraction);
        line(marks[0].x,railY,vehicleX,railY,lineTeal,4.);
        for(int i=0;i<nl::busui::count;++i){
            const int id=(runLeg.from+i)%nl::busui::count;
            const auto pt=marks[i];
            const bool target=id==booked;
            const bool now=id==current;
            const uint32 tone=target?lineGold:now?lineTeal:Pale;
            if(target||now)rect(pt.x-10.,pt.z-10.,20.,20.,lineDark);
            const double r=target||now?6.:4.;
            rect(pt.x-r,pt.z-r,r*2.,r*2.,tone);
            const auto header=target?FString(TEXT("已预约")):i==0?FString(docked?TEXT("本站"):TEXT("上一站")):
                i==1?FString(TEXT("下一站")):FString::Printf(TEXT("%02d"),id+1);
            word(header,pt.x,route.y+21.,14,tone,target||now,.5);
            word(loopName(id),pt.x,route.y+76.,16,now?Ivory:tone,now||target,.5,1.,false,route.w/6.-9.);
            const FString due=docked&&i==0?loopEta(id):!docked&&i==0?FString(TEXT("已驶离")):
                delayed?FString(TEXT("待通行")):FString(TEXT("约 "))+loopClock(campusLine.eta(id));
            word(due,pt.x,route.y+99.,13,target?lineGold:Ice,false,.5,1.,false,route.w/6.-9.);
        }
        if(!docked)diamond(vehicleX,railY,7.,Ivory);
        const auto& keys=seatHUD.actions;
        rect(keys.x,keys.y,keys.w,keys.h,BlueBlack,.94);
        badge(TEXT("F"),keys.x+14.,keys.y+10.,28.,28.,lineGold,Ink);
        word(loopVerb(loopAction),keys.x+52.,keys.y+24.,16,Ivory,true);
        word(TEXT("M  选择站点"),keys.x+keys.w*.37,keys.y+24.,15,Ice,true,.5);
        word(M->bFirst?TEXT("V  车外视角"):TEXT("V  乘客视角"),keys.x+keys.w*.61,keys.y+24.,15,Ice,true,.5);
        word(TEXT("鼠标  环顾"),keys.right()-20.,keys.y+24.,15,Pale,false,1.);
        toast();
        return;
    }
    if(nl::busui::valid(loopContext.stop)){
        const auto& waitBox=seatHUD.wait;
        const int site=loopContext.stop;
        const auto time=nl::busui::estimate(campusLine,site);
        const bool inQueue=lineState.waiting==site;
        const bool missed=time.phase==nl::busui::Estimate::Phase::Closing;
        const uint32 tone=inQueue?lineGold:lineTeal;
        rect(waitBox.x,waitBox.y,waitBox.w,waitBox.h,lineDark,.94);
        rect(waitBox.x,waitBox.y,4.,waitBox.h,tone);
        badge(TEXT("E1"),waitBox.x+15.,waitBox.y+13.,39.,25.,tone,Ink);
        word(loopName(site),waitBox.x+65.,waitBox.y+25.,18,Ivory,true,0.,1.,false,158.);
        word(inQueue?TEXT("候车中"):TEXT("东苑环线"),waitBox.right()-15.,waitBox.y+25.,14,tone,true,1.);
        const FString forecast=missed?FString(TEXT("下一班约 "))+loopClock(time.board):loopEta(site);
        word(campusLine.yielding()?TEXT("车辆让行中"):*forecast,waitBox.x+16.,waitBox.y+66.,23,Ivory,true);
        word(inQueue?TEXT("开门后自动上车"):TEXT("M  查看站点"),waitBox.right()-15.,waitBox.y+66.,14,Pale,false,1.);
        line(waitBox.x+15.,waitBox.y+90.,waitBox.right()-15.,waitBox.y+90.,White,1.,.2);
        badge(loopContext.fallback()?TEXT("J"):TEXT("F"),waitBox.x+16.,waitBox.y+101.,26.,25.,tone,Ink);
        word(loopVerb(loopAction),waitBox.x+52.,waitBox.y+114.,16,Ivory,true);
        if(inQueue)word(TEXT("J   快进候车"),waitBox.right()-15.,waitBox.y+114.,15,Ice,true,1.);
    }
}
