// 1.2: a second-floor door, a long gallery and a non-weather lesson.
// Use the actual actions and serializer (with an isolated -NingTest profile).
{
    Start(true);
    constexpr int opticsCourse = nl::CampusLessons::optics;
    const auto& ouSite = nl::teachingSite(nl::oufangSite);
    const auto porch = ouSite.outside();
    const auto approach = ouSite.outside(7.8);
    SendTo(approach.p, approach.ang, City.ground(approach.p).h);
    Act(nl::ui::Directory);
    Act(nl::ui::FirstEntrance + 7);
    UpdateMission();
    RouteUpdate();
    expectResult(Pin.IsSet && (Pin.Location - porch.p).len() < 0.001 && Pin.Label == TEXT("藕舫楼"),
                 TEXT("Ou Fang directory pin is the west door"));
    Act(nl::ui::FirstBuilding + 7);
    expectResult(!School.active(), TEXT("cannot enter the gallery at a distance in story mode"));
    nl::Commands towardOu;
    towardOu.view = approach.ang;
    towardOu.throttle = 1.0;
    for (int n = 0; n < 288 && SchoolDoor() != nl::oufangSite; ++n)
        frame(1.0 / 60.0, towardOu);
    if (expectResult(SchoolDoor() == nl::oufangSite, TEXT("walk up the eight Ou Fang steps"))) {
        Interact();
        if (expectResult(School.oufang() && School.shownLevel() == 2 && School.byDoor() && !Pin.IsSet,
                         TEXT("Ou Fang door connects to the second floor"))) {
            const FString lobbySlot = SaveText();
            expectResult(LoadText(lobbySlot) && School.oufang() && School.byDoor() && School.level == 1,
                         TEXT("load in west vestibule"));
            const auto oldPos = School.pos;
            for (int n = 0; n < 260 && School.pos.z > 32.8; ++n)
                frame(1.0 / 60.0, towardOu);
            const FString hallSlot = SaveText();
            const auto hallPosition = School.pos;
            expectResult(hallPosition.z < oldPos.z - 7.0 && LoadText(hallSlot) &&
                             (School.pos - hallPosition).len() < 0.001 && School.pos.z > nl::oufang::join,
                         TEXT("walk into the exhibition hall and reload the exact location"));
            for (int n = 0; n < 880 && School.pos.z > 1.0; ++n)
                frame(1.0 / 60.0, towardOu);
            expectResult(School.pos.z < 1.1 && School.here() < 0,
                         TEXT("cross the glazed gallery to the teaching wing"));
            bool seatedOu = false;
            for (int n = 0; n < int(School.chairs.size()) && !seatedOu; ++n) {
                const auto& chair = School.chairs[n];
                if (chair.room != 0 || chair.person >= 0)
                    continue;
                nl::V aisle;
                if (!School.aisleFor(n, aisle))
                    continue;
                School.pos = aisle;
                School.smoothHeight = School.ground(aisle);
                School.sync(*Sim);
                if (School.closestSeat() < 0 || School.byDesk())
                    continue;
                Interact();
                seatedOu = School.seat >= 0;
            }
            if (expectResult(seatedOu && School.here() == 0, TEXT("sit at an open optics bench in 201"))) {
                const int originalSeat = School.seat;
                Act(nl::ui::ToggleRoomLight);
                Act(nl::ui::RoomActivity);
                Act(nl::ui::RoomActivity);
                const int weatherCredit = WeatherLessons.completed();
                Act(nl::ui::Lesson);
                if (expectResult(Page == ENLPage::Lesson && WeatherClass.site() == opticsCourse,
                                 TEXT("O opens the optics course in 201"))) {
                    Act(nl::ui::FirstLessonAnswer + WeatherClass.question().correct);
                    const auto submitted = WeatherLessons.entry(opticsCourse);
                    Act(nl::ui::NextSample);
                    expectResult(BeamAngle == 31 && submitted.answered() == 1 &&
                                     WeatherLessons.entry(opticsCourse) == submitted,
                                 TEXT("the angle slider never edits a recorded answer"));
                    Act(nl::ui::ResetSample);
                    expectResult(BeamAngle == 30, TEXT("reset incidence"));
                    Act(nl::ui::LeaveLesson);
                    const auto benchSave = SaveText();
                    expectResult(LoadText(benchSave) && School.oufang() && School.seat == originalSeat &&
                                     School.state(0).dim && School.state(0).slide == 1 &&
                                     WeatherLessons.entry(opticsCourse) == submitted,
                                 TEXT("restore 201 light, slide, seat and in-progress answer"));
                    Act(nl::ui::Lesson);
                    expectResult(WeatherClass.index() == 0 && WeatherClass.view() == nl::LessonView::Feedback,
                                 TEXT("resume at last submitted answer"));
                    for (int n = 1; n <= 2; ++n) {
                        Act(nl::ui::AdvanceLesson);
                        Act(nl::ui::FirstLessonAnswer + WeatherClass.question().correct);
                    }
                    const auto earned = WeatherLessons.entry(opticsCourse);
                    for (int n = 0; n < 11; ++n)
                        Act(nl::ui::PreviousSample);
                    expectResult(BeamAngle == 41 && !nl::optics::trace(2, BeamAngle).total,
                                 TEXT("glass at 41 degrees has transmission"));
                    Act(nl::ui::NextSample);
                    expectResult(BeamAngle == 42 && nl::optics::trace(2, BeamAngle).total,
                                 TEXT("glass at 42 degrees reflects"));
                    Act(nl::ui::AdvanceLesson);
                    expectResult(earned.best == 100 && WeatherClass.view() == nl::LessonView::Summary &&
                                     WeatherLessons.completed() == weatherCredit,
                                 TEXT("optics elective has no weather credit"));
                    Act(nl::ui::LeaveLesson);
                    Sandbox();
                    Act(nl::ui::Lesson);
                    expectResult(bSandbox && WeatherClass.practice() && WeatherClass.index() == 0,
                                 TEXT("optics practice uses a fresh sheet"));
                    Act(nl::ui::FirstLessonAnswer);
                    Act(nl::ui::LeaveLesson);
                    Sandbox();
                    expectResult(!bSandbox && School.seat == originalSeat && School.oufang() &&
                                     WeatherLessons.entry(opticsCourse) == earned,
                                 TEXT("returning from practice preserves the journey score"));
                }
                Act(nl::ui::InteractIndoors);
            }
            School.changeLevel(0);
            School.sync(*Sim);
            const FString groundSlot = SaveText();
            expectResult(LoadText(groundSlot) && School.oufang() && School.level == 0,
                         TEXT("restoring 1F must not take the default 2F arrival"));
            Act(nl::ui::LeaveBuilding);
            frame(0.04);
            expectResult(!School.active() && (Sim->player.p - porch.p).len() < 0.16 &&
                             std::abs(Sim->player.h - porch.h) < 0.06 &&
                             !City.blocked(Sim->player.p, Sim->player.h, 0.29, 1.76),
                         TEXT("return to the outdoor landing from an interior"));
        }
    }
    Start(true);
    EnableFreedom();
    Act(nl::ui::Directory);
    Act(nl::ui::FirstBuilding + 6);
    expectResult(School.library() && nl::directory::course(School.site) < 0,
                 TEXT("directory key seven still opens the library"));
    Act(nl::ui::LeaveBuilding);
    Act(nl::ui::Directory);
    Act(nl::ui::FirstBuilding + 7);
    expectResult(School.oufang() && School.shownLevel() == 2 && nl::commons::valid(7) &&
                     !nl::commons::valid(62),
                 TEXT("directory key eight is independent of legacy social sites"));
    Act(nl::ui::LeaveBuilding);
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY Ou Fang west steps, 2F, 201 optics, free practice, 1F save"));
}
