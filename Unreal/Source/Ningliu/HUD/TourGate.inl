// The film is framed in vertical thirds. Keep the live timing and charge
// indicators inside each crop, with the same values as the regular pass HUD.
void FFrame::drawTourGate() {
    if (!M->Sim || !M->bFilm)
        return;
    const auto& sim = *M->Sim;
    const auto& toss = M->Bikes.toss;
    const auto watch = sim.watch(2);
    const int which = M->TourPanel;
    const bool arrived = which == 1 ? sim.breaches > 0 : M->Bikes.stage == 3;
    const uint32 hue = arrived ? 0x65efbe : which == 1 ? Sun : which == 2 ? Sky : Ice;
    const auto title = which == 1 ? TEXT("直接闯卡") : which == 2 ? TEXT("隔墙抛车") : TEXT("等保安转身");
    const double w = FMath::Min(364., W * .28);
    fade(C - W / 6, 0, W / 3, 172, BlueBlack, .88, 0, true);
    word(FString::Printf(TEXT("0%d   /   电动车进校"), which), C, 42, 17, hue, true, .5);
    word(title, C, 88, 34, White, true, .5);
    FString action;
    double progress = 0;
    if (which == 1) {
        const auto& car = sim.cars[1];
        action = arrived                      ? TEXT("已冲过门岗")
                 : FMath::Abs(car.speed) > 1. ? TEXT("加速通过")
                                              : TEXT("按 X 冲刺");
        progress = nl::clamp(std::abs(car.speed) / 12., 0., 1.);
    } else if (which == 2) {
        action = arrived             ? TEXT("车已落在校内")
                 : toss.released     ? TEXT("已出手")
                 : toss.power() >= 1 ? TEXT("松开 G 抛车")
                                     : TEXT("按住 G 蓄力");
        if (toss.active())
            progress = toss.released ? toss.time() : toss.power();
    } else {
        action = arrived        ? TEXT("推车进校成功")
                 : sim.slipping ? TEXT("推车通过")
                 : watch.gap()  ? TEXT("现在按 X")
                                : TEXT("等光标进入绿区");
    }
    const double x = C - w / 2, y = H - 136;
    rect(x, y, w, 88, BlueBlack, .88);
    word(action, C, y + 33, 22, arrived ? hue : Ivory, true, .5);
    rect(x + 22, y + 60, w - 44, 6, 0x405863);
    if (which == 3 && !arrived && !sim.slipping) {
        rect(x + 22 + (w - 44) * watch.start, y + 60, (w - 44) * (watch.finish - watch.start), 6, 0x57e8af);
        rect(x + 20 + (w - 44) * watch.cycle, y + 55, 4, 16, Ivory);
    } else {
        rect(x + 22, y + 60, (w - 44) * (arrived || sim.slipping ? 1. : progress), 6, hue);
    }
}
