// QA snapshots start in normal play and follow the same movement adapter.
if (Shot.StartsWith(TEXT("vault"))) {
    const bool desk = Shot.Contains(TEXT("desk"));
    const bool high = Shot.Contains(TEXT("climb"));
    const bool wet = Shot.Contains(TEXT("water"));
    bool ready = false;
    nl::Commands motion;
    motion.allowTraversal = motion.jump = motion.jumpHeld = true;
    motion.throttle = 1.0;
    if (desk) {
        const auto entrance = nl::teachingSite(0).outside();
        SendTo(entrance.p, entrance.ang, entrance.h);
        School.enter(0);
        for (const auto& prop : School.props) {
            if (prop.height > 1.30 || prop.half.x > 0.67)
                continue;
            const nl::V candidate = prop.center - nl::V{prop.half.x + 0.326, 0.0};
            if (!School.canStand(candidate))
                continue;
            auto local = School;
            local.pos = candidate;
            local.smoothHeight = local.ground(candidate);
            local.facing = motion.view = nl::turn(local.building().yaw + nl::tau * 0.25);
            nl::Run trial(City);
            local.sync(trial);
            local.walk(trial, 0.017, motion);
            if (!trial.traversal.active())
                continue;
            School.pos = candidate;
            School.smoothHeight = School.ground(candidate);
            School.facing = motion.view;
            School.sync(*Sim);
            Lessons.Dirty = true;
            ready = true;
            break;
        }
    } else if (wet || high) {
        auto probe = [&](nl::V p, nl::V direction) {
            if (City.ground(p).wet || City.blocked(p, 0.055, 0.286, 1.73))
                return false;
            nl::Run trial(City);
            motion.view = direction.yaw();
            trial.place(p, motion.view);
            trial.tick(0.185, motion);
            if (!trial.traversal.active() || trial.traversal.wet != wet ||
                (high && trial.traversal.kind != nl::TraversalKind::Climb))
                return false;
            SendTo(p, motion.view, City.ground(p).h);
            return true;
        };
        if (wet) {
            for (const auto& part : City.blocks) {
                const auto& ring = part.outline.pts;
                if (ring.size() != 4 || std::abs(part.top - 1.22) > 0.002 ||
                    std::abs(part.bottom + 0.17) > 0.002)
                    continue;
                const auto centre = (ring[0] + ring[2]) * 0.5;
                const auto edge = (ring[1] - ring[0]).size2() > (ring[2] - ring[1]).size2() ? ring[1] - ring[0]
                                                                                            : ring[2] - ring[1];
                if (edge.len() < 3.0)
                    continue;
                const auto dir = edge.cw().unit();
                if (probe(centre - dir * 0.791, dir) || probe(centre + dir * 0.791, dir * -1.0)) {
                    ready = true;
                    break;
                }
            }
        } else
            for (const auto& span : City.fences) {
                if ((span.b - span.a).len() < 3.0)
                    continue;
                const auto dir = (span.b - span.a).cw().unit();
                if (probe((span.a + span.b) * 0.5 - dir * 0.80, dir)) {
                    ready = true;
                    break;
                }
            }
    } else if (!City.gates.empty()) {
        const auto& bank = City.gates.front();
        motion.view = (bank.out * -1.0).yaw();
        SendTo(bank.at(0.0, 0.615), motion.view, bank.level);
        ready = true;
    }
    if (ready && Shot.Contains(TEXT("start"))) {
        Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
        ApplyLook();
        ViewYaw = motion.view;
        ViewPitch = -0.156;
        Zoom = 0.86;
        bFirst = false;
        Sim->skytime = 873.0;
        bViewSet = false;
        ToastTime = 0.0;
        return;
    }
    const double target = Shot.Contains(TEXT("reach")) ? 0.20 : Shot.Contains(TEXT("land")) ? 0.82 : 0.49;
    if (ready)
        for (int i = 0; i < 174; ++i) {
            AdvanceGameplay(1.0 / 120.0, motion);
            motion.jump = false;
            if (Sim->traversal.active()) {
                motion.throttle = 0.0;
                if (Sim->traversal.u >= target)
                    break;
            }
        }
    if (!Sim->traversal.active())
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD traversal shot %s"), *Shot);
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    bFirst = Shot.Contains(TEXT("first"));
    bHUD = !Shot.Contains(TEXT("clean"));
    ViewYaw = nl::turn(motion.view + (bFirst ? 0.0 : desk ? 0.74 : 1.27));
    ViewPitch = desk ? -0.29 : -0.225;
    Zoom = desk ? 0.832 : 1.08;
    Sim->skytime = 873.0;
    bViewSet = false;
    ToastTime = 0.0;
    return;
}
