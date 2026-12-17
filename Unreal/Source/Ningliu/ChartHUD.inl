// The raw series stays visible throughout. Learners can explore other
// samples after submitting an answer without changing the stored response.
slab(40,194,1180,202,board);
const auto timeX=[](int sample){return 124.+sample*106.;};
const auto tempY=[](double celsius){return 334.-(celsius-8.)*10.8;};
const int cursor=nl::chart::select(questionId,M->ChartPoint);
const bool smoothing=!asking&&questionId==2;
const int begin=cursor-(questionId>0?1:0),end=cursor+(questionId==2?1:0);
stroke(816.,210.,816.,379.,Pale,1.,.2);
if(!asking){
    slab(timeX(begin)-22.,202.,timeX(end)-timeX(begin)+44.,148.,Sun,.082);
    stroke(timeX(cursor),207.,timeX(cursor),349.,Sun,1.5,.8);
}
for(int c=8;c<=16;c+=4){
    label(FString::FromInt(c),85.,tempY(c),16.,faint,false,1.);
    stroke(100.,tempY(c),786.,tempY(c),Pale,1.,.24);
}
label(TEXT("℃"),85.,217.,17.,faint,true,1.);
for(int j=0;j<7;++j){
    const double x=timeX(j),y=tempY(nl::chart::value(j));
    const bool marked=!asking&&nl::chart::covers(questionId,cursor,j);
    const uint32 tone=marked?Sun:teal;
    stroke(x,y+9.,x,348.,Pale,1.,.15);
    if(j<6){
        const bool segment=marked&&j<end&&!smoothing;
        stroke(x,y,timeX(j+1),tempY(nl::chart::value(j+1)),segment?Sun:teal,segment?4.:3.,.92);
    }
    label(FString::Printf(TEXT("%02d:00"),nl::chart::firstHour+j),x,371.,17.,marked?Sun:Pale,marked,.5);
    label(FString::FromInt(nl::chart::value(j)),x,y-(smoothing&&j>=1&&j<=5?28.:20.),18.,marked?Sun:Ivory,true,.5);
    ring(x,y,4.,4.,tone,4.);
    if(marked)ring(x,y,9.,9.,tone,1.5);
}
if(smoothing){
    for(int j=1;j<=5;++j){
        const double x=timeX(j),y=tempY(nl::chart::mean(j));
        if(j<5)stroke(x,y,timeX(j+1),tempY(nl::chart::mean(j+1)),coral,2.8);
        slab(x-4.,y-4.,8.,8.,coral);
        if(j==cursor)ring(x,y,8.,8.,coral,2.);
    }
}
if(asking){
    for(int j=0;j<3;++j){
        const auto& item=question.cards[j];
        label(textOf(item.label),842.,233.+61.*j,17.,faint,false,0.,86.);
        label(textOf(item.value),934.,233.+61.*j,19.,paper,true,0.,110.);
        label(textOf(item.detail),1198.,233.+61.*j,16.,teal,false,1.,149.);
        if(j<2)stroke(842.,263.+61.*j,1196.,263.+61.*j,Pale,1.,.15);
    }
}else{
    const int hour=nl::chart::firstHour+cursor;
    const int measured=nl::chart::value(cursor);
    const auto stamp=questionId==0?FString::Printf(TEXT("%02d:00   气温"),hour):
        questionId==1?FString::Printf(TEXT("%02d 时至 %02d 时   温差"),hour-1,hour):
            FString::Printf(TEXT("%02d:00   三点平均"),hour);
    const auto reading=questionId==0?FString::Printf(TEXT("%d ℃"),measured):
        questionId==1?FString::Printf(TEXT("%+d ℃"),nl::chart::delta(cursor)):
            FString::Printf(TEXT("%.1f ℃"),nl::chart::mean(cursor));
    label(stamp,843.,225.,18.,Pale,true,0.,209.);
    label(reading,1197.,225.,27.,smoothing?coral:Sun,true,1.,132.);
    if(smoothing){
        label(FString::Printf(TEXT("(%d + %d + %d) / 3"),nl::chart::value(begin),measured,nl::chart::value(end)),842.,265.,20.,Ivory,true);
        stroke(843.,298.,865.,298.,teal,3.);label(TEXT("原始气温"),877.,298.,16.,Pale);
        stroke(987.,298.,1009.,298.,coral,3.);label(TEXT("滑动平均"),1021.,298.,16.,Pale);
    }else if(questionId==1){
        label(FString::Printf(TEXT("%d ℃  −  %d ℃"),measured,nl::chart::value(begin)),842.,268.,22.,Ivory,true);
        label(nl::chart::delta(cursor)>0?TEXT("折线向上，气温升高"):TEXT("折线向下，气温降低"),842.,300.,17.,teal);
    }else{
        label(FString::Printf(TEXT("第 %d 次观测    /    共 7 次"),cursor+1),842.,268.,21.,Ivory,true);
        label(TEXT("沿竖线读出这一时刻的气温"),842.,300.,17.,teal);
    }
    for(int j=0;j<3;++j){
        const double x=842.+j*122.;
        const bool enabled=j==2||(j==0?cursor>nl::chart::lo(questionId):cursor<nl::chart::hi(questionId));
        const bool hot=enabled&&hit(711+j,x,326.,110.,48.);
        slab(x,326.,110.,48.,hot?Ice:slate,enabled?1.:.52);
        label(j==0?TEXT("前一时刻"):j==1?TEXT("后一时刻"):TEXT("还原"),x+55.,350.,17.,hot?Ink:enabled?Ivory:faint,true,.5);
    }
}
