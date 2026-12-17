// Unrestricted sandbox. All switches are live previews on the isolated copy.
if(page==ENLPage::Roam&&roam){
    const auto& sky=M->Flight;
    const double x=C-624,y=Y-365;
    rect(0,0,W,H,BlueBlack,.41);
    rect(x-22,y-16,1292,764,0x081e2c,.966);
    rect(x-22,y-16,1292,4,Ice);
    word(TEXT("自由漫游"),x+15,y+41,38,Ivory,true);
    word(TEXT("Q   /   收起面板"),x+208,y+46,16,Ice,true);
    word(M->Clock()+TEXT("     ·     ")+M->AreaName(),x+808,y+47,19,Pale,true,1.,1.,false,425.);
    button(12,x+852,y+17,182,53,TEXT("返回旅程"),TEXT("F5"));
    button(4,x+1046,y+17,183,53,TEXT("继续游玩"),TEXT("Q"),true);
    line(x+18,y+93,x+1228,y+93,Pale,1.,.33);
    auto row=[&](double left,double top,const TCHAR* n,const TCHAR* label){
        word(n,left,top,16,Ice,true);word(label,left+38,top-1,24,Ivory,true);
    };
    auto tile=[&](int code,double a,double b,double w,double h,const FString& label,bool active=false){
        bool hot=zone(code,a,b,w,h);
        rect(a,b,w,h,hot?Ivory:active?Ice:Deep,hot?1.:.97);
        word(label,a+w*.5,b+h*.48,17,hot||active?Ink:Ivory,true,.5,1.,false,w-13.);
        if(!hot&&!active)rect(a,b+h-1.,w,1,White,.13);
    };
    const double L=x+18.,R=x+668.;
    if(M->bFramePicker){
        word(TEXT("校园取景"),L,y+137,28,Ivory,true);
        word(TEXT("按卡片上的键或点击前往。相机会切换到对应的时间、天气与视角。"),L+152,y+139,17,Pale);
        button(460,R+362,y+114,198,46,TEXT("漫游面板"),TEXT("P"));
        for(int j=0;j<int(nl::frames::views.size());++j){
            const auto& frame=nl::frames::views[j];
            const double left=L+306.*(j%4),top=y+186.+148.*(j/4);
            const bool hot=zone(nl::frames::first+j,left,top,292.,130.);
            const uint32 ink=hot?BlueBlack:Ivory;
            rect(left,top,292.,130.,hot?Ivory:Deep);
            rect(left,top,4.,130.,frame.elevated()?Sun:Ice);
            const TCHAR* key=TEXT("1234567890-=");
            rect(left+19,top+22,36.,36.,hot?Ink:BlueBlack);
            word(FString::Chr(key[j]),left+37,top+39,20,Ice,true,.5);
            word(UTF8_TO_TCHAR(frame.name),left+70,top+39,24,ink,true,0.,1.,false,212.);
            word(FString::Printf(TEXT("%02d:%02d    /    %s    /    %s   %.0f°"),
                 frame.minute/60,frame.minute%60,frame.cloudy?TEXT("多云"):TEXT("晴"),
                 frame.elevated()?TEXT("俯瞰"):TEXT("步行"),frame.lens),
                 left+20,top+91,16,hot?Deep:Pale);
        }
        word(TEXT("滚轮变焦     ·     回车拍照     ·     Esc 退出相机     ·     高处取景后可按 Z 落地"),L,y+664,18,Ice);
        word(TEXT("取景时会停好正在使用的载具，主线存档保持原样。"),L,y+702,16,Pale);
        toast();return;
    }
    line(x+628,y+117,x+628,y+690,Ice,1.,.22);
    row(L,y+134,TEXT("01"),TEXT("出行方式"));
    button(401,L,y+166,269,52,sky.flying?TEXT("落回地面"):TEXT("自由飞行"),TEXT("Z"),true);
    button(5,L+281,y+166,285,52,TEXT("地图传送"),TEXT("M"));
    tile(403,L,y+230,134,47,TEXT("步行"),!sky.flying&&driving<0&&!M->bRide);
    tile(410,L+144,y+230,134,47,TEXT("1   轿车"),driving>=0&&M->Sim->cars[driving].type==nl::Type::Sedan);
    tile(411,L+288,y+230,134,47,TEXT("2   小公交"),driving>=0&&M->Sim->cars[driving].type==nl::Type::Shuttle);
    tile(414,L+432,y+230,134,47,TEXT("4   乘地铁"),M->bRide);
    tile(412,L,y+288,184,47,TEXT("3   自有电动车"),driving==nl::BikeFleet::own);
    tile(413,L+194,y+288,184,47,TEXT("5   共享电动车"),M->Bikes.hasPermit(driving));
    tile(40,L+388,y+288,178,47,TEXT("K   校门挑战"));
    tile(402,L,y+346,231,43,M->bCarry?TEXT("传送时携带载具   开"):TEXT("传送时携带载具   关"),M->bCarry);
    const TCHAR* speeds[]={TEXT("慢飞"),TEXT("巡航"),TEXT("疾速")};
    for(int j=0;j<3;++j)tile(440+j,L+243+111*j,y+346,101,43,speeds[j],(sky.speed<8.?0:sky.speed<26.?1:2)==j);
    word(TEXT("飞行时用空格和 Ctrl 升降。滚轮调速，按住 Shift 加速。"),L,y+418,16,Pale,false,0,1.,false,564.);
    row(L,y+472,TEXT("02"),TEXT("教学楼和图书馆"));
    tile(506,L+384,y+451,182,41,TEXT("图书馆"));
    const TCHAR* campuses[]={TEXT("尚贤楼"),TEXT("明德楼"),TEXT("文德楼"),TEXT("南阶教室"),TEXT("逸夫楼"),TEXT("滨江楼")};
    for(int j=0;j<6;++j)button(500+j,L+(j%3)*192,y+504+(j/3)*60,182,50,campuses[j]);
    button(452,L,y+624,278,45,TEXT("体育馆   ·   徒手陪练"),TEXT("U"));
    button(453,L+288,y+624,278,45,TEXT("体育馆   ·   投篮练习"),TEXT("H"));
    word(TEXT("步行时左键攻击，右键防守，右键加空格闪避。"),L,y+694,16,Ice);
    row(R,y+134,TEXT("03"),TEXT("时间与天气"));
    const TCHAR* times[]={TEXT("拂晓"),TEXT("清晨"),TEXT("正午"),TEXT("午后"),TEXT("傍晚"),TEXT("夜晚")};
    for(int j=0;j<6;++j)tile(420+j,R+95*j,y+166,85,48,times[j]);
    const double hr=M->CurrentTime()/1440.;
    rect(R,y+242,560,3,Pale,.27);rect(R,y+242,560*hr,3,Sun);
    for(int j=0;j<=24;++j)rect(R+560.*j/24.,y+(j%6?240.:236.),1.,j%6?7.:15.,Ice,.62);
    diamond(R+560*hr,y+243,7.,Sun);
    const double rate=M->Sim->clockRate;
    tile(434,R,y+271,117,46,TEXT("−15 分钟"));
    tile(435,R+127,y+271,117,46,TEXT("+15 分钟"));
    tile(436,R+254,y+271,168,46,rate<.001?TEXT("时间已停"):rate<.5?TEXT("正常流速"):rate<=2.?TEXT("20 倍速"):TEXT("120 倍速"),rate!=.1);
    tile(25,R+432,y+271,128,46,rate>0.?TEXT("0   定格"):TEXT("0   恢复"));
    for(int j=0;j<4;++j)tile(430+j,R+142*j,y+330,134,50,WeatherLabel(j),M->WeatherMode==j);
    word(TEXT("T 快进两小时，Shift + T 倒退两小时。B 切换天气。"),R,y+416,16,Pale);
    row(R,y+472,TEXT("04"),TEXT("校园与地铁"));
    button(460,R+363,y+451,197,41,TEXT("校园取景"),TEXT("P"),true);
    button(202,R,y+504,178,50,TEXT("气象楼广场"));
    button(203,R+191,y+504,178,50,TEXT("图书馆"));
    button(212,R+382,y+504,178,50,TEXT("行政楼车库"));
    button(214,R,y+564,178,50,TEXT("东苑体育馆"));
    button(215,R+191,y+564,178,50,TEXT("中国气象谷"));
    button(210,R+382,y+564,178,50,TEXT("中苑老校门"));
    button(216,R,y+624,122,45,TEXT("文畅楼梯"));
    button(217,R+132,y+624,122,45,TEXT("文畅车道"));
    button(450,R+264,y+624,168,45,TEXT("信息工程大学站"));
    button(451,R+442,y+624,118,45,TEXT("卸甲甸站"));
    word(TEXT("校门可双向骑行，闸机自动开启。漫游不写入主线存档。"),R,y+694,16,Ice,false,0,1.,false,559.);
    toast();return;
}
