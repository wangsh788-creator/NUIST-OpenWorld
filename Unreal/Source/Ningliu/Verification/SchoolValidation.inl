// Exercise actual mode transitions, including walking from the outdoor
// porches. Isolated test mode cannot touch the player's journey or album.
{
    int floors = 0, roomsSeen = 0, inClass = 0;
    for (int place = 0; place < nl::teachingCount; ++place) {
        Start(true);
        const auto& site = nl::teachingSite(place);
        const auto at = site.outside(4.2);
        SendTo(at.p, at.ang, at.h);
        Act(nl::ui::Directory);
        expectResult(Page == ENLPage::Directory && !School.active(), TEXT("open school directory in story"));
        Act(nl::ui::FirstEntrance + place);
        UpdateMission();
        RouteUpdate();
        expectResult(Pin.IsSet && (Pin.Location - site.outside().p).len() < 0.001,
                     TEXT("select exact teaching entrance"));
        Act(nl::ui::FirstBuilding + place);
        expectResult(!School.active(), TEXT("journey cannot warp inside"));
        nl::Commands forward;
        forward.view = at.ang;
        forward.throttle = 1.0;
        for (int step = 0; step < 178 && SchoolDoor() != place; ++step)
            frame(1.0 / 60, forward);
        if (!expectResult(SchoolDoor() == place, TEXT("walk to real exterior entrance")))
            continue;
        Interact();
        if (!expectResult(School.site == place && School.byDoor() && !Pin.IsSet,
                          TEXT("porch connects to lobby")))
            continue;
        auto savedEntrance = SaveText();
        expectResult(LoadText(savedEntrance) && School.site == place && School.byDoor(),
                     TEXT("read lobby state"));
        if (!site.auditorium()) {
            School.changeLevel(0);
            School.sync(*Sim);
            Interact();
            expectResult(bElevator && Page == ENLPage::Directory, TEXT("activate elevator"));
            Act(nl::ui::FirstFloor + site.levels - 1);
            expectResult(School.level == site.levels - 1 && School.byLift() && Page == ENLPage::Play,
                         TEXT("take elevator to top"));
            for (int dir : {1, -1}) {
                School.changeLevel(dir > 0 ? 0 : 1);
                School.between = 0;
                School.pos = {School.divider() - dir * 1.139, School.landing() - 0.824};
                School.smoothHeight = School.ground(School.pos);
                School.sync(*Sim);
                const auto pos = School.pos;
                const auto alt = Sim->player.h;
                auto stairs = SaveText();
                expectResult(LoadText(stairs) && School.between == 0 && (School.pos - pos).size2() < 0.0001 &&
                                 std::abs(Sim->player.h - alt) < 0.001,
                             TEXT("save during switchback"));
            }
            School.changeLevel(0);
        }
        // Approach a real seat via the walkable strip behind it, never by
        // warping through the desk from which the interaction is activated.
        bool found = false;
        for (const auto& c : School.chairs) {
            if (c.person >= 0 || found || c.room != 0)
                continue;
            for (double dx : {0.762, -1.221}) {
                const auto side = nl::front(School.seatedBearing(c) - site.yaw);
                nl::V pos = c.p - side * dx;
                if (!School.canStand(pos))
                    continue;
                School.pos = pos;
                if (School.byDoor() || School.byDesk() || School.closestSeat() < 0)
                    continue;
                School.smoothHeight = School.ground(pos);
                School.sync(*Sim);
                Interact();
                found = School.seat >= 0;
                if (found)
                    break;
            }
        }
        if (expectResult(found, TEXT("F sits at an open desk"))) {
            ++inClass;
            const int number = School.seat;
            const auto nearby = School.beforeSeat;
            const bool media = School.rooms[0].hasScreen();
            Act(nl::ui::ToggleRoomLight);
            if (media) {
                Act(nl::ui::RoomActivity);
                Act(nl::ui::RoomActivity);
            }
            auto seated = SaveText();
            expectResult(LoadText(seated) && School.seat == number && School.state(0).dim &&
                             School.state(0).slide == (media ? 1 : -1),
                         TEXT("resume saved room lights and screen"));
            if (place == 0) {
                FString broken = seated;
                broken.ReplaceInline(TEXT("\"schoolSite\": 0"), TEXT("\"schoolSite\": 90"));
                expectResult(broken != seated && !LoadText(broken) && School.seat == number,
                             TEXT("reject invalid classroom without replacing world"));
            }
            Sandbox();
            expectResult(bSandbox && Sim->unrestricted && School.seat == number,
                         TEXT("enter freedom while seated"));
            Act(nl::ui::ToggleRoomLight);
            Act(nl::ui::ToggleFlight);
            frame(0.025);
            expectResult(Flight.flying && !School.active() &&
                             Sim->player.h > site.base + site.levels * site.rise,
                         TEXT("fly away from classroom"));
            Sandbox();
            expectResult(!bSandbox && !Flight.flying && School.site == place && School.seat == number &&
                             School.state(0).dim,
                         TEXT("F5 restores seated story"));
            Interact();
            expectResult(School.seat < 0 && (School.pos - nearby).size2() < 0.0001 &&
                             School.canStand(School.pos),
                         TEXT("stand into the original aisle"));
            Interact();
            const int firstChoice = School.seat;
            Act(nl::ui::SeatRight);
            const int alternate = School.seat;
            expectResult(firstChoice == number && alternate >= 0 && alternate != number &&
                             School.chairs[alternate].person < 0 && School.canStand(School.beforeSeat),
                         TEXT("choose a free neighbouring seat"));
            if (alternate >= 0) {
                auto seatSave = SaveText();
                expectResult(LoadText(seatSave) && School.seat == alternate,
                             TEXT("save an alternate classroom seat"));
                Act(nl::ui::SeatLeft);
                expectResult(School.seat == number, TEXT("seat selection reverses"));
                Act(nl::ui::InteractIndoors);
                expectResult(School.seat < 0 && School.canStand(School.pos),
                             TEXT("leave seat in a clear aisle"));
            }
        }
        Act(nl::ui::LeaveBuilding);
        expectResult(!School.active() && SchoolDoor() == place &&
                         !City.blocked(Sim->player.p, Sim->player.h, 0.3, 1.74),
                     TEXT("leave at clear porch"));
        Interact();
        expectResult(School.site == place && School.state(0).dim,
                     TEXT("room keeps settings after going outside"));
        if (School.active() && School.byDoor())
            Interact();
        Act(nl::ui::StartRoaming);
        Act(nl::ui::Roam);
        Act(nl::ui::FirstBuilding + place);
        if (!expectResult(bSandbox && School.site == place, TEXT("Q direct entrance")))
            continue;
        for (int f = 0; f < site.levels; ++f) {
            ++floors;
            if (f)
                Act(nl::ui::FirstFloor + f);
            expectResult(School.level == f && School.canStand(School.pos), TEXT("arrive on selected floor"));
            for (int k = 0; k < int(School.rooms.size()); ++k) {
                ++roomsSeen;
                Act(nl::ui::Directory);
                Act(nl::ui::FirstRoom + k);
                if (!expectResult(School.here() == k && School.canStand(School.pos) && Page == ENLPage::Play,
                                  TEXT("directory selects reachable room"))) {
                    UE_LOG(LogTemp, Display, TEXT("N219 room failure site=%d f=%d room=%d"), place, f, k);
                }
            }
        }
        Act(nl::ui::RoamCar);
        expectResult(!School.active() && Sim->driving >= 0 && Sim->cars[Sim->driving].type == nl::Type::Sedan,
                     TEXT("summon car from class"));
        Act(nl::ui::FirstBuilding + place);
        Act(nl::ui::RideMetro);
        expectResult(bRide && !School.active() && !Flight.flying && Sim->driving < 0, TEXT("S8 from class"));
        Act(nl::ui::FirstBuilding + place);
        BikeAction(nl::ui::Bikes);
        Act(nl::ui::GateChallenge);
        expectResult(!School.active() && Bikes.valid(Sim->driving) && !bRide,
                     TEXT("gate challenge from class"));
    }
    if (nl::busui::ready(Line))
        for (int roomSite = 0; roomSite < nl::interiorCount; ++roomSite) {
            Start(true);
            EnableFreedom();
            const auto& stop = Line.stops[roomSite % 6];
            SendTo(stop.curb.p, stop.curb.ang, stop.curb.h);
            Line.restore({stop.arrival + 1.0});
            Act(nl::busui::action);
            Line.requestExit();
            expectResult(Line.state.aboard && Line.state.requested,
                         TEXT("board E1 before selecting an interior"));
            Act(nl::ui::Roam);
            Act(nl::ui::FirstBuilding + roomSite);
            frame(0.05);
            expectResult(Page == ENLPage::Play && School.site == roomSite && !Line.state.aboard &&
                             Line.state.waiting < 0 && !Line.state.requested && !bRide &&
                             (School.building().world(School.pos) - Sim->player.p).size2() < 0.0001,
                         TEXT("roaming classroom takes over E1 seat and controls"));
            Act(nl::ui::Roam);
            Act(roomSite % 2 ? 452 : 453);
            expectResult(!School.active() && (roomSite % 2 ? Action.drill.active() : Court.active()),
                         TEXT("sport before a second indoor visit"));
            Act(nl::ui::Roam);
            Act(nl::ui::FirstBuilding + roomSite);
            frame(0.05);
            expectResult(School.site == roomSite && !Court.active() && !Action.drill.active() &&
                             School.canStand(School.pos),
                         TEXT("Q ends practice before entering a building"));
            Act(nl::ui::LeaveBuilding);
            expectResult(!School.active() && !Line.state.aboard && Sim->driving < 0,
                         TEXT("leave the new interior normally"));
        }
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY classroom floors=%d rooms=%d seated=%d"), floors, roomsSeen,
           inClass);
    expectResult(floors == 33 && roomsSeen == 234 + nl::mingde::northRooms * 7 && inClass == 6,
                 TEXT("all playable teaching wings"));
}
