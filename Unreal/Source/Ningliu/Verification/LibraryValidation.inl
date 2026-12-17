// The same F / G / Y / L / R actions as the interactive game. Only called
// inside the existing disposable -NingTest -NingVerify session.
{
    int reached = 0, opened = 0;
    for (bool north : {false, true}) {
        Start(true);
        const auto facade = nl::library::outside(north);
        const auto street = nl::library::outside(north, 6.4);
        SendTo(street.p, street.ang, City.ground(street.p, 0.05).h);
        Act(nl::ui::Directory);
        Act(nl::ui::FirstEntrance + 6);
        expectResult(Pin.IsSet && (Pin.Location - nl::library::outside().p).len() < 0.01,
                     TEXT("library pin at south door"));
        Act(nl::ui::FirstBuilding + 6);
        expectResult(!School.active(), TEXT("library story cannot warp"));
        nl::Commands walkIn;
        walkIn.view = street.ang;
        walkIn.throttle = 1.0;
        for (int n = 0; n < 241 && SchoolDoor() != nl::librarySite; ++n)
            frame(1.0 / 60.0, walkIn);
        if (!expectResult(SchoolDoor() == nl::librarySite, TEXT("walk to library door")))
            continue;
        Interact();
        if (!expectResult(School.library() && School.card.north == north && School.byDoor() && !Pin.IsSet,
                          TEXT("enter matching vestibule")))
            continue;
        const auto empty = SaveText();
        expectResult(LoadText(empty) && School.library() && School.card.north == north && School.card.title < 0,
                     TEXT("resume library before first book"));
        auto locate = [&](nl::V q) {
            School.pos = q;
            School.smoothHeight = School.base();
            School.sync(*Sim);
            expectResult(School.canStand(q), TEXT("arrive at clear aisle"));
        };
        locate(nl::library::destinations[nl::library::Service]);
        Interact();
        expectResult(Page == ENLPage::Directory && School.card.panel == nl::library::Panel::Catalog,
                     TEXT("counter gives catalogue"));
        Act(nl::ui::FirstBook);
        Act(nl::ui::NextPage);
        expectResult(School.card.title == 0 && School.card.page() && School.card.finished == 1,
                     TEXT("read first story and mark complete"));
        Act(nl::ui::CloseReader);
        Act(nl::ui::Directory);
        Act(nl::ui::FirstRoom + 1);
        expectResult(GuidedRoom == 1 && School.here() == 0,
                     TEXT("normal guide marks a stack without moving the reader"));
        locate(nl::library::destinations[nl::library::EastStacks]);
        Interact();
        expectResult(School.card.title == 1 && School.card.page() == 0 && Page == ENLPage::Directory,
                     TEXT("select local display copy"));
        Act(nl::ui::CloseReader);
        locate({School.divider(), -0.18});
        Interact();
        Act(nl::ui::FirstFloor + 3);
        if (!expectResult(School.level == 3 && School.byLift(), TEXT("take lift to atmospheric science")))
            continue;
        const auto& place = School.chairs.front();
        const auto aisle = place.p - nl::front(School.seatedBearing(place) - School.building().yaw) * 0.784;
        locate(aisle);
        Interact();
        if (!expectResult(School.seat == 0, TEXT("sit by the reading table")))
            continue;
        Act(nl::ui::ToggleRoomLight);
        Act(nl::ui::RoomActivity);
        Act(nl::ui::NextPage);
        const auto seated = SaveText();
        expectResult(LoadText(seated) && School.seat == 0 && School.card.title == 1 &&
                         School.card.page() == 1 && School.card.finished == 3 &&
                         School.state(nl::library::WestDesks).dim,
                     TEXT("restore seat, lamp, open title and both bookmarks"));
        FString broken = seated;
        broken.ReplaceInline(TEXT("\"libraryPages\": 3"), TEXT("\"libraryPages\": 16384"));
        expectResult(broken != seated && !LoadText(broken) && School.card.finished == 3 && School.seat == 0,
                     TEXT("reject corrupt bookmark atomically"));
        Sandbox();
        Act(nl::ui::ToggleRoomLight);
        Act(nl::ui::FirstBook + 2);
        Act(nl::ui::NextPage);
        Act(nl::ui::CloseReader);
        Sandbox();
        expectResult(!bSandbox && School.library() && School.seat == 0 && School.card.finished == 3 &&
                         School.state(nl::library::WestDesks).dim,
                     TEXT("F5 isolates free reading"));
        Act(nl::ui::SeatRight);
        expectResult(School.seat > 0, TEXT("next vacant reading chair"));
        Act(nl::ui::SeatLeft);
        expectResult(School.seat == 0, TEXT("previous vacant reading chair"));
        Interact();
        expectResult(School.seat < 0 && School.canStand(School.pos), TEXT("stand in reading aisle"));
        Act(nl::ui::LeaveBuilding);
        expectResult(!School.active() && SchoolDoor() == nl::librarySite &&
                         (Sim->player.p - facade.p).len() < 0.11,
                     TEXT("leave upper floor by original entrance"));
        const auto onStreet = SaveText();
        expectResult(LoadText(onStreet) && !School.active() && School.card.finished == 3,
                     TEXT("bookmarks kept outside"));
        Interact();
        locate({0.0, north ? 15.73 : -15.73});
        Interact();
        expectResult(!School.active() && (Sim->player.p - nl::library::outside(!north).p).len() < 0.11,
                     TEXT("walk out opposite entrance"));
        ++reached;
    }
    Start(true);
    Sandbox();
    Act(nl::ui::FirstBuilding + 6);
    if (expectResult(School.library() && bSandbox, TEXT("roam library shortcut"))) {
        for (int f = 0; f < nl::library::floors; ++f) {
            Act(nl::ui::FirstFloor + f);
            for (int k = 0; k < nl::library::Zones; ++k) {
                Act(nl::ui::Directory);
                Act(nl::ui::FirstRoom + k);
                expectResult(School.here() == k && School.canStand(School.pos),
                             TEXT("free travel reaches library zone"));
                if (k == nl::library::WestStacks || k == nl::library::EastStacks) {
                    Interact();
                    const int id = f * 2 + int(k == nl::library::EastStacks);
                    expectResult(Page == ENLPage::Directory && School.card.title == id,
                                 TEXT("bookcase matches floor and side"));
                    Act(nl::ui::NextPage);
                    Act(nl::ui::CloseReader);
                    ++opened;
                }
            }
        }
        expectResult(School.card.finished == nl::library::all, TEXT("all original texts completed"));
        Act(nl::ui::LeaveBuilding);
        Sandbox();
    }
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY library doors=%d titles=%d"), reached, opened);
    expectResult(reached == 2 && opened == 14, TEXT("both library entrances and seven collections"));
}
