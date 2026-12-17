// DrawHUD, before defining localMap. Both map and passenger HUD use the same
// live boarding estimate and the same key decision as ReadInput.
const auto& campusLine = M->Line;
const bool hasLine = nl::busui::ready(campusLine);
const bool linePassenger = hasLine && campusLine.state.aboard;
const auto loopContext = nl::busui::context(*M);
const auto loopAction = nl::busui::primary(campusLine, loopContext.stop);
const auto loopName = [&](int station) -> FString {
    return nl::busui::valid(station) ? FString(UTF8_TO_TCHAR(campusLine.stops[station].name)) : FString();
};
const auto loopClock = [](double duration) -> FString {
    const int32 count = int32(std::ceil(nl::clamp(duration, 0.0, 3599.0)));
    return FString::Printf(TEXT("%d:%02d"), count / 60, count % 60);
};
const auto loopEta = [&](int station) -> FString {
    using Phase = nl::busui::Estimate::Phase;
    const auto t = nl::busui::estimate(campusLine, station);
    switch (t.phase) {
        case Phase::Open:
            return FString::Printf(TEXT("%d 秒关门"),
                                   std::max(1, int(std::ceil(t.depart - nl::CampusBus::opening))));
        case Phase::Opening:
            return TEXT("正在开门");
        case Phase::Closing:
            return TEXT("正在关门");
        case Phase::Waiting:
            return TEXT("让行中");
        default:
            return FString(TEXT("约 ")) + loopClock(t.board);
    }
};
const auto loopVerb = [](nl::busui::Action kind) -> FString {
    using Choice = nl::busui::Action;
    switch (kind) {
        case Choice::Queue:
            return TEXT("在此候车");
        case Choice::CancelQueue:
            return TEXT("取消候车");
        case Choice::Board:
            return TEXT("上车");
        case Choice::Reserve:
            return TEXT("下一站下车");
        case Choice::CancelExit:
            return TEXT("取消下车预约");
        case Choice::Alight:
            return TEXT("本站下车");
        default:
            return FString();
    }
};
const uint32 lineTeal = 0x55e0cb, lineDark = 0x092338, lineGold = 0xffcd72;
