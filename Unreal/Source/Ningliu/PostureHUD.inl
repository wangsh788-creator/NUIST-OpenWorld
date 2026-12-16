if(page==ENLPage::Postures){
    const double l=C-557.,t=Y-331.,a=l+30.,b=l+540.;
    const int selected=M->PoseMenu.cursor,active=M->Sim->posture.goal();
    const auto entry=nl::postureLabel(selected);
    const auto status=M->PostureStatus(selected);
    const bool same=selected==active;
    const bool ready=status==nl::PostureAccess::Ready||same;
    auto poseWord=[&](const FString& text,double u,double v,double size,uint32 tint,double maxWidth,bool strong=false,double anchor=0.){
        word(text,u,v,size,tint,strong,anchor,1.,false,maxWidth);
    };
#include "PostureArt.inl"
    rect(0.,0.,W,H,BlueBlack,.57);
    rect(l+8.,t+11.,1114.,662.,BlueBlack,.36);
    rect(l,t,1114.,662.,BlueBlack,.984);
    rect(l,t,1114.,4.,Ice);
    rect(a,t+28.,5.,34.,Sun);
    poseWord(TEXT("日常动作"),a+20.,t+44.,31.,Ivory,166.,true);
    poseWord(TEXT("校园生活"),a+180.,t+48.,18.,Ice,102.,true);
    poseWord(TEXT("当前"),b,t+46.,18.,Pale,45.);
    poseWord(UTF8_TO_TCHAR(nl::postureLabel(active).title),b+55.,t+45.,21.,Amber,138.,true);
    const bool leave=zone(949,l+941.,t+21.,143.,49.);
    rect(l+941.,t+21.,143.,49.,leave?Ice:Deep);
    poseWord(TEXT("返回   Esc"),l+1012.5,t+45.,19.,leave?Ink:Ivory,129.,true,.5);
    poseLandscape(a,t+89.,selected);
    rect(a,t+414.,488.,132.,Deep);
    rect(a,t+414.,5.,132.,ready?Ice:Sun);
    poseWord(UTF8_TO_TCHAR(entry.title),a+21.,t+451.,30.,Ivory,202.,true);
    poseWord(UTF8_TO_TCHAR(entry.clue),a+468.,t+454.,17.,Amber,239.,true,1.);
    poseWord(UTF8_TO_TCHAR(entry.story),a+21.,t+508.,21.,Pale,450.);
    for(int i=0;i<8;++i){
        const int code=941+i;
        const double x=b+(i%2)*278.,y=t+89.+(i/2)*117.;
        const bool hot=zone(code,x,y,266.,106.);
        const bool focus=selected==i,here=active==i;
        const bool available=here||M->PostureStatus(i)==nl::PostureAccess::Ready;
        const uint32 fill=focus?(available?Ice:Amber):hot?0x214557:Deep;
        const uint32 text=focus?Ink:available?Ivory:Pale;
        const uint32 accent=focus?Ink:available?Ice:Amber;
        rect(x,y,266.,106.,fill,focus||available?1.:.76);
        if(focus)rect(x,y,5.,106.,available?Ivory:Sun);
        rect(x+13.,y+13.,74.,80.,focus?Ivory:BlueBlack,focus?.25:.49);
        poseFigure(i,x+50.,y+80.,.50,true,accent);
        if(i==1||i==2||i==4)line(x+23.,y+83.,x+77.,y+83.,accent,1.6,.67);
        poseWord(UTF8_TO_TCHAR(nl::postureLabel(i).title),x+101.,y+37.,24.,text,112.,true);
        const auto detail=here?TEXT("使用中"):!available?TEXT("空间受限"):
            i==0?TEXT("恢复行走"):i<=2?TEXT("可以移动"):i==4?TEXT("原地休息"):TEXT("拍照动作");
        poseWord(detail,x+101.,y+73.,17.,accent,149.,here);
        rect(x+222.,y+13.,31.,31.,focus?Ink:BlueBlack,focus?.92:.67);
        poseWord(FString::FromInt(i),x+237.5,y+28.,18.,focus?Ivory:Pale,27.,true,.5);
    }
    line(a,t+569.,l+1084.,t+569.,Pale,1.2,.24);
    if(ready){
        poseWord(TEXT("方向键或 WASD  预览     ·     0–7  直选     ·     鼠标点击使用"),
                 a,t+610.,18.,Pale,735.,true);
    }else{
        poseWord(UTF8_TO_TCHAR(nl::postureReason(status)),a,t+610.,21.,Amber,735.,true);
    }
    const bool commit=ready&&zone(950,l+818.,t+584.,266.,54.);
    rect(l+818.,t+584.,266.,54.,ready?(commit?Ivory:Sun):Deep);
    const auto action=same?TEXT("继续游戏    Enter"):!ready?TEXT("暂时不可用"):
        selected==0?TEXT("起身    Enter"):TEXT("使用动作    Enter");
    poseWord(action,l+951.,t+611.,20.,ready?Ink:Pale,245.,true,.5);
    return;
}
