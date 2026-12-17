// Exercise a real invitation using normal movement across both grandstands.
// Only the initial court-floor placement is synthetic. All six legs use steering.
{
    using K = nl::CampusContacts;
    using S = nl::ContactStage;
    const auto floor07 = K::objective(1, 0);
    for (double fps : {24.0, 60.0, 144.0}) {
        Start(true);
        EnableFreedom();
        SendTo({floor07.x, floor07.z}, 0.0, floor07.h);
        ContactAction(nl::ui::Contacts);
        ContactAction(nl::ui::FirstContact + 1);
        ContactAction(nl::ui::SecondInvitation);
        ContactAction(nl::ui::TrackContact);
        expectResult(Page == ENLPage::Play && Contacts.tracked() == 1 && Contacts.entry(1).stage == S::Invited,
                     TEXT("roommate accepts invitation to the west stand"));
        const auto base = Frames;
        auto followContact = [&](nl::ContactSpot spot) {
            const nl::V at{spot.x, spot.z};
            const double dt = 1.0 / fps, limit = (at - Sim->player.p).len() / 1.2 + 4.0;
            for (double t = 0.0; t < limit; t += dt) {
                const auto dir = at - Sim->player.p;
                if (dir.len() < 0.26 && std::abs(spot.h - Sim->player.h) < 0.5)
                    return true;
                nl::Commands walk07;
                walk07.view = dir.yaw();
                walk07.sprint = true;
                walk07.throttle = nl::clamp(dir.len() * 0.93, 0.18, 1.0);
                frame(dt, walk07);
            }
            return false;
        };
        for (int i = 0; i < 3; ++i) {
            auto destination = Contacts.guide(1, ContactHere());
            expectResult(destination.valid && destination.point.h < 1.0,
                         TEXT("guide from court to the correct aisle entrance"));
            expectResult(followContact(destination.point),
                         TEXT("traverse court floor to the foot of the stair"));
            destination = Contacts.guide(1, ContactHere());
            expectResult(destination.valid && destination.point.h > 5.0,
                         TEXT("guide climbs to the selected stand"));
            expectResult(followContact(destination.point), TEXT("step up the entire gallery and avoid rails"));
            const auto here = ContactHere();
            expectResult(Contacts.nearby(here) == 1 && Contacts.nearby({here.x, here.z, 0.062, here.yaw}) == -1,
                         TEXT("floor below a stand cannot consume the interaction"));
            ContactMeet();
            const auto state = Contacts.entry(1).stage;
            expectResult(state == (i == 0   ? S::Doing
                                   : i == 1 ? S::Return
                                            : S::Idle),
                         TEXT("talk, wave from east, return to west"));
        }
        expectResult(Page == ENLPage::Contacts && ContactUI.view() == nl::ContactView::Gifts &&
                         Contacts.entry(1).unlocked() == 1,
                     TEXT("display gift earned during real traversal"));
        UE_LOG(LogTemp, Display, TEXT("N219 VERIFY roommate walk west east west %.0f fps %d frames"), fps,
               Frames - base);
    }
    for (const auto& stop07 : Line.stops) {
        Line.restore({stop07.arrival + 1.0});
        const auto street07 = Line.vehicle();
        const auto eye07 = stop07.curb;
        const auto normal07 = nl::right(stop07.at.ang);
        const nl::Pose pivot07{eye07.p, eye07.h + 1.39, 0.0};
        const nl::Pose into07{eye07.p - normal07 * 3.7, eye07.h + 1.8, 0.0};
        const nl::Pose side07{eye07.p + nl::front(stop07.at.ang) * 3.7, eye07.h + 1.8, 0.0};
        const double boom07 = nl::clearVehicleLens(pivot07, into07, 1.0, street07);
        expectResult(boom07 > 0.35 && boom07 < 0.85, TEXT("camera retracts in front of parked E1"));
        expectResult(nl::clearVehicleLens(pivot07, side07, 1.0, street07) == 1.0,
                     TEXT("camera length unchanged along platform"));
    }
    for (bool skip07 : {false, true}) {
        SetTestShot(skip07 ? TEXT("delay07resume") : TEXT("delay07"));
        if (!skip07) {
            expectResult(Line.state.aboard && BusRelief.offered(Line),
                         TEXT("road obstruction offers a release at the curb"));
            const int stop07 = BusRelief.release(Line, *Sim);
            expectResult(stop07 >= 0 && !Line.state.aboard && Line.nearStop(Sim->player) == stop07,
                         TEXT("manual obstruction recovery finds a safe stop"));
        } else {
            expectResult(!Line.state.aboard && Line.nearStop(Sim->player) == 2,
                         TEXT("delayed service reaches the reserved curb automatically"));
        }
    }
    // Prove progression gates and the F5 boundary on the serialized journey.
    Start(true);
    SendTo({-2514.7084, 644.74}, 3.015, 0.055);
    Act(nl::ui::Camera);
    SelectCompany(4);
    expectResult(!PortraitFriends.choice && !PortraitHint.IsEmpty() && !bPausedStory,
                 TEXT("roster unlock is not a story photo"));
    FinishPhoto(EPhotoFinish::Cancel);
    const auto state07 = ContactContext();
    for (int i = 0; i < 3; ++i) {
        const auto uri = K::meeting(i);
        Contacts.invite(i, 0, state07);
        Contacts.interact(i, uri, state07);
        if (!i)
            Contacts.read(0, state07);
        else if (i == 1)
            Contacts.shot(false, state07);
        else
            Contacts.interact(i, K::objective(i, 0), state07);
        Contacts.interact(i, uri, state07);
    }
    const auto progress07 = SaveText();
    expectResult(Contacts.unlocked() == 3 && LoadText(progress07) && Contacts.unlocked() == 3,
                 TEXT("three earned invitations round trip"));
    const auto position07 = Sim->player;
    for (int pick = 1; pick <= 4; ++pick) {
        Act(nl::ui::Camera);
        SelectCompany(pick);
        expectResult(Portrait() && PortraitFriends.choice == pick,
                     TEXT("eligible companion appears in normal journey"));
        for (int a = 0; a < 4; ++a) {
            PortraitFriends.animation = a;
            UpdateVisuals(1.0 / 60);
            for (int i = 0; i < 3; ++i) {
                auto* node = Roommates[i].Root;
                expectResult(node && node->IsVisible() == PortraitFriends.includes(i) &&
                                 !node->GetComponentTransform().ContainsNaN(),
                             TEXT("pose with selected cast only"));
            }
        }
        FinishPhoto(EPhotoFinish::Cancel);
        expectResult(Page == ENLPage::Play && !PortraitFriends.choice &&
                         (position07.p - Sim->player.p).len() < 0.001 && Contacts.unlocked() == 3,
                     TEXT("cancel companions without moving the player"));
    }
    Contacts.invite(0, 1, state07);
    const auto before07 = SaveText();
    Sandbox();
    Contacts.reset();
    Sandbox();
    expectResult(!bSandbox && Contacts.unlocked() == 3 && Contacts.tracked() == 0 &&
                     Contacts.entry(0).branch == 1 && LoadText(before07, true),
                 TEXT("sandbox changes do not replace gifts and pending invitation"));
    Start(true);
}
