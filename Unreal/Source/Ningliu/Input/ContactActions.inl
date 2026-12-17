// Include at file scope in CampusInput.cpp.
nl::ContactContext ANingliuMode::ContactContext() const {
    const bool walk = bGameStarted && Page == ENLPage::Play && Sim && !bRide && !Line.state.aboard &&
                      !Flight.flying && !School.active() && !Bikes.toss.active() && !Record.pending() &&
                      !Sports.active() && !Court.active() && !Track.active() && !Action.posing() &&
                      !Bump.active() && Sim->driving < 0 && Sim->onFloor && !Sim->inWater && StationPath < 0 &&
                      !Sim->metro.inside() && !Sim->metro.live();
    return {CurrentTime(), Weather, QuestStep >= 3, LateForPhoto(), WeatherLessons.completed(), walk};
}

nl::ContactSpot ANingliuMode::ContactHere() const {
    if (!Sim)
        return {};
    const auto& p = Sim->focus();
    return {p.p.x, p.p.z, p.h, ViewYaw};
}

void ANingliuMode::ResetContactUI() {
    ContactUI.reset();
    for (auto& until : ContactFarewell)
        until = 0.0;
}

nl::ContactSpot ANingliuMode::ContactActor(int id, bool group) const {
    using Friends = nl::CampusContacts;
    if (group || !Friends::valid(id))
        return Friends::home(id);
    if (!Contacts.entry(id).active() && Seconds >= ContactFarewell[id])
        return Friends::home(id);
    auto spot = Friends::meeting(id);
    if (id == 0) {
        // Stand next to the library entrance, keeping the threshold accessible.
        const auto r = nl::right(spot.yaw);
        spot.x += r.x * 1.08;
        spot.z += r.z * 1.08;
    }
    return spot;
}

bool ANingliuMode::SideGuideAllowed() const {
    if (!Sim || !bGameStarted || bRide || Line.state.aboard || Line.state.waiting >= 0 || School.active() ||
        Flight.flying || StationPath >= 0 || Sim->metro.inside() || Sim->metro.live() || Pin.IsSet ||
        AfterParking.IsSet || TrackedBike >= 0 || TrackingRecovery() || Bikes.toss.active() ||
        Sim->returnBike >= 0 || Sim->forcing || Sim->escort >= 0 || Record.pending() || Action.posing() ||
        Court.active() || Sports.active() || Track.active() || GuardHere() >= 0 ||
        City.gateAt(Sim->focus(), 4.75) >= 0)
        return false;
    // Never supersede the time-sensitive group picture. The violet map pin
    // and the player's N interaction remain available during the main journey.
    return bSandbox || QuestStep >= 3;
}

void ANingliuMode::ContactRoute() {
    const int who = Contacts.tracked();
    if (who < 0 || !SideGuideAllowed())
        return;
    const auto target = Contacts.guide(who, ContactHere());
    if (!target.valid)
        return;
    const auto& p = target.point;
    Goal = {{p.x, p.z}, FString(UTF8_TO_TCHAR(target.label)), p.h, true};
    QuestLine = FString::Printf(TEXT("%s  ·  %s"), UTF8_TO_TCHAR(nl::CampusContacts::profile(who).name),
                                UTF8_TO_TCHAR(target.label));
}

void ANingliuMode::ContactSave() {
    if (!bSandbox && !Save(false))
        Note(TEXT("约定留在本次游戏中，旅程写入失败。请按 F6 重试。"), 5.0);
}

void ANingliuMode::ContactEventNotice(int who, nl::ContactEvent event) {
    if (!nl::CampusContacts::changed(event))
        return;
    const auto& e = Contacts.entry(who);
    const auto& task = nl::CampusContacts::plan(who, e.branch);
    if (event == nl::ContactEvent::Recorded)
        Note(UTF8_TO_TCHAR(task.proof), 3.7);
    if (event == nl::ContactEvent::Scored)
        Note(TEXT("进球了！按 H 收球，回西看台把这一球讲给室友听。"), 3.9);
}

void ANingliuMode::ContactAction(int code) {
    using Result = nl::ContactAction;
    using Friends = nl::CampusContacts;
    if (!Sim || !bGameStarted)
        return;
    if (code == nl::ui::Contacts) {
        if (Page != ENLPage::Play && Page != ENLPage::Phone)
            return;
        ContactUI.open(Contacts);
        ToastTime = 0.0;
        Open(ENLPage::Contacts);
        return;
    }
    if (Page != ENLPage::Contacts || code < nl::ui::FirstContact || code > nl::ui::NextTab)
        return;
    const auto result = ContactUI.act(code, Contacts, ContactContext());
    if (result == Result::Ignored)
        return;
    FieldTrackContact(code);
    Hover = -1;
    Clicks.Reset();
    ToastTime = 0.0;
    if (result == Result::Close) {
        Open(ENLPage::Phone);
        return;
    }
    if (result == Result::Go) {
        Open(ENLPage::Play);
        if (!SideGuideAllowed())
            Note(TEXT("室友地点已标在地图上。现有导航优先，按 M 看紫色标记。"), 4.3);
    }
    if (result == Result::Save || result == Result::Go) {
        if (code == nl::ui::FirstInvitation || code == nl::ui::SecondInvitation) {
            const int who = ContactUI.id();
            Note(FString::Printf(TEXT("约好了，去%s按 N 碰面。"), UTF8_TO_TCHAR(Friends::profile(who).meeting)),
                 3.0);
        }
        Scene.Sound(TEXT("message"), 0.24 * SoundVolume);
        ContactSave();
    }
}

void ANingliuMode::ContactMeet() {
    using Friends = nl::CampusContacts;
    using Event = nl::ContactEvent;
    if (!Sim || Page != ENLPage::Play || !bGameStarted)
        return;
    const auto pos = ContactHere();
    const int who = Contacts.nearby(pos);
    if (who < 0) {
        ContactAction(nl::ui::Contacts);
        return;
    }
    const auto context = ContactContext();
    if (!context.onFoot) {
        Note(TEXT("结束当前活动，步行靠近后按 N。"), 2.0);
        return;
    }
    const auto& e = Contacts.entry(who);
    const int branch = e.branch;
    const auto& task = Friends::plan(who, branch);
    const auto result = Contacts.interact(who, pos, context);
    switch (result) {
        case Event::NeedBook:
            Note(TEXT("按 F 进图书馆，选一本书翻到第二页。"), 3.0);
            return;
        case Event::NeedShot:
            Note(TEXT("在体育馆主球场按 H 开练，投出一球。"), 3.0);
            return;
        case Event::NeedClass:
            Note(TEXT("进教学楼找座位，按 O 完成三道观察题。"), 3.0);
            return;
        case Event::FacePlaza:
            Note(TEXT("转动镜头，面向气象楼再按 N。"), 2.0);
            return;
        case Event::Started:
            Note(UTF8_TO_TCHAR(task.start), 4.2);
            break;
        case Event::Recorded:
            if (who == 1 && branch == 1 && Sim->canPosture(3) == nl::PostureAccess::Ready)
                Sim->requestPosture(3);
            ContactEventNotice(who, result);
            break;
        case Event::Delivered:
        case Event::Repeated:
            ContactFarewell[who] = Seconds + 10.0;
            ContactUI.reward(who, Contacts);
            Open(ENLPage::Contacts);
            Note(UTF8_TO_TCHAR((result == Event::Delivered ? task.thanks : task.repeat)), 4.5);
            break;
        default:
            return;
    }
    Scene.Sound(TEXT("stamp"), 0.36 * SoundVolume);
    ContactSave();
}
