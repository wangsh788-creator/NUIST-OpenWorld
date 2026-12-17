// Teacher's inscription, double stair, virtual second-floor room and back.
// Retain the normal input path, journal and isolated save round trip.
{
    Start(true);
    for (const auto& point : nl::readings::stops) {
        SendTo(point.at, 0.0, point.h);
        expectResult(nl::readings::nearPoint(Sim->player) == &point &&
                         !City.blocked(point.at, point.h, 0.32, 1.78) &&
                         std::abs(City.ground(point.at, point.h).h - point.h) < 0.14,
                     TEXT("campus reading at a walkable point"));
        Interact();
        expectResult(Toast == UTF8_TO_TCHAR(point.text) && !School.active(),
                     TEXT("read inscription without entering building"));
        expectResult(!nl::readings::nearPoint({point.at, point.h + 3.74, 0.0}),
                     TEXT("inscriptions stay on the ground"));
    }
    const auto& towerWing = nl::teachingSite(nl::changwangSite);
    const auto landing = towerWing.outside();
    constexpr int labCourse = nl::CampusLessons::chart;
    SendTo({-2045.964, 179.360}, landing.ang, 0.565);
    Act(nl::ui::Directory);
    Act(568);
    UpdateMission();
    RouteUpdate();
    expectResult(Pin.IsSet && (Pin.Location - landing.p).len() < 0.001 && Pin.Label == TEXT("长望楼") &&
                     SchoolDoor() < 0,
                 TEXT("Changwang guide selects upper landing only"));
    Act(508);
    expectResult(!School.active(), TEXT("no Changwang entrance at the inscription"));
    SendTo(landing.p, landing.ang, landing.h);
    if (expectResult(SchoolDoor() == nl::changwangSite, TEXT("recognize Changwang upper door"))) {
        Interact();
        if (expectResult(School.changwang() && School.shownLevel() == 2 && School.byDoor() && !Pin.IsSet &&
                             School.rooms.size() == 6,
                         TEXT("enter the information centre"))) {
            auto toPoint = [&](nl::V goal) {
                nl::Commands walkLab;
                for (int n = 0; n < 380; ++n) {
                    const nl::V move = goal - School.pos;
                    if (move.len() < 0.038)
                        return true;
                    walkLab.view = move.yaw() + towerWing.yaw;
                    walkLab.throttle = std::min(1.0, move.len() * 60.0 / 2.72);
                    frame(1.0 / 60.0, walkLab);
                }
                return false;
            };
            const auto lab = School.rooms[1];
            Act(nl::ui::Directory);
            Act(531);
            expectResult(GuidedRoom == 1 && toPoint({towerWing.axis, 0.0}) && toPoint({lab.door, 0.0}) &&
                             toPoint({lab.door, lab.center()}) && School.here() == 1 && GuidedRoom < 0,
                         TEXT("walk through the lobby into Changwang room 202"));
            expectResult(toPoint({lab.door, lab.lectern().z + 0.946}) && School.byDesk(),
                         TEXT("reach computer lab podium"));
            Interact();
            Act(513);
            Act(513);
            Act(514);
            expectResult(School.state(1).slide == 2 && School.state(1).dim,
                         TEXT("project moving average in room 202"));
            for (int n = 0; n < int(School.chairs.size()) && School.seat < 0; ++n) {
                const auto& chair = School.chairs[n];
                if (chair.room != 1 || chair.person >= 0)
                    continue;
                nl::V beside;
                if (!School.aisleFor(n, beside))
                    continue;
                School.pos = beside;
                School.smoothHeight = School.ground(beside);
                School.sync(*Sim);
                if (School.closestSeat() >= 0 && !School.byDesk())
                    Interact();
            }
            const int labSeat = School.seat, previousWeather = WeatherLessons.completed();
            Act(nl::ui::FirstLessonAnswer);
            if (expectResult(labSeat >= 0 && Page == ENLPage::Lesson && WeatherClass.site() == labCourse,
                             TEXT("sit at a computer and open the hourly plot"))) {
                Act(711);
                expectResult(ChartPoint == 3, TEXT("no cursor before submitting an answer"));
                Act(701 + WeatherClass.question().correct);
                Act(711);
                expectResult(ChartPoint == 2 && nl::chart::value(ChartPoint) == 14,
                             TEXT("temperature cursor moves to ten"));
                Act(704);
                Act(701 + WeatherClass.question().correct);
                Act(712);
                expectResult(ChartPoint == 3 && nl::chart::delta(ChartPoint) == 3,
                             TEXT("compare changes at eleven"));
                Act(713);
                expectResult(ChartPoint == 2 && nl::chart::delta(ChartPoint) == 4,
                             TEXT("reset rises to nine-ten"));
                Act(709);
                const auto inLab = SaveText();
                expectResult(LoadText(inLab) && School.changwang() && School.seat == labSeat &&
                                 School.state(1).slide == 2 && School.state(1).dim &&
                                 WeatherLessons.entry(labCourse).answered() == 2,
                             TEXT("reload 202 seat, projector, lights and partial grade"));
                Act(nl::ui::FirstLessonAnswer);
                Act(704);
                Act(701 + WeatherClass.question().correct);
                expectResult(WeatherClass.index() == 2 && nl::chart::mean(ChartPoint) == 15.0,
                             TEXT("eleven o'clock centred moving average"));
                const auto complete = WeatherLessons.entry(labCourse);
                for (int n = 0; n < 7; ++n)
                    Act(711);
                expectResult(ChartPoint == 1, TEXT("left boundary has three samples"));
                for (int n = 0; n < 7; ++n)
                    Act(712);
                expectResult(ChartPoint == 5, TEXT("right boundary has three samples"));
                Act(704);
                Act(710);
                Act(707);
                Act(711);
                expectResult(WeatherClass.view() == nl::LessonView::Review && ChartPoint == 2 &&
                                 complete.best == 100 && WeatherLessons.entry(labCourse) == complete &&
                                 WeatherLessons.completed() == previousWeather,
                             TEXT("moving average and review preserve grades and weather credits"));
                Act(709);
                Act(512);
            }
            Act(nl::ui::LeaveBuilding);
            frame(0.04);
            expectResult(!School.active() && (Sim->player.p - landing.p).len() < 0.16 &&
                             std::abs(Sim->player.h - nl::changwang::landing) < 0.075 &&
                             SchoolDoor() == nl::changwangSite,
                         TEXT("return to the upper Changwang landing"));
        }
    }
    Start(true);
    EnableFreedom();
    Act(nl::ui::Directory);
    Act(508);
    expectResult(School.changwang() && School.shownLevel() == 2,
                 TEXT("directory key nine enters the information centre"));
    Act(nl::ui::LeaveBuilding);
    Act(nl::ui::Roam);
    FreeAction(nl::ui::Viewfinder);
    FreeAction(459);
    FreeAction(492); // page 3, Qinyuan Lane
    const auto atLane = Sim->focus();
    const auto liveCount = Life->actors.size();
    expectResult(CanPhotoStreet() && liveCount > 0 && !bQuietPhoto,
                 TEXT("spawn campus life before preset camera freezes"));
    TogglePhotoStreet();
    expectResult(bQuietPhoto && Life->actors.size() == liveCount && (Sim->focus().p - atLane.p).len() < 0.001,
                 TEXT("quiet camera hides actors without moving them"));
    FinishPhoto(EPhotoFinish::Cancel);
    expectResult(Page == ENLPage::Play && !bQuietPhoto && Life->actors.size() == liveCount,
                 TEXT("return to live street"));
    UE_LOG(LogTemp, Display,
           TEXT("N219 VERIFY Changwang 2F, 202, plot, cursor, independent grade, save and return"));
}
