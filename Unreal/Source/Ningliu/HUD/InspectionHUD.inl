// Included in DrawHUD. A conversation with one post pauses vehicle input.
if (page == ENLPage::Inspection) {
    const auto& sim = *M->Sim;
    const int post = M->GuardHere();
    const bool mounted = M->Bikes.valid(driving);
    const bool shared = mounted && M->Bikes.hasPermit(driving);
    const bool local = post >= 0 && M->City.guards[post].internal();
    const bool granted = sim.escort >= 0;
    const bool eligible = M->Bikes.canRegister(sim, post);
    const bool rush = M->Bikes.canRush(sim, post, roam);
    const bool parking = M->CanMarkBay(post);
    const bool pass = shared && local;
    const uint32 accent = !mounted || granted || pass ? Ice : eligible ? Sun : 0xff886d;
    const double x = W - 562.0, y = Y - 252.0;
    fade(W - 815, 0, 815, H, BlueBlack, 0.0, 0.58);
    rect(x, y, 502, 504, BlueBlack, 0.965);
    rect(x, y, 502, 5, accent);
    badge(TEXT("门 岗"), x + 32, y + 35, 72, 30, accent, BlueBlack);
    word(M->GateName(post), x + 124, y + 49, 20, Ivory, true);
    word(M->Clock(), x + 470, y + 49, 18, Pale, true, 1);
    word(mounted ? TEXT("电动车通行查验") : TEXT("校园通行须知"), x + 31, y + 109, 32, Ivory, true);
    rect(x + 32, y + 155, 438, 94, Deep, 0.96);
    word(mounted ? shared ? TEXT("共享电动车") : TEXT("自有电动车") : TEXT("步行访客"), x + 51, y + 181, 18,
         Ivory, true);
    word(mounted ? FString::Printf(TEXT("NUIST    /    %03d"), driving) : TEXT("校内外步行通道"), x + 51,
         y + 220, 15, Pale);
    const FString state = !mounted  ? TEXT("步行放行")
                          : granted ? TEXT("单次已登记")
                          : shared  ? TEXT("校内运营车")
                                    : TEXT("无通行证");
    badge(state, x + 327, y + 185, 123, 36, shared || !mounted || granted ? Ice : 0xff906e, BlueBlack);
    FString a, b;
    if (roam && !granted) {
        a = !mounted ? TEXT("同学，步行可以直接通过。")
            : shared ? TEXT("这辆共享车登记为校内运营车。")
                     : TEXT("同学，你的车没有通行证。");
        b = eligible ? TEXT("可自愿登记推行，或直接骑过校门。") : TEXT("自由漫游允许双向通行，不需要登记。");
    } else if (!mounted) {
        a = TEXT("同学，步行可以直接通过。");
        b = TEXT("电动车只在校内用，到门口要查通行证。");
    } else if (granted) {
        a = TEXT("这一次登记好了，请推着车过门。");
        b = TEXT("下车或离开本门岗，登记就会失效。");
    } else if (M->Bikes.returning(sim)) {
        a = TEXT("同学，这辆车没有通行证。");
        b = TEXT("你可以步行进校，车得留在门外。");
    } else if (eligible && shared) {
        a = TEXT("车辆属于校内车队，请先核验还校。");
        b = TEXT("推过这道门就能骑了，不能骑出校门。");
    } else if (eligible) {
        a = TEXT("同学，你这辆车没有通行证。");
        b = TEXT("可以登记一次，关掉电机，推着车过去。");
    } else if (pass) {
        a = TEXT("校内共享车已核验，可以通过。");
        b = TEXT("记得在校内停车点还车。");
    } else {
        a = shared ? TEXT("同学，共享车不能骑出校门。") : TEXT("这辆车没有通行证，不能骑出校门。");
        b = TEXT("请在校内停好车，步行出校。");
    }
    word(TEXT("值班保安"), x + 32, y + 286, 16, accent, true);
    word(a, x + 32, y + 327, 21, Ivory, true, 0, 1, false, 438);
    word(b, x + 32, y + 365, 18, Pale, false, 0, 1, false, 438);
    button(nl::ui::ConfirmInspection, x + 32, y + 408, (rush || parking) ? 252 : 438, 54,
           eligible ? shared ? TEXT("核验还校") : TEXT("登记一次推行") : TEXT("我知道了"), TEXT("E"), true);
    if (rush)
        button(nl::ui::RushGate, x + 298, y + 408, 172, 54, TEXT("强行通过"), TEXT("X"));
    else if (parking)
        button(nl::ui::ParkByGate, x + 298, y + 408, 172, 54, TEXT("导航停车"), TEXT("G"));
    word(TEXT("Esc   取消查验"), x + 470, y + 484, 14, Pale, false, 1);
    toast();
    return;
}
