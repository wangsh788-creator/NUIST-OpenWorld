// 在隔离的测试世界里组合按键，不读取键盘，也不改玩家的设置。
{
    TArray<FKey> pressed, held;
    auto press = [&](FKey Key) {
        return pressed.Contains(Key);
    };
    auto hold = [&](FKey Key) {
        return held.Contains(Key);
    };
    auto axis = [&](FKey Plus, FKey Minus) {
        return double(hold(Plus)) - double(hold(Minus));
    };
    FNLInputFrame keys{press, hold, axis, false, false, false, false, false, false, false, 0, false};
    const auto readPlay = [&]() {
        nl::Commands cmd;
        ReadPlayKeys(keys, cmd);
        return cmd;
    };
    const auto readMenu = [&]() {
        ReadMenuKeys(keys, 1.0 / 60.0);
    };

    const int oldLook = LookPercent;
    const auto oldSize = MapSize;
    const auto oldCenter = MapCenter;
    Act(nl::ui::StartRoaming);
    expectResult(Page == ENLPage::Play && bSandbox && !bRide && Sim->driving < 0,
                 TEXT("title shortcut starts free roam on foot"));

    held = {EKeys::W, EKeys::D, EKeys::LeftShift};
    keys.shiftHeld = true;
    const auto walking = readPlay();
    expectResult(walking.throttle == 1 && walking.steer == 1 && walking.sprint && walking.view == ViewYaw &&
                     walking.allowTraversal,
                 TEXT("walk, steer and sprint in one frame"));
    pressed = {EKeys::F4};
    held = {EKeys::LeftAlt};
    expectResult(keys.bagShortcut() < 0, TEXT("Alt-F4 stays outside the bag shortcuts"));
    held.Reset();
    pressed.Add(EKeys::F8);
    expectResult(keys.bagShortcut() == nl::ui::QuickStow, TEXT("stow wins over cycling an item"));
    pressed.Reset();
    Act(nl::ui::Pause);
    LookPercent = 100;
    keys.next = true;
    readMenu();
    expectResult(LookPercent == 105, TEXT("Shift and right use a five point step"));
    keys.shiftHeld = false;
    readMenu();
    expectResult(LookPercent == 130, TEXT("right uses a twenty-five point step"));
    LookPercent = oldLook;
    keys.next = false;

    Act(nl::ui::OpenMap);
    MapSize = 1000.0;
    keys.scroll = 1;
    readMenu();
    expectResult(MapSize == 780.0, TEXT("wheel zooms on the map"));
    keys.scroll = 0;
    pressed = {EKeys::SpaceBar};
    readMenu();
    expectResult((MapCenter - Sim->focus().p).size2() < 1e-6 && MapSize == 1750.0,
                 TEXT("space centers the map"));
    Act(nl::ui::CloseMap);
    pressed.Reset();
    Act(nl::ui::Camera);
    keys.scroll = 1;
    const double beforeZoom = PhotoFov;
    ReadPhotoKeys(keys);
    expectResult(Page == ENLPage::Photo && PhotoFov == beforeZoom - 5, TEXT("wheel zooms the camera"));
    keys.scroll = 0;
    keys.back = keys.click = true;
    ReadPhotoKeys(keys);
    expectResult(Page == ENLPage::Play && !bPhotoDelay, TEXT("cancel beats shutter on the same frame"));
    keys.back = keys.click = false;

    pressed = {EKeys::Three};
    readPlay();
    expectResult(Sim->driving == nl::BikeFleet::own, TEXT("three calls the player's bike"));
    pressed = {EKeys::SpaceBar};
    held = {EKeys::SpaceBar, EKeys::S};
    const auto braking = readPlay();
    expectResult(braking.brake && braking.throttle == -1, TEXT("brake and reverse on bike"));
    pressed.Reset();
    const auto stillBraking = readPlay();
    expectResult(stillBraking.brake && !stillBraking.jump, TEXT("held brake is not a repeated jump"));

    MapCenter = oldCenter;
    MapSize = oldSize;
    Start(true);
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY input walk bag look map photo bike"));
}
