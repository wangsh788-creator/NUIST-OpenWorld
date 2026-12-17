// Secondary standing views for the photo survey, including the reverse
// view of the bronze and both of the frequently occluded side entrances.
if(bTest&&Shot.StartsWith(TEXT("walk12"))){
    static constexpr nl::frames::View survey[]{
        {"北辰楼东门",{-1981.636,101.54},{-1977.,81.35},1.70,7.91,92.,957,false},
        {"长望楼侧门",{-2029.99,105.56},{-2044.91,132.19},1.70,9.31,84.,962,false},
        {"师说",{-2040.48,178.41},{-2048.85,179.86},2.215,4.39,95.,925,false,true},
        {"长望楼拱顶",{-2024.25,176.14},{-2040.11,179.34},1.70,11.4,95.,961,false},
        {"文园路口",{-2990.75,315.92},{-3004.24,328.1},1.71,2.07,83.,957,false},
        {"水亭回望",{-2006.662,143.76},{-1998.25,139.60},1.852,2.53,79.,958,false},
        {"铜像与基座",{-2050.93,229.50},{-2058.038,233.712},1.70,2.61,61.,951,false},
        {"背望铜像",{-2065.85,236.57},{-2058.038,233.712},1.70,2.65,65.,983,false},
        {"花坛近景",{-2020.825,227.673},{-2049.09,232.043},1.70,3.67,78.,948,false},
        {"字牌侧面",{-2022.577,233.638},{-2031.3,229.3},1.70,1.17,82.,959,false},
        {"沁园挡墙",{-2077.6,296.94},{-2071.98,328.38},1.70,5.68,68.,955,false},
        {"长望塔台阶",{-2087.58,118.77},{-2106.521,122.135},1.70,6.6,78.,907,false},
        {"正门与台阶",{-2009.58,110.41},{-2006.03,82.18},1.70,9.12,85.,952,false},
        {"文正像前",{-2054.832,233.183},{-2058.038,233.712},1.70,1.37,71.,931,false},
        {"塔与斑马线",{-2017.21,109.94},{-2106.521,122.135},1.70,20.62,66.,948,false},
        {"路旁阳台",{-2077.397938,282.052219},{-2072.921294,301.544773},1.70,3.76851,43.,979,false},
        {"沁园转角",{-2074.372512,304.745473},{-2061.261558,319.848549},1.70,10.22316,81.,979,false},
        {"斜坡护栏",{-2074.00811,314.299719},{-2091.742322,305.053221},1.70,2.53625,83.,979,false}
    };
    const int id=FCString::Atoi(*Shot.Mid(6))-1;
    if(id<0||id>=int(UE_ARRAY_COUNT(survey))){UE_LOG(LogTemp,Error,TEXT("N219 VERIFY BAD survey %d"),id);return;}
    const auto& view=survey[id];
    EnableFreedom();
    const auto ground=City.ground(view.from,view.eye-1.65);
    FreeWarp({view.from,ground.h,view.yaw()},-1,false);
    bFirst=true;bPausedStory=false;ViewYaw=view.yaw();ViewPitch=view.pitch();ViewIdle=2.;
    Sim->skytime=view.minute;WeatherMode=1;Weather=TargetWeather=0.;
    Scene.Climate.Movement.last=-1.;PhotoFov=view.lens;ToastTime=0.;
    PhotoProblem.Reset();Open(ENLPage::Photo);BeginPortrait(false);
    if((Sim->focus().p-view.from).len()>.4||std::abs(Sim->focus().h+1.65-view.eye)>.08)
        UE_LOG(LogTemp,Error,TEXT("N219 VERIFY BAD ground survey %d %.3f %.3f %.3f"),id+1,Sim->focus().p.x,Sim->focus().p.z,Sim->focus().h);
    return;
}
