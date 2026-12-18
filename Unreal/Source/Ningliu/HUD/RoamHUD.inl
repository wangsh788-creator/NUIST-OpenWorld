// Unrestricted sandbox. All switches are live previews on the isolated copy.
if (page == ENLPage::Roam && roam) {
    const auto& sky = M->Flight;
    const double x = C - 624, y = Y - 365;
    rect(0, 0, W, H, BlueBlack, 0.41);
    rect(x - 22, y - 16, 1292, 764, 0x081e2c, 0.966);
    rect(x - 22, y - 16, 1292, 4, Ice);
    word(TEXT("自由漫游"), x + 15, y + 41, 38, Ivory, true);
    word(TEXT("Q   /   收起面板"), x + 208, y + 46, 16, Ice, true);
    word(M->Clock() + TEXT("     ·     ") + M->AreaName(), x + 808, y + 47, 19, Pale, true, 1.0, 1.0, false,
         425.0);
    button(nl::ui::ToggleSandbox, x + 852, y + 17, 182, 53, TEXT("返回旅程"), TEXT("F5"));
    button(nl::ui::ResumePlay, x + 1046, y + 17, 183, 53, TEXT("继续游玩"), TEXT("Q"), true);
    line(x + 18, y + 93, x + 1228, y + 93, Pale, 1.0, 0.33);
    auto row = [&](double left, double top, const TCHAR* n, const TCHAR* label) {
        word(n, left, top, 16, Ice, true);
        word(label, left + 38, top - 1, 24, Ivory, true);
    };
    auto tile = [&](int code, double a, double b, double w, double h, const FString& label,
                    bool active = false) {
        bool hot = zone(code, a, b, w, h);
        rect(a, b, w, h, hot ? Ivory : active ? Ice : Deep, hot ? 1.0 : 0.97);
        word(label, a + w * 0.5, b + h * 0.48, 17, hot || active ? Ink : Ivory, true, 0.5, 1.0, false,
             w - 13.0);
        if (!hot && !active)
            rect(a, b + h - 1.0, w, 1, White, 0.13);
    };
    const double L = x + 18.0, R = x + 668.0;
    if (M->bFramePicker) {
        const int sheet = M->FramePage;
        word(TEXT("校园取景"), L, y + 135, 29, Ivory, true);
        tile(nl::frames::tab, L + 164, y + 110, 166, 48, TEXT("校园印象"), sheet == 0);
        tile(nl::frames::tab + 1, L + 340, y + 110, 183, 48, TEXT("东苑与文达桥"), sheet == 1);
        tile(nl::frames::tab + 2, L + 533, y + 110, 180, 48, TEXT("中苑与西苑"), sheet == 2);
        word(TEXT("Tab  /  方向键换页"), L + 750, y + 135, 17, Pale, true);
        button(nl::ui::Viewfinder, R + 362, y + 112, 198, 46, TEXT("漫游面板"), TEXT("P"));
        auto* thumbs = M->Scene.Texture(TEXT("viewfinder"));
        for (int j = 0; j < nl::frames::perPage; ++j) {
            const int index = nl::frames::slot(sheet, j);
            const auto& frame = nl::frames::views[index];
            const double left = L + 306.0 * (j % 4), top = y + 179.0 + 151.0 * (j / 4);
            const bool hot = zone(nl::frames::first + index, left, top, 292.0, 139.0);
            rect(left - 2.0, top - 2.0, 296.0, 143.0, hot ? Ice : Deep);
            rect(left, top, 292.0, 139.0, BlueBlack);
            // A small atlas of in-engine views, independent of the player's photo roll.
            pic(thumbs, left, top, 292.0, 103.0, ((index % 4) * 512.0 + 2.0) / 2048.0,
                ((index / 4) * 320.0 + 54.0) / 3072.0, 508.0 / 2048.0, 179.0 / 3072.0);
            rect(left + 9.0, top + 9.0, 32.0, 30.0, hot ? Ice : BlueBlack, 0.95);
            word(FString::Chr(TEXT("1234567890-=")[j]), left + 25, top + 24, 19, hot ? Ink : Ivory, true, 0.5);
            rect(left, top + 103.0, 292.0, 36.0, hot ? Ice : Deep);
            word(UTF8_TO_TCHAR(frame.name), left + 11.0, top + 120.5, 19, hot ? Ink : Ivory, true, 0.0, 1.0,
                 false, 157.0);
            word(FString::Printf(TEXT("%02d:%02d   %s"), frame.minute / 60, frame.minute % 60,
                                 frame.cloudy ? TEXT("多云") : TEXT("晴")),
                 left + 280.0, top + 120.5, 15.5, hot ? Ink : Pale, false, 1.0);
            if (frame.elevated()) {
                rect(left + 224.0, top + 9.0, 58.0, 26.0, BlueBlack, 0.9);
                word(TEXT("俯瞰"), left + 253.0, top + 22.0, 15, Sun, true, 0.5);
            }
        }
        word(TEXT("点击画面或按角标键前往     ·     滚轮变焦     ·     Enter 拍照     ·     Esc 退出相机"), L,
             y + 659, 18, Ice);
        word(TEXT("取景时会停好载具，主线存档保持原样。高处取景后可按 Z 落地。"), L, y + 698, 16, Pale);
        word(FString::Printf(TEXT("%02d    /    %02d"), sheet + 1, nl::frames::pages), R + 558, y + 660, 20,
             Ivory, true, 1.0);
        toast();
        return;
    }
    line(x + 628, y + 117, x + 628, y + 690, Ice, 1.0, 0.22);
    row(L, y + 134, TEXT("01"), TEXT("出行方式"));
    button(nl::ui::ToggleFlight, L, y + 166, 269, 52, sky.flying ? TEXT("落回地面") : TEXT("自由飞行"),
           TEXT("Z"), true);
    button(nl::ui::OpenMap, L + 281, y + 166, 285, 52, TEXT("地图传送"), TEXT("M"));
    tile(nl::ui::ReturnOnFoot, L, y + 230, 134, 47, TEXT("步行"), !sky.flying && driving < 0 && !M->bRide && !M->Kit.active());
    tile(nl::ui::RoamCar, L + 144, y + 230, 134, 47, TEXT("1   轿车"),
         driving >= 0 && M->Sim->cars[driving].type == nl::Type::Sedan);
    tile(nl::ui::RoamBus, L + 288, y + 230, 134, 47, TEXT("2   小公交"),
         driving >= 0 && M->Sim->cars[driving].type == nl::Type::Shuttle);
    tile(nl::ui::RideMetro, L + 432, y + 230, 134, 47, TEXT("4   乘地铁"), M->bRide);
    tile(nl::ui::RoamOwnBike, L, y + 288, 184, 47, TEXT("3   自有电动车"), driving == nl::BikeFleet::own);
    tile(nl::ui::RoamSharedBike, L + 194, y + 288, 184, 47, TEXT("5   共享电动车"),
         M->Bikes.hasPermit(driving));
    tile(nl::ui::Bikes, L + 388, y + 288, 178, 47, TEXT("K   校门挑战"));
    tile(nl::ui::CarryVehicle, L, y + 346, 231, 43,
         M->bCarry ? TEXT("传送时携带载具   开") : TEXT("传送时携带载具   关"), M->bCarry);
    const TCHAR* speeds[] = {TEXT("慢飞"), TEXT("巡航"), TEXT("疾速")};
    for (int j = 0; j < 3; ++j)
        tile(nl::ui::FirstFlightSpeed + j, L + 243 + 111 * j, y + 346, 101, 43, speeds[j],
             (sky.speed < 8.0    ? 0
              : sky.speed < 26.0 ? 1
                                 : 2) == j);
    const TCHAR* kitNames[] = {TEXT("6  手枪"), TEXT("7  步枪"), TEXT("8  RPG"),
                                TEXT("9  坦克"), TEXT("−  直升机")};
    for (int j = 0; j < 5; ++j)
        tile(nl::ui::FirstKit + j + 1, L + 115 * j, y + 399, 106, 42, kitNames[j],
             int(M->Kit.gear) == j + 1);
    row(L, y + 472, TEXT("02"), TEXT("教学楼和图书馆"));
    tile(nl::ui::Directory, L + 384, y + 451, 182, 41, TEXT("Y   室内导览"));
    for (int j = 0; j < nl::directory::count; ++j)
        button(nl::ui::FirstBuilding + j, L + (j % 3) * 192, y + 501 + (j / 3) * 39, 182, 34,
               M->SchoolName(nl::directory::site(j)));
    button(nl::ui::Sparring, L, y + 624, 278, 45, TEXT("体育馆   ·   徒手陪练"), TEXT("U"));
    button(nl::ui::Basketball, L + 288, y + 624, 278, 45, TEXT("体育馆   ·   投篮练习"), TEXT("H"));
    word(TEXT("装备后左键开火，右键瞄准，G 浮靶挑战，F 收起或下车。"), L, y + 694, 16, Ice);
    row(R, y + 134, TEXT("03"), TEXT("时间与天气"));
    const TCHAR* times[] = {TEXT("拂晓"), TEXT("清晨"), TEXT("正午"), TEXT("午后"), TEXT("傍晚"), TEXT("夜晚")};
    for (int j = 0; j < 6; ++j)
        tile(nl::ui::FirstTime + j, R + 95 * j, y + 166, 85, 48, times[j]);
    const double hr = M->CurrentTime() / 1440.0;
    rect(R, y + 242, 560, 3, Pale, 0.27);
    rect(R, y + 242, 560 * hr, 3, Sun);
    for (int j = 0; j <= 24; ++j)
        rect(R + 560.0 * j / 24.0, y + (j % 6 ? 240.0 : 236.0), 1.0, j % 6 ? 7.0 : 15.0, Ice, 0.62);
    diamond(R + 560 * hr, y + 243, 7.0, Sun);
    const double rate = M->Sim->clockRate;
    tile(nl::ui::QuarterEarlier, R, y + 271, 117, 46, TEXT("−15 分钟"));
    tile(nl::ui::QuarterLater, R + 127, y + 271, 117, 46, TEXT("+15 分钟"));
    tile(nl::ui::NextClockRate, R + 254, y + 271, 168, 46,
         rate < 0.001  ? TEXT("时间已停")
         : rate < 0.5  ? TEXT("正常流速")
         : rate <= 2.0 ? TEXT("20 倍速")
                       : TEXT("120 倍速"),
         rate != 0.1);
    tile(nl::ui::PauseClock, R + 432, y + 271, 128, 46, rate > 0.0 ? TEXT("0   定格") : TEXT("0   恢复"));
    for (int j = 0; j < 4; ++j)
        tile(nl::ui::FirstWeather + j, R + 142 * j, y + 330, 134, 50, WeatherLabel(j), M->WeatherMode == j);
    word(TEXT("T 快进两小时，Shift + T 倒退两小时。B 切换天气。"), R, y + 416, 16, Pale);
    row(R, y + 472, TEXT("04"), TEXT("校园与地铁"));
    button(nl::ui::Viewfinder, R + 363, y + 451, 197, 41, TEXT("校园取景"), TEXT("P"), true);
    button(nl::ui::WeatherPlaza, R, y + 504, 178, 50, TEXT("气象楼广场"));
    button(nl::ui::Library, R + 191, y + 504, 178, 50, TEXT("图书馆"));
    button(nl::ui::Garage, R + 382, y + 504, 178, 50, TEXT("行政楼车库"));
    button(nl::ui::Gym, R, y + 564, 178, 50, TEXT("东苑体育馆"));
    button(nl::ui::WeatherValley, R + 191, y + 564, 178, 50, TEXT("中国气象谷"));
    button(nl::ui::OldGate, R + 382, y + 564, 178, 50, TEXT("中苑老校门"));
    button(nl::ui::WenchangStairs, R, y + 624, 122, 45, TEXT("文畅楼梯"));
    button(nl::ui::WenchangDrive, R + 132, y + 624, 122, 45, TEXT("文畅车道"));
    button(nl::ui::UniversityStation, R + 264, y + 624, 168, 45, TEXT("信息工程大学站"));
    button(nl::ui::XiejiadianStation, R + 442, y + 624, 118, 45, TEXT("卸甲甸站"));
    word(TEXT("校门可双向骑行，闸机自动开启。漫游不写入主线存档。"), R, y + 694, 16, Ice, false, 0, 1.0, false,
         559.0);
    toast();
    return;
}
