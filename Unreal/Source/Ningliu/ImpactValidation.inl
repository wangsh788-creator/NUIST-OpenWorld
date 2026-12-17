{
    Start(true);
    int tested = 0;
    for (int id : {-1, 0, 1, 2})
        for (int kind = 1; kind <= 5; ++kind) {
            Start(true);
            const auto material = nl::ImpactKind(kind);
            if (!expectResult(BeginImpact(id, material), TEXT("start physical approach")))
                continue;
            nl::Commands keys;
            keys.view = ViewYaw;
            if (id < 0) {
                keys.throttle = 1.0;
                keys.sprint = true;
            }
            for (int i = 0; i < 60 && !Bump.active(); ++i)
                frame(1.0 / 60.0, keys);
            if (!expectResult(Bump.active() && Bump.vehicle == id && Bump.hit.kind == material &&
                                  Bump.hit.speed > 5.8 && Bump.strength > 0.62 && Bump.hit.scrape < 0.1,
                              TEXT("real campus contact")))
                continue;
            const auto contact = Bump.hit;
            const auto impactPoint = Sim->focus();
            const double radius = id < 0 ? 0.287 : Sim->cars[id].halfLength();
            const bool opened = (id == 0 || id == 2) && material != nl::ImpactKind::Pole;
            expectResult((contact.broken >= 0) == opened, TEXT("high-energy impact eligibility"));
            if (opened) {
                expectResult(BreakView.Modified(contact.broken) > 0 && BreakView.Debris() > 0,
                             TEXT("visible damage in collision frame"));
                if (material == nl::ImpactKind::Tree)
                    expectResult(BreakView.Modified(contact.broken) >= 3,
                                 TEXT("both tree distances and trunk changed"));
                else if (material != nl::ImpactKind::Fence)
                    expectResult(BreakView.Area(contact.broken) > 0.10, TEXT("wall cut actual triangles"));
            } else
                expectResult((impactPoint.p - contact.point).dot(contact.normal) > radius - 0.025,
                             TEXT("solid contact stays on original side"));
            for (int i = 0; i < 5; ++i)
                frame(1.0 / 60.0);
            UpdateVisuals(1.0 / 60.0);
            expectResult(Bump.compress() > 0.5 && Bump.Particles && Bump.Particles->IsVisible(),
                         TEXT("contact reaction at 83ms"));
            if (opened && material == nl::ImpactKind::Fence) {
                for (int i = 0; i < 28; ++i)
                    frame(1.0 / 60.0);
                expectResult(
                    !City.fenceBetween(contact.point + contact.normal, contact.point - contact.normal, 0.055) &&
                        (Sim->focus().p - contact.point).dot(contact.normal) < radius - 0.25,
                    TEXT("broken fence accepts follow-through"));
            }
            for (int i = 0; i < 260; ++i)
                frame(1.0 / 60.0);
            if (opened && material == nl::ImpactKind::Tree)
                expectResult(BreakView.TreeTilt(contact.broken) > 84.0 && BreakView.Debris() == 0,
                             TEXT("trunk down after leaves settle"));
            // The shuttle can coast through the opening into a tree behind
            // the fence. Give that distinct contact its own decay interval.
            if (id == 2 && material == nl::ImpactKind::Fence && Bump.active()) {
                expectResult(Bump.hit.kind == nl::ImpactKind::Tree &&
                                 (Bump.hit.point - contact.point).len() > 8.0 && Bump.hit.speed < contact.speed,
                             TEXT("secondary contact outside fence"));
                for (int i = 0; i < 153; ++i)
                    frame(1.0 / 60.0);
            }
            UpdateVisuals(1.0 / 60.0);
            expectResult(!Bump.active() && Bump.compress() == 0.0 &&
                             (!Bump.Particles || !Bump.Particles->IsVisible()) && !Record.count() &&
                             !Sim->impact,
                         TEXT("settled impact without penalty"));
            ++tested;
        }
    Start(true);
    BeginImpact(1, nl::ImpactKind::Tree);
    for (int i = 0; i < 50 && !Bump.active(); i++)
        frame(1.0 / 60.0);
    ToggleFlight();
    frame(1.0 / 60.0);
    expectResult(Flight.flying && !Bump.active() && Sim->contact.kind == nl::ImpactKind::None,
                 TEXT("immediate flight clears reaction"));
    bGameStarted = false;
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY physical contacts=%d"), tested);
}
