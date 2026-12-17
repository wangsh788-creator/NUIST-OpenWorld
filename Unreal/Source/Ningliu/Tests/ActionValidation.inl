// Validate the contacts produced by the renderer, not only synthetic NPCs.
// This path is reachable only with both -NingTest and -NingVerify.
{
    using Stage = nl::Conduct::Stage;
    using Phase = nl::Sparring::Phase;
    Start(false);
    SendTo({-1528.41, 254.47}, 0.0, 0.075);
    auto show = [&]() {
        UpdateVisuals(1.0 / 60.0);
    };
    auto tickContact = [&](bool tap, bool held, bool guard = false) {
        Gesture = {tap, held, guard, ViewYaw};
        frame(1.0 / 60.0);
        show();
    };
    auto rest = [&](int n) {
        Gesture = {};
        for (int j = 0; j < n; j++)
            frame(1.0 / 60.0);
    };
    show();
    expectResult(ActionsAllowed() && Action.find(nl::castId(nl::Role::Friend, 0)),
                 TEXT("visible roommate is a valid contact"));
    for (int j = 0; j < 24; j++)
        tickContact(!j, true);
    expectResult(Action.arming && !Action.striking() && Action.confirm > 0.36,
                 TEXT("warning and release interval"));
    tickContact(false, false);
    expectResult(!Action.arming && Action.confirm == 0 && !Record.pending(), TEXT("tap cancelled in story"));
    for (int j = 0; j < 53; j++)
        tickContact(false, true);
    expectResult(!Action.arming && !Action.striking() && !Record.count(),
                 TEXT("held menu input cannot start an incident"));
    Sandbox();
    show();
    for (int j = 0; j < 93; ++j)
        tickContact(j == 0 || j == 18 || j == 43, false);
    expectResult(Action.longest == 3 && !Action.responses.empty() && Action.responses.front().fall() > 0.79 &&
                     !Record.count(),
                 TEXT("three-hit animation and balance recovery in free mode"));
    expectResult(Response.calls.size() == 1 && !Response.last()->police && Response.last()->age > 1.1,
                 TEXT("three contacts on one site share one arrival clock"));
    rest(185);
    expectResult(Action.responses.empty() && !Action.posing(), TEXT("free contacts can recover"));
    rest(205);
    show();
    expectResult(Response.last() && Response.last()->here() && Response.last()->duration < 10.0 &&
                     Scene.Responders.Num() == 6 && Scene.Responders[0].Root &&
                     Scene.Responders[0].Root->IsVisible() && !Record.pending() && ActionsAllowed(),
                 TEXT("visible response within ten seconds, sandbox controls retained"));
    Sandbox();
    expectResult(!bSandbox && Response.calls.empty() && Record.count() == 0,
                 TEXT("sandbox contact leaves no record"));
    show();
    // Actually write the notice to the test-only slot. Check the stopped
    // instant and both sides of signing. No player save path is involved.
    VerificationSlots = TestDir / TEXT("ActionSaves") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
    for (int j = 0; j < 57 && !Record.pending(); ++j)
        tickContact(!j, true);
    expectResult(Record.stage == Stage::Stopped && Record.school == 1 && Record.visits == 0 &&
                     Record.whom == nl::Role::Friend && !ActionsAllowed(),
                 TEXT("actual story contact generates one warning"));
    const double seen = Sim->skytime;
    const auto point = Sim->player.p;
    expectResult(Resume() && Record.stage == Stage::Stopped, TEXT("resume after an incident"));
    for (int t = 0; t < 595 && Response.last() && !Response.last()->here(); ++t)
        rest(1);
    show();
    UpdateCamera(0.016);
    expectResult(Response.last() && Response.last()->here() && Response.last()->age <= 10.0 &&
                     Response.last()->police == Record.police && Record.stage == Stage::Stopped &&
                     Scene.Responders.Num() == 6 && Scene.Responders[Record.police ? 3 : 0].Root->IsVisible() &&
                     (Response.last()->site.p - Response.last()->officer.p).len() < 2.65,
                 TEXT("on-site response precedes office transition"));
    rest(117);
    show();
    UpdateCamera(0.016);
    expectResult(Record.stage == Stage::Approach && !Record.nearDesk() &&
                     (Sim->player.p - point).len() < 0.001 && FMath::Abs(seen - Sim->skytime) < 0.001,
                 TEXT("office pauses original scene"));
    MeetInput(true, 0.016);
    rest(140);
    expectResult(Record.nearDesk() && Record.stage == Stage::Record, TEXT("guided approach to office desk"));
    Sandbox();
    expectResult(bSandbox && !Record.count() && ActionsAllowed(),
                 TEXT("free mode can leave an interrupted meeting"));
    Sandbox();
    expectResult(!bSandbox && Record.stage == Stage::Record && Record.school == 1,
                 TEXT("F5 restores the notice"));
    rest(24);
    MeetInput(true, 0.016);
    show();
    UpdateCamera(0.016);
    expectResult(Record.stage == Stage::Signed && Resume() && Record.stage == Stage::Signed,
                 TEXT("signed notice is persisted"));
    MeetInput(true, 0.016);
    expectResult(Record.stage == Stage::Signed, TEXT("signature protected against double click"));
    rest(26);
    MeetInput(true, 0.016);
    MeetInput(true, 0.016);
    expectResult(!Record.pending() && Record.count() == 1 && FMath::Abs(Sim->skytime - seen - 12.0) < 0.001 &&
                     (Sim->player.p - point).len() < 0.001 && Resume() && !Record.pending(),
                 TEXT("12 minutes exactly once"));
    auto invalid = Record;
    invalid.local = {11.0, -5.0};
    Record = invalid;
    FString corrupt = SaveText();
    Record.local = {0.0, 0.0};
    expectResult(!LoadText(corrupt) && Record.count() == 1 && Record.valid(),
                 TEXT("reject bad meeting coordinates atomically"));
    show();
    for (int j = 0; j < 57 && !Record.pending(); ++j)
        tickContact(!j, true);
    expectResult(Record.police && Record.school == 1 && Record.visits == 1,
                 TEXT("repeat campus incident goes to police"));
    VerificationSlots.Reset();
    bHasSave = false;
    Start(false);
    const auto& guard = City.guards.at(2);
    const auto incoming = (guard.center - guard.stand).unit();
    SendTo(guard.stand + incoming * 0.92, (incoming * -1.0).yaw(), City.ground(guard.stand).h);
    show();
    expectResult(Action.find(nl::castId(nl::Role::Guard, 2)) != nullptr, TEXT("officer rig registered"));
    Sim->skytime = 1438.0;
    WorldTime = (1438.0 - 992.0) * 10.0;
    for (int j = 0; j < 54 && !Record.pending(); j++)
        tickContact(!j, true);
    expectResult(Record.police && Record.visits == 1 && Record.whom == nl::Role::Guard &&
                     Record.stage == Stage::Stopped,
                 TEXT("visible officer unobstructed by own world capsule"));
    for (int t = 0; t < 595 && Response.last() && !Response.last()->here(); ++t)
        rest(1);
    show();
    UpdateCamera(0.016);
    expectResult(Response.last() && Response.last()->here() && Response.last()->age <= 10.0 &&
                     Response.last()->police == Record.police && Record.stage == Stage::Stopped &&
                     Scene.Responders.Num() == 6 && Scene.Responders[Record.police ? 3 : 0].Root->IsVisible() &&
                     (Response.last()->site.p - Response.last()->officer.p).len() < 2.65,
                 TEXT("on-site response precedes office transition"));
    rest(117);
    show();
    UpdateCamera(0.016);
    const double beforePolice = Sim->skytime;
    const auto sceneBefore = Sim->player;
    MeetInput(true, 0.016);
    rest(139);
    MeetInput(true, 0.016);
    rest(37);
    show();
    UpdateCamera(0.016);
    MeetInput(true, 0.016);
    expectResult(Record.visits == 1 && !Record.school && !Record.pending(), TEXT("police form completed once"));
    expectResult(std::abs(Sim->skytime - std::fmod(beforePolice + 40.0, 1440.0)) < 0.001 && LateForPhoto(),
                 TEXT("40 minute delay carries past midnight"));
    expectResult((sceneBefore.p - Sim->player.p).len() < 0.001, TEXT("original scene after police form"));
    Start(false);
    EnableFreedom();
    FreeAction(nl::ui::Sparring);
    show();
    expectResult(Action.drill.active() && !Court.active() && Partner.Root && Partner.Root->IsVisible(),
                 TEXT("practice partner on court"));
    for (int n = 0; n < 230 && !Action.drill.blocked; n++)
        tickContact(false, false, true);
    expectResult(Action.drill.blocked > 0.0 && !Action.drill.against, TEXT("partner can be blocked"));
    for (int n = 0; n < 1300 && !Action.drill.over(); n++) {
        const bool hit = Action.drill.phase == Phase::Feint && Action.drill.timer > 0.135 && !Action.striking();
        tickContact(hit, hit);
    }
    expectResult(Action.drill.phase == Phase::Won && Action.drill.points == 5 && !Record.count(),
                 TEXT("win sparring by scoring 5 points"));
    Practice(true);
    show();
    expectResult(Action.drill.phase == Phase::Ready && !Action.drill.points, TEXT("sparring restart"));
    for (int n = 0; n < 1300 && !Action.drill.over(); n++)
        frame(1.0 / 60.0);
    expectResult(Action.drill.phase == Phase::Lost && Action.drill.against == 5 && !Record.count(),
                 TEXT("live sparring loss leaves no record"));
    for (int gender = 0; gender < 2; ++gender) {
        Person.Gender = gender;
        FreeAction(nl::ui::Basketball);
        show();
        DrawCourt();
        expectResult(Court.active() && !Action.drill.active() && !ActionsAllowed() && CourtBall &&
                         !Partner.Root->IsVisible() && Court.aligned,
                     TEXT("basketball replaces sparring"));
        expectResult(CourtDisplay && DisplayedScore.active() && DisplayedScore.clock == 24 &&
                         DisplayedScore.points == 0,
                     TEXT("LED practice clock at possession start"));
        for (int n = 0; n < 129; ++n) {
            bCourtHeld = n >= 10 && n < 32;
            bCourtTap = n == 10;
            frame(1.0 / 30.0);
            if (n == 32 || n == 38 || n == 72 || n == 76) {
                show();
                DrawCourt();
                UpdateCamera(1.0 / 30.0);
            }
        }
        expectResult(Court.ready() && Court.made == 1 && Court.attempts == 1 && Court.points == 2 &&
                         Court.streak == 1,
                     TEXT("actual shot to rebound at 30 fps"));
        DrawCourt();
        expectResult(DisplayedScore.points == 2 && DisplayedScore.streak == 1 && DisplayedScore.made == 1 &&
                         DisplayedScore.attempts == 1 && DisplayedScore.minute == int(CurrentTime()) % 1440,
                     TEXT("LED results agree with the court and campus time"));
        FreeAction(nl::ui::Sparring);
        DrawCourt();
        expectResult(!DisplayedScore.active(), TEXT("LED idle after leaving practice"));
        expectResult(!Court.active() && Action.drill.active(), TEXT("swap from basketball to sparring"));
    }
    FreeAction(nl::ui::Basketball);
    ToggleFlight();
    show();
    DrawCourt();
    expectResult(Flight.flying && !Court.active() && !ActionsAllowed(),
                 TEXT("flight independent from practice"));
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY activities=2 records=2 isolated=1"));
    Person = original;
    bGameStarted = false;
    VerificationSlots.Reset();
    bHasSave = false;
    KeyDelay = 0;
}
