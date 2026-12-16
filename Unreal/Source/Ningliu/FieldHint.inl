// A near-field instrument beacon. Use the map while another activity or
// closer interaction owns the screen. No world meshes or save data needed.
if(M->bGuide&&M->ObservationContext().onFoot&&M->Contacts.nearby(M->ContactHere())<0){
    using Sites=nl::WeatherNotebook;
    const int here=Sites::nearby(pose);
    if(here>=0&&M->ToastTime<=0.&&!(M->JournalLive()&&M->JournalAlert>=0&&M->JournalUntil>M->Seconds)){
        const auto& station=Sites::site(here);
        rect(C-224.,H-164.,448.,44.,BlueBlack,.94);
        rect(C-215.,H-157.,36.,30.,Sky);
        word(TEXT("O"),C-197.,H-142.,18.,Ink,true,.5);
        word(FString::Printf(TEXT("%s  ·  %s观测"),UTF8_TO_TCHAR(station.name),UTF8_TO_TCHAR(Sites::instrument(here))),
             C-161.,H-142.,18.,Ivory,true,0.,1.,false,364.);
    }else if(here<0&&M->PC()){
        for(int site=0;site<Sites::count;++site){
            const auto& station=Sites::site(site);
            const auto& p=station.spot;
            const double d=(pose.p-p.p).len();
            if(d>41.||std::abs(pose.h-p.h)>3.5||
               (M->Goal.IsSet&&(M->Goal.Location-p.p).size2()<2.))continue;
            if(M->City.cameraFraction({pose.p,pose.h+1.34,0.},{p.p,p.h+1.35,0.},.03)<1.)continue;
            FVector2D pos;
            if(!M->PC()->ProjectWorldLocationToScreen(FNLScene::World(p.p,p.h+1.44),pos,true))continue;
            const double px=pos.X/s,py=pos.Y/s;
            if(px<118.||px>W-118.||py<215.||py>H-274.)continue;
            const double fadeByRange=.64+.36*nl::ease((41.-d)/20.);
            const uint32 accent=M->FieldBook.entry(site).seen()?Ice:Sky;
            line(px,py+12.,px,py+34.,accent,2.4,fadeByRange);
            diamond(px,py+36.,5.,accent,fadeByRange);
            rect(px-97.,py-18.,194.,36.,BlueBlack,.89*fadeByRange);
            rect(px-97.,py-18.,5.,36.,accent,fadeByRange);
            word(FString::Printf(TEXT("%d  %s   %.0f m"),site+1,UTF8_TO_TCHAR(Sites::instrument(site)),d),
                 px+2.,py,17.,Ivory,true,.5,fadeByRange,false,176.);
        }
    }
}
