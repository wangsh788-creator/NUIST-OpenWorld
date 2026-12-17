// Include once at file scope in CampusInput.cpp.
void ANingliuMode::BusAction(int Code) {
    using BusChoice = nl::busui::Action;
    using BusEvent = nl::CampusBus::Event;
    if (!Sim || !nl::busui::ready(Line) || !nl::busui::code(Code) || Code == nl::busui::background)
        return;
    const bool onMap = Page == ENLPage::Map;
    const auto name = [&](int id) {
        return FString(UTF8_TO_TCHAR(Line.stops[id].name));
    };
    if (Code == nl::busui::toggle || Code == nl::busui::fit) {
        if (!onMap)
            return;
        BusUI.open = Code == nl::busui::fit || !BusUI.open;
        if (BusUI.open) {
            const auto fit = nl::busui::overview(Line, BusUI.mapWidth, BusUI.mapHeight);
            MapCenter = fit.centre;
            MapSize = fit.span;
        }
        return;
    }
    const int id = Code - nl::busui::stopBase;
    if (nl::busui::valid(id)) {
        if (!onMap)
            return;
        if (Line.state.aboard) {
            nl::busui::chooseExit(Line, id);
            Note(Line.state.requested ? FString(TEXT("已预约下车  ·  ")) + name(id)
                                      : FString(TEXT("已取消下车预约")),
                 1.9);
        } else {
            if (TrackingRecovery() && CanPauseRecovery())
                TrackRecovery(false);
            ClearPin();
            const nl::Pose curb = Line.stops[id].curb;
            Pin = {curb.p, FString(TEXT("E1  ·  ")) + name(id), curb.h, true};
            Note(FString(TEXT("前往候车区  ·  ")) + name(id), 1.9);
        }
        Scene.Sound(TEXT("message"), 0.18 * SoundVolume);
        return;
    }
    if (!onMap && Page != ENLPage::Play)
        return;
    if (Code == nl::busui::view) {
        if (!Line.state.aboard || onMap)
            return;
        bFirst = !bFirst;
        bViewSet = false;
        ViewPitch = -0.064;
        ViewYaw = Line.pose().ang;
        return;
    }
    const auto ctx = nl::busui::context(*this);
    const auto action = nl::busui::primary(Line, ctx.stop);
    if (action == BusChoice::None)
        return;
    if (onMap)
        Open(ENLPage::Play);
    BusEvent event = BusEvent::None;
    if (Code == nl::busui::skip) {
        if (Line.state.waiting < 0)
            return;
        // Skip just this service clock. No change to the story deadline,
        // weather, other actors, or player location before a real pickup.
        event = Line.advance(Line.waitTime() + 0.035, Sim->player, false, Sim.Get());
        if (event == BusEvent::None)
            Note(TEXT("小公交正在让行，候车位置已保留。"), 2.2);
    } else if (Code == nl::busui::action) {
        switch (action) {
            case BusChoice::Board:
                if (Line.board(Sim->player))
                    event = BusEvent::Boarded;
                break;
            case BusChoice::Queue:
                if (Line.queue(Sim->player))
                    Note(TEXT("已在站台候车，开门后自动上车。"), 2.0);
                break;
            case BusChoice::CancelQueue:
                Line.cancel();
                Note(TEXT("已结束候车"), 1.6);
                break;
            case BusChoice::Reserve:
                if (Line.requestExit())
                    Note(FString(TEXT("下一站下车  ·  ")) + name(Line.state.exitStop), 2.0);
                break;
            case BusChoice::CancelExit:
                Line.cancel();
                Note(TEXT("已取消下车预约"), 1.6);
                break;
            case BusChoice::Alight:
                if (Line.alight(Sim->player, Sim.Get()))
                    event = BusEvent::Alighted;
                else
                    Note(TEXT("车门外有车辆，请稍候再下车。"), 2.0);
                break;
            default:
                break;
        }
    }
    BusEventResult(event);
}

void ANingliuMode::CancelBus() {
    Line.cancel();
    Line.state.aboard = false;
    BusUI.open = false;
    BusRelief.reset();
}

void ANingliuMode::BusEventResult(nl::CampusBus::Event event) {
    using BusEvent = nl::CampusBus::Event;
    if (event == BusEvent::Boarded) {
        Sim->posture.reset();
        Foot.reset();
        Bump.reset();
        Gesture = {};
        Action.stop();
        Route.clear();
        RouteLength = 0.0;
        RouteMode = -1;
        Sim->onFloor = true;
        Sim->inWater = false;
        if (Pin.IsSet && nl::busui::pinned(Line, Pin.Location) >= 0)
            ClearPin();
        Scene.Sound(TEXT("message"), 0.27 * SoundVolume, 1.25);
        Sim->player = Line.seat();
        Sim->walking = {};
        Sim->motion = Sim->lift = 0.0;
        bAutoExit = false;
        bFirst = true;
        bViewSet = false;
        ViewYaw = Line.pose().ang;
        ViewPitch = -0.064;
        Note(TEXT("已上车  ·  按 M 选择下车站"), 2.0);
    } else if (event == BusEvent::Alighted) {
        Scene.Sound(TEXT("message"), 0.31 * SoundVolume, 0.96);
        const auto destination = Sim->player;
        Sim->place(destination.p, destination.ang, destination.h);
        // Face along the curb, keeping the bus to one side of the camera.
        ViewYaw = nl::turn(destination.ang - nl::halfTurn * 0.5);
        ViewPitch = -0.139;
        bViewSet = false;
        Note(TEXT("已到站，步行前往目的地。"), 1.9);
    } else if (event == BusEvent::LeftQueue)
        Note(TEXT("已离开候车区"), 1.6);
}
