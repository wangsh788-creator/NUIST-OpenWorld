// Mingde remains a single school. Validate a real traversal without using
// fast travel or changing site when the player enters the west passage.
{
    Start(true);
    const auto courtDoor = nl::mingde::outside();
    const auto approach = nl::mingde::outside(5.93);
    SendTo(approach.p, approach.ang, City.ground(approach.p, 0.05).h);
    nl::Commands toward;
    toward.view = approach.ang;
    toward.throttle = 1.0;
    for (int n = 0; n < 242 && SchoolDoor() != nl::mingde::index; ++n)
        frame(1.0 / 60.0, toward);
    expectResult(SchoolDoor() == nl::mingde::index, TEXT("walk to north entrance of Mingde"));
    Interact();
    if (expectResult(School.mingde() && School.northMingde && School.byDoor(),
                     TEXT("enter north building from court"))) {
        auto along = [&](nl::V goal) {
            for (int n = 0; n < 610; ++n) {
                const auto delta = goal - School.pos;
                if (delta.len() < 0.03)
                    break;
                nl::Commands go;
                go.view = School.building().yaw + delta.yaw();
                go.sprint = true;
                go.throttle = std::min(1.0, delta.len() * 60.0 / 4.64);
                const auto before = School.pos;
                frame(1.0 / 60.0, go);
                if (!School.mingde() || (before - School.pos).len() > 0.091 || School.level ||
                    School.between >= 0)
                    break;
            }
            expectResult(School.mingde() && (School.pos - goal).len() < 0.05 && School.canStand(School.pos),
                         TEXT("continuous Mingde walk, no teleport"));
        };
        along({nl::mingde::doorX, -31.26});
        const auto& room08 = School.rooms[nl::mingde::southRooms];
        const double dx = room08.door;
        along({dx, -31.26});
        along({dx, nl::mingde::hallLine - 0.997});
        expectResult(School.here() == nl::mingde::southRooms, TEXT("reach north classroom 108"));
        Act(nl::ui::RoomActivity);
        Act(nl::ui::ToggleRoomLight);
        const auto controls = SaveText();
        expectResult(LoadText(controls) && School.here() == nl::mingde::southRooms &&
                         School.state(nl::mingde::southRooms).dim &&
                         School.state(nl::mingde::southRooms).slide == 0,
                     TEXT("north classroom lamp and projector survive save"));
        along({dx, -31.26});
        along({nl::mingde::passage, -31.26});
        along({nl::mingde::passage, -14.88});
        const auto west = SaveText();
        expectResult(LoadText(west) && School.northMingde && nl::mingde::inLink(School.pos),
                     TEXT("restore west link"));
        Act(nl::ui::Directory);
        Act(nl::ui::FirstRoom);
        expectResult(GuidedRoom == 0 && nl::mingde::inLink(School.pos),
                     TEXT("mark south room from west passage"));
        along({nl::mingde::passage, 0.0});
        along({0.0, 0.0});
        along({0.0, 5.34});
        const auto southDoor = School.building().outside();
        Interact();
        expectResult(!School.active() && (Sim->player.p - southDoor.p).len() < 0.11,
                     TEXT("cross Mingde to south door"));
        Interact();
        along({0.0, 0.0});
        along({nl::mingde::passage, 0.0});
        along({nl::mingde::passage, -28.74});
        along({nl::mingde::doorX, -28.74});
        along({nl::mingde::doorX, nl::mingde::court - 1.75});
        Interact();
        expectResult(!School.active() && (Sim->player.p - courtDoor.p).len() < 0.11,
                     TEXT("cross Mingde to north door"));
        UE_LOG(LogTemp, Display, TEXT("N219 VERIFY Mingde west link crossings=2 doors=2"));
    }
}
